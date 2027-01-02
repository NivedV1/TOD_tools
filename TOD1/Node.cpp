#include "Node.h"
#include <algorithm>
#include <map>
#include <cstring>
#include <string>
#include <cstdlib>
#include <unordered_set>
#include <chrono>
#ifdef PLATFORM_LINUX
#include <link.h>
#endif
#include "Fragment.h"
#include "AssetManager.h"
#include "LogDump.h"
#include "CollisionList.h"
#include "Scene.h"
#include "TransactionBuffer.h"
#include "SceneSaveLoad.h"
#include "VectorType.h"
#include "Camera.h"
#include "BuiltinType.h"
#include "ScriptThread.h"
#include "StringType.h"
#include "IntegerType.h"
#include "NumberType.h"
#include "TruthType.h"
#include "QuaternionType.h"
#include "CollisionProbe.h"
#include "Placeholder.h"
#include "Bone.h"
#include "GfxInternal.h"
#include "Model.h"
#include "Character.h"
#include "SavePoint.h"
#include "RealtimeFolder.h"

EntityType* tNode;
std::vector<Node::NodeInfo> Node::NodesWithUpdateOrBlockingScripts;
std::vector<Node::PackedBoundsInfo> Node::NodesList;
String Node::IgnoredCollisionNodes;

//  Port-only send census (TOD_SCRIPT_CENSUS), filled by
//  Node::TriggerGlobalScript. It answers "why do scripts never fire?" for the
//  whole game in one place: every script command in the game data is delivered
//  through that function, so the split between commands that reached a state
//  machine and commands that were dropped is the complete picture.
unsigned int g_SendTotal = 0;
unsigned int g_SendHandled = 0;
unsigned int g_SendStarted = 0;
unsigned int g_SendDropped = 0;
unsigned int g_SendDroppedScripted = 0;
unsigned int g_SendDroppedPlain = 0;
unsigned int g_SendBadTarget = 0;
std::map<short, unsigned int> g_DroppedById;
std::map<std::string, unsigned int> g_DroppedByType;
std::map<std::string, unsigned int> g_DropCauseById;
//  Port-only split of g_DroppedByType that keeps only targets which already own
//  a ScriptThread. A scripted node that loses a send should have consumed it in
//  its own state machine, so this map is the shortlist of real dispatch
//  failures; the plain-target drops in g_DroppedByType are commands their type
//  simply does not implement (native drops those too).
std::map<std::string, unsigned int> g_DroppedScriptedByType;

//  Purpose: authoritative live-node registry (inserted by the Node
//  ctor, erased by Destroy/~Node). The asset-manager pools retain
//  dangling pointers after Destroy, so pool membership alone cannot
//  distinguish freed nodes during teardown walks (observed
//  null-vptr Update dispatch crash in NodeTick after the MM092
//  load). IsLiveRegisteredNode consults this set first; the pool
//  scan remains only as a fallback for creation paths that bypass
//  counting through the ctor. Addresses of destroyed nodes are
//  remembered until a new Node reuses the chunk (ctor erases).
static std::unordered_set<const Node*> g_LiveNodes;
static std::unordered_set<const Node*> g_DestroyedNodes;

#ifdef PLATFORM_LINUX
// Validate render dispatch targets against the loaded engine's executable segments.
// The loader supplies relocated addresses regardless of how the binary was invoked.
static bool IsEngineCodeAddress(uintptr_t address)
{
    struct CodeRange { uintptr_t begin; uintptr_t end; };
    static const auto ranges = [] {
        std::vector<CodeRange> result;
        dl_iterate_phdr([](dl_phdr_info* info, size_t, void* data) {
            // The loader visits the main executable before its shared libraries.
            auto& ranges = *static_cast<std::vector<CodeRange>*>(data);
            for (size_t i = 0; i < info->dlpi_phnum; ++i)
            {
                const auto& header = info->dlpi_phdr[i];
                if (header.p_type == PT_LOAD && (header.p_flags & PF_X))
                {
                    const uintptr_t begin = info->dlpi_addr + header.p_vaddr;
                    ranges.push_back({ begin, begin + header.p_memsz });
                }
            }
            return 1;
        }, &result);
        return result;
    }();
    return std::any_of(ranges.begin(), ranges.end(), [address](const CodeRange& range) {
        return address >= range.begin && address < range.end;
    });
}

//  Port predicate: is this word a plausible vtable of a node class? Every node
//  class in this port is compiled into the executable image, so a live node's
//  vtable word must point at one of the image's loaded segments and its first
//  two slots (destructor, Destroy) must be executable. A recycled chunk keeps
//  whatever the previous owner wrote there, which is how the native-dispatch
//  runs reached `target->SetFlags(...)` with a heap/scratch word as the vtable
//  (observed jump to 0x8bffffe3 from master_control_resource_ctrl's
//  Helper_62E110).
static bool IsPlausibleNodeVtable(uintptr_t vtable)
{
    if (!vtable || (vtable & 3) != 0)
        return false;
    struct ImageRange { uintptr_t begin; uintptr_t end; };
    static const auto ranges = [] {
        std::vector<ImageRange> result;
        dl_iterate_phdr([](dl_phdr_info* info, size_t, void* data) {
            auto& ranges = *static_cast<std::vector<ImageRange>*>(data);
            // Only the main executable: the game's class vtables live there.
            // Any loadable segment counts: the port is built as a PIE, so its
            // vtables land in the writable-after-relocation data segment, not
            // in the read-only one.
            for (size_t i = 0; i < info->dlpi_phnum; ++i)
            {
                const auto& header = info->dlpi_phdr[i];
                if (header.p_type == PT_LOAD)
                {
                    const uintptr_t begin = info->dlpi_addr + header.p_vaddr;
                    ranges.push_back({ begin, begin + header.p_memsz });
                }
            }
            return 1;
        }, &result);
        return result;
    }();
    if (!std::any_of(ranges.begin(), ranges.end(), [vtable](const ImageRange& range) {
            return vtable >= range.begin && vtable + 8 <= range.end; }))
        return false;
    const uintptr_t dtor = *(const uintptr_t*)vtable;
    const uintptr_t destroy = *((const uintptr_t*)vtable + 1);
    return IsEngineCodeAddress(dtor) && IsEngineCodeAddress(destroy);
}
#endif

NodeMatrix::NodeMatrix(Node* owner)
{
    MESSAGE_CLASS_CREATED(NodeMatrix);

    m_Orientation = Orientation();
    m_Position = Vector4f();
    m_Owner = owner;
}

NodeMatrix::~NodeMatrix()
{
    MESSAGE_CLASS_DESTROYED(NodeMatrix);
}

void NodeMatrix::GetMatrixForNode(DirectX::XMMATRIX& outMat)
{
    if (m_Owner->m_Id.HasQuadTree)
        ApplyMatrixFromQuadTree();
    GetMatrix(outMat);
}

void NodeMatrix::ApplyMatrixFromQuadTree()
{
    //  @8923A0: rebuilds this matrix from the owner's orientation/position, then
    //  re-applies the nearest ancestor matrix (recursively, from the quad tree)
    //  and stores the composed world matrix back through SetTransformationFromMatrix.
    if (!m_Owner->m_Id.HasQuadTree)
        return;

    m_Owner->m_Id.HasQuadTree = false;

    //  Scene quaternions store XYZW in memory (identity 0,0,0,1),
    //  despite the legacy Orientation field names w,x,y,z.
    //  Rotation is stored transposed, matching the row-vector matrix convention
    //  used by GetMatrix/ConvertToWorldSpace; translation goes in the last row.
    DirectX::XMMATRIX localMatrix = DirectX::XMMatrixTranspose(
        DirectX::XMMatrixRotationQuaternion(
            DirectX::XMVectorSet(m_Orientation.w, m_Orientation.x, m_Orientation.y, m_Orientation.z)));
    //  Translation-row w is 1.0 (native @8923A0 sets the row's
    //  fourth component to the constant 1.0 and never reads the
    //  position vector's w): authored positions carry a=0, so
    //  copying m_Position.a here makes the parent-translation
    //  term vanish when a child matrix multiplies by this one,
    //  stranding every descendant at its local offset.
    localMatrix.r[3] = DirectX::XMVectorSet(m_Position.x, m_Position.y, m_Position.z, 1.0f);

    Node* parentNode = m_Owner->m_Parent;
    while (parentNode && (!parentNode->m_Position || parentNode->m_Position == this))
        parentNode = parentNode->m_Parent;

    if (parentNode)
    {
        parentNode->m_Position->ApplyMatrixFromQuadTree();

        DirectX::XMMATRIX parentMatrix;
        parentNode->m_Position->GetMatrix(parentMatrix);

        localMatrix = DirectX::XMMatrixMultiply(localMatrix, parentMatrix);
    }

    SetTransformationFromMatrix(localMatrix);
}

void NodeMatrix::GetMatrix(DirectX::XMMATRIX& outMat) const
{
    outMat.r[0] = *(DirectX::XMVECTOR*)&m_RightVector;
    outMat.r[1] = *(DirectX::XMVECTOR*)&m_UpVector;
    outMat.r[2] = *(DirectX::XMVECTOR*)&m_ForwardVector;
    outMat.r[3] = *(DirectX::XMVECTOR*)&m_PositionVector;
}

void NodeMatrix::SetTransformationFromMatrix(const DirectX::XMMATRIX& mat)
{
    m_RightVector = *(Vector4f*)&mat.r[0];
    m_UpVector = *(Vector4f*)&mat.r[1];
    m_ForwardVector = *(Vector4f*)&mat.r[2];
    m_PositionVector = *(Vector4f*)&mat.r[3];
}

void Node::Destroy()
{
    if (g_DestroyedNodes.count(this) != 0)
        return;
    if (std::getenv("TOD_NODE_TRACE"))
        LogDump::LogA((char*)"NODEDESTROY addr=%p parent=%p next=%p firstchild=%p name=%s\n",
                      (const void*)this, (const void*)m_Parent, (const void*)m_NextSibling,
                      (const void*)m_FirstChild, m_Name ? m_Name : "?");
    g_DestroyedNodes.insert(this);
    g_LiveNodes.erase(this);

    //  Detach first (port-side reorder): SetParent's aux-quadtree
    //  refresh walks this subtree's quad nodes, whose owners and
    //  collisions must still be alive; destroying children first
    //  left the refresh dereferencing freed collisions during
    //  teardown (observed SIGSEGV in AuxQuadTree::_8A3320).
    SetParent(nullptr);

    //  Native @88F770 loops from m_FirstChild itself (re-reading the
    //  sibling before each destroy); starting at the second child
    //  leaked the first.
    for (Node* child = m_FirstChild; child;)
    {
        Node* next = child->m_NextSibling;
        child->Destroy();
        child = next;
    }
    m_FirstChild = nullptr;

    delete m_Fragment;
    //  Null the slot: a later Destroy/SetFragment must not free the same
    //  Fragment twice (the second ~Fragment then frees whatever the reused
    //  chunk now holds).
    m_Fragment = nullptr;

    if (m_Position && m_Position->m_Owner == this)
        delete m_Position;

    //  Only the owning node deletes the aux quad tree: SetPos can
    //  share the parent's quad-tree pointer into this node (native
    //  @88D6C0 blend path), so an unconditional delete double-frees
    //  it at teardown (observed tcache double-free).
    //
    //  Unlink before the free: the spatial quad tree's bucket chains (and the
    //  node's own field_10 cell indices) still reference this entry, and the
    //  scene-wide unlink pass in Scene::_895F50 only runs when the whole scene
    //  goes. A fragment unload during Scene::Destroy, or any other Destroy
    //  outside that pass, otherwise left a freed entry in a bucket chain that
    //  the next refresh walked (heap-use-after-free in QuadTree::UnlinkEntry).
    if (m_QuadTree && m_QuadTree->m_Owner == this)
    {
        m_QuadTree->UnlinkSpatialTree();
        delete m_QuadTree;
    }
    m_QuadTree = nullptr;
    delete m_Collision;
    delete[] m_Name;
    m_Name = nullptr;

    if (m_GlobalIdInBlockigList >= 0)
    {
        NodesWithUpdateOrBlockingScripts[m_GlobalIdInBlockigList].m_Flags.m_Id = NULL;
        m_GlobalIdInBlockigList = -1;
    }

    if (m_GlobalIdInSceneList >= 0)
    {
        NodesList[m_GlobalIdInSceneList].QDTree = nullptr;
        m_GlobalIdInSceneList = -1;
    }

    this->~Node();
}

void Node::_484CC0(int)
{
    m_Id.HasQuadTree = true;
    m_Id._3 = 1;
}

//  Purpose: exact case-insensitive name equality for FindNode.
//  Native FindNodeSlowRecursive @88DFF0 inlines an unbounded
//  exact compare (both strings must terminate together; the model
//  file-name compare at @88E094 is the same shape), while the
//  standalone helper String::EqualIgnoreCase @4177C0 is a bounded
//  compare that returns true once `len` chars match. Passing
//  len=strlen(candidate) to the bounded helper (the previous port
//  code) prefix-matches: a node named "menu" matched a lookup for
//  "Menu_TextSlot", "Misc" matched "Misc_PC_TextSlot", "L" matched
//  "LoadTB_LowTB", poisoning every FindNode-based cache lookup.
//  Passing len=max(len(a), len(b)) makes the bounded helper exact:
//  if either string terminates first, the terminator is compared
//  against the other string's next char and fails.
static bool NodeNameEqualIgnoreCase(const char* const a, const char* const b)
{
    const size_t lenA = a ? strlen(a) : 0;
    const size_t lenB = b ? strlen(b) : 0;
    return String::EqualIgnoreCase(a ? a : "", b ? b : "",
                                   (unsigned int)(lenA > lenB ? lenA : lenB));
}

Node* Node::FindNode(const char* nodeName)
{
    if (!nodeName || !nodeName[0])
        return nullptr;

    if (g_AssetManager->m_FastFindNodeVector.size())
    {
        //  @88EED0 fast path: the asset manager keeps a CRC-sorted list of every
        //  node name (and model file name) in the scene. The requested name is
        //  lower-cased and hashed, then every entry with that CRC is checked to
        //  make sure the node belongs to this subtree before comparing names.
        String nodeNameStr(nodeName);
        nodeNameStr.ToLowerCase();
        const unsigned int nodeNameCrc = (unsigned int)Utils::CalcCRC32(nodeNameStr.m_Str, nodeNameStr.m_Length);

        //  @88EED0 fast path binary-searches the CRC-sorted name index. The port
        //  appends entries in tree order from several load sites, so sort once
        //  whenever the vector changed; the previous linear scan was quadratic
        //  and stalled the scene-init walk for minutes.
        std::vector<AssetManager::FastFindInfo>& fastFindNodes = g_AssetManager->m_FastFindNodeVector;
        //  Diagnostic (TOD_FINDNODE_TIME): how often the CRC index has to be
        //  re-sorted and how much of a frame's name lookups that costs. The
        //  index is invalidated by every append, so a per-frame node creation
        //  turns each find into a fresh O(n log n) sort.
        static const bool findTime = std::getenv("TOD_FINDNODE_TIME") != nullptr;
        static long long findCalls = 0, findSorts = 0, findEntries = 0;
        static double findMs = 0.0, sortMs = 0.0;
        const auto findStart = findTime ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point();
        if (findTime)
        {
            ++findCalls;
            findEntries += (long long)fastFindNodes.size();
        }
        if (!g_AssetManager->m_FastFindNodeVectorSorted)
        {
            //  Stable: among entries with equal CRCs the insertion (tree) order
            //  must survive, because FindNode returns the first match and
            //  duplicate node names are common.
            std::stable_sort(fastFindNodes.begin(), fastFindNodes.end(),
                [](const AssetManager::FastFindInfo& lhs, const AssetManager::FastFindInfo& rhs)
                { return lhs.m_NodeNameCRC < rhs.m_NodeNameCRC; });
            g_AssetManager->m_FastFindNodeVectorSorted = true;
            if (findTime)
            {
                ++findSorts;
                sortMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - findStart).count();
            }
        }
        struct FastFindCrcLess
        {
            bool operator()(const AssetManager::FastFindInfo& entry, unsigned int crc) const { return entry.m_NodeNameCRC < crc; }
            bool operator()(unsigned int crc, const AssetManager::FastFindInfo& entry) const { return crc < entry.m_NodeNameCRC; }
        };
        const std::pair<std::vector<AssetManager::FastFindInfo>::iterator, std::vector<AssetManager::FastFindInfo>::iterator>
            crcRange = std::equal_range(fastFindNodes.begin(), fastFindNodes.end(), nodeNameCrc, FastFindCrcLess());

        Node* foundNode = nullptr;
        for (std::vector<AssetManager::FastFindInfo>::const_iterator ffindNode = crcRange.first;
            ffindNode != crcRange.second; ++ffindNode)
        {
            if (ffindNode->m_NodeNameCRC != nodeNameCrc)
                continue;

            Node* const node = ffindNode->m_Node;
            if (!node)
                continue;

            //  Port guard: the name index is append-only here (entries are
            //  added per scene load and never pruned, while native drops them
            //  with the node), so it still lists nodes that have since been
            //  destroyed. Handing one back gives the caller a pointer whose
            //  vtable word is already cleared: vehicle_root's init states
            //  take the result straight into SetFlags and crash on the null
            //  vtable (observed on the InterestPoint lookups). Skip them.
            if (!IsIntactNode(node))
                continue;

            //  Only nodes below (or equal to) this node are considered.
            Node* ancestor = node;
            while (ancestor && ancestor != this)
                ancestor = ancestor->m_Parent;

            if (!ancestor)
                continue;

            bool matches = false;
            if (node->m_Name)
            {
                matches = NodeNameEqualIgnoreCase(node->m_Name, nodeName);
            }
            else
            {
                Model* modelEntity = (Model*)EntityType::IsParentOf(tModel, node);
                if (modelEntity && modelEntity->m_ModelRes.m_AssetPtr)
                {
                    String fileName;
                    FileBuffer::ExtractFileName(fileName, modelEntity->m_ModelRes.m_AssetPtr->GetName());
                    matches = NodeNameEqualIgnoreCase(fileName.m_Str, nodeName);
                }
            }

            if (matches)
            {
                if (!foundNode)
                    foundNode = node;
                else if (node != foundNode)
                    // The name index can contain multiple entries for one node.
                    LogDump::LogA("FindNode: duplicate node name '%s' under '%s'\n", nodeName, m_Name ? m_Name : "");
            }
        }

        if (findTime)
        {
            findMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - findStart).count();
            static long long findReport = 0;
            if ((++findReport % 500) == 0)
            {
                LogDump::LogA((char*)"FINDNODE calls=%lld sorts=%lld avgEntries=%.0f total=%.1fms sort=%.1fms\n",
                              findCalls, findSorts,
                              findCalls ? (double)findEntries / (double)findCalls : 0.0,
                              findMs, sortMs);
                findCalls = findSorts = 0;
                findEntries = 0;
                findMs = sortMs = 0.0;
            }
        }
        return foundNode;
    }
    else
    {
        if (m_Name)
        {
            if (NodeNameEqualIgnoreCase(m_Name, nodeName))
                return this;
        }
        else
        {
            Model* modelEntity = (Model*)EntityType::IsParentOf(tModel, (Entity*)this);
            if (modelEntity && modelEntity->m_ModelRes.m_AssetPtr)
            {
                String fileName;
                FileBuffer::ExtractFileName(fileName, modelEntity->m_ModelRes.m_AssetPtr->GetName());
                if (NodeNameEqualIgnoreCase(fileName.m_Str, nodeName))
                    return this;
            }
        }

        return FindNodeSlowRecursive(nodeName);
    }
}

Node* Node::FindNodeSlowRecursive(const char* const nodeName)
{
    //  @88DFF0: walks the child list depth-first: compares each child's name
    //  (or, for unnamed model nodes, its model resource file name) against
    //  nodeName, then recurses into the child before moving to its sibling.
    for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
    {
        //  Port guard: a destroyed node can still sit in the child chain
        //  (destroyed without going through the parent's Destroy); reading
        //  its name walks freed memory. See FindNode's fast-path guard.
        if (!IsIntactNode(child))
            continue;

        if (child->m_Name)
        {
            if (NodeNameEqualIgnoreCase(child->m_Name, nodeName))
                return child;
        }
        else
        {
            Model* modelEntity = (Model*)EntityType::IsParentOf(tModel, child);
            if (modelEntity && modelEntity->m_ModelRes.m_AssetPtr)
            {
                String fileName;
                FileBuffer::ExtractFileName(fileName, modelEntity->m_ModelRes.m_AssetPtr->GetName());
                if (NodeNameEqualIgnoreCase(fileName.m_Str, nodeName))
                    return child;
            }
        }

        if (child->m_FirstChild)
        {
            Node* const result = child->FindNodeSlowRecursive(nodeName);
            if (result)
                return result;
        }
    }

    return nullptr;
}

void Node::StorePropertyData(const uint32_t propertyIndex, const uint32_t* const propertyValue, const DataType* propertyType)
{
    if (!m_ScriptEntity)
        return;

    if (m_Flags.Volatile || m_Flags._29)
        return;

    int32_t* dataBuffer = g_SceneSaveLoad->GetEntityDataBuffer(m_Id.Id);
    if (!dataBuffer)
        return;

    const bool propertyInUse = ((1 << (propertyIndex & 7)) & m_PropertiesSlots[propertyIndex / 8]) != 0;
    if (!propertyInUse)
        return;

    *dataBuffer = propertyIndex & 0xFFF | (m_Id.Id << 8) | ((*(uint32_t*)&m_Id >> 16) & 0x7000);
    int32_t* nextDataPtr = dataBuffer + 1;

    const uint32_t bytesCopied = propertyType->CopyNoAllocate((const char*)propertyValue, (char*)nextDataPtr);
    g_SceneSaveLoad->SaveEntityToDataBuffer(m_Id.Id, nextDataPtr + bytesCopied);
}

void Node::GetScriptEntityPropertyValue(const int propertyId, uint8_t* outPropertyValue) const
{
    m_ScriptEntity->GetPropertyValue(this, m_Parameters, propertyId, outPropertyValue);
}

void Node::TriggerScript(const uint16_t scriptId, const uint16_t scriptIdA, const uint8_t* scriptParams) const
{
    //  Port-side invalid-target guards (mirrors TriggerGlobalScript):
    //  script sends whose target word still holds a serialized
    //  id/small int (observed this=0x10/0x70 from character_weapon_ctrl
    //  polls during the load walk) crash on the m_ScriptEntity deref.
    if ((uintptr_t)this < 0x1000000 || ((uintptr_t)this & 3) != 0)
        return;
    if (!IsLiveRegisteredNode(this))
        return;
    if (!m_ScriptEntity)
        return;
    const bool isBaseEntity = m_ScriptEntity->IsBaseEntity;
    const EntityType* entity = isBaseEntity ? m_ScriptEntity->Parent : m_ScriptEntity;
    if (!entity)
        return;
    const size_t scriptsListSize = entity->ScriptsList.size();

    //  One-time scene-table dump (2026-12-13): the load gate chain
    //  (@747090) fires scene TriggerScript(0x45,0x4A)..(0x4B,0x50);
    //  log the port's sorted scene keys near those indices and the
    //  baked command names for ids 0x48..0x52 so the rank gap against
    //  native is visible in one headless run.
    {
        static bool sceneTableDumped = false;
        if (!sceneTableDumped && m_ScriptEntity->TypeName.m_Str &&
            std::strcmp(m_ScriptEntity->TypeName.m_Str, "Scene") == 0)
        {
            sceneTableDumped = true;
            LogDump::LogA((char*)"SCENE TABLE size=%zu cmdmap=%zu cmds=%zu\n",
                          scriptsListSize, GlobalCommandsMap.size(), GlobalCommandsList.size());
            int idx = 0;
            for (const auto& kv : entity->ScriptsList)
            {
                if (idx >= 0x3E && idx <= 0x58)
                    LogDump::LogA((char*)"SCENE TABLE idx=%d key=%d\n", idx, (int)kv.first);
                ++idx;
            }
            for (const auto& kv : GlobalCommandsMap)
                if (kv.second >= 0x3C && kv.second <= 0x52)
                    LogDump::LogA((char*)"SCENE TABLE cmd id=%u name=%s\n", kv.second,
                                  kv.first.m_Str ? kv.first.m_Str : "(null)");
        }
    }

    if (scriptId >= scriptsListSize)
        return;
    //  Native @86A2B0 walks the merged ScriptsList's sorted key/value
    //  arrays: scriptId is the INDEX into the sorted-by-command-id
    //  entries and scriptIdA is the expected key at that index. (The
    //  previous port treated the index as a map key, so the key check
    //  almost always failed and the call silently did nothing.)
    auto it = entity->ScriptsList.begin();
    std::advance(it, scriptId);
    if (it->first != scriptIdA)
    {
        //  Port-only diagnostic (TOD_SCRIPT_CENSUS): the index/key pair that
        //  scene-wide commands are addressed by (e.g. 0x46/0x4B setpausemode)
        //  silently no-ops when the port's Scene command table drifted.
        if (std::getenv("TOD_SCRIPT_CENSUS") && scriptIdA == 0x4B)
            LogDump::LogA((char*)"SCRIPTCENSUSSCENETRIGGERMISS idx=%d key=%d actual=%d\n",
                          (int)scriptId, (int)scriptIdA, (int)it->first);
        return;
    }

    const EntityType::ScriptInfo* scriptInfo = it->second;
    //  Port-only diagnostic (TOD_SCRIPT_CENSUS): names the caller of the
    //  scene-wide commands keyed 0x4A..0x50 (setpausemode and neighbours), so a
    //  scene left paused can be traced to the exact script that paused it.
    if (std::getenv("TOD_SCRIPT_CENSUS") && it->first >= 0x4A && it->first <= 0x50)
    {
        Node* const cur = ScriptThread::CurrentScriptNode;
        const uint32_t arg0 = scriptParams ? *(const uint32_t*)scriptParams : 0u;
        LogDump::LogA((char*)"SCRIPTCENSUSSCENETRIGGER idx=%d key=%d arg0=%u "
                      "from=%p(%s,%s)\n",
                      (int)scriptId, (int)it->first, arg0, (void*)cur,
                      (cur && cur->m_Name) ? cur->m_Name : "",
                      (cur && cur->m_ScriptEntity && cur->m_ScriptEntity->TypeName.m_Str)
                          ? cur->m_ScriptEntity->TypeName.m_Str : "");
    }
#ifdef INCLUDE_FIXES
    //  Native @86A2B0 tail (@86A2FD-@86A32F) manually expands the MSVC
    //  member-function pointer stored in the 16-byte script entry:
    //  entry+0xC == 0 -> call fnptr with this+entry+4 (byte offset);
    //  entry+0xC != 0 -> vtable-adjusted this (_f8/_fC) then the same
    //  call. The host pmf deref below performs exactly that adjustment;
    //  pre-add _f4 as a BYTE offset (the old `this + _f4` scaled by
    //  sizeof(Node)). Port registrations always pass _f4 == 0 (the
    //  adjustment rides in the host pmf), so this is a no-op in
    //  practice and cannot double-count.
    ((Entity*)(reinterpret_cast<const char*>(this) + scriptInfo->_f4)->*(scriptInfo->ScriptPtr))((void*)scriptParams);
#else
    //  NOTE: this code is probably bugged so don't use it.
    if (scriptInfo->VirtualFunctionOffset)
        scriptInfo->ScriptPtr((void*)(this + (int)scriptInfo->_f4 + (int)scriptInfo->_f8), scriptParams);    //  NOTE: never used, since _fC is usually 0, same as _f4.
    else
        scriptInfo->ScriptPtr((void*)(this + (int)scriptInfo->_f4), scriptParams);
#endif
}

//  Purpose: AddScriptProperty (@869EA0) for the port helpers that keep the value
//  in a single stack word and hand its address to the script's property write.
//  Native passes that address straight to Scriptbaked::AddProperty, which copies
//  the property type's whole value out of it, so a multi-word property reads the
//  words that happen to follow the caller's local (its own frame's slack) --
//  deterministic only because the caller's frame layout is. A port local is a
//  real 4-byte object, so the same read is a stack overflow (ASan caught it on
//  the camera orientation property: QuaternionType::NotEqualTo reading word 1 of
//  a 1-word `value`). Supply the intended leading word with zeroed slack
//  instead, the same modelling choice as PollPropertyWord_869E80.
void Node::AddScriptPropertyWord(const uint32_t propertyIndex, const uint32_t value)
{
    uint32_t padded[8] = { value, 0, 0, 0, 0, 0, 0, 0 };
    AddScriptProperty(propertyIndex, padded);
}

void Node::SaveScriptData() const
{
    if (!m_ScriptEntity)
        return;

    if (m_Flags._29 || m_Flags.Volatile)
        return;

    auto dataBuffer = g_SceneSaveLoad->GetEntityDataBuffer(m_Id.Id);
    if (!dataBuffer)
        return;

    if ((m_PropertiesSlots[0] & 1) == 0)
        return;

    *dataBuffer = (m_Id.Id << 8) | (((*(uint32_t*)&m_Id >> 16) & 0x7000) - 1) & 0xF000;
    dataBuffer++;

    if (m_ScriptData && m_ScriptData->m_ScriptThread)
    {
        *dataBuffer = 1;

        const auto scriptDataSize = m_ScriptData->m_ScriptThread->WriteScriptInformation(++dataBuffer);
        dataBuffer += scriptDataSize;
    }
    else
    {
        *dataBuffer = 0;
        dataBuffer++;
    }

    g_SceneSaveLoad->SaveEntityToDataBuffer(m_Id.Id, dataBuffer);
}

void Node::SaveScriptPropertyData(const uint32_t propertyIndex, const uint32_t* param) const
{
    if (!m_ScriptEntity)
        return;

    if (m_Flags._29 || m_Flags.Volatile)
        return;

    auto dataBuffer = g_SceneSaveLoad->GetEntityDataBuffer(m_Id.Id);
    if (!dataBuffer)
        return;

    const bool isUsed = (m_Parameters[propertyIndex / 16] & (2 * (1 << (2 * propertyIndex & 15)))) != 0;
    if (!isUsed)
        return;

    const auto propertyType = m_ScriptEntity->Script->m_PropertiesList[propertyIndex].m_Info->m_PropertyType;
    *dataBuffer = (m_Id.Id << 8) | (((m_Id.BlockId - 1) << 12) & 0xF000) | ((int16_t)propertyIndex + (uint16_t)m_ScriptEntity->GetTotalProperties()) & 0xFFF;
    dataBuffer++;

    const auto propertyDataSize = propertyType->CopyNoAllocate((char*)param, (char*)dataBuffer);
    dataBuffer += propertyDataSize;

    g_SceneSaveLoad->SaveEntityToDataBuffer(m_Id.Id, dataBuffer);
}

void Node::_86BB80(const uint32_t propertyIndex, const uint32_t* param) const
{
    const auto propertyOffset = m_ScriptEntity->_86CAC0(propertyIndex);
    const uint32_t localPropertiesTotal = m_ScriptEntity->IsBaseEntity
        ? m_ScriptEntity->Parent->LocalPropertiesList.size() + m_ScriptEntity->Parent->TotalLocalProperties
        : m_ScriptEntity->LocalPropertiesList.size() + m_ScriptEntity->TotalLocalProperties;

    if (propertyOffset >= localPropertiesTotal)
        _86B560(propertyOffset - localPropertiesTotal, param);
}

void Node::FindNode_Impl(int* args)
{
    *args = (int)FindNode((const char*)args[1]);
}

void Node::ConvertFromWorldSpace(Vector4f& outPos, const Vector4f& inPos)
{
    // Convert a world point to this node's local coordinates. Native @88BC90
    // applies the inverse matrix, including translation, and preserves the input W.
    if (!m_Position)
    {
        outPos = inPos;
        return;
    }

    if (m_Id.HasQuadTree)
        m_Position->ApplyMatrixFromQuadTree();

    DirectX::XMMATRIX world;
    m_Position->GetMatrix(world);
    const DirectX::XMVECTOR point = DirectX::XMVectorSet(inPos.x, inPos.y, inPos.z, 0.f);
    const DirectX::XMVECTOR offset = DirectX::XMVectorSubtract(point, world.r[3]);
    const DirectX::XMVECTOR local = DirectX::XMVector3TransformNormal(offset, DirectX::XMMatrixTranspose(world));
    outPos = { DirectX::XMVectorGetX(local), DirectX::XMVectorGetY(local),
               DirectX::XMVectorGetZ(local), inPos.a };
}

void Node::SetWorldOrient(const Orientation& orientation)
{
    DirectX::XMMATRIX mat;
    m_Parent->GetWorldMatrix(mat);

    DirectX::XMVECTOR rotVector = DirectX::XMQuaternionRotationMatrix(mat);
    XMVectorComp(rotVector, 0) = 0.f - XMVectorComp(rotVector, 0);
    XMVectorComp(rotVector, 1) = 0.f - XMVectorComp(rotVector, 1);
    XMVectorComp(rotVector, 2) = 0.f - XMVectorComp(rotVector, 2);

    const DirectX::XMVECTOR finalRotationVector =
    {
        (orientation.z * XMVectorComp(rotVector, 0)) + (XMVectorComp(rotVector, 3) * orientation.w) + (orientation.x * XMVectorComp(rotVector, 2)) - (orientation.y * XMVectorComp(rotVector, 1)),
        (orientation.z * XMVectorComp(rotVector, 1)) + (XMVectorComp(rotVector, 3) * orientation.x) + (orientation.y * XMVectorComp(rotVector, 2)) - (orientation.w * XMVectorComp(rotVector, 2)),
        (orientation.z * XMVectorComp(rotVector, 2)) + (XMVectorComp(rotVector, 3) * orientation.y) + (orientation.w * XMVectorComp(rotVector, 1)) - (orientation.x * XMVectorComp(rotVector, 0)),
        (orientation.z * XMVectorComp(rotVector, 3)) - (XMVectorComp(rotVector, 2) * orientation.y) + (orientation.x * XMVectorComp(rotVector, 1)) - (orientation.w * XMVectorComp(rotVector, 0))
    };

    SetOrient(finalRotationVector);
}

void Node::_86B4B0(const uint32_t propertyId)
{
    //  Port-side live-node guard: loader/mission states journal
    //  markers on node words read from not-yet-initialized param
    //  slots (their VM setup has not run yet), which can hold
    //  garbage pointers instead of null (observed SIGSEGV at
    //  this=0xbe178d50 on the New Game loader path). Native
    //  slots are initialized by the VM setups upstream.
    //  IsLiveRegisteredNode compares pointers only (no deref).
    if (!IsLiveRegisteredNode(this))
        return;

    if (m_Flags.HasFragment || m_Flags.Volatile)
        return;

    //  Native indexes the script property list unchecked; guard the
    //  port the same way as GetEntityPropertyValue (journaling a
    //  property this node's type does not have is a no-op). Observed
    //  abort: Proc_78D3F0 marker(7) on 1-property MainMissions nodes.
    if (!m_ScriptEntity || !m_ScriptEntity->Script ||
        propertyId >= m_ScriptEntity->Script->m_PropertiesList.size())
        return;

    const unsigned int block = 2 * (propertyId & 15);
    uint32_t* propertyParamValue = &m_Parameters[propertyId / 16];
    const unsigned int slot = *propertyParamValue >> block;
    const uint32_t* scriptPropertyValue = &m_Parameters[m_ScriptEntity->Script->m_PropertiesList[propertyId].m_Offset];

    //  NOTE: check if this property should be saved/added to rewind?
    if ((slot & 3) != 3)
    {
        if ((slot & 1) == 0 && Scene::RewindBuffer2DataPtr)
            _86A930(propertyId, scriptPropertyValue, propertyParamValue, 1 << block);
        if ((slot & 2) == 0)
            _86AA10(propertyId, scriptPropertyValue, propertyParamValue, 2 * (1 << block));
    }
}

void Node::_86A930(const int size, const uint32_t* value, uint32_t* const outval, const int a4) const
{
    //  Port guard: nodes created without a full script setup (and
    //  nodes whose base entity type has no Script) must not crash
    //  the rewind-buffer property write. Native assumes a complete
    //  VM script; skip the record when the property type is missing.
    if (!m_ScriptEntity || !Scene::RewindBuffer2DataPtr)
        return;
    EntityType* ent = m_ScriptEntity->IsBaseEntity ? m_ScriptEntity->Parent : m_ScriptEntity;
    if (!ent || !ent->Script || size < 0 ||
        (size_t)size >= ent->Script->m_PropertiesList.size() ||
        !ent->Script->m_PropertiesList[size].m_Info)
        return;
    *Scene::RewindBuffer2DataPtr++ =
        ((m_Id.Id << 8) | ((*(short*)&m_Id & 0x7000) - 1) & 0xF000) |
        ((short)size + (short)ent->LocalPropertiesList.size() + (short)ent->TotalLocalProperties) & 0xFFF;
    Scene::RewindBuffer2DataPtr += ent->Script->m_PropertiesList[size].m_Info->m_PropertyType->CopyNoAllocate((char*)value, (char*)Scene::RewindBuffer2DataPtr);
    if (((int)Scene::SceneInstance->m_RewindBuffer2->BufferData + 4 * Scene::SceneInstance->m_RewindBuffer2->ChunksTotal - (int)Scene::RewindBuffer2DataPtr) < 0x4000)
        Scene::SceneInstance->m_RewindBuffer2->_8AA1F0(&Scene::RewindBuffer2DataPtr);

    *outval |= a4;
}

void Node::_86AA10(const int propertyId, const uint32_t* value, uint32_t* const outval, const int a4) const
{
    int* buffptr = g_SceneSaveLoad->GetEntityDataBuffer(m_Id.Id);
    if (buffptr && m_ScriptEntity && m_ScriptEntity->Script && propertyId >= 0 &&
        (size_t)propertyId < m_ScriptEntity->Script->m_PropertiesList.size() &&
        m_ScriptEntity->Script->m_PropertiesList[propertyId].m_Info)
    {
        DataType* propertyType = m_ScriptEntity->Script->m_PropertiesList[propertyId].m_Info->m_PropertyType;
        EntityType* entityType = m_ScriptEntity->IsBaseEntity ? m_ScriptEntity->Parent : m_ScriptEntity;

        buffptr++[0] = (m_Id.Id << 8) | (m_Id.BlockId - 1) & 0xF000 | ((short)propertyId + (short)entityType->LocalPropertiesList.size() + (short)entityType->TotalLocalProperties) & 0xFFF;
        const int propertynewsize = propertyType->CopyNoAllocate((const char*)value, (char*)(++buffptr));
        g_SceneSaveLoad->SaveEntityToDataBuffer(m_Id.Id, &buffptr[4 * propertynewsize]);
    }

    *outval |= a4;
}

void Node::RotateLocalX(const float x)
{
    const Orientation orient = &m_Position->m_Orientation ? m_Position->m_Orientation : BuiltinType::Orient;
    const float halfnegx = x * -0.5f;
    const float cosneghalfx = cosf(halfnegx);
    const float sinneghalfx = sinf(halfnegx);

    const Orientation newOrient =
    {
        (orient.w * cosneghalfx) + (orient.z * sinneghalfx),
        (orient.x * cosneghalfx) - (orient.y * sinneghalfx),
        (orient.y * cosneghalfx) + (orient.x * sinneghalfx),
        (orient.z * cosneghalfx) - (orient.w * sinneghalfx)
    };

    SetOrient(newOrient);
}

void Node::RotateLocalY(const float y)
{
    const Orientation orient = &m_Position->m_Orientation ? m_Position->m_Orientation : BuiltinType::Orient;
    const float halfnegy = y * -0.5f;
    const float cosneghalfy = cosf(halfnegy);
    const float sinneghalfy = sinf(halfnegy);

    const Orientation newOrient =
    {
        (orient.w * cosneghalfy) + (orient.z * sinneghalfy),
        (orient.x * cosneghalfy) + (orient.y * sinneghalfy),
        (orient.y * cosneghalfy) - (orient.w * sinneghalfy),
        (orient.z * cosneghalfy) - (orient.x * sinneghalfy)
    };

    SetOrient(newOrient);
}

void Node::RotateLocalZ(const float z)
{
    const Orientation orient = &m_Position->m_Orientation ? m_Position->m_Orientation : BuiltinType::Orient;
    const float halfnegz = z * -0.5f;
    const float cosneghalfz = cosf(halfnegz);
    const float sinneghalfz = sinf(halfnegz);

    const Orientation newOrient =
    {
        (orient.w * cosneghalfz) + (orient.x * sinneghalfz),
        (orient.x * cosneghalfz) + (orient.w * sinneghalfz),
        (orient.y * cosneghalfz) - (orient.z * sinneghalfz),
        (orient.z * cosneghalfz) - (orient.y * sinneghalfz)
    };

    SetOrient(newOrient);
}

void Node::ConvertToWorldSpace(Vector4f& outPos, const Vector4f& inPos)
{
    // Transform a local point for movement and camera scripts using all three axes.
    DirectX::XMMATRIX world;
    GetWorldMatrix(world);
    const auto point = DirectX::XMVectorSet(inPos.x, inPos.y, inPos.z, 1.f);
    const auto result = DirectX::XMVector4Transform(point, world);
    outPos = { DirectX::XMVectorGetX(result), DirectX::XMVectorGetY(result),
               DirectX::XMVectorGetZ(result), inPos.a };
}

void Node::SetRotationX(const float x)
{
    const Orientation orient =
    {
        sinf(x * -0.5f),
        0,
        0,
        cosf(x * -0.5f)
    };

    SetOrient(orient);
}

void Node::SetRotationY(const float y)
{
    const Orientation orient =
    {
        0,
        sinf(y * -0.5f),
        0,
        cosf(y * -0.5f)
    };

    SetOrient(orient);
}

void Node::SetRotationZ(const float z)
{
    const Orientation orient =
    {
        0,
        0,
        sinf(z * -0.5f),
        cosf(z * -0.5f)
    };

    SetOrient(orient);
}

void Node::TouchThisPivot(const int)
{
    _484CC0(0);
}

void Node::IsSuspended(bool* suspended) const
{
    *suspended = m_ScriptData &&
        m_ScriptData->m_ScriptThread &&
        m_ScriptData->m_ScriptThread->m_ThreadFlags.Suspended != false;
}

void Node::IsDisabled(bool* disabled) const
{
    *disabled = m_Flags._16 | m_Flags.Disable;
}

const int Node::GetUserType() const
{
    return m_QuadTree ? m_QuadTree->m_UserType : NULL;
}

const char Node::GetLod() const
{
    return m_QuadTree ? m_QuadTree->m_Lod : NULL;
}

const short Node::GetOrder() const
{
    return m_Order;
}

void Node::SetOrder(const short order)
{
    m_Order = order;

    if (m_Parent)
    {
        SetChildrenPositionToSame();
        SetParent(m_Parent);
    }
}

void Node::SetChildrenPositionToSame()
{
    if (!m_Position || m_Position->m_Owner != this)
    {
        m_Position = nullptr;
        for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
            child->SetEntityPositionRecursively(nullptr);
    }

    SetAndUpdateChildrenAuxQuadTree(nullptr);

    if (m_Parent->m_FirstChild == this)
    {
        m_Parent->m_FirstChild = m_NextSibling;
        m_Parent = nullptr;
    }
    else
    {
        Node* parentsfirstchild = m_Parent->m_FirstChild;
        Node* parentssibling = parentsfirstchild ? parentsfirstchild->m_NextSibling : nullptr;

        if (parentssibling)
        {
            //  Port guard: a cyclic sibling list would spin here forever.
            int siblingGuard = 0;
            while (parentssibling != this)
            {
                parentsfirstchild = parentssibling;
                parentssibling = parentssibling->m_NextSibling;
                if (!parentssibling || ++siblingGuard > 100000)
                    return;
            }

            parentsfirstchild->m_NextSibling = parentssibling->m_NextSibling;
            m_Parent = nullptr;
        }
    }
}

//  @8A3680: AuxQuadTree::RefreshAllChildren - refreshes a tree and then every tree in its
//  first-sibling/next-sibling chain. Kept local because AuxQuadTree.h is outside this port's
//  reimplementation set.
static void RefreshAuxQuadTreeAndChildren(AuxQuadTree* qdtree)
{
    qdtree->_8A3320();

    for (AuxQuadTree* child = qdtree->m_FirstSibling; child; child = child->m_NextSibling)
        RefreshAuxQuadTreeAndChildren(child);
}

void Node::SetAndUpdateChildrenAuxQuadTree(AuxQuadTree* qdtree)
{
    //  @88D1E0: if this node owns an aux quad tree, update it against 'qdtree'
    //  and refresh the tree plus all of its siblings (@8A3680). Otherwise
    //  recurse into children.
    if (m_QuadTree)
    {
        //  Native @8A6000 (this=m_QuadTree, arg='qdtree'; sole caller
        //  @88D1F4) is a SecuROM slot thunk (jmp [0x12B04DC] =
        //  0x1312070, CB86D0 VM) with no plaintext body. Its reachable
        //  semantics were captured at runtime 2026-12-12 (dbg_tod5:
        //  4854 hits, arg always nullptr from this walk): with a null
        //  qdtree it sets m_Bounds.a = 10000.0f and m_UserType
        //  bit31-set/bit28-clear -- see AuxQuadTree::_8A6000. The
        //  refresh below is the separate native @8A3680 call.
        m_QuadTree->_8A6000(qdtree);
        RefreshAuxQuadTreeAndChildren(m_QuadTree);
    }
    else
    {
        for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
            child->SetAndUpdateChildrenAuxQuadTree(qdtree);
    }
}

void Node::SetEntityPositionRecursively(NodeMatrix* position)
{
    if (!m_Position || m_Position->m_Owner != this)
    {
        m_Position = position;
        for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
            child->SetEntityPositionRecursively(position);
    }
}

const int Node::GetRenderOrderGroup() const
{
    return m_Flags.RenderOrderGroup;
}

void Node::SetRenderOrderGroup(int renderordergroup)
{
    if (renderordergroup > -1)
    {
        if (renderordergroup > 4)
            renderordergroup = 4;
    }
    else
        renderordergroup = -1;

    m_Flags.RenderOrderGroup = renderordergroup;
    m_Id._3 = true;
}

const bool Node::ShouldDisableOnCutscene() const
{
    return m_Flags.DisabledOnCutscene;
}

void Node::SetShouldDisableOnCutscene(const bool disable)
{
    m_Flags.DisabledOnCutscene = disable;
}

const int Node::GetRepresentation() const
{
    int representation = m_Position != nullptr;

    if (m_QuadTree)
        representation |= 2;

    if (m_Flags.HasFragment)
        representation |= 4;

    return representation;
}

//  Scene-node quaternions are stored XYZW in memory (identity
//  0,0,0,1), despite the Orientation fields being named w,x,y,z
//  (see ApplyMatrixFromQuadTree). Writers/readers that build or
//  consume semantic (w,x,y,z) values must permute at the storage
//  boundary; authored data loaded by memcpy is already stored-form.
static Orientation OrientStoredFromSemantic(const Orientation& o)
{
    return { o.x, o.y, o.z, o.w };
}

static Orientation OrientSemanticFromStored(const Orientation& s)
{
    return { s.z, s.w, s.x, s.y };
}

void Node::GetOrient(Orientation& orientation) const
{
    orientation = m_Position ? OrientSemanticFromStored(m_Position->m_Orientation)
                             : BuiltinType::Orient;
}

const bool Node::ShouldUseAuxQuadTree() const
{
    return m_QuadTree ? (m_QuadTree->field_4D >> 6) & 1 : false;
}

void Node::SetShouldUseAuxQuadTree(const bool use)
{
    if (!m_QuadTree)
        return;

    const bool flag = (m_QuadTree->field_4D >> 6) & 1;
    StoreProperty(5, &flag, tTRUTH);
    m_QuadTree->SetIsUsed(use);
}

const char* const Node::GetName() const
{
    return m_Name ? m_Name : nullptr;
}

void Node::SetName(const char* const name)
{
    if (m_Name)
        delete[] m_Name;

    if (!name)
        return;

    //  Sized to the actual string: the previous fixed 53-byte buffer
    //  overflowed on longer node names in overdose.main, corrupting
    //  heap metadata detected at the next allocation (trace70:
    //  malloc invalid size in SetName during scene load).
    m_Name = new char[strlen(name) + 1];
    strcpy(m_Name, name);
}

const float Node::GetLodThreshold() const
{
    return m_QuadTree ? (m_QuadTree->m_LodThreshold * 0.005f) : 0.f;
}

void Node::SetLodThreshold(float threshold)
{
    if (!m_QuadTree)
        return;

    const float thresholdcurrent = (float)m_QuadTree->m_LodThreshold * 0.005f;
    StoreProperty(8, &thresholdcurrent, tNUMBER);

    threshold = clamp<float>(threshold, 0.f, 1.f);

    m_QuadTree->m_LodThreshold = (char)(threshold * 200.0f);
    UpdateQuadTreeLodThreshold();
}

void Node::UpdateQuadTreeLodThreshold()
{
    AuxQuadTree* qdt = m_QuadTree;
    if (qdt->m_LodThreshold == 24 && (qdt->m_FadeThreshold == 3) && !m_Flags.LSR)
    {
        qdt->m_LodThreshold = 60;
        SetFlags(m_Flags.m_Flags & 0xEFF | 0x100);
    }
}

const float Node::GetFadeThreshold() const
{
    return m_QuadTree ? ((float)m_QuadTree->m_FadeThreshold * 0.009f) : 0.f;
}

void Node::SetFadeThreshold(float threshold)
{
    if (!m_QuadTree)
        return;

    const float fadethreshold = (float)m_QuadTree->m_FadeThreshold * 0.009f;
    StoreProperty(9, &fadethreshold, tNUMBER);

    threshold = clamp<float>(threshold, 0.f, 1.f);

    m_QuadTree->m_FadeThreshold = (char)(threshold * 100.0f);
    UpdateModelFadeThreshold();
}

void Node::UpdateModelFadeThreshold()
{
    if (!m_ScriptEntity)
        return;

    EntityType* script = m_ScriptEntity;
    while (tModel != script)
    {
        script = script->Parent;
        if (!script)
            return;
    }

    if (m_Flags.FRR)
        return;

    if (!m_QuadTree || ((float)m_QuadTree->m_FadeThreshold * 0.009f) < 0.12f)
    {
        m_QuadTree->m_SlowFade = true;
        m_QuadTree->m_FadeThreshold = 11;
        SetFlags(m_Flags.m_Flags & 0x7FF | 0x800);  //  NOTE: set 'FRR' flag to true.
    }
}

const bool Node::ShouldSlowFade() const
{
    return m_QuadTree ? m_QuadTree->m_SlowFade : false;
}

void Node::SetShouldSlowFade(const bool slowfade)
{
    if (m_QuadTree)
        m_QuadTree->m_SlowFade = slowfade;
}

const float Node::GetTraverseDistance() const
{
    return m_QuadTree ? m_QuadTree->m_TraverseDistance : 0.f;
}

void Node::SetTraverseDistance(const float distance)
{
    if (!m_QuadTree)
        return;

    if (distance < 0)
        m_QuadTree->m_TraverseDistance = 0;

    if (distance > 65535)
        m_QuadTree->m_TraverseDistance = -1;
    else
        m_QuadTree->m_TraverseDistance = (short)distance;
}

Entity* Node::GetScene() const
{
    return Scene::SceneInstance;
}

Entity* Node::GetFirstChild() const
{
    return m_FirstChild;
}

Entity* Node::GetNextSibling() const
{
    return m_NextSibling;
}

const float Node::GetLodDistance() const
{
    return m_QuadTree ? sqrtf((float)(unsigned int)m_QuadTree->m_LodDistance) : 0.f;
}

const float Node::GetLodFade() const
{
    return m_QuadTree ? m_QuadTree->m_LodFade * (1.f / 255.f) : 0.f;
}

const bool Node::GetIsTaggedForUnload() const
{
    Folder_* parentfolder = FindParentFolder();
    if (!parentfolder || parentfolder == this)
        return false;
    else
        return parentfolder->m_TaggedForUnload;
}

Folder_* Node::FindParentFolder() const
{
    Node* node = (Node*)this;
    while (true)
    {
        if (!node)
        {
            node = node->m_Parent;
            if (!node)
                return nullptr;

            continue;
        }

        EntityType* folderscript = m_ScriptEntity;
        if (!folderscript)
        {
            node = node->m_Parent;
            if (!node)
                return nullptr;

            continue;
        }

        while (folderscript != tFolder)
        {
            folderscript = folderscript->Parent;
            if (!folderscript)
            {
                node = node->m_Parent;
                if (!node)
                    return nullptr;
            }
        }

        if (!node->m_Parent || ((Folder_*)node)->GetBlockId() > 0)
            return (Folder_*)node;

        node = node->m_Parent;
        if (!node)
            return nullptr;
    }
}

const int Node::GetUniqueId0() const
{
    return m_Fragment ? m_Fragment->m_UniqueId.m_Id.m_Id1 : NULL;
}

void Node::SetUniqueId0(const int id)
{
    if (m_Fragment)
        m_Fragment->m_UniqueId.m_Id.m_Id1 = id;
}

const int Node::GetUniqueId1() const
{
    return m_Fragment ? m_Fragment->m_UniqueId.m_Id.m_Id2 : NULL;
}

void Node::SetUniqueId1(const int id)
{
    if (m_Fragment)
        m_Fragment->m_UniqueId.m_Id.m_Id2 = id;
}

void Node::SetUserType(const int type)
{
    if (m_QuadTree)
    {
        StoreProperty(6, &m_QuadTree->m_UserType, tINTEGER);
        m_QuadTree->m_UserType ^= (type ^ m_QuadTree->m_UserType) & 0xFFFFFF;
    }
}

const char* const Node::GetIgnoreList() const
{
    if (!m_Collision)
        return nullptr;

    if (!m_Collision->m_CollisionProbesList.size())
        return IgnoredCollisionNodes.m_Str;

    char buffer[12] = {};
    for (unsigned int i = 0; i < m_Collision->m_CollisionProbesList.size(); ++i)
    {
        if (!m_Collision->m_CollisionProbesList[i])
            continue;

        sprintf(buffer, "%010d;", m_Collision->m_CollisionProbesList[i]->m_Id.Id);
        IgnoredCollisionNodes.Append(buffer);

        memset(buffer, NULL, 12);
    }

    return IgnoredCollisionNodes.m_Str;
}

//  Helper utility function to convert number string into actual number compatible with entity ID.
static inline uint32_t NumberStringToNumber(const char* str)
{
    return (
        1'000'000'000 * (*str - 8) +
        100'000'000 * (*str - 7) +
        10'000'000 * ((*str - 6) - 48) +
        1'000'000 * ((*str - 5) - 48) +
        100'000 * ((*str - 4) - 48) +
        10'000 * ((*str - 3) - 48) +
        1'000 * ((*str - 2) - 48) +
        100 * ((*str - 1) - 48) +
        10 * (*str - 48) +
        str[1] - 48 -
        0x1E1A3000
    );
}

void Node::SetIgnoreList(const char* list)
{
    if (!m_Collision || !list)
        return;

    m_Collision->m_CollisionProbesList.clear();
    const size_t listlen = strlen(list);
    const size_t blocksize = 11;

    if (listlen < blocksize)
        return;

    auto listMutable = const_cast<char*>(list);
    listMutable += 8;
    for (uint32_t i = listlen / blocksize; i; --i)
    {
        const uint32_t entityId = NumberStringToNumber(listMutable);
        if (entityId != 0x2D05E000)
            m_Collision->AddNode(g_AssetManager->FindEntityById(entityId - 0x2D05E000));
        listMutable += 11;
    }
}

void Node::Move(const Vector4f& pos)
{
    SetNewPos(pos);
}

void Node::SetNewPos(const Vector4f& pos)
{
    Vector4f nodepos;
    GetPos(nodepos);

    SetPos({ nodepos.x + pos.x, nodepos.y + pos.y, nodepos.z + pos.z, nodepos.a });
}

void Node::MoveLocal(const Vector4f& pos)
{
    MoveLocal_Impl(pos);
}

void Node::MoveLocal_Impl(const Vector4f& pos)
{
    //  @4836D0: normalises this node's orientation, rotates the local offset 'pos'
    //  by it and adds the rotated offset to the current position.
    const Orientation orient = m_Position ? m_Position->m_Orientation : BuiltinType::Orient;

    const float orientLen = sqrtf(
        (orient.w * orient.w) + (orient.x * orient.x) +
        (orient.y * orient.y) + (orient.z * orient.z));
    const float invLen = orientLen != 0.f ? 1.f / orientLen : 0.f;

    //  Rotate v by the unit quaternion q: v' = v + w*t + q.xyz x t, t = 2*(q.xyz x v).
    const float qw = orient.w * invLen;
    const float qx = orient.x * invLen;
    const float qy = orient.y * invLen;
    const float qz = orient.z * invLen;

    const float tx = 2.f * ((qy * pos.z) - (qz * pos.y));
    const float ty = 2.f * ((qz * pos.x) - (qx * pos.z));
    const float tz = 2.f * ((qx * pos.y) - (qy * pos.x));

    const Vector4f offset =
    {
        pos.x + (qw * tx) + ((qy * tz) - (qz * ty)),
        pos.y + (qw * ty) + ((qz * tx) - (qx * tz)),
        pos.z + (qw * tz) + ((qx * ty) - (qy * tx)),
        0.f
    };

    Vector4f currentPos;
    GetPos(currentPos);

    SetPos({
        currentPos.x + offset.x,
        currentPos.y + offset.y,
        currentPos.z + offset.z,
        currentPos.a
    });
}

void Node::GetBlockIdBelow(int* outBlockId) const
{
    *outBlockId = m_Id.BlockId - 1;

    if (!m_ScriptEntity)
        return;

    EntityType* folderent = m_ScriptEntity;
    while (tFolder != folderent)
    {
        folderent = folderent->Parent;
        if (!folderent)
            return;
    }

    const int32_t folderBlockId = reinterpret_cast<const Folder_*>(this)->GetBlockId();
    if (folderBlockId)
        *outBlockId = folderBlockId;
}

void Node::GetBlockId(int* outBlockId) const
{
    *outBlockId = m_Id.BlockId;
}

void Node::SetOrientFast_Impl(const Orientation& orient)
{
    if (!m_Position)
        return;

    if (m_Position->m_Owner != this)
        return;

    const Orientation currentStored = OrientSemanticFromStored(m_Position->m_Orientation);
    const float deltaW = fabsf(orient.w - currentStored.w);
    const float deltaX = fabsf(orient.x - currentStored.x);
    const float deltaY = fabsf(orient.y - currentStored.y);
    const float deltaZ = fabsf(orient.z - currentStored.z);
    float deltaMin = 0;

    //  NOTE: maybe a better way to do this? Minimum out of four.
    if (deltaW >= 0)
        deltaMin = deltaW;

    if (deltaMin <= deltaX)
        deltaMin = deltaX;

    if (deltaMin <= deltaY)
        deltaMin = deltaY;

    if (deltaMin <= deltaZ)
        deltaMin = deltaZ;

    if (0 < deltaMin)
    {
        const Orientation stored = OrientStoredFromSemantic(orient);
        StoreProperty(4, &m_Position, tQUATERNION);
        if (m_Collision)
            m_Collision->m_Orientation = stored;

        m_Position->m_Orientation = stored;
    }
}

void Node::FastSetOrient(const Orientation& orient)
{
    SetOrientFast_Impl(orient);
}

void Node::SetPosFast_Impl(const Vector4f& pos)
{
    if (!m_Position)
        return;

    if (m_Position->m_Owner != this)
        return;

    if (m_Position->m_Position == pos)
        return;

    StoreProperty(3, &m_Position->m_Position, tVECTOR);
    if (m_Collision)
    {
        const float dist =
            ((pos.z - m_Collision->m_Position.z) * (pos.z - m_Collision->m_Position.z)) +
            ((pos.y - m_Collision->m_Position.y) * (pos.y - m_Collision->m_Position.y)) +
            ((pos.x - m_Collision->m_Position.x) * (pos.x - m_Collision->m_Position.x));
        if (dist > 100)
            m_Collision->m_Position = { pos.x, pos.y, pos.z };
    }

    m_Position->m_Position = pos;
}

void Node::PurgeNames(const int dummy)
{
    PurgeNames_Impl(false);
}

void Node::PurgeNames_Impl(bool onlyChildren)
{
    if (m_Flags.PurgeNames)
        onlyChildren = true;

    if (onlyChildren)
        delete[] m_Name;

    for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
        PurgeNames_Impl(onlyChildren);
}

void Node::ResetIgnoreList()
{
    if (!m_Collision)
        return;

    const char* const ignorelist = GetIgnoreList();
    StoreProperty(7, &ignorelist, tSTRING);

    m_Collision->m_CollisionProbesList.clear();
}

void Node::ForceLodCalculation()
{
    if (m_QuadTree)
        m_QuadTree->UpdateLodDistance();
}

void Node::GetPlatform(int* args) const
{
    //  @88C860: `movl $0,(%eax); ret 4` -- the PC build writes platform
    //  id 0 unconditionally. (The old PlatformNumber[] table with
    //  PLATFORM_PC/PS2/XBOX branches was invented; on Linux none of
    //  those macros matched and *args was left untouched.)
    *args = 0;
}

void Node::GetScreenSize(Vector3f& size) const
{
    ScreenResolution resolution;
    g_GfxInternal->GetScreenResolution(resolution);

    size = { (float)resolution.x, (float)resolution.y, 0 };
}

void Node::GetSharedProbe(CollisionProbe** probe) const
{
    *probe = Scene::SceneInstance->m_SharedProbe;
}

void Node::GetCurrentCamera(Camera** camera) const
{
    *camera = Scene::SceneInstance->m_ActiveCamera;
}

void Node::SetCurrentCamera(Camera** camera) const
{
    Scene::SceneInstance->m_GameCamera = *camera;
    Scene::SceneInstance->StoreGameCamera();
}

void Node::CreateNode(int* args) const
{
    *args = (int)DataType::GetScriptEntityByName((const char*)args[1])->CreateNode();
}

void Node::CommitCollision()
{
    if (m_Collision)
        m_Collision->CommitCollision();
}

void Node::SetSafePos(const Vector4f& pos, const Orientation& orient)
{
    if (!m_Collision)
        return;

    m_Collision->m_SafePosition = { pos.x, pos.y, pos.z };
    m_Collision->m_SafeOrientation = orient;
}

void Node::Rotate(float* args)
{
    Orientation rot = *(Orientation*)args;
    Rotate_Impl(rot);
}

void Node::RotateX(const float* args)
{
    RotateX_Impl(args[0]);
}

void Node::RotateY(const float* args)
{
    RotateY_Impl(args[0]);
}

void Node::RotateZ(const float* args)
{
    RotateZ_Impl(args[0]);
}

void Node::RotateLocal(const float* args)
{
    Orientation orient = *(Orientation*)args;
    SetOrientation(orient);
}

void Node::TouchPivot(const int dummy)
{
    _484CC0(0);

    if (m_QuadTree)
        m_QuadTree->_8A3320();

    for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
    {
        child->_484CC0(0);
        child->_88D230(0);
    }
}

void Node::FastSetPos(int* args)
{
    // Script vectors carry float coordinates in integer-sized argument slots.
    float coordinates[3];
    std::memcpy(coordinates, args, sizeof(coordinates));
    FastSetPos_Impl({ coordinates[0], coordinates[1], coordinates[2], 0.f });
}

void Node::RemoveIgnoreNode(int* args)
{
    if (!m_Collision)
        return;

    const char* ignoreList = GetIgnoreList();
    StoreProperty(7, &ignoreList, tSTRING);
    m_Collision->RemoveNode((Node*)args[0]);
}

void Node::IgnoreNode(int* args)
{
    if (!m_Collision)
        return;

    const char* ignoreList = GetIgnoreList();
    StoreProperty(7, &ignoreList, tSTRING);
    m_Collision->AddNode((Node*)args[0]);
}

void Node::AnnotateSphere(int* args) const
{
    const Vector4f spherePos((float)args[0], (float)args[1], (float)args[2], 0.f);
    const int unk1 = args[3],
        unk2 = args[4],
        unk3 = args[5];

    Scene::SceneInstance->AnnotateSphere_Impl(spherePos, unk1, unk2, unk3);
}

void Node::AnnotateLine(int* args) const
{
    const Vector4f lineStart((float)args[0], (float)args[1], (float)args[2], 0.f);
    const Vector4f lineEnd((float)args[3], (float)args[4], (float)args[5], 0.f);
    const int unk1 = args[6], unk2 = args[7];

    Scene::SceneInstance->AnnotateLine_Impl(lineStart, lineEnd, unk1, unk2);
}

void Node::AnnotatePoint(int* args) const
{
    const Vector4f point((float)args[0], (float)args[1], (float)args[2], 0.f);
    const int unk1 = args[3], unk2 = args[4];

    Scene::SceneInstance->AnnotatePoint_Impl(point, unk1, unk2);
}

void Node::DestroyNode(int* args) const
{
    ((Entity*)args[0])->Destroy();
}

void Node::ResolveObjectUsingProbe(int* args) const
{
    ResolveObjectUsingProbe_Impl(this, (int*)args[0], (CollisionProbe*)args[1]);
}

void Node::ResolveObject(int* args) const
{
    ResolveObject_Impl(this, args[0]);
}

void Node::GetContactRegion(int* args) const
{
    //  @88FB40: queries the aux quad tree for a contact region (@8A63C0, taking
    //  args[0] as the contact index and args[2] as an additional filter) and
    //  appends the x/y/z of each returned point to the list(vector) in args[1],
    //  growing it through @921A90.
    //  Neither the quad-tree contact-region query nor the native script list
    //  container is ported yet (see AuxQuadTree.cpp), so there is no source of
    //  points to append. The entry condition below is all that can be kept.
    if (!m_QuadTree)
        return;
}

void Node::GetContactMaterialID(int* args) const
{
    if (m_QuadTree)
        args[0] = m_QuadTree->GetContactMaterialID(args[1]);
    else
        args[0] = 0;
}

void Node::GetContactSurfacePropFields(int* args) const
{
    if (m_QuadTree)
        args[0] = m_QuadTree->GetContactSurfacePropFields(args[1]);
    else
        args[0] = ModelAsset::DefaultSurfacePropFields;
}

void Node::GetRealNode(int* args) const
{
    if (!m_QuadTree)
        args[0] = NULL;
    else
        args[0] = (int)m_QuadTree->GetRealNode(args[1]);
}

void Node::GetContactNode(int* args) const
{
    if (!m_QuadTree)
        args[0] = NULL;
    else
        args[0] = (int)m_QuadTree->GetContactNode(args[1]);
}

void Node::GetSelfRealNode(int* args) const
{
    if (!m_QuadTree)
        args[0] = NULL;
    else
        args[0] = (int)m_QuadTree->GetRealNode(args[1]);
}

void Node::GetPeerContactPoint(int* args) const
{
    Vector4f contactpoint = BuiltinType::ZeroVector;
    if (m_QuadTree)
        contactpoint = *m_QuadTree->GetPeerContactPoint(args[3]);

    *(Vector3f*)args = { contactpoint.x, contactpoint.y, contactpoint.z };
}

void Node::GetContactPoint(int* args) const
{
    Vector4f contactpoint = BuiltinType::ZeroVector;
    if (m_QuadTree)
        contactpoint = *m_QuadTree->GetContactPoint(args[3]);

    *(Vector3f*)args = { contactpoint.x, contactpoint.y, contactpoint.z };
}

void Node::GetContactNormal(int* args) const
{
    Vector4f contactnormal = BuiltinType::ZeroVector;
    Vector4f dummy;
    if (m_QuadTree)
        contactnormal = *m_QuadTree->GetContactNormal(dummy, args[3]);

    *(Vector3f*)args = { contactnormal.x, contactnormal.y, contactnormal.z };
}

void Node::Contacts(int* args) const
{
    args[0] = m_QuadTree ? m_QuadTree->Contacts() : NULL;
}

void Node::SetContactFilter(int* args) const
{
    if (m_QuadTree)
        m_QuadTree->m_ContactFilter = args[0];
}

void Node::SetWorldPos(int* args)
{
    //  Callers pass float bit patterns in int words (script vector
    //  marshaling; cf. GetWorldOrient's int[4] buffers), so reinterpret
    //  bits instead of numerically converting the integer values.
    Vector4f pos;
    m_Parent->ConvertFromWorldSpace(pos, { *(float*)&args[0], *(float*)&args[1], *(float*)&args[2], 0.f });
    SetPos(pos);
}

void Node::GetWorldOrient(int* args) const
{
    DirectX::XMMATRIX mat;
    GetWorldMatrix(mat);
    DirectX::XMVECTOR quat = DirectX::XMQuaternionRotationMatrix(mat);

    //  Unaligned-safe store: callers pass plain int[4] buffers
    //  (e.g. camera_system State_4CE320), and a straight XMVECTOR
    //  assignment compiles to movaps, faulting on 4-byte alignment.
    DirectX::XMStoreFloat4((DirectX::XMFLOAT4*)args, quat);
}

//  Purpose: world-to-local direction conversion, the script-side body at
//  @88CA20 (@88C060 does the transform). CONTRACT: `args` is a SIX-word
//  script buffer - the caller writes the direction to convert into words
//  3..5 (float bit patterns) and reads the converted vector back from
//  words 0..2; word 3 of the result is left untouched. Passing a plain
//  vec4/float[4] therefore overruns the caller's stack slot, which is why
//  the compact script-side call sites use ConvertDirectionFromWorldSpaceV4.
void Node::ConvertDirectionFromWorldSpace(int* args) const
{
    Vector4f offset(*(float*)&args[3], *(float*)&args[4], *(float*)&args[5], 0.f);
    Vector4f dir;

    GetWorldSpaceDirection(dir, offset);

    *(Vector3f*)args = { dir.x, dir.y, dir.z };
}

//  Purpose: local-to-world direction conversion, the script-side body at
//  @88C9C0 (@88BF10 does the transform). Same six-word contract as
//  ConvertDirectionFromWorldSpace: input at words 3..5, output at 0..2.
//  Callers pass float bit patterns in int words (script vector
//  marshaling; same convention as SetWorldPos above), so reinterpret
//  bits instead of numerically converting the integer values.
void Node::ConvertDirectionToWorldSpace(int* args) const
{
    Vector4f offset(*(float*)&args[3], *(float*)&args[4], *(float*)&args[5], 0.f);
    Vector4f dir;

    GetLocalSpaceDirection(dir, offset);

    *(Vector3f*)args = { dir.x, dir.y, dir.z };
}

//  Purpose: local-to-world direction conversion for the script-side
//  reconstructions that keep the vector in a plain vec4 (words 0-2 in,
//  words 0-2 out) instead of the native six-word script buffer. Same
//  transform as ConvertDirectionToWorldSpace/@88C9C0, only the buffer
//  layout differs; it exists so those call sites do not read and write
//  three words past the end of their stack vector.
void Node::ConvertDirectionToWorldSpaceV4(int* words) const
{
    Vector4f offset(*(float*)&words[0], *(float*)&words[1], *(float*)&words[2], 0.f);
    Vector4f dir;

    GetLocalSpaceDirection(dir, offset);

    *(Vector3f*)words = { dir.x, dir.y, dir.z };
}

//  Purpose: vec4 counterpart of the native @88CA20 world-to-local
//  direction conversion (see ConvertDirectionToWorldSpaceV4).
void Node::ConvertDirectionFromWorldSpaceV4(int* words) const
{
    Vector4f offset(*(float*)&words[0], *(float*)&words[1], *(float*)&words[2], 0.f);
    Vector4f dir;

    GetWorldSpaceDirection(dir, offset);

    *(Vector3f*)words = { dir.x, dir.y, dir.z };
}

//  Purpose: apply one saved property value by raw property index
//  (@0x86A860, called by the transaction-buffer replay). The owner type
//  (base entity's Parent, else this type) defines the local-property
//  window; indices at or beyond it are forwarded to the attached script's
//  AddProperty. Otherwise the EntityType parent chain is walked by the
//  packed Total counters and the matching PropertyInfo's setter is invoked
//  through its ReturnType vtable (native +0x34).
void Node::_86A860(const int propertyIndex, const void* value)
{
    if (!m_ScriptEntity)
        return;

    EntityType* const scriptEntity = m_ScriptEntity;
    const EntityType* const owner = scriptEntity->IsBaseEntity ? scriptEntity->Parent : scriptEntity;
    if (!owner)
        return;

    const int localTotal = (int)owner->TotalLocalProperties + (int)owner->LocalPropertiesList.size();

    if (propertyIndex >= localTotal)
    {
        if (scriptEntity->Script)
            scriptEntity->Script->AddProperty(this, (const unsigned int)(propertyIndex - localTotal), (const int*)value);
        return;
    }

    EntityType* type = scriptEntity;
    EntityType::PropertyInfo* propertyInfo = nullptr;

    if (propertyIndex < 0)
    {
        const int mapped = -propertyIndex;
        while (type && mapped < (int)type->TotalGlobalProperties)
            type = type->Parent;
        if (!type)
            return;

        const int offset = mapped - (int)type->TotalGlobalProperties;
        if (offset < 0 || offset >= (int)type->GlobalPropertiesList.size())
            return;

        propertyInfo = &type->GlobalPropertiesList[offset];
    }
    else
    {
        while (type && propertyIndex < (int)type->TotalLocalProperties)
            type = type->Parent;
        if (!type)
            return;

        const int offset = propertyIndex - (int)type->TotalLocalProperties;
        if (offset < 0 || offset >= (int)type->LocalPropertiesList.size())
            return;

        propertyInfo = &type->LocalPropertiesList[offset];
    }

    if (propertyInfo->ReturnType)
        propertyInfo->ReturnType->CallSetterFunction(value, this,
            propertyInfo->Setter, propertyInfo->_f1C, propertyInfo->_f20, propertyInfo->_f24);
}

void Node::CallPropertySetter(const unsigned short propertyId, const void* data)
{
    // Matches the native setter dispatch @0x86A6C0: the mapping value (not the
    // key) is the local/global property index, it is signed, and a lookup miss
    // falls through to the attached script.
    EntityType* entityType = m_ScriptEntity->IsBaseEntity ? m_ScriptEntity->Parent : m_ScriptEntity;
    const auto propertyIndex = entityType->PropertiesMappings.find(propertyId);

    if (propertyIndex == entityType->PropertiesMappings.end())
    {
        if (m_ScriptEntity->Script)
            m_ScriptEntity->Script->AddPropertyByReference(this, propertyId, data);
        return;
    }

    EntityType* script = m_ScriptEntity;
    int mapped = static_cast<int>(static_cast<short>(propertyIndex->second));
    EntityType::PropertyInfo* scriptpropertyinfo = nullptr;

    if (mapped >= 0)
    {
        while (script && mapped < script->TotalLocalProperties)
            script = script->Parent;

        if (!script)
            return;
        const int offset = mapped - script->TotalLocalProperties;
        if (offset < 0 || offset >= (int)script->LocalPropertiesList.size())
            return;
        scriptpropertyinfo = &script->LocalPropertiesList[offset];
    }
    else
    {
        mapped = -mapped;
        while (script && mapped < static_cast<int>(script->TotalGlobalProperties))
            script = script->Parent;

        if (!script)
            return;
        const int offset = mapped - static_cast<int>(script->TotalGlobalProperties);
        if (offset < 0 || offset >= (int)script->GlobalPropertiesList.size())
            return;
        scriptpropertyinfo = &script->GlobalPropertiesList[offset];
    }

    if (scriptpropertyinfo && scriptpropertyinfo->Setter)
        scriptpropertyinfo->ReturnType->CallSetterFunction(
            data,
            this,
            scriptpropertyinfo->Setter,
            scriptpropertyinfo->_f1C,
            scriptpropertyinfo->_f20,
            scriptpropertyinfo->_f24);
}

void Node::_86B560(const uint32_t propertyIndex, const uint32_t* param) const
{
    // Built-in nodes without baked parameter storage have no script
    // property journal bits to record during scene initialization.
    if (!m_ScriptEntity || !m_Parameters || m_Flags._29 || m_Flags.Volatile)
        return;

    uint32_t* parameterValue = &m_Parameters[propertyIndex / 16];
    const size_t index = 1 << (2 * (propertyIndex & 15));

    if ((parameterValue[0] & index) == 0 || (parameterValue[0] & (2 * index)) == 0)
    {
        if (Scene::RewindBuffer2DataPtr && (parameterValue[0] & index) == 0)
            _86A930(propertyIndex, param, parameterValue, index);

        if ((parameterValue[0] & (2 * index)) == 0)
            _86AA10(propertyIndex, param, parameterValue, 2 * index);
    }
}

void Node::Rotate_Impl(const Orientation& orient)
{
    Orientation currentOrient = BuiltinType::Orient;
    Orientation newOrientation;

    if (m_Position)
        currentOrient = m_Position->m_Orientation;

    newOrientation.w = (currentOrient.w * orient.z) + (currentOrient.z * orient.w) + ((currentOrient.y * orient.x) - (currentOrient.x * orient.y));
    newOrientation.y = (currentOrient.y * orient.z) + (currentOrient.z * orient.y) + ((currentOrient.x * orient.w) - (currentOrient.w * orient.x));
    newOrientation.x = (currentOrient.x * orient.z) + (currentOrient.z * orient.x) + ((currentOrient.w * orient.y) - (currentOrient.y * orient.w));
    newOrientation.z = (currentOrient.z * orient.z) - ((currentOrient.x * orient.x) + (currentOrient.w * orient.w)) + (currentOrient.y * orient.y);

    SetOrient(newOrientation);
}

void Node::RotateX_Impl(const float orientX)
{
    const float negHalfOrientX = orientX * -0.5f;
    const float nhoxCos = cosf(negHalfOrientX);
    const float nhoxSin = sinf(negHalfOrientX);
    Orientation currentOrientation = BuiltinType::Orient;
    Orientation newOrientation;

    if (m_Position)
        currentOrientation = m_Position->m_Orientation;

    newOrientation.x = (currentOrientation.x * nhoxCos) + (currentOrientation.y * nhoxSin);
    newOrientation.w = (currentOrientation.z * nhoxSin) + (currentOrientation.w * nhoxCos);
    newOrientation.y = (currentOrientation.y * nhoxCos) - (currentOrientation.x * nhoxSin);
    newOrientation.z = (currentOrientation.z * nhoxCos) - (currentOrientation.w * nhoxSin);

    SetOrient(newOrientation);
}

void Node::RotateY_Impl(const float orientY)
{
    const float negHalfOrientY = orientY * -0.5f;
    const float nhoyCos = cosf(negHalfOrientY);
    const float nhoySin = sinf(negHalfOrientY);
    Orientation currentOrientation = BuiltinType::Orient;
    Orientation newOrientation;

    if (m_Position)
        currentOrientation = m_Position->m_Orientation;

    newOrientation.x = (currentOrientation.z * nhoySin) + (currentOrientation.x * nhoyCos);
    newOrientation.w = (currentOrientation.w * nhoyCos) - (currentOrientation.y * nhoySin);
    newOrientation.y = (currentOrientation.y * nhoyCos) + (currentOrientation.w * nhoySin);
    newOrientation.z = (currentOrientation.z * nhoyCos) - (currentOrientation.x * nhoySin);

    SetOrient(newOrientation);
}

void Node::RotateZ_Impl(const float orientZ)
{
    const float negHalfOrientZ = orientZ * -0.5f;
    const float nhozCos = cosf(negHalfOrientZ);
    const float nhozSin = sinf(negHalfOrientZ);
    Orientation currentOrientation = BuiltinType::Orient;
    Orientation newOrientation;

    if (m_Position)
        currentOrientation = m_Position->m_Orientation;

    newOrientation.w = (currentOrientation.w * nhozCos) + (currentOrientation.x * nhozSin);
    newOrientation.x = (currentOrientation.x * nhozCos) - (currentOrientation.w * nhozSin);
    newOrientation.y = (currentOrientation.z * nhozSin) + (currentOrientation.y * nhozCos);
    newOrientation.z = (currentOrientation.z * nhozCos) - (currentOrientation.y * nhozSin);

    SetOrient(newOrientation);
}

//  Standard Hamilton product for the engine's (w, x, y, z) orientation layout.
static Orientation MultiplyOrientation(const Orientation& a, const Orientation& b)
{
    return
    {
        (a.w * b.w) - (a.x * b.x) - (a.y * b.y) - (a.z * b.z),
        (a.w * b.x) + (a.x * b.w) + (a.y * b.z) - (a.z * b.y),
        (a.w * b.y) - (a.x * b.z) + (a.y * b.w) + (a.z * b.x),
        (a.w * b.z) + (a.x * b.y) - (a.y * b.x) + (a.z * b.w)
    };
}

void Node::SetOrientation(const Orientation& orient)
{
    //  @8806C0: composes this node's current orientation with the given one and
    //  passes the result to SetOrient (@88DB20). The native code expands the
    //  product through two rotation matrices; the quaternion product below is
    //  the equivalent operation.
    Orientation currentOrient;
    GetOrient(currentOrient);

    SetOrient(MultiplyOrientation(currentOrient, orient));
}

void Node::GetBlockIDBelow(int* args) const
{
    EntityType* script = m_ScriptEntity;
    const int blockId = m_Id.BlockId - 1;
    if (!script)
    {
        args[0] = blockId;
        return;
    }

    while (tFolder != script)
    {
        script = script->Parent;
        if (!script)
        {
            args[0] = blockId;
            return;
        }
    }

    const int folderBlockId = ((Folder_*)this)->GetBlockId();
    if (folderBlockId)
        args[0] = folderBlockId;
    else
        args[0] = blockId;
}

void Node::GetBlockID(int* args) const
{
    args[0] = m_Id.BlockId - 1;
}

void Node::FastSetPos_Impl(const Vector4f& pos)
{
    if (!m_Position || m_Position->m_Owner != this || m_Position->m_Position == pos)
        return;

    StoreProperty(3, &m_Position->m_Position, tVECTOR);
    if (m_Collision)
    {
        if (pos.Magnitude(m_Collision->m_Position) > 100.f)
            m_Collision->m_Position = { pos.x, pos.y, pos.z };
    }

    m_Position->m_Position = pos;
}

void Node::Project(float* args)
{
    const Vector4f inVec(args[3], args[4], args[5], 0.f);
    Vector2f projectedPos;
    Scene::SceneInstance->m_ActiveCamera->Project_Impl(projectedPos, inVec);

    *(Vector3f*)args = { projectedPos.x, projectedPos.y, 0.f };
}

void Node::HasContactFlags(int* args) const
{
    if (!m_QuadTree)
        args[0] = NULL;
    else
        args[0] = (args[2] & m_QuadTree->GetContactFlags(args[1])) != NULL;
}

void Node::GetContactFlags(int* args) const
{
    if (!m_QuadTree)
        args[0] = NULL;
    else
        args[0] = m_QuadTree->GetContactFlags(args[2]);
}

//  @8C73C0: Node::ResolveObjectUsingProbe_Impl -- the "resolveobjectusingprobe"
//  script path (@88D0A0 wraps this as (this, (int*)args[0], probe), so a1
//  carries the script integer mask in its low byte, pointer-cast).
//  Refreshes the probe (Update_Impl @8B62B0) when its m_Updated flag is clear,
//  clears the node's previous contact records (@8C5F70/@8C60C0), rebuilds the
//  collision-query descriptor with the builder _8C67A0 (which also yields the
//  query sphere), then walks the probe's cached candidates: unrelated/ignored
//  candidates and disabled owners are skipped (@8C5E70), a bounding-sphere
//  broadphase against the candidate AuxQuadTree bounds follows, and per hull
//  the world-space bounding sphere (@854130 through the candidate node's
//  matrix @88B910) is tested against the query sphere; hits are emitted as
//  contact records through _8C6170. The pseudo truncates at the _8C6170 call;
//  this port follows the asm to the end of the body (@8C7C22).
//  Native-only pieces not reproduced: the rdtsc accumulation into
//  @A3DF90/@A3DF94, the @A3AFBC-gated allocator shims (the unused 0x800
//  scratch and the 0xA0 candidate record -- the record is a stack object
//  here), and the descriptor flag word's mask of an uninitialised stack
//  dword (zero-initialised, then the same & 0xFFFA1B07 | 0x21B07 applied).
//  Access note for the splice: m_Updated/m_CachedProbes are
//  CollisionProbe-protected, so Node needs friend access to compile this.
void Node::ResolveObjectUsingProbe_Impl(const Node* node, int* a1, CollisionProbe* probe)
{
	if (!node || !node->m_Collision)
	{
		LogDump::LogA("ResolveObject() can only be used on dynamic nodes");
		return;
	}

	//  Native-layout shadow structs for data the port types do not yet model
	//  at native offsets (CollisionProbe::CachedProbe, its hint entries and
	//  the _8C67A0/_8C6170 query descriptor / candidate record).
	struct CollisionQueryDescriptor
	{
		void*				m_Entries;		//  +0x00 array of 0xA0-byte query entries
		int					m_Count;		//  +0x04
		int					m_Capacity;		//  +0x08 (seeded 8)
		unsigned int		m_Flags;		//  +0x0C
	};
	struct HintVolumeDesc
	{
		CollisionVolumeInfo**	m_Hulls;	//  +0x00
		int						m_HullCount;	//  +0x04
		uint8_t					_pad08[8];
		uint8_t					m_FilterA;	//  +0x10
		uint8_t					m_FilterB;	//  +0x11
	};
	struct HintEntry
	{
		HintVolumeDesc*			m_Desc;		//  +0x00
		Node*					m_Node;		//  +0x04
	};
	struct NativeCachedProbe
	{
		HintEntry*				m_Entries;	//  +0x00
		int						m_EntryCount;	//  +0x04
		int						field_08;
		int						field_0C;
		CollisionVolumeInfo**	m_Hulls;	//  +0x10 (single-owner mode)
		int						m_HullCount;	//  +0x14
		int						field_18;
		int						field_1C;
		Node*					m_Owner;	//  +0x20 collision-sphere node
		uint8_t					m_FilterA;	//  +0x24 (single-owner mode)
		uint8_t					m_FilterB;	//  +0x25
		uint8_t					_pad26[2];
		NativeCachedProbe*		m_Next;		//  +0x28
		NativeCachedProbe*		m_Prev;		//  +0x2C
	};
	struct ProbeCandidateRecord
	{
		Node*					m_Node;		//  +0x00
		CollisionVolumeInfo*	m_Hull;		//  +0x04
		unsigned int			m_TypeMask;	//  +0x08 packed surface/material bits
		AuxQuadTree*			m_Tree;		//  +0x0C candidate tree
		Vector4f				m_WorldSphere;	//  +0x10
		BasisMatrix34			m_Matrix;	//  +0x20 (@88B910 output)
		BasisMatrix34			m_TransposedMatrix;	//  +0x60 (@4684E0 copy)
	};
	static_assert(offsetof(NativeCachedProbe, m_Hulls) == 0x10, "cached probe layout");
	static_assert(offsetof(NativeCachedProbe, m_Owner) == 0x20, "cached probe layout");
	static_assert(offsetof(NativeCachedProbe, m_Next) == 0x28, "cached probe layout");
	static_assert(offsetof(HintVolumeDesc, m_FilterA) == 0x10, "hint desc layout");
	static_assert(sizeof(ProbeCandidateRecord) == 0xA0, "candidate record size");

	if (!probe->m_Updated)
	{
		const Vector4f zeroVec(0.f, 0.f, 0.f, 0.f);	//  @9B7084
		probe->Update_Impl(false, zeroVec, zeroVec);
	}

	AuxQuadTree* const selfTree = node->m_QuadTree;	//  node +0x30
	selfTree->ReleaseContactRecords();	//  @8C5F70
	AuxQuadTree::_8C60C0(selfTree);

	CollisionQueryDescriptor descriptor = {};
	descriptor.m_Capacity = 8;
	descriptor.m_Flags = (descriptor.m_Flags & 0xFFFA1B07u) | 0x21B07u;
	_8C8AD0((int32_t*)&descriptor);

	Vector4f querySphere;
	_8C67A0(querySphere, selfTree, (uint32_t)(uintptr_t)a1, reinterpret_cast<CollisionQueryContainer*>(&descriptor));

	//  The node's ignored-node pair (native CollisionInfo +0x68 ptr /
	//  +0x6C count; the port's m_List_1 holds it): a null pointer when the
	//  count is zero, exactly as the native passes it to @8C5E70.
	const int ignoredCount = (int)node->m_Collision->m_List_1.size();
	Node* const* const ignoredNodes = ignoredCount != 0
		? reinterpret_cast<Node* const*>(node->m_Collision->m_List_1.data()) : nullptr;

	const unsigned int mask = (unsigned int)(uintptr_t)a1;
	ProbeCandidateRecord record = {};

	for (NativeCachedProbe* cached = reinterpret_cast<NativeCachedProbe*>(probe->m_CachedProbes); cached; cached = cached->m_Next)
	{
		Node* const ownerNode = cached->m_Owner;
		AuxQuadTree* const candidateTree = ownerNode->m_QuadTree;
		record.m_Tree = candidateTree;

		if (!AuxQuadTree::IsUnrelatedCandidate(selfTree, candidateTree, ignoredNodes, ignoredCount))
			continue;

		if (((ownerNode->m_Flags.m_Flags >> 0x10) | ownerNode->m_Flags.m_Flags) & 1u)
			continue;

		const Vector4f& bounds = candidateTree->m_Bounds;	//  AuxQuadTree +0x40
		const float boundDX = bounds.x - querySphere.x;
		const float boundDY = bounds.y - querySphere.y;
		const float boundDZ = bounds.z - querySphere.z;
		const float boundRadius = bounds.a + querySphere.a;
		if (!(boundDX * boundDX + boundDY * boundDY + boundDZ * boundDZ <= boundRadius * boundRadius))
			continue;

		const bool singleMode = cached->m_HullCount != 0;
		const int entryCount = singleMode ? 1 : cached->m_EntryCount;
		for (int entryIndex = 0; entryIndex < entryCount; ++entryIndex)
		{
			Node* entryNode;
			CollisionVolumeInfo** hulls;
			int hullCount;
			bool acceptAllHulls;

			if (singleMode)
			{
				entryNode = ownerNode;
				if ((mask & cached->m_FilterA) == 0)
					continue;
				acceptAllHulls = (mask & cached->m_FilterB) != 0;
				hulls = cached->m_Hulls;
				hullCount = cached->m_HullCount;
				if (hullCount > 0x1F4)
					LogDump::LogA("Lots of hulls(%d)!! not using SPR\n", hullCount);
			}
			else
			{
				const HintEntry& entry = cached->m_Entries[entryIndex];
				entryNode = entry.m_Node;
				if (((entryNode->m_Flags.m_Flags >> 0x10) | entryNode->m_Flags.m_Flags) & 1u)
					continue;
				if ((mask & entry.m_Desc->m_FilterA) == 0)
					continue;
				acceptAllHulls = (mask & entry.m_Desc->m_FilterB) != 0;
				hulls = entry.m_Desc->m_Hulls;
				hullCount = entry.m_Desc->m_HullCount;
				//  Entry-mode hulls are tagged: strip the tag bits in place
				//  (native only does this at or below the 500-hull cap).
				if (hullCount <= 0x1F4)
				{
					for (int i = 0; i < hullCount; ++i)
						hulls[i] = reinterpret_cast<CollisionVolumeInfo*>(reinterpret_cast<uintptr_t>(hulls[i]) & ~(uintptr_t)3u);
				}
			}

			record.m_Node = entryNode;
			bool matrixFetched = false;
			bool matrixTransposed = false;
			for (int hullIndex = 0; hullIndex < hullCount; ++hullIndex)
			{
				CollisionVolumeInfo* const hull = hulls[hullIndex];
				const unsigned int packedMask = ((hull->m_TypeMask >> 0x17) & 0xFu) << 4 | ((hull->m_TypeMask >> 0xA) & 0xFu);
				if (!acceptAllHulls && (mask & packedMask) == 0)
					continue;

				if (!matrixFetched)
				{
					if (entryNode->m_Id.HasQuadTree)	//  native: byte +0x14 bit 1
						entryNode->m_Position->ApplyMatrixFromQuadTree();	//  @8923A0
					entryNode->m_Position->GetMatrix(reinterpret_cast<DirectX::XMMATRIX&>(record.m_Matrix));	//  @88B910
					matrixFetched = true;
				}

				Vector4f sphere;
				hull->GetBoundingSphere(sphere);	//  @854130

				const Vector4f& row0 = record.m_Matrix.m_Rows[0];
				const Vector4f& row1 = record.m_Matrix.m_Rows[1];
				const Vector4f& row2 = record.m_Matrix.m_Rows[2];
				const Vector4f& row3 = record.m_Matrix.m_Rows[3];
				Vector4f worldSphere;
				worldSphere.x = row0.x * sphere.x + row1.x * sphere.y + row2.x * sphere.z + row3.x;
				worldSphere.y = row0.y * sphere.x + row1.y * sphere.y + row2.y * sphere.z + row3.y;
				worldSphere.z = row0.z * sphere.x + row1.z * sphere.y + row2.z * sphere.z + row3.z;
				worldSphere.a = sphere.a;

				const float dx = worldSphere.x - querySphere.x;
				const float dy = worldSphere.y - querySphere.y;
				const float dz = worldSphere.z - querySphere.z;
				const float radiusSum = worldSphere.a + querySphere.a;
				if (!(dx * dx + dy * dy + dz * dz <= radiusSum * radiusSum))
					continue;

				if (!matrixTransposed)
				{
					record.m_TransposedMatrix = record.m_Matrix;
					TransposeBasisMatrix34(record.m_TransposedMatrix);	//  @4684E0
					record.m_TransposedMatrix.m_Rows[3] = { 0.f, 0.f, 0.f, 1.f };	//  @9B70D4
					matrixTransposed = true;
				}

				record.m_TypeMask = packedMask;
				record.m_Hull = hull;
				record.m_WorldSphere = worldSphere;
				_8C6170((const uint8_t*)&record, (const uint32_t*)&descriptor);
			}
		}
	}

	if (descriptor.m_Entries && (descriptor.m_Flags & 0x100u))
		MemoryManager::ReleaseMemory(descriptor.m_Entries, 0);
}


void Node::ResolveObject_Impl(const Node* node, const int a2)
{
	//  @8C7C30 (body 0x8C7C30-0x8C882E): resolve a dynamic node against the
	//  collision world using the node's own AuxQuadTree, with a2 as the
	//  collision-type mask.  Builds a query sphere/descriptor from the
	//  node's quad tree (@8C67A0), clears the node's previous contact
	//  records, seeds the main QuadTree (@488D30) with the node's bounds,
	//  then walks every candidate entry (@488880/@488360), filtering by
	//  IsUnrelatedCandidate (@8C5E70) and bounds distance.  For each
	//  candidate-attached item (count @8A6470 / item @8A64B0 on the entry)
	//  it resolves the real model/placeholder node, obtains that pivot's
	//  collision-volume list (probe walk @8BD890/@8BC640/@8BB260/@8C5190,
	//  model pivot list @884860, or placeholder collision pivot @891180),
	//  and for every surface whose bounding sphere overlaps the query
	//  sphere builds a contact record through @8C6170.  The rdtsc timing
	//  accumulation (@A3DF90/@A3DF94) only feeds native performance
	//  counters, so it is a documented no-op here, per the Update_Impl
	//  convention in CollisionProbe.cpp.
	if (!node->m_Collision)
	{
		LogDump::LogA("ResolveObject() can only be used on dynamic nodes");
		return;
	}

	//  Query descriptor passed to the builder: {tag, 0, capacity 8, flags}.
	//  Native flags word: (uninitialised & 0xFFFA1B07) | 0x21B07 (the
	//  0x100 bit is already set by 0x21B07, so the native `or 0x100`
	//  block is unreachable; the uninitialised high bits are not
	//  reproduced port-side).
	uint32_t descriptor[4] = { 0, 0, 8, 0x21B07u };
	_8C8AD0((int32_t*)descriptor); // @8C8AD0, ECX = &descriptor

	AuxQuadTree* const selfTree = node->m_QuadTree;
	Vector4f querySphere;
	_8C67A0(querySphere, selfTree, (uint32_t)a2, reinterpret_cast<CollisionQueryContainer*>(descriptor)); // @8C67A0 builder

	//  0xA0-byte scratch context for the contact-record builder:
	//  [0] target node, [1] surface, [2] surface type mask,
	//  [3] current candidate item, [4..7] world contact point (+sphere
	//  radius in [7]), +0x20 world matrix, +0x60 transposed matrix copy.
	//  Native allocation tries the SCRATCHPAD allocator (@A3AFDC =
	//  AllocatorsList[7]) then TEMP (@A3AFD4 = AllocatorsList[5]), both
	//  gated on MemoryManager::Released (@A3AFBC); the filename argument
	//  is the unrecovered string @9B3356 there, __FILE__ here per port
	//  convention.
	uint32_t* ctx = nullptr;
	if (!MemoryManager::Released)
		ctx = (uint32_t*)MemoryManager::AllocatorsList[SCRATCHPAD]->Allocate(0xA0, __FILE__, 0);
	if (!ctx && !MemoryManager::Released)
		ctx = (uint32_t*)MemoryManager::AllocatorsList[TEMP]->Allocate(0xA0, __FILE__, 0);

	selfTree->ReleaseContactRecords(); // @8C5F70
	AuxQuadTree::_8C60C0(selfTree); // @8C60C0

	const Vector4f selfBounds = selfTree->m_Bounds;
	const float selfRadius = selfBounds.a;

	//  Native CollisionInfo ignore list: array pointer at +0x68, count at
	//  +0x6C (only read when the count is non-zero, matching the native
	//  conditional load).
	Node* const* ignoreNodes = nullptr;
	const int ignoreCount = *(const int*)((const char*)node->m_Collision + 0x6C);
	if (ignoreCount != 0)
		ignoreNodes = *(Node* const* const*)((const char*)node->m_Collision + 0x68);

	//  Native SeedBox call passes only centre/extents and relies on the
	//  traversal mask already stored in QuadTreeInfo::field_20 by the
	//  builder; the port's SeedBox takes the mask explicitly, so a2 (the
	//  mask handed to the builder) is passed here.
	Scene::MainQuadTree->SeedBox(selfBounds, { selfRadius, selfRadius, selfRadius, 0.f }, a2);

	for (AuxQuadTree* entry = Scene::MainQuadTree->GetFirstNode(); entry;
	     entry = Scene::MainQuadTree->GetNextNode(entry))
	{
		if (!AuxQuadTree::IsUnrelatedCandidate(selfTree, entry, ignoreNodes, ignoreCount))
			continue;

		const Vector4f entryBounds = entry->m_Bounds;
		const float dx = selfBounds.x - entryBounds.x;
		const float dy = selfBounds.y - entryBounds.y;
		const float dz = selfBounds.z - entryBounds.z;
		const float limit = entryBounds.a + selfRadius;
		if (limit * limit < dx * dx + dy * dy + dz * dz)
			continue;

		for (int itemIndex = 0; itemIndex < entry->_8A6470(); ++itemIndex)
		{
			AuxQuadTree* const item = entry->_8A64B0(itemIndex); // @8A64B0, ECX = entry
			ctx[3] = (int)(intptr_t)item;
			Node* const rawNode = item ? item->m_Owner : nullptr;

			//  Type-chain probes on the candidate's script entity:
			//  placeholderNode is set when the chain reaches
			//  tPlaceholder (@A3DFE0); modelNode keeps the candidate
			//  only when the chain reaches tModel (native global
			//  @A3D848, assumed tModel), else it is cleared.
			Node* placeholderNode = nullptr;
			for (EntityType* type = rawNode ? rawNode->m_ScriptEntity : nullptr; type; type = type->Parent)
			{
				if (type == tPlaceholder)
				{
					placeholderNode = rawNode;
					break;
				}
			}

			Node* modelNode = nullptr;
			for (EntityType* type = rawNode ? rawNode->m_ScriptEntity : nullptr; type; type = type->Parent)
			{
				if (type == tModel)
				{
					modelNode = rawNode;
					break;
				}
			}

			//  Local contact-record list descriptor fed by the probe
			//  walk below: {array, count, unused, flags word C,
			//  flags word 10}.  Native initialisation masks words
			//  with 0xFFF9BB00|0x1BB00 and 0xFFFEFF00|0xFF00 on
			//  zeroed storage (the walks then overwrite fields).
			struct ContactListDesc
			{
				int*     m_Array;
				int      m_Count;
				int      field_8;
				uint32_t field_C;
				uint32_t field_10;
			};
			ContactListDesc contactList = {};
			contactList.field_C = 0x1BB00u;
			contactList.field_10 = 0xFF00u;

			void* probeObj = nullptr;
			int pivotCount = 1;

			if (modelNode && *(void**)((char*)modelNode + 0x50) != nullptr)
			{
				const uint32_t tagged = *(const uint32_t*)((const char*)*(void**)((char*)modelNode + 0x50) + 0x54);
				if ((tagged & ~3u) != 0)
					probeObj = *(void**)(uintptr_t)((tagged & ~3u) + 0x10);

				if (probeObj)
				{
					Vector4f localPos;
					modelNode->ConvertFromWorldSpace(localPos, selfBounds); // @88BC90
					Vector4f sphere = { selfRadius, selfRadius, selfRadius, 0.f };
					((QuadTree*)probeObj)->_8BD890(localPos, sphere); // @8BD890, ECX = probeObj
					_8C8BA0((int32_t*)&contactList, AuxQuadTreeInfo::Instance->field_34); // @8C8BA0, ECX = &contactList

					int walkIndex = 0;
					for (AuxQuadTree* walk = ((QuadTree*)probeObj)->_8BC640(); walk; walk = ((QuadTree*)probeObj)->_8BB260(walk))
					{
						_8C5190((uint32_t*)&contactList, (CollisionVolumeInfo*)(uintptr_t)(*(const uint32_t*)walk), false, walkIndex); // @8C5190, ECX = &contactList
						++walkIndex;
					}
					_8C8BA0((int32_t*)&contactList, walkIndex);
				}
				else if (!placeholderNode)
				{
					pivotCount = (*(const uint32_t*)((const char*)modelNode + 0x64) & 0xFFFF0000u) == 0
						? *(const int*)((const char*)modelNode + 0xA4)
						: 1;
				}
				else
				{
					const int pivot = ((PlaceHolder*)placeholderNode)->GetCollisionPivot(); // @891180
					pivotCount = (pivot == -1 || *(void**)((char*)placeholderNode + 0x50) == nullptr) ? 0 : 1;
				}
			}
			else
			{
				//  Native zeroes the model-node slot in this case
				//  (asm @8C820D), leaving pivotCount at its initial 1.
				modelNode = nullptr;
			}

			for (int pivot = 0; pivot < pivotCount; ++pivot)
			{
				//  Surface list layout (native): [0] array of tagged
				//  CollisionVolumeInfo*, [1] count, +0x10/+0x11 flag
				//  bytes tested against a2 below.
				int* surfList = nullptr;
				Node* targetNode = nullptr;

				if (!modelNode)
				{
					surfList = *(int**)((char*)item + 0x38);
					if (surfList && ((uint8_t)a2 & *(uint8_t*)((char*)surfList + 0x10)) == 0)
						continue;
					targetNode = rawNode;
				}
				else if (!probeObj)
				{
					if (!placeholderNode)
					{
						surfList = reinterpret_cast<int*>(reinterpret_cast<Model*>(modelNode)->_884860(pivot)); // @884860, ECX = modelNode
						if (surfList && ((uint8_t)a2 & *(uint8_t*)((char*)surfList + 0x10)) == 0)
							continue;
						targetNode = (*(const uint32_t*)((const char*)modelNode + 0x64) & 0xFFFF0000u) == 0
							? (Node*)(intptr_t)*(const int*)((*(const char**)((const char*)modelNode + 0xA0)) + pivot * 8)
							: modelNode;
					}
					else
					{
						//  Placeholder collision-pivot list, with the
						//  bounds check inlined natively (asm
						//  @8C826F; the same check GetCollisionPivot
						//  performs, reproduced here because the
						//  scaled pivot is needed as the index).
						void* const holder = *(void**)((char*)placeholderNode + 0x50);
						int pivotScaled = (*(const int*)((const char*)placeholderNode + 0x100) << 0xE) >> 0x10;
						if (holder != nullptr && !(pivotScaled < *(const int*)((const char*)holder + 0x34)))
						{
							const char* const name = placeholderNode->m_Name ? placeholderNode->m_Name : "";
							LogDump::LogA("Placeholder ID %d, '%s':\nCollisionPivot is out of bounds. The modelres has probably changed.\n",
							              placeholderNode->m_Id.Id, name);
							pivotScaled = -1;
						}
						surfList = (int*)(intptr_t)(*(const uint32_t*)((*(const char**)((const char*)holder + 0x30))
						                                    + pivotScaled * 0x7C + 0x44) & ~3u);
						if (surfList && ((uint8_t)a2 & *(uint8_t*)((char*)surfList + 0x10)) == 0)
							continue;
						targetNode = *(Node**)((char*)placeholderNode + 0x108);
						if (!targetNode)
							targetNode = placeholderNode;
					}
				}
				else
				{
					surfList = (int*)&contactList;
					if (((uint8_t)a2 & *(uint8_t*)&contactList.field_10) == 0)
						continue;
					targetNode = modelNode;
				}

				if (!surfList || !targetNode)
					continue;

				const bool surfFlagsPass = (*(const uint8_t*)((const char*)surfList + 0x11) & (uint8_t)a2) != 0;
				if (((targetNode->m_Flags.m_Flags >> 0x10) | targetNode->m_Flags.m_Flags) & 1)
					continue;

				ctx[0] = (int)(intptr_t)targetNode;
				bool hasMatrix = false;
				bool hasTransposed = false;
				const int surfCount = surfList[1];

				for (int j = 0; j < surfCount; ++j)
				{
					CollisionVolumeInfo* const surf = (CollisionVolumeInfo*)(intptr_t)(
						*(const uint32_t*)((const char*)(intptr_t)surfList[0] + j * 4) & ~3u);
					const uint32_t surfMask = (((surf->m_TypeMask >> 0x17) & 0xF) << 4)
					                         | ((surf->m_TypeMask >> 0xA) & 0xF);
					if (!surfFlagsPass && (surfMask & (uint32_t)a2) == 0)
						continue;

					if (!hasMatrix)
					{
						targetNode->GetWorldMatrix(*(DirectX::XMMATRIX*)((char*)ctx + 0x20)); // @4842C0
						hasMatrix = true;
					}

					Vector4f sphereVec;
					surf->GetBoundingSphere(sphereVec); // @854130

					const float* const m = (const float*)((const char*)ctx + 0x20);
					//  Row-vector transform, native evaluation order:
					//  wx: ((sx*m0 + sy*m4) + sz*m8) + m12
					//  wy: ((sz*m9 + sy*m5) + sx*m1) + m13
					//  wz: ((sz*m10 + sy*m6) + sx*m2) + m14
					const Vector4f worldPoint = {
						((sphereVec.x * m[0] + sphereVec.y * m[4]) + sphereVec.z * m[8]) + m[12],
						((sphereVec.z * m[9] + sphereVec.y * m[5]) + sphereVec.x * m[1]) + m[13],
						((sphereVec.z * m[10] + sphereVec.y * m[6]) + sphereVec.x * m[2]) + m[14],
						sphereVec.a
					};

					const float pdx = worldPoint.x - querySphere.x;
					const float pdy = worldPoint.y - querySphere.y;
					const float pdz = worldPoint.z - querySphere.z;
					const float pradius = sphereVec.a + querySphere.a;
					if (pdx * pdx + pdy * pdy + pdz * pdz > pradius * pradius)
						continue;

					if (!hasTransposed)
					{
						memcpy((char*)ctx + 0x60, (char*)ctx + 0x20, 0x40);
						TransposeBasisMatrix34(*(BasisMatrix34*)((char*)ctx + 0x60)); // @4684E0
						float* const transRow3 = (float*)((char*)ctx + 0x90);
						transRow3[0] = 0.f;
						transRow3[1] = 0.f;
						transRow3[2] = 0.f;
						transRow3[3] = 1.f; // native constants @9B70D4..@9B70E0
						hasTransposed = true;
					}

					ctx[2] = (int)surfMask;
					ctx[1] = (int)(intptr_t)surf;
					float* const ctxFloats = (float*)ctx;
					ctxFloats[4] = worldPoint.x;
					ctxFloats[5] = worldPoint.y;
					ctxFloats[6] = worldPoint.z;
					ctxFloats[7] = worldPoint.a;
					_8C6170((const uint8_t*)ctx, descriptor); // @8C6170 record builder
				}
			}

			_859900((int32_t*)&contactList); // @859900, ECX = &contactList
		}
	}

	MemoryManager::ReleaseMemory(ctx, false); // @4778D0
	if (descriptor[0] != 0 && (descriptor[3] & 0x100) != 0)
		MemoryManager::ReleaseMemory((void*)(intptr_t)descriptor[0], false); // @477CB0
}


void Node::GetLocalSpaceDirection(Vector4f& outDir, const Vector4f& inOffset) const
{
    if (!m_Position)
        return;

    if (m_Id.HasQuadTree)
        m_Position->ApplyMatrixFromQuadTree();

    DirectX::XMMATRIX mat;
    m_Position->GetMatrix(mat);

    const float x = (inOffset.z * XMMatrixComp(mat, 2, 0)) + (inOffset.y * XMMatrixComp(mat, 1, 0)) + (inOffset.x * XMMatrixComp(mat, 0, 0));
    const float y = (inOffset.z * XMMatrixComp(mat, 2, 1)) + (inOffset.y * XMMatrixComp(mat, 1, 1)) + (inOffset.x * XMMatrixComp(mat, 0, 1));
    const float z = (inOffset.z * XMMatrixComp(mat, 2, 2)) + (inOffset.y * XMMatrixComp(mat, 1, 2)) + (inOffset.x * XMMatrixComp(mat, 0, 2));
    const float a = 0.f;

    outDir = { x, y, z, a };
}

void Node::GetWorldSpaceDirection(Vector4f& outDir, const Vector4f& inOffset) const
{
    if (!m_Position)
        return;

    if (m_Id.HasQuadTree)
        m_Position->ApplyMatrixFromQuadTree();

    DirectX::XMMATRIX matOriginal;
    m_Position->GetMatrix(matOriginal);
    DirectX::XMMATRIX mat = DirectX::XMMatrixTranspose(matOriginal);

    const float x = (inOffset.y * XMMatrixComp(mat, 1, 0)) + (inOffset.z * XMMatrixComp(mat, 2, 0)) + (inOffset.x * XMMatrixComp(mat, 0, 0));
    const float y = (inOffset.y * XMMatrixComp(mat, 1, 1)) + (inOffset.z * XMMatrixComp(mat, 2, 1)) + (inOffset.x * XMMatrixComp(mat, 0, 1));
    const float z = (inOffset.y * XMMatrixComp(mat, 1, 2)) + (inOffset.z * XMMatrixComp(mat, 2, 2)) + (inOffset.x * XMMatrixComp(mat, 0, 2));
    const float a = inOffset.a;
    outDir = { x, y, z, a };
}

void Node::_88D230(const int a1)
{
    //  REA: 0x88D230 (Node::_88D230). Observed: if quad tree exists call
    //  AuxQuadTree::_8A3320(); then for each child set the dirty/id bits
    //  (HasQuadTree + _3 bit0, same as _484CC0) and recurse with the same flag.
    if (m_QuadTree)
        m_QuadTree->_8A3320();

    for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
    {
        //  Port guard: scene teardown/reload can leave a freed node in a
        //  sibling chain (observed under the slide-wire movement). Reading
        //  its fields or recursing would be a use-after-free; stop the walk.
        if (!IsLiveRegisteredNode(child))
            break;

        if (a1)
        {
            child->m_Id.HasQuadTree = true;
            child->m_Id._3 |= 1;
        }
        else
        {
            child->_484CC0(0);
        }

        child->_88D230(a1);
    }
}

void Node::GetAllUniqueIds(std::vector<Utils::UniqueId>& outList) const
{
    //  @88F510 is a thunk to 0x1311C20 (source_binary_map: thunk_FUN_01311c20).
    //  The target lies in the copy-protection section past the truncated image
    //  (file ends at 0x7FF000), so the real body is not recoverable from the
    //  available disassembly. Left as a stub rather than guessed.
    (void)outList;
}

void Node::SetFlags(int flags)
{
    //  Port guard: script param slots can still hold a node pointer whose
    //  object is already gone (observed on vehicle_root's InterestPoint
    //  lookups: the slot keeps the address after the node is destroyed).
    //  SetFlags is the common landing point for those sends, and everything
    //  below - _88E6A0's aux-quadtree refresh, the collision-info fixup -
    //  dereferences the object. Native nulls a node's references on destroy,
    //  so a live game never reaches this with a dead target. Reject it here
    //  instead of crashing, and keep the drop visible under TOD_SCRIPT_CENSUS.
    if (!IsIntactNode(this))
    {
        if (std::getenv("TOD_SCRIPT_CENSUS"))
        {
            static int logged = 0;
            if (logged++ < 20)
                LogDump::LogA((char*)"SETFLAGS stale node=%p flags=%x\n", (const void*)this, flags);
        }
        return;
    }

    if (!m_Flags.Volatile && (flags & 0x20) == 0 && flags != (*(int*)&m_Flags & 0xFFF))
    {
        unsigned int _flags = *(int*)&m_Flags & 0xFFF;
        StoreProperty(2, &_flags, tINTEGER);
    }

    if (((flags ^ m_Flags.Dynamic) & 2) != 0)
    {
        if (m_QuadTree && m_QuadTree->field_38)
        {
            CollisionInfo* collst = AuxQuadTree::GetForNode(this)->m_Owner->m_Collision;
            if (collst)
                collst->field_78 |= 0x80000000;
        }
    }

    *(unsigned short*)&m_Flags ^= (flags ^ *(unsigned short*)&m_Flags) & 0xFFF;
    _88E6A0(this);

    //  Derived null guard (native @88EC20 is a SecuROM VM thunk,
    //  ev_df13c149...): the previous form dereferenced m_Parent whenever
    //  this node had a quadtree, crashing for parentless nodes during
    //  fragment instantiation. Resolve the parent quadtree safely, fall
    //  back to this node's own quadtree, and require an owner.
    {
        AuxQuadTree* quadtree = m_Parent ? m_Parent->GetEntityQuadTreeOrParentQuadTree() : nullptr;
        if (!quadtree)
            quadtree = m_QuadTree;
        if (quadtree && quadtree->m_Owner)
            quadtree->m_Owner->m_Id._3 = true;
    }
}

void Node::Instantiate()
{
    if (m_Collision)
        m_Collision->field_78 |= 0x80000000;

    //  @88DE70 (plaintext at @88DE81/@88DE91): `orb $0xFE, m_Id` --
    //  sets HasQuadTree (bit1), HasFragment (bit2) and all of _3
    //  (bits3-7); bit0 (HasPosition) is left untouched here and cleared
    //  by the _88C310 caller after its virtual Instantiate call
    //  (`andb $0xFE, m_Id` @88C362). The old `= 31` was that OR mask
    //  misread as an assignment.
    m_Id.HasQuadTree = true;
    m_Id.HasFragment = true;
    m_Id._3 |= 31;

    if (m_QuadTree)
        m_QuadTree->Refresh();

    //  Deferred nested fragments: Node::SetFragment only records
    //  the fragment name while m_Flags.HasFragment is clear
    //  (chunk folders created during a parent fragment apply),
    //  and nothing applied them afterwards -- the MAINMAP models
    //  fragment's chunk folders (and their terrain Model records)
    //  never materialized. Apply here on first instantiation,
    //  mirroring Folder::LoadFragment's load+apply sequence.
    if (m_Fragment && m_Fragment->m_Name && !m_Flags.HasFragment)
    {
        m_Flags.HasFragment = true;
        m_Fragment->LoadResourceFile(m_Fragment->m_Name);
        m_Fragment->ApplyFragment();
    }

    //  @88DE91: `orb $0x40, m_Id` -- set _3 bit3, clearing nothing.
    m_Id._3 |= 8;
}

void Node::Update()
{
    return;
}

void Node::_88C2F0()
{
    //  @88C2F0: `andb $0xFE, 0x14(ecx)` -- clear m_Id.HasPosition. Pairs
    //  with TryInstantiate (@88C2D0), which sets the bit when the node has
    //  no registry entry yet; the registry rebuild (@0x894160) calls the
    //  virtual Instantiate() (vtable +0x14) and then this to acknowledge
    //  the request.
    m_Id.HasPosition = false;
}

//  Purpose: realtime recursive subtree update (@0x88E1E0,
//  __thiscall, no args; called on each RealtimeFolder child by
//  RealtimeFolder::_892B10). Walks this node's children
//  (m_FirstChild/m_NextSibling chain): the parent's own flags
//  word is re-tested every iteration (native reloads [this+0x28]
//  in the loop) -- disabled/16 children are skipped, as are
//  DisabledOnCutscene nodes while Script::CutsceneDisableAware
//  (the @A3D891 cutscene-active byte is not declared in this
//  port, Navigator precedent, so only the second half of the
//  native condition is reproduced). For each remaining child
//  with an AuxQuadTree, stores |bounds.xyz - Camera::
//  ActiveCameraPosition.xyz| (sqrt via @0x951640) into
//  m_LodDistance; Dynamic children (flag bit 1) recurse only
//  when that distance is below m_TraverseDistance^2, others
//  always recurse. After the children: if m_Id.HasPosition,
//  calls the virtual Instantiate() (vtable +0x14) and clears
//  the bit; runs this node's script thread
//  (RunActiveThreadFunction @0x48E390, then RunRestAndReset
//  @0x48EDA0 unless a saved callstack ref exists with
//  callstack size > 1 and no MarkedForSuspend bit), clears
//  HasScriptNode and AdjustAndPopStack (@0x48E630) when set,
//  and tail-calls the virtual Update() (vtable +0x18).
void Node::_88E1E0()
{
    for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
    {
        const uint32_t flags = m_Flags.m_Flags;
        if ((flags | (flags >> 16)) & 1)
            continue;
        if ((flags & 0x10000000) && Script::CutsceneDisableAware)
            continue;
        AuxQuadTree* quad = child->m_QuadTree;
        if (quad)
        {
            const float dx = quad->m_Bounds.x - Camera::ActiveCameraPosition.x;
            const float dy = quad->m_Bounds.y - Camera::ActiveCameraPosition.y;
            const float dz = quad->m_Bounds.z - Camera::ActiveCameraPosition.z;
            const float dist = sqrtf(dx * dx + dy * dy + dz * dz);
            *reinterpret_cast<float*>(&quad->m_LodDistance) = dist;
            if (child->m_Flags.m_Flags & 2)
            {
                const int32_t trav = quad->m_TraverseDistance;
                if (quad->m_LodDistance >= trav * trav)
                    continue;
            }
        }
        child->_88E1E0();
    }

    if (m_Id.HasPosition)
    {
        Instantiate();
        m_Id.HasPosition = false;
    }

    ScriptThread* thread = m_ScriptData ? m_ScriptData->m_ScriptThread : nullptr;
    if (thread)
    {
        thread->RunActiveThreadFunction();
        if (thread->HasCallStackRef() || thread->IsMarkedForSuspend() ||
            thread->CallStackSize() <= 1)
            thread->RunRestAndReset();
    }
    if (thread && thread->HasScriptNodeFlag())
    {
        thread->ClearHasScriptNodeFlag();
        thread->AdjustAndPopStack();
    }

    Update();
}

//  Purpose: recursive node-tree service walk (@0x88E390, extent
//  0x88E390-0x88E426; the next body starts at 0x88E430). Same shape
//  as _88E1E0's tail but without the quad-tree LOD pass and without
//  the final virtual Update(): for every child (unconditionally),
//  recurse; then, if m_Id.HasPosition, call the virtual Instantiate()
//  and clear the bit; run this node's script thread
//  (RunActiveThreadFunction @0x48E390, then RunRestAndReset @0x48EDA0
//  unless a saved callstack ref exists with callstack size > 1 and no
//  MarkedForSuspend bit), and clear HasScriptNode / AdjustAndPopStack
//  (@0x48E630) when set. Called from Scene::Update's init-mode
//  early-out (@8975AC) on the scene node.
void Node::_88E390()
{
    for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
        child->_88E390();

    if (m_Id.HasPosition)
    {
        Instantiate();
        m_Id.HasPosition = false;
    }

    ScriptThread* thread = m_ScriptData ? m_ScriptData->m_ScriptThread : nullptr;
    if (thread)
    {
        thread->RunActiveThreadFunction();
        if (thread->HasCallStackRef() || thread->IsMarkedForSuspend() ||
            thread->CallStackSize() <= 1)
            thread->RunRestAndReset();
    }
    if (thread && thread->HasScriptNodeFlag())
    {
        thread->ClearHasScriptNodeFlag();
        thread->AdjustAndPopStack();
    }
}

void Node::_88C300()
{
    //  REA: 0x88C300 (Node::_88C300). Observed: stores 1 to Scene::_A3D890 and returns.
    Scene::_A3D890 = true;
}

void Node::Render()
{
    return;
}

char Node::ProcessCollision(int, int)
{
    return 0;
}

float Node::_8F8650(int, int)
{
    return -1.0f;
}

void Node::nullsub_3(int)
{
    return;
}

void Node::SaveData()
{
    m_ScriptEntity->SaveData(this);
}

void Node::nullsub_4(int)
{
    return;
}

void Node::DestroyFrameBuffers()
{
    return;
}

void Node::nullsub_6(const std::vector<void*>&)
{
    return;
}

String* Node::GetResourceName(String* unk)
{
    *unk = String();

    return unk;
}

Vector4f* Node::GetBounds(Vector4f& outBounds)
{
    outBounds = BuiltinType::ZeroVector;
    return &outBounds;
}

Node::Node(unsigned char allocationBitmask)
{
    MESSAGE_CLASS_CREATED(Node);

    //  @88D4B0: m_Flags = (m_Flags & 0xC000F000) | 0x4000F000. The native ctor keeps
    //  bits 12-15 and 30-31 and sets HasFragment (bit 30) plus 0xF000. The memory handed
    //  out by the allocator is not guaranteed to be zeroed, so assign the whole dword.
    m_Flags.m_Flags = 0x4000F000;

    m_Order = 0;
    m_Name = nullptr;
    m_Parent = nullptr;
    m_NextSibling = nullptr;
    m_FirstChild = nullptr;
    m_Fragment = nullptr;
    m_Collision = nullptr;
    m_Position = nullptr;
    m_QuadTree = nullptr;

    m_NodePosition = new NodePosition();

    if (allocationBitmask & NODE_MASK_POSITION)
        m_Position = new NodeMatrix(this);

    if (allocationBitmask & NODE_MASK_QUADTREE)
        m_QuadTree = new AuxQuadTree(this);

    if (allocationBitmask & NODE_MASK_FRAGMENT)
    {
        m_Flags._31 = 1;
        m_Fragment = new Fragment(this);
    }

    m_GlobalIdInBlockigList = -1;
    m_GlobalIdInSceneList = -1;

    g_DestroyedNodes.erase(this);
    g_LiveNodes.insert(this);
}

Node::~Node()
{
    //  Port diagnostic (TOD_NODE_TRACE): Destroy() detaches the node before
    //  freeing it, so a non-null m_Parent here means the object was released
    //  without Destroy and is still reachable from its parent's child chain.
    if (m_Parent && std::getenv("TOD_NODE_TRACE"))
        LogDump::LogA((char*)"NODEDTOR still linked addr=%p parent=%p name=%s\n",
                      (const void*)this, (const void*)m_Parent, m_Name ? m_Name : "?");
    g_DestroyedNodes.insert(this);
    g_LiveNodes.erase(this);
    MESSAGE_CLASS_DESTROYED(Node);
}

const char* Node::GetTypename() const
{
    return m_ScriptEntity->TypeName.m_Str;
}

const char* Node::GetScript() const
{
    return m_ScriptEntity->Script ? m_ScriptEntity->Script->m_Name.m_Str : nullptr;
}

unsigned int Node::GetFlags() const
{
    return *(unsigned int*)&m_Flags & 0xFFF;
}

void Node::SaveScriptThreadData()
{
    if (!Scene::RewindBuffer2DataPtr)
        return;

    *Scene::RewindBuffer2DataPtr++ = (m_Id.Id << 15) | ((m_Id.BlockId & 0x7000) - 1) & 0xF000;
    if (m_ScriptData && m_ScriptData->m_ScriptThread)
    {
        *Scene::RewindBuffer2DataPtr++ = 1;
        Scene::RewindBuffer2DataPtr += m_ScriptData->m_ScriptThread->WriteScriptInformation(Scene::RewindBuffer2DataPtr);
    }
    else
    {
        *Scene::RewindBuffer2DataPtr++ = 0;
    }

    TransactionBuffer* sceneRewBuffer = Scene::SceneInstance->m_RewindBuffer2;
    if (ALIGN_4BYTES(sceneRewBuffer->BufferData + 4 * sceneRewBuffer->ChunksTotal - (uint32_t*)Scene::RewindBuffer2DataPtr) < 0x4000)
        sceneRewBuffer->_8AA1F0(&Scene::RewindBuffer2DataPtr);

    m_ScriptSlots[0] |= 1;
}

void Node::StoreScriptData()
{
    if (!m_ScriptEntity || m_Flags._29 || m_Flags.Volatile)
        return;

    if (!m_ScriptSlots[0])
        SaveScriptThreadData();

    if (!m_PropertiesSlots[0])
    {
        int* entityDataBuffer = g_SceneSaveLoad->GetEntityDataBuffer(m_Id.Id);
        if (entityDataBuffer)
        {
            *entityDataBuffer++ = (m_Id.Id << 15) | ((m_Id.BlockId & 0x7000) - 1) & 0xF000;
            if (m_ScriptData && m_ScriptData->m_ScriptThread)
            {
                *entityDataBuffer++ = 1;
                entityDataBuffer += m_ScriptData->m_ScriptThread->WriteScriptInformation(entityDataBuffer);
            }

            g_SceneSaveLoad->SaveEntityToDataBuffer(m_Id.Id, entityDataBuffer);
        }

        m_PropertiesSlots[0] |= 1;
    }
}

void Node::SetScriptData(Defragmentator* defrag, EntityScriptData* data)
{
    const int blockinglistid = m_GlobalIdInBlockigList;
    if (blockinglistid >= 0)
    {
        NodeInfo& entry = NodesWithUpdateOrBlockingScripts[blockinglistid];
        if (data && data->m_ScriptThread)
        {
            //  Keep the native registry flags in sync when a thread is
            //  re-associated with an existing entry (see AddToBlockingList).
            entry.m_Flags.m_Id = (short)((m_Flags.m_Flags & 0xFFF) | ((m_Flags.m_Flags >> 16) & 1));
            entry.m_Flags.m_GlobalId = 0x22;
            entry.m_Flags.PositionInStack = (short)(data->m_ScriptThread->m_ThreadFlags.Priority & 3);
            entry.m_Flags.m_FlagsHigh = 1;
        }
        else
        {
            entry.m_Flags.m_RawFlags = 0;
        }
    }
    m_ScriptData = data;
    m_Defragmentator = defrag;

    if (blockinglistid < 0)
        AddToBlockingList();
}

void Node::AddToBlockingList()
{
    //  Register in the update/blocking list (@A11CC0 in native, pumped
    //  per frame by Scene::Update's thread drivers @893BED/@8961D0).
    //  Without this the node never enters the registry and its script
    //  thread only ever runs during the dispatch that created it -
    //  frame-wait threads park forever. The native insert lives in the
    //  SecuROM-thunked SetScriptData body (@48B700); this mirrors its
    //  observable contract (entry flags mirror Node.cpp:2534).
    if (m_GlobalIdInBlockigList >= 0 || !m_ScriptData || !m_ScriptData->m_ScriptThread)
        return;

    NodeInfo info = {};
    info.m_Node = this;
    info.m_Flags.m_Id = (short)((m_Flags.m_Flags & 0xFFF) | ((m_Flags.m_Flags >> 16) & 1));
    //  Native CountBlockingScriptNodes (@0x894160) fills the high flag
    //  bits after the low word is written. Its secured traversal is not
    //  ported, so seed the active-script selection here:
    //    bit 17 (m_GlobalId bit 1) + PositionInStack == 1 => category-1
    //      script thread (RunThreadTick896180 runs RunRegistryThread);
    //    bit 21 (m_GlobalId bit 5) = thread priority present;
    //    bit 24 (m_FlagsHigh bit 0) bypasses the 16-frame round-robin
    //      slice so the thread is serviced every frame, matching the
    //      pre-@896180 port pump.
    info.m_Flags.m_GlobalId = 0x22;
    info.m_Flags.PositionInStack = (short)(m_ScriptData->m_ScriptThread->m_ThreadFlags.Priority & 3);
    info.m_Flags.m_FlagsHigh = 1;
    m_GlobalIdInBlockigList = (int)NodesWithUpdateOrBlockingScripts.size();
    NodesWithUpdateOrBlockingScripts.push_back(info);
}

void Node::GetWorldPos(Vector4f& pos) const
{
    DirectX::XMMATRIX mat;
    GetWorldMatrix(mat);

    pos = *(Vector4f*)&XMMatrixComp(mat, 3, 0);
}

void Node::StoreProperty(const int index, const void* param, DataType* type)
{
    if (!m_ScriptEntity || m_Flags.HasFragment || m_Flags.Volatile)
        return;

    const int slotBit = 1 << (index & 7);
    if ((m_ScriptSlots[index / 8] & slotBit) == 0)
        _869EC0(index, param, *type);
    if ((m_PropertiesSlots[index / 8] & slotBit) == 0)
        _869F80(index, param, *type);
}

void Node::SetOrient(const Orientation& orient)
{
    //  REA: 0x88DB20 (Node::SetOrient). Observed: bail unless this node owns its
    //  position; return early when the largest per-component delta is within the
    //  fcomip constant (the repeated fabs/max pattern); otherwise store the new
    //  orientation into the position, mark the quad-tree/id dirty via _484CC0(0)
    //  on self/descendants and notify the script property (index 4).
    if (!m_Position)
        return;

    if (m_Position->m_Owner != this)
        return;

    const Orientation current = OrientSemanticFromStored(m_Position->m_Orientation);
    float maxDelta = fabsf(orient.x - current.x);
    if (fabsf(orient.y - current.y) > maxDelta)
        maxDelta = fabsf(orient.y - current.y);
    if (fabsf(orient.z - current.z) > maxDelta)
        maxDelta = fabsf(orient.z - current.z);
    if (fabsf(orient.w - current.w) > maxDelta)
        maxDelta = fabsf(orient.w - current.w);

    if (maxDelta < 0.0001f)
        return;

    const Orientation stored = OrientStoredFromSemantic(orient);
    m_Position->m_Orientation = stored;
    _484CC0(0);
    _869EC0(4, &stored, *tQUATERNION);

    for (Node* sibling = m_FirstChild; sibling; sibling = sibling->m_NextSibling)
    {
        //  Port guard: the child chain can still hold a destroyed node (its
        //  vtable word cleared); both calls below are virtual, so they jump
        //  through that word. Observed while BridgeDriveCar::ApplyTransform
        //  re-orients the spawned vehicle on the MM010 start frame.
        if (!IsIntactNode(sibling))
            continue;
        sibling->_484CC0(0);
        sibling->_88D230(0);
    }
}

Vector4f* Node::GetPos(Vector4f& outVec)
{
    if (m_Position)
        return (outVec = Vector4f(m_Position->m_Position.x, m_Position->m_Position.y, m_Position->m_Position.z, m_Position->m_Position.a), &outVec);
    else
        return (outVec = Vector4f(), &outVec);
}

void Node::GetWorldMatrix(DirectX::XMMATRIX& outMat) const
{
    if (m_Position)
        m_Position->GetMatrixForNode(outMat);
    else
        outMat = DirectX::XMMatrixIdentity();
}

Node* Node::GetParent() const
{
    return m_Parent;
}

namespace
{
    //  REA: 0x88D280 (Node render-order propagation, called from SetParent
    //  @88E9A0 with the parent's m_Flags bit29, or 0 when there is no parent).
    //  Walks this node's script-type chain (m_ScriptEntity at +0x4, then
    //  EntityType::Parent at +0x24); finding tRealtimeFolder (@A3D8D0) forces
    //  the flag on. The flag is then written to m_Flags bit29 (+0x28) of this
    //  node and re-derived per child over m_FirstChild (+0x44) / m_NextSibling
    //  (+0x34), each child inheriting the (possibly upgraded) value.
    void PropagateRenderOrderFlag88D280(Node* node, bool flag, int depth = 0)
    {
        //  Port guard: a cyclic child list would recurse forever.
        if (!node || depth > 4096)
            return;
        for (EntityType* type = node->m_ScriptEntity; type; type = type->Parent)
        {
            //  Port guard: stale type links point at freed memory reused for
            //  other data; validate by pointer comparison before reading Parent.
            if (!EntityType::IsLiveType(type))
                break;
            if (type == tRealtimeFolder)
            {
                flag = true;
                break;
            }
        }

        node->m_Flags._29 = flag ? 1 : 0;

        for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
            PropagateRenderOrderFlag88D280(child, flag, depth + 1);
    }
}

void Node::SetParent(const Node* parent)
{
    //  @88E9A0: re-parents the node, breaks parent cycles, keeps the collision
    //  and aux quad-tree bookkeeping in sync and marks the subtree dirty.
    if (m_Parent == parent)
        return;
    //  Port guard: the cycle-break walk below only detaches ancestors that are
    //  children of this node; a node cannot be its own parent.
    if (parent == this)
        return;

    StoreProperty(1, &m_Parent, tEntity);

    if (parent)
    {
        Node* _pa = (Node*)parent;
        while (true)
        {
            if (_pa->m_Parent == this)
                break;
            _pa = _pa->m_Parent;
            if (!_pa)
                break;
        }

        if (_pa)
            _pa->SetParent(nullptr);
    }

    Node* qdtOwner = nullptr;
    if (m_QuadTree && m_Parent)
        qdtOwner = AuxQuadTree::GetForNode(this)->m_Owner;

    if (m_Parent)
        SetChildrenPositionToSame();

    if (qdtOwner && qdtOwner != this && qdtOwner->m_Collision)
        qdtOwner->m_Collision->field_78 |= 0x80000000;

#ifdef PLATFORM_LINUX
    //  Native attaches through @88E8A0; the port keeps the child list manually.
    Node* oldParent = m_Parent;
    if (oldParent)
    {
        Node** siblingLink = &oldParent->m_FirstChild;
        while (*siblingLink && *siblingLink != this)
            siblingLink = &(*siblingLink)->m_NextSibling;

        if (*siblingLink == this)
            *siblingLink = m_NextSibling;
    }

    m_Parent = nullptr;
    m_NextSibling = nullptr;
    if (parent && parent != this)
    {
        Node* mutableParent = const_cast<Node*>(parent);
        m_Parent = mutableParent;
        m_NextSibling = mutableParent->m_FirstChild;
        mutableParent->m_FirstChild = this;
    }
#endif

    if (m_QuadTree && m_Parent)
    {
        AuxQuadTree* const qdtree = AuxQuadTree::GetForNode(this);
        if (qdtree->m_Owner != this && qdtree->m_Owner->m_Collision)
            qdtree->m_Owner->m_Collision->field_78 |= 0x80000000;
    }

    //  REA: 0x88D280 -- native SetParent passes the parent's m_Flags bit29
    //  (0 when parent is null) over the asm at @88EA57..@88EA70.
    PropagateRenderOrderFlag88D280(this, m_Parent ? ((m_Parent->m_Flags.m_Flags >> 29) & 1) != 0 : false);

    _484CC0(1);
    if (m_QuadTree)
        m_QuadTree->_8A3320();

    for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
    {
        child->_484CC0(1);

        if (child->m_QuadTree)
            child->m_QuadTree->_8A3320();

        child->m_Id.HasQuadTree = true;
        child->m_Id._3 |= 1;
        child->_88D230(1);
    }

    AuxQuadTree* const nodeQdtree = m_QuadTree ? m_QuadTree
        : (m_Parent ? m_Parent->GetEntityQuadTreeOrParentQuadTree() : nullptr);
    if (nodeQdtree)
        nodeQdtree->m_Owner->m_Id._3 |= 1;
}

void Node::DestroyAddon()
{
    if (m_Name && strstr(m_Name, "ADD_"))
    {
        SetParent(nullptr);
        Destroy();
        LogDump::LogA("addon destroyed\n");
    }
    else
        for (Node* node_ = m_FirstChild; node_; node_ = node_->m_NextSibling)
            node_->DestroyAddon();
}

void Node::SetPos(const Vector4f& newpos)
{
    //  REA: 0x88D6C0 (Node::SetPos @88D6C0 entry). Observed: bail unless this node
    //  owns its position; return only when x, y AND z are all unchanged AND
    //  the blend factor @A11C90 differs from 1 (ucomiss chain @88D6E3-88D721:
    //  any change, or blend==1, falls through to the store). The port
    //  previously inverted the blend test, making SetPos a no-op at the
    //  default blend factor 1 (HUD/menu sprites stayed at the origin).
    if (!m_Position)
        return;

    if (m_Position->m_Owner != this)
        return;

    if (m_Position->m_Position.x == newpos.x &&
        m_Position->m_Position.y == newpos.y &&
        m_Position->m_Position.z == newpos.z &&
        Script::_A11C90 != 1.f)
        return;

    StoreProperty(3, &m_Position, tVECTOR);

    if (m_Collision)
    {
        if (Script::_A11C90 != 1.f)
        {
            float vecdiffx = newpos.x - m_Collision->m_Position.x;
            float vecdiffy = newpos.y - m_Collision->m_Position.y;
            float vecdiffz = newpos.z - m_Collision->m_Position.z;
            if (((vecdiffz * vecdiffz) + (vecdiffy * vecdiffy) + (vecdiffx * vecdiffx)) <= 100.f)
            {
                float negflt = 1.f - Script::_A11C90;
                m_Position->m_Position =
                {
                    (m_Collision->m_Position.x * negflt) + (newpos.x * Script::_A11C90),
                    (m_Collision->m_Position.y * negflt) + (newpos.y * Script::_A11C90),
                    (m_Collision->m_Position.z * negflt) + (newpos.z * Script::_A11C90),
                    0.f
                };

                _484CC0(0);

                //if (m_QuadTree)
                    //m_QuadTree->_8A3320();

                for (Node* sibling = m_FirstChild; sibling; sibling = sibling->m_NextSibling)
                {
                    sibling->_484CC0(0);
                    sibling->_88D230(0);
                }

                if (m_QuadTree ||
                    (m_Parent && (m_QuadTree = m_Parent->GetEntityQuadTreeOrParentQuadTree())))
                    m_QuadTree->m_Owner->_484CC0(0);

                return;
            }
        }

        m_Collision->m_Position = { newpos.x, newpos.y, newpos.z };
    }
    else
    {
        //  @88D91B: no-collision bone path. When the bone rewind buffer
        //  (@A3D894 Bone::BonePositionData) exists and this node is a
        //  Bone (@A3E124 tBone), look the node up in BonesList
        //  (@A3D8C0, native sorted-map @891100) by composite id
        //  (m_Id >> 8); the short value indexes the 32-byte rewind
        //  record. Blend factor 1 stores newpos into the record and
        //  falls through to the plain store below (@88D97C -> @88D881);
        //  otherwise the position is blended record*(1-f) + newpos*f
        //  (@88D999/@88D9AC, the same merge point as the collision
        //  blend above) and the common _484CC0 tail runs (@88D897).
        //  Lookup miss also falls through (@88DAF8).
        if (Bone::BonePositionData && m_ScriptEntity == tBone)
        {
            const int boneKey = static_cast<int32_t>(*reinterpret_cast<const uint32_t*>(&m_Id)) >> 8;
            const auto boneIt = Bone::BonesList.find(boneKey);
            if (boneIt != Bone::BonesList.end())
            {
                BoneRewindData& record = Bone::BonePositionData[boneIt->second];
                if (Script::_A11C90 == 1.f)
                {
                    record.m_Position = newpos;
                }
                else
                {
                    const float negflt = 1.f - Script::_A11C90;
                    m_Position->m_Position =
                    {
                        (record.m_Position.x * negflt) + (newpos.x * Script::_A11C90),
                        (record.m_Position.y * negflt) + (newpos.y * Script::_A11C90),
                        (record.m_Position.z * negflt) + (newpos.z * Script::_A11C90),
                        0.f
                    };

                    _484CC0(0);

                    for (Node* sibling = m_FirstChild; sibling; sibling = sibling->m_NextSibling)
                    {
                        sibling->_484CC0(0);
                        sibling->_88D230(0);
                    }

                    if (m_QuadTree ||
                        (m_Parent && (m_QuadTree = m_Parent->GetEntityQuadTreeOrParentQuadTree())))
                        m_QuadTree->m_Owner->_484CC0(0);

                    return;
                }
            }
        }
    }

    m_Position->m_Position = newpos;
    _484CC0(0);

    //if (m_QuadTree)
        //m_QuadTree->_8A3320();

    for (Node* sibling = m_FirstChild; sibling; sibling = sibling->m_NextSibling)
    {
        sibling->_484CC0(0);
        sibling->_88D230(0);
    }

    if (m_QuadTree ||
        (m_Parent && (m_QuadTree = m_Parent->GetEntityQuadTreeOrParentQuadTree())))
        m_QuadTree->m_Owner->_484CC0(0);
}

const char* Node::GetFragment() const
{
    if (!m_Fragment)
        return nullptr;

    if (!m_Flags.HasFragment)
        return m_Fragment->m_Name;

    if (m_Fragment->m_FragmentRes)
    {
        FragmentAsset* fragmentAsset = m_Fragment->m_FragmentRes.GetAsset<FragmentAsset>();

        //  The asset may already have been destroyed by an earlier
        //  teardown pass (Reset's dangling sweep frees it while the
        //  Scene's holder still points at it; ~Asset nulls its
        //  registry slot). Treat unregistered assets as absent
        //  instead of dereferencing freed memory (trace57 crash in
        //  Scene::Destroy -> GetFragment -> GetName).
        if (fragmentAsset && fragmentAsset->m_GlobalResourceId >= 0 &&
            static_cast<size_t>(fragmentAsset->m_GlobalResourceId) < g_AssetManager->m_ResourcesInstancesList.size() &&
            g_AssetManager->m_ResourcesInstancesList[fragmentAsset->m_GlobalResourceId] == fragmentAsset)
            return fragmentAsset->GetName();

        return nullptr;
    }

    return nullptr;
}

void Node::CalculateLod(unsigned int a1)
{
    if (m_QuadTree)
        m_QuadTree->CalculateLodForAllChildren();
    else
        for (Node* chld = m_FirstChild; chld; chld = chld->m_NextSibling)
            chld->CalculateLod(a1);
}

void Node::_88E6A0(Node* node)
{
    //  @88E6A0: re-evaluates one node's block-id bits (m_Flags bits 16-27),
    //  creates/destroys its collision info according to the Dynamic flag,
    //  updates the scene/blocking lists and refreshes its aux quad tree.
    uint32_t nodeFlags = node->m_Flags.m_Flags;
    nodeFlags ^= ((nodeFlags << 16) ^ nodeFlags) & 0x0FFF0000;

    if (node->m_Parent)
    {
        const uint32_t parentFlags = node->m_Parent->m_Flags.m_Flags;
        nodeFlags ^= ((parentFlags | nodeFlags) ^ nodeFlags) & 0x0FFF0000;
    }

    node->m_Flags.m_Flags = nodeFlags;

    if ((nodeFlags & 2) != 0)
    {
        if (!node->m_Collision)
        {
            AuxQuadTree* const qdtree = m_QuadTree ? AuxQuadTree::GetForNode(this) : nullptr;
            node->m_Collision = new CollisionInfo(node);

            if (qdtree && qdtree->m_Owner && qdtree->m_Owner != this && qdtree->m_Owner->m_Collision)
                qdtree->m_Owner->m_Collision->field_78 |= 0x80000000;
        }
    }
    else if (node->m_Collision)
    {
        delete node->m_Collision;
        node->m_Collision = nullptr;

        AuxQuadTree* const qdtree = m_QuadTree ? AuxQuadTree::GetForNode(this) : nullptr;
        if (qdtree && qdtree->m_Owner && qdtree->m_Owner != this && qdtree->m_Owner->m_Collision)
            qdtree->m_Owner->m_Collision->field_78 |= 0x80000000;
    }

    AuxQuadTree* qdtree = node->m_QuadTree;
    if (!qdtree && node->m_Parent)
        qdtree = node->m_Parent->GetEntityQuadTreeOrParentQuadTree();

    if (qdtree && node->m_GlobalIdInSceneList >= 0 &&
        node->m_GlobalIdInSceneList < (int)NodesList.size())
    {
        AuxQuadTree* const nodeQdtree = AuxQuadTree::GetForNode(node);
        if (nodeQdtree && nodeQdtree != qdtree)
            NodesList[node->m_GlobalIdInSceneList].BoundA |= 1;
        else
            NodesList[node->m_GlobalIdInSceneList].BoundA &= ~1;
    }

    if (node->m_GlobalIdInBlockigList >= 0)
        NodesWithUpdateOrBlockingScripts[node->m_GlobalIdInBlockigList].m_Flags.m_Id =
            (short)((node->m_Flags.m_Flags & 0xFFF) | ((node->m_Flags.m_Flags >> 16) & 1));

    if (node->m_QuadTree)
        node->m_QuadTree->Refresh();

    for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
    {
        //  Port guard: a stale child entry (destroyed node still linked)
        //  cannot survive the body above. See SetFlags.
        if (!IsIntactNode(child))
            continue;
        _88E6A0(child);
    }
}

AuxQuadTree* Node::GetEntityQuadTreeOrParentQuadTree() const
{
    if (m_QuadTree)
        return m_QuadTree;

    Node* parentnode = m_Parent;
    while (true)
    {
        if (!parentnode)
            break;
        if (parentnode->m_QuadTree)
            return parentnode->m_QuadTree;

        parentnode = parentnode->m_Parent;
    }

    return nullptr;
}

void Node::_869EC0(const unsigned int paramind, const void* paramptr, DataType& paramtype)
{
    if (!Scene::RewindBuffer1DataPtr)
        return;

    *Scene::RewindBuffer1DataPtr++ = paramind & 0xFFF | (m_Id.Id << 8) | (m_Id.BlockId - 1) & 0xF000;
    Scene::RewindBuffer1DataPtr += paramtype.CopyNoAllocate((char*)paramptr, (char*)Scene::RewindBuffer1DataPtr);

    TransactionBuffer* tb = Scene::SceneInstance->m_RewindBuffer1;
    // Compare the space left in the rewind buffer, not a word indexed
    // by the absolute write address. ChunksTotal counts 32-bit words.
    const auto* end = reinterpret_cast<const int*>(tb->BufferData + tb->ChunksTotal);
    if (end - Scene::RewindBuffer1DataPtr < 1024)
        tb->_8AA1F0(&Scene::RewindBuffer1DataPtr);

    m_ScriptSlots[paramind / 8] |= 1 << (paramind & 7);
}

void Node::_869F80(const unsigned int paramind, const void* paramptr, DataType& paramtype)
{
    int* dataBuffer = g_SceneSaveLoad->GetEntityDataBuffer(m_Id.Id);
    if (dataBuffer)
    {
        *dataBuffer = paramind & 0xFFF | (m_Id.Id << 8) | (m_Id.BlockId - 1) & 0xF000;
        dataBuffer++;
        g_SceneSaveLoad->SaveEntityToDataBuffer(m_Id.Id, &dataBuffer[paramtype.CopyNoAllocate((char*)paramptr, (char*)dataBuffer)]);
    }

    m_PropertiesSlots[paramind / 8] |= 1 << (paramind & 7);
}

//  Purpose: port-side live-node predicate (pointer comparisons only,
//  no candidate dereference): rejects null/small/unaligned words, any
//  address already destroyed, and anything neither in the live-node
//  set (ctor/Destroy maintained; the asset pools retain dangling
//  entries after Destroy, so pool membership alone resurrects freed
//  nodes) nor the pools as fallback; the scene root is exempt (it is
//  not pool-registered). Called from TriggerGlobalScript's entry
//  guard and from script ports filtering param-slot Node* words
//  (e.g. traffic_vehicle_placeholder ParamNode).
bool Node::IsLiveRegisteredNode(const Node* node)
{
    if (!node || (uintptr_t)node < 0x1000000 || ((uintptr_t)node & 3) != 0)
        return false;
    if ((Node*)Scene::SceneInstance == node)
        return true;
    if (g_DestroyedNodes.count(node) != 0)
        return false;
    if (g_LiveNodes.count(node) != 0)
        return true;
    if (!g_AssetManager)
        return false;
    for (int b = 0; b < 6; ++b)
        for (Entity* e : g_AssetManager->m_NodesList[b])
            if ((Node*)e == node)
                return true;
    return false;
}

//  Purpose: tell a usable node from a reclaimed one before a virtual call.
//  IsLiveRegisteredNode answers "is this address one of ours" and keeps the
//  asset-pool fallback for creation paths that bypass the ctor; that fallback
//  also accepts pooled addresses whose node was already destroyed, which is
//  fine for a pointer comparison but not for dispatch. This predicate adds the
//  one check that distinguishes the two: Node::Destroy ends with ~Node, which
//  clears the vtable word, and the memory is not reused by a new Node until
//  the ctor runs. Used by the walks reached through containers (the aux
//  quad-tree owner refresh and the SetFlags subtree refresh), where a
//  destroyed-but-still-linked node previously reached
//  AuxQuadTree::CopyOwnerBounds and crashed on the null vptr.
bool Node::IsIntactNode(const Node* node)
{
    if (!IsLiveRegisteredNode(node))
        return false;
    const uintptr_t vtable = *reinterpret_cast<const uintptr_t*>(node);
#ifdef PLATFORM_LINUX
    //  A recycled chunk keeps the previous owner's words, so a stale pointer can
    //  look like a node with a "live" vtable word. Require an actual node-class
    //  vtable (image data whose first slots are executable) before dispatching.
    if (IsPlausibleNodeVtable(vtable))
        return true;
#else
    if (vtable != 0 && (vtable & 3) == 0)
        return true;
#endif
    //  Port diagnostic (TOD_NODE_TRACE): the address is one the port knows,
    //  but its vtable word is gone, i.e. it was destroyed and its memory
    //  reclaimed while still reachable through a chain. Report the dead node
    //  and the parent it believed it had so the stale link can be traced back
    //  to the destroy that failed to unlink it.
    if (std::getenv("TOD_NODE_TRACE"))
    {
        static int deadLinksLogged = 0;
        if (deadLinksLogged < 60)
        {
            ++deadLinksLogged;
            LogDump::LogA((char*)"DEADLINK node=%p vptr=%p deadParent=%p inDestroyed=%d\n",
                          (const void*)node, (const void*)vtable,
                          (const void*)((const Node*)node)->m_Parent,
                          (int)g_DestroyedNodes.count(node));
        }
    }
    return false;
}

void Node::TriggerGlobalScript(int scriptId, void* args)
{
    //  Port-only send census (TOD_SCRIPT_CENSUS). Every script command in the
    //  game arrives here, so this is the one place that can say what fraction
    //  of sends actually reach a state machine. The three outcomes are:
    //    handled  - the node's own script thread had a matching frame and ran
    //               the state handler
    //    started  - the entity type's ScriptsList had the command and invoked
    //               it (this is how a script that is not running begins)
    //    dropped  - neither: the send is lost with no diagnostic
    //  A large dropped share is the "the scripts never fire" symptom; the
    //  per-command tally names which sends are being lost.
    const bool census = std::getenv("TOD_SCRIPT_CENSUS") != nullptr;
    if (census)
        ++g_SendTotal;
    //  Purpose: diagnostic (TOD_TRACE_INIT) for the scene/block init methods
    //  (0x13A/0x13B/0x161/0x1DA broadcast by Scene::Start and the block-load
    //  walk, plus that walk's 0x1D7/0x2BE). Those sends are what wires a
    //  node's controller chain at creation: for example vehicle_ai's 0x13B
    //  state copies the vehicle root's param 0x48 ("MoveCtrl") into the
    //  AICtrl node's param 0xFC, and every vehicle velocity store resolves its
    //  receiver from that word. A node that never receives the init send keeps
    //  a null receiver, so print the target, its script type and the outcome.
    const bool traceInit = std::getenv("TOD_TRACE_INIT") != nullptr &&
        (scriptId == 0x13A || scriptId == 0x13B || scriptId == 0x161 ||
         scriptId == 0x1DA || scriptId == 0x1D7 || scriptId == 0x2BE);
    //  REA: 0x86A340 (Node::TriggerGlobalScript). Observed: if baked-script lookup
    //  @48A7E0 handles it, return; otherwise resolve the ScriptInfo from the base
    //  or own ScriptsList and invoke it on this+_f4 (or the vtable path via
    //  VirtualFunctionOffset).
    //  Port-side invalid-target guard: script sends whose target
    //  Node slot still holds a serialized id/small int (template
    //  nodes in the start walk; observed 0x10/0x60/0x90/0x102195)
    //  crash on the m_ScriptEntity deref below. Real node objects
    //  live in the process heap far above 16MB and 4-aligned;
    //  native holds resolved pointers in these slots.
    if ((uintptr_t)this < 0x1000000 || ((uintptr_t)this & 3) != 0)
    {
        if (census) ++g_SendBadTarget;
        return;
    }
    //  Port-side registered-node guard (pointer comparisons only,
    //  no dereference): pool-reused garbage targets (unresolved
    //  param-slot ids/strings that happen to look like heap
    //  pointers, observed 0x61697274) crash on the m_ScriptEntity
    //  deref below or deep inside the ScriptsList map. Native
    //  targets are always live registered nodes (or the scene root).
    if (!IsLiveRegisteredNode(this))
    {
        if (census) ++g_SendBadTarget;
        return;
    }
    if (!m_ScriptEntity)
    {
        if (census) ++g_SendBadTarget;
        return;
    }
    //  Port-only diagnostic (TOD_RT_TRACE). The realtime input controller owns
    //  the scene pause: its menu/rewind thread @758D60 fires scene
    //  TriggerScript(0x46,0x4B,{1}) on entry, then parks at state 15 until the
    //  Cache pp.0x314 menu node reports disabled. A pause that never gets a
    //  matching {0} freezes the whole scene script pump, so log every command
    //  this script receives with the sender and the thread frame that will
    //  consume it; the mode installers (0x3A1/0x3A4/0x3F1) and the 0x3EF
    //  teardown then name whoever opened and closed the mode. Runs after the
    //  target guards, so the entity type and the sender are safe to read.
    if (std::getenv("TOD_RT_TRACE") && m_ScriptEntity->TypeName.m_Str &&
        std::strncmp(m_ScriptEntity->TypeName.m_Str, "master_control_realtime_input_ctrl",
                     sizeof("master_control_realtime_input_ctrl") - 1) == 0)
    {
        static int logged = 0;
        if (logged < 4000)
        {
            ++logged;
            Node* const sender = ScriptThread::CurrentScriptNode;
            const bool senderLive = sender != nullptr && IsLiveRegisteredNode(sender);
            ScriptThread* const thread = (m_ScriptData ? m_ScriptData->m_ScriptThread : nullptr);
            LogDump::LogA((char*)"RTSEND id=0x%X target=%p(%s) sender=%p(%s) stack=%d state=%d "
                          "sleep=%d susp=%d saved=%d\n",
                          (unsigned)scriptId, (const void*)this, m_Name ? m_Name : "",
                          (const void*)sender,
                          (senderLive && sender->m_Name) ? sender->m_Name : "",
                          thread ? thread->CallStackSize() : -1,
                          thread ? thread->CurrentStackState() : -1,
                          thread ? (int)thread->IsSleeping() : -1,
                          thread ? (int)thread->IsSuspended() : -1,
                          thread ? (int)thread->HasSavedCallStack() : -1);
        }
    }
    //  Port-only drop classifier: a send ends here only when it started nothing.
    //  What matters for "the scripts never fire" is whether the target was a
    //  scripted node that should have reacted (it already owns a ScriptThread,
    //  so the command belongs to that thread's state machine and the dispatch
    //  failed to match its call stack) or a plain node that simply has no such
    //  command (native drops those too, and they are not a defect).
    const auto noteDrop = [&](const char* cause) {
        if (traceInit)
            LogDump::LogA((char*)"INITDROP id=0x%X target=%p(%s,%s) cause=%s\n",
                          (unsigned)scriptId, (const void*)this,
                          m_Name ? m_Name : "",
                          (m_ScriptEntity && m_ScriptEntity->TypeName.m_Str)
                              ? m_ScriptEntity->TypeName.m_Str : "",
                          cause);
        if (!census)
            return;
        ++g_SendDropped;
        const bool scripted = m_ScriptData && m_ScriptData->m_ScriptThread;
        if (scripted)
            ++g_SendDroppedScripted;
        else
            ++g_SendDroppedPlain;
        ++g_DropCauseById[std::string(cause) + ":" + (scripted ? "scripted" : "plain")];
        const char* const typeName = (m_ScriptEntity && m_ScriptEntity->TypeName.m_Str)
                                         ? m_ScriptEntity->TypeName.m_Str : "?";
        //  Resolve the numeric command id back to the name the game data uses,
        //  so a lost send reads "Bone.update_curves" instead of "Bone.0x314".
        char commandName[96] = {};
        {
            const unsigned short commandIndex = (unsigned short)scriptId;
            const char* const signature = commandIndex < GlobalCommandsList.size()
                                              ? GlobalCommandsList[commandIndex].GetFullName() : nullptr;
            if (signature)
            {
                const char* const parenthesis = std::strchr(signature, '(');
                const size_t length = parenthesis ? (size_t)(parenthesis - signature) : std::strlen(signature);
                std::snprintf(commandName, sizeof(commandName), "%.*s", (int)length, signature);
            }
            else
            {
                std::snprintf(commandName, sizeof(commandName), "0x%x", (unsigned)commandIndex);
            }
        }
        ++g_DroppedByType[std::string(typeName) + "." + commandName];
        if (scripted)
            ++g_DroppedScriptedByType[std::string(typeName) + "." + commandName];
        ++g_DroppedById[(short)scriptId];
    };
    if (m_ScriptEntity->Script && m_ScriptEntity->Script->_48A7E0(this, scriptId, args))
    {
        if (census) ++g_SendHandled;
        if (traceInit)
            LogDump::LogA((char*)"INITHANDLED id=0x%X target=%p(%s,%s)\n",
                          (unsigned)scriptId, (const void*)this,
                          m_Name ? m_Name : "",
                          m_ScriptEntity->TypeName.m_Str ? m_ScriptEntity->TypeName.m_Str : "");
        return;
    }
    {
        //  Port-side guard: base-entity types whose Parent was never
        //  set (observed null Parent -> ScriptsList map at 0x2C,
        //  SIGSEGV in the start walk via prop_root 0x11E sends).
        EntityType* const entityType = m_ScriptEntity->IsBaseEntity ? m_ScriptEntity->Parent : m_ScriptEntity;
        if (!entityType)
        {
            noteDrop("noParent");
            return;
        }
        //  Port guard: a stale/reused EntityType (observed after the
        //  MM092 teardown) has a corrupted ScriptsList tree; only
        //  dereference types still in the live DataType registry.
        bool entityTypeKnown = false;
        for (DataType* const registered : TypesList)
        {
            if ((const DataType*)entityType == registered)
            {
                entityTypeKnown = true;
                break;
            }
        }
        if (!entityTypeKnown)
        {
            noteDrop("staleType");
            return;
        }
        //  Registered-but-not-an-EntityType objects (plain DataTypes
        //  sharing the registry) have no ScriptsList at this offset;
        //  require the entity type id before touching the map.
        if (entityType->TypeId != DataType::TYPE_ENTITY)
        {
            noteDrop("notEntityType");
            return;
        }
        const auto scriptIt = entityType->ScriptsList.find((unsigned short)scriptId);
        EntityType::ScriptInfo* scriptinfo = scriptIt != entityType->ScriptsList.end() ? scriptIt->second : nullptr;
        if (!scriptinfo)
        {
            noteDrop("noScriptInfo");
            return;
        }
        if (census) ++g_SendStarted;
#ifdef INCLUDE_FIXES
        ((Entity*)(this + (int)scriptinfo->_f4)->*(scriptinfo->ScriptPtr))(args);
#else
        if (scriptinfo->VirtualFunctionOffset)
            scriptinfo->ScriptPtr((void*)(this + (int)scriptinfo->_f4 + (int)scriptinfo->_f8), args);
        else
            scriptinfo->ScriptPtr((void*)(this + (int)scriptinfo->_f4), args);
#endif
        if (traceInit)
            LogDump::LogA((char*)"INITSTARTED id=0x%X target=%p(%s,%s)\n",
                          (unsigned)scriptId, (const void*)this,
                          m_Name ? m_Name : "",
                          entityType->TypeName.m_Str ? entityType->TypeName.m_Str : "");
    }
}

void Node::_88C310(CameraMatrix* cammat)
{
    //  @88C310: per-node render/LOD update. Nodes whose flags mark them disabled
    //  or invisible (and cutscene-disabled nodes) are skipped; the rest get
    //  instantiated, LOD distance updated from the camera matrix and rendered.
    //  Children are always visited.
    //  Port-side guards: the fragment-linked tree can contain sibling
    //  cycles / over-deep chains the native tree never had (observed
    //  100% CPU hang on the first Scene::Render walk); cap depth
    //  (NodeTick precedent) and sibling iterations.
    //  Iterative explicit-stack walk mirroring the recursion above.
    struct Frame { Node* node; Node* child; int siblingBudget; };
    std::vector<Frame> stack;
    stack.push_back({ this, m_FirstChild, 4096 });
    const int maxDepth = 64;
    //  Body for the root is inlined below via the same code path as
    //  children: process node, then descend.
    auto processNode = [&](Node* n) {
        //  Port guard: a stale node freed during teardown has a
        //  zeroed/garbage vptr word; virtual Instantiate/Render
        //  dispatch on it crashes (same class as the NodeTick
        //  null-vptr Update crash after the MM092 load). The
        //  ctor/Destroy live set is authoritative; the vptr range
        //  check additionally covers pool-fallback candidates.
        if (!IsLiveRegisteredNode(n))
            return;
        const uintptr_t vptr = *reinterpret_cast<const uintptr_t*>(n);
        if (vptr < 0x1000000 || (vptr & 3) != 0)
            return;
#ifdef PLATFORM_LINUX
        //  Validate the Instantiate/Render vtable slots themselves:
        //  a chunk freed bypassing Destroy/~Node can carry a heap
        //  free-list pointer as its first word (passes the range
        //  check) whose virtual slots read null. (Itanium PMF
        //  encoding: virtual ptr = slot*sizeof(void*) + 1.)
        static const size_t instantiateSlot = [] {
            auto pmf = &Node::Instantiate;
            uintptr_t raw = 0;
            std::memcpy(&raw, &pmf, sizeof(raw));
            return (size_t)((raw - 1) / sizeof(void*));
        }();
        static const size_t renderSlot = [] {
            auto pmf = &Node::Render;
            uintptr_t raw = 0;
            std::memcpy(&raw, &pmf, sizeof(raw));
            return (size_t)((raw - 1) / sizeof(void*));
        }();
        void* const* const vtable = reinterpret_cast<void* const*>(vptr);
        if (!vtable[instantiateSlot] || (uintptr_t)vtable[instantiateSlot] < 0x1000000)
            return;
        if (!vtable[renderSlot] || (uintptr_t)vtable[renderSlot] < 0x1000000)
            return;
        //  Slots must point into the executable image (a reused
        //  chunk's free-list word is a heap pointer whose "slots"
        //  are heap data; observed dispatch into the heap).
        if (!IsEngineCodeAddress((uintptr_t)vtable[instantiateSlot]) ||
            !IsEngineCodeAddress((uintptr_t)vtable[renderSlot]))
            return;
#endif
        if ((n->m_Flags.m_Flags & 0x10001) == 0 && !n->m_Flags.Invisible)
        {
            if (n->m_Id.HasPosition)
            {
                n->Instantiate();
                n->m_Id.HasPosition = false;
            }
            if (n->m_QuadTree)
            {
                const float dx = n->m_QuadTree->m_Bounds.x - cammat->m_Vec[0].x;
                const float dy = n->m_QuadTree->m_Bounds.y - cammat->m_Vec[0].y;
                const float dz = n->m_QuadTree->m_Bounds.z - cammat->m_Vec[0].z;
                //  Native @88C3D8-@88C40F: squares are summed in
                //  x87 and converted with the float->int64 helper
                //  @951640 (fistpll dance, not sqrt), so m_LodDistance
                //  holds the SQUARED distance; ApplySetLodLevel89FAE0
                //  takes sqrt() of it. The previous sqrtf here made
                //  every model's distance the sqrt of native's, so
                //  the fade test underflowed against MinFadeDist and
                //  all models landed in LOD 6 (invisible).
                n->m_QuadTree->m_LodDistance = (int)((dx * dx) + (dy * dy) + (dz * dz));
                n->m_QuadTree->_8A1310(cammat, (int)(n->m_QuadTree->m_Bounds.a * 4.0f + 1.0f));
            }
            n->Render();
        }
    };
    processNode(this);
    while (!stack.empty())
    {
        Frame& fr = stack.back();
        Node* child = fr.child;
        if (!child || fr.siblingBudget-- <= 0 || (int)stack.size() > maxDepth)
        {
            stack.pop_back();
            continue;
        }
        fr.child = child->m_NextSibling;
        //  Port guard: a destroyed node can still sit in the sibling chain
        //  while its memory is already reclaimed. The dynamic_cast below
        //  reads the vtable's typeinfo pointer and faults (observed in
        //  __dynamic_cast on the MM010 start frame). Skip it entirely.
        if (!IsIntactNode(child))
            continue;
#ifdef PLATFORM_LINUX
        // A detached model and its effects otherwise draw at the actor's
        // feet. Leave bones and independently positioned child nodes alone.
        if (auto* character = IsIntactNode(fr.node) ? dynamic_cast<Character*>(fr.node) : nullptr)
        {
            if (dynamic_cast<Model*>(child) && !character->IsAttached(child))
            {
                Vector4f pos, origin;
                child->GetWorldPos(pos);
                character->GetWorldPos(origin);
                if (pos.x == origin.x && pos.y == origin.y && pos.z == origin.z)
                    continue;
                if (character->m_Parent)
                {
                    character->m_Parent->GetWorldPos(origin);
                    if (std::fabs(pos.x - origin.x) < .001f && std::fabs(pos.y - origin.y) < .001f &&
                        std::fabs(pos.z - origin.z) < .001f)
                        continue;
                }
            }
        }
#endif
        processNode(child);
        if (IsIntactNode(child))
            stack.push_back({ child, child->m_FirstChild, 4096 });
    }
    return;
}

void Node::InstantiateAllChildren()
{
    Instantiate();

    for (Node* n = m_FirstChild; n; n = n->m_NextSibling)
        n->InstantiateAllChildren();
}

void Node::DestroyChildren()
{
    for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
    {
        //  Port guard: the child chain can already contain a destroyed node
        //  (its vtable word is cleared), and both calls below are virtual.
        //  See Node::_88C310 / Helper_62E180.
        if (!IsIntactNode(child))
        {
            if (std::getenv("TOD_NODE_TRACE"))
                LogDump::LogA((char*)"DESTROYCHILDREN dead child=%p parent=%p\n", (const void*)child, (const void*)this);
            continue;
        }
        child->DestroyFrameBuffers();
        child->DestroyChildren();
    }
}

void Node::ClearFromBlockingList()
{
    if (m_GlobalIdInBlockigList >= 0)
    {
        NodesWithUpdateOrBlockingScripts[m_GlobalIdInBlockigList].m_Node = nullptr;
        m_GlobalIdInBlockigList = -1;
    }
}

void Node::ClearFromSceneList()
{
    if (m_GlobalIdInSceneList >= 0)
    {
        NodesList[m_GlobalIdInSceneList].QDTree = 0;
        m_GlobalIdInSceneList = -1;
    }
}

void Node::SetFragment(const char* const fragmentpath)
{
    Node* child = m_FirstChild;
    if (child)
    {
        Node* sibling;
        do
        {
            sibling = child->m_NextSibling;
            child->Destroy();
            child = sibling;
        } while (sibling);
    }

    delete m_Fragment;
    m_Fragment = nullptr; // avoid reusing the freed Fragment on the next SetFragment call

    if (!fragmentpath)
        return;

    if (!m_Fragment)
        m_Fragment = new Fragment(this);

    String respath;
    String fullfragmpath;
    g_AssetManager->GetResourcePath(respath, fragmentpath);
    _891E70(respath, fullfragmpath);

    const size_t tstscrpathlen = strlen("/data/scripts/testing/fragments");
    if (strncmp(respath.m_Str, "/data/scripts/testing/fragments", tstscrpathlen) == 0)
    {
        fullfragmpath = "/data/scripts/fragments";
        fullfragmpath.Append(&respath.m_Str[tstscrpathlen]);
    }

    if (strcmp(fullfragmpath.m_Str, fragmentpath))
        LogDump::LogA("unmapped %s -> %s\n", fragmentpath, fullfragmpath.m_Str);

    if (static const bool fragmentTrace = std::getenv("TOD_FRAGMENT_TRACE") != nullptr; fragmentTrace)
        LogDump::LogA("[fragtrace] SetFragment authored='%s' mapped='%s' HasFragment=%d\n",
                      fragmentpath, fullfragmpath.m_Str, (int)m_Flags.HasFragment);

    if (m_Flags.HasFragment)
    {
        m_Fragment->LoadResourceFile(fullfragmpath.m_Str);
        m_Fragment->ApplyFragment();
    }
    else
        m_Fragment->SetFragmentName(fullfragmpath.m_Str);
}

void Node::TryInstantiate()
{
    if (m_GlobalIdInBlockigList < 0)
        m_Id.HasPosition = true;
    else
        Instantiate();
}

void Node::_891E70(const String& s, String& outs)
{
    if (FileBuffer::DirectoryMappingsList.size() <= 0)
    {
        outs = s;
        return;
    }

    bool mapped = false;
    for (unsigned int i = 0; i < FileBuffer::DirectoryMappingsList.size(); ++i)
    {
        if (strncmp(s.m_Str, FileBuffer::DirectoryMappingsList[i].m_String_1.m_Str, FileBuffer::DirectoryMappingsList[i].m_String_1.m_Length) == NULL)
        {
            outs = FileBuffer::DirectoryMappingsList[i].m_String_2.m_Str;
            outs.Append(&s.m_Str[FileBuffer::DirectoryMappingsList[i].m_String_1.m_Length]);
            mapped = true;
        }
    }

    if (!mapped)
        outs = s;
}

void Node::Register()
{
    tNode = new EntityType("Node");
    tNode->InheritFrom(tEntity);
    tNode->SetCreator((CREATOR)Create);

    tNode->RegisterProperty(tSTRING, "typename", (EntityGetterFunction)&GetTypename, NULL, NULL, NULL, nullptr, NULL, NULL, -1, "control=static", NULL, NULL, -1);
    tNode->RegisterProperty(tSTRING, "script", (EntityGetterFunction)&GetScript, NULL, NULL, NULL, (EntitySetterFunction)&SetScript, NULL, NULL, NULL, "control=resource|type=*.script", NULL, NULL, -1);
    tNode->RegisterProperty(tINTEGER, "order", (EntityGetterFunction)&GetOrder, NULL, NULL, NULL, (EntitySetterFunction)&SetOrder, NULL, NULL, NULL, nullptr, NULL, NULL, -1);
    tNode->RegisterProperty(tINTEGER, "renderordergroup", (EntityGetterFunction)&GetRenderOrderGroup, NULL, NULL, NULL, (EntitySetterFunction)&SetRenderOrderGroup, NULL, NULL, NULL, "control=slider|min=-1|max=4", NULL, NULL, -1);
    tNode->RegisterProperty(tEntity, "parent", (EntityGetterFunction)&GetParent, NULL, NULL, NULL, (EntitySetterFunction)&SetParent, NULL, NULL, NULL, nullptr, NULL, NULL, 1);
    tNode->RegisterProperty(tTRUTH, "disable_on_cutscene", (EntityGetterFunction)&ShouldDisableOnCutscene, NULL, NULL, NULL, (EntitySetterFunction)&SetShouldDisableOnCutscene, NULL, NULL, NULL, "control=truth", NULL, NULL, -1);
    tNode->RegisterProperty(tSTRING, "fragment", (EntityGetterFunction)&GetFragment, NULL, NULL, NULL, (EntitySetterFunction)&SetFragment, NULL, NULL, NULL, "control=resource|type=*.fragment", NULL, NULL, -1);
    tNode->RegisterProperty(tINTEGER, "flags", (EntityGetterFunction)&GetFlags, NULL, NULL, NULL, (EntitySetterFunction)&SetFlags, NULL, NULL, NULL, "control=flags|flag0=disable|flag1=dynamic|flag2=invisible|flag3=lock|flag4=open|flag5=volatile|flag6=disable collision|flag7=d.b.r.|flag8=l.s.r.|flag9=purge names|flag10=e.r.r|flag11=f.r.r", NULL, NULL, 2);
    tNode->RegisterProperty(tINTEGER, "representation", (EntityGetterFunction)&GetRepresentation, NULL, NULL, NULL, nullptr, NULL, NULL, -1, nullptr, NULL, NULL, -1);
    tNode->RegisterProperty(tVECTOR, "pos", (EntityGetterFunction)&GetPos, NULL, NULL, NULL, (EntitySetterFunction)&SetPos, NULL, NULL, NULL, "control=string", NULL, NULL, 3);
    tNode->RegisterProperty(tQUATERNION, "orient", (EntityGetterFunction)&GetOrient, NULL, NULL, NULL, (EntitySetterFunction)&SetOrient, NULL, NULL, NULL, "control=string", NULL, NULL, 4);
    tNode->RegisterProperty(tTRUTH, "use_aux_quadtree", (EntityGetterFunction)&ShouldUseAuxQuadTree, NULL, NULL, NULL, (EntitySetterFunction)&SetShouldUseAuxQuadTree, NULL, NULL, NULL, "control=truth", NULL, NULL, 5);
    tNode->RegisterProperty(tSTRING, "name", (EntityGetterFunction)&GetName, NULL, NULL, NULL, (EntitySetterFunction)&SetName, NULL, NULL, NULL, "control=string", NULL, NULL, -1);
    tNode->RegisterProperty(tNUMBER, "lod_threshold", (EntityGetterFunction)&GetLodThreshold, NULL, NULL, NULL, (EntitySetterFunction)&SetLodThreshold, NULL, NULL, NULL, "control=slider|min=0|max=0.4|step=0.01", NULL, NULL, 8);
    tNode->RegisterProperty(tNUMBER, "fade_threshold", (EntityGetterFunction)&GetFadeThreshold, NULL, NULL, NULL, (EntitySetterFunction)&SetFadeThreshold, NULL, NULL, NULL, "control=slider|min=0|max=0.2|step=0.01", NULL, NULL, 9);
    tNode->RegisterProperty(tTRUTH, "slow_fade", (EntityGetterFunction)&ShouldSlowFade, NULL, NULL, NULL, (EntitySetterFunction)&SetShouldSlowFade, NULL, NULL, NULL, "control=truth", NULL, NULL, -1);
    tNode->RegisterProperty(tNUMBER, "traverse_distance", (EntityGetterFunction)&GetTraverseDistance, NULL, NULL, NULL, (EntitySetterFunction)&SetTraverseDistance, NULL, NULL, NULL, nullptr, NULL, NULL, -1);
    tNode->RegisterProperty(tEntity, "scene", (EntityGetterFunction)&GetScene, NULL, NULL, NULL, nullptr, NULL, NULL, -1, nullptr, NULL, NULL, -1);
    tNode->RegisterProperty(tEntity, "firstchild", (EntityGetterFunction)&GetFirstChild, NULL, NULL, NULL, nullptr, NULL, NULL, -1, nullptr, NULL, NULL, -1);
    tNode->RegisterProperty(tEntity, "nextsibling", (EntityGetterFunction)&GetNextSibling, NULL, NULL, NULL, nullptr, NULL, NULL, -1, nullptr, NULL, NULL, -1);
    tNode->RegisterProperty(tNUMBER, "lod_distance", (EntityGetterFunction)&GetLodDistance, NULL, NULL, NULL, nullptr, NULL, NULL, -1, nullptr, NULL, NULL, -1);
    tNode->RegisterProperty(tNUMBER, "lod_fade", (EntityGetterFunction)&GetLodFade, NULL, NULL, NULL, nullptr, NULL, NULL, -1, nullptr, NULL, NULL, -1);
    tNode->RegisterProperty(tINTEGER, "lod", (EntityGetterFunction)&GetLod, NULL, NULL, NULL, nullptr, NULL, NULL, -1, nullptr, NULL, NULL, -1);
    tNode->RegisterProperty(tTRUTH, "is_tagged_for_unload", (EntityGetterFunction)&GetIsTaggedForUnload, NULL, NULL, NULL, nullptr, NULL, NULL, -1, nullptr, NULL, NULL, -1);
    tNode->RegisterProperty(tINTEGER, "unique_id0", (EntityGetterFunction)&GetUniqueId0, NULL, NULL, NULL, (EntitySetterFunction)&SetUniqueId0, NULL, NULL, NULL, nullptr, NULL, NULL, -1);
    tNode->RegisterProperty(tINTEGER, "unique_id1", (EntityGetterFunction)&GetUniqueId1, NULL, NULL, NULL, (EntitySetterFunction)&SetUniqueId1, NULL, NULL, NULL, nullptr, NULL, NULL, -1);
    tNode->RegisterProperty(tINTEGER, "UserType", (EntityGetterFunction)&GetUserType, NULL, NULL, NULL, (EntitySetterFunction)&SetUserType, NULL, NULL, NULL, "control=string", NULL, NULL, -1);
    tNode->RegisterProperty(tSTRING, "IgnoreList", (EntityGetterFunction)&GetIgnoreList, NULL, NULL, NULL, (EntitySetterFunction)&SetIgnoreList, NULL, NULL, NULL, "control=string", NULL, NULL, 7);

    tNode->RegisterScript("IsDisabled:truth", (EntityFunctionMember)&IsDisabled, NULL, NULL, NULL, nullptr, "IsDisabledMSG");
    tNode->RegisterScript("IsSuspended:truth", (EntityFunctionMember)&IsSuspended, NULL, NULL, NULL, nullptr, "IsSuspendedMSG");
    tNode->RegisterScript("move(vector)", (EntityFunctionMember)&Move, NULL, NULL, NULL, nullptr, "MoveMSG");
    tNode->RegisterScript("movelocal(vector)", (EntityFunctionMember)&MoveLocal, NULL, NULL, NULL, nullptr, "MoveLocalMSG");
    tNode->RegisterScript("setrotationx(number)", (EntityFunctionMember)&SetRotationX, NULL, NULL, NULL, nullptr, "SetRotationXMSG");
    tNode->RegisterScript("setrotationy(number)", (EntityFunctionMember)&SetRotationY, NULL, NULL, NULL, nullptr, "SetRotationYMSG");
    tNode->RegisterScript("setrotationz(number)", (EntityFunctionMember)&SetRotationZ, NULL, NULL, NULL, nullptr, "SetRotationZMSG");
    tNode->RegisterScript("rotate(quaternion)", (EntityFunctionMember)&Rotate, NULL, NULL, NULL, nullptr, "RotateMSG");
    tNode->RegisterScript("rotatex(number)", (EntityFunctionMember)&RotateX, NULL, NULL, NULL, nullptr, "RotateXMSG");
    tNode->RegisterScript("rotatey(number)", (EntityFunctionMember)&RotateY, NULL, NULL, NULL, nullptr, "RotateYMSG");
    tNode->RegisterScript("rotatez(number)", (EntityFunctionMember)&RotateZ, NULL, NULL, NULL, nullptr, "RotateZMSG");
    tNode->RegisterScript("rotatelocal(quaternion)", (EntityFunctionMember)&RotateLocal, NULL, NULL, NULL, nullptr, "RotateLocalMSG");
    tNode->RegisterScript("rotatelocalx(number)", (EntityFunctionMember)&RotateLocalX, NULL, NULL, NULL, nullptr, "RotateLocalXMSG");
    tNode->RegisterScript("rotatelocaly(number)", (EntityFunctionMember)&RotateLocalY, NULL, NULL, NULL, nullptr, "RotateLocalYMSG");
    tNode->RegisterScript("rotatelocalz(number)", (EntityFunctionMember)&RotateLocalZ, NULL, NULL, NULL, nullptr, "RotateLocalZMSG");
    tNode->RegisterScript("converttoworldspace(vector):vector", (EntityFunctionMember)&ConvertToWorldSpace, NULL, NULL, NULL, nullptr, "ConvertToWorldSpaceMSG");
    tNode->RegisterScript("convertfromworldspace(vector):vector", (EntityFunctionMember)&ConvertFromWorldSpace, NULL, NULL, NULL, nullptr, "ConvertFromWorldSpaceMSG");
    tNode->RegisterScript("convertdirectiontoworldspace(vector):vector", (EntityFunctionMember)&ConvertDirectionToWorldSpace, NULL, NULL, NULL, nullptr, "ConvertDirectionToWorldSpaceMSG");
    tNode->RegisterScript("convertdirectionfromworldspace(vector):vector", (EntityFunctionMember)&ConvertDirectionFromWorldSpace, NULL, NULL, NULL, nullptr, "ConvertDirectionFromWorldSpaceMSG");
    tNode->RegisterScript("getworldpos:vector", (EntityFunctionMember)&GetWorldPos, NULL, NULL, NULL, nullptr, "GetWorldPosMSG");
    tNode->RegisterScript("getworldorient:quaternion", (EntityFunctionMember)&GetWorldOrient, NULL, NULL, NULL, nullptr, "GetWorldOrientMSG");
    tNode->RegisterScript("setworldpos(vector)", (EntityFunctionMember)&SetWorldPos, NULL, NULL, NULL, nullptr, "SetWorldPosMSG");
    tNode->RegisterScript("setworldorient(quaternion)", (EntityFunctionMember)&SetWorldOrient, NULL, NULL, NULL, nullptr, "SetWorldOrientMSG");
    tNode->RegisterScript("findnode(string):entity", (EntityFunctionMember)&FindNode, NULL, NULL, NULL, nullptr, "FindNodeMSG");
    tNode->RegisterScript("setcontactfilter(integer)", (EntityFunctionMember)&SetContactFilter, NULL, NULL, NULL, nullptr, "SetContactFilterMSG");
    tNode->RegisterScript("contacts:integer", (EntityFunctionMember)&Contacts, NULL, NULL, NULL, nullptr, "ContactsMSG");
    tNode->RegisterScript("getcontactnormal(integer):vector", (EntityFunctionMember)&GetContactNormal, NULL, NULL, NULL, nullptr, "GetContactNormalMSG");
    tNode->RegisterScript("getcontactpoint(integer):vector", (EntityFunctionMember)&GetContactPoint, NULL, NULL, NULL, nullptr, "GetContactPointMSG");
    tNode->RegisterScript("getpeercontactpoint(integer):vector", (EntityFunctionMember)&GetPeerContactPoint, NULL, NULL, NULL, nullptr, "GetPeerContactPointMSG");
    tNode->RegisterScript("getselfrealnode(integer):entity", (EntityFunctionMember)&GetSelfRealNode, NULL, NULL, NULL, nullptr, "GetSelfRealNodeMSG");
    tNode->RegisterScript("getcontactnode(integer):entity", (EntityFunctionMember)&GetContactNode, NULL, NULL, NULL, nullptr, "GetContactNodeMSG");
    tNode->RegisterScript("getrealnode(integer):entity", (EntityFunctionMember)&GetRealNode, NULL, NULL, NULL, nullptr, "GetRealNodeMSG");
    tNode->RegisterScript("getcontactflags(integer):integer", (EntityFunctionMember)&GetContactFlags, NULL, NULL, NULL, nullptr, "GetContactFlagsMSG");
    tNode->RegisterScript("hascontactflags(integer,integer):truth", (EntityFunctionMember)&HasContactFlags, NULL, NULL, NULL, nullptr, "HasContactFlagsMSG");
    tNode->RegisterScript("getcontactsurfacepropfields(integer):integer", (EntityFunctionMember)&GetContactSurfacePropFields, NULL, NULL, NULL, nullptr, "GetContactSurfacePropFieldsMSG");
    tNode->RegisterScript("getcontactmaterialid(integer):integer", (EntityFunctionMember)&GetContactMaterialID, NULL, NULL, NULL, nullptr, "GetContactMaterialIDMSG");
    tNode->RegisterScript("getcontactregion(integer,list(vector),integer)", (EntityFunctionMember)&GetContactRegion, NULL, NULL, NULL, nullptr, "GetContactRegionMSG");
    tNode->RegisterScript("SetSafePos(vector,quaternion)", (EntityFunctionMember)&SetSafePos, NULL, NULL, NULL, nullptr, "SetSafePosMSG");
    tNode->RegisterScript("resolveobject(integer)", (EntityFunctionMember)&ResolveObject, NULL, NULL, NULL, nullptr, "ResolveObjectMSG");
    tNode->RegisterScript("resolveobjectusingprobe(integer,entity)", (EntityFunctionMember)&ResolveObjectUsingProbe, NULL, NULL, NULL, nullptr, "ResolveObjectUsingProbeMSG");
    tNode->RegisterScript("commitcollision", (EntityFunctionMember)&CommitCollision, NULL, NULL, NULL, nullptr, "CommitCollisionMSG");
    tNode->RegisterScript("createnode(string):entity", (EntityFunctionMember)&CreateNode);
    tNode->RegisterScript("destroynode(entity)", (EntityFunctionMember)&DestroyNode);
    tNode->RegisterScript("annotatepoint(vector,integer,integer)", (EntityFunctionMember)&AnnotatePoint);
    tNode->RegisterScript("annotateline(vector,vector,integer,integer)", (EntityFunctionMember)&AnnotateLine);
    tNode->RegisterScript("annotatesphere(vector,number,integer,integer)", (EntityFunctionMember)&AnnotateSphere);
    tNode->RegisterScript("setcurrentcamera(entity)", (EntityFunctionMember)&SetCurrentCamera, NULL, NULL, NULL, nullptr, "SetCurrentCameraMSG");
    tNode->RegisterScript("getcurrentcamera:entity", (EntityFunctionMember)&GetCurrentCamera, NULL, NULL, NULL, nullptr, "GetCurrentCameraMSG");
    tNode->RegisterScript("GetSharedProbe:entity", (EntityFunctionMember)&GetSharedProbe, NULL, NULL, NULL, nullptr, "GetSharedProbeMSG");
    tNode->RegisterScript("project(vector):vector", (EntityFunctionMember)&Project, NULL, NULL, NULL, nullptr, "ProjectMSG");
    tNode->RegisterScript("getscreensize:vector", (EntityFunctionMember)&GetScreenSize, NULL, NULL, NULL, nullptr, "GetScreenSizeMSG");
    tNode->RegisterScript("getplatform:integer", (EntityFunctionMember)&GetPlatform, NULL, NULL, NULL, nullptr, "GetPlatformMSG");
    tNode->RegisterScript("forcelodcalculation", (EntityFunctionMember)&ForceLodCalculation, NULL, NULL, NULL, nullptr, "ForceLodCalculationMSG");
    tNode->RegisterScript("ignorenode(entity)", (EntityFunctionMember)&IgnoreNode, NULL, NULL, NULL, nullptr, "IgnoreNodeMSG");
    tNode->RegisterScript("removeignorenode(entity)", (EntityFunctionMember)&RemoveIgnoreNode, NULL, NULL, NULL, nullptr, "RemoveIgnoreNodeMSG");
    tNode->RegisterScript("resetignorelist", (EntityFunctionMember)&ResetIgnoreList, NULL, NULL, NULL, nullptr, "ResetIgnoreListMSG");
    tNode->RegisterScript("purgenames", (EntityFunctionMember)&PurgeNames, NULL, NULL, NULL, nullptr, "PurgeNamesMSG");
    tNode->RegisterScript("fastsetpos(vector)", (EntityFunctionMember)&FastSetPos, NULL, NULL, NULL, nullptr, "FastSetPosMSG");
    tNode->RegisterScript("fastsetorient(quaternion)", (EntityFunctionMember)&FastSetOrient, NULL, NULL, NULL, nullptr, "FastSetOrientMSG");
    tNode->RegisterScript("touchpivot", (EntityFunctionMember)&TouchPivot, NULL, NULL, NULL, nullptr, "TouchPivotMSG");
    tNode->RegisterScript("touchthispivot", (EntityFunctionMember)&TouchThisPivot);
    tNode->RegisterScript("getblockid:integer", (EntityFunctionMember)&GetBlockID, NULL, NULL, NULL, nullptr, "GetBlockIDMSG");
    tNode->RegisterScript("getblockidbelow:integer", (EntityFunctionMember)&GetBlockIDBelow, NULL, NULL, NULL, nullptr, "GetBlockIDBelowMSG");

    tNode->PropagateProperties();
}

Node* Node::Create(AllocatorIndex)
{
    return new Node(NODE_MASK_POSITION);
}

Vector4f* NodePosition::GetPosition(Vector4f* outPos)
{
    ((Node*)(this - 9))->GetPos(*outPos);
    return outPos;
}

void NodePosition::GetOrientation(Orientation* outOrient)
{
    if (this + 6)
        *outOrient = *(Orientation*)(this + 6);
    else
        *outOrient = Orientation();
}

void NodePosition::CopyPositionToMatrix(DirectX::XMMATRIX* outMat)
{
    DirectX::XMMATRIX tempMat;

    ((Node*)(this - 9))->GetWorldMatrix(tempMat);

    outMat->r[0] = tempMat.r[3];
}

Orientation* NodePosition::GetWorldRotation(Orientation* rot)
{
    DirectX::XMMATRIX mat;

    ((Node*)(this - 9))->GetWorldMatrix(mat);   //  NOTE: this f'd up pointer math is here to get the pointer to the owner Node.

    //  @484D80: the native body calls the matrix-to-quaternion helper (@4691A0,
    //  the same one used by Node::GetWorldOrient) on the world matrix and
    //  returns the caller's buffer.
    *(DirectX::XMVECTOR*)rot = DirectX::XMQuaternionRotationMatrix(mat);

    return rot;
}
//  Purpose: collect this node's collision surface lists into a pair list --
//  the per-candidate registration step of CollisionProbe::Update_Impl
//  (@8B62B0, called twice per accepted candidate with the candidate node as
//  ECX and its CachedProbe's probe list as the argument; also called from
//  DynamicSurroundGeometry::_8FA270 @8FA66A with a stack pair list). A node
//  whose type chain does not reach tModel contributes its AuxQuadTree
//  field_38 word paired with itself; a Model contributes one pair per pivot
//  surface list (owner = the attached-effect node for that pivot, or this
//  node under a solo pivot); a PlaceHolder contributes only its collision
//  pivot's surface list (owner = its pivot node @+0x108, or itself).
//  Home: Node.cpp. Decl (Node.h): void _88F1E0(int32_t* pairList); // @88F1E0
void Node::_88F1E0(int32_t* pairList)
{
	//  Native tests byte +0x14 bit0 (EntityId.HasPosition in the port
	//  layout) and returns before registering anything. NOTE: the ported
	//  Model::_884860 (@884860) tests the same native byte as
	//  m_Flags.Disable; the two readings disagree, flagged for the main
	//  agent. This port follows the native offset.
	if (m_Id.HasPosition)
		return;

	//  First type-chain walk (m_ScriptEntity, Parent @+0x24): the
	//  non-Model branch.
	bool isModel = false;
	for (EntityType* type = m_ScriptEntity; type; type = type->Parent)
	{
		if (type == tModel) // @A3D848
		{
			isModel = true;
			break;
		}
	}

	if (!isModel)
	{
		if (!m_QuadTree)
			return;
		void* const surface = (void*)(uintptr_t)m_QuadTree->field_38; // native [m_QuadTree+0x38]
		if (!surface)
			return;
		const int32_t pair[2] = { (int32_t)(uintptr_t)surface, (int32_t)(uintptr_t)this };
		_892080(pairList, pair); // @892080 (native: ECX = pair list, stack = &pair)
		return;
	}

	//  Second type-chain walk: PlaceHolder-derived nodes take the
	//  collision-pivot branch, all other Models fall through to pivots.
	bool isPlaceholder = false;
	for (EntityType* type = m_ScriptEntity; type; type = type->Parent)
	{
		if (type == tPlaceholder) // @A3DFE0
		{
			isPlaceholder = true;
			break;
		}
	}

	Model* const model = (Model*)this; // Node is a friend of Model

	if (isPlaceholder)
	{
		const int pivot = ((PlaceHolder*)this)->GetCollisionPivot(); // @891180
		if (pivot == -1)
			return;

		ModelAsset* const asset = model->m_ModelRes ? (ModelAsset*)model->m_ModelRes.m_AssetPtr : nullptr;
		if (!asset)
			return;
		//  Native indexes the pivot array unchecked (begin @asset+0x30,
		//  stride 0x7C, surface list @+0x44, untagged & ~3; the port's
		//  field_44 is stored untagged, cf. Model::_884860). The bounds
		//  guard is port-side (GetCollisionPivot can return pivots other
		//  than -1 that are still out of range, e.g. negatives).
		if ((size_t)pivot >= asset->m_PivotsList.size())
			return;

		void* const surface = (void*)asset->m_PivotsList[pivot].field_44; // pivot surface-list pointer
		if (!surface)
			return;

		//  PlaceHolder::m_PlaceholderCollisionPivot (protected; native +0x108).
		Node* pivotNode = *(Node**)((char*)this + 0x108);
		if (!pivotNode)
			pivotNode = this;

		const int32_t pair[2] = { (int32_t)(uintptr_t)surface, (int32_t)(uintptr_t)pivotNode };
		_892080(pairList, pair); // @892080
		return;
	}

	//  Plain Model: one pair per pivot. Native dword @+0x64 high word is
	//  m_SoloPivot (limit 1, owner = this); otherwise the limit is the
	//  attached-effects count (native words @+0xA0 array / @+0xA4 count,
	//  8-byte AttachedEffect stride) and the owner is that effect's node.
	//  Native fetches _884860(i) twice per hit; the port fetch is pure.
	const bool solo = model->m_SoloPivot != 0;
	const int limit = solo ? 1 : (int)model->m_AttachedEffects.size();
	for (int i = 0; i < limit; ++i)
	{
		void* const surface = (void*)model->_884860(i); // @884860
		if (!surface)
			continue;

		Node* const owner = solo ? this : model->m_AttachedEffects[i].m_Node;
		const int32_t pair[2] = { (int32_t)(uintptr_t)surface, (int32_t)(uintptr_t)owner };
		_892080(pairList, pair); // @892080
	}
}

//  Purpose: collision-query builder (@8C67A0, body 0x8C67A0-0x8C73BC): the
//  shared first half of both object resolvers (ResolveObjectUsingProbe_Impl
//  @8C73C0 and ResolveObject_Impl @8C7C30). It walks the lazy-built node list
//  on the resolving node's CollisionInfo (quadTree->m_Owner->m_Collision),
//  filters out disabled/cutscene-disabled/locked and LOD-class-27 entries,
//  resolves each remaining node's collision surfaces (its AuxQuadTree contact
//  descriptor, its model pivot surface lists via @884860, or a placeholder's
//  single collision-pivot surface via @891180), keeps the surfaces whose
//  unpacked type mask intersects collisionMask, and appends one 0xA0 query
//  record per kept surface to the caller's container (real node, surface,
//  type mask, quadTree, world bounding sphere, original world matrix and
//  its @4684E0 transposition with row 3 overwritten by (0,0,0,1)). Finally it
//  writes the enclosing sphere of all appended records (world centres +/-
//  radius, centre = midpoint, radius = half the diagonal) to outSphere; with
//  no records the native +-1e12 sentinels produce the corresponding huge
//  inverted sphere. Native calling convention is plain cdecl (4 stack args,
//  plain ret; both callers push 4 args and add esp,0x10) -- there is no ECX
//  this. Proposed declaration (Node.h, beside the two resolver statics):
//  static void _8C67A0(Vector4f& outSphere, AuxQuadTree* quadTree,
//                      const uint32_t collisionMask, CollisionQueryContainer* queries);
//  The @A3D891 cutscene-active byte is not declared in this port (Navigator
//  precedent), so only the @A3D892 (Script::CutsceneDisableAware) half of the
//  native cutscene gate is reproduced.
void Node::_8C67A0(Vector4f& outSphere, AuxQuadTree* quadTree, const uint32_t collisionMask, CollisionQueryContainer* queries)
{
	CollisionInfo* const collision = quadTree->m_Owner->m_Collision;

	//  Native int at CollisionInfo+0x78 (the field_78|m_GlobalIndex word):
	//  negative while unbuilt, triggering the lazy list build @8A63E0.
	if (*(const int*)&collision->field_78 < 0)
		collision->_8A63E0();	//  assumed: void _8A63E0(CollisionInfo*) (native ECX=this)

	for (int listIndex = 0; listIndex < (int)collision->m_List_1.size(); ++listIndex)
	{
		Node* const listNode = (Node*)(uintptr_t)(uint32_t)collision->m_List_1[listIndex];
		const uint32_t flags = listNode->m_Flags.m_Flags;

		if (((flags >> 16) | flags) & 1)
			continue;
		if ((flags & (1u << 28)) && Script::CutsceneDisableAware)
			continue;
		if (flags & 0x40)
			continue;

		AuxQuadTree* const auxTree = listNode->m_QuadTree;
		if (auxTree->m_UserType & 0x8000000)
			continue;

		Node* const auxOwner = auxTree->m_Owner;
		PlaceHolder* placeholder = nullptr;
		Node* modelNode = nullptr;
		int surfaceCount = 1;

		if (auxOwner)
		{
			for (EntityType* type = auxOwner->m_ScriptEntity; type; type = type->Parent)
			{
				if (type == tPlaceholder)
				{
					placeholder = (PlaceHolder*)auxOwner;
					break;
				}
			}

			for (EntityType* type = auxOwner->m_ScriptEntity; type; type = type->Parent)
			{
				if (type == tModel)
				{
					modelNode = auxOwner;
					break;
				}
			}

			if (modelNode && !((Model*)modelNode)->m_ModelRes.m_AssetPtr)
				modelNode = nullptr;

			if (modelNode)
			{
				if (!placeholder)
				{
					//  Native: solo-pivot word at Model+0x64 (high half) clear ->
					//  the attached-effects count at +0xa4, otherwise 1.
					Model* const model = (Model*)modelNode;
					surfaceCount = model->m_SoloPivot == 0 ? (int)model->m_AttachedEffects.size() : 1;
				}
				else
				{
					const int pivot = placeholder->GetCollisionPivot();	//  @891180
					surfaceCount = (pivot == -1 || !((Model*)placeholder)->m_ModelRes.m_AssetPtr) ? 0 : 1;
				}
			}
		}

		for (int surfaceIndex = 0; surfaceIndex < surfaceCount; ++surfaceIndex)
		{
			const int* surfaceData = nullptr;
			int surfaceTotal = 0;
			Node* realNode = nullptr;

			if (!modelNode)
			{
				//  Native descriptor {data,count} at AuxQuadTree+0x38 (field_38).
				const int* const descriptor = auxTree->field_38;
				if (descriptor)
				{
					surfaceData = *(const int* const*)descriptor;
					surfaceTotal = *(const int*)(descriptor + 1);
				}
				realNode = auxTree->m_Owner;
			}
			else if (placeholder)
			{
				const int pivot = placeholder->GetCollisionPivot();	//  @891180 (second call)
				ModelAsset* const asset = (ModelAsset*)((Model*)placeholder)->m_ModelRes.m_AssetPtr;
				//  Port guard: native indexes the pivot array unchecked.
				if (asset && pivot >= 0 && pivot < (int)asset->m_PivotsList.size())
				{
					std::vector<int>* const surfaces = asset->m_PivotsList[pivot].field_44;
					if (surfaces)
					{
						surfaceData = surfaces->data();
						surfaceTotal = (int)surfaces->size();
					}
				}
				//  PlaceHolder::m_PlaceholderCollisionPivot at native +0x108
				//  (protected in the port; raw offset as in the native body).
				realNode = *(Node**)((char*)placeholder + 0x108);
				if (!realNode)
					realNode = placeholder;
			}
			else
			{
				Model* const model = (Model*)modelNode;
				std::vector<int>* const surfaces = model->_884860(surfaceIndex);	//  @884860
				if (surfaces)
				{
					surfaceData = surfaces->data();
					surfaceTotal = (int)surfaces->size();
				}
				realNode = model->m_SoloPivot == 0 ? model->m_AttachedEffects[surfaceIndex].m_Node : modelNode;
				if (!realNode || (((realNode->m_Flags.m_Flags >> 16) | realNode->m_Flags.m_Flags) & 1))
					continue;
			}

			if (!surfaceData || !realNode)
				continue;

			for (int i = 0; i < surfaceTotal; ++i)
			{
				CollisionVolumeInfo* const surface = (CollisionVolumeInfo*)(uintptr_t)((uint32_t)surfaceData[i] & ~3u);
				const uint32_t typeMask = (((surface->m_TypeMask >> 23) & 0xf) << 4) | ((surface->m_TypeMask >> 10) & 0xf);
				if (!(collisionMask & typeMask))
					continue;

				Vector4f sphere;
				surface->GetBoundingSphere(sphere);	//  @854130

				DirectX::XMMATRIX worldMatrix;
				realNode->GetWorldMatrix(worldMatrix);	//  @4842C0
				//  Native 0x40-byte matrix buffer; BasisMatrix34 is the same
				//  four Vector4f rows.
				const BasisMatrix34& world = *(const BasisMatrix34*)&worldMatrix;

				//  Native evaluation order (row0.x, row2.x, row1.x, row3.x ...).
				const float centerX = world.m_Rows[0].x * sphere.x + world.m_Rows[2].x * sphere.y + world.m_Rows[1].x * sphere.z + world.m_Rows[3].x;
				const float centerY = world.m_Rows[0].y * sphere.x + world.m_Rows[2].y * sphere.y + world.m_Rows[1].y * sphere.z + world.m_Rows[3].y;
				const float centerZ = world.m_Rows[0].z * sphere.x + world.m_Rows[2].z * sphere.y + world.m_Rows[1].z * sphere.z + world.m_Rows[3].z;

				CollisionQueryRecord record;
				record.m_Node = realNode;
				record.m_Surface = surface;
				record.m_TypeMask = typeMask;
				record.m_QuadTree = quadTree;
				record.m_WorldSphere = { centerX, centerY, centerZ, sphere.a };
				record.m_WorldMatrix = world;
				record.m_TransposedMatrix = world;
				TransposeBasisMatrix34(record.m_TransposedMatrix);	//  @4684E0
				//  Native overwrites the transposed row 3 with the
				//  constants at @9B70D4/@9B70E0 after the call.
				record.m_TransposedMatrix.m_Rows[3] = { 0.f, 0.f, 0.f, 1.f };

				if (queries->m_Capacity <= queries->m_Count)
				{
					const int wanted = queries->m_Count + 1;
					if (queries->m_Capacity < wanted)
					{
						queries->m_Capacity = (wanted >> 1) + wanted;
						_8C8AD0((int32_t*)queries);	//  assumed: void _8C8AD0(CollisionQueryContainer*) (native ECX=this)
					}
				}

				CollisionQueryRecord* const dest = (CollisionQueryRecord*)((char*)queries->m_Data + queries->m_Count * (int)sizeof(CollisionQueryRecord));
				if (dest)
					_8C8830(dest, &record);	//  assumed: void _8C8830(CollisionQueryRecord* dst, const CollisionQueryRecord* src) (native ECX=dst, 0xA0 copy)
				++queries->m_Count;
			}
		}
	}

	float minX = 1e12f, minY = 1e12f, minZ = 1e12f;
	float maxX = -1e12f, maxY = -1e12f, maxZ = -1e12f;

	for (int i = 0; i < queries->m_Count; ++i)
	{
		const CollisionQueryRecord& record = queries->m_Data[i];

		Vector4f sphere;
		record.m_Surface->GetBoundingSphere(sphere);	//  @854130

		const BasisMatrix34& mat = record.m_WorldMatrix;
		const float centerX = mat.m_Rows[0].x * sphere.x + mat.m_Rows[2].x * sphere.y + mat.m_Rows[1].x * sphere.z + mat.m_Rows[3].x;
		const float centerY = mat.m_Rows[0].y * sphere.x + mat.m_Rows[2].y * sphere.y + mat.m_Rows[1].y * sphere.z + mat.m_Rows[3].y;
		const float centerZ = mat.m_Rows[0].z * sphere.x + mat.m_Rows[2].z * sphere.y + mat.m_Rows[1].z * sphere.z + mat.m_Rows[3].z;

		const float loX = centerX - sphere.a;
		if (loX <= minX)
			minX = loX;
		const float loY = centerY - sphere.a;
		if (loY <= minY)
			minY = loY;
		const float loZ = centerZ - sphere.a;
		if (loZ <= minZ)
			minZ = loZ;

		const float hiX = centerX + sphere.a;
		if (hiX >= maxX)
			maxX = hiX;
		const float hiY = centerY + sphere.a;
		if (hiY >= maxY)
			maxY = hiY;
		const float hiZ = centerZ + sphere.a;
		if (hiZ >= maxZ)
			maxZ = hiZ;
	}

	const float extentX = maxX - minX;
	const float extentY = maxY - minY;
	const float extentZ = maxZ - minZ;
	outSphere = { extentX * 0.5f + minX, extentY * 0.5f + minY, extentZ * 0.5f + minZ, sqrtf(extentX * extentX + extentY * extentY + extentZ * extentZ) * 0.5f };
}


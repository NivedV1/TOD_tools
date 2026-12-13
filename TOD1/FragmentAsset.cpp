#include "FragmentAsset.h"
#include "Scene.h"
#include "Progress.h"
#include "StringType.h"
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

AssetInstance* FragmentAsset::Instance;

FragmentAsset::FragmentInfo::FragmentInfo(FragmentInfo** rhs, AllocatorIndex(*FindSuitableAllocatorProc)(size_t desiredsize, FragmentAsset*), FragmentAsset* owner)
{
    MESSAGE_CLASS_CREATED(FragmentInfo);

    field_10 = FindSuitableAllocatorProc;
    field_0 = NULL;
    field_4 = nullptr;
    field_8 = 0x80000000;
    field_14 = owner;
    field_C = (rhs && *rhs) ? (*rhs)->field_C : 10240;

    if (rhs && *rhs)
    {
        uint32_t* prevChunk = nullptr;
        uint32_t* srcChunk = reinterpret_cast<uint32_t*>((*rhs)->field_0);
        while (srcChunk)
        {
            const uint32_t dataBytes = srcChunk[1];
            const uint32_t* srcData = reinterpret_cast<const uint32_t*>(srcChunk[2]);
            auto* dstChunk = static_cast<uint32_t*>(
                MemoryManager::AllocatorsList[DEFAULT]->Allocate_A(12 + dataBytes, __FILE__, __LINE__));
            dstChunk[0] = 0;
            dstChunk[1] = dataBytes;
            dstChunk[2] = reinterpret_cast<uint32_t>(dstChunk + 3);
            if (srcData && dataBytes)
                memcpy(dstChunk + 3, srcData, dataBytes);

            if (!prevChunk)
                field_0 = reinterpret_cast<uint32_t>(dstChunk);
            else
                prevChunk[0] = reinterpret_cast<uint32_t>(dstChunk);
            prevChunk = dstChunk;
            srcChunk = reinterpret_cast<uint32_t*>(srcChunk[0]);
        }
    }
}

FragmentAsset::FragmentInfo::~FragmentInfo()
{
    MESSAGE_CLASS_DESTROYED(FragmentInfo);
}

FragmentAsset::FragmentAsset(char a1) : Asset(a1)
{
    MESSAGE_CLASS_CREATED(FragmentAsset);

    //  Native @85DD80 allocates FragmentData (24 bytes) from the
    //  DEFAULT MemoryManager pool (AllocatorsList @A3AFC0) and the
    //  destructor releases it via ReleaseMemory. The previous plain
    //  `new FragmentInfo` mismatched the pool release, corrupting
    //  allocator free lists (double-free detected later in
    //  unrelated delete[] calls during scene teardown, trace52).
    FragmentData = (FragmentInfo*)MemoryManager::AllocatorsList[DEFAULT]->Allocate_A(sizeof(FragmentInfo), __FILE__, __LINE__);
    if (FragmentData)
        new (FragmentData) FragmentInfo();
    field_24 &= ~2u;
}

FragmentAsset::~FragmentAsset()
{
    MESSAGE_CLASS_DESTROYED(FragmentAsset);

    MemoryManager::ReleaseMemory(FragmentData, false);
}

AllocatorIndex FragmentAsset::GetAllocatorForAsset(size_t size, FragmentAsset* asset)
{
    const int32_t biggerSize = size + 1024;

    if (biggerSize <= MemoryManager::AllocatorsList[CUTSCENE_OR_REWIND]->GetBiggestUsedMemoryBlock())
        return CUTSCENE_OR_REWIND;

    if (Scene::LoadingAssetBlock && biggerSize <= MemoryManager::AllocatorsList[DEFRAGMENTING]->GetBiggestUsedMemoryBlock())
        return DEFRAGMENTING;

    if (Scene::LoadingAssetBlock && biggerSize <= MemoryManager::AllocatorsList[MISSION_ASSETS]->GetBiggestUsedMemoryBlock())
        return MISSION_ASSETS;

    if (biggerSize <= MemoryManager::AllocatorsList[RENDERLIST]->GetBiggestUsedMemoryBlock())
        return RENDERLIST;

    return DEFAULT;
}

AssetInstance* FragmentAsset::GetInstancePtr() const
{
    return Instance;
}

void FragmentAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtr)
{
    const uint8_t* assetPtr = (uint8_t*)this;
    CompiledAssetInfo* assetInfoDataPtr = nullptr;
    assetInfoPtr->ParseInfo(&assetPtr, &assetInfoDataPtr, sizeof(FragmentAsset), 1, -1);

    if (assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::ZERO ||
        assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::ONE ||
        assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::TWO)
        _851430(assetInfoPtr, &assetInfoDataPtr);

    assetInfoPtr->_85E160((uint8_t**)&FragmentData,
                          (uint8_t**)&assetInfoPtr->AssetDataPtr, 2, -1);

    if (assetInfoPtr->AssetType != CompiledAssetInfo::tAssetType::THREE)
        return;

    AllocatorIndexForSize GetAllocatorIndex = nullptr;
    AllocatorIndex suitableAllocatorIndex = DEFAULT;

    if ((field_24 & 1) != 0)
        GetAllocatorIndex = GetAllocatorForAsset;

    if (GetAllocatorIndex)
        suitableAllocatorIndex = GetAllocatorIndex(sizeof(FragmentInfo), this);

    FragmentInfo* srcInfo = FragmentData;
    FragmentData = (FragmentInfo*)MemoryManager::AllocatorsList[suitableAllocatorIndex]->Allocate_A(sizeof(FragmentInfo), nullptr, NULL);
    *FragmentData = FragmentInfo(&srcInfo, GetAllocatorIndex, this);
}

void FragmentAsset::CreateInstance()
{
    Instance = new AssetInstance("fragment", (CREATOR)Create);
    Instance->m_FileExtensions.push_back("fragment");
    Instance->m_FileExtensions.push_back("scene");
    Instance->m_VerifyChecksum = true;

    Instance->SetAlignment(16, 1);
    Instance->SetAlignment(16, 2);
    Instance->SetAlignment(16, 0);
}

FragmentAsset* FragmentAsset::Create()
{
    return new FragmentAsset(0);
}

void FragmentAsset::ApplyFragmentResource(const int32_t entityId, bool)
{
    if ((field_24 & 2) != 0)
        return;

    FragmentInfo* fragmentData = (FragmentInfo*)ALIGN_4BYTES(FragmentData);
    const auto firstFragmentNode = fragmentData ? fragmentData->FindFirstNode() : nullptr;
    if (!fragmentData || !firstFragmentNode)
    {
        LogDump::LogA("WARNING! Tried to apply free'd fragment '%s' - stuff may be missing; FIXME\n", GetName());
        return;
    }

    static uint32_t uniqueId0 = GetPropertyIdByName("unique_id0:integer");
    static uint32_t uniqueId1 = GetPropertyIdByName("unique_id1:integer");
    static uint32_t uniqueId2 = GetPropertyIdByName("unique_id2:integer");
    static uint32_t uniqueId3 = GetPropertyIdByName("unique_id3:integer");
    //  "parent" is the Node property whose setter is Node::SetParent
    //  (Node.cpp RegisterProperty tEntity "parent"). Matched by global
    //  property id, the same namespace as propertyIndex in the walk.
    //  Deliberately not static-cached: a -1 result before canonical
    //  builtin registration must not disable buffering for later calls.
    const int orientPropertyId = GetPropertyIdByName("orient:quaternion");
    const int parentPropertyId = GetPropertyIdByName("parent:Entity");

    auto currentEntitiesIdsMap = g_AssetManager->m_EntityIdsMap;
    std::map<int, int> entitiesIdsMap;
    //  Owner-id contract (@85D990 consumer, @87F190 producer): entityId is
    //  the raw EntityId word >> 8, i.e. Id in bits 0..14 and BlockId in
    //  bits 15..17 (Entity.h EntityId layout). Convert it to the
    //  AddEntity composite (index | BlockId<<20) that FindEntityById's
    //  map branch expects, instead of forcing BlockId 1 (list 0), which
    //  resolved owners outside list 0 to the wrong slot. A zero BlockId
    //  field falls back to 1: that is the legacy Id-only encoding still
    //  passed by Scene.cpp (not edited here), whose owner sits in list 0.
    //  REA re-check of @87F190/@85D990 timed out on Ghidra startup in
    //  this session, so no pseudocode is treated as source here.
    const int ownerIndex = entityId & 0x7FFF;
    int ownerBlock = (entityId >> 15) & 7;
    if (ownerBlock == 0)
        ownerBlock = 1;
    entitiesIdsMap[0] = entityId > 0
        ? (ownerIndex | (ownerBlock << 20))
        : entityId;

    bool recordUnused;
    if (entityId <= 0)
    {
        g_AssetManager->m_EntityIdsMap = nullptr;
        recordUnused = false;
    }
    else
    {
        g_AssetManager->m_EntityIdsMap = &entitiesIdsMap;
        recordUnused = true;
    }

    //  Parent records are buffered as (child fragment id, raw parent ref)
    //  and re-applied after the walk. Inline, a parent record is lost
    //  when the child (or the parent) has not been created yet, the
    //  parent ref resolves through a nested fragment's swapped
    //  m_EntityIdsMap, or CopyAndAllocate converts it to null/wrong
    //  node at that moment; the setter is then skipped or detaches.
    std::vector<std::pair<int32_t, int32_t>> pendingParents;

    char nodePropertyData[128] = {};
    uint32_t* nextFragmentNodePtr = nullptr;
    //  TOD_FRAGMENT_TRACE walk-stall detector: FindNextNode can return
    //  the same record again when a record consumes 0 bytes, spinning
    //  the walk forever (observed: overdose load stalls inside the HUD
    //  fragment apply, CPU spinning, no further log output). Under the
    //  trace env, log the repeated record and break instead of hanging.
    static const bool fragmentTraceWalk = std::getenv("TOD_FRAGMENT_TRACE") != nullptr;
    uint32_t* prevFragmentNode = nullptr;
    long long stallIterations = 0;
    for (auto fragmentNode = fragmentData->FindNextNode(firstFragmentNode); fragmentNode; fragmentNode = fragmentData->FindNextNode(nextFragmentNodePtr))
    {
        const uint32_t* incomingNext = nextFragmentNodePtr;
        nextFragmentNodePtr = fragmentNode + 2;
        const auto nodeId = fragmentNode[0];
        const auto propertyIndex = fragmentNode[1] & 0xFFFFFF;
        const auto nodeType = (fragmentNode[1] >> 24) - 254;

        if (fragmentTraceWalk)
        {
            if (fragmentNode == prevFragmentNode)
            {
                LogDump::LogA("[fragtrace] WALK STALL repeat nodeId=%08x type=%d prop=%u prevConsumed=%td\n",
                              nodeId, nodeType, propertyIndex,
                              incomingNext - (prevFragmentNode + 2));
                break;
            }
            if (++stallIterations > 5000000)
            {
                LogDump::LogA("[fragtrace] WALK STALL iteration-cap nodeId=%08x type=%d prop=%u\n",
                              nodeId, nodeType, propertyIndex);
                break;
            }
        }
        prevFragmentNode = fragmentNode;

        if (fragmentTraceWalk)
            LogDump::LogA("[fragtrace] rec nodeId=%08x type=%d prop=%u\n", nodeId, nodeType, propertyIndex);

        if (nodeType)
        {
            if (nodeType == 1)
            {
                nextFragmentNodePtr += tSTRING->CopyAndAllocate((char*)nextFragmentNodePtr, nodePropertyData);
                const char* scriptName = *reinterpret_cast<const char* const*>(nodePropertyData);
                if (fragmentTraceWalk)
                    LogDump::LogA("[fragtrace] create nodeId=%08x script='%s'\n", nodeId, scriptName ? scriptName : "(null)");
                auto script = (EntityType*)DataType::LoadScript(scriptName);
                if (fragmentTraceWalk)
                    LogDump::LogA("[fragtrace] create nodeId=%08x loaded=%p\n", nodeId, (void*)script);
                if (static const bool fragmentTrace = std::getenv("TOD_FRAGMENT_TRACE") != nullptr; fragmentTrace && !script)
                    LogDump::LogA("[fragtrace] create FAILED script='%s' nodeId=%08x (LoadScript null)\n", scriptName, nodeId);
                tSTRING->Delete(nodePropertyData);

                if (!recordUnused)
                    g_AssetManager->m_FragmentMainNodeId = nodeId;

                auto scriptEntity = script ? (Entity*)script->CreateNode() : nullptr;
                if (recordUnused && scriptEntity)
                {
                    // Store a composite (index | (block+1)<<20) so
                    // AssetManager::FindEntityById can resolve it.
                    const int composite = (scriptEntity->m_Id.Id & 0xFF8FFFFF) |
                        (((int)scriptEntity->m_Id.BlockId & 7) << 20);
                    entitiesIdsMap[nodeId] = composite;
                }
            }
            else
            {
                const auto existingNode = g_AssetManager->FindEntityById(nodeId);
                if (propertyIndex >= GlobalPropertiesList.size())
                {
                    LogDump::LogA("Fragment property index %u out of range (max %zu) - stopping apply\n",
                                  propertyIndex, GlobalPropertiesList.size());
                    break;
                }
                auto* gp = GlobalProperty::GetById(propertyIndex);
                if (static const bool fragmentTrace = std::getenv("TOD_FRAGMENT_TRACE") != nullptr; fragmentTrace && gp->m_PropertyName && strcmp(gp->m_PropertyName, "fragment") == 0)
                    LogDump::LogA("[fragtrace] fragment prop nodeId=%08x existing=%p blockId=%u\n",
                                  nodeId, (void*)existingNode, (unsigned)(*(Entity::EntityId*)&nodeId).BlockId);
                auto nodeProperty = gp->m_PropertyType;
                if (parentPropertyId >= 0 && (int32_t)propertyIndex == parentPropertyId)
                {
                    //  Capture the raw ref before CopyAndAllocate converts
                    //  it to a Node* (possibly null/wrong at this point).
                    const int32_t rawParentRef = *(const int32_t*)nextFragmentNodePtr;
                    pendingParents.emplace_back((int32_t)nodeId, rawParentRef);
                }
                const int consumed = nodeProperty->CopyAndAllocate((char*)nextFragmentNodePtr, nodePropertyData);
                nextFragmentNodePtr += consumed;

                //  Apply for every resolved node, including nested-fragment
                //  (nonzero BlockId) records: FindEntityById resolves those
                //  through this fragment's id map above. The previous
                //  BlockId==0 restriction silently dropped all nested
                //  fragment properties (positions, sizes, ...) leaving
                //  HUD/menu sprites at the origin.
                if (existingNode && (int32_t)propertyIndex == orientPropertyId)
                {
                    // Fragments store XYZW. Node::SetOrient expects WXYZ and
                    // converts to scene storage itself, including for HUD parents.
                    float xyzw[4];
                    std::memcpy(xyzw, nodePropertyData, sizeof(xyzw));
                    const Orientation rotation{xyzw[3], xyzw[0], xyzw[1], xyzw[2]};
                    existingNode->CallPropertySetter(propertyIndex, &rotation);
                }
                else if (existingNode)
                    existingNode->CallPropertySetter(propertyIndex, nodePropertyData);

                nodeProperty->Delete(nodePropertyData);
            }
        }
        else
        {
            auto existingNode = g_AssetManager->FindEntityById(nodeId);
            if (existingNode)
            {
                existingNode->Destroy();
                if (recordUnused)
                {
                    entitiesIdsMap[nodeId] = 0;
                }
            }
        }
    }

    //  Buffered post-walk parent pass, still under this fragment's id
    //  map (nested fragments have restored it by now). Re-applying is
    //  idempotent: Node::SetParent returns early when already parented
    //  to that node. Unresolvable pairs are left untouched rather than
    //  detaching the child via SetParent(nullptr).
#ifndef NDEBUG
    assert(g_AssetManager->m_EntityIdsMap == (recordUnused ? &entitiesIdsMap : nullptr));
#endif
    const auto resolveBufferedId = [&](const int32_t id) -> Node* {
        if (recordUnused && entitiesIdsMap.find(id) != entitiesIdsMap.end())
            return g_AssetManager->FindEntityById(id);
        if (id < 0)
            return nullptr;
        //  Direct composite refs only: a block field of 0 is a
        //  fragment-local id that is not in this map (or 0 = no owner
        //  in the top-level mode), so it cannot resolve directly.
        const int directBlock = (id >> 20) & 7;
        if (directBlock < 1 || directBlock > 6)
            return nullptr;
        return g_AssetManager->FindEntityById(id);
    };
    for (const auto& pendingParent : pendingParents)
    {
        Node* childNode = resolveBufferedId(pendingParent.first);
        Node* parentNode = resolveBufferedId(pendingParent.second);
        if (!childNode || !parentNode || childNode == parentNode)
            continue;
        childNode->SetParent(parentNode);
    }

    g_AssetManager->m_EntityIdsMap = currentEntitiesIdsMap;
    entitiesIdsMap.clear();
    // Each completed fragment includes its property and parent passes.
    if (g_ProgressBase && !Scene::LoadingAssetBlock)
        g_Progress->UpdateProgressTime(1, __rdtsc());
}

uint32_t* FragmentAsset::FragmentInfo::FindFirstNode()
{
    if (field_8 >= 0)
    {
        /*if (_f4)
            _f4->_406350(DataSize & 0x7FFFFFFF);*/

        field_4 = nullptr;
        field_8 = 0x80000000;
    }

    field_4 = (uint32_t*)ALIGN_4BYTES(field_0);
    if (field_4)
        return (uint32_t*)ALIGN_4BYTES(field_4[2]);
    else
        return nullptr;
}

void FragmentAsset::FragmentInfo::_406490()
{
    if (ALIGN_4BYTES(field_0) != NULL)
        _4069F0();

    field_0 = NULL;
    field_4 = NULL;
    field_8 = NULL;
}

void FragmentAsset::FragmentInfo::_4069F0()
{
    if (field_0 && (field_0 & 1) == 0)
    {
        if (ALIGN_4BYTES(field_0) != NULL && (field_0 & 2) != NULL)
            _4069C0((FragmentInfo*)(ALIGN_4BYTES(field_0)));
    }
    else
    {
        FragmentInfo* fragmentInfo = (FragmentInfo*)(ALIGN_4BYTES(field_0));
        if (!fragmentInfo)
            return;

        uint32_t unk = *(uint32_t*)(field_0 + 8);
        if (!unk || (unk & 1) != 0)
            MemoryManager::ReleaseMemory((void*)(ALIGN_4BYTES(unk)), false);

        fragmentInfo->_4069F0();
        MemoryManager::ReleaseMemory(fragmentInfo, false);
    }
}

uint32_t* FragmentAsset::FragmentInfo::FindNextNode(uint32_t* data)
{
    if (data != (uint32_t*)(field_4[1] + ALIGN_4BYTES(field_4[2])))
        return data;

    field_4 = (uint32_t*)(ALIGN_4BYTES(field_4[0]));
    if (field_4)
        return (uint32_t*)(ALIGN_4BYTES(field_4[2]));
    else
        return nullptr;
}

void FragmentAsset::FragmentInfo::_4069C0(FragmentInfo* fragmentInfo)
{
    uint32_t unk = fragmentInfo->field_8;
    if (!unk || (unk & 1) != 0)
        MemoryManager::ReleaseMemory((void*)(ALIGN_4BYTES(unk)), false);

    fragmentInfo->_4069F0();
}

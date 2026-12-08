#include "CollisionProbe.h"
#include <algorithm>
#include "EntityType.h"
#include "BuiltinType.h"
#include "NumberType.h"
#include "IntegerType.h"
#include "VectorType.h"
#include "TruthType.h"
#include "Scene.h"
#include "CollisionSphere.h"

EntityType* tCollisionProbe;
std::vector<CollisionProbe*> CollisionProbe::ProbesList;
unsigned int CollisionProbe::CachedProbes;

CollisionProbe::CollisionProbe(int, float) : Node(NODE_MASK_POSITION)
{
    MESSAGE_CLASS_CREATED(CollisionProbe);

    field_AC = 0x2007C00;
    m_CachedProbes = nullptr;

    Reset_Impl();

    m_Updated = true;

    ProbesList.push_back(this);
    m_CachedProbes = nullptr;

    Reset_Impl();
}

const float CollisionProbe::GetRadius() const
{
    return m_Radius;
}

void CollisionProbe::SetRadius(const float radius)
{
    m_Radius = radius;
}

const float CollisionProbe::GetAngle() const
{
    return m_Angle;
}

void CollisionProbe::SetAngle(const float angle)
{
    m_Angle = angle;
}

const int CollisionProbe::GetDynamicMask() const
{
    return m_DynamicMask;
}

void CollisionProbe::SetDynamicMask(const int mask)
{
    m_DynamicMask = mask;
}

const int CollisionProbe::GetUserMask() const
{
    return m_UserMask;
}

void CollisionProbe::SetUserMask(const int mask)
{
    m_UserMask = mask;
}

std::vector<Node*>& CollisionProbe::GetNodes()
{
    return m_Nodes;
}

std::vector<Node*>& CollisionProbe::GetTouchingNodes()
{
    return m_TouchingNodes;
}

Node* CollisionProbe::GetClosestNode()
{
    return m_ClosestNode;
}

const int CollisionProbe::GetClosestCollisionVolume() const
{
    return m_ClosestCollisionVolume;
}

Node* CollisionProbe::GetRealNode()
{
    return m_RealNode;
}

void CollisionProbe::GetClosestNormal(Vector4f& outNormal) const
{
    outNormal = m_ClosestNormal;
}

void CollisionProbe::GetResolvedPos(Vector4f& outPos) const
{
    outPos = m_ResolvedPos;
}

void CollisionProbe::GetContactPos(Vector4f& outPos) const
{
    outPos = m_ContactPos;
}

const float CollisionProbe::GetMinDistance() const
{
    return m_MinDistance;
}

const int CollisionProbe::GetSurfaceID() const
{
    return m_SurfaceID;
}

const int CollisionProbe::GetMaterialID() const
{
    return m_MaterialID;
}

const int CollisionProbe::GetCollisionFlags() const
{
    //  Native @8B5A80: the collision volume's packed flags word at +0x24.
    //  Bits 10-13 hold the surface property fields, bits 23-26 the material id.
    if (!m_ClosestCollisionVolume)
        return 0;

    const uint32_t flags = *(const uint32_t*)(m_ClosestCollisionVolume + 0x24);
    const int material = (flags >> 0x17) & 0xf;
    const int surface = (flags >> 0xa) & 0xf;

    return (material << 4) | surface;
}

Node* CollisionProbe::GetHintNode()
{
    return m_HintNode;
}

void CollisionProbe::SetHintNode(Node* node)
{
    m_HintNode = node;
}

const int CollisionProbe::GetHintCollisionVolume() const
{
    return m_HintCollisionVolume;
}

void CollisionProbe::SetHintCollisionVolume(const int hintcoll)
{
    m_HintCollisionVolume = hintcoll;
}

const bool CollisionProbe::IsOptimisticMode() const
{
    return m_OptimisticMode;
}

void CollisionProbe::SetOptimisticMode(const bool mode)
{
    m_OptimisticMode = mode;
}

void CollisionProbe::Update(int* args)
{
    Update_Impl(false, BuiltinType::ZeroVector, BuiltinType::ZeroVector);
}

//  @8B62B0 (body 0x8B62B0-0x8B6FF6): rebuilds the probe's collision cache for
//  a sphere query (Update) or a swept-line query (UpdateForLine, with vec1/vec2
//  as the segment).
//   - bails out when Scene::MainQuadTree (@A3DCE8) is null;
//   - accumulates rdtsc timing in @A3DE20/@A3DE24 and bumps @A3DE3C/@A3DE40
//     (native-only counters, not ported);
//   - when m_Updated is false, frees the cached probes (@8B6130);
//   - when m_Angle >= 0, recomputes m_LocalDirection through
//     GetLocalSpaceDirection (@88BF10) with (0,0,1,0);
//   - clears m_Nodes and relinks every CachedProbe into its collision
//     sphere's AuxQuadTree (+0x30);
//   - reads the world matrix (@4842C0) and seeds the shared query descriptor
//     QuadTreeInfo::Instance (@A3B57C, +0x20 = m_UserMask);
//   - sphere mode seeds a box query (@488D30) of radius m_Radius +
//     m_LineThickness; line mode normalizes vec2-vec1 and seeds a capsule
//     query (@8BC6C0, radius m_Radius, thickness m_LineThickness);
//   - walks the main QuadTree (@488880 GetFirstNode / @488360 GetNextNode).
//     Each node is filtered against the ignore list and node flags
//     (@8B6050), culled by distance/angle (@8B5E40), and mapped to a
//     CachedProbe (@8B5FB0) that collects the node's contact probes and
//     hulls; nodes owning collision volumes run the AuxQuadTree contact
//     queries (@8BD890 sphere, @8BD9C0 line);
//   - finally drops the stale CachedProbes, installs the new list and sets
//     m_Updated.
//
//  Only the prologue above is ported. The query loop cannot be reconstructed
//  faithfully yet: QuadTree::GetNextNode (@488360) is still a stub in
//  QuadTree.cpp, and the query helpers (@8B5E40, @8B5FB0, @8B6050, @8BC6C0,
//  @8BD890, @8BD9C0), the CachedProbe allocator and the native query globals
//  (@A3DE18, @A3BE40) have no port equivalent.
void CollisionProbe::Update_Impl(const bool updateForLine, const Vector4f& vec1, const Vector4f& vec2)
{
    if (!Scene::MainQuadTree)
    {
        LogDump::LogA("Quadtree nonexisting??? \n");
        return;
    }

    const Vector4f distanceVec = vec1 - vec2;
    DWORD64 startTime = __rdtsc();
    static int ProbeUpdates = 0;
    ProbeUpdates++;

    if (!m_Updated)
        ClearCache_Impl();

    if (m_Angle >= 0.f)
    {
        Vector4f localDirection;

        GetLocalSpaceDirection(localDirection, { 0, 0, 1, 0 });
        m_LocalDirection = localDirection;
    }

    m_Nodes.clear();

    for (auto probe = m_CachedProbes; probe; probe = probe->m_Next)
        probe->m_ColSphere->m_QuadTree->field_30 = (int)probe;

    DirectX::XMMATRIX mat;
    GetWorldMatrix(mat);

    if (updateForLine)
    {
        if (distanceVec.IsNull())
        {

        }
    }
}

void CollisionProbe::UpdateForLine(int* args)
{
    Update_Impl(true, BuiltinType::ZeroVector, BuiltinType::ZeroVector);
}

void CollisionProbe::IsLineColliding(int* args)
{
    const int dummy = args[1];
    const Vector4f vec1((float)args[2], (float)args[3], (float)args[4], 0);
    const Vector4f vec2((float)args[5], (float)args[6], (float)args[7], 0);

    args[0] = IsLineColliding_Impl(dummy, vec1, vec2);
}

//  @8B7000 is the thunk; the body is 0x8B7006-0x8B7FC3. Script/Navigator line
//  collision query:
//   - refreshes the probe with Update_Impl(false, zero, zero) when m_Updated
//     is false;
//   - clears the closest-node state, computes vec2-vec1, stores its length in
//     m_MinDistance and keeps the normalized direction;
//   - builds an IProbe (@8C4CD0) and the quad tree query descriptor: with
//     m_LineMode == 0 it seeds a box around vec1 using m_LineThickness,
//     otherwise it sweeps the segment using GetLocalSpaceDirection (@88BF10),
//     m_LineWidth and m_LineHeight; the main QuadTree query (@8B3300) is
//     issued four times for the two endpoints/shapes;
//   - walks the returned nodes, filters them by m_CollisionMask against the
//     volume surface/material bits, resolves the node's AuxQuadTree contact
//     (@8A0810), runs the probe/hull test (@8BEDC0) and honours
//     m_HintNode/m_HintCollisionVolume and m_OptimisticMode;
//   - on a hit records the hint node/volume as the closest hit and returns
//     true, otherwise returns false.
//
//  Not reconstructed: the body needs the same unported collision subsystem
//  as Update_Impl (QuadTree query/traversal, IProbe, collision hulls, the
//  native query globals @A3DE18/@A0AD64), none of which the port models yet.
bool CollisionProbe::IsLineColliding_Impl(const int, const Vector4f& vec1, const Vector4f& vec2)
{
    return false;
}

void CollisionProbe::sGetClosestNode(int* args)
{
    const int dummy = args[1];
    const Vector4f vec1((float)args[2], (float)args[3], (float)args[4], 0);
    const Vector4f vec2((float)args[5], (float)args[6], (float)args[7], 0);

    args[0] = GetClosestNode_Impl(dummy, vec1, vec2);
}

//  @8B8720 is the thunk; the body is 0x8B8726-0x8B92D3. Navigator closest-node
//  query along a segment:
//   - refreshes the probe with Update_Impl(false, zero, zero) when m_Updated
//     is false, then clears the closest-node state;
//   - computes vec2-vec1; a zero-length segment returns false immediately,
//     otherwise m_MinDistance = its length and the direction is normalized;
//   - seeds the quad tree query (@8B3300) like IsLineColliding_Impl, from
//     m_LineMode/m_LineThickness/m_LineWidth/m_LineHeight and
//     GetLocalSpaceDirection (@88BF10);
//   - walks the candidates: resolves AuxQuadTree::GetForNode (@8A0810),
//     applies the node matrix (@8923A0, @88B910), reads the probe world
//     matrix (@4842C0) and tests the segment against the node geometry
//     (@854130, @4684E0) and collision volume (@8C0A80, @8BC5C0), filtered by
//     m_CollisionMask and the hint node/volume; m_OptimisticMode is consulted
//     before more candidates are processed;
//   - keeps the nearest hit, writing m_ClosestNode, m_ClosestCollisionVolume,
//     m_MinDistance, m_ResolvedPos, m_ContactPos and m_ClosestNormal, and
//     returns true; returns false when nothing was hit.
//
//  Not reconstructed: same unported collision subsystem as Update_Impl and
//  IsLineColliding_Impl (QuadTree query/traversal, IProbe, collision hulls,
//  native query globals). The function also has no Ghidra function body - it
//  is only reachable through the vtable/script dispatch - so the disassembly
//  above is the sole evidence.
bool CollisionProbe::GetClosestNode_Impl(const int, const Vector4f& vec1, const Vector4f& vec2)
{
    return false;
}

void CollisionProbe::GetFieldOnFace(int* args)
{
    args[0] = GetFieldOnFace_Impl(args[1]);
}

const int CollisionProbe::GetFieldOnFace_Impl(const int face) const
{
    switch (face)
    {
    case 0:
        return field_AC & 63;
    case 1:
        return (field_AC >> 6) & 15;
    case 2:
        return (field_AC >> 10)  & 1;
    case 3:
        return (field_AC >> 11) & 1;
    case 4:
        return (field_AC >> 12) & 1;
    case 5:
        return (field_AC >> 13) & 1;
    case 6:
        return (field_AC >> 14) & 1;
    case 7:
        return (field_AC >> 15) & 1;
    case 8:
        return (field_AC >> 16) & 1;
    case 9:
        return (field_AC >> 17) & 7;
    case 10:
        return (field_AC >> 20) & 7;
    case 11:
        return (field_AC >> 23) & 1;
    case 12:
        return (field_AC >> 24) & 1;
    case 13:
        return (field_AC >> 25) & 1;
    case 14:
        return (field_AC >> 26) & 1;
    case 15:
        return field_AC > 27;
    default:
        return 0;
    }
}

void CollisionProbe::SetLineMode(int* args)
{
    m_LineMode = args[0];
}

void CollisionProbe::SetLineThickness(int* args)
{
    m_LineThickness = (float)args[0];
}

void CollisionProbe::SetLineWidthHeight(int* args)
{
    m_LineWidth = (float)args[0];
    m_LineHeight = (float)args[1];
}

void CollisionProbe::SetCollisionMask(int* args)
{
    m_CollisionMask = args[0];
}

void CollisionProbe::IgnoreNode(int* args)
{
    IgnoreNode_Impl((Node*)args[0]);
}

void CollisionProbe::IgnoreNode_Impl(Node* node)
{
    if (m_IgnoredNodes.size() <= 0)
    {
        m_IgnoredNodes.push_back(node);
    }
    else
    {
        auto existingNode = std::find(m_IgnoredNodes.begin(), m_IgnoredNodes.end(), node);
        if (existingNode != m_IgnoredNodes.end())
            m_IgnoredNodes.push_back(node);
    }
}

void CollisionProbe::RemoveIgnoreNode(int* args)
{
    RemoveIgnoreNode_Impl((Node*)args[0]);
}

void CollisionProbe::RemoveIgnoreNode_Impl(Node* node)
{
    auto foundNode = std::find(m_IgnoredNodes.begin(), m_IgnoredNodes.end(), node);
    if (*foundNode)
        m_IgnoredNodes.erase(foundNode);
}

void CollisionProbe::ResetIgnoreList()
{
    m_IgnoredNodes.clear();
}

void CollisionProbe::Reset(int* args)
{
    Reset_Impl();
}

void CollisionProbe::Reset_Impl()
{
    //  @8B61D0: reset cached results and the probe's line/sphere query parameters.
    m_UserMask = -1;
    m_CollisionMask = -1;
    m_DynamicMask = 0;
    m_Radius = 0.f;
    m_Angle = -1.f;
    m_LineMode = 0;
    m_LineThickness = 0.f;
    m_LineWidth = 0.f;
    m_LineHeight = 0.f;
    m_SurfaceID = -1;
    m_MaterialID = -1;
    field_AC = 0;
    m_ClosestNode = nullptr;
    m_ClosestCollisionVolume = NULL;
    m_RealNode = nullptr;
    m_HintNode = nullptr;
    m_OptimisticMode = false;
    m_IgnoredNodes.clear();

    //  @8B61D0 also invalidates native-only scene collision caches; the port has no equivalent.
    ClearCache_Impl();
}

void CollisionProbe::ClearCache(int* args)
{
    ClearCache_Impl();
}

void CollisionProbe::ClearCache_Impl()
{
    CachedProbe* nextProbe = nullptr;
    CachedProbe* currentProbe = nullptr;
    if (m_CachedProbes)
    {
        do
        {
            currentProbe = m_CachedProbes;
            nextProbe = currentProbe->m_Next;
            CachedProbes--;

            if (currentProbe)
                delete currentProbe;

            m_CachedProbes = nextProbe;
        } while (nextProbe);
    }

    m_Nodes.clear();
    m_TouchingNodes.clear();
}

void CollisionProbe::ClearCacheLine(int* args)
{
}

void CollisionProbe::Register()
{
    tCollisionProbe = new EntityType("CollisionProbe");
    tCollisionProbe->InheritFrom(tNode);
    tCollisionProbe->SetCreator((CREATOR)Create);

    tCollisionProbe->RegisterProperty(tNUMBER, "radius", (EntityGetterFunction)&GetRadius, (EntitySetterFunction)&SetRadius, nullptr);
    tCollisionProbe->RegisterProperty(tNUMBER, "angle", (EntityGetterFunction)&GetAngle, (EntitySetterFunction)&SetAngle, nullptr);
    tCollisionProbe->RegisterProperty(tINTEGER, "dynamicmask", (EntityGetterFunction)&GetDynamicMask, (EntitySetterFunction)&SetDynamicMask, nullptr);
    tCollisionProbe->RegisterProperty(tINTEGER, "usermask", (EntityGetterFunction)&GetUserMask, (EntitySetterFunction)&SetUserMask, nullptr);
    DataType* listEntity = DataType::LoadScript("list(entity)");
    tCollisionProbe->RegisterProperty(listEntity, "nodes", (EntityGetterFunction)&GetNodes, nullptr, nullptr);
    tCollisionProbe->RegisterProperty(listEntity, "touchingnodes", (EntityGetterFunction)&GetTouchingNodes, nullptr, nullptr);
    tCollisionProbe->RegisterProperty(tEntity, "ClosestNode", (EntityGetterFunction)&GetClosestNode, nullptr, nullptr);
    tCollisionProbe->RegisterProperty(tINTEGER, "ClosestCollisionVolume", (EntityGetterFunction)&GetClosestCollisionVolume, nullptr, nullptr);
    tCollisionProbe->RegisterProperty(tEntity, "RealNode", (EntityGetterFunction)&GetRealNode, nullptr, nullptr);
    tCollisionProbe->RegisterProperty(tVECTOR, "ClosestNormal", (EntityGetterFunction)&GetClosestNormal, nullptr, nullptr);
    tCollisionProbe->RegisterProperty(tVECTOR, "ResolvedPos", (EntityGetterFunction)&GetResolvedPos, nullptr, nullptr);
    tCollisionProbe->RegisterProperty(tVECTOR, "ContactPos", (EntityGetterFunction)&GetContactPos, nullptr, nullptr);
    tCollisionProbe->RegisterProperty(tNUMBER, "MinDistance", (EntityGetterFunction)&GetMinDistance, nullptr, nullptr);
    tCollisionProbe->RegisterProperty(tINTEGER, "SurfaceID", (EntityGetterFunction)&GetSurfaceID, nullptr, nullptr);
    tCollisionProbe->RegisterProperty(tINTEGER, "MaterialID", (EntityGetterFunction)&GetMaterialID, nullptr, nullptr);
    tCollisionProbe->RegisterProperty(tINTEGER, "CollisionFlags", (EntityGetterFunction)&GetCollisionFlags, nullptr, nullptr);
    tCollisionProbe->RegisterProperty(tEntity, "HintNode", (EntityGetterFunction)&GetHintNode, (EntitySetterFunction)&SetHintNode, nullptr);
    tCollisionProbe->RegisterProperty(tINTEGER, "HintCollisionVolume", (EntityGetterFunction)&GetHintCollisionVolume, (EntitySetterFunction)&SetHintCollisionVolume, nullptr);
    tCollisionProbe->RegisterProperty(tTRUTH, "OptimisticMode", (EntityGetterFunction)&IsOptimisticMode, (EntitySetterFunction)&SetOptimisticMode, nullptr);

    tCollisionProbe->RegisterScript("Update", (EntityFunctionMember)&Update);
    tCollisionProbe->RegisterScript("UpdateForLine", (EntityFunctionMember)&UpdateForLine);
    tCollisionProbe->RegisterScript("IsLineColliding(integer,vector,vector):truth", (EntityFunctionMember)&IsLineColliding);
    tCollisionProbe->RegisterScript("GetClosestNode(integer,vector,vector):truth", (EntityFunctionMember)&sGetClosestNode);
    tCollisionProbe->RegisterScript("getfieldonface(integer):integer", (EntityFunctionMember)&GetFieldOnFace);
    tCollisionProbe->RegisterScript("setlinemode(integer)", (EntityFunctionMember)&SetLineMode, 0, 0, 0, "SetLineModeMSG");
    tCollisionProbe->RegisterScript("setlinethickness(number)", (EntityFunctionMember)&SetLineThickness, 0, 0, 0, "SetLineThicknessMSG");
    tCollisionProbe->RegisterScript("setlinewidthheight(number,number)", (EntityFunctionMember)&SetLineWidthHeight, 0, 0, 0, "SetLineWidthHeightMSG");
    tCollisionProbe->RegisterScript("setcollisionmask(integer)", (EntityFunctionMember)&SetCollisionMask, 0, 0, 0, "SetCollisionMaskMSG");
    tCollisionProbe->RegisterScript("ignorenode(entity)", (EntityFunctionMember)&IgnoreNode);
    tCollisionProbe->RegisterScript("removeignorenode", (EntityFunctionMember)&RemoveIgnoreNode);
    tCollisionProbe->RegisterScript("resetignorelist", (EntityFunctionMember)&ResetIgnoreList);
    tCollisionProbe->RegisterScript("reset", (EntityFunctionMember)&Reset);
    tCollisionProbe->RegisterScript("clearcache", (EntityFunctionMember)&ClearCache);
    tCollisionProbe->RegisterScript("clearcacheline(integer)", (EntityFunctionMember)&ClearCacheLine);

    tCollisionProbe->PropagateProperties();
}

CollisionProbe* CollisionProbe::Create()
{
    return new CollisionProbe(0, -1.0f);
}
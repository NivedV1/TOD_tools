#include "CollisionProbe.h"
#include <algorithm>
#include <cstddef>
#include "EntityType.h"
#include "BuiltinType.h"
#include "NumberType.h"
#include "IntegerType.h"
#include "VectorType.h"
#include "TruthType.h"
#include "Scene.h"
#include "CollisionSphere.h"
#include "Probes.h"
#include "Model.h"

EntityType* tCollisionProbe;
std::vector<CollisionProbe*> CollisionProbe::ProbesList;
unsigned int CollisionProbe::CachedProbes;

void CollisionProbe::AssertNativeLayout()
{
    //  Compile-time pin of the CollisionProbe layout to the native offsets. Script
    //  code all over TOD1/scripts reaches into probes with raw
    //  `(char*)probe + 0xNN` stores (collision mask 0xE8, line thickness 0xF0,
    //  the 0x118/0x11C/0x120 hint triple, ...), so a shifted member silently
    //  corrupts a neighbouring field instead of failing to compile. Any change to
    //  the members must keep these assertions true.  (CollisionProbe is not
    //  standard-layout because Node is polymorphic, hence the diagnostic guard.)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
    static_assert(sizeof(CollisionProbe) == 0x124, "CollisionProbe must stay 292 bytes (native 0x124)");
    static_assert(offsetof(CollisionProbe, m_ResolvedPos) == 0x50, "native +0x50");
    static_assert(offsetof(CollisionProbe, m_ContactPos) == 0x60, "native +0x60");
    static_assert(offsetof(CollisionProbe, m_ClosestNormal) == 0x70, "native +0x70");
    static_assert(offsetof(CollisionProbe, m_ClosestNode) == 0x80, "native +0x80");
    static_assert(offsetof(CollisionProbe, m_RealNode) == 0x84, "native +0x84");
    static_assert(offsetof(CollisionProbe, m_ClosestCollisionVolume) == 0x88, "native +0x88");
    static_assert(offsetof(CollisionProbe, m_MinDistance) == 0x8C, "native +0x8C");
    static_assert(offsetof(CollisionProbe, m_TouchingNodes) == 0x90, "native +0x90");
    static_assert(offsetof(CollisionProbe, m_SurfaceID) == 0xA4, "native +0xA4");
    static_assert(offsetof(CollisionProbe, m_MaterialID) == 0xA8, "native +0xA8");
    static_assert(offsetof(CollisionProbe, field_AC) == 0xAC, "native +0xAC");
    static_assert(offsetof(CollisionProbe, m_Angle) == 0xB0, "native +0xB0");
    static_assert(offsetof(CollisionProbe, m_Radius) == 0xB4, "native +0xB4");
    static_assert(offsetof(CollisionProbe, m_IgnoredNodes) == 0xB8, "native +0xB8");
    static_assert(offsetof(CollisionProbe, m_DynamicMask) == 0xC8, "native +0xC8");
    static_assert(offsetof(CollisionProbe, m_UserMask) == 0xCC, "native +0xCC");
    static_assert(offsetof(CollisionProbe, m_CachedProbes) == 0xD0, "native +0xD0");
    static_assert(offsetof(CollisionProbe, m_Nodes) == 0xD4, "native +0xD4");
    static_assert(offsetof(CollisionProbe, m_CollisionMask) == 0xE8, "native +0xE8");
    static_assert(offsetof(CollisionProbe, m_LineMode) == 0xEC, "native +0xEC");
    static_assert(offsetof(CollisionProbe, m_LineThickness) == 0xF0, "native +0xF0");
    static_assert(offsetof(CollisionProbe, m_LineWidth) == 0xF4, "native +0xF4");
    static_assert(offsetof(CollisionProbe, m_LineHeight) == 0xF8, "native +0xF8");
    static_assert(offsetof(CollisionProbe, m_Updated) == 0xFC, "native +0xFC");
    static_assert(offsetof(CollisionProbe, m_LocalDirection) == 0x100, "native +0x100");
    static_assert(offsetof(CollisionProbe, m_HintNode) == 0x118, "native +0x118");
    static_assert(offsetof(CollisionProbe, m_HintCollisionVolume) == 0x11C, "native +0x11C");
    static_assert(offsetof(CollisionProbe, m_OptimisticMode) == 0x120, "native +0x120");
#pragma GCC diagnostic pop
}


namespace
{
    //  Native 4-word list container helpers for CachedProbe's embedded lists.
    //  Container is {buffer, count, capacity, flags}; flags bit 0x100 means
    //  the buffer is owned and must be returned through MemoryManager.
    void ReleaseNativeList(int32_t* list)
    {
        if (list && (static_cast<uint32_t>(list[3]) & 0x100u) && list[0])
            MemoryManager::ReleaseMemory((void*)(uintptr_t)list[0], false);
        if (list)
            list[0] = list[1] = list[2] = list[3] = 0;
    }

    void ReserveNativeWords(int32_t* list, const int count)
    {
        if (!list || count <= list[2])
            return;
        const int newCapacity = count;
        uint32_t* newBuffer = (uint32_t*)MemoryManager::AllocateByType(
            (AllocatorIndex)((uint32_t)list[3] & 0xffu), (size_t)newCapacity * 4);
        if (!newBuffer)
        {
            list[3] |= 0x400;
            return;
        }
        if (list[1] > 0 && list[0])
            std::memcpy(newBuffer, (void*)(uintptr_t)list[0], (size_t)list[1] * 4);
        if ((uint32_t)list[3] & 0x100u)
            MemoryManager::ReleaseMemory((void*)(uintptr_t)list[0], false);
        list[0] = (int32_t)(uintptr_t)newBuffer;
        list[2] = newCapacity;
        list[3] |= 0x100;
    }

    void AppendNativeWord(int32_t* list, const uint32_t value)
    {
        if (!list)
            return;
        if (list[1] >= list[2])
            ReserveNativeWords(list, list[2] ? list[2] + (list[2] >> 1) + 1 : 4);
        if (list[1] < list[2])
            ((uint32_t*)(uintptr_t)list[0])[list[1]++] = value;
    }
}

void TransposeBasisMatrix34(BasisMatrix34& matrix)
{
    //  @4684E0 (body 0x4684E0-0x4687C5, no callees): the native SSE sequence
    //  shuffles the 3x3 basis into transposed position (zeroing the w column
    //  of rows 0-2), then replaces row 3 with the point rows[3].xyz
    //  transformed by the original basis rows, minus the constant vector
    //  (0,0,0) at @9B70D4, with w forced to the constant 1.0 at @9B70E0.
    //  The evaluation order below mirrors the native scalar ops exactly:
    //  (m1 + m0*px) + m2*pz, (m5 + m4*px) + m6*pz, (m9 + m8*px) + m10*pz.
    const Vector4f row0 = matrix.m_Rows[0];
    const Vector4f row1 = matrix.m_Rows[1];
    const Vector4f row2 = matrix.m_Rows[2];
    const Vector4f point = matrix.m_Rows[3];

    matrix.m_Rows[0] = { row0.x, row1.x, row2.x, 0.f };
    matrix.m_Rows[1] = { row0.y, row1.y, row2.y, 0.f };
    matrix.m_Rows[2] = { row0.z, row1.z, row2.z, 0.f };
    matrix.m_Rows[3] = {
        (row0.y + row0.x * point.x) + row0.z * point.z,
        (row1.y + row1.x * point.x) + row1.z * point.z,
        (row2.y + row2.x * point.x) + row2.z * point.z,
        1.f
    };
}

CollisionProbe::CollisionProbe(int, float) : Node(NODE_MASK_POSITION)
{
    MESSAGE_CLASS_CREATED(CollisionProbe);

    //  The four node containers are std::vector in the port but 20/16-byte
    //  descriptors natively; the spare words that pad them out to the native
    //  spans start zeroed so nothing reads an indeterminate value.
    field_A0 = 0;
    field_A4 = 0;
    field_C4 = 0;
    field_E4 = 0;
    field_E8 = 0;
    field_110 = 0;
    field_114 = 0;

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

bool CollisionProbe::_8B6050(AuxQuadTree* entry)
{
    //  @8B6050 (body 0x8B6050-0x8B60BE, no callees; the Update_Impl candidate
    //  filter): the entry owner's CollisionDisabled flag (Node flags byte
    //  +0x28, bit 6) rejects outright.  The dynamic-mask test then picks
    //  bit 0 for Dynamic owners (flags bit 1) and bit 1 otherwise, and
    //  requires that bit in m_DynamicMask (native +0xC8, per the
    //  GetDynamicMask getter @8B5AA0) when the mask is non-zero.  Finally
    //  the owner and every ancestor (Node +0x40 parent chain) are checked
    //  against m_IgnoredNodes (native +0xB8); any hit rejects.
    Node* const owner = entry->m_Owner;

    if (owner->m_Flags.CollisionDisabled)
        return false;

    if (m_DynamicMask != 0)
    {
        const int maskBit = owner->m_Flags.Dynamic ? 1 : 2;
        if ((maskBit & m_DynamicMask) == 0)
            return false;
    }

    for (Node* node = owner; node; node = node->m_Parent)
    {
        if (std::find(m_IgnoredNodes.begin(), m_IgnoredNodes.end(), node) != m_IgnoredNodes.end())
            return false;
    }

    return true;
}

//  @8B62B0 (body 0x8B62B0-0x8B6FF6): rebuilds this probe's collision cache for
//  a sphere query (Update) or a swept-line query (UpdateForLine, vec1/vec2 =
//  the segment). Called by the Update/UpdateForLine script methods and to
//  refresh the cache before the line queries. Seeds the main QuadTree query
//  (box @488D30 / capsule @8BC6C0), walks every AuxQuadTree entry it returns,
//  filters it (@8B6050 ignore/dynamic masks, @8B5E40 distance/angle cull),
//  reuses or allocates its CachedProbe (@8B5FB0, collector @88F1E0), runs the
//  AuxQuadTree-local contact queries (@8BD890 sphere / @8BD9C0 line) to fill
//  the probe's hull list, then drops the stale CachedProbes, installs the new
//  list and sets m_Updated. The rdtsc accumulators (@A3DE20/@A3DE24/@A3DE3C/
//  @A3DE40) only feed native timing statistics, so they are a documented
//  no-op here (the port measures its own durations).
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

    const Vector4f worldPos(XMMatrixComp(mat, 3, 0), XMMatrixComp(mat, 3, 1), XMMatrixComp(mat, 3, 2), XMMatrixComp(mat, 3, 3));

    QuadTreeInfo::Instance->field_20 = m_UserMask;

    Vector4f segmentDir;
    if (updateForLine)
    {
        //  Native line seed (@8B63EB-@8B670A): the segment direction is
        //  normalized vec2-vec1, or the probe's local Z axis when vec1/vec2
        //  coincide in xyz (the w components are ignored for the test and
        //  for the capsule endpoints, which keep the world position's w).
        if (distanceVec.x == 0.f && distanceVec.y == 0.f && distanceVec.z == 0.f)
        {
            GetLocalSpaceDirection(segmentDir, { 0, 0, 1, 0 });
        }
        else
        {
            const Vector4f segment = vec2 - vec1;
            const float length = sqrtf((segment.x * segment.x) + (segment.y * segment.y) + (segment.z * segment.z));
            const float invLength = 1.f / length;

            segmentDir = { segment.x * invLength, segment.y * invLength, segment.z * invLength, vec1.a };
        }

        const Vector4f capsuleEndA(worldPos.x - segmentDir.x * m_Radius, worldPos.y - segmentDir.y * m_Radius, worldPos.z - segmentDir.z * m_Radius, worldPos.a);
        const Vector4f capsuleEndB(worldPos.x + segmentDir.x * m_Radius, worldPos.y + segmentDir.y * m_Radius, worldPos.z + segmentDir.z * m_Radius, worldPos.a);
        Scene::MainQuadTree->_8BC6C0(capsuleEndA, capsuleEndB, m_LineThickness);
    }
    else
    {
        const float extent = m_Radius + m_LineThickness;
        Scene::MainQuadTree->SeedBox(worldPos, { extent, extent, extent, 0.f }, m_UserMask);
    }

    //  Native unlinks a CachedProbe from the old list through its +0x28/+0x2C
    //  next/prev pair; the port list is singly linked (m_Next), so unlink by walk.
    const auto unlinkCached = [this](CachedProbe* cached)
    {
        if (m_CachedProbes == cached)
        {
            m_CachedProbes = cached->m_Next;
            return;
        }

        for (CachedProbe* probe = m_CachedProbes; probe; probe = probe->m_Next)
        {
            if (probe->m_Next == cached)
            {
                probe->m_Next = cached->m_Next;
                return;
            }
        }
    };

    CachedProbe* newCachedProbes = nullptr;
    for (AuxQuadTree* entry = Scene::MainQuadTree->GetFirstNode(); entry; entry = Scene::MainQuadTree->GetNextNode(entry))
    {
        if (!_8B6050(entry))
        {
            CachedProbe* stale = (CachedProbe*)entry->field_30;
            if (stale)
            {
                entry->field_30 = 0;
                unlinkCached(stale);
                _8B60D0(stale);
            }
            continue;
        }

        for (int index = 0; index < entry->_8A6470(); ++index)
        {
            AuxQuadTree* candidate = entry->_8A64B0(index);
            Node* const ownerNode = candidate->m_Owner;
            CachedProbe* cached = (CachedProbe*)candidate->field_30;

            if (cached)
            {
                candidate->field_30 = 0;
                unlinkCached(cached);
            }

            if ((candidate->m_UserType & 0x8000000) != 0)
            {
                //  Skipped candidate: native frees the probe inline (the
                //  _8B60D0 sequence at @8B69D7-@8B6A21); index 0 ends the walk.
                if (cached)
                    _8B60D0(cached);
                if (index == 0)
                    break;
                continue;
            }

            if (!_8B5E40(candidate, worldPos))
            {
                if (cached)
                    _8B60D0(cached);
                continue;
            }

            //  Native: collisionNode is the owner when the sentinel global
            //  @A3D848 is reachable from *(owner+4) through +0x24 links.
            Node* collisionNode = nullptr;
            if (ownerNode)
            {
                for (void* link = *(void**)((char*)ownerNode + 4); link; link = *(void**)((char*)link + 0x24))
                {
                    if (link == (void*)tModel)
                    {
                        collisionNode = ownerNode;
                        break;
                    }
                }
            }

            if (!cached)
            {
                cached = _8B5FB0();
                cached->m_Owner = ownerNode;
                cached->m_ColSphere = (CollisionSphere*)ownerNode;
                cached->m_PairList[1] = 0;
                ownerNode->_88F1E0(cached->m_PairList);

                const uint32_t surfaceBits = collisionNode ? ((*(const uint8_t*)((const char*)collisionNode + 0x72) & 0xf) << 0x10) : 0;
                cached->field_18 = (cached->field_18 & ~0xf0000) | (surfaceBits & 0xf0000);
            }
            else if (collisionNode && ((((cached->field_18 >> 0x10) ^ *(const uint8_t*)((const char*)collisionNode + 0x72)) & 0xf) != 0))
            {
                cached->m_PairList[1] = 0;
                cached->m_ColSphere->_88F1E0(cached->m_PairList);

                const uint32_t surfaceBits = (uint32_t)*(const uint16_t*)((const char*)collisionNode + 0x72) << 0x10;
                cached->field_18 = (cached->field_18 & ~0xf0000) | (surfaceBits & 0xf0000);
            }

            if (collisionNode)
            {
                //  Native tagged collision-volume chain: Model+0x50 is
                //  m_ModelRes.m_AssetPtr and the tagged pointer lives in
                //  ModelAsset::field_54. Read the named member instead of
                //  raw +0x54: the port's std::vector is 12 bytes (native
                //  VC8 vector is 16), so ModelAsset's field offsets differ.
                ModelAsset* const modelAsset =
                    static_cast<ModelAsset*>(*(void**)((char*)collisionNode + 0x50));
                if (modelAsset)
                {
                    const uint32_t taggedVolume = (uint32_t)(uintptr_t)modelAsset->field_54;
                    void* const collisionVolume = ((taggedVolume & ~3u) != 0) ? *(void**)((uintptr_t)(taggedVolume & ~3u) + 0x10) : nullptr;
                    if (collisionVolume)
                    {
                        if (index == 0)
                        {
                            Vector4f localPos;
                            collisionNode->ConvertFromWorldSpace(localPos, worldPos);

                            if (!updateForLine)
                            {
                                const float extent = m_Radius + m_LineThickness;
                                ((QuadTree*)collisionVolume)->_8BD890(localPos, { extent, extent, extent, 0.f });
                            }
                            else
                            {
                                Vector4f localDir;
                                collisionNode->GetWorldSpaceDirection(localDir, segmentDir);

                                const Vector4f capsuleEndA(localPos.x - localDir.x * m_Radius, localPos.y - localDir.y * m_Radius, localPos.z - localDir.z * m_Radius, localPos.a);
                                const Vector4f capsuleEndB(localPos.x + localDir.x * m_Radius, localPos.y + localDir.y * m_Radius, localPos.z + localDir.z * m_Radius, localPos.a);
                                ((QuadTree*)collisionVolume)->_8BD9C0(capsuleEndA, capsuleEndB, m_LineThickness);
                            }
                        }
                        else
                        {
                            ((QuadTree*)collisionVolume)->_8BD890(worldPos, { m_Radius, m_Radius, m_Radius, 0.f });
                        }

                        //  Native pre-sizes the hull vector to the query
                        //  descriptor's count at @A3BE40+0x34 (grown through
                        //  @889F70); the push_back growth below subsumes the
                        //  size part, so only the reserve is kept.
                        const int queryHullCount = AuxQuadTreeInfo::Instance->field_34;
                        ReserveNativeWords(cached->m_HullList, queryHullCount);
                        cached->m_HullList[1] = 0;

                        cached->field_18 &= ~0xff;
                        cached->field_18 |= 0xff00;

                        for (AuxQuadTree* hull = ((QuadTree*)collisionVolume)->_8BC640(); hull; hull = ((QuadTree*)collisionVolume)->_8BB260(hull))
                        {
                            CollisionVolumeInfo* const volumeInfo = *(CollisionVolumeInfo**)(void*)hull;
                            AppendNativeWord(cached->m_HullList, (uint32_t)(uintptr_t)volumeInfo);

                            const uint32_t flags = volumeInfo->m_TypeMask;
                            const uint8_t packed = (uint8_t)((((flags >> 0x17) & 0xf) << 4) | ((flags >> 0xa) & 0xf));
                            cached->field_18 |= packed;
                            cached->field_18 = (cached->field_18 & ~0xff00) | (((packed & (uint8_t)(cached->field_18 >> 8)) << 8));
                        }
                    }
                }
            }

            cached->m_Next = newCachedProbes;
            newCachedProbes = cached;

            if ((int)m_Nodes.capacity() <= (int)m_Nodes.size())
            {
                const int needed = (int)m_Nodes.size() + 1;
                if ((int)m_Nodes.capacity() < needed)
                {
                    m_Nodes.reserve(needed + (needed >> 1));
                    //  (native _921A90 capacity preset subsumed by the reserve above)
                }
            }
            m_Nodes.push_back(ownerNode);
        }
    }

    for (CachedProbe* stale = m_CachedProbes; stale; )
    {
        CachedProbe* const next = stale->m_Next;
        stale->m_ColSphere->m_QuadTree->field_30 = 0;
        _8B60D0(stale);
        stale = next;
    }

    m_CachedProbes = newCachedProbes;
    m_Updated = true;
}


void CollisionProbe::UpdateForLine(int* args)
{
    Update_Impl(true, BuiltinType::ZeroVector, BuiltinType::ZeroVector);
}

void CollisionProbe::IsLineColliding(int* args)
{
    // The script frame stores vector components as float words (@8BDB60).
    float endpoints[6];
    std::memcpy(endpoints, args + 2, sizeof(endpoints));
    const Vector4f vec1(endpoints[0], endpoints[1], endpoints[2], 0);
    const Vector4f vec2(endpoints[3], endpoints[4], endpoints[5], 0);

    args[0] = IsLineColliding_Impl(args[1], vec1, vec2);
}

//  @8B7000 (6-byte thunk; body 0x8B7006-0x8B8711): the script/Navigator
//  segment collision query behind CollisionProbe::IsLineColliding
//  (@8BDB60, args vec1/vec2). It asks whether the segment vec1->vec2 hits
//  any collision volume cached by Update_Impl, and on a hit records the
//  winning node/volume in m_ClosestNode/m_ClosestCollisionVolume.
//  Refreshes the cache first when m_Updated is false
//  (Update_Impl(false, ZeroVector, ZeroVector)). Builds the query probe:
//  line mode 0 = a stack SphereProbe at vec1 with radius m_LineThickness;
//  otherwise the global probe in _A3DE18 (@A3DE18) is seeded by _8B3300 at
//  the four vec1 +/- axis*halfHeight +/- perp*halfWidth corners (axis from
//  GetLocalSpaceDirection with (0,1,0,0), perp = axis x segment direction
//  or axis x (0,0,1,0) for a zero-length segment, both via @88BF10).
//  _8B59C0 then stamps the segment direction into the probe. The hint
//  node/volume (m_HintNode/m_HintCollisionVolume) is tried first when its
//  flags and the probe's +0x24 mask word pass m_CollisionMask; failing
//  that, unless m_OptimisticMode, every CachedProbe pair/hull volume is
//  mask-filtered, bounding-sphere pre-tested against the segment
//  (CollisionVolumeInfo::GetBoundingSphere @854130), and run through the
//  hull test _8BEDC0, whose direction word is the offset from the segment
//  to the sphere centre (or the segment direction for a near-zero offset).
//  m_MinDistance receives the segment length up front. The native rdtsc
//  accumulation in @A3DE28/@A3DE2C only feeds timing statistics, so it is a
//  documented no-op (Update_Impl convention).
bool CollisionProbe::IsLineColliding_Impl(const int, const Vector4f& vec1, const Vector4f& vec2)
{
    if (!m_Updated)
        Update_Impl(false, BuiltinType::ZeroVector, BuiltinType::ZeroVector);

    float dirX = vec2.x - vec1.x;
    float dirY = vec2.y - vec1.y;
    float dirZ = vec2.z - vec1.z;
    const float segmentLength = sqrtf(dirX * dirX + dirY * dirY + dirZ * dirZ);
    if (segmentLength != 0.0f)
    {
        const float invLength = 1.0f / segmentLength;
        dirX *= invLength;
        dirY *= invLength;
        dirZ *= invLength;
    }
    m_ClosestNode = nullptr;
    m_MinDistance = segmentLength;

    //  Stack probe (IProbe ctor @8C4CD0, SphereProbe vtable @9D04EC); only
    //  used in line mode 0, where the native code overwrites its centre
    //  with vec1 and its radius (+0x34) with m_LineThickness.
    SphereProbe stackProbe(Vector3f(0.f, 0.f, 0.f), 0.f);
    IProbe* probe = nullptr;
    float seedRadius = 0.0f;

    if (m_LineMode == 0)
    {
        stackProbe = SphereProbe(Vector3f(vec1.x, vec1.y, vec1.z), m_LineThickness);
        probe = &stackProbe;
        seedRadius = m_LineThickness;
    }
    else
    {
        Vector4f axis;
        GetLocalSpaceDirection(axis, { 0.f, 1.f, 0.f, 0.f });

        float otherX = dirX;
        float otherY = dirY;
        float otherZ = dirZ;
        if (segmentLength == 0.0f)
        {
            Vector4f fallback;
            GetLocalSpaceDirection(fallback, { 0.f, 0.f, 1.f, 0.f });
            otherX = fallback.x;
            otherY = fallback.y;
            otherZ = fallback.z;
        }

        float perpX = axis.y * otherZ - axis.z * otherY;
        float perpY = axis.z * otherX - otherZ * axis.x;
        float perpZ = otherY * axis.x - axis.y * otherX;
        const float invCrossLength = 1.0f / sqrtf(perpX * perpX + perpY * perpY + perpZ * perpZ);
        perpX *= invCrossLength;
        perpY *= invCrossLength;
        perpZ *= invCrossLength;

        const float halfHeight = m_LineHeight * 0.5f;
        const float halfWidth = m_LineWidth * 0.5f;
        const float axisOffX = axis.x * halfHeight;
        const float axisOffY = axis.y * halfHeight;
        const float axisOffZ = axis.z * halfHeight;
        const float perpOffX = perpX * halfWidth;
        const float perpOffY = perpY * halfWidth;
        const float perpOffZ = perpZ * halfWidth;

        _A3DE18->_8B3300(0, &(Vector4f(vec1.x + axisOffX + perpOffX, vec1.y + axisOffY + perpOffY, vec1.z + axisOffZ + perpOffZ, vec1.a)).x);
        _A3DE18->_8B3300(1, &(Vector4f(vec1.x - axisOffX + perpOffX, vec1.y - axisOffY + perpOffY, vec1.z - axisOffZ + perpOffZ, vec1.a)).x);
        _A3DE18->_8B3300(2, &(Vector4f(vec1.x + axisOffX - perpOffX, vec1.y + axisOffY - perpOffY, vec1.z + axisOffZ - perpOffZ, vec1.a)).x);
        _A3DE18->_8B3300(3, &(Vector4f(vec1.x - axisOffX - perpOffX, vec1.y - axisOffY - perpOffY, vec1.z - axisOffZ - perpOffZ, vec1.a)).x);

        seedRadius = sqrtf(m_LineWidth * m_LineWidth + m_LineHeight * m_LineHeight);
        probe = _A3DE18;
    }

    const Vector4f segment = { vec2.x - vec1.x, vec2.y - vec1.y, vec2.z - vec1.z, vec2.a };
    probe->_8B59C0(segment);
    m_ClosestNode = nullptr;
    m_ClosestCollisionVolume = 0;

    //  The hull test's two trailing matrices are both the identity matrix
    //  constant at @A0AD38 (native fills two stack copies from it).
    const BasisMatrix34 identityMatrices[2] = {
        { { { 1.f, 0.f, 0.f, 0.f }, { 0.f, 1.f, 0.f, 0.f }, { 0.f, 0.f, 1.f, 0.f }, { 0.f, 0.f, 0.f, 1.f } } },
        { { { 1.f, 0.f, 0.f, 0.f }, { 0.f, 1.f, 0.f, 0.f }, { 0.f, 0.f, 1.f, 0.f }, { 0.f, 0.f, 0.f, 1.f } } }
    };

    //  First argument of the hull test @8BEDC0 (native stack block): the
    //  test zeroes +0x00..+0x1F and writes the result byte at +0x34; its
    //  vtable calls go through the volume at +0x3C and the probe at +0x40.
    struct HullTestQuery
    {
        uint32_t            field_0[4];     //  +0x00 output words (zeroed by _8BEDC0)
        uint32_t            field_10;       //  +0x10 zeroed per candidate
        uint32_t            field_14;       //  +0x14 zeroed per candidate
        uint32_t            field_18;       //  +0x18 zeroed on the hint path
        uint32_t            field_1C;       //  +0x1C zeroed per candidate
        Vector4f            m_Direction;    //  +0x20 xyz normalized; w = vec2.a (hint) / combined radius (scan)
        float               field_30;       //  +0x30 untouched here
        uint8_t             m_Result;       //  +0x34 result byte written by _8BEDC0
        uint8_t             _pad35[7];      //  +0x35
        CollisionVolumeInfo* m_Volume;      //  +0x3C (param1[0xF] in _8BEDC0)
        IProbe*             m_Probe;        //  +0x40 (param1[0x10] in _8BEDC0)
        Node*               m_Node;         //  +0x44
        int                 field_48;       //  +0x48 Scene::SceneInstance (@A3DCBC)
    };

    HullTestQuery hullQuery{};
    hullQuery.m_Probe = probe;
    hullQuery.field_48 = (int)(uintptr_t)Scene::SceneInstance;

    const auto maskOf = [](const uint32_t flags) -> uint32_t
    {
        return (((flags >> 0x17) & 0xf) << 4) | ((flags >> 0xa) & 0xf);
    };

    //  Per-candidate matrices for _8BEDC0: the node's world matrix
    //  (@4842C0), a copy of it with row 3 forced to (0,0,0,1), and the
    //  copy transposed in place (@4684E0).
    BasisMatrix34 nodeMatrix{};
    BasisMatrix34 nodeMatrixCopy{};
    const auto buildNodeMatrices = [&](Node* node)
    {
        DirectX::XMMATRIX world;
        node->GetWorldMatrix(world);
        nodeMatrix.m_Rows[0] = *(Vector4f*)&world.r[0];
        nodeMatrix.m_Rows[1] = *(Vector4f*)&world.r[1];
        nodeMatrix.m_Rows[2] = *(Vector4f*)&world.r[2];
        nodeMatrix.m_Rows[3] = *(Vector4f*)&world.r[3];
        nodeMatrixCopy = nodeMatrix;
        TransposeBasisMatrix34(nodeMatrix);
        nodeMatrixCopy.m_Rows[3] = { 0.f, 0.f, 0.f, 1.f };
    };

    //  Hint fast path: only when the hint node's flags word (+0x28 bits
    //  0/16) is clear and the probe's packed mask word at +0x24 (its
    //  surface/material bits, as in GetCollisionFlags) overlaps
    //  m_CollisionMask. The matching CachedProbe entry (owner resolved
    //  through AuxQuadTree::GetForNode @8A0810) is the only one tried.
    const uint32_t probeFlags = *(const uint32_t*)(reinterpret_cast<const uint8_t*>(probe) + 0x24);
    if (m_HintNode
        && ((((m_HintNode->m_Flags.m_Flags >> 0x10) | m_HintNode->m_Flags.m_Flags) & 1) == 0)
        && ((maskOf(probeFlags) & (uint32_t)m_CollisionMask) != 0))
    {
        Node* const hintOwner = AuxQuadTree::GetForNode(m_HintNode)->m_Owner;

        for (CachedProbe* entry = m_CachedProbes; entry; entry = entry->m_Next)
        {
            if (entry->m_Owner != hintOwner)
                continue;

            hullQuery.field_10 = 0;
            hullQuery.field_14 = 0;
            hullQuery.field_18 = 0;
            hullQuery.field_1C = 0;
            hullQuery.m_Direction = { dirX, dirY, dirZ, vec2.a };
            hullQuery.m_Volume = (CollisionVolumeInfo*)(uintptr_t)m_HintCollisionVolume;
            hullQuery.m_Node = m_HintNode;
            buildNodeMatrices(m_HintNode);

            if (_8BEDC0(reinterpret_cast<ProbeContactRecord*>(&hullQuery), (const float*)&nodeMatrix, (const float*)&nodeMatrixCopy, (const float*)&identityMatrices[0], (const float*)&identityMatrices[1]))
            {
                m_ClosestNode = m_HintNode;
                m_ClosestCollisionVolume = m_HintCollisionVolume;
                return true;
            }
            break;
        }
    }

    if (!m_OptimisticMode)
    {
        Node* matrixNode = nullptr;

        for (CachedProbe* entry = m_CachedProbes; entry; entry = entry->m_Next)
        {
            //  Hull-list entries are native-compatible (m_HullList). The
            //  pair-list path still needs the native hull-set header that
            //  Model::_884860/CollisionInfo do not expose in the port, so
            //  skip entries without cached hulls rather than misreading them.
            const int hullCount = entry->m_HullList[1];
            const int pairCount = hullCount > 0 ? 1 : 0;
            const uint32_t* const hullWords =
                hullCount > 0 ? (const uint32_t*)(uintptr_t)entry->m_HullList[0] : nullptr;

            for (int pairIndex = 0; pairIndex < pairCount; ++pairIndex)
            {
                Node* const candidateNode = entry->m_Owner;
                if (!candidateNode)
                    continue;

                if ((((candidateNode->m_Flags.m_Flags >> 0x10) | candidateNode->m_Flags.m_Flags) & 1) != 0)
                    continue;

                const int volumeCount = hullCount;

                for (int volumeIndex = 0; volumeIndex < volumeCount; ++volumeIndex)
                {
                    const uint32_t volumeWord = hullWords[volumeIndex];

                    CollisionVolumeInfo* const volume = (CollisionVolumeInfo*)(uintptr_t)volumeWord;

                    if (candidateNode == m_HintNode && volumeWord == (uint32_t)m_HintCollisionVolume)
                        continue;
                    if ((maskOf(volume->m_TypeMask) & (uint32_t)m_CollisionMask) == 0)
                        continue;

                    hullQuery.field_10 = 0;
                    hullQuery.field_14 = 0;
                    hullQuery.field_1C = 0;
                    hullQuery.m_Volume = volume;
                    hullQuery.m_Node = candidateNode;

                    if (matrixNode != candidateNode)
                    {
                        matrixNode = candidateNode;
                        buildNodeMatrices(candidateNode);
                    }

                    Vector4f sphere;
                    volume->GetBoundingSphere(sphere);

                    const float combinedRadius = sphere.a + seedRadius;
                    const float centreX = nodeMatrix.m_Rows[0].x * sphere.x + nodeMatrix.m_Rows[2].x * sphere.y + nodeMatrix.m_Rows[1].x * sphere.z + nodeMatrix.m_Rows[3].x;
                    const float centreY = nodeMatrix.m_Rows[0].y * sphere.x + nodeMatrix.m_Rows[1].y * sphere.y + nodeMatrix.m_Rows[2].y * sphere.z + nodeMatrix.m_Rows[3].y;
                    const float centreZ = nodeMatrix.m_Rows[0].z * sphere.x + nodeMatrix.m_Rows[1].z * sphere.y + nodeMatrix.m_Rows[2].z * sphere.z + nodeMatrix.m_Rows[3].z;

                    const float relX = centreX - vec1.x;
                    const float relY = centreY - vec1.y;
                    const float relZ = centreZ - vec1.z;
                    const float projection = relX * dirX + relZ * dirZ + relY * dirY;

                    if (projection < -combinedRadius || projection > combinedRadius + segmentLength)
                        continue;

                    const float offsetX = relX - projection * dirX;
                    const float offsetY = relY - projection * dirY;
                    const float offsetZ = relZ - projection * dirZ;
                    const float distanceSq = offsetX * offsetX + offsetZ * offsetZ + offsetY * offsetY;

                    if (distanceSq > combinedRadius * combinedRadius)
                        continue;

                    if (distanceSq >= 1e-8f)
                        hullQuery.m_Direction = { offsetX, offsetY, offsetZ, combinedRadius };
                    else
                        hullQuery.m_Direction = { dirX, dirY, dirZ, vec2.a };

                    const float invDirLength = 1.0f / sqrtf(hullQuery.m_Direction.y * hullQuery.m_Direction.y
                                                            + hullQuery.m_Direction.z * hullQuery.m_Direction.z
                                                            + hullQuery.m_Direction.x * hullQuery.m_Direction.x);
                    hullQuery.m_Direction.x *= invDirLength;
                    hullQuery.m_Direction.y *= invDirLength;
                    hullQuery.m_Direction.z *= invDirLength;

                    if (_8BEDC0(reinterpret_cast<ProbeContactRecord*>(&hullQuery), (const float*)&nodeMatrix, (const float*)&nodeMatrixCopy, (const float*)&identityMatrices[0], (const float*)&identityMatrices[1]))
                    {
                        m_ClosestNode = candidateNode;
                        m_ClosestCollisionVolume = (int)volumeWord;
                        return true;
                    }
                }
            }
        }
    }

    return false;
}


void CollisionProbe::sGetClosestNode(int* args)
{
    // The script frame stores vector components as float words (@8BDBE0).
    float endpoints[6];
    std::memcpy(endpoints, args + 2, sizeof(endpoints));
    const Vector4f vec1(endpoints[0], endpoints[1], endpoints[2], 0);
    const Vector4f vec2(endpoints[3], endpoints[4], endpoints[5], 0);

    args[0] = GetClosestNode_Impl(args[1], vec1, vec2);
}

struct ProbeSegmentHit
{
	Vector4f              m_Point;      //  +0x00 [0..3]
	Vector4f              m_Direction;  //  +0x10 [4..7] input to @8C0A80
	Vector4f              m_Normal;     //  +0x20 [8..11]
	float                 m_Distance;   //  +0x30 [12]
	uint8_t               m_Valid;      //  +0x34 byte (float slot 13)
	uint8_t               _pad35[3];
	float                 field_38;     //  +0x38 [14]
	CollisionVolumeInfo*  m_Volume;     //  +0x3C [15]
	void*                 m_Field40;    //  +0x40 [16] query probe, then hull array (native slot reuse)
	Node*                 m_Node;       //  +0x44 [17]
	void*                 m_Scene;      //  +0x48 [18] Scene::SceneInstance, tail fixup only
};

//  @8B8720 (entry is the 6-byte prologue thunk at 0x8B8720; body 0x8B8726 to
//  the ret at 0x8BA5F3, int3 padding to the CollisionProbe ctor at 0x8BA600 --
//  the stub comment's 0x8B92D3 end is only the early-exit block, and the
//  pseudo's two ranges 0x8B8720-0x8B9685 / 0x8B9690-0x8BA5F5 are one function
//  split by alignment nops at 0x8B9686). Script/Navigator closest-node query
//  along the vec1->vec2 segment: refreshes the probe when stale, seeds the
//  shared quad-tree query descriptor (sphere at _A3DE1C in point mode, four
//  box corners via _8B3300 on _A3DE18 in line mode), tries the hint
//  node/volume first, then walks every CachedProbe, broad-tests its owner
//  bounds capsule and runs the volume segment test (_8C0A80) per hull volume,
//  keeping the nearest hit in m_ClosestNode/m_ClosestCollisionVolume/
//  m_MinDistance/m_ResolvedPos/m_ContactPos/m_ClosestNormal and returning
//  whether anything was hit. In line mode (or point mode with zero thickness)
//  the winning normal is recomputed by _8BFb70 (CalcMinimumDistance) against
//  a point 0.01 short of the hit; otherwise it is just renormalized.
//  Native accesses below use raw CachedProbe offsets (+0x00 pair array,
//  +0x04 pair count, +0x10/+0x14 single-mode hull array/count, +0x20 owner
//  node, +0x24/+0x25 mask bytes, +0x28 next): the port CachedProbe vectors do
//  not yet carry that layout, so the splicer must remap these with the
//  @8B5FB0 batch. rdtsc counters (@A3DE30) are native-only timing stats, so
//  they are a documented no-op here.
bool CollisionProbe::GetClosestNode_Impl(const int, const Vector4f& vec1, const Vector4f& vec2)
{
	if (!m_Updated)
		Update_Impl(false, BuiltinType::ZeroVector, BuiltinType::ZeroVector);

	m_RealNode = nullptr;
	m_ClosestNode = nullptr;
	m_ClosestCollisionVolume = 0;

	const float diffX = vec2.x - vec1.x;
	const float diffY = vec2.y - vec1.y;
	const float diffZ = vec2.z - vec1.z;
	const float segLen = sqrtf(diffX * diffX + diffY * diffY + diffZ * diffZ);
	if (segLen == 0.0f)
		return false;

	const Vector4f endpoint = vec2;
	const float invLen = 1.0f / segLen;
	const float dirX = diffX * invLen;
	const float dirY = diffY * invLen;
	const float dirZ = diffZ * invLen;
	m_MinDistance = segLen;
	float maxDist = segLen;

	const auto packedMask = [](const uint32_t packed) -> int
	{
		return (int)(((packed >> 0x17) & 0xf) << 4 | ((packed >> 0xa) & 0xf));
	};
	const auto nodeDisabled = [](const Node* node) -> bool
	{
		//  Native test ((flags >> 16) | flags) & 1 on the word at Node+0x28.
		return node->m_Flags.Disable || node->m_Flags._16;
	};
	const auto normalizeXYZ = [](Vector4f& v)
	{
		if (v.x != 0.0f || v.y != 0.0f || v.z != 0.0f)
		{
			const float inv = 1.0f / sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
			v.x *= inv;
			v.y *= inv;
			v.z *= inv;
		}
	};

	float queryRadius = 0.0f;
	void* queryObj = nullptr;
	if (m_LineMode == 0)
	{
		queryObj = _A3DE1C;
		uint8_t* const sphereProbe = (uint8_t*)queryObj;
		*(float*)(sphereProbe + 0x34) = m_LineThickness;
		*(float*)(sphereProbe + 0x28) = vec1.x;
		*(float*)(sphereProbe + 0x2c) = vec1.y;
		*(float*)(sphereProbe + 0x30) = vec1.z;
		queryRadius = m_LineThickness;
	}
	else
	{
		Vector4f localDir;
		GetLocalSpaceDirection(localDir, { 0.0f, 1.0f, 0.0f, 0.0f });

		Vector4f cross = {
			localDir.y * dirZ - localDir.z * dirY,
			localDir.z * dirX - dirZ * localDir.x,
			dirY * localDir.x - localDir.y * dirX,
			0.0f
		};
		normalizeXYZ(cross);

		const float halfWidth = m_LineWidth * 0.5f;
		cross.x *= halfWidth;
		cross.y *= halfWidth;
		cross.z *= halfWidth;

		const float halfHeight = m_LineHeight * 0.5f;
		const float scaledX = localDir.x * halfHeight;
		const float scaledY = localDir.y * halfHeight;
		const float scaledZ = localDir.z * halfHeight;

		const Vector4f corners[4] = {
			{ vec1.x + cross.x + scaledX, vec1.y + cross.y + scaledY, vec1.z + cross.z + scaledZ, vec1.a },
			{ vec1.x + cross.x - scaledX, vec1.y + cross.y - scaledY, vec1.z + cross.z - scaledZ, vec1.a },
			{ vec1.x - cross.x + scaledX, vec1.y - cross.y + scaledY, vec1.z - cross.z + scaledZ, vec1.a },
			{ vec1.x - cross.x - scaledX, vec1.y - cross.y - scaledY, vec1.z - cross.z - scaledZ, vec1.a }
		};
		for (int slot = 0; slot < 4; ++slot)
			_A3DE18->_8B3300(slot, &corners[slot].x);

		queryRadius = sqrtf(m_LineWidth * m_LineWidth + m_LineHeight * m_LineHeight);
		queryObj = _A3DE18;
	}

	const uint32_t queryPacked = *(const uint32_t*)((const uint8_t*)queryObj + 0x24);

	ProbeSegmentHit hit{};
	hit.m_Field40 = queryObj;

	const auto recordHit = [&](Node* node, CollisionVolumeInfo* vol)
	{
		m_ClosestNode = node;
		m_ResolvedPos = { vec1.x + dirX * hit.m_Distance, vec1.y + dirY * hit.m_Distance, vec1.z + dirZ * hit.m_Distance, vec1.a };
		m_ContactPos = hit.m_Point;
		m_ClosestNormal = hit.m_Normal;
		m_MinDistance = hit.m_Distance;
		m_ClosestCollisionVolume = (int)(uintptr_t)vol;
		maxDist = hit.m_Distance;
	};

	//  Hint fast path: test the hint volume on its owner's CachedProbe entry
	//  first; in optimistic mode a hit skips the whole walk.
	bool optimisticHintHit = false;
	if (m_HintNode && !nodeDisabled(m_HintNode) &&
	    (m_CollisionMask & packedMask(queryPacked)) != 0)
	{
		Node* const hintOwner = AuxQuadTree::GetForNode(m_HintNode)->m_Owner;
		for (CachedProbe* entry = m_CachedProbes; entry; )
		{
			uint8_t* const entryBytes = (uint8_t*)entry;
			CachedProbe* const next = *(CachedProbe**)(entryBytes + 0x28);
			if (*(Node**)(entryBytes + 0x20) == hintOwner)
			{
				hit = ProbeSegmentHit{};
				hit.m_Field40 = queryObj;
				hit.m_Volume = (CollisionVolumeInfo*)(uintptr_t)m_HintCollisionVolume;
				hit.m_Node = m_HintNode;

				DirectX::XMMATRIX matX;
				m_HintNode->GetWorldMatrix(matX);
				BasisMatrix34 matOrig;
				std::memcpy(&matOrig, &matX, sizeof(matOrig));
				BasisMatrix34 matT = matOrig;
				TransposeBasisMatrix34(matT);
				matT.m_Rows[3] = { 0.0f, 0.0f, 0.0f, 1.0f };

				TraceLineMatrixVolume mvA{};
				std::memcpy(mvA.m_Matrix, &matOrig, sizeof(matOrig));
				mvA.m_Volume = hit.m_Volume;
				if (_8C0A80(&vec1, &endpoint, reinterpret_cast<TraceLineResult*>(&hit), &mvA, (const float*)&matT))
				{
					recordHit(m_HintNode, hit.m_Volume);
					optimisticHintHit = m_OptimisticMode != 0;
				}
				break;
			}
			entry = next;
		}
	}
	if (optimisticHintHit)
		goto finish;
	if (m_OptimisticMode)
		return false;

	{
		//  Pool tag for _8BC5C0: native allocates 0x800 blocks of 0x40 via
		//  allocator slot 3 at _A3AFDC (skipped while Released) and frees it
		//  with _477D40 after the walk; the tag is never read by _8BC5C0.
		void* poolTag = nullptr;
		if (!MemoryManager::Released)
			poolTag = MemoryManager::AllocatorsList[SCRATCHPAD]->Allocate(0x800 * 0x40, __FILE__, __LINE__);

		const uint8_t maskLow = (uint8_t)m_CollisionMask;
		for (CachedProbe* entry = m_CachedProbes; entry; )
		{
			uint8_t* const entryBytes = (uint8_t*)entry;
			CachedProbe* const nextEntry = *(CachedProbe**)(entryBytes + 0x28);
			Node* const entryOwner = *(Node**)(entryBytes + 0x20);

			//  Pair-list entries point at native hull-set headers the port's
			//  Model/CollisionInfo do not provide yet; only walk hull lists.
			const bool hasHulls = entry->m_HullList[1] > 0;
			entry = nextEntry;
			if (!entryOwner || nodeDisabled(entryOwner) || !hasHulls)
				continue;

			const Vector4f& bounds = entryOwner->m_QuadTree->m_Bounds;
			const float radiusPlus = bounds.a + queryRadius;
			const float centreX = bounds.x - vec1.x;
			const float centreY = bounds.y - vec1.y;
			const float centreZ = bounds.z - vec1.z;
			const float proj = centreX * dirX + centreY * dirY + centreZ * dirZ;
			if (proj < -radiusPlus || proj > radiusPlus + maxDist)
				continue;

			const float perpX = centreX - dirX * proj;
			const float perpY = centreY - dirY * proj;
			const float perpZ = centreZ - dirZ * proj;
			if (perpX * perpX + perpY * perpY + perpZ * perpZ > radiusPlus * radiusPlus)
				continue;

			const bool singleMode = *(const int*)(entryBytes + 0x14) != 0;
			const int probeCount = singleMode ? 1 : *(const int*)(entryBytes + 0x04);
			for (int probeIdx = 0; probeIdx < probeCount; ++probeIdx)
			{
				Node* candidateNode = nullptr;
				bool skipMaskCheck = false;
				int hullCount = 0;
				if (singleMode)
				{
					candidateNode = entryOwner;
					if ((entryBytes[0x24] & maskLow) == 0)
						continue;
					skipMaskCheck = (entryBytes[0x25] & maskLow) != 0;
					hullCount = *(const int*)(entryBytes + 0x14);
					if (hullCount > 0x1f4)
						LogDump::LogA("Lots of hulls(%d)!! not using SPR\n", hullCount);
					hit.m_Field40 = *(void**)(entryBytes + 0x10);
				}
				else
				{
					void* const* pair = (void* const*)(*(void**)entryBytes) + probeIdx * 2;
					candidateNode = (Node*)pair[1];
					if (nodeDisabled(candidateNode))
						continue;

					uint8_t* const hullSet = (uint8_t*)pair[0];
					if ((hullSet[0x10] & maskLow) == 0)
						continue;
					skipMaskCheck = (hullSet[0x11] & maskLow) != 0;
					hullCount = *(const int*)(hullSet + 0x04);
					if (hullCount < 0x1f5)
						hit.m_Field40 = (void*)_8BC5C0((uint32_t*)pair[0]);
					//  Native leaves the hull-array slot unchanged when the
					//  count exceeds the limit; preserved here via m_Field40.
				}

				bool matrixReady = false;
				bool transposeReady = false;
				DirectX::XMMATRIX matX;
				BasisMatrix34 matOrig{};
				BasisMatrix34 matT{};
				int* const hulls = (int*)hit.m_Field40;
				for (int hullIdx = 0; hullIdx < hullCount; ++hullIdx)
				{
					CollisionVolumeInfo* const vol = (CollisionVolumeInfo*)(uintptr_t)hulls[hullIdx];
					if (m_HintNode == candidateNode)
					{
						if (vol == (CollisionVolumeInfo*)(uintptr_t)m_HintCollisionVolume)
							continue;
					}
					else if (!skipMaskCheck && (m_CollisionMask & packedMask(vol->m_TypeMask)) == 0)
						continue;

					hit.m_Volume = vol;
					hit.m_Node = candidateNode;

					if (!matrixReady)
					{
						//  Native gates on Node byte +0x14 bit 1 (HasQuadTree).
						if (candidateNode->m_Id.HasQuadTree)
							candidateNode->m_Position->ApplyMatrixFromQuadTree();
						candidateNode->m_Position->GetMatrix(matX);
						std::memcpy(&matOrig, &matX, sizeof(matOrig));
						matrixReady = true;
					}

					Vector4f sphere;
					vol->GetBoundingSphere(sphere);
					const float worldX = sphere.x * XMMatrixComp(matX, 0, 0) + sphere.y * XMMatrixComp(matX, 1, 0) + sphere.z * XMMatrixComp(matX, 2, 0) + XMMatrixComp(matX, 3, 0);
					const float worldY = sphere.x * XMMatrixComp(matX, 0, 1) + sphere.y * XMMatrixComp(matX, 1, 1) + sphere.z * XMMatrixComp(matX, 2, 1) + XMMatrixComp(matX, 3, 1);
					const float worldZ = sphere.x * XMMatrixComp(matX, 0, 2) + sphere.y * XMMatrixComp(matX, 1, 2) + sphere.z * XMMatrixComp(matX, 2, 2) + XMMatrixComp(matX, 3, 2);

					const float deltaX = worldX - vec1.x;
					const float deltaY = worldY - vec1.y;
					const float deltaZ = worldZ - vec1.z;
					const float proj2 = deltaX * dirX + deltaY * dirY + deltaZ * dirZ;
					const float perpX2 = deltaX - dirX * proj2;
					const float perpY2 = deltaY - dirY * proj2;
					const float perpZ2 = deltaZ - dirZ * proj2;
					const float perpSq = perpX2 * perpX2 + perpY2 * perpY2 + perpZ2 * perpZ2;
					const float radiusPlus2 = sphere.a + queryRadius;
					if (perpSq > radiusPlus2 * radiusPlus2)
						continue;
					if (proj2 < -radiusPlus2 || proj2 > radiusPlus2 + maxDist)
						continue;

					if (!transposeReady)
					{
						matT = matOrig;
						TransposeBasisMatrix34(matT);
						matT.m_Rows[3] = { 0.0f, 0.0f, 0.0f, 1.0f };
						transposeReady = true;
					}

					hit.m_Normal = { 0.0f, 0.0f, 0.0f, 0.0f };
					if (perpSq > 1e-8f)
					{
						const float inv = 1.0f / sqrtf(deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ);
						hit.m_Direction = { -deltaX * inv, -deltaY * inv, -deltaZ * inv, sphere.a };
					}
					else
					{
						hit.m_Direction = { -dirX, -dirY, -dirZ, vec2.a };
					}

					struct MatVol { float m[16]; void* v; }; MatVol mvA; std::memcpy(mvA.m, &matOrig, sizeof(matOrig)); mvA.v = vol;
					if (!_8C0A80(&vec1, &endpoint, reinterpret_cast<TraceLineResult*>(&hit), reinterpret_cast<const TraceLineMatrixVolume*>(&mvA), (const float*)&matT))
						continue;
					if (m_ClosestNode && m_MinDistance <= hit.m_Distance)
						continue;
					recordHit(candidateNode, vol);
				}
			}
		}

		if (poolTag)
			MemoryManager::ReleaseMemory(poolTag, false);
	}

finish:
	if (m_ClosestNode)
	{
		CollisionVolumeInfo* const vol = (CollisionVolumeInfo*)(uintptr_t)m_ClosestCollisionVolume;
		m_MaterialID = (int)(*(const uint32_t*)((const uint8_t*)vol + 0x20) & 0xffffffu);

		//  Native gates this strip lookup on surface virtual slot 9 (+0x24)
		//  returning _A3DE14; port surfaces have no such virtual, so the gate
		//  is not modeled (same deviation as @8A2BE0 in AuxQuadTree.cpp).
		Vector4f localPoint;
		m_ClosestNode->ConvertFromWorldSpace(localPoint, m_ContactPos);
		const int surfaceIndex = vol->FindSurfaceIndex(localPoint, nullptr);
		if (surfaceIndex >= 0)
		{
			if (vol->m_Materials && (int)(signed char)vol->m_MaterialTable[surfaceIndex] != -1)
				m_MaterialID = (int)(signed char)vol->m_MaterialTable[surfaceIndex];
			int propField = 0;
			vol->GetMaterialPropField(surfaceIndex, &propField);
			field_AC = propField;
		}

		if (m_LineMode == 0 && m_LineThickness != 0.0f)
		{
			normalizeXYZ(m_ClosestNormal);
		}
		else
		{
			hit.m_Volume = vol;
			hit.m_Node = m_ClosestNode;
			hit.m_Scene = Scene::SceneInstance;
			hit.m_Normal = { 0.0f, 0.0f, 0.0f, 0.0f };
			hit.m_Distance = 0.0f;

			DirectX::XMMATRIX matX;
			m_ClosestNode->GetWorldMatrix(matX);
			BasisMatrix34 matOrig;
			std::memcpy(&matOrig, &matX, sizeof(matOrig));
			BasisMatrix34 matT = matOrig;
			TransposeBasisMatrix34(matT);
			matT.m_Rows[3] = { 0.0f, 0.0f, 0.0f, 1.0f };

			const float fixDist = m_MinDistance - 0.01f;
			const Vector4f probePoint = { vec1.x + dirX * fixDist, vec1.y + dirY * fixDist, vec1.z + dirZ * fixDist, vec1.a };
			uint8_t* const sphereProbe = reinterpret_cast<uint8_t*>(_A3DE1C);
			*(float*)(sphereProbe + 0x28) = probePoint.x;
			*(float*)(sphereProbe + 0x2c) = probePoint.y;
			*(float*)(sphereProbe + 0x30) = probePoint.z;

			static const BasisMatrix34 identity = { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } } };
			_8BFB70(reinterpret_cast<ProbeContactRecord*>(&hit), (const float*)&matOrig, (const float*)&matT, (const float*)&identity, (const float*)&identity);

			m_ClosestNormal = { hit.m_Direction.x - hit.m_Point.x, hit.m_Direction.y - hit.m_Point.y, hit.m_Direction.z - hit.m_Point.z, hit.m_Direction.a };
			normalizeXYZ(m_ClosestNormal);
		}
	}

	if (m_ClosestNode)
	{
		m_RealNode = m_ClosestNode;
		m_ClosestNode = AuxQuadTree::GetForNode(m_ClosestNode)->m_Owner;
	}
	return m_ClosestNode != nullptr;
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
    if (foundNode != m_IgnoredNodes.end())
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
            //  CachedProbes are allocated by _8B5FB0 from the
            //  COLLISION_CACHE_ENTRIES pool, so release through the same
            //  destructor + ReleaseMemory pairing as _8B60D0 (which also
            //  decrements the live counter). Plain delete was mismatched and
            //  aborted in the allocator.
            _8B60D0(currentProbe);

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
    if (!_A3DE18 && !MemoryManager::Released)
        _A3DE18 = new UnknownProbe2(); //  @A3DE18 (native Register @8BA830 allocation)
    if (!_A3DE1C && !MemoryManager::Released)
        _A3DE1C = SphereProbe::Create(); //  @A3DE1C sphere-probe singleton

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
}//  @8B5C30 (body 0x8B5C30-0x8B5E3C, CollisionProbe member; only caller is
//  _8B5E40): the angular cone test of the Update_Impl candidate cull.  In
//  probe-local terms: diff = centre - probePos is projected on
//  m_LocalDirection (+0x100); unless m_Angle (+0xB0) is at least pi/2
//  (float @9BE5A8 = 0x3FC90FDB, 1.5707963705062866), a centre more than
//  centre.a (the bounding-sphere radius) behind the probe plane
//  (dot < -centre.a) is rejected outright.  The perpendicular offset of
//  centre from the local-direction ray must then fit inside the cone
//  growing from the probe: |perp|^2 <= ((sin(m_Angle)*dot + centre.a) /
//  cos(m_Angle))^2, evaluated in that x87 order (sin leaf @465AA0 first,
//  then cos leaf @4659A0).  Math.h has no sin/cos equivalents and the
//  Helper_4659A0/465AA0 copies are script-class-local only, so -- as in
//  the other engine TUs (Node.cpp) -- plain sinf/cosf stand in for the
//  leaves.  m_LocalDirection.a (+0x10C) is loaded/shuffled natively but
//  never reaches the result.
bool CollisionProbe::_8B5C30(const Vector4f& centre, const Vector4f& probePos) const
{
	const Vector4f diff = centre - probePos;

	//  Native adds in ((y) + (z)) + (x) order.
	const float dot = (m_LocalDirection.y * diff.y + m_LocalDirection.z * diff.z) + m_LocalDirection.x * diff.x;

	if (m_Angle < 1.5707963705062866f && -centre.a > dot)
		return false;

	const Vector4f perp = {
		diff.x - m_LocalDirection.x * dot,
		diff.y - m_LocalDirection.y * dot,
		diff.z - m_LocalDirection.z * dot,
		0.f
	};

	const float allowed = (sinf(m_Angle) * dot + centre.a) / cosf(m_Angle);

	return perp.x * perp.x + perp.y * perp.y + perp.z * perp.z <= allowed * allowed;
}

//  @8B5E40 (body 0x8B5E40-0x8B5F5F, CollisionProbe member; called from the
//  Update_Impl accept loop @8B62B0 for each quadtree entry that passed
//  _8B6050): distance/angle cull of one AuxQuadTree candidate against the
//  probe sphere.  entry->m_Bounds (+0x40) is the candidate's cached
//  bounding sphere (xyz centre, a = radius); the candidate is rejected
//  when probePos is farther than m_Radius (+0xB4) + that radius, and,
//  when m_Angle >= 0, must additionally pass the _8B5C30 cone test
//  (centre = m_Bounds copy).  Returns the accept verdict in AL.
bool CollisionProbe::_8B5E40(AuxQuadTree* entry, const Vector4f& probePos) const
{
	const Vector4f& centre = entry->m_Bounds;

	const float range = m_Radius + centre.a;
	const Vector4f diff = probePos - centre;

	//  Native sums dist^2 as ((z*z) + (y*y)) + (x*x).
	const float dist2 = (diff.z * diff.z + diff.y * diff.y) + diff.x * diff.x;

	if (range * range < dist2)
		return false;

	if (m_Angle >= 0.f)
		return _8B5C30(centre, probePos);

	return true;
}

//  @8B5FB0 (body 0x8B5FB0-0x8B604A, no ECX -- free/static in this TU): the
//  CachedProbe allocator for the Update_Impl candidate cache.  Bumps the
//  live counter (CollisionProbe::CachedProbes, @A3DE48) unconditionally,
//  then, unless MemoryManager::Released (@A3AFBC), takes a 0x30 block from
//  the COLLISION_CACHE_ENTRIES pool (allocator @A3AFE0 = AllocatorsList[8],
//  vtable slot +8) and zero-initialises it (the word stores at
//  +0x0/+0x4/+0x8, the byte clears at +0xC/+0x1C/+0x24 and the
//  &= ~0x63400 | 0x1CB00 fixups on the +0xC/+0x1C vector words -- the same
//  init @8BC5E0 performs).  On primary-pool failure it retries from the
//  DEFAULT pool (allocator @A3AFC0, see FragmentAsset precedent) and
//  tail-jumps to that same @8BC5E0 init; returns null when both fail or
//  while released.  Port form: pool Allocate_A + placement construction
//  (native sizeof(CachedProbe) is 0x30; the port struct's own size is
//  used).  NOTE: ClearCache_Impl currently `delete`s CachedProbes -- if
//  this pool allocation is spliced in, that site must switch to the
//  destructor + ReleaseMemory pairing used by _8B60D0 below.
CollisionProbe::CachedProbe* CollisionProbe::_8B5FB0()
{
	CachedProbes++;

	if (MemoryManager::Released)
		return nullptr;

	CachedProbe* probe = (CachedProbe*)MemoryManager::AllocatorsList[COLLISION_CACHE_ENTRIES]->Allocate_A(sizeof(CachedProbe), __FILE__, __LINE__);
	if (probe)
	{
		new (probe) CachedProbe();
		return probe;
	}

	if (MemoryManager::Released)
		return nullptr;

	probe = (CachedProbe*)MemoryManager::AllocatorsList[DEFAULT]->Allocate_A(sizeof(CachedProbe), __FILE__, __LINE__);
	if (probe)
		new (probe) CachedProbe();	//  native tail-jmps to the @8BC5E0 init here

	return probe;
}

//  @8B60D0 (body 0x8B60D0-0x8B6123, no ECX -- free/static in this TU; in
//  GOG this is the plaintext body at the old dump's SecuROM thunk slot
//  [0x12AF2B0]): releases ONE CachedProbe on the Update_Impl reject path
//  (and when stale cache entries are dropped).  Decrements the live
//  counter (@A3DE48) even for a null probe, then, for a live probe,
//  frees each vector buffer through @477CB0 when its allocation-flag word
//  carries bit 0x100 (native +0x10 buffer gated by +0x1C, native +0x0
//  buffer gated by +0xC -- the two std::vector lists), and finally
//  releases the block itself via @4778D0(probe, 0, 0).  Port form:
//  vector destruction stands in for the two @477CB0 buffer frees, and
//  ReleaseMemory (the @4778D0 model, as in FragmentAsset::~FragmentAsset)
//  for the block release -- paired with the pool allocation in _8B5FB0.
void CollisionProbe::_8B60D0(CachedProbe* probe)
{
	CachedProbes--;

	if (!probe)
		return;

	ReleaseNativeList(probe->m_PairList);
	ReleaseNativeList(probe->m_HullList);
	probe->~CachedProbe();
	MemoryManager::ReleaseMemory(probe, false);
}

uint32_t* _8BC5C0(uint32_t* const listHeader)
{
	//  Purpose: untag every word of a native list block's element
	//  array in place (word &= ~3, stripping the low-2-bit bucket
	//  tags the quad-tree collectors OR into entry words), and
	//  return the array base. Runs on the GetClosestNode_Impl
	//  (@8B8720) path over a probe's hull-index array before the
	//  hull walk dereferences the entries. listHeader is the
	//  8-byte block head: [0] = word array base, [1] = count.
	//  @8BC5C0 (stub @8BC5C0-0x8BC5CB jumps to body @8BC5D0;
	//  extent 0x8BC5C0-0x8BC5DB, ret $8 — see header note).
	uint32_t* const words = (uint32_t*)(uintptr_t)listHeader[0];
	const int count = (int)listHeader[1];

	for (int i = 0; i < count; ++i)
		words[i] &= ~3u;

	return words;
}

uint32_t* _8BC5E0(uint32_t* const cachedProbe)
{
	//  Purpose: initialise a freshly allocated raw CachedProbe
	//  block (0x30 bytes) before it joins a CollisionProbe's
	//  cached-probe list: both embedded native list blocks
	//  ({buffer, ?, ?, flags} at +0x00 and +0x10) are zeroed and
	//  their flags words are reset to (old & 0xFFF9CBFF) | 0x1CB00
	//  (low byte cleared first — the allocated/list flags pattern),
	//  and the valid byte at +0x24 is cleared. The word at +0x20
	//  and the next pointer slot at +0x28 are deliberately left
	//  untouched natively. Called only from the CachedProbe
	//  allocator _8B5FB0 (tail-jmp @8B6042 after the 0x30 alloc);
	//  returns the block in EAX. @8BC5E0 (extent 0x8BC5E0-0x8BC622).
	uint8_t* const bytes = (uint8_t*)cachedProbe;

	cachedProbe[0] = 0;
	cachedProbe[1] = 0;
	cachedProbe[2] = 0;
	bytes[0x0C] = 0;
	cachedProbe[3] = (cachedProbe[3] & 0xfff9cbffu) | 0x1cb00u;

	cachedProbe[4] = 0;
	cachedProbe[5] = 0;
	cachedProbe[6] = 0;
	bytes[0x1C] = 0;
	cachedProbe[7] = (cachedProbe[7] & 0xfff9cbffu) | 0x1cb00u;

	bytes[0x24] = 0;

	return cachedProbe;
}

void _8BD820(uint32_t* const descriptor)
{
	//  Purpose: shrink a native list block's storage to its
	//  requested count — when the requested count (+0x08) is
	//  below the current count (+0x0C) and the block is marked
	//  allocated (flags +0x10 bit 8), the count is cut to the
	//  request and the backing pool is reallocated through
	//  _488060 (allocator id = (flags >> 11) & 0xFF, size =
	//  requested * 4, native tracking line 0x8B). If the
	//  reallocated block's first element is empty (second word
	//  zero), the block is flagged exhausted (flags |= 0x400)
	//  and both counts are zeroed. Runs at the end of
	//  CollisionProbe::ClearCache_Impl (@8B6130) on the probe's
	//  two native node-list descriptors (native +0x90/+0xD4,
	//  requested already zeroed by the caller), releasing their
	//  collision-query node storage. @8BD820 (0x8BD820-0x8BD882).
	const int requested = (int)descriptor[2];
	const int count = (int)descriptor[3];

	if (requested >= count)
		return;

	if ((descriptor[4] & 0x100u) == 0)
		return;

	descriptor[3] = (uint32_t)requested;
	_488060(descriptor, (int)((descriptor[4] >> 0xb) & 0xffu), nullptr, 0x8b, requested << 2);
	//  Native then copies result[1]/result[0] back over
	//  descriptor[1]/descriptor[0]; _488060 returns the
	//  descriptor itself, so those stores are self-assigns.

	if (requested == 0)
		return;

	const uint32_t* const buffer = (const uint32_t*)(uintptr_t)descriptor[1];
	if (buffer[1] != 0)
		return;

	descriptor[4] |= 0x400u;
	descriptor[3] = 0;
	descriptor[2] = 0;
}

//  Snippet for CollisionProbe.cpp (hull-test workspace helpers). VA order.
//  Main agent: splice into CollisionProbe.cpp, add #include "Probes.h".
//  Assumed declarations to add:
//    extern uint8_t* _A3DE4C;  // @A3DE4C shared hull-test workspace ptr:
//      points[12] @+0x00 (slots 0-3 pointA, 4-7 pointB, 8-11 diff),
//      diffLenSq[4] @+0xD0, activeMask @+0xE0, baryWeights @+0x1E4,
//      faceValid[16] @+0x2E4, facePoints[16] @+0x334.
//    void _8BE3A0(int slotIndex);  // @8BE3A0, EDI=slot (other batch)
//    IProbe slot +0x0C (index 3): re-signaturize the Probes.h stub as
//      virtual Vector4f* stub4(Vector4f* out, const Vector4f* in);
//      (4th declared virtual incl. dtor; native slot3, thiscall ret 8.
//       Currently stubbed as `virtual void stub4() {}` - no args.)
//
//  Purpose: @8BDFB0 (range 0x8BDFB0-0x8BE233, no callees): tetrahedron
//  face test for the _8BEDC0 hull test when all four diff points exist.
//  For each face (P=diff[(i-2)&3], Q=diff[i&3], R=diff[(i-1)&3]) with the
//  remaining diff point cur=diff[i-3], forms n = (Q-P) x (R-P) negated
//  (component order as native) and tests (n.P) * (n.(cur-P)) >= 0; a hit
//  returns false at once. Returns true (AL=1) only if no face hits.
//  Runs from _8BE240 when the workspace mask is 0xF.
bool _8BDFB0()
{
	uint8_t* const ws = reinterpret_cast<uint8_t*>(_A3DE4C);
	const Vector4f* const diff = reinterpret_cast<const Vector4f*>(ws + 0x80);	//	slots 8-11

	for (int i = 3; i < 7; i++)
	{
		const Vector4f& p = diff[(i - 2) & 3];
		const Vector4f& q = diff[i & 3];
		const Vector4f& r = diff[(i - 1) & 3];
		const Vector4f& cur = diff[i - 3];

		const float e1x = q.x - p.x;
		const float e1y = q.y - p.y;
		const float e1z = q.z - p.z;
		const float e2x = r.x - p.x;
		const float e2y = r.y - p.y;
		const float e2z = r.z - p.z;

		const float nx = (e1z * e2y) - (e1y * e2z);
		const float ny = (e2z * e1x) - (e1z * e2x);
		const float nz = (e1y * e2x) - (e1x * e2y);

		const float a = ((p.z * nz) + (p.y * ny)) + (nx * p.x);
		const float b = ((nz * (cur.z - p.z)) + (ny * (cur.y - p.y))) + (nx * (cur.x - p.x));
		if (0.0f <= a * b)
			return false;
	}

	return true;
}

//  Purpose: @8BE240 (true extent 0x8BE240-0x8BE39F; re-dumped past the
//  capped slice and the pseudo gap at 0x8BE25D-0x8BE25F (alignment nop),
//  next function _8BE3A0 at 0x8BE3A0): picks the winning hull feature
//  for the _8BEDC0/_8BFB70 GJK-style iteration and writes its point to
//  *out (native EBX out-pointer). slotIndex is the preserved native ECX
//  register value (callers pass the current slot 0-3), used only as the
//  initial best-mask fallback. Single-bit mask: copies that diff point
//  and returns. Mask 0xF with _8BDFB0() true: returns untouched.
//  Otherwise scans candidate masks reverse (tables @9D08A0/@9D0860):
//  single-bit candidates always become bestMask (dist only updates on
//  improvement); multi-bit candidates become bestMask only when their
//  valid face point (@+0x334) is closer than the current best. On exit
//  copies facePoints[bestMask] to *out and stores bestMask to @+0xE0.
void _8BE240(Vector4f* out, int slotIndex)
{
	uint8_t* const ws = reinterpret_cast<uint8_t*>(_A3DE4C);
	const uint32_t mask = *reinterpret_cast<uint32_t*>(ws + 0xe0);

	static const int popcountTable[16] = { 0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4 };	//	@9D0860

	if (popcountTable[mask] == 1)
	{
		int bitIndex = 0;
		while (bitIndex < 31 && ((mask >> bitIndex) & 1) == 0)
			bitIndex++;
		*out = reinterpret_cast<const Vector4f*>(ws + 0x80)[bitIndex];	//	slots 8-11
		return;
	}

	if (mask == 0xf && _8BDFB0())
		return;

	static const uint32_t candidateMasks[14] = { 14, 13, 11, 7, 12, 10, 9, 6, 5, 3, 8, 4, 2, 1 };	//	@9D08A0
	float bestDistSq = 1e28f;	//	@9D08D8
	uint32_t bestMask = static_cast<uint32_t>(slotIndex);

	for (int ti = 13; ti >= 0; ti--)
	{
		const uint32_t cand = candidateMasks[ti];
		if ((mask & cand) != cand)
			continue;

		if (ti < 10)	//	edi < 0x9D08C8: multi-bit candidates
		{
			if (ws[0x2e4 + cand] == 0)	//	faceValid[cand]
				continue;
			const Vector4f& fp = reinterpret_cast<const Vector4f*>(ws + 0x334)[cand];
			const float distSq = ((fp.x * fp.x) + (fp.y * fp.y)) + (fp.z * fp.z);
			if (bestDistSq <= distSq)
				continue;
			bestDistSq = distSq;
			bestMask = cand;
		}
		else	//	single-bit candidates 8,4,2,1
		{
			int bitIndex = 0;
			while (bitIndex < 31 && ((cand >> bitIndex) & 1) == 0)
				bitIndex++;
			const float distSq = reinterpret_cast<const float*>(ws + 0xd0)[bitIndex];
			bestMask = cand;
			if (distSq < bestDistSq)
				bestDistSq = distSq;
		}
	}

	*out = reinterpret_cast<const Vector4f*>(ws + 0x334)[bestMask];
	*reinterpret_cast<uint32_t*>(ws + 0xe0) = bestMask;
}

//  Purpose: @8BEDC0 (entry hotpatch body @8BEDC6, range
//  0x8BEDC0-0x8BF663; 5 cdecl stack args, caller cleans 0x14): iterative
//  hull-vs-hull collision test between the two IProbe hulls referenced by
//  record->m_SurfaceA/B (+0x3C/+0x40). Each iteration transforms the
//  negated search point (record->m_Normal, w carried throughout) by
//  matAIn into probe A's local space and takes its support point via
//  IProbe vtable slot +0x0C, transforms that back by matAOut, repeats
//  with the positive search point / matBIn / matBOut for probe B, stores
//  pair A/B and diff=A-B into workspace slots i/i+4/i+8, runs _8BE3A0
//  (registers the simplex faces) and _8BE240 (winning feature), and
//  narrows the search direction to the normalized winning point until
//  separation, full mask 0xF, convergence (bestDist-maxSep < 0.01), a
//  vanishing step (<1e-16) or 50 iterations. Sets record->m_Flags
//  (+0x34) and returns it. Matrices are 4x4 float arrays (row-strided
//  as indexed below: out_i = m[i]*x + m[4+i]*y + m[8+i]*z + m[12+i]).
bool _8BEDC0(ProbeContactRecord* record, const float* matAOut, const float* matAIn, const float* matBOut, const float* matBIn)
{
	uint8_t* const ws = reinterpret_cast<uint8_t*>(_A3DE4C);
	*reinterpret_cast<uint32_t*>(ws + 0xe0) = 0;
	record->m_Flags = 0;
	record->m_ContactPoint = BuiltinType::ZeroVector;
	record->m_PeerContactPoint = BuiltinType::ZeroVector;

	IProbe* const probeA = reinterpret_cast<IProbe*>(record->m_SurfaceA);
	IProbe* const probeB = reinterpret_cast<IProbe*>(record->m_SurfaceB);

	Vector4f search = record->m_Normal;
	float maxSep = 0.0f;
	float bestDist = 1e28f;	//	@9D08D8
	int iterCount = 0;

	for (;;)
	{
		iterCount++;
		const float negX = -search.x;
		const float negY = -search.y;
		const float negZ = -search.z;

		Vector4f inA;
		inA.x = ((matAIn[0] * negX) + (matAIn[8] * negZ)) + (negY * matAIn[4]) + matAIn[12];
		inA.y = ((matAIn[5] * negY) + (matAIn[9] * negZ)) + (negX * matAIn[1]) + matAIn[13];
		inA.z = ((matAIn[10] * negZ) + (matAIn[2] * negX)) + (negY * matAIn[6]) + matAIn[14];
		inA.a = search.a;
		Vector4f supportAStorage;
		Vector4f* const supportA = probeA->stub4(&supportAStorage, &inA);

		Vector4f pointA;
		pointA.x = ((matAOut[0] * supportA->x) + (matAOut[4] * supportA->y)) + (matAOut[8] * supportA->z) + matAOut[12];
		pointA.y = ((matAOut[5] * supportA->y) + (supportA->z * matAOut[9])) + (matAOut[1] * supportA->x) + matAOut[13];
		pointA.z = ((matAOut[2] * supportA->x) + (matAOut[6] * supportA->y)) + (matAOut[10] * supportA->z) + matAOut[14];
		pointA.a = supportA->a;

		Vector4f inB;
		inB.x = ((matBIn[4] * search.y) + (matBIn[8] * search.z)) + (matBIn[0] * search.x) + matBIn[12];
		inB.y = ((matBIn[1] * search.x) + (matBIn[5] * search.y)) + (matBIn[9] * search.z) + matBIn[13];
		inB.z = ((matBIn[2] * search.x) + (matBIn[10] * search.z)) + (matBIn[6] * search.y) + matBIn[14];
		inB.a = search.a;
		Vector4f supportBStorage;
		Vector4f* const supportB = probeB->stub4(&supportBStorage, &inB);

		Vector4f pointB;
		pointB.x = ((matBOut[0] * supportB->x) + (supportB->y * matBOut[4])) + (supportB->z * matBOut[8]) + matBOut[12];
		pointB.y = ((supportB->z * matBOut[9]) + (supportB->x * matBOut[1])) + (matBOut[5] * supportB->y) + matBOut[13];
		pointB.z = ((matBOut[2] * supportB->x) + (matBOut[6] * supportB->y)) + (matBOut[10] * supportB->z) + matBOut[14];
		pointB.a = supportB->a;

		Vector4f diff;
		diff.x = pointA.x - pointB.x;
		diff.y = pointA.y - pointB.y;
		diff.z = pointA.z - pointB.z;
		diff.a = supportA->a;

		const float sep = ((diff.z * negZ) + (diff.y * negY)) + (diff.x * negX);
		if (sep < -0.01f)	//	@9BE948
			return record->m_Flags != 0;
		const float sepNeg = -sep;
		if (maxSep <= sepNeg)
			maxSep = sepNeg;

		int slot = 0;
		{
			const uint32_t mask = *reinterpret_cast<uint32_t*>(ws + 0xe0);
			while (slot < 4 && (mask & (1u << slot)) != 0)
				slot++;
			if (slot >= 4)
				slot = 0;
		}

		Vector4f* const points = reinterpret_cast<Vector4f*>(ws);
		points[slot] = pointA;
		points[slot + 4] = pointB;
		points[slot + 8] = diff;
		reinterpret_cast<float*>(ws + 0xd0)[slot] = ((diff.z * diff.z) + (diff.y * diff.y)) + (diff.x * diff.x);

		_8BE3A0(slot);
		*reinterpret_cast<uint32_t*>(ws + 0xe0) |= (1u << slot);

		Vector4f bestPoint;
		_8BE240(&bestPoint, slot);
		if (*reinterpret_cast<uint32_t*>(ws + 0xe0) == 0xf)
		{
			record->m_Flags = 1;
			return true;
		}

		const float len = sqrtf(((bestPoint.z * bestPoint.z) + (bestPoint.y * bestPoint.y)) + (bestPoint.x * bestPoint.x));
		if (len <= bestDist)
			bestDist = len;
		if (bestDist - maxSep < 0.01f)	//	@9B342C
		{
			if (bestDist < 0.01f)
				record->m_Flags = 1;
			return record->m_Flags != 0;
		}

		const float invLen = 1.0f / len;
		const float normX = bestPoint.x * invLen;
		const float normY = bestPoint.y * invLen;
		const float normZ = bestPoint.z * invLen;

		const float stepX = search.x - normX;
		const float stepY = search.y - normY;
		const float stepZ = search.z - normZ;
		const float stepLenSq = ((stepZ * stepZ) + (stepY * stepY)) + (stepX * stepX);
		if (stepLenSq < 1e-16f)	//	@9D08F8
			return record->m_Flags != 0;

		if (iterCount > 0x32)
		{
			LogDump::LogA("Interrupting isColliding()\n");
			return record->m_Flags != 0;
		}

		search.x = normX;
		search.y = normY;
		search.z = normZ;
	}
}

//  Purpose: @8BF670 (range 0x8BF670-0x8BFB6F, no callees): reconstructs
//  the closest hull points on probe A (workspace slots 0-3) and probe B
//  (slots 4-7) from the winning face's barycentric weights. Native
//  register convention: EAX=outB, ECX=outA, ESI=weights, returns EAX.
//  Both outputs start at the zero vector (@9B7084) and accumulate, for
//  each set bit i of the workspace mask @+0xE0, weights[i] * point_i.xyz
//  (w is never accumulated and stays 0). Callers pass weights =
//  workspace + 0x1E4 + (mask << 4).
Vector4f* _8BF670(Vector4f* outB, Vector4f* outA, const Vector4f* weights)
{
	uint8_t* const ws = reinterpret_cast<uint8_t*>(_A3DE4C);
	const uint32_t mask = *reinterpret_cast<uint32_t*>(ws + 0xe0);

	*outB = BuiltinType::ZeroVector;
	*outA = *outB;

	const Vector4f* const aPoints = reinterpret_cast<const Vector4f*>(ws);
	const Vector4f* const bPoints = aPoints + 4;
	const float* const w = reinterpret_cast<const float*>(weights);

	if ((mask & 1) != 0)
	{
		outA->x = outA->x + w[0] * aPoints[0].x;
		outA->y = outA->y + w[0] * aPoints[0].y;
		outA->z = outA->z + w[0] * aPoints[0].z;
		outB->x = outB->x + w[0] * bPoints[0].x;
		outB->y = outB->y + w[0] * bPoints[0].y;
		outB->z = outB->z + w[0] * bPoints[0].z;
	}
	if ((mask & 2) != 0)
	{
		outA->x = outA->x + w[1] * aPoints[1].x;
		outA->y = outA->y + w[1] * aPoints[1].y;
		outA->z = outA->z + w[1] * aPoints[1].z;
		outB->x = outB->x + w[1] * bPoints[1].x;
		outB->y = outB->y + w[1] * bPoints[1].y;
		outB->z = outB->z + w[1] * bPoints[1].z;
	}
	if ((mask & 4) != 0)
	{
		outA->x = outA->x + w[2] * aPoints[2].x;
		outA->y = outA->y + w[2] * aPoints[2].y;
		outA->z = outA->z + w[2] * aPoints[2].z;
		outB->x = outB->x + w[2] * bPoints[2].x;
		outB->y = outB->y + w[2] * bPoints[2].y;
		outB->z = outB->z + w[2] * bPoints[2].z;
	}
	if ((mask & 8) != 0)
	{
		outA->x = outA->x + w[3] * aPoints[3].x;
		outA->y = outA->y + w[3] * aPoints[3].y;
		outA->z = outA->z + w[3] * aPoints[3].z;
		outB->x = outB->x + w[3] * bPoints[3].x;
		outB->y = outB->y + w[3] * bPoints[3].y;
		outB->z = outB->z + w[3] * bPoints[3].z;
	}

	return outB;
}


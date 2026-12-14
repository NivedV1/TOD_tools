#include "AuxQuadTree.h"
#include "CollisionList.h"
#include "Camera.h"
#include "Node.h"
#include "Scene.h"
#include "QuadTree.h"
#include "ModelAsset.h"
#include "ScriptDatabase.h"
#include <cmath>
#include <cstddef>
#include <cstring>
#include <unordered_set>

namespace
{
    //  ProbeContactRecord and CollisionVolumeInfo now live in AuxQuadTree.h
    //  (shared with the contact-record pool below); only the ProbeContactNode
    //  offsets are asserted here.
    static_assert(offsetof(ProbeContactNode, _f0) == 0x00, "probe contact tree layout");
    static_assert(offsetof(ProbeContactNode, _f8) == 0x08, "probe contact tree layout");
    static_assert(offsetof(ProbeContactNode, _fC) == 0x0c, "probe contact tree layout");
    static_assert(offsetof(ProbeContactNode, _f10) == 0x10, "probe contact tree layout");

    //  Port-side live registry: aux quad nodes are freed in node-destroy
    //  order, which is not spatial-parent-first; teardown walks (dtor
    //  unlink, _8A3320 refresh, GetForNode) must never dereference a
    //  freed parent/sibling. Native maintains equivalent invariants
    //  through its destroy order.
    std::unordered_set<AuxQuadTree*> LiveQuadNodes;
    bool IsLiveQuad(const AuxQuadTree* node)
    {
        return node && LiveQuadNodes.count(const_cast<AuxQuadTree*>(node)) != 0;
    }

    //  Native @8A1210 tests the 8-bit contact-type mask against m_ContactFilter.
    uint8_t ContactTypeMask(const CollisionVolumeInfo* surface)
    {
        if (!surface)
            return 0;

        const uint32_t type = surface->m_TypeMask;
        return (uint8_t)((((type >> 23) & 0xf) << 4) | ((type >> 10) & 0xf));
    }

    //  Native family test used by @8A0CA0/@8A0F40/@8A1210: is `node` this quad tree or
    //  one of its ancestors before any collision-owning quad tree?
    bool IsInQuadTreeChain(const AuxQuadTree* self, const AuxQuadTree* node)
    {
        if (node == self)
            return true;

        if (!self->m_Owner->m_Collision)
            return false;

        for (const AuxQuadTree* n = node; n; n = n->field_4)
        {
            if (n == self)
                return true;

            if (n->m_Owner->m_Collision)
                return false;
        }

        return false;
    }

    //  Nearest quad tree of a node, or of its first ancestor that has one.
    AuxQuadTree* FindQuadTreeForNode(Node* node)
    {
        for (Node* n = node; n; n = n->m_Parent)
            if (n->m_QuadTree)
                return n->m_QuadTree;

        return nullptr;
    }

    //  Record-level family test: is the quad tree of the record's m_NodeA related to us?
    bool IsRecordRelated(const AuxQuadTree* self, const ProbeContactRecord* record)
    {
        AuxQuadTree* quadTree = FindQuadTreeForNode(record->m_NodeA);
        return quadTree && IsInQuadTreeChain(self, quadTree);
    }

    //  Shared record finder @8A1210: returns the index-th record (of this contact tree)
    //  whose type mask passes m_ContactFilter.
    const ProbeContactRecord* FindProbeContactRecord(const AuxQuadTree* self, const int index)
    {
        const ProbeContactNode* tree = (const ProbeContactNode*)self->m_ContactNode;
        const uint8_t filter = (uint8_t)self->m_ContactFilter;
        int found = 0;

        while (tree)
        {
            for (const ProbeContactRecord* record = (const ProbeContactRecord*)tree->_f10; record; record = record->m_Next)
            {
                if (!record->m_Flags)
                    continue;

                const bool related = IsRecordRelated(self, record);
                const CollisionVolumeInfo* surface = related
                    ? (const CollisionVolumeInfo*)record->m_SurfaceB
                    : (const CollisionVolumeInfo*)record->m_SurfaceA;

                if (ContactTypeMask(surface) & filter)
                {
                    if (found == index)
                        return record;

                    ++found;
                }
            }

            //  Native descends to FirstSibling unless the current tree node's owner is us.
            const bool ownerIsSelf = ((const AuxQuadTree*)tree->_f0) == self;
            tree = ownerIsSelf ? tree->_f8 : tree->_fC;
        }

        return nullptr;
    }

    //  REA: 0x4086A0 -- sphere-vs-frustum-planes test (ECX = planes base,
    //  Vector4f[5]). Returns inside-frustum in bit0 of the native result; the
    //  plane cursor is updated in place: only the cursor plane is tested when
    //  checkAllPlanes is set (cursor then advances, wrapping 4 -> 0), otherwise
    //  planes 0..4 are all tested (cursor ends at 0, or at the failing plane).
    //  A plane fails the sphere when radius <= distance && distance != radius.
    bool TestSphereFrustum4086A0(const Vector4f* planes, const Vector4f& sphere, int& planeIndex, const bool checkAllPlanes)
    {
        const auto planeDistance = [&planes, &sphere](const int idx)
        {
            const Vector4f& plane = planes[idx];
            return plane.x * sphere.x + plane.y * sphere.y + plane.z * sphere.z + plane.a;
        };
        const auto outside = [&sphere](const float distance)
        {
            return sphere.a <= distance && distance != sphere.a;
        };

        if (planeIndex > 4)
            planeIndex = 0; //  native trusts the stored cursor (0..4 by construction)

        if (outside(planeDistance(planeIndex)))
            return false;

        if (!checkAllPlanes)
        {
            planeIndex = 0;
            do
            {
                if (outside(planeDistance(planeIndex)))
                    return false;
                ++planeIndex;
            } while (planeIndex < 5);
        }

        if (planeIndex < 4)
        {
            ++planeIndex;
            return true;
        }

        planeIndex = 0;
        return true;
    }

    //  REA: 0x89FAE0 (QuadTreeNode::SetLodLevel; AuxQuadTree and QuadTreeNode
    //  share the identical 88-byte layout, and the native @8A0B80/@8A131C bodies
    //  call it with an AuxQuadTree this). Mirrors the ported QuadTreeNode body;
    //  the Vector4f argument is not read there (m_LodDistance drives the result).
    uint8_t ApplySetLodLevel89FAE0(AuxQuadTree* self, const uint32_t factor)
    {
        //  Signed 32-bit arithmetic throughout: native @89FAE0 uses
        //  imul + signed compares, so for near-camera models
        //  (distance < MinFadeDist) the fade product is negative and
        //  the factor term compares greater (fade gate passes). The
        //  previous uint32_t math wrapped that case huge-positive
        //  and forced LOD 6 on every near model.
        const double lodDistanceSqrt = sqrt((double)((uint32_t)self->m_LodDistance));
        const int32_t lodThresholdAdjusted = (int32_t)((uint32_t)lodDistanceSqrt * 64u * (uint8_t)self->m_LodThreshold);
        const int32_t lodFactorAdjusted = (int32_t)(float)((float)(factor << 12) * Script::LodFactor);

        uint8_t lod = 0;
        if (lodFactorAdjusted < lodThresholdAdjusted)
        {
            lod = 1;
            if (lodFactorAdjusted < (lodThresholdAdjusted / 4))
                lod = 2;
        }
        self->m_Lod = (char)lod;

        const int32_t lodFadeAdjusted = (int32_t)(64u * ((unsigned)self->m_FadeThreshold & 127) *
            (uint32_t)((int32_t)lodDistanceSqrt - (int32_t)Script::MinFadeDist));
        const int32_t lodFadeFactorAdjusted = (int32_t)(float)((float)(factor << 11) * Script::LodFactor);
        const int32_t lodFadeThresholdAdjusted = lodFadeAdjusted - (lodFadeAdjusted >> (2 - (unsigned)self->m_SlowFade));

        self->m_LodFade = -1;
        if (lodFadeFactorAdjusted < lodFadeAdjusted)
        {
            if (lodFadeFactorAdjusted >= lodFadeThresholdAdjusted)
            {
                self->m_LodFade = (char)((1.0 - (double)(lodFadeAdjusted - lodFadeFactorAdjusted) / (double)(lodFadeAdjusted - lodFadeThresholdAdjusted)) * 255.0);
                return lod;
            }

            self->m_LodFade = 0;
            self->m_Lod = 6;
            lod = 6;
        }

        return lod;
    }
}

AuxQuadTree::AuxQuadTree(Node* owner)
{
    MESSAGE_CLASS_CREATED(AuxQuadTree);

    m_Bounds = { 0, 0, 0, 1 };
    m_LodFade = -1;
    m_ContactFilter = -1;
    m_Owner = owner;
    field_4 = nullptr;
    m_FirstSibling = nullptr;
    m_NextSibling = nullptr;
    field_38 = nullptr;
    m_LodThreshold = 60;
    m_FadeThreshold = 11;
    m_TraverseDistance = 50;
    m_LodDistance = 0;
    m_Lod = false;
    m_ContactNode = nullptr;
    m_UserType = 0x10'000'000;
    _7 = true;
    _3 = true;
    field_30 = 0;
    field_18 = 0;
    field_20 = nullptr;
    field_24 = nullptr;
    field_28 = nullptr;
    LiveQuadNodes.insert(this);
    field_2C = nullptr;

    //  Port deviation: the native ctor @89F430 does not seed the contact
    //  pools.  Natively the seeder @8610F0 is reached only from the grow-check
    //  slice @951049 (inside the VM-dispatched @950FF0, entered through the
    //  @8610E0/@950FE6 SecuROM thunks), gated on the pool descriptor's packed
    //  counts -- runtime state with no static initializer in the image (the
    //  @A12650/@A3DFA0 descriptor words are zero in .data).  Until the Resolve
    //  bodies are ported, seeding here, once on first construction and with
    //  port-chosen default counts, is the closest in-repo site that keeps
    //  PopContactRecord @8C5F00 (which faults on an empty list natively) from
    //  crashing on a future Resolve port.  The guard mirrors the native
    //  grow-check: the seeder is not re-run on later constructions.
    if (!ContactRecordPoolBase && !DeadContactNodePoolBase)
        SeedContactRecordPool_8610F0(512, 1024);
}

AuxQuadTree::~AuxQuadTree()
{
    LiveQuadNodes.erase(this);
    //  Detach from the parent's child list; the native body is reached through a
    //  SecuROM thunk at @8A2470, but the list-maintenance code is QuadTreeNode::UpdateSiblings
    //  @89F540, which is exactly this walk over Parent (0x4), FirstSibling (0xc) and
    //  NextSibling (0x8).
    if (field_4 && IsLiveQuad(field_4))
    {
        if (field_4->m_FirstSibling == this)
        {
            field_4->m_FirstSibling = m_NextSibling;
            field_4 = nullptr;
        }
        else
        {
            AuxQuadTree* firstSibling = field_4->m_FirstSibling;
            AuxQuadTree* nextSibling = firstSibling ? firstSibling->m_NextSibling : nullptr;
            while (nextSibling)
            {
                if (nextSibling == this)
                {
                    firstSibling->m_NextSibling = nextSibling->m_NextSibling;
                    field_4 = nullptr;
                    break;
                }

                firstSibling = nextSibling;
                nextSibling = nextSibling->m_NextSibling;
            }
        }
    }

    m_NextSibling = nullptr;
    MESSAGE_CLASS_DESTROYED(AuxQuadTree);
}

void AuxQuadTree::CalculateLodForAllChildren()
{
    UpdateLodDistance();

    for (auto child = m_FirstSibling; child; child = child->m_NextSibling)
        child->CalculateLodForAllChildren();
}

void AuxQuadTree::UpdateLodDistance()
{
    AuxQuadTree* n = this;

    while (n && IsLiveQuad(n) && (!n->m_Owner || !n->m_Owner->m_Collision))
    {
        n = n->field_4;
        if (!n)
            break;
    }

    // A tree with no collision-owning ancestor is a root for LOD purposes.
    // The native path takes the root calculation when field_4 is null; do not
    // recurse through a null ancestor here.
    if (!n || n == this)
    {
        field_4D = field_4D & 0xF8 | 8;
        m_Lod = false;
        m_LodFade = -1;
        m_LodDistance = (int)((m_Bounds.z - Camera::ActiveCameraPosition.z) * (m_Bounds.z - Camera::ActiveCameraPosition.z) +
            (m_Bounds.y - Camera::ActiveCameraPosition.y) * (m_Bounds.y - Camera::ActiveCameraPosition.y) +
            (m_Bounds.x - Camera::ActiveCameraPosition.x) * (m_Bounds.x - Camera::ActiveCameraPosition.x));
        SetLodLevel(Camera::ActiveCameraPosition);
    }
    else
    {
        n->UpdateLodDistance();
        m_LodDistance = (int)((m_Bounds.z - Camera::ActiveCameraPosition.z) * (m_Bounds.z - Camera::ActiveCameraPosition.z) +
            (m_Bounds.y - Camera::ActiveCameraPosition.y) * (m_Bounds.y - Camera::ActiveCameraPosition.y) +
            (m_Bounds.x - Camera::ActiveCameraPosition.x) * (m_Bounds.x - Camera::ActiveCameraPosition.x));
        m_Lod = n->m_Lod;
    }
}

void AuxQuadTree::_8A3810(void* ptr)
{
    //  @8A3810: native stores the passed collision/contact list in field_38, then refreshes.
    field_38 = (int*)ptr;
    Refresh();
}

void AuxQuadTree::_8A6000(AuxQuadTree* qdtree)
{
    //  @8A6000 is a SecuROM slot thunk (jmp [0x12B04DC] = 0x1312070,
    //  .securom CB86D0 VM; no plaintext body). Runtime capture
    //  2026-12-12 (dbg_tod5, TOD_unpacked.exe, 4854 hits): the sole
    //  caller chain (Node::SetAndUpdateChildrenAuxQuadTree @88D1E0)
    //  always passes qdtree == nullptr, and entry->return object
    //  snapshots show exactly two writes for that case:
    //  m_Bounds.a 1.0f -> 10000.0f and m_UserType bit31 set / bit28
    //  cleared (0x18000000 -> 0x88000000). A non-null qdtree path was
    //  never observed; only the captured null path is reproduced.
    (void)qdtree;
    m_Bounds.a = 10000.0f;
    m_UserType = (int)((uint32_t)m_UserType & ~0x10000000u | 0x80000000u);
}

void AuxQuadTree::Refresh()
{
    //  @8A2EE0 -- decides scene-list membership. Field map: m_Owner (0), field_4 (4) = parent,
    //  m_NextSibling (8), m_FirstSibling (0xc), m_UserType (0x1c), m_Bounds (0x40), field_4D (0x50).
    //  The spatial-culling helpers (insert/update/remove-from-tree) are not ported; an eligible
    //  node reaches the membership block regardless. The Scene list-REMOVE path is also not
    //  ported, so a node that becomes ineligible after being added is not removed here.
    CopyOwnerBounds();

    const float radius = m_Bounds.a;

    //  Walk self -> parents: if any ANCESTOR (not self) owns a collision volume, not eligible.
    bool ancestorHasCollision = false;
    for (AuxQuadTree* p = this; p; p = p->field_4)
    {
        if (p->m_Owner->m_Collision != nullptr)
        {
            if (p != this)
                ancestorHasCollision = true;
            break;
        }
    }

    bool eligible;
    if (ancestorHasCollision)
    {
        eligible = false;
    }
    else
    {
        //  Owner flags: bit0 (disable) and bit16 both clear. The native cutscene sub-term reads
        //  a constant zero in the shipped image, so it is always satisfied.
        const unsigned f = m_Owner->m_Flags.m_Flags;
        eligible = (((f >> 0x10) | f) & 1) == 0;
    }

    const QuadTree* target = (field_4D & 0x40) ? Scene::AuxQuadTree : Scene::MainQuadTree;
    if (target == nullptr)
        eligible = false;

    //  LOD classification into m_UserType bits 28-31 (bit31 == radius >= 30).
    unsigned u = (unsigned)m_UserType & 0x0fffffffu;
    if (radius >= 1.0f)
    {
        if (radius >= 8.0f)
            u |= (radius >= 30.0f) ? 0x80000000u : 0x40000000u;
        else
            u |= 0x20000000u;
    }
    else
    {
        u |= 0x10000000u;
    }
    m_UserType = (int)u;

    //  Add iff eligible, radius >= 30 (bit31 set) and not already in the list (field_4D & 0x20).
    if (eligible && ((int)m_UserType < 0))
    {
        if ((field_4D & 0x20) == 0)
            Scene::SceneInstance->AddNodeToRenderLists(m_Owner);
        field_4D |= 0x20;
    }
    else
        field_4D &= (uint8_t)~0x20;

    for (AuxQuadTree* child = m_FirstSibling; child; child = child->m_NextSibling)
        child->Refresh();
}

void AuxQuadTree::SetLodLevel(const Vector4f& pos)
{
    //  REA: 0x8A0B80 (AuxQuadTree::SetLodLevel), 0x4086A0, 0x89FAE0.
    //  Assembly @8A0B80: bounds.a (this+0x4C) is compared against the float at
    //  @9B4C64 (10000.0); at/above it, m_LodFade=-1 and m_Lod=0. Below, the
    //  planes are [[SceneInstance+0x6C]+0x50] (the active camera's CameraMatrix,
    //  [Scene+0x6C] is m_ActiveCamera), the plane cursor starts at field_4D&7
    //  and the check-all argument is (field_4D>>3)&1. After the call,
    //  field_4D = (old & 0xF0) | (result&1)<<3 | (cursor&7); bit3 clear means
    //  m_LodFade=-1, m_Lod=7, otherwise @89FAE0 runs with
    //  (int)(bounds.a * 4.0f [@9B355C] + 1.0f [@9B33EC]).
    (void)pos; //  native forwards it to @89FAE0, which does not read it.

    if (m_Bounds.a >= 10000.f)
    {
        m_LodFade = -1;
        m_Lod = false;
        return;
    }

    Camera* const camera = Scene::SceneInstance ? Scene::SceneInstance->m_ActiveCamera : nullptr;
    if (!camera)
        return; //  native dereferences unconditionally; no camera is active yet

    int planeIndex = field_4D & 7;
    const bool visible = TestSphereFrustum4086A0(camera->m_CameraMatrix.m_Vec, m_Bounds, planeIndex, (field_4D >> 3) & 1);
    field_4D = (uint8_t)((field_4D & 0xF0) | (visible ? 8 : 0) | (planeIndex & 7));

    if (!visible)
    {
        m_LodFade = -1;
        m_Lod = 7;
        return;
    }

    ApplySetLodLevel89FAE0(this, (uint32_t)(int)(m_Bounds.a * 4.0f + 1.0f));
}

const uint8_t AuxQuadTree::_8A1310(const CameraMatrix* cammat, const int factor)
{
    //  REA: 0x8A1310. The entry is a hot-patch splice (mov eax,[esp+8];
    //  sub esp,0x10; jmp 0x47B79B, which compares eax against the slot at
    //  @12AEF6C and jumps back); the plaintext body is at @8A131C.
    //  Fade gate: factor >= [0x12AEF6C] (40000 in the dump image; the slot is
    //  SecuROM-filled at runtime) -> m_LodFade=-1, m_Lod=0, return 0.
    //  Otherwise an inlined @4086A0-style frustum test runs over the planes at
    //  cammat->m_Vec[1..5] (m_Vec[0] is the camera position in this layout,
    //  matching Node::_88C310), starting at plane (field_4D&7)+1. The stored
    //  cursor stays within 0..4 on every path below, so the +1 index is in
    //  range. The tail mirrors @8A0B80: bit3 clear -> fade out with m_Lod=7,
    //  else advance the cursor and call @89FAE0(this, cammat, factor).
    if (!cammat)
        return (uint8_t)m_Lod; //  native dereferences unconditionally

    if (factor >= 40000)
    {
        m_LodFade = -1;
        m_Lod = false;
        return 0;
    }

    const auto testPlane = [this, cammat](const int planeIndex)
    {
        const Vector4f& plane = cammat->m_Vec[planeIndex];
        return m_Bounds.a >= plane.x * m_Bounds.x + plane.y * m_Bounds.y + plane.z * m_Bounds.z + plane.a;
    };

    const bool firstVisible = testPlane(((field_4D & 7) + 1 <= 5) ? (field_4D & 7) + 1 : 5);

    if ((field_4D & 8) == 0 && firstVisible)
    {
        field_4D = (uint8_t)((field_4D & 0xF8) | 8);

        if ((field_4D & 7) < 5)
        {
            do
            {
                if (!testPlane(((field_4D & 7) + 1 <= 5) ? (field_4D & 7) + 1 : 5))
                {
                    field_4D &= (uint8_t)~8;
                    break;
                }

                field_4D = (uint8_t)((field_4D & 0xF8) | ((field_4D + 1) & 7));
            } while ((field_4D & 7) < 5);
        }
    }
    else
    {
        //  Native @8A1450: field_4D = (field_4D ^ (firstVisible<<3)) & 8 ^ field_4D.
        field_4D = (uint8_t)(((firstVisible ? 8 : 0) ^ field_4D) & 8 ^ field_4D);
    }

    if ((field_4D & 8) == 0)
    {
        m_LodFade = -1;
        m_Lod = 7;
        return 7;
    }

    const int planeCursor = field_4D & 7;
    field_4D = (uint8_t)((field_4D & 0xF8) | (planeCursor < 4 ? planeCursor + 1 : 0));

    return ApplySetLodLevel89FAE0(this, (uint32_t)factor);
}

void AuxQuadTree::CopyOwnerBounds()
{
    Vector4f bounds;
    Vector4f worldPos;
    m_Owner->GetBounds(bounds);
    m_Owner->ConvertToWorldSpace(worldPos, bounds);

    m_Bounds = worldPos;
}

void AuxQuadTree::SetIsUsed(const bool use)
{
    //  REA: 0x8A36A0 (AuxQuadTree::SetIsUsed). Observed: return when the Enabled
    //  bit (field_4D bit6) already matches; toggle it, and when the bit4 dirty
    //  flag is set, re-evaluate scene-list/render membership via Refresh().
    if (use == (bool)Enabled)
        return;

    Enabled = use;

    if (field_4D & 0x10)
        Refresh();
}

void AuxQuadTree::_8A3320()
{
    //  @8A3320.  The native body refreshes one aux-tree node and its whole sub-tree:
    //  it marks the owner's id dirty (OR 0x40 into the m_Id dword at Node+0x14),
    //  re-registers the collision volume with Scene::_894810, recomputes the bounds,
    //  updates the spatial quadtree (@8A6B20, ported in QuadTree.cpp) and finally
    //  re-quantizes the bounds into Node::NodesList.

    //  Native: OR byte [owner + 0x14], 0x40 (bit 6 of EntityId == _3 bit 3).
    //  Port-side guard: during teardown the owner may already be gone
    //  while its aux-tree node remains (observed SIGSEGV in
    //  Scene::Destroy via SetParent refresh).
    if (!IsLiveQuad(this) || !m_Owner)
        return;
    m_Owner->m_Id._3 |= 8;

    if (m_Owner->m_Collision && Scene::SceneInstance)
        Scene::SceneInstance->_894810((m_Owner->m_Collision->field_78 * 2) >> 17, 1);

    const Vector4f boundsBefore = m_Bounds;
    CopyOwnerBounds();

    //  Native @8A6B20 insert/update, gated on the owner id flag bit
    //  0x10 (EntityId bit 4 == _3 bit 1) and bounds actually changing
    //  (x/z compares); the DAT_00a3dc4d editor-bounds branch is not
    //  ported (its vcall expands bounds to +-1e9 under a debug global).
    if ((m_Owner->m_Id._3 & 2) && (boundsBefore.x != m_Bounds.x || boundsBefore.z != m_Bounds.z) && Scene::MainQuadTree)
    {
        const float radius = m_Bounds.a;
        Scene::MainQuadTree->InsertEntryChecked(this,
            {m_Bounds.x - radius, 0.f, m_Bounds.z - radius, 0.f},
            {m_Bounds.x + radius, 0.f, m_Bounds.z + radius, 0.f});
    }

    //  Quantize the bounds into the owner's packed scene-list entry.  Bounds are
    //  stored as fixed point (x/y/z truncated, radius rounded) with a 4.0 scale.
    const int sceneListIndex = m_Owner->m_GlobalIdInSceneList;
    if (sceneListIndex >= 0 && sceneListIndex < (int)Node::NodesList.size())
    {
        Node::PackedBoundsInfo& info = Node::NodesList[sceneListIndex];
        info.BoundX = (uint16_t)(int)(m_Bounds.x * 4.0f);
        info.BoundY = (uint16_t)(int)(m_Bounds.y * 4.0f);
        info.BoundZ = (uint16_t)(int)(m_Bounds.z * 4.0f);
        info.BoundA = (uint8_t)(int)(m_Bounds.a * 4.0f + 1.0f);
    }

    for (AuxQuadTree* child = m_FirstSibling; child; child = child->m_NextSibling)
        child->_8A3320();
}

//  Purpose: perpendicular-rejection helper (@40B6F0), used by the
//  @8B11E0 edge tests: out = -( (point-base) minus its projection
//  on (end-base) ), out.a copies point.a; a degenerate direction
//  (end == base) yields the zero vec4.
static void PerpendicularRejection40B6F0(Vector4f& out, const Vector4f& point, const Vector3f& base, const Vector3f& end)
{
    const float dx = end.x - base.x;
    const float dy = end.y - base.y;
    const float dz = end.z - base.z;
    const float len2 = dy * dy + dz * dz + dx * dx;
    if (len2 > 0.0f)
    {
        const float px = point.x - base.x;
        const float py = point.y - base.y;
        const float pz = point.z - base.z;
        const float invLen2 = 1.0f / len2;
        const float dot = (py * dy + pz * dz) + px * dx;
        out.x = -(px - dx * dot * invLen2);
        out.y = -(py - dy * dot * invLen2);
        out.z = -(pz - dz * dot * invLen2);
        out.a = point.a;
        return;
    }
    out.x = 0.0f;
    out.y = 0.0f;
    out.z = 0.0f;
    out.a = 0.0f;
}

//  Purpose: read one material-table dword for this collision surface
//  (@8AFBF0): untag the holder at +0x38; with a live holder table and
//  nonzero count word, *out = table[index], else the default surface
//  prop fields. Index resolution (@8B11E0) is the caller's job.
void CollisionVolumeInfo::GetMaterialPropField(const int index, int* out) const
{
    const uint32_t holder = m_MaterialHolder & ~3u;
    if (holder)
    {
        const uint32_t* const holderWords = (const uint32_t*)(uintptr_t)holder;
        if (holderWords[1] != 0)
        {
            const int* const table = (const int*)(uintptr_t)holderWords[0];
            *out = table[index];
            return;
        }
    }

    *out = ModelAsset::DefaultSurfacePropFields;
}

//  Purpose: resolve the surface index under a point (@8B11E0);
//  see the declaration in AuxQuadTree.h. Faithful port of the
//  TOD-GOG.exe body: packed LSB-first index reader, triangle-strip
//  fan walk with @40B6F0 edge tests (tolerance 0.0001) and a plane
//  tolerance of 0.01; the running strip index is returned on hit.
int CollisionVolumeInfo::FindSurfaceIndex(const Vector4f& point, Vector4f* outNormal) const
{
    const uint32_t* const stream =
        (const uint32_t*)(uintptr_t)(reinterpret_cast<uintptr_t>(m_IndexStream) & ~3u);
    if (!stream)
        return -1;

    const Vector3f* const vertices =
        (const Vector3f*)(uintptr_t)(reinterpret_cast<uintptr_t>(m_Vertices) & ~3u);
    if (!vertices)
        return -1;

    const uint32_t flags = m_TriangleFlags;
    const int width = (int)((flags >> 16) & 0xf);
    const int sentinel = (width >= 32) ? -1 : (1 << width) - 1;
    const int indexCount = (int)(flags >> 0x14);

    if ((flags & 0xfff00000u) == 0)
        return -1;

    const auto readIndex = [&](const int i) -> int {
        const int bitPos = width * i;
        const int wordIndex = bitPos >> 5;
        const int shift = bitPos & 0x1f;
        const uint32_t mask = (width >= 32) ? 0xffffffffu : ((1u << width) - 1u);
        uint32_t value = (stream[wordIndex] >> shift) & mask;
        const int remaining = 0x20 - shift;
        if (remaining < width)
            value |= ((mask >> remaining) & stream[wordIndex + 1]) << remaining;
        return (int)value;
    };

    int surfaceIndex = 0;
    int stripPos = 0;
    while (stripPos < indexCount)
    {
        const Vector3f a = vertices[readIndex(stripPos)];
        Vector3f b = vertices[readIndex(stripPos + 1)];
        int nextPos = stripPos + 2;
        int cIndex = readIndex(nextPos);

        if (cIndex != sentinel)
        {
            Vector3f c = vertices[cIndex];
            for (;;)
            {
                Vector4f rej;
                PerpendicularRejection40B6F0(rej, point, a, b);
                const bool insideAB =
                    ((c.x - a.x) * rej.x + (c.z - a.z) * rej.z) + (c.y - a.y) * rej.y <= 0.0001f;
                PerpendicularRejection40B6F0(rej, point, a, c);
                const bool insideAC =
                    ((b.x - a.x) * rej.x + (b.z - a.z) * rej.z) + (b.y - a.y) * rej.y <= 0.0001f;
                PerpendicularRejection40B6F0(rej, point, b, c);
                const bool insideBC =
                    ((a.x - b.x) * rej.x + (a.z - b.z) * rej.z) + (a.y - b.y) * rej.y <= 0.0001f;

                if (insideAB && insideAC && insideBC)
                {
                    //  Face normal = cross(C-A, B-A), normalized when
                    //  non-degenerate (native @8B11E0 tail).
                    const Vector3f u = b - a;
                    const Vector3f v = c - a;
                    float nx = v.y * u.z - v.z * u.y;
                    float ny = v.z * u.x - v.x * u.z;
                    float nz = v.x * u.y - v.y * u.x;
                    const float len2 = nx * nx + ny * ny + nz * nz;
                    if (len2 != 0.0f)
                    {
                        const float invLen = 1.0f / std::sqrt(len2);
                        nx *= invLen;
                        ny *= invLen;
                        nz *= invLen;
                    }

                    const float dx = point.x - a.x;
                    const float dy = point.y - a.y;
                    const float dz = point.z - a.z;
                    const float dist = (dy * ny + dz * nz) + dx * nx;
                    if (std::fabs(dist) <= 0.01f)
                    {
                        if (outNormal)
                        {
                            outNormal->x = nx;
                            outNormal->y = ny;
                            outNormal->z = nz;
                            outNormal->a = 0.0f;
                        }
                        return surfaceIndex;
                    }
                }

                //  Fan advance: B takes the current C, next index in.
                b = c;
                ++surfaceIndex;
                ++nextPos;
                cIndex = readIndex(nextPos);
                if (cIndex == sentinel)
                    break;
                c = vertices[cIndex];
            }
        }

        stripPos = nextPos + 1;
    }

    return -1;
}

//  Purpose: bounding-sphere cache getter (@854130); see the
//  declaration in AuxQuadTree.h. The miss path calls virtual
//  slot 4 (+0x10) through the preserved native vptr word when
//  present, caches the returned vec4, and copies it out.
void CollisionVolumeInfo::GetBoundingSphere(Vector4f& out)
{
    if (m_CachedSphere.a >= 0.0f)
    {
        out = m_CachedSphere;
        return;
    }

    void* vptr = nullptr;
    std::memcpy(&vptr, _pad00, sizeof(vptr));
    if (!vptr)
    {
        //  Port-built surface without a native vtable: no slot-4
        //  implementation to call; return the invalid cache as-is.
        out = m_CachedSphere;
        return;
    }

    typedef Vector4f* (__attribute__((thiscall)) *ComputeSphereFn)(void*, Vector4f*);
    Vector4f computed;
    const ComputeSphereFn compute = reinterpret_cast<ComputeSphereFn>(
        reinterpret_cast<void**>(vptr)[4]);
    Vector4f* result = compute(this, &computed);
    m_CachedSphere = *result;
    out = m_CachedSphere;
}

const int AuxQuadTree::GetContactMaterialID(const int a1) const
{
    //  Purpose: material id of the indexed contact (@8A2BE0,
    //  plaintext in TOD-GOG.exe). Resolves the record, picks the
    //  far-side surface (related -> B at +0x40 with the peer point
    //  converted in NodeB space, else A at +0x3c with the contact
    //  point in NodeA space), runs the @8B11E0 strip lookup on the
    //  converted point, then reads the byte id from the surface
    //  material table at +0x3c; -1 on any failure. Native also gates
    //  on surface virtual slot 9 (+0x24) returning the _A3DE14
    //  probe; port surfaces are layout structs without that
    //  virtual, so the gate is not modeled (documented deviation).
    const ProbeContactRecord* record = FindProbeContactRecord(this, a1);
    if (!record)
        return -1;

    const bool related = IsRecordRelated(this, record);
    const CollisionVolumeInfo* surface = related
        ? (const CollisionVolumeInfo*)record->m_SurfaceB
        : (const CollisionVolumeInfo*)record->m_SurfaceA;
    Node* const node = related ? record->m_NodeB : record->m_NodeA;
    const Vector4f& point = related ? record->m_PeerContactPoint : record->m_ContactPoint;

    if (!surface || !node)
        return -1;

    Vector4f localPoint;
    node->ConvertFromWorldSpace(localPoint, point);
    const int index = surface->FindSurfaceIndex(localPoint, nullptr);
    if (index < 0 || !surface->m_Materials || !surface->m_MaterialTable)
        return -1;

    return (int)(signed char)surface->m_MaterialTable[index];
}

const int AuxQuadTree::GetContactSurfacePropFields(const int a1) const
{
    //  Purpose: surface property field of the indexed contact
    //  (@8A2AF0, plaintext in TOD-GOG.exe). Same record/side
    //  selection as GetContactMaterialID; the @8B11E0 strip index
    //  feeds @8AFBF0 (which itself falls back to the default surface
    //  prop fields). Returns ModelAsset::DefaultSurfacePropFields
    //  (@A11090) on any failure. The native slot-9/_A3DE14 gate is
    //  not modeled (see GetContactMaterialID).
    const ProbeContactRecord* record = FindProbeContactRecord(this, a1);
    if (!record)
        return ModelAsset::DefaultSurfacePropFields;

    const bool related = IsRecordRelated(this, record);
    const CollisionVolumeInfo* surface = related
        ? (const CollisionVolumeInfo*)record->m_SurfaceB
        : (const CollisionVolumeInfo*)record->m_SurfaceA;
    Node* const node = related ? record->m_NodeB : record->m_NodeA;
    const Vector4f& point = related ? record->m_PeerContactPoint : record->m_ContactPoint;

    if (!surface || !node)
        return ModelAsset::DefaultSurfacePropFields;

    Vector4f localPoint;
    node->ConvertFromWorldSpace(localPoint, point);
    const int index = surface->FindSurfaceIndex(localPoint, nullptr);
    if (index < 0)
        return ModelAsset::DefaultSurfacePropFields;

    int out = ModelAsset::DefaultSurfacePropFields;
    surface->GetMaterialPropField(index, &out);
    return out;
}

const int AuxQuadTree::GetContactFlags(const int index) const
{
    //  Native @8A2A80 is a SecuROM thunk.  Its result is used as a bit mask
    //  (Node::HasContactFlags does `(mask & GetContactFlags(index)) != 0`), which is
    //  exactly the 8-bit type mask the walkers derive from the surface at +0x24.
    const ProbeContactRecord* record = FindProbeContactRecord(this, index);
    if (!record)
        return 0;

    const bool related = IsRecordRelated(this, record);
    return ContactTypeMask(related
        ? (const CollisionVolumeInfo*)record->m_SurfaceB
        : (const CollisionVolumeInfo*)record->m_SurfaceA);
}

Node* AuxQuadTree::GetRealNode(const int index) const
{
    //  @8A0F40.  Walks the probe-contact tree, counting records that pass the contact
    //  filter, and returns the node on our side of the requested contact (m_NodeA when
    //  its quad tree is in our family, otherwise m_NodeB).
    if (!m_ContactNode)
        return nullptr;

    const uint8_t filter = (uint8_t)m_ContactFilter;
    const ProbeContactNode* tree = (const ProbeContactNode*)m_ContactNode;
    int found = 0;

    while (tree)
    {
        for (const ProbeContactRecord* record = (const ProbeContactRecord*)tree->_f10; record; record = record->m_Next)
        {
            if (!record->m_Flags)
                continue;

            const bool related = IsRecordRelated(this, record);
            const CollisionVolumeInfo* surface = related
                ? (const CollisionVolumeInfo*)record->m_SurfaceB
                : (const CollisionVolumeInfo*)record->m_SurfaceA;

            if (ContactTypeMask(surface) & filter)
            {
                if (found == index)
                    return related ? record->m_NodeA : record->m_NodeB;

                ++found;
            }
        }

        const bool inChain = IsInQuadTreeChain(this, (const AuxQuadTree*)tree->_f0);
        tree = inChain ? tree->_f8 : tree->_fC;
    }

    return nullptr;
}

Node* AuxQuadTree::GetContactNode(const int index) const
{
    Node* node = GetRealNode(index);
    return AuxQuadTree::GetForNode(node)->m_Owner;
}

Vector4f* AuxQuadTree::GetPeerContactPoint(const int index) const
{
    //  Native @8A2A10 is a SecuROM thunk.  By symmetry with GetContactPoint and the
    //  record layout (0x00 is the point on m_NodeA, 0x10 the point on m_NodeB), the
    //  peer point is the second one.
    const ProbeContactRecord* record = FindProbeContactRecord(this, index);
    if (!record)
        return nullptr;

    return const_cast<Vector4f*>(&record->m_PeerContactPoint);
}

Vector4f* AuxQuadTree::GetContactPoint(const int index) const
{
    //  Native @8A29C0 is a SecuROM thunk; see GetPeerContactPoint.
    const ProbeContactRecord* record = FindProbeContactRecord(this, index);
    if (!record)
        return nullptr;

    return const_cast<Vector4f*>(&record->m_ContactPoint);
}

Vector4f* AuxQuadTree::GetContactNormal(Vector4f& outNormal, const int index) const
{
    //  @8A2840.  Native negates the stored normal's xyz, normalizes them (unless the
    //  squared length is zero) and keeps the stored w component.
    const ProbeContactRecord* record = FindProbeContactRecord(this, index);
    if (!record)
        return nullptr;

    const Vector4f normal = record->m_Normal;
    const float lengthSquared = (normal.x * normal.x) + (normal.y * normal.y) + (normal.z * normal.z);

    outNormal = { -normal.x, -normal.y, -normal.z, normal.a };

    if (lengthSquared != 0.0f)
    {
        const float inverseLength = 1.0f / sqrtf(lengthSquared);
        outNormal.x *= inverseLength;
        outNormal.y *= inverseLength;
        outNormal.z *= inverseLength;
    }

    return &outNormal;
}

int AuxQuadTree::Contacts() const
{
    //  @8A0CA0.  Counts the records in the probe-contact tree whose type mask passes
    //  m_ContactFilter.  A zero filter disables contacts entirely (native tests the
    //  filter byte first).
    const uint8_t filter = (uint8_t)m_ContactFilter;
    if (!filter)
        return 0;

    const ProbeContactNode* tree = (const ProbeContactNode*)m_ContactNode;
    int count = 0;

    while (tree)
    {
        for (const ProbeContactRecord* record = (const ProbeContactRecord*)tree->_f10; record; record = record->m_Next)
        {
            if (!record->m_Flags)
                continue;

            const bool related = IsRecordRelated(this, record);
            const CollisionVolumeInfo* surface = related
                ? (const CollisionVolumeInfo*)record->m_SurfaceB
                : (const CollisionVolumeInfo*)record->m_SurfaceA;

            if (ContactTypeMask(surface) & filter)
                ++count;
        }

        const bool inChain = IsInQuadTreeChain(this, (const AuxQuadTree*)tree->_f0);
        tree = inChain ? tree->_f8 : tree->_fC;
    }

    return count;
}

AuxQuadTree* AuxQuadTree::GetForNode(Node* node)
{
    if (node->m_QuadTree)
    {
        AuxQuadTree* qdtr = node->m_QuadTree;
        //  Port-side guards: during teardown owners are cleared while
        //  tree nodes remain (observed SIGSEGV here in Scene::Destroy),
        //  and the field_4 chain can cycle in the fragment tree.
        for (int guard = 0; qdtr && IsLiveQuad(qdtr) && (!qdtr->m_Owner || !qdtr->m_Owner->m_Collision) && guard < 100000; ++guard)
        {
            qdtr = qdtr->field_4;
            if (!qdtr)
                return node->m_QuadTree;
        }
        if (!qdtr || !qdtr->m_Owner)
            return node->m_QuadTree;

        return qdtr;
    }
    else
    {
        Node* nd = node->m_Parent;
        if (nd)
        {
            while (!nd->m_QuadTree)
            {
                nd = nd->m_Parent;
                if (!nd)
                    return nullptr;
            }

            AuxQuadTree* qdtr = nd->m_QuadTree;
            if (qdtr)
            {
                for (int guard = 0; qdtr && IsLiveQuad(qdtr) && (!qdtr->m_Owner || !qdtr->m_Owner->m_Collision) && guard < 100000; ++guard)
                {
                    qdtr = qdtr->field_4;
                    if (!qdtr)
                        return nd->m_QuadTree;
                }

                return nd->m_QuadTree;
            }
        }
        else
            return nullptr;
    }

    return nullptr;
}

ProbeContactRecord* AuxQuadTree::ContactRecordFreeList;
ProbeContactNode* AuxQuadTree::DeadContactNodeList;
ProbeContactNode* AuxQuadTree::DeadContactNodePoolBase;
int AuxQuadTree::DeadContactNodePoolCount;
int AuxQuadTree::DeadContactNodePoolRequested;
ProbeContactRecord* AuxQuadTree::ContactRecordPoolBase;
int AuxQuadTree::ContactRecordPoolCount;
int AuxQuadTree::ContactRecordPoolRequested;

namespace
{
    //  Port of the native pool-grow helpers (records: plaintext @8C8A10;
    //  dead shells: VM-thunked @8C8960, jmp *0x12B0870 -- symmetric by the
    //  seeder's usage): allocate `requested` elements, copy the `oldCount`
    //  live elements and replace the base pointer.  The native allocation
    //  (allocator @478180 sized requested * element size; realloc @477D10 on
    //  later grows, with the 0x100 flag bit set) is uninitialised memory and
    //  the first-alloc path does not free the old base; here the new array is
    //  zero-initialised and the old base is freed after the copy.  Zero-init
    //  only affects fields the seeder/builder overwrite anyway, plus the
    //  count <= 1 link field the native seeder never writes.
    template <typename T>
    T* GrowContactPool(T* base, const int oldCount, const int requested)
    {
        T* grown = new T[requested]();
        const int copied = oldCount < requested ? oldCount : requested;
        for (int i = 0; i < copied; ++i)
            grown[i] = base[i];
        delete[] base;
        return grown;
    }
}

void AuxQuadTree::SeedContactRecordPool_8610F0(const int deadCount, const int recordCount)
{
    //  @8610F0 (body reached through the @8610E0 SecuROM thunk): seed both
    //  contact pools -- dead ProbeContactNode shells (0x18 bytes, descriptor
    //  @A12650) and ProbeContactRecords (0x4C bytes, descriptor @A3DFA0).
    //  A pool grows only when the requested count exceeds both its live count
    //  and its previously requested count (records: compares @86113E/@861148
    //  against @A3DFA4/@A3DFA8, requested stored @861155, grow @8C8A10; dead:
    //  compare @8610FA against @A12654 plus the obfuscated second compare
    //  @861105 and store @86111E through computed SecuROM slots -- inferred
    //  to read/write @A12658, mirroring the record side -- grow @8C8960).
    //  The counts are then stored unconditionally (@861140 dead, @861179
    //  records), both free-list heads are reset to the bases (@86117F dead,
    //  @8611AD records) and the counted elements are re-linked (dead via
    //  +0x08, records via +0x38, last link cleared; counts <= 1 skip linking
    //  entirely).  Re-seeding is therefore a full reset, not an append:
    //  popped or in-use records become free again, and a smaller count
    //  truncates the list (elements past it stay allocated but unlinked).
    //
    //  Native caller: the grow-check slice @951049 jmp's through the @8610E0
    //  thunk with the counts taken from a pool descriptor (record count
    //  extracted from the packed word at [obj], (word >> 8) & 0x7FFFFF, and
    //  called only when it exceeds the current count at [obj+4];
    //  the dead count arrives via [obj+0xC], which sibling slices use as a
    //  data pointer, so the thunk layer must transform it -- the numeric
    //  defaults are descriptor runtime state with no textual initializer).
    //  @950FF0 itself is VM-dispatched (thunk @950FE6; textual callers
    //  @409B1E/@409B73/@82633A).  The other census address, @460F94, is not a
    //  seeder: it is the dead-list pop store inside the contact-node creator
    //  @460F50 (thunk @460F40, called from @460829/@460943/@460A9E).
    if (deadCount > DeadContactNodePoolCount && deadCount > DeadContactNodePoolRequested)
    {
        DeadContactNodePoolRequested = deadCount; //  obfuscated store @86111E
        DeadContactNodePoolBase = GrowContactPool(DeadContactNodePoolBase, DeadContactNodePoolCount, deadCount);
    }
    DeadContactNodePoolCount = deadCount; //  @861140

    if (recordCount > ContactRecordPoolCount && recordCount > ContactRecordPoolRequested)
    {
        ContactRecordPoolRequested = recordCount; //  @861155
        ContactRecordPoolBase = GrowContactPool(ContactRecordPoolBase, ContactRecordPoolCount, recordCount);
    }
    ContactRecordPoolCount = recordCount; //  @861179

    DeadContactNodeList = DeadContactNodePoolBase; //  @86117F
    if (deadCount > 1)
    {
        for (int i = 0; i < deadCount - 1; ++i)
            DeadContactNodePoolBase[i]._f8 = &DeadContactNodePoolBase[i + 1];
        DeadContactNodePoolBase[deadCount - 1]._f8 = nullptr;
    }

    ContactRecordFreeList = ContactRecordPoolBase; //  @8611AD
    if (recordCount > 1)
    {
        for (int i = 0; i < recordCount - 1; ++i)
            ContactRecordPoolBase[i].m_Next = &ContactRecordPoolBase[i + 1];
        ContactRecordPoolBase[recordCount - 1].m_Next = nullptr;
    }
}

ProbeContactRecord* AuxQuadTree::PopContactRecord()
{
    //  @8C5F00: pop the @A3DF9C free-list head and clear its link.  The native
    //  code dereferences the head unchecked (the pool is seeded before any
    //  resolve runs), so an empty pool is a hard fault there, not a null here.
    ProbeContactRecord* record = ContactRecordFreeList;
    ContactRecordFreeList = record->m_Next;
    record->m_Next = nullptr;
    return record;
}

void AuxQuadTree::PushContactRecord(ProbeContactRecord* record)
{
    //  @8C5F20: push one record onto the @A3DF9C free list.
    record->m_Next = ContactRecordFreeList;
    ContactRecordFreeList = record;
}

void AuxQuadTree::SpliceContactRecords(ProbeContactRecord* list)
{
    //  @8C5F40: splice a whole +0x38-linked list onto the @A3DF9C free list,
    //  one record at a time (the list is reversed in the process).
    while (list)
    {
        ProbeContactRecord* next = list->m_Next;
        list->m_Next = ContactRecordFreeList;
        ContactRecordFreeList = list;
        list = next;
    }
}

int AuxQuadTree::CountFreeContactRecords()
{
    //  @8C5520: count the @A3DF9C free-list records.
    int count = 0;
    for (const ProbeContactRecord* record = ContactRecordFreeList; record; record = record->m_Next)
        ++count;
    return count;
}

void AuxQuadTree::ReleaseContactRecords()
{
    //  @8C5F70 (this = the AuxQuadTree, arrived as the first argument): walk
    //  the probe-contact tree at m_ContactNode (+0x34) exactly like the
    //  record finders (descend to _f8 when the tree node's owner is this
    //  tree, else _fC), splice every node's _f10 record list onto the
    //  @A3DF9C free list and clear _f10/_f14.
    ProbeContactNode* tree = (ProbeContactNode*)m_ContactNode;
    while (tree)
    {
        const bool ownerIsSelf = ((const AuxQuadTree*)tree->_f0) == this;
        if (tree->_f10)
            SpliceContactRecords((ProbeContactRecord*)tree->_f10);
        tree->_f10 = nullptr;
        tree->_f14 = 0;
        tree = ownerIsSelf ? tree->_f8 : tree->_fC;
    }
}

void AuxQuadTree::ReleaseContactNode(ProbeContactNode* node)
{
    //  @8C6000: release one ProbeContactNode's records exactly like
    //  ReleaseContactRecords, then recycle the shell itself onto the
    //  @A3DF98 dead-node list (linked through _f8/+0x08).
    if (node->_f10)
        SpliceContactRecords((ProbeContactRecord*)node->_f10);
    node->_f10 = nullptr;
    PushDeadContactNode(node);
}

ProbeContactNode* AuxQuadTree::PopDeadContactNode()
{
    //  @8C54C0: pop the @A3DF98 dead-node head, clear its _f8 link and _fC.
    ProbeContactNode* node = DeadContactNodeList;
    DeadContactNodeList = node->_f8;
    node->_f8 = nullptr;
    node->_fC = nullptr;
    return node;
}

void AuxQuadTree::PushDeadContactNode(ProbeContactNode* node)
{
    //  @8C54E0: push one shell onto the @A3DF98 dead-node list.
    node->_f8 = DeadContactNodeList;
    DeadContactNodeList = node;
}

int AuxQuadTree::CountDeadContactNodes()
{
    //  @8C5500: count the @A3DF98 dead shells.
    int count = 0;
    for (const ProbeContactNode* node = DeadContactNodeList; node; node = node->_f8)
        ++count;
    return count;
}

bool AuxQuadTree::IsUnrelatedCandidate(AuxQuadTree* selfTree, AuxQuadTree* candidateTree, Node* const* nodes, const int count)
{
    //  @8C5E70: is candidateTree unrelated to selfTree for collision
    //  purposes?  (Resolve bodies @8C73C0/@8C7C30 call this per candidate;
    //  the second argument is the candidate tree, the first is our tree.)
    //   - identical trees are related;
    //   - a candidate whose UserType bit 27 (0x8000000, the >= 30-radius LOD
    //     class) is set is always related;
    //   - the candidate owner must not be disabled (flags bit 0 or bit 16),
    //     must not be cutscene-disabled, and must not have CollisionDisabled
    //     (bit 6) set;
    //   - walking the candidate owner's parent chain, no ancestor may be
    //     selfTree's owner or appear in nodes[0..count); a zero count skips
    //     the ancestor walk entirely (native returns true at once).
    //  The @A3D891 cutscene-active byte is not declared in this port (see
    //  Navigator.cpp), so only the @A3D892 (Script::CutsceneDisableAware)
    //  half of the native cutscene gate is reproduced.
    if (selfTree == candidateTree)
        return false;

    if (candidateTree->m_UserType & 0x8000000)
        return false;

    Node* const owner = candidateTree->m_Owner;
    const unsigned int flags = owner->m_Flags.m_Flags;

    if (((flags >> 0x10) | flags) & 1)
        return false;

    if ((flags & (1u << 0x1c)) && Script::CutsceneDisableAware)
        return false;

    if (flags & 0x40)
        return false;

    if (count <= 0)
        return true;

    Node* const selfOwner = selfTree->m_Owner;
    for (Node* node = owner; node; node = node->m_Parent)
    {
        if (node == selfOwner)
            return false;

        for (int i = 0; i < count; ++i)
        {
            if (nodes[i] == node)
                return false;
        }
    }

    return true;
}

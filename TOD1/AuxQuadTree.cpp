#include "AuxQuadTree.h"
#include "CollisionProbe.h"
#include "Probes.h"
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
    //  @89F430: field_4D = (old & 0x88) | 0x08. The mask clears the dirty
    //  bits (including the bit4 "linked in spatial tree" flag) so a recycled
    //  object never claims a tree membership it was never given; bit3 starts
    //  set and bit7 is preserved.
    field_4D = (uint8_t)((field_4D & 0x88) | 0x08);
    field_30 = 0;
    field_18 = 0;
    //  Port deviation: a fresh quad is linked into no cell, so its four bucket
    //  slots start at the -1 "unlinked" sentinel. QuadTree::InsertEntry resets
    //  them the same way before its first insert; seeding them here keeps an
    //  unlink/refresh that runs before any insert (SetParent -> _88D230 ->
    //  AuxQuadTree::_8A3320 on a quad that was never placed) from reading
    //  indeterminate cell indices out of the pool.
    field_10[0] = field_10[1] = field_10[2] = field_10[3] = -1;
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

// Purpose: scene-teardown helper that removes this node from whichever
// spatial quad tree (main or aux, selected by field_4D bit 6) holds it.
// Clears the membership bit 0x10 only after an actual unlink; repeated calls
// are no-ops so cell pool release cannot happen twice.
bool AuxQuadTree::IsLiveTree(const AuxQuadTree* tree)
{
    return IsLiveQuad(tree);
}

void AuxQuadTree::UnlinkSpatialTree()
{
    if ((field_4D & 0x10) == 0)
        return;
    QuadTree* const target = (field_4D & 0x40) ? Scene::AuxQuadTree : Scene::MainQuadTree;
    if (target)
        target->UnlinkEntry(this);
    field_4D &= (uint8_t)~0x10;
}

void AuxQuadTree::Refresh()
{
    //  Port guard: refresh each aux-tree node once per outer call so a
    //  cyclic sibling chain cannot recurse forever.
    static int refreshDepth = 0;
    static std::unordered_set<AuxQuadTree*> refreshVisited;
    if (refreshDepth == 0)
        refreshVisited.clear();
    if (!refreshVisited.insert(this).second)
        return;
    ++refreshDepth;

    //  Port guard: the owner of this aux-tree node can already be gone
    //  (AuxQuadTree::GetForNode walks an owner without a collision volume
    //  up through its parents, so Node::SetFlags from a script can land
    //  here with an owner that no longer exists). Everything below reads
    //  m_Owner's bounds, flags and scene-list index, so refresh the
    //  siblings only and leave this entry's stale state untouched.
    if (!Node::IsIntactNode(m_Owner))
    {
        for (AuxQuadTree* child = m_FirstSibling; child; child = child->m_NextSibling)
            child->Refresh();
        --refreshDepth;
        return;
    }

    //  @8A2EE0 -- refresh one aux-tree node (and, recursively, its sibling
    //  list): re-register the owner's collision volume, recompute the world
    //  bounds, classify the LOD in m_UserType bits 28-31, keep the spatial
    //  quad-tree (main or aux, chosen by field_4D bit6) in sync and keep the
    //  scene render lists in sync, then quantize the bounds into the owner's
    //  packed scene-list entry and recurse over m_FirstSibling/m_NextSibling.
    //  Field map: m_Owner (0), field_4 (4) = parent, m_NextSibling (8),
    //  m_FirstSibling (0xc), m_UserType (0x1c), m_Bounds (0x40), field_4D (0x50).
    //  Scene render-list REMOVE (@895980) is the inverse of the add path and
    //  reindexes the particle list.
    //  DEVIATION: the native @A3DC4D editor-bounds branch (owner virtual
    //  +0x24 expanding the min/max vectors under a debug global) is not
    //  modelled, same as in _8A3320. The @A3D891 cutscene-active byte is also
    //  not declared in this port (see Navigator.cpp), so only the @A3D892
    //  half of the cutscene gate is reproduced.
    CopyOwnerBounds();

    if (m_Owner->m_Collision && Scene::SceneInstance)
        Scene::SceneInstance->_894810((m_Owner->m_Collision->field_78 * 2) >> 17, 1);

    const float radius = m_Bounds.a;
    const Vector4f minBounds = { m_Bounds.x - radius, m_Bounds.y - radius, m_Bounds.z - radius, radius };
    const Vector4f maxBounds = { m_Bounds.x + radius, m_Bounds.y + radius, m_Bounds.z + radius, radius };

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
        //  Owner flags: bit0 (disable) and bit16 both clear.
        const unsigned f = m_Owner->m_Flags.m_Flags;
        eligible = (((f >> 0x10) | f) & 1) == 0;

        //  Cutscene-disabled owners (flag bit28) are ineligible while
        //  CutsceneDisableAware is set.
        if (eligible && (f & 0x10000000) && Script::CutsceneDisableAware)
            eligible = false;
    }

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

    QuadTree* const target = (field_4D & 0x40) ? Scene::AuxQuadTree : Scene::MainQuadTree;
    if (!target)
        eligible = false;

    //  Spatial-tree membership. Bit27 (0x8000000) marks nodes excluded from
    //  the tree (bullets, decals, shadows, text, fog...): unlink when linked.
    //  Otherwise insert when unlinked and eligible, update when linked, and
    //  unlink when linked but no longer eligible.
    if (target)
    {
        if (m_UserType & 0x8000000)
        {
            if (field_4D & 0x10)
            {
                target->UnlinkEntry(this);
                field_4D &= (uint8_t)~0x10;
            }
        }
        else if (field_4D & 0x10)
        {
            if (!eligible)
            {
                target->UnlinkEntry(this);
                field_4D &= (uint8_t)~0x10;
            }
            else
            {
                target->InsertEntryChecked(this, minBounds, maxBounds);
            }
        }
        else if (eligible)
        {
            target->InsertEntry(this, minBounds, maxBounds);
            field_4D |= 0x10;
        }
    }

    //  Scene render-list membership: bit31 (radius >= 30) and eligible.
    if (eligible && ((int)m_UserType < 0))
    {
        if ((field_4D & 0x20) == 0)
            Scene::SceneInstance->AddNodeToRenderLists(this);
        field_4D |= 0x20;
    }
    else
    {
        if (field_4D & 0x20)
            Scene::SceneInstance->RemoveNodeFromRenderLists(this);
        field_4D &= (uint8_t)~0x20;
    }

    //  Quantize the bounds into the owner's packed scene-list entry (fixed
    //  point, scale 4; radius rounded through the @951640 helper).
    const int sceneListIndex = m_Owner->m_GlobalIdInSceneList;
    if (sceneListIndex >= 0 && sceneListIndex < (int)Node::NodesList.size())
    {
        Node::PackedBoundsInfo& info = Node::NodesList[sceneListIndex];
        info.BoundX = (uint16_t)(int)(m_Bounds.x * 4.0f);
        info.BoundY = (uint16_t)(int)(m_Bounds.y * 4.0f);
        info.BoundZ = (uint16_t)(int)(m_Bounds.z * 4.0f);
        info.BoundA = (uint8_t)(int)std::nearbyint(m_Bounds.a * 4.0f + 1.0f);
    }

    for (AuxQuadTree* child = m_FirstSibling; child; child = child->m_NextSibling)
        child->Refresh();

    --refreshDepth;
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
    //  Native @89F4D0 reads the aux-tree bounds straight from its owner's
    //  geometry. The port can reach here through Node::SetFlags
    //  (_88E6A0) on an owner whose own m_QuadTree is still this one but
    //  whose spatial registration is gone: AuxQuadTree::GetForNode
    //  legitimately walks an owner without a collision volume up to an
    //  ancestor that has none either, so a script SetFlags on a plain
    //  traffic node ended in a null-owner deref here. Keep the previous
    //  bounds when the owner is no longer registered: the refresh below
    //  reads them for the render-list quantization and a stale value is
    //  what the native object would still hold.
    if (!Node::IsIntactNode(m_Owner))
        return;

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
    if (!IsLiveQuad(this) || !Node::IsIntactNode(m_Owner))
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
    AuxQuadTree* const tree = AuxQuadTree::GetForNode(node);
    return tree ? tree->m_Owner : nullptr;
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

//  @A3DE4C shared hull/trace scratch workspace (native allocation site
//  is not recreated; static storage stands in for the singleton).
static CollisionTraceScratch _A3DE4C_storage;
CollisionTraceScratch* _A3DE4C = &_A3DE4C_storage;
//  Purpose: recursively appends this aux quad tree's owner node, then every
//  descendant whose owner has no CollisionInfo of its own, to the query
//  node's node list -- the lazy index the collision builder @8C67A0 walks
//  when resolving a dynamic node. Runs from _8A63E0 (and the inlined copies
//  in _8A6470/_8A64B0) before a resolve. Operates on the AuxQuadTree
//  FirstSibling/NextSibling subtree, appending m_Owner (Node*) per entry.
//  Home: AuxQuadTree.cpp. Decl (AuxQuadTree.h): void _8A6360(std::vector<int>& nodes); // @8A6360
void AuxQuadTree::_8A6360(std::vector<int>& nodes)
{
	//  Native appends to the raw {buffer,count,capacity,flags} container at
	//  CollisionInfo+0x58, growing it 1.5x through @889F70 when full (skipping
	//  the store only if buffer+count*4 computes to null); m_List_1 is the
	//  port std::vector form of that container, so push_back is equivalent.
	nodes.push_back((int)(uintptr_t)m_Owner);

	for (AuxQuadTree* child = m_FirstSibling; child; child = child->m_NextSibling)
	{
		//  Native recurses only when *(child owner + 0x38) == 0, i.e. the
		//  child owner (Node) has no CollisionInfo yet and therefore shares
		//  the query node's expanded list.
		if (child->m_Owner && !child->m_Owner->m_Collision)
			child->_8A6360(nodes);
	}
}

//  Purpose: grow/replace a 4-byte-element tagged-pointer container's buffer:
//  allocates capacity*4 via @478180, moves the count live words into the new
//  buffer (clearing their low tag bits in the old slots), releases the old
//  buffer via @477CB0 when owned, and marks it owned. Called by the resize
//  helper _8C8BA0 (exact-size grow) and the tagged append _8C5290 (1.5x grow).
//  Home: AuxQuadTree.cpp (free helper, ECX = container). Decl (AuxQuadTree.h): void _8C4DE0(int32_t* container); // @8C4DE0
void _8C4DE0(int32_t* container)
{
	uint32_t* const newBuffer = (uint32_t*)MemoryManager::AllocateByType(
		(AllocatorIndex)((uint32_t)container[3] & 0xff), container[2] * 4); // @478180
	if (!newBuffer)
	{
		container[3] |= 0x400; //  native sets only the fail flag here; buffer/count/capacity stay
		return;
	}

	uint32_t* oldCursor = (uint32_t*)(uintptr_t)container[0];
	uint32_t* newCursor = newBuffer;
	uint32_t* const oldEnd = (uint32_t*)((char*)oldCursor + container[1] * 4);
	while (oldCursor != oldEnd)
	{
		if (newCursor)
		{
			*newCursor = *oldCursor;
			*oldCursor &= ~3u; //  ownership tags move with the copied word
		}

		if ((uint32_t)container[3] & 0x200)
		{
			//  Native reloads *oldCursor after the tag clear above, so
			//  this tagged-release test sees the cleared word and the
			//  transfer suppresses release (slot 0, arg per tag bits);
			//  transcribed as-is.
			const uint32_t word = *oldCursor;
			if (word == 0 || (word & 1))
			{
				if ((word & ~3u) != 0)
				{
					typedef void (__attribute__((thiscall)) *TaggedReleaseFn)(void*, int);
					void* const obj = (void*)(uintptr_t)(word & ~3u);
					reinterpret_cast<TaggedReleaseFn>(((void**)obj)[0])(obj, 1);
				}
			}
			else if ((word & ~3u) != 0 && (word & 2))
			{
				typedef void (__attribute__((thiscall)) *TaggedReleaseFn)(void*, int);
				void* const obj = (void*)(uintptr_t)(word & ~3u);
				reinterpret_cast<TaggedReleaseFn>(((void**)obj)[0])(obj, 0);
			}
		}

		++oldCursor;
		++newCursor;
	}

	if ((uint32_t)container[3] & 0x100)
		MemoryManager::ReleaseMemory((void*)(uintptr_t)container[0], false); // @477CB0
	container[0] = (int32_t)(uintptr_t)newBuffer;
	container[3] |= 0x100;
}

//  Purpose: copies one 0xA0-byte query-entry record from the builder's stack
//  temp into its container slot (dest = buffer + count*0xA0) -- the append
//  step of the collision query builder @8C67A0 (@8C6E96). Operates on the
//  40-dword entry (node/surface/flags header plus basis matrices); note the
//  asm copies 0xA0 bytes, so earlier "0x4C ProbeContactRecord" labels for
//  this address are wrong on size.
//  Home: AuxQuadTree.cpp (free helper, ECX = dest). Decl (AuxQuadTree.h): void _8C8830(void* dest, const void* src); // @8C8830
void _8C8830(void* dest, const void* src)
{
	memcpy(dest, src, 0xa0); //  native: 40 dword copies, ECX dest / stack src
}

//  Purpose: grow/reallocate a 0xA0-byte-element container's buffer to its
//  current capacity word (the builder/resolvers set capacity = needed +
//  needed/2 before calling): first allocates via @478180 when unowned and
//  copies the live entries, or reallocs via @477D10 when owned, resetting
//  the container to the alloc-failed state (@475380 tail) on null results.
//  Called from the query builder @8C67A0 and both resolvers (@8C73C0/@8C7C30)
//  before appending 0xA0 query entries.
//  Home: AuxQuadTree.cpp (free helper, ECX = container). Decl (AuxQuadTree.h): void _8C8AD0(int32_t* container); // @8C8AD0
void _8C8AD0(int32_t* container)
{
	const uint32_t flags = (uint32_t)container[3];
	if (flags & 0x100)
	{
		if (container[0] == 0)
		{
			void* buffer = MemoryManager::AllocateByType(
				(AllocatorIndex)(flags & 0xff), container[2] * 0xa0); // @478180
			container[0] = (int32_t)(uintptr_t)buffer;
			if (!buffer)
			{
				container[3] |= 0x400;
				container[2] = 0;
				container[1] = 0;
			}
			return;
		}

		container[0] = (int32_t)(uintptr_t)MemoryManager::Realloc(
			(void*)(uintptr_t)container[0], container[2] * 0xa0, false); // @477D10
		if (container[2] != 0 && container[0] == 0)
		{
			//  Tail jump @475380: null buffer => alloc-failed reset.
			container[3] |= 0x400;
			container[2] = 0;
			container[1] = 0;
		}
		return;
	}

	container[3] = (int32_t)(flags | 0x100);
	void* buffer = MemoryManager::AllocateByType(
		(AllocatorIndex)(flags & 0xff), container[2] * 0xa0); // @478180
	if (!buffer)
	{
		container[0] = 0;
		container[2] = 0;
		container[1] = 0;
		container[3] |= 0x400;
		return;
	}

	//  Native copies count*0xA0 bytes (rep movsl + rep movsb) and does not
	//  free the old buffer on this not-owned path.
	memcpy(buffer, (void*)(uintptr_t)container[0], container[1] * 0xa0);
	container[0] = (int32_t)(uintptr_t)buffer;
}

//  Purpose: resize a 4-byte tagged-pointer container to exactly newCount:
//  when growing, sets capacity to newCount, grows via _8C4DE0 if needed and
//  zero-fills the new slots; when shrinking with the 0x200 tag flag, runs
//  the tagged-release (virtual slot 0) on each dropped word. Called by the
//  resolvers (@8C7C30 cluster) to trim/extend their candidate-node lists.
//  Home: AuxQuadTree.cpp (free helper, ECX = container). Decl (AuxQuadTree.h): void _8C8BA0(int32_t* container, const int newCount); // @8C8BA0
void _8C8BA0(int32_t* container, const int newCount)
{
	if (container[1] < newCount)
	{
		if (container[2] < newCount)
		{
			container[2] = newCount;
			_8C4DE0(container);
		}

		uint32_t* cursor = (uint32_t*)((char*)(uintptr_t)container[0] + container[1] * 4);
		uint32_t* const end = (uint32_t*)((char*)(uintptr_t)container[0] + newCount * 4);
		if (cursor != end)
		{
			do
			{
				if (cursor)
					*cursor = 0;
				++cursor;
			} while (cursor != end);
		}

		container[1] = newCount;
		return;
	}

	if ((uint32_t)container[3] & 0x200)
	{
		uint32_t* cursor = (uint32_t*)((char*)(uintptr_t)container[0] + newCount * 4);
		uint32_t* const end = (uint32_t*)((char*)(uintptr_t)container[0] + container[1] * 4);
		while (cursor != end)
		{
			const uint32_t word = *cursor;
			if (word == 0 || (word & 1))
			{
				if ((word & ~3u) != 0)
				{
					typedef void (__attribute__((thiscall)) *TaggedReleaseFn)(void*, int);
					void* const obj = (void*)(uintptr_t)(word & ~3u);
					reinterpret_cast<TaggedReleaseFn>(((void**)obj)[0])(obj, 1);
				}
			}
			else if ((word & ~3u) != 0 && (word & 2))
			{
				typedef void (__attribute__((thiscall)) *TaggedReleaseFn)(void*, int);
				void* const obj = (void*)(uintptr_t)(word & ~3u);
				reinterpret_cast<TaggedReleaseFn>(((void**)obj)[0])(obj, 0);
			}
			++cursor;
		}
	}

	container[1] = newCount;
}

	//  Purpose: store one tagged CollisionVolumeInfo* into a holder's
	//  surface slot (@8C5190, thiscall ECX = holder words: +0x00 slot array,
	//  +0x10 flags word; body 0x8C5190-0x8C527E, ret 0xC). Runs from the
	//  resolver's candidate walk (Node::ResolveObject_Impl @8C7C30) for each
	//  surface collected by @8BC640/@8BB260, to build the holder's flat
	//  surface list. The low bit of the stored word is the caller's tag;
	//  replacing a slot first releases the old surface through virtual
	//  slot 0 (arg 1 when the old word is 0/tagged-1, arg 0 when tagged-2),
	//  then acquires the new one the same way. Afterwards the surface's
	//  packed type nibbles (@8A0CA0 packing of m_TypeMask +0x24) are ORed
	//  into the holder flags byte at +0x10 (and its masked copy into the
	//  byte at +0x11), and when slot 9 returns the _A3DE14 probe and the
	//  @8AFC30 material-bit scan hits, flag bit 0x10000 is set. The native
	//  slot-address == &arg self-alias guard is a compiler artifact and is
	//  not reproduced. Slot calls go through the preserved vptr word like
	//  CollisionVolumeInfo::GetBoundingSphere; port-built surfaces without
	//  a vtable skip them (documented deviation, same as @854130).
	void _8C5190(uint32_t* holder, CollisionVolumeInfo* surface, const bool tagged, const int index)
	{
		uint32_t* const slots = reinterpret_cast<uint32_t*>((uintptr_t)holder[0]);
		uint32_t* const slot = slots + index;
		const uint32_t taggedSurface = (uint32_t)(uintptr_t)surface | (tagged ? 1u : 0u);

		const auto callSlot0 = [surface](const uint32_t taggedPtr, const int arg)
		{
			void* vptr = nullptr;
			std::memcpy(&vptr, surface->_pad00, sizeof(vptr));
			if (!vptr)
				return;

			typedef void (__attribute__((thiscall)) *Slot0Fn)(void*, int);
			const Slot0Fn fn = reinterpret_cast<Slot0Fn>(reinterpret_cast<void**>(vptr)[0]);
			fn(reinterpret_cast<void*>((uintptr_t)taggedPtr), arg);
		};

		const uint32_t oldSurface = *slot;
		if ((oldSurface & ~3u) != (taggedSurface & ~3u))
		{
			if (oldSurface == 0 || (oldSurface & 1u))
			{
				if ((oldSurface & ~3u) != 0)
					callSlot0(oldSurface & ~3u, 1);
			}
			else if ((oldSurface & ~3u) != 0 && (oldSurface & 2u))
			{
				callSlot0(oldSurface & ~3u, 0);
			}
		}
		*slot = taggedSurface;

		const uint32_t untaggedSurface = taggedSurface & ~3u;
		if (untaggedSurface != 0)
		{
			if (taggedSurface & 1u)
				callSlot0(untaggedSurface, 1);
			else if (taggedSurface & 2u)
				callSlot0(untaggedSurface, 0);
		}

		const uint32_t typeMask = surface->m_TypeMask;
		const uint8_t packed = (uint8_t)((((typeMask >> 23) & 0xf) << 4) ^ ((typeMask >> 10) & 0xf));
		uint32_t& flags = holder[4];
		*(uint8_t*)(&flags) |= packed;
		*(uint8_t*)((uint8_t*)&flags + 1) = (uint8_t)(packed & (uint8_t)(flags >> 8));

		void* vptr = nullptr;
		std::memcpy(&vptr, surface->_pad00, sizeof(vptr));
		if (!vptr)
			return;

		typedef void* (__attribute__((thiscall)) *Slot9Fn)(void*);
		const Slot9Fn slot9 = reinterpret_cast<Slot9Fn>(reinterpret_cast<void**>(vptr)[9]);
		if (slot9(surface) != (void*)_A3DE14)
			return;

		//  @8AFC30 inlined: any material byte (stride 4 from the holder's
		//  byte array, count at holder+4) with bits 0x3f set.
		const uint32_t materialHolder = surface->m_MaterialHolder & ~3u;
		if (materialHolder == 0)
			return;

		const uint32_t materialCount = *(const uint32_t*)(uintptr_t)(materialHolder + 4);
		const uint8_t* const materialBytes = *(const uint8_t* const*)(uintptr_t)materialHolder;
		for (uint32_t i = 0; i < materialCount; ++i)
		{
			if (materialBytes[i * 4] & 0x3f)
			{
				flags |= 0x10000;
				break;
			}
		}
	}

	//  Purpose: unlink one ProbeContactNode from an AuxQuadTree's contact
	//  list (@8C5540). Runs from the inactive-node prune (_8C60C0) to also
	//  detach the node from its peer tree. Walks tree->m_ContactNode (+0x34)
	//  choosing _f8 when the node's owner word (_f0) is this tree, else _fC
	//  (the word at 8 + slot*4), and splices the node out when found;
	//  a missing node or null list is a no-op.
	void AuxQuadTree::_8C5540(ProbeContactNode* node, AuxQuadTree* tree)
	{
		ProbeContactNode* prev = nullptr;
		int prevSlot = -1;
		ProbeContactNode* current = (ProbeContactNode*)tree->m_ContactNode;
		if (!current)
			return;

		while (true)
		{
			const int slot = ((AuxQuadTree*)current->_f0 != tree) ? 1 : 0;
			if (current == node)
			{
				ProbeContactNode* const next = slot ? current->_fC : current->_f8;
				if (!prev)
					tree->m_ContactNode = (int*)next;
				else if (prevSlot)
					prev->_fC = next;
				else
					prev->_f8 = next;
				return;
			}

			prev = current;
			prevSlot = slot;
			current = slot ? current->_fC : current->_f8;
			if (!current)
				return;
		}
	}

	//  Purpose: find (or create) the ProbeContactNode pairing this tree with
	//  `other` (@8C55E0, thiscall ECX = this tree, ESI = other tree). Runs
	//  from the record builder (_8C6170) once a candidate pair overlaps, to
	//  get the shell the finished contact record is prepended to. A pair
	//  matches when the word opposite this tree (_f4 when _f0 is this tree,
	//  else _f0) equals `other`; a hit only re-sets the active byte (_f14).
	//  On a miss a shell is popped from the @A3DF98 dead list, wired as the
	//  new head of both trees' m_ContactNode lists (_f8 = this head,
	//  _fC = other head, _f10 cleared, _f14 set) and returned.
	ProbeContactNode* AuxQuadTree::_8C55E0(AuxQuadTree* other)
	{
		for (ProbeContactNode* node = (ProbeContactNode*)m_ContactNode; node; )
		{
			const bool ownerIsThis = ((AuxQuadTree*)node->_f0 == this);
			AuxQuadTree* const peer = ownerIsThis
				? (AuxQuadTree*)node->_f4
				: (AuxQuadTree*)node->_f0;
			if (peer == other)
			{
				node->_f14 = 1;
				return node;
			}

			node = ownerIsThis ? node->_f8 : node->_fC;
		}

		ProbeContactNode* const node = PopDeadContactNode();
		node->_f0 = (QuadTreeNode*)this;
		node->_f4 = (QuadTreeNode*)other;
		node->_f8 = (ProbeContactNode*)m_ContactNode;
		node->_fC = (ProbeContactNode*)other->m_ContactNode;
		m_ContactNode = (int*)node;
		other->m_ContactNode = (int*)node;
		node->_f10 = nullptr;
		node->_f14 = 1;
		return node;
	}

	//  Purpose: contact fixup for a record that passed the _8BFB70 test
	//  (@8C5660, record in ESI; stack args = candidate / other entries).
	//  Runs from the record builder (_8C6170) for flag-matched pairs to
	//  rebuild the contact against each node's current matrix when the
	//  node's tree carries one (AuxQuadTree::field_38, via _8A14C0 at
	//  t = -1): the first matrix of each entry is replaced by that matrix,
	//  the second by its TransposeBasisMatrix34 (@4684E0) with row 3
	//  zeroed to (0,0,0,1). The normal is then recomputed as the
	//  normalized other-minus-candidate sphere delta (fallback (1,0,0,0),
	//  w = other sphere radius), _8BFB70 re-runs, and either the normal
	//  becomes peer-minus-contact with the record marked valid, or -- when
	//  the test fails -- contact point, peer point and normal are all
	//  zeroed. Body 0x8C5660-0x8C5E67 (its own ret; the following bytes are
	//  the _8C5E70 entry).
	void _8C5660(ProbeContactRecord* record, const uint8_t* candidate, const uint8_t* other)
	{
		BasisMatrix34 candidateMatrix1 = *(const BasisMatrix34*)(candidate + 0x20);
		BasisMatrix34 candidateMatrix2 = *(const BasisMatrix34*)(candidate + 0x60);
		BasisMatrix34 otherMatrix1 = *(const BasisMatrix34*)(other + 0x20);
		BasisMatrix34 otherMatrix2 = *(const BasisMatrix34*)(other + 0x60);

		AuxQuadTree* const candidateTree = AuxQuadTree::GetForNode(record->m_NodeA);
		if (candidateTree->field_38)
		{
			BasisMatrix34 fixed;
			float* const result = reinterpret_cast<CollisionInfo*>(candidateTree->field_38)->_8A14C0(reinterpret_cast<float*>(&fixed), record->m_NodeA, -1.0f);
			candidateMatrix1 = *(const BasisMatrix34*)result;
			candidateMatrix2 = *(const BasisMatrix34*)result;
			TransposeBasisMatrix34(candidateMatrix2);
			candidateMatrix2.m_Rows[3] = { 0.f, 0.f, 0.f, 1.f };
		}

		AuxQuadTree* const otherTree = AuxQuadTree::GetForNode(record->m_NodeB);
		if (otherTree->field_38)
		{
			BasisMatrix34 fixed;
			float* const result = reinterpret_cast<CollisionInfo*>(otherTree->field_38)->_8A14C0(reinterpret_cast<float*>(&fixed), record->m_NodeB, -1.0f);
			otherMatrix1 = *(const BasisMatrix34*)result;
			otherMatrix2 = *(const BasisMatrix34*)result;
			TransposeBasisMatrix34(otherMatrix2);
			otherMatrix2.m_Rows[3] = { 0.f, 0.f, 0.f, 1.f };
		}

		const Vector4f& candidateSphere = *(const Vector4f*)(candidate + 0x10);
		const Vector4f& otherSphere = *(const Vector4f*)(other + 0x10);
		const float deltaX = otherSphere.x - candidateSphere.x;
		const float deltaY = otherSphere.y - candidateSphere.y;
		const float deltaZ = otherSphere.z - candidateSphere.z;
		const float lengthSquared = deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ;
		if (lengthSquared <= 0.0f)
		{
			record->m_Normal = { 1.f, 0.f, 0.f, 0.f };
		}
		else
		{
			const float inverseLength = 1.0f / sqrtf(lengthSquared);
			record->m_Normal = { deltaX * inverseLength, deltaY * inverseLength, deltaZ * inverseLength, otherSphere.a };
		}

		_8BFB70(record, (const float*)&candidateMatrix1, (const float*)&candidateMatrix2, (const float*)&otherMatrix1, (const float*)&otherMatrix2);
		if (!record->m_Flags)
		{
			record->m_Normal = {
				record->m_PeerContactPoint.x - record->m_ContactPoint.x,
				record->m_PeerContactPoint.y - record->m_ContactPoint.y,
				record->m_PeerContactPoint.z - record->m_ContactPoint.z,
				record->m_PeerContactPoint.a
			};
			record->m_Flags = 1;
			return;
		}

		record->m_ContactPoint = { 0.f, 0.f, 0.f, 0.f };
		record->m_PeerContactPoint = { 0.f, 0.f, 0.f, 0.f };
		record->m_Normal = { 0.f, 0.f, 0.f, 0.f };
	}

	//  Purpose: prune inactive contact pairs from a tree (@8C60C0, single
	//  stack arg = the tree). Runs from the resolvers on a node's own tree
	//  before new contacts are built. Walks tree->m_ContactNode; every node
	//  whose active byte (_f14) is clear is unlinked here, detached from
	//  its peer tree by _8C5540, its _f10 records spliced onto the
	//  @A3DF9C free list (SpliceContactRecords, the native inline loop) and
	//  the shell recycled onto the @A3DF98 dead list via _f8. Active nodes
	//  are kept and become the unlink anchor for later removals.
	void AuxQuadTree::_8C60C0(AuxQuadTree* tree)
	{
		ProbeContactNode* prev = nullptr;
		int prevSlot = -1;
		ProbeContactNode* node = (ProbeContactNode*)tree->m_ContactNode;

		while (node)
		{
			ProbeContactNode* const current = node;
			const int slot = ((AuxQuadTree*)current->_f0 != tree) ? 1 : 0;
			ProbeContactNode* const next = slot ? current->_fC : current->_f8;

			if (current->_f14 == 0)
			{
				if (!prev)
					tree->m_ContactNode = (int*)next;
				else if (prevSlot)
					prev->_fC = next;
				else
					prev->_f8 = next;

				AuxQuadTree* const peer = slot
					? (AuxQuadTree*)current->_f0
					: (AuxQuadTree*)current->_f4;
				_8C5540(current, peer);

				if (current->_f10)
					SpliceContactRecords((ProbeContactRecord*)current->_f10);
				current->_f10 = nullptr;

				current->_f8 = DeadContactNodeList;
				DeadContactNodeList = current;
			}
			else
			{
				prev = current;
				prevSlot = slot;
			}

			node = next;
		}
	}

	//  Purpose: build contact records for a probe entry against a list of
	//  candidate entries (@8C6170, the record builder of AuxQuadTree.h).
	//  Runs from the resolvers after the query walk collects 0xA0-byte
	//  candidate entries (list words: +0 base, +4 count). Per candidate the
	//  flag words at +8 must relate (shared 0x40 or 0x01, candidate 0x80
	//  with other 0x10, or other 0x80 with candidate 0x10) and the bounding
	//  spheres at +0x10 must overlap; then a scratch 0x4C record is taken
	//  from the @A3AFDC (SCRATCHPAD) / @A3AFD4 (TEMP) allocators (null while
	//  MemoryManager::Released), seeded with the normalized candidate-minus-
	//  other delta at +0x20, the sentinel @9CAB78 (0x5368D4A5) at +0x30, a
	//  clear valid byte at +0x34 and node/surface words from both entries,
	//  and run through _8BEDC0. On a hit the pair shell is ensured by
	//  _8C55E0, the normal recomputed and _8BFB70 runs, _8C5660 fixes the
	//  record up when the other entry carries flag 0x41 (and the shell
	//  exists or the candidate carries 0x40), and the scratch record is
	//  copied onto a pooled record (PopContactRecord) prepended to the
	//  shell's _f10 list. The scratch block is released (@4778D0) every
	//  iteration. A null scratch block (Released / allocator failure)
	//  faults on the seeded stores exactly as natively.
	void _8C6170(const uint8_t* other, const uint32_t* list)
	{
		const Vector4f& otherSphere = *(const Vector4f*)(other + 0x10);
		const uint32_t otherFlags = *(const uint32_t*)(other + 8);
		const uint8_t* const candidates = (const uint8_t*)(uintptr_t)list[0];
		const int count = (int)list[1];

		for (int i = 0; i < count; ++i)
		{
			const uint8_t* const candidate = candidates + i * 0xA0;
			const uint32_t candidateFlags = *(const uint32_t*)(candidate + 8);

			bool related = false;
			if ((candidateFlags & 0x40) && (otherFlags & 0x40))
				related = true;
			if ((candidateFlags & 0x01) && (otherFlags & 0x01))
				related = true;
			if ((candidateFlags & 0x80) && (otherFlags & 0x10))
				related = true;
			if (!(((otherFlags & 0x80) && (candidateFlags & 0x10)) || related))
				continue;

			const Vector4f& candidateSphere = *(const Vector4f*)(candidate + 0x10);
			const float radiusSum = candidateSphere.a + otherSphere.a;
			float deltaX = candidateSphere.x - otherSphere.x;
			float deltaY = candidateSphere.y - otherSphere.y;
			float deltaZ = candidateSphere.z - otherSphere.z;
			float deltaW = candidateSphere.a;
			float lengthSquared = deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ;
			if (lengthSquared > radiusSum * radiusSum)
				continue;

			if (lengthSquared <= 0.0f)
			{
				deltaX = 1.f;
				deltaY = 0.f;
				deltaZ = 0.f;
				deltaW = 0.f;
			}
			else
			{
				const float inverseLength = 1.0f / sqrtf(lengthSquared);
				deltaX *= inverseLength;
				deltaY *= inverseLength;
				deltaZ *= inverseLength;
			}

			ProbeContactRecord* scratch = nullptr;
			if (!MemoryManager::Released)
			{
				scratch = (ProbeContactRecord*)MemoryManager::AllocatorsList[SCRATCHPAD]->Allocate_A(sizeof(ProbeContactRecord), __FILE__, __LINE__);
				if (!scratch && !MemoryManager::Released)
					scratch = (ProbeContactRecord*)MemoryManager::AllocatorsList[TEMP]->Allocate_A(sizeof(ProbeContactRecord), __FILE__, __LINE__);
			}

			scratch->m_Normal = { deltaX, deltaY, deltaZ, deltaW };
			scratch->m_NodeA = *(Node* const*)(candidate);
			scratch->m_NodeB = *(Node* const*)(other);
			scratch->m_SurfaceA = *(CollisionVolumeInfo* const*)(candidate + 4);
			scratch->m_SurfaceB = *(CollisionVolumeInfo* const*)(other + 4);
			scratch->m_Flags = 0;
			scratch->field_30 = 0x5368D4A5u;

			_8BEDC0(
				scratch,
				(const float*)(candidate + 0x20),
				(const float*)(candidate + 0x60),
				(const float*)(other + 0x20),
				(const float*)(other + 0x60));

			if (scratch->m_Flags != 0)
			{
				AuxQuadTree* const candidateTree = *(AuxQuadTree* const*)(candidate + 0xC);
				AuxQuadTree* const otherTree = *(AuxQuadTree* const*)(other + 0xC);
				ProbeContactNode* const contactNode = candidateTree->_8C55E0(otherTree);

				deltaX = candidateSphere.x - otherSphere.x;
				deltaY = candidateSphere.y - otherSphere.y;
				deltaZ = candidateSphere.z - otherSphere.z;
				deltaW = candidateSphere.a;
				lengthSquared = deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ;
				if (lengthSquared <= 0.0f)
				{
					deltaX = 1.f;
					deltaY = 0.f;
					deltaZ = 0.f;
					deltaW = 0.f;
				}
				else
				{
					const float inverseLength = 1.0f / sqrtf(lengthSquared);
					deltaX *= inverseLength;
					deltaY *= inverseLength;
					deltaZ *= inverseLength;
				}
				scratch->m_Normal = { deltaX, deltaY, deltaZ, deltaW };

				_8BFB70(
					scratch,
					(const float*)(candidate + 0x20),
					(const float*)(candidate + 0x60),
					(const float*)(other + 0x20),
					(const float*)(other + 0x60));
				scratch->m_Flags = 1;

				if ((contactNode || (candidateFlags & 0x40)) && (otherFlags & 0x41))
					_8C5660(scratch, candidate, other);

				ProbeContactRecord* const pooled = AuxQuadTree::PopContactRecord();
				*pooled = *scratch;
				pooled->m_Next = (ProbeContactRecord*)contactNode->_f10;
				contactNode->_f10 = (uint32_t*)pooled;
			}

			MemoryManager::ReleaseMemory(scratch, false);
		}
	}

//  Purpose: (re)allocate a defragmentator-backed native list's block to its
//  preset capacity word [3] -- the grow step callers run after raising the
//  capacity (CollisionProbe::Update_Impl m_Nodes list @8B6EDD set [3] to
//  1.5x before calling, then appends through [1]->m_ScriptThreadPtr data;
//  Node::GetContactRegion script list likewise). Unowned lists (flags
//  0x100 clear) get a fresh defragmentator block via _488660 and their live
//  4-byte elements are copied across; owned lists with no block data
//  allocate via _488660 directly, owned lists with data realloc through
//  _8BB220/@488060 and empty via _488630 when capacity stays nonzero.
//  Allocation failure sets flags 0x400 and zeroes count/capacity. Element
//  size is fixed at 4 bytes (rep movsd count + dead rep movsb remainder).
//  Home: AuxQuadTree.cpp (free helper, ECX = list header). Decl
//  (AuxQuadTree.h): void _921A90(int32_t* container); // @921A90
void _921A90(int32_t* container)
{
	const uint32_t flags = (uint32_t)container[4];
	const int allocHi = (int)((flags >> 0xb) & 0xff); // native esi: flags bits 11-18

	if (!(flags & 0x100))
	{
		container[4] = (int32_t)(flags | 0x100);

		DefragmentatorBase* const defrag = MemoryManager::GetDefragmentator(
			(AllocatorIndex)(flags & 0xff)); // @4777F0
		//  Native seeds the temp pair's second word with
		//  [defrag+0x10] (m_AllocatedSpace); _488660 overwrites both words.
		int32_t pair[2] = { 0, (int32_t)(uintptr_t)defrag->m_AllocatedSpace };
		_488660(pair, allocHi, (int)(flags & 0xff), container[3]); // @488660 (ECX = &pair)

		DefragmentatorBase::Defragmentator_Space* const block =
			(DefragmentatorBase::Defragmentator_Space*)(uintptr_t)pair[1];
		void* const data = (void*)block->m_ScriptThreadPtr; // native [block+4]
		if (!data)
		{
			container[1] = pair[1];
			container[0] = pair[0];
			container[4] |= 0x400;
			container[3] = 0;
			container[2] = 0;
			return;
		}

		DefragmentatorBase::Defragmentator_Space* const oldBlock =
			(DefragmentatorBase::Defragmentator_Space*)(uintptr_t)container[1];
		memcpy(data, (void*)oldBlock->m_ScriptThreadPtr,
			(size_t)((uint32_t)container[2] & 0x3fffffff) * 4); // native: count<<2 bytes, rep movsd+movsb
		container[1] = pair[1];
		container[0] = pair[0];
		return;
	}

	DefragmentatorBase::Defragmentator_Space* block =
		(DefragmentatorBase::Defragmentator_Space*)(uintptr_t)container[1];
	if (!block->m_ScriptThreadPtr) // native: [[container+1]+4] == 0, unchecked
	{
		_488660(container, allocHi, (int)(flags & 0xff), container[3]); // @488660 (ECX = container)
		block = (DefragmentatorBase::Defragmentator_Space*)(uintptr_t)container[1];
		if (!block->m_ScriptThreadPtr)
		{
			container[4] |= 0x400;
			container[3] = 0;
			container[2] = 0;
		}
		return;
	}

	_8BB220(container, allocHi, container[3]); // @8BB220 (ECX = container)
	if (container[3] != 0)
		_488630(container); // @488630 (ECX = container; native char return ignored here)
}

//  Purpose: barycentric closest-point update for one simplex slot of
//  the minimum-distance search (@8BE3A0, body 0x8BE3A0-0x8BEDBC,
//  index passed in EDI). Called by the support-mapping drivers
//  (@8BEDC0, @8BFB70 below, @8C0A80) right after they store a new
//  support pair into slot `index` of the shared scratch workspace
//  (@A3DE4C). It records the slot's self point/weight, projects the
//  new edge (slot+8: A-B) onto the four support-plane rows held in
//  scratch, then solves the closest point on every edge from
//  `index` to an earlier slot (loop 1) and on every face through
//  `index` and two earlier slots (loop 2), storing barycentric
//  weights (@+0x1E4), edge/face dot products (@+0xE4), interpolated
//  points (@+0x334, indexed by slot bitmask) and validity bytes
//  (@+0x2E4) for @8BE240 to select the nearest simplex feature.
//  All scratch addressing below is by native byte offset; the
//  @+0x2F4 block is written both per-slot (stride 0x10) and
//  transposed per-component (stride 0x10 bases, index stride 4),
//  exactly as the native stores do.
void _8BE3A0(const int index)
{
	float* const scratch = reinterpret_cast<float*>(_A3DE4C);
	uint8_t* const scratchBytes = reinterpret_cast<uint8_t*>(scratch);
	const auto F = [&](const int offset) -> float& { return *reinterpret_cast<float*>(scratchBytes + offset); };
	const auto U = [&](const int offset) -> uint32_t& { return *reinterpret_cast<uint32_t*>(scratchBytes + offset); };
	const auto B = [&](const int offset) -> uint8_t& { return scratchBytes[offset]; };

	const int edgeOffset = (index + 8) * 0x10;
	const float edgeX = F(edgeOffset);
	const float edgeY = F(edgeOffset + 4);
	const float edgeZ = F(edgeOffset + 8);
	F(0x2F4 + index * 0x14) = edgeX * edgeX + edgeY * edgeY + edgeZ * edgeZ;

	const uint32_t selfBit = 1u << (index & 0x1F);
	const int selfOffset = static_cast<int>(selfBit) * 0x10 + 0x334;
	F(selfOffset) = edgeX;
	F(selfOffset + 4) = edgeY;
	F(selfOffset + 8) = edgeZ;
	F(selfOffset + 0xC) = F(edgeOffset + 0xC);
	F(0x1E4 + (index + static_cast<int>(selfBit) * 4) * 4) = 1.0f;

	const uint32_t mask = U(0xE0);
	if (mask == 0)
		return;

	//  Project the new edge onto the four scratch plane rows
	//  (@+0x80 + j*0x10) into the @+0x2F4 block (per-slot store,
	//  then the transposed per-component copy).
	for (int j = 0; j < 4; ++j)
	{
		if ((mask & (1u << j)) == 0)
			continue;
		const int rowOffset = 0x80 + j * 0x10;
		const float dot = (F(rowOffset + 8) * edgeZ + F(rowOffset + 4) * edgeY) + F(rowOffset) * edgeX;
		F(0x2F4 + index * 0x10 + j * 4) = dot;
		F(0x2F4 + j * 0x10 + index * 4) = dot;
	}

	//  Loop 1: closest point on each edge from `index` to slot j.
	for (int j = 0; j < 4; ++j)
	{
		const uint32_t bitJ = 1u << j;
		if ((mask & bitJ) == 0)
			continue;
		const uint32_t pairMask = bitJ | selfBit;
		const int index1 = index + static_cast<int>(pairMask) * 4;
		const int index2 = j + static_cast<int>(pairMask) * 4;
		F(0xE4 + index1 * 4) = F(0x2F4 + j * 0x14) - F(0x2F4 + index * 4 + j * 0x10);
		F(0xE4 + index2 * 4) = F(0x2F4 + index * 0x14) - F(0x2F4 + j * 4 + index * 0x10);
		const float denom = F(0xE4 + index2 * 4) + F(0xE4 + index1 * 4);
		B(0x2E4 + static_cast<int>(pairMask)) = 0;
		if (denom < 0.01f)
			continue;
		const float invDenom = 1.0f / denom;
		const float t1 = F(0xE4 + index1 * 4) * invDenom;
		if (!(t1 > 0.0f) || !(t1 < 1.0f))
			continue;
		const float t2 = F(0xE4 + index2 * 4) * invDenom;
		if (!(t2 > 0.0f) || !(t2 < 1.0f))
			continue;
		F(0x1E4 + index1 * 4) = t1;
		F(0x1E4 + index2 * 4) = t2;
		const int pairOffset = static_cast<int>(pairMask) * 0x10 + 0x334;
		const int otherEdgeOffset = (j + 8) * 0x10;
		F(pairOffset) = edgeX * t1;
		F(pairOffset + 4) = edgeY * t1;
		F(pairOffset + 8) = edgeZ * t1;
		F(pairOffset + 0xC) = F(edgeOffset + 0xC);
		F(pairOffset) += F(otherEdgeOffset) * t2;
		F(pairOffset + 4) += F(otherEdgeOffset + 4) * t2;
		F(pairOffset + 8) += F(otherEdgeOffset + 8) * t2;
		B(0x2E4 + static_cast<int>(pairMask)) = 1;
	}

	//  Native gates loop 2 on the @9D0860 popcount table entry for
	//  the mask being 1 (single-slot simplex: no faces to solve).
	int maskBits = 0;
	for (uint32_t m = mask; m != 0; m &= (m - 1))
		++maskBits;
	if (maskBits == 1)
		return;

	//  Loop 2: closest point on each face through slots a, b and
	//  `index` (a < b, both present in the mask).
	for (int a = 0; a < 3; ++a)
	{
		const uint32_t bitA = 1u << a;
		if ((mask & bitA) == 0)
			continue;
		const int aOffset = 0x2F4 + index * 4 + a * 0x10;
		const int aEdgeOffset = (a + 8) * 0x10;
		int offset68 = 0x304 + a * 0x14;
		for (int b = a + 1; b < 4; ++b)
		{
			const int bEdgeOffset = (b + 8) * 0x10;
			const int indexOffset = 0x2F4 + index * 4 + b * 0x10;
			const uint32_t bitB = 1u << b;
			if ((mask & bitB) != 0)
			{
				const uint32_t pairMask = bitB | bitA;
				const uint32_t tripleMask = pairMask | selfBit;
				const int diagOffset = 0x2F4 + index * 0x14;
				const int index1 = index + static_cast<int>(tripleMask) * 4;
				const int index2 = a + static_cast<int>(tripleMask) * 4;
				const int index3 = b + static_cast<int>(tripleMask) * 4;
				F(0xE4 + index1 * 4) = (F(0x2F4 + a * 0x14) - F(aOffset)) * F(0xE4 + (a + static_cast<int>(pairMask) * 4) * 4);
				F(0xE4 + index1 * 4) += (F(offset68) - F(indexOffset)) * F(0xE4 + (b + static_cast<int>(pairMask) * 4) * 4);
				F(0xE4 + index2 * 4) = (F(diagOffset) - F(0x2F4 + a * 4 + index * 0x10)) * F(0xE4 + (index + static_cast<int>(bitB | selfBit) * 4) * 4);
				F(0xE4 + index2 * 4) += (F(indexOffset) - F(offset68)) * F(0xE4 + (b + static_cast<int>(bitB | selfBit) * 4) * 4);
				F(0xE4 + index3 * 4) = (F(diagOffset) - F(0x2F4 + b * 4 + index * 0x10)) * F(0xE4 + (index + static_cast<int>(bitA | selfBit) * 4) * 4);
				F(0xE4 + index3 * 4) += (F(aOffset) - F(0x2F4 + b * 4 + a * 0x10)) * F(0xE4 + (a + static_cast<int>(bitA | selfBit) * 4) * 4);
				const float denom = (F(0xE4 + index3 * 4) + F(0xE4 + index2 * 4)) + F(0xE4 + index1 * 4);
				B(0x2E4 + static_cast<int>(tripleMask)) = 0;
				if (denom >= 1e-6f)
				{
					const float invDenom = 1.0f / denom;
					const float t1 = F(0xE4 + index1 * 4) * invDenom;
					F(0x1E4 + index1 * 4) = t1;
					if (t1 > 0.0f && t1 < 1.0f)
					{
						const float t2 = F(0xE4 + index2 * 4) * invDenom;
						F(0x1E4 + index2 * 4) = t2;
						if (t2 > 0.0f && t2 < 1.0f)
						{
							const float t3 = F(0xE4 + index3 * 4) * invDenom;
							F(0x1E4 + index3 * 4) = t3;
							if (t3 > 0.0f && t3 < 1.0f)
							{
								const int tripleOffset = static_cast<int>(tripleMask) * 0x10 + 0x334;
								F(tripleOffset) = edgeX * t1;
								F(tripleOffset + 4) = edgeY * t1;
								F(tripleOffset + 8) = edgeZ * t1;
								F(tripleOffset + 0xC) = F(edgeOffset + 0xC);
								F(tripleOffset) += F(aEdgeOffset) * t2;
								F(tripleOffset + 4) += F(aEdgeOffset + 4) * t2;
								F(tripleOffset + 8) += F(aEdgeOffset + 8) * t2;
								F(tripleOffset) += F(bEdgeOffset) * t3;
								F(tripleOffset + 4) += F(bEdgeOffset + 4) * t3;
								F(tripleOffset + 8) += F(bEdgeOffset + 8) * t3;
								B(0x2E4 + static_cast<int>(tripleMask)) = 1;
							}
						}
					}
				}
			}
			offset68 += 0x10;
		}
	}
}

//  Purpose: minimum-distance search between the two collision
//  volumes of a contact record (@8BFB70 "CalcMinimumDistance()",
//  body 0x8BFBC7..0x8C0483 non-contiguous; the asm slice in
//  coll_asm/8bfb70.asm stops at 0x8BFC98, the extent above is from
//  objdump of TOD-GOG.exe). Called by the contact builders
//  (@8C6170, @8C5660) with the record's m_Normal as the initial
//  search direction. Each iteration takes support points of
//  m_SurfaceA at -dir and m_SurfaceB at +dir (virtual slot 3,
//  +0xC, through the preserved vptr word; direction transformed
//  world->local by matrixAToLocal/matrixBToLocal, support point
//  transformed local->world by matrixAFromLocal/matrixBFromLocal),
//  stores them in the next free scratch simplex slot, updates the
//  @8BE3A0 simplex closest point via @8BE240, and refines the
//  direction from that closest point until the simplex is full,
//  the distance stops improving, or 51 iterations elapse. On
//  convergence it writes the closest points through @8BF670 and
//  their separation (or -1.0f when the volumes touch, with
//  m_Flags set) into the float at record+0x30.
//  NOTE on arguments: the pseudocode shows four parameters, but
//  the asm reads five stack arguments (caller @8C6170 pushes
//  record, A+0x20, A+0x60, B+0x20, B+0x60); the fourth argument
//  transforms surface B's support point back to world space and
//  the fifth transforms +dir into B's local space. The pseudocode
//  merges the last two. Also native _8BE240 writes its output
//  over the direction locals (EBX = &dir), so the length and
//  next-direction computations below use the returned closest
//  point, not the direction; the direction snapshot is kept in
//  dirX/dirY/dirZ for the degeneracy test, as in the native
//  [esp+0x20] spills. The max-dot product uses the native spill
//  layout verbatim: the z term multiplies the un-negated dirZ
//  local ([esp+0x18] is never overwritten with -dirZ in the loop
//  body; the pseudocode shows -dirZ there).
void _8BFB70(ProbeContactRecord* record, const float* matrixAFromLocal, const float* matrixAToLocal, const float* matrixBFromLocal, const float* matrixBToLocal)
{
	float* const scratch = reinterpret_cast<float*>(_A3DE4C);
	uint8_t* const scratchBytes = reinterpret_cast<uint8_t*>(scratch);
	const auto F = [&](const int offset) -> float& { return *reinterpret_cast<float*>(scratchBytes + offset); };
	const auto U = [&](const int offset) -> uint32_t& { return *reinterpret_cast<uint32_t*>(scratchBytes + offset); };

	const auto Transform = [](const float* m, const float x, const float y, const float z, const float w) -> Vector4f
	{
		return { m[0] * x + m[4] * y + m[8] * z + m[12], m[1] * x + m[5] * y + m[9] * z + m[13], m[2] * x + m[6] * y + m[10] * z + m[14], w };
	};
	const auto Support = [](CollisionVolumeInfo* surface, const Vector4f& in, Vector4f& out)
	{
		void* vptr = nullptr;
		std::memcpy(&vptr, surface->_pad00, sizeof(vptr));
		if (!vptr)
		{
			//  Port-built surface without a native vtable: no slot-3
			//  support implementation to call (same guard as
			//  CollisionVolumeInfo::GetBoundingSphere); pass the
			//  direction through as the support point.
			out = in;
			return;
		}
		typedef Vector4f* (__attribute__((thiscall)) *SupportFn)(void*, Vector4f*, const Vector4f*);
		const SupportFn support = reinterpret_cast<SupportFn>(reinterpret_cast<void**>(vptr)[3]);
		support(surface, &out, &in);
	};

	float dirX = record->m_Normal.x;
	float dirY = record->m_Normal.y;
	float dirZ = record->m_Normal.z;
	float dirW = record->m_Normal.a;
	const float lenSq = dirX * dirX + dirZ * dirZ + dirY * dirY;
	float minLen = 1e28f;
	float maxDot = 0.0f;
	U(0xE0) = 0;
	record->m_Flags = 0;
	if (lenSq >= 1e-12f)
	{
		const float invLen = 1.0f / sqrtf(lenSq);
		dirX *= invLen;
		dirY *= invLen;
		dirZ *= invLen;
	}
	else
	{
		dirX = 1.0f;
		dirY = 0.0f;
		dirZ = 0.0f;
		dirW = 0.0f;
	}

	int iteration = 0;
	for (;;)
	{
		++iteration;
		const uint32_t mask = U(0xE0);
		int slot = 0;
		while (slot < 4 && (mask & (1u << slot)) != 0)
			++slot;
		if (slot >= 4)
			slot = 0;

		Vector4f supportA;
		Support(record->m_SurfaceA, Transform(matrixAToLocal, -dirX, -dirY, -dirZ, dirW), supportA);
		const Vector4f pointA = Transform(matrixAFromLocal, supportA.x, supportA.y, supportA.z, supportA.a);
		Vector4f supportB;
		Support(record->m_SurfaceB, Transform(matrixBToLocal, dirX, dirY, dirZ, dirW), supportB);
		const Vector4f pointB = Transform(matrixBFromLocal, supportB.x, supportB.y, supportB.z, supportB.a);

		float* const slotA = &F(slot * 0x10);
		slotA[0] = pointA.x;
		slotA[1] = pointA.y;
		slotA[2] = pointA.z;
		slotA[3] = pointA.a;
		float* const slotB = &F((slot + 4) * 0x10);
		slotB[0] = pointB.x;
		slotB[1] = pointB.y;
		slotB[2] = pointB.z;
		slotB[3] = pointB.a;
		const float edgeX = pointA.x - pointB.x;
		const float edgeY = pointA.y - pointB.y;
		const float edgeZ = pointA.z - pointB.z;
		float* const slotE = &F((slot + 8) * 0x10);
		slotE[0] = edgeX;
		slotE[1] = edgeY;
		slotE[2] = edgeZ;
		slotE[3] = pointA.a;
		F(0xD0 + slot * 4) = edgeX * edgeX + edgeY * edgeY + edgeZ * edgeZ;

		float dot = edgeZ * dirZ;
		dot += edgeY * -dirY;
		dot += edgeX * -dirX;
		dot = -dot;
		if (maxDot <= dot)
			maxDot = dot;

		_8BE3A0(slot);
		U(0xE0) = U(0xE0) | (1u << slot);

		Vector4f bestPoint;
		_8BE240(&bestPoint, slot);
		if (U(0xE0) == 0xF)
		{
			record->m_Flags = 1;
			break;
		}

		const float len = sqrtf(bestPoint.x * bestPoint.x + bestPoint.z * bestPoint.z + bestPoint.y * bestPoint.y);
		if (len <= minLen)
			minLen = len;
		if (minLen - maxDot < 0.01f)
		{
			if (minLen < 0.0001f)
				record->m_Flags = 1;
			break;
		}

		const float invLen = 1.0f / len;
		const float candX = dirX - invLen * bestPoint.x;
		const float candY = dirY - invLen * bestPoint.y;
		const float candZ = dirZ - invLen * bestPoint.z;
		if (candX * candX + candZ * candZ + candY * candY < 1e-16f)
			break;

		dirX = invLen * bestPoint.x;
		dirY = invLen * bestPoint.y;
		dirZ = invLen * bestPoint.z;
		if (iteration > 0x32)
		{
			LogDump::LogA("Interrupting CalcMinimumDistance()\n");
			break;
		}
	}

	if (record->m_Flags == 0)
	{
		const uint32_t mask = U(0xE0);
		const float* const weights = &F(0x1E4 + static_cast<int>(mask) * 0x10);
		float* const peer = reinterpret_cast<float*>(&record->m_PeerContactPoint);
		float* const contact = reinterpret_cast<float*>(&record->m_ContactPoint);
		const Vector4f* const closest = _8BF670(reinterpret_cast<Vector4f*>(peer), reinterpret_cast<Vector4f*>(contact), reinterpret_cast<const Vector4f*>(weights));
		const float dx = record->m_ContactPoint.x - closest->x;
		const float dy = record->m_ContactPoint.y - closest->y;
		const float dz = record->m_ContactPoint.z - closest->z;
		const float dist = sqrtf(dx * dx + dy * dy + dz * dz);
		//  Native stores the float at record+0x30 (the port field
		//  is modelled as uint32_t).
		std::memcpy(&record->field_30, &dist, sizeof(dist));
	}
	else
	{
		const float minusOne = -1.0f;
		std::memcpy(&record->field_30, &minusOne, sizeof(minusOne));
	}
}

//  Purpose: second-lowest-set-bit index of a 4-bit corner mask
//  (@8C04F0, mask arrives in EAX -- a register-variable free helper, no
//  this).  Removes the lowest set bit (bits checked 1,2,4,8 -> index
//  0,1,2,3, or -1) and returns the index of the next lowest set bit
//  (checked 2,4,8), or -1 when none remains.  Used by the face-normal
//  builder @8C05E0 on the @A3DE4C scratch mask (+0xE0) to pick the
//  second of the three active corners.
static int _8C04F0(const uint32_t maskIn)
{
	const auto lowestIndex = [](const uint32_t m) -> int {
		if (m & 1u)
			return 0;
		if (m & 2u)
			return 1;
		if (m & 4u)
			return 2;
		return (m & 8u) ? 3 : -1;
	};

	const int first = lowestIndex(maskIn);
	//  Native clears bit (uint8_t)first (shift masked to 5 bits); for the
	//  4-bit scratch mask this only matters on the empty-mask -1 path.
	const uint32_t rest = maskIn & ~(1u << ((uint8_t)first & 0x1f));
	if (rest & 2u)
		return 1;
	if (rest & 4u)
		return 2;
	return (rest & 8u) ? 3 : -1;
}

//  Purpose: third-lowest-set-bit index of a 4-bit corner mask
//  (@8C0550, mask in EAX, no this).  Removes the lowest set bit, then
//  the lowest of the remainder (full 1,2,4,8 scan), and returns the
//  index of the next lowest set bit (checked 4,8), or -1 when none
//  remains.  Used by @8C05E0 to pick the third active corner.
static int _8C0550(const uint32_t maskIn)
{
	const auto lowestIndex = [](const uint32_t m) -> int {
		if (m & 1u)
			return 0;
		if (m & 2u)
			return 1;
		if (m & 4u)
			return 2;
		return (m & 8u) ? 3 : -1;
	};

	const int first = lowestIndex(maskIn);
	const uint32_t rest = maskIn & ~(1u << ((uint8_t)first & 0x1f));
	const int second = lowestIndex(rest);
	const uint32_t rest2 = rest & ~(1u << ((uint8_t)second & 0x1f));
	if (rest2 & 4u)
		return 2;
	return (rest2 & 8u) ? 3 : -1;
}

//  Purpose: build the contact face normal for a traced volume hit
//  (@8C05E0; called once from the @8C0A80 exit path).  Native register
//  convention ported to explicit args: stack arg1 = point (aux weighted
//  point from @8BF670), stack arg2 = outNormal, ESI = contact point
//  (TraceLineResult base), EDI = normalized segment direction.
//  When exactly three scratch corners are active (mask popcount == 3),
//  the normal is the cross product of the two active edge slots
//  (scratch slots 8-11, picked by lowest/second/third set bit of the
//  mask via the inline clone and @8C04F0/@8C0550), scaled by its dot
//  with (point - contact); the point is first nudged 0.001 back along
//  the segment direction when that direction is near-perpendicular to
//  (contact - point), and the result is flipped to oppose the segment
//  direction.  outNormal.w copies the second corner slot's w.  Any
//  other active-corner count leaves outNormal untouched.
static void _8C05E0(const Vector4f* point, Vector4f* outNormal,
	const Vector4f* contactPoint, const Vector4f* direction)
{
	CollisionTraceScratch* const scratch = _A3DE4C;
	const uint32_t mask = scratch->m_Mask;

	int activeCount = 0;
	if (mask & 1u)
		++activeCount;
	if (mask & 2u)
		++activeCount;
	if (mask & 4u)
		++activeCount;
	if (mask & 8u)
		++activeCount;
	if (activeCount != 3)
		return;

	//  First active corner: inline clone of the @8C04F0 scan (native
	//  inlines it here and calls @8C04F0/@8C0550 for the other two).
	int first = 0;
	if ((mask & 1u) == 0)
	{
		if ((mask & 2u) == 0)
			first = (mask & 4u) ? 2 : ((mask & 8u) ? 3 : -1);
		else
			first = 1;
	}

	const Vector4f& cornerA = scratch->m_Slots[first + 8];
	const Vector4f& cornerB = scratch->m_Slots[_8C04F0(mask) + 8];
	const Vector4f& cornerC = scratch->m_Slots[_8C0550(mask) + 8];

	const float edgeB[3] = { cornerB.x - cornerA.x, cornerB.y - cornerA.y, cornerB.z - cornerA.z };
	const float edgeC[3] = { cornerC.x - cornerA.x, cornerC.y - cornerA.y, cornerC.z - cornerA.z };
	//  cross = edgeB x edgeC (native component order).
	const float cross[3] = {
		edgeC[2] * edgeB[1] - edgeC[1] * edgeB[2],
		edgeB[2] * edgeC[0] - edgeC[2] * edgeB[0],
		edgeC[1] * edgeB[0] - edgeB[1] * edgeC[0],
	};

	float px = point->x;
	float py = point->y;
	float pz = point->z;
	const float toContact[3] = { contactPoint->x - point->x, contactPoint->y - point->y, contactPoint->z - point->z };
	const float dirDot = direction->x * toContact[0] + direction->y * toContact[1] + direction->z * toContact[2];
	if (dirDot < 0.0001f)
	{
		px -= direction->x * 0.001f;
		py -= direction->y * 0.001f;
		pz -= direction->z * 0.001f;
	}

	const float scalar = cross[2] * (pz - contactPoint->z) + cross[1] * (py - contactPoint->y) +
		cross[0] * (px - contactPoint->x);
	outNormal->x = cross[0] * scalar;
	outNormal->y = cross[1] * scalar;
	outNormal->z = cross[2] * scalar;
	outNormal->a = cornerB.a;

	if (direction->x * outNormal->x + direction->y * outNormal->y + direction->z * outNormal->z > 0.0f)
	{
		outNormal->x = -outNormal->x;
		outNormal->y = -outNormal->y;
		outNormal->z = -outNormal->z;
	}
}

//  Purpose: trace a segment against one polymorphic collision volume
//  (@8C0A80, the "Interrupting NewTraceLine()" routine; called by
//  CollisionProbe::GetClosestNode_Impl @8B8720 per candidate volume,
//  filtered there by m_CollisionMask/hint, with the node's world
//  matrix (arg4, transposed at the call site) and the probe world
//  matrix (arg5) supplied alongside).  Iteratively clips the segment
//  against the volume's four supporting planes on the @A3DE4C scratch
//  (slots 0-3 = volume-A points from vcall slot 3 at result+0x3C,
//  4-7 = volume-B points from dirNorm through the slot at arg4+0x40
//  offset by t*dir, 8-11 = their edges): each corner whose edge faces
//  the current normal is registered via @8BE3A0, a front-facing corner
//  advances t to the earliest plane crossing and re-registers the
//  already-active corners, and @8BE240 reduces the active set to the
//  best combo each round (<= 50 rounds).  On a hit (all four corners
//  active, or the normal stops changing) writes result->m_TraceDist,
//  resolves the contact point through @8BF670 and the face normal
//  through @8C05E0, and returns true; false on a zero-length segment
//  or a miss.  The volume slot-3 calls go through the preserved
//  native vptr word (cf. CollisionVolumeInfo::GetBoundingSphere
//  @854130); port-built volumes without one fall back to identity.
bool _8C0A80(const Vector4f* start, const Vector4f* end, TraceLineResult* result,
	const TraceLineMatrixVolume* matrixVolumeA, const float* matrixB)
{
	CollisionTraceScratch* const scratch = _A3DE4C;

	const auto volumeSlot3 = [](void* volume, Vector4f& out, const Vector4f& in)
	{
		if (!volume)
		{
			out = in; //  port-side guard; native dereferences unconditionally
			return;
		}
		void* vptr = nullptr;
		std::memcpy(&vptr, volume, sizeof(vptr));
		if (!vptr)
		{
			out = in; //  port-built volume: no native slot 3 (see GetBoundingSphere)
			return;
		}
		typedef Vector4f* (__attribute__((thiscall)) *VolumeSlot3Fn)(void*, Vector4f*, const Vector4f*);
		const VolumeSlot3Fn slot3 = reinterpret_cast<VolumeSlot3Fn>(
			reinterpret_cast<void**>(vptr)[3]);
		Vector4f* mapped = slot3(volume, &out, &in);
		if (mapped && mapped != &out)
			out = *mapped;
	};

	//  Column-major affine transform (rows at [0,4,8], [1,5,9], [2,6,10],
	//  translation at [12,13,14]); w of the input point is preserved.
	const auto transformPoint = [](const float* m, const Vector4f& p) -> Vector4f
	{
		return {
			m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12],
			m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
			m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14],
			p.a,
		};
	};

	result->m_Hit = 0;
	const float segDx = end->x - start->x;
	const float segDy = end->y - start->y;
	const float segDz = end->z - start->z;
	const float segLen2 = segDy * segDy + segDz * segDz + segDx * segDx;
	if (segLen2 == 0.0f)
		return false;

	const float invSegLen = 1.0f / std::sqrt(segLen2);
	const Vector4f dirNorm = { segDx * invSegLen, segDy * invSegLen, segDz * invSegLen, end->a };

	Vector4f negNormal = { -result->m_NegNormal.x, -result->m_NegNormal.y, -result->m_NegNormal.z, result->m_NegNormal.a };
	const float negLen2 = negNormal.x * negNormal.x + negNormal.y * negNormal.y + negNormal.z * negNormal.z;
	if (negLen2 >= 1e-12f)
	{
		const float invNegLen = 1.0f / std::sqrt(negLen2);
		negNormal.x *= invNegLen;
		negNormal.y *= invNegLen;
		negNormal.z *= invNegLen;
	}
	else
	{
		negNormal = dirNorm;
	}

	Vector4f offset = { 0.0f, 0.0f, 0.0f, 0.0f };
	float traceT = 0.0f;
	scratch->m_Mask = 0;

	int iteration = 0;
	for (;;)
	{
		++iteration;
		Vector4f comboPoint;
		//  Lowest corner slot whose mask bit is clear (wraps to 0).
		int slot = 0;
		for (int i = 0; i < 4; ++i)
		{
			if ((scratch->m_Mask & (1u << i)) == 0)
			{
				slot = i;
				break;
			}
		}

		const Vector4f prevNegNormal = negNormal;
		const float savedT = traceT;
		const Vector4f negDir = { -negNormal.x, -negNormal.y, -negNormal.z, negNormal.a };

		const Vector4f localPoint = transformPoint(matrixB, negDir);
		Vector4f mapped;
		volumeSlot3(result->m_Volume, mapped, localPoint);
		scratch->m_Slots[slot] = transformPoint(matrixVolumeA->m_Matrix, mapped);

		const Vector4f mappedB = [&]() -> Vector4f {
			Vector4f tmp;
			volumeSlot3(matrixVolumeA->m_Volume, tmp, dirNorm);
			return tmp;
		}();
		Vector4f& slotB = scratch->m_Slots[slot + 4];
		slotB = { mappedB.x + offset.x, mappedB.y + offset.y, mappedB.z + offset.z, mappedB.a };

		Vector4f& edge = scratch->m_Slots[slot + 8];
		edge = { scratch->m_Slots[slot].x - slotB.x, scratch->m_Slots[slot].y - slotB.y,
			scratch->m_Slots[slot].z - slotB.z, scratch->m_Slots[slot].a - slotB.a };
		scratch->m_EdgeLen2[slot] = edge.x * edge.x + edge.y * edge.y + edge.z * edge.z;

		const float edgeDot = negDir.x * edge.x + negDir.y * edge.y + negDir.z * edge.z;
		bool rejected = false;
		bool advanced = false;
		float candidateT = traceT;

		if (edgeDot >= 0.0f)
		{
			rejected = true;
		}
		else
		{
			const float denom = negDir.x * dirNorm.x + negDir.y * dirNorm.y + negDir.z * dirNorm.z;
			if (std::fabs(denom) < 1e-8f || denom > 0.0f)
				goto traceExit;
			if (denom >= 0.0f)
			{
				rejected = true;
			}
			else
			{
				candidateT = edgeDot / denom + traceT;
				if (candidateT < 0.0f || segLen2 < candidateT * candidateT)
					goto traceExit;
				if (candidateT <= traceT)
				{
					rejected = true;
				}
				else
				{
					advanced = true;
				}
			}
		}

		if (rejected)
		{
			_8BE3A0(slot);
			scratch->m_Mask |= 1u << slot;
		}
		else if (advanced)
		{
			const float step = candidateT - traceT;
			const Vector4f deltaStep = { dirNorm.x * step, dirNorm.y * step, dirNorm.z * step, end->a };
			scratch->m_Mask |= 1u << slot;
			const uint32_t savedMask = scratch->m_Mask;
			scratch->m_Mask = 0;
			for (int j = 0; j < 4; ++j)
			{
				if ((savedMask & (1u << j)) == 0)
					continue;

				Vector4f& corner = scratch->m_Slots[j];
				corner.x += deltaStep.x;
				corner.y += deltaStep.y;
				corner.z += deltaStep.z;
				Vector4f& cornerB = scratch->m_Slots[j + 4];
				cornerB.x -= deltaStep.x;
				cornerB.y -= deltaStep.y;
				cornerB.z -= deltaStep.z;
				scratch->m_EdgeLen2[j] = cornerB.x * cornerB.x + cornerB.y * cornerB.y + cornerB.z * cornerB.z;
				_8BE3A0(j);
				scratch->m_Mask |= 1u << j;
			}
			offset = { dirNorm.x * candidateT, dirNorm.y * candidateT, dirNorm.z * candidateT, end->a };
			traceT = candidateT;
		}

		_8BE240(&comboPoint, slot);
		if (scratch->m_Mask == 0xf)
		{
			scratch->m_Mask &= ~(1u << slot);
			goto hitExit;
		}

		const float negDirLen2 = negDir.x * negDir.x + negDir.y * negDir.y + negDir.z * negDir.z;
		if (negDirLen2 < 1e-8f)
			goto hitExit;
		{
			const float invLen = 1.0f / std::sqrt(negDirLen2);
			negNormal = { negDir.x * invLen, negDir.y * invLen, negDir.z * invLen, negNormal.a };
		}
		{
			const float diffX = prevNegNormal.x - negNormal.x;
			const float diffY = prevNegNormal.y - negNormal.y;
			const float diffZ = prevNegNormal.z - negNormal.z;
			if (diffX * diffX + diffY * diffY + diffZ * diffZ < 1e-10f && savedT == traceT)
				goto hitExit;
		}
		if (iteration > 0x32)
		{
			LogDump::LogA(const_cast<char*>("Interrupting NewTraceLine()\n"));
			goto traceExit;
		}
	}

hitExit:
	result->m_Hit = 1;
	result->m_TraceDist = traceT;

traceExit:
	if (!result->m_Hit)
		return false;
	{
		Vector4f auxPoint;
		const float* const weights = scratch->m_ComboWeights[scratch->m_Mask];
		_8BF670(&auxPoint, reinterpret_cast<Vector4f*>(result), reinterpret_cast<const Vector4f*>(weights));
		result->m_Normal = { result->m_ContactPoint.x - auxPoint.x,
			result->m_ContactPoint.y - auxPoint.y,
			result->m_ContactPoint.z - auxPoint.z, result->m_ContactPoint.a };
		_8C05E0(&auxPoint, &result->m_Normal, &result->m_ContactPoint, &dirNorm);
	}
	return true;
}

	//  Purpose: expanded-index count accessor @0x8A6470 (AuxQuadTree
	//  method; ECX = entry): ensures the owner node's CollisionInfo
	//  index is built (dirty sign bit at CollisionInfo+0x78 dword,
	//  i.e. m_GlobalIndex < 0 here; native inlines the _8A63E0
	//  rebuild: zero count, _8A6360 refill, clear bit31), then
	//  returns the entry count. Returns 1 when the owner has no
	//  CollisionInfo. Called by CollisionProbe::Update_Impl's walk
	//  per entry and by ResolveObject_Impl.
	int AuxQuadTree::_8A6470()
	{
		CollisionInfo* const collision = m_Owner ? m_Owner->m_Collision : nullptr;
		if (!collision)
			return 1;
		if (collision->m_GlobalIndex < 0)
			collision->_8A63E0();
		return (int)collision->m_List_1.size();
	}

	//  Purpose: expanded-index entry accessor @0x8A64B0 (AuxQuadTree
	//  method, ECX = entry, stack arg = index): index 0 returns this
	//  entry; otherwise ensures the CollisionInfo index is built
	//  (same inlined _8A63E0 rebuild as _8A6470) and returns the
	//  quad tree of the indexed node in the owner's expanded list
	//  (native: *(m_List_1 buffer + index*4) -> Node* -> +0x30).
	//  Called by CollisionProbe::Update_Impl's inner walk and by
	//  ResolveObject_Impl.
	AuxQuadTree* AuxQuadTree::_8A64B0(const int index)
	{
		if (index == 0)
			return this;
		CollisionInfo* const collision = m_Owner ? m_Owner->m_Collision : nullptr;
		if (!collision)
			return nullptr;
		if (collision->m_GlobalIndex < 0)
			collision->_8A63E0();
		if (index < 0 || (size_t)index >= collision->m_List_1.size())
			return nullptr;
		Node* const node = (Node*)(uintptr_t)collision->m_List_1[index];
		return node ? node->m_QuadTree : nullptr;
	}

//  Purpose: append one 8-byte {surfaceList, ownerNode} pair to a native pair
//  list -- the registration step of Node::_88F1E0 (batch7), called once per
//  pivot surface list while CollisionProbe::Update builds a candidate's
//  surface/owner pair list. When count+1 would exceed capacity the capacity
//  grows 1.5x ((count+1) + (count+1)/2) and the buffer is regrown via
//  @45EF60, inlined here as the 8-byte twin of _889F70's grow (batch13
//  idiom: unowned -> AllocateByType + copy + adopt, old buffer abandoned;
//  owned+null -> AllocateByType; owned -> Realloc + @475380 fail-flag tail;
//  any failure zeroes buffer/count/capacity and sets flags 0x400). The pair
//  is then stored at buffer+count*8 unless that address computes to null
//  (native tests the computed address, not the buffer word), and count is
//  incremented unconditionally. Operates on {buffer, count, capacity,
//  flags} (flags low byte = allocator id for @478180).
//  Home: AuxQuadTree.cpp (free helper, ECX = pair list). Decl
//  (AuxQuadTree.h): void _892080(int32_t* pairList, const int32_t* pair);
//  // @892080
void _892080(int32_t* pairList, const int32_t* pair)
{
	if (pairList[2] <= pairList[1])
	{
		const int needed = pairList[1] + 1;
		if (pairList[2] < needed)
		{
			pairList[2] = (needed >> 1) + needed; // 1.5x grow (@45EF60, inlined)

			const uint32_t flags = (uint32_t)pairList[3];
			if ((flags & 0x100) == 0)
			{
				pairList[3] = (int32_t)(flags | 0x100);
				void* const newBuffer = MemoryManager::AllocateByType(
					static_cast<AllocatorIndex>(flags & 0xFF),
					(size_t)((uint32_t)pairList[2] << 3)); // @478180, 8-byte elements
				if (newBuffer == nullptr)
				{
					pairList[0] = 0;
					pairList[2] = 0;
					pairList[1] = 0;
					pairList[3] |= 0x400;
				}
				else
				{
					if (pairList[1] != 0)
						memcpy(newBuffer, (void*)(uintptr_t)pairList[0],
							(size_t)((uint32_t)pairList[1] << 3));
					pairList[0] = (int32_t)(uintptr_t)newBuffer;
				}
			}
			else if (pairList[0] == 0)
			{
				void* const newBuffer = MemoryManager::AllocateByType(
					static_cast<AllocatorIndex>(flags & 0xFF),
					(size_t)((uint32_t)pairList[2] << 3)); // @478180
				pairList[0] = (int32_t)(uintptr_t)newBuffer;
				if (newBuffer == nullptr)
				{
					pairList[3] |= 0x400;
					pairList[2] = 0;
					pairList[1] = 0;
				}
			}
			else
			{
				void* const newBuffer = MemoryManager::Realloc(
					(void*)(uintptr_t)pairList[0],
					(size_t)((uint32_t)pairList[2] << 3), false); // @477D10
				pairList[0] = (int32_t)(uintptr_t)newBuffer;
				//  Native tail-calls @475380 when capacity != 0.
				if (pairList[2] != 0 && newBuffer == nullptr)
				{
					pairList[3] |= 0x400;
					pairList[2] = 0;
					pairList[1] = 0;
				}
			}
		}
	}

	int32_t* const dest = (int32_t*)((char*)(uintptr_t)pairList[0] + pairList[1] * 8);
	if (dest) // native tests buffer+count*8 itself, not the buffer word
	{
		dest[0] = pair[0];
		dest[1] = pair[1];
	}
	pairList[1] += 1;
}

	//  Purpose: native container teardown @0x859900 (ECX = container
	//  descriptor {buffer,count,capacity,flags}): when the 0x200 tagged
	//  flag is set, releases each tagged element through its vtable
	//  slot 0 (arg 1 for odd words, 0 for bit-1 words, per the batch1
	//  tagged-release idiom), then frees the owned buffer via
	//  MemoryManager::ReleaseMemory (@477CB0) when the 0x100 flag is
	//  set. Called by Node::ResolveObject_Impl on its contact-list
	//  descriptor after the candidate walk. Home: AuxQuadTree.cpp.
	void _859900(int32_t* container)
	{
		uint32_t* const buffer = (uint32_t*)(uintptr_t)container[0];
		if (!buffer)
			return;
		if ((uint32_t)container[3] & 0x200u)
		{
			uint32_t* cursor = buffer;
			uint32_t* const end = buffer + container[1];
			while (cursor != end)
			{
				const uint32_t word = *cursor;
				int releaseArg = -1;
				if (word == 0 || (word & 1u))
				{
					if ((word & ~3u) != 0)
						releaseArg = 1;
				}
				else if ((word & ~3u) != 0 && (word & 2u))
				{
					releaseArg = 0;
				}
				if (releaseArg >= 0)
				{
					typedef void (__attribute__((thiscall)) *TaggedReleaseFn)(void*, int);
					void* const obj = (void*)(uintptr_t)(word & ~3u);
					reinterpret_cast<TaggedReleaseFn>(((void**)obj)[0])(obj, releaseArg);
				}
				++cursor;
			}
		}
		if ((uint32_t)container[3] & 0x100u)
			MemoryManager::ReleaseMemory(buffer, false); // @477CB0
	}


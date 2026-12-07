#include "AuxQuadTree.h"
#include "CollisionList.h"
#include "Camera.h"
#include "Node.h"
#include "Scene.h"
#include "QuadTree.h"
#include "ModelAsset.h"
#include <cstddef>

namespace
{
    //  A single probe-contact record, linked from ProbeContactNode::_f10.  Its layout is
    //  recovered from the native walkers AuxQuadTree::Contacts (@8A0CA0),
    //  AuxQuadTree::GetRealNode (@8A0F40) and the shared record finder @8A1210.
    struct ContactRecord
    {
        Vector4f            m_ContactPoint;     //  0x00 -- point on m_NodeA
        Vector4f            m_PeerContactPoint; //  0x10 -- point on m_NodeB
        Vector4f            m_Normal;           //  0x20 -- normal, stored towards m_NodeA
        uint32_t            field_30;           //  0x30
        uint8_t             m_Flags;            //  0x34 -- record is valid when non-zero
        uint8_t             _pad35[3];          //  0x35
        ContactRecord*      m_Next;             //  0x38
        struct CollisionVolumeInfo* m_SurfaceA;  //  0x3c
        struct CollisionVolumeInfo* m_SurfaceB;  //  0x40
        Node*               m_NodeA;            //  0x44
        Node*               m_NodeB;            //  0x48
    };

    //  The collision volume referenced by a contact record.  Only the fields the native
    //  accessors touch are described: the packed flags word at +0x24 (@8A0CA0 reads it as
    //  ((x >> 23) & 0xf) << 4 | ((x >> 10) & 0xf), the same packing as
    //  CollisionProbe::GetCollisionFlags @8B5A80) and the material table at +0x3c/+0x40
    //  (@8A2BE0).
    struct CollisionVolumeInfo
    {
        uint8_t             _pad00[0x24];
        uint32_t            m_TypeMask;         //  0x24
        uint8_t             _pad28[0x14];
        const char*         m_MaterialTable;     //  0x3c
        const void*         m_Materials;         //  0x40
    };

    static_assert(offsetof(ContactRecord, m_Flags) == 0x34, "contact record layout");
    static_assert(offsetof(ContactRecord, m_Next) == 0x38, "contact record layout");
    static_assert(offsetof(ContactRecord, m_SurfaceA) == 0x3c, "contact record layout");
    static_assert(offsetof(ContactRecord, m_SurfaceB) == 0x40, "contact record layout");
    static_assert(offsetof(ContactRecord, m_NodeA) == 0x44, "contact record layout");
    static_assert(offsetof(ContactRecord, m_NodeB) == 0x48, "contact record layout");
    static_assert(offsetof(ProbeContactNode, _f0) == 0x00, "probe contact tree layout");
    static_assert(offsetof(ProbeContactNode, _f8) == 0x08, "probe contact tree layout");
    static_assert(offsetof(ProbeContactNode, _fC) == 0x0c, "probe contact tree layout");
    static_assert(offsetof(ProbeContactNode, _f10) == 0x10, "probe contact tree layout");
    static_assert(offsetof(CollisionVolumeInfo, m_TypeMask) == 0x24, "contact surface layout");
    static_assert(offsetof(CollisionVolumeInfo, m_MaterialTable) == 0x3c, "contact surface layout");
    static_assert(offsetof(CollisionVolumeInfo, m_Materials) == 0x40, "contact surface layout");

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
    bool IsRecordRelated(const AuxQuadTree* self, const ContactRecord* record)
    {
        AuxQuadTree* quadTree = FindQuadTreeForNode(record->m_NodeA);
        return quadTree && IsInQuadTreeChain(self, quadTree);
    }

    //  Shared record finder @8A1210: returns the index-th record (of this contact tree)
    //  whose type mask passes m_ContactFilter.
    const ContactRecord* FindContactRecord(const AuxQuadTree* self, const int index)
    {
        const ProbeContactNode* tree = (const ProbeContactNode*)self->m_ContactNode;
        const uint8_t filter = (uint8_t)self->m_ContactFilter;
        int found = 0;

        while (tree)
        {
            for (const ContactRecord* record = (const ContactRecord*)tree->_f10; record; record = record->m_Next)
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
}

AuxQuadTree::~AuxQuadTree()
{
    //  Detach from the parent's child list; the native body is reached through a
    //  SecuROM thunk at @8A2470, but the list-maintenance code is QuadTreeNode::UpdateSiblings
    //  @89F540, which is exactly this walk over Parent (0x4), FirstSibling (0xc) and
    //  NextSibling (0x8).
    if (field_4)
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

    while (!n->m_Owner->m_Collision)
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
    //  REA: 0x8A0B80 (AuxQuadTree::SetLodLevel). Observed: when bounds radius
    //  reaches the threshold constant, fade out (m_LodFade=-1, m_Lod cleared);
    //  otherwise the field_4D bit3 (from the @4086A0 distance test on bounds vs
    //  pos) drives m_Lod/m_LodFade, ending in a copy to the owner quad slot.
    if (m_Bounds.a >= 10000)
    {
        m_LodFade = -1;
        m_Lod = false;
    }
    else
    {
        //  TODO: @4086A0 distance-test helper is not ported; bit3 state left as-is.
    }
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
    //  updates the spatial quadtree (@8A6B20) and finally re-quantizes the bounds into
    //  Node::NodesList.  The spatial quadtree helpers are not ported (see Refresh), so
    //  the tree insert/update step is omitted; the list bookkeeping is kept.

    //  Native: OR byte [owner + 0x14], 0x40 (bit 6 of EntityId == _3 bit 3).
    m_Owner->m_Id._3 |= 8;

    if (m_Owner->m_Collision)
        Scene::SceneInstance->_894810((m_Owner->m_Collision->field_78 * 2) >> 17, 1);

    CopyOwnerBounds();

    //  Native @8A6B20 (insert/update into the spatial quadtree) is not ported.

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

const int AuxQuadTree::GetContactMaterialID(const int a1) const
{
    //  @8A2BE0.  Native resolves the indexed contact record, picks the surface and
    //  node for the side of the contact that lies in our quad-tree family
    //  (related -> surface 0x3c/node 0x44/point 0x00, else surface 0x40/node 0x48/
    //  point 0x10), converts the point into the node's space and indexes the
    //  surface material table.  The collision-volume lookup (@8B11E0) and the
    //  material table accessor (@8AFBF0) are not ported, so only the record
    //  validation is performed and the native "no material" value (-1) returned.
    const ContactRecord* record = FindContactRecord(this, a1);
    if (!record)
        return -1;

    const bool related = IsRecordRelated(this, record);
    const CollisionVolumeInfo* surface = related
        ? (const CollisionVolumeInfo*)record->m_SurfaceA
        : (const CollisionVolumeInfo*)record->m_SurfaceB;

    if (!surface || !surface->m_Materials)
        return -1;

    return -1;
}

const int AuxQuadTree::GetContactSurfacePropFields(const int a1) const
{
    //  @8A2AF0.  Same record/side selection as GetContactMaterialID; the native
    //  returns ModelAsset::DefaultSurfacePropFields (@A11090) when the surface
    //  lookup fails.  The lookup itself needs the unported @8B11E0/@8AFBF0 pair.
    const ContactRecord* record = FindContactRecord(this, a1);
    if (!record)
        return ModelAsset::DefaultSurfacePropFields;

    const bool related = IsRecordRelated(this, record);
    const CollisionVolumeInfo* surface = related
        ? (const CollisionVolumeInfo*)record->m_SurfaceA
        : (const CollisionVolumeInfo*)record->m_SurfaceB;

    if (!surface || !surface->m_Materials)
        return ModelAsset::DefaultSurfacePropFields;

    return ModelAsset::DefaultSurfacePropFields;
}

const int AuxQuadTree::GetContactFlags(const int index) const
{
    //  Native @8A2A80 is a SecuROM thunk.  Its result is used as a bit mask
    //  (Node::HasContactFlags does `(mask & GetContactFlags(index)) != 0`), which is
    //  exactly the 8-bit type mask the walkers derive from the surface at +0x24.
    const ContactRecord* record = FindContactRecord(this, index);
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
        for (const ContactRecord* record = (const ContactRecord*)tree->_f10; record; record = record->m_Next)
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
    const ContactRecord* record = FindContactRecord(this, index);
    if (!record)
        return nullptr;

    return const_cast<Vector4f*>(&record->m_PeerContactPoint);
}

Vector4f* AuxQuadTree::GetContactPoint(const int index) const
{
    //  Native @8A29C0 is a SecuROM thunk; see GetPeerContactPoint.
    const ContactRecord* record = FindContactRecord(this, index);
    if (!record)
        return nullptr;

    return const_cast<Vector4f*>(&record->m_ContactPoint);
}

Vector4f* AuxQuadTree::GetContactNormal(Vector4f& outNormal, const int index) const
{
    //  @8A2840.  Native negates the stored normal's xyz, normalizes them (unless the
    //  squared length is zero) and keeps the stored w component.
    const ContactRecord* record = FindContactRecord(this, index);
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
        for (const ContactRecord* record = (const ContactRecord*)tree->_f10; record; record = record->m_Next)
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
        while (!qdtr->m_Owner->m_Collision)
        {
            qdtr = qdtr->field_4;
            if (!qdtr)
                return node->m_QuadTree;
        }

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
                while (!qdtr->m_Owner->m_Collision)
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

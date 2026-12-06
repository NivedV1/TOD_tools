#include "AuxQuadTree.h"
#include "CollisionList.h"
#include "Camera.h"
#include "Node.h"
#include "Scene.h"
#include "QuadTree.h"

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

#pragma message(TODO_IMPLEMENTATION)
AuxQuadTree::~AuxQuadTree()
{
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

#pragma message(TODO_IMPLEMENTATION)
void AuxQuadTree::_8A3320()
{
}

#pragma message(TODO_IMPLEMENTATION)
const int AuxQuadTree::GetContactMaterialID(const int a1) const
{
    return 0;
}

#pragma message(TODO_IMPLEMENTATION)
const int AuxQuadTree::GetContactSurfacePropFields(const int a1) const
{
    return 0;
}

#pragma message(TODO_IMPLEMENTATION)
const int AuxQuadTree::GetContactFlags(const int index) const
{
    return 0;
}

#pragma message(TODO_IMPLEMENTATION)
Node* AuxQuadTree::GetRealNode(const int index) const
{
    return nullptr;
}

Node* AuxQuadTree::GetContactNode(const int index) const
{
    Node* node = GetRealNode(index);
    return AuxQuadTree::GetForNode(node)->m_Owner;
}

#pragma message(TODO_IMPLEMENTATION)
Vector4f* AuxQuadTree::GetPeerContactPoint(const int index) const
{
    return nullptr;
}

#pragma message(TODO_IMPLEMENTATION)
Vector4f* AuxQuadTree::GetContactPoint(const int index) const
{
    return nullptr;
}

#pragma message(TODO_IMPLEMENTATION)
Vector4f* AuxQuadTree::GetContactNormal(Vector4f& outNormal, const int index) const
{
    return nullptr;
}

#pragma message(TODO_IMPLEMENTATION)
int AuxQuadTree::Contacts() const
{
    return 0;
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

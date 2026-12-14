#include "Placeholder.h"
#include "NumberType.h"
#include "TruthType.h"
#include "IntegerType.h"

EntityType* tPlaceholder;
int PlaceHolder::GetPlaceholderModelCommand;

PlaceHolder::PlaceHolder() : Model()
{
    MESSAGE_CLASS_CREATED(PlaceHolder);

    m_Flags.ModelBound = false;
    m_Flags.CreateCollisionNode = false;
    m_Flags.CollisionPivot = -1;

    m_BoundRadius = 1.0f;
    m_PlaceholderCollisionPivot = nullptr;
}

const float PlaceHolder::GetBoundRadius() const
{
    return m_BoundRadius;
}

void PlaceHolder::SetBoundRadius(const float radius)
{
    StoreProperty(15, &m_BoundRadius, tNUMBER);
    m_BoundRadius = radius;

    if (m_QuadTree)
        m_QuadTree->Refresh();
}

const bool PlaceHolder::IsUsingModelBound() const
{
    return m_Flags.ModelBound;
}

void PlaceHolder::UseModelBound(const bool use)
{
    const bool oldValue = m_Flags.ModelBound;
    StoreProperty(14, &oldValue, tTRUTH);

    m_Flags.ModelBound = use;

    if (m_QuadTree)
        m_QuadTree->Refresh();
}

const bool PlaceHolder::ShouldCreateCollisionNode() const
{
    return m_Flags.CreateCollisionNode;
}

void PlaceHolder::CreateCollisionNode(const bool create)
{
    m_Flags.CreateCollisionNode = create;
    TryInstantiate();
}

const int PlaceHolder::GetCollisionPivot() const
{
    //  Native @891180 (TOD-GOG.exe plaintext): the signed pivot
    //  ([this+0x100]<<14)>>16 is returned when there is no model
    //  asset or when pivot < [asset+0x34] pivot count (signed jl,
    //  so a negative pivot is returned as-is); otherwise the
    //  out-of-bounds message (@9CD420) is logged and -1 returned.
    if (!m_ModelRes.m_AssetPtr || m_Flags.CollisionPivot < (int)((ModelAsset*)m_ModelRes.m_AssetPtr)->m_PivotsList.size())
        return m_Flags.CollisionPivot;

    LogDump::LogA("Placeholder ID %d, '%s':\nCollisionPivot is out of bounds. The modelres has probably changed.\n", m_Id.Id, m_Name);
    return -1;
}

void PlaceHolder::SetCollisionPivot(const short pivotid)
{
    const short oldpivotValue = m_Flags.CollisionPivot;
    StoreProperty(13, &oldpivotValue, tINTEGER);

    m_Flags.CollisionPivot = pivotid;
    SetCollisionPivotFromModelRes();
}

void PlaceHolder::Register()
{
    tPlaceholder = new EntityType("PlaceHolder");
    tPlaceholder->InheritFrom(tModel);
    tPlaceholder->SetCreator((CREATOR)Create);

    tPlaceholder->RegisterProperty(tNUMBER, "boundradius", (EntityGetterFunction)&GetBoundRadius, (EntitySetterFunction)&SetBoundRadius, "control=slider|min=0|max=50|step=0.5", 15);
    tPlaceholder->RegisterProperty(tTRUTH, "usemodelbound", (EntityGetterFunction)&IsUsingModelBound, (EntitySetterFunction)&UseModelBound, nullptr, 14);
    tPlaceholder->RegisterProperty(tTRUTH, "createcollisionnode", (EntityGetterFunction)&ShouldCreateCollisionNode, (EntitySetterFunction)&CreateCollisionNode, "control=truth|name=");
    tPlaceholder->RegisterProperty(tINTEGER, "collisionpivot", (EntityGetterFunction)&GetCollisionPivot, (EntitySetterFunction)&SetCollisionPivot, "control=slider|min=0|max=60|step=1", 13);

    GetPlaceholderModelCommand = GetCommand("get_placeholder_model:entity", true);

    tPlaceholder->PropagateProperties();
}

void PlaceHolder::RemoveSiblings()
{
    if (!m_FirstChild)
        return;

    Node* child = m_FirstChild;
    Node* sibling = nullptr;
    do
    {
        Node* sibling = child->m_NextSibling;
        if (child != m_PlaceholderCollisionPivot && child->m_ScriptEntity == tNode)
        {
            child->SetParent(nullptr);
            child->Destroy();
        }

        child = sibling;
    } while (sibling);
}

void PlaceHolder::SetCollisionPivotFromModelRes()
{
    //  @67FB80: when the configured pivot index is valid, copy that pivot's
    //  transform onto the placeholder collision pivot node: the translation row
    //  becomes its position and the matrix is converted to a quaternion
    //  (@46BB10) for its orientation.
    if (m_Flags.CollisionPivot < 0 || !m_ModelRes.m_AssetPtr || (size_t)m_Flags.CollisionPivot >= ((ModelAsset*)m_ModelRes.m_AssetPtr)->m_PivotsList.size())
        return;

    DirectX::XMMATRIX pivotMatrix;
    ((ModelAsset*)m_ModelRes.m_AssetPtr)->GetPivotMatrix(pivotMatrix, m_Flags.CollisionPivot);

    if (!m_PlaceholderCollisionPivot)
        return;

    //  NOTE: native fetches the same pivot matrix a second time here; the getter
    //  has no side effects, so the first result is reused.
    Vector4f pivotPosition;
    DirectX::XMStoreFloat4((DirectX::XMFLOAT4*)&pivotPosition, pivotMatrix.r[3]);
    m_PlaceholderCollisionPivot->SetPos(pivotPosition);

    //  @46BB10: trace-based matrix-to-quaternion conversion. The pivot matrix is
    //  (identity + transposed rotation) * 0.5, so its trace is always positive
    //  and only this branch is reachable. Components are built in x, y, z, w
    //  order, matching the native quaternion layout.
    const float m00 = XMMatrixComp(pivotMatrix, 0, 0);
    const float m11 = XMMatrixComp(pivotMatrix, 1, 1);
    const float m22 = XMMatrixComp(pivotMatrix, 2, 2);
    const float s = sqrtf(m00 + m11 + m22 + 1.f);
    const float invS = 0.5f / s;

    const DirectX::XMVECTOR orientation = DirectX::XMVectorSet(
        (XMMatrixComp(pivotMatrix, 2, 1) - XMMatrixComp(pivotMatrix, 1, 2)) * invS,
        (XMMatrixComp(pivotMatrix, 0, 2) - XMMatrixComp(pivotMatrix, 2, 0)) * invS,
        (XMMatrixComp(pivotMatrix, 1, 0) - XMMatrixComp(pivotMatrix, 0, 1)) * invS,
        0.5f * s);
    m_PlaceholderCollisionPivot->SetOrient(*(Orientation*)&orientation);
}

PlaceHolder* PlaceHolder::Create(AllocatorIndex)
{
    return new PlaceHolder;
}
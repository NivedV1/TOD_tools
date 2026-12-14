#include "MotionLayer.h"
#include "VectorType.h"
#include "QuaternionType.h"
#include "TruthType.h"
#include "AnimSlot.h"
#include "AnimationAsset.h"

#include <cstring>

EntityType* tMotionLayer;

namespace
{
    //  The engine stores quaternions in DirectX (x, y, z, w) order even though
    //  the port's Orientation struct names them (w, x, y, z); the math below
    //  therefore works on the raw memory layout through XMVECTOR.
    inline DirectX::XMVECTOR LoadVector(const void* data)
    {
        DirectX::XMFLOAT4 value;
        memcpy(&value, data, sizeof(value));
        return DirectX::XMLoadFloat4(&value);
    }

    inline void StoreVector(void* data, const DirectX::XMVECTOR value)
    {
        DirectX::XMFLOAT4 out;
        DirectX::XMStoreFloat4(&out, value);
        memcpy(data, &out, sizeof(out));
    }

    //  Hamilton product of two quaternions. XMQuaternionMultiply returns its
    //  second argument times its first, so the operands are swapped here to
    //  match the engine's multiplication order.
    inline DirectX::XMVECTOR MultiplyQuaternion(const DirectX::XMVECTOR lhs, const DirectX::XMVECTOR rhs)
    {
        return DirectX::XMQuaternionMultiply(rhs, lhs);
    }

    inline Vector4f RotateVector(const Vector4f& vec, const DirectX::XMVECTOR quat)
    {
        Vector4f result = vec;
        StoreVector(&result, DirectX::XMVector3Rotate(LoadVector(&vec), quat));
        result.a = vec.a;
        return result;
    }

    inline Vector4f SubtractVectors(const Vector4f& lhs, const Vector4f& rhs)
    {
        return Vector4f(lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z, lhs.a - rhs.a);
    }
}

void MotionLayer::Motion(int* args)
{
    Motion_Impl((AnimSlot*)args[0], args[1]);
}

void MotionLayer::GetWorldStartPos(Vector4f& outStartPos) const
{
    outStartPos = WorldStartPos;
}

void MotionLayer::SetWorldStartPos(const Vector4f& startPos)
{
    StoreProperty(32, &WorldStartPos, tVECTOR);
    WorldStartPos = startPos;
}

void MotionLayer::GetWorldStartOrient(Orientation& outStartOrient) const
{
    outStartOrient = WorldStartOrient;
}

void MotionLayer::SetWorldStartOrient(const Orientation& startOrient)
{
    StoreProperty(33, &WorldStartOrient, tQUATERNION);
    WorldStartOrient = startOrient;
}

void MotionLayer::GetWorldEndPos(Vector4f& outEndPos) const
{
    outEndPos = WorldEndPos;
}

void MotionLayer::SetWorldEndPos(const Vector4f& endPos)
{
    StoreProperty(34, &WorldEndPos, tVECTOR);
    WorldEndPos = endPos;
}

void MotionLayer::GetWorldEndOrient(Orientation& outEndOrient) const
{
    outEndOrient = WorldEndOrient;
}

void MotionLayer::SetWorldEndOrient(const Orientation& endOrient)
{
    StoreProperty(35, &WorldEndOrient, tQUATERNION);
    WorldEndOrient = endOrient;
}

const bool MotionLayer::GetUpdateAbsolute() const
{
    return UpdateAbsolute;
}

void MotionLayer::SetUpdateAbsolute(const bool update)
{
    StoreProperty(36, &UpdateAbsolute, tTRUTH);
    UpdateAbsolute = update;
}

void MotionLayer::UseAbsoluteEndValues(int* args)
{
    UseAbsoluteEndValues_Impl();
}

void MotionLayer::UseAbsoluteStartValues(int* args)
{
    UseAbsoluteStartValues_Impl();
}

void MotionLayer::Motion_Impl(AnimSlot* animation, const int val)
{
    if (!animation)
    {
        LogDump::LogA("NULL animation\n");
        return;
    }

    BlendTo_Impl(animation, val);
    if (!Flags.Playing)
    {
        Flags.Playing = true;
        SetWeight(1.f);
        Flags.Playing = false;
    }

    UpdatePivotValues();
}

void MotionLayer::UpdatePivotValues()
{
    if (!m_Parent)
        return;

    DirectX::XMMATRIX parentWorld;
    m_Parent->GetWorldMatrix(parentWorld);

    Vector4f parentPos;
    StoreVector(&parentPos, parentWorld.r[3]);
    const DirectX::XMVECTOR parentOrient = DirectX::XMQuaternionRotationMatrix(parentWorld);

    SetWorldStartPos(parentPos);

    Orientation worldStartOrient;
    StoreVector(&worldStartOrient, parentOrient);
    SetWorldStartOrient(worldStartOrient);

    Vector4f pivotStart{};
    GetGamePivotStartPos((float*)&pivotStart);

    Vector4f pivotEnd{};
    GetGamePivotEndPos((float*)&pivotEnd);

    Orientation pivotStartOrient;
    GetGamePivotStartOrient((float*)&pivotStartOrient);

    Orientation pivotEndOrient;
    GetGamePivotEndOrient((float*)&pivotEndOrient);

    Vector4f endPos = parentPos;
    const Vector4f rotatedDelta = RotateVector(SubtractVectors(pivotEnd, pivotStart), DirectX::XMQuaternionConjugate(parentOrient));
    endPos.x += rotatedDelta.x;
    endPos.y += rotatedDelta.y;
    endPos.z += rotatedDelta.z;
    SetWorldEndPos(endPos);

    Orientation worldEndOrient;
    StoreVector(&worldEndOrient,
        MultiplyQuaternion(MultiplyQuaternion(LoadVector(&pivotEndOrient), DirectX::XMQuaternionConjugate(LoadVector(&pivotStartOrient))), parentOrient));
    SetWorldEndOrient(worldEndOrient);
}

void MotionLayer::UseAbsoluteEndValues_Impl()
{
    if (!m_Parent || !m_Parent->m_Parent)
        return;

    Vector4f pivotEnd{};
    GetGamePivotEndPos((float*)&pivotEnd);

    Orientation pivotEndOrient;
    GetGamePivotEndOrient((float*)&pivotEndOrient);

    Vector4f gamePivotPos;
    GetGamePivot(gamePivotPos);

    Orientation gamePivotOrient;
    GetGamePivotOrientA(gamePivotOrient);

    const DirectX::XMVECTOR worldEndOrient = DirectX::XMQuaternionNormalize(LoadVector(&WorldEndOrient));

    Vector4f worldPos = WorldEndPos;
    const Vector4f rotatedDelta = RotateVector(
        SubtractVectors(gamePivotPos, pivotEnd),
        MultiplyQuaternion(DirectX::XMQuaternionConjugate(worldEndOrient), LoadVector(&pivotEndOrient)));
    worldPos.x += rotatedDelta.x;
    worldPos.y += rotatedDelta.y;
    worldPos.z += rotatedDelta.z;

    DirectX::XMMATRIX grandParentWorld;
    m_Parent->m_Parent->GetWorldMatrix(grandParentWorld);
    const DirectX::XMVECTOR grandParentOrient = DirectX::XMQuaternionRotationMatrix(grandParentWorld);

    Orientation worldOrient;
    StoreVector(&worldOrient,
        MultiplyQuaternion(
            MultiplyQuaternion(
                MultiplyQuaternion(LoadVector(&gamePivotOrient), DirectX::XMQuaternionConjugate(LoadVector(&pivotEndOrient))),
                worldEndOrient),
            DirectX::XMQuaternionConjugate(grandParentOrient)));
    m_Parent->SetOrient(worldOrient);

    Vector4f localPos;
    m_Parent->m_Parent->ConvertFromWorldSpace(localPos, worldPos);
    m_Parent->SetPos(localPos);
}

void MotionLayer::UseAbsoluteStartValues_Impl()
{
    if (!m_Parent || !m_Parent->m_Parent)
        return;

    Vector4f pivotStart{};
    GetGamePivotStartPos((float*)&pivotStart);

    Vector4f gamePivotPos;
    GetGamePivot(gamePivotPos);

    Orientation gamePivotOrient;
    GetGamePivotOrientA(gamePivotOrient);

    const DirectX::XMVECTOR worldStartOrient = DirectX::XMQuaternionNormalize(LoadVector(&WorldStartOrient));

    Vector4f worldPos = WorldStartPos;
    const Vector4f rotatedDelta = RotateVector(
        SubtractVectors(gamePivotPos, pivotStart), DirectX::XMQuaternionConjugate(worldStartOrient));
    worldPos.x += rotatedDelta.x;
    worldPos.y += rotatedDelta.y;
    worldPos.z += rotatedDelta.z;

    DirectX::XMMATRIX grandParentWorld;
    m_Parent->m_Parent->GetWorldMatrix(grandParentWorld);
    const DirectX::XMVECTOR grandParentOrient = DirectX::XMQuaternionRotationMatrix(grandParentWorld);

    Orientation worldOrient;
    StoreVector(&worldOrient,
        MultiplyQuaternion(MultiplyQuaternion(LoadVector(&gamePivotOrient), worldStartOrient), DirectX::XMQuaternionConjugate(grandParentOrient)));
    m_Parent->SetOrient(worldOrient);

    Vector4f localPos;
    m_Parent->m_Parent->ConvertFromWorldSpace(localPos, worldPos);
    m_Parent->SetPos(localPos);
}

void MotionLayer::Register()
{
    tMotionLayer = new EntityType("MotionLayer");
    tMotionLayer->InheritFrom(tAnimLayer);
    tMotionLayer->SetCreator((CREATOR)Create);

    tMotionLayer->RegisterScript("motion(entity,integer)", (EntityFunctionMember)&Motion);

    tMotionLayer->RegisterProperty(tVECTOR, "worldstartpos", (EntityGetterFunction)&GetWorldStartPos, (EntitySetterFunction)&SetWorldStartPos, nullptr, 32);
    tMotionLayer->RegisterProperty(tQUATERNION, "worldstartorient", (EntityGetterFunction)&GetWorldStartOrient, (EntitySetterFunction)&SetWorldStartOrient, nullptr, 33);
    tMotionLayer->RegisterProperty(tVECTOR, "worldendpos", (EntityGetterFunction)&GetWorldEndPos, (EntitySetterFunction)&SetWorldEndPos, nullptr, 34);
    tMotionLayer->RegisterProperty(tQUATERNION, "worldendorient", (EntityGetterFunction)&GetWorldOrient, (EntitySetterFunction)&SetWorldOrient, nullptr, 35);

    tMotionLayer->RegisterScript("useabsoluteendvalues", (EntityFunctionMember)&UseAbsoluteEndValues);
    tMotionLayer->RegisterScript("useabsolutestartvalues", (EntityFunctionMember)&UseAbsoluteStartValues);
    tMotionLayer->RegisterProperty(tTRUTH, "updateabsolute", (EntityGetterFunction)&GetUpdateAbsolute, (EntitySetterFunction)&SetUpdateAbsolute, nullptr, 36);

    tMotionLayer->PropagateProperties();
}

MotionLayer* MotionLayer::Create(AllocatorIndex)
{
    return new MotionLayer;
}
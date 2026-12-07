#include "RigidBody.h"
#include "NumberType.h"
#include "TruthType.h"
#include "VectorType.h"
#include "QuaternionType.h"

EntityType* tRigidBody;

int RigidBody::CommandDoCollisionGameLogic;
int RigidBody::CommandGetContactAction;

namespace
{
    //  @931720: inverts the inertia tensor in 'matrix' into the 16 floats at
    //  'outInverse' (field_94..field_D0). The native helper first resets the
    //  translation column and the bottom row to the identity, inverts and then
    //  restores the same (0, 0, 0, 1) row/column on the result.
    void InvertInertialMatrix(D3DMATRIX& matrix, float* const outInverse)
    {
        DirectX::XMFLOAT4X4 input;
        memcpy(&input, &matrix, sizeof(input));

        input.m[0][3] = input.m[1][3] = input.m[2][3] = 0.f;
        input.m[3][0] = input.m[3][1] = input.m[3][2] = 0.f;
        input.m[3][3] = 1.f;
        memcpy(&matrix, &input, sizeof(input));

        DirectX::XMVECTOR determinant;
        const DirectX::XMMATRIX inverse = DirectX::XMMatrixInverse(&determinant, DirectX::XMLoadFloat4x4(&input));

        DirectX::XMFLOAT4X4 output;
        DirectX::XMStoreFloat4x4(&output, inverse);

        output.m[0][3] = output.m[1][3] = output.m[2][3] = 0.f;
        output.m[3][0] = output.m[3][1] = output.m[3][2] = 0.f;
        output.m[3][3] = 1.f;

        memcpy(outInverse, &output, sizeof(output));
    }

    //  Common part of @9332C0 and @9335D0: builds the (mass-normalised) inertia
    //  tensor for the given extents and stores its inverse.
    void SetInertialMatrix(D3DMATRIX& matrix, float* const outInverse, const Vector4f& extents, const float factor)
    {
        const float x2 = extents.x * extents.x;
        const float y2 = extents.y * extents.y;
        const float z2 = extents.z * extents.z;

        DirectX::XMFLOAT4X4 inertia = {};
        inertia.m[0][0] = y2 + z2;
        inertia.m[1][1] = x2 + z2;
        inertia.m[2][2] = x2 + y2;
        inertia.m[3][3] = 1.f;

        float* const inertiaFloats = &inertia.m[0][0];
        for (int i = 0; i < 16; ++i)
            inertiaFloats[i] *= factor;

        memcpy(&matrix, &inertia, sizeof(inertia));
        InvertInertialMatrix(matrix, outInverse);
    }
}

RigidBody::RigidBody() : Node(NODE_MASK_EMPTY)
{
    MESSAGE_CLASS_CREATED(RigidBody);

    m_Orientation_t = Orientation(0.0f, 0.0f, 0.0f, 1.0f);
    m_UnkVec_6 = Orientation(0.0f, 0.0f, 0.0f, 1.0f);

    //  @9376E0: empty container; the last word is the flag word 0x25300
    //  (the native code masks the previous value and ORs it in).
    m_Unknown_1[0] = 0;
    m_Unknown_1[1] = 0;
    m_Unknown_1[2] = 0;
    m_Unknown_1[3] = 0x25300;

    m_CollMass = 10.0f;

    m_Position_t = {};
    m_LinearSpeed = {};
    m_AngularMomentum = {};
    m_LinearVelocity = {};
    m_CollAngularSpeed = {};

    m_UnkVec_1 = Vector4f(1.0f, 1.0f, 1.0f, 0.0f);

    SetBoxInertialMatrix((int*)&m_UnkVec_1);

    field_22D = 0;
    m_Grounded = false;
}

void RigidBody::Instantiate()
{
    Node::Instantiate();

    Vector4f pos;
    GetPos(pos);

    m_Position_t = pos;
    m_UnkVec_7 = pos;
    m_AngularMomentum.x = 0.f;
    m_AngularMomentum.y = 0.f;
    m_AngularMomentum.z = 0.f;
    m_AngularMomentum.a = 0.f;
    m_LinearSpeed.x = 0.f;
    m_LinearSpeed.y = 0.f;
    m_LinearSpeed.z = 0.f;
    m_LinearSpeed.a = 0.f;

    static int _A3E1A4 = 0; //  NOTE: never used.
}

const float RigidBody::GetCollMass() const
{
    return m_CollMass;
}

void RigidBody::SetCollMass(const float mass)
{
    StoreProperty(13, &m_CollMass, tNUMBER);
    m_CollMass = mass;
}

const float RigidBody::GetElasticity() const
{
    return m_Elasticity;
}

void RigidBody::SetElasticity(const float elasticity)
{
    StoreProperty(14, &m_Elasticity, tNUMBER);
    m_Elasticity = elasticity;
}

const bool RigidBody::IsGrounded() const
{
    return m_Grounded;
}

void RigidBody::SetIsGrounded(const bool grounded)
{
    m_Grounded = grounded;
}

void RigidBody::GetAngularMomentum(Vector4f& momentum) const
{
    momentum = m_AngularMomentum;
}

void RigidBody::SetAngularMomentum(const Vector4f& momentum)
{
    StoreProperty(10, &m_AngularMomentum, tVECTOR);
    m_AngularMomentum = momentum;
}

const Vector4f RigidBody::GetLinearVelocity() const
{
    const float invMass = 1.f / m_CollMass;
    return Vector4f(m_LinearSpeed.x * invMass, m_LinearSpeed.y * invMass, m_LinearSpeed.z * invMass, m_LinearSpeed.a);
}

void RigidBody::SetLinearVelocity(Vector4f& speed)
{
    StoreProperty(12, &m_LinearVelocity, tVECTOR);

    if (!tVECTOR->IsValidValueForType(&speed))
    {
        String str;
        tVECTOR->PrintFormattedValue(str, &speed, 0);
        debug("SetLinearVelocity: '%s' values out of range: %s\n", tVECTOR->TypeName.m_Str, str.m_Str);
    }

    m_LinearSpeed.x = speed.x * m_CollMass;
    m_LinearSpeed.y = speed.y * m_CollMass;
    m_LinearSpeed.z = speed.z * m_CollMass;
    m_LinearSpeed.a = speed.a;
}

void RigidBody::GetAngularVelocity(Vector4f& speed) const
{
    speed = m_CollAngularSpeed;
}

void RigidBody::SetAngularVelocity(const Vector4f& pseed)
{
    //  @932560: the entry is a hot-patch thunk into .securom; the original body
    //  follows at 0x932566 (its first instruction, 'sub esp, 0x100', was
    //  overwritten by the 6 byte thunk). It converts the angular speed to world
    //  space with the orientation, applies the inertia tensor and stores the
    //  resulting angular momentum.
    StoreProperty(10, &m_AngularMomentum, tVECTOR);
    StoreProperty(11, &m_CollAngularSpeed, tVECTOR);

    m_CollAngularSpeed = pseed;

    //  Normalise the orientation quaternion (memory layout is x, y, z, w).
    Orientation& orient = m_Orientation_t;
    const float orientLen = sqrtf(
        (orient.w * orient.w) + (orient.x * orient.x) +
        (orient.y * orient.y) + (orient.z * orient.z));
    if (orientLen != 0.f)
    {
        const float invLen = 1.f / orientLen;
        orient.w *= invLen;
        orient.x *= invLen;
        orient.y *= invLen;
        orient.z *= invLen;
    }

    const DirectX::XMVECTOR quat = DirectX::XMVectorSet(orient.w, orient.x, orient.y, orient.z);
    const DirectX::XMMATRIX rotation = DirectX::XMMatrixRotationQuaternion(quat);
    const DirectX::XMMATRIX rotationT = DirectX::XMMatrixTranspose(rotation);

    const DirectX::XMMATRIX localInertia = DirectX::XMLoadFloat4x4((const DirectX::XMFLOAT4X4*)&m_Matrix);
    const DirectX::XMMATRIX worldInertia = ((rotationT * localInertia) * m_CollMass) * rotation;

    const DirectX::XMVECTOR speed = DirectX::XMLoadFloat4((const DirectX::XMFLOAT4*)&m_CollAngularSpeed);
    const DirectX::XMVECTOR momentum = DirectX::XMVector3Transform(speed, worldInertia);
    DirectX::XMStoreFloat4((DirectX::XMFLOAT4*)&m_AngularMomentum, DirectX::XMVectorSetW(momentum, DirectX::XMVectorGetW(speed)));
}

void RigidBody::GetOrientationT(Orientation& orient) const
{
    orient = m_Orientation_t;
}

void RigidBody::SetOrientationT(const Orientation& orient)
{
    StoreProperty(15, &m_Orientation_t, tQUATERNION);
    m_Orientation_t = orient;
}

void RigidBody::GetPositionT(Vector4f& pos) const
{
    pos = m_Position_t;
}

void RigidBody::SetPositionT(const Vector4f& pos)
{
    StoreProperty(16, &m_Position_t, tVECTOR);
    m_Position_t = pos;
}


void RigidBody::TestAndResolveCollision(int* args)
{
    //  @938DF0: thin wrapper that stores the result of the imported engine
    //  routine at 0x938850 into args[0] (args[0] = _938850(args[1])). The target
    //  is a jump thunk into the SecuROM section, so its real body is not
    //  recoverable from the available disassembly - left unimplemented.
}

void RigidBody::GetVelocityAtLocalPos(int* args)
{
    args[0] = 0;
    args[1] = 0;
    args[2] = 0;
}

void RigidBody::GetVelocityAtGlobalPos(int* args)
{
    args[0] = 0;
    args[1] = 0;
    args[2] = 0;
}

void RigidBody::Reset(int* args)
{
    //  @883EC0: the native body is a single 'ret 4' - nothing to reset.
}

void RigidBody::SetBoxInertialMatrix(int* args)
{
    SetBoxInertialMatrix_Impl({ (float)args[0], (float)args[1], (float)args[2], 0 });
}

void RigidBody::SetEllipsoidInertialMatrix(int* args)
{
    SetEllipsoidInertialMatrix_Impl({ (float)args[0], (float)args[1], (float)args[2], 0 });
}

void RigidBody::Register()
{
    tRigidBody = new EntityType("RigidBody");
    tRigidBody->InheritFrom(tNode);
    tRigidBody->SetCreator((CREATOR)Create);

    tRigidBody->RegisterProperty(tNUMBER, "coll_mass", (EntityGetterFunction)&GetCollMass, (EntitySetterFunction)&SetCollMass, "control=slider|min=0.01|max=100", 13);
    tRigidBody->RegisterProperty(tNUMBER, "Elasticity", (EntityGetterFunction)&GetElasticity, (EntitySetterFunction)&SetElasticity, nullptr, 14);
    tRigidBody->RegisterProperty(tTRUTH, "Grounded", (EntityGetterFunction)&IsGrounded, (EntitySetterFunction)&SetIsGrounded, nullptr);
    tRigidBody->RegisterProperty(tVECTOR, "angularmomentum", (EntityGetterFunction)&GetAngularMomentum, (EntitySetterFunction)&SetAngularMomentum, nullptr, 10);
    tRigidBody->RegisterProperty(tVECTOR, "coll_linear_speed", (EntityGetterFunction)&GetLinearVelocity, (EntitySetterFunction)&SetLinearVelocity, nullptr, 12);
    tRigidBody->RegisterProperty(tVECTOR, "coll_angular_speed", (EntityGetterFunction)&GetAngularVelocity, (EntitySetterFunction)&SetAngularVelocity, nullptr, 11);
    tRigidBody->RegisterProperty(tQUATERNION, "Orientation_t", (EntityGetterFunction)&GetOrientationT, (EntitySetterFunction)&SetOrientationT, nullptr, 15);
    tRigidBody->RegisterProperty(tVECTOR, "Position_t", (EntityGetterFunction)&GetPositionT, (EntitySetterFunction)&SetPositionT, nullptr, 16);

    tRigidBody->RegisterScript("TestAndResolveCollision(number):integer", (EntityFunctionMember)&TestAndResolveCollision);
    tRigidBody->RegisterScript("getvelocityatlocalpos(vector):vector", (EntityFunctionMember)&GetVelocityAtLocalPos);
    tRigidBody->RegisterScript("getvelocityatglobalpos(vector):vector", (EntityFunctionMember)&GetVelocityAtGlobalPos);
    tRigidBody->RegisterScript("reset", (EntityFunctionMember)&Reset);
    tRigidBody->RegisterScript("SetBoxInertiaMatrix(vector)", (EntityFunctionMember)&SetBoxInertialMatrix);
    tRigidBody->RegisterScript("SetEllipsoidInertiaMatrix(vector)", (EntityFunctionMember)&SetEllipsoidInertialMatrix);

    CommandDoCollisionGameLogic = GetCommand("command_do_collision_game_logic", true);
    CommandGetContactAction = GetCommand("command_get_contact_action(integer):integer", true);

    tRigidBody->PropagateProperties();
}

void RigidBody::SetEllipsoidInertialMatrix_Impl(const Vector4f& pos)
{
    //  @9335D0: solid ellipsoid, I = m/5 * (b^2 + c^2) ...
    m_UnkVec_1 = pos;
    field_D8 = 2;

    SetInertialMatrix(m_Matrix, &field_94, pos, 0.2f);
}

void RigidBody::SetBoxInertialMatrix_Impl(const Vector4f& pos)
{
    //  @9332C0: solid box, I = m/3 * (b^2 + c^2) ...
    m_UnkVec_1 = pos;
    field_D8 = 1;

    SetInertialMatrix(m_Matrix, &field_94, pos, 1.f / 3.f);
}

RigidBody* RigidBody::Create(AllocatorIndex)
{
    return new RigidBody;
}
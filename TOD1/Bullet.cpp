#include "Bullet.h"
#include "Scene.h"
#include "NumberType.h"
#include "IntegerType.h"
#include "Random.h"

EntityType* tBullet;

int Bullet::TakeAHitCommand;
int Bullet::BulletImpactCommand;

Bullet::~Bullet()
{
    MESSAGE_CLASS_DESTROYED(Bullet);

    delete m_SceneBufferPtr;
    delete m_Lighting;
}

Bullet::Bullet()
{
    //  REA: 0x8C9ED0 (Bullet::Bullet). Observed: vector member init (begin/end/
    //  capacity zeroed with the tagged allocator words), field_160=1, field_164=-1,
    //  m_Speed=100 (@9B39C0), m_Range=250 (@9CA124), m_DamageType=0,
    //  m_ImpulseMultiplier=1 (@9B33EC), m_BulletShellsTotal=10, then per shell:
    //  push a zeroed BulletShell and a flagged CollisionProbe; finally set the
    //  quad-tree user-type bit27 and clear m_CurrentBulletShellsNumber.
    MESSAGE_CLASS_CREATED(Bullet);

    m_Lighting = nullptr;
    field_160 = 1;
    field_164 = -1;
    m_Speed = 100.0f;
    m_Range = 250.0f;
    m_DamageType = NULL;
    m_ImpulseMultiplier = 1.0f;
    m_BulletShellsTotal = 10;
    m_CurrentBulletShellsNumber = NULL;

    for (unsigned int i = 0; i < m_BulletShellsTotal; i++)
    {
        BulletShell bulletshell;
        bulletshell.m_Vec_5 = BuiltinType::ZeroVector;
        m_BulletShellsList.push_back(bulletshell);

        CollisionProbe* colprobe = (CollisionProbe*)tCollisionProbe->CreateNode();
        colprobe->SetFlags(0x20);
        m_CollisionProbesList.push_back((int)colprobe);
    }

    m_QuadTree->m_UserType = (m_QuadTree->m_UserType & 0xFFFFFF) | (m_QuadTree->m_UserType & 0xFF000000) | 0x8000000;
    m_SceneBufferPtr = nullptr;
    m_CurrentBulletShellsNumber = NULL;
}

void Bullet::ClearBullets()
{
    //  REA: @8C99F0 is a SecuROM slot thunk in the dump (jmp [0x12B0884] ->
    //  the empty stub FUN_01311C00 -> dispatcher FUN_CB86D0); the bytes after
    //  the slot jump are VM bytecode, so the native body is not recoverable
    //  from the image. Called from the rewind entry in Scene::Update, where
    //  it must invalidate every live bullet. Port equivalent: walk
    //  Scene::ModelsList (@A3DD2C, every tModel-derived node) for tBullet
    //  instances and clear their shells via the ported ClearShells (@8CB130).
    for (Model* taggedModel : Scene::ModelsList)
    {
        //  Native entries are tagged Model* words (_894850 sets
        //  the low bits); untag before use. _893B30 clears the
        //  tags every frame, but the rewind entry can run first.
        Model* const model = reinterpret_cast<Model*>(reinterpret_cast<uintptr_t>(taggedModel) & ~uintptr_t(3));
        for (EntityType* type = ((Node*)model)->m_ScriptEntity; type; type = type->Parent)
        {
            if (type == tBullet)
            {
                ((Bullet*)model)->ClearShells();
                break;
            }
        }
    }
}

void Bullet::ClearShells()
{
    for (unsigned int i = 0; i < m_BulletShellsList.size(); ++i)
    {
        m_BulletShellsList[i].m_Vec_5 = BuiltinType::ZeroVector;
        m_BulletShellsList[i].field_5D = NULL;
    }
}

const float Bullet::GetSpeed() const
{
    return m_Speed;
}

void Bullet::SetSpeed(const float speed)
{
    m_Speed = speed;
}

const float Bullet::GetRange() const
{
    return m_Range;
}

void Bullet::SetRange(const float range)
{
    m_Range = range;
}

const int Bullet::GetDamageType() const
{
    return m_DamageType;
}

void Bullet::SetDamageType(const int damagetype)
{
    m_DamageType = damagetype;
}

const float Bullet::GetImpulseMultiplier() const
{
    return m_ImpulseMultiplier;
}

void Bullet::SetImpulseMultiplier(const float multiplier)
{
    m_ImpulseMultiplier = multiplier;
}

namespace
{
    inline Vector4f Cross3(const Vector4f& a, const Vector4f& b)
    {
        return Vector4f(
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x,
            0.0f);
    }

    //  @468D00: build an orthonormal basis (row-major 4x4) from a forward and up vector.
    void BuildBasis(Vector4f* basis, const Vector4f& forward, const Vector4f& up)
    {
        float fx = forward.x;
        float fy = forward.y;
        float fz = forward.z;
        const float invLen = 1.0f / sqrtf(fx * fx + fy * fy + fz * fz);

        fx *= invLen;
        fy *= invLen;
        fz *= invLen;

        if (invLen == 0.0f)
            return;

        float ux = up.x;
        float uy = up.y;
        float uz = up.z;
        float dot = fx * ux + fy * uy + fz * uz;

        //  Forward and up are (nearly) parallel: try another up axis (x/y, x/z, y/z).
        if (fabsf(fabsf(dot) - 1.0f) <= 1e-5f)
        {
            ux = up.y;
            uy = up.x;
            dot = fx * ux + fy * uy + fz * uz;

            if (fabsf(fabsf(dot) - 1.0f) <= 1e-5f)
            {
                ux = up.z;
                uz = up.x;
                dot = fx * ux + fy * uy + fz * uz;

                if (fabsf(fabsf(dot) - 1.0f) <= 1e-5f)
                {
                    ux = up.x;
                    uy = up.z;
                    uz = up.y;
                    dot = fx * ux + fy * uy + fz * uz;

                    if (fabsf(fabsf(dot) - 1.0f) <= 1e-5f)
                    {
                        basis[0] = Vector4f(1.0f, 0.0f, 0.0f, 0.0f);
                        basis[1] = Vector4f(0.0f, 1.0f, 0.0f, 0.0f);
                        basis[2] = Vector4f(0.0f, 0.0f, 1.0f, 0.0f);
                        basis[3] = Vector4f(0.0f, 0.0f, 0.0f, 1.0f);
                        return;
                    }
                }
            }
        }

        ux -= fx * dot;
        uy -= fy * dot;
        uz -= fz * dot;

        const float invLen2 = 1.0f / sqrtf(ux * ux + uy * uy + uz * uz);
        ux *= invLen2;
        uy *= invLen2;
        uz *= invLen2;

        basis[0] = Cross3(Vector4f(ux, uy, uz, 0.0f), Vector4f(fx, fy, fz, 0.0f));
        basis[1] = Vector4f(ux, uy, uz, 0.0f);
        basis[2] = Vector4f(fx, fy, fz, 0.0f);
        basis[3] = Vector4f(0.0f, 0.0f, 0.0f, 1.0f);
    }

    //  @466280/@467770: basis = basis * RotateX(angle).
    void RotateBasisX(Vector4f* basis, const float angle)
    {
        const float s = sinf(angle);
        const float c = cosf(angle);

        for (int i = 0; i < 4; ++i)
        {
            const float y = basis[i].y * s - basis[i].z * c;
            const float z = basis[i].y * c + basis[i].z * s;
            basis[i].y = y;
            basis[i].z = z;
        }
    }

    //  @466360/@467B50: basis = basis * RotateY(angle).
    void RotateBasisY(Vector4f* basis, const float angle)
    {
        const float s = sinf(angle);
        const float c = cosf(angle);

        for (int i = 0; i < 4; ++i)
        {
            const float x = basis[i].x * s + basis[i].z * c;
            const float z = -basis[i].x * c + basis[i].z * s;
            basis[i].x = x;
            basis[i].z = z;
        }
    }

    //  Row-major 4x4 post-multiplication: lhs = lhs * rhs.
    void MultiplyBasis(Vector4f* lhs, const Vector4f* rhs)
    {
        Vector4f result[4];
        for (int i = 0; i < 4; ++i)
        {
            result[i].x = lhs[i].x * rhs[0].x + lhs[i].y * rhs[1].x + lhs[i].z * rhs[2].x + lhs[i].a * rhs[3].x;
            result[i].y = lhs[i].x * rhs[0].y + lhs[i].y * rhs[1].y + lhs[i].z * rhs[2].y + lhs[i].a * rhs[3].y;
            result[i].z = lhs[i].x * rhs[0].z + lhs[i].y * rhs[1].z + lhs[i].z * rhs[2].z + lhs[i].a * rhs[3].z;
            result[i].a = lhs[i].x * rhs[0].a + lhs[i].y * rhs[1].a + lhs[i].z * rhs[2].a + lhs[i].a * rhs[3].a;
        }

        for (int i = 0; i < 4; ++i)
            lhs[i] = result[i];
    }
}

//  @8CA120: fire the current shell along the direction given by inVec2, starting at inVec1.
//  Each shell's 4x4 basis is the orientation built from inVec2 (jittered by a random
//  rotation of up to +/- a6 degrees) and its translation row is set to inVec1. The
//  collision probe is placed halfway along the bullet's range and updated for the line.
void Bullet::Shoot_Impl(const Vector4f& inVec1, const Vector4f& inVec2, EntityType* ignoredNode1, bool a4, bool a5, const float a6, const int iterations, const int a8, const int a9, bool a10, const float speedMultiplier, EntityType* ignoredNode2)
{
    if (iterations <= 0)
        return;

    const float spread = DEG2RAD(a6);

    for (int i = iterations; i; --i)
    {
        BulletShell& shell = m_BulletShellsList[m_CurrentBulletShellsNumber];
        CollisionProbe* probe = (CollisionProbe*)m_CollisionProbesList[m_CurrentBulletShellsNumber];

        Vector4f orientation[4];
        BuildBasis(orientation, inVec2, BuiltinType::UpVector);

        Vector4f basis[4];
        basis[0] = BuiltinType::RightVector;
        basis[1] = BuiltinType::UpVector;
        basis[2] = BuiltinType::InVector;
        basis[3] = Vector4f(0.0f, 0.0f, 0.0f, 1.0f);   //  Raw layout of BuiltinType::Orient.

        RotateBasisX(basis, (Random::Float() * 2.0f - 1.0f) * spread);
        RotateBasisY(basis, (Random::Float() * 2.0f - 1.0f) * spread);
        MultiplyBasis(basis, orientation);

        //  Velocity: InVector (0,0,1,0) transformed by the basis, i.e. row 2 + row 3.
        const float speed = m_Speed * speedMultiplier;
        Vector4f velocity(
            (basis[2].x + basis[3].x) * speed,
            (basis[2].y + basis[3].y) * speed,
            (basis[2].z + basis[3].z) * speed,
            0.0f);

        shell.m_RightVec = basis[0];
        shell.m_UpVec = basis[1];
        shell.m_InVec = basis[2];
        shell.m_OrientVec = inVec1;

        shell.field_50 = m_Range;
        shell.field_54 = 0.0f;
        shell.m_IgnoredEntity = ignoredNode1;
        shell.field_5C = a4;
        shell.field_5D = a5;
        shell.field_5E = a10;
        shell.field_60 = a8;
        shell.field_64 = a9;

        probe->IgnoreNode_Impl((Node*)ignoredNode1);
        if (ignoredNode2)
            probe->IgnoreNode_Impl((Node*)ignoredNode2);

        //  NOTE: m_LineThickness = 0.05f cannot be set here (protected, no exact
        //  public setter); it is unused by the collision update.
        int lineMode = 0;
        probe->SetLineMode(&lineMode);

        const float invLen = 1.0f / sqrtf(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z);
        const Vector4f direction(velocity.x * invLen, velocity.y * invLen, velocity.z * invLen, 0.0f);
        const Vector4f end(
            inVec1.x + direction.x * m_Range,
            inVec1.y + direction.y * m_Range,
            inVec1.z + direction.z * m_Range,
            inVec1.a);

        probe->SetPos(Vector4f(
            (end.x + inVec1.x) * 0.5f,
            (end.y + inVec1.y) * 0.5f,
            (end.z + inVec1.z) * 0.5f,
            inVec1.a));
        probe->SetRadius(m_Range * 0.5f);
        probe->SetAngle(-1.0f);
        probe->Update_Impl(true, inVec1, end);

        int collisionMask = 3;
        probe->SetCollisionMask(&collisionMask);

        m_CurrentBulletShellsNumber++;
        if (m_CurrentBulletShellsNumber >= (int)m_BulletShellsTotal)
            m_CurrentBulletShellsNumber = 0;
    }
}

void Bullet::Shoot(int* args)
{
    const Vector4f vec1((float)args[0], (float)args[1], (float)args[2], 0);
    const Vector4f vec2((float)args[3], (float)args[4], (float)args[5], 0);
    EntityType* ent = (EntityType*)args[6];
    EntityType* ent2 = (EntityType*)args[15];

    Shoot_Impl(vec1, vec2, ent, args[7], (float)args[8], (float)args[9], args[10], args[11], args[12], args[13], (float)args[14], ent2);
}

Bullet* Bullet::Create(AllocatorIndex)
{
    return new Bullet();
}

void Bullet::Register()
{
    tBullet = new EntityType("Bullet");
    tBullet->InheritFrom(tModel);
    tBullet->SetCreator((CREATOR)Create);

    tBullet->RegisterProperty(tNUMBER, "speed", (EntityGetterFunction)&GetSpeed, (EntitySetterFunction)&SetSpeed, "control=slider|min=0|max=100");
    tBullet->RegisterProperty(tNUMBER, "range", (EntityGetterFunction)&GetRange, (EntitySetterFunction)&SetRange, "control=slider|min=0|max=500");
    tBullet->RegisterProperty(tINTEGER, "damage_type", (EntityGetterFunction)&GetDamageType, (EntitySetterFunction)&SetDamageType, "control=autodropdown|DamageType");
    tBullet->RegisterProperty(tNUMBER, "impulse_multiplier", (EntityGetterFunction)&GetImpulseMultiplier, (EntitySetterFunction)&SetImpulseMultiplier, "control=string");

    tBullet->RegisterScript("shoot(vector,vector,entity,truth,truth,number,integer,integer,number,truth,number,entity)", (EntityFunctionMember)&Shoot, NULL, NULL, NULL, nullptr, nullptr);

    Bullet::TakeAHitCommand = GetCommand("take_a_hit(number,entity,entity,entity,vector,vector,integer)", true);
    Bullet::BulletImpactCommand = GetCommand("bullet_impact(entity,entity,integer,vector,vector,vector,entity,integer)", true);

    tBullet->PropagateProperties();
}

Bullet::BulletShell::BulletShell()
{
    MESSAGE_CLASS_CREATED(BulletShell);
}

Bullet::BulletShell::~BulletShell()
{
    MESSAGE_CLASS_DESTROYED(BulletShell);
}
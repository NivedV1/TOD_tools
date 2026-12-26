#include "ParticleSystem.h"
#include "ScriptDatabase.h"
#include "BuiltinType.h"
#include "FrameBuffer.h"
#include "NumberType.h"
#include "TruthType.h"
#include "IntegerType.h"
#include "StringType.h"
#include "VectorType.h"
#include "GeometryEffect.h"
#include "Scene.h"
#include "VirtualHud.h"
#include "GfxInternal.h"

bool ParticleSystem::LodAndFade;
Vector4f ParticleSystem::CameraOrigin = BuiltinType::ZeroVector;

EntityType* tParticleSystem;

ParticleSystem::ParticleSystem() : Node(NODE_MASK_POSITION | NODE_MASK_QUADTREE)
{
    MESSAGE_CLASS_CREATED(ParticleSystem);

    field_E4 = 0;
    field_E8 = 1;
    field_EC = -1;
    m_FrameBuffer = nullptr;
    m_IndexInSceneList = -1;

    //  Native @8EB650 calls the shortest-arc helper @46BD70 with
    //  from=@9B70C4 (0,0,1,0) and to=@9B70B4 (0,1,0,0), then SetOrient()s the
    //  result. @46BD70 forms axis=cross(from,to)=(-1,0,0) scaled by
    //  sin(-angle/2) (angle between the vectors is 90 degrees), giving
    //  (x,y,z,w)=(+0.7071,0,0,+0.7071) in its memory layout -- the identity
    //  fallback copied from @9B70D4 confirms that (x,y,z,w) order.
    //  Orientation stores (w,x,y,z), so both leading components are
    //  +sqrt(1/2). (This sign convention differs from Character.cpp's
    //  QuatFromTo reading of the same helper.)
    SetOrient(Orientation(0.70710678f, 0.70710678f, 0.0f, 0.0f));

    LodAndFade = Script::LodAndFade;

    m_Properties.CalculateEmitterLength();
}

ParticleSystem::~ParticleSystem()
{
    MESSAGE_CLASS_DESTROYED(ParticleSystem);

    delete m_FrameBuffer;
}

void ParticleSystem::Instantiate()
{
}

//  Q532: the native ParticleSystem vtable slot 0x44 (GetBounds) points at
//  HavocPlaceHolder::GetBounds @8CD1A0, which returns a fixed bounds with
//  radius 0x461c4000 = 9984.0f. Node::GetBounds returns radius 0, and
//  AuxQuadTree::Refresh only adds a node to the scene render list when its
//  bounds radius is >= 30, so without this override an emitter is never
//  added to the render list.
Vector4f* ParticleSystem::GetBounds(Vector4f& outBounds)
{
    outBounds = { 0.0f, 0.0f, 0.0f, 9984.0f };   //  native HavocPlaceHolder::GetBounds @8CD1A0
    return &outBounds;
}

void ParticleSystem::Render()
{
}

void ParticleSystem::SpawnWithEmitter()
{
    //  @8E6EF0 is a thunk (jmp @68B177, a SecuROM indirection) to the body at
    //  @8E6EF5. The native takes the Scene singleton in EAX; the port reads the
    //  same object through Scene::SceneInstance.
    Camera* camera = Scene::SceneInstance->m_ActiveCamera;
    if (!camera)
        return;

    DirectX::XMMATRIX worldMat;
    GetWorldMatrix(worldMat);

    Vector4f spawnPosition;

    if (!m_Properties.m_Flags.UsesVirtualHud)
    {
        //  Project the emitter position onto the virtual screen space expected
        //  by ParticleSystemInfo::SpawnParticle. The native calls
        //  GetViewportResolution four times and tan(pi/180 * 35) once.
        const ScreenResolution& resolution = g_GfxInternal->GetViewportResolution();
        const float screenWidth = (float)resolution.x;
        const float screenHeight = (float)resolution.y;

        const float ndcX = (XMMatrixComp(worldMat, 3, 0) / screenWidth) * 2.f - 1.f;
        const float ndcY = 0.f - ((XMMatrixComp(worldMat, 3, 1) / screenHeight) * 2.f - 1.f);
        const float aspectRatio = screenWidth / screenHeight;
        const float tanHalfFov = tanf(0.017453292f * 35.f);
        //  Native constant @9BF974 = 1/180.
        const float screenScale = screenWidth * 0.0055555557f;

        spawnPosition.x = (tanHalfFov * ndcX) * screenScale;
        spawnPosition.y = ((tanHalfFov / aspectRatio) * ndcY) * screenScale;
        spawnPosition.z = screenScale;
        spawnPosition.a = 0.f;
    }
    else
    {
        const Vector4f emitterPosition(
            XMMatrixComp(worldMat, 3, 0),
            XMMatrixComp(worldMat, 3, 1),
            XMMatrixComp(worldMat, 3, 2),
            XMMatrixComp(worldMat, 3, 3));

        VirtualHud::VirtualHudInstance.LimitCoordsToScreen(spawnPosition, emitterPosition);
    }

    Orientation orient;
    GetOrient(orient);
    m_Properties.SpawnParticle(camera->m_NodePosition, spawnPosition, orient);
}

const float ParticleSystem::GetEmitterFadeThreshold() const
{
    return (float)(m_Properties.m_EmitterFadeThreshold * (1.f / 255.f));
}

void ParticleSystem::SetEmitterFadeThreshold(const float threshold)
{
    // Q491 (Fable): native @0x8E6DB0. The in-range store scales the ARG (the
    // old port stored the constant 0.12*255); the <0.12 branch merges the flag
    // word (m_Flags & 0xEFF | 0x100) and falls through to store the scaled arg.
    if (threshold >= 0.12f || m_Flags.LSR)
    {
        if (threshold < 0.f)
        {
            m_Properties.m_EmitterFadeThreshold = 0;
            m_Properties.CalculateEmitterLength();
            return;
        }
        if (threshold > 1.f)
        {
            m_Properties.m_EmitterFadeThreshold = -1;
            m_Properties.CalculateEmitterLength();
            return;
        }
    }
    else
    {
        SetFlags(m_Flags.m_Flags & 0xEFF | 0x100);
    }

    m_Properties.m_EmitterFadeThreshold = (char)(threshold * 255.f + 0.5f);
    m_Properties.CalculateEmitterLength();
}

const float ParticleSystem::GetEmitterRadius() const
{
    return CharToFloatLimited(m_Properties.m_EmitterRadius, 100.f);
}

void ParticleSystem::SetEmitterRadius(const float radius)
{
    // Q491 (Fable): native @0x8E6E50. The ==20 sentinel maps to radius 1.0,
    // merges the flag word (m_Flags & 0xBFF | 0x400), and falls through to the
    // common scaled store instead of returning early.
    float r = radius;
    if (!m_Flags.ERR && r == 20.f)
    {
        SetFlags(m_Flags.m_Flags & 0xBFF | 0x400);
        r = 1.f;
    }

    if (r < 0.f)
    {
        m_Properties.m_EmitterRadius = 0;
        m_Properties.CalculateEmitterLength();
        return;
    }

    m_Properties.m_EmitterRadius = FloatToChar(322.56f * (r > 100.f ? 100.f : r));
    m_Properties.CalculateEmitterLength();
}

const bool ParticleSystem::UseRealTime() const
{
    return m_Properties.m_Flags.UseRealTime;
}

void ParticleSystem::SetUseRealTime(const bool enabled)
{
    m_Properties.m_Flags.UseRealTime = enabled;
}

const bool ParticleSystem::GetSep6() const
{
    return false;
}

void ParticleSystem::SetSep6(const bool)
{
}

const int ParticleSystem::GetMaxParticles() const
{
    return m_Properties.m_MaxParticles - 1;
}

void ParticleSystem::SetMaxParticles(int maxparticles)
{
    maxparticles++;

    ParticleA* particlesArray = (ParticleA*)m_Properties.m_ParticlesArray;
    m_Properties.m_MaxParticles = maxparticles;

    if (!particlesArray)
        return;

    while (particlesArray)
    {
        particlesArray->SetParticlesListSize(maxparticles);
        particlesArray = (ParticleA*)particlesArray->m_Next;
    }
}

namespace { unsigned Pfx_Pack12u(float scaled); }

const float ParticleSystem::GetEmitterLifeTime() const
{
    //  Q495 (Fable): native @0x793A80 reads the PACKED 12-bit sub-field: bits
    //  20-31 of the dword at m_Properties+0x24 (m_BirthDistFade), decoded with
    //  limit 60.0 -- not the char `m_EmitterLifeTime` at +0x16.
    return ShortToFloatLimited((unsigned short)((*(const unsigned*)&m_Properties.m_BirthDistFade) >> 20), 60.f);
}

void ParticleSystem::SetEmitterLifeTime(const float emitterlifetime)
{
    //  Q495 (Fable): native @0x826180 (was an empty stub). Clamp to 60, pack
    //  12 unsigned bits at dword@+0x24 bits 20-31, mirror into the live
    //  ParticleA's m_BirthDistFade, set flag bit 12 and recompute emitter length.
    unsigned encoded = 0;
    if (emitterlifetime >= 0.f)
    {
        const float v = emitterlifetime > 60.f ? 60.f : emitterlifetime;
        encoded = Pfx_Pack12u(v * 2232593.0f);
    }

    unsigned* d = (unsigned*)&m_Properties.m_BirthDistFade;
    *d = (*d & 0xFFFFF) | (encoded << 20);

    if (m_Properties.m_Particles)
        ((Particle*)m_Properties.m_Particles)->m_BirthDistFade = emitterlifetime;

    m_Properties.m_Flags._12 = 1;   //  native: dword@+0x34 |= 0x1000
    m_Properties.CalculateEmitterLength();
}

const bool ParticleSystem::GetSep3() const
{
    return false;
}

void ParticleSystem::SetSep3(const bool)
{
}

namespace
{
    //  12-bit signed MINI-FLOAT decoder. The original inlines this identical sequence into every
    //  accessor that uses it; one shared helper is semantically identical. Sign bit 0x10, 7-bit
    //  mantissa 0xfe0 with an implicit 0x1000, shifted left by (exp - 1). Inverse of the packer
    //  below (native FUN_008e5760).
    float Pfx_MiniFloat(unsigned packed, const float scale)
    {
        const unsigned e = packed & 0xf;
        const unsigned sh = (e == 0) ? 0 : (e - 1);
        int v = (int)(((0u - (unsigned)(e != 0)) & 0x1000u) | (packed & 0xfe0u)) << (sh & 0x1f);
        if (packed & 0x10)
            v = -v;
        return (float)v * scale;
    }

    //  12-bit signed compander. Encodes the MAGNITUDE into mantissa+exponent and carries the sign
    //  separately in bit 0x10, so it round-trips with Pfx_MiniFloat (which negates after shifting).
    unsigned Pfx_Pack12s(const float scaled)
    {
        const int i = (int)fabsf(scaled);
        unsigned e = 0;
        for (int t = i; 0x1fff < t; t >>= 1)
            e++;
        const unsigned m = (unsigned)((1 << (e + 4)) + i) >> e;
        if (0xfff < m)
            e++;
        return (scaled < 0.f) ? ((m & 0xfe0) | 0x10 | e) : ((m & 0xfe0) | e);
    }

    //  ParticleGravity mini-float scale (DAT_009d26e4).
    const float kPfx_MF_Gravity = 7.47980e-07f;

    //  12-bit unsigned compander (native FUN_00424d10), inverse of the
    //  high 12 bits decoded by ShortToFloatLimited: mantissa 0xff0, 4-bit exponent.
    inline unsigned Pfx_Pack12u(float scaled)
    {
        int i = (int)scaled;
        unsigned e = 0;
        for (int t = i; 0x1fff < t; t >>= 1)
            e++;
        unsigned m = (unsigned)((1 << (e + 3)) + i) >> e;
        if (0xfff < m)
            e++;
        return (m & 0xff0) | e;
    }
}

const float ParticleSystem::GetParticleGravity() const
{
    return Pfx_MiniFloat(*(const unsigned*)((const unsigned char*)&m_Properties + 0x04) >> 0x14, kPfx_MF_Gravity);
}

void ParticleSystem::SetParticleGravity(const float gravity)
{
    //  Bits 20..31 of the dword at m_Properties+0x04, clamped to [-100, 100].
    const float clamped = gravity < -100.f ? -100.f : (gravity > 100.f ? 100.f : gravity);
    const unsigned packed = Pfx_Pack12s(clamped * 1336934.4f);
    unsigned* d = (unsigned*)((unsigned char*)&m_Properties + 0x04);
    *d = (*d & ~(0xfffu << 20)) | ((packed & 0xfffu) << 20);
}

void ParticleSystem::TriggerWithPosition(int* args)
{
}

void ParticleSystem::TriggerWithEntity(int* args)
{
}

void ParticleSystem::TriggerWithEntityPosition(int* args)
{
}

void ParticleSystem::TriggerDefault(int* args)
{
}

void ParticleSystem::sKillEmitters(int* args)
{
}

void ParticleSystem::StopEmitters(int* args)
{
}

void ParticleSystem::SpawnParticles(int* args)
{
}

void ParticleSystem::KillDefault(int* args)
{
    //  @8EB500: the script argument is unused; the native operates on `this`.
    (void)args;

    m_Properties.RemoveParticles(m_NodePosition, false);

    //  The native then calls @8E6CF0 and @8E6D50 with (this, this, false).
    //  Both entries are SecuROM-wrapped (indirect jumps into the encrypted
    //  .securom section), so their bodies are not recoverable from the dump.
}

void ParticleSystem::KillAll(int* args)
{
    m_Properties.KillAll();
}

void ParticleSystem::KillEmitters(const bool onlyUnloaded, const bool onlyEffects)
{
    //  @8E7160 (native body is behind a protected thunk): walk every entity
    //  and clear the particle lists of the particle systems found there.
    for (Entity* entity = g_AssetManager->FindFirstEntity(); entity;
         entity = g_AssetManager->FindNextEntity(entity))
    {
        bool isParticleSystem = false;
        bool isEffect = false;

        for (EntityType* script = entity->m_ScriptEntity; script; script = script->Parent)
        {
            if (script == tParticleSystem)
                isParticleSystem = true;
            if (script == tGeometryEffect)
                isEffect = true;
        }

        if (!isParticleSystem || (onlyEffects && !isEffect))
            continue;

        //  onlyUnloaded distinguishes emitter sources; the cached particle list
        //  is the only one available to the port.
        (void)onlyUnloaded;
        ((ParticleSystem*)entity)->m_Properties.KillAll();
    }
}

void ParticleSystem::Register()
{
    tParticleSystem = new EntityType("ParticleSystem");
    tParticleSystem->InheritFrom(tNode);
    tParticleSystem->SetCreator((CREATOR)Create);

    tParticleSystem->RegisterProperty(tNUMBER, "EmitterFadeThreshold", (EntityGetterFunction)&GetEmitterFadeThreshold, (EntitySetterFunction)&SetEmitterFadeThreshold, "control=slider|min=0|max=0.5|step=0.01");
    tParticleSystem->RegisterProperty(tNUMBER, "EmitterRadius", (EntityGetterFunction)&GetEmitterRadius, (EntitySetterFunction)&SetEmitterRadius, "control=slider|min=0|max=50");
    tParticleSystem->RegisterProperty(tTRUTH, "UseRealTime", (EntityGetterFunction)&UseRealTime, (EntitySetterFunction)&SetUseRealTime, "control=truth");

    tParticleSystem->RegisterProperty(tTRUTH, "sep6", (EntityGetterFunction)&GetSep6, (EntitySetterFunction)&SetSep6, "control=drawline|name=Emitter Control");
    tParticleSystem->RegisterProperty(tINTEGER, "MaxParticles", (EntityGetterFunction)&GetMaxParticles, (EntitySetterFunction)&SetMaxParticles, "control=string");
    tParticleSystem->RegisterProperty(tNUMBER, "EmitterLifeTime", (EntityGetterFunction)&GetEmitterLifeTime, (EntitySetterFunction)&SetEmitterLifeTime, "control=slider|min=0|max=60");
    //tParticleSystem->RegisterProperty(tNUMBER, "EmitterDelay", (EntityGetterFunction)&GetEmitterDelay, (EntitySetterFunction)&SetEmitterDelay, "control=slider|min=0|max=10");
    //tParticleSystem->RegisterProperty(tTRUTH, "LinkNext", (EntityGetterFunction)&LinkNext, (EntitySetterFunction)&SetLinkNext, "control=truth");
    //tParticleSystem->RegisterProperty(tTRUTH, "InitialTrigger", (EntityGetterFunction)&InitialTrigger, (EntitySetterFunction)&SetInitialTrigger, "control=truth");

    //tParticleSystem->RegisterProperty(tTRUTH, "sep1", (EntityGetterFunction)&GetSep1, (EntitySetterFunction)&SetSep1, "control=drawline|name=Particle Appearence");
    //tParticleSystem->RegisterProperty(tSTRING, "Texture", (EntityGetterFunction)&GetTexture, (EntitySetterFunction)&SetTexture, "control=resource|type=*.bmp");
    //tParticleSystem->RegisterProperty(tSTRING, "ModelRes", (EntityGetterFunction)&GetModelRes, (EntitySetterFunction)&SetModelRes, "control=resource|type=*.model");
    //tParticleSystem->RegisterProperty(tNUMBER, "Opacity", (EntityGetterFunction)&GetOpacity, (EntitySetterFunction)&SetOpacity, "control=slider|min=0|max=1");
    //tParticleSystem->RegisterProperty(tNUMBER, "OpacityVariation", (EntityGetterFunction)&GetOpacityVariation, (EntitySetterFunction)&SetOpacityVariation, "control=slider|min=0|max=100|step=0.5");
    //tParticleSystem->RegisterProperty(tINTEGER, "BlendMode", (EntityGetterFunction)&GetBlendMode, (EntitySetterFunction)&SetBlendMode, "control=dropdown|Normal=0|Add=1");
    //tParticleSystem->RegisterProperty(tVECTOR, "ColorVector", (EntityGetterFunction)&GetColorVector, (EntitySetterFunction)&SetColorVector, "control=colorrgb");

    //tParticleSystem->RegisterProperty(tTRUTH, "sep2", (EntityGetterFunction)&GetSep2, (EntitySetterFunction)&SetSep2, "control=drawline|name=Particle Life Time");
    //tParticleSystem->RegisterProperty(tNUMBER, "LifeTime", (EntityGetterFunction)&GetLifeTime, (EntitySetterFunction)&SetLifeTime, "control=slider|min=0|max=10");
    //tParticleSystem->RegisterProperty(tNUMBER, "LifeTimeVariation", (EntityGetterFunction)&GetLifeTimeVariation, (EntitySetterFunction)&SetLifeTimeVariation, "control=slider|min=0|max=100|step=0.5");
    //tParticleSystem->RegisterProperty(tTRUTH, "ExplicitBirthOnly", (EntityGetterFunction)&ExplicitBirthOnly, (EntitySetterFunction)&SetExplicitBirthOnly, "control=truth");
    //tParticleSystem->RegisterProperty(tNUMBER, "BirthRate", (EntityGetterFunction)&GetBirthRate, (EntitySetterFunction)&SetBirthRate, "control=slider|min=0|max=1");
    //tParticleSystem->RegisterProperty(tNUMBER, "BirthRateVariation", (EntityGetterFunction)&GetBirthRateVariation, (EntitySetterFunction)&SetBirthRateVariation, "control=slider|min=0|max=100|step=0.5");
    //tParticleSystem->RegisterProperty(tNUMBER, "BirthDistance", (EntityGetterFunction)&GetBirthDistance, (EntitySetterFunction)&SetBirthDistance, "control=slider|min=0|max=1");
    //tParticleSystem->RegisterProperty(tNUMBER, "BirthDistFade", (EntityGetterFunction)&GetBirthDistFade, (EntitySetterFunction)&SetBirthDistFade, "control=slider|min=0|max=1");
    //tParticleSystem->RegisterProperty(tNUMBER, "FadeInTime", (EntityGetterFunction)&GetFadeInTime, (EntitySetterFunction)&SetFadeInTime, "control=slider|min=0|max=10");
    //tParticleSystem->RegisterProperty(tNUMBER, "FadeOutTime", (EntityGetterFunction)&GetFadeOutTime, (EntitySetterFunction)&SetFadeOutTime, "control=slider|min=0|max=10");

    //tParticleSystem->RegisterProperty(tTRUTH, "sep5", (EntityGetterFunction)&GetSep5, (EntitySetterFunction)&SetSep5, "control=drawline|name=Particle Size");
    //tParticleSystem->RegisterProperty(tNUMBER, "Size", (EntityGetterFunction)&GetSize, (EntitySetterFunction)&SetSize, "control=slider|min=0|max=10");
    //tParticleSystem->RegisterProperty(tNUMBER, "SizeVariation", (EntityGetterFunction)&GetSizeVariation, (EntitySetterFunction)&SetSizeVariation, "control=slider|min=0|max=400|step=2");
    //tParticleSystem->RegisterProperty(tNUMBER, "GrowthFactor", (EntityGetterFunction)&GetGrowthFactor, (EntitySetterFunction)&SetGrowthFactor, "control=slider|min=-99|max=201");
    //tParticleSystem->RegisterProperty(tTRUTH, "GrowthFade", (EntityGetterFunction)&GrowthFade, (EntitySetterFunction)&SetGrowthFade, "control=truth");

    //tParticleSystem->RegisterProperty(tTRUTH, "sep4", (EntityGetterFunction)&GetSep4, (EntitySetterFunction)&SetSep4, "control=drawline|name=Initial State");
    //tParticleSystem->RegisterProperty(tNUMBER, "RandomOffsetX", (EntityGetterFunction)&GetRandomOffsetX, (EntitySetterFunction)&SetRandomOffsetX, "control=slider|min=0|max=1");
    //tParticleSystem->RegisterProperty(tNUMBER, "RandomOffsetY", (EntityGetterFunction)&GetRandomOffsetY, (EntitySetterFunction)&SetRandomOffsetY, "control=slider|min=0|max=1");
    //tParticleSystem->RegisterProperty(tNUMBER, "RandomOffsetZ", (EntityGetterFunction)&GetRandomOffsetZ, (EntitySetterFunction)&SetRandomOffsetZ, "control=slider|min=0|max=1");
    //tParticleSystem->RegisterProperty(tNUMBER, "DirVariation", (EntityGetterFunction)&GetDirVariation, (EntitySetterFunction)&SetDirVariation, "control=slider|min=0|max=180");
    //tParticleSystem->RegisterProperty(tNUMBER, "DirScaleX", (EntityGetterFunction)&GetDirScaleX, (EntitySetterFunction)&SetDirScaleX, "control=slider|min=0|max=100|step=0.5");
    //tParticleSystem->RegisterProperty(tNUMBER, "DirScaleY", (EntityGetterFunction)&GetDirScaleY, (EntitySetterFunction)&SetDirScaleY, "control=slider|min=0|max=100|step=0.5");
    //tParticleSystem->RegisterProperty(tNUMBER, "DirScaleZ", (EntityGetterFunction)&GetDirScaleZ, (EntitySetterFunction)&SetDirScaleZ, "control=slider|min=0|max=100|step=0.5");
    //tParticleSystem->RegisterProperty(tTRUTH, "DirScaleZRing", (EntityGetterFunction)&DirScaleZRing, (EntitySetterFunction)&SetDirScaleZRing, "control=truth");
    //tParticleSystem->RegisterProperty(tNUMBER, "Speed", (EntityGetterFunction)&GetSpeed, (EntitySetterFunction)&SetSpeed, "control=slider|min=0|max=10");
    //tParticleSystem->RegisterProperty(tNUMBER, "SpeedVariation", (EntityGetterFunction)&GetSpeedVariation, (EntitySetterFunction)&SetSpeedVariation, "control=slider|min=0|max=100|step=0.5");
    //tParticleSystem->RegisterProperty(tNUMBER, "InheritEmitterSpeed", (EntityGetterFunction)&GetInheritEmitterSpeed, (EntitySetterFunction)&SetInheritEmitterSpeed, "control=slider|min=0|max=100");
    //tParticleSystem->RegisterProperty(tNUMBER, "RotationX", (EntityGetterFunction)&GetRotationX, (EntitySetterFunction)&SetRotationX, "control=slider|min=-2|max=2");
    //tParticleSystem->RegisterProperty(tNUMBER, "RotationY", (EntityGetterFunction)&GetRotationY, (EntitySetterFunction)&SetRotationY, "control=slider|min=-2|max=2");
    //tParticleSystem->RegisterProperty(tNUMBER, "RotationZ", (EntityGetterFunction)&GetRotationZ, (EntitySetterFunction)&SetRotationZ, "control=slider|min=-2|max=2");
    //tParticleSystem->RegisterProperty(tNUMBER, "RotationVariation", (EntityGetterFunction)&GetRotationVariation, (EntitySetterFunction)&SetRotationVariation, "control=slider|min=0|max=2");
    //tParticleSystem->RegisterProperty(tTRUTH, "is_3d", (EntityGetterFunction)&Is3D, (EntitySetterFunction)&SetIs3D, "control=truth");
    //tParticleSystem->RegisterProperty(tINTEGER, "prioritylayer", (EntityGetterFunction)&GetPriorityLayer, (EntitySetterFunction)&SetPriorityLayer, "control=dropdown|Plane0=0|Plane1=1|Plane2=2|Plane3=3|Plane4=4");
    //tParticleSystem->RegisterProperty(tTRUTH, "Has2DEmitter", (EntityGetterFunction)&Has3DEmitter, (EntitySetterFunction)&SetHas3DEmitter, "control=truth");
    //tParticleSystem->RegisterProperty(tTRUTH, "use_virtual_hud", (EntityGetterFunction)&UseVirtualHud, (EntitySetterFunction)&SetUseVirtualHud, "control=truth");
    //tParticleSystem->RegisterProperty(tINTEGER, "AxisAlign", (EntityGetterFunction)&GetAxisAlign, (EntitySetterFunction)&SetAxisAlign, "control=dropdown|None=0|X=1|Y=2|Z=3|XY=4|Speed=5");
    //tParticleSystem->RegisterProperty(tNUMBER, "TumbleSpeed", (EntityGetterFunction)&GetTumbleSpeed, (EntitySetterFunction)&SetTumbleSpeed, "control=slider|min=0|max=1");
    //tParticleSystem->RegisterProperty(tNUMBER, "TumbleAmp", (EntityGetterFunction)&GetTumbleAmp, (EntitySetterFunction)&SetTumbleAmp, "control=slider|min=0|max=1");
    //tParticleSystem->RegisterProperty(tNUMBER, "Turbulence", (EntityGetterFunction)&GetTurbulence, (EntitySetterFunction)&SetTurbulence, "control=slider|min=0|max=1");

    //tParticleSystem->RegisterProperty(tTRUTH, "sep3", (EntityGetterFunction)&GetSep3, (EntitySetterFunction)&SetSep3, "control=drawline|name=Static Forces");
    //tParticleSystem->RegisterProperty(tNUMBER, "ParticleGravity", (EntityGetterFunction)&GetParticleGravity, (EntitySetterFunction)&SetParticleGravity, "control=slider|min=-20|max=20");
    //tParticleSystem->RegisterProperty(tNUMBER, "GlobalWindFactor", (EntityGetterFunction)&GetGlobalWindFactor, (EntitySetterFunction)&SetGlobalWindFactor, "control=slider|min=0|max=100");
    //tParticleSystem->RegisterProperty(tNUMBER, "Friction", (EntityGetterFunction)&GetFriction, (EntitySetterFunction)&SetFriction, "control=slider|min=0|max=100|step=2");

    tParticleSystem->RegisterScript("Trigger(vector,quaternion)", (EntityFunctionMember)&TriggerWithPosition);
    tParticleSystem->RegisterScript("Trigger(entity)", (EntityFunctionMember)&TriggerWithEntity);
    tParticleSystem->RegisterScript("Trigger(entity,vector,quaternion)", (EntityFunctionMember)&TriggerWithEntityPosition);
    tParticleSystem->RegisterScript("TriggerDefault", (EntityFunctionMember)&TriggerDefault, 0, 0, 0, "control=button|text=Trigger");
    tParticleSystem->RegisterScript("KillEmitters(entity)", (EntityFunctionMember)&sKillEmitters);
    tParticleSystem->RegisterScript("StopEmitters(entity)", (EntityFunctionMember)&StopEmitters);
    tParticleSystem->RegisterScript("SpawnParticles(entity,integer)", (EntityFunctionMember)&SpawnParticles);
    tParticleSystem->RegisterScript("KillDefault", (EntityFunctionMember)&KillDefault);
    tParticleSystem->RegisterScript("KillAll", (EntityFunctionMember)&KillAll);

    tParticleSystem->PropagateProperties();
}

ParticleSystem* ParticleSystem::Create(AllocatorIndex)
{
    return new ParticleSystem;
}

float ParticleSystem::CharToFloatLimited(const unsigned char valueFrom, const float limitValue)
{
    const unsigned char fac0 = valueFrom & 7;
    //  fac1 must be wider than char: with fac0 != 0 the native code ORs
    //  256 into the mantissa (@424CB0), which an unsigned char truncates.
    const int fac1 = valueFrom & 248 | (fac0 != 0 ? 256 : 0);
    if (fac0 != 0)
        return (float)((fac1 << (fac0 - 1)) * (limitValue * 0.000031001986f));
    else
        return (float)(fac1 * (limitValue * 0.000031001986f));
}

float ParticleSystem::ShortToFloatLimited(const unsigned short valueFrom, const float limitValue)
{
    //  Q494 (Fable): fac1 was `unsigned char` while the masks are 0xFF0 | 0x1000
    //  (13 bits), truncating the whole mantissa. Native @0x424D60 is the same
    //  shape as CharToFloatLimited with a 4-bit exponent and 0xFF0|0x1000 mantissa.
    const unsigned fac0 = valueFrom & 0xF;
    const unsigned fac1 = (valueFrom & 0xFF0) | (fac0 != 0 ? 0x1000 : 0);
    if (fac0 != 0)
        return (float)(int)(fac1 << (fac0 - 1)) * (limitValue * 0.0000000074651609f);
    else
        return (float)(int)fac1 * (limitValue * 0.0000000074651609f);
}

char ParticleSystem::FloatToChar(float value)
{
    //  Verified against @424C60: (int)(value + 0.5), count halvings needed
    //  to drop below 512, rebuild as ((1 << (divisions + 2)) + value)
    //  >> divisions, bump divisions if that reached 256, then keep the
    //  mantissa field (& 248) and OR in the exponent field. The previous
    //  port used (1 << divisions) + 2 and always ORed divisions + 1,
    //  which corrupted small values (e.g. 0 encoded to 1 instead of 0);
    //  CharToFloatLimited above is the exact inverse.
    value += 0.5f;
    int valueInt = (int)value;
    const int valueIntCopy = valueInt;

    unsigned char divisions = 0;
    while (valueInt >= 512)
    {
        valueInt /= 2;
        divisions++;
    }

    valueInt = (1 << (divisions + 2)) + valueIntCopy;
    valueInt >>= divisions;
    if ((unsigned int)valueInt >= 256)
        divisions++;
    valueInt &= 248;
    valueInt |= divisions;

    return (char)valueInt;
}

void ParticleSystem::KillNewEffects(const float gameTime)
{
    Entity* effectEntity = g_AssetManager->FindFirstEntity();
    while (effectEntity)
    {
        if (effectEntity->m_ScriptEntity)
        {
            EntityType* entScript = effectEntity->m_ScriptEntity;
            while (tParticleSystem != entScript)
            {
                entScript = entScript->Parent;
                if (!entScript)
                    break;
            }

            if (entScript)
            {
                Particle* particle = ((ParticleSystem*)effectEntity)->m_Properties.m_ParticlesArray;
                while (particle)
                {
                    Particle* particleCopy = particle;
                    if (particle->m_StartTime >= gameTime)
                        ((ParticleSystem*)effectEntity)->m_Properties.RemoveParticle((ParticleA*)particle);
                    particle = particleCopy->m_Next;
                }
            }

            entScript = effectEntity->m_ScriptEntity;
            while (tGeometryEffect != entScript)
            {
                entScript = entScript->Parent;
                if (!entScript)
                    break;
            }

            if (entScript)
            {
                Effect* effect = ((GeometryEffect*)effectEntity)->m_Effect;
                while (effect)
                {
                    Effect* parentEffect = effect->m_ParentEffect;
                    if (effect->m_StartTime >= gameTime)
                        ((GeometryEffect*)effectEntity)->RemoveEffect(effect);
                    effect = parentEffect;
                }
            }
        }

        effectEntity = g_AssetManager->FindNextEntity(effectEntity);
    }
}

//  Q498 (Fable): native ctor @0x425470. The flags dword is initialized with
//  two masked ANDs whose net effect on zeroed memory is m_Flags = 0x100
//  (Is3D set, everything else clear), and m_Opacity is 0x80 (128/255).
//  Leaving the flags dword uninitialized made Has2DEmitter/UseRealTime
//  depend on stale heap contents.
ParticleSystemInfo::ParticleSystemInfo()
{
    MESSAGE_CLASS_CREATED(ParticleSystemInfo);

    *(unsigned*)&m_Flags = 0x100;

    field_54 = 0;
    field_58 = 0;
    field_5C = 0;
    field_5E = 0;
    m_GlobalWindFactor = 0;
    m_FadeOutTime = 0;
    m_Opacity = (char)0x80;     //  native `param_1[8] = 0x80` (128/255)
    m_FadeInTime = 0;
    m_BirthDistance = 0;
    m_OpacityVariation = 0;
    m_SizeVariation = 0;
    m_LifeTimeVariation = 0;
    m_RotationVariation = 0;
    m_SpeedVariation = 0;
    m_DirVariation = 0;
    m_DirScaleX = -1;
    m_BirthDistFade = 0;
    m_DirScaleY = -1;
    m_DirScaleZ = -1;
    m_Turbulence = 0;
    m_InheritEmitterSpeed = 0;
    m_EmitterDelay = 0;
    m_TumbleAmp = 0;
    m_EmitterFadeThreshold = 31;
    m_Color = -1;
    m_PriorityLayer = 0;
    m_ParticlesArray = nullptr;
    m_Particles = 0;
    m_MeshTexture = 0;
    m_Mesh = 0;
    m_MaxParticles = 51;
}

void ParticleSystemInfo::CalculateEmitterLength()
{
    //  Native @4250C0 (Ghidra): the emitter length is computed only when the
    //  packed EmitterLifeTime (dword@+0x24 bits 20-31) is zero, the packed
    //  BirthRate (dword@+0x10 bits 8-19) is non-zero, Is3D is set and
    //  Has2DEmitter is clear. Otherwise FLT_MAX (0x7F7FFFFF @0x9B3B78, no
    //  distance cull). When computed, length = (radius / (fadeThreshold *
    //  (0.8/255)))^2 using the scale constant bits 0x3B4D9A67 @0x9B3B7C.
    const unsigned emitterLifeTimeBits = (*(const unsigned*)&m_BirthDistFade) & 0xfff00000;
    const unsigned birthRateBits = (*(const unsigned*)&m_BirthRateVariation) & 0x000fff00;

    if (emitterLifeTimeBits == 0 && birthRateBits != 0 && m_Flags.Is3D && !m_Flags.Has2DEmitter)
    {
        static const uint32_t fadeScaleBits = 0x3B4D9A67;
        const float fadeScale = *reinterpret_cast<const float*>(&fadeScaleBits);
        const float ratio = ParticleSystem::CharToFloatLimited(m_EmitterRadius, 100.f) /
            ((float)m_EmitterFadeThreshold * fadeScale);
        m_EmitterLength = ratio * ratio;
    }
    else
    {
        const uint32_t fltMaxBits = 0x7F7FFFFF;
        memcpy(&m_EmitterLength, &fltMaxBits, sizeof(m_EmitterLength));
    }
}

ParticleA* ParticleSystemInfo::CreateNewParticle()
{
    ParticleA* newParticle = new ParticleA();
    newParticle->m_EmitterDelay = ParticleSystem::CharToFloatLimited(m_EmitterDelay, 5.f);
    newParticle->m_BirthDistFade = ParticleSystem::ShortToFloatLimited((*(int*)&m_BirthDistFade) >> 20, 60.f);
    newParticle->SetParticlesListSize(m_MaxParticles);

    if (m_ParticlesArray)
        m_ParticlesArray->m_Previous = newParticle;

    newParticle->m_Next = m_ParticlesArray;
    m_ParticlesArray = newParticle;

    return newParticle;
}

void ParticleSystemInfo::KillAll()
{
    Particle* currentParticlesArray = m_ParticlesArray;
    m_ParticlesArray = nullptr;

    while (currentParticlesArray)
    {
        currentParticlesArray = currentParticlesArray->m_Next;
        Particle* deletableParticle = m_ParticlesArray;

        if (currentParticlesArray == m_Particles)
            m_Particles = nullptr;

        delete deletableParticle;
    }
}

void ParticleSystemInfo::RemoveParticle(ParticleA* particleRef)
{
    if (particleRef == m_Particles)
        m_Particles = nullptr;

    if (particleRef == m_ParticlesArray)
        m_ParticlesArray = particleRef->m_Next;

    if (particleRef->m_Next)
        particleRef->m_Next->m_Previous = particleRef->m_Previous;

    if (particleRef->m_Previous)
        particleRef->m_Previous->m_Next = particleRef->m_Next;

    delete particleRef;
}

void ParticleSystemInfo::RemoveParticles(NodePosition* position, const bool stopOnly)
{
    //  @424F60: walk the particle list, unlink and delete every particle whose
    //  NodePosition matches (or all when position is null). When stopOnly is
    //  set, live particles are kept and their birth distance fade is restarted
    //  instead (field_60 bit 0x10000 set and bit 0x20000 clear).
    Particle* particle = m_ParticlesArray;

    while (particle)
    {
        Particle* nextParticle = particle->m_Next;

        if (!position || particle->m_PositionMethods == position)
        {
            if (!stopOnly || (particle->field_60 & 0x10000) == 0 || (particle->field_60 & 0x20000) != 0)
            {
                if (particle == m_Particles)
                    m_Particles = nullptr;

                if (particle == m_ParticlesArray)
                    m_ParticlesArray = particle->m_Next;

                if (particle->m_Next)
                    particle->m_Next->m_Previous = particle->m_Previous;

                if (particle->m_Previous)
                    particle->m_Previous->m_Next = particle->m_Next;

                delete particle;
            }
            else
            {
                particle->m_BirthDistFade = (float)particle->m_EmitterDelay + 0.00001f;
            }
        }

        particle = nextParticle;
    }
}

void ParticleSystemInfo::SpawnParticle(NodePosition* nodePosVtbl, const Vector4f& screenPosition, const Orientation& particleOrient)
{
    if (m_Particles && m_Particles->m_BirthDistFade == 0.f)
        m_Particles->m_BirthDistFade = (float)0.0000099999997;

    Vector4f camPos;
    m_Particles = CreateNewParticle();
    m_Particles->m_PositionMethods = nodePosVtbl;

    nodePosVtbl->GetPosition(&camPos);
    m_Particles->m_CameraPosition = camPos;
    m_Particles->m_ScreenPosition = screenPosition;
    m_Particles->m_Orientation = particleOrient;

    if (m_Flags.ExplicitBirthOnly && (m_Particles->field_60 & 0x20000) == 0)
        m_Particles->m_Amount++;
}
#include "DynamicSurroundGeometry.h"
#include "BuiltinType.h"
#include "Camera.h"
#include "FrameBuffer.h"
#include "IntegerType.h"
#include "Model.h"
#include "NumberType.h"
#include "Probes.h"
#include "QuadTree.h"
#include "Scene.h"
#include "StringType.h"

EntityType* tDynamicSurroundGeometry;
int DynamicSurroundGeometry::TotalCreated;
int32_t* DynamicSurroundGeometry::_A3E0DC;

DynamicSurroundGeometry::DynamicSurroundGeometry() : Node(NODE_MASK_QUADTREE)
{
    MESSAGE_CLASS_CREATED(DynamicSurroundGeometry);

    //  @8D8FF0: the four texture loaders start empty (AssetLoader's default
    //  constructor already leaves m_AssetPtr null and m_Empty = 1).
    m_ObjectDensity = 0.02f;
    m_SpawnRate = 25.f;
    m_Size = 1.f;
    m_InitialHeight = 5.f;
    m_Mass = 1.f;
    m_MassSize = 1.f;
    m_WindFactor = 1.f;
    m_WindLift = 0.f;
    m_WindLiftHeight = 10.f;
    m_AirResistanceY = 1.f;
    m_AirResistanceXZ = 0.01f;
    m_RotResistanceY = 1.f;
    m_RotResistanceXZ = 0.01f;
    m_ForceOffset = 1.f;
    m_ForceRotate = 0.1f;
    m_fAC = 1.f;
    m_fB0 = 0.f;
    m_fB4 = 0.f;
    m_fB8 = 0.f;
    m_Category = 0;
    m_MaxCount = 32;
    m_Radius = 25.f;
    m_TimePassed = 0.f;
    m_FrameBuffer = nullptr;
    field_F0 = 0;
    field_F4 = 1;
    field_F8 = -1;
    m_MeshBuffer = nullptr;
    m_f110 = 0.f;

    //  @8D8FF0 tags this node's quad tree as belonging to a dynamic surround
    //  geometry object.
    m_QuadTree->m_UserType = (m_QuadTree->m_UserType & 0xFFFFFF) | (m_QuadTree->m_UserType & 0xFF000000) | 0x8000000;

    //  The shared spawn list is created by the first instance and released by
    //  the last one. It is laid out as { buffer, count, capacity, flags,
    //  placement offset, needs refresh }; see _8FA270.
    if (TotalCreated == 0)
    {
        if (MemoryManager::Released)
            _A3E0DC = nullptr;
        else
        {
            _A3E0DC = (int32_t*)MemoryManager::AllocatorsList[DEFAULT]->Allocate(6 * sizeof(int32_t), __FILE__, __LINE__);
            _A3E0DC[0] = 0;
            _A3E0DC[1] = 0;
            _A3E0DC[2] = 0;
            _A3E0DC[3] = 0x26300;
            *(float*)&_A3E0DC[4] = 0.f;
            *((uint8_t*)&_A3E0DC[5]) = 0;
        }
    }

    ++TotalCreated;
}

DynamicSurroundGeometry::~DynamicSurroundGeometry()
{
    MESSAGE_CLASS_DESTROYED(DynamicSurroundGeometry);

    if (--TotalCreated == 0 && _A3E0DC)
    {
        if (_A3E0DC[0] && (_A3E0DC[3] & 0x100))
            MemoryManager::ReleaseMemory((void*)_A3E0DC[0], false);

        MemoryManager::ReleaseMemory(_A3E0DC, false);
        _A3E0DC = nullptr;
    }

    if (m_FrameBuffer)
    {
        delete m_FrameBuffer;
        m_FrameBuffer = nullptr;
    }
}

void DynamicSurroundGeometry::Render()
{
}

const int DynamicSurroundGeometry::GetCategory() const
{
    return m_Category;
}

void DynamicSurroundGeometry::SetCategory(const int category)
{
    m_Category = category;
}

const int DynamicSurroundGeometry::GetMaxCount() const
{
    return m_MaxCount;
}

void DynamicSurroundGeometry::SetMaxCount(const int maxcount)
{
    m_MaxCount = maxcount;
}

const float DynamicSurroundGeometry::GetRadius() const
{
    return m_Radius;
}

void DynamicSurroundGeometry::SetRadius(const float radius)
{
    m_Radius = radius;
}

const float DynamicSurroundGeometry::GetObjectDensity() const
{
    return m_ObjectDensity;
}

void DynamicSurroundGeometry::SetObjectDensity(const float density)
{
    m_ObjectDensity = density;
}

const float DynamicSurroundGeometry::GetSpawnRate() const
{
    return m_SpawnRate;
}

void DynamicSurroundGeometry::SetSpawnRate(const float spawnrate)
{
    m_SpawnRate = spawnrate < 25.f ? 25.f : spawnrate;
}

const char* const DynamicSurroundGeometry::GetTexture1() const
{
    return m_Texture[0] ? m_Texture[0].m_AssetPtr->GetName() : nullptr;
}

void DynamicSurroundGeometry::SetTexture1(const char* const texture1)
{
    if (!texture1)
        return;

    m_Texture[0] = AssetLoader(texture1);
    TryInstantiate();
}

const char* const DynamicSurroundGeometry::GetTexture2() const
{
    return m_Texture[1] ? m_Texture[1].m_AssetPtr->GetName() : nullptr;
}

void DynamicSurroundGeometry::SetTexture2(const char* const texture2)
{
    if (!texture2)
        return;

    m_Texture[1] = AssetLoader(texture2);
    TryInstantiate();
}

const char* const DynamicSurroundGeometry::GetTexture3() const
{
    return m_Texture[2] ? m_Texture[2].m_AssetPtr->GetName() : nullptr;
}

void DynamicSurroundGeometry::SetTexture3(const char* const texture3)
{
    if (!texture3)
        return;

    m_Texture[2] = AssetLoader(texture3);
    TryInstantiate();
}

const char* const DynamicSurroundGeometry::GetTexture4() const
{
    return m_Texture[3] ? m_Texture[3].m_AssetPtr->GetName() : nullptr;
}

void DynamicSurroundGeometry::SetTexture4(const char* const texture4)
{
    if (!texture4)
        return;

    m_Texture[3] = AssetLoader(texture4);
    TryInstantiate();
}

const float DynamicSurroundGeometry::GetSize() const
{
    return m_Size;
}

void DynamicSurroundGeometry::SetSize(const float size)
{
    m_Size = size;
}

const float DynamicSurroundGeometry::GetInitialHeight() const
{
    return m_InitialHeight;
}

void DynamicSurroundGeometry::SetInitialHeight(const float initialheight)
{
    m_InitialHeight = initialheight;
}

const float DynamicSurroundGeometry::GetMass() const
{
    return m_Mass;
}

void DynamicSurroundGeometry::SetMass(const float mass)
{
    m_Mass = mass;
}

const float DynamicSurroundGeometry::GetMassSize() const
{
    return m_MassSize;
}

void DynamicSurroundGeometry::SetMassSize(const float masssize)
{
    m_MassSize = masssize;
}

const float DynamicSurroundGeometry::GetWindFactor() const
{
    return m_WindFactor;
}

void DynamicSurroundGeometry::SetWindFactor(const float windfactor)
{
    m_WindFactor = windfactor;
}

const float DynamicSurroundGeometry::GetWindLift() const
{
    return m_WindLift;
}

void DynamicSurroundGeometry::SetWindLift(const float windlift)
{
    m_WindLift = windlift;
}

const float DynamicSurroundGeometry::GetWindLiftHeight() const
{
    return m_WindLiftHeight;
}

void DynamicSurroundGeometry::SetWindLiftHeight(const float windliftheight)
{
    m_WindLiftHeight = windliftheight;
}

const float DynamicSurroundGeometry::GetAirResistanceY() const
{
    return m_AirResistanceY;
}

void DynamicSurroundGeometry::SetAirResistanceY(const float airresy)
{
    m_AirResistanceY = airresy;
}

const float DynamicSurroundGeometry::GetAirResistanceXZ() const
{
    return m_AirResistanceXZ;
}

void DynamicSurroundGeometry::SetAirResistanceXZ(const float airresxz)
{
    m_AirResistanceXZ = airresxz;
}

const float DynamicSurroundGeometry::GetRotResistanceY() const
{
    return m_RotResistanceY;
}

void DynamicSurroundGeometry::SetRotResistanceY(const float rotresy)
{
    m_RotResistanceY = rotresy;
}

const float DynamicSurroundGeometry::GetRotResistanceXZ() const
{
    return m_RotResistanceXZ;
}

void DynamicSurroundGeometry::SetRotResistanceXZ(const float rotresxz)
{
    m_RotResistanceXZ = rotresxz;
}

const float DynamicSurroundGeometry::GetForceOffset() const
{
    return m_ForceOffset;
}

void DynamicSurroundGeometry::SetForceOffset(const float offset)
{
    m_ForceOffset = offset;
}

const float DynamicSurroundGeometry::GetForceRotate() const
{
    return m_ForceRotate;
}

void DynamicSurroundGeometry::SetForceRotate(const float rotate)
{
    m_ForceRotate = rotate;
}

namespace
{
    //  Saved camera-relative spawn origin and refresh state. Natively these
    //  are the globals @A3E0E4..@A3E0F0 (a Vector4) and @A3E0F4 (an int whose
    //  bit 3 forces a rebuild); they are shared static state, not part of the
    //  spawn list pointed to by @A3E0DC.
    Vector4f    s_SpawnOrigin;      //  @A3E0E4
    int         s_SpawnRefreshState; // @A3E0F4

    //  Native @8FA6BC/@8FA8FF: the surface's vtable slot 9 must return the
    //  _A3DE14 probe, then its triangle-flag bit 7 must be set. Port-built
    //  surfaces have no native vtable (same deviation as @854130 in
    //  AuxQuadTree.cpp), so only the flag half is applied for them.
    bool SurfacePassesSpawnGate(CollisionVolumeInfo* const surface)
    {
        void* vptr = nullptr;
        std::memcpy(&vptr, surface->_pad00, sizeof(vptr));
        if (vptr)
        {
            typedef void* (__attribute__((thiscall)) *Slot9Fn)(void*);
            const Slot9Fn slot9 = reinterpret_cast<Slot9Fn>(reinterpret_cast<void**>(vptr)[9]);
            if (slot9(surface) != (void*)_A3DE14)
                return false;
        }

        return ((surface->m_TriangleFlags >> 7) & 1) != 0;
    }
}

//  @8FA270 (body 0x8FA270-0x8FAAB6): per-frame rebuild of the shared spawn
//  list behind @A3E0DC. The list layout is {buffer, count, capacity, flags,
//  radius, needs-refresh}: [0..3] is the native 8-byte-element container,
//  [4] is the largest surround radius (set by SurroundGeometry::Instantiate),
//  [5] is the low byte of a rebuild flag. The function derives a spawn origin
//  from the active camera (position + normalized forward * radius), and when
//  the camera moved more than 10 units (squared distance >= 100, unless the
//  forced-refresh bit @A3E0F4 bit 3 is set) it re-queries the scene main quad
//  tree (@8FCBE0 collector, @488880/@488360 walk), collects nearby collision
//  surfaces into the list, and repeats that for each model's aux collision
//  tree (@8F1B10, @8BC640/@8BB260). Each list entry is {surface, owner node}.
void DynamicSurroundGeometry::_8FA270(int32_t* _this)
{
    int32_t* const spawnList = _this;
    const float listRadius = *reinterpret_cast<float*>(&spawnList[4]);
    uint8_t& listValid = *reinterpret_cast<uint8_t*>(&spawnList[5]);

    //  Native @8FA28C/@8FA3FE fetch the active camera matrix twice; the
    //  second fetch reloads the translation row used below.
    DirectX::XMMATRIX cameraMatrix;
    Scene::SceneInstance->m_ActiveCamera->GetMatrix(cameraMatrix);

    //  forward = normalize(camera row 2 + identity orientation). The native
    //  adds @9B70D4..E0 to the four components; only the fourth (1.0) is
    //  non-zero and it lands in the discarded w slot, so this is exactly the
    //  SurroundGeometry::Instantiate idiom.
    const DirectX::XMVECTOR forward = DirectX::XMVector3Normalize(
        DirectX::XMVectorAdd(cameraMatrix.r[2], DirectX::XMVectorSet(0.f, 0.f, 0.f, 1.f)));

    Vector4f origin;
    origin.x = DirectX::XMVectorGetX(cameraMatrix.r[3]) + DirectX::XMVectorGetX(forward) * listRadius;
    origin.y = DirectX::XMVectorGetY(cameraMatrix.r[3]) + DirectX::XMVectorGetY(forward) * listRadius;
    origin.z = DirectX::XMVectorGetZ(cameraMatrix.r[3]) + DirectX::XMVectorGetZ(forward) * listRadius;
    origin.a = 0.f; //  native leaves the fourth slot uninitialised; never read

    const float dx = s_SpawnOrigin.x - origin.x;
    const float dy = s_SpawnOrigin.y - origin.y;
    const float dz = s_SpawnOrigin.z - origin.z;
    if (!(s_SpawnRefreshState & 8) && (dx * dx + dy * dy + dz * dz) < 100.f) // @9B39C0
    {
        listValid = 0;
        ++s_SpawnRefreshState;
        return;
    }

    s_SpawnOrigin = Vector4f(origin.x, origin.y, origin.z, 0.f);
    listValid = 1;
    spawnList[1] = 0;
    QuadTreeInfo::Instance->SetTraversalMask(-1);
    s_SpawnRefreshState = 0;

    Scene::MainQuadTree->_8FCBE0(origin, listRadius, 10.f); // @8FCBE0

    //  Pair list for Node::_88F1E0, a native {buffer,count,capacity,flags}
    //  container of 8-byte pairs. Capacity 0xC8, allocator id 5 (TEMP),
    //  unowned until it first grows (then @477CB0 releases it at the end).
    int32_t pairStorage[0xC8 * 2];
    int32_t pairList[4] =
    {
        (int32_t)(uintptr_t)pairStorage,
        0,
        0xC8,
        0x21A05
    };

    AuxQuadTree* entry = Scene::MainQuadTree->GetFirstNode(); // @488880
    while (entry)
    {
        if ((entry->m_UserType & 0x8000000) == 0)
        {
            pairList[1] = 0;
            entry->m_Owner->_88F1E0(pairList); // @88F1E0

            const int pairCount = pairList[1];
            for (int i = 0; i < pairCount; ++i)
            {
                int32_t* const pair = (int32_t*)(uintptr_t)pairList[0] + i * 2;
                int* const holder = (int*)(uintptr_t)pair[0];
                if (!holder)
                    continue;
                if ((*(uint8_t*)((uint8_t*)holder + 0x12) & 1) == 0)
                    continue;

                const int surfaceCount = holder[1];
                if (surfaceCount <= 0)
                    continue;

                Node* const owner = (Node*)(uintptr_t)pair[1];
                for (int s = 0; s < surfaceCount; ++s)
                {
                    CollisionVolumeInfo* const surface = (CollisionVolumeInfo*)(uintptr_t)
                        (*(const uint32_t*)((uintptr_t)holder[0] + s * 4) & ~3u);
                    if (!SurfacePassesSpawnGate(surface))
                        continue;

                    Vector4f sphere;
                    surface->GetBoundingSphere(sphere); // @854130

                    Vector4f worldSphere;
                    owner->ConvertToWorldSpace(worldSphere, sphere); // @88BDE0

                    const float sx = origin.x - worldSphere.x;
                    const float sy = origin.y - worldSphere.y;
                    const float sz = origin.z - worldSphere.z;
                    const float range = sphere.a + listRadius;
                    if (sx * sx + sy * sy + sz * sz <= range * range)
                    {
                        const int32_t spawn[2] = { (int32_t)(uintptr_t)surface, pair[1] };
                        _892080(spawnList, spawn); // 8-byte container append/grow (@45EF60)
                    }
                }
            }

            //  Native @8FA856: for models, also query the model's aux
            //  collision tree. [owner+0x50] is Model::m_ModelRes and
            //  [asset+0x54] is the tagged aux-tree holder. The port never
            //  fixes field_54 up into a live pointer (ModelAsset::_856E60),
            //  so this branch stays dormant until that pool exists.
            Node* const owner = entry->m_Owner;
            bool isModel = false;
            if (owner)
            {
                for (EntityType* type = owner->m_ScriptEntity; type; type = type->Parent)
                {
                    if (type == tModel) // @A3D848
                    {
                        isModel = true;
                        break;
                    }
                }
            }

            if (isModel)
            {
                void* const modelRes = *(void**)((char*)owner + 0x50);
                if (modelRes)
                {
                    const uint32_t taggedTree = *(const uint32_t*)((const char*)modelRes + 0x54);
                    if ((taggedTree & ~3u) != 0)
                    {
                        void* const auxHeader = *(void**)(uintptr_t)((taggedTree & ~3u) + 0x10);
                        if (auxHeader)
                        {
                            Vector4f localOrigin;
                            owner->ConvertFromWorldSpace(localOrigin, origin); // @88BC90

                            QuadTree* const tree = (QuadTree*)auxHeader;
                            tree->_8F1B10(localOrigin, listRadius); // @8F1B10

                            for (AuxQuadTree* walk = tree->_8BC640(); walk; walk = tree->_8BB260(walk))
                            {
                                CollisionVolumeInfo* const surface =
                                    (CollisionVolumeInfo*)(uintptr_t)(*(const uint32_t*)walk);
                                if (!SurfacePassesSpawnGate(surface))
                                    continue;

                                Vector4f sphere;
                                surface->GetBoundingSphere(sphere); // @854130

                                Vector4f worldSphere;
                                owner->ConvertToWorldSpace(worldSphere, sphere); // @88BDE0

                                const float sx = origin.x - worldSphere.x;
                                const float sy = origin.y - worldSphere.y;
                                const float sz = origin.z - worldSphere.z;
                                const float range = sphere.a + listRadius;
                                if (sx * sx + sy * sy + sz * sz <= range * range)
                                {
                                    const int32_t spawn[2] = { (int32_t)(uintptr_t)surface, (int32_t)(uintptr_t)owner };
                                    _892080(spawnList, spawn);
                                }
                            }
                        }
                    }
                }
            }
        }

        entry = Scene::MainQuadTree->GetNextNode(entry); // @488360
    }

    if (pairList[0] != 0 && (pairList[3] & 0x100))
        MemoryManager::ReleaseMemory((void*)(uintptr_t)pairList[0], false); // @477CB0
}

void DynamicSurroundGeometry::Register()
{
    tDynamicSurroundGeometry = new EntityType("DynamicSurroundGeometry");
    tDynamicSurroundGeometry->InheritFrom(tNode);
    tDynamicSurroundGeometry->SetCreator((CREATOR)Create);

    tDynamicSurroundGeometry->RegisterProperty(tINTEGER, "Category", (EntityGetterFunction)&GetCategory, (EntitySetterFunction)&SetCategory, "control=dropdown|0=0|1=1|2=2|3=3|4=4|5=5|6=6|7=7|8=8|9=9|10=10|11=11|12=12|13=13");
    tDynamicSurroundGeometry->RegisterProperty(tINTEGER, "MaxCount", (EntityGetterFunction)&GetMaxCount, (EntitySetterFunction)&SetMaxCount, "control=string");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "Radius", (EntityGetterFunction)&GetRadius, (EntitySetterFunction)&SetRadius, "control=slider|min=0|max=250");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "ObjectDensity", (EntityGetterFunction)&GetObjectDensity, (EntitySetterFunction)&SetObjectDensity, "control=slider|min=0|max=0.1");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "SpawnRate", (EntityGetterFunction)&GetSpawnRate, (EntitySetterFunction)&SetSpawnRate, "control=slider|min=0|max=25");
    tDynamicSurroundGeometry->RegisterProperty(tSTRING, "Texture1", (EntityGetterFunction)&GetTexture1, (EntitySetterFunction)&SetTexture1, "control=resource|type=*.bmp");
    tDynamicSurroundGeometry->RegisterProperty(tSTRING, "Texture2", (EntityGetterFunction)&GetTexture2, (EntitySetterFunction)&SetTexture2, "control=resource|type=*.bmp");
    tDynamicSurroundGeometry->RegisterProperty(tSTRING, "Texture3", (EntityGetterFunction)&GetTexture3, (EntitySetterFunction)&SetTexture3, "control=resource|type=*.bmp");
    tDynamicSurroundGeometry->RegisterProperty(tSTRING, "Texture4", (EntityGetterFunction)&GetTexture4, (EntitySetterFunction)&SetTexture4, "control=resource|type=*.bmp");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "Size", (EntityGetterFunction)&GetSize, (EntitySetterFunction)&SetSize, "control=slider|min=0|max=1");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "InitialHeight", (EntityGetterFunction)&GetInitialHeight, (EntitySetterFunction)&SetInitialHeight, "control=slider|min=0|max=1");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "Mass", (EntityGetterFunction)&GetMass, (EntitySetterFunction)&SetMass, "control=slider|min=0|max=1");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "MassSize", (EntityGetterFunction)&GetMassSize, (EntitySetterFunction)&SetMassSize, "control=slider|min=0|max=1");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "WindFactor", (EntityGetterFunction)&GetWindFactor, (EntitySetterFunction)&SetWindFactor, "control=slider|min=0|max=1");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "WindLift", (EntityGetterFunction)&GetWindLift, (EntitySetterFunction)&SetWindLift, "control=slider|min=0|max=1");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "WindLiftHeight", (EntityGetterFunction)&GetWindLiftHeight, (EntitySetterFunction)&SetWindLiftHeight, "control=slider|min=0|max=50");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "AirResistanceY", (EntityGetterFunction)&GetAirResistanceY, (EntitySetterFunction)&SetAirResistanceY, "control=slider|min=0|max=1");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "AirResistanceXZ", (EntityGetterFunction)&GetAirResistanceXZ, (EntitySetterFunction)&SetAirResistanceXZ, "control=slider|min=0|max=1");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "RotResistanceY", (EntityGetterFunction)&GetRotResistanceY, (EntitySetterFunction)&SetRotResistanceY, "control=slider|min=0|max=1");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "RotResistanceXZ", (EntityGetterFunction)&GetRotResistanceXZ, (EntitySetterFunction)&SetRotResistanceXZ, "control=slider|min=0|max=1");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "ForceOffset", (EntityGetterFunction)&GetForceOffset, (EntitySetterFunction)&SetForceOffset, "control=slider|min=0|max=1");
    tDynamicSurroundGeometry->RegisterProperty(tNUMBER, "ForceRotate", (EntityGetterFunction)&GetForceRotate, (EntitySetterFunction)&SetForceRotate, "control=slider|min=0|max=1");

    tDynamicSurroundGeometry->PropagateProperties();
}

DynamicSurroundGeometry* DynamicSurroundGeometry::Create(AllocatorIndex)
{
    return new DynamicSurroundGeometry;
}
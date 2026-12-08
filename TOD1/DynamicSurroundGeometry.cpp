#include "DynamicSurroundGeometry.h"
#include "FrameBuffer.h"
#include "IntegerType.h"
#include "NumberType.h"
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

void DynamicSurroundGeometry::_8FA270(int32_t* _this)
{
    //  @8FA270: per-frame update of the shared spawn list behind _A3E0DC
    //  ({buffer, count, capacity, flags, placement offset, needs refresh}).
    //  It tracks the camera position, refreshes the list of nearby nodes from
    //  the scene quad tree (@488880/@488360) and randomises the spawned
    //  geometry entries.
    //
    //  Not implemented: the body also depends on engine subsystems that are
    //  not ported yet (@88F1E0, @854130, @8BC640, @8BB260, @8FCBE0, @8FC8C0,
    //  @8F1B10, @477CB0, @477D40), so porting it from this file alone would
    //  mean inventing their behaviour.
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
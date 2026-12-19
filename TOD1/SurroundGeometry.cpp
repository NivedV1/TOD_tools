#include "SurroundGeometry.h"
#include "BuiltinType.h"
#include "FrameBuffer.h"
#include "GfxInternal.h"
#include "IntegerType.h"
#include "NumberType.h"
#include "Random.h"
#include "StringType.h"
#include "Scene.h"
#include "ModelAsset.h"

EntityType* tSurroundGeometry;

int SurroundGeometry::TotalCreated;
int32_t* SurroundGeometry::_A3E0DC;

SurroundGeometry::SurroundGeometry() : Node(NODE_MASK_QUADTREE)
{
    MESSAGE_CLASS_CREATED(SurroundGeometry);

    //  @8F9F10 zeroes the vector at 0x54 and both light lists at 0x584/0x594,
    //  then initialises the light-list flags (0x5A4/0x5A8/0x5AC). The native
    //  containers are 16-byte custom vectors (three pointers plus flags at
    //  0x60/0x590/0x5A0); in the port they are std::vectors and start empty.
    m_List_1.clear();
    m_RenderLights = RenderLightsList();
    field_560 = 0;

    for (int i = 0; i < 8; ++i)
        m_FrameBuffers[i] = nullptr;

    //  The four AssetLoaders are default-constructed (null asset, m_Empty = 1).
    m_Properbility1 = 1.0f;
    m_Properbility2 = 1.0f;
    m_Properbility3 = 1.0f;
    m_Properbility4 = 1.0f;
    m_OverallProperbility = 0.0f;
    m_MaxCount = 50;
    m_RandomSeed = rand();

    //  The defaults live in the .rdata section, which is not part of the
    //  truncated reference binary. These values only seed the properties and
    //  are overwritten by the entity database or scripts; the slider range for
    //  the distances is 0..30 (the getters return the square root).
    m_FarDistance = 900.0f;
    m_CloseDistance = 100.0f;
    m_DistanceKoefficient = 0.0f;
    m_FarDistanceOriginal = 0.0f;
    m_FarDistanceKoefficient = 0.0f;
    m_Variation = 0.0f;

    //  @8F9F10: the shared surround list is created by the first instance and
    //  released by the last one. Layout: { buffer, count, capacity, flags,
    //  max distance, active }; consumed by _8FA270/0x8FAAC0.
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
            *(float*)&_A3E0DC[4] = 0.0f;
            *((uint8_t*)&_A3E0DC[5]) = 0;
        }
    }

    ++TotalCreated;
}

SurroundGeometry::~SurroundGeometry()
{
    MESSAGE_CLASS_DESTROYED(SurroundGeometry);

    if (--TotalCreated == 0 && _A3E0DC)
    {
        if (_A3E0DC[0] && (_A3E0DC[3] & 0x100))
            MemoryManager::ReleaseMemory((void*)_A3E0DC[0], false);

        MemoryManager::ReleaseMemory(_A3E0DC, false);
        _A3E0DC = nullptr;
    }
}

void SurroundGeometry::Instantiate()
{
    //  ---- @8F938F: combine the enabled models' probabilities ----
    m_OverallProperbility = 0.0f;

    if (m_Model[0])
        m_OverallProperbility = m_Properbility1;
    else
        m_Properbility1 = 0.0f;

    if (m_Model[1])
        m_OverallProperbility += m_Properbility2;
    else
        m_Properbility2 = 0.0f;

    if (m_Model[2])
        m_OverallProperbility += m_Properbility3;
    else
        m_Properbility3 = 0.0f;

    if (m_Model[3])
        m_OverallProperbility += m_Properbility4;
    else
        m_Properbility4 = 0.0f;

    //  ---- @8F943F: tag the quad tree as owned by surround geometry ----
    m_QuadTree->m_UserType |= 0x8000000;

    //  ---- @8F945F: recompute the distance coefficients ----
    const float farDistanceSqrt = sqrtf(m_FarDistance);
    m_DistanceKoefficient = m_CloseDistance / m_FarDistance;
    m_FarDistanceOriginal = m_FarDistance;
    m_FarDistanceKoefficient = m_DistanceKoefficient * m_FarDistance;

    //  The shared list remembers the largest surround radius in the scene.
    if (_A3E0DC)
    {
        float& maxDistance = *(float*)&_A3E0DC[4];
        if (farDistanceSqrt > maxDistance)
            maxDistance = farDistanceSqrt;
    }

    //  ---- @8F94BC: seed the mersenne twister with the node position ----
    if (m_Position)
        Random::Init(*(int*)&m_Position->m_Position.x);
    else
        Random::Init(*(int*)&Utils::UniqueId::Instance);

    DirectX::XMMATRIX cameraMat;
    Scene::SceneInstance->m_ActiveCamera->GetMatrix(cameraMat);

    const DirectX::XMVECTOR cameraPos = cameraMat.r[3];
    DirectX::XMVECTOR forward = DirectX::XMVectorAdd(cameraMat.r[2], DirectX::XMVectorSet(0.f, 0.f, 0.f, 1.f));
    forward = DirectX::XMVector3Normalize(forward);

    const float closeRadius = sqrtf(m_FarDistanceKoefficient);
    //  ---- @8F94D5..@8F9CA1: build the 20 randomly oriented quads ----
    //  Every entry of m_QuadTransforms is a 4x4 transform stored column-major: the
    //  first three rows are the rotation (with the position in the w
    //  components, hence the transposed store) and the fourth row is the
    //  engine's identity orientation { 0, 0, 0, 1 }.
    //  Three mersenne-twister values are consumed per quad and turned into
    //  Euler angles; the native code keeps them as half-angles (it scales
    //  each by -0.5) and converts the resulting quaternion to a matrix with
    //  the usual "2 * product" form (@0x9B363C is 2.0f). The exact angle
    //  scaling constants live in .rdata and are not available, so the
    //  natural full-turn (2 * pi) scaling is used.
    for (int i = 0; i < 20; ++i)
    {
        const float yaw = Random::Float() * 6.2831855f;
        const float pitch = (Random::Float() - 0.5f) * m_Variation * 6.2831855f;
        const float roll = Random::Float() * 6.2831855f;

        const DirectX::XMMATRIX rotation = DirectX::XMMatrixRotationRollPitchYaw(pitch, yaw, roll);
        DirectX::XMMATRIX transform = DirectX::XMMatrixMultiply(rotation, cameraMat);
        transform.r[3] = DirectX::XMVectorAdd(cameraPos, DirectX::XMVectorScale(forward, closeRadius));

        DirectX::XMFLOAT4X4 stored;
        DirectX::XMStoreFloat4x4(&stored, DirectX::XMMatrixTranspose(transform));
        //  @8F9C87: the fourth row is always the identity orientation.
        memcpy(stored.m[3], &BuiltinType::Orient, sizeof(float) * 4);
        memcpy(&m_QuadTransforms[i * 16], &stored, sizeof(stored));
    }
}

void SurroundGeometry::Render()
{
    //  @8FB640
    if (m_OverallProperbility <= 0.f)
        return;

    //  @8FB65E..@8FB8BD first derives the camera-relative quad placement
    //  (camera matrix, normalised forward vector, near/far positions) from
    //  Scene::SceneInstance->m_ActiveCamera. It only feeds the mesh
    //  generation below.

    //  @8FB8BD: flag the entity as lit by surround geometry (m_Id._3 = 8).
    m_Id._3 |= 8;

    //  @8FB952..@8FB9F6: when the surround list has entries, gather the lights
    //  for this node into m_LightingInformation and hand them to both frame
    //  buffers (@881CE0/@880EE0 on Light::GetGlobalList()). Those lights-list
    //  methods are not part of the port yet, so that step is not reproduced.

    //  @8FB98E..@8FB9F6: one mesh/frame-buffer pair per model; slots without a
    //  model release their frame buffers.
    for (int i = 0; i < 4; ++i)
    {
        if (m_Model[i])
            SubmitMeshForRender(i);
        else
        {
            delete m_FrameBuffers[i];
            m_FrameBuffers[i] = nullptr;

            delete m_FrameBuffers[4 + i];
            m_FrameBuffers[4 + i] = nullptr;
        }
    }

    //  @8FB9F8..@8FBDB4 builds a transient 0x558-byte render mesh: m_QuadTransforms is
    //  copied into it, the per-model slots are filled from the frame buffers
    //  and m_List_1 is walked to emit the visible billboards (@8FAAC0
    //  transforms each entry and appends it to m_List_1). @8FAAC0 and the raw
    //  mesh-buffer layout are not modelled by the port yet, so that part of
    //  the renderer is not reproduced here.

    //  @8FBE34..@8FBE9F adapts m_FarDistanceOriginal/m_FarDistanceKoefficient
    //  to the number of emitted quads. That continuation sits behind a SecuROM
    //  import thunk in the dump and consumes a live register from the hidden
    //  block, so the exact hysteresis cannot be reconstructed reliably.
}

//  @8F9CC0
bool SurroundGeometry::SubmitMeshForRender(const uint32_t frameBufferIndex)
{
    FrameBuffer*& first = m_FrameBuffers[frameBufferIndex];
    if (first)
        first->Reset();
    else
        first = new FrameBuffer(0x20, 0x48, 0x1c);

    FrameBuffer*& second = m_FrameBuffers[4 + frameBufferIndex];
    if (second)
        second->Reset();
    else
        second = new FrameBuffer(0x20, 0x48, 0x1c);

    if (!first || !second)
    {
        g_GfxInternal->SetRenderBufferIsEmpty(true);
        return false;
    }

    //  @8F9D7C..@8F9DB9: hand the shared light list to both frame buffers,
    //  then submit the full-opacity command on each.
    if (auto* const lights = Light::GetGlobalList())
    {
        lights->_880E70(&m_RenderLights, first);
        lights->_880E70(&m_RenderLights, second);
    }
    first->SubmitSetOpacityCommand(1.f, nullptr);
    second->SubmitSetOpacityCommand(1.f, nullptr);

    //  @8F9DCC..@8F9E09: bind the model's texture (pivot 0, mesh 0,
    //  texture set 0) to both buffers through @856EC0/@431660.
    ModelAsset* const model = (ModelAsset*)(uintptr_t)m_Model[frameBufferIndex].m_AssetPtr;
    Texture* const texture = model ? model->GetPivotMeshTexture(0, 0, 0) : nullptr;
    first->SubmitSetCurrentTextureCommand(texture, 1);
    second->SubmitSetCurrentTextureCommand(texture, 1);
    return true;
}

void SurroundGeometry::DestroyFrameBuffers()
{
    //  @8F9310 releases both four-entry frame-buffer arrays. The previous
    //  loop started at index 8, which is one past the end of the array; walk
    //  all eight slots and clear them so later deletes cannot double-free.
    for (uint32_t i = 0; i < 8; ++i)
    {
        delete m_FrameBuffers[i];
        m_FrameBuffers[i] = nullptr;
    }

    m_Id._3 = 1;
}

const int SurroundGeometry::GetCategory() const
{
    return m_Category;
}

void SurroundGeometry::SetCategory(const int category)
{
    m_Category = category;
}

const float SurroundGeometry::GetFarDistance() const
{
    return sqrtf(m_FarDistance);
}

void SurroundGeometry::SetFarDistance(const float distance)
{
    m_FarDistance = distance;
    TryInstantiate();
}

const float SurroundGeometry::GetCloseDistance() const
{
    return sqrtf(m_CloseDistance);
}

void SurroundGeometry::SetCloseDistance(const float distance)
{
    m_CloseDistance = distance;
    TryInstantiate();
}

const int SurroundGeometry::GetMaxCount() const
{
    return m_MaxCount;
}

void SurroundGeometry::SetMaxCount(const int count)
{
    m_MaxCount = count;
    TryInstantiate();
}

const float SurroundGeometry::GetVariation() const
{
    return m_Variation;
}

void SurroundGeometry::SetVariation(const float variation)
{
    m_Variation = variation;
    TryInstantiate();
}

const char* const SurroundGeometry::GetModel1() const
{
    return m_Model[0] ? m_Model[0].m_AssetPtr->GetName() : nullptr;
}

void SurroundGeometry::SetModel1(const char* const model)
{
    if (!model)
        return;

    m_Model[0] = AssetLoader(model);
    TryInstantiate();
}

const float SurroundGeometry::GetProperbility1() const
{
    return m_Properbility1;
}

void SurroundGeometry::SetProperbility1(const float properbil)
{
    m_Properbility1 = properbil;
    TryInstantiate();
}

const char* const SurroundGeometry::GetModel2() const
{
    return m_Model[1] ? m_Model[1].m_AssetPtr->GetName() : nullptr;
}

void SurroundGeometry::SetModel2(const char* const model)
{
    if (!model)
        return;

    m_Model[1] = AssetLoader(model);
    TryInstantiate();
}

const float SurroundGeometry::GetProperbility2() const
{
    return m_Properbility2;
}

void SurroundGeometry::SetProperbility2(const float properbil)
{
    m_Properbility2 = properbil;
    TryInstantiate();
}

const char* const SurroundGeometry::GetModel3() const
{
    return m_Model[2] ? m_Model[2].m_AssetPtr->GetName() : nullptr;
}

void SurroundGeometry::SetModel3(const char* const model)
{
    if (!model)
        return;

    m_Model[2] = AssetLoader(model);
    TryInstantiate();
}

const float SurroundGeometry::GetProperbility3() const
{
    return m_Properbility3;
}

void SurroundGeometry::SetProperbility3(const float properbil)
{
    m_Properbility3 = properbil;
    TryInstantiate();
}

const char* const SurroundGeometry::GetModel4() const
{
    return m_Model[3] ? m_Model[3].m_AssetPtr->GetName() : nullptr;
}

void SurroundGeometry::SetModel4(const char* const model)
{
    if (!model)
        return;

    m_Model[3] = AssetLoader(model);
    TryInstantiate();
}

const float SurroundGeometry::GetProperbility4() const
{
    return m_Properbility4;
}

void SurroundGeometry::SetProperbility4(const float properbil)
{
    m_Properbility4 = properbil;
    TryInstantiate();
}

const float SurroundGeometry::GetRandomSeed() const
{
    return (float)m_RandomSeed;
}

void SurroundGeometry::SetRandomSeed(const float seed)
{
    m_RandomSeed = (int)seed;
}

void SurroundGeometry::GenerateRandomSeed()
{
    m_RandomSeed = (int)(m_RandomSeed * 32867) + 1;
}

void SurroundGeometry::Register()
{
    tSurroundGeometry = new EntityType("SurroundGeometry");
    tSurroundGeometry->InheritFrom(tNode);
    tSurroundGeometry->SetCreator((CREATOR)Create);

    tSurroundGeometry->RegisterProperty(tINTEGER, "Category", (EntityGetterFunction)&GetCategory, (EntitySetterFunction)&SetCategory, "control=dropdown|0=0|1=1|2=2|3=3|4=4|5=5|6=6|7=7|8=8|9=9|10=10|11=11|12=12|13=13");
    tSurroundGeometry->RegisterProperty(tNUMBER, "FarDistance", (EntityGetterFunction)&GetFarDistance, (EntitySetterFunction)&SetFarDistance, "control=slider|min=0|max=30");
    tSurroundGeometry->RegisterProperty(tNUMBER, "CloseDistance", (EntityGetterFunction)&GetCloseDistance, (EntitySetterFunction)&SetCloseDistance, "control=slider|min=0|max=30");
    tSurroundGeometry->RegisterProperty(tINTEGER, "MaxCount", (EntityGetterFunction)&GetMaxCount, (EntitySetterFunction)&SetMaxCount, "control=slider|min=10|max=200");
    tSurroundGeometry->RegisterProperty(tNUMBER, "Variation", (EntityGetterFunction)&GetVariation, (EntitySetterFunction)&SetVariation, "control=slider|min=0|max=1");
    tSurroundGeometry->RegisterProperty(tSTRING, "Model1", (EntityGetterFunction)&GetModel1, (EntitySetterFunction)&SetModel1, "control=resource|type=*.model");
    tSurroundGeometry->RegisterProperty(tNUMBER, "Properbility1", (EntityGetterFunction)&GetProperbility1, (EntitySetterFunction)&SetProperbility1, "control=slider|min=0|max=1");
    tSurroundGeometry->RegisterProperty(tSTRING, "Model2", (EntityGetterFunction)&GetModel2, (EntitySetterFunction)&SetModel2, "control=resource|type=*.model");
    tSurroundGeometry->RegisterProperty(tNUMBER, "Properbility2", (EntityGetterFunction)&GetProperbility2, (EntitySetterFunction)&SetProperbility2, "control=slider|min=0|max=1");
    tSurroundGeometry->RegisterProperty(tSTRING, "Model3", (EntityGetterFunction)&GetModel3, (EntitySetterFunction)&SetModel3, "control=resource|type=*.model");
    tSurroundGeometry->RegisterProperty(tNUMBER, "Properbility3", (EntityGetterFunction)&GetProperbility3, (EntitySetterFunction)&SetProperbility3, "control=slider|min=0|max=1");
    tSurroundGeometry->RegisterProperty(tSTRING, "Model4", (EntityGetterFunction)&GetModel4, (EntitySetterFunction)&SetModel4, "control=resource|type=*.model");
    tSurroundGeometry->RegisterProperty(tNUMBER, "Properbility4", (EntityGetterFunction)&GetProperbility4, (EntitySetterFunction)&SetProperbility4, "control=slider|min=0|max=1");
    tSurroundGeometry->RegisterProperty(tNUMBER, "RandomSeed", (EntityGetterFunction)&GetRandomSeed, (EntitySetterFunction)&SetRandomSeed, nullptr);

    tSurroundGeometry->RegisterScript("GenerateRandomSeed", (EntityFunctionMember)&GenerateRandomSeed, 0, 0, 0, "control=button|text=GenerateRandomSeed");

    tSurroundGeometry->PropagateProperties();
}

SurroundGeometry* SurroundGeometry::Create(AllocatorIndex)
{
    return new SurroundGeometry;
}
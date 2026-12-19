#include "Cloth.h"
#include "PhysSystem.h"
#include "AssetManager.h"
#include "ModelAsset.h"
#include "FrameBuffer.h"
#include "GfxInternal.h"
#include "MeshBuffer_Dx9.h"
#include "Scene.h"

#include "IntegerType.h"
#include "NumberType.h"
#include "TruthType.h"
#include "StringType.h"

#include <algorithm>
#include <cmath>

EntityType* tCloth;
const float Cloth::MaximumImpulse = 9999999.0;

Cloth::Cloth() : Node(NODE_MASK_POSITION | NODE_MASK_QUADTREE)
{
    MESSAGE_CLASS_CREATED(Cloth);

    m_ModelAsset = nullptr;
    field_68 = 1;
    m_FrameBuffer = nullptr;
    m_MeshBuffer = nullptr;
    m_RenderLights = RenderLightsList();
    m_PhysSystem = new PhysSystem(120, this, 1);
    m_Weight = 1;
    m_Damping = 1;
    m_Opacity = 1;
    m_WindInfluence = 10;
    m_Flags.Iterations = 2;
    m_BoundingRadius = { 0, 0, 0, 0.5 };

    m_PhysSystem->m_Weight = 1;
    m_PhysSystem->m_Damping = 0.0099999998f;
    m_PhysSystem->m_NumIterations = 2;
}

Cloth::~Cloth()
{
    MESSAGE_CLASS_DESTROYED(Cloth);

    delete m_FrameBuffer;
    delete m_PhysSystem;
    delete m_MeshBuffer;

    g_AssetManager->DecreaseResourceReferenceCount(m_ModelAsset);
}

void Cloth::Instantiate()
{
    Node::Instantiate();

    Vector4f boundRadius{};

    if ((m_ModelAsset->GetBoundingRadius(boundRadius).a * 2.f) > m_BoundingRadius.a)
        m_BoundingRadius.a = boundRadius.a * 2.f;
}

void Cloth::Update()
{
    if (m_QuadTree->m_Lod >= 6 && m_Flags.AllwaysUpdate)
    {
        auto iterationsNum = m_Flags.Iterations - 2 * m_QuadTree->m_Lod;
        if (iterationsNum < 1)
            iterationsNum = 1;

        m_PhysSystem->m_NumIterations = iterationsNum;
        m_PhysSystem->Update(Scene::TimePassed);
    }
}

void Cloth::Render()
{
    //  @92A500
    if (m_QuadTree->m_Lod >= 6)
    {
        delete m_FrameBuffer;
        m_FrameBuffer = nullptr;
        return;
    }

    if (!m_FrameBuffer)
    {
        m_FrameBuffer = new FrameBuffer(0x20, 0x46, 2);
        if (!m_FrameBuffer)
        {
            g_GfxInternal->SetRenderBufferIsEmpty(true);
            return;
        }
    }

    auto iterationsNum = m_Flags.Iterations - 2 * m_QuadTree->m_Lod;
    if (iterationsNum < 1)
        iterationsNum = 1;

    m_PhysSystem->m_NumIterations = iterationsNum;
    m_PhysSystem->Update(Scene::TimePassed);

    //  @92A5C2: Light::GetGlobalList()->_881CE0(this, m_List_1, 1, nullptr).
    //  The LightsList methods are not part of the port yet, so no lights are
    //  gathered here and the native return value is assumed to be false.
    const bool hasLights = false;

    //  @92A5CE: the quad tree fade (0..255) scaled by opacity and 1/255 (@9B38E8).
    const float fade = (float)(unsigned char)m_QuadTree->m_LodFade * m_Opacity * (1.f / 255.f);

    //  @0x9B3BE4: the native fade threshold (shared with the wind hash in @9304F0).
    const float fadeThreshold = 0.99f;

    if (m_Id._3 || hasLights || fade < fadeThreshold)
    {
        m_MeshBuffer->LockAndGetVertexBufferPtr(1);

        for (unsigned int i = 0; i < m_PhysSystem->m_VerticesList.size(); ++i)
        {
            m_MeshBuffer->SetPositionAndNormal(
                i,
                Vector3f(m_PhysSystem->m_List_1[i].x, m_PhysSystem->m_List_1[i].y, m_PhysSystem->m_List_1[i].z),
                Vector3f(m_PhysSystem->m_VerticesList[i].m_Normal.x, m_PhysSystem->m_VerticesList[i].m_Normal.y, m_PhysSystem->m_VerticesList[i].m_Normal.z));
        }

        m_MeshBuffer->UnlockBuffers();

        m_FrameBuffer->Reset();

        Light::GetGlobalList()->_880E70(&m_RenderLights, m_FrameBuffer);

        if (fade < fadeThreshold)
            m_FrameBuffer->SubmitSetOpacityCommand(fade, nullptr);

        //  @92A6B4 is SecuROM-wrapped in the reference dump (an import jump
        //  followed by garbage); the recoverable commands around it are kept.
        if (m_ModelAsset && m_ModelAsset->m_PivotsList.size() && m_ModelAsset->m_PivotsList[0].m_SkinnedMeshesList.size())
        {
            m_FrameBuffer->SubmitSetCurrentTextureCommand(m_ModelAsset->GetPivotMeshTexture(0, 0, m_Flags.TextureSet), 1);
            m_FrameBuffer->SubmitSetEnvironmentMapCoefCommand(m_ModelAsset->GetPivotMeshEnvMapCoefficient(0, 0, m_Flags.TextureSet));
            m_FrameBuffer->SubmitEnableEnvironmentMapCommand(true);

            //  @92A70E: rebind the current texture set after the environment-map
            //  setup (@856EC0 is the same pivot/mesh/set lookup used above).
            m_FrameBuffer->SubmitSetCurrentTextureCommand(
                m_ModelAsset->GetPivotMeshTexture(0, 0, m_Flags.TextureSet), 1);

            m_FrameBuffer->SubmitSetCullModeCommand(0);

            //  @92A729: the native code submits GfxInternal_Dx9::IdentityMatrix
            //  (@A0AD38); that class only exists in the DirectX build.
            m_FrameBuffer->SubmitSetModelMatrixCommand(DirectX::XMMatrixIdentity());
            m_FrameBuffer->SubmitRenderMeshBufferCommand_1(m_MeshBuffer);
        }

        //  @92A73F: the native code re-tests bit 2 of MeshBuffer::field_4 here
        //  before restoring texture/env-map state; that field is protected in
        //  the port's MeshBuffer and has no accessor.

        Light::GetGlobalList()->_880EE0(&m_RenderLights, m_FrameBuffer);

        m_FrameBuffer->_436BF0();
    }

    //  @92A781: select the render layer for this frame.
    if (m_Flags._17)
        m_FrameBuffer->_436040(0x10, 0.f);
    else if (fade < fadeThreshold)
        m_FrameBuffer->_436040(0x0A, 0.f);
    else
    {
        //  @92A7AA: the native code picks layer 0x0A when bits 5..7 of the first
        //  skinned mesh's flag byte at 0x38 are set; that field is not modelled
        //  by the port's SkinnedMeshBuffer, so the plain layer is used.
        m_FrameBuffer->_436040(0x02, 0.f);
    }
}

void Cloth::ApplyImpulse_Impl(const Vector4f& v1, const Vector4f& v2, const float force)
{
    //  @929E60: walk every vertex and keep the one whose offset from v1 is the
    //  most parallel to the impulse direction v2 (minimum squared length of
    //  cross(v1 - vertex, v2)).
    float minDistanceSquared = MaximumImpulse;
    int closestVertex = -1;

    for (unsigned int i = 0; i < m_PhysSystem->m_List_1.size(); ++i)
    {
        const Vector4f& vertexPos = m_PhysSystem->m_List_1[i];

        const float diffX = v1.x - vertexPos.x;
        const float diffY = v1.y - vertexPos.y;
        const float diffZ = v1.z - vertexPos.z;

        const float crossX = diffY * v2.z - diffZ * v2.y;
        const float crossY = diffZ * v2.x - diffX * v2.z;
        const float crossZ = diffX * v2.y - diffY * v2.x;

        const float distanceSquared = crossX * crossX + crossY * crossY + crossZ * crossZ;

        if (distanceSquared < minDistanceSquared)
        {
            minDistanceSquared = distanceSquared;
            closestVertex = (int)i;
        }
    }

    //  @0x9B363C: the native cutoff (2.0f). No vertex is touched above it.
    if (closestVertex < 0 || minDistanceSquared > 2.0f)
        return;

    //  Inline of PhysSystem::ApplyImpulse (@930410), which is not part of the
    //  port. The direction is normalised, scaled by the force and stored in the
    //  vertex velocity slot (the "orientation" member consumed by
    //  AccountForDamping); its last component keeps v2's w.
    const float length = sqrtf(v2.x * v2.x + v2.y * v2.y + v2.z * v2.z);
    const float invLength = 1.f / length;

    Orientation& velocity = m_PhysSystem->m_VerticesList[closestVertex].m_Orientation;
    velocity.w = v2.x * invLength * force;
    velocity.x = v2.y * invLength * force;
    velocity.y = v2.z * invLength * force;
    velocity.z = v2.a;
}

Cloth* Cloth::Create(AllocatorIndex)
{
    return new Cloth;
}

const char Cloth::GetActiveTextureSet() const
{
    return m_Flags.TextureSet;
}

void Cloth::SetActiveTextureSet(const char set)
{
    int textureset = 1;

    //  Mirror Model::GetNumberOfTextureSets (@8844F0, observed): first
    //  pivot with skinned meshes. (Previous port indexed
    //  m_PivotsList[m_PivotsList.size()] — out of bounds by construction.)
    if (m_ModelAsset)
        for (const auto& pivot : m_ModelAsset->m_PivotsList)
            if (pivot.m_SkinnedMeshesList.size())
            {
                textureset = pivot.m_SkinnedMeshesList[0]->m_TextureReferences.size();
                break;
            }

    if (set >= textureset)
        m_Flags.TextureSet = GetNumberOfTexturesSets() - 1;
    else
        m_Flags.TextureSet = set;

    m_Id._3 = true;
}

const int Cloth::GetNumberOfTexturesSets() const
{
    if (!m_ModelAsset)
        return 1;

    //  Port-side guard against record-cast assets whose side-table
    //  vector fields hold record words (garbage counts); see
    //  Character::GetTextureSetSize.
    if (!m_ModelAsset->m_PivotsList.size() || m_ModelAsset->m_PivotsList.size() > 8192)
        return 1;

    unsigned int sets = 0;

    for (unsigned int meshIndex = 0; meshIndex < m_ModelAsset->m_PivotsList.size(); ++meshIndex)
    {
        if (++sets >= m_ModelAsset->m_PivotsList.size())
            return 1;
        else
            if (!m_ModelAsset->m_PivotsList[meshIndex].m_SkinnedMeshesList.size())
                break;
    }

    if (sets >= m_ModelAsset->m_PivotsList.size() || !m_ModelAsset->m_PivotsList[sets].m_SkinnedMeshesList.size())
        return 1;

    return m_ModelAsset->m_PivotsList[sets].m_SkinnedMeshesList.size();
}

const float Cloth::GetOpacity() const
{
    return m_Opacity;
}

void Cloth::SetOpacity(const float opacity)
{
    m_Opacity = opacity;
}

const bool Cloth::ShouldAddBlend() const
{
    return m_Flags.AddBlend;
}

void Cloth::SetShouldAddBlend(const bool add)
{
    m_Flags.AddBlend = add;
}

const char* Cloth::GetModelRes() const
{
    return m_ModelAsset ? m_ModelAsset->GetName() : nullptr;
}

void Cloth::SetModelRes(const char* modelres)
{
    //  @92AA30. The native m_ModelAsset (0x64) is an AssetLoader; the resource
    //  is swapped through a temporary loader so exactly one reference is kept.
    AssetLoader assload(modelres);
    ModelAsset* const loadedModel = (ModelAsset*)assload.m_AssetPtr;

    if (loadedModel)
        g_AssetManager->IncreaseResourceReferenceCount(loadedModel);

    if (m_ModelAsset)
        g_AssetManager->DecreaseResourceReferenceCount(m_ModelAsset);

    m_ModelAsset = loadedModel;

    delete m_MeshBuffer;
    m_MeshBuffer = nullptr;

    delete m_PhysSystem;
    m_PhysSystem = nullptr;

    if (!m_ModelAsset)
        return;

    if (!m_ModelAsset->m_PivotsList.size() || !m_ModelAsset->m_PivotsList[0].m_SkinnedMeshesList.size())
        return;

    m_MeshBuffer = new MeshBuffer_Dx9(m_ModelAsset->m_PivotsList[0].m_SkinnedMeshesList[0], 1);

    //  @92AB76: vertex total comes from the mesh buffer's vertex buffer.
    const unsigned int verticesTotal = m_MeshBuffer->GetVertexBuffer()->m_InitialVerticiesCapacity;

    m_PhysSystem = new PhysSystem(verticesTotal, this, 1);
    m_PhysSystem->m_NumIterations = m_Flags.Iterations;
    m_PhysSystem->m_Weight = m_Weight;
    m_PhysSystem->m_Damping = m_Damping * 0.009f;

    m_MeshBuffer->LockDataBuffers(2);

    //  Copy the mesh positions and normals into the simulation.
    for (unsigned int i = 0; i < verticesTotal; ++i)
    {
        Vector4f position;
        m_MeshBuffer->GetPositionFromVertexBuffer(position, i);
        m_PhysSystem->SetVertexPos(i, position);

        Vector4f normal;
        m_MeshBuffer->GetNormalFromVertexBuffer(normal, i);
        m_PhysSystem->SetNormalPos(i, normal);
    }

    //  Helpers for the connectivity pass below (@931400 and @92FCB0 in the
    //  native binary, neither of which is part of the port).
    auto getVertexPosition = [this](const unsigned int index)
    {
        Vector4f position;
        m_MeshBuffer->GetPositionFromVertexBuffer(position, index);
        return position;
    };

    auto distanceBetween = [](const Vector4f& a, const Vector4f& b)
    {
        const float dx = a.x - b.x;
        const float dy = a.y - b.y;
        const float dz = a.z - b.z;
        return sqrtf(dx * dx + dy * dy + dz * dz);
    };

    //  @931400: add a rest-length constraint unless the pair is already known.
    auto addRestLength = [this](int indexA, int indexB, const float length)
    {
        if (std::isnan(length))
            return;

        if (indexA > indexB)
            std::swap(indexA, indexB);

        for (unsigned int i = 0; i < m_PhysSystem->m_RestLength.size(); ++i)
        {
            const unsigned int packed = m_PhysSystem->m_RestLength[i].field_0;
            if ((packed & 0xFFFF) == (unsigned int)indexA && (packed >> 16) == (unsigned int)indexB)
                return;
        }

        m_PhysSystem->m_RestLength.push_back({ ((unsigned int)indexB << 16) | (indexA & 0xFFFF), length * length });
    };

    //  @92FCB0: remember up to two neighbours per vertex so @930FA0 can rebuild
    //  the normals. The native code additionally picks the pair by angle; the
    //  two vertex slots are filled in the order they are seen here.
    auto linkVertices = [this](const unsigned short indexA, const unsigned short indexB)
    {
        if (indexA == indexB || indexB == 0xFFFF)
            return;

        auto& vertex = m_PhysSystem->m_VerticesList[indexA];
        if (vertex.field_30 == -1)
            vertex.field_30 = (short)indexB;
        else if (vertex.field_32 == -1)
            vertex.field_32 = (short)indexB;
    };

    //  @92ABBF: seed with the first two indices, then treat every following
    //  index together with the two preceding ones as one triangle: add the two
    //  new rest lengths and link all three vertices with each other.
    unsigned short previousPreviousIndex = m_MeshBuffer->GetFaceIndex(0);
    unsigned short previousIndex = m_MeshBuffer->GetFaceIndex(1);

    addRestLength(previousPreviousIndex, previousIndex, distanceBetween(getVertexPosition(previousPreviousIndex), getVertexPosition(previousIndex)));

    const unsigned int indicesTotal = m_MeshBuffer->GetIndexBuffer()->m_TotalIndicies;
    for (unsigned int i = 2; i < indicesTotal; ++i)
    {
        const unsigned short currentIndex = m_MeshBuffer->GetFaceIndex(i);

        addRestLength(currentIndex, previousIndex, distanceBetween(getVertexPosition(currentIndex), getVertexPosition(previousIndex)));
        addRestLength(currentIndex, previousPreviousIndex, distanceBetween(getVertexPosition(currentIndex), getVertexPosition(previousPreviousIndex)));

        linkVertices(previousIndex, currentIndex);
        linkVertices(currentIndex, previousIndex);
        linkVertices(previousPreviousIndex, currentIndex);
        linkVertices(currentIndex, previousPreviousIndex);
        linkVertices(previousIndex, previousPreviousIndex);
        linkVertices(previousPreviousIndex, previousIndex);

        previousPreviousIndex = previousIndex;
        previousIndex = currentIndex;
    }

    //  @92AEA9: the native code pins every entry of the mesh's list at 0x44
    //  through @9314C0. That symbol is an unresolved import thunk in the dump
    //  and its body is not available, so m_List_4 is left empty.

    //  @92AECA: additional constraints stored as (index << 16 | index) pairs.
    const std::vector<int>& facesToSplit = m_ModelAsset->m_PivotsList[0].m_FacesToSplit;
    for (unsigned int i = 0; i < facesToSplit.size(); ++i)
    {
        const unsigned short indexA = (unsigned short)(facesToSplit[i] & 0xFFFF);
        const unsigned short indexB = (unsigned short)(facesToSplit[i] >> 16);

        addRestLength(indexA, indexB, distanceBetween(getVertexPosition(indexA), getVertexPosition(indexB)));
    }

    //  @92AFAB: the bound centre is the average of the surface-property
    //  vertices (the native list at 0x44). m_BoundingRadius.w keeps the radius.
    Vector4f center = {};
    unsigned int centerCount = 0;

    const std::vector<int>& surfaceProperties = m_ModelAsset->m_PivotsList[0].m_SurfaceProperties;
    for (unsigned int i = 0; i < surfaceProperties.size(); ++i)
    {
        const Vector4f position = getVertexPosition((unsigned short)surfaceProperties[i]);
        center.x += position.x;
        center.y += position.y;
        center.z += position.z;
        ++centerCount;
    }

    if (centerCount)
    {
        const float invCount = 1.f / (float)centerCount;
        center.x *= invCount;
        center.y *= invCount;
        center.z *= invCount;
    }

    m_MeshBuffer->UnlockBuffers();

    m_BoundingRadius.x = center.x;
    m_BoundingRadius.y = center.y;
    m_BoundingRadius.z = center.z;

    //  @9300F0 transforms the vertex positions/normals with the cloth's world
    //  matrix; that PhysSystem helper is not part of the port yet.

    if (m_QuadTree)
        m_QuadTree->Refresh();

    TryInstantiate();
}

const float Cloth::GetWeight() const
{
    return m_Weight;
}

void Cloth::SetWeight(const float weight)
{
    m_Weight = weight >= 0.1f ? weight : 0.1f;
    m_PhysSystem->m_Weight = weight >= 0.1f ? weight : 0.1f;
}

const float Cloth::GetWindInfluence() const
{
    return m_WindInfluence;
}

void Cloth::SetWindInfluence(const float influence)
{
    m_WindInfluence = influence;
    m_PhysSystem->m_WindInfluence = influence;
}

const float Cloth::GetDamping() const
{
    return m_Damping;
}

void Cloth::SetDamping(const float damping)
{
    m_Damping = damping;
    m_PhysSystem->m_Damping = damping * 0.009f;
}

const int Cloth::GetIterations() const
{
    return m_Flags.Iterations;
}

void Cloth::SetIterations(const char iterations)
{
    m_Flags.Iterations = iterations;
    m_PhysSystem->m_NumIterations = iterations;
}

const float Cloth::GetBoundingRadius() const
{
    return m_BoundingRadius.a;
}

void Cloth::SetBoundingRadius(const float radius)
{
    m_BoundingRadius.a = radius;

    if (m_QuadTree)
        m_QuadTree->Refresh();
}

const bool Cloth::ShouldAlwaysUpdate() const
{
    return m_Flags.AllwaysUpdate;
}

void Cloth::SetShouldAlwaysUpdate(const bool update)
{
    m_Flags.AllwaysUpdate = update;
}

void Cloth::ApplyImpulse(int* args)
{
    const Vector4f vec1((float)args[0], (float)args[1], (float)args[2], 0);
    const Vector4f vec2((float)args[3], (float)args[4], (float)args[5], 0);
    const float force = (float)args[6];

    ApplyImpulse_Impl(vec1, vec2, force);
}

void Cloth::Register()
{
    tCloth = new EntityType("Cloth");
    tCloth->InheritFrom(tNode);
    tCloth->SetCreator((CREATOR)Create);

    tCloth->RegisterProperty(tINTEGER, "active_texture_set", (EntityGetterFunction)&GetActiveTextureSet, (EntitySetterFunction)&SetActiveTextureSet, "control=slider|min=0|max=16");
    tCloth->RegisterProperty(tINTEGER, "number_of_textures_sets", (EntityGetterFunction)&GetNumberOfTexturesSets, nullptr, "control=string");
    tCloth->RegisterProperty(tNUMBER, "opacity", (EntityGetterFunction)&GetOpacity, (EntitySetterFunction)&SetOpacity, "control=slider|min=0|max=1");
    tCloth->RegisterProperty(tTRUTH, "addblend", (EntityGetterFunction)&ShouldAddBlend, (EntitySetterFunction)&SetShouldAddBlend, "control=truth|name=");
    tCloth->RegisterProperty(tSTRING, "modelres", (EntityGetterFunction)&GetModelRes, (EntitySetterFunction)&SetModelRes, "control=resource|type=*.model");
    tCloth->RegisterProperty(tNUMBER, "Weight", (EntityGetterFunction)&GetWeight, (EntitySetterFunction)&SetWeight, "control=slider|min=0|max=5");
    tCloth->RegisterProperty(tNUMBER, "WindInfluence", (EntityGetterFunction)&GetWindInfluence, (EntitySetterFunction)&SetWindInfluence, "control=slider|min=0|max=100");
    tCloth->RegisterProperty(tNUMBER, "Damping", (EntityGetterFunction)&GetDamping, (EntitySetterFunction)&SetDamping, "control=slider|min=0|max=1");
    tCloth->RegisterProperty(tINTEGER, "Iterations", (EntityGetterFunction)&GetIterations, (EntitySetterFunction)&SetIterations, "control=slider|min=1|max=5");
    tCloth->RegisterProperty(tNUMBER, "BoundingRadius", (EntityGetterFunction)&GetBoundingRadius, (EntitySetterFunction)&SetBoundingRadius, "control=slider|min=0|max=20");
    tCloth->RegisterProperty(tTRUTH, "AllwaysUpdate", (EntityGetterFunction)&ShouldAlwaysUpdate, (EntitySetterFunction)&SetShouldAlwaysUpdate, "control=truth");

    tCloth->RegisterScript("ApplyImpulse(vector,vector,number)", (EntityFunctionMember)&ApplyImpulse, NULL, NULL, NULL, nullptr, nullptr);

    tCloth->PropagateProperties();
}
#include "Shadow.h"
#include "AssetManager.h"
#include "Scene.h"
#include "GfxInternal.h"

#include "StringType.h"
#include "NumberType.h"
#include "IntegerType.h"
#include "TruthType.h"

#include <algorithm>
#include <cmath>

int Shadow::TotalShadows;
Vector4f Shadow::_A12B70 = { 1000, 1000, 1000, 0 };
std::vector<Vector4f> Shadow::_A12B60;
std::vector<int> Shadow::_A3E09C;
MeshBuffer* Shadow::ShadowMeshBuffer;

EntityType* tShadow;

Shadow::Shadow() : Node(NODE_MASK_POSITION | NODE_MASK_QUADTREE)
{
    MESSAGE_CLASS_CREATED(Shadow);

    //  @8EE3CB..@8EE51F: the native constructor initializes the shadow state,
    //  creates its collision probe and bumps the instance counter.
    m_FrameBuffer_1 = nullptr;
    m_FrameBuffer_2 = nullptr;
    m_Texture.m_AssetPtr = nullptr;
    m_Texture.m_Empty = (int*)1;
    m_ShadowRadiusX = 1.f;
    m_ShadowRadiusY = 1.f;
    m_Bone = nullptr;
    field_80 = nullptr;
    field_84 = Vector4f(1000.f, 1000.f, 1000.f, 0.f);
    m_Flags.Opacity = 0xFF;
    m_Flags.Complexity = 0;
    m_Flags.AlignRotation = 0;
    m_Flags.HintValid = 0;
    m_Flags.HintCounter = 0;
    m_Flags.CachedOpacity = 0;
    m_CollisionContactPos = Vector4f();
    m_CollisionClosestNormal = Vector4f();
    m_HintNode = nullptr;
    m_HintCollisionVolume = 0;

    m_CollisionProbe = tCollisionProbe ? (CollisionProbe*)tCollisionProbe->CreateNode() : nullptr;
    if (m_CollisionProbe)
    {
        m_CollisionProbe->m_ScriptEntity = tCollisionProbe;
        m_CollisionProbe->SetFlags((m_CollisionProbe->m_Flags.m_Flags & 0xFDF) | 0x20);
    }

    TotalShadows++;
    m_Id._3 = true;
}

Shadow::~Shadow()
{
    MESSAGE_CLASS_DESTROYED(Shadow);
}

void Shadow::Destroy()
{
    TotalShadows--;

    if (TotalShadows == 1)
        delete ShadowMeshBuffer;

    delete m_FrameBuffer_1;
    delete m_FrameBuffer_2;

    m_CollisionProbe->Destroy();

    field_80 = 0;

    Node::Destroy();
}

void Shadow::Instantiate()
{
    m_QuadTree->m_UserType = m_QuadTree->m_UserType & 0xFFFFFF | m_QuadTree->m_UserType & 0xFF000000 | 0x8000000;
    m_QuadTree->Refresh();

    if (m_BoneName.Empty() || m_Parent == Scene::SceneInstance)
        m_Bone = nullptr;
    else
        m_Bone = (Node*)m_Parent->FindNode(m_BoneName.m_Str);

    field_80 = 0;
    if (m_QuadTree)
        m_QuadTree->Refresh();

    m_Id._3 = true;
}

namespace
{
    constexpr float kInv255 = 1.f / 255.f;
    constexpr float kHalf = 0.5f;
    constexpr float kShadowRadiusScale = 5.f;
    constexpr float kHintNodeDistance = 0.1f;
    constexpr float kHintDistanceEpsilon = 0.001f;
    constexpr int   kMaxHintAttempts = 9;

    //  One shadow triangle: three world-space vertices, 0x30 bytes in total.
    struct ShadowTriangle
    {
        Vector4f    m_Vertices[3];
    };

    inline float Dot3(const Vector4f& lhs, const Vector4f& rhs)
    {
        return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
    }

    inline Vector4f Cross3(const Vector4f& lhs, const Vector4f& rhs)
    {
        return Vector4f(
            lhs.y * rhs.z - lhs.z * rhs.y,
            lhs.z * rhs.x - lhs.x * rhs.z,
            lhs.x * rhs.y - lhs.y * rhs.x,
            0.f);
    }

    inline float Clamp01(const float value)
    {
        if (value < 0.f)
            return 0.f;
        if (value > 1.f)
            return 1.f;

        return value;
    }

    //  @46BD70: shortest-arc quaternion (x, y, z, w) rotating 'from' onto 'to'.
    Vector4f QuaternionFromTo(const Vector4f& from, const Vector4f& to)
    {
        const Vector4f axis = Cross3(from, to);
        const float axisLength = sqrtf(Dot3(axis, axis));

        if (axisLength <= 0.00001f)
            return Vector4f(0.f, 0.f, 0.f, 1.f);

        float cosine = Dot3(from, to) / (sqrtf(Dot3(from, from)) * sqrtf(Dot3(to, to)));
        if (cosine < -1.f)
            cosine = -1.f;
        else if (cosine > 1.f)
            cosine = 1.f;

        const float halfAngle = acosf(cosine) * kHalf;
        const float sine = sinf(halfAngle) / axisLength;

        return Vector4f(axis.x * sine, axis.y * sine, axis.z * sine, cosf(halfAngle));
    }

    //  @8EBCE0: intersection of the ray (origin, direction) with the plane
    //  through 'planePoint' with normal 'planeNormal'.
    void IntersectRayPlane(Vector4f& out, const Vector4f& origin, const Vector4f& direction,
                           const Vector4f& planePoint, const Vector4f& planeNormal)
    {
        const float denominator = Dot3(planeNormal, direction);

        if (denominator == 0.f)
        {
            //  @9B7084..@9B7090: the native fallback vector.
            out = Vector4f(0.f, 0.f, 0.f, 0.f);
            return;
        }

        const float t = (planeNormal.x * (planePoint.x - origin.x) +
                         planeNormal.y * (planePoint.y - origin.y) +
                         planeNormal.z * (planePoint.z - origin.z)) / denominator;

        out = Vector4f(origin.x + direction.x * t,
                       origin.y + direction.y * t,
                       origin.z + direction.z * t,
                       origin.a);
    }

    //  @8EE770: collects the shadow-casting mesh triangles below 'parent'. The
    //  native traversal walks fragments/models/pivots and filters by render
    //  flags through a number of systems that are not part of the port yet, so
    //  no triangles are appended here.
    template <typename T>
    void CollectShadowGeometry(const Vector4f& position, const float scaledRadius,
                               const float radius, std::vector<T>& outTriangles,
                               Node* parent, const bool staticPass)
    {
        (void)position;
        (void)scaledRadius;
        (void)radius;
        (void)outTriangles;
        (void)parent;
        (void)staticPass;
    }

    //  @8EC520: submits world-space triangles as blob-shadow triangles. Every
    //  vertex is projected into the shadow texture's UV space and faded by its
    //  height above the shadow plane.
    void RenderShadowTriangles(FrameBuffer* const framebuffer, const Vector4f* const triangles,
                               const unsigned int triangleCount, const Vector4f& center,
                               const Vector4f& radii, Texture* const texture, const float opacity)
    {
        if (!framebuffer || !texture || triangleCount == 0)
            return;

        const float maxRadius = std::max(radii.x, radii.y);
        const float invMaxRadius = maxRadius > 0.f ? 1.f / maxRadius : 0.f;
        const float uvScaleX = radii.x > 0.f ? kHalf / radii.x : 0.f;
        const float uvScaleY = radii.y > 0.f ? kHalf / radii.y : 0.f;

        framebuffer->SubmitEnableZWriteCommand(false);
        framebuffer->SubmitSetOpacityCommand(1.f, nullptr);
        framebuffer->SubmitSetTextureAddressModeCommand(1, 0);
        framebuffer->SubmitBeginShadowCommand(texture);

        for (unsigned int i = 0; i < triangleCount; ++i)
        {
            const ShadowTriangle& triangle = reinterpret_cast<const ShadowTriangle*>(triangles)[i];
            Vector2f uvs[3];
            float fades[3];

            for (int v = 0; v < 3; ++v)
            {
                const float dx = triangle.m_Vertices[v].x - center.x;
                const float dy = triangle.m_Vertices[v].y - center.y;
                const float dz = triangle.m_Vertices[v].z - center.z;

                uvs[v] = Vector2f(kHalf + dx * uvScaleX, kHalf + dz * uvScaleY);
                fades[v] = Clamp01(1.f - fabsf(dy) * invMaxRadius) * opacity;
            }

            //  The native code culls faces whose projected normal is nearly
            //  perpendicular to the shadow plane (threshold @9B74EC).
            const Vector4f edge1(triangle.m_Vertices[1].x - triangle.m_Vertices[0].x,
                                 triangle.m_Vertices[1].y - triangle.m_Vertices[0].y,
                                 triangle.m_Vertices[1].z - triangle.m_Vertices[0].z, 0.f);
            const Vector4f edge2(triangle.m_Vertices[2].x - triangle.m_Vertices[0].x,
                                 triangle.m_Vertices[2].y - triangle.m_Vertices[0].y,
                                 triangle.m_Vertices[2].z - triangle.m_Vertices[0].z, 0.f);
            const Vector4f normal = Cross3(edge1, edge2);

            if (Dot3(normal, normal) == 0.f)
                continue;

            framebuffer->SubmitRenderShadowCommand(
                triangle.m_Vertices[0], triangle.m_Vertices[1], triangle.m_Vertices[2],
                uvs[0], uvs[1], uvs[2], fades[0], fades[1], fades[2]);
        }

        framebuffer->SubmitEndShadowCommand();
        framebuffer->SubmitSetTextureAddressModeCommand(0, 0);
        framebuffer->SubmitEnableZWriteCommand(true);
    }
}

void Shadow::Render()
{
    //  @8EEF5A: skip shadows when the quad tree is gone, its LOD is past the
    //  threshold or the LOD fade (0..255 scaled by 1/255 @9B38E8) is 0.
    const float lodFade =
        (m_QuadTree && m_QuadTree->m_Lod < 6)
            ? (float)(unsigned char)m_QuadTree->m_LodFade * kInv255
            : 0.f;

    if (lodFade == 0.f)
    {
        //  @8EEF7D: release both frame buffers and flag the entity for a refresh.
        delete m_FrameBuffer_1;
        m_FrameBuffer_1 = nullptr;

        delete m_FrameBuffer_2;
        m_FrameBuffer_2 = nullptr;

        m_Id._3 = true;
        return;
    }

    //  The probe is created by the constructor when the CollisionProbe entity
    //  type has been registered; nothing can be rendered without it.
    if (!m_CollisionProbe)
        return;

    //  @8EEF9E: cache the quantized fade (0..31) and mark the entity dirty when
    //  it changes.
    const unsigned int cachedOpacity = (unsigned int)(lodFade * 31.f);
    if (m_Flags.CachedOpacity != cachedOpacity)
    {
        m_Id._3 = true;
        m_Flags.CachedOpacity = (unsigned char)cachedOpacity;
    }

    const auto getTexture = [this]() -> Texture*
    {
        if (!m_Texture.m_AssetPtr)
            return nullptr;

        TextureAsset* const textureAsset = m_Texture.GetAsset<TextureAsset>();
        return textureAsset ? (Texture*)ALIGN_4BYTES(textureAsset->m_Texture_1) : nullptr;
    };

    if (m_Id._3)
    {
        //  @8EEFC9: create the shadow frame buffer on first use.
        if (!m_FrameBuffer_1)
        {
            m_FrameBuffer_1 = new FrameBuffer(0x20, m_Flags.Complexity != 0 ? 0x4A : 0x46, 2);
            if (!m_FrameBuffer_1)
            {
                g_GfxInternal->SetRenderBufferIsEmpty(true);
                return;
            }
        }

        m_Id._3 = false;

        //  @8EF016: dispatch on the configured shadow complexity.
        if (m_Flags.Complexity == 0)
        {
            //  Simple blob shadow: query the collision probe below this node,
            //  keep the contact hint while it is valid, then draw the shared
            //  shadow mesh aligned to the contact normal.
            const float maxRadius = std::max(m_ShadowRadiusX, m_ShadowRadiusY);
            const float scaledRadius = maxRadius * kShadowRadiusScale;

            DirectX::XMMATRIX world;
            if (m_Bone)
                m_Bone->GetWorldMatrix(world);
            else
                GetWorldMatrix(world);

            const Vector4f worldPosition(XMMatrixComp(world, 3, 0), XMMatrixComp(world, 3, 1),
                                         XMMatrixComp(world, 3, 2), XMMatrixComp(world, 3, 3));
            const Vector4f probeTop(worldPosition.x, worldPosition.y + kHintNodeDistance,
                                    worldPosition.z, 0.f);
            const Vector4f probeBottom(worldPosition.x, worldPosition.y - scaledRadius,
                                       worldPosition.z, 0.f);

            if (!m_CollisionProbe->IsOptimisticMode())
                m_HintNode = nullptr;

            const float moveX = worldPosition.x - field_84.x;
            const float moveY = worldPosition.y - field_84.y;
            const float moveZ = worldPosition.z - field_84.z;

            //  @8EF258: only update the probe when the parent changed or the
            //  node moved more than 0.15 of the scaled radius squared.
            if (field_80 != m_Parent ||
                moveX * moveX + moveY * moveY + moveZ * moveZ > scaledRadius * scaledRadius * 0.15f)
            {
                m_CollisionProbe->Reset_Impl();

                const Vector4f midpoint((probeTop.x + probeBottom.x) * kHalf,
                                        (probeTop.y + probeBottom.y) * kHalf,
                                        (probeTop.z + probeBottom.z) * kHalf, 0.f);
                m_CollisionProbe->SetPos(midpoint);

                //  @8EF416: the probe's radius-like field is set to twice the
                //  maximum shadow radius for the query, then reset to 0.01 at
                //  @8EF4E7. The other native probe field (@8EF42F, +0xB4) has no
                //  counterpart in the port's CollisionProbe layout.
                m_CollisionProbe->SetRadius(maxRadius * 2.f);

                if (m_Parent != Scene::SceneInstance)
                    m_CollisionProbe->IgnoreNode_Impl(m_Parent);

                field_80 = m_Parent;
                m_CollisionProbe->Update_Impl(true, probeTop, probeBottom);
                m_CollisionProbe->SetRadius(0.01f);
                field_84 = worldPosition;
            }

            m_CollisionProbe->SetHintNode(m_HintNode);
            m_CollisionProbe->SetHintCollisionVolume(m_HintCollisionVolume);

            if (!m_Flags.HintValid || m_Flags.HintCounter > kMaxHintAttempts)
            {
                //  @8EF5AE..@8EF758: refresh the hint with a closest-node query.
                if (m_CollisionProbe->GetClosestNode_Impl(-1, probeTop, probeBottom))
                {
                    m_Flags.HintCounter = 0;
                    if (m_CollisionProbe->GetMinDistance() - kHintNodeDistance > kHintDistanceEpsilon)
                    {
                        m_Flags.HintValid = true;
                        m_CollisionProbe->GetContactPos(m_CollisionContactPos);
                        m_CollisionProbe->GetClosestNormal(m_CollisionClosestNormal);
                        m_HintNode = m_CollisionProbe->GetClosestNode();
                        m_HintCollisionVolume = m_CollisionProbe->GetClosestCollisionVolume();
                    }
                    else
                    {
                        m_Flags.HintValid = false;
                        m_HintNode = nullptr;
                        m_HintCollisionVolume = 0;
                    }
                }
            }
            else
            {
                //  @8EF783..@8EF89E: keep the hint alive with a line query while
                //  it is still recent.
                if (m_CollisionProbe->IsLineColliding_Impl(-1, probeTop, probeBottom))
                {
                    //  @8EF5D9: reproject the cached contact position onto the
                    //  contact plane with a vertical ray before comparing hints.
                    Vector4f intersection;
                    IntersectRayPlane(intersection, probeBottom, Vector4f(0.f, -1.f, 0.f, 0.f),
                                      m_CollisionContactPos, m_CollisionClosestNormal);
                    m_CollisionContactPos = intersection;

                    if (m_HintNode != m_CollisionProbe->GetClosestNode() ||
                        m_HintCollisionVolume != m_CollisionProbe->GetClosestCollisionVolume())
                    {
                        if (m_CollisionProbe->GetClosestNode_Impl(-1, probeTop, probeBottom))
                        {
                            m_Flags.HintCounter = 0;
                            if (m_CollisionProbe->GetMinDistance() - kHintNodeDistance > kHintDistanceEpsilon)
                            {
                                m_Flags.HintValid = true;
                                m_CollisionProbe->GetContactPos(m_CollisionContactPos);
                                m_CollisionProbe->GetClosestNormal(m_CollisionClosestNormal);
                            }
                            else
                            {
                                m_Flags.HintValid = false;
                                m_HintNode = nullptr;
                                m_HintCollisionVolume = 0;
                            }
                        }
                    }

                    m_Flags.HintCounter++;
                    m_HintNode = m_CollisionProbe->GetClosestNode();
                    m_HintCollisionVolume = m_CollisionProbe->GetClosestCollisionVolume();
                }
                else
                {
                    m_Flags.HintValid = false;
                    m_HintNode = nullptr;
                    m_HintCollisionVolume = 0;
                }
            }

            //  @8EF8B2: draw the blob shadow when a valid contact hint exists.
            m_FrameBuffer_1->Reset();

            if (m_Flags.HintValid)
            {
                m_FrameBuffer_1->SubmitEnableZWriteCommand(false);
                m_FrameBuffer_1->SubmitSetCurrentTextureCommand(getTexture(), 0);

                const float distX = worldPosition.x - m_CollisionContactPos.x;
                const float distY = worldPosition.y - m_CollisionContactPos.y;
                const float distZ = worldPosition.z - m_CollisionContactPos.z;
                const float distance = sqrtf(distX * distX + distY * distY + distZ * distZ) * 0.2f;

                float opacity = (float)m_Flags.Opacity * kInv255;
                if (maxRadius > 0.f)
                    opacity *= 1.f - distance / maxRadius;
                opacity *= GetLodFade();
                opacity = Clamp01(opacity);
                m_FrameBuffer_1->SubmitSetOpacityCommand(opacity, nullptr);

                //  @8EF9E5..@8EFA68: orient the shadow mesh from the world up
                //  vector onto the contact normal, then flatten it onto the
                //  ground with the (radiusX, 0, radiusY) scale.
                const Vector4f up(0.f, 1.f, 0.f, 0.f);   // @9B70B4
                const Vector4f quaternion = QuaternionFromTo(up, m_CollisionClosestNormal);
                const DirectX::XMMATRIX rotation = DirectX::XMMatrixRotationQuaternion(
                    DirectX::XMVectorSet(quaternion.x, quaternion.y, quaternion.z, quaternion.a));
                const DirectX::XMMATRIX scale = DirectX::XMMatrixScaling(
                    m_ShadowRadiusX + maxRadius, 0.f, m_ShadowRadiusY + maxRadius);
                const DirectX::XMMATRIX translation = DirectX::XMMatrixTranslation(
                    m_CollisionContactPos.x, m_CollisionContactPos.y + 0.03f, m_CollisionContactPos.z);

                m_FrameBuffer_1->SubmitSetModelMatrixCommand(rotation * scale * translation);

                if (ShadowMeshBuffer)
                    m_FrameBuffer_1->SubmitRenderMeshBufferCommand_1((const MeshBuffer_Dx9*)ShadowMeshBuffer);

                m_FrameBuffer_1->SubmitEnableZWriteCommand(true);
            }
        }
        else if (m_Flags.Complexity == 1)
        {
            //  Mesh-precise shadow: rebuild the cached triangle list when this
            //  node moved, then submit every cached triangle.
            const float maxRadius = std::max(m_ShadowRadiusX, m_ShadowRadiusY);

            DirectX::XMMATRIX world;
            if (m_Bone)
                m_Bone->GetWorldMatrix(world);
            else
                GetWorldMatrix(world);

            const Vector4f worldPosition(XMMatrixComp(world, 3, 0), XMMatrixComp(world, 3, 1),
                                         XMMatrixComp(world, 3, 2), XMMatrixComp(world, 3, 3));

            //  @8EFBFF..@8EFC28: refresh when the shadow moved more than one
            //  unit or by more than 0.5 on the Y axis.
            const float moveX = worldPosition.x - _A12B70.x;
            const float moveY = worldPosition.y - _A12B70.y;
            const float moveZ = worldPosition.z - _A12B70.z;
            if (moveX * moveX + moveY * moveY + moveZ * moveZ > 1.f ||
                worldPosition.y - _A12B70.y > kHalf)
            {
                _A12B60.clear();
                _A12B70 = Vector4f(worldPosition.x, worldPosition.y, worldPosition.z, 0.f);
                CollectShadowGeometry(worldPosition, maxRadius * kShadowRadiusScale, maxRadius,
                                      _A12B60, m_Parent, false);
            }

            m_FrameBuffer_1->Reset();
            m_FrameBuffer_1->SubmitSetModelMatrixCommand(DirectX::XMMatrixIdentity());
            RenderShadowTriangles(m_FrameBuffer_1, _A12B60.data(),
                                  (unsigned int)(_A12B60.size() / 3), worldPosition,
                                  Vector4f(m_ShadowRadiusX, m_ShadowRadiusY, 0.f, 0.f),
                                  getTexture(), (float)m_Flags.Opacity * kInv255);
        }

        //  @8F182B: the native switch only reaches this for the two known
        //  complexity values.
        if (m_Flags.Complexity <= 1)
            m_FrameBuffer_1->_436BF0();
    }

    //  @8F1833: select the shadow render layer and stop for every complexity
    //  other than mesh-precise.
    if (m_FrameBuffer_1)
        m_FrameBuffer_1->_436040(5, 0.f);

    if (m_Flags.Complexity != 1)
        return;

    //  @8F1855..@8F1A44: the scene-wide precise shadow pass. Its caster list is
    //  rebuilt once per frame and cached in _A3E09C.
    static int s_LastCollectedFrame = -1;
    static int s_CollectedTriangleCount = 0;

    DirectX::XMMATRIX world;
    GetWorldMatrix(world);

    const Vector4f worldPosition(XMMatrixComp(world, 3, 0), XMMatrixComp(world, 3, 1),
                                 XMMatrixComp(world, 3, 2), XMMatrixComp(world, 3, 3));
    const float maxRadius = std::max(m_ShadowRadiusX, m_ShadowRadiusY);

    if (s_LastCollectedFrame != Scene::TotalFrames)
    {
        s_LastCollectedFrame = Scene::TotalFrames;
        s_CollectedTriangleCount = 0;
        CollectShadowGeometry(worldPosition, maxRadius * kShadowRadiusScale, maxRadius,
                              _A3E09C, m_Parent, true);
        s_CollectedTriangleCount = (int)(_A3E09C.size() / 12);
    }

    if (s_CollectedTriangleCount > 0)
    {
        if (!m_FrameBuffer_2)
        {
            m_FrameBuffer_2 = new FrameBuffer(0x20, 0x4A, 2);
            if (!m_FrameBuffer_2)
            {
                g_GfxInternal->SetRenderBufferIsEmpty(true);
                return;
            }
        }

        m_FrameBuffer_2->Reset();
        m_FrameBuffer_2->SubmitSetModelMatrixCommand(DirectX::XMMatrixIdentity());
        RenderShadowTriangles(m_FrameBuffer_2,
                              reinterpret_cast<const Vector4f*>(_A3E09C.data()),
                              (unsigned int)s_CollectedTriangleCount, worldPosition,
                              Vector4f(m_ShadowRadiusX, m_ShadowRadiusY, 0.f, 0.f),
                              getTexture(), (float)m_Flags.Opacity * kInv255);
        m_FrameBuffer_2->_436BF0();
        m_FrameBuffer_2->_436040(5, 0.f);
        return;
    }

    delete m_FrameBuffer_2;
    m_FrameBuffer_2 = nullptr;
}

void Shadow::Register()
{
    tShadow = new EntityType("Shadow");
    tShadow->InheritFrom(tNode);
    tShadow->SetCreator((CREATOR)Create);

    tShadow->RegisterProperty(tSTRING, "Texture", (EntityGetterFunction)&GetTexture, (EntitySetterFunction)&SetTexture, "control=resource|type=*.bmp");
    tShadow->RegisterProperty(tNUMBER, "Shadowradius", (EntityGetterFunction)&GetShadowRadius, (EntitySetterFunction)&SetShadowRadius, nullptr);
    tShadow->RegisterProperty(tNUMBER, "ShadowradiusX", (EntityGetterFunction)&GetShadowRadiusX, (EntitySetterFunction)&SetShadowRadiusX, "control=slider|min=0|max=10");
    tShadow->RegisterProperty(tNUMBER, "ShadowradiusY", (EntityGetterFunction)&GetShadowRadiusY, (EntitySetterFunction)&SetShadowRadiusY, "control=slider|min=0|max=10");
    tShadow->RegisterProperty(tSTRING, "Bonename", (EntityGetterFunction)&GetBoneName, (EntitySetterFunction)&SetBoneName, "control=string");
    tShadow->RegisterProperty(tINTEGER, "Complexity", (EntityGetterFunction)&GetComplexity, (EntitySetterFunction)&SetComplexity, "control=dropdown|Simple=0|MeshPrecise=1");
    tShadow->RegisterProperty(tTRUTH, "AlignRotation", (EntityGetterFunction)&GetAlignRotation, (EntitySetterFunction)&SetAlignRotation, "control=truth");
    tShadow->RegisterProperty(tNUMBER, "Opacity", (EntityGetterFunction)&GetOpacity, (EntitySetterFunction)&SetOpacity, "control=slider|min=0|max=1");

    tShadow->RegisterScript("command_clear_hints", (EntityFunctionMember)&ClearHints);

    tShadow->PropagateProperties();
}

Shadow* Shadow::Create(AllocatorIndex)
{
    return new Shadow;
}

void Shadow::ClearHints()
{
    m_HintNode = nullptr;
}

void Shadow::SetOpacity(float opacity)
{
    if (opacity > 1.f)
        opacity = 1.f;
    else if (opacity <= 0.f)
        opacity = 0.f;

    m_Flags.Opacity = (unsigned char)(opacity * 255.f);
    m_Id._3 = true;
}

const float Shadow::GetOpacity() const
{
    return (float)(m_Flags.Opacity * (1.f / 255.f));
}

void Shadow::SetAlignRotation(const bool align)
{
    m_Flags.AlignRotation = align;
    m_Id._3 = true;
}

const bool Shadow::GetAlignRotation() const
{
    return m_Flags.AlignRotation;
}

void Shadow::SetComplexity(const ShadowComplexity complexity)
{
    m_Flags.Complexity = complexity;
    field_80 = nullptr;
    m_Id._3 = true;
}

const ShadowComplexity Shadow::GetComplexity() const
{
    //  NOTE: original code implies that ShadowComplexity is a unsigned short, but only 2 values are present in the release build.
    return (ShadowComplexity)m_Flags.Complexity;
}

void Shadow::SetBoneName(const char* const bonename)
{
    if (!bonename || !bonename[0] || m_Parent == Scene::SceneInstance)
    {
        m_Bone = nullptr;
        m_Id._3 = true;

        return;
    }

    m_BoneName = bonename;
    m_Bone = (Node*)m_Parent->FindNode(bonename);
    m_Id._3 = true;
}

const char* const Shadow::GetBoneName() const
{
    return m_BoneName.m_Str;
}

void Shadow::SetShadowRadiusY(const float radiusy)
{
    m_ShadowRadiusY = radiusy;
    m_Id._3 = true;
}

const float Shadow::GetShadowRadiusY() const
{
    return m_ShadowRadiusY;
}

void Shadow::SetShadowRadiusX(const float radiusx)
{
    m_ShadowRadiusX = radiusx;
    m_Id._3 = true;
}

const float Shadow::GetShadowRadiusX() const
{
    return m_ShadowRadiusX;
}

void Shadow::SetShadowRadius(const float radius)
{
    if (Node::m_Flags.ERR)
        return;

    m_ShadowRadiusX = radius;
    m_ShadowRadiusY = radius;
    SetFlags(0xBFF | 0x400);
    LogDump::LogA("Fixed up shadow radius\n");
    m_Id._3 = true;
}

const float Shadow::GetShadowRadius() const
{
    return m_ShadowRadiusX;
}

void Shadow::SetTexture(const char* const texturepath)
{
    m_Texture = AssetLoader(texturepath);
    m_Id._3 = true;
}

const char* const Shadow::GetTexture() const
{
    return m_Texture.m_AssetPtr ? m_Texture.m_AssetPtr->GetName() : nullptr;
}
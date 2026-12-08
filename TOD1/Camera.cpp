#include "Camera.h"
#include "Scene.h"
#include "BuiltinType.h"
#include "NumberType.h"
#include "GfxInternal.h"

EntityType* tCamera;
Vector4f Camera::ActiveCameraPosition;

void Camera::StoreActiveCameraPosition()
{
    const auto* scene = Scene::SceneInstance;
    const auto* camera = scene ? scene->m_ActiveCamera : nullptr;
    if (!camera)
        return;

    DirectX::XMMATRIX cameraMatrix;
    camera->GetMatrix(cameraMatrix);

    ActiveCameraPosition = *(Vector4f*)&cameraMatrix.r[3];
    ActiveCameraPosition.a = (float)tan((0.017453292 * camera->m_Fov) * 0.5f);
}

Camera::Camera() : Node(NODE_MASK_POSITION)
{
    MESSAGE_CLASS_CREATED(Camera);

    m_Offset = 0.f;
    m_Fov = 70.f;
    m_NearClip = 1.f;
    m_FarClip = 1000.f;
    m_DynlightCullRange = 100.f;
    field_4C = BuiltinType::ZeroVector;
}

void Camera::Update()
{
    Orientation orient;
    if (m_Position)
        orient = m_Position->m_Orientation;
    else
        orient = { 0.f, 0.f, 0.f, BuiltinType::Orient.z };

    const float d = (1.f / sqrtf((orient.x * orient.x) + (orient.w * orient.w) + (orient.y * orient.y) + (orient.z * orient.z)));
    Orientation normalisedOrient =
    {
        orient.w * d,
        orient.x * d,
        orient.y * d,
        orient.z * d
    };

    SetOrient(normalisedOrient);
    StoreActiveCameraPosition();
}

void Camera::GetMatrix(DirectX::XMMATRIX& outmat) const
{
    DirectX::XMMATRIX nodeMatrix;
    GetWorldMatrix(nodeMatrix);

    outmat.r[0] = DirectX::XMVectorSet(
        (((XMMatrixComp(nodeMatrix, 3, 0) * 0) + (XMMatrixComp(nodeMatrix, 2, 0) * 0)) + (XMMatrixComp(nodeMatrix, 1, 0) * 0)) + (XMMatrixComp(nodeMatrix, 0, 0) * 0),
        (((XMMatrixComp(nodeMatrix, 3, 1) * 0) + (XMMatrixComp(nodeMatrix, 2, 1) * 0)) + (XMMatrixComp(nodeMatrix, 1, 1) * 0)) + (XMMatrixComp(nodeMatrix, 0, 1) * 0),
        (((XMMatrixComp(nodeMatrix, 1, 2) * 0) + (XMMatrixComp(nodeMatrix, 3, 2) * 0)) + (XMMatrixComp(nodeMatrix, 0, 2) * 1)) + (XMMatrixComp(nodeMatrix, 2, 2) * 0),
        (((XMMatrixComp(nodeMatrix, 1, 3) * 0) + (XMMatrixComp(nodeMatrix, 0, 3) * 1)) + (XMMatrixComp(nodeMatrix, 3, 3) * 0)) + (XMMatrixComp(nodeMatrix, 2, 3) * 0));

    outmat.r[1] = DirectX::XMVectorSet(
        (((0 * XMMatrixComp(nodeMatrix, 0, 0)) + (0 * XMMatrixComp(nodeMatrix, 3, 0))) + (0 * XMMatrixComp(nodeMatrix, 2, 0))) + (1 * XMMatrixComp(nodeMatrix, 1, 0)),
        (((0 * XMMatrixComp(nodeMatrix, 2, 1)) + (1 * XMMatrixComp(nodeMatrix, 1, 1))) + (0 * XMMatrixComp(nodeMatrix, 3, 1))) + (0 * XMMatrixComp(nodeMatrix, 0, 1)),
        (((0 * XMMatrixComp(nodeMatrix, 2, 2)) + (1 * XMMatrixComp(nodeMatrix, 1, 2))) + (0 * XMMatrixComp(nodeMatrix, 3, 2))) + (0 * XMMatrixComp(nodeMatrix, 0, 2)),
        (((0 * XMMatrixComp(nodeMatrix, 2, 3)) + (1 * XMMatrixComp(nodeMatrix, 1, 3))) + (0 * XMMatrixComp(nodeMatrix, 3, 3))) + (0 * XMMatrixComp(nodeMatrix, 0, 3)));

    outmat.r[2] = DirectX::XMVectorSet(
        (((0 * XMMatrixComp(nodeMatrix, 0, 0)) + (0 * XMMatrixComp(nodeMatrix, 3, 0))) + (1 * XMMatrixComp(nodeMatrix, 2, 0))) + (0 * XMMatrixComp(nodeMatrix, 1, 0)),
        (((0 * XMMatrixComp(nodeMatrix, 1, 1)) + (1 * XMMatrixComp(nodeMatrix, 2, 1))) + (0 * XMMatrixComp(nodeMatrix, 3, 1))) + (0 * XMMatrixComp(nodeMatrix, 0, 1)),
        (((0 * XMMatrixComp(nodeMatrix, 1, 2)) + (1 * XMMatrixComp(nodeMatrix, 2, 2))) + (0 * XMMatrixComp(nodeMatrix, 3, 2))) + (0 * XMMatrixComp(nodeMatrix, 0, 2)),
        (((0 * XMMatrixComp(nodeMatrix, 1, 3)) + (1 * XMMatrixComp(nodeMatrix, 2, 3))) + (0 * XMMatrixComp(nodeMatrix, 3, 3))) + (0 * XMMatrixComp(nodeMatrix, 0, 3)));

    outmat.r[3] = DirectX::XMVectorSet(
        (((0 * XMMatrixComp(nodeMatrix, 0, 0)) + (1 * XMMatrixComp(nodeMatrix, 3, 0))) + ((0 - m_Offset) * XMMatrixComp(nodeMatrix, 2, 0))) + (0 * XMMatrixComp(nodeMatrix, 1, 0)),
        (((0 * XMMatrixComp(nodeMatrix, 1, 1)) + ((0 - m_Offset) * XMMatrixComp(nodeMatrix, 2, 1))) + (1 * XMMatrixComp(nodeMatrix, 3, 1))) + (0 * XMMatrixComp(nodeMatrix, 0, 1)),
        (((0 * XMMatrixComp(nodeMatrix, 1, 2)) + ((0 - m_Offset) * XMMatrixComp(nodeMatrix, 2, 2))) + (1 * XMMatrixComp(nodeMatrix, 3, 2))) + (0 * XMMatrixComp(nodeMatrix, 0, 2)),
        (((0 * XMMatrixComp(nodeMatrix, 1, 3)) + ((0 - m_Offset) * XMMatrixComp(nodeMatrix, 2, 3))) + (1 * XMMatrixComp(nodeMatrix, 3, 3))) + (0 * XMMatrixComp(nodeMatrix, 0, 3)));
}

float Camera::GetOffset() const
{
    return m_Offset;
}

void Camera::SetOffset(const float offset)
{
    StoreProperty(10, &m_Offset, tNUMBER);
    m_Offset = offset;
}

float Camera::GetNearClip() const
{
    return m_NearClip;
}

void Camera::SetNearClip(const float nearclip)
{
    StoreProperty(12, &m_NearClip, tNUMBER);
    m_NearClip = nearclip;
}

float Camera::GetFarClip() const
{
    return m_FarClip;
}

void Camera::SetFarClip(const float farclip)
{
    StoreProperty(13, &m_FarClip, tNUMBER);
    m_FarClip = farclip;
}

float Camera::GetFov() const
{
    return m_Fov;
}

void Camera::SetFov(const float fov)
{
    StoreProperty(11, &m_Fov, tNUMBER);
    m_Fov = fov;
}

float Camera::GetDynlightCullRange() const
{
    return m_DynlightCullRange;
}

void Camera::SetDynlightCullRange(const float dynlightcullrange)
{
    m_DynlightCullRange = dynlightcullrange;
}

void Camera::GetCameraPos(Vector3f* pos)
{
    DirectX::XMMATRIX mat;
    GetMatrix(mat);

    *pos = { XMMatrixComp(mat, 3, 0), XMMatrixComp(mat, 3, 1), XMMatrixComp(mat, 3, 2) };
}

void Camera::Project(float* params)
{
    const Vector4f invec(params[3], params[4], params[5], 0.f);
    Vector2f outvec;

    Project_Impl(outvec, invec);

    *(Vector2f*)params = outvec;
}

void Camera::Project_Impl(Vector2f& projectedPos, const Vector4f& inpos) const
{
    //  @87DA10: transform by the current projection matrix (@41FBF0), perform
    //  the perspective divide and map NDC to the viewport (@41FD50 = viewport
    //  resolution, @41FD20 = back-buffer origin).
    if (inpos.z <= 0)
    {
        projectedPos = { -10000, -10000 };
        return;
    }

    float fov = m_Fov;
    float ratio = GfxInternal::RatioXY;

    if (g_GfxInternal && g_GfxInternal->m_RenderLayers && g_GfxInternal->m_RenderBufferTotal > 0)
    {
        const RenderLayer& layer = g_GfxInternal->m_RenderLayers[0];
        fov = layer.ProjectionMatrixParams.Fov;
        ratio = layer.ProjectionMatrixParams.XYRatio;
    }

    ScreenResolution viewport = { 640, 480 };
    ScreenResolution origin = { 0, 0 };
    if (g_GfxInternal)
    {
        viewport = g_GfxInternal->GetViewportResolution();
        g_GfxInternal->GetBackBufferResolution(origin, 0);
    }

    //  Same projection matrix as GfxInternal_Dx9::SetProjection (@44E580):
    //  the vertical FOV is scaled by 0.75 and the horizontal scale is derived
    //  from the viewport aspect ratio.
    const float fovRadians = 2.f * atanf(tanf(0.017453292f * fov * 0.5f) * 0.75f);
    const float cotHalfFov = cosf(fovRadians * 0.5f) / sinf(fovRadians * 0.5f);
    const float viewportAspect = viewport.y != 0 ? ((float)viewport.x / (float)viewport.y) : 1.f;
    const float aspect = GfxInternal::WideScreen ? 1.7777778f : (ratio != 0.f ? viewportAspect / ratio : viewportAspect);

    //  For the perspective matrix w' == inpos.z (m[3] = m[7] = m[15] = 0, m[11] = 1).
    const float invW = 1.f / inpos.z;
    const float ndcX = (inpos.x * (cotHalfFov / aspect)) * invW;
    const float ndcY = (inpos.y * cotHalfFov) * invW;

    projectedPos.x = ((ndcX + 1.f) * 0.5f * (float)viewport.x) + (float)origin.x;
    projectedPos.y = 0.f - ((((ndcY - 1.f) * 0.5f) * (float)viewport.y) + (float)origin.y);
}

void Camera::UpdateCameraMatrix()
{
    g_GfxInternal->SetBufferProjectionMatrixParams(m_Fov, GfxInternal::RatioXY, m_NearClip, m_FarClip, -1);
    g_GfxInternal->SetBufferProjectionMatrixParams(70.f, GfxInternal::RatioXY, 0.1f, 100.f, 21);
    g_GfxInternal->SetBufferProjectionMatrixParams(70.f, GfxInternal::RatioXY, 0.1f, 100.f, 22);
    g_GfxInternal->SetBufferProjectionMatrixParams(70.f, GfxInternal::RatioXY, 0.1f, 100.f, 27);

    DirectX::XMMATRIX sceneMatrix;
    GetMatrix(sceneMatrix);

    g_GfxInternal->SetBufferViewMatrixByIndex(sceneMatrix, -1);

    XMMatrixComp(sceneMatrix, 0, 3) = 0;
    XMMatrixComp(sceneMatrix, 1, 3) = 0;
    XMMatrixComp(sceneMatrix, 2, 3) = 0;
    XMMatrixComp(sceneMatrix, 3, 3) = 0;

    g_GfxInternal->SetBufferViewMatrixByIndex(DirectX::XMMatrixIdentity(), 27);
    g_GfxInternal->SetBufferViewMatrixByIndex(sceneMatrix, 21);
    g_GfxInternal->SetBufferViewMatrixByIndex(sceneMatrix, 22);

    DirectX::XMVECTOR rotationVector = DirectX::XMQuaternionRotationMatrix(sceneMatrix);

    ScreenResolution screenRes;
    g_GfxInternal->GetScreenResolution(screenRes);

#ifdef INCLUDE_FIXES
    const auto aspectRatio = (float)screenRes.x / (float)screenRes.y;    //  Properly set aspect ratio based on viewport width and height. This should properly scale any resolution.
#else
    const float aspectRatio = GfxInternal::IsWideScreen() ? 1.7777778f : 1.3333334f;
#endif

    const float clipATan = atanf(tanf(((m_Fov * 0.017453292f) * 0.5f) * 0.75f));
    const float nearClip = 2 * (clipATan * 57.295776f);

    const float clipFATan = atanf(tanf(((nearClip * 0.017453292f) * 0.5f) * aspectRatio));
    const float fov = 2 * (clipFATan * 57.295776f);

    GetMatrix(sceneMatrix);
    const DirectX::XMVECTOR rotationLengthVector = DirectX::XMVector4Length(rotationVector);
    const float rotInvNormalised = 1.f / XMVectorComp(rotationLengthVector, 0);

    XMVectorComp(rotationVector, 0) *= rotInvNormalised;
    XMVectorComp(rotationVector, 1) *= rotInvNormalised;
    XMVectorComp(rotationVector, 2) *= rotInvNormalised;
    XMVectorComp(rotationVector, 3) *= rotInvNormalised;

    const Vector4f cameraPos(XMMatrixComp(sceneMatrix, 3, 0), XMMatrixComp(sceneMatrix, 3, 1), XMMatrixComp(sceneMatrix, 3, 2), XMMatrixComp(sceneMatrix, 3, 3));

    m_CameraMatrix.SetupMatrix(cameraPos, *(Orientation*)&rotationVector, fov, nearClip, m_FarClip);
}

void Camera::Register()
{
    tCamera = new EntityType("Camera");
    tCamera->InheritFrom(tNode);
    tCamera->SetCreator((CREATOR)Create);

    tCamera->RegisterProperty(tNUMBER, "offset", (EntityGetterFunction)&GetOffset, 0, 0, 0, (EntitySetterFunction)&SetOffset, 0, 0, 0, nullptr, 0, 0, 10);
    tCamera->RegisterProperty(tNUMBER, "nearclip", (EntityGetterFunction)&GetNearClip, 0, 0, 0, (EntitySetterFunction)&SetNearClip, 0, 0, 0, "control=slider|min=0.1|max=1.0", 0, 0, 12);
    tCamera->RegisterProperty(tNUMBER, "farclip", (EntityGetterFunction)&GetFarClip, 0, 0, 0, (EntitySetterFunction)&SetFarClip, 0, 0, 0, "control=slider|min=100|max=1000", 0, 0, 13);
    tCamera->RegisterProperty(tNUMBER, "fov", (EntityGetterFunction)&GetFov, 0, 0, 0, (EntitySetterFunction)&SetFov, 0, 0, 0, "control=slider|min=20|max=170", 0, 0, 11);
    tCamera->RegisterProperty(tNUMBER, "dynlightcullrange", (EntityGetterFunction)&GetDynlightCullRange, 0, 0, 0, (EntitySetterFunction)&SetDynlightCullRange, 0, 0, 0, "control=slider|min=20|max=1000", 0, 0, -1);

    tCamera->RegisterScript("getcamerapos:vector", (EntityFunctionMember)&GetCameraPos, 0, 0, 0, nullptr, nullptr);
    tCamera->RegisterScript("project(vector):vector", (EntityFunctionMember)&Project, 0, 0, 0, nullptr, nullptr);

    tCamera->PropagateProperties();
}

Camera* Camera::Create(AllocatorIndex)
{
    return new Camera();
}

CameraMatrix::CameraMatrix()
{
    MESSAGE_CLASS_CREATED(CameraMatrix);

    SetupMatrix(BuiltinType::ZeroVector, BuiltinType::Orient, 70.f, 50.f, 1000.f);
}

void CameraMatrix::SetupMatrix(const Vector4f& pos, const Orientation& orient, const float fov, const float nearclip, const float farclip)
{
    //  @406E60: builds the five frustum planes in m_Vec[0..4] and stores the
    //  camera position in m_Vec[5]. Each plane normal is a view direction
    //  rotated by the inverse orientation; the plane distance is -dot(n, pos).
    m_Vec[5] = pos;

    const DirectX::XMVECTOR invOrient = DirectX::XMQuaternionConjugate(
        DirectX::XMVector4Normalize(DirectX::XMVectorSet(orient.w, orient.x, orient.y, orient.z)));

    const float fovHalf = fov * 0.0087266462f;
    const float nearHalf = nearclip * 0.0087266462f;

    const auto makePlane = [&](const float dirX, const float dirY, const float dirZ, const float distanceOffset)
    {
        const DirectX::XMVECTOR normal = DirectX::XMVector3Rotate(DirectX::XMVectorSet(dirX, dirY, dirZ, 0.f), invOrient);

        Vector4f plane;
        plane.x = DirectX::XMVectorGetX(normal);
        plane.y = DirectX::XMVectorGetY(normal);
        plane.z = DirectX::XMVectorGetZ(normal);
        plane.a = -((plane.x * pos.x) + (plane.y * pos.y) + (plane.z * pos.z)) + distanceOffset;
        return plane;
    };

    m_Vec[0] = makePlane(-cosf(fovHalf), 0.f, -sinf(fovHalf), 0.f);
    m_Vec[1] = makePlane(cosf(fovHalf), 0.f, -sinf(fovHalf), 0.f);
    m_Vec[2] = makePlane(0.f, cosf(nearHalf), -sinf(nearHalf), 0.f);
    m_Vec[3] = makePlane(0.f, -cosf(nearHalf), -sinf(nearHalf), 0.f);
    m_Vec[4] = makePlane(0.f, 0.f, 1.f, -farclip);
}

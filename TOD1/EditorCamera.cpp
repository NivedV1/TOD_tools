#include "EditorCamera.h"
#include "FrameBuffer.h"
#include "BuiltinType.h"
#include "NumberType.h"
#include "DataType.h"
#include "InputGameController.h"
#include "Scene.h"

EntityType* tEditorCamera;

void EditorCamera::AddToFov(const float val)
{
    m_Fov += val;
}

EditorCamera::EditorCamera()
{
    MESSAGE_CLASS_CREATED(EditorCamera);

    m_Orient_1 = BuiltinType::Orient;
    m_Orient_2 = BuiltinType::Orient;

    field_D4 = 0;
    field_D5 = 0;
    field_D8 = 10.f;
    field_DC = 50.f;
    m_HasParentNode = false;

    StoreProperty(10, &m_Offset, tNUMBER);
    m_Offset = 50.f;

    m_Order = 1000;
    if (m_Parent)
    {
        SetChildrenPositionToSame();
        SetParent(m_Parent);
    }

    field_108 = 0;
    m_FrameBuffer = nullptr;
    m_GamepadIndex = -1;
}

EditorCamera::~EditorCamera()
{
    MESSAGE_CLASS_DESTROYED(EditorCamera);

    delete m_FrameBuffer;
}

EditorCamera* EditorCamera::Create(AllocatorIndex)
{
    return new EditorCamera;
}

void EditorCamera::Register()
{
    tEditorCamera = new EntityType("EditorCamera");
    tEditorCamera->InheritFrom(tCamera);
    tEditorCamera->SetCreator((CREATOR)Create);

    tEditorCamera->PropagateProperties();
}

void EditorCamera::Update()
{
    Camera::Update();

    int* const savedRewindPtr1 = Scene::RewindBuffer1DataPtr;
    int* const savedRewindPtr2 = Scene::RewindBuffer2DataPtr;
    Scene::RewindBuffer1DataPtr = nullptr;
    Scene::RewindBuffer2DataPtr = nullptr;

    int padIndex = m_GamepadIndex;
    if (Scene::SceneInstance &&
        (Scene::SceneInstance->m_PlayMode == Scene::MODE_STOP || !Scene::SceneInstance->m_GameCamera))
        padIndex = -1;

    Input::Gamepad* pad = padIndex >= 0 && Input::Gamepad::IsControllerPresent(padIndex) ?
        Input::Gamepad::GetGameControllerByIndex(padIndex) : nullptr;

    if (!pad)
    {
        Scene::RewindBuffer1DataPtr = savedRewindPtr1;
        Scene::RewindBuffer2DataPtr = savedRewindPtr2;
        return;
    }

    if (field_D4 != 1)
    {
        StoreProperty(10, &m_Offset, tNUMBER);
        m_Offset = 0.f;
        MoveLocal_Impl(Vector4f(Vector3f(0.f, 0.f, -field_DC)));
    }
    field_D4 = 1;

    float moveSpeed = 1.f;
    float rotateSpeed = 1.f;
    if (pad->IsButtonPressed(8))
        moveSpeed = 5.f;
    else if (pad->IsButtonPressed(9))
        rotateSpeed = 0.2f;

    const float elapsed = field_D8 * Scene::RealTimePassed;

    Vector4f axisPos;
    pad->GetAxisPosition(&axisPos, 0);
    if (axisPos.x > 0.3f || axisPos.x < -0.3f)
        MoveLocal_Impl(Vector4f(Vector3f(0.f, 0.f, axisPos.x * elapsed * moveSpeed * -2.f)));

    pad->GetAxisPosition(&axisPos, 1);
    if (axisPos.x > 0.3f || axisPos.x < -0.3f)
        MoveLocal_Impl(Vector4f(Vector3f(axisPos.x * elapsed * moveSpeed * 2.f, 0.f, 0.f)));

    if (pad->IsButtonPressed(10))
        MoveLocal_Impl(Vector4f(Vector3f(0.f, elapsed * moveSpeed, 0.f)));
    if (pad->IsButtonPressed(11))
        MoveLocal_Impl(Vector4f(Vector3f(0.f, -elapsed * moveSpeed, 0.f)));

    if (pad->IsButtonPressed(4))
        AddToFov(-elapsed * moveSpeed);
    if (pad->IsButtonPressed(6))
        AddToFov(elapsed * moveSpeed);
    if (pad->IsButtonPressed(7))
        RotateLocalZ(elapsed * rotateSpeed * 0.2f);
    if (pad->IsButtonPressed(5))
        RotateLocalZ(-elapsed * rotateSpeed * 0.2f);

    pad->GetAxisPosition(&axisPos, 1);
    if (axisPos.y > 0.3f || axisPos.y < -0.3f)
        RotateLocalX(axisPos.y * elapsed * rotateSpeed * -0.2f);
    if (axisPos.x > 0.3f || axisPos.x < -0.3f)
        RotateLocalY(axisPos.x * elapsed * rotateSpeed * 0.2f);

    Orientation orient;
    GetOrient(orient);
    const float length = sqrtf(orient.w * orient.w + orient.x * orient.x + orient.y * orient.y + orient.z * orient.z);
    if (length > 0.f)
    {
        orient.w /= length;
        orient.x /= length;
        orient.y /= length;
        orient.z /= length;
        SetOrient(orient);
    }

    Scene::RewindBuffer1DataPtr = savedRewindPtr1;
    Scene::RewindBuffer2DataPtr = savedRewindPtr2;
}
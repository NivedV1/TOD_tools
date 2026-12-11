#include "Navigator.h"
#include "ScriptDatabase.h"
#include "TruthType.h"
#include "NumberType.h"
#include "VectorType.h"
#include "IntegerType.h"
#include "BuiltinType.h"
#include "Scene.h"
#include "CollisionProbe.h"
#include "WayPoint.h"
#include "TrackPoint.h"
#include "SignPost.h"
#include <algorithm>
#include <cmath>

EntityType* tNavigator;
DataType* Navigator::VectorList;

int Navigator::TurnCommand = -1;
int Navigator::StopTurningCommand = -1;
int Navigator::StopCommand = -1;
int Navigator::StopMovingCommand = -1;
int Navigator::StopTurningACommand = -1;

Navigator::Navigator() : Node(NODE_MASK_EMPTY)
{
    MESSAGE_CLASS_CREATED(Navigator);

    m_f70 = 0.60000002f;
    m_ProbeLineThickness = 0.5f;
    m_PathFraction = 0.0f;
    m_MoveCtrl = 0;
    m_MoveCtrlCommand = GetCommandByName("command_run");
    m_Flags.Active = false;
    m_Flags.Looping = false;
    m_ObstacleFound = 0;
    m_NextObstacleCheckTime = 0;
    m_MaxLookAhead = 4.0f;
    m_LastMaxLookAhead = 4.0f;
    m_ObstacleCheckInterval = 500;
    m_PathFinishedEvent = -1;
}

Navigator::~Navigator()
{
    MESSAGE_CLASS_DESTROYED(Navigator);
}

void Navigator::Update()
{
    if (!m_Flags.Active)
        return;

    DirectX::XMMATRIX mat;
    UpdateTarget(m_MaxLookAhead);
    m_Parent->GetWorldMatrix(mat);

    const Vector3f distanceVec(XMMatrixComp(mat, 3, 2) - m_TargetPoint.z, 0, XMMatrixComp(mat, 3, 0) - m_TargetPoint.x);
    if (!m_Flags.Looping)
    {
        if (m_MaxLookAhead >= distanceVec.Magnitude() && m_PathPoint + 1 >= m_PathList.size())
        {
            const bool activeFlag = m_Flags.Active;
            StoreProperty(11, &activeFlag, tTRUTH);
            m_Flags.Active = false;

            if (m_PathFinishedEvent >= 0)
            {
                TriggerGlobalScript(m_PathFinishedEvent, nullptr);
                return;
            }

            if (m_MoveCtrl)
                TriggerGlobalScript(StopMovingCommand, nullptr);
            return;
        }
    }

    const Vector4f& obstaclePos = CheckObstacle(m_TargetPoint);
    if (distanceVec.Magnitude() > 0.5f && !ShouldTurn(obstaclePos))
    {
        if (m_MoveCtrl)
            TriggerGlobalScript(StopMovingCommand, nullptr);
        return;
    }

    if (m_MoveCtrl)
        TriggerGlobalScript(m_MoveCtrlCommand, nullptr);
}

bool Navigator::UpdateTarget(const float maxLookAhead)
{
    UNREFERENCED_PARAMETER(maxLookAhead);

    DirectX::XMMATRIX mat;
    m_Parent->GetWorldMatrix(mat);

    if (m_TargetPoint.x == XMMatrixComp(mat, 3, 0) &&
        m_TargetPoint.y == XMMatrixComp(mat, 3, 1) &&
        m_TargetPoint.z == XMMatrixComp(mat, 3, 2))
        return false;

    const Vector3f targetDistanceVec(m_TargetPoint.x - XMMatrixComp(mat, 3, 0), 0, m_TargetPoint.z - XMMatrixComp(mat, 3, 3));
    if (targetDistanceVec.Magnitude() > 3.5f)
        return false;

    StoreProperty(15, &m_TargetPoint, tVECTOR);
    m_TargetPoint = m_NextTargetPoint;
    StoreProperty(16, &m_NextTargetPoint, tVECTOR);
    GetNextTarget(m_NextTargetPoint);

    return true;
}

void Navigator::GetNextTarget(Vector4f& position)
{
    position = m_TargetPoint;

    if (!m_Flags.Looping && (int)m_PathPoint + 1 >= (int)m_PathList.size())
        return;

    const Vector4f& currentPoint = m_PathList[m_PathPoint];
    const Vector4f& nextPoint = ((int)m_PathPoint + 1 < (int)m_PathList.size()) ? m_PathList[m_PathPoint + 1] : m_PathList[0];

    const Vector3f direction(nextPoint.x - currentPoint.x, nextPoint.y - currentPoint.y, nextPoint.z - currentPoint.z);
    const float limit = (Scene::TimePassed * 10.f < 0.1f) ? Scene::TimePassed * 10.f : 0.1f;
    const float newFraction = ((limit / direction.Magnitude()) * 6.f) + m_PathFraction;

    StoreProperty(20, &newFraction, tNUMBER);
    m_PathFraction = newFraction;

    if (m_PathFraction >= 1.f)
    {
        const float zero = 0.f;
        StoreProperty(20, &zero, tNUMBER);
        m_PathFraction = 0.f;

        StoreProperty(19, &m_PathPoint, tINTEGER);
        ++m_PathPoint;

        if (m_Flags.Looping && (int)m_PathPoint >= (int)m_PathList.size())
        {
            StoreProperty(19, &m_PathPoint, tINTEGER);
            m_PathPoint = 0;
        }
    }

    const Vector4f& point = m_PathList[m_PathPoint];
    const Vector4f& next = ((int)m_PathPoint + 1 < (int)m_PathList.size()) ? m_PathList[m_PathPoint + 1] : m_PathList[0];
    const float fraction = m_PathFraction;
    const float inverseFraction = 1.f - fraction;

    position = Vector4f(
        next.x * fraction + point.x * inverseFraction,
        next.y * fraction + point.y * inverseFraction,
        next.z * fraction + point.z * inverseFraction,
        next.a);
}

Vector4f Navigator::CheckObstacle(const Vector4f& position)
{
    DirectX::XMMATRIX mat;
    m_Parent->m_Parent->GetWorldMatrix(mat);

    const Vector4f positionVec(XMMatrixComp(mat, 3, 0), XMMatrixComp(mat, 3, 1), XMMatrixComp(mat, 3, 2), XMMatrixComp(mat, 3, 3));
    const float positionDistanceVecMag = Vector3f(position.x - positionVec.x, position.y - positionVec.y, position.z - positionVec.z).Magnitude();
    if (positionDistanceVecMag < BuiltinType::Epsilon)
        return position;

    if (Scene::NextUpdateTime >= m_NextObstacleCheckTime)
    {
        CollisionProbe* sharedProbe = Scene::SceneInstance->m_SharedProbe;
        sharedProbe->Reset_Impl();
        int arg = 33;
        sharedProbe->SetCollisionMask(&arg);
        sharedProbe->SetAngle(-1.f);
        arg = 0;
        sharedProbe->SetLineMode(&arg);
        sharedProbe->SetRadius(positionDistanceVecMag * 0.5f);
        arg = (int)m_ProbeLineThickness;
        sharedProbe->SetLineThickness(&arg);

        Node* grandParent = m_Parent->m_Parent;
        EntityType* grandParentScript = grandParent->m_ScriptEntity;
        if (grandParent && grandParentScript)
        {
            while (tNode != grandParentScript)
            {
                grandParentScript = grandParentScript->Parent;
                if (!grandParentScript)
                {
                    grandParent = nullptr;
                    break;
                }
            }
        }

        arg = (int)grandParent;
        sharedProbe->IgnoreNode(&arg);
        sharedProbe->SetDynamicMask(1);
        sharedProbe->Update_Impl(false, BuiltinType::ZeroVector, BuiltinType::ZeroVector);

        if (positionVec == position || !sharedProbe->GetClosestNode_Impl(-1, positionVec, position))
        {
            StoreProperty(23, &m_ObstacleFound, tTRUTH);
            m_ObstacleFound = false;
        }
        else
        {
            Vector4f obstacleNormal;
            sharedProbe->GetClosestNormal(obstacleNormal);

            SetObstacleFound(true);
            SetObstacleNormal(obstacleNormal);
            StoreProperty(25, &m_ObstacleDist, tNUMBER);
            m_ObstacleDist = sharedProbe->GetMinDistance();
        }

        StoreProperty(22, &m_NextObstacleCheckTime, tINTEGER);
        m_NextObstacleCheckTime = Scene::NextUpdateTime + m_ObstacleCheckInterval;
    }

    Vector4f result = position;

    if (m_ObstacleFound)
    {
        const float obstacleRange = m_f70 + positionDistanceVecMag;
        const float directionX = (position.x - positionVec.x) / positionDistanceVecMag;
        const float directionY = (position.y - positionVec.y) / positionDistanceVecMag;
        const float directionZ = (position.z - positionVec.z) / positionDistanceVecMag;
        const float tangentX = m_ObstacleNormal.z;
        const float tangentZ = -m_ObstacleNormal.x;

        if (m_ObstacleDist > obstacleRange)
        {
            result = Vector4f(
                positionVec.x + directionX,
                positionVec.y + directionY,
                positionVec.z + directionZ,
                positionVec.a);
        }
        else if (m_ObstacleDist < 0.f)
        {
            result = Vector4f(
                positionVec.x + tangentX,
                positionVec.y,
                positionVec.z + tangentZ,
                positionVec.a);
        }
        else
        {
            const float blend = (m_ObstacleDist + m_f70) / obstacleRange;
            const float inverseBlend = 1.f - blend;

            result = Vector4f(
                positionVec.x + directionX * blend + tangentX * inverseBlend,
                positionVec.y + directionY * blend,
                positionVec.z + directionZ * blend + tangentZ * inverseBlend,
                positionVec.a);
        }
    }

    return result;
}

bool Navigator::ShouldTurn(const Vector4f& position) const
{
    DirectX::XMMATRIX mat;
    Vector4f localDir;

    m_Parent->GetWorldMatrix(mat);
    m_Parent->GetLocalSpaceDirection(localDir, BuiltinType::InVector);

    const float deltaX = position.x - XMMatrixComp(mat, 3, 0);
    const float deltaZ = position.z - XMMatrixComp(mat, 3, 2);

    if ((deltaX * deltaX) + (deltaZ * deltaZ) < 0.01f)
        return true;

    const float localDirMagnitude = sqrtf((localDir.x * localDir.x) + (localDir.z * localDir.z));
    const float localDirX = localDir.x / localDirMagnitude;
    const float localDirZ = localDir.z / localDirMagnitude;

    const float deltaMagnitude = sqrtf((deltaX * deltaX) + (deltaZ * deltaZ));
    const float deltaDirX = deltaX / deltaMagnitude;
    const float deltaDirZ = deltaZ / deltaMagnitude;

    float dot = (deltaDirX * localDirX) + (deltaDirZ * localDirZ);
    if (dot > 1.f)
        dot = 1.f;
    else if (dot < -1.f)
        dot = -1.f;

    float angle = acosf(dot);
    if (((deltaX * localDirZ) - (deltaZ * deltaDirZ)) < 0.f)
        angle = -angle;

    const float radiansToDegrees = 57.295776f;
    angle *= radiansToDegrees;

    if (angle < -0.5f || angle > 0.5f)
    {
        if (m_MoveCtrl)
        {
            angle *= -2.5f;
            m_MoveCtrl->TriggerGlobalScript(TurnCommand, &angle);
        }
    }
    else if (m_MoveCtrl)
    {
        m_MoveCtrl->TriggerGlobalScript(StopTurningCommand, nullptr);
    }

    return true;
}

bool Navigator::IsPointOccluded(const Vector4f& pos1, const Vector4f& pos2) const
{
    const Vector4f distanceVec = pos2 - pos1;
    const Vector4f probePos(
        pos1.x + ( distanceVec.x * 0.5f),
        pos1.y + ( distanceVec.y * 0.5f ),
        pos1.z + ( distanceVec.z * 0.5f ),
        pos1.a
    );
    CollisionProbe* probe = Scene::SceneInstance->m_SharedProbe;
    int arg = 0;

    probe->Reset_Impl();
    probe->SetFlags(0xFFF);
    probe->SetPos(probePos);
    probe->SetAngle(-1.f);
    probe->SetLineMode(&arg);
    probe->SetRadius(distanceVec.Magnitude() * 0.5f);
    arg = (int)m_ProbeLineThickness;
    probe->SetLineThickness(&arg);
    probe->SetDynamicMask(2);
    probe->Update_Impl(false, BuiltinType::ZeroVector, BuiltinType::ZeroVector);
    arg = 33;
    probe->SetCollisionMask(&arg);

    return probe->IsLineColliding_Impl(-1, pos1, pos2);
}

Node* Navigator::GetMoveCtrl() const
{
    return m_MoveCtrl;
}

void Navigator::SetMoveCtrl(int* args)
{
    StoreProperty(10, &m_MoveCtrl, tEntity);
    m_MoveCtrl = (Node*)args[0];
}

const bool Navigator::IsActive() const
{
    return m_Flags.Active;
}

void Navigator::SetIsActive(const bool active)
{
    const bool currentActiveStatus = m_Flags.Active;
    StoreProperty(11, &currentActiveStatus, tTRUTH);

    m_Flags.Active = active;

    if (currentActiveStatus == active)
    {
        StoreProperty(22, &m_NextObstacleCheckTime, tINTEGER);
        m_NextObstacleCheckTime = 0;
    }
    else
    {
        if (m_MoveCtrl)
        {
            m_MoveCtrl->TriggerGlobalScript(StopCommand, nullptr);
            m_MoveCtrl->TriggerGlobalScript(StopTurningACommand, nullptr);
        }
    }
}

const float Navigator::GetMaxLookAhead() const
{
    return m_MaxLookAhead;
}

void Navigator::SetMaxLookAhead(const float lookahead)
{
    StoreProperty(12, &m_MaxLookAhead, tNUMBER);
    m_MaxLookAhead = lookahead;
    m_LastMaxLookAhead = lookahead;
}

const int Navigator::GetMoveCtrlCommand() const
{
    return m_MoveCtrlCommand;
}

void Navigator::SetMoveCtrlCommand(const int command)
{
    StoreProperty(13, &m_MoveCtrlCommand, tINTEGER);
    m_MoveCtrlCommand = command;
}

const float Navigator::GetObstacleCheckInterval() const
{
    return m_ObstacleCheckInterval * 0.001f;
}

void Navigator::SetObstacleCheckInterval(const float interval)
{
    StoreProperty(14, &m_ObstacleCheckInterval, tINTEGER);
    m_ObstacleCheckInterval = (int)(interval * 1000.f);
}

void Navigator::GetTargetPoint(Vector4f& outPoint) const
{
    outPoint = m_TargetPoint;
}

void Navigator::SetTargetPoint(const Vector4f& point)
{
    StoreProperty(22, &m_NextObstacleCheckTime, tINTEGER);
    m_NextObstacleCheckTime = 0;

    StoreProperty(15, &m_TargetPoint, tVECTOR);
    m_TargetPoint = point;

    StoreProperty(16, &m_NextTargetPoint, tVECTOR);
    m_NextTargetPoint = point;
}

void Navigator::GetNextTargetPoint(Vector4f& outPoint) const
{
    outPoint = m_NextTargetPoint;
}

void Navigator::SetNextTargetPoint(const Vector4f& point)
{
    StoreProperty(16, &m_NextTargetPoint, tVECTOR);
    m_NextTargetPoint = point;
}

const bool Navigator::IsLooping() const
{
    return m_Flags.Looping;
}

void Navigator::SetIsLooping(const bool looping)
{
    const bool currentLoopingStatus = m_Flags.Looping;
    StoreProperty(17, &currentLoopingStatus, tTRUTH);

    m_Flags.Looping = looping;
}

//  Purpose: refreshes m_Path2List from m_PathList and returns it for the
//  script property "path2" (native @91E470). Native copies element-wise
//  xyz only (12-byte elements, w dropped; size field counts floats:
//  3*count) — the port keeps Vector4f (w preserved). Representation
//  difference only; port consumers read m_Path2List as Vector4f
//  throughout, so the straight copy is self-consistent here.
void* Navigator::GetPath2()
{
    if (m_PathList.size() > m_Path2List.size())
        m_Path2List.resize(m_PathList.size());

    for (unsigned int i = 0; i < m_PathList.size(); ++i)
        m_Path2List[i] = m_PathList[i];

    return (void*)&m_Path2List;
}

void Navigator::SetPath2(void* path2List)
{
    if ( ((m_ScriptSlots[2] & 4) == 0) && ((m_PropertiesSlots[2] & 4) == 0) )
    {
        const void* currentPath2List = GetPath2();
        StoreProperty(18, &currentPath2List, VectorList);
    }

    std::vector<Vector4f>& path2ListType = *((std::vector<Vector4f>*)path2List);

    //  Verified against native @91E570 (2026-12-11 disasm): the resize
    //  target is the vector at this+0x88 = m_PathList (NOT m_Path2List —
    //  Path2 is the script-facing name; GetPath2 @91E470 derives
    //  m_Path2List from m_PathList). Native count = argBytes/12
    //  (0x55555556 multiply) for its 12-byte elements and the copy
    //  converts with cvtsi2ss (script-side int marshalling); the port's
    //  caller already supplies vector<Vector4f>, so element copy is the
    //  faithful equivalent here.
    m_PathList.resize(path2ListType.size());
    for (unsigned int i = 0; i < path2ListType.size(); ++i)
        m_PathList[i] = path2ListType[i];
}

const int Navigator::GetPathPoint() const
{
    return m_PathPoint;
}

void Navigator::SetPathPoint(const int pathPoint)
{
    StoreProperty(19, &m_PathPoint, tINTEGER);
    m_PathPoint = pathPoint;
}

const float Navigator::GetPathFraction() const
{
    return m_PathFraction;
}

void Navigator::SetPathFraction(const float pathFraction)
{
    StoreProperty(20, &m_PathFraction, tNUMBER);
    m_PathFraction = pathFraction;
}

const int Navigator::GetPathFinishedEvent() const
{
    return m_PathFinishedEvent;
}

void Navigator::SetPathFinishedEvent(const int nevent)
{
    StoreProperty(21, &m_PathFinishedEvent, tINTEGER);
    m_PathFinishedEvent = nevent;
}

const int Navigator::GetNextObstacleCheckTime() const
{
    return m_NextObstacleCheckTime;
}

void Navigator::SetNextObstacleCheckTime(const int time)
{
    StoreProperty(22, &m_NextObstacleCheckTime, tINTEGER);
    m_NextObstacleCheckTime = time;
}

const bool Navigator::IsObstacleFound() const
{
    return m_ObstacleFound;
}

void Navigator::SetObstacleFound(const bool found)
{
    StoreProperty(23, &m_ObstacleFound, tTRUTH);
    m_ObstacleFound = found;
}

void Navigator::GetObstacleNormal(Vector4f& outNormal) const
{
    outNormal = m_ObstacleNormal;
}

void Navigator::SetObstacleNormal(const Vector4f& normal)
{
    StoreProperty(24, &m_ObstacleNormal, tVECTOR);
    m_ObstacleNormal = normal;
}

const float Navigator::GetObstacleDist() const
{
    return m_ObstacleDist;
}

void Navigator::SetObstacleDist(const float dist)
{
    StoreProperty(25, &m_ObstacleDist, tNUMBER);
    m_ObstacleDist = dist;
}

void Navigator::GoToPoint(int* args)
{
    const Vector4f point((float)args[0], (float)args[1], (float)args[2], 0.f);
    const int finevent = args[3];

    GoToPoint_Impl(point, finevent);
}

void Navigator::AddPointToPath(int* args)
{
    const Vector4f point((float)args[0], (float)args[1], (float)args[2], 0);
    AddPointToPath_Impl(point);
}

void Navigator::SetWayPointPath(int* args)
{
    SetWayPointPath_Impl((Node*)args[0], args[1] != false, args[2] != false, args[3]);
}

void Navigator::PathFind(int* args)
{
    const Vector4f point((float)args[1], (float)args[2], (float)args[3], 0);
    const int finishedEvent = args[4];

    args[0] = PathFind_Impl(point, finishedEvent);
}

void Navigator::FindNearestSignPost(int* args)
{
    const Vector4f pos((float)args[1], (float)args[2], (float)args[3], 0);
    const float radius = (float)args[4];

    args[0] = (int)FindNearestSignPost_Impl(pos, radius);
}

void Navigator::Register()
{
    tNavigator = new EntityType("Navigator");
    tNavigator->InheritFrom(tNode);
    tNavigator->SetCreator((CREATOR)Create);

    tNavigator->RegisterProperty(tEntity, "movectrl", (EntityGetterFunction)&GetMoveCtrl, (EntitySetterFunction)&SetMoveCtrl, nullptr, 10);
    tNavigator->RegisterProperty(tTRUTH, "active", (EntityGetterFunction)&IsActive, (EntitySetterFunction)&SetIsActive, nullptr, 11);
    tNavigator->RegisterProperty(tNUMBER, "maxlookahead", (EntityGetterFunction)&GetMaxLookAhead, (EntitySetterFunction)&SetMaxLookAhead, "control=slider|min=0|max=25", 12);
    tNavigator->RegisterProperty(tINTEGER, "movectrlcommand", (EntityGetterFunction)&GetMoveCtrlCommand, (EntitySetterFunction)&SetMoveCtrlCommand, nullptr, 13);
    tNavigator->RegisterProperty(tNUMBER, "obstaclecheckinterval", (EntityGetterFunction)&GetObstacleCheckInterval, (EntitySetterFunction)&SetObstacleCheckInterval, "control=slider|min=0.1|max=2|step=0.1", 14);
    tNavigator->RegisterProperty(tVECTOR, "TargetPoint", (EntityGetterFunction)&GetTargetPoint, (EntitySetterFunction)&SetTargetPoint, nullptr, 15);
    tNavigator->RegisterProperty(tVECTOR, "NextTargetPoint", (EntityGetterFunction)&GetNextTargetPoint, (EntitySetterFunction)&SetNextTargetPoint, nullptr, 16);
    tNavigator->RegisterProperty(tTRUTH, "looping", (EntityGetterFunction)&IsLooping, (EntitySetterFunction)&SetIsLooping, nullptr, 17);
    VectorList = DataType::LoadScript("list(vector)");
    tNavigator->RegisterProperty(VectorList, "Path2", (EntityGetterFunction)&GetPath2, (EntitySetterFunction)&SetPath2, nullptr, 18);
    tNavigator->RegisterProperty(tINTEGER, "PathPoint", (EntityGetterFunction)&GetPathPoint, (EntitySetterFunction)&SetPathPoint, nullptr, 19);
    tNavigator->RegisterProperty(tNUMBER, "PathFraction", (EntityGetterFunction)&GetPathFraction, (EntitySetterFunction)&SetPathFraction, nullptr, 20);
    tNavigator->RegisterProperty(tINTEGER, "PathFinishedEvent", (EntityGetterFunction)&GetPathFinishedEvent, (EntitySetterFunction)&SetPathFinishedEvent, nullptr, 21);
    tNavigator->RegisterProperty(tINTEGER, "NextObstacleCheckTime", (EntityGetterFunction)&GetNextObstacleCheckTime, (EntitySetterFunction)&SetNextObstacleCheckTime, nullptr, 22);
    tNavigator->RegisterProperty(tTRUTH, "ObstacleFound", (EntityGetterFunction)&IsObstacleFound, (EntitySetterFunction)&SetObstacleFound, nullptr, 23);
    tNavigator->RegisterProperty(tVECTOR, "ObstacleNormal", (EntityGetterFunction)&GetObstacleNormal, (EntitySetterFunction)&SetObstacleNormal, nullptr, 24);
    tNavigator->RegisterProperty(tNUMBER, "ObstacleDist", (EntityGetterFunction)&GetObstacleDist, (EntitySetterFunction)&SetObstacleDist, nullptr, 25);

    tNavigator->RegisterScript("gotopoint(vector,integer)", (EntityFunctionMember)&GoToPoint);
    tNavigator->RegisterScript("addpointtopath(vector)", (EntityFunctionMember)&AddPointToPath);
    tNavigator->RegisterScript("setwaypointpath(entity,truth,truth,integer)", (EntityFunctionMember)&SetWayPointPath);
    tNavigator->RegisterScript("pathfind(vector,integer):truth", (EntityFunctionMember)&PathFind);
    tNavigator->RegisterScript("findnearestsignpost(vector,number):entity", (EntityFunctionMember)&FindNearestSignPost);

    TurnCommand = GetCommand("command_turn(number)", true);
    StopTurningCommand = GetCommand("command_stop_turning", true);
    GetCommand("command_run", true);
    StopCommand = GetCommand("command_stop", true);
    StopMovingCommand = GetCommand("command_stop_moving", true);
    StopTurningCommand = GetCommand("command_stop_turning", true);

    tNavigator->PropagateProperties();
}

Navigator* Navigator::Create(AllocatorIndex)
{
    return new Navigator;
}

void Navigator::StoreAndClearProperties()
{
    if (((m_ScriptSlots[2] & 4) == 0) && ((m_PropertiesSlots[2] & 4) == 0))
    {
        const void* currentPath2 = GetPath2();
        StoreProperty(18, &currentPath2, VectorList);
    }

    m_PathList.clear();

    const bool currentLoopingStatus = m_Flags.Looping;
    StoreProperty(17, &currentLoopingStatus, tTRUTH);
    m_Flags.Looping = false;

    StoreProperty(19, &m_PathPoint, tINTEGER);
    m_PathPoint = 0;

    const int currentPathFraction = 0;
    StoreProperty(20, &currentPathFraction, tNUMBER);
    m_PathFraction = 0.f;

    StoreProperty(21, &m_PathFinishedEvent, tINTEGER);
    m_PathFinishedEvent = -1;
}

void Navigator::GoToPoint_Impl(const Vector4f& point, const int finishedEvent)
{
    StoreProperty(22, &m_NextObstacleCheckTime, tINTEGER);
    m_NextObstacleCheckTime = 0;

    StoreAndClearProperties();

    DirectX::XMMATRIX mat;
    GetWorldMatrix(mat);

    const Vector4f& currentPosition = *(Vector4f*)(&XMMatrixComp(mat, 3, 0));
    const Vector4f targetPositionRelative(point.x, point.y + (m_ProbeLineThickness + m_f70), point.z, point.a);
    AddPointToPathList(currentPosition);
    AddPointToPathList(targetPositionRelative);

    StoreProperty(21, &m_PathFinishedEvent, tINTEGER);
    m_PathFinishedEvent = finishedEvent;
}

void Navigator::AddPointToPath_Impl(const Vector4f& point)
{
    const Vector4f pointAdjusted(point.x, point.y + (m_ProbeLineThickness + m_f70), point.z, point.a);
    AddPointToPathList(pointAdjusted);
}

void Navigator::AddPointToPathList(const Vector4f& point)
{
    if (!m_PathList.size())
        SetTargetPoint(point);

    if (((m_ScriptSlots[2] & 4) == 0) && ((m_PropertiesSlots[2] & 4) == 0))
    {
        const void* currentPath2 = GetPath2();
        StoreProperty(18, &currentPath2, VectorList);
    }

    m_PathList.push_back(point);
}

void Navigator::SetWayPointPath_Impl(Node* waypoint, const bool looping, const bool a3, const int finishedEvent)
{
    StoreProperty(22, &m_NextObstacleCheckTime, tINTEGER);
    m_NextObstacleCheckTime = 0;

    std::vector<Vector4f> childrenPosition;
    childrenPosition.reserve(100);

    for (Node* child = waypoint->m_FirstChild; child; child = child->m_NextSibling)
    {
        if (!child->m_ScriptEntity)
            continue;

        //  @91EB40: collect world positions of all WayPoint children.
        EntityType* scriptEntity = child->m_ScriptEntity;
        do
        {
            if (scriptEntity == tWayPoint)
            {
                Vector4f childPosition;
                child->GetWorldPos(childPosition);
                childrenPosition.push_back(childPosition);
                break;
            }
            scriptEntity = scriptEntity->Parent;
        } while (scriptEntity);

        //  @91EBE0: ... and of all TrackPoint children.
        scriptEntity = child->m_ScriptEntity;
        do
        {
            if (scriptEntity == tTrackPoint)
            {
                Vector4f childPosition;
                child->GetWorldPos(childPosition);
                childrenPosition.push_back(childPosition);
                break;
            }
            scriptEntity = scriptEntity->Parent;
        } while (scriptEntity);
    }

    //  @91EC89: when requested, append the reversed list (path there and back).
    if (a3 && childrenPosition.size() > 1)
    {
        const std::vector<Vector4f> originalPositions = childrenPosition;
        for (int i = (int)originalPositions.size() - 1; i >= 0; --i)
            childrenPosition.push_back(originalPositions[i]);
    }

    StoreAndClearProperties();

    for (size_t i = 0; i < childrenPosition.size(); ++i)
    {
        const Vector4f& childPosition = childrenPosition[i];
        AddPointToPathList(Vector4f(
            childPosition.x,
            childPosition.y + (m_ProbeLineThickness + m_f70),
            childPosition.z,
            childPosition.a));
    }

    const bool currentLoopingStatus = m_Flags.Looping;
    StoreProperty(17, &currentLoopingStatus, tTRUTH);
    m_Flags.Looping = looping;

    StoreProperty(21, &m_PathFinishedEvent, tINTEGER);
    m_PathFinishedEvent = finishedEvent;

    const float lastMaxLookAhead = m_LastMaxLookAhead;
    StoreProperty(12, &m_MaxLookAhead, tNUMBER);
    m_MaxLookAhead = lastMaxLookAhead;
    m_LastMaxLookAhead = lastMaxLookAhead;
}

//  SignPost's graph and A* scratch members are protected and SignPost.h is not
//  part of this port change, so they are viewed through a mirror of the port's
//  SignPost layout (see SignPost.h). The first connection list is public via
//  GetConnections(); field_64 is the second one, and field_78/field_7C/field_80/
//  field_84 hold the A* g cost, f cost, parent and expanded flag.
struct SignPostSearchView
{
    std::vector<int>*   m_ConnectionsList;
    std::vector<int>    field_54;
    std::vector<int>    field_64;
    int                 field_74;
    float               field_78;
    float               field_7C;
    SignPost*           field_80;
    bool                field_84;
};

static_assert(sizeof(SignPostSearchView) == sizeof(SignPost) - sizeof(Node), "SignPost layout changed");

static SignPostSearchView* GetSearchView(SignPost* signPost)
{
    return reinterpret_cast<SignPostSearchView*>((unsigned char*)signPost + sizeof(Node));
}

static Vector4f NodeWorldPosition(Node* node)
{
    DirectX::XMMATRIX mat;
    node->GetWorldMatrix(mat);
    return Vector4f(XMMatrixComp(mat, 3, 0), XMMatrixComp(mat, 3, 1), XMMatrixComp(mat, 3, 2), XMMatrixComp(mat, 3, 3));
}

//  3D distance (the native code ignores the w component).
static float NodePositionDistance(const Vector4f& from, const Vector4f& to)
{
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float dz = to.z - from.z;
    return sqrtf((dx * dx) + (dy * dy) + (dz * dz));
}

//  @91F130: A* over the SignPost graph. Returns the path start..end on success.
static bool FindSignPostPath(SignPost* start, SignPost* end, std::vector<SignPost*>& outPath)
{
    //  @91F290: reset the search state of every registered sign post.
    for (size_t i = 0; i < SignPost::SignPostList.size(); ++i)
    {
        SignPostSearchView* view = GetSearchView(SignPost::SignPostList[i]);
        view->field_78 = 0.f;
        view->field_7C = 0.f;
        view->field_80 = nullptr;
        view->field_84 = false;
    }

    //  @91F14E: seed the start node with g = 0 and h = distance to the target.
    const Vector4f startPosition = NodeWorldPosition(start);
    const Vector4f endPosition = NodeWorldPosition(end);
    GetSearchView(start)->field_78 = 0.f;
    GetSearchView(start)->field_7C = NodePositionDistance(startPosition, endPosition);
    GetSearchView(start)->field_80 = nullptr;

    //  The native open set is ordered by f; a plain list with a linear minimum
    //  lookup reproduces the same pop order.
    std::vector<SignPost*> openList;
    openList.push_back(start);

    while (!openList.empty())
    {
        size_t bestIndex = 0;
        for (size_t i = 1; i < openList.size(); ++i)
        {
            if (GetSearchView(openList[i])->field_7C < GetSearchView(openList[bestIndex])->field_7C)
                bestIndex = i;
        }

        SignPost* current = openList[bestIndex];
        openList.erase(openList.begin() + bestIndex);

        if (current == end)
        {
            //  @91F691: walk the parent chain backwards and store it start..end.
            outPath.clear();
            for (SignPost* node = end; node; node = GetSearchView(node)->field_80)
                outPath.push_back(node);
            std::reverse(outPath.begin(), outPath.end());
            return true;
        }

        GetSearchView(current)->field_84 = true;    //  @91F2E4: expanded.

        const Vector4f currentPosition = NodeWorldPosition(current);
        const std::vector<int>& connections = *current->GetConnections();
        const std::vector<int>& secondConnections = GetSearchView(current)->field_64;
        const size_t connectionCount = connections.size();

        for (size_t i = 0; i < connectionCount + secondConnections.size(); ++i)
        {
            SignPost* neighbour = (SignPost*)(i < connectionCount ? connections[i] : secondConnections[i - connectionCount]);
            SignPostSearchView* neighbourView = GetSearchView(neighbour);

            if (neighbourView->field_84)    //  @91F30D: already expanded.
                continue;

            //  @91F31F: skip disabled nodes (Node flags bit 0 or bit 16).
            if (neighbour->m_Flags.Disable || neighbour->m_Flags._16)
                continue;

            //  @91F332: during cutscenes, skip DisabledOnCutscene nodes unless
            //  cutscene_disable_aware is set. The cutscene-active global
            //  (@A3D891) is not declared in this port, so only the second half
            //  of the native condition can be reproduced.
            if (neighbour->m_Flags.DisabledOnCutscene && Script::CutsceneDisableAware)
                continue;

            const Vector4f neighbourPosition = NodeWorldPosition(neighbour);
            const float tentativeG = GetSearchView(current)->field_78 + NodePositionDistance(currentPosition, neighbourPosition);

            if (neighbour == start) //  @91F47D
                continue;

            if (neighbourView->field_80 && neighbourView->field_78 <= tentativeG)   //  @91F483
                continue;

            //  @91F49D: shorter route found - update g, f and the parent.
            neighbourView->field_78 = tentativeG;
            neighbourView->field_7C = tentativeG + NodePositionDistance(neighbourPosition, endPosition);
            neighbourView->field_80 = current;

            //  The native set holds one entry per node; drop the old one so the
            //  node is not expanded twice.
            for (size_t j = 0; j < openList.size(); ++j)
            {
                if (openList[j] == neighbour)
                {
                    openList.erase(openList.begin() + j);
                    break;
                }
            }
            openList.push_back(neighbour);
        }
    }

    return false;
}

bool Navigator::PathFind_Impl(const Vector4f& point, const int finishedEvent)
{
    StoreProperty(22, &m_NextObstacleCheckTime, tINTEGER);
    m_NextObstacleCheckTime = 0;

    DirectX::XMMATRIX mat;
    m_Parent->GetWorldMatrix(mat);

    const float heightOffset = m_ProbeLineThickness + m_f70;
    const Vector4f startPos(XMMatrixComp(mat, 3, 0), XMMatrixComp(mat, 3, 1), XMMatrixComp(mat, 3, 2), XMMatrixComp(mat, 3, 3));
    const Vector4f endPos(point.x, point.y + heightOffset, point.z, point.a);

    //  NOTE: FindNearestSignPost_Impl is an empty stub in the reference image
    //  (@920CA0 is just "return 0"), so this search is unreachable in the
    //  original game as well.
    SignPost* startSignPost = FindNearestSignPost_Impl(startPos, 50.f);
    SignPost* endSignPost = FindNearestSignPost_Impl(endPos, 50.f);

    if (!startSignPost)
    {
        LogDump::LogA("navigator: pathfind: cant find signpost near start point!\n");
        if (!endSignPost)
            LogDump::LogA("navigator: pathfind: cant find signpost near target point!\n");
        return false;
    }

    if (!endSignPost)
    {
        LogDump::LogA("navigator: pathfind: cant find signpost near target point!\n");
        return false;
    }

    //  @91F8EA: sign posts sharing a parent grid can be reached directly.
    const bool sameParent = startSignPost->m_Parent == endSignPost->m_Parent;

    StoreAndClearProperties();
    AddPointToPathList(startPos);

    const Vector4f targetPos(point.x, point.y + heightOffset, point.z, point.a);
    if (sameParent && !IsPointOccluded(startPos, targetPos))
    {
        AddPointToPathList(targetPos);
        StoreProperty(21, &m_PathFinishedEvent, tINTEGER);
        m_PathFinishedEvent = finishedEvent;
        return true;
    }

    std::vector<SignPost*> path;
    if (!FindSignPostPath(startSignPost, endSignPost, path))
    {
        LogDump::LogA("navigator: pathfind: start-grid and target-grid not connected!\n");

        const bool activeFlag = m_Flags.Active;
        StoreProperty(11, &activeFlag, tTRUTH);
        m_Flags.Active = false;
        return false;
    }

    //  @91FA34: drop the start node when the next one already reaches the target.
    if (path.size() > 1 && path[1]->m_Parent == startSignPost->m_Parent)
    {
        const Vector4f nextPos = NodeWorldPosition(path[1]);
        if (!IsPointOccluded(Vector4f(nextPos.x, nextPos.y + heightOffset, nextPos.z, nextPos.a), targetPos))
            path.erase(path.begin());
    }

    //  @91FAE1: drop the end node when the one before it already reaches the target.
    if (path.size() > 1 && path[path.size() - 2]->m_Parent == endSignPost->m_Parent)
    {
        const Vector4f prevPos = NodeWorldPosition(path[path.size() - 2]);
        if (!IsPointOccluded(Vector4f(prevPos.x, prevPos.y + heightOffset, prevPos.z, prevPos.a), targetPos))
            path.pop_back();
    }

    //  @91FBE7: append every remaining sign post, then the final target.
    for (size_t i = 0; i < path.size(); ++i)
    {
        const Vector4f signPostPos = NodeWorldPosition(path[i]);
        AddPointToPathList(Vector4f(signPostPos.x, signPostPos.y + heightOffset, signPostPos.z, signPostPos.a));
    }

    AddPointToPathList(targetPos);
    StoreProperty(21, &m_PathFinishedEvent, tINTEGER);
    m_PathFinishedEvent = finishedEvent;
    return true;
}

SignPost* Navigator::FindNearestSignPost_Impl(const Vector4f& pos, const float radius)
{
    //  @920CA0 in the reference image is an empty stub ("xor eax,eax; ret"),
    //  so there is nothing to reconstruct here.
    UNREFERENCED_PARAMETER(pos);
    UNREFERENCED_PARAMETER(radius);
    return nullptr;
}
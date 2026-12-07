#include "OverdoseVehicle.h"
#include "BuiltinType.h"
#include "NumberType.h"
#include "IntegerType.h"
#include "TruthType.h"
#include "VectorType.h"
#include "CollisionProbe.h"
#include <cmath>

namespace
{
    inline float Dot3(const Vector4f& a, const Vector4f& b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    inline Vector4f Cross3(const Vector4f& a, const Vector4f& b)
    {
        return Vector4f(
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x,
            0.0f);
    }

    inline Vector4f Normalize3(const Vector4f& v)
    {
        const float lenSq = Dot3(v, v);
        if (lenSq <= 0.0f)
            return Vector4f(0, 0, 0, v.a);

        const float inv = 1.0f / sqrtf(lenSq);
        return Vector4f(v.x * inv, v.y * inv, v.z * inv, v.a);
    }

    inline float Clamp(const float value, const float minValue, const float maxValue)
    {
        return value < minValue ? minValue : (value > maxValue ? maxValue : value);
    }

    inline void GetNodePos(Node* node, Vector4f& outPos)
    {
        if (node)
            node->GetPos(outPos);
        else
            outPos = Vector4f();
    }

    //  @92B6F0: build the orientation that rotates `normal` onto `referenceUp`
    //  (shortest arc), returned as a quaternion.
    Orientation BuildOrientation(const Vector4f& referenceUp, const Vector4f& normal)
    {
        const Vector4f axis = Cross3(referenceUp, normal);
        const float axisLenSq = Dot3(axis, axis);
        if (axisLenSq < 0.0001f)
            return Orientation(1, 0, 0, 0);   //  identity

        const float invAxisLen = 1.0f / sqrtf(axisLenSq);
        const float dot = Dot3(referenceUp, normal);
        float angle = acosf(Clamp(dot, -1.0f, 1.0f));
        if (dot < 0.0f)
            angle = 3.1415927f - angle;

        const float half = angle * -0.5f;
        float s = sinf(half);
        float c = cosf(half);
        if (fabsf(s) < 1.1920929e-07f)
            s = 0.0f;
        if (fabsf(c) < 1.1920929e-07f)
            c = 0.0f;

        return Orientation(c, axis.x * invAxisLen * s, axis.y * invAxisLen * s, axis.z * invAxisLen * s);
    }

    inline Vector4f RotateVector(const Vector4f& v, const Orientation& q)
    {
        //  v' = v + 2 * (q.xyz x (q.xyz x v + q.w * v))
        const float tx = 2.0f * (q.y * v.z - q.z * v.y);
        const float ty = 2.0f * (q.z * v.x - q.x * v.z);
        const float tz = 2.0f * (q.x * v.y - q.y * v.x);

        return Vector4f(
            v.x + q.w * tx + (q.y * tz - q.z * ty),
            v.y + q.w * ty + (q.z * tx - q.x * tz),
            v.z + q.w * tz + (q.x * ty - q.y * tx),
            v.a);
    }
}

EntityType* tOverdoseVehicle;

int OverdoseVehicle::UpdateAccelerationCommand;
int OverdoseVehicle::IsPlayerCarCommand;
DataType* OverdoseVehicle::VectorListType;

OverdoseVehicle::OverdoseVehicle()
{
    MESSAGE_CLASS_CREATED(OverdoseVehicle);

    m_Vec_8 = { 0, 1, 0, 0 };
    m_Vec_7 = { 0, 0, 1, 0 };
    m_LocalDirectionVector = { 0, 1, 0, 0 };
    m_GroundProbe = nullptr;
    m_RealWheelLF = nullptr;
    m_RealWheelLR = nullptr;
    m_RealWheelRF = nullptr;
    m_RealWheelRR = nullptr;
    m_Realmainbody = nullptr;
    m_DamageCtrl = nullptr;
    m_LFSpring = NULL;
    m_RFSpring = NULL;
    m_LRSpring = NULL;
    m_RRSpring = NULL;
    m_KoefAdjustedLFSpring = NULL;
    m_KoefAdjustedRFSpring = NULL;
    m_KoefAdjustedLRSpring = NULL;
    m_KoefAdjustedRRSpring = NULL;
    m_CurrentVelocity = BuiltinType::ZeroVector;
    m_SpringKoefficient = NULL;
    m_IsBike = false;
    m_SpringDamping = NULL;
    m_Stiffness = NULL;
    m_RealmainbodyDefaultY = NULL;
    m_FrontPointVelocity = BuiltinType::ZeroVector;
    m_RearPointVelocity = BuiltinType::ZeroVector;
    m_FrontPointT = BuiltinType::ZeroVector;
    m_RearPointT = BuiltinType::ZeroVector;
    m_RollAngleT = NULL;
    m_TiltAngleSpeed = NULL;
    m_WheelRadius = NULL;
    m_IsOutOfBounds = false;
    m_IsDriveableGround = false;
    m_IsCppPropertiesInited = false;
    m_Tilt = NULL;
    m_AxleHeight = NULL;
    m_Width = NULL;
}

OverdoseVehicle::~OverdoseVehicle()
{
    MESSAGE_CLASS_DESTROYED(OverdoseVehicle);
}

void OverdoseVehicle::Instantiate()
{
    RigidBody::Instantiate();
}

void OverdoseVehicle::GetCurrentVelocity(Vector4f& outVelocity) const
{
    outVelocity = m_CurrentVelocity;
}

void OverdoseVehicle::SetCurrentVelocity(const Vector4f& velocity)
{
    m_CurrentVelocity = velocity;
}

const float OverdoseVehicle::GetSpringCoefficient() const
{
    return m_SpringKoefficient;
}

void OverdoseVehicle::SetSpringCoefficient(const float koef)
{
    StoreProperty(26, &m_SpringKoefficient, tNUMBER);
    m_SpringKoefficient = koef;
}

const float OverdoseVehicle::GetSpringDamping() const
{
    return m_SpringDamping;
}

void OverdoseVehicle::SetSpringDamping(const float damping)
{
    StoreProperty(25, &m_SpringDamping, tNUMBER);
    m_SpringDamping = damping;
}

const float OverdoseVehicle::GetStiffness() const
{
    return m_Stiffness;
}

void OverdoseVehicle::SetStiffness(const float stiffness)
{
    StoreProperty(27, &m_Stiffness, tNUMBER);
    m_Stiffness = stiffness;
}

const float OverdoseVehicle::GetRealmainbodyDefaultY() const
{
    return m_RealmainbodyDefaultY;
}

void OverdoseVehicle::SetRealmainbodyDefaultY(const float defy)
{
    StoreProperty(24, &m_RealmainbodyDefaultY, tNUMBER);
    m_RealmainbodyDefaultY = defy;
}

const float OverdoseVehicle::GetLFSpring() const
{
    return m_LFSpring;
}

void OverdoseVehicle::SetLFSpring(const float lf)
{
    m_LFSpring = lf;
}

const float OverdoseVehicle::GetRFSpring() const
{
    return m_RFSpring;
}

void OverdoseVehicle::SetRFSpring(const float rf)
{
    m_RFSpring = rf;
}

const float OverdoseVehicle::GetRRSpring() const
{
    return m_RRSpring;
}

void OverdoseVehicle::SetRRSpring(const float rr)
{
    m_RRSpring = rr;
}

const float OverdoseVehicle::GetLRSpring() const
{
    return m_LRSpring;
}

void OverdoseVehicle::SetLRSpring(const float lr)
{
    m_LRSpring = lr;
}

const int OverdoseVehicle::GetLeftRearWheelMaterial() const
{
    return m_RearWheelsMaterialID;
}

void OverdoseVehicle::SetLeftRearWheelMaterial(const int material)
{
    m_RearWheelsMaterialID = material;
}

const int OverdoseVehicle::GetRightRearWheelMaterial() const
{
    return m_RearWheelsMaterialID;
}

void OverdoseVehicle::SetRightRearWheelMaterial(const int material)
{
    m_RearWheelsMaterialID = material;
}

void OverdoseVehicle::GetFrontPointVelocity(Vector4f& outVelocity) const
{
    outVelocity = m_FrontPointVelocity;
}

void OverdoseVehicle::SetFrontPointVelocity(const Vector4f& velocity)
{
    StoreProperty(21, &m_FrontPointVelocity, tVECTOR);
    m_FrontPointVelocity = velocity;
}

void OverdoseVehicle::GetRearPointVelocity(Vector4f& outVelocity) const
{
    outVelocity = m_RearPointVelocity;
}

void OverdoseVehicle::SetRearPointVelocity(const Vector4f& velocity)
{
    StoreProperty(22, &m_RearPointVelocity, tVECTOR);
    m_RearPointVelocity = velocity;
}

const bool OverdoseVehicle::IsBike() const
{
    return m_IsBike;
}

void OverdoseVehicle::SetIsBike(const bool isbike)
{
    m_IsBike = isbike;
}

Node* OverdoseVehicle::GetRealWheelLF() const
{
    return m_RealWheelLF;
}

void OverdoseVehicle::SetRealWheelLF(Node* wheel)
{
    m_RealWheelLF = wheel;
}

Node* OverdoseVehicle::GetRealWheelRF() const
{
    return m_RealWheelRF;
}

void OverdoseVehicle::SetRealWheelRF(Node* wheel)
{
    m_RealWheelRF = wheel;
}

Node* OverdoseVehicle::GetRealWheelRR() const
{
    return m_RealWheelRR;
}

void OverdoseVehicle::SetRealWheelRR(Node* wheel)
{
    m_RealWheelRR = wheel;
}

Node* OverdoseVehicle::GetRealWheelLR() const
{
    return m_RealWheelLR;
}

void OverdoseVehicle::SetRealWheelLR(Node* wheel)
{
    m_RealWheelLR = wheel;
}

Node* OverdoseVehicle::GetRealmainbody() const
{
    return m_Realmainbody;
}

void OverdoseVehicle::SetRealmainbody(Node* realmainbody)
{
    m_Realmainbody = realmainbody;
}

Node* OverdoseVehicle::GetDamageCtrl() const
{
    return m_DamageCtrl;
}

void OverdoseVehicle::SetDamageCtrl(Node* damagectrl)
{
    m_DamageCtrl = damagectrl;
}

void* OverdoseVehicle::GetCarContactList() const
{
    return (void*)&m_CarContactList;
}

void OverdoseVehicle::SetCarContactList(const std::vector<bool>& carcontactlist)
{
    m_CarContactList = carcontactlist;
}

void* OverdoseVehicle::GetCVList() const
{
    return (void*)&m_CVList;
}

void OverdoseVehicle::SetCVList(const std::vector<int>& cvlist)
{
    m_CVList = cvlist;
}

void* OverdoseVehicle::GetDistList() const
{
    return (void*)&m_DistList;
}

void OverdoseVehicle::SetDistList(const std::vector<float>& distlist)
{
    m_DistList = distlist;
}

void* OverdoseVehicle::GetNormalList()
{
    if (m_CachedNormalList.size() < m_NormalList.size())
        m_CachedNormalList.resize(m_NormalList.size());

    for (size_t i = 0; i < m_NormalList.size(); ++i)
        m_CachedNormalList[i] = { m_NormalList[i].x, m_NormalList[i].y, m_NormalList[i].z };

    return (void*)&m_CachedNormalList;
}

void OverdoseVehicle::SetNormalList(const std::vector<Vector3f>& normallist)
{
    if (m_NormalList.size() < normallist.size())
        m_NormalList.resize(normallist.size());

    for (size_t i = 0; i < m_NormalList.size(); ++i)
    {
        m_NormalList[i] = { normallist[i].x, normallist[i].y, normallist[i].z, 0 };
    }
}

void* OverdoseVehicle::GetLastNormalList()
{
    if (m_LastNormalList.size() > m_CachedLastNormalList.size())
        m_CachedLastNormalList.resize(m_LastNormalList.size());

    for (size_t i = 0; i < m_LastNormalList.size(); ++i)
        m_CachedLastNormalList[i] = { m_LastNormalList[i].Vec1.x, m_LastNormalList[i].Vec1.y, m_LastNormalList[i].Vec1.z };

    return (void*)&m_CachedLastNormalList;
}

void OverdoseVehicle::SetLastNormalList(const std::vector<Vector3f>& lastnormallist)
{
    void* currentLastNormalList = GetLastNormalList();
    StoreProperty(23, &currentLastNormalList, VectorListType);

    if (lastnormallist.size() > m_LastNormalList.size())
        m_LastNormalList.resize(lastnormallist.size());

    for (size_t i = 0; i < m_LastNormalList.size(); ++i)
        m_LastNormalList[i].Vec1 = { lastnormallist[i].x, lastnormallist[i].y, lastnormallist[i].z, 0 };
}

void* OverdoseVehicle::GetHintnodeList() const
{
    return (void*)&m_HintNodeList;
}

void OverdoseVehicle::SetHintnodeList(const std::vector<Node*> hintnodelist)
{
    m_HintNodeList = hintnodelist;
}

Node* OverdoseVehicle::GetGroundProbe() const
{
    return (Node*)m_GroundProbe;
}

void OverdoseVehicle::SetGroundProbe(Node* node)
{
    m_GroundProbe = (CollisionProbe*)node;
}

const float OverdoseVehicle::GetWheelRadius() const
{
    return m_WheelRadius;
}

void OverdoseVehicle::SetWheelRadius(const float radius)
{
    StoreProperty(29, &m_WheelRadius, tNUMBER);
    m_WheelRadius = radius;
}

const float OverdoseVehicle::GetTilt() const
{
    return m_Tilt;
}

void OverdoseVehicle::SetTilt(const float tilt)
{
    m_Tilt = tilt;
}

const bool OverdoseVehicle::IsOutOfBounds() const
{
    return m_IsOutOfBounds;
}

void OverdoseVehicle::SetIsOutOfBounds(const bool oob)
{
    m_IsOutOfBounds = oob;
}

const bool OverdoseVehicle::IsDriveableGround() const
{
    return m_IsDriveableGround;
}

void OverdoseVehicle::SetIsDriveableGround(const bool dg)
{
    m_IsDriveableGround = dg;
}

void OverdoseVehicle::GetFrontPointT(Vector4f& outPoint) const
{
    outPoint = m_FrontPointT;
}

void OverdoseVehicle::SetFrontPointT(const Vector4f& pointT)
{
    StoreProperty(17, &m_FrontPointT, tVECTOR);
    m_FrontPointT = pointT;
}

void OverdoseVehicle::GetRearPointT(Vector4f& outPoint) const
{
    outPoint = m_RearPointT;
}

void OverdoseVehicle::SetRearPointT(const Vector4f& pointT)
{
    StoreProperty(18, &m_RearPointT, tVECTOR);
    m_RearPointT = pointT;
}

const float OverdoseVehicle::GetRollAngleT() const
{
    return m_RollAngleT;
}

void OverdoseVehicle::SetRollAngleT(const float angle)
{
    StoreProperty(19, &m_RollAngleT, tNUMBER);
    m_RollAngleT = angle;
}

const float OverdoseVehicle::GetTiltAngleSpeed() const
{
    return m_TiltAngleSpeed;
}

void OverdoseVehicle::SetTiltAngleSpeed(const float tiltanglespeed)
{
    StoreProperty(28, &m_TiltAngleSpeed, tNUMBER);
    m_TiltAngleSpeed = tiltanglespeed;
}

const float OverdoseVehicle::GetAxleHeight() const
{
    return m_AxleHeight;
}

void OverdoseVehicle::SetAxleHeight(const float axh)
{
    StoreProperty(20, &m_AxleHeight, tNUMBER);
    m_AxleHeight = axh;
}

const float OverdoseVehicle::GetWidth() const
{
    return m_Width;
}

void OverdoseVehicle::SetWidth(const float width)
{
    StoreProperty(30, &m_Width, tNUMBER);
    m_Width = width;
}

const bool OverdoseVehicle::CppPropertiesInited() const
{
    return m_IsCppPropertiesInited;
}

void OverdoseVehicle::SetCppPropertiesInited(const bool inited)
{
    m_IsCppPropertiesInited = inited;
}

void OverdoseVehicle::Register()
{
    tOverdoseVehicle = new EntityType("OverdoseVehicle");
    tOverdoseVehicle->InheritFrom(tRigidBody);
    tOverdoseVehicle->SetCreator((CREATOR)Create);

    tOverdoseVehicle->RegisterProperty(tVECTOR, "current_velocity", (EntityGetterFunction)&GetCurrentVelocity, (EntitySetterFunction)&SetCurrentVelocity, nullptr);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "spring_k", (EntityGetterFunction)&GetSpringCoefficient, (EntitySetterFunction)&SetSpringCoefficient, nullptr, 26);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "spring_damping", (EntityGetterFunction)&GetSpringDamping, (EntitySetterFunction)&SetSpringDamping, nullptr, 25);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "stiffness", (EntityGetterFunction)&GetStiffness, (EntitySetterFunction)&SetStiffness, nullptr, 27);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "realmainbody_default_y", (EntityGetterFunction)&GetRealmainbodyDefaultY, (EntitySetterFunction)&SetRealmainbodyDefaultY, nullptr, 24);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "LF_spring", (EntityGetterFunction)&GetLFSpring, (EntitySetterFunction)&SetLFSpring, nullptr);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "RF_spring", (EntityGetterFunction)&GetRFSpring, (EntitySetterFunction)&SetRFSpring, nullptr);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "RR_spring", (EntityGetterFunction)&GetRRSpring, (EntitySetterFunction)&SetRRSpring, nullptr);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "LR_spring", (EntityGetterFunction)&GetLRSpring, (EntitySetterFunction)&SetLRSpring, nullptr);
    tOverdoseVehicle->RegisterProperty(tINTEGER, "LeftRearWheelMaterial", (EntityGetterFunction)&GetLeftRearWheelMaterial, (EntitySetterFunction)&SetLeftRearWheelMaterial, nullptr);
    tOverdoseVehicle->RegisterProperty(tINTEGER, "RightRearWheelMaterial", (EntityGetterFunction)&GetRightRearWheelMaterial, (EntitySetterFunction)&SetRightRearWheelMaterial, nullptr);
    tOverdoseVehicle->RegisterProperty(tVECTOR, "front_point_velocity", (EntityGetterFunction)&GetFrontPointVelocity, (EntitySetterFunction)&SetFrontPointVelocity, nullptr, 21);
    tOverdoseVehicle->RegisterProperty(tVECTOR, "rear_point_velocity", (EntityGetterFunction)&GetRearPointVelocity, (EntitySetterFunction)&SetRearPointVelocity, nullptr, 22);
    tOverdoseVehicle->RegisterProperty(tTRUTH, "bike", (EntityGetterFunction)&IsBike, (EntitySetterFunction)&SetIsBike, nullptr);
    tOverdoseVehicle->RegisterProperty(tEntity, "RealWheel_LF", (EntityGetterFunction)&GetRealWheelLF, (EntitySetterFunction)&SetRealWheelLF, nullptr);
    tOverdoseVehicle->RegisterProperty(tEntity, "RealWheel_RF", (EntityGetterFunction)&GetRealWheelRF, (EntitySetterFunction)&SetRealWheelRF, nullptr);
    tOverdoseVehicle->RegisterProperty(tEntity, "RealWheel_RR", (EntityGetterFunction)&GetRealWheelRR, (EntitySetterFunction)&SetRealWheelRR, nullptr);
    tOverdoseVehicle->RegisterProperty(tEntity, "RealWheel_LR", (EntityGetterFunction)&GetRealWheelLR, (EntitySetterFunction)&SetRealWheelLR, nullptr);
    tOverdoseVehicle->RegisterProperty(tEntity, "realmainbody", (EntityGetterFunction)&GetRealmainbody, (EntitySetterFunction)&SetRealmainbody, nullptr);
    tOverdoseVehicle->RegisterProperty(tEntity, "damagectrl", (EntityGetterFunction)&GetDamageCtrl, (EntitySetterFunction)&SetDamageCtrl, nullptr);
    tOverdoseVehicle->RegisterProperty(DataType::LoadScript("list(truth)"), "car_contact_list", (EntityGetterFunction)&GetCarContactList, (EntitySetterFunction)&SetCarContactList, nullptr);
    tOverdoseVehicle->RegisterProperty(DataType::LoadScript("list(integer)"), "CV_List", (EntityGetterFunction)&GetCVList, (EntitySetterFunction)&SetCVList, nullptr);
    tOverdoseVehicle->RegisterProperty(DataType::LoadScript("list(number)"), "dist_List", (EntityGetterFunction)&GetDistList, (EntitySetterFunction)&SetDistList, nullptr);
    VectorListType = DataType::LoadScript("list(vector)");
    tOverdoseVehicle->RegisterProperty(VectorListType, "normal_List", (EntityGetterFunction)&GetNormalList, (EntitySetterFunction)&SetNormalList, nullptr);
    tOverdoseVehicle->RegisterProperty(VectorListType, "LastNormal_list", (EntityGetterFunction)&GetLastNormalList, (EntitySetterFunction)&SetLastNormalList, nullptr, 23);
    tOverdoseVehicle->RegisterProperty(DataType::LoadScript("list(entity)"), "Hintnode_list", (EntityGetterFunction)&GetHintnodeList, (EntitySetterFunction)&SetHintnodeList, nullptr);
    tOverdoseVehicle->RegisterProperty(tEntity, "Groundprobe", (EntityGetterFunction)&GetGroundProbe, (EntitySetterFunction)&SetGroundProbe, nullptr);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "wheel_radius", (EntityGetterFunction)&GetWheelRadius, (EntitySetterFunction)&SetWheelRadius, nullptr, 29);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "tilt", (EntityGetterFunction)&GetTilt, (EntitySetterFunction)&SetTilt, nullptr);
    tOverdoseVehicle->RegisterProperty(tTRUTH, "is_out_of_bounds", (EntityGetterFunction)&IsOutOfBounds, (EntitySetterFunction)&SetIsOutOfBounds, nullptr);
    tOverdoseVehicle->RegisterProperty(tTRUTH, "driveable_ground", (EntityGetterFunction)&IsDriveableGround, (EntitySetterFunction)&SetIsDriveableGround, nullptr);
    tOverdoseVehicle->RegisterProperty(tVECTOR, "front_point_t", (EntityGetterFunction)&GetFrontPointT, (EntitySetterFunction)&SetFrontPointT, nullptr, 17);
    tOverdoseVehicle->RegisterProperty(tVECTOR, "rear_point_t", (EntityGetterFunction)&GetRearPointT, (EntitySetterFunction)&SetRearPointT, nullptr, 18);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "roll_angle_t", (EntityGetterFunction)&GetRollAngleT, (EntitySetterFunction)&SetRollAngleT, nullptr, 19);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "tilt_angle_speed", (EntityGetterFunction)&GetTiltAngleSpeed, (EntitySetterFunction)&SetTiltAngleSpeed, nullptr, 28);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "axle_height", (EntityGetterFunction)&GetAxleHeight, (EntitySetterFunction)&SetAxleHeight, nullptr, 20);
    tOverdoseVehicle->RegisterProperty(tNUMBER, "width", (EntityGetterFunction)&GetWidth, (EntitySetterFunction)&SetWidth, nullptr, 30);
    tOverdoseVehicle->RegisterProperty(tTRUTH, "cpppropertiesinited", (EntityGetterFunction)&CppPropertiesInited, (EntitySetterFunction)&SetCppPropertiesInited, nullptr);

    tOverdoseVehicle->RegisterScript("check_wheel(vector,vector,integer,vector)", (EntityFunctionMember)&CheckWheel);
    tOverdoseVehicle->RegisterScript("update_suspension(number,vector)", (EntityFunctionMember)&UpdateSuspension);
    tOverdoseVehicle->RegisterScript("calc_normalized_dir_vec:vector", (EntityFunctionMember)&CalcNormalizedDir);
    tOverdoseVehicle->RegisterScript("calc_up_vec:vector", (EntityFunctionMember)&CalculateUpVector);
    tOverdoseVehicle->RegisterScript("convert_forth", (EntityFunctionMember)&ConvertForth);
    tOverdoseVehicle->RegisterScript("check_ground_contact", (EntityFunctionMember)&CheckGroundContact);
    tOverdoseVehicle->RegisterScript("StoreOldUpVector", (EntityFunctionMember)&StoreOldUpVector);

    UpdateAccelerationCommand = GetCommand("update_acceleration(vector,number)", true);
    IsPlayerCarCommand = GetCommand("command_IsPlayer_car:truth", true);

    tOverdoseVehicle->PropagateProperties();
}

void OverdoseVehicle::UpdateSuspension(const float a1, const Vector4f& a2)
{
    //  @92C510: spring/damper integration for each wheel.
    //  a1 is the frame delta time, a2 the vehicle velocity point used to
    //  derive the compression velocity.
    float velZ = (m_CurrentVelocity.z - a2.z) * 4.0f;
    float velY = (m_CurrentVelocity.y - a2.y) * 4.0f;
    float velX = m_CurrentVelocity.x * 0.7f;

    if (!m_IsBike)
    {
        //  Native dispatches the "update_acceleration" command on the damage
        //  controller entity. The port has no command dispatch API yet, so the
        //  command call is not reproduced here.
        //  Vector4f commandArg(velX, velY, velZ, m_CurrentVelocity.z);
        //  m_DamageCtrl->ExecuteCommand(UpdateAccelerationCommand, &commandArg);
    }
    else
    {
        velX = 0.0f;
    }

    if (m_FrontPointVelocity.z < 0.0f)
        velX = -velX;

    //  Exponential damping factor: 2 ^ (log2(e) * dt * damping) == e ^ (dt * damping).
    const float damping = expf(a1 * m_SpringDamping);

    float lf = ((velZ - velX) - m_LFSpring * m_SpringKoefficient + velY) * a1 + m_KoefAdjustedLFSpring;
    float rf = ((velX + velZ) - m_RFSpring * m_SpringKoefficient + velY) * a1 + m_KoefAdjustedRFSpring;
    float rr = ((velX - velZ) - m_RRSpring * m_SpringKoefficient + velY) * a1 + m_KoefAdjustedRRSpring;
    float lr = ((velY - (m_LRSpring * m_SpringKoefficient + velX + velZ)) * a1) + m_KoefAdjustedLRSpring;

    m_KoefAdjustedLFSpring = lf;
    m_KoefAdjustedRFSpring = rf;
    m_KoefAdjustedRRSpring = rr;
    m_KoefAdjustedLRSpring = lr;

    lf *= damping;
    rf *= damping;
    rr *= damping;
    lr *= damping;

    m_KoefAdjustedLFSpring = lf;
    m_KoefAdjustedRFSpring = rf;
    m_KoefAdjustedRRSpring = rr;
    m_KoefAdjustedLRSpring = lr;

    const float maxSpring = m_Stiffness * 0.1f;

    m_LFSpring = lf * a1 + m_LFSpring;
    m_RFSpring = rf * a1 + m_RFSpring;
    m_RRSpring = rr * a1 + m_RRSpring;
    m_LRSpring = lr * a1 + m_LRSpring;

    if (maxSpring < fabsf(m_LFSpring))
    {
        m_KoefAdjustedLFSpring = 0.0f;
        m_LFSpring = Clamp(m_LFSpring, -maxSpring, maxSpring);
    }
    if (maxSpring < fabsf(m_RFSpring))
    {
        m_KoefAdjustedRFSpring = 0.0f;
        m_RFSpring = Clamp(m_RFSpring, -maxSpring, maxSpring);
    }
    if (maxSpring < fabsf(m_LRSpring))
    {
        m_KoefAdjustedLRSpring = 0.0f;
        m_LRSpring = Clamp(m_LRSpring, -maxSpring, maxSpring);
    }
    if (maxSpring < fabsf(m_RRSpring))
    {
        m_KoefAdjustedRRSpring = 0.0f;
        m_RRSpring = Clamp(m_RRSpring, -maxSpring, maxSpring);
    }

    Vector4f posLF, posRF, posLR, posRR;
    GetNodePos(m_RealWheelLF, posLF);
    GetNodePos(m_RealWheelRF, posRF);
    GetNodePos(m_RealWheelLR, posLR);
    GetNodePos(m_RealWheelRR, posRR);

    Vector4f normal;
    if (!m_IsBike)
    {
        const float rx = posRF.x - posLR.x;
        const float ry = m_RFSpring - m_LRSpring;
        const float rz = posRF.z - posLR.z;
        const float dx = posLF.x - posRR.x;
        const float dy = m_LFSpring - m_RRSpring;
        const float dz = posLF.z - posRR.z;

        normal = Vector4f(
            ry * dz - dy * rz,
            dy * rx - ry * dx,
            rz * dx - rx * dz,
            0.0f);
    }
    else
    {
        //  Bikes: the wheelbase runs from the rear wheel to the front wheel.
        const Vector4f axle = Normalize3(Vector4f(
            posRR.x - posRF.x,
            posRR.y - posRF.y,
            posRR.z - posRF.z,
            0.0f));

        const Vector4f side = Cross3(axle, m_Vec_8);
        normal = Cross3(side, axle);
    }

    normal = Normalize3(normal);
    const Orientation orient = BuildOrientation(m_Vec_8, normal);
    if (m_Realmainbody)
        m_Realmainbody->SetOrient(orient);

    Vector4f bodyPos;
    if (!m_IsBike)
    {
        bodyPos = Vector4f(0.0f, (m_RRSpring + m_LRSpring + m_LFSpring + m_RFSpring) * 0.25f, 0.0f, 0.0f);
    }
    else
    {
        bodyPos = Vector4f(posRF.x, (m_RRSpring + m_LRSpring + m_LFSpring + m_RFSpring) * 0.25f + m_RealmainbodyDefaultY, posRR.z, 0.0f);
    }

    if (m_Realmainbody)
        m_Realmainbody->SetPos(bodyPos);
}

void OverdoseVehicle::CalculateNormalisedDirection(Vector4f& outDirection) const
{
    const float dx = m_FrontPointT.x - m_RearPointT.x;
    const float dy = m_FrontPointT.y - m_RearPointT.y;
    const float dz = m_FrontPointT.z - m_RearPointT.z;
    const float lenSq = dx * dx + dy * dy + dz * dz;

    if (lenSq <= 0.0001f)
    {
        outDirection = { 0, 1, 0, 0 };
        return;
    }

    const float inv = 1.0f / sqrtf(lenSq);
    outDirection = { dx * inv, dy * inv, dz * inv, m_FrontPointT.a };
}

void OverdoseVehicle::CalculateUpVector(Vector4f& outVec)
{
    //  @92BB20: orthonormalise m_Vec_8 against the vehicle's forward
    //  direction, falling back to the cached local direction when they are
    //  parallel. The result is cached in m_LocalDirectionVector.
    Vector4f direction;
    CalculateNormalisedDirection(direction);

    float upX, upY, upZ;
    float upW = direction.a;

    const Vector4f v = Cross3(direction, m_Vec_8);
    const float vLenSq = Dot3(v, v);

    if (vLenSq <= 0.1f)
    {
        //  m_Vec_8 is nearly parallel to the forward direction - project the
        //  cached local direction onto the plane orthogonal to it instead.
        const float dot = Dot3(m_LocalDirectionVector, direction);
        Vector4f up(
            m_LocalDirectionVector.x - direction.x * dot,
            m_LocalDirectionVector.y - direction.y * dot,
            m_LocalDirectionVector.z - direction.z * dot,
            m_LocalDirectionVector.a);
        up = Normalize3(up);
        upX = up.x;
        upY = up.y;
        upZ = up.z;
        upW = up.a;
    }
    else
    {
        const Vector4f nv = Normalize3(v);
        const Vector4f up = Cross3(nv, direction);
        const float upLenSq = Dot3(up, up);

        if (upLenSq > 0.0001f)
        {
            const float upInv = 1.0f / sqrtf(upLenSq);
            upX = up.x * upInv;
            upY = up.y * upInv;
            upZ = up.z * upInv;
            m_LocalDirectionVector = Vector4f(upX, upY, upZ, direction.a);
        }
        else
        {
            upX = up.x;
            upY = up.y;
            upZ = up.z;
        }
    }

    float lenSq = upX * upX + upY * upY + upZ * upZ;
    if (lenSq <= 0.0001f)
    {
        //  Still degenerate: use m_Vec_8 transformed into world space.
        Vector4f worldUp;
        GetLocalSpaceDirection(worldUp, m_Vec_8);
        const float dot = Dot3(worldUp, direction);
        upX = worldUp.x - direction.x * dot;
        upY = worldUp.y - direction.y * dot;
        upZ = worldUp.z - direction.z * dot;
        upW = worldUp.a;
        lenSq = upX * upX + upY * upY + upZ * upZ;
    }

    const float inv = 1.0f / sqrtf(lenSq);
    upX *= inv;
    upY *= inv;
    upZ *= inv;

    if (!m_IsBike)
    {
        //  Rotate the up vector around the forward axis by the roll angle.
        const float half = m_RollAngleT * -0.5f;
        float s = sinf(half);
        float c = cosf(half);
        if (fabsf(s) < 1.1920929e-07f)
            s = 0.0f;
        if (fabsf(c) < 1.1920929e-07f)
            c = 0.0f;

        const Vector4f axis = Normalize3(direction);
        const Orientation roll(c, axis.x * s, axis.y * s, axis.z * s);
        const Vector4f rotated = RotateVector(Vector4f(upX, upY, upZ, upW), roll);
        upX = rotated.x;
        upY = rotated.y;
        upZ = rotated.z;
    }

    outVec = Vector4f(upX, upY, upZ, upW);
}

void OverdoseVehicle::ConvertForth()
{
    //  @92CF10: convert the front/rear point velocities into the rigid
    //  body's linear and angular velocity.
    Vector4f frontDir, rearDir;
    GetLocalSpaceDirection(frontDir, m_FrontPointVelocity);
    GetLocalSpaceDirection(rearDir, m_RearPointVelocity);

    Vector4f linearVelocity(
        (frontDir.x + rearDir.x) * 0.5f,
        (frontDir.y + rearDir.y) * 0.5f,
        (frontDir.z + rearDir.z) * 0.5f,
        frontDir.a);
    SetLinearVelocity(linearVelocity);

    //  Remove the centre-of-mass velocity from both points, leaving the
    //  rotational part of each point's velocity.
    const float invMass = 1.0f / m_CollMass;
    frontDir.x -= m_LinearSpeed.x * invMass;
    frontDir.y -= m_LinearSpeed.y * invMass;
    frontDir.z -= m_LinearSpeed.z * invMass;
    rearDir.x -= m_LinearSpeed.x * invMass;
    rearDir.y -= m_LinearSpeed.y * invMass;
    rearDir.z -= m_LinearSpeed.z * invMass;

    //  Half of the axle vector between the rear and front points.
    const Vector4f axle(
        (m_FrontPointT.x - m_RearPointT.x) * 0.5f,
        (m_FrontPointT.y - m_RearPointT.y) * 0.5f,
        (m_FrontPointT.z - m_RearPointT.z) * 0.5f,
        m_FrontPointT.a);

    const float axleLenSq = Dot3(axle, axle);
    if (axleLenSq <= 0.01f)
    {
        SetAngularVelocity(BuiltinType::ZeroVector);
        return;
    }

    //  Angular velocity = (axle x relative point velocity) / |axle|^2.
    const Vector4f relVelocity(
        frontDir.x - rearDir.x,
        frontDir.y - rearDir.y,
        frontDir.z - rearDir.z,
        0.0f);
    const float invAxleLenSq = 1.0f / axleLenSq;
    const Vector4f angularVelocity(
        (axle.y * relVelocity.z - axle.z * relVelocity.y) * invAxleLenSq,
        (axle.z * relVelocity.x - axle.x * relVelocity.z) * invAxleLenSq,
        (axle.x * relVelocity.y - axle.y * relVelocity.x) * invAxleLenSq,
        0.0f);
    SetAngularVelocity(angularVelocity);
}

void OverdoseVehicle::CheckGroundContact()
{
    //  @92E100: drive the ground probe around the four wheel positions and
    //  collect the per-wheel contact data.
    m_Tilt = 0.25f;

    CollisionProbe* probe = m_GroundProbe;
    if (probe)
    {
        probe->SetRadius(10.0f);
        probe->SetAngle(-1.0f);
        //  Native also clears the probe's cached-update flag and sets its line
        //  width; CollisionProbe exposes no setters for those fields.

        if (m_IsBike)
            probe->Update_Impl(false, BuiltinType::ZeroVector, BuiltinType::ZeroVector);
    }

    Vector4f direction;
    CalculateNormalisedDirection(direction);

    Vector4f up;
    CalculateUpVector(up);

    const float halfWidth = m_Width * 0.5f;
    const Vector4f side = Cross3(direction, up) * halfWidth;

    const float axleHeight = m_AxleHeight;
    const Vector4f wheelBase(up.x * axleHeight, up.y * axleHeight, up.z * axleHeight, 0.0f);

    Vector4f forwardOffset(0.0f, 0.0f, 0.0f, 0.0f);
    if (!m_IsBike)
        forwardOffset = Vector4f(direction.x * 0.3f, direction.y * 0.3f, direction.z * 0.3f, 0.0f);

    //  Front left / front right.
    CheckWheel_Impl(m_FrontPointT,
        Vector4f(wheelBase.x + side.x + forwardOffset.x,
                 wheelBase.y + side.y + forwardOffset.y,
                 wheelBase.z + side.z + forwardOffset.z,
                 up.a),
        0, up);

    if (!m_IsBike)
    {
        CheckWheel_Impl(m_FrontPointT,
            Vector4f(wheelBase.x - side.x + forwardOffset.x,
                     wheelBase.y - side.y + forwardOffset.y,
                     wheelBase.z - side.z + forwardOffset.z,
                     up.a),
            1, up);
    }

    //  Rear left / rear right.
    CheckWheel_Impl(m_RearPointT,
        Vector4f(wheelBase.x + side.x - forwardOffset.x,
                 wheelBase.y + side.y - forwardOffset.y,
                 wheelBase.z + side.z - forwardOffset.z,
                 up.a),
        2, up);

    if (probe)
        m_GroundMaterialID = probe->GetMaterialID();

    if (!m_IsBike)
    {
        CheckWheel_Impl(m_RearPointT,
            Vector4f(wheelBase.x - side.x - forwardOffset.x,
                     wheelBase.y - side.y - forwardOffset.y,
                     wheelBase.z - side.z - forwardOffset.z,
                     up.a),
            3, up);

        if (probe)
            m_RearWheelsMaterialID = probe->GetMaterialID();
        return;
    }

    //  Bikes only have two wheels: mirror wheel 0 onto wheel 1 and wheel 2
    //  onto wheel 3.
    if (m_CarContactList.size() > 1)
        m_CarContactList[1] = m_CarContactList[0];
    if (m_DistList.size() > 1)
        m_DistList[1] = m_DistList[0];
    if (m_NormalList.size() > 1)
        m_NormalList[1] = m_NormalList[0];
    if (m_LastNormalList.size() > 1)
        m_LastNormalList[1].Vec1 = m_LastNormalList[0].Vec1;

    m_RearWheelsMaterialID = m_GroundMaterialID;

    if (m_NormalList.size() > 3)
        m_NormalList[3] = m_NormalList[2];
    if (m_LastNormalList.size() > 3)
        m_LastNormalList[3].Vec1 = m_LastNormalList[2].Vec1;
    if (m_DistList.size() > 3)
        m_DistList[3] = m_DistList[2];
    if (m_CarContactList.size() > 3)
        m_CarContactList[3] = m_CarContactList[2];
}

void OverdoseVehicle::CheckWheel_Impl(const Vector4f& a1, const Vector4f& a2, const unsigned int wheel, const Vector4f& a3)
{
    //  @92D836 (the exported entry at @92D830 is a SecuROM jump thunk).
    //  a1 is the front/rear reference point, a2 the wheel offset, a3 the wheel
    //  plane normal used to extend the probe by the wheel radius.
    CollisionProbe* probe = m_GroundProbe;
    if (!probe)
        return;

    if (m_HintNodeList.size() < 4)
        m_HintNodeList.resize(4);
    if (m_CVList.size() < 4)
        m_CVList.resize(4);
    if (m_CarContactList.size() < 4)
        m_CarContactList.resize(4);
    if (m_DistList.size() < 4)
        m_DistList.resize(4);
    if (m_NormalList.size() < 4)
        m_NormalList.resize(4);
    if (m_LastNormalList.size() < 4)
        m_LastNormalList.resize(4);

    //  Native queries the "IsPlayerCar" command and enables optimistic mode
    //  when it returns false. The port has no command dispatch, so the
    //  optimistic path is taken.
    const bool optimistic = true;

    const Vector4f wheelPos(a1.x + a2.x, a1.y + a2.y, a1.z + a2.z, a1.a);

    probe->SetHintNode(m_HintNodeList[wheel]);
    probe->SetHintCollisionVolume(m_CVList[wheel]);
    if (probe->GetHintNode())
        probe->SetOptimisticMode(optimistic);

    const float radius = m_WheelRadius + m_Tilt;
    const Vector4f dirScaled(a3.x * radius, a3.y * radius, a3.z * radius, a3.a);

    const Vector4f probePoint1(wheelPos.x, wheelPos.y, wheelPos.z, a1.a);
    const Vector4f probePoint2(wheelPos.x - dirScaled.x, wheelPos.y - dirScaled.y, wheelPos.z - dirScaled.z, a1.a);

    int attempts = 2;
    for (;;)
    {
        if (!probe->GetClosestNode_Impl(-1, probePoint1, probePoint2))
        {
            probe->SetOptimisticMode(false);
            probe->SetHintNode(nullptr);
            probe->SetHintCollisionVolume(0);
            if (--attempts < 1)
                break;
            continue;
        }

        const int face = probe->GetFieldOnFace_Impl(10);
        if (face == 5)
            m_IsOutOfBounds = true;
        if (face == 500)
            m_IsDriveableGround = true;

        Vector4f closestNormal;
        probe->GetClosestNormal(closestNormal);

        if ((attempts == 2) && (Dot3(closestNormal, m_LastNormalList[wheel].Vec1) < 0.99f))
        {
            probe->SetOptimisticMode(false);
            probe->SetHintNode(nullptr);
            probe->SetHintCollisionVolume(0);
            if (--attempts < 1)
                break;
            continue;
        }

        //  Contact accepted.
        m_CarContactList[wheel] = true;
        m_DistList[wheel] = probe->GetMinDistance();
        m_NormalList[wheel] = closestNormal;

        if (!m_IsBike)
        {
            Vector4f contactPos;
            probe->GetContactPos(contactPos);
            const float dx = contactPos.x - wheelPos.x;
            const float dy = contactPos.y - wheelPos.y;
            const float dz = contactPos.z - wheelPos.z;
            m_DistList[wheel] = sqrtf(dx * dx + dy * dy + dz * dz);
        }
        else
        {
            m_DistList[wheel] -= 0.3f;
        }

        m_HintNodeList[wheel] = probe->GetClosestNode();
        m_CVList[wheel] = probe->GetClosestCollisionVolume();
        break;
    }

    if (attempts == 0)
    {
        m_HintNodeList[wheel] = nullptr;
        m_CVList[wheel] = 0;
        m_CarContactList[wheel] = false;
        m_DistList[wheel] = m_WheelRadius + m_Tilt;
    }

    void* lastNormalList = GetLastNormalList();
    StoreProperty(23, &lastNormalList, VectorListType);

    m_LastNormalList[wheel].Vec1 = m_NormalList[wheel];

    probe->SetOptimisticMode(false);
    probe->SetHintNode(nullptr);
    probe->SetHintCollisionVolume(0);
}

void OverdoseVehicle::StoreOldUpVector(int* args)
{
    Vector4f offset(0, 1, 0, 0);
    Vector4f dir;
    GetLocalSpaceDirection(dir, offset);

    m_LocalDirectionVector = dir;
}

void OverdoseVehicle::CalcNormalizedDir(int* args)
{
    Vector4f dir;
    CalculateNormalisedDirection(dir);

    *(Vector4f*)args = dir;
}

void OverdoseVehicle::CheckWheel(int* args)
{
    const Vector3f& vec1 = *(Vector3f*)args;
    const Vector3f& vec2 = *(Vector3f*)(args + 3);
    const int wheelNum = *(int*)(args + 6);
    const Vector3f& vec3 = *(Vector3f*)(args + 7);
    
    CheckWheel_Impl(vec1, vec2, wheelNum, vec3);
}

OverdoseVehicle* OverdoseVehicle::Create(AllocatorIndex)
{
    return new OverdoseVehicle;
}
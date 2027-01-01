#pragma once
#include "Node.h"
#include <vector>

class CollisionSphere;
class Probe;

//  The 0x40-byte basis matrix @4684E0 operates on: three basis rows plus the
//  point they transform, all stored as Vector4f rows.
struct BasisMatrix34
{
    Vector4f m_Rows[4];
};

//  @4684E0: in-place transpose of the 3x3 basis in rows 0-2 (the w column
//  becomes zero) with row 3 replaced by the transformed point
//  (m1 + m0*px + m2*pz, m5 + m4*px + m6*pz, m9 + m8*px + m10*pz, 1).
//  Used by the query builder (@8C67A0), IsLineColliding_Impl (@8B7000),
//  GetClosestNode_Impl (@8B8720) and the @8C5660 contact fixup.
void TransposeBasisMatrix34(BasisMatrix34& matrix);   //  @4684E0

struct CollisionVolumeInfo;

//  One 0xA0-byte query entry built by the collision-query builder
//  (@8C67A0) and consumed by both resolvers: node/surface/type mask/
//  quad tree header, world bounding sphere, the surface-local world
//  matrix and its @4684E0 transposition (row 3 overwritten (0,0,0,1)).
struct CollisionQueryRecord
{
    Node              *m_Node;              //  +0x00
    CollisionVolumeInfo *m_Surface;         //  +0x04
    uint32_t           m_TypeMask;          //  +0x08
    AuxQuadTree       *m_QuadTree;          //  +0x0C
    Vector4f           m_WorldSphere;       //  +0x10
    BasisMatrix34      m_WorldMatrix;       //  +0x20
    BasisMatrix34      m_TransposedMatrix;  //  +0x60
};

//  The 16-byte native container descriptor the builder appends query
//  records into ({buffer, count, capacity, flags} words).
struct CollisionQueryContainer
{
    CollisionQueryRecord *m_Data;           //  +0x00
    int                   m_Count;          //  +0x04
    int                   m_Capacity;       //  +0x08
    uint32_t              m_Flags;          //  +0x0C
};

struct ProbeContactRecord;
class CachedProbe;

//  CollisionProbe-side free helpers ported with the query subsystem.
uint32_t*               _8BC5C0(uint32_t* listHeader); //  @8BC5C0 (untag word list)
uint32_t*               _8BC5E0(uint32_t* cachedProbe); //  @8BC5E0 (CachedProbe init)
void                    _8BD820(uint32_t* descriptor); //  @8BD820 (list shrink)
bool                    _8BDFB0(); //  @8BDFB0 (simplex validity leaf)
void                    _8BE240(Vector4f* out, int slotIndex); //  @8BE240 (best simplex point)
bool                    _8BEDC0(ProbeContactRecord* record, const float* matAOut, const float* matAIn, const float* matBOut, const float* matBIn); //  @8BEDC0 (hull test)
Vector4f*               _8BF670(Vector4f* outB, Vector4f* outA, const Vector4f* weights); //  @8BF670 (combo point)

class CollisionProbe : public Node
{
    friend class Scene;
    friend class Node; // ResolveObjectUsingProbe_Impl reads m_Updated/m_CachedProbes

    struct ProbeInfo
    {
        std::vector<Probe*>*m_HintVolumesList;
        CollisionSphere    *m_HintSphere;
    };

    //  Native CachedProbe layout (0x30 bytes): two native list containers
    //  {buffer,count,capacity,flags} followed by owner, mask/surface word,
    //  next link and the collision sphere. Node::_88F1E0 & 0x892080 write a
    //  native pair list straight into this object, so the old std::vector
    //  members here were overwritten and corrupted. Using the native container
    //  words keeps both the raw @8B8720 accesses and _88F1E0 consistent.
    struct CachedProbe 
    {
        int32_t           m_PairList[4];
        int32_t           m_HullList[4];
        Node               *m_Owner;
        int                 field_18;
        CachedProbe        *m_Next;
        CollisionSphere    *m_ColSphere;
    };

protected:
    //  NATIVE LAYOUT.  Every member offset below is pinned to the address the
    //  native code uses (resolved from the accessor bodies, list below), so
    //  script-side raw `(char*)probe + 0xNN` reads/writes land on the field
    //  native means.  Native stores its four node containers as 20-byte
    //  {buffer,count,capacity,flags,owner} descriptors while the port uses
    //  std::vector (12 bytes), hence the explicit padding words.
    //
    //  Native accessors pinning this layout:
    //    +0x50/+0x60/+0x70  GetResolvedPos @91CC90 / GetContactPos @91CD80 /
    //                       GetClosestNormal @496C60 (three vec4 copies)
    //    +0x80/+0x84/+0x88  GetClosestNode @4A0C70 / GetRealNode @4A66A0 /
    //                       GetClosestCollisionVolume @89AA70
    //    +0x8C              GetMinDistance @501090
    //    +0x90              GetTouchingNodes @8B5A70 (lea 0x90)
    //    +0xA4/+0xA8/+0xAC  GetSurfaceID @917860 / GetMaterialID @4A66B0 /
    //                       GetFieldOnFace_Impl @8B5B40
    //    +0xB0/+0xB4        GetAngle @91CE60 / SetRadius @571A00
    //    +0xBC              ResetIgnoreList @8BC630 (count word of container)
    //    +0xC8/+0xCC        Get/SetDynamicMask @8B5AA0 / Get/SetUserMask @8B5AB0
    //    +0xD0              ClearCache_Impl @8B6130 (cached-probe head)
    //    +0xD4              GetNodes @8B5A60 (lea 0xd4)
    //    +0xE8/+0xEC        SetCollisionMask @4A0C90 / SetLineMode @571A60
    //    +0xF0/+0xF4/+0xF8  SetLineThickness @4A0C80 / SetLineWidthHeight @810A30
    //    +0x100             SetLocalDirection @4A66C0 (probe local direction)
    //    +0x118/+0x11C/+0x120 Get/SetHintNode @8B5AD0 + @4CF0B0 / hint volume /
    //                       optimistic-mode byte @8B5AF0 + @571A50 (also the
    //                       words ScriptFieldsOp / Helper_580FD0 mirror params
    //                       0x300/0x304 into)
    Vector4f                m_ResolvedPos;          //  +0x050
    Vector4f                m_ContactPos;           //  +0x060
    Vector4f                m_ClosestNormal;        //  +0x070
    Node                   *m_ClosestNode;          //  +0x080
    Node                   *m_RealNode;             //  +0x084
    int                     m_ClosestCollisionVolume;   //  +0x088
    float                   m_MinDistance;          //  +0x08C
    std::vector<Node*>      m_TouchingNodes;        //  +0x090 (native 0x90..0xA3)
    int                     field_A0;               //  +0x09C (native container tail)
    int                     field_A4;               //  +0x0A0 (native container owner)
    int                     m_SurfaceID;            //  +0x0A4
    int                     m_MaterialID;           //  +0x0A8
    int                     field_AC;               //  +0x0AC GetFieldOnFace word
    float                   m_Angle;                //  +0x0B0
    float                   m_Radius;               //  +0x0B4
    std::vector<Node*>      m_IgnoredNodes;         //  +0x0B8 (native 0xB8..0xC7)
    int                     field_C4;               //  +0x0C4 (native container tail)
    int                     m_DynamicMask;          //  +0x0C8
    int                     m_UserMask;             //  +0x0CC
    CachedProbe            *m_CachedProbes;         //  +0x0D0
    std::vector<Node*>      m_Nodes;                //  +0x0D4 (native 0xD4..0xE7)
    int                     field_E4;               //  +0x0E0 (native container tail)
    int                     field_E8;               //  +0x0E4 (native container owner)
    int                     m_CollisionMask;        //  +0x0E8
    int                     m_LineMode;             //  +0x0EC
    float                   m_LineThickness;        //  +0x0F0
    float                   m_LineWidth;            //  +0x0F4
    float                   m_LineHeight;           //  +0x0F8
    bool                    m_Updated;              //  +0x0FC (reset to 1 by the ctor)
    Vector4f                m_LocalDirection;       //  +0x100 .. +0x10F
    int                     field_110;              //  +0x110
    int                     field_114;              //  +0x114
    Node                   *m_HintNode;              //  +0x118
    int                     m_HintCollisionVolume;  //  +0x11C
    char                    m_OptimisticMode;       //  +0x120

    //  Compile-time layout guard, defined in CollisionProbe.cpp: static_asserts
    //  pin every member to the native offset so the raw `(char*)probe + 0xNN`
    //  stores in TOD1/scripts cannot silently hit the wrong field. Never called.
    static void             AssertNativeLayout();

public:
    CollisionProbe(int, float); // @8BA600

    const float             GetRadius() const;  //  @4ADB40
    void                    SetRadius(const float radius);  //  @571A00
    const float             GetAngle() const;   //  @91CE60
    void                    SetAngle(const float angle);    //  @571A20
    const int               GetDynamicMask() const; //  @8B5AA0
    void                    SetDynamicMask(const int mask); //  @522FC0
    const int               GetUserMask() const;    //  @8B5AB0
    void                    SetUserMask(const int mask);    //   @8B5AC0
    std::vector<Node*>&     GetNodes();   //  @8B5A60
    std::vector<Node*>&     GetTouchingNodes(); //  @8B5A70
    Node*                   GetClosestNode();   //  @4A0C70
    const int               GetClosestCollisionVolume() const;  //  @89AA70
    Node*                   GetRealNode();  //  @4A66A0
    void                    GetClosestNormal(Vector4f& outNormal) const;    //  @496C60
    void                    GetResolvedPos(Vector4f& outPos) const; //  @91CC90
    void                    GetContactPos(Vector4f& outPos) const;  //  @91CD80
    const float             GetMinDistance() const; //  @501090
    const int               GetSurfaceID() const;   //  @917860
    const int               GetMaterialID() const;  //  @4A66B0
    const int               GetCollisionFlags() const;  //  @8B5A80
    Node*                   GetHintNode();  //  @8B5AD0
    void                    SetHintNode(Node* node);    //  @4CF0B0
    const int               GetHintCollisionVolume() const; //  @8B5AE0
    void                    SetHintCollisionVolume(const int hintcoll); //  @571A40
    const bool              IsOptimisticMode() const;   //  @8B5AF0
    void                    SetOptimisticMode(const bool mode); //  @571A50

    bool                    _8B6050(AuxQuadTree* entry);    //  @8B6050
    CachedProbe*            _8B5FB0(); //  @8B5FB0 (CachedProbe allocator)
    void                    _8B60D0(CachedProbe* probe); //  @8B60D0 (CachedProbe release)
    bool                    _8B5C30(const Vector4f& centre, const Vector4f& probePos) const; //  @8B5C30 (angle cull)
    bool                    _8B5E40(AuxQuadTree* entry, const Vector4f& probePos) const; //  @8B5E40 (distance/angle cull)
    void                    Update(int* args);  //  @8BDC60
    void                    Update_Impl(const bool updateForLine, const Vector4f& vec1, const Vector4f& vec2);  //  @8B62B0
    void                    UpdateForLine(int* args);   //  @8BDC80
    void                    IsLineColliding(int* args); //  @8BDB60
    bool                    IsLineColliding_Impl(const int, const Vector4f& vec1, const Vector4f& vec2);    //  @8B7000
    void                    sGetClosestNode(int* args);  //  @8BDBE0
    bool                    GetClosestNode_Impl(const int, const Vector4f& vec1, const Vector4f& vec2);  //  @8B8720
    void                    GetFieldOnFace(int* args);  //  @8BB200
    const int               GetFieldOnFace_Impl(const int face) const;  //  @8B5B40
    void                    SetLineMode(int* args); //  @571A60
    void                    SetLineThickness(int* args);    //   @4A0C80
    void                    SetLineWidthHeight(int* args);    //  @810A30
    void                    SetCollisionMask(int* args);    //  @4A0C90
    void                    IgnoreNode(int* args);  //  @8BDB40
    void                    IgnoreNode_Impl(Node* node);    //  @8BDAD0
    void                    RemoveIgnoreNode(int* args);    //  @8BD800
    void                    RemoveIgnoreNode_Impl(Node* node);  //  @891D20
    void                    ResetIgnoreList();  //  @8BC630
    void                    Reset(int* args);   //  @8BDCA0
    void                    Reset_Impl();   //  @8B61D0
    void                    ClearCache(int* args);  //  @8BDB50
    void                    ClearCache_Impl();  //  @8B6130
    void                    ClearCacheLine(int* args);  //  @883EC0

    static std::vector<CollisionProbe*> ProbesList; // @A3DD4C
    static unsigned int     CachedProbes; // @A3DE48

    static void             Register(); // @8BA830
    static CollisionProbe*  Create(); // @8BDEA0
};

extern EntityType*          tCollisionProbe; // @A3DE38

ASSERT_CLASS_SIZE(CollisionProbe, 292);
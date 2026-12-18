#pragma once
#include "Node.h"

class AnimSlot;
class MotionLayer;
class MotionAnimSlot;

//  Purpose: one sampled pivot transform in the animation command buffer
//  (@904B30/@906540/@9067E0): position xyz at +0x00 and orientation at
//  +0x10, 32 bytes total. The 'used' flag is the low byte of Position.a
//  (@+0x0C), which the sampling helpers set without touching the rest of
//  the float; the position submitted to nodes always uses a = 0.
struct AnimPivotRecord
{
    Vector4f                    Position;   //  +0x00
    Orientation                 Orientation;    //  +0x10

    uint8_t&                    Used() { return reinterpret_cast<uint8_t*>(&Position.a)[0]; }
    uint8_t                     Used() const { return reinterpret_cast<const uint8_t*>(&Position.a)[0]; }
};

//  Purpose: the 16-byte command-buffer container descriptor
//  {data, count, capacity, flags} that @904B30 (re)allocates and that
//  Character/AnimLayer fill with AnimPivotRecords for one frame's
//  forced animation update. Flags starts at 0x22B07 (low byte =
//  SCRATCHPAD allocator for @478180, owned bit 0x100 clear) exactly as
//  the native stack descriptors are initialised at @90FFF0/@902440.
struct AnimCommandBuffer
{
    AnimPivotRecord            *Data;
    int32_t                     Count;
    int32_t                     Capacity;
    uint32_t                    Flags;

    AnimCommandBuffer();

    //  Purpose: release the buffer through @477CB0 when the owned bit
    //  (0x100) is set, mirroring the native teardown at every caller.
    void                        Release();
};

//  Purpose: (re)allocate an AnimCommandBuffer's record array to its
//  Capacity word in 32-byte records (@904B30, ECX = buffer). Called by
//  Character::ForceAnimationUpdate_Impl and AnimLayer::CalcGamePivotData
//  before sampling a frame's pivot transforms into the buffer.
void _904B30(AnimCommandBuffer* buffer);   //  @904B30

class AnimLayer : public Node
{
protected:
    struct GamePivotInfo
    {
        Vector4f        m_Position;     //  NOTE: the original stores the 'used' flag in .a.
        Orientation     m_Orientation;
        bool            m_Used;

        inline GamePivotInfo()
            : m_Position(), m_Orientation(), m_Used(false)
        {
        }
    };

    struct TargetData
    {
        AssetLoader             TargetAsset;
        uint32_t                LoopMode;
        std::vector<uint32_t>   PhysAttachmentsList;    //  NOTE: index - phys. attachment index, value - bone index.
        float                 PlayPos;
        uint16_t                field_20;
        uint16_t                field_22;
        uint32_t                field_24;

        inline TargetData()
        {
            MESSAGE_CLASS_CREATED(TargetData);

            LoopMode = 0;
            PlayPos = 0.f;
            field_20 = 0;
            field_22 = 0;
            field_24 = 0;
        }
        ~TargetData();  //  @905610
        TargetData(AssetLoader& animation, const uint32_t loopMode, const std::vector<uint32_t>& physAttachmentsList);  //  @906C10

        //  Purpose: sample this cross target's animation asset into the
        //  command-buffer records for the given LOD phys-attachment
        //  indices (native @906540, ECX = this TargetData). Called by
        //  CalcGamePivotData for each cross target before blending.
        void                        Sample(const int* lodIndices, int lodCount, AnimCommandBuffer* buffer);   //  @906540

        inline TargetData(TargetData& rhs)
        {
            MESSAGE_CLASS_CREATED(TargetData);

            TargetAsset = rhs.TargetAsset;
            LoopMode = rhs.LoopMode;
            PhysAttachmentsList = rhs.PhysAttachmentsList;
            PlayPos = rhs.PlayPos;
            field_20 = rhs.field_20;
            field_22 = rhs.field_22;
            field_24 = rhs.field_24;
        }
    };

    Vector4f                    GamePivotPosition;    //  NOTE: this and below could be 'GamePivotAbsolutePosition/Orientation'.
    Orientation                 GamePivotOrientation;
    Vector4f                    Pos_1;
    AnimSlot                   *TargetAnimNode_1;
    AnimSlot                   *TargetAnimNode_2;
    union
    {
        struct
        {
            unsigned Playing : 1;
            unsigned Looping : 1;
            unsigned Freeze : 1;
            unsigned StallFirstFrame : 1;
            unsigned _4 : 1;
            unsigned _5 : 1;
            unsigned _6 : 1;
            unsigned _7 : 1;
            unsigned _8 : 1;
            unsigned _9 : 1;
            unsigned _10 : 1;
            unsigned _11 : 1;
            unsigned _12 : 1;
            unsigned _13 : 1;
            unsigned _14 : 1;
            unsigned _15 : 1;
            unsigned _16 : 1;
            unsigned _17 : 1;
            unsigned _18 : 1;
            unsigned _19 : 1;
            unsigned _20 : 1;
            unsigned _21 : 1;
            unsigned _22 : 1;
            unsigned _23 : 1;
            unsigned _24 : 1;
            unsigned _25 : 1;
            unsigned _26 : 1;
            unsigned _27 : 1;
            unsigned _28 : 1;
            unsigned _29 : 1;
            unsigned _30 : 1;
        };
    }                           Flags;
    float                       SpeedMultiplier;
    float                       CrossBlendFactor;
    float                       CrossBlendSpeed;
    uint32_t                    TargetAnimationNodeIndex; // NOTE: which of 'TargetAnim_Entity' to use.
    float                     Weight;
    MotionLayer                *MotionLayerNode;
    uint32_t                    Event;
    uint32_t                    BlendFinishedEvent;
    union
    {
        struct
        {
            unsigned Target1 : 1;
            unsigned Target2 : 1;
        };
    }                           OverrideTarget;
    Vector4f                    GamePivotPos_1;
    Vector4f                    GamePivotPos_2;
    union
    {
        struct
        {
            unsigned Target1 : 1;
            unsigned Target2 : 1;
        };
    }                           ClearOverrideTargetOnBlendFinished;

    TargetData                  CrossTargets[2];

    std::vector<GamePivotInfo>  GamePivotList;
    float                     field_134;
    float                     field_138;
    float                     field_13C;
    float                     field_140;

protected:
    void                        BindTarget(unsigned index, AnimSlot* target);
    void                        BlendTo_Impl(AnimSlot* animSlot, const uint32_t event); //  @903C20

public:
    AnimLayer();    //  @902F90
    virtual ~AnimLayer();   //  @905670

    const bool                  IsPlaying() const;   //  @900FA0
    void                        SetIsPlaying(const bool playing);   //  @901050
    const bool                  IsLooping() const;  //  @900FC0
    void                        SetIsLooping(const bool loop);  //  @900FD0
    const bool                  IsFrozen() const;   //  @901020
    void                        SetIsFrozen(const bool frozen); //  @5010E0
    const uint32_t              GetTargetAnim() const;  //  @9010A0
    void                        SetTargetAnim(const uint32_t targetAnim);   //  @9010B0
    const float               GetWeight() const;  //  @916DF0
    void                        SetWeight(const float weight);    //  @5AB060
    Node*                       GetCrossTarget1() const;  //    @4A0C70
    void                        SetCrossTarget1(AnimSlot* target); //  @903560
    Node*                       GetCrossTarget2() const;  //  @4A66A0
    void                        SetCrossTarget2(AnimSlot* target);  //  @9037F0
    const float               GetPlayPos1() const;    //  @900FB0
    void                        SetPlayPos1(const float playpos); //  @9017A0
    //  Port: advance the active cross target by elapsed time (the native
    //  VM update does this; the port had no equivalent, leaving bound
    //  clips frozen at play position 0).
    void                        AdvancePlayPosition(const float dt);
    const float               GetPlayPos2() const;    //  @68B210
    void                        SetPlayPos2(const float playpos); //  @9018F0
    const float               GetCrossBlendFactor() const;    //  @5A1D40
    void                        SetCrossBlendFactor(const float crossblendfactor);    //  @901A30
    const float               GetCrossBlendSpeed() const; //  @8D50E0
    void                        SetCrossBlendSpeed(const float crossblendspeed);  //  @501140
    const float               GetTargetCrossBlendFactor() const;  //  @901030
    void                        SetTargetCrossBlendFactor(const float crossblendfactor);  //  @50B460
    const uint32_t              GetEvent() const;   //  @917860
    void                        SetEvent(const uint32_t event); //  @501180
    const uint32_t              GetBlendFinishedEvent() const;  //  @4A66B0
    void                        SetBlendFinishedEvent(const uint32_t event);    //  @5011A0
    const bool                  ShouldStallFirstFrame() const;  //  @9010E0
    void                        SetShouldStallFirstFrame(const bool enabled);   //  @9010F0
    Node*                       GetTargetAnimNode() const;    //  @50B490
    Node*                       GetBlendInAnimNode() const; //  @50B490
    Node*                       GetBlendOutAnimNode() const;    //  @50B4B0
    MotionLayer*                GetMotionLayer() const; //  @9262A0
    void                        SetMotionLayer(MotionLayer* node); //  @5011C0
    const bool                  OverrideTarget1() const;  //  @901110
    void                        SetOverrideTarget1(const bool shouldoverride);    //  @901120
    const bool                  OverrideTarget2() const;    //  @901170
    void                        SetOverrideTarget2(const bool shouldoverride);  //  @901180
    void                        GetOverrideGamePivotPos1(Vector4f& pos) const;  //  @9012B0
    void                        SetOverrideGamePivotPos1(const Vector4f& pos);  //  @901310
    void                        GetOverrideGamePivotPos2(Vector4f& pos) const;  //  @9012E0
    void                        SetOverrideGamePivotPos2(const Vector4f& pos);  //  @901380
    const bool                  GetClearOverrideTarget1OnBlendFinished() const; //  @9015B0
    void                        SetClearOverrideTarget1OnBlendFinished(const bool clearoverride); //  @9015C0
    const bool                  GetClearOverrideTarget2OnBlendFinished() const; //  @901610
    void                        SetClearOverrideTarget2OnBlendFinished(const bool clearoverride); //  @901620
    const float               GetSpeedMultiplier() const; //  @501090
    void                        SetSpeedMultiplier(const float mult); //  @5010A0

    void                        Play(uint32_t* args);   //  @905780
    void                        BlendTo(uint32_t* args);    //  @9057A0
    void                        SetBlendFinishedEventScripted(uint32_t* args);  //  @901700
    void                        Stop(uint32_t* args);   //  @904A90
    void                        SyncToPrevious(uint32_t* args); //  @904AD0
    void                        SetPlayPos(uint32_t* args); //  @904B10
    void                        GetPlayPos(float* args);  //  @9016D0
    void                        GetVelocity(uint32_t* args);    //  @50D240
    void                        GetGamePivotStartPos(float* args) const;    //  @9054B0
    void                        GetGamePivotEndPos(float* args) const;    //  @905520
    void                        GetGamePivotStartOrient(float* args) const;   //  @905550
    void                        GetGamePivotEndOrient(float* args) const; //  @9055B0
    void                        GetOverrideBlendOut(uint32_t* args) const;  //  @9011D0
    void                        GetOverrideBlendIn(uint32_t* args) const;   //  @901210
    void                        SetOverrideBlendOut(uint32_t* args);    //  @901250
    void                        SetOverrideBlendIn(uint32_t* args); //  @901280
    void                        ClearBlendOutOverrideOnBlendFinished(uint32_t* args);   //  @901670
    void                        ClearBlendInOverrideOnBlendFinished(uint32_t* args);    //  @9016A0
    void                        GetOverrideBlendOutPos(float* args) const;    //  @9013F0
    void                        GetOverrideBlendInPos(float* args) const; //  @901470
    void                        SetOverrideBlendOutPos(float* args);  //  @9014F0
    void                        SetOverrideBlendInPos(float* args);   //  @901550

    void                        GetGamePivotPos(Vector3f& outPos) const;    //  @901730 //  NOTE: native copies exactly 3 dwords ([this+0x50..0x58], GamePivotPos_1.xyz) -- the out argument is a vec3f, not vec4f (contrast GetGamePivot @901EC0, same source block, which copies 4).
    void                        GetGamePivot(Vector4f& outPos) const;   //  @901EC0
    void                        GetGamePivotOrientA(Orientation& outOrient) const;  //  @901EF0
    void                        GetGamePivotOrient(Orientation& outOrient) const;   //  @901750
    void                        GetLoopMode(int& outLoopMode) const;    //  @901770

    void                        CalcAndSetGamePivot(int* args); //  @905660

    //  Purpose: append this layer's blended pivot transforms to the
    //  character's frame command buffer (native @902F20). Called by
    //  Character::ForceAnimationUpdate_Impl for every AnimLayer child
    //  with Weight > 0 before the buffer is submitted to the phys
    //  attachment nodes.
    void                        AppendToAnimBuffer(const int* lodIndices, int lodCount, AnimCommandBuffer* buffer);    //  @902F20

private:
    void                        CalcAndSetGamePivot_Impl(); //  @902A00
    void                        CalcGamePivotData(const int* lodIndices, int lodCount, AnimCommandBuffer* buffer);   //  @902440
    void                        SetTargetCrossBlendFactor_Impl(const float factor);   //  @901A30
    void                        GetVelocity_Impl(Vector4f& velocity) const; //  @901B30
    void                        GetGamePivotEndPos_Impl(Vector4f& pivotPos) const;    //  @9053D0
    void                        Play_Impl(AnimSlot* animSlot, const uint32_t event);    //  @903A80

public:
    static void                 Register(); //  @903E60

private:
    static AnimLayer*           Create(AllocatorIndex); //  @905740
};

extern EntityType* tAnimLayer;  //  @A3E10C

ASSERT_CLASS_SIZE(AnimLayer, 324);
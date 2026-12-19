#include "AnimLayer.h"
#include "TruthType.h"
#include "AssetManager.h"
#include "AnimSlot.h"
#include "IntegerType.h"
#include "NumberType.h"
#include "VectorType.h"
#include "TransactionBuffer.h"
#include "Character.h"
#include "BuiltinType.h"
#include <cstdlib>
#include <cstring>

EntityType* tAnimLayer;

namespace
{
    //  The game pivot attachment index and the attachment node list are
    //  protected Character members. This derived accessor exposes them without
    //  touching Character.h.
    class CharacterAccessor : public Character
    {
    public:
        static int GetGamePivotPhysAttachmentIndex(const Character* character)
        {
            const int index = ((const CharacterAccessor*)character)->m_Flags_1.GamePivotPhysAttachmentIndex;
            return index == 0x7F ? -1 : index;
        }

        static Node* GetPhysAttachment(const Character* character, const int index)
        {
            const std::vector<Node*>& attachments = ((const CharacterAccessor*)character)->m_PhysAttachments;
            if (index < 0 || index >= (int)attachments.size())
                return nullptr;

            return attachments[index];
        }
    };

    //  Purpose: resolve the node's parent Character (the @901E90 walk:
    //  m_Parent at +0x40, script-entity type chain to tCharacter).
    //  Called by the game-pivot helpers to read the parent character's
    //  game pivot attachment index; returns nullptr when not a Character.
    Character* ParentCharacterOf(const Node* node)
    {
        if (!node || !node->m_Parent)
            return nullptr;

        EntityType* scriptEntity = node->m_Parent->m_ScriptEntity;
        while (scriptEntity && scriptEntity != tCharacter)
            scriptEntity = scriptEntity->Parent;

        return scriptEntity == tCharacter ? (Character*)node->m_Parent : nullptr;
    }

    //  Purpose: merge two sampled pivot buffers into dest over the LOD
    //  phys-attachment indices (@9067E0): records used by only one side
    //  are copied whole, records used by both are position-lerped and
    //  orientation-slerped (@46C070) by factor, and records used by
    //  neither are marked unused. Called by CalcGamePivotData to blend
    //  the two cross targets and to weight-merge a layer into the
    //  character's frame buffer. Dest may alias either source.
    //  Port-side guard: out-of-range indices are skipped where the
    //  native code indexes the record arrays unchecked.
    void MergeAnimBuffers(const AnimCommandBuffer* first, const AnimCommandBuffer* second, const float factor,
                          AnimCommandBuffer* dest, const int* lodIndices, const int lodCount)
    {
        for (int lodIndex = 0; lodIndex < lodCount; ++lodIndex)
        {
            const int index = lodIndices[lodIndex];
            if (index < 0 || index >= dest->Count || !dest->Data)
                continue;

            const bool firstUsed = first->Data && index < first->Count && first->Data[index].Used();
            const bool secondUsed = second->Data && index < second->Count && second->Data[index].Used();
            AnimPivotRecord& destRecord = dest->Data[index];

            if (!firstUsed && !secondUsed)
            {
                destRecord.Used() = 0;
                continue;
            }

            if (firstUsed && !secondUsed)
            {
                destRecord = first->Data[index];
                continue;
            }

            if (!firstUsed && secondUsed)
            {
                destRecord = second->Data[index];
                continue;
            }

            const AnimPivotRecord& firstRecord = first->Data[index];
            const AnimPivotRecord& secondRecord = second->Data[index];

            //  Read both sides before writing dest, which may alias first.
            const Vector4f firstPos = firstRecord.Position;
            const Vector4f secondPos = secondRecord.Position;
            const Orientation firstOrient = firstRecord.Orientation;
            const Orientation secondOrient = secondRecord.Orientation;

            if (factor > 0.9999f)
            {
                destRecord.Position.x = secondPos.x;
                destRecord.Position.y = secondPos.y;
                destRecord.Position.z = secondPos.z;
                destRecord.Orientation = secondOrient;
            }
            else if (factor >= 0.0001f)
            {
                const float firstWeight = 1.f - factor;
                destRecord.Position.x = secondPos.x * factor + firstPos.x * firstWeight;
                destRecord.Position.y = secondPos.y * factor + firstPos.y * firstWeight;
                destRecord.Position.z = secondPos.z * factor + firstPos.z * firstWeight;

                //  @46C070: quaternion slerp, symmetric under component
                //  permutation (see AnimationAsset::GetPivotInformation_Impl).
                const DirectX::XMVECTOR firstVec = DirectX::XMVectorSet(firstOrient.w, firstOrient.x, firstOrient.y, firstOrient.z);
                const DirectX::XMVECTOR secondVec = DirectX::XMVectorSet(secondOrient.w, secondOrient.x, secondOrient.y, secondOrient.z);
                destRecord.Orientation = Orientation(DirectX::XMQuaternionSlerp(firstVec, secondVec, factor));
            }
            else
            {
                destRecord.Position.x = firstPos.x;
                destRecord.Position.y = firstPos.y;
                destRecord.Position.z = firstPos.z;
                destRecord.Orientation = firstOrient;
            }

            destRecord.Used() = 1;
        }
    }
}

AnimCommandBuffer::AnimCommandBuffer() : Data(nullptr), Count(0), Capacity(0), Flags(0x22B07)
{
}

void AnimCommandBuffer::Release()
{
    if (Data && (Flags & 0x100))
        MemoryManager::ReleaseMemory(Data, false);    //  @477CB0
    Data = nullptr;
}

//  Purpose: (re)allocate the command buffer's 32-byte record array to
//  its Capacity word (@904B30, ECX = buffer). Called by
//  Character::ForceAnimationUpdate_Impl for the frame buffer and by
//  AnimLayer::CalcGamePivotData for its two scratch buffers. Operates
//  on the {data, count, capacity, flags} descriptor: when the buffer
//  is not allocator-owned (flags & 0x100 clear) it allocates
//  capacity*0x20 via @478180 (allocator id = flags low byte), copies
//  the count live records over and adopts the new block (the old
//  block is abandoned, never freed); when owned it reallocs via
//  @477D10, resetting to the alloc-failed state (flags |= 0x400,
//  count/capacity zeroed, @475380 tail) on a null result.
//  Port-side guard: the copy is skipped when there is no old block.
void _904B30(AnimCommandBuffer* buffer)
{
    const uint32_t flags = buffer->Flags;

    if (flags & 0x100)
    {
        if (!buffer->Data)
        {
            buffer->Data = (AnimPivotRecord*)MemoryManager::AllocateByType(
                (AllocatorIndex)(flags & 0xff), (size_t)buffer->Capacity * 0x20);  //  @478180
            if (!buffer->Data)
            {
                buffer->Flags |= 0x400;
                buffer->Capacity = 0;
                buffer->Count = 0;
            }
            return;
        }

        buffer->Data = (AnimPivotRecord*)MemoryManager::Realloc(buffer->Data, (size_t)buffer->Capacity * 0x20, false);   //  @477D10
        if (buffer->Capacity != 0 && !buffer->Data)
        {
            //  Tail jump @475380: null buffer => alloc-failed reset.
            buffer->Flags |= 0x400;
            buffer->Capacity = 0;
            buffer->Count = 0;
        }
        return;
    }

    buffer->Flags = flags | 0x100;
    AnimPivotRecord* const newData = (AnimPivotRecord*)MemoryManager::AllocateByType(
        (AllocatorIndex)(flags & 0xff), (size_t)buffer->Capacity * 0x20);  //  @478180
    if (!newData)
    {
        buffer->Data = nullptr;
        buffer->Capacity = 0;
        buffer->Count = 0;
        buffer->Flags |= 0x400;
        return;
    }

    if (buffer->Data && buffer->Count > 0)
        memcpy(newData, buffer->Data, (size_t)buffer->Count * 0x20);
    buffer->Data = newData;
}

AnimLayer::AnimLayer() : Node(NODE_MASK_EMPTY), Flags{}, CrossBlendSpeed(0.f),
    field_134(0.f), field_138(0.f), field_13C(0.f), field_140(0.f)
{
    MESSAGE_CLASS_CREATED(AnimLayer);

    GamePivotOrientation = BuiltinType::Orient;
    TargetAnimationNodeIndex = 1;
    BlendFinishedEvent = -1;
    Event = -1;
    Flags.StallFirstFrame = true;
    TargetAnimNode_1 = nullptr;
    TargetAnimNode_2 = nullptr;
    MotionLayerNode = 0;
    Weight = 0;
    SpeedMultiplier = 1;
    CrossBlendFactor = 0;
    OverrideTarget.Target1 = false;
    OverrideTarget.Target2 = false;
    ClearOverrideTargetOnBlendFinished.Target1 = false;
    ClearOverrideTargetOnBlendFinished.Target2 = false;
}

AnimLayer::~AnimLayer()
{
    MESSAGE_CLASS_DESTROYED(AnimLayer);
}

const bool AnimLayer::IsPlaying() const
{
    return Flags.Playing;
}

void AnimLayer::SetIsPlaying(const bool playing)
{
    const bool isplaying = Flags.Playing;

    if (Flags.Playing != playing)
        StoreProperty(10, &isplaying, tTRUTH);

    Flags.Playing = playing;
}

const bool AnimLayer::IsLooping() const
{
    return Flags.Looping;
}

void AnimLayer::SetIsLooping(const bool loop)
{
    const bool loopflag = Flags.Looping;

    if (loop != loopflag)
        StoreProperty(11, &loopflag, tTRUTH);

    Flags.Looping = loop;
}

const bool AnimLayer::IsFrozen() const
{
    return Flags.Freeze;
}

void AnimLayer::SetIsFrozen(const bool frozen)
{
    const bool isfrozen = Flags.Freeze;

    if (frozen != isfrozen)
        StoreProperty(12, &isfrozen, tTRUTH);

    Flags.Freeze = frozen;
}

const uint32_t AnimLayer::GetTargetAnim() const
{
    return TargetAnimationNodeIndex;
}

void AnimLayer::SetTargetAnim(const uint32_t targetAnim)
{
    if (TargetAnimationNodeIndex != targetAnim)
        StoreProperty(13, &TargetAnimationNodeIndex, tINTEGER);

    TargetAnimationNodeIndex = targetAnim;
}

void AnimLayer::GetGamePivotPos(Vector3f& outPos) const
{
    //  Native @901730 copies only xyz from GamePivotPos_1 (+0x50..0x58).
    outPos.x = GamePivotPos_1.x;
    outPos.y = GamePivotPos_1.y;
    outPos.z = GamePivotPos_1.z;
}

void AnimLayer::GetGamePivot(Vector4f& outPos) const
{
    outPos = GamePivotPosition;
}

void AnimLayer::GetGamePivotOrientA(Orientation& outOrient) const
{
    outOrient = GamePivotOrientation;
}

void AnimLayer::GetGamePivotOrient(Orientation& outOrient) const
{
    outOrient = GamePivotOrientation;
}

void AnimLayer::GetLoopMode(int& outLoopMode) const
{
    outLoopMode = TargetAnimationNodeIndex == 1 ? TargetAnimNode_1->LoopMode : TargetAnimNode_2->LoopMode;
}

// Keep the selected slot and its attachment map together when starting
// playback, cross-fading, or clearing either side of the blend.
void AnimLayer::BindTarget(unsigned index, AnimSlot* target)
{
    AnimSlot*& slot = index ? TargetAnimNode_2 : TargetAnimNode_1;
    if (target != slot)
        StoreProperty(15 + index, &slot, tEntity);
    slot = target;
    if (!slot)
    {
        CrossTargets[index] = TargetData();
        return;
    }

    std::vector<uint32_t> attachments(64, (uint32_t)-1);
    const auto* asset = slot->TargetAnimation.GetAsset<AnimationAsset>();
    if (asset && m_Parent && EntityType::IsParentOf(tCharacter, m_Parent))
    {
        const auto* character = static_cast<const Character*>(m_Parent);
        const uint32_t* tracks = asset->TrackData();
        for (uint32_t bone = 0; tracks && bone < tracks[0]; ++bone)
        {
            const char* name = asset->GetBoneName(bone);
            if (!name)
                continue;
            for (unsigned i = 0; i < attachments.size(); ++i)
            {
                const Node* part = CharacterAccessor::GetPhysAttachment(character, i);
                if (part && part->m_Name && !strcmp(part->m_Name, name))
                {
                    attachments[i] = bone;
                    break;
                }
            }
        }
    }
    CrossTargets[index] = TargetData(slot->TargetAnimation, slot->LoopMode, attachments);
}

void AnimLayer::SetCrossTarget1(AnimSlot* target)
{
    BindTarget(0, target);
}

Node* AnimLayer::GetCrossTarget2() const
{
    return TargetAnimNode_2;
}

void AnimLayer::SetCrossTarget2(AnimSlot* target)
{
    BindTarget(1, target);
}

const float AnimLayer::GetPlayPos1() const
{
    return CrossTargets[0].PlayPos;
}

void AnimLayer::SetPlayPos1(const float playpos)
{
    const float currentPlayPos = CrossTargets[0].PlayPos;
    if (playpos != currentPlayPos)
        StoreProperty(17, &currentPlayPos, tNUMBER);

    if (TransactionBuffer::_A11C90 == 1.f)
    {
        field_134 = playpos;
        CrossTargets[0].PlayPos = playpos;
        if (!CrossTargets[0].LoopMode && playpos >= 1.f)
            CrossTargets[0].PlayPos = playpos - (float)(uint32_t)playpos;
    }
    else
    {
        float playPosCopy = playpos;
        if (playpos > field_134 && TargetAnimNode_1 && !TargetAnimNode_1->LoopMode)
            playPosCopy -= 1.f;

        float playPosAdjusted = ((1.f - TransactionBuffer::_A11C90) * field_134) + (TransactionBuffer::_A11C90 * playPosCopy);
        if (!TargetAnimNode_1 || TargetAnimNode_1->LoopMode)
        {
            if (playPosAdjusted >= 0.f)
            {
                if (playPosAdjusted > 1.f)
                    playPosAdjusted = 1.f;
            }
            else
            {
                playPosAdjusted = 0.f;
            }
        }
        else
        {
            while (playPosAdjusted < 0.f)
                playPosAdjusted += 1.f;
            while (playPosAdjusted > 1.f)
                playPosAdjusted -= 1.f;
        }

        CrossTargets[0].PlayPos = playPosAdjusted;
        if (!CrossTargets[0].LoopMode && playPosAdjusted >= 1.f)
            CrossTargets[0].PlayPos = playPosAdjusted - (float)(uint32_t)playPosAdjusted;
    }
}

const float AnimLayer::GetPlayPos2() const
{
    return CrossTargets[1].PlayPos;
}

void AnimLayer::AdvancePlayPosition(const float dt)
{
    if (!Flags.Playing || dt <= 0.f)
        return;

    const bool first = TargetAnimationNodeIndex == 1;
    AnimSlot* const slot = first ? TargetAnimNode_1 : TargetAnimNode_2;
    if (!slot)
        return;

    TargetData& target = CrossTargets[first ? 0 : 1];
    AnimationAsset* const asset = slot->TargetAnimation.GetAsset<AnimationAsset>();
    if (!asset || asset->FramesTotal <= 1)
        return;

    //  PlayPos is normalized to one clip length (SetPlayPos1 wraps it the
    //  same way). Assume the authored 30 Hz sample rate when converting
    //  elapsed seconds to normalized position.
    float pos = target.PlayPos + dt * slot->Speed * 30.f / (float)asset->FramesTotal;
    if (target.LoopMode == 0)
    {
        while (pos >= 1.f)
            pos -= 1.f;
        while (pos < 0.f)
            pos += 1.f;
    }
    else if (pos > 1.f)
        pos = 1.f;
    target.PlayPos = pos;
}

void AnimLayer::SetPlayPos2(const float playpos)
{
    const float currentPlayPos = CrossTargets[1].PlayPos;
    if (playpos != currentPlayPos)
        StoreProperty(18, &currentPlayPos, tNUMBER);

    if (TransactionBuffer::_A11C90 == 1.f)
    {
        field_138 = playpos;
        CrossTargets[1].PlayPos = playpos;
        if (!CrossTargets[1].LoopMode && playpos >= 1.f)
            CrossTargets[1].PlayPos = playpos - (float)(uint32_t)playpos;
    }
    else
    {
        float playPosCopy = playpos;
        if (playpos > field_138 && TargetAnimNode_2 && !TargetAnimNode_2->LoopMode)
            playPosCopy -= 1.f;

        float playPosAdjusted = ((1.f - TransactionBuffer::_A11C90) * field_138) + (TransactionBuffer::_A11C90 * playPosCopy);
        if (!TargetAnimNode_2 || TargetAnimNode_2->LoopMode)
        {
            if (playPosAdjusted >= 0.f)
            {
                if (playPosAdjusted > 1.f)
                    playPosAdjusted = 1.f;
            }
            else
            {
                playPosAdjusted = 0.f;
            }
        }
        else
        {
            while (playPosAdjusted < 0.f)
                playPosAdjusted += 1.f;
            while (playPosAdjusted > 1.f)
                playPosAdjusted -= 1.f;
        }

        CrossTargets[1].PlayPos = playPosAdjusted;
        if (!CrossTargets[1].LoopMode && playPosAdjusted >= 1.f)
            CrossTargets[1].PlayPos = playPosAdjusted - (float)(uint32_t)playPosAdjusted;
    }
}

const float AnimLayer::GetCrossBlendFactor() const
{
    return CrossBlendFactor;
}

void AnimLayer::SetCrossBlendFactor(const float crossblendfactor)
{
    if (crossblendfactor != CrossBlendFactor)
        StoreProperty(19, &CrossBlendFactor, tNUMBER);

    if (TargetAnimNode_1)
    {
        if (TargetAnimNode_2)
        {
            if (TransactionBuffer::_A11C90 == 1.f)
            {
                CrossBlendFactor = crossblendfactor;
                field_140 = crossblendfactor;
            }
            else
            {
                CrossBlendFactor = ((1.f - TransactionBuffer::_A11C90) * field_140) + (TransactionBuffer::_A11C90 * crossblendfactor);
            }
        }
        else
        {
            CrossBlendFactor = 0.f;
        }
    }
    else
    {
        if (TargetAnimNode_2)
            CrossBlendFactor = 1.f;
        else
            SetIsPlaying(false);
    }
}

const float AnimLayer::GetCrossBlendSpeed() const
{
    return CrossBlendSpeed;
}

void AnimLayer::SetCrossBlendSpeed(const float crossblendspeed)
{
    if (crossblendspeed != CrossBlendSpeed)
        StoreProperty(21, &CrossBlendSpeed, tNUMBER);

    CrossBlendSpeed = crossblendspeed;
}

const float AnimLayer::GetTargetCrossBlendFactor() const
{
    return TargetAnimationNodeIndex == 1 ? 1.f - CrossBlendFactor : CrossBlendFactor;
}

void AnimLayer::SetTargetCrossBlendFactor(const float crossblendfactor)
{
    if (TargetAnimationNodeIndex == 1)
        SetCrossBlendFactor(1.f - crossblendfactor);
    else
        SetCrossBlendFactor(crossblendfactor);
}

const uint32_t AnimLayer::GetEvent() const
{
    return Event;
}

void AnimLayer::SetEvent(const uint32_t event)
{
    StoreProperty(22, &Event, tINTEGER);
    Event = event;
}

const uint32_t AnimLayer::GetBlendFinishedEvent() const
{
    return BlendFinishedEvent;
}

void AnimLayer::SetBlendFinishedEvent(const uint32_t event)
{
    StoreProperty(23, &BlendFinishedEvent, tINTEGER);
    BlendFinishedEvent = event;
}

const bool AnimLayer::ShouldStallFirstFrame() const
{
    return Flags.StallFirstFrame;
}

void AnimLayer::SetShouldStallFirstFrame(const bool enabled)
{
    Flags.StallFirstFrame = enabled;
}

Node* AnimLayer::GetTargetAnimNode() const
{
    return TargetAnimationNodeIndex == 1 ? TargetAnimNode_1 : TargetAnimNode_2;
}

Node* AnimLayer::GetBlendInAnimNode() const
{
    return GetTargetAnimNode();
}

Node* AnimLayer::GetBlendOutAnimNode() const
{
    return TargetAnimationNodeIndex == 1 ? TargetAnimNode_2 : TargetAnimNode_1;
}

MotionLayer* AnimLayer::GetMotionLayer() const
{
    return MotionLayerNode;
}

void AnimLayer::SetMotionLayer(MotionLayer* node)
{
    MotionLayerNode = node;
}

const bool AnimLayer::OverrideTarget1() const
{
    return OverrideTarget.Target1;
}

void AnimLayer::SetOverrideTarget1(const bool shouldoverride)
{
    const bool currentOverride1 = OverrideTarget.Target1;
    if (shouldoverride != currentOverride1)
        StoreProperty(25, &currentOverride1, tTRUTH);

    OverrideTarget.Target1 = shouldoverride;
}

const bool AnimLayer::OverrideTarget2() const
{
    return OverrideTarget.Target2;
}

void AnimLayer::SetOverrideTarget2(const bool shouldoverride)
{
    const bool currentOverride2 = OverrideTarget.Target2;
    if (shouldoverride != currentOverride2)
        StoreProperty(26, &currentOverride2, tTRUTH);

    OverrideTarget.Target2 = shouldoverride;
}

void AnimLayer::GetOverrideGamePivotPos1(Vector4f& pos) const
{
    pos = GamePivotPos_1;
}

void AnimLayer::SetOverrideGamePivotPos1(const Vector4f& pos)
{
    const Vector4f& currentPos = GamePivotPos_1;
    if (currentPos != pos)
        StoreProperty(27, &currentPos, tVECTOR);

    GamePivotPos_1 = pos;
}

void AnimLayer::GetOverrideGamePivotPos2(Vector4f& pos) const
{
    pos = GamePivotPos_2;
}

void AnimLayer::SetOverrideGamePivotPos2(const Vector4f& pos)
{
    const Vector4f& currentPos = GamePivotPos_2;
    if (currentPos != pos)
        StoreProperty(28, &currentPos, tVECTOR);

    GamePivotPos_2 = pos;
}

const bool AnimLayer::GetClearOverrideTarget1OnBlendFinished() const
{
    return ClearOverrideTargetOnBlendFinished.Target1;
}

void AnimLayer::SetClearOverrideTarget1OnBlendFinished(const bool clearoverride)
{
    const bool clearOverride = ClearOverrideTargetOnBlendFinished.Target1;
    if (clearOverride != clearoverride)
        StoreProperty(29, &clearOverride, tTRUTH);

    ClearOverrideTargetOnBlendFinished.Target1 = clearoverride;
}

const bool AnimLayer::GetClearOverrideTarget2OnBlendFinished() const
{
    return ClearOverrideTargetOnBlendFinished.Target2;
}

void AnimLayer::SetClearOverrideTarget2OnBlendFinished(const bool clearoverride)
{
    const bool clearOverride = ClearOverrideTargetOnBlendFinished.Target2;
    if (clearOverride != clearoverride)
        StoreProperty(30, &clearOverride, tTRUTH);

    ClearOverrideTargetOnBlendFinished.Target2 = clearoverride;
}

const float AnimLayer::GetSpeedMultiplier() const
{
    return SpeedMultiplier;
}

void AnimLayer::SetSpeedMultiplier(const float mult)
{
    if (SpeedMultiplier != mult)
        StoreProperty(31, &SpeedMultiplier, tNUMBER);

    SpeedMultiplier = mult;
}

void AnimLayer::Play(uint32_t* args)
{
    Play_Impl((AnimSlot*)args[0], args[1]);
}

void AnimLayer::BlendTo(uint32_t* args)
{
    BlendTo_Impl((AnimSlot*)args[0], args[1]);
}

void AnimLayer::SetBlendFinishedEventScripted(uint32_t* args)
{
    StoreProperty(23, &BlendFinishedEvent, tINTEGER);
    BlendFinishedEvent = args[0];
}

void AnimLayer::Stop(uint32_t* args)
{
    const bool isPlaying = Flags.Playing;
    if (isPlaying)
        StoreProperty(10, &isPlaying, tTRUTH);

    Flags.Playing = false;
}

void AnimLayer::SyncToPrevious(uint32_t* args)
{
    if (TargetAnimationNodeIndex == 1)
        SetPlayPos1(CrossTargets[1].PlayPos);
    else
        if (TargetAnimationNodeIndex == 2)
            SetPlayPos2(CrossTargets[0].PlayPos);
}

void AnimLayer::SetPlayPos(uint32_t* args)
{
    if (TargetAnimationNodeIndex == 1)
        SetPlayPos1((float)args[0]);
    else
        SetPlayPos2((float)args[0]);
}

void AnimLayer::GetPlayPos(float* args)
{
    if (TargetAnimationNodeIndex == 1)
        *args = CrossTargets[0].PlayPos;
    else
        *args = CrossTargets[1].PlayPos;
}

void AnimLayer::GetVelocity(uint32_t* args)
{
    Vector4f velocity;
    GetVelocity_Impl(velocity);

    *(Vector4f*)args = velocity;
}

void AnimLayer::GetGamePivotStartPos(float* args) const
{
    AnimSlot* targetAnim = TargetAnimationNodeIndex == 1 ? TargetAnimNode_1 : TargetAnimNode_2;
    AnimationAsset* animationAsset = targetAnim->TargetAnimation.GetAsset<AnimationAsset>();

    Vector4f pivotPos;
    if (animationAsset && targetAnim->Flags.GamePivotIndex >= 0)
        animationAsset->GetPivotPos(pivotPos, targetAnim->Flags.GamePivotIndex, 0);

    *(Vector4f*)args = pivotPos;
}

void AnimLayer::GetGamePivotEndPos(float* args) const
{
    Vector4f pivotPos;
    GetGamePivotEndPos_Impl(pivotPos);

    *(Vector4f*)args = pivotPos;
}

void AnimLayer::GetGamePivotStartOrient(float* args) const
{
    Orientation pivotOrient;
    AnimSlot* animSlot = TargetAnimationNodeIndex == 1 ? TargetAnimNode_1 : TargetAnimNode_2;

    animSlot->GetGamePivotStartOrient(pivotOrient);

    *(Orientation*)args = pivotOrient;
}

void AnimLayer::GetGamePivotEndOrient(float* args) const
{
    Orientation pivotOrient;
    AnimSlot* animSlot = TargetAnimationNodeIndex == 1 ? TargetAnimNode_1 : TargetAnimNode_2;

    animSlot->GetGamePivotEndOrient(pivotOrient);

    *(Orientation*)args = pivotOrient;
}

void AnimLayer::GetOverrideBlendOut(uint32_t* args) const
{
    if (TargetAnimationNodeIndex == 1)
        *args = OverrideTarget.Target2;
    else
        *args = OverrideTarget.Target1;
}

void AnimLayer::GetOverrideBlendIn(uint32_t* args) const
{
    if (TargetAnimationNodeIndex == 1)
        *args = OverrideTarget.Target1;
    else
        *args = OverrideTarget.Target2;
}

void AnimLayer::SetOverrideBlendOut(uint32_t* args)
{
    if (TargetAnimationNodeIndex == 1)
        SetOverrideTarget2(*args != 0);
    else
        SetOverrideTarget1(*args != 0);
}

void AnimLayer::SetOverrideBlendIn(uint32_t* args)
{
    if (TargetAnimationNodeIndex == 1)
        SetOverrideTarget1(*args != 0);
    else
        SetOverrideTarget2(*args != 0);
}

void AnimLayer::ClearBlendOutOverrideOnBlendFinished(uint32_t* args)
{
    if (TargetAnimationNodeIndex == 1)
        SetClearOverrideTarget2OnBlendFinished(*args != 0);
    else
        SetClearOverrideTarget1OnBlendFinished(*args != 0);
}

void AnimLayer::ClearBlendInOverrideOnBlendFinished(uint32_t* args)
{
    if (TargetAnimationNodeIndex == 1)
        SetClearOverrideTarget1OnBlendFinished(*args != 0);
    else
        SetClearOverrideTarget2OnBlendFinished(*args != 0);
}

void AnimLayer::GetOverrideBlendOutPos(float* args) const
{
    if (TargetAnimationNodeIndex == 1)
        *(Vector4f*)args = GamePivotPos_2;
    else
        *(Vector4f*)args = GamePivotPos_1;
}

void AnimLayer::GetOverrideBlendInPos(float* args) const
{
    if (TargetAnimationNodeIndex == 1)
        *(Vector4f*)args = GamePivotPos_1;
    else
        *(Vector4f*)args = GamePivotPos_2;
}

void AnimLayer::SetOverrideBlendOutPos(float* args)
{
    const Vector4f& pivotPos = *(Vector4f*)args;
    if (TargetAnimationNodeIndex == 1)
        SetOverrideGamePivotPos2(pivotPos);
    else
        SetOverrideGamePivotPos1(pivotPos);
}

void AnimLayer::SetOverrideBlendInPos(float* args)
{
    const Vector4f& pivotPos = *(Vector4f*)args;
    if (TargetAnimationNodeIndex == 1)
        SetOverrideGamePivotPos1(pivotPos);
    else
        SetOverrideGamePivotPos2(pivotPos);
}

void AnimLayer::SetTargetCrossBlendFactor_Impl(const float factor)
{
    if (CrossBlendFactor != factor)
        StoreProperty(19, &CrossBlendFactor, tNUMBER);

    if (TargetAnimNode_1)
    {
        if (TransactionBuffer::_A11C90 == 1)
        {
            CrossBlendFactor = factor;
            field_140 = factor;
        }
        else
            CrossBlendFactor = ((1 - TransactionBuffer::_A11C90) * field_140) + (TransactionBuffer::_A11C90 * factor);
    }
    else
    {
        if (TargetAnimNode_2)
            CrossBlendFactor = 1;
        else
            SetIsPlaying(false);
    }
}

void AnimLayer::GetVelocity_Impl(Vector4f& velocity) const
{
    velocity = BuiltinType::ZeroVector;

    //  REA: 0x901B30. The function entry is SecuROM-wrapped: the prologue was
    //  replaced with a jump through the IAT and the protector stub restores it.
    //  The body from 0x901B3A on is intact; it tests the layer flags that the
    //  wrapped prologue loaded ('bl' bit 0 - playing, bit 1 - looping).
    if (!Flags.Playing)
        return;

    Vector4f target1 = Pos_1;
    Vector4f target2 = Pos_1;

    if (TargetAnimNode_1)
    {
        const uint32_t animFlags = TargetAnimNode_1->AnimFlags;

        if (animFlags & AnimSlot::OVERRIDE_ALL)
            target1 = TargetAnimNode_1->OverrideAverage;
        if (animFlags & AnimSlot::OVERRIDE_AVERAGE_X)
            target1.x = TargetAnimNode_1->OverrideAverage.x;
        if (animFlags & AnimSlot::OVERRIDE_AVERAGE_Z)
            target1.z = TargetAnimNode_1->OverrideAverage.z;

        if (Flags.Looping)
        {
            if (animFlags & AnimSlot::OVERRIDE_ESCAPE_Z)
                target1.z = TargetAnimNode_1->OverrideEscape.z;
            if (animFlags & AnimSlot::OVERRIDE_ESCAPE_Y)
                target1.y = TargetAnimNode_1->OverrideEscape.y;
            if (animFlags & AnimSlot::OVERRIDE_ESCAPE_X)
                target1.x = TargetAnimNode_1->OverrideEscape.x;
        }
    }

    if (TargetAnimNode_2)
    {
        const uint32_t animFlags = TargetAnimNode_2->AnimFlags;

        if (animFlags & AnimSlot::OVERRIDE_ALL)
            target2 = TargetAnimNode_2->OverrideAverage;
        if (animFlags & AnimSlot::OVERRIDE_AVERAGE_X)
            target2.x = TargetAnimNode_2->OverrideAverage.x;
        if (animFlags & AnimSlot::OVERRIDE_AVERAGE_Z)
            target2.z = TargetAnimNode_2->OverrideAverage.z;

        if (Flags.Looping)
        {
            if (animFlags & AnimSlot::OVERRIDE_ESCAPE_Z)
                target2.z = TargetAnimNode_2->OverrideEscape.z;
            if (animFlags & AnimSlot::OVERRIDE_ESCAPE_Y)
                target2.y = TargetAnimNode_2->OverrideEscape.y;
            if (animFlags & AnimSlot::OVERRIDE_ESCAPE_X)
                target2.x = TargetAnimNode_2->OverrideEscape.x;
        }
    }

    if (CrossBlendFactor < 0.5f)
    {
        velocity = target1;
        return;
    }

    if (CrossBlendFactor > 1.f)
    {
        velocity = target2;
        return;
    }

    const float secondWeight = CrossBlendFactor;
    const float firstWeight = 1.f - secondWeight;

    velocity.x = (target2.x * secondWeight) + (target1.x * firstWeight);
    velocity.y = (target2.y * secondWeight) + (target1.y * firstWeight);
    velocity.z = (target2.z * secondWeight) + (target1.z * firstWeight);
    velocity.a = (target2.a * secondWeight) + (target1.a * firstWeight);
}

void AnimLayer::GetGamePivotEndPos_Impl(Vector4f& pivotPos) const
{
    AnimSlot* animSlot = TargetAnimationNodeIndex == 1 ? TargetAnimNode_1 : TargetAnimNode_2;
    AnimationAsset* animationAsset = animSlot->TargetAnimation.GetAsset<AnimationAsset>();

    if (!animationAsset)
        return;

    const int gamePivotIndex = animSlot->Flags.GamePivotIndex;
    if (gamePivotIndex >= 0)
        animationAsset->GetPivotPos(pivotPos, gamePivotIndex, animationAsset->GetPivotEndFrame(gamePivotIndex));
}

void AnimLayer::Play_Impl(AnimSlot* animSlot, const uint32_t event)
{
    if (!animSlot)
    {
        LogDump::LogA("NULL animation\n");
        return;
    }

    SetIsPlaying(true);
    SetIsLooping(false);

    if (TargetAnimationNodeIndex != 1)
        StoreProperty(13, &TargetAnimationNodeIndex, tINTEGER);

    TargetAnimationNodeIndex = 1;

    SetCrossTarget1(animSlot);
    SetCrossBlendFactor(0.f);

    if (CrossBlendSpeed != 0.f)
        StoreProperty(21, &CrossBlendSpeed, tNUMBER);

    CrossBlendSpeed = 0.f;

    SetPlayPos1(0.f);
    StoreProperty(22, &Event, tINTEGER);
    Event = event;

    Flags.StallFirstFrame = true;

    if (auto* asset = animSlot->TargetAnimation.GetAsset<AnimationAsset>())
        asset->ResetPlaybackEvents();

    TargetAnimNode_1->GetGamePivotPos_Impl(GamePivotPosition, CrossTargets[0].PlayPos);
    TargetAnimNode_1->GetGamePivotOrient(GamePivotOrientation, CrossTargets[0].PlayPos);
}

void AnimLayer::BlendTo_Impl(AnimSlot* animSlot, const uint32_t event)
{
    if (!animSlot)
    {
        LogDump::LogA("NULL animation\n");
        return;
    }

    //  REA: 0x903C20.
    if (!Flags.Playing || animSlot->CrossBlendSpeed >= 100.f)
    {
        Play_Impl(animSlot, event);
        return;
    }

    SetEvent(event);
    SetIsLooping(false);

    //  Take over the 'stall first frame' flag from the slot.
    Flags.StallFirstFrame = animSlot->Flags.StallFirstFrame;

    uint32_t targetIndex;
    if (TargetAnimNode_1 == animSlot)
        targetIndex = 1;
    else if (TargetAnimNode_2 == animSlot)
        targetIndex = 2;
    else if (CrossBlendFactor < 0.5f)
        targetIndex = 2;
    else
        targetIndex = 1;

    SetCrossBlendSpeed(animSlot->CrossBlendSpeed);

    if (targetIndex == 1)
    {
        if (TargetAnimNode_1 != animSlot)
            SetCrossTarget1(animSlot);

        SetPlayPos1(0.f);

        TargetAnimNode_1->GetGamePivotPos_Impl(GamePivotPosition, CrossTargets[0].PlayPos);
        TargetAnimNode_1->GetGamePivotOrient(GamePivotOrientation, CrossTargets[0].PlayPos);
    }
    else if (targetIndex == 2)
    {
        if (TargetAnimNode_2 != animSlot)
            SetCrossTarget2(animSlot);

        SetPlayPos2(0.f);

        TargetAnimNode_2->GetGamePivotPos_Impl(GamePivotPosition, CrossTargets[1].PlayPos);
        TargetAnimNode_2->GetGamePivotOrient(GamePivotOrientation, CrossTargets[1].PlayPos);
    }

    SetTargetAnim(targetIndex);

    //  Native @900B60 on the newly selected slot's asset: mark the
    //  animation's m_List_1 records.
    if (AnimationAsset* const asset = animSlot->TargetAnimation.GetAsset<AnimationAsset>())
        asset->MarkList1Entries();
}

const float AnimLayer::GetWeight() const
{
    return Weight;
}

void AnimLayer::SetWeight(const float weight)
{
    if (weight != Weight)
        StoreProperty(14, &Weight, tNUMBER);

    if (TransactionBuffer::_A11C90 == 1.f)
    {
        Weight = weight;
        field_13C = weight;
    }
    else
    {
        Weight = ((1.f - TransactionBuffer::_A11C90) * field_13C) + (TransactionBuffer::_A11C90 * weight);
    }
}

Node* AnimLayer::GetCrossTarget1() const
{
    return TargetAnimNode_1;
}

void AnimLayer::CalcAndSetGamePivot(int* args)
{
    CalcAndSetGamePivot_Impl();
}

void AnimLayer::CalcAndSetGamePivot_Impl()
{
    //  REA: 0x902A00. Purpose: refresh the game pivot attachment's local
    //  transform from this layer's blended animation. Called by the
    //  calcandsetgamepivot script method. The native body sizes the
    //  pivot list to the larger cross target attachment list (never
    //  below 0x40), runs CalcGamePivotData (@902440) over the single
    //  game-pivot LOD index into that list, then copies the used record
    //  onto the parent character's game pivot attachment node.
    Character* const parentCharacter = ParentCharacterOf(this);

    const int gamePivotIndex = parentCharacter ? CharacterAccessor::GetGamePivotPhysAttachmentIndex(parentCharacter) : -1;

    //  The native code sizes the pivot list to the larger of the two cross
    //  target attachment lists, but never below 0x40 entries.
    if (GamePivotList.empty())
    {
        size_t pivotCount = CrossTargets[0].PhysAttachmentsList.size();
        if (CrossTargets[1].PhysAttachmentsList.size() > pivotCount)
            pivotCount = CrossTargets[1].PhysAttachmentsList.size();
        if (pivotCount < 0x40)
            pivotCount = 0x40;

        GamePivotList.resize(pivotCount);
    }

    //  Native: CalcGamePivotData({gamePivotIndex}, 1, &GamePivotList).
    //  The port's GamePivotList keeps its GamePivotInfo record type, so
    //  the native @902440 output buffer is a scratch AnimCommandBuffer
    //  whose used record is copied back into the list below.
    AnimCommandBuffer buffer;
    buffer.Capacity = (int32_t)GamePivotList.size();
    _904B30(&buffer);
    buffer.Count = buffer.Capacity;

    CalcGamePivotData(&gamePivotIndex, 1, &buffer);

    if (parentCharacter && gamePivotIndex >= 0 && gamePivotIndex < (int)GamePivotList.size() &&
        buffer.Data && buffer.Data[gamePivotIndex].Used())
    {
        const AnimPivotRecord& record = buffer.Data[gamePivotIndex];

        GamePivotInfo& pivotInfo = GamePivotList[gamePivotIndex];
        pivotInfo.m_Position = { record.Position.x, record.Position.y, record.Position.z, 0.f };
        pivotInfo.m_Orientation = record.Orientation;
        pivotInfo.m_Used = true;

        Node* const attachment = CharacterAccessor::GetPhysAttachment(parentCharacter, gamePivotIndex);
        if (attachment && !attachment->m_Flags.Invisible)
        {
            attachment->SetPos(pivotInfo.m_Position);
            attachment->SetOrient(pivotInfo.m_Orientation);
        }
    }

    buffer.Release();
}

void AnimLayer::CalcGamePivotData(const int* lodIndices, const int lodCount, AnimCommandBuffer* buffer)
{
    //  REA: 0x902440. Purpose: sample both cross targets over the LOD
    //  phys-attachment indices into scratch command buffers, blend them
    //  by CrossBlendFactor, weight-merge the result into the caller's
    //  buffer (@9067E0 twice), apply the per-target game pivot overrides
    //  to the game pivot record, and copy the selected target's game
    //  pivot record into GamePivotPosition/GamePivotOrientation.
    //  Called by AppendToAnimBuffer (@902F20, character frame buffer)
    //  and by CalcAndSetGamePivot_Impl (@902A00, single game pivot index).
    //
    //  Port-side guards: record accesses are bounds-checked where the
    //  native code indexes unchecked, and the game pivot record is only
    //  copied out when marked used (the native copy reads the record
    //  regardless of its used flag).
    const int gamePivotIndex = [&]
    {
        Character* const parentCharacter = ParentCharacterOf(this);
        return parentCharacter ? CharacterAccessor::GetGamePivotPhysAttachmentIndex(parentCharacter) : -1;
    }();

    int32_t pivotCount = CrossTargets[0].PhysAttachmentsList.size() > CrossTargets[1].PhysAttachmentsList.size()
        ? (int32_t)CrossTargets[0].PhysAttachmentsList.size()
        : (int32_t)CrossTargets[1].PhysAttachmentsList.size();
    if (pivotCount < 0x40)
        pivotCount = 0x40;

    AnimCommandBuffer firstBuffer;
    firstBuffer.Capacity = pivotCount;
    _904B30(&firstBuffer);
    firstBuffer.Count = pivotCount;

    AnimCommandBuffer secondBuffer;
    secondBuffer.Capacity = pivotCount;
    _904B30(&secondBuffer);
    secondBuffer.Count = pivotCount;

    const auto applyGamePivot = [&](AnimCommandBuffer& targetBuffer, const bool overrideTarget, const Vector4f& overridePos, const uint32_t targetIndex)
    {
        if (gamePivotIndex < 0 || gamePivotIndex >= targetBuffer.Count || !targetBuffer.Data)
            return;

        AnimPivotRecord& record = targetBuffer.Data[gamePivotIndex];
        if (overrideTarget)
        {
            record.Position.x = overridePos.x;
            record.Position.y = overridePos.y;
            record.Position.z = overridePos.z;
        }

        if (TargetAnimationNodeIndex == targetIndex && record.Used())
        {
            GamePivotPosition = { record.Position.x, record.Position.y, record.Position.z, 0.f };
            GamePivotOrientation = record.Orientation;
        }
    };

    if (CrossBlendFactor <= 0.0001f)
    {
        CrossTargets[0].Sample(lodIndices, lodCount, &firstBuffer);
        applyGamePivot(firstBuffer, OverrideTarget.Target1, GamePivotPos_1, 1);
        MergeAnimBuffers(buffer, &firstBuffer, Weight, buffer, lodIndices, lodCount);
    }
    else if (CrossBlendFactor >= 0.9999f)
    {
        CrossTargets[1].Sample(lodIndices, lodCount, &secondBuffer);
        applyGamePivot(secondBuffer, OverrideTarget.Target2, GamePivotPos_2, 2);
        MergeAnimBuffers(buffer, &secondBuffer, Weight, buffer, lodIndices, lodCount);
    }
    else
    {
        CrossTargets[0].Sample(lodIndices, lodCount, &firstBuffer);
        applyGamePivot(firstBuffer, OverrideTarget.Target1, GamePivotPos_1, 1);

        CrossTargets[1].Sample(lodIndices, lodCount, &secondBuffer);
        applyGamePivot(secondBuffer, OverrideTarget.Target2, GamePivotPos_2, 2);

        MergeAnimBuffers(&firstBuffer, &secondBuffer, CrossBlendFactor, &firstBuffer, lodIndices, lodCount);
        MergeAnimBuffers(buffer, &firstBuffer, Weight, buffer, lodIndices, lodCount);
    }

    firstBuffer.Release();
    secondBuffer.Release();
}

void AnimLayer::AppendToAnimBuffer(const int* lodIndices, const int lodCount, AnimCommandBuffer* buffer)
{
    //  REA: 0x902F20. Purpose: append this layer's weighted pivot
    //  samples to the character's frame command buffer. Called by
    //  Character::ForceAnimationUpdate_Impl (@90FFF0) for every
    //  AnimLayer child with Weight > 0. After sampling, a layer with a
    //  motion layer clears the game pivot record's used flag so the
    //  submit step does not move the game pivot attachment from this
    //  layer's sample.
    CalcGamePivotData(lodIndices, lodCount, buffer);

    if (!MotionLayerNode)
        return;

    //  Native: when the parent chain reaches a Character, the game
    //  pivot index comes from the character (@901E90); otherwise the
    //  index used is -1 and the write lands 20 bytes before the buffer
    //  data (record[-1] used byte at data-0x14). That unchecked write
    //  is not reproduced: the clear only happens for a valid record.
    Character* const parentCharacter = ParentCharacterOf(this);
    if (!parentCharacter)
        return;

    const int gamePivotIndex = CharacterAccessor::GetGamePivotPhysAttachmentIndex(parentCharacter);
    if (gamePivotIndex >= 0 && buffer->Data && gamePivotIndex < buffer->Count)
        buffer->Data[gamePivotIndex].Used() = 0;
}

void AnimLayer::TargetData::Sample(const int* lodIndices, const int lodCount, AnimCommandBuffer* buffer)
{
    //  REA: 0x906540. Purpose: sample this cross target's animation
    //  asset into the command-buffer records named by the LOD
    //  phys-attachment indices, marking each record used when its bone
    //  track exists. Called by CalcGamePivotData for each cross target.
    //  Operates on the target asset's pivot tracks through the
    //  AnimationAsset single-frame samplers (@904C30/@904CC0), the
    //  frame-count test (@904BF0) and the interpolated record fill
    //  (@906C60, or @904D80 with a random frame pair for RANDOM loop
    //  mode); the native frame globals set by @906440 are computed
    //  locally here instead.
    AnimationAsset* const animationAsset = TargetAsset.GetAsset<AnimationAsset>();
    if (!animationAsset)
        return;

    const int framesTotal = animationAsset->FramesTotal;

    //  Non-random frame pair (@906440): scaled play position split into
    //  neighbouring frames, wrapped for LOOP, clamped otherwise.
    int frameA = 0;
    int frameB = 0;
    float frameFrac = 0.f;
    if (LoopMode != 2 && framesTotal > 0)
    {
        const float scaled = (float)(framesTotal - 1) * PlayPos;
        const int scaledInt = (int)scaled;
        frameFrac = scaled - (float)scaledInt;
        if (LoopMode == 0)
        {
            frameA = scaledInt % framesTotal;
            frameB = (scaledInt + 1) % framesTotal;
        }
        else
        {
            frameA = scaledInt < framesTotal ? scaledInt : framesTotal - 1;
            frameB = scaledInt + 1 < framesTotal ? scaledInt + 1 : framesTotal - 1;
        }
    }

    for (int lodIndex = 0; lodIndex < lodCount; ++lodIndex)
    {
        const int physIndex = lodIndices[lodIndex];
        if (physIndex < 0 || physIndex >= buffer->Count || !buffer->Data)
            continue;

        AnimPivotRecord& record = buffer->Data[physIndex];

        //  Port-side guard: the native code reads the attachment map
        //  unchecked; a phys index outside it has no bone to sample.
        if (physIndex >= (int)PhysAttachmentsList.size())
        {
            record.Used() = 0;
            continue;
        }

        const int32_t boneIndex = (int32_t)PhysAttachmentsList[physIndex];
        const uint32_t endFrame = boneIndex >= 0 ? animationAsset->GetPivotEndFrame((uint32_t)boneIndex) : 0;
        if (boneIndex < 0 || endFrame < 1)
        {
            record.Used() = 0;
            continue;
        }

        if (LoopMode == 2)
        {
            //  RANDOM: reseed the frame pair when the integer part of
            //  PlayPos changes (previous B becomes A, B = rand() %
            //  endFrame), then interpolate by the fractional position.
            float previousPlayPos;
            memcpy(&previousPlayPos, &field_24, sizeof(previousPlayPos));
            if ((int)PlayPos != (int)previousPlayPos)
            {
                field_20 = field_22;
                field_24 = *(const uint32_t*)&PlayPos;
                field_22 = (uint16_t)(rand() % (int)endFrame);   //  @424BC0
            }

            const float frac = PlayPos - (float)(int)PlayPos;
            const int randomA = (int16_t)field_20;
            const int randomB = (int16_t)field_22;

            if (frac == 0.f)
            {
                animationAsset->GetPivotPos(record.Position, (uint32_t)boneIndex, (uint32_t)randomA);
                animationAsset->GetPivotOrient(record.Orientation, (uint32_t)boneIndex, (uint32_t)randomA);
            }
            else
            {
                Vector4f posA, posB;
                Orientation orientA, orientB;
                animationAsset->GetPivotPos(posA, (uint32_t)boneIndex, (uint32_t)randomA);
                animationAsset->GetPivotPos(posB, (uint32_t)boneIndex, (uint32_t)randomB);
                animationAsset->GetPivotOrient(orientA, (uint32_t)boneIndex, (uint32_t)randomA);
                animationAsset->GetPivotOrient(orientB, (uint32_t)boneIndex, (uint32_t)randomB);

                record.Position.x = posB.x * frac + posA.x * (1.f - frac);
                record.Position.y = posB.y * frac + posA.y * (1.f - frac);
                record.Position.z = posB.z * frac + posA.z * (1.f - frac);

                const DirectX::XMVECTOR vecA = DirectX::XMVectorSet(orientA.w, orientA.x, orientA.y, orientA.z);
                const DirectX::XMVECTOR vecB = DirectX::XMVectorSet(orientB.w, orientB.x, orientB.y, orientB.z);
                record.Orientation = Orientation(DirectX::XMQuaternionSlerp(vecA, vecB, frac));    //  @46C070
            }
        }
        else
        {
            //  Interpolated sample (@906C60): position lerp and
            //  orientation slerp between the neighbouring frames.
            Vector4f posA, posB;
            Orientation orientA, orientB;
            animationAsset->GetPivotPos(posA, (uint32_t)boneIndex, (uint32_t)frameA);
            animationAsset->GetPivotPos(posB, (uint32_t)boneIndex, (uint32_t)frameB);
            animationAsset->GetPivotOrient(orientA, (uint32_t)boneIndex, (uint32_t)frameA);
            animationAsset->GetPivotOrient(orientB, (uint32_t)boneIndex, (uint32_t)frameB);

            record.Position.x = posB.x * frameFrac + posA.x * (1.f - frameFrac);
            record.Position.y = posB.y * frameFrac + posA.y * (1.f - frameFrac);
            record.Position.z = posB.z * frameFrac + posA.z * (1.f - frameFrac);

            const DirectX::XMVECTOR vecA = DirectX::XMVectorSet(orientA.w, orientA.x, orientA.y, orientA.z);
            const DirectX::XMVECTOR vecB = DirectX::XMVectorSet(orientB.w, orientB.x, orientB.y, orientB.z);
            record.Orientation = Orientation(DirectX::XMQuaternionSlerp(vecA, vecB, frameFrac));    //  @46C070
        }

        record.Used() = 1;
    }
}

void AnimLayer::Register()
{
    tAnimLayer = new EntityType("AnimLayer");
    tAnimLayer->InheritFrom(tNode);
    tAnimLayer->SetCreator((CREATOR)Create);

    tAnimLayer->RegisterProperty(tTRUTH, "playing", (EntityGetterFunction)&IsPlaying, (EntitySetterFunction)&SetIsPlaying, nullptr, 10);
    tAnimLayer->RegisterProperty(tTRUTH, "looping", (EntityGetterFunction)&IsLooping, (EntitySetterFunction)&SetIsLooping, nullptr, 11);
    tAnimLayer->RegisterProperty(tTRUTH, "freeze", (EntityGetterFunction)&IsFrozen, (EntitySetterFunction)&SetIsFrozen, nullptr, 12);
    tAnimLayer->RegisterProperty(tINTEGER, "target_anim", (EntityGetterFunction)&GetTargetAnim, (EntitySetterFunction)&SetTargetAnim, nullptr, 13);
    tAnimLayer->RegisterProperty(tNUMBER, "weight", (EntityGetterFunction)&GetWeight, (EntitySetterFunction)&SetWeight, nullptr, 14);
    tAnimLayer->RegisterProperty(tEntity, "crosstarget1", (EntityGetterFunction)&GetCrossTarget1, (EntitySetterFunction)&SetCrossTarget1, nullptr, 15);
    tAnimLayer->RegisterProperty(tEntity, "crosstarget2", (EntityGetterFunction)&GetCrossTarget2, (EntitySetterFunction)&SetCrossTarget2, nullptr, 16);
    tAnimLayer->RegisterProperty(tNUMBER, "playpos1", (EntityGetterFunction)&GetPlayPos1, (EntitySetterFunction)&SetPlayPos1, nullptr, 17);
    tAnimLayer->RegisterProperty(tNUMBER, "playpos2", (EntityGetterFunction)&GetPlayPos2, (EntitySetterFunction)&SetPlayPos2, nullptr, 18);
    tAnimLayer->RegisterProperty(tNUMBER, "crossblendfactor", (EntityGetterFunction)&GetCrossBlendFactor, (EntitySetterFunction)&SetCrossBlendFactor, nullptr, 19);
    tAnimLayer->RegisterProperty(tNUMBER, "crossblendspeed", (EntityGetterFunction)&GetCrossBlendSpeed, (EntitySetterFunction)&SetCrossBlendSpeed, nullptr, 21);
    tAnimLayer->RegisterProperty(tNUMBER, "targetcrossblendfactor", (EntityGetterFunction)&GetTargetCrossBlendFactor, (EntitySetterFunction)&SetTargetCrossBlendFactor, nullptr, 20);
    tAnimLayer->RegisterProperty(tINTEGER, "event", (EntityGetterFunction)&GetEvent, (EntitySetterFunction)&SetEvent, nullptr, 22);
    tAnimLayer->RegisterProperty(tINTEGER, "blendfinishedevent", (EntityGetterFunction)&GetBlendFinishedEvent, (EntitySetterFunction)&SetBlendFinishedEvent, nullptr, 23);
    tAnimLayer->RegisterProperty(tTRUTH, "stallfirstframe", (EntityGetterFunction)&ShouldStallFirstFrame, (EntitySetterFunction)&SetShouldStallFirstFrame, nullptr);
    tAnimLayer->RegisterProperty(tEntity, "targetanim", (EntityGetterFunction)&GetTargetAnimNode, nullptr, nullptr);
    tAnimLayer->RegisterProperty(tEntity, "blendinanim", (EntityGetterFunction)&GetBlendInAnimNode, nullptr, nullptr);
    tAnimLayer->RegisterProperty(tEntity, "blendoutanim", (EntityGetterFunction)&GetBlendOutAnimNode, nullptr, nullptr);
    tAnimLayer->RegisterProperty(tEntity, "motionlayer", (EntityGetterFunction)&GetMotionLayer, (EntitySetterFunction)&SetMotionLayer, nullptr, 24);
    tAnimLayer->RegisterProperty(tTRUTH, "overridetarget1", (EntityGetterFunction)&OverrideTarget1, (EntitySetterFunction)&SetOverrideTarget1, nullptr, 25);
    tAnimLayer->RegisterProperty(tTRUTH, "overridetarget2", (EntityGetterFunction)&OverrideTarget2, (EntitySetterFunction)&SetOverrideTarget2, nullptr, 26);
    tAnimLayer->RegisterProperty(tVECTOR, "overridegamepivotpos1", (EntityGetterFunction)&GetOverrideGamePivotPos1, (EntitySetterFunction)&SetOverrideGamePivotPos1, nullptr, 27);
    tAnimLayer->RegisterProperty(tVECTOR, "overridegamepivotpos2", (EntityGetterFunction)&GetOverrideGamePivotPos2, (EntitySetterFunction)&SetOverrideGamePivotPos2, nullptr, 28);
    tAnimLayer->RegisterProperty(tTRUTH, "getclearoverridetarget1onblendfinished", (EntityGetterFunction)&GetClearOverrideTarget1OnBlendFinished, (EntitySetterFunction)&SetClearOverrideTarget1OnBlendFinished, nullptr, 29);
    tAnimLayer->RegisterProperty(tTRUTH, "getclearoverridetarget2onblendfinished", (EntityGetterFunction)&GetClearOverrideTarget2OnBlendFinished, (EntitySetterFunction)&SetClearOverrideTarget2OnBlendFinished, nullptr, 30);
    tAnimLayer->RegisterProperty(tNUMBER, "speedmultiplier", (EntityGetterFunction)&GetSpeedMultiplier, (EntitySetterFunction)&SetSpeedMultiplier, nullptr, 31);

    tAnimLayer->RegisterScript("play(entity,integer)", (EntityFunctionMember)&Play);
    tAnimLayer->RegisterScript("blendto(entity,integer)", (EntityFunctionMember)&BlendTo);
    tAnimLayer->RegisterScript("setblendfinishedevent(integer)", (EntityFunctionMember)&SetBlendFinishedEventScripted);
    tAnimLayer->RegisterScript("stop", (EntityFunctionMember)&Stop);
    tAnimLayer->RegisterScript("synctoprevious", (EntityFunctionMember)&SyncToPrevious);
    tAnimLayer->RegisterScript("setplaypos(number)", (EntityFunctionMember)&SetPlayPos);
    tAnimLayer->RegisterScript("getplaypos:number", (EntityFunctionMember)&GetPlayPos);
    tAnimLayer->RegisterScript("getvelocity:vector", (EntityFunctionMember)&GetVelocity, 0, 0, 0, "GetVelocityMSG");
    tAnimLayer->RegisterScript("getgamepivotstartpos:vector", (EntityFunctionMember)&GetGamePivotStartPos);
    tAnimLayer->RegisterScript("getgamepivotendpos:vector", (EntityFunctionMember)&GetGamePivotEndPos);
    tAnimLayer->RegisterScript("getgamepivotstartorient:quaternion", (EntityFunctionMember)&GetGamePivotStartOrient);
    tAnimLayer->RegisterScript("getgamepivotendorient:quaternion", (EntityFunctionMember)&GetGamePivotEndOrient);
    tAnimLayer->RegisterScript("getgamepivotpos:vector", (EntityFunctionMember)&GetGamePivotPos);
    tAnimLayer->RegisterScript("getgamepivotorient:quaternion", (EntityFunctionMember)&GetGamePivotOrient);
    tAnimLayer->RegisterScript("getloopmode:integer", (EntityFunctionMember)&GetLoopMode);
    tAnimLayer->RegisterScript("getoverrideblendout:truth", (EntityFunctionMember)&GetOverrideBlendOut);
    tAnimLayer->RegisterScript("getoverrideblendin:truth", (EntityFunctionMember)&GetOverrideBlendIn);
    tAnimLayer->RegisterScript("setoverrideblendout(truth)", (EntityFunctionMember)&SetOverrideBlendOut);
    tAnimLayer->RegisterScript("setoverrideblendin(truth)", (EntityFunctionMember)&SetOverrideBlendIn);
    tAnimLayer->RegisterScript("clearblendoutoverrideonblendfinished(truth)", (EntityFunctionMember)&ClearBlendOutOverrideOnBlendFinished);
    tAnimLayer->RegisterScript("clearblendinoverrideonblendfinished(truth)", (EntityFunctionMember)&ClearBlendInOverrideOnBlendFinished);
    tAnimLayer->RegisterScript("getoverrideblendoutpos:vector", (EntityFunctionMember)&GetOverrideBlendOutPos);
    tAnimLayer->RegisterScript("getoverrideblendinpos:vector", (EntityFunctionMember)&GetOverrideBlendInPos);
    tAnimLayer->RegisterScript("setoverrideblendoutpos(vector)", (EntityFunctionMember)&SetOverrideBlendOutPos);
    tAnimLayer->RegisterScript("setoverrideblendinpos(vector)", (EntityFunctionMember)&SetOverrideBlendInPos);
    tAnimLayer->RegisterScript("calcandsetgamepivot", (EntityFunctionMember)&CalcAndSetGamePivot);

    tAnimLayer->PropagateProperties();
}

AnimLayer* AnimLayer::Create(AllocatorIndex)
{
    return new AnimLayer;
}

AnimLayer::TargetData::~TargetData()
{
    MESSAGE_CLASS_DESTROYED(TargetData);
}

AnimLayer::TargetData::TargetData(AssetLoader& animation, const uint32_t loopMode, const std::vector<uint32_t>& physAttachmentsList)
{
    MESSAGE_CLASS_CREATED(TargetData);

    PhysAttachmentsList = physAttachmentsList;
    TargetAsset = animation;
    field_20 = 0;
    LoopMode = loopMode;
    PlayPos = 0.f;
    field_22 = 0;
    field_24 = 0;
}
#include "SoundEmitter.h"
#include "SoundSlot.h"
#include "StreamedSoundBuffer.h"
#include "IntegerType.h"
#include "TruthType.h"
#include "NumberType.h"
#include "VectorType.h"
#include "StreamedSoundBuffers.h"
#include "Random.h"

EntityType* tSoundEmitter;

SoundEmitter::~SoundEmitter()
{
    MESSAGE_CLASS_DESTROYED(SoundEmitter);

    if (m_SoundSlot)
        m_SoundSlot->RemoveSoundEmitter(this);
}

const int SoundEmitter::GetStopMessage() const
{
    return m_StopMessage;
}

void SoundEmitter::SetStopMessage(const int stopmessage)
{
    m_StopMessage = stopmessage;
}

const float SoundEmitter::GetMinRange() const
{
    return m_MinRange;
}

void SoundEmitter::SetMinRange(const float minrange)
{
    m_MinRange = minrange;
}

const float SoundEmitter::GetMaxRange() const
{
    return m_MaxRange;
}

void SoundEmitter::SetMaxRange(const float maxrange)
{
    m_MaxRange = maxrange;
}

const float SoundEmitter::GetRollOff() const
{
    return (float)(m_Flags.RollOff * (1.f / 10000.f));
}

void SoundEmitter::SetRollOff(const float rolloff)
{
    m_Flags.RollOff = (unsigned int)(rolloff * 10000.f);
}

const bool SoundEmitter::DopplerEffectOn() const
{
    return m_Flags.DopplerEffect;
}

void SoundEmitter::SetDopplerEffectOn(const bool on)
{
    m_Flags.DopplerEffect = on;
}

const float SoundEmitter::GetDopplerFactor() const
{
    return m_DopplerFactor;
}

void SoundEmitter::SetDopplerFactor(const float factor)
{
    m_DopplerFactor = factor;
}

const float SoundEmitter::GetVolume() const
{
    return (float)(m_Flags_1.Volume * (1.f / 10000.f));
}

void SoundEmitter::SetVolume(const float volume)
{
    m_Flags_1.Volume = (int)(volume * 10000.f);
}

const bool SoundEmitter::HasLFEChannel() const
{
    return m_Flags_1.LFEChannel;
}

void SoundEmitter::SetHasLFEChannel(const bool on)
{
    m_Flags_1.LFEChannel = on;
}

const bool SoundEmitter::IsLooped() const
{
    return m_Flags.Looped;
}

void SoundEmitter::SetIsLooped(const bool looped)
{
    m_Flags.Looped = looped;
}

const float SoundEmitter::GetPitch() const
{
    return (float)(m_Pitch * (1.f / 10000.f));
}

void SoundEmitter::SetPitch(const float pitch)
{
    m_Pitch = (short)(pitch * 10000.f);
}

const bool SoundEmitter::NoUpdatePos() const
{
    return m_Flags.NoUpdatePos;
}

void SoundEmitter::SetNoUpdatePos(const bool noupdate)
{
    m_Flags.NoUpdatePos = noupdate;
}

const bool SoundEmitter::IsPlaying() const
{
    if (!m_SoundSlot)
        return false;

    if (!m_SoundSlot->m_StreamBuffer)
        return false;

    return m_SoundSlot->m_StreamBuffer->IsPlaying(m_ActiveStreamSlot);
}

const bool SoundEmitter::RandomPitchMode() const
{
    return m_Flags.RandomPitchMode;
}

void SoundEmitter::SetRandomPitchMode(const bool enabled)
{
    m_Flags.RandomPitchMode = enabled;
}

const float SoundEmitter::GetRandomPitchLength() const
{
    return (float)(m_RandomPitchLength * (1.f / 10000.f));
}

void SoundEmitter::SetRandomPitchLength(const float length)
{
    m_RandomPitchLength = (short)(length * 10000.f);
}

const bool SoundEmitter::RandomVolumeMode() const
{
    return m_Flags.RandomVolumeMode;
}

void SoundEmitter::SetRandomVolumeMode(const bool enabled)
{
    m_Flags.RandomVolumeMode = enabled;
}

const float SoundEmitter::GetRandomVolumeLength() const
{
    return (float)(m_RandomVolumeLength * (1.f / 10000.f));
}

void SoundEmitter::SetRandomVolumeLength(const float length)
{
    m_RandomVolumeLength = (short)(length * 10000.f);
}

const bool SoundEmitter::ShouldSendMessageToParent() const
{
    return m_Flags.SendMessageToParent;
}

void SoundEmitter::SetShouldSendMessageToParent(const bool enabled)
{
    m_Flags.SendMessageToParent = enabled;
}

const bool SoundEmitter::ShouldFollowCamera() const
{
    return m_Flags.FollowCamera;
}

void SoundEmitter::SetShouldFollowCamera(const bool enabled)
{
    m_Flags.FollowCamera = enabled;
}

void SoundEmitter::GetFollowCamOffset(Vector4f& outOffset) const
{
    outOffset = m_FollowCamOffset;
}

void SoundEmitter::SetFollowCamOffset(const Vector4f& offset)
{
    m_FollowCamOffset = offset;
}

const float SoundEmitter::GetEndBlockDelayTime() const
{
    return 0.f;
}

SoundSlot* SoundEmitter::GetCurrentSoundSlot() const
{
    return m_SoundSlot;
}

const bool SoundEmitter::NextPlayAs2D() const
{
    return m_Flags.NextPlayAs2D;
}

void SoundEmitter::SetNextPlayAs2D(const bool enabled)
{
    m_Flags.NextPlayAs2D = enabled;
}

const bool SoundEmitter::IsCurrSoundSlotStreamedAndAlloc() const
{
    return m_SoundSlot && m_SoundSlot->m_StreamBuffer;
}

void SoundEmitter::PlaySlot(int* args)
{
    PlaySlot_Impl((SoundSlot*)args[0], args[1]);
}

void SoundEmitter::PlayEmitter(int* args)
{
    PlayEmitter_Impl((SoundSlot*)args[0], args[1]);
}

void SoundEmitter::Pause(int* args)
{
    Pause_Impl();
}

void SoundEmitter::UnPause(int* args)
{
    UnPause_Impl();
}

void SoundEmitter::Stop(int* args)
{
    Stop_Impl();
}

void SoundEmitter::PlayModeStop(int* args)
{
    Stop_Impl();
}

void SoundEmitter::DeallocCurrStream(int* args)
{
    if (m_SoundSlot)
        m_SoundSlot->DeallocateStream_Impl();
}

namespace
{
    //  @89C9AA: volume of a sound group. While a group fades in, its target volume
    //  is interpolated between the previous volume modifier and the group volume.
    float GetGroupVolumeModifier(const int group)
    {
        const float groupVolume = SoundSlot::GroupVolume[group];
        if (groupVolume < 1.f)
            return ((1.f - groupVolume) * SoundSlot::VolumeModifiersList[group]) + (SoundSlot::VolumeGroupsList[group] * groupVolume);

        return SoundSlot::VolumeGroupsList[group];
    }

    //  SoundSlot properties needed by the stream configuration; gathered inside
    //  SoundEmitter members because the SoundSlot fields are protected.
    struct StreamedSoundSettings
    {
        unsigned char   Priority;
        bool            Is3D;
        bool            SoloMode;
        bool            CutAtMaxRange;
        bool            CenterChannelOnly;
        bool            BackChannels;
        int             Group;
        int             LfeLevel;
    };

    //  Shared body of PlaySlot_Impl (@89BB00) and PlayEmitter_Impl (@89B5C0):
    //  pushes the emitter settings into the streamed buffer instance and starts it.
    void ConfigureStreamedSound(SoundEmitter* const emitter, const StreamedSoundSettings& settings,
        StreamedSoundBuffer* const sndBuffer, const float minRange, const float maxRange,
        const float rollOff, const float pitch, const float volume, const bool looped,
        const float dopplerFactor)
    {
        sndBuffer->Get3DMode((unsigned char)settings.Is3D);

        if (sndBuffer->field_A != settings.Priority)
        {
            sndBuffer->field_B = sndBuffer->field_A;
            sndBuffer->field_A = settings.Priority;
        }

        //  Stream flags mirrored from the SoundSlot: solo, cut-at-max-range,
        //  center-channel-only and back-channels.
        sndBuffer->field_1C = (sndBuffer->field_1C & ~0x10000000) | (settings.SoloMode ? 0x10000000 : 0);
        sndBuffer->field_1C = (sndBuffer->field_1C & ~0x04000000) | (settings.CutAtMaxRange ? 0x04000000 : 0);
        sndBuffer->field_1C = (sndBuffer->field_1C & ~0x60000000)
            | (settings.CenterChannelOnly ? 0x20000000 : 0)
            | (settings.BackChannels ? 0x40000000 : 0);

        sndBuffer->field_20 = emitter->m_Flags_1.LFEChannel ? (settings.LfeLevel * (1.f / 255.f)) : 0.f;

        //  Bit 25 of the stream flags marks an already playing instance; in that
        //  case only the instance parameters are refreshed, it is not restarted.
        if (!(sndBuffer->field_1C & 0x02000000))
            emitter->m_ActiveStreamSlot = sndBuffer->Play(0, looped, emitter->m_Flags.NextPlayAs2D);
        else
            emitter->m_ActiveStreamSlot = 0;

        Vector4f position;
        if (emitter->m_Flags.FollowCamera)
        {
            //  NOTE: @43CFD0 is the listener position accessor in this port
            //  (exposed as StreamedSoundBuffers::GetMaxDistance).
            Vector4f listenerPosition;
            g_StreamedSoundBuffers->GetMaxDistance(listenerPosition);

            position.x = emitter->m_FollowCamOffset.x + listenerPosition.x;
            position.y = emitter->m_FollowCamOffset.y + listenerPosition.y;
            position.z = emitter->m_FollowCamOffset.z + listenerPosition.z;
            position.a = listenerPosition.a;
        }
        else
        {
            emitter->GetWorldPos(position);
        }

        sndBuffer->SetSoundPosition(emitter->m_ActiveStreamSlot, position);
        sndBuffer->SetSoundProperties(emitter->m_ActiveStreamSlot, minRange, maxRange, rollOff);

        const int group = settings.Group;
        sndBuffer->SetVolume(emitter->m_ActiveStreamSlot,
            g_StreamedSoundBuffers->GetDefaultVolumeForType(group) * GetGroupVolumeModifier(group) * volume);

        sndBuffer->SetFrequency(emitter->m_ActiveStreamSlot, SoundSlot::TimePitchFactor * pitch);
        sndBuffer->SetDopplerFactor(emitter->m_ActiveStreamSlot, dopplerFactor);

        //  NOTE: the reference also clears the protected StreamedSoundBuffer::field_4C
        //  here; that field is not exposed to SoundEmitter in this port.
        if (sndBuffer->field_1C & 0x02000000)
            emitter->m_ActiveStreamSlot = sndBuffer->Play(0, looped, 0);
    }
}

void SoundEmitter::PlaySlot_Impl(SoundSlot* soundslot, const int stopCommand)
{
    m_Flags.NoUpdatePos = false;

    if (!soundslot)
    {
        m_Flags.NextPlayAs2D = false;
        return;
    }

    if (m_SoundSlot)
    {
        Stop_Impl();
        //  NOTE: the reference also calls the helper @89B160 here; its body is not
        //  available in the reference dumps.
    }

    if (m_SoundSlot)
        m_SoundSlot->RemoveSoundEmitter(this);

    m_SoundSlot = soundslot;
    soundslot->AddSoundEmitter(this);

    StoreProperty(0xa, &m_StopCommand, tINTEGER);
    m_StopCommand = stopCommand;

    //  Keep the sound resource alive for the duration of the call.
    AssetLoader soundResource;
    soundResource = m_SoundSlot->m_SoundResource;

    StreamedSoundBuffer* sndBuffer = soundResource
        ? (StreamedSoundBuffer*)soundResource.GetAsset<StreamedSoundInfoAsset>()->m_StreamBuffer
        : m_SoundSlot->m_StreamBuffer;

    if (!soundResource && !m_SoundSlot->m_StreamBuffer)
    {
        if (m_StopCommand >= 0)
        {
            StoreProperty(0xa, &m_StopCommand, tINTEGER);
            LogDump::LogA("SoundEmitter: nothing to play, sending stop-command %d.\n", m_StopCommand);

            const int command = m_StopCommand;
            m_StopCommand = -1;

            Node* const target = (m_Parent && m_Flags.SendMessageToParent) ? m_Parent : this;
            target->TriggerGlobalScript(command, nullptr);
        }

        m_Flags.NextPlayAs2D = false;
        return;
    }

    if (sndBuffer && !sndBuffer->IsCreated())
    {
        LogDump::LogA("SoundEmitter: sound '%s' has no created stream buffer.\n", m_SoundSlot->GetStreamingSound());
        m_Flags.NextPlayAs2D = false;
        return;
    }

    if (!sndBuffer)
    {
        m_Flags.NextPlayAs2D = false;
        return;
    }

    float pitch = m_SoundSlot->m_Pitch * (1.f / 10000.f);
    float volume = m_SoundSlot->m_Volume * (1.f / 10000.f);

    if ((float)m_SoundSlot->m_RandomPitchLength * (1.f / 10000.f) <= 0.f)
        m_SoundSlot->m_RandomPitchLength = 0;
    if ((float)m_SoundSlot->m_RandomVolumeLength * (1.f / 10000.f) <= 0.f)
        m_SoundSlot->m_RandomVolumeLength = 0;

    //  NOTE: the lower bounds are the constants @9B3984 (0.001) and @9B342C
    //  (0.01); the pitch upper bound (@9B3BA4) is not recoverable from the dumps.
    if (m_SoundSlot->m_Flags.RandomPitchMode)
    {
        pitch += Random::Float() * (m_SoundSlot->m_RandomPitchLength * (1.f / 10000.f));
        pitch = clamp<float>(pitch, 0.001f, 2.f);
    }

    if (m_SoundSlot->m_Flags.RandomVolumeMode)
    {
        volume += Random::Float() * (m_SoundSlot->m_RandomVolumeLength * (1.f / 10000.f));
        volume = clamp<float>(volume, 0.01f, 2.f);
    }

    const float doppler = m_SoundSlot->m_Flags.DopplerEffectOn ? (m_SoundSlot->m_DopplerFactor * (1.f / 255.f)) : 0.f;

    StreamedSoundSettings settings;
    settings.Priority = (unsigned char)m_SoundSlot->m_Flags.Priority;
    settings.Is3D = m_SoundSlot->m_Flags.Is3D;
    settings.SoloMode = m_SoundSlot->m_Flags.SoloMode;
    settings.CutAtMaxRange = m_SoundSlot->m_Flags.CutAtMaxRange;
    settings.CenterChannelOnly = m_SoundSlot->m_Flags.CenterChannelOnly;
    settings.BackChannels = m_SoundSlot->m_Flags.BackChannels;
    settings.Group = m_SoundSlot->m_Flags.Group;
    settings.LfeLevel = (unsigned char)m_SoundSlot->m_LfeLevel;

    ConfigureStreamedSound(this, settings, sndBuffer,
        m_SoundSlot->m_MinRange, m_SoundSlot->m_MaxRange, m_SoundSlot->m_RollOff,
        pitch, volume, m_SoundSlot->m_Flags.Looped, doppler);

    m_Flags._26 = true;
    m_Flags.NextPlayAs2D = false;
}

void SoundEmitter::PlayEmitter_Impl(SoundSlot* soundslot, const int stopCommand)
{
    m_Flags.NoUpdatePos = false;

    if (!soundslot)
    {
        m_Flags.NextPlayAs2D = false;
        return;
    }

    if (!g_StreamedSoundBuffers)
    {
        m_Flags.NextPlayAs2D = false;
        return;
    }

    float pitch = m_Pitch * (1.f / 10000.f);
    float volume = m_Flags_1.Volume * (1.f / 10000.f);
    const float rollOff = m_Flags.RollOff * (1.f / 10000.f);

    if (m_SoundSlot)
    {
        Stop_Impl();
        //  NOTE: the reference also calls the helper @89B160 here; its body is not
        //  available in the reference dumps.
    }

    if (m_SoundSlot)
        m_SoundSlot->RemoveSoundEmitter(this);

    m_SoundSlot = soundslot;
    soundslot->AddSoundEmitter(this);

    StoreProperty(0xa, &m_StopCommand, tINTEGER);
    m_StopCommand = stopCommand;

    //  Keep the sound resource alive for the duration of the call.
    AssetLoader soundResource;
    soundResource = m_SoundSlot->m_SoundResource;

    StreamedSoundBuffer* sndBuffer = soundResource
        ? (StreamedSoundBuffer*)soundResource.GetAsset<StreamedSoundInfoAsset>()->m_StreamBuffer
        : m_SoundSlot->m_StreamBuffer;

    if (!soundResource && !m_SoundSlot->m_StreamBuffer)
    {
        if (m_StopCommand >= 0)
        {
            StoreProperty(0xa, &m_StopCommand, tINTEGER);
            LogDump::LogA("SoundEmitter: nothing to play, sending stop-command %d.\n", m_StopCommand);

            const int command = m_StopCommand;
            m_StopCommand = -1;

            Node* const target = (m_Parent && m_Flags.SendMessageToParent) ? m_Parent : this;
            target->TriggerGlobalScript(command, nullptr);
        }

        m_Flags.NextPlayAs2D = false;
        return;
    }

    if (sndBuffer && !sndBuffer->IsCreated())
    {
        LogDump::LogA("SoundEmitter: sound '%s' has no created stream buffer.\n", m_SoundSlot->GetStreamingSound());
        m_Flags.NextPlayAs2D = false;
        return;
    }

    if (!sndBuffer)
    {
        m_Flags.NextPlayAs2D = false;
        return;
    }

    //  field_90/field_92 keep the current random pitch/volume factors in the same
    //  1/10000 units the constructor initializes them with.
    if (m_Flags.RandomPitchMode)
    {
        pitch += Random::Float() * (m_RandomPitchLength * (1.f / 10000.f));
        pitch = clamp<float>(pitch, 0.001f, 2.f);
        field_90 = (short)(pitch * 10000.f);
    }

    if (m_Flags.RandomVolumeMode)
    {
        volume += Random::Float() * (m_RandomVolumeLength * (1.f / 10000.f));
        volume = clamp<float>(volume, 0.01f, 2.f);
        field_92 = (short)(volume * 10000.f);
    }

    const float doppler = m_Flags.DopplerEffect ? m_DopplerFactor : 0.f;

    StreamedSoundSettings settings;
    settings.Priority = (unsigned char)m_SoundSlot->m_Flags.Priority;
    settings.Is3D = m_SoundSlot->m_Flags.Is3D;
    settings.SoloMode = m_SoundSlot->m_Flags.SoloMode;
    settings.CutAtMaxRange = m_SoundSlot->m_Flags.CutAtMaxRange;
    settings.CenterChannelOnly = m_SoundSlot->m_Flags.CenterChannelOnly;
    settings.BackChannels = m_SoundSlot->m_Flags.BackChannels;
    settings.Group = m_SoundSlot->m_Flags.Group;
    settings.LfeLevel = (unsigned char)m_SoundSlot->m_LfeLevel;

    ConfigureStreamedSound(this, settings, sndBuffer,
        m_MinRange, m_MaxRange, rollOff,
        pitch, volume, m_Flags.Looped, doppler);

    m_Flags._26 = false;
    m_Flags.NextPlayAs2D = false;
}

void SoundEmitter::Pause_Impl()
{
    if (!m_SoundSlot)
        return;

    StreamedSoundBuffer* sndBuffer = m_SoundSlot->m_SoundResource.m_AssetPtr ? (StreamedSoundBuffer*)m_SoundSlot->m_SoundResource.GetAsset<StreamedSoundInfoAsset>()->m_StreamBuffer : m_SoundSlot->m_StreamBuffer;
    if (m_PausedStreamSlot != m_ActiveStreamSlot && m_PausedStreamSlot >= 0)
    {
        LogDump::LogA("Warning: A Sound-instance that was paused was released because another instance was paused.\n");
        if (sndBuffer)
            sndBuffer->UnPause(m_PausedStreamSlot, true);
        m_PausedStreamSlot = -1;
    }

    if (sndBuffer)
        sndBuffer->SetPause(m_ActiveStreamSlot, m_SoundSlot->m_Flags.HardPause);

    m_PausedStreamSlot = m_ActiveStreamSlot;
}

void SoundEmitter::UnPause_Impl()
{
    if (m_PausedStreamSlot < 0 || !m_SoundSlot)
        return;

    StreamedSoundBuffer* sndBuffer = m_SoundSlot->m_SoundResource.m_AssetPtr ? (StreamedSoundBuffer*)m_SoundSlot->m_SoundResource.GetAsset<StreamedSoundInfoAsset>()->m_StreamBuffer : m_SoundSlot->m_StreamBuffer;
    if (sndBuffer)
        sndBuffer->UnPause(m_PausedStreamSlot, m_SoundSlot->m_Flags.HardPause);

    m_PausedStreamSlot = -1;
}

void SoundEmitter::Stop_Impl()
{
    if (!m_SoundSlot)
        return;

    StreamedSoundBuffer* sndBuffer = m_SoundSlot->m_SoundResource.m_AssetPtr ? (StreamedSoundBuffer*)m_SoundSlot->m_SoundResource.GetAsset<StreamedSoundInfoAsset>()->m_StreamBuffer : m_SoundSlot->m_StreamBuffer;
    if (sndBuffer)
        sndBuffer->Stop(m_ActiveStreamSlot);

    m_ActiveStreamSlot = 0;
}

void SoundEmitter::Register()
{
    tSoundEmitter = new EntityType("SoundEmitter");
    tSoundEmitter->InheritFrom(tNode);
    tSoundEmitter->SetCreator((CREATOR)Create);

    tSoundEmitter->RegisterProperty(tINTEGER, "stopmessage", (EntityGetterFunction)&GetStopMessage, (EntitySetterFunction)&SetStopMessage, nullptr, 10);
    tSoundEmitter->RegisterProperty(tNUMBER, "minrange", (EntityGetterFunction)&GetMinRange, (EntitySetterFunction)&SetMinRange, "control=slider|min=1|max=5000");
    tSoundEmitter->RegisterProperty(tNUMBER, "maxrange", (EntityGetterFunction)&GetMaxRange, (EntitySetterFunction)&SetMaxRange, "control=slider|min=1|max=5000");
    tSoundEmitter->RegisterProperty(tNUMBER, "rolloff", (EntityGetterFunction)&GetRollOff, (EntitySetterFunction)&SetRollOff, "control=slider|min=0|max=20");
    tSoundEmitter->RegisterProperty(tTRUTH, "doppler_effect_on", (EntityGetterFunction)&DopplerEffectOn, (EntitySetterFunction)&SetDopplerEffectOn, "control=truth");
    tSoundEmitter->RegisterProperty(tNUMBER, "doppler_factor", (EntityGetterFunction)&GetDopplerFactor, (EntitySetterFunction)&SetDopplerFactor, "control=slider|min=0|max=4");
    tSoundEmitter->RegisterProperty(tNUMBER, "volume", (EntityGetterFunction)&GetVolume, (EntitySetterFunction)&SetVolume, "control=slider|min=0|max=1");
    tSoundEmitter->RegisterProperty(tTRUTH, "lfe_channel", (EntityGetterFunction)&HasLFEChannel, (EntitySetterFunction)&SetHasLFEChannel, "control=truth");
    tSoundEmitter->RegisterProperty(tTRUTH, "looped", (EntityGetterFunction)&IsLooped, (EntitySetterFunction)&SetIsLooped, "control=truth");
    tSoundEmitter->RegisterProperty(tNUMBER, "pitch", (EntityGetterFunction)&GetPitch, (EntitySetterFunction)&SetPitch, "control=slider|min=0|max=5");
    tSoundEmitter->RegisterProperty(tTRUTH, "no_update_pos", (EntityGetterFunction)&NoUpdatePos, (EntitySetterFunction)&SetNoUpdatePos, nullptr);
    tSoundEmitter->RegisterProperty(tTRUTH, "isplaying", (EntityGetterFunction)&IsPlaying, nullptr, nullptr);
    tSoundEmitter->RegisterProperty(tTRUTH, "randompitch_mode", (EntityGetterFunction)&RandomPitchMode, (EntitySetterFunction)&SetRandomPitchMode, "control=truth");
    tSoundEmitter->RegisterProperty(tNUMBER, "randompitch_length", (EntityGetterFunction)&GetRandomPitchLength, (EntitySetterFunction)&SetRandomPitchLength, "control=slider|min=0|max=2");
    tSoundEmitter->RegisterProperty(tTRUTH, "randomvolume_mode", (EntityGetterFunction)&RandomVolumeMode, (EntitySetterFunction)&SetRandomVolumeMode, "control=truth");
    tSoundEmitter->RegisterProperty(tNUMBER, "randomvolume_length", (EntityGetterFunction)&GetRandomVolumeLength, (EntitySetterFunction)&SetRandomVolumeLength, "control=slider|min=0|max=2");
    tSoundEmitter->RegisterProperty(tTRUTH, "send_message_to_parent", (EntityGetterFunction)&ShouldSendMessageToParent, (EntitySetterFunction)&SetShouldSendMessageToParent, "control=truth");
    tSoundEmitter->RegisterProperty(tTRUTH, "follow_camera", (EntityGetterFunction)&ShouldFollowCamera, (EntitySetterFunction)&SetShouldFollowCamera, "control=truth");
    tSoundEmitter->RegisterProperty(tVECTOR, "follow_cam_offset", (EntityGetterFunction)&GetFollowCamOffset, (EntitySetterFunction)&SetFollowCamOffset, "control=string");
    tSoundEmitter->RegisterProperty(tNUMBER, "end_block_delay_time", (EntityGetterFunction)&GetEndBlockDelayTime, nullptr, nullptr);
    tSoundEmitter->RegisterProperty(tEntity, "current_soundslot", (EntityGetterFunction)&GetCurrentSoundSlot, nullptr, nullptr);
    tSoundEmitter->RegisterProperty(tTRUTH, "next_play_as_2d", (EntityGetterFunction)&NextPlayAs2D, (EntitySetterFunction)&SetNextPlayAs2D, nullptr);
    tSoundEmitter->RegisterProperty(tTRUTH, "is_curr_soundslot_streamed_and_alloc", (EntityGetterFunction)&IsCurrSoundSlotStreamedAndAlloc, nullptr, nullptr);

    tSoundEmitter->RegisterScript("playslot(entity,integer)", (EntityFunctionMember)&PlaySlot);
    tSoundEmitter->RegisterScript("playemitter(entity,integer)", (EntityFunctionMember)&PlayEmitter);
    tSoundEmitter->RegisterScript("pause", (EntityFunctionMember)&Pause);
    tSoundEmitter->RegisterScript("unpause", (EntityFunctionMember)&UnPause);
    tSoundEmitter->RegisterScript("stop", (EntityFunctionMember)&Stop);
    tSoundEmitter->RegisterScript("playmode_stop", (EntityFunctionMember)&PlayModeStop);
    tSoundEmitter->RegisterScript("dealloc_curr_stream", (EntityFunctionMember)&DeallocCurrStream);

    tSoundEmitter->PropagateProperties();
}

SoundEmitter* SoundEmitter::Create(AllocatorIndex)
{
    return new SoundEmitter;
}
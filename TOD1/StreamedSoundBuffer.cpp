#include "StreamedSoundBuffer.h"
#include "LogDump.h"
#include "StreamedSoundBuffers.h"
#include "StreamedWAV.h"
#include "BuiltinType.h"
#include "Math.h"
#include "Timer.h"
#include "Scene.h"
#include <string>

namespace
{
    //  Layout of one backend channel object stored in StreamBuffer::m_List,
    //  reconstructed from @440850 and the StreamBuffer destructor @441AC0.
    //  +0x00/+0x04 are COM-like backend objects, +0x08/+0x0C auxiliary
    //  streams, +0x18 channel flags and +0x1C a channel state value. The port
    //  keeps m_List as an opaque integer list until the channel class is
    //  ported, so this view is only dereferenced for entries a future backend
    //  puts in that list.
    struct StreamChannel
    {
        void*           field_0;
        void*           field_4;
        void*           field_8;
        void*           field_C;
        int             field_10;
        int             field_14;
        unsigned int    flags;      //  +0x18
        int             field_1C;   //  +0x1C
    };

    inline void** GetVTable(void* object)
    {
        return *reinterpret_cast<void***>(object);
    }
}

StreamedSoundBuffer::~StreamedSoundBuffer()
{
    MESSAGE_CLASS_DESTROYED(StreamedSoundBuffer);
    LogDump::LogA("Deleting streamed sound buffer....\n");

    ShutdownThread();

    LogDump::LogA("Streamed sound buffer deleted\n");
}

// SoundFile-based requests without a resolved path start inactive.
StreamedSoundBuffer::StreamedSoundBuffer(SoundFile*, int, int, int, char, char)
    : StreamedSoundBuffer(false, 0, 0, 0, 0, 0, false, 0, 0, nullptr)
{
}

// Initialize the playback state before a slot can query or release it.
// Linux uses the same archive key as the .stream record with an Ogg suffix.
StreamedSoundBuffer::StreamedSoundBuffer(bool a2, unsigned int totalchunks, int channels, unsigned int isstereo, float bytespersec, unsigned int frequency, bool ismonosound, unsigned int a9, char a10, const char* filepath)
    : field_4C(nullptr), Flags{}, field_54(0), field_58(0), field_5C(0),
      StoppingFinished(true), field_61(false), SoundBufferBlockStartPtr(nullptr),
      SoundBufferBlockSize(0), field_6C(0), field_70(0), StreamedWAVSound(nullptr),
      field_78(0), field_7C(0), ThreadId(nullptr), field_84(0), DirectSoundBuffer(nullptr),
      field_8C(nullptr), DirectSound3DBuffer(nullptr), DieselPower3DStream(nullptr),
      DieselPowerSoundBuffer(nullptr), field_9C(nullptr), field_A0(nullptr), EventNotify(nullptr),
      m_EvHandle_2(nullptr), TerminateThreadEvent(nullptr), field_B0(nullptr), m_StreamThread(nullptr),
      CurrentAudioPosition(0), field_BC(0), Frequency(0), Pan(0), Position{},
      MaxDistance(0), MinDistance(0), RollOff(0), Volume(1), field_E8(0), field_EC(0)
{
    MESSAGE_CLASS_CREATED(StreamedSoundBuffer);
    SamplesPerSec = frequency ? frequency : 44100;
    Channels = channels;
    TotalChunks = totalchunks;
    BytesPerSec = bytespersec;
    field_9 = field_A = field_B = 0;
    SampledDataSize = 0;
    DopplerFactor = 0.f;
    field_34 = 0;
    field_1C = 0;
    field_20 = 0.f;
#ifdef PLATFORM_LINUX
    if (!filepath)
        return;
    std::string path(filepath);
    const size_t dot = path.rfind('.');
    if (dot == std::string::npos || path.compare(dot, std::string::npos, ".stream") != 0)
        return;
    path.replace(dot, std::string::npos, ".ogg");
    StreamedWAVSound = new StreamedWAV(0);
    if (!StreamedWAVSound)
        return;
    StreamedWAVSound->m_FileName = path.c_str();
    field_61 = true; // This buffer owns the decoder.
    Flags.PreLoaded = true;
#endif
}

void StreamedSoundBuffer::stub2()
{
}

void StreamedSoundBuffer::stub3()
{
}

void StreamedSoundBuffer::SetSampledData(void*)
{
}

bool StreamedSoundBuffer::Is3DSound(const uint32_t streamIndex) const
{
    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
        return DieselPower3DStream != nullptr;

    if (DirectSound3DBuffer)
    {
        DWORD sound3DMode;
        DirectSound3DBuffer->GetMode(&sound3DMode);
        return sound3DMode != DS3DMODE_DISABLE;
    }

    return false;
}

void StreamedSoundBuffer::Get3DMode(unsigned char mode3d)
{
    if (mode3d && DirectSound3DBuffer)
        DirectSound3DBuffer->GetMode((LPDWORD)&mode3d);

    field_1C ^= (field_1C ^ (mode3d << 24)) & 0x1000000;
}

bool StreamedSoundBuffer::IsLooped(const uint32_t streamIndex) const
{
    return Flags.Looped;
}

int StreamedSoundBuffer::Play(const uint32_t streamIndex, bool looped, int)
{
#ifdef PLATFORM_LINUX
    if (!IsCreated() || !g_StreamedSoundBuffers)
        return -1;
#endif
    Flags._4 = 0;
    g_StreamedSoundBuffers->_43D200(DirectSoundBuffer, field_20, (field_1C >> 20) & 0xFFFFFF01, (field_1C >> 30) & 0xFFFFFF01, Is3DSound(0));
    field_54 = field_54 & 0xFFFF00FF | (((field_54 >> 8) + 1) << 8);

    if (!Flags.PreLoaded)
        LogDump::LogA("Play called on (%s), but has not yet finished pre-loading.\n", StreamedWAVSound->m_FileName.m_Str);

    if (!Flags.PlayRequest)
    {
        Flags.Looped = looped;
        Flags.PlayRequest = true;
    }

#ifdef PLATFORM_LINUX
    //  Linux one-shot backend: the DieselPower/DirectSound stream
    //  thread has no device here; play the decoded buffer through
    //  the SDL voice mixer instead (see StreamedSoundBuffers_Linux).
    if (g_StreamedSoundBuffers)
        g_StreamedSoundBuffers->PlayOneShotLinux(this, looped);
#endif

    return 0;
}

bool StreamedSoundBuffer::IsPlaying(const uint32_t streamIndex) const
{
    return (Flags.PlayRequest && Flags._7);
}

bool StreamedSoundBuffer::IsFirstChannelPlaying() const
{
    return IsPlaying(0);
}

void StreamedSoundBuffer::_440850(int startIndex)
{
    //  @440850: walk m_List from startIndex and release channels that are no
    //  longer playing. A channel is released when it is flagged as started, or
    //  when it is neither started nor stopped, has no pending state (-1) and
    //  the backend reports it as not playing.
    for (int index = startIndex; index < (int)m_List.size(); ++index)
    {
        StreamChannel* channel = reinterpret_cast<StreamChannel*>(m_List[index]);
        if (!channel)
            continue;

        bool release = false;

        if (channel->flags & 1)
            release = true;
        else if (!(channel->flags & 2))
        {
            if (channel->field_1C != -1)
                release = true;
            else if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
            {
                void** vtable = GetVTable(channel->field_C);
                release = ((bool (__stdcall*)(void*))vtable[4])(channel->field_C);
            }
            else
            {
                int mode = 0;
                void** vtable = GetVTable(channel->field_0);
                if (((int (__stdcall*)(void*, int*))vtable[9])(channel->field_0, &mode) >= 0)
                    release = ((mode & 1) != 0) || ((mode & 4) != 0);
            }
        }

        if (!release)
            continue;

        channel->flags = (channel->flags & 0xFFFFFFFE) | 2;

        //  The original then calls the channel's @440260 update method, which
        //  attenuates the volume by listener distance and frees the backend
        //  objects. No Linux backend ever appends channel objects to m_List
        //  (the SDL mixer plays one-shot voices instead), so this loop body
        //  cannot run and the call has no target here.
    }
}

void StreamedSoundBuffer::Stop(const uint32_t streamIndex)
{
#ifdef PLATFORM_LINUX
    if (g_StreamedSoundBuffers)
        g_StreamedSoundBuffers->StopOneShotLinux(this);
#endif
    field_54 = field_54 & 0xFF00FFFF | (((unsigned short)field_54 + 1) << 16) & 0xFF0000;
    Flags.StopRequest = true;
    Flags._4 = true;

    if (StreamedWAVSound)
    {
        StoppingFinished = !DirectSoundBuffer && !DieselPowerSoundBuffer;

        if (field_A0)
            ResetEvent(field_A0);
        if (field_B0)
            SetEvent(field_B0);
        if (EventNotify)
            ResetEvent(EventNotify);
        if (m_EvHandle_2)
            ResetEvent(m_EvHandle_2);

        Flags.LastChunkPlaying = false;
        field_5C = NULL;
    }
}

void StreamedSoundBuffer::SetPause(const uint32_t streamIndex, bool hardpause)
{
    Flags.HardPause = hardpause;
    Flags.Paused = true;
}

void StreamedSoundBuffer::UnPause(const uint32_t streamIndex, bool hardpause)
{
    Flags.HardPause = hardpause;
    g_StreamedSoundBuffers->m_GlobalPauseCalled = true;
}

bool StreamedSoundBuffer::IsPaused(const uint32_t streamIndex) const
{
    return CurrentAudioPosition >= 0;
}

bool StreamedSoundBuffer::IsCreated() const
{
#ifdef PLATFORM_LINUX
    return StreamedWAVSound && Flags.PreLoaded;
#else
    return StreamedWAVSound && ThreadId;
#endif
}

uint8_t* StreamedSoundBuffer::GetBufferDataPtr()
{
    return SoundBufferBlockStartPtr;
}

void StreamedSoundBuffer::SetVolume(const uint32_t streamIndex, const float volume)
{
    if (!g_StreamedSoundBuffers->m_Sound || volume <= 0.f)
        Volume = 0.0000099999997;
    else
        Volume = clamp<float>(volume, 0.0000099999997, 1.f);
#ifdef PLATFORM_LINUX
    if (g_StreamedSoundBuffers)
        g_StreamedSoundBuffers->UpdateOneShotVolumeLinux(this, Volume);
#endif
}

float StreamedSoundBuffer::GetVolume(const uint32_t streamIndex) const
{
    return Volume;
}

void StreamedSoundBuffer::SetFrequency(const uint32_t streamIndex, const float frequency)
{
    Frequency = SamplesPerSec * frequency < 100 ? 100 : SamplesPerSec * frequency;

    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
    {
        if (DieselPowerSoundBuffer)
        {
            DieselPowerSoundBuffer->SetFrequency(Frequency);
            DieselPowerSoundBuffer->stub27();
        }
    }
    else
    {
        if (DirectSoundBuffer)
            DirectSoundBuffer->SetFrequency((DWORD)Frequency);
    }
}

float StreamedSoundBuffer::GetFrequency(const uint32_t streamIndex) const
{
    double_t frequency = Frequency;

    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER && DieselPowerSoundBuffer)
    {
        frequency = DieselPowerSoundBuffer->GetFrequency();
    }
    else
    {
        if (DirectSoundBuffer)
            DirectSoundBuffer->GetFrequency((LPDWORD)&Frequency);

        frequency = Frequency;
    }

    if (frequency < 0)
        frequency += 4294967300.0;

    return (float)frequency / SamplesPerSec;
}

void StreamedSoundBuffer::SetPan(const uint32_t streamIndex, const float pan)
{
    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
    {
        if (!DieselPower3DStream)
        {
            //  REA ev_bb829087... (@4435C0): log10(pan) * 20 converted to an integer.
            Pan = (uint32_t)Math::PanFromLinearAmplitude(pan);
            if (DieselPowerSoundBuffer)
                DieselPowerSoundBuffer->SetPan(pan);
        }
    }
    else
    {
        if (!DirectSound3DBuffer)
        {
            //  REA ev_bb829087... (@4435C0): log10(pan) * 20 converted to an integer.
            Pan = (uint32_t)Math::PanFromLinearAmplitude(pan);
            DirectSoundBuffer->SetPan(Pan);
        }
    }
}

float StreamedSoundBuffer::GetPan(const uint32_t streamIndex)
{
    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
        if (!DieselPower3DStream)
            return DieselPowerSoundBuffer->GetPan();
        else
            return 0.f;

    if (DirectSound3DBuffer)
        return 0.f;

    DirectSoundBuffer->GetPan((LPLONG)&Pan);

    return powf(10.0f, Pan * 0.05f);
}

void StreamedSoundBuffer::SetSoundPosition(const uint32_t streamIndex, const Vector4f& position)
{
    const float frameDelta = Scene::TimePassed > 0.0000099999997f ? 0.0000099999997f : Scene::TimePassed;
    const float invFrameDelta = 1.f / frameDelta;
    Vector4f currentPosition;
    GetPosition(currentPosition, 0);

    Position = position;

    Vector4f velocity = position - currentPosition;

    if (DopplerFactor == 0.f)
        velocity = BuiltinType::ZeroVector;
    else
        velocity = velocity * invFrameDelta;

    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
    {
        if (DieselPower3DStream)
        {
            DieselPower3DStream->SetPosition(position.x, position.y, position.z);
            DieselPower3DStream->SetVelocity(velocity.x, velocity.y, velocity.z);
        }
    }
    else
    {
        if (DirectSound3DBuffer)
        {
            DirectSound3DBuffer->SetPosition(position.x, position.y, position.z, DS3D_DEFERRED);
            HRESULT velocitySetResult = DirectSound3DBuffer->SetVelocity(velocity.x, velocity.y, velocity.z, DS3D_DEFERRED);
            if (FAILED(velocitySetResult))
                LogDump::LogA("Failed to set 3D sound position (%d)", velocitySetResult);
        }
    }
}

void StreamedSoundBuffer::GetPosition(Vector4f& outPos, const uint32_t streamIndex) const
{
    outPos = BuiltinType::ZeroVector;

    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
    {
        if (DieselPowerSoundBuffer)
        {
            DieselPowerSoundBuffer->GetPosition(outPos.x, outPos.y, outPos.z);
            return;
        }
        else
            return;
    }

    if (!DirectSound3DBuffer)
        return;

    DirectSound3DBuffer->GetPosition((D3DVECTOR*)&Position);
    outPos = Position;
}

void StreamedSoundBuffer::_443990(int, int* params)
{
    if (g_StreamedSoundBuffers->m_SoundSystem != SOUND_SYSTEM_DIESELPOWER || !DieselPower3DStream)
        return;

    //  @443990: the 3D stream's vtable slot 0xCC takes the three components
    //  from params (the original passes them as integers, followed by three
    //  zeroes), then slot 0x68 flushes the stream. The port's DieselPower
    //  interface exposes both slots as untyped stubs.
    (void)params;
    DieselPower3DStream->stub52();
    DieselPower3DStream->stub27();
}

Vector4f* StreamedSoundBuffer::_4439E0(Vector4f* outPos, int streamIndex)
{
    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER && DieselPower3DStream)
    {
        //  @4439E0: the 3D stream's vtable slot 0xE4 reads three floats (the
        //  original passes three float pointers, followed by three zeroes).
        //  The port's DieselPower interface exposes the slot as an untyped
        //  stub, so the components stay zero until the audio backend is ported.
        float x = 0.f, y = 0.f, z = 0.f;
        DieselPower3DStream->stub58();
        *outPos = Vector4f(x, y, z, 0.f);
    }
    else
    {
        *outPos = BuiltinType::ZeroVector;
    }

    return outPos;
}

void StreamedSoundBuffer::SetMaxDistance(const uint32_t streamIndex, const float maxdistance)
{
    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
    {
        if (DieselPower3DStream)
        {
            MaxDistance = maxdistance;
            DieselPower3DStream->SetAudioEnvironmentParams(MinDistance, MaxDistance, RollOff);
            DieselPower3DStream->stub27();
        }
    }
    else
    {
        if (DirectSound3DBuffer)
        {
            MaxDistance = maxdistance;
            DirectSound3DBuffer->SetMaxDistance(maxdistance, DS3D_DEFERRED);
        }
    }
}

float StreamedSoundBuffer::GetMaxDistance(const uint32_t streamIndex) const
{
    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
        if (DieselPowerSoundBuffer)
            return DieselPowerSoundBuffer->GetMaxDistance();
        else
            return NULL;

    if (!DirectSound3DBuffer)
        return NULL;

    DirectSound3DBuffer->GetMaxDistance((D3DVALUE*)&MaxDistance);
    return MaxDistance;
}

void StreamedSoundBuffer::SetMinDistance(const uint32_t streamIndex, const float minDistance)
{
    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
    {
        if (DieselPower3DStream)
        {
            MinDistance = minDistance;
            DieselPower3DStream->SetAudioEnvironmentParams(minDistance, MaxDistance, RollOff);
            DieselPower3DStream->stub27();
        }
    }
    else
    {
        if (DirectSound3DBuffer)
        {
            MinDistance = minDistance;
            DirectSound3DBuffer->SetMinDistance(minDistance, DS3D_DEFERRED);
        }
    }
}

float StreamedSoundBuffer::GetMinDistance(const uint32_t streamIndex) const
{
    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
        if (DieselPower3DStream)
            return DieselPower3DStream->GetMinDistance();
        else
            return 0.f;

    D3DVALUE minDistance = 0.f;
    if (!DirectSound3DBuffer)
        return 0.f;
    else
        DirectSound3DBuffer->GetMinDistance(&minDistance);

    return minDistance;
}

void StreamedSoundBuffer::SetRollOff(const uint32_t streamIndex, const float rollOff)
{
    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
    {
        if (DieselPower3DStream)
        {
            RollOff = rollOff;
            DieselPower3DStream->SetAudioEnvironmentParams(MinDistance, MaxDistance, rollOff);
            DieselPower3DStream->stub27();
        }
    }
    else
        if (DirectSound3DBuffer)
            RollOff = rollOff;
}

float StreamedSoundBuffer::GetRollOff(const uint32_t streamIndex) const
{
    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
        if (DieselPower3DStream)
            return DieselPower3DStream->GetRollOff();
        else
            return 0.f;

    if (!DirectSound3DBuffer)
        return 0.f;
    else
        return RollOff;
}

void StreamedSoundBuffer::SetDopplerFactor(const uint32_t streamIndex, const float factor)
{
    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
    {
        if (DieselPower3DStream)
        {
            DopplerFactor = factor;
            DieselPower3DStream->SetDopplerFactor(factor);
            DieselPower3DStream->stub27();
        }
    }
    else
        if (DirectSound3DBuffer)
            DopplerFactor = factor;
}

float StreamedSoundBuffer::GetDopplerFactor(const uint32_t streamIndex) const
{
    return DopplerFactor;
}

void StreamedSoundBuffer::SetSoundProperties(const uint32_t streamIndex, const float minDistance, const float maxDistance, const float rollOff)
{
    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
    {
        if (DieselPower3DStream)
        {
            DieselPower3DStream->SetAudioEnvironmentParams(minDistance, maxDistance, rollOff);
            DieselPower3DStream->stub27();
        }
    }
    else
    {
        if (DirectSound3DBuffer)
        {
            RollOff = rollOff;
            MinDistance = minDistance;
            MaxDistance = maxDistance;
        }
    }
}

int StreamedSoundBuffer::GetChannelsNumber() const
{
    return Channels;
}

void StreamedSoundBuffer::DumpInfo()
{
    Vector4f sndpos;
    GetPosition(sndpos, NULL);

    LogDump::LogA("   %s, vol=%.1f, playing=%s, looped=%s, pos=(%.1f,%.1f,%.1f)\n",
        Is3DSound(0)  ? "3d" : "2d",
        GetVolume(0),
        IsPlaying(0),
        Flags.Looped,
        sndpos.x, sndpos.y, sndpos.z);
}

void StreamedSoundBuffer::StopFirstChannelSound()
{
    Stop(0);
}

void StreamedSoundBuffer::FillSoundData(const bool overwrite)
{
    char* soundbufferptr = nullptr;
    unsigned int soundbuffersize = NULL;

    if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
    {
        soundbufferptr = DieselPowerSoundBuffer->GetSoundBufferPtr();
        soundbuffersize = DieselPowerSoundBuffer->stub9();
    }
    else
    {
        unsigned int i = NULL;
        HRESULT hr = NULL;

        for (; i < 100; ++i)
        {
            hr = DirectSoundBuffer->Lock(NULL, SoundBufferBlockSize, (LPVOID*)&soundbufferptr, (LPDWORD)&soundbuffersize, nullptr, nullptr, DSBLOCK_ENTIREBUFFER);

            if (SUCCEEDED(hr))
                break;

            // NOTE: this method is executed from another thread, so SoundSystem MAY change at any moment.
            if (g_StreamedSoundBuffers->m_SoundSystem == SOUND_SYSTEM_DIESELPOWER)
            {
                soundbufferptr = DieselPowerSoundBuffer->GetSoundBufferPtr();
                soundbuffersize = DieselPowerSoundBuffer->stub9();
            }
        }

        if (i >= 100)
        {
            char* errmsgbuf = nullptr;
            FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_ALLOCATE_BUFFER, nullptr, hr, 0x400, errmsgbuf, NULL, nullptr);
            delete errmsgbuf;
        }
    }

    if (overwrite)
    {
        if (StreamedWAVSound->m_SoundBufferPtr)
        {
            memcpy(soundbufferptr, StreamedWAVSound->m_SoundBufferPtr, 4 * (SoundBufferBlockSize >> 2));
            memcpy(&soundbufferptr[4 * (SoundBufferBlockSize >> 2)], &StreamedWAVSound->m_SoundBufferPtr[4 * (SoundBufferBlockSize >> 2)], SoundBufferBlockSize & 3);
        }
        else
            memset(soundbufferptr, NULL, 4 * (SoundBufferBlockSize >> 2) + (SoundBufferBlockSize & 3));
    }
    else
    {
        if (StreamedWAVSound->m_SoundBufferPtr)
            memcpy(soundbufferptr + SoundBufferBlockSize, StreamedWAVSound->m_SoundBufferPtr, SoundBufferBlockSize);
        else
            memset(soundbufferptr + SoundBufferBlockSize, NULL, 4 * (SoundBufferBlockSize >> 2) + (SoundBufferBlockSize & 3));
    }

    if (g_StreamedSoundBuffers->m_SoundSystem != SOUND_SYSTEM_DIESELPOWER)
    {
        unsigned int i = NULL;
        HRESULT hr = NULL;

        for (; i < 100; ++i)
        {
            hr = DirectSoundBuffer->Unlock(soundbufferptr, soundbuffersize, nullptr, NULL);

            if (SUCCEEDED(hr))
                break;
        }

        if (i >= 100)
        {
            char* errmsgbuf = nullptr;
            FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_ALLOCATE_BUFFER, nullptr, hr, LANG_USER_DEFAULT, (LPSTR)&errmsgbuf, NULL, nullptr);
            delete errmsgbuf;
        }
    }
}

void StreamedSoundBuffer::ShutdownThread()
{
    Stop(NULL);

    if (TerminateThreadEvent)
        SetEvent(TerminateThreadEvent);

    if (m_StreamThread)
    {
        LogDump::LogA("Shutting down thread - hTerminateThreadEvent = %i\n", this->TerminateThreadEvent);

        const unsigned int currtime = Timer::GetMilliseconds();
        constexpr unsigned int timeouttime = 5000;
        constexpr unsigned int sleeptime = 5;
        DWORD exitcode = NULL;
        GetExitCodeThread(m_StreamThread, &exitcode);

        while (exitcode == STILL_ACTIVE)
        {
            if (Timer::GetMilliseconds() - currtime > timeouttime)
                break;

            GetExitCodeThread(m_StreamThread, &exitcode);
            Sleep(sleeptime);
        }

        LogDump::LogA("Thread closed...\n");
    }

    if (StreamedWAVSound)
        StreamedWAVSound->field_34 = -1;

    RELEASE_SAFE(DirectSoundBuffer);
    RELEASE_SAFE(DirectSound3DBuffer);

    if (DieselPowerSoundBuffer)
    {
        DieselPowerSoundBuffer->stub24();
        DieselPowerSoundBuffer->stub27();
        DieselPowerSoundBuffer->stub28();

        DieselPowerSoundBuffer = nullptr;
        DieselPower3DStream = nullptr;
    }

    field_58 = 0xDEA110CA;

    if (IsCreated() && g_StreamedSoundBuffers)
        g_StreamedSoundBuffers->RemoveSoundBufferFromList(this);

    if (m_StreamThread)
        CloseHandle(m_StreamThread);

    if (EventNotify)
        CloseHandle(EventNotify);

    if (m_EvHandle_2)
        CloseHandle(m_EvHandle_2);

    if (TerminateThreadEvent)
        CloseHandle(TerminateThreadEvent);

    if (field_9C)
        CloseHandle(field_9C);

    if (field_A0)
        CloseHandle(field_A0);

    if (field_B0)
        CloseHandle(field_B0);

    if (field_61 && StreamedWAVSound)
        delete StreamedWAVSound;
    else
        if (StreamedWAVSound)
            StreamedWAVSound->RemoveSoundBuffer();

    StreamedWAVSound = nullptr;

    SoundBufferStatus& sbs = StreamedSoundBuffers::FindSoundBufferInBuffersList(field_8C);
    if (sbs.m_StreamBufferPtr)
        sbs.m_InUse;

    ThreadId = NULL;
}

IStreamBuffer::~IStreamBuffer()
{
    MESSAGE_CLASS_DESTROYED(IStreamBuffer);
}

StreamBuffer::~StreamBuffer()
{
    MESSAGE_CLASS_DESTROYED(StreamBuffer);

    //  @441AC0: release the backend channels owned by this stream. Each entry
    //  of m_List keeps two COM-like objects (+0x00/+0x04) and an auxiliary
    //  stream pair (+0x08/+0x0C).
    for (unsigned int index = 0; index < m_List.size(); ++index)
    {
        StreamChannel* channel = reinterpret_cast<StreamChannel*>(m_List[index]);
        if (!channel)
            continue;

        if (channel->field_0)
        {
            void** vtable = GetVTable(channel->field_0);
            ((void (__stdcall*)(void*))vtable[18])(channel->field_0);   //  stop
            ((void (__stdcall*)(void*))vtable[2])(channel->field_0);    //  destroy
            channel->field_0 = nullptr;
        }

        if (channel->field_4)
        {
            void** vtable = GetVTable(channel->field_4);
            ((void (__stdcall*)(void*))vtable[2])(channel->field_4);
            channel->field_4 = nullptr;
        }

        if (channel->field_C)
        {
            void** vtable = GetVTable(channel->field_C);
            ((void (__stdcall*)(void*))vtable[27])(channel->field_C);
            channel->field_C = nullptr;
            channel->field_8 = nullptr;
        }
    }

    if (SampledData)
    {
        MemoryManager::ReleaseMemory(SampledData, 0);
        SampledData = nullptr;
    }

    AuxMonoStream_1 = nullptr;

    //  NOTE: the original also unregisters this buffer from the global
    //  StreamedSoundBuffers list here; that bookkeeping is not repeated in the
    //  port, where StreamedSoundBuffer::ShutdownThread handles the live buffers.
}

StreamBuffer::StreamBuffer()
{
    MESSAGE_CLASS_CREATED(StreamBuffer);

    SampledData = nullptr;
    AuxMonoStream_1 = nullptr;
}
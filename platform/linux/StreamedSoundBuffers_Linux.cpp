// Linux implementation of StreamedSoundBuffers. The original class is a
// DirectSound/DieselPower mixer; until a real audio backend is ported this
// keeps the public API, volume defaults and listener state so game code links
// and runs with silent output.
#include "StreamedSoundBuffers.h"
#include "StreamedSoundBuffer.h"
#include "StreamedWAV.h"
#include "LogDump.h"
#include "Scene.h"
#include "SoundSlot.h"
#include "Timer.h"
#include "Audio_Linux.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>
#include <thread>
#include <vector>

namespace
{
    //  Purpose: process-wide SDL audio backend (Audio_Linux
    //  voice mixer) for the Linux one-shot playback path below.
    Audio_Linux& linuxAudio()
    {
        static Audio_Linux audio;
        return audio;
    }

    bool initLinuxAudio()
    {
        static bool tried = false;
        static bool ready = false;
        if (!tried)
        {
            tried = true;
            ready = linuxAudio().Init(44100, 2);
        }
        return ready;
    }

    std::map<StreamedSoundBuffer*, int>& linuxVoices()
    {
        static std::map<StreamedSoundBuffer*, int> voices;
        return voices;
    }

    std::map<StreamedSoundBuffer*, std::vector<int16_t>>& linuxPcmCache()
    {
        static std::map<StreamedSoundBuffer*, std::vector<int16_t>> cache;
        return cache;
    }
}

StreamedSoundBuffers* g_StreamedSoundBuffers = nullptr;

std::vector<SoundBufferStatus> StreamedSoundBuffers::vSoundBuffers;
float StreamedSoundBuffers::DefaultFxVolume = 1.f;
float StreamedSoundBuffers::DefaultAmbienceVolume = 1.f;
float StreamedSoundBuffers::DefaultMusicVolume = 1.f;
float StreamedSoundBuffers::DefaultSpeaksVolume = 1.f;
SoundSystemType StreamedSoundBuffers::SoundRendererId;
HANDLE StreamedSoundBuffers::SemaphoreObject;
StreamedSoundBuffer* StreamedSoundBuffers::StaticStreamedSound = nullptr;
SoundBufferStatus SoundBufferStatus::EmptyInstance;

void StreamedSoundBuffers::SetDefaultFxVolume(float vol)
{
    DefaultFxVolume = vol;
}

void StreamedSoundBuffers::SetDefaultAmbienceVolume(float vol)
{
    DefaultAmbienceVolume = vol;
}

void StreamedSoundBuffers::SetDefaultMusicVolume(float vol)
{
    DefaultMusicVolume = vol;
    if (SoundSlot::GlobalStreamedSound)
        SoundSlot::GlobalStreamedSound->SetVolume(0, vol);
}

void StreamedSoundBuffers::SetDefaultSpeaksVolume(float vol)
{
    DefaultSpeaksVolume = vol;
}

float StreamedSoundBuffers::GetDefaultFxVolume()
{
    return DefaultFxVolume;
}

float StreamedSoundBuffers::GetDefaultAmbienceVolume()
{
    return DefaultAmbienceVolume;
}

float StreamedSoundBuffers::GetDefaultMusicVolume()
{
    return DefaultMusicVolume;
}

float StreamedSoundBuffers::GetDefaultSpeaksVolume()
{
    return DefaultSpeaksVolume;
}

void StreamedSoundBuffers::RememberSoundRenderer(SoundSystemType soundRendererId)
{
    // No registry on Linux; keep the in-process selection only.
    SoundRendererId = soundRendererId;
}

SoundSystemType StreamedSoundBuffers::GetSoundRenderer()
{
    if (!SoundRendererId)
        SoundRendererId = SOUND_SYSTEM_AUTOSELECT;
    return SoundRendererId;
}

SoundBufferStatus& StreamedSoundBuffers::FindSoundBufferInBuffersList(const StreamedSoundBuffer* ssb)
{
    for (unsigned int i = 0; i < vSoundBuffers.size(); ++i)
        if (!vSoundBuffers[i].m_InUse || vSoundBuffers[i].m_StreamBufferPtr == ssb)
            return vSoundBuffers[i];

    return SoundBufferStatus::EmptyInstance;
}

StreamedSoundBuffers::StreamedSoundBuffers(char channels, int sampleRate)
{
    MESSAGE_CLASS_CREATED(StreamedSoundBuffers);

    m_SoundList_1_Ptr = &m_SoundList_1;
    m_SoundList_2_Ptr = &m_SoundList_2;
    m_SoundList_3_Ptr = &m_SoundList_3;
    m_SoundList_4_Ptr = &m_SoundList_4;
    m_SoundList_5_Ptr = &m_SoundList_5;
    m_SoundList_6_Ptr = &m_SoundList_6;
    m_SoundList_7_Ptr = &m_SoundList_7;
    m_SoundList_8_Ptr = &m_SoundList_8;

    field_8 = 0.001f;
    field_C = 1;
    m_MultichannelStreamedSoundsNum = NULL;
    m_PlayingMonoStreamsNumber = NULL;
    m_MonoStreamsNumber = 0;
    m_Sound = true;
    field_14 = NULL;

    SemaphoreObject = nullptr;
    m_MaxConcurrentSounds = STREAMEDSOUNDBUFFERS_MAX_CONCURRENT_SOUNDS;
    m_CurrentlyPlaying = NULL;

    m_DirectSoundBuffer = nullptr;
    m_DirectSoundBuffer_1 = nullptr;
    m_DirectSound3DBuffer = nullptr;
    m_DirectSound = nullptr;
    DieselPower2DStream = nullptr;
    DieselPower3DStream = nullptr;
    m_DieselPower = nullptr;
    m_DieselPower_1 = nullptr;
    field_50 = nullptr;

    m_DirectSoundChannels = channels;
    m_DirectSoundSampleRate = sampleRate;
    m_DirectSoundBits = 16;

    // The speaker configuration cannot be queried without DirectSound; the
    // neutral value is stereo, which is what the mixer assumes anyway.
    m_SpeakerConfig = SPEAKER_CONFIG_STEREO;

    // No DirectSound/DieselPower device is opened on Linux. Mark the backend
    // undefined so device-specific branches stay inert.
    m_SoundSystem = SOUND_SYSTEM_UNDEFINED;
    SoundRendererId = SOUND_SYSTEM_UNDEFINED;

    m_GlobalPauseCalled = false;
    m_GlobalPause = false;
    m_Muted = false;

    if (initLinuxAudio())
        LogDump::LogA("streamed sound buffers: SDL audio backend opened\n");
    else
        LogDump::LogA("streamed sound buffers: no audio backend on Linux, running silent\n");
}

StreamedSoundBuffers::~StreamedSoundBuffers()
{
    MESSAGE_CLASS_DESTROYED(StreamedSoundBuffers);

    for (unsigned int ind = 0; ind < m_DieselPowerSoundBuffers.size(); ++ind)
        delete m_DieselPowerSoundBuffers[ind];
    for (unsigned int ind = 0; ind < m_StreamDataBufferList.size(); ++ind)
        delete m_StreamDataBufferList[ind];
}

float StreamedSoundBuffers::GetDefaultVolumeForType(int type)
{
    switch (type)
    {
    case 0:
        return DefaultFxVolume;
    case 1:
        return DefaultAmbienceVolume;
    case 2:
        return DefaultMusicVolume;
    case 3:
        return DefaultSpeaksVolume;
    default:
        return 0.0f;
    }
}

void StreamedSoundBuffers::SetListener3DPos(const Vector4f& pos)
{
    // No 3D audio device is open; the listener position is not consumed.
    (void)pos;
}

void StreamedSoundBuffers::SetListener3DOrientation(const Orientation& orient)
{
    (void)orient;
}

void StreamedSoundBuffers::GetListener3DOrientation(Orientation& outOrient)
{
    outOrient = Orientation(0.0f, 0.0f, 0.0f, 0.0f);
}

void StreamedSoundBuffers::GetMaxDistance(Vector4f& outVec) const
{
    // Upstream queries the DieselPower 3D stream or the DirectSound 3D buffer
    // (StreamedSoundBuffers.cpp @43CFD0). Neither device exists on Linux --
    // m_DieselPower_1 and m_DirectSound3DBuffer stay nullptr -- so there is
    // nothing to query; return the neutral vector. Callers only use it to
    // position sounds in the (silent) mixer.
    outVec = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
}

void StreamedSoundBuffers::UpdateSoundBuffers()
{
    // No streaming backend yet; nothing to advance.
}

void StreamedSoundBuffers::WaitForSoftPause()
{
    const int startTime = Timer::GetMilliseconds();

    while (m_GlobalPauseCalled)
    {
        UpdateSoundBuffers();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    const int interval = Timer::GetMilliseconds() - startTime;
    if (interval > 10)
        LogDump::LogA("MeasureWaitForSoftPause slept %dms\n", interval);
}

void StreamedSoundBuffers::_43D200(LPDIRECTSOUNDBUFFER, const float, const int, const int, const int)
{
    // Upstream is empty; kept so StreamedSoundBuffer::Play links.
}

void StreamedSoundBuffers::RemoveSoundBufferFromList(StreamedSoundBuffer* soundbuffer)
{
    // A later slot may reuse this address for a different stream.
    linuxPcmCache().erase(soundbuffer);
    bool sndbuffound = false;
    std::vector<StreamedSoundBuffer*> soundbufferstemplist;
    soundbufferstemplist.reserve(m_StreamDataBufferList.size());

    for (unsigned int i = 0; i < m_StreamDataBufferList.size(); ++i)
        if (m_StreamDataBufferList[i] == soundbuffer)
            sndbuffound = true;
        else
            soundbufferstemplist.push_back(m_StreamDataBufferList[i]);

    m_StreamDataBufferList.swap(soundbufferstemplist);

    if (sndbuffound)
    {
        if (soundbuffer->Channels <= 1)
        {
            if (soundbuffer->Channels == 1)
                if (soundbuffer->Flags.Started)
                    m_PlayingMonoStreamsNumber--;
                else
                    m_MonoStreamsNumber--;
        }
        else
            m_MultichannelStreamedSoundsNum--;
    }
}

//  Purpose: Linux one-shot playback for StreamedSoundBuffer::Play
//  (called from the shared Play/Stop with PLATFORM_LINUX): decode
//  the whole stream via StreamedWAV::DecodeAllPcm (cached per
//  buffer), linear-resample to the 44100 Hz stereo device format
//  (mono duplicated), and start it as an Audio_Linux voice at the
//  buffer's volume. Returns false (silent) when no device, no
//  stream, or decode failed/too large.
bool StreamedSoundBuffers::PlayOneShotLinux(StreamedSoundBuffer* soundBuffer, bool looped)
{
    if (!soundBuffer || !soundBuffer->StreamedWAVSound || !initLinuxAudio())
        return false;

    auto& voices = linuxVoices();
    const auto existing = voices.find(soundBuffer);
    if (existing != voices.end())
    {
        linuxAudio().StopVoice(existing->second);
        linuxAudio().RemoveVoice(existing->second);
        voices.erase(existing);
    }

    auto& cache = linuxPcmCache();
    auto cached = cache.find(soundBuffer);
    if (cached == cache.end())
    {
        std::vector<int16_t> pcm;
        int rate = 0;
        int channels = 0;
        if (!soundBuffer->StreamedWAVSound->DecodeAllPcm(pcm, rate, channels) || rate <= 0 || channels <= 0)
        {
            return false;
        }

        std::vector<int16_t> stereo;
        stereo.reserve(pcm.size() * 2);
        const size_t frames = pcm.size() / (size_t)channels;
        const size_t outFrames = static_cast<uint64_t>(frames) * 44100 / rate;
        for (size_t i = 0; i < outFrames; ++i)
        {
            const float srcPos = (float)i * (float)rate / 44100.0f;
            const size_t srcIdx = std::min((size_t)srcPos, frames - 1);
            const size_t nextIdx = std::min(srcIdx + 1, frames - 1);
            const float frac = srcPos - (float)srcIdx;
            for (int c = 0; c < 2; ++c)
            {
                const int srcCh = std::min(c, channels - 1);
                const float a = (float)pcm[srcIdx * (size_t)channels + srcCh];
                const float b = (float)pcm[nextIdx * (size_t)channels + srcCh];
                stereo.push_back((int16_t)(a + (b - a) * frac));
            }
        }
        if (cache.size() >= 64)
            cache.clear();
        cached = cache.emplace(soundBuffer, std::move(stereo)).first;
    }

    const float volume = std::clamp(soundBuffer->Volume, 0.f, 1.f);

    const int id = linuxAudio().AddVoice(cached->second.data(), cached->second.size() * sizeof(int16_t), volume, 0.0f, looped);
    if (id < 0)
        return false;
    linuxAudio().StartVoice(id);
    voices[soundBuffer] = id;
    return true;
}

// Apply an edited volume to an already playing SDL voice, including menu music.
void StreamedSoundBuffers::UpdateOneShotVolumeLinux(StreamedSoundBuffer* soundBuffer, float volume)
{
    const auto it = linuxVoices().find(soundBuffer);
    if (it != linuxVoices().end())
        linuxAudio().SetVoiceVolume(it->second, std::clamp(volume, 0.f, 1.f));
}

//  Purpose: stop a Linux one-shot voice started by
//  PlayOneShotLinux (called from StreamedSoundBuffer::Stop).
void StreamedSoundBuffers::StopOneShotLinux(StreamedSoundBuffer* soundBuffer)
{
    auto& voices = linuxVoices();
    const auto it = voices.find(soundBuffer);
    if (it == voices.end())
        return;
    linuxAudio().StopVoice(it->second);
    linuxAudio().RemoveVoice(it->second);
    voices.erase(it);
}

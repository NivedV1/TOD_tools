#include "StreamedWAV.h"
#include "StreamedSoundBuffers.h"
#include "LogDump.h"

SoundBufferInfo StreamedWAV::EmptySoundBufferInfo;
std::vector<SoundBufferInfo> StreamedWAV::SoundBuffersList;

SoundBufferInfo* StreamedWAV::CheckIfSoundBufferIsUsed(char* ptr)
{
    if (SoundBuffersList.size() <= NULL)
        return &EmptySoundBufferInfo;

    unsigned int ind = 0;
    while (SoundBuffersList[ind].m_BufferPtr != ptr ||
        !SoundBuffersList[ind].m_Used)
        if (++ind >= SoundBuffersList.size())
            return &EmptySoundBufferInfo;
    return &SoundBuffersList[ind];
}

size_t StreamedWAV::OggReadCallback(void* buff, size_t size, size_t nmemb, void* datasource)
{
    return ((FileBuffer*)datasource)->Read(buff, size * nmemb);
}

int StreamedWAV::OggSeekCallback(void* datasource, INT64 pos, int seektype)
{
    switch (seektype)
    {
    case 0:
        ((FileBuffer*)datasource)->Seek((int)pos);
        return 0;
    case 1:
        ((FileBuffer*)datasource)->Seek(((FileBuffer*)datasource)->GetPosition() + (int)pos);
        return 0;
    case 2:
        ((FileBuffer*)datasource)->Seek(((FileBuffer*)datasource)->GetSize() - (int)pos);
        return 0;
    default:
        LogDump::LogA("OggSeekCallBack - unknown seek-type (%i)\n", seektype);
        return 0;
    }
}

int StreamedWAV::OggCloseCallback(void* datasource)
{
    //  Vorbisfile hands back the pointer handed to ov_open_callbacks, typed
    //  void*, so `delete datasource` resolves to the GLOBAL operator delete.
    //  The datasource is a FileBuffer, which allocates through
    //  FileBuffer::operator new (MemoryManager/SystemSubAllocator -> malloc)
    //  and must therefore be released through FileBuffer::operator delete
    //  (MemoryManager::ReleaseMemory). Deleting the void* skipped the class
    //  delete and freed an engine allocation with the CRT operator
    //  (AddressSanitizer: alloc-dealloc-mismatch malloc vs operator delete).
    delete static_cast<FileBuffer*>(datasource);
    return 0;
}

long StreamedWAV::OggTellCallback(void* datasource)
{
    return ((FileBuffer*)datasource)->GetPosition();
}

StreamedWAV::StreamedWAV(unsigned int sampleRate)
{
    MESSAGE_CLASS_CREATED(StreamedWAV);

    m_FileName;
    m_Channels = -1;
    m_BlockAlign = -1;
    m_SamplesPerSec = -1;
    m_AverageBytesPerSec = -1;
    m_ChunkSize = -1;
    m_Samples = -1;
    field_34 = -1;
    m_BytesPerSample = 0.f;
    memset(m_ChunkId, 0, sizeof(m_ChunkId));
    m_SoundFormat = FORMAT_UNSET;
    m_Flags.m_FlagsBits.HasSoundFile = false;
    m_Flags.m_FlagsBits._3 = true;
    m_FileHandle = NULL;
    m_WavFile = nullptr;
    m_OggInfo = nullptr;
    m_SampleRate = sampleRate;
    m_SoundBufferPtr = nullptr;

    if (sampleRate <= NULL)
        return;

    m_SoundBufferPtr = new char[sampleRate];

    SoundBuffersList.push_back({ true, m_SoundBufferPtr });
}

StreamedWAV::StreamedWAV(unsigned int sampleRate, const char* soundFile)
{
    m_Channels = -1;
    m_BytesPerSample = 0.f;
    m_BlockAlign = -1;
    m_SamplesPerSec = -1;
    m_ChunkSize = -1;
    m_Samples = -1;
    field_34 = -1;
    m_FileHandle = NULL;
    m_WavFile = nullptr;
    m_OggInfo = nullptr;
    m_Flags.m_FlagsBits.HasSoundFile = true;
    m_SampleRate = sampleRate;

    SoundBuffersList.reserve(12);

    String::ToLowerCase((char*)soundFile);
    m_FileName = soundFile;

    if (m_FileName.Equal("ogg"))
        m_SoundFormat = FORMAT_OGG;
    else if (m_FileName.Equal("wav"))
        m_SoundFormat = FORMAT_WAV;
    else if (m_FileName.Equal("xbwav"))
        m_SoundFormat = FORMAT_XBOX;
    else
        m_SoundFormat = FORMAT_UNSET;
}

StreamedWAV::~StreamedWAV()
{
    DestroySoundBuffers(true);

    if (m_SoundBufferPtr)
    {
        SoundBufferInfo* _usedbuf = CheckIfSoundBufferIsUsed(m_SoundBufferPtr);
        if (_usedbuf)
            _usedbuf->m_Used = false;
        m_SoundBufferPtr = nullptr;
    }

    m_Flags.m_FlagsBits.SoundBufferInUse = false;

    if (m_WavFile)
    {
        WaitForSingleObject(StreamedSoundBuffers::SemaphoreObject, INFINITE);
        delete m_WavFile;
        ReleaseSemaphore(StreamedSoundBuffers::SemaphoreObject, 1, 0);
    }

    MESSAGE_CLASS_DESTROYED(StreamedWAV);
}

void StreamedWAV::DestroySoundBuffers(bool unk)
{
    if (m_SoundFormat == FORMAT_OGG)
    {
        if (m_OggInfo && ov_pcm_seek(m_OggInfo, NULL))
            LogDump::LogA("DeInit: %s\n", m_FileName.m_Str);
    }
    else
        if (m_WavFile && m_WavFile->IsFileOpen())
            m_WavFile->_WriteBufferAndSetToStart();

    if (m_SoundFormat == FORMAT_OGG && unk)
    {
        if (m_OggInfo)
        {
            ov_clear(m_OggInfo);
            m_OggInfo = nullptr;
            field_34 = -1;
            memset(m_ChunkId, 0, sizeof(m_ChunkId));
            m_Flags.m_FlagsBits.Initialised = false;
            m_Flags.m_FlagsBits._1 = false;

            return;
        }
    }
    else
        if (m_FileHandle && m_WavFile && unk && m_WavFile->m_FileHandle)
        {
            m_WavFile->m_FileHandle->FlushAndClose(m_FileHandle);
            m_WavFile->m_FileHandle->ReleaseFileHandle();
            m_FileHandle = NULL;
        }

    memset(m_ChunkId, 0, sizeof(m_ChunkId));
    m_Flags.m_FlagsBits.Initialised = false;
    m_Flags.m_FlagsBits._1 = false;
}

bool StreamedWAV::OpenSoundFile(bool a1)
{
    if (!m_Flags.m_FlagsBits.HasSoundFile ||
        m_Flags.m_FlagsBits.Initialised &&
        m_Flags.m_FlagsBits.SoundBufferInUse &&
        m_Flags.m_FlagsBits._1 &&
        (m_WavFile || m_OggInfo))
        return true;

    switch (m_SoundFormat)
    {
    case FORMAT_OGG:
        return OpenOGG(a1);
    case FORMAT_WAV:
    case FORMAT_XBOX:
        return OpenWAV(a1);
    default:
        return false;
    }
}

bool StreamedWAV::TryLocateCurrentStreamFile() const
{
    return (m_WavFile || m_OggInfo) && FileBuffer::FindFileEverywhere(m_FileName.m_Str, 0);
}

void StreamedWAV::RemoveSoundBuffer()
{
    if (m_SoundBufferPtr)
    {
        SoundBufferInfo* sbi = CheckIfSoundBufferIsUsed(m_SoundBufferPtr);
        if (sbi->m_BufferPtr)
            sbi->m_Used = false;

        m_SoundBufferPtr = nullptr;
    }

    m_Flags.m_Flags &= 0xFFFFFFFE;
}

//  NOTE: @40F9F0 is a SecuROM hook thunk: the entry jumps through the
//  protection slot at 0x12B0534, which resolves to the wrapped entry
//  @131A0A0 at runtime (source_binary_map: thunk_FUN_0131a0a0). The real body
//  lives in the encrypted .securom section, so it is not recoverable from the
//  static dump. Keep the conservative behaviour rather than inventing the
//  streaming/decoding logic.
int StreamedWAV::ReadNextPiece(const bool flushbuffers)
{
    if (!m_Flags.m_FlagsBits.Initialised)
    {
        LogDump::LogA("ReadNextPiece() - Init() not called. ");
    }

    return NULL;
}

bool StreamedWAV::OpenOGG(bool createnew)
{
    if (!createnew)
        return true;

    if (!m_OggInfo)
    {
        FileBuffer* f = new FileBuffer(m_FileName.m_Str, 0x21, true);

        if (!f->IsFileOpen())
        {
            m_Flags.m_Flags &= 0xFFFFFFF9;
            return false;
        }

        m_OggInfo = new OggVorbis_File;
        ov_callbacks callbacks;
        callbacks.close_func = OggCloseCallback;
        callbacks.seek_func = OggSeekCallback;
        callbacks.tell_func = OggTellCallback;
        callbacks.read_func = OggReadCallback;

        ov_open_callbacks(f, m_OggInfo, nullptr, NULL, callbacks);
    }

    vorbis_info* vi = ov_info(m_OggInfo, -1);
    ogg_int64_t pcmt = ov_pcm_total(m_OggInfo, -1);

    m_Channels = vi->channels;
    m_SamplesPerSec = vi->rate;
    m_Samples = (int)pcmt;
    m_BytesPerSample = 2.f;
    m_BlockAlign = 0;
    m_ChunkSize = m_Channels * 2 * (int)pcmt;
    field_C = m_ChunkSize;
    m_Flags.m_Flags = m_Flags.m_Flags & 0xFFFFFFF7 | 7;

    return true;
}

//  Purpose: decode the entire stream to 16-bit PCM (Linux
//  one-shot backend helper; the native path feeds chunks to the
//  DieselPower stream thread instead). Opens a fresh FileBuffer
//  by name (the OggCloseCallback owns/deletes it via ov_clear,
//  mirroring OpenOGG), decodes with vorbisfile and caps at
//  32M samples so long music streams stay silent rather than
//  buffering unboundedly.
bool StreamedWAV::DecodeAllPcm(std::vector<int16_t>& outSamples, int& outRate, int& outChannels)
{
    outSamples.clear();
    outRate = 0;
    outChannels = 0;

    FileBuffer* f = new FileBuffer(m_FileName.m_Str, 0x21, true);
    if (!f->IsFileOpen())
    {
        delete f;
        return false;
    }

    OggVorbis_File vf;
    ov_callbacks callbacks;
    callbacks.read_func = OggReadCallback;
    callbacks.seek_func = OggSeekCallback;
    callbacks.tell_func = OggTellCallback;
    callbacks.close_func = OggCloseCallback;
    if (ov_open_callbacks(f, &vf, nullptr, 0, callbacks) < 0)
    {
        // Vorbis assumes ownership only on a successful open.
        delete f;
        return false;
    }

    vorbis_info* vi = ov_info(&vf, -1);
    if (!vi || vi->rate <= 0 || vi->channels <= 0)
    {
        ov_clear(&vf);
        return false;
    }
    outRate = vi->rate;
    outChannels = vi->channels;

    int16_t buf[8192];
    int bytes = 0;
    while ((bytes = ov_read(&vf, (char*)buf, sizeof(buf), 0, 2, 1, nullptr)) > 0)
    {
        if (outSamples.size() + (size_t)(bytes / 2) > (size_t)32 * 1024 * 1024)
        {
            ov_clear(&vf);
            outSamples.clear();
            return false;
        }
        outSamples.insert(outSamples.end(), buf, buf + bytes / 2);
    }
    ov_clear(&vf);
    return !outSamples.empty();
}

bool StreamedWAV::OpenWAV(bool createnew)
{
    if (!m_WavFile)
        m_WavFile = new FileBuffer(m_FileName.m_Str, 0x61, false);

    if (!createnew)
        return true;

    if (!m_WavFile->IsFileOpen() && m_WavFile->m_FileHandle)
    {
        m_FileHandle = m_WavFile->m_FileHandle->CreateFile_();
        m_WavFile->m_FileHandle->SetFileHandle(m_FileHandle);

        if (m_FileHandle)
            m_WavFile->_WriteBufferAndSetToStart();
    }

    if (!m_WavFile->IsFileOpen())
    {
        ReleaseSemaphore(StreamedSoundBuffers::SemaphoreObject, 1, 0);
        return false;
    }

    m_Flags.m_FlagsBits._3 = true;

    m_WavFile->Read(&m_ChunkId, sizeof(m_ChunkId));

#ifdef INCLUDE_FIXES
    if (strncmp(m_ChunkId, "RIFF", sizeof(m_ChunkId)))
        return false;
#else
    strncmp(m_ChunkId, "RIFF", 4);
#endif

    m_WavChunkSize = m_WavFile->ReadIntLittleToBigEndian();

    m_WavFile->Read(&m_ChunkId, sizeof(m_ChunkId));

#ifdef INCLUDE_FIXES
    if (strncmp(m_ChunkId, "WAVE", sizeof(m_ChunkId)))
        return false;
#else
    strncmp(m_ChunkId, "WAVE", sizeof(m_ChunkId));
#endif

    m_Flags.m_Flags &= 0xFFFFFFFD;
    m_BlockAlign = 0;

    if (m_WavFile->Read(&m_ChunkId, sizeof(m_ChunkId)) != sizeof(m_ChunkId))
    {
        m_Samples = m_ChunkSize / (int)(m_Channels * m_BytesPerSample);
        m_Flags.m_FlagsBits.Initialised = true;

        return true;
    }

    while (strncmp(m_ChunkId, "fmt", sizeof(m_ChunkId)) == NULL)
    {
        unsigned int pcm_chunksize = m_WavFile->ReadIntLittleToBigEndian();
        unsigned short pcm_format_tag = m_WavFile->ReadShortLittleToBigEndian();
        unsigned short pcm_channels = m_WavFile->ReadShortLittleToBigEndian();
        unsigned int pcm_samplespersec = m_WavFile->ReadIntLittleToBigEndian();
        unsigned int pcm_avbytespersec = m_WavFile->ReadIntLittleToBigEndian();
        unsigned short pcm_align = m_WavFile->ReadShortLittleToBigEndian();
        unsigned short pcm_bitspersample = m_WavFile->ReadShortLittleToBigEndian();

        m_Channels = pcm_channels;
        m_SamplesPerSec = pcm_samplespersec;
        m_AverageBytesPerSec = pcm_avbytespersec;
        m_BlockAlign = pcm_align;

        //  Native @40F379 compares wFormatTag against 0x69 (105). For
        //  this tag the header's own nBlockAlign/nAvgBytesPerSec are
        //  discarded and synthesized as 36 bytes per channel per
        //  64-sample block: m_BlockAlign = channels * 36 and
        //  m_AverageBytesPerSec = channels * 36 * samplesPerSec / 64
        //  (288 bits / 64 samples = 4.5 bits/sample/channel, an ADPCM-
        //  family layout; the codec name is not present in the binary).
        constexpr unsigned short WAVE_FORMAT_TAG_0x69 = 0x69;
        if (pcm_format_tag == WAVE_FORMAT_TAG_0x69)
        {
            m_BlockAlign = m_Channels * 36;
            m_AverageBytesPerSec = (m_Channels * 36) * m_SamplesPerSec / 64;
        }

        m_BytesPerSample = pcm_format_tag == WAVE_FORMAT_PCM ? pcm_bitspersample / 8 : pcm_bitspersample * 0.125f;

        for (unsigned int i = pcm_chunksize - 16; i > 0; --i)
            m_WavFile->ReadBlock();

        m_Flags.m_Flags |= 2;

        if (m_WavFile->Read(&m_ChunkId, sizeof(m_ChunkId)) != sizeof(m_ChunkId))
        {
            m_Samples = m_ChunkSize / (int)(m_Channels * m_BytesPerSample);
            m_Flags.m_FlagsBits.Initialised = true;

            return true;
        }

        if (strncmp(m_ChunkId, "data", sizeof(m_ChunkId)))
        {
            for (unsigned int i = m_WavFile->ReadIntLittleToBigEndian(); i > 0; --i)
                m_WavFile->ReadBlock();

            if (m_WavFile->Read(&m_ChunkId, sizeof(m_ChunkId)) != sizeof(m_ChunkId))
            {
                m_Samples = m_ChunkSize / (int)(m_Channels * m_BytesPerSample);
                m_Flags.m_FlagsBits.Initialised = true;

                return true;
            }
        }
    }

    m_ChunkSize = m_WavFile->ReadIntLittleToBigEndian();
    field_C = m_ChunkSize;
    m_Samples = m_ChunkSize / (int)(m_Channels * m_BytesPerSample);
    m_Flags.m_FlagsBits.Initialised = true;

    return true;
}

void* StreamedWAV::operator new(size_t size)
{
    if (!MemoryManager::Released)
        return MemoryManager::AllocatorsList[DEFAULT]->Allocate_A(size, NULL, NULL);
    else
        return nullptr;
}

void* StreamedWAV::operator new[](size_t size)
{
    if (!MemoryManager::Released)
        return MemoryManager::AllocatorsList[DEFAULT]->Allocate_A(size, NULL, NULL);
    else
        return nullptr;
}

void StreamedWAV::operator delete(void* ptr)
{
    if (ptr)
        MemoryManager::AllocatorsList[DEFAULT]->Free(ptr);
    ptr = nullptr;
}
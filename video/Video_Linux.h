#pragma once

#include <cstdint>
#include <vector>

// FFmpeg headers do not self-guard; they must be wrapped in extern "C".
// Pre-include the STL headers FFmpeg 62 transitively pulls in (<algorithm>
// et al.) so their templates are seen with C++ linkage first — templates
// inside a C linkage block are illegal on libstdc++ 15.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <vector>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
}

// FFmpeg-based replacement for binkw32.dll. It decodes any format FFmpeg
// supports (including Bink video) into RGBA frames for the OpenGL texture path.
class Video_Linux
{
public:
    Video_Linux();
    ~Video_Linux();

    bool Open(const char* path);
    // The caller owns the AVIO context and keeps it alive until Close().
    bool Open(AVIOContext& input);
    bool NextFrame();
    bool ToRGBA(std::vector<uint8_t>& out);

    int Width() const { return m_Width; }
    int Height() const { return m_Height; }
    double FrameRate() const { return m_FrameRate; }
    bool Failed() const { return m_Failed; }
    void Close();

private:
    bool OpenInput(const char* path, AVIOContext* input);

    AVFormatContext* m_Format;
    AVCodecContext*  m_Codec;
    AVFrame*         m_Frame;
    AVPacket*        m_Packet;
    SwsContext*      m_Sws;
    int              m_StreamIndex;
    int              m_Width;
    int              m_Height;
    double           m_FrameRate;
    bool             m_Draining;
    bool             m_Failed;
};

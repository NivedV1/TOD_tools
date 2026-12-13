#include "Surface.h"
#include "LogDump.h"

#include <algorithm>

void Surface::SetupSurface(unsigned int width, unsigned int height)
{
    m_ImageWidth = width;
    m_ImageHeight = height;
    m_TextureWidth = 1;
    m_TextureHeight = 1;

    if (width > 1)
        do
            m_TextureWidth = m_TextureWidth * 2;
    while (m_TextureWidth < m_ImageWidth);

    if (height > 1)
        do
            m_TextureHeight = m_TextureHeight * 2;
    while (m_TextureHeight < m_ImageHeight);

    unsigned int totalColors = m_TextureWidth * m_BitsPerPixel * m_TextureHeight + 7;
    totalColors += (totalColors >> 31) & 7;
    totalColors = totalColors >> 3;

    m_SurfacePixels = new char[totalColors];
    memset(m_SurfacePixels, NULL, totalColors);
}

void Surface::CreateCanvasBuffer()
{
    m_Canvas = new char[1024];
    ZeroMemory(m_Canvas, sizeof(m_Canvas));
}

Surface::Surface(unsigned int width, unsigned int height)
{
    MESSAGE_CLASS_CREATED(Surface);

    m_SurfacePixels = nullptr;
    m_Canvas = nullptr;
    m_TextureWidth = NULL;
    m_TextureHeight = NULL;
    m_ImageWidth = NULL;
    m_ImageHeight = NULL;
    field_4 = NULL;
    m_BitsPerPixel = 32;

    SetupSurface(width, height);
}

Surface::~Surface()
{
    MESSAGE_CLASS_DESTROYED(Surface);

    delete m_Canvas;
    delete m_SurfacePixels;
}

void Surface::SetPixelColor(const unsigned int x, const unsigned int y, const ColorRGB& clr)
{
    //  Native @42F8C7 shifts the pixel index left by 2 (x4 for the
    //  32-bit ARGB layout) before the byte writes; without it, writes
    //  overlapped neighbouring pixels and garbled generated surfaces
    //  (e.g. the checkerboard fallback textures drew as a white band
    //  with stripes instead of a black/white grid).
    uint32_t pixelOffset = (x + y * m_TextureWidth) * 4;
    uint8_t* pixelColorData = (uint8_t*)ALIGN_4BYTES(m_SurfacePixels);

    pixelColorData[pixelOffset++] = (uint8_t)(clr.a * 255.f);
    pixelColorData[pixelOffset++] = (uint8_t)(clr.r * 255.f);
    pixelColorData[pixelOffset++] = (uint8_t)(clr.g * 255.f);
    pixelColorData[pixelOffset++] = (uint8_t)(clr.b * 255.f);
}

void Surface::SetPixelColor(const unsigned int x, const unsigned int y, const char clr)
{
    if (m_BitsPerPixel == 8)
        m_SurfacePixels[m_TextureWidth * y + x] = clr;

    if (m_BitsPerPixel == 4)
    {
        int odd = (m_TextureWidth * y + x) & 0x80000001;

        if (odd < 0)
            odd = (((char)odd - 1) | 0xFFFFFFFE) == -1;
        else
            odd = odd == 0;

        char* const clr_current = &m_SurfacePixels[(m_TextureWidth * y + x) / 2];
        if (odd)
            *clr_current = clr | *clr_current & 240;
        else
            *clr_current = (16 * clr) | *clr_current & 15;
    }
}

namespace
{
    //  @408F50: RGB -> HSV. The hue is returned in sixths of a turn.
    void RGBToHSV(const float r, const float g, const float b, float& h, float& s, float& v)
    {
        const float maximum = std::max(r, std::max(g, b));
        const float minimum = std::min(r, std::min(g, b));
        const float delta = maximum - minimum;

        v = maximum;

        if (delta == 0.f)
        {
            h = -1.f;
            s = 0.f;
            return;
        }

        if (maximum == r)
            h = (g - b) / delta;
        else if (maximum == g)
            h = 2.f + (b - r) / delta;
        else
            h = 4.f + (r - g) / delta;

        if (h < 0.f)
            h += 6.f;

        s = delta / maximum;
    }

    //  @408AE0: HSV -> RGB, the inverse of RGBToHSV.
    void HSVToRGB(const float h, const float s, const float v, float& r, float& g, float& b)
    {
        if (h < 0.f)
        {
            r = g = b = v;
            return;
        }

        const int sector = (int)h % 6;
        const float frac = h - (float)((int)h);
        const float p = v * (1.f - s);
        const float q = v * (1.f - s * frac);
        const float t = v * (1.f - s * (1.f - frac));

        switch (sector)
        {
        case 0: r = v; g = t; b = p; break;
        case 1: r = q; g = v; b = p; break;
        case 2: r = p; g = v; b = t; break;
        case 3: r = p; g = q; b = v; break;
        case 4: r = t; g = p; b = v; break;
        default: r = v; g = p; b = q; break;
        }
    }

    //  @409050: adjust a colour for the PS2 palette. Nearly black colours are
    //  left untouched; every other colour has its saturation scaled by
    //  0.896861 and its value remapped to value * 0.925 + 0.0754902.
    void ConvertColorToPS2(ColorRGB& clr)
    {
        if (clr.r < 0.01f && clr.g < 0.01f && clr.b < 0.01f)
            return;

        float h, s, v;
        RGBToHSV(clr.r, clr.g, clr.b, h, s, v);

        s *= 0.89686096f;
        v = v * 0.925f + 0.0754902f;

        float r, g, b;
        HSVToRGB(h, s, v, r, g, b);

        clr.r = clamp(r, 0.f, 1.f);
        clr.g = clamp(g, 0.f, 1.f);
        clr.b = clamp(b, 0.f, 1.f);
    }
}

void Surface::ConvertColorsToPS2()
{
    if (m_BitsPerPixel == 32)
    {
        LogDump::LogA("NOTE: Converting a 32bit image to PS2 colors - this might be slow!!\n");

        for (unsigned int x = 0; x < m_ImageWidth; ++x)
            for (unsigned int y = 0; y < m_ImageHeight; ++y)
            {
                ColorRGB clr = GetPixelColor(x, y);
                ConvertColorToPS2(clr);
                SetPixelColor(x, y, clr);
            }
    }
    else
    {
        char* const canvas = (char*)ALIGN_4BYTES(m_Canvas);

        for (int i = 0; i < (int)field_4; ++i)
        {
            const unsigned char a = (unsigned char)canvas[i * 4 + 0];
            const unsigned char r = (unsigned char)canvas[i * 4 + 1];
            const unsigned char g = (unsigned char)canvas[i * 4 + 2];
            const unsigned char b = (unsigned char)canvas[i * 4 + 3];

            ColorRGB clr = { r * (1.f / 255.f), g * (1.f / 255.f), b * (1.f / 255.f), a * (1.f / 255.f) };
            ConvertColorToPS2(clr);

            canvas[i * 4 + 0] = (char)(clr.a * 255.f);
            canvas[i * 4 + 1] = (char)(clr.r * 255.f);
            canvas[i * 4 + 2] = (char)(clr.g * 255.f);
            canvas[i * 4 + 3] = (char)(clr.b * 255.f);
        }
    }
}

unsigned int Surface::GetTotalSurfaceColors() const
{
    return (m_BitsPerPixel * m_TextureWidth * m_TextureHeight + 7) / 8;
}

void Surface::ScaleImage(const unsigned int width, const unsigned int height)
{
    if (width == m_TextureWidth || height == m_TextureHeight)
        return;

    if (width > m_TextureWidth || height > m_TextureHeight)
    {
        LogDump::LogA("WARNING: Trying to scale an image UP! Ignored...\n");
        return;
    }

    //  @42FFF0: box-filter the 32 bit image down by integral factors.
    if (!width || !height || m_BitsPerPixel != 32 || !m_SurfacePixels)
        return;

    const unsigned int scaleX = m_TextureWidth / width;
    const unsigned int scaleY = m_TextureHeight / height;
    if (!scaleX || !scaleY)
        return;

    char* scaledpixels = new char[(size_t)width * height * 4];

    for (unsigned int y = 0; y < height; ++y)
    {
        for (unsigned int x = 0; x < width; ++x)
        {
            unsigned int sums[4] = { 0, 0, 0, 0 };

            for (unsigned int sy = 0; sy < scaleY; ++sy)
            {
                const unsigned char* src = (const unsigned char*)m_SurfacePixels +
                    4 * ((y * scaleY + sy) * m_TextureWidth + x * scaleX);

                for (unsigned int sx = 0; sx < scaleX; ++sx)
                {
                    for (unsigned int c = 0; c < 4; ++c)
                        sums[c] += src[sx * 4 + c];
                }
            }

            unsigned char* dst = (unsigned char*)scaledpixels + 4 * (y * width + x);
            for (unsigned int c = 0; c < 4; ++c)
                dst[c] = (unsigned char)(sums[c] / (scaleX * scaleY));
        }
    }

    delete[] m_SurfacePixels;
    m_SurfacePixels = scaledpixels;
    m_ImageWidth = m_ImageWidth / scaleX;
    m_ImageHeight = m_ImageHeight / scaleY;
    m_TextureWidth = width;
    m_TextureHeight = height;
}

ColorRGB Surface::GetPixelColor(const unsigned int x, const unsigned int y) const
{
    constexpr float flt255 = (float)(1 / 255);
    const unsigned int offset = m_BitsPerPixel == 32 ? (m_TextureWidth * y + x) * 4 : GetPixelColor_A(x, y) * 4;

    return
    {
     (float)m_SurfacePixels[offset + 1] * flt255,
     (float)m_SurfacePixels[offset + 2] * flt255,
     (float)m_SurfacePixels[offset + 3] * flt255,
     (float)m_SurfacePixels[offset]     * flt255
    };
}

unsigned char Surface::GetPixelColor_A(const unsigned int x, const unsigned int y) const
{
    if (m_BitsPerPixel == 8)
        return m_SurfacePixels[m_TextureWidth * y + x];

    if (m_BitsPerPixel == 4)
    {
        int odd = (m_TextureWidth * y + x) & 0x80000001;

        if (odd < 0)
            odd = (((char)odd - 1) | 0xFFFFFFFE) == -1;
        else
            odd = odd == 0;

        if (odd)
            return m_SurfacePixels[(m_TextureWidth * y + x) / 2] & 15;
        else
            return m_SurfacePixels[(m_TextureWidth * y + x) / 2] >> 4;
    }

    return NULL;
}

void Surface::SetSurfaceColorPalette(const unsigned int colors)
{
    if (colors == 256)
        m_BitsPerPixel = 8;
    if (colors == 16)
        m_BitsPerPixel = 4;

    CreateCanvasBuffer();

    unsigned int storagesize = m_BitsPerPixel * m_TextureWidth * m_TextureHeight + 7;
    storagesize = ((*((char*)&storagesize + 1) & 7) + storagesize) >> 3;

    delete[] m_SurfacePixels;
    m_SurfacePixels = new char[storagesize];

    memset(m_SurfacePixels, NULL, storagesize);
}

void Surface::CopyCanvas(const char* const canvas, const unsigned int canvassize, int* const a3)
{
    field_4 = a3;
    memcpy(m_Canvas, canvas, canvassize);
}
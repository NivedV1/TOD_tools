#include "Font.h"
#include "FrameBuffer.h"
#include "LogDump.h"
#include "TextAsset.h"

#include <algorithm>
#include <cmath>
#include <cstring>

Font* g_Font;

uint32_t Font::CharactersDrawn = 0;
const int Font::_9B38D4 = 0x00008000;
const float Font::_9B38D8 = (float)0xFFFF7F7F;
const unsigned int Font::GlyphsColorsArray[8192] = {};
Font::Glyph Font::Glyphs[138];
Font::GlyphInfo Font::GlyphsInfo =
{
    138,
    18,
    Glyphs,
    GlyphsColorsArray
};

Font::Font()
{
    MESSAGE_CLASS_CREATED(Font);

    field_0 = NULL;
    field_4 = NULL;
    FontTexture = nullptr;
    GlyphsList = {};
    field_54 = NULL;
    GlyphsMap = NULL;

    Color = -1;
    HorizontalSpacing = NULL;
    VerticalSpacing = 0.f;
    ScaleX = 1.f;
    ScaleY = 0.f;
    field_24 = 0.f;
    field_28 = 0.f;
    field_2C = 0.f;
    field_30 = _9B38D4;
    field_34 = _9B38D8;
    field_38 = 0x88;
    field_3A = 0;
    field_8 = NULL;
    field_C = NULL;
    GlyphsTotalWidth = 0.f;
    field_5C = 1.f;
    field_60 = 1.f;
}

Font::Font(const GlyphInfo& glyphsInfo)
{
    MESSAGE_CLASS_CREATED(Font);

    field_0 = NULL;
    FontTexture = nullptr;
    GlyphsList = {};
    field_54 = NULL;
    GlyphsMap = NULL;

    if (!g_Font)
        g_Font = this;

    Color = -1;
    HorizontalSpacing = NULL;
    VerticalSpacing = 0.f;
    ScaleY = 0.f;
    field_30 = _9B38D4;
    field_8 = NULL;
    field_C = NULL;
    ScaleX = 1.f;
    field_34 = _9B38D8;

    CreateBakedFont(glyphsInfo);

    field_38 = field_38 & 0xFFFFE09A | 0x88;
    field_5C = 1.f;
    field_60 = 1.f;
}

void Font::CreateBakedFont(const GlyphInfo& glyphsInfo)
{
    LogDump::LogA("Creating baked font...\n");

    field_4 = glyphsInfo.field_4;

    //  @41E6D0: the baked texture is a square grid of glyph cells. The side is
    //  the next power of two that holds ceil(sqrt(total glyphs)) cells, and the
    //  height is the number of rows rounded up to either half or the full side.
    const int gridSize = (int)ceil(sqrt((float)glyphsInfo.m_TotalGlyphs)) * (int)field_4;
    int textureWidth = 1;
    while (textureWidth < gridSize)
        textureWidth <<= 1;

    const int glyphsPerRow = textureWidth / (int)field_4;
    const int remainder = textureWidth % (int)field_4;
    const int halfSide = (textureWidth - remainder) / 2;
    const int rows = (glyphsPerRow + (int)glyphsInfo.m_TotalGlyphs - 1) / glyphsPerRow;

    int textureHeight = rows * (int)field_4;
    if (textureHeight <= halfSide)
        textureHeight = halfSide;
    else
        textureHeight = textureWidth;

    //  Width of one glyph in texture coordinates (17/256 for the 18px cell).
    field_24 = ((float)field_4 - 1.f) / (float)textureHeight;

    //  Palette used while expanding the 4 bit color table. The exact value at
    //  @9B3900 is not readable from the truncated binary; 1/16 is the natural
    //  sixteen step alpha ramp (the palette index is a 4 bit value).
    const float paletteAlphaStep = 1.f / 16.f;
    ColorRGB palette[16];
    for (int i = 0; i < 16; ++i)
        palette[i] = ColorRGB(1.f, 1.f, 1.f, (float)i * paletteAlphaStep);

    Surface* const surface = new Surface(textureWidth, textureHeight);

    unsigned int pixelIndex = 0;
    for (int y = 0; y < textureHeight; ++y)
    {
        for (int x = 0; x < textureWidth; ++x, ++pixelIndex)
        {
            const unsigned int colorIndex =
                (glyphsInfo.m_FontColorsTable[pixelIndex >> 3] >> (28 - 4 * (pixelIndex & 7))) & 0xF;
            surface->SetPixelColor(x, y, palette[colorIndex]);
        }
    }

    MutableTextureBuffer* const mutableTexture = new MutableTextureBuffer(surface);
    FontTexture = new Texture(mutableTexture);
    delete mutableTexture;

    float totalWidth = 0.f;
    for (unsigned int i = 0; i < glyphsInfo.m_TotalGlyphs; ++i)
    {
        GlyphsList.push_back(glyphsInfo.m_GlyphsInfoArray[i]);
        totalWidth += glyphsInfo.m_GlyphsInfoArray[i].Width;
    }

    GlyphsTotalWidth = totalWidth / (float)GlyphsList.size() + 1.f;

    FillGlyphMapInfo();
}

void Font::FillGlyphMapInfo()
{
    delete GlyphsMap;

    GlyphsMap = new std::map<uint16_t, Glyph*>;

    if (GlyphsList.size())
    {
        for (unsigned int i = 0; i < GlyphsList.size(); ++i)
            GlyphsMap->insert({GlyphsList[i].Character, &GlyphsList[i]});
    }
}

const float Font::GetTextWidth(const char* const text) const
{
    float overallWidth = 0.f;
    size_t i = 0;
    const size_t textLength = strlen(text);

    while (i++ < textLength)
    {
        const Glyph* glyph = GetGlyph((short)text[i]);
        if (glyph)
            overallWidth += field_54 & 4 ? ScaleX * GlyphsTotalWidth : ScaleX * glyph->Width;

        overallWidth += HorizontalSpacing;
    }

    return overallWidth;
}

const float Font::GetGameTextWidth(const unsigned short* const text) const
{
    float overallWidth = 0.f;
    size_t i = 0;
    const size_t textLength = TextAsset::GetGameStringLength(text);

    while (i++ < textLength)
    {
        const Glyph* glyph = GetGlyph(text[i]);
        if (glyph)
            overallWidth += field_54 & 4 ? ScaleX * GlyphsTotalWidth : ScaleX * glyph->Width;

        overallWidth += HorizontalSpacing;
    }

    return overallWidth;
}

const Font::Glyph* Font::GetGlyph(const uint16_t letter) const
{
    auto it = GlyphsMap->find(letter);
    if (it != GlyphsMap->end())
        return it->second;
    else
        return nullptr;
}

void Font::GetTextDimensions(Vector4f& outDimensions, const char* const text, const float spriteSizeX) const
{
    outDimensions = { 0.f, 0.f, 0.f, 0.f };

    if (!text || !GlyphsMap)
        return;

    unsigned int lines = 0;
    const char* lineStart = text;

    //  @41E200: the text is split into at most ten lines, the widest line
    //  determines X and the line height (field_4 + VerticalSpacing) * ScaleY
    //  multiplied by the line count determines Y.
    while (*lineStart && lines < 10)
    {
        const char* lineEnd = strchr(lineStart, '\n');
        if (!lineEnd)
            lineEnd = lineStart + strlen(lineStart);

        char lineBuffer[1024];
        const size_t length = std::min<size_t>(lineEnd - lineStart, sizeof(lineBuffer) - 1);
        memcpy(lineBuffer, lineStart, length);
        lineBuffer[length] = '\0';

        outDimensions.x = std::max(outDimensions.x, GetTextWidth(lineBuffer));
        lineStart = *lineEnd ? lineEnd + 1 : lineEnd;
        ++lines;
    }

    outDimensions.y = _41A9D0() * (float)lines;
}

void Font::GetTextDimensions_A(Vector4f& outDimensions, const uint16_t* text, const float scaleX) const
{
    outDimensions = { 0.f, 0.f, 0.f, 0.f };

    if (!text || !GlyphsMap)
        return;

    unsigned int lines = 0;
    const uint16_t* lineStart = text;

    //  @41D310: same calculation as GetTextDimensions for 16 bit game strings.
    while (*lineStart && lines < 10)
    {
        uint16_t lineBuffer[1024];
        size_t length = 0;
        while (lineStart[length] && lineStart[length] != '\n' && length < 1023)
        {
            lineBuffer[length] = lineStart[length];
            ++length;
        }
        lineBuffer[length] = 0;

        outDimensions.x = std::max(outDimensions.x, GetGameTextWidth(lineBuffer));
        lineStart += length;
        if (*lineStart == '\n')
            ++lineStart;
        ++lines;
    }

    outDimensions.y = _41A9D0() * (float)lines;
}

const float Font::_41A9D0() const
{
    return ((float)field_4 + VerticalSpacing) * ScaleY;
}

void Font::SetColor(const uint32_t color)
{
    Color = color | 0xFF000000;
}

namespace
{
    //  @9B38E8: byte color component -> [0, 1].
    const float BYTE_COLOR_SCALE = 1.f / 255.f;

    //  Native layout lines are 0x200 bytes each.
    struct TextLine
    {
        uint16_t    m_Characters[256];
    };

    //  @9B38E0 holds the in-band control characters. That table is inside the
    //  truncated .rdata section, so low ASCII control codes (except newline)
    //  are treated as commands - the native parser copies them verbatim.
    bool IsControlCharacter(const uint16_t character)
    {
        return character < 0x20 && character != '\n';
    }

    void AppendCharacter(uint16_t* const dest, const uint16_t character)
    {
        uint16_t* end = dest;
        while (*end)
            ++end;

        *end++ = character;
        *end = 0;
    }

    void AppendString(uint16_t* const dest, const uint16_t* src)
    {
        uint16_t* end = dest;
        while (*end)
            ++end;

        while ((*end = *src++) != 0)
            ++end;
    }

    //  @41C9F0: split the game string into wrapped lines. Control sequences are
    //  copied verbatim, '-'/'_' stay attached to the current word and a word is
    //  moved to the next line once it would exceed the given width.
    void BuildTextLines(Font* const font, const float maxWidth, const uint16_t* text, std::vector<TextLine>& outLines)
    {
        TextLine line = {};
        TextLine word = {};
        float lineWidth = 0.f;

        while (*text)
        {
            while (*text && IsControlCharacter(*text))
                AppendCharacter(word.m_Characters, *text++);

            const uint16_t character = *text;

            if (character == '-')
                AppendCharacter(word.m_Characters, '-');

            float characterWidth = 0.f;
            if (character == '_' || character == ' ')
            {
                const Font::Glyph* const glyph = font->GetGlyph(character == '_' ? '-' : ' ');
                if (glyph)
                    characterWidth = (font->field_54 & 4 ? font->GlyphsTotalWidth : glyph->Width) * font->ScaleX;
            }

            lineWidth += font->GetGameTextWidth(word.m_Characters);

            if (lineWidth + characterWidth > maxWidth)
            {
                if (character == '_')
                    AppendCharacter(word.m_Characters, '_');

                outLines.push_back(line);
                line = {};
                lineWidth = font->GetGameTextWidth(word.m_Characters);
            }
            else if (character == ' ')
            {
                AppendCharacter(word.m_Characters, ' ');

                const Font::Glyph* const glyph = font->GetGlyph(' ');
                if (glyph)
                    lineWidth += (font->field_54 & 4 ? font->GlyphsTotalWidth : glyph->Width) * font->ScaleX;
            }

            AppendString(line.m_Characters, word.m_Characters);
            word = {};

            if (*text == '\n')
            {
                outLines.push_back(line);
                line = {};
                lineWidth = 0.f;
            }

            ++text;
        }

        if (line.m_Characters[0])
            outLines.push_back(line);

        if (!outLines.empty() && !outLines[0].m_Characters[0])
            outLines.erase(outLines.begin());
    }

    //  @41B9C0: emit one line of glyphs as text quads. The native body derives
    //  the quad from the glyph metrics (UV sizes scaled by the font texture
    //  resolution), optionally rotates it and transforms it through the
    //  virtual HUD before submitting it to the frame buffer. The rotation and
    //  clipping corner cases of the native body are not reproduced here.
    void RenderTextLine(FrameBuffer* const fb, Font* const font, const uint16_t* text, const Vector2f& position)
    {
        if (!font->FontTexture)
            return;

        const float textureWidth = (float)font->FontTexture->m_Resolution.x;
        const float textureHeight = (float)font->FontTexture->m_Resolution.y;

        float penX = position.x;
        const float penY = position.y;
        const int length = TextAsset::GetGameStringLength(text);

        for (int i = 0; i < length; ++i)
        {
            const Font::Glyph* const glyph = font->GetGlyph(text[i]);
            if (!glyph)
                continue;

            const float glyphWidth = (font->field_54 & 4 ? font->GlyphsTotalWidth : glyph->Width) * font->ScaleX;

            const float screenLeft = penX + glyph->X * font->ScaleX;
            const float screenTop = penY + glyph->Y * font->ScaleY;
            const float screenRight = screenLeft + glyph->X2 * textureWidth * font->ScaleX;
            const float screenBottom = screenTop + font->field_24 * textureHeight * font->ScaleY;

            //  Native body: u1 = X1 + field_24, v1 = Height + X2.
            const float textureLeft = glyph->X1 * font->field_5C;
            const float textureTop = glyph->Height * font->field_60;
            const float textureRight = (glyph->X1 + font->field_24) * font->field_5C;
            const float textureBottom = (glyph->Height + glyph->X2) * font->field_60;

            Vector2f screenCorners[4] =
            {
                { screenLeft, screenTop },
                { screenLeft, screenBottom },
                { screenRight, screenTop },
                { screenRight, screenBottom }
            };

            if (font->field_38 & 1)
            {
                const float rotationSin = font->field_28;
                const float rotationCos = font->field_2C;

                for (Vector2f& corner : screenCorners)
                {
                    const float dx = corner.x - position.x;
                    const float dy = corner.y - position.y;
                    corner = { position.x + dx * rotationCos - dy * rotationSin,
                               position.y + dx * rotationSin + dy * rotationCos };
                }

                fb->SubmitRenderText2Command(screenCorners[0], screenCorners[1], screenCorners[2], screenCorners[3],
                    { textureLeft, textureTop }, { textureLeft, textureBottom },
                    { textureRight, textureTop }, { textureRight, textureBottom }, false);
            }
            else
            {
                fb->SubmitRenderTextCommand(screenCorners[0], screenCorners[3],
                    { textureLeft, textureTop }, { textureRight, textureBottom }, false);
            }

            penX += glyphWidth + font->HorizontalSpacing;
        }
    }
}

void Font::DrawText(FrameBuffer* fb, const uint16_t* text, const Vector2f& a3, const Vector2f& pos, const float a5, const float a6, const uint8_t a7)
{
    //  @41CE30: wrap the text into lines, count the glyphs that will be drawn
    //  and submit one text quad per glyph for every visible line.
    std::vector<TextLine> lines;
    BuildTextLines(this, pos.x, text, lines);

    float lineHeight = ((float)field_4 + VerticalSpacing) * ScaleY;
    if (lineHeight == 0.f)
        lineHeight = 1.f;

    const float invLineHeight = 1.f / lineHeight;
    const int firstLine = (int)(a6 * invLineHeight);
    const int lastLine = (int)ceil((pos.y + a6) * invLineHeight);

    const float lineOffset = a6 - (float)firstLine * lineHeight;

    const float x = a3.x;
    float y = a3.y - lineOffset;

    const float savedSpacing = HorizontalSpacing;
    CharactersDrawn = 0;

    for (int lineIndex = firstLine; lineIndex < lastLine; ++lineIndex)
    {
        if (lineIndex < 0 || lineIndex >= (int)lines.size())
            continue;

        const uint16_t* const lineText = lines[lineIndex].m_Characters;
        const int length = TextAsset::GetGameStringLength(lineText);
        for (int i = 0; i < length; ++i)
            if (GetGlyph(lineText[i]))
                ++CharactersDrawn;
    }

    //  @A35DF4 is the character count handed to the renderer, capped at 125.
    const int charactersToDraw = CharactersDrawn > 125 ? 125 : (int)CharactersDrawn;

    if (a5 != 0.f)
    {
        //  @9B38F8: degrees -> radians.
        const float degreesToRadians = 0.017453292f;

        field_38 |= 1;
        field_28 = sinf(a5 * degreesToRadians);
        field_2C = cosf(a5 * degreesToRadians);
    }
    else
    {
        field_38 &= ~1;
    }

    if (a7)
    {
        field_30 = a3.y;
        field_34 = a3.y + pos.y;
    }
    else
    {
        field_30 = _9B38D4;
        field_34 = _9B38D8;
    }

    //  Native layout: the color bytes are stored low to high.
    const Vector4f color =
    {
        (float)(Color & 0xFF) * BYTE_COLOR_SCALE,
        (float)((Color >> 8) & 0xFF) * BYTE_COLOR_SCALE,
        (float)((Color >> 16) & 0xFF) * BYTE_COLOR_SCALE,
        (float)((Color >> 24) & 0xFF) * BYTE_COLOR_SCALE
    };

    fb->SubmitBeginTextCommand(charactersToDraw, FontTexture, color);

    for (int lineIndex = firstLine; lineIndex < lastLine; ++lineIndex)
    {
        if (lineIndex >= 0 && lineIndex < (int)lines.size())
        {
            const uint16_t* const lineText = lines[lineIndex].m_Characters;
            const float lineWidth = GetGameTextWidth(lineText);
            const int length = TextAsset::GetGameStringLength(lineText);

            float lineX = x;
            switch (field_8)
            {
            case 1:
                lineX = x + pos.x - lineWidth;
                break;
            case 2:
                lineX = x + (pos.x - lineWidth) * 0.5f;
                break;
            case 3:
                if (length > 1)
                    HorizontalSpacing = (pos.x - lineWidth) / (float)(length - 1);
                break;
            default:
                break;
            }

            Vector2f linePosition = { lineX, y };
            if (a5 != 0.f)
            {
                const float dx = lineX - a3.x;
                const float dy = y - a3.y;
                linePosition.x = a3.x + dx * field_2C - dy * field_28;
                linePosition.y = a3.y + dx * field_28 + dy * field_2C;
            }

            RenderTextLine(fb, this, lineText, linePosition);
        }

        y += lineHeight;
    }

    fb->SubmitEndTextCommand();

    HorizontalSpacing = savedSpacing;
}

void Font::MakeCharactersMap(GlyphInfo& GlyphsInfo)
{
    Font::Glyph* glyphs = GlyphsInfo.m_GlyphsInfoArray;

    //  @938E10: the native body fills all 138 entries. The disassembly dump
    //  ends at 0x93B30F (entry 86, character 220), so only the entries below
    //  are recoverable from the available evidence.
    glyphs[0] = { 97, 1, 4, 10.854492f, 0, 0, 0.06640625f, 0 };
    glyphs[1] = { 98, 2, 0, 10.854492f, 0.0703125f, 0, 0.06640625f, 0 };
    glyphs[2] = { 99, 1, 4, 10.854492f, 0.140625f, 0, 0.06640625f, 0 };
    glyphs[3] = { 100, 1, 0, 10.854492f, 0.2109375f, 0, 0.06640625f, 0 };
    glyphs[4] = { 101, 1, 4, 10.854492f, 0.28125f, 0, 0.06640625f, 0 };
    glyphs[5] = { 102, 1, 0, 10.854492f, 0.3515625f, 0, 0.06640625f, 0 };
    glyphs[6] = { 103, 1, 4, 10.854492f, 0.421875f, 0, 0.06640625f, 0 };
    glyphs[7] = { 104, 2, 0, 10.854492f, 0.4921875f, 0, 0.06640625f, 0 };
    glyphs[8] = { 105, 2, 1, 10.854492f, 0.5625f, 0, 0.06640625f, 0 };
    glyphs[9] = { 106, 1, 1, 10.854492f, 0.6328125f, 0, 0.06640625f, 0 };
    glyphs[10] = { 107, 2, 0, 10.854492f, 0.703125f, 0, 0.06640625f, 0 };
    glyphs[11] = { 108, 2, 0, 10.854492f, 0.7734375f, 0, 0.06640625f, 0 };
    glyphs[12] = { 109, 1, 4, 10.854492f, 0.84375f, 0, 0.06640625f, 0 };
    glyphs[13] = { 110, 2, 4, 10.854492f, 0.9140625f, 0, 0.06640625f, 0 };
    glyphs[14] = { 111, 1, 4, 10.854492f, 0, 0.0703125f, 0.06640625f, 0 };
    glyphs[15] = { 112, 2, 4, 10.854492f, 0.0703125f, 0.0703125f, 0.06640625f, 0 };
    glyphs[16] = { 113, 1, 4, 10.854492f, 0.140625f, 0.0703125f, 0.06640625f, 0 };
    glyphs[17] = { 114, 3, 4, 10.854492f, 0.2109375f, 0.0703125f, 0.06640625f, 0 };
    glyphs[18] = { 115, 2, 4, 10.854492f, 0.28125f, 0.0703125f, 0.06640625f, 0 };
    glyphs[19] = { 116, 1, 3, 10.854492f, 0.3515625f, 0.0703125f, 0.06640625f, 0 };
    glyphs[20] = { 117, 2, 4, 10.854492f, 0.421875f, 0.0703125f, 0.06640625f, 0 };
    glyphs[21] = { 118, 1, 4, 10.854492f, 0.4921875f, 0.0703125f, 0.06640625f, 0 };
    glyphs[22] = { 119, 0, 4, 10.854492f, 0.5625f, 0.0703125f, 0.06640625f, 0 };
    glyphs[23] = { 120, 1, 4, 10.854492f, 0.6328125f, 0.0703125f, 0.06640625f, 0 };
    glyphs[24] = { 121, 1, 4, 10.854492f, 0.703125f, 0.0703125f, 0.06640625f, 0 };
    glyphs[25] = { 122, 1, 4, 10.854492f, 0.7734375f, 0.0703125f, 0.06640625f, 0 };
    glyphs[26] = { 32, 0, 14, 10.854492f, 0.84375f, 0.0703125f, 0.06640625f, 0 };
    glyphs[27] = { 204, 2, 0, 10.854492f, 0.9140625f, 0.0703125f, 0.06640625f, 0 };
    glyphs[28] = { 65, 0, 3, 10.854492f, 0, 0.140625f, 0.06640625f, 0 };
    glyphs[29] = { 66, 2, 3, 10.854492f, 0.0703125f, 0.140625f, 0.06640625f, 0 };
    glyphs[30] = { 67, 1, 3, 10.854492f, 0.140625f, 0.140625f, 0.06640625f, 0 };
    glyphs[31] = { 68, 1, 3, 10.854492f, 0.2109375f, 0.140625f, 0.06640625f, 0 };
    glyphs[32] = { 69, 2, 3, 10.854492f, 0.28125f, 0.140625f, 0.06640625f, 0 };
    glyphs[33] = { 70, 2, 3, 10.854492f, 0.3515625f, 0.140625f, 0.06640625f, 0 };
    glyphs[34] = { 71, 1, 3, 10.854492f, 0.421875f, 0.140625f, 0.06640625f, 0 };
    glyphs[35] = { 72, 1, 3, 10.854492f, 0.4921875f, 0.140625f, 0.06640625f, 0 };
    glyphs[36] = { 73, 2, 3, 10.854492f, 0.5625f, 0.140625f, 0.06640625f, 0 };
    glyphs[37] = { 74, 2, 3, 10.854492f, 0.6328125f, 0.140625f, 0.06640625f, 0 };
    glyphs[38] = { 75, 1, 3, 10.854492f, 0.703125f, 0.140625f, 0.06640625f, 0 };
    glyphs[39] = { 76, 2, 3, 10.854492f, 0.7734375f, 0.140625f, 0.06640625f, 0 };
    glyphs[40] = { 77, 1, 3, 10.854492f, 0.84375f, 0.140625f, 0.06640625f, 0 };
    glyphs[41] = { 78, 1, 3, 10.854492f, 0.9140625f, 0.140625f, 0.06640625f, 0 };
    glyphs[42] = { 79, 1, 3, 10.854492f, 0, 0.2109375f, 0.06640625f, 0 };
    glyphs[43] = { 80, 2, 3, 10.854492f, 0.0703125f, 0.2109375f, 0.06640625f, 0 };
    glyphs[44] = { 81, 1, 3, 10.854492f, 0.140625f, 0.2109375f, 0.06640625f, 0 };
    glyphs[45] = { 82, 2, 3, 10.854492f, 0.2109375f, 0.2109375f, 0.06640625f, 0 };
    glyphs[46] = { 83, 1, 3, 10.854492f, 0.28125f, 0.2109375f, 0.06640625f, 0 };
    glyphs[47] = { 84, 0, 3, 10.854492f, 0.3515625f, 0.2109375f, 0.06640625f, 0 };
    glyphs[48] = { 85, 1, 3, 10.854492f, 0.421875f, 0.2109375f, 0.06640625f, 0 };
    glyphs[49] = { 86, 0, 3, 10.854492f, 0.4921875f, 0.2109375f, 0.06640625f, 0 };
    glyphs[50] = { 87, 0, 3, 10.854492f, 0.5625f, 0.2109375f, 0.06640625f, 0 };
    glyphs[51] = { 88, 0, 3, 10.854492f, 0.6328125f, 0.2109375f, 0.06640625f, 0 };
    glyphs[52] = { 89, 0, 3, 10.854492f, 0.703125f, 0.2109375f, 0.06640625f, 0 };
    glyphs[53] = { 90, 1, 3, 10.854492f, 0.7734375f, 0.2109375f, 0.06640625f, 0 };
    glyphs[54] = { 230, 0, 4, 10.854492f, 0.84375f, 0.2109375f, 0.06640625f, 0 };
    glyphs[55] = { 248, 1, 4, 10.854492f, 0.9140625f, 0.2109375f, 0.06640625f, 0 };
    glyphs[56] = { 229, 1, -1, 10.854492f, 0, 0.28125f, 0.06640625f, 0 };
    glyphs[57] = { 338, 1, 3, 10.854492f, 0.0703125f, 0.28125f, 0.06640625f, 0 };
    glyphs[58] = { 48, 1, 1, 10.854492f, 0.140625f, 0.28125f, 0.06640625f, 0 };
    glyphs[59] = { 49, 2, 0, 10.854492f, 0.2109375f, 0.28125f, 0.06640625f, 0 };
    glyphs[60] = { 50, 1, 1, 10.854492f, 0.28125f, 0.28125f, 0.06640625f, 0 };
    glyphs[61] = { 51, 2, 1, 10.854492f, 0.3515625f, 0.28125f, 0.06640625f, 0 };
    glyphs[62] = { 52, 1, 1, 10.854492f, 0.421875f, 0.28125f, 0.06640625f, 0 };
    glyphs[63] = { 53, 2, 1, 10.854492f, 0.4921875f, 0.28125f, 0.06640625f, 0 };
    glyphs[64] = { 54, 1, 1, 10.854492f, 0.5625f, 0.28125f, 0.06640625f, 0 };
    glyphs[65] = { 55, 2, 2, 10.854492f, 0.6328125f, 0.28125f, 0.06640625f, 0 };
    glyphs[66] = { 56, 1, 1, 10.854492f, 0.703125f, 0.28125f, 0.06640625f, 0 };
    glyphs[67] = { 57, 1, 1, 10.854492f, 0.7734375f, 0.28125f, 0.06640625f, 0 };
    glyphs[68] = { 193, 0, 0, 10.854492f, 0.84375f, 0.28125f, 0.06640625f, 0 };
    glyphs[69] = { 211, 1, 1, 10.854492f, 0.9140625f, 0.28125f, 0.06640625f, 0 };
    glyphs[70] = { 218, 1, 0, 10.854492f, 0, 0.3515625f, 0.06640625f, 0 };
    glyphs[71] = { 201, 2, 0, 10.854492f, 0.0703125f, 0.3515625f, 0.06640625f, 0 };
    glyphs[72] = { 205, 2, 0, 10.854492f, 0.140625f, 0.3515625f, 0.06640625f, 0 };
    glyphs[73] = { 204, 2, 0, 10.854492f, 0.2109375f, 0.3515625f, 0.06640625f, 0 };
    glyphs[74] = { 209, 1, 0, 10.854492f, 0.28125f, 0.3515625f, 0.06640625f, 0 };
    glyphs[75] = { 200, 2, 0, 10.854492f, 0.3515625f, 0.3515625f, 0.06640625f, 0 };
    glyphs[76] = { 217, 1, 0, 10.854492f, 0.421875f, 0.3515625f, 0.06640625f, 0 };
    glyphs[77] = { 192, 0, 0, 10.854492f, 0.4921875f, 0.3515625f, 0.06640625f, 0 };
    glyphs[78] = { 202, 2, 0, 10.854492f, 0.5625f, 0.3515625f, 0.06640625f, 0 };
    glyphs[79] = { 206, 2, 0, 10.854492f, 0.6328125f, 0.3515625f, 0.06640625f, 0 };
    glyphs[80] = { 212, 1, 1, 10.854492f, 0.703125f, 0.3515625f, 0.06640625f, 0 };
    glyphs[81] = { 203, 2, 0, 10.854492f, 0.7734375f, 0.3515625f, 0.06640625f, 0 };
    glyphs[82] = { 207, 2, 0, 10.854492f, 0.84375f, 0.3515625f, 0.06640625f, 0 };
    glyphs[83] = { 199, 1, 3, 10.854492f, 0.9140625f, 0.3515625f, 0.06640625f, 0 };
    glyphs[84] = { 196, 0, 0, 10.854492f, 0, 0.421875f, 0.06640625f, 0 };
    glyphs[85] = { 214, 1, 0, 10.854492f, 0.0703125f, 0.421875f, 0.06640625f, 0 };
    glyphs[86] = { 220, 1, 0, 10.854492f, 0.140625f, 0.421875f, 0.06640625f, 0 };
}
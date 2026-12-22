#include "TextBox.h"
#include "AssetManager.h"
#include "Font.h"
#include "FontAsset.h"
#include "FrameBuffer.h"
#include "GfxInternal.h"
#include "Scene.h"
#include "VirtualHud.h"
#include "LogDump.h"
#include "TextSlot.h"
#include "TextAsset.h"
#include "IntegerType.h"
#include "TruthType.h"
#include "NumberType.h"
#include "VectorType.h"
#include "StringType.h"
#include "BuiltinType.h"
#include <algorithm>
#include <vector>

EntityType* tTextBox;

TextBox::~TextBox()
{
    MESSAGE_CLASS_DESTROYED(TextBox);

    delete m_Text;
}

Vector4f* TextBox::GetBounds(Vector4f& outBounds)
{
    if (!m_Flags.VerticalAlignment)
        return (outBounds = Vector4f(0.f, 0.f, 0.f, 10000.f), &outBounds);

    Vector4f boxSize;

    if (m_FontAsset)
        return (outBounds = Vector4f(0.f, 0.f, 0.f, (float)((GetActualBoxSize(boxSize)->x + GetActualBoxSize(boxSize)->y) * 0.041666668)), &outBounds);
    else
        return (outBounds = Vector4f(0.f, 0.f, 0.f, m_SpriteSize_Y + m_SpriteSize_X), &outBounds);
}

TextBox::TextBox() : Sprite()
{
    MESSAGE_CLASS_CREATED(TextBox);

    m_Flags = {};
    m_Flags.TextSlotIndex = 0x7ff; // Unassigned 11-bit index (-1).

    m_TextColor.ColorDword = -1;
    m_TextColor2.ColorDword = -1;
    m_ScaleX = 1.f;
    m_ScaleY = 1.f;
    m_Flags.HorizontalAlignment = eHorizontalAlign::LEFT;
    m_Flags.VerticalAlignment = 0;
    m_HorizontalSpacing = 0.f;
    m_VerticalSpacing = 0.0f;
    m_FrameBuffer = nullptr;
    m_Flags.TextResMode = false;
    m_Text = new String;
    m_Flags.UseGlyphIgnoreColor = true;
    m_TextSlot = nullptr;
    m_TextSlotIndexList = nullptr;
    m_TextSlotsContents = nullptr;
    m_VerticalScroll = 0.0f;
    m_Id._3 = true;

    m_QuadTree->m_UserType = m_QuadTree->m_UserType & 0xFFFFFF | m_QuadTree->m_UserType & 0xFF000000 | 0x8000000;
}

//  Purpose: TextBox render (@0x8FE280, vtable slot 8 override of
//  Sprite::Render @0x8F6CC0): HUD/playmode gate, 3D LOD gate, opacity
//  gate (byte at +0x98, <0.1 returns), empty-String gate (+0xAC =
//  m_Text), then a cached-FrameBuffer rebuild: ensure the framebuffer
//  (100, 0x46, 2), Reset, submit opacity, sync the font's scale/spacing
//  from this box, resolve the text (m_Text via per-char conversion
//  @412AE0 == CopyCharArrayToGameString; else TextSlot-index-list /
//  current-index / by-index through the same resolution GetActualBoxSize
//  uses, with ParseFormattedText), SetColor(m_TextColor), store the
//  alignment bytes into font->field_8/field_C, and draw with
//  Font::DrawText (@41DD20 native / @41CE30 port) at the
//  (-halfW,-halfH) world-matrix corner with this box's size, angle
//  (+0x90) and VerticalScroll (+0xD4). Ends with _436BF0 and the
//  priority resubmit (_436040 with layer 10 when Is3D, else
//  PriorityLayer+23, from the @0x8FF1B7 tail).
//  Deviations (documented): the 3D branch's text draw is a SecuROM VM
//  thunk in native (@0x12AE860 region) -- the port submits the alpha
//  threshold (0.05) and the world-matrix fetch, then tails out without
//  glyphs; the slot-index text fetch in native also goes through VM
//  thunks and is modelled with the port's TextSlot getters (same
//  resolution as GetActualBoxSize); ViewAllSlotIndices draws each slot
//  text on its own line (native VM path); screen-relative/VirtualHud
//  corner transforms mirror Sprite::Render2D's port deviations (native
//  VM scale pair to font->field_5C/field_60 and FrameBuffer state-word
//  toggles at +0x38 have no port consumers and are omitted).
void TextBox::Render()
{
    const uint32_t flags = FlagsWord();
    const bool is3d = (m_SpriteFlags.Is3D) != 0;
    if (!is3d && !Script::ShowHud && Scene::SceneInstance &&
        Scene::SceneInstance->m_PlayMode == Scene::MODE_STOP)
        return;

    if (is3d && ((int8_t)flags >= 0))
    {
        const float lodFade = GetLodFade();
        const bool lodBad =
            (m_QuadTree && (unsigned char)m_QuadTree->m_Lod > 5) ||
            (m_QuadTree &&
             std::sqrt((float)(m_QuadTree->m_LodDistance & 0x7fffffff)) > 75.0f) ||
            lodFade == 0.0f;
        if (lodBad)
        {
            if (m_FrameBuffer)
            {
                delete m_FrameBuffer;
                m_FrameBuffer = nullptr;
            }
            m_Id._3 |= 1;
            return;
        }
    }

    const float opacityF = (m_Opacity & 0xff) * (1.0f / 255.0f);
    if (opacityF < 0.1f)
        return;
    if (m_Text && m_Text->m_Length == 0)
        return;

    const bool dirty = (m_Id._3 & 1) != 0;
    if (dirty || (flags & 0x1000000) || !m_FrameBuffer)
    {
        if (!m_FrameBuffer)
        {
            if (!MemoryManager::Released)
                m_FrameBuffer = new FrameBuffer(100, 0x46, 2);
            if (!m_FrameBuffer)
                return;
        }
        FlagsWordMut() &= ~0x01000000u;
        m_FrameBuffer->Reset();
        m_FrameBuffer->SubmitSetOpacityCommand(
            is3d ? GetLodFade() * opacityF : opacityF, nullptr);

        FontAsset* const fontAsset = m_FontAsset.GetAsset<FontAsset>();
        Font* const font = fontAsset ? fontAsset->m_Font : nullptr;
        if (font)
        {
            font->ScaleX = m_ScaleX;
            font->ScaleY = m_ScaleY;
            font->HorizontalSpacing = m_HorizontalSpacing;
            font->VerticalSpacing = m_VerticalSpacing;

            //  Resolve the text to game-string buffers (native
            //  Branch B char loop / Branch A slot selection).
            std::vector<unsigned short> textBuf;
            std::vector<unsigned short> viewAllBuf;
            bool viewAll = false;
            if (m_Text)
            {
                unsigned short converted[1024] = {};
                TextAsset::CopyCharArrayToGameString(converted, m_Text->m_Str);
                textBuf.assign(converted, converted + 1024);
                while (!textBuf.empty() && textBuf.back() == 0)
                    textBuf.pop_back();
                textBuf.push_back(0);
            }
            else if (m_TextSlot)
            {
                if (m_Flags.ViewAllSlotIndices && !m_TextSlotIndexList)
                {
                    viewAll = true;
                    TextAsset* const slotText =
                        m_TextSlot->m_TextAsset.GetAsset<TextAsset>();
                    const size_t count = slotText ? slotText->m_TextIndicies.size() : 0;
                    textBuf.push_back(0);
                    (void)count;
                }
                else
                {
                    unsigned short raw[1024] = {};
                    const unsigned short* rawPtr = raw;
                    if (m_TextSlotIndexList)
                    {
                        rawPtr = m_TextSlotIndexList;
                    }
                    else if (m_TextSlot->m_TextAsset.m_AssetPtr)
                    {
                        if (m_Flags.UseSlotIndex)
                            m_TextSlot->GetCurrentLoadedText(raw, 1024);
                        else if (GetTextSlotIndex() >= 0)
                            m_TextSlot->GetTextByIndex(
                                GetTextSlotIndex(), raw, 1024);
                    }
                    unsigned short parsed[2048] = {};
                    ParseFormattedText(rawPtr, parsed, 2048);
                    textBuf.assign(parsed, parsed + 2048);
                    while (!textBuf.empty() && textBuf.back() == 0)
                        textBuf.pop_back();
                    textBuf.push_back(0);
                }
            }

            font->SetColor(m_TextColor.ColorDword);
            font->field_8 = (uint32_t)m_Flags.HorizontalAlignment;
            font->field_C = (uint32_t)m_Flags.VerticalAlignment;

            if (is3d)
            {
                //  Native 3D branch tails into the VM after the
                //  alpha-threshold submit + world-matrix fetch.
                m_FrameBuffer->SubmitSetAlphaThreshholdCommand(0.05f);
                DirectX::XMMATRIX world;
                GetWorldMatrix(world);
            }
            else
            {
                DirectX::XMMATRIX world;
                GetWorldMatrix(world);
                const Vector4f right4 = *(const Vector4f*)&world.r[0];
                const Vector4f up4 = *(const Vector4f*)&world.r[1];
                Vector3f center = *(const Vector3f*)&world.r[3];
                const float halfW = m_SpriteSize_X * 0.5f;
                const float halfH = m_SpriteSize_Y * 0.5f;
                center.x += halfW;
                center.y += halfH;
                Vector3f corner(center.x - right4.x * halfW - up4.x * halfH,
                                center.y - right4.y * halfW - up4.y * halfH,
                                center.z - right4.z * halfW - up4.z * halfH);
                if (m_SpriteFlags.IsScreenRelative && g_GfxInternal)
                {
                    ScreenResolution res;
                    g_GfxInternal->GetScreenResolution(res);
                    corner.x *= (float)res.x * 0.00125f;
                    corner.y *= (float)res.y * 0.0016666667f;
                }
                Vector2f pen(corner.x, corner.y);
                Vector2f hudScale(1.f, 1.f);
                if (m_SpriteFlags.UseVirtualHud && g_GfxInternal)
                {
                    if (!VirtualHud::VirtualHudInstance.IsInitialized())
                    {
                        const ScreenResolution vp =
                            g_GfxInternal->GetViewportResolution();
                        if (vp.x > 0 && vp.y > 0)
                            VirtualHud::VirtualHudInstance.InitializeFromScreen(
                                (float)vp.x, (float)vp.y);
                    }
                    Vector2f out;
                    VirtualHud::VirtualHudInstance._420280(out, pen.x, pen.y);
                    pen = out;
                    VirtualHud::VirtualHudInstance._4202D0(hudScale, 1.f, 1.f);
                }
                // Glyphs and their wrap box must use the same logical-to-
                // physical scale as the pen and the surrounding HUD sprites.
                font->ScaleX = m_ScaleX * hudScale.x;
                font->ScaleY = m_ScaleY * hudScale.y;
                font->HorizontalSpacing = m_HorizontalSpacing * hudScale.x;
                font->VerticalSpacing = m_VerticalSpacing * hudScale.y;
                const Vector2f box(m_SpriteSize_X * hudScale.x, m_SpriteSize_Y * hudScale.y);
                if (viewAll)
                {
                    TextAsset* const slotText =
                        m_TextSlot->m_TextAsset.GetAsset<TextAsset>();
                    const size_t count = slotText ? slotText->m_TextIndicies.size() : 0;
                    float lineHeight =
                        ((float)font->field_4 + font->VerticalSpacing) * font->ScaleY;
                    if (lineHeight == 0.f)
                        lineHeight = 1.f;
                    for (size_t i = 0; i < count; ++i)
                    {
                        unsigned short raw[1024] = {};
                        m_TextSlot->GetTextByIndex((int)i, raw, 1024);
                        unsigned short parsed[2048] = {};
                        ParseFormattedText(raw, parsed, 2048);
                        Vector2f linePen = pen;
                        linePen.y -= (float)i * lineHeight;
                        font->DrawText(m_FrameBuffer, parsed, linePen, box,
                                       m_Angle, m_VerticalScroll,
                                       (uint8_t)m_Flags.VerticalClip);
                    }
                }
                else if (!textBuf.empty() && textBuf[0] != 0)
                {
                    font->DrawText(m_FrameBuffer, textBuf.data(), pen, box,
                                   m_Angle, m_VerticalScroll,
                                   (uint8_t)m_Flags.VerticalClip);
                }
            }
        }
        m_FrameBuffer->_436BF0();
        m_Id._3 &= (unsigned char)~1;
    }

    if (!m_FrameBuffer)
        return;
    const int layer = (flags & 0x10) ? 10 : (int)(flags & 0xf) + 23;
    m_FrameBuffer->_436040(layer, 0);
}

void TextBox::SetTextresMode(const int mode)
{
    delete[] m_TextSlotIndexList;
    m_TextSlotIndexList = nullptr;

    m_Flags.TextResMode = mode;

    if (m_Flags.TextResMode)
    {
        delete m_Text;
        m_Text = nullptr; //  was left dangling -> double-free in ~TextBox
    }
    else
        if (!m_Text)
            m_Text = new String;
}

void TextBox::SetTextScale(const float* args)
{
    m_Id._3 = true;
    if (m_QuadTree)
        m_QuadTree->Refresh();

    m_ScaleY = args[1];

    m_Id._3 = true;
    m_ScaleX = args[0];

    if (m_QuadTree)
        m_QuadTree->Refresh();
}

Vector4f* TextBox::GetActualBoxSize(Vector4f& outSize) const
{
    if (!m_FontAsset)
    {
        outSize = BuiltinType::ZeroVector;
        return &outSize;
    }

    Font* font = m_FontAsset.GetAsset<FontAsset>()->m_Font;
    if (m_Text)
    {
        font->ScaleX = m_ScaleX;
        font->ScaleY = m_ScaleY;
        font->HorizontalSpacing = m_HorizontalSpacing;
        font->VerticalSpacing = m_VerticalSpacing;

        String textBoxText(*m_Text);

        font->GetTextDimensions(outSize, textBoxText.m_Str, m_SpriteSize_X);
        return &outSize;
    }

    if (!m_TextSlot)
    {
        outSize = BuiltinType::ZeroVector;
        return &outSize;
    }

    font->ScaleX = m_ScaleX;
    font->ScaleY = m_ScaleY;
    font->HorizontalSpacing = m_HorizontalSpacing;
    font->VerticalSpacing = m_VerticalSpacing;

    if (m_Flags.ViewAllSlotIndices)
    {
        outSize.x = m_SpriteSize_X;
        uint32_t lettersCount;
        if (m_TextSlot->m_TextAsset.GetAsset<TextAsset>())
            lettersCount = m_TextSlot->m_TextAsset.GetAsset<TextAsset>()->m_TextIndicies.size();
        else
            lettersCount = 0;

        outSize.y = font->_41A9D0() * lettersCount;
        outSize.z = 0.f;
        outSize.a = 0.f;

        return &outSize;
    }
    else
    {
        uint16_t textBuffer[1024] = {};
        if (!m_TextSlotIndexList)
        {
            if (m_Flags.UseSlotIndex)
                m_TextSlot->GetCurrentLoadedText(textBuffer, 1024);
            else if (GetTextSlotIndex() >= 0)
                m_TextSlot->GetTextByIndex(GetTextSlotIndex(), textBuffer, 1024);
        }
        uint16_t finalText[1024];
        ParseFormattedText(m_TextSlotIndexList ? m_TextSlotIndexList : textBuffer, finalText, 1024);
        font->GetTextDimensions_A(outSize, finalText, m_SpriteSize_X);

        return &outSize;
    }

    return nullptr;
}

void TextBox::SetFont(const char* fontName)
{
    String fontPath;

    g_AssetManager->GetResourcePath(fontPath, fontName);

    if (!_stricmp(fontPath.m_Str, "/data/fonts/screenfont_Headlines.font") ||
        !_stricmp(fontPath.m_Str, "/data/fonts/InnerSanctumCondensed_Screenfont.font"))
    {
        fontPath = "/data/fonts/screenfont_ODserif_64all.font";
        LogDump::LogA("remapped %s to %s\n", fontName, fontPath.m_Str);
    }

    if (!_stricmp(fontPath.m_Str, "/data/fonts/screenfont_ODserif_64cond.font"))
    {
        fontPath = "/data/fonts/screenfont_ODserif_64all.font";
        LogDump::LogA("remapped %s to %s\n", fontName, fontPath.m_Str);
    }

    m_FontAsset = AssetLoader(fontPath.m_Str);

    m_Id._3 = true;

    if (m_QuadTree)
        m_QuadTree->Refresh();
}

void TextBox::ParseFormatting(char* key, float* linescale, int* colorindex, eHorizontalAlign* alignment)
{
    if (!key)
        return;

    char* keyStartPos = key;
    const size_t keyLength = strlen(key);
    uint32_t charIndex = 0;
    char currentChar;

    while (true)
    {
        currentChar = key[charIndex];
        if (currentChar == ' ')
        {
            do
            {
                currentChar = key[++charIndex];
            } while (currentChar == ' ');

            if (charIndex >= keyLength)
                return;

            continue;
        }

        if (currentChar == 's')
        {
            char* numberEnd;
            const ULONG scaling = strtoul(&key[++charIndex], &numberEnd, 10);
            const int32_t numberLength = numberEnd - charIndex - keyStartPos;

            if (numberLength <= 0)
            {
                LogDump::LogA("Could not parse textslot key \"%s\" (char %d)\n", keyStartPos, charIndex);
                return;
            }

            const float scaleActual = (float)scaling * 0.01f;
            *linescale = scaleActual;

            if (scaleActual > 4.f)
            {
                LogDump::LogA("Line scale specified in textslot key is too large (%d), clamping to 400\n", (scaleActual * 100.f));
                *linescale = 4.f;
            }

            charIndex += numberLength;

            if (charIndex >= keyLength)
                return;

            continue;
        }

        if (currentChar == 'c')
        {

            char* numberEnd;
            const ULONG colorIndex = strtoul(&key[++charIndex], &numberEnd, 10);
            const int32_t numberLength = numberEnd - charIndex - keyStartPos;

            if (numberLength <= 0)
            {
                LogDump::LogA("Could not parse textslot key \"%s\" (char %d)\n", keyStartPos, charIndex);
                return;
            }

            *colorindex = colorIndex;
            if (colorIndex < 1 || colorIndex > 2)
            {
                LogDump::LogA("Color index out of range in textslot key, must be 1 or 2\n");
                *colorindex = 1;
            }

            charIndex += numberLength;
            if (charIndex >= keyLength)
                return;
        }

        if (currentChar == 'a')
        {
            char alignmentLetter = key[++charIndex];
            switch (alignmentLetter)
            {
            case 'l':
                *alignment = LEFT;
                break;
            case 'r':
                *alignment = RIGHT;
                break;
            case 'c':
                *alignment = CENTER;
                break;
            default:
                LogDump::LogA("Illegal alignment in textslot key\n");
                return;
            }

            charIndex++;

            if (charIndex >= keyLength)
                return;
        }
    }

    if (currentChar == 'x')
        return;

    LogDump::LogA("Could not parse textslot key \"%s\" (char %d)\n", key, charIndex);
}

// NOTE: Not recoverable from the reference binary. @8FD410 is a SecuROM
// code-splice thunk (`jmp dword ptr [0x12AF4A8]`) into the DRM dispatcher;
// the original code is only kept encrypted in .securom, so the dump holds
// no body that could be reconstructed here.
void TextBox::ParseFormattedText(const unsigned short* text, unsigned short* outText, const size_t maxLength) const
{
    // Preserve game-string code units for the font. Formatted-parameter
    // substitution is not recoverable (the SecuROM code-splice thunk noted
    // above has no plaintext body in the dump).
    if (!outText || !maxLength)
        return;
    size_t i = 0;
    while (text && i + 1 < maxLength && text[i])
    {
        outText[i] = text[i];
        ++i;
    }
    outText[i] = 0;
}

const char* TextBox::GetText() const
{
    return m_Text ? m_Text->m_Str : nullptr;
}

void TextBox::SetText(const char* const text)
{
    if (!m_Text)
        return;

    m_Id._3 = 1;
    *m_Text = text;

    if (m_QuadTree)
        m_QuadTree->Refresh();
}

const char* TextBox::GetFont() const
{
    return m_FontAsset ? m_FontAsset.m_AssetPtr->GetName() : nullptr;
}

const bool TextBox::UseSlotIndex() const
{
    return m_Flags.UseSlotIndex;
}

void TextBox::SetUseSlotIndex(const bool use)
{
    delete[] m_TextSlotIndexList;
    m_TextSlotIndexList = nullptr;

    m_Flags.UseSlotIndex = use;
    if (use && GetTextSlotIndex() < 0)
        m_Flags.TextSlotIndex = 0;
}

const bool TextBox::ViewAllSlotIndicies() const
{
    return m_Flags.ViewAllSlotIndices;
}

void TextBox::SetViewAllSlotIndicies(const bool view)
{
    m_Flags.ViewAllSlotIndices = view;
}

const int TextBox::GetTextSlotIndex() const
{
    // The packed field is unsigned, but all-one bits mean no selected text.
    // Returning 2047 rendered a stray string in idle HUD templates.
    return m_Flags.TextSlotIndex == 0x7ff ? -1 : (int)m_Flags.TextSlotIndex;
}

//  Purpose: returns m_TextSlot (set by SetTextSlot @8FFCC0 via the
//  script wrapper or the Scene::Update menu-text bridge). Called from
//  the bridge after SetTextSlot to verify the assignment validated.
TextSlot* TextBox::GetTextSlot() const
{
    return m_TextSlot;
}

void TextBox::SetTextSlotIndex(const int index)
{
    delete[] m_TextSlotIndexList;
    m_TextSlotIndexList = nullptr;
    m_Flags.TextSlotIndex = index;

    if (m_TextSlot && m_TextSlot->m_TextAsset)
    {
        TextAsset* txtAsset = (TextAsset*)(m_TextSlot->m_TextAsset.m_AssetPtr);
        if (index >= 0 && (size_t)index >= txtAsset->m_TextIndicies.size())
            m_Flags.TextSlotIndex = txtAsset->m_TextIndicies.size() - 1;
    }

    m_Id._3 = 1;
    if (m_QuadTree)
        m_QuadTree->Refresh();
}

const int TextBox::GetAsciiOffset() const
{
    return 0;
}

void TextBox::SetAsciiOffset(const int offset)
{
    m_Id._3 = true;
}

const bool TextBox::GetShouldScaleIfWidescreen() const
{
    return m_Flags.ScaleIfWidescreen;
}

void TextBox::SetShouldScaleIfWidescreen(const bool should)
{
    m_Flags.ScaleIfWidescreen = should;
}

const bool TextBox::GetUseGlyphIgnoreColor() const
{
    return m_Flags.UseGlyphIgnoreColor;
}

void TextBox::SetUseGlyphIgnoreColor(const bool ignore)
{
    m_Flags.UseGlyphIgnoreColor = ignore;
}

const char* TextBox::GetTextSlotByName() const
{
    if (!m_TextSlot)
        return nullptr;

    if (!m_TextSlot->m_Name)
        return nullptr;
    else
        return m_TextSlot->m_Name;
}

void TextBox::GetTextColor(ColorRGB& outTextColor) const
{
    outTextColor =
    {
        (float)(m_TextColor.Red * (1.f / 255.f)),
        (float)(m_TextColor.Green * (1.f / 255.f)),
        (float)(m_TextColor.Blue * (1.f / 255.f)),
        (float)(m_TextColor.Alpha * (1.f / 255.f))
    };
}

void TextBox::SetTextColor(const ColorRGB& color)
{
    m_Id._3 = 1;
    m_TextColor.ColorDword = D3DCOLOR_DWORD(color.r, color.g, color.b, color.a);
    m_Id._3 |= 1; // Cached BeginText commands contain the previous color.

    if (m_QuadTree)
        m_QuadTree->Refresh();
}

void TextBox::GetTextColor2(ColorRGB& outTextColor) const
{
    outTextColor =
    {
        (float)(m_TextColor2.Red * (1.f / 255.f)),
        (float)(m_TextColor2.Green * (1.f / 255.f)),
        (float)(m_TextColor2.Blue * (1.f / 255.f)),
        (float)(m_TextColor2.Alpha * (1.f / 255.f))
    };
}

void TextBox::SetTextColor2(const ColorRGB& color)
{
    m_Id._3 = 1;
    m_TextColor2.ColorDword = D3DCOLOR_DWORD(color.r, color.g, color.b, color.a);

    if (m_QuadTree)
        m_QuadTree->Refresh();
}

void TextBox::GetTextScale(Vector4f& outTextScale) const
{
    outTextScale = { m_ScaleX, m_ScaleY, 1, 0 };
}

const float TextBox::GetHorizontalSpacing() const
{
    return m_HorizontalSpacing;
}

void TextBox::SetHorizontalSpacing(const float spacing)
{
    m_HorizontalSpacing = spacing;
    m_Id._3 = 1;

    if (m_QuadTree)
        m_QuadTree->Refresh();
}

const float TextBox::GetVerticalSpacing() const
{
    return m_VerticalSpacing;
}

void TextBox::SetVerticalSpacing(const float spacing)
{
    m_VerticalSpacing = spacing;
    m_Id._3 = 1;

    if (m_QuadTree)
        m_QuadTree->Refresh();
}

const eHorizontalAlign TextBox::GetHorizontalAlignment() const
{
    return m_Flags.HorizontalAlignment;
}

void TextBox::SetHorizontalAlignment(const eHorizontalAlign align)
{
    m_Flags.HorizontalAlignment = align;
    m_Id._3 = 1;
}

const int TextBox::GetVerticalAlignment() const
{
    return m_Flags.VerticalAlignment;
}

void TextBox::SetVerticalAlignment(const int align)
{
    m_Flags.VerticalAlignment = align;
    m_Id._3 = 1;
}

const float TextBox::GetVerticalScroll() const
{
    return m_VerticalScroll;
}

void TextBox::SetVerticalScroll(const float scroll)
{
    m_VerticalScroll = scroll;
    m_Id._3 = 1;

    if (m_QuadTree)
        m_QuadTree->Refresh();
}

const bool TextBox::GetVerticalClip() const
{
    return m_Flags.VerticalClip;
}

void TextBox::SetVerticalClip(const bool enabled)
{
    m_Flags.VerticalClip = enabled;
}

const bool TextBox::GetViewAllSlotIndicies() const
{
    return m_Flags.ViewAllSlotIndices;
}

const bool TextBox::GetUseSlotIndex() const
{
    return m_Flags.UseSlotIndex;
}

const bool TextBox::GetTextresMode() const
{
    return m_Flags.TextResMode;
}

const int TextBox::GetStringWidth() const
{
    if (!m_FontAsset)
        return 0;

    Font* asFont = ((FontAsset*)m_FontAsset.m_AssetPtr)->m_Font;
    if (m_Text)
    {
        asFont->ScaleX = m_ScaleX;
        asFont->ScaleY = m_ScaleY;
        asFont->HorizontalSpacing = m_HorizontalSpacing;
        asFont->VerticalSpacing = m_VerticalSpacing;

        return (int)asFont->GetTextWidth(m_Text->m_Str);
    }

    if (!m_TextSlot)
        return 0;

    asFont->ScaleX = m_ScaleX;
    asFont->ScaleY = m_ScaleY;
    asFont->HorizontalSpacing = m_HorizontalSpacing;
    asFont->VerticalSpacing = m_VerticalSpacing;

    unsigned short textBuffer[1024];
    unsigned short* textBufferPtr;

    if (!m_TextSlotIndexList)
    {
        textBufferPtr = textBuffer;

        if (m_Flags.UseSlotIndex)
            m_TextSlot->GetCurrentLoadedText(textBuffer, 1024);
        else
            if (GetTextSlotIndex() < 0)
                textBuffer[0] = 0;
            else
                m_TextSlot->GetTextByIndex(GetTextSlotIndex(), textBuffer, 1024);
    }
    else
    {
        textBufferPtr = m_TextSlotIndexList;
    }

    unsigned short parsedTextBuffer[1024];
    ParseFormattedText(textBufferPtr, parsedTextBuffer, 1024);
    return (int)asFont->GetGameTextWidth(parsedTextBuffer);
}

void TextBox::SetTextSlotParam(int* args)
{
    unsigned short str[1024];
    TextAsset::CopyCharArrayToGameString(str, (char*)args[1]);
    SetTextSlotParam_Impl(args[0], str);
}

void TextBox::SetTextSlotParamFromTextSlot(int* args)
{
    SetTextSlotParamFromTextSlot_Impl(args[0], (TextSlot*)args[1], args[2]);
}

void TextBox::SetTextSlot(int* args)
{
    TextSlot* txSlot = (TextSlot*)args[0];
    //  Guard before dereferencing: the previous order read
    //  txSlot->m_ScriptEntity unconditionally, and the parent walk
    //  looped on after txSlotEntity became null (txSlot nulled but
    //  tTextSlot != nullptr still true), dereferencing null->Parent
    //  whenever the candidate's type chain never reaches tTextSlot.
    //  Port guard: a freed/reused slot pointer (observed during the
    //  init_cache text-slot setup) crashes on the m_ScriptEntity read
    //  itself; require a live registered node first.
    if (txSlot && !Node::IsLiveRegisteredNode(txSlot))
        txSlot = nullptr;
    EntityType* txSlotEntity = txSlot ? txSlot->m_ScriptEntity : nullptr;

    for (int walkGuard = 0; txSlotEntity && tTextSlot != txSlotEntity && walkGuard < 64; ++walkGuard)
        txSlotEntity = txSlotEntity->Parent;
    if (!txSlotEntity || tTextSlot != txSlotEntity)
        txSlot = nullptr;

    m_TextSlot = txSlot;

    if (txSlot)
    {
        m_Id._3 = 1;
        if (m_QuadTree)
            m_QuadTree->Refresh();
    }
    else if (args[0])
    {
        //  Native @8FD3B0 logs only for a nonzero wrong-type argument;
        //  a null slot is stored silently.
        LogDump::LogA("TextBox::SetTextSlot() - Failed to set pTextSlot, Entity not a TextSlot.\n");
    }
}

void TextBox::SetTextSlotIndexList(int* args)
{
    delete[] m_TextSlotIndexList;
    m_TextSlotIndexList = nullptr;

    if (!args[0])
        return;

    if (!m_TextSlot)
    {
        LogDump::LogA("Ignoring SetTextSlotIndexList because no TextSlot is set\n");
        return;
    }

    if (!m_Flags.TextResMode)
    {
        LogDump::LogA("Ignoring SetTextSlotIndexList because TextSlot mode is not enabled\n");
        return;
    }

    std::vector<unsigned short> indices;

    const std::vector<int>* slotIndices = reinterpret_cast<const std::vector<int>*>(args[0]);
    TextAsset* textAsset = (TextAsset*)m_TextSlot->m_TextAsset.m_AssetPtr;

    for (size_t i = 0; i < slotIndices->size(); ++i)
    {
        int textIndex = (*slotIndices)[i];
        if (textIndex < 0)
            textIndex = 0;

        if (!textAsset || textAsset->m_TextIndicies.empty())
            break;

        if (textIndex >= (int)textAsset->m_TextIndicies.size())
            textIndex = (int)textAsset->m_TextIndicies.size() - 1;

        unsigned short gamestring[0x400] = {};
        textAsset->GetGameString(textAsset->m_TextIndicies[textIndex], gamestring, 0x400, true);

        for (unsigned int j = 0; j < 0x400 && gamestring[j]; ++j)
            indices.push_back(gamestring[j]);
    }

    indices.push_back(0);
    m_TextSlotIndexList = new unsigned short[indices.size()];
    std::copy(indices.begin(), indices.end(), m_TextSlotIndexList);
    m_Id._3 |= 8;
}

void TextBox::SetTextSlotParam_Impl(unsigned int slotindex, unsigned short* slotvalue)
{
    if (slotindex >= 0)
    {
        if (slotindex >= MAX_TEXT_SLOTS)
            slotindex = (MAX_TEXT_SLOTS - 1);
    }
    else
        slotindex = 0;

    if (!m_TextSlotsContents)
    {
        m_TextSlotsContents = (short**)new short[MAX_TEXT_SLOTS];

        for (unsigned int i = 0; i < MAX_TEXT_SLOTS; ++i)
            m_TextSlotsContents[i] = nullptr;
    }

    if (m_TextSlotsContents[slotindex])
        delete m_TextSlotsContents[slotindex];

    if (slotvalue)
    {
        m_TextSlotsContents[slotindex] = new short[TextAsset::GetGameStringLength(slotvalue) + 2];
        TextAsset::EncodeGameString(m_TextSlotsContents[slotindex], (short*)slotvalue);
    }
}

void TextBox::SetTextSlotParamFromTextSlot_Impl(const int paramIndex, TextSlot* textslot, int textIndex)
{
    //  Port guard: callers on the mission-load path can hand us a
    //  serialized/garbage slot word (the TriggerScript index mapping
    //  for TextBox scripts does not yet line up with native); never
    //  dereference an invalid slot or a missing text asset.
    if (!textslot || !Node::IsLiveRegisteredNode(textslot))
        return;
    TextAsset* asText = ((TextAsset*)textslot->m_TextAsset.m_AssetPtr);
    if (!asText)
        return;
    if (textIndex < 0)
        textIndex = 0;

    if (!asText->m_TextIndicies.empty() && (size_t)textIndex >= asText->m_TextIndicies.size())
        textIndex = (int)asText->m_TextIndicies.size() - 1;

    unsigned short text[1024];

    if (asText)
    {
        if ((size_t)textIndex < asText->m_TextIndicies.size())
            asText->GetGameString(asText->m_TextIndicies[textIndex], text, 1024, true);
        else
            text[0] = 0;
    }

    SetTextSlotParam_Impl(paramIndex, text);
}

void TextBox::sUpdate(int* args)
{
    Update();
}

void TextBox::Register()
{
    tTextBox = new EntityType("TextBox");
    tTextBox->InheritFrom(tSprite);
    tTextBox->SetCreator((CREATOR)Create);

    tTextBox->RegisterProperty(tTRUTH, "textres_mode", (EntityGetterFunction)&GetTextresMode, (EntitySetterFunction)&SetTextresMode, "control=truth");
    tTextBox->RegisterProperty(tSTRING, "font", (EntityGetterFunction)&GetFont, (EntitySetterFunction)&SetFont, "control=resource|type=*.ttf;*.font");
    tTextBox->RegisterProperty(tSTRING, "text", (EntityGetterFunction)&GetText, (EntitySetterFunction)&SetText, "control=advanced_string");
    tTextBox->RegisterProperty(tSTRING, "textslot_by_name", (EntityGetterFunction)&GetTextSlotByName, nullptr, "control=string");
    tTextBox->RegisterProperty(tTRUTH, "use_slot_index", (EntityGetterFunction)&UseSlotIndex, (EntitySetterFunction)&SetUseSlotIndex, "control=truth");
    tTextBox->RegisterProperty(tTRUTH, "view_all_slot_indices", (EntityGetterFunction)&ViewAllSlotIndicies, (EntitySetterFunction)&SetViewAllSlotIndicies, "control=truth");
    tTextBox->RegisterProperty(tINTEGER, "textslot_index", (EntityGetterFunction)&GetTextSlotIndex, (EntitySetterFunction)&SetTextSlotIndex, "control=slider|min=0|max=1024");
    tTextBox->RegisterProperty(tVECTOR, "text_color", (EntityGetterFunction)&GetTextColor, (EntitySetterFunction)&SetTextColor, "control=colorrgb");
    tTextBox->RegisterProperty(tVECTOR, "text_color2", (EntityGetterFunction)&GetTextColor2, (EntitySetterFunction)&SetTextColor2, "control=colorrgb");
    tTextBox->RegisterProperty(tTRUTH, "use_glyph_ignore_color", (EntityGetterFunction)&GetUseGlyphIgnoreColor, (EntitySetterFunction)&SetUseGlyphIgnoreColor, "control=truth");
    tTextBox->RegisterProperty(tTRUTH, "scale_if_widescreen", (EntityGetterFunction)&GetShouldScaleIfWidescreen, (EntitySetterFunction)&SetShouldScaleIfWidescreen, "control=truth");
    tTextBox->RegisterProperty(tVECTOR, "text_scale", (EntityGetterFunction)&GetTextScale, (EntitySetterFunction)&SetTextScale, "control=string");
    tTextBox->RegisterProperty(tNUMBER, "horizontal_spacing", (EntityGetterFunction)&GetHorizontalSpacing, (EntitySetterFunction)&SetHorizontalSpacing, "control=slider|min=-32|max=32|step=0.5");
    tTextBox->RegisterProperty(tNUMBER, "vertical_spacing", (EntityGetterFunction)&GetVerticalSpacing, (EntitySetterFunction)&SetVerticalSpacing, "control=slider|min=-32|max=32|step=0.5");
    tTextBox->RegisterProperty(tINTEGER, "asciioffset", (EntityGetterFunction)&GetAsciiOffset, (EntitySetterFunction)&SetAsciiOffset, "control=slider|min=-64|max=64|step=1");
    tTextBox->RegisterProperty(tINTEGER, "horizontal_alignment", (EntityGetterFunction)&GetHorizontalAlignment, (EntitySetterFunction)&SetHorizontalAlignment, "control=dropdown|left=0|right=1|center=2|justify=3");
    tTextBox->RegisterProperty(tINTEGER, "vertical_alignment", (EntityGetterFunction)&GetVerticalAlignment, (EntitySetterFunction)&SetVerticalAlignment, nullptr);
    tTextBox->RegisterProperty(tVECTOR, "actualboxsize", (EntityGetterFunction)&GetActualBoxSize, nullptr, nullptr);
    tTextBox->RegisterProperty(tINTEGER, "stringwidth", (EntityGetterFunction)&GetStringWidth, nullptr, nullptr);
    tTextBox->RegisterProperty(tNUMBER, "vertical_scroll", (EntityGetterFunction)&GetVerticalScroll, (EntitySetterFunction)&SetVerticalScroll, "control=slider|min=-100|max=100|step=1.0");
    tTextBox->RegisterProperty(tTRUTH, "vertical_clip", (EntityGetterFunction)&GetVerticalClip, (EntitySetterFunction)&SetVerticalClip, "control=truth");

    tTextBox->RegisterScript("settextslotparam(integer,string)", (EntityFunctionMember)&SetTextSlotParam);
    tTextBox->RegisterScript("settextslotparamfromtextslot(integer,entity,integer)", (EntityFunctionMember)&SetTextSlotParamFromTextSlot);
    tTextBox->RegisterScript("settextslot(entity)", (EntityFunctionMember)&SetTextSlot);
    tTextBox->RegisterScript("set_textslot_index_list(list(integer))", (EntityFunctionMember)&SetTextSlotIndexList);
    tTextBox->RegisterScript("update", (EntityFunctionMember)&sUpdate, 0, 0, 0, "control=button|text=update");

    tTextBox->PropagateProperties();
}

TextBox* TextBox::Create(AllocatorIndex)
{
    return new TextBox;
}

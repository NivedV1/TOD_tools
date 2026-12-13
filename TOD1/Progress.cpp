#include "Progress.h"
#include "TextureAsset.h"
#include <algorithm>
#include "LogDump.h"
#include "Surface.h"
#include "BuiltinType.h"
#include "FrameBuffer.h"
#include "GfxInternal.h"

Progress* g_Progress = nullptr;
ProgressBase* g_ProgressBase = nullptr;

UINT64 Progress::StartTime;

Progress::~Progress()
{
    MESSAGE_CLASS_DESTROYED(Progress);

    if (g_ProgressBase == this)
        g_ProgressBase = nullptr;

#ifdef INCLUDE_FIXES
    // NOTE: this is not in original code, who is responsible to delete texture?
    delete m_LoadBarTexture;
#endif
}

void Progress::UpdateProgress(float time, bool unk)
{
    if (g_ProgressBase != this)
        return;

    time = std::clamp(time, 0.f, 1.f);
    LogDump::LogA("PROGRESS: %.0f%%\n", time * 100.f);

    const ScreenResolution viewportResolution = g_GfxInternal->GetViewportResolution();
    const float viewportHeight = (float)viewportResolution.y;

    // GOG @87B86A keeps the viewport width when there is no custom sprite.
    int spriteSizeX = (int)viewportResolution.x;

    if (m_LoadScreenSprite)
        spriteSizeX = (int)m_LoadScreenSprite->m_SpriteSize_X;

    int spriteWidth = (int)((float)(spriteSizeX - 1) * time + 0.5f);

    if (m_LoadScreenSprite)
    {
        Vector4f loadSpritePosX;
        m_LoadScreenSprite->GetPos(loadSpritePosX);

        spriteWidth += (int)loadSpritePosX.x;
    }

    if (!unk && spriteWidth <= (int)m_LoadScreenSpriteResolution.x)
        return;

    FrameBuffer fb(50, 4, 2);
    fb.Reset();

    if (m_LoadScreenSprite)
    {
        ScreenResolution screenResolution;
        g_GfxInternal->GetScreenResolution(screenResolution);

        //  The load screen sprite is authored in a virtual 800x600 space.
        const float scaleX = (float)screenResolution.x / 800.f;
        const float scaleY = (float)screenResolution.y / 600.f;

        Vector4f loadSpritePos;
        m_LoadScreenSprite->GetPos(loadSpritePos);

        const float barLeft = (float)(int)m_LoadScreenSpriteResolution.y * scaleX;
        const float barTop = loadSpritePos.y * scaleY;
        const float barBottom = barTop + (m_LoadScreenSprite->m_SpriteSize_Y * scaleY);
        const float barRight = (float)spriteWidth * scaleX;

        TextureAsset* asset = m_LoadScreenSprite->m_Texture.GetAsset<TextureAsset>();
        fb.SubmitRenderTexturedQuad2D_3Command(
            asset ? asset->m_Texture_1 : nullptr,
            Vector2f(barLeft, barTop),
            Vector2f(barLeft, barBottom),
            Vector2f(barRight, barTop),
            Vector2f(barRight, barBottom),
            Vector2f(0.f, 0.f),
            Vector2f(0.f, 1.f),
            Vector2f(time, 0.f),
            Vector2f(time, 1.f),
            BuiltinType::ColorWhite);
    }
    else
    {
        const int barLeft = (int)m_LoadScreenSpriteResolution.y;

        fb.SubmitSetOpacityCommand(1.f, nullptr);
        fb.SubmitRenderTexturedQuad2D_1Command(
            m_LoadBarTexture,
            Vector2f((float)(barLeft + 1), viewportHeight - 16.f - 34.f),
            Vector2f((float)(spriteWidth - barLeft), 13.f),
            ColorRGB(0.6f, 0.22f, 0.f, 1.f));

        fb.SubmitSetOpacityCommand(1.f, nullptr);
        fb.SubmitRenderTexturedQuad2D_1Command(
            m_LoadBarTexture,
            Vector2f((float)(barLeft - 2), viewportHeight - 3.f - 34.f),
            Vector2f((float)(spriteWidth - barLeft), 3.f),
            BuiltinType::ColorBlack);
    }

#ifdef PLATFORM_LINUX
    //  The Dx9 texture-scroll accumulator (GfxInternal_Dx9::field_9758) has no
    //  OpenGL counterpart in this port.
    fb._436BF0();
    fb._436040(23, 0.f);
    g_GfxInternal->Render(nullptr, true, 23, -1);
#else
    const float textureScrollTime = g_GfxInternal_Dx9->field_9758;

    fb._436BF0();
    fb._436040(23, 0.f);
    g_GfxInternal->Render(nullptr, true, 23, -1);

    g_GfxInternal_Dx9->field_9758 += textureScrollTime;
#endif

    m_LoadScreenSpriteResolution.x = (float)spriteWidth;
}

Progress::Progress() : ProgressBase(Timer::ClockGetCycles() / 30)
{
    MESSAGE_CLASS_CREATED(Progress);

    g_Progress = this;

    m_LoadScreenSprite = nullptr;
    m_Enabled = false;

    Surface* spsurf = new Surface(8, 8);

    for (unsigned int x = 0; x < 8; ++x)
        for (unsigned int y = 0; y < 8; ++y)
            spsurf->SetPixelColor(x, y, BuiltinType::ColorWhite);

    MutableTextureBuffer* spsurfmut = new MutableTextureBuffer(spsurf);
    m_LoadBarTexture = new Texture(spsurfmut);
    delete spsurfmut;
}

void Progress::Complete()
{
    field_2C = field_30;

    stub1("");
    UpdateProgress(field_2C, true);
    UpdateProgress(field_2C, true);

    LogDump::LogA("PROGRESS COMPLETE.\n");
}

void Progress::BeginPhase(uint32_t a1, uint64_t timeStart)
{
    if (field_20 + 1 < m_LoadBarPhases.size())
    {
        field_20++;
        field_28 = a1;
        field_2C = field_30;
        field_24 = NULL;
        if (m_TotalTimeToLoad)
            field_30 += static_cast<float>(m_LoadBarPhases[field_20].m_Time) / m_TotalTimeToLoad;

        stub1(m_LoadBarPhases[field_20].m_Status.m_Str);

        field_38 = m_TimeStart + timeStart;

        if (m_LoadBarPhases[field_20].field_18)
        {
            field_48 = m_LoadBarPhases[field_20].m_Time;
            field_50 = timeStart;
        }
        else
            field_48 = field_50 = NULL;
    }
}

void ProgressBase::Reset()
{
    LogDump::LogA("PROGRESS RESET.\n");

    m_TotalTimeToLoad = NULL;
    field_20 = -1;
    field_30 = 0.f;

    m_LoadBarPhases.clear();
}

void Progress::AddLoadbarPhase(const char* phaseName, UINT64 timeToLoad, bool unk)
{
    ProgressStateInfo stateinfo_(phaseName, timeToLoad, unk);
    m_LoadBarPhases.push_back(stateinfo_);
    m_TotalTimeToLoad += timeToLoad;
}

void Progress::Enable()
{
    g_ProgressBase = this;

    if (m_Enabled)
        return;

    LogDump::LogA("PROGRESS ENABLE.\n");

    if (m_LoadScreenSprite)
    {
        Vector4f spriteres;
        m_LoadScreenSprite->GetPos(spriteres);
        m_LoadScreenSpriteResolution.x = spriteres.x;
        m_LoadScreenSpriteResolution.y = spriteres.x;
    }
    else
        m_LoadScreenSpriteResolution = Vector2<float>();

    UpdateProgress(NULL, 1);
    UpdateProgress(NULL, 1);

    StartTime = __rdtsc();
    m_Enabled = true;
}

void Progress::Disable()
{
    if (!m_Enabled)
        return;

    LogDump::LogA("PROGRESS DISABLE. Loadtime: %d ms\n", (__rdtsc() - StartTime) / Timer::ClockGetCyclesMilliseconds());

    UpdateProgress(1.0, 1);
    UpdateProgress(1.0, 1);

    g_ProgressBase = nullptr;
    m_Enabled = false;
}

void Progress::SetLoadScreenSprite(Sprite* sprite)
{
    m_LoadScreenSprite = sprite;
}

void Progress::UpdateProgressTime(unsigned int unk, UINT64 time)
{
    if (g_ProgressBase != this || field_20 >= m_LoadBarPhases.size())
        return;
    field_24 += unk;
    if (time >= field_38 || !m_TimeStart)
    {
        float v1 = field_28 > 0 ? static_cast<float>(field_24) / field_28 : 0.f;
        float v2 = field_48 && time >= field_50 ? static_cast<float>(time - field_50) / field_48 : 0.f;

        if (v2 > v1)
            v1 = v2;
        if (v1 > 1.f)
            v1 = 1.f;

        UpdateProgress(((field_30 - field_2C) * v1) + field_2C, false);

        if (m_TimeStart > NULL && field_38 < time)
            do
            {
                field_38 += m_TimeStart;
            } while (field_38 < time);
    }
}

ProgressBase::~ProgressBase()
{
    MESSAGE_CLASS_DESTROYED(ProgressBase);

    if (g_ProgressBase == this)
        g_ProgressBase = nullptr;
}

void ProgressBase::stub1(const char*)
{
    return;
}

void ProgressBase::UpdateProgress(float time, bool unk)
{
    return;
}

ProgressBase::ProgressBase(UINT64 timeStart)
{
    MESSAGE_CLASS_CREATED(ProgressBase);

    m_TimeStart = timeStart;

    Reset();
}
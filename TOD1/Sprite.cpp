#include "Sprite.h"
#include <algorithm>
#include "GfxInternal.h"
#include "GfxInternal_Dx9.h"
#include "InputMouse.h"
#include "VectorType.h"
#include "StringType.h"
#include "NumberType.h"
#include "IntegerType.h"
#include "TruthType.h"
#include "FrameBuffer.h"
#include "TextureAsset.h"
#include "VirtualHud.h"
#include "Scene.h"
#include "Camera.h"
#include <cmath>

std::vector<Sprite*>* Sprite::SpritesList;
int Sprite::OnMouseEnterCommand = -1;
int Sprite::OnMouseExitCommand = -1;
int Sprite::OnMouseOverCommand = -1;
short Sprite::SpritesTotal;

EntityType* tSprite;

Sprite::Sprite() : Node(NODE_MASK_POSITION | NODE_MASK_QUADTREE)
{
    MESSAGE_CLASS_CREATED(Sprite);

    m_SpriteSize_X = 64.0f;
    m_SpriteFlags.ColorsAllSame = true;
    m_FrameBuffer = nullptr;
    m_SpriteSize_Y = 64.0f;
    m_SpriteFlags.SpriteIndex = SpritesTotal++;
    m_Opacity = -1;
    m_ConstSizeNear = 10;
    m_ConstSizeFar = 10;
    m_ColorRGB_1.ColorDword = -1;
    m_ColorRGB_2.ColorDword = -1;
    m_ColorRGB_3.ColorDword = -1;
    m_ColorRGB_4.ColorDword = -1;
    m_SpriteFlags.AxisAlign3D = eAxisAlign::XY_PLANE;
    m_Angle = 0.0f;
    m_ConstSizeFarShrink = 25;
    m_SpriteState.MouseEventsEnabled = true;
    m_SpriteState.MouseOver = false;
    m_SpriteState.c = m_SpriteState.d = false;
    m_v1u = 0.f;
    m_v1v = 0.f;
    m_v2u = 0.0f;
    m_v2v = 1.0f;
    m_v3u = 1.f;
    m_v3v = 1.0f;
    m_v4u = 1.0f;
    m_v4v = 0.0f;

    m_QuadTree->m_UserType = m_QuadTree->m_UserType & 0xFFFFFF | m_QuadTree->m_UserType & 0xFF000000 | 0x80000000;

    SpritesList->push_back(this);
}

// Purpose: invalidate this sprite's cached recorded quad (and, via
// inheritance, its TextBox glyph commands). Called through
// AssetManager::DestroySceneNodesFrameBuffers on display-mode changes
// and scene transitions: the next Render re-records the quad with the
// current display resolution instead of replaying commands baked at
// the previous resolution. The FrameBuffer object itself is kept
// (Render resets and refills it) so render-layer links stay valid;
// the native base implementation is empty because the Dx9 device
// reset invalidated cached buffers globally.
void Sprite::DestroyFrameBuffers()
{
    m_Id._3 |= 1;
}

Sprite::~Sprite()
{
    MESSAGE_CLASS_DESTROYED(Sprite);

    auto spriteListPos = std::find(SpritesList->begin(), SpritesList->end(), this);
    SpritesList->erase(spriteListPos);

    delete m_FrameBuffer;
}

const char* const Sprite::GetTexture() const
{
    return m_Texture ? m_Texture.m_AssetPtr->GetName() : nullptr;
}

void Sprite::SetTexture(const char* const texture)
{
    m_Texture = AssetLoader(texture);
    m_Id._3 = 1;
}

void Sprite::GetSpriteSize(Vector4f& outSize) const
{
    outSize = { m_SpriteSize_X, m_SpriteSize_Y, 1.f, 0.f };
}

void Sprite::SetSpriteSize(const Vector4f& size)
{
    const Vector4f currentSpriteSize(m_SpriteSize_X, m_SpriteSize_Y, 0.f, 0.f);
    StoreProperty(11, &currentSpriteSize, tVECTOR);

    m_SpriteSize_X = size.x;
    m_SpriteSize_Y = size.y;

    // HUD initialization can size a sprite before spatial instantiation.
    // Its cached dimensions still apply when a quad tree is created later.
    if (m_QuadTree)
        m_QuadTree->Refresh();
    m_Id._3 = 1;
}

const eBlendMode Sprite::GetBlendMode() const
{
    return m_SpriteFlags.BlendMode;
}

void Sprite::SetBlendMode(const eBlendMode blendmode)
{
    const eBlendMode currentBlendMode = m_SpriteFlags.BlendMode;
    StoreProperty(12, &currentBlendMode, tINTEGER);

    m_SpriteFlags.BlendMode = blendmode;
    if (currentBlendMode == eBlendMode::ADD)
        SetPriorityLayer(ePlane::PLANE_4);

    m_Id._3 = 1;
}

const float Sprite::GetOpacity() const
{
    return (float)m_Opacity * (1.f / 255.f);
}

void Sprite::SetOpacity(const float opacity)
{
    const float currentOpacity = (float)m_Opacity * (1.f / 255.f);
    StoreProperty(13, &currentOpacity, tNUMBER);

    m_Opacity = (unsigned char)(opacity * 255.f);
    m_Id._3 = 1;
}

//  Purpose: convert one corner ColorBits dword to float colour
//  (native byte * 0.003921569 per channel in both quad helpers).
static ColorRGB CornerColor(uint32_t colorDword)
{
    // Sprite color setters pack D3DCOLOR_DWORD as ARGB.
    return ColorRGB(((colorDword >> 16) & 0xff) * (1.0f / 255.0f),
                    ((colorDword >> 8) & 0xff) * (1.0f / 255.0f),
                    (colorDword & 0xff) * (1.0f / 255.0f),
                    ((colorDword >> 24) & 0xff) * (1.0f / 255.0f));
}

//  Purpose: 2D quad submit helper @0x8F4C40 (called by Render
//  for non-3D sprites): submit blend mode, compute corners from
//  the world matrix basis rows (native stack matrix from the
//  @8F2810 VM thunk == Node::GetWorldMatrix), apply the
//  screen-relative resolution scale (diag(resX/800, resY/600)
//  via FUN_4671A0 SetupScale; component-wise equivalent here)
//  and the VirtualHud conversion (@420280) when flagged, then
//  submit the textured quad (4-colour native @4323A0 when
//  corner colours differ, else the single-colour _3 form).
//  Deviations: the native virtual-HUD branch tails into the
//  SecuROM VM to submit; the port converts corners and submits
//  directly (same observable quad).
void Sprite::Render2D()
{
    FrameBuffer* const fb = m_FrameBuffer;
    if (!fb)
        return;
    const uint32_t flags = FlagsWord();
    fb->SubmitSetBlendModeCommand((int)((flags >> 17) & 3));

    DirectX::XMMATRIX world;
    GetWorldMatrix(world);
    const Vector4f right4 = *(const Vector4f*)&world.r[0];
    const Vector4f up4 = *(const Vector4f*)&world.r[1];
    Vector3f center = *(const Vector3f*)&world.r[3];
    const float halfW = m_SpriteSize_X * 0.5f;
    const float halfH = m_SpriteSize_Y * 0.5f;
    center.x += halfW;
    center.y += halfH;

    // Authored 2D sprite angles rotate around the rectangle's center;
    // border strips use +/-90 degrees and corner sprites use 180 degrees.
    const float radians = m_Angle * (3.14159265358979323846f / 180.f);
    const float cosine = std::cos(radians), sine = std::sin(radians);
    auto corner = [&](const float dx, const float dy) -> Vector3f {
        const float x = dx * cosine - dy * sine;
        const float y = dx * sine + dy * cosine;
        return Vector3f(center.x + right4.x * x + up4.x * y,
                        center.y + right4.y * x + up4.y * y,
                        center.z + right4.z * x + up4.z * y);
    };
    Vector3f corners3[4] = { corner(-halfW, -halfH), corner(-halfW, halfH),
                             corner(halfW, -halfH), corner(halfW, halfH) };

    if (m_SpriteFlags.IsScreenRelative)
    {
        ScreenResolution res;
        if (g_GfxInternal)
            g_GfxInternal->GetScreenResolution(res);
        const float scaleX = (float)res.x * 0.00125f;        // @0x9B6B50 (1/800)
        const float scaleY = (float)res.y * 0.0016666667f;   // @0x9B3978 (1/600)
        for (Vector3f& c : corners3)
        {
            c.x *= scaleX;
            c.y *= scaleY;
        }
    }

    Vector2f corners2[4];
    for (int i = 0; i < 4; ++i)
        corners2[i] = Vector2f(corners3[i].x, corners3[i].y);

    if (m_SpriteFlags.UseVirtualHud)
    {
        //  Native device creation initializes VirtualHud from the
        //  actual screen size; do the same lazily here (the Linux
        //  backend never calls the Dx9 init path, leaving the
        //  conversion at zero/NaN without it).
        if (!VirtualHud::VirtualHudInstance.IsInitialized() && g_GfxInternal)
        {
            const ScreenResolution vp = g_GfxInternal->GetViewportResolution();
            if (vp.x > 0 && vp.y > 0)
                VirtualHud::VirtualHudInstance.InitializeFromScreen((float)vp.x, (float)vp.y);
        }
        for (Vector2f& c : corners2)
        {
            Vector2f out;
            VirtualHud::VirtualHudInstance._420280(out, c.x, c.y);
            c = out;
        }
    }

    TextureAsset* const texAsset = m_Texture.GetAsset<TextureAsset>();
    //  Native masks the texture pointer's low tag bits
    //  ([asset+0x28] & ~3) before dereferencing it. On Linux,
    //  TextureAsset::ApplyAssetData creates m_Texture_1 with the
    //  decoded level-0 bits; when creation was skipped (unsupported
    //  format / placeholder), fall through with a null texture:
    //  the OGL backend draws the quad untextured (solid corner
    //  colours) instead of skipping the sprite.
    Texture* tex = nullptr;
    if (texAsset && texAsset->m_Texture_1)
    {
        tex = (Texture*)((uintptr_t)texAsset->m_Texture_1 & ~3u);
        if ((uintptr_t)tex < 0x1000000)
            tex = nullptr;
    }
    //  Native ready-flag test: ([tex+0x24] >> 9) & 1 (raw offset
    //  on the native-comparable Texture layout).
    if (tex && ((*(const uint32_t*)((const char*)tex + 0x24) >> 9) & 1) != 0)
        return;

    // Native Sprite::Render2D (@0x8F4C40) submits corners/UVs as
    // TL, BL, TR, BR and the four colour properties cyclically as
    // c2, c3, c4, c1.
    Vector2f uvs[4] = { Vector2f(m_v1u, m_v1v),
                              Vector2f(m_v2u, m_v2v),
                              Vector2f(m_v3u, m_v3v),
                              Vector2f(m_v4u, m_v4v) };
    // Authored UVs span the image, excluding power-of-two padding.
    if (tex && tex->m_SurfaceSize.x && tex->m_SurfaceSize.y)
    {
        for (auto& uv : uvs)
        {
            uv.x *= (float)tex->m_Resolution.x / tex->m_SurfaceSize.x;
            uv.y *= (float)tex->m_Resolution.y / tex->m_SurfaceSize.y;
        }
    }
    const ColorRGB colors[4] = { CornerColor(m_ColorRGB_1.ColorDword),
                                 CornerColor(m_ColorRGB_2.ColorDword),
                                 CornerColor(m_ColorRGB_3.ColorDword),
                                 CornerColor(m_ColorRGB_4.ColorDword) };
    if ((flags & 0x400) == 0) //  !ColorsAllSame
        fb->SubmitRenderTexturedQuad2D_4Command(tex, corners2[0], corners2[1], corners2[2], corners2[3],
                                                uvs[0], uvs[1], uvs[3], uvs[2],
                                                colors[1], colors[2], colors[3], colors[0]);
    else
        fb->SubmitRenderTexturedQuad2D_3Command(tex, corners2[0], corners2[1], corners2[2], corners2[3],
                                                uvs[0], uvs[1], uvs[3], uvs[2], colors[0]);
}

//  Purpose: 3D quad submit helper @0x8F57F0 (called by Render
//  for Is3D sprites): constant-size distance scaling (mode 2
//  clamp to far/near, mode 1 smoothstepped shrink with lod
//  fade and viewport-width compensation, formulas from the
//  native pseudocode), billboard corners from the active
//  camera basis (or world basis when AxisAlign3D bit 0x100 is
//  set), axis-align/cull state submits, then the textured quad
//  (4-colour or single-colour by ColorsAllSame). Deviations:
//  the native quaternion billboard construction (camera-inverse
//  quaternion multiply) is modelled with the camera basis
//  vectors directly, and the VM state thunks are modelled by
//  the equivalent FrameBuffer submits.
void Sprite::Render3D()
{
    FrameBuffer* const fb = m_FrameBuffer;
    if (!fb)
        return;
    const uint32_t flags = FlagsWord();
    fb->SubmitSetBlendModeCommand((int)((flags >> 17) & 3));

    Vector3f center;
    {
        Vector4f pos4;
        GetWorldPos(pos4);
        center = Vector3f(pos4.x, pos4.y, pos4.z);
    }

    float scale = 1.0f;
    const uint32_t constSizeMode = (flags >> 8) & 3;
    const Vector4f& camPos4 = Camera::ActiveCameraPosition;
    const float dx = camPos4.x - center.x;
    const float dy = camPos4.y - center.y;
    const float dz = camPos4.z - center.z;
    const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    const float nearD = (float)(uint8_t)m_ConstSizeNear;
    const float farD = (float)(uint8_t)m_ConstSizeFar * 10.0f;
    if (constSizeMode == 2)
    {
        if (dist < nearD)
            scale = 1.0f;
        else if (farD <= dist)
            scale = nearD > 0.0f ? farD / nearD : 1.0f;
        else if (nearD > 0.0f)
            scale = dist / nearD;
    }
    else if (constSizeMode == 1)
    {
        const float shrinkByte = (float)(uint8_t)m_ConstSizeFarShrink;
        if (shrinkByte > 0.0f && nearD > 0.0f && farD > nearD)
        {
            float local130 = 100.0f / shrinkByte;
            if (dist <= nearD || farD <= dist)
            {
                local130 = (nearD <= dist) ? local130 * nearD : nearD;
            }
            else
            {
                const float range = farD - nearD;
                const float t = (dist - nearD) / range;
                local130 = (((((t * 3.0f - t * t * t) + 2.0f) * range * 0.25f + nearD) - nearD) *
                            (local130 - 1.0f) / range + 1.0f) * nearD;
            }
            const float lodFade = GetLodFade();
            float viewportWidth = 1.0f;
            if (g_GfxInternal)
                viewportWidth = (float)g_GfxInternal->GetViewportResolution().x;
            if (local130 != 0.0f && viewportWidth != 0.0f)
                scale = (((nearD / local130) * dist * lodFade) / viewportWidth) * 2.0f;
        }
    }

    const float halfW = m_SpriteSize_X * scale * 0.5f;
    const float halfH = m_SpriteSize_Y * scale * 0.5f;

    Vector3f right, up;
    const bool axisAlign = (flags & 0x100) != 0;
    Node* const basisNode = (!axisAlign && Scene::SceneInstance && Scene::SceneInstance->m_ActiveCamera)
                            ? (Node*)Scene::SceneInstance->m_ActiveCamera
                            : (Node*)this;
    DirectX::XMMATRIX basisMat;
    basisNode->GetWorldMatrix(basisMat);
    right = *(const Vector3f*)&basisMat.r[0];
    up = *(const Vector3f*)&basisMat.r[1];

    auto corner = [&](const float cx, const float cy) -> Vector3f {
        return Vector3f(center.x + right.x * cx + up.x * cy,
                        center.y + right.y * cx + up.y * cy,
                        center.z + right.z * cx + up.z * cy);
    };
    const Vector3f corners[4] = { corner(-halfW, halfH), corner(-halfW, -halfH),
                                  corner(halfW, halfH), corner(halfW, -halfH) };

    fb->SubmitSetAxisAlignCommand((short)((flags >> 0x15) & 7));
    fb->SubmitSetCullModeCommand((int)((flags >> 0x13) & 3));

    TextureAsset* const texAsset = m_Texture.GetAsset<TextureAsset>();
    //  Native masks the texture pointer's low tag bits
    //  ([asset+0x28] & ~3) before dereferencing it. On Linux,
    //  TextureAsset::ApplyAssetData creates m_Texture_1 with the
    //  decoded level-0 bits; when creation was skipped (unsupported
    //  format / placeholder), fall through with a null texture:
    //  the OGL backend draws the quad untextured (solid corner
    //  colours) instead of skipping the sprite.
    Texture* tex = nullptr;
    if (texAsset && texAsset->m_Texture_1)
    {
        tex = (Texture*)((uintptr_t)texAsset->m_Texture_1 & ~3u);
        if ((uintptr_t)tex < 0x1000000)
            tex = nullptr;
    }
    if (tex && ((*(const uint32_t*)((const char*)tex + 0x24) >> 9) & 1) != 0)
        return;

    const Vector2f uvs[4] = { Vector2f(m_v1u, m_v1v),
                              Vector2f(m_v2u, m_v2v),
                              Vector2f(m_v3u, m_v3v),
                              Vector2f(m_v4u, m_v4v) };
    const ColorRGB colors[4] = { CornerColor(m_ColorRGB_1.ColorDword),
                                 CornerColor(m_ColorRGB_2.ColorDword),
                                 CornerColor(m_ColorRGB_3.ColorDword),
                                 CornerColor(m_ColorRGB_4.ColorDword) };
    if ((flags & 0x400) == 0) //  !ColorsAllSame
        fb->SubmitRenderTexturedQuad_3Command(tex, corners[0], corners[1], corners[2], corners[3],
                                              uvs[0], uvs[1], uvs[2], uvs[3],
                                              colors[0], colors[1], colors[2], colors[3]);
    else
        fb->SubmitRenderTexturedQuad_2Command(tex, corners[0], corners[1], corners[2], corners[3],
                                              uvs[0], uvs[1], uvs[2], uvs[3], colors[0]);
}

//  Purpose: Sprite::Render @0x8F6CC0 (vtable slot 8): gate on
//  texture presence, scene mode and HUD visibility; free the
//  framebuffer when quad lod culling kills the sprite (3D
//  only); skip near-transparent sprites; rebuild the recorded
//  quad when dirty/forced (allocating the FrameBuffer with
//  native ctor args 0x20/0x46|0x4A/2), else resubmit the cached
//  commands; finally submit the buffer to its render layer
//  (priority-layer table @0xA12E78 = {23,24,25,26,28,29} for
//  2D sprites, (layer+6) or 0x10 for 3D by cull/axis bits, 1
//  for infinite-distance). The VM state thunks around the
//  helpers (@0x1316050/@0x13183D0) have no identified repo
//  equivalent and are skipped (documented deviation).
void Sprite::Render()
{
    if (!m_Texture.m_AssetPtr)
        return;
    uint32_t flags = FlagsWord();
    const bool is3d = ((flags >> 4) & 1) != 0;
    const bool showHud = Script::ShowHud;
    const bool playModeNotStop = Scene::SceneInstance &&
                                 Scene::SceneInstance->m_PlayMode != Scene::MODE_STOP;
    if (!(is3d || showHud || playModeNotStop))
        return;

    if (is3d && ((int8_t)flags >= 0))
    {
        const float lodFade = GetLodFade();
        const bool lodBad = (m_QuadTree && (unsigned char)m_QuadTree->m_Lod > 5) ||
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

    bool forceRebuild = false;
    if (is3d)
    {
        const bool indexZero = (flags & 0xf800) == 0;
        const bool axisOk = ((flags & 0xe00000) != 0x800000);
        const float lodDist = m_QuadTree ? std::sqrt((float)(m_QuadTree->m_LodDistance & 0x7fffffff)) : 0.0f;
        if (((flags & 0xf800) == 0 || (axisOk && lodDist <= 30.0f)))
            forceRebuild = true;
        (void)indexZero;
    }
    if ((int8_t)flags < 0)
        forceRebuild = true;

    const bool dirty = (m_Id._3 & 1) != 0;
    if (dirty || forceRebuild || (flags & 0x300) != 0 || !m_FrameBuffer)
    {
        m_Id._3 &= (unsigned char)~1;
        if (!m_FrameBuffer)
        {
            if (!MemoryManager::Released)
                m_FrameBuffer = new FrameBuffer(0x20, ((flags & 0xf00) != 0) ? 0x4a : 0x46, 2);
            if (!m_FrameBuffer)
                return;
        }
        FlagsWordMut() &= ~0x01000000u;
        m_FrameBuffer->Reset();
        if (!is3d)
        {
            if ((int)(m_Opacity & 0xff) < 0xfe)
                m_FrameBuffer->SubmitSetOpacityCommand(opacityF, nullptr);
            Render2D();
        }
        else
        {
            const float lodFade = GetLodFade();
            const int lodScaled = (int)(lodFade * (m_Opacity & 0xff));
            if (lodScaled < 0xfe)
                m_FrameBuffer->SubmitSetOpacityCommand(lodFade * (m_Opacity & 0xff) * (1.0f / 255.0f), nullptr);
            const int lodInt = (int)lodFade;
            uint32_t f = FlagsWord();
            f ^= (((uint32_t)(10 - lodInt) * 0x800 ^ f) & 0xf800);
            FlagsWordMut() = f;
            Render3D();
        }
        m_FrameBuffer->_436BF0();
    }
    else if (((flags & 0x1010000) != 0) &&
             ((*(const uint32_t*)((const char*)m_FrameBuffer + 0x24) >> 9 & 1) == 0))
    {
        if (!m_FrameBuffer->_436030())
            return;
        //  Native tails into the VM to resubmit cached commands;
        //  the recorded commands are intact (Reset not called),
        //  so falling through to the layer submit replays them.
    }

    if (!m_FrameBuffer)
        return;
    uint32_t f = FlagsWord();
    if (f & 0x10)
    {
        f = ((((f >> 11) - 1) * 0x800 ^ f) & 0xf800) ^ f;
        FlagsWordMut() = f;
        f = FlagsWord();
    }
    int layer;
    if ((int8_t)f < 0)
    {
        layer = 1;
    }
    else if (f & 0x10)
    {
        if ((f & 0x60000) == 0x20000)
        {
            m_FrameBuffer->_436040(0x10, 0);
            return;
        }
        m_FrameBuffer->_436040((int)(f & 0xf) + 6, 0);
        return;
    }
    else
    {
        static const int kPriorityLayers[8] = { 23, 24, 25, 26, 28, 29, -1, -1 }; //  @0xA12E78
        const int idx = (int)(f & 0xf);
        layer = (idx < 8 && kPriorityLayers[idx] >= 0) ? kPriorityLayers[idx] : 23;
    }
    m_FrameBuffer->_436040(layer, 0);
}

const bool Sprite::Is3D() const
{
    return m_SpriteFlags.Is3D;
}

void Sprite::SetIs3D(const bool is3d)
{
    const bool current3DStatus = m_SpriteFlags.Is3D;
    StoreProperty(14, &current3DStatus, tTRUTH);

    m_SpriteFlags.Is3D = is3d;
    m_QuadTree->Refresh();
    m_Id._3 = 1;
}

const bool Sprite::IsScreenRelative() const
{
    return m_SpriteFlags.IsScreenRelative;
}

void Sprite::SetIsScreenRelative(const bool relative)
{
    m_SpriteFlags.IsScreenRelative = relative;
    m_QuadTree->Refresh();
    m_Id._3 = 1;
}

const bool Sprite::UseVirtualHud() const
{
    return m_SpriteFlags.UseVirtualHud;
}

void Sprite::SetUseVirtualHud(const bool use)
{
    m_SpriteFlags.UseVirtualHud = use;

    m_QuadTree->Refresh();
    m_Id._3 = 1;
}

const eCullMode Sprite::GetCullMode() const
{
    return m_SpriteFlags.CullMode;
}

void Sprite::SetCullMode(const eCullMode cullmode)
{
    const eCullMode currentCullMode = m_SpriteFlags.CullMode;
    StoreProperty(15, &currentCullMode, tINTEGER);

    m_SpriteFlags.CullMode = cullmode;
    m_Id._3 = 1;
}

const ePlane Sprite::GetPriorityLayer() const
{
    return m_SpriteFlags.PriorityLayer;
}

void Sprite::SetPriorityLayer(const ePlane layer)
{
    const ePlane currentPriorityLayer = m_SpriteFlags.PriorityLayer;
    StoreProperty(16, &currentPriorityLayer, tINTEGER);

    m_SpriteFlags.PriorityLayer = layer;
    m_Id._3 = 1;
}

const bool Sprite::IsInfiniteDistance() const
{
    return m_SpriteFlags.InfiniteDistance;
}

void Sprite::SetIsInfiniteDistance(const bool inf)
{
    const bool currentInfiniteDistance = m_SpriteFlags.InfiniteDistance;
    StoreProperty(17, &currentInfiniteDistance, tTRUTH);

    m_SpriteFlags.InfiniteDistance = inf;
    m_QuadTree->Refresh();
    m_Id._3 = 1;
}

const eSizeMode Sprite::GetConstantSizeMode() const
{
    return m_SpriteFlags.ConstantSizeMode;
}

void Sprite::SetConstantSizeMode(const eSizeMode sizemode)
{
    const eSizeMode currentSizeMode = m_SpriteFlags.ConstantSizeMode;
    StoreProperty(18, &currentSizeMode, tINTEGER);

    m_SpriteFlags.ConstantSizeMode = sizemode;
    m_QuadTree->Refresh();
    m_Id._3 = 1;
}

const float Sprite::GetConstSizeNear() const
{
    return m_ConstSizeNear;
}

void Sprite::SetConstSizeNear(const float sizenear)
{
    StoreProperty(19, &m_ConstSizeNear, tNUMBER);

    m_ConstSizeNear = (char)sizenear;
}

const float Sprite::GetConstSizeFar() const
{
    return m_ConstSizeFar * 10.f;
}

void Sprite::SetConstSizeFar(const float sizefar)
{
    StoreProperty(20, &m_ConstSizeFar, tNUMBER);
    m_ConstSizeFar = (char)(sizefar * 0.1f);
}

const float Sprite::GetConstSizeFarShrink() const
{
    return m_ConstSizeFarShrink;
}

void Sprite::SetConstSizeFarShrink(const float farshrink)
{
    StoreProperty(21, &m_ConstSizeFarShrink, tNUMBER);

    m_ConstSizeFarShrink = (char)farshrink;
}

const eAxisAlign Sprite::GetAxisAlign3D() const
{
    return m_SpriteFlags.AxisAlign3D;
}

void Sprite::SetAxisAlign3D(const eAxisAlign axisalign)
{
    const eAxisAlign currentAxisAlign = m_SpriteFlags.AxisAlign3D;
    StoreProperty(22, &currentAxisAlign, tINTEGER);

    m_SpriteFlags.AxisAlign3D = axisalign;
    m_Id._3 = 1;
}

const float Sprite::GetAngle() const
{
    return m_Angle;
}

void Sprite::SetAngle(const float angle)
{
    StoreProperty(23, &m_Angle, tNUMBER);

    m_Angle = angle;
    m_Id._3 = 1;
}

const float Sprite::GetV1U() const
{
    return m_v1u;
}

void Sprite::SetV1U(const float u)
{
    StoreProperty(24, &m_v1u, tNUMBER);

    m_v1u = u;
    m_Id._3 = 1;
}

const float Sprite::GetV1V() const
{
    return m_v1v;
}

void Sprite::SetV1V(const float v)
{
    StoreProperty(25, &m_v1v, tNUMBER);

    m_v1v = v;
    m_Id._3 = 1;
}

const float Sprite::GetV2U() const
{
    return m_v2u;
}

void Sprite::SetV2U(const float u)
{
    StoreProperty(26, &m_v2u, tNUMBER);

    m_v2u = u;
    m_Id._3 = 1;
}

const float Sprite::GetV2V() const
{
    return m_v2v;
}

void Sprite::SetV2V(const float v)
{
    StoreProperty(27, &m_v2v, tNUMBER);

    m_v2v = v;
    m_Id._3 = 1;
}

const float Sprite::GetV3U() const
{
    return m_v3u;
}

void Sprite::SetV3U(const float u)
{
    StoreProperty(28, &m_v3u, tNUMBER);

    m_v3u = u;
    m_Id._3 = 1;
}

const float Sprite::GetV3V() const
{
    return m_v3v;
}

void Sprite::SetV3V(const float v)
{
    StoreProperty(29, &m_v3v, tNUMBER);

    m_v3v = v;
    m_Id._3 = 1;
}

const float Sprite::GetV4U() const
{
    return m_v4u;
}

void Sprite::SetV4U(const float u)
{
    StoreProperty(30, &m_v4u, tNUMBER);

    m_v4u = u;
    m_Id._3 = 1;
}

const float Sprite::GetV4V() const
{
    return m_v4v;
}

void Sprite::SetV4V(const float v)
{
    StoreProperty(31, &m_v4v, tNUMBER);

    m_v4v = v;
    m_Id._3 = 1;
}

void Sprite::GetColorRGB1(ColorRGB& outColor) const
{
    outColor =
    {
        (float)(m_ColorRGB_1.Red * (1.f / 255.f)),
        (float)(m_ColorRGB_1.Green * (1.f / 255.f)),
        (float)(m_ColorRGB_1.Blue * (1.f / 255.f)),
        (float)(m_ColorRGB_1.Alpha * (1.f / 255.f))
    };
}

void Sprite::SetColorRGB1(const ColorRGB& color)
{
    const ColorRGB currentColor1((float)m_ColorRGB_1.Red * (1.f / 255.f), (float)m_ColorRGB_1.Green * (1.f / 255.f), (float)m_ColorRGB_1.Blue * (1.f / 255.f), (float)m_ColorRGB_1.Alpha * (1.f / 255.f));
    StoreProperty(32, &currentColor1, tVECTOR);

    m_ColorRGB_1.ColorDword = D3DCOLOR_DWORD(color.r, color.g, color.b, color.a);
    m_Id._3 = 1;

    m_SpriteFlags.ColorsAllSame =
        m_ColorRGB_1.ColorDword == m_ColorRGB_2.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_3.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_4.ColorDword;
}

const float Sprite::GetColorA1() const
{
    return (float)(m_ColorRGB_1.Alpha * (1.f / 255.f));
}

void Sprite::SetColorA1(const float alpha)
{
    const float currentColor1AlphaValue = (float)(m_ColorRGB_1.Alpha * (1.f / 255.f));
    StoreProperty(33, &currentColor1AlphaValue, tNUMBER);

    m_ColorRGB_1.Alpha = (unsigned char)(alpha * 255.f);
    m_Id._3 = 1;

    m_SpriteFlags.ColorsAllSame =
        m_ColorRGB_1.ColorDword == m_ColorRGB_2.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_3.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_4.ColorDword;
}

void Sprite::GetColorRGB2(ColorRGB& outColor) const
{
    outColor =
    {
        (float)(m_ColorRGB_2.Red * (1.f / 255.f)),
        (float)(m_ColorRGB_2.Green * (1.f / 255.f)),
        (float)(m_ColorRGB_2.Blue * (1.f / 255.f)),
        (float)(m_ColorRGB_2.Alpha * (1.f / 255.f))
    };
}

void Sprite::SetColorRGB2(const ColorRGB& color)
{
    const ColorRGB currentColor2((float)m_ColorRGB_2.Red * (1.f / 255.f), (float)m_ColorRGB_2.Green * (1.f / 255.f), (float)m_ColorRGB_2.Blue * (1.f / 255.f), (float)m_ColorRGB_2.Alpha * (1.f / 255.f));
    StoreProperty(34, &currentColor2, tVECTOR);

    m_ColorRGB_2.ColorDword = D3DCOLOR_DWORD(color.r, color.g, color.b, color.a);
    m_Id._3 = 1;

    m_SpriteFlags.ColorsAllSame =
        m_ColorRGB_1.ColorDword == m_ColorRGB_2.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_3.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_4.ColorDword;
}

const float Sprite::GetColorA2() const
{
    return (float)(m_ColorRGB_2.Alpha * (1.f / 255.f));
}

void Sprite::SetColorA2(const float alpha)
{
    const float currentColor2AlphaValue = (float)(m_ColorRGB_2.Alpha * (1.f / 255.f));
    StoreProperty(35, &currentColor2AlphaValue, tNUMBER);

    m_ColorRGB_2.Alpha = (unsigned char)(alpha * 255.f);
    m_Id._3 = 1;

    m_SpriteFlags.ColorsAllSame =
        m_ColorRGB_1.ColorDword == m_ColorRGB_2.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_3.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_4.ColorDword;
}

void Sprite::GetColorRGB3(ColorRGB& outColor) const
{
    outColor =
    {
        (float)(m_ColorRGB_3.Red * (1.f / 255.f)),
        (float)(m_ColorRGB_3.Green * (1.f / 255.f)),
        (float)(m_ColorRGB_3.Blue * (1.f / 255.f)),
        (float)(m_ColorRGB_3.Alpha * (1.f / 255.f))
    };
}

void Sprite::SetColorRGB3(const ColorRGB& color)
{
    const ColorRGB currentColor3((float)m_ColorRGB_3.Red * (1.f / 255.f), (float)m_ColorRGB_3.Green * (1.f / 255.f), (float)m_ColorRGB_3.Blue * (1.f / 255.f), (float)m_ColorRGB_3.Alpha * (1.f / 255.f));
    StoreProperty(36, &currentColor3, tVECTOR);

    m_ColorRGB_3.ColorDword = D3DCOLOR_DWORD(color.r, color.g, color.b, color.a);
    m_Id._3 = 1;

    m_SpriteFlags.ColorsAllSame =
        m_ColorRGB_1.ColorDword == m_ColorRGB_2.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_3.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_4.ColorDword;
}

const float Sprite::GetColorA3() const
{
    return (float)(m_ColorRGB_3.Alpha * (1.f / 255.f));
}

void Sprite::SetColorA3(const float alpha)
{
    const float currentColor3AlphaValue = (float)(m_ColorRGB_3.Alpha * (1.f / 255.f));
    StoreProperty(37, &currentColor3AlphaValue, tNUMBER);

    m_ColorRGB_3.Alpha = (unsigned char)(alpha * 255.f);
    m_Id._3 = 1;

    m_SpriteFlags.ColorsAllSame =
        m_ColorRGB_1.ColorDword == m_ColorRGB_2.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_3.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_4.ColorDword;
}

void Sprite::GetColorRGB4(ColorRGB& outColor) const
{
    outColor =
    {
        (float)(m_ColorRGB_4.Red * (1.f / 255.f)),
        (float)(m_ColorRGB_4.Green * (1.f / 255.f)),
        (float)(m_ColorRGB_4.Blue * (1.f / 255.f)),
        (float)(m_ColorRGB_4.Alpha * (1.f / 255.f))
    };
}

void Sprite::SetColorRGB4(const ColorRGB& color)
{
    const ColorRGB currentColor4((float)m_ColorRGB_4.Red * (1.f / 255.f), (float)m_ColorRGB_4.Green * (1.f / 255.f), (float)m_ColorRGB_4.Blue * (1.f / 255.f), (float)m_ColorRGB_4.Alpha * (1.f / 255.f));
    StoreProperty(38, &currentColor4, tVECTOR);

    m_ColorRGB_4.ColorDword = D3DCOLOR_DWORD(color.r, color.g, color.b, color.a);
    m_Id._3 = 1;

    m_SpriteFlags.ColorsAllSame =
        m_ColorRGB_1.ColorDword == m_ColorRGB_2.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_3.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_4.ColorDword;
}

const float Sprite::GetColorA4() const
{
    return (float)(m_ColorRGB_4.Alpha * (1.f / 255.f));
}

void Sprite::SetColorA4(const float alpha)
{
    const float currentColor4AlphaValue = (float)(m_ColorRGB_4.Alpha * (1.f / 255.f));
    StoreProperty(39, &currentColor4AlphaValue, tNUMBER);

    m_ColorRGB_4.Alpha = (unsigned char)(alpha * 255.f);
    m_Id._3 = 1;

    m_SpriteFlags.ColorsAllSame =
        m_ColorRGB_1.ColorDword == m_ColorRGB_2.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_3.ColorDword &&
        m_ColorRGB_1.ColorDword == m_ColorRGB_4.ColorDword;
}

const bool Sprite::MouseInputEnabled() const
{
    return m_SpriteState.MouseEventsEnabled;
}

void Sprite::SetMouseInputEnabled(const bool enabled)
{
    m_SpriteState.MouseEventsEnabled = enabled;
}

void Sprite::SetTextureFromSprite(int* args)
{
    if (!args[0])
        return;

    m_Texture.m_AssetPtr = (Asset*)((Sprite*)args[0])->m_Texture.m_AssetPtr;
    m_Id._3 = 1;
}

void Sprite::Register()
{
    tSprite = new EntityType("Sprite");
    tSprite->InheritFrom(tNode);
    tSprite->SetCreator((CREATOR)Create);

    tSprite->RegisterProperty(tSTRING, "texture", (EntityGetterFunction)&GetTexture, (EntitySetterFunction)&SetTexture, "control=resource|type=*.bmp", 10);
    tSprite->RegisterProperty(tVECTOR, "sprite_size", (EntityGetterFunction)&GetSpriteSize, (EntitySetterFunction)&SetSpriteSize, "control=string", 11);
    tSprite->RegisterProperty(tINTEGER, "blendMode", (EntityGetterFunction)&GetBlendMode, (EntitySetterFunction)&SetBlendMode, "control=dropdown|Normal=0|Add=1", 12);
    tSprite->RegisterProperty(tNUMBER, "opacity", (EntityGetterFunction)&GetOpacity, (EntitySetterFunction)&SetOpacity, "control=slider|min=0|max=1", 13);
    tSprite->RegisterProperty(tTRUTH, "is_3d", (EntityGetterFunction)&Is3D, (EntitySetterFunction)&SetIs3D, "control=truth", 14);
    tSprite->RegisterProperty(tTRUTH, "is_screen_relative", (EntityGetterFunction)&IsScreenRelative, (EntitySetterFunction)&SetIsScreenRelative, "control=truth");
    tSprite->RegisterProperty(tTRUTH, "use_virtual_hud", (EntityGetterFunction)&UseVirtualHud, (EntitySetterFunction)&SetUseVirtualHud, "control=truth");
    tSprite->RegisterProperty(tINTEGER, "cullmode", (EntityGetterFunction)&GetCullMode, (EntitySetterFunction)&SetCullMode, "control=dropdown|None=0|Back=1", 15);
    tSprite->RegisterProperty(tINTEGER, "prioritylayer", (EntityGetterFunction)&GetPriorityLayer, (EntitySetterFunction)&SetPriorityLayer, "control=dropdown|Plane0=0|Plane1=1|Plane2=2|Plane3=3|Plane4=4", 16);
    tSprite->RegisterProperty(tTRUTH, "infinite_distance", (EntityGetterFunction)&IsInfiniteDistance, (EntitySetterFunction)&SetIsInfiniteDistance, "control=truth", 17);
    tSprite->RegisterProperty(tINTEGER, "constant_size_mode", (EntityGetterFunction)&GetConstantSizeMode, (EntitySetterFunction)&SetConstantSizeMode, "control=dropdown|Off=0|Mode1=1|Mode2=2", 18);
    tSprite->RegisterProperty(tNUMBER, "const_size_near", (EntityGetterFunction)&GetConstSizeNear, (EntitySetterFunction)&SetConstSizeNear, "control=slider|min=0|max=100", 19);
    tSprite->RegisterProperty(tNUMBER, "const_size_far", (EntityGetterFunction)&GetConstSizeFar, (EntitySetterFunction)&SetConstSizeFar, "control=slider|min=10|max=1000", 20);
    tSprite->RegisterProperty(tNUMBER, "const_size_far_shrink", (EntityGetterFunction)&GetConstSizeFarShrink, (EntitySetterFunction)&SetConstSizeFarShrink, "control=slider|min=0|max=100", 21);
    tSprite->RegisterProperty(tINTEGER, "AxisAlign3d", (EntityGetterFunction)&GetAxisAlign3D, (EntitySetterFunction)&SetAxisAlign3D, "control=dropdown|None=0|X_AXIS=1|Y_AXIS=2|Z_AXIS=3|XY_PLANE=4", 22);
    tSprite->RegisterProperty(tNUMBER, "angle", (EntityGetterFunction)&GetAngle, (EntitySetterFunction)&SetAngle, "control=slider|min=-180|max=180", 23);
    tSprite->RegisterProperty(tNUMBER, "v1u", (EntityGetterFunction)&GetV1U, (EntitySetterFunction)&SetV1U, "control=slider|min=0|max=1", 24);
    tSprite->RegisterProperty(tNUMBER, "v1v", (EntityGetterFunction)&GetV1V, (EntitySetterFunction)&SetV1V, "control=slider|min=0|max=1", 25);
    tSprite->RegisterProperty(tNUMBER, "v2u", (EntityGetterFunction)&GetV2U, (EntitySetterFunction)&SetV2U, "control=slider|min=0|max=1", 26);
    tSprite->RegisterProperty(tNUMBER, "v2v", (EntityGetterFunction)&GetV2V, (EntitySetterFunction)&SetV2V, "control=slider|min=0|max=1", 27);
    tSprite->RegisterProperty(tNUMBER, "v3u", (EntityGetterFunction)&GetV3U, (EntitySetterFunction)&SetV3U, "control=slider|min=0|max=1", 28);
    tSprite->RegisterProperty(tNUMBER, "v3v", (EntityGetterFunction)&GetV3V, (EntitySetterFunction)&SetV3V, "control=slider|min=0|max=1", 29);
    tSprite->RegisterProperty(tNUMBER, "v4u", (EntityGetterFunction)&GetV4U, (EntitySetterFunction)&SetV4U, "control=slider|min=0|max=1", 30);
    tSprite->RegisterProperty(tNUMBER, "v4v", (EntityGetterFunction)&GetV4V, (EntitySetterFunction)&SetV4V, "control=slider|min=0|max=1", 31);
    tSprite->RegisterProperty(tVECTOR, "color_rgb1", (EntityGetterFunction)&GetColorRGB1, (EntitySetterFunction)&SetColorRGB1, "control=colorrgb", 32);
    tSprite->RegisterProperty(tNUMBER, "color_a1", (EntityGetterFunction)&GetColorA1, (EntitySetterFunction)&SetColorA1, "control=slider|min=0|max=1", 33);
    tSprite->RegisterProperty(tVECTOR, "color_rgb2", (EntityGetterFunction)&GetColorRGB2, (EntitySetterFunction)&SetColorRGB2, "control=colorrgb", 34);
    tSprite->RegisterProperty(tNUMBER, "color_a2", (EntityGetterFunction)&GetColorA2, (EntitySetterFunction)&SetColorA2, "control=slider|min=0|max=1", 35);
    tSprite->RegisterProperty(tVECTOR, "color_rgb3", (EntityGetterFunction)&GetColorRGB3, (EntitySetterFunction)&SetColorRGB3, "control=colorrgb", 36);
    tSprite->RegisterProperty(tNUMBER, "color_a3", (EntityGetterFunction)&GetColorA3, (EntitySetterFunction)&SetColorA3, "control=slider|min=0|max=1", 37);
    tSprite->RegisterProperty(tVECTOR, "color_rgb4", (EntityGetterFunction)&GetColorRGB4, (EntitySetterFunction)&SetColorRGB4, "control=colorrgb", 38);
    tSprite->RegisterProperty(tNUMBER, "color_a4", (EntityGetterFunction)&GetColorA4, (EntitySetterFunction)&SetColorA4, "control=slider|min=0|max=1", 39);
    tSprite->RegisterProperty(tTRUTH, "enable_mouse_input", (EntityGetterFunction)&MouseInputEnabled, (EntitySetterFunction)&SetMouseInputEnabled, "control=truth");

    tSprite->RegisterScript("settexturefromsprite(entity)", (EntityFunctionMember)&SetTextureFromSprite);

    tSprite->PropagateProperties();

    SpritesList = new std::vector<Sprite*>;

    OnMouseEnterCommand = GetCommandByName("OnMouseEnter");
    OnMouseExitCommand = GetCommandByName("OnMouseExit");
    OnMouseOverCommand = GetCommandByName("OnMouseOver");
}

Sprite* Sprite::Create(AllocatorIndex)
{
    return new Sprite;
}

void Sprite::TriggerMouseCallbacks()
{
    if (OnMouseEnterCommand == -1)
        OnMouseEnterCommand = GetCommandByName("OnMouseEnter");
    if (OnMouseExitCommand == -1)
        OnMouseExitCommand = GetCommandByName("OnMouseExit");
    if (OnMouseOverCommand == -1)
        OnMouseOverCommand = GetCommandByName("OnMouseOver");

#ifdef PLATFORM_LINUX
    // The Linux window is always treated as windowed; the SDL mouse layer
    // keeps both position fields in sync anyway.
    tagPOINT mousepos = g_InputMouse->m_WindowedMousePosition;
#else
    tagPOINT mousepos = g_GfxInternal_Dx9->m_Windowed ? g_InputMouse->m_WindowedMousePosition : g_InputMouse->m_FullscreenMousePosition;
#endif
    ScreenResolution screenres;
    g_GfxInternal->GetScreenResolution(screenres);
    screenres =
    {
     (unsigned int)((float)mousepos.x / ((float)screenres.x * 0.00125f)),
     (unsigned int)((float)mousepos.y / ((float)screenres.y * 0.0016666667f))
    };

    if (!SpritesList->size())
        return;

    for (std::vector<Sprite*>::const_iterator it = SpritesList->cbegin(); it != SpritesList->cend(); ++it)
    {
        if ((*it)->m_SpriteState.MouseEventsEnabled &&
            (*it)->m_SpriteFlags.Is3D == 0 && (((*it)->m_Flags.Disable | (*it)->m_Flags.Invisible) & 1) == 0)
        {
            Vector4f spritepos;
            (*it)->GetPos(spritepos);

            if ((*it)->m_SpriteFlags.IsScreenRelative)
                mousepos = { (LONG)screenres.x, (LONG)screenres.y };

            if (mousepos.x < spritepos.x || mousepos.y < mousepos.y ||
                (mousepos.x + (*it)->m_SpriteSize_X) < mousepos.x || (mousepos.y + (*it)->m_SpriteSize_Y) < mousepos.y)
            {
                if ((*it)->m_SpriteState.MouseEventsEnabled && (*it)->m_SpriteState.MouseOver)
                {
                    (*it)->TriggerGlobalScript(OnMouseExitCommand, 0);
                    (*it)->m_SpriteState.MouseOver = false;
                }
            }
            else
            {
                if ((*it)->m_SpriteState.MouseOver == false)
                {
                    (*it)->TriggerGlobalScript(OnMouseEnterCommand, 0);
                    (*it)->m_SpriteState.MouseOver = true;
                }

                (*it)->TriggerGlobalScript(OnMouseOverCommand, 0);
            }
        }
    }
}

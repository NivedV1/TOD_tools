// Linux engine-facing GfxInternal bridge.
// This preserves the decompiled class interface and forwards the supported
// window/render-state operations to the SDL2/OpenGL backend. Frame-buffer
// command execution and effects remain unimplemented.
#include "GfxInternal.h"
#include "GfxInternal_OGL.h"
#include "Texture.h"
#include "Texture_OGL.h"
#include "Timer.h"
#include "Surface.h"
#include "MutableTextureBuffer.h"
#include "BuiltinType.h"
#include "MoviePlayer.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <set>

bool GfxInternal::WideScreen = false;
bool GfxInternal::FSAA = false;
float GfxInternal::RatioXY = 1.0f;
float GfxInternal::_A3A064 = 0.0f;
DirectX::XMMATRIX GfxInternal::_A3A268 = DirectX::XMMatrixIdentity();
GfxInternal* g_GfxInternal = nullptr;

namespace
{
    ScreenResolution EmptyResolution{0, 0};

    bool HasRenderer()
    {
        return g_GfxInternal_OGL && g_GfxInternal_OGL->Context();
    }

    //  Purpose: return the Texture_OGL* bound to an engine Texture,
    //  uploading its CPU-side decoded RGBA (Texture::m_TextureSurfaceBits,
    //  filled by TextureAsset::ApplyAssetData at asset-load time) on
    //  first draw and caching it in Texture::m_Texture -- the same
    //  on-demand model as BinkWrapper::BinkUpdateTexture for movie
    //  frames. Called from the textured-quad / BeginText / BeginShadow
    //  command handlers so GL calls stay on the render thread.
    //  Textures without decoded bits (mutable-surface textures such as
    //  fonts/checkerboards) keep the previous null-object behavior.
    void* TextureObjectFor(const Texture* texture)
    {
        if (!texture)
            return nullptr;
        if (texture->m_Texture)
            return texture->m_Texture;
        if (!texture->m_TextureSurfaceBits)
            return nullptr;
        const unsigned int width = texture->m_SurfaceSize.x
                                       ? texture->m_SurfaceSize.x
                                       : texture->m_Resolution.x;
        const unsigned int height = texture->m_SurfaceSize.y
                                        ? texture->m_SurfaceSize.y
                                        : texture->m_Resolution.y;
        if (!width || !height)
            return nullptr;
        auto* ogl = new Texture_OGL();
        if (!ogl->UpdateRGBA(width, height, texture->m_TextureSurfaceBits))
        {
            delete ogl;
            return nullptr;
        }
        const_cast<Texture*>(texture)->m_Texture = ogl;
        return ogl;
    }

    // D3D9 FVF bits (the Linux shim does not define them).
    constexpr unsigned int kD3DFVF_XYZ     = 0x002u;
    constexpr unsigned int kD3DFVF_XYZRHW  = 0x004u;
    constexpr unsigned int kD3DFVF_NORMAL  = 0x010u;
    constexpr unsigned int kD3DFVF_DIFFUSE = 0x040u;
    constexpr unsigned int kD3DFVF_TEX1    = 0x100u;
    constexpr unsigned int kD3DFVF_TEX2    = 0x200u;

    // Linear reader for RenderList::m_ParamsArray. The upstream Pop* helpers
    // read from the tail of the buffer, which is inconsistent with the order
    // in which the Submit* helpers push parameters; this reader follows the
    // push order instead.
    struct RenderCursor
    {
        const int* params;
        unsigned int index;

        int Int() { return params[index++]; }
        unsigned int UInt() { return static_cast<unsigned int>(params[index++]); }
        float Float()
        {
            float value;
            std::memcpy(&value, &params[index], sizeof(value));
            ++index;
            return value;
        }
        bool Bool() { return params[index++] != 0; }
        Vector2f Vec2()
        {
            const float x = Float();
            const float y = Float();
            return Vector2f(x, y);
        }
        Vector3f Vec3()
        {
            const float x = Float();
            const float y = Float();
            const float z = Float();
            return Vector3f(x, y, z);
        }
        ColorRGB Color()
        {
            const float r = Float();
            const float g = Float();
            const float b = Float();
            const float a = Float();
            return ColorRGB(r, g, b, a);
        }
        void Skip(unsigned int count) { index += count; }
    };

    DirectX::XMMATRIX ReadModelMatrix(RenderCursor& cursor)
    {
        // RenderList::PushModelMatrix writes 4 rows x 3 columns; reconstruct
        // the fourth column (0, 0, 0, 1) exactly as PopMatrix does.
        DirectX::XMFLOAT4X4 values{};
        for (unsigned int row = 0; row < 4; ++row)
        {
            values.m[row][0] = cursor.Float();
            values.m[row][1] = cursor.Float();
            values.m[row][2] = cursor.Float();
            values.m[row][3] = (row == 3) ? 1.0f : 0.0f;
        }
        return DirectX::XMLoadFloat4x4(&values);
    }

    //  Purpose: stage-texture state for mesh/vertex draws, mirroring
    //  the Dx9 m_TexturesArray_2/m_TextureStageActive pair:
    //  CMD_SETCURRENTTEXTURE stages a texture, the next mesh/vertex
    //  draw binds the active stages (ResetTextures semantics) and
    //  clears the active flags.
    const Texture* s_stageTextures[2] = {nullptr, nullptr};
    bool s_stageActive[2] = {false, false};

    //  Purpose: bind staged textures for a mesh/vertex draw and
    //  clear their active flags afterwards (Dx9 ResetTextures called
    //  from RenderMeshBuffer/RenderVertexBuffer before drawing).
    // Fixed-function GL multiplies all enabled units. In particular, a
    // cloth texture on unit 1 must not tint or mask the next terrain draw.
    void BindStagedTextures()
    {
        static const bool viewer = std::getenv("TOD_VIEW_MAP") != nullptr;
        for (int stage = 1; stage >= 0; --stage)
        {
            glActiveTexture(GL_TEXTURE0 + stage);
            auto* ogl = s_stageActive[stage] ? static_cast<Texture_OGL*>(
                TextureObjectFor(s_stageTextures[stage])) : nullptr;
            s_stageActive[stage] = false;
            if (!ogl)
            {
                glDisable(GL_TEXTURE_2D);
                continue;
            }
            glEnable(GL_TEXTURE_2D);
            if (viewer)
                ogl->BindWorld(stage);
            else
                ogl->Bind(stage);
        }
    }

    using BonePalette = std::vector<DirectX::XMMATRIX>;

    // Skin an actor into draw-local storage so instances sharing a model
    // always start with the same unmodified vertices and texture coordinates.
    void SkinVertices(const VertexBuffer& vb, const SkinnedMeshBuffer& mesh,
                      const BonePalette& palette, std::vector<char>& vertices)
    {
        using namespace DirectX;
        const unsigned count = vb.m_InitialVerticiesCapacity;
        if (vb.m_Stride < 24 || mesh.m_SkinOffsets.size() != count + 1 || mesh.m_Influences.empty())
            return;

        vertices.assign(vb.m_BufferPtr, vb.m_BufferPtr + count * vb.m_Stride);
        for (unsigned v = 0; v < count; ++v)
        {
            char* dst = vertices.data() + v * vb.m_Stride;
            XMFLOAT3 src[2];
            std::memcpy(src, dst, sizeof(src));
            const auto p = XMLoadFloat3(src), n = XMLoadFloat3(src + 1);
            auto pos = XMVectorZero(), normal = XMVectorZero();
            float total = 0;
            for (unsigned j = mesh.m_SkinOffsets[v]; j < mesh.m_SkinOffsets[v+1]; ++j)
            {
                const auto& influence = mesh.m_Influences[j];
                if (static_cast<unsigned>(influence.bone) >= palette.size())
                    continue;
                const auto& m = palette[influence.bone];
                pos += XMVector3Transform(p, m) * influence.weight;
                normal += XMVector3TransformNormal(n, m) * influence.weight;
                total += influence.weight;
            }
            if (total > .99f)
            {
                XMStoreFloat3(src, pos / total);
                XMStoreFloat3(src + 1, XMVector3Normalize(normal));
                std::memcpy(dst, src, sizeof(src));
            }
        }
    }

    void DrawMeshBuffer(const MeshBuffer* meshBuffer, const SkinnedMeshBuffer* mesh = nullptr,
                        const BonePalette* palette = nullptr)
    {
        if (!meshBuffer || !g_GfxInternal_OGL)
            return;

        const VertexBuffer* vertexBuffer = meshBuffer->GetVertexBuffer();
        const IndexBuffer* indexBuffer = meshBuffer->GetIndexBuffer();
        if (!vertexBuffer || !indexBuffer || !vertexBuffer->m_BufferPtr || !indexBuffer->m_BufferPtr)
            return;

        std::vector<char> vertices;
        if (mesh && palette && !palette->empty())
            SkinVertices(*vertexBuffer, *mesh, *palette, vertices);
        BindStagedTextures();
        g_GfxInternal_OGL->DrawIndexedMesh(
            vertices.empty() ? vertexBuffer->m_BufferPtr : vertices.data(),
            static_cast<unsigned int>(vertexBuffer->m_Stride),
            static_cast<unsigned int>(vertexBuffer->m_FVF),
            reinterpret_cast<const unsigned short*>(indexBuffer->m_BufferPtr),
            indexBuffer->m_TotalIndicies,
            indexBuffer->m_PrimitiveTypeIndex);
    }

    void DrawVertexBuffer(const VertexBuffer* vertexBuffer, unsigned int startVertex,
                          unsigned int primitiveCount)
    {
        if (!vertexBuffer || !vertexBuffer->m_BufferPtr || !g_GfxInternal_OGL)
            return;

        // GfxInternal_Dx9::RenderVertexBuffer draws a triangle list.
        const unsigned int stride = static_cast<unsigned int>(vertexBuffer->m_Stride);
        const char* base = vertexBuffer->m_BufferPtr + startVertex * stride;
        BindStagedTextures();
        g_GfxInternal_OGL->DrawPrimitiveMesh(
            base, primitiveCount * 3u, stride,
            static_cast<unsigned int>(vertexBuffer->m_FVF), 1);
    }

    bool ExecuteRenderList(RenderList& list, int depth);
}

RenderLayer::RenderLayer(const Vector3f& bufferSize)
    : FrameResolution(bufferSize),
      FrameBufferPtr(nullptr),
      _f10(nullptr),
      _f14(1),
      ViewMatrix(DirectX::XMMatrixIdentity()),
      MatrixUnk(DirectX::XMMatrixIdentity()),
      _f98(0),
      MatrixUnk_1(DirectX::XMMatrixIdentity()),
      _fDC(0),
      ViewportResolution_1{0, 0},
      ViewportResolution_2{static_cast<unsigned int>(std::max(0.0f, bufferSize.x)),
                           static_cast<unsigned int>(std::max(0.0f, bufferSize.y))},
      ClearFlags(0),
      ClearColor(0.0f, 0.0f, 0.0f, 1.0f)
{
    ProjectionMatrixParams.Fov = 70.0f;
    ProjectionMatrixParams.XYRatio = 1.0f;
    ProjectionMatrixParams.NearClip = 1.0f;
    ProjectionMatrixParams.FarClip = 1000.0f;
}

GfxInternal::GfxInternal(const Vector2<unsigned int>& resolution,
                         unsigned int unused1, unsigned int unused2,
                         unsigned int fsaa, unsigned int buffersCount,
                         unsigned int unk1, const Vector3<float>* buffersDimens)
    : m_RenderBufferEmpty(false),
      m_CheckerboardTextures(),
      m_MeshBuffer(nullptr),
      m_Mesh(nullptr),
      m_RenderBufferTotal(buffersCount),
      field_20(static_cast<int>(unk1)),
      m_RenderLayers(nullptr),
      m_TimeDelta(0.0f),
      m_TimeStart(Timer::GetMilliseconds()),
      m_FramesRendered(0),
      field_34(0),
      field_35(1),
      m_Time_1(0.0f),
      m_SceneCallback(nullptr),
      m_FrameEndTime(static_cast<INT64>(__rdtsc()))
{
    const ScreenResolution renderSize = resolution.x && resolution.y ? resolution : ScreenResolution(800, 600);
    g_GfxInternal = this;
    g_GfxInternal_OGL = new GfxInternal_OGL(renderSize, unused1, unused2, fsaa, 0);

    //  Dx9 ctor order (GfxInternal.cpp:55): checkerboard fallbacks are
    //  created unconditionally -- LoadTexture and the texture
    //  placeholder path index m_CheckerboardTextures[0] directly.
    CreateCheckerboardTextures();

    if (buffersCount == 0)
        return;

    m_RenderLayers = std::allocator<RenderLayer>{}.allocate(buffersCount);
    for (unsigned int i = 0; i < buffersCount; ++i)
    {
        const Vector3f size = buffersDimens ? buffersDimens[i] : Vector3f(0.0f, 0.0f, 0.0f);
        ::new (static_cast<void*>(&m_RenderLayers[i])) RenderLayer(size);
        m_RenderLayers[i].ViewportResolution_2 = renderSize;
    }
}

GfxInternal::~GfxInternal()
{
    if (m_RenderLayers)
    {
        for (unsigned int i = 0; i < m_RenderBufferTotal; ++i)
            m_RenderLayers[i].~RenderLayer();
        std::allocator<RenderLayer>{}.deallocate(m_RenderLayers, m_RenderBufferTotal);
    }
    delete g_GfxInternal_OGL;
    if (g_GfxInternal == this)
        g_GfxInternal = nullptr;
}

void GfxInternal::Render(Surface*, const bool shouldRender, int first, int last)
{
    ++m_FramesRendered;
    if (!HasRenderer())
        return;

    g_GfxInternal_OGL->BeginScene();
    if (shouldRender && m_RenderBufferTotal != 0)
    {
        const int begin = first < 0 ? 0 : first;
        const int end = last < 0 ? static_cast<int>(m_RenderBufferTotal) - 1 : last;
        ExecuteRenderBuffer(begin, end, 0);
    }
    g_GfxInternal_OGL->Present();
    _41F950();
    m_TimeDelta = static_cast<float>(Timer::GetMilliseconds() - m_TimeStart) * 0.001f;
    m_TimeStart = Timer::GetMilliseconds();
}

void GfxInternal::CallSceneCallback()
{
    // The existing decompiled implementation does not call the callback.
}

void GfxInternal::SetClearColorForBufferIndex(const ColorRGB& color, int index)
{
    if (!m_RenderLayers || m_RenderBufferTotal == 0)
        return;
    if (index >= 0 && static_cast<unsigned int>(index) < m_RenderBufferTotal)
        m_RenderLayers[index].ClearColor = color;
    else if (index == -1)
        for (unsigned int i = 0; i < m_RenderBufferTotal; ++i)
            m_RenderLayers[i].ClearColor = color;
}

void GfxInternal::SetClearFlagsForBufferIndex(unsigned int flags, int index)
{
    if (!m_RenderLayers || m_RenderBufferTotal == 0)
        return;
    if (index >= 0 && static_cast<unsigned int>(index) < m_RenderBufferTotal)
        m_RenderLayers[index].ClearFlags = flags;
    else if (index == -1)
        for (unsigned int i = 0; i < m_RenderBufferTotal; ++i)
            m_RenderLayers[i].ClearFlags = flags;
}

void GfxInternal::SetRenderBufferIsEmpty(bool empty)
{
    m_RenderBufferEmpty = empty;
}

void GfxInternal::PrepareForNewLevel()
{
    _41F950();
}

void GfxInternal::DumpScreenShot(Surface*) const
{
    // Screenshot readback is not implemented by the Linux backend yet.
}

// Purpose: report the display-mode resolution used to scale
// screen-relative HUD sprites/text. Native returns the stable
// m_DisplayModeResolution; the mutable GL viewport changes per render
// layer and would scale HUD elements recorded at different times by
// different factors after a resolution change.
ScreenResolution& GfxInternal::GetScreenResolution(ScreenResolution& resolution) const
{
    resolution = HasRenderer() ? g_GfxInternal_OGL->m_DisplayModeResolution : EmptyResolution;
    return resolution;
}

bool GfxInternal::IsScreenResolutionAvailable(unsigned int width, unsigned int height) const
{
    return width > 0 && height > 0;
}

void GfxInternal::SetBufferRenderBufferPointerByIndex(unsigned int index, FrameBuffer* buffer)
{
    if (m_RenderLayers && index < m_RenderBufferTotal)
        m_RenderLayers[index].FrameBufferPtr = buffer;
}

void GfxInternal::_41F950()
{
    if (!m_RenderLayers)
        return;
    for (unsigned int i = 0; i < m_RenderBufferTotal; ++i)
    {
        FrameBuffer* buffer = m_RenderLayers[i]._f10;
        //  Port-side cycle cap (ExecuteRenderBuffer chainGuard
        //  precedent): a malformed fragment-tree double-submit
        //  can self-loop a layer list; never spin forever here.
        unsigned int chainGuard = 0;
        while (buffer && chainGuard < 100000)
        {
            buffer->m_Flags.m_FlagBits._5 = false;
            buffer = buffer->field_58;
            ++chainGuard;
        }
        m_RenderLayers[i]._f10 = nullptr;
    }
}

void GfxInternal::ExecuteRenderBuffer(int first, int last, int)
{
    if (!HasRenderer() || !m_RenderLayers || first > last)
        return;

    const int begin = std::max(0, first);
    const int end = std::min(last, static_cast<int>(m_RenderBufferTotal) - 1);
    for (int i = begin; i <= end; ++i)
    {
        RenderLayer& layer = m_RenderLayers[i];
        if (!layer._f10 && !layer.ClearFlags)
            continue;

        const auto& origin = layer.ViewportResolution_1;
        const auto& size = layer.ViewportResolution_2;
        if (size.x > 0 && size.y > 0)
            g_GfxInternal_OGL->SetViewport(origin.x, origin.y, size.x, size.y);
        if (layer.ClearFlags)
            g_GfxInternal_OGL->Clear(static_cast<unsigned char>(layer.ClearFlags), layer.ClearColor);

        g_GfxInternal_OGL->SetViewMatrix(layer.ViewMatrix);
        g_GfxInternal_OGL->SetProjection(layer.ProjectionMatrixParams.Fov,
                                         layer.ProjectionMatrixParams.XYRatio,
                                         layer.ProjectionMatrixParams.NearClip,
                                         layer.ProjectionMatrixParams.FarClip);

        //  Native @421530 replays the layer's own FrameBufferPtr lists
        //  (buffers 1 then 0) before its chain and buffer 2 after it.
        //  Scene::Render records the per-layer state there (enable
        //  alpha channel/test, blend mode, z-bias...); skipping it
        //  leaves GL state stale from earlier layers -- most visibly
        //  text drawing with blending left off by the movie/model
        //  buffers, which fills every glyph quad solid.
        if (layer.FrameBufferPtr)
        {
            layer.FrameBufferPtr->ExecuteRenderCommand(layer.FrameBufferPtr->m_RenderBuffer[1]);
            layer.FrameBufferPtr->ExecuteRenderCommand(layer.FrameBufferPtr->m_RenderBuffer[0]);
        }

        // GfxInternal::_41F8F0 links each new FrameBuffer in front of the
        // previous one (field_58). The fragment loader hands children to
        // the scene in the reverse of the native linked-list order, so the
        // native newest-first replay ends up drawing in submission order.
        // Collect the chain and replay it oldest-first (the same order the
        // 2D text plane needed to draw label shadows before their letters).
        //  The cycle cap matches _41F950's: mission layer chains run
        //  to ~950 buffers (measured), so a small cap silently
        //  dropped deep-chain buffers (including the player
        //  character) from presentation.
        std::vector<FrameBuffer*> buffers;
        unsigned int chainGuard = 0;
        for (FrameBuffer* buffer = layer._f10; buffer && chainGuard < 100000;
             buffer = buffer->field_58, ++chainGuard)
            buffers.push_back(buffer);
        //  The active movie buffer is submitted before the scene node walk
        //  (Scene::Render mirrors native order), so under this oldest-first
        //  replay it would sit underneath every layer-23 2D sprite (e.g. the
        //  intro scene's fullscreen Black.bmp BackGround) and the movie
        //  would be hidden. Native newest-first replay draws that earliest
        //  submission last; do the same explicitly.
        FrameBuffer* movieBuffer = (i == 23) ? MoviePlayer::GetRenderFrameBuffer() : nullptr;
        if (movieBuffer &&
            std::find(buffers.begin(), buffers.end(), movieBuffer) == buffers.end())
            movieBuffer = nullptr;
        while (!buffers.empty())
        {
            FrameBuffer* cur = buffers.back();
            buffers.pop_back();
            if (cur == movieBuffer)
                continue;
            cur->CmdCall();
        }
        if (movieBuffer)
            movieBuffer->CmdCall();

        if (layer.FrameBufferPtr)
            layer.FrameBufferPtr->ExecuteRenderCommand(layer.FrameBufferPtr->m_RenderBuffer[2]);
    }
}

namespace
{
    bool ExecuteRenderList(RenderList& list, int depth)
    {
        if (!g_GfxInternal_OGL || !list.m_ParamsArray || list.m_CurrentParamIndex == 0)
            return true;

        BonePalette palette;
        RenderCursor cursor{list.m_ParamsArray, 0};
        const unsigned int end = list.m_CurrentParamIndex;

        while (cursor.index < end)
        {
            const unsigned int commandIndex = cursor.index;
            const RenderList::RenderCommand command =
                static_cast<RenderList::RenderCommand>(cursor.Int());

            switch (command)
            {
            case RenderList::CMD_SETMODELMATRIX:
                g_GfxInternal_OGL->SetWorldMatrix(ReadModelMatrix(cursor));
                break;
            case RenderList::CMD_SETCURRENTTEXTURE:
                {
                    //  Dx9: SetTextureIndex(tex, texind) stages the
                    //  texture for the next ResetTextures consumer
                    //  (mesh/vertex draws bind it in DrawMeshBuffer).
                    const Texture* texture =
                        reinterpret_cast<const Texture*>(static_cast<intptr_t>(cursor.Int()));
                    const int stage = cursor.Int();
                    if (stage >= 0 && stage < 2)
                    {
                        s_stageTextures[stage] = texture;
                        s_stageActive[stage] = true;
                    }
                }
                break;
            case RenderList::CMD_SETTEXTURESCROLL:
                cursor.Skip(2);
                break;
            case RenderList::CMD_ENABLEENVIRONMENTMAP:
            case RenderList::CMD_SETENVIRONMENTMAPCOEF:
                cursor.Skip(1);
                break;
            case RenderList::CMD_RENDERTRIANGLE:
                {
                    const Vector3f top = cursor.Vec3();
                    const Vector3f bottomLeft = cursor.Vec3();
                    const Vector3f bottomRight = cursor.Vec3();
                    const ColorRGB color = cursor.Color();
                    g_GfxInternal_OGL->RenderTriangle(top, bottomLeft, bottomRight, color);
                }
                break;
            case RenderList::CMD_RENDERTRIANGLE_2:
                {
                    const Vector3f top = cursor.Vec3();
                    const Vector3f bottomLeft = cursor.Vec3();
                    const Vector3f bottomRight = cursor.Vec3();
                    cursor.Skip(12); // three per-vertex colours (unused)
                    g_GfxInternal_OGL->RenderTriangle(top, bottomLeft, bottomRight,
                                                      ColorRGB(1.0f, 1.0f, 1.0f, 1.0f));
                }
                break;
            case RenderList::CMD_RENDERQUAD:
                {
                    const Vector3f topLeft = cursor.Vec3();
                    const Vector3f bottomLeft = cursor.Vec3();
                    const Vector3f topRight = cursor.Vec3();
                    const Vector3f bottomRight = cursor.Vec3();
                    const ColorRGB color = cursor.Color();
                    g_GfxInternal_OGL->RenderQuad(topLeft, bottomLeft, topRight, bottomRight, color);
                }
                break;
            case RenderList::CMD_RENDERLINE:
                {
                    const Vector3f start = cursor.Vec3();
                    const Vector3f finish = cursor.Vec3();
                    const ColorRGB color = cursor.Color();
                    g_GfxInternal_OGL->RenderLine(start, finish, color);
                }
                break;
            case RenderList::CMD_RENDERLINE2D:
                {
                    const Vector2f start = cursor.Vec2();
                    const Vector2f finish = cursor.Vec2();
                    const ColorRGB color = cursor.Color();
                    g_GfxInternal_OGL->RenderLine2D(start, finish, color);
                }
                break;
            case RenderList::CMD_RENDERTRIANGLE2D:
                {
                    const Vector2f top = cursor.Vec2();
                    const Vector2f bottomLeft = cursor.Vec2();
                    const Vector2f bottomRight = cursor.Vec2();
                    const ColorRGB color = cursor.Color();
                    g_GfxInternal_OGL->RenderTriangle2D(top, bottomLeft, bottomRight, color);
                }
                break;
            case RenderList::CMD_RENDERQUAD2D:
                {
                    const Vector2f topLeft = cursor.Vec2();
                    const Vector2f bottomLeft = cursor.Vec2();
                    const Vector2f topRight = cursor.Vec2();
                    const Vector2f bottomRight = cursor.Vec2();
                    const ColorRGB color = cursor.Color();
                    g_GfxInternal_OGL->RenderQuad2D(topLeft, bottomLeft, topRight, bottomRight, color);
                }
                break;
            case RenderList::CMD_RENDERQUAD2D_2:
                cursor.Skip(24);
                break;
            case RenderList::CMD_RENDERTEXTUREDQUAD2D_1:
                {
                    // The progress bar submits an origin and size, with full UVs.
                    const auto* texture = reinterpret_cast<const Texture*>(static_cast<intptr_t>(cursor.Int()));
                    const Vector2f origin = cursor.Vec2();
                    const Vector2f size = cursor.Vec2();
                    const ColorRGB color = cursor.Color();
                    g_GfxInternal_OGL->RenderTexturedQuad2D(
                        TextureObjectFor(texture), origin, Vector2f(origin.x, origin.y + size.y),
                        Vector2f(origin.x + size.x, origin.y), Vector2f(origin.x + size.x, origin.y + size.y),
                        Vector2f(0, 0), Vector2f(0, 1), Vector2f(1, 0), Vector2f(1, 1), color);
                }
                break;
            case RenderList::CMD_RENDERTEXTUREDQUAD2D_2:
                cursor.Skip(13);
                break;
            case RenderList::CMD_RENDERTEXTUREDQUAD2D_4:
                {
                    const Texture* texture =
                        reinterpret_cast<const Texture*>(static_cast<intptr_t>(cursor.Int()));
                    const Vector2f tl = cursor.Vec2();
                    const Vector2f bl = cursor.Vec2();
                    const Vector2f tr = cursor.Vec2();
                    const Vector2f br = cursor.Vec2();
                    const Vector2f textl = cursor.Vec2();
                    const Vector2f texbl = cursor.Vec2();
                    const Vector2f textr = cursor.Vec2();
                    const Vector2f texbr = cursor.Vec2();
                    const ColorRGB colorTl = cursor.Color();
                    const ColorRGB colorBl = cursor.Color();
                    const ColorRGB colorTr = cursor.Color();
                    const ColorRGB colorBr = cursor.Color();
                    if (g_GfxInternal_OGL)
                        //  Sprite::Render2D stores the four corner colours as
                        //  c2,c3,c4,c1 and the native renderer applies them to
                        //  TL,BL,BR,TR; swap the last two for the TL/BL/TR/BR
                        //  OGL quad routine.
                        g_GfxInternal_OGL->RenderTexturedQuad2D4(
                            TextureObjectFor(texture),
                            tl, bl, tr, br, textl, texbl, textr, texbr,
                            colorTl, colorBl, colorBr, colorTr);
                }
                break;
            case RenderList::CMD_RENDERTEXTUREDQUAD2D_3:
                {
                    const Texture* texture =
                        reinterpret_cast<const Texture*>(static_cast<intptr_t>(cursor.Int()));
                    const Vector2f tl = cursor.Vec2();
                    const Vector2f bl = cursor.Vec2();
                    const Vector2f tr = cursor.Vec2();
                    const Vector2f br = cursor.Vec2();
                    const Vector2f textl = cursor.Vec2();
                    const Vector2f texbl = cursor.Vec2();
                    const Vector2f textr = cursor.Vec2();
                    const Vector2f texbr = cursor.Vec2();
                    const ColorRGB color = cursor.Color();
                    g_GfxInternal_OGL->RenderTexturedQuad2D(
                        TextureObjectFor(texture),
                        tl, bl, tr, br, textl, texbl, textr, texbr, color);
                }
                break;
            case RenderList::CMD_RENDERTEXTUREDQUAD_1:
                {
                    const Texture* texture =
                        reinterpret_cast<const Texture*>(static_cast<intptr_t>(cursor.Int()));
                    const Vector3f tl = cursor.Vec3();
                    const Vector3f bl = cursor.Vec3();
                    const Vector3f tr = cursor.Vec3();
                    const Vector3f br = cursor.Vec3();
                    const ColorRGB color = cursor.Color();
                    //  Dx9 RenderTexturedQuad_1 delegates to _3 with
                    //  full-texture UVs from resolution/surface ratios.
                    const float ratioX = texture && texture->m_SurfaceSize.x != 0
                        ? static_cast<float>(texture->m_Resolution.x) / static_cast<float>(texture->m_SurfaceSize.x) : 1.0f;
                    const float ratioY = texture && texture->m_SurfaceSize.y != 0
                        ? static_cast<float>(texture->m_Resolution.y) / static_cast<float>(texture->m_SurfaceSize.y) : 1.0f;
                    g_GfxInternal_OGL->RenderTexturedQuad3D(
                        TextureObjectFor(texture), tl, bl, tr, br,
                        Vector2f(0.0f, ratioY), Vector2f(ratioX, ratioY),
                        Vector2f(ratioX, 0.0f), Vector2f(0.0f, 0.0f),
                        color, color, color, color);
                }
                break;
            case RenderList::CMD_RENDERTEXTUREDQUAD_2:
                {
                    const Texture* texture =
                        reinterpret_cast<const Texture*>(static_cast<intptr_t>(cursor.Int()));
                    const Vector3f tl = cursor.Vec3();
                    const Vector3f bl = cursor.Vec3();
                    const Vector3f tr = cursor.Vec3();
                    const Vector3f br = cursor.Vec3();
                    const Vector2f textl = cursor.Vec2();
                    const Vector2f texbl = cursor.Vec2();
                    const Vector2f textr = cursor.Vec2();
                    const Vector2f texbr = cursor.Vec2();
                    const ColorRGB color = cursor.Color();
                    g_GfxInternal_OGL->RenderTexturedQuad3D(
                        TextureObjectFor(texture), tl, bl, tr, br,
                        textl, texbl, textr, texbr, color, color, color, color);
                }
                break;
            case RenderList::CMD_RENDERTEXTUREDQUAD_3:
                {
                    const Texture* texture =
                        reinterpret_cast<const Texture*>(static_cast<intptr_t>(cursor.Int()));
                    const Vector3f tl = cursor.Vec3();
                    const Vector3f bl = cursor.Vec3();
                    const Vector3f tr = cursor.Vec3();
                    const Vector3f br = cursor.Vec3();
                    const Vector2f textl = cursor.Vec2();
                    const Vector2f texbl = cursor.Vec2();
                    const Vector2f textr = cursor.Vec2();
                    const Vector2f texbr = cursor.Vec2();
                    const ColorRGB colorTl = cursor.Color();
                    const ColorRGB colorBl = cursor.Color();
                    const ColorRGB colorTr = cursor.Color();
                    const ColorRGB colorBr = cursor.Color();
                    g_GfxInternal_OGL->RenderTexturedQuad3D(
                        TextureObjectFor(texture), tl, bl, tr, br,
                        textl, texbl, textr, texbr, colorTl, colorBl, colorTr, colorBr);
                }
                break;
            case RenderList::CMD_RENDERFULLSCREENTEXTURE:
                {
                    //  Dx9 RenderFullscreenTexture (@45D940): a
                    //  display-width quad (4:3 height unless widescreen)
                    //  centred on the display, drawn with
                    //  RenderTexturedQuad2D_1 semantics (full-texture
                    //  UVs scaled by resolution/surface ratios). The
                    //  port's top.x formula centres only vertically
                    //  (disp.x - size.x*0.5); the centred origin used
                    //  here matches the evident intent and the
                    //  top.y formula as written.
                    const Texture* texture =
                        reinterpret_cast<const Texture*>(static_cast<intptr_t>(cursor.Int()));
                    if (g_GfxInternal_OGL)
                    {
                        const ScreenResolution disp = g_GfxInternal_OGL->m_ViewportResolution;
                        const float sizeX = static_cast<float>(disp.x) * 0.00125f * 800.0f;
                        const float sizeY = GfxInternal::WideScreen
                            ? static_cast<float>(disp.y) * 0.0022222223f * 600.0f
                            : static_cast<float>(disp.x) * 0.00125f * 600.0f;
                        const float originX = (static_cast<float>(disp.x) - sizeX) * 0.5f;
                        const float originY = (static_cast<float>(disp.y) - sizeY) * 0.5f;
                        const float ratioX = texture && texture->m_SurfaceSize.x != 0
                            ? static_cast<float>(texture->m_Resolution.x) / static_cast<float>(texture->m_SurfaceSize.x) : 1.0f;
                        const float ratioY = texture && texture->m_SurfaceSize.y != 0
                            ? static_cast<float>(texture->m_Resolution.y) / static_cast<float>(texture->m_SurfaceSize.y) : 1.0f;
                        g_GfxInternal_OGL->RenderTexturedQuad2D(
                            TextureObjectFor(texture),
                            Vector2f(originX, originY),
                            Vector2f(originX, originY + sizeY),
                            Vector2f(originX + sizeX, originY),
                            Vector2f(originX + sizeX, originY + sizeY),
                            Vector2f(0.0f, 0.0f), Vector2f(0.0f, ratioY),
                            Vector2f(ratioX, 0.0f), Vector2f(ratioX, ratioY),
                            ColorRGB(1.0f, 1.0f, 1.0f, 1.0f));
                    }
                }
                break;
            case RenderList::CMD_RENDERVERTEXBUFFER:
                {
                    const VertexBuffer* vertexBuffer =
                        reinterpret_cast<const VertexBuffer*>(static_cast<intptr_t>(cursor.Int()));
                    const unsigned int startVertex = cursor.UInt();
                    const unsigned int primitiveCount = cursor.UInt();
                    DrawVertexBuffer(vertexBuffer, startVertex, primitiveCount);
                }
                break;
            case RenderList::CMD_RENDERMESHBUFFER:
                {
                    const MeshBuffer* meshBuffer =
                        reinterpret_cast<const MeshBuffer*>(static_cast<intptr_t>(cursor.Int()));
                    DrawMeshBuffer(meshBuffer);
                }
                break;
            case RenderList::CMD_RENDERMESHCOLORBUFFER:
                cursor.Skip(1);
                break;
            case RenderList::CMD_STARTCHARACTERRENDER:
            case RenderList::CMD_ENDCHARACTERRENDER:
                palette.clear();
                break;
            case RenderList::CMD_RENDERSKINNEDMESHBUFFER:
                {
                    const SkinnedMeshBuffer* skinned =
                        reinterpret_cast<const SkinnedMeshBuffer*>(static_cast<intptr_t>(cursor.Int()));
                    if (skinned)
                        DrawMeshBuffer(skinned->m_MeshBuffer, skinned, &palette);
                }
                break;
            case RenderList::CMD_SETBONEMATRIX:
                {
                    const unsigned bone = cursor.UInt();
                    const auto matrix = ReadModelMatrix(cursor);
                    if (bone < 256)
                    {
                        if (palette.size() <= bone)
                            palette.resize(bone + 1, DirectX::XMMatrixIdentity());
                        palette[bone] = matrix;
                    }
                }
                break;
            case RenderList::CMD_BEGINTEXT:
                {
                    cursor.UInt(); // text length (unused by the OGL backend)
                    const Texture* texture =
                        reinterpret_cast<const Texture*>(static_cast<intptr_t>(cursor.Int()));
                    const ColorRGB color = cursor.Color();
                    if (g_GfxInternal_OGL)
                        g_GfxInternal_OGL->BeginText(TextureObjectFor(texture), color);
                }
                break;
            case RenderList::CMD_RENDERTEXT:
                {
                    const Vector2f topLeft = cursor.Vec2();
                    const Vector2f bottomRight = cursor.Vec2();
                    const Vector2f texTopLeft = cursor.Vec2();
                    const Vector2f texBottomRight = cursor.Vec2();
                    const bool usingColor = cursor.Bool();
                    if (g_GfxInternal_OGL)
                        g_GfxInternal_OGL->RenderText(topLeft, bottomRight, texTopLeft, texBottomRight, usingColor);
                }
                break;
            case RenderList::CMD_RENDERTEXT2:
                {
                    const Vector2f pos0 = cursor.Vec2();
                    const Vector2f pos1 = cursor.Vec2();
                    const Vector2f pos2 = cursor.Vec2();
                    const Vector2f pos3 = cursor.Vec2();
                    const Vector2f uv0 = cursor.Vec2();
                    const Vector2f uv1 = cursor.Vec2();
                    const Vector2f uv2 = cursor.Vec2();
                    const Vector2f uv3 = cursor.Vec2();
                    const bool usingColor = cursor.Bool();
                    if (g_GfxInternal_OGL)
                        g_GfxInternal_OGL->RenderText2(pos0, pos1, pos2, pos3, uv0, uv1, uv2, uv3, usingColor);
                }
                break;
            case RenderList::CMD_ENDTEXT:
                if (g_GfxInternal_OGL)
                    g_GfxInternal_OGL->EndText();
                break;
            case RenderList::CMD_BEGINSHADOW:
                {
                    const Texture* texture =
                        reinterpret_cast<const Texture*>(static_cast<intptr_t>(cursor.Int()));
                    if (g_GfxInternal_OGL)
                        g_GfxInternal_OGL->BeginShadow(TextureObjectFor(texture));
                }
                break;
            case RenderList::CMD_RENDERSHADOW:
                {
                    const Vector3f top = cursor.Vec3();
                    const Vector3f bottomLeft = cursor.Vec3();
                    const Vector3f bottomRight = cursor.Vec3();
                    const Vector2f texTop = cursor.Vec2();
                    const Vector2f texBottomLeft = cursor.Vec2();
                    const Vector2f texBottomRight = cursor.Vec2();
                    const float alphaTop = cursor.Float();
                    const float alphaBottomLeft = cursor.Float();
                    const float alphaBottomRight = cursor.Float();
                    if (g_GfxInternal_OGL)
                        g_GfxInternal_OGL->RenderShadow(top, bottomLeft, bottomRight,
                                                        texTop, texBottomLeft, texBottomRight,
                                                        alphaTop, alphaBottomLeft, alphaBottomRight);
                }
                break;
            case RenderList::CMD_ENDSHADOW:
                if (g_GfxInternal_OGL)
                    g_GfxInternal_OGL->EndShadow();
                break;
            case RenderList::CMD_CALL:
                {
                    FrameBuffer* buffer =
                        reinterpret_cast<FrameBuffer*>(static_cast<intptr_t>(cursor.Int()));
                    if (buffer && depth < 8)
                        buffer->CmdCall();
                }
                break;
            case RenderList::CMD_DRAWBRIGHTNESS:
                if (g_GfxInternal_OGL)
                    g_GfxInternal_OGL->DrawBrightness(cursor.Float());
                break;
            case RenderList::CMD_DRAWSATURATION:
                if (g_GfxInternal_OGL)
                    g_GfxInternal_OGL->DrawSaturation(cursor.Float());
                break;
            case RenderList::CMD_DRAWVIGNETTE:
                {
                    // SubmitDrawVignetteCommand pushes intensity, colour,
                    // shape, size (no texture), so the quad falls back to a
                    // solid tint on the Linux backend.
                    const float intensity = cursor.Float();
                    const Vector3f color = cursor.Vec3();
                    const float shape = cursor.Float();
                    const float size = cursor.Float();
                    if (g_GfxInternal_OGL)
                        g_GfxInternal_OGL->DrawVignette(nullptr, color, intensity, shape, size);
                }
                break;
            case RenderList::CMD_ENABLELIGHTING:
                g_GfxInternal_OGL->EnableLighting(cursor.Bool());
                break;
            case RenderList::CMD_ENABLELIGHT:
                cursor.Skip(2);
                break;
            case RenderList::CMD_ENABLEZWRITE:
                g_GfxInternal_OGL->EnableZWrite(cursor.Bool());
                break;
            case RenderList::CMD_ENABLEZTEST:
                g_GfxInternal_OGL->EnableZTest(cursor.Bool());
                break;
            case RenderList::CMD_ENABLEFOG:
                g_GfxInternal_OGL->EnableFog(cursor.Bool());
                break;
            case RenderList::CMD_SETFOGPROPERTIES:
                {
                    const unsigned int mode = cursor.UInt();
                    const ColorRGB color = cursor.Color();
                    const float start = cursor.Float();
                    const float finish = cursor.Float();
                    g_GfxInternal_OGL->SetFogProperties(mode, color, start, finish, 0.0f);
                }
                break;
            case RenderList::CMD_SETFILTERMODE:
                g_GfxInternal_OGL->SetFilterMode(cursor.UInt());
                break;
            case RenderList::CMD_SETCULLMODE:
                g_GfxInternal_OGL->SetCullMode(cursor.UInt());
                break;
            case RenderList::CMD_SETZBIAS:
                g_GfxInternal_OGL->SetZBias(cursor.UInt());
                break;
            case RenderList::CMD_SETBLENDMODE:
                g_GfxInternal_OGL->SetBlendMode(cursor.UInt());
                break;
            case RenderList::CMD_SETOPACITY:
                // Dx9: SetEnvironmentMapOpacity (@44DF90). Alpha multiplier
                // for text and quads; script opacity animations (e.g. the
                // title screen's pulsing "press enter") drive it.
                if (g_GfxInternal_OGL)
                    g_GfxInternal_OGL->SetEnvironmentMapOpacity(cursor.Float());
                else
                    cursor.Skip(1);
                break;
            case RenderList::CMD_SETVIEWPORT:
                {
                    const int x = cursor.Int();
                    const int y = cursor.Int();
                    const int width = cursor.Int();
                    const int height = cursor.Int();
                    g_GfxInternal_OGL->SetViewport(x, y, width, height);
                }
                break;
            case RenderList::CMD_SETPROJECTION:
                {
                    const float fov = cursor.Float();
                    const float aspect = cursor.Float();
                    const float nearPlane = cursor.Float();
                    const float farPlane = cursor.Float();
                    g_GfxInternal_OGL->SetProjection(fov, aspect, nearPlane, farPlane);
                }
                break;
            case RenderList::CMD_SETMIPMAPBIAS:
                g_GfxInternal_OGL->SetMipMapBias(cursor.Float());
                break;
            case RenderList::CMD_ENABLEMIPMAPPING:
                g_GfxInternal_OGL->SetMipMapping(cursor.Bool());
                break;
            case RenderList::CMD_SETTEXTUREADDRESSMODE:
                cursor.Skip(2);
                break;
            case RenderList::CMD_SETRENDERTARGET:
                {
                    const Texture* texture =
                        reinterpret_cast<const Texture*>(static_cast<intptr_t>(cursor.Int()));
                    if (g_GfxInternal_OGL)
                    {
                        if (texture)
                        {
                            unsigned int width = texture->m_SurfaceSize.x;
                            unsigned int height = texture->m_SurfaceSize.y;
                            if (!width)
                                width = texture->m_Resolution.x;
                            if (!height)
                                height = texture->m_Resolution.y;
                            //  Key by the engine Texture object itself: its
                            //  m_Texture (Texture_OGL*) may not exist yet.
                            g_GfxInternal_OGL->SetRenderTarget(const_cast<Texture*>(texture), width, height);
                        }
                        else
                        {
                            g_GfxInternal_OGL->SetRenderTarget(
                                nullptr, g_GfxInternal_OGL->m_ViewportResolution.x,
                                g_GfxInternal_OGL->m_ViewportResolution.y);
                        }
                    }
                }
                break;
            case RenderList::CMD_PUSH_RENDERTARGET:
                if (g_GfxInternal_OGL)
                    g_GfxInternal_OGL->PushRenderTarget();
                break;
            case RenderList::CMD_POP_RENDERTARGET:
                if (g_GfxInternal_OGL)
                    g_GfxInternal_OGL->PopRenderTarget();
                break;
            case RenderList::CMD_ENABLEALPHACHANNEL:
                g_GfxInternal_OGL->EnableAlphaChannel(cursor.Bool());
                break;
            case RenderList::CMD_SETALPHATESTTHRESHHOLD:
                g_GfxInternal_OGL->SetAlphaTestThreshold(cursor.Float());
                break;
            case RenderList::CMD_ENABLEALPHATEST:
                g_GfxInternal_OGL->EnableAlphaTest(cursor.Bool());
                break;
            //  Particle/axis-align family (native Dx9 handlers in
            //  FrameBuffer.cpp): the OGL backend has no particle
            //  mesh builder yet, so state-setting commands consume
            //  their params and only the mip-mapping toggles take
            //  effect. Without these the executor stopped the list
            //  at CMD_SETAXISALIGN (command 62, index 4) every frame
            //  after the mission scene loaded, leaving a black frame.
            case RenderList::CMD_SETAXISALIGN:
                g_GfxInternal_OGL->SetAxisAlign(cursor.Int());
                break;
            case RenderList::CMD_SETPARTICLE:
                cursor.Skip(1);
                g_GfxInternal_OGL->SetMipMapping(false);
                break;
            case RenderList::CMD_BEGINPARTICLESYSTEM:
                g_GfxInternal_OGL->SetMipMapping(true);
                break;
            case RenderList::CMD_ENDPARTICLESYSTEM:
                cursor.Skip(1);
                break;
            case RenderList::CMD_SETPARTICLESIZE:
                cursor.Skip(1);
                break;
            case RenderList::CMD_SETPARTICLEORIENT:
                cursor.Skip(4);
                break;
            case RenderList::CMD_RENDERPARTICLE:
                cursor.Skip(3);
                break;
            case RenderList::CMD_SETPARTICLEALIGN:
                cursor.Skip(1);
                break;
            case RenderList::CMD_SETPARTICLECOLOR:
                cursor.Skip(1);
                break;
            default:
                std::fprintf(stderr,
                             "[GfxInternal] unsupported render command %u at index %u; stopping list\n",
                             static_cast<unsigned int>(command), commandIndex);
                return false;
            }
        }

        return true;
    }
}

void FrameBuffer::CmdCall()
{
    m_Flags.m_FlagBits._5 = 0;

    //  Native buffers bracket their command list with pushed/popped render
    //  state (PropagateRenderListPushCmd/PopCmd fill buffers 1 and 2), so a
    //  SETOPACITY inside one buffer does not leak into buffers executed
    //  afterwards. The port does not propagate those lists; scope the
    //  environment-map opacity here to keep the same effect (otherwise the
    //  title screen's pulsing "press enter" opacity dims the menu artwork).
    const float savedOpacity = g_GfxInternal_OGL ? g_GfxInternal_OGL->GetEnvironmentMapOpacity() : 1.0f;

    ExecuteRenderCommand(m_RenderBuffer[1]);
    ExecuteRenderCommand(m_RenderBuffer[0]);
    ExecuteRenderCommand(m_RenderBuffer[2]);

    if (g_GfxInternal_OGL)
        g_GfxInternal_OGL->SetEnvironmentMapOpacity(savedOpacity);
}

void FrameBuffer::ExecuteRenderCommand(RenderList& buf) const
{
    ExecuteRenderList(buf, 0);
}

FrameBuffer* GfxInternal::_41F8F0(FrameBuffer* buffer, unsigned int index)
{
    if (!m_RenderLayers || index >= m_RenderBufferTotal)
        return nullptr;
    FrameBuffer* previous = m_RenderLayers[index]._f10;
    m_RenderLayers[index]._f10 = buffer;
    return previous;
}

//  Purpose: build the two 64x64 checkerboard fallback textures
//  (black/white and pink/yellow) registered in
//  m_CheckerboardTextures[0..1]. Mirrors the Dx9 body
//  (GfxInternal.cpp:384-412, @4210E0); called from the ctor so the
//  unguarded [0] accesses in LoadScreenInfo::LoadTexture and
//  TextureAsset::SetResourcePlaceholder stay valid on Linux.
void GfxInternal::CreateCheckerboardTextures()
{
    if (m_CheckerboardTextures.size() < 2)
        m_CheckerboardTextures.reserve(2);

    m_CheckerboardTextures.clear();

    //  NOTE: black & white checkerboard texture.
    Surface* bwtexsurf = new Surface(64, 64);

    for (unsigned int x = 0; x < 64; ++x)
        for (unsigned int y = 0; y < 64; ++y)
            bwtexsurf->SetPixelColor(x, y, !(x % 16) || !(y % 16) ? BuiltinType::ColorWhite : BuiltinType::ColorBlack);

    MutableTextureBuffer* bwtexsurfmut = new MutableTextureBuffer(bwtexsurf);
    m_CheckerboardTextures.push_back(new Texture(bwtexsurfmut));
    delete bwtexsurfmut;

    //  NOTE: pink & yellow checkerboard texture.
    Surface* pytexsurf = new Surface(64, 64);

    for (unsigned int x = 0; x < 64; ++x)
        for (unsigned int y = 0; y < 64; ++y)
            pytexsurf->SetPixelColor(x, y, (x % 16 < 8) || (y % 16 < 8) ? BuiltinType::ColorPink : BuiltinType::ColorYellow);

    MutableTextureBuffer* pytexsurfmut = new MutableTextureBuffer(pytexsurf);
    m_CheckerboardTextures.push_back(new Texture(pytexsurfmut));
    delete pytexsurfmut;

    //  Linux: give both fallbacks drawable CPU bits (ARGB surface ->
    //  RGBA8) and sizes, so the executor's TextureObjectFor can upload
    //  them when a load-screen texture falls back to a checkerboard.
    for (Texture* tex : m_CheckerboardTextures)
    {
        Surface* surf = tex->m_Mutable ? tex->m_Mutable->GetSurfaceByIndex(0) : nullptr;
        if (!surf || !surf->m_SurfacePixels)
            continue;
        const unsigned int w = surf->m_ImageWidth ? surf->m_ImageWidth : 64;
        const unsigned int h = surf->m_ImageHeight ? surf->m_ImageHeight : 64;
        auto* rgba = new unsigned char[static_cast<size_t>(w) * h * 4];
        const unsigned char* pixels =
            reinterpret_cast<const unsigned char*>(surf->m_SurfacePixels);
        for (unsigned int i = 0; i < w * h; ++i)
        {
            const unsigned char* argb = pixels + static_cast<size_t>(i) * 4;
            unsigned char* out = rgba + static_cast<size_t>(i) * 4;
            out[0] = argb[1];
            out[1] = argb[2];
            out[2] = argb[3];
            out[3] = argb[0];
        }
        tex->m_TextureSurfaceBits = reinterpret_cast<char*>(rgba);
        tex->m_SurfaceSize = ScreenResolution{static_cast<int>(w), static_cast<int>(h)};
        tex->m_Resolution = ScreenResolution{static_cast<int>(w), static_cast<int>(h)};
    }
}

void GfxInternal::GetRenderLayerViewMatrix(DirectX::XMMATRIX& matrix, unsigned int index) const
{
    matrix = m_RenderLayers && index < m_RenderBufferTotal
        ? m_RenderLayers[index].ViewMatrix
        : DirectX::XMMatrixIdentity();
}

void GfxInternal::_420390()
{
    // The original hidden mesh uses the D3D9 MeshBuffer path.
}

void GfxInternal::GetBackBufferResolution(ScreenResolution& resolution, unsigned int index) const
{
    if (m_RenderLayers && index < m_RenderBufferTotal)
        resolution = m_RenderLayers[index].ViewportResolution_1;
    else
        resolution = GetScreenResolution(resolution);
}

const ScreenResolution& GfxInternal::GetViewportResolution() const
{
    return HasRenderer() ? g_GfxInternal_OGL->m_ViewportResolution : EmptyResolution;
}

void GfxInternal::SetBufferProjectionMatrixParams(float fov, float ratio, float nearClip,
                                                  float farClip, int32_t index)
{
    if (!m_RenderLayers)
        return;
    const auto set = [&](RenderLayer& layer)
    {
        layer.ProjectionMatrixParamsVector = Vector4f(fov, ratio, nearClip, farClip);
    };
    if (index == -1)
        for (unsigned int i = 0; i < m_RenderBufferTotal; ++i)
            set(m_RenderLayers[i]);
    else if (index >= 0 && static_cast<unsigned int>(index) < m_RenderBufferTotal)
        set(m_RenderLayers[index]);
}

void GfxInternal::SetBufferViewMatrixByIndex(const DirectX::XMMATRIX& matrix, int32_t index)
{
    if (!m_RenderLayers)
        return;
    if (index == -1)
        for (unsigned int i = 0; i < m_RenderBufferTotal; ++i)
            m_RenderLayers[i].ViewMatrix = matrix;
    else if (index >= 0 && static_cast<unsigned int>(index) < m_RenderBufferTotal)
        m_RenderLayers[index].ViewMatrix = matrix;
}

void GfxInternal::SetGameCameraMatrix(CameraMatrix*)
{
    // OGL camera-matrix application is part of the scene renderer follow-up.
}

AssetManager::RegionCode GfxInternal::GetRegion()
{
    return AssetManager::REGION_EUROPE;
}

bool GfxInternal::IsWideScreen()
{
    return WideScreen;
}

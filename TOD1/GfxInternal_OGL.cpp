#include "GfxInternal_OGL.h"

#ifdef PLATFORM_LINUX
#include <GL/gl.h>
#include <cmath>
#include <algorithm>
#include <cstring>
#include "../platform/linux/MapViewerHud.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "Texture_OGL.h"
#include "VirtualHud.h"
#include "LoadScreenInfo.h"

GfxInternal_OGL* g_GfxInternal_OGL = nullptr;

namespace
{
    // Framebuffer-object entry points resolved at runtime (core names with
    // EXT fallback): the SDL compat context does not guarantee the symbols
    // are declared in the system gl.h.
    struct FboEntryPoints
    {
        using GenFn = void (*)(GLsizei, GLuint*);
        using BindFn = void (*)(GLenum, GLuint);
        using DeleteFn = void (*)(GLsizei, const GLuint*);
        using CheckFn = GLenum (*)(GLenum);
        using AttachFn = void (*)(GLenum, GLenum, GLenum, GLuint);
        using TexAttachFn = void (*)(GLenum, GLenum, GLenum, GLuint, GLint);
        using RenderbufferStorageFn = void (*)(GLenum, GLenum, GLsizei, GLsizei);

        GenFn genFramebuffers = nullptr;
        GenFn genRenderbuffers = nullptr;
        BindFn bindFramebuffer = nullptr;
        BindFn bindRenderbuffer = nullptr;
        DeleteFn deleteFramebuffers = nullptr;
        DeleteFn deleteRenderbuffers = nullptr;
        CheckFn checkFramebufferStatus = nullptr;
        TexAttachFn framebufferTexture2D = nullptr;
        AttachFn framebufferRenderbuffer = nullptr;
        RenderbufferStorageFn renderbufferStorage = nullptr;
        bool resolved = false;
        bool available = false;

        template <typename Fn>
        Fn Resolve(const char* core, const char* ext) const
        {
            void* fn = (void*)SDL_GL_GetProcAddress(core);
            if (!fn)
                fn = (void*)SDL_GL_GetProcAddress(ext);
            return reinterpret_cast<Fn>(fn);
        }

        void ResolveAll()
        {
            if (resolved)
                return;
            resolved = true;
            genFramebuffers = Resolve<GenFn>("glGenFramebuffers", "glGenFramebuffersEXT");
            genRenderbuffers = Resolve<GenFn>("glGenRenderbuffers", "glGenRenderbuffersEXT");
            bindFramebuffer = Resolve<BindFn>("glBindFramebuffer", "glBindFramebufferEXT");
            bindRenderbuffer = Resolve<BindFn>("glBindRenderbuffer", "glBindRenderbufferEXT");
            deleteFramebuffers = Resolve<DeleteFn>("glDeleteFramebuffers", "glDeleteFramebuffersEXT");
            deleteRenderbuffers = Resolve<DeleteFn>("glDeleteRenderbuffers", "glDeleteRenderbuffersEXT");
            checkFramebufferStatus = Resolve<CheckFn>("glCheckFramebufferStatus", "glCheckFramebufferStatusEXT");
            framebufferTexture2D = Resolve<TexAttachFn>("glFramebufferTexture2D", "glFramebufferTexture2DEXT");
            framebufferRenderbuffer = Resolve<AttachFn>("glFramebufferRenderbuffer", "glFramebufferRenderbufferEXT");
            renderbufferStorage = Resolve<RenderbufferStorageFn>("glRenderbufferStorage", "glRenderbufferStorageEXT");
            available = genFramebuffers && bindFramebuffer && framebufferTexture2D &&
                        framebufferRenderbuffer && renderbufferStorage && checkFramebufferStatus;
        }
    };

    FboEntryPoints& GetFboEntryPoints()
    {
        static FboEntryPoints entryPoints;
        return entryPoints;
    }
} // namespace

static SDL_Window* platformWindow = nullptr;
static SDL_GLContext platformContext = nullptr;

namespace
{
    constexpr unsigned int kFvfXyz     = 0x002u;
    constexpr unsigned int kFvfXyzRhw  = 0x004u;
    constexpr unsigned int kFvfNormal  = 0x010u;
    constexpr unsigned int kFvfDiffuse = 0x040u;
    constexpr unsigned int kFvfTex1    = 0x100u;
    constexpr unsigned int kFvfTex2    = 0x200u;

    // D3D9 draws 2D primitives with pre-transformed (XYZRHW) vertices: pixel
    // coordinates, origin top-left. Swap the engine's perspective projection
    // for a matching ortho while a 2D primitive is emitted.
    struct PixelSpaceOrtho
    {
        GLint viewport[4] = {};

        PixelSpaceOrtho()
        {
            // Pre-transformed HUD vertices use their own diffuse colors.
            glPushAttrib(GL_LIGHTING_BIT | GL_FOG_BIT);
            glDisable(GL_LIGHTING);
            glDisable(GL_FOG);
            glGetIntegerv(GL_VIEWPORT, viewport);
            glMatrixMode(GL_PROJECTION);
            glPushMatrix();
            glLoadIdentity();
            glOrtho(0.0, (double)viewport[2], (double)viewport[3], 0.0, -1.0, 1.0);
            glMatrixMode(GL_MODELVIEW);
            glPushMatrix();
            glLoadIdentity();
        }

        ~PixelSpaceOrtho()
        {
            glPopAttrib();
            glMatrixMode(GL_PROJECTION);
            glPopMatrix();
            glMatrixMode(GL_MODELVIEW);
            glPopMatrix();
        }
    };

    // Draw a small screen-space camera readout without relying on the game's
    // menu fonts, which are unavailable in some standalone map sections.
    void DrawMapViewerHud()
    {
        using namespace MapViewerHud;
        const float heading = std::fmod(DirectX::XMConvertToDegrees(yaw), 360.f);
        const int degrees = (int(std::round(heading)) + 360) % 360;
        const char* axes[] = {"+Z", "+Z+X", "+X", "-Z+X", "-Z", "-Z-X", "-X", "+Z-X"};
        char position[96], facing[96];
        std::snprintf(position, sizeof(position), "X %.2f  Y %.2f  Z %.2f", x, y, z);
        std::snprintf(facing, sizeof(facing), "YAW %03d* %-4s  PITCH %+d*", degrees,
                      axes[((degrees + 22) / 45) % 8], int(std::round(-DirectX::XMConvertToDegrees(pitch))));

        PixelSpaceOrtho ortho;
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_ALPHA_TEST);
        glDisable(GL_CULL_FACE);
        glDisable(GL_SCISSOR_TEST);
        for (int stage = 0; stage < 2; ++stage)
        {
            glActiveTexture(GL_TEXTURE0 + stage);
            glDisable(GL_TEXTURE_2D);
        }
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        const int width = 20 + 12 * int(std::max(std::strlen(position), std::strlen(facing)));
        glColor4ub(8, 16, 24, 210);
        glRecti(12, 12, 12 + width, 68);

        // Five columns per glyph, low bit at the top. '*' is the degree sign.
        static constexpr char keys[] = "0123456789XYZAWPITCH.+-*";
        static constexpr unsigned char glyphs[][5] = {
            {62,81,73,69,62}, {0,66,127,64,0}, {66,97,81,73,70}, {33,65,69,75,49},
            {24,20,18,127,16}, {39,69,69,69,57}, {60,74,73,73,48}, {1,113,9,5,3},
            {54,73,73,73,54}, {6,73,73,41,30}, {99,20,8,20,99}, {3,4,120,4,3},
            {97,81,73,69,67}, {126,9,9,9,126}, {63,64,56,64,63}, {127,9,9,9,6},
            {0,65,127,65,0}, {1,1,127,1,1}, {62,65,65,65,34}, {127,8,8,8,127},
            {0,96,96,0,0}, {8,8,62,8,8}, {8,8,8,8,8}, {6,9,9,6,0}
        };
        static_assert(sizeof(keys) - 1 == sizeof(glyphs) / sizeof(glyphs[0]));
        glBegin(GL_QUADS);
        for (int row = 0; row < 2; ++row)
        {
            const char* line = row ? facing : position;
            if (row) glColor3ub(109, 229, 224);
            else glColor3ub(255, 255, 255);
            for (int i = 0; line[i]; ++i)
            {
                const char* key = std::strchr(keys, line[i]);
                if (!key) continue;
                for (int col = 0; col < 5; ++col)
                    for (int bit = 0; bit < 7; ++bit)
                        if (glyphs[key - keys][col] & (1 << bit))
                        {
                            const int left = 22 + 12 * i + 2 * col;
                            const int top = 22 + 22 * row + 2 * bit;
                            glVertex2i(left, top);
                            glVertex2i(left + 2, top);
                            glVertex2i(left + 2, top + 2);
                            glVertex2i(left, top + 2);
                        }
            }
        }
        glEnd();
    }

    GLenum PrimitiveMode(int primitiveTypeIndex)
    {
        // IndexBuffer::PrimitiveTypes order.
        switch (primitiveTypeIndex)
        {
        case 0:  return GL_TRIANGLE_STRIP;
        case 2:  return GL_TRIANGLE_FAN;
        case 3:  return GL_POINTS;
        case 4:  return GL_LINES;
        case 5:  return GL_LINE_STRIP;
        default: return GL_TRIANGLES;
        }
    }

    struct MeshArrayState
    {
        bool normal;
        bool color;
        bool tex0;
        bool tex1;
    };

    // Binds client-side arrays for the D3D FVF layout emitted by
    // MeshBuffer::FillFromMesh: position, optional normal, optional diffuse,
    // optional UV pairs. `stride` is in bytes.
    MeshArrayState BindMeshArrays(const char* base, unsigned int stride, unsigned int fvf)
    {
        MeshArrayState state{false, false, false, false};
        unsigned int offset = 0;

        const unsigned int positionFloats = (fvf & kFvfXyzRhw) ? 4u : 3u;
        glEnableClientState(GL_VERTEX_ARRAY);
        glVertexPointer(static_cast<GLint>(positionFloats), GL_FLOAT,
                        static_cast<GLsizei>(stride), base + offset);
        offset += positionFloats * sizeof(float);

        if (fvf & kFvfNormal)
        {
            glEnableClientState(GL_NORMAL_ARRAY);
            glNormalPointer(GL_FLOAT, static_cast<GLsizei>(stride), base + offset);
            state.normal = true;
            offset += 3 * sizeof(float);
        }
        if (fvf & kFvfDiffuse)
        {
            glEnableClientState(GL_COLOR_ARRAY);
            // GL_BGRA selects component order in the size slot. Passing it as
            // the scalar type leaves the enabled array without a valid pointer.
            glColorPointer(GL_BGRA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(stride), base + offset);
            state.color = true;
            offset += sizeof(unsigned int);
        }
        else
        {
            //  No diffuse array: D3D falls back to the white default
            //  diffuse material; GL would keep whatever current
            //  color an earlier command left (often black).
            glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        }
        //  TEX2 layouts carry two UV sets starting at this offset;
        //  the first set feeds texture unit 0 (D3D stage 0), the
        //  second feeds unit 1. Binding only TEX1 to unit 0 left
        //  TEX2 meshes sampling constant (0,0) texcoords.
        if (fvf & (kFvfTex1 | kFvfTex2))
        {
            glEnableClientState(GL_TEXTURE_COORD_ARRAY);
            glTexCoordPointer(2, GL_FLOAT, static_cast<GLsizei>(stride), base + offset);
            state.tex0 = true;
            offset += 2 * sizeof(float);
        }
        if (fvf & kFvfTex2)
        {
            glClientActiveTexture(GL_TEXTURE1);
            glEnableClientState(GL_TEXTURE_COORD_ARRAY);
            glTexCoordPointer(2, GL_FLOAT, static_cast<GLsizei>(stride), base + offset);
            glClientActiveTexture(GL_TEXTURE0);
            state.tex1 = true;
        }

        return state;
    }

    void UnbindMeshArrays(const MeshArrayState& state)
    {
        glDisableClientState(GL_VERTEX_ARRAY);
        if (state.normal) glDisableClientState(GL_NORMAL_ARRAY);
        if (state.color)  glDisableClientState(GL_COLOR_ARRAY);
        if (state.tex0)   glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        if (state.tex1)
        {
            glClientActiveTexture(GL_TEXTURE1);
            glDisableClientState(GL_TEXTURE_COORD_ARRAY);
            glClientActiveTexture(GL_TEXTURE0);
        }
    }

    void LoadGlMatrix(GLenum mode, const DirectX::XMMATRIX& matrix)
    {
        //  Upload the row-major DirectX storage directly: GL
        //  reads it column-major, which yields exactly the
        //  transpose the column-vector GL pipeline needs for
        //  row-vector math (v*M becomes M^T*v), for both the
        //  modelview and the projection matrix. Transposing
        //  first double-transposes and makes GL apply the
        //  inverse rigid transform instead (verified
        //  numerically against XMMatrix row-vector clipping).
        glMatrixMode(mode);
        glLoadMatrixf(reinterpret_cast<const GLfloat*>(&matrix));
    }

    unsigned int ActiveTextureStage()
    {
        GLint activeTexture = GL_TEXTURE0;
        glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTexture);
        if (activeTexture < GL_TEXTURE0 || activeTexture >= GL_TEXTURE0 + 8)
            return 0;
        return static_cast<unsigned int>(activeTexture - GL_TEXTURE0);
    }
}

void GfxInternal_OGL::SetPlatformWindow(SDL_Window* window, SDL_GLContext context)
{
    platformWindow = window;
    platformContext = context;
}

GfxInternal_OGL::GfxInternal_OGL(const ScreenResolution& resolution,
                                 unsigned int, unsigned int,
                                 unsigned int FSAA, unsigned int)
    : m_ViewportResolution(resolution), m_DisplayModeResolution(resolution), m_Windowed(true),
      m_Window(nullptr), m_Context(nullptr), m_OwnsWindow(false), m_OwnsContext(false),
      m_ClearR(0.0f), m_ClearG(0.0f), m_ClearB(0.0f), m_ClearA(1.0f),
      m_WorldMatrix(DirectX::XMMatrixIdentity()),
      m_ViewMatrix(DirectX::XMMatrixIdentity()),
      m_ProjectionMatrix(DirectX::XMMatrixIdentity()),
      m_ZBias(0)
{
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0)
    {
        std::fprintf(stderr, "[GfxInternal_OGL] SDL video init failed: %s\n", SDL_GetError());
        return;
    }

    if (FSAA > 0)
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
    if (FSAA > 1)
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, static_cast<int>(FSAA));
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    m_Window = platformWindow;
    m_Context = platformContext;
    if (!m_Window)
    {
        m_Window = SDL_CreateWindow("Total Overdose",
                                    SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                    static_cast<int>(resolution.x), static_cast<int>(resolution.y),
                                    SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
        m_OwnsWindow = m_Window != nullptr;
    }
    if (!m_Window)
    {
        std::fprintf(stderr, "[GfxInternal_OGL] window failed: %s\n", SDL_GetError());
        return;
    }

    if (!m_Context)
    {
        m_Context = SDL_GL_CreateContext(m_Window);
        m_OwnsContext = m_Context != nullptr;
    }
    if (!m_Context)
    {
        std::fprintf(stderr, "[GfxInternal_OGL] GL context failed: %s\n", SDL_GetError());
        return;
    }

    SDL_GL_MakeCurrent(m_Window, m_Context);
    SDL_SetWindowSize(m_Window, static_cast<int>(resolution.x), static_cast<int>(resolution.y));
    SetViewport(0, 0, static_cast<int>(resolution.x), static_cast<int>(resolution.y));
    g_GfxInternal_OGL = this;
}

GfxInternal_OGL::~GfxInternal_OGL()
{
    if (m_Context && !m_RenderTargets.empty())
    {
        if (FboEntryPoints& fbo = GetFboEntryPoints(); fbo.resolved && fbo.available)
        {
            for (auto& entry : m_RenderTargets)
            {
                if (entry.m_Framebuffer)
                    fbo.deleteFramebuffers(1, &entry.m_Framebuffer);
                if (entry.m_DepthRenderbuffer)
                    fbo.deleteRenderbuffers(1, &entry.m_DepthRenderbuffer);
            }
        }
        for (auto& entry : m_RenderTargets)
            delete entry.m_TextureObject;
        m_RenderTargets.clear();
    }

    if (m_Context && m_OwnsContext)
        SDL_GL_DeleteContext(m_Context);
    if (m_Window && m_OwnsWindow)
        SDL_DestroyWindow(m_Window);
    if (g_GfxInternal_OGL == this)
        g_GfxInternal_OGL = nullptr;
}

void GfxInternal_OGL::SetClearColor(float r, float g, float b, float a)
{
    m_ClearR = r; m_ClearG = g; m_ClearB = b; m_ClearA = a;
}

// A D3D depth clear is independent of the previous draw's depth-write state.
// OpenGL applies the mask to glClear too, so restore it after clearing.
static void ClearRenderBuffers(GLbitfield bits)
{
    GLboolean writable = GL_TRUE;
    if (bits & GL_DEPTH_BUFFER_BIT)
        glGetBooleanv(GL_DEPTH_WRITEMASK, &writable);
    if (!writable)
        glDepthMask(GL_TRUE);
    glClear(bits);
    if (!writable)
        glDepthMask(GL_FALSE);
}

void GfxInternal_OGL::Clear(float r, float g, float b, float a)
{
    if (!m_Context) return;
    SetClearColor(r, g, b, a);
    glClearColor(m_ClearR, m_ClearG, m_ClearB, m_ClearA);
    ClearRenderBuffers(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void GfxInternal_OGL::SwapBuffers()
{
    if (m_Window && m_Context)
        SDL_GL_SwapWindow(m_Window);
}

void GfxInternal_OGL::SetViewport(int x, int y, int width, int height)
{
    if (m_Context)
        glViewport(x, y, width, height);
    if (width > 0 && height > 0)
    {
        m_ViewportResolution.x = static_cast<unsigned int>(width);
        m_ViewportResolution.y = static_cast<unsigned int>(height);
    }
}

// Purpose: apply a script-requested screen resize (Options > Video):
// resize the SDL window and GL viewport, and retarget VirtualHud to the
// new screen size. Screen-relative sprites/text scale by res/800 in
// their render paths and VirtualHud conversion is then identity, as at
// startup; leaving VirtualHud at the old size double-scales those
// elements and leaves the frame anchored to the old 800x600 viewport.
// Mirrors the VirtualHud update at the tail of Dx9 SetScreenResolution.
bool GfxInternal_OGL::SetScreenResolution(unsigned int width, unsigned int height)
{
    if (!m_Window || !width || !height)
        return false;
    SDL_SetWindowSize(m_Window, static_cast<int>(width), static_cast<int>(height));
    m_DisplayModeResolution.x = width;
    m_DisplayModeResolution.y = height;
    m_ViewportResolution.x = width;
    m_ViewportResolution.y = height;
    SetViewport(0, 0, static_cast<int>(width), static_cast<int>(height));
    // Preserve the script-selected logical HUD canvas across a physical
    // resize. Resetting it to pixels moves gameplay widgets off their edges.
    VirtualHud::VirtualHudInstance.SetHudProperties(
        Vector2f((float)width, (float)height), (float)width / height, 1.f);
    return true;
}

void GfxInternal_OGL::EnableZTest(bool enabled)
{
    if (enabled) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
}

void GfxInternal_OGL::EnableZWrite(bool enabled)
{
    glDepthMask(enabled ? GL_TRUE : GL_FALSE);
}

void GfxInternal_OGL::EnableAlphaChannel(bool enabled)
{
    if (enabled) glEnable(GL_BLEND); else glDisable(GL_BLEND);
}

void GfxInternal_OGL::SetBlendMode(unsigned int mode)
{
    // 0 = opaque, 1 = src-alpha/one-minus-src-alpha, 2 = additive.
    if (mode == 2)
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    else
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void GfxInternal_OGL::EnableLighting(bool enabled)
{
    if (enabled) glEnable(GL_LIGHTING); else glDisable(GL_LIGHTING);
}

void GfxInternal_OGL::SetCullMode(unsigned int mode)
{
    // 0 = none, 1 = back-face culling.
    if (mode == 0) { glDisable(GL_CULL_FACE); return; }
    glEnable(GL_CULL_FACE);
    glCullFace(mode == 2 ? GL_FRONT : GL_BACK);
}

void GfxInternal_OGL::SetRenderStateWireframe(bool enabled)
{
    glPolygonMode(GL_FRONT_AND_BACK, enabled ? GL_LINE : GL_FILL);
}

void GfxInternal_OGL::EndScene()
{
    // D3D9 callers present separately after EndScene; swapping here would
    // consume two back buffers per frame.
}

bool GfxInternal_OGL::BeginScene()
{
    // The D3D9 method only resets error state; the GL backend has no
    // equivalent operation, so return success unconditionally.
    return true;
}

void GfxInternal_OGL::Present()
{
#ifdef PLATFORM_LINUX
    // Keep the loading image on the front buffer until startup menu setup
    // enables its artwork. Rendering must continue to advance script frames.
    if (LoadScreenInfo::WaitingForStartupMenu)
        return;
#endif
    if (MapViewerHud::visible)
    {
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        DrawMapViewerHud();
        glPopAttrib();
    }
    // The screenshot readback below must run BEFORE SwapBuffers: after
    // SDL_GL_SwapWindow the back buffer contents are undefined (read
    // back pure black on real DRI3/Intel, which also masked the
    // :0 black-screen diagnosis -- rendering itself was fine).

#ifdef PLATFORM_LINUX
    // Headless verification helper: TOD_SCREENSHOT=<path.ppm> writes one frame
    // at TOD_SCREENSHOT_FRAME (default 60); TOD_SCREENSHOT_2 does the same at
    // TOD_SCREENSHOT_FRAME_2 (default 300), so a single run can prove motion.
    auto writeFrame = [](const char* path)
    {
        GLint viewport[4] = {};
        glGetIntegerv(GL_VIEWPORT, viewport);
        const int width = viewport[2];
        const int height = viewport[3];
        if (width <= 0 || height <= 0)
            return;

        std::vector<unsigned char> pixels(
            static_cast<std::size_t>(width) * height * 3);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE,
                     pixels.data());

        if (FILE* file = std::fopen(path, "wb"))
        {
            std::fprintf(file, "P6\n%d %d\n255\n", width, height);
            for (int y = height - 1; y >= 0; --y)
                std::fwrite(pixels.data() +
                                static_cast<std::size_t>(y) * width * 3,
                            1, static_cast<std::size_t>(width) * 3, file);
            std::fclose(file);
            std::fprintf(stderr, "[GfxInternal_OGL] wrote %s (%dx%d)\n",
                         path, width, height);
        }
    };

    static unsigned int frameNumber = 0;
    ++frameNumber;

    const char* frameEnv = std::getenv("TOD_SCREENSHOT_FRAME");
    const char* frameEnv2 = std::getenv("TOD_SCREENSHOT_FRAME_2");
    const unsigned int firstFrame = frameEnv ? (unsigned int)std::atoi(frameEnv) : 60u;
    const unsigned int secondFrame = frameEnv2 ? (unsigned int)std::atoi(frameEnv2) : 300u;

    if (frameNumber == firstFrame)
    {
        const char* path = std::getenv("TOD_SCREENSHOT");
        if (path && *path)
            writeFrame(path);
    }
    if (frameNumber == secondFrame)
    {
        const char* path = std::getenv("TOD_SCREENSHOT_2");
        if (path && *path)
            writeFrame(path);
    }
#endif
    SwapBuffers();
}

void GfxInternal_OGL::Clear(unsigned char flags, const ColorRGB& color)
{
    // REA @0x44f9d0: D3DCLEAR_TARGET (1) maps to the colour buffer and
    // D3DCLEAR_ZBUFFER (2) additionally enables the depth/stencil buffers.
    GLbitfield bits = 0;
    if (flags & 1)
    {
        SetClearColor(color.r, color.g, color.b, color.a);
        glClearColor(color.r, color.g, color.b, color.a);
        bits |= GL_COLOR_BUFFER_BIT;
    }
    if (flags & 2)
        bits |= GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT;
    if (bits)
        ClearRenderBuffers(bits);
}

void GfxInternal_OGL::EnableFog(bool enabled)
{
    // REA @0x44da50 sets D3DRS_FOGENABLE (0x1c).
    if (enabled) glEnable(GL_FOG); else glDisable(GL_FOG);
}

void GfxInternal_OGL::SetFogProperties(unsigned int mode, const ColorRGB& color,
                                       float start, float end, float density)
{
    //  Mode mapping per GfxInternal_Dx9::SetFogProperties: 0 =
    //  D3DFOG_LINEAR (start/end), 1 = EXP, 2 = EXP2 (density).
    //  The former default (EXP2) made the common linear case
    //  (Fog type 1, density authored ~1.0) fog out the whole
    //  frame to the fog color.
    GLint fogMode = GL_LINEAR;
    if (mode == 1) fogMode = GL_EXP;
    else if (mode == 2) fogMode = GL_EXP2;
    glFogi(GL_FOG_MODE, fogMode);
    const GLfloat fogColor[4] = { color.r, color.g, color.b, 1.0f };
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogf(GL_FOG_START, start);
    glFogf(GL_FOG_END, end);
    glFogf(GL_FOG_DENSITY, density);
}

void GfxInternal_OGL::EnableAlphaTest(bool enabled)
{
    // REA @0x44e1a0 sets D3DRS_ALPHATESTENABLE (0x0f).
    if (enabled) glEnable(GL_ALPHA_TEST); else glDisable(GL_ALPHA_TEST);
}

void GfxInternal_OGL::SetAlphaTestThreshold(float threshold)
{
    // REA @0x44e1e0 sets D3DRS_ALPHAREF (0x18) from a float input.
    glAlphaFunc(GL_GREATER, threshold);
}

void GfxInternal_OGL::SetZBias(unsigned int bias)
{
    m_ZBias = bias;
    if (bias == 0)
    {
        glDisable(GL_POLYGON_OFFSET_FILL);
        return;
    }
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -static_cast<float>(bias));
}

void GfxInternal_OGL::SetMipMapping(bool enabled)
{
    const unsigned int stage = ActiveTextureStage();
    m_TextureStageStates[stage].mipMapping = enabled;
    ApplyTextureStageState(stage);
}

void GfxInternal_OGL::SetFilterMode(unsigned int mode)
{
    const unsigned int stage = ActiveTextureStage();
    m_TextureStageStates[stage].filterMode = mode ? 1u : 0u;
    ApplyTextureStageState(stage);
}

void GfxInternal_OGL::SetMipMapBias(float bias)
{
    const unsigned int stage = ActiveTextureStage();
    m_TextureStageStates[stage].mipMapBias = bias;
    ApplyTextureStageState(stage);
}

void GfxInternal_OGL::ApplyTextureStageState(unsigned int stage)
{
    if (stage >= 8)
        return;

    GLint previousActiveTexture = GL_TEXTURE0;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
    glActiveTexture(GL_TEXTURE0 + stage);

    const auto& state = m_TextureStageStates[stage];
    const GLint baseFilter = state.filterMode ? GL_LINEAR : GL_NEAREST;
    const GLint minFilter = !state.mipMapping ? baseFilter :
        (state.filterMode ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, baseFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, state.mipMapBias);

    glActiveTexture(static_cast<GLenum>(previousActiveTexture));
}

void GfxInternal_OGL::RenderLine2D(const Vector2f& start, const Vector2f& end,
                                   const ColorRGB& color)
{
    PixelSpaceOrtho ortho;
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_LINES);
    glVertex2f(start.x, start.y);
    glVertex2f(end.x, end.y);
    glEnd();
}

void GfxInternal_OGL::RenderTriangle2D(const Vector2f& top, const Vector2f& bottomLeft,
                                       const Vector2f& bottomRight, const ColorRGB& color)
{
    PixelSpaceOrtho ortho;
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_TRIANGLES);
    glVertex2f(top.x, top.y);
    glVertex2f(bottomLeft.x, bottomLeft.y);
    glVertex2f(bottomRight.x, bottomRight.y);
    glEnd();
}

void GfxInternal_OGL::RenderQuad(const Vector3f& tl, const Vector3f& bl,
                                 const Vector3f& tr, const Vector3f& br,
                                 const ColorRGB& color)
{
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_QUADS);
    glVertex3f(tl.x, tl.y, tl.z);
    glVertex3f(bl.x, bl.y, bl.z);
    glVertex3f(br.x, br.y, br.z);
    glVertex3f(tr.x, tr.y, tr.z);
    glEnd();
}

void GfxInternal_OGL::DrawTestTriangle()
{
    glBegin(GL_TRIANGLES);
    glColor3f(1.0f, 0.2f, 0.2f);
    glVertex3f(-0.5f, -0.5f, 0.0f);
    glColor3f(0.2f, 1.0f, 0.2f);
    glVertex3f(0.5f, -0.5f, 0.0f);
    glColor3f(0.2f, 0.2f, 1.0f);
    glVertex3f(0.0f, 0.5f, 0.0f);
    glEnd();
}

void GfxInternal_OGL::RenderQuad2D(const Vector2f& tl, const Vector2f& bl,
                                   const Vector2f& tr, const Vector2f& br,
                                   const ColorRGB& color)
{
    PixelSpaceOrtho ortho;
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_QUADS);
    glVertex2f(tl.x, tl.y);
    glVertex2f(bl.x, bl.y);
    glVertex2f(br.x, br.y);
    glVertex2f(tr.x, tr.y);
    glEnd();
}

void GfxInternal_OGL::RenderTexturedQuad2D(void* textureObject,
                                           const Vector2f& tl, const Vector2f& bl,
                                           const Vector2f& tr, const Vector2f& br,
                                           const Vector2f& textl, const Vector2f& texbl,
                                           const Vector2f& textr, const Vector2f& texbr,
                                           const ColorRGB& color)
{
    if (!m_Context)
        return;

    auto* texture = static_cast<Texture_OGL*>(textureObject);

    // D3D9's RenderTexturedQuad2D_3 draws pre-transformed vertices in pixel
    // space with the origin at the top-left.
    PixelSpaceOrtho ortho;

    const bool depthWasEnabled = glIsEnabled(GL_DEPTH_TEST) == GL_TRUE;
    glDisable(GL_DEPTH_TEST);

    if (texture)
    {
        glEnable(GL_TEXTURE_2D);
        texture->Bind(0);
    }
    else
        glDisable(GL_TEXTURE_2D);

    // Dx9 multiplies vertex alpha by the environment-map opacity
    // (SetEnvironmentMapOpacity); that is the channel the script
    // opacity animation drives.
    glColor4f(color.r, color.g, color.b, color.a * m_EnvironmentMapOpacity);
    glBegin(GL_QUADS);
    glTexCoord2f(textl.x, textl.y); glVertex2f(tl.x, tl.y);
    glTexCoord2f(texbl.x, texbl.y); glVertex2f(bl.x, bl.y);
    glTexCoord2f(texbr.x, texbr.y); glVertex2f(br.x, br.y);
    glTexCoord2f(textr.x, textr.y); glVertex2f(tr.x, tr.y);
    glEnd();

    glDisable(GL_TEXTURE_2D);

    if (depthWasEnabled)
        glEnable(GL_DEPTH_TEST);
}

void GfxInternal_OGL::RenderTexturedQuad2D4(void* textureObject,
                                            const Vector2f& tl, const Vector2f& bl,
                                            const Vector2f& tr, const Vector2f& br,
                                            const Vector2f& textl, const Vector2f& texbl,
                                            const Vector2f& textr, const Vector2f& texbr,
                                            const ColorRGB& colorTl, const ColorRGB& colorBl,
                                            const ColorRGB& colorTr, const ColorRGB& colorBr)
{
    if (!m_Context)
        return;

    auto* texture = static_cast<Texture_OGL*>(textureObject);
    PixelSpaceOrtho ortho;

    const bool depthWasEnabled = glIsEnabled(GL_DEPTH_TEST) == GL_TRUE;
    glDisable(GL_DEPTH_TEST);

    if (texture)
    {
        glEnable(GL_TEXTURE_2D);
        texture->Bind(0);
    }
    else
        glDisable(GL_TEXTURE_2D);

    glBegin(GL_QUADS);
    glColor4f(colorTl.r, colorTl.g, colorTl.b, colorTl.a * m_EnvironmentMapOpacity);
    glTexCoord2f(textl.x, textl.y); glVertex2f(tl.x, tl.y);
    glColor4f(colorBl.r, colorBl.g, colorBl.b, colorBl.a * m_EnvironmentMapOpacity);
    glTexCoord2f(texbl.x, texbl.y); glVertex2f(bl.x, bl.y);
    // GL_QUADS requires perimeter order, while the command stores TL/BL/TR/BR.
    glColor4f(colorBr.r, colorBr.g, colorBr.b, colorBr.a * m_EnvironmentMapOpacity);
    glTexCoord2f(texbr.x, texbr.y); glVertex2f(br.x, br.y);
    glColor4f(colorTr.r, colorTr.g, colorTr.b, colorTr.a * m_EnvironmentMapOpacity);
    glTexCoord2f(textr.x, textr.y); glVertex2f(tr.x, tr.y);
    glEnd();

    glDisable(GL_TEXTURE_2D);

    if (depthWasEnabled)
        glEnable(GL_DEPTH_TEST);
}

void GfxInternal_OGL::SetAxisAlign(int alignment)
{
    m_AxisAlign = alignment;
}

//  D3D9 RenderTexturedQuad_3 (@452750): replaces the world
//  rotation with a billboard basis chosen by m_AxisAlign
//  (4 = XY plane keeps object orientation; 1..3 constrain one
//  world axis; 0/other = full camera-facing), keeping the
//  world translation, then draws the quad with vertex colors
//  whose alpha is scaled by m_EnvironmentMapOpacity. The
//  basis persists (no restore), as in the Dx9 body.
void GfxInternal_OGL::RenderTexturedQuad3D(void* textureObject,
                                           const Vector3f& tl, const Vector3f& bl,
                                           const Vector3f& tr, const Vector3f& br,
                                           const Vector2f& textl, const Vector2f& texbl,
                                           const Vector2f& textr, const Vector2f& texbr,
                                           const ColorRGB& colorTl, const ColorRGB& colorBl,
                                           const ColorRGB& colorTr, const ColorRGB& colorBr)
{
    if (!m_Context)
        return;

    DirectX::XMMATRIX basis = m_WorldMatrix;
    if (m_AxisAlign != 4) // 4 == XY plane: keep the object orientation.
    {
        // Camera-facing orientation is the inverse of the view rotation.
        basis = DirectX::XMMatrixTranspose(m_ViewMatrix);

        if (m_AxisAlign >= 1 && m_AxisAlign <= 3)
        {
            // Constrained billboard: keep the requested world axis
            // fixed and re-orthonormalize the two remaining axes.
            const unsigned int axisIndex = static_cast<unsigned int>(m_AxisAlign - 1);
            const DirectX::XMVECTOR axis = axisIndex == 0 ? DirectX::XMVectorSet(1.0f, 0, 0, 0)
                                     : axisIndex == 1 ? DirectX::XMVectorSet(0, 1.0f, 0, 0)
                                                      : DirectX::XMVectorSet(0, 0, 1.0f, 0);

            const unsigned int index0 = (axisIndex + 1) % 3;
            const unsigned int index1 = (axisIndex + 2) % 3;

            basis.r[axisIndex] = axis;
            const float dot0 = DirectX::XMVectorGetX(
                DirectX::XMVector3Dot(basis.r[index0], axis));
            basis.r[index0] = DirectX::XMVector3Normalize(
                DirectX::XMVectorSubtract(basis.r[index0], DirectX::XMVectorScale(axis, dot0)));
            basis.r[index1] = DirectX::XMVector3Normalize(
                DirectX::XMVector3Cross(axis, basis.r[index0]));
        }

        basis.r[3] = m_WorldMatrix.r[3];
    }

    SetWorldMatrix(basis);

    auto* texture = static_cast<Texture_OGL*>(textureObject);
    if (texture)
    {
        glEnable(GL_TEXTURE_2D);
        texture->Bind(0);
    }
    else
        glDisable(GL_TEXTURE_2D);

    const auto vertexColor = [this](const ColorRGB& color) {
        glColor4f(color.r, color.g, color.b, color.a * m_EnvironmentMapOpacity);
    };
    glBegin(GL_QUADS);
    vertexColor(colorTl);
    glTexCoord2f(textl.x, textl.y); glVertex3f(tl.x, tl.y, tl.z);
    vertexColor(colorBl);
    glTexCoord2f(texbl.x, texbl.y); glVertex3f(bl.x, bl.y, bl.z);
    vertexColor(colorBr);
    glTexCoord2f(texbr.x, texbr.y); glVertex3f(br.x, br.y, br.z);
    vertexColor(colorTr);
    glTexCoord2f(textr.x, textr.y); glVertex3f(tr.x, tr.y, tr.z);
    glEnd();

    glDisable(GL_TEXTURE_2D);
}

namespace
{
    // Signed power used by the Dx9 vignette ring (GfxInternal_Dx9.cpp:1638):
    // keeps the sign of the input.
    float SignedPowOGL(const float value, const float exponent)
    {
        if (value < 0)
            return -powf(-value, exponent);
        return powf(value, exponent);
    }

    struct BlendStateGuard
    {
        GLint equation;
        GLint src, dst;
        GLboolean enabled;

        BlendStateGuard()
        {
            glGetIntegerv(GL_BLEND_EQUATION, &equation);
            glGetIntegerv(GL_BLEND_SRC, &src);
            glGetIntegerv(GL_BLEND_DST, &dst);
            enabled = glIsEnabled(GL_BLEND);
            glEnable(GL_BLEND);
        }
        ~BlendStateGuard()
        {
            glBlendEquation(static_cast<GLenum>(equation));
            glBlendFunc(static_cast<GLenum>(src), static_cast<GLenum>(dst));
            if (!enabled)
                glDisable(GL_BLEND);
        }
    };

} // namespace


void GfxInternal_OGL::SetRenderTarget(void* textureKey, unsigned int width, unsigned int height)
{
    if (!m_Context)
        return;

    FboEntryPoints& fbo = GetFboEntryPoints();
    fbo.ResolveAll();

    if (!textureKey || !fbo.available)
    {
        if (fbo.bindFramebuffer)
            fbo.bindFramebuffer(GL_FRAMEBUFFER, 0);
        m_CurrentRenderTarget = nullptr;
        if (width > 0 && height > 0)
            SetViewport(0, 0, (int)width, (int)height);
        return;
    }

    RenderTargetEntry* entry = nullptr;
    for (auto& candidate : m_RenderTargets)
    {
        if (candidate.m_Key == textureKey)
        {
            entry = &candidate;
            break;
        }
    }
    if (!entry)
    {
        m_RenderTargets.push_back(RenderTargetEntry{});
        entry = &m_RenderTargets.back();
        entry->m_Key = textureKey;
        entry->m_TextureObject = new Texture_OGL();
        entry->m_Width = width;
        entry->m_Height = height;
        if (!entry->m_TextureObject->Create(width, height, nullptr))
            return;

        fbo.genFramebuffers(1, &entry->m_Framebuffer);
        fbo.bindFramebuffer(GL_FRAMEBUFFER, entry->m_Framebuffer);
        fbo.framebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                 entry->m_TextureObject->Handle(), 0);
        if (fbo.genRenderbuffers)
        {
            fbo.genRenderbuffers(1, &entry->m_DepthRenderbuffer);
            fbo.bindRenderbuffer(GL_RENDERBUFFER, entry->m_DepthRenderbuffer);
            fbo.renderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, (GLsizei)width, (GLsizei)height);
            fbo.framebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER,
                                        entry->m_DepthRenderbuffer);
        }
        if (fbo.checkFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        {
            std::fprintf(stderr, "[GfxInternal_OGL] framebuffer incomplete for render target %p\n", textureKey);
            fbo.bindFramebuffer(GL_FRAMEBUFFER, 0);
            return;
        }
    }

    fbo.bindFramebuffer(GL_FRAMEBUFFER, entry->m_Framebuffer);
    m_CurrentRenderTarget = textureKey;
    SetViewport(0, 0, (int)entry->m_Width, (int)entry->m_Height);
}

void GfxInternal_OGL::PushRenderTarget()
{
    m_RenderTargetStack.push_back(RenderTargetSaved{m_CurrentRenderTarget,
                                                    m_ViewportResolution.x,
                                                    m_ViewportResolution.y});
}

void GfxInternal_OGL::PopRenderTarget()
{
    if (m_RenderTargetStack.empty())
        return;
    const RenderTargetSaved saved = m_RenderTargetStack.back();
    m_RenderTargetStack.pop_back();
    SetRenderTarget(saved.m_Key, saved.m_Width, saved.m_Height);
}

void GfxInternal_OGL::BeginText(void* textureObject, const ColorRGB& color)
{
    // GfxInternal_Dx9::BeginText @44EFA0.
    m_TextTextureObject = textureObject;
    m_ActiveTextColor = color;
    m_DrawingText = true;
}

void GfxInternal_OGL::EndText()
{
    // Dx9 flushes the batched glyph vertices here; OGL drew them already.
    m_DrawingText = false;
}

void GfxInternal_OGL::RenderText(const Vector2f& topLeft, const Vector2f& bottomRight,
                                 const Vector2f& texTopLeft, const Vector2f& texBottomRight,
                                 bool usingColor)
{
    // GfxInternal_Dx9::RenderText @44F050: one quad, corners TL/BL/BR/TR
    // from (topLeft, bottomRight) with a -0.5 pixel offset, UV rectangle
    // texTopLeft..texBottomRight. usingColor selects white with the
    // environment-map opacity as alpha (the script opacity animation
    // channel); otherwise the active text colour is used as-is.
    if (!m_DrawingText || !m_Context)
        return;

    const ColorRGB color = usingColor ? ColorRGB(1.f, 1.f, 1.f, m_EnvironmentMapOpacity)
                                        : ColorRGB(m_ActiveTextColor.r, m_ActiveTextColor.g, m_ActiveTextColor.b,
                                                   m_ActiveTextColor.a * m_EnvironmentMapOpacity);
    RenderTexturedQuad2D(m_TextTextureObject,
                         Vector2f(topLeft.x - 0.5f, topLeft.y - 0.5f),
                         Vector2f(topLeft.x - 0.5f, bottomRight.y - 0.5f),
                         Vector2f(bottomRight.x - 0.5f, topLeft.y - 0.5f),
                         Vector2f(bottomRight.x - 0.5f, bottomRight.y - 0.5f),
                         texTopLeft,
                         Vector2f(texTopLeft.x, texBottomRight.y),
                         Vector2f(texBottomRight.x, texTopLeft.y),
                         texBottomRight,
                         color);
}

void GfxInternal_OGL::RenderText2(const Vector2f& pos0, const Vector2f& pos1,
                                  const Vector2f& pos2, const Vector2f& pos3,
                                  const Vector2f& uv0, const Vector2f& uv1,
                                  const Vector2f& uv2, const Vector2f& uv3,
                                  bool usingColor)
{
    // GfxInternal_Dx9::RenderText2 @44F310: triangles (0,1,2) and (0,2,3)
    // with per-corner UVs, same -0.5 pixel offset and colour rule.
    if (!m_DrawingText || !m_Context)
        return;

    const ColorRGB color = usingColor ? ColorRGB(1.f, 1.f, 1.f, m_EnvironmentMapOpacity)
                                        : ColorRGB(m_ActiveTextColor.r, m_ActiveTextColor.g, m_ActiveTextColor.b,
                                                   m_ActiveTextColor.a * m_EnvironmentMapOpacity);
    RenderTexturedQuad2D(m_TextTextureObject,
                         Vector2f(pos0.x - 0.5f, pos0.y - 0.5f),
                         Vector2f(pos1.x - 0.5f, pos1.y - 0.5f),
                         Vector2f(pos3.x - 0.5f, pos3.y - 0.5f),
                         Vector2f(pos2.x - 0.5f, pos2.y - 0.5f),
                         uv0, uv1, uv3, uv2, color);
}

void GfxInternal_OGL::BeginShadow(void* textureObject)
{
    // GfxInternal_Dx9::BeginShadow: binds the shadow texture for the
    // following RenderShadow triangles.
    m_ShadowTextureObject = textureObject;
}

void GfxInternal_OGL::EndShadow()
{
    m_ShadowTextureObject = nullptr;
}

void GfxInternal_OGL::RenderShadow(const Vector3f& top, const Vector3f& bottomLeft,
                                   const Vector3f& bottomRight,
                                   const Vector2f& texTop, const Vector2f& texBottomLeft,
                                   const Vector2f& texBottomRight,
                                   float alphaTop, float alphaBottomLeft, float alphaBottomRight)
{
    // GfxInternal_Dx9::RenderShadow @453F20: one textured 3D triangle,
    // white RGB with per-vertex alpha from the three rot/alpha floats.
    if (!m_Context)
        return;

    auto* texture = static_cast<Texture_OGL*>(m_ShadowTextureObject);

    const bool depthWasEnabled = glIsEnabled(GL_DEPTH_TEST) == GL_TRUE;
    glDisable(GL_DEPTH_TEST);

    if (texture)
    {
        glEnable(GL_TEXTURE_2D);
        texture->Bind(0);
    }
    else
        glDisable(GL_TEXTURE_2D);

    glBegin(GL_TRIANGLES);
    glColor4f(1.f, 1.f, 1.f, alphaTop);
    glTexCoord2f(texTop.x, texTop.y);
    glVertex3f(top.x, top.y, top.z);
    glColor4f(1.f, 1.f, 1.f, alphaBottomLeft);
    glTexCoord2f(texBottomLeft.x, texBottomLeft.y);
    glVertex3f(bottomLeft.x, bottomLeft.y, bottomLeft.z);
    glColor4f(1.f, 1.f, 1.f, alphaBottomRight);
    glTexCoord2f(texBottomRight.x, texBottomRight.y);
    glVertex3f(bottomRight.x, bottomRight.y, bottomRight.z);
    glEnd();

    glDisable(GL_TEXTURE_2D);

    if (depthWasEnabled)
        glEnable(GL_DEPTH_TEST);
}

void GfxInternal_OGL::DrawBrightness(float brightness)
{
    // Ported from GfxInternal_Dx9::DrawBrightness: brightness < 1 subtracts
    // (1-b) grey (REVSUBTRACT), brightness > 1 adds (b-1) grey. The native
    // trailing blend-factor writes (D3DBLENDOP_MAX as a blend factor) are
    // decompiler artefacts and are not reproduced; the previous GL blend
    // state is restored instead.
    if (brightness == 1.f || !m_Context)
        return;

    BlendStateGuard guard;
    glBlendFunc(GL_ONE, GL_ONE);
    glBlendEquation(brightness < 1.f ? GL_FUNC_REVERSE_SUBTRACT : GL_FUNC_ADD);

    const float v = (brightness < 1.f) ? (1.f - brightness) : (brightness - 1.f);
    const ColorRGB color(v, v, v, 1.f);
    const float w = (float)m_ViewportResolution.x;
    const float h = (float)m_ViewportResolution.y;
    RenderTriangle2D(Vector2f(0, 0), Vector2f(0, h), Vector2f(w, h), color);
    RenderTriangle2D(Vector2f(0, 0), Vector2f(w, h), Vector2f(w, 0), color);
}

void GfxInternal_OGL::DrawSaturation(float saturation)
{
    // Ported from GfxInternal_Dx9::DrawSaturation: SRCBLEND=DESTCOLOR,
    // DESTBLEND=ONE, REVSUBTRACT at or below 1, ADD above 1, with the grey
    // (1-sat) triangle colour used verbatim in both branches.
    if (saturation == 1.f || !m_Context)
        return;

    BlendStateGuard guard;
    glBlendFunc(GL_DST_COLOR, GL_ONE);
    glBlendEquation(saturation <= 1.f ? GL_FUNC_REVERSE_SUBTRACT : GL_FUNC_ADD);

    const float v = 1.f - saturation;
    const ColorRGB color(v, v, v, 1.f);
    const float w = (float)m_ViewportResolution.x;
    const float h = (float)m_ViewportResolution.y;
    RenderTriangle2D(Vector2f(0, 0), Vector2f(0, h), Vector2f(w, h), color);
    RenderTriangle2D(Vector2f(0, 0), Vector2f(w, h), Vector2f(w, 0), color);
}

void GfxInternal_OGL::DrawVignette(void* textureObject, const Vector3f& color,
                                   float intensity, float shape, float size)
{
    // Ported from GfxInternal_Dx9::DrawVignette (@45AE60): a ring of 32 angular
    // segments, each split into 4 radial quads. Outer edge follows a
    // superellipse raised to 0.02, inner edge an ellipse raised to 2/shape.
    // Every quad samples the texture at u=0 with v = radial t (helper @4516A0).
    if (!m_Context || shape == 0.f)
        return;

    BlendStateGuard guard;
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const float resx = (float)m_ViewportResolution.x;
    const float resy = (float)m_ViewportResolution.y;
    const float centerx = resx * 0.5f;
    const float centery = resy * 0.5f;
    const float outerx = resx * 0.505f;
    const float outery = resy * 0.505f;
    const float innerx = resx * (1.0f - size) * 0.5f;
    const float innery = resy * (1.0f - size) * 0.5f;
    const float innerExp = 2.0f / shape;
    const ColorRGB clr(color.x, color.y, color.z, intensity);

    float prevOuterX = centerx + outerx;
    float prevOuterY = centery;
    float prevInnerX = centerx + innerx;
    float prevInnerY = centery;

    for (unsigned int segment = 1; segment <= 32; ++segment)
    {
        const float angle = (float)segment * 6.2831855f * 0.03125f;
        const float sinAngle = sinf(angle);
        const float cosAngle = cosf(angle);

        const float outerX = centerx + outerx * SignedPowOGL(cosAngle, 0.02f);
        const float outerY = centery + outery * SignedPowOGL(sinAngle, 0.02f);
        const float innerX = centerx + innerx * SignedPowOGL(cosAngle, innerExp);
        const float innerY = centery + innery * SignedPowOGL(sinAngle, innerExp);

        for (unsigned int i = 0; i < 4; ++i)
        {
            const float t0 = (float)i * 0.25f;
            const float t1 = (float)(i + 1) * 0.25f;

            const Vector2f p1(prevOuterX + (prevInnerX - prevOuterX) * t0,
                              prevOuterY + (prevInnerY - prevOuterY) * t0);
            const Vector2f p2(prevOuterX + (prevInnerX - prevOuterX) * t1,
                              prevOuterY + (prevInnerY - prevOuterY) * t1);
            const Vector2f p3(outerX + (innerX - outerX) * t1,
                              outerY + (innerY - outerY) * t1);
            const Vector2f p4(outerX + (innerX - outerX) * t0,
                              outerY + (innerY - outerY) * t0);

            RenderTexturedQuad2D(textureObject, p1, p2, p3, p4,
                                 Vector2f(0, t0), Vector2f(0, t1),
                                 Vector2f(0, t1), Vector2f(0, t0), clr);
        }

        prevOuterX = outerX;
        prevOuterY = outerY;
        prevInnerX = innerX;
        prevInnerY = innerY;
    }
}

void GfxInternal_OGL::RenderTriangle(const Vector3f& top, const Vector3f& bottomLeft,
                                     const Vector3f& bottomRight, const ColorRGB& color)
{
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_TRIANGLES);
    glVertex3f(top.x, top.y, top.z);
    glVertex3f(bottomLeft.x, bottomLeft.y, bottomLeft.z);
    glVertex3f(bottomRight.x, bottomRight.y, bottomRight.z);
    glEnd();
}

void GfxInternal_OGL::RenderLine(const Vector3f& start, const Vector3f& end,
                                 const ColorRGB& color)
{
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_LINES);
    glVertex3f(start.x, start.y, start.z);
    glVertex3f(end.x, end.y, end.z);
    glEnd();
}

void GfxInternal_OGL::ApplyModelView()
{
    if (!m_Context)
        return;
    // D3D row-vector composition: world transform first, then view transform.
    const DirectX::XMMATRIX modelView = DirectX::XMMatrixMultiply(m_WorldMatrix, m_ViewMatrix);
    LoadGlMatrix(GL_MODELVIEW, modelView);
}

void GfxInternal_OGL::SetWorldMatrix(const DirectX::XMMATRIX& matrix)
{
    m_WorldMatrix = matrix;
    ApplyModelView();
}

void GfxInternal_OGL::SetViewMatrix(const DirectX::XMMATRIX& matrix)
{
    //  Layer view matrices arrive as the camera's world matrix
    //  (Camera::GetMatrix via UpdateCameraMatrix; 3x4 storage has
    //  a zero w column, making it singular as a 4x4). Restore the
    //  affine w column, then invert: the GL view transform needs
    //  the inverse camera matrix. Identity stays identity.
    DirectX::XMFLOAT4X4 values;
    DirectX::XMStoreFloat4x4(&values, matrix);
    values.m[0][3] = 0.f;
    values.m[1][3] = 0.f;
    values.m[2][3] = 0.f;
    values.m[3][3] = 1.f;
    DirectX::XMMATRIX affine = DirectX::XMLoadFloat4x4(&values);
    DirectX::XMVECTOR det;
    m_ViewMatrix = DirectX::XMMatrixInverse(&det, affine);
    ApplyModelView();
}

void GfxInternal_OGL::SetProjection(float fov, float aspectRatio, float nearPlane,
                                    float farPlane)
{
    if (!m_Context)
        return;

    // Source-derived from GfxInternal_Dx9::SetProjection: the engine applies a
    // 0.75 scale to the vertical FOV and offsets the near plane by the Z bias.
    const float fovRadians = static_cast<float>(
        std::atan2(std::tan(0.017453292f * fov * 0.5f * 0.75f), 1.0f)) * 2.0f;
    const float adjustedNear = (static_cast<float>(m_ZBias) * 0.001f + 1.0f) * nearPlane;
    const float viewportAspect = m_ViewportResolution.y != 0
        ? (static_cast<float>(m_ViewportResolution.x) / static_cast<float>(m_ViewportResolution.y))
        : 1.0f;
    const float aspect = aspectRatio != 0.0f ? viewportAspect / aspectRatio : viewportAspect;

    m_ProjectionMatrix = DirectX::XMMatrixPerspectiveFovLH(fovRadians, aspect,
                                                           adjustedNear, farPlane);
    LoadGlMatrix(GL_PROJECTION, m_ProjectionMatrix);
}

void GfxInternal_OGL::DrawIndexedMesh(const void* vertexData, unsigned int stride,
                                      unsigned int fvf, const unsigned short* indices,
                                      unsigned int indexCount, int primitiveTypeIndex)
{
    if (!m_Context || !vertexData || !indices || indexCount == 0)
        return;

    const MeshArrayState state =
        BindMeshArrays(static_cast<const char*>(vertexData), stride, fvf);
    glDrawElements(PrimitiveMode(primitiveTypeIndex), static_cast<GLsizei>(indexCount),
                   GL_UNSIGNED_SHORT, indices);
    UnbindMeshArrays(state);
}

void GfxInternal_OGL::DrawPrimitiveMesh(const void* vertexData, unsigned int vertexCount,
                                        unsigned int stride, unsigned int fvf,
                                        int primitiveTypeIndex)
{
    if (!m_Context || !vertexData || vertexCount == 0)
        return;

    const MeshArrayState state =
        BindMeshArrays(static_cast<const char*>(vertexData), stride, fvf);
    glDrawArrays(PrimitiveMode(primitiveTypeIndex), 0, static_cast<GLsizei>(vertexCount));
    UnbindMeshArrays(state);
}
#endif

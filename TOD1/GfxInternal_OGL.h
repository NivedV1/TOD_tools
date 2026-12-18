#pragma once

#include "Types.h"
#include <vector>

#ifdef PLATFORM_LINUX
#include <SDL2/SDL.h>

// Native OpenGL replacement for the D3D9 GfxInternal backend. This first
// step owns an SDL2 window + GL context and exposes clear/swap/viewport;
// the full GfxInternal interface will be mapped onto it in later steps.
// Engine headers can leave four-byte packing active. Keep the backend's
// layout and DirectXMath member alignment independent of include order.
class Texture_OGL;

#pragma pack(push)
#pragma pack()
class GfxInternal_OGL
{
public:
    GfxInternal_OGL(const ScreenResolution& resolution,
                    unsigned int unused1, unsigned int unused2,
                    unsigned int FSAA, unsigned int unused3);
    ~GfxInternal_OGL();
    static void SetPlatformWindow(SDL_Window* window, SDL_GLContext context);

    void Clear(float r, float g, float b, float a);
    void SwapBuffers();
    void SetViewport(int x, int y, int width, int height);
    bool SetScreenResolution(unsigned int width, unsigned int height);
    // Dx9 SetEnvironmentMapOpacity (@44DF90): global alpha multiplier applied
    // by text and textured-quad draws; driven by CMD_SETOPACITY.
    void SetEnvironmentMapOpacity(const float opacity) { m_EnvironmentMapOpacity = opacity; }
    float GetEnvironmentMapOpacity() const { return m_EnvironmentMapOpacity; }

    // Engine-facing viewport resolution, mirroring GfxInternal_Dx9's field.
    ScreenResolution m_ViewportResolution;
    // Stable display-mode resolution, mirroring Dx9 m_DisplayModeResolution:
    // returned by GetScreenResolution for screen-relative HUD scaling, so
    // it must not change with transient per-layer GL viewports.
    ScreenResolution m_DisplayModeResolution;
    bool             m_Windowed;
    void SetClearColor(float r, float g, float b, float a);

    // First render-state methods mirroring GfxInternal_Dx9.
    void EnableZTest(bool enabled);
    void EnableZWrite(bool enabled);
    void EnableAlphaChannel(bool enabled);
    void SetBlendMode(unsigned int mode);
    void EnableLighting(bool enabled);
    void SetCullMode(unsigned int mode);
    void SetRenderStateWireframe(bool enabled);
    void EndScene();

    // Additional engine-facing methods mapped from GfxInternal_Dx9.
    bool BeginScene();
    void Present();
    void Clear(unsigned char flags, const ColorRGB& color);
    void EnableFog(bool enabled);
    void SetFogProperties(unsigned int mode, const ColorRGB& color,
                          float start, float end, float density);
    void EnableAlphaTest(bool enabled);
    void SetAlphaTestThreshold(float threshold);
    void SetZBias(unsigned int bias);
    void SetMipMapping(bool enabled);
    void SetFilterMode(unsigned int mode);
    void SetMipMapBias(float bias);
    void ApplyTextureStageState(unsigned int stage);
    void RenderLine2D(const Vector2f& start, const Vector2f& end, const ColorRGB& color);
    void RenderTriangle2D(const Vector2f& top, const Vector2f& bottomLeft,
                          const Vector2f& bottomRight, const ColorRGB& color);
    void RenderQuad(const Vector3f& tl, const Vector3f& bl,
                    const Vector3f& tr, const Vector3f& br, const ColorRGB& color);
    void RenderQuad2D(const Vector2f& tl, const Vector2f& bl,
                      const Vector2f& tr, const Vector2f& br, const ColorRGB& color);
    // Pixel-space textured quad (D3D9 RenderTexturedQuad2D_3 equivalent). The
    // texture object is a Texture_OGL* stored in Texture::m_Texture; a null
    // object draws an untinted solid quad.
    void RenderTexturedQuad2D(void* textureObject,
                              const Vector2f& tl, const Vector2f& bl,
                              const Vector2f& tr, const Vector2f& br,
                              const Vector2f& textl, const Vector2f& texbl,
                              const Vector2f& textr, const Vector2f& texbr,
                              const ColorRGB& color);
    // Pixel-space textured quad with per-corner colors (D3D9
    // RenderTexturedQuad2D_4 equivalent).
    void RenderTexturedQuad2D4(void* textureObject,
                               const Vector2f& tl, const Vector2f& bl,
                               const Vector2f& tr, const Vector2f& br,
                               const Vector2f& textl, const Vector2f& texbl,
                               const Vector2f& textr, const Vector2f& texbr,
                               const ColorRGB& colorTl, const ColorRGB& colorBl,
                               const ColorRGB& colorTr, const ColorRGB& colorBr);
    // World-space textured quad with billboard basis selection by
    // m_AxisAlign (D3D9 RenderTexturedQuad_3 equivalent, @452750):
    // replaces the world rotation with the camera-facing basis
    // (transposed view, optionally constrained to a world axis),
    // keeping the world translation, and does not restore it.
    // NOTE: gfx/GfxInternal_OGL.h is a shadowed stale copy; this
    // TOD1 header is the one include order resolves to.
    void SetAxisAlign(int alignment);
    void RenderTexturedQuad3D(void* textureObject,
                              const Vector3f& tl, const Vector3f& bl,
                              const Vector3f& tr, const Vector3f& br,
                              const Vector2f& textl, const Vector2f& texbl,
                              const Vector2f& textr, const Vector2f& texbr,
                              const ColorRGB& colorTl, const ColorRGB& colorBl,
                              const ColorRGB& colorTr, const ColorRGB& colorBr);
    void RenderTriangle(const Vector3f& top, const Vector3f& bottomLeft,
                        const Vector3f& bottomRight, const ColorRGB& color);
    void RenderLine(const Vector3f& start, const Vector3f& end, const ColorRGB& color);

    // Post-process fullscreen effects, ported from the GfxInternal_Dx9 bodies
    // in TOD1/GfxInternal_Dx9.cpp (DrawBrightness @45B.../DrawSaturation/
    // DrawVignette @45AE60). Each saves and restores the GL blend state.
    void DrawBrightness(float brightness);
    void DrawSaturation(float saturation);
    void DrawVignette(void* textureObject, const Vector3f& color,
                      float intensity, float shape, float size);
    // Render targets (Dx9 SetRenderTarget): lazily created FBO + depth
    // renderbuffer per engine texture object, bound as the current
    // framebuffer with its own viewport. nullptr restores the default
    // framebuffer. Push/Pop save and restore the active target.
    void SetRenderTarget(void* textureKey, unsigned int width, unsigned int height);
    void PushRenderTarget();
    void PopRenderTarget();

    // Text rendering, ported from GfxInternal_Dx9 (@44EFA0 BeginText,
    // @44F050 RenderText, @44F310 RenderText2, EndText). The Dx9 backend
    // batches glyphs into a vertex buffer flushed by EndText; the OGL
    // backend draws immediately per quad (same geometry/colours).
    void BeginText(void* textureObject, const ColorRGB& color);
    void EndText();
    void RenderText(const Vector2f& topLeft, const Vector2f& bottomRight,
                    const Vector2f& texTopLeft, const Vector2f& texBottomRight,
                    bool usingColor);
    void RenderText2(const Vector2f& pos0, const Vector2f& pos1,
                     const Vector2f& pos2, const Vector2f& pos3,
                     const Vector2f& uv0, const Vector2f& uv1,
                     const Vector2f& uv2, const Vector2f& uv3,
                     bool usingColor);

    // Shadow triangles (@453F20 RenderShadow in Dx9), textured with the
    // texture bound by BeginShadow and per-vertex alpha colours.
    void BeginShadow(void* textureObject);
    void EndShadow();
    void RenderShadow(const Vector3f& top, const Vector3f& bottomLeft,
                      const Vector3f& bottomRight,
                      const Vector2f& texTop, const Vector2f& texBottomLeft,
                      const Vector2f& texBottomRight,
                      float alphaTop, float alphaBottomLeft, float alphaBottomRight);


    // Camera matrices, source-derived from GfxInternal_Dx9. D3D9 stores
    // row-vector matrices; GL is fed the transposed equivalents.
    void SetWorldMatrix(const DirectX::XMMATRIX& matrix);
    void SetViewMatrix(const DirectX::XMMATRIX& matrix);
    void SetProjection(float fov, float aspectRatio, float nearPlane, float farPlane);

    // Fixed-function mesh draws used by the framebuffer command dispatcher.
    // `fvf` uses the D3DFVF bit values (XYZ=0x2, NORMAL=0x10, DIFFUSE=0x40,
    // TEX1=0x100, TEX2=0x200); `stride` is in bytes.
    void DrawIndexedMesh(const void* vertexData, unsigned int stride, unsigned int fvf,
                         const unsigned short* indices, unsigned int indexCount,
                         int primitiveTypeIndex);
    void DrawPrimitiveMesh(const void* vertexData, unsigned int vertexCount,
                           unsigned int stride, unsigned int fvf, int primitiveTypeIndex);

    // Convenience primitive for the smoke test; real meshes use MeshBuffer_OGL.
    void DrawTestTriangle();

    SDL_Window* Window() const { return m_Window; }
    SDL_GLContext Context() const { return m_Context; }

private:
    SDL_Window*   m_Window;
    SDL_GLContext m_Context;
    bool          m_OwnsWindow;
    bool          m_OwnsContext;
    float         m_ClearR, m_ClearG, m_ClearB, m_ClearA;

    DirectX::XMMATRIX m_WorldMatrix;
    DirectX::XMMATRIX m_ViewMatrix;
    int                 m_AxisAlign = 0;
    float               m_EnvironmentMapOpacity = 1.0f;
    DirectX::XMMATRIX m_ProjectionMatrix;
    unsigned int      m_ZBias;

    struct TextureStageState
    {
        bool mipMapping = false;
        unsigned int filterMode = 1;
        float mipMapBias = 0.0f;
    };
    TextureStageState m_TextureStageStates[8]{};
    bool          m_DrawingText = false;
    void*         m_TextTextureObject = nullptr;
    ColorRGB      m_ActiveTextColor{1.f, 1.f, 1.f, 1.f};
    void*         m_ShadowTextureObject = nullptr;
    struct RenderTargetEntry
    {
        void*        m_Key = nullptr;
        Texture_OGL* m_TextureObject = nullptr;
        unsigned int m_Framebuffer = 0;
        unsigned int m_DepthRenderbuffer = 0;
        unsigned int m_Width = 0;
        unsigned int m_Height = 0;
    };
    struct RenderTargetSaved
    {
        void*        m_Key = nullptr;
        unsigned int m_Width = 0;
        unsigned int m_Height = 0;
    };
    std::vector<RenderTargetEntry> m_RenderTargets;
    std::vector<RenderTargetSaved> m_RenderTargetStack;
    void*                          m_CurrentRenderTarget = nullptr;

    void ApplyModelView();
};
#pragma pack(pop)

extern GfxInternal_OGL* g_GfxInternal_OGL;
#endif

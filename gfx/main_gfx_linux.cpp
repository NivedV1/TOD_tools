// Smoke test for the native OpenGL backend: opens a GL window, clears it with
// an animated colour and exits on quit/Escape/Q.
#include <GfxInternal_OGL.h>
#include "MeshBuffer_OGL.h"
#include "Texture_OGL.h"

#include <GL/gl.h>
#include <cstdio>
#include <cstring>

int main(int argc, char** argv)
{
    ScreenResolution resolution;
    resolution.x = 640;
    resolution.y = 480;

    GfxInternal_OGL gfx(resolution, 0, 0, 0, 0);
    if (!gfx.Context())
    {
        std::fprintf(stderr, "Failed to create OpenGL context: %s\n", SDL_GetError());
        return 1;
    }

    // Exercise the native map renderer's first indexed draw with packed D3D
    // diffuse colors. An invalid color pointer can crash hardware drivers.
    if (argc == 2 && std::strcmp(argv[1], "--map-mesh") == 0)
    {
        struct Vertex { float xyz[3], normal[3]; unsigned int diffuse; float uv[2]; };
        static_assert(sizeof(Vertex) == 36);
        const Vertex triangle[] = {
            {{-1, -1, 0}, {0, 0, 1}, 0xffff0000, {0, 0}},
            {{ 1, -1, 0}, {0, 0, 1}, 0xff00ff00, {1, 0}},
            {{ 0,  1, 0}, {0, 0, 1}, 0xff0000ff, {0, 1}},
        };
        const unsigned short order[] = {0, 1, 2};
        gfx.DrawIndexedMesh(triangle, sizeof(Vertex), 0x152, order, 3, 0);
        glFinish();
        const GLenum error = glGetError();
        void* color = nullptr;
        glGetPointerv(GL_COLOR_ARRAY_POINTER, &color);
        if (error != GL_NO_ERROR || color != &triangle[0].diffuse)
        {
            std::fprintf(stderr, "Map mesh color binding failed (GL error 0x%x)\n", error);
            return 1;
        }
        // A translucent last draw must not leave its depth behind on the next frame.
        gfx.EnableZWrite(true);
        glClearDepth(0.25);
        glClear(GL_DEPTH_BUFFER_BIT);
        glClearDepth(1.0);
        gfx.EnableZWrite(false);
        gfx.Clear(2, ColorRGB(0, 0, 0, 1));
        GLfloat depth = 0;
        GLboolean writable = GL_TRUE;
        glReadPixels(0, 0, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &depth);
        glGetBooleanv(GL_DEPTH_WRITEMASK, &writable);
        if (depth != 1.f || writable)
        {
            std::fprintf(stderr, "Depth clear failed (depth=%f, writable=%d)\n", depth, writable);
            return 1;
        }
        // Sample a base-only upload after a material requests mip filtering.
        const unsigned int white[4] = {~0u, ~0u, ~0u, ~0u};
        Texture_OGL surface;
        if (!surface.Create(2, 2, white))
            return 1;
        surface.Bind();
        gfx.SetMipMapping(true);
        gfx.EnableZTest(false);
        gfx.EnableAlphaTest(false);
        glDisable(GL_LIGHTING);
        glDisable(GL_CULL_FACE);
        glEnable(GL_TEXTURE_2D);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glColor4f(1, 1, 1, 1);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        glBegin(GL_TRIANGLES);
        glTexCoord2f(0, 0); glVertex2f(-1, -1);
        glTexCoord2f(1, 0); glVertex2f(1, -1);
        glTexCoord2f(0, 1); glVertex2f(-1, 1);
        glEnd();
        unsigned char pixel[4] = {};
        glReadPixels(10, 10, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
        GLint maxLevel = -1;
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, &maxLevel);
        if (maxLevel != 0 || pixel[0] != 255 || glGetError() != GL_NO_ERROR)
        {
            std::fprintf(stderr, "Base texture sampling failed (level=%d, red=%u)\n", maxLevel, pixel[0]);
            return 1;
        }
        // The viewer should sample the averaged level of a shrinking checker,
        // even after another draw changes the texture stage's filter.
        const unsigned int checkerPixels[] = {0xffffffff, 0xff000000, 0xff000000, 0xffffffff};
        surface.UpdateRGBA(2, 2, checkerPixels);
        surface.BindWorld(0);
        gfx.SetMipMapping(false);
        surface.BindWorld(0);
        GLint filter = 0;
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, &filter);
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, &maxLevel);
        if (maxLevel != 1 || filter != GL_LINEAR_MIPMAP_LINEAR)
            return 1;
        glGetTexImage(GL_TEXTURE_2D, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
        if (pixel[0] < 126 || pixel[0] > 129 || glGetError() != GL_NO_ERROR)
        {
            std::fprintf(stderr, "World mip generation failed (red=%u)\n", pixel[0]);
            return 1;
        }
        return 0;
    }

    // 4x2 checkerboard uploaded as an OpenGL texture.
    static const unsigned char checker[32] = {
        255, 255, 255, 255,  40, 40, 40, 255,  255, 255, 255, 255,  40, 40, 40, 255,
         40,  40,  40, 255, 255, 255, 255, 255,   40,  40,  40, 255, 255, 255, 255, 255,
    };
    Texture_OGL texture;
    texture.Create(4, 2, checker);

    // Interleaved pos(3)+UV(2) quad, drawn through the VBO wrapper.
    static const float vertices[] = {
        -0.6f, -0.4f, 0.0f, 0.0f, 0.0f,
         0.6f, -0.4f, 0.0f, 4.0f, 0.0f,
         0.6f,  0.4f, 0.0f, 4.0f, 2.0f,
        -0.6f,  0.4f, 0.0f, 0.0f, 2.0f,
    };
    static const unsigned short indices[] = { 0, 1, 2, 0, 2, 3 };
    MeshBuffer_OGL mesh;
    mesh.Upload(vertices, sizeof(vertices), indices, 6);

    bool running = true;
    float t = 0.0f;
    while (running)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT ||
                (event.type == SDL_KEYDOWN &&
                 (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_q)))
                running = false;
        }

        gfx.BeginScene();
        gfx.EnableZTest(false);
        gfx.EnableAlphaTest(false);
        gfx.EnableFog(false);
        gfx.SetZBias(0);
        gfx.Clear(3, ColorRGB(0.1f + 0.05f * t, 0.2f, 0.3f, 1.0f));
        glLoadIdentity();

        texture.Bind();
        mesh.Draw();
        gfx.DrawTestTriangle();

        const ColorRGB lineColor(1.0f, 1.0f, 0.2f, 1.0f);
        gfx.RenderLine2D(Vector2f(-0.9f, -0.9f), Vector2f(0.9f, -0.9f), lineColor);
        gfx.RenderTriangle2D(Vector2f(0.0f, 0.6f), Vector2f(-0.2f, 0.3f),
                             Vector2f(0.2f, 0.3f), lineColor);
        gfx.RenderQuad(Vector3f(-0.1f, -0.2f, 0.0f), Vector3f(-0.1f, -0.3f, 0.0f),
                       Vector3f(0.1f, -0.2f, 0.0f), Vector3f(0.1f, -0.3f, 0.0f), lineColor);

        gfx.Present();
        t += 0.05f;
        SDL_Delay(16);
    }

    return 0;
}

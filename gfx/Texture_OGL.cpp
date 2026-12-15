#include "Texture_OGL.h"
#include <algorithm>
#include "GfxInternal_OGL.h"

Texture_OGL::Texture_OGL() : m_Texture(0), m_Width(0), m_Height(0) {}

Texture_OGL::~Texture_OGL()
{
    Destroy();
}

bool Texture_OGL::Create(unsigned int width, unsigned int height, const void* rgba)
{
    if (!width || !height)
        return false;

    Destroy();
    glGenTextures(1, &m_Texture);
    glBindTexture(GL_TEXTURE_2D, m_Texture);
    // Only level zero is uploaded. Keep this texture complete when a later
    // render command selects a mipmapped minification filter.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, rgba);

    m_Width = width;
    m_Height = height;
    return true;
}

bool Texture_OGL::UpdateRGBA(unsigned int width, unsigned int height, const void* rgba)
{
    if (!width || !height || !rgba)
        return false;

    if (m_Texture && m_Width == width && m_Height == height)
    {
        glBindTexture(GL_TEXTURE_2D, m_Texture);
        if (m_WorldFiltered)
        {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, 0.f);
            m_WorldFiltered = false;
        }
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height,
                        GL_RGBA, GL_UNSIGNED_BYTE, rgba);
        return true;
    }
    return Create(width, height, rgba);
}

void Texture_OGL::Bind(unsigned int stage) const
{
    if (!m_Texture || stage >= 8)
        return;
    glActiveTexture(GL_TEXTURE0 + stage);
    glBindTexture(GL_TEXTURE_2D, m_Texture);
    if (g_GfxInternal_OGL)
        g_GfxInternal_OGL->ApplyTextureStageState(stage);
}

// Build lower-resolution levels once per static world texture. Movies and
// HUD uploads keep their base-only path. Bind() reapplies the stage filters,
// so select trilinear sampling after each bind, including cached textures.
void Texture_OGL::BindWorld(unsigned int stage)
{
    if (!m_Texture || stage >= 8)
        return;
    Bind(stage);
    if (!m_WorldFiltered)
    {
        static auto generate = reinterpret_cast<PFNGLGENERATEMIPMAPPROC>(
            SDL_GL_GetProcAddress("glGenerateMipmap"));
        if (!generate)
            return;
        int levels = 0;
        for (unsigned size = std::max(m_Width, m_Height); size > 1; size >>= 1)
            ++levels;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, levels);
        generate(GL_TEXTURE_2D);
        GLint lastWidth = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, levels, GL_TEXTURE_WIDTH, &lastWidth);
        if (!lastWidth)
        {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
            return;
        }
        if (SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic"))
        {
            GLfloat limit = 1.f;
            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &limit);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(limit, 8.f));
        }
        m_WorldFiltered = true;
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, 0.f);
}

void Texture_OGL::Destroy()
{
    m_WorldFiltered = false;
    if (m_Texture)
        glDeleteTextures(1, &m_Texture);
    m_Texture = 0;
    m_Width = m_Height = 0;
}

#include "MeshBuffer_Dx9.h"
#include "GfxInternal_Dx9.h"
#include "SkinnedMeshBuffer.h"

#include <cstring>

LPDIRECT3DVERTEXDECLARATION9 MeshBuffer_Dx9::StaticVertexDeclaration[4];
bool MeshBuffer_Dx9::StaticVertexDeclarationCreated;

MeshBuffer_Dx9::MeshBuffer_Dx9(void* a1, int a2) :
    MeshBuffer(static_cast<SkinnedMeshBuffer*>(a1)->m_Mesh, a2)
{
    MESSAGE_CLASS_CREATED(MeshBuffer_Dx9);

    //  @44BE80. The native constructor first chains into the
    //  MeshBuffer_Dx9(const void*, int) constructor (@4618D0) with the same
    //  source object, then initialises the two per-vertex skinning arrays and
    //  copies them out of the source:
    //      this+0x44 (short[]) <- source+0x44, count source+0x48
    //      this+0x54 (int[])   <- source+0x54, count source+0x58
    //  (@44BEBF-@44BF7E). @4618D0 belongs to the DirectX backend, which the
    //  Linux build does not compile; the base mesh/vertex/index buffer setup
    //  is done through MeshBuffer::MeshBuffer above instead. The object the port's Cloth passes is a
    //  SkinnedMeshBuffer, which does not model the native skinning containers,
    //  so there is nothing to copy and the fields are left empty. Known gap.
    field_44 = nullptr;
    field_48 = nullptr;
    field_50 = 0x5300;  //  Native: (flags & 0xFFF853FF) | 0x5300.
}

MeshBuffer_Dx9::~MeshBuffer_Dx9()
{
    MESSAGE_CLASS_DESTROYED(MeshBuffer_Dx9);
}

void MeshBuffer_Dx9::SetMeshDataAsCurrent() const
{
#ifndef PLATFORM_LINUX
    g_GfxInternal_Dx9->m_Direct3DDevice->SetStreamSource(0, m_VertexBuffer->m_Direct3DVertexBuffer, 0, m_VertexBuffer->m_Stride);
    g_GfxInternal_Dx9->SetVertexBuffer(m_VertexBuffer);

    g_GfxInternal_Dx9->m_Direct3DDevice->SetIndices(m_IndexBuffer->m_Direct3DIndexBuffer);
    g_GfxInternal_Dx9->SetIndexBuffer(m_IndexBuffer);
#endif
}

void MeshBuffer_Dx9::SWSkin()
{
    //  @462690: software skinning of the locked vertex buffer. The native code
    //  expects the XYZ|NORMAL|TEX1 layout (FVF 0x112) and silently skips any
    //  other format after logging an error.
    if (m_VertexBuffer->m_FVF != (D3DFVF_TEX1 | D3DFVF_NORMAL | D3DFVF_XYZ))
    {
        //  The original error string lives in the part of the image that was
        //  not recovered; keep the same behaviour (log and give up).
        debug("MeshBuffer_Dx9::SWSkin: unexpected vertex format!\n");
        return;
    }

#ifdef PLATFORM_LINUX
    //  The skinning pass reads the bone matrix palette from the D3D9 renderer
    //  (GfxInternal_Dx9::m_BoneMatrix). The OpenGL backend does not keep such a
    //  palette and skinned mesh buffers are not drawn through it, so there is
    //  nothing to skin here. The full pass is kept in the D3D9 build below.
    return;
#else
    //  The original object stores two 128-entry palettes of 4x4 matrices
    //  0x2000 bytes apart: the world-space bone matrices at object+0x5664 and
    //  the normal-transform copies at object+0x7664 (see GfxInternal_Dx9::
    //  SetBoneMatrix @44F640). In this port m_BoneMatrix is the first palette,
    //  so the second one starts 128 entries further in.
    const DirectX::XMMATRIX* const boneMatrices = g_GfxInternal_Dx9->m_BoneMatrix;

    char* const vertexBuffer = m_VertexBuffer->LockAndGetBufferPtr(VertexBuffer::MODE_READONLY);
    const int verticiesTotal = m_VertexBuffer->m_InitialVerticiesCapacity;

    for (int v = 0; v < verticiesTotal; ++v)
    {
        const Skin& skin = field_44[v];
        const int influencesTotal = field_48[v];

        float skinnedPosition[3] = { 0.f, 0.f, 0.f };
        float skinnedNormal[3] = { 0.f, 0.f, 0.f };

        //  The native loop applies influence 0 unconditionally (even when the
        //  influence count is zero) and then the remaining influences.
        int influence = 0;
        do
        {
            const int matrixIndex = skin.MatrixIndices[influence];
            const float weight = skin.Weights[influence];
            const float* const matrix = (const float*)&boneMatrices[matrixIndex];
            const float* const normalMatrix = (const float*)&boneMatrices[matrixIndex + 128];

            for (int component = 0; component < 3; ++component)
            {
                skinnedPosition[component] += weight *
                    (skin.Position.x * matrix[component] +
                     skin.Position.y * matrix[4 + component] +
                     skin.Position.z * matrix[8 + component] +
                     matrix[12 + component]);

                skinnedNormal[component] += weight *
                    (skin.Normal.x * normalMatrix[component] +
                     skin.Normal.y * normalMatrix[4 + component] +
                     skin.Normal.z * normalMatrix[8 + component] +
                     normalMatrix[12 + component]);
            }
        } while (++influence < influencesTotal);

        //  Output vertex: position (0x00), normal (0x0C), two texture
        //  coordinates (0x18), 0x20 bytes total.
        float* const vertex = (float*)(vertexBuffer + v * 0x20);
        vertex[0] = skinnedPosition[0];
        vertex[1] = skinnedPosition[1];
        vertex[2] = skinnedPosition[2];
        vertex[3] = skinnedNormal[0];
        vertex[4] = skinnedNormal[1];
        vertex[5] = skinnedNormal[2];
        memcpy(vertex + 6, &skin.TexCoord, sizeof(Vector2f));
    }

    m_VertexBuffer->UnlockBuffer();
#endif
}

char* MeshBuffer_Dx9::LockAndGetVertexBufferPtr(const int mode)
{
    return m_VertexBuffer->LockAndGetBufferPtr(mode);
}

void MeshBuffer_Dx9::ResetStreamSources()
{
#ifndef PLATFORM_LINUX
    g_GfxInternal_Dx9->m_Direct3DDevice->SetStreamSource(NULL, m_VertexBuffer->m_Direct3DVertexBuffer, NULL, m_VertexBuffer->m_Stride);
    g_GfxInternal_Dx9->SetVertexBuffer(m_VertexBuffer);

    g_GfxInternal_Dx9->m_Direct3DDevice->SetIndices(m_IndexBuffer->m_Direct3DIndexBuffer);
    g_GfxInternal_Dx9->SetIndexBuffer(m_IndexBuffer);
#endif
}

void MeshBuffer_Dx9::UnlockBuffers()
{
    if (m_VertexBuffer->m_LockMode)
        m_VertexBuffer->UnlockBuffer();

    if (m_IndexBuffer->m_LockMode)
        m_IndexBuffer->UnlockBuffer();
}

void MeshBuffer_Dx9::GetPositionFromVertexBuffer(Vector4f& outPos, const unsigned int vertexindex) const
{
    //  m_Stride is in bytes; index the vertex in bytes, then read
    //  float components at byte offsets 0/4/8 (previous code scaled
    //  by stride as float count and used float-unit component offsets).
    const char* const vertex = m_VertexBuffer->GetBufferPtr() +
        (size_t)m_VertexBuffer->m_Stride * vertexindex;
    outPos = { *(const float*)(vertex + 0), *(const float*)(vertex + 4), *(const float*)(vertex + 8), 0 };
}

void MeshBuffer_Dx9::GetNormalFromVertexBuffer(Vector4f& outNormal, const unsigned int vertexindex) const
{
    const char* const vertex = m_VertexBuffer->GetBufferPtr() +
        (size_t)m_VertexBuffer->m_Stride * vertexindex;
    outNormal = { *(const float*)(vertex + 12), *(const float*)(vertex + 16), *(const float*)(vertex + 20), 0 };
}

void MeshBuffer_Dx9::SetPositionAndNormal(const unsigned int vertexindex, const Vector3f& pos, const Vector3f& norm)
{
    char* const vertex = m_VertexBuffer->GetBufferPtr() +
        (size_t)m_VertexBuffer->m_Stride * vertexindex;

    *(Vector3f*)vertex = pos;
    *(Vector3f*)(vertex + sizeof(Vector3f)) = norm;
}

const unsigned short MeshBuffer_Dx9::GetFaceIndex(const unsigned int vertexindex) const
{
    return m_IndexBuffer->GetBufferPtr()[vertexindex];
}

void MeshBuffer_Dx9::LockDataBuffers(const int lockmode)
{
    m_VertexBuffer->LockAndGetBufferPtr(lockmode);
    m_IndexBuffer->LockAndGetBufferPtr(lockmode);
}

void MeshBuffer_Dx9::CreateStaticVertexDeclaration()
{
#ifndef PLATFORM_LINUX
    D3DVERTEXELEMENT9 Vert1[] =
    {
     { NULL, NULL, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, NULL },
     { NULL, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, NULL },
     { NULL, 24, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, NULL },
     { 1, NULL, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, NULL },
     D3DDECL_END()
    };

    g_GfxInternal_Dx9->m_Direct3DDevice->CreateVertexDeclaration(Vert1, &StaticVertexDeclaration[0]);

    D3DVERTEXELEMENT9 Vert2[] =
    {
     { NULL, NULL, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, NULL },
     { NULL, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, NULL },
     { NULL, 24, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 1 },
     { NULL, 28, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, NULL },
     { 1, NULL, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, NULL },
     D3DDECL_END()
    };

    g_GfxInternal_Dx9->m_Direct3DDevice->CreateVertexDeclaration(Vert2, &StaticVertexDeclaration[1]);

    D3DVERTEXELEMENT9 Vert3[] =
    {
     { NULL, NULL, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, NULL },
     { NULL, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, NULL },
     { NULL, 24, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, NULL },
     { NULL, 32, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1 },
     { 1, NULL, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, NULL },
     D3DDECL_END()
    };

    g_GfxInternal_Dx9->m_Direct3DDevice->CreateVertexDeclaration(Vert3, &StaticVertexDeclaration[2]);

    D3DVERTEXELEMENT9 Vert4[] =
    {
     { NULL, NULL, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, NULL },
     { NULL, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, NULL },
     { NULL, 24, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 1 },
     { NULL, 28, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, NULL },
     { NULL, 36, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1 },
     { 1, NULL, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, NULL },
     D3DDECL_END()
    };

    g_GfxInternal_Dx9->m_Direct3DDevice->CreateVertexDeclaration(Vert4, &StaticVertexDeclaration[3]);
#endif
}
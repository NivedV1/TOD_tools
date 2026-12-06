#include "MeshBuffer.h"
#include "Math.h"

#include <algorithm>
#include <cfloat>

#pragma message(TODO_IMPLEMENTATION)
MeshBuffer::MeshBuffer(Mesh* mutablemesh, const int a2)
{
    MESSAGE_CLASS_CREATED(MeshBuffer);

    m_Mesh = nullptr;
    m_VertexBuffer = nullptr;
    m_IndexBuffer = nullptr;

    m_Mesh = new Mesh(*mutablemesh);

    field_4 &= 0xFFFFFFF5;
    field_4 &= 0xFFFFE00F;

    FillFromMesh(*mutablemesh, a2);
}

MeshBuffer::~MeshBuffer()
{
    MESSAGE_CLASS_DESTROYED(MeshBuffer);
}

void MeshBuffer::FillFromMesh(const Mesh& mutablemesh, const int a2)
{
    if (!mutablemesh.m_FacesList.size())
        return;

    if (mutablemesh.m_Flags.TexCoordsLevel == 1)
        m_VertexBuffer = new VertexBuffer(mutablemesh.HasDiffuseFlag() ? 9 : 6, mutablemesh.m_FacesList.size(), a2);
    else
        m_VertexBuffer = new VertexBuffer(7, mutablemesh.m_FacesList.size(), a2);

    m_IndexBuffer = new IndexBuffer(mutablemesh.m_IndiciesList.size(), mutablemesh.m_IsTrianglesList == 1, a2);

    m_VertexBuffer->LockAndGetBufferPtr(VertexBuffer::LockMode::MODE_1);
    m_IndexBuffer->LockAndGetBufferPtr(1);

    float minCoords[3] = {FLT_MAX, FLT_MAX, FLT_MAX};
    float maxCoords[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};

    if (m_VertexBuffer->m_InitialVerticiesCapacity > 0)
    {
        const unsigned short vbstride = m_VertexBuffer->m_Stride;
        unsigned int offset = NULL;

        for (unsigned int i = 0; i < m_VertexBuffer->m_InitialVerticiesCapacity; ++i)
        {
            char* vb = m_VertexBuffer->GetBufferPtr() + offset;

            Vector4f facepos;
            Vector4f normalpos;
            mutablemesh.GetFacePositionByIndex(facepos, i);
            mutablemesh.GetNormaPositionByIndex(normalpos, i);

            minCoords[0] = std::min(minCoords[0], facepos.x);
            minCoords[1] = std::min(minCoords[1], facepos.y);
            minCoords[2] = std::min(minCoords[2], facepos.z);
            maxCoords[0] = std::max(maxCoords[0], facepos.x);
            maxCoords[1] = std::max(maxCoords[1], facepos.y);
            maxCoords[2] = std::max(maxCoords[2], facepos.z);

            //  Vertex layout is XYZ (3 floats) followed by NORMAL (3 floats), i.e. position at
            //  +0x00 and normal at +0x0c. The native loop writes the position, advances 12 bytes,
            //  then writes the normal (objdump @0x461273 and @0x461331); writing both to the same
            //  address would leave every vertex with the position overwritten by the normal.
            *(Vector3f*)vb = { facepos.x, facepos.y, facepos.z };
            vb += sizeof(Vector3f);

            *(Vector3f*)vb = { normalpos.x, normalpos.y, normalpos.z };
            vb += sizeof(Vector3f);

            if (mutablemesh.HasDiffuseFlag())
            {
                ColorRGB faceclr;
                mutablemesh.GetFaceColor(faceclr, i);

                if (mutablemesh.m_Flags.IsBGRColor)
                {
                    *(unsigned int*)vb = ((unsigned int)((faceclr.b + faceclr.g + faceclr.r) * 0.33333334 * 255.0) << 24) | 0xFFFFFF;
                    vb += sizeof(unsigned int);
                }
                else
                {
                    *(unsigned int*)vb = D3DCOLOR_DWORD(faceclr.r, faceclr.g, faceclr.b, faceclr.a);
                    vb += sizeof(unsigned int);
                }
            }

            if (mutablemesh.m_Flags.TexCoordsLevel)
            {
                //  The native loop count is the TexCoordsLevel field itself, capped at 2
                //  (objdump @0x461408: shr $3 / and $3 / cmp $2 / jge). Writing a fixed two
                //  coordinates would overrun the stride of a TEX1 vertex layout.
                unsigned int texCoordsTotal = mutablemesh.m_Flags.TexCoordsLevel;
                if (texCoordsTotal > 2)
                    texCoordsTotal = 2;

                for (unsigned int j = 0; j < texCoordsTotal; ++j)
                {
                    Vector2f texcoords;
                    mutablemesh.GetTexCoordByIndex(texcoords, i, (Mesh::TexCoord)j);

                    *(Vector2f*)vb = texcoords;
                    vb += sizeof(Vector2f);
                }
            }

            offset += vbstride;
        }
    }

    for (unsigned int i = 0; i < m_IndexBuffer->m_TotalIndicies; ++i)
        m_IndexBuffer->GetBufferPtr()[i] = mutablemesh.GetIndiciesListElementByIndex(i);

    m_VertexBuffer->UnlockBuffer();
    m_IndexBuffer->UnlockBuffer();

    //  REA evidence: ev_afde03014c45d5139c0a7234adb541ffa7808ca5200d17213aaa3452626b56e9
    //  (@461090, observed). Fill the adjacency/bounds vectors from the vertex extrema.
    const Math::MeshBounds bounds = Math::FinalizeMeshBounds(minCoords, maxCoords);
    field_24.x = bounds.center[0];
    field_24.y = bounds.center[1];
    field_24.z = bounds.center[2];
    field_24.a = bounds.radius;
    field_34.x = bounds.extent[0];
    field_34.y = bounds.extent[1];
    field_34.z = bounds.extent[2];
    field_34.a = 0.f;
}
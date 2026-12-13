#include "SkyBox.h"
#include "MeshBuffer.h"
#include "ModelAsset.h"
#include "Scene.h"
#include "GfxInternal.h"

EntityType* tSkyBox;
int* SkyBox::StaticMesh[5];
const SkyBox::SkyBoxMesh SkyBox::StaticMeshInfo[5] =
{
      {
     { {  1.0,  1.0, -1.0,  1.0 }, {  0.0,  0.0,  1.0,  0.0 } },
     { {  1.0,  1.0,  1.0,  1.0 }, {  0.0,  0.0,  1.0,  0.0 } },
     { {  0.0, -1.0,  1.0,  1.0 }, {  0.0,  0.0,  1.0,  1.0 } },
     { {  0.0, -1.0, -1.0, -1.0 }, { -1.0,  0.0,  0.0,  1.0 } }
      },
      {
     { {  1.0, -1.0, -1.0,  1.0 }, { -1.0,  0.0,  0.0,  0.0 } },
     { {  1.0, -1.0,  1.0,  1.0 }, { -1.0,  0.0,  0.0,  0.0 } },
     { {  0.0, -1.0,  1.0, -1.0 }, { -1.0,  0.0,  0.0,  1.0 } },
     { {  0.0,  1.0, -1.0, -1.0 }, {  0.0,  0.0, -1.0,  1.0 } }
      },
      {
     { {  1.0, -1.0, -1.0, -1.0 }, {  0.0,  0.0, -1.0,  0.0 } },
     { {  1.0, -1.0,  1.0, -1.0 }, {  0.0,  0.0, -1.0,  0.0 } },
     { {  0.0,  1.0,  1.0, -1.0 }, {  0.0,  0.0, -1.0,  1.0 } },
     { {  0.0,  1.0, -1.0,  1.0 }, {  1.0,  0.0,  0.0,  1.0 } }
      },
      {
     { {  1.0,  1.0, -1.0, -1.0 }, {  1.0,  0.0,  0.0,  0.0 } },
     { {  1.0,  1.0,  1.0, -1.0 }, {  1.0,  0.0,  0.0,  0.0 } },
     { {  0.0,  1.0,  1.0,  1.0 }, {  1.0,  0.0,  0.0,  1.0 } },
     { {  0.0, -1.0,  1.0,  1.0 }, {  0.0,  1.0,  0.0,  0.0 } }
      },
      {
     { {  0.0,  1.0,  1.0,  1.0 }, {  0.0,  1.0,  0.0,  1.0 } },
     { {  0.0,  1.0,  1.0, -1.0 }, {  0.0,  1.0,  0.0,  1.0 } },
     { {  1.0, -1.0,  1.0, -1.0 }, {  0.0,  1.0,  0.0,  0.0 } },
     { {  1.0,  0.0,  0.0,  0.0 }, {  0.0,  0.0,  0.0,  0.0 } }
      }
};
const int SkyBox::StaticMeshIndicies[7] =
{
    0, 1, 2, 0, 2, 3, -1
};

SkyBox::SkyBox() : Model()
{
    MESSAGE_CLASS_CREATED(SkyBox);

    //  Native pool memory starts zeroed; the port allocator does
    //  not, and Render's refresh path indexes the recorded matrix
    //  slot through this field before the first record if the
    //  dirty bit was cleared by an earlier bail-out.
    m_ModelMatrixIndex = 0;

    m_QuadTree->m_UserType = m_QuadTree->m_UserType & 0xFFFFFF | m_QuadTree->m_UserType & 0xFF000000 | 0x80000000;

    if (!StaticMesh[0])
        CreateStaticMesh();
}

SkyBox::~SkyBox()
{
    MESSAGE_CLASS_DESTROYED(SkyBox);

    for (unsigned int i = 0; i < 6; ++i)
        delete m_FrameBuffer[i];
}

void SkyBox::Render()
{
    //  @8F1E10: without a loaded model there is nothing to draw - release the
    //  sky frame buffer and bail out.
    if (!m_ModelRes.m_AssetPtr)
    {
        delete m_FrameBuffer[0];
        m_FrameBuffer[0] = nullptr;
        return;
    }

    //  @8F1E56: lazily allocate the frame buffer the sky is rendered into. The
    //  native size is 7 * ([asset+0x30] -> [+0x28]) + 0x1D entries, 0x44 and
    //  type 2; the field chain is a pivot/skinned-mesh count, reconstructed
    //  here from the pivot list. Bit 3 of the m_Id dword (first bit of
    //  m_Id._3) marks the buffer as needing its render commands recorded again.
    if (!m_FrameBuffer[0])
    {
        ModelAsset* modelAsset = m_ModelRes.GetAsset<ModelAsset>();
        const unsigned int pivots = modelAsset ? (unsigned int)modelAsset->m_PivotsList.size() : 0;

        m_FrameBuffer[0] = new FrameBuffer(pivots * 7 + 0x1d, 0x44, 2);
        m_Id._3 |= 1;

        if (!m_FrameBuffer[0])
        {
            g_GfxInternal->SetRenderBufferIsEmpty(true);
            return;
        }
    }

    //  @8F1EBC: identity matrix whose translation row is taken from the active
    //  camera (the native code pre-fills it with BuiltinType::Orient @9B70D4,
    //  which is (0,0,0,1), and adds the camera matrix' fourth row on top).
    DirectX::XMMATRIX modelMatrix = DirectX::XMMatrixIdentity();
    if (Scene::SceneInstance && Scene::SceneInstance->m_ActiveCamera)
    {
        DirectX::XMMATRIX cameraMatrix;
        Scene::SceneInstance->m_ActiveCamera->GetMatrix(cameraMatrix);
        modelMatrix.r[3] = cameraMatrix.r[3];
    }

    if (m_Id._3 & 1)
    {
        //  @8F1FBA: re-record the whole sky render pass.
        m_Id._3 &= ~1;

        m_FrameBuffer[0]->Reset();
        m_ModelMatrixIndex = (int)m_FrameBuffer[0]->SubmitSetModelMatrixCommand(modelMatrix);

        m_FrameBuffer[0]->SubmitEnableZWriteCommand(false);
        m_FrameBuffer[0]->SubmitEnableZTestCommand(false);
        m_FrameBuffer[0]->SubmitEnableLightingCommand(true);
        m_FrameBuffer[0]->SubmitEnableLightingCommand(false);
        m_FrameBuffer[0]->SubmitSetTextureAddressModeCommand(1, 0);
        m_FrameBuffer[0]->SubmitSetCullModeCommand(0);

        for (int i = 0; i < 5; ++i)
        {
            //  @8F2010: the native texture lookup is @856EC0, an import thunk
            //  with no recoverable body. Use the closest ported equivalent,
            //  ModelAsset::GetPivotMeshTexture, with the same leading
            //  (pivot 0, mesh i, texture set 0) arguments.
            Texture* texture = nullptr;
            ModelAsset* modelAsset = m_ModelRes.GetAsset<ModelAsset>();
            if (modelAsset && modelAsset->m_PivotsList.size() &&
                modelAsset->m_PivotsList[0].m_SkinnedMeshesList.size() > (size_t)i)
            {
                texture = modelAsset->GetPivotMeshTexture(0, i, 0);
            }

            m_FrameBuffer[0]->SubmitSetCurrentTextureCommand(texture, 0);
            m_FrameBuffer[0]->SubmitRenderMeshBufferCommand_1((MeshBuffer_Dx9*)StaticMesh[i]);
        }

        m_FrameBuffer[0]->SubmitSetTextureAddressModeCommand(0, 0);
        m_FrameBuffer[0]->_436BF0();
    }
    else
    {
        //  @8F2050: the recorded pass is still valid - only refresh the model
        //  matrix it stored, unless the render buffer was invalidated.
        if (!m_FrameBuffer[0]->_436030())
        {
            m_Id._3 |= 1;
            return;
        }

        m_FrameBuffer[0]->UpdateMatrixAtIndex(modelMatrix, m_ModelMatrixIndex);
        m_FrameBuffer[0]->_431510();
    }

    //  @8F2085: hand the sky buffer over to the scene renderer.
    m_FrameBuffer[0]->_436040(0, 0.f);
    g_GfxInternal->SetClearFlagsForBufferIndex(2, 0);
}

void SkyBox::Register()
{
    tSkyBox = new EntityType("SkyBox");
    tSkyBox->InheritFrom(tModel);
    tSkyBox->SetCreator((CREATOR)Create);

    tSkyBox->PropagateProperties();
}

void SkyBox::CreateStaticMesh() const
{
    //  @8F20B0: build the five static sky quads. Each 0x80-byte block of
    //  StaticMeshInfo holds four 8-float vertex records laid out as
    //  { vPrev, x, y, z, nx, ny, nz, u }. The native loop walks a pointer over
    //  the table and reads the eight floats *ending* at the current record, so
    //  a vertex takes (x,y,z, nx,ny,nz, u) from its record and v from the next
    //  record's leading vPrev. The first vertex of the first quad reads the
    //  record preceding the table; it is the missing (-1,-1,1) corner of the
    //  +Z face and is reconstructed below (its vPrev is never read).
    const float* const table = (const float*)StaticMeshInfo;
    const float firstVertexRecord[8] = { 0.f, -1.f, -1.f, 1.f, 0.f, 0.f, 1.f, 1.f };

    for (int meshIndex = 0; meshIndex < 5; ++meshIndex)
    {
        //  Native @8F20D0 pushes 1,0,0 => Mesh(0, false, 1): triangle
        //  strip off, no diffuse, TexCoordsLevel=1 so FillFromMesh
        //  picks the TEX1 layout (decl 6) and writes the AddVertex
        //  UVs. The transposed (1,false,0) picked TEX2 (decl 7) and
        //  skipped the UV writes, leaving garbage texcoords -> the
        //  skybox texture striping seen in mission frames.
        Mesh mesh(0, false, 1);

        for (int vertexIndex = 0; vertexIndex < 4; ++vertexIndex)
        {
            const int recordIndex = meshIndex * 4 + vertexIndex;
            const float* const record = recordIndex ? &table[(recordIndex - 1) * 8] : firstVertexRecord;
            const float* const nextRecord = &table[recordIndex * 8];

            //  @8F20EB: the first two vertices of the first four meshes take
            //  their Y and V scales from @9B6634/@9D2EE0 instead of @9B33EC.
            //  Those floats live in the truncated data section; the unit-cube
            //  geometry of the table is only consistent with 1.0 for all three.
            const float scaleY = 1.f;
            const float scaleV = 1.f;

            mesh.AddVertex(vertexIndex,
                { record[1], record[2] * scaleY, record[3] },
                { record[4], record[5], record[6] },
                { record[7], nextRecord[0] * scaleV });
        }

        for (int index = 0; index < 6; ++index)
            mesh.SetVertexIndex(index, (unsigned short)StaticMeshIndicies[index]);

        StaticMesh[meshIndex] = (int*)new MeshBuffer(&mesh, 0);
    }
}

SkyBox* SkyBox::Create(AllocatorIndex)
{
    return new SkyBox;
}
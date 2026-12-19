// Linux implementation of the FrameBuffer members that do not depend on the
// Direct3D executor. FrameBuffer::CmdCall and ExecuteRenderCommand live in
// GfxInternal_Engine_Linux.cpp because the Dx9 executor is not compiled.
#include "FrameBuffer.h"
#include "GfxInternal.h"

int FrameBuffer::_A08704[57] =
{
    0, 1, 0, 2, 1, 3, 1, 4, 1, 5, 0, 6, 2, 7, 0, 8, 1, 9,
    1, 10, 1, 11, 1, 12, 1, 13, 2, 14, 1, 15, 1, 16,
    1, 17, 1, 18, 1, 19, 2, 20, 2, 21, 1, 22, 1, 23,
    2, 24, 2, 25, 1, 26, 1, 27, 1, 2
};

FrameBuffer::FrameBuffer(unsigned int a1, unsigned char a2, unsigned int a3)
{
    MESSAGE_CLASS_CREATED(FrameBuffer);

    m_Flags.m_FlagBits._6 = a2;

    m_RenderBuffer[0] = { a1,   m_Flags.m_FlagBits._6 ? RENDERLIST : DEFAULT };
    m_RenderBuffer[1] = { 0,    m_Flags.m_FlagBits._6 ? RENDERLIST : DEFAULT };
    m_RenderBuffer[2] = { 0,    m_Flags.m_FlagBits._6 ? RENDERLIST : DEFAULT };

    //  Flag derivation from the a2 mode byte (native @436B00: the word
    //  at +0x10 is masked through [0x12AF000] via the 0x6315DD hop, then
    //  ORed with 0x4B00; the mask value itself is runtime-resolved, so
    //  the port keeps the pre-mask derivation made explicit):
    //    _3 = a2 bit3, _0 = NOT a2 bit0,
    //    _2 = a2 bit2 OR _3, _1 = a2 bit1 OR NOT _2.
    //  (Algebraically identical to the previous opaque expressions;
    //  keep in sync with TOD1/FrameBuffer.cpp.)
    m_Flags.m_FlagBits._3 = (a2 & 8) != 0;
    m_Flags.m_FlagBits._0 = (a2 & 1) == 0;
    m_Flags.m_FlagBits._2 = ((a2 & 4) != 0) || m_Flags.m_FlagBits._3;
    m_Flags.m_FlagBits._1 = ((a2 & 2) != 0) || !m_Flags.m_FlagBits._2;
    m_Flags.m_FlagBits._4 = 0;
    m_Flags.m_FlagBits._5 = 0;

    memset(&m_CommandsBits, NULL, sizeof(m_CommandsBits));
    field_54 = 0;
    field_58 = NULL;
}

FrameBuffer::~FrameBuffer()
{
    MESSAGE_CLASS_DESTROYED(FrameBuffer);

    //  Params buffers are allocator-owned (Allocate_A malloc in
    //  RenderList); release through the allocator, not delete[]
    //  (alloc-dealloc mismatch corrupts glibc heap metadata;
    //  ASan tod/ASan-driven run + teardown abort).
    if (m_RenderBuffer[2].m_ParamsArray != RenderList::Buffer)
        MemoryManager::ReleaseMemory(m_RenderBuffer[2].m_ParamsArray, false);

    if (m_RenderBuffer[1].m_ParamsArray != RenderList::Buffer)
        MemoryManager::ReleaseMemory(m_RenderBuffer[1].m_ParamsArray, false);

    if (m_RenderBuffer[0].m_ParamsArray != RenderList::Buffer)
        MemoryManager::ReleaseMemory(m_RenderBuffer[0].m_ParamsArray, false);
}

void FrameBuffer::_436040(const int a1, const float a2)
{
    // A second submission before presentation would link this buffer to itself.
    if (m_Flags.m_FlagBits._5)
        return;
    field_54 = a2;
    field_58 = g_GfxInternal->_41F8F0(this, a1);
    m_Flags.m_FlagBits._5 = 1;
}

void FrameBuffer::_436BF0()
{
}

void FrameBuffer::Reset()
{
    m_Flags.m_FlagBits._4 = 0;

    m_RenderBuffer[1].m_CurrentParamIndex = 0;
    m_RenderBuffer[1].m_PrevParamIndex = 0;

    m_RenderBuffer[0].m_CurrentParamIndex = 0;
    m_RenderBuffer[0].m_PrevParamIndex = 0;

    m_RenderBuffer[2].m_CurrentParamIndex = 0;
    m_RenderBuffer[2].m_PrevParamIndex = 0;

    memset(&m_CommandsBits, NULL, sizeof(m_CommandsBits));
    m_LightsList.clear();
}

void FrameBuffer::SubmitSetOpacityCommand(const float opacity, short* a2)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_SETOPACITY);

    if (a2)
        *a2 = m_RenderBuffer[0].m_CurrentParamIndex;

    m_RenderBuffer[0].push_back(opacity);

    m_CommandsBits.Opacity = _A08704[36] == 1;
}

void FrameBuffer::SubmitEnableAlphaTestCommand(const bool alphatest)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_ENABLEALPHATEST);
    m_RenderBuffer[0].push_back(alphatest != false);

    m_CommandsBits.EnableAlphaTest = _A08704[54] == 1;
}

//  Purpose: record the alpha-test threshold command (native
//  @433BB0; Linux counterpart of TOD1/FrameBuffer.cpp, previously
//  missing here -- TextBox::Render's 3D branch submits it).
void FrameBuffer::SubmitSetAlphaThreshholdCommand(const float threshhold)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_SETALPHATESTTHRESHHOLD);
    m_RenderBuffer[0].push_back(threshhold);

    m_CommandsBits.SetAlphaTestThreshold = _A08704[52] == 1;
}

void FrameBuffer::SubmitEnableLightingCommand(const bool lighting)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_ENABLELIGHTING);
    m_RenderBuffer[0].push_back(lighting != false);

    m_CommandsBits.EnableLighting = _A08704[12] == 1;
}

//  Purpose: record a per-light enable/disable command (native
//  @436C90; Linux counterpart of the Dx9 implementation in
//  TOD1/FrameBuffer.cpp, previously missing here -- the
//  @880E70/@880EE0 light-list helpers submit it).
void FrameBuffer::SubmitEnableLightCommand(int* light, const bool enabled)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_ENABLELIGHT);
    m_RenderBuffer[0].push_back((int)light);
    m_RenderBuffer[0].push_back(enabled != false);

    if (_A08704[14] == 1)
        m_LightsList.push_back(light);
}

//  Purpose: record the axis-align state command (native
//  @433CB0; Linux counterpart of the Dx9 implementation in
//  TOD1/FrameBuffer.cpp, previously missing here).
void FrameBuffer::SubmitSetAxisAlignCommand(const int alignment)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_SETAXISALIGN);
    m_RenderBuffer[0].push_back(alignment);
}

void FrameBuffer::SubmitEnableAlphaChannelCommand(const bool alphachannel)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_ENABLEALPHACHANNEL);
    m_RenderBuffer[0].push_back(alphachannel != false);

    m_CommandsBits.AlphaChannel = _A08704[50] == 1;
}

void FrameBuffer::SubmitSetBlendModeCommand(const int blendmode)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_SETBLENDMODE);
    m_RenderBuffer[0].push_back(blendmode);

    m_CommandsBits.BlendMode = _A08704[34] == 1;
}

void FrameBuffer::SubmitSetZBiasCommand(const int zbias)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_SETZBIAS);
    m_RenderBuffer[0].push_back(zbias);

    m_CommandsBits.ZBias = _A08704[30] == 1;
}

void FrameBuffer::SubmitEnableZTestCommand(const bool ztest)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_ENABLEZTEST);
    m_RenderBuffer[0].push_back(ztest != false);

    m_CommandsBits.ZTest = _A08704[20] == 1;
}

void FrameBuffer::SubmitSetTextureAddressModeCommand(const int a1, const int a2)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_SETTEXTUREADDRESSMODE);
    m_RenderBuffer[0].push_back(a2);
    m_RenderBuffer[0].push_back(a1);

    m_CommandsBits.TextureAddressMode = _A08704[46] == 1;
}

void FrameBuffer::SubmitEnableMipMappingCommand(const bool mipmapping)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_ENABLEMIPMAPPING);
    m_RenderBuffer[0].push_back(mipmapping != false);

    m_CommandsBits.MipMapping = _A08704[44] == 1;
}

void FrameBuffer::SubmitRenderVertexBufferCommand(const void* vb, const int a2, const int a3)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERVERTEXBUFFER);
    m_RenderBuffer[0].push_back(vb);
    m_RenderBuffer[0].push_back(a2);
    m_RenderBuffer[0].push_back(a3);
}

//  Purpose: record a fullscreen-texture draw (Dx9 @4320E0) -- the
//  command word plus the texture pointer, consumed by the Linux
//  executor's CMD_RENDERFULLSCREENTEXTURE case (centred display quad).
void FrameBuffer::SubmitRenderFullscreenTextureCommand(Texture* tex)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERFULLSCREENTEXTURE);
    m_RenderBuffer[0].push_back(tex);
}

void FrameBuffer::SubmitRenderTexturedQuad2D_1Command(const Texture* tex, const Vector2f& top, const Vector2f& bottom, const ColorRGB& clr)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERTEXTUREDQUAD2D_1);

    m_RenderBuffer[0].push_back(tex);

    m_RenderBuffer[0].push_back(top.x);
    m_RenderBuffer[0].push_back(top.y);

    m_RenderBuffer[0].push_back(bottom.x);
    m_RenderBuffer[0].push_back(bottom.y);

    m_RenderBuffer[0].push_back(clr.r);
    m_RenderBuffer[0].push_back(clr.g);
    m_RenderBuffer[0].push_back(clr.b);
    m_RenderBuffer[0].push_back(clr.a);
}

void FrameBuffer::SubmitRenderQuad2D_Command(const Vector2f& topleft, const Vector2f& bottomleft, const Vector2f& topright, const Vector2f& bottomright, const ColorRGB& clr)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERQUAD2D);

    m_RenderBuffer[0].push_back(topleft.x);
    m_RenderBuffer[0].push_back(topleft.y);

    m_RenderBuffer[0].push_back(bottomleft.x);
    m_RenderBuffer[0].push_back(bottomleft.y);

    m_RenderBuffer[0].push_back(topright.x);
    m_RenderBuffer[0].push_back(topright.y);

    m_RenderBuffer[0].push_back(bottomright.x);
    m_RenderBuffer[0].push_back(bottomright.y);

    m_RenderBuffer[0].push_back(clr.r);
    m_RenderBuffer[0].push_back(clr.g);
    m_RenderBuffer[0].push_back(clr.b);
    m_RenderBuffer[0].push_back(clr.a);
}

void FrameBuffer::SubmitRenderTexturedQuad2D_3Command(const Texture* tex, const Vector2f& topleft, const Vector2f& bottomleft, const Vector2f& topright, const Vector2f& bottomright, const Vector2f& a6, const Vector2f& a7, const Vector2f& a8, const Vector2f& a9, const ColorRGB& clr)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERTEXTUREDQUAD2D_3);

    m_RenderBuffer[0].push_back(tex);

    m_RenderBuffer[0].push_back(topleft.x);
    m_RenderBuffer[0].push_back(topleft.y);

    m_RenderBuffer[0].push_back(bottomleft.x);
    m_RenderBuffer[0].push_back(bottomleft.y);

    m_RenderBuffer[0].push_back(topright.x);
    m_RenderBuffer[0].push_back(topright.y);

    m_RenderBuffer[0].push_back(bottomright.x);
    m_RenderBuffer[0].push_back(bottomright.y);

    m_RenderBuffer[0].push_back(a6.x);
    m_RenderBuffer[0].push_back(a6.y);

    m_RenderBuffer[0].push_back(a7.x);
    m_RenderBuffer[0].push_back(a7.y);

    m_RenderBuffer[0].push_back(a8.x);
    m_RenderBuffer[0].push_back(a8.y);

    m_RenderBuffer[0].push_back(a9.x);
    m_RenderBuffer[0].push_back(a9.y);

    m_RenderBuffer[0].push_back(clr.r);
    m_RenderBuffer[0].push_back(clr.g);
    m_RenderBuffer[0].push_back(clr.b);
    m_RenderBuffer[0].push_back(clr.a);
}

//  Purpose: record a 2D textured quad with per-corner colours
//  (native @4323A0, SecuROM-thunk entry; push order matches the
//  CMD_RENDERTEXTUREDQUAD2D_4 execution case: tex, 4 corners,
//  4 UVs, 4 colours). Sprite's 2D render helper submits through
//  this when its corner colours differ.
void FrameBuffer::SubmitRenderTexturedQuad2D_4Command(const Texture* tex, const Vector2f& topleft, const Vector2f& bottomleft, const Vector2f& topright, const Vector2f& bottomright, const Vector2f& a6, const Vector2f& a7, const Vector2f& a8, const Vector2f& a9, const ColorRGB& clr1, const ColorRGB& clr2, const ColorRGB& clr3, const ColorRGB& clr4)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERTEXTUREDQUAD2D_4);

    m_RenderBuffer[0].push_back(tex);

    m_RenderBuffer[0].push_back(topleft.x);
    m_RenderBuffer[0].push_back(topleft.y);

    m_RenderBuffer[0].push_back(bottomleft.x);
    m_RenderBuffer[0].push_back(bottomleft.y);

    m_RenderBuffer[0].push_back(topright.x);
    m_RenderBuffer[0].push_back(topright.y);

    m_RenderBuffer[0].push_back(bottomright.x);
    m_RenderBuffer[0].push_back(bottomright.y);

    m_RenderBuffer[0].push_back(a6.x);
    m_RenderBuffer[0].push_back(a6.y);

    m_RenderBuffer[0].push_back(a7.x);
    m_RenderBuffer[0].push_back(a7.y);

    m_RenderBuffer[0].push_back(a8.x);
    m_RenderBuffer[0].push_back(a8.y);

    m_RenderBuffer[0].push_back(a9.x);
    m_RenderBuffer[0].push_back(a9.y);

    m_RenderBuffer[0].push_back(clr1.r);
    m_RenderBuffer[0].push_back(clr1.g);
    m_RenderBuffer[0].push_back(clr1.b);
    m_RenderBuffer[0].push_back(clr1.a);

    m_RenderBuffer[0].push_back(clr2.r);
    m_RenderBuffer[0].push_back(clr2.g);
    m_RenderBuffer[0].push_back(clr2.b);
    m_RenderBuffer[0].push_back(clr2.a);

    m_RenderBuffer[0].push_back(clr3.r);
    m_RenderBuffer[0].push_back(clr3.g);
    m_RenderBuffer[0].push_back(clr3.b);
    m_RenderBuffer[0].push_back(clr3.a);

    m_RenderBuffer[0].push_back(clr4.r);
    m_RenderBuffer[0].push_back(clr4.g);
    m_RenderBuffer[0].push_back(clr4.b);
    m_RenderBuffer[0].push_back(clr4.a);
}

//  Purpose: record a 3D textured quad with one colour (push
//  order matches the CMD_RENDERTEXTUREDQUAD_2 execution case:
//  tex, 4 corners, 4 UVs, colour). Sprite's 3D render helper
//  submits through this when its corner colours are uniform.
void FrameBuffer::SubmitRenderTexturedQuad_2Command(const Texture* tex, const Vector3f& v1, const Vector3f& v2, const Vector3f& v3, const Vector3f& v4, const Vector2f& a5, const Vector2f& a6, const Vector2f& a7, const Vector2f& a8, const ColorRGB& clr)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERTEXTUREDQUAD_2);

    m_RenderBuffer[0].push_back(tex);

    m_RenderBuffer[0].push_back(v1.x);
    m_RenderBuffer[0].push_back(v1.y);
    m_RenderBuffer[0].push_back(v1.z);

    m_RenderBuffer[0].push_back(v2.x);
    m_RenderBuffer[0].push_back(v2.y);
    m_RenderBuffer[0].push_back(v2.z);

    m_RenderBuffer[0].push_back(v3.x);
    m_RenderBuffer[0].push_back(v3.y);
    m_RenderBuffer[0].push_back(v3.z);

    m_RenderBuffer[0].push_back(v4.x);
    m_RenderBuffer[0].push_back(v4.y);
    m_RenderBuffer[0].push_back(v4.z);

    m_RenderBuffer[0].push_back(a5.x);
    m_RenderBuffer[0].push_back(a5.y);

    m_RenderBuffer[0].push_back(a6.x);
    m_RenderBuffer[0].push_back(a6.y);

    m_RenderBuffer[0].push_back(a7.x);
    m_RenderBuffer[0].push_back(a7.y);

    m_RenderBuffer[0].push_back(a8.x);
    m_RenderBuffer[0].push_back(a8.y);

    m_RenderBuffer[0].push_back(clr.r);
    m_RenderBuffer[0].push_back(clr.g);
    m_RenderBuffer[0].push_back(clr.b);
    m_RenderBuffer[0].push_back(clr.a);
}

//  Purpose: record a 3D textured quad with per-corner colours
//  (push order matches the CMD_RENDERTEXTUREDQUAD_3 execution
//  case: tex, 4 corners, 4 UVs, 4 colours). Sprite's 3D render
//  helper submits through this when its corner colours differ.
void FrameBuffer::SubmitRenderTexturedQuad_3Command(const Texture* tex, const Vector3f& v1, const Vector3f& v2, const Vector3f& v3, const Vector3f& v4, const Vector2f& a5, const Vector2f& a6, const Vector2f& a7, const Vector2f& a8, const ColorRGB& clr1, const ColorRGB& clr2, const ColorRGB& clr3, const ColorRGB& clr4)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERTEXTUREDQUAD_3);

    m_RenderBuffer[0].push_back(tex);

    m_RenderBuffer[0].push_back(v1.x);
    m_RenderBuffer[0].push_back(v1.y);
    m_RenderBuffer[0].push_back(v1.z);

    m_RenderBuffer[0].push_back(v2.x);
    m_RenderBuffer[0].push_back(v2.y);
    m_RenderBuffer[0].push_back(v2.z);

    m_RenderBuffer[0].push_back(v3.x);
    m_RenderBuffer[0].push_back(v3.y);
    m_RenderBuffer[0].push_back(v3.z);

    m_RenderBuffer[0].push_back(v4.x);
    m_RenderBuffer[0].push_back(v4.y);
    m_RenderBuffer[0].push_back(v4.z);

    m_RenderBuffer[0].push_back(a5.x);
    m_RenderBuffer[0].push_back(a5.y);

    m_RenderBuffer[0].push_back(a6.x);
    m_RenderBuffer[0].push_back(a6.y);

    m_RenderBuffer[0].push_back(a7.x);
    m_RenderBuffer[0].push_back(a7.y);

    m_RenderBuffer[0].push_back(a8.x);
    m_RenderBuffer[0].push_back(a8.y);

    m_RenderBuffer[0].push_back(clr1.r);
    m_RenderBuffer[0].push_back(clr1.g);
    m_RenderBuffer[0].push_back(clr1.b);
    m_RenderBuffer[0].push_back(clr1.a);

    m_RenderBuffer[0].push_back(clr2.r);
    m_RenderBuffer[0].push_back(clr2.g);
    m_RenderBuffer[0].push_back(clr2.b);
    m_RenderBuffer[0].push_back(clr2.a);

    m_RenderBuffer[0].push_back(clr3.r);
    m_RenderBuffer[0].push_back(clr3.g);
    m_RenderBuffer[0].push_back(clr3.b);
    m_RenderBuffer[0].push_back(clr3.a);

    m_RenderBuffer[0].push_back(clr4.r);
    m_RenderBuffer[0].push_back(clr4.g);
    m_RenderBuffer[0].push_back(clr4.b);
    m_RenderBuffer[0].push_back(clr4.a);
}

void FrameBuffer::SubmitSetFogPropertiesCommand(const int fogtype, const ColorRGB& fogcolor, const float fogstart, const float fogend, const float fogdensity)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_SETFOGPROPERTIES);
    m_RenderBuffer[0].push_back(fogtype);
    m_RenderBuffer[0].push_back(fogcolor.r);
    m_RenderBuffer[0].push_back(fogcolor.g);
    m_RenderBuffer[0].push_back(fogcolor.b);
    m_RenderBuffer[0].push_back(fogcolor.a);
    m_RenderBuffer[0].push_back(fogstart);
    m_RenderBuffer[0].push_back(fogend);

    m_CommandsBits.FogProperties = _A08704[24] == 1;
}

void FrameBuffer::SubmitEnableFogCommand(const bool enabled)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_ENABLEFOG);
    m_RenderBuffer[0].push_back(enabled != false);

    m_CommandsBits.Fog = _A08704[22] == 1;
}

//  Command emitters used by the ported SkyBox/MockupBox render paths. Bodies
//  mirror the Direct3D implementations in TOD1/FrameBuffer.cpp (not compiled
//  on this platform), which is why they live here on Linux.

unsigned int FrameBuffer::SubmitSetModelMatrixCommand(const DirectX::XMMATRIX& mat)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_SETMODELMATRIX);
    unsigned int ret = m_RenderBuffer[0].m_CurrentParamIndex;
    m_RenderBuffer[0].PushModelMatrix(mat);

    m_CommandsBits.ModelMatrix = _A08704[0] == 1;

    return ret;
}

void FrameBuffer::SubmitSetCurrentTextureCommand(const Texture* tex, const int stage)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_SETCURRENTTEXTURE);
    m_RenderBuffer[0].push_back(tex);
    m_RenderBuffer[0].push_back(stage);

    *(unsigned char*)&m_CommandsBits ^= (*(unsigned char*)&m_CommandsBits ^ (unsigned char)(2 * (_A08704[1] == 1))) & 2;
}

void FrameBuffer::SubmitEnableZWriteCommand(const bool zwrite)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_ENABLEZWRITE);
    m_RenderBuffer[0].push_back(zwrite);

    m_CommandsBits.ZWrite = _A08704[18] == 1;
}

void FrameBuffer::SubmitSetCullModeCommand(const int cullmode)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_SETCULLMODE);
    m_RenderBuffer[0].push_back(cullmode);

    m_CommandsBits.CullMode = _A08704[28] == 1;
}

//  Remaining command emitters referenced by the ported TOD1 render code.
//  Copied from the Direct3D implementation in TOD1/FrameBuffer.cpp, which is
//  not compiled on this platform.

bool FrameBuffer::_436030()
{
    m_Flags.m_FlagBits._4 = 0;
    return true;
}

void FrameBuffer::_431510()
{
    m_Flags.m_FlagBits._4 = 1;
}

void FrameBuffer::UpdateMatrixAtIndex(const DirectX::XMMATRIX& mat, const unsigned int index)
{
    m_RenderBuffer[0].PushMatrix(mat, index);
}

void FrameBuffer::SubmitSetEnvironmentMapCoefCommand(const float coeff)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_SETENVIRONMENTMAPCOEF);
    m_RenderBuffer[0].push_back(coeff);

    m_CommandsBits.EnvironmentMapCoef = _A08704[6] == 1;
}

void FrameBuffer::SubmitRenderMeshBufferCommand(void* meshbuffer, const float opacity)
{
    SubmitSetOpacityCommand(opacity, nullptr);

    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERMESHBUFFER);
    m_RenderBuffer[0].push_back((int)meshbuffer);
}

void FrameBuffer::SubmitRenderMeshBufferCommand_1(const MeshBuffer_Dx9* mesh)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERMESHBUFFER);
    m_RenderBuffer[0].push_back(mesh);
}

void FrameBuffer::SubmitRenderSkinnedMeshBufferCommand(const SkinnedMeshBuffer* skinnedmeshbuf)
{
    //  Purpose: record a skinned-mesh draw (native @432D70) into
    //  this frame buffer list; the Linux executor draws
    //  skinnedmeshbuf->m_MeshBuffer as an indexed mesh. Mirrors
    //  the Dx9 body in TOD1/FrameBuffer.cpp.
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERSKINNEDMESHBUFFER);
    m_RenderBuffer[0].push_back(skinnedmeshbuf);
}

void FrameBuffer::SubmitBeginTextCommand(const int textlen, const void* textprop, const Vector4f& textdimens)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_BEGINTEXT);

    m_RenderBuffer[0].push_back(textlen);
    m_RenderBuffer[0].push_back(textprop);

    m_RenderBuffer[0].push_back(textdimens.x);
    m_RenderBuffer[0].push_back(textdimens.y);
    m_RenderBuffer[0].push_back(textdimens.z);
    m_RenderBuffer[0].push_back(textdimens.a);
}

void FrameBuffer::SubmitRenderTextCommand(const Vector2f& topleft, const Vector2f& bottomleft, const Vector2f& topright, const Vector2f& bottomright, const bool a5)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERTEXT);

    m_RenderBuffer[0].push_back(topleft.x);
    m_RenderBuffer[0].push_back(topleft.y);

    m_RenderBuffer[0].push_back(bottomleft.x);
    m_RenderBuffer[0].push_back(bottomleft.y);

    m_RenderBuffer[0].push_back(topright.x);
    m_RenderBuffer[0].push_back(topright.y);

    m_RenderBuffer[0].push_back(bottomright.x);
    m_RenderBuffer[0].push_back(bottomright.y);

    m_RenderBuffer[0].push_back(static_cast<int>(a5));
}

void FrameBuffer::SubmitRenderText2Command(const Vector2f& p1, const Vector2f& p2, const Vector2f& p3, const Vector2f& p4, const Vector2f& p5, const Vector2f& p6, const Vector2f& p7, const Vector2f& p8, const bool a9)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERTEXT2);

    m_RenderBuffer[0].push_back(p1.x);
    m_RenderBuffer[0].push_back(p1.y);

    m_RenderBuffer[0].push_back(p2.x);
    m_RenderBuffer[0].push_back(p2.y);

    m_RenderBuffer[0].push_back(p3.x);
    m_RenderBuffer[0].push_back(p3.y);

    m_RenderBuffer[0].push_back(p4.x);
    m_RenderBuffer[0].push_back(p4.y);

    m_RenderBuffer[0].push_back(p5.x);
    m_RenderBuffer[0].push_back(p5.y);

    m_RenderBuffer[0].push_back(p6.x);
    m_RenderBuffer[0].push_back(p6.y);

    m_RenderBuffer[0].push_back(p7.x);
    m_RenderBuffer[0].push_back(p7.y);

    m_RenderBuffer[0].push_back(p8.x);
    m_RenderBuffer[0].push_back(p8.y);

    m_RenderBuffer[0].push_back(static_cast<int>(a9));
}

void FrameBuffer::SubmitEnableEnvironmentMapCommand(const bool enabled)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_ENABLEENVIRONMENTMAP);
    m_RenderBuffer[0].push_back(enabled != false);

    m_CommandsBits.EnvironmentMap = _A08704[4] = 1;
}

void FrameBuffer::SubmitBeginShadowCommand(Texture* tex)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_BEGINSHADOW);
    m_RenderBuffer[0].push_back(tex);
}

void FrameBuffer::SubmitRenderShadowCommand(const Vector4f& pos1, const Vector4f& pos2, const Vector4f& pos3, const Vector2f& uv1, const Vector2f& uv2, const Vector2f& uv3, const float rot1, const float rot2, const float rot3)
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_RENDERSHADOW);

    m_RenderBuffer[0].push_back(pos1.x);
    m_RenderBuffer[0].push_back(pos1.y);
    m_RenderBuffer[0].push_back(pos1.z);

    m_RenderBuffer[0].push_back(pos2.x);
    m_RenderBuffer[0].push_back(pos2.y);
    m_RenderBuffer[0].push_back(pos2.z);

    m_RenderBuffer[0].push_back(pos3.x);
    m_RenderBuffer[0].push_back(pos3.y);
    m_RenderBuffer[0].push_back(pos3.z);

    m_RenderBuffer[0].push_back(uv1.x);
    m_RenderBuffer[0].push_back(uv1.y);

    m_RenderBuffer[0].push_back(uv2.x);
    m_RenderBuffer[0].push_back(uv2.y);

    m_RenderBuffer[0].push_back(uv3.x);
    m_RenderBuffer[0].push_back(uv3.y);

    m_RenderBuffer[0].push_back(rot1);
    m_RenderBuffer[0].push_back(rot2);
    m_RenderBuffer[0].push_back(rot3);
}

void FrameBuffer::SubmitEndShadowCommand()
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_ENDSHADOW);
}

void FrameBuffer::SubmitEndTextCommand()
{
    m_RenderBuffer[0].push_back(RenderList::RenderCommand::CMD_ENDTEXT);
}

// Begin the palette for one actor's mesh submissions.
void FrameBuffer::SubmitStartCharacterRenderCommand()
{
    m_RenderBuffer[0].push_back(RenderList::CMD_STARTCHARACTERRENDER);
}

// Record the bind-to-pose transform for one indexed bone in this draw.
void FrameBuffer::SubmitSetBoneMatrixCommand(int bone, DirectX::XMMATRIX& matrix)
{
    m_RenderBuffer[0].push_back(RenderList::CMD_SETBONEMATRIX);
    m_RenderBuffer[0].push_back(bone);
    m_RenderBuffer[0].PushModelMatrix(matrix);
}

// Release the actor's palette before rendering subsequent rigid meshes.
void FrameBuffer::SubmitEndCharacterRenderCommand()
{
    m_RenderBuffer[0].push_back(RenderList::CMD_ENDCHARACTERRENDER);
}

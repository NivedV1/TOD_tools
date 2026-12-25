#include "Model.h"
#include <cstdlib>
#include "Texture.h"
#include "ListType.h"
#include "ScriptDatabase.h"
#ifdef PLATFORM_LINUX
#include "FollowCamera.h"
#endif
#include "NumberType.h"
#include "IntegerType.h"
#include "StringType.h"
#include "TruthType.h"
#include "Light.h"
#include "SkinnedMeshBuffer.h"
#include "GfxInternal.h"
#include "Scene.h"
#include "Placeholder.h"

EntityType* tModel;

Model::Model() : Node(NODE_MASK_POSITION | NODE_MASK_QUADTREE | NODE_MASK_FRAGMENT)
{
    MESSAGE_CLASS_CREATED(Model);

    //  @884BA0. m_ModelRes is the implicitly constructed AssetLoader
    //  ({ nullptr, (int*)1 }), exactly what the native ctor writes at +0x50.
    m_ModelLighting = nullptr;
    field_5C = 1;
    m_AssocFolder = nullptr;
    m_ActiveTextureSet = 0;
    m_SoloPivot = 0;
    ModelOpacity = 0x80;
    QuadTreeLodValue = 6;

    //  Native writes: opacity = 0xFF, then sets BlocksStaticLight,
    //  DynamicallyLit and StaticallyLit (the remaining bits were left
    //  indeterminate by the original compiler).
    m_ModelFlags.m_Flags = 0;
    m_ModelFlags.m_FlagBits.Opacity = 0xFF;
    m_ModelFlags.m_FlagBits.BlocksStaticLight = true;
    m_ModelFlags.m_FlagBits.DynamicallyLit = true;
    m_ModelFlags.m_FlagBits.StaticallyLit = true;

    //  Native ORs 0x0F200000 into the (uninitialized) alpha flags dword:
    //  HardAlphaFactor = 0xE4 and _28 = 1.
    m_AlphaFlags.m_AlphaFlags = 0x0F200000;

    field_74 = nullptr;
    for (unsigned int i = 0; i < 6; ++i)
        m_FrameBuffer[i] = nullptr;

    //  Native list-group flags dwords (@884BEB/@884C49 masks ored
    //  over the zeroed byte stores): AC/BC = 0x1A300, CC/DC =
    //  0x1FB00.
    field_AC = 0x1A300;
    field_BC = 0x1A300;
    field_CC = 0x1FB00;
    field_DC = 0x1FB00;

    field_E0 = 0;
    field_E4 = 1;
    field_E8 = -1;
    m_PivotHideList = 0;
    m_PivotHideListPad[0] = 0;
    m_PivotHideListPad[1] = 0;
    field_F8[0] = 0;
    field_F8[1] = 0;

    //  NOTE: the native ctor leaves field_68, field_69, field_78,
    //  field_94..field_9C uninitialized, so they are not touched here either.
}

Model::~Model()
{
    MESSAGE_CLASS_DESTROYED(Model);

    //  Native @884D70 runs the destructor (@88A180) of the 0x5E-byte helper
    //  object at +0x74 (created at @88A2C0) and releases its storage. The
    //  helper is not modelled by the port yet, so only the storage is freed.
    if (field_74)
    {
        MemoryManager::ReleaseMemory(field_74, false);
        field_74 = nullptr;
    }

    //  +0x58 is the lighting asset reference, released through the asset
    //  manager; +0x5C is a tagged pointer that is only released when its low
    //  bit is set (the aligned pointer is then the owned address).
    if (m_ModelLighting)
        g_AssetManager->DecreaseResourceReferenceCount(m_ModelLighting);

    if (field_5C & 1)
        MemoryManager::ReleaseMemory((void*)(field_5C & ~3u), false);

    if (m_PivotHideList && GlobalScriptsArray[216])
        static_cast<ListType*>((DataType*)GlobalScriptsArray[216])
            ->Delete((char*)&m_PivotHideList);
    m_PivotHideList = 0;

    //  m_ModelRes, m_AttachedEffects and m_List_2..4 are released by
    //  their own destructors.
}

//  Purpose: release this model's six framebuffer objects and shrink
//  its flagged raw list buffers to empty. Runs when _884960 sees any
//  of the model-flag bits 8..13 set (the tag-1 action from the Scene
//  ModelsList walk @893B30). The list entries at field_74 are 16-byte
//  records {ptr, count, spare, flags}: count is zeroed, and entries
//  whose spare count is negative with flag bit 8 set have their
//  buffer realloc'd to zero bytes (flagging 0x400 when the shrink
//  frees the block). Finally clears flag bits 8..13.
void Model::_8848B0()
{
    for (unsigned int i = 0; i < 6; ++i)
    {
        if (FrameBuffer* const fb = m_FrameBuffer[i])
        {
            fb->~FrameBuffer();
            MemoryManager::ReleaseMemory(fb, false);
        }
        m_FrameBuffer[i] = nullptr;

        if (field_74)
        {
            int* const entry = field_74 + i * 4;
            entry[1] = 0;
            if (entry[1] < entry[2] && ((entry[3] >> 8) & 1))
            {
                void* const ptr = (void*)(uintptr_t)entry[0];
                entry[2] = entry[1];
                void* const newPtr = MemoryManager::Realloc(ptr, (size_t)entry[1] * 4, false);
                const int oldSpare = entry[2];
                entry[0] = (int)(uintptr_t)newPtr;
                if (oldSpare != 0 && newPtr == nullptr)
                {
                    entry[3] |= 0x400;
                    entry[2] = 0;
                    entry[1] = 0;
                }
            }
        }
    }

    m_ModelFlags.m_Flags &= 0xFFFFC0FFu;
}

//  Purpose: ModelsList tag-1 action for one model (@893B30 walk passes
//  the untagged model pointer). When any model-flag bit 8..13 is set,
//  releases the model's framebuffers/list buffers via _8848B0 and
//  resets QuadTreeLodValue to 6 (its ctor value).
void Model::_884960()
{
    if (((m_ModelFlags.m_Flags >> 8) & 0x3F) == 0)
        return;

    _8848B0();
    QuadTreeLodValue = 6;
}

//  Purpose: fetch one pivot's surface-list pointer (Mesh+0x44,
//  field_44) for the model material passes (@88F2xx/@88F3xx
//  callers). Null when the model node is Disabled (native tests
//  flags byte +0x14 bit 0). With no solo pivot (m_SoloPivot == 0)
//  the requested pivot's list is returned (native indexes the
//  pivot array unchecked; the port bounds-guards instead); with a
//  solo pivot the solo pivot's list is returned, null when
//  solo-1 is outside the pivot count. The native tagged word is
//  returned untagged (& ~3).
std::vector<int>* Model::_884860(int pivotIndex)
{
    if (m_Flags.Disable)
        return nullptr;

    ModelAsset* const asset = m_ModelRes ? (ModelAsset*)m_ModelRes.m_AssetPtr : nullptr;
    if (!asset)
        return nullptr;

    if (m_SoloPivot == 0)
        return pivotIndex >= 0 && (size_t)pivotIndex < asset->m_PivotsList.size()
            ? asset->m_PivotsList[(size_t)pivotIndex].field_44
            : nullptr;

    const int soloIndex = (int)m_SoloPivot - 1;
    if (soloIndex < 0 || (size_t)soloIndex >= asset->m_PivotsList.size())
        return nullptr;
    return asset->m_PivotsList[(size_t)soloIndex].field_44;
}

Vector4f* Model::GetBounds(Vector4f& unk)
{
    if (0)
    {
        if (m_ModelRes.m_AssetPtr)
            ((ModelAsset*)m_ModelRes.m_AssetPtr)->GetBoundingRadius(unk);
        else
            m_Id._3 = 8;
    }
    else
        unk = { 0, 0, 0, 1000.f };

    return &unk;
}

void Model::stub19()
{
}

void Model::SetStaticLightingEnabled(const bool enabled)
{
    if (m_ModelFlags.m_FlagBits.StaticallyLit != enabled)
        m_Id._3 = true;

    m_ModelFlags.m_FlagBits.StaticallyLit = enabled;
    m_Id._3 = 8;

    Light::GetGlobalList()->m_StaticLightsTotal++;
}

void Model::Register()
{
    tModel = new EntityType("Model");
    tModel->InheritFrom(tNode);
    tModel->SetCreator((CREATOR)Create);

    tModel->RegisterProperty(tTRUTH, "msep1", (EntityGetterFunction)&GetMsep1, (EntitySetterFunction)&SetMsep1, "control=drawline|name=Assets");
    tModel->RegisterProperty(tSTRING, "modelres", (EntityGetterFunction)&GetModelRes, (EntitySetterFunction)&SetModelRes, "control=resource|type=*.model", 10); // string setter is SetModelRes(const char*) @888E10 (cf. Character/Cloth); SetModelAsset(Model*) is the setmodelresfrommodel command path
    tModel->RegisterProperty(tTRUTH, "msep2", (EntityGetterFunction)&GetMsep2, (EntitySetterFunction)&SetMsep2, "control=drawline|name=Rendering settings");
    tModel->RegisterProperty(tNUMBER, "opacity", (EntityGetterFunction)&GetOpacity, (EntitySetterFunction)&SetOpacity, "control=slider|min=0|max=1", 12);
    tModel->RegisterProperty(tTRUTH, "addblend", (EntityGetterFunction)&GetAddBlend, (EntitySetterFunction)&SetAddBlend, "control=truth|name=");
    tModel->RegisterProperty(tTRUTH, "disablezwrite", (EntityGetterFunction)&GetZWriteDisabled, (EntitySetterFunction)&SetZWriteDisabled, "control=truth|name=");
    tModel->RegisterProperty(tTRUTH, "use_hard_alpha_factor", (EntityGetterFunction)&GetUseHardAlphaFactor, (EntitySetterFunction)&SetUseHardAlphaFactor, "control=truth|name=");
    tModel->RegisterProperty(tNUMBER, "hard_alpha_factor", (EntityGetterFunction)&GetHardAlphaFactor, (EntitySetterFunction)&SetHardAlphaFactor, "control=slider|min=0|max=1");
    tModel->RegisterProperty(tINTEGER, "active_texture_set", (EntityGetterFunction)&GetActiveTextureSet, (EntitySetterFunction)&SetActiveTextureSet, "control=slider|min=0|max=32", 11);
    tModel->RegisterProperty(tINTEGER, "number_of_textures_sets", (EntityGetterFunction)&GetNumberOfTextureSets, nullptr, nullptr);
    tModel->RegisterProperty(tINTEGER, "solo_pivot", (EntityGetterFunction)&GetSoloPivot, (EntitySetterFunction)&SetSoloPivot, "control=slider|min=0|max=32");
    tModel->RegisterProperty(tTRUTH, "place_in_hud", (EntityGetterFunction)&GetPlaceInHud, (EntitySetterFunction)&SetPlaceInHud, "control=truth|name=");
    tModel->RegisterProperty(tTRUTH, "use_virtual_hud", (EntityGetterFunction)&GetUseVirtualHud, (EntitySetterFunction)&SetUseVirtualHud, "control=truth|name=");
    tModel->RegisterProperty(tTRUTH, "msep3", (EntityGetterFunction)&GetMsep3, (EntitySetterFunction)&SetMsep3, "control=drawline|name=Light settings");
    tModel->RegisterProperty(tTRUTH, "dynamically_lit", (EntityGetterFunction)&GetDynamicallyLit, (EntitySetterFunction)&SetDynamicallyLit, "control=truth|name=");
    tModel->RegisterProperty(tTRUTH, "statically_lit", (EntityGetterFunction)&GetStaticallyLit, (EntitySetterFunction)&SetStaticallyLit, "control=truth|name=");
    tModel->RegisterProperty(tTRUTH, "backside_transparent", (EntityGetterFunction)&GetBacksideTransparent, (EntitySetterFunction)&SetBacksideTransparent, "control=truth|name=");
    tModel->RegisterProperty(tTRUTH, "single_color_mode", (EntityGetterFunction)&GetSingleColorMode, (EntitySetterFunction)&SetSingleColorMode, "control=truth|name=");
    tModel->RegisterProperty(tTRUTH, "blocks_static_light", (EntityGetterFunction)&GetBlocksStaticLight, (EntitySetterFunction)&SetBlocksStaticLight, "control=truth|name=");
    tModel->RegisterProperty(DataType::LoadScript("list(integer)"), "pivot_hide_list", (EntityGetterFunction)&GetPivotHideList, (EntitySetterFunction)&SetPivotHideList, nullptr);
    tModel->RegisterProperty(tTRUTH, "depth_sorted", (EntityGetterFunction)&GetDepthSorted, (EntitySetterFunction)&SetDepthSorted, "control=truth|name=");

    tModel->RegisterScript("findpivot(string):integer", (EntityFunctionMember)&FindPivot);
    tModel->RegisterScript("setmodelresfrommodel(entity)", (EntityFunctionMember)&SetModelResFromModel);
    tModel->RegisterScript("getpivotrelativepos(integer):vector", (EntityFunctionMember)&GetPivotRelativePos);
    tModel->RegisterScript("forceinstantiate", (EntityFunctionMember)&ForceInstantiate);

    tModel->PropagateProperties();
}

void Model::SetModelAsset(Model* model)
{
    const char* val = model && model->m_ModelRes.m_AssetPtr ? model->m_ModelRes.m_AssetPtr->GetName() : nullptr;
    StoreProperty(10, &val, tSTRING);
    m_ModelRes = AssetLoader(val);
    TryInstantiate();
    if (m_QuadTree)
        m_QuadTree->Refresh();
    m_Id._3 = 9;
}

void Model::_884530()
{
    for (auto it = m_AttachedEffects.cbegin(); it != m_AttachedEffects.cend(); it++)
    {
        if (it->m_Node && it->m_Node->m_ScriptEntity == tNode && strcmp(it->m_Node->GetScript(), "") == NULL && it->m_Node->m_Flags.m_Flags != NULL)
        {
            it->m_Node->SetFlags(it->m_Node->m_Flags.m_Flags & 0xFFE); // NOTE: remove 'Disabled' flag.
            it->m_Node->SetFlags(it->m_Node->m_Flags.m_Flags & 0xF7F | 0x80); // NOTE: set flag 'DER'.
        }
    }
}

void Model::FindPivot(int* args) const
{
    *args = ((ModelAsset*)m_ModelRes.m_AssetPtr)->PivotIndexByName((const char* const)args[1]);
}

void Model::SetModelResFromModel(int* args)
{
    SetModelAsset((Model*)*args);
}

void Model::ForceInstantiate()
{
    Instantiate();
}

void Model::Render()
{
    //  Purpose: submit this model's pivot meshes for the current
    //  frame. Called from Node::_88C310's processNode (after the
    //  virtual Instantiate and the AuxQuadTree LOD/frustum update)
    //  for every visible node; Scene::Render then presents the
    //  linked frame buffers through GfxInternal::Render.
    //
    //  Native equivalent: Model::RenderIndexedPivot @884980 is a
    //  SecuROM thunk (jmp *[0x12B0778]; continuation @884988 has no
    //  plaintext body in the dump) driven per pivot from Model's
    //  native render path. Modelled here from the observable port
    //  structures (ModelAsset pivots -> SkinnedMeshBuffers ->
    //  MeshBuffer_Dx9) following the MockupBox::Render submission
    //  shape (@8CE939 gates; set matrix/texture/opacity; submit;
    //  _436BF0 finalize; _436040 layer-2 link). All pivots go to
    //  m_FrameBuffer[0] for now; the native six-buffer split and
    //  per-pivot layer selection are not yet modelled.
    if (!m_QuadTree || m_QuadTree->m_Lod >= 6 ||
        ((float)(unsigned char)m_QuadTree->m_LodFade * (1.f / 255.f)) == 0.f)
        return;

    ModelAsset* const modelAsset = (ModelAsset*)m_ModelRes.m_AssetPtr;
    if (!modelAsset)
        return;

    FrameBuffer*& fb = m_FrameBuffer[0];
    if (!fb)
    {
        fb = new FrameBuffer(0x20, 0x46, 2);
        if (!fb)
        {
            g_GfxInternal->SetRenderBufferIsEmpty(true);
            return;
        }
    }

// STEPSTART
    if(Scene::TotalFrames==1)fprintf(stderr,"FBID %p %s %s %s\n",fb,GetName(),m_Parent->GetName(),GetModelRes());
    // Env-gated draw census (TOD_MODEL_TRACE=<max entries>): one line per
    // model reaching the draw, with the culling inputs and world position,
    // so mission and map-viewer runs can be compared directly.
    if (const char* traceLimit = std::getenv("TOD_MODEL_TRACE"))
    {
        static int traced = 0;
        if (traced < std::atoi(traceLimit))
        {
            ++traced;
            Vector4f worldPos;
            GetWorldPos(worldPos);
            fprintf(stderr, "MTRACE %s parent=%s res=%s lod=%d fade=%d meshes=%u pos=(%.1f,%.1f,%.1f)\n",
                    GetName() ? GetName() : "(null)",
                    m_Parent && m_Parent->GetName() ? m_Parent->GetName() : "(null)",
                    GetModelRes() ? GetModelRes() : "(null)",
                    (int)m_QuadTree->m_Lod, (int)m_QuadTree->m_LodFade,
                    modelAsset ? (unsigned)modelAsset->m_PivotsList.size() : 0u,
                    worldPos.x, worldPos.y, worldPos.z);
        }
    }
// STEPEND
    fb->Reset();

    // Draw additive effects without covering the scene with their
    // background. Opaque surfaces must not inherit blending from them.
    const bool additive = GetAddBlend();
    fb->SubmitEnableAlphaChannelCommand(additive);
    fb->SubmitSetBlendModeCommand(additive ? 2 : 0);
    fb->SubmitEnableZTestCommand(true);
    fb->SubmitEnableZWriteCommand(!GetZWriteDisabled() && !additive);
    fb->SubmitSetAlphaThreshholdCommand(GetUseHardAlphaFactor() ? GetHardAlphaFactor() : 0.f);

    DirectX::XMMATRIX world;
    GetWorldMatrix(world);

#ifdef PLATFORM_LINUX
    FollowCamera* const arm = FollowCamera::current;
    const bool obstruction = arm && !additive && !GetZWriteDisabled() &&
                             arm->InRange(world, modelAsset->m_BoundingRadius);
#endif
    float opacity = GetOpacity();
    if (m_QuadTree->m_LodFade >= 0)
        opacity *= (float)(unsigned char)m_QuadTree->m_LodFade * (1.f / 255.f);
    if (opacity < 0.99f)
        fb->SubmitSetOpacityCommand(opacity, nullptr);

    ListType* hideType = nullptr;
    int hideCount = 0;
    if (m_PivotHideList && GlobalScriptsArray[216] &&
        ((DataType*)GlobalScriptsArray[216])->TypeId == DataType::TYPE_LIST)
    {
        hideType = static_cast<ListType*>((DataType*)GlobalScriptsArray[216]);
        uint32_t handle = m_PivotHideList;
        int* pp[2] = { &hideCount, (int*)&handle };
        hideType->PerformOperation(5, pp);
    }
    for (unsigned int pivotIndex = 0; pivotIndex < modelAsset->m_PivotsList.size(); ++pivotIndex)
    {
        const ModelAsset::Mesh& pivot = modelAsset->m_PivotsList[pivotIndex];
        if (m_SoloPivot > 0 && (int)pivotIndex != m_SoloPivot - 1)
            continue;
        if (hideType && hideCount > 0)
        {
            bool hidden = false;
            for (int i = 0; i < hideCount; ++i)
                if (hideType->ReadElementWord(m_PivotHideList, i) == (int)pivotIndex)
                {
                    hidden = true;
                    break;
                }
            if (hidden)
                continue;
        }

        DirectX::XMMATRIX pivotMatrix;
        modelAsset->GetPivotMatrix(pivotMatrix, (int)pivotIndex);
        const auto transform = DirectX::XMMatrixMultiply(pivotMatrix, world);
        fb->SubmitSetModelMatrixCommand(transform);

#ifdef PLATFORM_LINUX
        // Loaded terrain can include the full storefront and its simplified
        // facade in one pivot. Draw one available detail group, never both.
        static const bool viewer = std::getenv("TOD_VIEW_MAP") != nullptr;
        const auto detail = [](const SkinnedMeshBuffer* mesh) {
            return int(mesh->m_Flags._0 | (mesh->m_Flags._1 << 1));
        };
        int selected = -1;
        if (viewer)
        {
            const int target = m_QuadTree->m_Lod;
            for (const auto* mesh : pivot.m_SkinnedMeshesList)
            {
                if (!mesh || !mesh->m_MeshBuffer)
                    continue;
                const int level = detail(mesh);
                if (selected < 0 || std::abs(level - target) < std::abs(selected - target))
                    selected = level;
                if (selected == target)
                    break;
            }
        }
#endif
        for (unsigned int meshIndex = 0; meshIndex < pivot.m_SkinnedMeshesList.size(); ++meshIndex)
        {
            SkinnedMeshBuffer* const skinnedMesh = pivot.m_SkinnedMeshesList[meshIndex];
            if (!skinnedMesh || !skinnedMesh->m_MeshBuffer)
                continue;

#ifdef PLATFORM_LINUX
            if (viewer && detail(skinnedMesh) != selected)
                continue;
            // Keep signs and decals just above their base surfaces. Reset
            // the bias after each draw so it cannot affect the next model.
            const int bias = viewer ? skinnedMesh->m_Flags._8 | (skinnedMesh->m_Flags._9 << 1) : 0;
            const bool blendOverlay = bias && skinnedMesh->m_Flags._5 && !additive;
            if (bias)
                fb->SubmitSetZBiasCommand(bias);
            if (blendOverlay)
                fb->SubmitEnableAlphaChannelCommand(true);
#endif
            Texture* const texture = modelAsset->GetPivotMeshTexture(pivotIndex, meshIndex, m_ActiveTextureSet);
            Texture* const diffuse = texture ? (Texture*)ALIGN_4BYTES(texture) : nullptr;
            // Compressed cutouts encode transparent texels in alpha. RGB
            // surfaces may carry zero padding and must stay opaque.
            fb->SubmitEnableAlphaTestCommand(diffuse && (GetUseHardAlphaFactor() ||
                (diffuse->m_Format >= 7 && diffuse->m_Format <= 11)));
            fb->SubmitSetCurrentTextureCommand(diffuse, 0);
#ifdef PLATFORM_LINUX
            if (obstruction)
                arm->Clip(*skinnedMesh->m_MeshBuffer, transform);
#endif
            fb->SubmitRenderSkinnedMeshBufferCommand(skinnedMesh);
#ifdef PLATFORM_LINUX
            if (blendOverlay)
                fb->SubmitEnableAlphaChannelCommand(false);
            if (bias)
                fb->SubmitSetZBiasCommand(0);
#endif
        }
    }

    fb->SubmitEnableAlphaTestCommand(false);
    if (additive)
        fb->SubmitSetBlendModeCommand(0);
    fb->_436BF0();
    fb->_436040(2, 0.f);
}

const char* Model::GetModelRes() const
{
    return m_ModelRes.m_AssetPtr ? m_ModelRes.m_AssetPtr->GetName() : nullptr;
}

void Model::SetModelRes(const char* const arg)
{
    char* respath = (char*)arg;
    if (Scene::_A3D858 && this && m_ScriptEntity != nullptr)
    {
        EntityType* placeholderEntity = m_ScriptEntity;
        while (tPlaceholder != placeholderEntity)
        {
            placeholderEntity = placeholderEntity->Parent;
            if (!placeholderEntity)
                break;
        }

        if (placeholderEntity)
        {
            if (arg && strlen(arg))
                respath = nullptr;
        }
    }

    //  Native @888E3D-@888E81: the StoreProperty slot gets the
    //  current asset's name (or null when no asset is loaded), but
    //  the AssetLoader is constructed with the (placeholder-
    //  adjusted) argument in ebp regardless. The previous port
    //  loaded by the nulled slot, so m_ModelRes stayed null for
    //  every model whose asset was not already loaded.
    char* const loaderName = respath;
    char* storePath = m_ModelRes.m_AssetPtr ? (char*)m_ModelRes.m_AssetPtr->GetName() : nullptr;

    StoreProperty(10, &storePath, tSTRING);
    m_ModelRes = AssetLoader(loaderName);

    //  Flags word bit 24 (native @888EE3-888F07): when the asset is
    //  present, _24 = predicate @855E20 on it (first pivot with skinned
    //  meshes: bit 21 of the first SkinnedMeshBuffer's +0x38 flags
    //  word); when null, bit 24 is cleared. The flags word has no
    //  named port field at +0x38 (port MeshBuffer layout differs), so
    //  _24 currently tracks "has any skinned mesh" until it is modelled.
    if (m_ModelRes.m_AssetPtr)
    {
        ModelAsset* const modelAsset = (ModelAsset*)m_ModelRes.m_AssetPtr;
        bool hasSkinnedMesh = false;
        for (const ModelAsset::Mesh& pivot : modelAsset->m_PivotsList)
        {
            if (!pivot.m_SkinnedMeshesList.empty())
            {
                hasSkinnedMesh = true;
                break;
            }
        }
        m_ModelFlags.m_FlagBits._24 = hasSkinnedMesh ? 1 : 0;
    }
    else
    {
        m_ModelFlags.m_FlagBits._24 = 0;
    }

    TryInstantiate();
    if (m_QuadTree)
        m_QuadTree->Refresh();

    m_Id._3 = 9;

    if (m_ModelRes.m_AssetPtr && strstr(m_ModelRes.m_AssetPtr->GetName(), "_Marker_"))
    {
        SetFadeThreshold(0.0099999998f);
        LogDump::LogA("repaired marker fade threshold to 0.01\n");
    }

    stub19();
}

const float Model::GetOpacity() const
{
    return m_ModelFlags.m_FlagBits.Opacity * (1.0f / 255.0f);
}

void Model::SetOpacity(float op)
{
    op *= 255.f;
    if (op != m_ModelFlags.m_FlagBits.Opacity)
    {
        m_ModelFlags.m_FlagBits._25 = true;
        const float v = m_ModelFlags.m_FlagBits.Opacity * (1.0f / 255.0f);
        StoreProperty(12, &v, tNUMBER);
    }

    m_ModelFlags.m_FlagBits.Opacity = (unsigned int)op;
}

void Model::SetAddBlend(const bool enabled)
{
    m_ModelFlags.m_FlagBits.AddBlend = enabled;
    m_Id._3 = true;
}

const bool Model::GetAddBlend() const
{
    return m_ModelFlags.m_FlagBits.AddBlend;
}

void Model::SetZWriteDisabled(const bool disabled)
{
    m_ModelFlags.m_FlagBits.DisableZWrite = disabled;
    m_Id._3 = true;
}

const bool Model::GetZWriteDisabled() const
{
    return m_ModelFlags.m_FlagBits.DisableZWrite;
}

void Model::SetUseHardAlphaFactor(const bool enabled)
{
    m_ModelFlags.m_FlagBits.UseHardAlphaFactor = enabled;
    m_Id._3 = true;
}

const bool Model::GetUseHardAlphaFactor() const
{
    return m_ModelFlags.m_FlagBits.UseHardAlphaFactor;
}

void Model::SetHardAlphaFactor(const float fac)
{
    m_AlphaFlags.m_FlagBits.HardAlphaFactor = (unsigned int)(fac * 255.f);
    m_Id._3 = true;
}

const float Model::GetHardAlphaFactor() const
{
    return m_AlphaFlags.m_FlagBits.HardAlphaFactor * (1.0f / 255.0f);
}

void Model::SetActiveTextureSet(const unsigned int set)
{
    if (m_ActiveTextureSet != set)
    {
        StoreProperty(11, &m_ActiveTextureSet, tINTEGER);
        m_ActiveTextureSet = set;
        m_Id._3 = true;
    }
}

const short Model::GetActiveTextureSet() const
{
    return m_ActiveTextureSet;
}

const int Model::GetNumberOfTextureSets() const
{
    if (!m_ModelRes.m_AssetPtr)
        return 1;

    const ModelAsset* asset = (const ModelAsset*)m_ModelRes.m_AssetPtr;
    //  Port-side guard: record-cast assets have record words where the
    //  side-table vector fields sit, yielding garbage counts (see
    //  Character::GetTextureSetSize). Fall back to one for those.
    const size_t pivotCount = asset->m_PivotsList.size();
    if (!pivotCount || pivotCount > 8192)
        return 1;

    //  Native @8844F0 returns the texture-reference count of the first pivot
    //  that has any skinned meshes, falling back to one.
    for (unsigned int i = 0; i < pivotCount; ++i)
        if (asset->m_PivotsList[i].m_SkinnedMeshesList.size() && asset->m_PivotsList[i].m_SkinnedMeshesList[0])
            return asset->m_PivotsList[i].m_SkinnedMeshesList[0]->m_TextureReferences.size();

    return 1;
}

const short Model::GetSoloPivot() const
{
    return m_SoloPivot;
}

void Model::SetSoloPivot(const short piv)
{
    m_SoloPivot = piv;
    TryInstantiate();
    m_Id._3 = true;
}

void Model::SetPlaceInHud(const bool place)
{
    m_ModelFlags.m_FlagBits.PlaceInHud = place;

    if (m_QuadTree)
        m_QuadTree->Refresh();
}

const bool Model::GetPlaceInHud() const
{
    return m_ModelFlags.m_FlagBits.PlaceInHud;
}

void Model::SetUseVirtualHud(const bool use)
{
    m_ModelFlags.m_FlagBits.UseVirtualHud = use;

    if (m_QuadTree)
        m_QuadTree->Refresh();
}

const bool Model::GetUseVirtualHud() const
{
    return m_ModelFlags.m_FlagBits.UseVirtualHud;
}

void Model::SetDynamicallyLit(const bool lit)
{
    if (m_ModelFlags.m_FlagBits.DynamicallyLit != lit)
        m_Id._3 = true;

    m_Id._3 = 8;
    m_ModelFlags.m_FlagBits.DynamicallyLit = lit;
    Light::GetGlobalList()->m_StaticLightsTotal++;
}

const bool Model::GetDynamicallyLit() const
{
    return m_ModelFlags.m_FlagBits.DynamicallyLit;
}

void Model::SetStaticallyLit(const bool lit)
{
    SetStaticLightingEnabled(lit);
}

const bool Model::GetStaticallyLit() const
{
    return m_ModelFlags.m_FlagBits.StaticallyLit;
}

void Model::SetBacksideTransparent(const bool tr)
{
    m_ModelFlags.m_FlagBits.BacksideTransparent = tr;
}

const bool Model::GetBacksideTransparent() const
{
    return m_ModelFlags.m_FlagBits.BacksideTransparent;
}

void Model::SetSingleColorMode(const bool enabled)
{
    if (m_ModelFlags.m_FlagBits.SingleColorMode != enabled)
        TryInstantiate();

    m_ModelFlags.m_FlagBits.SingleColorMode = enabled;
}

const bool Model::GetSingleColorMode() const
{
    return m_ModelFlags.m_FlagBits.SingleColorMode;
}

void Model::SetBlocksStaticLight(const bool enabled)
{
    m_ModelFlags.m_FlagBits.BlocksStaticLight = enabled;
}

const bool Model::GetBlocksStaticLight() const
{
    return m_ModelFlags.m_FlagBits.BlocksStaticLight;
}

void Model::EnsurePivotHideList()
{
    if (m_PivotHideList)
        return;
    DataType* const type = (DataType*)GlobalScriptsArray[216];
    if (type && type->TypeId == DataType::TYPE_LIST)
        static_cast<ListType*>(type)->ReturnNew(&m_PivotHideList);
}

void Model::SetPivotHideList(int* list)
{
    m_Id._3 = true;

    DataType* const type = (DataType*)GlobalScriptsArray[216];
    if (m_PivotHideList && type && type->TypeId == DataType::TYPE_LIST)
        static_cast<ListType*>(type)->Delete((char*)&m_PivotHideList);
    m_PivotHideList = 0;
    if (list && type && type->TypeId == DataType::TYPE_LIST)
        static_cast<ListType*>(type)->Clone((const int*)list, (int*)&m_PivotHideList);
}

const int* Model::GetPivotHideList()
{
    m_Id._3 = true;
    EnsurePivotHideList();
    return (const int*)(uintptr_t)m_PivotHideList;
}

void Model::SetDepthSorted(const bool enabled)
{
    m_ModelFlags.m_FlagBits.DepthSorted = enabled;
}

const bool Model::GetDepthSorted() const
{
    return m_ModelFlags.m_FlagBits.DepthSorted;
}

void Model::GetMsep1() const
{
}

void Model::SetMsep1() const
{
}

void Model::GetPivotRelativePos(int* args) const
{
    Vector4f pivotPos;
    GetPivotRelativePos_Impl(pivotPos, args[3]);

    *(Vector4f*)args = pivotPos;
}

void Model::GetPivotRelativePos_Impl(Vector4f& outPos, const unsigned int pivotId) const
{
    //  @884690: accumulates either the positions of the attached-effect nodes
    //  or the pivot offsets up the parent chain, starting from the zero vector
    //  (@9B7084 BuiltinType::ZeroVector).
    Vector4f pos = { 0.f, 0.f, 0.f, 0.f };

    if (!m_AttachedEffects.empty())
    {
        if (pivotId != 0 && m_ModelRes.m_AssetPtr)
        {
            const ModelAsset::Mesh* pivots = ((const ModelAsset*)m_ModelRes.m_AssetPtr)->m_PivotsList.data();

            unsigned int index = pivotId;
            do
            {
                const Node* node = m_SoloPivot == 0 ? m_AttachedEffects[index].m_Node : this;
                if (node->m_Position)
                {
                    pos.x += node->m_Position->m_Position.x;
                    pos.y += node->m_Position->m_Position.y;
                    pos.z += node->m_Position->m_Position.z;
                }

                index = pivots[index].m_ParentIndex;
            } while (index != 0);
        }
    }
    else if (pivotId != 0 && m_ModelRes.m_AssetPtr)
    {
        const ModelAsset::Mesh* pivots = ((const ModelAsset*)m_ModelRes.m_AssetPtr)->m_PivotsList.data();

        unsigned int index = pivotId;
        do
        {
            pos.x += pivots[index].m_Position.x;
            pos.y += pivots[index].m_Position.y;
            pos.z += pivots[index].m_Position.z;

            index = pivots[index].m_ParentIndex;
        } while (index != 0);
    }

    outPos.x = pos.x;
    outPos.y = pos.y;
    outPos.z = pos.z;
    outPos.a = pos.z;   //  NOTE: native stores the z accumulator in the w slot too.
}

void Model::GetMsep2() const
{
}

void Model::SetMsep2() const
{
}

void Model::GetMsep3() const
{
}

void Model::SetMsep3() const
{
}

void Model::SetLightingFromAsset(AssetLoader* assload, Folder_* associatedFolderPtr)
{
    m_ModelLighting = (MeshColorAsset*)assload->m_AssetPtr;
    m_AssocFolder = associatedFolderPtr;

    TryInstantiate();

    m_Id._3 = true;
}

Model* Model::Create(AllocatorIndex)
{
    return new Model();
}
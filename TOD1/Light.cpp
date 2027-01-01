#include "Light.h"
#include "GfxInternal_Dx9.h"
#include "BuiltinType.h"
#include "IntegerType.h"
#include "NumberType.h"
#include "VectorType.h"
#include "TruthType.h"
#include "Scene.h"
#include "AuxQuadTree.h"
#include "FrameBuffer.h"
#include "LightQuadTree.h"

Light* Light::AmbientLight;
Light* Light::DirectionalLight;

//  Standalone model of the native light quad tree (see LightQuadTree.h).
//  The cell grid is the ported insert/range layer; the native octree
//  recursion is still being completed.
static LightQuadTree* g_LightTree = nullptr;

static LightQuadTree& LightTree()
{
    if (!g_LightTree)
    {
        g_LightTree = new LightQuadTree(1024);
        g_LightTree->m_Root = g_LightTree->Allocate();
        g_LightTree->InitializeNode(g_LightTree->m_Root, LightQuadTree::NoNode, 0);
    }
    return *g_LightTree;
}
unsigned int Light::TotalLights;
Light::LightsList* Light::GlobalList;
int Light::StaticLights;

EntityType* tLight;

Light::~Light()
{
    MESSAGE_CLASS_DESTROYED(Light);
}

void Light::Destroy()
{
    --TotalLights;

    GetGlobalList()->RemoveLight(this);

    Node::Destroy();
}

void Light::Instantiate()
{
    DirectX::XMMATRIX mat;
    Vector4f dir;

    Node::Instantiate();
    GetWorldMatrix(mat);

    GetLocalSpaceDirection(dir, BuiltinType::InVector);

}

const bool Light::HasDynamicEmission() const
{
    return m_Flags.DynamicEmission;
}

void Light::SetHasDynamicEmission(const bool emission)
{
    GetGlobalList()->RemoveLight(this);

    m_Flags.DynamicEmission = emission;

    GetGlobalList()->AddLightToList(this);
}

const bool Light::HasStaticEmission() const
{
    return m_Flags.StaticEmission;
}

void Light::SetHasStaticEmission(const bool emission)
{
    if (emission == m_Flags.StaticEmission || !m_Flags.DynamicEmission)
        return;

    if (m_Flags.Type == eLightType::AMBIENT || m_Flags.Type == eLightType::DIRECTIONAL)
    {
        GetGlobalList()->_880D90(Scene::SceneInstance);
    }
    else
    {
        Vector4f pos;
        GetWorldPos(pos);
        GetGlobalList()->SetRange(pos, m_LightProperties.m_Range);
    }

    m_Flags.StaticEmission = emission;
}

const eLightType Light::GetLightType() const
{
    return m_Flags.Type;
}

Light::Light() : Node(NODE_MASK_POSITION)
{
    MESSAGE_CLASS_CREATED(Light);

    if (m_LightProperties.m_Flags.LightType != 0)
        m_LightProperties.m_Flags.Enabled = true;

    m_Flags.Type = eLightType::POINT;
    m_Flags.DynamicEmission = true;
    m_Flags._6 = true;
    m_LightColor = BuiltinType::ColorWhite;
    m_StaticColor = BuiltinType::ColorWhite;
    m_Flags.StaticallyLit = false;
    ++TotalLights;
    m_Flags.NegativeLight = false;
    m_Vec_1 = BuiltinType::ZeroVector;
    m_Vec_2 = { 0, 1, 0, 0 };
    field_C8 = 0x10000000;

    GetGlobalList()->AddLightToList(this);
}

void Light::LightsList::AddLightToList(Light* light)
{
    if (!AmbientLight)
        return;

    if (!DirectionalLight)
        return;

    if (AmbientLight == light || DirectionalLight == light)
        return;

    if (!StaticLights)
    {
        m_StaticLightsTotal += 1;
        m_StaticLights.clear(); //  NOTE: std::vector::clear() drops all elements, matching the native 'end = begin'.
        _880D90(Scene::SceneInstance);
    }

    StaticLights++;

    if (!light->m_Flags.DynamicEmission)
        return;

    if (light->m_Flags.Type == eLightType::AMBIENT || light->m_Flags.Type == eLightType::DIRECTIONAL)
    {
        AddStaticLight(light);
        m_StaticLightsTotal++;
        _880D90(Scene::SceneInstance);
    }
    else
    {
        //  For point light.
        Vector4f lightPos;
        light->GetWorldPos(lightPos);

        //  @882500: register the light in the light quad tree using the
        //  native X/Z span recursion.
        LightTree().InsertNative((char*)light, &lightPos.x, light->m_LightProperties.m_Range);
        SetRange(lightPos, light->m_LightProperties.m_Range);
    }
}

void Light::SetLightType(const eLightType ltype)
{
    GetGlobalList()->RemoveLight(this);
    const int thisLightType = (int)m_Flags.Type - 2;
    int newLightType = -1;

    m_Flags.Type = ltype;

    switch (thisLightType)
    {
    case 0:
        newLightType = 2;
        break;
    case 1:
        newLightType = 0;
        break;
    default:
        newLightType = 3;
    }

    if (m_LightProperties.m_Flags.LightType != newLightType)
        m_LightProperties.m_Flags.LightType = newLightType;

    GetGlobalList()->AddLightToList(this);
}

void Light::GetLightColorRGB(ColorRGB& outColor) const
{
    outColor = m_LightColor;
}

void Light::SetLightColorRGB(const ColorRGB& color)
{
    m_LightColor = color;
    m_LightProperties.m_Color = D3DCOLOR_DWORD(color.r, color.g, color.b, color.a);
    m_LightProperties.m_Flags.Enabled = true;
}

void Light::GetStaticColorRGB(ColorRGB& outColor) const
{
    if (m_Flags.Type != eLightType::NONE)
        outColor = m_LightColor;
    else
        outColor = m_StaticColor;
}

void Light::SetStaticColorRGB(const ColorRGB& color)
{
    m_Flags.StaticallyLit = true;
    m_StaticColor = color;
}

const float Light::GetBrightness() const
{
    return m_LightProperties.m_Brightness;
}

void Light::SetBrightness(const float brightness)
{
    float actualBrightness = clamp<float>(brightness, 0.f, 2.f);

    if (m_LightProperties.m_Brightness != actualBrightness)
    {
        m_LightProperties.m_Flags.Enabled = true;
        m_LightProperties.m_Brightness = actualBrightness;
    }
}

const float Light::GetRange() const
{
    return m_LightProperties.m_Range;
}

void Light::SetRange(const float range)
{
    if (m_LightProperties.m_Range != range)
    {
        m_LightProperties.m_Flags.Enabled = true;
        m_LightProperties.m_Range = range;
    }
}

const bool Light::IsNegativeLight() const
{
    return m_Flags.NegativeLight;
}

void Light::SetIsNegativeLight(const bool negative)
{
    m_Flags.NegativeLight = negative;
}

void Light::InitLightsList()
{
    GlobalList = new LightsList;

    AmbientLight = (Light*)tLight->CreateNode();
    DirectionalLight = (Light*)tLight->CreateNode();

    AmbientLight->SetLightType(eLightType::AMBIENT);
    AmbientLight->SetLightColorRGB({ 0.64999998, 0.64999998, 0.64999998, 1 });

    DirectionalLight->SetLightType(eLightType::DIRECTIONAL);
    DirectionalLight->SetLightColorRGB({ 0.64999998, 0.64999998, 0.64999998, 1 });
    DirectionalLight->SetOrient({ 0.85898501, -0.139645, -0.37349701, -0.321161 });
    DirectionalLight->SetPos({});

    GlobalList->m_StaticLights.push_back(AmbientLight);
    GlobalList->m_StaticLights.push_back(DirectionalLight);
}

void Light::ClearLightsList()
{
    delete GlobalList;
}

Light::LightsList* Light::GetGlobalList()
{
    return GlobalList;
}

void Light::Register()
{
    tLight = new EntityType("Light");
    tLight->InheritFrom(tNode);
    tLight->SetCreator((CREATOR)Create);

    tLight->RegisterProperty(tTRUTH, "dynamic_emission", force_cast<EntityGetterFunction>(&Light::HasDynamicEmission), force_cast<EntitySetterFunction>(&Light::SetHasDynamicEmission), "control=truth|name=|");
    tLight->RegisterProperty(tTRUTH, "static_emission", force_cast<EntityGetterFunction>(&Light::HasStaticEmission), force_cast<EntitySetterFunction>(&Light::SetHasStaticEmission), "control=truth|name=|");
    tLight->RegisterProperty(tINTEGER, "light_type", force_cast<EntityGetterFunction>(&Light::GetLightType), force_cast<EntitySetterFunction>(&Light::SetLightType), "control=dropdown|Ambient=1|Directional=2|Point=3");
    tLight->RegisterProperty(tVECTOR, "light_color_rgb", force_cast<EntityGetterFunction>(&Light::GetLightColorRGB), force_cast<EntitySetterFunction>(&Light::SetLightColorRGB), "control=colorrgb");
    tLight->RegisterProperty(tVECTOR, "static_color_rgb", force_cast<EntityGetterFunction>(&Light::GetStaticColorRGB), force_cast<EntitySetterFunction>(&Light::SetStaticColorRGB), "control=colorrgb");
    tLight->RegisterProperty(tNUMBER, "brightness", force_cast<EntityGetterFunction>(&Light::GetBrightness), force_cast<EntitySetterFunction>(&Light::SetBrightness), "control=slider|min=0|max=10");
    tLight->RegisterProperty(tNUMBER, "range", force_cast<EntityGetterFunction>(&Light::GetRange), force_cast<EntitySetterFunction>(&Light::SetRange), "control=slider|min=0|max=1000");
    tLight->RegisterProperty(tTRUTH, "is_negative_light", force_cast<EntityGetterFunction>(&Light::IsNegativeLight), force_cast<EntitySetterFunction>(&Light::SetIsNegativeLight), "control=truth|name=|");

    tLight->PropagateProperties();
}

Light* Light::Create(AllocatorIndex)
{
    return new Light;
}

Light_Properties::Light_Properties()
{
    MESSAGE_CLASS_CREATED(Light_Properties);

    m_Position = { 0, 0, 0 };
    m_Direction = { 0, 0, 1 };
    m_Color = -1;
    m_Range = 100;
    m_Brightness = 1;
    m_Flags.Enabled = true;
    m_Flags.LightType = 1;
}

Light_Properties::~Light_Properties()
{
#ifdef PLATFORM_LINUX
    // GfxInternal_Dx9 (and its scene light registry) is not part of the
    // Linux renderer bridge yet, so there is nothing to unregister from.
#else
    g_GfxInternal_Dx9->RemoveLightFromScene(this);
#endif
}

void Light_Properties::SetPosition(const Vector3f& position)
{
    if (m_Position == position)
        return;

    m_Position = position;
    m_Flags.Enabled = true;
}

void Light_Properties::SetDirection(const Vector3f& direction)
{
    if (m_Direction == direction)
        return;

    m_Direction = direction;
    m_Flags.Enabled = true;
}

Light::LightsList::LightsList()
{
    MESSAGE_CLASS_CREATED(LightsList);

    m_StaticLights.clear();
    m_LightsOverride = false;

    //  @882AB0 allocates the light-specific quad tree (ctor @882370) into
    //  m_QuadTreeRef. The port only has the scene QuadTree, and its node pool
    //  is allocated later by Scene::CreateQuadTrees (this list is created
    //  during engine init), so the light tree cannot be constructed here yet.
    m_QuadTreeRef = nullptr;
    m_StaticLightsTotal = 0;
}

void Light::LightsList::RemoveLight(Light* light)
{
    //  @8813C0 is a thin jump thunk into an import (`jmp *0x12AF890`), so the
    //  native body is not present in the dump. The slot points into the SecuROM
    //  stub section and is only resolved at runtime, so the actual removal
    //  (static list and light quad tree) cannot be reconstructed here.
    //  Ambient and directional lights are permanent list members.
    if (light == AmbientLight || light == DirectionalLight)
        return;
    if (g_LightTree)
        g_LightTree->Unlink((char*)light);
}

void Light::LightsList::_880D90(Node* node)
{
    Node* child = node->m_FirstChild;
    node->m_Id._3 = 8;

    if (!child)
        return;

    while (child)
    {
        _880D90(child);
        child = child->m_NextSibling;
    }
}

void Light::LightsList::SetRange(const Vector4f& lightPos, const float range) const
{
    if (!Scene::MainQuadTree)
        return;

    //  @882720 seeds the quad tree traversal with the light's bounding box
    //  (lightPos +/- range) via @488D30, then @488880/@488360 walk every
    //  quad tree entry inside the box and set the owner's lighting bit
    //  (m_Id._3 = 8) unless the entry's UserType has bit 27 (0x8000000) set.
    Scene::MainQuadTree->SeedBox(lightPos, Vector4f(range, range, range, range), -1);
    AuxQuadTree* entry = Scene::MainQuadTree->GetFirstNode();
    while (entry)
    {
        if (!(entry->m_UserType & 0x8000000) && entry->m_Owner)
            entry->m_Owner->m_Id._3 = 8;
        entry = Scene::MainQuadTree->GetNextNode(entry);
    }
}

void Light::LightsList::AddStaticLight(Light* light)
{
    m_StaticLights.push_back(light);
}

void Light::LightsList::RemoveAt(const unsigned int pos)
{
    m_StaticLights.erase(m_StaticLights.begin() + pos);
}

void Light::LightsList::_880E70(RenderLightsList* lights, FrameBuffer* frameBuffer)
{
    if (!lights || !frameBuffer)
        return;
    for (int i = 0; i < lights->m_LightsCount; ++i)
        frameBuffer->SubmitEnableLightCommand(
            (int*)(uintptr_t)((uint32_t*)lights->m_Lights)[i], true);
    for (int i = 0; i < lights->m_Lights2Count; ++i)
        frameBuffer->SubmitEnableLightCommand(
            (int*)(uintptr_t)((uint32_t*)lights->m_Lights2)[i], true);
    if (lights->m_ExtraLight)
        frameBuffer->SubmitEnableLightCommand(lights->m_ExtraLight, true);
    // Empty lists have no light to illuminate the material. Keep the
    // textured pass unlit instead of turning it black (the Linux mockup
    // path currently has no gathered native lights).
    frameBuffer->SubmitEnableLightingCommand(
        lights->m_LightsCount > 0 || lights->m_Lights2Count > 0 || lights->m_ExtraLight);
}

void Light::LightsList::_880EE0(RenderLightsList* lights, FrameBuffer* frameBuffer)
{
    if (!lights || !frameBuffer)
        return;
    for (int i = 0; i < lights->m_LightsCount; ++i)
        frameBuffer->SubmitEnableLightCommand(
            (int*)(uintptr_t)((uint32_t*)lights->m_Lights)[i], false);
    for (int i = 0; i < lights->m_Lights2Count; ++i)
        frameBuffer->SubmitEnableLightCommand(
            (int*)(uintptr_t)((uint32_t*)lights->m_Lights2)[i], false);
    if (lights->m_ExtraLight)
        frameBuffer->SubmitEnableLightCommand(lights->m_ExtraLight, false);
    frameBuffer->SubmitEnableLightingCommand(false);
}

void Light::LightsList::OverrideLights(const bool overrideLights)
{
    m_LightsOverride = overrideLights;
    m_StaticLightsTotal++;

    if (Scene::SceneInstance)
    {
        Node* child = Scene::SceneInstance->m_FirstChild;
        Scene::SceneInstance->m_Id._3 = 8;

        while (child)
        {
            _880D90(child);
            child = child->m_NextSibling;
        }
    }
}

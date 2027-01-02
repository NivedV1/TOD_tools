#include "Scene.h"
#include "AuxQuadTree.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <string>
#include <unordered_set>
#ifdef PLATFORM_LINUX
#include <SDL2/SDL.h>
#include "FollowCamera.h"
#include "MissionMotion.h"
#include "../platform/linux/Platform_Linux.h"
#include <dlfcn.h>
#endif
#include "SceneSaveLoad.h"
#include "Bone.h"
#include "DecalManager.h"
#include "LogDump.h"
#include "Timer.h"
#include "Progress.h"
#include "ScriptDatabase.h"
#include "SavePoint.h"
#include "MemoryCards.h"
#include "FrameBuffer.h"
#include "CollisionProbe.h"
#include "GfxInternal.h"
#include "Camera.h"
#include "FrameBasedSubAllocator.h"
#include "ModelAsset.h"
#include "CollisionList.h"
#include "Group.h"
#include "Shadow.h"
#include "CollisionSphere.h"
#include "NodeSpatial.h"
#include "NumberType.h"
#include "VectorType.h"
#include "QuaternionType.h"
#include "TruthType.h"
#include "IntegerType.h"
#include "SceneSaveLoad.h"
#include "StreamedSoundBuffers.h"
#include "ScriptThread.h"
#include "Control.h"
#include "EditorCamera.h"
#include "LoadScreenInfo.h"
#include "MoviePlayer.h"
#include "MissionSelect.h"
#include "ListType.h"
#include "DynamicSurroundGeometry.h"
#include "SoundSlot.h"
#include "Model.h"
#include "OverdoseVehicle.h"
#include "Character.h"
#include "MotionLayer.h"
#include "AnimSlot.h"
#include "SoundEmitter.h"
#include "Bullet.h"
#include "ParticleSystem.h"
#include "Light.h"
#include "RealtimeFolder.h"
#include "Sprite.h"
#include "TextBox.h" // TextBox::SetTextSlot/SetTextSlotIndex for the menu-text bridge below
#include "TextSlot.h" // tTextSlot validation is inside TextBox::SetTextSlot; included for the bridge's slot lookup

EntityType* tScene = nullptr;
Scene* Scene::SceneInstance = nullptr;
QuadTree* Scene::MainQuadTree;
QuadTree* Scene::AuxQuadTree;
std::vector<Scene::EntityReference>* Scene::DanglingEntityReferences;
std::map<int*, int>* Scene::DanglingEntityReferencesMap;
std::vector<Character*>     Scene::CharactersList;
std::vector<Model*>         Scene::ModelsList;
std::vector<SoundEmitter*>  Scene::SoundEmittersList;

uint32_t Scene::QuadTreeNodesAllocated;
Scene::QuadTreeNode* Scene::MainQuadTreeNodes;
Scene::QuadTreeNode* Scene::AuxQuadTreeNodes;
short Scene::_A120E8 = -1;
int Scene::_A3DD40;

//  Purpose: which Scene instance created the process-wide quad-tree pool and
//  tree objects, so Scene::_895F50 only frees them from their owner. Native has
//  a single live Scene, while the port keeps the frontend and the mission scene
//  as separate objects that each release on their own path.
static Scene* g_QuadTreePoolOwner;

int Scene::RealTimeMs;
int Scene::GameTimeMs;
int Scene::NextUpdateTime;
int Scene::TotalFrames;
int Scene::NewFrameNumber;
bool Scene::IsRewindBufferInUse = true;
bool Scene::NewGameRequested;
bool Scene::LoadingAssetBlock;
float Scene::RealTimePassed;
float Scene::TimePassed;
UINT64 Scene::CreationTime;
int* Scene::RewindBuffer1DataPtr;
int* Scene::RewindBuffer2DataPtr;
int Scene::_A3DA80[100];
int Scene::_A3D8D8[100];
int Scene::_A3DC38[4];
int Scene::_A3DC24;
int Scene::_A3DC28;
int Scene::_A3DC1C;
int Scene::_A3DC40;
int Scene::UpdateOrBlockingListSize;
bool Scene::_A3D858;
float   Scene::FrameRateHistory[100];
int Scene::FrameRateHistoryIndex;
float   Scene::FrameTimeTotal;
bool Scene::_A3D890;

int Scene::PreBlocksUnloadedCommand;
int Scene::BlocksUnloadedCommand;
int Scene::InvalidatePlaceholderModelCommand = -1;
int Scene::RewindOrRetryFinishedCommand = -1;

void Scene::AllocateMainQuadTreeNodes(const unsigned int num, const AllocatorIndex allocind)
{
    if (MainQuadTreeNodes)
        return;

    QuadTreeNodesAllocated = num;
    //  Value-initialize the pool: a recreated tree reuses the same heap block
    //  and stale field_18 parent links from the old tree formed cycles when
    //  GetCellCenter walked them (hit on MoviePlayer::DeallocateStream ->
    //  _896BA0 during the intro).
    MainQuadTreeNodes = new QuadTreeNode[num]();

    //  Free-list links: cell i points at i + 1, the last cell terminates.
    for (uint32_t i = 0; i < num - 1; ++i)
        MainQuadTreeNodes[i].field_0[0] = (short)(i + 1);

    MainQuadTreeNodes[num - 1].field_0[0] = -1;
    _A120E8 = 0;
}

void Scene::AllocateAuxQuadTreeNodes(const uint32_t num, const AllocatorIndex allocIndex)
{
    if (AuxQuadTreeNodes)
        return;

    AuxQuadTreeNodes = new QuadTreeNode[num]();
    if (num - 1 > 0)
    {
        for (uint32_t i = 0; i < num - 1; ++i)
            AuxQuadTreeNodes[i].field_8[2] = i;
    }

    AuxQuadTreeNodes[num - 1].field_8[2] = -1;
}

Scene::Scene() : Folder_()
{
    MESSAGE_CLASS_CREATED(Scene);

    m_PlayMode = MODE_STOP;
    m_NodesWithUpdateOrBlockingScripts = NULL;
    m_FrameBuffer_1 = new FrameBuffer(0, 36, 2);
    m_FrameBuffer_2 = new FrameBuffer(0, 36, 2);
    m_SharedProbe = (CollisionProbe*)tCollisionProbe->CreateNode();
    SceneInstance = this;
    m_GameCamera = nullptr;
    m_EditorCamera = nullptr;
    m_QuadTreesAllocated = false;
    StoreGameCamera();
    m_CameraPosition = { 10000.f, -10000.f, 50000.f, 0.f };
    m_SaveGameSize = NULL;
    NextUpdateTime = NULL;
    RealTimeMs = NULL;
    GameTimeMs = NULL;
    m_RewindResumeTimeMs = NULL;
    m_InitMode = NULL;
    CreationTime = Timer::GetMilliseconds();
    m_TimeMultiplier = 1.f;
    field_118 = 1.f;
    m_RewindTimeMultiplier = 1.f;
    m_FixedFramerate = false;
    m_FixedFramerateVal = 0.039999999f;

    for (unsigned int i = 0; i < 31; i++)
    {
        m_FrameBuffers[i] = new FrameBuffer(100, 20, 2);
        g_GfxInternal->SetBufferRenderBufferPointerByIndex(i, m_FrameBuffers[i]);
    }

    m_List_5.resize(1024);
    m_RewindBuffer1 = nullptr;
    m_RewindBuffer2 = nullptr;
    RewindBuffer1DataPtr = nullptr;
    RewindBuffer2DataPtr = nullptr;
    field_C8 = NULL;
    m_SaveLoadState = STATE_DONE;
    m_SaveData = nullptr;
    m_MemoryCards = nullptr;
    m_WindMode = NULL;
    field_1A8 = NULL;
    m_WindPause = false;
    field_1AA = NULL;
    m_FlushRewindRequested = false;
    m_SharedProbe->SetFlags(0x20);

    for (unsigned int i = 0; i < 8; i++)
    {
        m_LoadedBlocks[i] = nullptr;
        field_1D0[i] = NULL;
    }

    memset(_A3DA80, NULL, sizeof(_A3DA80));
    memset(_A3D8D8, NULL, sizeof(_A3D8D8));
    memset(_A3DC38, NULL, sizeof(_A3DC38));

    field_268 = NULL;
    m_ActiveCamera = nullptr;

    RewindOrRetryFinishedCommand = GetCommandByName("rewind_or_retry_finished(integer)");
    BuildSceneTree();
    AllocateRewindBuffer();

    m_AssetBlockInfo = new AssetInfo();
}

Scene::~Scene()
{
    MESSAGE_CLASS_DESTROYED(Scene);

    FreeRewindBuffer();
    ReleaseQuadTreeAndRenderlist();
    m_SharedProbe->Destroy();

    for (unsigned int i = 0; i < 31; ++i)
    {
        if (m_FrameBuffers[i])
            delete m_FrameBuffers[i];
        g_GfxInternal->SetBufferRenderBufferPointerByIndex(i, nullptr);
    }

    delete m_FrameBuffer_1;
    delete m_FrameBuffer_2;

    if (IsRewindBufferInUse && m_RewindBuffer1)
    {
        LogDump::LogA("Free rewind buffer\n");
        ResetRewindBuffer(true);

        if (m_RewindBuffer1)
            delete m_RewindBuffer1;

        if (m_RewindBuffer2)
            delete m_RewindBuffer2;
    }

    _A3DD40 = NULL;
}

void Scene::Destroy()
{
    ResetRewindBuffer(true);
    g_SceneSaveLoad->ResetSavedPlayMode();
    SoundSlot::DeallocateStreams(nullptr);

    if (GetFragment())
    {
        if (g_AssetManager->m_LoadBlocks)
        {
            m_PlayMode = MODE_STOP;
            UnloadLoadedFolders();
        }

        SetFragment(nullptr);

        FrameBasedSubAllocator* allocator = (FrameBasedSubAllocator*)MemoryManager::AllocatorsList[Asset::AllocatorIndexByBlockType(0)];
        if (strcmp(allocator->GetAllocatorName(), "FrameBasedSubAllocator") == NULL)
            allocator->RemoveLast();
    }

    //  Native @895ECA calls Node::Destroy (@88F770) directly via the
    //  Folder thunk @87F080; a virtual ((Folder_*)this)->Destroy()
    //  redispatches to Scene::Destroy and recurses infinitely.
    Node::Destroy();

    g_AssetManager->m_BlocksUnloaded = false;

    g_AssetManager->_8794B0(nullptr);

    int32_t assetIndex = g_AssetManager->FindFirstLoadedAsset(0);
    if (assetIndex)
    {
        for (Asset* asset = g_AssetManager->m_ResourcesInstancesList[assetIndex]; asset; asset = g_AssetManager->GetNextLoadedAsset(asset))
        {
            LogDump::LogA("UNFREED ASSET: %s, refcount=%d\n", asset->GetName(), asset->m_Flags.ReferenceCount);
        }
    }
}

//  Forward declaration: defined below with the scene-init
//  broadcasts (@721DE0 family); the first-mission bridge in
//  Update also uses it for the load_ctrl exhausted walk.
static void BroadcastInitMethod(Node* node, const int scriptId);

#ifdef PLATFORM_LINUX
static FollowCamera missionCamera;
//  Follow-camera orientation owned by the Linux mission bridge. Native camera
//  scripts can leave this scene's camera rolled/inverted when the bridge
//  places the player directly, so the bridge keeps the view upright and only
//  changes it on mouse orbit or the slide-wire ride.
static float missionCameraYaw = 0.f;
static float missionCameraPitch = 0.20f;

// Temporary slide-wire travel while the native wire velocity path remains
// incomplete. The authored hang clip now advances and renders, but is in
// place; carry the actor from the start to the authored cutscene-entry gate.
static bool wireRideActive = false;
static float wireRideT = 0.f;
static float wireRideElapsed = 0.f;
static float wireRideDuration = 1.f;
static float wireRideSpeed = 4.f;
static float wireRideAccel = 0.f;
static float wireRideDistance = 0.f;
static Vector4f wireRideFrom;
static Vector4f wireRideTo;
static Vector4f wireRideDelta;
static Node* wireRideOwner = nullptr;
static Node* wireRideEndMarker = nullptr;
static Node* wireRideCable = nullptr;
//  Optional experiment hook used by the TOD_FORCE_WIRE_STATE block below;
//  no scene lookup populates it yet, so the experiment stays inert.
Node* Scene::WireTravelCtrlNode = nullptr;

//  Mark a node subtree for transform refresh without walking a freed sibling.
//  Node::_88D230 trusts the live registry, which can still contain a chunk
//  freed through a path that bypassed Destroy (the opening ride exposed this).
//  Validate the vptr before touching the node, and stop at the first stale
//  link exactly like the render walk does.
static void MarkSubtreeForRefreshSafe(Node* node, int depth = 0, int budget = 8192)
{
    if (!node || depth > 64 || budget <= 0 || !Node::IsLiveRegisteredNode(node))
        return;
    const uintptr_t vptr = *reinterpret_cast<const uintptr_t*>(node);
    if (vptr < 0x1000000 || (vptr & 3) != 0)
        return;

    node->_484CC0(0);

    for (Node* child = node->m_FirstChild; child && budget > 0;)
    {
        if (!Node::IsLiveRegisteredNode(child))
            break;
        const uintptr_t childVptr = *reinterpret_cast<const uintptr_t*>(child);
        if (childVptr < 0x1000000 || (childVptr & 3) != 0)
            break;
        Node* const next = child->m_NextSibling;
        MarkSubtreeForRefreshSafe(child, depth + 1, --budget);
        child = next;
    }
}

// Aim the fallback camera along the spawn heading or a mouse-adjusted
// direction. NodeMatrix transposes stored rotations, so use the view basis.
static void AimFollowCamera(Camera* camera, float yaw, float pitch)
{
    using namespace DirectX;
    const XMVECTOR forward = XMVectorSet(std::sin(yaw) * std::cos(pitch), -std::sin(pitch),
                                         std::cos(yaw) * std::cos(pitch), 0.f);
    const XMMATRIX view = XMMatrixLookToLH(XMVectorZero(), forward, XMVectorSet(0, 1, 0, 0));
    const XMVECTOR q = XMQuaternionRotationMatrix(view);
    camera->SetOrient({ XMVectorGetW(q), XMVectorGetX(q), XMVectorGetY(q), XMVectorGetZ(q) });
}

//  Simple bridge-driven car for the open-world sandbox. The native
//  car_move_ctrl/vehicle_ai pipeline is not driven by the Linux startup bridge,
//  so this places a real vehicle_root model near the player and integrates it
//  kinematically while the player is "inside" (the player subtree is hidden and
//  follows the car so the follow camera stays on it).
struct BridgeDriveCar
{
    Node* vehicle = nullptr;
    bool driving = false;
    float yaw = 0.f;
    float speed = 0.f;
    Vector4f groundPos;
    std::vector<std::pair<Node*, uint32_t>> hiddenPlayerFlags;

    static void ApplyTransform(Node* car, const Vector4f& pos, const float heading)
    {
        if (!car)
            return;
        car->SetPosFast_Impl(Vector4f(pos.x, pos.y + 0.92f, pos.z, 0.f));
        car->SetOrient(Orientation(std::cos(heading * .5f), 0.f, -std::sin(heading * .5f), 0.f));
        MarkSubtreeForRefreshSafe(car);
    }

    Node* FindVehicle(Node* scene)
    {
        for (int i = 1; i <= 5; ++i)
        {
            char name[16];
            std::snprintf(name, sizeof(name), "Vehicle%02d", i);
            Node* const candidate = scene ? scene->FindNode(name) : nullptr;
            if (!candidate)
                continue;
            if ((EntityType::IsParentOf(tOverdoseVehicle, candidate) ||
                 (candidate->m_ScriptEntity && candidate->m_ScriptEntity->TypeName.m_Str &&
                  std::strstr(candidate->m_ScriptEntity->TypeName.m_Str, "vehicle_root"))) &&
                candidate->m_FirstChild)
                return candidate;
        }
        return nullptr;
    }

    void SpawnNear(Node* scene, const Vector4f& playerPos, const float heading)
    {
        vehicle = FindVehicle(scene);
        if (!vehicle)
        {
            LogDump::LogA((char*)"BRIDGE car: no vehicle_root found in scene\n");
            return;
        }
        yaw = heading;
        speed = 0.f;
        const float forwardX = std::sin(yaw), forwardZ = std::cos(yaw);
        const float leftX = -std::cos(yaw), leftZ = std::sin(yaw);
        groundPos = Vector4f(playerPos.x + forwardX * 1.5f + leftX * 2.6f,
                              playerPos.y,
                              playerPos.z + forwardZ * 1.5f + leftZ * 2.6f, 0.f);
        // Vehicle pool roots start Disabled/Invisible until a traffic or
        // mission system activates them; reveal the car subtree for our driver.
        std::function<void(Node*, int)> reveal = [&](Node* n, int depth) {
            if (!n || depth > 64)
                return;
            n->m_Flags.m_Flags &= ~(1u | 4u | 0x10000u);
            for (Node* c = n->m_FirstChild; c; c = c->m_NextSibling)
                reveal(c, depth + 1);
        };
        reveal(vehicle, 0);
        const bool posOwned = vehicle->m_Position && vehicle->m_Position->m_Owner == vehicle;
        ApplyTransform(vehicle, groundPos, yaw);
        LogDump::LogA((char*)"BRIDGE car: %s parked at (%.1f,%.1f,%.1f) (posOwned=%d); press F to enter/exit, W/S throttle, A/D steer\n",
                      vehicle->GetName() ? vehicle->GetName() : "?",
                      groundPos.x, groundPos.y, groundPos.z, posOwned ? 1 : 0);
    }

    void HidePlayerSubtree(Node* player, const bool hide)
    {
        if (!player)
            return;
        if (hide)
        {
            hiddenPlayerFlags.clear();
            std::function<void(Node*, int)> walk = [&](Node* n, int depth) {
                if (!n || depth > 64)
                    return;
                hiddenPlayerFlags.emplace_back(n, n->m_Flags.m_Flags);
                n->m_Flags.m_Flags |= 4u; // Invisible
                for (Node* c = n->m_FirstChild; c; c = c->m_NextSibling)
                    walk(c, depth + 1);
            };
            walk(player, 0);
        }
        else
        {
            for (auto& entry : hiddenPlayerFlags)
                if (Node::IsLiveRegisteredNode(entry.first))
                    entry.first->m_Flags.m_Flags = entry.second;
            hiddenPlayerFlags.clear();
        }
    }

    void Toggle(Node* player)
    {
        if (!vehicle || !Node::IsLiveRegisteredNode(vehicle) || !player)
            return;
        driving = !driving;
        speed = 0.f;
        if (driving)
        {
            HidePlayerSubtree(player, true);
            LogDump::LogA((char*)"BRIDGE car: entered %s at (%.1f,%.1f,%.1f)\n",
                          vehicle->GetName() ? vehicle->GetName() : "?",
                          groundPos.x, groundPos.y, groundPos.z);
        }
        else
        {
            HidePlayerSubtree(player, false);
            // Step the player out to the driver side of the parked car.
            const float leftX = -std::cos(yaw), leftZ = std::sin(yaw);
            player->SetPosFast_Impl(Vector4f(groundPos.x + leftX * 2.0f,
                                              groundPos.y,
                                              groundPos.z + leftZ * 2.0f, 0.f));
            MarkSubtreeForRefreshSafe(player);
            LogDump::LogA((char*)"BRIDGE car: exited at (%.1f,%.1f,%.1f)\n",
                          groundPos.x, groundPos.y, groundPos.z);
        }
    }

    void Update(Node* player, const Uint8* keys, const float dt, const int mouseX, const int mouseY, const bool orbit)
    {
        const bool fDown = keys[SDL_SCANCODE_F] || Platform_Linux::KeyWentDown(SDL_SCANCODE_F);
        static bool fHeld = false;
        if (fDown && !fHeld && vehicle)
            Toggle(player);
        fHeld = fDown;

        if (!driving || !vehicle)
            return;

        const float throttle = (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP] ? 1.f : 0.f)
            - (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN] ? 1.f : 0.f);
        const float steer = (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT] ? 1.f : 0.f)
            - (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT] ? 1.f : 0.f);
        const float step = std::clamp(dt, 0.f, .3f);

        if (throttle > 0.f)
            speed += 14.f * step;
        else if (throttle < 0.f)
            speed -= 18.f * step;
        else
        {
            const float decel = 6.f * step;
            speed = std::fabs(speed) <= decel ? 0.f : speed - (speed > 0.f ? decel : -decel);
        }
        speed = std::clamp(speed, -7.f, 22.f);

        if (std::fabs(speed) > .05f)
        {
            const float turnRate = 1.8f * std::min(1.f, std::fabs(speed) / 6.f);
            yaw += steer * turnRate * step * (speed >= 0.f ? 1.f : -1.f);
        }
        if (orbit)
            yaw += mouseX * .005f;

        const float forwardX = std::sin(yaw), forwardZ = std::cos(yaw);
        groundPos.x += forwardX * speed * step;
        groundPos.z += forwardZ * speed * step;

        ApplyTransform(vehicle, groundPos, yaw);
        missionCameraYaw = yaw;
        if (Scene::SceneInstance && Scene::SceneInstance->m_GameCamera)
            AimFollowCamera(Scene::SceneInstance->m_GameCamera, missionCameraYaw, missionCameraPitch);
    }
};

static BridgeDriveCar bridgeCar;
#include "../platform/linux/MapViewer.inl"
#endif

//  @892F50: recursive scene-subtree walk used by the scene-id flag
//  handling at the end of Scene::Update (@89805F). For every node in the
//  subtree (the node, then its children and their siblings) whose script
//  type derives from CollisionProbe, drop its cached collision query data
//  via CollisionProbe::ClearCache_Impl (@8B6130). The native body compares
//  the type chain (EntityType::Parent, native +0x24) against
//  tCollisionProbe (@A3DE38) and recurses through m_FirstChild (+0x44) /
//  m_NextSibling (+0x34).
static void ClearCollisionProbeCaches(Node* node)
{
    if (!node)
        return;

    if (node->m_ScriptEntity)
    {
        for (EntityType* type = node->m_ScriptEntity; type; type = type->Parent)
        {
            if (type == tCollisionProbe)
            {
                static_cast<CollisionProbe*>(node)->ClearCache_Impl();
                break;
            }
        }
    }

    for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
        ClearCollisionProbeCaches(child);
}

//  Purpose: interpolating replay of one transaction segment
//  (@0x8AA220, __thiscall(index, count, float blend)). Called while
//  the play mode is rewind and the game clock seeks across sealed
//  segment boundaries: every recorded property of the segment is
//  respawned through its type (CopyAndAllocate @+0x24) and pushed
//  through the entity setter (@86A860) at the blend factor the
//  caller publishes in TransactionBuffer::_A11C90 (@A11C90) -- number/
//  vector/quaternion values only, like the native type test -- then
//  the type's Delete (@+0xC) runs. Wrap markers continue at
//  BufferData[0]; script-thread records (index 0) carry no property
//  payload here and are consumed as their thread-size word says. The
//  blend factor is restored to 1 when the segment is done.
static void InterpolateTransactionSegment(TransactionBuffer* buffer, const int index, const int count, const float blend)
{
    if (!buffer || !buffer->BufferData)
        return;

    uint32_t* src = buffer->BufferData + index;
    uint32_t* end = src + count;
    TransactionBuffer::_A11C90 = blend;

    while (src < end)
    {
        const uint32_t header = *src++;
        if (header & 0x80000000)
        {
            const int consumed = (int)(src - buffer->BufferData) - index;
            src = buffer->BufferData;
            end = buffer->BufferData + (count - consumed);
            continue;
        }

        const uint32_t entityId = (((header & 0xF000) + 0x1000) << 8) | ((header >> 16) & 0x7FFF);
        const int propertyIndex = (int)(header & 0xFFF);
        Node* const entity = (Node*)g_AssetManager->FindEntityById(entityId);
        if (!entity || !entity->m_ScriptEntity)
            break;  //  Port guard: the native dereferences unchecked.
        if (propertyIndex == 0)
            continue;  //  @8AA2C8: script-thread record, header only.

        DataType* const propertyType = entity->m_ScriptEntity->PropertyByIndex(propertyIndex);
        if (!propertyType)
            break;  //  Port guard: the native dereferences unchecked.

        uint32_t temp[16] = {};
        const int payloadSize = propertyType->CopyAndAllocate((const char*)src, (char*)temp);
        if (payloadSize <= 0)
            break;  //  Port guard: native would loop on a zero-sized copy.
        src += payloadSize;

        if (propertyType == tNUMBER || propertyType == tVECTOR || propertyType == tQUATERNION)
            entity->_86A860(propertyIndex, temp);
        propertyType->Delete((char*)temp);
    }

    TransactionBuffer::_A11C90 = 1.f;
}

//  Purpose: seek one rewind transaction buffer to a game-clock time
//  (@0x8AAB70, __thiscall(timeMs, bool interpolate)). Called on both
//  rewind buffers from Scene::Update's rewind/recording walk: while the
//  target precedes the current node's start clock it steps backwards,
//  replaying each spanned segment through _8AA770 in reverse; while the
//  target reaches the current node's end clock it replays forwards until
//  the node straddling the target is current. With interpolate set it
//  then blends the straddling node at full weight and the node it left
//  at the fractional position of the target inside it (@8AA220). Size
//  (+0x08) tracks the replayed prefix. Returns the landed node's start
//  clock (GameTimeMs), or the tail entry's end clock at the sentinel.
static int SeekRewindBuffer(TransactionBuffer* buffer, const int targetMs, const bool interpolate)
{
    if (!buffer || buffer->List_1.empty())
        return 0;

    auto& entries = buffer->List_1;
    using EntryList = std::remove_reference_t<decltype(entries)>;
    const EntryList::iterator sentinel = entries.begin();
    EntryList::iterator current = buffer->ListHeadPtr;

    const auto nextOf = [&entries](EntryList::iterator it) -> EntryList::iterator
    {
        ++it;
        return it == entries.end() ? entries.begin() : it;
    };
    const auto prevOf = [&entries](EntryList::iterator it) -> EntryList::iterator
    {
        return it == entries.begin() ? std::prev(entries.end()) : std::prev(it);
    };
    const auto tailOf = [&entries]() -> decltype(*entries.end())
    {
        return *std::prev(entries.end());
    };

    //  Backward replay (@8AAB86): the native compares against the current
    //  node's start clock, or the tail's end clock at the sentinel.
    while (true)
    {
        const uint32_t compareMs = (current == sentinel)
            ? (uint32_t)tailOf().RealTimeMs : (uint32_t)current->GameTimeMs;
        if ((uint32_t)targetMs >= compareMs)
            break;
        if (current == sentinel)
            break;

        current = prevOf(current);
        const auto& entry = *current;
        if (buffer->_8AA770(entry.DataBufferSize, entry._f4, 0xFFFFFFFF))
            buffer->Size = (size_t)entry.DataBufferSize;
    }

    //  Forward replay (@8AABD0): the native compares against the current
    //  node's end clock (0xFFFFFFFF at the sentinel).
    while (true)
    {
        const uint32_t compareMs = (current == sentinel)
            ? 0xFFFFFFFFu : (uint32_t)current->RealTimeMs;
        if ((uint32_t)targetMs < compareMs)
            break;
        if (current == sentinel)
            break;

        const auto& entry = *current;
        //  NOTE: the native retries the same node when _8AA770 fails (the
        //  failure flushes the list in the port, which would invalidate the
        //  iterator), so the port stops instead.
        if (!buffer->_8AA770(entry._f4 + entry.DataBufferSize,
                             entry.TransactionBufferSize, 0xFFFFFFFF))
            break;
        buffer->Size = (size_t)(entry.TransactionBufferSize + entry._f4 + entry.DataBufferSize);
        current = nextOf(current);
    }

    if (interpolate && current != sentinel)
    {
        //  @8AAC36: advance once and blend the landed node at full weight.
        current = nextOf(current);
        if (current != sentinel)
        {
            const auto& entry = *current;
            InterpolateTransactionSegment(buffer, entry._f4,
                                          entry.TransactionBufferSize, 1.f);
        }

        //  @8AAC56: advance again; the fractional blend is computed from
        //  the node just left (its own end/start clocks).
        const EntryList::iterator blended = current;
        current = nextOf(current);

        float blend = 1.f;
        {
            const uint32_t prevEnd = (blended == sentinel)
                ? (uint32_t)tailOf().RealTimeMs : (uint32_t)blended->RealTimeMs;
            const uint32_t nextStart = (blended == sentinel)
                ? (uint32_t)tailOf().RealTimeMs : (uint32_t)blended->GameTimeMs;
            if (prevEnd != nextStart)
            {
                const float numerator = (float)(uint32_t)((uint32_t)targetMs - prevEnd);
                const float denominator = (float)(uint32_t)(nextStart - prevEnd);
                blend = 1.f - numerator / denominator;
            }
        }

        InterpolateTransactionSegment(buffer, blended->_f4,
                                      blended->TransactionBufferSize, blend);
    }

    buffer->ListHeadPtr = current;
    if (current == sentinel)
        return tailOf().RealTimeMs;
    return current->GameTimeMs;
}

//  Purpose: run-or-pop one registry thread the way both native thread
//  drivers do (@8962B1 / @893C69 tails): run the thread's handler
//  (@48E390), restart and reset it (@48EDA0) when it gained a saved
//  callstack or a suspend depth signal, then clear the suspend bit
//  and pop/adjust the stack (@48E630). Operates on the node's live
//  script thread; no-ops for thread-less nodes.
static void RunRegistryThread(Node* node)
{
    if (!node || !node->m_ScriptData || !node->m_ScriptData->m_ScriptThread)
        return;

    ScriptThread* const thread = node->m_ScriptData->m_ScriptThread;
    thread->RunActiveThreadFunction();
    if (thread->HasCallStackRef() ||
        (thread->IsMarkedForSuspend() || thread->CallStackDepth() > 1))
        thread->RunRestAndReset();

    //  Native @8962FD: re-read the thread, test the HasScriptNode flag
    //  word bit, clear it and pop/adjust the stack.
    if (node->m_ScriptData && node->m_ScriptData->m_ScriptThread &&
        node->m_ScriptData->m_ScriptThread->HasScriptNodeFlag())
    {
        node->m_ScriptData->m_ScriptThread->ClearHasScriptNodeFlag();
        node->m_ScriptData->m_ScriptThread->AdjustAndPopStack();
    }
}

//  Purpose: the forged-callback thread pump (@0x893BC0, stored as the
//  GfxInternal scene callback at [@A35E04]+0x3C by the @896180 tick).
//  Called by the frame pacer (CallSceneCallback, phase 2) to advance
//  the script threads in 256-entry pages while the frame waits: it
//  runs one due registry thread of the active category (@A3DC24,
//  entry flags bits 22-23) per call, advancing the per-category
//  cursor (@A3DC38), and reports done (1) when every category has
//  been pumped. Phase 0 resets the pump to category 2.
static char ThreadPump893BC0(const int phase)
{
    if (phase == 0)
    {
        Scene::_A3DC28 = Scene::_A3DC40;
        Scene::_A3DC24 = 2;
        return 0;
    }
    if (phase == 2)
        return 1;

    const int total = Scene::SceneInstance
        ? Scene::SceneInstance->m_NodesWithUpdateOrBlockingScripts : 0;
    if (total <= 0 || Node::NodesWithUpdateOrBlockingScripts.empty())
        return 1;

    int& cursor = Scene::_A3DC38[Scene::_A3DC24];
    if (total <= cursor)
        cursor = 0;
    int index = cursor;
    const int page = index >> 8;
    Scene::_A3DC1C = page;

    while (index < total)
    {
        if ((page + 1) * 0x100 <= index)
            break;
        ++index;
        Node::NodeInfo& info = Node::NodesWithUpdateOrBlockingScripts[index - 1];
        const uint32_t raw = *reinterpret_cast<uint32_t*>(&info.m_Flags);
        if (((raw >> 0x16) & 3) == (uint32_t)Scene::_A3DC24)
        {
            RunRegistryThread(info.m_Node);
            break;
        }
        if (index == Scene::_A3DC28)
            break;
    }
    if (index >= total)
        index = 0;
    Scene::_A3DC38[Scene::_A3DC24] = index;
    if (index == Scene::_A3DC28)
    {
        if (++Scene::_A3DC24 > 3)
            return 1;
        Scene::_A3DC28 = Scene::_A3DC38[Scene::_A3DC24];
    }
    return 0;
}

//  Purpose: install or clear the forged scene callback on the
//  [@A35E04] input object (the GfxInternal singleton in the port).
//  enable=true (@896348 tick tail): callback @893BC0 at +0x3C and
//  gain 2.0f at +0x38 (m_Time_1). enable=false (@8975DB Update tail):
//  callback cleared and gain 0. Runs every supported frame / once
//  per Update respectively.
static void SetForgedSceneCallback(const bool enable)
{
    if (!g_GfxInternal)
        return;
    g_GfxInternal->m_SceneCallback = enable ? &ThreadPump893BC0 : nullptr;
    g_GfxInternal->m_Time_1 = enable ? 2.f : 0.f;
}

//  Purpose: script-thread tick driver (@0x896180, __thiscall; the
//  second of the two native thread drivers, called every frame from
//  Scene::Update's game tick when the scaled time is positive and
//  the play mode is not stop). Runs the due threads of the
//  update/blocking registry (@A11CC0) in round-robin slices: each
//  frame bucket (@A3DCE0 & 0xF, 16 slices) runs its threads'
//  handlers (@48E390), restarts them (@48EDA0) when they gained a
//  saved callstack or a suspend signal, and pops them (@48E630)
//  when flagged; entries whose quad-tree LOD distance is far read
//  clear their priority bit. Category-1 entries (flags bits 18-19
//  == 01) dispatch straight (the node Update + thread run at
//  @8962F2). With no registry the driver recounts (@895480) and
//  pumps with the category driver (@893BC0). Closes by forging the
//  input-callback pair at [0xA35E04]+0x38/0x3C (see Update's
//  time-scaling tail for the reverse reset).
//  Port-only diagnostic (TOD_SCRIPT_CENSUS). Answers "why do loaded scripted
//  nodes never fire?" by tallying, every 300 frames: the tree's script threads
//  and their idle reason (never invoked / empty callstack / sleeping with the
//  never-wake sentinel / suspended / frame wait), plus the per-frame outcome of
//  the registry guard in the tick below. Native has no equivalent pass; this
//  reads state only and never changes dispatch.
extern unsigned int g_ScriptHandlerInvocations;
extern unsigned int g_DispatchSends, g_DispatchNoThread, g_DispatchEmptyStack,
                    g_DispatchHandled, g_DispatchUnmatched;
extern unsigned int g_SendTotal, g_SendHandled, g_SendStarted, g_SendDropped,
                    g_SendDroppedScripted, g_SendDroppedPlain, g_SendBadTarget;
extern std::map<short, unsigned int> g_DroppedById;
extern std::map<std::string, unsigned int> g_DroppedByType, g_DropCauseById,
                                           g_DroppedScriptedByType;
static int g_RegistryNoThread, g_RegistryCleared, g_RegistryFiltered,
           g_RegistryRanThread, g_RegistryRanUpdate;

static void ScriptCensusTick()
{
    if (!std::getenv("TOD_SCRIPT_CENSUS"))
        return;
    //  Interval override (TOD_CENSUS_EVERY): the default 120 is tuned for a
    //  full-length run, but software rendering can need minutes for that many
    //  frames while a native-dispatch experiment crashes long before. A small
    //  interval gets the same tallies out of those short runs.
    static const int censusEvery = [] {
        const char* env = std::getenv("TOD_CENSUS_EVERY");
        const int value = env ? atoi(env) : 0;
        return value > 0 ? value : 120;
    }();
    static int censusTicks = 0;
    if ((++censusTicks % censusEvery) != 0)
        return;

    int nodes = 0, scriptData = 0, threads = 0, neverRan = 0, emptyStack = 0,
        liveStack = 0, sleeping = 0, parkedNoWake = 0, suspended = 0,
        waitFrame = 0, priority = 0;
    std::unordered_set<Node*> seen;
    std::vector<Node*> pending;
    if (Scene::SceneInstance)
        pending.push_back(Scene::SceneInstance);
    while (!pending.empty())
    {
        Node* const node = pending.back();
        pending.pop_back();
        if (!node || !seen.insert(node).second)
            continue;
        ++nodes;
        for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
            pending.push_back(child);

        if (!node->m_ScriptData)
            continue;
        ++scriptData;
        ScriptThread* const thread = node->m_ScriptData->m_ScriptThread;
        if (!thread)
            continue;
        ++threads;
        if (thread->HandlerRunCount() == 0)
            ++neverRan;
        if (thread->CallStackSize() <= 0)
            ++emptyStack;
        else
            ++liveStack;
        if (thread->IsSleeping())
            ++sleeping;
        //  SleepUntil(-1) with no frame wait is RunActiveThreadFunction's
        //  handler-spin sentinel: the thread is parked for the rest of the run.
        if (thread->IsSleeping() && thread->SleepUntil() == -1 && thread->WaitForFrame() == -1)
            ++parkedNoWake;
        if (thread->IsSuspended())
            ++suspended;
        if (thread->WaitForFrame() >= 0)
            ++waitFrame;
        if (thread->IsPriority())
            ++priority;
    }

    LogDump::LogA((char*)"SCRIPTCENSUS nodes=%d scriptData=%d threads=%d neverRan=%d "
                  "emptyStack=%d liveStack=%d sleeping=%d parkedNoWake=%d suspended=%d "
                  "waitFrame=%d priority=%d registry=%zu runThread=%d runUpdate=%d "
                  "skipNoThread=%d skipCleared=%d skipFiltered=%d invocations=%u\n",
                  nodes, scriptData, threads, neverRan, emptyStack, liveStack, sleeping,
                  parkedNoWake, suspended, waitFrame, priority,
                  Node::NodesWithUpdateOrBlockingScripts.size(),
                  g_RegistryRanThread, g_RegistryRanUpdate, g_RegistryNoThread,
                  g_RegistryCleared, g_RegistryFiltered, g_ScriptHandlerInvocations);
    LogDump::LogA((char*)"SCRIPTCENSUSDISPATCH sends=%u noThread=%u emptyStack=%u "
                  "handled=%u unmatched=%u\n",
                  g_DispatchSends, g_DispatchNoThread, g_DispatchEmptyStack,
                  g_DispatchHandled, g_DispatchUnmatched);
    //  Whole-game send outcome (see Node::TriggerGlobalScript). "dropped" is
    //  the number of script commands that reached nothing at all: no running
    //  thread frame and no entity ScriptsList entry to start. Those are the
    //  scripts that "never fire".
    LogDump::LogA((char*)"SCRIPTCENSUSSENDS total=%u handled=%u started=%u dropped=%u "
                  "(scripted=%u plain=%u) badTarget=%u\n",
                  g_SendTotal, g_SendHandled, g_SendStarted, g_SendDropped,
                  g_SendDroppedScripted, g_SendDroppedPlain, g_SendBadTarget);
    //  Where the drops happened: which guard rejected the send, split by whether
    //  the target owned a ScriptThread. "noScriptInfo.scripted" is the one that
    //  matters - a scripted node whose command belongs to its own state machine
    //  never received it.
    if (!g_DropCauseById.empty())
    {
        std::vector<std::pair<unsigned int, std::string>> ordered;
        ordered.reserve(g_DropCauseById.size());
        for (const auto& entry : g_DropCauseById)
            ordered.emplace_back(entry.second, entry.first);
        std::sort(ordered.begin(), ordered.end(),
                  [](const std::pair<unsigned int, std::string>& a,
                     const std::pair<unsigned int, std::string>& b) { return a.first > b.first; });
        char line[900];
        int length = snprintf(line, sizeof(line), "SCRIPTCENSUSDROPCAUSE");
        for (const auto& entry : ordered)
        {
            length += snprintf(line + length, sizeof(line) - length, " %s=%u",
                               entry.second.c_str(), entry.first);
            if (length >= (int)sizeof(line) - 60)
            {
                LogDump::LogA((char*)"%s\n", line);
                length = snprintf(line, sizeof(line), "SCRIPTCENSUSDROPCAUSE(cont)");
            }
        }
        LogDump::LogA((char*)"%s\n", line);
    }
    //  Which (entity type, command) pairs lose their sends. A scripted type in
    //  this list is a script that should be running and is not.
    if (!g_DroppedByType.empty())
    {
        std::vector<std::pair<unsigned int, std::string>> ordered;
        ordered.reserve(g_DroppedByType.size());
        for (const auto& entry : g_DroppedByType)
            ordered.emplace_back(entry.second, entry.first);
        std::sort(ordered.begin(), ordered.end(),
                  [](const std::pair<unsigned int, std::string>& a,
                     const std::pair<unsigned int, std::string>& b) { return a.first > b.first; });
        char line[900];
        int length = snprintf(line, sizeof(line), "SCRIPTCENSUSLOSTBYTYPE pairs=%zu:", ordered.size());
        for (size_t i = 0; i < ordered.size() && i < 20; ++i)
        {
            length += snprintf(line + length, sizeof(line) - length, " %s=%u",
                               ordered[i].second.c_str(), ordered[i].first);
            if (length >= (int)sizeof(line) - 100)
            {
                LogDump::LogA((char*)"%s\n", line);
                length = snprintf(line, sizeof(line), "SCRIPTCENSUSLOSTBYTYPE(cont):");
            }
        }
        LogDump::LogA((char*)"%s\n", line);
    }
    //  Drops whose target already owned a ScriptThread: the command belonged to
    //  that thread's state machine and the dispatch did not match any frame of
    //  its call stack. This is the shortlist of genuinely lost script commands
    //  (everything else here is a command the entity type does not implement).
    if (!g_DroppedScriptedByType.empty())
    {
        std::vector<std::pair<unsigned int, std::string>> ordered;
        ordered.reserve(g_DroppedScriptedByType.size());
        for (const auto& entry : g_DroppedScriptedByType)
            ordered.emplace_back(entry.second, entry.first);
        std::sort(ordered.begin(), ordered.end(),
                  [](const std::pair<unsigned int, std::string>& a,
                     const std::pair<unsigned int, std::string>& b) { return a.first > b.first; });
        char line[900];
        int length = snprintf(line, sizeof(line), "SCRIPTCENSUSSCRIPTRECEIVERS pairs=%zu:", ordered.size());
        for (size_t i = 0; i < ordered.size() && i < 20; ++i)
        {
            length += snprintf(line + length, sizeof(line) - (size_t)length, " %s=%u",
                               ordered[i].second.c_str(), ordered[i].first);
            if (length >= (int)sizeof(line) - 100)
            {
                LogDump::LogA((char*)"%s\n", line);
                length = snprintf(line, sizeof(line), "SCRIPTCENSUSSCRIPTRECEIVERS(cont):");
            }
        }
        LogDump::LogA((char*)"%s\n", line);
    }
    if (!g_DroppedById.empty())
    {
        std::vector<std::pair<unsigned int, short>> ordered;
        ordered.reserve(g_DroppedById.size());
        for (const auto& entry : g_DroppedById)
            ordered.emplace_back(entry.second, entry.first);
        std::sort(ordered.begin(), ordered.end(),
                  [](const std::pair<unsigned int, short>& a,
                     const std::pair<unsigned int, short>& b) { return a.first > b.first; });
        char line[900];
        int length = snprintf(line, sizeof(line), "SCRIPTCENSUSDROPPED ids=%zu:", ordered.size());
        for (size_t i = 0; i < ordered.size() && i < 24; ++i)
        {
            const unsigned short id = (unsigned short)ordered[i].second;
            const char* const name = id < GlobalCommandsList.size()
                                         ? GlobalCommandsList[id].GetFullName() : nullptr;
            length += snprintf(line + length, sizeof(line) - length, " 0x%x(%s)=%u",
                               (unsigned)id, name ? name : "?", ordered[i].first);
            if (length >= (int)sizeof(line) - 80)
            {
                LogDump::LogA((char*)"%s\n", line);
                length = snprintf(line, sizeof(line), "SCRIPTCENSUSDROPPED(cont):");
            }
        }
        LogDump::LogA((char*)"%s\n", line);
    }

    //  Per-class breakdown of the parked threads. "Parked" means Sleeping with
    //  SleepUntil(-1): RunActiveThreadFunction's unsigned comparison can never
    //  satisfy it, so only an external trigger can resume the thread. Grouping
    //  by node name shows whether the parked population is idle scenery scripts
    //  (expected) or the mission/director/trigger machinery (a defect).
    std::map<std::string, int> parkedByClass;
    std::map<std::string, int> liveByClass;
    //  Progress census: how many handler invocations each class gained since
    //  the previous census. A class with no gain is frozen: it ran at startup
    //  and then never advanced again, which is exactly the symptom reported as
    //  "the scripts never fire". This distinguishes real work per frame from
    //  threads that are awake but stuck on one state.
    //
    //  The baseline is per scene instance: a mission load replaces the whole
    //  node tree, so a class present in both scenes restarts at zero and would
    //  otherwise be miscounted as frozen. Clearing on instance change also
    //  stops the first post-load census from labelling every brand-new class
    //  "active" simply because it has no baseline entry yet.
    static std::map<std::string, unsigned int> previousInvocations;
    static const Scene* previousScene = nullptr;
    static bool haveBaseline = false;
    if (Scene::SceneInstance != previousScene)
    {
        previousInvocations.clear();
        previousScene = Scene::SceneInstance;
        haveBaseline = false;
    }
    std::map<std::string, unsigned int> currentInvocations;
    std::map<std::string, int> activeByClass;
    std::map<std::string, int> frozenByClass;
    for (Node* const node : seen)
    {
        ScriptThread* const thread =
            (node && node->m_ScriptData) ? node->m_ScriptData->m_ScriptThread : nullptr;
        if (!thread)
            continue;
        const char* const name = node->GetName();
        const std::string key = name ? name : "?";
        const unsigned int count = thread->HandlerRunCount();
        //  Before the baseline exists every class is unmeasured, not active.
        auto previous = previousInvocations.find(key);
        if (haveBaseline)
        {
            if (previous == previousInvocations.end() || count > previous->second)
                ++activeByClass[key];
            else
                ++frozenByClass[key];
        }
        unsigned int& slot = currentInvocations[key];
        slot += count;
        if (thread->IsSleeping() && thread->SleepUntil() == -1 && thread->WaitForFrame() == -1)
            ++parkedByClass[key];
        else
            ++liveByClass[key];
    }
    previousInvocations.swap(currentInvocations);
    haveBaseline = true;
    //  LogDump's line buffer is 1024 bytes, so emit the class tallies as a
    //  series of lines, biggest population first: the parked set is what
    //  matters and it must never be cut off by a truncating single line.
    auto emitTallies = [](const char* tag, std::map<std::string, int>& tallies) {
        std::vector<std::pair<int, std::string>> ordered;
        ordered.reserve(tallies.size());
        for (const auto& entry : tallies)
            ordered.emplace_back(entry.second, entry.first);
        std::sort(ordered.begin(), ordered.end(),
                  [](const std::pair<int, std::string>& a, const std::pair<int, std::string>& b) {
                      return a.first != b.first ? a.first > b.first : a.second < b.second;
                  });
        char line[900];
        int length = snprintf(line, sizeof(line), "%s total=%zu:", tag, ordered.size());
        for (const auto& entry : ordered)
        {
            const int needed = (int)entry.second.size() + 24;
            if (length + needed >= (int)sizeof(line))
            {
                LogDump::LogA((char*)"%s\n", line);
                length = snprintf(line, sizeof(line), "%s:", tag);
            }
            length += snprintf(line + length, sizeof(line) - length, " %s=%d",
                               entry.second.c_str(), entry.first);        }
        if (length > 0)
            LogDump::LogA((char*)"%s\n", line);
    };
    emitTallies("SCRIPTCENSUSPARK", parkedByClass);
    emitTallies("SCRIPTCENSUSLIVE", liveByClass);
    emitTallies("SCRIPTCENSUSACTIVE", activeByClass);
    emitTallies("SCRIPTCENSUSFROZEN", frozenByClass);
    g_RegistryNoThread = g_RegistryCleared = g_RegistryFiltered = 0;
    g_RegistryRanThread = g_RegistryRanUpdate = 0;
}

static void RunThreadTick896180(Scene* scene)
{
    if (Node::NodesWithUpdateOrBlockingScripts.empty())
    {
        if (!Scene::MainQuadTree)
        {
            //  Native @89619D: no registry and no main quad tree --
            //  walk the scene's first children with the realtime
            //  service (@88E1E0 recursion).
            for (Node* node = scene->m_FirstChild; node; node = node->m_NextSibling)
                node->_88E1E0();
        }
        else
        {
            //  Native @895480 recounts the registry, then falls into
            //  the (now re-entered) thread loop; with no entries left it
            //  just forges the callback below.
            scene->CountBlockingScriptNodes();
        }
        SetForgedSceneCallback(true);
        return;
    }

    int bucket = (int)(Scene::NextUpdateTime & 0xF);
    if (bucket < 0)
        bucket = (bucket - 1 | ~0xF) + 1;

    const int total = scene->m_NodesWithUpdateOrBlockingScripts;
    for (int index = 0; index < total; ++index)
    {
        Node::NodeInfo& info = Node::NodesWithUpdateOrBlockingScripts[index];
        Node* const node = info.m_Node;
        if (!node || !node->m_ScriptData || !node->m_ScriptData->m_ScriptThread)
        {
            ++g_RegistryNoThread;
            continue;
        }

        const uint32_t raw = *reinterpret_cast<uint32_t*>(&info.m_Flags);
        if (raw & 1)
        {
            ++g_RegistryCleared;
            continue;
        }
        const bool category1 = (raw & 0x20000) && (raw & 0xC00000) == 0x400000;
        if (!(raw & 0x10000) && !category1)
        {
            ++g_RegistryFiltered;
            continue;
        }

        const int priorityBit = (raw >> 0x15) & 1;
        bool runThread = false;

        //  Native @8961F2..#89629A. Bit 24 bypasses the round-robin slice;
        //  otherwise the entry is only considered on its slice index with
        //  bit 20 set. Both of those short-circuit into @89628F, which
        //  services the thread when the priority bit (21) is set, and the
        //  LOD branch on a real quad tree can also veto the run.
        const bool sliced = (index & 0xF) == bucket && (raw & 0x100000);
        if ((raw & 0x1000000) || !sliced)
        {
            runThread = priorityBit != 0;
        }
        else if (node->m_QuadTree)
        {
            //  @896248..#896275: near when traverse^2 >= lod, or when the
            //  quad tree's cutscene/hidden bit (+0x50 bit 5) is set; far
            //  otherwise.
            const uint32_t traverse = (uint32_t)node->m_QuadTree->m_TraverseDistance;
            const uint32_t lod = (uint32_t)node->m_QuadTree->m_LodDistance;
            const bool far = traverse * traverse < lod &&
                             (node->m_QuadTree->field_4D & 0x20) == 0;
            if (far)
            {
                //  @896275: far entries only lose their priority bit; they
                //  never run on this slice.
                if (priorityBit)
                    *reinterpret_cast<uint32_t*>(&info.m_Flags) &= ~0x200000u;
            }
            else
            {
                //  @896262: near entries gain the priority bit and run.
                if (!priorityBit)
                    *reinterpret_cast<uint32_t*>(&info.m_Flags) |= 0x200000u;
                runThread = true;
            }
        }
        else
        {
            runThread = priorityBit != 0;
        }

        if (!runThread)
            continue;
        if (category1)
        {
            ++g_RegistryRanThread;
            RunRegistryThread(node);
        }
        //  Native @896324 calls the node Update whenever entry flag bit
        //  16 is set, both for category-1 entries (after their thread)
        //  and for the plain registry entries.
        if (raw & 0x10000)
        {
            ++g_RegistryRanUpdate;
            node->Update();
        }
    }

    ScriptCensusTick();
    SetForgedSceneCallback(true);
}

void Scene::Update()
{
    //  @897450. Frame timing, time scaling, the save/load state machine,
    //  the rewind recording walk and the thread tick driver below are all
    //  ported from the TOD-GOG.exe plaintext bodies.

    //  Port-only diagnostic (TOD_SCRIPT_CENSUS): record the gate values that
    //  decide whether the frame ever reaches the thread pump, so a census that
    //  stops printing can be attributed to the exact early-out (init mode,
    //  paused, or the Ticks() gating in KapowEngineClass) instead of guessed.
    if (std::getenv("TOD_SCRIPT_CENSUS"))
    {
        //  Same interval as the census itself (TOD_CENSUS_EVERY, default 300),
        //  so a short software-rendered run prints the gate before it exits.
        static const int gateEvery = [] {
            const char* env = std::getenv("TOD_CENSUS_EVERY");
            const int value = env ? atoi(env) : 0;
            return value > 0 ? value : 300;
        }();
        static int gateTicks = 0;
        if ((++gateTicks % gateEvery) == 0)
            LogDump::LogA((char*)"SCRIPTCENSUSGATE frame=%d playMode=%d initMode=%d timePassed=%.4f "
                          "saveLoad=%d realMs=%d mult=%.3f scale=%.3f resumeFlag=%d "
                          "registry=%zu sceneCount=%d\n",
                          gateTicks, (int)m_PlayMode, (int)m_InitMode, (double)TimePassed,
                          (int)m_SaveLoadState, (int)RealTimeMs,
                          (double)m_TimeMultiplier, (double)field_118, field_128,
                          Node::NodesWithUpdateOrBlockingScripts.size(),
                          m_NodesWithUpdateOrBlockingScripts);
    }

    //  Port-only diagnostic (TOD_FRAME_TIME): per-section wall time of the
    //  scene update. A software-rendered mission frame costs hundreds of
    //  milliseconds, and since a cutscene movie advances one movie frame per
    //  rendered frame, that cost is what stretches a 30-second cutscene into
    //  minutes. The marks below attribute the cost to a section instead of
    //  guessing; nothing is enabled unless the variable is set.
    static const bool updatePhaseTime = std::getenv("TOD_FRAME_TIME") != nullptr;
    using UpdatePhaseClock = std::chrono::steady_clock;
    UpdatePhaseClock::time_point updatePhaseMark = UpdatePhaseClock::now();
    double updatePhaseMs[16] = {};
    const auto updatePhase = [&](const int slot) {
        if (!updatePhaseTime)
            return;
        const UpdatePhaseClock::time_point now = UpdatePhaseClock::now();
        updatePhaseMs[slot] +=
            std::chrono::duration_cast<std::chrono::microseconds>(now - updatePhaseMark).count() / 1000.0;
        updatePhaseMark = now;
    };

    //  ---- frame timing (@897459..@8974D2) ----
    const int64_t nowMs = (int32_t)Timer::GetMilliseconds();
    const int64_t elapsedMs = nowMs - (int64_t)CreationTime;
    CreationTime = (UINT64)nowMs;
    RealTimePassed = (float)elapsedMs * 0.001f;

    //  @89749D..@8974D2: clamp the frame time. The reference compares
    //  against the maximum first, then the minimum, with both bounds in
    //  .rdata of the full GOG image: @9B38F4 = 0.1f and @9B7288 = 0.0001f.
    //  A long stall therefore advances at most 0.1s, and a sub-0.1ms
    //  frame at least 0.0001s.
    if (RealTimePassed > 0.1f)            //  fcomip RealTimePassed, @9B38F4
        RealTimePassed = 0.1f;
    else if (RealTimePassed < 0.0001f)    //  comiss @9B7288, RealTimePassed
        RealTimePassed = 0.0001f;

    if (m_FixedFramerate)
        RealTimePassed = m_FixedFramerateVal;

#ifdef PLATFORM_LINUX
    const bool nativeMovement = std::getenv("TOD_NO_BRIDGE_MOVE") != nullptr;
    if (const char* map = std::getenv("TOD_VIEW_MAP"))
    {
        static MapViewer viewer;
        if (!viewer.ready)
        {
            viewer.Load(*this, map);
            m_ActiveCamera = m_GameCamera ? m_GameCamera : m_ActiveCamera;
            if (!m_ActiveCamera)
                std::exit(3);
            m_ActiveCamera->SetOffset(0);
            m_ActiveCamera->SetNearClip(.1f);
            m_ActiveCamera->SetFarClip(1200);
            m_ActiveCamera->SetFov(70);
        }
        viewer.Tick(m_ActiveCamera, std::clamp(RealTimePassed, 0.f, .15f));
        return;
    }
#endif

    //  ---- frame rate history (@8974EC..@897560) ----
    RealTimeMs += (int)(RealTimePassed * 1000.f);
    FrameRateHistory[FrameRateHistoryIndex] = RealTimePassed;
    if (++FrameRateHistoryIndex >= 100)
        FrameRateHistoryIndex = 0;

    FrameTimeTotal = 0.f;
    for (unsigned int i = 0; i < 100; ++i)
        FrameTimeTotal += FrameRateHistory[i];
    FrameTimeTotal *= 0.01f;

    //  @897568..@8975BA init-mode early-out: while the scene-init script
    //  (init_IntroCommon @7221D0) has m_InitMode set, log the elapsed time
    //  ("init: %.2f", @9CE8C0), service the realtime folder, run the node
    //  service walk (Node::_88E390 @88E390) and return before the gameplay
    //  update. The byte at scene+0x110 is m_InitMode (GetInitMode @892C90 /
    //  SetInitMode @70EEA0, the "initmode" script property).
    if (m_InitMode)
    {
        LogDump::LogA((char*)"init: %.2f\n", (double)RealTimeMs * 0.001);
        if (RealtimeFolder::Instance)
            RealtimeFolder::Instance->_892B10();
        _88E390();
        return;
    }

    if (RealtimeFolder::Instance)
    {
        NextUpdateTime = RealTimeMs;
        TimePassed = RealTimePassed;
        //  RealtimeFolder walk @0x892B10 (plaintext in
        //  TOD-GOG.exe; only a SecuROM slot thunk in the old
        //  dump): walks the folder's children with
        //  Node::_88E1E0 recursive realtime updates.
        RealtimeFolder::Instance->_892B10();
    }

    //  @8975DB: clear the forged scene-callback pair on [@A35E04]
    //  (+0x3C callback = 0, +0x38 gain = 0) -- the reverse of the
    //  tick driver's tail store. The tick re-forges it each frame.
    SetForgedSceneCallback(false);
    updatePhase(0);   //  frame timing / init mode / time scaling

    //  ---- time scaling (@8975E8..@89764A) ----
    if (m_PlayMode == MODE_REWIND || m_RewindResumeTimeMs > 0)
        TimePassed = (m_RewindTimeMultiplier * field_118) * RealTimePassed;
    else
        TimePassed = (field_118 * m_TimeMultiplier) * RealTimePassed;

    if (m_PlayMode == MODE_PAUSED)
    {
        //  @897630: a pending one-shot resume flag lets one frame of time
        //  through and is cleared; otherwise time is frozen.
        if (field_128 != 0)
            field_128 = 0;
        else
            TimePassed = 0.f;
    }

    //  ---- save/load state machine (@89764B..@897A56) ----
    //  Purpose: execute a pending savepoint operation synchronously,
    //  once, on the frame after CreateSavePoint (@895B80) /
    //  RestoreSavePoint (@895C00) recorded it (m_SaveLoadState
    //  STATE_SAVE=1 / STATE_LOAD=2; LoadSavePointSummary is handled
    //  eagerly by its caller and never reaches here). Shows the
    //  loading progress screen, performs the whole transaction, then
    //  stamps the outcome into m_SavePointOperationError (+0x170:
    //  0 ok, 1 cant-open, 2 checksum, 3 savedir-not-ready, 4 read-fail)
    //  and returns the scene to STATE_DONE so it runs only once.
    //  Load: frees the rewind buffers (@896CD0), verifies the file
    //  checksum (@874230), opens it (@43B240 Open(0)), and loads the
    //  save data (@874F40); failure at any stage maps to the error
    //  above, with the memory-card directory check (@A35E84) able to
    //  downgrade a checksum failure to savedir-not-ready.
    //  Save: opens the slot (size gate m_SaveGameSize*0x400 vs the
    //  file size @86C720), compresses and writes the save data
    //  (@874A00), pads it to size (@8743F0), and writes the trailing
    //  CRC (@874310); on success logs "created save point!".
    if (m_SaveLoadState == STATE_LOAD)
    {
        if (g_Progress)
        {
            g_Progress->Enable();                                  //  @87B5F0
            g_ProgressBase->Reset();                               //  @40E8C0
            g_Progress->AddLoadbarPhase("loading game",
                                        (UINT64)Timer::ClockGetCycles() * 8, true); //  @40E970
            g_Progress->BeginPhase(1, __rdtsc());                  //  @40E7F0
        }
        FreeRewindBuffer();                                        //  @896CD0

        SaveOperationStatus result = STATUS_OK;
        char savedir[64] = {};
        std::snprintf(savedir, sizeof(savedir), "Slot%02d", m_SaveSlotIndex);
        SavePoint savepoint(MemoryCardInfo[m_MemoryCardIndex], m_SaveDir.m_Str,
                            savedir, SAVEPOINT_SAVE_SIZE);
        if (!SavePoint::VerifyFileChecksum(&savepoint))            //  @874230
        {
            LogDump::LogA("Save point checksum is wrong or file cannot be opened ('%s')!\n",
                          savepoint.GetSaveSlotDir());
            result = STATUS_CHECKSUM_MISMATCH;
        }
        else if (!savepoint.Open(STATUS_SUCCESS))                  //  @43B240
        {
            result = STATUS_CANT_OPEN_FILE;
        }
        else if (!g_SceneSaveLoad->LoadSavePointData(               //  @874F40
                     &savepoint, (EntityType*)m_SaveData, m_MemoryCards))
        {
            result = STATUS_CANT_READ_SAVE_DATA;
        }

        if (result != STATUS_OK)
        {
            MemoryCard* const card = MemoryCardInfo[m_MemoryCardIndex];
            if (!card || !card->m_SaveFolderPath.m_Length)
            {
                LogDump::LogA("Warning: Emulation dir not set. All operations will be ignored.\n");
                result = STATUS_SAVEDIR_NOT_READY;
            }
            else if (!card->m_Formatted ||
                     !FileBuffer::IsDirectoryValid(card->m_SaveFolderPath.m_Str))
            {
                result = STATUS_SAVEDIR_NOT_READY;
            }
        }

        m_SavePointOperationError = result;
        m_SaveLoadState = STATE_DONE;
        AllocateRewindBuffer();                                    //  @894C50
        if (g_Progress)
        {
            g_Progress->Complete();                                //  @40E790
            g_Progress->Disable();                                 //  @87B690
        }
        savepoint.CloseFile();                                     //  @86BF20 dtor tail
    }
    else if (m_SaveLoadState == STATE_SAVE)
    {
        if (g_Progress)
        {
            g_Progress->Enable();
            g_ProgressBase->Reset();
            g_Progress->AddLoadbarPhase("loading game",
                                        (UINT64)Timer::ClockGetCycles() * 8, true);
            g_Progress->BeginPhase(1, __rdtsc());
        }

        SaveOperationStatus result = STATUS_OK;
        char savedir[64] = {};
        std::snprintf(savedir, sizeof(savedir), "Slot%02d", m_SaveSlotIndex);
        SavePoint savepoint(MemoryCardInfo[m_MemoryCardIndex], m_SaveDir.m_Str,
                            savedir, SAVEPOINT_SAVE_SIZE);

        //  @8978DD: the open mode depends on the existing file size --
        //  an exact-size slot opens for append (STATUS_2) and flushes the
        //  save buffers first; any other size opens STATUS_1 (truncate).
        bool proceeded = true;
        if ((int)savepoint.GetSize() != m_SaveGameSize * 0x400)
        {
            if (!savepoint.Open(STATUS_1))
            {
                result = STATUS_CANT_OPEN_FILE;
                proceeded = false;
            }
        }
        else if (!savepoint.Open(STATUS_2))
        {
            result = STATUS_CANT_OPEN_FILE;
            proceeded = false;
        }
        else if (savepoint.SaveBuffersDataToFile() == -1)          //  vtable @+0x30
        {
            result = STATUS_CANT_READ_SAVE_DATA;
            proceeded = false;
        }
        if (proceeded && result == STATUS_OK)
        {
            if (!g_SceneSaveLoad->CompressAndWriteSaveData(        //  @874A00
                    &savepoint, (EntityType*)m_SaveData))
            {
                result = STATUS_CANT_READ_SAVE_DATA;
            }
            else if (!SceneSaveLoad::WriteDummySavePointData(      //  @8743F0
                         &savepoint, m_SaveGameSize * 0x400 - 4))
            {
                result = STATUS_CANT_READ_SAVE_DATA;
            }
            else if (!SavePoint::GenerateAndWriteCRC(              //  @874310
                         &savepoint, m_SaveGameSize * 0x400 - 4))
            {
                result = STATUS_CANT_READ_SAVE_DATA;
            }
        }

        if (result != STATUS_OK)
        {
            MemoryCard* const card = MemoryCardInfo[m_MemoryCardIndex];
            if (!card || !card->m_SaveFolderPath.m_Length)
            {
                LogDump::LogA("Warning: Emulation dir not set. All operations will be ignored.\n");
                result = STATUS_SAVEDIR_NOT_READY;
            }
            else if (!card->m_Formatted ||
                     !FileBuffer::IsDirectoryValid(card->m_SaveFolderPath.m_Str))
            {
                result = STATUS_SAVEDIR_NOT_READY;
            }
        }

        m_SavePointOperationError = result;
        m_SaveLoadState = STATE_DONE;
        if (result == STATUS_OK)
            LogDump::LogA("created save point!\n");
        if (g_Progress)
        {
            g_Progress->Complete();
            g_Progress->Disable();
        }
        savepoint.CloseFile();
    }

    //  ---- wind/rewind request flags (@897A56..@897AF6) ----
    if (field_1AA)
    {
        ResetRewindBuffer(true);
        m_WindPause = false;
        field_1AA = false;
    }

    if (field_1A8)
    {
        if (m_PlayMode != MODE_REWIND)
        {
            GameTimeMs = field_C8;
            Bullet::ClearBullets(); //  REA: @8C99F0 (see Bullet.cpp)
        }

        m_PlayMode = MODE_REWIND;
        StoreGameCamera();
        m_WindMode = false;
        field_1A8 = false;
    }

    if (m_WindMode)
    {
        m_PlayMode = MODE_INGAME;
        StoreGameCamera();
        m_WindMode = false;
        field_1A8 = false;
    }

    if (m_WindPause)
    {
        ResetRewindBuffer(false);
        m_WindPause = false;
        field_1AA = false;
    }

    if (m_FlushRewindRequested)
    {
        //  @897B02 gated on Scene+0x1AC: native __thiscall @894BF0
        //  (plaintext in TOD-GOG.exe; only a SecuROM thunk in the old
        //  dump) flushes both rewind transaction buffers.
        FlushRewindBuffer();
        m_FlushRewindRequested = false;
    }

    Sprite::TriggerMouseCallbacks();
    //  ModelsList tag walk @893B30 (plaintext in TOD-GOG.exe;
    //  only a SecuROM thunk in the old dump): clears ModelsList
    //  tag bits, running Model::_884960 on tag-1 entries.
    _893B30();
    updatePhase(1);   //  save/load state machine, wind flags, sprite callbacks, _893B30

    //  ---- rewind recording/seek walk (@897B1A..@897E2E) ----
    //  Purpose: advance or rewind the recorded history while the
    //  rewind buffers are in use (@A1207C). In MODE_REWIND the game
    //  clock steps backwards through both buffers (@8AAB70 seeks with
    //  interpolation), the bone snapshot (@A3D894, sized by
    //  Bone::BonesList @A3D8C0) is captured once for the resume blend,
    //  particle effects newer than the target are killed (@8E7280),
    //  and the resume time (m_RewindResumeTimeMs, +0xC4) is stamped
    //  with the segment end the seek lands on. While a resume is in
    //  flight the clock steps forwards to that target; on arrival the
    //  script state is reset (@893A50), both buffers are truncated
    //  (@8AAD20), decals are re-instantiated (@8D2A90), collision
    //  probe caches are dropped (@8B6130), the bone snapshot is freed,
    //  and "rewind_or_retry_finished" is broadcast. Each completed
    //  walk skips the rest of the frame (game clock, character and
    //  thread ticks) and lands at the scene-id flag handling.
    if (IsRewindBufferInUse)
    {
        if (m_PlayMode == MODE_REWIND)
        {
            if (!Bone::BonePositionData && !Bone::BonesList.empty())
            {
                Bone::BonePositionData = MemoryManager::Released
                    ? nullptr
                    : (BoneRewindData*)MemoryManager::AllocatorsList[TEMP]->Allocate(
                          (size_t)Bone::BonesList.size() * sizeof(BoneRewindData),
                          __FILE__, __LINE__);
                if (Bone::BonePositionData)
                {
                    for (const auto& entry : Bone::BonesList)
                    {
                        Node* const bone = (Node*)g_AssetManager->FindEntityById(entry.first);
                        if (!bone)
                            continue;
                        Vector4f pos;
                        bone->GetPos(pos);
                        BoneRewindData& record = Bone::BonePositionData[entry.second];
                        record.m_Position = pos;
                        if (bone->m_Position)
                            record.m_Orientation = bone->m_Position->m_Orientation;
                    }
                }
            }

            GameTimeMs += (int)(-TimePassed * 1000.f);
            //  @897C44: lower bound = first recorded node's start clock of
            //  buffer 1 (0 when it holds no sealed segment).
            int lowerBound = 0;
            if (m_RewindBuffer1 && m_RewindBuffer1->List_1.size() > 1)
                lowerBound = std::next(m_RewindBuffer1->List_1.begin())->GameTimeMs;
            //  @897C5D: clamp the game clock to buffer 2's first node whose
            //  start clock reaches the lower bound.
            if (m_RewindBuffer2)
            {
                const auto& entries = m_RewindBuffer2->List_1;
                for (auto it = std::next(entries.begin()); it != entries.end(); ++it)
                {
                    if ((uint32_t)it->GameTimeMs >= (uint32_t)lowerBound)
                    {
                        if ((uint32_t)GameTimeMs < (uint32_t)it->GameTimeMs)
                            GameTimeMs = it->GameTimeMs;
                        break;
                    }
                }
            }
            if (m_RewindBuffer1)
                SeekRewindBuffer(m_RewindBuffer1, GameTimeMs, true);
            if (m_RewindBuffer2)
                m_RewindResumeTimeMs = SeekRewindBuffer(m_RewindBuffer2, GameTimeMs, false);
            ParticleSystem::KillNewEffects((float)GameTimeMs);     //  @8E7280

            //  Skip the rest of the frame (native jmp @89805D).
            if (m_Id._3 & 4)
            {
                if (m_ScriptEntity)
                {
                    for (EntityType* type = m_ScriptEntity; type; type = type->Parent)
                    {
                        if (type == tCollisionProbe)
                        {
                            reinterpret_cast<CollisionProbe*>(this)->ClearCache_Impl();
                            break;
                        }
                    }
                }
                for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
                    ClearCollisionProbeCaches(child);
                m_Id._3 &= ~4u;
            }
            return;
        }

        if (m_RewindResumeTimeMs != 0)
        {
            if (m_RewindResumeTimeMs < GameTimeMs)
            {
                GameTimeMs += (int)(TimePassed * 1000.f);
                if (GameTimeMs < m_RewindResumeTimeMs)
                    GameTimeMs = m_RewindResumeTimeMs;
            }
            if (m_RewindBuffer1)
                SeekRewindBuffer(m_RewindBuffer1, GameTimeMs, true);

            if (GameTimeMs == m_RewindResumeTimeMs)
            {
                _893A50(true);                                     //  @893A50
                if (m_RewindBuffer1)
                    m_RewindBuffer1->_8AAD20();                    //  @8AAD20
                if (m_RewindBuffer2)
                    m_RewindBuffer2->_8AAD20();
                field_BC = GameTimeMs;
                field_B4 = GameTimeMs + RewindResumeDelay;
                field_C0 = GameTimeMs;
                m_NextRewindUpdateTime = GameTimeMs + RewindCollectInterval;
                ParticleSystem::KillNewEffects((float)GameTimeMs); //  @8E7280

                //  @8D2A90: re-instantiate every DecalManager entity.
                for (Node* node = (Node*)g_AssetManager->FindFirstEntity();
                     node; node = (Node*)g_AssetManager->FindNextEntity(node))
                {
                    EntityType* scriptEntity = node->m_ScriptEntity;
                    while (scriptEntity && scriptEntity != tDecalManager)
                        scriptEntity = scriptEntity->Parent;
                    if (scriptEntity)
                        node->Instantiate();
                }

                for (CollisionProbe* probe : CollisionProbe::ProbesList)
                {
                    if (!probe)
                        continue;
                    char* const bytes = reinterpret_cast<char*>(probe);
                    bytes[0xFC] = 0;
                    *reinterpret_cast<int*>(bytes + 0x118) = 0;
                    *reinterpret_cast<int*>(bytes + 0x84) = 0;
                    *reinterpret_cast<int*>(bytes + 0x80) = 0;
                    *reinterpret_cast<int*>(bytes + 0x88) = 0;
                    probe->ClearCache_Impl();                      //  @8B6130
                }

                m_RewindResumeTimeMs = 0;
                if (Bone::BonePositionData)
                {
                    MemoryManager::ReleaseMemory(Bone::BonePositionData, false);
                    Bone::BonePositionData = nullptr;
                }
                if (RewindOrRetryFinishedCommand >= 0)
                {
                    int finishedArgs = 1;
                    TriggerScriptForAllChildren(RewindOrRetryFinishedCommand,
                                                this, &finishedArgs); //  @892F10
                }
            }

            if (m_Id._3 & 4)
            {
                if (m_ScriptEntity)
                {
                    for (EntityType* type = m_ScriptEntity; type; type = type->Parent)
                    {
                        if (type == tCollisionProbe)
                        {
                            reinterpret_cast<CollisionProbe*>(this)->ClearCache_Impl();
                            break;
                        }
                    }
                }
                for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
                    ClearCollisionProbeCaches(child);
                m_Id._3 &= ~4u;
            }
            return;
        }
    }

    //  ---- game clock (@897E30..@897E6C) ----
    updatePhase(2);   //  rewind recording/seek walk
    GameTimeMs += (int)(TimePassed * 1000.f);
    NextUpdateTime = GameTimeMs;
    StoreGameCamera();

    //  ---- character list update (@897EAE..@897F38) ----
    for (unsigned int i = 0; i < CharactersList.size(); ++i)
    {
        Character* const character = CharactersList[i];
        //  Character hides Node::m_Flags with its own union; the reference
        //  reads the Node flags word at offset 0x28.
        const unsigned int flags = ((Node*)character)->m_Flags.m_Flags;
        if (((flags >> 16) | flags) & 1)
            continue;

        if (character->m_QuadTree)
        {
            character->m_QuadTree->UpdateLodDistance();

            if (flags & 2)
            {
                const int traverseDist = (unsigned short)character->m_QuadTree->m_TraverseDistance;
                if (character->m_QuadTree->m_LodDistance >= traverseDist * traverseDist)
                    continue;
            }
        }

        character->Animate();
    }

    //  REA: @897F20 walks SoundEmittersList (@A3DD1C) calling @89C050 per
    //  emitter: a pending stop message (+0x88) is dispatched through
    //  TriggerGlobalScript (@86A340) and cleared, then the emitter update
    //  helper @89B160 runs. The @89B160 tail (SoundSlot vtable position/
    //  volume updates) has no port equivalent yet -- see the @89B160 notes in
    //  SoundEmitter.cpp. The native node walk below covers the per-node
    //  update part.
    for (SoundEmitter* emitter : SoundEmittersList)
    {
        if (emitter->m_StopMessage >= 0)
        {
            emitter->TriggerGlobalScript(emitter->m_StopMessage, nullptr);
            emitter->m_StopMessage = -1;
        }
    }

    updatePhase(3);   //  game clock, character animate walk, sound emitters

    //  @897F41..@89805D: periodic rewind collection. Once the resume delay
    //  has elapsed (@A12080) the recorded segment of rewind buffer 1 is
    //  sealed through TransactionBuffer::_8AAE20; when the collect interval
    //  (@A12084) has also elapsed the same happens for buffer 2, and the
    //  segment clocks are advanced (field_BC/field_C0 = now, field_B4 =
    //  now + resume delay, m_NextRewindUpdateTime = now + collect interval).
    //  Native @897F38 skips the whole block unless the play mode is
    //  MODE_INGAME (0), so paused/stopped/rewinding frames never seal.
    if (m_PlayMode == MODE_INGAME &&
        RewindBuffer1DataPtr && m_RewindBuffer1 && GameTimeMs >= field_B4)
    {
        const bool sealSecond = GameTimeMs >= m_NextRewindUpdateTime;
        _893A50(sealSecond);

        //  @897F41: the seal index is either (dataPtr - BufferData)/4 + _f20
        //  (wrapped buffer) or (dataPtr - BufferData)/4 - Size, in dwords
        //  (native subtracts byte pointers and shifts by 2).
        const auto bufferIndex = [](const TransactionBuffer* const buffer, const int* const dataPtr)
        {
            const int offset = (int)(dataPtr - (const int*)buffer->BufferData);
            return buffer->_f20 != 0
                ? offset + buffer->_f20
                : offset - (int)buffer->Size;
        };

        m_RewindBuffer1->_8AAE20(bufferIndex(m_RewindBuffer1, RewindBuffer1DataPtr), 0, field_BC, GameTimeMs);
        RewindBuffer1DataPtr = (int*)(m_RewindBuffer1->BufferData + m_RewindBuffer1->Size);

        if (sealSecond && m_RewindBuffer2)
        {
            m_RewindBuffer2->_8AAE20(bufferIndex(m_RewindBuffer2, RewindBuffer2DataPtr), 0, field_C0, GameTimeMs);
            RewindBuffer2DataPtr = (int*)(m_RewindBuffer2->BufferData + m_RewindBuffer2->Size);
            field_C0 = GameTimeMs;
            m_NextRewindUpdateTime = GameTimeMs + RewindCollectInterval;
        }
        field_BC = GameTimeMs;
        field_B4 = GameTimeMs + RewindResumeDelay;
    }
    updatePhase(4);   //  rewind collection seal

#ifdef PLATFORM_LINUX
    // Native per-frame tick: walks the scene graph and dispatches each node's
    // virtual Update(). That is enough for the native MoviePlayer bootstrap to
    // open and advance the intro video.
    struct NodeTick
    {
        static void Run(Node* node, int depth)
        {
            if (depth > 64)
                return;

            //  Port-side liveness check for this walk: scene
            //  switches/teardowns during a node's Update can free
            //  siblings (or the node itself) mid-walk; the native
            //  walk's VM setups keep those pointers valid, the
            //  port's teardown states may not. IsLiveRegisteredNode
            //  consults the ctor/Destroy-maintained live set, so
            //  mid-walk frees are detected authoritatively
            //  (pointer-value membership only, no dereference)
            //  even though the asset pools retain dangling entries.
            auto isLive = [&](const Node* n) {
                if (!Node::IsLiveRegisteredNode(n))
                    return false;
                //  A chunk freed through a path that bypasses
                //  Destroy/~Node keeps its live-set entry but its
                //  vptr word becomes a free-list link whose Update
                //  slot reads null (observed PC=0 dispatch after the
                //  MM010 load). Validate the Update slot itself.
                static const size_t updateSlot = [] {
                    auto pmf = &Node::Update;
                    uintptr_t raw = 0;
                    std::memcpy(&raw, &pmf, sizeof(raw));
                    return (size_t)((raw - 1) / sizeof(void*));
                }();
                const uintptr_t vptr = *reinterpret_cast<const uintptr_t*>(n);
                if (vptr < 0x1000000 || (vptr & 3) != 0)
                    return false;
                void* const updateFn = reinterpret_cast<void* const*>(vptr)[updateSlot];
                if (!updateFn || (uintptr_t)updateFn < 0x1000000)
                    return false;
                //  The slot must point into the executable image: a
                //  reused chunk's free-list word can be a heap pointer
                //  whose "slot" is heap data (observed PC in heap).
                static bool exeRangeLoaded = false;
                static uintptr_t exeLo = 0, exeHi = 0;
                if (!exeRangeLoaded)
                {
                    exeRangeLoaded = true;
                    Dl_info info{};
                    if (dladdr(reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(&NodeTick::Run)), &info) && info.dli_fbase)
                    {
                        exeLo = (uintptr_t)info.dli_fbase;
                        exeHi = exeLo;
                        if (FILE* maps = std::fopen("/proc/self/maps", "r"))
                        {
                            char line[512];
                            while (std::fgets(line, sizeof(line), maps))
                            {
                                unsigned long s = 0, e = 0;
                                char perms[8] = {};
                                if (std::sscanf(line, "%lx-%lx %7s", &s, &e, perms) == 3 &&
                                    info.dli_fname && std::strstr(line, info.dli_fname))
                                    exeHi = std::max(exeHi, (uintptr_t)e);
                            }
                            std::fclose(maps);
                        }
                    }
                }
                return exeLo && (uintptr_t)updateFn >= exeLo && (uintptr_t)updateFn < exeHi;
            };

            for (; node;)
            {
                Node* next = nullptr;
                if (isLive(node))
                {
                    next = node->m_NextSibling;
                    NodeTick::Run(node->m_FirstChild, depth + 1);
                    if (isLive(node))
                        node->Update();
                }
                node = next;
            }
        }
    };

    //  Fade-update bridge (see master_control_object_fade_ctrl
    //  State_74EB30): natively a VM scriptlet sends method 0x3FC
    //  to the ObjectFadeCtrl node (Cache params+0x254 -> +0x60)
    //  every frame to advance the registered fades, including
    //  the UberBlackScreen fade-out dispatched by init_cache
    //  Case16. No plaintext sender exists in the image, so
    //  dispatch it here while that node is live; remove once
    //  the VM sender is ported. State_74EB30 is a no-op pass
    //  over empty lists, so an idle dispatch costs one scan.
    if (CacheScriptNode && CacheScriptNode->m_Parameters)
    {
        Node* const masterControl = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)];
        Node* const fadeNode = (masterControl && (uintptr_t)masterControl >= 0x1000000 &&
                                ((uintptr_t)masterControl & 3) == 0 && masterControl->m_Parameters)
                               ? (Node*)(uintptr_t)masterControl->m_Parameters[0x60 / sizeof(uint32_t)]
                               : nullptr;
        if (fadeNode && (uintptr_t)fadeNode >= 0x1000000 && ((uintptr_t)fadeNode & 3) == 0 &&
            fadeNode->m_ScriptEntity && fadeNode->m_ScriptEntity->Script)
            fadeNode->TriggerGlobalScript(0x3fc, nullptr);
    }
    updatePhase(5);   //  fade-update bridge (0x3FC dispatch)

    //  Menu-text bridge (run13 capture, dbg_tod6 2026-12-11): natively VM
    //  scriptlets call TextBox::SetTextSlot/SetTextSlotIndex at menu
    //  activation (464 calls in the capture; the port does not execute VM
    //  bytecode, so m_TextSlot/index stay unset and no glyphs draw).
    //  Apply the captured (node-name, slot-node, index) triples once per
    //  live node; remove each row once its VM sender is ported. Index =
    //  arg1 ([esp+8]) verified 199/200 against next-hit pre-values.
    //  Duplicate names (entry x11) share one row. FindNode
    //  returns the first match and SetTextSlot re-validates the type, so
    //  later duplicates keep fragment defaults until their senders port.
    {
        struct MenuTextRow { const char* nodeName; const char* slotName; int index; };
        static const MenuTextRow kMenuTextRows[] = {
            //  Captured TextBox slot assignments (run13, dbg_tod6, 2026-12-11).
            //  Remove each row once its VM sender is ported.
            //  slot: Dialog_TextSlot
            {"Subtitle_Next_TB", "Dialog_TextSlot", 351},  // dynamic (menu-builder ret)
            //  slot: HUD_TextSlot
            {"Ammo Unlimited TB", "HUD_TextSlot", 244},
            {"Ammo Unlimited TB BG", "HUD_TextSlot", 244},
            //  slot: Menu_TextSlot
            {"A_KEY_Tb", "Menu_TextSlot", 356},
            {"Back_Tb", "Menu_TextSlot", 25},  // dynamic (menu-builder ret)
            {"BronzeTeaserTb", "Menu_TextSlot", 120},
            {"BronzeWonTb", "Menu_TextSlot", 273},
            {"BronzeWonTbBg", "Menu_TextSlot", 273},
            {"Caption TB", "Menu_TextSlot", 124},
            {"Caption TB BG", "Menu_TextSlot", 124},
            {"Delete_Tb", "Menu_TextSlot", 121},
            {"Esc_KEY_Tb", "Menu_TextSlot", 355},
            {"Five_TB", "Menu_TextSlot", 0},  // dynamic (menu-builder ret)
            {"Four_TB", "Menu_TextSlot", 0},  // dynamic (menu-builder ret)
            {"GlobalScoreTB", "Menu_TextSlot", 124},
            {"GlobalScoreTB_BG", "Menu_TextSlot", 124},
            {"GoldTeaserTb", "Menu_TextSlot", 120},
            {"GoldWonTb", "Menu_TextSlot", 273},
            {"GoldWonTbBg", "Menu_TextSlot", 273},
            {"MisInfoTb", "Menu_TextSlot", 7},
            {"MisLockedTb", "Menu_TextSlot", 48},
            {"MisLockedTbBg", "Menu_TextSlot", 48},
            {"NextAwardTB", "Menu_TextSlot", 168},
            {"NextAwardTB_BG", "Menu_TextSlot", 168},
            {"One_TB", "Menu_TextSlot", 0},  // dynamic (menu-builder ret)
            {"ScreenResDetailTextTB", "Menu_TextSlot", 351},
            {"Seven_TB", "Menu_TextSlot", 0},  // dynamic (menu-builder ret)
            {"SilverTeaserTb", "Menu_TextSlot", 120},
            {"SilverWonTb", "Menu_TextSlot", 273},
            {"SilverWonTbBg", "Menu_TextSlot", 273},
            {"Six_TB", "Menu_TextSlot", 0},  // dynamic (menu-builder ret)
            {"Three_TB", "Menu_TextSlot", 0},  // dynamic (menu-builder ret)
            {"TotalScoreTB", "Menu_TextSlot", 46},
            {"Two_TB", "Menu_TextSlot", 0},  // dynamic (menu-builder ret)
            {"entry", "Menu_TextSlot", 0},  // dynamic (menu-builder ret)
            //  slot: Misc_PC_TextSlot
            {"LoadingTB", "Misc_PC_TextSlot", 80},
            {"LoadingTB_BG", "Misc_PC_TextSlot", 80},
            {"Objective_TB", "Misc_PC_TextSlot", 3},
            {"Objective_TB_Outline", "Misc_PC_TextSlot", 3},
            {"PC_Use_TB", "Misc_PC_TextSlot", 86},  // dynamic (menu-builder ret)
            {"PC_Use_TB_BG", "Misc_PC_TextSlot", 86},
            {"Tutorial_Skip_TB", "Misc_PC_TextSlot", 0},
            {"Watched_Name_TB", "Misc_PC_TextSlot", 0},
            {"Watched_Name_TB_BG", "Misc_PC_TextSlot", 0},
            //  slot: Mission_TextSlot
            {"BronzeScoreTB", "Mission_TextSlot", 0},
            {"GoldScoreTB", "Mission_TextSlot", 0},
            {"LoadTB_LowTB", "Mission_TextSlot", 0},
            {"LoadTB_MainTB", "Mission_TextSlot", 64},
            {"LoadTB_MainTB_S", "Mission_TextSlot", 64},
            {"LoadTB_MidTB", "Mission_TextSlot", 0},
            {"SilverScoreTB", "Mission_TextSlot", 0},
            //  slot: Tutorial_PC_TextSlot
            {"Tutorial_TB", "Tutorial_PC_TextSlot", 0},
            {"Tutorial_TB_Outline", "Tutorial_PC_TextSlot", 0},
        };
        //  Per-row resolution cache. Resolving a row costs two
        //  Scene::FindNode walks over the CRC name index, and the index is
        //  append-only (it keeps entries for nodes of every earlier scene), so
        //  each row paid ~9 ms per frame just to be told it was already
        //  applied: 106 lookups * ~9 ms was the single largest cost in
        //  Scene::Update (TOD_MENUTEXT_TIME). Rows are resolved once and only
        //  re-resolved when the cached nodes stop being live, which keeps the
        //  bridge working across scene switches (frontend -> mission -> menu).
        struct MenuTextTarget { Node* slotNode; Node* tbNode; bool applied; };
        static std::vector<MenuTextTarget> menuTextTargets;
        const int rowCount = (int)(sizeof(kMenuTextRows) / sizeof(kMenuTextRows[0]));
        if ((int)menuTextTargets.size() != rowCount)
            menuTextTargets.assign((size_t)rowCount, MenuTextTarget{nullptr, nullptr, false});
        static const bool menuTextTime = std::getenv("TOD_MENUTEXT_TIME") != nullptr;
        const auto menuTextStart = std::chrono::steady_clock::now();
        int appliedRows = 0, alreadyRows = 0;
        if (SceneInstance)
        {
            for (int rowIndex = 0; rowIndex < rowCount; ++rowIndex)
            {
                const MenuTextRow& row = kMenuTextRows[rowIndex];
                MenuTextTarget& target = menuTextTargets[(size_t)rowIndex];
                //  Already applied in this scene: both endpoints must still be
                //  the same live objects, otherwise the scene was swapped and
                //  the row has to be resolved again.
                if (target.applied && Node::IsIntactNode(target.slotNode) &&
                    Node::IsIntactNode(target.tbNode))
                {
                    ++alreadyRows;
                    continue;
                }
                target = MenuTextTarget{nullptr, nullptr, false};

                Node* const slotNode = SceneInstance->FindNode(row.slotName);
                if (!slotNode)
                    continue;
                Node* const tbNode = SceneInstance->FindNode(row.nodeName);
                if (!tbNode)
                    continue;
                //  SetTextSlot dereferences the slot candidate's
                //  m_ScriptEntity before null-checking it, so only hand
                //  it nodes that already carry a script entity.
                if (!slotNode->m_ScriptEntity || !tbNode->m_ScriptEntity)
                    continue;
                //  FindNode returns the first exact-name match, which
                //  may still be a non-TextBox duplicate: casting it
                //  and touching TextBox fields reads adjacent object
                //  memory (observed plain Node "L" prefix-matching
                //  LoadTB_LowTB and crashing in SetTextSlotIndex).
                if (!EntityType::IsParentOf(tTextBox, tbNode))
                    continue;
                TextBox* const textBox = (TextBox*)tbNode;
                int slotArg = (int)(uintptr_t)slotNode;
                textBox->SetTextSlot(&slotArg);
                if (!textBox->GetTextSlot())
                    continue;
                textBox->SetTextSlotIndex(row.index);
                target.slotNode = slotNode;
                target.tbNode = tbNode;
                target.applied = true;
                ++appliedRows;
            }
        }
        if (menuTextTime)
        {
            static int menuTextFrames = 0;
            if ((++menuTextFrames % 20) == 0)
                LogDump::LogA((char*)"MENUTEXT frame=%d applied=%d cached=%d elapsed=%.2fms\n",
                              menuTextFrames, appliedRows, alreadyRows,
                              std::chrono::duration<double, std::milli>(
                                  std::chrono::steady_clock::now() - menuTextStart).count());
        }
    }

    updatePhase(6);   //  menu-text bridge
    // Populate the mission and map lists before the menu needs them.
    // Database readiness is not a mission selection. Only a script
    // transition out of MissionCtrl's waiter can start loading a mission.
    {
        static bool missionListsReady = false;
        if (SceneInstance && CacheScriptNode && CacheScriptNode->m_Parameters)
        {
            //  Locate the mission thread via the registry rather than
            //  FindNode: duplicate exact-name MissionCtrl nodes exist
            //  (intro residual vs overdose script node) and FindNode
            //  returns the first match, which may have no live thread.
            Node* missionNode = nullptr;
            ScriptThread* missionThread = nullptr;
            //  Registry census (2026-12-13): the bridge watchdog only
            //  logs when a MissionCtrl thread is found, so a silent
            //  watchdog cannot distinguish "node gone" from "thread
            //  gone". Count both, periodically.
            static int missionCensusTicks = 0;
            const bool missionCensusDue = (++missionCensusTicks % 300) == 0;
            int missionNamedCount = 0;
            int missionThreadCount = 0;
            for (const auto& entry : Node::NodesWithUpdateOrBlockingScripts)
            {
                Node* const candidate = entry.m_Node;
                if (candidate && candidate->GetName() && std::strcmp(candidate->GetName(), "MissionCtrl") == 0)
                {
                    ++missionNamedCount;
                    if (candidate->m_ScriptData && candidate->m_ScriptData->m_ScriptThread)
                        ++missionThreadCount;
                }
                if (candidate && candidate->m_ScriptData && candidate->m_ScriptData->m_ScriptThread &&
                    candidate->GetName() && std::strcmp(candidate->GetName(), "MissionCtrl") == 0)
                {
                    missionNode = candidate;
                    missionThread = candidate->m_ScriptData->m_ScriptThread;
                    if (missionThread->CallStackDepth() >= 2 && missionThread->CurrentStackState() == 1)
                        break;
                }
            }
            if (missionCensusDue)
                LogDump::LogA((char*)"BRIDGE census: registry=%zu missionNamed=%d missionThreads=%d lists=%d depth=%d state=%d\n",
                              Node::NodesWithUpdateOrBlockingScripts.size(), missionNamedCount,
                              missionThreadCount, missionListsReady ? 1 : 0,
                              missionThread ? missionThread->CallStackDepth() : -1,
                              missionThread ? missionThread->CurrentStackState() : -1);
            if (missionNode)
            {
                DataType* const entityListType = (DataType*)GlobalScriptsArray[65];
                const uint32_t list450 = CacheScriptNode->m_Parameters[0x450 / sizeof(uint32_t)];
                auto entityListCount = [&]() -> int {
                    int count = 0;
                    uint32_t word = list450;
                    int* pp[2] = { &count, (int*)&word };
                    if (entityListType)
                        entityListType->PerformOperation(5, pp);
                    return count;
                };
                // MissionCtrl indexes all three caches by authored ID. Sibling
                // order is reversed and the dictionary has gaps between IDs.
                if (missionThread && entityListType && list450 && entityListCount() == 0)
                {
                    Node* const dict = SceneInstance->FindNode("MissionDict");
                    Node* const maps = SceneInstance->FindNode("Maps");
                    std::vector<Node*> missions, mainMaps, subMaps;
                    auto* const award = Scriptbaked::GetGlobalScriptByName("database_mission_award");
                    auto* const map = Scriptbaked::GetGlobalScriptByName("database_Map_ID");
                    auto* const subMap = Scriptbaked::GetGlobalScriptByName("database_SubMap_ID");
                    auto collect = [](std::vector<Node*>& entries, Node* n, Scriptbaked* script, unsigned field) {
                        if (!script || !n->m_Parameters || !n->m_ScriptEntity || n->m_ScriptEntity->Script != script)
                            return;
                        int id = -1;
                        script->GetEntityPropertyValue(n, field, &id);
                        if (id < 0 || id > 0xffff)
                            return;
                        if (entries.size() <= (size_t)id)
                            entries.resize(id + 1);
                        entries[id] = n;
                    };
                    for (Node* n = dict ? dict->m_FirstChild : nullptr; n; n = n->m_NextSibling)
                        collect(missions, n, award, 1);
                    for (Node* group = maps ? maps->m_FirstChild : nullptr; group; group = group->m_NextSibling)
                        for (Node* n = group->m_FirstChild; n; n = n->m_NextSibling)
                        {
                            collect(mainMaps, n, map, 0);
                            collect(subMaps, n, subMap, 0);
                        }
                    auto fill = [&](unsigned offset, const std::vector<Node*>& entries) {
                        uint32_t word = CacheScriptNode->m_Parameters[offset / sizeof(uint32_t)];
                        if (!word)
                            return;
                        int count = 0;
                        int* query[] = { &count, (int*)&word };
                        entityListType->PerformOperation(5, query);
                        if (count)
                            return;
                        for (Node* entry : entries)
                        {
                            int* args[] = { (int*)entry, (int*)&word };
                            entityListType->PerformOperation(9, args);
                        }
                    };
                    if (!missions.empty() && !mainMaps.empty() && !subMaps.empty())
                    {
                        fill(0x460, mainMaps);
                        fill(0x464, subMaps);
                        fill(0x450, missions);
                    }
                }
                if (!missionListsReady && missionThread && entityListType && list450 && entityListCount() > 0 &&
                    missionThread->CallStackDepth() >= 2 && missionThread->CurrentStackState() == 1)
                {
                    missionNode->TriggerGlobalScript(0x13B, nullptr);
                    missionListsReady = true;
                }
                // MissionCtrl waits here for a selection. Only the confirmed
                // New Game action should select MM010, never list initialization.
                static Node* openingFolder = nullptr;
                if (NewGameRequested && missionListsReady && missionThread &&
                    missionThread->CallStackDepth() == 2 && missionThread->CurrentStackState() == 1)
                {
                    // The fragment folder carries the Mission ID, while the
                    // dictionary entry at that index carries the load settings.
                    const char* const targetMissionName =
                        (g_RequestedMission && g_RequestedMissionName)
                            ? g_RequestedMissionName : "MM010_ErnestoCruz";
                    //  Find the database_Mission_ID node rather than FindNode: a
                    //  scene can also contain same-named Folder groups (e.g.
                    //  InterMission_AFTER_Tommy) that shadow the script node.
                    Scriptbaked* const missionIdScript =
                        Scriptbaked::GetGlobalScriptByName("database_Mission_ID");
                    Node* folder = nullptr;
                    {
                        std::function<Node*(Node*, int)> findMission = [&](Node* parent, int depth) -> Node* {
                            if (!parent || depth > 64)
                                return nullptr;
                            for (Node* child = parent->m_FirstChild; child; child = child->m_NextSibling)
                            {
                                if (child->m_Parameters && child->m_ScriptEntity &&
                                    child->m_ScriptEntity->Script == missionIdScript)
                                {
                                    int id = -1;
                                    missionIdScript->PollPropertyWord_869E80(child, 0, &id);
                                    const bool match = g_RequestedMission
                                        ? (id == (int)g_RequestedMissionIndex)
                                        : (child->GetName() && std::strcmp(child->GetName(), targetMissionName) == 0);
                                    if (match)
                                        return child;
                                }
                                if (Node* found = findMission(child, depth + 1))
                                    return found;
                            }
                            return nullptr;
                        };
                        folder = findMission(SceneInstance, 0);
                    }
                    //  Intermission entries have no database_Mission_ID script node;
                    // their mission block folder sits under the "Missions" root
                    // (e.g. Missions/InterMission_AFTER_Tommy).
                    if (!folder)
                        folder = SceneInstance->FindNode(targetMissionName);
                    if (NewGameRequested && !folder)
                    {
                        static int missingLog = 0;
                        if (missingLog++ < 1)
                            LogDump::LogA((char*)"BRIDGE stage1.5: mission folder '%s' not found\n", targetMissionName);
                    }
                    int missionIndex15 = -1;
                    if (folder && folder->m_Parameters && folder->m_ScriptEntity &&
                        folder->m_ScriptEntity->Script == missionIdScript &&
                        folder->m_ScriptEntity->Script)
                        folder->m_ScriptEntity->Script->PollPropertyWord_869E80(folder, 0, &missionIndex15);
                    else if (folder && g_RequestedMission)
                        missionIndex15 = (int)g_RequestedMissionIndex;
                    if (missionIndex15 >= 0 && missionIndex15 < entityListCount())
                    {
                        if (g_RequestedMission)
                        {
                            //  Direct launch of an arbitrary mission stands in for
                            //  a fresh game, not for the between-missions autosave
                            //  prompt. Proc_78D0E0 opens the SAVE GAME page when
                            //  Setting_autosave is set and the selected mission
                            //  index is nonzero; clear that setting for this
                            //  non-persisted launch (the same effect as the
                            //  session_no_autosave path IntroMain uses).
                            if (Scriptbaked* const settingsScript =
                                    Scriptbaked::GetGlobalScriptByName("database_settings_dict"))
                                if (Node* const settingsNode = FindNode("SettingsSaveNode"))
                                {
                                    const int autosaveProp = GetPropertyIdByName("Setting_autosave");
                                    const int zero = 0;
                                    if (autosaveProp >= 0)
                                        settingsScript->AddPropertyByReference(settingsNode, autosaveProp, &zero);
                                }
                        }
                        LogDump::LogA((char*)"BRIDGE stage1.5: sending 0x208 select index=%d\n", missionIndex15);
                        uint32_t selectArgs[2] = { (uint32_t)missionIndex15, 0 };
                        openingFolder = folder;
                        NewGameRequested = false;
                        // The mission bridge bypasses the native load-screen
                        // activation script. Present loading before any mission
                        // assets are fetched and retain it through stage 7.
                        g_LoadScreenInfo->Enable(SceneInstance->FindNode("LoadingTB"));
                        missionNode->TriggerGlobalScript(0x208, selectArgs);
                    }
                }
                //  Stage 2: Proc_78D0E0 parks at its sleep tail
                //  (state 0x17/23) after its slot-3 send; natively
                //  master_control's timer expiry sends -13 (method
                //  0x2ED, State_790120) which installs Proc_78D3F0.
                //  That timer never expires in the port, so dispatch
                //  0x2ED once when the park state is observed.
                // Proc_78D3F0 now stages the authored map, submap and
                // mission folder via 0x273 without duplicate manual sends.
                static bool missionBridgeStage2Done = false;
                if (openingFolder && !missionBridgeStage2Done && missionThread &&
                    missionThread->CallStackDepth() == 2 && missionThread->CurrentStackState() == 23)
                {
                    missionNode->TriggerGlobalScript(0x2ED, nullptr);
                    missionBridgeStage2Done = true;
                }
                //  Proc_78D0E0 can dispatch 0x2ED itself, running Proc_78D3F0's
                //  first cascade and parking at state 0x20 without the thread's
                //  top frame ever being state 23. The scripted cascade flag is
                //  the reliable signal; do not trigger 0x2ED a second time.
                if (openingFolder && !missionBridgeStage2Done &&
                    g_P0MissionCascadeParked)
                {
                    LogDump::LogA((char*)"BRIDGE stage2: Proc_78D3F0 cascade parked natively\n");
                    missionBridgeStage2Done = true;
                }
                //  Stage 4: Proc_78D3F0 parks at its sleep tail
                //  (state 0x20/32) after its first cascade; natively the
                //  block-load thread's Proc_74A8F0 SendTail26 sends -26
                //  (0x369, State_78E8B0) which installs Proc_78A540 above
                //  it, but that thread only runs after the stage-6 wake
                //  below (itself after the synchronous stage-7 load), so
                //  dispatch 0x369 here once when the park state is observed
                //  (depth 2 with state 32 is unique to the Proc_78D3F0
                //  sleep tail on this thread). The native -26 later finds
                //  no Proc_78D3F0 frame left and is a no-op.
                static bool missionBridgeStage4Done = false;
                if (missionBridgeStage2Done && !missionBridgeStage4Done && missionThread)
                {
                    LogDump::LogA((char*)"BRIDGE stage4: sending 0x369 (depth=%d state=%d)\n",
                                  missionThread->CallStackDepth(), missionThread->CurrentStackState());
                    missionNode->TriggerGlobalScript(0x369, nullptr);
                    missionBridgeStage4Done = true;
                }
                //  Stage 5: Proc_78A540 parks at its sleep tail
                //  (state 5) above Proc_78D3F0 (installing it popped
                //  Proc_78D3F0, leaving depth 2); natively Proc_7478E0's
                //  action9 sends -27 (0x36A, State_78E900), which installs
                //  Proc_78A7C0 above it, after the same stage-6 wake.
                //  Dispatch 0x36A once when that park state is observed.
                static bool missionBridgeStage5Done = false;
                if (missionBridgeStage4Done && !missionBridgeStage5Done &&
                    g_P0MissionStartParked)
                {
                    LogDump::LogA((char*)"BRIDGE stage5: sending 0x36A\n");
                    missionNode->TriggerGlobalScript(0x36A, nullptr);
                    missionBridgeStage5Done = true;
                }
                //  Stage 6: load_ctrl's Proc_74BE10 parks at its
                //  sleep tail (state 3) after State_746C40 staged
                //  blockload entries; natively the VM completion
                //  wake re-enters it and the tail pushes
                //  Proc_74A8F0 (the blockload dispatcher) when the
                //  staged list is non-empty. Emulate the wake once
                //  the receiver254 node's params+0xC list is
                //  non-empty and its thread sits at state 3.
                static bool missionBridgeStage6Done = false;
                //  Snapshot of the staged s_blockload entries taken
                //  at wake time: Proc_74BE10's tail clears
                //  params[0xC] on re-entry, before stage 7 runs.
                static std::vector<std::pair<uint32_t, uint32_t>> missionBridgeStagedEntries;
                if (missionBridgeStage2Done && !missionBridgeStage6Done && CacheScriptNode->m_Parameters)
                {
                    auto paramNode6 = [](Node* const n, const uint32_t byteOffset) -> Node* {
                        if (!n || !n->m_Parameters)
                            return nullptr;
                        const uint32_t word = n->m_Parameters[byteOffset / sizeof(uint32_t)];
                        return (word >= 0x1000000 && (word & 3) == 0) ? (Node*)(uintptr_t)word : nullptr;
                    };
                    Node* const loadNode = paramNode6(paramNode6(CacheScriptNode, 0x254), 0x4C);
                    ScriptThread* const loadThread =
                        (loadNode && loadNode->m_ScriptData && loadNode->m_ScriptData->m_ScriptThread)
                        ? loadNode->m_ScriptData->m_ScriptThread : nullptr;
                    if (loadNode && loadThread)
                    {
                        DataType* const blockListType = (DataType*)GlobalScriptsArray[83];
                        const uint32_t blockList = loadNode->m_Parameters[0xc / sizeof(uint32_t)];
                        int blockCount = 0;
                        if (blockListType && blockList)
                        {
                            uint32_t word = blockList;
                            int* pp[2] = { &blockCount, (int*)&word };
                            blockListType->PerformOperation(5, pp);
                        }
                        if (blockCount > 0)
                        {
                            if (missionBridgeStagedEntries.empty())
                                for (int i = 0; i < blockCount; ++i)
                                {
                                    uint32_t elemWords[2] = {};
                                    uint32_t word = blockList;
                                    int idx = i;
                                    int* pp[3] = { (int*)elemWords, &idx, (int*)&word };
                                    blockListType->PerformOperation(10, pp);
                                    missionBridgeStagedEntries.emplace_back(elemWords[0], elemWords[1]);
                                }
                            if (loadThread->CurrentStackState() == 3)
                            {
                                LogDump::LogA((char*)"BRIDGE stage6: waking LoadCtrl thread (entries=%d)\n",
                                              (int)missionBridgeStagedEntries.size());
                                loadThread->WakeWithRef();
                                missionBridgeStage6Done = true;
                            }
                        }
                    }
                }
                // Stage 7 keeps the playable bridge's synchronous load and
                // player placement until native startup is verified end to end.
                static bool missionBridgeStage7Done = false;
                // MM010 may already be queued by MissionCtrl before New Game.
                // In that case the controller skips the stage-2 waiter.
                if (!missionBridgeStage7Done && openingFolder &&
                    (missionBridgeStage2Done || m_LoadedBlocks[2] == openingFolder) &&
                    entityListType && CacheScriptNode->m_Parameters)
                {
                    Node* const mmNode7 = openingFolder;
                    const char* const loadedMissionName = mmNode7 && mmNode7->GetName() ? mmNode7->GetName() : "";
                    //  Resolve the mission's map/submap from
                    //  s_mission_data[index].Mission_Entity (word 4): resolve the
                    //  Mission_Map/Mission_SubMap properties by name (their list
                    //  indices come from database.bin). Property index 9 carries
                    //  the teleport marker name.
                    Node* missionEntity7 = nullptr;
                    {
                        DataType* const missionListType = (DataType*)GlobalScriptsArray[290];
                        const int missionSel = (missionNode && missionNode->m_Parameters)
                            ? (int)missionNode->m_Parameters[0x5C / sizeof(uint32_t)] : -1;
                        const uint32_t missionList = (missionNode && missionNode->m_Parameters)
                            ? missionNode->m_Parameters[0x1C / sizeof(uint32_t)] : 0;
                        if (missionListType && missionList && missionSel >= 0)
                        {
                            uint32_t elem[17] = {};
                            int idx = missionSel;
                            uint32_t word = missionList;
                            int* pp[3] = { (int*)elem, &idx, (int*)&word };
                            missionListType->PerformOperation(10, pp);
                            Node* const entity = (Node*)(uintptr_t)elem[4];
                            if (entity && Node::IsLiveRegisteredNode(entity))
                                missionEntity7 = entity;
                        }
                    }
                    Scriptbaked* const missionEntityScript =
                        (missionEntity7 && missionEntity7->m_ScriptEntity)
                            ? missionEntity7->m_ScriptEntity->Script : nullptr;
                    auto missionPropWord = [&](const int propIndex) -> uint32_t {
                        if (!missionEntity7 || !missionEntityScript || propIndex < 0)
                            return 0;
                        uint32_t words[16] = {};
                        missionEntityScript->GetEntityPropertyValue(
                            missionEntity7, (unsigned)propIndex, (int*)words);
                        return words[0];
                    };
                    //  The property list order comes from database.bin: resolve
                    //  Mission_Map/Mission_SubMap by name rather than assuming
                    //  a fixed index.
                    const int mapPropIndex = missionEntityScript
                        ? missionEntityScript->GetPropertyValueByIndex(
                              GetPropertyIdByName("Mission_Map")) : -1;
                    const int subMapPropIndex = missionEntityScript
                        ? missionEntityScript->GetPropertyValueByIndex(
                              GetPropertyIdByName("Mission_SubMap")) : -1;
                    const uint32_t mainMapId = missionEntity7
                        ? missionPropWord(mapPropIndex) : (uint32_t)-1;
                    const uint32_t subMapId = missionEntity7
                        ? missionPropWord(subMapPropIndex) : (uint32_t)-1;
                    const uint32_t teleportWord7 = missionEntity7
                        ? missionPropWord(9) : 0;
                    const char* const missionTeleportName =
                        teleportWord7 >= 0x1000000 ? (const char*)(uintptr_t)teleportWord7 : nullptr;
                    auto findMapNodeById = [&](const char* scriptName, const uint32_t wantedId) -> Node* {
                        Scriptbaked* const script = Scriptbaked::GetGlobalScriptByName(scriptName);
                        Node* const root = FindNode("Maps") ? FindNode("Maps") : SceneInstance;
                        if (!script || !root || wantedId == (uint32_t)-1)
                            return nullptr;
                        std::function<Node*(Node*, int)> walk = [&](Node* parent, int depth) -> Node* {
                            if (!parent || depth > 64)
                                return nullptr;
                            for (Node* child = parent->m_FirstChild; child; child = child->m_NextSibling)
                            {
                                if (child->m_ScriptEntity && child->m_ScriptEntity->Script == script &&
                                    child->m_Parameters)
                                {
                                    uint32_t id = 0;
                                    script->GetEntityPropertyValue(child, 0, (int*)&id);
                                    if (id == wantedId)
                                        return child;
                                }
                                if (Node* found = walk(child, depth + 1))
                                    return found;
                            }
                            return nullptr;
                        };
                        return walk(root, 0);
                    };
                    Node* const mainMapNode7 = findMapNodeById("database_Map_ID", mainMapId);
                    Node* const subMapNode7 = findMapNodeById("database_SubMap_ID", subMapId);
                    if (!mainMapNode7 || !mmNode7)
                        return;
                    LogDump::LogA((char*)"BRIDGE stage7: mission=%s entity=%p mapId=%u subMapId=%u teleport='%s' mm=%p main=%s sub=%s entries=%d\n",
                                  loadedMissionName, (void*)missionEntity7, mainMapId, subMapId,
                                  missionTeleportName ? missionTeleportName : "",
                                  (void*)mmNode7,
                                  mainMapNode7 && mainMapNode7->GetName() ? mainMapNode7->GetName() : "?",
                                  subMapNode7 && subMapNode7->GetName() ? subMapNode7->GetName() : "?",
                                  (int)missionBridgeStagedEntries.size());
                    if (mainMapNode7 && mmNode7)
                    {
                        //  The playable jungle geometry lives in the
                        //  SUBMAP01 fragment (MAINMAP carries only
                        //  logic/lighting entities -- verified by
                        //  census: no terrain Models anywhere).
                        //  Record MAINMAP before SUBMAP: LoadMap(1, sub)
                        //  early-returns when slot 0 already holds
                        //  sub->_87E640() (the MAINMAP folder, native
                        //  table _A11B84[2]=1), leaving slot 1 intact;
                        //  recording the submap first instead lets the
                        //  slot-0 recursion clear slot 1 again
                        //  (LoadMap(0, x) unloads a submap whose parent
                        //  folder is not x), so SUBMAP01's asset block
                        //  never loads and the jungle stays missing.
                        LoadMap(0, mainMapNode7);
                        if (subMapNode7)
                            LoadMap(1, subMapNode7);
                        LoadMap(2, mmNode7);
                        //  Register the PlayerData block so the player's vehicle model
                        //  asset (/Models/Vehicles_Player_Specific/...) is available.
                        if (Node* const playerDataSedan = FindNode("PlayerData_Sedan"))
                            LoadMap(4, playerDataSedan);
                        UpdateLoadedBlocks_Impl(1, nullptr);
                        //  Refresh the fast-find vector for the
                        //  enlarged tree, as Scene::Start does.
                        g_AssetManager->DeleteFastFindNodeVector();
                        AssetManager::FastFindInfo ffi = {};
                        g_AssetManager->FillFastFindNodeVector(this, &ffi);
                        g_AssetManager->m_FastFindNodeVector.push_back(ffi);
                        g_AssetManager->m_FastFindNodeVectorSorted = false;
                        //  Loop5 emulation (native Proc_74A8F0
                        //  @74B261, objdump 2026-12-13): per staged
                        //  s_blockload entry, find the teleport node
                        //  by sTeleportName and fire the native
                        //  sends: ctrl = Cache[0x258] node ->
                        //  params[0x24] node; if ctrl: send -43 with
                        //  {foundNode} to ctrl->params[0x48] node and
                        //  -9 with {0} to Common[0x84] node; else send
                        //  -20 with {foundNode} to
                        //  Common[0x84]->params[0x48] node. Empty names
                        //  and missing nodes take the Helper tail
                        //  directly (no sends). Helper_745DA0's
                        //  asset-info copy tail is skipped: the
                        //  bridge already applied the fragments via
                        //  UpdateLoadedBlocks_Impl above. Entries come
                        //  from the stage-6 snapshot (the list itself
                        //  is cleared by Proc_74BE10's tail).
                        {
                            auto paramNodeBridge = [](Node* const n, const uint32_t byteOffset) -> Node* {
                                if (!n || !n->m_Parameters)
                                    return nullptr;
                                const uint32_t word = n->m_Parameters[byteOffset / sizeof(uint32_t)];
                                return (word >= 0x1000000 && (word & 3) == 0) ? (Node*)(uintptr_t)word : nullptr;
                            };
                            auto sendNegBridge = [](Node* target, const int id, void* args) {
                                if (Node::IsLiveRegisteredNode(target) && target->m_ScriptEntity && target->m_ScriptEntity->Script)
                                    target->m_ScriptEntity->Script->_48A7E0(target, id, args);
                            };
                            const int blockCountB = (int)missionBridgeStagedEntries.size();
                            Node* const ctrlNodeB = paramNodeBridge(paramNodeBridge(CacheScriptNode, 0x258), 0x24);
                            Node* const common84NodeB = paramNodeBridge(CommonScriptNode, 0x84);
                            {
                                //  Fade-out completion: the native fade
                                //  registration (init_cache +
                                //  object_fade_ctrl ticks driven by the
                                //  Scene fade bridge) does not progress
                                //  in the port yet, leaving the opaque
                                //  black sprite covering the mission
                                //  frame. Complete the fade-out here:
                                //  zero opacity (Sprite::Render skips
                                //  near-transparent sprites) and set the
                                //  disable flag (processNode skips it).
                                if (Node* const uberNode = paramNodeBridge(CacheScriptNode, 0x314))
                                {
                                    static_cast<Sprite*>(uberNode)->SetOpacity(0.f);
                                    uberNode->SetFlags(uberNode->m_Flags.m_Flags | 1u);
                                    //  The fade controller re-enables the
                                    //  UberBlackScreen every tick (clearing
                                    //  the Disable bit and restoring
                                    //  opacity), and the executor ignores
                                    //  opacity, so collapse its sprite size
                                    //  to zero: degenerate quads draw
                                    //  nothing regardless of fade state.
                                    if (EntityType::IsParentOf(tSprite, uberNode))
                                        static_cast<Sprite*>(uberNode)->SetSpriteSize(Vector4f(0.f, 0.f, 0.f, 0.f));
                                }
                                //  The HUD menu close and gameplay-HUD switch run
                                //  through the native flow: HUD_root 0x284 ->
                                //  InterMission_HUD 0x11F, and the load-screen
                                //  thread's Proc_7478E0/Proc_748840 tail.
                            }
                            for (int i = 0; i < blockCountB; ++i)
                            {
                                const uint32_t elemWords[2] = { missionBridgeStagedEntries[i].first, missionBridgeStagedEntries[i].second };
                                const char* const teleportName = (const char*)(uintptr_t)elemWords[1];
                                if (!teleportName || !teleportName[0])
                                    continue;
                                Node* const foundNodeB = FindNode(teleportName);
                                if (!foundNodeB)
                                    continue;
                                uint32_t foundWord = (uint32_t)(uintptr_t)foundNodeB;
                                if (ctrlNodeB)
                                {
                                    sendNegBridge(paramNodeBridge(ctrlNodeB, 0x48), -43, &foundWord);
                                    uint32_t zeroArg = 0;
                                    sendNegBridge(common84NodeB, -9, &zeroArg);
                                }
                                else if (common84NodeB)
                                {
                                    sendNegBridge(paramNodeBridge(common84NodeB, 0x48), -20, &foundWord);
                                }
                            }

                            // MM010 also has room, gate and hangar markers.
                            // Only the exact start marker belongs to the slide wire.
                            if (mmNode7 && common84NodeB)
                            {
                                const bool isMM010 =
                                    strcmp(loadedMissionName, "MM010_ErnestoCruz") == 0 ||
                                    strcmp(loadedMissionName, "mm010_ernestocruz") == 0;
                                Node* teleportNodeB = nullptr;
                                if (missionTeleportName && missionTeleportName[0])
                                    teleportNodeB = FindNode(missionTeleportName);
                                if (!teleportNodeB && isMM010)
                                    teleportNodeB = FindNode("MM010_ErnestoCruz_Teleport");
                                if (teleportNodeB)
                                {
                                    Vector4f spawnPos;
                                    teleportNodeB->GetWorldPos(spawnPos);
                                    // P0 test override (TOD_P0_TELEPORT=x,y,z):
                                    // place the player at an arbitrary open
                                    // area (e.g. airstrip enemy/vehicle
                                    // testing) instead of the tent marker.
                                    // Test-only; unset in normal runs.
                                    if (const char* p0Teleport = std::getenv("TOD_P0_TELEPORT"))
                                    {
                                        float tx = spawnPos.x, ty = spawnPos.y, tz = spawnPos.z;
                                        if (std::sscanf(p0Teleport, "%f,%f,%f", &tx, &ty, &tz) == 3)
                                        {
                                            LogDump::LogA((char*)"BRIDGE stage7: TOD_P0_TELEPORT override (%.1f,%.1f,%.1f) replaces marker\n",
                                                          tx, ty, tz);
                                            spawnPos = Vector4f(tx, ty, tz, 0.f);
                                        }
                                    }
                                    //  Move the Player root by the delta
                                    //  (direct SetWorldPos on the character
                                    //  landed at origin: its position is
                                    //  parent-owned/conversion-dependent).
                                    Node* const playerRoot = common84NodeB->m_Parent ? common84NodeB->m_Parent : common84NodeB;
                                    Vector4f charBefore, rootBefore;
                                    common84NodeB->GetWorldPos(charBefore);
                                    playerRoot->GetWorldPos(rootBefore);
                                    Vector4f rootTarget(rootBefore.x + (spawnPos.x - charBefore.x),
                                                        rootBefore.y + (spawnPos.y - charBefore.y),
                                                        rootBefore.z + (spawnPos.z - charBefore.z), 0.f);
                                    //  Direct local SetPos (parent at
                                    //  origin in this tree; SetWorldPos's
                                    //  parent conversion landed at zero).
                                    const bool charOwned = common84NodeB->m_Position && common84NodeB->m_Position->m_Owner == common84NodeB;
                                    const bool rootOwned = playerRoot->m_Position && playerRoot->m_Position->m_Owner == playerRoot;
                                    // The animation child already lifts the body by
                                    // the hip height. The root belongs at the marker.
                                    if (charOwned)
                                        common84NodeB->SetPos(spawnPos);
                                    else if (rootOwned)
                                        playerRoot->SetPos(rootTarget);

                                    if (m_GameCamera)
                                    {
                                        DirectX::XMMATRIX marker;
                                        teleportNodeB->GetWorldMatrix(marker);
                                        const float yaw = std::atan2(DirectX::XMVectorGetX(marker.r[2]),
                                                                     DirectX::XMVectorGetZ(marker.r[2]));
                                        if (charOwned)
                                            common84NodeB->SetOrient({ std::cos(yaw * .5f), 0.f, -std::sin(yaw * .5f), 0.f });
                                        missionCamera.geometry.surfaces.clear();
                                        missionMotion = {};
                                        m_GameCamera->SetOffset(FollowCamera::Distance);
                                        m_GameCamera->SetNearClip(.10f);
                                        missionCameraYaw = yaw;
                                        missionCameraPitch = .20f;
                                        AimFollowCamera(m_GameCamera, missionCameraYaw, missionCameraPitch);
                                    }

                                    //  The character physics reset pass (method 0x63E ->
                                    //  State_57E7E0 -> Helper_579EB0) snapshots the
                                    //  character's position/rotation into the physic node
                                    //  (params 0x2A4 -> 0xD0 -> 0xA4 and 0xB0/0xDC). It
                                    //  ran during mission load, before the placement above,
                                    //  so the physic node still held the character's
                                    //  pre-placement position and pulled the character back
                                    //  there on the next frame. Re-run it now that the
                                    //  character is at the marker so model and physic agree.
                                    if (common84NodeB->m_Parameters)
                                    {
                                        Node* const physicNode = (Node*)(uintptr_t)
                                            common84NodeB->m_Parameters[0x68 / sizeof(uint32_t)];
                                        if (Node::IsLiveRegisteredNode(physicNode))
                                        {
                                            physicNode->TriggerGlobalScript(0x63e, nullptr);
                                            LogDump::LogA((char*)"BRIDGE stage7: physics 0x63E reset after placement physic=%p\n",
                                                          (void*)physicNode);
                                        }
                                    }

                                    if (isMM010 && !nativeMovement)
                                    {
                                        //  Start the temporary wire ride along the authored
                                        //  markers. The native motion layer binds wire_glide
                                        //  but the port does not advance its play position.
                                        wireRideOwner = charOwned ? common84NodeB : (rootOwned ? playerRoot : nullptr);
                                        wireRideActive = wireRideOwner != nullptr;
                                        wireRideT = 0.f;
                                        wireRideFrom = spawnPos;
                                        wireRideTo = spawnPos;
                                        //  Ride to the room marker the authored cutscene
                                        //  action targets. The player-entry condition
                                        //  has no live script thread in the port, so
                                        //  its own event never fires; the ride still
                                        //  carries the player along the wire path.
                                        if (Node* const roomNode = FindNode("MM010_ErnestoCruz_Teleport_Room"))
                                            roomNode->GetWorldPos(wireRideTo);
                                        else if (Node* const portalNode = FindNode("player_teleport"))
                                            portalNode->GetWorldPos(wireRideTo);
                                        LogDump::LogA((char*)"BRIDGE wire ride: owner=%p from=(%.1f,%.1f,%.1f) to=(%.1f,%.1f,%.1f)\n",
                                                      (void*)wireRideOwner, wireRideFrom.x, wireRideFrom.y, wireRideFrom.z,
                                                      wireRideTo.x, wireRideTo.y, wireRideTo.z);
                                    }
                                    else
                                    {
                                        wireRideActive = false;
                                        wireRideOwner = nullptr;
                                        LogDump::LogA((char*)"BRIDGE stage7: placed player at '%s' (%.1f,%.1f,%.1f)\n",
                                                      teleportNodeB->GetName() ? teleportNodeB->GetName() : "?",
                                                      spawnPos.x, spawnPos.y, spawnPos.z);
                                    }
                                    if (!bridgeCar.vehicle)
                                    {
                                        bridgeCar.SpawnNear(this, spawnPos, missionCameraYaw);
                                        if (bridgeCar.vehicle && EntityType::IsParentOf(tModel, bridgeCar.vehicle))
                                        {
                                            // The vehicle pool root starts with the empty
                                            // DEFAULT_VEHICLE placeholder model (72 pivots,
                                            // 0 meshes). Assign the real player sedan model.
                                            ((Model*)bridgeCar.vehicle)->SetModelRes(
                                                "/Models/Vehicles_Player_Specific/Sedan_74_Standard/Vehicle.model");
                                        }
                                    }
                                }
                            }

                            //  Exhausted walk (native Helper_7458C0
                            //  after Loop5): broadcast 0x1D7 over the
                            //  scene descendants, then the scene
                            //  (0x4D,0x52,{0}) trigger (the trailing
                            //  sends/finish-pass are skipped; see the
                            //  Proc_74A8F0 census in
                            //  master_control_load_ctrl.h).
                            //  0x1D7 dispatch probe (2026-12-13): the
                            //  player still gets no live thread after
                            //  this broadcast. Log Common[0x84], its
                            //  parent chain and broadcast reachability
                            //  before/after so one headless run shows
                            //  whether the thread lives on the parent,
                            //  the node is unreachable from m_FirstChild,
                            //  or delivery is guard-rejected.
                            {
                                auto probeNode = [](const char* tag, Node* n) {
                                    if (!n)
                                    {
                                        LogDump::LogA((char*)"0x1D7 probe %s: node=null\n", tag);
                                        return;
                                    }
                                    //  Port guard: a stale/freed node in the parent
                                    //  chain must not crash the debug probe when
                                    //  reading its name/type (observed during the
                                    //  post-load 0x1D7 stage-7 completion).
                                    if (!Node::IsLiveRegisteredNode(n))
                                    {
                                        LogDump::LogA((char*)"0x1D7 probe %s: node=%p stale\n", tag, (void*)n);
                                        return;
                                    }
                                    //  The script-entity link (and even a registered
                                    //  type's own name string) can be stale memory
                                    //  during this stage, so the probe does not read
                                    //  it; IsLiveType is reported as a flag instead.
                                    const bool typeLive = n->m_ScriptEntity && EntityType::IsLiveType(n->m_ScriptEntity);
                                    ScriptThread* th = n->m_ScriptData ? n->m_ScriptData->m_ScriptThread : nullptr;
                                    //  Bounded copies: a stale node's name buffer can
                                    //  run past mapped memory in %s (observed crash
                                    //  in vsnprintf for the pre-parent probe).
                                    char nameBuf[64] = {};
                                    char typeBuf[64] = {};
                                    auto copyBounded = [](char* dst, const char* src) {
                                        if (!src || (uintptr_t)src < 0x1000000)
                                            return;
                                        for (int i = 0; i < 63 && src[i]; ++i)
                                        {
                                            const unsigned char ch = (unsigned char)src[i];
                                            if (ch < 0x20 || ch >= 0x7f)
                                                break;
                                            dst[i] = (char)ch;
                                        }
                                    };
                                    copyBounded(nameBuf, n->GetName());
                                    LogDump::LogA((char*)"0x1D7 probe %s: node=%p name=%s typelive=%d live=%d scriptData=%p thread=%p callstack=%d\n",
                                                  tag, (void*)n, nameBuf[0] ? nameBuf : "(null)", typeLive ? 1 : 0,
                                                  1, (void*)n->m_ScriptData, (void*)th,
                                                  th ? th->CallStackDepth() : -1);
                                };
                                Node* const playerParentB = common84NodeB ? common84NodeB->m_Parent : nullptr;
                                probeNode("pre common84", common84NodeB);
                                probeNode("pre parent", playerParentB);
                                probeNode("pre grandparent", playerParentB ? playerParentB->m_Parent : nullptr);
                                bool reachableB = false;
                                for (Node* anc = common84NodeB; anc && !reachableB; anc = anc->m_Parent)
                                    for (Node* sib = m_FirstChild; sib; sib = sib->m_NextSibling)
                                        if (sib == anc)
                                            reachableB = true;
                                LogDump::LogA((char*)"0x1D7 probe: common84 reachable from scene children=%d\n", reachableB ? 1 : 0);
                                BroadcastInitMethod(m_FirstChild, 0x1D7);
                                probeNode("post common84", common84NodeB);
                                probeNode("post parent", playerParentB);
                            }
                            { uint32_t zeroWord = 0; TriggerScript(0x4D, 0x52, (const uint8_t*)&zeroWord); }

                            //  The native exhausted sends (-9/-26)
                            //  and gate-0x12 Proc_7478E0 finish pass
                            //  are not fired here: in bridge context
                            //  the finish pass's trailing global
                            //  triggers reset the scene (observed:
                            //  intro splash replay). The fade-out
                            //  completion is applied directly above
                            //  instead. See the Proc_74A8F0 census in
                            //  master_control_load_ctrl.h.
                        }
                        missionBridgeStage7Done = true;
                        g_LoadScreenInfo->Deactivate();
                    }
                }
                //  Bridge watchdog (2026-12-13): one line every 300
                //  frames while a MissionCtrl thread exists, so a
                //  single headless New Game run shows exactly which
                //  bridge stage the load parks at. Log-only; no game
                //  state is touched.
                static int bridgeWatchdogTicks = 0;
                if (missionThread && (++bridgeWatchdogTicks % 300) == 0)
                {
                    LogDump::LogA((char*)"BRIDGE watchdog: tick=%d depth=%d state=%d lists=%d s2=%d s4=%d s5=%d s6=%d s7=%d\n",
                                  bridgeWatchdogTicks, missionThread->CallStackDepth(),
                                  missionThread->CurrentStackState(), missionListsReady ? 1 : 0,
                                  missionBridgeStage2Done ? 1 : 0, missionBridgeStage4Done ? 1 : 0,
                                  missionBridgeStage5Done ? 1 : 0, missionBridgeStage6Done ? 1 : 0,
                                  missionBridgeStage7Done ? 1 : 0);
                }
            }
        }
    }

    updatePhase(7);   //  mission block-load stages
#ifdef PLATFORM_LINUX
    {
        //  The bridge's synchronous map load can complete before the native
        //  load-screen thread (Proc_74A8F0/Proc_748840/Proc_7478E0) runs.
        //  That thread leaves the HUD in its loading/menu state, so re-enter
        //  gameplay HUD through HUD_root's native 0x284 method once the
        //  block-load pass has finished.
        static bool hudEnteredAfterLoad = false;
        if (bridgeCar.vehicle && !hudEnteredAfterLoad && g_LoadCtrlBlockLoadFinished)
        {
            hudEnteredAfterLoad = true;
            if (Node* const hudRoot = FindNode("HUD"))
            {
                //  The HUD thread can have been recycled by RunRestAndReset
                //  (native @48EDA0 also releases at callstack size < 2) when
                //  a nested dispatch pumped it to its field-60 frame; a
                //  threadless 0x284 dispatch then no-ops because 0x284's
                //  handler is not the field-60 handler. Recreate the thread
                //  the way startup does (0x161 InitialFrame installs the
                //  controller frames, 0x280 installs the 0x284 frame) with
                //  the menu-type flag cleared so 0x280 does not re-open the
                //  startup page, then send 0x284 normally.
                const bool hudThreadAlive = hudRoot->m_ScriptData &&
                    hudRoot->m_ScriptData->m_ScriptThread &&
                    hudRoot->m_ScriptData->m_ScriptThread->CallStackDepth() > 0;
                if (!hudThreadAlive)
                {
                    if (hudRoot->m_Parameters)
                        hudRoot->m_Parameters[0x50 / sizeof(uint32_t)] = 0;
                    hudRoot->TriggerGlobalScript(0x161, nullptr);
                    hudRoot->TriggerGlobalScript(0x280, nullptr);
                }
                int enterGame = 1;
                hudRoot->TriggerGlobalScript(0x284, &enterGame);
                LogDump::LogA((char*)"BRIDGE HUD gameplay enter after load (0x284)\n");
            }
        }
    }
    updatePhase(8);   //  HUD gameplay enter after block load
    // The Linux mission bridge drives camera-relative movement and right-drag
    // orbit only while its follow camera is active.
    if ((m_LoadedBlocks[2] || m_LoadedBlocks[3]) && m_GameCamera && m_ActiveCamera == m_GameCamera &&
        m_GameCamera->GetOffset() == FollowCamera::Distance && CommonScriptNode && CommonScriptNode->m_Parameters)
    {
        const uint32_t playerWord = CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)];
        Node* playerNode = reinterpret_cast<Node*>(static_cast<uintptr_t>(playerWord));
        if (!Node::IsLiveRegisteredNode(playerNode))
            playerNode = nullptr;
        Node* const playerRoot = playerNode ? (playerNode->m_Parent ? playerNode->m_Parent : playerNode) : nullptr;
        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        if (playerNode && playerRoot && keys)
        {
            int mouseX = 0, mouseY = 0;
            const Uint32 buttons = SDL_GetRelativeMouseState(&mouseX, &mouseY);
            const bool mouseOrbit = (buttons & SDL_BUTTON_RMASK) && (mouseX || mouseY);
            if (!nativeMovement)
                bridgeCar.Update(playerNode, keys, RealTimePassed, mouseX, mouseY, mouseOrbit);
            if (!bridgeCar.driving)
            {
            if (mouseOrbit)
            {
                missionCameraYaw += mouseX * .005f;
                missionCameraPitch = std::clamp(missionCameraPitch + mouseY * .005f, -.23f, .95f);
                AimFollowCamera(m_GameCamera, missionCameraYaw, missionCameraPitch);
            }
            const float fwdIn = (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP] ? 1.0f : 0.0f)
                - (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN] ? 1.0f : 0.0f);
            const float strafeIn = (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT] ? 1.0f : 0.0f)
                - (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT] ? 1.0f : 0.0f);
            if (missionMotion.player != playerNode)
            {
                missionMotion = {};
                missionMotion.player = playerNode;
            }
            const bool crouch = keys[SDL_SCANCODE_LCTRL] || keys[SDL_SCANCODE_RCTRL];
            missionMotion.walking = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];
            const float dt = std::clamp(RealTimePassed, 0.f, .3f);
            const float speed = crouch || missionMotion.crouched ? 1.1f : missionMotion.walking ? 1.8f : 5.f;
            const bool charOwned = playerNode->m_Position && playerNode->m_Position->m_Owner == playerNode;
            const bool rootOwned = playerRoot->m_Position && playerRoot->m_Position->m_Owner == playerRoot;
            if (charOwned || rootOwned)
            {
                Node* owner = charOwned ? playerNode : playerRoot;
                if (!nativeMovement && wireRideActive && wireRideOwner)
                {
                    //  Experiment (`TOD_FORCE_WIRE_STATE`): enter the native
                    //  wire-travel state that the authored sequence never
                    //  dispatches in the port. Method 0x313 runs
                    //  State_5FA340, which installs Handler_5F0680 with
                    //  Handler_5F8FB0 as next - the handler that follows the
                    //  wire attach node. Dispatched here, outside the wire
                    //  handler's own call stack.
                    static bool forcedNativeTravel = false;
                    if (!forcedNativeTravel && std::getenv("TOD_FORCE_WIRE_STATE") && WireTravelCtrlNode)
                    {
                        forcedNativeTravel = true;
                        ScriptThread* const ctrlThread = (WireTravelCtrlNode->m_ScriptData)
                            ? WireTravelCtrlNode->m_ScriptData->m_ScriptThread : nullptr;
                        LogDump::LogA((char*)"BRIDGE forcing wire travel state 0x313 on %p thread=%p depth=%d state=%d\n",
                                      (void*)WireTravelCtrlNode, (void*)ctrlThread,
                                      ctrlThread ? ctrlThread->CallStackDepth() : -1,
                                      ctrlThread ? ctrlThread->CurrentStackState() : -1);
                        WireTravelCtrlNode->TriggerGlobalScript(0x313, nullptr);
                        //  The queued state message only runs when the ctrl thread is
                        //  resumed; wake it past a parked wait so the native travel
                        //  handler (5EF680 -> ... -> 5F0680/5F8FB0) can start.
                        if (ctrlThread)
                            ctrlThread->WakeWithRef();
                    }
                    //  Temporary authored-marker ride (see the statics above).
                    //  The position follows the gravity-driven speed profile
                    //  along the wire and the camera is aimed down the wire, so
                    //  the ride reads as a slide instead of a sideways flyby.
                    //  Write the position directly: SetPos' subtree refresh can
                    //  hit a stale child in the player chain.
                    wireRideElapsed += dt;
                    const float travelled = wireRideSpeed * wireRideElapsed +
                        0.5f * wireRideAccel * wireRideElapsed * wireRideElapsed;
                    wireRideT = wireRideDistance > 0.f
                        ? std::min(1.f, travelled / wireRideDistance) : 1.f;
                    const Vector4f target{
                        wireRideFrom.x + wireRideDelta.x * wireRideT,
                        wireRideFrom.y + wireRideDelta.y * wireRideT,
                        wireRideFrom.z + wireRideDelta.z * wireRideT, 0.f};
                    if (wireRideDistance > 0.f)
                    {
                        const float yaw = std::atan2(wireRideDelta.x, wireRideDelta.z);
                        const float pitch = std::asin(std::clamp(-wireRideDelta.y / wireRideDistance, -1.f, 1.f));
                        missionCameraYaw = yaw;
                        missionCameraPitch = pitch;
                        AimFollowCamera(m_GameCamera, missionCameraYaw, missionCameraPitch);
                    }
                    // Move the actor and mark its subtree for transform rebuild.
                    // SetPos' recursive refresh can dereference a freed player
                    // child during the ride; the guarded mark updates the body
                    // and bones without that walk.
                    if (wireRideOwner->m_Position &&
                        wireRideOwner->m_Position->m_Owner == wireRideOwner)
                    {
                        wireRideOwner->SetPosFast_Impl(target);
                        MarkSubtreeForRefreshSafe(wireRideOwner);
                    }
                    if (std::getenv("TOD_WIRE_TRACE"))
                    {
                        //  Where the ride actually puts things: the ride owner,
                        //  the player character and the camera. A camera far
                        //  from the owner explains a ride without a visible
                        //  hanging character.
                        static int rideTraceTick = 0;
                        if ((rideTraceTick++ % 30) == 0)
                        {
                            Vector4f ownerPos{}, playerPos{}, cameraPos{};
                            wireRideOwner->GetWorldPos(ownerPos);
                            playerNode->GetWorldPos(playerPos);
                            if (m_GameCamera)
                            {
                                DirectX::XMMATRIX cameraMatrix;
                                m_GameCamera->GetWorldMatrix(cameraMatrix);
                                cameraPos = Vector4f(DirectX::XMVectorGetX(cameraMatrix.r[3]),
                                                      DirectX::XMVectorGetY(cameraMatrix.r[3]),
                                                      DirectX::XMVectorGetZ(cameraMatrix.r[3]), 0.f);
                            }
                            LogDump::LogA((char*)"WIRETRACE t=%.2f owner=(%.1f,%.1f,%.1f) player=(%.1f,%.1f,%.1f) cam=(%.1f,%.1f,%.1f)\n",
                                          wireRideT,
                                          ownerPos.x, ownerPos.y, ownerPos.z,
                                          playerPos.x, playerPos.y, playerPos.z,
                                          cameraPos.x, cameraPos.y, cameraPos.z);
                        }
                    }
                    // Keep the player's collision entry in sync for the
                    // authored player-entry trigger at the end of the ride.
                    if (playerNode->m_QuadTree)
                    {
                        playerNode->_484CC0(0);
                        playerNode->m_QuadTree->_8A3320();
                    }
                    if (wireRideT >= 1.f)
                    {
                        wireRideActive = false;
                        LogDump::LogA((char*)"BRIDGE wire ride finished at (%.1f,%.1f,%.1f)\n",
                                      target.x, target.y, target.z);
                        //  The condition thread is gone, so its result never
                        //  updates. Set the result property the trigger root
                        //  reads (0x833) and dispatch its authored condition-met
                        //  event; the root then runs the cutscene/teleport actions.
                        Node* const portal = FindNode("player_teleport");
                        Node* const condition = portal ? portal->FindNode("Condition_Playerenter") : nullptr;
                        if (portal && condition && condition->m_Parameters)
                        {
                            uint32_t one = 1, before = 0, after = 0;
                            condition->GetScriptEntityPropertyValue(0x833, (uint8_t*)&before);
                            condition->CallPropertySetter(0x833, &one);
                            condition->GetScriptEntityPropertyValue(0x833, (uint8_t*)&after);
                            LogDump::LogA((char*)"BRIDGE wire ride: condition 0x833 %u -> %u\n", before, after);
                            uint32_t buf[2] = {0, 0};
                            portal->TriggerGlobalScript(0x219, buf);
                            //  The cutscene driver requires Cache+0x254+0xA8, the
                            //  physics placement-complete handshake. The bridge
                            //  placed the player directly, so publish the same
                            //  completion the physic state would.
                            if (CacheScriptNode && CacheScriptNode->m_Parameters)
                            {
                                Node* const cache254 = (Node*)(uintptr_t)
                                    CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)];
                                if (Node::IsLiveRegisteredNode(cache254) && cache254->m_Parameters)
                                {
                                    cache254->_86B4B0(0x25);
                                    cache254->m_Parameters[0xA8 / sizeof(uint32_t)] = 1;
                                    LogDump::LogA((char*)"BRIDGE wire ride: set Cache254+0xA8 placement complete\n");
                                }
                            }
                        }
                    }
                }
                else if (!nativeMovement)
                {
                float dx = 0, dz = 0;
                if (fwdIn || strafeIn)
                {
                    using namespace DirectX;
                    XMMATRIX camera;
                    m_GameCamera->GetMatrix(camera);
                    const auto forward = XMVector3Normalize(XMVectorSetY(camera.r[2], 0));
                    const auto right = XMVector3Normalize(XMVectorSetY(camera.r[0], 0));
                    const auto delta = XMVector3Normalize(forward * fwdIn + right * strafeIn) * (speed * dt);
                    dx = XMVectorGetX(delta);
                    dz = XMVectorGetZ(delta);
                    const float halfYaw = .5f * std::atan2(dx, dz);
                    owner->SetOrient({std::cos(halfYaw), 0.f, -std::sin(halfYaw), 0.f});
                }
                Vector4f feet;
                playerNode->GetWorldPos(feet);
                const bool jump = keys[SDL_SCANCODE_SPACE] || Platform_Linux::KeyWentDown(SDL_SCANCODE_SPACE);
                const auto next = missionMotion.Advance(missionCamera.geometry, {feet.x, feet.y, feet.z},
                                                        dx, dz, dt, jump, crouch);
                if (next.x != feet.x || next.y != feet.y || next.z != feet.z)
                {
                    Vector4f pos;
                    owner->GetWorldPos(pos);
                    owner->SetPos(Vector4f(pos.x + (next.x - feet.x), pos.y + (next.y - feet.y),
                                           pos.z + (next.z - feet.z), 0.f));
                }
                }
            }
            }

            updatePhase(9);   //  input, MissionMotion::Advance, SetPos
            //  Drive the player character's native animation pass directly.
            //  The character-list walk LOD-culls it (stale quad bounds), so
            //  no AnimLayer ever advanced. The animation child is the
            //  Character stored at PlayerCharacter+0x50.
            if (Node* const animationNode = playerNode->m_Parameters
                    ? (Node*)(uintptr_t)playerNode->m_Parameters[0x50 / sizeof(uint32_t)] : nullptr)
            {
                if (animationNode->m_ScriptEntity && tCharacter &&
                    EntityType::IsParentOf(tCharacter, animationNode))
                {
                    static bool loggedPlayerAnim = false;
                    if (!loggedPlayerAnim)
                    {
                        loggedPlayerAnim = true;
                        LogDump::LogA((char*)"BRIDGE player animation update %p\n", (void*)animationNode);
                    }
                    int forceArgs[1] = {0};
                    static_cast<Character*>(animationNode)->ForceAnimationUpdate(forceArgs);
                }
            }

            //  Companion wake for Local_7E2110 gate 4: the cutscene action
            //  parks at state 3 waiting for a call-stack ref that the
            //  companion node never sends in the port. Supply it when parked.
            if (std::getenv("TOD_WAKE_CUTSCENE"))
            {
                static int wakeTick = 0, wakes = 0;
                if (wakes < 10 && (wakeTick++ % 20) == 0)
                {
                    Node* const cutscene = FindNode("Activate_CUTSCENE_uk_mm010_025_mc");
                    ScriptThread* const cutThread = (cutscene && cutscene->m_ScriptData)
                        ? cutscene->m_ScriptData->m_ScriptThread : nullptr;
                    if (cutThread && cutThread->CallStackDepth() >= 2 &&
                        cutThread->CurrentStackState() == 3)
                    {
                        ++wakes;
                        LogDump::LogA((char*)"BRIDGE cutscene wake %d thread=%p\n", wakes, (void*)cutThread);
                        cutThread->WakeWithRef();
                    }
                    //  The movie pipeline (Handler_635FA0) parks at stage
                    //  9/10 until params+0x34/+0x38 are published by its
                    //  companion. Supply them once parked.
                    Node* const movieCtrl = FindNode("uk_mm010_025_mc_player");
                    ScriptThread* const movieThread = (movieCtrl && movieCtrl->m_ScriptData)
                        ? movieCtrl->m_ScriptData->m_ScriptThread : nullptr;
                    if (movieCtrl && movieCtrl->m_Parameters && movieThread &&
                        movieThread->CurrentStackState() == 0xa)
                    {
                        movieCtrl->m_Parameters[0x34 / sizeof(uint32_t)] = 1;
                        movieCtrl->m_Parameters[0x38 / sizeof(uint32_t)] = 1;
                        LogDump::LogA((char*)"BRIDGE movie pipeline wake thread=%p\n", (void*)movieThread);
                        movieThread->WakeWithRef();
                    }
                }
            }

            // P0 gameplay diagnostic (TOD_P0_TRACE=1, log-only): once per
            // mission entry, dump world positions of named nodes relevant
            // to enemy/vehicle/trigger verification; then trace the
            // player's bridge-driven position and motion state so headless
            // drives can measure movement, walk/crouch speeds and jumps
            // without relying on screenshot pixel diffs alone.
            static const bool p0Trace = std::getenv("TOD_P0_TRACE") != nullptr;
            if (p0Trace)
            {
                // Placed enemy nodes near the player at census time, kept
                // alive for the periodic P0ENEMY trace below (positions
                // only; the walk itself happens once).
                static std::vector<std::pair<float, Node*>> p0Enemies;
                static std::vector<Node*> p0AIChars;
                static bool p0CensusDone = false;
                if (!p0CensusDone)
                {
                    p0CensusDone = true;
                    static const char* const keywords[] = {
                        "Vehicle", "Enemy", "Soldier", "Trigger", "Teleport",
                        "Jeep", "Character", "Player", "Marco", "Rocco", "Checkpoint",
                        "Door", "Gate", "Garage", "Tent", "Truck", "Military",
                        "Exit", "Wire", "SlideWire", "SPECIAL",
                    };
                    std::vector<Node*> stack;
                    if (m_FirstChild)
                        stack.push_back(m_FirstChild);
                    int visited = 0;
                    while (!stack.empty() && visited < 60000)
                    {
                        Node* node = stack.back();
                        stack.pop_back();
                        ++visited;
                        if (node->m_FirstChild)
                            stack.push_back(node->m_FirstChild);
                        if (node->m_NextSibling)
                            stack.push_back(node->m_NextSibling);
                        const char* name = node->GetName();
                        if (!name)
                            continue;
                        for (const char* keyword : keywords)
                        {
                            if (std::strstr(name, keyword))
                            {
                                Vector4f pos;
                                node->GetWorldPos(pos);
                                LogDump::LogA((char*)"P0CENSUS %s pos=(%.1f,%.1f,%.1f)\n",
                                              name, pos.x, pos.y, pos.z);
                                if (std::strncmp(name, "AICharacter", 11) == 0 &&
                                    (pos.x != 0.f || pos.y != 0.f || pos.z != 0.f))
                                    p0AIChars.push_back(node);
                                if (std::strstr(name, "Enemy") &&
                                    (pos.x != 0.f || pos.y != 0.f || pos.z != 0.f))
                                {
                                    Vector4f spawnPos;
                                    playerNode->GetWorldPos(spawnPos);
                                    const float dx = pos.x - spawnPos.x;
                                    const float dz = pos.z - spawnPos.z;
                                    const float dist = std::sqrt(dx * dx + dz * dz);
                                    if (dist < 150.f)
                                        p0Enemies.emplace_back(dist, node);
                                }
                                break;
                            }
                        }
                    }
                    LogDump::LogA((char*)"P0CENSUS done visited=%d\n", visited);
                    std::sort(p0Enemies.begin(), p0Enemies.end(),
                              [](const auto& a, const auto& b) { return a.first < b.first; });
                    if (p0Enemies.size() > 24)
                        p0Enemies.resize(24);
                    LogDump::LogA((char*)"P0CENSUS enemies tracked=%zu\n", p0Enemies.size());
                }
                // One-shot wall dump: non-walkable collision triangles near
                // the player (min/max xz + y span) so headless navigation
                // can find tent/door gaps instead of probing blindly.
                static bool p0WallDumpDone = false;
                static int p0WallFrames = 0;
                if (!p0WallDumpDone && ++p0WallFrames > 20)
                {
                    p0WallDumpDone = true;
                    Vector4f playerPos;
                    playerNode->GetWorldPos(playerPos);
                    int printed = 0;
                    for (const auto& t : missionCamera.geometry.surfaces)
                    {
                        if (t.walkable)
                            continue;
                        const float cx = .5f * (t.low.x + t.high.x) - playerPos.x;
                        const float cz = .5f * (t.low.z + t.high.z) - playerPos.z;
                        if (cx * cx + cz * cz > 625.f)
                            continue;
                        LogDump::LogA((char*)"P0WALL x[%.1f,%.1f] z[%.1f,%.1f] y[%.1f,%.1f]\n",
                                      t.low.x, t.high.x, t.low.z, t.high.z, t.low.y, t.high.y);
                        if (++printed >= 300)
                            break;
                    }
                    LogDump::LogA((char*)"P0WALL done printed=%d surfaces=%zu\n",
                                  printed, missionCamera.geometry.surfaces.size());
                }
                static int p0EnemyFrames = 0;
                if ((++p0EnemyFrames % 100) == 0 && (!p0Enemies.empty() || !p0AIChars.empty()))
                {
                    Vector4f playerPos;
                    playerNode->GetWorldPos(playerPos);
                    for (auto& [spawnDist, enemy] : p0Enemies)
                    {
                        if (!Node::IsLiveRegisteredNode(enemy))
                            continue;
                        Vector4f pos;
                        enemy->GetWorldPos(pos);
                        const float dx = pos.x - playerPos.x;
                        const float dz = pos.z - playerPos.z;
                        LogDump::LogA((char*)"P0ENEMY %s pos=(%.1f,%.1f,%.1f) dist=%.1f\n",
                                      enemy->GetName() ? enemy->GetName() : "?",
                                      pos.x, pos.y, pos.z, std::sqrt(dx * dx + dz * dz));
                    }
                    for (Node* aiChar : p0AIChars)
                    {
                        if (!Node::IsLiveRegisteredNode(aiChar))
                            continue;
                        Vector4f pos;
                        aiChar->GetWorldPos(pos);
                        const float dx = pos.x - playerPos.x;
                        const float dz = pos.z - playerPos.z;
                        LogDump::LogA((char*)"P0ENEMY %s pos=(%.1f,%.1f,%.1f) dist=%.1f\n",
                                      aiChar->GetName() ? aiChar->GetName() : "?",
                                      pos.x, pos.y, pos.z, std::sqrt(dx * dx + dz * dz));
                    }
                }
                static int p0TraceFrames = 0;
                if ((++p0TraceFrames % 2) == 0)
                {
                    Vector4f pos;
                    playerNode->GetWorldPos(pos);
                    DirectX::XMMATRIX cameraMatrix;
                    m_GameCamera->GetMatrix(cameraMatrix);
                    const auto camFwd = DirectX::XMVector3Normalize(
                        DirectX::XMVectorSetY(cameraMatrix.r[2], 0));
                    const float traceFwd = (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP] ? 1.0f : 0.0f)
                        - (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN] ? 1.0f : 0.0f);
                    const float traceStrafe = (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT] ? 1.0f : 0.0f)
                        - (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT] ? 1.0f : 0.0f);
                    const float traceDt = std::clamp(RealTimePassed, 0.f, .3f);
                    LogDump::LogA((char*)"P0TRACE pos=(%.2f,%.2f,%.2f) fwd=%.0f strafe=%.0f "
                                        "walk=%d crouch=%d airborne=%d vel=%.2f dt=%.3f jump=%d camf=(%.2f,%.2f)\n",
                                  pos.x, pos.y, pos.z, traceFwd, traceStrafe,
                                  missionMotion.walking ? 1 : 0,
                                  missionMotion.crouched ? 1 : 0,
                                  missionMotion.airborne ? 1 : 0,
                                  missionMotion.velocity, traceDt,
                                  missionMotion.jumpHeld ? 1 : 0,
                                  DirectX::XMVectorGetX(camFwd), DirectX::XMVectorGetZ(camFwd));
                    // One-shot vertex dump when the player first enters
                    // the tent north vestibule (door wedge area): exact
                    // triangle vertices near the player so the blocking
                    // leaf/flap/wall planes can be raycast offline.
                    static bool p0VestibuleDumpDone = false;
                    if (!p0VestibuleDumpDone && pos.z < -2278.0f && pos.x < -518.f)
                    {
                        p0VestibuleDumpDone = true;
                        int printed = 0;
                        for (const auto& t : missionCamera.geometry.surfaces)
                        {
                            const float cx = .5f * (t.low.x + t.high.x) - pos.x;
                            const float cz = .5f * (t.low.z + t.high.z) - pos.z;
                            if (cx * cx + cz * cz > 225.f)
                                continue;
                            LogDump::LogA((char*)"P0TRI walk=%d v0=(%.2f,%.2f,%.2f) v1=(%.2f,%.2f,%.2f) v2=(%.2f,%.2f,%.2f)\n",
                                          t.walkable ? 1 : 0,
                                          t.p[0].x, t.p[0].y, t.p[0].z,
                                          t.p[1].x, t.p[1].y, t.p[1].z,
                                          t.p[2].x, t.p[2].y, t.p[2].z);
                            if (++printed >= 400)
                                break;
                        }
                        LogDump::LogA((char*)"P0TRI done printed=%d at (%.1f,%.1f,%.1f)\n",
                                      printed, pos.x, pos.y, pos.z);
                    }
                }
            }

            // Camera::GetMatrix backs the eye away from this focus point
            // along the current look direction by the configured offset.
            Vector4f focus;
            if (bridgeCar.driving)
                focus = Vector4f(bridgeCar.groundPos.x, bridgeCar.groundPos.y + 1.25f,
                                  bridgeCar.groundPos.z, 0.f);
            else
            {
                playerNode->GetWorldPos(focus);
                focus.y += missionMotion.crouched ? .9f : 1.25f;
            }
            m_GameCamera->SetPos(focus);
        }
    }
    updatePhase(10);   //  animation drive, camera placement
#endif

    //  Script-thread tick (@897E7D..@897EA7): native drives the
    //  registry threads through @896180 when the scaled time is
    //  positive (and the realtime walk @88E1E0 when stopped). The
    //  per-node Update walk below remains the Linux bridge's scene
    //  traversal; the registry pump itself is the tick driver.
    updatePhase(11);  //  after the Linux bridge, before the script-thread gate
    if (TimePassed > 0.f)
    {
        if (m_PlayMode == MODE_STOP)
        {
            for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
                child->_88E1E0();
        }
        else
        {
#ifdef PLATFORM_LINUX
            // The port maintains the registry as script threads attach. Refresh
            // the native scheduler's count before dispatching native movement.
            if (nativeMovement)
                m_NodesWithUpdateOrBlockingScripts = (int)Node::NodesWithUpdateOrBlockingScripts.size();
#endif
            RunThreadTick896180(this);
        }
    }
    updatePhase(12);  //  registry thread pump + StoreGameCamera
    StoreGameCamera();

    //  Port bridge: the frontend .main VM script requests the startup menu
    //  by sending method 0x280 to HUD_root after init_cache marks its
    //  params+0x50 = 1 (LabA65 @713440). The port does not execute VM sends,
    //  so on the first frontend update forward 0x280 to HUD_root; HUD_root
    //  opens InterMission_HUD (0x482), which builds the startup page.
    if (FindNode("StartMap") && !FindNode("StartScreen"))
    {
        static Scene* menuBridgeScene = nullptr;
        static bool menuBridgeRequested = false;
        static bool autoMissionRequested = false;
        if (menuBridgeScene != this)
        {
            menuBridgeScene = this;
            menuBridgeRequested = false;
            autoMissionRequested = false;
        }
        if (!menuBridgeRequested)
        {
            Node* const hudRoot = FindNode("HUD");
            if (hudRoot && hudRoot->m_Parameters)
            {
                //  The native startup fade-out of UberBlackScreen is driven
                //  from init_cache Case16; until that runs it covers the
                //  menu. Drop it here like the mission-load bridge below
                //  does when the fade registration does not complete.
                Node* const uber = (CacheScriptNode && CacheScriptNode->m_Parameters)
                    ? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x314 / sizeof(uint32_t)] : nullptr;
                if (uber)
                {
                    uber->SetFlags(uber->m_Flags.m_Flags | 1u);
                    if (EntityType::IsParentOf(tSprite, uber))
                    {
                        static_cast<Sprite*>(uber)->SetOpacity(0.f);
                        static_cast<Sprite*>(uber)->SetSpriteSize(Vector4f(0.f, 0.f, 0.f, 0.f));
                    }
                }
                hudRoot->m_Parameters[0x50 / sizeof(uint32_t)] = 1;
                hudRoot->TriggerGlobalScript(0x280, nullptr);
                menuBridgeRequested = true;
            }
        }
        if (g_RequestedMission && !autoMissionRequested)
        {
            autoMissionRequested = true;
            NewGameRequested = true;
            LogDump::LogA((char*)"BRIDGE auto-start requested mission %s\n",
                          g_RequestedMissionName ? g_RequestedMissionName : "?");
        }
    }

    if (SceneInstance)
        NodeTick::Run(SceneInstance->m_FirstChild, 0);

#endif

    //  ---- scene-id flag (@89805F..@8980A4) ----
    //  Bit 0x20 of the id byte ([entity+0x14], m_Id._3 bit 2) marks a
    //  subtree whose collision caches must be dropped: clear this node's
    //  CollisionProbe cache when it is one, run the recursive @892F50 walk
    //  over every child, and clear the bit.
    if (m_Id._3 & 4)
    {
        if (m_ScriptEntity)
        {
            for (EntityType* type = m_ScriptEntity; type; type = type->Parent)
            {
                if (type == tCollisionProbe)
                {
                    //  The type check above proves the object really is a
                    //  CollisionProbe; Scene and CollisionProbe are unrelated
                    //  classes, so this is the native ecx reinterpretation.
                    reinterpret_cast<CollisionProbe*>(this)->ClearCache_Impl();
                    break;
                }
            }
        }

        for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
            ClearCollisionProbeCaches(child);

        m_Id._3 &= ~4u;
    }

    updatePhase(13);  //  port bridge tail (menu forwarding, NodeTick scene walk)
    updatePhase(14);  //  scene-id flag, end of update
    if (updatePhaseTime)
    {
        static const char* const kPhaseNames[16] = {
            "early", "save", "rewindrec", "clock", "rewindseal", "fade",
            "menuText", "stages", "hudenter", "inputprep", "anim", "pump",
            "scenetick", "tail"};
        char line[512];
        int off = 0;
        double updateTotal = 0.0;
        for (int i = 0; i < 15 && kPhaseNames[i]; ++i)
        {
            updateTotal += updatePhaseMs[i];
            off += std::snprintf(line + off, sizeof(line) - (size_t)off,
                                 (i ? " %s=%.1f" : "%s=%.1f"), kPhaseNames[i], updatePhaseMs[i]);
        }
        LogDump::LogA((char*)"UPDATETIME %s total=%.1f (ms)\n", line, updateTotal);
    }
}

void Scene::Render()
{
    const DWORD64 startTime = __rdtsc();

    for (uint32_t i = 0; i < 31; ++i)
    {
        FrameBuffer* fb = m_FrameBuffers[i];

        fb->Reset();
        fb->SubmitEnableLightingCommand(0);

        if (i == 0 || i == 2 || i == 19)
        {
            fb->SubmitEnableAlphaChannelCommand(false);
            fb->SubmitEnableAlphaTestCommand(false);
        }
        else
        {
            fb->SubmitEnableAlphaChannelCommand(true);
            fb->SubmitEnableAlphaTestCommand(true);
        }

        if (i == 16 || i == 15)
            fb->SubmitSetBlendModeCommand(true);
        else
            fb->SubmitSetBlendModeCommand(false);
    }

    m_FrameBuffers[4]->SubmitSetZBiasCommand(1);
    m_FrameBuffers[5]->SubmitSetZBiasCommand(2);
    m_FrameBuffers[19]->SubmitEnableZTestCommand(true);

    g_GfxInternal->SetClearFlagsForBufferIndex(2, 27);

    if (m_ActiveCamera)
    {
        m_ActiveCamera->UpdateCameraMatrix();
        Camera::StoreActiveCameraPosition();

        DirectX::XMMATRIX cameraMatrix;
        m_ActiveCamera->GetMatrix(cameraMatrix);
    }

    if (!g_LoadScreenInfo->m_Enabled)
    {
        if (!MoviePlayer::Instance)
        {
            if (DynamicSurroundGeometry::_A3E0DC)
                //  @8FA270's receiver is the shared spawn-list singleton
                //  _A3E0DC itself, not a DynamicSurroundGeometry instance:
                //  the sole native caller (@896478) does
                //  `mov ecx,[0xA3E0DC]; call 8FA270`, and the body saves
                //  ecx->esi and touches only offsets 0x00..0x14 of it --
                //  the 6-dword {buffer,count,capacity,flags,maxDistance,
                //  active} list created by the first Surround/Dynamic
                //  instance. The static explicit-pointer form is therefore
                //  faithful; do not convert to an object method. (The body
                //  is still an empty stub -- see DynamicSurroundGeometry.cpp.)
                DynamicSurroundGeometry::_8FA270(DynamicSurroundGeometry::_A3E0DC);
            if (Scene::SceneInstance->m_ActiveCamera)
                g_GfxInternal->SetGameCameraMatrix(&Scene::SceneInstance->m_ActiveCamera->m_CameraMatrix);
        }

        if (MoviePlayer::Instance)
            MoviePlayer::Instance->Render();
    }

    //  Per-node render walk (@8965A3): copy the active camera's
    //  matrix (@896500 rows from [scene+0x6C]) and call
    //  Node::_88C310 on every top-level child (linked via
    //  +0x34 next-sibling; the walk recurses). This was missing
    //  entirely, so Overdose.scene rendered nothing at all
    //  (pure black) while the intro movie -- drawn directly by
    //  MoviePlayer::Render above -- still appeared.
    {
        //  Native @8964D4: build a shifted temp CameraMatrix for
        //  the walk -- ActiveCameraPosition -> m_Vec[0], then the
        //  active camera's planes m_Vec[0..4] -> m_Vec[1..5]
        //  (the layout _88C310/_8A1310 consume; SetupMatrix stores
        //  pos in m_Vec[5] with planes in m_Vec[0..4]). MoviePlayer
        //  and LoadScreenInfo already shift the same way; the
        //  previous direct copy fed _88C310 a plane as the camera
        //  position and the position slot as the far plane.
        CameraMatrix cammat = {};
        if (m_ActiveCamera)
        {
            cammat.m_Vec[0] = Camera::ActiveCameraPosition;
            for (int pi = 0; pi < 5; ++pi)
                cammat.m_Vec[pi + 1] = m_ActiveCamera->m_CameraMatrix.m_Vec[pi];
        }
#ifdef PLATFORM_LINUX
        FollowCamera& arm = missionCamera;
        arm.geometry.surfaces.clear();
        if (m_ActiveCamera && m_ActiveCamera == m_GameCamera &&
            (m_LoadedBlocks[2] || m_LoadedBlocks[3]) && m_GameCamera->GetOffset() == FollowCamera::Distance)
        {
            //  Keep the mission view upright even if a native camera state
            //  left it rolled 180 degrees after the bridge placed the player.
            AimFollowCamera(m_GameCamera, missionCameraYaw, missionCameraPitch);
            DirectX::XMMATRIX pivot;
            m_GameCamera->GetWorldMatrix(pivot);
            arm.focus = pivot.r[3];
            //  During the slide-wire ride the arm sits inside the wire,
            //  the hangar walls and the hanging player, so the collision
            //  resolve collapses it onto the player and the ride becomes
            //  invisible. Keep the authored third-person distance for the
            //  ride (ignore collision); normal play keeps the resolve.
            arm.ignoreCollision = wireRideActive || bridgeCar.driving;
            // The temporary ride is a wide cinematic view of the slide, not
            // the normal over-the-shoulder gameplay arm. Driving keeps the
            // camera out of the car's own body.
            arm.distanceLimit = bridgeCar.driving ? 10.0f
                : (wireRideActive ? 5.5f : FollowCamera::Distance);
            FollowCamera::current = &arm;
        }
#endif
        for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
            child->_88C310(&cammat);
#ifdef PLATFORM_LINUX
        if (FollowCamera::current)
        {
            FollowCamera::current = nullptr;
            // Apply the collision-adjusted eye to queued draws without
            // changing the player's orbit input or movement heading.
            DirectX::XMMATRIX pivot;
            m_GameCamera->GetWorldMatrix(pivot);
            const auto view = arm.Resolve(pivot);
            g_GfxInternal->SetBufferViewMatrixByIndex(view, -1);
            g_GfxInternal->SetBufferViewMatrixByIndex(DirectX::XMMatrixIdentity(), 27);
        }
#endif
    }

    for (uint32_t i = 30; i; i--)
        m_FrameBuffers[i]->_436BF0();

    if (m_CollisionListList.size())
    {
        void* scratchpadMemory = MemoryManager::AllocatorsList[SCRATCHPAD]->AllocateAligned(ALIGN_4BYTES(4 * m_CollisionListList.size() + 127), 64, __FILE__, __LINE__);
        for (uint32_t i = m_CollisionListList.size(); i; --i)
        {
            CollisionInfo* collisionList = m_CollisionListList[i - 1];
            if (collisionList->m_Owner && ((Node*)collisionList->m_Owner)->m_QuadTree)
                collisionList->CommitCollision();
        }

        MemoryManager::ReleaseMemory(scratchpadMemory, true);
    }

    NewFrameNumber++;

    const DWORD64 endTime = __rdtsc();
}

void Scene::ReleaseQuadTreeAndRenderlist()
{
    //  @896C30: clear the scene lists, drop the render buffers and release the
    //  quad trees.
    if (!MainQuadTree)
    {
        LogDump::LogA("quadtrees and renderlists not allocated\n");
        return;
    }

    ClearNodesLists();
    g_GfxInternal->SetRenderBufferIsEmpty(true);
    g_AssetManager->DestroySceneNodesFrameBuffers(0);
    const unsigned int resind = g_AssetManager->FindFirstLoadedAsset(0);

    if (resind)
        for (Asset* a = g_AssetManager->m_ResourcesInstancesList[resind]; a; a = g_AssetManager->GetNextLoadedAsset(a))
            if (a->GetInstancePtr() == ModelAsset::Instance)
                ((ModelAsset*)a)->_856E60();

    _895F50();
}

void Scene::LoadResourceBlockIntoSceneBuffer(const char* assetname, AssetInfo::ActualAssetInfo* assetinfo)
{
    FileBuffer assetfile(assetname, 161, true);

    assetinfo->m_ResourceDataBufferPtr = g_AssetManager->LoadResourceBlock(&assetfile, (int*)&assetinfo->m_ResourceAllocatedAlignedBufferPtr, &assetinfo->m_ResourceDataBufferSize, Asset::BlockTypeNumber::NONE);
    const DWORD64 startTime = __rdtsc();

    g_AssetManager->_878030();
    g_AssetManager->InstantiateAssetsAndClearAssetsList();
    g_AssetManager->MakeSpaceForAssetsList();

    const DWORD64 endTime = __rdtsc();

    LogDump::LogA("Timings: FixupAssetRefsInLoadedAssetBlocks: %f\n", (endTime - startTime) / Timer::ClockGetCycles());

    if (assetinfo->m_ResourceDataBufferPtr)
        LogDump::LogA("read asset block file: %s\n", assetname);
    else
        LogDump::LogA("Asset file could not be loaded: %s\n", assetname);
}

void Scene::CreateSavePoint(unsigned int memcardind, unsigned int slotind, const char* const savedirectory, Node* summarynode, unsigned int savesize)
{
    LogDump::LogA("save point creation pending!\n");

    if (!savesize)
    {
        LogDump::LogA("Trying to create empty savepoint??? Bailing out.\n");
        return;
    }

    m_SaveSlotIndex = slotind;
    m_SaveLoadState = STATE_SAVE;
    m_MemoryCardIndex = memcardind;
    m_SavePointOperationError = STATUS_OK;
    m_SaveDir = savedirectory;
    m_SaveGameSize = savesize;
    m_SaveData = summarynode;
}

void Scene::RestoreSavePoint(unsigned int memcardind, unsigned int slotind, const char* const savedirectory, Node* summarynode, MemoryCards* memcards)
{
    m_SaveLoadState = STATE_LOAD;
    m_MemoryCardIndex = memcardind;
    m_SaveSlotIndex = slotind;
    m_SavePointOperationError = STATUS_OK;
    m_SaveDir = savedirectory;
    m_SaveData = summarynode;
    m_MemoryCards = memcards;
}

void Scene::LoadSavePointSummary(unsigned int memcardind, unsigned int slotind, const char* const savedirectory, Node* summarynode)
{
    m_SaveLoadState = STATE_LOAD_SUMMARY;
    m_MemoryCardIndex = memcardind;
    m_SaveSlotIndex = slotind;
    m_SavePointOperationError = STATUS_OK;
    m_SaveDir = savedirectory;
    m_SaveData = summarynode;

    char slotstr[16] = {};
    sprintf(slotstr, "Slot%02d", m_SaveSlotIndex);
    SavePoint savepoint(MemoryCardInfo[m_MemoryCardIndex], m_SaveDir.m_Str, slotstr, SAVEPOINT_SAVE_SIZE);

    if (savepoint.Open(STATUS_SUCCESS))
    {
        if (!g_SceneSaveLoad->LoadSaveSummary(&savepoint, m_SaveData))
            m_SavePointOperationError = STATUS_CANT_READ_SAVE_DATA;
    }
    else
        m_SavePointOperationError = STATUS_CANT_OPEN_FILE;

    if (m_SavePointOperationError == STATUS_CANT_READ_SAVE_DATA)
    {
        if (!MemoryCardInfo[m_MemoryCardIndex]->m_SaveFolderPath.m_Length)
        {
            LogDump::LogA("Warning: Emulation dir not set. All operations will be ignored.\n");

            m_SavePointOperationError = STATUS_SAVEDIR_NOT_READY;
            m_SaveLoadState = STATE_DONE;
        }

        if (!MemoryCardInfo[m_MemoryCardIndex]->m_Formatted ||
            !FileBuffer::IsDirectoryValid(MemoryCardInfo[m_MemoryCardIndex]->m_SaveFolderPath.m_Str))
        {
            m_SavePointOperationError = STATUS_SAVEDIR_NOT_READY;
            m_SaveLoadState = STATE_DONE;
        }
    }

    m_SaveLoadState = STATE_DONE;
}

void Scene::ProfileMemory(const int)
{
    //  @893460 is a jump thunk into the image's import table; the real body is
    //  not present in any of the available dumps, so it cannot be recovered.
    LogDump::LogA("(memory profiler is not available in this build)\n");
}

void Scene::ClearNodesLists()
{
    UpdateOrBlockingListSize = NodesWithUpdateOrBlockingScripts.size();

    //  Preserve nodes whose script thread is still live. Native
    //  threads survive this clear (registry rebuilt via
    //  CountBlockingScriptNodes @895480 / re-registration); orphaning
    //  them here parks every frame-wait thread forever - observed
    //  with IntroMain's @7235F0, whose frame wait expired the frame
    //  after MoviePlayer::Update cleared the registry at movie start.
    std::vector<Node*> liveThreadNodes;
    for (auto& entry : NodesWithUpdateOrBlockingScripts)
        if (entry.m_Node && entry.m_Node->m_ScriptData && entry.m_Node->m_ScriptData->m_ScriptThread)
            liveThreadNodes.push_back(entry.m_Node);

    for (unsigned int i = 0; i < NodesWithUpdateOrBlockingScripts.size(); ++i)
        if (NodesWithUpdateOrBlockingScripts[i].m_Node)
            NodesWithUpdateOrBlockingScripts[i].m_Node->ClearFromBlockingList();

    NodesWithUpdateOrBlockingScripts.clear();

    for (Node* node : liveThreadNodes)
        node->AddToBlockingList();

    m_NodesWithUpdateOrBlockingScripts = (int)NodesWithUpdateOrBlockingScripts.size();

    for (unsigned int i = 0; i < NodesList.size(); ++i)
        NodesList[i].QDTree->m_Owner->ClearFromSceneList();

    NodesList.clear();
}

//  ---------------------------------------------------------------------
//  Script registry rebuild: @895480 -> @894160
//  ---------------------------------------------------------------------
//  The native frame tick (@896180) only services script threads through
//  the registry array @A11CC0 when the scene's entry count @+0x10C is
//  non-zero, and that count is written by @895480 alone. @895480 runs two
//  passes of @894160 (pass 0, count, pass 1) over the scene tree; every
//  eligible node is inserted into the registry and gets its flag word
//  (bits 16..26) rewritten. The port used to leave this empty, so a scene
//  loaded with pre-registered nodes kept @+0x10C == 0 and the tick never
//  ran a single thread -- the "scripts never fire" symptom.

//  Purpose: report whether `wanted` appears in `type`'s inheritance chain
//  (native walks the EntityType::Parent link at +0x24). The registry pass
//  uses it to recognise scene roots (@0x8941B8, which skip the per-frame
//  update probe) and to classify the node against the serviced classes
//  (@0x894248..@0x894360).
static bool TypeChainMatches(const EntityType* type, const EntityType* wanted)
{
    if (!wanted)
        return false;

    for (; type; type = type->Parent)
        if (type == wanted)
            return true;

    return false;
}

//  Purpose: the node classes whose script threads the frame tick services.
//  Native tests Model and Folder with its own chain walks (@0x894248,
//  @0x894265) and the other eleven through EntityType::IsParentOf
//  (@0x89427F..@0x894360); a node outside the list loses its script slots
//  and is only serviced through the two "needs servicing" signals.
static bool IsRegistryNodeType(const Node* node)
{
    if (!node->m_ScriptEntity)
        return false;

    EntityType* const types[] =
    {
        tModel, tFolder, tScene, tCharacter, tGroup, tCamera, tSprite,
        tShadow, tBone, tSoundEmitter, tMotionLayer, tCollisionSphere,
        tNodeSpatial
    };

    for (EntityType* const type : types)
        if (TypeChainMatches(node->m_ScriptEntity, type))
            return true;

    return false;
}

//  Purpose: return the node's registry entry, inserting one when the node
//  is not registered yet (native @894487/@8945BC calls @88F640, which
//  grows @A11CC0 and stores the node pointer plus the low id word). The
//  port's Node::AddToBlockingList does the same insert eagerly, so this
//  normally just returns the existing entry.
static Node::NodeInfo& RegistryEntryFor(Node* node)
{
    if (node->m_GlobalIdInBlockigList < 0)
    {
        Node::NodeInfo info = {};
        info.m_Node = node;
        //  @88F640: low word = node flags bits 0..11 | node flag bit 16.
        info.m_Flags.m_Id = (short)((node->m_Flags.m_Flags & 0xFFF) |
                                    ((node->m_Flags.m_Flags >> 16) & 1));
        node->m_GlobalIdInBlockigList = (int)Node::NodesWithUpdateOrBlockingScripts.size();
        Node::NodesWithUpdateOrBlockingScripts.push_back(info);
    }

    return Node::NodesWithUpdateOrBlockingScripts[node->m_GlobalIdInBlockigList];
}

//  Port-only counters (read by ScriptCensusTick, TOD_SCRIPT_CENSUS).
static unsigned int g_RegistryRebuilt = 0;
static unsigned int g_RegistryInstantiated = 0;
static unsigned int g_RegistryEveryFrame = 0;
static unsigned int g_RegistryBlockingScript = 0;
static unsigned int g_RegistryNear = 0;

//  Purpose: one node's share of the registry rebuild. Children are walked
//  first (post-order, @0x89416E..@0x894186); the node itself then
//    - acknowledges a TryInstantiate request (@0x89418F),
//    - bails out when node flag bit 29 opts it out (@0x8941A9),
//    - probes the per-frame-update convention by calling the virtual
//      _88C300 (vtable +0x1C) and reading the scene-global it may set
//      (@0x894188/@0x8941D6) -- this becomes entry bit 16, the
//      "call node->Update() every frame" gate,
//    - classifies the node's baked script (@0x8941E7): bit 18 = the type
//      carries a script, bit 17 = that script opted into the blocking
//      (priority) path through its ctor's second bool (@0x5C bit 1),
//    - writes bits 16..26 of the registry entry (@0x8945A4..@0x894615).
//  `pass` mirrors the native argument: pass 0 takes the nodes that asked
//  for per-frame servicing, pass 1 the remaining tree nodes.
static void RebuildRegistryNode(Node* node, const int pass)
{
    for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
        RebuildRegistryNode(child, pass);

    if (node->m_Id.HasPosition)
    {
        node->Instantiate();
        node->_88C2F0();
        ++g_RegistryInstantiated;
    }

    if (node->m_Flags._29)
        return;

    //  @8941B8: scene roots keep the previous "every frame" verdict, every
    //  other node re-probes it through its _88C300 override.
    bool everyFrame = false;
    if (!TypeChainMatches(node->m_ScriptEntity, tScene))
    {
        Scene::_A3D890 = false;
        node->_88C300();
        everyFrame = !Scene::_A3D890;
    }

    const EntityType* const type = node->m_ScriptEntity;
    const Scriptbaked* const script = type ? type->Script : nullptr;
    bool hasScript = false;
    bool blockingScript = false;
    if (script)
    {
        hasScript = true;
        //  Native @0x5C bit 1: Scriptbaked's ctor stores its two bool
        //  arguments in bits 0/1 of the flags word (@48A5D7..@48A5E7).
        blockingScript = script->IsBlockingScript();
    }
    else if (type)
    {
        //  @86A150: a type without a baked script cannot be attached to,
        //  so every script parameter slot is marked used.
        for (int i = 0; i < (int)sizeof(node->m_ScriptSlots); ++i)
            node->m_ScriptSlots[i] = (char)0xFF;
    }

    const bool hasQuadTree = node->m_QuadTree != nullptr;

    //  @89436B..@89439B: membership of the serviced classes.
    const bool registryType = IsRegistryNodeType(node);

    //  @894549: pass 0 only takes the nodes that asked for per-frame
    //  servicing; pass 1 takes the rest of the tree (excluding those two,
    //  which pass 0 already handled).
    const bool eligible = (pass == 0)
        ? (everyFrame || blockingScript)
        : (!everyFrame && !blockingScript &&
           (registryType || hasQuadTree || hasScript));
    if (!eligible)
        return;

    Node::NodeInfo& entry = RegistryEntryFor(node);
    uint32_t raw = *reinterpret_cast<uint32_t*>(&entry.m_Flags);

    //  @8945C5..@894615: bits 16..21 = every-frame | blocking | hasScript |
    //  serviced class | has quad tree | constant 1 (bit 21 doubles as the
    //  thread-priority gate in the tick).
    raw &= ~0x003F0000u;
    raw |= ((uint32_t)everyFrame << 16) |
           ((uint32_t)blockingScript << 17) |
           ((uint32_t)hasScript << 18) |
           ((uint32_t)registryType << 19) |
           ((uint32_t)hasQuadTree << 20) |
           0x00200000u;

    //  @894613..@89466F: nodes with an aux quad tree bypass the 16-frame
    //  round-robin slice while their bounds radius stays within 30 units
    //  (bit 24); the mask also drops the two bits the native code clears.
    raw &= ~0x01C00000u;
    if (hasQuadTree)
    {
        const AuxQuadTree* const qdtree = node->m_QuadTree;
        if (qdtree->m_Bounds.a <= 30.0f)
            raw |= 0x01000000u;
    }

    //  @894672..@89469A: bits 22..23 = the thread's priority class, which
    //  the tick compares against its per-category cursor.
    const ScriptThread* const thread =
        node->m_ScriptData ? node->m_ScriptData->m_ScriptThread : nullptr;
    if (thread)
    {
        raw &= ~0x00C00000u;
        raw |= (uint32_t)(thread->PriorityClass() & 3) << 22;
    }

    *reinterpret_cast<uint32_t*>(&entry.m_Flags) = raw;

    if (everyFrame)
        ++g_RegistryEveryFrame;
    if (blockingScript)
        ++g_RegistryBlockingScript;
    if (raw & 0x01000000u)
        ++g_RegistryNear;
}

void Scene::CountBlockingScriptNodes()
{
    //  @895480: pass 0 rewrites the flags of the nodes that asked for
    //  per-frame servicing and registers them, the registry size is
    //  published as the scene's entry count (@+0x10C, read from @A11CC4),
    //  then pass 1 services the rest of the tree.
    ++g_RegistryRebuilt;

    RebuildRegistryNode(this, 0);
    m_NodesWithUpdateOrBlockingScripts = (int)Node::NodesWithUpdateOrBlockingScripts.size();
    RebuildRegistryNode(this, 1);

    //  Native tail: log "Nodes with update or blocking scripts: %d" with the
    //  published count and the registry vector size (@0x9CE6AC).
    LogDump::LogA((char*)"Nodes with update or blocking scripts: %d/%d\n",
                  m_NodesWithUpdateOrBlockingScripts,
                  (int)Node::NodesWithUpdateOrBlockingScripts.size());
}

void Scene::_895F50()
{
    //  @895F50: release the quad tree infrastructure owned by the scene.

    //  @8A24C0 (called on m_QuadTree and on every child's quad tree via
    //  @892E10) unlinks the aux-trail from the spatial tree and clears the
    //  "linked" bit. The port previously called _8A3320() (a refresh) here,
    //  which left stale field_10 cell indices pointing into the deleted
    //  pool; the next CreateQuadTrees then read a cyclic parent chain.
    struct ReleaseQuadTrees
    {
        static void UnlinkTree(::AuxQuadTree* tree, std::unordered_set<::AuxQuadTree*>& seenQuad)
        {
            for (::AuxQuadTree* t = tree; t; t = t->m_NextSibling)
            {
                if (!seenQuad.insert(t).second)
                    continue;
                t->UnlinkSpatialTree();
                UnlinkTree(t->m_FirstSibling, seenQuad);
            }
        }

        static void Run(Node* node, std::unordered_set<Node*>& seenNode,
                         std::unordered_set<::AuxQuadTree*>& seenQuad)
        {
            for (; node; node = node->m_NextSibling)
            {
                if (!seenNode.insert(node).second)
                    continue;
                if (node->m_QuadTree)
                    UnlinkTree(node->m_QuadTree, seenQuad);
                Run(node->m_FirstChild, seenNode, seenQuad);
            }
        }
    };

    std::unordered_set<Node*> seenNodes;
    std::unordered_set<::AuxQuadTree*> seenQuads;
    seenNodes.insert(this);
    if (m_QuadTree)
        ReleaseQuadTrees::UnlinkTree(m_QuadTree, seenQuads);
    for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
        ReleaseQuadTrees::Run(child, seenNodes, seenQuads);

    //  The reference chooses between aligned/unaligned deallocation based on
    //  runtime flags; the port always allocates the pools with new[].
    //
    //  Ownership note: both pools are process-wide statics (Scene.h) while
    //  every Scene instance reaches this release from its own destructor or
    //  unload path, so a second scene used to free the pool the first still
    //  needed -- later node work (SetParent -> AuxQuadTree::_8A3320 ->
    //  InsertEntryChecked -> GetCellCenter) then indexed a block that had been
    //  handed to other allocations (observed heap-buffer-overflow during
    //  Scene::Destroy). Only the scene that created the current trees frees
    //  them; any other scene leaves the pool for the next CreateQuadTrees.
    if (MainQuadTree)
    {
        QuadTree::TreesCreated--;
        delete MainQuadTree;
        MainQuadTree = nullptr;
    }

    if (AuxQuadTree)
    {
        QuadTree::TreesCreated--;
        delete AuxQuadTree;
        AuxQuadTree = nullptr;
    }

    if (g_QuadTreePoolOwner == this || g_QuadTreePoolOwner == nullptr)
    {
        delete[] AuxQuadTreeNodes;
        AuxQuadTreeNodes = nullptr;

        delete[] MainQuadTreeNodes;
        MainQuadTreeNodes = nullptr;

        //  @A11064 (a QuadTree pool cursor) has no port equivalent.
        _A120E8 = -1;
        QuadTreeNodesAllocated = 0;
        g_QuadTreePoolOwner = nullptr;
    }
    m_QuadTreesAllocated = false;
}

Folder_* Scene::GetLoadedBlockByIndex(const unsigned int index) const
{
    //  Port-side bounds guard: native trusts the caller's slot
    //  index; loader states running ahead of their VM setups in
    //  the port can pass garbage indices (observed SIGSEGV at
    //  GetLoadedBlock from the menu-confirm loader path).
    if (index >= 8)
        return nullptr;
    return (Folder_*)m_LoadedBlocks[index];
}

void Scene::LoadSceneSession(void) const
{
    if (!GetFragment() ||
        m_PlayMode != MODE_STOP ||
        g_AssetManager->m_LoadBlocks)
        return;

    String fragmentpath, fragmentname, sessionpath;
    FileBuffer::ExtractFileDir(fragmentpath, GetFragment());
    FileBuffer::ExtractFileName(fragmentname, GetFragment());
    fragmentpath.Replace('/', '_');
    fragmentpath.Append(fragmentname.m_Str);
    fragmentpath.Append(".editorsession");
    sessionpath = "/data/sessions/";
    sessionpath.Append(fragmentpath.m_Str);

    if (!FileBuffer::FindFileEverywhere(sessionpath.m_Str, 0))
        return;

    /*
    *   Editor Session file format:
    *   (this is my best guess)
    *
    *   1:  version
    *   2:  <should this be loaded?> <folder's unique id> <fragment's unique id> <unused> <unused>
    *   3:  repeat line above as many times as needed
    */

    FileBuffer f(sessionpath.m_Str, 1, true);
    unsigned int fileversion = 0;
    f._scanf(&f, "%d\n", &fileversion);

    if (fileversion != EDITOR_SESSION_FILE_VERSION)
        return;

    bool shouldload = false;
    unsigned int folduniqid, fragmentuniqid;
    unsigned char dummy = 0;
    Folder_* folder = nullptr;

    while (f._scanf(&f, "%d %d %d %d %d\n", &shouldload, &folduniqid, &fragmentuniqid, &dummy, &dummy) == 5)
    {
        if (!folduniqid)
            continue;

        folder = nullptr;
        Folder_* foundfolderentity = (Folder_*)g_AssetManager->FindFirstEntity();

        if (!foundfolderentity)
            continue;

        do
        {
            EntityType* folderscript = foundfolderentity->m_ScriptEntity;
            if (folderscript)
            {
                bool noparent = false;
                while (tFolder != folderscript)
                {
                    folderscript = folderscript->Parent;
                    if (!folderscript)
                    {
                        noparent = true;
                        break;
                    }
                }

                if (noparent)
                {
                    foundfolderentity = (Folder_*)g_AssetManager->FindNextEntity(foundfolderentity);
                    continue;
                }

                Fragment* frgm = foundfolderentity->m_Fragment;
                const unsigned int frgmid = frgm ? frgm->m_UniqueId.m_Id.m_Id1 : 0;

                if (frgmid == folduniqid)
                {
                    const unsigned int foldid = frgm ? frgm->m_UniqueId.m_Id.m_Id2 : 0;
                    if (foldid == fragmentuniqid)
                        folder = foundfolderentity;
                }
            }

            foundfolderentity = (Folder_*)g_AssetManager->FindNextEntity(foundfolderentity);
        } while (foundfolderentity);

        if (folder)
        {
            folder->m_BlockId |= 0x20000000;
            if (shouldload)
                SceneInstance->LoadMap(folder->GetBlockId() - 1, folder);
        }
    }
}

void Scene::InstantiateAssetsToLists()
{
    m_QuadTreesList.clear();
    m_ParticleSystemsList.clear();
    CharactersList.clear();
    ModelsList.clear();
    TimePassed = 0.f;

    for (Node* node = (Node*)g_AssetManager->FindFirstEntity(); node; node = (Node*)g_AssetManager->FindNextEntity(node))
    {
        EntityType* scriptEntity = node->m_ScriptEntity;
        if (!scriptEntity)
            continue;

        while (tNode != scriptEntity)
        {
            scriptEntity = scriptEntity->Parent;
            if (!scriptEntity)
                break;
        }

        if (!scriptEntity)
            continue;

        if (m_PlayMode != MODE_STOP)
        {
            scriptEntity = node->m_ScriptEntity;
            if (scriptEntity)
            {
                while (tCharacter != scriptEntity)
                {
                    scriptEntity = scriptEntity->Parent;
                    if (!scriptEntity)
                        break;
                }

                if (scriptEntity)
                    CharactersList.push_back((Character*)node);
            }

            scriptEntity = node->m_ScriptEntity;
            if (scriptEntity)
            {
                while (tModel != scriptEntity)
                {
                    scriptEntity = scriptEntity->Parent;
                    if (!scriptEntity)
                        break;
                }

                if (scriptEntity)
                {
                    ((Model*)node)->m_AlphaFlags.m_FlagBits.GlobalId = ModelsList.size();
                    ModelsList.push_back((Model*)node);
                }
            }
        }

        if (node->m_QuadTree)
        {
            node->m_QuadTree->field_4D &= ~0x20;
            if (node->m_QuadTree->m_UserType < 0)
                node->m_QuadTree->Refresh();
        }

        scriptEntity = node->m_ScriptEntity;
        if (scriptEntity)
        {
            while (tSoundEmitter != scriptEntity)
            {
                scriptEntity = scriptEntity->Parent;
                if (!scriptEntity)
                    break;
            }

            if (scriptEntity)
                SoundEmittersList.push_back((SoundEmitter*)node);
        }
    }

    for (uint32_t i = 0; i < CollisionProbe::ProbesList.size(); ++i)
    {
        CollisionProbe* probe = CollisionProbe::ProbesList[i];
        probe->m_Updated = false;
        probe->m_HintNode = nullptr;
        probe->m_RealNode = nullptr;
        probe->m_ClosestNode = nullptr;
        probe->m_ClosestCollisionVolume = NULL;

        probe->ClearCache_Impl();
    }

    for (uint32_t i = 0; i < m_ParticleSystemsList.size(); ++i)
        m_ParticleSystemsList[i] |= 1;
}

void Scene::AddNodeToRenderLists(class AuxQuadTree* tree)
{
    //  @896A60: register an aux quad tree in the render lists.  The argument
    //  is the AuxQuadTree itself (its first word is the owner Node).  When
    //  the owner is a particle system the owner is tagged with bit0 (used),
    //  plus bit1 when the owner's flag bit1 is set, appended to the particle
    //  list and its index stored back; every other owner contributes the aux
    //  quad tree to the quad-tree list.
    if (!tree)
        return; //  Port guard: native dereferences the argument.

    Node* const node = tree->m_Owner;
    if (EntityType::IsParentOf(tParticleSystem, node))
    {
        int entry = (int)(intptr_t)node | 1;

        if (node->m_Flags.m_Flags & 2)
            entry |= 2;

        m_ParticleSystemsList.push_back(entry);
        ((ParticleSystem*)node)->m_IndexInSceneList = (int)m_ParticleSystemsList.size() - 1;
        return;
    }

    m_QuadTreesList.push_back(tree);
}

void Scene::RemoveNodeFromRenderLists(class AuxQuadTree* tree)
{
    //  @895980: inverse of AddNodeToRenderLists.  A particle-system owner is
    //  searched in the particle list (entries masked with ~3), erased, its
    //  stored index cleared to -1 and every entry after it reindexed; any
    //  other owner's aux quad tree is erased from the quad-tree list
    //  (untagged compare).
    if (!tree)
        return; //  Port guard: native dereferences the argument.

    Node* const node = tree->m_Owner;

    if (EntityType::IsParentOf(tParticleSystem, node))
    {
        for (size_t i = 0; i < m_ParticleSystemsList.size(); ++i)
        {
            Node* const entry = (Node*)(uintptr_t)((uint32_t)m_ParticleSystemsList[i] & ~3u);
            if (entry != node)
                continue;

            m_ParticleSystemsList.erase(m_ParticleSystemsList.begin() + i);
            ((ParticleSystem*)entry)->m_IndexInSceneList = -1;

            for (size_t j = i; j < m_ParticleSystemsList.size(); ++j)
            {
                Node* const remaining = (Node*)(uintptr_t)((uint32_t)m_ParticleSystemsList[j] & ~3u);
                ((ParticleSystem*)remaining)->m_IndexInSceneList = (int)j;
            }
            return;
        }
        return;
    }

    for (size_t i = 0; i < m_QuadTreesList.size(); ++i)
    {
        if (m_QuadTreesList[i] == tree)
        {
            m_QuadTreesList.erase(m_QuadTreesList.begin() + i);
            return;
        }
    }
}

void Scene::AddCollisionList(CollisionInfo* list)
{
    m_CollisionListList.push_back(list);
    list->SetListGlobalIndex(m_CollisionListList.size());
}

void Scene::RemoveCollisionList(CollisionInfo* list)
{
    if (!m_CollisionListList.size())
        return;

    unsigned int i = 0;
    for (; i < m_CollisionListList.size(); ++i)
        if (m_CollisionListList[i] == list)
            break;
        else
            if (i == m_CollisionListList.size())
                return;

    list->SetListGlobalIndex(-1);
    m_CollisionListList.erase(m_CollisionListList.begin() + i, m_CollisionListList.begin() + i + 1);

    for (; i < m_CollisionListList.size(); ++i)
        m_CollisionListList[i]->SetListGlobalIndex(i);
}

void Scene::LoadMap(const unsigned int blockind, Node* foldernode)
{
    //  @8932A0. Keeps the per-block loaded-folder slots consistent: a folder is
    //  only accepted when the block it belongs to does not conflict with the
    //  already loaded one, otherwise the other slot is recursively cleared.
    m_LoadedBlocks[blockind] = foldernode;
    field_1D0[blockind] = 1;

    if (foldernode)
    {
        if (blockind != 1)
            return;

        Folder_* const folder = (Folder_*)foldernode;
        if (m_LoadedBlocks[0] == folder->_87E640())
            return;

        LoadMap(0, folder->_87E640());

        const char* const folderName = folder->m_Name ? folder->m_Name : "";
        Folder_* const loadedBlock = (Folder_*)m_LoadedBlocks[0];
        const char* const loadedName = loadedBlock && loadedBlock->m_Name ? loadedBlock->m_Name : "";
        LogDump::LogA("LoadMap: block %s is loaded while %s is requested\n", loadedName, folderName);
        return;
    }

    if (blockind != 0)
        return;

    Folder_* const loadedBlock = (Folder_*)m_LoadedBlocks[1];
    if (!loadedBlock)
        return;

    if (loadedBlock->_87E640() == (Node*)this)
        return;

    LoadMap(1, nullptr);

    //  The reference logs the (null) requested folder through its default
    //  name string here.
    LogDump::LogA("LoadMap: block %s is unloaded\n", "none");
}

float Scene::GetTimeMultiplier() const
{
    return m_TimeMultiplier;
}

void Scene::SetTimeMultiplier(const float multiplier)
{
    StoreProperty(10, &m_TimeMultiplier, tNUMBER);
    m_TimeMultiplier = multiplier;
}

float Scene::GetRewindTimeMultiplier() const
{
    return m_RewindTimeMultiplier;
}

void Scene::SetRewindTimeMultiplier(const float mult)
{
    m_RewindTimeMultiplier = mult;
}

char Scene::GetInitMode() const
{
    return m_InitMode;
}

void Scene::SetInitMode(const char initmode)
{
    m_InitMode = initmode;
}

float Scene::GetWindSize() const
{
    if (!m_RewindBuffer1 || !m_RewindBuffer2)
        return 0.f;

    int windsize1 = m_RewindBuffer1->List_1.size() ? m_RewindBuffer1->List_1.end()->GameTimeMs : NULL;
    int windsize2 = m_RewindBuffer2->List_1.size() ? m_RewindBuffer2->List_1.end()->GameTimeMs : NULL;

    if (!windsize1 || !windsize2)
        return 0.f;

    if (windsize1 > windsize2)
        windsize2 = windsize1;

    return (GameTimeMs - windsize2) * 0.001f;
}

void Scene::_894810(const int index, const bool enabled)
{
    //  Port-side bounds guard: native trusts the collision index;
    //  during teardown the list is already drained (observed
    //  SIGSEGV via AuxQuadTree::_8A3320 in Scene::Destroy).
    if (index == -1 || index < 0 || index >= (int)m_CollisionListList.size() ||
        !m_CollisionListList[index])
        return;

    //  NOTE: wtf?
    if (enabled)
        *(int*)&(m_CollisionListList[index]->m_Owner) |= 1;
    else
        *(int*)&(m_CollisionListList[index]->m_Owner) &= ~1;
}

const int Scene::GetPlaymode() const
{
    return m_PlayMode;
}

const float Scene::GetRewindResumeTime() const
{
    return (float)(m_RewindResumeTimeMs * 0.001f);
}

const int Scene::GetRewindResumeTimeMs() const
{
    return m_RewindResumeTimeMs;
}

void Scene::SetWindMode(const int* args)
{
    field_1A8 = *args != false;
    m_WindMode = *args == false;
}

void Scene::SetWindPause(const int* args)
{
    field_1AA = *args != false;
    m_WindPause = *args == false;
}

void Scene::SetPauseMode(const int* args)
{
    //  Port-only trace (TOD_SCRIPT_CENSUS): a scene left in MODE_PAUSED freezes
    //  TimePassed, which stops the whole per-frame script pump, so record who
    //  flips the mode and from where. Read-only.
    const bool trace = std::getenv("TOD_SCRIPT_CENSUS") != nullptr;
    const int before = (int)m_PlayMode;
    if (*args)
    {
        m_PlayMode = MODE_PAUSED;
    }
    else
    {
        if (m_PlayMode == MODE_PAUSED)
            m_PlayMode = MODE_INGAME;
    }
    if (trace)
    {
        Node* const cur = ScriptThread::CurrentScriptNode;
        LogDump::LogA((char*)"SCRIPTCENSUSPAUSE setpausemode(%d) mode %d -> %d this=%p "
                      "instance=%p scriptNode=%p(%s,%s) cmd=%d\n",
                      *args, before, (int)m_PlayMode, (void*)this, (void*)SceneInstance,
                      (void*)cur,
                      (cur && cur->m_Name) ? cur->m_Name : "",
                      (cur && cur->m_ScriptEntity && cur->m_ScriptEntity->TypeName.m_Str)
                          ? cur->m_ScriptEntity->TypeName.m_Str : "",
                      (int)GetCommand("setpausemode(truth)", true));
        if (ScriptThread::CurrentThread > 0 && ScriptThread::CurrentThread <= 100)
        {
            if (ScriptThread* const th = ScriptThread::Threads[ScriptThread::CurrentThread - 1])
                th->TraceCallStackOffsets((const void*)&ScriptThread::ResetCallStack, 12);
        }
        LogDump::LogA((char*)"SCRIPTCENSUSPAUSEOFF offset=%d\n",
                      (int)((const char*)&m_PlayMode - (const char*)this));
        //  Parent chain of the pausing script's node: the resume can only come
        //  from a script that the realtime folder walk (@892B10 -> @88E1E0)
        //  still reaches while TimePassed is frozen. Printing the chain shows
        //  whether the sender lives under a realtime child (MainCtrl,
        //  MasterControl, Cutscenes, HUD, ...) or under the ordinary scene
        //  tree, where the paused pump can never service it again. Read-only.
        {
            char chain[512];
            int length = 0;
            const Node* walk = cur;
            for (int depth = 0; walk && depth < 10 && length < (int)sizeof(chain) - 32; ++depth)
            {
                length += snprintf(chain + length, sizeof(chain) - (size_t)length, "%s%s",
                                   depth ? " <- " : "",
                                   walk->m_Name ? walk->m_Name : "?");
                walk = walk->GetParent();
            }
            LogDump::LogA((char*)"SCRIPTCENSUSPAUSECHAIN %s\n", length ? chain : "(none)");
        }
    }
}

void Scene::FlushRewind(const int* args)
{
    m_FlushRewindRequested = true;
}

void Scene::ResetGame(const int* args)
{
    Node* blocks[6] = {};
    g_SceneSaveLoad->ResetGame(blocks);
}

void Scene::GetLoadedBlock(int* args)
{
    //  Script entry @89A4F0: args[1] is the block slot index.
    //  Port-side bounds guard (see GetLoadedBlockByIndex): an
    //  out-of-range index reads back as no block loaded.
    *args = (args[1] >= 0 && args[1] < 8) ? (int)m_LoadedBlocks[args[1]] : 0;
}

void Scene::SetLoadedBlock(int* args)
{
    LoadMap(args[0], (Node*)args[1]);
}

void Scene::UpdateLoadedBlocks(int* args)
{
    UpdateLoadedBlocks_Impl(1, (Node*)args[0]);
}

void Scene::UpdateLoadedBlocks_Impl(const int dummy, Node* callbackEntity)
{
    g_StreamedSoundBuffers->WaitForSoftPause();

    //  @8986E0 is a SecuROM dispatcher thunk (push ebp; mov esp,ebp; and
    //  ~7,esp; jmp *0x12AE7BC; the slot's static target is .securom
    //  0x12F7FD0), so the real body is not present in plaintext in the
    //  unpacked dump. The fragment at @898700 that follows the thunk
    //  cluster is not this function's body: it has no direct xrefs, never
    //  touches m_LoadedBlocks (+0x1B0) and never calls LoadAssetBlock
    //  (@87E8D0) or LoadFragment (@87EDB0) -- it is script-current-node
    //  dispatch machinery and is not used here.
    //
    //  What is plaintext-recoverable is the selection contract, from
    //  LoadMap @8932A0 and the direct callers (@874DBE/@874ECA
    //  SceneSaveLoad::ResetGame, @89A819 the updateloadedblocks script
    //  wrapper): LoadMap records the desired folder per block slot in
    //  m_LoadedBlocks[] (slot = BlockId-1: Map 1->0, Submap 2->1,
    //  Mission 3->2, Cutscene 4->3, PlayerData 5->4). Scripts record via
    //  SetLoadedBlock, the editor session via LoadSceneSession, and
    //  save/load via ResetGame. This function loads each recorded folder
    //  that does not have its block data yet, so a script-recorded Mission
    //  folder loads exactly like Map/Submap folders. Deferred (in the
    //  thunked body, not invented here): unloading of slots whose desired
    //  folder was cleared (UnloadLoadedFolders @8953E0, also a SecuROM
    //  thunk; ResetGame triggers prepare_block_unload scripts itself
    //  before the unload-phase call) and any callbackEntity script
    //  notification.
    //
    //  Gate: the native load-blocks condition is
    //  AssetManager::m_LoadBlocks (Script::LoadBlocks, config
    //  "loadblocks"; KapowEngineClass.cpp:180), which natively gates
    //  LoadAssetBlock (@87EA21: !m_LoadBlocks || MODE_STOP), _878030 and
    //  MakeSpaceForAssetsList. LoadFragment (@87EDB0) has no native gate,
    //  so this m_LoadBlocks check is what keeps fragment loads off when
    //  blocks are disabled -- the same condition Scene::Load/Reset/
    //  Destroy already use. The former TOD_LOAD_BLOCKS env gate, the
    //  load-once flag and the editor-default MAINMAP_/SUBMAP01_ folder
    //  scan were port inventions with no native equivalent (native editor
    //  selection is LoadSceneSession -> LoadMap recording) and are gone.
    if (!g_AssetManager || !g_AssetManager->m_LoadBlocks)
        return;

    for (int index = 0; index < 8; ++index)
    {
        Folder_* folder = static_cast<Folder_*>(m_LoadedBlocks[index]);
        if (!folder)
            continue;

        //  Already-loaded guard (retained from the former Linux bootstrap):
        //  a folder whose shared block data is present must not be loaded
        //  again on repeated calls (Start + script command + Reset).
        if (folder->m_AssetBlockInfo &&
            folder->m_AssetBlockInfo->m_AssetInfo_Shared.m_ResourceDataBufferSize != 0)
            continue;

        LogDump::LogA("BLOCK LOAD: (%d) %s\n", folder->GetBlockId(),
                      folder->m_Name ? folder->m_Name : "<unnamed>");
        folder->LoadAssetBlock();
        g_AssetManager->_878030();
        folder->LoadFragment();
        g_AssetManager->MakeSpaceForAssetsList();
    }

    g_AssetManager->_878030();
    g_AssetManager->InstantiateAssetsAndClearAssetsList();
    g_AssetManager->MakeSpaceForAssetsList();
    _896BA0();
    InstantiateAssetsToLists();

    (void)dummy;
    (void)callbackEntity;
}

void Scene::BuildFastFindNodeVector(int* args)
{
    g_AssetManager->BuildFastFindNodeVector();
}

void Scene::DeleteFastFindNodeVector(int* args)
{
    g_AssetManager->DeleteFastFindNodeVector();
}

void Scene::UnloadLoadedFolders()
{
    //  @8953E0 is a jump thunk into the image's import table; the real body is
    //  not present in any of the available dumps, so it cannot be recovered.
    //  Block unloading itself is implemented by Folder_::UnloadBlocks().
}

void Scene::Reset()
{
    if (m_PlayMode == MODE_STOP)
        return;

    if (IsRewindBufferInUse)
        ResetRewindBuffer(true);

    g_SceneSaveLoad->ResetSavedPlayMode();
    const int playmodeStopCommand = GetCommandByName("playmode_stop");
    if (playmodeStopCommand >= 0)
        TriggerScriptForAllChildren(playmodeStopCommand, this, nullptr);

    if (g_AssetManager->m_LoadBlocks)
        UnloadLoadedFolders();

    g_AssetManager->m_BlocksUnloaded = true;
    DestroyAllChildren();
    g_AssetManager->m_BlocksUnloaded = false;

    m_LoadedBlocks[0] = nullptr;
    m_LoadedBlocks[1] = nullptr;
    m_LoadedBlocks[2] = nullptr;
    m_LoadedBlocks[3] = nullptr;
    m_LoadedBlocks[4] = nullptr;
    m_LoadedBlocks[5] = nullptr;
    m_LoadedBlocks[6] = nullptr;
    m_LoadedBlocks[7] = nullptr;

    ClearNodesLists();
    InstantiateAssetsToLists();
    ScriptThread::ResetCallStack();
    m_SharedProbe->Reset_Impl();
    //  Same owner-id encoding as Fragment::ApplyFragment (@87F190): raw
    //  EntityId word >> 8 (20-bit Id + BlockId in bits 20..22; see Fragment.cpp).
    const uint32_t sceneOwnerIdShifted = *reinterpret_cast<const uint32_t*>(&m_Id) >> 8;
    m_Fragment->m_FragmentRes.GetAsset<FragmentAsset>()->ApplyFragmentResource((int32_t)sceneOwnerIdShifted, true);
    g_AssetManager->_8794B0(0);
    Scriptbaked::AssignCommonNodes();
    NextUpdateTime = 0;
    GameTimeMs = 0;
    InstantiateAllChildren();
    UpdateLoadedBlocks_Impl(1, nullptr);
    EnumSceneCamerasAndUpdate();
    TotalFrames = 0;
    NewFrameNumber = 0;
}

void Scene::SyncEditorCamera(const bool kdtreealloc, const int gamepadindex)
{
    m_QuadTreesAllocated = kdtreealloc;
    if (!kdtreealloc)
    {
        Control::ControllersUsedByEditor[0] = false;
        Control::ControllersUsedByEditor[1] = false;

        StoreGameCamera();
        return;
    }

    if (m_GameCamera && m_EditorCamera && m_PlayMode != MODE_STOP)
    {
        Vector4f cameraPos;
        Orientation cameraOrient;
        m_GameCamera->GetWorldPos(cameraPos);
        m_EditorCamera->SetPos(cameraPos);

        m_GameCamera->GetOrient(cameraOrient);
        m_EditorCamera->SetOrient(cameraOrient);
        m_EditorCamera->StoreProperty(11, &m_EditorCamera->m_Fov, tNUMBER);
        m_EditorCamera->m_Fov = m_GameCamera->m_Fov;

        if (EntityType::IsParentOf(tEditorCamera, m_EditorCamera))
            m_EditorCamera->m_GamepadIndex = gamepadindex;
    }

    if (gamepadindex >= 0)
    {
        Control::ControllersUsedByEditor[gamepadindex] = true;
        StoreGameCamera();
    }
    else
    {
        Control::ControllersUsedByEditor[0] = false;
        Control::ControllersUsedByEditor[1] = false;

        StoreGameCamera();
    }
}

void Scene::AnnotateSphere_Impl(const Vector4f& pos, const int a2, const int a3, const int a4) const
{
}

void Scene::AnnotateLine_Impl(const Vector4f& lineStart, const Vector4f& lineEnd, const int a3, const int a4) const
{
}

void Scene::AnnotatePoint_Impl(const Vector4f& point, const int a2, const int a3) const
{
}

void Scene::SetParticleSystemUsed(const int particleSystemIndex, const bool used)
{
    //  Q513: each entry of m_ParticleSystemsList is a TAGGED POINTER to the
    //  ParticleSystem (bit0 = used/active, bit1 = alternate path), not a
    //  boolean. Scene::AddNodeToRenderLists stores `entity | 1`, and the
    //  particle loop recovers the object with `entry & ~3`. The old
    //  assignment overwrote the stored pointer with 0/1; flip only bit0.
    if (particleSystemIndex == -1)
        return;

    if (used)
        m_ParticleSystemsList[particleSystemIndex] |= 1;
    else
        m_ParticleSystemsList[particleSystemIndex] &= ~1;
}

void Scene::CreateQuadTrees()
{
    AllocateMainQuadTreeNodes(10000,    RENDERLIST);
    AllocateAuxQuadTreeNodes(12200,     RENDERLIST);

    MainQuadTree    = new QuadTree(0x4000, 4);
    AuxQuadTree     = new QuadTree(0x4000, 8);
    //  This scene now owns the process-wide pool/tree pair (see _895F50).
    g_QuadTreePoolOwner = this;

    if (m_QuadTree)
        m_QuadTree->Refresh();

    for (Node* node = m_FirstChild; node; node = node->m_NextSibling)
        RefreshChildrenQuadTrees(node);

    //  NOTE: m_QuadTreesAllocated (+0x68) is written only by
    //  SyncEditorCamera (@89378D stores its bool arg there) in the
    //  native binary; quad-tree creation does not set it. The
    //  previous `= true` here made StoreGameCamera (@893480) pick
    //  the editor camera during gameplay (native picks it only
    //  when the flag is set, i.e. editor-synced sessions; the
    //  shipping game leaves it clear and uses the game camera).
}

//  Scene-init broadcast walk (native helpers @721DE0/@721E40/
//  @721EA0 in IntroMain's init, twins @745A30/@745A90 in load_ctrl):
//  depth-first (node, then children, then siblings) sending one
//  TriggerGlobalScript method (null args) to every node. The native
//  callers gate between the three walks on the thread callstack
//  ref; the bridge has no thread, so the walks run ungated in the
//  native 0x13A -> 0x13B -> 0x161 order.
static void BroadcastInitMethod(Node* node, const int scriptId)
{
    //  Port-only trace (TOD_TRACE_INIT): name every replay send that lands on a
    //  node owning a script thread. Comparing these against the INITHANDLED
    //  lines for the same target and id says whether a node received its init
    //  state once or twice, i.e. whether this replay duplicates the native
    //  caller's own walk (init_cache CacheWalk / load_ctrl Helper_745DA0).
    static const bool traceReplay = std::getenv("TOD_TRACE_INIT") != nullptr;
    for (; node; node = node->m_NextSibling)
    {
        if (traceReplay && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
            LogDump::LogA((char*)"INITREPLAY id=0x%X target=%p(%s,%s)\n",
                          (unsigned)scriptId, (const void*)node,
                          node->m_Name ? node->m_Name : "",
                          (node->m_ScriptEntity && node->m_ScriptEntity->TypeName.m_Str)
                              ? node->m_ScriptEntity->TypeName.m_Str : "");
        node->TriggerGlobalScript(scriptId, nullptr);
        BroadcastInitMethod(node->m_FirstChild, scriptId);
    }
}

void Scene::Start()
{
    if (m_PlayMode != MODE_STOP)
        return;

    NewGameRequested = false;
    m_PlayMode = MODE_INGAME;
    UpdateLoadedBlocks_Impl(1, nullptr);
    EnumSceneCamerasAndUpdate();
    RealTimeMs = NULL;
    GameTimeMs = NULL;
    NextUpdateTime = NULL;
    TotalFrames = NULL;
    NewFrameNumber = NULL;

    //  Refresh the fast-find node vector for this scene's tree before
    //  triggering start scripts: FindNode's fast path has no slow
    //  fallback, so a stale vector (built for a previous scene, or
    //  before later fragment applies created nodes) makes lookups
    //  miss existing nodes (observed: init_cache F1 failing to find
    //  "CutsceneDefault" after the overdose load).
    g_AssetManager->DeleteFastFindNodeVector();
    {
        //  Walk THIS scene (AssetManager::BuildFastFindNodeVector walks
        //  Scene::SceneInstance, which the last-constructed Scene wins
        //  and may be a different, still-empty scene at Start time).
        AssetManager::FastFindInfo ffi = {};
        g_AssetManager->FillFastFindNodeVector(this, &ffi);
        g_AssetManager->m_FastFindNodeVector.push_back(ffi);
        g_AssetManager->m_FastFindNodeVectorSorted = false;
    }

    //  Refresh the common-node globals (Cache/Common/...ScriptNode)
    //  against this scene's tree: the Load-time AssignCommonNodes ran
    //  before nested fragments (e.g. Database's cache node) existed
    //  and with a stale fast-find vector, leaving them null.
    if (std::getenv("TOD_SCRIPT_CENSUS"))
    {
        //  AssignCommonNodes resolves nodes through the Scene::SceneInstance
        //  global (native @A3DCBC), not through the scene being started. Scene's
        //  ctor makes every new Scene the instance, so report both objects plus
        //  their liveness so a mismatch (which makes every common-node lookup
        //  return null) is visible.
        int directChildren = 0;
        for (Node* c = m_FirstChild; c; c = c->m_NextSibling)
            ++directChildren;
        const Node* const inst = Scene::SceneInstance;
        LogDump::LogA((char*)"SCRIPTCENSUSSCENE start this=%p instance=%p thisLive=%d thisVt=%p children=%d instLive=%d instVt=%p\n",
                      (void*)this, (void*)inst,
                      Node::IsIntactNode(this) ? 1 : 0, (void*)*(uintptr_t*)this, directChildren,
                      inst ? (Node::IsIntactNode(inst) ? 1 : 0) : -1,
                      inst ? (void*)*(uintptr_t*)inst : nullptr);
        //  Root child names tell which scene layout was loaded (frontend menu
        //  vs mission city) -- the common-node lookups above depend on it.
        {
            int listed = 0;
            for (Node* c = m_FirstChild; c && listed < 40; c = c->m_NextSibling, ++listed)
                LogDump::LogA((char*)"SCRIPTCENSUSSCENECHILD %d name=%s type=%s script=%p\n", listed,
                              c->m_Name ? c->m_Name : "(null)",
                              (c->m_ScriptEntity && c->m_ScriptEntity->TypeName.m_Str) ? c->m_ScriptEntity->TypeName.m_Str : "(null)",
                              c->m_ScriptEntity ? (void*)c->m_ScriptEntity->Script : nullptr);
        }
        //  The "start" command broadcast (0x161) runs IntroMain's menu builder
        //  on every node carrying that script; the builder walks "Textboxes".
        //  Report whether those frontend HUD nodes exist in the scene being
        //  started, so a menu script firing in a scene that cannot have them
        //  is visible before it faults.
        {
            const char* const probes[] = { "Textboxes", "InputCtrl", "StartScreen", "MainCtrl", "IntroMain" };
            for (int i = 0; i < 5; ++i)
                LogDump::LogA((char*)"SCRIPTCENSUSSCENEPROBE name=%s node=%p\n",
                              probes[i], (void*)FindNode(probes[i]));
        }
    }
    Scriptbaked::AssignCommonNodes();

    const int startCommandId = GetCommandByName("start");
    if (startCommandId >= 0)
        TriggerScriptForAllChildren(startCommandId, this, nullptr);

    if (std::getenv("TOD_SCRIPT_CENSUS"))
        LogDump::LogA((char*)"SCRIPTCENSUSSTART cmd=%d (0x%X) startScreen=%p\n",
                      startCommandId, startCommandId, (void*)FindNode("StartScreen"));

    //  Scene-init broadcast (native IntroMain init @7221F0 /
    //  load_ctrl Helper_745A30): natively the init walks the whole
    //  node tree sending TriggerGlobalScript 0x13A, 0x13B and 0x161
    //  (null args) to every node -- 5,755 0x13B dispatches captured
    //  2026-12-12 (dbg_tod8). Those calls are the per-node init
    //  states (e.g. master_mission_ctrl's 0x13B installing its
    //  thread). The native callers themselves are ported and own
    //  the intro walks: init_cache's CacheWalk (Handler_713440
    //  cases 1-3) and load_ctrl's Helper_745DA0/WalkDescendants,
    //  each gated on the thread callstack ref. This replay covers
    //  scenes those callers never activate (no StartScreen node):
    //  it runs the same three walks once per scene activation, in
    //  native order, so every node still receives its init states.
    //  Intro scenes are skipped here because init_IntroCommon
    //  already owns their walks (a second replay would start a
    //  duplicate IntroMain thread).
    if (!FindNode("StartScreen"))
    {
        BroadcastInitMethod(m_FirstChild, 0x13A);
        BroadcastInitMethod(m_FirstChild, 0x13B);
        BroadcastInitMethod(m_FirstChild, 0x161);
    }

    InstantiateAssetsToLists();
    g_SceneSaveLoad->_874940();

    if (IsRewindBufferInUse)
    {
        AllocateRewindBuffer();
        ResetRewindBuffer(true);
    }

    m_RewindResumeTimeMs = NULL;
    TotalFrames = NULL;
    NewFrameNumber = NULL;
}

void Scene::Load(const char* sceneName)
{
    m_StartTimeMs = Timer::GetMilliseconds();
    int alloctotalbefore;

    FreeRewindBuffer();
    ReleaseQuadTreeAndRenderlist();

    LogDump::LogA("Load Time: '%s'. %dms of %dms.\n", "Initialization", Timer::GetMilliseconds() - m_StartTimeMs, Timer::GetMilliseconds() - m_StartTimeMs);

    g_Progress->Reset();
    // Weight the two resource blocks and scene graph roughly by their
    // share of the title-to-menu load. Each phase tracks completed work.
    if (g_AssetManager->m_LoadBlocks)
    {
        g_Progress->AddLoadbarPhase("shared assets", 4, false);
        g_Progress->AddLoadbarPhase("localized assets", 2, false);
    }
    g_Progress->AddLoadbarPhase("scene graph", 13, false);
    // A fragment can be instantiated more than once. Reserve the final
    // step for script, camera and asset setup even if the estimate runs out.
    g_Progress->AddLoadbarPhase("initialize scene", 1, false);

    if (g_AssetManager->m_LoadBlocks)
    {
        char scene_path[1024] = {};
        g_AssetManager->GetPlatformSpecificPath(scene_path, sceneName, "", AssetManager::PlatformId::PC);
        strcat(scene_path, "/");

        char pathdummy[1024] = {};
        char scene_fname[128] = {};
        FileBuffer::ExtractFilePath(sceneName, pathdummy, scene_fname, pathdummy);
        strcat(scene_path, scene_fname);

        String block_path_shared, block_path_localised;
        Folder_::GetResourcePathRelative(block_path_shared, scene_path, Asset::BlockTypeNumber::NONE, 0);
        Folder_::GetResourcePathRelative(block_path_localised, scene_path, Asset::BlockTypeNumber::NONE, Script::GetCurrentCountryCode());
#ifdef INCLUDE_FIXES
        if (!FileBuffer::FindFileEverywhere(block_path_shared.m_Str, 0))
        {
            LogDump::LogA("Asset shared block not found: \"%s\"!\n", block_path_shared.m_Str);
            return;
        }
#else
        FileBuffer::FindFileEverywhere(block_path_shared.m_Str);
#endif
#ifdef INCLUDE_FIXES
        if (!FileBuffer::FindFileEverywhere(block_path_localised.m_Str, 0))
        {
            LogDump::LogA("Asset localization block not found: \"%s\"!\n", block_path_shared.m_Str);
            return;
        }
#else
        FileBuffer::FindFileEverywhere(block_path_localised.m_Str);
#endif

        int mainAssetAllocMem = MemoryManager::AllocatorsList[MAIN_ASSETS]->GetFreeMemory();
        LogDump::LogA("asset block before: %0.1f Kb\n", mainAssetAllocMem * 0.0009765625f);

        FrameBasedSubAllocator* allocator = (FrameBasedSubAllocator*)MemoryManager::AllocatorsList[Asset::AllocatorIndexByBlockType(0)];
        if (strcmp(allocator->GetAllocatorName(), "FrameBasedSubAllocator") == NULL)
            allocator->MakeNew();

        LoadingAssetBlock = true;
        ((Defragmentator*)MemoryManager::AllocatorsList[DEFRAGMENTING])->field_20 = false;
        LoadResourceBlockIntoSceneBuffer(block_path_shared.m_Str, &m_AssetBlockInfo->m_AssetInfo_Shared);
        LoadResourceBlockIntoSceneBuffer(block_path_localised.m_Str, &m_AssetBlockInfo->m_AssetInfo_Localised);

        m_BlockId = m_BlockId | 0x80000000;
        LoadingAssetBlock = false;
        alloctotalbefore = MemoryManager::AllocatorsList[MAIN_ASSETS]->GetFreeMemory();
        LogDump::LogA("asset block took %0.1f Kb\n", (mainAssetAllocMem - MemoryManager::AllocatorsList[MAIN_ASSETS]->GetFreeMemory()) * 0.0009765625f);
    }

    LogDump::LogA("Load Time: '%s'. %dms of %dms.\n", "Load main asset block", Timer::GetMilliseconds() - m_StartTimeMs, Timer::GetMilliseconds() - m_StartTimeMs);

    m_StartTimeMs = Timer::GetMilliseconds();

    g_AssetManager->m_ActiveBlockId = (8 * m_BlockId) >> 3;
    _A3D858 = 1;

    FrameBasedSubAllocator* allocator = (FrameBasedSubAllocator*)MemoryManager::AllocatorsList[Asset::AllocatorIndexByBlockType(0)];
    if (strcmp(allocator->GetAllocatorName(), "FrameBasedSubAllocator") == NULL)
        allocator->MakeNew();

    UINT64 fragmentloadstarttime = __rdtsc();
    g_AssetManager->_878030();
    if (g_ProgressBase)
    {
        // The root scene mostly references nested fragments. Count the
        // loaded definitions as an estimate of the number of applications.
        unsigned int fragments = 0;
        for (Asset* asset : g_AssetManager->m_ResourcesInstancesList)
            if (asset && asset->GetInstancePtr() == FragmentAsset::Instance)
                ++fragments;
        g_Progress->BeginPhase(fragments, __rdtsc());
    }
    SetFragment(sceneName);
    g_AssetManager->MakeSpaceForAssetsList();
    LogDump::LogA("Timings: SetFragment: %f\n", (__rdtsc() - fragmentloadstarttime) / Timer::ClockGetCycles());
    const int alloctotal = MemoryManager::AllocatorsList[MAIN_ASSETS]->GetFreeMemory();
    LogDump::LogA("Scene graph took %0.1f KB\n", (alloctotal - alloctotalbefore) * 0.0009765625f);
    LogDump::LogA("Asset block after: %0.1f KB\n", alloctotal * 0.0009765625f);

    const int freeassetind = g_AssetManager->FindFirstLoadedAsset(0);
    if (freeassetind)
    {
        for (FragmentAsset* frgm = (FragmentAsset*)g_AssetManager->m_ResourcesInstancesList[freeassetind]; frgm; frgm = (FragmentAsset*)g_AssetManager->GetNextLoadedAsset(frgm))
        {
            if (frgm->GetInstancePtr() == FragmentAsset::Instance)
            {
                if ((frgm->field_24 & 1) == 0)
                {
                    LogDump::LogA("NOT UNLOADING FRAGMENT: %s\n", frgm->m_ResourcePath);
                    continue;
                }

                if (!frgm->FragmentData)
                {
                    frgm->FragmentData = nullptr;
                    continue;
                }

                frgm->FragmentData->~FragmentInfo();
                MemoryManager::ReleaseMemory(frgm->FragmentData, false);
                frgm->FragmentData = nullptr;
            }
        }
    }

    ((Defragmentator*)MemoryManager::AllocatorsList[DEFRAGMENTING])->field_20 = true;
    _A3D858 = false;
    g_AssetManager->m_ActiveBlockId = -1;
    _896BA0();
    AllocateRewindBuffer();
    DWORD currtimems = Timer::GetMilliseconds();
    LogDump::LogA("Load Time: '%s'. %dms of %dms.\n", "Scene load and apply", currtimems - m_StartTimeMs, currtimems - m_StartTimeMs);
    m_StartTimeMs = currtimems;
    LoadSceneSession();
    currtimems = Timer::GetMilliseconds();
    LogDump::LogA("Load Time: '%s'. %dms of %dms.\n", "Load current asset blocks", currtimems - m_StartTimeMs, currtimems - m_StartTimeMs);
    m_StartTimeMs = currtimems;
    currtimems = Timer::GetMilliseconds();
    LogDump::LogA("Load Time: '%s'. %dms of %dms.\n", "Compile 'test' folder scripts", currtimems - m_StartTimeMs, currtimems - m_StartTimeMs);
    m_StartTimeMs = currtimems;
    g_Progress->BeginPhase(1, __rdtsc());
    Scriptbaked::InstantiateGlobalScripts();
    EnumSceneCamerasAndUpdate();
    TotalFrames = 0;
    NewFrameNumber = 0;
    InstantiateAssetsToLists();
    g_Progress->Complete();
}

void Scene::FinishCreation(const char* logTitle)
{
    LogDump::LogA("Load Time: '%s'. %dms of %dms.\n", logTitle, Timer::GetMilliseconds() - m_StartTimeMs, Timer::GetMilliseconds() - m_StartTimeMs);
    m_StartTimeMs = Timer::GetMilliseconds();
}

void Scene::StoreGameCamera()
{
    if (m_GameCamera && m_EditorCamera != nullptr && m_PlayMode != 1)
        m_ActiveCamera = m_QuadTreesAllocated ? (Camera*)m_EditorCamera : m_GameCamera;
    else
        if (m_EditorCamera)
            m_ActiveCamera = (Camera*)m_EditorCamera;
        else
            if (m_GameCamera)
                m_ActiveCamera = m_GameCamera;
            else
                m_ActiveCamera = nullptr;

    if (m_ActiveCamera)
    {
        Camera::StoreActiveCameraPosition();

        if ((((m_CameraPosition.x - Camera::ActiveCameraPosition.x) * (m_CameraPosition.x - Camera::ActiveCameraPosition.x)) +
            ((m_CameraPosition.z - Camera::ActiveCameraPosition.z) * (m_CameraPosition.z - Camera::ActiveCameraPosition.z)) +
            ((m_CameraPosition.y - Camera::ActiveCameraPosition.y) * (m_CameraPosition.y - Camera::ActiveCameraPosition.y))) > 100.f)
        {
            LogDump::LogA("Camera has moved more than 10m. Forcing Lod-calculation\n");
            CalculateLod(0);
        }

        m_CameraPosition = Camera::ActiveCameraPosition;
    }
}

void Scene::EnumSceneCamerasAndUpdate()
{
    m_EditorCamera = nullptr;
    m_GameCamera = nullptr;

    for (Node* n = m_FirstChild; n; n = n->m_NextSibling)
    {
        EntityType* scent = n->m_ScriptEntity;
        while (scent && scent != tCamera)
            scent = scent->Parent;

        // The reference only considers camera types and uses an empty name
        // for nodes without a name property.
        if (!scent || !n->m_Name)
            continue;

        if (!m_EditorCamera && strcmp(n->m_Name, "editorcamera") == 0)
            m_EditorCamera = (EditorCamera*)n;

        if (!m_GameCamera && strcmp(n->m_Name, "gamecamera") == 0)
            m_GameCamera = (Camera*)n;
    }

    StoreGameCamera();
}

void Scene::AllocateRewindBuffer()
{
    if (IsRewindBufferInUse && !m_RewindBuffer1)
    {
        if (MemoryManager::AllocatorsList[CUTSCENE_OR_REWIND]->GetUsedBlocksTotal() > 0)
        {
            LogDump::LogA("cannot allocate rewind buffer - memory block is in use!\n");
            return;
        }

        LogDump::LogA("Allocate rewind buffer...\n");
        m_RewindBuffer1 = new TransactionBuffer(RewindBufferSize_1);
        m_RewindBuffer2 = new TransactionBuffer(RewindBufferSize_2);
        field_268 = NULL;
    }

    m_RewindBuffer1->List_1.resize(1);
    m_RewindBuffer1->ListHeadPtr = m_RewindBuffer1->List_1.begin();
    m_RewindBuffer1->Size = NULL;
    m_RewindBuffer1->_f20 = NULL;

    m_RewindBuffer2->List_1.resize(1);
    m_RewindBuffer2->ListHeadPtr = m_RewindBuffer2->List_1.begin();
    m_RewindBuffer2->Size = NULL;
    m_RewindBuffer2->_f20 = NULL;
}

void Scene::BuildSceneTree()
{
    if (MainQuadTree)
        return;

    //  @896BA0: the entry is patched to a relocated thunk, the body follows at
    //  @896BA5. It prepares the quad trees and the global node lists.
    g_AssetManager->DestroySceneNodesFrameBuffers(1);
    CreateQuadTrees();

    //  @896060: reserve the blocking-script and scene node arrays, then reset
    //  the per-scene bookkeeping that mirrors them.
    if (Node::NodesWithUpdateOrBlockingScripts.capacity() < 15000)
        Node::NodesWithUpdateOrBlockingScripts.reserve(15000);
    if (Node::NodesList.capacity() < 5000)
        Node::NodesList.reserve(5000);

    m_NodesWithUpdateOrBlockingScripts = 0;
    if (!Node::NodesWithUpdateOrBlockingScripts.empty())
        ClearNodesLists();
    if (UpdateOrBlockingListSize)
        CountBlockingScriptNodes(); //  @895480 (body secured, see definition)

    //  Every loaded ModelAsset is asked to rebuild its quad-tree/bounds data
    //  (@856830; see the blocked-body note in ModelAsset.cpp).
    const unsigned int resind = g_AssetManager->FindFirstLoadedAsset(0);
    if (resind)
    {
        for (Asset* asset = g_AssetManager->m_ResourcesInstancesList[resind]; asset; asset = g_AssetManager->GetNextLoadedAsset(asset))
        {
            if (asset->GetInstancePtr() == ModelAsset::Instance)
                static_cast<ModelAsset*>(asset)->_856830(); //  @856830 (see ModelAsset.cpp)
        }
    }

    if (Light::GetGlobalList())
        Light::GetGlobalList()->_880D90(SceneInstance);
}

void Scene::FreeRewindBuffer()
{
    if (IsRewindBufferInUse && m_RewindBuffer1)
    {
        LogDump::LogA("Free rewind buffer\n");
        ResetRewindBuffer(true);

        delete m_RewindBuffer1;
        delete m_RewindBuffer2;
        m_RewindBuffer1 = nullptr;
        m_RewindBuffer2 = nullptr;
    }
}

//  Purpose: seal or restart the rewind recording segments
//  (@0x894A80, __thiscall(bool)). Called from Scene::Update's
//  wind/flush gates and FreeRewindBuffer.
//  reset=true: for each buffer, computes the current write index
//  from its data pointer (@A3CEE4/@A3CEE8; honouring the wrap
//  mark _f20 when set) and seals the segment via
//  TransactionBuffer::_8AAE20 (arg2=0, segment start = the
//  buffer's field_BC/field_C0 time, now = GameTimeMs), then
//  nulls both data pointers and stamps field_C8 = GameTimeMs.
//  No-op when buffer 1's data pointer is null.
//  reset=false: no-op when buffer 1's data pointer is non-null;
//  otherwise runs _893A50(true), truncates both buffers via
//  _8AAD20, repoints the data pointers at BufferData+Size, and
//  restarts the segment clocks (field_C8=0, field_BC/field_C0 =
//  GameTimeMs, field_B4 = GameTimeMs+RewindResumeDelay,
//  m_NextRewindUpdateTime (+0xB8) = GameTimeMs+
//  RewindCollectInterval).
void Scene::ResetRewindBuffer(bool reset)
{
    if (reset)
    {
        if (!RewindBuffer1DataPtr)
            return;

        //  @894A80: the seal index is either (dataPtr - BufferData)/4 + _f20
        //  (wrapped buffer) or (dataPtr - BufferData)/4 - Size, in dwords
        //  (native subtracts byte pointers and shifts by 2).
        const auto bufferIndex = [](const TransactionBuffer* const buffer, const int* const dataPtr)
        {
            const int offset = (int)(dataPtr - (const int*)buffer->BufferData);
            return buffer->_f20 != 0
                ? offset + buffer->_f20
                : offset - (int)buffer->Size;
        };

        m_RewindBuffer1->_8AAE20(bufferIndex(m_RewindBuffer1, RewindBuffer1DataPtr), 0, field_BC, GameTimeMs);
        m_RewindBuffer2->_8AAE20(bufferIndex(m_RewindBuffer2, RewindBuffer2DataPtr), 0, field_C0, GameTimeMs);

        RewindBuffer1DataPtr = nullptr;
        RewindBuffer2DataPtr = nullptr;
        field_C8 = GameTimeMs;
        return;
    }

    if (RewindBuffer1DataPtr)
        return;

    _893A50(true);
    if (!m_RewindBuffer1)
        return;

    m_RewindBuffer1->_8AAD20();
    if (m_RewindBuffer2)
        m_RewindBuffer2->_8AAD20();

    RewindBuffer1DataPtr = (int*)(m_RewindBuffer1->BufferData + m_RewindBuffer1->Size);
    RewindBuffer2DataPtr = (int*)(m_RewindBuffer2->BufferData + m_RewindBuffer2->Size);
    field_C8 = 0;
    field_BC = GameTimeMs;
    field_B4 = GameTimeMs + RewindResumeDelay;
    field_C0 = GameTimeMs;
    m_NextRewindUpdateTime = GameTimeMs + RewindCollectInterval;
}

//  Purpose: ModelsList tag walk (@0x893B30, sole caller
//  Scene::Update @897B15). Native operates on the raw tagged-int
//  array (@A3DD2C, count @A3DD30): a scratch block of
//  align64(4*count+127) bytes is allocated via the @A3AFDC
//  allocator (skipped while MemoryManager::Released, @A3AFBC)
//  and freed afterwards -- its contents are never read. Per
//  entry: low bits == 1 -> both bits cleared, stored back, and
//  the untagged Model* passed to Model::_884960 (@0x884960);
//  otherwise bit 1 is cleared and stored back. The port's
//  ModelsList is std::vector<Model*> whose aligned pointers
//  leave the low bits free for the same tags (set by _894850,
//  read by _894860), so the walk runs on the reinterpreted
//  words. Returns immediately when the list is empty.
void Scene::_893B30()
{
    const int count = (int)ModelsList.size();
    if (count <= 0)
        return;

    void* scratch = nullptr;
    if (!MemoryManager::Released)
        scratch = MemoryManager::AllocatorsList[SCRATCHPAD]->AllocateAligned((count * 4 + 127) & ~63, 64, __FILE__, __LINE__);

    for (Model*& entryRef : ModelsList)
    {
        uintptr_t entry = reinterpret_cast<uintptr_t>(entryRef);
        if ((entry & 3) == 1)
        {
            entry &= ~uintptr_t(3);
            entryRef = reinterpret_cast<Model*>(entry);
            reinterpret_cast<Model*>(entry)->_884960();
        }
        else
        {
            entry &= ~uintptr_t(2);
            entryRef = reinterpret_cast<Model*>(entry);
        }
    }

    if (scratch)
        MemoryManager::ReleaseMemory(scratch, true);
}

//  Purpose: reset per-node script state for the update/blocking
//  list (@0x893A50, bool arg; called by ResetRewindBuffer(false)
//  with true, and from Scene::Update's rewind paths). Walks
//  Node::NodesWithUpdateOrBlockingScripts (@A11CC0, count
//  @A11CC4; 8-byte {Node*, flags} records -- the native 256-entry
//  block addressing is the vector order here). Per entry:
//  flags bit 19 (0x80000) -> the node's script-slot bytes are
//  masked to bit 0 only (native `and [node+8],1` + zero byte
//  [node+0xC]); arg && flags bit 18 (0x40000) -> all script-slot
//  bytes zeroed and every m_Parameters word ANDed with
//  0xAAAAAAAA (native bound: the property count at
//  [scriptEntity+0x28]+0x44, port GetTotalProperties()). A
//  0x880-byte scratch block brackets the walk exactly as in
//  _893B30 (allocated unless Released, freed at the end, never
//  read).
void Scene::_893A50(bool resetParams)
{
    void* scratch = nullptr;
    if (!MemoryManager::Released)
        scratch = MemoryManager::AllocatorsList[SCRATCHPAD]->AllocateAligned(0x880, 64, __FILE__, __LINE__);

    for (Node::NodeInfo& info : Node::NodesWithUpdateOrBlockingScripts)
    {
        Node* const node = info.m_Node;
        if (!node)
            continue;

        const uint32_t flags = *reinterpret_cast<uint32_t*>(&info.m_Flags);
        if (flags & 0x80000)
        {
            node->m_ScriptSlots[0] &= 1;
            node->m_ScriptSlots[1] = 0;
            node->m_ScriptSlots[2] = 0;
            node->m_ScriptSlots[3] = 0;
            node->m_ScriptSlots[4] = 0;
        }

        if (resetParams && (flags & 0x40000))
        {
            for (char& slot : node->m_ScriptSlots)
                slot = 0;

            EntityType* const scriptEntity = node->m_ScriptEntity;
            if (scriptEntity && node->m_Parameters)
            {
                const uint32_t count = scriptEntity->GetTotalProperties();
                for (uint32_t i = 0; i < count; ++i)
                    node->m_Parameters[i] &= 0xAAAAAAAAu;
            }
        }
    }

    if (scratch)
        MemoryManager::ReleaseMemory(scratch, true);
}

//  Purpose: set both tag bits on a ModelsList entry (@0x894850,
//  __thiscall(int index), sole caller Model code @884F62). Native
//  is `ModelsList[index] |= 3` on the raw tagged array; the port
//  stores the tags in the low bits of the aligned Model*
//  (see _893B30). The native call is unchecked; the port guards
//  the index instead.
void Scene::_894850(int index)
{
    if (index < 0 || (size_t)index >= ModelsList.size())
        return;
    reinterpret_cast<uintptr_t&>(ModelsList[index]) |= 3;
}

//  Purpose: read tag bit 1 of a ModelsList entry (@0x894860,
//  __thiscall(int index) -> 0/1, sole caller Model code
//  @884F3A). Native decodes `(entry & 2)` into 0/1 via
//  sub/neg/sbb/inc; the port returns the bit directly and
//  guards the index (native is unchecked).
int Scene::_894860(int index)
{
    if (index < 0 || (size_t)index >= ModelsList.size())
        return 0;
    return (int)((reinterpret_cast<uintptr_t>(ModelsList[index]) >> 1) & 1);
}

void Scene::FlushRewindBuffer()
{
    //  Purpose: discard all recorded rewind transactions in both
    //  buffers and restore their initial state. Called from the
    //  @897B02 flush gate (Scene+0x1AC, port m_FlushRewindRequested)
    //  in Update; native __thiscall @894BF0, no args. No-ops when
    //  buffer 1 was never allocated (Scene+0xAC == 0).
    if (!m_RewindBuffer1)
        return;

    ResetRewindBuffer(true);
    m_RewindBuffer1->FlushList();
    if (m_RewindBuffer2)
        m_RewindBuffer2->FlushList();
    ResetRewindBuffer(false);
}

void Scene::_896BA0()
{
    if (MainQuadTree)
        return;

    g_AssetManager->DestroySceneNodesFrameBuffers(1);
    CreateQuadTrees();

}

void Scene::TriggerScriptForAllChildren(int scriptId, Node* node, int* args)
{
    node->TriggerGlobalScript(scriptId, args);

    for (Node* n = node->m_FirstChild; n; n = n->m_NextSibling)
        TriggerScriptForAllChildren(scriptId, n, args);
}

void Scene::RefreshChildrenQuadTrees(Node* node)
{
    //  Port guard: a malformed/cyclic sibling chain must not recurse
    //  forever while CreateQuadTrees rebuilds the scene after a load.
    //  Visit each node once instead (same guard idiom as NodeTick::Run
    //  and Node::_88C310).
    static std::unordered_set<Node*> visited;
    visited.clear();
    std::vector<Node*> pending;
    for (Node* n = node; n; n = n->m_NextSibling)
        if (visited.insert(n).second)
            pending.push_back(n);

    while (!pending.empty())
    {
        Node* const current = pending.back();
        pending.pop_back();

        if (current->m_QuadTree)
            current->m_QuadTree->Refresh();

        for (Node* child = current->m_FirstChild; child; child = child->m_NextSibling)
            if (visited.insert(child).second)
                pending.push_back(child);
    }
}

void Scene::Register()
{
    tScene = new EntityType("Scene");
    tScene->InheritFrom(tNode);
    tScene->SetCreator((CREATOR)Create);

    tScene->RegisterProperty(tNUMBER, "timemultiplier", (EntityGetterFunction)&GetTimeMultiplier, (EntitySetterFunction)&SetTimeMultiplier, nullptr, 10);
    tScene->RegisterProperty(tNUMBER, "rewindtimemultiplier", (EntityGetterFunction)&GetRewindTimeMultiplier, (EntitySetterFunction)&SetRewindTimeMultiplier, nullptr);
    tScene->RegisterProperty(tTRUTH, "initmode", (EntityGetterFunction)&GetInitMode, (EntitySetterFunction)&SetInitMode, nullptr);
    tScene->RegisterProperty(tNUMBER, "windsize", (EntityGetterFunction)&GetWindSize, nullptr, nullptr);
    tScene->RegisterProperty(tINTEGER, "playmode", (EntityGetterFunction)&GetPlaymode, nullptr, nullptr);
    tScene->RegisterProperty(tNUMBER, "rewindresumetime", (EntityGetterFunction)&GetRewindResumeTime, nullptr, nullptr);
    tScene->RegisterProperty(tINTEGER, "rewindresumetime_ms", (EntityGetterFunction)&GetRewindResumeTimeMs, nullptr, nullptr);

    tScene->RegisterScript("setwindmode(truth)", (EntityFunctionMember)&SetWindMode, NULL, NULL, NULL, nullptr, nullptr);
    tScene->RegisterScript("setwindpause(truth)", (EntityFunctionMember)&SetWindPause, NULL, NULL, NULL, nullptr, nullptr);
    tScene->RegisterScript("setpausemode(truth)", (EntityFunctionMember)&SetPauseMode, NULL, NULL, NULL, nullptr, nullptr);
    tScene->RegisterScript("flushrewind", (EntityFunctionMember)&FlushRewind, NULL, NULL, NULL, nullptr, nullptr);
    tScene->RegisterScript("ResetGame", (EntityFunctionMember)&ResetGame, NULL, NULL, NULL, nullptr, nullptr);
    tScene->RegisterScript("getloadedblock(integer):entity", (EntityFunctionMember)&GetLoadedBlock, NULL, NULL, NULL, nullptr, nullptr);
    tScene->RegisterScript("setloadedblock(integer,entity)", (EntityFunctionMember)&SetLoadedBlock, NULL, NULL, NULL, nullptr, nullptr);
    tScene->RegisterScript("updateloadedblocks(entity)", (EntityFunctionMember)&UpdateLoadedBlocks, NULL, NULL, NULL, nullptr, nullptr);
    tScene->RegisterScript("buildfastfindnodevector", (EntityFunctionMember)&BuildFastFindNodeVector, NULL, NULL, NULL, nullptr, nullptr);
    tScene->RegisterScript("deletefastfindnodevector", (EntityFunctionMember)&DeleteFastFindNodeVector, NULL, NULL, NULL, nullptr, nullptr);

    PreBlocksUnloadedCommand = GetCommand("pre_blocks_unloaded", true);
    BlocksUnloadedCommand = GetCommand("blocks_unloaded", true);
    InvalidatePlaceholderModelCommand = GetCommand("invalidate_placeholder_model", true);

    tScene->PropagateProperties();
}

Scene* Scene::Create(AllocatorIndex)
{
    return new Scene();
}

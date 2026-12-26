# Scene System

**Engine:** KapowSystems v34.7.1925  
**Source:** `TOD1/Scene.h`, `TOD1/Scene.cpp`, `TOD1/AssetManager.h`

---

## Overview

`Scene` is the top-level runtime container for a map. One instance exists at all times
(`Scene::SceneInstance` global pointer). It owns:

- The spatial scene graph (quadtrees + node hierarchy)
- The active camera
- 31 frame-buffers for the render pipeline
- All loaded asset blocks (map chunks)
- The rewind / save-state subsystem
- The collision list registry

---

## Lifecycle

| Function | Address | Description |
|---|---|---|
| `Scene()` | `@896D40` | Constructor — wires subsystems |
| `Scene::Load(name)` | `@8980C0` | Loads named scene file |
| `Scene::FinishCreation()` | `@8935F0` | Post-load fixup (cameras, scripts) |
| `Scene::BuildSceneTree()` | `@896BA0` | Allocates and populates quadtree hierarchy |
| `Scene::Update()` | `@897450` | Per-frame logic (3,159 bytes) |
| `Scene::Render()` | `@896370` | Per-frame render — see rendering-pipeline.md |
| `Scene::Destroy()` | `@895E40` | Explicit teardown before destructor |
| `~Scene()` | `@8971F0` | Destructor |

---

## Scene::Update — State machine (FUN_00897450)

The main per-frame dispatcher. Runs before `Scene::Render()` each game loop tick.

### Delta time

```
DeltaTime = (current_tick - last_tick) * seconds_per_cycle
```

- Source: `rdtsc` + `Timer::GetTickCount64()` (`FUN_00430570`)
- Clamped to `[DAT_009b38f4 .. DAT_009b7288]` (min/max frame time)
- Fixed-timestep override: if `param_1[0x48]` set, uses `param_1[0x49]` as step
- 100-frame rolling average stored in `DeltaTimeRingBuffer[100]`

Key globals:

| Symbol | Description |
|---|---|
| `DAT_00a3dcc0` | `Scene::DeltaTime` — current frame delta (seconds) |
| `DAT_00a3dccc` | Running tick accumulator |
| `DAT_00a3dcdc` | Ring buffer write index (0-99) |
| `DAT_00a3da80` | Delta time ring buffer `float[100]` |

### Scene mode — m_State

`m_State` (field `+0x5C`, `param_1[0x17]`):

| Value | Mode | Behavior |
|---|---|---|
| 0 | Normal gameplay | Full update: input, cameras, scripts, node ticks |
| 2 | Cinematic / paused | Scripted time advance; `DeltaTimeCinematic = 0` if `m_CinematicAdvance` unset |
| 3 | Loading | Camera frozen; asset streaming active |

### Save-state machine

Driven by `m_PendingSaveOp` (`param_1[0x5b]`):

| Value | Operation |
|---|---|
| 0 | No pending save/restore |
| 1 | Create save point (serialize to memory card slot) |
| 2 | Restore save point (deserialize from memory card slot) |

Result in `m_SaveStateResult` (`param_1[0x5c]`): 0=success, 1=not found/bad checksum,
2=invalid file, 3=no emulation dir, 4=IO error.

### Rewind buffer flags

Short-lived flags consumed at top of each Update:

| Offset | Name | Action |
|---|---|---|
| `+0x1aa` | `m_PendingRestoreRewind` | `ResetRewindBuffer(true)` |
| `+0x1ab` | `m_PendingStartRewind` | `ResetRewindBuffer(false)` |
| `+0x6a` | `m_PendingFreezeCamera` | `m_State = 3`, `StoreGameCamera()` |
| `+0x6b` | `m_PendingFreezeCamera2` | `FUN_00894bf0()` |

---

## Asset block system

The scene loads map data as **asset blocks** — binary bundles (`.naz` / `.main` archives) containing
geometry, textures, and scripts for one map area.

### Load path

```
Scene::Load(name)
  Scene::LoadMap(blockind, foldernode)        @890000
    Scene::LoadResourceBlockIntoSceneBuffer() @892E40
      AssetManager::LoadResourceBlock()       @878030
        AssetManager::InstantiateAssetsAndClearAssetsList()
```

### AssetInfo::ActualAssetInfo

```cpp
struct ActualAssetInfo {
    void*  m_ResourceDataBufferPtr;              // raw block data
    void*  m_ResourceAllocatedAlignedBufferPtr;  // aligned alloc handle
    size_t m_ResourceDataBufferSize;
};
```

### Unloading

`Scene::UnloadLoadedFolders()` (`@839`) iterates loaded blocks and frees each buffer. Called on
scene transitions and mission resets.

---

## Quadtree system

Spatial index for culling and collision queries.

```
Scene::BuildSceneTree()              @896BA0
  Allocates MainQuadTree + AuxQuadTree
  Registers all loaded nodes into spatial cells

Scene::ReleaseQuadTreeAndRenderlist()  @896C30
  ClearNodesLists()
  g_GfxInternal->SetRenderBufferIsEmpty(true)
  g_AssetManager->DestroySceneNodesFrameBuffers(0)
  Releases all ModelAsset frame-buffer refs
  _895F50()  -- AuxQuadTree teardown
```

`MainQuadTree` is always checked before any spatial query:
```cpp
if (!MainQuadTree) {
    LogDump::LogA("quadtrees and renderlists not allocated\n");
    return;
}
```

---

## Camera management

| Function | Address | Description |
|---|---|---|
| `EnumSceneCamerasAndUpdate()` | `@893870` | Tick all cameras |
| `StoreGameCamera()` | `@893480` | Snapshot camera for rewind |
| `AllocateRewindBuffer()` | `@894C50` | Alloc rewind buffer (CUTSCENE_OR_REWIND) |
| `FreeRewindBuffer()` | `@896CD0` | Free rewind buffer |
| `ResetRewindBuffer(bool)` | `@894A80` | Clear rewind state |

---

## Collision list registry

```cpp
std::vector<CollisionInfo*> m_CollisionListList;

Scene::AddCollisionList(CollisionInfo*);     // @896B40
Scene::RemoveCollisionList(CollisionInfo*);  // @895AD0
```

Objects register on construction, deregister on destruction. All registered lists are committed
to SCRATCHPAD during `Scene::Render()`.

---

## Memory layout

| Subsystem | Allocator | Lifetime |
|---|---|---|
| Main asset blocks | `MAIN_ASSETS` | Scene lifetime |
| Mission assets | `MISSION_ASSETS` | Mission lifetime |
| Rewind buffer | `CUTSCENE_OR_REWIND` | Exclusive with cutscenes |
| Quadtree structures | `MAIN_ASSETS` | Rebuilt on `BuildSceneTree` |
| Collision scratch | `SCRATCHPAD` | Single `Render()` call |

---

## Key globals

| Symbol | Address | Description |
|---|---|---|
| `Scene::SceneInstance` | ptr @ `@A35E04` area | Active Scene instance |
| `Scene::NewFrameNumber` | — | Incremented each `Render()` |
| `Scene::DeltaTime` | `@A3DCC0` | Current frame time (seconds) |
| `g_GfxInternal` | — | Renderer singleton |
| `g_AssetManager` | — | Asset manager singleton |
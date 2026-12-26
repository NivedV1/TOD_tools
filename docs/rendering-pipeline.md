# Rendering Pipeline

**Engine:** KapowSystems v34.7.1925  
**API:** DirectX 9 fixed-function pipeline  
**Source:** `TOD1/GfxInternal_Dx9.h`, `TOD1/GfxInternal_Dx9.cpp`

---

## Overview

The renderer is fully **fixed-function DirectX 9** — no shader language. All effects use D3D9
texture stage states, blend modes, and the fixed-function transform pipeline.

`GfxInternal_Dx9` is the rendering singleton (`g_GfxInternal`). It owns the D3D device, all
vertex/index buffers, and the frame-buffer command-list system.

The render loop is driven by `Scene::Render()`, which resets 31 named frame-buffers, issues geometry
commands into them, then flushes them at end of frame.

---

## Frame Buffers

The scene owns **31 FrameBuffer objects** (`m_FrameBuffers[31]`), each a rendering layer with
independent state:

| Index | Usage | State |
|---|---|---|
| 0 | Opaque world geometry | Alpha off, alpha-test off |
| 1 | Opaque objects | Alpha on |
| 2 | Opaque (secondary) | Alpha off, alpha-test off |
| 3-14 | General layers | Alpha on, alpha-test on |
| 4 | Decals | Alpha on + z-bias 1 |
| 5 | Decals (high priority) | Alpha on + z-bias 2 |
| 15-16 | Additive/blend effects | blend-mode on |
| 17-18 | General layers | Alpha on |
| 19 | UI/HUD | Alpha off, z-test on |
| 20-30 | Particles / effects | Alpha on |

All 31 buffers are reset and reconfigured at the top of every `Scene::Render()` call.

---

## GfxInternal_Dx9

### Key fields

| Field | Offset | Type | Description |
|---|---|---|---|
| `m_WorldMatrix` | — | `float[16]` | Current world transform (row-major D3DXMATRIX) |
| `m_AxisAlign` | `+0x12B` | `int` | Billboard mode for `RenderTexturedQuad_3` |
| `m_VertexBuffer[3]` | — | D3D vbuf | Ring of 3 dynamic vertex buffers |
| `m_CurrentVertexBuffer` | — | `int` | Active vertex buffer index |

### Matrix convention

Row-major D3DXMATRIX (standard D3D9):

```
Row 0 (_11-_14): right vector   (world X axis)
Row 1 (_21-_24): up vector      (world Y axis)
Row 2 (_31-_34): forward vector (world Z / camera look-at)
Row 3 (_41-_44): translation
```

View matrix is read via `FUN_0045ee30(DAT_00a35e04, float*, 0)`.

---

## Billboard System

`GfxInternal_Dx9::RenderTexturedQuad_3` renders a camera-facing quad with 5 billboard modes
controlled by `m_AxisAlign`:

| Value | Mode | Computation |
|---|---|---|
| 0 | Full camera-facing | `matBillboard` = transpose of view rotation (translation zeroed, `_44=1`) |
| 1 | Horizontal-constrained | `axisAlign = (_11,_12,_13)`; `axisX = cross(viewFwd, axisAlign)`; `axisZ = cross(axisX, axisAlign)`; rows: X=axisAlign, Y=axisX, Z=axisZ |
| 2 | Vertical-constrained | `axisAlign = (_21,_22,_23)`; `axisX = cross(viewFwd, axisAlign)`; `axisZ = cross(axisX, axisAlign)`; rows: X=axisX, Y=axisAlign, Z=axisZ |
| 3 | Look-aligned | `axisAlign = (_31,_32,_33)`; `axisX = cross(viewFwd, axisAlign)`; `axisY = cross(axisAlign, axisX)`; rows: X=axisX, Y=axisAlign, Z=axisY |
| 4 | Pass-through | Uses `m_WorldMatrix` directly — no billboard math |

Final world matrix (modes 0-3):
```
matWorld = matBillboard * matTranslation
```
where `matTranslation` comes from `m_WorldMatrix` row 3 (`_41, _42, _43`).

### Vertex format

```cpp
struct Vertex3D {
    Vector3<float> m_Pos;   // 12 bytes — position
    int            m_Color; // 4 bytes  — packed ARGB
    Vector2<float> m_UV;    // 8 bytes  — texture coordinates
};                          // total: 24 bytes, FVF: XYZ | DIFFUSE | TEX1
```

Submitted as `D3DPT_TRIANGLEFAN`, 4 vertices, 2 triangles.

`AlphaArg2` (`D3DTA_CURRENT = 0`) is saved before and restored after the draw, followed by
`ResetTextures()` to leave the pipeline clean.

---

## Camera System

`Camera` is a `Node` subclass. The active camera is `Scene::m_ActiveCamera`.

Per-frame (in `Scene::Render`):
1. `UpdateCameraMatrix()` — rebuilds view matrix from scene-graph transforms
2. `Camera::StoreActiveCameraPosition()` — caches world position globally (used by billboards and culling)
3. `GetMatrix(cameraMatrix)` — copies final `XMMATRIX` for renderer

View matrix stored at `DAT_00a35e04`; read by `FUN_0045ee30` in the billboard path.

---

## Render sequence (Scene::Render)

```
1.  Reset all 31 FrameBuffers (alpha / blend / z-bias / z-test)
2.  m_ActiveCamera->UpdateCameraMatrix()
3.  Camera::StoreActiveCameraPosition()
4.  m_ActiveCamera->GetMatrix(cameraMatrix)
5.  If not loadscreen/movie: DynamicSurroundGeometry update
6.  MoviePlayer::Instance->Render()  (no-op if no movie)
7.  Flush FrameBuffers 1-30 via _436BF0()
8.  Commit collision lists (SCRATCHPAD scratch, freed inline)
9.  NewFrameNumber++
```

Timing: `__rdtsc()` bookmarks start/end; `Timer::ClockGetCycles()` converts to seconds.

---

## Collision commit (during Render)

```cpp
void* scratch = MemoryManager::AllocatorsList[SCRATCHPAD]->AllocateAligned(
    ALIGN_4BYTES(4 * m_CollisionListList.size() + 127), 64, __FILE__, __LINE__);
for (uint32_t i = m_CollisionListList.size(); i; --i)
    if (m_CollisionListList[i]->m_Owner &&
        ((Node*)m_CollisionListList[i]->m_Owner)->m_QuadTree)
        m_CollisionListList[i]->CommitCollision();
MemoryManager::ReleaseMemory(scratch, true);
```

The 127-byte padding + 64-byte alignment is for SIMD-safe collision batch buffers.
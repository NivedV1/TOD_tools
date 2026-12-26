# KapowSystems Engine — Documentation

Reverse-engineered from `TOD.exe` (Total Overdose, Deadline Games, 2005).  
Engine version: **v34.7.1925**

---

## Planning

| Document | Description |
|---|---|
| [ROADMAP.md](ROADMAP.md) | 8-phase blueprint + current sprint plan (mirrors overdoseprotocol.com) |

## Guides

| Document | Description |
|---|---|
| [memory-system.md](memory-system.md) | Arena-based memory manager, BestFitAllocator internals, block layout, allocator index reference |
| [rendering-pipeline.md](rendering-pipeline.md) | DirectX 9 fixed-function pipeline, 31 frame-buffer layers, billboard system (5 modes), vertex format |
| [scene-system.md](scene-system.md) | Scene lifecycle, Update state machine, delta time, asset block loading, quadtree, collision registry |

## Reference

| Document | Description |
|---|---|
| [entities_database.md](entities_database.md) | All identified entity/node types and their struct layouts |

---

## Status

Documentation is written as systems are reverse-engineered. Accuracy is best-effort;
discrepancies between this documentation and the binary should be filed as issues.

Systems with completed RE and docs:
- [x] Memory system (BestFitAllocator, MemoryManager)
- [x] Rendering pipeline (GfxInternal_Dx9, billboard, frame buffers)
- [x] Scene system (lifecycle, Update, asset blocks, quadtree)

Systems in progress:
- [ ] Scene::Update full implementation (in progress — see AI_BRIDGE.md in companion repo)
- [ ] Script / node tick system
- [ ] Physics / collision system
- [ ] Animation system (AnimLayer, AnimSlot, Bone)
- [ ] Audio system (DieselPowerSound)
- [ ] Asset format (.naz / .main block specification)
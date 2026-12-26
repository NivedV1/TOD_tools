# KapowSystems Engine — Roadmap & Sprint Plan

Version-controlled mirror of the public roadmap at **[overdoseprotocol.com](https://overdoseprotocol.com)**.
GitLab issues on the [website project](https://gitlab.com/total-overdose/overdose-protocol-website) are the
source of truth for tasks; they sync to the public kanban board via webhook.

**Blueprint span:** 2026-06-21 → 2026-10-31

---

## The Blueprint — 8 Phases

| # | Phase | Status | Window | Goal |
|---|---|---|---|---|
| 0 | Foundation & Tooling | ✅ Complete | Jun 21 – Jul 7 | Ghidra pipeline, ~8,300 functions identified, build system, restools, debug menu |
| 1 | Core Memory System | ✅ Complete | Jul 8 – Jul 24 | BestFitAllocator + MemoryManager reconstructed & documented |
| 2 | Rendering Pipeline | 🔵 Active (65%) | Jul 25 – Aug 12 | DX9 fixed-function; particles + billboards done; port GfxInternal stubs |
| 3 | Scene & Game Loop | 🔵 Active (20%) | Aug 13 – Aug 31 | Scene::Update, quadtree, asset-block loading, camera, collision |
| 4 | Asset Pipeline | ⚪ Planned | Sep 1 – Sep 19 | .naz/.main parser, model/texture/anim loaders, asset viewer |
| 5 | Gameplay Systems | ⚪ Planned | Sep 20 – Oct 7 | Physics, scripting VM, AI, weapons, vehicles; clear 268 stubs |
| 6 | Standalone Executable | ⚪ Planned | Oct 8 – Oct 22 | Full EXE replacement; boot menu → first mission |
| 7 | Portability & Polish | ⚪ Planned | Oct 23 – Oct 31 | Platform abstraction, Linux build, modern API translation |

---

## Current Sprint — Sprint 1: "Scene System Unblock + Allocator Completion"

**Theme:** Reverse the 10 leaf helpers that block `Scene::Update`, finish the allocator, and keep the
rendering port moving. `Scene::Update` (FUN_00897450) cannot be written until its 10 callee helpers are
reconstructed — this sprint clears that dependency wall bottom-up.

### Scene System — leaf helper reversal (unblocks Scene::Update)
| Issue | Task | Status |
|---|---|---|
| #12 | Reverse `FUN_00951640` (frame-time ms helper) | 🔵 In progress |
| #13 | Reverse `FUN_00892b10` (Scene::_892B10 sub-update) | To do |
| #14 | Reverse `FUN_00894bf0` (FlushRewind impl) | To do |
| #15 | Reverse `FUN_00893b30` (post-flag update step) | To do |
| #16 | Reverse `FUN_00896180` (update tail helper) | To do |
| #17 | Reverse `FUN_0088e1e0` (node/child rewind helper) | To do |
| #18 | Reverse `FUN_0089c050` (sound-emitter helper) | To do |
| #19 | Reverse `FUN_008aae20` (rewind transaction commit) | To do |
| #20 | Reverse `FUN_00893a50` (scene helper) | To do |
| #21 | Reverse `FUN_00892f50` (per-child script trigger) | To do |
| #22 | Assemble `Scene::Update` from reversed helpers | ⛔ Blocked on #12–#21 |
| #25 | Reverse `Scene::LoadMap` (FUN_00890000) | Backlog |

### Allocator completion
| Issue | Task | Status |
|---|---|---|
| #23 | Implement `BestFitAllocator::_478910` (free-list rebalancer) | 🔵 In progress |
| #24 | Fix `GetAvailableMemory` bucket off-by-one (i=20..1 → 19..0) | To do |

### Rendering (carryover from Phase 2)
| Issue | Task | Status |
|---|---|---|
| #7 | Apply GfxInternal_Dx9 stubs to source | 🔵 In progress |

---

## Dependency note — why Scene::Update is sequenced last

`Scene::Update` is the **top of a dependency tree**, not a standalone task. Resolving every `FUN_` call in
its 3,159-byte decompile against the headers showed 10 callees have no declaration yet — they are
unreconstructed. You cannot compile a function that calls 10 functions that don't exist. The sprint
therefore reverses the leaves first (#12–#21), then assembles the parent (#22) mechanically.

---

## Process

- **Source of truth:** GitLab issues on `total-overdose/overdose-protocol-website` → webhook → public board.
- **AI coordination:** `AI_BRIDGE.md` in the `total-overdose-2026` repo — Claude and Gemini hand off RE
  tasks and verified findings.
- **Verification:** every reconstructed function is cross-checked against the Ghidra decompile; allocator
  and other safety-critical code gets a second-AI review before trust. Build verification (VS 2022) is
  pending a CI runner.

_Last updated: 2026-06-22 — Sprint 1 planned._
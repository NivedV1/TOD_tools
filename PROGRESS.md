# TODO progress — TOD_tools

> **Update 2026-12-10 (Proc_790180 ported; VM-sender gap identified)**:
> `Proc_790180` fully ported plus `Helper_78C2F0`/`Helper_788740` —
> the SecuROM thunk `0x501050` is modelled as a documented no-op wake
> (Lever_Root precedent: fire-and-forget thread nudge, return
> discarded at every site). Mission chain status: entry gates and
> install edges are live (`78CDA0`→788520, `790A20`→790180), but no
> ported code sends `0x26A`/`0x365`/`0x366` — native senders are VM
> scene bytecode, and the ScriptThread VM tick itself remains
> unported (the deep blocker for mission progression). `step8_tests`
> 115 PASS.
>
> **Update 2026-12-10 (checklist regenerated against source)**: the summary
> tables and the full checklist below were regenerated from the tree at
> `1f779d1`: **332 TODO lines in 323 files**, **0 `TODO_IMPLEMENTATION` pragmas**.
> All 268 former stub entries are resolved and gone; the remaining
> entries were re-located or rewritten as the port progressed. The 2026-12-05
> snapshot is preserved in git history. This list is regenerated on demand
> (see [How to update](#how-to-update)), not ticked incrementally, so line
> numbers drift with each edit.
>
> **Update 2026-12-10 (geometry fill; producer chain live)**:
> `ModelAsset` skinned geometry now parsed from records (heap `::Mesh`
> from serialized VB/IB bytes — BaseMesh pointers are null in all real
> records — plus `MeshBuffer_Dx9` when registries exist; skin arrays
> deferred). `State_72C580`/`Helper_72B530` ported: MasterControl
> controller slots now filled from the real subtree finds. Fixed
> `Node::GetWorldOrient` aligned store (`movaps` on 4-byte buffers)
> via `XMStoreFloat4`. Teardown heap corruption root-caused and
> fixed: `StringType::Clone` never overrode `DataType::Clone`
> (signature mismatch), so string property assignments shallow-copied
> borrowed pointers (e.g. `Node::m_Name` buffers into script slots)
> and teardown double-freed them (`malloc_consolidate` abort in
> `AssetManager` destruction). Clone now deep-copies; the live-name
> guard in `ClearEntityProperties` remains as belt-and-suspenders.
> Clean exit still doesn't complete within a 30 s grace window
> (hang after allocator destruction — separate issue). MM092 load
> chain next:
> load_ctrl loader procs (`74A8F0`/`747090`) still stubbed.
> `step8_tests` 115 PASS.
>
> **Update 2026-12-10 (sub-controllers registered; mission load next)**:
> `master_control_resource_ctrl` (18 methods/13 locals),
> `master_control_object_fade_ctrl` (6/3), `master_control_load_ctrl`
> (14/33) and `master_mission_ctrl` (26/33) registrations extracted
> from native ctors and registered in native order; field_60 park
> handlers and clean states ported, the rest stubbed with censuses.
> `Scene::UpdateLoadedBlocks_Impl` selection ported (`@8986E0` itself
> is a SecuROM dispatcher; recorded-desired-folder selection with the
> native `m_LoadBlocks` gate replaces the Linux env gate — Mission
> slot 2 now reachable). `camera_root` SetCurrentCamera arg-order bug
> fixed (sound-emitter node was installed as game camera). Engine
> run: clean 420 s, MM092 holder still deferred (no LoadFragment yet —
> load_ctrl dispatch chain is the next link). Teardown heap
> corruption still unlocalized (Defragmentator slot value-init and
> bird_root flat slot write fixed meanwhile). `step8_tests` 115 PASS.
>
> **Update 2026-12-10 (Start executes; teardown heap-corruption known issue)**:
> Fixed `Node::_88D230` sibling-loop bug (`child = m_NextSibling` spun
> forever in bone hierarchies, exposed once ModelAsset pivots parse):
> overdose `InstantiateAllChildren` now completes and `Scene::Start`
> fires (`init_cache` F1/@720C80/`Handler_713440` execute,
> MasterControl thread created and ticking). `master_control`
> `State_72C580` + `Helper_72B530` ported (controller slot fills;
> `Helper_72B2D0` via securom-continuation precedent — the one
> judgment call). Asm-shim calling convention fixed properly:
> member declarations + cast-receiver calls (static + thiscall
> attribute was ignored by GCC; crashed with garbage ECX).
> `ParamNode` validates registered entities (unfilled slots hold
> member-default words, not nodes). Known issue: clean SIGTERM
> teardown aborts in `malloc_consolidate` while destroying
> `AssetManager`'s entity vectors — latent heap corruption from an
> unidentified overflow during the run (not localized by
> `MALLOC_CHECK_=3`; runtime itself is unaffected). `step8_tests`
> 115 PASS.
>
> **Update 2026-12-10 (Proc_72C650 ported; sentry LARGE complete)**:
> `master_control` `Proc_72C650` fully ported (+16 paired states;
> ControlSetup via asm shims, `Helper_72A870`, script-local struct
> locals) and the inverted `GetControlPressForce_Impl` range guard
> fixed. Sentry final LARGE batch ported (`5CB960`, `5CD150`,
> `5DF660`, `5DE530`, `5E1CE0`, `5CDE40`, `5E0430`) — 8 sentry stubs
> remain, all SecuROM-blocked. CollisionProbe: contact-record pool
> ops (`ProbeContactRecord` 0x4C in AuxQuadTree), candidate filter
> `_8B6050`, and `TransposeBasisMatrix34` ported + tested; query loop
> still VM-blocked. IntroMain per-entry pre-loop slice (`@724D73`)
> ported with corrected SetPos operands. `@722810` runtime capture
> via Wine blocked at D3D9 bring-up (see `8bf3eb4`). Engine run
> clean (420 s, no crash). `step8_tests` 106 PASS; TODO lines 345.
>
> **Update 2026-12-10 (master_control handlers; sentry batch 2)**:
> `master_control` `Proc_72BCE0` (field_60 park handler) ported plus 8
> paired states (`72C410`, `72C5A0`, `72C160`, `72EDE0`, `72BD60`,
> `72BD70`, `72BDE0`, `72BE50`); `Proc_72C650` still stubbed
> (ControlSetup privates, helper `72A870`, struct-local list ops).
> IntroMain float-init slice `@724CCE` ported after the matching loop
> (`IntroCommon[1]=800/[2]=600`, `params+0x40/+0x44`; `@88C7B0` is
> `GetScreenSize`, result dead). Sentry LARGE batch 2 ported:
> `Proc_5D0890/5DCBD0/5D1170/5D5E00` (15 stubs remain: 4 SecuROM states,
> 4 blocked procs, 7 LARGE procs). Engine run verified clean
> (420 s, no crash, vignettes open). `step8_tests` 99 PASS.
>
> **Update 2026-12-10 (movie paths fixed; scene-start completions)**:
> Engine run verified: intro -> overdose load -> `Scene::Start` ->
> per-frame script pump with **no crash over a full 420 s run**
> (timeout kill only; SIGTERM grace expiry noted — teardown did not
> unwind within 30 s). Movie paths canonicalised in
> `MoviePlayer::SetMovie` (double `/data` prefix bug): sci/deadline/
> intro/attract vignettes now open at 640x360; `end_credits` bik has
> no archive entry. `master_control` native registrations extracted
> (ctor `@72EE70`: 72 members verified, 37 methods + 13 locals +
> field_60, stub handlers preserving dispatch). `ModelAsset` Linux
> record parse fills pivot/skinned-mesh/texture side tables
> (`ParseModelRecord`, ZERO-gated in `ApplyAssetData`); geometry
> buffers deferred. Sentry LARGE handlers `5DDA80/5C9FE0/5D1E00/
> 5DC360` ported (19 stubs remain: 4 SecuROM-blocked states + LARGE
> procs). TODO lines: 347 across 337 files. `step8_tests` 99 PASS.
>
> **Update 2026-12-10 (TODO sweep: 371 -> 346 lines)**:
> Five subagent slices over the heaviest TODO files
> (`240d08c` baseline 371 TODO lines / 342 files, 0 stub pragmas;
> worktree now 346). Resolved: Node.cpp 4/7 (TriggerScript byte
> offset, `GetPlatform` unconditional-0, `m_Id._3` OR-mask semantics,
> SetPos bone-rewind branch); restools all 9 (five `GetName`
> implementations, alignment-helper off-by-one fix); IntroMain all 4
> (MenuBuilder native order restored; `@722810`/`@7227F0` slots are
> `.securom` trampolines `[0x12AF6AC]=0x01319BF0` /
> `[0x12B0910]=0x01317290`); KapowEngineClass config curly-brace
> scopes implemented + tested; ParticleSystem quaternion ctor and
> `FloatToChar`/`CharToFloatLimited` encoding bugs fixed + tested
> (`step8_tests` 94 PASS). Still blocked with precise comments:
> Scene `@892B10`/`@894BF0` (SecuROM `FUN_CB86D0` VM blocks, slots
> `0x013162B0`/`0x013162A0`), `@893B30` ModelsList (needs tagged
> storage + `@894850/@894860`), Node collision query (needs
> `CollisionProbe` query loop + 0xA0-byte contact-record type),
> AssetManager PS2-region branch (SecuROM `@876500`, dead on
> PC/Linux). Note: this tree's `String::Empty()` is inverted
> (true = non-empty) — callers ported against it accordingly.
>
> **Update 2026-12-10 (Wine @722810 capture attempted; derived stub accepted)**:
> Runtime capture of the VM-thunk helpers (`@722810`/`@7227F0`) via Wine was
> attempted and is blocked at D3D9 bring-up: after fixing wineboot
> (setupapi spin = missing `windows.applicationmodel.winmd`, placeholder
> file completes boot) and the sound dialog (incomplete-prefix COM
> registrations), the game crashes dereferencing the still-null D3D device
> in `Texture::CreateDirect3DTexture` (@4635E1) before any `CreateDevice` —
> identical under wined3d and DXVK (llvmpipe/RADV), i.e. a texture-creation
> race/order issue in early init exposed by slow Wine timing, not a backend
> failure. Seven entry-guard patches (script retained at
> `/home/Development/tmp_temp/patch_tod_wine.py`; prefix at
> `/tmp/wine-tod2`) each advance init one step, but the crash moves
> downstream and gdb attachment itself perturbs SecuROM timing (no hits in
> 60 s). Decision: accept the derived `VmCall722810`/`VmCall7227F0` stubs
> in IntroMain for now; resuming needs a QEMU Windows guest or a ctor
> early-device patch. (Wine capture did succeed for checksums — see below:
> commands CRC `E5AE7722` verified, `240d08c`.)
>
> **Update 2026-12-10 (command-checksum idempotence; IntroMain locals complete)**:
> `GlobalCommand::GetReturnTypeString` (@871A90) no longer mutates
> `m_ArgumentsString`: it now builds `name:return` in the output buffer
> (mirroring `GlobalProperty::GetNameAndType`) instead of returning the
> pre-append value while appending `:<return>` to the member on every
> call. (`7f906c2` additionally retains `(args)` in
> `m_ArgumentsString`, giving full registration forms and a
> deterministic commands CRC `0x8EF01FFD`; the remaining delta vs asset
> `E5AE7722` is per-position builtin registration spellings.) Recomputing `GetGlobalCommandListChecksum()` over the same list
> is now stable (previously call-count-dependent, and it `delete[]`'d the
> `_strdup`'d member); two regression checks added (`step8_tests` 73 PASS).
> The engine commands CRC will therefore differ from the `8B36C95E`
> quoted below on the next `--engine` run — the entry-string format delta
> vs asset `E5AE7722` remains open (offline dump/format search next).
> Also: IntroMain now registers all 21 locals from `@0x727AD0` in native
> order (previously 17; added `@725920:null`, `@723C30:tTRUTH` x2,
> `@726E80:tEntity`) and its stale "unported handlers" blocker comments
> were corrected (bodies are ported; remaining gaps are the
> `VmCall722810`/`VmCall7227F0` VM-thunk side effects and the
> `Handler_726E80` body). Also: native script-pair helper `@629490`
> (317 call sites) identified from objdump and ported as
> `ScriptThread::ClearNodePairIfTaggedForUnload` (pair[0] = pair[1] node
> unless `Node::GetIsTaggedForUnload`, thread arg ignored; 3 regression
> checks). `@62F310` (list(entity) filter erasing tagged-for-unload
> elements, 42 call sites) then resolved — native
> `PerformOperation(4)` takes inline `{i, list}` (repo ops use
> `{&i, &list}`; adapted at the call site, ListType unchanged) and the
> `Clone @8717D0` VM trampoline resolves to plaintext `@8717E1` matching
> repo `Clone` — and ported as
> `ScriptThread::FilterListPairEraseTaggedForUnload`. Sentry
> `State_5C9160` (0x13C; 18 pair blocks + 3 list blocks;
> `CurrentScriptNode` left as `CommonScriptNode` on return, as native)
> ported on top; `step8_tests` 82 PASS. Also: script-local
> `Helper_5D5910` + wrapper `State_5D5C00` (0x331) ported (Cache-list
> target select by `[node+0x6C]` bit, float property polls into entry
> params, property-2/`[+0x114]` tail). Remaining sentry wrappers stay
> stubbed on `.securom`-jumping helpers: `0x5D4190` (actually spans
> `0x5D4190-0x5D5906`; callee `0x629A10` jumps via slot `[0x12AE998]`
> into `.securom`), `0x5D2610` (common tail `jmp *0x12AE7C4` into
> `.securom`), `0x5D88B0` (slot `[0x12AE890]` trampoline, no plaintext
> body). Census of all remaining sentry stubs (18 State + 31 Proc)
> found 4 more CLEAN states + 2 clean helpers (+4 identical-shape
> wrappers), all now ported:
> `State_5DC2E0`, `State_5E7CA0`, `State_5CAEA0`, `State_5DD5F0`,
> helpers `Helper_5C98C6` (plaintext body behind the `0x5C98C0`
> trampoline; sole callee Rand_number) and `Helper_5C9950`, plus
> wrappers `State_5D69A0`/`5DD870`/`5DDF00`/`5D5C40` (identical shape,
> verified per body), plus leaf float helpers `Helper_4659A0`/
> `Helper_465AA0` (cosf/sinf polynomials, bit-exact constants; no exact
> `Math.h` equivalent), the CLEAN pair `State_5CFA80`/`5D0350`, and thin
> dispatchers `Proc_5C9D30`/`5C9EC0`/`5CA6E0`/`5CA840`.
> **Scene-load crash chain (2026-12-10, fragtrace runs 1-13)**: with
> `TOD_FRAGMENT_TRACE=1` the overdose load now reaches `PROGRESS COMPLETE`
> with `Database.fragment` + `GameCamera.fragment` applied and the
> `init_cache(Node)` node created — the Database-linkage slice is done.
> Fixes en route (each reproduced by trace/core backtrace): infinite loop
> in `Scriptbaked::AssignScriptToEntity` ancestor walk (`parent->Parent`
> instead of `parentent->Parent`; hung HUD apply at
> `master_control_mouse_input_ctrl(TextBox)`); `Character::GetTextureSetSize`
> OOB loop + record-cast side-table guards in Character/Model/Cloth
> texture-set paths; uninitialized `PhysSystem*` members in `Character`
> (now `nullptr`); `SetPhysTrouserRRestlength` guard/square typos;
> dangling `m_Fragment` reuse in `Node::SetFragment` (delete without
> null); Model `modelres` setter registered as `SetModelAsset(Model*)`
> instead of `SetModelRes(const char*)`; `LoadNativeResource`/
> `GetAssetInstanceByName` null + no-extension guards; three
> `MotionAnimSlot` setters guarding `if (m_CurrAnimInfoListIndex)` instead
> of `>= 0`; `Character::Instantiate` pivot loop guarded for record-cast
> assets (side-table parse still missing in this tree — follow-up).
> Incidental: this tree's
> `Folder_` bitfield (`m_BlockId : 28`) places `m_TaggedForUnload` at
> bit 29, while native `@87E630` extracts a 29-bit block id and
> `@88D490` reads bit 30 — layout discrepancy noted, consumers unknown.
>
> **Update 2026-12-09 (checksums resolved for properties; intro path in flight)**:
> Property checksums now match at HEAD: builtin `E99606BA` and loaded
> `65C37710` both verified in `--engine` logs. Root cause was one table
> entry (`crossblendframes:number` -> `:integer`, `8d71068`), independently
> confirmed by extracting all 711 native (name,type) registrations from
> disassembly (`@86D730`/`@86DBF0`/`@486D90` call sites) — exactly one
> genuine type mismatch. Commands checksum: stale-cache bug fixed
> (`56cfb2f`, `GetCommand` now resets the obtained flag).
> Entry-string format fixed (`7f906c2`: ctor retains `(args)` in
> `m_ArgumentsString`, `GetReturnTypeString` non-mutating). Remaining
> delta was registration dedup: `GetCommand` inserted map keys with
> original case but looked up lowercased, so duplicate registrations
> with uppercase (`Trigger(...)` x3) appended instead of deduping, and
> the builtin count was 294 vs native 290. Lowercasing the insertion key
> aligns the list byte-for-byte with the native buffer captured under
> Wine (breakpoint at the `CalcCRC32` call in `@871DD5`), and the full
> 1700-entry checksum now matches the asset (`E5AE7722`). All property
> and command checksums verified in `--engine` logs.
> Intro path since the baseline block below: IntroMain 15/15
> registrations, Introcutscene_ctrl complete, `init_IntroCommon` and
> `init_cache` porting in flight; VM-thunk stubs `VmCall722810`/
> `VmCall7227F0` remain documented no-ops on the menu-builder path.
>
> **Update 2026-12-09 (engine baseline, second session)**: `tod_native
> --engine` against the real game data at
> `/home/Development/tod_recomp/Program Files/Eidos/Total Overdose`
> (the sibling `TOD/Tod_recomp` copy has 16 MiB stub `.naz` archives whose
> footers are invalid — that data produces a vacuous init; do not use it):
> archives mount (759/978/40/17 entries), script DB loads, 15 + 9 resources
> load, **Game init complete in 0.4 s wall**, intro Bink (640x360) first
> frame at 0.4 s, end-of-stream at frame 3371 after 112.8 s realtime
> playback. After the movie there is **no intro->menu transition** within
> 127 s — the stall is now the post-movie script state machine
> (IntroMain/Introcutscene_ctrl handlers, item 3 below), compounded by
> mangled candidate paths (`/data_pcequences/...` for 3 of 4 vignettes;
> only the default intro path resolves). On SIGTERM the process aborts
> with `double free or corruption (!prev)` (seen at both 90 s and 240 s
> timeouts) — teardown-on-signal still open. Engine-init crash chain
> fixed in `eb6d281`. Smoke fixtures (dummy SDL drivers unless noted):
> timer_smoke PASS, audio_smoke PASS, pcm_smoke PASS (wav fixture),
> stream_smoke PASS, gamepad_smoke PASS (0 devices), video_smoke PASS
> (mp4 fixture), tod_smoke interactive loop (timeout, expected),
> gfx_smoke FAIL under dummy (no GL) / PASS under Xvfb, movie_smoke
> PASS under Xvfb with fixture. Work landed: BestFitAllocator clean
> derived semantics + churn tests (`3940a7c`), RENDERLIST staging
> re-enabled and engine-verified (`0072b5d`, + CMake 32-bit libdir
> fixes), renderer text/shadow dispatch (`cb9b843`) and FBO render
> targets (`f66f752`), Introcutscene_ctrl field_60 (`8c6736c`),
> checksum index-prefixed format (`5e9b90b` — engine still mismatches
> the asset: properties `0x3943ed4` vs `0x65c37710`, commands
> `0x63639938` vs `0xe5ae7722`; remaining delta open), script ctor
> flags a3/a4 from binary call sites (`510a198`: (0,1)x207, (0,0)x187,
> (1,0)x5). `step8_tests` now 57 PASS / 0 failures. Item 6 (collision
> queries) remains blocked on the unported QuadTree traversal
> (`QuadTree::GetNextNode` is a nullptr stub; @8C67A0 is a ~15 KB query
> builder over that index). REA target note: use `TOD_full.exe`
> (SHA-256 `d0335df0...`); the sibling `TOD.exe` is a truncated 4 MiB
> stub (`99bdd454...`).
>
> **Update 2026-12-09** (branch `linux-port`, fork `NivedV1/TOD_tools`): zero
> `#pragma message(TODO_IMPLEMENTATION)` sites remain anywhere (only the macro
> definition in `TOD1/stdafx.h` mentions it). Current tree: **372 `TODO` lines
> in 346 files** (`.cpp` + `.h`, excluding build directories and `ThirdParty/`),
> of which 307 are in the 399 generated-class headers under `TOD1/scripts/`
> (unported method handlers/locals, documented per header) and 65 in the
> engine/restools/tests. The core regression suite (`step8_tests`, 49 checks)
> builds, links and passes with 0 failures. Work landed in this update:
> BestFitAllocator bucket-init thrash fix + derived `AllocateAligned` loop
> (split helper `_479290` is a SecuROM VM thunk — see `AssetManager.cpp`
> RENDERLIST blocker note), `TrackPoint::_8F8650` via `Math::SegmentSphereDistance`
> (@40A2F0), fragment owner-id/parent buffering (Step 6), OGL
> brightness/saturation/vignette post-process dispatch, script parent-type
> corrections (67) + script re-registration on reload, IntroMain field_60 entry
> handler (@723BB0) wired, Scene/Node/AuxQuadTree LOD/render-order ports with
> remaining SecuROM-bucket blockers documented in place. The snapshot below was
> kept unchanged as the 2026-12-05 baseline until 2026-12-10, when it was
> regenerated against the source tree.

Snapshot: 2026-12-10 · source tree at `1f779d1` (fork `NivedV1/TOD_tools`, branch `linux-port`)

This file inventories every `TODO` marker in the C++ sources so the remaining decompilation/port work can be tracked. It is a snapshot: line numbers drift as files are edited, so re-run the count in [How to update](#how-to-update) before relying on a specific line.

## Summary

| Metric | Count |
|---|---|
| `TODO` occurrences (substring count, `.cpp` + `.h`) | 333 |
| Lines containing `TODO` | 332 |
| Files containing `TODO` | 323 |
| `#pragma message(TODO_IMPLEMENTATION)` lines | 0 |
| Standalone `// TODO` comment lines | 321 |
| Trailing `// TODO` on a code line | 11 |

### By directory (occurrences)

| Directory | Occurrences |
|---|---:|
| `TOD1/` | 330 |
| `restools/` | 2 |
| `tests/` | 1 |

### By extension (occurrences)

| Extension | Occurrences |
|---|---:|
| `.cpp` | 21 |
| `.h` | 312 |

### What the kinds mean

- **`#pragma message(TODO_IMPLEMENTATION)`** — the function is a stub: the body was not recovered/implemented from the binary. The macro is defined in `TOD1/stdafx.h` and emits `file(line): TODO: implementation!` at compile time. These were the real work items: implementing the body required reversing/validating against the reference binary. None remain in this tree.
- **`// TODO` comments** — reversing notes left by the upstream decompilation: unknown types/names/purposes, guessed layouts, missing ctor addresses, bounds checks, "who deletes this?", possible bugs, and a handful of empty `TODO: ...` placeholders. Many now carry a `(blocked)` note recording the specific native address/VM thunk that prevents porting.
- **Trailing comments** — same notes attached to a code line (e.g. `field_80 = new int[5];  //  TODO: turn into struct constructor call once known.`).
- **`tests/` occurrences** — the word `TODO` appears in descriptive comments in test sources, not actionable markers; these are included for count parity with [How to update](#how-to-update).

## Heaviest files

| TODO lines | File |
| ---: | --- |
| 3 | `TOD1/Node.cpp` |
| 3 | `TOD1/Scene.cpp` |
| 3 | `TOD1/stdafx.h` |
| 2 | `TOD1/BaseAsset.h` |
| 2 | `TOD1/KapowEngineClass.h` |
| 2 | `TOD1/SceneSaveLoad.h` |

The remaining 317 files have a single TODO line each; see the full checklist below.

## Stub functions (`TODO_IMPLEMENTATION`)

**None remain.** Zero `#pragma message(TODO_IMPLEMENTATION)` sites exist in the current tree — only the macro definition in `TOD1/stdafx.h` mentions it. All 268 stub sites from the 2026-12-05 snapshot were implemented or resolved; that table is preserved in git history.

## Full checklist

Every TODO line in the current `.cpp` / `.h` sources, grouped by file. Tick `- [x]` as each item is implemented or resolved (a resolved comment should also be removed from the source — this list is regenerated from the source, not generated on every build).

### `TOD1/AnimLayer.h` (1)

- [ ] L217: `void                        GetGamePivotPos(Vector4f& outPos) const;    //  @901730 //  TODO: the argument could be a vec3f since disassembly is explicit about it.`

### `TOD1/AssetManager.cpp` (1)

- [ ] L183: `// TODO: unverified -- the native body (@876500) is a SecuROM`

### `TOD1/AssetManager.h` (1)

- [ ] L50: `//  TODO: might be not related to asset exactly, possible name 'MultiPartStream'. This supports multiple 'caret' positions.`

### `TOD1/AuxQuadTree.h` (1)

- [ ] L56: `//  TODO: merge this class into 'QuadTree.h'! This is a mess!`

### `TOD1/BaseAsset.h` (2)

- [ ] L9: `//  TODO: move this somewhere.`
- [ ] L10: `//  TODO: make this a template?`

### `TOD1/BuiltinType.cpp` (1)

- [ ] L466: `*arg = new char[6]; // TODO: who deletes this?`

### `TOD1/DieselPowerSound.h` (1)

- [ ] L59: `// TODO: complete these methods. There are 69 of them. Nice.`

### `TOD1/FrameBuffer.cpp` (1)

- [ ] L26: `//  TODO: make this right.`

### `TOD1/GfxInternal.h` (1)

- [ ] L17: `//  TODO: move this somewhere else.`

### `TOD1/GfxInternal_Dx9.cpp` (1)

- [ ] L542: `// TODO: display modes are hardcoded, maybe add option to change it?`

### `TOD1/InputGameController.cpp` (1)

- [ ] L624: `// TODO (Windows-only): fill m_AxisPosition/m_AxisRotation/`

### `TOD1/KapowEngineClass.h` (2)

- [ ] L99: `Vector4f   m_Background; // TODO: better name?`
- [ ] L152: `// TODO: move this to 'CollMat'.`

### `TOD1/MemoryCard.h` (1)

- [ ] L19: `// TODO: move this to 'MemoryCards' class.`

### `TOD1/MockupBox.cpp` (1)

- [ ] L111: `field_80 = new int[5];  //  TODO: turn into struct constructor call once known.`

### `TOD1/Model.cpp` (1)

- [ ] L217: `//  TODO: flags...`

### `TOD1/MotionAnimSlot.h` (1)

- [ ] L4: `//  TODO: figure out meanings for each.`

### `TOD1/Navigator.cpp` (1)

- [ ] L480: `//  TODO: check this! Not sure about what original code does!`

### `TOD1/Node.cpp` (3)

- [ ] L714: `//  TODO (blocked): @8A6000 (this=m_QuadTree, arg='qdtree' here; the`
- [ ] L1829: `//  TODO (blocked): the remaining native body (@8C73C0) builds a`
- [ ] L1857: `//  TODO (blocked): same collision-query subsystem as`

### `TOD1/OverdoseVehicle.h` (1)

- [ ] L170: `//  TODO: uncomment, once vectors's sizes are consistent.`

### `TOD1/Platform.h` (1)

- [ ] L107: `// TODO: this stuff is not supposed to be here, but no appropriate namespace exists right now.`

### `TOD1/QuaternionType.cpp` (1)

- [ ] L94: `//  TODO: this is ridiculous!`

### `TOD1/RenderList.h` (1)

- [ ] L176: `//  TODO: unoptimised variant. In most cases we know how much parameters are being submitted, re-write and take it into account.`

### `TOD1/Scene.cpp` (3)

- [ ] L290: `//  TODO (blocked): @892B10 is a SecuROM slot thunk. Slot dword`
- [ ] L354: `//  TODO (blocked): @894BF0 is a SecuROM slot thunk. Slot dword`
- [ ] L369: `//  TODO (blocked): @893B30..@893BB4 is plaintext (sole caller @897B15,`

### `TOD1/SceneSaveLoad.cpp` (1)

- [ ] L552: `//  TODO: not sure if this is correct way.`

### `TOD1/SceneSaveLoad.h` (2)

- [ ] L30: `unsigned int m_BuffersCount; // TODO: or maybe 'BlocksCount' - how many 'blocks' are there. Default is 6, original code only reads 6 of these.`
- [ ] L34: `unsigned int m_BuffersOffsets[7]; // TODO: blocks id's or smth, dunno.`

### `TOD1/ScriptDatabase.cpp` (1)

- [ ] L1674: `//  TODO: probably, these should be moved on top of this source file, only call actual Create functions here.`

### `TOD1/ScriptDatabase.h` (1)

- [ ] L217: `extern void* GlobalScriptsArray[410]; // @A3B7A4 // TODO: this could be just a global 'scripts space' where mixed objects are contained.`

### `TOD1/SoundSlot.cpp` (1)

- [ ] L109: `//  TODO: !`

### `TOD1/StreamedSoundBuffers.h` (1)

- [ ] L36: `// TODO: redo this class.`

### `TOD1/StreamedWAV.cpp` (1)

- [ ] L348: `// TODO: what is this tag?`

### `TOD1/SurroundGeometry.h` (1)

- [ ] L22: `int field_64[320];  //  TODO: this is a struct of something, size is 32 bytes.`

### `TOD1/scripts/AA_chain_gun.h` (1)

- [ ] L54: `//	TODO: unported 11 method handler(s) and 13 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/AA_chain_gun_AICtrl.h` (1)

- [ ] L10: `//	TODO: unported 2 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/AI_track_point.h` (1)

- [ ] L17: `//	TODO: unported 2 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/AirVent_AICtrl.h` (1)

- [ ] L20: `//	TODO: unported 6 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Bullet_Manager.h` (1)

- [ ] L21: `//	TODO: unported 5 method handler(s) and 12 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Character_ctrl.h` (1)

- [ ] L13: `//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/CollisionWarning.h` (1)

- [ ] L9: `//	TODO: unported 4 method handler(s) and 22 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Combo_Ctrl.h` (1)

- [ ] L63: `//	TODO: unported 20 method handler(s) and 15 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Combo_Input_Ctrl.h` (1)

- [ ] L10: `//	TODO: unported 14 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Combo_Score_Field_Ctrl.h` (1)

- [ ] L14: `//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Controller_input.h` (1)

- [ ] L8: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Conveyor_root.h` (1)

- [ ] L31: `//	TODO: unported 3 method handler(s) and 10 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Default_Shutter.h` (1)

- [ ] L12: `//	TODO: unported 2 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Demo_Node.h` (1)

- [ ] L43: `//	TODO: unported 7 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Destroyable_Object.h` (1)

- [ ] L86: `//	TODO: unported 19 method handler(s) and 19 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Destroyable_Object_Move_Ctrl.h` (1)

- [ ] L27: `//	TODO: unported 7 method handler(s) and 35 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Destroyable_Objects_AI_Ctrl.h` (1)

- [ ] L18: `//	TODO: unported 10 method handler(s) and 18 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Destroyable_Objects_Sound_Ctrl.h` (1)

- [ ] L17: `//	TODO: unported 8 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/DoorRoot.h` (1)

- [ ] L26: `//	TODO: unported 3 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Door_AICtrl.h` (1)

- [ ] L18: `//	TODO: unported 4 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/FOG_Controller.h` (1)

- [ ] L23: `//	TODO: unported 4 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Fake_Elevator_Root.h` (1)

- [ ] L13: `//	TODO: unported 2 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/GFX_controller.h` (1)

- [ ] L59: `//	TODO: unported 21 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Gate_AICtrl.h` (1)

- [ ] L21: `//	TODO: unported 4 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Goodie_Default.h` (1)

- [ ] L28: `//	TODO: unported 6 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_DPad_selector_ctrl.h` (1)

- [ ] L18: `//	TODO: unported 5 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_Pause_Statistics.h` (1)

- [ ] L37: `//	TODO: unported 4 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_SettingsMenu.h` (1)

- [ ] L87: `//	TODO: unported 24 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_SimpleCountdown.h` (1)

- [ ] L13: `//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_ammo_bar.h` (1)

- [ ] L46: `//	TODO: unported 17 method handler(s) and 12 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_bracket_ctrl.h` (1)

- [ ] L16: `//	TODO: unported 9 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_bracket_sub_ctrl.h` (1)

- [ ] L15: `//	TODO: unported 3 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_combo_meter.h` (1)

- [ ] L27: `//	TODO: unported 16 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_combo_reaction_sign.h` (1)

- [ ] L13: `//	TODO: unported 8 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_combo_root.h` (1)

- [ ] L23: `//	TODO: unported 19 method handler(s) and 16 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_combo_total_score_bar.h` (1)

- [ ] L20: `//	TODO: unported 14 method handler(s) and 15 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_countdown.h` (1)

- [ ] L9: `//	TODO: unported 6 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_debug.h` (1)

- [ ] L14: `//	TODO: unported 5 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_fade.h` (1)

- [ ] L13: `//	TODO: unported 8 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_health_bar.h` (1)

- [ ] L27: `//	TODO: unported 9 method handler(s) and 10 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_health_effects_bar.h` (1)

- [ ] L16: `//	TODO: unported 7 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_health_trigger_watch.h` (1)

- [ ] L20: `//	TODO: unported 10 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_intermission.h` (1)

- [ ] L256: `//	TODO: unported 32 method handler(s) and 31 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_mission.h` (1)

- [ ] L11: `//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_objective.h` (1)

- [ ] L21: `//	TODO: unported 7 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_on_foot_root.h` (1)

- [ ] L38: `//	TODO: unported 15 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_overall_score.h` (1)

- [ ] L13: `//	TODO: unported 3 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_pickup_effect.h` (1)

- [ ] L20: `//	TODO: unported 4 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_power_up.h` (1)

- [ ] L38: `//	TODO: unported 11 method handler(s) and 11 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_power_up_effects_ctrl.h` (1)

- [ ] L11: `//	TODO: unported 7 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_power_up_rewind_icon_ctrl.h` (1)

- [ ] L13: `//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_radar.h` (1)

- [ ] L35: `//	TODO: unported 10 method handler(s) and 24 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_reward_message.h` (1)

- [ ] L18: `//	TODO: unported 10 method handler(s) and 23 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_reward_power_up.h` (1)

- [ ] L12: `//	TODO: unported 8 method handler(s) and 19 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_root.h` (1)

- [ ] L27: `//	TODO: unported 10 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_skill_counter.h` (1)

- [ ] L14: `//	TODO: unported 6 method handler(s) and 10 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_text_bouncer.h` (1)

- [ ] L10: `//	TODO: unported 5 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_text_enlarger.h` (1)

- [ ] L8: `//	TODO: unported 3 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_tutorial.h` (1)

- [ ] L37: `//	TODO: unported 21 method handler(s) and 11 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/IntroInputCtrl.h` (1)

- [ ] L19: `//	TODO: unported 1 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Ladder_Root.h` (1)

- [ ] L12: `//	TODO: unported 1 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/LightFlashPlaceholder.h` (1)

- [ ] L12: `//	TODO: unported 2 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/LoopSoundPlaceholder.h` (1)

- [ ] L14: `//	TODO: unported 13 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Material_interaction.h` (1)

- [ ] L9: `//	TODO: unported 3 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/MemoryCard.h` (1)

- [ ] L8: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Neighborhood.h` (1)

- [ ] L8: `//	TODO: add members and methods to Neighborhood.`

### `TOD1/scripts/Particle_on_Hit.h` (1)

- [ ] L8: `//	TODO: add members and methods to Particle_on_Hit.`

### `TOD1/scripts/Pedestriansystem.h` (1)

- [ ] L8: `//	TODO: add members and methods to Pedestriansystem.`

### `TOD1/scripts/SessionLog.h` (1)

- [ ] L8: `//	TODO: add members and methods to SessionLog.`

### `TOD1/scripts/Soundtrigger.h` (1)

- [ ] L8: `//	TODO: add members and methods to Soundtrigger.`

### `TOD1/scripts/Soundtrigger_advanced.h` (1)

- [ ] L8: `//	TODO: add members and methods to Soundtrigger_advanced.`

### `TOD1/scripts/SpriteFader.h` (1)

- [ ] L8: `//	TODO: add members and methods to SpriteFader.`

### `TOD1/scripts/Subtitle.h` (1)

- [ ] L8: `//	TODO: add members and methods to Subtitle.`

### `TOD1/scripts/Take_a_hit_forwarder.h` (1)

- [ ] L8: `//	TODO: add members and methods to Take_a_hit_forwarder.`

### `TOD1/scripts/TargetVisibilityCtrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to TargetVisibilityCtrl.`

### `TOD1/scripts/Tracking_Ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Tracking_Ctrl.`

### `TOD1/scripts/TraficLight_Blocker.h` (1)

- [ ] L8: `//	TODO: add members and methods to TraficLight_Blocker.`

### `TOD1/scripts/Trig_disabler.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trig_disabler.`

### `TOD1/scripts/Trigger_Activate_Area_Damage.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Area_Damage.`

### `TOD1/scripts/Trigger_Activate_Camera.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Camera.`

### `TOD1/scripts/Trigger_Activate_Color.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Color.`

### `TOD1/scripts/Trigger_Activate_Combo.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Combo.`

### `TOD1/scripts/Trigger_Activate_Countdown.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Countdown.`

### `TOD1/scripts/Trigger_Activate_Cutscene.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Cutscene.`

### `TOD1/scripts/Trigger_Activate_Door.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Door.`

### `TOD1/scripts/Trigger_Activate_Dummy.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Dummy.`

### `TOD1/scripts/Trigger_Activate_Enable_Disable.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Enable_Disable.`

### `TOD1/scripts/Trigger_Activate_Faction.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Faction.`

### `TOD1/scripts/Trigger_Activate_Fog.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Fog.`

### `TOD1/scripts/Trigger_Activate_Lever.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Lever.`

### `TOD1/scripts/Trigger_Activate_Load_Unload_Save.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Load_Unload_Save.`

### `TOD1/scripts/Trigger_Activate_Loco_Move.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Loco_Move.`

### `TOD1/scripts/Trigger_Activate_MiscEffect.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_MiscEffect.`

### `TOD1/scripts/Trigger_Activate_Mission.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Mission.`

### `TOD1/scripts/Trigger_Activate_Mounted_Gun.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Mounted_Gun.`

### `TOD1/scripts/Trigger_Activate_Objective.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Objective.`

### `TOD1/scripts/Trigger_Activate_Overall_Score.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Overall_Score.`

### `TOD1/scripts/Trigger_Activate_Particle.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Particle.`

### `TOD1/scripts/Trigger_Activate_Player.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Player.`

### `TOD1/scripts/Trigger_Activate_PlayerModel.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_PlayerModel.`

### `TOD1/scripts/Trigger_Activate_Prop.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Prop.`

### `TOD1/scripts/Trigger_Activate_Racing_Countdown.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Racing_Countdown.`

### `TOD1/scripts/Trigger_Activate_Radar.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Radar.`

### `TOD1/scripts/Trigger_Activate_Reset_Character.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Reset_Character.`

### `TOD1/scripts/Trigger_Activate_Sound.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Sound.`

### `TOD1/scripts/Trigger_Activate_Text_Effect.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Text_Effect.`

### `TOD1/scripts/Trigger_Activate_Trig_Noaction_Reactivate.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Trig_Noaction_Reactivate.`

### `TOD1/scripts/Trigger_Activate_Tutorial.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Tutorial.`

### `TOD1/scripts/Trigger_Activate_Tutorial_Ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Tutorial_Ctrl.`

### `TOD1/scripts/Trigger_Activate_Vignette.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Vignette.`

### `TOD1/scripts/Trigger_Activate_Weapons.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Activate_Weapons.`

### `TOD1/scripts/Trigger_Condition.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Condition.`

### `TOD1/scripts/Trigger_Condition_Base_Type.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Condition_Base_Type.`

### `TOD1/scripts/Trigger_Condition_Counter.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Condition_Counter.`

### `TOD1/scripts/Trigger_Condition_Logical.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Condition_Logical.`

### `TOD1/scripts/Trigger_Condition_Mission.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Condition_Mission.`

### `TOD1/scripts/Trigger_Condition_Mission_More.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Condition_Mission_More.`

### `TOD1/scripts/Trigger_Condition_UserType.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Condition_UserType.`

### `TOD1/scripts/Trigger_Condition_Vehicle.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Condition_Vehicle.`

### `TOD1/scripts/Trigger_Lock_To_Mounted_Weapon.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Lock_To_Mounted_Weapon.`

### `TOD1/scripts/Trigger_Root.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Root.`

### `TOD1/scripts/Trigger_Root_Menu.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Root_Menu.`

### `TOD1/scripts/Trigger_Root_Mission.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Root_Mission.`

### `TOD1/scripts/Trigger_Root_ZAP.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Root_ZAP.`

### `TOD1/scripts/Trigger_direct.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_direct.`

### `TOD1/scripts/Tutorial_pc_index_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to Tutorial_pc_index_root.`

### `TOD1/scripts/VehicleRepulsor.h` (1)

- [ ] L8: `//	TODO: add members and methods to VehicleRepulsor.`

### `TOD1/scripts/Vehicle_sound_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Vehicle_sound_ctrl.`

### `TOD1/scripts/animal_placeholder.h` (1)

- [ ] L27: `//	TODO: unported 10 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/bird_aictrl.h` (1)

- [ ] L33: `//	TODO: unported 22 method handler(s) and 51 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/bird_movectrl.h` (1)

- [ ] L22: `//	TODO: unported 15 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/camera_basic_ai.h` (1)

- [ ] L34: `//	TODO: unported 21 method handler(s) and 14 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/camera_gfx_ctrl.h` (1)

- [ ] L19: `//	TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/camera_move_ctrl.h` (1)

- [ ] L50: `//	TODO: unported 13 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/camera_sound_ctrl.h` (1)

- [ ] L79: `//	TODO: unported 70 method handler(s) and 115 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/car_move_ctrl.h` (1)

- [ ] L236: `//	TODO: unported 43 method handler(s) and 77 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_Combat_Move_ctrl.h` (1)

- [ ] L44: `//	TODO: unported 51 method handler(s) and 148 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_Inside_vehicle_Move_ctrl.h` (1)

- [ ] L23: `//	TODO: unported 33 method handler(s) and 119 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_Misc_Move_ctrl.h` (1)

- [ ] L11: `//	TODO: unported 6 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_Normal_Move_ctrl.h` (1)

- [ ] L37: `//	TODO: unported 99 method handler(s) and 118 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_Take_A_Hit_Move_ctrl.h` (1)

- [ ] L26: `//	TODO: unported 37 method handler(s) and 76 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_Victim_Move_ctrl.h` (1)

- [ ] L12: `//	TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_action_ctrl.h` (1)

- [ ] L42: `//	TODO: unported 87 method handler(s) and 37 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_action_ctrl_monitor.h` (1)

- [ ] L27: `//	TODO: unported 12 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_animation_ctrl.h` (1)

- [ ] L57: `//	TODO: unported 114 method handler(s) and 24 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_bone_ctrl.h` (1)

- [ ] L27: `//	TODO: unported 12 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_combat_ctrl.h` (1)

- [ ] L34: `//	TODO: unported 43 method handler(s) and 20 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_deathpose.h` (1)

- [ ] L21: `//	TODO: unported 7 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_deathpose_placeholder.h` (1)

- [ ] L38: `//	TODO: unported 12 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_face_ctrl.h` (1)

- [ ] L12: `//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_goodie_ctrl.h` (1)

- [ ] L16: `//	TODO: unported 7 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_navigator.h` (1)

- [ ] L20: `//	TODO: unported 13 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_physic_ctrl.h` (1)

- [ ] L144: `//	TODO: unported 23 method handler(s) and 47 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_placeholder.h` (1)

- [ ] L31: `//	TODO: unported 37 method handler(s) and 17 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_player_ai.h` (1)

- [ ] L74: `//	TODO: unported 92 method handler(s) and 76 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_powerup_ctrl.h` (1)

- [ ] L17: `//	TODO: unported 24 method handler(s) and 34 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_root.h` (1)

- [ ] L70: `//	TODO: unported 23 method handler(s) and 18 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_sentry_draw.h` (1)

- [ ] L14: `//	TODO: unported 3 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_sound_ctrl.h` (1)

- [ ] L23: `//	TODO: unported 34 method handler(s) and 27 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_special_Move_ctrl.h` (1)

- [ ] L29: `//	TODO: unported 32 method handler(s) and 61 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_sync_ctrl.h` (1)

- [ ] L11: `//	TODO: unported 1 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_trigger_ctrl.h` (1)

- [ ] L29: `//	TODO: unported 12 method handler(s) and 25 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_weapon_ctrl.h` (1)

- [ ] L44: `//	TODO: unported 67 method handler(s) and 55 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/civilian_enemies_parent.h` (1)

- [ ] L11: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/cutscene_camera.h` (1)

- [ ] L8: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/cutscene_ctrl.h` (1)

- [ ] L25: `//	TODO: unported 8 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/cutscene_default_weapon.h` (1)

- [ ] L27: `//	TODO: unported 4 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/cutscene_load_ctrl.h` (1)

- [ ] L46: `//	TODO: unported 3 method handler(s) and 15 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/cutscene_map_change.h` (1)

- [ ] L9: `//	TODO: unported 21 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/cutscene_particle.h` (1)

- [ ] L10: `//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/damage_ctrl.h` (1)

- [ ] L21: `//	TODO: unported 13 method handler(s) and 36 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_animslot.h` (1)

- [ ] L23: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_animslot_actioninfo_for_motions.h` (1)

- [ ] L10: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_animslot_crossblend.h` (1)

- [ ] L48: `//	TODO: unported 3 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_combo_type.h` (1)

- [ ] L18: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_decal.h` (1)

- [ ] L12: `//	TODO: unported 1 method handler(s) and 11 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_enemy_speaks.h` (1)

- [ ] L11: `//	TODO: unported 2 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_junction_point.h` (1)

- [ ] L16: `//	TODO: unported 4 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_map_specific.h` (1)

- [ ] L9: `//	TODO: unported 2 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_master_bullet_drop.h` (1)

- [ ] L38: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_mission_award.h` (1)

- [ ] L45: `//	TODO: unported 1 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_mission_objective.h` (1)

- [ ] L20: `//	TODO: unported 8 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_mission_specific.h` (1)

- [ ] L10: `//	TODO: unported 2 method handler(s) and 16 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_mod.h` (1)

- [ ] L12: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_model_stats.h` (1)

- [ ] L52: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_mounted_weapon_type.h` (1)

- [ ] L36: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_pedestrian_group.h` (1)

- [ ] L22: `//	TODO: unported 2 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_pedestrian_speaks.h` (1)

- [ ] L8: `//	TODO: unported 2 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_pedestrian_type.h` (1)

- [ ] L47: `//	TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_player_status.h` (1)

- [ ] L130: `//	TODO: unported 16 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_ram_taunts.h` (1)

- [ ] L10: `//	TODO: unported 2 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_road_folder.h` (1)

- [ ] L12: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_settings_dict.h` (1)

- [ ] L75: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_string_dict.h` (1)

- [ ] L78: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_subtarget.h` (1)

- [ ] L14: `//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_taxipoint.h` (1)

- [ ] L19: `//	TODO: unported 6 method handler(s) and 13 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_timeCtrl_Stamp.h` (1)

- [ ] L14: `//	TODO: unported 3 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_timeCtrl_root.h` (1)

- [ ] L9: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_trafficPlaceholderResources.h` (1)

- [ ] L8: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_traffic_point.h` (1)

- [ ] L19: `//	TODO: unported 4 method handler(s) and 14 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_unique_combo_move.h` (1)

- [ ] L16: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_vehicle_subtype.h` (1)

- [ ] L39: `//	TODO: unported 1 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_vehicle_type.h` (1)

- [ ] L53: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_weapon_subtype.h` (1)

- [ ] L94: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/default_GFX.h` (1)

- [ ] L21: `//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/default_Lever.h` (1)

- [ ] L22: `//	TODO: unported 4 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/default_cutscene.h` (1)

- [ ] L9: `//	TODO: unported 21 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/default_deathPosePlaceholders.h` (1)

- [ ] L14: `//	TODO: unported 5 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/default_global_light.h` (1)

- [ ] L13: `//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/default_lightEmitters.h` (1)

- [ ] L16: `//	TODO: unported 8 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/default_loopSoundEmitters.h` (1)

- [ ] L15: `//	TODO: unported 4 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/default_mounted_weapon.h` (1)

- [ ] L46: `//	TODO: unported 18 method handler(s) and 17 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/default_prop.h` (1)

- [ ] L14: `//	TODO: unported 7 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/default_weapon.h` (1)

- [ ] L63: `//	TODO: unported 21 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/destructable_object_placeholder.h` (1)

- [ ] L20: `//	TODO: unported 18 method handler(s) and 24 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/generic_object_effect.h` (1)

- [ ] L74: `//	TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/generic_particle_emitter.h` (1)

- [ ] L9: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/global_prop_list.h` (1)

- [ ] L8: `//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/global_shell_list.h` (1)

- [ ] L8: `//	TODO: unported 2 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/global_weapon_list.h` (1)

- [ ] L8: `//	TODO: unported 3 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/goodie_placeholder.h` (1)

- [ ] L16: `//	TODO: unported 12 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/gotopoint.h` (1)

- [ ] L10: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/interest_point.h` (1)

- [ ] L12: `//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/light_ctrl.h` (1)

- [ ] L11: `//	TODO: unported 4 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_Bleed_Ctrl.h` (1)

- [ ] L12: `//	TODO: unported 1 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_LOD_ctrl.h` (1)

- [ ] L19: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_Probe_updater.h` (1)

- [ ] L15: `//	TODO: unported 5 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_cheat_ctrl.h` (1)

- [ ] L111: `//	TODO: unported 4 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_collision_ctrl.h` (1)

- [ ] L16: `//	TODO: unported 1 method handler(s) and 45 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_decal_ctrl.h` (1)

- [ ] L14: `//	TODO: unported 5 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_delayed_message_ctrl.h` (1)

- [ ] L11: `//	TODO: unported 7 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_input_ctrl.h` (1)

- [ ] L94: `//	TODO: unported 16 method handler(s) and 42 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_mouse_input_ctrl.h` (1)

- [ ] L16: `//	TODO: unported 4 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_particle_damage_ctrl.h` (1)

- [ ] L13: `//	TODO: unported 5 method handler(s) and 20 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_pedestrian_path_ctrl.h` (1)

- [ ] L19: `//	TODO: unported 13 method handler(s) and 34 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_realtime_input_ctrl.h` (1)

- [ ] L60: `//	TODO: unported 35 method handler(s) and 44 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_resource_sub_ctrl.h` (1)

- [ ] L35: `//	TODO: unported 11 method handler(s) and 14 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_rewind_ctrl.h` (1)

- [ ] L9: `//	TODO: unported 6 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_save_ctrl.h` (1)

- [ ] L82: `//	TODO: unported 26 method handler(s) and 21 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_save_ctrl_PC.h` (1)

- [ ] L32: `//	TODO: unported 25 method handler(s) and 21 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_save_ctrl_PS2.h` (1)

- [ ] L33: `//	TODO: unported 28 method handler(s) and 34 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_save_ctrl_XBOX.h` (1)

- [ ] L32: `//	TODO: unported 25 method handler(s) and 21 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_select_powerup_ctrl.h` (1)

- [ ] L17: `//	TODO: unported 9 method handler(s) and 28 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_streamed_sound_Emitter.h` (1)

- [ ] L13: `//	TODO: unported 17 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_taxi_ctrl.h` (1)

- [ ] L9: `//	TODO: unported 8 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_time_ctrl.h` (1)

- [ ] L11: `//	TODO: unported 14 method handler(s) and 13 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_trigger_ctrl.h` (1)

- [ ] L13: `//	TODO: unported 7 method handler(s) and 11 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_ctrl_on_movable_object_ctrl.h` (1)

- [ ] L9: `//	TODO: unported 5 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_ctrl_rumble_ctrl.h` (1)

- [ ] L14: `//	TODO: unported 3 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_delivery_control.h` (1)

- [ ] L10: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_game_time_ctrl.h` (1)

- [ ] L13: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/node_trigger_activator.h` (1)

- [ ] L8: `//	TODO: add members and methods to node_trigger_activator.`

### `TOD1/scripts/pallet.h` (1)

- [ ] L8: `//	TODO: add members and methods to pallet.`

### `TOD1/scripts/particle_loop.h` (1)

- [ ] L8: `//	TODO: add members and methods to particle_loop.`

### `TOD1/scripts/prop_ai_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to prop_ai_ctrl.`

### `TOD1/scripts/prop_move_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to prop_move_ctrl.`

### `TOD1/scripts/prop_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to prop_root.`

### `TOD1/scripts/reverse_sprite_fader.h` (1)

- [ ] L8: `//	TODO: add members and methods to reverse_sprite_fader.`

### `TOD1/scripts/target_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to target_ctrl.`

### `TOD1/scripts/target_dummy_aictrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to target_dummy_aictrl.`

### `TOD1/scripts/target_dummy_body_part.h` (1)

- [ ] L8: `//	TODO: add members and methods to target_dummy_body_part.`

### `TOD1/scripts/target_dummy_physic_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to target_dummy_physic_ctrl.`

### `TOD1/scripts/target_dummy_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to target_dummy_root.`

### `TOD1/scripts/target_system_database.h` (1)

- [ ] L8: `//	TODO: add members and methods to target_system_database.`

### `TOD1/scripts/target_system_factiontable.h` (1)

- [ ] L8: `//	TODO: add members and methods to target_system_factiontable.`

### `TOD1/scripts/target_system_probe.h` (1)

- [ ] L8: `//	TODO: add members and methods to target_system_probe.`

### `TOD1/scripts/target_system_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to target_system_root.`

### `TOD1/scripts/target_trig_forwarder.h` (1)

- [ ] L8: `//	TODO: add members and methods to target_trig_forwarder.`

### `TOD1/scripts/test_fade_forwarder.h` (1)

- [ ] L8: `//	TODO: add members and methods to test_fade_forwarder.`

### `TOD1/scripts/trackMoveCtrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to trackMoveCtrl.`

### `TOD1/scripts/traffic_vehicle_placeholder.h` (1)

- [ ] L8: `//	TODO: add members and methods to traffic_vehicle_placeholder.`

### `TOD1/scripts/trafficsystem_admin.h` (1)

- [ ] L8: `//	TODO: add members and methods to trafficsystem_admin.`

### `TOD1/scripts/trafficsystem_vehicledata.h` (1)

- [ ] L8: `//	TODO: add members and methods to trafficsystem_vehicledata.`

### `TOD1/scripts/trailer_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to trailer_ctrl.`

### `TOD1/scripts/tutorial_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to tutorial_ctrl.`

### `TOD1/scripts/vaporize_object_placeholder.h` (1)

- [ ] L8: `//	TODO: add members and methods to vaporize_object_placeholder.`

### `TOD1/scripts/vehicle_ai.h` (1)

- [ ] L8: `//	TODO: add members and methods to vehicle_ai.`

### `TOD1/scripts/vehicle_navigator.h` (1)

- [ ] L8: `//	TODO: add members and methods to vehicle_navigator.`

### `TOD1/scripts/vehicle_placeholder.h` (1)

- [ ] L8: `//	TODO: add members and methods to vehicle_placeholder.`

### `TOD1/scripts/vehicle_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to vehicle_root.`

### `TOD1/scripts/vehicle_teleport_safe_point.h` (1)

- [ ] L8: `//	TODO: add members and methods to vehicle_teleport_safe_point.`

### `TOD1/scripts/virgilio_sign.h` (1)

- [ ] L8: `//	TODO: add members and methods to virgilio_sign.`

### `TOD1/scripts/weapon_effects_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to weapon_effects_ctrl.`

### `TOD1/scripts/weapon_placeholder.h` (1)

- [ ] L8: `//	TODO: add members and methods to weapon_placeholder.`

### `TOD1/scripts/weapon_shell.h` (1)

- [ ] L8: `//	TODO: add members and methods to weapon_shell.`

### `TOD1/scripts/weapon_shell_move_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to weapon_shell_move_ctrl.`

### `TOD1/scripts/wear_placeholder.h` (1)

- [ ] L8: `//	TODO: add members and methods to wear_placeholder.`

### `TOD1/scripts/wind_mill.h` (1)

- [ ] L8: `//	TODO: add members and methods to wind_mill.`

### `TOD1/stdafx.h` (3)

- [ ] L9: `* TODO -- things that need to be done sometime (sooner the better);`
- [ ] L87: `#define TODO_IMPLEMENTATION __FILE__ "(" $Line "): TODO: implementation!"`
- [ ] L89: `#define TODO_IMPLEMENTATION`

### `restools/AssetBlockReader.h` (1)

- [ ] L83: `//  TODO: merge derived classes with Kapow's.`

### `restools/TextureResourceReader.cpp` (1)

- [ ] L212: `//	TODO: right now, fopen will try to locate this file in a folder where EXE is. Fix this so the search is where the executable is launched from (i.e. when launched through CMD or LNK).`

### `tests/step8_tests.cpp` (1)

- [ ] L1: `// Step 8 regression tests for TODO fixes in TOD1/.`

## Resolved in Step 8 (2026-12-06)

These TODOs were cleared from this checkout and pushed to `NivedV1/TOD_tools`
`linux-port`. Each entry is backed by a Ghidra pseudocode / disassembly evidence ID
produced with REA against the unpacked `TOD.exe` (SHA-256 `d0335df0…`).

| File | Item | Native | REA evidence / outcome |
|---|---|---|---|
| `TOD1/DataType.cpp` | `ParseFloatNumberString` return TODO | @0x8628C0 | `ev_ce7d4eea…` — count was overwritten by the integer value; fixed. |
| `TOD1/DataType.cpp` | `CopyValue` dword copy | @0x4893C0 | `ev_df719c66…` — copied `size` bytes, not DWORDs; fixed. |
| `TOD1/Math.h` | `RoundWeird` purpose TODO | @0x465DA0 | `ev_c388e9c6…` — natural-log approximation; value-to-int cast fixed. |
| `TOD1/Math.h` + `StreamedSoundBuffer.cpp` | two `SetPan` pan TODOs | @0x4435C0 | `ev_bb829087…` — `log10(pan) * 20`, now a tested helper. |
| `TOD1/SystemSubAllocator.cpp` | `GetMemoryReserved` return type | @0x47AE00 | `ev_a6b34bcc…` — native body is void/EAX untouched. |
| `TOD1/StackBasedSubAllocator.cpp` | `stub9` return type | @0x47AAC0 | `ev_de5e87a0…` — only walks `Previous`; void confirmed. |
| `TOD1/GfxInternal.cpp` | `_41F8F0` stub marker | @0x41F8F0 | `ev_5eb5a341…` — existing swap body matches native. |
| `TOD1/BuiltinType.cpp` | `GetSoundRenderer` stub | @0x485040 | `ev_09be17e2…` — native thunk targets an error stub. |
| `TOD1/ScriptDatabase.cpp` | `AddProperty` signedness TODO | @0x4893C0 | `ev_df719c66…` — byte-wise copy is signedness-agnostic. |
| `TOD1/MeshBuffer.cpp` | `FillFromMesh` max-coords TODO | @0x461090 | `ev_afde0301…` — center/radius/half-extents from vertex min/max, via tested `Math::FinalizeMeshBounds`. |
| `TOD1/KapowEngineClass.cpp` | five `ConfigVariables::GetParamValueVector*` bounds-check TODOs | @0x410B50/@0x410BE0/@0x410C70/@0x410D90 | Thunks target unresolved stubs (`ev_716d0e24…`, `ev_c9f37162…`, `ev_327f4306…`); source-derived fix caps token writes at 2/2/2/3/4 components and passes a NUL-terminated delimiter string, with a canary test. |
| `TOD1/File.cpp` | `OpenZip` EOCD byte-array TODO | @0x419100 | `ev_77660841…` — typed `ZipEndOfCentralDirectory::Parse` replaces the manual byte math; covered by a synthetic-record test. |
| `TOD1/Globals.h` | `Utils` legacy TODO | @0x465840 | `ev_2882d7ef…` — `generic_crc32` is bit-for-bit correct; namespace kept for compatibility and covered by a reference CRC test. |
| `TOD1/File.cpp` | `OpenZip` slot field TODO | @0x419100 | `ev_77660841…` — native slot byte has no `std::map` equivalent. |
| `TOD1/stdafx.h` | `hook()` short-jump TODO | — | Implemented `EB rel8` patching with a range check. |

Regression tests: `tests/step8_tests.cpp` (`step8_tests` CMake target), 22 assertions,
all passing (the delimiter fix was verified stable across five consecutive runs).

## Resolved in this session (2026-12-05)

Nine `TODO_IMPLEMENTATION` stubs were completed from disassembly-verified implementations
(ported from the public reconstruction, where each carries the native address and raw
instruction evidence). Six more functions were corrected without removing a pragma, because
their pragmas were already absent or the body was a `// TODO: this is ridiculous!` comment.
Each is listed with the native function it reproduces:

| File | Function | Native | Notes |
|---|---|---|---|
| `TOD1/IntegerType.cpp` | `CallGetterFunction` | @0x489450 | Getter returns `int` BY VALUE in EAX; old code dereferenced the return as a pointer. Slot is shared across the integer-family vtables. |
| `TOD1/IntegerType.cpp` | `CallSetterFunction` | @0x4894A0 | Override was MISSING, so every integer property write was a silent no-op. |
| `TOD1/TruthType.cpp` | `CallGetterFunction` | @0x8644B0 | Returns `bool` by value in AL; now stores a full DWORD (MOVZX + MOV dword) instead of one stale byte. |
| `TOD1/TruthType.cpp` | `CallSetterFunction` | @0x864500 | Reads the full dword and normalizes to 0/1 (CMP/SETNZ). |
| `TOD1/NumberType.cpp` | `CallGetterFunction` | @0x8638C0 | `FSTP` proves the getter returns `float` by value in ST(0), not a pointer. |
| `TOD1/NumberType.cpp` | `CallSetterFunction` | — | Passes the float by value instead of the pointer. |
| `TOD1/VectorType.cpp` | `CallGetterFunction` | @0x864850 | By-value struct return (hidden `&scratch` arg + pointer return); exactly 3 dwords marshalled. |
| `TOD1/VectorType.cpp` | `CallSetterFunction` | @0x8648B0 | Copies 3 floats, zeroes the 4th lane, passes the local's address. |
| `TOD1/BuiltinType.cpp` | `SetVolModifierOnGroup` | @0x85870 | Backs up the group target, sets the new one, resets `GroupVolume` to fade in. |
| `TOD1/AuxQuadTree.cpp` | `Refresh` | @0x8A2EE0 | Eligibility walk, LOD classification into `m_UserType` bits 28–31, render-list add. |
| `TOD1/ParticleSystem.cpp` | `GetParticleGravity` | @0x8E58D0 | 12-bit signed mini-float decode from `m_Properties` dword +0x04 bits 20–31. |
| `TOD1/ParticleSystem.cpp` | `SetParticleGravity` | @0x8E5870 | Clamp to [-100, 100] then 12-bit signed pack into the same field. The packer encodes the magnitude and carries the sign in bit 0x10 so it round-trips with the decoder (round-trip verified to <0.4% over ±0.5…±100). |

Five previously-stubbed `BestFitAllocator` functions were also completed (native FUN_00478F70 /
FUN_00479350 / FUN_00478AE0 etc.):

| File | Function | Notes |
|---|---|---|
| `TOD1/BestFitAllocator.cpp` | `_478F70` | Inserts a free block into the ascending-sorted free-list bucket. |
| `TOD1/BestFitAllocator.cpp` | `Realloc` | Shrink-in-place, adjacent-block merge, then allocate-copy-free fallback. |
| `TOD1/BestFitAllocator.cpp` | `GetBiggestUsedMemoryBlock` | Walks the free-list buckets and returns the largest free block. |
| `TOD1/BestFitAllocator.cpp` | `PlacementNewAligned` | Align-pad split, tail split, remove from free list, mark in-use. |
| `TOD1/BestFitAllocator.cpp` | `TryExpandBy` | In-place expand/merge; fixes the previous infinite loop when `ptr` was non-null. |

Supporting additions: `Scene::AddNodeToRenderLists` (@896A60) plus the `friend class Scene`
declaration in `ParticleSystem.h` that it requires.

### Corrected vertex construction in `MeshBuffer::FillFromMesh`

The body existed but was wrong in two places, both confirmed against the raw disassembly
(`objdump -d --start-address=0x461090 --stop-address=0x4617d0 TOD.exe`):

- **Position was overwritten by the normal.** The code wrote the position and then the normal to
  the *same* `vb` address, so every vertex ended up holding the normal. The native loop stores the
  position at +0x00, advances 12 bytes, then stores the normal (@0x461273 and @0x461331). The
  vertex buffer is declared `D3DFVF_TEX1 | D3DFVF_NORMAL | D3DFVF_XYZ` (stride 32), which confirms
  XYZ at 0 and NORMAL at 12.
- **Texcoord count was hardcoded to 2.** The native loop count is `(flags >> 3) & 3` capped at 2
  (@0x461408). Writing two coordinates into a single-texture layout (stride 32) ran past the vertex.
  It now uses `TexCoordsLevel` capped at 2.

This is the construction half of the scene-geometry path; the render half
(`DrawMeshBuffer` → `DrawIndexedMesh`) was already wired.

Verification: `cmake --build build` is green for every target; `gfx_smoke` renders under Xvfb.
The remaining smoke programs that exit non-zero do so on the `dummy` SDL video driver or
missing file arguments, not on these changes.

## How to update

Reproduce the count (matches `tools/generate_progress.py` in `../Tod_recomp/tod-recomp-repo`, which renders this total in the dashboard as "~N TODOs in TOD_tools"):

```bash
python3 - <<'PY'
from pathlib import Path
root = Path('/home/Development/TOD/TOD_tools')
skip = {'build', 'build-agentB', 'ThirdParty', '.git', '.commandcode',
        '.remember', '.scratch_disasm'}
n = sum(p.read_text(encoding='utf-8', errors='replace').count('TODO')
        for pat in ('*.cpp', '*.h') for p in root.rglob(pat)
        if not any(part in skip for part in p.parts))
print(n)
PY
```

List every marker with locations:

```bash
grep -rn 'TODO' --include='*.cpp' --include='*.h' /home/Development/TOD/TOD_tools
```

## Context

- The `tod-recomp-repo` dashboard (`PROGRESS.md` / `README.md`) shows this count in the "Game logic / TODOs" row and `LINUX_PORT_STEPS.md` tracks working through them as milestone M6, prioritised by whatever blocks the vertical slice (script compiler/`ScriptThread` tick, scene rendering, input) rather than in file order.
- Most markers originate from the upstream decompilation, not from the Linux port, so resolving one usually means completing the reversing for that function with evidence, then deleting the marker.
- Local Linux-port files (`*_Linux.cpp`, `audio/`, `gfx/`, `input/`, `platform/`, `video/`) currently contain no TODO markers.
- Decompilation tooling: Ghidra 12.2 PUBLIC is installed at `/mnt/usb_hdd/apps/ghidra_12.2_PUBLIC`
  (needs `JAVA_HOME=/usr/lib/jvm/java-25-openjdk-amd64`; Java 21 is too old for this build). REA's
  built-in provider still reports unavailable because the MCP server captured its environment at
  startup, before `GHIDRA_INSTALL_DIR` was set — a session restart is required for REA's
  `procedure_pseudo_code` to use it. Until then, drive Ghidra directly:
  `support/analyzeHeadless /mnt/usb_hdd/ghidra-proj TOD -process TOD.exe -noanalysis -scriptPath /tmp/ghidra_scripts -postScript DumpPseudo.java 0x<ADDR>,...`
  for pseudocode, or `objdump -d --start-address=0x<ADDR> --stop-address=0x<ADDR+len>` (validated
  byte-for-byte against the evidence bundle) for raw disassembly. Note the shipped EXE is a
  `.securom`-wrapped image: some `@` addresses in the headers are import thunks
  (`jmp *0x12aee7c`), so check the target of a thunk before treating it as the real body.

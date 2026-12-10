# TODO progress — TOD_tools

> **Update 2026-12-10 (geometry fill; producer chain live)**:
> `ModelAsset` skinned geometry now parsed from records (heap `::Mesh`
> from serialized VB/IB bytes — BaseMesh pointers are null in all real
> records — plus `MeshBuffer_Dx9` when registries exist; skin arrays
> deferred). `State_72C580`/`Helper_72B530` ported: MasterControl
> controller slots now filled from the real subtree finds. Fixed
> `Node::GetWorldOrient` aligned store (`movaps` on 4-byte buffers)
> via `XMStoreFloat4`. Engine runs clean to TERM (teardown heap
> corruption still unlocalized; watchpoint hunts found no writer
> touching watched headers in 285 s of ticking — victim chunk is
> elsewhere in the heap; `camera_root` flat slot writes fixed
> meanwhile). MM092 load chain next:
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
> remaining SecuROM-bucket blockers documented in place. The snapshot below is
> kept unchanged as the 2026-12-05 baseline.

Snapshot: 2026-12-05 · clone at `/mnt/usb_hdd/TOD_tools` (upstream `Michael0ne/TOD_tools` @ `47d5832` + local Linux-port edits)

This file inventories every `TODO` marker in the C++ sources so the remaining decompilation/port work can be tracked. It is a snapshot: line numbers drift as files are edited, so re-run the count in [How to update](#how-to-update) before relying on a specific line.

## Summary

| Metric | Count |
|---|---|
| `TODO` occurrences (substring count, `.cpp` + `.h`) | 781 |
| Lines containing `TODO` | 780 |
| Files containing `TODO` | 502 |
| `#pragma message(TODO_IMPLEMENTATION)` lines | 268 |
| Standalone `// TODO` comment lines | 491 |
| Trailing `// TODO` on a code line | 21 |

### By directory (occurrences)

| Directory | Occurrences |
|---|---|
| `TOD1/` | 766 |
| `restools/` | 15 |

### By extension (occurrences)

| Extension | Occurrences |
|---|---|
| `.h` | 441 |
| `.cpp` | 340 |

### What the kinds mean

- **`#pragma message(TODO_IMPLEMENTATION)`** — the function is a stub: the body was not recovered/implemented from the binary. The macro is defined in `TOD1/stdafx.h` and emits `file(line): TODO: implementation!` at compile time. These are the real work items: implementing the body requires reversing/validating against the reference binary.
- **`// TODO` comments** — reversing notes left by the upstream decompilation: unknown types/names/purposes, guessed layouts, missing ctor addresses, bounds checks, "who deletes this?", possible bugs, and a handful of empty `TODO: ...` placeholders.
- **Trailing comments** — same notes attached to a code line (e.g. `Asset::Instantiate(...)  // TODO: this needs more reversing`).

## Heaviest files

| TODO lines | File |
| ---: | --- |
| 27 | `TOD1/Node.cpp` |
| 17 | `TOD1/GfxInternal_Dx9.cpp` |
| 14 | `TOD1/AuxQuadTree.cpp` |
| 14 | `TOD1/ListType.cpp` |
| 14 | `TOD1/Scene.cpp` |
| 12 | `TOD1/AssetManager.cpp` |
| 12 | `TOD1/DictType.cpp` |
| 11 | `TOD1/KapowEngineClass.cpp` |
| 11 | `TOD1/ParticleSystem.cpp` |
| 9 | `TOD1/Light.cpp` |
| 9 | `TOD1/Model.cpp` |
| 8 | `TOD1/MockupBox.cpp` |
| 8 | `TOD1/StreamedSoundBuffer.cpp` |
| 8 | `TOD1/StreamedSoundBuffers.cpp` |
| 7 | `TOD1/BinkWrapper.h` |
| 7 | `TOD1/Navigator.cpp` |
| 6 | `TOD1/Character.cpp` |
| 6 | `TOD1/CollisionProbe.cpp` |
| 6 | `TOD1/File.cpp` |
| 6 | `TOD1/Font.cpp` |

The remaining 482 files have 5 or fewer TODO lines each; see the full checklist below.

## Stub functions (`TODO_IMPLEMENTATION`)

270 pragma sites. Each entry is the pragma line followed by the next declaration line (usually the stubbed function signature).

| Pragma site | Next line |
|---|---|
| `TOD1/AnimLayer.cpp:757` | `void AnimLayer::GetVelocity_Impl(Vector4f& velocity) const` |
| `TOD1/AnimLayer.cpp:822` | `void AnimLayer::BlendTo_Impl(AnimSlot* animSlot, const uint32_t event)` |
| `TOD1/AnimLayer.cpp:869` | `void AnimLayer::CalcAndSetGamePivot_Impl()` |
| `TOD1/AnimationAsset.cpp:85` | `void AnimationAsset::GetPivotInformation_Impl(const uint32_t pivotIndex, const uint32_t startFrame, ` |
| `TOD1/AssetManager.cpp:216` | `void AssetManager::GetResourcePath(String& outStr, const char* path) const` |
| `TOD1/AssetManager.cpp:590` | `Asset* AssetManager::LoadNativeResource(const char* const respath)` |
| `TOD1/AssetManager.cpp:630` | `void* AssetManager::LoadResourceBlock(FileBuffer* file, int* resbufferptr, unsigned int* resdatasize` |
| `TOD1/AssetManager.cpp:893` | `void AssetManager::_878030()` |
| `TOD1/AssetManager.cpp:951` | `bool AssetManager::LoadOriginalVersion(Asset * asset)` |
| `TOD1/AssetManager.cpp:1064` | `void AssetManager::_8794B0(const char* const respath)` |
| `TOD1/AssetManager.cpp:1516` | `void CompiledAssetInfo::_85E160(uint8_t** dataptr, uint8_t** a2, uint32_t flags, uint32_t a4)` |
| `TOD1/AuxQuadTree.cpp:33` | `AuxQuadTree::~AuxQuadTree()` |
| `TOD1/AuxQuadTree.cpp:81` | `void AuxQuadTree::_8A3810(void* ptr)` |
| `TOD1/AuxQuadTree.cpp:155` | `void AuxQuadTree::SetLodLevel(const Vector4f& pos)` |
| `TOD1/AuxQuadTree.cpp:179` | `void AuxQuadTree::SetIsUsed(const bool use)` |
| `TOD1/AuxQuadTree.cpp:188` | `void AuxQuadTree::_8A3320()` |
| `TOD1/AuxQuadTree.cpp:193` | `const int AuxQuadTree::GetContactMaterialID(const int a1) const` |
| `TOD1/AuxQuadTree.cpp:199` | `const int AuxQuadTree::GetContactSurfacePropFields(const int a1) const` |
| `TOD1/AuxQuadTree.cpp:205` | `const int AuxQuadTree::GetContactFlags(const int index) const` |
| `TOD1/AuxQuadTree.cpp:211` | `Node* AuxQuadTree::GetRealNode(const int index) const` |
| `TOD1/AuxQuadTree.cpp:223` | `Vector4f* AuxQuadTree::GetPeerContactPoint(const int index) const` |
| `TOD1/AuxQuadTree.cpp:229` | `Vector4f* AuxQuadTree::GetContactPoint(const int index) const` |
| `TOD1/AuxQuadTree.cpp:235` | `Vector4f* AuxQuadTree::GetContactNormal(Vector4f& outNormal, const int index) const` |
| `TOD1/AuxQuadTree.cpp:241` | `int AuxQuadTree::Contacts() const` |
| `TOD1/BaseAsset.cpp:163` | `void Asset::GetInfoFilePath(String& outstr, const char* inpath, bool a3, bool a4) const` |
| `TOD1/BestFitAllocator.cpp:214` | `void BestFitAllocator::_478910(const uint32_t blockIndex)` |
| `TOD1/BinkWrapper.h:249` | `static BINKPTR BinkOpen(HANDLE binkHandle, const int binkOpenFlags)` |
| `TOD1/BinkWrapper.h:256` | `static int32_t BinkGetError()` |
| `TOD1/BinkWrapper.h:263` | `static void BinkClose(BINKPTR binkInterfacePtr)` |
| `TOD1/BinkWrapper.h:269` | `static void BinkDoFrame(BINKPTR binkInterfacePtr)` |
| `TOD1/BinkWrapper.h:275` | `static void BinkCopyToBuffer(` |
| `TOD1/BinkWrapper.h:288` | `static void BinkNextFrame(BINKPTR binkInterfacePtr)` |
| `TOD1/BinkWrapper.h:294` | `static bool BinkWait(BINKPTR binkInterfacePtr)` |
| `TOD1/BuiltinType.cpp:268` | `void BuiltinType::QuadTreeQuery(int* arg)` |
| `TOD1/BuiltinType.cpp:273` | `void BuiltinType::AuxQuadTreeQuery(int* arg)` |
| `TOD1/BuiltinType.cpp:584` | `void BuiltinType::DumptableCreateFromFile(int* arg)` |
| `TOD1/BuiltinType.cpp:784` | `int BuiltinType::GetSoundRenderer() const` |
| `TOD1/Bullet.cpp:10` | `Bullet::~Bullet()` |
| `TOD1/Bullet.cpp:22` | `Bullet::Bullet()` |
| `TOD1/Bullet.cpp:106` | `void Bullet::Shoot_Impl(const Vector4f& inVec1, const Vector4f& inVec2, EntityType* ignoredNode1, bo` |
| `TOD1/Camera.cpp:159` | `void Camera::Project_Impl(Vector2f& projectedPos, const Vector4f& inpos) const` |
| `TOD1/Camera.cpp:251` | `void CameraMatrix::SetupMatrix(const Vector4f& pos, const Orientation& orient, const float fov, cons` |
| `TOD1/Character.cpp:15` | `Character::Character() : Node(NODE_MASK_POSITION \| NODE_MASK_QUADTREE)` |
| `TOD1/Character.cpp:21` | `Character::~Character()` |
| `TOD1/Character.cpp:27` | `void Character::Instantiate()` |
| `TOD1/Character.cpp:38` | `void Character::Animate()` |
| `TOD1/Character.cpp:662` | `void Character::SetModelResFromModel_Impl(Node* model)` |
| `TOD1/Character.cpp:667` | `void Character::ForceAnimationUpdate_Impl(const int)` |
| `TOD1/CharacterPlaceholder.h:187` | `inline CharacterPlaceHolder() : Node(NODE_MASK_POSITION \| NODE_MASK_QUADTREE)` |
| `TOD1/Cloth.cpp:76` | `void Cloth::Render()` |
| `TOD1/Cloth.cpp:102` | `void Cloth::ApplyImpulse_Impl(const Vector4f& v1, const Vector4f& v2, const float force)` |
| `TOD1/Cloth.cpp:179` | `void Cloth::SetModelRes(const char* modelres)` |
| `TOD1/CollisionBox.h:10` | `inline CollBoxList()` |
| `TOD1/CollisionProbe.cpp:128` | `const int CollisionProbe::GetCollisionFlags() const` |
| `TOD1/CollisionProbe.cpp:170` | `void CollisionProbe::Update_Impl(const bool updateForLine, const Vector4f& vec1, const Vector4f& vec` |
| `TOD1/CollisionProbe.cpp:226` | `bool CollisionProbe::IsLineColliding_Impl(const int, const Vector4f& vec1, const Vector4f& vec2)` |
| `TOD1/CollisionProbe.cpp:241` | `bool CollisionProbe::GetClosestNode_Impl(const int, const Vector4f& vec1, const Vector4f& vec2)` |
| `TOD1/CollisionProbe.cpp:355` | `void CollisionProbe::Reset_Impl()` |
| `TOD1/DecalManager.cpp:114` | `void DecalManager::SetDecal(int* args)` |
| `TOD1/DecalManager.cpp:119` | `void DecalManager::SetDecal_A(int* args)` |
| `TOD1/Defragmentator.cpp:182` | `void Defragmentator::DefragmentMemory()` |
| `TOD1/DictType.cpp:19` | `int DictType::GetSize(int*, int*)` |
| `TOD1/DictType.cpp:25` | `void* DictType::ReturnNew(void*) const` |
| `TOD1/DictType.cpp:31` | `void DictType::Delete(char*)` |
| `TOD1/DictType.cpp:36` | `void DictType::Clone(int*, int*)` |
| `TOD1/DictType.cpp:41` | `String& DictType::PrintFormattedValue(String& outstr, void*, int) const` |
| `TOD1/DictType.cpp:47` | `int DictType::MakeFromString(char*, void*) const` |
| `TOD1/DictType.cpp:53` | `int DictType::CopyNoAllocate(char*, char*)` |
| `TOD1/DictType.cpp:59` | `int DictType::CopyAndAllocate(char*, char*)` |
| `TOD1/DictType.cpp:65` | `bool DictType::NotEqualTo(void*, void*) const` |
| `TOD1/DictType.cpp:71` | `void DictType::ParseOperationString(const char* const operation, int* outopid, DataType** outopresty` |
| `TOD1/DictType.cpp:76` | `void DictType::PerformOperation(int operationId, void* params) const` |
| `TOD1/DictType.cpp:81` | `char DictType::IsReferenced(int, int)` |
| `TOD1/DieselPowerSound.cpp:27` | `DieselPower::DieselPower()` |
| `TOD1/DumpTable.cpp:120` | `void DumpTableDescription::DumpContents(String& outstr, const int a2, const int a3, const int a4, co` |
| `TOD1/DynamicSurroundGeometry.cpp:10` | `DynamicSurroundGeometry::DynamicSurroundGeometry() : Node(NODE_MASK_QUADTREE)` |
| `TOD1/DynamicSurroundGeometry.cpp:16` | `DynamicSurroundGeometry::~DynamicSurroundGeometry()` |
| `TOD1/DynamicSurroundGeometry.cpp:262` | `void DynamicSurroundGeometry::_8FA270(int32_t* _this)` |
| `TOD1/EditorCamera.cpp:62` | `void EditorCamera::Update()` |
| `TOD1/File.cpp:307` | `int FileBuffer::_scanf(FileBuffer* _f, const char* _format, ...)` |
| `TOD1/File.cpp:331` | `int FileBuffer::_scanf_impl(char* format, int* outArgs)` |
| `TOD1/File.cpp:1512` | `void FileBuffer::DeleteAllFilesInFolder(const char* const foldername)` |
| `TOD1/File.cpp:1798` | `int IFile::_scanf_impl(char* format, int* outArgs)` |
| `TOD1/Font.cpp:50` | `void Font::CreateBakedFont(const GlyphInfo& GlyphsInfo)` |
| `TOD1/Font.cpp:114` | `void Font::GetTextDimensions(Vector4f& outDimensions, const char* const text, const float spriteSize` |
| `TOD1/Font.cpp:119` | `void Font::GetTextDimensions_A(Vector4f& outDimensions, const uint16_t* text, const float scaleX) co` |
| `TOD1/Font.cpp:134` | `void Font::DrawText(FrameBuffer* fb, const uint16_t* text, const Vector2f& a3, const Vector2f& pos, ` |
| `TOD1/Font.cpp:139` | `void Font::MakeCharactersMap(GlyphInfo& GlyphsInfo)` |
| `TOD1/FontAsset.cpp:62` | `void FontAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtrk)` |
| `TOD1/FragmentAsset.cpp:89` | `void FragmentAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtr)` |
| `TOD1/FragmentAsset.cpp:245` | `uint32_t* FragmentAsset::FragmentInfo::FindFirstNode()` |
| `TOD1/FrameBuffer.cpp:56` | `void FrameBuffer::_436BF0()` |
| `TOD1/GeometryEffect.cpp:65` | `void GeometryEffect::KillAllEffects_Impl(const Effect* effect)` |
| `TOD1/GfxInternal.cpp:148` | `void GfxInternal::CallSceneCallback()` |
| `TOD1/GfxInternal.cpp:254` | `void GfxInternal::ExecuteRenderBuffer(int a1, int a2, int a3)` |
| `TOD1/GfxInternal.cpp:281` | `FrameBuffer* GfxInternal::_41F8F0(FrameBuffer* fb, unsigned int index)` |
| `TOD1/GfxInternal_Dx9.cpp:868` | `void GfxInternal_Dx9::RenderTexturedQuad2D_4(const Texture& texure, const Vector2<float>&, const Vec` |
| `TOD1/GfxInternal_Dx9.cpp:873` | `void GfxInternal_Dx9::RenderTexturedQuad_3(const Texture*, const Vector3<float>&, const Vector3<floa` |
| `TOD1/GfxInternal_Dx9.cpp:959` | `void GfxInternal_Dx9::RenderMeshBuffer(const MeshBuffer_Dx9* meshbuffer)` |
| `TOD1/GfxInternal_Dx9.cpp:966` | `void GfxInternal_Dx9::RenderMeshColorBuffer(const void* meshcolorbuffer)` |
| `TOD1/GfxInternal_Dx9.cpp:1008` | `void GfxInternal_Dx9::RenderParticle(const Vector3f& pos)` |
| `TOD1/GfxInternal_Dx9.cpp:1099` | `void GfxInternal_Dx9::DrawVignette(const Texture*, const Vector3<float>&, float, float, float)` |
| `TOD1/GfxInternal_Dx9.cpp:1571` | `void GfxInternal_Dx9::RenderText(const Vector2<float>&, const Vector2<float>&, const Vector2<float>&` |
| `TOD1/GfxInternal_Dx9.cpp:1576` | `void GfxInternal_Dx9::RenderText2(const Vector2<float>&, const Vector2<float>&, const Vector2<float>` |
| `TOD1/GfxInternal_Dx9.cpp:1605` | `void GfxInternal_Dx9::SetBoneMatrix(const unsigned int index, const DirectX::XMMATRIX& mat)` |
| `TOD1/GfxInternal_Dx9.cpp:1879` | `void GfxInternal_Dx9::DrawNoise(const Texture*, const float opacity, const unsigned int blend)` |
| `TOD1/GfxInternal_Dx9.cpp:1957` | `void GfxInternal_Dx9::DrawLightBleeding(const float clr)` |
| `TOD1/GfxInternal_Dx9.cpp:2102` | `void GfxInternal_Dx9::ToggleLight(Light_Properties* l, const bool enabled)` |
| `TOD1/GfxInternal_Dx9.cpp:2146` | `void GfxInternal_Dx9::_44E680(const DirectX::XMMATRIX*, Vector2<float>*, unsigned int*)` |
| `TOD1/GfxInternal_Dx9.cpp:2556` | `GfxInternal_Dx9::RenderProperties::RenderProperties(const RenderProperties& rhs)` |
| `TOD1/IndexBuffer.cpp:131` | `void IndexBuffer::CreateFromAssetData(void* asset)` |
| `TOD1/KapowEngineClass.cpp:142` | `void KapowEngineClass::Init(LPSTR, int, const char* configFileName, signed int iconResId)` |
| `TOD1/KapowEngineClass.cpp:820` | `void KapowEngineClass::CreateProbes()` |
| `TOD1/KapowEngineClass.cpp:975` | `void ConfigVariables::ParseVariablesFile(FileBuffer* file, bool configvariables)` |
| `TOD1/LensFlare.cpp:148` | `void LensFlare::Render(FrameBuffer* fb, const Vector2f& leftTop, const Vector2f& bottomRight, const ` |
| `TOD1/Light.cpp:109` | `void Light::LightsList::AddLightToList(Light* light)` |
| `TOD1/Light.cpp:336` | `Light::LightsList::LightsList()` |
| `TOD1/Light.cpp:347` | `void Light::LightsList::RemoveLight(Light* light)` |
| `TOD1/Light.cpp:369` | `void Light::LightsList::SetRange(const Vector4f& lightPos, const float range) const` |
| `TOD1/ListType.cpp:22` | `int ListType::GetSize(int*, int*)` |
| `TOD1/ListType.cpp:28` | `void* ListType::ReturnNew(void*) const` |
| `TOD1/ListType.cpp:34` | `void ListType::Delete(char*)` |
| `TOD1/ListType.cpp:39` | `void ListType::Clone(int*, int*)` |
| `TOD1/ListType.cpp:44` | `String& ListType::PrintFormattedValue(String& outstr, void*, int) const` |
| `TOD1/ListType.cpp:50` | `int ListType::MakeFromString(char*, void*) const` |
| `TOD1/ListType.cpp:56` | `int ListType::CopyNoAllocate(char*, char*)` |
| `TOD1/ListType.cpp:62` | `int ListType::CopyAndAllocate(char*, char*)` |
| `TOD1/ListType.cpp:68` | `int ListType::AsString(char*, String&, int)` |
| `TOD1/ListType.cpp:74` | `int ListType::stub12(char*, char*, int*)` |
| `TOD1/ListType.cpp:80` | `bool ListType::NotEqualTo(void*, void*) const` |
| `TOD1/ListType.cpp:86` | `void ListType::ParseOperationString(const char* const operation, int* outopid, DataType** outopresty` |
| `TOD1/ListType.cpp:91` | `void ListType::PerformOperation(int operationId, void* params) const` |
| `TOD1/ListType.cpp:96` | `char ListType::IsReferenced(int, int)` |
| `TOD1/LoadScreenInfo.cpp:61` | `void LoadScreenInfo::Show(Node* topNode)` |
| `TOD1/MemoryCards.cpp:301` | `bool MemoryCards::UnPrepareCardForSavegames_Impl(unsigned int memcardind)` |
| `TOD1/MeshBuffer.cpp:3` | `MeshBuffer::MeshBuffer(Mesh* mutablemesh, const int a2)` |
| `TOD1/MeshBuffer.cpp:25` | `void MeshBuffer::FillFromMesh(const Mesh& mutablemesh, const int a2)` |
| `TOD1/MeshBuffer_Dx9.cpp:23` | `void MeshBuffer_Dx9::SWSkin()` |
| `TOD1/MeshColorAsset.cpp:5` | `MeshColorAsset::MeshColorAsset() : Asset(false)` |
| `TOD1/MeshColorAsset.cpp:11` | `MeshColorAsset::~MeshColorAsset()` |
| `TOD1/MockupBox.cpp:118` | `MockupBox::~MockupBox()` |
| `TOD1/MockupBox.cpp:134` | `void MockupBox::Instantiate()` |
| `TOD1/MockupBox.cpp:145` | `void MockupBox::Render()` |
| `TOD1/MockupBox.cpp:159` | `char MockupBox::ProcessCollision(int, int)` |
| `TOD1/MockupBox.cpp:165` | `float MockupBox::_8F8650(int, int)` |
| `TOD1/MockupBox.cpp:178` | `void MockupBox::nullsub_3(int)` |
| `TOD1/Model.cpp:13` | `Model::Model() : Node(NODE_MASK_POSITION \| NODE_MASK_QUADTREE \| NODE_MASK_FRAGMENT)` |
| `TOD1/Model.cpp:19` | `Model::~Model()` |
| `TOD1/Model.cpp:91` | `void Model::SetModelAsset(Model* model)` |
| `TOD1/Model.cpp:252` | `const int Model::GetNumberOfTextureSets() const` |
| `TOD1/Model.cpp:364` | `void Model::SetPivotHideList(int* list)` |
| `TOD1/Model.cpp:371` | `const int* Model::GetPivotHideList()` |
| `TOD1/Model.cpp:404` | `void Model::GetPivotRelativePos_Impl(Vector4f& outPos, const unsigned int pivotId) const` |
| `TOD1/ModelAsset.cpp:70` | `void ModelAsset::GetPivotMatrix(DirectX::XMMATRIX& outMat, const int pivotIndex) const` |
| `TOD1/ModelAsset.cpp:81` | `void ModelAsset::CalculateBounds()` |
| `TOD1/ModelAsset.cpp:225` | `void ModelAsset::_856E60()` |
| `TOD1/ModelAsset.cpp:230` | `ModelAsset::Mesh::Mesh()` |
| `TOD1/ModelAsset.cpp:236` | `ModelAsset::Mesh::Mesh(const Mesh& rhs)` |
| `TOD1/ModelAsset.cpp:242` | `ModelAsset::Mesh::~Mesh()` |
| `TOD1/MotionLayer.cpp:97` | `void MotionLayer::UpdatePivotValues()` |
| `TOD1/MotionLayer.cpp:102` | `void MotionLayer::UseAbsoluteEndValues_Impl()` |
| `TOD1/MotionLayer.cpp:107` | `void MotionLayer::UseAbsoluteStartValues_Impl()` |
| `TOD1/MoviePlayer.cpp:429` | `void MoviePlayer::FrameInfo::ProcessFrame(FrameBuffer* fb)` |
| `TOD1/Navigator.cpp:110` | `void Navigator::GetNextTarget(Vector4f& position)` |
| `TOD1/Navigator.cpp:119` | `const Vector4f& Navigator::CheckObstacle(const Vector4f& position)` |
| `TOD1/Navigator.cpp:205` | `bool Navigator::ShouldTurn(const Vector4f& position) const` |
| `TOD1/Navigator.cpp:612` | `void Navigator::SetWayPointPath_Impl(Node* waypoint, const bool looping, const bool a3, const int fi` |
| `TOD1/Navigator.cpp:638` | `//  NOTE: this code pretty much doesn't work, since 'FindNearestSignPost' method has no code.` |
| `TOD1/Node.cpp:50` | `void NodeMatrix::ApplyMatrixFromQuadTree()` |
| `TOD1/Node.cpp:112` | `Node* Node::FindNode(const char* nodeName)` |
| `TOD1/Node.cpp:147` | `Node* Node::FindNodeSlowRecursive(const char* const nodeName)` |
| `TOD1/Node.cpp:601` | `void Node::SetAndUpdateChildrenAuxQuadTree(AuxQuadTree* qdtree)` |
| `TOD1/Node.cpp:997` | `void Node::MoveLocal_Impl(const Vector4f& pos)` |
| `TOD1/Node.cpp:1303` | `void Node::GetContactRegion(int* args) const` |
| `TOD1/Node.cpp:1569` | `void Node::SetOrientation(const Orientation& orient)` |
| `TOD1/Node.cpp:1660` | `void Node::ResolveObjectUsingProbe_Impl(const Node* node, int* a1, CollisionProbe* probe)` |
| `TOD1/Node.cpp:1670` | `void Node::ResolveObject_Impl(const Node* node, const int a2)` |
| `TOD1/Node.cpp:1718` | `void Node::_88D230(const int a1)` |
| `TOD1/Node.cpp:1723` | `void Node::GetAllUniqueIds(std::vector<Utils::UniqueId>& outList) const` |
| `TOD1/Node.cpp:1822` | `void Node::_88C300()` |
| `TOD1/Node.cpp:1881` | `Node::Node(unsigned char allocationBitmask)` |
| `TOD1/Node.cpp:2021` | `void Node::SetOrient(const Orientation& orient)` |
| `TOD1/Node.cpp:2052` | `void Node::SetParent(const Node* parent)` |
| `TOD1/Node.cpp:2116` | `void Node::SetPos(const Vector4f& newpos)` |
| `TOD1/Node.cpp:2234` | `void Node::_88E6A0(Node* node)` |
| `TOD1/Node.cpp:2286` | `void Node::TriggerGlobalScript(int scriptId, void* args)` |
| `TOD1/Node.cpp:2306` | `void Node::_88C310(CameraMatrix* cammat)` |
| `TOD1/Node.cpp:2550` | `Orientation* NodePosition::GetWorldRotation(Orientation* rot)` |
| `TOD1/OverdoseVehicle.cpp:545` | `void OverdoseVehicle::UpdateSuspension(const float a1, const Vector4f& a2)` |
| `TOD1/OverdoseVehicle.cpp:560` | `void OverdoseVehicle::CalculateUpVector(Vector4f& outVec)` |
| `TOD1/OverdoseVehicle.cpp:565` | `void OverdoseVehicle::ConvertForth()` |
| `TOD1/OverdoseVehicle.cpp:570` | `void OverdoseVehicle::CheckGroundContact()` |
| `TOD1/OverdoseVehicle.cpp:575` | `void OverdoseVehicle::CheckWheel_Impl(const Vector4f& a1, const Vector4f& a2, const unsigned int whe` |
| `TOD1/ParticleSystem.cpp:54` | `void ParticleSystem::SpawnWithEmitter()` |
| `TOD1/ParticleSystem.cpp:208` | `const float ParticleSystem::GetParticleGravity() const` |
| `TOD1/ParticleSystem.cpp:214` | `void ParticleSystem::SetParticleGravity(const float gravity)` |
| `TOD1/ParticleSystem.cpp:247` | `void ParticleSystem::KillDefault(int* args)` |
| `TOD1/ParticleSystem.cpp:257` | `void ParticleSystem::KillEmitters(const bool onlyUnloaded, const bool onlyEffects)` |
| `TOD1/ParticleSystem.cpp:461` | `ParticleSystemInfo::ParticleSystemInfo()` |
| `TOD1/PhysSystem.cpp:70` | `void PhysSystem::AccountWindAndGravity()` |
| `TOD1/PhysSystem.cpp:75` | `void PhysSystem::AccountForDamping(const float timePassed)` |
| `TOD1/PhysSystem.cpp:80` | `void PhysSystem::_930D30()` |
| `TOD1/PhysSystem.cpp:85` | `void PhysSystem::_930FA0()` |
| `TOD1/Placeholder.cpp:116` | `void PlaceHolder::SetCollisionPivotFromModelRes()` |
| `TOD1/Progress.cpp:26` | `void Progress::UpdateProgress(float time, bool unk)` |
| `TOD1/QuaternionType.cpp:99` | `void QuaternionType::CallSetterFunction(const void* data, Node* callerNode, EntitySetterFunction set` |
| `TOD1/QuaternionType.cpp:294` | `void QuaternionType::PerformOperation(int operationId, void* params) const` |
| `TOD1/RigidBody.cpp:12` | `RigidBody::RigidBody() : Node(NODE_MASK_EMPTY)` |
| `TOD1/RigidBody.cpp:130` | `void RigidBody::SetAngularVelocity(const Vector4f& pseed)` |
| `TOD1/RigidBody.cpp:158` | `void RigidBody::TestAndResolveCollision(int* args)` |
| `TOD1/RigidBody.cpp:219` | `void RigidBody::SetEllipsoidInertialMatrix_Impl(const Vector4f& pos)` |
| `TOD1/RigidBody.cpp:224` | `void RigidBody::SetBoxInertialMatrix_Impl(const Vector4f& pos)` |
| `TOD1/Scene.cpp:245` | `void Scene::Update()` |
| `TOD1/Scene.cpp:356` | `void Scene::ReleaseQuadTreeAndRenderlist()` |
| `TOD1/Scene.cpp:471` | `void Scene::ProfileMemory(const int)` |
| `TOD1/Scene.cpp:495` | `void Scene::_895F50()` |
| `TOD1/Scene.cpp:601` | `void Scene::InstantiateAssetsToLists()` |
| `TOD1/Scene.cpp:747` | `void Scene::LoadMap(const unsigned int blockind, Node* foldernode)` |
| `TOD1/Scene.cpp:978` | `void Scene::UnloadLoadedFolders()` |
| `TOD1/Scene.cpp:1139` | `void Scene::Load(const char* sceneName)` |
| `TOD1/Scene.cpp:1335` | `void Scene::AllocateRewindBuffer()` |
| `TOD1/Scene.cpp:1363` | `void Scene::BuildSceneTree()` |
| `TOD1/Scene.cpp:1388` | `void Scene::ResetRewindBuffer(bool)` |
| `TOD1/Scene.cpp:1393` | `void Scene::_896BA0()` |
| `TOD1/SceneSaveLoad.cpp:24` | `void SceneSaveLoad::_874940()` |
| `TOD1/SceneSaveLoad.cpp:35` | `bool SceneSaveLoad::LoadSaveSummaryToBuffer(SavePoint* savepoint, SaveInfo* saveinfo)` |
| `TOD1/SceneSaveLoad.cpp:120` | `bool SceneSaveLoad::LoadSavePointData(class SavePoint* sp, EntityType* ent, class Node* readFinished` |
| `TOD1/SceneSaveLoad.cpp:126` | `bool SceneSaveLoad::ResetGame(Node** loadedBlocksArray)` |
| `TOD1/ScriptDatabase.cpp:1018` | `void LoadScripts()` |
| `TOD1/ScriptDatabase.cpp:2571` | `bool Scriptbaked::_48A1B0(Node* a2, const int32_t scriptId, uint8_t* args)` |
| `TOD1/ScriptDatabase.cpp:2766` | `bool Scriptbaked::_48A7E0(Node* node, int scriptId, void* args)` |
| `TOD1/ScriptThread.cpp:366` | `void ScriptThread::DumpState(String& outString) const` |
| `TOD1/Shadow.cpp:62` | `void Shadow::Render()` |
| `TOD1/SignPost.cpp:20` | `SignPost::~SignPost()` |
| `TOD1/SignPost.cpp:31` | `void SignPost::SetConnections(void* args)` |
| `TOD1/SkyBox.cpp:61` | `void SkyBox::Render()` |
| `TOD1/SkyBox.cpp:75` | `void SkyBox::CreateStaticMesh() const` |
| `TOD1/SoundEmitter.cpp:271` | `void SoundEmitter::PlaySlot_Impl(SoundSlot* soundslot, const int stopCommand)` |
| `TOD1/SoundEmitter.cpp:276` | `void SoundEmitter::PlayEmitter_Impl(SoundSlot* soundslot, const int stopCommand)` |
| `TOD1/SoundFile.cpp:52` | `void SoundFile::CopySoundPropertiesFromStreamedWav_1()` |
| `TOD1/SoundSlot.cpp:569` | `void SoundSlot::Play_Impl(const Vector4f& pos)` |
| `TOD1/StaticLighting.cpp:11` | `StaticLighting::~StaticLighting()` |
| `TOD1/StaticLighting.cpp:252` | `Node* StaticLighting::_8A6EB0()` |
| `TOD1/StaticLighting.cpp:258` | `void StaticLighting::_8A6E10(Node*, Node*)` |
| `TOD1/StreamedSoundBuffer.cpp:19` | `StreamedSoundBuffer::StreamedSoundBuffer(SoundFile* sndfile, int, int, int, char, char)` |
| `TOD1/StreamedSoundBuffer.cpp:25` | `StreamedSoundBuffer::StreamedSoundBuffer(bool a2, unsigned int totalchunks, int channels, unsigned i` |
| `TOD1/StreamedSoundBuffer.cpp:99` | `void StreamedSoundBuffer::_440850(int)` |
| `TOD1/StreamedSoundBuffer.cpp:304` | `void StreamedSoundBuffer::_443990(int, int*)` |
| `TOD1/StreamedSoundBuffer.cpp:309` | `Vector4f* StreamedSoundBuffer::_4439E0(Vector4f*, int)` |
| `TOD1/StreamedSoundBuffer.cpp:653` | `StreamBuffer::~StreamBuffer()` |
| `TOD1/StreamedSoundBuffers.cpp:107` | `StreamedSoundBuffers::StreamedSoundBuffers(char channels, int sampleRate)` |
| `TOD1/StreamedSoundBuffers.cpp:269` | `void StreamedSoundBuffers::InitDieselPower()` |
| `TOD1/StreamedSoundBuffers.cpp:320` | `HRESULT StreamedSoundBuffers::CreateSoundBuffer(DSBUFFERDESC* bufferDesc)` |
| `TOD1/StreamedSoundBuffers.cpp:459` | `void StreamedSoundBuffers::SetListener3DPos(const Vector4f& pos)` |
| `TOD1/StreamedSoundBuffers.cpp:486` | `void StreamedSoundBuffers::SetListener3DOrientation(const Orientation& orient)` |
| `TOD1/StreamedSoundBuffers.cpp:501` | `void StreamedSoundBuffers::UpdateSoundBuffers()` |
| `TOD1/StreamedWAV.cpp:219` | `int StreamedWAV::ReadNextPiece(const bool flushbuffers)` |
| `TOD1/Surface.cpp:92` | `void Surface::ConvertColorsToPS2()` |
| `TOD1/Surface.cpp:121` | `void Surface::ScaleImage(const unsigned int width, const unsigned int height)` |
| `TOD1/SurroundGeometry.cpp:12` | `SurroundGeometry::SurroundGeometry() : Node(NODE_MASK_QUADTREE)` |
| `TOD1/SurroundGeometry.cpp:23` | `void SurroundGeometry::Instantiate()` |
| `TOD1/SurroundGeometry.cpp:29` | `void SurroundGeometry::Render()` |
| `TOD1/TextBox.cpp:319` | `void TextBox::ParseFormattedText(const unsigned short* text, unsigned short* outText, const size_t m` |
| `TOD1/TextBox.cpp:657` | `void TextBox::SetTextSlotIndexList(int* args)` |
| `TOD1/TextureAsset.cpp:69` | `void TextureAsset::stub5(int)` |
| `TOD1/TextureAsset.cpp:90` | `void TextureAsset::ApplyAssetData(CompiledAssetInfo* assetdata)` |
| `TOD1/Track.cpp:137` | `const float Track::UpdateTracking_Internal(TrackingData* outData, const float timeScale)` |
| `TOD1/Track.cpp:168` | `Node* Track::GetNextFrameNode_Impl(Node* trackpoint, const int, const bool) const` |
| `TOD1/TrackPoint.cpp:22` | `char TrackPoint::ProcessCollision(int, int)` |
| `TOD1/TransactionBuffer.cpp:37` | `int TransactionBuffer::DeleteChangesInBlocks(const int index, const int oldSize, const int blockMask` |

## Full checklist

Every TODO line, grouped by file. Tick `- [x]` as each item is implemented or resolved (a resolved comment should also be removed from the source — this list is a snapshot, not generated on every build).

### `TOD1/AnimLayer.cpp` (3)

- [ ] L757 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L822 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L869 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/AnimLayer.h` (1)

- [ ] L211: `void                        GetGamePivotPos(Vector4f& outPos) const;    //  @901730 //  TODO: the argument could be a vec3f since disassembly is explicit about it.`

### `TOD1/AnimationAsset.cpp` (1)

- [ ] L85 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/AssetManager.cpp` (12)

- [ ] L183: `// TODO: check if this is correct.`
- [ ] L216 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L226: `// TODO: what this does exactly?`
- [ ] L590 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L630 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L711: `//resourceDataBuffer = (char*)MemoryManager::AllocateByType(RENDERLIST, maximumAssetSize);    //  TODO: uncomment, once BestFit allocator is done.`
- [ ] L753: `Asset::Instantiate(&compasset, (Asset*)resourcesInfoBuffer);    //  TODO: this needs more reversing so as below calls.`
- [ ] L893 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L940: `//  TODO: another call here, with unknown purpose for now.`
- [ ] L951 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1064 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1516 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/AssetManager.h` (1)

- [ ] L50: `//  TODO: might be not related to asset exactly, possible name 'MultiPartStream'. This supports multiple 'caret' positions.`

### `TOD1/AuxQuadTree.cpp` (14)

- [ ] L33 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L81 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L155 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L165: `// TODO: ...`
- [ ] L179 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L188 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L193 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L199 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L205 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L211 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L223 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L229 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L235 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L241 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/AuxQuadTree.h` (1)

- [ ] L7: `//  TODO: merge this class into 'QuadTree.h'! This is a mess!`

### `TOD1/BaseAsset.cpp` (1)

- [ ] L163 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/BaseAsset.h` (2)

- [ ] L9: `//  TODO: move this somewhere.`
- [ ] L10: `//  TODO: make this a template?`

### `TOD1/BestFitAllocator.cpp` (1)

- [ ] L214 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/BinkWrapper.h` (7)

- [ ] L249 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L256 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L263 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L269 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L275 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L288 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L294 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/BuiltinType.cpp` (5)

- [ ] L268 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L273 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L407: `*arg = new char[6]; // TODO: who deletes this?`
- [ ] L584 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L784 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Bullet.cpp` (3)

- [ ] L10 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L22 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L106 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Camera.cpp` (2)

- [ ] L159 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L251 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Character.cpp` (6)

- [ ] L15 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L21 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L27 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L38 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L662 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L667 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/CharacterPlaceholder.h` (1)

- [ ] L187 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Cloth.cpp` (3)

- [ ] L76 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L102 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L179 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/CollisionBox.h` (1)

- [ ] L10 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/CollisionProbe.cpp` (6)

- [ ] L128 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L131: `//  TODO: type of 'ClosestCollisionVolume' is unknown for now.`
- [ ] L170 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L226 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L241 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L355 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/DataType.cpp` (1)

- [ ] L264: `return digitsread; // TODO: check this.`

### `TOD1/DecalManager.cpp` (2)

- [ ] L114 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L119 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Defragmentator.cpp` (1)

- [ ] L182 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/DictType.cpp` (12)

- [ ] L19 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L25 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L31 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L36 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L41 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L47 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L53 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L59 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L65 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L71 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L76 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L81 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/DieselPowerSound.cpp` (1)

- [ ] L27 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/DieselPowerSound.h` (1)

- [ ] L59: `// TODO: complete these methods. There are 69 of them. Nice.`

### `TOD1/DumpTable.cpp` (1)

- [ ] L120 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/DynamicSurroundGeometry.cpp` (3)

- [ ] L10 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L16 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L262 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/EditorCamera.cpp` (1)

- [ ] L62 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/File.cpp` (6)

- [ ] L307 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L331 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1512 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1540: `// ZipArch::SlotInfo[slotId]._f4 = 15; // TODO: reserve space?`
- [ ] L1551: `unsigned char EndOfCentralDirectoryRecord[20] = {}; // TODO: maybe this can become actual struct from ZIP library.`
- [ ] L1798 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Font.cpp` (6)

- [ ] L50 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L114 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L119 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L134 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L139 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L176: `// TODO: ...`

### `TOD1/FontAsset.cpp` (1)

- [ ] L62 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/FragmentAsset.cpp` (2)

- [ ] L89 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L245 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/FrameBuffer.cpp` (2)

- [ ] L26: `//  TODO: make this right.`
- [ ] L56 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/GeometryEffect.cpp` (2)

- [ ] L65 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L68: `//  TODO: not sure about 'effect' type.`

### `TOD1/GfxInternal.cpp` (3)

- [ ] L148 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L254 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L281 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/GfxInternal.h` (1)

- [ ] L17: `//  TODO: move this somewhere else.`

### `TOD1/GfxInternal_Dx9.cpp` (17)

- [ ] L541: `// TODO: display modes are hardcoded, maybe add option to change it?`
- [ ] L868 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L873 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L959 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L966 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1008 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1015: `//  TODO: ...`
- [ ] L1099 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1571 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1576 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1605 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1608: `//  TODO: my best guess`
- [ ] L1879 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1957 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L2102 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L2146 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L2556 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Globals.h` (1)

- [ ] L4: `//  TODO: get rid of this stuff!`

### `TOD1/IndexBuffer.cpp` (1)

- [ ] L131 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/InputGameController.cpp` (2)

- [ ] L129: `// TODO: these parameters are NOT what they are in exe.`
- [ ] L623: `// TODO: poll device buttons and axis rotations and fill in structures.`

### `TOD1/KapowEngineClass.cpp` (11)

- [ ] L142 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L327: `// TODO: we probably want to control how many of save slots are available.`
- [ ] L507: `// TODO: what is this?`
- [ ] L820 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L975 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L998: `// TODO: curly brackets are somehow used, haven't figured out how yet...`
- [ ] L1123: `// TODO: bounds check.`
- [ ] L1140: `// TODO: bounds check.`
- [ ] L1157: `// TODO: bounds check.`
- [ ] L1174: `// TODO: bounds check.`
- [ ] L1191: `// TODO: bounds check.`

### `TOD1/KapowEngineClass.h` (2)

- [ ] L99: `Vector4f   m_Background; // TODO: better name?`
- [ ] L152: `// TODO: move this to 'CollMat'.`

### `TOD1/LensFlare.cpp` (1)

- [ ] L148 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Light.cpp` (9)

- [ ] L109 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L124: `m_StaticLights.clear(); //  TODO: not sure if this will just set 'size' to zero.`
- [ ] L125: `//  TODO: for all Scene children set some bit value. Don't know what that bit does right now, but seen it being set many times. Could be 'HasLighting' or something.`
- [ ] L138: `//  TODO: once again, for all Scene children set some bit value.`
- [ ] L336 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L342: `//  TODO: allocate space for something.`
- [ ] L343: `m_QuadTreeRef = new int[6];  //  TODO: ctor at 0x882370.`
- [ ] L347 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L369 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/ListType.cpp` (14)

- [ ] L22 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L28 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L34 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L39 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L44 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L50 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L56 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L62 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L68 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L74 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L80 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L86 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L91 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L96 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/LoadScreenInfo.cpp` (1)

- [ ] L61 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Math.h` (1)

- [ ] L5: `//  TODO: don't really know what this function does.`

### `TOD1/MemoryCard.cpp` (1)

- [ ] L194: `return true; // TODO: even if file was not found - return true. Bug or intent?`

### `TOD1/MemoryCard.h` (1)

- [ ] L19: `// TODO: move this to 'MemoryCards' class.`

### `TOD1/MemoryCards.cpp` (1)

- [ ] L301 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/MeshBuffer.cpp` (4)

- [ ] L3 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L25 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L57: `// TODO: check coords sanity.`
- [ ] L93: `// TODO: fill max coords values here.`

### `TOD1/MeshBuffer_Dx9.cpp` (1)

- [ ] L23 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/MeshColorAsset.cpp` (2)

- [ ] L5 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L11 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/MockupBox.cpp` (8)

- [ ] L108: `field_80 = new int[5];  //  TODO: turn into struct constructor call once known.`
- [ ] L118 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L134 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L145 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L156: `// TODO: actually submit commands to render buffer.`
- [ ] L159 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L165 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L178 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Model.cpp` (9)

- [ ] L13 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L19 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L91 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L158: `//  TODO: flags...`
- [ ] L252 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L364 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L368: `//m_PivotHideList = list; // TODO: this is a struct, copy c-tor invocation here.`
- [ ] L371 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L404 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/ModelAsset.cpp` (6)

- [ ] L70 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L81 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L225 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L230 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L236 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L242 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/MotionAnimSlot.h` (1)

- [ ] L4: `//  TODO: figure out meanings for each.`

### `TOD1/MotionLayer.cpp` (3)

- [ ] L97 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L102 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L107 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/MoviePlayer.cpp` (1)

- [ ] L429 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Navigator.cpp` (7)

- [ ] L110 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L119 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L205 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L386: `//  TODO: check this! Not sure about what original code does!`
- [ ] L612 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L638 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L668: `//  TODO: no code is left. Maybe look somewhere for implementation?`

### `TOD1/Node.cpp` (27)

- [ ] L50 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L112 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L147 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L229: `//  TODO: THIS IS VERY UGLY! I don't think original code had something like this!`
- [ ] L601 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L606: `//  TODO: methods implementation for QuadTree.`
- [ ] L997 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1128: `//  TODO: find a better way.`
- [ ] L1303 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1569 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1660 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1670 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1718 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1723 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1809: `m_Id._3 = 31;   //  TODO: what is this?`
- [ ] L1822 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1881 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L2021 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L2052 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L2116 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L2183: `// TODO ...`
- [ ] L2234 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L2286 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L2294: `//  TODO: THIS IS VERY UGLY! I don't think original code had something like this!`
- [ ] L2306 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L2550 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L2556: `//  TODO: convert rotation vector from world matrix to quaternion.`

### `TOD1/OverdoseVehicle.cpp` (5)

- [ ] L545 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L560 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L565 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L570 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L575 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/OverdoseVehicle.h` (1)

- [ ] L170: `//  TODO: uncomment, once vectors's sizes are consistent.`

### `TOD1/ParticleSystem.cpp` (9)

- [ ] L31: `//  TODO: make quaternion from 2 vectors.`
- [ ] L54 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L284 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L294 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L425: `//  TODO: check this!`
- [ ] L498 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L509: `//  m_BirthRateVariation =  //  TODO: encode value from float to char.`
- [ ] L525: `//m_TumbleSpeed =   //  TODO: encode value from float to char.`
- [ ] L529: `//m_EmitterRadius =     //  TODO: encode value from float to char.`

### `TOD1/PhysSystem.cpp` (4)

- [ ] L70 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L75 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L80 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L85 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Placeholder.cpp` (1)

- [ ] L116 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Platform.h` (1)

- [ ] L107: `// TODO: this stuff is not supposed to be here, but no appropriate namespace exists right now.`

### `TOD1/Progress.cpp` (1)

- [ ] L26 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/QuaternionType.cpp` (5)

- [ ] L90: `//  TODO: this is ridiculous!`
- [ ] L99 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L294 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L442: `// TODO: ...`
- [ ] L447: `// TODO: ...`

### `TOD1/RenderList.h` (1)

- [ ] L176: `//  TODO: unoptimised variant. In most cases we know how much parameters are being submitted, re-write and take it into account.`

### `TOD1/RigidBody.cpp` (5)

- [ ] L12 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L130 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L158 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L219 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L224 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Scene.cpp` (14)

- [ ] L245 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L327: `DynamicSurroundGeometry::_8FA270(DynamicSurroundGeometry::_A3E0DC); //  TODO: convert to object method once complete.`
- [ ] L356 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L471 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L475: `// TODO: calls profiler method of MemoryManager class.`
- [ ] L495 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L601 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L747 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L978 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1139 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1335 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1363 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1388 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1393 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/SceneSaveLoad.cpp` (6)

- [ ] L24 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L35 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L107: `// TODO: complete this!`
- [ ] L120 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L126 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L274: `//  TODO: not sure if this is correct way.`

### `TOD1/SceneSaveLoad.h` (2)

- [ ] L30: `unsigned int m_BuffersCount; // TODO: or maybe 'BlocksCount' - how many 'blocks' are there. Default is 6, original code only reads 6 of these.`
- [ ] L34: `unsigned int m_BuffersOffsets[7]; // TODO: blocks id's or smth, dunno.`

### `TOD1/ScriptDatabase.cpp` (5)

- [ ] L1018 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L1610: `//  TODO: probably, these should be moved on top of this source file, only call actual Create functions here.`
- [ ] L2571 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L2766 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L2939: `//  TODO: int32_t -> uint32_t!`

### `TOD1/ScriptDatabase.h` (1)

- [ ] L212: `extern void* GlobalScriptsArray[410]; // @A3B7A4 // TODO: this could be just a global 'scripts space' where mixed objects are contained.`

### `TOD1/ScriptThread.cpp` (1)

- [ ] L366 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Shadow.cpp` (1)

- [ ] L62 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/SignPost.cpp` (2)

- [ ] L20 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L31 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/SkyBox.cpp` (2)

- [ ] L61 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L75 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/SoundEmitter.cpp` (2)

- [ ] L271 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L276 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/SoundFile.cpp` (1)

- [ ] L52 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/SoundSlot.cpp` (2)

- [ ] L108: `//  TODO: !`
- [ ] L569 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/StackBasedSubAllocator.cpp` (1)

- [ ] L98: `// TODO: maybe this function should have return type?`

### `TOD1/StaticLighting.cpp` (3)

- [ ] L11 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L252 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L258 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/StreamedSoundBuffer.cpp` (8)

- [ ] L19 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L25 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L99 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L215: `Pan = (uint32_t)(pan * 20.f);   //  TODO: __FYL2X__(pan, lg10(2)) * 20`
- [ ] L224: `Pan = (uint32_t)(pan * 20.f);   //  TODO: __FYL2X__(pan, lg10(2)) * 20`
- [ ] L304 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L309 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L653 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/StreamedSoundBuffers.cpp` (8)

- [ ] L107 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L269 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L320 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L459 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L486 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L489: `// TODO: hell no, too many calculations here. Will do later...`
- [ ] L501 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L504: `// TODO: SoundBuffer class is not fully researched yet, so no implementation for now...`

### `TOD1/StreamedSoundBuffers.h` (1)

- [ ] L36: `// TODO: redo this class.`

### `TOD1/StreamedWAV.cpp` (2)

- [ ] L219 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L343: `// TODO: what is this tag?`

### `TOD1/Surface.cpp` (5)

- [ ] L92 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L103: `// TODO: go through 'ColorPallette' and convert colors.`
- [ ] L111: `// TODO: go through 'Canvas' and convert colors.`
- [ ] L121 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L135: `// TODO: actually do the conversion here.`

### `TOD1/SurroundGeometry.cpp` (3)

- [ ] L12 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L23 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L29 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/SurroundGeometry.h` (1)

- [ ] L22: `int field_64[320];  //  TODO: this is a struct of something, size is 32 bytes.`

### `TOD1/SystemSubAllocator.cpp` (1)

- [ ] L142: `// TODO: original code doesn't put anything to EAX. Is return type correct?`

### `TOD1/TextBox.cpp` (2)

- [ ] L319 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L657 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/TextureAsset.cpp` (2)

- [ ] L69 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L90 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/Track.cpp` (2)

- [ ] L137 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`
- [ ] L168 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/TrackPoint.cpp` (1)

- [ ] L22 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/TransactionBuffer.cpp` (1)

- [ ] L37 *(stub)*: `#pragma message(TODO_IMPLEMENTATION)`

### `TOD1/scripts/AA_chain_gun.h` (1)

- [ ] L8: `//	TODO: add members and methods to AA_chain_gun.`

### `TOD1/scripts/AA_chain_gun_AICtrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to AA_chain_gun_AICtrl.`

### `TOD1/scripts/AI_track.h` (1)

- [ ] L8: `//	TODO: add members and methods to AI_track.`

### `TOD1/scripts/AI_track_point.h` (1)

- [ ] L8: `//	TODO: add members and methods to AI_track_point.`

### `TOD1/scripts/AirVentRoot.h` (1)

- [ ] L8: `//	TODO: add members and methods to AirVentRoot.`

### `TOD1/scripts/AirVent_AICtrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to AirVent_AICtrl.`

### `TOD1/scripts/Bullet_Manager.h` (1)

- [ ] L8: `//	TODO: add members and methods to Bullet_Manager.`

### `TOD1/scripts/Character_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Character_ctrl.`

### `TOD1/scripts/ClothTextureAnimate.h` (1)

- [ ] L8: `//	TODO: add members and methods to ClothTextureAnimate.`

### `TOD1/scripts/CollisionWarning.h` (1)

- [ ] L8: `//	TODO: add members and methods to CollisionWarning.`

### `TOD1/scripts/Combo_Ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Combo_Ctrl.`

### `TOD1/scripts/Combo_Input_Ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Combo_Input_Ctrl.`

### `TOD1/scripts/Combo_Score_Field.h` (1)

- [ ] L8: `//	TODO: add members and methods to Combo_Score_Field.`

### `TOD1/scripts/Combo_Score_Field_Ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Combo_Score_Field_Ctrl.`

### `TOD1/scripts/Controller_input.h` (1)

- [ ] L8: `//	TODO: add members and methods to Controller_input.`

### `TOD1/scripts/Conveyor_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to Conveyor_root.`

### `TOD1/scripts/Database_Particle_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Particle_ID.`

### `TOD1/scripts/Database_Sound_Bullet_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Sound_Bullet_ID.`

### `TOD1/scripts/Database_Sound_CharacterMovement_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Sound_CharacterMovement_ID.`

### `TOD1/scripts/Database_Sound_Combo_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Sound_Combo_ID.`

### `TOD1/scripts/Database_Sound_DestObj_Specific_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Sound_DestObj_Specific_ID.`

### `TOD1/scripts/Database_Sound_Goodie_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Sound_Goodie_ID.`

### `TOD1/scripts/Database_Sound_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Sound_ID.`

### `TOD1/scripts/Database_Sound_Misc_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Sound_Misc_ID.`

### `TOD1/scripts/Database_Sound_Mission_Taunt_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Sound_Mission_Taunt_ID.`

### `TOD1/scripts/Database_Sound_SubMission_Taunt_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Sound_SubMission_Taunt_ID.`

### `TOD1/scripts/Database_Sound_Unique_Combo_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Sound_Unique_Combo_ID.`

### `TOD1/scripts/Database_Sound_Vehicle_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Sound_Vehicle_ID.`

### `TOD1/scripts/Database_Sound_Vehicle_Specific_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Sound_Vehicle_Specific_ID.`

### `TOD1/scripts/Database_Sound_Weapon_Specific_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to Database_Sound_Weapon_Specific_ID.`

### `TOD1/scripts/Default_Shutter.h` (1)

- [ ] L8: `//	TODO: add members and methods to Default_Shutter.`

### `TOD1/scripts/Demo_Node.h` (1)

- [ ] L8: `//	TODO: add members and methods to Demo_Node.`

### `TOD1/scripts/Destroyable_Object.h` (1)

- [ ] L8: `//	TODO: add members and methods to Destroyable_Object.`

### `TOD1/scripts/Destroyable_Object_Healthbar_Ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Destroyable_Object_Healthbar_Ctrl.`

### `TOD1/scripts/Destroyable_Object_Move_Ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Destroyable_Object_Move_Ctrl.`

### `TOD1/scripts/Destroyable_Object_Sensor.h` (1)

- [ ] L8: `//	TODO: add members and methods to Destroyable_Object_Sensor.`

### `TOD1/scripts/Destroyable_Objects_AI_Ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Destroyable_Objects_AI_Ctrl.`

### `TOD1/scripts/Destroyable_Objects_Sound_Ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Destroyable_Objects_Sound_Ctrl.`

### `TOD1/scripts/DoorRoot.h` (1)

- [ ] L8: `//	TODO: add members and methods to DoorRoot.`

### `TOD1/scripts/Door_AICtrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Door_AICtrl.`

### `TOD1/scripts/FOG_Controller.h` (1)

- [ ] L8: `//	TODO: add members and methods to FOG_Controller.`

### `TOD1/scripts/Fake_Elevator_Root.h` (1)

- [ ] L8: `//	TODO: add members and methods to Fake_Elevator_Root.`

### `TOD1/scripts/GFX_controller.h` (1)

- [ ] L8: `//	TODO: add members and methods to GFX_controller.`

### `TOD1/scripts/GateRoot.h` (1)

- [ ] L8: `//	TODO: add members and methods to GateRoot.`

### `TOD1/scripts/Gate_AICtrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Gate_AICtrl.`

### `TOD1/scripts/Goodie_Default.h` (1)

- [ ] L8: `//	TODO: add members and methods to Goodie_Default.`

### `TOD1/scripts/Gotopath_point.h` (1)

- [ ] L8: `//	TODO: add members and methods to Gotopath_point.`

### `TOD1/scripts/HUD_DPad_selector_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_DPad_selector_ctrl.`

### `TOD1/scripts/HUD_Pause_Statistics.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_Pause_Statistics.`

### `TOD1/scripts/HUD_SettingsMenu.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_SettingsMenu.`

### `TOD1/scripts/HUD_SimpleCountdown.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_SimpleCountdown.`

### `TOD1/scripts/HUD_ammo_bar.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_ammo_bar.`

### `TOD1/scripts/HUD_bracket_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_bracket_ctrl.`

### `TOD1/scripts/HUD_bracket_sub_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_bracket_sub_ctrl.`

### `TOD1/scripts/HUD_combo_meter.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_combo_meter.`

### `TOD1/scripts/HUD_combo_reaction_sign.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_combo_reaction_sign.`

### `TOD1/scripts/HUD_combo_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_combo_root.`

### `TOD1/scripts/HUD_combo_total_score_bar.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_combo_total_score_bar.`

### `TOD1/scripts/HUD_countdown.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_countdown.`

### `TOD1/scripts/HUD_debug.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_debug.`

### `TOD1/scripts/HUD_fade.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_fade.`

### `TOD1/scripts/HUD_health_bar.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_health_bar.`

### `TOD1/scripts/HUD_health_effects_bar.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_health_effects_bar.`

### `TOD1/scripts/HUD_health_trigger_watch.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_health_trigger_watch.`

### `TOD1/scripts/HUD_intermission.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_intermission.`

### `TOD1/scripts/HUD_menues.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_menues.`

### `TOD1/scripts/HUD_mission.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_mission.`

### `TOD1/scripts/HUD_objective.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_objective.`

### `TOD1/scripts/HUD_on_foot_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_on_foot_root.`

### `TOD1/scripts/HUD_overall_score.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_overall_score.`

### `TOD1/scripts/HUD_pickup_effect.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_pickup_effect.`

### `TOD1/scripts/HUD_power_up.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_power_up.`

### `TOD1/scripts/HUD_power_up_effects_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_power_up_effects_ctrl.`

### `TOD1/scripts/HUD_power_up_rewind_icon_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_power_up_rewind_icon_ctrl.`

### `TOD1/scripts/HUD_radar.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_radar.`

### `TOD1/scripts/HUD_reward_message.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_reward_message.`

### `TOD1/scripts/HUD_reward_power_up.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_reward_power_up.`

### `TOD1/scripts/HUD_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_root.`

### `TOD1/scripts/HUD_skill_counter.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_skill_counter.`

### `TOD1/scripts/HUD_text_bouncer.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_text_bouncer.`

### `TOD1/scripts/HUD_text_enlarger.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_text_enlarger.`

### `TOD1/scripts/HUD_tutorial.h` (1)

- [ ] L8: `//	TODO: add members and methods to HUD_tutorial.`

### `TOD1/scripts/Hydrant_Root.h` (1)

- [ ] L8: `//	TODO: add members and methods to Hydrant_Root.`

### `TOD1/scripts/IntroCommon.h` (1)

- [ ] L8: `//	TODO: add members and methods to IntroCommon.`

### `TOD1/scripts/IntroInputCtrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to IntroInputCtrl.`

### `TOD1/scripts/IntroMain.h` (1)

- [ ] L8: `//	TODO: add members and methods to IntroMain.`

### `TOD1/scripts/IntroStringDB.h` (1)

- [ ] L8: `//	TODO: add members and methods to IntroStringDB.`

### `TOD1/scripts/Introcutscene_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Introcutscene_ctrl.`

### `TOD1/scripts/Ladder_Root.h` (1)

- [ ] L8: `//	TODO: add members and methods to Ladder_Root.`

### `TOD1/scripts/Lever_Root.h` (1)

- [ ] L8: `//	TODO: add members and methods to Lever_Root.`

### `TOD1/scripts/LightFlashPlaceholder.h` (1)

- [ ] L8: `//	TODO: add members and methods to LightFlashPlaceholder.`

### `TOD1/scripts/LoopSoundPlaceholder.h` (1)

- [ ] L8: `//	TODO: add members and methods to LoopSoundPlaceholder.`

### `TOD1/scripts/Magnet.h` (1)

- [ ] L8: `//	TODO: add members and methods to Magnet.`

### `TOD1/scripts/MarcoDist.h` (1)

- [ ] L8: `//	TODO: add members and methods to MarcoDist.`

### `TOD1/scripts/Master_DelType.h` (1)

- [ ] L8: `//	TODO: add members and methods to Master_DelType.`

### `TOD1/scripts/Material_interaction.h` (1)

- [ ] L8: `//	TODO: add members and methods to Material_interaction.`

### `TOD1/scripts/MemoryCard.h` (1)

- [ ] L8: `//	TODO: add members and methods to MemoryCard.`

### `TOD1/scripts/MemorySummary.h` (1)

- [ ] L8: `//	TODO: add members and methods to MemorySummary.`

### `TOD1/scripts/Model_Animator.h` (1)

- [ ] L8: `//	TODO: add members and methods to Model_Animator.`

### `TOD1/scripts/Neighborhood.h` (1)

- [ ] L8: `//	TODO: add members and methods to Neighborhood.`

### `TOD1/scripts/Particle_on_Hit.h` (1)

- [ ] L8: `//	TODO: add members and methods to Particle_on_Hit.`

### `TOD1/scripts/Pathtype.h` (1)

- [ ] L8: `//	TODO: add members and methods to Pathtype.`

### `TOD1/scripts/Pedestriansystem.h` (1)

- [ ] L8: `//	TODO: add members and methods to Pedestriansystem.`

### `TOD1/scripts/Rotater.h` (1)

- [ ] L8: `//	TODO: add members and methods to Rotater.`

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

### `TOD1/scripts/TraficLight_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to TraficLight_ctrl.`

### `TOD1/scripts/Trig_disabler.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trig_disabler.`

### `TOD1/scripts/Triger_Root_Mission.h` (1)

- [ ] L8: `//	TODO: add members and methods to Triger_Root_Mission.`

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

### `TOD1/scripts/Trigger_Root_ZAP.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_Root_ZAP.`

### `TOD1/scripts/Trigger_direct.h` (1)

- [ ] L8: `//	TODO: add members and methods to Trigger_direct.`

### `TOD1/scripts/Tutorial_pc_index.h` (1)

- [ ] L8: `//	TODO: add members and methods to Tutorial_pc_index.`

### `TOD1/scripts/Tutorial_pc_index_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to Tutorial_pc_index_root.`

### `TOD1/scripts/VehicleRepulsor.h` (1)

- [ ] L8: `//	TODO: add members and methods to VehicleRepulsor.`

### `TOD1/scripts/Vehicle_sound_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to Vehicle_sound_ctrl.`

### `TOD1/scripts/animal_placeholder.h` (1)

- [ ] L8: `//	TODO: add members and methods to animal_placeholder.`

### `TOD1/scripts/barrel_catapult.h` (1)

- [ ] L8: `//	TODO: add members and methods to barrel_catapult.`

### `TOD1/scripts/barrel_respawn_manager.h` (1)

- [ ] L8: `//	TODO: add members and methods to barrel_respawn_manager.`

### `TOD1/scripts/bird_aictrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to bird_aictrl.`

### `TOD1/scripts/bird_movectrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to bird_movectrl.`

### `TOD1/scripts/bird_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to bird_root.`

### `TOD1/scripts/cache.h` (1)

- [ ] L8: `//	TODO: add members and methods to cache.`

### `TOD1/scripts/camera_basic_ai.h` (1)

- [ ] L8: `//	TODO: add members and methods to camera_basic_ai.`

### `TOD1/scripts/camera_gfx_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to camera_gfx_ctrl.`

### `TOD1/scripts/camera_move_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to camera_move_ctrl.`

### `TOD1/scripts/camera_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to camera_root.`

### `TOD1/scripts/camera_sound_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to camera_sound_ctrl.`

### `TOD1/scripts/camera_system.h` (1)

- [ ] L8: `//	TODO: add members and methods to camera_system.`

### `TOD1/scripts/car_collide.h` (1)

- [ ] L8: `//	TODO: add members and methods to car_collide.`

### `TOD1/scripts/car_move_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to car_move_ctrl.`

### `TOD1/scripts/character_Combat_Move_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_Combat_Move_ctrl.`

### `TOD1/scripts/character_Inside_vehicle_Move_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_Inside_vehicle_Move_ctrl.`

### `TOD1/scripts/character_Misc_Move_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_Misc_Move_ctrl.`

### `TOD1/scripts/character_Normal_Move_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_Normal_Move_ctrl.`

### `TOD1/scripts/character_Take_A_Hit_Move_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_Take_A_Hit_Move_ctrl.`

### `TOD1/scripts/character_Victim_Move_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_Victim_Move_ctrl.`

### `TOD1/scripts/character_action_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_action_ctrl.`

### `TOD1/scripts/character_action_ctrl_monitor.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_action_ctrl_monitor.`

### `TOD1/scripts/character_animation_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_animation_ctrl.`

### `TOD1/scripts/character_bone_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_bone_ctrl.`

### `TOD1/scripts/character_combat_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_combat_ctrl.`

### `TOD1/scripts/character_deathpose.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_deathpose.`

### `TOD1/scripts/character_deathpose_placeholder.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_deathpose_placeholder.`

### `TOD1/scripts/character_face_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_face_ctrl.`

### `TOD1/scripts/character_goodie_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_goodie_ctrl.`

### `TOD1/scripts/character_health_bar.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_health_bar.`

### `TOD1/scripts/character_navigator.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_navigator.`

### `TOD1/scripts/character_physic_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_physic_ctrl.`

### `TOD1/scripts/character_placeholder.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_placeholder.`

### `TOD1/scripts/character_player_ai.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_player_ai.`

### `TOD1/scripts/character_powerup_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_powerup_ctrl.`

### `TOD1/scripts/character_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_root.`

### `TOD1/scripts/character_sentry_ai.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_sentry_ai.`

### `TOD1/scripts/character_sentry_draw.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_sentry_draw.`

### `TOD1/scripts/character_sound_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_sound_ctrl.`

### `TOD1/scripts/character_special_Move_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_special_Move_ctrl.`

### `TOD1/scripts/character_sync_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_sync_ctrl.`

### `TOD1/scripts/character_trigger_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_trigger_ctrl.`

### `TOD1/scripts/character_weapon_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to character_weapon_ctrl.`

### `TOD1/scripts/civilian_enemies_parent.h` (1)

- [ ] L8: `//	TODO: add members and methods to civilian_enemies_parent.`

### `TOD1/scripts/common.h` (1)

- [ ] L8: `//	TODO: add members and methods to common.`

### `TOD1/scripts/common_animslot.h` (1)

- [ ] L8: `//	TODO: add members and methods to common_animslot.`

### `TOD1/scripts/common_trigger.h` (1)

- [ ] L8: `//	TODO: add members and methods to common_trigger.`

### `TOD1/scripts/cutscene_camera.h` (1)

- [ ] L8: `//	TODO: add members and methods to cutscene_camera.`

### `TOD1/scripts/cutscene_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to cutscene_ctrl.`

### `TOD1/scripts/cutscene_default_weapon.h` (1)

- [ ] L8: `//	TODO: add members and methods to cutscene_default_weapon.`

### `TOD1/scripts/cutscene_load_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to cutscene_load_ctrl.`

### `TOD1/scripts/cutscene_map_change.h` (1)

- [ ] L8: `//	TODO: add members and methods to cutscene_map_change.`

### `TOD1/scripts/cutscene_particle.h` (1)

- [ ] L8: `//	TODO: add members and methods to cutscene_particle.`

### `TOD1/scripts/damage_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to damage_ctrl.`

### `TOD1/scripts/database_LoadSprite_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_LoadSprite_ID.`

### `TOD1/scripts/database_Map_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_Map_ID.`

### `TOD1/scripts/database_Mission_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_Mission_ID.`

### `TOD1/scripts/database_Mission_condition_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_Mission_condition_ID.`

### `TOD1/scripts/database_Mission_loadscreen.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_Mission_loadscreen.`

### `TOD1/scripts/database_Model_Wear_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_Model_Wear_ID.`

### `TOD1/scripts/database_Player_Block_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_Player_Block_ID.`

### `TOD1/scripts/database_Structure_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_Structure_ID.`

### `TOD1/scripts/database_SubMap_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_SubMap_ID.`

### `TOD1/scripts/database_SubMap_LoadScreen.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_SubMap_LoadScreen.`

### `TOD1/scripts/database_action_animslot.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_action_animslot.`

### `TOD1/scripts/database_aim_bracket_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_aim_bracket_ID.`

### `TOD1/scripts/database_animslot.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_animslot.`

### `TOD1/scripts/database_animslot_actioninfo_for_motions.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_animslot_actioninfo_for_motions.`

### `TOD1/scripts/database_animslot_crossblend.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_animslot_crossblend.`

### `TOD1/scripts/database_camera_type.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_camera_type.`

### `TOD1/scripts/database_character_type.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_character_type.`

### `TOD1/scripts/database_combo_award.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_combo_award.`

### `TOD1/scripts/database_combo_chain.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_combo_chain.`

### `TOD1/scripts/database_combo_enemy_state.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_combo_enemy_state.`

### `TOD1/scripts/database_combo_string_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_combo_string_ID.`

### `TOD1/scripts/database_combo_type.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_combo_type.`

### `TOD1/scripts/database_cutscene.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_cutscene.`

### `TOD1/scripts/database_damage_modifier.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_damage_modifier.`

### `TOD1/scripts/database_decal.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_decal.`

### `TOD1/scripts/database_destroyble_dict_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_destroyble_dict_ID.`

### `TOD1/scripts/database_dual_skill_index.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_dual_skill_index.`

### `TOD1/scripts/database_enemy_speaks.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_enemy_speaks.`

### `TOD1/scripts/database_facial_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_facial_ID.`

### `TOD1/scripts/database_faction_relation.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_faction_relation.`

### `TOD1/scripts/database_goodie_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_goodie_ID.`

### `TOD1/scripts/database_goodie_type.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_goodie_type.`

### `TOD1/scripts/database_havoc_type.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_havoc_type.`

### `TOD1/scripts/database_input_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_input_ID.`

### `TOD1/scripts/database_junction_point.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_junction_point.`

### `TOD1/scripts/database_loadscreen.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_loadscreen.`

### `TOD1/scripts/database_map_specific.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_map_specific.`

### `TOD1/scripts/database_master_bullet_drop.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_master_bullet_drop.`

### `TOD1/scripts/database_melee_weapon_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_melee_weapon_ID.`

### `TOD1/scripts/database_menu_gfx_index.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_menu_gfx_index.`

### `TOD1/scripts/database_mission_award.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_mission_award.`

### `TOD1/scripts/database_mission_award_info.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_mission_award_info.`

### `TOD1/scripts/database_mission_objective.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_mission_objective.`

### `TOD1/scripts/database_mission_specific.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_mission_specific.`

### `TOD1/scripts/database_mod.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_mod.`

### `TOD1/scripts/database_model_resource.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_model_resource.`

### `TOD1/scripts/database_model_stats.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_model_stats.`

### `TOD1/scripts/database_mounted_weapon_type.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_mounted_weapon_type.`

### `TOD1/scripts/database_number_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_number_ID.`

### `TOD1/scripts/database_overall_award.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_overall_award.`

### `TOD1/scripts/database_pedestrian_group.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_pedestrian_group.`

### `TOD1/scripts/database_pedestrian_speaks.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_pedestrian_speaks.`

### `TOD1/scripts/database_pedestrian_type.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_pedestrian_type.`

### `TOD1/scripts/database_physic_type.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_physic_type.`

### `TOD1/scripts/database_player_status.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_player_status.`

### `TOD1/scripts/database_ram_taunts.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_ram_taunts.`

### `TOD1/scripts/database_road_folder.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_road_folder.`

### `TOD1/scripts/database_settings_dict.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_settings_dict.`

### `TOD1/scripts/database_string_dict.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_string_dict.`

### `TOD1/scripts/database_structure_type.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_structure_type.`

### `TOD1/scripts/database_subtarget.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_subtarget.`

### `TOD1/scripts/database_taxipoint.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_taxipoint.`

### `TOD1/scripts/database_timeCtrl_Stamp.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_timeCtrl_Stamp.`

### `TOD1/scripts/database_timeCtrl_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_timeCtrl_root.`

### `TOD1/scripts/database_trafficPlaceholderResources.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_trafficPlaceholderResources.`

### `TOD1/scripts/database_traffic_point.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_traffic_point.`

### `TOD1/scripts/database_unique_combo_move.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_unique_combo_move.`

### `TOD1/scripts/database_unique_combo_sub_move.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_unique_combo_sub_move.`

### `TOD1/scripts/database_vehicle_sound_folder.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_vehicle_sound_folder.`

### `TOD1/scripts/database_vehicle_subtype.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_vehicle_subtype.`

### `TOD1/scripts/database_vehicle_type.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_vehicle_type.`

### `TOD1/scripts/database_weapon_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_weapon_ID.`

### `TOD1/scripts/database_weapon_ammo_ID.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_weapon_ammo_ID.`

### `TOD1/scripts/database_weapon_subtype.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_weapon_subtype.`

### `TOD1/scripts/database_weapon_type.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_weapon_type.`

### `TOD1/scripts/database_zap_type.h` (1)

- [ ] L8: `//	TODO: add members and methods to database_zap_type.`

### `TOD1/scripts/default_GFX.h` (1)

- [ ] L8: `//	TODO: add members and methods to default_GFX.`

### `TOD1/scripts/default_Lever.h` (1)

- [ ] L8: `//	TODO: add members and methods to default_Lever.`

### `TOD1/scripts/default_cutscene.h` (1)

- [ ] L8: `//	TODO: add members and methods to default_cutscene.`

### `TOD1/scripts/default_deathPosePlaceholders.h` (1)

- [ ] L8: `//	TODO: add members and methods to default_deathPosePlaceholders.`

### `TOD1/scripts/default_global_light.h` (1)

- [ ] L8: `//	TODO: add members and methods to default_global_light.`

### `TOD1/scripts/default_grenade.h` (1)

- [ ] L8: `//	TODO: add members and methods to default_grenade.`

### `TOD1/scripts/default_lightEmitters.h` (1)

- [ ] L8: `//	TODO: add members and methods to default_lightEmitters.`

### `TOD1/scripts/default_loopSoundEmitters.h` (1)

- [ ] L8: `//	TODO: add members and methods to default_loopSoundEmitters.`

### `TOD1/scripts/default_mission_sounds.h` (1)

- [ ] L8: `//	TODO: add members and methods to default_mission_sounds.`

### `TOD1/scripts/default_mounted_weapon.h` (1)

- [ ] L8: `//	TODO: add members and methods to default_mounted_weapon.`

### `TOD1/scripts/default_prop.h` (1)

- [ ] L8: `//	TODO: add members and methods to default_prop.`

### `TOD1/scripts/default_weapon.h` (1)

- [ ] L8: `//	TODO: add members and methods to default_weapon.`

### `TOD1/scripts/destructable_object_placeholder.h` (1)

- [ ] L8: `//	TODO: add members and methods to destructable_object_placeholder.`

### `TOD1/scripts/generic_object_effect.h` (1)

- [ ] L8: `//	TODO: add members and methods to generic_object_effect.`

### `TOD1/scripts/generic_particle_emitter.h` (1)

- [ ] L8: `//	TODO: add members and methods to generic_particle_emitter.`

### `TOD1/scripts/global_prop_list.h` (1)

- [ ] L8: `//	TODO: add members and methods to global_prop_list.`

### `TOD1/scripts/global_shell_list.h` (1)

- [ ] L8: `//	TODO: add members and methods to global_shell_list.`

### `TOD1/scripts/global_weapon_list.h` (1)

- [ ] L8: `//	TODO: add members and methods to global_weapon_list.`

### `TOD1/scripts/goodie_placeholder.h` (1)

- [ ] L8: `//	TODO: add members and methods to goodie_placeholder.`

### `TOD1/scripts/gotopoint.h` (1)

- [ ] L8: `//	TODO: add members and methods to gotopoint.`

### `TOD1/scripts/init_IntroCommon.h` (1)

- [ ] L8: `//	TODO: add members and methods to init_IntroCommon.`

### `TOD1/scripts/init_cache.h` (1)

- [ ] L8: `//	TODO: add members and methods to init_cache.`

### `TOD1/scripts/interest_point.h` (1)

- [ ] L8: `//	TODO: add members and methods to interest_point.`

### `TOD1/scripts/light_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to light_ctrl.`

### `TOD1/scripts/master_control.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control.`

### `TOD1/scripts/master_control_Bleed_Ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_Bleed_Ctrl.`

### `TOD1/scripts/master_control_LOD_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_LOD_ctrl.`

### `TOD1/scripts/master_control_Probe_updater.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_Probe_updater.`

### `TOD1/scripts/master_control_cheat_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_cheat_ctrl.`

### `TOD1/scripts/master_control_collision_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_collision_ctrl.`

### `TOD1/scripts/master_control_decal_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_decal_ctrl.`

### `TOD1/scripts/master_control_delayed_message_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_delayed_message_ctrl.`

### `TOD1/scripts/master_control_gamelog_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_gamelog_ctrl.`

### `TOD1/scripts/master_control_input_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_input_ctrl.`

### `TOD1/scripts/master_control_load_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_load_ctrl.`

### `TOD1/scripts/master_control_mouse_input_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_mouse_input_ctrl.`

### `TOD1/scripts/master_control_object_fade_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_object_fade_ctrl.`

### `TOD1/scripts/master_control_particle_damage_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_particle_damage_ctrl.`

### `TOD1/scripts/master_control_pedestrian_path_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_pedestrian_path_ctrl.`

### `TOD1/scripts/master_control_realtime_input_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_realtime_input_ctrl.`

### `TOD1/scripts/master_control_resource_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_resource_ctrl.`

### `TOD1/scripts/master_control_resource_sub_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_resource_sub_ctrl.`

### `TOD1/scripts/master_control_rewind_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_rewind_ctrl.`

### `TOD1/scripts/master_control_save_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_save_ctrl.`

### `TOD1/scripts/master_control_save_ctrl_PC.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_save_ctrl_PC.`

### `TOD1/scripts/master_control_save_ctrl_PS2.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_save_ctrl_PS2.`

### `TOD1/scripts/master_control_save_ctrl_XBOX.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_save_ctrl_XBOX.`

### `TOD1/scripts/master_control_select_powerup_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_select_powerup_ctrl.`

### `TOD1/scripts/master_control_simul_save.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_simul_save.`

### `TOD1/scripts/master_control_streamed_sound_Emitter.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_streamed_sound_Emitter.`

### `TOD1/scripts/master_control_taxi_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_taxi_ctrl.`

### `TOD1/scripts/master_control_time_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_time_ctrl.`

### `TOD1/scripts/master_control_trigger_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_trigger_ctrl.`

### `TOD1/scripts/master_control_user_properties.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_control_user_properties.`

### `TOD1/scripts/master_ctrl_on_movable_object_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_ctrl_on_movable_object_ctrl.`

### `TOD1/scripts/master_ctrl_rumble_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_ctrl_rumble_ctrl.`

### `TOD1/scripts/master_delivery_control.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_delivery_control.`

### `TOD1/scripts/master_game_pulse_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_game_pulse_ctrl.`

### `TOD1/scripts/master_game_time_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_game_time_ctrl.`

### `TOD1/scripts/master_mission_ctrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to master_mission_ctrl.`

### `TOD1/scripts/node_collision_damage.h` (1)

- [ ] L8: `//	TODO: add members and methods to node_collision_damage.`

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

### `TOD1/scripts/target_dummy_movectrl.h` (1)

- [ ] L8: `//	TODO: add members and methods to target_dummy_movectrl.`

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

### `TOD1/scripts/tutorial_menu_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to tutorial_menu_root.`

### `TOD1/scripts/tutorial_root.h` (1)

- [ ] L8: `//	TODO: add members and methods to tutorial_root.`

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

### `TOD1/scripts/vehicle_sub_part_descriptor.h` (1)

- [ ] L8: `//	TODO: add members and methods to vehicle_sub_part_descriptor.`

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

### `TOD1/stdafx.h` (4)

- [ ] L9: `* TODO -- things that need to be done sometime (sooner the better);`
- [ ] L87: `#define TODO_IMPLEMENTATION __FILE__ "(" $Line "): TODO: implementation!"`
- [ ] L89: `#define TODO_IMPLEMENTATION`
- [ ] L154: `// TODO: add version for 2 byte "jmp near short".`

### `restools/AssetBlockReader.cpp` (6)

- [ ] L343: `//  TODO: generate missing folders or give choice to user.`
- [ ] L413: `//  TODO: alignment?`
- [ ] L497: `//  TODO: this is exactly same as Texture asset, maybe remove redundancy?`
- [ ] L538: `//  TODO: generate missing folders or give choice to user.`
- [ ] L565: `//  TODO: replace this absurd.`
- [ ] L709: `//  TODO: generate missing folders or give choice to user.`

### `restools/AssetBlockReader.h` (1)

- [ ] L83: `//  TODO: merge derived classes with Kapow's.`

### `restools/MapBlockReader.h` (6)

- [ ] L174: `//  TODO: then, get this texture pointer from GfxInternal 'CheckerboardTextures' list and set it to 'Texture_1' member.`
- [ ] L179: `//  TODO: lots of stuff here. Don't care right now.`
- [ ] L244: `//  TODO: lots of stuff here. Don't care right now.`
- [ ] L307: `//  TODO: lots of stuff here. Don't care right now.`
- [ ] L386: `//  TODO: lots of stuff here. Don't care right now.`
- [ ] L452: `//  TODO: lots of stuff here. Don't care right now.`

### `restools/TextureResourceReader.cpp` (2)

- [ ] L142: `//	TODO: filename is fucked up, maybe change it sometime so this is not necessary.`
- [ ] L208: `//	TODO: right now, fopen will try to locate this file in a folder where EXE is. Fix this so the search is where the executable is launched from (i.e. when launched through CMD or LNK).`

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
root = Path('/mnt/usb_hdd/TOD_tools')
skip = {'build', 'ThirdParty', '.git', '.commandcode', '.remember'}
n = sum(p.read_text(encoding='utf-8', errors='replace').count('TODO')
        for pat in ('*.cpp', '*.h') for p in root.rglob(pat)
        if not any(part in skip for part in p.parts))
print(n)
PY
```

List every marker with locations:

```bash
grep -rn 'TODO' --include='*.cpp' --include='*.h' /mnt/usb_hdd/TOD_tools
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

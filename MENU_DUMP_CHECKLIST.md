# Dump checklist — functions needed to make the main menu work

Context: the Linux port reaches the overdose (main-menu) scene fine
(title confirm → `LoadScene(overdose.scene)`), but in that scene
`RealMenu`/`InMenu` and every menu item node (`Missions`, `Arcade`,
`Settings`, `Sound`, `Ctrl_setup_*`) stay `Disable=1`, the loading
overlay is never dismissed, and no thread enables the menu.

The missing piece was the native VM-helper layer in `IntroMain`:
`VmCall722810` and `VmCall7227F0` in `TOD1/scripts/IntroMain.h` were
documented no-op stubs. **Resolved 2026-12-13 from a Windows runtime
dump** (see findings under P0 below) and ported.

Target image (already unpacked, no SecuROM launcher needed beyond
letting it self-decrypt in memory):

- `TOD_full.exe` (unpacked_no_dvd), SHA-256
  `d0335df01150f56d4cc01d390ebc618da2d5a6bb138129f58431fb6f4c3ffab1`
  (present at `Videos\TOD\unpacked_no_dvd\TOD.exe`; verified by hash)
- 32-bit image, preferred base `0x400000`; all addresses below are VA.

How dumping actually works here (corrected 2026-12-13): code pages do
**not** decrypt in place — `.text`/`.securom` are byte-identical
between the static image and runtime dumps taken at the title screen
and at the main menu. What changes is the SecuROM slot table
(`0x12AE000`–`0x12C1000`): on a thunk's first call the slot is patched
from its `.securom` stub to the plaintext body that was always in the
static image (first-call routing goes through the `0xCB86D0` VM
dispatcher — e.g. `0xCC68C0-0xE1F0 = 0xCB86D0`). So: run the exe
natively, dump process memory with plain `ReadProcessMemory` (no
debugger attach needed; worked under the SecuROM build), diff the
slot table static→runtime, and disassemble the runtime target.

## P0 — menu-blocking VM helpers

- [x] `@722810` — VM helper behind `VmCall722810` → **disable node**
  - Thunk: `jmp *[0x12AF6AC]`; static slot `0x01319BF0`
    (`.securom+0xC9BF0`). Runtime slot patch: `0x00418750`.
  - Body `@0x418750` (plaintext in static image): load `*slot`,
    return if null, else tail-call SetFlags `@500BE0` (vtable+0x10)
    with `(flags & [0x12B0C4C]) | 1`. Mask global `[0x12B0C4C]` is
    `0xFFE` at runtime (0 in static image) → sets Disable bit 0.
  - Answers: no scriptlet dispatch (not a VM script call; the
    CB86D0 routing is first-call slot patching only) · never sets
    `m_CallStackRef` (thread arg unused; caller bail is dead) ·
    writes only the node's flags word (`[node+0x28]` via SetFlags);
    no write-back to the passed slot · callees: `SetFlags @500BE0`
    only.
  - Ported as `VmCall722810` in `IntroMain.h` (disable semantics
    also match the `State_727290` manual `SetFlags | 1` derivation).
- [x] `@7227F0` — VM helper behind `VmCall7227F0` → **enable node**
  - Thunk: `jmp *[0x12B0910]`; static slot `0x01317290`. Runtime
    slot patch: `0x00859500`.
  - Body `@0x859500`: load `*slot`, return if null, else
    `flags & [0x12B160C]` (`0xFFE` at runtime) into SetFlags
    `@500BE0`, reached via verified obfuscated arithmetic
    (`[0x12AE2C8] - dword@[0x47B0BD] - 1 = 0x500BE0`).
  - Answers: same first-call dispatcher as `@722810` · thread
    unused, slot not written back · callees: `SetFlags` only.
  - Ported as `VmCall7227F0` in `IntroMain.h`.

## P0 — menu-open logic in the overdose scene

- [ ] Identify what clears `Disable` on `RealMenu`/`InMenu` and the
  menu item nodes (`Missions`, `Arcade`, `Settings`, `Sound`,
  `Ctrl_setup_*`) when the main menu appears natively.
  - Findings so far: `HUD_menues` handlers (`@6D8360`/`@6D8420` park,
    `@6D83D0` park) enable nothing; `Trigger_Root_Menu` (`@7FE2B0`/
    `@7FE3B0` park, `@7FE900` command dispatch to params+0x08 node)
    is a value mirror, not the enabler. No `.scene` entries exist in
    `blocks.naz` (759 entries scanned) — the scene is inside the
    `overdose.main` asset block.
  - Flag-helper family in the static image (candidate enablers,
    `[node+0x28]` + `&0xFFE` + SetFlags tail): `0x418750` (722810),
    `0x859500` (7227F0), `0x62E110`/`0x62E140` (gated siblings),
    `0x57DC45…`, `0x66BFE1`, `0x7AA9F0…0x7ABC96` cluster (identified:
    Subtitle script helpers, not menu), `0x884584`.
    Title→menu slot census done (552 newly patched code targets):
    only 3 flag-pattern hits, all false positives — `[0x12AF608]` →
    `@418700` is the `@86A110` property poll (76 callers, window
    bleed into `@418750`), `[0x12AEDFC]` → `@0x62E0F5` is neighbor
    bleed from `@62E110`, `[0x12B872C]` → `@62E140` is a non-slot
    table dword (no `FF25` thunk exists for it). So the enabler is
    NOT a first-call slot helper activated in that window (or it
    uses a plaintext/TriggerScript path).
  - Heap findings (full-memory dump at menu, 2026-12-13):
    `RealMenu` (fragment nodeId `0x10062E`) and `InMenu`
    (`0x10062D`) have **no fragment create records anywhere in the
    dump** and null params in heap records — plain container nodes
    with no script, matching the port. Their fragment blocks in the
    overdose pool carry a parent ref (prop 7) to nodeId `0x10062C`.
    `Missions` (nodeId `0x10003B`) carries prop 9 =
    `"Missions/Missions.fragment"` (nested fragment). Bonus slot
    resolutions for Scene.cpp TODOs: `[0x12AFE50]` → `@4ADDD0`
    (`@892B10` realtime walk body), `[0x12AF7FC]` → `@7EF150`,
    `[0x12AFA04]` → `@7C8200`, `[0x12B0080]` → `@12C3CB0` island,
    `[0x12AFE6C]` still stub at menu (not yet called).
  - Live-tracing findings: `DebugActiveProcess` attach at the menu
    (idle) is tolerated (game survives detach), but attach during
    startup froze the game (SecuROM timing; processes had to be
    killed). Do not attach at launch.
  - Remaining Windows-side tasks:
    - [ ] Attach the debugger at the **title screen** (not at
      launch), set software breakpoints on SetFlags `@500BE0` and
      the helper bodies `@418750`/`@859500`, then press Enter to
      open the menu; log writes whose node name is
      `RealMenu`/`InMenu`/`Missions`/… with caller PC (return
      addresses on stack) to identify the enabler function.
    - [x] Parent node `0x10062C` identified from the dump: name
      prop 15 = `"DemoNode"` (block at `0x48FFAE0` in the menu
      dump; also no create record — plain container).
    - [ ] Walk the parent chain above `DemoNode` in the port's
      overdose scene tree to the first script-bearing ancestor;
      its Start/0x13B handler is the likely enabler entry point.
    - [ ] Trace a menu selection natively (arrows + Enter on
      NEW GAME) with the same title-attach breakpoints: which
      method ids fire on `Missions`, and the mission-load path.

## P1 — secondary SecuROM thunks in the same handlers

- [x] `thunk_1312880` — entry `@5145F0` (`jmp *[0x12AFA4C]`), runtime
  target `@0x4426F0` → tail `@488290` (alloc-copy string: strlen,
  pool alloc via `[0xA3AFC0]` vtable+8, copy). Called site-wide as
  tSTRING (`ecx=[0xA3CEB0]`) string-load into a stack buffer.
  Cosmetic in `Handler_725980` case 2 (local string slot 5 is never
  read afterwards in the port); omitted there with the recovered
  identity documented. Pool-index global `[0x12B0E3C]` value not
  separately recorded.
- [ ] `thunk_1319a40` — entry `@6D8220` (`jmp *[0x12B0264]`), runtime
  target `@0x12CC1E0` (`.securom` island): thiscall on the
  StartScreenSound node, first ops read `[ecx+0x78]` → word at
  `[word+4]` masked by `[0x12B128C]` (`0xFFFFFFFC` at runtime),
  then an obfuscated tail (computed target from `[0x12AE0C0]` minus
  dword `@0x62274C`) into continuation `@0x12CC22A`, which calls
  `@409CE0` and interleaved fragments toward `@4058C0`. Builds the
  case-2 string slot 5 opener; omitted as cosmetic (see above).
  Related case-2 tail thunk `[0x12AE9AC]` → body `@0x4CF4A6`
  (computed `this` from `[0x12AE4AC]` + dword `@0x5F055B`, derefed)
  jumps to the sound-setup continuation `@0x725AC8`
  (`@4850B0`/`@485130`/`@4850F0` volume calls). `thunk_1312880`
  body `@0x4426F0` fully decoded: `*arg1 = strdup(*arg1)` via
  `@488290` with pool index `[0x12B0E3C]` (`0x2D` at runtime),
  continuation `@0x44272B` (`mov [ecx],eax; ret 8`), null path
  stores 0 (`@0x442737`).
  - [ ] Only if needed: decode the `@0x12CC1E0` continuation
    fragments (`@409CE0`/`@4058C0` tails) and the tail thunk
    `[0x12AE9AC]` → `@725AC8` streamed-sound setup.
- [x] `thunk_13147e0` — **not a string op**: entry `@485620`
  (`jmp *[0x12AF518]`), runtime target `@0x412AB0` → tail-calls
  `AssetManager::GetRegion @0x875440` (`mov eax,[ecx+0x1D8]; ret`,
  `ecx=[0xA3D7C4]` = g_AssetManager). I.e. `tBuiltin->GetRegion
  (&local)` at `Handler_726440` case 0 (`@72647A`), selecting the
  `0x15`/`0x12` parameter read. Ported via the existing
  `BuiltinType::GetRegion` (`database_string_dict` precedent).
- [x] `@485E20` formatter — thunk via `LAB_012F9260`, slot
  `[0x12AE7E4]` runtime target `@0x754A4E` = `mov [esp+0x1C],0;
  jmp 0x485E35`: zero-initializes the va_list buffer and jumps
  back into the plaintext snprintf body at `@485E20`+0x15. Format
  `"%i"` at `DAT_009C10AC`, used by `Handler_7273E0` (site
  `@7277F4`; result passed to `TriggerScript(0x46,0xD1)` then
  freed via `@4778D0`). The whole body is a plain snprintf —
  the port's `snprintf` replacement is complete, no further
  dump needed.

## P1 — rewind / realtime walk thunks (engine TODOs, not menu)

Promoted here 2026-12-13 from `PROGRESS.md` engine-TODO triage: both
are SecuROM slot thunks with no plaintext body in the disc image, so
neither needs new reverse-engineering insight — only a decrypted
runtime dump. Both sit behind `Scene::Update`'s rewind paths, so
they block **save/load/rewind replay**, not the menu.

- [ ] `@892B10` — `RealtimeFolder::Instance` realtime walk
  (`__thiscall`, no stack args; called at `Scene::Update` `@8975D3`
  and `@8975A7` early-out).
  - Thunk: `jmp [0x12AFE50]` = `0x013162B0`; `.securom` body
    `push $0x13162BA; call FUN_CB86D0` then VM bytecode. Bytes after
    the slot jump at `@892B16` are VM stubs of the same form.
  - Port stub: `TOD1/Scene.cpp:300` (`// TODO (blocked)`), instance
    `@A3D8D4`.
  - Already tried without a dump: `dbg_tod5` 240 s drive captured
    15,572 hits; entry→return snapshots of the instance's first
    `0x400` bytes show **zero** changed bytes, so its writes land on
    child nodes / other objects. Instance-side observation cannot
    recover the walk's node order or timing.
  - Questions to answer from the dumped body: what does it iterate
    (node list source, sibling vs child order), what does it call per
    node, and does it mutate `RealtimeFolder` state at all or only
    child nodes? Does it write anything time-related that the port's
    per-node `Update` walk already covers?
  - Value: low-medium. The port's per-node walk covers the subtree
    meanwhile; this only matters for exact node order/timing.

- [ ] `@894BF0` — `Scene` rewind-buffer flush (`__thiscall`, no args,
  gated on `Scene+0x1AC` at `@897B02`).
  - Thunk: `jmp [0x12AFE6C]` = `0x013162A0`; `.securom`
    `push $0x13162AA; call FUN_CB86D0` then VM bytecode.
  - Port stub: `TOD1/Scene.cpp:370` (`// TODO (blocked)`), consumer
    `Scene::m_FlushRewindRequested`.
  - **Cluster, not one function** — its helpers must be dumped in the
    same session or the port is still dead-ended:
    - [ ] `@894A80` `ResetRewindBuffer` — thunk `[0x12AF7FC]` =
      `0x013142F0`; already called from `Scene.cpp` as `ResetRewindBuffer(...)`.
    - [ ] `@8AAE20` — thunk `[0x12B0080]` = `0x013163A0`.
    - [ ] `@8AAD20` — thunk `[0x12AFA04]` = `0x013143D0`.
    - [ ] `@8AAB70` — **not a function in the port.** Correction
      2026-12-13: an earlier version of this line called it "plaintext
      but unported". There is no `@8AAB70` member, stub or body in
      `TOD1/TransactionBuffer.*` — the VA appears only inside a comment
      at `Scene.cpp:329`. `TransactionBuffer.h` declares exactly
      `@8AADA0` (ctor), `_8AA1F0`, `@8AA350` (`DeleteChangesInBlocks`).
      Whether a real body exists is unresolved; re-check against the
      image before assuming anything is missing here.
  - Questions to answer: what does the flush do to `TransactionBuffer`
    (`BufferData`/`ChunksTotal`/`Size`/`List_1`), what order are the
    three helper thunks called in, and is the flush a no-op when the
    buffer is empty?

## P1 — collision query builder `@8C67A0` (engine TODOs, not menu)

Promoted here 2026-12-13 after a full callee census. **Correction to
prior notes:** this was believed plaintext-portable, and the `Node.cpp`
TODOs named `@8C6170`/`@8C60D0` as the blockers. Both claims are wrong:

- `@8C60D0` has **zero callers in the entire image**.
- `@8C6170` is called only from `@8C7B71`/`@8C874A`, **not** from the
  builder.
- The builder is ~690 instructions of plaintext, but calls **3
  `.securom` thunks** (see below), one of them on the hot path.

Blocks `Node::ResolveObjectUsingProbe_Impl` (`@8C73C0`, `Node.cpp`) and
`Node::ResolveObject_Impl` (`@8C7C30`).

- [ ] `@891180` — pivot index lookup, called at `@8C68B6` and
  `@8C691D`. Thunk `[0x12AF1F4]` = `0x01314340`. Supplies the index
  that every later lookup keys off, so nothing else can be ported
  faithfully first. (Note: the port has a `Placeholder::GetCollisionPivot`
  for this VA, but that is the *scripted* getter, not this native body.)
- [ ] `@8A63E0` — thunk `[0x12AF418]` = `0x01314410`, called at
  `@8C67C6` under an `m_Flags < 0` test (lazy index build).
- [ ] `@8C8830` — thunk `[0x12B01A8]` = `0x01318AB0`, called at
  `@8C6E96` to append one record to the query result container.
- [ ] Questions to answer: what index does `@891180` return (pivot vs
  triangle list, and what does it return on out-of-range), what state
  does `@8A63E0` populate so the `js` branch can be modelled, and what
  exact record layout does `@8C8830` append (size and field order)?

**Depth-4 transitive census (2026-12-13) — supersedes the one-level
count above.** Walking callees from `@8C67A0` to depth 4 reaches **137
functions** and finds **7** `.securom` entry points, not 3:

| Depth | Reached via | SecuROM target |
|---|---|---|
| 1 | `@8A63E0` (builder `@8C67C6`) | `0x1314410` |
| 1 | `@8C8830` (builder `@8C6E96`) | `0x1318AB0` |
| 1 | `@891180` (builder `@8C68B6`/`@8C691D`) | `0x1314340` |
| 1 | `@891180` internal | `0x12C9879`, `0x12C97D4`, `0x12C971F` |
| 3 | `@872A60` | `0x12D0C03` |

- [ ] `@872A60` — newly discovered at depth 3; not previously known to
  be in this subsystem at all. Must be dumped with the others.
- [ ] `@891180` — must be dumped **as a cluster with its three internal
  SecuROM callees**, not alone. It is not a simple pivot getter.
  (The port's `Placeholder::GetCollisionPivot` covers the *scripted*
  getter for this VA, not this native body.)

**Do not assume the remaining "plaintext" helpers are portable.** An
earlier revision of this section listed `@884860`/`@854130`/`@4842C0`/
`@8C8AD0` as "unported but need no dump". That is withdrawn: the
depth-4 sweep also found **44 dynamic exits** (`call DWORD PTR
[edx+0x8]`, `[eax+0x10]`, ...) whose targets exist only at runtime.
`@854130` has `call [eax+0x10]`; `@872A60` has a garbage-encoded
`call [ebx+0x5c66d14d]`, which is characteristic of SecuROM
memory-protection stubs. A static disassembly structurally cannot
prove these paths free of `.securom`, so their portability is
**unknown**, not established.

- [ ] Questions to answer: what index does `@891180` return (pivot vs
  triangle list, and what does it return on out-of-range), what does
  the `@891180` internal SecuROM cluster do, what state does `@8A63E0`
  populate so the `js` branch can be modelled, what record layout does
  `@8C8830` append, and what does `@872A60` do?
- [ ] While dumping, resolve the 44 dynamic exits by logging their
  runtime targets — the dump is the only way to know whether any
  resolve into `.securom`.

Net: this item is more deeply capture-blocked than previously
documented, not less. Static porting alone cannot close it.

## After dumping

- [x] Ported the dumped bodies: `VmCall722810` = disable
  (flags `&0xFFE|1` via SetFlags), `VmCall7227F0` = enable
  (flags `&0xFFE` via SetFlags), `Handler_726440` case 0 =
  `tBuiltin->GetRegion`. Caller preset/restore of
  `CurrentScriptNode` kept (inert for these bodies; thread arg
  unused — HasCallStackRef bails never fire from them).
- [x] Rebuilt (`cmake --build build --target tod_native
  step8_tests`, plus `build_gdb` for the GDB intro skip):
  `step8_tests` 0 failures.
- [ ] Verify headless: title → confirm → overdose scene loads →
  `RealMenu`/`InMenu`/menu items leave `Disable=1` → screenshot
  shows the main menu → selection (arrows + Enter) responds.
  Status 2026-12-13: blocked in the harness before reaching title —
  the run stalls after the first vignette frame (`end of stream`
  count 1, script pump spinning ~700% CPU) on both the pre-fix and
  post-fix `build_gdb` binaries (GDB `Frames=3` poke at
  `PlayWithStopEventAllocated` / `FrameInfo::ProcessFrame`), so no
  title/menu screenshot could be captured yet. Needs its own
  harness investigation; unrelated to the menu helpers, which run
  later. (Start-screen nodes now disable/enable via the ported
  helpers; the overdose menu items still need the menu-open logic
  above, so items staying `Disable=1` there is the known remainder.)
- [ ] Note any newly found helpers/callees back into this file with
  their VAs so the next session does not re-dump them.

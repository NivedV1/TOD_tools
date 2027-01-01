# Dump checklist — functions needed to make the main menu work

The title prompt loads `overdose.scene`. The two helpers in
`IntroMain.h` control intro nodes. The next scene uses a separate
HUD script chain to open the start page.

Target image (already unpacked, no SecuROM launcher needed beyond
letting it self-decrypt in memory):

- `TOD_full.exe` (unpacked_no_dvd), SHA-256
  `d0335df01150f56d4cc01d390ebc618da2d5a6bb138129f58431fb6f4c3ffab1`
  (present at `Videos\TOD\unpacked_no_dvd\TOD.exe`; verified by hash)

> **Superseded 2026-12-13:** the working reference binary is now
> `TOD-GOG.exe` (repo root, SHA-256
> `84c2d453acd1c0a0c70e30401e7ddf5add02e39b3b1455ef2456338bdfc6ec30`;
> see AGENTS.md). Same build/VAs, SecuROM stripped — former thunk
> sites hold the real bodies in place. The SecuROM slot-table notes
> below describe the old unpacked dump and are kept for provenance.
- 32-bit image, preferred base `0x400000`; all addresses below are VA.

**GOG build comparison (verified 2026-12-13):** a genuine GOG
`TOD.exe` (SHA-256 `84c2d453acd1c0a0c70e30401e7ddf5add02e39b3b1455ef2456338bdfc6ec30`,
6,860,800 bytes, present at
`C:\Program Files (x86)\DODI-Repacks\Total Overdose\TOD.exe`) is the
same code without SecuROM: identical entry RVA (`0x5536C0`,
byte-identical entry code), identical original-section RVAs, plus a
`.reloc` section where retail has the SecuROM-added sections.
Sampled same-VA comparisons: non-virtualized functions are
byte-identical (`@500BE0` SetFlags thunk identical); retail thunk
sites hold the real bodies in GOG (`@722810` disable body with the
immediate `0xFFE` mask at the thunk VA itself; `@892B10`/`@894BF0`
Scene bodies plaintext; `@485620` GetRegion body at its VA;
`@62E110` body from +5 onward). 722/1458 first-`.text` pages are
byte-identical (differing pages contain the virtualized subset).
So remaining SecuROM-blocked ports can be decompiled directly from
the GOG image at the *same* VAs used in this port.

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

- [x] Locate the start page in the live scene. `DemoNode/RealMenu` and
  `DemoNode/InMenu` are text boxes. `OptionSettingsMenu/Missions` belongs
  to a separate page. The start page uses the `MenuEntry` children of
  `HUD/InterMission_HUD/MenuActive`.
- [x] Trace the start-page setup. With `HUD_root.MenuType` set to 1,
  the HUD sends `command_do_menu` (0x482) to `HUD_intermission`.
  Its update calls `HUD_SettingsMenu` (0x47F at @705480), which builds
  `MenuEntryList` and calls setup (0x465 at @6B3FF0). Linux now renders
  these rows using the scene's text slot and selection sprite.
- [ ] Complete the realtime input controller and menu mode notification.
  Linux currently observes the mode change and sends keyboard arrow
  presses to `command_navigate_menu` (0x3C2). HUD_intermission's own
  handlers are now ported (see below); `master_control_realtime_input_ctrl`
  (35 methods / 44 locals) is still unported, so the `Update` keyboard-edge
  bridge remains. Deviation: native realtime input fills params+0x2D8 per
  focused row before raising the +0x2C0 one-shot; the port falls through
  to the entry-action switch when +0x2D8 == 0.
- [ ] Verify confirm at runtime through the intermission handler for New Game
  (entry type 13), Load Game (15), Options (9), Credits (16) and Quit
  Game (14). Verify the next page for each action.
  Port state (2026-12-13): `Confirm` raises the +0x2C0 one-shot and
  `Helper_6CA2D0` dispatches every action (two-phase arm/execute via
  params+0x32C). Headless runtime check: menu opens, Down navigation
  moves focus, and instrumentation confirmed arm->execute passes for
  Load (15) and New Game (13) with sends reaching the native receivers
  (disasm-verified `ecx` targets). Remaining: Load page appearance and
  mission-load progression after the `Trig(0x403)` / holder sends depend
  on the holder/load-ctrl threads ticking — not yet observed on screen.
  Update (later 2026-12-13): New Game now completes the original
  loader chain headless — `Proc_747090` gates run through
  (scene triggers 0x45/0x4A...0x50 logged), `BLOCK LOAD:
  MAINMAP_Map09_Jungle` + `MM092_EscapeJungle` read, MM092 fragment
  applies, menu disables. The screen then stays black: the remaining
  blocker is the post-load camera/player/fade cluster
  (`character_root` bodies unported, `camera_system` follow from
  stale targets), not the loader. Load page appearance still open.
- [x] Resolve the start-screen background lookup for `menu_bg_ram`
  at @705350. The startup script reserves three locals at @713477,
  selects `StartMap` in scene slot 0 and loads `startmap.map`. Verified
  that the menu displays the original `menu_startgame512.bmp` artwork.

### Earlier Windows investigation and static selection trace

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
    (idle) is tolerated briefly, but repeated attach/detach cycles
    eventually kill the game (delayed SecuROM reaction), attach
    during startup froze it outright (processes had to be killed),
    and a software-BP dispatch trace at the menu froze it with the
    handler recording 0 hits (plain `Get/SetThreadContext` from a
    64-bit caller returns zeroed contexts on WOW64 threads — the
    `Wow64*` APIs are required). Do not attach at launch; any retry
    needs the tracer validated on a dummy first.
  - Menu controller identified: **HUD_intermission** (ctor
    `@0x6D6B82` region, name str `@9C3588`). Port update (2026-12-13):
    all 31 methods + 31 locals are now registered and ported in
    `TOD1/scripts/HUD_intermission.h` — helpers `@6CA2D0`/`@6CD890`/
    `@6C5CE0` (full dispatch), thread `@6CECE0` case-0 one-shots,
    machine `@6D5800`, threads `@6D55B0`/`@6AE540`/`@6AE490`, states
    `0x11F`/`0x20E`-`0x211`/`0x29A`/`0x34E`/`0x3D8`/`0x3FE`/`0x403`/
    `0x464`/`0x466`/`0x467`/`0x49D`-`0x4AB`. Documented deviations:
    script-local sub-helpers (@6B2130/@6B1260/@6C5FE0/…) are no-op
    stubs; thread `@6CECE0` beyond case-0 one-shots and threads
    `@6D32E0`/`@6D3860`/`@6D3A30`/`@6D4270` park; `&Update` mirror
    registrations cover HUD self-sends (native pushes a `@6CECE0`
    element instead) with `StoreInstall` skipping installs on the
    mirror; action-13 keeps the proven direct `Trig(0x403)` fallback.
    It registers
    methods `0x20E` (thread `@6CECE0`, state `@6D3290`), `0x20F`
    (thread `@6CECE0`, state `@6D6600`), `0x210`/`0x211` (thread
    `@6CECE0`, states `@6D5CA0`/`@6D5CC0` inside machine `@6D5800`)
    and `0x161` (thread `@6AE490` park body). Selection flow
    (static): HUD_intermission sends method `0x214` to
    Trigger_Root_Menu mirror nodes; their `Handler_7FE900` mode
    dispatch sends `TriggerGlobalScript 0x20E/0x20F/0x210/0x211`
    back to the HUD_intermission node (sender = params+0x08);
    `0x20E` state stores its arg at params+0x444 and installs
    thread `@6CECE0` with state `@6AE540` (sends -10 {1}, -5
    {arg,0}, global `0x11F`); `0x20F` installs `@6D55B0` (sends
    -21 {this}). Thread `@6CECE0` case 0/one-shots:
    params+0x418 → journal `0xEC`; params+0x41C → global `0x3C2`
    {params+0x43C}; params+0x2E0 → global `0x49D`;
    params+0x2C0 → helper `@6CA2D0` (slot `[0x12AE994]` still
    stubbed at menu — first called on selection); params+0x2C4 →
    helper `@6CD890` (mission-load actions, incl. global `0x403`
    to the Cache+0x254 node → master_control_load_ctrl
    `State_74C0A0`); params+0x2C8 → helper `@6C5CE0`. Machine
    `@6D5800` (0x210/0x211 entry) sends globals `0x472`/`0x473`/
    `0x474` and calls screen-mode helper `thunk_13169B0` (slot
    `[0x12AFD24]` → body `@946920`, resolution setter
    1600x1200/1280x1024 by mode). HUD_intermission's handlers are
    ported (see deviations above); remaining port-side work for full
    menu fidelity is the realtime input controller, the stubbed
    script-local sub-helpers, and thread `@6CECE0`'s post-one-shot
    body (cases 1..0x5C).
  - Live-tracing diagnosis (2026-12-13, dummy-validated on
    SysWOW64 ping.exe): from a 64-bit debugger on a WOW64 target,
    `WaitForDebugEvent` delivers **native DBGUI codes** (1 =
    exception, 2 = create-thread, 3 = create-process, 6 = load-dll)
    with a 64-bit exception record at event+16 (code at +16,
    address u64 at +32); breakpoint/single-step exceptions in
    32-bit code arrive as `0x4000001F`/`0x4000001E`. Plain
    `Get/SetThreadContext` returns TRUE but zeroed registers on
    WOW64 threads — `Wow64Get/SetThreadContext` is required, and
    the context flags must include INTEGER (`0x1001F`) or ECX/EAX
    read as 0. Earlier tracers gated on code 6 (actually
    LOAD_DLL) and continued real breakpoint exceptions without
    rewinding RIP → corrupted execution → the freezes/deaths.
    Fixed tracer validated 9/9 hits on ping, then on the game.
  - Title-attach menu-open trace (validated tracer, breakpoints
    on `@500BE0`/`@88EC20`/`@418750`/`@859500`/`@485CD0`): hits
    logged for the title side only (DISABLE StartScreenTB/
    StartScreen from `@727325`/`@727355`, ENABLE LoadingTB from
    `@727053`, LoadScene from `@727191`) — **no SetFlags/helper
    writes to RealMenu/InMenu/Missions/etc during scene load**,
    so the enabler bypasses the SetFlags thunk/impl (direct
    `[node+0x28]` writes or property setters). DR write-watch on
    RealMenu/InMenu/live-Missions/DemoNode `+0x28` during
    selection (↓↓↑ + NEW GAME): DRs verified armed (leftover
    `Dr7=0xDDDD0055` read back after detach) yet **zero writes**
    — selection doesn't touch those flag words either (they keep
    their instantiation values; menu hiding is by scene unload).
  - Menu-open live trace (validated WOW64 tracer, title attach,
    breakpoints on SetFlags thunk+impl, both helpers, LoadScene;
    DR write-watch armed at first post-load HUD_intermission
    thread hit after heap scan): **no flag writes to
    RealMenu/InMenu/Missions/Arcade at all during load/open** —
    only title-side writes (State_727290 disables, LoadingTB
    enable) and a FlashModel flags=0x900 set. The menu nodes'
    `+0x28` words keep their instantiation values through open
    and through selection (DR-verified armed, zero writes), so
    native menu visibility does not depend on clearing Disable
    there — the port's `Disable=1` symptom likely stems from
    HUD_intermission (unported) never initializing menu content
    (text slots, menu_bg_ram, FlashModel), not from a missing
    flag-clear. Static: `@6CA2DD` body (slot `[0x12AE994]` →
    `@4135D3`) enables `params+0x70` via `@62E110` and disables
    `params+0x78` via `@62E140` in one branch; `@6D2B30` (0x11F)
    enables Cache+0x29C via the `@44F946` clone and disables
    params+0xA0..0xAC nodes. Which of these is the menu-open
    path (if any) is unresolved — none fired SetFlags on menu
    nodes during the traced open.
  - External check (2026-12-13): `TODVita-src.zip` (static
    recompilation port) inspected — contains no reusable port code
    for this: game code is generated at build time from the GOG
    TOD.exe (SHA `84c2d453…`, a different, DRM-free build from
    ours `d0335df0…`) and is excluded from the zip; its hand-written
    glue (input bridge, trophies, display) has no HUD/menu logic
    beyond the standard control-name table. Their recompiler could
    in principle decompile GOG-build equivalents, but no GOG exe
    is present on this host.
  - Remaining Windows-side tasks:
    - [x] Exact enabler PC: **there is none for the menu nodes'
      flag words** (see findings above: DR-verified zero writes
      load→selection; helpers `@6CD890`/`@6C5CE0`/`@6CA2DD` contain
      no direct `[reg+0x28]` writes, only `@62E140`/`@62E110`
      helper calls + TriggerGlobal sends). Live tracing was fixed
      and validated on SysWOW64 ping (native DBGUI event codes,
      WOW64 BP/step codes `0x4000001F/1E`, `Wow64*ThreadContext`
      with ALL flags) — earlier freezes were tracer bugs
      (wrong event-code gate + zeroed contexts), not SecuROM.
    - [x] Parent node `0x10062C` identified from the dump: name
      prop 15 = `"DemoNode"` (block at `0x48FFAE0` in the menu
      dump; also no create record — plain container).
    - [x] Parent chain above `DemoNode`: fragment prop7 walk
      shows `DemoNode` is root (parent ref 0); its children in
      the overdose pool are InMenu `0x10062D`, RealMenu
      `0x10062E`, then `0x10062F`–`0x100636` + `0x102967`. No
      script-bearing ancestor exists above it.
    - [x] Menu selection traced **statically** (live tracing
      blocked by SecuROM attach behaviour above): method ids are
      `0x20E`–`0x211` on the HUD_intermission node (see controller
      finding); mission-load path is thread `@6CECE0` one-shot
      `@6CD890` → global `0x403` to Cache+0x254 node →
      master_control_load_ctrl method `0x403`. `@6CA2D0` body
      still needs a post-selection dump (slot `[0x12AE994]`
      unresolved at menu).
      Superseded 2026-12-13: the slot target was resolved statically
      (`[0x12AE994] → @4135D3`, see above), and the reference binary
      is now `TOD-GOG.exe` (repo root), where `@6CA2D0`'s body sits
      in place at the thunk VA (`mov 0xa3b75c,%edi` at `0x6CA2D7` =
      the old dump's `0x6CA2DD` continuation). No Windows dump is
      needed for `@6CA2D0`; likewise the "no GOG exe on this host"
      note above is stale.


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

- [x] `@893B30` — ModelsList tag walk (ported 2026-12-14 from TOD-GOG.exe plaintext: `Scene::_893B30` + `_894850`/`_894860` tag helpers + `_893A50` script-state reset)

- [x] `@892B10` — `RealtimeFolder::Instance` realtime walk (ported 2026-12-14 from TOD-GOG.exe plaintext: RealtimeFolder::_892B10 + Node::_88E1E0)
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

- [x] `@894BF0` — `Scene` rewind-buffer flush (`__thiscall`, no args, (ported from TOD-GOG.exe plaintext; cluster below ported 2026-12-14)
  gated on `Scene+0x1AC` at `@897B02`).
  - Thunk: `jmp [0x12AFE6C]` = `0x013162A0`; `.securom`
    `push $0x13162AA; call FUN_CB86D0` then VM bytecode.
  - Port stub: `TOD1/Scene.cpp:370` (`// TODO (blocked)`), consumer
    `Scene::m_FlushRewindRequested`.
  - **Cluster, not one function** — its helpers must be dumped in the
    same session or the port is still dead-ended:
    - [x] `@894A80` `ResetRewindBuffer` — ported 2026-12-14 (GOG plaintext; was thunk `[0x12AF7FC]` = `0x013142F0` in the old dump).
    - [x] `@8AAE20` — ported 2026-12-14 (`TransactionBuffer::_8AAE20`; was thunk `[0x12B0080]` = `0x013163A0`).
    - [x] `@8AAD20` — ported 2026-12-14 (`TransactionBuffer::_8AAD20`; was thunk `[0x12AFA04]` = `0x013143D0`).
    - [ ] `@8AAB70` — **not a function in the port.** Correction
      2026-12-13: an earlier version of this line called it "plaintext
      but unported". There is no `@8AAB70` member, stub or body in
      `TOD1/TransactionBuffer.*` — the VA appears only inside a comment
      at `Scene.cpp:329`. `TransactionBuffer.h` declares exactly
      `@8AADA0` (ctor), `_8AA1F0`, `@8AA350` (`DeleteChangesInBlocks`).
      Correction 2026-12-14: a real body DOES exist in TOD-GOG.exe
      (`@8AAB70`: `push esi; mov esi,ecx; test [esi+0x18]` accessor,
      plaintext) -- still unported; its callers sit in the unported
      rewind-record / load-drain paths.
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

**Correction 2026-12-14 (GOG re-census, no Windows dump needed):**
in `TOD-GOG.exe` every function below is plaintext. `@891180` is
`PlaceHolder::GetCollisionPivot` (already ported; verified against
the GOG body -- signed pivot compare, `@9CD420` log, -1 on
out-of-range); `@8A63E0` = lazy container index build (calls
recursive append `@8A6360`); `@8C8830` = 0x4C `ProbeContactRecord`
struct copy. Builder `@8C67A0` spans `@8C67A0-@8C73C0` (~660 insns,
callees: `@891180` x2, `@854130` x2, `@8A63E0`, `@884860`, `@4842C0`,
`@8C8AD0`, `@8C8830`, `@4684E0`); resolver `@8C73C0-@8C7C30` (~540
insns) also calls `@8B62B0` (Update_Impl) and `@88B910`/`@8923A0`;
resolver `@8C7C30` additionally walks `@8BD890`/`@8BC640`/`@8BB260`/
`@8C5190` and the Update_Impl loop helpers `@8A6470`/`@8A64B0`
(all plaintext, unported). Remaining work is porting, not dumping:
builder + both resolvers + `@854130`/`@8C8AD0`/`@8A63E0` + probe
Update_Impl loop. The SecuROM-era questions below are answered by
the GOG bodies (`@891180` returns the signed collision pivot or -1;
`@8C8830` copies one 0xA0 query-entry record — the earlier
76-byte ProbeContactRecord label was wrong on size, verified
in asm). **Ported 2026-12-14** (see below).

- [x] `@891180` — pivot index lookup, called at `@8C68B6` and
  `@8C691D`. Thunk `[0x12AF1F4]` = `0x01314340`. Supplies the index
  that every later lookup keys off, so nothing else can be ported
  faithfully first. (Note: the port has a `Placeholder::GetCollisionPivot`
  for this VA, but that is the *scripted* getter, not this native body.)
- [x] `@8A63E0` — thunk `[0x12AF418]` = `0x01314410`, called at
  `@8C67C6` under an `m_Flags < 0` test (lazy index build).
- [x] `@8C8830` — thunk `[0x12B01A8]` = `0x01318AB0`, called at
  `@8C6E96` to append one record to the query result container.
- [x] Questions to answer: what index does `@891180` return (pivot vs
  triangle list, and what does it return on out-of-range), what state
  does `@8A63E0` populate so the `js` branch can be modelled, and what
  exact record layout does `@8C8830` append (size and field order)?
  Answered from the GOG bodies: `@891180` returns the signed pivot
  index or -1; `@8A63E0` rebuilds `CollisionInfo::m_List_1` via the
  recursive `_8A6360` append and clears the dirty sign bit;
  `@8C8830` is a 0xA0 memcpy append (not a 0x4C record copy).

**Ported 2026-12-14:** the whole cluster — builder `@8C67A0`, both
resolvers (`@8C73C0`/`@8C7C30` in Node.cpp), `Update_Impl @8B62B0`,
`IsLineColliding_Impl @8B7000`, `GetClosestNode_Impl @8B8720`, and
their ~50-function helper closure (container grows
`@889F70/@488060/@488660/@892080`, quad-tree collectors/seeds,
contact queries, hull/simplex tests) — from TOD-GOG.exe REA
pseudocode + asm. Remaining open items below (`@872A60`, the 44
dynamic exits) were not reached by the GOG closure and stay open.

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
- [x] Verified the Linux build under Xvfb with the intro videos shortened
  in GDB. Enter at the title opens the five-row menu. Up and Down move
  the highlight and wrap between New Game and Quit Game.
- [ ] Verify Enter on each row once confirmation is ported.
- [ ] Note any newly found helpers/callees back into this file with
  their VAs so the next session does not re-dump them.

## Remaining large script bodies — receiver dump needed

These bodies have all their callees ported, but the `ecx` receiver at a
few call sites is a heap list/struct value that static disassembly
cannot prove. A runtime dump of `ecx` at the listed call address
settles each item. Tick an item once its receivers are recorded here.

### `@72E350` (`master_control.h`, `State_72EE10`)

- [ ] `0x72E72E` `TriggerGlobalScript(0x30D)` — `ecx` = selected Cache-0x510 element, or another node?
- [ ] `0x72E752` `CallPropertySetter(0x280, 2)` and `0x72E76E` `CallPropertySetter(0x282, 1)` — is the second receiver the same element? (the `s_genericres` slot reads 0 there)
- [ ] `0x72E781`/`0x72E794` property `0xA89`, `0x72E7AB` property `0xA8A`, `0x72E7C1` `AddScriptProperty(3)` — receiver node in each.
- [ ] Nested loop `0x72E800`/`0x72E90F` `_86B4B0(4)` and `0x72E828`/`0x72E863`/`0x72E938` outer-list index (element 0 vs 1).

### `@846580` (`weapon_shell.h`, `State_848AA0`/`State_848C40`)

- [ ] `0x846xxx` `@869E80`/`@86A6A0`/`@86B4B0` receivers (tracker: `scripts/ecx_stack_tracker.py 0x846580 0x846f1a`).
- [ ] Shape of the `0xD7` message record passed at the end (11-word `{node, params[0x24], node2, element, dir.xyz, pos.xyz, flag}` layout is the current read).

### `@8086B0` (`vehicle_ai.h`)

- [x] `0x808878` `GetWorldPos` receiver — STATICALLY CONFIRMED from `TOD-GOG.exe` (`.text` VMA `0x401000`, SecuROM-stripped, real body at VA). Disasm `0x80886f-0x808878`: `mov edx,[ecx+4]; mov ecx,[edx+4]; mov ecx,[ecx+eax*8]; call 0x88CA80` = segmented `list(entity)` walk `[[listWord+4]+4 + elem*8]` then `GetWorldPos` (`@0x88CA80`, per port comments). Receiver is the `list(entity)` element `Node*`; port = `Helper_8086B0` `TOD1/scripts/vehicle_ai.h:4891-5037` (`ListStorageElemWord(listWord, 8/3, elemSize65)` -> `firstElem`/`elem3` -> `GetWorldPos`, `:4944-5012`).
- [x] `0x808959`/`0x808B00` vtable `+0x14` call and `params[0x38]`/`params[0x39]` field writes (`piVar2[0x16]`) — object type CONFIRMED = the same `list(entity)` vehicle placement/steer `Node*` targets `p38`/`p39` (`params[0xE0]`/`params[0xE4]`; `vehicle_ai.h:4951-4952`). Disasm: `mov ecx,[esi+0xe0/e4]; mov edx,[ecx]; movss [ecx+0x58],xmm0; call [edx+0x14]` (`0x80894c-0x808959`, `0x808af3-0x808b00`); the `+0x58` float write matches the port's `*(float*)((char*)p39+0x58)=1.25f` (`:5030`), and the vector-arg virtual is the placement/orient/attach family the port models via `SetWorldPos`/`Move`/`GetOrient`/`SetOrient`/`Instantiate`/`CallPropertySetter(0xF3,1.5)` (`:4955-5043`). Residual naming only: exact `Node` vtable slot `+0x14` symbol not resolved from stripped `.rdata` (indirect call); no ecx/dynamic-exit/SecuROM closure needed for the receiver/object type.

---

## Vehicle drivability: replace the Linux bridge car with the original enter→drive→exit flow

Live source (`linux-port` @ `5bbebe1` + uncommitted WIP). The only working drivable car is a
developer kinematic hack, `BridgeDriveCar` in `TOD1/Scene.cpp` (struct ~365–531, static
`bridgeCar` 533; reveal/spawn near player 2377–2390; per-frame `Update` 2554; F-toggle
enter/exit + W/S throttle + A/D steer inside `Update` 486–530; HUD enter-after-load 2500–2536).
Its own comment (`Scene.cpp:360`) states the native `car_move_ctrl`/`vehicle_ai` pipeline is
not driven by the Linux startup/mission bridge. The dev bridge bypasses the normal
frontend→load→mission-director flow: `BRIDGE census ... missionNamed=0 missionThreads=0
lists=0 depth=-1 state=-1`, and ENTER/interact trigger folders do not fire for the
teleported bridge player (`PROGRESS.md:389`). The real script classes are already ported
(thousands of lines); the gap is live director/trigger/input ownership, traffic activation,
a set of remaining stubs, and runtime confirmation of the enter/exit chain.

The following need the GOG/Windows closure (GDB/Frida/REA-GOG) or an interactive real-display
playtest. Static disassembly plus the headless Xvfb/llvmpipe run cannot settle them: blind
XTest input does not reliably reach a focused player during the slow intro/menu, and the
Release PIE lacks the gdb type info for the documented `BinkHandle->Frames` skip. Tick each
item with the runtime receiver/caller/state when dumped; log newly found callees back here.

### Enter / interact / exit chain (`character_Inside_vehicle_Move_ctrl.h`, `vehicle_root.h`)

- [ ] `Trigger_Condition_Vehicle` class `@0x7FAEA0`, park/thunk `@0x7FA680` (Node; 16 members /
  12 methods / 8 states; `PLACEHOLDER_SCRIPTS_PLAN.md:206`). Callers of `0x7FA680`/`0x7FAEA0`
  in the GOG closure; exact condition + control/message that fires ENTER for a nearby
  `vehicle_root`; why it never fires for the stage-7/START-folder teleported bridge player
  (player Node ownership / trigger-folder registration / mission list state).
- [ ] `vehicle_root` ctor `@0x825CC0` (Model, 37 AddMember); field_60/park handler
  `@0x824A70`; thread handlers `@0x8246C0` / `@0x824650`. Map methods `0xC0 @0x8255F0`,
  `0xC1 @0x825610`, `0xCA @0x825C40`, `0xD7 @0x825840`, `0x13A @0x824B80`, `0x13B @0x824F90`,
  `0x13C @0x824AF0`, `0x15F @0x825790`, `0x161 @0x8250D0`, `0x162 @0x825210`,
  `0x163 @0x825650`, `0x164 @0x825750`, `0x165 @0x8257B0`, `0x166 @0x8257D0`,
  `0x167 @0x825BE0`, `0x168 @0x825C80`, `0x169 @0x8246C0`. For each: ENTER-vehicle vs EXIT
  vs park/drive role; the direct-send message ids (-2/-3/-0x14/-0x20 in port comments) and
  target nodes; thunk/slot and callers in the live director.
- [ ] `character_Inside_vehicle_Move_ctrl`: exit setup `Helper_543D90` (state `0x544960`,
  method `0x322`; sends -4, `TriggerScript`, `Helper_543B00(0)`, `CallPropertySetter(0x28,1.0)`);
  park/field_60 `Handler_544670`; install states `0x658` (`Handler_54A780`/`Handler_544A40`,
  `GlobalScriptsArray[199]` via `@0x48CDF0`), `0x65B` (`Handler_54A720`/`Handler_54C5D0`),
  `0x194` (`0x557E50`/`Handler_544A40`/`Handler_54D080`), `0x313 @0x548090`,
  `0x622 @0x548C50` / `0x548C80`, `0x623`, `0x218 @0x54AFD0` (marker 0x2C), `0x254 @0x557E00`.
  Record the full enter→inside→drive→exit state machine, the control IDs/inputs, what
  `GlobalScriptsArray[199]` is, and vehicle/character attachment (prop 7 parent ref →
  nodeId `0x10062C`; `Missions` nodeId `0x10003B` prop 9; see `MENU_DUMP_CHECKLIST.md:151`).
- [ ] `car_move_ctrl` (9920 ln; `Helper_4F93E0_Modelled`, `Helper_4F2040_Modelled`,
  `Helper_4FDD70` op11 raw-value fix; one open item `PROGRESS.md:3193`). Confirm the live
  throttle/steer/brake/handbrake/wheel/collision input path and what `car_collide.h`
  (13 ln) still lacks; ecx/receiver at any `call [reg+0x..]` dynamic exit.

### Traffic activation / spawn (why pool roots start Disabled/Invisible)

- [ ] `traffic_vehicle_placeholder` `VmCall_7C5350` (init a traffic vehicle; WIP adds a
  `ScriptExecutionContext` receiver guard), `VmCall_62BF90` + the 4 completed stubs;
  `HANDLER_BACKLOG.md:189` lists 17 remaining. Dump what activates `Vehicle01..05` pool
  roots and spawns traffic from `database_traffic_point` /
  `database_trafficPlaceholderResources` / `database_vehicle_*` (.naz) — the real
  replacement for the `BridgeDriveCar::reveal` flag-clear workaround (`Scene.cpp:416-425`).
- [ ] `trafficsystem_admin` (6416 ln, 3 stubs; 4 done), `trafficsystem_vehicledata` (117),
  `vehicle_placeholder` (4823 ln, 25 markers), `vehicle_navigator` (2231),
  `vehicle_teleport_safe_point` (`@0x832640`, thunk `@0x8321A0`): spawn/activation, traffic
  director ownership, safe-point/teleport, and remaining VmCall receivers.

### Driving AI / sound / camera gates

- [ ] `vehicle_ai` `@8086B0` (open receiver item above) and class `@0x80FCD0`, thunk
  `@0x803A50` (55 members / 47 methods / 75 states); `HANDLER_BACKLOG.md:34` 43 backlog;
  `PLACEHOLDER_SCRIPTS_PLAN.md:561` gate-skeleton steering/sound blocks and ~47 states /
  12 gates remain; 8 stubs done (`VmCall_62BF90`, `Helper_62E1B0/803570/808480/8091F0`).
  Dump gated steering/sound/exit behavior and resolve dynamic-exit targets.
- [ ] Which send reaches the AICtrl's driving states and through which receiver. Port state
  (2027-01-02): with the `_48A7E0` frame-order fix the attach completes for `Vehicle01..05`
  — `INITHANDLED` 0x13A/0x13B on every `vehicle_root`, then
  `vehicle_ai::State_803B10` runs and fills the AICtrl's `params+0xFC` with the live
  `MoveCtrl` node (`VELTRACE enter13B ... parent48=...car_move_ctrl,live=1`). What never
  happens is the point/angular velocity store: `VELTRACE pointvel off=0x1EC/0x1FC/0x298`
  prints nothing, i.e. no state that calls @0x4CF3C0/@0x4CF430/@0x932560 ever runs because
  nothing sends the AICtrl `0x123`/`0x124`/`0x17E`/`0x17F`/`0x16B`/`0x16D`. Dump, in the GOG
  closure, the sender of those command ids to a `vehicle_ai` node (mission/traffic director,
  `traffic_vehicle_placeholder::VmCall_7C5350`, or `vehicle_root` state @0x824B80) and the
  `ecx` receiver at each `call [reg+0x..]` into the velocity setters.
- [ ] `Vehicle_sound_ctrl` class `@0x831260`, thunk `@0x8265A0` (70 members / 48 methods /
  76 states; 24 markers); `VehicleSoundStopped` command id; remaining VmCall /
  `_86B4B0(0x31/0x32)` sound-buffer receivers (the WIP `camera_sound_ctrl.h` `State_4BB8F0`
  args/slot fix is the same callback-buffer class of bug).
- [ ] Follow-camera + HUD + exit-to-on-foot: what the native inside-vehicle camera/HUD
  (`HUD_root` 0x161/0x280/0x284 enter-game path, `Scene.cpp:2500-2536`) and
  `Vehicle_sound_ctrl` expect on enter/exit; how `character_Inside_vehicle_Move_ctrl`
  hands control back to `character_Normal_Move_ctrl` / `vehicle_root` park on exit.

### Director / startup bypass (root cause)

- [ ] GOG closure: what mission/thread/list/depth/state the normal frontend→load→mission
  flow establishes that the Linux startup bridge bypasses (`Scene.cpp:360-364,1940,2062,
  2469-2536`; census `missionNamed=0 missionThreads=0 lists=0 depth=-1 state=-1`). Resolve
  the 44 dynamic exits (`MENU_DUMP_CHECKLIST.md:487-500`) and the title→menu Enter flow
  (`MENU_DUMP_CHECKLIST.md:519-521`); record why `Trigger_Condition_Vehicle` /
  ENTER-interact and weapon-enable folders do not fire for the stage-7 teleported player
  (`PROGRESS.md:389-390`). This director/trigger ownership is the main thing that must be
  live before `BridgeDriveCar` can be retired without losing the only working car.

### Source-side work that does NOT need the Windows dump (continue here)

- Finish named vehicle stubs from `HANDLER_BACKLOG.md` / `PLACEHOLDER_SCRIPTS_PLAN.md`
  (`traffic_vehicle_placeholder`, `trafficsystem_admin`, `vehicle_ai` gates,
  `Vehicle_sound_ctrl` VmCalls) using the existing port comments + RE decompilation.
- Keep the WIP correctness fixes (command/message IDs via `GetCommandByName`, XYZW/WXYZ
  orientation, `GameplayEssentials` movie/player chain, traffic receiver context guard,
  list/sound args); keep `build-ammo/tod_native` green after each.
- Once enter/drive/exit is wired to the real pipeline and verified (real-display playtest,
  or an instrumented run logging player position / vehicle / control IDs), gate/remove
  `BridgeDriveCar` (`Scene.cpp:360-533,2377-2390,2508-2555`) and the MM010/stage7 dev
  teleport/wire-ride scaffolding without regressing the restored menu/load/HUD flow.

# Dump checklist — functions needed to make the main menu work

Context: the Linux port reaches the overdose (main-menu) scene fine
(title confirm → `LoadScene(overdose.scene)`), but in that scene
`RealMenu`/`InMenu` and every menu item node (`Missions`, `Arcade`,
`Settings`, `Sound`, `Ctrl_setup_*`) stay `Disable=1`, the loading
overlay is never dismissed, and no thread enables the menu.

The missing piece is the native VM-helper layer in `IntroMain`:
`VmCall722810` and `VmCall7227F0` in
`TOD1/scripts/IntroMain.h` are documented no-op stubs because their
bodies sit behind SecuROM thunks with no plaintext code in the
static image. Porting them needs a **runtime-decrypted dump** of the
original executable. That is what this checklist is for.

Target image (already unpacked, no SecuROM launcher needed beyond
letting it self-decrypt in memory):

- `TOD_full.exe` (unpacked_no_dvd), SHA-256
  `d0335df01150f56d4cc01d390ebc618da2d5a6bb138129f58431fb6f4c3ffab1`
- 32-bit image, preferred base `0x400000`; all addresses below are VA.

How to dump (per function): run the exe until the relevant code is
decrypted (boot to title at minimum), dump the full process memory
image with its load base, then disassemble/decompile at the VA.
Record for each function: entry signature, callees (census), and
answers to the questions listed under it.

## P0 — menu-blocking VM helpers

- [ ] `@722810` — VM helper behind `VmCall722810`
  - Thunk: `jmp *[0x12AF6AC]`; slot `[0x12AF6AC] = 0x01319BF0`
    (`.securom+0xC9BF0`). Port stub: `IntroMain.h:575`.
  - Derived contract from call sites: `VmCall722810(thread, &nodeSlot)`
    with `ScriptThread::CurrentScriptNode` preset to
    `IntroCommonScriptNode` by the caller; callers test
    `thread->m_CallStackRef` afterwards and bail when set (i.e. it is
    a VM script call that may suspend the thread).
  - Main callers: `MenuBuilder_723E70` Textboxes walk + per-language
    flag/textbox setups (`IntroMain.h:630,732,746,795,809`),
    `State_727930`/`State_726DA0` setup sequences (`IntroMain.h:2149,2728`),
    `Handler_726440` (3 sites), `State_727290` (`IntroMain.h:2154`).
  - Questions: which VM scriptlet/procedure does it dispatch (id?
    table?) · when exactly does it set `m_CallStackRef` · what does
    it write to the passed node (position/size/flags/text slot/
    opacity?) · callee census.
- [ ] `@7227F0` — VM helper behind `VmCall7227F0`
  - Thunk: `jmp *[0x12B0910]`; slot `[0x12B0910] = 0x01317290`
    (REA `thunk_FUN_01317290`). Port stub: `IntroMain.h:1473`.
  - Derived contract: `VmCall7227F0(thread, &uint32Slot)`, same
    `CurrentScriptNode = IntroCommonScriptNode` preset/restore and
    callstack-ref bail pattern as `@722810`.
  - Main callers: `Handler_725980` ×5 (call sites `0x725EC2`,
    `0x725F05`, `0x725F47`, `0x725F8A`, `0x726017`),
    `Handler_726440` ×6, `Handler_7273E0` (site `0x7278A4`),
    per-textbox binds in `Handler_725980` cases B–F.
  - Questions: same as `@722810` — dispatched scriptlet id, ref-set
    condition, node/parameter writes, callee census. Note whether it
    is the same dispatcher as `@722810` with a different entry.

## P0 — menu-open logic in the overdose scene

- [ ] Identify the scriptlet that opens the menu natively: find what
  clears `Disable` (flag bit 0) on `RealMenu`/`InMenu` and on the menu
  item nodes (`Missions`, `Arcade`, `Settings`, `Sound`,
  `Ctrl_setup_use/weapon/vehicle/move`, all `script=HUD_menues`) when
  the main menu appears in the original game.
  - Suggested method: in the native run, set a hardware write
    watchpoint on the `Missions` node's flags word just before the
    menu opens; record the writer PC and dump that function.
  - Also identify which script/class is attached to `RealMenu` /
    `InMenu` in `overdose.scene` (in the port their `m_ScriptEntity`
    reads empty) and which method id (cf. `HUD_menues` methods
    `0x11F/0x13A/0x161/0x1FB`, `TOD1/scripts/HUD_menues.h`) the
    scene-Start broadcast reaches on them.
  - Questions: entry conditions · which nodes it enables and in what
    order · how it dismisses the loading overlay (`LoadingTB` /
    LoadScreen textboxes) · what it triggers on selection
    (New Game → mission load path).

## P1 — secondary SecuROM thunks in the same handlers

- [ ] `thunk_1319a40` / `thunk_1312880` — String ops on the sound node
  name in `Handler_725980` case 2 (`IntroMain.h:1898`); currently
  no-op stubs. Likely cosmetic (sound node naming) — confirm.
- [ ] `thunk_13147e0` — String op on a local buffer in
  `Handler_726440` (`IntroMain.h:2274`); currently a no-op (local
  stays 0). Confirm what it computes.
- [ ] `@485E20` formatter — thunk via `LAB_012F9260` (`.securom`),
  format `"%i"` at `DAT_009C10AC`, used by `Handler_7273E0`
  (`IntroMain.h:2712`). Already replaced with `snprintf` in the
  port; dump only if its result is used beyond printing the counter.

## After dumping

- [ ] For each dumped body: census callees first, then port into
  `VmCall722810` (`IntroMain.h:575`) / `VmCall7227F0`
  (`IntroMain.h:1473`) keeping the documented contracts (caller
  preset/restore of `CurrentScriptNode`, callstack-ref bail).
- [ ] Rebuild (`cmake --build build --target tod_native step8_tests`)
  and verify headless: title → confirm → overdose scene loads →
  `RealMenu`/`InMenu`/menu items leave `Disable=1` → screenshot
  shows the main menu → selection (arrows + Enter) responds.
- [ ] Note any newly found helpers/callees back into this file with
  their VAs so the next session does not re-dump them.

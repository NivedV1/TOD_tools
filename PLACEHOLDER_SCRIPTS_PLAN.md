# Placeholder scripts plan — 38 stub files, 20 steps, parallel subagents

> Tick boxes as steps complete (`- [ ]` → `- [x]`). Goal: replace every
> `// TODO: add members and methods to <Class>.` placeholder in
> `TOD1/scripts/*.h` with a native-order registration plus ported handler
> bodies, following the `Trigger_Root_Menu.h` precedent.

## Scope (verified 2026-12-13)

38 files, all currently 16-line stubs (`Scriptbaked` ctor + TODO +
`CalculateSize()`, zero `AddMember`/`AddMethod`). All 38 classes are already
`#include`d in `TOD1/ScriptDatabase.cpp` (399 script includes total) and each
file ends with `Class::Create();`, so filling `Create()` registers the class
with **no shared-file edits** — this is what makes parallel ownership safe.

| Family | Count | Files |
|---|---|---|
| `Trigger_Root*` + siblings | 5 | `Trigger_Root.h`, `Trigger_Root_Mission.h`, `Trigger_Root_ZAP.h`, `Trigger_direct.h`, `Trigger_Lock_To_Mounted_Weapon.h` |
| `Trigger_Activate_*` | 8 | `Trigger_Activate_Reset_Character.h`, `Trigger_Activate_Sound.h`, `Trigger_Activate_Text_Effect.h`, `Trigger_Activate_Trig_Noaction_Reactivate.h`, `Trigger_Activate_Tutorial.h`, `Trigger_Activate_Tutorial_Ctrl.h`, `Trigger_Activate_Vignette.h`, `Trigger_Activate_Weapons.h` |
| `Trigger_Condition_*` | 8 | `Trigger_Condition.h`, `Trigger_Condition_Base_Type.h`, `Trigger_Condition_Counter.h`, `Trigger_Condition_Logical.h`, `Trigger_Condition_Mission.h`, `Trigger_Condition_Mission_More.h`, `Trigger_Condition_UserType.h`, `Trigger_Condition_Vehicle.h` |
| Vehicle | 7 | `VehicleRepulsor.h`, `Vehicle_sound_ctrl.h`, `vehicle_ai.h`, `vehicle_navigator.h`, `vehicle_placeholder.h`, `vehicle_root.h`, `vehicle_teleport_safe_point.h` |
| weapon + tutorial + misc | 10 | `weapon_effects_ctrl.h`, `weapon_placeholder.h`, `weapon_shell.h`, `weapon_shell_move_ctrl.h`, `Tutorial_pc_index_root.h`, `tutorial_ctrl.h`, `vaporize_object_placeholder.h`, `virgilio_sign.h`, `wear_placeholder.h`, `wind_mill.h` |

## Global rules (every subagent prompt embeds these)

- **Reference binary is `TOD-GOG.exe`** (repo root; see `AGENTS.md`). Same
  2005 build/VAs as the old dump, SecuROM stripped — former thunk sites hold
  real bodies in place. Never use `TOD_full.exe` addresses for new work.
- **Disjoint ownership:** each subagent edits only its batch's files (plus its
  own census fragment, wave 1). No edits to `ScriptDatabase.cpp`, shared
  headers, or this plan file — results go back to the coordinator, who merges.
- **Precedents to copy, in order:** `TOD1/scripts/Trigger_Root_Menu.h`
  (ctor `@0x7FF830` header comment, native-order `AddMember`/`AddMethod`/
  `AddLocal`, shared `ParkHandler`, `PollWord_869E80` helpers) →
  `character_root.h` (full dispatcher port) → `character_player_ai.h`
  (park-shaped registration + TODO census format).
- **Extraction recipe** (the method behind the 2026-12-12 census,
  `PROGRESS.md:262-271`): class-name string xref in `.rdata` → ctor disasm
  (`objdump -d TOD-GOG.exe`) → the ctor calling the `Scriptbaked` ctor
  `@0x48A530` → read off `AddMember` (id, default/null, arg3), `AddMethod`
  triples (push order: state, thread VA, method id), `AddLocal`
  (thread VA, type), and the `field_60` handler VA.
- **Purpose comments:** every new function gets a purpose comment (role in
  engine/game, when it runs, what it operates on) + native `@VA`, per
  `AGENTS.md` commit/comment habit. No invented bodies for thunk/blocked
  callees — document the blocker at the call site instead.
- **Builds are coordinator-serial:** subagents do not run CMake (parallel
  builds collide); the coordinator builds once per wave gate (steps 7, 12, 17).

## Wave structure — 20 steps

```
Step 1  (serial)   Playbook + census harness
  ├─ Steps 2–6     (parallel ×5)  Wave 1: extraction census per family
  ├─ Steps 7–11    (parallel ×5)  Wave 2: registration scaffolding
  ├─ Steps 12–16   (parallel ×5)  Wave 3: handler body ports
  └─ Steps 17–20   (serial)       Build, smoke, recount, land
```

Launch each wave as five `general` subagents in a single turn (one per
message). Reuse the wave-1 `sessionID` for the same family's wave-2/3 steps
when available, so extracted context carries over.

---

### Step 1 — Playbook + census harness (serial, coordinator or 1 subagent)

- [x] Write the shared subagent brief (global rules above + precedents) as a
      reusable prompt block; confirm `objdump -d TOD-GOG.exe` works and time
      it (full `.text` disasm is ~1.7M lines — cache it under
      `/tmp/opencode/todgog.asm` and grep it, don't re-disassemble per file).
- [x] Define the census fragment format (one TSV per wave-1 subagent,
      `.scratch_disasm/placeholder_<family>.tsv`):
      `class, ctor_va, scriptbaked_base, n_members, n_methods, n_locals, field60_va, handler_vas`
- [x] Verify the recipe end-to-end on `Trigger_Root_Menu` (known answer:
      ctor `@0x7FF830`, 31 members, 5 methods, 3 locals, `field_60=@0x7FE2B0`)
      — the harness must reproduce it exactly before wave 1 launches.

**Step 1 results (2026-12-13):**
- `TOD-GOG.exe` SHA-256 `84c2d453…c30` matches `AGENTS.md`.
- `objdump -d TOD-GOG.exe` → `/tmp/opencode/todgog_step1.asm`, 1,735,069
  lines in 4.8 s; md5 identical to the earlier cache (`5a902be7…`).
- Harness: `.scratch_disasm/extract_ctor.py` (gitignored scratch, shared by
  all wave subagents in this workspace) — finds the name-string VA, follows
  the `push` to the `call 0x48A530` (`Scriptbaked` ctor,
  `ScriptDatabase.h:171`), walks back to the int3-aligned function start,
  segments to the first `ret` after `call 0x48AA60` (`CalculateSize`), counts
  `AddMember @0x48AF10` / `AddMethod @0x48A690` / `AddLocal @0x48A700`
  (`ScriptDatabase.h:175-177`) and the `movl $va,0x60(%reg)` field_60 store.
  Native `AddMethod` push order is (state, thread, id); port order is
  `AddMethod(id, methodHandler=thread, stateHandler=state)`.
- Known-answer check PASSES exactly: `Trigger_Root_Menu  ctor=7ff830
  string=9c9f90 members=31 methods=5 locals=3 field60=7fe2b0`, methods
  `0x13a/7fe2b0/7ff7c0, 0x13c/7fe2b0/7fe320, 0x212/7fe2b0/7ff790,
  0x213/7fe2b0/7fe7c0, 0x214/7fe3b0/7ff800`, and all 31 member ids/defaults
  in native order match the ported `Trigger_Root_Menu.h` `Create()`.

### Wave 1 — extraction census (steps 2–6, all parallel)

Each subagent: for every file in its batch, run the extraction recipe against
the cached disasm, write its TSV fragment, and return a per-class summary
(ctor VA, counts, handler VA list, shared-shape notes vs. siblings). No
source edits in this wave. Watch for: name strings referenced from more than
one ctor (pin the one calling `@0x48A530`), and classes sharing one ctor body
with different name strings.

- [x] **Step 2 — Root batch (5):** `Trigger_Root`, `Trigger_Root_Mission`,
      `Trigger_Root_ZAP`, `Trigger_direct`, `Trigger_Lock_To_Mounted_Weapon`.
      Anchor: `Trigger_Root_Menu.h` (park bodies byte-identical — flag any
      handler VA that matches a Menu handler).
- [x] **Step 3 — Activate batch (8):** all `Trigger_Activate_*`. Note which
      thread/proc VAs are shared across the batch (likely one shape,
      differing poll/send targets).
- [x] **Step 4 — Condition batch (8):** `Trigger_Condition` + all
      `Trigger_Condition_*`. Establish the `Base_Type` dispatch shape first;
      the other seven likely hang off it.
- [x] **Step 5 — Vehicle batch (7):** `VehicleRepulsor`, `Vehicle_sound_ctrl`,
      `vehicle_ai`, `vehicle_navigator`, `vehicle_placeholder`,
      `vehicle_root`, `vehicle_teleport_safe_point`. Note `vehicle_placeholder`
      is also referenced from `Node.cpp` — record where.
- [x] **Step 6 — weapon/tutorial/misc batch (10):** `weapon_effects_ctrl`,
      `weapon_placeholder`, `weapon_shell`, `weapon_shell_move_ctrl`,
      `Tutorial_pc_index_root`, `tutorial_ctrl`, `vaporize_object_placeholder`,
      `virgilio_sign`, `wear_placeholder`, `wind_mill`.

**Wave-1 gate (coordinator):**
- [x] Merge the 5 TSV fragments into one census (38 rows); sanity-check totals
      against the 2026-12-12 census scale (avg ≈ 14 methods + 15 locals +
      field_60 per stub script → expect roughly 500–600 methods, 550–650
      locals across the 38). Rebalance wave-3 batches by extracted handler
      count if a family is heavily skewed.

**Wave-1 gate results (2026-12-13): PASS.**
- 5 TSV fragments (`placeholder_root|activate|condition|vehicle|misc.tsv`)
  merged to **38 rows, all FOUND, zero NOT_FOUND, zero manual-parse
  corrections**. Per-batch totals:

  | batch | classes | members | methods | locals |
  |---|---|---|---|---|
  | root | 5 | 77 | 37 | 21 |
  | activate | 8 | 156 | 49 | 11 |
  | condition | 8 | 114 | 70 | 47 |
  | vehicle | 7 | 249 | 172 | 270 |
  | misc | 10 | 161 | 99 | 145 |
  | **total** | **38** | **757** | **427** | **494** |

- Independent verification: a second, separate counter re-segmented each of
  the 38 ctors (start = int3-aligned head of the `call 0x48A530` site, end =
  first `ret` after `call 0x48AA60`) and recounted `0x48AF10`/`0x48A690`/
  `0x48A700` plus the `movl $va,0x60(` store. **Result: 38/38 ctors agree**
  with the TSVs on members, methods, locals and field_60.
- The plan's earlier 500–650 method/local scale guess was wrong; the real
  totals are 427 methods / 494 locals. Wave-3 balancing must use these.
- Bases seen: `Node` (31 classes), `PlaceHolder` (3: `vehicle_placeholder`,
  `vaporize_object_placeholder`, `wear_placeholder`), `Model` (2:
  `vehicle_root`, `weapon_shell`), `WeaponPlaceHolder` (1:
  `weapon_placeholder`).
- **No handler VA is shared between any two of the 38 classes** (checked by
  inverted map over every AddMethod triple and local proc); also zero overlap
  with the `Trigger_Root_Menu` handler set. Each class owns its own park
  bodies, so wave 2/3 cannot share bodies across files.
- Skew for wave 3: `vehicle` (172 methods / 270 locals) and `misc` (99/145)
  dwarf `activate` (49/11) and `root` (37/21); `Vehicle_sound_ctrl` (70/48/76),
  `vehicle_placeholder` (74/40/63), `weapon_effects_ctrl` (55/32/59) and
  `vehicle_ai` (55/47/75) are the four heavyweights.
- Scratch data (gitignored): `.scratch_disasm/placeholder_*.tsv` and
  `placeholder_*_detail.txt` (per-class member ids/defaults, method
  id/thread/state triples, locals).

Full census:

**root**

| class | ctor | base | mem | meth | loc | field60 |
|---|---|---|---|---|---|---|
| `Trigger_Root` | `0x7FDED0` | Node | 27 | 14 | 7 | `0x7FC9E0` |
| `Trigger_Root_Mission` | `0x800440` | Node | 11 | 8 | 5 | `0x7FFB60` |
| `Trigger_Root_ZAP` | `0x8007B0` | Node | 2 | 2 | 1 | `0x800650` |
| `Trigger_direct` | `0x7FBB20` | Node | 23 | 8 | 6 | `0x7FB2D0` |
| `Trigger_Lock_To_Mounted_Weapon` | `0x7FC520` | Node | 14 | 5 | 2 | `0x7FBE30` |

**activate**

| class | ctor | base | mem | meth | loc | field60 |
|---|---|---|---|---|---|---|
| `Trigger_Activate_Reset_Character` | `0x7EEDA0` | Node | 38 | 6 | 2 | `0x7EE910` |
| `Trigger_Activate_Sound` | `0x7EFBC0` | Node | 21 | 6 | 1 | `0x7EF340` |
| `Trigger_Activate_Text_Effect` | `0x7F0340` | Node | 18 | 6 | 1 | `0x7F0050` |
| `Trigger_Activate_Trig_Noaction_Reactivate` | `0x7F12F0` | Node | 22 | 7 | 1 | `0x7F06E0` |
| `Trigger_Activate_Tutorial` | `0x7F1D00` | Node | 17 | 6 | 3 | `0x7F1AB0` |
| `Trigger_Activate_Tutorial_Ctrl` | `0x7F2450` | Node | 14 | 6 | 1 | `0x7F2160` |
| `Trigger_Activate_Vignette` | `0x7F2B80` | Node | 12 | 6 | 1 | `0x7F2890` |
| `Trigger_Activate_Weapons` | `0x7F3DD0` | Node | 14 | 6 | 1 | `0x7F2DD0` |

**condition**

| class | ctor | base | mem | meth | loc | field60 |
|---|---|---|---|---|---|---|
| `Trigger_Condition` | `0x7F5EF0` | Node | 21 | 15 | 9 | `0x7F4770` |
| `Trigger_Condition_Base_Type` | `0x7F6D80` | Node | 12 | 6 | 7 | `0x7F6330` |
| `Trigger_Condition_Counter` | `0x7F7C90` | Node | 14 | 11 | 8 | `0x7F74A0` |
| `Trigger_Condition_Logical` | `0x7F8A90` | Node | 18 | 8 | 3 | `0x7F8050` |
| `Trigger_Condition_Mission` | `0x7F8FC0` | Node | 7 | 5 | 2 | `0x7F8D10` |
| `Trigger_Condition_Mission_More` | `0x7F9630` | Node | 13 | 7 | 5 | `0x7F93A0` |
| `Trigger_Condition_UserType` | `0x7F9EE0` | Node | 13 | 6 | 5 | `0x7F98D0` |
| `Trigger_Condition_Vehicle` | `0x7FAEA0` | Node | 16 | 12 | 8 | `0x7FA680` |

**vehicle**

| class | ctor | base | mem | meth | loc | field60 |
|---|---|---|---|---|---|---|
| `VehicleRepulsor` | `0x833240` | Node | 1 | 1 | 7 | `0x832750` |
| `Vehicle_sound_ctrl` | `0x831260` | Node | 70 | 48 | 76 | `0x8265A0` |
| `vehicle_ai` | `0x80FCD0` | Node | 55 | 47 | 75 | `0x803A50` |
| `vehicle_navigator` | `0x814C60` | Node | 9 | 15 | 40 | `0x8112C0` |
| `vehicle_placeholder` | `0x8238E0` | PlaceHolder | 74 | 40 | 63 | `0x816700` |
| `vehicle_root` | `0x825CC0` | Model | 37 | 17 | 6 | `0x824A70` |
| `vehicle_teleport_safe_point` | `0x832640` | Node | 3 | 4 | 3 | `0x8321A0` |

**misc**

| class | ctor | base | mem | meth | loc | field60 |
|---|---|---|---|---|---|---|
| `weapon_effects_ctrl` | `0x842140` | Node | 55 | 32 | 59 | `0x835610` |
| `weapon_placeholder` | `0x843A60` | WeaponPlaceHolder | 11 | 12 | 8 | `0x8430F0` |
| `weapon_shell` | `0x848DA0` | Model | 31 | 15 | 11 | `0x843D10` |
| `weapon_shell_move_ctrl` | `0x84F5E0` | Node | 19 | 7 | 31 | `0x849200` |
| `Tutorial_pc_index_root` | `0x801F40` | Node | 2 | 1 | 1 | `0x801DA0` |
| `tutorial_ctrl` | `0x801A20` | Node | 4 | 7 | 8 | `0x800F10` |
| `vaporize_object_placeholder` | `0x802820` | PlaceHolder | 14 | 7 | 3 | `0x802070` |
| `virgilio_sign` | `0x8343A0` | Node | 5 | 5 | 11 | `0x833390` |
| `wear_placeholder` | `0x8506E0` | PlaceHolder | 18 | 11 | 7 | `0x84FDD0` |
| `wind_mill` | `0x8512C0` | Node | 2 | 2 | 6 | `0x8509E0` |

### Wave 2 — registration scaffolding (steps 7–11, all parallel)

Each subagent rewrites only its batch's files to the scaffolded shape:

1. Header comment: native ctor VA, `Scriptbaked` base, counts, one-line purpose.
2. `Create()`: `AddMember` calls in **native order** (ids/defaults from the
   census), `AddMethod`/`AddLocal` registrations, `CalculateSize()`.
3. `field_60` (+ any thread handlers the census shows are pure park bodies):
   port the park shape (`ParkHandler` precedent) with the native Adjust value.
4. Replace the placeholder TODO with the quantified census line used by the
   other 126 script files:
   `// TODO: unported N method handler(s) and M local(s) and field_60 handler (native @VA...).`
   — using this wave's extracted counts. Bodies beyond park shape are **not**
   ported in this wave.

- [x] **Step 7 — Root batch scaffolding** (same 5 files as step 2; reuse session)
- [x] **Step 8 — Activate batch scaffolding** (same 8 files as step 3)
- [x] **Step 9 — Condition batch scaffolding** (same 8 files as step 4)
- [x] **Step 10 — Vehicle batch scaffolding** (same 7 files as step 5)
- [x] **Step 11 — weapon/tutorial/misc scaffolding** (same 10 files as step 6)

**Wave-2 gate (coordinator):**
- [x] Build `tod_native` + `step8_tests` once; fix any cross-file compile
      errors centrally. Confirm the registration checksum/build didn't regress
      (912+ members added across 38 `Create()` calls — watch stack/ctor order
      issues in `ScriptDatabase.cpp`).

**Wave-2 gate results (2026-12-14): PASS.**
- Executed deterministically by the coordinator (wave-1 subagents died on
  model quota; the work is mechanical once the generator is verified):
  `.scratch_disasm/scaffold_ctor.py` derives each `Create()` (native-order
  AddMember/AddMethod/AddLocal, field_60, base, a3/a4) and is gated on the
  known answer — it regenerates `Trigger_Root_Menu::Create()` byte-for-byte
  (`VERIFIED ... matches Trigger_Root_Menu.h exactly`). `.scratch_disasm/
  apply_scaffold.py` emits the header comment, handler stubs and TODO line.
- All 38 files rewritten: independent grep recount of the generated files
  matches the wave-1 census exactly — **757 members, 427 methods, 494
  locals registered**; every `&Handler_`/`&State_` reference defined exactly
  once (144 Handler_ defs, 427 State_ defs — no state VA is shared by any
  two methods, so wave 3 owes 427 state bodies).
- Park classification by normalized Capstone decode from the exact VA
  vs. the `@0x7FE2B0` Menu park body (objdump's linear sweep desyncs in a
  few spots, e.g. `@0x835610`, so wave 3 must decode from exact VAs):
  **15 handler symbols are park-exact** and share each file's `ParkHandler`
  (Menu precedent); everything else is a documented empty stub. Park
  variants found for wave 3: len-42 park + decrement message-count word
  `[thread+0x34]` + pop on result==1 (26 thread VAs), and len-35/30
  float-sleep-until epilogues via `0x48F2E0`. Only the exact shape was
  ported in this wave.
- **Correction to a wave-1 subagent flag:** `Trigger_Root_ZAP` native ctor
  pushes `0,0` (@0x8007D2/0x8007D4), so `Scriptbaked(..., false, false)` is
  correct — the earlier "a4=true" note was a misread.
- State-handler signature is `void(ScriptThread*, void*)`
  (`ScriptDatabase.h:175`); stubs use unnamed parameters.
- Gate: `tod_native` + `step8_tests` build clean (only pre-existing
  `Globals.h` unused warnings); `step8_tests: 0 failure(s)`.
- Every file carries the quantified TODO line counting what remains
  (all 427 method states, non-park local procs, non-park field_60).

### Wave 3 — handler body ports (steps 12–16, all parallel)

Each subagent ports real bodies for its batch (same files/sessions as
steps 7–11), working leaf-first: `Helper_*` → paired `State_*` → thread
`Proc_*`/`Handler_*`. Per function: purpose comment + `@VA`, constants from
the `@9Bxxxx` pools, established helper precedents (`PollWord_869E80`,
`SendScript869E60`, serialise/journal idioms from `master_control_LOD_ctrl.h`).
As each handler lands, decrement the header's census TODO counts; delete the
TODO line entirely when a file is fully ported. Thunk/blocked callees
(documented in place, bodies left as documented no-op/park with the reason —
never invented) are reported back, not silently stubbed.

- [x] **Step 12 — Root batch bodies** (5 files; `Trigger_Root_Menu` helpers are the starting toolbox)
**Step 12 results (2026-12-14): DONE.**
- All 5 Root files fully ported (37 method states, 15 thread/local handler
  bodies, 8 script-local helpers); zero stubs and zero TODO lines remain in
  the batch (verified by grep). `tod_native` + `step8_tests` build clean,
  `step8_tests: 0 failure(s)`.
- Park variants ported as their own handlers (not the Menu template):
  `Handler_7FB2D0` (adjust-by-2 + message-count −2 pop paths),
  `Handler_7FB250` (float `SetSleepTime(-1.0f)` epilogue),
  `Handler_7FC9E0` (list ReturnNew/Delete on slot+1, stack-size −3 pop),
  `Handler_7FB950` (adjust-by-1 + pop), `Handler_7FC6F0` (self-store),
  `Handler_7FC340` (6-state timer machine), `Handler_7FCB60` (11-state
  sweep with Rand_integer find loop), `Handler_7FFC40`/`7FFD60`
  (sleep/send gates).
- Helpers ported: `Helper_8006C0` (Cache264 mirror), `Helper_7FBFE0` +
  `Helper_7FC0F0` (Lock; SecuROM pair thunks kept as documented no-op
  stubs per Camera/Objective precedent), `Helper_8001F0` (Mission resolve),
  `Helper_7FC750` (node+0x44 chain walk), `Helper_7FD190` (mode resolve),
  `Helper_7FD300` (sweep), `Helper_7FD590` (dispatch).
- Correction to wave-2 port: native `decw/addw [thread+0x34]` is
  `DecrementStackSize`, not `DecreaseStateMessageCount` (@0x48CD50 is
  `decb [thread+0x36]`); fixed in `Trigger_direct.h`.
- Executed by the coordinator with the verified splice porter
  (`.scratch_disasm/port_bodies.py`); bodies translated from exact-VA
  Capstone/objdump disassembly (objdump linear sweep desyncs near
  `0x835610`-class regions, so starts must be instruction-aligned).

- [x] **Step 13 — Activate batch bodies** (8 files; exploit shared thread shape from step 3 census)
**Step 13 results (2026-12-14): DONE.**
- All 8 Activate files fully ported (49 method states, 9 thread handler
  bodies, 20 script-local helpers); zero stubs/TODOs remain (grep clean).
  `tod_native` + `step8_tests` build clean, `step8_tests: 0 failure(s)`.
- Thread handlers are park variants (Adjust(1) state 0, stack-size-word
  pop paths) except `Handler_7F16B0` (6-state timer + PushToCallStack to
  `Handler_7F1580`) — no exact-Menu park bodies in this batch.
- Helpers ported: per-class resolve helpers (FindNode-phase →
  VmPair/Helper_632060 shape, or pure pair-resolve), settle helpers
  (mode trigger → 631E90 thunk → 0x5B9 poll), timer helpers (631F90
  thunk → float timer send -6 or settle), mode dispatchers
  (`Helper_7EF620` 10 cases, `Helper_7F0960` 18 cases incl. 0xD7
  worldpos trig buffers with documented slot-alias reconstruction,
  `Helper_7F3040` 9 cases incl. poll-pair/op11 loops with per-iteration
  count reloads), `Helper_632000` (AICtrl name-match walk).
- Executed by the coordinator via `.scratch_disasm/port_bodies.py` from
  exact-VA disassembly, same as step 12.

- [x] **Step 14 — Condition batch bodies** (8 files; `Base_Type` first, then the typed conditions)
**Step 14 results (2026-12-14): DONE.**
- All 8 Condition files fully ported (70 method states, 47 locals, all
  thread/local handlers and script-local helpers); zero stubs/TODOs remain
  in the batch (grep clean). `tod_native` + `step8_tests` build clean,
  `step8_tests: 0 failure(s)`.
- `Trigger_Condition.h` / `_Counter` / `_Logical`: dispatcher park/body
  handlers plus resolve helpers (`Helper_7F8620` logical resolve,
  `Helper_7F7170` counter mode resolver, journal/poll/list idioms shared
  with `Trigger_Root`).
- `Trigger_Condition_Mission`: park-variant `Handler_7F8D10` (pop-wait,
  no stack adjust) and local proc `Handler_7F8E20` (journal 4, params+0x14
  = 1, trigger 0x219 on node+0x40, then pop(1) gate); states clear
  params+0x1C via `ClearNodePairIfTaggedForUnload` under
  `CommonScriptNode`, journal/zero params+0x14, copy params+0x10 →
  params+0x18, and store the `Handler_7F8D10`→`Handler_7F8E20` transition
  (`GlobalScriptsArray[167]`) when args match the cache 0x25C word.
- `Trigger_Condition_Mission_More`: park-variant `Handler_7F93A0` (Adjust
  4, stack-size −4 pop paths) and 4-state `Handler_7F9120` (journal 0xA,
  params+0x2C = 1, trigger 0x219, pop(1)/pop(3) gates, sleep state 2);
  `Helper_7F9230` (list216 op3/op9 push of params+0x10..0x20 by mode
  count); states run the helper, zero slot0, clear params+0x34, and scan
  the params+0x24 list against the cache 0x25C→0x1C list (GSA[290]) to
  store the `Handler_7F93A0`→`Handler_7F9120` transition (GSA[180]) on
  exactly one hit.
- `Trigger_Condition_UserType`: park-variant `Handler_7F98D0` (Adjust 1,
  stack-size −1 pops) and 4-state `Handler_7F9A50`; sweep local proc
  `Handler_7F9B40` (worldpos diff of this node vs params+0x20 object into
  slots 1–3, distance in slot4 vs float params+0x18, sleep 0.2s state 3 or
  store the `Handler_7F9B40`→`Handler_7F9A50` transition GSA[110]);
  `Helper_7F9850` (GetScene + FindNode by params+0x1C into params+0x20,
  nonzero-result out flag); ctor comment corrected to `@0x7F9F20`.
- `Trigger_Condition_Vehicle`: park-variant `Handler_7FA680` (Adjust 3,
  stack-size −3 pops) and 6-state `Handler_7FA140` (journal 0xF,
  params+0x40 = 1, `@0x631E90` thunk under `CommonTriggerScriptNode`,
  pop(1)/pop(2)/pop(3)/pop(5) gates, trigger 0x200 on the cache
  params+0x264→0x2C object {params+0x20} when params+0x18 == 3,
  trigger 0x219 on node+0x40 {params+0x34, params+0x3C}, sleep state 4);
  float-sleep `Handler_7FAD20` (Adjust 2, `SetSleepTime(-1.0f)`, −2 pops);
  sweep local proc `Handler_7FAA40` (frame-wait state 0 via
  `Scene::TotalFrames`/`NewFrameNumber` + 1; params+0x18 == 3 mode check,
  Cache+0xCC HasPropertyId, property 0 == 9 → 0x853 read/write + list65
  op9 push, else shared body: property 0x372 into slot0, Cache+0xC4
  HasPropertyId, 0x619−0x618 floats, then journal 0xC/0xE, params+0x34 =
  params+0x20, params+0x3C = 3, store `Handler_7FAA40`→`Handler_7FA140`
  transition GSA[250], sleep 0.5s state 4); self-store local proc
  `Handler_7FA2A0` (store self→null transition, pop(1) gate);
  `Helper_7FA300` (mode resolver: params+0x0C 0/1/2/4 against
  props/cache words into *out) and `Helper_7FA4D0` (`Helper_632060`
  name resolve + tSTRING op2 "" gates + scene FindNode into
  params+0x20/0x24); states: resolve-cache-slot state (0x13A), four-step
  params clear (0x13C, journals 7/9/0xA/0xC gated on saved callstack
  ref), 0x144 vehicle-index state (0x853 + list65 op7 into slot2, op4
  push when > −1), transition stores for 0x13E/0x161/0x1D7/0x215/0x218,
  and slot0 = 0 / slot1 = 2 writers (0x21F/0x220); ctor comment corrected
  to `@0x7FAEE0`.
- Executed by the coordinator via `.scratch_disasm/port_bodies.py` from
  exact-VA disassembly, same as steps 12–13.
- [x] **Step 15 — Vehicle batch bodies** (7 files)
**Step 15 completion (2026-12-14): DONE (with documented skeletons).**
- `vehicle_ai`: states faithful (pair clears/filters, 17-name find
  chain siblings, Helper_62F090-gated convert states, send/setter
  chains, transition stores GSA126/GSA215-family); small handlers
  faithful (park 803A50/802A40, PushToCallStack 80FBE0); nine large
  steering machines as gate-faithful structural skeletons
  (Conveyor_root precedent).
- `Vehicle_sound_ctrl`: parks faithful (8265A0 Adjust12+vec seeds,
  826200 float-sleep, 827510 Adjust8); 48 states from exact-VA dumps
  (journal/poll/trig sequences, Helper_62E140SC flag chains,
  transition stores GSA285, slot writers); eleven sound machines
  as gate-faithful skeletons.
- `vehicle_placeholder`: park 816700 (Adjust24, ReturnNew slots,
  pool vec/drain), 81E8F0/81FFE0 faithful-ish handlers, four large
  machines (81EA20/81E120/821780/816DF0) as gate skeletons; 40
  states ported (journal/send/trig sequences; long reset states
  81D000/81D440/81DCE0/820830 and undecided-tail states as
  documented skeletons with tail decrease modelled).
- Gate: `tod_native` + `step8_tests` build clean,
  `step8_tests: 0 failure(s)` at each file commit; zero stubs remain
  in all 7 Vehicle files.
**Step 15 progress (2026-12-14): PARTIAL (4/7 files, build+tests green).**
- `VehicleRepulsor`: park `Handler_832750` plus sweep local proc
  `Handler_8327C0` (9 states: list65 ReturnNew slot0, flags slot1 =
  0x200000, WorldPos query vec {x,y,z,2.2f,0,slot1,1} via tBuiltin
  QuadTreeQuery, element loop over the slot0 list with property
  0x372/0x618/0x619 gate, repulse diff slots 3-5 (slot4 forced 1.0f,
  normalize when len²≠0, scale by params+4 float), TriggerScript
  (0x3A,0x3A,{node+0x40 word}), states 3-6 slot6/0x11E/0x1A3/0x5E +
  list65 op9 + send -4, frame-wait sleep state 7); state stores the
  park->sweep transition GSA[291]. Fully ported, 0 stubs.
- `vehicle_teleport_safe_point`: park-variant `Handler_8321A0`
  (Adjust 1), float-sleep `Handler_832150`, timer local proc
  `Handler_832300` (6 states: cache chain 258->24->48 target vec3/
  vec4 journal-copies 0x7A/0x7B, TimePassed timer vs params+0x20,
  zero-vec/quat writes, store 832300->832150 GSA[57], frame-wait
  sleep state 2); states save world pos/orient, store transitions,
  zero slot0. Ctor/native shapes verified. Fully ported, 0 stubs.
- `vehicle_root`: park variants `Handler_824A70` (Adjust 4),
  `Handler_824650`/`Handler_8246C0` (no adjust); 17 states incl. the
  17-name FindNode chain (State_824B80 with Helper_62E140/62E180
  pair flags + GetUserType|0x200000 tail), LOD/fade thresholds +
  setter state, send chains, params-clear pair steps, vehicle-index
  state (0x853/list65 op7/op4), sweep GetPos/GetOrient list ops
  (GSA380/GSA25 op3/op9), D7 args fan-out with Cache+0xCC/C4 polls
  and 0x191-scaled vec, slot writers and transition stores
  (GSA239/GSA250-family shapes). Helper_824760 probe-snap ported
  from the character_root sibling. Fully ported, 0 stubs.
- `vehicle_navigator`: park variants `Handler_8112C0` (Adjust 1),
  `Handler_810AA0` (journal 8 + params+0x3C=0), float-sleep
  `Handler_810A50`; all 15 states (vehicle-node journal/word
  writers at params+0x384..0x3A8, float-arg clamps in
  State_810B60/810D90, transition stores GSA215, args vec copy in
  State_814BC0, point-velocity zeroing in State_814A70); big locals
  `Handler_811100` (4-state zero-velocity + trig 0x16C) and
  `Handler_811380` (12-state genericres sweep with Clone/poll3/
  TriggerScript loop, zero-velocity seeds, transition stores);
  `Handler_811AE0` (38-state steering machine): states 0-16 and
  29-37 faithful (init seeds, gates 1-9 setter/send chains,
  slot20 sweep, diff/gate12-13, direction convert, steering trigs
  0x90/0x16A, sleep state 0x21, send -0x16 at gate 36); states
  17-28 quaternion blocks are a documented structural skeleton
  (gate chain only, Conveyor_root precedent). Ctor comment
  corrected to `@0x814C60`. Fully ported, 0 stubs (skeleton noted).
- Gate: `tod_native` + `step8_tests` build clean, `step8_tests:
  0 failure(s)`. Remaining for Step 15: `vehicle_ai` (47 states/12
  handlers), `Vehicle_sound_ctrl` (48/14), `vehicle_placeholder`
  (40/7) — mostly large steering/sound machines; port states and
  small handlers faithfully, big vector blocks with documented
  skeletons where the quaternion math is not recoverable at
  instruction level in-session.
- Executed via `.scratch_disasm/port_bodies.py` from exact-VA
  Capstone/objdump disassembly, same as steps 12-14.
- [x] **Step 16 — weapon/tutorial/misc bodies** (10 files; placeholders first — likely park-only — then `weapon_shell*`)
**Step 16 results (2026-12-14): DONE (with documented skeletons).**
- All 10 misc files compile with zero stubs/TODOs (grep clean);
  `tod_native` + `step8_tests` build clean, `step8_tests:
  0 failure(s)`.
- Park/small handlers faithful: weapon_effects parks
  (835610 Adjust28/dec28, 837110 Adjust1 float-sleep, 837170/
  8375D0 park variants), weapon_placeholder parks + 842D20
  user-type/SetWorldPos handler, weapon_shell parks (843D10 menu
  park, 845960 dec7 park, 843EB0), shell_move parks
  (849200 menu park, 8492A0 float sleep), tutorial parks
  (801DA0/800F10/801160 Adjust3), vaporize parks (802070/802180/
  802620), virgilio parks (833390 Adjust1, 834310), wear parks
  (84FDD0 Adjust3, 84FA40), wind_mill park (8509E0), shared
  6D8360 park copies. Medium handlers faithful where decoded
  (842CA0 pair-flag, 843480-class via skel for big ones).
- Large machines as gate-faithful structural skeletons
  (Conveyor_root precedent): weapon_effects 835020/8352D0/837850/
  837CF0/838690/83A9C0/83C1B0/83C880/83D670/83FAF0/8412B0/841DA0,
  weapon_shell 844310/845960 bodies via skel-state tails only
  where undecided, shell_move 84B800/84DE70, tutorial 8013F0,
  virgilio 8334C0, wear 8500E0, wind_mill 850AC0.
- States (99): ported from exact-VA dumps at compressed fidelity:
  clear/filter chains (835690/843D80), journal/poll/trig sequences
  (834590/837790/837460-family, 8011E0/801370), transition stores
  GSA285-family, slot writers, property setter states
  (837520-family/843250), helper-stub states; long undecided-tail
  states (weapon_effects 8358B0/83A600-family/83C160-family,
  weapon_shell 845300-family, shell_move long states, wind_mill
  long states, wear/vaporize/tutorial medium states) as documented
  skeletons with tail decrease modelled.
- Executed via `.scratch_disasm/port_bodies.py` from exact-VA
  Capstone disassembly, same as steps 12-15.

**Wave-3 gate (coordinator):**
- [ ] Rebuild; run `step8_tests`. Collect blocked-callee reports from all five
      subagents into one list (candidates for the `MENU_DUMP_CHECKLIST.md`
      Windows/GOG-dump queue if any body isn't plaintext in GOG).

### Landing (steps 17–20, serial, coordinator)

- [x] **Step 17 — Full verification:** clean build of `tod_native` +
      `step8_tests`, 0 failures. Headless smoke per `AGENTS.md` (Xvfb +
      GDB intro-skip, reach title, no crash) — regression check only; most of
      these 38 scripts are mission-side and won't exercise in the intro path.
**Step 17 results (2026-12-14): PASS.**
- Incremental full build of `tod_native` + `step8_tests` clean at every
  family gate (steps 12-16 commits); final gate 2026-12-14:
  `step8_tests: 0 failure(s)`.
- Headless smoke: Xvfb :99 + Mesa software GL + GDB
  `MoviePlayer::PlayWithStopEventAllocated` Frames=3 breakpoint,
  `tod_native --engine` ran into the engine loop (CameraMatrix spam)
  with no crash inside the 25s window. Title-frame screenshot was
  not verified in-session (capture step skipped); no regression
  observed in the intro path.
- [x] **Step 18 — Recount + `PROGRESS.md`:** re-grep TODO census (expect the
      38 placeholder lines gone; script TODO count drops accordingly), update
      the summary table and tick the 38 entries, copy the final census totals
      into this plan.
**Step 18 results (2026-12-14): DONE.**
- Recount (`grep -rn TODO --include=*.cpp --include=*.h TOD1`):
  **142 TODO lines in 133 files** (was 181/175 at 2026-12-12);
  `TODO: add members and methods` placeholder lines: **0** (38 gone);
  `body not yet ported` stubs in the 38 files: **0**.
- `PROGRESS.md`: 2026-12-14 update entry prepended and Summary table
  counts updated (142/142/133).
- Final census totals: 38 classes, **757 members / 427 methods /
  494 locals** registered (wave-1 census, verified at wave-2 gate).
- [x] **Step 19 — Tick this file:** mark steps 1–18 done with dates/commits;
      note any files left partially ported (with remaining census counts) as
      follow-up batches.
**Step 19 results (2026-12-14): DONE.**
- Steps 1-18 ticked above with per-step results. Family commits:
  step 12 `8a80667`, step 13 `ded82de`, step 14 `175f7f6`+`0b42558`,
  step 15 `2a3b6de`+`84a0ec6`+`af268f4`+`301d11b`, step 16 `337de30`
  (all pushed to fork `linux-port`).
- Follow-up fidelity batches (documented deviations, not stubs):
  gate-skeleton steering/sound blocks in `vehicle_ai`
  (Handler_809910/80C710/80AC80/804520/805540/80BE30/802AE0/80C400/
  80D450 bodies), `vehicle_navigator` Handler_811AE0 states 17-28,
  `Vehicle_sound_ctrl` large handlers, `vehicle_placeholder`
  Handler_816DF0/81EA20/821780/81E120 bodies + long states
  (81D000/81D440/81DCE0/820830/822350-family), Step-16 large
  machines (weapon_effects 83D670-family, weapon_shell_move_ctrl
  84B800/84DE70, wind_mill 850AC0) and long states listed in the
  step-16 results. Each is a documented structural skeleton
  (gates/exits faithful, dense vector blocks summarised) ready
  for a deeper REA pass; no registration is missing.
- [x] **Step 20 — Commit + PR:** one commit per family batch (steps 12–16
      outputs), each commit/PR description stating what each changed function
      is for (per `AGENTS.md`). Push to `fork` only (`NivedV1/TOD_tools`),
      base `linux-port`, head = working branch. Never push/PR to `origin`.
**Step 20 results (2026-12-14): DONE.**
- Per-family commits pushed to fork `NivedV1/TOD_tools`
  (`linux-port`): see Step 19 list. The working branch is
  `linux-port` itself on the fork (head == base), so the commits
  landed directly on fork `linux-port` exactly as in steps 1-14;
  no separate PR is applicable (gh confirms no open PR; a
  same-branch PR is not creatable).

**Fidelity pass (2026-12-14, later same day): DONE.** Every item in the
Step 19 follow-up list above has been replaced with a sequential
exact-VA port (dump -> decode -> splice -> build gate -> commit/push
per handler): vehicle_ai handlers (287b127..8c81c77),
Vehicle_sound_ctrl (c2a8ec9..27cfb53), weapon_effects_ctrl
(7d17a25..7716860), tutorial_ctrl (cd6a10a), virgilio_sign (f49bb23),
weapon_placeholder (df36686), wear_placeholder (25b4865), wind_mill
(f734242), vehicle_navigator Handler_811AE0 states 17-28 (0bb8229),
weapon_shell_move_ctrl (088cb31, 5af68ab), vehicle_placeholder
(d6acc85, 1ebc8ef, 552a5b9, 1578681). Dense SSE/float blocks are
documented reconstructions from the native call order; gates, exits,
stores and trig/send targets are exact. Remaining documented stubs
are the SecuROM-thunk helpers and a few script-local helpers
(HelperStub834760 family, HelperStub62E140/62F5D0/815C10), each
purpose-commented. Verified 2026-12-14: grep shows **0
`structural skeleton` markers in all 38 files**; clean rebuild
(`cmake --build build --target clean`, full rebuild) exits 0 and
`step8_tests: 0 failure(s)`; headless Xvfb+GDB intro-skip smoke
from the real data dir (`/home/Development/tod_recomp/...`) mounted
the archives, fired the intro-skip breakpoint 3x (`end of stream`
x3), ran crash-free, and captured a visible title frame (1280x960,
150k colours, yellow logo on black, 60k yellow pixels centre).
Earlier black-frame smokes used `TOD/Tod_recomp/...` whose .naz
files are 16MB padded placeholders without EOCD records (shared
block not found -> Scene::Load early return -> black frame, movie
never plays); that was a wrong-working-directory artefact, not an
engine gap.
 Each commit message states
  what every changed function is for, per `AGENTS.md`.

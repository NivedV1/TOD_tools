# Handler backlog

Snapshot: 2026-12-16, `linux-port` working tree of `NivedV1/TOD_tools`.

This file tracks the remaining script-handler translation work (the VM bytecode
is not executed; handlers are hand-ported to C++). It is generated from the
markers in `TOD1/scripts/*.h`:

- `stub` mentions: a proxy for handlers that are registered but still stubbed
  or park-shaped. PROGRESS.md (2026-12-15) estimates **~703 handlers / ~699
  locals across 79 files**, led by the `HUD_*` group (29 files) - treat the
  table below as the same backlog seen from the source side.
- `unported` mentions: explicit notes that a native body is missing.

Counts are mentions, not distinct handlers (one handler can be mentioned
several times), so use them for ranking, not for an exact total.
Regenerate with:

    cd TOD1/scripts
    for f in *.h; do c=$(grep -c -i stub "$f"); [ "$c" -gt 0 ] && echo "$c $f"; done | sort -rn

## Summary

- Script headers: 399
- Files with stub markers: 110
- Stub mentions: 843
- "unported" mentions: 33 across 13 files

## Per-file ranking (stub mentions)

| File | Stub mentions |
|---|---:|
| `weapon_effects_ctrl.h` | 86 |
| `vehicle_ai.h` | 43 |
| `vehicle_placeholder.h` | 41 |
| `weapon_shell_move_ctrl.h` | 40 |
| `Vehicle_sound_ctrl.h` | 32 |
| `master_control_resource_ctrl.h` | 32 |
| `master_control.h` | 29 |
| `HUD_intermission.h` | 26 |
| `SessionLog.h` | 19 |
| `wear_placeholder.h` | 18 |
| `vaporize_object_placeholder.h` | 18 |
| `traffic_vehicle_placeholder.h` | 17 |
| `tutorial_ctrl.h` | 13 |
| `target_ctrl.h` | 11 |
| `weapon_placeholder.h` | 10 |
| `Trigger_Activate_Camera.h` | 10 |
| `init_cache.h` | 10 |
| `Trigger_Activate_Racing_Countdown.h` | 9 |
| `Trigger_Activate_Prop.h` | 9 |
| `Trigger_Activate_PlayerModel.h` | 9 |
| `Trigger_Activate_Mounted_Gun.h` | 9 |
| `Trigger_Activate_MiscEffect.h` | 9 |
| `Trigger_Activate_Loco_Move.h` | 9 |
| `IntroMain.h` | 9 |
| `Trigger_Activate_Weapons.h` | 8 |
| `Trigger_Activate_Vignette.h` | 8 |
| `Trigger_Activate_Tutorial_Ctrl.h` | 8 |
| `Trigger_Activate_Trig_Noaction_Reactivate.h` | 8 |
| `Trigger_Activate_Text_Effect.h` | 8 |
| `Trigger_Activate_Sound.h` | 8 |
| `Trigger_Activate_Radar.h` | 8 |
| `Trigger_Activate_Particle.h` | 8 |
| `Trigger_Activate_Overall_Score.h` | 8 |
| `Trigger_Activate_Load_Unload_Save.h` | 8 |
| `Trigger_Activate_Lever.h` | 8 |
| `Trigger_Activate_Fog.h` | 8 |
| `Trigger_Activate_Enable_Disable.h` | 8 |
| `Trigger_Activate_Dummy.h` | 8 |
| `Trigger_Activate_Color.h` | 8 |
| `trafficsystem_admin.h` | 8 |
| `Trigger_Lock_To_Mounted_Weapon.h` | 7 |
| `Trigger_Activate_Reset_Character.h` | 7 |
| `Trigger_Activate_Faction.h` | 7 |
| `Trigger_Activate_Door.h` | 7 |
| `Trigger_Activate_Combo.h` | 7 |
| `Tutorial_pc_index_root.h` | 6 |
| `Subtitle.h` | 6 |
| `master_control_object_fade_ctrl.h` | 6 |
| `database_mission_specific.h` | 6 |
| `Trigger_Condition.h` | 5 |
| `Trigger_Condition_Base_Type.h` | 5 |
| `Trigger_Activate_Cutscene.h` | 5 |
| `Trigger_Activate_Countdown.h` | 5 |
| `target_dummy_root.h` | 5 |
| `prop_root.h` | 5 |
| `master_mission_ctrl.h` | 5 |
| `Trigger_Condition_Logical.h` | 4 |
| `Trigger_Activate_Player.h` | 4 |
| `Particle_on_Hit.h` | 4 |
| `camera_sound_ctrl.h` | 4 |
| `bird_aictrl.h` | 4 |
| `Trigger_Activate_Objective.h` | 3 |
| `target_system_database.h` | 3 |
| `node_trigger_activator.h` | 3 |
| `Lever_Root.h` | 3 |
| `damage_ctrl.h` | 3 |
| `civilian_enemies_parent.h` | 3 |
| `character_sentry_draw.h` | 3 |
| `character_sentry_ai.h` | 3 |
| `camera_gfx_ctrl.h` | 3 |
| `wind_mill.h` | 2 |
| `weapon_shell.h` | 2 |
| `virgilio_sign.h` | 2 |
| `Trigger_Condition_Counter.h` | 2 |
| `target_dummy_physic_ctrl.h` | 2 |
| `prop_ai_ctrl.h` | 2 |
| `master_control_save_ctrl_XBOX.h` | 2 |
| `master_control_load_ctrl.h` | 2 |
| `database_animslot.h` | 2 |
| `database_animslot_crossblend.h` | 2 |
| `database_animslot_actioninfo_for_motions.h` | 2 |
| `character_physic_ctrl.h` | 2 |
| `character_action_ctrl.h` | 2 |
| `camera_move_ctrl.h` | 2 |
| `camera_basic_ai.h` | 2 |
| `bird_movectrl.h` | 2 |
| `Trigger_Condition_Vehicle.h` | 1 |
| `Trigger_Condition_Mission_More.h` | 1 |
| `Trigger_Condition_Mission.h` | 1 |
| `SpriteFader.h` | 1 |
| `Pedestriansystem.h` | 1 |
| `Neighborhood.h` | 1 |
| `master_delivery_control.h` | 1 |
| `master_ctrl_rumble_ctrl.h` | 1 |
| `master_ctrl_on_movable_object_ctrl.h` | 1 |
| `master_control_trigger_ctrl.h` | 1 |
| `master_control_save_ctrl_PS2.h` | 1 |
| `master_control_particle_damage_ctrl.h` | 1 |
| `master_control_delayed_message_ctrl.h` | 1 |
| `Introcutscene_ctrl.h` | 1 |
| `HUD_SettingsMenu.h` | 1 |
| `HUD_ammo_bar.h` | 1 |
| `database_mission_objective.h` | 1 |
| `database_enemy_speaks.h` | 1 |
| `Conveyor_root.h` | 1 |
| `CollisionWarning.h` | 1 |
| `character_weapon_ctrl.h` | 1 |
| `character_root.h` | 1 |
| `character_player_ai.h` | 1 |
| `character_Normal_Move_ctrl.h` | 1 |

## Known blockers for the main menu

From `MENU_DUMP_CHECKLIST.md` (open items):

- [ ] Complete the realtime input controller and menu mode notification
  (`master_control_realtime_input_ctrl`, 35 methods / 44 locals, unported).
- [ ] Verify confirm at runtime through the intermission handler for New Game
  (13), Load Game (15), Options (9), Credits (16), Quit Game (14).
- [ ] Menu thread `@6CECE0` post-one-shot body (cases 1..0x5C).
- [ ] Script-local sub-helpers (`@6B2130`, `@6B1260`, `@6C5FE0`, ...) are stubs.
- [ ] Load page appearance and mission-load progression after `Trig(0x403)`.
- [ ] Menu frame rendering: the transition happens without a crash but the
  menu frame is black / menu text is not drawn (known pre-existing gap).

From this session's investigation (2026-12-16):

- The scene-init broadcast (`0x13A/0x13B/0x161` replayed for every node in
  `Scene::Start`) does not complete: ported handlers contain loops gated on
  `HasCallStackRef()` that the synchronous C++ dispatch never satisfies, so
  they run to completion instead of yielding. The `HUD` node (and therefore
  `HUD_root` / `HUD_intermission`, the menu) is never initialized.
- Fixed so far: the `HUD_radar` loop is bounded, `Node::FindNode` binary-searches
  the CRC-sorted name index, and `_48A7E0` models the native call-stack ref for
  nested dispatches.

## Progress log

### 2026-12-16 - wave 1 (4 subagents, verified: build clean, step8_tests 0 failures)

- `SessionLog.h` - verified instruction-by-instruction against `TOD-GOG.exe`; nothing
  left to port, no edits. Its stub mentions were native park/tail-call states.
- `vaporize_object_placeholder.h` - 6 handlers/skeletons completed
  (`Helper_802420/802530/802360/802250`, `State_8020E0/802780`), 3 states corrected,
  dead `HelperStubMisc` removed.
- `wear_placeholder.h` - 8 stubs completed (`Helper_84FD00/84FB10/850420/850550`,
  `State_84FE90/850680`, `Handler_84FA40`), 8 more states corrected against native.
  `HelperStubMisc` left open (no native VA, no call site).
- `HUD_intermission.h` - 11 handlers completed (`Helper_485110/4850E0/484FE0/4AB940/
  6B0F80/6B2130/6B1260/6B2530/6B4B80/6B9960/6B9FD0`, `Thread_6D3860`); 17+ large
  helpers left open (documented in the agent report), threads `6D32E0/6D3A30/6D4270`
  still parked. `StreamedSoundBuffers.h` was wired into `ScriptDatabase.cpp`
  (script headers are included inside a function, so the include cannot live there).

### 2026-12-16 - wave 2 (4 subagents, verified: build clean, step8_tests 0 failures)

- `traffic_vehicle_placeholder.h` - 4 stubs completed (`VmCall_62BF90`,
  `VmCall_7C5350`, `VmCall_7C7A20`, `Helper_7C6480`) + one state probe-layout fix;
  4 helpers left open (need `@62F5D0`, `@62E230`, `@7C6130`, `VmCall_7C69F0`).
- `tutorial_ctrl.h` - 12 handlers/skeletons completed (`Helper_800C80/801600/800860/
  800A00/800B40/800DC0`, `State_800F90/801950/8011E0/8012E0/801370/8019C0`),
  `Handler_800F10/801160` verified park-shaped.
- `target_ctrl.h` - 6 stubs completed (`SendScript`, `Sub_7ACE90/7AD010/7ACF90/
  7AF7A0/7AD360`), `VmCallVoid` removed; targeting-core states left open.
- `weapon_placeholder.h` - ~15 handlers completed/corrected (`Helper_842FB0/842E30/
  843780/843870`, `Handler_842CA0` park->real, `State_843270/843910/843970/8439D0`,
  `State_843210/843930/843380`, `Handler_842D20`, `SetWorldOrientWords`); 4 left open.

### 2026-12-16 - wave 3 (4 subagents, verified: build clean, step8_tests 0 failures)

- `init_cache.h` - `MegaProc70F3C0` and `MegaProc711390` fully ported (exact 129-row
  native tables), `isCutsceneMaker` read fixed to the real GOG lookup;
  `MegaProc717820`/`MegaProc71E280` left open (need `@715F70`, `@70F320`, `@713FA0`).
- `Trigger_Activate_Camera.h` - 5 stubs completed (`Thunk_631F90/631E90/631940`,
  `Helper_7DC3C0`, `Helper_7DB910`) + call-site pair fixes; remaining states depend
  on `StringType::PerformOperation` and the 46-state jump table.
- `Trigger_Activate_Prop.h` - all 4 stubs completed (`VmPair_631940/631F90/631E90`,
  `VmCall_7EC7B0`, new `Helper_62E110`) + pair-convention fixes.
- `Trigger_Activate_PlayerModel.h` - `VmCall_631F90` completed, 9 handlers verified,
  2 helpers left open (`@631940`/`@7EC170` not exposed by the port).

### 2026-12-16 - wave 4 (4 subagents, verified: build clean, step8_tests 0 failures)

- `Trigger_Activate_Racing_Countdown.h` - all stubs completed (`VmCall_7ED1B0`,
  `VmCall_7ED3C0`, `VmPair_631F90`) + helpers (`VmPair_631940`, `Helper_632060`,
  `Helper_631E90`, `Helper_7ED270`) and a pair-convention fix.
- `Trigger_Activate_Mounted_Gun.h` - `VmCall_7E8870`, `Helper_7E8740` (real body),
  `Helper_632060`; VM pair helpers initially left open, sent back for reconciliation.
- `Trigger_Activate_MiscEffect.h` - all stubs completed (`VmPair_631F90`,
  `Probe_7E78D0`, `VmCall_7E7A70`) + supporting bodies; park handler re-verified.
- `Trigger_Activate_Loco_Move.h` - all stubs completed (`VmPair_631F90`,
  `Probe_7E70C0`, `VmCall_7E7540`) + supporting bodies mirrored from Camera.

### 2026-12-16 - wave 5 (4 subagents, verified: build clean, step8_tests 0 failures)

- `Trigger_Activate_Mounted_Gun.h` (follow-up) - `VmPair_631940/631E90/631F90` ported and
  verified; pair conventions fixed; Node layout confirmed (`+0x40` parent, `+0x44` first child).
- `weapon_effects_ctrl.h` - all 11 native helper stubs implemented (`@834760/8347E0/834840/
  834AE0/834680/834D50/834DF0/834EB0/834FB0/838DD0/840830`); `HelperStubMisc` left (no VA).
- `vehicle_ai.h` - 8 stubs completed (`VmCall_62BF90`, `Helper_62E1B0/803570/808480/8091F0/
  80C350/808DD0/51D250`); 8 large helpers left open.
- `vehicle_placeholder.h` - 5 stubs completed (`Helper_62E140/815170/67B8A0/815C10`,
  `State_816BE0`); 5 helpers left open (struct handle layout, SSE math, large cascades).

### 2026-12-16 - wave 6 (4 subagents, verified: build clean, step8_tests 0 failures)

- `weapon_shell_move_ctrl.h` - `Helper_849940`, `Helper_849BA0`, `State_84F420` completed;
  park handler re-verified; large x87/SSE helpers left open.
- `Vehicle_sound_ctrl.h` - `Helper_62E110SC/626250/8297C0/829FC0/829DE0`,
  `HelperStub82A2F0` ported + call-site corrections; particle-lifetime tails blocked on
  `ParticleSystem.h` not being included in the script TU.
- `master_control_resource_ctrl.h` - 13 states/helpers completed; `State_7603F0`/`0x75FF60`
  left open (native list-clone stack layout unresolved).
- `master_control.h` - 9 states completed (`State_72C100/72C250/72C630/72BEC0/72D5D0/
  72D540/72D500/72D520/72D560`); `State_72EE10/72EE40` left open (documented blockers).

### 2026-12-16 - wave 7 (4 subagents, verified: build clean, step8_tests 0 failures)

- `IntroMain.h` - audited: no stub handler bodies remain (15 methods / 21 locals implemented);
  only stale stub-marker comments corrected; one sound-setup case left open (native string
  internals + unverifiable audio side effects).
- `Trigger_Activate_Weapons.h` - all three thunks fully ported (`VmPair_631940/631E90/631F90`),
  `Helper_632060` corrected, pair conventions fixed at call sites.
- `Trigger_Activate_Vignette.h` - same three VM pairs fully ported, `Helper_632060`
  corrected, `Helper_7F26C0` buffer fix.
- `Trigger_Activate_Tutorial_Ctrl.h` - same three VM pairs fully ported + helper additions
  and pair-convention fixes.

Note: several agents independently converged on the same finding - the old
"SecuROM VM thunk, not recoverable" comments are stale for `TOD-GOG.exe`, which carries
the real bodies at those VAs.

### 2026-12-17 - wave 8 (4 subagents, verified: build clean, step8_tests 0 failures)

- `Trigger_Activate_Trig_Noaction_Reactivate.h` - all 3 VM pairs fully ported;
  call-site pair conventions corrected.
- `Trigger_Activate_Text_Effect.h` - all VM pairs fully ported; `Helper_632060` decoded
  from the tSTRING vtable (lowercase/length/substr/equal); `State_7F0110` local-slot gate
  corrected; timer offset fix in `Helper_7EFFB0`.
- `Trigger_Activate_Sound.h` - all VM pairs fully ported; `Helper_632060` upgraded to the
  direct string model; pair fixes in `Helper_7EFA20/7EFAF0`.
- `Trigger_Activate_Radar.h` - `VmPair_631940/631E90/631F90` ported (631E90 added),
  `VmCall_7EDCA0` + `Sub_7EDBC0` completed, `Helper_7EDAC0` live, `Helper_7EDD20` pair fix.

### 2026-12-17 - wave 9 (4 subagents, verified: build clean, step8_tests 0 failures)

- `Trigger_Activate_Particle.h` - all stubs ported (`VmCall_631F90`,
  `VmCall_7EA150`, `Helper_7EA4A0`) + helpers (`Helper_7E9F70`, `VmPair_631E90/631940`,
  `Helper_632060`).
- `Trigger_Activate_Overall_Score.h` - all placeholders ported (`VmCall_631F90`,
  `VmCall_7E98A0`, `VmCall_7E99A0`) + pair helpers and `Helper_7E9920`.
- `Trigger_Activate_Load_Unload_Save.h` - all stubs ported (`VmPair_631F90`,
  `VmCall_7E6AA0`, `Helper_7E6880`) + `Helper_7E6930` and pair/poll helpers.
- `Trigger_Activate_Lever.h` - all stubs ported (`VmPair_631F90/631E90`,
  `VmCall_7E60B0`) + `VmPair_631940`/`Helper_632060`; `Local_7E5F70` jump-table fix.
  FLAGGED: the 0x631940 empty-name gate may be inverted in earlier precedent files
  (binary: an empty name also needs 0x5B7 == 0xB); needs a cross-file reconciliation pass.

### 2026-12-17 - 0x631940 name-gate reconciliation (1 subagent, verified: build clean, step8_tests 0 failures)

Binary-derived semantics: op 1 is AreEqual (1 = equal), so the gate is
`IsEmpty(word) && 0x5B7 != 0xB -> pair[0] = 0`. The earlier ports had it inverted
(`!IsEmpty`). Fixed in 12 files: Trigger_Activate_{Prop,MiscEffect,Mounted_Gun,
Overall_Score,Particle,Racing_Countdown,Sound,Text_Effect,Trig_Noaction_Reactivate,
Vignette,Weapons,Load_Unload_Save}.h. Lever/Radar were already correct; Camera/
Loco_Move/Tutorial_Ctrl use the correct direction but remain inert until
`StringType::PerformOperation` exists.

### 2026-12-17 - wave 10 (4 subagents, verified: build clean, step8_tests 0 failures)

- `Trigger_Activate_Fog.h` - `VmPair_631F90`, `VmCall_7E5490`, `VmCall_7E5BA0` and
  `Sub_7E5720` ported + dependencies; `Helper_7E5C70` pair fix.
- `Trigger_Activate_Enable_Disable.h` - `VmPair_631940/631F90`, `VmCall_7E3C60` ported
  with `Helper_7E3950/7E39B0` and the 62E flag helpers; `Helper_7E3F90` pair fix.
- `Trigger_Activate_Dummy.h` - `VmPair_631F90`, `VmCall_7E3180`, `VmCall_7E3240`,
  `Helper_7E32E0` ported; 6 states verified.
- `Trigger_Activate_Color.h` - `VmPair_631F90`, `Helper_7DEC10`, `Helper_7DEEB0` and
  `Helper_7DEC90` ported; caller fixes in `Helper_7DEF30`, `State_7DF090/7DF200/7DF1C0`.

### 2026-12-17 - wave 11 (4 subagents, verified: build clean, step8_tests 0 failures)

- `trafficsystem_admin.h` - 12 helpers completed (7CA3B0/7CA460/7C9FC0/7CA1F0/7CA510/
  7CF4C0/7CFFB0/7D0C10/7D0FE0/7D0440/7D3A00/7D3B70); 6 large helpers left open
  (7C94B0, 7CA770, 7CC980, 7CF980, 7D1650, 7D3010).
- `Trigger_Lock_To_Mounted_Weapon.h` - all 3 thunks ported; caller pair bug fixed in
  `Handler_7FC340`; noted `Helper_632060` lacks the native lowercase step.
- `Trigger_Activate_Reset_Character.h` - all 3 thunks ported; pair fix in `Handler_7EE670`.
- `Trigger_Activate_Faction.h` - `VmCall_7E4310`, `VmPair_631F90/631E90/631940`,
  `Helper_632060` ported; pair fix in `Local_7E4E90`.

### 2026-12-17 - wave 12 (4 subagents, verified: build clean, step8_tests 0 failures)

- `Trigger_Activate_Door.h` - `VmPair_631F90/631E90` ported, `Helper_7E2930` full port,
  supporting pair/poll helpers added; call-site pair fixes.
- `Trigger_Activate_Combo.h` - `VmPair_631F90`, `VmCall_7DF450`, `VmCall_7DF520` ported
  with `VmPair_631940/631E90` and `Helper_632060`; remaining handlers re-verified.
- `Tutorial_pc_index_root.h` - `Helper_801E10` and `State_801F20` ported; park verified.
- `Subtitle.h` - `Helper_7AAA30/7AAE00` real ports, `Local_7AB2C0` rewritten from the
  jump table; `Local_7AB460`, `State_7ABA80/7ABBF0`, `Helper_7ABCE0` remain documented
  simplifications.

### 2026-12-17 - wave 13 (4 subagents, verified: build clean, step8_tests 0 failures)

- `master_control_object_fade_ctrl.h` - `State_74E920` fully ported; no stubs left.
- `database_mission_specific.h` - `Helper_62F5D0` fully ported + `State_648860` caller fixes
  (3-word buffer, Global[334] delete); park handler re-verified.
- `Trigger_Condition.h` - all three thunks ported; pair fix in `Handler_7F4A00`.
- `Trigger_Condition_Base_Type.h` - all three thunks ported; pair fix in `Handler_7F6400`.

### 2026-12-17 - wave 14 (4 subagents, verified: build clean, step8_tests 0 failures)

- `Trigger_Activate_Cutscene.h` - `VmPair_631940/631F90` ported, `Handler_7E1690` states 7-9
  and 16-18 completed; `Local_7E2110` pair and 0x5BF->0x5B9 poll corrections.
- `Trigger_Activate_Countdown.h` - `VmCall_7DFB20`, `VmCall_631E90` ported + pair fix;
  `Helper_7DFBB0` left open (needs `StringType::PerformOperation`).
- `target_dummy_root.h` - all 3 stubs ported (`VmCall_7B49F0/7B4A50/7B4BA0`).
- `prop_root.h` - `Local_7A0E40` ported, `State_7A1070` updated, GSA[117] fix in
  `State_7A14A0`; flagged a pre-existing `State_7A1190/7A11F0` restore deviation.

### 2026-12-17 - wave 15 (4 subagents, verified: build clean, step8_tests 0 failures)

- `master_mission_ctrl.h` - audited against the native ctor: no stubs remain; only
  `VmCall_501050` (SecuROM dispatcher, discarded result) is an intentional no-op.
- `Trigger_Condition_Logical.h` - `Thunk_631940/631E90` and `Helper_632060` completed;
  pair fix in `Handler_7F82C0`.
- `Trigger_Activate_Player.h` - `VmPair_631F90/631E90` completed; `Helper_7EA930`
  rewritten with `VmPair_631940`/`Helper_632060`; pair fixes at both call sites.
- `Particle_on_Hit.h` - `Helper_794B20`, `Handler_795520` (10-state), `Handler_794BB0`
  (16-state) completed; `State_794AC0` pair fix and `Create()` local-type corrections.

### 2026-12-17 - wave 16 (4 subagents, verified: build clean, step8_tests 0 failures)

- `camera_sound_ctrl.h` - `VmCall_4B9020`, `VmCall_4B90F0` completed; parks verified.
- `bird_aictrl.h` - `VmTail_499A2B`, `VmTail_49A48A` (6 call sites rerouted), `VmCall_49B14C`
  completed; park handlers verified.
- `Trigger_Activate_Objective.h` - `VmPair_631940` ported; `Helper_7E8E80` verified.
- `target_system_database.h` - `Helper_7B6790` completed; `Helper_7B6940` verified against
  the full native body; park handlers confirmed.

### 2026-12-17 - wave 17 (4 subagents, verified: build clean, step8_tests 0 failures)

- `node_trigger_activator.h` - `VmCall_7929F0` and `Helper_792B30` fully ported;
  `Handler_792FD0` deadline comparison corrected (was inverted).
- `Lever_Root.h` - stale `VmCall_13126A0` replaced by the real `WakeThread_501050`
  behavior; `State_728D80` call sites verified.
- `damage_ctrl.h` - `Helper_62F5D0` fully ported (mission_specific precedent) and the
  `State_63FFF0` 3-word caller buffer + list-op fix. Note: `vehicle_placeholder.h`
  still has a no-op copy of `Helper_62F5D0` for a later pass.
- `civilian_enemies_parent.h` - `VmCall_61DBF0` ported instruction-for-instruction.

### 2026-12-17 - wave 18 (4 subagents, verified: build clean, step8_tests 0 failures)

- `character_sentry_draw.h` - verified complete against native; no edits.
- `character_sentry_ai.h` - no stubs remain (195 functions parsed, census clean);
  stale header comment corrected.
- `camera_gfx_ctrl.h` - `VmCall_4B2CA0` -> `ResolveSunFlare_4B2CA0` real port + caller
  update; park/unverified handlers re-checked against native.
- `wind_mill.h` - `State_850A50` and `State_851290` completed; park handler verified;
  `ConvertDirectionToWorldSpace` arg frame, matrix row and quaternion fallback fixes.
  FLAGGED: `Node::ConvertDirectionToWorldSpace` in `TOD1/Node.cpp` numerically converts
  args[3] instead of reinterpreting the float bit pattern (affects every caller).

### 2026-12-17 - wave 19 (4 subagents, verified: build clean, step8_tests 0 failures)

- `weapon_shell.h` - 9 states completed (`State_845840/845FD0/8442C0` + `Helper_844020`,
  `845240/845300/8454A0/8454C0/848730/8489F0`); 3 left open (need `@847F20`, `@8460B0`,
  `@846580`).
- `virgilio_sign.h` - `Handler_834310` state 0, `State_833410`, `State_8341A0` completed +
  corrections (`State_833350/833490/834370`, `Handler_8334C0` normalization).
- `Trigger_Condition_Counter.h` - `Thunk_631E90` ported; pair fix in `Handler_7F6FB0`;
  remaining handlers verified.
- `target_dummy_physic_ctrl.h` - `VmCall_7B4660` completed as the Body/Head/Torso
  resolver; handler/state/`Create` re-verified.

### 2026-12-17 - wave 20 (4 subagents, verified: build clean, step8_tests 0 failures)

- `prop_ai_ctrl.h` - 5 handlers completed (`Helper_796D20/796950`, `Handler_7960F0`
  4-state, `7961E0` 11-state, `796500` 5-state, `796F10` 6-state) + corrections in
  `Handler_7968F0`, `State_7968A0/7967F0/796ED0/7964C0`; 5 large AI states left open.
- `master_control_save_ctrl_XBOX.h` - no unported bodies; 2 fidelity bugs fixed
  (`State_77E310` kind 6, `State_77E5D0` buffer), 10 comments corrected, 4 dead stubs documented.
- `database_animslot.h` - handlers/`Create` verified; `VmCall_6306D0` left open
  (needs anim-slot param engine types; shared with 2 sibling headers).
- `master_control_load_ctrl.h` - audited: no stubs remain; backlog entry was a grep artifact.

### 2026-12-17 - wave 21 (4 subagents, verified: build clean, step8_tests 0 failures)

- `database_animslot_crossblend.h` + `database_animslot_actioninfo_for_motions.h` -
  `State_640C70` journal fix, rest verified; `VmCall_6306D0` still open (needs
  MotionAnimSlot ActionAnimList accessors + `@630590`), consistent across the family.
- `character_physic_ctrl.h` - full audit; one constant fixed (`State_57E760` radius
  0.1f -> 0.15f); no stubs remain; large bodies checked structurally only.
- `character_action_ctrl.h` - `VmCall_501050` completed; no stubs remain. Note:
  `character_weapon_ctrl.h` and `master_control_save_ctrl_PC.h` still carry the same stub.
- `camera_move_ctrl.h` - 6 helpers completed (`Helper_4B74E0/4B7130/4B6F40/4B49C0/4B4590/
  4B4B20/4B4BA0`); `Helper_4B4C10` (442 insns) and `Helper_4B5300` (747 insns) left open.

### 2026-12-17 - wave 22 (4 subagents, verified: build clean, step8_tests 0 failures)

- `camera_basic_ai.h` - `Helper_4ADDC0` completed (DummyCamCtrl resolve); park handler verified.
- `bird_movectrl.h` - `Helper_4A1F80` (mode 1) completed; `Helper_4A0E50` (mode 0) and
  `Helper_4A2AA0` (mode 2) left open (stack-slot aliasing not verifiable statically).
- `Trigger_Condition_Vehicle.h` - `Thunk_631E90` ported; latent pair bug fixed in
  `Handler_7FA140`.
- `Trigger_Condition_Mission_More.h` - `Thunk_631E90` ported; `State_7F9500` off-by-one
  fixed (loop started at element index -1). All thread handlers verified.

### 2026-12-17 - wave 23 (4 subagents, verified: build clean, step8_tests 0 failures)

- `Trigger_Condition_Mission.h` - verified complete against native; no edits.
- `SpriteFader.h` - `Helper_7A9FE0` (real sprite-opacity/child logic) and `Local_7AA080`
  (full jump-table state machine) completed.
- `Pedestriansystem.h` - `Helper_795CD0` completed (nested child-of-child walk); rest verified.
- `Neighborhood.h` - `Helper_7920B0` fully ported (config list rebuild + `ConfigListPush`).

### 2026-12-17 - wave 24 (4 subagents, verified: build clean, step8_tests 0 failures)

- `master_delivery_control.h` - verified complete against native; no edits.
- `master_ctrl_rumble_ctrl.h` - verified; missing `_86B4B0(3)` journal added in
  `Helper_787450`, 2 comments corrected.
- `master_ctrl_on_movable_object_ctrl.h` - verified complete; no edits.
- `master_control_trigger_ctrl.h` - verified; `Proc_785EC0` local-2 vs 0x18 compare fixed.

### 2026-12-17 - wave 25 (4 subagents, verified: build clean, step8_tests 0 failures)

- `master_control_save_ctrl_PS2.h` - already fully ported; `State_77CE60` probe-buffer bug
  fixed (3-word layout, matches PC/XBOX siblings).
- `master_control_particle_damage_ctrl.h` - no stubs; `State_7508E0` erase condition fixed
  (ordered equality with -1.0f), NaN-safe compares in `Helper_74EDE0`.
- `master_control_delayed_message_ctrl.h` - fully verified against native; no edits.
- `Introcutscene_ctrl.h` - `Handler_722970` case 0xD receiver fixed (GetScene + zero word);
  stale unported comments cleaned.

### 2026-12-17 - wave 26 (4 subagents, verified: build clean, step8_tests 0 failures)

- `HUD_SettingsMenu.h` - `Helper_700B70` tail fully ported (border corner/line walks,
  mission icon split, list clears); park registrations confirmed native.
- `HUD_ammo_bar.h` - `Local_68C670`, `Handler_68D220`, `Handler_68EE90`, `Handler_6955B0`
  completed; 5 large helpers left open (`Local_692B90/691A10/690020/695640`, `State_68D450`).
- `database_mission_objective.h` - fully verified against native; no edits.
- `database_enemy_speaks.h` - fully verified against native; no edits (backlog false positive).

### 2026-12-17 - wave 27 (4 subagents, verified: build clean, step8_tests 0 failures)

- `Conveyor_root.h` - `Helper_6322E0` and `Local_634430` fully ported, `Helper_633430`
  implemented (orientation branch transliterated, not hand-proven); 2 skeleton errors
  corrected (branch polarity, RotationPoint name).
- `CollisionWarning.h` - `Local_61DF00` states 2-10 fully ported; state 0 corrected from
  `_86B4B0(3)` to `SetScriptPriority(3)`.
- `character_weapon_ctrl.h` - `VmCall_501050` implemented; all 150 functions enumerated.
  NOTE: `Handler_610900` chain-check call site passes the wrong thread vs native.
- `character_root.h` - deep audit; receiver/marker corrections in `Handler_5C3DB0`,
  `State_5C4F40`, `Helper_5C7E50`, `State_5C53B0`, `State_5C76F0`.

### 2026-12-17 - wave 28 (2 subagents, verified: build clean, step8_tests 0 failures)

- `character_player_ai.h` - `Helper_5AC390` fixed (tSTRING op-2 operands, missing
  @0x8E3070 call now modelled via GFXEffect shims); 5 orient-factor approximations
  documented as out of scope.
- `character_Normal_Move_ctrl.h` - audited end to end: no stubs remain; no edits.

### Census after wave 28

Every script header that carried a stub marker has been worked at least once.
Remaining work is the documented LEFT OPEN helpers and engine-level gaps listed
above, not unvisited files.

# TODO progress — TOD_tools

> **2026-12-19 (port-marker census)**:
> `scripts/port_marker_census.py` classifies every port/stub marker under
> `TOD1` as open (`not ported` / `unported` / `LEFT OPEN`) or documented-only
> (deviation or verified native no-op). Initial run: 43 open files, 65
> documented-only. First open item fixed: `AnimationAsset::MarkList1Entries`
> (`@900B60`, marks each `m_List_1` record at +0x14) is now called by
> `AnimLayer::BlendTo_Impl` after selecting a slot. The census now reports 42
> open files.
>

> **2026-12-19 (fourth movie call)**:
> `Handler_635FA0` (the `uk_mm010_025_mc_player` pipeline) runs states 0→5 then
> parks at stage 9/10 waiting for `params+0x34/+0x38`. Publishing both and
> waking the thread starts the cutscene movie: the fourth `MOVIECALL` is
> observed, and the pipeline continues to state 16. The player remains at the
> hangar room marker. The bridge still supplies placement and the pipeline
> handshake; authored rope travel is still open.
>
> **2026-12-19 (cutscene driver advances)**:
> Publishing `Cache+0x254+0xA8` after the bridge placement lets
> `Handler_7E1690` advance through states 0/4/10/12/14/19 (130 entries) instead
> of popping at Gate5. It parks at Tail19 waiting for `params+0x60`, the
> movie-completion flag, which nothing sets because the movie never starts.
> Still no fourth `MOVIECALL`. Next: find where the cutscene movie should be
> started relative to that completion flag.
>
> **2026-12-19 (cutscene driver reached)**:
> Waking the parked cutscene action thread lets `Handler_7E1690` run (2
> entries, states 0/4). It exits at Gate5 because `Cache+0x254+0xA8` is 0,
> the movie/stream allocation handshake. No fourth movie call. Next: port the
> Cache254 movie-allocation companion. The wake is env-gated
> (`TOD_WAKE_CUTSCENE`) and diagnostic only.
>
> **2026-12-19 (native animation pass)**:
> The player's `Animator` was LOD-culled from the character-list walk, so
> `ForceAnimationUpdate_Impl` never ran. A direct update on the
> `PlayerCharacter+0x50` character now runs it, and
> `AnimLayer::AdvancePlayPosition` (new) advances the active clip by real
> time. The bound `wire_glide` clip now samples (`playpos` cycles). The
> MotionLayer game-pivot delta is zero for this in-place hang clip, so wire
> travel still needs the physics/velocity path.
>
> **2026-12-19 (cutscene movie node)**:
> `uk_mm010_025_mc_player` is the actual `cutscene_ctrl(MoviePlayer)`; the
> `_movie` node is a Folder. The cutscene action thread parks at
> `Local_7E2110` states 2/3, with state 3 sleeping forever. Deferring the
> continuation and periodically waking the thread both failed to produce a
> fourth movie call. The gap is inside the cutscene controller's state
> machine, not the thread pump. Experiments reverted.
>
> **2026-12-19 (continuation deferral experiment)**:
> Deferring only the cutscene action's scheduled continuation (env-gated,
> thread kept attached) made the action stay `Activated=0` and still produced
> no fourth movie call. The synchronous drain is therefore not the cause; the
> cutscene controller's movie setup remains unresolved. The experiment was
> reverted.
>
> **2026-12-18 (player_teleport chain)**:
> With the player at the authored trigger, `Condition_Playerenter` still has
> no thread and `IsMet=0`. Setting the result property `0x833` through its
> setter and firing the root's `0x219` event does run the authored chain:
> `IsMet=1`, cutscene action `Activated=1`, root `Triggered=1`. The movie
> still does not play: `State_7E22B0`'s continuation
> (`Handler_7E13E0 -> Local_7E2110`) is lost with the port's temporary script
> thread, and the action's `ActionList` is empty. Remaining blocker:
> script-thread lifetime for scheduled continuations.
>
> **2026-12-18 (slide-wire ride)**:
> The `wire_glide` MotionAnimSlot now binds to the player motion layer
> (`playing=1`, `weight=1`), but the port never advances AnimLayer play
> positions. The Linux bridge therefore rides the player from the wire start
> `(-515.7,-83.6,-2380.5)` to `MM010_ErnestoCruz_Teleport_Room`
> `(-516.1,-140.0,-2216.3)`; the player is at the room marker on frames
> 30-150. That marker is inside the hangar (`Hangar_Door` 7.9 units,
> `Teleport_Hangar` 8.6, room emitters, air vent, interior triggers).
> The cutscene still does not play: `Condition_Playerenter` has no script
> thread, `IsMet` stays 0, the cutscene action stays `Activated=0`, and no
> fourth movie call occurs. Sending `0x13B`/`0x218` does not recreate the
> thread. Direct movie playback was removed.
>

> **2026-12-18 (wire motion path)**:
> `Handler_5F8880`/`Handler_5F7660` now run in the mission. `Handler_5F7660`'s
> `SetWorldPos` no longer crashes: the port applies the world-to-local
> conversion and marks only the actor's own quad-tree instead of walking a
> child chain that still contains a stale node. The player still does not
> travel the wire (position constant at the teleport marker; special
> controller `+0x40/+0x44/+0x50/+0x54` zero and `MoveCtrl+0x94` empty), so the
> authored slide and the `player_teleport` cutscene remain open.
> Follow-up: skipping the bridge movement block does not change the player's
> position, so the bridge is not the blocker. The player's `MotionLayer` is
> idle (`playing=0`, weight 0, play position 0) and its animation cross
> target is null; `MoveCtrl+0xF8` is 1 at the first `Handler_5F8880` entry and
> is cleared by `Handler_5F7660`'s Case12 tail. The wire animation is never
> bound, which is the next thing to fix.
>

> **2026-12-18 (character model list)**:
> Ported the `Cache+0x420` block of `init_cache::MegaProc71E280`
> (GOG `0x7206FA..0x7208AF`): resize to `Common+0x2D4` entries, then assign
> `civil`/`ram`/`default_character` from the `Characters` dictionary. With the
> list storage present, `database_mission_specific::State_648860` and the
> character registration at `@0x648870` fill the id-indexed slots. Verified
> live: 32 entries, element 10 is a `database_model_resource(Model)`, and the
> player animation child uses `/data/characters/ernesto/ernesto.model`.
>

> **2026-12-18 (later) — MM010 opening: map identity verified, rope state reached**
>
> Fresh title → New Game → MM010 run, stopped at frame 60 and at 180:
> `Maps` has 3,357 nodes / 999 models; Map09 is ID 7 and SUBMAP01 ID 10,
> matching MM010's award record and the three loaded-block slots. The earlier
> Map01/empty census predates the dispatch/list fixes. The slide-wire
> teleport now consumes only its own synthetic call-stack ref
> (`ScriptThread::ConsumeSyntheticCallRef`), reaching
> `teleporting_slidewire=1` and `CachedActiveCtrl=SpecialMoveCtrl` without
> debugger patches. Fixed along the way: movement-controller list arguments,
> weapon-init list reads, a null camera-state argument, and a stale sibling
> in `Node::_88D230` (mission now runs 180+ frames). HUD roots are enabled and
> their sprites reach `Sprite::Render2D` with valid textures, but the layout
> lands off-screen (health bar at x≈-43, y≈610 on 800×600), so HUD layout data
> remains open. Cache+0x420 is still empty (`MegaProc71E280` unported), so the
> Ernesto model cannot be selected yet. Details: `MM010_OPENING.md`.
>

> **2026-12-18 — New Game execution-context corruption**
>
> Reproduced New Game from the actual title/menu under GDB, shortening
> only the three intro movies. A hardware watchpoint on `tFolder` caught
> `master_control_load_ctrl::BlockLoadDelete` freeing the type metadata:
> `Proc_748840` allocated its block-load local at stack offset 8, but a
> nested script send left `CurrentLocalOffset` at 1. The resumed caller
> interpreted a folder pointer in another frame as its temporary struct,
> then deleted the folder's `m_ScriptEntity` as a string.
> Script dispatch and the thread pump now preserve the caller's node and
> local/parameter offsets across nested execution; the pump publishes each
> active frame's node. The nested-thread regression and all 193 checks pass.
>
> The next load reached destructible initialization, exposing Windows list
> header reads in `destructable_object_placeholder::ListElemFromWord`.
> Replacing them with `ListType::ReadElementWord`, and correcting its
> property poll to read a property rather than send a method, produced
> 999 model nodes under `Maps` (3,345 nodes total). The slots held
> `MAINMAP_Map09_Jungle`, `SUBMAP01_Map09_Jungle`, and `MM010_ErnestoCruz`;
> the draw census reached ChainLinkGate, GunTower, and Tent_Both_Open at
> LOD 0. Thus the earlier empty Map01 branch census is not evidence that
> the current mission is loading geometry under the wrong identity.
> MM010's award record polls map 7 and submap 10, matching the loaded
> folders' own ID properties exactly. The following particle-trigger crash
> used a bogus `0xffffffff` resource from another native-layout list read;
> fixing its accessor and list operation arguments passed that point.
> A screenshot now shows the jungle, tents, and player. Next, the opening
> weapon reset polled a null Cache+0x270 controller target (+0xC); merely
> guarding that poll exposed repeated reset replay at index 0 (the weapon
> count was a valid 20). The reset now returns while its target is absent.
> The final title → New Game → MM010 run advanced through 60 consecutive
> mission frames without a crash, with 999 models still under `Maps`.
> The rebuilt binary was copied to `~/tod-menu/tod_native` for `play`.
> All 193 regression checks pass. The character is still the bridge's
> default player above the tents: the authored Ernesto opening, wire ride,
> HUD, and full mission progression are not validated by this check.
> Logs: `build/stable-mission-run.log`, `build/context-run.log`,
> `build/placeholder-run.log`, `build/particle-run.log`,
> `build/weapon-iterate.log`, and `build/context-tests.log` (generated,
> not tracked). Screenshot: `build/first-mission-rendered.png`.

> **2026-12-16 — list op9/op11 layout audit (startup crashes)**
>
> Headless New Game on the merged tree crashed at startup four times in a
> row, each inside `ListType::PerformOperation` during `init_cache::CacheWalk`.
> The fork's commit `1394201` changed op9 to read the list-handle pointer at
> `p[m_ListElementSize]`; most ported call sites still pass the legacy
> `{element words..., &handleWord at [1]}` buffer, so the new index walked
> past short buffers and dereferenced garbage (SIGSEGV at `ListType.cpp:571`).
> Enumerated all 41 multi-word list types at runtime (`list(s_CtrlBone)` 10,
> `list(vector)` 3, `list(quaternion)` 4, `list(hinge_element)` 16, …) and
> statically cross-checked all op9 call sites: 33 use multi-word list types.
> Restored the single `p[1]` convention in `ListType::PerformOperation` and
> moved the fork's eight native-layout buffers (`barrel_respawn_manager`,
> `character_physic_ctrl`, `damage_ctrl`, `vehicle_root`) back to `[1]`.
> `database_animslot_crossblend` and `target_system_database` kept their
> element-sized buffers but now place the handle at `[1]` so the Clone cannot
> over-read. `car_move_ctrl::Helper_4FDD70` op11 was passing raw values where
> the core expects pointers — now `{&index, &value, &handleWord}`. Build clean,
> `step8_tests` 0 failures, headless engine reaches the main menu without a
> crash. Remaining pre-existing approximation: some older op9 sites pass raw
> list words instead of `&handleWord`; those paths were no-ops before the
> sweep and were not changed here.
>
> **2026-12-16 — MM010 mission start**
>
> New Game selects MM010 by the folder's authored ID. Removed the
> manual MM092 post-fall dispatch. For comparison, an isolated build
> also skipped the entire stage-7 load, teleport and camera block.
> Earlier Linux startup stages remained enabled. GDB shortened only
> the first three movies.
>
> The condition registered a null argument at 0x7F48F2. The controller
> reads argument zero at 0x789B32 and walks a list of entities at
> 0x78B092. Passing the condition and using the entity-list stride
> restored 0x216 followed by the parent's 0x219.
>
> A watchpoint caught the settings publisher overwriting Sub_Type
> (878) with 120. The receiver at 0x4AB1EF is SettingsSaveNode via
> Cache+0x398. Correcting it restored one condition and 50 actions
> on the START root without patching IDs in Scene.
>
> Player action 112 received 0x1FB with AllowActivate zero because
> Helper_7EA930 was empty. Named scene lookup now resolves the target.
> With stage 7 disabled, MoveCtrl received -30 with the real marker.
> State_5112A0 reads its world position from the argument at 0x511331.
> GDB measured (-515.724, -83.617, -2380.473) at the move request.
> This confirms the destination, not character travel or cutscene playback.

> **2026-12-15 — New Game starts on the wrong Jungle mission**
>
> The engine queued MM010_ErnestoCruz (Mission 0, PlaceInList 1)
> before Scene::Update explicitly selected MM092_EscapeJungle
> (Mission 24, PlaceInList 16). Both use map 7 and submap 10,
> MAINMAP_Map09_Jungle and SUBMAP01_Map09_Jungle. The earlier
> entries calling MM092 the first mission misidentified the opening.
>
> A separate MM010 comparison build loaded the same Jungle blocks.
> GDB captured START_MM010_ERNESTOS_DEATH_Trigger with children
> Condition_START_Mission_Start_Trigger, Activate_ENABLE_SlideWires
> and Activate_TELEPORT_Player_to_SLIDEWIRE. A second live inspection
> confirmed the enable target Ernesto_SlideWires and action 112 targeting
> MM010_ErnestoCruz_Teleport. The separate player_teleport folder pairs
> Condition_Playerenter with Activate_CUTSCENE_uk_mm010_025_mc. Its
> child action 116 targets MM010_ErnestoCruz_Teleport_Room. This is
> not evidence that 025_mc plays before the ride. Only the first three
> startup movies were shortened in GDB. Neither run reached a fourth
> PlayWithStopEventAllocated call. cutscene_ctrl and cutscene_load_ctrl
> still lack their method handlers.
>
> The cache now resolves the exact database_mission_award script and
> indexes MissionDict, main maps and submaps by authored ID. The loader
> received real folder and teleport names. A watchpoint caught Loop5
> incrementing the list handle after nested dispatch changed the local
> offset. Proc_74A8F0 now uses its own frame base. Recheck cleanup with
> stages 7/8 disabled. The regular MM092 run initially placed PlayerCharacter
> at the tent, then P0TRACE reported (0,0,0). Investigate the position
> reset before treating movement as verified.
>
> Next, trace MM010's mission-start condition and cutscene dispatch
> through to player attachment. The MM092 bridge manually fires the
> post-fall START event, so it cannot verify the opening rope ride.
>
> **Update 2026-12-15 (p0 census complete — 0 stubs in 399 headers)**:
> `scripts/p0_census.py` now exits 0: "P0 script ports complete: no
> stubs, no TODO markers, no duplicate definitions". Of the 137
> flagged Decrease-only bodies, 133 were verified against the disasm
> cache as native tail-only stubs (`mov arg,%ecx; jmp @0x48CD50`)
> and marked "Verified faithful" with their VAs; 3 were real bodies
> now ported (`Vehicle_sound_ctrl` State_827840 slot0=2,
> `weapon_placeholder` State_843380 slot0→*args, and
> `master_control_resource_ctrl` Proc_75F2C0 with helpers
> Helper_75E9E0/Helper_75E6B0 — the latter a former SecuROM thunk
> with a real body in GOG; residual uncertainty: the Cache+0x24
> poll chain receiver and property-0x6BB get target in
> Helper_75E9E0, modelled per objdump register tracking).
> `HUD_intermission` State_4A6 (method-id-named, native @0x6AE530)
> also verified tail-only. The census dupe check now keys on
> name+parameter list, clearing AA_chain_gun's legal ParamFloat
> overload false positive. Verification: census exit 0,
> `tod_native` build exit 0, `step8_tests` 185 PASS / 0 failures.
>
> **Update 2026-12-15 (TODO count to zero + handler audits)**:
> All 27 remaining `TODO` occurrences in `TOD1/` + `tests/` are
> resolved — the substring count is now **0**. The genuinely blocked
> items were unblocked by fixing repo list op9 to the native layout:
> `ListType::PerformOperation` case 9 now reads the handle at
> `p[m_ListElementSize]` (elemSize=1 callers unaffected; census:
> 189 op9 sites, only 4 multi-word buffers, all fixed to pass
> `&handleSlot`), which enabled the previously skipped pushes in
> `barrel_respawn_manager` (list380/list25) and
> `character_physic_ctrl` (both list380 normal pushes). The
> `character_Normal_Move_ctrl.h` (20 handlers) and
> `character_player_ai.h` (23 handlers) audits proved the stale
> Create() censuses false: 33 park-shape handler bodies were
> rewritten faithfully from native disasm (per-state gate word
> counts, jump tables, park/frame-wait tails; 10 already faithful),
> documented hang-avoidance deviations preserved, two-stage
> rotation second-stage factors modelled 0.0 where REA renders the
> native orient load as 0 (flagged in-file). Remaining sites were
> stale/completion notes reworded, the unused
> `TODO_IMPLEMENTATION` macro definitions removed from `stdafx.h`,
> and `Trigger_Condition`'s stale local census deleted (9/9 verified).
> Verification: `tod_native` build exit 0, `step8_tests` 185 PASS /
> 0 failures, `p0_census.py` clean for both audited files, TODO
> occurrences in `TOD1/` + `tests/` = 0. Note the census still flags
> 137 Decrease-stub bodies in 57 other headers — those are separate
> from TODO markers (mostly documented verified-faithful natives).
>
> **Update 2026-12-15 (script sweep complete — all 70 `TODO: unported`
> headers ported)**: the 70 script headers under `TOD1/scripts/` that
> carried `// TODO: unported …` stubs are now fully ported from
> `TOD-GOG.exe` (839 registered handler bodies total; +80,130 lines).
> Method: binary-derived class specs extracted by
> `/tmp/opencode/gen_specs.py` (factory located via the class-name
> string push + `0x48A530` Scriptbaked ctor call; members/methods/
> locals/field_60/parent recovered from the baked `Create()`),
> per-class briefs in `/tmp/opencode/briefs70/`, handler bodies decoded
> from objdump slices with REA/Ghidra (`procedure_pseudo_code`,
> detail complete) cross-checks, and structural verification with
> `/tmp/opencode/check70.py` against the binary specs. The final 25
> files were ported by 8 parallel subagents (Bullet_Manager,
> car_move_ctrl, damage_ctrl, database_taxipoint,
> database_traffic_point, default_Lever, default_loopSoundEmitters,
> default_weapon, Destroyable_Object_Move_Ctrl,
> destructable_object_placeholder, FOG_Controller,
> generic_object_effect, GFX_controller, goodie_placeholder,
> HUD_combo_total_score_bar, HUD_health_bar, HUD_health_trigger_watch,
> HUD_objective, HUD_on_foot_root, HUD_Pause_Statistics,
> HUD_pickup_effect, HUD_power_up, HUD_radar, HUD_text_bouncer,
> LoopSoundPlaceholder); the central compile pass fixed the remaining
> first-pass errors (member-template in the function-local script
> class, `Quaternion.a` → `.w`, asm-label shims for
> HavocPlaceHolder/PlaceHolder/RigidBody/Model-private accessors not
> visible in the script TU). Verification: `check70.py` 25/25 OK,
> `grep -rl "TODO: unported" TOD1/scripts/` = 0 files,
> `cmake --build build -j8 --target tod_native` exit 0,
> `step8_tests` 185 PASS / 0 failures.
>
> **Semantic approximations in the final 25 (structure/gates/journals
> preserved; exact native register/SSE choreography not always
> recoverable — per-function details in the in-file comments)**:
> `car_move_ctrl` — `Helper_4F93E0_Modelled`/`Helper_4F2040_Modelled`
> are documented modelled leaves for undecoded native helpers;
> `Helper_4E8F60` quad-tree query modelled as empty result;
> `Helper_4FDD70` hint-node name-table order reconstructed from
> `.rdata`; point-solver vec4 compositions may differ in detail.
> `damage_ctrl` — `Helper_63D340` indices ≥5 use the shared default
> tail (per-index branches 5–8 not fully decoded); `State_6398C0` SSE
> dance simplified from REA. `Bullet_Manager` — `QuatRotateWords`
> signed-cross-product schedule may deviate in sign/component.
> `database_taxipoint` — `Local_6529D0` resume states 11–15 restart
> the element loop instead of resuming mid-iteration (repolls are
> side-effect-visible). `generic_object_effect` — re-entry states
> re-run sections rather than resuming mid-sequence; quaternion
> helpers reconstructed as standard rotate/Hamilton product.
> `FOG_Controller` — `Local_6817C0` re-entry recomputes channels from
> live fields (same fixed point, native resumes mid-channel).
> `default_weapon` — `Helper_667C10` SetParent this-pointer inferred;
> `Handler_665880` state-1 park simplified. `HUD_on_foot_root` —
> `Helper_6DC260` vector resolution/quaternion order best-effort
> (largest risk). `HUD_Pause_Statistics` — `Helper_6E1880` later
> TB/BG pair constants may differ in detail. `HUD_power_up` —
> icon-struct layout and `Handler_6EB420` setter targets
> reconstructed. `HUD_radar` — `Handler_6F3AD0` mid-body re-entry
> approximated; `Helper_6F1CA0` blip-list tail from REA;
> `Helper_6F39C0` tail ReleaseMemory omitted (garbled native args).
> `Destroyable_Object_Move_Ctrl` — `Local_672A70` bounce/contact
> buffer layout inferred. `destructable_object_placeholder` —
> `Handler_67D800` gate placement (states 8/12/13) approximated,
> arg-buffer orderings semantic. `HUD_health_bar` /
> `HUD_combo_total_score_bar` — vector-shuffle reconstructions;
> `State_688110` native double-test quirk reproduced as decoded.
> `goodie_placeholder` — `Helper_68BB10` journal receivers
> best-effort. `default_loopSoundEmitters` — entry-equality test
> ported as `entryWord == local0` (native slot compare obfuscated).

> **Update 2026-12-15 (P0 gameplay verification round)**:
> Headless New Game drives (GDB intro-skip, held-key input) with a new
> env-gated `TOD_P0_TRACE=1` diagnostic in the Linux mission bridge
> (P0TRACE pos/state/camf, P0CENSUS named-node dump, P0ENEMY tracked
> enemies + AICharacter pool, P0WALL/P0TRI geometry dumps):
> player movement VERIFIED (run 5 u/s, Shift-walk 1.8, crouch 1.1,
> strafe both ways, right-drag orbit; jump apex +0.95u with clean
> landing; idle/run/walk/crouch/air poses all transition — the Linux
> bridge locomotion in `Character::SubmitLocomotion`, native player
> threads also live with callstack 3). Tent exit BLOCKED: the spawn
> tent (`Tent_One_End_Open_ERNESTO`) is sealed in bridge collision;
> natively the player starts hanging/sliding on the wire above camp
> and the fall-off fires the START folder — the stage-7 teleport
> bypasses that intro, so `Condition_START_FalloffWire`
> (`Trigger_Condition_Vehicle`) never becomes true. New bridge
> stage 8 dispatches the condition-met `0x219 {actor, cond+0x3C}`
> to the START folder (all condition evaluators fire 0x219 on
> m_Parent): the military garage door leaf opens, but the player
> wedges in the hinge pocket at (-519.7,-2279.2) against
> Garage_Collision + leaf + west wall (disabling those nodes
> prevents the leaf opening — they carry the door proximity
> trigger). Enemy AI/combat NOT reached: airstrip teleport test
> (`TOD_P0_TELEPORT=x,y,z`, e.g. -473,-136,-2176) shows pooled
> AICharacter1-9 stay at origin and NO enemy activates/moves —
> ENTER-condition trigger folders never fire for the bridge
> player; player is unarmed (no weapon-enable folder fired) and
> LMB does nothing. Vehicles untested: mission vehicles are
> scripted placeholders that spawn on trigger; no player-entry
> evidence yet. Mission completion / next-mission progression
> remain blocked behind tent exit + enemy activation.
>
> **Tent-exit follow-up (same day, drives v14–v30)**: the garage
> leaf opens on player proximity (timing-flaky at software-GL
> frame rates; a long W hold at the door usually opens it) and
> the player crosses into the north strip (z −2284..−2279.6
> barrier), but that strip is a dead-end pocket in the bridge's
> render-derived collision: north wall (z≈−2283.2 face), west
> wall (x≈−520), barrier + open leaf — the only free direction
> from the NW corner (-519.5,-2282.2) is back SE through the
> door. A vertex-level dump (`P0TRI`, 325 triangles at the
> vestibule) shows the two diagonal north-wall segments meeting
> at vertex (-517.6,-2283.2); offline raycast (R=0.36) finds
> NE exits (yaw 110–160° from strip points (-518..-516,
> -2283..-2279)) through that vertex gap, which in-engine
> `Slide()` deflects around on coarse approaches. Next attempt
> queued: feedback-orbit the camera to yaw 195° (reads camf
> from P0TRACE, drags, re-measures — drag gain 0.005 rad/px
> measured) so Shift+W+A heads yaw150° through the vertex.
> Disabling `Garage_Collision`/`MilitaryGarageDoor_Closed`
> does NOT free the player (drives 16–18: leaf then never
> opens — those nodes carry the door proximity trigger).
> Desktop `:0` note: title screen renders fine on hardware GL
> in the current tree; the “black screen” on launch is the
> ~30s init + full-length intro movies. Clean `8c5e766`
> segfaults on `:0` during intro render (parked, parallel
> gfx session owns that area); `TOD_SCREENSHOT` readback in
> `GfxInternal_OGL::Present` was moved before the swap
> (still black — engine clears via deferred FBO copies, so
> the helper can't probe the default framebuffer).
>
> **Native load chain unblocked (same day, drives v31–v47)**:
> `State_74C2A0` re-read `CurrentScriptNode` after
> `Helper_747FA0` (which sets it to Common and never restores
> it), attaching the `Proc_74BE10` thread to `common(Node)` —
> its tail read common params+0xC=0 forever and `Proc_74A8F0`
> was never pushed. Native `@0x74C2A6` saves the node in edi
> *before* the helper and pushes that; port now captures it
> the same way. With stages 7/8 off the native chain runs
> end-to-end (`74BE10 → 74A8F0` loops → BLOCK LOADs →
> `Helper_745DA0` walks → `Proc_7478E0` finish pass), after
> fixing `Trigger_*` list-op conventions (op3/op4/op7/op9
> address-of-listWord; `Helper_7FC750` crashed on `{0,list}`)
> and `Trigger_Root::ElemAt`/`listCount` raw-layout reads
> (repo `ListStorage` is a `vector<char>`). Remaining breaks
> in chain order: (1) wrong map slots — Map10 folders record
> instead of Map09 because mission-entity polls (props
> 0xA/0xB, OptionValueType3/4 indices into DB_MAP/SUBMAP_LIST)
> return Map10 indices; (2) Loop5 teleport names empty —
> `Proc_78D3F0` writes MissionCtrl params+0x34 (prop 0x8D5)
> from mission-entity poll 9 and +0x30 (prop 0x5B6) from poll
> `out`, both read 0 in the port, so Branch B/C staging
> produces `{block,""}` and the player is never placed on
> the wire — same mission-entity property mapping problem
> as (1), likely fragment application/registration order
> for `database_Mission_ID` folder nodes; (3) flaky
> use-after-free in `Trigger_Activate_Sound` findPhase name
> words (crashes some runs, clean others).

> **Update 2026-12-15 (subagent waves 1-6 complete)**:
> Mission-path script ports via parallel subagents: HUD_mission,
> database_mission_specific/objective, and the entire
> `master_control_*` family (load, save + PC/PS2/XBOX siblings,
> input, realtime_input, cheat, decal, particle_damage,
> pedestrian_path, collision, time, rewind, taxi, rumble,
> Probe_updater, resource_sub, streamed_sound_Emitter, Bleed,
> select_powerup, trigger, delayed_message, on_movable_object)
> are fully ported. Also landed: camera/render fixes, skeletal
> animation fallback, streamed-sound acceptance, controller
> input mapping, TextSlot fix (24 -> 0). Build clean,
> 183 step8 checks pass, menu + MM092 verified headless.
> Backlog: 79 files / ~703 handlers (~699 locals), led by
> the `HUD_*` group (29 files).

> **Update 2026-12-15 (status refresh @ `37277f7`)**:
> New Game reaches the first mission (`MM092_EscapeJungle`) and the
> menu-to-mission path is crash-free in headless runs. Landed since
> the 2026-12-14 updates: streamed-sound acceptance + Linux playback
> (`03ac918`), Linux controller/mouse binding names (`12d5714`),
> facial + chicken animation bindings (`43f7e7a`), HUD settings
> states 0x470-0x479 (`5c9c4a5`, `6b509b5`). `step8_tests`: 183 pass.
> Startup log budget (menu segment, duplicate logging included):
> sound INPUT errors 0, NULL animation 0, keystr 0; remaining:
> `ResolveObject()` on non-dynamic nodes, invalid TextSlot
> assignments, duplicate-name lookups, unfreed assets. See
> **Current status (2026-12-15)** below for the fully-ported file
> table and the prioritized next-fix list (the detailed checklist
> further down remains the cumulative baseline).

> **Update 2026-12-14 (Normal_Move stubs solved)**:
> All 78 remaining Decrease stubs in
> `character_Normal_Move_ctrl.h` ported via six
> parallel subagent batches (snippets in
> /tmp/opencode/nm_batch1-6.txt, spliced+verified by
> main agent with a definition-anchored parser after
> one batch-4 splice duplication fix-forward).
> Helpers: `Helper_566190` (list sweep, batch 3;
> batch 5's duplicate skipped). 48CE10 Stores use
> a2=0, 48CDF0 a2=-1 throughout (verified wrappers).
> Commits `6131e3a`..batch6 on fork/linux-port.
> Build clean, step8_tests pass; stub count verified
> 0, no duplicate definitions. Both player script
> files are now stub-free. Remaining P0: sibling
> move/combat script files (registration-only stubs)
> + P1 systems.


> **Update 2026-12-14 (player_ai stubs solved)**:
> All 73 remaining Decrease stubs in
> `character_player_ai.h` ported via six parallel
> subagent batches (snippets in /tmp/opencode/
> pa_batch1-6.txt, spliced+verified by main agent).
> New helpers: 5AC6D0 (batch2), 5B4970 (batch3),
> 629490/62F020/46BB10/465C90/5AC390 (batch6).
> Notable integrator fixes: 48CE10-wrapper Stores use
> a2=0 (@48CE10 pushes 0; @48CDF0 pushes -1), batch6
> col-0 indentation normalized on splice. Commits
> `52c4e9e`..batch6 on fork/linux-port. Build clean,
> step8_tests pass; stub count verified 0.
> Remaining P0: 78 Normal_Move_ctrl stubs + sibling
> move/combat script files.


> **Update 2026-12-14 (P0 states batch)**:
> Ported with the nine dispatchers: Normal_Move
> `Helper_55B880` (stance/probe decision) + 13 states
> (562470-family x8, 562890, 55CCD0 + `Helper_629490`,
> 565210/5652A0, 55CE80, 55FAD0/55FBD0/55FBB0/55FB90,
> 5703E0, 5623E0); player_ai `Helper_5ACB80` (stance
> reset) + 11 states (5B0310, 5AFF60, 5AF7F0, 5AFF10,
> 5AFEF0, 5ABF60, 5B8960/5B8920, 5B8860, 5B8820, 5B5B10,
> 5B5820, 5B8AB0, 5B5AE0, 5B02F0). Commits `b16ba49`..
> `2438103` on fork/linux-port. Build clean,
> step8_tests pass throughout. Remaining: ~160 Decreases
> stubs across the two files (next: 566190-dependent
> Normal_Move states, 5ACB80-family player_ai states,
> nested-list 5B53xx states) + sibling move/combat
> script files. Menu-fade intermittent crash unchanged
> (pre-existing, identical stack at 431bb5a).


> **Update 2026-12-14 (P0 dispatcher spine complete)**:
> All nine named player dispatchers ported from TOD-GOG.exe
> plaintext (objdump receiver-verified): Normal_Move
> `56A170`, `5667E0` (+`Helper_566040`), `56EE80`
> (+`Helper_55BFB0`), `56DB10`, `56C0A0` (last, LAB slerp
> chains modelled semantically for native stack aliasing);
> player_ai `5B6E10`, `5B3690`, `5AE260`; field_60
> `5ACE10`/`55CB50` faithful (no park self-push). Local
> helper copies added per file (46BB10/46BA10/46C070,
> 4659A0/465AA0, 62E110). `MotionLayer::GetWorldEndOrient`
> self-assign bug fixed. Commits `e726792`..`956b5cf` on
> fork/linux-port. Build clean, step8_tests pass throughout.
> Drives this round still hit the pre-existing intermittent
> menu-fade crash (`WriteScriptInformation` via
> Scene::Update, identical stack at 431bb5a) before mission
> load; no new mission-load evidence since drive13.
> Remaining P0: ~180 park/stub states in
> character_player_ai.h / character_Normal_Move_ctrl.h and
> the registration-only sibling move/combat script files
> (action/animation/bone/combat/weapon/sound/trigger/...).


> **Update 2026-12-14 (P0 player dispatcher spine, partial)**:
> Ported from TOD-GOG.exe plaintext (objdump receiver-verified):
> Normal_Move `Handler_56A170` (locomotion driver, slots/list
> tail), `Handler_5667E0` (turn-to-face driver) + `Helper_566040`
> (prop-0x30 list walk) + local `Helper_46BB10`/`Helper_46C070`
> quat helpers; player_ai `Handler_5B6E10` (stance setup),
> `Handler_5B3690` (setup chain gates 1-0x11, local
> `Helper_62E110`/`4659A0`/`465AA0` copies); field_60 idle
> handlers `5ACE10`/`55CB50` now faithful (no park self-push).
> Also fixed `MotionLayer::GetWorldEndOrient` self-assignment.
> Commits `e726792`, `321b91b`, `34a078b`, `2367c78` on
> fork/linux-port. Build clean, step8_tests pass. Headless
> drives hit the pre-existing intermittent menu-fade crash
> (`WriteScriptInformation` via Scene::Update, identical stack
> at 431bb5a drive14) before reaching the mission, so no new
> drive evidence this round. Remaining P0 dispatchers:
> player_ai `5AE260`; Normal_Move `56C0A0`, `56DB10`,
> `56EE80`; then ~180 remaining states + sibling move/combat
> script files.


> **Update 2026-12-14 (later still, GOG-unblocked engine cluster)**:
> realtime walk `@892B10` + `Node::_88E1E0` ported from TOD-GOG.exe
> plaintext previously (`5decf02`). This batch: rewind-flush cluster
> `@894BF0`/`@894A80` (`Scene::ResetRewindBuffer` was a stub),
> `@8AAE20`/`@8AAD20` (`TransactionBuffer` segment seal/truncate),
> `@893A50` (update/blocking-list script-state reset), and the
> ModelsList tag walk `@893B30` with helpers `@894850` (set tags) /
> `@894860` (read tag bit 1) -- all from `TOD-GOG.exe` plaintext
> (in the old dump these were SecuROM slot thunks). Tags live in
> the low bits of the port's `ModelsList` Model* entries;
> `Bullet::ClearBullets` untags before use. Verified: build exit
> 0, `step8_tests: 0 failure(s)`; 90s headless smoke from the real
> data dir ran crash-free (intro-skip x3, 7351 camera frames).
> Remaining from that cluster: `@8AAB70` (body verified present in
> GOG) and the rewind recording/collect walk `@897B1A..@897E2E`.
> Collision cluster re-censused against TOD-GOG.exe the same day:
> builder `@8C67A0` + resolvers `@8C73C0`/`@8C7C30` and all callees
> are plaintext in GOG (no Windows dump needed); porting them (plus
> `@854130`, `@8C8AD0`, `@8A63E0`, probe Update_Impl loop) is the
> next batch. `PlaceHolder::GetCollisionPivot` `@891180` verified
> against the GOG body (signed-compare fix).


> **Update 2026-12-14 (placeholder scripts plan complete; all 38
> placeholder classes ported)**: ran `PLACEHOLDER_SCRIPTS_PLAN.md`
> steps 1-20. Census (TOD-GOG.exe, verified harness): 38 classes,
> 757 members / 427 methods / 494 locals. All 38 files now carry
> native-order registrations with ported handler bodies (steps
> 12-16, commits `8a80667`, `ded82de`, `175f7f6`+`0b42558`,
> `2a3b6de`+`84a0ec6`+`af268f4`+`301d11b`, `337de30`); zero
> `TODO: add members and methods` placeholder lines and zero
> `body not yet ported` stubs remain in the 38 files. Large
> steering/sound machines in vehicle_ai / Vehicle_sound_ctrl /
> vehicle_placeholder / vehicle_navigator (Handler_811AE0 states
> 17-28 in particular) and misc long states are gate-faithful
> structural skeletons with documented deviations (Conveyor_root
> precedent); see the plan file for per-family notes. Verified:
> `tod_native` + `step8_tests` build clean, `step8_tests:
> 0 failure(s)`; headless Xvfb+GDB intro-skip run reached the
> running engine loop with no crash inside the 25s smoke window
> (title-frame capture not verified in-session). Recount
> 2026-12-14: **142 TODO lines in 133 files** under `TOD1/`
> (.cpp+.h), down from 181/175 at the 2026-12-12 snapshot
> (the 38 placeholder lines are gone).

> **Update 2026-12-14 (later, fidelity pass complete)**: every
> Step-19 follow-up skeleton in the 38 placeholder files replaced
> with sequential exact-VA ports (per-handler commits
> `287b127..1578681`, all pushed to fork `linux-port`; see
> `PLACEHOLDER_SCRIPTS_PLAN.md` Step 19). Verified: **0
> `structural skeleton` markers in all 38 files**; clean rebuild
> exits 0, `step8_tests: 0 failure(s)`; headless smoke from the
> REAL data dir (`/home/Development/tod_recomp/...`, 474MB
> blocks.naz) mounted archives (759 entries), intro-skip
> breakpoint fired 3x (`end of stream` x3), and a visible title
> frame was captured (1280x960, 150k colours, yellow logo on
> black). Earlier black-frame smokes ran from
> `TOD/Tod_recomp/...` whose .naz files are 16MB padded
> placeholders with no EOCD (shared block not found, scene load
> early-return) -- wrong directory, not an engine gap.

> **Update 2026-12-13 (mission init complete; player script chain
> landed)**: master_mission_ctrl: last stubs ported (Proc_789E20,
> Proc_78ED80 + Helper_78B770, Proc_78A3C0, State_78CE00 +
> Helper_78BC50, State_7899D0, State_789C10). master_control_load_ctrl:
> Proc_74A8F0 + Helper_745DA0 + Proc_74B760 ported — the old
> SecuROM blocker is plaintext in TOD-GOG.exe (@0x745DA0 = four
> descendant walks 0x13A/0x13B/0x161/0x1DA; @0x406AB0 never called
> here), so the Scene bridge bypass of Proc_74A8F0 can retire.
> character_root: full Handler_5C3DB0 29-state dispatcher + all 23
> paired states ported (Handler_5C3060 verified natively park-shaped
> via REA), helpers 5C1590/5C1C90/5C2DD0/5C7E50/5C1C20/5C1560.
> character_player_ai (92 methods/76 locals/21 handlers) and
> character_Normal_Move_ctrl (99/118/18): registration extracted
> from GOG ctors (@0x5B8C80/@0x5705E0) with park-shaped handlers
> (native Adjust values) + Decrease stub states — bodies remain
> the TODO census in those files. ScriptDatabase.cpp gained
> AnimLayer.h/MotionLayer.h complete-type includes (precedent:
> Character.h). Verified: full build + step8_tests 0 failures;
> headless GDB-skip run reaches title and accepts Enter into the
> menu transition with no crash (black menu frame is the known
> pre-existing gap).

> **Update 2026-12-13 (GL matrix transpose fixed; world-matrix
> propagation fixed; jungle renders correctly framed)**:
> LoadGlMatrix no longer transposes: uploading row-major DX
> storage directly yields the transposed math matrix GL
> needs for row-vector clipping (proven numerically);
> the double transpose made GL apply inverse rigid
> transforms (skybox fill + terrain streaks). Mission frame
> now renders the real Map09 jungle (temple plaza, hills,
> trees) from the bridge camera. Two Node bugs stranded
> moved subtrees at their local offsets: SetPos/SetOrient
> dirty-marked only 2 levels (now recursive _88D230(0) over
> the full subtree), and ApplyMatrixFromQuadTree copied the
> position vector's w (authored 0) into the translation row
> instead of 1.0 (native @8923A0 sets constant 1.0; REA
> pseudocode), which zeroed parent translation in every
> child composition. Player skeleton/weapons now compose to
> the spawn point. character_root registration landed (23
> methods/18 locals/field_60 census from native ctor
> @5C8D6D-@5C90B2; park-shaped handlers @5C3060/@5C3DB0) —
> PlayerCharacter still shows no live thread after the
> 0x1D7 broadcast (dispatch path TBD) and character bodies
> still do not draw (port Character : Node has no Render
> submitting its m_ModelRes pivots; Animation node carries
> Character_ctrl). Skybox texture striping and the black
> foreground quads remain. step8_tests 118 PASS; WASD
> bridge re-verified (46% px change on W).

> **Update 2026-12-13 (WASD bridge movement works; SUBMAP01 terrain rasterizes)**:
> Bridge stage 9 (Linux): character_root is an unported stub
> (no field_60 handler), so PlayerCharacter never gets a script
> thread (m_ScriptData null live) and MoveCtrl/DummyCamCtrl are
> threadless. WASD/arrows now drive the teleported player
> (owning-node SetPos, same split as the stage-7 teleport) and
> translate the follow camera equally. Verified: holding W 4s
> shifts the frame (5,799 px diff, was 0). Terrain: SUBMAP01
> slot loads (BLOCK LOAD (2)), deferred nested fragments apply
> on Instantiate; textured terrain triangles rasterize as
> streaks (camera inside the terrain mesh at the bridge
> placement). Next: scripted intro camera move
> (camera_move_ctrl/CamPos_Plane* markers) + character_root port.
>
> **Update 2026-12-13 (olive = SkyBox; terrain entities absent from tree)**:
> SkyBox-off test build: mission frame goes pure black (sprite
> only), proving the olive fill was the SkyBox night cube and
> terrain geometry still does not rasterize. Census of the live
> 13,008-node tree: only 74 Model nodes (props at origin), zero
> SurroundGeometry/DynamicSurroundGeometry, nearest terrain-ish
> nodes are markers 60-180u from GameCamera; MAINMAP_Map09_Models
> nested fragment applies (HasFragment=1) but creates only
> Folder/TrackPoint/placeholder records -- no Model creates.
> Native Node::Render (@8CB190) and Folder vtable slots are the
> empty base body, so block static meshes must submit via a
> path not yet ported (folder/fragment mesh buffers). Next:
> trace how .map block mesh assets are submitted (Scene/
> AssetManager render lists from InstantiateAssetsToLists).
>
> **Update 2026-12-13 (fog mode corrected; remaining olive fill is not fog)**:
> OGL fog mapping fixed to Dx9 semantics (0=linear; the mode-0
> EXP2 default fogged everything at authored density ~1.0).
> Live dump: FOG_Controller type1 start10 end1400 density1.0
> color(0.467,0.475,0.322); GameCamera active at
> (-514,-93,-2219) diag(-1,-1,1), 55u from
> MM092_EscapeJungle_Teleport; no terrain model within 150u
> (all 271 pivots at origin -- terrain extent is in vertex
> data). Frame identical with fog force-disabled, so the
> solid olive (71,74,40) fill is skybox/terrain texel, not
> fog. Next: distinguish skybox-dominance vs camera-inside-
> terrain (disable SkyBox submit test), then camera intro
> move / player spawn chain.
>
> **Update 2026-12-13 (textures bind: mission frame textured olive)**:
> Cherry-picked onto the converged upstream renderer work
> (`2c17d45`): GetPivotMeshTexture refs fallback (TextureSets
> parse empty; References carry the indices), empty-name ref
> direct-index fallback (word0 table indices), applied-twin
> scan by resource path (duplicate TextureAsset instances per
> path, only the block-instantiated one applied), plain
> quaternion pivot rotation (the (I+R^T)/2 form collapses
> 180-degree pivots to diag(0,0,1)), white diffuse reset for
> diffuse-less FVF layouts. Texture binds 22k ok vs 3k fail
> (was 1.7k/19k); hub and MM092 frames render textured olive
> instead of flat white. Remaining: hard olive fill says
> camera/fog placement still off (solid fog color vs inside-
> terrain vs single-texel UVs indistinguishable at this zoom);
> player movement/camera-follow scripts next.
>
> **Update 2026-12-13 (mission geometry reaches the screen: white
> untextured frame; texture binding is the remaining gap)**:
> Model pivot submission modelled (native RenderIndexedPivot
> @884980 is SecuROM-thunked), SetModelRes arg-load fix, squared
> LOD distance (native @951640 is float->int64, not sqrt), signed
> LOD fade math (native imul), Camera::GetMatrix row-0 restore
> (was singular), GL view = inverse camera world (affine w-column
> restored first), PushMatrix scalar 4x3 (+bounds guard),
> SkyBox matrix-index init, Linux skinned submit, AddProperty
> guard. Scene bridge: quadtrees-allocated flag no longer
> invented in CreateQuadTrees (editor camera was winning
> StoreGameCamera), stage-6 staged-entry snapshot, Loop5 sends
> decoded (@74B261), direct player teleport to
> MM092_EscapeJungle_Teleport + camera placement + fade-out
> completion (Proc_7478E0 finish pass deliberately not fired:
> its trailing triggers reset the scene in bridge context).
> ASan drive clean, step8_tests 118 PASS. Draw census: mesh
> commands execute with valid buffers and correct clip space,
> but model textures resolve null at draw time (white frame);
> texture binding for ModelAsset textures is next. Player
> movement/camera-follow scripts remain the following layer.
>
> **Update 2026-12-13 (ASan-clean drive; 13 corruption fixes)**:
> ASan build (`build_asan/`, `drive_asan.sh`) now plays the full
> intro -> hub -> MM092/Map09 sequence with zero ASan errors and a
> clean teardown (it previously died serially on ~10 heap/stack
> faults). step8_tests 118 PASS. Fixes (one commit each):
> SetResourcePath NUL copy; UpdateGame camera-matrix float indices;
> FrameBuffer/RenderList allocator-matched frees (+static guard);
> Model native 256-byte layout (list-group flag dwords); IntroMain
> Case10 stale-TextBox guard; ListPushBack clone-params sizing;
> database_master_bullet_drop omitted 30 native members (script
> size was 0); ScriptThread flat contiguous stack backing (native
> layout; kills the sideways flat-index reads); ListType::Delete
> plausibility guard; trafficsystem_admin auxBuf missing x word;
> init_cache Handler_713440 cases 0xF/0x11 re-ported to the native
> chain-node polls (@713892/@71392A); GlobalCommand _strdup/free.
> **Remaining:** black frame behind the loading/fade layer; port
> Helper_745DA0/Proc_74A8F0 (@406AB0 already ported) to drop the
> Scene bridge bypass.
>
> **Update 2026-12-12 (FIRST MISSION LOADS: MM092/Map09 blocks read + applied)**:
> `tod_native --engine`: intro -> hub -> mission chain (78D3F0 ->
> 78A540 -> 78A7C0 -> 7886A0/78B410) -> load_ctrl staging ->
> **BLOCK LOAD (1) MAINMAP_Map09_Jungle + (3) MM092_EscapeJungle**;
> `Read asset block file: .../mainmap_map09_jungle.map` and
> `.../mm092_escapejungle.mission` succeed; both fragments
> instantiate (~13k entities); stable 110 s+ in Xvfb, no crash,
> step8_tests 0 failures. Commits `b2a65ec..267c6d2`. What it took:
> Scene bridge stages 6/7 (wake Proc_74BE10; record slots via
> LoadMap(0, MAINMAP_Map09_Jungle)/LoadMap(2, MM092) +
> UpdateLoadedBlocks_Impl, bypassing stub Proc_74A8F0);
> Folder::SetBlockId restored to native @87E6A0 semantics
> (AssetInfo alloc on nonzero block_id) + ctor bitfield zeroing;
> DataType registry erase-this fix + walk guards; new
> StringType::MakeFromString + CopyScriptParameters fallback.
> **Remaining gap:** frame stays mostly black behind the
> loading/fade layer under software GL (one "unsupported render
> command 62"); jungle visuals/gameplay inputs are the next layer.
> Also still stubbed upstream-side: Proc_74A8F0/Helper_745DA0
> (@406AB0 VM callees), Proc_74B760.
>
> **Update 2026-12-12 (first-mission chain mapped; broadcast bridge + Proc_78D0E0 ported)**: 
> Native mission-entry chain traced end-to-end (dbg_tod7/8/9 captures,
> 300 s drives): scene-init broadcasts 0x13A/0x13B/0x161 (5,755 0x13B
> dispatches, args=0, senders inside TriggerGlobalScript; helpers
> @721DE0/@721E40/@721EA0 in IntroMain, twins @745A30/@745A90 in
> load_ctrl) -> State_78CDA0 (0x13B) installs Proc_788520 ->
> Proc_788520 ticks -> Proc_78D0E0 ticks (same thread) ->
> **0x2ED self-send from inside Proc_78D0E0** (@78D2E2/@78D36F,
> args=0, exactly 1 dispatch) -> State_790120 installs Proc_78D3F0 ->
> ticks -> TriggerGlobalScript(0x273) x3 (@78DF54/@78E050/@78E7B0) ->
> load_ctrl blockload. **0x26A/0x208/0x365/0x366 never dispatch**
> (0 in ~160k dispatches): the 0x26A install edge is not on the
> first-mission path at all. Port progress this round: scene-init
> broadcast bridge in Scene::Start (`a2b00ba`, boot-smoke clean),
> Proc_78D0E0 fully ported (`038521c`), State_78D010 ported
> (`23444cc`). Remaining links to MM092, in order: (1) who installs
> Proc_78D0E0 -- tod10/tod11 @48CDF0-filter captures stalled at intro
> (focus race; tod8/9 base works), static candidates are the ported
> installers State_78ED50 (0x363), State_78FE50/State_78FFE0 (0x368)
> and MissionIndexState_208 (0x208, never dispatched) -- likely a VM
> push of State_78EBD0 onto the mission thread stack between the two
> Proc_788520 ticks; (2) Helper_789030 (~0x900B cascade @789038,
> ported-shape callees @62E110/@869E80/@88E430/@86A340) needed by
> State_789D10 (0x2ED@788520) and State_78EAB0 (0x285, installs
> Proc_78B410); (3) Proc_7886A0 (~0x1260B poll cascade, stubbed) and
> Proc_78B410 (stubbed) if the 0x285 path is the installer;
> (4) load_ctrl Proc_74A8F0/Proc_74B760 blocked on @406AB0's
> VM-thunked callees @4063C0/@406A50 (entry itself plaintext,
> 2,630 capture hits with args (ptr,ptr,6,-1) from load_ctrl
> Helper_745DA0 @745E1E and AssetManager @8FFC9C). All remaining
> bodies are plaintext-portable; no new VM-only walls found beyond
> the already-known @406AB0 callees and Helper_78BC50's ret-trampoline
> dispatch idiom. Still **cannot reach first mission** until
> (1)+(2) land; links (broadcast -> 788520 -> 78D0E0 -> 0x2ED ->
> 78D3F0 -> 0x273) are otherwise in the port.
>
> **Update 2026-12-12 (critical-path script ports; 182 TODO lines then)**:
> Owner chose critical-path-only for the script backlog. Ported (each
> own commit, WSL-verified, pushed): Character_ctrl (`adf8b0f`, plus
> CurrentScriptNode fix `9e0c019` -- [0xA3B75C] is CurrentScriptNode,
> not CacheScriptNode; same fix in game_time/IntroInputCtrl),
> master_delivery_control (`865a918`), master_game_time_ctrl
> (`62575f9`), IntroInputCtrl (`e4fba0c`), character_sentry_draw
> (`96fdf80`), HUD_mission thread+0x13C/0x341/0x461 (`add6f8e`; 0x13B
> stub documented), master_control_mouse_input_ctrl (`ffd61b8`;
> State_161's @74D330 helper is a SecuROM thunk, documented), and
> master_control_LOD_ctrl (`f843d16`, recursive Helper_74CA10/
> Helper_74CAD0 walks). step8_tests **118 PASS**. Next critical-path
> targets, decoded but not yet written: HUD_overall_score (thread
> procs @6DE350/@6DE3C0 are park shapes; State_461@6DE6E0 ->
> Helper_6DE430 posits three sprites from Cache params+0x94/+0x98
> with consts 0.5/2.0/10.0 (@9B3BA8) -- first SetPos is
> {CacheP94, CacheP98, 0,0}, second/third need the @6DE4FE tail
> shuffle traced; State_13A@6DF0A0 (init, strings
> OverallScore_TB/Caption TB/Caption TB BG @9C3854/@9C3848/@9C3838,
> journals 3/4, params+0x10=0.5/+0x14=0.75) and helper @6DE700
> (score "%i" format via VM-thunk @485E20 -- snprintf precedent in
> IntroMain Handler_7273E0; GlobalScriptsArray[290] list stride at
> [0xA3BC2C]+0x24; Helper_62E140 disables; TriggerGlobal 0x460 with
> vec {node,0,floats} from params+0x10/+0x14, const @9B3BE8=0.05),
> HUD_health_bar (9 methods/10 locals, threads @6A6780/@6A8790/
> @6A8820), master_control_save_ctrl* (25-28 methods each),
> character_root/player_ai/animation_ctrl.
>
> **Update 2026-12-12 (remaining-TODO sweep: debugger capture + script census;
> 184 TODO lines left)**:
> Every non-script TODO from the 2026-12-11 sweep is now resolved (fixed,
> ported, or evidence-closed each in its own WSL-verified, fork-pushed
> commit `823344b`..`e4fba0c`): SoundSlot dangling-buffer fix, AnimLayer
> vec3 getter, SurroundGeometry transforms, KapowEngineClass background
> `(float)(1/255)==0` bug, SceneSaveLoad field meanings, MockupBox
> CollBoxList, StreamedWAV tag 0x69, InputGameController poll body +
> 16-entry button tables, EnumDisplayModes 85Hz cap correction, CollMat.h,
> AssetLoader.h, RenderLayer.h moves, and NOTE-resolutions for
> AuxQuadTree/MemoryCard/Platform/ScriptDatabase/StreamedSoundBuffers/
> restools/CompiledAssetInfo/DieselPower/MotionAnimSlot enums/RenderList.
> step8_tests 116 → 118 PASS. Remaining non-script TODOs: **6 blocked**
> (AssetManager @876500 PC-dead SecuROM branch; Node collision x2;
> Scene @892B10/@894BF0/@893B30) + stdafx glossary/macro definitions +
> descriptive test comment. Open TODO lines: **184** (was 213 at sweep
> start), of which 174 are in scripts/ headers.
> **Debugger capture (dbg_tod5, TOD_unpacked.exe, 240 s drive)**:
> @8A6000 fired 4,854× writing exactly m_Bounds.a=10000.0f +
> m_UserType bit31-set/bit28-clear (arg always nullptr) → ported as
> AuxQuadTree::_8A6000 (`caaf20f`). @892B10 fired 15,572× with zero
> writes to the instance's first 0x400 bytes (walk effects land on
> child nodes; order/timing still VM-internal). ModelsList: 1,838
> tagged Model* pointers, @884960 called 432× with untagged pointer
> in ecx, array unchanged (effect on model object; body still VM).
> **Script census correction**: the 2026-12-11 "139 VM-only" triage was
> wrong. Recovering every stub registration from the reference image
> (string xref → ctor disasm → AddMethod/AddLocal/field_60 triples):
> **6,026 handler references across 137 scripts are ALL plaintext
> entries, 0 SecuROM thunks** (1,912 methods, 2,065 locals, 137
> field_60; parse log + addresses in the session census.tsv). Ported
> proof cases since: Character_ctrl (`adf8b0f`), master_delivery_control
> (`865a918`), master_game_time_ctrl (`62575f9`), IntroInputCtrl
> (`e4fba0c`) -- 134 stub headers remain, all mechanically portable the
> same way (handler addresses recoverable per script; smallest next:
> master_control_LOD_ctrl -- recursive LOD walk helpers @74CA10/@74CAD0,
> character_sync_ctrl, database_* smalls). Collision subsystem boundary
> also refreshed: contact-record pool/type, QuadTree index, _8B6050
> filter and TransposeBasisMatrix34 are ported; blockers are now
> precisely the @8B62B0 loop's SecuROM callees + @8C67A0 builder callees
> + @8B5E40/@8B5FB0/@8BC6C0/@8BD890/@8BD9C0/@8B3300/@854130/@8C0A80.

> **Update 2026-12-11 (WSL build bring-up; archive/config fixes; TODO sweep)**:
> WSL2 Ubuntu 26.04 (GCC 15) is now the verification environment
> (`wsl -d Ubuntu -u root`, i386 multilib deps). Fixed en route:
> (1) drvfs fstat EOVERFLOW broke every .naz mount and the config
> parser — FileSizeOf lseek fallback (`e9aa013`); (2) GlobalProperty
> OOB guards (`e9aa013`); (3) String 1-byte short-buffer UB —
> `m_ShortStr[4]`, layout-preserving (`7fb2199`) → step8_tests
> 116 PASS / 0 FAIL (was 112/4). Smoke run now mounts all archives,
> loads Database.bin (5994 props, CRC 65C37710), "Game init
> complete!". Fixable-TODO sweep (one commit each, WSL-verified):
> SoundSlot::SetSound implemented + inverted guard fixed +
> LoadSoundResource discarded-return fixed (`3dc5f4a`, verified
> against @89E0E0); Navigator SetPath2 verified correct via
> @91E570, TODO → evidence (`1365037`); QuaternionType getter
> rewritten per @8659E0 (`ea6896a`); SceneSaveLoad tautological
> `>= 0` gate on signed -1 (`0ec58a9`); builtin string ownership
> resolved + _strdup/delete[] mismatch fixed (`9206930`);
> FrameBuffer ctor flags made explicit in both copies
> (`7bb13c3`); Model::SetModelRes _24 flag ported per @888EE3
> (`9228ee4`); restools uninitialized FILE* + exe-dir probe
> (`79e7e55`, not build-verified — Windows-only tool);
> OverdoseVehicle layout drift documented with measured native
> anchors (`0b1543f`). Remaining: 7 SecuROM/VM-blocked engine
> TODOs (collision queries, Scene thunks), 139 VM-only script
> stubs, 28 cosmetic. Not run13-bridge related issues: none open.
>
> **Update 2026-12-11 (run13 capture: named TextBox table + menu-text bridge)**:
> dbg_tod6 (tod5 + name/slot dumps) ran natively on the Win10 host against
> TOD_unpacked.exe (sha256 D0335DF0…) with the C: game tree — 240 s,
> title->menu->MM010, 0x273 path reproduced a third time. Results
> (debug_findings/NEWER_FINDINGS_run13_capture.txt): Node::m_Name =
> [this+0x4C] calibrated live (470/470 textbox-index lines named; the
> +0x28 candidate is a params word). Index semantics resolved: arg1
> ([esp+8]) is the index being set (199/200 vs next-hit pre-value);
> entry-time [this+0xD8] is the pre-call packed flags word; slot =
> [this+0xB4]. 67 static (name,slot,index) rows extracted (270 nodes,
> 194 names; MenuEntry/entry x11 duplicate rows share index 0).
> Menu-text bridge implemented in Scene::Update (fade-0x3FC precedent):
> once-per-node SetTextSlot+SetTextSlotIndex via FindNode, guarded on
> m_ScriptEntity (SetTextSlot derefs before null-check) and GetTextSlot()
> validation; TextBox::GetTextSlot() accessor added. Build-verified in
> WSL (`20de63a`: tod_native + step8_tests build green).
> SetPos names: only 17/3229 resolved — Overdose construction positions
> nodes before names are assigned (m_Name NULL at SetPos time); the
> join via this-pointer recovers the language-screen grid (15 rows).
> HUD positions still open (not SetPos-written during this drive).
> Method 0x208 bounded negative confirmed again (347k dispatches, 0 hits).
> CompiledAssetInfo: 0x745E1E records are 0x18-byte entries (stride 0x28)
> vs 0x280x-byte asset records on the 0x8FFC9C loop; full-record dump
> needed before porting Proc_74A8F0's Loop5 tail (tod7).
>
> **Update 2026-12-11 (title->main-menu handoff diagnosed; fade + walk fixed,
> Sprite::Render ported; texture upload + fragment positions remain)**:
> reproduced: Enter on the title
> loads Overdose.scene, scene instantiates, screen stays black (user captures
> showed a few HUD elements; local Xvfb captures are pure black). Five stacked
> blockers, four fixed and pushed: (1) init_cache start-walk crashes on
> template nodes whose Node-valued slots still hold serialized ids
> (0x10/0x60/0x90/0x102195) -- registered-node guards in character_physic_ctrl,
> camera_basic_ai, bird_movectrl, bird_aictrl, Node::TriggerGlobalScript;
> m_SessionVariables was never allocated and GetSessionVariableTruth had a
> char* signature bug (native @485350 is int* {out,name}). (2)
> Trigger_Root_Menu was an empty stub -- ported ctor @0x7FF830 (31 members,
> 5 methods, handlers @0x7FE2B0/@0x7FE3B0/@0x7FE900, helpers @0x7FE420/
> @0x7FE7E0/@0x7FECB0/@0x7FF5F0); gdb confirms State_0x13A + mirror run.
> (3) master_control_object_fade_ctrl states 0x281/0x283/0x3FD + helpers
> @0x74D590/@0x74D799 were stubs, so init_cache Case16's
> {UberBlackScreen, 0.5, 0.3} fade-out dispatch did nothing; ported
> (FadeStateScan + both helpers) plus animator @0x74E220 (State_74EB30,
> method 0x3FC) driven by a Scene::Update bridge (native sender is
> VM-virtualized). Sprite::m_Opacity was signed char: native zero-extends
> (&0xff @664C57), so full opacity read back as -1/255 and fades computed
> garbage; now unsigned char, fade verified progressing 1.0->0 in traces.
> (4) Scene::Render never called the per-node walk (native @8965A3 calls
> Node::_88C310 per top-level child); added with depth/sibling caps and
> FrameBuffer layer-list cycle guards (double-submit self-loop in layer 23
> spun _41F950 forever). (5) Sprite::Render ported (native entry is
> vtable slot 8 @0x8F6CC0, REA pseudocode retrieved; the @0x8EEF50 billboard
> function first decompiled is a different helper): gates/fb lifecycle/
> layer table @A12E78 {23,24,25,26,28,29}, 2D helper @0x8F4C40 and 3D helper
> @0x8F57F0, plus the missing FrameBuffer quad submits. Also fixed en
> route: Node::SetPos inverted blend test (was a no-op at blend==1),
> VirtualHud never initialized on Linux (ctor CalculateDimensions + Kapow
> fallback + lazy init in Render2D), and a teardown crash cascade
> (Destroy detach-first order, aux-quad live registry, _894810 bounds,
> shared-quad double-free). Verified: HUD sprite quads draw in
> Overdose.scene (untextured, at origin) and teardown is clean.
> REMAINING for a faithful menu (updated 2026-12-11 later):
> (a) DONE -- Linux asset texture upload: TextureAsset::ApplyAssetData
> (THREE) decodes the GfxTexture record + data blob (BC1/2/3 and
> uncompressed formats) into Texture::m_TextureSurfaceBits, lazy
> Texture_OGL upload at draw (TextureObjectFor); CMD_RENDERTEXTUREDQUAD2D_4
> handler added. (b) PARTLY DONE -- TextBox::Render ported (@0x8FE280;
> was inherited Sprite::Render whose NOTEX gate rejected every text box),
> plus FontAsset and TextAsset Linux loaders (record materialisation:
> glyphs, font atlas, string lists, character dictionary tree). Menu
> TextSlot decodes correctly (357 strings, idx81='NEW GAME'=current
> index). STILL BLOCKED: slot assignment -- native VM scriptlets call
> TextBox::SetTextSlot/SetTextSlotParamFromTextSlot/SetTextSlotIndex at
> menu activation; the port does not execute VM bytecode, so
> m_TextSlot/index stay unset and no glyphs draw (exact per-item
> (slot,index) needs a runtime capture with the Win10 harness in
> /home/nived/debug_findings/scripts/dbg_tod3.py, breakpoints on the
> SetTextSlot family at @60FA50 etc., or VM bytecode analysis). HUD
> sprites under Pause_Statistics_HUD still sit at the origin (same
> scriptlet gap). (c) DONE -- the intermittent Start-walk SIGSEGV is
> fixed: root causes were (i) PerformOperation op9 callsites passing
> &value instead of the value itself (pushed stack addresses; for nested
> lists cloned through a stack variable reinterpreted as a vector),
> (ii) raw native-layout list reads ([[word+4]+4]/[word+8]) reinterpreted
> for the port std::vector<char> storage across ~20 script files, and
> (iii) unguarded ParamNode/ParamWord derefs of VM-populated slots
> holding fragment words (0x65 etc.) -- now registered-node/plausibility
> guarded via Node::IsLiveRegisteredNode. prop_root::Local_7A12B0 was
> additionally rewritten to native op10 semantics. Verified: repeated
> 240s runs clean (instantiate x4, ALIVE).
>
> NEXT -- runtime capture plan (steps 1-3, saved 2026-12-11; step 4
> self-contained items are being done first):
> 1. One Win10 capture session with the harness in
>    /home/nived/debug_findings/scripts/dbg_tod3.py (dbg_tod4.py is the
>    later variant). Breakpoint targets:
>    - TextBox::SetTextSlotIndex @0x60FA50, SetTextSlot and
>      SetTextSlotParamFromTextSlot_Impl (native addresses to confirm
>      from TextBox::Register xref): log this-node name, slot node,
>      index for every call during title->Overdose menu display. This
>      is the missing per-item (slot,index) mapping for menu/HUD text.
>    - Script dispatch _48A7E0 filtered to method 0x208: identify the
>      sender that writes params+0x5C (mission index) for the
>      MissionIndexState_208 writers.
>    - Node::SetPos @0x88D6C0 / property setters for
>      Pause_Statistics_HUD children: where HUD sprite positions come
>      from (currently rendered at origin).
>    - CompiledAssetInfo @0x406AB0 entry/exit (load_ctrl
>      Helper_745DA0 path): resolve the VM-frame this binding that
>      blocks Proc_74A8F0/Proc_74B760.
> 2. Port-side bridges (precedent: fade 0x3FC bridge in Scene::Update):
>    apply captured slot assignments at menu activation, HUD
>    positioning, and the 0x208 sender; document each bridge for
>    removal once the real sender is ported. Verify with the Xvfb
>    frame series (menu text visible, HUD in place).
> 3. Drive title -> menu -> mission select -> mm092_escapejungle;
>    fix load-chain crashes in master_control_load_ctrl as they
>    surface (struct push-clones, then the @406AB0-blocked procs).
>
> No-capture investigations done 2026-12-11 (all confirm the capture
> plan above; nothing here was port-fixable):
> - Fragment setters DO run on runtime TextBox instances (same
>   pointers at render): textres_mode=1, font set, use_slot_index=0,
>   view_all=0, textslot_index=0xFFFFFFFF (-1). So slot/index
>   assignment is entirely post-fragment VM scriptlet work.
> - HUD sprites (HealthSprite etc.) never receive pos/orient/parent
>   setters during load; positions are likewise VM-assigned.
>   Node::GetWorldMatrix is faithful (native @4842C0/@892940 ==
>   port local + HasQuadTree recomposition); no composition bug.
> - Linux skinned meshes remain stubbed: SWSkin needs the
>   @4618D0 skin-array extraction (field_44/field_48 are never
>   populated in the port) plus a bone palette plumbed through
>   CMD_SETBONEMATRIX (currently skipped). Do together with the
>   first 3D mission visibility work.
> - 139 stub script registrations are already triaged VM-only
>   ("binary-only function addresses"); no plaintext-portable
>   handlers remain there.
> Also done this session: the four method-0x208 mission-index states
> (writers of params+0x5C) ported via MissionIndexState_208. Verified per
> slice: build + step8_tests PASS, Xvfb runs load both scenes and run
> stably (no start-walk crash).
>

> **Update 2026-12-11 (native Win10 runtime capture confirms the mission
> port)**: a 32-bit Python Win32-DebugAPI harness ran the unpacked EXE natively
> on Windows 10 x64 (loaded base `0x400000`, no ASLR). `0x790E48` hit once:
> method `0x26A` is registered on a `master_mission_ctrl` object with handlers
> `0x788520`/`0x790A20`, exactly matching the ported `State_790A20`; `0xCB86D0`
> fires constantly with `EAX = 0xCB86D0` (SecuROM thunk convention). Both
> `0x273` sites in `Proc_78D3F0` were reached in two independent runs after
> forcing `params+0x64 == 0` and `params+0x3C == 0x46`: each called
> `TriggerGlobalScript` (`0x86A340`) with `arg1 = 0x273`, the same receiver
> (`Cache -> params+0x254 -> params+0x4C`) and a one-dword argument from
> Cache `params+0x460` element 1 / `params+0x464` element 2 (element stride
> `0x58` between them). Gate 8 was skipped naturally when `thread+0x3C` was
> clear. This verifies the ported `L78E0D1`/`L78E125` blocks. The remaining
> link is whoever writes the mission node's `params+0x5C`: the port sets
> `params+0x3C` from `params+0x38 <- params+0x5C`, and the capture had to
> patch `0x3C = 0x46` to reach the sites. The earlier "ImageBase 0xBBA000"
> note in the handoff was a different file (`TOD_unpacked.bak`); the canonical
> unpacked EXE has ImageBase `0x400000`. Findings/scripts/logs are in
> `/home/nived/debug_findings/`. `step8_tests` 116 PASS (comment-only port
> verification note added to `Proc_78D3F0`).
>

> **Update 2026-12-10 (checklist keeps completed items)**: the full checklist is now
> cumulative: open TODOs are re-scanned from source, and resolved ones stay in the
> list as `- [x]` entries stamped with the commit/date that removed the marker.
> The 2026-12-05 baseline (`1f779d1:PROGRESS.md`) supplies the historical entries;
> this snapshot scans source at `1592063`. Open TODOs: **332 in 323 files**, 0 pragma stubs.
>
> **Update 2026-12-10 (combo-list call convention fixed; teardown clean;
> VM-sender census)**: `database_combo_type::State_6422B0` crashed run44
> in `ListType::PerformOperation(3)` (`vector<char>::clear(this=0x0)`):
> native `@6422D6` stores the list handle word (`params+0x24`) on the
> stack and passes its address; repo `ListType` dereferences `p[0]`,
> so callers pass `int* pp[] = {&word}`. The parallel-session port
> copied the word into `key` and passed `&key` as the params buffer,
> making `p[0]` the handle itself (one dereference short).
> Rewritten with the established `int* pp[]` convention for both op3
> (clear) and op9 (push), with a zero-handle guard. Added a
> `step8_tests` regression for the `PerformOperation(3, {&handle})`
> convention (116 PASS). The same one-dereference bug fixed in
> `barrel_respawn_manager`
> (`@496991/@4969B3/@4969D5`) and `character_sentry_ai` (params+0x21C
> on Global[216]); native `@0x496AC4/@0x496B2E` also reveals a
> separate, wider mismatch: case 9's list handle lives at
> `params[elemSize]` (3 for vector, 4 for quaternion), while repo
> `ListType::PerformOperation` reads `p[1]` and all ported callers
> follow that convention, so multi-dword pushes in
> `State_496960` are skipped with a precise census comment pending
> a case-9/all-callers refactor. Teardown confirmed clean: run43
> (240 s) and run45 (300 s, exit status 0) exit within the 15/30 s
> TERM grace, no `malloc_consolidate` abort;
> the earlier "hang after allocator destruction" is resolved.
> Mission-chain sender census (objdump, whole-image immediate scan):
> `push 0x26A` occurs exactly once — the ctor registration at `0x790E48`;
> the `0x365`/`0x366`/`0x367` hits at `0x62EEE6`/`0x62EEF9`/`0x62EF0C`
> are all `AddMethod` registrations (`call 0x48AF10`), not sends. No
> plaintext C++ sender for the mission methods exists in the image:
> sends come from SecuROM-virtualized code (dispatcher `0xCB86D0`),
> so a faithful chain needs either VM emulation/runtime capture or a
> gameplay-driven trigger; porting the "VM tick" is not an option —
> `@48E390` is pure baked `FuncPtr` dispatch. Status: mission-data
> build (`0x13B` → `Helper_78C720`) and waiter install
> (`Proc_789900` → `Proc_788520`) fire at Scene::Start; no `0x26A`/
> `0x365`/`0x366` send is observed, `Proc_790180` never installs,
> MM092 stays unloaded.
>
> **Update 2026-12-10 (load_ctrl State_746880 ported)**: the paired
> state for method 0x354 now appends two `s_blockload` entries to
> params+0xC from Cache params+0x25C's params+0xA0/+0x9C words with
> owned empty teleport-name strings (native @0x746880 objdump: two
> ReleaseMemory + pool-strdup @0x488290 sites, two marker-0 journals
> and two PerformOperation(9) pushes; port uses
> `BlockLoadListPushClone` for the deep string clone, op9 and the
> repo-only op11 fixup). `step8_tests` 116 PASS.
>
> **Update 2026-12-10 (load_ctrl State_7469C0 ported)**: method 0x406
> now sends -51 to Cache254 params+0x3C, stores CurrentScriptNode's
> params pointer there, and stages two blockload entries (arg node's
> owned name via property poll 3 / Cache params+0x460, then an owned
> empty string via poll 2 / params+0x464), gated by
> GetBlockId(pBlock) != 0; native @0x7469C0 objdump. Tail: marker
> 0x25, params+0xA8=1, ClearSleepingAndFrameWait, decrease count.
>
> **Update 2026-12-10 (load_ctrl State_74C100 ported)**: method 0x405
> now resets its local s_blockload string to an owned "", records the
> argument node when it has the Cache params+0x140 property and a
> nonzero GetBlockId, deep-clones the struct over CurrentScriptNode's
> params+0x30 slot (marker 9), and installs Proc_74B760 with
> Global[360]; native @0x74C100 objdump.
>
> **Update 2026-12-10 (load_ctrl Proc_7478E0 ported)**: the 17-state
> final blockload dispatcher @0x7478E0 (jump table @0x747F58) is
> ported: scene slot probes (TriggerScript 0x49/0x4E) feed
> Cache25C params+0xB4/+0xB0, Helper_62E140/62E110 and -48/-9/-27
> sends drive the marked nodes, a common property fade (0x28 := 1.0f,
> 0.2 s sleep) precedes the trailing 0x11F/0x45/0x4A/0x46/0x4B/
> 0x47/0x4C triggers and the params+0x54/local0 clear. All 16
> gates and the two out==0 branch gate-skips preserved.
>
> **Update 2026-12-10 (mission Proc_78D3F0 ported)**: the 33-state
> mission dispatcher (jump table @0x78E824, ~0x14C0 bytes) is fully
> ported: mission-entry score checks through `Helper_78BF60`, entity
> property polls, mission-data field updates, sends to Cache254 /
> Cache params nodes, `TriggerGlobalScript(0x273)` blockload requests
> (entity-list entries from Cache params+0x460/+0x464), the
> params[0x64]/[0x3C] early branches, the pop tail (StackSize -= 4)
> and the sleep tail (state 0x20, SetSleepTime(-1.0f)). Every gate and
> the branches that jump past a gate into a body are reproduced.
> Documented modelling choices: two SecuROM VM boundaries
> (@0x78DCBB, @0x78E3E2) use the plaintext continuation after the jmp
> (master_control 0x72E2E1 precedent; ecx = CacheScriptNode assumed at
> 0x78DCC1 per the identical sibling at 0x78E50C); 0x5145F0 modelled
> as StringCloneSelf_5145F0; raw list scaling noted as element
> index k = 1/2 for the *4/*8 sites.
>
> **Update 2026-12-10 (load_ctrl Proc_748840 ported)**: the largest loader
> proc (~0x20B0 bytes, jump table @0x74A85C, 37 states 0..0x24) is
> ported: load-screen triggers (0x45/0x4A, 0x46/0x4B), the blockload
> walk over params+0xC (deep clone per element, pBlock property/block-id
> branches), the dynamic and static HUD layouts (polled props
> 0x21..0x24 -> setter 0x10E, SetPos, text colour/scale/spacing), text-slot
> application (0x1E/0x1F/0x20 -> SetTextSlotIndex), 62E110 helpers, the
> random-entry shared body with the Helper_745BB0 tail, and all 32
> gates including the four special gates and the pop tail
> (BlockLoadDelete(L1), StackSize -= 6). One undecided item is
> documented: the object behind params[0x30] at @0x749AEE (kept as the
> literal first-word load; BlockIdOf/property gates make a non-node a
> safe no-op).
>
> **Update 2026-12-10 (mission score helper ported)**: `Helper_78BF60`
> (@0x78BF60-0x78C2EC, called from `Proc_78D3F0` state 1) refreshes
> one `s_mission_data` entry at a given index: Current_Score =
> params+0x4C, Highest_Score clamp, Award_achived ladder 2→5/4/3
> from the Cache params+0x450 entity's 0xF/0x13/0x16 polls, then
> L_Combo/Best_Move_string/Best_Move update when params+0x20 is not
> below the listed combo; tail journals markers 7/8 and zeroes
> params+0x28/+0x2C. Exact native marker order (4 / 0xF4) preserved;
> list290 access through the mission op10/op11 helpers. Next link:
> `Proc_78D3F0` (33-state dispatcher, ~0x14C0 bytes) still stubbed.
> `step8_tests` 116 PASS.
>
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
> builder over that index). REA target note (updated 2026-12-13): use
> `TOD-GOG.exe` at the repo root (SHA-256 `84c2d453...6ec30`). It is the
> same 2005 build as the old `TOD_full.exe` dump (`d0335df0...`), which is
> now superseded — see AGENTS.md. VAs are unchanged; SecuROM is stripped,
> so former thunk sites (`0x722810`, `0x876500`, ...) hold their real
> bodies in place instead of `jmp *[0x12Axxxx]` slots, and there is no
> image content above `0xAB8000`.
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
> kept unchanged as the 2026-12-05 baseline until 2026-12-10, when it became a
> cumulative checklist that retains resolved items as ticked entries.

Snapshot: 2026-12-15 · source tree at `37277f7` (fork `NivedV1/TOD_tools`, branch `linux-port`); resolved entries date back to the 2026-12-05 baseline. The `## Full checklist` below is the cumulative baseline — entries it still shows as open but that the **Current status** section above supersedes should be read against that section.

This file inventories every `TODO` marker in the C++ sources so the remaining decompilation/port work can be tracked. It is a snapshot: line numbers drift as files are edited, so re-run the count in [How to update](#how-to-update) before relying on a specific line.

## Current status (2026-12-15)

Verified this session (headless Xvfb + GDB intro-skip, full game data):
menu loads after the three intro movies, New Game loads
`StartMap` -> `MAINMAP_Map09_Jungle` -> `SUBMAP01_Map09_Jungle` ->
`MM092_EscapeJungle`, and the player is visible, animated, and
controllable (WASD run, Shift walk, Ctrl crouch, Space jump,
right-drag camera orbit) with wall/ground/camera collision.
`step8_tests`: **183 checks, 0 failures**. `scripts/p0_census.py`:
29 `character_*.h` files, **0 Decrease-stub bodies** flagged
(caveats below — the census regex misses `Proc_` pop-frame stubs
and `State_` bodies whose parameter is named `t`).

### Fully ported script files (commit-titled "fully", census-clean)

| File | Scope (commit) |
|---|---|
| `character_animation_ctrl.h` | 114 methods (`a47dfc6`) |
| `character_action_ctrl.h` | 87 methods / 114 bodies (`dc2f455`) * |
| `character_weapon_ctrl.h` | 67 methods / 84 bodies (`f9fc748`) * |
| `character_physic_ctrl.h` | 23 methods / 39 bodies (`bbf1abf`) |
| `character_combat_ctrl.h` | 43 methods / 57 bodies (`15d9ec9`) |
| `character_Combat_Move_ctrl.h` | 51 methods / 67 bodies (`d88f509`) |
| `character_Take_A_Hit_Move_ctrl.h` | 37 methods / 53 bodies (`08feda2`) |
| `character_Inside_vehicle_Move_ctrl.h` | 33 methods / 47 bodies (`37160b6`) |
| `character_special_Move_ctrl.h` | 32 methods / 44 bodies (`2db6061`) |
| `character_placeholder.h` | 37 methods (`29efc1e`) |
| `character_sound_ctrl.h` | 34 methods (`1b2c424`) |

\* `VmCall_501050` (SecuROM VM entry `@0x13126A0`) remains a documented
derived no-op stub in both files; behaviour is not statically recoverable.

### Batch-ported, census-clean (no Decrease stubs, no `TODO: unported`)

- `character_sync_ctrl.h`, `character_Misc_Move_ctrl.h`,
  `character_Victim_Move_ctrl.h` (`b5caa5b`)
- `character_deathpose.h`, `character_goodie_ctrl.h`,
  `character_bone_ctrl.h` (`60f4831`)
- `character_navigator.h`, `character_powerup_ctrl.h` (`e011020`)
- `character_trigger_ctrl.h`, `character_action_ctrl_monitor.h`,
  `character_deathpose_placeholder.h` (`8325aef`)
- `character_root.h` — full handler/states ported (`66af8b0`; in-file
  note: "No stubs remain in this file")
- `character_face_ctrl.h` — handlers + local + 3 states (`41a2563`);
  facial slots now bound from `init_cache` (`43f7e7a`)
- `character_sentry_draw.h` — census-clean; Decrease-only states are
  documented verified-faithful natives (`5616800`, `a84c928`)

### Census-clean but audit pending before calling "fully ported"

- [x] `character_Normal_Move_ctrl.h`: audited 2026-12-15 — all 20
  Handler_ bodies checked against native; 14 park-shape bodies
  rewritten faithfully (gate word counts, jump tables, tails), 6
  verified faithful; stale Create() census deleted. Census-clean.
- [x] `character_player_ai.h`: audited 2026-12-15 — all 23 Handler_
  bodies checked against native; 19 rewritten, 4 verified faithful;
  stale census notes replaced with completion notes. Census-clean.
  (Two-stage rotation second-stage factors modelled 0.0 where REA
  loses the native orient load — flagged in-file.)
- [ ] `character_health_bar.h`: census-clean, no "fully" commit title;
  confirm registrations/methods against the binary before promotion.

### Partial character file

- [ ] `character_sentry_ai.h`: **8 explicit stubs remain** the census
  does not flag — `Proc_5D6B70`, `Proc_5D8B80`, `Proc_5D8E20`,
  `Proc_5E6E30` (pop-frame stubs) and `State_5E7BE0`, `State_5E3580`,
  `State_5D6B50`, `State_5D8B50` (Decrease tails). Port from
  `TOD-GOG.exe` and extend `p0_census.py` to catch `Proc_`/`t`-named
  bodies so this cannot hide again.

### Remaining startup log errors (menu segment; lines are doubled by logging)

| Message | Count | Source |
|---|---:|---|
| `Warning: vEntity[N] is grown to size …` | 524 | `AssetManager::AddEntity` — pre-size the entity pools |
| `FindNode: duplicate node name …` | 672 | `Node::FindNode` fast path (`TOD1/Node.cpp:273`); distinct-node duplicates (same-node index repeats already filtered) |
| `ResolveObject() can only be used on dynamic nodes` | 34 in menu segment, 290 across a full New-Game run | `Node::ResolveObjectUsingProbe_Impl` / `ResolveObject` (`TOD1/Node.cpp:2002,2228`) called on nodes without `m_Collision` |
| `TextBox::SetTextSlot() - Failed … not a TextSlot` | 24 | `TOD1/TextBox.cpp:893`; callers pass null/stale slot words |
| `UNFREED ASSET: …` | 46 | teardown refcount leaks (e.g. `/Textures/Black.bmp`, HUD flag textures) |
| `WARNING! Tried to apply free'd fragment 'OverdoseIntro.scene'` | 2 | `FragmentAsset.cpp:159` — intro scene applied after free |

Fixed and no longer present in the menu segment: streamed-sound
`ERROR:` flood (1132 -> 0, `03ac918`), unmapped keystr warnings
(234 -> 0, `12d5714`), `NULL animation` (48 -> 0, `43f7e7a`).

### Next TODO fixes (prioritized)

- [x] **TextSlot assignments**: single caller found — load_ctrl
  `Helper_747FA0` passed `Common[0x2E4]` (a count) instead of
  `Cache[0x2E4]` (the TextSlot node, native @74870F); plus
  `SetTextSlot` no longer logs null slots (native @8FD3B0 silent).
  Menu-segment failures 24 -> 0.
- [ ] **ResolveObject gating**: stop calling the probe resolver on
  non-dynamic nodes (or give those callers a collision list); this is
  the largest remaining per-frame log spam in gameplay.
- [ ] **Duplicate-name lookups**: decide the intended node when the
  fast-find index holds several distinct nodes with one name
  (AnimDict/Animation children are the repeat offenders); consider
  first-child/scope restriction in `Node::FindNode`.
- [x] **HUD_SettingsMenu remainder**: states `0x468`/`0x476`/`0x47A`/
  `0x47B` ported by remote `750304c`/`ca1faf7`; `HUD_mission.h`
  method `0x13B` ported 2026-12-15, wave 1.
- [x] **`character_sentry_ai.h`**: 8 stubs ported by remote `2ab7645`
  (which also extended `p0_census.py` to catch `Proc_`/`t` tails).
- [x] **Audit `character_Normal_Move_ctrl.h` / `character_player_ai.h`**
  stale Create() TODO censuses: handler-by-handler audit done
  2026-12-15 (see audit items above); notes removed.
- [x] **Non-character script backlog**: was 104 files / **991 method
  handlers + 1123 locals**; wave 1 (2026-12-15, subagents) closed 5
  files completely (`HUD_mission.h`, `database_mission_specific.h`,
  `database_mission_objective.h`, `master_control_trigger_ctrl.h`,
  `master_control_delayed_message_ctrl.h`) and made partial progress
  on `master_control_realtime_input_ctrl.h`; wave 2 finished
  `master_control_input_ctrl.h` (16/16),
  `master_control_save_ctrl.h` (26/26) and
  `master_control_realtime_input_ctrl.h` (35/35, wave 3);
  wave 4 closed save XBOX/PS2, time, pedestrian_path and
  streamed_sound_Emitter and select_powerup, and partially
  ported collision_ctrl; waves 5-6 finished collision_ctrl,
  save_PC, cheat, particle_damage, Bleed, Probe_updater, rewind,
  taxi, rumble, on_movable_object, decal and resource_sub —
  the entire `master_control_*` family is complete. Approx.
  **703 handlers + 699 locals remain** across 79 files with
  `TODO: unported` markers, plus the untouched groups: `HUD_*`
  (29 files), other (21), `database_*` (12), `default_*` (10),
  cutscene (5), `Combo_*` (3), destructable (1).
  Next waves: HUD_* group, then default_* and database_*.
  **Closed 2026-12-15 by `cbc1cd3`** (all 70 files ported, 0
  `TODO: unported` markers remain).
- [ ] **Asset lifecycle**: fix the 46 `UNFREED ASSET` refcount leaks
  and the twice-applied freed `OverdoseIntro.scene` fragment.
- [ ] **Entity pool reserves**: raise the pre-sized `m_NodesList`
  capacities (or silence once-per-block) to clear the 524
  `vEntity … grown` warnings during menu/intro load.
- [ ] **Logging hygiene**: every `LogA` line prints twice and object
  created/destroyed chatter exceeds 100k lines per launch; gate
  verbose classes behind an env flag and drop the duplicate sink.
- [x] **Full scripted animation**: AnimLayer command-buffer path
  (`@904B30`/`@902F20`/`@90EA50`) ported by remote `e81f3b2`;
  Linux locomotion fallback remains for the bridge player until
  character_root scripting drives it natively.
- [ ] **Mission progression**: verify objectives, scripted events,
  checkpoints and mission completion through `MM092_EscapeJungle`
  end-to-end (combat/win/lose triggers are still untested).
- [ ] **Rendering residuals**: bind-pose limbs for actors without a
  locomotion palette, remaining transparency/lighting gaps, and
  the `menu_bg_ram` overlay question documented at the end of the
  checklist below.

## Summary

Counts below are **open** TODOs in the current source (recounted 2026-12-15, `linux-port` @ `cbc1cd3` + TODO-zero round); the full checklist additionally retains resolved entries as ticked history.

| Metric | Count |
|---|---|
| `TODO` occurrences (substring count, `.cpp` + `.h`) | 0 |
| Lines containing `TODO` | 0 |
| Files containing `TODO` | 0 |
| `#pragma message(TODO_IMPLEMENTATION)` usages | 0 (macro definitions in `TOD1/stdafx.h`: 0 — removed unused) |
| Standalone `// TODO` comment lines | 0 |
| Resolved entries retained in the full checklist | 852 |
| Open checkboxes in the full checklist | 147 |

**Engine TODOs (recounted 2026-12-15)** — **0 actionable markers** anywhere in `TOD1/` + `tests/` (the `TOD1/stdafx.h` glossary/macro lines and `tests/step8_tests.cpp` header no longer contain the word):

| Location | Status |
|---|---|
| `TOD1/Scene.cpp` `@892B10` realtime walk | **Closed** — ported from `TOD-GOG.exe` (`22ed11a`, `RealtimeFolder::_892B10`) |
| `TOD1/Scene.cpp` `@894BF0` rewind flush | **Closed** — rewind cluster ported (`b60f425`) |
| `TOD1/Scene.cpp` `@893B30` ModelsList tags | **Closed** — ported incl. `@884960` (`b60f425`) |
| `TOD1/Node.cpp` `@8C73C0` collision query / `@8C7C30` ResolveObject | **Closed** — query builder + both resolvers ported (`538d547`, 56 bodies); residual runtime gating is tracked under Next TODO fixes above |
| `TOD1/AssetManager.cpp` region branch | **Closed 2026-12-13** — dead on PC (`@420160` returns 0) |

### By directory (occurrences)

| Directory | Occurrences |
|---|---:|
| `TOD1/` | 125 |
| `tests/` | 1 |

### By extension (occurrences)

| Extension | Occurrences |
|---|---:|
| `.cpp` | 1 |
| `.h` | 125 |
## Full checklist

### `TOD1/AnimLayer.cpp` (3 resolved)

- [x] L757 *(stub, resolved 2026-12-08, `ba8f9f8`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void AnimLayer::GetVelocity_Impl(Vector4f& velocity) const`
- [x] L822 *(stub, resolved 2026-12-08, `ba8f9f8`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void AnimLayer::BlendTo_Impl(AnimSlot* animSlot, const uint32_t event)`
- [x] L869 *(stub, resolved 2026-12-08, `ba8f9f8`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void AnimLayer::CalcAndSetGamePivot_Impl()`

### `TOD1/AnimLayer.h` (1 resolved)

- [x] L217 *(resolved, `1313ebe`)*: `void                        GetGamePivotPos(Vector4f& outPos) const;    //  @901730 //  TODO: the argument could be a vec3f since disassembly is explicit about it.`

### `TOD1/AnimationAsset.cpp` (1 resolved)

- [x] L85 *(stub, resolved 2026-12-08, `b220e49`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void AnimationAsset::GetPivotInformation_Impl(const uint32_t pivotIndex, const uint32_t startFrame, `

### `TOD1/AssetManager.cpp` (13 resolved)

- [x] L183 *(resolved 2026-12-13)*: `// TODO (blocked): unverified -- the native body (@876500) is a` — closed as a **dead branch**, not ported: objdump against `TOD-GOG.exe` shows the body at `@876500` is `sub esp,0x40; push ebx/ebp/esi...` (the old dump had `jmp ds:0x12AF388` there, the same body via its SecuROM slot), and `GfxInternal::GetRegion()` `@420160` is `xor eax,eax; ret` in both images, so `region != 0` never holds on PC and the arm is unreachable by code or by runtime capture.
- [x] L183 *(resolved 2026-12-10, `1640795`)*: `// TODO: check if this is correct.`
- [x] L216 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void AssetManager::GetResourcePath(String& outStr, const char* path) const`
- [x] L226 *(resolved 2026-12-08, `afe25a4`)*: `// TODO: what this does exactly?`
- [x] L590 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Asset* AssetManager::LoadNativeResource(const char* const respath)`
- [x] L630 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void* AssetManager::LoadResourceBlock(FileBuffer* file, int* resbufferptr, unsigned int* resdatasize`
- [x] L711 *(resolved 2026-12-09, `e3b2b73`)*: `//resourceDataBuffer = (char*)MemoryManager::AllocateByType(RENDERLIST, maximumAssetSize);    //  TODO: uncomment, once BestFit allocator is done.`
- [x] L753 *(resolved 2026-12-10, `1640795`)*: `Asset::Instantiate(&compasset, (Asset*)resourcesInfoBuffer);    //  TODO: this needs more reversing so as below calls.`
- [x] L893 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void AssetManager::_878030()`
- [x] L940 *(resolved 2026-12-08, `afe25a4`)*: `//  TODO: another call here, with unknown purpose for now.`
- [x] L951 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `bool AssetManager::LoadOriginalVersion(Asset * asset)`
- [x] L1064 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void AssetManager::_8794B0(const char* const respath)`
- [x] L1516 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void CompiledAssetInfo::_85E160(uint8_t** dataptr, uint8_t** a2, uint32_t flags, uint32_t a4)`

### `TOD1/AssetManager.h` (1 resolved)

- [x] L50 *(resolved, `6ad99e9`)*: `//  TODO: might be not related to asset exactly, possible name 'MultiPartStream'. This supports multiple 'caret' positions.`

### `TOD1/AuxQuadTree.cpp` (14 resolved)

- [x] L33 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `AuxQuadTree::~AuxQuadTree()`
- [x] L81 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void AuxQuadTree::_8A3810(void* ptr)`
- [x] L155 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void AuxQuadTree::SetLodLevel(const Vector4f& pos)`
- [x] L165 *(resolved 2026-12-06, `f2bdc6e`)*: `// TODO: ...`
- [x] L179 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void AuxQuadTree::SetIsUsed(const bool use)`
- [x] L188 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void AuxQuadTree::_8A3320()`
- [x] L193 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `const int AuxQuadTree::GetContactMaterialID(const int a1) const`
- [x] L199 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `const int AuxQuadTree::GetContactSurfacePropFields(const int a1) const`
- [x] L205 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `const int AuxQuadTree::GetContactFlags(const int index) const`
- [x] L211 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Node* AuxQuadTree::GetRealNode(const int index) const`
- [x] L223 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Vector4f* AuxQuadTree::GetPeerContactPoint(const int index) const`
- [x] L229 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Vector4f* AuxQuadTree::GetContactPoint(const int index) const`
- [x] L235 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Vector4f* AuxQuadTree::GetContactNormal(Vector4f& outNormal, const int index) const`
- [x] L241 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int AuxQuadTree::Contacts() const`

### `TOD1/AuxQuadTree.h` (1 resolved)

- [x] L56 *(resolved, `7bff76e`)*: `//  TODO: merge this class into 'QuadTree.h'! This is a mess!`

### `TOD1/BaseAsset.cpp` (1 resolved)

- [x] L163 *(stub, resolved 2026-12-08, `a79a410`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Asset::GetInfoFilePath(String& outstr, const char* inpath, bool a3, bool a4) const`

### `TOD1/BaseAsset.h` (2 resolved)

- [x] L9 *(resolved, `09c6708`)*: `//  TODO: move this somewhere.`
- [x] L10 *(resolved, `09c6708`)*: `//  TODO: make this a template?`

### `TOD1/BestFitAllocator.cpp` (1 resolved)

- [x] L214 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void BestFitAllocator::_478910(const uint32_t blockIndex)`

### `TOD1/BinkWrapper.h` (7 resolved)

- [x] L249 *(stub, resolved 2026-12-08, `ed7c1f9`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `static BINKPTR BinkOpen(HANDLE binkHandle, const int binkOpenFlags)`
- [x] L256 *(stub, resolved 2026-12-08, `ed7c1f9`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `static int32_t BinkGetError()`
- [x] L263 *(stub, resolved 2026-12-08, `ed7c1f9`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `static void BinkClose(BINKPTR binkInterfacePtr)`
- [x] L269 *(stub, resolved 2026-12-08, `ed7c1f9`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `static void BinkDoFrame(BINKPTR binkInterfacePtr)`
- [x] L275 *(stub, resolved 2026-12-08, `ed7c1f9`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `static void BinkCopyToBuffer(`
- [x] L288 *(stub, resolved 2026-12-08, `ed7c1f9`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `static void BinkNextFrame(BINKPTR binkInterfacePtr)`
- [x] L294 *(stub, resolved 2026-12-08, `ed7c1f9`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `static bool BinkWait(BINKPTR binkInterfacePtr)`

### `TOD1/BuiltinType.cpp` (5 resolved)

- [x] L268 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void BuiltinType::QuadTreeQuery(int* arg)`
- [x] L273 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void BuiltinType::AuxQuadTreeQuery(int* arg)`
- [x] L584 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void BuiltinType::DumptableCreateFromFile(int* arg)`
- [x] L784 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int BuiltinType::GetSoundRenderer() const`
- [x] L466 *(resolved, `9206930`)*: `*arg = new char[6]; // TODO: who deletes this?`

### `TOD1/Bullet.cpp` (3 resolved)

- [x] L10 *(stub, resolved 2026-12-06, `9dc2a97`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Bullet::~Bullet()`
- [x] L22 *(stub, resolved 2026-12-06, `9dc2a97`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Bullet::Bullet()`
- [x] L106 *(stub, resolved 2026-12-06, `9dc2a97`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Bullet::Shoot_Impl(const Vector4f& inVec1, const Vector4f& inVec2, EntityType* ignoredNode1, bo`

### `TOD1/Camera.cpp` (2 resolved)

- [x] L159 *(stub, resolved 2026-12-08, `8730ccb`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Camera::Project_Impl(Vector2f& projectedPos, const Vector4f& inpos) const`
- [x] L251 *(stub, resolved 2026-12-08, `8730ccb`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void CameraMatrix::SetupMatrix(const Vector4f& pos, const Orientation& orient, const float fov, cons`

### `TOD1/Character.cpp` (6 resolved)

- [x] L15 *(stub, resolved 2026-12-06, `3975dfe`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Character::Character() : Node(NODE_MASK_POSITION \| NODE_MASK_QUADTREE)`
- [x] L21 *(stub, resolved 2026-12-06, `3975dfe`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Character::~Character()`
- [x] L27 *(stub, resolved 2026-12-06, `3975dfe`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Character::Instantiate()`
- [x] L38 *(stub, resolved 2026-12-06, `3975dfe`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Character::Animate()`
- [x] L662 *(stub, resolved 2026-12-06, `3975dfe`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Character::SetModelResFromModel_Impl(Node* model)`
- [x] L667 *(stub, resolved 2026-12-06, `3975dfe`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Character::ForceAnimationUpdate_Impl(const int)`

### `TOD1/CharacterPlaceholder.h` (1 resolved)

- [x] L187 *(stub, resolved 2026-12-08, `ed7c1f9`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `inline CharacterPlaceHolder() : Node(NODE_MASK_POSITION \| NODE_MASK_QUADTREE)`

### `TOD1/Cloth.cpp` (3 resolved)

- [x] L76 *(stub, resolved 2026-12-08, `74e2cd0`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Cloth::Render()`
- [x] L102 *(stub, resolved 2026-12-08, `74e2cd0`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Cloth::ApplyImpulse_Impl(const Vector4f& v1, const Vector4f& v2, const float force)`
- [x] L179 *(stub, resolved 2026-12-08, `74e2cd0`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Cloth::SetModelRes(const char* modelres)`

### `TOD1/CollisionBox.h` (1 resolved)

- [x] L10 *(stub, resolved 2026-12-08, `ed7c1f9`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `inline CollBoxList()`

### `TOD1/CollisionProbe.cpp` (6 resolved)

- [x] L128 *(stub, resolved 2026-12-06, `44f1e0d`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `const int CollisionProbe::GetCollisionFlags() const`
- [x] L131 *(resolved 2026-12-07, `3b54a80`)*: `//  TODO: type of 'ClosestCollisionVolume' is unknown for now.`
- [x] L170 *(stub, resolved 2026-12-06, `44f1e0d`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void CollisionProbe::Update_Impl(const bool updateForLine, const Vector4f& vec1, const Vector4f& vec`
- [x] L226 *(stub, resolved 2026-12-06, `44f1e0d`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `bool CollisionProbe::IsLineColliding_Impl(const int, const Vector4f& vec1, const Vector4f& vec2)`
- [x] L241 *(stub, resolved 2026-12-06, `44f1e0d`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `bool CollisionProbe::GetClosestNode_Impl(const int, const Vector4f& vec1, const Vector4f& vec2)`
- [x] L355 *(stub, resolved 2026-12-06, `44f1e0d`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void CollisionProbe::Reset_Impl()`

### `TOD1/DataType.cpp` (1 resolved)

- [x] L264 *(resolved 2026-12-06, `89c55ce`)*: `return digitsread; // TODO: check this.`

### `TOD1/DecalManager.cpp` (2 resolved)

- [x] L114 *(stub, resolved 2026-12-08, `aaf52da`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void DecalManager::SetDecal(int* args)`
- [x] L119 *(stub, resolved 2026-12-08, `aaf52da`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void DecalManager::SetDecal_A(int* args)`

### `TOD1/Defragmentator.cpp` (1 resolved)

- [x] L182 *(stub, resolved 2026-12-08, `079ce25`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Defragmentator::DefragmentMemory()`

### `TOD1/DictType.cpp` (12 resolved)

- [x] L19 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int DictType::GetSize(int*, int*)`
- [x] L25 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void* DictType::ReturnNew(void*) const`
- [x] L31 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void DictType::Delete(char*)`
- [x] L36 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void DictType::Clone(int*, int*)`
- [x] L41 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `String& DictType::PrintFormattedValue(String& outstr, void*, int) const`
- [x] L47 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int DictType::MakeFromString(char*, void*) const`
- [x] L53 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int DictType::CopyNoAllocate(char*, char*)`
- [x] L59 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int DictType::CopyAndAllocate(char*, char*)`
- [x] L65 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `bool DictType::NotEqualTo(void*, void*) const`
- [x] L71 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void DictType::ParseOperationString(const char* const operation, int* outopid, DataType** outopresty`
- [x] L76 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void DictType::PerformOperation(int operationId, void* params) const`
- [x] L81 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `char DictType::IsReferenced(int, int)`

### `TOD1/DieselPowerSound.cpp` (1 resolved)

- [x] L27 *(stub, resolved 2026-12-08, `53ec61e`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `DieselPower::DieselPower()`

### `TOD1/DieselPowerSound.h` (1 resolved)

- [x] L59 *(resolved, `79b2f4c`)*: `// TODO: complete these methods. There are 69 of them. Nice.`

### `TOD1/DumpTable.cpp` (1 resolved)

- [x] L120 *(stub, resolved 2026-12-06, `15177df`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void DumpTableDescription::DumpContents(String& outstr, const int a2, const int a3, const int a4, co`

### `TOD1/DynamicSurroundGeometry.cpp` (3 resolved)

- [x] L10 *(stub, resolved 2026-12-08, `079ab0c`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `DynamicSurroundGeometry::DynamicSurroundGeometry() : Node(NODE_MASK_QUADTREE)`
- [x] L16 *(stub, resolved 2026-12-08, `079ab0c`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `DynamicSurroundGeometry::~DynamicSurroundGeometry()`
- [x] L262 *(stub, resolved 2026-12-08, `079ab0c`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void DynamicSurroundGeometry::_8FA270(int32_t* _this)`

### `TOD1/EditorCamera.cpp` (1 resolved)

- [x] L62 *(stub, resolved 2026-12-06, `15177df`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void EditorCamera::Update()`

### `TOD1/File.cpp` (6 resolved)

- [x] L307 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int FileBuffer::_scanf(FileBuffer* _f, const char* _format, ...)`
- [x] L331 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int FileBuffer::_scanf_impl(char* format, int* outArgs)`
- [x] L1512 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void FileBuffer::DeleteAllFilesInFolder(const char* const foldername)`
- [x] L1540 *(resolved 2026-12-06, `a3de9a0`)*: `// ZipArch::SlotInfo[slotId]._f4 = 15; // TODO: reserve space?`
- [x] L1551 *(resolved 2026-12-06, `69fcae6`)*: `unsigned char EndOfCentralDirectoryRecord[20] = {}; // TODO: maybe this can become actual struct from ZIP library.`
- [x] L1798 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int IFile::_scanf_impl(char* format, int* outArgs)`

### `TOD1/Font.cpp` (6 resolved)

- [x] L50 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Font::CreateBakedFont(const GlyphInfo& GlyphsInfo)`
- [x] L114 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Font::GetTextDimensions(Vector4f& outDimensions, const char* const text, const float spriteSize`
- [x] L119 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Font::GetTextDimensions_A(Vector4f& outDimensions, const uint16_t* text, const float scaleX) co`
- [x] L134 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Font::DrawText(FrameBuffer* fb, const uint16_t* text, const Vector2f& a3, const Vector2f& pos, `
- [x] L139 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Font::MakeCharactersMap(GlyphInfo& GlyphsInfo)`
- [x] L176 *(resolved 2026-12-08, `7a2e4f1`)*: `// TODO: ...`

### `TOD1/FontAsset.cpp` (1 resolved)

- [x] L62 *(stub, resolved 2026-12-08, `f340660`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void FontAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtrk)`

### `TOD1/FragmentAsset.cpp` (2 resolved)

- [x] L89 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void FragmentAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtr)`
- [x] L245 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `uint32_t* FragmentAsset::FragmentInfo::FindFirstNode()`

### `TOD1/FrameBuffer.cpp` (2 resolved)

- [x] L56 *(stub, resolved 2026-12-08, `85acff5`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void FrameBuffer::_436BF0()`
- [x] L26 *(resolved, `7bb13c3`)*: `//  TODO: make this right.`

### `TOD1/GeometryEffect.cpp` (2 resolved)

- [x] L65 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GeometryEffect::KillAllEffects_Impl(const Effect* effect)`
- [x] L68 *(resolved 2026-12-06, `2e00f16`)*: `//  TODO: not sure about 'effect' type.`

### `TOD1/GfxInternal.cpp` (3 resolved)

- [x] L148 *(stub, resolved 2026-12-06, `7aa445d`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal::CallSceneCallback()`
- [x] L254 *(stub, resolved 2026-12-06, `7aa445d`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal::ExecuteRenderBuffer(int a1, int a2, int a3)`
- [x] L281 *(stub, resolved 2026-12-06, `7aa445d`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `FrameBuffer* GfxInternal::_41F8F0(FrameBuffer* fb, unsigned int index)`

### `TOD1/GfxInternal.h` (1 resolved)

- [x] L17 *(resolved, `ea14dca`)*: `//  TODO: move this somewhere else.`

### `TOD1/GfxInternal_Dx9.cpp` (17 resolved)

- [x] L868 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal_Dx9::RenderTexturedQuad2D_4(const Texture& texure, const Vector2<float>&, const Vec`
- [x] L873 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal_Dx9::RenderTexturedQuad_3(const Texture*, const Vector3<float>&, const Vector3<floa`
- [x] L959 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal_Dx9::RenderMeshBuffer(const MeshBuffer_Dx9* meshbuffer)`
- [x] L966 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal_Dx9::RenderMeshColorBuffer(const void* meshcolorbuffer)`
- [x] L1008 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal_Dx9::RenderParticle(const Vector3f& pos)`
- [x] L1015 *(resolved 2026-12-08, `ba505bc`)*: `//  TODO: ...`
- [x] L1099 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal_Dx9::DrawVignette(const Texture*, const Vector3<float>&, float, float, float)`
- [x] L1571 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal_Dx9::RenderText(const Vector2<float>&, const Vector2<float>&, const Vector2<float>&`
- [x] L1576 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal_Dx9::RenderText2(const Vector2<float>&, const Vector2<float>&, const Vector2<float>`
- [x] L1605 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal_Dx9::SetBoneMatrix(const unsigned int index, const DirectX::XMMATRIX& mat)`
- [x] L1608 *(resolved 2026-12-06, `2e00f16`)*: `//  TODO: my best guess`
- [x] L1879 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal_Dx9::DrawNoise(const Texture*, const float opacity, const unsigned int blend)`
- [x] L1957 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal_Dx9::DrawLightBleeding(const float clr)`
- [x] L2102 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal_Dx9::ToggleLight(Light_Properties* l, const bool enabled)`
- [x] L2146 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void GfxInternal_Dx9::_44E680(const DirectX::XMMATRIX*, Vector2<float>*, unsigned int*)`
- [x] L2556 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `GfxInternal_Dx9::RenderProperties::RenderProperties(const RenderProperties& rhs)`
- [x] L542 *(resolved, `172e41f`)*: `// TODO: display modes are hardcoded, maybe add option to change it?`

### `TOD1/Globals.h` (1 resolved)

- [x] L4 *(resolved 2026-12-06, `6450b63`)*: `//  TODO: get rid of this stuff!`

### `TOD1/IndexBuffer.cpp` (1 resolved)

- [x] L131 *(stub, resolved 2026-12-08, `a67bb0d`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void IndexBuffer::CreateFromAssetData(void* asset)`

### `TOD1/InputGameController.cpp` (3 resolved)

- [x] L129 *(resolved 2026-12-10, `1640795`)*: `// TODO: these parameters are NOT what they are in exe.`
- [x] L623 *(resolved 2026-12-10, `1640795`)*: `// TODO: poll device buttons and axis rotations and fill in structures.`
- [x] L624 *(resolved, `1cf9d5c`)*: `// TODO (Windows-only): fill m_AxisPosition/m_AxisRotation/`

### `TOD1/KapowEngineClass.cpp` (11 resolved)

- [x] L142 *(stub, resolved 2026-12-06, `15177df`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void KapowEngineClass::Init(LPSTR, int, const char* configFileName, signed int iconResId)`
- [x] L327 *(resolved 2026-12-10, `1640795`)*: `// TODO: we probably want to control how many of save slots are available.`
- [x] L507 *(resolved 2026-12-10, `1640795`)*: `// TODO: what is this?`
- [x] L820 *(stub, resolved 2026-12-06, `15177df`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void KapowEngineClass::CreateProbes()`
- [x] L975 *(stub, resolved 2026-12-06, `15177df`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void ConfigVariables::ParseVariablesFile(FileBuffer* file, bool configvariables)`
- [x] L998 *(resolved 2026-12-10, `1640795`)*: `// TODO: curly brackets are somehow used, haven't figured out how yet...`
- [x] L1123 *(resolved 2026-12-06, `e78c1d6`)*: `// TODO: bounds check.`
- [x] L1140 *(resolved 2026-12-06, `e78c1d6`)*: `// TODO: bounds check.`
- [x] L1157 *(resolved 2026-12-06, `e78c1d6`)*: `// TODO: bounds check.`
- [x] L1174 *(resolved 2026-12-06, `e78c1d6`)*: `// TODO: bounds check.`
- [x] L1191 *(resolved 2026-12-06, `e78c1d6`)*: `// TODO: bounds check.`

### `TOD1/KapowEngineClass.h` (2 resolved)

- [x] L99 *(resolved, `c265644`)*: `Vector4f   m_Background; // TODO: better name?`
- [x] L152 *(resolved, `8d90224`)*: `// TODO: move this to 'CollMat'.`

### `TOD1/LensFlare.cpp` (1 resolved)

- [x] L148 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void LensFlare::Render(FrameBuffer* fb, const Vector2f& leftTop, const Vector2f& bottomRight, const `

### `TOD1/Light.cpp` (9 resolved)

- [x] L109 *(stub, resolved 2026-12-08, `7746d7e`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Light::LightsList::AddLightToList(Light* light)`
- [x] L124 *(resolved 2026-12-08, `7746d7e`)*: `m_StaticLights.clear(); //  TODO: not sure if this will just set 'size' to zero.`
- [x] L125 *(resolved 2026-12-08, `7746d7e`)*: `//  TODO: for all Scene children set some bit value. Don't know what that bit does right now, but seen it being set many times. Could be 'HasLighting' or something.`
- [x] L138 *(resolved 2026-12-08, `7746d7e`)*: `//  TODO: once again, for all Scene children set some bit value.`
- [x] L336 *(stub, resolved 2026-12-08, `7746d7e`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Light::LightsList::LightsList()`
- [x] L342 *(resolved 2026-12-08, `7746d7e`)*: `//  TODO: allocate space for something.`
- [x] L343 *(resolved 2026-12-08, `7746d7e`)*: `m_QuadTreeRef = new int[6];  //  TODO: ctor at 0x882370.`
- [x] L347 *(stub, resolved 2026-12-08, `7746d7e`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Light::LightsList::RemoveLight(Light* light)`
- [x] L369 *(stub, resolved 2026-12-08, `7746d7e`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Light::LightsList::SetRange(const Vector4f& lightPos, const float range) const`

### `TOD1/ListType.cpp` (14 resolved)

- [x] L22 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int ListType::GetSize(int*, int*)`
- [x] L28 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void* ListType::ReturnNew(void*) const`
- [x] L34 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void ListType::Delete(char*)`
- [x] L39 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void ListType::Clone(int*, int*)`
- [x] L44 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `String& ListType::PrintFormattedValue(String& outstr, void*, int) const`
- [x] L50 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int ListType::MakeFromString(char*, void*) const`
- [x] L56 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int ListType::CopyNoAllocate(char*, char*)`
- [x] L62 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int ListType::CopyAndAllocate(char*, char*)`
- [x] L68 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int ListType::AsString(char*, String&, int)`
- [x] L74 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int ListType::stub12(char*, char*, int*)`
- [x] L80 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `bool ListType::NotEqualTo(void*, void*) const`
- [x] L86 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void ListType::ParseOperationString(const char* const operation, int* outopid, DataType** outopresty`
- [x] L91 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void ListType::PerformOperation(int operationId, void* params) const`
- [x] L96 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `char ListType::IsReferenced(int, int)`

### `TOD1/LoadScreenInfo.cpp` (1 resolved)

- [x] L61 *(stub, resolved 2026-12-06, `15177df`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void LoadScreenInfo::Show(Node* topNode)`

### `TOD1/Math.h` (1 resolved)

- [x] L5 *(resolved 2026-12-06, `89c55ce`)*: `//  TODO: don't really know what this function does.`

### `TOD1/MemoryCard.cpp` (1 resolved)

- [x] L194 *(resolved 2026-12-06, `9aedd04`)*: `return true; // TODO: even if file was not found - return true. Bug or intent?`

### `TOD1/MemoryCard.h` (1 resolved)

- [x] L19 *(resolved, `4136148`)*: `// TODO: move this to 'MemoryCards' class.`

### `TOD1/MemoryCards.cpp` (1 resolved)

- [x] L301 *(stub, resolved 2026-12-08, `ce54d09`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `bool MemoryCards::UnPrepareCardForSavegames_Impl(unsigned int memcardind)`

### `TOD1/MeshBuffer.cpp` (4 resolved)

- [x] L3 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `MeshBuffer::MeshBuffer(Mesh* mutablemesh, const int a2)`
- [x] L25 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void MeshBuffer::FillFromMesh(const Mesh& mutablemesh, const int a2)`
- [x] L57 *(resolved 2026-12-06, `2470738`)*: `// TODO: check coords sanity.`
- [x] L93 *(resolved 2026-12-06, `a7bc2a4`)*: `// TODO: fill max coords values here.`

### `TOD1/MeshBuffer_Dx9.cpp` (1 resolved)

- [x] L23 *(stub, resolved 2026-12-08, `a4ed71d`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void MeshBuffer_Dx9::SWSkin()`

### `TOD1/MeshColorAsset.cpp` (2 resolved)

- [x] L5 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `MeshColorAsset::MeshColorAsset() : Asset(false)`
- [x] L11 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `MeshColorAsset::~MeshColorAsset()`

### `TOD1/MockupBox.cpp` (8 resolved)

- [x] L118 *(stub, resolved 2026-12-06, `5eb7ffb`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `MockupBox::~MockupBox()`
- [x] L134 *(stub, resolved 2026-12-06, `5eb7ffb`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void MockupBox::Instantiate()`
- [x] L145 *(stub, resolved 2026-12-06, `5eb7ffb`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void MockupBox::Render()`
- [x] L156 *(resolved 2026-12-08, `05e18ae`)*: `// TODO: actually submit commands to render buffer.`
- [x] L159 *(stub, resolved 2026-12-06, `5eb7ffb`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `char MockupBox::ProcessCollision(int, int)`
- [x] L165 *(stub, resolved 2026-12-06, `5eb7ffb`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `float MockupBox::_8F8650(int, int)`
- [x] L178 *(stub, resolved 2026-12-06, `5eb7ffb`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void MockupBox::nullsub_3(int)`
- [x] L111 *(resolved, `ea13854`)*: `field_80 = new int[5];  //  TODO: turn into struct constructor call once known.`

### `TOD1/Model.cpp` (9 resolved)

- [x] L13 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Model::Model() : Node(NODE_MASK_POSITION \| NODE_MASK_QUADTREE \| NODE_MASK_FRAGMENT)`
- [x] L19 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Model::~Model()`
- [x] L91 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Model::SetModelAsset(Model* model)`
- [x] L252 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `const int Model::GetNumberOfTextureSets() const`
- [x] L364 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Model::SetPivotHideList(int* list)`
- [x] L368 *(resolved 2026-12-06, `1c2a13a`)*: `//m_PivotHideList = list; // TODO: this is a struct, copy c-tor invocation here.`
- [x] L371 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `const int* Model::GetPivotHideList()`
- [x] L404 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Model::GetPivotRelativePos_Impl(Vector4f& outPos, const unsigned int pivotId) const`
- [x] L217 *(resolved, `9228ee4`)*: `//  TODO: flags...`

### `TOD1/ModelAsset.cpp` (6 resolved)

- [x] L70 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void ModelAsset::GetPivotMatrix(DirectX::XMMATRIX& outMat, const int pivotIndex) const`
- [x] L81 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void ModelAsset::CalculateBounds()`
- [x] L225 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void ModelAsset::_856E60()`
- [x] L230 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `ModelAsset::Mesh::Mesh()`
- [x] L236 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `ModelAsset::Mesh::Mesh(const Mesh& rhs)`
- [x] L242 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `ModelAsset::Mesh::~Mesh()`

### `TOD1/MotionAnimSlot.h` (1 resolved)

- [x] L4 *(resolved, `e44cbd6`)*: `//  TODO: figure out meanings for each.`

### `TOD1/MotionLayer.cpp` (3 resolved)

- [x] L97 *(stub, resolved 2026-12-08, `0fc8fb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void MotionLayer::UpdatePivotValues()`
- [x] L102 *(stub, resolved 2026-12-08, `0fc8fb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void MotionLayer::UseAbsoluteEndValues_Impl()`
- [x] L107 *(stub, resolved 2026-12-08, `0fc8fb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void MotionLayer::UseAbsoluteStartValues_Impl()`

### `TOD1/MoviePlayer.cpp` (1 resolved)

- [x] L429 *(stub, resolved 2026-12-06, `15177df`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void MoviePlayer::FrameInfo::ProcessFrame(FrameBuffer* fb)`

### `TOD1/Navigator.cpp` (7 resolved)

- [x] L110 *(stub, resolved 2026-12-08, `faedca1`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Navigator::GetNextTarget(Vector4f& position)`
- [x] L119 *(stub, resolved 2026-12-08, `faedca1`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `const Vector4f& Navigator::CheckObstacle(const Vector4f& position)`
- [x] L205 *(stub, resolved 2026-12-08, `faedca1`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `bool Navigator::ShouldTurn(const Vector4f& position) const`
- [x] L612 *(stub, resolved 2026-12-08, `faedca1`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Navigator::SetWayPointPath_Impl(Node* waypoint, const bool looping, const bool a3, const int fi`
- [x] L638 *(stub, resolved 2026-12-08, `faedca1`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `//  NOTE: this code pretty much doesn't work, since 'FindNearestSignPost' method has no code.`
- [x] L668 *(resolved 2026-12-08, `b93bc5d`)*: `//  TODO: no code is left. Maybe look somewhere for implementation?`
- [x] L480 *(resolved, `1365037`)*: `//  TODO: check this! Not sure about what original code does!`

### `TOD1/Node.cpp` (0 open, 30 resolved)

- [x] L1873 *(resolved 2026-12-14, `538d547`)*: `//  TODO (blocked): the remaining native body (@8C73C0) builds a` — query builder + both resolvers ported (56 bodies)
- [x] L1904 *(resolved 2026-12-14, `538d547`)*: `//  TODO (blocked): same collision-query subsystem as`
- [x] L50 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void NodeMatrix::ApplyMatrixFromQuadTree()`
- [x] L112 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Node* Node::FindNode(const char* nodeName)`
- [x] L147 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Node* Node::FindNodeSlowRecursive(const char* const nodeName)`
- [x] L229 *(resolved 2026-12-06, `e58401e`)*: `//  TODO: THIS IS VERY UGLY! I don't think original code had something like this!`
- [x] L601 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::SetAndUpdateChildrenAuxQuadTree(AuxQuadTree* qdtree)`
- [x] L606 *(resolved 2026-12-07, `8725019`)*: `//  TODO: methods implementation for QuadTree.`
- [x] L997 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::MoveLocal_Impl(const Vector4f& pos)`
- [x] L1128 *(resolved 2026-12-10, `1640795`)*: `//  TODO: find a better way.`
- [x] L1303 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::GetContactRegion(int* args) const`
- [x] L1569 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::SetOrientation(const Orientation& orient)`
- [x] L1660 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::ResolveObjectUsingProbe_Impl(const Node* node, int* a1, CollisionProbe* probe)`
- [x] L1670 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::ResolveObject_Impl(const Node* node, const int a2)`
- [x] L1718 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::_88D230(const int a1)`
- [x] L1723 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::GetAllUniqueIds(std::vector<Utils::UniqueId>& outList) const`
- [x] L1809 *(resolved 2026-12-10, `1640795`)*: `m_Id._3 = 31;   //  TODO: what is this?`
- [x] L1822 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::_88C300()`
- [x] L1881 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Node::Node(unsigned char allocationBitmask)`
- [x] L2021 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::SetOrient(const Orientation& orient)`
- [x] L2052 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::SetParent(const Node* parent)`
- [x] L2116 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::SetPos(const Vector4f& newpos)`
- [x] L2183 *(resolved 2026-12-10, `1640795`)*: `// TODO ...`
- [x] L2234 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::_88E6A0(Node* node)`
- [x] L2286 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::TriggerGlobalScript(int scriptId, void* args)`
- [x] L2294 *(resolved 2026-12-06, `e58401e`)*: `//  TODO: THIS IS VERY UGLY! I don't think original code had something like this!`
- [x] L2306 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Node::_88C310(CameraMatrix* cammat)`
- [x] L2550 *(stub, resolved 2026-12-06, `caf1bb6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Orientation* NodePosition::GetWorldRotation(Orientation* rot)`
- [x] L2556 *(resolved 2026-12-07, `8725019`)*: `//  TODO: convert rotation vector from world matrix to quaternion.`
- [x] L715 *(resolved, `caaf20f`)*: `//  TODO (blocked): @8A6000 (this=m_QuadTree, arg='qdtree' here; the`

### `TOD1/OverdoseVehicle.cpp` (5 resolved)

- [x] L545 *(stub, resolved 2026-12-08, `d229186`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void OverdoseVehicle::UpdateSuspension(const float a1, const Vector4f& a2)`
- [x] L560 *(stub, resolved 2026-12-08, `d229186`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void OverdoseVehicle::CalculateUpVector(Vector4f& outVec)`
- [x] L565 *(stub, resolved 2026-12-08, `d229186`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void OverdoseVehicle::ConvertForth()`
- [x] L570 *(stub, resolved 2026-12-08, `d229186`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void OverdoseVehicle::CheckGroundContact()`
- [x] L575 *(stub, resolved 2026-12-08, `d229186`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void OverdoseVehicle::CheckWheel_Impl(const Vector4f& a1, const Vector4f& a2, const unsigned int whe`

### `TOD1/OverdoseVehicle.h` (1 resolved)

- [x] L170 *(resolved, `2c6b5f0`)*: `//  TODO: uncomment, once vectors's sizes are consistent.`

### `TOD1/ParticleSystem.cpp` (9 resolved)

- [x] L31 *(resolved 2026-12-10, `1640795`)*: `//  TODO: make quaternion from 2 vectors.`
- [x] L54 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void ParticleSystem::SpawnWithEmitter()`
- [x] L284 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)`
- [x] L294 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)`
- [x] L425 *(resolved 2026-12-10, `1640795`)*: `//  TODO: check this!`
- [x] L498 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)`
- [x] L509 *(resolved 2026-12-08, `ecc25fa`)*: `//  m_BirthRateVariation =  //  TODO: encode value from float to char.`
- [x] L525 *(resolved 2026-12-08, `ecc25fa`)*: `//m_TumbleSpeed =   //  TODO: encode value from float to char.`
- [x] L529 *(resolved 2026-12-08, `ecc25fa`)*: `//m_EmitterRadius =     //  TODO: encode value from float to char.`

### `TOD1/PhysSystem.cpp` (4 resolved)

- [x] L70 *(stub, resolved 2026-12-08, `e424c20`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void PhysSystem::AccountWindAndGravity()`
- [x] L75 *(stub, resolved 2026-12-08, `e424c20`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void PhysSystem::AccountForDamping(const float timePassed)`
- [x] L80 *(stub, resolved 2026-12-08, `e424c20`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void PhysSystem::_930D30()`
- [x] L85 *(stub, resolved 2026-12-08, `e424c20`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void PhysSystem::_930FA0()`

### `TOD1/Placeholder.cpp` (1 resolved)

- [x] L116 *(stub, resolved 2026-12-08, `aafdd4a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void PlaceHolder::SetCollisionPivotFromModelRes()`

### `TOD1/Platform.h` (1 resolved)

- [x] L107 *(resolved, `9a14ffa`)*: `// TODO: this stuff is not supposed to be here, but no appropriate namespace exists right now.`

### `TOD1/Progress.cpp` (1 resolved)

- [x] L26 *(stub, resolved 2026-12-08, `9e6be5c`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Progress::UpdateProgress(float time, bool unk)`

### `TOD1/QuaternionType.cpp` (5 resolved)

- [x] L99 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void QuaternionType::CallSetterFunction(const void* data, Node* callerNode, EntitySetterFunction set`
- [x] L294 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void QuaternionType::PerformOperation(int operationId, void* params) const`
- [x] L442 *(resolved 2026-12-08, `c1cc00a`)*: `// TODO: ...`
- [x] L447 *(resolved 2026-12-08, `c1cc00a`)*: `// TODO: ...`
- [x] L94 *(resolved, `ea6896a`)*: `//  TODO: this is ridiculous!`

### `TOD1/RenderList.h` (1 resolved)

- [x] L176 *(resolved, `d854315`)*: `//  TODO: unoptimised variant. In most cases we know how much parameters are being submitted, re-write and take it into account.`

### `TOD1/RigidBody.cpp` (5 resolved)

- [x] L12 *(stub, resolved 2026-12-08, `58ef402`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `RigidBody::RigidBody() : Node(NODE_MASK_EMPTY)`
- [x] L130 *(stub, resolved 2026-12-08, `58ef402`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void RigidBody::SetAngularVelocity(const Vector4f& pseed)`
- [x] L158 *(stub, resolved 2026-12-08, `58ef402`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void RigidBody::TestAndResolveCollision(int* args)`
- [x] L219 *(stub, resolved 2026-12-08, `58ef402`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void RigidBody::SetEllipsoidInertialMatrix_Impl(const Vector4f& pos)`
- [x] L224 *(stub, resolved 2026-12-08, `58ef402`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void RigidBody::SetBoxInertialMatrix_Impl(const Vector4f& pos)`

### `TOD1/Scene.cpp` (0 open, 17 resolved)

- [x] L293 *(resolved, `22ed11a`)*: `//  TODO (blocked): @892B10 is a SecuROM slot thunk. Slot dword` — ported from `TOD-GOG.exe` (`RealtimeFolder::_892B10`)
- [x] L363 *(resolved, `b60f425`)*: `//  TODO (blocked): @894BF0 is a SecuROM slot thunk. Slot dword` — rewind cluster ported
- [x] L378 *(resolved, `b60f425`)*: `//  TODO (blocked): @893B30..@893BB4 is plaintext (sole caller @897B15,` — ModelsList tags ported
- [x] L245 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Scene::Update()`
- [x] L327 *(resolved 2026-12-10, `1640795`)*: `DynamicSurroundGeometry::_8FA270(DynamicSurroundGeometry::_A3E0DC); //  TODO: convert to object method once complete.`
- [x] L356 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Scene::ReleaseQuadTreeAndRenderlist()`
- [x] L471 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Scene::ProfileMemory(const int)`
- [x] L475 *(resolved 2026-12-07, `573a04e`)*: `// TODO: calls profiler method of MemoryManager class.`
- [x] L495 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Scene::_895F50()`
- [x] L601 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Scene::InstantiateAssetsToLists()`
- [x] L747 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Scene::LoadMap(const unsigned int blockind, Node* foldernode)`
- [x] L978 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Scene::UnloadLoadedFolders()`
- [x] L1139 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Scene::Load(const char* sceneName)`
- [x] L1335 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Scene::AllocateRewindBuffer()`
- [x] L1363 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Scene::BuildSceneTree()`
- [x] L1388 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Scene::ResetRewindBuffer(bool)`
- [x] L1393 *(stub, resolved 2026-12-06, `2470738`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Scene::_896BA0()`

### `TOD1/SceneSaveLoad.cpp` (6 resolved)

- [x] L24 *(stub, resolved 2026-12-08, `d7cbd72`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void SceneSaveLoad::_874940()`
- [x] L35 *(stub, resolved 2026-12-08, `d7cbd72`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `bool SceneSaveLoad::LoadSaveSummaryToBuffer(SavePoint* savepoint, SaveInfo* saveinfo)`
- [x] L107 *(resolved 2026-12-08, `d7cbd72`)*: `// TODO: complete this!`
- [x] L120 *(stub, resolved 2026-12-08, `d7cbd72`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `bool SceneSaveLoad::LoadSavePointData(class SavePoint* sp, EntityType* ent, class Node* readFinished`
- [x] L126 *(stub, resolved 2026-12-08, `d7cbd72`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `bool SceneSaveLoad::ResetGame(Node** loadedBlocksArray)`
- [x] L552 *(resolved, `0ec58a9`)*: `//  TODO: not sure if this is correct way.`

### `TOD1/SceneSaveLoad.h` (2 resolved)

- [x] L30 *(resolved, `e1cdcc9`)*: `unsigned int m_BuffersCount; // TODO: or maybe 'BlocksCount' - how many 'blocks' are there. Default is 6, original code only reads 6 of these.`
- [x] L34 *(resolved, `e1cdcc9`)*: `unsigned int m_BuffersOffsets[7]; // TODO: blocks id's or smth, dunno.`

### `TOD1/ScriptDatabase.cpp` (5 resolved)

- [x] L1018 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void LoadScripts()`
- [x] L2571 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `bool Scriptbaked::_48A1B0(Node* a2, const int32_t scriptId, uint8_t* args)`
- [x] L2766 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `bool Scriptbaked::_48A7E0(Node* node, int scriptId, void* args)`
- [x] L2939 *(resolved 2026-12-06, `6c07fd6`)*: `//  TODO: int32_t -> uint32_t!`
- [x] L1675 *(resolved, `aae933e`)*: `//  TODO: probably, these should be moved on top of this source file, only call actual Create functions here.`

### `TOD1/ScriptDatabase.h` (1 resolved)

- [x] L217 *(resolved, `8ab7237`)*: `extern void* GlobalScriptsArray[410]; // @A3B7A4 // TODO: this could be just a global 'scripts space' where mixed objects are contained.`

### `TOD1/ScriptThread.cpp` (1 resolved)

- [x] L366 *(stub, resolved 2026-12-06, `15177df`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void ScriptThread::DumpState(String& outString) const`

### `TOD1/Shadow.cpp` (1 resolved)

- [x] L62 *(stub, resolved 2026-12-08, `d83ea02`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Shadow::Render()`

### `TOD1/SignPost.cpp` (2 resolved)

- [x] L20 *(stub, resolved 2026-12-06, `44f1e0d`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `SignPost::~SignPost()`
- [x] L31 *(stub, resolved 2026-12-06, `44f1e0d`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void SignPost::SetConnections(void* args)`

### `TOD1/SkyBox.cpp` (2 resolved)

- [x] L61 *(stub, resolved 2026-12-08, `452d6cf`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void SkyBox::Render()`
- [x] L75 *(stub, resolved 2026-12-08, `452d6cf`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void SkyBox::CreateStaticMesh() const`

### `TOD1/SoundEmitter.cpp` (2 resolved)

- [x] L271 *(stub, resolved 2026-12-08, `59e3814`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void SoundEmitter::PlaySlot_Impl(SoundSlot* soundslot, const int stopCommand)`
- [x] L276 *(stub, resolved 2026-12-08, `59e3814`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void SoundEmitter::PlayEmitter_Impl(SoundSlot* soundslot, const int stopCommand)`

### `TOD1/SoundFile.cpp` (1 resolved)

- [x] L52 *(stub, resolved 2026-12-08, `dbbde00`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void SoundFile::CopySoundPropertiesFromStreamedWav_1()`

### `TOD1/SoundSlot.cpp` (2 resolved)

- [x] L569 *(stub, resolved 2026-12-08, `3efb5fe`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void SoundSlot::Play_Impl(const Vector4f& pos)`
- [x] L109 *(resolved, `3dc5f4a`)*: `//  TODO: !`

### `TOD1/StackBasedSubAllocator.cpp` (1 resolved)

- [x] L98 *(resolved 2026-12-06, `84b1d1a`)*: `// TODO: maybe this function should have return type?`

### `TOD1/StaticLighting.cpp` (3 resolved)

- [x] L11 *(stub, resolved 2026-12-08, `12ff9d6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `StaticLighting::~StaticLighting()`
- [x] L252 *(stub, resolved 2026-12-08, `12ff9d6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Node* StaticLighting::_8A6EB0()`
- [x] L258 *(stub, resolved 2026-12-08, `12ff9d6`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void StaticLighting::_8A6E10(Node*, Node*)`

### `TOD1/StreamedSoundBuffer.cpp` (8 resolved)

- [x] L19 *(stub, resolved 2026-12-08, `54986d3`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `StreamedSoundBuffer::StreamedSoundBuffer(SoundFile* sndfile, int, int, int, char, char)`
- [x] L25 *(stub, resolved 2026-12-08, `54986d3`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `StreamedSoundBuffer::StreamedSoundBuffer(bool a2, unsigned int totalchunks, int channels, unsigned i`
- [x] L99 *(stub, resolved 2026-12-08, `54986d3`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void StreamedSoundBuffer::_440850(int)`
- [x] L215 *(resolved 2026-12-06, `d3d85b3`)*: `Pan = (uint32_t)(pan * 20.f);   //  TODO: __FYL2X__(pan, lg10(2)) * 20`
- [x] L224 *(resolved 2026-12-06, `d3d85b3`)*: `Pan = (uint32_t)(pan * 20.f);   //  TODO: __FYL2X__(pan, lg10(2)) * 20`
- [x] L304 *(stub, resolved 2026-12-08, `54986d3`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void StreamedSoundBuffer::_443990(int, int*)`
- [x] L309 *(stub, resolved 2026-12-08, `54986d3`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Vector4f* StreamedSoundBuffer::_4439E0(Vector4f*, int)`
- [x] L653 *(stub, resolved 2026-12-08, `54986d3`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `StreamBuffer::~StreamBuffer()`

### `TOD1/StreamedSoundBuffers.cpp` (8 resolved)

- [x] L107 *(stub, resolved 2026-12-06, `ab2d672`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `StreamedSoundBuffers::StreamedSoundBuffers(char channels, int sampleRate)`
- [x] L269 *(stub, resolved 2026-12-06, `ab2d672`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void StreamedSoundBuffers::InitDieselPower()`
- [x] L320 *(stub, resolved 2026-12-06, `ab2d672`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `HRESULT StreamedSoundBuffers::CreateSoundBuffer(DSBUFFERDESC* bufferDesc)`
- [x] L459 *(stub, resolved 2026-12-06, `ab2d672`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void StreamedSoundBuffers::SetListener3DPos(const Vector4f& pos)`
- [x] L486 *(stub, resolved 2026-12-06, `ab2d672`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void StreamedSoundBuffers::SetListener3DOrientation(const Orientation& orient)`
- [x] L489 *(resolved 2026-12-08, `b94c6ad`)*: `// TODO: hell no, too many calculations here. Will do later...`
- [x] L501 *(stub, resolved 2026-12-06, `ab2d672`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void StreamedSoundBuffers::UpdateSoundBuffers()`
- [x] L504 *(resolved 2026-12-08, `b94c6ad`)*: `// TODO: SoundBuffer class is not fully researched yet, so no implementation for now...`

### `TOD1/StreamedSoundBuffers.h` (1 resolved)

- [x] L36 *(resolved, `75ac079`)*: `// TODO: redo this class.`

### `TOD1/StreamedWAV.cpp` (2 resolved)

- [x] L219 *(stub, resolved 2026-12-08, `9af6a6f`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int StreamedWAV::ReadNextPiece(const bool flushbuffers)`
- [x] L348 *(resolved, `7f685b3`)*: `// TODO: what is this tag?`

### `TOD1/Surface.cpp` (5 resolved)

- [x] L92 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Surface::ConvertColorsToPS2()`
- [x] L103 *(resolved 2026-12-08, `47a406e`)*: `// TODO: go through 'ColorPallette' and convert colors.`
- [x] L111 *(resolved 2026-12-08, `47a406e`)*: `// TODO: go through 'Canvas' and convert colors.`
- [x] L121 *(stub, resolved 2026-12-06, `2e00f16`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void Surface::ScaleImage(const unsigned int width, const unsigned int height)`
- [x] L135 *(resolved 2026-12-06, `2e00f16`)*: `// TODO: actually do the conversion here.`

### `TOD1/SurroundGeometry.cpp` (3 resolved)

- [x] L12 *(stub, resolved 2026-12-08, `8c38202`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `SurroundGeometry::SurroundGeometry() : Node(NODE_MASK_QUADTREE)`
- [x] L23 *(stub, resolved 2026-12-08, `8c38202`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void SurroundGeometry::Instantiate()`
- [x] L29 *(stub, resolved 2026-12-08, `8c38202`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void SurroundGeometry::Render()`

### `TOD1/SurroundGeometry.h` (1 resolved)

- [x] L22 *(resolved, `02830fa`)*: `int field_64[320];  //  TODO: this is a struct of something, size is 32 bytes.`

### `TOD1/SystemSubAllocator.cpp` (1 resolved)

- [x] L142 *(resolved 2026-12-06, `84b1d1a`)*: `// TODO: original code doesn't put anything to EAX. Is return type correct?`

### `TOD1/TextBox.cpp` (2 resolved)

- [x] L319 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void TextBox::ParseFormattedText(const unsigned short* text, unsigned short* outText, const size_t m`
- [x] L657 *(stub, resolved 2026-12-06, `1c2a13a`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void TextBox::SetTextSlotIndexList(int* args)`

### `TOD1/TextureAsset.cpp` (2 resolved)

- [x] L69 *(stub, resolved 2026-12-08, `b76fd7f`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void TextureAsset::stub5(int)`
- [x] L90 *(stub, resolved 2026-12-08, `b76fd7f`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `void TextureAsset::ApplyAssetData(CompiledAssetInfo* assetdata)`

### `TOD1/Track.cpp` (2 resolved)

- [x] L137 *(stub, resolved 2026-12-08, `ee4da47`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `const float Track::UpdateTracking_Internal(TrackingData* outData, const float timeScale)`
- [x] L168 *(stub, resolved 2026-12-08, `ee4da47`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `Node* Track::GetNextFrameNode_Impl(Node* trackpoint, const int, const bool) const`

### `TOD1/TrackPoint.cpp` (1 resolved)

- [x] L22 *(stub, resolved 2026-12-09, `6fd5f62`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `char TrackPoint::ProcessCollision(int, int)`

### `TOD1/TransactionBuffer.cpp` (1 resolved)

- [x] L37 *(stub, resolved 2026-12-08, `631fa9b`)*: `#pragma message(TODO_IMPLEMENTATION)` — was `int TransactionBuffer::DeleteChangesInBlocks(const int index, const int oldSize, const int blockMask`

### `TOD1/scripts/AA_chain_gun.h` (1 open, 1 resolved)

- [ ] L54: `//	TODO: unported 11 method handler(s) and 13 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to AA_chain_gun.`

### `TOD1/scripts/AA_chain_gun_AICtrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to AA_chain_gun_AICtrl.`
- [x] L10 *(resolved, `1bd5b94`)*: `//	TODO: unported 2 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/AI_track.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to AI_track.`

### `TOD1/scripts/AI_track_point.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to AI_track_point.`
- [x] L17 *(resolved, `38b66a6`)*: `//	TODO: unported 2 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/AirVentRoot.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to AirVentRoot.`

### `TOD1/scripts/AirVent_AICtrl.h` (1 open, 1 resolved)

- [ ] L20: `//	TODO: unported 6 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to AirVent_AICtrl.`

### `TOD1/scripts/Bullet_Manager.h` (1 open, 1 resolved)

- [ ] L21: `//	TODO: unported 5 method handler(s) and 12 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Bullet_Manager.`

### `TOD1/scripts/Character_ctrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Character_ctrl.`
- [x] L13 *(resolved, `adf8b0f`)*: `//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/ClothTextureAnimate.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to ClothTextureAnimate.`

### `TOD1/scripts/CollisionWarning.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to CollisionWarning.`
- [x] L9 *(resolved, `6a968c2`)*: `//	TODO: unported 4 method handler(s) and 22 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Combo_Ctrl.h` (1 open, 1 resolved)

- [ ] L63: `//	TODO: unported 20 method handler(s) and 15 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Combo_Ctrl.`

### `TOD1/scripts/Combo_Input_Ctrl.h` (1 open, 1 resolved)

- [ ] L10: `//	TODO: unported 14 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Combo_Input_Ctrl.`

### `TOD1/scripts/Combo_Score_Field.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Combo_Score_Field.`

### `TOD1/scripts/Combo_Score_Field_Ctrl.h` (1 open, 1 resolved)

- [ ] L14: `//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Combo_Score_Field_Ctrl.`

### `TOD1/scripts/Controller_input.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Controller_input.`
- [x] L8 *(resolved, `6bd2463`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Conveyor_root.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Conveyor_root.`
- [x] L31 *(resolved, `6a968c2`)*: `//	TODO: unported 3 method handler(s) and 10 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Database_Particle_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Particle_ID.`

### `TOD1/scripts/Database_Sound_Bullet_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Sound_Bullet_ID.`

### `TOD1/scripts/Database_Sound_CharacterMovement_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Sound_CharacterMovement_ID.`

### `TOD1/scripts/Database_Sound_Combo_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Sound_Combo_ID.`

### `TOD1/scripts/Database_Sound_DestObj_Specific_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Sound_DestObj_Specific_ID.`

### `TOD1/scripts/Database_Sound_Goodie_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Sound_Goodie_ID.`

### `TOD1/scripts/Database_Sound_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Sound_ID.`

### `TOD1/scripts/Database_Sound_Misc_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Sound_Misc_ID.`

### `TOD1/scripts/Database_Sound_Mission_Taunt_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Sound_Mission_Taunt_ID.`

### `TOD1/scripts/Database_Sound_SubMission_Taunt_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Sound_SubMission_Taunt_ID.`

### `TOD1/scripts/Database_Sound_Unique_Combo_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Sound_Unique_Combo_ID.`

### `TOD1/scripts/Database_Sound_Vehicle_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Sound_Vehicle_ID.`

### `TOD1/scripts/Database_Sound_Vehicle_Specific_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Sound_Vehicle_Specific_ID.`

### `TOD1/scripts/Database_Sound_Weapon_Specific_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Database_Sound_Weapon_Specific_ID.`

### `TOD1/scripts/Default_Shutter.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Default_Shutter.`
- [x] L12 *(resolved, `4a4f9bd`)*: `//	TODO: unported 2 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Demo_Node.h` (1 open, 1 resolved)

- [ ] L43: `//	TODO: unported 7 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Demo_Node.`

### `TOD1/scripts/Destroyable_Object.h` (1 open, 1 resolved)

- [ ] L86: `//	TODO: unported 19 method handler(s) and 19 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Destroyable_Object.`

### `TOD1/scripts/Destroyable_Object_Healthbar_Ctrl.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Destroyable_Object_Healthbar_Ctrl.`

### `TOD1/scripts/Destroyable_Object_Move_Ctrl.h` (1 open, 1 resolved)

- [ ] L27: `//	TODO: unported 7 method handler(s) and 35 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Destroyable_Object_Move_Ctrl.`

### `TOD1/scripts/Destroyable_Object_Sensor.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Destroyable_Object_Sensor.`

### `TOD1/scripts/Destroyable_Objects_AI_Ctrl.h` (1 open, 1 resolved)

- [ ] L18: `//	TODO: unported 10 method handler(s) and 18 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Destroyable_Objects_AI_Ctrl.`

### `TOD1/scripts/Destroyable_Objects_Sound_Ctrl.h` (1 open, 1 resolved)

- [ ] L17: `//	TODO: unported 8 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Destroyable_Objects_Sound_Ctrl.`

### `TOD1/scripts/DoorRoot.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to DoorRoot.`
- [x] L26 *(resolved, `0975165`)*: `//	TODO: unported 3 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Door_AICtrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Door_AICtrl.`
- [x] L18 *(resolved, `17b9d46`)*: `//	TODO: unported 4 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/FOG_Controller.h` (1 open, 1 resolved)

- [ ] L23: `//	TODO: unported 4 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to FOG_Controller.`

### `TOD1/scripts/Fake_Elevator_Root.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Fake_Elevator_Root.`
- [x] L13 *(resolved, `d3c29be`)*: `//	TODO: unported 2 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/GFX_controller.h` (1 open, 1 resolved)

- [ ] L59: `//	TODO: unported 21 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to GFX_controller.`

### `TOD1/scripts/GateRoot.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to GateRoot.`

### `TOD1/scripts/Gate_AICtrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Gate_AICtrl.`
- [x] L21 *(resolved, `e7bb740`)*: `//	TODO: unported 4 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/Goodie_Default.h` (1 open, 1 resolved)

- [ ] L28: `//	TODO: unported 6 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Goodie_Default.`

### `TOD1/scripts/Gotopath_point.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Gotopath_point.`

### `TOD1/scripts/HUD_DPad_selector_ctrl.h` (1 open, 1 resolved)

- [ ] L18: `//	TODO: unported 5 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_DPad_selector_ctrl.`

### `TOD1/scripts/HUD_Pause_Statistics.h` (1 open, 1 resolved)

- [ ] L37: `//	TODO: unported 4 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_Pause_Statistics.`

### `TOD1/scripts/HUD_SettingsMenu.h` (1 open, 1 resolved)

- [ ] L87: `//	TODO: unported 24 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_SettingsMenu.`

### `TOD1/scripts/HUD_SimpleCountdown.h` (1 open, 1 resolved)

- [ ] L13: `//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_SimpleCountdown.`

### `TOD1/scripts/HUD_ammo_bar.h` (1 open, 1 resolved)

- [ ] L46: `//	TODO: unported 17 method handler(s) and 12 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_ammo_bar.`

### `TOD1/scripts/HUD_bracket_ctrl.h` (1 open, 1 resolved)

- [ ] L16: `//	TODO: unported 9 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_bracket_ctrl.`

### `TOD1/scripts/HUD_bracket_sub_ctrl.h` (1 open, 1 resolved)

- [ ] L15: `//	TODO: unported 3 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_bracket_sub_ctrl.`

### `TOD1/scripts/HUD_combo_meter.h` (1 open, 1 resolved)

- [ ] L27: `//	TODO: unported 16 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_combo_meter.`

### `TOD1/scripts/HUD_combo_reaction_sign.h` (1 open, 1 resolved)

- [ ] L13: `//	TODO: unported 8 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_combo_reaction_sign.`

### `TOD1/scripts/HUD_combo_root.h` (1 open, 1 resolved)

- [ ] L23: `//	TODO: unported 19 method handler(s) and 16 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_combo_root.`

### `TOD1/scripts/HUD_combo_total_score_bar.h` (1 open, 1 resolved)

- [ ] L20: `//	TODO: unported 14 method handler(s) and 15 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_combo_total_score_bar.`

### `TOD1/scripts/HUD_countdown.h` (1 open, 1 resolved)

- [ ] L9: `//	TODO: unported 6 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_countdown.`

### `TOD1/scripts/HUD_debug.h` (1 open, 1 resolved)

- [ ] L14: `//	TODO: unported 5 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_debug.`

### `TOD1/scripts/HUD_fade.h` (1 open, 1 resolved)

- [ ] L13: `//	TODO: unported 8 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_fade.`

### `TOD1/scripts/HUD_health_bar.h` (1 open, 1 resolved)

- [ ] L27: `//	TODO: unported 9 method handler(s) and 10 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_health_bar.`

### `TOD1/scripts/HUD_health_effects_bar.h` (1 open, 1 resolved)

- [ ] L16: `//	TODO: unported 7 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_health_effects_bar.`

### `TOD1/scripts/HUD_health_trigger_watch.h` (1 open, 1 resolved)

- [ ] L20: `//	TODO: unported 10 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_health_trigger_watch.`

### `TOD1/scripts/HUD_intermission.h` (1 open, 1 resolved)

- [ ] L256: `//	TODO: unported 32 method handler(s) and 31 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_intermission.`

### `TOD1/scripts/HUD_menues.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_menues.`

### `TOD1/scripts/HUD_mission.h` (2 open, 2 resolved)

- [ ] L199: `//  TODO: unported 1 method handler (0x13B, native state`
- [ ] L222: `//  see TODO above), 0x13C state 0x6D86D0, 0x341 state`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_mission.`
- [x] L11 *(resolved, `add6f8e`)*: `//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_objective.h` (1 open, 1 resolved)

- [ ] L21: `//	TODO: unported 7 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_objective.`

### `TOD1/scripts/HUD_on_foot_root.h` (1 open, 1 resolved)

- [ ] L38: `//	TODO: unported 15 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_on_foot_root.`

### `TOD1/scripts/HUD_overall_score.h` (1 open, 1 resolved)

- [ ] L13: `//	TODO: unported 3 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_overall_score.`

### `TOD1/scripts/HUD_pickup_effect.h` (1 open, 1 resolved)

- [ ] L20: `//	TODO: unported 4 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_pickup_effect.`

### `TOD1/scripts/HUD_power_up.h` (1 open, 1 resolved)

- [ ] L38: `//	TODO: unported 11 method handler(s) and 11 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_power_up.`

### `TOD1/scripts/HUD_power_up_effects_ctrl.h` (1 open, 1 resolved)

- [ ] L11: `//	TODO: unported 7 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_power_up_effects_ctrl.`

### `TOD1/scripts/HUD_power_up_rewind_icon_ctrl.h` (1 open, 1 resolved)

- [ ] L13: `//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_power_up_rewind_icon_ctrl.`

### `TOD1/scripts/HUD_radar.h` (1 open, 1 resolved)

- [ ] L35: `//	TODO: unported 10 method handler(s) and 24 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_radar.`

### `TOD1/scripts/HUD_reward_message.h` (1 open, 1 resolved)

- [ ] L18: `//	TODO: unported 10 method handler(s) and 23 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_reward_message.`

### `TOD1/scripts/HUD_reward_power_up.h` (1 open, 1 resolved)

- [ ] L12: `//	TODO: unported 8 method handler(s) and 19 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_reward_power_up.`

### `TOD1/scripts/HUD_root.h` (1 open, 1 resolved)

- [ ] L27: `//	TODO: unported 10 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_root.`

### `TOD1/scripts/HUD_skill_counter.h` (1 open, 1 resolved)

- [ ] L14: `//	TODO: unported 6 method handler(s) and 10 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_skill_counter.`

### `TOD1/scripts/HUD_text_bouncer.h` (1 open, 1 resolved)

- [ ] L10: `//	TODO: unported 5 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_text_bouncer.`

### `TOD1/scripts/HUD_text_enlarger.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_text_enlarger.`
- [x] L8 *(resolved, `1b3eec5`)*: `//	TODO: unported 3 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/HUD_tutorial.h` (1 open, 1 resolved)

- [ ] L37: `//	TODO: unported 21 method handler(s) and 11 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to HUD_tutorial.`

### `TOD1/scripts/Hydrant_Root.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Hydrant_Root.`

### `TOD1/scripts/IntroCommon.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to IntroCommon.`

### `TOD1/scripts/IntroInputCtrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to IntroInputCtrl.`
- [x] L19 *(resolved, `e4fba0c`)*: `//	TODO: unported 1 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/IntroMain.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to IntroMain.`

### `TOD1/scripts/IntroStringDB.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to IntroStringDB.`

### `TOD1/scripts/Introcutscene_ctrl.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Introcutscene_ctrl.`

### `TOD1/scripts/Ladder_Root.h` (1 open, 1 resolved)

- [ ] L12: `//	TODO: unported 1 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Ladder_Root.`

### `TOD1/scripts/Lever_Root.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Lever_Root.`

### `TOD1/scripts/LightFlashPlaceholder.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to LightFlashPlaceholder.`
- [x] L12 *(resolved, `9119563`)*: `//	TODO: unported 2 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/LoopSoundPlaceholder.h` (1 open, 1 resolved)

- [ ] L14: `//	TODO: unported 13 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to LoopSoundPlaceholder.`

### `TOD1/scripts/Magnet.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Magnet.`

### `TOD1/scripts/MarcoDist.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to MarcoDist.`

### `TOD1/scripts/Master_DelType.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Master_DelType.`

### `TOD1/scripts/Material_interaction.h` (1 open, 1 resolved)

- [ ] L9: `//	TODO: unported 3 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Material_interaction.`

### `TOD1/scripts/MemoryCard.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to MemoryCard.`
- [x] L8 *(resolved, `cb918b7`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/MemorySummary.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to MemorySummary.`

### `TOD1/scripts/Model_Animator.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to Model_Animator.`

### `TOD1/scripts/Neighborhood.h` (1 resolved)

- [x] L8 *(resolved, `6a968c2`)*: `//	TODO: add members and methods to Neighborhood.`

### `TOD1/scripts/Particle_on_Hit.h` (1 resolved)

- [x] L8 *(resolved, `7b2f3fd`)*: `//	TODO: add members and methods to Particle_on_Hit.`

### `TOD1/scripts/Pathtype.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `6c04626`)*: `//	TODO: add members and methods to Pathtype.`

### `TOD1/scripts/Pedestriansystem.h` (1 resolved)

- [x] L8 *(resolved, `6a968c2`)*: `//	TODO: add members and methods to Pedestriansystem.`

### `TOD1/scripts/Rotater.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `6c04626`)*: `//	TODO: add members and methods to Rotater.`

### `TOD1/scripts/SessionLog.h` (1 resolved)

- [x] L8 *(resolved, `1b3eec5`)*: `//	TODO: add members and methods to SessionLog.`

### `TOD1/scripts/Soundtrigger.h` (1 resolved)

- [x] L8 *(resolved, `0467f82`)*: `//	TODO: add members and methods to Soundtrigger.`

### `TOD1/scripts/Soundtrigger_advanced.h` (1 resolved)

- [x] L8 *(resolved, `0467f82`)*: `//	TODO: add members and methods to Soundtrigger_advanced.`

### `TOD1/scripts/SpriteFader.h` (1 resolved)

- [x] L8 *(resolved, `0467f82`)*: `//	TODO: add members and methods to SpriteFader.`

### `TOD1/scripts/Subtitle.h` (1 resolved)

- [x] L8 *(resolved, `0467f82`)*: `//	TODO: add members and methods to Subtitle.`

### `TOD1/scripts/Take_a_hit_forwarder.h` (1 resolved)

- [x] L8 *(resolved, `da5917f`)*: `//	TODO: add members and methods to Take_a_hit_forwarder.`

### `TOD1/scripts/TargetVisibilityCtrl.h` (1 resolved)

- [x] L8 *(resolved, `a8aaa3b`)*: `//	TODO: add members and methods to TargetVisibilityCtrl.`

### `TOD1/scripts/Tracking_Ctrl.h` (1 resolved)

- [x] L8 *(resolved, `1b3eec5`)*: `//	TODO: add members and methods to Tracking_Ctrl.`

### `TOD1/scripts/TraficLight_Blocker.h` (1 resolved)

- [x] L8 *(resolved, `61e9b09`)*: `//	TODO: add members and methods to TraficLight_Blocker.`

### `TOD1/scripts/TraficLight_ctrl.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `6c04626`)*: `//	TODO: add members and methods to TraficLight_ctrl.`

### `TOD1/scripts/Trig_disabler.h` (1 resolved)

- [x] L8 *(resolved, `61e9b09`)*: `//	TODO: add members and methods to Trig_disabler.`

### `TOD1/scripts/Triger_Root_Mission.h` (1 resolved)

- [x] L8 *(resolved 2026-12-09, `12f8ac3`)*: `//	TODO: add members and methods to Triger_Root_Mission.`

### `TOD1/scripts/Trigger_Activate_Area_Damage.h` (1 resolved)

- [x] L8 *(resolved, `61e9b09`)*: `//	TODO: add members and methods to Trigger_Activate_Area_Damage.`

### `TOD1/scripts/Trigger_Activate_Camera.h` (1 resolved)

- [x] L8 *(resolved, `da5917f`)*: `//	TODO: add members and methods to Trigger_Activate_Camera.`

### `TOD1/scripts/Trigger_Activate_Color.h` (1 resolved)

- [x] L8 *(resolved, `50ae0bf`)*: `//	TODO: add members and methods to Trigger_Activate_Color.`

### `TOD1/scripts/Trigger_Activate_Combo.h` (1 resolved)

- [x] L8 *(resolved, `50ae0bf`)*: `//	TODO: add members and methods to Trigger_Activate_Combo.`

### `TOD1/scripts/Trigger_Activate_Countdown.h` (1 resolved)

- [x] L8 *(resolved, `50ae0bf`)*: `//	TODO: add members and methods to Trigger_Activate_Countdown.`

### `TOD1/scripts/Trigger_Activate_Cutscene.h` (1 resolved)

- [x] L8 *(resolved, `50ae0bf`)*: `//	TODO: add members and methods to Trigger_Activate_Cutscene.`

### `TOD1/scripts/Trigger_Activate_Door.h` (1 resolved)

- [x] L8 *(resolved, `50ae0bf`)*: `//	TODO: add members and methods to Trigger_Activate_Door.`

### `TOD1/scripts/Trigger_Activate_Dummy.h` (1 resolved)

- [x] L8 *(resolved, `0d04312`)*: `//	TODO: add members and methods to Trigger_Activate_Dummy.`

### `TOD1/scripts/Trigger_Activate_Enable_Disable.h` (1 resolved)

- [x] L8 *(resolved, `0d04312`)*: `//	TODO: add members and methods to Trigger_Activate_Enable_Disable.`

### `TOD1/scripts/Trigger_Activate_Faction.h` (1 resolved)

- [x] L8 *(resolved, `0d04312`)*: `//	TODO: add members and methods to Trigger_Activate_Faction.`

### `TOD1/scripts/Trigger_Activate_Fog.h` (1 resolved)

- [x] L8 *(resolved, `0d04312`)*: `//	TODO: add members and methods to Trigger_Activate_Fog.`

### `TOD1/scripts/Trigger_Activate_Lever.h` (1 resolved)

- [x] L8 *(resolved, `0d04312`)*: `//	TODO: add members and methods to Trigger_Activate_Lever.`

### `TOD1/scripts/Trigger_Activate_Load_Unload_Save.h` (1 resolved)

- [x] L8 *(resolved, `0d04312`)*: `//	TODO: add members and methods to Trigger_Activate_Load_Unload_Save.`

### `TOD1/scripts/Trigger_Activate_Loco_Move.h` (1 resolved)

- [x] L8 *(resolved, `bad3603`)*: `//	TODO: add members and methods to Trigger_Activate_Loco_Move.`

### `TOD1/scripts/Trigger_Activate_MiscEffect.h` (1 resolved)

- [x] L8 *(resolved, `bad3603`)*: `//	TODO: add members and methods to Trigger_Activate_MiscEffect.`

### `TOD1/scripts/Trigger_Activate_Mission.h` (1 resolved)

- [x] L8 *(resolved, `bad3603`)*: `//	TODO: add members and methods to Trigger_Activate_Mission.`

### `TOD1/scripts/Trigger_Activate_Mounted_Gun.h` (1 resolved)

- [x] L8 *(resolved, `bad3603`)*: `//	TODO: add members and methods to Trigger_Activate_Mounted_Gun.`

### `TOD1/scripts/Trigger_Activate_Objective.h` (1 resolved)

- [x] L8 *(resolved, `bad3603`)*: `//	TODO: add members and methods to Trigger_Activate_Objective.`

### `TOD1/scripts/Trigger_Activate_Overall_Score.h` (1 resolved)

- [x] L8 *(resolved, `bad3603`)*: `//	TODO: add members and methods to Trigger_Activate_Overall_Score.`

### `TOD1/scripts/Trigger_Activate_Particle.h` (1 resolved)

- [x] L8 *(resolved, `c5128a5`)*: `//	TODO: add members and methods to Trigger_Activate_Particle.`

### `TOD1/scripts/Trigger_Activate_Player.h` (1 resolved)

- [x] L8 *(resolved, `c5128a5`)*: `//	TODO: add members and methods to Trigger_Activate_Player.`

### `TOD1/scripts/Trigger_Activate_PlayerModel.h` (1 resolved)

- [x] L8 *(resolved, `c5128a5`)*: `//	TODO: add members and methods to Trigger_Activate_PlayerModel.`

### `TOD1/scripts/Trigger_Activate_Prop.h` (1 resolved)

- [x] L8 *(resolved, `c5128a5`)*: `//	TODO: add members and methods to Trigger_Activate_Prop.`

### `TOD1/scripts/Trigger_Activate_Racing_Countdown.h` (1 resolved)

- [x] L8 *(resolved, `c5128a5`)*: `//	TODO: add members and methods to Trigger_Activate_Racing_Countdown.`

### `TOD1/scripts/Trigger_Activate_Radar.h` (1 resolved)

- [x] L8 *(resolved, `c5128a5`)*: `//	TODO: add members and methods to Trigger_Activate_Radar.`

### `TOD1/scripts/Trigger_Activate_Reset_Character.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `ded82de`)*: `//	TODO: add members and methods to Trigger_Activate_Reset_Character.`

### `TOD1/scripts/Trigger_Activate_Sound.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `ded82de`)*: `//	TODO: add members and methods to Trigger_Activate_Sound.`

### `TOD1/scripts/Trigger_Activate_Text_Effect.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `ded82de`)*: `//	TODO: add members and methods to Trigger_Activate_Text_Effect.`

### `TOD1/scripts/Trigger_Activate_Trig_Noaction_Reactivate.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `ded82de`)*: `//	TODO: add members and methods to Trigger_Activate_Trig_Noaction_Reactivate.`

### `TOD1/scripts/Trigger_Activate_Tutorial.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `ded82de`)*: `//	TODO: add members and methods to Trigger_Activate_Tutorial.`

### `TOD1/scripts/Trigger_Activate_Tutorial_Ctrl.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `ded82de`)*: `//	TODO: add members and methods to Trigger_Activate_Tutorial_Ctrl.`

### `TOD1/scripts/Trigger_Activate_Vignette.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `ded82de`)*: `//	TODO: add members and methods to Trigger_Activate_Vignette.`

### `TOD1/scripts/Trigger_Activate_Weapons.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `ded82de`)*: `//	TODO: add members and methods to Trigger_Activate_Weapons.`

### `TOD1/scripts/Trigger_Condition.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `0b42558`)*: `//	TODO: add members and methods to Trigger_Condition.`

### `TOD1/scripts/Trigger_Condition_Base_Type.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `175f7f6`)*: `//	TODO: add members and methods to Trigger_Condition_Base_Type.`

### `TOD1/scripts/Trigger_Condition_Counter.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `0b42558`)*: `//	TODO: add members and methods to Trigger_Condition_Counter.`

### `TOD1/scripts/Trigger_Condition_Logical.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `0b42558`)*: `//	TODO: add members and methods to Trigger_Condition_Logical.`

### `TOD1/scripts/Trigger_Condition_Mission.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `0b42558`)*: `//	TODO: add members and methods to Trigger_Condition_Mission.`

### `TOD1/scripts/Trigger_Condition_Mission_More.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `0b42558`)*: `//	TODO: add members and methods to Trigger_Condition_Mission_More.`

### `TOD1/scripts/Trigger_Condition_UserType.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `0b42558`)*: `//	TODO: add members and methods to Trigger_Condition_UserType.`

### `TOD1/scripts/Trigger_Condition_Vehicle.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `0b42558`)*: `//	TODO: add members and methods to Trigger_Condition_Vehicle.`

### `TOD1/scripts/Trigger_Lock_To_Mounted_Weapon.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `8a80667`)*: `//	TODO: add members and methods to Trigger_Lock_To_Mounted_Weapon.`

### `TOD1/scripts/Trigger_Root.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `8a80667`)*: `//	TODO: add members and methods to Trigger_Root.`

### `TOD1/scripts/Trigger_Root_Menu.h` (1 resolved)

- [x] L8 *(resolved, `eae2c09`)*: `//	TODO: add members and methods to Trigger_Root_Menu.`

### `TOD1/scripts/Trigger_Root_Mission.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `8a80667`)*: `//	TODO: add members and methods to Trigger_Root_Mission.`

### `TOD1/scripts/Trigger_Root_ZAP.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `8a80667`)*: `//	TODO: add members and methods to Trigger_Root_ZAP.`

### `TOD1/scripts/Trigger_direct.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `8a80667`)*: `//	TODO: add members and methods to Trigger_direct.`

### `TOD1/scripts/Tutorial_pc_index.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `6c04626`)*: `//	TODO: add members and methods to Tutorial_pc_index.`

### `TOD1/scripts/Tutorial_pc_index_root.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `337de30`)*: `//	TODO: add members and methods to Tutorial_pc_index_root.`

### `TOD1/scripts/VehicleRepulsor.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `2a3b6de`)*: `//	TODO: add members and methods to VehicleRepulsor.`

### `TOD1/scripts/Vehicle_sound_ctrl.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `af268f4`)*: `//	TODO: add members and methods to Vehicle_sound_ctrl.`

### `TOD1/scripts/animal_placeholder.h` (1 open, 1 resolved)

- [ ] L27: `//	TODO: unported 10 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to animal_placeholder.`

### `TOD1/scripts/barrel_catapult.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to barrel_catapult.`

### `TOD1/scripts/barrel_respawn_manager.h` (1 open, 1 resolved)

- [ ] L419: `//  TODO (blocked): native op9 stores the list`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to barrel_respawn_manager.`

### `TOD1/scripts/bird_aictrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to bird_aictrl.`
- [x] L33 *(resolved, `7d16b1a`)*: `//	TODO: unported 22 method handler(s) and 51 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/bird_movectrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to bird_movectrl.`
- [x] L22 *(resolved, `a61df35`)*: `//	TODO: unported 15 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/bird_root.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to bird_root.`

### `TOD1/scripts/cache.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to cache.`

### `TOD1/scripts/camera_basic_ai.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to camera_basic_ai.`
- [x] L34 *(resolved, `1431dfb`)*: `//	TODO: unported 21 method handler(s) and 14 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/camera_gfx_ctrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to camera_gfx_ctrl.`
- [x] L19 *(resolved, `544bd25`)*: `//	TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/camera_move_ctrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to camera_move_ctrl.`
- [x] L50 *(resolved, `4bf2684`)*: `//	TODO: unported 13 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/camera_root.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to camera_root.`

### `TOD1/scripts/camera_sound_ctrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to camera_sound_ctrl.`
- [x] L79 *(resolved, `7017b25`)*: `//	TODO: unported 70 method handler(s) and 115 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/camera_system.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to camera_system.`

### `TOD1/scripts/car_collide.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to car_collide.`

### `TOD1/scripts/car_move_ctrl.h` (1 open, 1 resolved)

- [ ] L236: `//	TODO: unported 43 method handler(s) and 77 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to car_move_ctrl.`

### `TOD1/scripts/character_Combat_Move_ctrl.h` (1 open, 1 resolved)

- [ ] L44: `//	TODO: unported 51 method handler(s) and 148 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_Combat_Move_ctrl.`

### `TOD1/scripts/character_Inside_vehicle_Move_ctrl.h` (1 open, 1 resolved)

- [ ] L23: `//	TODO: unported 33 method handler(s) and 119 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_Inside_vehicle_Move_ctrl.`

### `TOD1/scripts/character_Misc_Move_ctrl.h` (1 open, 1 resolved)

- [ ] L11: `//	TODO: unported 6 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_Misc_Move_ctrl.`

### `TOD1/scripts/character_Normal_Move_ctrl.h` (1 open, 1 resolved)

- [ ] L37: `//	TODO: unported 99 method handler(s) and 118 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_Normal_Move_ctrl.`

### `TOD1/scripts/character_Take_A_Hit_Move_ctrl.h` (1 open, 1 resolved)

- [ ] L26: `//	TODO: unported 37 method handler(s) and 76 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_Take_A_Hit_Move_ctrl.`

### `TOD1/scripts/character_Victim_Move_ctrl.h` (1 open, 1 resolved)

- [ ] L12: `//	TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_Victim_Move_ctrl.`

### `TOD1/scripts/character_action_ctrl.h` (1 open, 1 resolved)

- [ ] L42: `//	TODO: unported 87 method handler(s) and 37 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_action_ctrl.`

### `TOD1/scripts/character_action_ctrl_monitor.h` (1 open, 1 resolved)

- [ ] L27: `//	TODO: unported 12 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_action_ctrl_monitor.`

### `TOD1/scripts/character_animation_ctrl.h` (1 open, 1 resolved)

- [ ] L57: `//	TODO: unported 114 method handler(s) and 24 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_animation_ctrl.`

### `TOD1/scripts/character_bone_ctrl.h` (1 open, 1 resolved)

- [ ] L27: `//	TODO: unported 12 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_bone_ctrl.`

### `TOD1/scripts/character_combat_ctrl.h` (1 open, 1 resolved)

- [ ] L34: `//	TODO: unported 43 method handler(s) and 20 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_combat_ctrl.`

### `TOD1/scripts/character_deathpose.h` (1 open, 1 resolved)

- [ ] L21: `//	TODO: unported 7 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_deathpose.`

### `TOD1/scripts/character_deathpose_placeholder.h` (1 open, 1 resolved)

- [ ] L38: `//	TODO: unported 12 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_deathpose_placeholder.`

### `TOD1/scripts/character_face_ctrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_face_ctrl.`
- [x] L12 *(resolved, `41a2563`)*: `//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_goodie_ctrl.h` (1 open, 1 resolved)

- [ ] L16: `//	TODO: unported 7 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_goodie_ctrl.`

### `TOD1/scripts/character_health_bar.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_health_bar.`

### `TOD1/scripts/character_navigator.h` (1 open, 1 resolved)

- [ ] L20: `//	TODO: unported 13 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_navigator.`

### `TOD1/scripts/character_physic_ctrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_physic_ctrl.`
- [x] L144 *(resolved, `4024cec`)*: `//	TODO: unported 23 method handler(s) and 47 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_placeholder.h` (1 open, 1 resolved)

- [ ] L31: `//	TODO: unported 37 method handler(s) and 17 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_placeholder.`

### `TOD1/scripts/character_player_ai.h` (1 open, 1 resolved)

- [ ] L74: `//	TODO: unported 92 method handler(s) and 76 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_player_ai.`

### `TOD1/scripts/character_powerup_ctrl.h` (1 open, 1 resolved)

- [ ] L17: `//	TODO: unported 24 method handler(s) and 34 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_powerup_ctrl.`

### `TOD1/scripts/character_root.h` (1 open, 2 resolved)

- [ ] L123: `//	TODO: 39 native state bodies remain unported (7 for handler` — re-added 2026-12-13 after the original entry was deleted with the registration commit. Registration is done (23 methods / 18 locals / field_60, ctor `@5C8D6D-@5C90B2`); `State_Stub` still only calls `DecreaseStateMessageCount()`. Native bodies: `@5C3670/@5C30E0/@5C84F0/@5C32A0/@5C87B0/@5C3210/@5C3610/@5C32E0/@5C3640` + `@5C4F40/@5C88F0/@5C8870/@5C4EA0/@5C53B0/@5C4F20/@5C7C00/@5C7E00/@5C4F00/@5C7C70/@5C7B90/@5C4EE0/@5C7D30/@5C76F0`.
- [x] L70 *(resolved 2026-12-13, `75bd8e2`)*: `//	TODO: unported 23 method handler(s) and 18 local(s) and field_60 handler (binary-only function addresses).` — registration landed; "binary-only" was also wrong (0 SecuROM thunks in all 6,026 handler refs).
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_root.`

### `TOD1/scripts/character_sentry_ai.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_sentry_ai.`

### `TOD1/scripts/character_sentry_draw.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_sentry_draw.`
- [x] L14 *(resolved, `96fdf80`)*: `//	TODO: unported 3 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/character_sound_ctrl.h` (1 open, 1 resolved)

- [ ] L23: `//	TODO: unported 34 method handler(s) and 27 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_sound_ctrl.`

### `TOD1/scripts/character_special_Move_ctrl.h` (1 open, 1 resolved)

- [ ] L29: `//	TODO: unported 32 method handler(s) and 61 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_special_Move_ctrl.`

### `TOD1/scripts/character_sync_ctrl.h` (1 open, 1 resolved)

- [ ] L11: `//	TODO: unported 1 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_sync_ctrl.`

### `TOD1/scripts/character_trigger_ctrl.h` (1 open, 1 resolved)

- [ ] L29: `//	TODO: unported 12 method handler(s) and 25 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_trigger_ctrl.`

### `TOD1/scripts/character_weapon_ctrl.h` (1 open, 1 resolved)

- [ ] L44: `//	TODO: unported 67 method handler(s) and 55 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to character_weapon_ctrl.`

### `TOD1/scripts/civilian_enemies_parent.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to civilian_enemies_parent.`
- [x] L11 *(resolved, `beb63aa`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/common.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to common.`

### `TOD1/scripts/common_animslot.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to common_animslot.`

### `TOD1/scripts/common_trigger.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to common_trigger.`

### `TOD1/scripts/cutscene_camera.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to cutscene_camera.`
- [x] L8 *(resolved, `48d3033`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/cutscene_ctrl.h` (1 open, 1 resolved)

- [ ] L25: `//	TODO: unported 8 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to cutscene_ctrl.`

### `TOD1/scripts/cutscene_default_weapon.h` (1 open, 1 resolved)

- [ ] L27: `//	TODO: unported 4 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to cutscene_default_weapon.`

### `TOD1/scripts/cutscene_load_ctrl.h` (1 open, 1 resolved)

- [ ] L46: `//	TODO: unported 3 method handler(s) and 15 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to cutscene_load_ctrl.`

### `TOD1/scripts/cutscene_map_change.h` (1 open, 1 resolved)

- [ ] L9: `//	TODO: unported 21 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to cutscene_map_change.`

### `TOD1/scripts/cutscene_particle.h` (1 open, 1 resolved)

- [ ] L10: `//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to cutscene_particle.`

### `TOD1/scripts/damage_ctrl.h` (1 open, 1 resolved)

- [ ] L21: `//	TODO: unported 13 method handler(s) and 36 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to damage_ctrl.`

### `TOD1/scripts/database_LoadSprite_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_LoadSprite_ID.`

### `TOD1/scripts/database_Map_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_Map_ID.`

### `TOD1/scripts/database_Mission_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_Mission_ID.`

### `TOD1/scripts/database_Mission_condition_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_Mission_condition_ID.`

### `TOD1/scripts/database_Mission_loadscreen.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_Mission_loadscreen.`

### `TOD1/scripts/database_Model_Wear_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_Model_Wear_ID.`

### `TOD1/scripts/database_Player_Block_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_Player_Block_ID.`

### `TOD1/scripts/database_Structure_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_Structure_ID.`

### `TOD1/scripts/database_SubMap_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_SubMap_ID.`

### `TOD1/scripts/database_SubMap_LoadScreen.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_SubMap_LoadScreen.`

### `TOD1/scripts/database_action_animslot.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_action_animslot.`

### `TOD1/scripts/database_aim_bracket_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_aim_bracket_ID.`

### `TOD1/scripts/database_animslot.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_animslot.`
- [x] L23 *(resolved, `ccfd47e`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_animslot_actioninfo_for_motions.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_animslot_actioninfo_for_motions.`
- [x] L10 *(resolved, `a5bd342`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_animslot_crossblend.h` (1 open, 1 resolved)

- [ ] L48: `//	TODO: unported 3 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_animslot_crossblend.`

### `TOD1/scripts/database_camera_type.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_camera_type.`

### `TOD1/scripts/database_character_type.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_character_type.`

### `TOD1/scripts/database_combo_award.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_combo_award.`

### `TOD1/scripts/database_combo_chain.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_combo_chain.`

### `TOD1/scripts/database_combo_enemy_state.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_combo_enemy_state.`

### `TOD1/scripts/database_combo_string_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_combo_string_ID.`

### `TOD1/scripts/database_combo_type.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_combo_type.`
- [x] L18 *(resolved, `6b474bf`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_cutscene.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_cutscene.`

### `TOD1/scripts/database_damage_modifier.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_damage_modifier.`

### `TOD1/scripts/database_decal.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_decal.`
- [x] L12 *(resolved, `49de638`)*: `//	TODO: unported 1 method handler(s) and 11 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_destroyble_dict_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_destroyble_dict_ID.`

### `TOD1/scripts/database_dual_skill_index.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_dual_skill_index.`

### `TOD1/scripts/database_enemy_speaks.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_enemy_speaks.`
- [x] L11 *(resolved, `1326b9d`)*: `//	TODO: unported 2 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_facial_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_facial_ID.`

### `TOD1/scripts/database_faction_relation.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_faction_relation.`

### `TOD1/scripts/database_goodie_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_goodie_ID.`

### `TOD1/scripts/database_goodie_type.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_goodie_type.`

### `TOD1/scripts/database_havoc_type.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_havoc_type.`

### `TOD1/scripts/database_input_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_input_ID.`

### `TOD1/scripts/database_junction_point.h` (1 open, 1 resolved)

- [ ] L16: `//	TODO: unported 4 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_junction_point.`

### `TOD1/scripts/database_loadscreen.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_loadscreen.`

### `TOD1/scripts/database_map_specific.h` (1 open, 1 resolved)

- [ ] L9: `//	TODO: unported 2 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_map_specific.`

### `TOD1/scripts/database_master_bullet_drop.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_master_bullet_drop.`
- [x] L38 *(resolved, `2071623`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_melee_weapon_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_melee_weapon_ID.`

### `TOD1/scripts/database_menu_gfx_index.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_menu_gfx_index.`

### `TOD1/scripts/database_mission_award.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_mission_award.`
- [x] L45 *(resolved, `e3fbf91`)*: `//	TODO: unported 1 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_mission_award_info.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_mission_award_info.`

### `TOD1/scripts/database_mission_objective.h` (1 open, 1 resolved)

- [ ] L20: `//	TODO: unported 8 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_mission_objective.`

### `TOD1/scripts/database_mission_specific.h` (1 open, 1 resolved)

- [ ] L10: `//	TODO: unported 2 method handler(s) and 16 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_mission_specific.`

### `TOD1/scripts/database_mod.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_mod.`
- [x] L12 *(resolved, `405137b`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_model_resource.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_model_resource.`

### `TOD1/scripts/database_model_stats.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_model_stats.`
- [x] L52 *(resolved, `fd8afc4`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_mounted_weapon_type.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_mounted_weapon_type.`
- [x] L36 *(resolved, `7579fa3`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_number_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_number_ID.`

### `TOD1/scripts/database_overall_award.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_overall_award.`

### `TOD1/scripts/database_pedestrian_group.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_pedestrian_group.`
- [x] L22 *(resolved, `3cb7ce2`)*: `//	TODO: unported 2 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_pedestrian_speaks.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_pedestrian_speaks.`
- [x] L8 *(resolved, `4d2c31f`)*: `//	TODO: unported 2 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_pedestrian_type.h` (1 open, 1 resolved)

- [ ] L47: `//	TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_pedestrian_type.`

### `TOD1/scripts/database_physic_type.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_physic_type.`

### `TOD1/scripts/database_player_status.h` (1 open, 1 resolved)

- [ ] L130: `//	TODO: unported 16 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_player_status.`

### `TOD1/scripts/database_ram_taunts.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_ram_taunts.`
- [x] L10 *(resolved, `245a444`)*: `//	TODO: unported 2 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_road_folder.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_road_folder.`
- [x] L12 *(resolved, `34e5709`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_settings_dict.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_settings_dict.`
- [x] L75 *(resolved, `2f52117`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_string_dict.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_string_dict.`
- [x] L78 *(resolved, `47871f6`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_structure_type.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_structure_type.`

### `TOD1/scripts/database_subtarget.h` (1 open, 1 resolved)

- [ ] L14: `//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_subtarget.`

### `TOD1/scripts/database_taxipoint.h` (1 open, 1 resolved)

- [ ] L19: `//	TODO: unported 6 method handler(s) and 13 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_taxipoint.`

### `TOD1/scripts/database_timeCtrl_Stamp.h` (1 open, 1 resolved)

- [ ] L14: `//	TODO: unported 3 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_timeCtrl_Stamp.`

### `TOD1/scripts/database_timeCtrl_root.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_timeCtrl_root.`
- [x] L9 *(resolved, `76f49a7`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_trafficPlaceholderResources.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_trafficPlaceholderResources.`
- [x] L8 *(resolved, `5ee2c0e`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_traffic_point.h` (1 open, 1 resolved)

- [ ] L19: `//	TODO: unported 4 method handler(s) and 14 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_traffic_point.`

### `TOD1/scripts/database_unique_combo_move.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_unique_combo_move.`
- [x] L16 *(resolved, `4f3cc9c`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_unique_combo_sub_move.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_unique_combo_sub_move.`

### `TOD1/scripts/database_vehicle_sound_folder.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_vehicle_sound_folder.`

### `TOD1/scripts/database_vehicle_subtype.h` (1 open, 1 resolved)

- [ ] L39: `//	TODO: unported 1 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_vehicle_subtype.`

### `TOD1/scripts/database_vehicle_type.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_vehicle_type.`
- [x] L53 *(resolved, `6bc3cb2`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_weapon_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_weapon_ID.`

### `TOD1/scripts/database_weapon_ammo_ID.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_weapon_ammo_ID.`

### `TOD1/scripts/database_weapon_subtype.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_weapon_subtype.`
- [x] L94 *(resolved, `5ba3c5d`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/database_weapon_type.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_weapon_type.`

### `TOD1/scripts/database_zap_type.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to database_zap_type.`

### `TOD1/scripts/default_GFX.h` (1 open, 1 resolved)

- [ ] L21: `//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to default_GFX.`

### `TOD1/scripts/default_Lever.h` (1 open, 1 resolved)

- [ ] L22: `//	TODO: unported 4 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to default_Lever.`

### `TOD1/scripts/default_cutscene.h` (1 open, 1 resolved)

- [ ] L9: `//	TODO: unported 21 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to default_cutscene.`

### `TOD1/scripts/default_deathPosePlaceholders.h` (1 open, 1 resolved)

- [ ] L14: `//	TODO: unported 5 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to default_deathPosePlaceholders.`

### `TOD1/scripts/default_global_light.h` (1 open, 1 resolved)

- [ ] L13: `//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to default_global_light.`

### `TOD1/scripts/default_grenade.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to default_grenade.`

### `TOD1/scripts/default_lightEmitters.h` (1 open, 1 resolved)

- [ ] L16: `//	TODO: unported 8 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to default_lightEmitters.`

### `TOD1/scripts/default_loopSoundEmitters.h` (1 open, 1 resolved)

- [ ] L15: `//	TODO: unported 4 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to default_loopSoundEmitters.`

### `TOD1/scripts/default_mission_sounds.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to default_mission_sounds.`

### `TOD1/scripts/default_mounted_weapon.h` (1 open, 1 resolved)

- [ ] L46: `//	TODO: unported 18 method handler(s) and 17 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to default_mounted_weapon.`

### `TOD1/scripts/default_prop.h` (1 open, 1 resolved)

- [ ] L14: `//	TODO: unported 7 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to default_prop.`

### `TOD1/scripts/default_weapon.h` (1 open, 1 resolved)

- [ ] L63: `//	TODO: unported 21 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to default_weapon.`

### `TOD1/scripts/destructable_object_placeholder.h` (1 open, 1 resolved)

- [ ] L20: `//	TODO: unported 18 method handler(s) and 24 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to destructable_object_placeholder.`

### `TOD1/scripts/generic_object_effect.h` (1 open, 1 resolved)

- [ ] L74: `//	TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to generic_object_effect.`

### `TOD1/scripts/generic_particle_emitter.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to generic_particle_emitter.`
- [x] L9 *(resolved, `352c519`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/global_prop_list.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to global_prop_list.`
- [x] L8 *(resolved, `0467f82`)*: `//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/global_shell_list.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to global_shell_list.`
- [x] L8 *(resolved, `2acfabd`)*: `//	TODO: unported 2 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/global_weapon_list.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to global_weapon_list.`
- [x] L8 *(resolved, `0467f82`)*: `//	TODO: unported 3 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/goodie_placeholder.h` (1 open, 1 resolved)

- [ ] L16: `//	TODO: unported 12 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to goodie_placeholder.`

### `TOD1/scripts/gotopoint.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to gotopoint.`
- [x] L10 *(resolved, `c21582a`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/init_IntroCommon.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to init_IntroCommon.`

### `TOD1/scripts/init_cache.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to init_cache.`

### `TOD1/scripts/interest_point.h` (1 open, 1 resolved)

- [ ] L12: `//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to interest_point.`

### `TOD1/scripts/light_ctrl.h` (1 open, 1 resolved)

- [ ] L11: `//	TODO: unported 4 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to light_ctrl.`

### `TOD1/scripts/master_control.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control.`

### `TOD1/scripts/master_control_Bleed_Ctrl.h` (1 open, 1 resolved)

- [ ] L12: `//	TODO: unported 1 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_Bleed_Ctrl.`

### `TOD1/scripts/master_control_LOD_ctrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_LOD_ctrl.`
- [x] L19 *(resolved, `f843d16`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_Probe_updater.h` (1 open, 1 resolved)

- [ ] L15: `//	TODO: unported 5 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_Probe_updater.`

### `TOD1/scripts/master_control_cheat_ctrl.h` (1 open, 1 resolved)

- [ ] L111: `//	TODO: unported 4 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_cheat_ctrl.`

### `TOD1/scripts/master_control_collision_ctrl.h` (1 open, 1 resolved)

- [ ] L16: `//	TODO: unported 1 method handler(s) and 45 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_collision_ctrl.`

### `TOD1/scripts/master_control_decal_ctrl.h` (1 open, 1 resolved)

- [ ] L14: `//	TODO: unported 5 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_decal_ctrl.`

### `TOD1/scripts/master_control_delayed_message_ctrl.h` (1 open, 1 resolved)

- [ ] L11: `//	TODO: unported 7 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_delayed_message_ctrl.`

### `TOD1/scripts/master_control_gamelog_ctrl.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_gamelog_ctrl.`

### `TOD1/scripts/master_control_input_ctrl.h` (1 open, 1 resolved)

- [ ] L94: `//	TODO: unported 16 method handler(s) and 42 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_input_ctrl.`

### `TOD1/scripts/master_control_load_ctrl.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_load_ctrl.`

### `TOD1/scripts/master_control_mouse_input_ctrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_mouse_input_ctrl.`
- [x] L16 *(resolved, `ffd61b8`)*: `//	TODO: unported 4 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_control_object_fade_ctrl.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_object_fade_ctrl.`

### `TOD1/scripts/master_control_particle_damage_ctrl.h` (1 open, 1 resolved)

- [ ] L13: `//	TODO: unported 5 method handler(s) and 20 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_particle_damage_ctrl.`

### `TOD1/scripts/master_control_pedestrian_path_ctrl.h` (1 open, 1 resolved)

- [ ] L19: `//	TODO: unported 13 method handler(s) and 34 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_pedestrian_path_ctrl.`

### `TOD1/scripts/master_control_realtime_input_ctrl.h` (1 open, 1 resolved)

- [ ] L60: `//	TODO: unported 35 method handler(s) and 44 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_realtime_input_ctrl.`

### `TOD1/scripts/master_control_resource_ctrl.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_resource_ctrl.`

### `TOD1/scripts/master_control_resource_sub_ctrl.h` (1 open, 1 resolved)

- [ ] L35: `//	TODO: unported 11 method handler(s) and 14 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_resource_sub_ctrl.`

### `TOD1/scripts/master_control_rewind_ctrl.h` (1 open, 1 resolved)

- [ ] L9: `//	TODO: unported 6 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_rewind_ctrl.`

### `TOD1/scripts/master_control_save_ctrl.h` (1 open, 1 resolved)

- [ ] L82: `//	TODO: unported 26 method handler(s) and 21 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_save_ctrl.`

### `TOD1/scripts/master_control_save_ctrl_PC.h` (1 open, 1 resolved)

- [ ] L32: `//	TODO: unported 25 method handler(s) and 21 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_save_ctrl_PC.`

### `TOD1/scripts/master_control_save_ctrl_PS2.h` (1 open, 1 resolved)

- [ ] L33: `//	TODO: unported 28 method handler(s) and 34 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_save_ctrl_PS2.`

### `TOD1/scripts/master_control_save_ctrl_XBOX.h` (1 open, 1 resolved)

- [ ] L32: `//	TODO: unported 25 method handler(s) and 21 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_save_ctrl_XBOX.`

### `TOD1/scripts/master_control_select_powerup_ctrl.h` (1 open, 1 resolved)

- [ ] L17: `//	TODO: unported 9 method handler(s) and 28 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_select_powerup_ctrl.`

### `TOD1/scripts/master_control_simul_save.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_simul_save.`

### `TOD1/scripts/master_control_streamed_sound_Emitter.h` (1 open, 1 resolved)

- [ ] L13: `//	TODO: unported 17 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_streamed_sound_Emitter.`

### `TOD1/scripts/master_control_taxi_ctrl.h` (1 open, 1 resolved)

- [ ] L9: `//	TODO: unported 8 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_taxi_ctrl.`

### `TOD1/scripts/master_control_time_ctrl.h` (1 open, 1 resolved)

- [ ] L11: `//	TODO: unported 14 method handler(s) and 13 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_time_ctrl.`

### `TOD1/scripts/master_control_trigger_ctrl.h` (1 open, 1 resolved)

- [ ] L13: `//	TODO: unported 7 method handler(s) and 11 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_trigger_ctrl.`

### `TOD1/scripts/master_control_user_properties.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_control_user_properties.`

### `TOD1/scripts/master_ctrl_on_movable_object_ctrl.h` (1 open, 1 resolved)

- [ ] L9: `//	TODO: unported 5 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_ctrl_on_movable_object_ctrl.`

### `TOD1/scripts/master_ctrl_rumble_ctrl.h` (1 open, 1 resolved)

- [ ] L14: `//	TODO: unported 3 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).`
- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_ctrl_rumble_ctrl.`

### `TOD1/scripts/master_delivery_control.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_delivery_control.`
- [x] L10 *(resolved, `865a918`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_game_pulse_ctrl.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_game_pulse_ctrl.`

### `TOD1/scripts/master_game_time_ctrl.h` (2 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_game_time_ctrl.`
- [x] L13 *(resolved, `62575f9`)*: `//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).`

### `TOD1/scripts/master_mission_ctrl.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `4de3f87`)*: `//	TODO: add members and methods to master_mission_ctrl.`

### `TOD1/scripts/node_collision_damage.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `6c04626`)*: `//	TODO: add members and methods to node_collision_damage.`

### `TOD1/scripts/node_trigger_activator.h` (1 resolved)

- [x] L8 *(resolved, `6a968c2`)*: `//	TODO: add members and methods to node_trigger_activator.`

### `TOD1/scripts/pallet.h` (1 resolved)

- [x] L8 *(resolved, `1b3eec5`)*: `//	TODO: add members and methods to pallet.`

### `TOD1/scripts/particle_loop.h` (1 resolved)

- [x] L8 *(resolved, `7b2f3fd`)*: `//	TODO: add members and methods to particle_loop.`

### `TOD1/scripts/prop_ai_ctrl.h` (1 resolved)

- [x] L8 *(resolved, `7b2f3fd`)*: `//	TODO: add members and methods to prop_ai_ctrl.`

### `TOD1/scripts/prop_move_ctrl.h` (1 resolved)

- [x] L8 *(resolved, `7b2f3fd`)*: `//	TODO: add members and methods to prop_move_ctrl.`

### `TOD1/scripts/prop_root.h` (1 resolved)

- [x] L8 *(resolved, `7b2f3fd`)*: `//	TODO: add members and methods to prop_root.`

### `TOD1/scripts/reverse_sprite_fader.h` (1 resolved)

- [x] L8 *(resolved, `0467f82`)*: `//	TODO: add members and methods to reverse_sprite_fader.`

### `TOD1/scripts/target_ctrl.h` (1 resolved)

- [x] L8 *(resolved, `6a968c2`)*: `//	TODO: add members and methods to target_ctrl.`

### `TOD1/scripts/target_dummy_aictrl.h` (1 resolved)

- [x] L8 *(resolved, `d18e8f5`)*: `//	TODO: add members and methods to target_dummy_aictrl.`

### `TOD1/scripts/target_dummy_body_part.h` (1 resolved)

- [x] L8 *(resolved, `d18e8f5`)*: `//	TODO: add members and methods to target_dummy_body_part.`

### `TOD1/scripts/target_dummy_movectrl.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `6c04626`)*: `//	TODO: add members and methods to target_dummy_movectrl.`

### `TOD1/scripts/target_dummy_physic_ctrl.h` (1 resolved)

- [x] L8 *(resolved, `d18e8f5`)*: `//	TODO: add members and methods to target_dummy_physic_ctrl.`

### `TOD1/scripts/target_dummy_root.h` (1 resolved)

- [x] L8 *(resolved, `d18e8f5`)*: `//	TODO: add members and methods to target_dummy_root.`

### `TOD1/scripts/target_system_database.h` (1 resolved)

- [x] L8 *(resolved, `d18e8f5`)*: `//	TODO: add members and methods to target_system_database.`

### `TOD1/scripts/target_system_factiontable.h` (1 resolved)

- [x] L8 *(resolved, `a8aaa3b`)*: `//	TODO: add members and methods to target_system_factiontable.`

### `TOD1/scripts/target_system_probe.h` (1 resolved)

- [x] L8 *(resolved, `a8aaa3b`)*: `//	TODO: add members and methods to target_system_probe.`

### `TOD1/scripts/target_system_root.h` (1 resolved)

- [x] L8 *(resolved, `d18e8f5`)*: `//	TODO: add members and methods to target_system_root.`

### `TOD1/scripts/target_trig_forwarder.h` (1 resolved)

- [x] L8 *(resolved, `a8aaa3b`)*: `//	TODO: add members and methods to target_trig_forwarder.`

### `TOD1/scripts/test_fade_forwarder.h` (1 resolved)

- [x] L8 *(resolved, `a8aaa3b`)*: `//	TODO: add members and methods to test_fade_forwarder.`

### `TOD1/scripts/trackMoveCtrl.h` (1 resolved)

- [x] L8 *(resolved, `1b3eec5`)*: `//	TODO: add members and methods to trackMoveCtrl.`

### `TOD1/scripts/traffic_vehicle_placeholder.h` (1 resolved)

- [x] L8 *(resolved, `61e9b09`)*: `//	TODO: add members and methods to traffic_vehicle_placeholder.`

### `TOD1/scripts/trafficsystem_admin.h` (1 resolved)

- [x] L8 *(resolved, `61e9b09`)*: `//	TODO: add members and methods to trafficsystem_admin.`

### `TOD1/scripts/trafficsystem_vehicledata.h` (1 resolved)

- [x] L8 *(resolved, `61e9b09`)*: `//	TODO: add members and methods to trafficsystem_vehicledata.`

### `TOD1/scripts/trailer_ctrl.h` (1 resolved)

- [x] L8 *(resolved, `a8aaa3b`)*: `//	TODO: add members and methods to trailer_ctrl.`

### `TOD1/scripts/tutorial_ctrl.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `337de30`)*: `//	TODO: add members and methods to tutorial_ctrl.`

### `TOD1/scripts/tutorial_menu_root.h` (1 resolved)

- [x] L8 *(resolved 2026-12-10, `0ca45f9`)*: `//	TODO: add members and methods to tutorial_menu_root.`

### `TOD1/scripts/tutorial_root.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `6c04626`)*: `//	TODO: add members and methods to tutorial_root.`

### `TOD1/scripts/vaporize_object_placeholder.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `337de30`)*: `//	TODO: add members and methods to vaporize_object_placeholder.`

### `TOD1/scripts/vehicle_ai.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `84a0ec6`)*: `//	TODO: add members and methods to vehicle_ai.`

### `TOD1/scripts/vehicle_navigator.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `2a3b6de`)*: `//	TODO: add members and methods to vehicle_navigator.`

### `TOD1/scripts/vehicle_placeholder.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `301d11b`)*: `//	TODO: add members and methods to vehicle_placeholder.`

### `TOD1/scripts/vehicle_root.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `2a3b6de`)*: `//	TODO: add members and methods to vehicle_root.`

### `TOD1/scripts/vehicle_sub_part_descriptor.h` (1 resolved)

- [x] L8 *(resolved 2026-12-06, `6c04626`)*: `//	TODO: add members and methods to vehicle_sub_part_descriptor.`

### `TOD1/scripts/vehicle_teleport_safe_point.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `2a3b6de`)*: `//	TODO: add members and methods to vehicle_teleport_safe_point.`

### `TOD1/scripts/virgilio_sign.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `337de30`)*: `//	TODO: add members and methods to virgilio_sign.`

### `TOD1/scripts/weapon_effects_ctrl.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `337de30`)*: `//	TODO: add members and methods to weapon_effects_ctrl.`

### `TOD1/scripts/weapon_placeholder.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `337de30`)*: `//	TODO: add members and methods to weapon_placeholder.`

### `TOD1/scripts/weapon_shell.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `337de30`)*: `//	TODO: add members and methods to weapon_shell.`

### `TOD1/scripts/weapon_shell_move_ctrl.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `337de30`)*: `//	TODO: add members and methods to weapon_shell_move_ctrl.`

### `TOD1/scripts/wear_placeholder.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `337de30`)*: `//	TODO: add members and methods to wear_placeholder.`

### `TOD1/scripts/wind_mill.h` (0 open)

- [x] L8 *(resolved 2026-12-14, `337de30`)*: `//	TODO: add members and methods to wind_mill.`

### `TOD1/stdafx.h` (3 open, 1 resolved)

- [ ] L9: `* TODO -- things that need to be done sometime (sooner the better);`
- [ ] L87: `#define TODO_IMPLEMENTATION __FILE__ "(" $Line "): TODO: implementation!"`
- [ ] L89: `#define TODO_IMPLEMENTATION`
- [x] L154 *(resolved 2026-12-06, `7aa445d`)*: `// TODO: add version for 2 byte "jmp near short".`

### `restools/AssetBlockReader.cpp` (6 resolved)

- [x] L343 *(resolved 2026-12-06, `ab2d672`)*: `//  TODO: generate missing folders or give choice to user.`
- [x] L413 *(resolved 2026-12-10, `cc20967`)*: `//  TODO: alignment?`
- [x] L497 *(resolved 2026-12-10, `cc20967`)*: `//  TODO: this is exactly same as Texture asset, maybe remove redundancy?`
- [x] L538 *(resolved 2026-12-06, `ab2d672`)*: `//  TODO: generate missing folders or give choice to user.`
- [x] L565 *(resolved 2026-12-10, `cc20967`)*: `//  TODO: replace this absurd.`
- [x] L709 *(resolved 2026-12-06, `ab2d672`)*: `//  TODO: generate missing folders or give choice to user.`

### `restools/AssetBlockReader.h` (1 resolved)

- [x] L83 *(resolved, `0b8c45a`)*: `//  TODO: merge derived classes with Kapow's.`

### `restools/MapBlockReader.h` (6 resolved)

- [x] L174 *(resolved 2026-12-10, `cc20967`)*: `//  TODO: then, get this texture pointer from GfxInternal 'CheckerboardTextures' list and set it to 'Texture_1' member.`
- [x] L179 *(resolved 2026-12-10, `cc20967`)*: `//  TODO: lots of stuff here. Don't care right now.`
- [x] L244 *(resolved 2026-12-10, `cc20967`)*: `//  TODO: lots of stuff here. Don't care right now.`
- [x] L307 *(resolved 2026-12-10, `cc20967`)*: `//  TODO: lots of stuff here. Don't care right now.`
- [x] L386 *(resolved 2026-12-10, `cc20967`)*: `//  TODO: lots of stuff here. Don't care right now.`
- [x] L452 *(resolved 2026-12-10, `cc20967`)*: `//  TODO: lots of stuff here. Don't care right now.`

### `restools/TextureResourceReader.cpp` (2 resolved)

- [x] L142 *(resolved 2026-12-06, `ab2d672`)*: `//	TODO: filename is fucked up, maybe change it sometime so this is not necessary.`
- [x] L212 *(resolved, `79e7e55`)*: `//	TODO: right now, fopen will try to locate this file in a folder where EXE is. Fix this so the search is where the executable is launched from (i.e. when launched through CMD or LNK).`

### `tests/step8_tests.cpp` (1 open)

- [ ] L1: `// Step 8 regression tests for TODO fixes in TOD1/.`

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

The full checklist is cumulative: open entries come from the scan above; resolved
entries are carried forward from the 2026-12-05 baseline (`git show 1f779d1:PROGRESS.md`,
section `## Full checklist`) and stamped with the commit returned by
`git log -S'<marker text>' -- <file>` that removed the marker. Regenerate the whole
`## Summary` … `## Full checklist` block together so the counts and the checklist
stay in sync.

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

### Headless load-gate trace (2026-12-13, branch `linux-port`)

Run from the game-data dir under Xvfb `:99` with the GDB intro-skip
breakpoint (`MoviePlayer::PlayWithStopEventAllocated` -> `Frames = 3`),
`TOD_SCRIPT_TRACE=1`, and `SDL_VIDEODRIVER=x11`. Confirm (held Return)
reaches the menu and fires `Confirm probe: action13 sending 0x403` to the
load_ctrl receiver. With the script trace enabled the chain is:

```
[master_control_load_ctrl] state 0x74C0A0   # method 0x403
[master_control_load_ctrl] thread 0x74BE10
[master_control_load_ctrl] thread 0x747090  # load gate proc
[master_control_object_fade_ctrl] state 0x74EB30
[master_mission_ctrl] state 0x78D010
```

The gate-chain probe in `Proc_747090::sceneTrigger` then logs the scene
triggers it attempts (decimal id/key; native hex in parentheses):

```
LOAD gate scene trigger id=70 key=75 state=0    # (0x46,0x4B,{1})
LOAD gate scene trigger id=74 key=79 state=3    # (0x4A,0x4F,{i,0}) loop
LOAD gate scene trigger id=73 key=78 state=3    # (0x49,0x4E,{i}) loop
LOAD gate scene trigger id=75 key=80 state=3    # (0x4B,0x50,{frameNode}) tail
LOAD gate scene trigger id=69 key=74 state=3    # (0x45,0x4A,{0}) final
LOAD gate scene trigger id=70 key=75 state=3    # (0x46,0x4B,{0}) final
```

So method `0x403` is dispatched and the load gate proc runs its full
state machine, including the `UpdateLoadedBlocks` tail — the scene
ScriptsList index/key guard in `Node::TriggerScript` is the point where
these calls can silently no-op, because the port registers only a small
handful of scene scripts (`tScene: setwindmode/.../updateloadedblocks`)
while native indexes the baked scene script table at `0x45..0x4B`. No
`BLOCK LOAD: (3) MM092_EscapeJungle` line appears and the `0x1D7` probe
at mission-bridge stage 7 is never reached. Additionally the bridge
watchdog in `Scene::Update` never logs after startup: the `MissionCtrl`
node's thread is not present in `Node::NodesWithUpdateOrBlockingScripts`
once the menu is up, so stages 1-9 of the mission bridge are inert at the
moment New Game is confirmed. Both are prerequisites for a real mission
load and remain unported.

### Character draw lane status (2026-12-13)

`Character::Render` submits each pivot's skinned meshes with only the
node world matrix; the Linux executor skips `CMD_SETBONEMATRIX`
(`platform/linux/GfxInternal_Engine_Linux.cpp:746`) and
`CMD_RENDERSKINNEDMESHBUFFER` draws the raw bind-pose buffer. The
one-time probe rules out null `m_ModelRes`, unparsed pivots and absent
mesh buffers for menu-scene Animation nodes (`civil.model`/`ram.model`,
50 pivots, 4-8 meshes with buffers). The mission-bridge placement notes
in `Scene.cpp` already record that the bind pose draws (feet ~1.07
below the Animation origin, root-authored flip burying it ~2.2 under
ground markers until raised). Remaining gap is therefore placement /
bone-palette animation, not geometry submission; a fix needs a run
that reaches the mission player (blocked by the load-gate parking
documented above) with the probe live. No speculative change made.

### Collision/Settings lanes (2026-12-13, committed + pushed)

- `087c94c` Collision: port `@8AFBF0` material-table accessor as
  `CollisionVolumeInfo::GetMaterialPropField` (+0x38 holder field,
  offset assert, unit test; step8_tests 123 PASS). `@8B11E0` index
  resolution remains the blocker for wiring it into the contact
  accessors.
- `ffd4028` Settings: port state `0x46C` (`@6FE800` -> `@6FDA20`
  Common-list disable walk) and register it on `HUD_SettingsMenu`.
  Sibling `0x469` (`@6FD660`) additionally positions a node via
  `@5422D0`/`@8F3AA0` (float shuffle at `@6FD73E` tail) and is not
  yet ported.
- `b324f1d` Model: port `@8848B0` buffer release and `@884960`
  ModelsList tag-1 action (now plaintext in TOD-GOG.exe).
- `cdc6f77` Surface: `SetPixelColor` byte offset fixed x4 (native
  `@42F8A0` shifts left by 2); the garbled checkerboard fallback had
  drawn as a white band with stripes over the title screen. Verified
  headless: band gone (white fraction 0.001 in the old band region),
  fallback now draws its intended black/white grid.

Parallel subagent lanes were attempted but all three died immediately
on the free-usage limit (`Free usage limit reached`), leaving their
worktrees untouched; the lanes above were then done serially in the
main tree, each committed and pushed to `fork/linux-port` after a
clean build + `step8_tests` run.

### Mission-load park pinpointed (2026-12-13, census runs)

New evidence supersedes the earlier "scene TriggerScript gate" and
"MissionCtrl thread loss" hypotheses:

- Scene script table dump (`Node::TriggerScript` probe): port ordering
  matches native for the gate range — idx69..75 = keys 74..80
  (`setwindpause`, `setpausemode`, `flushrewind`, `resetgame`,
  `getloadedblock`, `setloadedblock`, `updateloadedblocks`). The
  68..72 key gap (`getcamerapos`, `findpivot`, `setmodelresfrommodel`,
  `getpivotrelativepos`, `forceinstantiate`) exists natively too.
  All `Proc_747090` gate triggers dispatch; `BLOCK LOAD: (1) StartMap`
  fires from `updateloadedblocks`.
- Registry census (`Scene::Update` probe): after the StartMap load
  the MissionCtrl thread is alive (registry 1133, lists ready) but
  parks at **depth=2, state=1** indefinitely — the `Proc_788520`
  park frame installed by the lists-ready `0x13B` send
  (`State_78CDA0`).
- `Proc_78D0E0` (whose state-23 sleep tail bridge stage 2 waits for)
  is installed only by mission-select method `0x208`
  (`MissionIndexState_208` states) and related `0x363`/`0x36x`
  states. **No port code sends `0x208`** — natively master_control's
  cascade does, and that cascade is still stubbed port-side
  (`state 0x72C250 stub` traces).

Next step options: (a) port the master_control selection cascade
that sends `0x208`, or (b) extend the Scene mission bridge to
emulate the selection send once lists are ready — needs the mission
index for MM092 in the params+0x1C mission-data list and
`Helper_78C720`'s list semantics first. Do not guess either.

### Collision leaf census update (2026-12-13)

- `@884860` ported as `Model::_884860` (`77f6acc`): pivot surface-list
  accessor (Mesh+0x44 `field_44`), Disabled-gated, solo-pivot aware.
  Callers @88F2xx/@88F3xx confirmed by xref.
- `@854130` censused, not yet ported: lazy bounding-sphere getter.
  `if (*(float*)(this+0x10) >= 0.0f) *out = *(vec4*)(this+4); else
  { vcall slot4(this, &tmp); cache tmp at this+4; *out = tmp; }`.
  The `this` class is a polymorphic collision surface (vtable slot 4
  computes the sphere); identifying its port counterpart is the
  prerequisite — do not port against a guessed type.
- `@8B11E0` sized at ~0x500+ bytes (0x198 frame, 3 calls to
  `0x40B6F0`); full-body port still pending. It remains the blocker
  for wiring `@8AFBF0` into the contact accessors.

### BREAKTHROUGH: mission loads via menu New Game (2026-12-13)

Headless run (Xvfb + GDB intro-skip + `TOD_SCRIPT_TRACE=1`, menu Enter
on NEW GAME) now reaches gameplay data:

```
BRIDGE stage1.5: sending 0x208 select index=3
BLOCK LOAD: (1) MAINMAP_Map09_Jungle
BLOCK LOAD: (3) MM092_EscapeJungle
0x1D7 probe pre common84: name=PlayerCharacter type=character_root live=1 thread=... callstack=2
BRIDGE watchdog: s2=1 s4=1 s5=1 s6=0 s7=1
Character::Render probe: node=Animation modelres=/characters/ram/ram.model pivots=50 meshesWithBuffers=4
```

What unblocked it (all committed + pushed to fork/linux-port):
- `e2363cc` Scene bridge stage 1.5: after the lists-ready `0x13B`
  installs the `Proc_788520` park, send mission-select `0x208`
  `{MM092 index, 0}` (index scanned from Cache+0x450; observed 3).
  Cascade then runs natively: `State_78EBD0` -> `Proc_78D0E0` ->
  `0x2ED`/`State_790120` installs `Proc_78D3F0` -> its `0x273`
  staging sends (`State_746C40`) fire -> stages 4/5/7 complete.
- `a933c83` ScriptDatabase bounds-guard in `_48A7E0` (negative-id
  path indexed MethodsList unchecked; cascade sends aborted).

Remaining visual blocker: the presented frame still shows the menu
artwork sprite (`menu_bg_ram`) over the loaded mission. Native
teardown states are registered on HUD_SettingsMenu at @705A34+
(0x468->@702010, 0x469->@6FE7A0, 0x46A->@6FE7C0, 0x46B->@6FE7E0,
0x46C->@6FE800 [ported], 0x46D->@6FE820, 0x46E->@6FE840...), but
Helper_6CA2D0's Trig(0x46C/0x469) targets the HUD node whose
registered methods lack them port-side. Note @6FD660/@6FDA20 walk
**Common** params lists (+0xBC/+0xC8), not settings-node lists.
Next: census @702010 (0x468) and the @6FD660 tail (@5422D0/@8F3AA0
positioning), and resolve the dispatch target question.

### Script send dispatch after frame-order fix (2027-01-02)

`Scriptbaked::_48A7E0` now scans call-stack frames oldest-first
(`@0x48A8C7`) and, under `TOD_NATIVE_DISPATCH`, skips a frame that holds
none of the method's thread handlers (`@0x48A918`) instead of stopping
at it. That single difference is what kept every send whose continuation
frame sat above the method's own handler from ever running: with it, the
vehicle chain now completes its attach for every parked vehicle in
MM010:

```
INITHANDLED id=0x13A target=... (Vehicle01..05, vehicle_root(Model))
INITHANDLED id=0x13B target=... (Vehicle01..05, vehicle_root(Model))
VELTRACE enter13B node=... (AICtrl, vehicle_ai) parent=... (Vehicle0N, vehicle_root)
  parent48=... (MoveCtrl, car_move_ctrl, live=1)
```

`vehicle_ai::State_803B10` runs (it is what prints `VELTRACE enter13B`)
and fills the AICtrl's `params+0xFC` with the live `MoveCtrl` node, the
receiver every vehicle velocity store resolves. The stores themselves
(`VELTRACE pointvel off=0x1EC/0x1FC/...`) still never run: nothing sends
the AICtrl a driving command (`0x123`/`0x124`/`0x17E`/`0x17F` ...), so
the gap is no longer the attach or the dispatch, it is the traffic/
mission ownership that would issue those commands.

What the dispatch tallies mean (`TOD_SCRIPT_CENSUS` + `TOD_TRACE_INIT`):

- `handled` = the target's own thread had a frame matching the command.
- `started` = `_48A1B0` attached the thread for the first command of a
  state machine (`DISPATCHSTART started=1`, 11008 per 600 s ASan run).
- `methodPastEnd` / `noMethod` are *not* defects: they are the native
  "this type has no such method" answer. They are dominated by data
  scripts that have no methods at all (`Database_Particle_ID`,
  `database_structure_type`, `database_goodie_ID`,
  `database_unique_combo_sub_move`, `database_mission_condition_ID`
  register only `AddMember`s), so the init broadcast (0x13A/0x13B/0x161)
  legitimately finds nothing there and the ScriptsList fallback then
  reports `noScriptInfo`.
- `INITSTARTED` stays 0 because starting a script goes through
  `_48A1B0`, not through the `EntityType::ScriptsList` path that line
  logs.

600 s ASan run with the fix (`TOD_NATIVE_DISPATCH=1`, `TOD_TRACE_INIT=1`,
`TOD_TRACE_VEL=1`, `TOD_QUAD_TRACE=1`, `TOD_PROP_TRACE=1`): 0 ASan
reports. The remaining `noFrameMatch` cases are 10 sends to `Shell`
(`weapon_shell`) nodes whose frame holds `0x6287c3cf` while the method
wants `0x6287c3f0`, i.e. a handler-identity mismatch, not an order one.

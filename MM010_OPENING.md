# MM010 scripted opening investigation — 2026-12-18

Reference: `TOD-GOG.exe`, SHA-256
`84c2d453acd1c0a0c70e30401e7ddf5add02e39b3b1455ef2456338bdfc6ec30`.

## Map identity (item 1): no mismatch in the current build

A fresh title → New Game → MM010 run was stopped at mission frame 60 and the
whole scene graph walked. `Maps` contains 3,357 nodes and **999 model nodes**.
The Map09 branch alone has 3,317 nodes: `MAINMAP_Map09_Jungle` (256 nodes,
ID property **7**) and `SUBMAP01_Map09_Jungle` (3,059 nodes, ID property
**10**). The three loaded-block slots hold exactly
`MAINMAP_Map09_Jungle`, `SUBMAP01_Map09_Jungle` and `MM010_ErnestoCruz`.
MM010's award record polls `Mission_Map=7` and `Mission_SubMap=10`, the same
values. The draw census reaches `ChainLinkGate`, `GunTower` and
`Tent_Both_Open` at LOD 0, and the jungle is visible in the captured frame.

The earlier "Map01 branch, 46 nodes, zero models" census was taken before the
nested-dispatch and list-layout fixes. The other map branches (Map01, Map02,
…) are present as empty folder skeletons; only the loaded Map09 branch has
content. That is expected and is not evidence that the renderer walks the
wrong branch.

## Observed sequence

`START_MM010_ERNESTOS_DEATH_Trigger` reaches `Triggered=1`,
`ConditionsMet=1`, with one condition and 50 actions.
`Activate_ENABLE_SlideWires` resolves `Ernesto_SlideWires` and activates.
`Activate_TELEPORT_Player_to_SLIDEWIRE` resolves the authored marker and
calls `character_animation_ctrl::State_5112A0` with that marker and speed 1.
Thus the missing rope sequence is downstream of START, not a map identity
or rendering problem.

The separate `player_teleport` root has two actions, including
`Activate_CUTSCENE_uk_mm010_025_mc`. Its player-entry condition remains
`IsMet=0`, its root has `Triggered=0`, and its movie action has
`Activated=0`. The movie target resolves to `uk_mm010_025_mc_movie`.
Only the three startup movies reach `PlayWithStopEventAllocated` in these
runs. This establishes a trigger gate before movie playback; it does not
establish that the mission movie decoder or cutscene controller works.
Debugger frame shortening applies only to those first three startup movies.

## Confirmed blockers and changes

- `Trigger_Activate_PlayerModel::VmCall_7EBE70` was an unconditional failed
  resolver, leaving the Ernesto action's target null and `AllowActivate=0`.
  The GOG body at `0x7EBE70` calls the shared target and action-sound
  resolvers (`0x631940`, `0x632060`). Implemented that sequence; live state
  then shows a resolved PlayerCharacter, AllowActivate=1 and Activated=1.
- `VmCall_7EC260` was empty. `0x7EC170` is a model/texture-set application
  helper, not an unknown VM dispatcher: it reads Cache+0x420[Model], applies
  it to Common+0x84's animation child, and uses Character methods at
  `0x90B340` / `0x90B380` for texture sets. Implemented these existing APIs
  and the `0x7EC260` sound/AP/reactivate tail.
- `_48A7E0` leaves a synthetic "completed send" call-stack ref after a nested
  send that scheduled no continuation. `State_5112A0` is linear (no gate to
  resume at), so it returned before recording the marker or setting
  `teleporting_slidewire`. Synthetic refs are now tagged, and
  `ScriptThread::ConsumeSyntheticCallRef` lets that state consume exactly its
  own completed-send ref. Method-scheduled continuations are untouched, and
  the dispatcher's compatibility behaviour for other callers (needed by the
  title/menu input path) is unchanged. A regression test covers both cases.
  Result: `teleporting_slidewire=1` and `CachedActiveCtrl=SpecialMoveCtrl`
  without debugger patching.
- `character_animation_ctrl::Helper_50D2C0` passed a list handle where the
  port requires its address and omitted the controller value from indexed
  assignment. GOG `0x50D3CC..0x50D3EE` passes index, cursor and list.
  Corrected both operations to build the movement-controller table.
- Once that table became populated, weapon initialization's
  `Helper_615F40` followed native list-header indirections and crashed while
  reading controller slot 8. It now uses `ListType::ReadElementWord`.
- `camera_move_ctrl::State_4B42B0` dereferenced a null argument. The native
  caller (`character_special_Move_ctrl` @0x5F8DAC) sends -12 with null, so
  the port guards it instead of crashing.
- `Node::_88D230` walked a sibling chain containing a freed node during the
  wire movement (`SetWorldPos`). It now stops at a node that is not in the
  live registry, consistent with the port's other stale-link guards.
  With that guard the mission runs at least 180 frames, but a later run still
  crashed on a registered-but-stale child, so the underlying node lifetime
  bug is only mitigated, not fixed.

## HUD (item 2): sprites render-submitted, layout off-screen

An inventory of every `HUD_*` script at mission frame 60 shows the in-game
HUD roots enabled: `HUD_root` (HUD), `HUD_on_foot_root` (On_Foot_HUD),
`HUD_health_bar`, `HUD_radar`, `HUD_mission`, `HUD_objective`, `HUD_ammo_bar`,
`HUD_power_up`, `HUD_combo_root`, `HUD_tutorial`, etc. Only menu-page nodes
(`HUD_intermission`/`InterMission_HUD`, `HUD_menues`, `HUD_countdown`,
`HUD_health_trigger_watch`) carry the Disable bit, which is expected while
the menu page is closed.

The health-bar sprites are enabled with valid texture and size
(`HealthBar_fill_sprite` 90×16, brackets 8×32 and 32×32, opacity 255), and a
temporary trace confirmed they reach `Sprite::Render2D` and submit their
quads. Cache's HUD anchors are the native values
(`0x80=640`, `0x84=480`, `0x88=320`, `0x94=15`, `0x98=12`, `0x9C=800`), i.e. a
640×480 virtual HUD, and the virtual-HUD conversion is active. For the main
health bar those anchors compute an on-screen bottom-right layout
(`x≈595`, `y≈416` before conversion), yet no HUD element appears in the
frame; some duplicate bar instances do land outside the viewport
(e.g. center `(-43,610)`). So the remaining fault is not the layout formula
alone: presentation/compositing of the HUD quads (or which bar instance owns
the visible slots) is still unresolved. The temporary trace was removed.

## Player model (item 3)

Cache+0x420 (the character model list) is now populated. The ported block
(`init_cache::MegaProc71E280`, from GOG `0x7206FA..0x7208AF`) resizes the list
to Common+0x2D4 entries and assigns the `civil`, `ram` and
`default_character` entries from the `Characters` dictionary. With storage
present, the existing mission-specific registration (@0x648870, whose
`State_648860` clears entries by character id) fills the remaining slots:
the captured mission reports **32 entries**, and element 10 resolves to a
`database_model_resource(Model)`. The player animation child's model is
`/data/characters/ernesto/ernesto.model`, so the `Change_to_ERNESTO` action
completes. The rest of the `0x71E280..0x720C5D` chained fills remains
unported.

## Cutscene / player placement (item 4)

The wire movement now enters `SpecialMoveCtrl`: `Handler_5F8880` and
`Handler_5F7660` both run (2 entries each in the captured frames). The
subtree-refresh crash inside `Handler_5F7660`'s `SetWorldPos` was removed by
applying the world-to-local conversion and marking only the actor's own
quad-tree; child world matrices are recomputed from local transforms each
frame. The player still stays at the teleport marker
(`-515.7,-84.8,-2380.5` at frames 20-100), so the wire motion inputs are not
driving travel yet. The special controller's `+0x40/+0x44/+0x50/+0x54` words
are all zero. A hardware watchpoint shows `State_5112A0` storing the
teleport marker at `MoveCtrl+0x94` and no later writer overwriting it (the
zero seen in an earlier snapshot came from a different character's
`MoveCtrl`).

Skipping the bridge's movement block under GDB does not change the player's
position, so the bridge is not holding the player back. The decisive state
is the player's `MotionLayer` (`MoveCtrl`, PlayerCharacter+0x48): it reports
`playing=0`, `weight=0`, `playpos=0`, `crossblend=0`, and its
`CrossTargets[0].TargetAsset` is **null** at frame 20. Its `WorldEndPos` is
just the teleport marker. At the first `Handler_5F8880` entry the
`teleporting_slidewire` gate (`MoveCtrl+0xF8`) is 1, and by the second entry
it is 0; `Handler_5F7660` clears it in its Case12 tail. So no wire animation
is ever bound to the motion layer, and nothing advances the player.

The wire path is now known: the start marker is
`(-515.7,-83.6,-2380.5)`, `MM010_ErnestoCruz_Teleport_Room` is
`(-516.1,-140.0,-2216.3)`, and the `player_teleport` trigger lies between
them at `(-516.0,-104.5,-2289.9)`. A working slide would therefore enter the
cutscene trigger naturally.

The player animation dictionary (`PlayerAnims`, 731 nodes) does contain the
wire clips: `wire`, `wire_glide`, `wire_lift`, `wire_lift_into`,
`wire_lift_outof`, `slide`, and `slide_stop`. The motion layer's
`TargetAnimNode_1`/`TargetAnimNode_2` are both null and its cross target is
null, so the clips exist but no animation slot is bound to the layer. That
binding is engine-side and depends on the still-incomplete cache fills in
`MegaProc71E280`.

The `player_teleport` cutscene condition therefore stays false. Scene's
Linux bridge still places the player and drives fallback movement/camera,
while Character submits fallback locomotion poses.

## Remaining work

- Fill Cache+0x420 via `MegaProc71E280` and the character instantiation path,
  then verify the Ernesto hand-off.
- Correct the HUD layout/anchor so the health bar, radar and ammo widgets land
  inside the viewport.
- Drive the authored wire travel (attachment, hang/glide animation, release /
  fall event) instead of the bridge's manual placement, and then re-check the
  `player_teleport` cutscene.
- Remove the remaining bridge shims once the native script chain runs.

Generated evidence (not tracked): `build/verify-opening.log`,
`build/hud-fields-run.log`, `build/hud-enable-run.log`,
`build/sprite-trace2-run.log`, `build/opening-cache-reference.asm`,
`build/opening-move-list-reference.asm`, `build/handler5f8880.asm`.

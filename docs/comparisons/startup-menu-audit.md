# Startup and menu comparison — 2026-12-18

Scope: nonvisual comparison of Linux source/current port logs against static
TOD-GOG.exe disassembly. Original executable SHA-256:
84c2d453acd1c0a0c70e30401e7ddf5add02e39b3b1455ef2456338bdfc6ec30.
No original Windows runtime was available. This is a bounded audit, not a
successful paired runtime test. No new screenshots were taken for this audit.

## Findings

| Area | Evidence and difference | Status |
|---|---|---|
| Initial movies | Port log opens SCI vignette, deadline vignette, intro vignette in that order, each at 640x360/30 fps. IntroMain/Introcutscene_ctrl implement the script sequence. Log used debugger-shortened movies, so full duration, skip rules and audiovisual sync remain unverified. | Port sequence observed; full original equivalence unresolved |
| Movie audio | Linux Video_Linux selects video and drops other stream packets; BinkWrapper_Linux has no embedded audio mixer. Introcutscene_ctrl separately resolves `<name>_Sound`, allocates and plays companion sound, so embedded-audio omission alone does not prove silence. Need companion stream start/stop/PCM timing to establish parity. | Decoder limitation confirmed; audible result unresolved |
| Title-screen audio | Original 0x725A8B resolves StartScreenSound, 0x725ADC calls 0x4850B0 (allocate), 0x725B0C calls 0x485130 (volume/pitch), 0x725B24 calls 0x4850F0 (play). IntroMain.h Case2 retains a node placeholder and omits this allocation/play block while later running volume/stop tails. Calling that omission cosmetic in the source comment is misleading. | Confirmed missing behavior; high priority |
| Loading | LoadScreenInfo::Show displays the loading image and loading node; current Linux change holds presentation until SetupGameStartMenu enables background. This is a port-specific compensation, not proof the original uses the same synchronization. Loading duration, progress accuracy, and fade parity unresolved. | Known implementation difference |
| Main menu entries | Original builder 0x704D10..0x7053C5 and port SetupGameStartMenu have the same regular action sequence: 13 New Game, 15 Load Game, 9 Options, 16 Credits, 14 Quit. Optional cheat rows use 9/detail 6 and 14. | Static entry/action agreement |
| Navigation | Port implements one-row movement, wraparound, focus and confirm. Prior port runs exercised Up/Down/Enter. Original repeat delay, held keys, controller behavior and sound cues have not been paired against runtime. | Basic port behavior observed; detailed parity unresolved |
| New Game | Port dispatches action 13 and has previously loaded MM010_ErnestoCruz. Scene.cpp still uses mission-load/fade bridges. Opening cinematic, wire ride, progression and complete initial mission state are not established by the startup log. | Partial implementation/verification |
| Load Game | StartupOpen intercepts action 15. Replacement page scans Slot00..Slot09 on SAVE_SLOT_8 and calls RestoreSavePoint. This bypasses the original HUD page machinery; compatible save restoration has not been tested in this audit. | Replacement implementation; parity unresolved |
| Options | Action 9 is intercepted by StartupOpen. Replacement pages expose four volume channels, five fixed resolutions, SDL desktop fullscreen and keyboard Control rebinding. Settings use ~/.config/total-overdose/menu-settings.cfg (or XDG_CONFIG_HOME). Labels are hard-coded English. Original page helpers remain empty. | Confirmed reconstruction difference |
| Credits | Action 16 opens replacement scrolling text using Credits_pc_TextSlot. Unicode characters above 255 are replaced with '?'. This replaces the original view-all textbox path; timing and original formatting are unresolved. | Confirmed reconstruction difference |
| Quit | Action 14 opens replacement English Yes/No confirmation; Yes calls Platform::QuitGame. Exit mechanism exists; original confirmation default, cancellation and sound timing remain unresolved. | Replacement implementation |

## Source evidence

- TOD1/scripts/IntroMain.h: title handler Case2 and its fade/stop tail.
- TOD1/scripts/Introcutscene_ctrl.h: companion sound lookup/allocation/play.
- video/Video_Linux.cpp: OpenInput and NextFrame select video only.
- video/BinkWrapper_Linux.cpp: BinkState, movie timing and decode path.
- TOD1/scripts/HUD_SettingsMenu.h: SetupGameStartMenu entry builder.
- TOD1/scripts/HUD_intermission.h: Confirm, NavigateCore and empty helpers.
- TOD1/scripts/HUD_startup_pages.inc: replacement page builders, settings,
  credits conversion, load restore and quit action.
- Saved original disassembly: gog-main-menu-entry.asm,
  gog-main-menu-tail.asm, gog-title-audio.asm in this directory.
- Existing port run: /tmp/flash-fixed.log (three-frame intro override;
  SDL dummy audio, so not evidence of audible output).

## Recommended order

1. Restore the omitted title sound allocation/play block and verify companion
   sound PCM/start/stop events with the audio device active.
2. Compare native options/load/credits/quit builders and handlers to each
   replacement page, including localization and settings persistence.
3. Paired runtime event traces for full movie playback, skip, menu inputs and
   successful saved-game restoration; retain unresolved visual parity separately.

## MM010 follow-up, 2026-12-19

Runtime /tmp/mission-start-audit.log at mission update 120 establishes:
START_MM010_ERNESTOS_DEATH_Trigger has Triggered=1, ConditionsMet=1,
NumConditions=1 and NumActions=50. START is not simply absent.
The temporary wire bridge logs completion and explicitly forces player_teleport.
Its Activate_CUTSCENE_uk_mm010_025_mc is activated with Delay=0 and target
uk_mm010_025_mc_movie, but is parked in Local_7E2110 state 3.
GOG @7E217F branches to @7E2212 for nonpositive Delay, bypassing the timer
park at @7E21D9. The port incorrectly parked even zero-delay activations.
Corrected both initial and resumed gate-1 paths in Trigger_Activate_Cutscene.h;
tod_native build passes. Full playback and the remaining HUD/tutorial/wire
features still need runtime verification and implementation.

Correction: empty CutscenePlayer::SetCutscene/Play/Stop are not by themselves
proof of missing functionality. GOG SetCutscene @916F10 is also a no-op;
Play/Stop are annotated with shared no-op @883EC0. Do not replace them with
invented cinematic behavior. Follow the authored MoviePlayer/script path.

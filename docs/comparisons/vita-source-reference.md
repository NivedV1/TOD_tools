# TODVita source reference inspection

Input: /home/nived/Downloads/TODVita-src.zip (1060 entries), inspected after
extracting into /tmp/tod-vita-reference/TODVita-src-private-final.
No archive code or build scripts executed; no Vita code imported into the port.

## Relevant findings

- docs/ARCHITECTURE.md identifies exactly the same GOG SHA-256 as TOD-GOG.exe:
  84c2d453acd1c0a0c70e30401e7ddf5add02e39b3b1455ef2456338bdfc6ec30.
  Original function VAs therefore provide a shared reference.
- The implementation translates the original executable and its audio/video
  DLLs. It is not a source recreation of HUD_root, tutorial_ctrl or mission
  scripts. The generated game logic is absent from this archive and is produced
  locally by tools/recompiler/generate.py from the user's executable/DLLs.
- src/tod/bink_timing.cpp explicitly distinguishes silent Bink movies using
  external Diesel OGG audio from movies with internal audio. Around lines
  563–565 it discusses maintaining wall-clock synchronization after decode
  bursts. This supports auditing companion audio rather than assuming the
  port's missing embedded Bink audio explains silent mission cutscenes.
- src/tod/language.cpp/.h and tools/difftest/language_test.cpp cover localized
  cutscene path resolution. Fixtures explicitly use uk_mm010_010_mc movie
  voice paths and fallback to English. These are useful asset-resolution
  examples; the fixtures alone do not prove our mission chooses the right movie.
- src/tod/input_bridge.cpp maps original cutscene_fast_fwd and tutorial_skip
  actions. Preserve the original named actions when checking input dispatch.
- tools/difftest/difftest.py extracts translated sub_<VA> code and compares
  execution against original x86 using Unicorn. This is a useful model for
  targeted state/branch testing; it does not directly verify our C++ engine.
- LICENSE is MIT, copyright 2026 a.ndelo. Preserve attribution if code is
  subsequently copied. No code was copied during this inspection.

## Application to current work

1. Use the original executable (or targeted generated functions) to recover
   missing HUD mode handlers and cutscene/timer branches; do not assume empty
   source methods differ from original code.
2. Follow mission movie activation, companion OGG stream selection and normal
   completion events together. Repairing Local_7E2110's zero-delay branch only
   restores entry into execution; it has not yet restored movie playback.
3. Check tutorial input against named actions rather than standalone UI text.
4. Compare rope-slide animation and events with original translated logic;
   marker interpolation in Scene.cpp is a temporary bridge, not original logic.

Limit: archive documentation makes runtime claims which were not independently
verified here. No Vita build, original-game run or new Linux feature verification
was performed during this source inspection.

## Follow-up runtime check

With the zero-delay branch correction already built, the longer run
/tmp/mission-full-check.log opens
/data/cutsequences/cutsequence_final/uk_mm010_025_mc/uk_mm010_025_mc_pc_lores.bik.
This establishes mission cutscene activation beyond simply reaching the
execution handler. It does not establish playback completion, companion audio,
the earlier uk_mm010_010_mc opening, or correct post-movie HUD/tutorial state.
At the sampled point HUD is disabled while the movie controller is live;
forcing it visible at that point would not establish correct gameplay HUD logic.

## Additional fixes under verification

- TruthType::MakeFromString wrote one byte into a word-sized script value.
  It now writes canonical full-word 0/1; new step8 regressions prefill upper
  bytes and verify both true and false parsing. Regression suite: zero failures.
  This does not yet prove all malformed fragment truth values are corrected.
- A subsequent mission run faulted at Node::GetWorldMatrix(0x80000000), traced
  through Tracking_Ctrl -> Track::UpdateTracking -> UpdateTracking_Sample.
  Track's mixed script argument buffer incorrectly converted the entity and
  integer slots from float values. They now decode as raw words with memcpy.
  Original GOG @9240B0 confirms direct word loads at argument offsets +4/+C;
  no numeric conversion occurs. tod_native and step8_tests build successfully.

Combined-fix run /tmp/mission-full-check.log reached the 120-mission-update
snapshot without the previous track-pointer crash. Sampled uk_mm010_025_mc
Playing_now is now 0 (previously 1048576), but Sound_ready=0, Video_ready=0,
waiting_for_allocation=1. The movie has opened for allocation, not demonstrated
playback. HUD component references other than InterMissionHUD remain null.
These are remaining blockers, not completed features. No launcher update was
made for this combined-fix run.

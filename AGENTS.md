# AGENTS.md — instructions for AI agents working on this repo

## Reference binary: use `TOD-GOG.exe`

From 2026-12-13 on, the reference exe for all disassembly / REA /
address work in this repo is **`TOD-GOG.exe`** (repo root, gitignored,
6,860,800 bytes, SHA-256
`84c2d453acd1c0a0c70e30401e7ddf5add02e39b3b1455ef2456338bdfc6ec30`).
It supersedes the old `TOD_full.exe` / `unpacked_no_dvd/TOD.exe`
RELOADED dump (`d0335df0…ffab1`) — do not use that image for new work
unless a task explicitly needs the SecuROM slot-table behaviour it
still carries.

The two are the same 2005 build (identical PE timestamp `0x4308B92F`,
ImageBase `0x400000`, entry RVA `0x5536C0`, imports, `.data`, `.rsrc`),
so existing VAs stay valid, with these exceptions:

- SecuROM is stripped in GOG: no `.securom`/`.init`/second-`.text`
  sections at `0xA70000`+ (only `.reloc` there), no slot table, no
  `jmp *[0x12Axxxx]` thunks (2,058 in the old dump).
- At former thunk sites the real function body now sits in place at
  the thunk VA itself (e.g. `0x722810`), not at the runtime-patched
  slot target (e.g. `0x418750` in the old dump).
- GOG has relocations (`Characteristics 0x10E`, `.reloc` RVA
  `0x670000`) and a live CodeView debug dir
  (`E:\Develop\KapowSystems\TOD1\Main\MASTER Baked\KapowSystems.pdb`),
  both zeroed/stripped in the old dump.

## GitHub remotes: only work in the fork, never upstream

This checkout has two GitHub remotes:

- `origin` = `Michael0ne/TOD_tools` — the original/upstream repo. **Read-only
  for agents: never create pull requests, issues, or comments there.**
- `fork` = `NivedV1/TOD_tools` — the repo owner's fork. **All branches, PRs,
  and issues go here, and nowhere else.**

Default PR setup unless the owner says otherwise: `--repo NivedV1/TOD_tools`,
head = the working branch, base = `linux-port`. Push branches to `fork` only;
never push to `origin`.

## Commit and PR descriptions: say what each function is for

When writing a commit message or PR description that mentions changed
functions, add a short section describing what each function is used for —
its role in the engine/game, when it runs, and what it operates on — not
just what changed in it. One or two sentences per function is enough.
For example:

```
Node::_88D230(a1)
  Purpose: recursively marks a subtree's nodes for quad-tree refresh
  (sets HasQuadTree/dirty bits, then re-runs AuxQuadTree::_8A3320).
  Called from Character::Instantiate for the character's children.
```

Apply the same habit to comments on newly added functions in code:
state the function's purpose, not only its provenance address.

## Headless verification: skip the intro movies with GDB

For screenshot/log verification runs against the real engine/assets, do
not wait through the full intro cutscenes. Shorten them debugger-side
only (nothing committed, nothing on disk): launch `tod_native` under
GDB with a breakpoint on `MoviePlayer::PlayWithStopEventAllocated`
that sets the Bink handle's reported frame count to 3:

```
set pagination off
set confirm off
break MoviePlayer::PlayWithStopEventAllocated
commands
silent
if MoviePlayer::BinkHandle != 0
  set MoviePlayer::BinkHandle->Frames = 3
end
continue
end
run
```

Run it as `gdb -batch -x <script> --args ./build/tod_native --engine`
in the background, then poll the log for `end of stream` (3 hits =
all intros skipped, ~7s instead of ~3min).

`PlayWithStopEventAllocated` runs each time a cutscene movie starts
(the `playwithstopevent_allocated` script method). With `Frames = 3` the
player hits end-of-stream after ~3 frames and fires its normal stop
events, so the scripted sequence still runs in order — SCI intro →
deadline vignette → game intro → original title screen — just without
waiting through the footage (~60s saved per cycle).

Typical flow: run under Xvfb with Mesa software OpenGL
(`DISPLAY=:99 SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1 tod_native
--engine` from the game-data dir), apply the breakpoint, poll the log
for `end of stream`, `xdotool` Enter to confirm, and capture with
ImageMagick (`import -window root`) before/after. The breakpoint poke
is test-only: never bake frame-shortening into shipped code, so real
runs still play the full intros.

## Windows-side help: always a tickable checklist

When a task genuinely needs the Windows/original-exe side (runtime
dumps, native watchpoints, anything only the Windows session can
do), write it as a checkbox list (`- [ ]`) in the reply **and** in
the relevant checklist file (e.g. `MENU_DUMP_CHECKLIST.md`), one
item per function/task with the exact VA, thunk slot, callers and
questions to answer — so each item can be ticked off (`- [x]`) when
finished and the list itself tracks what remains. Update the file's
checkboxes as items complete; don't bury Windows asks inside prose.

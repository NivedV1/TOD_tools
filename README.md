# TOD Tools

## Linux map viewer

With Zenity installed and the Linux build configured, run

```sh
cmake --build build --target tod_native
./map-viewer
```

Select a section and click **Explore**. The launcher looks for the game in
`../Tod_recomp/Program Files/Eidos/Total Overdose` and otherwise opens a
folder picker. You can also run `./map-viewer "/path/to/Total Overdose"`
with the folder containing the original archives.

Fly with **WASD**, look with the **mouse** or **arrow keys**, and use **E/Q**
to rise or descend. Hold **Left Shift** for speed or **Left Ctrl** for precision.
The overlay shows world X/Y/Z and facing in degrees. Yaw starts at +Z and
increases toward +X. Positive pitch points up. Press **H** to hide or show it.
**R** resets the view. **Esc** closes the current engine process and returns to
the map list.

Each section loads its parent map and one submap. Gameplay scripts are paused,
so mission objects and scripted effects may be missing. Starting positions are
estimated from model locations. If the view is obstructed, fly up or through it.

## Summary

TOD Tools - this is a reverse engineered engine and game code project for Total Overdose and possibly, other games that use this version of Kapow Engine.
Original game & engine are by Deadline Games. You MUST own a game copy to use these tools.

There are 3 'subprojects' you can see:

* TOD1 - reverse engineered game and engine;
* debugmenu - everything for debugging an engine;
* restools - a tool to "view and sometimes extract" some game assets.

## Current state

After compilation using 'Release DLL' or 'Debug DLL' you get 'dinput8.dll' file that can be put against game EXE without touching original game code - this makes possible to call original game functions inside your plugin or inside this DLL.
When compiling using 'Release EXE' or 'Debug EXE' you get 'TOD1.exe' file that's intent is to replace actual game EXE and be used instead.

## Progress

A complete inventory of decompilation TODO markers lives in [PROGRESS.md](PROGRESS.md).
As of the 2026-12-09 update there are **372 TODO lines** across 346 `.cpp`/`.h`
files (excluding build directories and `ThirdParty/`), 307 of them in the
generated script-class headers under `TOD1/scripts/`, and **zero
`#pragma message(TODO_IMPLEMENTATION)` sites remain**. The core regression
suite (`step8_tests`, 49 checks) builds, links and passes with 0 failures.

### Native Linux port

The `linux-port` branch on the `NivedV1/TOD_tools` fork adds a native Linux platform
layer (SDL2, OpenGL, POSIX filesystem, FFmpeg video/audio) and a CMake build:

- M0 (tooling + source↔binary map) complete.
- M1–M5 in progress: platform-neutral sources compile, `tod_native` initializes the
  engine and plays the intro Bink FMV, assets parse natively, and scene geometry
  submission works for `MockupBox` nodes.
- M6 (full game loop playable) not started.

Step-by-step status is tracked in the sibling `tod-recomp` dashboard's
`LINUX_PORT_STEPS.md` (read-only from this repository).

### Step 8 — REA-verified TODO fixes

Small, testable TODOs are being worked through first. Each corrected function is
validated against Ghidra pseudocode from the unpacked reference EXE and carries an
REA evidence ID in the source:

- `DataType::ParseFloatNumberString` — restored the consumed-character count and
  corrected float assembly (`ev_ce7d4eea...` @ `0x8628C0`).
- `Math::RoundWeird` — reinterpreted IEEE-754 bits instead of casting the value;
  it is a fast natural-log approximation (`ev_c388e9c6...` @ `0x465DA0`).
- `ConfigVariables::GetParamValueVector*` — five bounds-check TODOs fixed: token
  parsing now stops at the destination's component count and uses a NUL-terminated
  delimiter string (with a canary regression test).
- `FileBuffer::OpenZip` — the EOCD byte-array TODO is now a typed, tested
  `ZipEndOfCentralDirectory::Parse` helper (`ev_77660841...` @ `0x419100`).
- `Utils` namespace — legacy TODO resolved after REA confirmed `generic_crc32` is
  bit-for-bit correct (`ev_2882d7ef...` @ `0x465840`); added a reference CRC test.
- `MeshBuffer::FillFromMesh` — the "fill max coords" TODO is now implemented via a
  testable `Math::FinalizeMeshBounds` helper (`ev_afde0301...` @ `0x461090`).
- `DataType::CopyValue` — fixed a byte/dword mismatch that copied only a quarter of
  the requested data; now copies `size` DWORDs with overlap-safe direction
  (`ev_df719c66...` @ `0x4893C0`).
- `ScriptDatabase::AddProperty` — resolved the signedness TODO using the same evidence.
- `StreamedSoundBuffer::SetPan` — the two pan TODOs were replaced with a testable
  `Math::PanFromLinearAmplitude` helper implementing the native `log10(pan) * 20`
  conversion (`ev_bb829087...` @ `0x4435C0`).
- `SystemSubAllocator::GetMemoryReserved` / `StackBasedSubAllocator::stub9` —
  confirmed void/0-returning native bodies (`ev_a6b34bcc...`, `ev_de5e87a0...`).
- `GfxInternal::_41F8F0`, `BuiltinType::GetSoundRenderer`, `FileBuffer::OpenZip`, and
  the `hook()` short-jump path — stale markers resolved or implemented.

Regression tests live in `tests/step8_tests.cpp` and build with the `step8_tests`
CMake target; all 49 checks currently pass.

# Q/A

* Is this project a cheat for the game of some sort?
  * No, the goal of this project is completely different, see summary. For 'how to use cheats' see wiki page.
* Are there any tools to extract game assets?
  * To convert and unpack 'NAZ' archives use 'naztozip' tool by 'CTPAX-X Team' (included in this project). Once unpacked, a 'restools' program can be used to read and extract some assets. Right now, there is ability to read '.main' files that are assets blocks essentially, and extract assets contained.
* Is this modified RenderWare?
  * No, this is completely different engine.
* Can it be built for Linux/PS2/Xbox/etc.?
  * Of course! See the appropriate section of this README for more information.

# Current TODO list (important at top):

* Implementation for MemoryAllocators classes.
* Implementation for AssetBlocks.
* Implementation for loading scripts.
* Implementation for loading resources natively.
* Implementation for rendering with DirectX 9.
* Implementation for game logic.
* Much much more, see 'TODO' scattered all around the source code.

# Building

## Dependencies

* DirectX 9 SDK (set your environment variable 'DXSDK_DIR' to point to SDK directory). (deprecated and will be removed in near future)
* DirectXMath (included).
* libvorbis 1.1.0 (included).
* libogg 1.1.2 (included).
* libpng 1.0.5 (included).

Included libraries can be found under 'TOD_tools\ThirdParty'.

## Building for Windows

I use Visual Studio 2022 (17.0.0) to build this project for Windows.
It's always a good idea to re-compile provided third party libraries under your specific machine and link against them when compiling the rest.
After the build a batch file is executed to copy output file into game directory (updateHookFile.bat), you should edit this batch file to replace game path to where your actual game is. Please, do not rely on this batch file too much, because it will be removed in near future, once cmake/premake project generation is implemented.

## Building for Linux/PS2/etc...

If you want to build for Linux/PS2/Xbox/PS5/etc, then you can't do that right away without tinkering with code. As stated in comments (see contibuting section below), a good idea would be to wrap platform-specific code with ifdef's 'PLATFORM_<platform>'.

Check these classes: 'File', 'Window', 'GfxInternal' ('GfxInternal_Dx9' is an abstraction for DirectX 9 code, so use 'GfxInternal_OGL' for OpenGL related stuff).

The provided files only include Visual Studio-specific "solution" file that is used to build the project. In some near future, it will be replaced with premake/cmake configuration files to build project for your build environment.

# Contributing

Check 'stdafx' header file for comments about how to write code.
Also, join my discord server if you have any questions or suggestions: https://discord.gg/RvUpHDVTct

# License

All third party libraries come with their license included in appropriate header files, I do not own any rights to these libraries.
I do not own any copyrights to original game code, this project code is not 100% accurate but aims to be so.

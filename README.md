# Potreby: Native 2D Arcade Fighting Game

> A C++20 2D arcade fighting game with native Windows (Win32/GDI+) and Linux (X11) hosts, a 29-fighter roster and deterministic round-based combat.

**English** · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

![Potreby demo preview — Illidia vs Blob](POTREBY_Impact_03_Illidia_vs_Blob.gif)

## Features

- Native Windows desktop host (Win32/GDI+) and native Linux desktop host (X11), both built from C++20 game code.
- Windows Best-of-3 series: every round begins with a fresh eight-cell plan; first to two round wins takes the match.
- 29 named fighters in the roster catalog. The 30th roster slot is reserved and is not selectable.
- 15 added fighter entries have pose-atlas material; the original 14 use the portrait atlas and vector/procedural fallbacks while animation work continues.
- Round planning uses eight action slots per fighter: Hand, Foot and Guard.
- Combat simulation follows a fixed 60 Hz timing contract.
- Fighter data, arena definitions and sprite/resource manifests are versioned with the source.

## Project status

**Native Windows target included.** The `windows/` CMake project builds a standalone Win32/GDI+ application from the shared procedural combat engine, fighter-motion rig and versioned fighter/arena manifests. The Windows workflow builds with MSVC, runs headless regression tests and produces a portable ZIP artifact. The Linux host remains a native X11 application.

The Windows renderer uses deterministic procedural skeletal poses; the repository's pose atlases are reference artwork, not complete artist-authored frame-by-frame action sheets. Online PvP, rollback networking and spectator mode are not included. macOS is not a supported target.

## Requirements

**Windows:** Windows 10/11 x64, Visual Studio 2022 with Desktop development with C++, CMake 3.20+ and Python 3.10+.

**Linux:** Linux x86_64 with X11, a C++20 compiler, CMake 3.20+, X11/libpng development packages and Python 3. FFplay is optional for the Linux soundtrack player.

On Debian or Ubuntu, Linux dependencies can be installed with:

~~~bash
sudo apt update
sudo apt install build-essential cmake libx11-dev libpng-dev python3
~~~

## Quick start

Clone the repository:

~~~bash
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby
~~~

On Linux, run `bash run-potreby.sh` from an X11 desktop session.

On Windows, open Developer PowerShell for Visual Studio 2022 and run:

~~~powershell
cmake -S windows -B build/windows -A x64 -DBUILD_TESTING=ON
cmake --build build/windows --config Release --parallel
ctest --test-dir build/windows -C Release --output-on-failure
.\\build\\windows\\Release\\Potreby.exe
~~~

See [Windows build and gameplay instructions](windows/README.md) for controls, self-tests and portable ZIP packaging.

## Build and test

The Linux host uses the root CMake project; the Windows host has its own CMake entry point under `windows/`. Both register headless combat tests. For Windows, also run the MSVC workflow and inspect its artifact before treating a ZIP as a release build. For Linux, run the root CMake and project-data validation commands shown below.

## Controls

See the [Potreby 0.4.0 controls guide](02-Current-Source/v0.4.0/docs/controls.md) for menu navigation, fighter and arena selection, the eight-slot round plan, and in-match controls.

## Project layout

| Path | Purpose |
|---|---|
| 02-Current-Source/v0.4.0/ | Active native game source, fighter data, assets and product documentation |
| docs/ | Repository-level architecture and project documentation |
| tests/ | Native and project-level tests |
| tools/ | Data, asset and release utilities |
| run-potreby.sh | Configure, build and launch the Linux application |

## FAQ

### Does Potreby run on Windows or macOS?

Yes on Windows 10/11 x64 through the native Win32/GDI+ host in `windows/`, and on Linux x86_64 through the X11 host. macOS is not currently supported.

### Is the game finished?

The Windows native host, eight-cell planning loop and deterministic round engine are implemented. Fighter animation coverage, balance tuning and broader playtesting remain ongoing; the pose atlas is not a complete library of hand-authored attack frames.

### Are all 29 fighters fully animated?

No. The roster catalog contains 29 named entries. Fifteen added fighters have pose-atlas material; the original fourteen use portrait-atlas and vector/procedural fallbacks. A roster entry is not a claim that its complete animation set is finished.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). For security-related reports, follow [SECURITY.md](SECURITY.md).

## License

Potreby is distributed under the [Apache License 2.0](LICENSE). Character art, fonts, music, sound and other third-party assets may have separate rights or license terms; verify them before redistribution.

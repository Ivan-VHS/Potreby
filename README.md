# Potreby: Native 2D Arcade Fighting Game

> **Project Atlas:** [Interactive module explorer](PROJECT_ATLAS.html) · [Architecture map](PROJECT_ATLAS.md)


<p align="center"><strong>A native tactical fighting-game prototype with a 29-fighter roster.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

**English** · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

![Potreby demo preview — Illidia vs Blob](POTREBY_Impact_03_Illidia_vs_Blob.gif)

## Features

- Native Windows desktop host (Win32/GDI+) and native Linux desktop host (X11), both built from C++20 game code.
- Windows Best-of-3 series: every round begins with a fresh eight-cell plan; first to two round wins takes the match.
- 29 named fighters in the roster catalog. The 30th roster slot is reserved and is not selectable.
- 15 added fighter entries have pose-atlas material; the original 14 use the portrait atlas and vector/procedural fallbacks while animation work continues.
- Round planning uses eight action slots per fighter: Hand, Foot and Guard.
- Combat simulation follows a fixed 60 Hz timing contract.
- Authored fighter signature routes and low-health desperation routes reuse the same Hand/Foot/Guard plan; no extra buttons or cells are added.
- Fighter data, arena definitions and sprite/resource manifests are versioned with the source.

## Project status

**Unified native build.** Windows 10/11 x64 and Linux/X11 are selected by the same repository-root CMake project. The Win32/GDI+ host shares the active C++20 combat engine, fighter-motion rig, versioned roster and arena manifests; platform-specific code stays inside its host adapter. The Windows CI builds the complete root project, runs native and repository tests, validates the executable and creates a portable ZIP.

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
cmake -S . -B build/windows -A x64 -DBUILD_TESTING=ON
cmake --build build/windows --config Release --parallel
ctest --test-dir build/windows -C Release --output-on-failure
.\\build\\windows\\bin\\Release\\Potreby.exe
cpack --config build/windows/CPackConfig.cmake -C Release -B build/windows
~~~

See the [integrated Windows build guide](02-Current-Source/v0.4.0/docs/windows-build.md) for controls, assets, tests and portable ZIP packaging.

## Build and test

Both native hosts use the root CMake entry point: `cmake -S . -B build`. CMake selects Win32/GDI+ on Windows and X11 on Linux while keeping combat, fighter-motion, roster and arena data shared. Run CTest on the selected platform; the Windows workflow additionally assembles and uploads the portable ZIP.

## Controls

See the [Potreby controls guide](02-Current-Source/v0.4.0/docs/controls.md) and the [Windows build guide](02-Current-Source/v0.4.0/docs/windows-build.md) for menu navigation, fighter and arena selection, the eight-slot round plan, and in-match controls.

## Project layout

| Path | Purpose |
|---|---|
| 02-Current-Source/v0.4.0/ | Active native game source, Win32/X11 hosts, fighter data, shared assets and product documentation |
| 02-Current-Source/v0.4.0/docs/windows-build.md | Integrated Windows build, controls and packaging guide |
| docs/ | Repository-level architecture and project documentation |
| tests/ | Native and project-level tests |
| tools/ | Data, asset and release utilities |
| run-potreby.sh | Configure, build and launch the Linux application |

## Import the six soundtrack files

The native music player uses six finished MP3 themes. The original media remains separately supplied rather than being added to the source tree or public release package. After obtaining the soundtrack asset pack, import its `Audio/MP3` directory into a source checkout:

```sh
python tools/install_potreby_music_assets.py \
  --repo-root . \
  --source-dir /path/to/Potreby-Music-Theme-Integration/Audio/MP3
```

The importer validates all six filenames, sizes and SHA-256 digests against `Manifests/audio-source-library.v1.json`, refuses conflicting files and is safe to run again. It does not transcode or rename the MP3 files. Install FFmpeg (including `ffplay`) before launching the game; press `F10` to toggle music.

## Release package

### Does Potreby run on Windows or macOS?

Yes. Windows 10/11 x64 uses the native Win32/GDI+ host and Linux x86_64 uses the native X11 host; both are built from the repository root. macOS is not currently supported.

### Is the game finished?

The Windows native host, eight-cell planning loop and deterministic round engine are implemented. Fighter animation coverage, balance tuning and broader playtesting remain ongoing; the pose atlas is not a complete library of hand-authored attack frames.

### Are all 29 fighters fully animated?

No. The roster catalog contains 29 named entries. Fifteen added fighters have pose-atlas material; the original fourteen use portrait-atlas and vector/procedural fallbacks. A roster entry is not a claim that its complete animation set is finished.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). For security-related reports, follow [SECURITY.md](SECURITY.md).

## License

Potreby is distributed under the [Apache License 2.0](LICENSE). Character art, fonts, music, sound and other third-party assets may have separate rights or license terms; verify them before redistribution.

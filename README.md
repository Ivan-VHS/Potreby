# Potreby: Native C++20 2D Fighting Game for Linux and Windows

> An open-source 2D tactical fighting game with 29 selectable fighters, nine arenas, eight-cell action planning, deterministic 60 Hz combat, and native Linux/X11 and Windows x64 hosts.

**English** · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

![Potreby demo preview — Illidia vs Blob](POTREBY_Impact_03_Illidia_vs_Blob.gif)

## Features

- Native Linux/X11 application built with C++20, CMake and libpng.
- Native Windows x64 application built with C++20 and Win32/GDI; no X11, SDL, browser, Python, or separate Visual C++ runtime is required to run the Windows executable.
- 29 named fighters in the roster catalog. The 30th roster slot is reserved and is not selectable.
- 15 added fighter entries have pose-atlas material; the original 14 use the portrait atlas and vector/procedural fallbacks while animation work continues.
- Round planning uses eight action slots per fighter: Hand, Foot and Guard.
- Combat simulation follows a fixed 60 Hz timing contract, with fifteen procedural decision phases per action cell.
- Matches use a best-of-three series: the first fighter to two round wins takes the match.
- Fighter data, arena definitions and sprite/resource manifests are versioned with the source.

## Project status

**Prototype.** The repository records 29 named fighters, but that does not mean every fighter has a finished frame-by-frame animation set. Pose-atlas coverage and the original portrait/vector fallback path are both represented in the current content. Animation completion, combat tuning and broader gameplay validation remain in progress.

The existing Linux/X11 host remains supported. A separate native Win32/GDI host and Windows x64 CMake packaging path are included; the Windows workflow builds the executable, runs the portable combat/motion/series tests, and publishes a ZIP artifact. macOS is not a supported target. Online PvP, rollback networking and spectator mode are not represented as released features.

## Windows x64

The Windows build produces a native `Potreby.exe` with a Win32/GDI renderer. It
shares the deterministic C++ combat runtime and 29-fighter motion library with
the Linux build and does not need external graphics libraries.

Requirements: Windows 10/11 x64, Visual Studio 2022 with the Desktop development
with C++ workload, and CMake 3.20 or newer.

~~~powershell
cmake -S . -B build -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure --no-tests=error
cpack --config build/CPackConfig.cmake -C Release
~~~

Run `build/bin/Release/potreby.exe`. The package is
`Potreby-0.4.0-Windows-x64.zip`. See
[Windows build and game controls](02-Current-Source/v0.4.0/docs/windows.md).

## Requirements

- Linux x86_64 with an X11 desktop session.
- A C++20 compiler and CMake 3.20 or newer.
- X11 and libpng development packages.
- Python 3 for asset assembly and project-data validation.
- FFplay from FFmpeg is optional and is used for local soundtrack playback when available.

On Debian or Ubuntu, the build dependencies can be installed with:

~~~bash
sudo apt update
sudo apt install build-essential cmake libx11-dev libpng-dev python3
~~~

Package names may differ on other Linux distributions.

## Quick start

~~~bash
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby
bash run-potreby.sh
~~~

The launcher configures the CMake build, compiles the native game and starts the resulting application. The game requires an available X11 display.

## Build and test

Configure and build the project:

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
~~~

Run the registered native tests and validate the versioned project data:

~~~bash
ctest --test-dir build --output-on-failure --no-tests=error
python3 tools/validate_data.py
~~~

These commands run the repository's local verification suite. GitHub Actions workflows are currently absent; no remote CI pass is implied.

## Controls

See the [Potreby 0.4.0 controls guide](02-Current-Source/v0.4.0/docs/controls.md) for Linux/X11, and the [Windows build and controls guide](02-Current-Source/v0.4.0/docs/windows.md) for Win32 keyboard controls.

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

Potreby has native Linux/X11 and Windows x64 hosts. macOS is not currently supported.

### Is the game finished?

No. Potreby is a prototype. Fighter presentation, animation coverage, combat tuning and gameplay validation are still being developed.

### Are all 29 fighters fully animated?

No. The roster catalog contains 29 named entries. Fifteen added fighters have pose-atlas material; the original fourteen use portrait-atlas and vector/procedural fallbacks. A roster entry is not a claim that its complete animation set is finished.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). For security-related reports, follow [SECURITY.md](SECURITY.md).

## License

Potreby is distributed under the [Apache License 2.0](LICENSE). Character art, fonts, music, sound and other third-party assets may have separate rights or license terms; verify them before redistribution.

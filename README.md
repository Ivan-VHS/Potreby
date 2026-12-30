# Potreby: Native C++20 Tactical 2D Fighting Game

> A native 2D arcade-style fighting game for Linux x86_64 and Windows 10/11 x64, with a 29-fighter roster and fully procedural, round-based combat.

**English** · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

![Potreby demo preview — Illidia vs Blob](POTREBY_Impact_03_Illidia_vs_Blob.gif)

## Features

- Native Linux application built with C++20, CMake and X11; native Windows 10/11 x64 application built with Win32 and GDI+. No browser, emulator or cloud service is required.
- 29 named fighters in the roster catalog. The 30th roster slot is reserved and is not selectable.
- 15 added fighter entries have pose-atlas material; the original 14 use the portrait atlas and vector/procedural fallbacks while animation work continues.
- Before each round, both sides commit to exactly eight ordered cells, each set to Hand, Foot or Guard.
- Once plans are locked, the full round resolves automatically in a deterministic 60 Hz simulation. No manual movement or attacks are accepted during resolution.
- Fighter data, arena definitions and sprite/resource manifests are versioned with the source.

## Project status

**Prototype.** The repository records 29 named fighters, but that does not mean every fighter has a finished frame-by-frame animation set. Pose-atlas coverage and the original portrait/vector fallback path are both represented in the current content. Animation completion, combat tuning and broader gameplay validation remain in progress.

Linux x86_64/X11 and Windows 10/11 x64 are the supported desktop targets. The Windows host uses the shared deterministic combat core and its own native Win32/GDI+ renderer. macOS, online PvP, rollback networking and spectator mode are not represented as released features.

## Requirements

- Linux: x86_64 with an X11 desktop session, a C++20 compiler, CMake 3.20+, X11/libpng development packages and Python 3.
- Windows: Windows 10/11 x64, Visual Studio 2022 C++ Desktop workload (or another C++20 toolchain), CMake 3.20+ and Python 3.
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

On Linux, the launcher configures the CMake build and starts the X11 application. On Windows, build the native Win32 application with the commands below.

## Windows build

On Windows 10/11 x64 with Visual Studio 2022 C++ tools, CMake 3.20+ and Python 3:

~~~powershell
cmake -S . -B build-win -A x64 -DBUILD_TESTING=ON
cmake --build build-win --config Release --parallel
ctest --test-dir build-win -C Release --output-on-failure --no-tests=error
.\build-win\bin\potreby.exe
~~~

See [Windows build and gameplay notes](02-Current-Source/v0.4.0/docs/WINDOWS_BUILD.md). The Windows Actions workflow creates a portable x64 ZIP; it is not code-signed.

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

The Windows GitHub Actions workflow configures the native x64 target, builds Release, runs CTest and the deterministic executable self-test, validates project data and publishes a portable ZIP artifact. A workflow definition is not evidence of a green run; check the commit's Actions result.

## Controls

See the [Potreby 0.4.0 controls guide](02-Current-Source/v0.4.0/docs/controls.md) for menu navigation, fighter and arena selection, and the eight-slot round plan. After both plans are locked, combat resolves automatically; only pause/resume remains available.

## Project layout

| Path | Purpose |
|---|---|
| 02-Current-Source/v0.4.0/ | Active native game source, fighter data, assets and product documentation |
| docs/ | Repository-level architecture and project documentation |
| tests/ | Native and project-level tests |
| tools/ | Data, asset and release utilities |
| run-potreby.sh | Configure, build and launch the Linux application |

## FAQ

### Does Potreby run on Windows?

Yes. The Windows edition is a native Win32/GDI+ x64 application. Build it with CMake or download the ZIP artifact from a successful Windows Actions run. macOS is not a supported target.

### Is the game finished?

No. Potreby is a prototype. Fighter presentation, animation coverage, combat tuning and gameplay validation are still being developed.

### Are all 29 fighters fully animated?

No. The roster catalog contains 29 named entries. Fifteen added fighters have pose-atlas material; the original fourteen use portrait-atlas and vector/procedural fallbacks. A roster entry is not a claim that its complete animation set is finished.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). For security-related reports, follow [SECURITY.md](SECURITY.md).

## License

Potreby is distributed under the [Apache License 2.0](LICENSE). Character art, fonts, music, sound and other third-party assets may have separate rights or license terms; verify them before redistribution.

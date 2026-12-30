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

**Explore:** [Sprite animation contract](02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md) · [Fighter roster](02-Current-Source/v0.4.0/assets/fighters/fighter_roster_30.json) · [Releases](https://github.com/Ivan-VHS/Potreby/releases) · [License](LICENSE)
## Repository Atlas

A generated map of the product surfaces, module roots, architecture registries, entry points, tests and CI delivery paths.

Run `python tools/repository_atlas.py` to create `ATLAS.html` (interactive dashboard) and `ATLAS.md` (GitHub-renderable map). Run `python tools/repository_atlas.py --check` to validate discovered architecture JSON files.

The **Repository Atlas** GitHub Actions workflow publishes both reports as a downloadable artifact on pushes to `main`; it can also be started manually from Actions.

## Visual help and quick reference

Open the [Visual Help Atlas](VISUAL_HELP_ATLAS.md) for a compact project overview, the relevant visual reference or screenshot, a workflow diagram, first steps, and troubleshooting links.


## Product visibility and growth

See the [Potreby SEO, Google visibility, SERM, SMM, CRM and ROI playbook](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md), the [offline HTML audit](growth/search_visibility_audit.py) and the [Google Sheets workbook](growth/google_sheets_dashboard.gs). The playbook preserves the canonical eight-slot Hand / Foot / Guard round mechanic.

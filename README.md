# Potreby — Native C++20 Tactical Fighting Game

> **Status: pre-production prototype.** The repository contains a working native game foundation, not a finished production release.

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md)

![Potreby demo preview — Illidia vs Blob](POTREBY_Impact_03_Illidia_vs_Blob.gif)

## Game identity

Potreby is an original tactical 2D fighting game. Its core mechanic is deliberately different from a conventional real-time fighter: before a round, each player locks exactly eight ordered cells. Each cell contains one action — **Hand**, **Foot** or **Guard**. Once both plans are locked, the round resolves automatically in a deterministic 60 Hz simulation.

## Current foundation

- Native C++20 combat core shared by Linux/X11 and Windows/Win32-GDI+ hosts.
- 29 named fighters, nine arenas and one reserved roster slot.
- Eight-cell planning with Hand/Foot/Guard actions, automatic procedural combat, hitbox/hurtbox contacts, guard pressure, counters, combos and seeded CPU planning.
- 33 named procedural motion clip definitions per fighter. These are not a claim that complete hand-authored animation sequences exist.
- Versioned roster, arena, motion and asset manifests.
- Offline native play does not require a hosted AI service. A separate optional provider assistant is disabled by default and is not part of authoritative combat.

## Production engine decision

The accepted production target is **Godot 4.8 stable + C++20 GDExtension + LimboAI 1.9.x**. Godot is intended to own the scene editor, rendering, UI, animation authoring, asset import and export pipeline. The existing C++20 combat core remains the sole authority for game rules and deterministic 60 Hz ticks.

LimboAI is intended to author CPU plans before a round is locked. Every agent output must satisfy the versioned eight-cell Hand/Foot/Guard contract; invalid output or timeouts use the deterministic C++ planner. Neither LimboAI nor an LLM may mutate an active fight.

**This migration is approved but not yet integrated.** The current release source still uses the native C++ hosts. See [ADR-0001](docs/decisions/ADR-0001-godot-4-8-production-host.md) for the architecture and migration sequence.

## Visual and production status

The original fourteen fighters use portrait material and procedural presentation. Fifteen expansion fighters have reference poses, not complete action-labelled sprite sequences. The motion library is a procedural fallback system; it does not substitute for final authored art.

Full fighter animation coverage, final layered arena artwork and VFX, visual regression, complete save/campaign persistence, controller/accessibility qualification, Godot integration, and release asset-license review remain open. No online PvP or rollback netcode is claimed.

See the [production readiness checklist](docs/PRODUCTION_READINESS_2027-01-01.md) for evidence-based release gates and [active implementation status](02-Current-Source/v0.4.0/docs/status.md) for details.

## Build the native host

### Linux

Requirements: Linux x86_64 with X11, a C++20 compiler, CMake 3.20+, Python 3, X11 development headers and libpng.

~~~sh
sudo apt-get update
sudo apt-get install -y build-essential cmake libx11-dev libpng-dev python3
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
~~~

Run the built game with:

~~~sh
./build/bin/potreby
~~~

The interactive Linux window requires an X11 display. The CLI and self-tests can run headlessly.

### Windows

Use Visual Studio 2022 C++ tools, CMake 3.20+ and Python 3. Build and test the native Win32/GDI+ host from the repository root:

~~~powershell
cmake -S . -B build-win -A x64 -DBUILD_TESTING=ON
cmake --build build-win --config Release --parallel
ctest --test-dir build-win -C Release --output-on-failure --no-tests=error
.\build-win\bin\potreby.exe
~~~

See [Windows build and runtime notes](02-Current-Source/v0.4.0/docs/WINDOWS_BUILD.md).

## CI and releases

GitHub Actions workflows are maintained under .github/workflows for Linux quality, the build/test matrix, Windows and sanitizer checks. A workflow definition is not evidence of a pass: qualify the exact commit SHA and verify all required jobs before cutting a release.

The repository source license does not automatically grant redistribution rights for every character illustration, font or other third-party asset. The asset provenance and license audit is a release gate.

## Project layout

| Path | Purpose |
|---|---|
| 02-Current-Source/v0.4.0/ | Active native game source, data, assets and product docs |
| docs/decisions/ | Accepted engineering decisions |
| docs/PRODUCTION_READINESS_2027-01-01.md | Production gates and definition of done |
| tools/ | Data, asset, repository and release validation |
| .github/workflows/ | CI and platform build workflows |

## Contributing

Read [AGENTS.md](AGENTS.md), [CONTRIBUTING.md](CONTRIBUTING.md) and the [engineering style manifesto](IVAN_VHS_STYLE_MANIFESTO.md) before changing the active product. Keep the eight-cell combat contract, source-of-truth manifests and release evidence in sync.


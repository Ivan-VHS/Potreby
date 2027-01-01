# Potreby — Native Linux Tactical Fighting Game

> A C++20 fighting-game prototype where each round is planned through an eight-step combat sequence and then resolved in a deterministic simulation.

[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<p align="center"><img src="POTREBY_Impact_03_Illidia_vs_Blob.gif" alt="Potreby tactical fighting game visual preview" width="100%"></p>
<p align="center"><sub>Gameplay preview from the current prototype; not a claim that every fighter animation is complete.</sub></p>

Potreby is a native Linux game prototype built around deliberate tactical choices rather than real-time button input. Before a round, both sides prepare an ordered plan; once both plans are locked, the game resolves the exchange automatically in a deterministic 60 Hz simulation.

## Gameplay and content

- **29 named fighters** in the current roster catalogue. The reserved 30th slot is not selectable.
- **Eight-step round planning:** each side commits to exactly eight ordered cells, each set to Hand, Foot, or Guard.
- **Deterministic resolution:** after both plans are locked, the complete round resolves automatically; manual movement and attacks are not accepted during resolution.
- **Fighter and arena data:** versioned definitions and resource manifests are stored with the source.
- **Mixed visual coverage:** 15 added fighters have pose-atlas material; the original 14 use portrait-atlas and vector/procedural fallbacks while animation work continues.

- Native C++20 combat core shared by Linux/X11 and Windows/Win32-GDI+ hosts.
- 29 named fighters, nine arenas and one reserved roster slot.
- Eight-cell planning with Hand/Foot/Guard actions, automatic procedural combat, hitbox/hurtbox contacts, guard pressure, counters, combos and seeded CPU planning.
- 33 named procedural motion clip definitions per fighter. These are not a claim that complete hand-authored animation sequences exist.
- Versioned roster, arena, motion and asset manifests.
- Offline native play does not require a hosted AI service. A separate optional provider assistant is disabled by default and is not part of authoritative combat.

Potreby is a prototype. A roster entry does not mean that the fighter has a complete frame-by-frame animation set. Animation coverage, combat tuning, presentation, and broader gameplay validation remain in progress.

The current target is **Linux x86_64 with X11**. Windows and macOS builds are not claimed. Online PvP, rollback networking, and spectator mode are not released features.

LimboAI is intended to author CPU plans before a round is locked. Every agent output must satisfy the versioned eight-cell Hand/Foot/Guard contract; invalid output or timeouts use the deterministic C++ planner. Neither LimboAI nor an LLM may mutate an active fight.

- Linux x86_64 with an X11 desktop session.
- C++20 compiler and CMake 3.20 or newer.
- X11 and libpng development packages.
- Python 3 for asset assembly and project-data validation.

On Debian or Ubuntu:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev libpng-dev python3
```

See the [production readiness checklist](docs/PRODUCTION_READINESS_2027-01-01.md) for evidence-based release gates and [active implementation status](02-Current-Source/v0.4.0/docs/status.md) for details.

```bash
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby
bash run-potreby.sh
```

The launcher configures the CMake build, compiles the native game, and starts the application. An available X11 display is required.

## Build and verify

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
python3 tools/validate_data.py
```

These commands run the repository's local verification suite. Do not infer a remote CI pass from a local test run.

## Controls and project map

- [Controls guide](02-Current-Source/v0.4.0/docs/controls.md)
- [Project Atlas](PROJECT_ATLAS.md)
- [Documentation](docs/)
- [Contributing](CONTRIBUTING.md) · [License](LICENSE)

## Search terms

native Linux fighting game · tactical fighting game prototype · C++20 game · deterministic combat simulation · turn-planned combat · eight-step fighting system · X11 game development

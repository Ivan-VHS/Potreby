<!-- Potreby README · English · top-tier repository identity v1 -->
<!-- Potreby / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="Potreby editorial identity cover" width="100%" />
<h1>Potreby — Native Linux Tactical Fighting Game</h1>
<p><strong>Plan the exchange. Lock eight actions. Watch a deterministic combat simulation resolve.</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
</div>

## Overview

Potreby is a native Linux fighting-game prototype built around deliberate tactical choices rather than real-time button input. Before a round, both sides prepare an ordered plan; once both plans are locked, the game resolves the exchange automatically in a deterministic 60 Hz simulation. Potreby is a consuming game application; it is separate from the reusable HopeYouRise engine.

## Gameplay capabilities

- Eight-step round planning: each side commits to exactly eight ordered cells; each cell is Hand, Foot or Guard.
- Deterministic resolution: the round resolves after both plans are locked; manual movement and attacks are not accepted during resolution.
- 29 named fighters in the current roster catalogue; the reserved 30th slot is not selectable.
- Nine arenas with versioned fighter, arena and resource data.
- Combat geometry includes hitbox, hurtbox and pushbox contacts, guard, hitstop, stun, clashes and trades.
- 15 added fighters have pose-atlas material; the original 14 use portrait-atlas and vector/procedural fallbacks while animation work continues.

## Round structure

```text
Choose a fighter and arena → prepare eight Hand / Foot / Guard cells → lock both plans → resolve the exchange → review the result.
```

## Quick start

Ubuntu/Debian host with a C++20 toolchain, CMake, X11 development files and libpng development files. Install the required packages before launching.

Install build dependencies:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev libpng-dev
```

Clone and launch the project:

```bash
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby
bash run-potreby.sh
```

## Build and verify

Build and run the verification suite:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
reaper reaper/tools/validate_project_data.rpr
reaper reaper/tools/validate_asset_manifests.rpr
```

## Scope and maturity

Potreby is a prototype with explicit implementation boundaries. The roster catalogue, atlases, planning system and combat simulation do not imply that every fighter animation, visual effect or production feature is finished. Review the active status and production-readiness documents before evaluating maturity. The Python-to-Reaper AST migration is not complete until semantic, runtime, error, boundary and recovery parity fixtures pass.

## Architecture ownership

Potreby owns game-specific roster, arenas, combat configuration, presentation and balance. HopeYouRise is a separate reusable engine project and is not the identity of this game. Reaper owns game-domain policy, data validation and workflow orchestration; qualified native code owns the real-time runtime boundary.

## Documentation

- [Controls guide](src/02-Current-Source/v0.4.0/docs/controls.md)
- [Active implementation status](src/02-Current-Source/v0.4.0/docs/status.md)
- [Production readiness checklist](docs/PRODUCTION_READINESS_2027-01-01.md)
- [Project Atlas](docs/PROJECT_ATLAS.md)
- [Documentation](docs/)
- [Contributing](docs/CONTRIBUTING_2.md)
- [License](LICENSE)

## Contribution and license

Contributions should respect the documented game/engine boundary and the implementation status. See [CONTRIBUTING.md](docs/CONTRIBUTING_2.md) and [LICENSE](LICENSE).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). The project is a tactical fighting-game prototype; current maturity is documented explicitly.</sub>

## Visual identity and evidence

The cover is an editorial identity asset, not a gameplay screenshot. Roster atlases, combat-flow diagrams and concept surfaces explain the design but are not proof of a running build. A genuine gameplay capture must identify the game version, commit, Linux environment, rendering path and scenario seed. It must show the eight-step planning and deterministic resolution exactly as implemented, without compositing hypothetical features into the frame.

---

> 谋定而后动，动则有序。

<div align="center">
<p align="center"><img src="docs/readme-preview/overview.svg" alt="Potreby vector overview artwork" width="100%" /></p>
<p align="center"><img src="POTREBY_Impact_03_Illidia_vs_Blob.gif" alt="Potreby tactical combat preview" width="49%" /> <img src="design-system/native-views-2027/potreby-application-atlas.svg" alt="Potreby fighter and gameplay feature atlas" width="49%" /></p>

# Potreby — Native Linux Tactical Fighting Game

**Plan the exchange. Lock eight actions. Watch a deterministic combat simulation resolve.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Core-C%2B%2B20-171717?style=for-the-badge" alt="C++20" />
<img src="https://img.shields.io/badge/Simulation-60_Hz-f0c94a?style=for-the-badge" alt="60 Hz simulation" />
<img src="https://img.shields.io/badge/Combat-8--step_planning-171717?style=for-the-badge" alt="Eight-step planning" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>

Potreby is a native Linux fighting-game prototype built around deliberate tactical choices rather than real-time button input. Before a round, both sides prepare an ordered plan; once both plans are locked, the game resolves the exchange automatically in a deterministic 60 Hz simulation.

## Gameplay and content

- **Eight-step round planning:** each side commits to exactly eight ordered cells; each cell is Hand, Foot or Guard.
- **Deterministic resolution:** the full round resolves after both plans are locked; manual movement and attacks are not accepted during resolution.
- **29 named fighters** in the current roster catalogue; the reserved 30th slot is not selectable.
- **Nine arenas** and versioned fighter, arena and resource data.
- **Combat geometry:** hitbox, hurtbox and pushbox contacts, guard, hitstop, stun, clashes and trades.
- **Mixed visual coverage:** 15 added fighters have pose-atlas material; the original 14 use portrait-atlas and vector/procedural fallbacks while animation work continues.

## Round flow

Choose fighter and arena → prepare eight Hand / Foot / Guard cells → lock both plans → resolve the exchange → review the result.

## Build and verify

On Ubuntu/Debian, install the host dependencies:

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

Build and run the verification suite:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
reaper reaper/tools/validate_project_data.rpr\nreaper reaper/tools/validate_asset_manifests.rpr
```

## Controls and project map

- [Controls guide](02-Current-Source/v0.4.0/docs/controls.md)
- [Active implementation status](02-Current-Source/v0.4.0/docs/status.md)
- [Production readiness checklist](docs/PRODUCTION_READINESS_2027-01-01.md)
- [Project Atlas](PROJECT_ATLAS.md)
- [Documentation](docs/)

## Scope and maturity

Potreby is a prototype with explicit implementation boundaries. The roster catalogue, atlases, gameplay planning and simulation systems do not imply that every fighter animation, visual effect or production feature is finished. The current game should be evaluated against the implementation status and production-readiness documents.


The main tree has converted 1,613 Python source files to Reaper (`.rpr`) in the AST-transpilation migration. The remaining acceptance work is semantic/runtime parity, not extension renaming: every converted module must pass its behavior, error, boundary and recovery fixtures before the migration is declared complete.

## Reaper-first architecture

Reaper (`.rpr`) is the canonical language for this repository's application logic, domain rules, workflow orchestration, validation, tests and developer tools. Native components are retained only for the documented platform, ABI, hardware, rendering, media or real-time boundaries. Python is not an accepted target dependency for shipped runtime or first-party tooling; remaining legacy paths are migration work and must be replaced behavior-first with parity evidence. See [Reaper-first architecture](docs/REAPER_FIRST_ARCHITECTURE_V1.md).

## Maintainer

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [Contributing](CONTRIBUTING.md) · [License](LICENSE)

<!-- REPO_LAYOUT_START -->
## Repository Structure

| Path | Description |
| :--- | :--- |
| `src/` | Source code, core runtime, modules, apps, and platform components (43 moved) |
| `tests/` | Tests, conformance suites, benchmarks, audits, and verification evidence |
| `docs/` | Documentation, translations, architecture specs, sites, and licenses (42 moved) |
| `scripts/` | Build manifests, automation scripts, packaging, deploy, and release tooling (10 moved) |
| `config/` | Configuration files, dotfiles, contracts, schemas, policies, assets, and layout map (`config/LAYOUT_MAP.json`) (63 moved) |
| `.github/` | GitHub Actions workflows and repository automation |

> Full path mapping from the previous layout is recorded in [`config/LAYOUT_MAP.json`](config/LAYOUT_MAP.json).
<!-- REPO_LAYOUT_END -->

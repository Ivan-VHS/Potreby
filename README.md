# Potreby

<p align="center"><strong>A native tactical fighting-game prototype with a documented 29-fighter roster.</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md)</p>

<p align="center"><img src="in_game_character_archive.png" alt="Potreby in-game character archive preview" width="100%"></p>

[Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/Potreby@main/PROJECT_ATLAS.html) · [Manifest](project-atlas/atlas.json) · [Atlas builder](tools/project_atlas.py)

## Overview

Potreby is a C++20/X11 fighting-game project targeting Linux x86_64. The active product is the native game in `02-Current-Source/v0.4.0`; earlier prototypes and integration material remain separate so that the current playable path is not confused with historical experiments. The repository tracks character data, sprite assets, animation contracts, validation tooling, and reproducible build checks.

## What is in the active build

- A 29-fighter roster and native Character Archive / Atlas Library.
- Versioned combat data, sprite manifests, and asset validation.
- A documented 60 Hz combat-simulation contract.
- A native Linux/X11 build profile and release-quality checks.
- Separate records for current source, historical prototypes, and integration assets.

## Recommended development loop

Start from the active source tree under `02-Current-Source/v0.4.0`. Configure the CMake build with tests enabled, compile the native target, run CTest, and execute the data validator. When changing a fighter, update the canonical roster/data records and the related sprite or animation manifest together. Check that asset identifiers remain stable and that the game can resolve the expected resources from the packaged layout.

1. Open the active source tree, not a historical prototype.
2. Build with tests enabled and run the full validation sequence.
3. Update roster data and asset manifests together.
4. Verify resource resolution in the packaged layout.

## Architecture and runtime contract

The active game uses C++20 and X11 on Linux x86_64. Combat data and sprite manifests are versioned so that the game and validation tools can agree on fighter identity and asset references. The documented 60 Hz simulation contract is a timing target for deterministic game logic; it does not by itself guarantee a fixed frame rate on every display, GPU, or host. Historical prototypes and integration folders are not the same as the active product source.

## Build and test

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
~~~

## Asset validation

Treat game data and visual assets as linked but distinct deliverables. Validate JSON/schema changes, stable fighter identifiers, referenced files, dimensions, transparency, animation frame counts, and fallback behavior. Test the build and data validator from a clean checkout. A character archive screenshot proves only that a presentation view was captured; it does not establish complete animation, collision, balance, or gameplay coverage.

A reproducible report should include the active source path, commit, compiler, CMake version, Linux distribution, X11 environment, and exact test output. For a visual defect, attach a minimal screenshot or asset reference with the expected and actual result. Keep performance observations separate from measured simulation behavior.

## Maturity and limitations

The current status notes describe 29 named fighters. The transparent 15-cell combat-pose atlas maps to the 15 added fighters; the original 14 use portrait-atlas and vector fallbacks. The Atlas Library exposes art sources and motion-clip contracts, but not every animation clip is authored. A roster entry, sprite placeholder, or motion contract should not be described as a finished animated fighter until the actual asset and in-game behavior are verified.

Use assets only when the project has distribution rights. Protect original art, licensed fonts, sound files, and third-party SDK material. Do not present placeholder content as a finished fighter or imply that every roster entry has complete animation coverage. When adding new combat data, preserve schema compatibility or document the migration explicitly.

## Contributing

Keep changes aligned with the active `v0.4.0` product path unless a historical branch is explicitly intended. Include a reproducible issue case, Linux distribution/toolchain details, build output, and validator results. Add validation for new data fields and asset references. Respect asset licenses and creator attribution; do not import sprites, audio, fonts, or character designs without distribution rights. Do not commit generated build directories or private assets.

## Documentation

[Sprite animation contract](02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md) · [Active source](02-Current-Source/v0.4.0/) · [Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/Potreby@main/PROJECT_ATLAS.html) · [Reaper motion-asset audit](reaper-ops/motion_asset_audit.rpr) · [Releases](https://github.com/Ivan-VHS/Potreby/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

---

<p align="center"><sub>Potreby · Native C++20 / Linux X11 · Fighting-game prototype · Four languages</sub></p>

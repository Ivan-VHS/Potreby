# Project Atlas — Potreby

> A source-linked product map for the active native game, fighter data, combat simulation, animation, sprite presentation and release checks.

**Mission.** Potreby is a native C++20/X11 fighting-game project. The active product source is `02-Current-Source/v0.4.0`; historical prototypes, archives and integration packages remain separate from that active source.

## Start here

[Repository overview](README.md) · [Active v0.4.0 source](02-Current-Source/v0.4.0/README.md) · [Project contract](02-Current-Source/v0.4.0/project.json) · [Combat and animation tests](02-Current-Source/v0.4.0/tests) · [Release tools](tools) · [CI](https://github.com/Ivan-VHS/Potreby/actions)

## From fighter data to a playable build

```mermaid
flowchart LR
    N0["Active native source"]
    N1["Project and combat data"]
    N2["Fighter roster and assets"]
    N3["Motion and combat simulation"]
    N4["Animation runtime"]
    N5["Native sprite presentation"]
    N6["Acceptance tests"]
    N7["Asset and release quality"]
    N0 --> N1
    N1 --> N2
    N2 --> N3
    N3 --> N4
    N4 --> N5
    N5 --> N6
    N6 --> N7
```

| Stage | Source | Responsibility |
|---|---|---|
| Active native source | [`02-Current-Source/v0.4.0/README.md`](02-Current-Source/v0.4.0/README.md) | Canonical C++20/X11 game implementation; historical snapshots remain separate. |
| Project and combat data | [`02-Current-Source/v0.4.0/project.json`](02-Current-Source/v0.4.0/project.json) | Versioned project contract and data entry point. |
| Fighter roster and assets | [`02-Current-Source/v0.4.0/assets/fighters/fighter_roster_30.json`](02-Current-Source/v0.4.0/assets/fighters/fighter_roster_30.json) | Roster manifest and fighter asset identity. |
| Motion and combat simulation | [`02-Current-Source/v0.4.0/source/fighter_motion.cpp`](02-Current-Source/v0.4.0/source/fighter_motion.cpp) · [`02-Current-Source/v0.4.0/source/procedural_combat.cpp`](02-Current-Source/v0.4.0/source/procedural_combat.cpp) | Movement and deterministic combat behavior under the 60 Hz contract. |
| Animation runtime | [`02-Current-Source/v0.4.0/source/fighter_animation.cpp`](02-Current-Source/v0.4.0/source/fighter_animation.cpp) | Pose progression and animation state. |
| Native sprite presentation | [`02-Current-Source/v0.4.0/source/fighter_sprite_atlas_x11.cpp`](02-Current-Source/v0.4.0/source/fighter_sprite_atlas_x11.cpp) | X11 atlas presentation and fighter sprite lookup. |
| Acceptance tests | [`02-Current-Source/v0.4.0/tests`](02-Current-Source/v0.4.0/tests) | Motion, animation, combat and sprite smoke coverage. |
| Asset and release quality | [`tools/validate_data.py`](tools/validate_data.py) · [`tools/validate_assets.py`](tools/validate_assets.py) · [`tools/release_quality.py`](tools/release_quality.py) | Validate data, assets and the release candidate. |

## Product boundaries

- **One active native source:** `02-Current-Source/v0.4.0` is the active game; recovered ZIPs, snapshots and old overlays are historical inputs, not alternative canonical builds.
- **Data before presentation:** fighter identity and asset manifests must validate before the renderer consumes them.
- **60 Hz simulation contract:** combat and motion behavior must be tested independently of frame presentation.
- **Animation is a separate system:** authored clips and sprite sheets have explicit coverage; a contact sheet or preview image is not proof that every motion clip exists.
- **Release gates are cumulative:** data validation, asset validation, native build, CTest and release-quality checks all contribute evidence.

## Parallel content-runtime track

The repository also contains a JavaScript sprite-animation runtime and content contract, described by [package.json](package.json). It is an adjacent reusable content surface; it must remain contract-compatible with the active game without being mistaken for the native C++ game executable.

## Verification route

From the repository root, the documented native path is:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
```

The sprite-runtime package exposes `npm run check`, `npm run test` and `npm run check:atlas` in [package.json](package.json). Release evidence is collected through [release_quality.py](tools/release_quality.py) and [verify_release.py](tools/verify_release.py).

---
*Atlas schema: v1 · Repository: `Ivan-VHS/Potreby` · Updated: 2026-12-27*

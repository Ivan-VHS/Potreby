# Potreby repository map

This map separates the one active game from its reference simulation, adapters and preserved source material.

## Active product

| Path | Responsibility |
|---|---|
| 02-Current-Source/v0.4.0/ | Canonical native tactical game, roster data, assets and current product documentation |
| 02-Current-Source/v0.4.0/source/ | Native C++20/X11 application |
| 02-Current-Source/v0.4.0/data/ | Versioned fighter and arena records |
| 02-Current-Source/v0.4.0/reaper/ | Reaper source contracts and authored acceptance suite; runtime execution remains external |
| 03-DAK-Integration/ | DAK host adapter contracts and integration evidence |

## Deterministic reference core

| Path | Responsibility |
|---|---|
| include/potreby/ | Fixed-point, simulation, runtime, presentation and replay contracts |
| src/ | Integer simulation, pixel presentation, replay serialization and smoke runner |
| tests/ | Combat, runtime, snapshot/rollback and replay acceptance tests |
| tools/replay_diff.cpp | First-difference replay comparison |
| tools/replay_to_json.cpp | Human-readable replay JSON export |
| src/replay_verify.cpp | Replay verifier command-line entry point |
| tools/tournament_runner.cpp | Deterministic headless CPU-vs-CPU batch runner |

The reference core is a supporting library and test surface, not a second game executable. Its implementation status is limited to the tests and checks that actually run in CI.

## Engineering and validation

| Path | Responsibility |
|---|---|
| .github/workflows/ | Build, test, sanitizer, release and Reaper-contract workflows |
| .github/ISSUE_TEMPLATE/ | Structured defect, combat-data and visual-asset intake |
| tools/validate_data.py | Canonical fighter/arena/project-data validation |
| tools/validate_assets.py | Asset manifest and reference validation |
| tools/repository_audit.py | Read-only hygiene, history, large-file, duplicate and conflict audit |
| .pre-commit-config.yaml | Optional staged-file repository guard |
| docs/ | Architecture, contributor rules, controls, roadmap, audit and release documentation |
| design-system/ | UI and visual-system references |
| web-surfaces/ | Web-facing composition and Reaper semantic sources |

## Preserved material

Art/, Manifests/, Project-Source-Snapshots/, 01-Product-Canon/, dated folders, ZIP/TAR archives and root-level artwork are retained for provenance or design reference. Their presence does not make them active runtime inputs or grant redistribution rights.

## Build entry points

From the repository root:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

The CMake install/package targets continue to contain only the active native game. Reference-core tools and tests are build outputs, not extra installed game products.

For a local audit:

    python tools/repository_audit.py --check
    pre-commit install

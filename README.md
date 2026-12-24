# Potreby — fighting-game engineering repository

Potreby is a fighting-game project organized around a testable combat core, versioned fighter and arena data, Reaper source material, DAK integration contracts, and a preserved visual archive.

The repository keeps implementation, design decisions, historical assets, and verification evidence distinct. A source file or artwork pack being present does not automatically make it the current runtime authority or a release-ready asset.

## Engineering identity

The visual reference is a restrained instrument-panel system: graphite surfaces, white technical text, and signal yellow for focus and critical state. The current web reference uses a near-black canvas, slate-like panels, muted secondary labels, and a limited accent palette.

See [the repository engineering profile](docs/REPOSITORY_PROFILE.md) for the palette, directory map, runtime boundaries, and contribution rules.

## Build the root C++20 core

Requirements: CMake 3.20+ and a C++20 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DPOTREBY_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure
python tools/validate_data.py
```

The default root build compiles `src/` and `tests/`. It does not combine every historical source snapshot into one executable.

## Repository map

| Path | Purpose |
|---|---|
| `01-Product-Canon/` | Product canon, open decisions, visual standard, and roadmap |
| `02-Current-Source/v0.4.0/` | Versioned source package with Reaper files, C++ host snapshot, data, and tests |
| `03-DAK-Integration/` | DAK schemas, manifest, adapter prototype, and integration contract |
| `04-GDD-and-Roadmaps/` | Game-design workbooks and source traceability |
| `05-Chat-Extracts/` | Selected project decision and source extracts |
| `08-Build-Artifacts/` | Recovered artifacts; unverified binaries are not releases |
| `09-Research-and-Provenance/` | Build reports and checksums |
| `include/`, `src/`, `tests/` | Root C++20 combat-core implementation and tests |
| `docs/` | Architecture, game design, controls, roadmap, and contributor guidance |
| `tools/` | Dependency-light validation utilities |
| `Manifests/`, `Art/`, `artwork/`, `atlases/`, `characters/`, `references/` | Visual source material, manifests, and historical assets |

The nested `Potreby/` folder and `02-Current-Source/v0.4.0/` are separate source snapshots. Read their local README files before building them; they are not implicitly part of the root CMake target.

## What the current code proves

- The root native target is C++20 and builds a small platform-independent combat simulation.
- The simulation advances one logical frame per call, uses integer arena coordinates, and has explicit fighter states.
- The versioned v0.4.0 data snapshot contains 14 fighter records and nine arena records; the repository validator checks their stable IDs and asset references.
- Root CI builds and tests the native core on Ubuntu and Windows.

The 60 Hz value is the simulation target declared by the core. The host is responsible for fixed-rate scheduling; the simulation does not own a real-time clock.

## Explicit non-claims

The current root core is not a complete production fighter runtime. Reaper runtime execution and DAK desktop integration depend on external runtimes/headers and are not certified by the root CMake job. The web page is a presentation prototype, not an integrated renderer. Full frame-by-frame fighter animation, a production audio engine, replay serialization, rollback, and online PvP are not claimed as implemented.

Historical audio and art material is preserved for provenance only. Potreby does not include an audio production subsystem. Helios and Industar are visual directions for future arena work, not current arena IDs in the v0.4.0 data file.

## Project documents

- [Repository engineering profile](docs/REPOSITORY_PROFILE.md)
- [Product canon](01-Product-Canon/POTREBY_CANON_v1.md)
- [Open conflicts and decisions](01-Product-Canon/CONFLICTS_AND_OPEN_DECISIONS.md)
- [Visual standard](01-Product-Canon/visual-standard.md)
- [Implementation status](01-Product-Canon/Implementation-Status-2026-12-18.md)
- [DAK integration notes](DAK_INTEGRATION.md)
- [Build and provenance report](09-Research-and-Provenance/BUILD-REPORT.md)
- [Russian archive guide](README_RU.md)

## Pull request standard

Every behavior change should include a focused test. Data changes must preserve stable IDs and pass `python tools/validate_data.py`. New assets require a source and rights record. PRs must distinguish checks that passed from runtimes or environments that were unavailable.

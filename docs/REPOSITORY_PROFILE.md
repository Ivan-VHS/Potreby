# Potreby — repository engineering profile

Potreby is a fighting-game project maintained as a set of explicit engineering layers: product canon, runnable native core, versioned game data, Reaper source, DAK integration contracts, presentation references, and provenance records.

The repository is intentionally not treated as a single undifferentiated asset folder. A file's presence does not automatically make it runtime-approved, canonical, or release-ready.

## Visual identity

The interface language is a restrained instrument-panel system:

| Role | Token | Use |
|---|---|---|
| Deep background | `#11110F` | Main canvas |
| Primary panel | `#191916` | Navigation and cards |
| Raised panel | `#20201B` | Secondary surfaces |
| Primary text | `#F2F0E6` | Text, axes, separators |
| Muted text | `#97968A` | Secondary labels |
| Signal yellow | `#F2E52E` | Focus, active state, critical marker |

These values are the current web-interface reference, not a license to scatter unrelated colors throughout gameplay code. Shared roles should be named and reused. A state that matters to play must not be communicated by color alone.

Composition favors measured alignment, clear hierarchy, a narrow instrument-like status rail, restrained card surfaces, and high-contrast technical labels. Avoid decorative badge stacks, random motion, novelty graphics, and promotional copy that hides the state of the actual build.

The two named optical directions **Helios** and **Industar** belong to the requested arena-art direction. They are not currently IDs in `02-Current-Source/v0.4.0/data/arenas.v1.json`; they must not be presented as shipped stages until their scene data and assets are added and validated.

## Repository map

| Path | Responsibility | Authority / limitation |
|---|---|---|
| `.github/` | CI, issue forms, PR checklist, security process | Review and automation policy |
| `01-Product-Canon/` | Product rules, conflicts, visual standard, roadmap | Product decisions; read open conflicts before changing rules |
| `02-Current-Source/v0.4.0/` | Versioned source package, Reaper files, C++ host snapshot, data and tests | A preserved source snapshot; Reaper tests require its reference runtime |
| `03-DAK-Integration/` | DAK manifests, schemas, C adapter and integration notes | Contract/prototype; build status is separately tracked |
| `04-GDD-and-Roadmaps/` | Design workbooks and traceability notes | Design source material, not executable game state |
| `05-Chat-Extracts/` | Selected conversation-derived source notes | Provenance and decision context, not runtime authority |
| `08-Build-Artifacts/` | Recovered build outputs | Unverified artifacts are not release binaries |
| `09-Research-and-Provenance/` | Build reports and checksums | Evidence about source origin and verification |
| `include/`, `src/`, `tests/` | Root C++20 combat-core target | Default CMake build in this repository |
| `docs/` | Root project architecture, design, controls and contribution notes | Documentation for the root core baseline |
| `tools/` | Small repository validation utilities | Must remain deterministic and dependency-light |
| `Manifests/`, `Art/`, `artwork/`, `atlases/`, `characters/`, `references/` | Artwork, manifests and retained visual material | Provenance and approval status remain explicit |

The nested `Potreby/` directory and the versioned `02-Current-Source/v0.4.0/` tree are separate snapshots. The root `CMakeLists.txt` builds the root `src/` and `tests/`; it does not silently combine every historical copy into one executable.

## Runtime boundaries

### Native combat core

The root C++20 target exposes a small platform-independent `CombatSimulation`. It advances one logical frame per `step()` call, uses integer arena coordinates, and models neutral, guarding, startup, active, recovery, hitstun, blockstun, and knockout states.

The public header declares a 60 Hz simulation target. The host loop is responsible for scheduling calls at that rate; the core itself does not create a real-time clock or renderer. Rendering frequency must not become the source of combat timing.

The current root core is intentionally smaller than the full fighting-game design. Its presence does not prove support for a full move database, production hitbox/hurtbox authoring, camera work, arena hazards, rollback, network play, or replay serialization.

### Data and manifests

The versioned v0.4.0 source snapshot stores fighter and arena records outside the simulation code:

- `data/fighters.v1.json` — 14 named records in that snapshot, with stable IDs and portrait descriptors;
- `data/arenas.v1.json` — nine named arena records;
- `project.json` — the source-of-truth map and runtime/content declarations.

The product canon and historical snapshots contain decisions from different stages of development. Where roster count, fighter scope, or runtime behavior differs, the discrepancy is tracked in `01-Product-Canon/CONFLICTS_AND_OPEN_DECISIONS.md`; do not silently promote one snapshot over another.

### Reaper and DAK integration

Reaper `.rpr` sources and DAK schemas/adapters are present in their versioned folders. Their existence is not the same as an executed runtime integration. The Reaper reference runtime and the matching DAK engine headers must be available before their acceptance suites can be marked as passing.

### Presentation and art

`index.html` is a web/interface prototype and visual reference. It is not wired into the root C++ combat core.

Sprite atlases, character sheets, screenshots, GIFs, and historical art packs are retained with their own manifests where available. Portrait presence must not be confused with complete frame-by-frame combat animation. Final art acceptance requires stable frame dimensions, pivots, palette roles, atlas indices, and a reproducible import/build path.

### Audio, replay, and online features

The root combat core has no audio engine or production-audio module. Audio references preserved in historical material are archival inputs only. Do not add an audio production subsystem to Potreby.

A replay is not just a rendered recording: it needs a versioned input/event format, simulation identity, and a deterministic playback test. Those pieces are not claimed as implemented in the current root core. Online PvP and rollback are also not claimed.

## Build and verification

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DPOTREBY_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure
python tools/validate_data.py
```

The root native CI runs on Ubuntu and Windows. The data job checks the versioned v0.4.0 project, fighter roster, portrait references, arena count, 60 Hz target, and declared capability boundaries.

A passing root CI run means the root C++ core and the checked data contracts passed. It does not certify Reaper runtime execution, DAK desktop launch, final art, audio, replay, or online behavior.

## Change discipline

1. Keep combat rules separate from presentation and platform code.
2. Keep fighter and arena data outside the combat update loop.
3. Give stable IDs to data records; avoid name-based runtime coupling.
4. Validate schemas, referenced files, and counts whenever data changes.
5. Keep binary assets traceable to a source and an explicit rights status.
6. Do not commit local build output or generated temporary archives.
7. Use distinct issue forms for defects, combat/data proposals, and visual/asset work.
8. A PR must show the exact commands and test results; list unavailable runtimes as unverified rather than implying success.

## Current scope at a glance

| Area | Repository status |
|---|---|
| Root C++20 combat core | Present; built and tested through root CMake/CTest |
| Versioned fighter/arena data | Present; checked by `tools/validate_data.py` |
| Reaper source | Present in the v0.4.0 snapshot; reference runtime execution remains external |
| DAK integration | Schemas and adapter prototype present; host build depends on external DAK headers |
| Web interface | Prototype/reference |
| Full animated fighter set | Not yet accepted as final |
| Audio runtime | Not present |
| Replay serialization / rollback / online PvP | Not claimed as implemented |

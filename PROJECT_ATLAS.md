# Potreby — Project Atlas

> Roster · Combat · Motion · Effects · Atlas · Validation

**Repository:** [Ivan-VHS/Potreby](https://github.com/Ivan-VHS/Potreby)  
**Type:** Native fighting-game prototype  
**Mission:** Potreby joins stable fighter identity, deterministic combat simulation, runtime-generated motion, procedural presentation effects and asset validation into one native game product. Its atlas makes the difference between runtime pose tracks and authored raster art explicit.

## System flow

01. **Select** — Resolve a stable fighter ID and roster slot.
02. **Simulate** — Advance the authoritative combat model at the documented 60 Hz tick.
03. **Sample motion** — Choose a deterministic clip/frame from fighter, action and facing state.
04. **Render** — Draw the sampled pose through the native renderer.
05. **Present effects** — Advance seeded particles, camera impulses and secondary motion at fixed ticks; sample stable world-space weathering.
06. **Catalog** — Expose portraits, reference poses, roster metadata and motion contracts.
07. **Validate** — Check data, manifest bindings and build/test invariants.

## Native product modules

| Module | Layer | Responsibility | Source |
|---|---|---|---|
| **Combat simulation** | Game core | Authoritative 60 Hz combat-state and attack timing contract. | [README.md](README.md) |
| **Stable fighter roster** | Identity data | 29 named fighters with fixed slot order and a reserved slot. | [02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md](02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md) |
| **Native motion runtime** | Animation | Deterministic runtime-generated skeletal/vector frame tracks. | [02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md](02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md) |
| **Character and motion atlas** | Assets | Separate raster references, motion profiles and clip contracts. | [02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md](02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md) |
| **Procedural effects runtime** | Presentation | Fixed-tick PCG32 particles, camera impulses, secondary motion and seeded surface weathering. | [02-Current-Source/v0.4.0/docs/PROCEDURAL_EFFECTS.md](02-Current-Source/v0.4.0/docs/PROCEDURAL_EFFECTS.md) |
| **Data and release validation** | Quality | Versioned data, sprite manifests and release-quality checks. | [README.md](README.md) |

## Source of truth

| Source | Kind | Purpose | Path |
|---|---|---|---|
| **Product overview** | overview | Active product location, build steps and feature boundaries. | [README.md](README.md) |
| **Motion and sprite integration** | contract | Roster binding, runtime motion model and authored-raster acceptance gate. | [02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md](02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md) |
| **Procedural effects contract** | contract | Deterministic particles, presentation impulses, secondary motion and spatial weathering. | [02-Current-Source/v0.4.0/docs/PROCEDURAL_EFFECTS.md](02-Current-Source/v0.4.0/docs/PROCEDURAL_EFFECTS.md) |
| **Fighter roster manifest** | data | Stable fighter identity and slot data. | [02-Current-Source/v0.4.0/assets/fighters/fighter_roster_30.json](02-Current-Source/v0.4.0/assets/fighters/fighter_roster_30.json) |
| **Data validator** | tool | Repository data validation entry point. | [tools/validate_data.py](tools/validate_data.py) |

## Verification

### Configure

> cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON

Creates the Release test build.

### Build

> cmake --build build --config Release --parallel

Builds the native game.

### Run tests

> ctest --test-dir build --build-config Release --output-on-failure --no-tests=error

Runs the registered native test suite and requires at least one test.

### Validate data

> python tools/validate_data.py

Checks versioned game data.

## Boundaries

### Stable roster, explicit reserve

The documented roster has 29 named fighters; the 30th slot is reserved and is not an extra fighter.

### Runtime clips are not raster sheets

The 33 per-fighter tracks are runtime-generated skeletal/vector pose tracks, not 33 authored PNG animation sets.

### One active product path

The README identifies 02-Current-Source/v0.4.0 as the active product; historical prototypes remain separate.

### Presentation effects do not change combat

Effects consume combat events and fighter state only. They cannot change the locked eight-cell plans, hit resolution or round outcomes.

### Native renderer boundary

The active effects integration uses the repository's C++20 native presentation path. No unimplemented Vulkan or GPU-compute backend is claimed.

## Ecosystem links

| Repository | Responsibility |
|---|---|
| [DIND](https://github.com/Ivan-VHS/DIND) | May import Potreby data as bounded evidence or conditioning metadata in the documented production path. |
| [DAK](https://github.com/Ivan-VHS/DAK) | Includes Potreby as a separately owned source-portfolio tree. |

---

Generated from project-atlas/atlas.json by tools/project_atlas.py.
This is a Markdown-only architecture map. Application interfaces are owned by native product modules.

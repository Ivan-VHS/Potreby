# ADR-0001: Godot 4.8 production host with the C++20 combat core

- **Date:** 2027-01-01
- **Status:** Accepted target architecture; implementation is not yet integrated.
- **Scope:** Game runtime, editor workflow, asset pipeline and opponent-agent authoring.

## Context

Potreby is a tactical 2D fighting game with a deliberately specific round contract: each side commits to eight ordered cells, each cell contains exactly one of Hand, Foot or Guard, and the locked plans are resolved by the deterministic C++20 simulation at 60 Hz. The plan is gameplay data, not a stream of live fighting-game button presses.

The repository already contains a native C++20 combat core and separate Linux/X11 and Windows/Win32-GDI+ hosts. Replacing this source with a new engine project would discard working combat behavior and create two competing sources of truth. At the same time, the native hosts do not provide the integrated scene editor, animation authoring and asset-import workflow needed for a polished production game.

The current roster has 29 named fighters and nine arenas. The available artwork is not a finished animation library: 14 original fighters use portrait material and procedural presentation, while 15 expansion fighters have reference poses rather than complete authored action sequences. The existing 33 motion-clip definitions per fighter describe procedural behavior; they are not proof of 33 fully illustrated animation sequences.

## Decision

Use **Godot 4.8 stable** as the target production editor, renderer, scene system, UI host, animation authoring environment, asset importer and export pipeline. Do not use a nightly or development engine build as the production baseline.

Keep the **existing C++20 combat implementation** as the only authority for combat rules, state transitions, hit resolution, random-seed progression and the 60 Hz simulation. Integrate it into Godot as a **GDExtension**. The extension is an adapter around the existing core, not a second combat engine and not a rewrite of the rules in GDScript.

Use **LimboAI 1.9.x** as the Godot-side behavior-authoring tool for CPU strategy. LimboAI may choose a complete eight-cell intent before a round begins. Its output must pass the versioned schema at 02-Current-Source/v0.4.0/schemas/round-plan.v1.schema.json. The adapter rejects a plan unless it contains exactly eight actions and every action is Hand, Foot or Guard. An invalid or timed-out agent falls back to the deterministic C++ planner.

The AI boundary is deliberately narrow:

1. Behavior trees and utility/GOAP logic may inspect a read-only match context and choose the next round plan.
2. The accepted plan, planner identifier and deterministic seed are committed before simulation begins.
3. LimboAI, LLMs and network calls never mutate combat state during the 60 Hz resolution loop.
4. Local LLMs are optional development, coach or QA tools only. They are not required to play and do not decide authoritative hit outcomes.
5. Replays record both accepted plans and the simulation seed so a match can be reproduced independently of the agent that proposed the plan.

Godot owns presentation. It must not own a second copy of combat rules. The scene tree may animate and render read-only combat snapshots and ordered events; it may not advance, reorder or modify authoritative simulation ticks.

## Runtime boundaries

| Responsibility | Owner |
|---|---|
| Window, scene tree, UI, input mapping and presentation | Godot 4.8 |
| Sprite import, atlases, animation state machines, stage layers and editor tooling | Godot 4.8 |
| Combat state, hitboxes, hurtboxes, movement, combo rules and round completion | C++20 core through GDExtension |
| Authoritative time and determinism | C++20 fixed 60 Hz simulation |
| CPU intent authoring | LimboAI 1.9.x before round lock |
| Deterministic fallback planning | Existing C++ planner |
| Optional local LLM tooling | Separate, non-authoritative development and QA path |
| Data and build contract validation | Python validators, CTest and GitHub Actions |

## Migration sequence

### P0 — Repair and freeze the current baseline

- Make CMake configure and build from a clean checkout on Linux.
- Keep the Windows build target and verify it independently with MSVC CI.
- Remove unused and unshipped runtime modules from the active build.
- Keep the eight-cell plan, 29-fighter roster, nine arenas and 60 Hz simulation contracts executable in validation.

### P1 — Build the GDExtension adapter

- Expose a small typed API: start round, submit validated plans, step a fixed number of ticks, read a snapshot and read ordered events.
- Do not expose mutable C++ state to GDScript.
- Reject malformed plans at the boundary; never silently truncate or pad an agent plan.
- Add a headless Godot test that runs the same seed and plans through the native host and extension, then compares winner, tick count and stable state/event digests.

### P2 — Move the presentation host

- Build title, fighter select, arena select, eight-cell planning, fight view, results, training and gallery as Godot scenes.
- Use one design-token source for the black, white and signal-yellow core palette plus fighter identity colors.
- Preserve keyboard access; add remappable controls and gamepad support before release.
- Keep all screen transitions and UI animations presentation-only.

### P3 — Complete the art and asset pipeline

- Establish named source assets, license and provenance fields, import presets, pixel filtering rules and asset validation.
- Produce complete authored animation coverage for every selectable fighter and both facings. Reference poses and procedural fallback clips do not satisfy this gate.
- Complete arena layers, hit effects, UI portraits, selection art and readable combat HUD.
- Add visual regression captures for title, selection, planning, fight, result, training and gallery scenes.

### P4 — Integrate opponent agents

- Author LimboAI decision trees around the eight-cell plan schema.
- Store planner ID and seed with every committed plan.
- Add deterministic replay, malformed-output, timeout/fallback and difficulty-calibration tests.
- Keep LLM calls outside the authoritative match path.

### P5 — Qualify and ship

- Build reproducible Linux and Windows exports from pinned Godot and GDExtension revisions.
- Verify cold start, memory use, frame pacing, input latency, controller support, save recovery and package contents on clean machines.
- Run a documented playtest and balance pass across the complete roster and all arenas.
- Audit every shipped code, font, texture and other asset license.
- Publish only after the release gates in docs/PRODUCTION_READINESS_2027-01-01.md are green.

## Consequences

**Positive:** a production editor and cohesive asset pipeline become available without discarding the deterministic combat core. AI behavior is first-class at the planning layer, while replays remain independent of LLM latency and editor/runtime state.

**Costs:** the GDExtension adapter, scene migration, art completion and export qualification are real engineering work. Godot integration is not complete merely because the engine decision is accepted. Until P1 and P2 pass, the native C++ hosts remain the active builds.

**Rejected for this product:** a custom renderer/ECS framework would recreate editor, import and animation tooling; Unreal Engine and O3DE add substantially more runtime and team overhead than this 2D tactical fighter requires.

## Version and dependency policy

- Pin Godot to the 4.8 stable line for the first production migration.
- Pin a LimboAI 1.9.x release that explicitly supports Godot 4.8; do not float a moving branch in release builds.
- Pin the matching godot-cpp/GDExtension API revision in the build manifest.
- Record third-party licenses and source revisions in the repository before packaging.
- Re-evaluate engine upgrades only through a tested migration branch, never by silently changing the project baseline.

## References

- [Godot 4.8 stable archive](https://godotengine.org/download/archive/4.8-stable/)
- [Godot license](https://godotengine.org/license/)
- [LimboAI repository and compatibility notes](https://github.com/limbonaut/limboai)
- [Potreby round-plan schema](../../02-Current-Source/v0.4.0/schemas/round-plan.v1.schema.json)
- [Potreby active combat API](../../02-Current-Source/v0.4.0/source/procedural_combat.hpp)

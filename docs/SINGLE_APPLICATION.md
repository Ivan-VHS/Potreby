# One Program Contract — Potreby

**Target product:** Potreby Fighting Game  
**Canonical source:** `02-Current-Source/v0.4.0`  
**Primary build:** the root CMake composition  
**Application boundary:** one deterministic native fighting game.

## Composition

One game runtime owns:

- fighter identity, roster and combat data;
- deterministic simulation, state transitions and round rules;
- input mapping, player control and AI decisions;
- animation, movement, collision and presentation;
- sprite atlases, resource manifests and asset loading;
- match/session lifecycle, replay and diagnostics;
- settings, accessibility and packaged game content.

## Single-program rules

- The active game source is the canonical runtime; recovered prototypes and archives are not parallel products.
- Roster IDs, animation data and asset manifests share one versioned source of truth.
- Simulation and presentation remain separate modules inside the same game process.
- Keep the documented 60 Hz simulation contract distinct from display refresh.
- Audio playback is an integration boundary; the audio engine belongs to VentuSample, not a second Potreby subsystem.
- Tools, assets, tests, historical snapshots and build files support the one game; they are not launchable game variants.

## Migration gate

Inventory every game entry point and select the active CMake target as the only runtime. Route menus, combat, replay and resource loading through the shared game/session model. Retire old prototypes only after asset, roster, simulation and release tests pass.

**Completion means:** one Potreby executable, one combat/session model and one packaged game.

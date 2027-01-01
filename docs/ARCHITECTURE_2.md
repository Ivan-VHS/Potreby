# Potreby — Commit-Then-Resolve Combat Architecture

**Status:** Current product architecture for the active 0.4.0 source tree  
**Product centre:** Native tactical fighting game built around simultaneous, precommitted eight-cell combat plans.

## Signature feature

Potreby's defining mechanic is **commit first, resolve second**. Each fighter receives an ordered plan of exactly eight cells. Each cell contains one action—Hand, Foot or Guard. Once required plans are locked, the authoritative simulation resolves the round at a fixed 60 Hz; presentation does not accept new attacks during resolution.

## Canonical game flow

```text
Roster + Arena selection
        ↓
Fighter/arena data validation
        ↓
P1 plan: 8 × (Hand | Foot | Guard)
P2/CPU plan: 8 × (Hand | Foot | Guard)
        ↓
Plan lock and combat configuration validation
        ↓
ProceduralCombat — authoritative 60 Hz simulation
        ↓
15 procedural phases per cell; 8 cells per round
        ↓
Combat events + read-only debug snapshot
        ↓
Fight / Training / Replay presentation → Result
```

## One simulation owner

| Component | Responsibility |
|---|---|
| `procedural_combat.hpp/.cpp` | Canonical action enum, eight-cell plan, combat state, deterministic round stepping, timing, hit/hurt/push geometry and events. |
| `combat_planner.hpp` and related planning modules | Build and validate precommitted action plans; they do not replace the simulation. |
| `fighter_motion.*` | Fighter movement and motion state used by the combat/presentation path. |
| `fighter_animation.*` / sprite-atlas adapters | Visual pose selection and rendering assets; they do not decide combat outcomes. |
| Linux `main.cpp` / Windows `windows_main.cpp` | Platform-specific application host and presentation. They consume the domain simulation rather than becoming alternate combat authorities. |
| Versioned fighter/arena data | Content definitions and manifests; the roster count, selectable state and animation coverage remain separate facts. |
| Debug snapshot | Read-only projection of the current authoritative simulation tick for Training/replay inspection. |

The CMake project composes these modules into the application target. The simulation rules remain in the shared procedural-combat source; platform-specific hosts must not fork the eight-cell mechanic.

## Invariants

1. Every committed plan contains exactly eight ordered cells.
2. The action vocabulary is exactly `Hand`, `Foot`, `Guard`.
3. The simulation runs at 60 Hz and each cell contains 15 procedural phases.
4. Once plans are locked, no manual attack or movement input changes the active round.
5. Hit resolution belongs to the combat core; rendering and sprite fallbacks cannot alter outcomes.
6. Debug snapshots are observational: reading one does not advance time, consume random state or mutate combat events.
7. Roster entries, selectability, portrait coverage and full animation coverage are independently represented.
8. Optional AI assistance, soundtrack playback and profiling are adapters; none may fork the combat engine.

## Source and verification

The active product implementation is `02-Current-Source/v0.4.0/`.

- Simulation: `source/procedural_combat.hpp`, `source/procedural_combat.cpp`.
- Linux presentation host: `source/main.cpp`.
- Windows application target: `source/windows_main.cpp` (present in the CMake target; Windows release support is not claimed by the current README).
- Native simulation tests: `tests/procedural_combat_tests.cpp`.
- Read-only inspection contract: [Procedural Combat Debug Snapshot v1](02-Current-Source/v0.4.0/docs/PROCEDURAL_COMBAT_DEBUG_SNAPSHOT_V1.md).
- Input and plan guide: [Controls](02-Current-Source/v0.4.0/docs/controls.md).

Configure/build/test from the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
python3 tools/validate_data.py
```

The current release claim remains Linux x86_64 with X11. The presence of a Win32 CMake target is not a substitute for a verified Windows release. Online PvP, rollback networking and spectator mode are not claimed.

## Portfolio boundaries

- **Kungen** owns authored karate curriculum, technique descriptions and training-safety qualifications. Potreby game data does not become curriculum authority.
- **DAK** may provide an optional offline AI host integration; the base game and deterministic combat simulation do not depend on it.
- Soundtrack playback is a local playback adapter. Audio production, synthesis, DSP and mastering remain exclusively in VentuSample.
- Reaper source/action experiments are not a second active Potreby runtime.

This root document is the canonical product architecture entry point; source, tests and versioned content contracts remain the implementation authority.

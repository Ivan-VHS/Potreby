# Potreby procedural combat debug snapshot v1

**API:** `ProceduralCombat::debug_snapshot()`  
**Implementation:** `02-Current-Source/v0.4.0/source/procedural_combat.cpp`  
**Contract types:** `CombatDebugSnapshot`, `CombatDebugFighter`, `CombatDebugRect`  
**Test:** `02-Current-Source/v0.4.0/tests/procedural_combat_tests.cpp`  
**Status:** read-only native inspection API implemented in the procedural combat core.

## Purpose

The snapshot gives the Training screen, replay inspector and developer diagnostics one consistent view of the authoritative round state. It is a projection of the simulation at the current tick; reading it does not advance time, consume random values, append events or change fighter state.

## Canonical mechanics retained

- Each player submits exactly eight ordered plan cells.
- Each cell is Hand, Foot or Guard; no fourth action is introduced.
- The simulation advances at a fixed 60 Hz.
- Each cell contains 15 procedural phases.
- A snapshot reports both selected actions and the current phase; it does not accept input or alter a committed plan.

## Data exposed

| Field | Meaning |
|---|---|
| `authoritative_tick` | Total fixed simulation ticks elapsed. |
| `cell_index`, `procedure_index` | Current zero-based cell and procedural phase; after the round, the cell index is 8 and phase is -1. |
| `cell_elapsed_ticks`, `cell_duration_ticks` | Current cell clock and its seeded duration. |
| `selected_actions[2]` | The locked action for each fighter in the current cell. |
| `fighters[2].attack_phase` | None, Startup, Active or Recovery, derived from the exact combat timing values. |
| `fighters[2].hitbox` | Current move-specific hitbox rectangle; `hitbox_active` additionally states whether it can currently register a new contact. |
| `fighters[2].hurtbox` | Current fighter hurtbox rectangle. |
| `fighters[2].pushbox` | Current body-separation rectangle used by the pushbox system. |
| `combo_name` and special flags | The route selected for the current cell and whether a signature/ultimate move is active. |
| `guard_pressure`, motion, position and health | Read-only fighter state for the Training inspector. |

Rectangles are expressed in the same integer arena coordinate space as the simulation. Their fields are left/right/bottom/top bounds. The debug API does not introduce a separate collision model.

## Intended flow

```text
Locked plans
    |
    v
60 Hz authoritative simulation
    |
    +--> current cell / phase
    +--> fighter state / attack timing
    +--> hitbox / hurtbox / pushbox
    +--> deterministic combat event stream
    |
    v
debug_snapshot()  [read-only]
    |
    v
Training inspector / replay viewer / diagnostics
```

## Verification

The procedural-combat test suite checks the eight-cell, three-action vocabulary, 60 Hz / 15-phase contract, attack phase and timing values, collision rectangle validity, and the read-only property (the simulation tick and event count do not change when the snapshot is read).

## Boundary

This API exposes data to a presentation or diagnostic layer. It does not create an on-screen debug overlay by itself, change how contacts resolve, change the RNG stream, add a real-time control path or turn the Training screen into an editor of already committed actions.

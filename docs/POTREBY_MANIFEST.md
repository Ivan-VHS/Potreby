# POTREBY — Product and Engineering Manifest

**Status:** canonical design contract  
**Applies to:** active native v0.4.0 game and its Reaper contract layer

## Core axiom

**The eight-cell plan is the player's only authored combat instruction; the round is a deterministic consequence of that plan, fighter data, arena rules and a recorded seed.**

Potreby is a tactical, round-based procedural 2D fighter. It is not a survival-need simulator, a generic ECS demo, or a conventional real-time fighter. Narrative and presentation may be abstract, but they must never obscure the combat rules.

## Product invariants

- Exactly eight ordered cells per fighter.
- Exactly three permitted actions per cell: Hand, Foot and Guard.
- Fifteen procedural phases per cell.
- A fixed logical simulation rate of 60 Hz.
- Cell duration remains within the configured 5–15 second range.
- The simulation is seeded and replay-checkable.
- The current roster contains 29 named fighters; roster slot 30 remains reserved.
- Nine arenas remain the campaign/stage catalog.
- No direct movement or attack controls are introduced during automatic round resolution.

## Anti-patterns

- No fourth combat action or alternate real-time control path.
- No wall-clock reads inside combat rules.
- No unseeded random choices in authoritative simulation.
- No rendering, audio-device or window-system dependencies in the combat core.
- No duplicate fighter/arena catalog where an existing versioned source can be reused.
- No second combat resolver hidden behind the Reaper adapter.
- No silent repair of malformed plans, snapshots, configuration or replay data.
- No blanket allocation bans or object pools without measured need.
- No claims of online rollback, native Reaper execution or parity without executable evidence.

## Architecture contract

The active native runtime remains the shared platform-neutral C++20 combat core. Linux/X11 and Windows/Win32 are host adapters. Reaper supplies the versioned policy, state-projection, signal-journal, replay and conformance layer.

The Reaper layer is not a second source of combat truth. It validates host-produced snapshots and event records, records deterministic checkpoints, and provides an executable contract for future native ABI integration. Until Reaper's source-to-runtime native lowering and the Potreby host adapter pass parity tests, C++ remains the shipped authoritative simulation.

## Data and state ownership

- The combat core owns mutable match state.
- Presentation consumes read-only debug snapshots and typed events.
- Save and replay records are versioned projections; they are not alternate live state stores.
- Fighter and arena definitions remain in the existing versioned catalogs.
- Configuration is validated at the boundary and rejected when incompatible.

## Determinism and replay

- Combat advances only in integer logical ticks at 60 Hz.
- Host wall-clock time may determine how many fixed ticks are due, but may not enter combat decisions.
- Random choices use an explicit seed in the authoritative implementation.
- Replay checkpoints compare logical tick and state digest exactly.
- Diagnostic digests are not cryptographic signatures or anti-cheat proofs.

## Presentation contracts

- The UI explains the current cell, selected action, procedure phase, attack timing and contact result.
- Hitbox, hurtbox and pushbox overlays must describe the geometry used by the resolver.
- Visual, audio and camera reactions consume confirmed events; they do not mutate combat state.
- Product palette and accessibility rules remain defined by the visual standard.

## Verification policy

A feature is complete only when its public contract has positive, negative and boundary tests. Determinism requires same-seed reproducibility and explicit divergence detection. Performance work must be supported by profiling evidence. A clean compile is not a substitute for an in-game visual check.


## Multiple Potreby targets

The repository also carries a legacy five-command DAK policy bridge and a separate integrated DAK C17/Reaper reference target. They are not aliases for the current v0.4.0 C++20 game: action vocabularies, replay records, combat authority and round semantics differ. Preserve each versioned contract until a migration crosswalk and differential replay proof exist. See [Potreby contract lineage](02-Current-Source/v0.4.0/reaper/docs/contract_lineage.md).

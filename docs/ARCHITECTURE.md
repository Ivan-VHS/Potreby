# Potreby reference combat-runtime architecture

> This document describes the retained deterministic combat/replay research foundation under root `src/`. It is not the active game runtime. The default CMake target is the native tactical game in `02-Current-Source/v0.4.0/`.

## Runtime boundaries

```text
Host platform adapter
        |
Input mapping -> normalized InputFrame
        |
FixedStepAccumulator (60 authoritative ticks / second)
        |
CombatSimulation (integer-only deterministic rules)
        |
Replay (.rply) + state hash
        |
Replay diff / regression tests

Separate native product:
02-Current-Source/v0.4.0 -> C++20 / X11 tactical fighting game
```

The reference combat library has no window-system, GPU, controller or filesystem dependency. Platform adapters translate host events into `InputFrame` values and call the accumulator. Rendering consumes snapshots; it must not mutate the simulation.

## Authoritative time and coordinates

- Simulation rate: exactly 60 ticks per second.
- `FixedStepAccumulator` stores elapsed time scaled by 60 and uses a one-billion threshold. It avoids floating point and fractional-nanosecond drift.
- Combat coordinates use signed Q24.8 fixed point (`Fixed`): 256 raw units per world unit.
- The `Tick` counter is a 64-bit unsigned integer.
- Contradictory left/right input cancels. Block takes priority over attack in the same normalized input frame.
- Rendering cadence is independent. The host may call the accumulator at any render rate; it may execute zero, one, or several simulation ticks per render update.

## Combat resolution order

Each authoritative tick follows this order:

1. Increment the tick counter; if hit-stop is active, decrement its counter and freeze fighter state.
2. Normalize both input frames and process controllable movement/guard/attack requests.
3. Update facing, advance frame-based states, and resolve pushbox separation.
4. Re-evaluate facing and gather both attacks' hitbox/hurtbox contacts.
5. Apply gathered contacts in deterministic player order. Contacts are gathered before damage so simultaneous trades are possible.

Hitboxes and hurtboxes are axis-aligned rectangles in fixed-point arena units. Pushbox overlap is split deterministically between the two fighters. Hit-stop advances the global tick but freezes fighter state and movement for the declared number of following ticks.

## Moveset contract

`Manifests/moveset.schema.v1.json` defines the external v1 data shape. `Manifests/default-moveset.v1.json` is the reference example. The C++ `validate_moveset()` checks schema version, non-empty and unique IDs, frame-data bounds, and hitbox geometry before a data-driven moveset is installed. `tools/validate_assets.py` performs manifest-level checks without an external Python package.

## Randomness and state hashing

`DeterministicRng` is PCG-XSH-RR 64/32, algorithm version 1. A replay stores both the algorithm version and seed; changing the algorithm requires a new version rather than silently changing old replay behavior.

`CombatSimulation::state_hash()` uses FNV-1a 64-bit over the authoritative tick, hit-stop counter, and ordered fighter state (health, fixed-point position, facing, state, state timer, and per-attack contact flag). The hash is a regression signal, not a cryptographic integrity mechanism.

## Replay format

`.rply` v1 is a little-endian binary stream:

- `RPLY` magic;
- format version, simulation version, tick rate, PRNG version and seed;
- initial fighter positions, health and hurtbox dimensions, plus move frame data/hitbox parameters;
- contiguous records containing `uint64 tick`, two normalized 4-bit input masks, and `uint64 state_hash`.

Unknown versions, non-contiguous ticks, unknown input bits, non-normalized inputs, and truncated records are rejected. Do not change field order or meaning without incrementing the file format version.

`potreby_replay_smoke` records and replays a deterministic fixture. `potreby_replay_diff A.rply B.rply` reports the first tick whose normalized input or state hash differs.

## Presentation reference

`PixelCanvas` is a CPU-side RGBA8888 pixel surface. The HUD is generated from immutable fighter snapshots. Camera layer IDs `helios_44m` and `industar_50` are declared in `Manifests/presentation-layers.v1.json`; the integer vignette pass is disabled by default.

No audio runtime or audio-production module is part of Potreby. Legacy audio custody metadata, where present in historical manifests, is archival provenance only and is not built or packaged.

## Build and quality boundary

The reference root runtime remains preserved for engineering research. It is not the default game target and its old Windows/Linux matrix is not the current product build contract. The active product build is the native Linux/X11 tactical game; see the root README and `02-Current-Source/v0.4.0/README.md`.

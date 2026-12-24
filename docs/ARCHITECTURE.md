# Potreby runtime architecture

## Runtime boundaries

```text
Duck / host platform adapter
        |
Input mapping -> normalized InputFrame
        |
FixedStepAccumulator (60 authoritative ticks / second)
        |
CombatSimulation (integer-only deterministic rules)
        |                         \
Replay (.rply) + state hash       HUD snapshot
        |                          |
Replay diff / CI smoke             PixelCanvas / optional optical pass
                                   |
                         Host renderer and audio device adapter
```

The combat library has no window-system, GPU, controller, filesystem, or audio-device dependency. Platform adapters translate host events into `InputFrame` values and call the accumulator. Rendering consumes snapshots; it must not mutate the simulation.

## Authoritative time and coordinates

- Simulation rate: exactly 60 ticks per second.
- `FixedStepAccumulator` stores elapsed time scaled by 60 and uses a one-billion threshold. It avoids floating point and fractional-nanosecond drift.
- Combat coordinates use signed Q24.8 fixed point (`Fixed`): 256 raw units per world unit.
- The `Tick` counter is a 64-bit unsigned integer.
- Contradictory left/right input cancels. Block takes priority over attack in the same normalized input frame.
- Rendering cadence is independent. The host may call the accumulator at any render rate; it may execute zero, one, or several simulation ticks per render update.

Example host loop:

```cpp
potreby::FixedStepAccumulator clock;
clock.advance(elapsed_since_last_render, [&] {
    simulation.step(player_one_input_for_next_tick, player_two_input_for_next_tick);
});
```

Input must be sampled/buffered by tick at the platform boundary. Do not reuse one live keyboard state for multiple catch-up ticks unless that sampling policy is intentionally part of the input adapter.

## Combat resolution order

Each authoritative tick follows this order:

1. Increment the tick counter; if hit-stop is active, decrement its counter and freeze fighter state.
2. Normalize both input frames and process controllable movement/guard/attack requests.
3. Update facing, advance frame-based states, and resolve pushbox separation.
4. Re-evaluate facing and gather both attacks' hitbox/hurtbox contacts.
5. Apply gathered contacts in deterministic player order. Contacts are gathered before damage so simultaneous trades are possible.

Hitboxes and hurtboxes are axis-aligned rectangles in fixed-point arena units. Pushbox overlap is split deterministically between the two fighters. Hit-stop advances the global tick but freezes fighter state and movement for the declared number of following ticks.

## Moveset contract

`Manifests/moveset.schema.v1.json` defines the external v1 data shape. `Manifests/default-moveset.v1.json` is the canonical example. The C++ `validate_moveset()` checks schema version, non-empty and unique IDs, frame-data bounds, and hitbox geometry before a data-driven moveset is installed. `tools/validate_assets.py` performs the corresponding manifest-level checks without an external Python package.

## Randomness and state hashing

`DeterministicRng` is PCG-XSH-RR 64/32, algorithm version 1. A replay stores both the algorithm version and seed; changing the algorithm requires a new version rather than silently changing old replay behavior.

`CombatSimulation::state_hash()` uses FNV-1a 64-bit over the authoritative tick, hit-stop counter, and ordered fighter state (health, fixed-point position, facing, state, state timer, and per-attack contact flag). The hash is a regression signal, not a cryptographic integrity mechanism.

## Replay format

`.rply` v1 is a little-endian binary stream:

- `RPLY` magic;
- format version, simulation version, tick rate, PRNG version and seed;
- initial fighter positions, health and hurtbox dimensions, plus move frame data/hitbox parameters;
- contiguous records containing `uint64 tick`, two normalized 4-bit input masks, and `uint64 state_hash`.

Unknown versions, non-contiguous ticks, unknown input bits, non-normalized inputs, and truncated records are rejected. The format is intentionally versioned before online/netcode work begins. Do not change field order or meaning without incrementing the file format version.

`potreby_replay_smoke` records and replays a deterministic fixture. `potreby_replay_diff A.rply B.rply` reports the first tick whose normalized input or state hash differs.

## Presentation and audio

`PixelCanvas` is a CPU-side RGBA8888 pixel surface. The HUD is generated from immutable fighter snapshots. Camera layer IDs `helios_44m` and `industar_50` are declared in `Manifests/presentation-layers.v1.json`; the integer vignette optical pass is disabled by default and must be explicitly enabled.

The PCM16 mixer uses integer Q15 gain and per-voice attack/sustain/release envelopes. It accepts already decoded mono/stereo PCM buffers; a host audio adapter or approved decoder is responsible for WAV file I/O and device output. The source WAV custody index remains `Manifests/audio-source-library.v1.json`; absence from the source checkout is not treated as approval to redistribute or ship a track.

## Build and quality gates

The project is C++20 and builds with CMake 3.20+ on Windows and Linux. `ctest` covers combat boundaries, input normalization, fixed-step cadence, PRNG repeatability, presentation defaults, PCM mixing, moveset validation, and replay smoke. Resource manifest validation runs when Python 3 is available.

No final gameplay screenshots are generated from the headless core. The three preview frames and banner belong to the showcase/release phase and must be captured from an actual runnable presentation build.

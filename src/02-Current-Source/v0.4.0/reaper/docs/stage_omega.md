# Potreby Stage Omega — Reaper contract layer

**Source:** `source/potreby_stage_omega.rpr`  
**Acceptance:** `tests/test_stage_omega.rpr`  
**Contract:** `potreby.stage-omega/v1`

## Role and boundary

Stage Omega implements the engineering principles from the architecture audit in the language used by the project. It does not replace the active C++20 combat resolver and does not create another gameplay engine.

The native C++ core remains the authority for combat decisions. The Reaper module defines validators and value contracts for a compact read-only state projection and event stream, provides strict configuration and replay contracts, and acts as an executable integration oracle. The current C++ host does not yet serialize live snapshots/events into these Reaper records; host-to-contract projection remains a release gate. This is deliberately an explicit boundary: Reaper's documented source-to-native lowering is still incomplete, so the current host does not embed the Reaper interpreter or invoke it once per frame.

## Contracts

| Concern | Reaper implementation | Invariant |
|---|---|---|
| Configuration Vault | `default_config`, `load_config`, `config_valid` | 60 Hz, 8 cells, 3 actions, 15 phases, 5–15 seconds |
| State Vault | `make_state_vault`, `state_vault_commit` | one revision owner, immutable snapshot projection, sequential ticks |
| Typed Signal Vault | `signal_vault_append`, `signal_vault_seal`, dispatch functions | typed rows, monotonic sequence, bounded ring, sealed dispatch |
| Execution Frame | `make_execution_frame`, `advance_host_clock` | integer logical ticks; wall clock is pacing only |
| Deterministic replay | `make_replay_header`, `make_replay_frame`, checkpoint decision | same tick + same digest must match exactly |
| Seeded reference RNG | `rng_next`, `rng_range` | reproducible bounded fixture generation; not a replacement for the C++ RNG |

## Stable records

### Configuration

`[schema, tick_hz, cells, action_count, phases_per_cell, min_cell_seconds, max_cell_seconds, signal_capacity, max_catchup_ticks]`

### Fighter projection

`[fighter_id, selected_action, motion, attack_phase, health, max_health, x, jump_height, facing, attack_elapsed, startup, active, recovery, guard_pressure, guard_pressure_limit, guarding, attacking, hit_applied, special_attack, ultimate_attack, hitbox_active, hitbox_left, hitbox_right, hitbox_bottom, hitbox_top, hurtbox_left, hurtbox_right, hurtbox_bottom, hurtbox_top, pushbox_left, pushbox_right, pushbox_bottom, pushbox_top]`

IDs are 1–29 and are resolved from the locked match configuration/roster catalog; the native `CombatDebugFighter` contains a display name, not a numeric fighter ID. Never derive an ID from a localized name. Action IDs are Hand=0, Foot=1, Guard=2. Motion IDs follow `CombatMotion`; attack-phase IDs follow `CombatAttackPhase`. Each rectangle is ordered `[left, right, bottom, top]`; the validator rejects inverted geometry and rejects an active hitbox unless the fighter is attacking in the Active phase and has not already applied the hit. Geometry is copied from the native `CombatDebugFighter` snapshot.

### Snapshot

`[schema, tick, tick_hz, cell, procedure, procedures_per_cell, cell_elapsed_ticks, cell_duration_ticks, hitstop_ticks, active, finished, fighters[2], last_event_sequence]`

An active cell duration is 300–900 logical ticks. For the native terminal snapshot after the eighth completed cell, cell_index is 8, procedure_index is -1 and cell_duration_ticks is 0; cell_elapsed_ticks retains the eighth cell's completed duration. Procedure index during an active match is -1 before a procedure starts, otherwise 0–14.

The final `last_event_sequence` member is an adapter envelope field, not a member of `CombatDebugSnapshot` itself. The host reads it from the last available `CombatEvent.sequence` (or uses zero when the event stream is empty).

### Event

`[sequence, tick, event_type, cell, procedure, actor, damage]`

Event type IDs follow the native `CombatEventType` declaration: CellStarted=0, ProcedureStarted=1, ComboActivated=2, AttackStarted=3, HitConnected=4, AttackBlocked=5, CounterConnected=6, GuardBreak=7, CellCompleted=8, RoundCompleted=9. Actor is -1 for system events, 0 for player one and 1 for player two. The native resolver increments `current_cell` to 8 before emitting RoundCompleted, so cell index 8 is permitted only for event type 9.

The adapter stamps `tick` from the authoritative snapshot captured alongside the event record; the current native `CombatEvent` type does not contain a tick member. Its human-readable `message` is deliberately not part of this numeric contract: consumers branch on the stable event type and build localized presentation independently.

### State Vault

`[schema, config, revision, checksum, snapshot]`

Commits require the next logical tick, unchanged fighter identities and a nondecreasing native event sequence. A rejected commit returns `[false, original_vault]`.

### Signal Vault

`[schema, capacity, next_sequence, sealed, dispatch_cursor, events]`

The append operation rejects malformed/out-of-order events and all writes while sealed. The ring buffer retains the newest events without resetting the sequence. Sealing freezes the batch and initializes its cursor; each dispatch call returns the next event together with a new vault whose cursor has advanced. Finishing requires the cursor to equal the batch length, then opens an empty appendable journal.

### Replay header

`[schema, tick_hz, seed, stage_id, player_one_id, player_two_id, player_one_plan, player_two_plan]`

Seed is an unsigned 32-bit integer. Stage IDs are 1–9 and fighter IDs are 1–29; fighter IDs must be distinct. Each plan contains exactly eight Hand/Foot/Guard actions.

### Replay frame

`[tick, cell, procedure, state_config_checksum, event_sequence]`

Cell is 0–7 while the match is resolving and 8 for the terminal checkpoint; cell 8 cannot appear before tick 2400 (eight minimum-length cells). Procedure is -1 before a procedure starts, 0–14 during a procedure, and must be -1 when cell is 8. The digest covers both the state snapshot and validated configuration; it is a deterministic divergence detector, not a cryptographic signature.

## Verification

Install the Reaper package/runtime using the Reaper repository's documented workflow, then run:

```sh
reaper --check reaper/source/potreby_stage_omega.rpr
reaper reaper/tests/test_stage_omega.rpr
reaper reaper/tests/test_public_api.rpr
```

The Potreby CMake project auto-registers the Stage Omega acceptance test when the `reaper` executable is available on `PATH`. No Reaper dependency is added to the default native game build.

## Contract lineage

The repository contains separate DAK policy/C17 targets with different action vocabularies and replay mechanics. Stage Omega applies only to the active v0.4.0 C++20 target; see [contract lineage](contract_lineage.md) before attempting cross-target migration.

## Explicit non-claims

- This contract layer is not a native Reaper ABI binding.
- It does not run inside the C++ render loop.
- It does not prove full parity with the C++ combat resolver.
- Its LCG is for repeatable reference fixtures, not the active combat RNG.
- Its checksum is a deterministic comparison digest, not a cryptographic integrity primitive.

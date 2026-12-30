# Host adapter contract

Potreby has two deliberately separate execution surfaces:

1. The shipped native C++20 core owns the authoritative 29-fighter combat state and deterministic 60 Hz procedural round.
2. The Reaper modules provide policy/reference contracts, validators for the proposed read-only state projection, typed event journaling and replay conformance. The current C++ host does not yet feed live snapshots/events into these Reaper records. They do not replace the C++ resolver or run inside the native render loop.

The .rpr API retains historical compatibility functions (new_local_match, tick_local, the timed v2 round and the earlier contact round). New integrations should use the Stage Omega contracts for the current native game's eight-cell / three-action record shape, not infer that the older prototype engines are behaviorally identical to the active C++ resolver.

## Canonical product invariants

- Exactly eight ordered cells.
- Exactly three actions: Hand=0, Foot=1, Guard=2.
- Fifteen procedural phases per cell.
- Fixed logical rate: 60 Hz.
- Per-cell duration: 5–15 seconds (300–900 ticks).
- 29 named fighters; ID 30 remains reserved.
- Nine arenas.

## Legacy Reaper simulation records

The older Reaper prototypes remain available for compatibility:

### Three-input fighter prototype

Fighter: [id, name, archetype, x, facing, hp, stamina, meter, state, state_frame, attack_button, hit_landed, combo_count, guarding, round_wins, score]

World: [player1, player2, tick, timer_frames, round, phase, hitstop, stage_id, round_winner_id, player1_rounds, player2_rounds]

Input: [horizontal_axis, guard_held, button_edge]

### Eight-slot hop/contact prototype

The dedicated legacy Reaper mode is documented in [round_8slots.md](round_8slots.md). Its actions are Punch/Kick/Guard and its contact/recovery rules are a separate prototype; do not treat them as a parity implementation of the current Hand/Foot/Guard C++ combat.

## Stage Omega Reaper contract

See [stage_omega.md](stage_omega.md) and source/potreby_stage_omega.rpr.

- Configuration is fail-closed and pins the current product invariants.
- State Vault accepts read-only native snapshots and only commits sequential ticks for the same fighter identities.
- Signal Vault stores typed event rows, bounds retention, enforces monotonic sequences and seals the current batch during dispatch.
- Execution frames contain tick, state revision/checksum and event-journal position.
- Replay checkpoints compare tick and state digest exactly; the digest is diagnostic, not cryptographic.
- Host wall-clock elapsed time is converted into whole logical ticks by the integer clock. It never enters combat rules.
- A seeded LCG is provided only for deterministic Reaper fixtures. It is not claimed to match the native C++ RNG.

### Snapshot / fighter / event rows

See the exact positional layouts and bounds in stage_omega.md. The Reaper module validates the compact projection produced by a future native host adapter; it does not fabricate state or replay files by itself. The adapter must obtain numeric fighter IDs from the locked match configuration (the debug snapshot exposes display names only), pair event reads with the authoritative snapshot tick (native CombatEvent has no tick field), and must not use localized event message strings for control flow.

## Host responsibilities

1. Sample and normalize player plans before the round begins.
2. Advance the native simulation in fixed 60 Hz steps; use wall time only for pacing.
3. Publish read-only snapshots and typed combat events to presentation/debug tools.
4. Render state using the native pixel-art/sprite pipeline.
5. Let presentation react to confirmed events without mutating combat state.
6. Persist campaign/save state outside the combat resolver.
7. Implement online rollback only in a host/network layer after deterministic cross-runtime parity has been proven.

## Parallel DAK contracts

The five-command policy in `03-DAK-Integration` and the C17 Reaper policies in `integrated/DAK/projects/potreby` are separate versioned targets. They are intentionally not routed through this v0.4.0 three-action validator. See [contract lineage](contract_lineage.md).

## Build and verification boundary

When the Reaper CLI is installed, the Potreby CMake project discovers it and registers potreby.reaper-stage-omega and potreby.reaper-public-api with CTest. The default native build does not acquire a Reaper dependency.

The Reaper runtime currently depends on its documented package/runtime. Its source-to-native lowering and end-to-end DABI64 source support are not complete enough to claim embedded execution. Therefore:

- no Python or Reaper interpreter is launched by the native game;
- no per-frame IPC bridge is claimed;
- no full combat parity is claimed;
- no live C++-to-Reaper snapshot/event bridge is claimed yet;
- the Reaper files are executable contract tests, not the shipped simulation backend.

# Potreby consumer boundary for HYR runtime v2

**Task:** `2027-01-01-hyr-reaper-runtime-expansion-v2`  
**Owner:** Potreby — native C++20 gameplay and content integration.

## Authority

Potreby owns fighter roster, moves, balance, match rules, round flow and game-specific hit policy. HYR C17 owns the runtime world only when the game selects it as the single world authority. Reaper owns deterministic policy and validation. The new utility-AI module returns a proposed action ID; it does not mutate fighter state.

## Integration sequence

1. Convert player/AI intent into a versioned command with world generation, monotonically increasing sequence, tick and generation-qualified entity handles.
2. Validate the command in Reaper.
3. Revalidate and apply the command through the native HYR/C++ consumer boundary.
4. Read native contact receipts; never infer hits from render-frame overlap.
5. Feed confirmed events into Reaper transition/animation policy and the VentuSample cue mapping.
6. Store ordered input and native snapshot digests for rollback/replay.

## Acceptance tests

- Stale generation handle is rejected after slot reuse.
- Duplicate or regressing command sequence is rejected.
- Same AI inputs/actions choose the same action and score.
- Render-graph or animation transitions cannot mutate the combat world.
- A confirmed hit requires a native physics receipt.
- Replay records preserve per-player input ordering and the rules revision.

The current task defines the consumer boundary; it does not claim a built/linked C++20 game target has adopted every new module.

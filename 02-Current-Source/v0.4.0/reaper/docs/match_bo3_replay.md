# Potreby — BO3 match and replay integrity

Status: Reaper reference-runtime module; not part of the default C++20 game target.

## Files

- source/potreby_replay.rpr — deterministic replay input validation and world checksums.
- source/potreby_match_bo3.rpr — round reset, BO3 result aggregation, streak maxima and final replay digest.
- tests/test_match_bo3.rpr — contract tests for the BO3/replay layer.

## Replay contract

The replay log is a positional row:

    [seed_hash, p1_slots, p2_slots, frames, expected_match_hash]

Each player plan has exactly eight action packets. A packet keeps the existing engine ABI:

    [horizontal_axis(-1/0/1), guard_held(bool), button_edge(0/1/2/3)]

A replay frame is:

    [round_tick, round_no, elapsed_microseconds, p1_slot_index, p2_slot_index]

elapsed_microseconds follows the exact 60 Hz integer cadence:
floor(tick * 1,000,000 / 60) - floor((tick - 1) * 1,000,000 / 60).
This alternates 16666/16667 microseconds and totals exactly one second per
60 ticks. The simulation still receives exactly one step_world call per replay
frame; host render cadence never enters combat state.

Frames are ordered by round and tick. Tick numbering restarts at one at each
round. A finished 2:0 match must not contain a third-round frame tail.

## Match semantics

- Maximum of three rounds; each round has a 2700-tick limit.
- HP is restored to base_hp before every round.
- HP, attack state, guard state, combo/streak and fighter positions are reset
  at each round boundary. Stamina and meter carry forward from the previous
  round. The eight-slot player plans are outside the round state and are reused
  unchanged in every round.
- A player wins the match immediately after their second round win.
- Draws increment draws only. They do not change either win count.
- After round three, the side with more round wins wins the match; equal win
  counts produce match_draw.
- Equal HP at a terminal round and a simultaneous knockout are normalized to a
  draw. This overrides the legacy engine's player-one timer-tie preference.

## Hash construction

The digest is deterministic and order-sensitive. It folds:

1. The replay seed and all fields of all eight slots for both players.
2. For every frame: tick, round, integer duration, both selected slot indices,
   and the post-step world_checksum.
3. For every round: round number, outcome code, remaining HP, round-best
   streaks, ticks used and the round digest.

The implementation reuses the bounded polynomial checksum_fold contract
from potreby_replay.rpr (modulus 1000003). This is a deterministic replay
checksum, not a cryptographic hash or an authentication mechanism. It is
intended to detect accidental replay divergence and mismatched replay inputs;
do not use it as a security signature.

## Public Reaper API

run_match_bo3(base_round, replay_log, base_hp) returns the match-state row:

    [round_no, 3, p1_wins, p2_wins, draws,
     p1_match_best_streak, p2_match_best_streak, outcome, history[3], replay_hash]

verify_replay_match(base_round, replay_log, base_hp) returns:

    [verified, actual_match_state, expected_hash, diagnostic]

Each history entry is either an empty row (round not played) or:

    [round_no, outcome, p1_hp, p2_hp, p1_best_streak,
     p2_best_streak, ticks_used, round_hash]

The replay verifier compares actual_match_state[9] with the
expected_match_hash field of the replay log. Structural and ordering
violations are rejected before simulation.

## Test

Run tests/test_match_bo3.rpr with the Reaper v1 reference runtime, alongside
the existing Potreby Reaper tests. The top-level CMake target remains the
native C++20 game; this module does not add a second game executable.

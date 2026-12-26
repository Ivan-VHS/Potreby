# Potreby Adaptive Opponent AI Upgrade v2

**Role:** readable, fair and adaptive fighting-game opponent intelligence.

## Current baseline

`potreby_ai.rpr` is a deterministic rule controller. It reacts to distance, current attack state, difficulty and special-meter availability. It is not a learned policy and has no match-history model. Keep it as the deterministic fallback and reference baseline.

## V2 opponent architecture

- **Per-match observation:** distance bands, player movement direction, guard frequency, attack type/frequency, special usage, recovery windows and round state.
- **Short-horizon adaptation:** update bounded counters and exponential moving averages; do not retain personal data across matches by default.
- **Policy selection:** choose among authored tactics (approach, spacing, punish, guard, pressure, retreat, meter conserve) using observed behavior and fighter-specific move constraints.
- **Difficulty control:** adjust reaction delay, prediction horizon, action variety and adaptation rate; do not grant hidden damage, extra resources or impossible frame data.
- **Personality profiles:** readable archetypes with different risk tolerance, spacing, combo preference and defensive discipline.
- **Explainability:** deterministic decision trace in debug builds: selected tactic, inputs observed, legality checks and reason code.
- **Fairness guard:** the policy receives only the same public simulation state available to a player/AI participant; it cannot read future inputs or bypass the combat engine.

## Learning strategy

Start with interpretable online statistics and a finite-state policy. Add contextual bandits only after the observation schema, reward function and replay harness are stable. Reinforcement learning is an optional research experiment; it must ship behind a deterministic policy fallback and pass seed/replay conformance. Never train on private user data without explicit opt-in.

## Testing

Replay identical matches and verify deterministic output for a fixed seed. Test players who spam guard, jump/retreat, heavy attacks, specials and repeated movement. Measure tactic diversity, punish correctness, damage fairness, adaptation latency and difficulty separation. Fuzz malformed state and confirm invalid state returns a safe fallback input.

## Delivery

P1 stateful match profile and tactical decision trace.

P2 adaptive counters and authored policy selection.

P3 difficulty calibration and replay-based evaluation.

P4 optional learned policy adapter with deterministic fallback and explicit dataset governance.

The combat engine remains authoritative for move legality, frame timing, hitboxes, resources and damage. AI only chooses legal input packets.
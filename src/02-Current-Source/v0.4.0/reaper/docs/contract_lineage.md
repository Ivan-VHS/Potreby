# Potreby contract lineage and migration boundaries

This repository currently contains multiple Potreby targets. They share a product name and some combat vocabulary, but they do **not** share one state machine or one wire format. Treating them as one schema would silently change gameplay and invalidate existing replay, input and host contracts.

## Target A — current v0.4.0 native game

**Canonical source:** `02-Current-Source/v0.4.0`  
**Combat authority:** C++20 `ProceduralCombat`  
**Reaper contract:** `reaper/source/potreby_stage_omega.rpr`

- Two fighters submit exactly eight cells.
- Each cell selects Hand=0, Foot=1 or Guard=2.
- Each cell resolves through 15 procedural phases.
- The combat clock is integer 60 Hz; cell durations are seeded and bounded to 5–15 seconds.
- The native debug snapshot exposes fighter timing and the actual hitbox/hurtbox/pushbox rectangles. The debug snapshot itself contains display names, not stable numeric roster IDs; the host resolves fighter IDs from the match's locked catalog/config. The Reaper snapshot row's final `last_event_sequence` field is an adapter envelope derived from the separately exposed native event stream.
- Stage Omega validates a versioned read-only projection of that state and the event/replay records. It does not own mutable combat state.

This is the only target described by the Stage Omega snapshot schema in this PR.

## Target B — legacy DAK policy bridge

**Source:** `03-DAK-Integration/potreby-dak-stage.rpr`  
**Schema:** `03-DAK-Integration/dak.potreby-combat.v1.schema.json`  
**Native authority:** DAK C17 combat module / shared DAK Game Engine

This policy has a distinct command vocabulary:

- Neutral=0
- Light=1
- Heavy=2
- Special=3
- Guard=4

Its schema also pins a 99-second round, best-of-three adjudication, Q16.16 combat values and its own simultaneous-hit/guard/combo rules. Those commands must not be translated into the current v0.4.0 three-action cell enum by integer cast or by reusing the Stage Omega plan validator.

The existing policy and schema are left untouched.

## Target C — integrated DAK C17 module and Reaper reference match cycle

**Source:** `integrated/DAK/projects/potreby`  
**Native authority:** `src/combat.c`, the C17 `dak_potreby_combat` library  
**Existing Reaper references:** `policy/combat_policy.rpr`, `policy/round_director_policy.rpr`, `policy/match_cycle_v1.rpr`

This target has its own input schema for the Ivan/Mora fighters, C17 runtime state, replay file and procedural round director. The Reaper match-cycle reference also defines an independent 99-second / BO3 loop, body-contact checks, two hash lanes and its own frame schedule. The round director has five categories (Hand, Leg, Guard, Footwork, Breath) and is restricted to AI-controlled slots.

Although the match-cycle has an eight-cell Hand/Leg/Guard vocabulary and 60 Hz clock, its 42-frame cell schedule, movement/contact resolver, round adjudication and replay payload differ from the current v0.4.0 implementation. Similar labels are not proof of deterministic parity.

Those C17 policies, tests and schemas are left intact by this PR.

## Integration rule

Do not merge these three targets by renaming fields or casting action IDs. Before any consolidation, produce a versioned migration crosswalk that specifies:

1. the chosen authoritative runtime and roster;
2. action/plan translation and any lossy mapping;
3. tick, cell, phase, timer and terminal-state semantics;
4. collision and damage authority;
5. deterministic RNG algorithm, seed derivation and digest;
6. input, save and replay serialization versions;
7. native host ownership and rollback semantics.

Only after those mappings exist should adapters be added and differential replay fixtures be executed. For Target A, the adapter also stamps the native event sequence/tick envelope: `CombatEvent` exposes sequence/type/cell/procedure/actor/damage/message but no tick field, so the host pairs event reads with `CombatDebugSnapshot.authoritative_tick`. Event message text is presentation data, not a control contract. Until then, keep each target's schema stable and let Stage Omega govern only Target A.

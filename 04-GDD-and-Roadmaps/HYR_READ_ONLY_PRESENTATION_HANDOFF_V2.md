# Potreby ↔ HYR read-only presentation handoff v2

**Contract:** potreby.hyr.read-only-presentation/v2  
**Match authority:** Potreby C++20  
**Reusable runtime:** HYR C17  
**Policy/AI contract:** Reaper  
**Platform host:** Duck user-space providers

## Decision

Potreby remains authoritative for the complete match and fighter simulation. HYR may provide a bounded clock/rendering projection and broad-phase diagnostics. This interface must never create a second mutable match or duplicate Potreby's combat resolver.

## Snapshot envelope

A publication is immutable for one committed Potreby tick and includes:
- schema/version and session generation;
- source commit/profile identifier;
- authoritative tick index and tick rate;
- stable snapshot sequence and source-state digest;
- fighter/entity handles with generations;
- transform/pose values needed for rendering;
- animation clip/frame identifiers and presentation flags;
- bounded resource references resolved by the host;
- capacity/count fields for every variable-length section.

The envelope excludes damage decisions, unconfirmed contacts, private AI state, asset paths and device pointers unless a separate capability contract authorizes them.

## Consumer transaction

1. Potreby commits one authoritative match step.
2. The bridge reads a consistent immutable snapshot for that exact tick.
3. HYR validates session generation, entity generations, version and capacities.
4. The presentation builder derives draw commands without mutating match state.
5. The host renders into a validated caller-owned surface.
6. Any capacity or stale-generation error returns before the bridge advances its cursor or consumes the snapshot.

## Combat authority and collision evidence

Potreby alone confirms hitbox/hurtbox/pushbox interactions and applies damage, stun, hitstop, parry, guard, round and replay decisions. HYR contact pairs are candidate/debug evidence and cannot trigger damage. Reaper's decision output must pass through Potreby's existing command queue.

## Required tests

- duplicate tick submission is rejected or deterministically idempotent;
- stale session and entity generations fail closed;
- a small output buffer does not partially advance the snapshot cursor;
- a missing animation/resource reference reports a presentation fallback without changing match state;
- the same snapshot produces the same sorted draw-command digest;
- HYR broad-phase candidates never alter Potreby's damage or round state;
- Potreby's replay digest is unchanged when HYR rendering is disabled.

## Implementation note

Potreby's existing HYR integration map and DAK adapter are upstream reference points. This v2 document sharpens the read-only handoff contract; it is not evidence that all fields above are already implemented.


## Version pin and compatibility guard

The existing DAK/Potreby integration note records a vendored HYR snapshot tied to Reaper commit dbb58c87842de138f8ffad817e0806491649899b. The HopeYouRise consolidation imports the current standalone C17 source family from Reaper commit f1dd48377460c7ea7e2ebce82288191e0d8aec23. These are different source revisions.

Do not refresh Potreby's vendor directory by copying the newer source snapshot directly. First compare public headers, structure sizes, serialization, fixed-step semantics and host adapter expectations; then compile the Potreby adapter and run its deterministic combat/replay regression suite. Until that evidence exists, the current vendored Potreby version remains pinned and authoritative.

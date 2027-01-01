# Potreby → HopeYouRise read-only presentation binding v1

**Task:** 2027-01-01-hyr-zig-native-profile  
**Game authority:** Potreby C++20 runtime  
**Preview consumer:** HopeYouRise Studio  
**Mutation policy:** forbidden in the HYR preview path

## Ownership

Potreby retains ownership of its match state, roster, combat rules, animation timing, game assets and balance. The HYR editor may consume a read-only scene/presentation snapshot for review, camera blocking or frame comparison. It must not write transforms, spawn/despawn fighters, advance Potreby simulation or rewrite a match result.

Do not attach a second mutable HYR world to the same Potreby match. The adapter is a one-way presentation projection.

## Snapshot envelope

A snapshot should include:

- schema and producer version;
- Potreby build/source revision;
- match/session identifier;
- simulation tick and deterministic state digest;
- ordered presentation entities with stable consumer-safe IDs;
- position/orientation/render bounds and asset references;
- camera state and declared coordinate convention;
- optional event markers with tick and monotonic sequence;
- provenance and export timestamp.

The producer emits immutable bytes or a caller-owned read-only view. HopeYouRise validates bounds and schema before it presents the snapshot.

## Handle and identity rules

Potreby IDs are not HYR entity handles. The adapter must not cast a Potreby identifier into HyrHandle. Any preview-side HYR entity receives a fresh preview world ID and is tagged with the source snapshot identity. A reload invalidates all preview handles from the prior snapshot.

## Reconciliation

If a snapshot is stale, malformed or refers to missing content, show the last known good presentation and report the failure. Never mutate the source game to make a preview load. Replaying game logic remains a Potreby responsibility.

## Acceptance

- Export one deterministic snapshot from a fixed Potreby replay tick.
- Verify the exported state digest matches the source game's digest.
- Import into a separate HYR preview document.
- Assert that editing or deleting preview objects has no effect on Potreby state.
- Assert stale snapshot IDs and schema mismatches are rejected.

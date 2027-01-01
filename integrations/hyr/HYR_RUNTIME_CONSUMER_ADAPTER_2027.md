# Potreby × HYR runtime consumer adapter — 2027

**Product:** Potreby fighting game  
**Engine:** HopeYouRise (HYR)  
**Authority:** Potreby owns match state and combat outcomes.  
**Status:** consumer integration specification; not a live-window implementation claim.

## Runtime boundaries

Potreby is the authoritative owner of fighter state, moves, damage, rounds, hit confirmation, rollback/replay and game-specific content. HYR supplies reusable presentation, camera, animation, render-list and optional physics services.

The existing Potreby adapter contract remains external-world presentation:
- `can_mutate_hyr_world: false`;
- no second authoritative HYR world for the same fight;
- no model output executed as a gameplay command;
- no device or network authority in the adapter.

## ECS mapping

When Potreby publishes a frame snapshot, the adapter maps stable game entity IDs and generations into presentation records. Use HYR ECS entities only for engine-owned presentation objects (camera targets, effects, debug visualizers or editor previews), never as a competing fighter/combat database.

The mapping is explicit:
- Potreby fighter generation → presentation source identity;
- pose/animation state → HYR clip/frame request;
- approved visual asset ID → opaque resource identity;
- position/layer/tint → renderer-neutral draw intent;
- tick/sequence → stale-frame and ordering checks.

No raw game pointers, filesystem paths or device handles cross the contract.

## Scheduling and animation

Potreby advances the authoritative fixed 60 Hz match tick. Rendering may interpolate snapshots, but render FPS, camera shake, particles, animation blending and worker completion order must not modify match state. A hitstop frame freezes the game-selected presentation clock where required; it must not cause a second engine simulation tick.

## Qualification tests

Add adapter tests for stale fighter generation, missing clip/asset identity, out-of-order frame sequence, undersized snapshot buffers, hitstop presentation freeze, and deterministic output order. Compare replay hashes before and after enabling presentation integration to show that rendering cannot mutate the fight.

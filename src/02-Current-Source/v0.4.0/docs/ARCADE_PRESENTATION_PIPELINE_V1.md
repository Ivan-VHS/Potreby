# Potreby — Arcade Presentation Pipeline v1

**Status:** implementation branch; CI and in-game visual qualification required  
**Runtime:** native C++20, X11 presentation host  
**Primary contract:** one deterministic combat simulation, one presentation-only effects director  
**Date:** 2026-12-30

## 1. Purpose

This document defines the next presentation layer for Potreby. The target is a high-clarity 2D arcade fight: authored-feeling motion, readable anticipation and recovery, forceful hit confirmation, deliberate camera language, layered stage atmosphere and controlled post-processing. The system is designed for the current native renderer rather than a parallel web view, embedded browser, HTML canvas or JavaScript runtime.

The pipeline must make the existing eight-cell tactical format feel like a complete arcade match. It must not turn the game into a conventional real-time fighter.

## 2. Immutable gameplay boundary

Each participant locks exactly eight ordered cells. Each cell contains one action from the existing three-action vocabulary:

- Hand (P)
- Foot (K)
- Guard (G)

The authoritative combat runtime resolves the locked plans autonomously at 60 Hz. Each cell traverses fifteen procedural phases. The simulation remains responsible for movement, attack windows, contact geometry, blocks, counters, guard pressure, knockback, wall interactions, hitstop decisions, combo routes, special routes, health and match outcomes.

The presentation system receives already-resolved events and sampled fighter state. It may not:

- write to fighter health, position, guard pressure or plan cells;
- create, remove, delay or reorder combat events;
- decide whether an attack hit;
- change the 60 Hz clock or input lock;
- use presentation random numbers as combat seeds;
- create a new direct-movement or extra-button control scheme.

A render hitch may reduce visual smoothness. It must never change the winner, damage, event stream or replay result.

## 3. Module ownership

The new source/arcade_fx.hpp and source/arcade_fx.cpp implement a renderer-agnostic presentation director. The module owns bounded visual state and exposes a read-only ArcadeFxFrame.

The module is deliberately independent of Xlib. It can be unit-tested without opening a window, and a future native host can consume the same state without inheriting the X11 implementation.

### 3.1 Event input

Every cue is keyed by the monotonic combat-event sequence for the current round. A duplicate or stale sequence is rejected. A new round calls reset() and supplies a visual-only seed.

Supported cues:

| Cue | Intended reading | Visual weight |
|---|---|---|
| Hit | clean, ordinary contact | concise spark burst and small ring |
| Counter | a tactical reversal | brighter burst, double ring, sharper camera impulse |
| Block | successful defence / contact | short low-energy dust and cool ring |
| GuardBreak | defensive system collapse | shard burst, strong camera impulse and chromatic edge |
| Signature | character-specific route | layered ember burst and restrained cinematic framing |
| Desperation | low-health route | highest sustained impact envelope |
| RoundFinish | terminal result | broad burst and longer framing envelope |

The event sequence gate is intentionally strict. If an event source restarts its sequence, the caller must reset the director at the same round boundary.

### 3.2 Deterministic visual randomness

Visual particles use a private SplitMix64 stream. Resetting the director with the same seed and feeding the same ordered cues produces the same particle placement and motion. The seed is never read by the simulation, and visual state is never added to combat checksums.

This property makes screenshots, bug reproduction and visual regression fixtures repeatable without confusing visual determinism with combat determinism.

## 4. Time model and stability

The director advances at a fixed 120 Hz presentation step. Render-frame deltas are accumulated; a 60 Hz display normally advances two presentation steps per frame. Elapsed time is clamped and no advance call can run an unbounded catch-up loop.

The combat clock remains at 60 Hz and continues to own all authoritative actions. Presentation time can be paused with the fight or advanced independently by a future replay viewer. A renderer must not call advance() from inside a drawing primitive or advance the same frame twice.

Particles use bounded semi-implicit integration:

1. decrement lifetime;
2. apply vertical acceleration;
3. apply small horizontal and vertical drag;
4. integrate position and rotation;
5. deactivate the slot when its lifetime reaches zero.

Rings expand while their normalized lifetime falls. Camera, flash and lens envelopes use exponential decay, so their presentation does not depend on the exact number of draw calls.

## 5. Memory and performance budgets

The first implementation has no per-frame heap allocation:

| Resource | Hard capacity | Ownership |
|---|---:|---|
| Particles | 384 | ArcadePresentationFx |
| Impact rings | 24 | ArcadePresentationFx |
| Particle update | fixed scan of 384 slots | presentation step |
| Ring update | fixed scan of 24 slots | presentation step |
| Event de-duplication | one 64-bit sequence | director |
| Random stream | one 64-bit state | director |

When a pool is full, a new cue replaces the slot with the least remaining normalized lifetime. A burst therefore remains bounded during stress scenes. A missing visual slot never blocks or postpones a combat event.

The native renderer should draw only active slots. It should not allocate a new particle container, build dynamic shader source, decode a texture or scan the full fighter roster from inside the per-particle loop.

### 5.1 Frame-time target

The effects layer should stay within a small fraction of a 16.67 ms frame on a typical desktop CPU. This is an acceptance target, not a measured claim. Measure a release build with:
- no active effects;
- one hit burst;
- simultaneous multi-hit and counter bursts;
- repeated guard-break/signature cues;
- the particle and ring budgets saturated.

Record median and 99th-percentile frame time. The presentation target is a stable 60 Hz host loop, not a benchmark score obtained by disabling the actual renderer.

## 6. Camera and lens language

The director outputs camera offset and zoom as presentation values. The host applies them to the arena composition and fighter presentation only. HUD text, slot plans and health bars should remain screen-space elements.

Camera movement uses decaying impulses rather than a continuous random walk. This prevents sustained jitter during long cells and makes strong contacts legible. Zoom is constrained to a narrow range; it should read as impact emphasis rather than a nauseating camera punch.

Chromatic shift and vignette are envelopes for the renderer. They must be reduced or disabled by an accessibility setting in a later options pass. Do not simulate chromatic aberration by duplicating all text and UI labels; keep it in the combat image layer.

Cinematic bars are reserved for high-weight events. They must not cover cell numbers, health, guard pressure, subtitles or accessibility-critical combat feedback.

## 7. 2D post-processing contract

The current X11 host is a CPU 2D renderer. It can provide stylized post effects with native drawing primitives, but it does not expose a programmable GPU shader pipeline. The initial host integration therefore uses restrained, deterministic approximations:

- Impact rings: multi-width expanding outlines at contact coordinates.
- Spark and ember trails: short line segments with a small bright head.
- Camera impulse: offset and scale the playfield presentation; do not transform the HUD.
- Vignette: subtle edge darkening or inset outlines around the arena, not a black frame around the entire UI.
- Scanlines: low-contrast, optional lines over the arena image only.
- Chromatic accent: sparse colored echoes on large rings or impact streaks, not full-screen text ghosts.
- Hit flash: brief, localized or edge-weighted confirmation; avoid a persistent white window border.

These approximations are not advertised as bloom shaders, HDR, motion blur or a GPU compositor. A later GPU backend may implement the same ArcadeFxFrame contract with true separable bloom, tone mapping, subpixel chromatic aberration and temporal effects.

## 8. Motion and character identity

The existing 29-fighter motion library and ProceduralAnimationMixer remain the base for native skeletal movement. The intended runtime mapping remains explicit:

- idle and breathing;
- walk, run, backstep and dash;
- jump anticipation, flight and landing;
- distinct right/left hand actions;
- distinct right/left leg actions;
- guard and parry;
- combo routes;
- signature and ultimate routes;
- hit reaction, fall, get-up and defeat.

Character profiles should preserve individual cadence, reach, guard height, weight and recovery personality. The same action may share a timing contract while retaining different pose curves and follow-through.

Animation advancement must use simulation ticks or an explicit presentation clock, never the number of calls made to drawFight(). A paused fight should freeze the active fighter pose and combat FX unless the UI explicitly chooses to keep menu-level idle motion running.

The AnimationCatalog and sprite atlas remain authoritative only for frames with valid metadata. A single neutral portrait or pose is not a walk cycle, a kick, a block or a production clip.

## 9. Art asset release gate

The current 15-cell pose atlas is a reference asset. It does not define a production animation set for the fifteen additional roster entries. The rest of the roster uses the existing procedural renderer. This implementation does not fabricate frame rectangles or pretend that a concept strip contains export-ready source frames.

A production sprite sheet must have:
- transparent RGBA pixels;
- exact per-frame rectangles and no bleed;
- stable pivot and foot baseline;
- duration ticks and loop policy;
- canonical fighter ID;
- named clip and facing;
- distinct left/right limb action metadata;
- validated hitbox/hurtbox or an explicit runtime geometry binding;
- review for anatomy continuity, scale, palette and silhouette;
- a provenance and license record.

Required clip families are listed in docs/SPRITE_ATLAS_PRODUCTION.md. The production validator remains the release gate for the complete roster. Incomplete frame data must continue to fall back to the procedural rig.

## 10. Training and diagnostic presentation

The next Training iteration should expose the existing combat facts rather than invent a second combat interpreter:

- locked eight-cell plans for both participants;
- current cell and one of fifteen procedures;
- startup, active and recovery phase;
- attack side and selected action;
- current hitbox, hurtbox and pushbox;
- contact zone and blocked / connected result;
- combo route and signature activation;
- a seeded replay with stable event sequence;
- presentation FX toggle and camera/scanline intensity.

Debug geometry must come from the simulation snapshot. The UI must not approximate collision rectangles and label them as authoritative hitboxes.

## 11. Accessibility and player comfort

The default experience should be readable without relying on flashes. Color is supplementary; hit, block, counter and guard-break messages need text or shape differences. Avoid rapid full-screen white flashes, high-frequency strobing and unbounded camera shake.

Recommended options for the next UI settings pass:
- reduced camera shake;
- reduced flashes and chromatic shift;
- scanlines off;
- cinematic bars off;
- particles reduced to 25% or disabled;
- high-contrast state labels;
- pause freezes all combat presentation.

No critical combat result should be communicated only by a red/green color change.

## 12. Test plan

The native unit suite covers:
1. clean reset and neutral camera state;
2. duplicate and stale event suppression;
3. same-seed reproducibility;
4. hard particle and ring capacities;
5. cue hierarchy and visual weight;
6. rejection of invalid deltas and finite position guarantees;
7. particle and ring expiration;
8. fixed-step consistency across render partitions.

Repository acceptance must additionally run the existing Debug and Release CTest suites, sanitizer suite, native UI checks, sprite manifest validators, asset/data validators, package verifier and an interactive X11 review.

A passing unit test does not prove visual quality. A successful compilation does not prove a finished game. The release owner must inspect the actual fight window at native resolution and compare recorded clips for idle, hand strike, kick, guard, counter, guard break, signature, desperation and round finish.

## 13. Integration notes

The main host should:
1. reset the director when a round starts;
2. convert combat events to cues in syncProceduralCombat();
3. advance the director from the host tick, not from the drawing functions;
4. read the director frame once per render;
5. apply camera values to the playfield only;
6. draw active rings and particles in the combat image layer;
7. keep the HUD and eight-cell plan in screen coordinates.

The effects director is a view of the combat event stream. It is not a substitute for the simulation, a replay authority, or an anti-cheat mechanism.

## 14. Deferred production work

This branch establishes a bounded presentation core. It does not by itself complete:
- all 29 action-labelled sprite atlases;
- per-move and per-limb production collision geometry;
- GPU shader post-processing;
- full Training frame-data/replay UI;
- authored multi-plane arena art and verified parallax;
- full accessibility settings UI;
- Windows host integration and cross-host visual parity;
- online play, rollback or network determinism.

Those items remain separate acceptance milestones. The project must not mark itself production-ready until the complete Debug/Release/sanitizer gates pass, a real in-game review is signed off, and the required content and platform gates are satisfied.

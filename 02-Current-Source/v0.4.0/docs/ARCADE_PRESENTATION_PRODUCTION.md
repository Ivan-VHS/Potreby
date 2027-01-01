# Potreby — Arcade Presentation Production Contract

**Status:** Shared runtime implemented on a feature branch; release qualification remains open until both native platform workflows and visual review pass.

## 1. Objective

The procedural round is the main event. The presentation layer must make it communicate clearly and feel deliberate: readable anticipations, crisp contacts, strong hit punctuation, unmistakable counters, satisfying combo escalation, distinct signatures and decisive round finishes.

The goal is not to turn the game into a conventional real-time fighter. It is to make the existing tactical plan and autonomous combat resolution feel like a premium 2D arcade production.

## 2. Immutable combat contract

- Each fighter locks exactly eight ordered cells before the round.
- Each cell remains one of Hand, Foot or Guard.
- Both plans are resolved by the deterministic 60 Hz procedural simulation.
- Every cell retains its fifteen procedural phases.
- No movement keys, direct attack buttons, added fourth action or alternate real-time system is introduced.
- The presentation layer is read-only with respect to combat. It cannot write health, position, attack state, collision state, hitboxes, AI choices, simulation seed, replay hashes or round timing.

## 3. Runtime modules

### 3.1 ArcadePresentationDirector

The director receives sequenced visual cues projected from the combat event stream. It owns only transient presentation state:

- Camera impulse: bounded translation, zoom and roll response.
- Impact rings: expanding radial strokes with finite lifetime.
- Particle bursts: event-seeded directional sparks and debris.
- Afterimages: short-lived visual echoes for attack and signature punctuation.
- Screen envelopes: flash, vignette, chromatic separation and bloom strength.
- Quality tier: 0–3, with fixed storage capacities and predictable degradation.

The runtime uses fixed-capacity arrays. A busy scene does not grow the heap. If a pool is saturated, the oldest ring or particle slot is reused and a dropped-count diagnostic is incremented. The visual effect can degrade, but the simulation cannot.

### 3.2 Event contract

Every cue carries a non-zero monotonic event sequence, a presentation tick, kind, actor, center, facing, intensity, combo length and deterministic seed hint.

| Event | Presentation intent |
|---|---|
| RoundStart | restrained stage punctuation; small establishing pulse |
| CellStart | subtle tactical phase cue |
| AttackStart | short directional afterimage |
| Impact | contact spark, radial ring, bounded camera shake, flash and lens response |
| Block | compact cyan defensive spark; lower intensity than a hit |
| Counter | strong yellow punctuation and a larger camera impulse |
| GuardBreak | violet break burst, heavier vignette and ring |
| Combo | escalating ember / yellow accents based on route length |
| Signature | clear special-move punctuation and character echo |
| Ultimate | highest-priority flash, multi-ring burst and larger but bounded camera impulse |
| WallSplat | ember burst against the arena edge |
| Knockout | short decisive final punctuation |
| Victory / Defeat | round-result ambience, not gameplay state |

Sequences at or below the last consumed sequence are rejected. Event sequence reset is legal only when beginning a new round and resetting the director.

### 3.3 Clock and determinism boundary

The director advances only on integer presentation ticks. It does not take a variable floating-point gameplay delta. Event randomness is derived from match seed, event sequence, particle index and seed hint; no global random generator is consumed.

The director owns a separate integer presentation clock, but the native combat hosts advance it from the read-only authoritative simulation tick. This aligns visual events with the deterministic round timeline without giving presentation code write access to gameplay state. The same event list, match seed and integer tick produce the same camera sample and particle trajectories on a given C++ implementation.

A rewind is rejected. A suspended host that resumes after a very large gap expires transient effects instead of iterating an unbounded catch-up loop.

## 4. Quality and memory budgets

The runtime uses these fixed capacities:

| Resource | Capacity | Overflow behavior |
|---|---:|---|
| Particles | 192 | reuse ring cursor; increment dropped-particle counter |
| Afterimages | 12 | reuse oldest ring cursor |
| Impact rings | 12 | reuse ring cursor; increment dropped-ring counter |
| Event history | no retained heap history | consume and de-duplicate by sequence |

Quality levels:
- 0: no particles; camera and minimal screen envelopes remain available.
- 1: reduced sparks and low-cost rings.
- 2: normal arcade feedback and scanline/vignette post cues.
- 3: full configured bursts, afterimages, multi-ring special feedback and lens cues.

The CPU reference postprocessor accepts at most 4096×4096 dimensions and 16,777,216 pixels. Invalid dimensions, oversized buffers and mismatched pixel counts are rejected before any pixel is changed. The pixel format is 0xAARRGGBB; alpha is preserved.

## 5. Post-processing contract

The CPU reference pass supports:
- Chromatic channel offset with a maximum three-pixel shift.
- Bright-neighbor bloom with bounded contribution.
- Horizontal scanline modulation.
- Edge vignette.
- Contrast and saturation gains.
- Optional nearest-grid sampling for low-resolution arcade targets.

The CPU pass is intended for tests, screenshot capture and off-screen targets. Native realtime hosts may use optimized platform drawing or a future shader backend; they must not read back the full desktop framebuffer every frame just to run this reference implementation.

A renderer that does not support a given postprocess feature must degrade to the safe native overlay. It must not leave stale surfaces, undefined pixels or unbounded allocations.

## 6. Native renderer responsibilities

The X11 host and Win32/GDI+ host must consume the same \`ArcadePresentationFrame\`. They may differ in drawing APIs, but not in event meaning, effect bounds or gameplay rules.

The host is responsible for:
- Mapping combat event types to presentation event kinds.
- Forwarding each event sequence once.
- Resetting presentation sequence state at a new round.
- Advancing the director on its own monotonically increasing visual clock.
- Drawing rings, particles, afterimages and camera impulses after the combat snapshot is read.
- Keeping UI/HUD legible above the effect pass.
- Respecting low-quality settings and avoiding full-screen CPU pixel readback during ordinary gameplay.

## 7. Animation direction

The current procedural motion library provides distinct sampled motion profiles for the 29-fighter roster. The new event layer adds follow-through and impact emphasis; it does not falsely convert neutral pose references into authored animation strips.

Production art remains a separate content gate. The sprite contract calls for 20 clip families, both facing directions, stable pivots, frame durations, alpha transparency and a reviewed action-specific atlas. Until each fighter's required clips are validated, procedural skeleton motion and the documented pose fallback remain authoritative.

## 8. Test contract

The focused test target validates:
1. Full match reset.
2. Event sequence idempotence.
3. Stable event names.
4. Layered impact response.
5. Counter/guard/ultimate intensity hierarchy.
6. Quality-zero behavior.
7. Partition-independent fixed tick stepping.
8. Monotonic clock and bounded recovery after a long stall.
9. Out-of-order event rejection.
10. Fixed pool capacity and overflow diagnostics.
11. Invalid postprocess surface rejection without mutation.
12. Disabled postprocess no-op.
13. Alpha retention and visible enabled-pass output.
14. Deterministic pixel output.
15. Extreme setting clamps.
16. Surface dimension and pixel budget validation.

The full project still requires all existing CTest, data, asset, calibration, release-package and repository-audit gates.

## 9. Build and verification

From the repository root:

\`\`\`sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
python tools/validate_assets.py --sprite-manifest Manifests/sprite-atlas-manifest.v1.json --audio-manifest Manifests/audio-source-library.v1.json --layer-manifest Manifests/presentation-layers.v1.json --moveset Manifests/default-moveset.v1.json --asset-root .
python tools/validate_ecosystem_calibration.py
python tools/repository_audit.py --check --json-out build/repository-audit.json
\`\`\`

Also build the Windows x64 target and run its CTest/self-test workflow. Capture and review actual gameplay at 1280×720 and at a scaled desktop size. Verify that low-health signature routes, counters, blocks, wall splats and knockout events produce distinct visual feedback while the same combat seed still yields the same gameplay state hash.

## 10. Release acceptance

This module is not a release certificate. Release acceptance also requires:
- All Linux and Windows CI jobs green from the exact branch commit.
- No weakened asset or release validators.
- Verified portable package built from the same SHA as the tested executable.
- Visual review of live combat, pauses, long-frame recovery, particle overflow and low-quality fallback.
- Content review and licensing for every artist-authored sprite asset.
- Honest roster/animation coverage reporting.

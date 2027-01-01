# Potreby — engineering audit and combat direction

**Audit date:** 2026-12-30  
**Reviewed source:** `02-Current-Source/v0.4.0`  
**Target:** native C++20 / Linux X11  
**Status:** active remediation branch; release qualification remains open.

## 1. Non-negotiable gameplay contract

Potreby is not being converted into a conventional real-time fighting game control scheme.

1. Each player locks exactly **eight ordered cells** before the round.
2. Each cell contains exactly one of **Hand (P), Foot (K), Guard (G)**.
3. After both plans are locked, the round is simulated autonomously at a deterministic **60 Hz**.
4. Each cell unfolds through **15 procedural phases**. The fighters reposition, approach, retreat, jump, dash, attack, guard, recover and react according to the locked plan, their attributes and the seeded simulation.
5. No direct movement keys, extra attack buttons or alternate real-time input mode are introduced by this work.

The eight-cell plan is the core strategic input. The procedural round is the main event.

## 2. Repairs made on the audit branch

- Corrected the limb-alternation regression assertion. Three hand strikes leave the next hand on the left; two kicks leave the next leg on the right. The previous test expected both sides to reset.
- Aligned the native UI token contract and its test with the black / white / signal-yellow product palette, 8 px spacing and 48 px minimum control target.
- Completed `CombatMotion` to animation-clip mapping for running, jumping, dash, parry, fall and recovery states. Where the current authored atlas has no dedicated clip, the renderer uses an explicit safe fallback rather than an unhandled enum branch.
- Fixed the repository-governance checkout workflow to initialize Git SHA-256 object format before fetching 64-character commit IDs.
- Added tests for simultaneous contact trades and equivalence between fixed-tick stepping and partitioned 60 Hz advancement.
- Connected fighter signature and desperation data to the active native procedural combat runtime. A matching authored 3–5-cell P/K/G signature route arms that fighter's special attack. A five-cell desperation route is available at or below 35% health. The move is resolved by the existing simulation, hitbox, guard and hitstop pipeline; it does not add a button or bypass the eight-cell plan.
- Added explicit special / ultimate motion selection and impact feedback for the newly active routes.
- Added route validation so character moves can only use the three permitted cell actions.

## 3. Combat design direction

The following are design references, not assets or code to be copied.

- **Guilty Gear -Strive-:** clear impact hierarchy, deliberate hit-stop / time-slow moments, and arena-space changes after decisive pressure. Potreby's direction is to make procedural counters, wall splats and high-impact routes more legible, while preserving the automatic 60 Hz simulation. Reference: https://www.guiltygear.com/ggst/en/battle/systems/
- **The King of Fighters XV:** readable defensive counter opportunities, risk/reward around guard pressure, and distinct character combat identities. Potreby's three-action plan can express these through Guard routes, counter windows and per-fighter properties instead of adding a fourth action. Reference: https://snk-corp.co.jp/us/games/kof-xv/features/
- **Skullgirls 2nd Encore:** strong per-character animation identity and a training environment that explains what happened. Potreby should evolve its motion library toward artist-authored action strips and its Training screen toward a live procedural replay / frame-data laboratory. Reference: https://store.steampowered.com/app/245170/Skullgirls/

### Next combat uplift

1. Make per-fighter behavior more distinct inside the same P/K/G vocabulary: pressure, range control, counter timing, evasive spacing, recovery discipline and guard tendencies.
2. Add a clear in-round explanation layer for each procedural phase: current cell, selected action, fighter state, startup / active / recovery, combo route and contact result.
3. Add debug visualisation for the actual hitbox, hurtbox and pushbox geometry used by the simulation.
4. Deepen wall-splat and arena presentation without allowing presentation timing to affect deterministic combat.
5. Expand the Training screen into a seeded round lab: load an eight-cell plan, replay it, inspect phase timing and compare outcomes.
6. Replace reference-pose art with properly authored, licensed action sprite sheets as production assets become available.

## 4. Confirmed gaps — not represented as completed

| Area | Current evidence | Remaining work |
|---|---|---|
| Roster / data authority | Native fighter table and animation/roster manifests describe 29 fighters; `project.json` and `data/fighters.v1.json` still describe the original 14. | Reconcile one authoritative roster and preserve stable IDs before release. |
| Character art | The 15-cell atlas supplies one reference pose per added fighter. | Author and validate action-specific production sprite sheets; a pose is not a finished walk / hit / attack animation. |
| Motion coverage | Procedural skeletal motion exists for the 29-fighter set. | Replace or selectively augment it with reviewed artist-authored frame sequences and pivots. |
| Hit geometry | Active hitbox / hurtbox and pushbox checks exist. | Add per-move / per-limb geometry and an in-game debug overlay; current rectangles are broad combat regions. |
| Training | Current Training screen is primarily a static controls / route reference. | Build the live frame-data, input-plan and replay inspection workflow. |
| Stages / camera | Nine procedural arena scenes and impact presentation exist. | Add authored layered stages, camera framing and tested presentation events. |
| Architecture | The active native host and renderer are concentrated in a large `source/main.cpp`. | Extract focused runtime, presentation, input-plan, roster and persistence modules without creating a second game executable. |
| Reaper integration | Reaper combat source and fixtures coexist with the native C++ simulation. | Define one authoritative combat contract and prove parity through executable cross-runtime fixtures. |
| Platform | The active host is Linux / X11. | Any additional host or DAK integration requires a separately built and tested adapter. |
| Online play | Online PvP and rollback are not claimed by the active source. | Do not advertise them until transport, deterministic input exchange and rollback acceptance are implemented. |

## 5. Verification status

The last observed `main` CI run on 2026-12-30 built the native targets but failed two CTest checks: the incorrect limb-alternation assertion and the stale presentation-theme assertion. The same run's repository-governance job failed during checkout because the workflow did not initialise the SHA-256 Git object format.

The audit branch includes fixes for those failures and additional deterministic combat tests. **Those branch changes still require a fresh GitHub Actions run.** A successful build alone is not a claim that the full game is release-ready.

Recommended acceptance on the pull request:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error

cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure --no-tests=error

python tools/validate_data.py
python tools/validate_assets.py --sprite-manifest Manifests/sprite-atlas-manifest.v1.json --audio-manifest Manifests/audio-source-library.v1.json --layer-manifest Manifests/presentation-layers.v1.json --moveset Manifests/default-moveset.v1.json --asset-root .
```

Run the existing sanitizer and visual/layout workflows as part of CI. Inspect a real X11 gameplay session before calling the native presentation production-ready.

## 6. Release decision

Potreby should continue as one game, one eight-cell planning system and one procedural round simulation. The next release gate is not adding conventional fighter controls; it is making the existing strategy deeper, the simulation more expressive, the character identities more real, the combat information clearer, and the content pipeline honest about what is reference art versus finished production material.


## 9. Arcade presentation runtime — 2026-12-30

A platform-neutral `ArcadePresentation` module now consumes read-only combat snapshots and sequence-numbered events. It owns fixed-size particle, impact-ring and afterimage arrays; uses an independent round-seeded random stream; and advances only with authoritative simulation ticks. The native Linux/X11 and Windows/GDI+ hosts draw the same logical effect frame using their own primitives.

The initial event language distinguishes clean hits, counters, blocked attacks, guard breaks, signature/desperation activation and round completion. Camera impulse, zoom, flash, chromatic offset, vignette, scanlines and afterimages are bounded presentation data. Reduced-motion disables camera motion and trails and caps flashes. The runtime catch-up limit prevents an unbounded presentation loop after a suspended window.

A headless CTest target validates deterministic event replay, event de-duplication, tick partitioning, fixed-capacity limits, expiry and accessibility behaviour. The production qualification must still include real Linux and Windows builds and the full repository validators; do not mark the game release-ready based only on these presentation tests.

The runtime does not close the sprite-art gap. The existing 29-fighter sprite production gate remains authoritative: authored clip families, both facings, limb-specific strikes, frame metadata and visual review are still required. A procedural afterimage is a compositing effect, not an animation frame.

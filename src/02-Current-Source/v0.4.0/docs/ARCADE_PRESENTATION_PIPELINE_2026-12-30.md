# Potreby — arcade presentation runtime and production contract

**Revision:** 2026-12-30  
**Applies to:** `02-Current-Source/v0.4.0`  
**Implementation:** native C++20, shared presentation state, X11 and Win32/GDI+ render adapters  
**Status:** implemented as a bounded presentation subsystem; overall game release qualification remains open.

---

## 1. Purpose and non-negotiable game contract

This document defines the presentation layer that turns the deterministic tactical combat stream into a legible, high-impact 2D arcade spectacle. It is deliberately separate from the combat rules.

Potreby remains a round-planning fighter:

1. Each player commits exactly eight ordered cells before a round.
2. Each cell contains exactly one action: Hand, Foot or Guard.
3. The two plans are locked before resolution begins.
4. The combat simulation runs autonomously at 60 authoritative ticks per second.
5. There are no direct movement, jump or attack inputs during resolution.
6. The visual layer observes combat state; it does not decide contacts, damage, priority, winner, movement or recovery.

The presentation system must never become a second combat engine. It may create a spark, ring, trail, flash or camera impulse after an event has already been resolved. It may not change the event that the simulation produced.

### 1.1 Authority graph

The one-way data path is:

`locked plans → ProceduralCombat → CombatEvent + CombatDebugSnapshot → ArcadePresentation → native renderer`

The following reverse paths are forbidden:

- renderer state must not write into fighter health, position, guard pressure or attack phase;
- particle positions must not be used as hitboxes;
- a visual camera offset must not change world-space combat coordinates;
- a presentation random value must not consume or reseed the combat random stream;
- a dropped render frame must not change the winner or the number of combat ticks already resolved.

This is a production boundary, not merely a coding preference.

## 2. Runtime responsibilities

The shared runtime lives in:

- `source/arcade_presentation.hpp`
- `source/arcade_presentation.cpp`

The module is plain C++20. It has no dependency on X11, Win32, GDI+, PNG, filesystem APIs, a window handle, GPU objects or a frame clock.

### 2.1 Inputs

`ArcadePresentation::synchronize` consumes:

- a read-only `CombatDebugSnapshot`;
- the append-only `CombatEvent` sequence exposed by `ProceduralCombat`.

A snapshot carries the authoritative simulation tick, fighter positions, jump heights, facing, current motion, attack phase, hitbox visibility and hitstop state. Events carry monotonically increasing sequence identifiers, event type, cell/procedure identifiers, actor, damage and a human-readable message.

The event sequence is the de-duplication key. The presentation system stores the latest consumed sequence and ignores events that have already been processed. A new round calls `reset(seed)`, because combat event sequence numbering is local to a round.

### 2.2 Outputs

The runtime publishes one immutable-by-convention `ArcadePresentationFrame`. It contains fixed arrays for:

| Layer | Capacity | Purpose |
|---|---:|---|
| Particles | 128 | Sparks, shards, dust, energy and embers |
| Impact rings | 12 | Contact, counter, guard-break and signature pulses |
| Afterimages | 12 | Short motion echoes behind a fast fighter |
| Camera | 1 state | Deterministic translation and restrained zoom |
| Screen post-FX | 1 state | Flash, chromatic offset, vignette and scanline level |

The arrays are owned by the runtime. No unbounded vector growth occurs when the game is under sustained hit or combo pressure. A host can render the frame without acquiring ownership of any simulation object.

## 3. Fixed-tick presentation clock

The presentation runtime advances from `CombatDebugSnapshot::authoritative_tick`, not from paint frequency and not from wall-clock milliseconds.

For every newly observed authoritative tick, the runtime executes at most one fixed presentation step. Each step updates:

1. particle position, velocity, gravity, rotation and lifetime;
2. ring radius, thickness and lifetime;
3. afterimage opacity and retirement;
4. camera impulse damping and seeded jitter;
5. flash, chromatic offset, vignette and motion-blur decay;
6. hitstop emphasis and scanline intensity.

The host may paint at 60, 120, 144 or an irregular rate. Repainting the same snapshot does not advance the effects. The same simulation tick and event stream therefore produce the same visual state on the same platform-independent runtime.

### 3.1 Catch-up policy

A suspended, minimized or stalled window must not cause an unbounded presentation loop. Catch-up is limited to 30 ticks per synchronization. Any additional presentation-only backlog is dropped, and the runtime snaps its clock to the authoritative snapshot.

This is intentionally different from simulation catch-up. The combat core retains its own fixed-step and stall policy. Presentation is expendable; combat state is not.

### 3.2 Stale snapshots

A snapshot with a lower tick than the current presentation clock is treated as stale. The runtime moves its presentation cursor to the new tick and returns without unsigned subtraction or an unbounded loop. Normal round flow calls `reset` before a fresh event stream, so a stale snapshot is a defensive recovery path rather than an ordinary transition.

## 4. Deterministic visual randomness

Particle scatter and camera shake use a private Xorshift32 stream. The presentation seed is derived from the same round seed supplied to the combat configuration, but the generator itself is independent.

Properties:

- the same presentation seed plus the same ordered event stream produces the same particle directions, lifetimes, camera jitter and ring ordering;
- rendering does not request new random values;
- camera motion is generated during presentation ticks, not during paint;
- presentation randomness cannot alter combat randomness;
- an event replay is ignored after its sequence has been consumed.

A seed is part of replay/debug metadata. It is not a claim that the renderer is bit-identical across different raster APIs. X11 and GDI+ can rasterize the same logical frame differently while the shared effect state remains reproducible.

## 5. Impact language and effect taxonomy

The objective is not to fill the screen with noise. Each combat event should have a recognisable visual role.

### 5.1 Clean hit

A normal connected hit receives a compact spark burst, a single expanding impact ring, a small camera impulse and a restrained flash/chromatic cue. Intensity is influenced by bounded damage, not by arbitrary renderer frame rate.

### 5.2 Counter hit

A counter uses a brighter energy palette, a wider ring and a second inner ring. Camera zoom and translation can be stronger than a normal hit. The event is still the same combat event; the additional response is presentation-only.

### 5.3 Attack blocked

A block is intentionally quieter. It creates a small, short-lived spark and a compact ring. A blocked attack must remain legible as a defence, not look like a full hit confirmation.

### 5.4 Guard break

Guard break is a high-priority punctuation event. It receives shard particles, nested rings, a stronger camera pulse, vignette pressure and a slightly longer post-FX tail. It remains bounded by the same fixed arrays and lifetimes as every other event.

### 5.5 Combo and signature activation

Ordinary combo activation creates a small ember accent. Signature and desperation routes use the energy palette and a large ring to communicate a named escalation. These cues listen to the combat event message and type; they do not infer or execute the move themselves.

### 5.6 Round completion

The end-of-round pulse is centred in screen space and is kept separate from fighter contact effects. It must not conceal the round result or the next eight-cell planning screen.

## 6. Motion echoes and camera

### 6.1 Afterimages

An afterimage is sampled only when:

- motion trails are enabled;
- reduced-motion mode is not active;
- the fighter is in an expressive state such as an attack, hitstun, jump or knockout;
- the fighter has moved sufficiently since the previous sample.

The echo is a lightweight native silhouette, not a copied sprite frame. It provides a directional speed cue and is deliberately short-lived. It does not replace real character animation.

The two host adapters draw the same afterimage records with their native primitives. The X11 renderer uses thin vector primitives; the Windows renderer uses alpha-bearing GDI+ pens and brushes.

### 6.2 Camera impulse

Impact events apply an impulse. Every presentation tick damps that impulse and adds deterministic low-amplitude jitter. The runtime also supplies a small zoom factor for high-priority contacts.

Camera translation and zoom are renderer transforms only. The combat snapshot retains its original positions. The zoom envelope is clamped by the host before it is applied.

No permanent camera drift is permitted. The zero-impulse state is exactly offset `(0,0)` and zoom `1.0`.

## 7. Post-processing stack

The native adapters implement the following lightweight 2D post-FX:

1. **Impact flash:** short, bounded highlight response; never a sustained full-screen white frame.
2. **Chromatic edge offset:** a small red/cool edge echo on high-intensity impacts, not a permanent RGB split.
3. **Vignette:** subtle edge pressure after guard break and selected high-impact events.
4. **Scanline layer:** low-opacity horizontal bands while the fight scene is active.
5. **Motion streaks:** short particle tails and sampled fighter echoes.
6. **Camera impulse:** translation and scale around the arena's visual centre.

The current implementation is a native 2D compositing pass, not a promise of a GPU shader pipeline. This keeps the host requirements small and preserves the project's C++/X11 and C++/Win32 architecture. A future accelerated backend may consume the same frame contract without changing the combat engine.

The renderer must avoid applying expensive blur to the entire framebuffer every paint. The first version uses bounded geometry, alpha primitives and sparse lines. This is predictable on integrated graphics and keeps the legacy X11 renderer viable.

## 8. Quality and accessibility controls

Three quality levels are defined:

| Quality | Particle ceiling | Intended use |
|---|---:|---|
| Economy | 28 | Low-power devices and stable frame pacing |
| Standard | 72 | Balanced default for ordinary hardware |
| Cinematic | 128 | Full native presentation budget |

The ceilings are hard limits, not targets that must always be filled.

`reduced_motion` disables afterimages, camera movement and camera zoom, and turns on flash reduction. `reduce_flashes` independently lowers the maximum flash and chromatic values. `camera_shake`, `motion_trails` and `scanlines` are explicit controls so the front-end settings UI can expose them without changing the runtime API.

Accessibility settings are clamped inside the runtime. A UI control cannot accidentally push an effect above its defined range. Raw user preferences are preserved independently: reduced-motion suppresses the effective camera/trail/flash output without overwriting the stored shake, trail or flash toggles, and those preferences survive round resets.

The renderer should continue to provide readable combat cues when the effects are disabled. Health, guard pressure, active cell, procedure counter and event text remain independent of the FX pass.

## 9. Memory, complexity and performance

The runtime owns fixed-size arrays. There is no per-particle heap allocation, no dynamic sprite creation and no image decoding in the event path.

Upper bounds per frame:

- 128 particles;
- 12 impact rings;
- 12 afterimages;
- 30 fixed presentation steps per synchronization;
- 29 named fighters elsewhere in the roster; no roster allocation is performed by this module.

The update complexity is linear in the fixed capacities and the bounded new-event list. The render cost is linear in active effects and is clipped by the current arena viewport. An event storm can replace older effects, but cannot grow storage.

The current system deliberately prefers stable load to unbounded visual density. If a future GPU backend introduces render targets or blur passes, it must preserve these public budgets and expose a measurable fallback path.

## 10. Host integration

### 10.1 Linux / X11

The Linux host owns an `ArcadePresentation` instance. It resets the effect state with the round seed and synchronizes it immediately after the procedural combat event stream is updated. The draw path reads one published frame, applies camera coordinates to the fighter positions, draws afterimages behind the fighters and draws rings/particles/post-FX above the arena.

The previous draw-time particle advancement has been removed from the active fight renderer. Paint frequency no longer ages particle life or decays camera shake.

### 10.2 Windows / Win32 and GDI+

The Windows host uses the same shared state. Its timer advances the match, then synchronizes the presentation object from the current combat snapshot/events. During paint it saves the GDI+ transform, applies the camera transform to the arena/fighter world layer, draws afterimages and impacts, and restores the transform before drawing the HUD.

The two host renderers remain platform-native. The shared module contains no platform conditionals.

### 10.3 Failure behaviour

The presentation runtime has no external assets and cannot fail because a PNG is missing. If a host skips a paint, the next snapshot recovers through bounded synchronization. If the combat event list restarts, the caller must reset the presentation object for the new round.

A presentation failure must never stop the combat round. The host may omit optional FX and still render fighter states and the HUD.

## 11. Tests and evidence

The dedicated CTest target is:

`potreby.arcade-presentation`

Its contract covers:

- hit effect creation and event idempotence;
- counter and guard-break layering;
- same-seed visual repeatability;
- invariance under different host synchronization chunking;
- Economy quality limits;
- reduced-motion and flash caps;
- fixed-array capacity;
- automatic effect expiry without any render call;
- stale-snapshot recovery without unsigned tick underflow.

The test target is independent of X11 and Win32. It can be run in a headless build.

### 11.1 Required local validation

Run from the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
python tools/validate_assets.py \
  --sprite-manifest Manifests/sprite-atlas-manifest.v1.json \
  --audio-manifest Manifests/audio-source-library.v1.json \
  --layer-manifest Manifests/presentation-layers.v1.json \
  --moveset Manifests/default-moveset.v1.json --asset-root .
python tools/validate_ecosystem_calibration.py
python tools/repository_audit.py --check --json-out build/repository-audit.json
```

On Windows, use the native Windows CI/build job in addition to the platform-neutral CTest suite. A Linux build is not evidence that Win32/GDI+ compiles.

No test result should be reported as passed unless it has actually completed on the relevant branch and platform.

## 12. Animation production: what this work does not claim

The presentation layer adds impact language and motion echoes. It does not manufacture a finished character animation library.

The existing sprite contract still applies:

- 29 named fighters;
- one neutral reference pose for the 15 added fighters;
- portrait and procedural fallback for the original group;
- explicit clip metadata and stable frame pivots;
- separate facing and limb identity for authored strikes;
- required clip families defined in `SPRITE_ATLAS_PRODUCTION.md`.

A procedural afterimage is not an authored animation frame. A vector fallback is not a sprite sheet. A poster or roster board is not an atlas. The production validator must continue to reject incomplete art when `--require-full` is enabled.

The release team must not change a roster entry to `production_ready` merely because the fighter can be drawn by the procedural renderer.

## 13. Production acceptance criteria

### 13.1 Presentation runtime

- [ ] Repeated synchronization with the same snapshot creates no duplicate event response.
- [ ] The same seed and event stream produce stable effect state.
- [ ] Rendering at different rates does not change effect lifetime.
- [ ] The 30-tick catch-up cap prevents a long resume spiral.
- [ ] Particle, ring and afterimage counts never exceed compile-time capacity.
- [ ] Effects expire without needing a paint call.
- [ ] Reduced-motion mode removes camera translation/zoom and afterimages.
- [ ] Flash reduction remains bounded.
- [ ] Presentation random values never enter combat state.

### 13.2 Host rendering

- [ ] Linux X11 build compiles and the native smoke tests run.
- [ ] Windows Win32/GDI+ build compiles in the Windows workflow.
- [ ] Camera transform is restored before the HUD is drawn.
- [ ] No trail or post-FX draws over a planner or result screen.
- [ ] Missing character art still uses the documented fallback.
- [ ] A paused round does not advance the combat snapshot or visual tick.
- [ ] A new round resets the event sequence and uses a new round seed.

### 13.3 Art and animation

- [ ] All 29 fighters have approved production clips.
- [ ] Every required clip has left- and right-facing coverage.
- [ ] Hand and foot strikes retain their correct active limb.
- [ ] Frame durations, pivot and alpha metadata are validated.
- [ ] Contact frames remain readable at the target scale.
- [ ] No frame bleed, clipped limbs or identity changes are present.
- [ ] The full sprite validator passes with `--require-full`.

### 13.4 Release

- [ ] Root configure/build succeeds in Release with warnings reviewed.
- [ ] Full CTest suite passes.
- [ ] Repository data and asset validators pass.
- [ ] Native Linux and Windows release artifacts are verified independently.
- [ ] The generated changelog and release notes describe only validated work.

## 14. Next engineering increments

This implementation establishes a reusable event-to-presentation contract. It is a base for the next set of production increments, not the end of visual production.

1. **Authored per-fighter animation sheets.** Finish the 20 required clip families in both facings, then connect manifest-backed frame playback to the existing motion mapping.
2. **Contact-aware animation authoring.** Verify anticipation, active contact, recoil and follow-through against combat startup/active/recovery windows.
3. **Hitbox and hurtbox debug view.** Use the existing read-only debug snapshot to draw hitbox, hurtbox and pushbox rectangles in a toggled training overlay.
4. **Arena-specific post-FX profiles.** Store parameters as versioned data so a neon arena, factory and rooftop can have different palettes without embedding rules in the renderer.
5. **Capture and replay evidence.** Add deterministic frame capture around the same seed/event stream for visual regression review.
6. **Profiling and frame pacing.** Measure paint duration and effect counts on low-, mid- and high-tier devices before increasing the effect budget.
7. **Settings UI.** Expose Economy/Standard/Cinematic, reduced motion, flash reduction, camera shake, motion trails and scanlines using the runtime's existing settings contract.

## 15. Definition of done

The presentation module is complete for this increment when the shared runtime is compiled into both native host targets, the dedicated headless tests pass, both renderers consume the frame without mutating combat state, and the effect budgets remain bounded.

The game itself is production-ready only after the independent combat, animation, asset, platform, packaging, accessibility and release gates pass. This document intentionally does not collapse those separate gates into one visual milestone.

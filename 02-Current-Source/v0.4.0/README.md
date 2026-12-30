# Potreby 0.4.0 — native tactical fighting game

This source snapshot is the active native game target included by the repository-root CMake project. Build from the repository root; do not extract a second package or build an archived executable.

## Playable modes

- Arcade / story run against adaptive CPU opponents.
- Local two-player Versus.
- Training mode and fighter Gallery.
- Procedural match loop: each player locks exactly eight cells, each set to Hand, Foot or Guard; each cell lasts 5–15 seconds and contains fifteen procedural decision phases at a deterministic 60 Hz simulation rate.

## Roster and arenas

This source contains 29 named fighters: the original fourteen (Ivan, Mora, Kurt, Vita, R-01, Blop, Shadow, Skech, Vera, Leia, Marta, Nika, Boris and Max) plus fifteen atlas fighters (SAMBO, UTKA, KLOZ, ILLIDIA, HELDDUCK, BLOB, REAPER, NUN, SAINTSI, FRAGILE, LUCI, KLIPOT, TOOLNG, REAPERCRIPPLE and OPLAGUE). Roster capacity is 30; slot 30 is reserved and not selectable. Nine arenas remain. Added fighter stats are first-pass tuning defaults.

## Native mechanics

The current host runs a deterministic procedural combat engine. Each round begins with both sides committing to exactly eight Hand/Foot/Guard cells; combat then resolves automatically, with no real-time movement or manual attack input. Each selected action drives fighter behavior through fifteen procedural phases per cell at a fixed 60 Hz simulation rate. Fighters reposition, jump, retreat and attack according to the committed cell, distance, fighter profile and deterministic tactical variation.

Damage is applied only when an attack hitbox overlaps the opponent hurtbox. The resolver handles blocks, simultaneous contacts, hitstun, knockback, wall-splat and named routes formed by neighboring cells. Repeated blocking accumulates guard pressure against a capacity derived from guard strength; a full pressure bar causes a 42-tick guard break, while committing to an offensive cell lets pressure recover. The planned Guard-Counter route vents pressure and remains a deliberate counterplay option. CPU opponents build an adaptive eight-cell plan from the player's committed sequence.

The combat renderer now samples per-fighter frame-driven skeletal motion clips at runtime. Each of the 29 fighters has an individual movement profile and 33 named clips (957 clip tracks total). Attack state carries a distinct anatomical side: right hand then left hand for Hand actions, right leg then left leg for Foot actions; hand and leg alternators are independent. The 60 Hz combat tick determines attack phase, while the pose rig samples at a nominal 12 frames per second. Live combat maps walk/run/backstep, dash, crouch, jump start/flight/land, guard/parry, hand/foot attacks, combos, fall/hitstun, get-up and defeat to their motion clips.

## Build and test

From the repository root:

```sh
sudo apt-get install -y build-essential cmake libx11-dev libpng-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/bin/potreby
```

The active host is Linux/X11. Its CLI and self-tests run without a graphical display; the interactive window requires X11. The procedural combat acceptance suite is registered as `potreby.procedural-combat` in CTest.

## Art and package boundary

The original fourteen use `assets/fighters/fighters_atlas.png`; the fifteen additions use the separate SHA-256-verified `assets/fighters/combat_pose_atlas.png`. That combat atlas contains one reference pose per added fighter, not action-labelled animation sequences. Missing action clips remain procedural.

## Reaper and DAK status

The native C++ host now uses `source/procedural_combat.cpp` as its active 60 Hz procedural runtime. The Reaper source remains a separate deterministic simulation prototype, not the shipped host runtime. Alongside the existing timed v2 controller, it now includes a strict eight-slot hop/contact/recovery mode: both players lock eight `Punch`/`Kick`/`Guard` actions, hop toward one another, and resolve each attack only when its own reach check touches the opponent. The strict mode includes a six-tick Recover phase, 28-unit pushback, a cursor constrained to `0..7`, and KO/eighth-contact termination. See `reaper/docs/round_8slots.md` and run `reaper/tests/test_potreby_round_8slots.rpr` with the pinned Reaper v1 reference runtime. It is exposed through `new_eight_slot_contact_round`, `begin_eight_slot_contact_round`, and `tick_eight_slot_contact_round` in `reaper/source/potreby.rpr`; the earlier timed v2 functions remain available unchanged. The Reaper modes remain separate from the native procedural runtime.

DAK adapter material lives in `03-DAK-Integration/` and requires the corresponding DAK source tree. The current Linux/X11 host is not a DAK desktop certification.

No online PvP, rollback, final sprite animation library, full audio backend or production campaign persistence is claimed. Potreby remains free of audio-production modules.

## Additional Reaper contracts

- `potreby_time.rpr` provides an integer microsecond phase accumulator at 60 logical ticks per second.
- `potreby_data.rpr` keeps move timing and damage in integer tables with numerator/denominator scaling.
- `potreby_replay.rpr` stores normalized player inputs and a post-step world checksum; the checksum is diagnostic, not cryptographic.
- `potreby_scene.rpr` defines Helios and Industar six-layer metadata with Q16 parallax and U16 opacity.
- `tests/test_replay.rpr` checks clock, move-data, scene and replay invariants with the pinned Reaper reference runtime.

These are source contracts. The native host uses its own C++ procedural combat module; Reaper replay-file persistence and DAK adapter certification remain separate work. Potreby does not add an audio-production subsystem.

 
## Combat sprite atlas integration

The native X11 host assembles and loads the 15-slot transparent combat atlas during the CMake build. The compact 640 × 384 image uses a 5 × 3 layout of 128 × 128 cells. Slots 1–14 follow the existing fighter source order; slot 15 is an unassigned reserve. The Gallery displays full-body sprite art, and the match renderer uses the available neutral pose with horizontal mirroring for the opponent.

The supplied artwork contains one pose per fighter, not animation sequences. The animation catalog maps combat states to walk, backstep, jump, hand attack, foot attack, guard, combo (3–10), special, ultimate, hit-reaction and defeat clips. When a clip is missing or incomplete, an articulated procedural pose mixer composes locomotion, attack/guard overlays and hit reactions, then smooths transitions in simulation ticks. The native renderer draws the resulting skeleton with fighter-specific colors and head details, rather than freezing on a single neutral pose. Real atlas clips still take precedence when they meet the frame contract.

Override the texture path with POTREBY_COMBAT_SPRITE_ATLAS. The build assembles the checked-in base64 parts and verifies the PNG SHA-256 before compiling; the runtime atlas is installed under share/potreby/assets/fighters.


## Procedural combat and adaptive animation fallback

The authoritative combat remains deterministic at 60 Hz with eight round cells and fifteen decision phases per cell. Hand and Foot hitboxes now live in explicit authored profiles; mirrored hurtboxes share one AABB implementation, and swept AABBs cover fast hitbox movement between ticks without changing the simulation clock. The existing startup, active and recovery windows are preserved.

The CPU round planner builds a weighted eight-cell blueprint from fighter attributes, difficulty and current health. At higher difficulty it adapts to the opponent's previous public plan, not hidden input. Plans are reproducible from the match/fighter/round seed and include a checksum and tactical intent.

The production sprite atlas remains the preferred source when a complete clip exists. AnimationPlayer now cross-fades between atlas frames during clip transitions. Missing clips use a procedural joint-pose mixer and vector sprite builder for idle, movement, jump, hand/foot attacks, guard, hit-stun and knockout. This fallback is generated at runtime from each fighter's existing palette and motif; it does not pretend portrait poses are complete authored animation sequences.

Run the focused checks with `ctest --test-dir build --output-on-failure`; the `potreby.procedural-system` target covers hitbox geometry, swept collision, adaptive deterministic planning, animation blending and vector sprite generation.

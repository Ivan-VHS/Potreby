# Potreby 0.4.0 — native tactical fighting game

This source snapshot is the active native game target included by the repository-root CMake project. Build from the repository root; do not extract a second package or build an archived executable.

## Playable modes

- Arcade / story run against adaptive CPU opponents.
- Local two-player Versus.
- Training mode and fighter Gallery.
- Procedural match loop: each player locks exactly eight cells, each set to Hand, Foot or Guard; each cell lasts 5–15 seconds and contains fifteen procedural decision phases at a deterministic 60 Hz simulation rate.

## Roster and arenas

This branch contains fourteen named fighter entries: Ivan, Mora, Kurt, Vita, R-01, Blop, Shadow, Skech, Vera, Leia, Marta, Nika, Boris and Max. It also contains nine named arenas. This is the roster of source branch 0.4.0, not a claim that every identity or balance value is the final canon for all future versions.

## Native mechanics

The current host runs a deterministic 60 Hz procedural combat engine. Each round is built from eight 5–15 second cells, each with fifteen decision phases. Fighters reposition, jump, retreat and attack according to Hand/Foot/Guard plans. CPU plans are produced by a seeded weighted planner that considers range, both health values, the observed player sequence, combo opportunities and anti-repeat pressure; equal inputs and seeds replay identically. Attack boxes are tested against separate head, torso and leg hurtboxes. Head and leg contacts use distinct damage scaling; blocks, simultaneous trades, hitstun, knockback, hit-stop and wall-splat are resolved in the simulation.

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

A source checkout can load `assets/fighters/fighters_atlas.png` and its provenance index. Portable build artifacts deliberately do not redistribute the atlas until per-asset rights are verified; the binary uses its built-in monogram fallback when no local atlas is present. Portrait art is not represented as frame-by-frame combat animation.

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

# Potreby 0.4.0 — native tactical fighting game

This source snapshot is the active native game target included by the repository-root CMake project. Build from the repository root; do not extract a second package or build an archived executable.

## Playable modes

- Arcade / story run against adaptive CPU opponents.
- Local two-player Versus.
- Training mode and fighter Gallery.
- Tactical match loop: plan up to ten inputs, then resolve the plan over eight combat cells.

## Roster and arenas

This branch contains fourteen named fighter entries: Ivan, Mora, Kurt, Vita, R-01, Blop, Shadow, Skech, Vera, Leia, Marta, Nika, Boris and Max. It also contains nine named arenas. This is the roster of source branch 0.4.0, not a claim that every identity or balance value is the final canon for all future versions.

## Native mechanics

The current host implements fighter-specific signature and comeback routes, guard, evasion, one-shot Fake-Out, Just Guard, anti-spam penalties, arena wall-splat, adaptive CPU planning, profile persistence and match logging.

## Build and test

From the repository root:

```sh
sudo apt-get install -y build-essential cmake libx11-dev libpng-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/bin/potreby
```

The active host is Linux/X11. Its CLI and self-tests run without a graphical display; the interactive window requires X11.

## Art and package boundary

A source checkout can load `assets/fighters/fighters_atlas.png` and its provenance index. Portable build artifacts deliberately do not redistribute the atlas until per-asset rights are verified; the binary uses its built-in monogram fallback when no local atlas is present. Portrait art is not represented as frame-by-frame combat animation.

## Reaper and DAK status

The Reaper source remains a separate deterministic simulation prototype, not the shipped C++ host runtime. It now includes an independently callable eight-slot round mode: both players lock eight `Punch`/`Kick`/`Guard` actions, hop toward contact, and resolve only confirmed hitbox/body contact. See `reaper/docs/round_8slots.md` and run `reaper/tests/test_potreby_round_8slots.rpr` with the pinned Reaper v1 reference runtime. The mode is exposed through `reaper/source/potreby.rpr`; it is not yet wired into the default native game loop.

DAK adapter material lives in `03-DAK-Integration/` and requires the corresponding DAK source tree. The current Linux/X11 host is not a DAK desktop certification.

No online PvP, rollback, final sprite animation library, full audio backend or production campaign persistence is claimed. Potreby remains free of audio-production modules.

# Potreby combat sprite integration

## Connected to the native game
- The 15-slot transparent atlas is assembled from checked-in text parts during CMake build and verified by SHA-256.
- The native C++20/X11 host loads the generated PNG through libpng.
- The fighter Gallery displays full-body character art instead of portrait-only cards when the atlas is available.
- The live fight renderer uses the supplied neutral pose, with horizontal mirroring for the opponent.
- The animation catalog maps combat states and planned input routes to future clips: walk, backstep, jump, hand attack, foot attack, guard, combos 3–10, special, ultimate, hit reaction, fall and defeat.
- Scaled images and alpha masks are cached by the X11 renderer.
- When a real clip is missing or incomplete, the existing procedural fighter renderer remains active. This prevents duplicate static frames from being presented as animation.

## Roster binding
Slots 1–14 follow the existing FIGHTERS array order: Ivan, Mora, Kurt, Vita, R-01, Blop, Shadow, Skech, Vera, Leia, Marta, Nika, Boris and Max. Slot 15 remains unassigned; no fighter identity or stats are introduced.

## Animation status
The supplied sheet contains one reference pose per character. It does not contain frame sequences for movement, attacks, blocking, jumping, combos, ultimate moves, reactions, knockdowns, victory or taunts. Those clip slots are defined in the animation catalog with required frame counts, but the game deliberately uses its procedural renderer until genuine frames are provided.

## Build and test
CMake requires a Python 3 interpreter to assemble and SHA-256-validate the atlas. CTest includes animation-catalog coverage and an Xvfb smoke test for PNG loading, alpha masking, scaling and all fifteen atlas cells when xvfb-run is installed. The runtime PNG is installed under share/potreby/assets/fighters.

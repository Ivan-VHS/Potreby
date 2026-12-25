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

## Per-fighter left/right pose atlases
The new build tool at tools/build_directional_fighter_atlases.py exports one independent PNG for every named fighter:
- 14 files, named by canonical fighter ID (ivan.png, mora.png, kurt.png, vita.png, r01.png, blop.png, shadow.png, skech.png, vera.png, leya.png, marta.png, nika.png, boris.png, max.png).
- Each PNG is 256×128: frame 0 is the original source pose; frame 1 is its horizontal mirror.
- manifest.json contains the canonical fighter ID, frame rectangles and direction mapping.
- The 15th source slot remains unassigned and is not exported.
- The mirrored frame is a directional presentation variant, not a separately illustrated pose or a new animation clip.

The output is generated under the CMake build directory and installed to share/potreby/assets/fighters/directional-atlases. GitHub Actions also uploads the ZIP bundle and individual PNGs as the potreby-directional-fighter-atlases artifact.

### Manual export
From 02-Current-Source/v0.4.0/:

~~~sh
python3 tools/assemble_fighter_sprite_atlas.py --parts-dir assets/fighters/combat_pose_atlas.b64 --output /tmp/combat_pose_atlas.png
python3 tools/build_directional_fighter_atlases.py --source /tmp/combat_pose_atlas.png --roster data/fighters.v1.json --output-dir /tmp/potreby-directional-atlases
python3 tools/build_directional_fighter_atlases.py --source /tmp/combat_pose_atlas.png --roster data/fighters.v1.json --output-dir /tmp/potreby-directional-atlases --verify
~~~

## Build and test
CMake requires a Python 3 interpreter to assemble, split and validate the PNG assets. CTest verifies the generated directional atlases. The existing Xvfb smoke test continues to cover PNG loading, alpha masking, scaling and all fifteen source cells when xvfb-run is installed.

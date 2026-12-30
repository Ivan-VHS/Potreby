# Potreby — 29-fighter motion and sprite integration

## 2027 roster binding

The native game contains 29 named fighters in fixed slot order:

| Slot | Display name | Legacy name |
|---:|---|---|
| 1 | VAYN | Ivan |
| 2 | MORVA | Mora |
| 3 | KAIRO | Kurt |
| 4 | VYRA | Vita |
| 5 | RUNE | R-01 |
| 6 | BRIX | Blop |
| 7 | SHADE | Shadow |
| 8 | KREO | Skech |
| 9 | VEXA | Vera |
| 10 | LYRA | Leia |
| 11 | MARZ | Marta |
| 12 | NYX | Nika |
| 13 | BORO | Boris |
| 14 | MAKO | Max |
| 15 | GRIP | SAMBO |
| 16 | DUKA | UTKA |
| 17 | KLO | KLOZ |
| 18 | ILIX | ILLIDIA |
| 19 | HELIX | HELLDUCK |
| 20 | BRUT | BLOB |
| 21 | VANTA | REAPER |
| 22 | NULL | NUN |
| 23 | SAINT | SAINTSI |
| 24 | FRAY | FRAGILE |
| 25 | LUX | LUCI |
| 26 | KLYRA | KLIPOT |
| 27 | TORQ | TOOLNG |
| 28 | RIOT | REAPERCRIPPLE |
| 29 | OXIDE | OPLAGUE |
| 30 | RESERVED | — |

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

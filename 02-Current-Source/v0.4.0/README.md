# Potreby — fighting game for Duck

Potreby is the fighting game for Duck. The canonical project remains `projects/potreby/` in `Ivan-VHS/DAK`.

## Roster 0.4.0

The game now contains **14 named fighters**:

| # | Fighter | Signature |
|---:|---|---|
| 1 | Ivan | Yellow Line |
| 2 | Mora | Mora Shift |
| 3 | Kurt | Glass Break |
| 4 | Vita | Blue Sentinel |
| 5 | R-01 | Iron Pulse |
| 6 | Blop | Gold Rush |
| 7 | Shadow | Void Step |
| 8 | Skech | Ink Trap |
| 9 | Vera | Clean Answer |
| 10 | Leia | Sidewind |
| 11 | Marta | Red Circuit |
| 12 | Nika | Silent Edge |
| 13 | Boris | Last Sip |
| 14 | Max | Pink Mirage |

Ivan and Mora retain their original passive mechanics and signature identity. The first eight fighters are the named original lineup. Vera, Leia, Marta, Nika, Boris and Max come from the explicitly labeled NEW expansion row. Other small portraits in the larger 22-slot artwork remain unassigned until their identities are confirmed.

## Fighter artwork

`assets/fighters/fighters_atlas.png` contains fourteen 64×64 portraits in fighter ID order. `assets/fighters/fighter-art-index.json` describes the source compositions and exact tile coordinates. All eight Potreby source compositions are preserved in the consolidated ChatGPT Library folder `/Potreby/Character Art/Original Artwork`; the repository package contains the runtime atlas and provenance index, while standalone portrait crops remain in the Library collection. The unrelated legacy PONDL crossover artwork is archived separately as a reference.

The native fighter-select grid, gallery and match HUD display the portraits. The native match viewport still uses unique stylized vector characters; these are not presented as final frame-by-frame sprite animations. Full-body sprite sequences, timing and hit/hurt boxes remain separate approved assets and are not fabricated from portraits.

## Game systems

- Fourteen distinct fighter baselines, signatures and five-input comeback routes.
- Ivan's rhythm-pressure passive and Mora's phase-shift / guard-reflect passives remain unique.
- Nine established arenas.
- Native C++20/X11 tactical host with Arcade, Versus, Training and Gallery.
- Reaper `.rpr` 60 Hz simulation data, AI and campaign modules; Reaper acceptance tests are authored but cannot be executed without the reference runtime.
- Three-button input model and deterministic native self-tests.

## Build and test

From the repository root:

```sh
tar -xJf projects/potreby/source-package-v0.4.0.tar.xz -C projects/potreby
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
```

Native host dependencies: C++20, X11 development headers/libraries and libpng. The portrait atlas is copied into the build from `assets/fighters/` and installed under `share/potreby/fighters`.

## Boundaries and truthful status

The native host remains a tactical 10-input / 8-cell prototype; it is not the real-time Reaper engine. The Reaper source remains the target deterministic 60 Hz simulation and is not yet connected to the native renderer/input loop. Reaper acceptance tests are authored but not run here. Current host target is Linux/X11. No online PvP, rollback, complete animated sprite library, or final Duck desktop release certification is claimed.

The project remains free of audio-production modules and unrelated placeholder fighters.

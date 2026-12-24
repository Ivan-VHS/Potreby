# Potreby — game design boundary

## Positioning

Potreby is a standalone fighting-game project for Duck. The setting, final roster balance, character stories, stage identities and target modes remain governed by the project's canon materials. This runtime increment does not invent replacement lore or silently reclassify archival art as final playable assets.

## Current headless combat model

- Authoritative simulation: 60 fixed ticks per second.
- Coordinates: Q24.8 fixed-point world units (256 raw values per unit).
- Default health: 1000 units per fighter.
- Basic attack: 5 startup ticks, 2 active ticks, 10 recovery ticks.
- Basic attack damage: 80.
- Hitstun: 12 ticks; blockstun: 7 ticks; hit-stop: 4 following ticks.
- Hit and hurt geometry: axis-aligned rectangles; pushboxes keep fighters from occupying the same horizontal space.
- Input: normalized per tick; opposing directions cancel and block takes priority over attack.

These are baseline engineering values, not final competitive balance. They are encoded in the v1 moveset manifest and protected by combat regression tests.

## Deterministic constraints

The renderer does not own combat time. Presentation and audio consume snapshots or PCM buffers but cannot mutate the authoritative world. Replay v1 records normalized tick input, initialization parameters, PRNG version/seed and state hashes. Any replay format or simulation-rule incompatibility requires explicit versioning.

## Not yet part of the playable build

- final windowed renderer, camera, animation graph and live HUD;
- native Duck graphics/input/audio adapters;
- WAV decoder, device mixer integration and runtime-approved music/SFX assignments;
- final movesets for every character, command buffers, cancels, combos and advanced mechanics;
- training, local versus menu flow, campaign/story progression and online play;
- captured release banner and exactly three genuine gameplay preview frames.

The project remains a deterministic headless runtime foundation until the host presentation and input adapters are implemented and tested.

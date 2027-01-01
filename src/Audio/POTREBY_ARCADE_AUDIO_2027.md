# Potreby — Arcade audio intake (2027-01-01)

This intake records the original Suno-generated audio package for Potreby. The creative direction is now **bright arcade fighting-game anthems**, not dark cinematic underscore.

## Generated package

- 92 completed clips have been grouped in the private Suno workspace **Potreby — Arcade Audio Pack**.
- 49 assets are selected for the game-side delivery set: 12 soundtrack files (including both original Eightfold Arena sources and all four Eightfold Arena arcade remasters), 29 fighter battle shouts, English/Russian announcer packs, crowd chants, and five SFX packs.
- The other 43 takes remain available in the Suno workspace as alternate/archival material.
- The complete inventory and Suno URLs are stored in [potreby-arcade-audio-intake.v1.json](potreby-arcade-audio-intake.v1.json).

## Delivery status

The manifest is committed as an intake record only. **No audio binaries are committed yet.** Suno requires one download credit per selected song; the account had 60 download credits when checked, and this delivery set requires 49 WAV downloads. The download operation returned `requires_credit`; the files must not be fetched until the account owner approves that credit spend.

The selected paths in the manifest are the intended final WAV paths under the active native host's asset directory. Character voice clips may contain repeated takes; the audio-mastering step must trim each to one clean bark, normalize consistently, and verify peaks before enabling playback.

## Runtime boundary

The current active native C++20 build still declares runtime audio disabled in `project.json`. This intake does not change that claim or imply that audio playback is already integrated. The next implementation step is to add a bounded, optional presentation-audio backend, connect screen/arena/callout events outside the deterministic 60 Hz combat authority, wire packaging for Linux and Windows, and prove it with audio-asset and playback tests.

# Potreby: Native 2D Arcade Fighting Game

Potreby is the fighting game and canonical home for its game-specific canon, roster, combat rules, match state, replay semantics, presentation assets and player-facing experience.

The complete tracked source trees of **DAK** and **Reaper** are being consolidated into this repository as ordinary directories under `integrated/`. This preserves their source files alongside Potreby's own material without confusing operating-system or language-toolchain code with the game's combat authority. See [DAK and Reaper source consolidation](MIGRATION_DAK_REAPER.md).

## The playable game

- `Art/Original-User-Sheets/` — both new 15-cell fighter design sheets.
- `Art/Processed-Fighter-Atlases/` — transparent PNG atlases for IDs 1–15 and 16–30 (5×3, 256×288 cells).
- `Art/References/` — older character sheets, portraits, animation strip and runtime/UI references.
- `Art/Legacy-Packs/` — the three original ZIP art/source collections preserved byte-for-byte.
- `Audio/WAV/` — all nine uploaded WAV files.
- `Audio/MP3/` — all unique uploaded MP3 music references.
- `Project-Canon/` and `Project-Source-Snapshots/` — user canon and preserved 0.3 code/data/policy snapshot.
- `Manifests/` — atlas/source-audio manifests, full per-file SHA-256 index, and original artwork index.
- `integrated/DAK/` — full tracked DAK source tree.
- `integrated/Reaper/` — full tracked Reaper source tree.

The native game includes:

- Arcade / story run against adaptive CPU opponents;
- local two-player Versus;
- Training mode and a fighter Gallery;
- 14 named fighters and 9 arenas;
- eight-cell hand/foot/guard planning, procedural movement and jumping, hitbox-accurate contacts, blocking, knockback, wall-splat and neighbor-cell combo routes;
- local win/loss profile and last-match log.

This is a playable tactical prototype. It is not a claim of finished production art, online PvP, rollback netcode, final sprite animation or DAK release certification.

## Install a published release (Linux x86_64)

The normal user path is the prebuilt release installer; it does not compile the source tree.

From a Potreby checkout:

    python3 tools/install_potreby.py

The installer selects the newest stable GitHub Release containing both the Linux x86_64 TGZ package and SHA256SUMS. It verifies the archive before extraction and rejects unsafe archive entries.

Installed files go to ~/.local/opt/potreby/<release-tag>/. The launcher is placed at ~/.local/bin/potreby; add ~/.local/bin to PATH when needed. To install a specific preview or tagged release, pass --release <tag>.

- **HYR (`integrated/Reaper/hyr`):** reusable C17 engine runtime and CPU reference renderer.
- **Reaper (`integrated/Reaper`):** programming language, language-level game policies and versioned presentation contracts.
- **DAK (`integrated/DAK`):** operating-system and native user-space host source, sessions, input/surface callbacks and presentation lifecycle.
- **Potreby:** authoritative fighter roster, match/combat state, hit confirmation, damage, rounds, replay and game-specific assets.

## Developer build on Linux

Requirements: CMake 3.20+, a C++20 compiler, X11 development headers and libpng.

On Ubuntu/Debian:

See [HYR integration contract](docs/HYR_INTEGRATION_V1.md), [machine-readable contract](contracts/hyr/potreby-engine.v1.json) and [source consolidation record](MIGRATION_DAK_REAPER.md).

The active Potreby implementation will be available in the imported source tree at `integrated/DAK/projects/potreby`. The standalone HYR engine source will be available at `integrated/Reaper/hyr`. The original repositories remain unchanged upstream. DAK PR #767, Potreby bridge proposal PR #768 and deferral record PR #898 remain historical integration references; none should be described as a qualified live-window integration.

# Potreby Complete Fighting Library v1

Potreby is the fighting game and canonical home for its game-specific canon, roster, combat rules, match state, replay semantics, presentation assets and player-facing experience.

The complete tracked source trees of **DAK** and **Reaper** are being consolidated into this repository as ordinary directories under `integrated/`. This preserves their source files alongside Potreby's own material without confusing operating-system or language-toolchain code with the game's combat authority. See [DAK and Reaper source consolidation](MIGRATION_DAK_REAPER.md).

## Contents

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

## Audio custody

No original WAV is transcoded or overwritten. The 9 WAV files are preserved byte-for-byte, with hashes, channel counts, sample rates, bit depth and duration in `Manifests/audio-source-library.v1.json`. MP3 reference tracks are also preserved; one duplicate upload is represented once because its SHA-256 matches exactly. No track is considered runtime-approved by inclusion in this archive.

## Graphics scope

The two user-provided sheets are converted into transparent 5×3 atlases. Atlas 1 references the already established 15-fighter roster; atlas 2 references 15 new fighter identities. Each cell is indexed by stable fighter ID in the source repository. The full source sheets are retained.

## Historical work

Previous packs and the legacy character atlas are retained for traceability. These are not silently reclassified as final or currently playable assets.

## HYR game-engine integration

**HopeYouRise (HYR) is a general-purpose game engine only. It is not a game or a Potreby subsystem.** Potreby is a separate game that consumes HYR capabilities.

The integration boundary is:

- **HYR (`integrated/Reaper/hyr`):** reusable C17 engine runtime and CPU reference renderer.
- **Reaper (`integrated/Reaper`):** programming language, language-level game policies and versioned presentation contracts.
- **DAK (`integrated/DAK`):** operating-system and native user-space host source, sessions, input/surface callbacks and presentation lifecycle.
- **Potreby:** authoritative fighter roster, match/combat state, hit confirmation, damage, rounds, replay and game-specific assets.

Potreby is designed to use the external-world presentation mode: its native simulation remains authoritative and HYR/Reaper should consume a read-only, generation-bound match snapshot. Do not create a second mutable HYR world for the same match.

The intended visual motion set is idle, walk, light, heavy, special, guard and hit reaction. The target presentation contract uses the authoritative 60 Hz match frame index and freezes visual clip time during Potreby hitstop. The live host integration is **deferred**: DAK PR #898 records that the earlier adapter proposal in PR #768 does not match the current DAK public animation/render APIs and CMake targets. Reconcile those interfaces before treating the bridge as implemented. Until then, atlas decoding and compositing with the arena/HUD remain pending.

HYR does not add an audio mixer, DSP suite, codec stack or audio-device backend. The preserved source audio remains in this archive under its existing provenance; playback and DSP are handled outside the engine.

See [HYR integration contract](docs/HYR_INTEGRATION_V1.md), [machine-readable contract](contracts/hyr/potreby-engine.v1.json) and [source consolidation record](MIGRATION_DAK_REAPER.md).

The active Potreby implementation will be available in the imported source tree at `integrated/DAK/projects/potreby`. The standalone HYR engine source will be available at `integrated/Reaper/hyr`. The original repositories remain unchanged upstream. DAK PR #767, Potreby bridge proposal PR #768 and deferral record PR #898 remain historical integration references; none should be described as a qualified live-window integration.

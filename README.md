# Potreby Complete Fighting Library v1

This is a consolidated, hash-indexed preservation package for Potreby fighter art, sprites, historical visual work, source snapshots and user-supplied audio.

## Contents

- `Art/Original-User-Sheets/` — both new 15-cell fighter design sheets.
- `Art/Processed-Fighter-Atlases/` — transparent PNG atlases for IDs 1–15 and 16–30 (5×3, 256×288 cells).
- `Art/References/` — older character sheets, portraits, animation strip and runtime/UI references.
- `Art/Legacy-Packs/` — the three original ZIP art/source collections preserved byte-for-byte.
- `Audio/WAV/` — all nine uploaded WAV files.
- `Audio/MP3/` — all unique uploaded MP3 music references.
- `Project-Canon/` and `Project-Source-Snapshots/` — user canon and preserved 0.3 code/data/policy snapshot.
- `Manifests/` — atlas/source-audio manifests, full per-file SHA-256 index, and original artwork index.

## Audio custody

No original WAV is transcoded or overwritten. The 9 WAV files are preserved byte-for-byte, with hashes, channel counts, sample rates, bit depth and duration in `Manifests/audio-source-library.v1.json`. MP3 reference tracks are also preserved; one duplicate upload is represented once because its SHA-256 matches exactly. No track is considered runtime-approved by inclusion in this archive.

## Graphics scope

The two user-provided sheets are converted into transparent 5×3 atlases. Atlas 1 references the already established 15-fighter roster; atlas 2 references 15 new fighter identities. Each cell is indexed by stable fighter ID in the source repository. The full source sheets are retained.

## Historical work

Previous packs and the legacy character atlas are retained for traceability. These are not silently reclassified as final or currently playable assets.

## HYR game-engine integration

**HopeYouRise (HYR) is a general-purpose game engine only. It is not a game or a Potreby subsystem.** Potreby is a separate game that consumes HYR capabilities.

The integration boundary is:

- **HYR (Reaper repository):** reusable C17 engine runtime and CPU reference renderer.
- **Reaper:** language-level game policies and versioned presentation contracts.
- **DAK:** native user-space host, sessions, input/surface callbacks and presentation lifecycle.
- **Potreby:** authoritative fighter roster, match/combat state, hit confirmation, damage, rounds, replay and game-specific assets.

Potreby is designed to use the external-world presentation mode: its native simulation remains authoritative and HYR/Reaper should consume a read-only, generation-bound match snapshot. Do not create a second mutable HYR world for the same match.

The intended visual motion set is idle, walk, light, heavy, special, guard and hit reaction. The target presentation contract uses the authoritative 60 Hz match frame index and freezes visual clip time during Potreby hitstop. The live host integration is **deferred**: DAK PR #898 records that the earlier adapter proposal in PR #768 does not match the current DAK public animation/render APIs and CMake targets. Reconcile those interfaces before treating the bridge as implemented. Until then, atlas decoding and compositing with the arena/HUD remain pending.

HYR does not add an audio mixer, DSP suite, codec stack or audio-device backend. The preserved source audio remains in this archive under its existing provenance; playback and DSP are handled outside the engine.

See [HYR integration contract](docs/HYR_INTEGRATION_V1.md) and [machine-readable contract](contracts/hyr/potreby-engine.v1.json).

The active Potreby implementation remains in DAK at https://github.com/Ivan-VHS/DAK/tree/main/projects/potreby. The standalone HYR engine source remains in Reaper at https://github.com/Ivan-VHS/Reaper/tree/main/hyr. DAK PR #767 is the open draft for the generic HYR host adapter. DAK PR #768 is an earlier Potreby bridge proposal; DAK PR #898 later records that the bridge is deferred pending API/CMake reconciliation. None of these should be described as a qualified live-window integration.

## Polyglot Native

Optional native interop module: [ABI, build instructions and project-specific boundaries](modules/polyglot-native/README.md) · [C ABI header](modules/polyglot-native/include/ivhs_polyglot.h) · [smoke test](modules/polyglot-native/tests/polyglot_smoke.c).

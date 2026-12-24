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

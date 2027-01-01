# Potreby — Arcade audio integration (2027-01-01)

## Generated package

The private Suno workspace Potreby — Arcade Audio Pack contains 92 completed clips. The selected 49-source delivery set includes:
- 12 music WAVs, including both original Eightfold Arena takes and all four Eightfold arcade remaster takes;
- 29 primary fighter shout recordings;
- English and Russian announcer recordings with 27 phrases each;
- one arena crowd-chant bank;
- five SFX pack exports, split into nine named one-shots.

The remaining 43 Suno takes stay in the workspace as alternatives/reference material. Full source IDs and song URLs remain in potreby-arcade-audio-intake.v1.json.

## Credit and download receipt

The user approved 49 Suno download credits. Suno issued 49 WAV download URLs, and account usage then showed 11 download credits remaining. The binary payloads could not be transferred from the temporary signed S3 URLs through the available execution environment; they are not committed in this PR. No placeholders or silent files were substituted.

## Code integration

The active native C++20 source has a shared FFplay-based presentation audio director in source/audio_runtime.cpp: screen/arena-specific looping music, separate music/SFX/voice states, pause handling, UI/combat/announcer/fighter/crowd cues, Linux/X11 and Windows/Win32 host wiring, optional post-build/install packaging, and routing/manifest/preparation tests.

Audio is a presentation side effect outside the deterministic combat resolver, state hashes and replay identity. The runtime is offline and supports POTREBY_AUDIO_DIR, POTREBY_FFPLAY and POTREBY_AUDIO_LANG.

## Materialization still required

The Suno WAV files must be saved locally under filenames matching the UUIDs in data/audio-runtime.v1.json. Run tools/prepare_potreby_audio.py to normalize music/voice/SFX to 48 kHz PCM-16, segment all 54 announcer phrases using Suno word-alignment timings, segment nine SFX cues, trim battle barks and create a preparation report with SHA-256 hashes. Then run tools/validate_audio_manifest.py with --asset-root assets/audio to prove that all required runtime assets are present.

A fighter bark is accepted only when a short clean utterance is found. Suno word alignment is used for the selected clips where available. VITA, VERA, KLIPOT and REAPERCRIPPLE are explicitly blocked for manual review based on the speech QA/alignment results; the importer does not invent or silently substitute a clean take.

## Release gate

project.json records allow_audio_playback=true (the code capability exists) and runtime_audio_claimed=false (binary content is not yet staged and validated). Do not enable release claims until required manifest-backed files exist and both host packages include them.

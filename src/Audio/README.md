# Potreby arcade audio assets

Potreby has a shared C++20 presentation-audio API and host integration for Linux/X11 and Windows/Win32. The runtime contract is in:
- src/02-Current-Source/v0.4.0/source/audio_runtime.hpp
- src/02-Current-Source/v0.4.0/source/audio_runtime.cpp
- src/02-Current-Source/v0.4.0/data/audio-runtime.v1.json

## Creative direction

Bright, melodic arcade fighting-game anthems: champion-entry fanfares, electro-rock/big-beat hooks, brass/synth motifs, bouncy bass and punchy breakbeats. The voice/SFX bank includes fighter battle barks, bilingual announcements, crowd chants, menu sounds, impacts, guards, counters, round starts and KO/victory stingers.

## Eightfold Arena preservation

All six Eightfold lineage files remain selected in the runtime manifest: both original takes and all four arcade remaster takes. Originals stay separately identified as source archive; remaster variants stay separate, with alternatives retained.

## Selected delivery set

- 12 soundtrack records;
- 29 fighter battle barks;
- 27 English and 27 Russian announcer phrases;
- one arena crowd-chant bank;
- nine named SFX one-shots from five Suno SFX packs.

The complete 92-clip Suno inventory and selected source IDs are in potreby-arcade-audio-intake.v1.json. Runtime ID-to-path mapping is in data/audio-runtime.v1.json.

## Download and import state

The user approved 49 Suno WAV download credits. Suno issued 49 WAV download URLs; account usage then showed 11 download credits remaining.

**The WAV binary files have not yet been copied into this Git checkout.** The temporary signed S3 URLs could not be fetched by this execution environment, so no dummy or silent files were added. project.json keeps runtime_audio_claimed=false until files are staged, processed and validated.

Save each selected WAV as its Suno clip UUID plus .wav in a staging directory, then run:

~~~sh
python src/02-Current-Source/v0.4.0/tools/prepare_potreby_audio.py --repo-root . --source-dir /path/to/suno-wav-staging
python src/02-Current-Source/v0.4.0/tools/validate_audio_manifest.py --manifest src/02-Current-Source/v0.4.0/data/audio-runtime.v1.json --asset-root src/02-Current-Source/v0.4.0/assets/audio
~~~

The preparation pipeline targets 48 kHz PCM-16 WAV, stereo music around -16 LUFS, mono voice/SFX around -18 LUFS and -1.5 dBTP. It uses Suno lyric-alignment timestamps for all 54 announcer phrases and every aligned fighter bark, splits SFX packs on short silences, and publishes assets transactionally. VITA, VERA, KLIPOT and REAPERCRIPPLE are explicitly flagged for manual bark review; the bank is not published while those reviews remain unresolved.

## Runtime controls
- F10 — toggle soundtrack music.
- F11 — toggle sound effects.
- F12 — toggle character voices, announcer and crowd.
- POTREBY_AUDIO_DIR — override the asset root.
- POTREBY_FFPLAY — override the FFplay executable.
- POTREBY_AUDIO_LANG=ru — select Russian callouts; English is default.

FFmpeg/FFplay is a runtime prerequisite. If FFplay or assets are unavailable, gameplay remains available and combat/replay state is unchanged.

# Potreby audio asset staging

This document describes the one-time handoff from Suno downloads to the native game asset tree.

## 1. Collect the WAV source files

Save the 49 selected Suno WAV exports into one local folder. The source filename must be the clip UUID with a .wav extension; the exact ID list is in data/audio-runtime.v1.json. Do not rename an original ID to a character or track title. Keep the two original Eightfold Arena files and all four Eightfold remasters.

## 2. Prepare the runtime bank

Run from the repository root:

~~~sh
python src/02-Current-Source/v0.4.0/tools/prepare_potreby_audio.py --repo-root . --source-dir /path/to/suno-wav-staging
~~~

The tool:
- converts the 12 music files to stereo 48 kHz PCM-16 and applies the game music loudness/true-peak target;
- converts fighter and announcer voices to mono 48 kHz PCM-16;
- trims each fighter bark to the first detected clean short utterance, and refuses to publish if any fighter needs review;
- cuts the two 27-line announcer tracks using Suno word-alignment timing bounds (with short consonant-safe padding);
- segments the five SFX packs into the nine named runtime cues;
- creates a preparation report with file sizes and SHA-256 hashes;
- builds into a temporary sibling folder and only replaces assets/audio when the complete package is ready.

An existing assets/audio folder is never overwritten unless --overwrite is supplied. A failed/incomplete run does not replace the previous installed bank.

## 3. Validate and build

~~~sh
python src/02-Current-Source/v0.4.0/tools/validate_audio_manifest.py --manifest src/02-Current-Source/v0.4.0/data/audio-runtime.v1.json --asset-root src/02-Current-Source/v0.4.0/assets/audio
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
~~~

The asset validator checks all 12 music records, all 29 fighter voices, both 27-phrase announcer banks, the crowd clip and all nine SFX files. Release packaging copies the audio directory beside the native executable when present.

## 4. Runtime controls and fallback

F10 toggles music; F11 toggles SFX; F12 toggles voice/crowd. Set POTREBY_AUDIO_LANG=ru for Russian callouts, POTREBY_AUDIO_DIR to override the asset root and POTREBY_FFPLAY to override the FFplay binary. FFmpeg/FFplay must be installed on the target machine. Missing assets/audio or FFplay must never block boot or affect the deterministic 60-Hz combat simulation.

## Delivery status

The source manifest, runtime and import/validation tools are committed. Suno has unlocked the 49 selected WAV exports, but the binary files still need to be placed in a local staging folder and imported with the command above; they are not yet part of this repository checkout.

# Potreby 0.4.0 — active native game source

This directory is the active C++20 game source used by the repository-root CMake project. Build from the repository root.

## Game modes and round model
- Arcade/story against CPU opponents.
- Local two-player Versus.
- Training and fighter Gallery.
- Before a round, each player locks exactly eight ordered cells. Every cell is Hand, Foot or Guard.
- Each cell lasts 5–15 seconds and contains fifteen procedural phases. Once both plans are locked, the round resolves automatically in the deterministic 60 Hz simulation.

The plan is the player's strategic input. Do not replace it with direct movement/attack controls or a conventional real-time fighter command list.

## Combat foundation

The shared C++20 combat runtime resolves approach, retreat, jumping, startup/active/recovery, hitbox/hurtbox contacts, pushboxes, guarding, guard pressure, counters, combos, hitstop, hitstun, knockback, wall splats and round completion. CPU opponents build an adaptive eight-cell plan.

## Native hosts
- Linux x86_64: X11 host at source/main.cpp.
- Windows 10/11 x64: Win32/GDI+ host at source/windows_main.cpp.

Both hosts use the shared presentation audio director. Audio is called outside the deterministic combat resolver, replay digest and state hash.

## Arcade audio runtime

The common audio API is source/audio_runtime.hpp and source/audio_runtime.cpp. Music is selected by screen, story progression and arena using data/audio-runtime.v1.json. The runtime has separate music/SFX/voice toggles, looping music, pause handling, UI/combat stingers, 29 fighter barks, bilingual announcer banks and crowd chants.

Runtime controls: F10 toggles music, F11 toggles SFX, F12 toggles voice/crowd. Set POTREBY_AUDIO_LANG=ru to use Russian announcements. Set POTREBY_AUDIO_DIR to override assets/audio, and POTREBY_FFPLAY to select the FFplay executable. FFmpeg/FFplay must be installed.

### Audio asset staging

Full handoff instructions: [docs/AUDIO_ASSET_SETUP.md](docs/AUDIO_ASSET_SETUP.md).

The integration code and 49-file inventory are committed, but the Suno WAV binaries have not yet been materialized into this checkout. The project intentionally does not claim audio assets are shipped.

After saving each WAV as its Suno clip UUID plus .wav in a staging folder, run:

~~~sh
python src/02-Current-Source/v0.4.0/tools/prepare_potreby_audio.py --repo-root . --source-dir /path/to/suno-wav-staging
python src/02-Current-Source/v0.4.0/tools/validate_audio_manifest.py --manifest src/02-Current-Source/v0.4.0/data/audio-runtime.v1.json --asset-root src/02-Current-Source/v0.4.0/assets/audio
~~~

The preparation tool targets 48 kHz PCM-16, stereo music and mono voice/SFX. It segments announcer and SFX packs by silence and reports fighter barks that need review. Do not set runtime_audio_claimed to true until every required file exists and the validator passes.

## Build and test
~~~sh
sudo apt-get install -y build-essential cmake libx11-dev libpng-dev python3 ffmpeg
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
~~~

On Windows, use docs/WINDOWS_BUILD.md, install FFmpeg and ensure ffplay.exe is on PATH.

Online PvP, rollback networking, spectator mode and complete campaign persistence are not claimed as shipped features.

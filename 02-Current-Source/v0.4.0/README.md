# Potreby 0.4.0 — source package

Potreby is a fighting game for DAK. This package contains the current native C++20/X11 host prototype and the Reaper v1 simulation source snapshot.

## Runtime/source boundaries

- Reaper .rpr contains the real-time 60 Hz combat prototype, fighter/move tables, deterministic CPU policy and nine-stage arcade route.
- The new Reaper modules define integer clock arithmetic, input replay records and layered scene metadata.
- The native C++20/X11 executable remains a legacy tactical presentation proof. It is not yet connected to the Reaper combat loop.
- Helios and Industar are data profiles. Their asset keys do not mean final scene art or renderer support is already shipped.
- WAV synthesis is a separate developer tool; no audio playback or runtime audio subsystem is included.

## Native host build

Requirements: CMake 3.20+, C++20, X11 development files and libpng.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

The CTest suite covers the native self-test, CLI help/version and the offline WAV generator self-test. It does not execute Reaper .rpr source.

## Offline WAV preview

~~~sh
./build/potreby_wav_synth --self-test
./build/potreby_wav_synth --output preview.wav --frequency 440 --sample-rate 22050 --duration-ms 180
~~~

## Reaper modules

- reaper/source/potreby.rpr — public API
- reaper/source/potreby_engine.rpr — combat state and fixed-step resolver
- reaper/source/potreby_data.rpr — roster, arenas and move templates
- reaper/source/potreby_ai.rpr — deterministic CPU opponent
- reaper/source/potreby_arcade.rpr — nine-stage arcade progression
- reaper/source/potreby_time.rpr — integer 60 Hz clock
- reaper/source/potreby_replay.rpr — ordered inputs and state checksums
- reaper/source/potreby_scene.rpr — Helios/Industar layer profiles
- reaper/tests/test_potreby.rpr and test_replay.rpr — Reaper acceptance programs

The Reaper acceptance programs require the Reaper v1 reference runtime. Runtime execution was not available during this update; these tests are authored, not reported as passed.

## Current limits

No release-ready DAK desktop integration, Reaper-to-renderer/input adapter, final full-body sprite animation library, online PvP, rollback networking or production replay storage is claimed. The tactical-versus-real-time product decision remains documented in the repository's open-decision log.

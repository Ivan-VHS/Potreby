# Potreby

Deterministic fighting-game engineering for DAK: a fixed-tick combat core, explicit content data, reproducible input traces, and layered stage contracts.

<p align="center">
  <img src="POTREBY_8K_Impact_ContactSheet.jpg" alt="Potreby visual contact sheet" width="32%" />
  <img src="POTREBY_Impact_03_Illidia_vs_Blob.gif" alt="Potreby impact animation study" width="32%" />
  <img src="selected-character-atlas.webp" alt="Potreby character atlas reference" width="32%" />
</p>
<p align="center"><sub>Archive contact sheet · impact study · roster atlas reference. These are references, not a claim that final in-game animation is complete.</sub></p>

| System | Contract | Current state |
|---|---|---|
| Simulation time | Integer microseconds accumulated against 60 ticks/s | Reaper clock module added |
| Combat solver | Reaper .rpr, frame-based startup / active / recovery, hitstop and guard | 0.4.0 prototype; native host is not yet connected |
| Stage composition | Ordered layers, Q16 parallax, U16 opacity; Helios and Industar profiles | Data contract added; renderer/assets remain separate |
| WAV synthesis | Deterministic PCM16 WAV generation, offline only | Standalone C++20 developer tool |

## Build and verify

Requirements: CMake 3.20+, a C++20 compiler, X11 development files and libpng for the native host target.

~~~sh
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby

cmake -S 02-Current-Source/v0.4.0 -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure

# Native host help / version
./02-Current-Source/v0.4.0/release/bin/potreby --help
./02-Current-Source/v0.4.0/release/bin/potreby --version
~~~

If the selected generator is multi-configuration, the executable may be under a configuration subdirectory such as Release. The native host target is an integration prototype; it is not yet the Reaper real-time renderer/input host.

## Offline WAV utility

The WAV generator is deliberately outside the gameplay runtime. It creates a short mono PCM16 tone using integer phase and envelope arithmetic; it does not load samples, play audio, or add an audio subsystem to Potreby.

~~~sh
cmake --build build/potreby --target potreby_wav_synth
build/potreby/potreby_wav_synth --self-test
build/potreby/potreby_wav_synth --output preview.wav --frequency 440 --sample-rate 22050 --duration-ms 180
~~~

On multi-configuration generators, this tool may also be placed under the build configuration directory.

## Reaper source

The public entry point is 02-Current-Source/v0.4.0/reaper/source/potreby.rpr. Its imported modules separate content tables, simulation, CPU policy, arcade progression, integer time, replay records and scene-layer data. Replay frames preserve both players' normalized inputs and a post-step world checksum; persistent replay-file storage is still a separate task.

The Reaper acceptance programs are in 02-Current-Source/v0.4.0/reaper/tests. They target the Reaper v1 reference runtime. That runtime was not available during this repository update, so the Reaper tests are authored but **not reported as executed**. Native CMake/CTest does not execute .rpr programs.

## Architecture decisions

- [ADR index](ADR/README.md)
- [Architecture and implementation status](02-Current-Source/v0.4.0/docs/status-2026-12-24.md)
- [Known conflicts and open product decisions](01-Product-Canon/CONFLICTS_AND_OPEN_DECISIONS.md)
- [Archive inventory and provenance](ARCHIVE_OVERVIEW.md)

The existing product-canon conflict between the tactical design and the real-time Reaper prototype remains visible; this update does not silently resolve it. The Reaper work adds reproducible engineering contracts without claiming that the native presentation, final animation assets, DAK desktop integration, online play or production replay storage are complete.

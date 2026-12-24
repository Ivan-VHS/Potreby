# ADR-0006: Standalone offline WAV synthesis

- Status: Accepted
- Date: 2026-12-24
- Scope: Developer utility only; explicitly outside gameplay runtime

## Context

A reproducible WAV fixture is useful for checking export code and downstream asset handling. Shipping an audio engine or generator inside the combat runtime would add dependencies and blur the boundary between the game and a content tool.

## Decision

Provide a standalone C++20 command-line utility that writes mono PCM16 RIFF/WAVE files. The initial oscillator, phase accumulator and envelope use integer arithmetic. The tool is built as a separate executable and is not linked into the game target.

The utility does not play audio, ingest source recordings, bundle generated sounds into releases or modify archived WAV/MP3 files. Runtime audio remains outside this implementation.

## Consequences

Positive:
- WAV output can be generated deterministically for tests and tooling.
- The game binary acquires no new audio dependency.
- Source audio custody remains unchanged.

Cost:
- The first generator is intentionally limited to synthetic preview tones.
- It is not a music workstation, sound-effects engine or production asset pipeline.
- Any future runtime audio system requires its own explicit product and architecture decision.

## Implementation status

potreby_wav_synth.cpp is built as an independent CMake target. Its self-test checks deterministic output and RIFF/WAVE payload size. No audio playback or runtime audio module is introduced.

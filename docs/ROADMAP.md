# Potreby implementation roadmap

This roadmap describes the implementation in the repository. A checkbox means code or a repeatable check exists; it does not imply a finished game or a DAK production release.

## A — Foundation

- [x] Existing C++20/CMake target retained and extended.
- [x] `.gitignore`, `.gitattributes`, `.editorconfig` added.
- [x] Architecture and verified build commands documented.
- [x] Windows and Linux CI build matrix added.
- [x] Clean configure/build/test is a CI gate.

## B — Authoritative tick

- [x] Fixed 60 Hz integer accumulator.
- [x] Q24.8 fixed-point world coordinate type and documented units.
- [x] 64-bit tick counter and canonical `InputFrame`.
- [x] PCG-XSH-RR 64/32 algorithm with explicit version 1.
- [x] Cadence test: equal elapsed time at 60 and 120 render updates yields 60 simulation ticks.

## C — Combat foundation

- [x] Frame-based fighter state machine.
- [x] Moveset schema and C++/Python validators.
- [x] Axis-aligned hitbox/hurtbox solver.
- [x] Deterministic pushbox separation.
- [x] Hit-stop counter and boundary regression test.
- [x] Simultaneous-hit trade and out-of-range/vertical-miss scenarios.

## D — Replay

- [x] `.rply` v1 header, explicit little-endian fields and version checks.
- [x] Per-tick normalized input recording.
- [x] Deterministic state hash.
- [x] Replay record/playback smoke test in CTest/CI.
- [x] First-difference CLI tool.

## E — Presentation and resources

- [x] CPU pixel canvas and HUD snapshot interface.
- [x] `helios_44m` and `industar_50` presentation layer records.
- [x] Optional integer optical pass, disabled by default.
- [x] PCM16 integer mixer with per-voice envelopes.
- [x] Atlas, presentation-layer, moveset and WAV source-manifest validators.
- [ ] Real host audio decoder/device adapter and runtime-approved WAV assignments.
- [ ] Renderer/window/input adapter and in-game HUD capture.

## F — Showcase and release cycle

- [x] README build/test commands match the current CMake project.
- [x] Issue and pull-request templates.
- [x] CPack packaging target; release workflow runs tests before packaging.
- [ ] Banner captured from final presentation build.
- [ ] Exactly three genuine in-game preview frames captured from a runnable build.
- [ ] Local smoke-tested Windows/Duck packages and release notes.

## Current boundary

This increment delivers a deterministic headless combat/runtime foundation. It is not a complete playable fighting game, not a renderer, not a production audio backend, and not a verified native Duck application. Stage F visual assets remain open until the presentation adapter can produce genuine captures.

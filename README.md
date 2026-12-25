# Potreby

**Potreby** is a tactical fighting game for **DAK**. The repository has one default product build: the native C++20/X11 game in `02-Current-Source/v0.4.0`.

## The playable game

The canonical gameplay path is a tactical duel: choose a fighter, plan a ten-input sequence, then watch the resolver play it across eight combat cells. This is the selected game loop; the separate real-time Reaper path remains a technical prototype, not a second game.

The native game includes:

- Arcade / story run against adaptive CPU opponents;
- local two-player Versus;
- Training mode and a fighter Gallery;
- 14 named fighters and 9 arenas;
- fighter-specific signature routes, comeback routes, guard, evasion, Fake-Out, Just Guard, anti-spam and arena wall-splat mechanics;
- local win/loss profile and last-match log.

This is a playable tactical prototype. It is not a claim of finished production art, online PvP, rollback netcode, final sprite animation or DAK release certification.

## Install a published release (Linux x86_64)

The normal user path is the prebuilt release installer; it does not compile the source tree.

From a Potreby checkout:

```sh
python3 tools/install_potreby.py
```

The installer selects the newest stable GitHub Release containing both the Linux x86_64 TGZ package and `SHA256SUMS`. It verifies the archive before extraction and rejects unsafe archive entries.

Installed files go to `~/.local/opt/potreby/<release-tag>/`. The launcher is placed at `~/.local/bin/potreby`; add `~/.local/bin` to `PATH` when needed. To install a specific preview or tagged release, pass `--release <tag>`.

**Availability:** the current GitHub Releases page does not yet contain a compatible install package. The installer reports this clearly until a tagged release publishes the package and checksum. Windows and macOS packages are not claimed.

## Developer build on Linux

Requirements: CMake 3.20+, a C++20 compiler, X11 development headers and libpng.

On Ubuntu/Debian:

```sh
sudo apt-get update
sudo apt-get install -y build-essential cmake libx11-dev libpng-dev pkg-config libsdl2-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Run the game from a graphical X11 desktop:

```sh
./build/bin/potreby
```

CLI checks:

```sh
./build/bin/potreby --help
./build/bin/potreby --version
./build/bin/potreby --self-test
```

The interactive window needs an X11 display. The automated self-test and CLI checks do not.

## Controls

The title screen lists the four modes. In fighter select, Player 1 uses the arrow keys or A/D/W/S; Player 2 uses I/J/K/L. During planning, Player 1 uses Z (punch), X (kick), C (guard), Space (one-shot fake-out), Backspace (undo) and Enter (resolve). Local Player 2 uses N, M, comma and period.

## Release package and installation

The tagged release workflow compiles and tests the Linux x86_64 executable, creates a TGZ installation package, generates SHA-256 checksums, and attaches the executable, package and checksum file to the GitHub Release after the checks pass. The TGZ contains the executable, this README and the Apache-2.0 license.

The portable package excludes the historical portrait atlas until its redistribution rights have been verified per asset. A source checkout can load the local atlas; the binary package uses a built-in monogram fallback and does not require archived artwork.

## Repository map

- `02-Current-Source/v0.4.0/` — the one active native game, roster data, Reaper source material and native self-tests.
- `01-Product-Canon/` — product decisions, identity, visual contract and asset provenance.
- `03-DAK-Integration/` — DAK adapter contracts; these require the corresponding DAK source tree and are not standalone builds.
- `Art/`, `Manifests/`, `2026-12-22-23/`, `Project-Source-Snapshots/` and dated archives — preserved source/reference material, not extra game executables.
- root `src/`, `include/`, `tests/` and `tools/` — retained deterministic runtime/replay research foundation; they are not built as a second game target.

Historical prototypes and input archives are preserved for provenance, not presented as active competing products.

## License and content

The code distribution includes the repository's Apache License 2.0. Third-party libraries retain their own licenses. Archived artwork and media remain subject to the per-asset provenance and redistribution audit; their presence in Git does not grant permission to bundle them.

## Polyglot Native

Optional native interop module: [ABI, build instructions and project-specific boundaries](modules/polyglot-native/README.md) · [C ABI header](modules/polyglot-native/include/ivhs_polyglot.h) · [smoke test](modules/polyglot-native/tests/polyglot_smoke.c).

## Engineering workflow

The repository also includes issue and pull-request templates, a security policy, editor and Git attributes, and a machine-checked repository profile. Validate the versioned game data with:

```sh
python tools/validate_data.py
```

See [the repository engineering profile](docs/REPOSITORY_PROFILE.md) for contribution boundaries and validation requirements.


## Procedural Combat 2027

The native eight-cell combat runtime is documented in [Russian — Eight-Cell Protocol 2027](docs/PROCEDURAL_COMBAT_2027_RU.md) and [English — Procedural Combat 2027](docs/PROCEDURAL_COMBAT_2027.md).

Build the native target and run the focused contract suite from the repository root:

```sh
sudo apt-get install -y cmake g++ libx11-dev libpng-dev pkg-config libsdl2-dev
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
./build/potreby/bin/potreby --self-test
```

The native host now edits eight-cell plans directly in Arcade, Versus and Training, advances the procedural combat runtime at fixed 60 Hz, renders combat state and submits actual combat events to the SDL2 live SFX engine. The CPU builds its counter-plan at lock-in. Full cinematic combo-specific animation variants and gamepad/touch input remain future presentation work.

The native combat runtime exposes its event journal through `write_audio_request_json`; the resulting request can be passed directly to the standalone VentuSample renderer.


### Eight-cell gameplay controls

The native match flow now uses the procedural runtime directly. Player 1 selects one of eight cells with arrows/A-D (or keys 1–8) and assigns HAND with Z, FOOT with X, GUARD with C. In local Versus, Player 2 selects with [ / ] or U/O (F1–F8 direct) and assigns HAND with N, FOOT with M, GUARD with comma. Enter locks the plans. Backspace/Delete reset the selected cell; Escape returns to fighter select.

The native host uses SDL2 for low-latency live sound effects. A full match event tape is written to `~/.local/share/potreby/last_combat_audio.json`; VentuSample can render that exact 60 Hz event stream to PCM16 WAV.

From a VentuSample checkout, render the exported match tape with:

```sh
dotnet run --project engines/Ventu.PotrebyAudio -- --request ~/.local/share/potreby/last_combat_audio.json --output ./potreby-round.wav
```

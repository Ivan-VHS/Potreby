# Potreby: Native 2D Arcade Fighting Game

**Potreby** is a tactical fighting game for **DAK**. The repository has one default product build: the native C++20/X11 game in 02-Current-Source/v0.4.0.

## The playable game

The canonical gameplay path is a procedural tactical duel: each player locks eight cells using only hand attack (P), foot attack (K) or guard (G). The native 60 Hz simulation resolves each cell for 5–15 seconds through fifteen procedural decision phases. Fighters move, jump, close or break distance, attack continuously or defend; damage requires a real hitbox/hurtbox intersection. Neighboring cells unlock combo routes. The separate Reaper path remains a technical prototype, not a second game.

The native game includes:

- Arcade / story run against adaptive CPU opponents;
- local two-player Versus;
- Training mode and a fighter Gallery;
- 14 named fighters and 9 arenas;
- eight-cell hand/foot/guard planning, procedural movement and jumping, hitbox-accurate contacts, blocking, knockback, wall-splat and neighbor-cell combo routes;
- local win/loss profile and last-match log.

This is a playable tactical prototype. It is not a claim of finished production art, online PvP, rollback netcode, final sprite animation or DAK release certification.

## Install a published release (Linux x86_64)

The normal user path is the prebuilt release installer; it does not compile the source tree.

From a Potreby checkout:

    python3 tools/install_potreby.py

The installer selects the newest stable GitHub Release containing both the Linux x86_64 TGZ package and SHA256SUMS. It verifies the archive before extraction and rejects unsafe archive entries.

Installed files go to ~/.local/opt/potreby/<release-tag>/. The launcher is placed at ~/.local/bin/potreby; add ~/.local/bin to PATH when needed. To install a specific preview or tagged release, pass --release <tag>.

**Availability:** the current GitHub Releases page does not yet contain a compatible install package. The installer reports this clearly until a tagged release publishes the package and checksum. Windows and macOS packages are not claimed.

## Developer build on Linux

Requirements: CMake 3.20+, a C++20 compiler, X11 development headers and libpng.

On Ubuntu/Debian:

    sudo apt-get update
    sudo apt-get install -y build-essential cmake libx11-dev libpng-dev
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

Run the game from a graphical X11 desktop:

    ./build/bin/potreby

CLI checks:

    ./build/bin/potreby --help
    ./build/bin/potreby --version
    ./build/bin/potreby --self-test

The interactive window needs an X11 display. The automated self-test and CLI checks do not.

## Release package and installation

The tagged release workflow builds and tests the Linux x86_64 executable, performs an X11 window smoke test, creates a TGZ installation package, checks the ELF target and exact package contents, and runs the packaged executable's headless CLI/self-test. It rejects unexpected payloads, path traversal and links, and verifies that the staged executable is byte-identical to the executable inside the archive.

A release manifest records the exact source commit, tag, platform, toolchain, source timestamp, artifact sizes and SHA-256 digests. The `SHA256SUMS` file covers the standalone binary, TGZ archive and release manifest; checksums are re-checked before GitHub publication. The installer still verifies the TGZ checksum and extracts into a versioned user directory.

The portable package includes only the executable, README and Apache-2.0 license. Historical artwork, candidate sprite atlases and source audio libraries are not bundled until separate provenance and redistribution review permits it.

## Repository map

- 02-Current-Source/v0.4.0/ — the one active native game, roster data, Reaper source material and native self-tests.
- include/potreby/, src/, tests/ — deterministic reference library, replay code and acceptance tests.
- tools/ — installers, project-data validators, replay utilities and repository audit.
- 01-Product-Canon/ — product decisions, identity, visual contract and asset provenance.
- 03-DAK-Integration/ — DAK adapter contracts; these require the corresponding DAK source tree and are not standalone builds.
- Art/, Manifests/, 2026-12-22-23/, Project-Source-Snapshots/ and dated archives — preserved source/reference material, not extra game executables.

Historical prototypes and input archives are preserved for provenance, not presented as active competing products.

## License and content

The code distribution includes the repository's Apache License 2.0. Third-party libraries retain their own licenses. Archived artwork and media remain subject to the per-asset provenance and redistribution audit; their presence in Git does not grant permission to bundle them.

## Polyglot Native

Optional native interop module: ABI, build instructions and project-specific boundaries are documented in modules/polyglot-native/README.md. The C ABI header is modules/polyglot-native/include/ivhs_polyglot.h and the smoke test is modules/polyglot-native/tests/polyglot_smoke.c.

## Engineering workflow

CI validates the canonical data, installer transaction, asset manifests and release verifier; a separate native job runs the C++ tests under AddressSanitizer and UndefinedBehaviorSanitizer. The release candidate is published only after the packaged bytes pass the same release gates.

See [the repository engineering profile](docs/REPOSITORY_PROFILE.md) for contribution boundaries, [the ecosystem calibration map](docs/ECOSYSTEM_CALIBRATION.md) for cross-repository ownership, and the release workflow for its evidence gates.

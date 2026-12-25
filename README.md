# Potreby

Potreby is a native tactical fighting-game prototype. The default product target is the C++20/X11 application in `02-Current-Source/v0.4.0/`; the root CMake project builds that target and packages a minimal Linux x86_64 runtime.

This repository also preserves versioned combat/data references, Reaper source contracts, DAK integration material, presentation references and a historical C++20 core prototype under `Potreby/` (version 0.1.0). These layers have different maturity and runtime boundaries: a source file or manifest being present does not mean it is part of the shipped executable.

## Fighter roster

The native 0.4.0 game contains 29 named fighters: the original 14 plus SAMBO, UTKA, KLOZ, ILLIDIA, HELDDUCK, BLOB, REAPER, NUN, SAINTSI, FRAGILE, LUCI, KLIPOT, TOOLNG, REAPERCRIPPLE and OPLAGUE. The transparent 15-cell sprite atlas maps only to the added fighters; the original portraits and procedural silhouettes remain assigned to the original roster. Capacity slot 30 is reserved without inventing a character. See `02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md` and `02-Current-Source/v0.4.0/assets/fighters/fighter_roster_30.json`.

## Build and test

Requirements: CMake 3.20+, a C++20 compiler, X11 development headers, libpng development headers, and Python 3 for the complete quality suite. Install FFmpeg (including `ffplay`) for in-game soundtrack playback.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
```

Run the data and integration-contract checks directly:

```sh
python tools/validate_data.py
python tools/validate_assets.py \
  --sprite-manifest Manifests/sprite-atlas-manifest.v1.json \
  --audio-manifest Manifests/audio-source-library.v1.json \
  --layer-manifest Manifests/presentation-layers.v1.json \
  --moveset Manifests/default-moveset.v1.json \
  --asset-root .
python tools/validate_ecosystem_calibration.py
python tools/repository_audit.py --check
```

The registered Python CTest gates cover the release-bundle verifier, source/version calibration, cross-repository policy manifest and repository hygiene helpers. CI installs Python and fails if the test suite is empty.

## Import the six soundtrack files

The native music player uses six finished MP3 themes. The original media remains separately supplied rather than being added to the source tree or public release package. After obtaining the soundtrack asset pack, import its `Audio/MP3` directory into a source checkout:

```sh
python tools/install_potreby_music_assets.py \
  --repo-root . \
  --source-dir /path/to/Potreby-Music-Theme-Integration/Audio/MP3
```

The importer validates all six filenames, sizes and SHA-256 digests against `Manifests/audio-source-library.v1.json`, refuses conflicting files and is safe to run again. It does not transcode or rename the MP3 files. Install FFmpeg (including `ffplay`) before launching the game; press `F10` to toggle music.

## Release package

The supported release artifact is `Potreby-<version>-Linux-x86_64.tar.gz`. It has a root-relative `bin/` and `share/` layout so the existing installer can verify and install it without unpacking a version-wrapper directory. The official CI release package contains only the executable, this README and the project license; user-supplied MP3 tracks are excluded from published releases until their redistribution rights are individually cleared. Local installs from a checkout include the six selected game themes by default.

## Install a published release

On Linux x86_64, run the user-space release installer from the repository root:

```sh
python tools/install_potreby.py
```

The installer selects the newest stable release that contains both the Linux x86_64 TGZ and `SHA256SUMS`, verifies the archive digest, checks the exact minimal package layout, and activates the version under `~/.local/opt/potreby/`. It creates `~/.local/bin/potreby` when that launcher path is available. User data remains outside the versioned application directory.

To include a preview release, use `python tools/install_potreby.py --include-prereleases`. To select an exact published tag, use `python tools/install_potreby.py --release v0.4.0`. The installer does not compile source code; when no compatible release asset has been published, it stops with a clear message and points to the Releases page.

A release build runs the native build and CTest suite, validates the project data/assets and the eight-repository calibration manifest, smoke-tests the X11 window under Xvfb, builds the TGZ, checks the packaged CLI, compares package documentation with the source checkout, verifies ELF64 little-endian x86_64 identity and byte-for-byte binary parity, then writes `RELEASE-MANIFEST.json` and `SHA256SUMS`.

```sh
python tools/release_quality.py version
cmake --build build --target package
```

Tagged publication is gated on the exact source version (`v<version>`) and a second verification of the downloaded release assets before attaching them to GitHub Release.

## Project boundaries and maturity

- **Native product:** C++20/X11, Linux x86_64 release target, 60 Hz combat simulation contract.
- **Reaper:** canonical source-contract and reference-test plane; it does not replace the active C++ host without parity evidence.
- **DAK:** OS and desktop ownership stays in DAK. A Potreby adapter contract is not DAK desktop certification.
- **Pytyliki, OPlague, Kaskad, SAM and Kungen:** provide reviewed engineering, validation, evidence and documentation patterns, not runtime dependencies for the game.
- **VentuSample:** retains ownership of audio production and DSP. Potreby now includes a lightweight FFplay-backed game music player, but no audio-production subsystem.
- **Art and media:** archival/candidate assets are not automatically shipped. Asset presence is not proof of redistribution rights or animation completeness.
- **Online PvP, rollback, Windows/macOS builds and DAK-native launch:** not claimed by the current Linux/X11 release contract.

See `docs/REPOSITORY_PROFILE.md`, `docs/REPO_MAP.md`, `docs/RELEASE_ENGINEERING_V1.md` and `docs/ECOSYSTEM_CALIBRATION_V1.md` for architecture, evidence boundaries and the pinned peer-repository audit.

The historical `Potreby/` 0.1.0 core remains a separate CMake project. CI builds and tests it independently; it is not linked into the active 0.4.0 game or included in the root CPack package. Root-level `include/`, `src/` and `tests/` are preserved research material and are not part of the default root build graph.

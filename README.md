# Potreby

## Repository map

> One-screen navigation by functional area. Paths are unchanged; this map groups the existing tree.

- **Active C++ core:** [src/](src/) · [include/](include/) · [tests/](tests/) · [tools/](tools/) · [CMakeLists.txt](CMakeLists.txt)
- **Versioned source packages:** [02-Current-Source/](02-Current-Source/) · [Potreby/](Potreby/) · [Potreby_Reaper_Fighting/](Potreby_Reaper_Fighting/)
- **DAK integration:** [03-DAK-Integration/](03-DAK-Integration/) · [contracts/](contracts/) · [DAK_INTEGRATION.md](DAK_INTEGRATION.md)
- **Game canon and specs:** [01-Product-Canon/](01-Product-Canon/) · [04-GDD-and-Roadmaps/](04-GDD-and-Roadmaps/) · [Project-Canon/](Project-Canon/) · [docs/](docs/) · [Manifests/](Manifests/)
- **Art and game resources:** [Art/](Art/) · [artwork/](artwork/) · [assets/](assets/) · [atlases/](atlases/) · [characters/](characters/) · [references/](references/) · [screenshots/](screenshots/) · [source-sheets/](source-sheets/)
- **History and research:** [Project-Source-Snapshots/](Project-Source-Snapshots/) · [05-Chat-Extracts/](05-Chat-Extracts/) · [09-Research-and-Provenance/](09-Research-and-Provenance/) · [2026-12-22-23/](2026-12-22-23/)
- **Builds and archives:** [08-Build-Artifacts/](08-Build-Artifacts/) · [release/](release/) · [source/](source/) · [Potreby_Complete_Fighting_Library_v1/](Potreby_Complete_Fighting_Library_v1/)
- **Root:** [README.md](README.md) · [README_RU.md](README_RU.md) · [SHA256SUMS.txt](SHA256SUMS.txt) · [LICENSE](LICENSE)
Potreby is a fighting-game project for Duck. The repository preserves the project's artwork, source snapshots and user-supplied audio indexes while also containing a portable C++20 deterministic combat/runtime foundation.

## Runtime status

The active CMake target is a headless combat core, not yet a full windowed game. It includes a 60 Hz integer fixed-step model, Q24.8 world coordinates, normalized input, a versioned PCG32 generator, frame-based combat states, hitbox/hurtbox and pushbox resolution, hit-stop, versioned `.rply` replay I/O, state hashing, a replay diff utility, a pixel canvas/HUD interface, optional optical presentation pass, and integer PCM16 mixing.

The CPU-side pixel canvas is not a GPU renderer. The PCM mixer consumes decoded samples and is not a WAV decoder or audio-device backend. Native Duck window, graphics, controller and audio adapters remain separate work. The optical pass is off by default.

## Build and test

Requirements: CMake 3.20+, a C++20 compiler, and Python 3 for the optional resource-manifest test.

### Windows (Visual Studio)

```powershell
cmake -S . -B build -A x64 -DPOTREBY_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

### Linux

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DPOTREBY_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Run the headless demo with `build/potreby_demo` (Windows: `build/Release/potreby_demo.exe`). Run `potreby_replay_smoke` to verify record/playback determinism. Compare two replay files with:

```sh
potreby_replay_diff first.rply second.rply
```

Run resource checks manually:

```sh
python tools/validate_assets.py \\
  --sprite-manifest Manifests/sprite-atlas-manifest.v1.json \\
  --audio-manifest Manifests/audio-source-library.v1.json \\
  --layer-manifest Manifests/presentation-layers.v1.json \\
  --moveset Manifests/default-moveset.v1.json \\
  --asset-root .
```

Missing archival art/audio payloads are reported as unavailable rather than silently treated as runtime-approved. Use `--strict-files` for a package that must carry every manifest-referenced file.

## Architecture and data contracts

- [Architecture](docs/ARCHITECTURE.md)
- [Implementation roadmap](docs/ROADMAP.md)
- [Controls and input contract](docs/CONTROLS.md)
- [Game design boundary](docs/GAME_DESIGN.md)
- [Release checklist](docs/RELEASE_CHECKLIST.md)
- [Moveset schema](Manifests/moveset.schema.v1.json)
- [Default moveset](Manifests/default-moveset.v1.json)
- [Presentation layers](Manifests/presentation-layers.v1.json)

## Preserved project materials

The `Art/`, `Manifests/`, `Project-Canon/`, `Project-Source-Snapshots/`, and archive folders preserve design and historical source data. The archive includes source sheets, processed transparent atlases, legacy packs, historical snapshots, and an index of nine original WAV records plus nine unique MP3 references. The audio-source index records provenance and technical metadata; it does not grant redistribution rights or designate tracks as approved runtime assets. Original materials are not overwritten by generated output.

## Honest showcase policy

The current build does not yet produce real in-game rendered frames. No mock screen or concept art is labeled as gameplay. The release showcase will contain a banner and exactly three genuine gameplay preview frames only after the runnable presentation layer can capture them.

## Contributing

See [docs/CONTRIBUTING.md](docs/CONTRIBUTING.md). Every combat-rule change needs a regression test. Platform code must remain outside the deterministic core.

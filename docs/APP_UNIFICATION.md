# Potreby — single-application source boundary

## Canonical application

The repository builds one native application target: `potreby`. The root `CMakeLists.txt` delegates the runtime build to `02-Current-Source/v0.4.0`. That versioned directory is the sole active product source.

Its modules have clear internal ownership:

- `source/` — native C++20 game loop, deterministic combat, motion, animation, presentation and soundtrack playback.
- `data/` and `assets/` — versioned fighter/arena data, sprite resources and asset manifests.
- `reaper/` — Reaper source contracts and conformance tests for the same game domain; not another game executable.
- `tests/` and `tools/` — validation, asset assembly and regression coverage.
- `cmake/` — native build helpers for the same application.

These files are integrated by the existing CMake target; they should remain modular source files rather than be concatenated into one translation unit.

## Preserved, non-runtime material

The historical `Potreby/` tree, `projects/potreby/` snapshots, old fighting prototypes, ZIP packs, concept art, research and provenance files remain preserved. They are not folded into the active v0.4.0 runtime. The isolated historical C++0.1.0 target remains a compatibility/conformance boundary as required by `AGENTS.md`.

Do not delete these files simply to reduce the repository tree. Promote an archived asset or source only through a reviewed, versioned migration that preserves its identity, license, checksum and source provenance.

## Build and verify

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
python tools/validate_assets.py --sprite-manifest Manifests/sprite-atlas-manifest.v1.json --audio-manifest Manifests/audio-source-library.v1.json --layer-manifest Manifests/presentation-layers.v1.json --moveset Manifests/default-moveset.v1.json --asset-root .
python tools/validate_ecosystem_calibration.py
python tools/repository_audit.py --check --json-out build/repository-audit.json
```

A build or test result must be reported only for the exact commit and environment that actually ran it.

# Repository engineering instructions — Potreby

## Product identity and source boundaries

Potreby is a native C++20 fighting-game project with Win32/GDI+ and Linux/X11 hosts. The active product is **02-Current-Source/v0.4.0**. The historical C++0.1.0 project under **Potreby/** is an isolated compatibility and conformance target; do not merge its source files, generated data or build outputs into v0.4.0.

Preserve the public game contracts: the 29-fighter roster, the eight-cell combat planner, the deterministic 60 Hz simulation target, versioned fighter/arena data, sprite manifests, atlas slot mapping and release-package identity. Do not claim every motion clip is authored or every animation route is fully populated unless asset validation proves it.

## Native code rules

- Keep the shared game engine C++20 and platform-neutral. The repository-root CMake project selects the native Win32/GDI+ host on Windows and X11 host on Linux. Keep platform APIs inside each host adapter and reuse the same combat, fighter-motion, roster and arena modules.
- Keep game rules and simulation deterministic; wall-clock time is for presentation scheduling only.
- Treat asset loading as fallible. A missing optional atlas frame must use the documented portrait/vector fallback rather than leave stale or undefined rendering.
- Keep file-system operations error-code aware and use explicit, unambiguous helper names. Avoid helper names that collide with std::filesystem through argument-dependent lookup.
- Keep soundtrack playback as a game presentation feature. Do not introduce a general-purpose DAW, audio-engine or plugin subsystem into this repository.
- Keep package validation and release-manifest identity checks intact. Never weaken checks to make a release green.

## Required validation

From the repository root, run:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
python tools/validate_assets.py --sprite-manifest Manifests/sprite-atlas-manifest.v1.json --audio-manifest Manifests/audio-source-library.v1.json --layer-manifest Manifests/presentation-layers.v1.json --moveset Manifests/default-moveset.v1.json --asset-root .
python tools/validate_ecosystem_calibration.py
python tools/repository_audit.py --check --json-out build/repository-audit.json
~~~

For release work, also build the CMake package and run tools/release_quality.py verify-package plus tools/verify_release.py against the exact archive and executable produced from the same source SHA.

The Windows workflow must build the native x64 target, run CTest and the executable self-test, validate project data, and package the executable with its atlases. Never report its result as green unless the matching run is green.

The CI matrix also builds the historical C++0.1.0 tree separately and runs AddressSanitizer/UndefinedBehaviorSanitizer. Do not report those checks as passed unless the matching workflow run is green.

## Documentation and evidence

Keep README claims aligned with the code and CI. Distinguish implemented behavior, optional assets, historical prototypes, missing animation coverage and platform-specific constraints. Update the relevant manifest, schema, tests and docs together whenever a serialized or public contract changes.

Use small, focused changes with regression coverage. Preserve attribution and asset licenses. Never claim a build, benchmark, QEMU run, package verification or sanitizer result that has not actually completed.


## Native Windows host

- Build from the repository root with `cmake -S . -B build/windows -A x64 -DBUILD_TESTING=ON`; do not add a second Windows-only CMake entry point.
- Win32/GDI+ presentation lives in `02-Current-Source/v0.4.0/source/windows_main.cpp`; do not move platform APIs into the shared combat modules.
- The Windows host compiles the same `procedural_combat.cpp` and `fighter_motion.cpp` as Linux, plus `match_series.cpp` for Best-of-3 lifecycle management.
- Its generated roster table combines the 14 original gameplay records with the 15 approved expansion records. Keep portrait/pose atlas indices derived from versioned source data; do not hand-maintain a second roster.
- Both fighter atlases are copied beside the Windows executable and included in the portable package. Missing image files must fall back safely to the existing procedural presentation.
- Validate with the `Windows native build` GitHub Actions workflow and `02-Current-Source/v0.4.0/docs/windows-build.md`. Do not claim an executable or package is verified until MSVC CI succeeds.


## Mandatory maximalist visual direction

For every user-facing visual change—application UI, desktop shell, web surface, illustrations, character art, diagrams, documentation visuals, screenshots and visual assets—follow [Maximalist Art Direction Standard](design-system/MAXIMALIST_ART_DIRECTION_V1.md). Maximalism is normative and overrides conflicting minimalist, flat-placeholder or schematic visual directions.

Do not substitute primitive vectors, stick figures, line-only silhouettes, flat planes or empty abstractions for complete human forms, spatial scenes, real materials and subject-specific imagery. Do not ship skeletal placeholder visuals as finished product work. Vector and SVG remain valid implementation formats when they deliver detailed, meaningful art or precise technical graphics; they must not be used to reduce expressive subjects to primitive geometry.

Preserve the product's identity, task hierarchy, engineering boundaries and native platform conventions. Maximalism means purposeful richness, not random clutter. Keep text readable, status truthful, controls functional, accessibility intact, motion respectful of user preferences, and performance/resource budgets bounded. Preserve APIs, ABIs, serialized formats, deterministic behavior, security boundaries and test contracts. A policy or documentation update alone does not count as a runtime visual migration; update source assets, generated adapters, regression checks and visual evidence together.

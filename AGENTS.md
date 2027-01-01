# Repository engineering instructions — Potreby
> **Shared engineering baseline:** Read [SYSTEM_CONTEXT.prompt](SYSTEM_CONTEXT.prompt) and [IVAN_VHS_STYLE_MANIFESTO.md](IVAN_VHS_STYLE_MANIFESTO.md) alongside this file. This file contains repository-specific rules; the shared context supplies the portfolio-wide workflow and ownership contracts. Preserve this repository's product role, local safety boundaries and authoritative APIs. Where a shared preference conflicts with a local safety, architecture, licensing or compatibility contract, the local contract takes precedence.


## Product identity and source boundaries

Potreby is a native C++20 fighting-game project with Win32/GDI+ and Linux/X11 hosts. The active product is **02-Current-Source/v0.4.0**. The historical C++0.1.0 project under **Potreby/** is an isolated compatibility and conformance target; do not merge its source files, generated data or build outputs into v0.4.0.

Preserve the public game contracts: the 29-fighter roster, the eight-cell combat planner, the deterministic 60 Hz simulation target, versioned fighter/arena data, sprite manifests, atlas slot mapping and release-package identity. Do not claim every motion clip is authored or every animation route is fully populated unless asset validation proves it.

## Native code rules

- Keep the shared game engine C++20 and platform-neutral. The repository-root CMake project selects the native Win32/GDI+ host on Windows and X11 host on Linux. Keep platform APIs inside each host adapter and reuse the same combat, fighter-motion, roster and arena modules.
- Keep game rules and simulation deterministic; wall-clock time is for presentation scheduling only.
- Treat asset loading as fallible. A missing optional atlas frame must use the documented portrait/vector fallback rather than leave stale or undefined rendering.
- Keep file-system operations error-code aware and use explicit, unambiguous helper names. Avoid helper names that collide with std::filesystem through argument-dependent lookup.
- Do not add audio playback, DSP, audio-production or general audio-engine modules to Potreby. Historical audio manifests may be retained only as provenance/audit inputs; they are not shipped runtime dependencies.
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

## Continuity doctrine and implementation evidence (mandatory)

Use [Continuity Doctrine v1](docs/CONTINUITY_DOCTRINE_V1.md) as the cross-cutting engineering baseline and maintain [Continuity Evidence Ledger](docs/CONTINUITY_EVIDENCE_LEDGER_V1.json) as the repository-local control inventory.

For each C001-C100 control:
- map the requirement to the actual domain-owned source, contract, configuration or executable guard;
- identify positive, negative, boundary and failure-path tests that exercise that behavior;
- record the exact repository-native command and CI workflow;
- record the verified revision and the remaining work before changing its maturity status.

A path in candidate_evidence is only a navigation hint, not proof. Keep controls planned or blocked until an implementation and its executable verification are reviewed. A partial or implemented status requires an assigned verification command and reviewed evidence references. A green ledger audit proves only ledger structure and safe references; it does not certify product completeness.

Use only this repository's existing languages, runtimes, compilers and build system. Do not add a language or parallel subsystem for portfolio uniformity. Preserve local ownership, API/ABI, data formats, safety boundaries and source-of-truth rules.

Run:
`python -m py_compile tools/validate_continuity_doctrine.py tests/test_continuity_doctrine.py`
`python -m unittest discover -s tests -p "test_continuity_doctrine.py" -v`
`python tools/validate_continuity_doctrine.py`

 
## Repository completeness profile

Keep [repository-completeness.v1.json](repository-completeness.v1.json) and [the completeness guide](docs/REPOSITORY_ENGINEERING_COMPLETENESS_V1.md) aligned with the real source tree and deployed workflows. The structural verifier is `tools/verify_repository_completeness.py`; run `python tools/verify_repository_completeness.py` after changing paths, documentation links or workflow contracts. Update the profile and its tests in the same change. A passing structural audit is not product-completion evidence.


## Reaper-mandated execution authority v1 (mandatory)

- Reaper is the only admission, policy and dispatch authority for executable foreign-language layers in this repository. Do not directly launch a foreign interpreter, shell, language CLI, plugin or child program outside a verified Reaper dispatch path.
- Foreign-language execution is default-deny. Enable an adapter only after a Reaper dispatcher, bounded frontend, semantic bridge, typed-IR verifier, backend, source maps, differential conformance, explicit capability, operator approval and resource limits are all present and tested.
- The universal foreign dispatcher is not qualified. Keep foreign execution blocked; never use a raw interpreter or shell as a fallback. A catalogue entry, .rpr wrapper or parser check is not execution evidence.
- Reaper owns application/domain policy and orchestration. Preserve this repository's declared native boundary (C++20 combat/rendering and performance-sensitive simulation; C11 platform and asset primitives); native code is allowed only behind a versioned ABI, reviewed adapter and Reaper admission. Do not rewrite qualified native mechanisms merely for language uniformity.
- Preserve JSON/YAML/Markdown/HTML/CSS/SQL/Dockerfile and other interchange artifacts as data or target descriptors. Reaper owns applicable validation, query contracts, generation and orchestration, not destructive extension renaming.
- Keep legacy sources until positive, negative, malformed-input, boundary and differential parity evidence passes. See [Reaper-mandated execution authority](docs/REAPER_MANDATORY_EXECUTION_V1.md) and its executable policy/tests.

# Potreby

<p align="center"><strong>NATIVE C++20 / LINUX X11 / FIGHTING GAME</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027 · NATIVE FIGHTING GAME</sub></p>

## 1. 🜏 ONTOLOGICAL CONTRACT

Potreby is a native tactical fighting-game prototype whose roster, combat data, sprite assets, and animation contracts are treated as versioned production records rather than decorative content.

## 2. ⚔️ SOVEREIGNTY DECLARATION

The active target is Linux x86_64 with C++20 and X11. The repository root builds one native `potreby` application from `02-Current-Source/v0.4.0`; its combat, animation, asset and presentation modules are parts of that application, not separately shipped products. Build and gameplay depend on the local compiler, X11 environment, and packaged assets. No cloud service is required for the native game path; this does not imply cross-platform or hardware independence.

## 3. 🩸 BLOOD PACT SPEC

- Keep stable fighter IDs across roster, combat data, and asset manifests.
- Validate every referenced sprite and resource path.
- Treat 60 Hz as the simulation timing contract, not a universal display-FPS guarantee.
- Distinguish authored animation from placeholder/fallback art.
- Preserve asset licensing and creator attribution.

## 4. 🔮 STAGE Ω ROADMAP

Current: 29 named fighters, native archive/library, combat data and sprite manifests. The 15-cell pose atlas corresponds to the 15 added fighters; the original 14 use portrait-atlas and vector fallbacks. Next: complete animation coverage, combat validation and packaged-content checks. Ω: a coherent deterministic combat runtime with verified motion and asset provenance per fighter.

## 5. ⚙️ BOOTSTRAP CHAIN

The active product source is `02-Current-Source/v0.4.0`. It compiles into one native application executable, `build/bin/potreby`; combat, motion, sprite-atlas and soundtrack code are linked as internal application modules, not separate products. The repository's historical prototypes and integration folders remain isolated compatibility, data and evidence sources.

Use the root launcher as the single configure/build/run entry point:

~~~sh
bash run-potreby.sh
~~~

For explicit engineering verification, configure the same application source and run its test suite:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
~~~

## 6. 🛡️ THREAT MODEL MATRIX

| Threat surface | Control / response | Limit |
|---|---|---|
| Asset/path injection or traversal | Validate manifest paths, resource IDs, and packaged layout. | Validator coverage applies to the checked schema and paths. |
| Roster / asset drift | Keep fighter IDs and manifests synchronized; validate referenced files. | Roster entry alone does not prove finished animation. |
| Simulation timing overclaim | Test deterministic update logic against the 60 Hz contract. | Display refresh and actual FPS remain host-dependent. |
| Third-party art rights | Preserve source provenance, license and attribution. | A file present in the repo is not proof of redistribution rights. |

## 7. 📐 CONFORMANCE VECTORS

Run the active-source CMake build, CTest, and `tools/validate_data.py`. Review actual in-game asset resolution. No blanket animation-completeness or gameplay-balance pass rate is claimed.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
~~~

These commands define the verification route; they are not a universal pass-rate promise. Check CI for the exact commit.

## 8. 🗣️ ERROR DIALECT

Preserve fighter identifier, asset path, validation rule and native diagnostic output. Do not convert asset-missing, schema-invalid, load-failed and runtime combat states into one generic error.

Preserve fighter ID, source asset path, validation rule, and native diagnostic output. Do not invent a numeric combat-error registry.

## 9. 🧬 ABI / TYPE ALGEBRA

The current source distinguishes fighter identity, combat data, sprite/pose manifests, motion-clip contracts and fallback art. The 60 Hz value is a simulation contract, not an ABI guarantee for display timing or hardware.

## 10. ⏳ TEMPORAL ANCHOR

- Anchor date: **2026-12-28**
- Baseline commit: `b1ac57e97c40bd3679cf7871015afa784223fcaf18985512049b273a85f89485`
- Git tree object: `a1f631d6925b70f221bbefada0bf108c2425b2df7bc5f41e4e7ac4a9cfdb49ac`

Commit and Git tree IDs identify the exact baseline snapshot; they are native Git object IDs, not a fabricated SHA-3 digest.

## 11. 🎭 AESTHETIC ARCHETYPE

Dark Architect / Arena Terminal: black stage, sharp white typography, restrained signal-red accents, high-contrast fighter silhouettes and a grid-based archive. Art direction must not hide missing motion coverage.

## 12. 🔄 ECOSYSTEM SYMBIOSIS

Potreby can consume reviewed assets from the wider media workflow, but it remains a native game target. DIND production plans and Reaper asset audits do not replace game-runtime validation.

## 13. 🪦 ANTI-PATTERNS GRAVEYARD

No placeholder promoted to finished animation. No 60 Hz promise for every display. No unsupported porting claim outside Linux/X11. No bundled art without rights. No roster count presented as a quality score.

## 14. 📜 LICENSE AS COVENANT

Apache License 2.0. Preserve LICENSE, NOTICE and creator attribution. Character art, fonts, music, sound and other third-party assets may carry separate licenses; verify rights before redistribution.

## 15. ✍️ AUTHORIAL SIGNATURE

Repository owner / maintainer handle: `Ivan-VHS`. No personal GPG fingerprint is asserted; verify signed commits through GitHub metadata.

**Maintainer seal:** Ivan-VHS · Potreby · Sovereign Edition 2027

---

<p align="center"><sub>Frame by frame. Asset by asset. No placeholder promoted to finished work.</sub></p>

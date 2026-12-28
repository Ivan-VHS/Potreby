# Repository change-plan implementation — wave 1

**Date:** 2026-12-28  
**Branch:** `maintenance/plan-wave-1-20261228`  
**Scope:** Deterministic 60 Hz combat, roster identity and asset validation.

## Ownership boundaries

Potreby owns the native fighting-game runtime, authoritative combat simulation, fighter roster, motion selection and game assets. DIND may import approved roster/asset metadata as an immutable reference; it must not become a game-runtime dependency or own combat simulation.

## Wave 1 acceptance

- [ ] Keep combat progression on a fixed 60 Hz simulation tick independent of render frame rate.
- [ ] Verify deterministic replay for fixed input sequences and stable input ordering.
- [ ] Preserve the 29 named fighter IDs and the reserved slot without presenting it as a completed fighter.
- [ ] Validate every roster-to-portrait/motion/clip reference and explicitly model missing-content fallbacks.
- [ ] Keep runtime-generated vector/skeletal pose tracks distinct from authored raster sprite sheets.
- [ ] Test viewport/HUD resize, input focus and resource lifecycle in the native renderer.
- [ ] Export a read-only metadata snapshot for DIND with schema version and digest.

## Existing verification entry points

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
```

The release workflow also validates assets, calibration and package identity. Historical prototype trees are not interchangeable with the active product source.

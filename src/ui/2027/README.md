# Potreby Native Tactical UI

**Status:** The standalone browser preview has been retired. The active game
interface is part of the native C++20 application; this directory remains a
source-controlled home for Reaper-native UI contracts and documentation.

## Native application surfaces

- Linux x86_64: native X11 host in
  `02-Current-Source/v0.4.0/source/main.cpp`.
- Windows 10/11 x64: native Win32/GDI+ host in
  `02-Current-Source/v0.4.0/source/windows_main.cpp`.
- Shared game rules: `ProceduralCombat` in
  `02-Current-Source/v0.4.0/source/procedural_combat.cpp`.

The round-planning contract is unchanged: each fighter commits exactly eight
cells, each selected from Hand, Foot or Guard. The plans are then resolved by
the procedural simulation at a fixed 60 Hz tick. No web preview is authoritative
for game rules or combat results.

## UI engineering rules

- Build controls and views into the native host; do not introduce HTML, CSS,
  JavaScript, WebView or a browser runtime.
- Keep combat rules in the shared procedural core, not in presentation code.
- Preserve keyboard and controller mappings through native input adapters.
- Keep accessibility, focus order, layout scaling and render timing covered by
  native tests and the platform build matrix.
- Visual concepts are not feature-complete until connected to the native
  application model and validated in the real host.

## Build and verification

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
```

See the root README and the active v0.4.0 controls guide for platform-specific
requirements and game controls.

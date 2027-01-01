# Potreby — Product Completion Profile (2027)


> **Portfolio baseline:** [Free Toolchain and Product Quality Standard — 2027](https://github.com/Ivan-VHS/Reaper/blob/docs/free-toolchain-standard-2027/docs/FREE_TOOLCHAIN_AND_PRODUCT_QUALITY_2027.md). The shared contract owns default free toolchains, release evidence and common security gates; this profile defines the product-specific implementation.
**Product boundary:** Native C++20 tactical fighting game. Preserve the 29 selectable fighter roster, the reserved non-selectable slot, ordered eight-cell action commitments and deterministic 60 Hz round resolution. Do not silently merge historical source snapshots with the active product source.

## Primary toolchain
- Core: C++20; Clang/LLVM 23.1.8 and GCC on Linux; MSVC/clang-cl for Windows.
- Build: CMake 4.5.2 + Ninja + CTest with separate Linux/X11 and Windows/Win32 presets.
- QA: clang-format, clang-tidy, Cppcheck, ASan/UBSan and fuzzing for resource/manifest parsers.
- Visual/performance diagnostics: RenderDoc and Tracy as optional developer tools; never make them runtime dependencies.
- Keep audio engines and audio-device modules out of this repository; VentuSample is the dedicated audio product.

## Release gates
1. Build and launch the active game target on supported Linux and Windows hosts.
2. Assert the exact roster contract and ensure the reserved slot cannot be selected.
3. Run deterministic simulation fixtures across repeated runs; compare stable state hashes and round outputs.
4. Validate the eight-cell plan contract, legal action encoding, deterministic tie-breaking and 60 Hz tick boundaries.
5. Test asset manifests, texture/animation bounds, missing resources and corrupt/oversized content.
6. Capture reproducible visual regression scenes for roster select, arena, combat effects, HUD and end-of-round presentation.
7. Package an installable build and test startup, input, display scaling, save/config paths and clean shutdown.

## Acceptance evidence
Store the source revision, compiler, OS, deterministic test vectors, visual baselines, build log and artifact digest. A roster entry or portrait does not imply a complete animation set; track frame and move coverage explicitly.

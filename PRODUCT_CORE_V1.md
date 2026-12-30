# Potreby — Eight-Cell Commit-Then-Resolve Fighting Game

**Signature feature:** both sides commit to exactly eight ordered actions—Hand, Foot or Guard—then the native simulation resolves the complete round deterministically at 60 Hz.

## The recognizable gameplay loop

**Choose fighter and arena → fill eight cells → lock plans → watch the round resolve → inspect the result.**

The mechanic is simultaneous and strategic rather than a conventional real-time button-combo fighter. Every side uses the same three-action vocabulary and eight-cell plan contract.

## The product's defining core

- **Plan:** eight ordered cells per side, each Hand / Foot / Guard.
- **Simulation:** the authoritative C++20 procedural-combat engine; 60 Hz and 15 phases per cell.
- **Content:** versioned fighters, arenas and resource manifests.
- **Presentation:** Linux/Win32 host adapters, fighter motion, animation and sprite atlases.
- **Inspection:** read-only combat snapshots for Training and replay diagnostics.

## Canonical implementation authority

- [Root architecture](ARCHITECTURE.md) — code ownership, state flow and platform boundaries.
- [Controls and eight-cell plan](02-Current-Source/v0.4.0/docs/controls.md).
- [Procedural Combat Debug Snapshot v1](02-Current-Source/v0.4.0/docs/PROCEDURAL_COMBAT_DEBUG_SNAPSHOT_V1.md).
- [Repository documentation index](docs/README.md).

This is the product-facing identity card. The C++ simulation, test fixtures and versioned content contracts remain authoritative.

## Verification

`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON`, `cmake --build build --parallel`, `ctest --test-dir build --output-on-failure --no-tests=error`, and `python3 tools/validate_data.py`.

The README's supported release scope remains Linux x86_64/X11. A Windows CMake target exists, but is not represented as a verified released platform. Roster size does not imply full animation coverage; online PvP and rollback networking are not claimed.

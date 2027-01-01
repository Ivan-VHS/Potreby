# Changelog

## 2026-12-30 — Native Windows host and unified 0.5.0 build

- Integrated the Win32/GDI+ Windows desktop host into the active C++20 source tree.
- Unified Windows and Linux builds under the repository-root CMake project; removed the duplicate standalone Windows build entry point.
- Reused the shared procedural combat engine, fighter-motion rig and Best-of-3 match lifecycle.
- Connected the original 14-fighter portrait atlas and 15-fighter expansion pose atlas to Windows selection and match HUD; atlas indices are generated from versioned roster data.
- Centered the five-fighter final selection row and retained equal spacing for the arena grid, eight round cells and three action choices.
- Added native Windows package checks for the x86-64 PE executable, required artwork, documentation and license.
- Updated all four root README translations, project metadata, developer guidance and Windows build instructions.
- Windows MSVC CI, combat/match tests, executable smoke checks and portable ZIP verification are required before merge.

## 2026-12-25 — Audit / unification workstream

- Established `audit/unification` from the current protected `main` branch.
- Selected `02-Current-Source/v0.4.0` as the sole active native product build entry point, consistent with the root CMake project.
- Integrated the deterministic procedural combat module: eight locked cells, Hand / Foot / Guard, fifteen procedures per cell, seeded 60 Hz simulation, hitbox/hurtbox contacts, guard, knockback, pushboxes and neighboring-cell combo modifiers.
- Added headless acceptance coverage for simulation timing, collision, guard, combo routes, deterministic seeds, bounded elapsed time and 100 seeded rounds.
- Bounded host and simulation catch-up to 250 ms per update and rejected negative / non-finite elapsed time.
- Aligned the root README, active README, bootstrap instructions, controls and architecture documentation with the live procedural runtime.
- Implemented short hit-stop on confirmed hit, block and counter contacts; fighter frames freeze while the deterministic round clock continues.
- Added validation for fighter names/stats and arena bounds, with regression tests for invalid stats and action enums.
- Preserved historical prototypes and provenance material; no archival files were deleted.
- **Not merged to `main`**. Compilation, CTest, data validation and release packaging must pass in the audit PR before merge.

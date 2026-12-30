# Windows host integration record — 2026-12-30

## Delivered source surface

- windows/main_win32.cpp: native Win32 window, GDI back-buffer renderer,
  fighter selection, planner, match loop, pause, fullscreen and responsive
  16:9 presentation.
- windows/match_series.hpp: reusable deterministic best-of-three rules.
- windows/CMakeLists.txt: standalone target with no X11 or libpng dependency.
- windows/build-windows.ps1: reproducible local build, test and install.
- windows/tests/match_series_tests.cpp: match progression and draw tests.
- .github/workflows/windows-native.yml: Windows Server 2022 / VS2022 build,
  CTest and portable ZIP artifact.

## Runtime contract

The host uses the canonical v0.4.0 combat resolver and motion sampler. The
planner requires all eight cells and limits each to Hand, Foot or Guard.
Resolution is automatic and deterministic at 60 Hz. The best-of-three series
ends when a player wins two rounds or after the third completed round.

The Windows presentation uses native GDI vector/skeletal characters and
procedural arena backdrops. It does not imply that all production raster sprite
sheets or online multiplayer have been delivered.

## Verification status

Source and build workflow are committed for CI verification. A successful
Windows executable/package is only considered verified after the
Windows Native Arcade workflow is green and the published artifact contains
Potreby.exe. Do not mark a local or GitHub Actions build as passed before
the relevant command/workflow reports success.

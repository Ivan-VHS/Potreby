# Native host convergence and SDL3 qualification

## Current host baseline

Potreby currently ships two separately implemented native presentation hosts:

- Linux: X11 window/event loop and the X11 sprite-atlas renderer in source/main.cpp.
- Windows: Win32 window/message loop and GDI+ rendering in source/windows_main.cpp.

Both host paths call the same platform-neutral C++20 combat/session code, but their UI composition, input translation and presentation code are not yet one shared implementation. This is a known source of drift; do not describe the two host files as a unified renderer.

## Candidate boundary

The target platform contract is:

1. Window lifecycle and display metrics.
2. Event delivery and input-device identity.
3. Keyboard, pointer and gamepad state.
4. A stable game-command layer independent of native key codes.
5. Presentation surface and image upload.
6. Diagnostics and platform capability reporting.

Combat, eight-cell planning, replay semantics, fighter data and animation clip selection remain outside this platform boundary.

## SDL3 probe

Build the optional host/input probe without replacing either shipping host:

~~~sh
cmake -S . -B build/sdl3-probe \
  -DBUILD_TESTING=ON \
  -DPOTREBY_BUILD_SDL3_HOST_PROBE=ON
cmake --build build/sdl3-probe --target potreby-sdl3-host-probe --parallel
~~~

The probe checks SDL3's native video window and gamepad subsystem initialization plus its event queue. It is intentionally not linked into the shipped Potreby executable.

SDL3 is promoted from candidate to host only after:
- parity tests for all menus, planner, local two-player, training and replay;
- keyboard, mouse, hot-plug, disconnect and gamepad mapping coverage;
- pixel/atlas orientation and high-DPI checks;
- fixed-step timing and deterministic replay parity;
- verified Windows and Linux package builds.

## Migration rule

Do not add SDL3 while retaining two competing active event systems in one executable. First introduce the shared game-command/input contract, port each host behind it, compare parity, then select one platform backend per build. The current Win32/X11 hosts remain the fallback until that gate is met.

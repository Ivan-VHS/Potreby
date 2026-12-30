# Potreby — Product Information

Potreby is a native C++20 tactical fighting game with Windows and Linux
desktop hosts. The shared combat model, fighter motion, roster data and
presentation assets are compiled into the native application.

## Canonical combat model

Before each round, both fighters fill exactly eight planning cells. Every cell
contains one of three actions: **Hand**, **Foot** or **Guard**. Once both plans
are committed, the native procedural simulation resolves the exchange at a
fixed 60 Hz tick. A match follows the documented best-of-three series rules.

This contract is owned by
`02-Current-Source/v0.4.0/source/procedural_combat.cpp` and its C++ tests.
No browser-side prototype is an authoritative implementation.

## Supported desktop hosts

- **Windows 10/11 x64:** native Win32/GDI+ host.
- **Linux x86_64:** native X11 host.

Both platforms use the repository-root CMake project and the shared C++20
combat and motion code.

## Build and launch

Use the native build instructions in the [root README](../README.md) and the
active source controls guide at
`02-Current-Source/v0.4.0/docs/controls.md`.

The former browser product page and demo launcher have been retired. No
separate HTML/JavaScript launcher or WebView dependency is shipped.

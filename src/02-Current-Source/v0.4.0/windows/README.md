# Potreby — Windows Native Edition

Potreby is a deterministic 2D tactical arcade fighter. This directory is a
standalone Windows presentation host over the canonical C++20 combat and
fighter-motion modules in the active v0.4.0 source tree.

## Game loop

Each round has a planning phase. Every player must fill exactly eight cells;
each cell accepts exactly one of three actions:

- **Hand** — hand attack.
- **Foot** — leg attack.
- **Guard** — defense.

When both plans are locked, the game resolves the round automatically using
the shared deterministic 60 Hz combat engine. Each cell receives a seeded
5–15 second window with fifteen procedural phases. The host does not add
real-time movement or attack inputs during resolution.

A match is best-of-three: the first player to win two rounds takes the match.
If the score is tied after three completed rounds, the match is a draw.

## Modes and content

- Arcade: one player versus an adaptive, deterministic CPU plan.
- Local Versus: two players select fighters and commit their own eight-cell plans.
- 29 named fighters, each using its existing individual motion profile and
  vector/skeletal clip library.
- Nine procedural arena backdrops.
- Resizable 16:9 presentation, fixed internal render resolution, fullscreen
  toggle, round score, health bars, event feed, and pause/resume.

## Controls

### Menus and fighter select

| Action | Control |
|---|---|
| Navigate main menu | W / S |
| Confirm | Enter / Space |
| P1 fighter | A / D |
| P2 fighter (Versus) | Left / Right |
| Fullscreen | F11 |
| Back / exit | Esc |

### Round planner

| Action | Player 1 | Player 2 |
|---|---|---|
| Select next / previous cell | E / Q | O / U |
| Select cell 1–8 | 1–8 | Numpad 1–8 |
| Hand | A | J |
| Foot | S | K |
| Guard | D | L |
| Lock the full plan | Enter | Backspace |

Cells are initially empty. All eight cells must be assigned before the plan can
be locked. The cursor moves to the next empty cell after each assignment.

### Fight

| Action | Control |
|---|---|
| Pause / resume | P / Pause, then Enter |
| Fullscreen | F11 |
| Return to title | Esc |

## Build on Windows

Requirements: Windows 10/11 x64, Visual Studio 2022 C++ Desktop workload, and
CMake 3.20 or newer. No X11, libpng, Python, FFmpeg, or external game engine is
required for the Windows host.

From PowerShell:

    Set-ExecutionPolicy -Scope Process Bypass
    .\build-windows.ps1 -Configuration Release

The script configures x64, compiles the application and test executables,
runs four CTest suites (combat, motion, match series and round planning), and installs a portable package at build\package\.

The executable is build\package\Potreby.exe.

To build manually:

    cmake -S . -B build -A x64 -DBUILD_TESTING=ON
    cmake --build build --config Release --parallel
    ctest --test-dir build -C Release --output-on-failure
    cmake --install build --config Release --prefix build\package

## Architecture boundary

The Windows host deliberately reuses the canonical procedural_combat.cpp
and fighter_motion.cpp; it does not fork the game rules. Its renderer is a
Win32/GDI vector arcade presentation so that the Windows build is independent
of the Linux/X11 host. The active source remains under
02-Current-Source/v0.4.0.

The host uses procedural skeletal/vector fighter poses. It does not claim that
all 29 fighters have finished hand-painted animation sprite sheets. The
original asset manifests and art sources remain intact.

The first Windows host release is local-play only. It does not claim online
PvP, rollback networking, or cloud matchmaking.

# Potreby for Windows — 0.5.0

Potreby now has a native Win32 desktop host. It uses the project's existing C++20
combat engine and fighter-motion system instead of replacing the game with a web
page or a separate rules implementation.

## What is included

- Native resizable Windows desktop window using Win32 and GDI+.
- Procedural 2D arcade presentation with per-fighter motion profiles and
  deterministic pose sampling.
- The repository's 29-fighter roster and nine arena definitions, generated
  directly from `data/fighters.v1.json`,
  `assets/fighters/fighter_roster_30.json` and `data/arenas.v1.json`.
- The shared 60 Hz procedural combat engine: eight planned cells per player,
  three actions per cell (Hand, Foot, Guard), 15 tactical phases per cell,
  hitbox/hurtbox contact, block, hitstun, recovery, pushboxes and combo routes.
- Best-of-three series. Every new round returns to planning; the match ends as
  soon as one player has two round wins, or after the third round.
- Arcade / Training against a seeded adaptive CPU plan and local two-player
  Versus on one keyboard.
- Headless combat and match lifecycle tests.

The Windows renderer draws fighters with the existing procedural motion rig.
The repository's reference-pose atlases are not represented as a complete set
of artist-authored frame-by-frame sprite animations; this build does not claim
that they are. The Windows host deliberately keeps the visual fallback
procedural and deterministic.

## Requirements

- Windows 10 or Windows 11, x64.
- Visual Studio 2022 with the **Desktop development with C++** workload.
- CMake 3.20 or newer.
- Python 3.10 or newer.

No X11, Linux compatibility layer, FFmpeg, network service or third-party
runtime DLL is required by the Windows host.

## Build from the repository root

Open **Developer PowerShell for Visual Studio 2022**, then run:

```powershell
cmake -S windows -B build/windows -A x64 -DBUILD_TESTING=ON
cmake --build build/windows --config Release --parallel
ctest --test-dir build/windows -C Release --output-on-failure
```

Launch the game:

```powershell
.\build\windows\Release\Potreby.exe
```

Create the portable ZIP package:

```powershell
cpack --config build/windows/CPackConfig.cmake -C Release -B build/windows
```

The package is named `Potreby-0.5.0-Windows-x86_64.zip`.

## Controls

### Menus

| Action | Input |
|---|---|
| Arcade | `1` or `Enter` |
| Local two-player | `2` |
| Training | `3` |
| Navigate fighters | Arrow keys |
| Navigate arena | Left / Right or `[` / `]` |
| Confirm | `Enter` |
| Return | `Esc` |

The fighter and arena cards can also be selected with the mouse.

### Eight-cell round planner

Every round begins with a fresh plan. Fill all eight cells before the fight
starts. Each cell accepts exactly one action:

| Action | Player 1 | Player 2 |
|---|---|---|
| Hand / punch | `Z` | `N` |
| Foot / kick | `X` | `M` |
| Guard / defence | `C` | `,` |
| Switch active planner | — | `Tab` |
| Undo last action | `Backspace` | `Delete` |

In Versus, each player locks their own eight actions. In Arcade and Training,
the CPU generates its opponent plan from a seeded policy after the human plan
is complete. The CPU plan remains concealed during planning.

The mouse can select a cell and choose one of the three action cards. A full
plan starts the round with `Enter`.

### Combat and series

- `Esc`: pause or resume.
- `Enter`: resume from pause; advance to planning after a round result.
- `R`: rematch after the final result.
- `Enter`: return to the main menu after the final result.

There are no live attack buttons during combat. Fighters execute the eight
locked decisions automatically. Each cell lasts 5–15 seconds and passes through
15 deterministic tactical phases at 60 simulation ticks per second. A series
is best-of-three and can finish in two rounds.

## Command-line checks

```powershell
.\build\windows\Release\Potreby.exe --help
.\build\windows\Release\Potreby.exe --version
.\build\windows\Release\Potreby.exe --self-test
```

The `--self-test` path runs a headless engine/motion smoke check without
opening the graphical window. CTest also runs the shared procedural combat
regression suite and the Best-of-3 lifecycle suite.

## Architecture

```text
windows/
  CMakeLists.txt              Native Windows target and ZIP packaging
02-Current-Source/v0.4.0/
  source/procedural_combat.*  Shared deterministic combat rules
  source/fighter_motion.*    Shared 29-fighter motion profiles and pose rig
  source/match_series.*      Best-of-three round lifecycle
  source/windows_main.cpp    Win32 input, GDI+ renderer and game screens
  data/fighters.v1.json      Authoritative fighter stats and identities
  data/arenas.v1.json        Authoritative arena metadata
  tools/generate_windows_data.py
                              Validated JSON-to-C++ host data generator
```

See the root [AGENTS.md](../AGENTS.md) for repository engineering boundaries
and the main project README for Linux/X11 build instructions.

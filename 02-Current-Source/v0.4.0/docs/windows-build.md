# Native Windows build

The Windows desktop application is a first-class target of the repository-root
CMake project. There is no separate Windows-only source tree or second build
entry point: the Win32/GDI+ host shares the active C++20 combat engine, fighter
motion rig, versioned fighter roster, arena data and regression tests.

## Requirements

- Windows 10 or Windows 11, x64.
- Visual Studio 2022 with the **Desktop development with C++** workload.
- CMake 3.20 or newer.
- Python 3.10 or newer.

The game uses Win32 and GDI+ system APIs. The portable build statically links
the MSVC runtime and does not require a separately installed Visual C++
Redistributable. Python is a build-time requirement for validating and
generating the checked-in source data; it is not needed to launch the packaged
game.

## Configure, build and test

Run from the repository root in **Developer PowerShell for Visual Studio 2022**:

~~~powershell
cmake -S . -B build/windows -A x64 -DBUILD_TESTING=ON
cmake --build build/windows --config Release --parallel
ctest --test-dir build/windows -C Release --output-on-failure
~~~

The executable is:

~~~powershell
.\build\windows\bin\Release\Potreby.exe
~~~

The same root CMake project selects the Linux/X11 host on Linux. Platform
selection happens in `02-Current-Source/v0.4.0/CMakeLists.txt`; gameplay rules
and data are shared instead of copied into a second product.

## Portable package

~~~powershell
cpack --config build/windows/CPackConfig.cmake -C Release -B build/windows
~~~

The output is `build/windows/Potreby-0.5.0-Windows-x86_64.zip`. The archive
contains `Potreby.exe`, its two fighter atlases under `assets/fighters/`,
the English and Russian readmes, and the project license.

## Visual resources and layout

The Windows host loads both checked-in artwork sources:

- `fighters_atlas.png`: the 14 original fighter portraits, indexed from
  `data/fighters.v1.json`.
- `combat_pose_atlas.png`: the 15 expansion poses, assembled and SHA-256
  verified from `assets/fighters/combat_pose_atlas.b64/`.

The generator combines the original 14 gameplay entries with the 15 approved
expansion entries in `fighter_roster_30.json`, preserving each fighter's
portrait/pose index. The 29 fighter cards are arranged in a balanced six-column
grid with the final five centered; the nine arenas use a three-by-three grid.
Both players' eight planning cells and the three action choices share equal
spacing. The in-game combat bodies still use the per-fighter procedural motion
rig; a single reference pose is not misrepresented as a complete sprite
animation sequence.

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

Every round starts with a fresh plan. Each of the eight cells accepts exactly
one action:

| Action | Player 1 | Player 2 |
|---|---|---|
| Hand / punch | `Z` | `N` |
| Foot / kick | `X` | `M` |
| Guard / defence | `C` | `,` |
| Switch active planner | — | `Tab` |
| Undo last action | `Backspace` | `Delete` |

Arcade and Training create a seeded adaptive CPU plan after the human plan is
complete. Local Versus asks both players to lock their own eight actions. The
CPU's plan stays hidden until the round starts.

### Combat and series

- `Esc`: pause or resume.
- `Enter`: resume from pause, or plan the next round after a round result.
- `R`: rematch after the final result.

There are no live attack buttons during combat. The eight locked decisions run
automatically through the shared 60 Hz procedural combat engine. A series is
Best-of-3 and ends immediately when a fighter reaches two round wins.

## CI

The `Windows native build` GitHub Actions workflow configures the repository
root, builds the native application and all platform-neutral test targets,
runs the repository quality gates, performs the executable self-test, assembles
the portable ZIP, and uploads it as a workflow artifact. A package is only
considered verified when that workflow succeeds.

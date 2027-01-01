# Potreby — Windows Edition

Native Windows 10/11 x64 host. Win32 provides the desktop window and GDI+ renders the 2D presentation. The Windows host links the same portable C++20 procedural combat and fighter-motion modules used by Linux; it does not require X11, WSL, a browser, an emulator or a runtime installer.

## Requirements

- Windows 10/11 x64
- Visual Studio 2022 with the C++ Desktop workload (or another C++20 Windows toolchain)
- CMake 3.20+
- Python 3 for sprite-atlas assembly

## Build

Run in a Developer PowerShell from the repository root:

```powershell
cmake -S . -B build-win -A x64 -DBUILD_TESTING=ON
cmake --build build-win --config Release --parallel
ctest --test-dir build-win -C Release --output-on-failure --no-tests=error
.\build-win\bin\potreby.exe
```

The executable is `build-win\bin\potreby.exe`. CMake copies both fighter atlases beside it under `assets\fighters`.

## Match format

Every round begins in the planner. Each player commits exactly eight ordered cells. Each cell contains exactly one action:

- Hand — hand attack
- Foot — leg attack
- Guard — defence

Arcade generates an adaptive CPU plan from the player's choices and fighter matchup. Local Versus lets player two enter a separate eight-cell plan. After both plans are locked, the shared engine resolves the round automatically at 60 fixed ticks per second. Each cell has a seeded 5–15 second duration and fifteen internal procedural phases. Positioning, jumping, attack startup/active/recovery, hitbox contact, guard pressure, guard break, combos, hitstop, knockback and the round result are simulation-driven. No manual movement or direct attack controls exist during combat.

Matches are best-of-three. After each non-final round, both players return to planning and fill a new set of eight choices.

## Controls

**Title:** Enter or 1 = Arcade; 2 = Local Versus.

**Selection:** Left/Right = fighter; A/D = arena; Tab = active player in Versus; Enter = continue.

**Planner:** Left/Right = cell; 1 = Hand; 2 = Foot; 3 = Guard; Delete/Backspace = clear cell; Tab = switch player in Versus; Enter = start when every required cell is filled.

**Combat:** Space/Enter/Escape = pause/resume automatic resolution. Enter continues after a non-final round. R/Enter starts a new match from results; Escape returns to title. Mouse interaction is also supported.

## Saves and self-test

Profile and last-match summary are stored under `%LOCALAPPDATA%\Potreby`. Run the headless deterministic validation with:

```powershell
.\build-win\bin\potreby.exe --self-test
```

## Visual scope

The Win32 host renders arena layers, fighter silhouettes and limbs, deterministic skeletal poses, impact particles and the combat HUD. It loads the existing 14-fighter portrait atlas and 15-slot pose atlas, with a vector fallback when an image is missing. The repository does not claim final hand-painted sprite strips for all 29 fighters; that is a separate art-production task.

The Windows Actions workflow builds and tests an x64 Release and publishes a portable ZIP. The ZIP is unsigned, and no third-party soundtrack files are bundled.

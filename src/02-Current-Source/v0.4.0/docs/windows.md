# Potreby — Windows x64

Potreby includes a native Win32/GDI host for Windows x64. It uses the same
C++20 procedural combat engine and fighter-motion library as the Linux host.
The Windows executable does not require X11, SDL, a browser, Python, libpng,
or a separately installed Visual C++ runtime.

## Build from source

Requirements:

- Windows 10 or Windows 11, x64.
- Visual Studio 2022 with the **Desktop development with C++** workload.
- CMake 3.20 or newer (Visual Studio's bundled CMake is sufficient).

From a Developer PowerShell or a shell with the Visual Studio C++ toolchain
available:

```powershell
cmake -S . -B build -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure --no-tests=error
cpack --config build/CPackConfig.cmake -C Release
```

The executable is written to `build/bin/Release/potreby.exe`. CPack creates an
installable ZIP package named `Potreby-0.4.0-Windows-x64.zip` in the build
directory. The package contains the executable and product documentation.

The Windows GitHub Actions workflow builds the same x64 target, runs the
portable combat, motion and match-series tests, packages it, and publishes
the ZIP as a workflow artifact.

## Game flow

1. Choose Arcade, Local Versus, or Training from the title screen.
2. Select fighters from the 29-character roster and choose one of the nine
   arenas.
3. Before each round, each side commits exactly eight actions. Every slot is
   one of Hand, Foot, or Guard.
4. When both plans are complete, the round runs automatically. Movement,
   attack timing, hit/hurt-box contact, blocks, hitstun, knockback and
   procedural reactions are resolved by the shared deterministic engine.
5. A match is best-of-three: the first fighter to win two rounds takes the
   match. If three rounds are played without a second round win, accumulated
   remaining health breaks an otherwise tied round score.

There are fifteen procedural decision phases in each cell. Each cell lasts
between five and fifteen seconds and the simulation advances at a fixed
60 logical ticks per second. Wall-clock scheduling is presentation-only.

## Controls

### Title and fighter selection

| Key | Action |
|---|---|
| `1` | Arcade |
| `2` | Local Versus |
| `3` | Training |
| `Left` / `Right` | Select Player One fighter |
| `J` / `L` | Select Player Two fighter in Local Versus |
| `[` / `]` | Previous / next arena |
| `Enter` | Confirm selection and start round planning |
| `Esc` | Return to the previous screen |

### Eight-cell plan

| Player | Hand attack | Foot attack | Guard | Undo |
|---|---|---|---|---|
| Player One | `Z` | `X` | `C` | `Backspace` |
| Player Two | `N` | `M` | `Comma` | `Delete` |

Each action fills the next cell. The CPU creates its eight-cell plan after
Player One has completed their plan. The CPU plan uses a seeded strategy
which responds to the player's observed action pattern. The fight starts
automatically once both eight-cell plans are locked.

### During and after combat

| Key | Action |
|---|---|
| `Space` | Pause / resume |
| `Esc` | Pause / resume |
| `Enter` | Resume while paused; rematch from the result screen |
| `Esc` on result screen | Return to title |

No manual movement or attacks are accepted during the fight. Combat is the
automatic resolution of the committed tactical plans.

## Visual and asset scope

The Windows host draws the arena and fighters with native GDI. Fighter poses
are sampled from the repository's 29-fighter procedural skeletal motion
library; the same clip selection is driven by the combat-state transitions.
This is a deterministic vector/skeletal presentation, not a claim that every
fighter already has a complete artist-painted raster sprite animation set.
The existing portrait and combat-pose atlases remain part of the shared
repository content and the Linux presentation path.

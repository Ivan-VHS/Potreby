# Potreby 0.4.0 — native tactical fighting game

This source snapshot is the active native game target included by the repository-root CMake project. Build from the repository root; do not extract a second package or build an archived executable.

## Playable modes

- Arcade / story run against adaptive CPU opponents.
- Local two-player Versus.
- Training mode, Character Archive and the in-game Atlas Library.
- Procedural match loop: each player locks exactly eight cells, each set to Hand, Foot or Guard; each cell lasts 5–15 seconds and contains fifteen procedural decision phases at a deterministic 60 Hz simulation rate.

## Canonical play model — do not replace

Potreby intentionally keeps its tactical eight-cell input. Before a round, each side locks eight ordered cells; every cell is exactly one of **Hand**, **Foot** or **Guard**. The plan is the player's strategic input, not a placeholder for direct movement keys or a conventional button-combo command list. Do not replace it with a standard real-time fighter control scheme.

After the plans are locked, the entire round is resolved by the deterministic procedural combat simulation at 60 Hz. Each of the eight cells unfolds through fifteen procedural phases; fighters autonomously approach, retreat, jump, attack, defend, recover and react. Startup / active / recovery timing, hitbox–hurtbox contacts, pushboxes, hitstop, knockback, wall splats, combo routes and CPU decisions are resolved by the simulation.

Character-specific signature moves and low-health desperation routes are also read from the same locked eight-cell sequence. A fighter can trigger a signature by completing its authored 3–5-cell P/K/G route; a five-cell desperation route becomes available below 35% health. These are resolved inside the simulation and require no extra buttons, direct-movement controls or alternate input mode. Signature and desperation events also switch to the dedicated special / ultimate motion clips and use the existing impact feedback layers.


## Roster and arenas

This source contains 29 named fighters: VAYN, MORVA, KAIRO, VYRA, RUNE, BRIX, SHADE, KREO, VEXA, LYRA, MARZ, NYX, BORO, MAKO, GRIP, DUKA, KLO, ILIX, HELIX, BRUT, VANTA, NULL, SAINT, FRAY, LUX, KLYRA, TORQ, RIOT and OXIDE. Legacy names remain available in the data manifests. Roster capacity is 30; slot 30 is reserved and not selectable. Nine arenas remain. Added fighter stats are first-pass tuning defaults.

## Native mechanics

The current host runs a deterministic procedural combat engine. Fighters continuously execute the selected Hand/Foot/Guard behavior, reposition, jump to close distance, retreat, and react to pressure. Damage is applied only when an attack hitbox overlaps the opponent hurtbox; blocks, simultaneous contacts, hitstun, knockback and wall-splat are resolved by simulation.  Neighboring cells activate named combo routes. Each fighter also has an authored 3–5-cell signature route and a five-cell desperation route, both composed from the same Hand/Foot/Guard vocabulary. Signature attacks use the fighter's special motion clip; desperation activates at 35% health or less and cannot be blocked. No extra input buttons or planning cells are introduced. CPU opponents build an adaptive eight-cell plan.

The combat renderer now samples per-fighter frame-driven skeletal motion clips at runtime. Each of the 29 fighters has an individual movement profile and 33 named clips (957 clip tracks total). Attack state carries a distinct anatomical side: right hand then left hand for Hand actions, right leg then left leg for Foot actions; hand and leg alternators are independent. The 60 Hz combat tick determines attack phase, while the pose rig samples at a nominal 12 frames per second. Live combat maps walk/run/backstep, dash, crouch, jump start/flight/land, guard/parry, hand/foot attacks, combos, fall/hitstun, get-up and defeat to their motion clips.

## Build and test

From the repository root:

```sh
sudo apt-get install -y build-essential cmake libx11-dev libpng-dev ffmpeg
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/bin/potreby
```

The active host is Linux/X11. Its CLI and self-tests run without a graphical display; the interactive window requires X11. The procedural combat acceptance suite is registered as `potreby.procedural-combat` in CTest.

## Music playback and arena themes

The active native host plays the six selected MP3 themes through the system `ffplay` executable (provided by FFmpeg). Music starts automatically, is selected by game context, loops at end-of-file, and never overlaps another track. Planning, combat and result screens retain the same arena theme; pausing a fight pauses playback. Press `F10` to toggle music.

| Context | Theme |
|---|---|
| Title, Training, Gallery | SAMBO — Arcade Fighting Anthem |
| Factory Yard | Boss Stage Protocol |
| Night Bridge, Tower Rooftop | Slavic Raijin |
| Arcade Hall, Neon Dock | SAMBO — Arcade Fighting Anthem |
| Harbor Crane | Boss Stage Protocol 2 |
| Underground Ring, 16-Bit Rooftop | Terminal Knockout |
| Metro Depot / final Arcade stage | Terminal Knockout 2 |

Tracks live at repository root in `Audio/MP3/` and retain the canonical filenames from `Manifests/audio-source-library.v1.json`. Set `POTREBY_MUSIC_DIR` to use a different music folder or `POTREBY_FFPLAY` to select a specific FFplay executable. A missing player or track disables music without stopping the game.

For local installs, `POTREBY_INSTALL_USER_MUSIC` defaults to `ON`, installing the selected user-supplied tracks under `share/potreby/audio`. Official CI release builds turn it `OFF` pending independent redistribution-rights clearance. Potreby includes game playback only, not audio-production or DSP modules.

## Art and package boundary

The original fourteen use assets/fighters/fighters_atlas.png; the fifteen additions use the separate SHA-256-verified assets/fighters/combat_pose_atlas.png. These raster resources are character portraits/reference poses, not complete action sprite sheets.

## In-game Atlas Library

Open the Atlas Library with **5** from the title screen, or open a fighter in Character Archive with **Enter**. Use **Left/Right** to browse fighters, **Up/Down** to select and preview one of 33 motion clips, and **Tab** to mirror facing. The screen identifies the current art source and lists the target motion set, including separate right/left hand punches and right/left leg kicks.

The Atlas Library is bound to the live skeletal motion runtime. It displays the current portrait/reference art, motion contract and left/right facing preview. The motion manifest at assets/fighters/production-motion-library.v1.json declares all 29 fighter profiles and all 33 clips per fighter. The new C++ target source is source/fighter_motion.cpp; the right/left attack-side state is held by source/procedural_combat.cpp.

The current animation clips are deterministic vector/skeletal pose frames, not 957 hand-painted PNG sprite strips. The original portrait atlas and the 15-slot reference-pose atlas remain unchanged. Final artist-authored RGBA frame sheets, alpha-edge cleanup and independent painted left/right facing variants remain a separate raster-art task; the runtime does not fake these by duplicating frames or relabelling a mirrored attack.

## Reaper and DAK status

The native Windows and Linux hosts use `source/procedural_combat.cpp` as their shared active 60 Hz procedural runtime. The Reaper source remains a separate deterministic simulation prototype, not the shipped host runtime. Alongside the existing timed v2 controller, it now includes a strict eight-slot hop/contact/recovery mode: both players lock eight `Punch`/`Kick`/`Guard` actions, hop toward one another, and resolve each attack only when its own reach check touches the opponent. The strict mode includes a six-tick Recover phase, 28-unit pushback, a cursor constrained to `0..7`, and KO/eighth-contact termination. See `reaper/docs/round_8slots.md` and run `reaper/tests/test_potreby_round_8slots.rpr` with the pinned Reaper v1 reference runtime. It is exposed through `new_eight_slot_contact_round`, `begin_eight_slot_contact_round`, and `tick_eight_slot_contact_round` in `reaper/source/potreby.rpr`; the earlier timed v2 functions remain available unchanged. The Reaper modes remain separate from the native procedural runtime.

DAK adapter material lives in `03-DAK-Integration/` and requires the corresponding DAK source tree. Neither native host is a DAK desktop certification.

No online PvP, rollback, artist-authored raster sprite animation library or production campaign persistence is claimed. The native host has a lightweight FFplay-backed theme player; Potreby remains free of audio-production and DSP modules.

## Additional Reaper contracts

- `potreby_time.rpr` provides an integer microsecond phase accumulator at 60 logical ticks per second.
- `potreby_data.rpr` keeps move timing and damage in integer tables with numerator/denominator scaling.
- `potreby_replay.rpr` stores normalized player inputs and a post-step world checksum; the checksum is diagnostic, not cryptographic.
- `potreby_scene.rpr` defines Helios and Industar six-layer metadata with Q16 parallax and U16 opacity.
- `tests/test_replay.rpr` checks clock, move-data, scene and replay invariants with the pinned Reaper reference runtime.

These are source contracts. The native host uses its own C++ procedural combat module; Reaper replay-file persistence and DAK adapter certification remain separate work. Potreby does not add an audio-production subsystem.

 
## Combat sprite atlas integration

The native X11 host assembles and loads the 15-slot transparent combat atlas during the CMake build. The Windows host uses the same generated atlas alongside the original 14-fighter portrait atlas. The compact 640 × 384 image uses a 5 × 3 layout of 128 × 128 cells. Slots 1–14 follow the existing fighter source order; slot 15 is an unassigned reserve. The Gallery displays full-body sprite art, and the match renderer uses the available neutral pose with horizontal mirroring for the opponent.

The supplied artwork contains one pose per fighter, not animation sequences. The animation catalog maps combat states to future walk, backstep, jump, hand attack, foot attack, guard, combo (3–10), special, ultimate, hit-reaction and defeat clips. Until genuine frames satisfy the clip contract, the existing procedural fighter renderer remains active for those states. Combat simulation, hitboxes, fixed tick rate and replay logic are unchanged.

Override the texture path with POTREBY_COMBAT_SPRITE_ATLAS. The build assembles the checked-in base64 parts and verifies the PNG SHA-256 before compiling; the runtime atlas is installed under share/potreby/assets/fighters.


## Native Windows host

Windows 10/11 x64 and Linux/X11 are first-class hosts selected by the same
repository-root CMake project. From the repository root, configure Windows
with `cmake -S . -B build/windows -A x64 -DBUILD_TESTING=ON`. The Win32/GDI+
adapter lives in `source/windows_main.cpp`; it shares the procedural combat
engine, fighter-motion rig, Best-of-3 match lifecycle and versioned roster with
the Linux host. No second Windows-only build tree is maintained.

The Windows host loads the 14 original portraits from `fighters_atlas.png`
and the 15 expansion poses from the SHA-256-verified `combat_pose_atlas.png`.
The generated fighter table retains the corresponding atlas slot for every
fighter. These are portraits/reference poses, not complete hand-authored
action sheets; live combat bodies continue to use the deterministic
per-fighter skeletal motion rig. See
[the integrated Windows build guide](docs/windows-build.md).

# Potreby 0.4.0 — native tactical fighting game

This source snapshot is the active native game target included by the repository-root CMake project. Build from the repository root; do not extract a second package or build an archived executable.

## Playable modes

- Arcade / story run against adaptive CPU opponents.
- Local two-player Versus.
- Training mode and fighter Gallery.
- Procedural match loop: each player locks exactly eight cells, each set to Hand, Foot or Guard; each cell lasts 5–15 seconds and contains fifteen procedural decision phases at a deterministic 60 Hz simulation rate.

## Canonical play model — do not replace

Potreby intentionally keeps its tactical eight-cell input. Before a round, each side locks eight ordered cells; every cell is exactly one of **Hand**, **Foot** or **Guard**. The plan is the player's strategic input, not a placeholder for direct movement keys or a conventional button-combo command list. Do not replace it with a standard real-time fighter control scheme.

After the plans are locked, the entire round is resolved by the deterministic procedural combat simulation at 60 Hz. Each of the eight cells unfolds through fifteen procedural phases; fighters autonomously approach, retreat, jump, attack, defend, recover and react. Startup / active / recovery timing, hitbox–hurtbox contacts, pushboxes, hitstop, knockback, wall splats, combo routes and CPU decisions are resolved by the simulation.

Character-specific signature moves and low-health desperation routes are also read from the same locked eight-cell sequence. A fighter can trigger a signature by completing its authored 3–5-cell P/K/G route; a five-cell desperation route becomes available below 35% health. These are resolved inside the simulation and require no extra buttons, direct-movement controls or alternate input mode. Signature and desperation events also switch to the dedicated special / ultimate motion clips and use the existing impact feedback layers.

## Roster and arenas

This source contains 29 named fighters: the original fourteen (Ivan, Mora, Kurt, Vita, R-01, Blop, Shadow, Skech, Vera, Leia, Marta, Nika, Boris and Max) plus fifteen atlas fighters (SAMBO, UTKA, KLOZ, ILLIDIA, HELDDUCK, BLOB, REAPER, NUN, SAINTSI, FRAGILE, LUCI, KLIPOT, TOOLNG, REAPERCRIPPLE and OPLAGUE). Roster capacity is 30; slot 30 is reserved and not selectable. Nine arenas remain. Added fighter stats are first-pass tuning defaults.

## Native mechanics

The current host runs a deterministic procedural combat engine. Fighters continuously execute the selected Hand/Foot/Guard behavior, reposition, jump to close distance, retreat, and react to pressure. Damage is applied only when an attack hitbox overlaps the opponent hurtbox; blocks, simultaneous contacts, hitstun, knockback and wall-splat are resolved by simulation.  Neighboring cells activate named combo routes. Each fighter also has an authored 3–5-cell signature route and a five-cell desperation route, both composed from the same Hand/Foot/Guard vocabulary. Signature attacks use the fighter's special motion clip; desperation activates at 35% health or less and cannot be blocked. No extra input buttons or planning cells are introduced. CPU opponents build an adaptive eight-cell plan.

The combat renderer now samples per-fighter frame-driven skeletal motion clips at runtime. Each of the 29 fighters has an individual movement profile and 33 named clips (957 clip tracks total). Attack state carries a distinct anatomical side: right hand then left hand for Hand actions, right leg then left leg for Foot actions; hand and leg alternators are independent. The 60 Hz combat tick determines attack phase, while the pose rig samples at a nominal 12 frames per second. Live combat maps walk/run/backstep, dash, crouch, jump start/flight/land, guard/parry, hand/foot attacks, combos, fall/hitstun, get-up and defeat to their motion clips.

## Windows host

The active source also contains a native Windows 10/11 x64 host at `source/windows/main_win32.cpp`. It uses Win32 + GDI+ for the desktop window and 2D presentation while linking the same `source/procedural_combat.cpp` and `source/fighter_motion.cpp` modules as the Linux host. It does not replace the Linux/X11 target.

Build from the repository root on Windows with Visual Studio 2022 C++ tools, CMake 3.20+ and Python 3:

~~~powershell
cmake -S . -B build-win -A x64 -DBUILD_TESTING=ON
cmake --build build-win --config Release --parallel
ctest --test-dir build-win -C Release --output-on-failure --no-tests=error
.\build-win\bin\potreby.exe
~~~

Windows-specific controls, runtime scope, asset layout and save location are documented in [WINDOWS_BUILD.md](docs/WINDOWS_BUILD.md). The Windows CI job packages the executable and atlases into a portable ZIP; no user music is bundled.

## Optional NVIDIA and OpenAI integration

The default game build remains offline. To build the optional native AI provider library, install libcurl and nlohmann/json, then configure with POTREBY_ENABLE_AI_ASSISTANT=ON. OpenAI API and NVIDIA NIM credentials are read from environment variables; never place API keys in source files or manifests.

See [NVIDIA + OpenAI integration](../../docs/NVIDIA_OPENAI_INTEGRATION.md) for provider configuration, the NVIDIA SDK applicability matrix, security boundaries and verification steps.

## Build and test

From the repository root:

```sh
sudo apt-get install -y build-essential cmake libx11-dev libpng-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/bin/potreby
```

The Linux host is Linux/X11; its CLI and self-tests run without a graphical display, while its interactive window requires X11. The Windows host is a separate Win32/GDI executable. Both compile the shared procedural combat engine; the Windows configuration also runs the portable combat, motion and best-of-three series tests.

## Music playback and arena themes

The Linux/X11 host plays the six selected MP3 themes through the system `ffplay` executable (provided by FFmpeg). The native Windows GDI host currently omits soundtrack playback. Music starts automatically, is selected by game context, loops at end-of-file, and never overlaps another track. Planning, combat and result screens retain the same arena theme; pausing a fight pauses playback. Press `F10` to toggle music.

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

The original fourteen use `assets/fighters/fighters_atlas.png`; the fifteen additions use the separate SHA-256-verified `assets/fighters/combat_pose_atlas.png`. That combat atlas contains one reference pose per added fighter, not action-labelled animation sequences. Missing action clips remain procedural.

## Reaper and DAK status

The native C++ host now uses `source/procedural_combat.cpp` as its active 60 Hz procedural runtime. The Reaper source remains a separate deterministic simulation prototype, not the shipped host runtime. Alongside the existing timed v2 controller, it now includes a strict eight-slot hop/contact/recovery mode: both players lock eight `Punch`/`Kick`/`Guard` actions, hop toward one another, and resolve each attack only when its own reach check touches the opponent. The strict mode includes a six-tick Recover phase, 28-unit pushback, a cursor constrained to `0..7`, and KO/eighth-contact termination. See `reaper/docs/round_8slots.md` and run `reaper/tests/test_potreby_round_8slots.rpr` with the pinned Reaper v1 reference runtime. It is exposed through `new_eight_slot_contact_round`, `begin_eight_slot_contact_round`, and `tick_eight_slot_contact_round` in `reaper/source/potreby.rpr`; the earlier timed v2 functions remain available unchanged. The Reaper modes remain separate from the native procedural runtime.

DAK adapter material lives in `03-DAK-Integration/` and requires the corresponding DAK source tree. The current Linux/X11 host is not a DAK desktop certification.

No online PvP, rollback, final sprite animation library, full audio backend or production campaign persistence is claimed. Potreby remains free of audio-production modules.

## Reaper Stage Omega contract layer

The Reaper API now exposes the Stage Omega module as an executable architecture/conformance layer around the native game contract. It validates the 60 Hz / 8-cell / 3-action / 15-phase / 5–15 second configuration, validates versioned read-only state projections, bounds and seals typed event batches, constructs execution frames, and validates deterministic replay checkpoints. The current C++ host does not yet feed live snapshot/event records into Reaper; that host projection is a separately tracked integration gate. See [Stage Omega](reaper/docs/stage_omega.md) and the root [POTREBY_MANIFEST.md](../../POTREBY_MANIFEST.md).

The other DAK C17/Reaper target and the legacy five-command DAK policy keep their own schemas and replay contracts; see [Potreby contract lineage](reaper/docs/contract_lineage.md).

The Reaper layer is not loaded by the C++ game loop and does not duplicate the combat resolver. C++20 remains the shipped gameplay authority until the Reaper native ABI and cross-runtime parity gate are completed. CMake automatically runs the Stage Omega and public API Reaper acceptance tests when the Reaper CLI is installed.

## Additional Reaper contracts

- \`potreby_time.rpr\` provides an integer microsecond phase accumulator at 60 logical ticks per second.
- `potreby_data.rpr` keeps move timing and damage in integer tables with numerator/denominator scaling.
- `potreby_replay.rpr` stores normalized player inputs and a post-step world checksum; the checksum is diagnostic, not cryptographic.
- `potreby_scene.rpr` defines Helios and Industar six-layer metadata with Q16 parallax and U16 opacity.
- `tests/test_replay.rpr` checks clock, move-data, scene and replay invariants with the pinned Reaper reference runtime.

These are source contracts. The native host uses its own C++ procedural combat module; Reaper replay-file persistence and DAK adapter certification remain separate work. Potreby does not add an audio-production subsystem.

 
## Combat sprite atlas integration

The native X11 host assembles and loads the 15-slot transparent combat atlas during the CMake build. The compact 640 × 384 image uses a 5 × 3 layout of 128 × 128 cells. Slots 1–14 follow the existing fighter source order; slot 15 is an unassigned reserve. The Gallery displays full-body sprite art, and the match renderer uses the available neutral pose with horizontal mirroring for the opponent.

The supplied artwork contains one pose per fighter, not animation sequences. The animation catalog maps combat states to walk, backstep, jump, hand attack, foot attack, guard, combo (3–10), special, ultimate, hit-reaction and defeat clips. When a clip is missing or incomplete, an articulated procedural pose mixer composes locomotion, attack/guard overlays and hit reactions, then smooths transitions in simulation ticks. The native renderer draws the resulting skeleton with fighter-specific colors and head details, rather than freezing on a single neutral pose. Real atlas clips still take precedence when they meet the frame contract.

Override the texture path with POTREBY_COMBAT_SPRITE_ATLAS. The build assembles the checked-in base64 parts and verifies the PNG SHA-256 before compiling; the runtime atlas is installed under share/potreby/assets/fighters.

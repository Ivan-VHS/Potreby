# Potreby gameplay soundtrack v2

The soundtrack is active **only during an actual match** on the Fight screen.
The title menu, fighter selection, round planning, result screen and gallery
remain silent. Training mode uses the SAMBO practice theme only after the
training match begins.

The current v1 playback adapter targets Potreby's native Linux/X11 host.
Windows and macOS playback adapters are not part of this change. Audio
production, mastering, DSP and asset-generation remain owned by VentuSample.
HopeYouRise remains audio-agnostic; DAK provides the platform audio environment
without moving game music into the kernel or global system sound pack.

## In-game arena assignment

| Gameplay arena / match context | Canonical file |
|---|---|
| Training match | `sambo_arcade_fighting_anthem.mp3` |
| Factory Yard | `boss_stage_protocol.mp3` |
| Night Bridge, Tower Rooftop | `slavic_raijin.mp3` |
| Arcade Hall, Neon Dock | `sambo_arcade_fighting_anthem.mp3` |
| Harbor Crane | `boss_stage_protocol_2.mp3` |
| Underground Ring, 16-Bit Rooftop | `terminal_knockout.mp3` |
| Metro Depot — final Arcade match | `terminal_knockout_2.mp3` |

All six supplied tracks are reachable through gameplay routing. The final
campaign theme is reserved for the ninth Arcade match; Versus does not use
the campaign-finale branch. Music continues through active fight frames,
pauses with the match, restarts when a new arena's match starts, loops at EOF,
and stops when the match ends or the player returns to a non-gameplay screen.

## Install the six local source tracks

1. Extract `Potreby-Soundtrack-Import-Pack-v2.zip` at the repository root.
2. Keep `Audio/MP3/manifest.json` and all six normalized MP3 files together.
3. Re-run CMake configuration and build the native v0.4.0 host.
4. Install FFmpeg/ffplay if playback is unavailable.
5. Press `F10` during a match to toggle music. Set `POTREBY_MUSIC=0` to start muted.

`POTREBY_MUSIC_DIR` overrides the asset directory;
`POTREBY_FFPLAY` overrides the ffplay executable path. Missing files or an
unavailable player degrade to silence. Music never feeds the combat resolver,
60 Hz simulation clock, match result, state digest or replay checksum.

## Source integrity and redistribution

The import manifest records the original byte size and SHA-256 of each MP3.
The supplied second `Terminal Knockout 2` upload was byte-identical and is
represented once. Import does not transcode, normalize or rewrite MP3 bytes.

The source files are user-supplied and redistribution rights are not
independently established. They are therefore local-import assets and must
remain excluded from public source/release archives until rights are cleared.

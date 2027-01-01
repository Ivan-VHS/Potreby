# Optional Potreby voice assets

Extract the supplied voice-bank install archive at the repository root. The expected layout is:

src/02-Current-Source/v0.4.0/assets/audio/voices/lines/male/line_001.ogg
src/02-Current-Source/v0.4.0/assets/audio/voices/lines/female/line_001.ogg

These are optional pre-rendered 48 kHz dual-mono clips. The executable plays them with FFmpeg ffplay; use POTREBY_FFPLAY to override the executable path. F10 toggles playback. A missing pack/player never blocks game startup.

See ../../../docs/VOICE_AUDIO_INTEGRATION.md for event mapping, pitch profile overrides and the runtime contract.

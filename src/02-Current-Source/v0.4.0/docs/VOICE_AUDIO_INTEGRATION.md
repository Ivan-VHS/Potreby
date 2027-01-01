# Voice audio bank

The optional voice layer is a presentation adapter around the existing combat event stream. It does not read or mutate combat RNG, simulation ticks, replay state, damage or match decisions.

## Runtime contract

- VoiceAudio scans assets/audio/voices/lines/male/ and assets/audio/voices/lines/female/ for numbered OGG phrase clips.
- Linux and Windows hosts use ffplay with -nodisp -autoexit as a lightweight playback process. Set POTREBY_FFPLAY to its executable path when it is not on PATH.
- Missing clips or a missing player are non-fatal: the game remains silent and fully playable.
- F10 toggles voice playback.
- One phrase plays at a time; the presentation adapter suppresses overlapping process launches and rate-limits requests.
- Audio is dual-mono 48 kHz: left and right samples are identical. The voice stays in the stereo centre, with no character-position panning.

## Pitch profiles

The supplied phrase bank has two rendered registers:

| Profile | Pitch | Default assignment |
|---|---:|---|
| Male / low | -3 semitones | Player 1 |
| Female / high | +4 semitones | Player 2 |

The roster has no explicit voice-profile or gender field. The host therefore does not infer gender from fighter names. Override the defaults with POTREBY_PLAYER_ONE_VOICE=male|female and POTREBY_PLAYER_TWO_VOICE=male|female.

## Combat event mapping

Voice cues are requested only for selected presentation events: sampled impacts, counters, guard breaks, combo/signature/ultimate activations and round completion. Ordinary simulation phases and blocked attacks do not start a voice process.

The current input recordings are not semantically labelled in the supplied materials. The bank therefore rotates short pause-detected phrases rather than asserting that a particular line says “counter”, “victory” or another specific phrase. A reviewed transcript/tag map can replace this generic selection later without changing combat code.

## Install the supplied voice pack

Extract the separately supplied potreby_voice_pack_install.zip at the repository root. It places the clip folders at:

src/02-Current-Source/v0.4.0/assets/audio/voices/lines/

CMake copies that directory beside the Linux or Windows executable and includes it in install output. The voice_manifest.json records phrase offsets, two pitch presets and audio format. Do not commit the original M4A source recordings unless their separate provenance and repository size are intentionally reviewed.

## Offline rendering recipe

The pack was rendered off-line with Rubber Band (pitch change with tempo preserved and formant preservation), high-/low-pass filtering, light compression and blended 9-bit sample crushing. Runtime playback does not perform pitch shifting or DSP.

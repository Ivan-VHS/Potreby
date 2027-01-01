# Potreby 0.4.0 — active native game source

This directory is the active C++20 game source used by the repository-root CMake project. Build from the repository root; do not build an archived source package as a second product.

## Game modes and round model

- Arcade/story against CPU opponents.
- Local two-player Versus.
- Training and fighter Gallery.
- Before a round, each player locks exactly eight ordered cells. Every cell is Hand, Foot or Guard.
- Each cell lasts 5–15 seconds and contains fifteen procedural phases. Once both plans are locked, the round resolves automatically in the deterministic 60 Hz simulation.

The plan is the player's strategic input. Do not replace it with direct movement/attack controls or a conventional real-time fighter command list.

## Combat foundation

The shared C++20 combat runtime resolves approach, retreat, jumping, startup/active/recovery, hitbox/hurtbox contacts, pushboxes, guarding, guard pressure, counters, combos, hitstop, hitstun, knockback, wall splats and round completion. CPU opponents build an adaptive eight-cell plan.

Character-specific signature and desperation routes must remain composed from the same Hand/Foot/Guard vocabulary and must be verified against the active resolver before being described as complete.

## Roster, motion and art

The data catalog contains 29 named fighters and nine arenas; slot 30 is reserved. Each fighter has an individual motion profile and 33 named procedural motion-clip definitions.

The original fourteen fighters use portrait material and procedural/vector fallbacks. Fifteen added fighters have reference-pose atlas material. A reference pose or procedural rig is not a completed authored animation sequence. Full two-facing fighter animation, final arena layers, VFX and production visual QA remain open work.

## Native hosts

- Linux x86_64: X11 host at source/main.cpp.
- Windows 10/11 x64: Win32/GDI+ host at source/windows_main.cpp.

Both hosts reuse the shared procedural combat and fighter-motion modules. A source target is not considered release-qualified until its exact commit builds, passes CTest and produces a verified package.

Windows build instructions are in [WINDOWS_BUILD.md](docs/WINDOWS_BUILD.md).

## Optional AI provider assistant

The default game build does not require an AI provider. The opt-in POTREBY_ENABLE_AI_ASSISTANT build adds a separate provider client that may use credentials from environment variables. This assistant is not the CPU opponent planner, is not a required gameplay dependency and must never control authoritative simulation ticks.

The production opponent-agent target is LimboAI on Godot 4.8. It is not integrated into this source snapshot yet. Its only permitted output is a validated eight-cell plan before round lock, using [round-plan.v1.schema.json](schemas/round-plan.v1.schema.json).

See the [Godot production architecture decision](../../../docs/decisions/ADR-0001-godot-4-8-production-host.md).

## Optional NVIDIA and OpenAI integration

The default game build remains offline. To build the optional native AI provider library, install libcurl and nlohmann/json, then configure with POTREBY_ENABLE_AI_ASSISTANT=ON. OpenAI API and NVIDIA NIM credentials are read from environment variables; never place API keys in source files or manifests.

See [NVIDIA + OpenAI integration](../../docs/NVIDIA_OPENAI_INTEGRATION.md) for provider configuration, the NVIDIA SDK applicability matrix, security boundaries and verification steps.

## Build and test

From the repository root on Linux:

~~~sh
sudo apt-get install -y build-essential cmake libx11-dev libpng-dev python3
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
python tools/validate_data.py
~~~

On Windows, use the Visual Studio 2022 x64 instructions in [WINDOWS_BUILD.md](docs/WINDOWS_BUILD.md).

## Audio boundary

Potreby includes an optional presentation-only voice player for the Linux and Windows hosts. The user-supplied OGG phrase bank is pre-rendered off-line; runtime playback uses FFmpeg ffplay when available. Missing assets or player binaries leave gameplay unaffected. F10 toggles voice cues. See [VOICE_AUDIO_INTEGRATION.md](docs/VOICE_AUDIO_INTEGRATION.md) for asset placement, pitch-register assignment and event mapping. No DSP runs inside the deterministic combat simulation.

## Integration boundaries

The Reaper source under reaper/ remains a separate deterministic reference prototype, not the active C++ host runtime. Older adapter directories and acronyms are historical integration material and are not an alternative name for the operating system. The operating system product name is **Duck**.

Online PvP, rollback networking, spectator mode and complete campaign persistence are not claimed as shipped features.


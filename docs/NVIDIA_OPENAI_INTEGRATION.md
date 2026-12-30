# NVIDIA + OpenAI integration for Potreby

Status: **native integration foundation / opt-in**  
Target: C++20, Linux/X11 and Windows/Win32 hosts  
Default behavior: **offline, no NVIDIA SDK required, no OpenAI key required**

## Product rule

Potreby's 60 Hz procedural combat engine remains authoritative and deterministic. Neither a cloud model nor a local NVIDIA model may choose a Hand / Foot / Guard cell, change fighter state, alter damage, advance simulation ticks, select a winner, or write to replay state.

AI features are advisory and presentation-only:

- Post-round coach: explain the already-recorded events and propose a practice focus.
- Training-room assistant: explain existing mechanics and help interpret a replay.
- Optional character commentary: generate cosmetic lines outside the combat tick.
- Optional voice: speech recognition and synthesis are separate opt-in services.

The AI worker must run outside the render loop and combat thread. A timeout, missing key, missing GPU, unavailable NIM service, or network outage must leave the game fully playable. AI output is never parsed as executable game commands.

## One native client, multiple inference backends

The source/ai_assistant.* module provides a C++20 HTTP client for two compatible request shapes:

| Protocol | Endpoint | Primary use |
|---|---|---|
| OpenAI Responses | /v1/responses | OpenAI API; preferred for new OpenAI integrations |
| OpenAI-compatible Chat Completions | /v1/chat/completions | NVIDIA-hosted NIM models and compatible local services |

The client is optional and is not linked into the game unless POTREBY_ENABLE_AI_ASSISTANT=ON is selected. It uses libcurl for HTTPS transport and nlohmann/json for JSON encoding/decoding. TLS verification is enabled, redirects are disabled, remote plain HTTP is rejected, local loopback HTTP is allowed for self-hosted NIM, API keys are read only from process environment variables, and response/prompt sizes and timeouts are bounded.

### OpenAI / ChatGPT

OpenAI's current developer integration path is the Responses API. The game connects to the OpenAI API platform, not to the ChatGPT desktop/web UI.

Set:

- OPENAI_API_KEY — API key from the OpenAI Platform.
- OPENAI_MODEL — a model identifier available to that API project.

A ChatGPT Plus/Pro/Go subscription is not an API key and does not automatically pay for API usage. API usage is managed and billed separately through the API Platform.

### NVIDIA NIM

NVIDIA NIM exposes OpenAI-compatible inference routes. The local NIM default is http://127.0.0.1:8000/v1; configure:

- POTREBY_NIM_BASE_URL — optional base URL, including /v1.
- POTREBY_NIM_MODEL — exact model id returned by the NIM /v1/models endpoint.
- NVIDIA_NIM_API_KEY — optional for local deployments; use it for authenticated hosted endpoints.

The default local NIM configuration uses the Responses protocol. Select ApiProtocol::ChatCompletions when the chosen NIM image or hosted endpoint is configured for /v1/chat/completions.

Never commit keys to source control, CMake cache files, config manifests, crash dumps, screenshots, or logs.

## NVIDIA ecosystem: what belongs in this game

"NVIDIA all" is treated as a technology map, not as a mandate to link every SDK into the executable. The current game is a 2D native raster application with an X11 Linux host and a Win32/GDI+ Windows host; it is not currently a Vulkan/Direct3D 3D renderer.

| NVIDIA technology | Potreby use | Status / gate |
|---|---|---|
| **Nsight Systems** | Profile CPU scheduling, thread wakeups, rendering, file I/O and optional inference latency. | Useful now; optional developer tool. |
| **Nsight Graphics** | GPU frame capture and graphics-pipeline analysis. | Defer until a supported Vulkan/Direct3D renderer exists. |
| **CUDA Toolkit** | GPU compute for offline asset tools or an explicitly enabled local inference backend. | Optional; never required for combat or launch. |
| **TensorRT** | Optimize supported ONNX inference models on NVIDIA GPUs. | Optional local AI acceleration after a concrete model and benchmark exist. |
| **TensorRT-LLM** | Run supported local language models with NVIDIA GPU acceleration. | Optional; behind the same AI provider boundary. |
| **NVIDIA NIM** | Local or hosted model-serving endpoint using OpenAI-compatible APIs. | Supported by the native provider client. |
| **NVIDIA ACE Game Agent SDK** | Stateful character agent, contextual dialogue and assistant behavior. | Candidate for a later native C++ agent adapter; SDK version, license and distribution requirements must be pinned before linking. |
| **Audio2Face-3D** | Generate facial blendshape animation from voice audio. | Optional offline/content pipeline; convert approved output to 2D viseme or sprite tracks before runtime. |
| **Nemotron Speech / Riva** | Speech-to-text, text-to-speech and language translation for a voice coach. | Optional service adapter; not a hard dependency. |
| **NVENC / NVDEC** | Accelerated replay capture and playback transcoding. | Only add with an accepted recording/export feature and codec tests. |
| **DLSS / Streamline** | Neural upscaling and supported rendering effects. | Not applicable to the current X11/GDI+ renderer; reconsider after a modern graphics API backend and measured GPU bottleneck. |
| **NVIDIA Reflex** | Input-to-photon latency measurement and reduction. | Not a current dependency; validate platform and SDK support after a latency-sensitive graphics/input pipeline is introduced. |
| **PhysX** | Physical simulation. | Not used for authoritative combat; the deterministic native combat model owns every hit and state transition. Optional visual-only effects would need a separate non-authoritative layer. |
| **RTX Remix / OptiX / NRD / RTX ray tracing** | 3D remastering, ray tracing and ray denoising. | Out of scope for the current 2D raster product. Revisit only if the renderer/product direction changes. |
| **Omniverse** | Collaborative 3D content and scene production. | External content-pipeline option, not a runtime dependency. |

### Why DLSS, Reflex and RTX are not forced into the current build

NVIDIA's Streamline documentation describes an integration between a game and its rendering API, with plugin requirements and graphics resources. Reflex targets the CPU/GPU rendering pipeline and latency measurement. Potreby currently draws 2D content through native X11 and GDI+ paths, so linking these SDKs now would add platform friction without a validated visual or latency gain. This is an architectural decision, not a statement that the SDKs are unavailable.

## Build

Default build remains unchanged and offline:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

Enable the optional AI transport:

~~~sh
sudo apt-get install libcurl4-openssl-dev nlohmann-json3-dev
cmake -S . -B build-ai -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=ON -DPOTREBY_ENABLE_AI_ASSISTANT=ON
cmake --build build-ai --parallel
ctest --test-dir build-ai --output-on-failure
~~~

Windows builds can enable the same option when CMake can discover CURL and nlohmann_json packages (for example, through the project's chosen package manager). The game itself remains launchable without those packages when the option is OFF.

Enable the optional Nsight Systems self-test profile when the NVIDIA Nsight Systems CLI is installed:

~~~sh
cmake -S . -B build-nsight -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=ON -DPOTREBY_ENABLE_NVIDIA_NSIGHT_PROFILE=ON
cmake --build build-nsight --target potreby-nvidia-nsight-profile
~~~


The native library is deliberately UI-agnostic. A future Coach panel should call Client::generate() from a worker thread, pass a bounded and privacy-filtered match summary, and return the result to the native UI thread through the host's existing event/message mechanism. Do not call it from ProceduralCombat::step_ticks(), rendering functions, or the fixed 60 Hz tick.

## First production integration gate

Before enabling the Coach panel by default:

1. Add a bounded immutable MatchSummary projection from completed combat events and the locked eight-cell plans.
2. Add a worker queue with cancellation, one in-flight request, timeout and explicit user opt-in.
3. Add native Linux/X11 and Windows/Win32 presentation surfaces without HTML, CSS or JavaScript runtime UI.
4. Add per-provider health, model identity and latency diagnostics without logging prompts or credentials.
5. Add deterministic tests proving AI outages and AI responses cannot affect simulation hashes, fighter health, plans, replay data or winner selection.
6. Benchmark CPU-only play and optional NVIDIA inference on supported hardware; do not make NVIDIA hardware a minimum requirement.

## References

- OpenAI Responses API: https://developers.openai.com/api/reference/responses/overview
- OpenAI migration guidance: https://developers.openai.com/api/docs/guides/migrate-to-responses
- NVIDIA NIM API reference: https://docs.nvidia.com/nim/large-language-models/reference/api-reference
- NVIDIA NIM architecture: https://docs.nvidia.com/nim/large-language-models/reference/architecture
- NVIDIA ACE for Games: https://developer.nvidia.com/ace-for-games
- NVIDIA Nemotron Speech / Riva: https://developer.nvidia.com/topics/ai/generative-ai/riva
- NVIDIA Nsight Systems: https://developer.nvidia.com/nsight-systems
- NVIDIA Streamline: https://developer.nvidia.com/rtx/streamline
- NVIDIA Reflex: https://developer.nvidia.com/performance-rendering-tools/reflex

- ChatGPT and API billing separation: https://help.openai.com/en/articles/9039756-managing-billing-for-chatgpt-and-the-api-platform

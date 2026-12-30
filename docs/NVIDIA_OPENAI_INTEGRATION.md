# Potreby Local Offline AI Integration

**Status:** optional native local-host client.  
**Endpoint:** numeric loopback only (`127.0.0.1` or `[::1]`).  
**Default:** no model process is started and no network connection is made by the game.

## Product rule

The deterministic combat engine remains authoritative. An AI model must never select a Hand / Foot / Guard cell, change fighter state, alter damage, advance simulation ticks, select a winner or write replay state.

AI features are advisory and presentation-only:

- post-round coach using the completed round summary;
- training-room assistant that explains existing mechanics and replay events;
- cosmetic commentary outside the combat and render-critical paths.

Inference must run on a worker thread. A missing model, timeout, missing GPU or unavailable local host must leave the game fully playable. Model output is untrusted text, never an executable game command.

## Local client

The optional `source/ai_assistant.*` module speaks the Chat Completions-compatible protocol to the DAK Offline AI host. Its base URL is restricted to numeric loopback HTTP. DNS hostnames, HTTPS endpoints, arbitrary remote URLs and API keys are not supported. Redirects and proxy-environment routing are disabled.

Default configuration:

- `POTREBY_LOCAL_AI_BASE_URL=http://127.0.0.1:8765/v1`
- `POTREBY_LOCAL_AI_MODEL=local-instruct-q4`

The native client appends `/chat/completions`. The model identifier must match a model that the local DAK host has loaded. No provider fallback exists.

## Install and run the local model

Follow [DAK Offline AI Fabric v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/OFFLINE_AI_FABRIC_V1.md). The GGUF model and compatible `llama-cpp-python` runtime must already exist on the machine. Install runtime packages from an operator-managed offline wheelhouse; no online package or model download is performed.

Example:

~~~sh
python agent/offline_ai_host.py \
  --catalog agent/models/catalog.local.json \
  --model local-instruct-q4 \
  --host 127.0.0.1 --port 8765 serve
~~~

Enable the optional native client in a build that already has the required local development packages installed:

~~~sh
cmake -S . -B build-ai -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=ON -DPOTREBY_ENABLE_AI_ASSISTANT=ON
cmake --build build-ai --parallel
ctest --test-dir build-ai --output-on-failure
~~~

The game does not install or launch an AI model automatically. The current library is a native transport and response parser; a production Coach panel still needs its worker queue, match-summary projection, consent surface, UI wiring and simulation-isolation acceptance tests before being described as complete.

## Local acceleration

CPU inference is the baseline. An accelerator may be used only when the locally installed inference runtime was built for that device and the exact model/backend combination has passed local tests. NVIDIA CUDA or TensorRT components are optional local acceleration layers, never remote model services or mandatory game dependencies.

## Security and determinism

- The local host accepts loopback clients only.
- The client does not resolve hostnames or use HTTP(S) proxies.
- No credentials, prompts or match history are written to telemetry.
- AI failures cannot alter the authoritative eight-cell plans or combat resolution.
- The host rejects tool calls; application tools remain deterministic native code with their own allowlists and approval policy.

The offline guarantee for other processes is an OS-level responsibility. A separately launched inference worker or plugin should run under a firewall rule or sandbox that denies outbound traffic.
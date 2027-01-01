# Potreby — native runtime, AI, visual assets, crypto and release contract

## Current implementation baseline

The active game remains one C++20 application with two native presentation hosts. The gameplay core and eight-cell Hand/Foot/Guard simulation remain shared. This migration does not create a replacement engine or put Python, JavaScript, Reaper, or a model runtime in charge of match state.

### Native ONNX policy worker

- source/native_policy.* defines a 28-float observation contract: normalized distance, own/opponent health, difficulty and eight one-hot Hand/Foot/Guard cells.
- The optional ONNX Runtime session consumes one float tensor shaped [1, 28] and returns 24 float logits shaped [1, 8, 3].
- A dedicated std::jthread owns the ONNX session. The caller waits only for the configured planning deadline; a late inference remains on the worker until it returns, and its result is ignored. This is a bounded planning wait, not forcible cancellation of a running provider call.
- The worker accepts only finite float32 outputs with exactly 24 elements, then maps an argmax per cell to the three legal CombatAction values.
- The feature is opt-in: -DPOTREBY_ENABLE_ONNX_POLICY=ON -DPOTREBY_ONNXRUNTIME_ROOT=/path/to/onnxruntime. At runtime, POTREBY_ONNX_POLICY_MODEL points to a locally supplied compatible model; POTREBY_ONNX_POLICY_TIMEOUT_MS sets the planning deadline (1–250 ms).
- When enabled, CMake copies the ONNX Runtime DLL beside the Windows executable or the shared library beside the Linux executable and includes it in the portable install package; the feature remains disabled in the default build.
- No trained model is shipped in this change. Without a compatible model, the current deterministic C++ CombatPlanner remains the fallback. The inference backend is CPU-first; no CUDA or remote model service is required.
- projects/potreby/reaper/source/potreby_ai.rpr exposes a Reaper plan-handoff function and validates eight legal actions. The current CMake hosts do not execute .rpr directly, so the active C++ hosts still call the shared C++ planner and optional ONNX worker. The Reaper bridge is an explicit contract, not a claim that a Reaper interpreter has been embedded into the executable.

### Shared host input semantics and SDL3 probe

- Win32 keys and X11 keysyms stay in their native window procedures.
- Both hosts now map host-specific key events through the shared native_game_input.hpp Hand/Foot/Guard command contract. The C++ combat engine still owns validation and state changes.
- This is a first common input boundary, not a completed replacement of the two host event loops or renderers.
- POTREBY_BUILD_SDL3_HOST_PROBE=ON builds a small standalone SDL3 window/gamepad event probe. It is not linked into Potreby and does not replace Win32/GDI+ or X11.
- Promote SDL3 only after screen/menu parity, gamepad hot-plug, keyboard mapping, high-DPI, atlas parity, deterministic replay and Windows/Linux package tests pass.

### Sprite Forge and AnimationPlayer

The authored frame source is optional and must be supplied under:

~~~text
assets/fighters/animation-source/
  ivan/
    idle/
      clip.json
      right/000.png
      left/000.png
~~~

Repeat the structure for canonical fighter IDs and supported clips. Each clip.json must include source attribution, a license identifier, loop, and either duration_ticks or frame_durations. Frame PNGs must be transparent 128×128 RGBA.

- tools/sprite_forge.py checks the canonical 29-fighter roster and the active animation manifest's frame-count contract.
- A clip is imported only when both facing sequences contain the required number of frames and source/license metadata exists. Otherwise that clip stays on the procedural/portrait fallback path.
- OpenCV is used when installed for an additional decode/alpha QA pass; --require-opencv can make it mandatory on an asset-authoring workstation. OpenCV is not required by the shipped game.
- The forge creates one lazily loaded atlas page per fighter, a build manifest with provenance and a generated C++ registration function for the existing AnimationCatalog.
- SpriteFrame now records atlas page and explicit left-facing coordinates. Both native hosts lazily load the authored atlas pages and draw the shared AnimationPlayer frame: X11 uses XImage/Pixmap, while Win32 uses GDI+ Image/DrawImage. Both hosts render clip transitions and retain their existing procedural rigs as missing-page/missing-clip fallback.
- Animation time advances from the authoritative combat tick counter; it does not advance or mutate the combat simulation. If a new round resets the local tick counter, the presentation player clock is rebased.
- Enable with -DPOTREBY_ENABLE_AUTHORED_ANIMATIONS=ON. The Windows build copies authored pages beside the executable; the CPack install path includes the same page list and atlas data.
- This change adds the pipeline and test fixtures, not a complete set of real authored animation assets for all fighters. A fighter is not labelled production-ready until every required clip and both facing sequences have actual licensed frames.

### Replay cryptography

source/replay_signature.* provides optional Ed25519 detached signing and verification over the domain-separated exact payload bytes. Payloads are bounded to 64 MiB. Verification requires a public key supplied through a separately trusted channel; a public key stored beside an untrusted replay is not an authenticity root.

Enable with -DPOTREBY_ENABLE_REPLAY_SIGNATURES=ON -DPOTREBY_LIBSODIUM_ROOT=/path/to/libsodium.

Threat boundaries:

| Threat | Covered by the new API? |
|---|---|
| Accidental replay-file corruption | Detectable when a signed payload is verified |
| Replay payload modified after signing | Yes, if a trusted public key is used |
| Attacker replaces replay and its adjacent signature | No, unless public-key trust is external |
| Attacker controls the signing secret key | No |
| Cheat prevention / authoritative online match validation | No |
| Secrecy/confidentiality of saves | No; signatures do not encrypt data |

The current code does not yet add a serialized replay-signature envelope, key enrollment/storage, rotation, recovery or user-facing signing controls to the save/replay UI. The API and fail-closed build/test lane exist; end-to-end persistence and key lifecycle are a separate deliverable.

## Build presets and verification

CMake remains the only build graph. Presets provide reproducible configure/build/test entry points:

~~~sh
cmake --preset linux-release
cmake --build --preset linux-release --parallel
ctest --preset linux-release
~~~

On a Windows x64 Developer environment:

~~~powershell
cmake --preset windows-release
cmake --build --preset windows-release --config Release --parallel
ctest --preset windows-release -C Release
~~~

The optional dependency flags are OFF by default, so ordinary release builds need no ONNX Runtime, libsodium or SDL3 package. Set SOURCE_DATE_EPOCH, TZ=UTC, LC_ALL=C.UTF-8 and PYTHONHASHSEED=0 in reproducibility jobs. Build reports should record commit SHA, generator, compiler, CMake version, test result and artifact hashes. Reproducible build inputs do not imply byte-identical PE and ELF outputs across operating systems.

## Remaining parity work

1. Shared input command contract is now used by both hosts, but their native window loops, menu rendering, scaling and device lifecycle are still separate.
2. SDL3 remains a qualification probe only.
3. Authored AnimationPlayer rendering now has X11 and Win32/GDI+ adapters. Actual clip coverage still depends on supplied, licensed two-direction frame sequences; CI must qualify both native builds.
4. ONNX has no shipped model artifact; Reaper is a contract bridge, not an embedded interpreter.
5. Replay signing does not yet own the replay file format or key lifecycle.

All claims of PASS must come from the current commit's actual CTest, validation and packaging logs.

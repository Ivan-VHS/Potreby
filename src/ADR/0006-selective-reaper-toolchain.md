# ADR-0006: Selective sovereign toolchain for the Reaper path

- Status: Accepted as an integration policy; native bridge implementation remains pending
- Date: 2026-12-30
- Scope: `02-Current-Source/v0.4.0/reaper/` and a future native host adapter
- Related: [ADR-0001](0001-integer-simulation-clock.md), [ADR-0002](0002-reaper-combat-boundary.md), [ADR-0004](0004-input-replay-checksums.md)

## Context

The supplied 50-tool proposal describes a new game-engine stack: Zig/Odin gameplay, Rust services, SDL3/bgfx rendering, a broad AI set, a second animation path, a large audio stack and several persistence/security libraries.

Potreby already has a different set of product boundaries:

- `02-Current-Source/v0.4.0/project.json` names C++20 as the canonical native runtime and `.rpr` as a separate Reaper prototype.
- `reaper/source/` already contains the public API, combat/data/AI modules, the fixed 60 Hz clock, replay records, scene profiles and runtime diagnostics.
- The repository has an existing CMake host for Windows and Linux, a libpng-based image path, fighter motion/animation code, asset manifests and project validators.
- `ADR/0002` deliberately keeps the Reaper real-time prototype distinct from the active product rules until the product-canon decision is resolved.
- The host adapter contract explicitly says that a native Reaper ABI build and a live renderer/input bridge are not yet present.
- The project policy allows soundtrack playback but disallows audio-production modules. It does not claim online PvP or a finished network transport.

Adopting all 50 entries as dependencies would create parallel engines, renderers, animation systems, audio systems and data stores. It would also silently change the language/build contract and overstate integration that does not exist.

## Decision

### 1. Preserve the product and language boundaries

1. Keep C++20/CMake as the canonical native application and host build.
2. Keep Reaper source in `.rpr` as the deterministic Reaper prototype and its public simulation contract. Do not translate its gameplay into Odin, Zig, Lua or another second implementation.
3. Keep the Reaper interpreter/runtime responsible for executing `.rpr`; the Python launcher is a development/runtime host, not the game's source language.
4. Do not change the product authority or mark Reaper as the active shipped host through this ADR. Such a change requires a separate product-canon decision and end-to-end evidence.
5. Treat `Potreby_Reaper_Fighting/` as a standalone historical/reference copy. The project manifest points to `02-Current-Source/v0.4.0/reaper/`; do not add a second set of modules or dependencies to the copy.

### 2. Define one native interoperability seam

When a native Reaper host is implemented, expose a versioned C ABI at that seam:

- fixed-width integer fields, POD records, explicit byte lengths and opaque handles only;
- stable function names and versioned structs; no C++ classes, STL containers, exceptions, allocator internals or Reaper runtime objects across the boundary;
- explicit ownership and allocator rules; every returned buffer has one documented owner and release function;
- one normalized input packet per 60 Hz simulation tick and immutable output snapshots;
- stable error codes with context; no mixed pointer/errno/exception conventions;
- no shell execution, arbitrary filesystem paths, dynamic library discovery or implicit network access from gameplay calls.

A C17 shim may be used for ABI glue where it reduces compiler coupling. It is not a replacement implementation of the Reaper simulation. The ABI does not exist merely because this ADR describes it; implementation and conformance tests are still required.

### 3. Use dependencies selectively

- Keep existing CMake, C++20, Reaper modules, project manifests, replay tests, asset validators and platform host adapters.
- Keep libpng only on the existing native image path. Keep the existing atlas and frame/motion pipeline; extend it rather than introducing a second packer or animation runtime.
- Keep the current deterministic Reaper CPU policy for gameplay. Any ONNX/LLM assistant or analysis remains optional, offline and outside authoritative match decisions.
- Do not add audio middleware, DSP, synthesis, voice-chat or recording dependencies. Preserve the existing narrow soundtrack playback behavior only.
- Defer networking, TLS, cryptographic package signing, user-mod sandboxing, database persistence and binary schema frameworks until a concrete product feature requires them.
- Every future dependency must be source-pinned, license-audited, built statically for supported targets, feature-trimmed and covered by a reproducible build/test receipt. No dependency is added solely to match the 50-item count.

The complete per-tool disposition is machine-readable in [`Manifests/potreby-reaper-toolchain.v1.json`](../Manifests/potreby-reaper-toolchain.v1.json).

### 4. Preserve deterministic simulation

- The gameplay clock remains exactly 60 logical ticks per second.
- Wall-clock time, telemetry, renderer cadence, audio playback and external AI never advance or mutate gameplay state.
- Match decisions continue to use explicit input packets, integer timing and the existing Reaper simulation order.
- Existing replay format v1 and checksums remain unchanged. A future hash/serialization change requires a new version, compatibility tests and cross-runtime golden vectors.
- A checksum is a divergence diagnostic, not an authenticity or anti-cheat primitive.

### 5. Keep the 50-tool proposal as a capability catalog, not a dependency mandate

The catalog distinguishes existing capabilities, narrow conditional use, deferred options and explicit exclusions. The default is reuse:

- Existing C++/Reaper combat, CPU policy, replay, timing, animation, atlas and validation modules remain the first choice.
- Zig/Odin/Rust, SDL3/bgfx, ECS/navigation/CV stacks and separate animation frameworks are not introduced into the current path.
- GPU rendering, untrusted mods, online services, rich persistent saves and voice communication can reopen only the relevant deferred entries, not the whole stack.
- The audio/DSP cluster is excluded from this game project.

## Consequences

Positive:

- Reaper remains the one source of truth for its prototype gameplay rules.
- The native host can evolve through one stable, testable boundary without coupling to runtime internals.
- Existing C++20, CMake, assets, replay semantics and host adapters are preserved.
- Static linking, source provenance and license review remain explicit requirements without adding unused libraries.

Costs and obligations:

- The Reaper path remains a prototype until its runtime, native bridge and host integration are built and tested together.
- A versioned ABI, host conformance suite and deterministic cross-runtime replay fixtures must be implemented before native libraries are called from Reaper.
- Deferred technologies must be re-evaluated against measured requirements, not added speculatively.
- The existing tactical-versus-real-time product-canon conflict remains governed by ADR-0002.

## Adoption sequence

1. **Baseline (this change):** record the 50-tool disposition and freeze the Reaper/native-host boundary. No third-party runtime dependency is added.
2. **ABI proof:** implement the smallest C ABI header and native host conformance test after the supported Reaper runtime exposes a callable host interface.
3. **Replay proof:** run Reaper acceptance tests and cross-check golden input/replay vectors against the native host without changing the canonical product runtime.
4. **Capability additions:** adopt an individual deferred tool only alongside a concrete feature, benchmark, license record, static build recipe and regression test.
5. **Release gate:** verify clean builds and tests on each supported host; publish source SHA, dependency manifest and test evidence. Never infer a green build from documentation or a successful GitHub write.

## Implementation status

This change records policy and tool selection only. It does not add a native Reaper ABI, vendor libraries, replace CMake, port gameplay to Zig/Odin/Rust, or claim Reaper runtime tests have passed. Those remain separate implementation steps.

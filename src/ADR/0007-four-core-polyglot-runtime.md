# ADR-0007: Four-core polyglot runtime for Potreby

- Status: Accepted as the consolidated execution architecture
- Date: 2026-12-30
- Scope: Active Potreby native product, Reaper prototype, managed presentation and numeric tensor kernel
- Supersedes: the broad 50-tool adoption choices in ADR-0006 where they conflict with this four-core consolidation

## Context

The original 50-tool catalogue contained overlapping languages, engines, AI frameworks, renderers, animation systems, audio middleware and serialization libraries. The repository already has the important working pieces:

- C++20/CMake is the active native Potreby application and product runtime.
- Reaper source modules provide a separate deterministic gameplay prototype, fixed-tick/replay contracts and acceptance tests.
- C# already owns the managed presentation cue runtime and host adapter.
- Reaper includes a C17 TensorCompute static library with matrix multiplication, elementwise add, ReLU and bounded FP16/INT8/FP8 quantization.
- tools/polyglot_fabric.py already schedules independent repository-native tasks concurrently with dependency edges, argument arrays, shell disabled and a versioned JSON report.

Adding another general scheduler, a second game engine or every item in the 50-tool catalogue would duplicate those systems.

## Decision: four technology cores

### 1. C# / .NET 10 — managed control entrypoint and presentation

C# provides the user-facing four-core command, report validation and managed presentation. The existing PotrebyPresentationRuntime remains downstream of combat-confirmed impact events. It may emit animation, VFX, camera, audio and haptics cues; it must not detect hits, alter damage, advance simulation ticks or become a second combat authority.

The new command-line host is tools/polyglot-host/Potreby.PolyglotHost.csproj. It invokes the existing repository Polyglot Fabric rather than implementing another scheduler.

### 2. C++20 — canonical native product

C++20 remains the active native Potreby application and host. Existing CMake targets, Windows/Linux host adapters, combat modules, motion code, sprite manifests, asset validation and release gates remain authoritative. Zig, Odin, SDL3, bgfx and similar alternatives are not substituted into this lane.

### 3. Reaper — source-language gameplay prototype and contract

Reaper remains the owner of its .rpr modules, data tables, CPU policy, simulation clock and replay contract. The reference interpreter executes its acceptance tests. This lane is a separate prototype/conformance path; it does not silently replace the active C++20 match flow or make two gameplay engines authoritative at once.

Python is the reference runtime host for Reaper, not a fifth Potreby technology core.

### 4. C17 TensorCompute — bounded numeric kernel

Reuse integrated/Reaper/src/tensor_compute.c and its existing static CMake target. The current tested operations are:

- matrix multiplication for caller-owned row-major/strided tensor views;
- elementwise addition and ReLU;
- capacity, shape, aliasing and finite-value validation;
- deterministic FP16, symmetric INT8 and FP8 E4M3FN quantize/dequantize.

This is a numeric kernel, not an ONNX inference backend, an LLM runtime, a model trainer or a GPU compute engine. ONNX Runtime, GGML/llama.cpp and TensorFlow Lite Micro remain deferred until a model feature and target are approved.

## Polyglot concurrency contract

The four-core execution profile is Manifests/potreby-four-core-fabric.v1.json. The complete assignment of the original 50 technologies to the four cores is Manifests/potreby-four-core-stack.v1.json.

Run from the repository root:

~~~sh
dotnet run --project tools/polyglot-host/Potreby.PolyglotHost.csproj --configuration Release -- --self-test
dotnet run --project tools/polyglot-host/Potreby.PolyglotHost.csproj --configuration Release -- --dry-run
dotnet run --project tools/polyglot-host/Potreby.PolyglotHost.csproj --configuration Release -- --jobs 4
~~~

The existing fabric starts independent C++20, Reaper, C# and TensorCompute lanes together. Configure/build/test steps within each native lane are chained by DAG dependencies. The maximum default worker count is four. Every worker uses explicit argv, local process isolation and shell-disabled execution. JSON lane results are emitted through the existing vhs.polyglot-fabric.report.v1 contract.

This is concurrent verification and tooling, not simultaneous competing gameplay authorities. At runtime, one match still has one authoritative simulation path. The C++20 active product path and Reaper prototype are verified as separate lanes.

The process fabric is not a security sandbox; workers run with the current user's OS permissions. Only trusted repository commands may be executed.

## Disposition of the 50-tool catalogue

All 50 entries are recorded in the machine-readable stack manifest and assigned to exactly one of the four cores. Existing functionality is reused; overlapping alternatives are folded into current owners; technologies without a current product requirement are deferred or excluded. No external runtime dependency is added by this decision.

The 50-tool mapping deliberately distinguishes the C17 tensor kernel from ONNX/LLM inference and palette quantization from numeric tensor quantization. These capabilities are not interchangeable.

## Consequences

Positive:

- Four clear technology owners replace a 50-tool dependency catalogue.
- The existing generic Polyglot Fabric remains the only scheduler.
- C# offers one entrypoint while C++20, Reaper and TensorCompute keep their natural execution models.
- All four core lanes can be tested concurrently without sharing mutable gameplay state.
- Existing ABI, data, replay, platform and asset contracts remain intact.

Costs and obligations:

- C# host execution requires .NET 10, Python and the existing repository runner.
- Native lanes require their own CMake/compiler toolchains; Reaper tests require its Python reference runtime.
- TensorCompute currently provides low-level CPU tensor operations only.
- A lane is green only when its own command passes; missing required toolchains are failures, not successful tests.

## Verification status

The manifests and C# host contract are added in this change. The local editing environment does not contain the .NET SDK or the Reaper runtime, so no C# build, Reaper acceptance run or complete four-core execution is claimed here. The new GitHub workflow runs the self-test, manifest plan and four-core execution on an equipped runner.

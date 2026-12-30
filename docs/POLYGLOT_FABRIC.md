# Polyglot Fabric v1

Polyglot Fabric runs the repository's declared language/toolchain lanes concurrently while preserving each toolchain's own compiler, runtime, package manager, test runner and build outputs.

## Run

From the repository root:

~~~sh
python tools/polyglot_fabric.py --dry-run --json
python tools/polyglot_fabric.py --jobs 4
~~~

The first command validates the manifest and prints the execution plan without starting project commands. The second executes the plan with at most four concurrent lanes. Use `--jobs 1` for serial execution or `--timeout 2400` to raise the per-lane timeout cap.

## Potreby four-core profile

The 50-tool catalogue is consolidated into four technology cores:

1. **C# / .NET 10** — managed command entrypoint and presentation runtime.
2. **C++20** — canonical native Potreby application.
3. **Reaper** — separate deterministic .rpr prototype and acceptance contract.
4. **C17 TensorCompute** — existing allocation-free tensor arithmetic and FP16/INT8/FP8 quantization.

C# delegates scheduling to the existing Polyglot Fabric. It does not introduce another scheduler.

~~~sh
dotnet run --project tools/polyglot-host/Potreby.PolyglotHost.csproj --configuration Release -- --self-test
dotnet run --project tools/polyglot-host/Potreby.PolyglotHost.csproj --configuration Release -- --dry-run
dotnet run --project tools/polyglot-host/Potreby.PolyglotHost.csproj --configuration Release -- --jobs 4
~~~

The profile in `Manifests/potreby-four-core-fabric.v1.json` starts independent C++20, Reaper, C# and TensorCompute lanes concurrently. Configure/build/test steps inside each native lane remain ordered by dependency edges. The active C++20 product and Reaper prototype are tested separately; they are not simultaneous gameplay authorities. TensorCompute is a numeric kernel, not ONNX or LLM inference. See [ADR-0007](../ADR/0007-four-core-polyglot-runtime.md).

## Execution model

- Independent language lanes run at the same time; `depends_on` forms a DAG for ordered steps such as configure → build → test.
- Every command is an explicit argument array and runs with `shell=False`. No shell pipelines, command substitution or string evaluation are supported.
- `optional: true` lanes are reported as skipped when their native toolchain or declared local prerequisite is absent. Failed prerequisites block dependent lanes.
- Commands run inside this repository. Build directories are isolated under `build/polyglot-fabric/`.
- The runner does not install packages, update lockfiles, provision runtimes, mutate system settings or start automatically on import. Invoke it explicitly.
- The JSON report records each lane's language, command, status, exit code, duration and bounded output.

Polyglot Fabric is an orchestrator, not a universal interpreter: a language lane runs only when its native implementation and required local toolchain are actually present. Specification-only or incomplete language tracks are not promoted to executable status by being listed here.

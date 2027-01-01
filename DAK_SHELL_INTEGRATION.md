# DAK Shell integration contract

**Repository:** `Ivan-VHS/Potreby`
**Status:** scoped integration contract added on the DAK Shell cross-platform feature branch; runtime adapter acceptance remains tied to the evidence listed below.

## Contribution

**Role:** desktop-launch-and-input-regression-workload.

**Surface:** Native Linux game launch/resize/focus regression target for Mora.

## Exposed capability scope

- Launchable game manifest and supported host metadata
- Window resize, focus and controller-independent input smoke workload
- Deterministic gameplay smoke scenario references

**Platform scope:** Linux desktop.

**Authority model:** normal user process launched by host OS.

## Verification commands

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Explicit non-goals

- Potreby remains a separate game application
- No Android port is implied
- No game or graphics engine ownership transferred to DAK Shell

## Integration rule

DAK Shell consumes only a versioned public contract and a host adapter that has passed its own tests. This document does not claim that an unfinished adapter, platform port, runtime integration or release artifact already exists. Update this contract together with implementation and test evidence when the exposed scope changes.
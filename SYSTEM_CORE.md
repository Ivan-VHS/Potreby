# Potreby — System Core

**Canonical graph:** `.architecture/system-core.v1.json`  
**Schema:** `.architecture/system-core.v1.schema.json`  
**Validation:** `python tools/validate_system_core.py`

This repository is organized as a domain-owned modular monolith. The composition root coordinates the subsystems below; it does not reimplement their algorithms or absorb responsibilities owned by another project.

## Composition root

`composition` is the sole declared composition entrypoint. Every subsystem must be reachable through its dependency graph; cyclic dependencies are rejected.

## Owned subsystems

### `combat-domain`

Combat decisions, fixed-step simulation and match rules.

Sources: `02-Current-Source/v0.4.0/source/combat_engine_v1.cpp`, `02-Current-Source/v0.4.0/reaper/source/application_core.rpr`

Verification: `02-Current-Source/v0.4.0/tests/combat_engine_v1_tests.cpp`, `02-Current-Source/v0.4.0/reaper/tests/test_application_core.rpr`
### `native-application`

Input, rendering, audio host integration and native application lifecycle.

Sources: `02-Current-Source/v0.4.0/source/native_policy.cpp`, `Manifests/native-host-contract.v1.json`

Verification: `02-Current-Source/v0.4.0/tests/native_policy_tests.cpp`
### `presentation-bridge`

Managed presentation cues emitted only after authoritative combat events.

Sources: `Manifests/presentation-layers.v1.json`, `Manifests/potreby-four-core-fabric.v1.json`

Verification: `02-Current-Source/v0.4.0/tests/presentation_module_tests.cpp`
### `compute-and-replay`

Bounded tensor operations, replay identity and deterministic verification.

Sources: `Manifests/potreby-four-core-stack.v1.json`, `Manifests/potreby-reaper-toolchain.v1.json`

Verification: `02-Current-Source/v0.4.0/tests/replay_signature_tests.cpp`

## Lifecycle and evidence

Initial state: `cold`. Readiness is granted only after required dependencies complete their own initialization and verification. The validator checks module identity, dependency closure, cycle freedom, lifecycle references and the existence of every declared source and test file.

## Architecture authority

The system-core graph is the active source of subsystem ownership, dependency order, lifecycle and evidence references. Older numbered catalogues and rule registers are historical input, not independent backlogs or completion scores. A future capability belongs in the owning subsystem with a versioned contract and executable verification; it is not added as another top-level checklist item.

## Boundaries

- The composition root orchestrates owned modules; it does not duplicate their domain algorithms.
- Cross-repository capabilities are consumed through versioned contracts and explicit adapters, never shared mutable state.
- A declared capability is not evidence of execution, hardware access, safety, or production readiness.

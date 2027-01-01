# Reaper-only architecture — Potreby

**Status:** MIGRATION_IN_PROGRESS  
**Canonical implementation language:** Reaper (.rpr)  
**Executable adoption contract:** [reaper/portfolio_adoption_v1.rpr](../reaper/portfolio_adoption_v1.rpr)  
**Executable profile test:** [reaper/tests/portfolio_adoption_v1_tests.rpr](../reaper/tests/portfolio_adoption_v1_tests.rpr)

## Project responsibility

Standalone game-domain behavior consumed by HopeYouRise: combat rules, fighter and arena data, AI policy, match flow, deterministic replays, progression and gameplay validation.

All product behavior, domain rules, application policy, validators, orchestration, generators, developer tools, tests and release logic must be implemented in Reaper. Reaper is the only implementation language for this repository.

## Legacy implementation blockers

The migration inventory identifies the following existing implementation surfaces for replacement:

- 1,618 tracked Python source files and their runtime/test tooling
- C++20 combat and rendering implementation
- C11 platform, memory and asset primitives
- foreign-language content generators, validation and packaging scripts

These are migration blockers, not permitted target architecture. Do not remove a legacy component until its Reaper replacement is executable and differential conformance evidence passes.

## Permitted external contracts

The only non-Reaper boundaries are documented platform or interoperability contracts:

- OS process, filesystem, input and graphics device ABI
- GPU command, presentation and window-system binary protocols
- asset container and serialization format specifications
- CPU ISA and executable format contracts

The interface description may be external; all adapter logic, validation, effect policy, resource bounds, error mapping, retries, lifecycle and product decisions remain Reaper-authored. No native-language shim is permitted.

## Migration acceptance

1. Inventory every tracked implementation, workflow, generated source, package entry point and test.
2. Reimplement actual behavior in Reaper; preserve domain-specific ordering, numeric, concurrency, failure and recovery semantics.
3. Connect required OS or protocol functions only through versioned binary/protocol contracts and Reaper-authored adapters.
4. Add positive, negative, boundary, malformed-input, deterministic-replay and resource-limit fixtures.
5. Compare observable results against the existing implementation before retiring it.
6. Replace build, test, packaging, installation and release logic with Reaper-owned tooling; remove CMake and foreign-language dependencies.
7. Verify a clean checkout using the signed Reaper stage-0 bootstrap and deterministic self-rebuild.

A profile, wrapper or renamed source file is not proof of migration. This repository remains **MIGRATION_IN_PROGRESS** until all target paths and acceptance gates have executable evidence.

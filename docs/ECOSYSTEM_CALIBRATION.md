# Potreby — ecosystem calibration and ownership map

**Calibration date:** 2026-12-25  
**Target:** `Ivan-VHS/Potreby`  
**Baseline:** `main` at `ba95ff70437e05be2639970550b89cc53a30b841a770283575ece01f85e95ba4`

This is a bounded integration record for the eight other repositories visible in the connected GitHub account. It transfers engineering mechanisms and contracts that improve Potreby; it does **not** copy whole repositories, foreign runtimes, product-specific modules, or unsupported feature claims into the game.

## Cross-repository calibration

| Source | Owned domain and modules reviewed | What Potreby adopts | What stays outside Potreby |
|---|---|---|---|
| **Reaper** — `391214316bf76234b00a1aa2ac71b7913b0f0bae` | Language/compiler graph: frontend, resolver/type/effect model, FlowIR, verifier, lowering, target/ABI packs, diagnostics, Studio/LSP/DAP/CLI; remediation workflow | Versioned source/runtime boundary, root-cause regression discipline, explicit capability and target contracts, end-to-end failure/recovery checks | Reaper grammar, compiler, native C17 backend, package runtime and Studio implementation. Potreby's `.rpr` gameplay sources remain source contracts, not a second compiler embedded in the C++ host. |
| **Pytyliki** — `67716f74b6be94cf1ba1ea67727cc602e77b9fd9` | Atlas, Probe, Gauge, Runbook, Receipt and Compare: hardware snapshot, bounded measurements, typed units, monotonic timing, repetitions, affinity, rejected samples and statistical comparability | Calibrated build evidence, machine/compiler/platform metadata, bounded resource checks, repeatable test plans, explicit inconclusive/unknown states | CPU discovery, ISA/cache probing, processor-placement controls and benchmark implementation. Potreby does not infer hardware capabilities from game timings or claim unmeasured performance. |
| **OPlague** — `46a251d8a329eee1c6f991778b1b7bfe82f02ea7` | Device Graph, Package Lens, Match Desk, Driver Plan, Privilege Broker, Recovery Point, Change Receipt; AppGuard bounded checks and secret-free audit | Fail-closed path/size/member validation, no links or special files in release archives, audit-friendly release evidence, safe staging and rollback expectations | Device mutation, driver lifecycle, privileged broker, Windows PnP inspection and device IOCTL surfaces. A game installer remains an unprivileged user-space operation. |
| **VentuSample** — `88f834906d297e5b830a51a86a06354b66434487` | Crate, Chop Desk, Pocket Engine, Tone Lab, Route Graph, Print Engine, Meter Room and Session Receipt; portable/desktop/sanitized CMake presets; release provenance | A separate ASan/UBSan configuration, deterministic package metadata, manifest/checksum verification and reproducible build inputs | All audio production, DSP, routing, synthesis, DAW, plug-in and sample-generation modules. Potreby's project policy keeps audio-production modules out; this calibration does not add audio to the game package. |
| **DAK / Duck** — `bc7f9206204c2297cc4837d3d556d72e063ce5ca` | DuckBoot, Duck kernel, DABI64, Capability Ledger, Device Fabric, Service Yard, Mora, DuckBridge and app manifests; separate C17 game-engine integration workflow | Explicit `Potreby` Games app contract, package-contained executable, fixed arguments, user-initiated launch, per-user data and no shell/elevation | Kernel, compositor, system services, privileged device access, DABI64 and DAK's separate C17 integration target. Linux/X11 host success is not Duck kernel certification. |
| **Kaskad** — `91262ebf2fd4eaea3e0a260253cbe5ae4853655d` | Exact integer/rational foundations, explicit float/rounding, dimensions/units, versioned PRNG/serialization, reference vectors, boundary/property/differential tests | Calibration rules: no silent assumptions, version and seed metadata, boundary regression tests, correctness before performance claims, preserve exact source revision | K3 radix and mathematics implementation, proof claims, Kaskad Workbench and domain data. No unrelated numeric system is introduced into game logic. |
| **SAM** — `6e2a9da949c7ad9bb6a3a8b48ef68d751c6126b7ae360665e9917110b9be903a` | Intake, normalized checks/reviews, pure Merge Gate, Change Graph, Queue Planner, GitHub Actuator, Decision Receipt and conformance corpus | Release promotion is evidence-gated: missing/failed/pending evidence blocks publication; package creation, validation and publication are distinct phases | SAM merge engine, queue database, merge policy and GitHub actuator. This change does not change branch protection, auto-merge settings or merge PRs automatically. |
| **Kungen** — `5af332c4eb4772bd101c7bd3aa3643287956e5c6a43e8e7427b6133c325e5ea9` | Versioned curriculum records, canonical knowledge graph, provenance, completeness verifier, documentation/publication/governance checks | Canonical manifest documentation, source revision traceability, reproducible inventory and clear “implemented / not claimed” release statements | Karate curriculum, kata, bunkai, Kihon, Renkei, Kuse and other training-domain content. Only the documentation/provenance technique is reusable. |

## Shared release gates

1. **One product target.** The repository-root CMake project continues to build the canonical C++20/X11 host. Reaper source, DAK contracts and archived snapshots are not silently compiled into extra products.
2. **Explicit target.** The current distributable is Linux x86_64 only. A different OS or architecture requires its own native build, smoke test and package evidence.
3. **Fail closed.** An absent executable, unexpected archive member, path traversal, symlink, device node, wrong ELF architecture, missing documentation or checksum mismatch blocks release.
4. **Test the installed bytes.** The executable copied to the release directory must match the executable inside the TGZ; the packaged executable must pass its headless CLI/self-test.
5. **Reproducible provenance.** The release manifest records tag/ref, exact source commit, version, platform, CMake/compiler identity, source timestamp, sizes and SHA-256 digests.
6. **No false feature claims.** The release remains a host prototype. It does not claim online PvP, rollback netcode, production animation, Windows/macOS builds, or Duck kernel certification.
7. **Asset boundary.** Historical/candidate artwork and audio source libraries are not added to the runtime archive until separate rights and runtime-admission reviews pass.

## Calibration decision

The shared engineering bar is applied to the release path, CI, verification tests and documentation only. Domain-specific code remains in its owning repository. Revisit the source SHAs when the integration contract is intentionally recalibrated against newer main branches.

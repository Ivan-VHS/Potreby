# Potreby ecosystem calibration v1

**Audit date:** 2026-12-25  
**Target:** `Ivan-VHS/Potreby` (`main`)  
**Purpose:** define which capabilities from the other accessible Ivan-VHS repositories may safely support Potreby, and which must remain outside its product/build boundary.

## 1. Canonical Potreby contract

The root CMake project builds exactly one default product: the native C++20/X11 game in `02-Current-Source/v0.4.0`. The versioned project data declares 14 fighters, 9 arenas, Reaper as the canonical 60 Hz simulation language, and C++20/X11 as the current host prototype. The current public release target is Linux x86_64 only.

The checked-in content policy is authoritative for this calibration:

- no unapproved roster entries or workbook placeholders as game content;
- no audio-production modules or runtime-audio claim;
- no online-PvP claim;
- no final-sprite-animation claim.

A passing native build proves only the native targets and checks that it runs. It does not certify the Duck host integration, full Reaper/native parity, Windows/macOS packages, online play, or final art.

## 2. Repository-by-repository adoption map

| Source repository | Verified source revision (`main`) | Useful Potreby contribution | Adoption boundary |
|---|---|---|---|
| Reaper | `391214316bf76234b00a1aa2ac71b7913b0f0bae` | Canonical `.rpr` language/runtime, deterministic 60 Hz combat policy, semantic contracts and conformance fixtures. | Keep Reaper as the policy/semantic owner. Native C++ remains a host implementation until differential fixtures prove parity. The current Potreby contract workflow pins `31f988b953bc26476ff14046a2ee24aee13dd3ea`; do not silently move that pin to `main` without rerunning every Potreby fixture. |
| DAK | `bc7f9206204c2297cc4837d3d556d72e063ce5ca` | Duck host, shared game-engine entities/transforms, C17 combat adapter boundary, Mora/Illidia discovery surfaces and user-consent model. | The checked-in DAK integration manifest is still partial: native process launch and renderer are not implemented; audio is intent-only; online services are not implemented. Its sample combat slice uses eight archetypes (Arven, Neris, Mael, Droma, Siven, Orna, Rauk, Tessa), which do not match the canonical 14-fighter Potreby roster. Treat it as an isolated adapter prototype, not a drop-in runtime or release dependency. |
| Pytyliki | `67716f74b6be94cf1ba1ea67727cc602e77b9fd9` | Potential native host/device adapters, bounded C11 utilities, path-policy and diagnostics patterns, accessibility and hardware evidence. | Its 512-entry backend function catalog explicitly marks entries as candidates, not callable or shipped APIs. Consume only a specific, implemented adapter after ABI, capability and host tests; do not import the catalogue as a runtime dependency. |
| OPlague | `46a251d8a329eee1c6f991778b1b7bfe82f02ea7` | Read-only package inspection, bounded archive validation, security evidence and reversible-operation discipline. | OPlague is a local Windows device/driver workbench, not a game runtime. Reuse validation principles only; no driver installation, privileged device operations or Windows-only code is pulled into the Linux game package. |
| VentuSample | `88f834906d297e5b830a51a86a06354b66434487` | Offline audio/sample tooling exists as a separate product capability. | Explicitly excluded from Potreby's runtime and release payload by the Potreby project content policy. No audio modules, libraries, generated samples or runtime audio claims are added here. |
| Kaskad | `91262ebf2fd4eaea3e0a260253cbe5ae4853655d` | Mathematical rigor: explicit domains, invariants, termination arguments, boundary cases, counterexamples and provenance. | Apply those standards to game algorithms and validation claims when relevant. Kaskad's K3 radix-1000 arithmetic and research corpus are not a game dependency and must not be mixed into combat balance or simulation without a separately justified model. |
| SAM | `6e2a9da949c7ad9bb6a3a8b48ef68d751c6126b7ae360665e9917110b9be903a` | Fail-closed CI/release gates, explicit run reports, deterministic seeds, frame-time percentiles and versioned native ABI patterns. | Adopt the evidence discipline for release qualification. Do not add SAM's C# runtime to the Potreby executable. Frame-budget status remains unclaimed until Potreby has a seeded benchmark and measured P95/P99 data. |
| Kungen | `5af332c4eb4772bd101c7bd3aa3643287956e5c6a43e8e7427b6133c325e5ea9` | Separate educational material, technique catalogues, progressive training and explicit practice/safety boundaries. | Kungen is a karate education product, not a game engine or source of Potreby game content. Do not copy its authored techniques, forms, names or curriculum into the game. Product-specific training content remains separately authored and reviewed. |

## 3. Current integration seams and mismatches

1. **Reaper reference runtime:** `.github/workflows/reaper-contracts.yml` checks source and fixtures against a pinned Reaper commit. The pin is a deliberate reproducibility boundary; an upgrade is a compatibility change, not a routine floating dependency update.
2. **Duck host adapter:** `03-DAK-Integration/` has versioned application/combat contracts and C17 sources. The declared combat roster and maturity differ from Potreby's canonical product; a future adapter needs an explicit roster mapping or a reviewed product decision, plus ABI and behavior parity tests.
3. **Native release:** the current CMake graph does not build the DAK C17 integration or the full Reaper runtime. The release must not claim that those surfaces are certified merely because the X11 executable passes CTest.
4. **Audio:** audio is intentionally out of scope for this release. A separate audio project or an open feature branch does not override the checked-in Potreby content policy.
5. **Performance:** 60 Hz is a simulation contract, not proof that a particular host sustains a 16.67 ms frame budget. Record deterministic seeds and measured P95/P99 before publishing performance claims.

## 4. Calibration rules

- Integrate capabilities through narrow, versioned contracts; do not flatten whole repositories into Potreby.
- Record the exact upstream commit for every external source snapshot or pinned runtime.
- Preserve native source language, ABI, runtime, license and security ownership in the owning repository.
- Classify a capability as `implemented`, `partial`, `planned` or `not_applicable`; only tests or operational evidence can promote it to `implemented`.
- A release artifact must be architecture-checked, package-content-checked and cryptographically checked before publication. The CPack TGZ root directory is a packaging wrapper, not an extra product file; verify the exact install paths beneath that root.
- Never infer game readiness, renderer/audio availability, online play or platform support from repository size, a roadmap or a source-only prototype.

## 5. Open work not silently promoted to release scope

At audit time, the repository had open pull requests for a deterministic/reference core and expanded verification (#23), a new eight-cell runtime and SDL2 audio work (#24), Reaper data/combat migrations (#26 and #27), and presentation changes (#28 and #30). These branches are not part of `main` until merged. Their content must be reviewed against the product contract above; in particular, the audio branch must not be folded into this audio-free release target by automation.

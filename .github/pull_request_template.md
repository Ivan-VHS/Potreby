## Change summary

Describe the user-visible or engineering change in a few sentences.

## Combat / replay behavior affected

Describe any affected combat, replay, deterministic simulation or roster contracts. Write `Not applicable` when unrelated.

## Scope and risk

- [ ] One focused change with a clear owner and rollback path.
- [ ] No generated build output, local credentials or unrelated files.
- [ ] Public contracts, manifests and documentation are updated where needed.

## Verification

- [ ] The Potreby Fast Gate passes for the current commit.
- [ ] Relevant specialized checks pass (Reaper, UI, browser, security, asset or release checks).
- [ ] Clean CMake configure/build and CTest were run locally when the fast gate is not yet available.
- [ ] Any skipped check or known limitation is explained below.

## Merge policy

- Add `automerge` only for small, reversible changes after reviewing the diff.
- Add `full-ci` for release, toolchain, build-system, broad data/asset, or other high-risk changes.
- Do not add `automerge` to release, migration, dependency, security-policy or destructive changes without explicit review.

## Compatibility and known limitations


## Change summary

## Product behavior affected

## Verification
- [ ] Build
- [ ] Unit / integration tests
- [ ] Accessibility / visual tests where applicable

## UI / design review (required for visible UI changes)
**Affected screen(s):**
**Design reference / direction:**
**UI tests and CI evidence:**
**Running application screenshot:** attach an actual screenshot of the changed screen/state (not only a mockup).

<!-- DESIGN_REVIEW_CHECKLIST:START -->
- [ ] **DR-01 Contrast and semantic color:** content remains legible; status is not color-only.
- [ ] **DR-02 Visual hierarchy and noise:** clear task hierarchy; no button-wall or oversized empty panels.
- [ ] **DR-03 Typography and localization:** text, numeric alignment, long labels and zoom remain usable.
- [ ] **DR-04 Interaction and accessibility:** controls work; keyboard order and visible focus are correct.
- [ ] **DR-05 Product states and recovery:** loading, empty, error, disabled and success states are handled.
- [ ] **DR-06 Motion:** motion is optional, brief and reduced-motion safe.
- [ ] **DR-07 Responsive and performance:** compact/wide, DPI and window/viewport resizing are checked.
- [ ] **DR-08 Evidence and trust:** running-app screenshot, tests, privacy and content provenance are reviewed.
<!-- DESIGN_REVIEW_CHECKLIST:END -->

See [DESIGN_REVIEW.md](../DESIGN_REVIEW.md) and [UI_NON_REGRESSION_POLICY_V1.md](../docs/UI_NON_REGRESSION_POLICY_V1.md).

**Independent reviewer:** for visible UI changes, require an APPROVED review from someone other than the PR author on the current PR head commit. Approvals on earlier commits do not count.

## Ivan-VHS / Infernal Systems review

- [ ] The shared IVAN_VHS_STYLE_MANIFESTO.md and repository SYSTEM_CONTEXT.prompt were followed.
- [ ] Existing subsystem owners and contracts were reused before proposing new modules or parallel implementations.
- [ ] Local architecture, safety, security, license, API/ABI and resource-bound contracts remain intact.
- [ ] Side effects, failure paths, determinism and maturity claims are explicit and supported by evidence.
- [ ] Tests and documentation are synchronized with the affected behavior.
- [ ] User-facing changes preserve hierarchy, contrast, accessibility and the repository's design tokens.
- [ ] No secrets, biometric details or unrelated personal data were added.

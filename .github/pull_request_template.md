## Change summary

## Combat / replay behavior affected

## Verification
- [ ] Clean CMake configure and build
- [ ] CTest
- [ ] Replay smoke / diff (when relevant)
- [ ] Resource validators (when relevant)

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

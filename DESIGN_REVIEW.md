# Design Review Standard

**Status:** mandatory for all user-facing UI changes.

A UI PR must be reviewed for visual hierarchy, typography, contrast, spacing, responsive behavior, keyboard navigation, visible focus, real control behavior, empty/loading/error/success states, reduced motion and recovery paths.

## Merge blockers

Reject a change when the screen has no clear task hierarchy, uses a wall of equally weighted buttons, wastes most of the work area on empty panels, clips or truncates data, uses inconsistent colors or typography, includes inert/fake controls, reports fabricated progress, hides status in color alone, ignores keyboard/focus behavior, or has no screenshot of the running application.

A sketch or static mockup is not proof that the shipped UI works.

## Required PR review

The PR template contains the eight stable DR-01…DR-08 attestations. For every visible UI source, theme/token or visual-asset change:

- check all eight items in the marked checklist block;
- attach a screenshot of the running application showing the changed screen/state, or add the screenshot under a `screenshots/` directory;
- link the actual UI/build/accessibility/visual test result;
- state the affected screens and design reference.

Deletion-only UI cleanup and non-visual policy/documentation changes do not require a new screenshot.

The automated `design-review-gate` runs `.github/scripts/ui_quality_gate.py`. It fails closed on the retired Pytyliki workstation paths and fingerprints, and rejects visible UI changes without review attestations and screenshot evidence.

See [UI_NON_REGRESSION_POLICY_V1.md](docs/UI_NON_REGRESSION_POLICY_V1.md) for the detailed visual quality floor and merge policy.

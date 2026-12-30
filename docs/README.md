# docs — Potreby

> Architecture notes, specifications, decisions, developer and user guides, release notes, and evidence records.

**Project:** Potreby fighting-game content, runtime, assets, and integration work.

## How this area is used

This is one of the five standard entry areas for **Potreby**: `docs/`, `src/`, `tests/`, `examples/`, and `tools/`. Existing nested folders and established project-specific paths remain authoritative.

## Working rules

- Keep one authoritative document for each contract or decision and link to it instead of copying it.
- State scope, status, and revision date in documents that define behavior.
- Link implementation and tests when documenting a feature.

## Navigation

- Start with the [repository overview](../README.md).\n- See the [root architecture](../ARCHITECTURE.md) for the single combat-simulation owner and the eight-cell game flow.
- Follow existing module-level READMEs and contracts for component-specific guidance.
- Keep this index current when the area gains a new major component.


## Documentation quality profile

- [Repository documentation profile](DOCUMENTATION_PROFILE_V1.md) — this project's minimum context, technical details, evidence and useful-visual rules for independently readable pages.
- [Shared documentation standard v1.3](https://github.com/Ivan-VHS/DAK/blob/docs/standalone-visual-documentation-v1/docs/UNIFIED_DOCUMENTATION_STANDARD.md) — common document roles, self-containment, technical preservation and visual-information acceptance.


## Implemented runtime inspection

- [Procedural combat debug snapshot v1](../02-Current-Source/v0.4.0/docs/PROCEDURAL_COMBAT_DEBUG_SNAPSHOT_V1.md) — read-only 60 Hz / 15-phase round state, selected actions, attack timing and live collision geometry for Training/replay inspection.

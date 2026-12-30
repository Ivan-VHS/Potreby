# Potreby — Documentation Profile v1

> **Purpose:** make every Potreby game-design, gameplay, engine, asset and integration document independently understandable without changing the canonical round-planning combat system.
>
> **Role:** repository-specific editorial profile. The shared normative rules live in [Ivan-VHS Unified Documentation and Semantics Standard v1.3](https://github.com/Ivan-VHS/DAK/blob/docs/standalone-visual-documentation-v1/docs/UNIFIED_DOCUMENTATION_STANDARD.md).

## Reader context

Potreby is a native 2D arcade fighting game with a round-based tactical planning model and automatic procedural combat simulation. Every page must identify whether it describes game rules, fighter content, simulation timing, input/UI, rendering/assets, native platform host or release tooling.

## Canonical combat rules that documentation must preserve

- Before each round, both players fill **exactly eight action cells**.
- Each cell selects exactly one of three actions: **Hand**, **Foot** or **Guard**.
- Only after both plans are committed does the game run the fully procedural automatic round simulation.
- Do not replace this model with real-time WASD/button combat, extra action slots or a hidden fourth action.
- Preserve the fixed 60 Hz simulation timing contract wherever timing is discussed.
- Signature routes and low-health desperation routes reuse the same Hand/Foot/Guard plan; they do not add cells or buttons.
- State the current roster count, reserved slots and asset maturity as recorded by the authoritative roster data; do not infer selectable fighters from an asset directory.

## Facts every relevant page must keep explicit

- Separate player planning, plan validation, round resolution, scoring and match progression.
- Distinguish authored fighter data, animation/pose references, procedural pose generation and rendered output.
- Preserve deterministic inputs, ordering, timing, tie-breaks and seeded variation wherever the simulation depends on them.
- Document platform-specific native hosts separately while naming the shared C++20 gameplay core.
- Label concept art, sprite atlases, procedural previews and verified in-game captures distinctly.
- Treat networking, rollback, spectators and other unimplemented features as explicit non-goals unless current source proves otherwise.

## Recommended visual treatment

| Document subject | Useful visual |
|---|---|
| Round loop | Plan 8 cells → validate both plans → automatic simulation → score → next round. |
| Action rules | Eight-cell table showing Hand / Foot / Guard as the only legal choices. |
| Match progression | State diagram for round wins and match completion. |
| Fighter/roster | Roster table with selection and asset-maturity fields. |
| Simulation | Timeline/sequence diagram showing the 60 Hz resolution boundary. |

## Self-contained page pattern

1. At a glance: rule/system, player-facing purpose and implementation status.
2. Definitions: round, plan, cell, action, route, fighter and match state.
3. Rules: exact legal values, order, timing and invariants.
4. Worked example: valid eight-cell plans and an expected resolution explanation.
5. Edge cases: invalid plan, simultaneous choices, tie or interrupted simulation.
6. Platform and evidence: native host, tests, resource maturity and known exclusions.

## Acceptance

- [ ] The eight-cell, three-action, automatic-simulation model is unchanged.
- [ ] No document introduces real-time combat controls as the canonical mechanic.
- [ ] Timing, determinism, scoring, roster counts and match rules agree with source and tests.
- [ ] Visuals explain the planning/simulation cycle rather than suggesting a different game.
- [ ] Art assets are not presented as proof that corresponding animations are implemented.

# Potreby — Application Modularization v1

**Product boundary:** Native Linux tactical fighting game  
**Portfolio task:** `2027-01-01-application-modularization`  
**Status:** canonical target map created; source migration is not yet claimed complete.

## User-facing product

Keep the complete Potreby experience intact. The canonical entry points are: run-potreby.sh; CMake native game executable. Internal modules are ownership boundaries within the product, not separately installed micro-apps.

## Canonical module ownership

| Module | Responsibility | Owns | Contract |
|---|---|---|---|
| `game-shell` | Own complete player-facing startup, menus, configuration, fighter/arena selection and navigation. | application navigation, menu flow, game session state | game application API |
| `combat-simulation` | Own deterministic 60 Hz tactical combat resolution, eight-action plans and authoritative hit/guard/clash/stun rules. | round plan, combat state, combat events | simulation API |
| `fighter-arena-content` | Own game-specific roster, arena definitions, balance parameters, visual identity and source assets. | fighter definitions, arena definitions, content IDs | game content schema |
| `presentation-animation` | Own sprite/pose presentation, animation timing and visual mapping without becoming combat authority. | pose atlas, animation state, presentation mapping | presentation asset contract |
| `input-accessibility` | Own player input mapping, controller/keyboard/touch abstraction and accessibility preferences at the game layer. | game action bindings, input preferences | game input API |
| `save-replay` | Own game-side save, match history and replay consumer behavior while consuming HopeYouRise engine primitives through public contracts. | save records, match history, replay references | engine consumer contract |

Implementation roots currently identified: `src/`, `data/`, `assets/`, `tests/`. Machine-readable ownership is in `config/application-modules.v1.json`.

## Canonical data and compatibility

- Public APIs, ABI, schemas and stable identifiers remain canonical under their existing owners.
- Native game, simulation, content and resource-loading API contracts remain canonical in the game code and versioned content formats.
- Fighter/arena definitions, combat parameters, pose atlases, portrait atlases and game content remain canonical game-owned data; they are not moved into HopeYouRise.
- Player controls, roster, accessibility and gameplay preferences use one game settings source; fighter balance and authored content are not user settings.
- Match plans, round outcomes, saved settings, selected fighters/arenas and replay-compatible match history remain preserved by stable versioned records.
- Game build revision, content/asset hashes, simulation tick rate, rules version and input-plan version remain bound to saved match receipts.
- Legacy names are not guessed or deleted in the inventory phase. Discover actual entry points/callers before declaring an alias.
- Every discovered old path becomes a temporary thin facade to its canonical owner; no facade may duplicate data stores or business logic.

## Migration and cleanup

1. Inventory existing files, callers, data stores, settings, serialized formats, generators and launch paths.
2. Consolidate proven duplicate responsibility behind one canonical module API.
3. Route old launch/import/command names through temporary compatibility facades; migrate callers incrementally.
4. Verify parity across normal, boundary, failure, persistence, restart and recovery cases.
5. Delete superseded implementations only after no callers remain, consumer migration is complete, backups/rollback are tested, and builds/CI/docs/packages are updated.

No source code, assets, user data, settings, project history or supported workflows are deleted in this phase. See the [portfolio modularization standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/APPLICATION_MODULARIZATION_PORTFOLIO_STANDARD_V1.md) and [manifest schema](https://github.com/Ivan-VHS/Reaper/blob/main/schemas/application-modules.v1.schema.json).

## Existing local task-path compatibility

This repository's current local portfolio workflow still consumes `config/.portfolio/task.json`. It is retained as a temporary compatibility mirror of the canonical root `.portfolio/task.json`; its pre-migration content is archived under `config/.portfolio/history/`. Remove this path only after the workflow and all callers migrate and CI verifies the root path exclusively.

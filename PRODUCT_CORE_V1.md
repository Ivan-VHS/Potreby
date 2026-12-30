# Potreby — Commit-Then-Resolve Tactical Combat

**Document type:** Product Core contract v1  
**Status:** Architecture target for the existing Linux C++20 prototype. Roster and animation maturity remain as stated in the project README.

## Signature feature

Potreby's defining feature is a **simultaneous eight-cell combat plan**. Each side commits to exactly eight ordered Hand, Foot or Guard actions; once both plans are locked, one deterministic 60 Hz simulation resolves the round.

## Canonical gameplay flow

1. Select a fighter and arena from the versioned content catalog.
2. Validate each side's fighter state and available content.
3. Collect exactly eight ordered Hand / Foot / Guard cells per side.
4. Lock both plans; reject incomplete, overlong or invalid plans.
5. Resolve the full round in the deterministic simulation without accepting manual movement or attacks.
6. Publish the resulting state, events and round outcome to the presentation layer.
7. Return to planning for the next round.

## One simulation core

- **Combat model:** owns fighter state, action semantics, timing, collision/interaction rules and round resolution.
- **Plan validator:** owns the eight-slot invariant and legal action combinations.
- **Content catalog:** owns fighter, arena and resource manifests with stable identifiers.
- **Presentation layer:** displays the canonical simulation state and events; it does not decide hit outcomes or mutate combat rules.
- **Asset pipeline:** assembles and validates sprites/poses against the content manifests without becoming a second gameplay database.

## Integration rules

- The simulation core is the sole authority for combat outcomes.
- Both sides use the same plan schema and validation rules.
- The eight ordered cells remain the defining gameplay mechanic; do not create a second real-time control system during round resolution.
- Keep roster identity, animation coverage and playable status as separate fields.
- A reserved or incomplete roster entry must not become selectable by presentation fallback.
- Use deterministic fixtures to compare round outcomes across builds and supported hosts.
- Keep optional soundtrack playback as a platform integration, not a duplicate audio-production engine.

## Acceptance gates

- Plans with fewer or more than eight cells are rejected before locking.
- Invalid action tokens and unavailable fighters/arenas fail with actionable diagnostics.
- The same initial state and locked plans produce the same simulation result within the supported deterministic scope.
- Rendering and asset fallbacks cannot change combat state.
- Roster metadata, pose-atlas coverage and selectability are validated independently.
- Round resolution accepts no direct attack/movement input once plans are locked.

## Product boundary

Potreby is a native Linux x86_64 tactical fighting-game prototype. The catalog's roster count does not imply complete animation coverage, and the current project does not claim online PvP, rollback networking, spectator mode or Windows/macOS support.

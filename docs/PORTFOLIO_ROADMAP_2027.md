# Potreby — Portfolio Roadmap 2027

**Task:** 2027-01-01-portfolio-roadmap-auto-realization
**Role:** Standalone consuming fighting-game application; not the HopeYouRise engine.

## Baseline
The current repository README describes a native Linux tactical fighting prototype: eight ordered Hand/Foot/Guard cells, deterministic exchange resolution, a 29-fighter catalogue with one reserved slot, nine arenas and ongoing animation work. Older Library material documents an earlier Ivan/Mora Reaper combat slice. Treat that material as historical/legacy input, not as authority to replace the current roster or mode.

## Stages
1. **P0 — Canonical product reconciliation.** Reconcile current source, asset manifests, active mode, roster IDs, nine arenas and historical prototypes. Gate: one versioned product manifest and no contradictory source-of-truth claims.
2. **P1 — Gameplay correctness.** Harden round planning, input validation, combat transitions, collision/hit resolution and deterministic result generation. Gate: positive, negative, boundary and replay regression suite.
3. **P2 — Engine integration.** Evaluate HopeYouRise as the reusable runtime provider through a versioned adapter; retain Potreby-owned game rules, roster and balance. Gate: parity tests and no duplicate ECS/runtime hidden in the game.
4. **P3 — Presentation pipeline.** Complete fighter animation, arena layers, effects, camera, palette/atlas checks and HUD states. Gate: frame/asset validation and captured visual regressions tied to a build.
5. **P4 — Persistence and modes.** Version save data, arcade route, training/versus flow and replay capture. Gate: migration, corruption recovery and deterministic replays.
6. **P5 — Release readiness.** Performance at target frame rate, accessibility, licensing/originality review and Linux package/install verification. Gate: platform-specific build and smoke evidence.

## First slice
Reconcile current repo with the historical Library roadmap; identify exact active game entry points; run documented CMake/CTest and Reaper validators; record gaps without promoting old prototype status.

## Cross-repository boundaries
HopeYouRise owns reusable engine runtime. Reaper owns policy and deterministic game-contract validation. DAK owns OS session/input/window services. VentuSample alone owns audio production/runtime. Noi is for media review.

## Completion
Potreby remains a separate game. Do not replace the current tactical design with legacy Ivan/Mora combat or claim renderer, controller, audio or online features without end-to-end evidence.
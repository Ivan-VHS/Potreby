# Potreby — Application Core & UI Reachability Map

## Product boundary

**One product:** Potreby Fighting Game.  
**Canonical source candidate:** `Potreby/02-Current-Source/v0.4.0`, which must be qualified against the active build and tests before shell migration.  
**Domain core:** deterministic C++20 combat/session runtime.  
**UI target:** native game client; SDL3 is proposed, not yet validated as the active renderer.

## Application kernel

The game application kernel owns boot/session lifecycle, asset and roster registries, input mapping, command routing, match state, deterministic simulation scheduling, replay capture, accessibility/settings and diagnostics. Simulation rules stay separate from presentation code inside the same process.

## Game UI map

| Module | Main UI destination | Required reachable actions |
|---|---|---|
| Front Door | Main Menu | Start match, training, replay, settings and exit |
| Fighter Registry | Roster | Browse/select fighters and inspect supported moves |
| Arena Registry | Arena Select | Preview/select arenas and validate required assets |
| Round Planner | Combat Planner | Fill exactly **8 action slots** per player; each slot is punch, kick or defense |
| Match Simulation | Fight | Run the fully automatic deterministic round simulation and display outcomes |
| Combat HUD | Match HUD | Show round state, fighter state and result feedback |
| Training | Training Lab | Inspect rules, practice round plans and review outcomes |
| Replay | Replay Desk | Load, inspect and replay deterministic match records |
| Settings / Input | Controls | Configure keyboard/gamepad, accessibility and display options |

## Canonical combat invariant

Before each round, both players fill exactly eight slots, choosing one of three actions for every slot: hand strike, kick or defense. The round is then resolved by the procedural automatic simulation. Do not replace this with real-time WASD/button combat.

## Native and asset rules

Keep the shipping interface in the native game renderer. Dear ImGui, if retained, is developer diagnostics only. Preserve the documented 60 Hz simulation contract independently from display refresh, roster IDs, sprite-atlas mapping and fallback behavior. Audio playback integrates through VentuSample manifests; Potreby must not grow a second audio engine.

## Completion gate

Qualify the active v0.4.0 source and real build target first. Then map every implemented game/session API and asset-manifest operation to a game screen, menu or controller action. Require deterministic replay parity before/after UI changes, roster/atlas validation, missing-frame fallbacks, controller disconnect tests and a verified packaged game build.
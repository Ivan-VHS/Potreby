# Potreby — production readiness and release gates

**Snapshot date:** 2027-01-01  
**Current classification:** pre-production prototype — not a production release candidate.

This is the authoritative delivery checklist. A roadmap item is not complete because a document or manifest mentions it; every gate needs an implementation and a passing verification artifact.

## Verified product shape

- **Game:** original tactical 2D fighting game.
- **Round contract:** each player commits exactly eight ordered cells; each cell is Hand, Foot or Guard; both accepted plans resolve automatically.
- **Simulation:** C++20 authoritative core, fixed 60 Hz ticks and seeded behavior.
- **Content data:** 29 named fighters and nine arenas.
- **Motion data:** 33 named procedural clip definitions per fighter. This is a procedural motion catalog, not complete hand-authored sprite animation coverage.
- **Current hosts:** Linux/X11 and Windows/Win32-GDI+ source targets. A platform is release-qualified only after its build and package workflow succeeds for the exact commit.
- **Current CPU:** deterministic C++ plan generation exists. The Godot/LimboAI opponent-agent layer is an approved target, not an integrated feature.
- **Production engine:** Godot 4.8 + LimboAI 1.9.x + C++20 GDExtension is the accepted migration target. The current product build remains the native C++ host until parity is proven.
- **Audio:** an optional presentation-only voice player is wired to selected combat events in both native hosts. Pitch processing is offline; runtime uses pre-rendered 48 kHz dual-mono OGG phrase clips and FFmpeg ffplay when installed. The voice pack is a separately supplied data asset and must be installed for audible output; no audio DSP is run in the deterministic simulation.

## Readiness matrix

| Area | Current evidence | Release status |
|---|---|---|
| Deterministic round engine | C++20 core, eight-cell plan, 60 Hz fixed-step API | Needs clean-build and replay-parity gates |
| Core build | CMake Linux and Windows host targets | Must pass clean Linux and MSVC builds |
| Roster and stages | 29 named fighters, nine arenas | Data catalog exists; gameplay and content QA remain |
| Fighter visuals | 14 original portrait entries and 15 expansion reference poses; procedural presentation | **Blocker:** complete authored animation coverage |
| Arena visuals | Current stage presentation and metadata | **Blocker:** final layered art, effects and visual QA |
| Fighter identity | Individual data and motion definitions | **Blocker:** verify signature/passive behavior is connected and balanced |
| Planning UI | Eight-cell Hand/Foot/Guard model | Needs usability, accessibility and input-remapping qualification |
| Training and gallery | Native modes exist | Needs product-level UX and regression captures |
| Opponent agents | Deterministic CPU plan generation | LimboAI adapter and calibrated difficulty tiers pending |
| GDExtension | Architecture approved | **Blocker:** adapter and headless parity tests not implemented |
| Godot scenes/editor workflow | Architecture approved | **Blocker:** Godot host and asset-import project not implemented |
| Save/persistence | No complete campaign persistence claimed | **Blocker** for campaign progression |
| Online play | No online PvP or rollback implementation claimed | Out of current release scope; do not advertise |
| Packaging | CMake packaging workflows exist | Verify exact Linux/Windows release artifacts on clean machines |
| Licensing | Repository code license exists; individual assets need audit | **Blocker:** full shipped-asset provenance review |

## P0 — Build and source integrity

- [ ] CMake configures from a clean checkout with tests enabled.
- [ ] Linux Debug and Release builds pass with warnings enabled.
- [ ] Windows x64 MSVC build and portable package pass.
- [ ] CTest passes in Debug and Release; sanitizer build passes.
- [ ] Project-data, motion, atlas, license/provenance and package validators pass.
- [ ] No active build target references deleted, optional or unshipped modules.
- [ ] Build outputs are attributable to the exact source commit and toolchain versions.

## P1 — Simulation parity and replay safety

- [ ] The GDExtension wraps the existing C++ core rather than reimplementing combat.
- [ ] Native-host and Godot-host runs with the same plans and seed produce identical authoritative state/event digests.
- [ ] Fixed ticks are advanced only by the C++ simulation clock; render frame rate cannot affect outcomes.
- [ ] A replay stores both accepted eight-cell plans, fighter IDs, arena ID, ruleset version and seed.
- [ ] Invalid plans, missing fighter IDs and unknown action values fail closed and use the deterministic fallback where appropriate.
- [ ] Replays remain reproducible across Debug/Release and supported platforms.

## P2 — Complete visual product

- [ ] All 29 selectable fighters have approved, rights-cleared character art.
- [ ] Every fighter has authored animation coverage for the approved production clip set and both facings. A neutral pose, mirror-only pose or procedural skeleton is not counted as a finished sprite sequence.
- [ ] Startup, active, recovery, hit, guard, counter, combo, special, ultimate, knockdown, get-up, victory and defeat states read clearly at game camera scale.
- [ ] All nine arenas have final layered art, depth/parallax, collision boundaries, lighting and appropriate background activity.
- [ ] HUD, menus, character-select cards, results and gallery use one cohesive visual system.
- [ ] Visual regression captures cover every major screen and a representative combat moment for each character archetype.

## P3 — Opponent intelligence and player experience

- [ ] LimboAI produces plans only before round lock.
- [ ] Every agent output passes the round-plan schema: exactly eight cells, each Hand/Foot/Guard.
- [ ] Planner identifier and seed are stored with the plan; malformed output and timeout have deterministic fallbacks.
- [ ] Difficulty tiers are calibrated against human playtests, not just self-play metrics.
- [ ] Planning explanations are optional presentation; they never change combat outcomes.
- [ ] Keyboard mapping is remappable, gamepads are supported, and focus/navigation are accessible.
- [ ] Training has readable hitbox/hurtbox overlays, frame/tick inspection and reproducible scenarios.

## P4 — Production operations

- [ ] Linux and Windows export/install packages are tested on clean machines.
- [ ] Save files are versioned, validated, atomic and recoverable after interruption.
- [ ] Crash diagnostics and user-facing error reporting are actionable without uploading private gameplay data.
- [ ] Performance budgets are documented for simulation time, render frame time, memory and loading.
- [ ] All third-party code, fonts and visual assets have recorded origins, licenses and redistribution permissions.
- [ ] Release notes, control guide, accessibility notes and known-issues page match the shipped build.

## Definition of done

Potreby is production-ready only when P0–P4 are complete, every mandatory CI check passes on the release commit, native/Godot parity is demonstrated, the art roster is complete, and a release package has been installed and tested on clean Linux and Windows systems.

Until then the correct label is **pre-production prototype**. Do not use screenshots, mockups, reference poses, source manifests or a successful documentation-only workflow as proof that the game itself is ready.

# Potreby — Unified Master Roadmap 2027

**Document ID:** POTREBY-MASTER-ROADMAP/2.0.0  
**Role:** Independent consuming fighting-game application. It is not the HopeYouRise engine.

## 0. Product authority and source precedence

This is the sole combined Potreby roadmap. The active product authority is the native tactical game in 02-Current-Source/v0.4.0 and its current manifests, tests and build files. The preserved root-level C++20 headless runtime/replay research, old Reaper combat samples and earlier Ivan/Mora concept material are separate historical/reference workstreams. They do not replace the active game mode, roster or gameplay.

Potreby owns game-specific roster, fighters, move data, arenas, planning/round flow, balance, modes, saved game state and authored assets. HopeYouRise owns reusable engine mechanisms. Reaper owns bounded policy and data validation. DAK owns OS session/window/input services. VentuSample exclusively owns audio authoring, DSP, mixing, sound design and audio output. Potreby may emit event journals for an external audio consumer but must not accumulate an audio production engine.

## 1. Current active product baseline

The current native Linux/X11 game is a tactical fighting prototype: both sides prepare eight ordered cells, each Hand, Foot or Guard, and the validated plan resolves in a deterministic 60 Hz procedural simulation. Current README describes 29 named/selectable roster entries with a reserved 30th slot, nine arenas and ongoing animation work. Use current source/manifests as roster truth; do not import the older Ivan/Mora roster as replacement.

The live procedural runtime uses eight cells, fifteen procedure phases per cell and bounded 5–15 second cell windows, while some historical concept text says 12–18 micro-moves. The active implementation and versioned data contract win; any timing variation requires explicit contract update and tests. Movement, startup/active/recovery, collision, hit/hurt/pushboxes, guard, hitstop, damage, knockback, combos and simultaneous contacts must remain deterministic and tested.

## 2. Active game versus retained reference runtime

| Workstream | Scope | Authority |
|---|---|---|
| Active native game | C++20/Linux/X11 host in 02-Current-Source/v0.4.0, current roster/arenas, tactical round planner and procedural resolver | Product and release source of truth |
| Retained headless reference runtime | Root C++20 fixed-tick simulation, Q24.8 world, PCG, AABB, replay .rply v1, CPU canvas and PCM16 reference mixer | Research/regression compatibility only; not the active game loop |
| Reaper policy adapter | Eight-cell planning validation, deterministic policy and data contracts | Policy only; not native combat authority |
| HYR integration | External-world presentation of authoritative Potreby snapshots | Deferred until API/CMake/renderer contracts are reconciled |
| Audio journal | Event metadata exported for downstream rendering | VentuSample consumes it; no DSP/mixer ownership in Potreby |

The retained root-level replay engine may provide deterministic fixtures or research, but it is not a second shipped game runtime. Do not describe its archived PCM mixer as current product audio output.

## 3. Dependency-ordered roadmap P0–P7

**P0 Product/data reconciliation:** establish one manifest for active game entry point, build target, 29 current roster records, reserved slot, nine arenas, modes and asset IDs. Reconcile old workbooks and library prototypes as historical. Gate: no contradictory live roster or build instructions.

**P1 Gameplay correctness:** validate eight slots/action vocabulary, plan locks, seed handling, 60 Hz fixed tick, fighter state transitions, geometry, guard, damage, simultaneous hits, knockback, hitstop and round result. Gate: positive/negative/boundary seeded deterministic tests and replay digest regression.

**P2 Combat and player input:** finish fixed-capacity command buffer, debounce/expiration/conflict priority, telemetry and frame journal; preserve eight-cell plan fallback. Gate: command saturation, ordering, invalid input and identical-session digest tests.

**P3 Presentation and authored content:** complete fighter animation, sprite/pose atlases, frame metadata, arenas, effects, camera, palette, HUD and visual regression captures. Gate: manifests, pivot/frame bounds, missing assets, visual golden and license/originality review.

**P4 Modes and persistence:** arcade progression, training, local versus, player profile, match history, replay export/import and schema migration. Gate: save/load round trip, corrupt-file recovery, replay identity and deterministic re-simulation.

**P5 Engine and OS integration:** evaluate HopeYouRise as generic runtime/presentation provider via versioned external-world snapshot adapter; keep Potreby authoritative simulation. DAK owns session, window/input, surfaces and launch. Gate: public ABI/CMake parity, snapshot generation/buffer bounds and visual-only presentation.

**P6 Audio handoff and media review:** emit typed frame/event journals; VentuSample generates sound assets/offline audio; Noi reviews captured frames/video; no duplicate DSP or production module in game. Gate: event schema, timestamp/frame alignment, file digest and offline consumer receipt.

**P7 Release:** Linux build/install/uninstall, accessibility, target performance, licenses, asset provenance, release artifacts and exact CI evidence. Gate: clean host install, full CMake/CTest and human release review.

## 4. Combat systems inventory

Required domains include round-plan/cell validation; seeded schedule; fixed-tick accumulator; fighter movement and attack phases; hand/foot/guard actions; hitbox/hurtbox/pushbox collision; clash/trade; wall/arena bounds; hitstop/stun/knockback; command input buffer; event ordering; AI counter-plan; telemetry; state journal and replay. Each feature advances separately from specified to native implemented to tests passed on exact build. The frame journal uses FNV-1a and is a reproducibility diagnostic, not a cryptographic signature, online protocol or anti-cheat system.

## 5. Roster, arenas and visual production

Use stable fighter IDs, versioned definitions, move/animation records, sprite/pose atlas manifests, pivots and frame ranges. Maintain the nine arena IDs and source/provenance. The 29 current fighters and reserved 30th slot are the presently documented state; missing animations are tracked separately rather than inferred from roster presence. All asset imports must be rights-cleared and traceable.

## 6. HYR, DAK, Reaper and VentuSample boundaries

- HYR is a generic reusable game engine. Potreby remains separate; no fighter roster, game rules or combat resolution enters engine core.
- Potreby's authoritative native runtime advances the match. HYR presentation consumes a versioned snapshot and must not mutate combat state or feed visual coordinates back into it.
- The documented live adapter is deferred pending public API and CMake reconciliation; PR descriptions are not integration evidence.
- DAK owns user-space process/session, display, input and approved capabilities; no game-specific kernel code.
- Reaper validates and orchestrates policy; a policy pass is not a permission grant or native combat implementation.
- VentuSample owns all sound design, sample rendering, DSP and audio output. Potreby exports event intent only.
- Noi is a local media review tool, not a game renderer or audio engine.

## 7. Historical documents and source register

- docs/ROADMAP.md — root-level deterministic reference-runtime/replay history; not the active game executable.
- docs/GAME_DESIGN.md — reference headless combat notes and explicit exclusions.
- docs/ARCHITECTURE.md — active native product architecture and legacy compatibility debt.
- docs/COMBAT_RUNTIME_SYSTEMS_V1.md — fixed-capacity input, telemetry and deterministic frame journal.
- docs/PROCEDURAL_COMBAT_2027.md — eight-cell protocol and game event handoff.
- docs/HYR_INTEGRATION_V1.md — generic engine boundary, presentation snapshot and deferred adapter.
- docs/IMPLEMENTATION-REPORT.md — focused 456-point audit implementation slice; not a complete 456/456 claim.
- docs/PORTFOLIO_ROADMAP_2027.md — former summary, now a compatibility index.
- Manifests and 02-Current-Source/v0.4.0/README.md — authoritative active roster, arenas, assets, build and tests.
- README.md — public product identity, controls, supported host and current prototype maturity.

## 8. Candidate verification

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure --no-tests=error
    python tools/validate_data.py
    python tools/validate_assets.py --asset-root .

Use exact validator arguments and manifest paths declared by current README/CI. Run Reaper policy tests separately in Reaper environment. A report that a small serializer test passed against a stub is not full native CMake/CTest evidence.

## 9. Maintenance and promotion

One canonical game manifest, one live runtime, one versioned integration path. Keep active game and retained reference runtime separate. Update tests and docs with every balance or simulation change. Promote to verified only with exact commit, named Linux host, test commands/results and artifact digest. Do not restore old game concepts as active without a deliberate product decision.

## 11. Complete legacy planning-source inventory

The following source paths were present in this repository tree when this master was rebuilt. Their requirements, decisions, lists, acceptance constraints and historical context are integrated in the master sections above. The files remain available as subordinate technical sources and provenance; their original status words are not implementation evidence. When a source changes, reconcile both the affected master requirement and this inventory.

- docs/ARCHITECTURE.md
- docs/ARCHITECTURE_2.md
- docs/IMPLEMENTATION-REPORT.md
- docs/INTEGRATION_STATUS_2026-12-25.md
- docs/POLYGLOT_FABRIC.md
- docs/PROJECT_ATLAS.md
- docs/PROJECT_LAYOUT.md
- docs/Potreby-INTEGRATION-STATUS.md
- docs/README_RELEASE_QUALITY_FRAGMENT.md
- docs/REAPER_FIRST_ARCHITECTURE_V1.md
- docs/RELEASE_CHECKLIST.md
- docs/RELEASE_CHECKLIST_ADDENDUM_V1.md
- docs/RELEASE_ENGINEERING_V1.md
- docs/RELEASE_QUALITY_APPLY.md
- docs/RELEASE_QUALITY_V1.md
- docs/RELEASE_TRUST.md
- docs/RELEASE_TRUST_2.md
- docs/ROADMAP.md
- docs/VISUAL_HELP_ATLAS.md
- docs/architecture/CORE_FUNCTION_ARCHITECTURE.md
- docs/design-system/ivan-vhs-project-profile.v1.json
- docs/engineering/CHANGE_PLAN_IMPLEMENTATION_V1.md
- docs/project-atlas/atlas.json
- docs/superpowers/plans/2026-12-30-arcade-presentation-production.md

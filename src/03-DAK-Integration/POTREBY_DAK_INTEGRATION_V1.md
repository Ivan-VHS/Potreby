# Potreby ↔ DAK OS integration v1

**Subsystem:** Potreby Fighting  
**OS owner:** DAK OS  
**Policy language:** Reaper  
**Native combat implementation:** C17 user-space library  
**Shared simulation substrate:** `dak_game_engine`  
**Status:** initial integrated combat-core slice; not a complete launched/graphics-ready game.

## 1. Integration shape

```text
Mora / Illidia game library
       │ opens Potreby panel and reads app manifest
       ▼
DAK game-session broker (v1 lease and policy contract; privileged provider remains gated)
       │ user-approved, bounded session contract
       ▼
Reaper policy and DAK-issued session lease
       │ validates scoped input and presentation authority
       ▼
Potreby session consumer guard (C17, generation/quota checks)
       │ admits bounded input and surface presentation
       ▼
Potreby combat core (`dak_potreby_combat`, C17)
       │ uses existing DAK entities/transforms and 60 Hz world ticks
       ▼
DAK Game Engine Core (`dak_game_engine`)
       │ render snapshots / audio cue intent
       ▼
future Mora renderer, audio, input, and Pytyliki device adapters
```

The new combat layer does not create a second ECS, process model, renderer, audio engine, driver interface, or kernel scheduler. It consumes generation-safe `DakGameEntity` handles and transforms from the existing engine.

## 2. Implemented in this slice

- Eight original fighter identities and archetypes: Arven (Accelerator), Neris (Zoner), Mael (Counter), Droma (Berserk), Siven (Trickster), Orna (Tank), Rauk (Street Boxer), and Tessa (Grappler).
- Three attack classes plus guard: light, heavy, special, guard. Movement remains on the DAK engine input/transform path.
- Data-defined startup, active, recovery, damage, range and stamina costs for each fighter/action.
- Deterministic one-call-per-world-tick resolution at 60 Hz, 99-second rounds, first-to-two round progression.
- Range checks use the DAK Q16.16 transform state; simultaneous contacts are calculated before either fighter's damage is applied.
- Guard chip damage, stamina cost/regeneration, combo scaling and repeated-action heat reduction.
- Transactional match update: input/world/tick/handle validation occurs before state is committed.
- Reaper policy admits only known action/archetype/difficulty values and provides a bounded CPU-action policy. DAK still revalidates every action inside the native boundary.
- Mora catalog and panel discovery entry, with launch maturity explicitly marked `not-implemented`.

## 3. DAK game-session lease v1

The consumer-side contract is now implemented in the DAK branch under `src/projects/potreby/`: `include/potreby/dak_session.h`, `src/dak_session.c`, and `tests/test_dak_session.c`. The public JSON schema is mirrored here as `dak-session.v1.schema.json`.

The v1 lease binds an app session to `session_id`, `session_generation`, `authority_epoch`, and a generation-bound presentation surface. The mirrored C17 guard under `native/` checks ABI version, lifecycle state, 60 Hz tick policy, monotonic input sequence and tick watermarks, surface dimensions/pitch/buffer size, rendering quotas, memory, CPU time and worker count. Lease refresh cannot move any generation or watermark backwards. Its initial maturity is `source-integrated`; the standalone Potreby C17 workflow is the verification gate.

Default game capabilities are `clock.read`, `input.read`, and `surface.present`; optional per-user data access is separately scoped. `network.access`, kernel-driver, raw-device and audio-device capabilities are excluded. Audio/DSP ownership remains with VentuSample.

**Maturity boundary:** the consumer guard is source-integrated in both repositories. The DAK-side C17 unit test previously passed a local strict build; the new standalone Potreby mirror workflow is pending, so its host-test maturity is not yet promoted. This does not implement or qualify the privileged DAK process/session provider, PID 1 service supervisor, native launcher, GPU surface broker, or device-input provider. The DAK system-layer catalogue records `game-session-broker` as layer 23, but admission intentionally remains denied until its `service-supervisor` dependency reaches policy-implemented maturity and the trusted native provider is qualified.

To run the C17 consumer guard from the DAK repository root:

```sh
cmake -S src/projects/potreby/session-contract -B build/potreby-session -DBUILD_TESTING=ON
cmake --build build/potreby-session --parallel
ctest --test-dir build/potreby-session --output-on-failure
```

The mirrored consumer can also be verified from the Potreby repository root:

```sh
cmake -S src/03-DAK-Integration/native -B build/dak-session -DBUILD_TESTING=ON
cmake --build build/dak-session --parallel
ctest --test-dir build/dak-session --output-on-failure
```

## 4. Ownership rules

| Layer | Owner | Responsibility |
|---|---|---|
| Combat decision policy | Reaper | Action admission, CPU action choice, command-stream policy |
| Combat execution | DAK C17 | Fighter frame state, hit resolution, stamina, rounds, event flags |
| Shared world | DAK Game Engine | Entity identity, transforms, deterministic fixed-step simulation |
| User experience | Mora | Game library card, status and user-facing launch surface |
| Hardware mechanisms | Pytyliki | Qualified input devices, GPU/audio hardware, scheduling and privileged resource mechanisms |

Reaper policy approval is not a permission grant. The native library validates ABI, world generation, entity handles, action enums and tick ordering again. No app receives device or kernel authority.

## 5. Honest maturity boundary

This slice does **not** claim:
- a working native launcher/session manager in Mora;
- a rendered playable window, sprite pipeline, animation graph or collision physics beyond lane/range combat checks;
- GPU/Vulkan presentation, controller HID delivery, audio playback/mixing, online PvP, rollback netcode or server anti-cheat;
- an installed/qualified Reaper native compiler for the complete language surface inside Duck OS.

The full Reaper language reference runtime remains the semantic reference. DAK executes the domain mechanics through its bounded C17 user-space library; Reaper supplies policy and decision source. The existing DAK CMake Reaper integration is not bypassed or assumed to be a full OS-hosted interpreter.

## 6. Originality / provenance controls

- No external game's characters, costumes, logos, arena layouts, UI artwork, animation, music, dialogue, maps or proprietary source are imported.
- The roster in this slice uses new names and role labels; future character biographies, silhouettes, palettes, combat moves, arenas and assets must be authored independently.
- Historic Pondl/Ponble and other experiments remain migration references only. They are not separate Potreby products.
- Any third-party library/code/audio/font/asset requires a compatible licence and a recorded provenance entry before inclusion.
- User-supplied music is not treated as automatically commercially cleared. Keep rights metadata with each audio asset.
- Similarity review is required before public release. This is an engineering safeguard, not a legal guarantee.

## 7. Build and verification

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DDAK_ENABLE_SANITIZERS=ON
cmake --build build --target dak_potreby_combat_tests --parallel
ctest --test-dir build --output-on-failure -R 'dak-potreby-combat-core|dak-game-engine-core'
```

The Reaper policy test is `policy/tests/potreby_game_policy_v1.rpr` and should be run with the DAK-pinned Reaper reference runtime/CI workflow. A passing standalone C test is not evidence that Mora can launch the game.

## 8. Next integration gates

1. Wire the combat core into a DAK-owned game-session host with explicit lifecycle and resource limits.
2. Add a Reaper-to-native typed command adapter using the established game-engine command schema and generation/sequence checks.
3. Add deterministic replay journal and differential tests across native runtime and Reaper decisions.
4. Add collision/physics contracts and fixed-point tests before introducing complex hitboxes.
5. Add asset handles/package manifests with provenance and bounded decoding.
6. Add Mora game-library controls that call only the qualified native session broker.
7. Connect graphics/input/audio through DAK services and Pytyliki-owned device providers.
8. Add human playtest telemetry and balance analysis with sample counts and uncertainty.
9. Complete independent originality, licensing, security and accessibility reviews.
10. Qualify the complete product on declared hardware before advertising a release.

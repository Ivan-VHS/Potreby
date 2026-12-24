# Potreby × HopeYouRise (HYR) integration v1

**Potreby:** separate fighting-game application  
**Engine:** HopeYouRise (HYR), a general-purpose game engine  
**Language/policy:** Reaper  
**Native host:** DAK user space  
**Integration mode:** external-world presentation  
**Status:** integration contract and source map; live host/render qualification remains pending.

## 1. Identity

HYR is only the game engine. Potreby is the game. Fighter identities, move data, combat rules, arenas, match flow, replay format, campaign and game-specific assets belong to Potreby and must not be embedded into the generic HYR engine core.

## 2. Ownership

| Component | Owner | Contract |
|---|---|---|
| Generic world/runtime and CPU rendering | HYR | Reusable engine C17 ABI |
| Script and presentation policy | Reaper | Versioned .rpr contracts; validation and game-facing policy |
| Host lifecycle and devices | DAK | User-space session, capabilities, input, surface acquisition and present |
| Combat simulation | Potreby | Authoritative C17 fighter/match state, hit confirmation, damage, rounds and replay |
| Artwork and game content | Potreby | Fighter/arena atlases, move data, UI and authored content |
| Audio generation and DSP | VentuSample | External asset authoring and DSP; no HYR audio module |

The native Potreby runtime remains the sole combat authority. Reaper policy may validate or propose bounded decisions, but it does not grant host capabilities. HYR presentation does not decide damage, hit confirmation or round outcomes.

## 3. Selected integration mode

Potreby uses the external-world presentation mode. The game does not instantiate a second mutable HYR simulation world for the same match.

Frame flow:

1. DAK delivers input to the Potreby host under the active user-approved session.
2. Potreby validates input and advances its authoritative fixed 60 Hz match tick.
3. Potreby publishes a versioned, generation-bound match snapshot.
4. Reaper/HYR presentation policy maps the snapshot to a bounded visual state.
5. The host resolves the approved atlas/clip references, decodes source art into caller-owned ARGB8888 buffers and builds the output frame.
6. The host composites the engine output with the Potreby arena and HUD, presents the surface and releases it.
7. Any stale generation, invalid frame index, undersized buffer or invalid asset reference is rejected without partially advancing authoritative game state.

The presentation frame may interpolate or pause for hitstop. It must never feed visual coordinates, animation time or camera effects back into the combat simulation.

## 4. Motion profile

The first integration profile uses seven visual motions:

- idle
- walk
- light
- heavy
- special
- guard
- hit reaction

Animation advances from the authoritative Potreby match frame index at 60 Hz. During Potreby hitstop, the visual clip clock freezes while the game keeps its explicit authoritative hitstop semantics.

Additional clips (KO, intro, victory, throws, parries, transitions) require versioned data and regression evidence before the host accepts them.

## 5. Asset and renderer contract

- The game owns atlas files, stable fighter/clip IDs, pivots, frame metadata, palettes and provenance.
- The host owns source decoding and converts approved art to bounded caller-owned pixel buffers.
- HYR's current CPU fallback accepts ARGB8888 surfaces; it is not a GPU renderer or a general texture/mesh decoder.
- Output dimensions, pitch, byte length, atlas rectangles and frame references are checked before drawing.
- The renderer must be composed with the game-owned arena/HUD; an engine-only offscreen image is not a playable application window.
- The DAK live-window render loop must be shown to consume the prepared output before the bridge is considered complete.

## 6. Repository source map

| Repository | Canonical paths | Role |
|---|---|---|
| Reaper | hyr/, stdlib/hope_you_rise*.rpr, applications/hope_you_rise/ | HYR engine source and Reaper contracts |
| DAK | projects/potreby/, include/dak/hyr/, native/services/hyr_host/, docs/HYR_DAK_INTEGRATION_V1.md | Potreby native project, DAK host bridge and integration |
| Potreby | this repository's contracts/, docs/ and preservation assets | Project handoff, game-specific content archive and integration record |

The active Potreby implementation remains in DAK at projects/potreby/ until a separate source-migration decision is made. This repository's preservation content is not silently promoted to an executable release package.

## 7. Current and pending evidence

Known upstream work:

- Reaper PR #940 merged the standalone HYR C17 runtime and Reaper policies.
- Reaper PR #892 merged the hybrid engine policy/roadmap contracts.
- DAK PR #767 contains the DAK HYR host adapter and integration contract; it remains an open draft.
- DAK PR #768 contains the Potreby snapshot-to-presentation bridge; it remains open.
- DAK PR #770 adds the optional offline gameplay policy pack; it remains open.

Do not infer successful CI or a qualified live renderer solely from these PR descriptions. Check the exact PR head and test workflows before release claims.

## 8. Explicit exclusions

- No second HYR mutable combat world inside a Potreby match.
- No game-specific fighter roster, moves or balance in the HYR core.
- No audio mixer, DSP, codec or audio-device module in HYR or this Potreby bridge.
- No implicit filesystem, network, process or device access.
- No GPU, Vulkan, texture decoder, full asset-streaming or 3D-renderer completion claims.
- No online PvP, rollback networking or anti-cheat claims without separately implemented and tested contracts.

## 9. Acceptance gates

- Potreby snapshot schema is versioned and rejects stale entity/world generations.
- Repeated rendering of the same snapshot and same source assets produces stable output.
- Each motion ID maps to a valid clip and atlas region.
- Hitstop freezes only presentation clip time and does not mutate match state.
- Buffer-capacity failures do not partially advance a match or corrupt output.
- The native host decodes the approved atlas sources and composes the HYR output with the arena/HUD.
- The exact DAK CI head passes native, sanitizer and package checks.
- A real DAK host session presents the frame on declared target hardware.

A documentation entry, mock callback or standalone CPU-render test is not sufficient to mark the live Potreby window integration complete.

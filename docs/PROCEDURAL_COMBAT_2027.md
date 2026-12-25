# POTREBY // EIGHT-CELL PROTOCOL 2027

**A tactical plan. A live arena. Eight cells. One deterministic fight.**

> Potreby turns an eight-slot plan into a readable 60 Hz combat sequence. The player builds the rhythm; the arena decides whether the geometry makes it real.

## 01 — The match loop

Each fighter locks an eight-cell ring. Every cell contains one directive: **HAND**, **FOOT** or **GUARD**. Once both plans validate, the resolver runs eight timed phases in order. Each phase lasts 5–15 seconds and contains 12–18 procedural micro-moves; the default is 15.

Planning is compact. Execution is physical: fighters move, jump, backdash, enter range, attack, block and recover. Damage is awarded only when an attack hitbox overlaps the opponent's hurtbox on the same simulation frame.

## 02 — The action language

| Slot | Directive | Reach | Base damage | Movement profile |
|---|---|---:|---:|---|
| HAND | Fast pressure: jabs, hooks, direct shots | 64 px | 8 HP | 5 px/frame |
| FOOT | Mid-range control: low and front kicks | 84 px | 11 HP | 4 px/frame |
| GUARD | Hold defence, manage pressure, counter | — | 0 HP | 1–2 px/frame |

A guarded hit deals chip damage equal to 25% of incoming damage, rounded up. IRON_COUNTER caps chip at 1 HP and returns a 12 HP counter. Guard remains active behaviour: it can create space with a backdash and preserve position for the next cell.

## 03 — The ring is the combo engine

The plan is cyclic, not linear. Every cell reads both neighbours:

    left(i)  = (i + 7) % 8
    right(i) = (i + 1) % 8

There are no weak edges. Cell 0 reads cell 7 on its left; cell 7 reads cell 0 on its right.

| Pattern L-C-R | Combo signature | Effect |
|---|---|---|
| FOOT-HAND-HAND | COMBO_CRUSH_RIFT | +9 HP, block bypass, HAND startup −2 frames |
| GUARD-FOOT-HAND | COMBO_SWEEP_SHIFT | +6 HP, forward shift, 28 px knockback |
| GUARD-GUARD-FOOT | COMBO_IRON_COUNTER | Chip capped at 1 HP, 12 HP counter |
| HAND-HAND-HAND | COMBO_CHAIN_STORM | +4 HP on every third connected HAND hit |
| FOOT-FOOT-GUARD | COMBO_HIGH_WALL | +5 HP return-kick modifier after defensive displacement |
| HAND-GUARD-HAND | COMBO_SNAP_PARRY | 8 HP instant counter on guarded contact |

A combo modifies its centre action; it never replaces the chosen slot. If no pattern matches, the cell remains COMBO_NONE.

## 04 — Time, cadence and replay

- Simulation: **60 fixed ticks per second**.
- Cell duration: **300–900 frames** (5–15 seconds).
- Micro-moves per cell: **12–18**, default **15**.
- Default micro-move boundaries are evenly distributed across the cell window.
- Cell duration uses a 32-bit **xorshift32** seed.
- Same seed, plans and configuration produce the same schedule and frame-state digest.

The checksum is a replay diagnostic, not a cryptographic signature or anti-cheat primitive. Integer fields are serialized in a defined byte order; raw C/C++ struct padding is never hashed.

## 05 — Movement and honest contact

The reference arena is 1,280 px wide. The resolver uses horizontal movement with a vertical jump axis. Attacking fighters can initiate a jump-in when the gap is greater than 140 px. Guard can backdash when the gap falls below 48 px. The reference jump profile is vy = −14 px/frame, gravity +1 px/frame², and horizontal jump speed 9 px/frame.

An attack resolves only when its axis-aligned hitbox overlaps the opponent's hurtbox. Touching edges do not count. A miss does not consume HP, and an opponent outside the active hitbox receives no phantom damage. Confirmed contact applies hit-stop: 3 frames for the attacker and 5 for the defender.

## 06 — Runtime boundaries

| Project | Language | Responsibility |
|---|---|---|
| Potreby | C++20 | Reference runtime, schedule, movement, combo resolution, AABB checks and replay digest |
| OPlague | C17 | Reusable AABB contact primitive for arena/host adapters |
| Reaper | Reaper Flow DSL | Plan validation, cyclic combo detection, seeded schedule and phase orchestration |
| VentuSample | C# 14 / .NET 10 | Frame-locked sound transient scheduling and PCM16 WAV rendering |
| Pytyliki | C11 | Bounded frame telemetry and canonical FNV-1a digest |

The adapters share the eight-cell vocabulary and 60 Hz clock. Potreby's shipped native host now routes Arcade, Versus and Training through the procedural runtime and its eight-cell planner. Reaper retains a planning/orchestration adapter; OPlague supplies reusable geometry; Pytyliki records telemetry; VentuSample renders exported event journals offline. Existing roster, profile, result and progression paths remain in the native host.

## 07 — Explicit defaults where the source is silent

The concept defines reach, base damage, cell timing, movement triggers and hit-stop, but not a full startup/active/recovery table for every move. The native runtime therefore exposes tuneable defaults:

| Parameter | HAND | FOOT |
|---|---:|---:|
| Startup | 4 frames | 8 frames |
| Active window | 3 frames | 4 frames |
| Recovery | 8 frames | 12 frames |

The source describes 25% guard chip. The runtime rounds chip upward: an 8 HP HAND hit becomes 2 chip damage; an 11 HP FOOT hit becomes 3. These timing and rounding choices are implementation defaults, not extra facts claimed by the source document.

## 08 — Player controls, presentation and audio

**Player 1:** arrows or A/D select a cell; 1–8 jumps directly to a cell; Z = HAND, X = FOOT, C = GUARD; Backspace resets the selected cell to GUARD.

**Player 2 in local Versus:** [ / ] or U/O select a cell; F1–F8 jump directly; N = HAND, M = FOOT, comma = GUARD; Delete resets the selected cell.

Enter locks the plan and starts the round. Arcade/Training modes build an adaptive CPU counter-plan. Escape pauses the fixed-step fight loop.

SDL2 opens the default low-latency audio device and consumes combat events through a bounded SPSC queue. Events produced during the same simulation frame are mixed in the same callback block. When no output device is available, the fight stays playable with SFX marked unavailable.

At match end, Potreby atomically writes the complete event journal to `~/.local/share/potreby/last_combat_audio.json`. VentuSample reads that file directly and can render a frame-aligned PCM16 WAV with the original frame, event type, damage, counter and combo tags.

## 09 — Build and verify

From the Potreby repository root:

~~~sh
sudo apt-get install -y cmake g++ libx11-dev libpng-dev pkg-config libsdl2-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/bin/potreby --self-test
~~~

The focused engine suite covers ring wrap, all six combo signatures, seeded timing bounds, strict AABB overlap, damage/block/counter rules, frame-by-frame determinism, eight-cell termination and actual contact damage.

**Status language:** IMPLEMENTED is reserved for code verified in the current build. A module committed to a repository but not run under its required runtime remains INTEGRATION_ADDED / UNVERIFIED.


## Prototype coverage notes

The native adapter includes the six combo signatures and their core damage/block modifiers, but it does not yet reproduce every cinematic nuance as a distinct animation state. In this prototype, Sweep Shift applies the damage/knockback modifier without a separately authored diagonal-dash animation; Iron Counter is represented as a guarded-hit counter rather than a multi-hit timing window; Chain Storm applies the third-hit damage bonus but does not yet compress the 15-step cadence; High Wall applies the return-kick damage modifier but has no dedicated return animation. These are explicit follow-up items, not silently claimed as complete.

### Frame-locked audio export

The native runtime exports its actual event journal through `write_audio_request_json(engine, output, sample_rate, tail_ms)`. The resulting request contains the source seed and each event's frame/type/player/damage/counter/combo fields; Ventu.PotrebyAudio consumes that JSON directly and renders the corresponding WAV. The in-game low-latency SFX path is native SDL2. VentuSample is the offline WAV rendering path. From a VentuSample checkout, render the exported tape with:

~~~sh
dotnet run --project engines/Ventu.PotrebyAudio -- --request ~/.local/share/potreby/last_combat_audio.json --output ./potreby-round.wav
~~~

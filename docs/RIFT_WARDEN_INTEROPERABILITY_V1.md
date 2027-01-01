# Rift Warden interoperability boundary v1

**Status:** compatibility note only. Potreby remains an independent tactical fighting game.

Potreby and Rift Warden share useful engineering concerns—deterministic simulation, versioned state, readable combat feedback and repeatable tests—but they are not the same game and must not share game-specific rules.

## Preserve the Potreby model

- Potreby remains a planned tactical exchange: each side commits an ordered eight-cell Hand / Foot / Guard plan before the deterministic round resolves.
- Its fighter roster, arenas, hitbox/hurtbox/pushbox model, guard, hitstop, stun, clashes and trades remain owned by Potreby.
- Rift Warden remains a one-action orbital boss duel: charge/release, beat pulse, Solid/Echo phase, a telegraphed orbital counterattack and six seal breaks.
- Do not translate Rift Warden's tether input into Potreby's Hand/Foot/Guard cells or import the 60 Hz Warden boss rules into Potreby's round resolver.

## Safe common envelope

An optional cross-game viewer or replay index may consume a neutral event envelope:

| Field | Contract |
|---|---|
| `game_id` | `potreby` or `rift-warden`; never infer from event names |
| `tick_hz` | declared by the producer; 60 Hz for the current Rift Warden core |
| `event_id` | namespaced, versioned event identifier |
| `sequence` | monotonic within one recorded session |
| `payload_version` | required before decoding event-specific data |
| `state_digest` | producer-defined digest; not a substitute for source state |

Potreby's event vocabulary must stay distinct from Warden events such as `warden.telegraph`, `warden.seal_broken` and `player.phase_shift`.

## Conformance tests for any future bridge

1. A Potreby eight-step plan serializes and resolves identically with the bridge disabled or enabled.
2. A Rift Warden input stream continues to satisfy the DAK state-digest test with the viewer attached.
3. Unknown `game_id` or `payload_version` is rejected; it is never silently mapped to the other title.
4. No roster, balance, arena or match-resolution file is changed by importing this contract.

This boundary is deliberately data-only. No Potreby combat rule, character or asset is being replaced or claimed as part of Rift Warden.

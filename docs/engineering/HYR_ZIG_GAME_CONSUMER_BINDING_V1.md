# Potreby native consumer binding for HYR Zig

**Task:** `2027-01-01-hyr-zig-native-profile`  
**Owner role:** Potreby — native C++20 fighting-game consumer.

## Authority

Potreby remains authoritative for gameplay rules, roster, combat state, content and balance. HYR remains authoritative for its own engine world when selected by the game. Zig conformance code is not a second simulation world and must not mutate Potreby combat state.

## Supported seam

- Consume HYR through the stable C ABI; C++20 wrappers own RAII and game-facing types.
- Zig is used for engine-side numeric conformance and may later supply a narrow C ABI helper.
- Never expose a Zig-specific layout directly as a gameplay network or save format.
- Copy or borrow snapshots according to an explicit lifetime; reject stale generation handles.
- Preserve deterministic tick ordering and immutable presentation handoff.
- Keep game-specific physics, hit rules and rollback authority in the declared owning layer.

## Acceptance

A future Zig-backed consumer integration must pass ABI layout checks, stale-handle tests, snapshot immutability checks and deterministic replay comparison. The current work introduces the compatibility boundary only; no direct Potreby link to the new Zig module is claimed.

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

## C17 runtime-expansion compatibility

The new C17 runtime includes optional input normalization, a generic frame-window combat primitive and a utility AI planner. Potreby remains the sole owner of its authoritative match and fighter simulation. Do not run `HyrCombatWorld` as a second mutable combat authority for an active Potreby match.

A safe initial integration is read-only: publish a generation-qualified snapshot after the Potreby tick; let HYR create camera, particle and presentation data from that snapshot; route any AI suggestion back through Potreby's existing command admission; preserve Potreby's replay digest when HYR rendering is disabled. A future direct use of the generic combat primitive requires a deliberate adapter and replay-parity tests, not an automatic vendor refresh.

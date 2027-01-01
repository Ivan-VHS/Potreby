# Potreby Combat Director v1

## Scope

The native C++20 host now consumes a richer eight-cell plan contract while preserving the original eight-action array entry point. Each cell remains exactly one Hand, Foot, or Guard action. The new director adds bounded per-cell metadata without changing the 60 Hz simulation clock or the existing fighter collision geometry.

## Data contract

- CellSlot: action, normalized randomizer weight (permille), late-recovery cancel window (0–2 simulation ticks), and a guard-only forced-reversal flag.
- RoundBridge: deterministic seed and PRNG state, remaining planning meter, consecutive-action counter, damage scaling (750–1250 permille), and next slot.
- PlannedRound: locked eight-cell plan plus bridge state.
- RoundSnapshot: versioned plan/bridge and health checkpoint with a deterministic FNV-1a checksum. It is a round-plan checkpoint, not a complete rollback snapshot of every transient fighter animation/physics field.

## CPU planning

The CPU director uses xorshift32 with explicit seed state, bounded integer weights, largest-remainder normalization to 1000 permille, distance and stamina context, and a counter-pick against the opponent dominant action. Anti-repeat prevents three identical consecutive selections. There is no wall-clock input, floating-point random source, or trained-model dependency in this path.

## Execution wiring

The native procedural combat host accepts both the legacy action arrays and the new PlannedRound overload. The legacy overload adapts old plans without breaking existing callers. At each cell boundary, slot metadata is copied to the fighter runtime; guard reversals arm the existing deterministic block-counter path, damage scaling is applied before contact, and the cancel API only accepts a buffered action change inside the final recovery ticks.

Hit, block, whiff, selected-action, and damage counters feed a balance report. The report is written into last_match.log alongside the selected lens profile. Helios and Industar profiles currently generate bounded impact cues (bokeh threshold, vignette parameters, chromatic-shift limit); the X11 host uses the bokeh cue to strengthen impact flash and brief hit feedback. A dedicated spatial blur/chromatic post-processing pass is not claimed by this change and remains renderer work.

## Collision and verification

The existing hitbox/hurtbox resolver now routes its integer AABB overlap checks through the director's deterministic collision helper, which also reports a stable minimum-penetration contact normal. Simultaneous-contact ordering is unchanged; consuming the normal for segment-specific push/impact response remains a later refinement.

Run the native build and tests from the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
```

The new focused test target covers deterministic plans, normalized weights, anti-repeat, frame/cancel timing, AABB contact normals, lens cue bounds, telemetry, snapshot round-trip, and corruption rejection. Integration tests also exercise the new native start overload, forced guard reversal, and recovery cancel API.

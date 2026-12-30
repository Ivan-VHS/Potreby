# Combat runtime systems v1

This change extends the active C++20/X11 combat runtime in
`02-Current-Source/v0.4.0/`. It does not introduce a parallel engine and it does
not change the existing eight-cell / fifteen-procedure / 60 Hz round contract.

## Integrated systems

### Fixed-capacity command buffer

`CombatInputBuffer` stores up to 16 commands without heap allocation. It accepts
the existing Hand, Foot and Guard vocabulary, applies a per-command debounce,
expires stale commands, and resolves conflicts by priority. Equal-priority inputs
are consumed FIFO; an emergency command can replace a lower-priority entry when
the queue is full.

`ProceduralCombat::queue_input` feeds this buffer. The next simulation tick
consumes one command and applies it as a live action override until the next
combat cell begins. Locked eight-cell plans remain the fallback. During a match, Player One can
send live commands with Z/X/C; a local Player Two can use N/M/comma. These
controls are handled by the active X11 match input loop.

### Match telemetry

`CombatTelemetry` records integer-only frame samples and event totals:
attack starts, confirmed hits, blocks, counters, damage totals, peak hit damage,
input delay, dropped commands, and min/average/max fighter distance. It is
updated by the active simulation rather than by rendering or wall-clock time.

### Deterministic frame journal

Each completed fixed tick produces a state hash and is appended to
`CombatFrameJournal`. The journal retains the latest 512 frame records and
maintains a rolling FNV-1a digest over the full session. The simulation state
hash includes fighter state, combat timers, seeded PRNG state, locked plans,
queued inputs and the current cell/procedure.

The journal is a deterministic regression and desynchronization diagnostic. It
is not a cryptographic signature, anti-cheat system, serialized replay format,
network protocol or rollback implementation.

## Verification

The active CMake project registers:

- `potreby.combat-systems`: command priority, FIFO, debounce, expiration,
  bounded overflow, telemetry aggregation and journal invariants.
- `potreby.combat-runtime-integration`: live command override, rejected input
  accounting, per-tick journaling and identical-session replay digest parity.

Run the full project quality suite from the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
python tools/validate_data.py
python tools/validate_assets.py \
  --sprite-manifest Manifests/sprite-atlas-manifest.v1.json \
  --audio-manifest Manifests/audio-source-library.v1.json \
  --layer-manifest Manifests/presentation-layers.v1.json \
  --moveset Manifests/default-moveset.v1.json \
  --asset-root .
```

## Scope boundary

The supplied combat taxonomy contains many additional systems (throws, advanced
stance and damage models, presentation optics, sound, adaptive AI, network
rollback and anti-cheat). This version implements the shared runtime foundations
above and leaves those larger systems outside the qualified feature set until
they have explicit gameplay contracts, implementation and tests. Audio/DSP
ownership remains with VentuSample.

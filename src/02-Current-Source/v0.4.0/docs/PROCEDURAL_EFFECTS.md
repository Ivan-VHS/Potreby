# Procedural Effects Runtime

Potreby now has a platform-neutral C++20 effects module shared by its native presentation hosts. It adds procedural feedback to the existing combat and motion systems; it does not replace the authoritative combat simulation, fighter rig, or eight-cell round planner.

## Integration boundary

The supplied animation-engine proposal described .rpr modules, Vulkan passes and fragment shaders. The active Potreby application is a C++20/CMake product with native host renderers. Therefore this implementation uses the repository's actual C++20 toolchain and renderer interfaces. It does not introduce an unused Vulkan dependency, a parallel animation runtime, or a fictitious shader compiler.

The effects module is presentation-only. It consumes combat events and fighter state; it cannot change health, action selection, hit resolution, round outcomes, or the locked player plans.

## Runtime systems

### Deterministic particle field

The source files procedural_effects.hpp and procedural_effects.cpp provide a fixed-capacity particle field:

- Maximum active capacity: 1,024 particles.
- Burst requests are bounded to 512 particles per call.
- Four independent PCG32 streams are used for dust, impact, debris and guard sparks.
- The pool is stored in a fixed std::array; particle emission does not allocate.
- Expired particles are compacted during simulation ticks. Pool replacement is counted and observable.

The host emits impact particles for hit/counter events, sparks for blocked attacks, debris for guard breaks and signature/comeback activations, and dust around moving fighters.

### Fixed-step clock

Particle simulation advances at 60 Hz regardless of render cadence. Variable host frame deltas are accumulated and resolved through fixed ticks. Render code only reads a read-only particle span; it does not mutate particle position or lifetime.

The combat engine remains authoritative. This effects clock is deliberately separate and cannot feed back into combat outcomes.

### Camera impulse

Combat events can trigger a seeded camera impulse with a bounded intensity and duration. The envelope decays to zero over its fixed tick interval. The native host applies the offset to fighter presentation and effect positions; tactical HUD elements remain stable.

### Secondary motion

SecondaryMotionChain provides a compact Verlet-style chain for cape, cloth or hair attachments. It uses a pinned root, bounded point count, fixed-step integration and five constraint passes. Degenerate zero-length constraints are guarded rather than dividing by zero.

### Spatial weathering

sample_surface_weathering produces deterministic rust, dust and scratch values from world-space coordinates and an object seed. The native arena renderers use these values for stable surface marks. Weathering is sampled from position and seed, not randomised every frame.

## Performance and safety bounds

| Resource | Bound |
|---|---:|
| Active particles | 1,024 |
| Particles per burst | 512 |
| Secondary chain points | 8 |
| Constraint passes per chain tick | 5 |
| Effects simulation rate | 60 Hz |
| Runtime particle storage | Fixed array |

These are structural limits, not claims that every device meets a specific frame-time target. Performance budgets must be measured on representative hardware before a release can be called production-ready.

## Validation

The native CTest suite includes potreby.procedural-effects. The test checks:

- PCG stream repeatability and independence between effect types.
- Same-seed particle replay determinism.
- Bounded storage and observable overflow replacement.
- Camera impulse decay.
- Stable world-space weathering.
- Pinned secondary-motion roots and finite output for degenerate constraints.
- Fixed 60 Hz accumulation from variable host frame deltas.

Build and run:

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
~~~

The procedural_effects module and its standalone tests can also be compiled without either window system, which keeps the simulation contract testable independently from X11 and GDI+.

## Deliberate non-goals

- No change to the canonical plan: exactly eight cells per fighter, each Hand, Foot or Guard.
- No live attacks, movement input or real-time controls during round resolution.
- No replacement of the existing 29-fighter motion library.
- No claim of bit-identical floating-point pixels across all CPU architectures.
- No Vulkan renderer or GPU compute path until the product adopts and validates such a backend.
- No compile-time frame-budget assertion. Release performance requires measured profiling, not a debug-only timing assertion.

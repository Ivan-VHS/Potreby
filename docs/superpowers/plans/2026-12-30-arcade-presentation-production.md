# Arcade Presentation Production Layer — Implementation Plan

> **For agentic workers:** Implement this plan task by task. Preserve the canonical 8-cell combat contract.

**Goal:** Add one shared, bounded and testable native 2D presentation runtime that makes procedural combat read like a polished arcade fighter without affecting combat outcomes.

**Architecture:** A platform-neutral C++20 director consumes sequenced combat presentation events and advances bounded camera, particle, afterimage and impact-ring pools on its own monotonic tick. The same frame snapshot is rendered by X11 and GDI+ hosts; an optional CPU postprocessor provides a deterministic reference path for off-screen images and screenshot capture.

**Tech Stack:** C++20, CMake, X11 host, Win32/GDI+ host, CTest.

**Spec:** \`docs/ARCADE_PRESENTATION_PRODUCTION.md\`

## Global Constraints

- Preserve the 29-fighter roster and reserved slot.
- Preserve exactly eight ordered plan cells per side; each cell is Hand, Foot or Guard.
- Preserve the deterministic 60 Hz simulation and fifteen procedural phases per cell.
- Presentation uses its own clock and may never write health, movement, collisions, hitboxes or simulation RNG.
- No web UI, JavaScript runtime, new gameplay action, alternate control mode or network-play claim.
- Keep pools bounded, rendering fallbacks safe, and all serialized contracts unchanged.
- Keep the shared module platform-neutral and use the same source in both native hosts.

## Review Focus

- Duplicate or out-of-order combat event: must not create another visual burst or rewind the presentation clock.
- Long window stall / resume: must not cause an unbounded effect update loop.
- Maximum-quality ultimate burst: must remain inside fixed pool capacities and expose dropped-pool diagnostics.
- Transparent or malformed postprocess frame: must reject invalid dimensions/buffer sizes without partial mutation.
- Low/disabled quality: must keep combat readable and preserve the game simulation unchanged.

---

### Task 1: Shared presentation runtime

**Files:**
- Create: \`02-Current-Source/v0.4.0/source/arcade_presentation.hpp\`
- Create: \`02-Current-Source/v0.4.0/source/arcade_presentation.cpp\`
- Test: \`02-Current-Source/v0.4.0/tests/arcade_presentation_tests.cpp\`

**Interfaces:**
- Produces: \`ArcadePresentationDirector::begin_match\`, \`emit\`, \`advance_to\`, \`sample\`, \`ArcadePostProcessor::apply\`.
- Consumes: stable sequence/tick values from native combat events; no simulation mutation.

- [ ] Write tests for reset, event idempotence, event naming, impact/counter/ultimate hierarchy, deterministic tick partitions, clock monotonicity, pool bounds, postprocess validity, alpha retention and deterministic pixel output.
- [ ] Verify the tests fail because the new API is unavailable.
- [ ] Implement fixed-capacity effect pools, event-seeded deterministic bursts, bounded envelope decay and the CPU postprocess reference path.
- [ ] Run the focused CTest target and the full native test suite.

### Task 2: Native host and build integration

**Files:**
- Modify: \`02-Current-Source/v0.4.0/CMakeLists.txt\`
- Modify: \`02-Current-Source/v0.4.0/source/main.cpp\`
- Modify: \`02-Current-Source/v0.4.0/source/windows_main.cpp\`

**Interfaces:**
- Consumes: \`ArcadePresentationFrame\` from Task 1.
- Produces: native render overlays, visual camera impulse, sequenced event forwarding in both hosts.

- [ ] Add \`arcade_presentation.cpp\` to both native executables and register the focused CTest target.
- [ ] Reset the director at each new round, use combat event sequence numbers, and reject duplicates.
- [ ] Advance visual ticks independently from the deterministic simulation.
- [ ] Draw particles, radial impact rings, afterimages, flash/vignette cues and camera shake without changing the simulation snapshot.
- [ ] Run Linux build/CTest and Windows native CI; verify both compile the same shared module.

### Task 3: Production contract and operations guide

**Files:**
- Create: \`02-Current-Source/v0.4.0/docs/ARCADE_PRESENTATION_PRODUCTION.md\`
- Create: \`docs/superpowers/plans/2026-12-30-arcade-presentation-production.md\`

- [ ] Document event semantics, effect envelopes, quality tiers, performance bounds, color/pixel format, platform-host responsibilities, validation and release gates.
- [ ] Explicitly separate implemented procedural presentation from artist-authored sprite-sheet requirements.
- [ ] Document exact build, test, visual-review and package commands.
- [ ] Confirm no claim of complete 29-fighter authored animation or release-readiness without the asset and CI gates.

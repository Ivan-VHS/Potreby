# Ivan-VHS / Potreby Design Profile

**Product:** Native C++20 tactical fighting game.  
**Role:** Deterministic simulation, roster, replay and combat presentation.

## Portfolio binding

The product-specific authoring and interface profile is recorded in [ivan-vhs-project-profile.v1.json](ivan-vhs-project-profile.v1.json). It binds the shared Ivan-VHS grammar to Potreby's native C++20/CMake stack, deterministic simulation and game-state evidence.

Use the current Arena Ember palette from the product's registered palette source. Preserve fighter identity, frame data, hitbox and replay semantics. Do not recolor the game state as decorative brand chrome.

Keep the simulation, presentation, replay and asset-validation layers separate. A roster entry does not prove that its animation set is complete. Every presentation change must retain the 60 Hz simulation contract and regression coverage.

This profile is an integration contract, not evidence that all game screens have been migrated.


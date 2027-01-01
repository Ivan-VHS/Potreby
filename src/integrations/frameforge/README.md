# Potreby × FrameForge Studio

Potreby owns the 29-fighter roster, combat state, motion clip semantics and deterministic 60 Hz simulation. FrameForge is an optional visual authoring/export workbench; it does not become the combat engine.

The adapter contract at potreby-motion-import.v1.json fixes the default mapping at one authoritative game tick per FrameForge frame at 60 fps. It preserves fighter identity, attack side, motion phase, support anchors and source provenance. It must never rewrite hitboxes, hurtboxes, damage, simulation ticks or replay truth.

The active motion library already provides fighter-specific clips and per-side attack tracks. An automated converter still needs a source-to-output parity suite and source-manifest digest checks before it can be called implemented. Do not replace existing hand-authored clips or claim every frame is authored because the renderer can interpolate transforms.

# Potreby — production sprite atlas contract

## Current limitation

The native 0.4.0 host has 29 named fighters. The 14 original fighters currently use portrait art and a procedural full-body renderer. The 15 added fighters have one neutral reference pose each in the existing 640×384 atlas. The live fight renderer still draws full-body motion procedurally; it does not yet consume independent per-character animation sheets.

The earlier “29/29” boards are presentation posters, not frame assets. Their miniature figures must not be imported as animation atlases.

## Asset layout

\`assets/sprites/characters/<fighter-id>/atlas.png\`
\`assets/sprites/characters/<fighter-id>/atlas.json\`

Each PNG is RGBA with 128×128 frame cells, a stable pivot (64,120), explicit frame rectangles, duration ticks and loop metadata. The metadata is authoritative; a visual preview is never consumed by the runtime.

## Clip coverage

20 clip families are required: idle, walk, run, crouch, jump, dash, backstep, right-hand punch, left-hand punch, right-leg kick, left-leg kick, guard, hit reaction, fall, get-up, combo, special, ultimate, taunt and victory. Every clip requires separately authored right-facing and left-facing sequences. Hand and foot attacks must identify the active limb. A mirrored generic strike cannot satisfy a limb-specific clip.

## Production gate

A fighter may be marked production-ready only when all required clips exist in both facings, every PNG has alpha transparency, frame rectangles and durations are valid, and visual review confirms identity continuity, clean anatomy, plausible balance/joint motion, clean contacts, stable scale/pivot, no clipped/fused limbs, no frame bleed and no temporal jitter.

Run the normal manifest test:

\`\`\`bash
python tools/validate_sprite_atlas_production.py --root .
\`\`\`

Use \`--require-full\` for the release gate. It must fail until all 29 fighters are complete. Incomplete assets must never displace the current procedural/pose fallback.

## Runtime integration still required

- Load per-character atlases instead of assuming one shared pose atlas.
- Add separate right-hand, left-hand, right-leg and left-leg clip identifiers.
- Resolve left-facing clips from authored frames; do not mirror attacks.
- Use the same clip metadata in Gallery, Atlas Library and live combat rendering.
- Keep simulation, hitboxes, fixed tick and replay data independent of rendering.

## Intended in-game uses

Character select and Gallery idle loops; frame-driven live combat; Atlas Library playback; Training frame-data and hitbox/contact overlays; combo/replay inspection; and character-specific taunts and victory poses.


## Presentation runtime relationship

The shared arcade-presentation layer is downstream from combat and upstream from the native renderer. It can draw deterministic hit sparks, afterimages, camera impulses and post-FX, but none of those records count as authored fighter frames or satisfy clip coverage. The `--require-full` production gate remains mandatory for the final sprite release. Keep gameplay simulation, visual effects and authored character assets as three separate quality gates.

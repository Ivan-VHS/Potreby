# Potreby — production sprite atlas contract

## Current limitation

The native 0.4.0 host has 29 named fighters. The 14 original fighters currently use portrait art and a procedural full-body renderer. The 15 added fighters have one neutral reference pose each in the existing 640×384 atlas. The current live fight renderer still draws its full-body motion procedurally; it does not yet consume independent per-character animation sheets.

The previous “29/29” boards are presentation posters, not frame assets. Their tiny figures cannot be treated as valid animation frames.

## Asset layout

`assets/sprites/characters/<fighter-id>/atlas.png`
`assets/sprites/characters/<fighter-id>/atlas.json`

Each PNG is RGBA with 128×128 frame cells, a stable pivot (64,120), explicit frame rectangles, duration ticks and loop metadata. The atlas metadata is authoritative; a visual preview is never consumed by the game runtime.

## Per-fighter clip contract

20 clip families are registered: idle, walk, run, crouch, jump, dash, backstep, right-hand punch, left-hand punch, right-leg kick, left-leg kick, guard, hit reaction, fall, get-up, combo, special, ultimate, taunt and victory. Every clip requires separately authored right-facing and left-facing sequences. Hand and foot attacks must identify the active limb. A mirrored generic strike cannot satisfy a limb-specific clip.

## Production gate

A fighter may be marked production-ready only when all required clips exist in both facings, each PNG has alpha transparency, frame rectangles and durations are valid, and visual review confirms identity continuity, clean anatomy, plausible balance and joint motion, clean contacts, stable scale/pivot, no clipped or fused limbs, no frame bleed and no temporal jitter.

Run the manifest check:

```bash
python tools/validate_sprite_atlas_production.py --root .
```

Use `--require-full` for the release gate. It must fail until all 29 fighters are complete. Incomplete assets must never displace the current procedural/pose fallback.

## Runtime integration still required

- Load per-character atlases instead of assuming one shared pose atlas.
- Add separate right-hand, left-hand, right-leg and left-leg clip identifiers to the runtime.
- Resolve left-facing clips from authored frames; do not mirror attacks.
- Use the same clip metadata in Gallery, Atlas Library and live combat rendering.
- Keep combat simulation, hitboxes, fixed tick and replay data independent of rendering.

## Intended in-game uses

Character select and Gallery idle loops; frame-driven live combat; Atlas Library playback; Training frame-data and hitbox/contact overlays; combo/replay inspection; and character-specific taunts and victory poses.

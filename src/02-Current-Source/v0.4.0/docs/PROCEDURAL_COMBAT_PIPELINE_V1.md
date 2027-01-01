# Potreby procedural combat pipeline v1

## Combat and round construction

- Fixed simulation step: 60 Hz; eight actions per round and fifteen procedure phases per cell.
- The shared round seed is derived from match seed, fighter IDs and round index.
- CPU choices are weighted by fighter aggression, discipline, range control, combo preference, current health and difficulty.
- Higher difficulty adapts against the opponent's last public plan. The planner never reads hidden or unsubmitted input.
- Plans have a stable checksum and a named intent; sequences suppress three identical choices and cap defensive loops.

## Hitbox geometry

- Hand and Foot have separate authored reach, vertical band, startup and active tick profiles.
- Hurtboxes are anchored to world position and jump height; attack boxes mirror cleanly for left/right facing.
- Static AABB overlap remains the baseline. Previous/current hitbox bounds are also tested with a swept AABB to prevent tunnelling between fixed ticks.
- Guard intentionally produces no attack volume.

## Animation and sprite drawing

- Completed atlas clips remain authoritative. Clip changes retain the previous frame and cross-fade the two frame images over eight simulation ticks.
- Missing clips are routed to a procedural joint-pose fallback instead of a static fighter drawing.
- The fallback blends pose joints over 120 ms and synthesizes silhouettes, limbs, head, gloves, boots and palette accents for idle, approach, retreat, jump, punch, kick, guard, hit-stun and knockout.
- Animation progression pauses during combat hit-stop.

The sprite fallback is runtime-generated vector art. The authored atlas and its transparent PNG pipeline remain unchanged and preferred whenever a complete clip is available.

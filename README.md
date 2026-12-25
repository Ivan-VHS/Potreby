# Potreby Fighter Sprite Runtime — integration kit

<!-- README_LANGUAGE_SWITCHER -->
**Read this in:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->

![Potreby — fighter sprite runtime architecture](docs/readme-preview/overview.svg)

> Architecture illustration, not a live game screenshot or approved sprite artwork.
A small, dependency-free runtime and content contract for a 15-character arcade 2D fighter. It includes frame-based playback, atlas validation, input-buffer combo recognition, and a Canvas 2D adapter.

## What is included

- 15 stable fighter IDs (`fighter-01` … `fighter-15`).
- 42 required animation states per fighter: idle/movement, forward and back dash, jump phases, hand and leg attacks at three strengths, defense/parry, three combo clips, ultimate, fall/knockdown/get-up/lose, hit and combo reactions, taunts, greeting, and six random poses.
- 3 combo definitions per fighter. Each combo uses 3–5 inputs; the recognizer accepts 3–10 input steps.
- `SpriteAtlas`, `AnimationPlayer`, `ComboRecognizer`, and `FighterRuntime` modules.
- Unit tests and command-line validators.
- Two concept references under `assets/concept/` (neither is approved frame art).
- A deterministic PNG atlas packer that builds the 8K atlas and manifest once final frames exist.

## Important art status

The generated sprite sheet reference is 1254×1254 RGBA and is **not** a production 8K atlas. Its miniature figures contain inconsistent details and should not be sliced into game frames. A second image is an annotated concept poster, also not game-ready art. The 8K atlas manifest is deliberately a template with empty frame rectangles. This avoids fabricated crop coordinates and prevents claiming that the character art is finished.

The 15 display names are neutral placeholders. The concept image's character labels are not treated as approved canon for Potreby.

## Run checks

```bash
npm test
npm run check
```

`npm run check:atlas` is expected to report missing frame assignments until the final art is packed. To create the shipping atlas from approved transparent PNG frames, install Pillow and run `python tools/pack_atlas.py --require-all`.

## Asset production target

- Target canvas: 8192×8192 PNG, RGBA, transparent background.
- Default packer cell: 128×192 px; frames that exceed it must use larger cell arguments rather than being distorted.
- Padding: 4 px; keep frame silhouettes comfortably away from cell edges.
- Pivot: center-bottom for grounded actions.
- One common baseline for idle, movement, attacks, guard, reactions, taunts, and knockdowns.
- Never combine multiple distinct animation clips in one frame rectangle. Every frame ID must refer to one clean pose.

## Integration limitation

The Potreby repository and its engine were not available in this task session, and the GitHub connector returned an API rate-limit error. This package is therefore a tested, standalone integration layer—not a commit to the game repository. The exact game-side hook-up still needs the Potreby source tree and its current renderer/input/combat interfaces.

See [`docs/INTEGRATION.md`](docs/INTEGRATION.md) for connection points.

See [`docs/ART_QA.md`](docs/ART_QA.md) for the manual review gate and [`docs/INTEGRATION.md`](docs/INTEGRATION.md) for runtime hooks.

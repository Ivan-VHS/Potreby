# Potreby: game-asset generation quality lane

Use this contract for fighter concepts, portraits, arenas, sprite sheets, combat loops, trailers and game sound assets.

## Prompt examples

```bash
python media_generation/prompt_builder.py --modality image --brief "Full-body fighter concept, consistent silhouette and transparent background"
python media_generation/prompt_builder.py --modality gif --brief "Eight-frame guard-to-counter animation" --motion "Fixed camera, fixed pivot, anticipate/contact/recover"
python media_generation/prompt_builder.py --modality video --brief "Cinematic arena trailer using the current roster"
python media_generation/prompt_builder.py --modality audio --brief "A short layered impact and guard sound effect"
python media_generation/quality_gate.py
python -m unittest discover -s tests -p 'test_media_generation*.py' -v
```

## Integration rules

Generated characters and arenas are game-owned Potreby content. The reusable HopeYouRise engine remains separate. A sprite is not runtime-ready until dimensions, atlas grid, transparent background, pivot, animation timing and import metadata are verified. Art generation cannot silently change collision geometry, hitboxes, hurtboxes, move windows or deterministic simulation data.

Sound prompts describe separate authored asset files; they do not add an audio engine to the application. Human art/audio review and in-game verification are required.

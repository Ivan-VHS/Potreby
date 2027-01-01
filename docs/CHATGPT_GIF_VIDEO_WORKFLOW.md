# Potreby — ChatGPT GIF and Video Workflow

## Purpose

Use ChatGPT to prepare visual explainers and motion assets that remain faithful to this repository's canonical product, content or instructional source. Copy-ready prompts live in `prompts/CHATGPT_GIF_VIDEO_PROMPTS.md`; the machine-readable rules live in `config/chatgpt-motion-profile.v1.json`.

## Workflow

1. Select a single scene, interaction, technique or workflow that is present in the repository.
2. Capture the current UI or gather the canonical asset/source excerpt and evidence.
3. Paste the appropriate prompt into ChatGPT with only approved references.
4. Request a GIF for a compact repeated movement or a video for a multi-step explanation.
5. Review every state, action, label and content detail against the current source.
6. Preserve the prompt, reference asset IDs/paths, output file, review note and hash. Keep generated media out of test evidence unless a test specifically validates that artifact.

## Repository-specific invariants

- Potreby is the consuming game application; HopeYouRise is the separate reusable engine.
- Use only current Potreby fighter/arena assets and combat actions supported by the game.
- The plan screen contains exactly eight ordered Hand/Foot/Guard cells per side; both plans are locked before automatic deterministic resolution.
- Do not imply live manual control during the locked resolution phase.

## Output targets

- **GIF:** fighter idle, stance and short move loops (3–7 seconds).
- **Video:** fighter/arena previews and round-plan explainers (15–45 seconds).
- Keep one primary action per shot; use stable camera and readable timing.
- Preserve a clear starting pose and clean settle. Review loop closure for GIFs.
- Keep product labels and motion anatomy readable at actual playback size.

## Acceptance gate

Check source fidelity, motion continuity, legibility, accessibility, safety, rights and provenance. An illustrative animation is not proof of an implemented feature or a validated real-world technique.

## Integration boundary

Generation is performed manually in the ChatGPT UI. This guide does not assume an undocumented ChatGPT API, automatically upload local media or claim successful generation without a returned file.

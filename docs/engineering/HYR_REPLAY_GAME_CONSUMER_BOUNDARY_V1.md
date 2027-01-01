# HYR replay consumer boundary — Potreby v1

## Authority model

Potreby owns match state, fighters, move definitions, collision meaning, scoring, round transitions, player permissions and balance. HYR owns only the reusable runtime-level byte format, input records and generic state digest. Reaper owns the policy revision and admission rules used by the consuming game.

A replay must never override a current game policy, silently reinterpret an action, or load an untrusted fighter/script. A playback session is read-only with respect to the source replay.

## Admission sequence

1. Verify the selected file size is within HYR_REPLAY_MAX_BYTES.
2. Decode with hyr_replay_decode; reject malformed or unsupported versions before creating a match context.
3. Compare game revision, HYR runtime revision and Reaper policy revision with the consuming build. Default to fail-closed on mismatch.
4. Confirm the replay tick rate matches the deterministic Potreby match profile.
5. Validate player slots and action/button masks using Potreby-owned rules.
6. Reconstruct commands in tick order through the same game command validation path used for live input.
7. Compare available state checkpoints and stop at the first divergence; report tick, expected digest and actual digest.
8. Never promote playback state into an online/server-authoritative match.

## Determinism

Potreby's game-state transition remains the authority. HYR input frames are transport-neutral data; they do not define move cancels, hitboxes, timing windows, damage, recovery, camera state or animation semantics. Those meanings stay in the game's versioned rules.

No floating wall-clock value, render frame rate, audio buffer callback or editor preview event may advance an authoritative replay tick.

## Presentation and audio

Rendering may interpolate between confirmed simulation ticks without writing those values back into the match. Audio cues are derived from confirmed game events and delegated to VentuSample; audio buffers and device state are not replay inputs.

## Acceptance cases

- Matching game/runtime/policy revisions plus valid ordered frames are admitted.
- Unknown format, excessive byte size, duplicate tick/player, decreasing per-player sequence and invalid player ID are rejected.
- A game or policy revision mismatch is surfaced as an explicit compatibility failure.
- The first mismatching state checkpoint terminates deterministic verification with a useful report.
- Re-rendering or changing display refresh rate does not change match-state digests.

This is a consumer contract. It does not claim a Potreby adapter or end-to-end replay playback has already been implemented.
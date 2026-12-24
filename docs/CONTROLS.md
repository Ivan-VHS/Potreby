# Controls and input contract

## Normalized input

The core receives one normalized `InputFrame` for each player and authoritative tick:

| Field | Meaning |
|---|---|
| `move_left` | Move left |
| `move_right` | Move right |
| `attack` | Request the basic attack while controllable |
| `block` | Hold guard while controllable |

Normalization is deterministic: simultaneous left/right cancels movement; block wins over attack in the same tick. The core does not read keyboard keys, gamepads, OS events or DAK APIs.

## Sampling policy

The host adapter samples physical devices and buffers commands by simulation tick. When a render update produces multiple catch-up ticks, the adapter must define whether commands are consumed once, repeated, or taken from a timestamped input queue. The recommended policy is a tick-indexed queue so replay recording observes the exact command consumed by each tick.

Input buffering, command recognition, motion inputs, remapping, controller layouts and accessibility options are not part of the current combat core.

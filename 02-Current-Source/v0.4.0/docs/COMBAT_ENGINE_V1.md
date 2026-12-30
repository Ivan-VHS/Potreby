# Potreby deterministic combat engine v1

Status: implemented as an additional C++20 runtime module and registered test target in the active 02-Current-Source/v0.4.0 build.

## Runtime contract

- Authoritative simulation runs at 60 fixed ticks per second. A render frame never supplies a variable delta to gameplay state.
- Move data is authored as integer startup, active and recovery ticks, with optional per-frame hitboxes, cancel windows, hitstop, hitlag, stun, guard damage, resource cost, invulnerability and armor windows.
- Collision is rectangle-based and deterministic. Contacts are collected before they are applied, allowing trades; priority can resolve a clash when one move is decisively stronger.
- The input history is a bounded 12-tick bitmask ring. input_buffer_ticks selects the active portion of that ring.
- Combo damage uses an integer percentage curve and a configurable floor. Juggle hits are bounded by a round configuration cap.
- Guarding supports mid, low and overhead rules, chip damage, guard gauge, guard break and a separate just-defend window. Parry is a timed edge-triggered action. Armor charges and move-defined invulnerability windows are evaluated before damage.
- Knockdown, wakeup and tech roll use simulation ticks. Hitstop freezes the match clock's fighter updates; per-fighter hitlag is held in the fighter snapshot as a separate timing channel.
- Seeded weighted AI uses an integer PRNG, distance filters and an anti-repeat choice rule. The seed and AI history are included in deterministic snapshots.
- Snapshot restore validates the complete incoming fighter state before changing the active match. A stable FNV-1a state digest is available for replay comparisons.

## Frame convention

move_frame == 0 is the move's initial startup pose. Startup occupies [0, startup), active occupies [startup, startup + active), and recovery occupies the following recovery ticks. A hitbox's first_frame and last_frame are inclusive local move-frame values and must lie inside the active phase. A cancel window is also inclusive. Set both cancel_first and cancel_last to zero to disable cancels.

A zero/zero invulnerability or armor window is disabled. Non-zero windows are inclusive. A move only knocks down when hard_knockdown is true or knockdown_ticks is positive.

## Minimal use

    potreby::CombatEngineV1 match;
    potreby::CombatEngineConfig config;
    config.seed = 0x50545242u;

    potreby::FighterDefinition p1;
    p1.name = "Player 1";
    p1.start_x = 420;
    p1.moves.push_back(potreby::MoveDefinition{
        .id = "jab",
        .command = potreby::ButtonLight
    });

    potreby::FighterDefinition p2;
    p2.name = "Player 2";
    p2.start_x = 760;
    p2.moves = p1.moves;

    match.start(config, p1, p2);
    match.step({potreby::ButtonLight, 0, 0}, {});
    const auto checkpoint = match.save_state();
    const auto checksum = match.state_hash();

## Procedural animation and sprites

procedural_animation.hpp adds fixed-tick pose clips over a 16-joint skeleton, integer tweening, transition blending, palette swapping, nearest-neighbor scaling and a deterministic software sprite rasterizer. Its default clips are synthesized from joint poses (idle, locomotion, attacks, defense, hit reaction, knockdown and wakeup). It does not fabricate hand-drawn frame art or claim that the existing 15 portrait slots contain real animation sequences.

## Boundaries and remaining work

This module is built into the active native target and has its own headless tests. The existing eight-cell procedural match controller remains the default screen-flow controller; this change does not yet replace its legacy combat loop with CombatEngineV1. It is therefore an additional engine implementation, not a claim that every new frame rule is already active in the shipped match flow.

Network transport, packet prediction, peer authentication, input delay negotiation and full rollback-session orchestration are not included. Snapshot save/restore and deterministic re-simulation provide the local substrate only. Audio waveform synthesis remains outside Potreby's gameplay boundary. Production-quality character art, skeletal skinning weights, full inverse kinematics and hand-authored per-character animation clips still require authored assets and runtime integration. Stage camera, parallax and final rendering effects remain presentation-layer work.

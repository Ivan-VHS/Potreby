#!/usr/bin/env python3
"""Validate the Potreby 29-fighter deterministic motion library contract."""

from __future__ import annotations

import argparse
import json
import math
import sys
from pathlib import Path


def fail(message: str) -> int:
    print(f"[FAIL] {message}", file=sys.stderr)
    return 1


def finite_profile_value(value: object) -> bool:
    return type(value) in (int, float) and math.isfinite(value) and 0.2 <= value <= 2.0


def valid_frame_count(value: object) -> bool:
    return type(value) is int and 4 <= value <= 16


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--roster", type=Path, required=True)
    args = parser.parse_args()

    try:
        manifest = json.loads(args.manifest.read_text(encoding="utf-8"))
        roster = json.loads(args.roster.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return fail(f"cannot read motion inputs: {exc}")

    if not isinstance(manifest, dict) or not isinstance(roster, dict):
        return fail("motion manifest and roster roots must be JSON objects")
    if manifest.get("schema") != "potreby.fighter-motion-library.v1":
        return fail("unexpected motion manifest schema")
    if manifest.get("runtime") != "deterministic-60hz-skeletal-pose-frames":
        return fail("runtime contract must declare deterministic frame sampling")
    if (type(manifest.get("fighter_count")) is not int or manifest["fighter_count"] != 29
            or type(manifest.get("roster_capacity")) is not int or manifest["roster_capacity"] != 30):
        return fail("roster contract must declare 29 fighters and 30 slots")
    if type(manifest.get("reserved_slot")) is not int or manifest["reserved_slot"] != 30:
        return fail("slot 30 must remain reserved")

    original_fighters = roster.get("original_fighters", [])
    added_fighters = roster.get("added_fighters", [])
    fighters = manifest.get("profiles", [])
    if (not isinstance(original_fighters, list) or not isinstance(added_fighters, list)
            or not isinstance(fighters, list)):
        return fail("roster fighter lists and motion profiles must be arrays")
    expected_fighters = original_fighters + added_fighters
    if (not all(isinstance(fighter, dict) for fighter in expected_fighters)
            or not all(isinstance(fighter, dict) for fighter in fighters)):
        return fail("every roster and motion profile entry must be an object")
    if len(expected_fighters) != 29 or len(fighters) != 29:
        return fail("both roster and motion library must contain exactly 29 fighters")

    expected_ids = [fighter.get("id") for fighter in expected_fighters]
    if (not all(isinstance(fighter_id, str) and fighter_id for fighter_id in expected_ids)
            or len(expected_ids) != len(set(expected_ids))):
        return fail("roster IDs must be non-empty and unique")
    expected_by_id = {fighter.get("id"): fighter for fighter in expected_fighters}
    seen_ids: set[str] = set()
    seen_names: set[str] = set()
    global_clips = manifest.get("clips", [])
    if not isinstance(global_clips, list) or not all(isinstance(clip, dict) for clip in global_clips):
        return fail("global clips must be an array of objects")
    clip_names = [clip.get("name") for clip in global_clips]
    if (len(clip_names) != 33
            or not all(isinstance(name, str) and name for name in clip_names)
            or len(set(clip_names)) != len(clip_names)):
        return fail("motion contract must contain 33 unique clip definitions")
    if not {"punch_right_hand", "punch_left_hand", "kick_right_leg", "kick_left_leg"}.issubset(clip_names):
        return fail("right/left hand and leg clips must remain separate")

    for clip in global_clips:
        if not valid_frame_count(clip.get("frame_count")):
            return fail(f"invalid global frame count for {clip.get('name')}")
        if clip.get("source") != "runtime-skeletal":
            return fail(f"unexpected global frame source for {clip.get('name')}")
    clip_lookup = {clip["name"]: clip for clip in global_clips}
    for fighter in fighters:
        fighter_id = fighter.get("id")
        name = fighter.get("name")
        if fighter_id not in expected_by_id or fighter_id in seen_ids:
            return fail(f"unknown or duplicate fighter ID: {fighter_id}")
        expected = expected_by_id[fighter_id]
        if name != expected.get("name"):
            return fail(f"display name mismatch for {fighter_id}")
        if name in seen_names:
            return fail(f"duplicate display name: {name}")
        seen_ids.add(fighter_id)
        seen_names.add(name)

        slot = fighter.get("slot")
        expected_slot = expected.get("slot", expected.get("fighter_id"))
        if type(slot) is not int or type(expected_slot) is not int or slot != expected_slot:
            return fail(f"slot mismatch for {name}: {slot}")

        profile = fighter.get("motion_profile", {})
        if not isinstance(profile, dict):
            return fail(f"motion profile for {name} must be an object")
        required_profile = (
            "stride", "reach", "kick_lift", "forward_lean",
            "idle_bob", "cadence", "guard_height", "weight",
        )
        for key in required_profile:
            value = profile.get(key)
            if not finite_profile_value(value):
                return fail(f"invalid {key} motion profile for {name}")

        clips = fighter.get("clips", [])
        if not isinstance(clips, list):
            return fail(f"{name} clips must be an array")
        if len(clips) != len(global_clips):
            return fail(f"{name} does not declare all 33 motion clips")
        if not all(isinstance(clip, dict) for clip in clips):
            return fail(f"{name} clip entries must be objects")
        fighter_clip_names = [clip.get("name") for clip in clips]
        if fighter_clip_names != clip_names:
            return fail(f"{name} clip order differs from the global contract")
        for clip in clips:
            global_clip = clip_lookup.get(clip.get("name"))
            if global_clip is None or not valid_frame_count(clip.get("frame_count")):
                return fail(f"invalid frame count in {name}/{clip.get('name')}")
            if clip.get("frame_count") != global_clip.get("frame_count"):
                return fail(f"frame count mismatch in {name}/{clip.get('name')}")
            if not 4 <= clip["frame_count"] <= 16:
                return fail(f"invalid frame count in {name}/{clip.get('name')}")
            if clip.get("source") != "runtime-skeletal":
                return fail(f"unexpected frame source for {name}/{clip.get('name')}")

    if seen_ids != set(expected_by_id):
        return fail("motion manifest is missing one or more roster IDs")

    policy = manifest.get("clip_policy", {})
    if not isinstance(policy, dict):
        return fail("clip_policy must be an object")
    if policy.get("authored_png_sheets") is not False:
        return fail("manifest must not claim unauthored PNG sheets")
    if policy.get("right_left_limbs") != "separate clip IDs and independently tracked attack-side state":
        return fail("independent anatomical side policy is missing")

    print("Potreby motion manifest valid: 29 fighters x 33 clips = 957 clip tracks.")
    print("Right/left hand and leg sequences are distinct; slot 30 remains reserved.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

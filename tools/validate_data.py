#!/usr/bin/env python3
"""Validate the versioned Potreby project data using only the Python standard library."""

from __future__ import annotations

import json
import sys
from pathlib import Path
from typing import Any


REPOSITORY_ROOT = Path(__file__).resolve().parents[1]
SOURCE_ROOT = REPOSITORY_ROOT / "02-Current-Source" / "v0.4.0"


class ValidationError(Exception):
    """Raised when an authoritative project data contract is inconsistent."""


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValidationError(message)


def load_json(path: Path) -> dict[str, Any]:
    require(path.is_file(), f"required file is missing: {path.relative_to(REPOSITORY_ROOT)}")
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise ValidationError(f"cannot read valid UTF-8 JSON from {path}: {error}") from error
    require(isinstance(value, dict), f"top-level JSON value must be an object: {path}")
    return value


def resolve_source_path(relative_path: str, label: str) -> Path:
    candidate = Path(relative_path)
    require(not candidate.is_absolute(), f"{label} must be repository-relative: {relative_path}")

    # Some source manifests intentionally reference repository-level assets
    # (for example ../../Manifests/audio-source-library.v1.json). Resolve those
    # references, but never allow them to escape the repository checkout.
    resolved = (SOURCE_ROOT / candidate).resolve()
    repository_root = REPOSITORY_ROOT.resolve()
    require(resolved.is_relative_to(repository_root), f"{label} escapes the repository: {relative_path}")
    require(resolved.is_file(), f"{label} points to a missing file: {relative_path}")
    return resolved


def main() -> int:
    project = load_json(SOURCE_ROOT / "project.json")
    fighters_data = load_json(SOURCE_ROOT / "data" / "fighters.v1.json")
    arenas_data = load_json(SOURCE_ROOT / "data" / "arenas.v1.json")
    roster_data = load_json(SOURCE_ROOT / "assets" / "fighters" / "fighter_roster_30.json")
    motion_data = load_json(SOURCE_ROOT / "assets" / "fighters" / "production-motion-library.v1.json")

    require(project.get("schema") == "potreby.project.v1", "unexpected project schema")
    require(fighters_data.get("schema") == "potreby.fighters.v1", "unexpected fighter schema")
    require(arenas_data.get("schema") == "potreby.arenas.v1", "unexpected arena schema")

    roster = project.get("roster")
    fighters = fighters_data.get("fighters")
    arenas = arenas_data.get("arenas")
    require(isinstance(roster, list) and roster, "project roster must be a non-empty array")
    require(isinstance(fighters, list) and fighters, "fighters must be a non-empty array")
    require(isinstance(arenas, list) and arenas, "arenas must be a non-empty array")
    require(len(roster) == len(set(roster)), "project roster contains duplicate IDs")

    fighter_ids = [fighter.get("id") for fighter in fighters]
    require(all(isinstance(item, str) and item for item in fighter_ids), "every fighter needs a stable string ID")
    require(len(fighter_ids) == len(set(fighter_ids)), "fighter data contains duplicate IDs")
    require(fighter_ids == roster, "fighter data order/IDs do not match project.json roster")

    # One roster contract binds project metadata, gameplay data and motion profiles.
    original_fighters = roster_data.get("original_fighters")
    added_fighters = roster_data.get("added_fighters")
    require(isinstance(original_fighters, list) and isinstance(added_fighters, list),
            "expanded fighter roster must contain original_fighters and added_fighters arrays")
    roster_records = original_fighters + added_fighters
    roster_ids = [fighter.get("id") for fighter in roster_records]
    require(len(roster_records) == 29 and len(set(roster_ids)) == 29,
            "the active Potreby roster must contain 29 unique fighters")
    require(roster_data.get("active_named_fighters") == 29 and
            roster_data.get("roster_capacity") == 30,
            "expanded roster must declare 29 fighters and 30 slots")
    reserve = roster_data.get("reserve_slot", {})
    require(reserve.get("slot") == 30 and reserve.get("status") == "reserved" and
            reserve.get("selectable") is False,
            "roster slot 30 must remain reserved and non-selectable")
    require(project.get("roster") == roster_ids and fighter_ids == roster_ids,
            "project and fighter data must match expanded roster order and IDs")

    profiles = motion_data.get("profiles")
    clip_definitions = motion_data.get("clips")
    require(motion_data.get("schema") == "potreby.fighter-motion-library.v1",
            "unexpected fighter motion library schema")
    require(motion_data.get("fighter_count") == 29 and
            motion_data.get("roster_capacity") == 30 and
            motion_data.get("reserved_slot") == 30,
            "motion library must cover 29 fighters and preserve slot 30")
    require(isinstance(profiles, list) and
            [profile.get("id") for profile in profiles] == roster_ids,
            "motion profiles must match the expanded roster order and IDs")
    require(isinstance(clip_definitions, list) and len(clip_definitions) == 33,
            "motion library must define all 33 shared animation clips")
    for profile in profiles:
        clips = profile.get("clips")
        require(isinstance(clips, list) and len(clips) == 33,
                f"{profile.get('name', profile.get('id'))} must declare 33 motion clips")

    numeric_ids = [fighter.get("fighter_id") for fighter in fighters]
    require(all(isinstance(item, int) and item > 0 for item in numeric_ids), "fighter_id values must be positive integers")
    require(len(numeric_ids) == len(set(numeric_ids)), "fighter_id values must be unique")

    portrait_keys: list[tuple[str, int]] = []
    added_by_id = {fighter["id"]: fighter for fighter in added_fighters}
    original_ids = {fighter["id"] for fighter in original_fighters}
    for fighter in fighters:
        portrait = fighter.get("portrait")
        require(isinstance(portrait, dict), f"{fighter['id']} is missing its portrait descriptor")
        atlas_path = portrait.get("atlas")
        require(isinstance(atlas_path, str) and atlas_path, f"{fighter['id']} has no atlas path")
        if atlas_path == "assets/fighters/combat_pose_atlas.png":
            # The expanded pose atlas is assembled into the build tree from
            # checked-in base64 source parts; it is intentionally not tracked
            # as a generated PNG in the source package.
            atlas_parts = SOURCE_ROOT / "assets" / "fighters" / "combat_pose_atlas.b64"
            require(atlas_parts.is_dir() and any(atlas_parts.glob("part-*.txt")),
                    f"{fighter['id']} generated pose atlas source parts are missing")
            added_entry = added_by_id.get(fighter["id"])
            require(added_entry is not None,
                    f"{fighter['id']} pose atlas entry is absent from the expanded roster")
            require(portrait.get("index") == added_entry.get("atlas_slot", 0) - 1,
                    f"{fighter['id']} pose atlas index does not match its roster slot")
        else:
            resolve_source_path(atlas_path, f"{fighter['id']} portrait atlas")
            require(fighter["id"] in original_ids,
                    f"{fighter['id']} uses an unregistered original portrait entry")

        index = portrait.get("index")
        cell = portrait.get("cell")
        require(isinstance(index, int) and index >= 0, f"{fighter['id']} has an invalid portrait index")
        require(isinstance(cell, int) and cell > 0, f"{fighter['id']} has an invalid portrait cell size")
        portrait_keys.append((atlas_path, index))

    require(len(portrait_keys) == len(set(portrait_keys)),
            "portrait indices must be unique within each atlas")

    arena_ids = [arena.get("id") for arena in arenas]
    require(all(isinstance(item, int) and item > 0 for item in arena_ids), "arena IDs must be positive integers")
    require(len(arena_ids) == len(set(arena_ids)), "arena IDs must be unique")
    require(arenas_data.get("count") == len(arenas), "arenas.v1.json count does not match its records")
    require(project.get("stage_count") == len(arenas), "project stage_count does not match arena data")

    runtime = project.get("canonical_runtime", {})
    require(runtime.get("language") == "C++20" and runtime.get("source_extension") == ".cpp",
            "the active canonical host must be the native C++20 runtime")
    require(runtime.get("simulation_rate_hz") == 60,
            "canonical simulation rate must remain 60 Hz")
    require(runtime.get("round_model") ==
            "eight-cells-three-actions-automatic-procedural-resolution",
            "the canonical round must retain eight planned cells and three automatic actions")
    require(runtime.get("input_model") == "pre-round-plan-and-resolve",
            "combat input must remain locked before automatic round resolution")

    content_policy = project.get("content_policy", {})
    require(content_policy.get("allow_audio_production_modules") is False,
            "Potreby must not declare an audio production module")
    require(content_policy.get("online_pvp_claimed") is False,
            "online PvP must not be claimed by this source snapshot")

    source_of_truth = project.get("source_of_truth")
    require(isinstance(source_of_truth, dict) and source_of_truth,
            "project source_of_truth map is missing")
    for label, relative_path in source_of_truth.items():
        require(isinstance(relative_path, str) and relative_path,
                f"source_of_truth entry {label} must be a non-empty path")
        resolve_source_path(relative_path, f"source_of_truth.{label}")

    print(f"OK: {len(fighters)} fighters, {len(arenas)} arenas, 60 Hz target")
    print(f"OK: {len(source_of_truth)} source-of-truth paths resolve inside the repository")
    print("OK: no audio-production or online-PvP capability is claimed")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except ValidationError as error:
        print(f"DATA VALIDATION FAILED: {error}", file=sys.stderr)
        raise SystemExit(1)

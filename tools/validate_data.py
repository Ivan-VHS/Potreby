#!/usr/bin/env python3
"""Validate the versioned Potreby project data using only the Python standard library."""

from __future__ import annotations

import json
import struct
import sys
import zlib
from pathlib import Path, PureWindowsPath
from typing import Any


REPOSITORY_ROOT = Path(__file__).resolve().parents[1]
SOURCE_ROOT = REPOSITORY_ROOT / "02-Current-Source" / "v0.4.0"


class ValidationError(Exception):
    """Raised when an authoritative project data contract is inconsistent."""


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValidationError(message)


def is_integer(value: Any) -> bool:
    """Return true only for JSON integer values, not Python booleans."""
    return type(value) is int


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
    require(not candidate.is_absolute(), f"{label} must be a relative path: {relative_path}")

    # Some source manifests intentionally reference repository-level assets
    # (for example ../../Manifests/audio-source-library.v1.json). Resolve those
    # references, but never allow them to escape the repository checkout.
    resolved = (SOURCE_ROOT / candidate).resolve()
    repository_root = REPOSITORY_ROOT.resolve()
    require(resolved.is_relative_to(repository_root), f"{label} escapes the repository: {relative_path}")
    require(resolved.is_file(), f"{label} points to a missing file: {relative_path}")
    return resolved


def png_dimensions(path: Path, label: str) -> tuple[int, int]:
    """Read and CRC-check the PNG signature and IHDR without loading image data."""
    try:
        with path.open("rb") as stream:
            header = stream.read(33)
    except OSError as error:
        raise ValidationError(f"cannot read {label}: {error}") from error
    require(len(header) == 33, f"{label} has a truncated PNG header")
    require(
        header[:8] == b"\x89PNG\r\n\x1a\n"
        and header[8:12] == b"\x00\x00\x00\r"
        and header[12:16] == b"IHDR",
        f"{label} is not a canonical PNG with an IHDR chunk",
    )
    width, height = struct.unpack(">II", header[16:24])
    expected_crc = struct.unpack(">I", header[29:33])[0]
    actual_crc = zlib.crc32(header[12:29]) & 0xFFFFFFFF
    require(width > 0 and height > 0, f"{label} has zero dimensions")
    require(expected_crc == actual_crc, f"{label} has an invalid PNG IHDR checksum")
    return width, height


def main() -> int:
    project = load_json(SOURCE_ROOT / "project.json")
    fighters_data = load_json(SOURCE_ROOT / "data" / "fighters.v1.json")
    arenas_data = load_json(SOURCE_ROOT / "data" / "arenas.v1.json")
    roster_data = load_json(SOURCE_ROOT / "assets" / "fighters" / "fighter_roster_30.json")
    motion_data = load_json(SOURCE_ROOT / "assets" / "fighters" / "production-motion-library.v1.json")

    require(project.get("schema") == "potreby.project.v1", "unexpected project schema")
    require(project.get("product") == "Duck", "the target OS product name must be Duck")
    round_plan_schema = load_json(SOURCE_ROOT / "schemas" / "round-plan.v1.schema.json")
    require(round_plan_schema.get("$id", "").endswith("/round-plan.v1.schema.json") and
            round_plan_schema.get("title") == "Potreby deterministic round plan",
            "round-plan schema identity is missing or inconsistent")
    round_plan_properties = round_plan_schema.get("properties", {})
    action_schema = round_plan_properties.get("actions", {})
    action_items = action_schema.get("items", {})
    require(round_plan_schema.get("additionalProperties") is False and
            action_schema.get("minItems") == 8 and action_schema.get("maxItems") == 8 and
            set(action_items.get("enum", [])) == {"Hand", "Foot", "Guard"},
            "agent round plans must contain exactly eight Hand/Foot/Guard cells")
    valid_round_plan = {
        "schema": "potreby.round-plan.v1",
        "fighter_id": "ivan",
        "planner_id": "deterministic-cpu.v1",
        "seed": 1347702354,
        "actions": ["Guard", "Hand", "Foot", "Guard", "Hand", "Foot", "Guard", "Hand"],
    }
    def accepts_round_plan(value: Any) -> bool:
        if not isinstance(value, dict) or set(value) != set(round_plan_schema.get("required", [])):
            return False
        seed = value.get("seed")
        actions = value.get("actions")
        fighter_id = value.get("fighter_id")
        planner_id = value.get("planner_id")
        return (
            value.get("schema") == "potreby.round-plan.v1"
            and isinstance(fighter_id, str) and bool(fighter_id)
            and isinstance(planner_id, str) and 0 < len(planner_id) <= 96
            and is_integer(seed) and 0 <= seed <= 4294967295
            and isinstance(actions, list) and len(actions) == 8
            and all(action in {"Hand", "Foot", "Guard"} for action in actions)
        )
    require(accepts_round_plan(valid_round_plan), "canonical eight-cell round-plan fixture must be accepted")
    invalid_round_plan = dict(valid_round_plan, actions=valid_round_plan["actions"][:-1])
    require(not accepts_round_plan(invalid_round_plan), "round-plan validator must reject seven-cell plans")
    invalid_round_plan = dict(valid_round_plan, actions=valid_round_plan["actions"] + ["Punch"])
    require(not accepts_round_plan(invalid_round_plan), "round-plan validator must reject unknown combat actions")
    invalid_round_plan = dict(valid_round_plan, seed=True)
    require(not accepts_round_plan(invalid_round_plan), "round-plan validator must reject boolean seeds")
    production_engine = project.get("production_engine")
    require(isinstance(production_engine, dict), "production_engine target descriptor is missing")
    require(production_engine.get("name") == "Godot" and production_engine.get("version") == "4.8",
            "the approved production editor/runtime target must remain Godot 4.8")
    require(production_engine.get("status") == "approved-migration-target-not-yet-integrated",
            "Godot must not be claimed as the active host before the GDExtension migration passes")
    native_core = production_engine.get("native_core", {})
    require(native_core.get("integration") == "GDExtension" and
            native_core.get("combat_authority") == "source/procedural_combat.cpp" and
            native_core.get("tick_rate_hz") == 60,
            "Godot must preserve the existing C++20 deterministic combat core as the 60 Hz authority")
    agent_layer = production_engine.get("agent_layer", {})
    require(agent_layer.get("behavior_authoring") == "LimboAI" and
            agent_layer.get("version_line") == "1.9.x" and
            agent_layer.get("planning_boundary") == "pre-round-plan-only" and
            agent_layer.get("plan_contract") == "eight-cells-hand-foot-guard" and
            agent_layer.get("local_llm") == "optional-non-authoritative-development-tooling",
            "the agent layer must emit validated eight-cell plans before deterministic combat begins")
    require(fighters_data.get("schema") == "potreby.fighters.v1", "unexpected fighter schema")
    require(arenas_data.get("schema") == "potreby.arenas.v1", "unexpected arena schema")

    roster = project.get("roster")
    fighters = fighters_data.get("fighters")
    arenas = arenas_data.get("arenas")
    require(isinstance(roster, list) and roster, "project roster must be a non-empty array")
    require(isinstance(fighters, list) and fighters, "fighters must be a non-empty array")
    require(isinstance(arenas, list) and arenas, "arenas must be a non-empty array")
    require(all(isinstance(item, str) and item for item in roster),
            "project roster must contain non-empty string IDs")
    require(len(roster) == len(set(roster)), "project roster contains duplicate IDs")
    require(all(isinstance(fighter, dict) for fighter in fighters),
            "every fighter entry must be an object")
    require(all(isinstance(arena, dict) for arena in arenas),
            "every arena entry must be an object")

    artwork = project.get("artwork")
    require(isinstance(artwork, dict), "artwork descriptor must be an object")
    atlas_relative = artwork.get("portrait_atlas")
    require(isinstance(atlas_relative, str) and atlas_relative,
            "artwork portrait_atlas must be a non-empty path")
    require(fighters_data.get("portrait_atlas") == atlas_relative,
            "project and fighter data must reference the same portrait atlas")
    tile_size = artwork.get("tile_size")
    require(isinstance(tile_size, list) and len(tile_size) == 2
            and all(is_integer(value) and value > 0 for value in tile_size),
            "artwork tile_size must contain two positive integer dimensions")
    tile_width, tile_height = tile_size
    atlas_file = resolve_source_path(atlas_relative, "artwork portrait_atlas")
    atlas_width, atlas_height = png_dimensions(atlas_file, "portrait atlas")
    require(atlas_width % tile_width == 0 and atlas_height % tile_height == 0,
            "portrait atlas dimensions must be exact multiples of tile_size")
    atlas_capacity = (atlas_width // tile_width) * (atlas_height // tile_height)
    require(is_integer(artwork.get("portrait_count"))
            and artwork["portrait_count"] == len(fighters),
            "artwork portrait_count must match the named fighter roster")
    require(is_integer(artwork.get("portrait_count"))
            and artwork["portrait_count"] <= atlas_capacity,
            "portrait atlas does not contain enough cells for the roster")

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
    require(all(is_integer(item) and item > 0 for item in numeric_ids), "fighter_id values must be positive integers")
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
    require(all(is_integer(item) and item > 0 for item in arena_ids), "arena IDs must be positive integers")
    require(len(arena_ids) == len(set(arena_ids)), "arena IDs must be unique")
    require(is_integer(arenas_data.get("count")) and arenas_data["count"] == len(arenas),
            "arenas.v1.json count does not match its records")
    require(is_integer(project.get("stage_count")) and project["stage_count"] == len(arenas),
            "project stage_count does not match arena data")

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

    content_policy = project.get("content_policy")
    require(isinstance(content_policy, dict), "content_policy must be an object")
    require(content_policy.get("allow_audio_production_modules") is False,
            "Potreby must not declare an audio production module")
    require(content_policy.get("allow_audio_playback") is False and
            content_policy.get("runtime_audio_claimed") is False,
            "Potreby must not compile, package or claim an audio runtime module")
    require(content_policy.get("online_pvp_claimed") is False,
            "online PvP must not be claimed by this source snapshot")

    source_of_truth = project.get("source_of_truth")
    require(isinstance(source_of_truth, dict) and source_of_truth,
            "project source_of_truth map is missing")
    require(source_of_truth.get("round_plan_schema") == "schemas/round-plan.v1.schema.json",
            "project source map must bind the authoritative round-plan schema")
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

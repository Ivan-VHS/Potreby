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
    windows_candidate = PureWindowsPath(relative_path)
    require(
        "\\" not in relative_path
        and not candidate.is_absolute()
        and not windows_candidate.is_absolute()
        and not windows_candidate.drive
        and all(part not in ("", ".", "..") for part in relative_path.split("/")),
        f"{label} must be a canonical repository-relative path: {relative_path}",
    )

    resolved = (SOURCE_ROOT / candidate).resolve()
    source_root = SOURCE_ROOT.resolve()
    require(resolved.is_relative_to(source_root), f"{label} escapes the source package: {relative_path}")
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

    require(project.get("schema") == "potreby.project.v1", "unexpected project schema")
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

    numeric_ids = [fighter.get("fighter_id") for fighter in fighters]
    require(all(is_integer(item) and item > 0 for item in numeric_ids), "fighter_id values must be positive integers")
    require(len(numeric_ids) == len(set(numeric_ids)), "fighter_id values must be unique")

    portrait_indices: list[int] = []
    for fighter in fighters:
        portrait = fighter.get("portrait")
        require(isinstance(portrait, dict), f"{fighter['id']} is missing its portrait descriptor")
        atlas_path = portrait.get("atlas")
        require(atlas_path == atlas_relative,
                f"{fighter['id']} portrait must use the canonical project atlas")
        index = portrait.get("index")
        cell = portrait.get("cell")
        require(is_integer(index) and 0 <= index < atlas_capacity,
                f"{fighter['id']} portrait index is outside the atlas")
        require(is_integer(cell) and cell == tile_width == tile_height,
                f"{fighter['id']} portrait cell must match the square project tile_size")
        portrait_indices.append(index)

    require(len(portrait_indices) == len(set(portrait_indices)), "portrait atlas indices must be unique")

    arena_ids = [arena.get("id") for arena in arenas]
    require(all(is_integer(item) and item > 0 for item in arena_ids), "arena IDs must be positive integers")
    require(len(arena_ids) == len(set(arena_ids)), "arena IDs must be unique")
    require(is_integer(arenas_data.get("count")) and arenas_data["count"] == len(arenas),
            "arenas.v1.json count does not match its records")
    require(is_integer(project.get("stage_count")) and project["stage_count"] == len(arenas),
            "project stage_count does not match arena data")

    runtime = project.get("canonical_runtime")
    require(isinstance(runtime, dict), "canonical_runtime must be an object")
    require(is_integer(runtime.get("simulation_rate_hz")) and runtime["simulation_rate_hz"] == 60,
            "canonical simulation rate must remain the integer 60 Hz")

    content_policy = project.get("content_policy")
    require(isinstance(content_policy, dict), "content_policy must be an object")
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
    print(f"OK: {len(source_of_truth)} source-of-truth paths resolve inside v0.4.0")
    print("OK: no audio-production or online-PvP capability is claimed")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except ValidationError as error:
        print(f"DATA VALIDATION FAILED: {error}", file=sys.stderr)
        raise SystemExit(1)

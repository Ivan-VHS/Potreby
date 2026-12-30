#!/usr/bin/env python3
"""Build Potreby's authored, per-fighter frame atlases and C++ AnimationCatalog bindings.

Authoring layout:
  <source-root>/<fighter-id>/<clip-id>/clip.json
  <source-root>/<fighter-id>/<clip-id>/right/000.png
  <source-root>/<fighter-id>/<clip-id>/left/000.png

clip.json requires source, license, loop and duration_ticks. Only complete
right/left sequences that satisfy the canonical frame contract are imported.
All missing or unlicensed clips remain on the existing procedural fallback.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import re
import sys
from pathlib import Path
from typing import Any

from build_directional_fighter_atlases import decode_png_rgba, encode_png_rgba

FRAME_WIDTH = 128
FRAME_HEIGHT = 128
ATLAS_COLUMNS = 8
MAX_ATLAS_ROWS = 256

CLIP_ENUM = {
    "ready_pose": "ReadyPose",
    "idle": "Idle",
    "walk": "Walk",
    "run": "Run",
    "dash": "Dash",
    "jump_start": "JumpStart",
    "jump_flight": "JumpFlight",
    "jump_land": "JumpLand",
    "backstep": "Backstep",
    "punch_hand": "PunchHand",
    "kick_foot": "KickFoot",
    "guard": "Guard",
    "combo_03": "Combo03",
    "combo_04": "Combo04",
    "combo_05": "Combo05",
    "combo_06": "Combo06",
    "combo_07": "Combo07",
    "combo_08": "Combo08",
    "combo_09": "Combo09",
    "combo_10": "Combo10",
    "special": "Special",
    "ultimate": "Ultimate",
    "hit_react": "HitReact",
    "combo_react": "ComboReact",
    "fall": "Fall",
    "defeat": "Defeat",
    "taunt": "Taunt",
    "mockery": "Mockery",
    "greeting": "Greeting",
    "reaction": "Reaction",
    "random_pose": "RandomPose",
}

DEFAULT_LOOPS = {
    "idle", "walk", "run", "guard", "random_pose",
}


def natural_key(path: Path) -> list[object]:
    return [
        int(part) if part.isdigit() else part.casefold()
        for part in re.split(r"(\d+)", path.name)
    ]


def load_object(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise ValueError(f"{path}: expected a JSON object")
    return value


def load_roster(path: Path) -> list[dict[str, Any]]:
    payload = load_object(path)
    fighters = list(payload.get("original_fighters", [])) + list(
        payload.get("added_fighters", [])
    )
    if len(fighters) != 29:
        raise ValueError("canonical roster must contain exactly 29 named fighters")
    ids = [fighter.get("id") for fighter in fighters]
    slots = [fighter.get("slot") for fighter in fighters]
    if len(set(ids)) != 29 or any(not isinstance(item, str) or not item for item in ids):
        raise ValueError("fighter IDs must be unique non-empty strings")
    if slots != list(range(1, 30)):
        raise ValueError("fighter slots must be ordered and contiguous from 1 to 29")
    return fighters


def read_rgba(path: Path, require_opencv: bool) -> tuple[int, int, bytes]:
    data = path.read_bytes()
    width, height, rgba = decode_png_rgba(data)
    if (width, height) != (FRAME_WIDTH, FRAME_HEIGHT):
        raise ValueError(
            f"{path}: frame must be {FRAME_WIDTH}x{FRAME_HEIGHT}, got {width}x{height}"
        )
    if not any(rgba[offset] < 255 for offset in range(3, len(rgba), 4)):
        raise ValueError(f"{path}: PNG has no transparent pixels")

    try:
        import cv2  # type: ignore[import-not-found]
    except ImportError:
        if require_opencv:
            raise ValueError("--require-opencv was set, but cv2 is not installed")
    else:
        image = cv2.imread(str(path), cv2.IMREAD_UNCHANGED)
        if image is None or image.shape[:2] != (FRAME_HEIGHT, FRAME_WIDTH):
            raise ValueError(f"{path}: OpenCV could not decode the expected frame size")
        if len(image.shape) != 3 or image.shape[2] != 4:
            raise ValueError(f"{path}: OpenCV expects an RGBA/BGRA image with alpha")
        if not (image[:, :, 3] < 255).any():
            raise ValueError(f"{path}: OpenCV alpha QA found an opaque frame")
    return width, height, rgba


def load_clip(
    fighter_id: str,
    clip_id: str,
    clip_root: Path,
    required_frames: int,
    require_opencv: bool,
) -> tuple[dict[str, Any] | None, str]:
    metadata_path = clip_root / "clip.json"
    if not metadata_path.is_file():
        return None, "missing_clip_metadata"

    metadata = load_object(metadata_path)
    source = metadata.get("source")
    license_id = metadata.get("license")
    if not isinstance(source, str) or not source.strip():
        return None, "missing_source_provenance"
    if not isinstance(license_id, str) or not license_id.strip():
        return None, "missing_license_provenance"

    right_paths = sorted((clip_root / "right").glob("*.png"), key=natural_key)
    left_paths = sorted((clip_root / "left").glob("*.png"), key=natural_key)
    if len(right_paths) < required_frames or len(left_paths) < required_frames:
        return None, "incomplete_directional_sequences"

    right_paths = right_paths[:required_frames]
    left_paths = left_paths[:required_frames]
    right_frames = [read_rgba(path, require_opencv)[2] for path in right_paths]
    left_frames = [read_rgba(path, require_opencv)[2] for path in left_paths]

    frame_durations = metadata.get("frame_durations")
    if frame_durations is None:
        duration = metadata.get("duration_ticks", 6)
        if not isinstance(duration, int) or not 1 <= duration <= 65535:
            return None, "invalid_duration_ticks"
        durations = [duration] * required_frames
    else:
        if (
            not isinstance(frame_durations, list)
            or len(frame_durations) < required_frames
            or any(
                not isinstance(value, int) or value < 1 or value > 65535
                for value in frame_durations[:required_frames]
            )
        ):
            return None, "invalid_frame_durations"
        durations = frame_durations[:required_frames]

    loop = metadata.get("loop", clip_id in DEFAULT_LOOPS)
    if not isinstance(loop, bool):
        return None, "invalid_loop_flag"

    return {
        "fighter_id": fighter_id,
        "clip_id": clip_id,
        "source": source.strip(),
        "license": license_id.strip(),
        "loop": loop,
        "durations": durations,
        "right": right_frames,
        "left": left_frames,
        "source_files": [str(metadata_path), *map(str, right_paths), *map(str, left_paths)],
    }, "complete"


def blank_page() -> tuple[int, int, bytes]:
    return FRAME_WIDTH, FRAME_HEIGHT, bytes(FRAME_WIDTH * FRAME_HEIGHT * 4)


def build_fighter_page(
    fighter_index: int,
    fighter_id: str,
    complete_clips: list[dict[str, Any]],
    output_dir: Path,
) -> tuple[str, list[dict[str, Any]], list[dict[str, str]]]:
    page_rgba = bytearray()
    clip_records: list[dict[str, Any]] = []
    provenance: list[dict[str, str]] = []
    frame_cursor = 0

    for clip in complete_clips:
        frame_records = []
        for index, (right_rgba, left_rgba, duration) in enumerate(
            zip(clip["right"], clip["left"], clip["durations"], strict=True)
        ):
            right_slot = frame_cursor
            left_slot = frame_cursor + 1
            frame_cursor += 2
            frame_records.append(
                {
                    "right_slot": right_slot,
                    "left_slot": left_slot,
                    "duration_ticks": duration,
                    "width": FRAME_WIDTH,
                    "height": FRAME_HEIGHT,
                }
            )
            page_rgba.extend(right_rgba)
            page_rgba.extend(left_rgba)

        clip_records.append(
            {
                "clip_id": clip["clip_id"],
                "loop": clip["loop"],
                "frames": frame_records,
            }
        )
        provenance.append(
            {
                "clip_id": clip["clip_id"],
                "source": clip["source"],
                "license": clip["license"],
            }
        )

    if frame_cursor == 0:
        page_width, page_height, rgba = blank_page()
    else:
        rows = math.ceil(frame_cursor / ATLAS_COLUMNS)
        if rows > MAX_ATLAS_ROWS:
            raise ValueError(
                f"{fighter_id}: {frame_cursor} frames exceed the per-fighter atlas limit"
            )
        page_width = ATLAS_COLUMNS * FRAME_WIDTH
        page_height = rows * FRAME_HEIGHT
        rgba_buffer = bytearray(page_width * page_height * 4)
        for slot in range(frame_cursor):
            column = slot % ATLAS_COLUMNS
            row = slot // ATLAS_COLUMNS
            source_start = slot * FRAME_WIDTH * FRAME_HEIGHT * 4
            source_end = source_start + FRAME_WIDTH * FRAME_HEIGHT * 4
            frame = page_rgba[source_start:source_end]
            for y in range(FRAME_HEIGHT):
                source_row = y * FRAME_WIDTH * 4
                target = (
                    ((row * FRAME_HEIGHT + y) * page_width + column * FRAME_WIDTH) * 4
                )
                rgba_buffer[target:target + FRAME_WIDTH * 4] = frame[
                    source_row:source_row + FRAME_WIDTH * 4
                ]
        rgba = bytes(rgba_buffer)

    filename = f"fighter-{fighter_index + 1:02d}-{fighter_id}.png"
    path = output_dir / filename
    path.write_bytes(encode_png_rgba(page_width, page_height, rgba))
    return filename, clip_records, provenance


def generate_cpp(
    fighters: list[dict[str, Any]],
    fighter_clips: list[list[dict[str, Any]]],
    output_path: Path,
) -> None:
    lines = [
        '#include "animation_content_registry.hpp"',
        "",
        "#include <string>",
        "#include <vector>",
        "",
        "namespace potreby {",
        "",
        "void register_potreby_authored_animation_content(AnimationCatalog& catalog)",
        "{",
        "    std::string error;",
    ]

    for fighter_index, clips in enumerate(fighter_clips):
        for clip in clips:
            enum_name = CLIP_ENUM[clip["clip_id"]]
            frame_values = []
            for frame in clip["frames"]:
                right_slot = frame["right_slot"]
                left_slot = frame["left_slot"]
                page_width = ATLAS_COLUMNS * FRAME_WIDTH
                right_x = (right_slot % ATLAS_COLUMNS) * FRAME_WIDTH
                right_y = (right_slot // ATLAS_COLUMNS) * FRAME_HEIGHT
                left_x = (left_slot % ATLAS_COLUMNS) * FRAME_WIDTH
                left_y = (left_slot // ATLAS_COLUMNS) * FRAME_HEIGHT
                frame_values.append(
                    "        SpriteFrame{" +
                    f"{right_x}, {right_y}, {FRAME_WIDTH}, {FRAME_HEIGHT}, " +
                    f"{frame['duration_ticks']}, {fighter_index + 1}, " +
                    f"{left_x}, {left_y}" +
                    "}"
                )
            frames_source = ",\n".join(frame_values)
            lines.extend(
                [
                    "    (void)catalog.defineClip(",
                    f"        {fighter_index}, AnimationClip::{enum_name},",
                    "        std::vector<SpriteFrame>{",
                    frames_source,
                    f"        }}, {str(clip['loop']).lower()}, &error);",
                ]
            )

        idle = next((clip for clip in clips if clip["clip_id"] == "idle"), None)
        if idle is not None and idle["frames"]:
            first = idle["frames"][0]
            right_x = (first["right_slot"] % ATLAS_COLUMNS) * FRAME_WIDTH
            right_y = (first["right_slot"] // ATLAS_COLUMNS) * FRAME_HEIGHT
            left_x = (first["left_slot"] % ATLAS_COLUMNS) * FRAME_WIDTH
            left_y = (first["left_slot"] // ATLAS_COLUMNS) * FRAME_HEIGHT
            lines.extend(
                [
                    "    (void)catalog.defineClip(",
                    f"        {fighter_index}, AnimationClip::ReadyPose,",
                    "        std::vector<SpriteFrame>{",
                    "            SpriteFrame{" +
                    f"{right_x}, {right_y}, {FRAME_WIDTH}, {FRAME_HEIGHT}, 60, " +
                    f"{fighter_index + 1}, {left_x}, {left_y}" +
                    "}",
                    "        }, false, &error);",
                ]
            )

    lines.extend(["}", "", "} // namespace potreby", ""])
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text("\n".join(lines), encoding="utf-8")


def build(
    source_root: Path,
    roster_path: Path,
    contract_path: Path,
    output_dir: Path,
    generated_cpp: Path,
    page_list: Path,
    require_opencv: bool = False,
) -> dict[str, Any]:
    fighters = load_roster(roster_path)
    contract = load_object(contract_path)
    clip_contract = contract.get("clip_contract")
    if not isinstance(clip_contract, dict) or not clip_contract:
        raise ValueError("animation manifest must contain a clip_contract object")

    required: dict[str, int] = {}
    for clip_id, count in clip_contract.items():
        if clip_id not in CLIP_ENUM:
            continue
        if not isinstance(count, int) or count < 1:
            raise ValueError(f"invalid frame count for clip {clip_id}")
        required[clip_id] = count
    if not required:
        raise ValueError("animation manifest has no clips supported by AnimationPlayer")

    output_dir.mkdir(parents=True, exist_ok=True)
    fighter_clips: list[list[dict[str, Any]]] = []
    report_fighters = []
    page_names = []

    for fighter_index, fighter in enumerate(fighters):
        fighter_id = fighter["id"]
        complete: list[dict[str, Any]] = []
        missing: list[dict[str, str]] = []
        for clip_id, required_frames in required.items():
            clip_root = source_root / fighter_id / clip_id
            if not clip_root.exists():
                missing.append({"clip": clip_id, "reason": "not_authored"})
                continue
            clip, status = load_clip(
                fighter_id,
                clip_id,
                clip_root,
                required_frames,
                require_opencv,
            )
            if clip is None:
                missing.append({"clip": clip_id, "reason": status})
                continue
            complete.append(clip)

        filename, clip_records, provenance = build_fighter_page(
            fighter_index, fighter_id, complete, output_dir)
        page_names.append(filename)
        fighter_clips.append(clip_records)
        report_fighters.append(
            {
                "fighter_id": fighter_id,
                "game_slot": fighter["slot"],
                "atlas_page": fighter_index + 1,
                "atlas_file": filename,
                "complete_clips": [item["clip_id"] for item in complete],
                "missing_clips": missing,
                "production_ready": len(complete) == len(required),
                "provenance": provenance,
            }
        )

    page_list.parent.mkdir(parents=True, exist_ok=True)
    page_list.write_text(
        "\n".join(page_names) + "\n",
        encoding="utf-8",
    )
    generate_cpp(fighters, fighter_clips, generated_cpp)

    manifest = {
        "schema": "potreby.sprite-forge-build.v1",
        "fighter_count": len(fighters),
        "clip_contract": required,
        "atlas_layout": {
            "columns": ATLAS_COLUMNS,
            "frame_size": [FRAME_WIDTH, FRAME_HEIGHT],
            "page_index_zero": "legacy combat_pose_atlas.png",
            "additional_pages": page_names,
            "lazy_loading": True,
        },
        "opencv_qa": "required" if require_opencv else "used_when_installed",
        "status": {
            "complete_clip_count": sum(
                len(fighter["complete_clips"]) for fighter in report_fighters
            ),
            "production_ready_fighters": sum(
                bool(fighter["production_ready"]) for fighter in report_fighters
            ),
        },
        "fighters": report_fighters,
    }
    manifest_path = output_dir / "sprite-forge-build.v1.json"
    manifest_path.write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )
    digest = hashlib.sha256(manifest_path.read_bytes()).hexdigest()
    (output_dir / "sprite-forge-build.sha256").write_text(
        f"{digest}  sprite-forge-build.v1.json\n",
        encoding="ascii",
    )
    return manifest


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", type=Path, required=True)
    parser.add_argument("--roster", type=Path, required=True)
    parser.add_argument("--contract", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, required=True)
    parser.add_argument("--generated-cpp", type=Path, required=True)
    parser.add_argument("--page-list", type=Path, required=True)
    parser.add_argument("--require-opencv", action="store_true")
    args = parser.parse_args()

    try:
        result = build(
            args.source_root,
            args.roster,
            args.contract,
            args.output_dir,
            args.generated_cpp,
            args.page_list,
            args.require_opencv,
        )
    except (OSError, ValueError, json.JSONDecodeError, zlib.error) as error:  # type: ignore[name-defined]
        print(f"sprite_forge: {error}", file=sys.stderr)
        return 1

    print(
        "Sprite Forge: "
        f"{result['status']['complete_clip_count']} complete clip sequences, "
        f"{result['status']['production_ready_fighters']}/29 production-ready fighters"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

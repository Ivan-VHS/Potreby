#!/usr/bin/env python3
"""Validate Potreby's 29-fighter production sprite-atlas contract."""
from __future__ import annotations
import argparse
import json
import struct
import sys
from pathlib import Path

PNG_SIGNATURE = bytes((0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a))

def png_header(path: Path):
    data = path.read_bytes()
    if len(data) < 33 or data[:8] != PNG_SIGNATURE or data[12:16] != b"IHDR":
        raise ValueError(f"{path}: invalid PNG/IHDR")
    width, height, bit_depth, color_type = struct.unpack(">IIBB", data[16:26])
    has_trns = b"tRNS" in data
    if color_type not in (4, 6) and not (color_type == 3 and has_trns):
        raise ValueError(f"{path}: PNG has no alpha/transparency channel")
    return width, height

def validate(manifest_path: Path, root: Path, require_full: bool) -> int:
    doc = json.loads(manifest_path.read_text(encoding="utf-8"))
    if doc.get("schema") != "potreby.sprite-atlas-production.v1":
        raise ValueError("unsupported sprite manifest schema")
    fighters = doc.get("characters", [])
    if len(fighters) != 29 or doc.get("active_named_fighters") != 29:
        raise ValueError("exactly 29 named fighters are required")
    if sorted(f.get("slot") for f in fighters) != list(range(1, 30)):
        raise ValueError("fighter slots must be contiguous 1..29")
    if len({f.get("id") for f in fighters}) != 29 or len({f.get("name") for f in fighters}) != 29:
        raise ValueError("fighter IDs and names must be unique")
    if doc.get("roster_capacity") != 30 or doc.get("reserved_slot") != 30:
        raise ValueError("slot 30 must remain reserved")

    contract = {c["id"]: c for c in doc.get("clip_contract", [])}
    limbs = {"punch_right_hand":"right_hand", "punch_left_hand":"left_hand",
             "kick_right_leg":"right_leg", "kick_left_leg":"left_leg"}
    for clip_id, limb in limbs.items():
        if contract.get(clip_id, {}).get("striking_limb") != limb:
            raise ValueError(f"{clip_id} must identify {limb}")
    for clip_id, clip in contract.items():
        if set(clip.get("facing", [])) != {"right", "left"}:
            raise ValueError(f"{clip_id}: separate right/left facing sequences are required")
        if int(clip.get("frames", 0)) < 1:
            raise ValueError(f"{clip_id}: invalid required frame count")

    ready = 0
    errors = []
    for fighter in fighters:
        if not fighter.get("production_ready", False):
            continue
        ready += 1
        atlas = fighter.get("atlas_path")
        metadata = fighter.get("metadata_path")
        if not atlas or not metadata:
            errors.append(f"{fighter['name']}: production-ready entry has no atlas/metadata path")
            continue
        atlas_path, meta_path = root / atlas, root / metadata
        if not atlas_path.is_file() or not meta_path.is_file():
            errors.append(f"{fighter['name']}: atlas or metadata file is missing")
            continue
        try:
            width, height = png_header(atlas_path)
            meta = json.loads(meta_path.read_text(encoding="utf-8"))
            fw, fh = int(meta["frame_width"]), int(meta["frame_height"])
            if fw != 128 or fh != 128 or width % fw or height % fh:
                errors.append(f"{fighter['name']}: atlas must use a divisible 128x128 frame grid")
            clips = meta.get("clips", {})
            for clip_id, required in contract.items():
                entry = clips.get(clip_id)
                if not entry:
                    errors.append(f"{fighter['name']}: missing {clip_id}")
                    continue
                for facing in ("right", "left"):
                    frames = entry.get("facing", {}).get(facing, [])
                    if len(frames) < int(required["frames"]):
                        errors.append(f"{fighter['name']}: {clip_id}/{facing} is incomplete")
                        continue
                    for frame in frames:
                        x, y, w, h = (int(frame[k]) for k in ("x","y","width","height"))
                        if x < 0 or y < 0 or w != fw or h != fh or x+w > width or y+h > height:
                            errors.append(f"{fighter['name']}: {clip_id}/{facing} frame lies outside atlas")
                            break
                        if int(frame.get("duration_ticks", 0)) < 1:
                            errors.append(f"{fighter['name']}: {clip_id}/{facing} has invalid frame duration")
                            break
        except (OSError, KeyError, TypeError, ValueError, json.JSONDecodeError) as exc:
            errors.append(f"{fighter['name']}: {exc}")

    print(f"Potreby sprite manifest: 29 identities; {len(contract)} clip families; {ready}/29 production-ready")
    if require_full and ready != 29:
        errors.append(f"strict release gate requires 29/29; found {ready}/29")
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print("STATUS: manifest valid; procedural/pose fallback remains required." if ready < 29
          else "STATUS: full production coverage verified.")
    return 0

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=Path, default=Path("assets/fighters/production-sprite-atlas-manifest.v1.json"))
    parser.add_argument("--root", type=Path, default=Path("."))
    parser.add_argument("--require-full", action="store_true")
    args = parser.parse_args()
    try:
        return validate(args.root / args.manifest, args.root, args.require_full)
    except (OSError, ValueError, json.JSONDecodeError) as exc:
        print(f"validate_sprite_atlas_production: {exc}", file=sys.stderr)
        return 2

if __name__ == "__main__":
    raise SystemExit(main())

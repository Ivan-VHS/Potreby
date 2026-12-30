#!/usr/bin/env python3
"""Export one transparent left/right pose atlas per canonical Potreby fighter."""
from __future__ import annotations
import argparse
import json
import struct
import sys
import zlib
from pathlib import Path
from typing import Any

PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
SOURCE_SIZE = (640, 384)
CELL_SIZE = (128, 128)
COLUMNS = 5
ROWS = 3


def paeth(a: int, b: int, c: int) -> int:
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def decode_png_rgba(data: bytes) -> tuple[int, int, bytes]:
    if not data.startswith(PNG_SIGNATURE):
        raise ValueError("source image is not a PNG")
    offset = len(PNG_SIGNATURE)
    width = height = depth = color_type = interlace = None
    palette = b""
    transparency = b""
    idat = []
    while offset + 12 <= len(data):
        length = struct.unpack_from(">I", data, offset)[0]
        kind = data[offset + 4:offset + 8]
        start, end = offset + 8, offset + 8 + length
        if end + 4 > len(data):
            raise ValueError("truncated PNG chunk")
        payload = data[start:end]
        if kind == b"IHDR":
            width, height, depth, color_type, compression, filtering, interlace = struct.unpack(">IIBBBBB", payload)
            if compression != 0 or filtering != 0:
                raise ValueError("unsupported PNG compression/filter method")
        elif kind == b"PLTE":
            palette = payload
        elif kind == b"tRNS":
            transparency = payload
        elif kind == b"IDAT":
            idat.append(payload)
        elif kind == b"IEND":
            break
        offset = end + 4
    if None in (width, height, depth, color_type, interlace):
        raise ValueError("PNG is missing IHDR")
    if interlace != 0 or depth != 8:
        raise ValueError("only non-interlaced 8-bit PNGs are supported")
    channels = {2: 3, 3: 1, 6: 4}.get(color_type)
    if channels is None:
        raise ValueError(f"unsupported PNG color type {color_type}")
    if color_type == 3 and (not palette or len(palette) % 3):
        raise ValueError("indexed PNG is missing a valid PLTE palette")
    raw = zlib.decompress(b"".join(idat))
    stride = width * channels
    if len(raw) != height * (stride + 1):
        raise ValueError("unexpected decompressed PNG size")
    decoded = bytearray(height * stride)
    cursor = 0
    for y in range(height):
        filter_type = raw[cursor]
        cursor += 1
        row = bytearray(raw[cursor:cursor + stride])
        cursor += stride
        previous = (y - 1) * stride
        current = y * stride
        for x in range(stride):
            left = row[x - channels] if x >= channels else 0
            up = decoded[previous + x] if y else 0
            upper_left = decoded[previous + x - channels] if y and x >= channels else 0
            if filter_type == 0:
                predictor = 0
            elif filter_type == 1:
                predictor = left
            elif filter_type == 2:
                predictor = up
            elif filter_type == 3:
                predictor = (left + up) // 2
            elif filter_type == 4:
                predictor = paeth(left, up, upper_left)
            else:
                raise ValueError(f"unsupported PNG filter type {filter_type}")
            row[x] = (row[x] + predictor) & 255
        decoded[current:current + stride] = row
    rgba = bytearray(width * height * 4)
    if color_type == 6:
        rgba[:] = decoded
    elif color_type == 2:
        for index in range(width * height):
            src, dst = index * 3, index * 4
            rgba[dst:dst + 3] = decoded[src:src + 3]
            rgba[dst + 3] = 255
    else:
        palette_count = len(palette) // 3
        for index, palette_index in enumerate(decoded):
            if palette_index >= palette_count:
                raise ValueError("palette index is outside PLTE")
            src, dst = palette_index * 3, index * 4
            rgba[dst:dst + 3] = palette[src:src + 3]
            rgba[dst + 3] = transparency[palette_index] if palette_index < len(transparency) else 255
    return width, height, bytes(rgba)


def chunk(kind: bytes, payload: bytes) -> bytes:
    crc = zlib.crc32(kind + payload) & 0xFFFFFFFF
    return struct.pack(">I", len(payload)) + kind + payload + struct.pack(">I", crc)


def encode_png_rgba(width: int, height: int, rgba: bytes) -> bytes:
    if width <= 0 or height <= 0 or len(rgba) != width * height * 4:
        raise ValueError("invalid RGBA dimensions/data")
    rows = b"".join(b"\x00" + rgba[y * width * 4:(y + 1) * width * 4] for y in range(height))
    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    return PNG_SIGNATURE + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b"")


def crop_rgba(rgba: bytes, image_width: int, x: int, y: int, width: int, height: int) -> bytes:
    result = bytearray(width * height * 4)
    source_stride, crop_stride = image_width * 4, width * 4
    for row in range(height):
        src = (y + row) * source_stride + x * 4
        dst = row * crop_stride
        result[dst:dst + crop_stride] = rgba[src:src + crop_stride]
    return bytes(result)


def flip_horizontal(rgba: bytes, width: int, height: int) -> bytes:
    result = bytearray(len(rgba))
    stride = width * 4
    for y in range(height):
        source = rgba[y * stride:(y + 1) * stride]
        target = bytearray(stride)
        for x in range(width):
            target[x * 4:x * 4 + 4] = source[(width - 1 - x) * 4:(width - x) * 4]
        result[y * stride:(y + 1) * stride] = target
    return bytes(result)


def combine_directions(pose: bytes) -> bytes:
    mirrored = flip_horizontal(pose, *CELL_SIZE)
    result = bytearray(256 * 128 * 4)
    source_stride, target_stride = 128 * 4, 256 * 4
    for y in range(128):
        src, dst = y * source_stride, y * target_stride
        result[dst:dst + source_stride] = pose[src:src + source_stride]
        result[dst + source_stride:dst + target_stride] = mirrored[src:src + source_stride]
    return bytes(result)


def load_roster(path: Path) -> list[dict[str, Any]]:
    payload = json.loads(path.read_text(encoding="utf-8"))
    fighters = payload.get("fighters")
    if not isinstance(fighters, list) or len(fighters) != 14:
        raise ValueError("canonical roster must contain exactly 14 named fighters")
    ids = [fighter.get("id") for fighter in fighters]
    if any(not isinstance(value, str) or not value for value in ids) or len(set(ids)) != 14:
        raise ValueError("fighter IDs must be non-empty and unique")
    return fighters


def verify(roster_path: Path, output_dir: Path) -> None:
    fighters = load_roster(roster_path)
    manifest_path = output_dir / "manifest.json"
    if not manifest_path.is_file():
        raise ValueError("directional atlas manifest is missing")
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    entries = manifest.get("fighters", [])
    if manifest.get("fighter_count") != 14 or len(entries) != 14:
        raise ValueError("directional atlas must contain exactly 14 fighters")
    for fighter, entry in zip(fighters, entries):
        if entry.get("id") != fighter["id"]:
            raise ValueError("manifest order does not match canonical roster")
        width, height, rgba = decode_png_rgba((output_dir / f"{fighter['id']}.png").read_bytes())
        if (width, height) != (256, 128):
            raise ValueError(f"{fighter['id']}.png must be 256x128")
        if not any(rgba[i] < 255 for i in range(3, len(rgba), 4)):
            raise ValueError(f"{fighter['id']}.png lost transparency")
        if entry.get("frame_order") != ["right", "left"]:
            raise ValueError(f"{fighter['id']}.png has invalid direction order")


def build(source: Path, roster_path: Path, output_dir: Path) -> dict[str, Any]:
    width, height, rgba = decode_png_rgba(source.read_bytes())
    if (width, height) != SOURCE_SIZE:
        raise ValueError(f"expected 640x384 source atlas, got {width}x{height}")
    fighters = load_roster(roster_path)
    if len(fighters) > COLUMNS * ROWS - 1:
        raise ValueError("roster would consume the unassigned fifteenth source slot")
    output_dir.mkdir(parents=True, exist_ok=True)
    entries = []
    for index, fighter in enumerate(fighters):
        x, y = (index % COLUMNS) * 128, (index // COLUMNS) * 128
        pose = crop_rgba(rgba, width, x, y, 128, 128)
        (output_dir / f"{fighter['id']}.png").write_bytes(encode_png_rgba(256, 128, combine_directions(pose)))
        entries.append({
            "id": fighter["id"], "fighter_id": fighter.get("fighter_id", index + 1),
            "name": fighter.get("name", fighter["id"]), "file": f"{fighter['id']}.png",
            "size": [256, 128], "frame_size": [128, 128], "frame_order": ["right", "left"],
            "frames": {
                "right": {"index": 0, "x": 0, "y": 0, "width": 128, "height": 128, "source": "authored_pose"},
                "left": {"index": 1, "x": 128, "y": 0, "width": 128, "height": 128, "source": "horizontal_mirror_of_right"}
            }
        })
    manifest = {
        "schema": "potreby.directional-pose-atlas.v1",
        "source": "combat_pose_atlas.png", "source_size": [640, 384],
        "cell_size": [128, 128],
        "layout": "two horizontal frames: original right-facing pose, then horizontal mirror for left-facing play",
        "fighter_count": 14, "reserve_slot": {"source_slot": 15, "assigned": False},
        "animation_limit": "One authored pose per fighter is currently available. The left-facing frame is mirrored; full movement and attack clips remain procedural.",
        "fighters": entries
    }
    (output_dir / "manifest.json").write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    return manifest


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--roster", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, required=True)
    parser.add_argument("--verify", action="store_true")
    args = parser.parse_args()
    try:
        if args.verify:
            verify(args.roster, args.output_dir)
            print("verified 14 directional fighter atlases")
        else:
            manifest = build(args.source, args.roster, args.output_dir)
            verify(args.roster, args.output_dir)
            print(f"generated {manifest['fighter_count']} fighter atlases in {args.output_dir}")
    except (OSError, ValueError, json.JSONDecodeError, zlib.error) as error:
        print(f"build_directional_fighter_atlases: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

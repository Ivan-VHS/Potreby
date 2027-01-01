#!/usr/bin/env python3
"""Validate the Potreby v1 material manifest using only the Python standard library."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

EXPECTED_IDS = {
    "concrete", "painted-metal", "rusted-metal", "asphalt", "wet-asphalt",
    "fabric", "skin", "water", "neon-glass", "emissive-lamp",
}
MAP_KEYS = {"albedo", "normal", "roughness", "metallic", "ao", "height", "emissive"}
SCALAR_RANGES = {
    "roughness": (0.0, 1.0),
    "metallic": (0.0, 1.0),
    "ambient_occlusion": (0.0, 1.0),
    "normal_strength": (0.0, 1.0),
    "height_scale": (0.0, 1.0),
    "emissive": (0.0, 8.0),
    "base_wetness": (0.0, 1.0),
    "puddle_strength": (0.0, 1.0),
}


def fail(message: str) -> None:
    raise ValueError(message)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--manifest", required=True, type=Path)
    parser.add_argument("--schema", required=True, type=Path)
    args = parser.parse_args()

    manifest = json.loads(args.manifest.read_text(encoding="utf-8"))
    schema = json.loads(args.schema.read_text(encoding="utf-8"))

    if manifest.get("schema") != "potreby.material-library.v1":
        fail("unexpected material-library schema id")
    if manifest.get("version") != 1:
        fail("unsupported material-library version")
    if manifest.get("runtime") != "native-cpu-2d":
        fail("runtime declaration must match the current native CPU renderer")
    if manifest.get("color_space") != "sRGB-albedo-linear-lighting":
        fail("color-space contract is missing or invalid")
    if schema.get("title") != "Potreby Material Library v1":
        fail("matching JSON Schema is missing or has the wrong title")

    sampling = manifest.get("sampling")
    if not isinstance(sampling, dict):
        fail("sampling policy must be an object")
    if sampling.get("pixel_art") != "nearest":
        fail("pixel-art atlases must preserve nearest-neighbour sampling")
    if sampling.get("indexed_palette_values_must_not_be_bilinear_filtered") is not True:
        fail("indexed palette channels must not be bilinearly filtered")

    materials = manifest.get("materials")
    if not isinstance(materials, list) or len(materials) != len(EXPECTED_IDS):
        fail("material library must contain exactly ten profiles")
    actual_ids = [item.get("id") for item in materials if isinstance(item, dict)]
    if set(actual_ids) != EXPECTED_IDS or len(actual_ids) != len(EXPECTED_IDS):
        fail("material IDs must be complete and unique")

    for material in materials:
        for key, (minimum, maximum) in SCALAR_RANGES.items():
            value = material.get(key)
            if not isinstance(value, (int, float)) or isinstance(value, bool):
                fail(f"{material['id']}: {key} must be numeric")
            if not minimum <= float(value) <= maximum:
                fail(f"{material['id']}: {key} is outside [{minimum}, {maximum}]")
        maps = material.get("maps")
        if not isinstance(maps, dict) or set(maps) != MAP_KEYS:
            fail(f"{material['id']}: all seven texture slots must be declared")
        for slot, path in maps.items():
            if path is not None and not isinstance(path, str):
                fail(f"{material['id']}: map slot {slot} must be a path or null")
        if material["id"] == "wet-asphalt" and material["roughness"] >= 0.5:
            fail("wet asphalt must remain more reflective than dry asphalt")
        if material["id"] == "emissive-lamp" and material["emissive"] <= 1.0:
            fail("emissive lamp must retain elevated scene-linear energy")

    print(f"validated {len(materials)} Potreby material profiles")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, json.JSONDecodeError, ValueError) as error:
        print(f"material manifest validation failed: {error}", file=sys.stderr)
        raise SystemExit(1)

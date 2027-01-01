#!/usr/bin/env python3
from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS))

from build_directional_fighter_atlases import encode_png_rgba  # noqa: E402
import sprite_forge  # noqa: E402


def rgba_frame(red: int, green: int, blue: int) -> bytes:
    pixels = bytearray(128 * 128 * 4)
    for y in range(16, 112):
        for x in range(24, 104):
            offset = (y * 128 + x) * 4
            pixels[offset:offset + 4] = bytes((red, green, blue, 255))
    return bytes(pixels)


class SpriteForgeTests(unittest.TestCase):
    def test_builds_directional_atlas_and_animation_catalog_binding(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source_root = root / "animation-source"
            output_dir = root / "output"
            generated_cpp = root / "generated" / "authored.cpp"
            page_list = root / "generated" / "atlas-pages.txt"
            roster_path = root / "roster.json"
            contract_path = root / "contract.json"

            roster = {
                "original_fighters": [
                    {"slot": index + 1, "id": f"fighter-{index + 1:02d}"}
                    for index in range(14)
                ],
                "added_fighters": [
                    {"slot": index + 15, "id": f"fighter-{index + 15:02d}"}
                    for index in range(15)
                ],
            }
            roster_path.write_text(json.dumps(roster), encoding="utf-8")
            contract_path.write_text(
                json.dumps({"clip_contract": {"idle": 2, "guard": 2}}),
                encoding="utf-8",
            )

            clip_root = source_root / "fighter-01" / "idle"
            (clip_root / "right").mkdir(parents=True)
            (clip_root / "left").mkdir(parents=True)
            (clip_root / "clip.json").write_text(
                json.dumps({
                    "source": "test fixture",
                    "license": "MIT",
                    "loop": True,
                    "duration_ticks": 4,
                }),
                encoding="utf-8",
            )

            for name, values in {
                "right": [(255, 0, 0), (220, 20, 20)],
                "left": [(0, 0, 255), (20, 20, 220)],
            }.items():
                for frame_index, color in enumerate(values):
                    path = clip_root / name / f"{frame_index:03d}.png"
                    path.write_bytes(encode_png_rgba(128, 128, rgba_frame(*color)))

            result = sprite_forge.build(
                source_root,
                roster_path,
                contract_path,
                output_dir,
                generated_cpp,
                page_list,
            )

            self.assertEqual(result["fighter_count"], 29)
            self.assertEqual(result["status"]["complete_clip_count"], 1)
            self.assertEqual(result["fighters"][0]["complete_clips"], ["idle"])
            self.assertEqual(result["fighters"][0]["atlas_page"], 1)
            self.assertFalse(result["fighters"][0]["production_ready"])
            self.assertEqual(len(page_list.read_text(encoding="utf-8").splitlines()), 29)

            generated = generated_cpp.read_text(encoding="utf-8")
            self.assertIn("AnimationClip::Idle", generated)
            self.assertIn("SpriteFrame{0, 0, 128, 128, 4, 1, 128, 0}", generated)
            self.assertIn("register_potreby_authored_animation_content", generated)
            self.assertTrue((output_dir / "fighter-01-fighter-01.png").is_file())
            self.assertTrue((output_dir / "sprite-forge-build.v1.json").is_file())

    def test_unlicensed_or_incomplete_clip_stays_out_of_runtime(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            clip_root = root / "fighter" / "idle"
            (clip_root / "right").mkdir(parents=True)
            (clip_root / "left").mkdir(parents=True)
            (clip_root / "clip.json").write_text(
                json.dumps({"source": "fixture", "loop": True, "duration_ticks": 6}),
                encoding="utf-8",
            )
            clip, status = sprite_forge.load_clip(
                "fighter", "idle", clip_root, required_frames=1, require_opencv=False
            )
            self.assertIsNone(clip)
            self.assertEqual(status, "missing_license_provenance")


if __name__ == "__main__":
    unittest.main()

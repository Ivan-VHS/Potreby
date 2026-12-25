from __future__ import annotations

import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).with_name("install_potreby_music_assets.py")
TRACK_NAMES = [
    "Boss Stage Protocol (Remastered)(1).mp3",
    "Boss Stage Protocol 2(1).mp3",
    "SAMBO — Arcade Fighting Anthem (Remastered)(1).mp3",
    "Slavic Raijin (Remastered).mp3",
    "Terminal Knockout (Remastered)(1).mp3",
    "Terminal Knockout 2 (Remastered) (1)(1).mp3",
]


class MusicAssetImportTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory(prefix="potreby-music-import-")
        self.root = Path(self.temp.name) / "repo"
        self.source = Path(self.temp.name) / "source"
        (self.root / "Manifests").mkdir(parents=True)
        (self.root / "02-Current-Source/v0.4.0").mkdir(parents=True)
        self.source.mkdir()

        records = []
        for index, name in enumerate(TRACK_NAMES):
            payload = (f"unit-test-mp3-payload-{index}\n" * (index + 1)).encode()
            (self.source / name).write_bytes(payload)
            records.append({
                "path": f"Audio/MP3/{name}",
                "size_bytes": len(payload),
                "sha256": hashlib.sha256(payload).hexdigest(),
                "role": "runtime-game-music-source",
            })

        (self.root / "Manifests/audio-source-library.v1.json").write_text(
            json.dumps({"schema": "potreby.audio-source-library.v1", "records": records}),
            encoding="utf-8"
        )
        project = {
            "id": "potreby",
            "source_of_truth": {"music_playback": "source/music_player.cpp"},
            "content_policy": {"runtime_audio_claimed": True},
            "runtime_music": {"asset_root": "Audio/MP3"},
        }
        (self.root / "02-Current-Source/v0.4.0/project.json").write_text(
            json.dumps(project), encoding="utf-8"
        )

    def tearDown(self) -> None:
        self.temp.cleanup()

    def run_importer(self) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [
                sys.executable, str(SCRIPT),
                "--repo-root", str(self.root),
                "--source-dir", str(self.source),
            ],
            text=True, capture_output=True, check=False, timeout=10
        )

    def test_import_and_idempotent_repeat(self) -> None:
        first = self.run_importer()
        self.assertEqual(first.returncode, 0, first.stderr)
        self.assertIn("6 copied, 0 already present", first.stdout)

        second = self.run_importer()
        self.assertEqual(second.returncode, 0, second.stderr)
        self.assertIn("0 copied, 6 already present", second.stdout)

        for name in TRACK_NAMES:
            self.assertEqual(
                (self.root / "Audio/MP3" / name).read_bytes(),
                (self.source / name).read_bytes()
            )

    def test_tampered_source_fails_before_copying(self) -> None:
        (self.source / TRACK_NAMES[2]).write_bytes(b"tampered")
        result = self.run_importer()
        self.assertEqual(result.returncode, 2)
        self.assertIn("SHA-256 mismatch", result.stderr)
        self.assertFalse((self.root / "Audio/MP3" / TRACK_NAMES[0]).exists())

    def test_conflicting_destination_is_not_overwritten(self) -> None:
        destination = self.root / "Audio/MP3" / TRACK_NAMES[0]
        destination.parent.mkdir(parents=True)
        destination.write_bytes(b"keep the existing file")

        result = self.run_importer()
        self.assertEqual(result.returncode, 2)
        self.assertIn("refusing to overwrite", result.stderr)
        self.assertEqual(destination.read_bytes(), b"keep the existing file")

    def test_manifest_path_traversal_is_rejected(self) -> None:
        manifest_path = self.root / "Manifests/audio-source-library.v1.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        manifest["records"][0]["path"] = "Audio/MP3/../../outside.mp3"
        manifest_path.write_text(json.dumps(manifest), encoding="utf-8")

        result = self.run_importer()
        self.assertEqual(result.returncode, 2)
        self.assertIn("unsafe runtime music path", result.stderr)
        self.assertFalse((self.root.parent / "outside.mp3").exists())

    def test_symlinked_audio_parent_is_rejected(self) -> None:
        outside = self.root.parent / "outside-audio"
        outside.mkdir()
        (self.root / "Audio").symlink_to(outside, target_is_directory=True)

        result = self.run_importer()
        self.assertEqual(result.returncode, 2)
        self.assertIn("parent is a symlink", result.stderr)
        self.assertFalse((outside / "MP3").exists())

    def test_missing_source_is_rejected(self) -> None:
        (self.source / TRACK_NAMES[-1]).unlink()
        result = self.run_importer()
        self.assertEqual(result.returncode, 2)
        self.assertIn("missing or unsafe", result.stderr)
        self.assertFalse((self.root / "Audio/MP3").exists())


if __name__ == "__main__":
    unittest.main(verbosity=2)

import importlib.util
import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "tools" / "validate_audio_manifest.py"
MANIFEST = ROOT / "data" / "audio-runtime.v1.json"
SPEC = importlib.util.spec_from_file_location("validate_audio_manifest", SCRIPT)
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC and SPEC.loader
SPEC.loader.exec_module(MODULE)


class AudioManifestTests(unittest.TestCase):
    def setUp(self):
        self.manifest = json.loads(MANIFEST.read_text("utf-8"))

    def test_complete_roster_and_callout_coverage(self):
        result = MODULE.validate(self.manifest)
        self.assertEqual(result["music_records"], 12)
        self.assertEqual(result["fighter_voices"], 29)
        self.assertEqual(result["announcer_phrases"], 54)
        self.assertEqual(result["sfx_one_shots"], 9)

    def test_rejects_parent_traversal(self):
        bad = json.loads(json.dumps(self.manifest))
        bad["music"][0]["runtime_file"] = "../outside.wav"
        with self.assertRaises(MODULE.ManifestError):
            MODULE.validate(bad)

    def test_rejects_missing_fighter(self):
        bad = json.loads(json.dumps(self.manifest))
        bad["fighter_voices"].pop()
        with self.assertRaises(MODULE.ManifestError):
            MODULE.validate(bad)

    def test_rejects_invalid_fighter_timing(self):
        bad = json.loads(json.dumps(self.manifest))
        bad["fighter_voices"][0]["timing"] = {"start_s": 3.0, "end_s": 2.0}
        with self.assertRaises(MODULE.ManifestError):
            MODULE.validate(bad)

    def test_manual_review_flags_require_reasons(self):
        bad = json.loads(json.dumps(self.manifest))
        bad["fighter_voices"][0]["manual_review_required"] = True
        bad["fighter_voices"][0].pop("review_reason", None)
        with self.assertRaises(MODULE.ManifestError):
            MODULE.validate(bad)

    def test_rejects_missing_announcer_phrase(self):
        bad = json.loads(json.dumps(self.manifest))
        bad["announcer"]["en"]["callouts"].pop()
        with self.assertRaises(MODULE.ManifestError):
            MODULE.validate(bad)

    def test_rejects_incomplete_alignment_timings(self):
        bad = json.loads(json.dumps(self.manifest))
        bad["announcer"]["ru"]["timings"].pop()
        with self.assertRaises(MODULE.ManifestError):
            MODULE.validate(bad)

    def test_rejects_out_of_order_alignment_timings(self):
        bad = json.loads(json.dumps(self.manifest))
        bad["announcer"]["en"]["timings"][0]["key"] = "fight"
        with self.assertRaises(MODULE.ManifestError):
            MODULE.validate(bad)


if __name__ == "__main__":
    unittest.main()

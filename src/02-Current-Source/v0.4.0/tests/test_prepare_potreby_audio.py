import importlib.util
import math
import struct
import tempfile
import wave
from pathlib import Path
import unittest

SCRIPT = Path(__file__).resolve().parents[1] / "tools" / "prepare_potreby_audio.py"
SPEC = importlib.util.spec_from_file_location("prepare_potreby_audio", SCRIPT)
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC and SPEC.loader
SPEC.loader.exec_module(MODULE)


class AudioPreparationTests(unittest.TestCase):
    def test_silence_detection_splits_two_voice_regions(self):
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "voice.wav"
            rate = 48000
            with wave.open(str(source), "wb") as wav:
                wav.setnchannels(1)
                wav.setsampwidth(2)
                wav.setframerate(rate)
                silence = b"\0\0" * (rate // 2)
                tone = bytearray()
                for i in range(rate // 3):
                    sample = int(8000 * math.sin(2 * math.pi * 440 * i / rate))
                    tone.extend(struct.pack("<h", sample))
                wav.writeframes(silence + bytes(tone) + silence + bytes(tone) + silence)
            segments = MODULE.speech_segments(source)
            self.assertEqual(len(segments), 2)
            self.assertGreater(segments[0][1] - segments[0][0], 0.20)
            self.assertGreater(segments[1][1] - segments[1][0], 0.20)

    def test_sfx_short_gap_detection_keeps_adjacent_one_shots_separate(self):
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "sfx.wav"
            rate = 48000
            with wave.open(str(source), "wb") as wav:
                wav.setnchannels(1)
                wav.setsampwidth(2)
                wav.setframerate(rate)
                silence = b"\\0\\0" * (rate // 5)
                tone = bytearray()
                for i in range(rate // 5):
                    sample = int(9000 * math.sin(2 * math.pi * 660 * i / rate))
                    tone.extend(struct.pack("<h", sample))
                wav.writeframes(bytes(tone) + silence + bytes(tone))
            self.assertEqual(len(MODULE.speech_segments(source, min_gap_ms=100)), 2)
            self.assertEqual(len(MODULE.speech_segments(source, min_gap_ms=380)), 1)

    def test_safe_runtime_manifest_rejects_missing_clip(self):
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp)
            with self.assertRaises(MODULE.AudioPrepError):
                MODULE.require_source(source, "missing-id")

    def test_alignment_timing_validation_rejects_wrong_phrase_order(self):
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "dummy.wav"
            target = Path(temp) / "out"
            source.write_bytes(b"placeholder")
            with self.assertRaises(MODULE.AudioPrepError):
                MODULE.split_timed(
                    source, target,
                    [{"key": "fight", "start_s": 0.1, "end_s": 0.5}],
                    ["welcome"]
                )


if __name__ == "__main__":
    unittest.main()

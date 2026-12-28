from __future__ import annotations

import struct
import tempfile
import unittest
import zlib
from pathlib import Path

from tools.validate_data import ValidationError, is_integer, png_dimensions, resolve_source_path


class RepositoryPathTests(unittest.TestCase):
    def test_rejects_non_canonical_or_cross_platform_paths(self) -> None:
        for path in (
            "../outside.json",
            "C:/Windows/system.ini",
            "folder\\asset.png",
            "./data/fighters.v1.json",
            "data//fighters.v1.json",
            "/etc/passwd",
        ):
            with self.subTest(path=path):
                with self.assertRaises(ValidationError):
                    resolve_source_path(path, "test asset")


class PngMetadataTests(unittest.TestCase):
    @staticmethod
    def _png_header(width: int, height: int, *, corrupt_crc: bool = False) -> bytes:
        body = b"IHDR" + struct.pack(">II", width, height) + bytes((8, 6, 0, 0, 0))
        crc = zlib.crc32(body) & 0xFFFFFFFF
        if corrupt_crc:
            crc ^= 1
        return b"\x89PNG\r\n\x1a\n" + struct.pack(">I", 13) + body + struct.pack(">I", crc)

    def test_reads_png_dimensions_and_checks_crc(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            image = Path(directory) / "atlas.png"
            image.write_bytes(self._png_header(512, 256))
            self.assertEqual(png_dimensions(image, "atlas"), (512, 256))
            image.write_bytes(self._png_header(512, 256, corrupt_crc=True))
            with self.assertRaisesRegex(ValidationError, "checksum"):
                png_dimensions(image, "atlas")

    def test_rejects_truncated_and_zero_sized_png(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            image = Path(directory) / "atlas.png"
            image.write_bytes(b"not a png")
            with self.assertRaises(ValidationError):
                png_dimensions(image, "atlas")
            image.write_bytes(self._png_header(0, 64))
            with self.assertRaisesRegex(ValidationError, "zero dimensions"):
                png_dimensions(image, "atlas")


class ExactJsonIntegerTests(unittest.TestCase):
    def test_accepts_integer_values(self) -> None:
        self.assertTrue(is_integer(0))
        self.assertTrue(is_integer(60))
        self.assertTrue(is_integer(-1))

    def test_rejects_boolean_float_and_string_values(self) -> None:
        self.assertFalse(is_integer(True))
        self.assertFalse(is_integer(False))
        self.assertFalse(is_integer(60.0))
        self.assertFalse(is_integer("60"))


if __name__ == "__main__":
    unittest.main()

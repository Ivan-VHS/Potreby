from __future__ import annotations

import unittest

from tools.validate_data import ValidationError, is_integer, resolve_source_path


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

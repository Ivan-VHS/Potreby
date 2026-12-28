from __future__ import annotations

import unittest

from tools.validate_data import is_integer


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

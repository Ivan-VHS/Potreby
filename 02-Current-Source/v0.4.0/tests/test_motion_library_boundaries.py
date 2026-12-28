from __future__ import annotations

import math
import unittest

from tools.validate_motion_library import finite_profile_value, valid_frame_count


class MotionLibraryBoundaryTests(unittest.TestCase):
    def test_profile_values_must_be_finite_numbers_not_booleans(self) -> None:
        for value in (True, False, math.nan, math.inf, -math.inf, "1.0", None):
            with self.subTest(value=value):
                self.assertFalse(finite_profile_value(value))
        self.assertTrue(finite_profile_value(0.2))
        self.assertTrue(finite_profile_value(1.0))
        self.assertTrue(finite_profile_value(2.0))

    def test_frame_count_requires_exact_integer_bounds(self) -> None:
        for value in (True, False, 3, 17, 4.0, "8", None):
            with self.subTest(value=value):
                self.assertFalse(valid_frame_count(value))
        self.assertTrue(valid_frame_count(4))
        self.assertTrue(valid_frame_count(16))


if __name__ == "__main__":
    unittest.main()

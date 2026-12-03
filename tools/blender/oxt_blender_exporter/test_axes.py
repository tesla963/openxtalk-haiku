#!/usr/bin/env python3
# Copyright (C) 2026 OpenXTalk-Beyond Haiku Contributors.
# Licensed under GNU GPL v3.
"""Standalone unit tests for Blender Z-up -> OpenXTalk/glTF Y-up axis conversion.

Run directly without Blender:
  python3 test_axes.py
"""

import math
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from coords import (
    blender_to_oxp_euler_deg,
    blender_to_oxp_size3,
    blender_to_oxp_vec3,
    oxp_to_blender_vec3,
    parse_vec3_prop,
    sanitize_id,
)


def _cross(a, b):
    return [
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    ]


class TestAxisConversion(unittest.TestCase):
    def test_origin(self):
        self.assertEqual(blender_to_oxp_vec3((0, 0, 0)), [0.0, 0.0, 0.0])

    def test_z_up_becomes_y_up(self):
        # Object 5 m above ground in Blender (Z=5) -> Y=5 in OXT/glTF/Bullet
        self.assertEqual(blender_to_oxp_vec3((0.0, 0.0, 5.0)), [0.0, 5.0, 0.0])

    def test_y_forward_becomes_minus_z(self):
        # Blender +Y (depth) -> OXT -Z
        self.assertEqual(blender_to_oxp_vec3((0.0, 4.0, 0.0)), [0.0, 0.0, -4.0])
        # Camera at Blender Y=-8, Z=3 -> OXT (0, 3, +8)
        self.assertEqual(blender_to_oxp_vec3((0.0, -8.0, 3.0)), [0.0, 3.0, 8.0])

    def test_x_right_invariant(self):
        self.assertEqual(blender_to_oxp_vec3((2.5, 0.0, 0.0)), [2.5, 0.0, 0.0])

    def test_general_point_and_roundtrip(self):
        p_b = (1.25, -3.5, 4.75)
        p_o = blender_to_oxp_vec3(p_b)
        self.assertEqual(p_o, [1.25, 4.75, 3.5])
        self.assertEqual(oxp_to_blender_vec3(p_o), list(p_b))

    def test_preserves_right_handed_basis(self):
        # X x Y = Z in Blender must remain right-handed after mapping
        ex = blender_to_oxp_vec3((1, 0, 0))
        ey = blender_to_oxp_vec3((0, 1, 0))
        ez = blender_to_oxp_vec3((0, 0, 1))
        self.assertEqual(_cross(ex, ey), ez)

    def test_size_mapping(self):
        # Floor 10 x 10 x 0.1 (Z thickness) -> 10 x 0.1 (Y thickness) x 10
        self.assertEqual(blender_to_oxp_size3((10.0, 10.0, 0.1)), [10.0, 0.1, 10.0])

    def test_euler_deg(self):
        self.assertEqual(blender_to_oxp_euler_deg((math.pi / 2, 0.0, math.pi)), [90.0, 180.0, 0.0])

    def test_parse_vec3_and_sanitize(self):
        self.assertEqual(parse_vec3_prop("0, 1, -2"), [0.0, 1.0, -2.0])
        self.assertEqual(sanitize_id("  Bola #1 (Lab) "), "Bola_1_Lab")


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(TestAxisConversion)
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    sys.exit(0 if result.wasSuccessful() else 1)

# Copyright (C) 2026 OpenXTalk-Beyond Haiku Contributors.
# Licensed under GNU GPL v3.
"""Pure-Python coordinate conversion (Blender Z-up -> OpenXTalk/glTF Y-up) and ID helpers."""

import math
import re
from typing import Iterable, List, Tuple


def blender_to_oxp_vec3(v: Iterable[float]) -> List[float]:
    """Convert a 3D point or vector from Blender Z-up to glTF/Bullet/Qt3D Y-up.

    Mapping: (x, y, z)_blender -> (x, z, -y)_oxp
    Determinant = +1 (preserves right-handedness, +Z up becomes +Y up).
    """
    x, y, z = (float(c) for c in v)
    return [round(x, 6) + 0.0, round(z, 6) + 0.0, round(-y, 6) + 0.0]


def oxp_to_blender_vec3(v: Iterable[float]) -> List[float]:
    """Inverse mapping: (x, y, z)_oxp -> (x, -z, y)_blender."""
    x, y, z = (float(c) for c in v)
    return [round(x, 6) + 0.0, round(-z, 6) + 0.0, round(y, 6) + 0.0]


def blender_to_oxp_size3(v: Iterable[float]) -> List[float]:
    """Convert positive axis-aligned dimensions (sx, sy, sz)_blender -> (sx, sz, sy)_oxp."""
    sx, sy, sz = (abs(float(c)) for c in v)
    return [round(sx, 6), round(sz, 6), round(sy, 6)]


def blender_to_oxp_euler_deg(rad_xyz: Iterable[float]) -> List[float]:
    """Convert Euler angles (radians, Blender Z-up) to degrees in Y-up convention."""
    rx, ry, rz = (math.degrees(float(a)) for a in rad_xyz)
    return [round(rx, 4), round(rz, 4), round(-ry, 4)]


def sanitize_id(name: str) -> str:
    """Convert a Blender object/scene name into a clean stable .oxp identifier."""
    cleaned = re.sub(r"[^A-Za-z0-9_.-]+", "_", name.strip())
    cleaned = cleaned.strip("_")
    return cleaned or "unnamed"


def parse_vec3_prop(raw, default: Tuple[float, float, float] = (0.0, 0.0, 1.0)) -> List[float]:
    """Parse a custom property vector given as 'x,y,z' string or 3-sequence."""
    if raw is None:
        return list(default)
    if isinstance(raw, str):
        parts = [p.strip() for p in raw.split(",") if p.strip()]
        if len(parts) == 3:
            return [float(p) for p in parts]
        return list(default)
    try:
        vals = [float(x) for x in raw]
        if len(vals) == 3:
            return vals
    except TypeError:
        pass
    return list(default)

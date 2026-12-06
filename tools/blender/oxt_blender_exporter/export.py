# Copyright (C) 2026 OpenXTalk-Beyond Haiku Contributors.
# Licensed under GNU GPL v3.
"""Headless CLI exporter for Blender 3.3.21 (Haiku OS, package blender3, Python 3.10):

IMPORTANT (Haiku OS): Draco is not installed in Haiku, so the launcher MUST export:
  export BLENDER_EXTERN_DRACO_LIBRARY_PATH=/nonexistent

Usage (inside Haiku OS):
  BLENDER_EXTERN_DRACO_LIBRARY_PATH=/nonexistent \
    /boot/system/apps/Blender3/Blender -b sample.blend --python export.py
"""

import argparse
import os
import sys

# Ensure Draco fallback is set before io_scene_gltf2 is imported/enabled
os.environ.setdefault("BLENDER_EXTERN_DRACO_LIBRARY_PATH", "/nonexistent")

# Allow running directly via `blender -b sample.blend --python export.py`
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PARENT_DIR = os.path.dirname(SCRIPT_DIR)
if PARENT_DIR not in sys.path:
    sys.path.insert(0, PARENT_DIR)

import bpy
from oxt_blender_exporter.oxp_writer import export_oxp


def main() -> int:
    argv = sys.argv
    extra = argv[argv.index("--") + 1 :] if "--" in argv else []

    parser = argparse.ArgumentParser(description="Export Blender scene to OpenXTalk-Beyond (.oxp + .glb)")
    parser.add_argument("--out", default="", help="Output .oxp directory path")
    args = parser.parse_args(extra)

    if args.out:
        out_dir = os.path.abspath(args.out)
    else:
        blend_path = bpy.data.filepath
        base = os.path.splitext(blend_path)[0] if blend_path else os.path.join(os.getcwd(), "escena")
        out_dir = base + ".oxp"

    report, final_dir = export_oxp(bpy.context, out_dir)

    for w in report.warnings:
        print(w.format_line())
    for e in report.errors:
        print(e.format_line(), file=sys.stderr)

    print(f"VALIDATION_ERRORS={len(report.errors)}")
    print(f"VALIDATION_WARNINGS={len(report.warnings)}")

    if not report.ok:
        return 1

    print(f"EXPORT_OXP_DIR={final_dir}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

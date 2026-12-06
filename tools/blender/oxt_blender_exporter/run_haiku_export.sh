#!/bin/sh
# Copyright (C) 2026 OpenXTalk-Beyond Haiku Contributors.
# Licensed under GNU GPL v3.
# Headless launcher for Blender 3.3.21 on Haiku OS (sets required Draco env var).
set -e

export BLENDER_EXTERN_DRACO_LIBRARY_PATH=/nonexistent
BLENDER_BIN="${BLENDER_BIN:-/boot/system/apps/Blender3/Blender}"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

if [ $# -lt 1 ]; then
    echo "Uso: $0 <archivo.blend> [carpeta_salida.oxp]" >&2
    exit 2
fi

BLEND_FILE="$1"
if [ $# -ge 2 ]; then
    exec "$BLENDER_BIN" -b "$BLEND_FILE" --python "$SCRIPT_DIR/export.py" -- --out "$2"
else
    exec "$BLENDER_BIN" -b "$BLEND_FILE" --python "$SCRIPT_DIR/export.py"
fi

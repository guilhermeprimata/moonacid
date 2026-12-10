#!/bin/sh
# Build script for MOONACID Firmware targeting M-VAVE FM-1 (runs inside Linux x86-64 container)
set -e

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BSP="$ROOT/third_party/felucca-bsp"
TC="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"

if [ ! -d "$TC/pi32v2/bin" ]; then
    echo "ERROR: JIELI_TOOLCHAIN not found at $TC" >&2
    echo "Download or mount the JieLi Linux x86-64 pi32v2 toolchain and set JIELI_TOOLCHAIN." >&2
    exit 1
fi

mkdir -p "$ROOT/build"

if [ "${1:-}" = "--hwtest" ]; then
    JIELI_TOOLCHAIN="$TC" sh "$BSP/examples/hwtest/build.sh"
    cp "$BSP/examples/hwtest/build/hwtest.bin" "$ROOT/build/hwtest.bin"
    echo "Built build/hwtest.bin (never flashed)"
    exit 0
fi

# Full MOONACID FM-1 firmware build (implemented in F9)
if [ ! -f "$ROOT/platform/fm1/build_fm1_app.sh" ]; then
    echo "ERROR: platform/fm1/build_fm1_app.sh not yet implemented (scheduled for F9)." >&2
    exit 1
fi

JIELI_TOOLCHAIN="$TC" sh "$ROOT/platform/fm1/build_fm1_app.sh"

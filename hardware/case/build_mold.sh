#!/bin/bash
# v1 개선 몰드를 STL로 내보낸다. OPENSCAD 환경 변수로 실행 파일을 바꿀 수 있다.
set -euo pipefail

OPENSCAD="${OPENSCAD:-/Applications/MacPorts/OpenSCAD.app/Contents/MacOS/OpenSCAD}"
CASE_DIR="$(cd "$(dirname "$0")" && pwd)"
OUT_DIR="$CASE_DIR/export"
mkdir -p "$OUT_DIR"

"$OPENSCAD" -q -D 'part="mold"' -o "$OUT_DIR/mold_v1.stl" "$CASE_DIR/mold_v1.scad"
echo "$OUT_DIR/mold_v1.stl"

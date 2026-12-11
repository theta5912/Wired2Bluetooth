#!/bin/bash
# v2 케이스 43.5 mm 판의 출력 부품(본체, 받침, 뚜껑)을 만든다. OPENSCAD 환경 변수로 실행 파일을 바꿀 수 있다.
set -euo pipefail

OPENSCAD="${OPENSCAD:-openscad}"
CASE_DIR="$(cd "$(dirname "$0")" && pwd)"
OUT_DIR="$CASE_DIR/export/v2_case_a_43_5"
mkdir -p "$OUT_DIR"

for part in body tray lid; do
    "$OPENSCAD" -q --hardwarnings -D "part=\"$part\"" -o "$OUT_DIR/v2_a_43_5_$part.stl" "$CASE_DIR/v2_case_a_43_5.scad"
    echo "$OUT_DIR/v2_a_43_5_$part.stl"
done

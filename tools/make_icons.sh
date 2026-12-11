#!/bin/sh
# SVG 아이콘으로 화면용 JPG를 만든다. 결과 크기는 SVG의 data-size에 "64"(정사각형) 또는 "53x16"(폭x높이)로 적는다.
# macOS의 swift와 sips를 쓴다.
# 사용법: sh tools/make_icons.sh [SVG 폴더] [JPG 폴더]
#   기본값은 content/icons → data. 공개본 전용 아이콘은 public/content/icons → public/data
set -e
cd "$(dirname "$0")/.."
src="${1:-content/icons}"
out="${2:-data}"
work=$(mktemp -d)
for svg in "$src"/*.svg; do
  name=$(basename "$svg" .svg)
  size=$(sed -n 's/.*data-size="\([0-9x]*\)".*/\1/p' "$svg" | head -1)
  width=${size%x*}
  height=${size#*x}
  swift tools/svg_to_png.swift "$svg" "$work/$name.png" "$width" "$height"
  sips -s format jpeg -s formatOptions 95 "$work/$name.png" --out "$out/$name.jpg" >/dev/null
  echo "$out/$name.jpg (${width}x${height}px)"
done
rm -rf "$work"

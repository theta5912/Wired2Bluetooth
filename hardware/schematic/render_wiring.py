#!/usr/bin/env python3
"""배선도 데이터(wiring_*.json)를 제품 사진 없는 SVG로 그린다.

왼쪽에 주 보드(TTGO) 하나, 오른쪽에 나머지 모듈을 세로로 쌓는다. 선은 모듈 사이 통로에서
선마다 자기 세로 줄을 가져 수평 → 수직 → 수평으로 잇는다. 글자는 데이터에 있는 것만 쓴다.

사용법: render_wiring.py <배선.json> <결과.svg>
"""
import html
import json
import sys

# 배치 치수 (px)
MARGIN = 30
TITLE_H = 64
BOX_W = 320
HEAD_H = 30
PIN_GAP = 26
NOTE_GAP = 17
MODULE_GAP = 28
LANE_GAP = 13
CORRIDOR_PAD = 70
LEGEND_ROW_H = 26
NOTE_CHAR_W = 6.6   # 12px 글자 한 자의 대략 폭. 메모를 상자 폭에 맞춰 줄바꿈할 때 쓴다
# 오른쪽 모듈의 핀 줄을 왼쪽 핀 줄과 반 칸 어긋나게 둬서, 다른 선의 수평 구간이 같은 높이에 겹치지 않게 한다
RIGHT_OFFSET = PIN_GAP / 2
FONT = "Helvetica, Arial, sans-serif"


def esc(text):
    return html.escape(text, quote=True)


def wrap_note(note):
    """메모를 상자 안에 들어가게 단어 단위로 나눈다."""
    limit = int((BOX_W - 24) / NOTE_CHAR_W)
    lines, line = [], ""
    for word in note.split(" "):
        if line and len(line) + 1 + len(word) > limit:
            lines.append(line)
            line = word
        else:
            line = (line + " " + word).strip()
    lines.append(line)
    return lines


def note_lines(module):
    return [line for note in module.get("notes", []) for line in wrap_note(note)]


def module_height(module):
    return HEAD_H + PIN_GAP * len(module["pins"]) + NOTE_GAP * len(note_lines(module)) + 12


def legend_rows(data, width):
    """범례 항목을 폭에 맞춰 여러 줄로 나눈다."""
    rows, row, x = [], [], MARGIN
    for net in data["nets"]:
        if not any(w["net"] == net for w in data["wires"]):
            continue
        item_w = 40 + 9 * len(net) + 20
        if row and x + item_w > width - MARGIN:
            rows.append(row)
            row, x = [], MARGIN
        row.append(net)
        x += item_w
    if row:
        rows.append(row)
    return rows


def layout(data):
    """모듈 상자 위치와 핀 끝점을 정한다."""
    left = data["left"]
    right = data["right"]
    wires = data["wires"]
    corridor = CORRIDOR_PAD * 2 + LANE_GAP * len(wires)

    boxes = {}
    anchors = {}
    top = MARGIN + TITLE_H
    lx = MARGIN
    boxes[left["id"]] = (lx, top, BOX_W, module_height(left), left, "right")
    for i, pin in enumerate(left["pins"]):
        anchors[left["id"] + "." + pin] = (lx + BOX_W, top + HEAD_H + PIN_GAP * i + PIN_GAP / 2)

    rx = lx + BOX_W + corridor
    y = top + RIGHT_OFFSET
    for module in right:
        h = module_height(module)
        boxes[module["id"]] = (rx, y, BOX_W, h, module, "left")
        for i, pin in enumerate(module["pins"]):
            anchors[module["id"] + "." + pin] = (rx, y + HEAD_H + PIN_GAP * i + PIN_GAP / 2)
        y += h + MODULE_GAP

    width = rx + BOX_W + MARGIN
    legend_h = LEGEND_ROW_H * len(legend_rows(data, width)) + 20
    height = max(top + module_height(left), y - MODULE_GAP) + legend_h + MARGIN
    lane_x0 = lx + BOX_W + CORRIDOR_PAD
    return boxes, anchors, lane_x0, width, height


def draw_box(out, box):
    x, y, w, h, module, side = box
    out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" fill="#fbfbfb" stroke="#333" stroke-width="1.5"/>')
    out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{HEAD_H}" rx="8" fill="#e9eef5" stroke="#333" stroke-width="1.5"/>')
    out.append(f'<text x="{x + w / 2}" y="{y + 20}" text-anchor="middle" font-size="14" font-weight="bold">{esc(module["name"])}</text>')
    for i, pin in enumerate(module["pins"]):
        py = y + HEAD_H + PIN_GAP * i + PIN_GAP / 2
        if side == "right":
            out.append(f'<text x="{x + w - 14}" y="{py + 5}" text-anchor="end" font-size="14">{esc(pin)}</text>')
            out.append(f'<circle cx="{x + w}" cy="{py}" r="4" fill="#fff" stroke="#333" stroke-width="1.5"/>')
        else:
            out.append(f'<text x="{x + 14}" y="{py + 5}" font-size="14">{esc(pin)}</text>')
            out.append(f'<circle cx="{x}" cy="{py}" r="4" fill="#fff" stroke="#333" stroke-width="1.5"/>')
    ny = y + HEAD_H + PIN_GAP * len(module["pins"]) + 12
    for note in note_lines(module):
        out.append(f'<text x="{x + 12}" y="{ny}" font-size="12" fill="#555">{esc(note)}</text>')
        ny += NOTE_GAP


def draw_wires(out, data, anchors, lane_x0):
    nets = data["nets"]
    wires = data["wires"]
    # 선끼리 덜 엇갈리도록 위에서 시작하는 선부터 왼쪽 줄을 준다
    order = sorted(range(len(wires)), key=lambda i: min(anchors[wires[i]["from"]][1], anchors[wires[i]["to"]][1]))
    for lane, i in enumerate(order):
        wire = wires[i]
        x1, y1 = anchors[wire["from"]]
        x2, y2 = anchors[wire["to"]]
        lx = lane_x0 + LANE_GAP * lane
        color = nets[wire["net"]]
        points = f"{x1},{y1} {lx},{y1} {lx},{y2} {x2},{y2}"
        out.append(f'<polyline points="{points}" fill="none" stroke="{color}" stroke-width="2.4" stroke-linejoin="round"/>')
        out.append(f'<circle cx="{lx}" cy="{y1}" r="2.6" fill="{color}"/>')


def draw_legend(out, data, width, height):
    rows = legend_rows(data, width)
    y = height - MARGIN - LEGEND_ROW_H * (len(rows) - 1) - 6
    for row in rows:
        x = MARGIN
        for net in row:
            color = data["nets"][net]
            out.append(f'<line x1="{x}" y1="{y}" x2="{x + 26}" y2="{y}" stroke="{color}" stroke-width="3"/>')
            out.append(f'<text x="{x + 32}" y="{y + 5}" font-size="13">{esc(net)}</text>')
            x += 40 + 9 * len(net) + 20
        y += LEGEND_ROW_H


def render(data):
    boxes, anchors, lane_x0, width, height = layout(data)
    missing = [p for w in data["wires"] for p in (w["from"], w["to"]) if p not in anchors]
    if missing:
        raise SystemExit("없는 핀: " + ", ".join(missing))
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}" font-family="{FONT}">',
           f'<rect width="{width}" height="{height}" fill="#fff"/>',
           f'<text x="{MARGIN}" y="{MARGIN + 22}" font-size="22" font-weight="bold">{esc(data["title"])}</text>',
           f'<text x="{MARGIN}" y="{MARGIN + 46}" font-size="14" fill="#444">{esc(data["subtitle"])}</text>']
    draw_wires(out, data, anchors, lane_x0)
    for box in boxes.values():
        draw_box(out, box)
    draw_legend(out, data, width, height)
    out.append("</svg>")
    return "\n".join(out) + "\n", width, height


def main():
    if len(sys.argv) != 3:
        print(__doc__.strip().splitlines()[-1])
        return 2
    with open(sys.argv[1], encoding="utf-8") as f:
        data = json.load(f)
    svg, width, height = render(data)
    with open(sys.argv[2], "w", encoding="utf-8") as f:
        f.write(svg)
    print(f"{sys.argv[2]} ({width} x {height})")
    return 0


if __name__ == "__main__":
    sys.exit(main())

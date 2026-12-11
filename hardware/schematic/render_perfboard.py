#!/usr/bin/env python3
"""만능기판 배치 데이터(JSON)를 검사하고 앞면·뒷면 그림(SVG)으로 그린다.

사용법: render_perfboard.py <배치.json> <결과.svg>
검사: 구멍 겹침, 몸통 아래 핀, 뒷면 선 연결, 넷마다 하나로 이어졌는지, 다른 넷끼리 붙은 납땜 구멍.
뒷면은 판을 좌우로 뒤집어 본 모양으로 그린다.
"""
import html
import json
import sys

PITCH_PX = 34      # 구멍 간격 (그림)
MARGIN = 40
LABEL_W = 210      # 앞면 오른쪽 선 이름 칸
GAP = 70           # 앞면과 뒷면 사이
TOP = 120          # 제목 칸


def cells(body):
    x0, y0, x1, y1 = body
    return {(x, y) for x in range(x0, x1 + 1) for y in range(y0, y1 + 1)}


def check(d):
    """문제를 (오류, 경고) 목록으로 돌려준다."""
    errors, warns = [], []
    cols, rows = d["grid"]["cols"], d["grid"]["rows"]
    owner = {}  # 구멍 -> (넷, 무엇)

    def take(at, net, what):
        at = tuple(at)
        if not (0 <= at[0] < cols and 0 <= at[1] < rows):
            errors.append(f"{what} {at}: 판 밖")
        if at in owner and owner[at][0] != net:
            errors.append(f"{what} {at}: {owner[at][1]}({owner[at][0]})와 겹침")
        owner.setdefault(at, (net, what))

    for p in d["parts"]:
        for pin in p["pins"]:
            take(pin["at"], pin["net"], f'{p["id"]}.{pin["name"] or "다리"}')
    for w in d["wires"]:
        take(w["at"], w["net"], f'선 {w["label"]}')

    # 몸통 아래(앞면)에는 다른 부품 핀과 선이 올 수 없다
    bodies = {p["id"]: cells(p["body"]) for p in d["parts"]}
    for p in d["parts"]:
        own = {tuple(pin["at"]) for pin in p["pins"]}
        for at, (net, what) in owner.items():
            if at in bodies[p["id"]] and at not in own:
                errors.append(f'{what} {at}: {p["id"]} 몸통 아래')
    ids = list(bodies)
    for i, a in enumerate(ids):
        for b in ids[i + 1:]:
            if bodies[a] & bodies[b]:
                errors.append(f"{a}와 {b} 몸통이 겹침")

    # 뒷면 선: 이웃 구멍으로만 이어지고, 다른 넷 구멍을 지나지 않는다
    solder = {at: net for at, (net, _) in owner.items()}
    edges = {}
    for t in d["back"]:
        path = [tuple(q) for q in t["path"]]
        for a, b in zip(path, path[1:]):
            if abs(a[0] - b[0]) + abs(a[1] - b[1]) != 1:
                errors.append(f'{t["net"]} 선 {a}→{b}: 이웃 구멍이 아님')
            edges.setdefault(t["net"], []).append((a, b))
        for q in path:
            if solder.get(q, t["net"]) != t["net"]:
                errors.append(f'{t["net"]} 선이 {q}({solder[q]})를 지남')
            solder[q] = t["net"]

    # 넷마다 핀과 선이 하나로 이어졌는지
    for net in d["nets"]:
        ends = [at for at, (n, _) in owner.items() if n == net]
        if not ends:
            continue
        seen, todo = {ends[0]}, [ends[0]]
        while todo:
            cur = todo.pop()
            for a, b in edges.get(net, []):
                for x, y in ((a, b), (b, a)):
                    if x == cur and y not in seen:
                        seen.add(y)
                        todo.append(y)
        for at in ends:
            if at not in seen:
                errors.append(f"{net}: {owner[at][1]} {at}이 이어지지 않음")

    # 다른 넷 납땜 구멍이 붙어 있으면 경고 (한 부품의 핀끼리는 원래 붙어 있어 뺀다)
    part_of = {tuple(pin["at"]): p["id"] for p in d["parts"] for pin in p["pins"]}
    for (x, y), net in solder.items():
        for q in ((x + 1, y), (x, y + 1)):
            if q in solder and solder[q] != net:
                same_part = part_of.get((x, y)) and part_of.get((x, y)) == part_of.get(q)
                if not same_part:
                    warns.append(f"{(x, y)}({net})와 {q}({solder[q]})가 붙어 있음")
    return errors, warns


def name(at):
    return f"{chr(ord('A') + at[0])}{at[1] + 1}"


def render(d):
    cols, rows = d["grid"]["cols"], d["grid"]["rows"]
    bw, bh = cols * PITCH_PX, rows * PITCH_PX
    fx, bx = MARGIN, MARGIN + bw + LABEL_W + GAP
    y0 = TOP
    width = bx + bw + MARGIN
    legend_rows = (len(d["nets"]) + 2) // 3
    height = y0 + bh + 34 + legend_rows * 26 + 12 + len(d["notes"]) * 22 + 10
    nets = d["nets"]
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
           f'viewBox="0 0 {width} {height}" font-family="Apple SD Gothic Neo, sans-serif">',
           f'<rect width="{width}" height="{height}" fill="#ffffff"/>']

    def text(x, y, s, size=13, anchor="start", weight="normal", color="#222"):
        out.append(f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" '
                   f'font-weight="{weight}" fill="{color}">{html.escape(s)}</text>')

    def center(ox, at, mirror):
        x = cols - 1 - at[0] if mirror else at[0]
        return ox + (x + 0.5) * PITCH_PX, y0 + (at[1] + 0.5) * PITCH_PX

    text(MARGIN, 34, d["title"], 20, weight="bold")
    text(MARGIN, 60, d["subtitle"], 13, color="#555")

    for ox, mirror, title in ((fx, False, d["views"]["front"]), (bx, True, d["views"]["back"])):
        text(ox, y0 - 30, title, 14, weight="bold")
        out.append(f'<rect x="{ox}" y="{y0}" width="{bw}" height="{bh}" rx="4" fill="#e9dcae" stroke="#9a8a55"/>')
        # 칸 이름
        for c in range(cols):
            cx, _ = center(ox, (c, 0), mirror)
            text(cx, y0 - 8, chr(ord("A") + c), 11, "middle", color="#777")
        for r in range(rows):
            text(ox - 8, y0 + (r + 0.5) * PITCH_PX + 4, str(r + 1), 11, "end", color="#777")
        for c in range(cols):
            for r in range(rows):
                cx, cy = center(ox, (c, r), mirror)
                out.append(f'<circle cx="{cx}" cy="{cy}" r="4" fill="#ffffff" stroke="#b8a46a"/>')

    # 앞면: 부품 몸통, 핀, 선
    for p in d["parts"]:
        x0, y_0, x1, y1 = p["body"]
        ax, ay = center(fx, (x0, y_0), False)
        bx1, by1 = center(fx, (x1, y1), False)
        pad = PITCH_PX * 0.38
        style = {"resistor": ("#cfe3f5", "#4d7fae"), "transistor": ("#3a3a3a", "#111"),
                 "adapter": ("#2f6d3a", "#1b4422")}[p["kind"]]
        out.append(f'<rect x="{ax - pad}" y="{ay - pad}" width="{bx1 - ax + pad * 2}" height="{by1 - ay + pad * 2}" '
                   f'rx="6" fill="{style[0]}" fill-opacity="0.85" stroke="{style[1]}"/>')
        lc = "#ffffff" if p["kind"] != "resistor" else "#1d3b57"
        text((ax + bx1) / 2, (ay + by1) / 2 - 2, p["id"], 12, "middle", "bold", lc)
        text((ax + bx1) / 2, (ay + by1) / 2 + 13, p["label"], 10, "middle", color=lc)
        for pin in p["pins"]:
            cx, cy = center(fx, pin["at"], False)
            out.append(f'<circle cx="{cx}" cy="{cy}" r="7" fill="{nets[pin["net"]]["color"]}" stroke="#fff" stroke-width="1.5"/>')
            if pin["name"]:
                text(cx, cy + 4, pin["name"], 10, "middle", "bold", "#fff")
    for i, w in enumerate(d["wires"]):
        cx, cy = center(fx, w["at"], False)
        color = nets[w["net"]]["color"]
        out.append(f'<rect x="{cx - 7}" y="{cy - 7}" width="14" height="14" fill="{color}" stroke="#fff" stroke-width="1.5"/>')
        # 선 목록은 앞면 오른쪽에 구멍 이름과 함께 적는다(이끌림 선은 부품을 가려 그리지 않는다)
        ly = y0 + 14 + i * 30
        lx = fx + bw + 24
        out.append(f'<rect x="{lx}" y="{ly - 11}" width="12" height="12" fill="{color}"/>')
        text(lx + 20, ly, f'{name(w["at"])}  {w["label"]}', 12, color=color)

    # 뒷면: 납땜 구멍과 선
    for t in d["back"]:
        color = nets[t["net"]]["color"]
        pts = " ".join("%.1f,%.1f" % center(bx, q, True) for q in t["path"])
        out.append(f'<polyline points="{pts}" stroke="{color}" stroke-width="7" stroke-linecap="round" '
                   f'stroke-linejoin="round" fill="none" opacity="0.9"/>')
    for p in d["parts"]:
        for pin in p["pins"]:
            cx, cy = center(bx, pin["at"], True)
            out.append(f'<circle cx="{cx}" cy="{cy}" r="7" fill="#c0c0c0" stroke="{nets[pin["net"]]["color"]}" stroke-width="3"/>')
            if pin["name"]:
                text(cx, cy + 4, pin["name"], 9, "middle", "bold", "#222")
    for w in d["wires"]:
        cx, cy = center(bx, w["at"], True)
        out.append(f'<rect x="{cx - 7}" y="{cy - 7}" width="14" height="14" fill="#c0c0c0" '
                   f'stroke="{nets[w["net"]]["color"]}" stroke-width="3"/>')

    # 범례와 메모
    ly = y0 + bh + 34
    for i, (key, n) in enumerate(nets.items()):
        x = MARGIN + (i % 3) * 200
        y = ly + (i // 3) * 26
        out.append(f'<rect x="{x}" y="{y - 11}" width="22" height="8" fill="{n["color"]}"/>')
        text(x + 30, y - 3, n["label"], 12)
    ny = ly + ((len(nets) + 2) // 3) * 26 + 12
    for i, note in enumerate(d["notes"]):
        text(MARGIN, ny + i * 22, f"• {note}", 12, color="#333")
    out.append("</svg>")
    return "\n".join(out)


def main():
    if len(sys.argv) != 3:
        sys.exit("사용법: render_perfboard.py <배치.json> <결과.svg>")
    with open(sys.argv[1], encoding="utf-8") as f:
        d = json.load(f)
    errors, warns = check(d)
    for w in warns:
        print("경고:", w)
    for e in errors:
        print("오류:", e)
    if errors:
        sys.exit(1)
    with open(sys.argv[2], "w", encoding="utf-8") as f:
        f.write(render(d))
    print("검사 통과, 그림:", sys.argv[2])


if __name__ == "__main__":
    main()

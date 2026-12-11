# content/의 JSON 파일로 펌웨어용 헤더를 만든다. 값은 content/에서만 고친다.
#   screen.json  → src/generated_screen.h  (SCREEN_ 화면 배치와 이미지 경로)
#   battery.json → src/generated_battery.h (BATTERY_ 전압과 잔량 대응)
# 이름은 접두어 뒤에 JSON 경로를 대문자로 이은 것이다. 예: status_bar.slot.x → SCREEN_STATUS_BAR_SLOT_X
# "_"로 시작하는 키는 설명이라 건너뛴다. "0x"로 시작하는 문자열은 숫자로 쓴다.
import json
import os
import re

Import("env")

project_dir = env.subst("$PROJECT_DIR")
SOURCES = [
    ("screen.json", "SCREEN", "generated_screen.h"),
    ("battery.json", "BATTERY", "generated_battery.h"),
]

HEX = re.compile(r"^0x[0-9A-Fa-f]+$")


def value(item):
    if isinstance(item, str):
        return item if HEX.match(item) else json.dumps(item)
    if isinstance(item, dict):
        return "{" + ", ".join(value(v) for k, v in item.items() if not k.startswith("_")) + "}"
    if isinstance(item, list):
        return "{" + ", ".join(value(v) for v in item) + "}"
    return str(item)


def emit(lines, prefix, node):
    for key, item in node.items():
        if key.startswith("_"):
            continue
        name = "{}_{}".format(prefix, key.upper())
        if isinstance(item, dict):
            emit(lines, name, item)
        else:
            lines.append("#define {} {}".format(name, value(item)))
            if isinstance(item, list):
                lines.append("#define {}_COUNT {}".format(name, len(item)))


def generate(source_name, prefix, header_name):
    source_path = os.path.join(project_dir, "content", source_name)
    header_path = os.path.join(project_dir, "src", header_name)
    with open(source_path, encoding="utf-8") as source:
        data = json.load(source)

    lines = ["#pragma once", "", "// content/{}에서 생성한다. 직접 고치지 않는다.".format(source_name)]
    emit(lines, prefix, data)
    header = "\n".join(lines) + "\n"

    # 내용이 같으면 쓰지 않아 다시 컴파일되지 않게 한다
    old = None
    if os.path.exists(header_path):
        with open(header_path, encoding="utf-8") as current:
            old = current.read()
    if old != header:
        with open(header_path, "w", encoding="utf-8") as target:
            target.write(header)


for source_name, prefix, header_name in SOURCES:
    generate(source_name, prefix, header_name)

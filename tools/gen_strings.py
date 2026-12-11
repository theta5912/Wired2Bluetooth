# content/strings.json으로 펌웨어용 헤더를 만든다. 문구는 content/에서만 고친다.
import json
import os

Import("env")

project_dir = env.subst("$PROJECT_DIR")
source_path = os.path.join(project_dir, "content", "strings.json")
consumer_keys_path = os.path.join(project_dir, "content", "consumer_keys.json")
update_page_path = os.path.join(project_dir, "content", "update_page.html")
header_path = os.path.join(project_dir, "src", "generated_strings.h")

with open(source_path, encoding="utf-8") as source:
    strings = json.load(source)

lines = ["#pragma once", "", "// content/strings.json에서 생성한다. 직접 고치지 않는다."]
for key, value in strings.items():
    lines.append("#define STR_{} {}".format(key.upper(), json.dumps(value)))

# 볼륨 키 표. src/core/key_translate.h의 ConsumerKey 초기값이다.
# 소비자 사용 코드(HID Usage Tables, Consumer 페이지)를 리포트 순서(하위 바이트 먼저)로 나눈다
with open(consumer_keys_path, encoding="utf-8") as source:
    consumer_keys = json.load(source)
entries = []
for key in consumer_keys:
    usage = int(key["consumer_usage"], 16)
    entries.append("{{{}, {{0x{:02X}, 0x{:02X}}}}}".format(key["usb_key"], usage & 0xFF, usage >> 8))
lines.append("#define CONSUMER_KEY_TABLE {{{}}}".format(", ".join(entries)))

# 업데이트 모드의 웹 페이지
with open(update_page_path, encoding="utf-8") as source:
    lines.append("#define STR_UPDATE_PAGE {}".format(json.dumps(source.read())))

header = "\n".join(lines) + "\n"

# 내용이 같으면 쓰지 않아 불필요한 재빌드를 막는다
current = None
if os.path.exists(header_path):
    with open(header_path, encoding="utf-8") as existing:
        current = existing.read()

if current != header:
    with open(header_path, "w", encoding="utf-8") as output:
        output.write(header)

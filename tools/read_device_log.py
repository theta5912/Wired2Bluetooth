# 기기 로그를 시리얼로 받아 화면에 출력한다. 사용법은 docs/Build.md를 본다.
# 보드의 자동 리셋 회로는 DTR, RTS 중 하나만 켜졌을 때 EN이나 GPIO0을 내린다.
# macOS는 포트를 열면 둘을 켰다가 pyserial이 DTR, RTS 순서로 끄면서 그 사이에 리셋이 걸린다.
# 둘 다 켠 채로 열고 닫으면 기기가 재시작하지 않는다.
import sys
import time

import serial

SETTLE_SECONDS = 0.5
READ_TIMEOUT_SECONDS = 30
COMMAND_DUMP = b"l"
END_MARKER = "=== LOG END ==="

port = sys.argv[1]
link = serial.Serial()
link.port = port
link.baudrate = 115200
link.timeout = 0.2
link.dtr = True
link.rts = True
link.open()

time.sleep(SETTLE_SECONDS)
link.reset_input_buffer()
link.write(COMMAND_DUMP)

deadline = time.time() + READ_TIMEOUT_SECONDS
printing = False
while time.time() < deadline:
    text = link.readline().decode("utf-8", "replace").rstrip()
    if text.startswith("=== LOG BEGIN"):
        printing = True
    if printing and text:
        print(text)
    if text == END_MARKER:
        break
link.close()

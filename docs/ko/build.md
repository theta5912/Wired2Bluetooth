# 펌웨어 빌드와 설치

macOS에서 확인한 절차입니다. 라이브러리와 플랫폼 버전은 `platformio.ini`에 고정되어 있습니다(espressif32 6.5.0 = Arduino-ESP32 2.0.14).

## 준비

```bash
python3 -m venv ~/.platformio/penv
```

```bash
~/.platformio/penv/bin/pip install platformio
```

## 빌드 환경

| 환경 | 대상 |
|---|---|
| `ttgo-internal` | v1 (내장 버튼만) |
| `ttgo-v2` | v2 (전원 스위치 IO37, 키보드 전원 IO21). **IO37 풀업(100kΩ)을 단 기기에만 올립니다** |
| `ttgo-internal-wifi`, `ttgo-v2-wifi` | 위와 같은 펌웨어를 Wi-Fi로 올릴 때 |

펌웨어에는 빌드 환경 이름이 들어 있어, 무선 업데이트 때 다른 버전의 펌웨어는 받지 않습니다.

## USB로 설치

`<포트>`는 `~/.platformio/penv/bin/pio device list`로 확인합니다. TTGO T-Display는 보통 `/dev/cu.usbserial-` 뒤에 8자리 일련번호가 붙습니다.

펌웨어:

```bash
~/.platformio/penv/bin/pio run -e ttgo-v2 -t upload --upload-port <포트>
```

화면 이미지(처음 한 번, 또는 `data/`를 바꿨을 때):

```bash
~/.platformio/penv/bin/pio run -e ttgo-v2 -t uploadfs --upload-port <포트>
```

v1은 `ttgo-v2` 대신 `ttgo-internal`을 씁니다. 화면 이미지를 다시 올리면 기기 로그도 지워집니다. 페어링 정보와 공유기 정보는 남습니다.

921600 속도에서 통신 오류가 나는 보드는 `platformio.ini`의 `upload_speed`를 115200으로 낮춥니다.

### 다른 기기에 쓰던 보드라면

설치 전에 플래시 전체를 받아 두면 되돌릴 수 있습니다. BLE 페어링 키도 들어 있으니 공개된 곳에 올리지 마세요.

```bash
~/.platformio/penv/bin/python ~/.platformio/packages/tool-esptoolpy/esptool.py --port <포트> read_flash 0 0x400000 backup.bin
```

## 무선 업데이트

1. 기기에서 GPIO35 버튼을 누른 채 GPIO0 버튼을 함께 5초 누릅니다. 화면에 `Update mode`가 뜹니다.
2. 저장한 공유기에 접속하면 화면에 공유기 이름, `w2b-xxxx.local`, IP가 나옵니다. 컴퓨터에서 올립니다.

```bash
~/.platformio/penv/bin/pio run -e ttgo-v2-wifi -t upload --upload-port <화면의 IP 또는 w2b-xxxx.local>
```

3. 공유기 정보가 없거나 15초 안에 접속하지 못하면 기기가 자체 Wi-Fi `W2B-Update-XXXX`를 엽니다. 화면의 비밀번호로 접속해 `http://192.168.4.1`에서 펌웨어를 올리거나, 공유기 이름과 비밀번호를 저장합니다. ESP32는 2.4GHz만 접속합니다.
4. 받으면 `Done. Restart` 뒤 다시 시작합니다. 5분 동안 업로드가 없거나 GPIO0을 누르면 일반 모드로 돌아갑니다.

- 업데이트 모드에서는 키보드 입력이 되지 않습니다.
- 배터리만 쓸 때는 측정 전압 3.7V 이상에서만 들어갑니다.
- 새 펌웨어가 정상으로 동작하지 않으면 다음 재시작 때 이전 펌웨어로 돌아갑니다.

## 문구와 화면 바꾸기

화면 문구, 화면 배치, 미디어 키 표는 코드가 아니라 `content/`에서 바꿉니다. 빌드할 때 헤더로 만들어집니다.

| 파일 | 내용 |
|---|---|
| `content/strings.json` | 화면 문구, BLE 이름, 제조사 이름 |
| `content/screen.json` | 화면 배치 |
| `content/battery.json` | 배터리 잔량 곡선 |
| `content/consumer_keys.json` | 미디어 키로 바꿔 보낼 키와 HID 소비자 사용 코드 |
| `content/icons/*.svg` | 아이콘 원본. `sh tools/make_icons.sh`가 `data/`에 JPG를 만듭니다(macOS) |

## 기기 로그

기기는 상태 변화를 SPIFFS에 남깁니다(키 입력 내용은 남기지 않습니다). 기기를 재시작시키지 않고 읽습니다.

```bash
~/.platformio/penv/bin/python tools/read_device_log.py <포트>
```

형식은 `부팅번호 부팅후ms 이름 값 [글자]`입니다. 키보드 인식(`KBD_ATTACH`), USB 복구(`USB_RETRY`), BLE 연결(`BLE_CONNECT`) 같은 기록으로 문제를 좁힐 수 있습니다.

## 단위 시험

하드웨어 없이 PC에서 돌립니다.

```bash
for t in test/native/*_test.cpp; do clang++ -std=c++11 -Wall -Wextra "$t" -o /tmp/w2b_test && /tmp/w2b_test || echo "실패: $t"; done
```

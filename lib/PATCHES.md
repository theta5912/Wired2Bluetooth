# 벤더링한 라이브러리의 수정 내역

한국어 | [English](PATCHES.en.md) | [日本語](PATCHES.ja.md)

원본과 비교해 확인한 내역이다. 줄 끝 공백과 줄바꿈 차이는 제외했다.

## USB_Host_Shield_2.0

원본: [felis/USB_Host_Shield_2.0](https://github.com/felis/USB_Host_Shield_2.0) 1.6.1. `TTGO_T_DISPLAY`를 정의해야 아래 핀이 적용된다.

| 파일 | 수정 |
|---|---|
| `UsbCore.h` | `MAX3421e<P33, P17>` 사용 (SS 33, INT 17) |
| `usbhost.h` | SPI 핀을 SCK 25, MOSI 26, MISO 27, SS 33으로 지정하고 `USB_SPI.begin()`에 핀 전달 |
| `avrpins.h` | 핀 정의 추가, `pinNum()` 추가 |
| `hidboot.h`, `hidboot.cpp` | `OnKeyReport(KBDINFO*)` 가상 함수와 호출 추가 |
| `Usb.h` | 주석 처리된 `TTGO_T_DISPLAY` 한 줄 |
| `Usb.cpp`, `UsbCore.h` | 끝없이 기다리던 반복 세 곳에 전송 제한 시간(`USB_XFER_TIMEOUT`, 5초)을 넣음(2026-12-11). `InTransfer`의 토글 오류 반복, `OutTransfer`의 전송 완료 대기 두 곳. 끊은 횟수와 위치를 `getXferTimeoutCount()`, `getXferTimeoutSite()`로 알려 준다. 토글 오류가 3번(`USB_TOGERR_SWITCH`) 넘게 이어지면 장치가 보낸 토글을 그대로 기대하는 방식을 번갈아 써서 반복을 푼다. HHKB(내장 허브)로 바꿔 꽂을 때 허브 상태 확인이 토글 오류 반복에 갇혀 태스크 워치독이 재시작시킨 것을 코어 덤프로 확인해 고쳤다 |

`OnKeyReport`는 없앨 수 있다. `HIDReportParser::Parse()`가 순수 가상 함수이므로 파서를 상속해 재정의하면 된다. 2단계에서 옮긴다.

## ESP32-BLE-Keyboard (삭제)

원본: [T-vK/ESP32-BLE-Keyboard](https://github.com/T-vK/ESP32-BLE-Keyboard) 0.3.0. 2026-11-06에 `src/drivers/ble_hid/`로 대체하고 삭제했다. 처음에는 쓰던 부분을 옮겼으나, 원본에 라이선스가 없어 공개를 위해 2026-12-10에 다시 작성했다. 키보드 설명자는 USB HID 1.11 부록 B.1, 미디어 키는 Consumer 사용 코드를 그대로 보내는 형식(16비트 배열)으로 바꿨고, 서비스는 NimBLE의 `NimBLEHIDDevice`로 만든다. 이전 내역은 커밋 이력에 있다.

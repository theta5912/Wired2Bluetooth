# Wired2Bluetooth

한국어 | [English](README.en.md) | [日本語](README.ja.md)

유선 USB 키보드를 블루투스(BLE) 키보드로 바꿔 주는 작은 어댑터입니다. 키보드 뒤에 붙여 두고, 키보드를 꽂으면 Mac, iPad 같은 기기에 블루투스 키보드로 연결됩니다(Mac과 iPad에서 확인).

- 유선 USB 키보드를 그대로 사용 (허브가 들어 있는 키보드 포함)
- 블루투스 기기 3대까지 슬롯으로 전환
- 18650 배터리로 무선 사용, USB-C로 충전
- 화면에 누른 키, 연결 상태, 배터리 잔량 표시
- 잠금 키(Caps Lock 등) LED가 컴퓨터 상태를 따름, 볼륨·음소거 키 지원
- Wi-Fi로 펌웨어 업데이트

## 시연 영상

[![Wired2Bluetooth v2 시연 영상](docs/images/demo_v2.gif)](https://www.youtube.com/watch?v=9bIrRS2Vypw)

키보드를 꽂아 연결하고 입력하는 장면입니다. 그림을 누르면 YouTube에서 전체 영상(약 5분)을 볼 수 있습니다. 부품, 조립한 모습, 키보드에 달아 쓰는 모습을 담았습니다.

## 두 가지 버전

| | v1 | v2 |
|---|---|---|
| 상태 | 완성, 일상 사용 중 | 동작 확인, 케이스와 일부 증상은 시험 중 |
| 전원 끄기 | 버튼으로 절전 | 전원 스위치로 끄면 키보드 전원까지 끊김 (꺼진 채 충전 가능) |
| 추가 부품 | 없음 | 키보드 전원 차단 회로(AO3401 + 2N3904), 스위치, 풀업 저항 |
| 케이스 | v1 몰드 (키보드 뒤 벨크로) | 45° 쐐기 일체형 본체, 키보드 뒤 슬라이드 레일 |
| 펌웨어 빌드 환경 | `ttgo-internal` | `ttgo-v2` |

## 배선

| v1 | v2 |
|---|---|
| ![v1 배선도 (부품 그림)](hardware/schematic/wiring_v1_drawn.png) | ![v2 배선도 (부품 그림)](hardware/schematic/wiring_v2_drawn.png) |

핀 연결만 정리한 그림:

| v1 | v2 |
|---|---|
| ![v1 배선도](hardware/schematic/wiring_v1.png) | ![v2 배선도](hardware/schematic/wiring_v2.png) |

## 문서

- [부품 목록](docs/ko/parts.md)
- [조립과 배선](docs/ko/assembly.md)
- [펌웨어 빌드와 설치](docs/ko/build.md)
- [사용법](docs/ko/usage.md)
- [케이스 출력과 조립](docs/ko/case.md)

## 폴더 구성

| 폴더 | 내용 |
|---|---|
| `src/` | 펌웨어 (PlatformIO, Arduino-ESP32) |
| `content/` | 화면 문구, 화면 배치, 아이콘 원본, 업데이트 웹 페이지 |
| `data/` | 화면 이미지 (기기의 SPIFFS에 올림) |
| `lib/USB_Host_Shield_2.0/` | 수정해 넣은 USB 호스트 라이브러리 (수정 내역: `lib/PATCHES.md`) |
| `test/native/` | PC에서 돌리는 단위 시험 |
| `tools/` | 빌드·아이콘·기기 로그 도구 |
| `hardware/case/` | 케이스 OpenSCAD 원본과 STL |
| `hardware/schematic/` | 배선도 데이터와 그림, 전원 차단 회로 배치도 |

## 라이선스

- 펌웨어와 도구: [GPL-3.0-or-later](LICENSE)
- 케이스 모델, 배선도, 문서: [CC BY-SA 4.0](LICENSES/CC-BY-SA-4.0.txt)
- 함께 들어 있는 외부 자료: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)

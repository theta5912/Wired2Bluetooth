# Third-party notices / 외부 자료 고지

이 저장소에 함께 들어 있는 외부 자료와 그 라이선스입니다.
Third-party material included in this repository and its licenses.

| 자료 / Material | 위치 / Path | 출처 / Source | 라이선스 / License | 비고 / Notes |
|---|---|---|---|---|
| USB Host Shield Library 2.0 | `lib/USB_Host_Shield_2.0/` | [felis/USB_Host_Shield_2.0](https://github.com/felis/USB_Host_Shield_2.0) 1.6.1, Copyright (C) 2011 Circuits At Home, LTD. | GPL-2.0-or-later (`lib/USB_Host_Shield_2.0/LICENSE`) | 수정함. 수정 내역은 `lib/PATCHES.md` / Modified, see `lib/PATCHES.md` |
| 배터리 표시 이미지 / Battery indicator images | `data/battery_01.jpg` ~ `data/battery_05.jpg` | [0015/ThatProject](https://github.com/0015/ThatProject/tree/master/ESP32_TTGO/TTGO_Battery_Indicator) (TTGO_Battery_Indicator) | Apache-2.0 (`LICENSES/Apache-2.0.txt`) | 원본과 같음 / Unmodified |

키 이미지(`data/key_*.jpg`, `data/keys/`)의 글자는 [나눔고딕](https://hangeul.naver.com/font)(SIL Open Font License 1.1)으로 그렸습니다. 글꼴 파일은 들어 있지 않습니다.
The labels in the key images (`data/key_*.jpg`, `data/keys/`) were drawn with NanumGothic (SIL Open Font License 1.1). The font files are not included.

화면의 연결 표시(BT 글자)와 WIN 키 이미지(⌘ 기호)는 상표 로고 없이 직접 그린 아이콘입니다(`content/icons/`).
The connection status ("BT" text) and WIN key images (⌘ symbol) are original icons without trademark logos (`content/icons/`).

빌드할 때 PlatformIO가 내려받는 라이브러리(NimBLE-Arduino, TFT_eSPI, TJpg_Decoder, Button2)는 이 저장소에 들어 있지 않으며, 각 라이브러리의 라이선스를 따릅니다.
Libraries downloaded by PlatformIO at build time (NimBLE-Arduino, TFT_eSPI, TJpg_Decoder, Button2) are not included in this repository and remain under their own licenses.

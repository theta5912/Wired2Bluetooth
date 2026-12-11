# 조립과 배선

## 배선도

- v1: [부품 그림](../../hardware/schematic/wiring_v1_drawn.png), [핀 연결](../../hardware/schematic/wiring_v1.png)
- v2: [부품 그림](../../hardware/schematic/wiring_v2_drawn.png), [핀 연결](../../hardware/schematic/wiring_v2.png)

배선은 `hardware/schematic/wiring_v1.json`, `wiring_v2.json`에 데이터로 있고, `python3 hardware/schematic/render_wiring.py <json> <svg>`로 다시 그릴 수 있습니다.

## 핀 연결

| TTGO | 연결 대상 | 쓰임 |
|---|---|---|
| 3V3 | USB Host 3V3 | USB 칩 전원 |
| GND | USB Host GND, 승압 모듈 GND (v2: 차단 회로 GND, 스위치) | |
| IO33 | USB Host SS | SPI |
| IO25 | USB Host SCK | SPI |
| IO26 | USB Host MOSI | SPI |
| IO27 | USB Host MISO | SPI |
| IO17 | USB Host INT | 연결 감지 인터럽트 |
| IO32 | USB Host RST | USB 칩 리셋 |
| 5V | 승압 모듈 입력 (v2: 차단 회로 입력) | USB 5V 또는 배터리 전압 |
| IO21 (v2) | 차단 회로 CTRL | HIGH면 키보드 전원 켜짐 |
| IO37 (v2) | 스위치, 100kΩ 풀업(3V3) | 스위치가 켜지면 GND에 닿아 LOW |

승압 모듈 출력(5V)은 USB Host의 VBUS(USB-A 5V)로 갑니다.

## 꼭 지킬 것

1. **USB Host Shield Mini의 VBUS 개조.** 이 보드는 원래 USB-A의 5V(VBUS)가 3.3V와 이어져 있습니다. 기판의 연결 패턴을 칼로 끊고, VBUS 쪽에 승압 모듈의 5V를 넣습니다. 끊지 않고 5V를 넣으면 3.3V 쪽 칩들이 망가질 수 있습니다. 개조 뒤 테스터로 VBUS와 3.3V가 통하지 않는지 확인하세요.
2. **AO3401 핀 확인 (v2).** 칩의 핀은 보통 1번 G, 2번 S, 3번 D이지만, 변환 기판의 인쇄 번호와 다를 수 있습니다. 납땜한 뒤 테스터로 어느 다리가 G, S, D인지 확인하고 배선하세요. 반대로 달면 키보드 전원이 꺼지지 않거나 켜지지 않습니다.
3. **2N3904 방향 (v2).** 글자 면을 보고 다리를 아래로 두면 왼쪽부터 E, B, C입니다.
4. **처음 전원을 넣기 전에 단락 확인.** TTGO를 빼고 테스터로 다음을 잽니다. 0Ω에 가까우면 전원을 넣지 마세요. 단락된 채 USB 허브에 꽂으면 허브가 꺼질 수 있습니다.
   - 5V ↔ GND, 3V3 ↔ GND: 수백 Ω 이상
   - 5V ↔ 3V3: 열림
   - 승압 모듈 입력·출력 ↔ GND: 수백 Ω 이상
5. **첫 전원은 배터리 없이 USB만으로.** 3V3 핀이 3.3V인지 보고, 뜨거워지는 부품이 없는지 확인한 뒤 배터리를 답니다.

## 키보드 전원 차단 회로 (v2)

부품 연결:

```text
TTGO 5V ──┬── AO3401 S        AO3401 D ── 승압 모듈 입력
          │
         100kΩ
          │
          ├── AO3401 G
          │
     2N3904 C
     2N3904 E ── GND
     2N3904 B ──┬── 10kΩ ── TTGO IO21
                └── 100kΩ ── GND
```

- IO21이 HIGH면 2N3904가 켜져 AO3401 G가 내려가고, 키보드 전원이 켜집니다.
- 기기가 꺼지거나 잠들면 IO21이 풀리고 100kΩ이 B를 내려 키보드 전원이 꺼집니다.
- 만능기판 9 × 7구멍(약 23 × 18mm)에 부품을 눕혀 만든 배치도: [v2_power_board_flat.png](../../hardware/schematic/v2_power_board_flat.png). 배치 데이터는 `v2_power_board_flat.json`이고, `render_perfboard.py`가 연결을 검사한 뒤 그립니다.
- 만든 조각은 XH 2.5 커넥터로 기판에 잇습니다. 실물은 약 27 × 18.7 × 10.3mm였습니다.

## 전원 스위치 (v2)

- KCD11 한 극을 IO37과 GND 사이에 답니다. 켜면 닫혀 LOW, 끄면 열려 HIGH입니다.
- IO37에는 내부 풀업이 없으므로 IO37 ↔ 3V3에 100kΩ을 꼭 답니다. 없으면 입력이 떠서 기기가 저절로 꺼질 수 있습니다.
- 스위치 선이 빠지면 기기가 켜지자마자 "꺼짐"으로 보고 잠듭니다.

## 기판 구성

- TTGO와 USB Host Mini는 만능기판 위 암 핀헤더에 꽂아, 고장 나면 바꿀 수 있게 합니다.
- 승압 모듈은 만능기판 아래에 붙입니다.
- 배터리는 TTGO의 JST 배터리 단자에 잇습니다. TTGO가 충전을 맡습니다.

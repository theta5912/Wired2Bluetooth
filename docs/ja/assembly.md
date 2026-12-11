# 組み立てと配線

## 配線図

- v1: [部品の絵](../../hardware/schematic/wiring_v1_drawn.png), [ピン接続](../../hardware/schematic/wiring_v1.png)
- v2: [部品の絵](../../hardware/schematic/wiring_v2_drawn.png), [ピン接続](../../hardware/schematic/wiring_v2.png)

配線は `hardware/schematic/wiring_v1.json`、`wiring_v2.json` にデータとして入っており、`python3 hardware/schematic/render_wiring.py <json> <svg>` で描き直せます。

## ピン接続

| TTGO | 接続先 | 用途 |
|---|---|---|
| 3V3 | USB Host 3V3 | USB チップの電源 |
| GND | USB Host GND、昇圧モジュール GND(v2: 遮断回路 GND、スイッチ) | |
| IO33 | USB Host SS | SPI |
| IO25 | USB Host SCK | SPI |
| IO26 | USB Host MOSI | SPI |
| IO27 | USB Host MISO | SPI |
| IO17 | USB Host INT | 接続検出の割り込み |
| IO32 | USB Host RST | USB チップのリセット |
| 5V | 昇圧モジュール入力(v2: 遮断回路入力) | USB 5V または電池電圧 |
| IO21(v2) | 遮断回路 CTRL | HIGH でキーボードの電源オン |
| IO37(v2) | スイッチ、100kΩ プルアップ(3V3) | スイッチを入れると GND につながり LOW |

昇圧モジュールの出力(5V)は USB Host の VBUS(USB-A の 5V)へ行きます。

## 必ず守ること

1. **USB Host Shield Mini の VBUS 改造。** このボードは出荷時、USB-A の 5V(VBUS)が 3.3V とつながっています。基板の接続パターンをナイフで切り、VBUS 側に昇圧モジュールの 5V を入れます。切らずに 5V を入れると 3.3V 側のチップが壊れることがあります。改造後、テスターで VBUS と 3.3V が導通していないことを確認してください。
2. **AO3401 のピン確認(v2)。** チップのピンは通常 1 番 G、2 番 S、3 番 D ですが、変換基板の印刷番号と違うことがあります。はんだ付けした後、テスターでどの足が G、S、D かを確認してから配線してください。逆に付けると、キーボードの電源が切れない、または入りません。
3. **2N3904 の向き(v2)。** 文字面を見て足を下に向けると、左から E、B、C です。
4. **最初に電源を入れる前に短絡を確認。** TTGO を外し、テスターで次を測ります。0Ω に近ければ電源を入れないでください。短絡したまま USB ハブにつなぐと、ハブが停止することがあります。
   - 5V ↔ GND、3V3 ↔ GND: 数百 Ω 以上
   - 5V ↔ 3V3: 導通なし
   - 昇圧モジュール入力・出力 ↔ GND: 数百 Ω 以上
5. **最初の電源は電池なしで USB だけで。** 3V3 ピンが 3.3V か、熱くなる部品がないかを確認してから電池をつなぎます。

## キーボード電源遮断回路(v2)

部品の接続:

```text
TTGO 5V ──┬── AO3401 S        AO3401 D ── 昇圧モジュール入力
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

- IO21 が HIGH になると 2N3904 がオンになって AO3401 の G が下がり、キーボードの電源が入ります。
- デバイスが切れたりスリープしたりすると IO21 が解放され、100kΩ が B を下げてキーボードの電源が切れます。
- ユニバーサル基板 9 × 7 穴(約 23 × 18mm)に部品を寝かせて作った配置図: [v2_power_board_flat.png](../../hardware/schematic/v2_power_board_flat.png)。配置データは `v2_power_board_flat.json` で、`render_perfboard.py` が接続を検査してから描きます。
- 作ったピースは XH 2.5 コネクターで基板につなぎます。実物は約 27 × 18.7 × 10.3mm でした。

## 電源スイッチ(v2)

- KCD11 の 1 極を IO37 と GND の間に付けます。入れると閉じて LOW、切ると開いて HIGH です。
- IO37 には内部プルアップがないので、IO37 ↔ 3V3 に必ず 100kΩ を付けます。ないと入力が浮いて、デバイスが勝手に切れることがあります。
- スイッチの線が外れると、デバイスは起動してすぐ「オフ」と判断してスリープします。

## 基板の構成

- TTGO と USB Host Mini はユニバーサル基板上のピンソケットに挿し、故障したら交換できるようにします。
- 昇圧モジュールはユニバーサル基板の下に貼ります。
- 電池は TTGO の JST 電池端子につなぎます。充電は TTGO が行います。

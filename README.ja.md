# Wired2Bluetooth

[한국어](README.md) | [English](README.en.md) | 日本語

有線 USB キーボードを Bluetooth(BLE)キーボードに変える小さなアダプターです。キーボードの背面に取り付けてキーボードをつなぐと、Mac や iPad などに Bluetooth キーボードとして接続します(Mac と iPad で確認)。

- 有線 USB キーボードをそのまま使用(ハブ内蔵のキーボードを含む)
- Bluetooth 機器を最大 3 台までスロットで切り替え
- 18650 電池でワイヤレス動作、USB-C で充電
- 画面に押したキー、接続状態、電池残量を表示
- ロックキー(Caps Lock など)の LED がコンピューターの状態に連動、音量・ミュートキーに対応
- Wi-Fi でファームウェアを更新

## デモ動画

[![Wired2Bluetooth v2 デモ動画](docs/images/demo_v2.gif)](https://www.youtube.com/watch?v=9bIrRS2Vypw)

キーボードをつないで接続し、入力する場面です。画像をクリックすると YouTube で全編(約 5 分)を見られます。部品、組み立てた様子、キーボードに取り付けて使う様子を収めています。

## 2 つのバージョン

| | v1 | v2 |
|---|---|---|
| 状態 | 完成、日常的に使用中 | 動作確認済み、日常的に使用中 |
| 電源オフ | ボタンでスリープ | 電源スイッチを切るとキーボードの電源まで遮断(切った状態で充電可能) |
| 追加部品 | なし | キーボード電源遮断回路(AO3401 + 2N3904)、スイッチ、プルアップ抵抗 |
| ケース | v1 モールド(キーボード背面にマジックテープ) | 45° のくさび一体型本体、キーボード背面のスライドレール |
| ファームウェアのビルド環境 | `ttgo-internal` | `ttgo-v2` |

## 配線

| v1 | v2 |
|---|---|
| ![v1 配線図 (部品の絵)](hardware/schematic/wiring_v1_drawn.png) | ![v2 配線図 (部品の絵)](hardware/schematic/wiring_v2_drawn.png) |

ピン接続だけをまとめた図:

| v1 | v2 |
|---|---|
| ![v1 配線図](hardware/schematic/wiring_v1.png) | ![v2 配線図](hardware/schematic/wiring_v2.png) |

## ドキュメント

- [部品リスト](docs/ja/parts.md)
- [組み立てと配線](docs/ja/assembly.md)
- [ファームウェアのビルドと書き込み](docs/ja/build.md)
- [使い方](docs/ja/usage.md)
- [ケースの印刷と組み立て](docs/ja/case.md)

## フォルダー構成

| フォルダー | 内容 |
|---|---|
| `src/` | ファームウェア(PlatformIO、Arduino-ESP32) |
| `content/` | 画面の文言、画面レイアウト、アイコンの元データ、更新用 Web ページ |
| `data/` | 画面用の画像(デバイスの SPIFFS に書き込む) |
| `lib/USB_Host_Shield_2.0/` | 修正して同梱した USB ホストライブラリ(変更内容: `lib/PATCHES.ja.md`) |
| `test/native/` | PC で実行する単体テスト |
| `tools/` | ビルド・アイコン・デバイスログ用のツール |
| `hardware/case/` | ケースの OpenSCAD ソースと STL |
| `hardware/schematic/` | 配線データと図、電源遮断回路の配置図 |

## ライセンス

- ファームウェアとツール: [GPL-3.0-or-later](LICENSE)
- ケースのモデル、配線図、ドキュメント: [CC BY-SA 4.0](LICENSES/CC-BY-SA-4.0.txt)
- 同梱している外部の素材: [THIRD_PARTY_NOTICES.ja.md](THIRD_PARTY_NOTICES.ja.md)

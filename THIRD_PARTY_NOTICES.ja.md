# サードパーティ資料の表示

[한국어](THIRD_PARTY_NOTICES.md) | [English](THIRD_PARTY_NOTICES.en.md) | 日本語

このリポジトリに含まれている外部の資料とそのライセンスです。

| 資料 | 場所 | 出典 | ライセンス | 備考 |
|---|---|---|---|---|
| USB Host Shield Library 2.0 | `lib/USB_Host_Shield_2.0/` | [felis/USB_Host_Shield_2.0](https://github.com/felis/USB_Host_Shield_2.0) 1.6.1, Copyright (C) 2011 Circuits At Home, LTD. | GPL-2.0-or-later (`lib/USB_Host_Shield_2.0/LICENSE`) | 変更あり。変更内容は `lib/PATCHES.ja.md` |
| 電池残量表示の画像 | `data/battery_01.jpg` ~ `data/battery_05.jpg` | [0015/ThatProject](https://github.com/0015/ThatProject/tree/master/ESP32_TTGO/TTGO_Battery_Indicator) (TTGO_Battery_Indicator) | Apache-2.0 (`LICENSES/Apache-2.0.txt`) | 変更なし |

キー画像(`data/key_*.jpg`、`data/keys/`)の文字は [NanumGothic](https://hangeul.naver.com/font)(SIL Open Font License 1.1)で描きました。フォントファイルは含まれていません。

画面の接続表示(BT の文字)と WIN キーの画像(⌘ 記号)は、商標ロゴを使わずに独自に描いたアイコンです(`content/icons/`)。

ビルド時に PlatformIO がダウンロードするライブラリ(NimBLE-Arduino、TFT_eSPI、TJpg_Decoder、Button2)はこのリポジトリに含まれておらず、それぞれのライセンスに従います。

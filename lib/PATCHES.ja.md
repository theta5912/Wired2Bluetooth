# 同梱ライブラリの変更内容

[한국어](PATCHES.md) | [English](PATCHES.en.md) | 日本語

元のライブラリと比べて確認した内容です。行末の空白と改行の違いは除いています。

## USB_Host_Shield_2.0

元: [felis/USB_Host_Shield_2.0](https://github.com/felis/USB_Host_Shield_2.0) 1.6.1。`TTGO_T_DISPLAY` を定義すると下記のピンが使われます。

| ファイル | 変更 |
|---|---|
| `UsbCore.h` | `MAX3421e<P33, P17>` を使用(SS 33、INT 17) |
| `usbhost.h` | SPI ピンを SCK 25、MOSI 26、MISO 27、SS 33 に指定し、`USB_SPI.begin()` にピンを渡す |
| `avrpins.h` | ピン定義と `pinNum()` を追加 |
| `hidboot.h`、`hidboot.cpp` | 仮想関数 `OnKeyReport(KBDINFO*)` とその呼び出しを追加 |
| `Usb.h` | コメントアウトした `TTGO_T_DISPLAY` の 1 行 |
| `Usb.cpp`、`UsbCore.h` | 無限に待ち続けていたループ 3 か所に転送の制限時間(`USB_XFER_TIMEOUT`、5 秒)を追加(2026-12-11)。`InTransfer` のトグルエラーの繰り返しと、`OutTransfer` の転送完了待ち 2 か所です。打ち切った回数と場所は `getXferTimeoutCount()`、`getXferTimeoutSite()` で分かります。トグルエラーが 3 回(`USB_TOGERR_SWITCH`)を超えて続くと、デバイスが送ったトグルをそのまま期待する方法と交互に使って繰り返しを抜けます。HHKB(ハブ内蔵)に差し替えたとき、ハブ状態の確認がトグルエラーの繰り返しから抜けられず、タスクウォッチドッグが再起動させていたことをコアダンプで確かめて直しました |

`OnKeyReport` はなくせます。`HIDReportParser::Parse()` が純粋仮想関数なので、パーサーを継承して上書きすればよいためです。後の段階で移す予定です。

## ESP32-BLE-Keyboard(削除)

元: [T-vK/ESP32-BLE-Keyboard](https://github.com/T-vK/ESP32-BLE-Keyboard) 0.3.0。2026-11-06 に `src/drivers/ble_hid/` に置き換えて削除しました。最初は使っていた部分を移していましたが、元のライブラリにライセンスがないため、公開に向けて 2026-12-10 に書き直しました。キーボードの記述子は USB HID 1.11 付録 B.1 に従い、メディアキーは Consumer の使用コードをそのまま送る形式(16 ビット配列)にし、サービスは NimBLE の `NimBLEHIDDevice` で作ります。

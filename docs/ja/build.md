# ファームウェアのビルドと書き込み

macOS で確認した手順です。ライブラリとプラットフォームのバージョンは `platformio.ini` で固定しています(espressif32 6.5.0 = Arduino-ESP32 2.0.14)。

## 準備

```bash
python3 -m venv ~/.platformio/penv
```

```bash
~/.platformio/penv/bin/pip install platformio
```

## ビルド環境

| 環境 | 対象 |
|---|---|
| `ttgo-internal` | v1(内蔵ボタンのみ) |
| `ttgo-v2` | v2(電源スイッチ IO37、キーボード電源 IO21)。**IO37 のプルアップ(100kΩ)を付けたデバイスにだけ書き込みます** |
| `ttgo-internal-wifi`、`ttgo-v2-wifi` | 上と同じファームウェアを Wi-Fi で書き込むとき |

ファームウェアにはビルド環境の名前が入っているので、無線アップデートのとき別バージョンのファームウェアは受け付けません。

## USB で書き込む

`<ポート>` は `~/.platformio/penv/bin/pio device list` で確認します。TTGO T-Display はたいてい `/dev/cu.usbserial-` の後に 8 桁のシリアル番号が付きます。

ファームウェア:

```bash
~/.platformio/penv/bin/pio run -e ttgo-v2 -t upload --upload-port <ポート>
```

画面用の画像(最初の 1 回、または `data/` を変えたとき):

```bash
~/.platformio/penv/bin/pio run -e ttgo-v2 -t uploadfs --upload-port <ポート>
```

v1 は `ttgo-v2` の代わりに `ttgo-internal` を使います。画面用の画像を書き直すとデバイスログも消えます。ペアリング情報と Wi-Fi の設定は残ります。

921600 の速度で通信エラーが出るボードは、`platformio.ini` の `upload_speed` を 115200 に下げます。

### 別の用途に使っていたボードなら

書き込む前にフラッシュ全体を読み出しておけば元に戻せます。BLE のペアリング鍵も入っているので、公開の場所には置かないでください。

```bash
~/.platformio/penv/bin/python ~/.platformio/packages/tool-esptoolpy/esptool.py --port <ポート> read_flash 0 0x400000 backup.bin
```

## 無線アップデート

1. デバイスで GPIO35 ボタンを押したまま、GPIO0 ボタンも一緒に 5 秒押します。画面に `Update mode` が出ます。
2. 保存したネットワークにつながると、画面にネットワーク名、`w2b-xxxx.local`、IP アドレスが出ます。コンピューターから書き込みます。

```bash
~/.platformio/penv/bin/pio run -e ttgo-v2-wifi -t upload --upload-port <画面の IP または w2b-xxxx.local>
```

3. ネットワークが保存されていないか、15 秒以内につながらないと、デバイスが自前の Wi-Fi `W2B-Update-XXXX` を開きます。画面のパスワードで接続し、`http://192.168.4.1` でファームウェアを書き込むか、ネットワーク名とパスワードを保存します。ESP32 は 2.4GHz にのみ接続します。
4. 受け取ると `Done. Restart` の後に再起動します。5 分間アップロードがないか、GPIO0 を押すと通常モードに戻ります。

- アップデートモードではキーボード入力は使えません。
- 電池だけのときは、測定電圧が 3.7V 以上の場合にのみ入ります。
- 新しいファームウェアが正常に動かないと、次の再起動で前のファームウェアに戻ります。

## 文言と画面の変更

画面の文言、画面レイアウト、メディアキーの表は、コードではなく `content/` で変えます。ビルド時にヘッダーに変換されます。

| ファイル | 内容 |
|---|---|
| `content/strings.json` | 画面の文言、BLE 名、メーカー名 |
| `content/screen.json` | 画面レイアウト |
| `content/battery.json` | 電池残量の曲線 |
| `content/consumer_keys.json` | メディアキーとして送るキーと HID コンシューマー用途コード |
| `content/icons/*.svg` | アイコンの元データ。`sh tools/make_icons.sh` が `data/` に JPG を作ります(macOS) |

## デバイスログ

デバイスは状態の変化を SPIFFS に記録します(入力した内容は記録しません)。デバイスを再起動させずに読み出します。

```bash
~/.platformio/penv/bin/python tools/read_device_log.py <ポート>
```

形式は `起動番号 起動後ms 名前 値 [文字列]` です。キーボード検出(`KBD_ATTACH`)、USB の復旧(`USB_RETRY`)、BLE 接続(`BLE_CONNECT`)などの記録で問題を絞り込めます。

## 単体テスト

ハードウェアなしで PC で実行します。

```bash
for t in test/native/*_test.cpp; do clang++ -std=c++11 -Wall -Wextra "$t" -o /tmp/w2b_test && /tmp/w2b_test || echo "失敗: $t"; done
```

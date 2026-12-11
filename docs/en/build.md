# Building and installing the firmware

This procedure was checked on macOS. Library and platform versions are pinned in `platformio.ini` (espressif32 6.5.0 = Arduino-ESP32 2.0.14).

## Setup

```bash
python3 -m venv ~/.platformio/penv
```

```bash
~/.platformio/penv/bin/pip install platformio
```

## Build environments

| Environment | Target |
|---|---|
| `ttgo-internal` | v1 (built-in buttons only) |
| `ttgo-v2` | v2 (power switch IO37, keyboard power IO21). **Only flash it to a device with the IO37 pull-up (100kΩ) fitted** |
| `ttgo-internal-wifi`, `ttgo-v2-wifi` | The same firmware, uploaded over Wi-Fi |

The firmware carries its build environment name, so an over-the-air update refuses firmware for the other version.

## Installing over USB

Find `<port>` with `~/.platformio/penv/bin/pio device list`. A TTGO T-Display usually shows up as `/dev/cu.usbserial-` followed by an 8-character serial number.

Firmware:

```bash
~/.platformio/penv/bin/pio run -e ttgo-v2 -t upload --upload-port <port>
```

Screen images (once at first, or after changing `data/`):

```bash
~/.platformio/penv/bin/pio run -e ttgo-v2 -t uploadfs --upload-port <port>
```

For v1, use `ttgo-internal` instead of `ttgo-v2`. Uploading the screen images again also erases the device log. Pairing and Wi-Fi settings are kept.

If a board gets communication errors at 921600, lower `upload_speed` in `platformio.ini` to 115200.

### If the board was used for something else

Reading the whole flash before installing lets you restore it. The dump also contains BLE pairing keys, so do not post it publicly.

```bash
~/.platformio/penv/bin/python ~/.platformio/packages/tool-esptoolpy/esptool.py --port <port> read_flash 0 0x400000 backup.bin
```

## Over-the-air update

1. On the device, hold the GPIO35 button and also hold GPIO0 for 5 seconds. The screen shows `Update mode`.
2. Once it joins a saved network, the screen shows the network name, `w2b-xxxx.local` and the IP address. Upload from the computer:

```bash
~/.platformio/penv/bin/pio run -e ttgo-v2-wifi -t upload --upload-port <IP on screen or w2b-xxxx.local>
```

3. If no network is saved, or it cannot connect within 15 seconds, the device opens its own Wi-Fi `W2B-Update-XXXX`. Join it with the password on the screen and open `http://192.168.4.1` to upload firmware or save a network name and password. The ESP32 only joins 2.4GHz networks.
4. After receiving the firmware it shows `Done. Restart` and restarts. With no upload for 5 minutes, or when GPIO0 is pressed, it returns to normal mode.

- Keyboard input does not work in update mode.
- On battery only, it enters update mode only when the measured voltage is 3.7V or more.
- If the new firmware does not run properly, the device returns to the previous firmware at the next restart.

## Changing text and screens

Screen text, screen layout and the media key table are changed in `content/`, not in the code. They are turned into headers at build time.

| File | Contents |
|---|---|
| `content/strings.json` | Screen text, BLE name, manufacturer name |
| `content/screen.json` | Screen layout |
| `content/battery.json` | Battery level curve |
| `content/consumer_keys.json` | Keys sent as media keys, with their HID consumer usage codes |
| `content/icons/*.svg` | Icon sources. `sh tools/make_icons.sh` writes the JPGs to `data/` (macOS) |

## Device log

The device records state changes in SPIFFS (it does not record what you type). Read it without restarting the device:

```bash
~/.platformio/penv/bin/python tools/read_device_log.py <port>
```

The format is `boot_number ms_since_boot name value [text]`. Records such as keyboard detection (`KBD_ATTACH`), USB recovery (`USB_RETRY`) and BLE connection (`BLE_CONNECT`) help narrow down problems.

## Unit tests

These run on a PC without hardware.

```bash
for t in test/native/*_test.cpp; do clang++ -std=c++11 -Wall -Wextra "$t" -o /tmp/w2b_test && /tmp/w2b_test || echo "FAILED: $t"; done
```

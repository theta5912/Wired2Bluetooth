# Wired2Bluetooth

[한국어](README.md) | English | [日本語](README.ja.md)

A small adapter that turns a wired USB keyboard into a Bluetooth (BLE) keyboard. Attach it to the back of your keyboard, plug the keyboard in, and it connects to devices such as a Mac or iPad as a Bluetooth keyboard (tested with Mac and iPad).

- Use your wired USB keyboard as it is (including keyboards with a built-in hub)
- Switch between up to 3 Bluetooth devices with slots
- Runs wirelessly on an 18650 battery, charges over USB-C
- Screen shows the last key pressed, connection status and battery level
- Lock key LEDs (Caps Lock, etc.) follow the computer's state; volume and mute keys work
- Firmware updates over Wi-Fi

## Demo video

[![Wired2Bluetooth v2 demo video](docs/images/demo_v2.gif)](https://www.youtube.com/watch?v=9bIrRS2Vypw)

Plugging in a keyboard, connecting and typing. Click the image to watch the full video (about 5 minutes) on YouTube. It shows the parts, the assembled adapter and the adapter mounted on a keyboard.

## Two versions

| | v1 | v2 |
|---|---|---|
| Status | Finished, in daily use | Working; case and some behavior still being tested |
| Power off | Sleep with a button | Power switch also cuts the keyboard's power (charges while off) |
| Extra parts | None | Keyboard power cut circuit (AO3401 + 2N3904), switch, pull-up resistor |
| Case | v1 mold (Velcro on the back of the keyboard) | One-piece body with a 45° wedge, slide rail on the back of the keyboard |
| Firmware build environment | `ttgo-internal` | `ttgo-v2` |

## Wiring

| v1 | v2 |
|---|---|
| ![v1 wiring (parts drawing)](hardware/schematic/wiring_v1_drawn.png) | ![v2 wiring (parts drawing)](hardware/schematic/wiring_v2_drawn.png) |

Pin connections only:

| v1 | v2 |
|---|---|
| ![v1 wiring](hardware/schematic/wiring_v1.png) | ![v2 wiring](hardware/schematic/wiring_v2.png) |

## Documents

- [Parts list](docs/en/parts.md)
- [Assembly and wiring](docs/en/assembly.md)
- [Building and installing the firmware](docs/en/build.md)
- [How to use](docs/en/usage.md)
- [Printing and assembling the case](docs/en/case.md)

## Folders

| Folder | Contents |
|---|---|
| `src/` | Firmware (PlatformIO, Arduino-ESP32) |
| `content/` | Screen text, screen layout, icon sources, update web page |
| `data/` | Screen images (uploaded to the device's SPIFFS) |
| `lib/USB_Host_Shield_2.0/` | Modified USB host library (changes: `lib/PATCHES.md`) |
| `test/native/` | Unit tests that run on a PC |
| `tools/` | Build, icon and device log tools |
| `hardware/case/` | Case OpenSCAD sources and STL files |
| `hardware/schematic/` | Wiring data and drawings, power cut circuit layout |

## License

- Firmware and tools: [GPL-3.0-or-later](LICENSE)
- Case models, wiring diagrams, documents: [CC BY-SA 4.0](LICENSES/CC-BY-SA-4.0.txt)
- Third-party material included: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)

# Changes to the vendored libraries

[한국어](PATCHES.md) | English | [日本語](PATCHES.ja.md)

Checked by comparing with the originals. Trailing whitespace and line ending differences are ignored.

## USB_Host_Shield_2.0

Original: [felis/USB_Host_Shield_2.0](https://github.com/felis/USB_Host_Shield_2.0) 1.6.1. The pins below apply only when `TTGO_T_DISPLAY` is defined.

| File | Change |
|---|---|
| `UsbCore.h` | Uses `MAX3421e<P33, P17>` (SS 33, INT 17) |
| `usbhost.h` | Sets the SPI pins to SCK 25, MOSI 26, MISO 27, SS 33 and passes them to `USB_SPI.begin()` |
| `avrpins.h` | Adds pin definitions and `pinNum()` |
| `hidboot.h`, `hidboot.cpp` | Adds the `OnKeyReport(KBDINFO*)` virtual function and its call |
| `Usb.h` | One commented-out `TTGO_T_DISPLAY` line |
| `Usb.cpp`, `UsbCore.h` | Adds a transfer time limit (`USB_XFER_TIMEOUT`, 5 seconds) to three loops that could wait forever (2026-12-11): the toggle error retry in `InTransfer` and two transfer-complete waits in `OutTransfer`. `getXferTimeoutCount()` and `getXferTimeoutSite()` report how many times and where a transfer was cut off. When toggle errors repeat more than 3 times (`USB_TOGERR_SWITCH`), it alternates with expecting the toggle the device actually sent, which breaks the loop. Fixed after a core dump showed that, when swapping to an HHKB (built-in hub), the hub status check got stuck in a toggle error loop and the task watchdog restarted the device |

`OnKeyReport` can be removed: `HIDReportParser::Parse()` is a pure virtual function, so a parser subclass can override it instead. This is planned for a later step.

## ESP32-BLE-Keyboard (removed)

Original: [T-vK/ESP32-BLE-Keyboard](https://github.com/T-vK/ESP32-BLE-Keyboard) 0.3.0. Replaced by `src/drivers/ble_hid/` and removed on 2026-11-06. At first the used parts were carried over, but the original has no license, so it was rewritten for publication on 2026-12-10. The keyboard descriptor follows USB HID 1.11 Appendix B.1, media keys are sent as raw Consumer usage codes (16-bit array), and the service is built with NimBLE's `NimBLEHIDDevice`.

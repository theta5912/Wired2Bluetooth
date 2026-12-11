# Parts list

The purchase links are the products actually bought and used. Most other products with the same name will work too, but check the pinout and size on the part you receive.

## Common to v1 and v2

| Part | Qty | Notes |
|---|---|---|
| LILYGO TTGO T-Display (ESP32, 1.14" TFT) | 1 | Board with USB-C, CP2104 USB-serial and a JST battery connector for an 18650 |
| USB Host Shield Mini (MAX3421E) | 1 | 3.3V mini board. **Needs a mod that cuts the trace between VBUS and 3.3V** ([assembly](assembly.md)) |
| DC-DC boost module (input 0.9–5V, output 5V) | 1 | Makes the 5V for the keyboard |
| 18650 cell | 1 | A cell with a protection circuit is recommended |
| 18650 holder (PCB frame type) | 1 | About 76.8 × 20.8mm. Connected to the TTGO's battery connector |
| Perfboard | 1 | Cut to 70 × 29.8mm for v2 |
| Female pin headers (2.54mm) | As needed | So the TTGO and USB Host can be unplugged |
| Wire (around AWG 30) | A little | |

## Extra parts for v2

The keyboard power cut circuit and the power switch.

| Part | Qty | Product bought | Notes |
|---|---|---|---|
| P-channel MOSFET AO3401 (SOT-23) | 1 | [AO3401A SOT-23](https://www.aliexpress.com/item/4001278105988.html) | `SI2301` also works |
| SOT-23 to SIP3 adapter board | 1 | [SOT23-3 adapter board](https://www.aliexpress.com/item/1005006626188055.html) | **The pin order printed on the board may not match the AO3401 pin numbers.** Check G, S and D with a multimeter before soldering |
| NPN transistor 2N3904 (TO-92) | 1 | [TO-92 transistor kit](https://www.aliexpress.com/item/1005007205386825.html) | Choose 2N3904 |
| Resistor 100kΩ | 3 | | 2 for the cut circuit, 1 for the GPIO37 pull-up |
| Resistor 10kΩ | 1 | | |
| Toggle switch KCD11 | 1 | | Outer size about 14.8 × 10.0mm |
| XH 2.5 connector (4-pin) | 1 pair | | Connects the cut circuit to the board |
| M2 screws | 2 | | Trimmed to about 6.2mm overall (4.9mm shank) |
| Foam double-sided tape | A little | | Holds the battery holder (1.2mm thick) and the cut circuit, attaches the rail plate to the keyboard |

## Tools

- Soldering iron, solder, flux (the AO3401 has a 0.95mm pin pitch)
- Multimeter (required for short checks)
- 3D printer (for the case; tuned with PETG)

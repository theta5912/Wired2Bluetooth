# Assembly and wiring

## Wiring diagrams

- v1: [parts drawing](../../hardware/schematic/wiring_v1_drawn.png), [pin connections](../../hardware/schematic/wiring_v1.png)
- v2: [parts drawing](../../hardware/schematic/wiring_v2_drawn.png), [pin connections](../../hardware/schematic/wiring_v2.png)

The wiring is stored as data in `hardware/schematic/wiring_v1.json` and `wiring_v2.json`, and can be redrawn with `python3 hardware/schematic/render_wiring.py <json> <svg>`.

## Pin connections

| TTGO | Connects to | Purpose |
|---|---|---|
| 3V3 | USB Host 3V3 | USB chip power |
| GND | USB Host GND, boost module GND (v2: cut circuit GND, switch) | |
| IO33 | USB Host SS | SPI |
| IO25 | USB Host SCK | SPI |
| IO26 | USB Host MOSI | SPI |
| IO27 | USB Host MISO | SPI |
| IO17 | USB Host INT | Attach detection interrupt |
| IO32 | USB Host RST | USB chip reset |
| 5V | Boost module input (v2: cut circuit input) | USB 5V or battery voltage |
| IO21 (v2) | Cut circuit CTRL | HIGH turns the keyboard power on |
| IO37 (v2) | Switch, 100kΩ pull-up (3V3) | LOW when the switch is on (shorted to GND) |

The boost module output (5V) goes to the USB Host's VBUS (USB-A 5V).

## Must do

1. **VBUS mod on the USB Host Shield Mini.** On this board, the USB-A 5V (VBUS) is connected to 3.3V from the factory. Cut that trace with a knife and feed the boost module's 5V into the VBUS side. Feeding 5V without cutting it can destroy the 3.3V chips. After the mod, check with a multimeter that VBUS and 3.3V are not connected.
2. **Check the AO3401 pins (v2).** The chip pins are usually 1 G, 2 S, 3 D, but the numbers printed on the adapter board may differ. After soldering, find which leg is G, S and D with a multimeter, then wire it. If it is reversed, the keyboard power will not turn off, or not turn on.
3. **2N3904 orientation (v2).** Looking at the flat (printed) side with the legs pointing down, the pins are E, B, C from left to right.
4. **Check for shorts before the first power-up.** With the TTGO removed, measure the following with a multimeter. If anything is close to 0Ω, do not apply power. Plugging a shorted board into a USB hub can shut the hub down.
   - 5V ↔ GND, 3V3 ↔ GND: a few hundred Ω or more
   - 5V ↔ 3V3: open
   - Boost module input/output ↔ GND: a few hundred Ω or more
5. **First power-up on USB only, without the battery.** Check that the 3V3 pin reads 3.3V and that nothing gets hot, then connect the battery.

## Keyboard power cut circuit (v2)

Connections:

```text
TTGO 5V ──┬── AO3401 S        AO3401 D ── boost module input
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

- When IO21 is HIGH, the 2N3904 turns on, pulls AO3401 G down, and the keyboard power turns on.
- When the device is off or asleep, IO21 is released, the 100kΩ pulls B down, and the keyboard power turns off.
- Layout with the parts laid flat on a 9 × 7 hole perfboard (about 23 × 18mm): [v2_power_board_flat.png](../../hardware/schematic/v2_power_board_flat.png). The layout data is `v2_power_board_flat.json`; `render_perfboard.py` checks the connections before drawing it.
- The finished piece connects to the board with an XH 2.5 connector. The real one measured about 27 × 18.7 × 10.3mm.

## Power switch (v2)

- Wire one pole of the KCD11 between IO37 and GND. On closes it (LOW), off opens it (HIGH).
- IO37 has no internal pull-up, so always fit a 100kΩ between IO37 and 3V3. Without it the input floats and the device may turn itself off.
- If a switch wire comes loose, the device reads "off" as soon as it starts and goes to sleep.

## Board layout

- The TTGO and USB Host Mini plug into female pin headers on the perfboard, so they can be replaced if they fail.
- The boost module is attached under the perfboard.
- The battery connects to the TTGO's JST battery connector. The TTGO handles charging.

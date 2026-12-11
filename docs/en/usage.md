# How to use

## First connection

1. Plug a wired USB keyboard into the device's USB-A port and turn it on (on v2, turn on the switch).
2. Once the keyboard is detected, the device starts Bluetooth advertising. Without a keyboard, the screen shows `Plug in keyboard` and Bluetooth stays off.
3. In the Bluetooth settings of your computer or tablet, pick a name like `<keyboard name> #1` and connect. If the keyboard name cannot be read, it appears as `W2B Keyboard #1`.

## Buttons

The TTGO's two built-in buttons (GPIO0, GPIO35) are used.

| Action | Result |
|---|---|
| GPIO35 click | Next slot |
| GPIO35 double-click | Move two slots |
| GPIO35 hold 2 s or more, then release | Change screen mode (`Always on` / `Auto off`) |
| GPIO35 hold 8 s | Forget pairing (release when `Release: forget` appears). If connected, only that device; if not connected, all saved pairings |
| GPIO0 click | Sleep / wake |
| Hold GPIO35 and also GPIO0 for 5 s | Update mode ([build and install](build.md#over-the-air-update)) |

Holding GPIO0 while powering up puts the ESP32 into download mode, so do not press it during boot.

## Slots

Pair up to 3 Bluetooth devices to slots #1, #2 and #3, and switch between them with the button. Each slot uses a different device name and address, so the hosts see them as different keyboards.

## Swapping keyboards

- When you unplug the keyboard, USB is reset to its initial state, and the next keyboard is usually detected within 5–10 seconds.
- Keyboards with a built-in hub (e.g. HHKB) also work.
- If no keyboard is plugged in for 10 minutes after unplugging, the device turns Bluetooth off and restarts, waiting for a keyboard.

## Lock keys and media keys

- The Caps Lock, Num Lock and Scroll Lock LEDs follow the connected computer's state.
- The keyboard's volume up/down and mute keys are sent as media keys.
- If media keys misbehave after a firmware update, remove the device in the computer's Bluetooth settings and pair it again.

## Battery and sleep

- The screen shows the battery level, and `Charge` while charging.
- With USB power, the device does not go to sleep automatically.
- On battery only, after 30 minutes without input it goes to standby and wakes on a key press (with keyboards that support wake by key). After 8 hours of standby it goes into deep sleep.

## Power switch (v2)

- Turning the switch off shows `Power off`, cuts the keyboard's power and puts the device to sleep. Turning it on starts it from the beginning.
- The battery stays connected, so it charges over USB-C while off.
- If the keyboard's USB power stays on with the switch off, check the AO3401 pin orientation in [assembly](assembly.md).

## If something goes wrong

- Restart with the RST button on the side of the TTGO.
- Read the [device log](build.md#device-log) to see what happened.

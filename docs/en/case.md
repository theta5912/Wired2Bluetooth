# Printing and assembling the case

All models are generated from the OpenSCAD sources (`hardware/case/*.scad`). Dimensions are collected in `hardware/case/params.scad`. Prints were tuned with PETG, 0.2mm layers, 4 walls and no supports.

## v1 mold

File: `hardware/case/export/mold_v1.stl` (regenerate: `sh hardware/case/build_mold.sh`)

### Printing

- Print it in the orientation it loads in the slicer. The USB-C end plate sits on the bed.
- It is 108mm tall, so turn on a brim.
- Turn on elephant's foot compensation (about 0.1mm) so the gap next to the end plate does not close up.

### Assembly

1. Stick the frame-type battery holder to the floor at the end plate side with foam double-sided tape. Leave room for the boost module at the USB-A side.
2. With USB-C toward the end plate, hook one edge of the board onto the rail on the stand side.
3. Spread the outer wall slightly and slot in the other edge. Start at the USB-A side and work toward the end plate.
4. Put Velcro on the vertical face of the stand and attach it to the back of the keyboard.

To remove it, spread the outer wall and reverse the steps.

## v2 case (43.5mm version)

The v2 case is still being tested. It can be assembled and used as described below, but the RST press tab on the lid has not been fully checked on a real print.

| Part | File | Print orientation |
|---|---|---|
| Body (one piece with the 45° wedge) | `hardware/case/export/v2_case_a_43_5/v2_a_43_5_body.stl` | As saved |
| Board tray | `…/v2_a_43_5_tray.stl` | As saved |
| Lid | `…/v2_a_43_5_lid.stl` | Outer face on the bed (as saved) |
| Keyboard-side rail plate | `hardware/case/export/v2_case/v2_rail.stl` | Mounting face on the bed (as saved) |

Regenerate: `sh hardware/case/build_v2_case_a_43_5.sh`. The rail plate is made with `openscad -D 'part="rail"' -o v2_rail.stl hardware/case/v2_case.scad`.

The assembled outline is 84 × 43.5 × 49.9mm, and the maximum width including the wedge is 64.7mm.

### Assembly

1. On the lower level, stick the battery holder down with foam double-sided tape (1.2mm thick), and stick the power cut circuit upright on the divider face with double-sided tape.
2. Fit the power switch (KCD11) into the square hole in the body's end face.
3. Place the perfboard on the board tray and fix the corner hole at the USB-A side with an M2 screw.
4. Route the power cut circuit's XH plug up through the passage next to USB-A and plug it into the board.
5. Lower the tray into the body and line the two USB ports up with the windows in the end faces.
6. Hook the lid's catch at the USB-C side first, press it closed, then tighten the single M2 screw at the USB-A side.

### RST

Pressing the marked spot on the lid from above makes the hook inside push the RST button on the side of the TTGO. If it does not press well on your print, trim the hook a little with a knife.

### Mounting on the keyboard

1. Stick the rail plate **vertically** to the back of the keyboard with double-sided tape. If the lower end of the plate rests on the desk, the height sets itself.
2. Lower the device onto the rail from above. At the bottom the latch catches, so the device does not come off when you lift the keyboard.
3. To remove it, pull the device up firmly.

- The rail runs at a right angle to the USB plugging direction, so plugging and unplugging cables does not push the device off.
- If the slide is too tight or too loose, change `v2b_rail_shrink` in `params.scad` (how much the rail cross-section is shrunk on each face) and reprint only the rail plate.

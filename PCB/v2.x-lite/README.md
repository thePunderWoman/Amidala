# Amidala V2 Lite PCB

V2 Lite is a smaller, cheaper build of [V2](../v2.x/). It uses the same schematic and layout, minus
the parts most builds don't use. It keeps:
- the ESP32-S3-WROOM-1-N16R8 module, with USB-C, RESET and BOOT;
- 5 V in from a DroidPowerSense board, on a WAGO terminal;
- the socketed XBee;
- the microSD card;
- four servo/PWM outputs and the dome Hall sensor input;
- three serial ports;
- classic CAN.

It drops these V2 features: native audio (the I2S DAC and line-out jack), I2C, the GP1–GP3 header
with PPM in, and the external SPI header. The board is 87 × 80 mm, 13 mm narrower than V2. Everything
right of the power section keeps V2's placement and routing. USB-C now leaves the left edge, and the
WAGO terminal faces down.

## Contents

| Path | What it is |
|---|---|
| [stackup/](stackup/) | Electrical design in Stackup KDL (`board.kdl`, `parts.kdl`). This is the source of truth; there are no KiCad schematics. The design is `amidala_v2_lite` |
| `AmidalaV2Lite.kicad_pcb` | Layout, synced from the Stackup design |
| `AmidalaV2Lite.kicad_dru` | Custom DRC rule: relaxes hole clearance between the USB-C connector's own locating pegs, which are set by GCT's land pattern |
| `libraries/AmidalaV2.pretty/` | Project footprints, registered in [fp-lib-table](fp-lib-table) |
| `stackup.3dshapes/` | 3D models that the Stackup sync copies in |

Datasheets are shared with V2, in [../v2.x/datasheets/](../v2.x/datasheets/).

## Firmware

The firmware is the same as V2's. These ESP32-S3 pins are unconnected on Lite:
- IO3, IO4, IO5, IO6, IO8 and IO9: V2's SPI header chip select, GP1–GP3/PPM and I2C;
- IO16, IO17, IO18 and IO45: the I2S DAC and its mute line.

IO45 is a strapping pin. It rests low on its internal pull-down, which selects 3.3 V VDD_SPI, as the
module needs. Features that use those pins have nothing connected on Lite.

## Ordering

The board is fabricated and assembled the same way as V2:
- 4 layers: F.Cu, an In1 GND plane, an In2 +3V3 plane, and B.Cu;
- 1.6 mm thick;
- 1 oz outer and **0.5 oz inner** copper;
- tented vias;
- blue mask, white silkscreen;
- ENIG finish;
- top-side assembly, with fiducials FID1–FID3.

See the [V2 README](../v2.x/README.md#ordering) for the full order settings and the commands that
regenerate the production files. Replace `v2.x` with `v2.x-lite` and `AmidalaV2` with
`AmidalaV2Lite` in every path. Lite's production files are not generated yet.

**Hand-fit parts.** All through-hole parts are left off the assembly order, and builders fit the
ones they want:
- the JST-XH connectors and the 2.54 mm headers;
- the WAGO power terminal;
- the XBee sockets and the XBee itself;
- the CAN termination jumper shunt.

## Design notes

- **Servo power.** This works the same as on V2. The servo and Hall V pins are fed from the WAGO
  +5 V through a reverse-polarity P-FET. The feed is a 1.5 mm trace on In2 followed by a B.Cu pour.
  Budget **1 A total** across the servo V pins; real servos need their own supply.
- **Antenna.** The module's antenna sits off the top edge, as on V2. The power and USB cables leave
  through the left and bottom edges, away from the antenna.
- **Ground stitching.** This is the same as V2. The F.Cu and B.Cu ground pours are stitched to the
  In1 GND plane on a grid, with a gap under the back-side QR code.

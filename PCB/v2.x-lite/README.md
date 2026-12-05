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
with PPM in, and the external SPI header. The board is 87 × 80 mm, 13 mm narrower than V2. Most of
V2's placement and routing is kept. USB-C now leaves the left edge, and the WAGO terminal faces down.

![Amidala V2 Lite, top](images/AmidalaV2Lite-top.png)
![Amidala V2 Lite, bottom](images/AmidalaV2Lite-bottom.png)

## Contents

| Path | What it is |
|---|---|
| [stackup/](stackup/) | Electrical design in Stackup KDL (`board.kdl`, `parts.kdl`). This is the source of truth; there are no KiCad schematics. The design is `amidala_v2_lite` |
| `AmidalaV2Lite.kicad_pcb` | Layout, synced from the Stackup design |
| `AmidalaV2Lite.kicad_dru` | Custom DRC rule: relaxes hole clearance between the USB-C connector's own locating pegs, which are set by GCT's land pattern |
| `libraries/AmidalaV2.pretty/` | Project footprints, registered in [fp-lib-table](fp-lib-table) |
| `stackup.3dshapes/` | 3D models that the Stackup sync copies in |
| [production/](production/) | Fab and assembly files (see below) |
| `images/` | Board renders |

Datasheets are shared with V2, in [../v2.x/datasheets/](../v2.x/datasheets/).

## Firmware

The firmware is the same as V2's: the `esp32s3-v2` build. See [V2's firmware notes](../v2.x/README.md#firmware), including
what's left to do once boards arrive. These ESP32-S3 pins are unconnected on Lite:
- IO3, IO4, IO5, IO6, IO8 and IO9: V2's SPI header chip select, GP1–GP3/PPM and I2C;
- IO16, IO17, IO18 and IO45: the I2S DAC and its mute line.

IO45 is a strapping pin. It rests low on its internal pull-down, which selects 3.3 V VDD_SPI, as the
module needs. Features that use those pins have nothing connected on Lite.

## Ordering

The board is fabricated and assembled at PCBWay, with the same settings as V2.

| Setting | Value |
|---|---|
| Size | 87 × 80 mm |
| Layers | 4: F.Cu / In1 GND plane / In2 +3V3 plane / B.Cu |
| Thickness | 1.6 mm |
| Copper | 1 oz outer, **0.5 oz inner** (the board stackup uses 15.2 µm) |
| Minimum track, space and drill | 0.2 mm, 0.2 mm, 0.2 mm (only the module's thermal-pad holes are 0.2 mm; vias are 0.6/0.3 and 0.8/0.4 mm) |
| Vias | Tented both sides |
| Mask and silkscreen | Blue mask, white silkscreen |
| Finish | ENIG |
| Assembly | Top side only. Three fiducials (FID1–3) |

Production files are in [production/](production/):

| File | Use |
|---|---|
| `gerbers/AmidalaV2Lite-gerbers.zip` | Upload to PCBWay. It holds the Gerbers (Protel extensions; the inner layers are `GND.g1` and `PWR.g2`), the PTH and NPTH Excellon drill files, the Gerber job file, and the IPC-D-356 netlist (`AmidalaV2Lite.d356`) for the fab's electrical test |
| `gerbers/*` | The same files unzipped, plus drill maps |
| `bom/AmidalaV2Lite-bom-assembly.csv` | BOM for the assembler: only the 72 parts PCBWay fits |
| `bom/AmidalaV2Lite-bom.csv` | Full purchasing BOM from `stackup bom --locked`. It also lists the hand-fit parts (`Hand`/`DNP` = Yes) |
| `placement/AmidalaV2Lite-pos.csv` | Pick-and-place file (mm, top side, DNP excluded). Its designators match the assembly BOM |
| `misc/` | Local only (ignored by git): the STEP model and the DRC report, both made by the commands below |

Before ordering, recheck stock for every line in the assembly BOM. When placing the order, review
PCBWay's placement preview for diode, IC and LED orientation. Order D2 by its full MPN
(Diodes SMAJ6.0A-13-F, or the Vishay SMAJ6.0A-E3/61 second source in `parts.kdl`): a dozen makers
sell parts named plain "SMAJ6.0A".

**Hand-fit parts.** All through-hole parts are left off the assembly order, and builders fit the
ones they want:
- the JST-XH connectors and the 2.54 mm headers;
- the WAGO power terminal;
- the XBee sockets and the XBee itself;
- the CAN termination jumper shunt.

### Regenerating production files

Run these after any layout change, from the repo root, with KiCad 10's `kicad-cli`:

```sh
K=kicad-cli; B=PCB/v2.x-lite/AmidalaV2Lite.kicad_pcb; O=PCB/v2.x-lite/production
$K pcb export gerbers -l F.Cu,In1.Cu,In2.Cu,B.Cu,F.Paste,B.Paste,F.SilkS,B.SilkS,F.Mask,B.Mask,Edge.Cuts \
   --subtract-soldermask --check-zones -o $O/gerbers/ $B
$K pcb export drill --format excellon --excellon-units mm --excellon-separate-th \
   --generate-map --map-format gerberx2 -o $O/gerbers/ $B
$K pcb export pos --format csv --units mm --side both --exclude-dnp -o $O/placement/AmidalaV2Lite-pos.csv $B
$K pcb export ipcd356 -o $O/gerbers/AmidalaV2Lite.d356 $B
$K pcb export step --force -o $O/misc/AmidalaV2Lite.step $B
$K pcb drc --refill-zones --severity-all --format report -o $O/misc/AmidalaV2Lite-drc.rpt $B
stackup bom PCB/v2.x-lite/stackup/board.kdl --locked > $O/bom/AmidalaV2Lite-bom.csv
```

Then:
1. Rebuild `AmidalaV2Lite-bom-assembly.csv` from `AmidalaV2Lite-bom.csv`, keeping only the rows
   whose `DNP` is not `Yes`.
2. Rezip the Gerber, drill, job and `.d356` files.
3. Confirm that the placement file's designators match the assembly BOM's.

## Hand soldering

[`../solder-jigs/`](../solder-jigs/) has a 3D-printable solder jig for this board
(`amidala-v2-lite-solder-jig.stl`). Drop the hand-fit through-hole parts into it pins up, lay the board on top
upside down, and every part is held square and flush while you solder.

## Mounting

The board has four M3 holes, 4 mm in from each corner. [`../standoffs/`](../standoffs/) has a
3D-printable standoff for it (`amidala-v2-lite-standoff.stl`), which holds the board 6 mm above a base
you can tape or screw down.

## Design notes

- **Servo power.** This works the same as on V2. The servo and Hall V pins are fed from the WAGO
  +5 V through a reverse-polarity P-FET. The feed is a 1.5 mm trace on In2 followed by a B.Cu pour.
  Budget **1 A total** across the servo V pins; real servos need their own supply.
- **Antenna.** The module's antenna sits off the top edge, as on V2. The power and USB cables leave
  through the left and bottom edges, away from the antenna.
- **Ground stitching.** This is the same as V2. The F.Cu and B.Cu ground pours are stitched to the
  In1 GND plane on a grid, with a gap under the back-side QR code. Every SMD ground and +3V3 pad has
  a plane via within 3 mm.

# Amidala V2 PCB

V2 replaces the V1 shield and DevKit with a single board. It has:
- an ESP32-S3-WROOM-1-N16R8 module on the board;
- 5 V in from a DroidPowerSense board;
- classic CAN;
- a socketed XBee;
- a microSD card;
- native audio;
- JST-XH connectors throughout.

![Amidala V2, top](images/AmidalaV2-top.png)
![Amidala V2, bottom](images/AmidalaV2-bottom.png)

The previous board is [V1](../v1.x/).

## Contents

| Path | What it is |
|---|---|
| [stackup/](stackup/) | Electrical design in Stackup KDL (`board.kdl`, `parts.kdl`). This is the source of truth; there are no KiCad schematics |
| `AmidalaV2.kicad_pcb` | Layout, synced from the Stackup design |
| `AmidalaV2.kicad_dru` | Custom DRC rule: relaxes hole clearance between the USB-C connector's own locating pegs, which are set by GCT's land pattern |
| `libraries/AmidalaV2.pretty/` | Project footprints, registered in [fp-lib-table](fp-lib-table) |
| `stackup.3dshapes/` | 3D models that the Stackup sync copies in |
| [datasheets/](datasheets/) | Manufacturer datasheets for every part |
| [production/](production/) | Fab and assembly files (see below) |
| `images/` | Board renders |

## Firmware

Build with the `esp32s3-v2` environment (`pio run -e esp32s3-v2`); the same build runs V2 Lite. The
pin map is in `include/pin_config.h`, and the reassignable headers are in
`include/pin_assignment.h`:
- Servo 1–4: servo, digital out or PPM. There is no analog role, because of the 10 kΩ pull-down.
- GP 1–3: any role.
- Hall: Hall sensor or digital out, because of the RC filter.

The STATUS LED stays lit during boot and then double-blinks every 2 s.

The first pass was written before any board was made, and it is untested on hardware. Once boards
arrive, these are still to do:
- **Bring-up.** Check that every header does what the pin map says:
  - servo PWM on Servo 1–4;
  - the Hall input;
  - GP digital, analog and PPM in;
  - all three serial ports (SERIAL 3 is the WCB / main serial out);
  - the XBee on SPI (CS GPIO21, ATTN GPIO47);
  - the microSD;
  - I2C;
  - the STATUS LED.
- **Strapping pins.** Confirm the board boots reliably. GPIO46 (the LED) and GPIO45 (the DAC mute)
  must stay low at reset.
- **CAN** (TCAN334 on GPIO48 TX / GPIO38 RX) has pins defined but no driver yet.
- **Native audio** (PCM5102A I2S on GPIO16/17/18, mute on GPIO45) has pins defined but no driver yet.
- **Release builds.** Add `esp32s3-v2` to `build-firmware-matrix.yml`, so each release ships
  `amidala-v2-*.bin`.
- **Firmware Installer.** Add a board choice: V1 → `n16r8`, V2 / V2 Lite → `v2`.
- **Config carried over from V1.** A V1 `config.txt` on a V2 board keeps its `pin<N>role=` lines
  for GPIOs that V2 also uses (1, 2, 4, 5, 6), but those GPIOs are different headers on V2.
  Decide whether to reset them, or warn, when a V1 config is detected.

## Ordering

The board is fabricated and assembled at PCBWay.

| Setting | Value |
|---|---|
| Size | 99.8 × 80 mm (99.9 × 80.1 mm Gerber outer — stays under PCBWay's 100 mm tier) |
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
| `gerbers/AmidalaV2-gerbers.zip` | Upload to PCBWay. It holds the Gerbers (Protel extensions; the inner layers are `GND.g1` and `PWR.g2`), the PTH and NPTH Excellon drill files, the Gerber job file, and the IPC-D-356 netlist (`AmidalaV2.d356`) for the fab's electrical test |
| `gerbers/*` | The same files unzipped, plus drill maps |
| `bom/AmidalaV2-bom-assembly.csv` | BOM for the assembler: only the 107 parts PCBWay fits |
| `bom/AmidalaV2-bom.csv` | Full purchasing BOM from `stackup bom --locked`. It also lists the hand-fit parts (`Hand`/`DNP` = Yes) |
| `placement/AmidalaV2-pos.csv` | Pick-and-place file (mm, top side, DNP excluded). Its designators match the assembly BOM |
| `misc/` | Local only (ignored by git): the STEP model and the DRC report, both made by the commands below |

Before ordering, recheck stock for every line in the assembly BOM. When placing the order, review
PCBWay's placement preview for diode, IC and LED orientation.

**Hand-fit parts.** All through-hole parts are left off the assembly order, and builders fit the
ones they want:
- the JST-XH connectors, the 2.54 mm headers and the GP 3×3 header;
- the WAGO power terminal;
- the XBee sockets and the XBee itself;
- the SPI socket and the jumper shunts.

### Regenerating production files

Run these after any layout change, from the repo root, with KiCad 10's `kicad-cli`:

```sh
K=kicad-cli; B=PCB/v2.x/AmidalaV2.kicad_pcb; O=PCB/v2.x/production
$K pcb export gerbers -l F.Cu,In1.Cu,In2.Cu,B.Cu,F.Paste,B.Paste,F.SilkS,B.SilkS,F.Mask,B.Mask,Edge.Cuts \
   --subtract-soldermask --check-zones -o $O/gerbers/ $B
$K pcb export drill --format excellon --excellon-units mm --excellon-separate-th \
   --generate-map --map-format gerberx2 -o $O/gerbers/ $B
$K pcb export pos --format csv --units mm --side both --exclude-dnp -o $O/placement/AmidalaV2-pos.csv $B
$K pcb export ipcd356 -o $O/gerbers/AmidalaV2.d356 $B
$K pcb export step --force -o $O/misc/AmidalaV2.step $B
$K pcb drc --refill-zones --severity-all --format report -o $O/misc/AmidalaV2-drc.rpt $B
stackup bom PCB/v2.x/stackup/board.kdl --locked > $O/bom/AmidalaV2-bom.csv
```

Then:
1. Rebuild `AmidalaV2-bom-assembly.csv` from `AmidalaV2-bom.csv`, keeping only the rows whose
   `DNP` is not `Yes`.
2. Rezip the Gerber, drill, job and `.d356` files.
3. Confirm that the placement file's designators match the assembly BOM's.

## Hand soldering

[`../solder-jigs/`](../solder-jigs/) has a 3D-printable solder jig for this board
(`amidala-v2-solder-jig.stl`). Drop the hand-fit through-hole parts into it pins up, lay the board on top
upside down, and every part is held square and flush while you solder.

## Mounting

The board has four M3 holes, 4 mm in from each corner. [`../standoffs/`](../standoffs/) has a
3D-printable standoff for it (`amidala-v2-standoff.stl`), which holds the board 6 mm above a base
you can tape or screw down.

## Design notes

- **Servo power.** The servo and Hall V pins are fed from the WAGO +5 V through a reverse-polarity
  P-FET. The feed is a 1.5 mm trace on the 0.5 oz In2 layer, followed by a B.Cu pour across the
  servo grid. Budget **1 A total** across the servo V pins. These headers are meant for PWM to
  motor controllers and for small accessories. Real servos need their own supply.
- **Antenna.** The module's antenna sits off the top edge of the board; its 6 mm antenna area ends
  exactly at the edge (ESP32-S3-WROOM-1 datasheet, Figure 11-1). A row of GND stitching vias runs
  along that edge.
- **Ground stitching.** The F.Cu and B.Cu ground pours are stitched to the In1 GND plane on a
  grid. Every SMD ground and +3V3 pad has a plane via nearby.

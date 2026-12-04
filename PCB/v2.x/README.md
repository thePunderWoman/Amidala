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

## Ordering

The board is fabricated and assembled at PCBWay.

| Setting | Value |
|---|---|
| Size | 100 × 80 mm |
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

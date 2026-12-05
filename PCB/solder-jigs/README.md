# Solder jigs

These are 3D-printable jigs for hand-soldering the through-hole parts on [V2](../v2.x/) and
[V2 Lite](../v2.x-lite/). Every hand-fit part drops into its own pocket, pins up. The pocket floors
sit at each part's height above the board, so every part stops at the same plane: the board's top
surface. Lay the assembled board on top, upside down, with the jig's four pins through its M3
holes. Every pin then goes through its hole, every part sits flat against the board, and nothing
moves while you solder.

| Board | Files | Size |
|---|---|---|
| [V2](../v2.x/) | [`amidala-v2-solder-jig.stl`](amidala-v2-solder-jig.stl), [`.step`](amidala-v2-solder-jig.step) | 107 x 92 x 14.75 mm, plus 3 mm pins |
| [V2 Lite](../v2.x-lite/) | [`amidala-v2-lite-solder-jig.stl`](amidala-v2-lite-solder-jig.stl), [`.step`](amidala-v2-lite-solder-jig.step) | 93 x 93 x 14.75 mm, plus 3 mm pins |

[`solder-jigs.f3d`](solder-jigs.f3d) is the Fusion source for both (one body each). Every pocket depth
is a user parameter (Modify > Change Parameters), so the jig can be tuned to the parts you have.

## Using it

1. Put each hand-fit part into its pocket, pins up:
   - the JST-XH connectors;
   - the 2.54 mm pin headers (mating pins down, into the holes);
   - on V2 only, the 3x3 GP header and the 1x6 SPI socket;
   - the XBee sockets;
   - the WAGO terminal.
2. Lay the board on top, component side down, onto the four locating pins. The assembled SMD parts
   sit in shallow reliefs, so the board lies flat on the jig.
3. Solder the pins from the back. Lift the board off: the parts come with it.

Fit the jumper shunts and the XBee after soldering; they have no pockets.

## Pocket depths

Each depth is the part's height above the board, from its manufacturer's data. KiCad's 3D models
are only used for the outlines.

| Parameter | Value | Part | Source |
|---|---|---|---|
| `d_xh` | 7.0 mm | JST B3B-XH-A, B4B-XH-A | JST XH drawing |
| `d_hdr` | 2.5 mm | XFCN PZ254V-11 headers; Samtec TSW-103-07-G-T (3x3 GP) | XFCN: 2.5 mm insulator (LCSC listing). Samtec: 2.54 mm ([TSW datasheet](../v2.x/datasheets/Samtec-TSW.pdf)) |
| `d_sock200` | 4.4 mm | Sullins NPPN101BFCN-RC (XBee sockets) | 4.40 mm insulator height (DigiKey listing). KiCad's generic model is 5.6 mm and doesn't match |
| `d_sock254` | 8.5 mm | BOOMELE 2.54-1*6P female header (V2 SPI socket) | Typical value; not checked against a drawing |
| `d_wago` | 12.75 mm | WAGO 2601-1102 | "Height from the surface", WAGO datasheet |

The pin headers rest on their plastic insulator. Their 6 mm mating pins go into 1.3 mm holes
(`pin_hole_d`), 9.5 mm deep (`d_hdr_pins`), so the plastic can't be pushed along the pins.

If a different maker's part is taller or shorter, change its parameter and re-export.

## Fit and clearances

- **Through-hole pockets** are each part's outline plus 0.25 mm per side. This is baked into the
  sketches: change it by regenerating the sketches.
- **SMD reliefs** are each assembled part's outline plus 0.5 mm per side. Each relief is 0.5 mm
  (`relief_extra`) deeper than its part, so no SMD part touches the jig.
- **Overhanging parts.** The reliefs and pockets also cover the parts that overhang the board
  edge: the ESP32 module's antenna (6 mm, top edge) and the WAGO (1 mm).
- **Locating pins:** 3.0 mm in the 3.2 mm mounting holes, 3 mm tall with a 0.6 mm lead-in chamfer.
- **Checked in Fusion.** Each board's KiCad STEP model was placed upside down on its jig and run
  through an interference check:
  - every part rests on its pocket floor;
  - nothing else touches the jig;
  - the only exception is KiCad's too-tall XBee socket model.

## Printing

Print flat on the bottom, pockets and pins up, with no supports. The STLs keep their position from
the Fusion layout, so center them in the slicer. Infill can be low (15 % is plenty): only the pocket
floors carry load. The first print is worth a test fit with one part of each kind. If pockets
are tight in your material, print with a little horizontal expansion compensation.

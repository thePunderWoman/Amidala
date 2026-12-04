# Standoffs

These are 3D-printable mounts for the [V2](../v2.x/) and [V2 Lite](../v2.x-lite/) boards. Each one is a
4 mm base with four 6 mm posts at the board's M3 holes, 10 mm tall in total. The board sits 6 mm
above the base, so no solder joint can touch what it is mounted on. Stick the base down with 1"
hook-and-loop tape, or screw it down through its two slots.

| Board | Files | Base |
|---|---|---|
| [V2](../v2.x/) | [`amidala-v2-standoff.stl`](amidala-v2-standoff.stl), [`.step`](amidala-v2-standoff.step) | 100 x 80 mm |
| [V2 Lite](../v2.x-lite/) | [`amidala-v2-lite-standoff.stl`](amidala-v2-lite-standoff.stl), [`.step`](amidala-v2-lite-standoff.step) | 87 x 80 mm |

[`standoffs.f3d`](standoffs.f3d) is the Fusion source for both (one body each). Every dimension is a
user parameter (Modify > Change Parameters), and both bodies follow it. The design follows the
PunderWorks power board standoffs.

## Hardware

| Qty per board | Item | Notes |
|---|---|---|
| 4 | M3 x 8 or M3 x 10 self-tapping screw, pan head | Board to posts. 2.5 mm pilot holes, 9 mm deep |
| 2 | M3 or #4 pan head screw | Optional: base to the droid through the 3.5 x 10 mm slots. Screw the base down before fitting the board |
| — | 1" (25 mm) hook-and-loop tape | Optional, instead of screws |

## Design notes

- **Clearance.** The posts are 6 mm tall. The longest leads under the boards are the WAGO
  terminal's solder pins (3.6 mm, WAGO 2601 datasheet) and the JST-XH connectors' (3.4 mm, a
  reference dimension in JST's drawing). Trim the XBee sockets' and pin headers' leads if they are
  any longer.
- **Posts** are 7 mm in diameter, with a 1.5 mm fillet at the base. Each post covers the board's
  6.4 mm mounting-hole pad and reaches 0.3 mm past it onto the solder mask; the nearest via is
  4 mm from the hole centre, clear of the post.
- **Slots** run left to right, 48 mm down from the board's top (antenna) edge:
  - V2: centred 18.5 mm and 72 mm from the left edge;
  - V2 Lite: 9 mm and 59 mm.

  Anywhere along the slot, a pan head's edge (5.6 mm head) stays at least 7 mm from the centre of
  the nearest through-hole lead, so a head (about 2.4 mm tall) never sits under a lead.

## Printing

Print each one flat on its base, posts up. The STLs keep their position from the Fusion layout, so
center them in the slicer. If the self-tapping screws are too tight or too loose in your material,
change `pilot_d` (2.5 mm) and re-export.

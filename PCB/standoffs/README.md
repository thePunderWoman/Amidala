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
- **Slots** run front to back, centred on the board's middle line (40 mm from the top and bottom
  edges) and mirrored about its centre line:
  - V2: 30 mm and 70 mm from the left edge;
  - V2 Lite: 33 mm and 54 mm.

  The base is symmetric, so it works either way round. Anywhere along a slot, a pan head (5.6 mm)
  stays clear of every through-hole lead. The closest is V2's right-hand slot: the head's edge
  comes within 2.6 mm of the centre of the nearest SERVO 3 connector lead, never under it.
  On Lite, the closest is 4.5 mm.

## Printing

Print each one flat on its base, posts up. The STLs keep their position from the Fusion layout, so
center them in the slicer. If the self-tapping screws are too tight or too loose in your material,
change `pilot_d` (2.5 mm) and re-export.

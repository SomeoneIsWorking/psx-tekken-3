---
id: 37
title: Tekken Ball's floor ends inside the 16:9 margins
symptom: at 16:9 in Tekken Ball a black wedge shows in a margin between the backdrop's bottom and the far edge of the sand floor on some camera angles
state_items: S007
tags: tekken3,widescreen,tekken-ball
status: open
created: 2026-12-16
updated: 2026-12-16
---

## Observed

`warp 2/4/7`, 16:9, `ires=0`, `fps60=1`, sink 3840x2160, hidden, unpaced (`scratch/t3work/ball5/horizon.jpg`,
`bottom.jpg`): standing at the serve, the sand floor's far edge runs diagonally into the left margin about 37 native
pixels from the canvas edge; below the backdrop's bottom row and past that edge nothing is drawn, a black wedge.
Walking right it is gone.

## Known

The floor is 3D (it filled the margins as soon as the buffer was marked as world). RAM in this fight holds a 10x10
ground grid of tile size `0x708` (`0x8009E824`, `0x8009E828`, `0x8009E780`), the shape `GroundGrid`
(`FUN_80048FF8`) draws around the view; whether this floor is that grid, and so whether the wedge is the grid's
extent, is not measured.

## Found (2026-12-16)

The floor is `GroundGrid` (`FUN_80048FF8`). The stage setup `FUN_8004808C` stores `FUN_80048E58` in the floor
pointer `0x8009E728` (read at run time in the Tekken Ball fight: `0x80048E58`, tile `0x708`, 10x10 cells, 121
vertices), and `FUN_80048240` calls it every frame. The grid is a 10x10-tile square around the fighters' midpoint,
and its tiles repeat every grid width. At 16:9 the canvas sees past the square's sides, and the wedge is the empty
space past them.

The fix that was tried: the same grid one grid width to each side across the view (along x when the camera looks
along z, else along z). It is projected inside a `GuestRedraw`, and only cells that reach a margin column are kept.
Each kept cell goes in as a host packet before its tile's ordering-table entry (`base + 0xFF4 - order*4`).

`StageDraw` (`0x8006D7CC`) runs after the floor (`FUN_8002AE58`). Its `hostPackets.discard(root)` would wipe the
cells, so the discard moved to the main table clear (`FiniteFrame`'s `ClearMainOt` call). The guest also calls
`ClearMainOt` from `FUN_800B068C`, which that hook does not see. In the hidden 16:9 runs (`warp 2/4/7`) the sand
then filled both margins at the serve, with no wedge.

The fix is not landed. An unpaced 16:9 attract run (no warp) stops at field 10978, the same field in every run:
`the walk from 0x800A8584 at field 10978 never entered node 0x800A857C` (entry +0xFF4, order 0). In that field
the camera cuts and three side cells go in instead of one. A check at insert time found the entry on the chain
from the root, and the walk runs 2 ms later in the same field. So guest code between the floor draw and that walk
relinks the table around the entry, or a guest `DrawOTag` walks a chain that does not pass it. A temporary
wrapper on `DrawOTag` (`0x8007C998`) that dumps the chain at that field was built but not run to the end.

The tried change, with its temporary diagnostics (lines marked `DIAG`), is kept untracked as
`scratch/t3-0037/ground-grid-sides.patch`. It also covers `FiniteFrame::kDescriptorOtBase`/`kDescriptorTableRoot`
and the shared sine/cosine in `guest_arith.h`.

## Next

Dump the chain at field 10978's walk. Find the guest write that takes entry +0xFF4 off it, then place the side
cells where retail's own order-0 cells are drawn. Move the table discard into a `ClearMainOt` override, so that
every caller (including `FUN_800B068C`) drops its table's host packets.

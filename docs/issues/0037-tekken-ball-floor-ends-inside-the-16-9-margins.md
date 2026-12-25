---
id: 37
title: Tekken Ball's floor ends inside the 16:9 margins
symptom: at 16:9 in Tekken Ball a black wedge shows in a margin between the backdrop's bottom and the far edge of the sand floor on some camera angles
state_items: S007
tags: tekken3,widescreen,tekken-ball
status: resolved
created: 2026-12-16
updated: 2026-12-25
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

## Resolved (2026-12-25)

The entry the earlier attempt lost: `FUN_80029A28` links the finished table past its empty entries, to save the console's
DMA time, so a side cell named an entry that was no longer on the chain. `MainTable` keeps that function's reordering and
leaves the empty entries in, and a table's host packets are dropped where the guest clears it (`FUN_800817F8`). With that
the grid's copies at its sides go in, and the sand reaches both edges of the picture at the serve and during play.

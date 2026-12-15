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

## Next

Confirm the floor's owner in this mode (a hit count on `FUN_80048FF8` during the fight), then whether its extent is
the grid's ten tiles; widening it means projecting more grid vertices than retail's 11x11.

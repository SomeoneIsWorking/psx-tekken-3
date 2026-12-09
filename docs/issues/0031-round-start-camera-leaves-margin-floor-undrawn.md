---
id: 31
title: At 16:9 the ground grid drops every quad wholly inside a margin, leaving a floor wedge in each bottom corner
status: resolved
symptom: at the start of a fight (attract demo Eddy vs Paul, field 6,700) a triangle at the bottom of each margin shows stale canvas (white since issue 0030, black before)
state_items: S007
tags: tekken3,widescreen,stage-tiles,margins
created: 2026-11-17
updated: 2026-12-09
---

## Observed

`scratch/t3pass/cmp6700.png` (top: before issue 0030, bottom: after): the same two wedges, under the floor's near
edge at the canvas sides. Later cameras in the same fight (7,200, 7,600) fill the margins.

## Not established

Tekken draws no clear behind the stage; at 4:3 the stage covers the buffer. The missing floor is near the camera at
the widest angles, where `StageTileWedge::selectTiles` (`FUN_8006D95C`'s 6x6 selection) or the tile grid itself
stops. Next: at that frame, list the tiles `FUN_8006D95C` selects and the floor quads `FUN_8006CC28` rejects for
the canvas, and find which owner drops the corner.

## Transcripts (2026-12-05)

Filed by the 2026-11-17 Tekken 3 pass, which listed it as still open; no later fix report or user remark appears in the transcripts. It stays open.

## Cause (2026-12-09)

Attract Eddy vs Paul at fields 6,690-6,720 at 16:9 (`ires=0`, sink 3840x2160) showed the white wedge in both bottom
corners; a `warp` fight on the same stage and three other stages at round start fill the corners, so the hole belongs
to this camera. Ruled out one change per run: the tile wedge widened to four times its tangent, the near-ring drop
disabled, and the camera row forced selected all left the wedge unchanged. The uncovered region was found by walking
the ordering table at that field (`0x800A7584`): no packet covers it, the stage clipper rejected nothing there, and the
quads at its edge are 12-word POLY_GT4 packets that `StageClip` never emits. Their producer is the ground grid
`FUN_80048FF8` (`GroundGridSubmit`, decomp symbol map): it keeps a cell only when a corner has `0 <= SX < 368` as an
unsigned halfword, so a quad wholly in a margin is dropped (a thirteenth horizontal cull beside the twelve of issue
0008).

## Fix

`game/widescreen/ground_grid.cpp:GroundGrid` is a readable port of `FUN_80048FF8` (its two projection calls and the
square root stay guest calls) that tests the canvas columns instead. 4:3 runs the retail body. Checked by routing the
port at 4:3 too: the presented picture is byte-identical to the retail body's (two runs of one tick, 2026-12-09), the
ordering-table packet chains and every packet word match; the only RAM differences were ordering-table skip links.
The port and the stage clipper copy each projected vertex with its unrounded place (`copyProjectedVertex`), without
which the framework's perspective-correct vertex shadow is lost and the floor shades differently.

## Shown

Attract round start at fields 6,690, 6,700 and 6,720, 16:9: no wedge, two runs byte-identical
(`scratch/ws/crops/attract_fixed_6690_6700_6720.png`; before: `attract_6690_6700_6720.png`).

## Guest state (2026-12-09)

The widening used to hand the guest a 512-wide view (`SetViewDimensions`), which changed `0x800ADEF4`, `0x800ADFA0`
and `0x800A3BB4`. The guest now gets the retail 384x480; the plan latched from it widens only the canvas, the
clippers, the ground grid and the tile wedge. The pictures are unchanged (attract 6,700, fights on four stages).
Remaining words that differ between 4:3 and 16:9 at the same tick after a fight starts (forest and temple stages,
`ram.bin` pairs), what each is, and why logic does not read it:

| range | what | readers |
|---|---|---|
| `0x800A08CC`-`0x800A08DD`, `0x800A0978` | the stage clipper's per-buffer produced-bytes and capacity slots, and its running packet pointer | `FUN_8006D014`, `FUN_8006CC28` only |
| `0x800A67F8`, `0x800A6D84`, `0x800A7574`, `0x800A8574` | ordering-table entries: skip links across empty buckets | the GPU's chain walk; the non-empty packet chains of both ordering tables are identical |
| `0x800A8680` | root-counter 2 snapshot for the SIO timeout | `FUN_800932A0`, `FUN_80093478`, `FUN_800951D8` |
| `0x800ED168`-`0x800F38B1` | draw packet arenas | the GPU |
| `0x801FFB38`-`0x801FFC9A` | dead stack below the live frame | nothing |

No fighter, camera or round state differs (`0x800B....` onward is identical).

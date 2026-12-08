---
id: 31
title: At 16:9 the round-start camera leaves a floor wedge undrawn in each bottom margin corner
status: open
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

## 2026-12-09

Reproduced on the lane build at 16:9 (`ires=0`, sink 3840x2160): attract Eddy vs Paul at fields 6,690, 6,700 and 6,720 show the white wedge in both bottom corners (`scratch/ws/crops/attract_6690_6700_6720.png`). A `warp` VS fight on the same jungle stage (Eddy vs Jin) and three other stages at their round start (`READY?` frames, `scratch/ws/crops/more_stages_16x9.png`) fill the corners, so the hole belongs to this attract camera.

Ruled out at 6,700, one change per run: the tile wedge widened to four times its tangent (`StageTileWedge::derivedWedge`) and the near-ring drop (`select`, cells no further than the threshold) disabled both leave the wedge unchanged, so the 6x6 selection is not the owner. The stage clipper handles opcodes `0x2C`, `0x24` and `0x28` only. Next: list the floor primitives at that field that reach `FUN_8006CC28` and the ones the guest emits through another path (near cells, saturated GTE vertices), and find which drops the corner.

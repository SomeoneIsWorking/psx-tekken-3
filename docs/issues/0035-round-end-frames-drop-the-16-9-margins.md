---
id: 35
title: Two frames at each round end drop the 16:9 margins
symptom: at 16:9 the win pose's last frames show the forest in the 4:3 middle with black margins, then the margins return with round 2
state_items: S007
tags: tekken3,widescreen,fight
status: open
created: 2026-12-10
updated: 2026-12-10
---

## Observed

At 16:9 (ires 0, fps60, sink 3840x2160, unpaced) every round end shows two pillarboxed frames between the
"WINS!" pose and the next round's stage: the picture holds the win pose in 4:3 and both margins go black, so the
margins pop off and back on. Stepped field by field (`scratch/t3fix/wintrace2`, margin brightness of each
present): the presents after mode 8 phase 5 and phase 6 have black margins; every fight frame before and after
fills them. Also in `after1/m8_5_1519.png` and `fixA/m8_6_1956.png`.

## Cause

`FUN_80050428` (mode 8's phase dispatcher) runs phase 5 as `FUN_8002960C(1)` and phase 6 as `FUN_8002960C(0)`,
which only set `0x8009542C`; phase 7 runs `FUN_8002A914`, which draws the stage again. Neither phase 5 nor phase 6
calls the stage draw `FUN_8006D7CC`, so the stage clipper `FUN_8006CC28` does not run and
`widescreen::MarginPicture` answers "no picture" for those frames. A store watch on the clipper's argument
`0x800A0978` shows 11-14 calls in every fight and win-pose frame and none in these two.

The pictures are still the world. The records sealed for them (temporary per-seal count): the phase-5 frame redraws
654 primitives into buffer 1, the same count as buffer 1's last fight frame, so the buffer's own ordering table
still links the last world drawn into it; the phase-6 frame draws nothing and the buffer keeps its picture. The
phase-7 frame draws 111 primitives as the stage returns, then about 1,100 a frame.

## Not done

Holding the last answer over a frame that draws no primitive fixes only the phase-6 frame. The phase-5 frame needs
the latch to follow what each buffer's ordering table holds: which bodies clear the per-buffer tables
(`0x800A8590` descriptors, buffer 1's at `0x800A7588`-`0x800A8584`) and which reuse them. That RE is the next step.

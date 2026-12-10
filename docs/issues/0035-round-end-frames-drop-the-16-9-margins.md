---
id: 35
title: Two frames at each round end drop the 16:9 margins
symptom: at 16:9 the win pose's last frames show the forest in the 4:3 middle with black margins, then the margins return with round 2
state_items: S007
tags: tekken3,widescreen,fight
status: resolved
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

## Cause, settled

The frame callback `FUN_80029784` draws `g_PriorBuffer`'s table (`FUN_800817C8`, DrawOTag of the descriptor's
`+0x10` root); the barrier `FUN_800296C4` moves `g_PriorBuffer` to `g_CurrentBuffer` only while
`g_FrameTimerEnabled` (`0x8009542C`) is set, and the buffer select runs only then (`FUN_80029628`). Phase 5's
`FUN_8002960C(1)` clears the flag, so the next field draws the last fight buffer's table again (the 654
primitives); phase 6's `FUN_8002960C(0)` sets it, so the field after submits the other buffer, whose table the
phase 5 and 6 bodies filled with nothing but the per-frame VRAM copy and a no-op (`0x80098C64`, `0x80098C78`). The
margin answer followed the last mode body, not the table the callback draws.

## Fix

`widescreen::MarginPicture` keeps one answer per buffer descriptor: a mode body sets its buffer's answer when it
ran the stage clipper or its table holds a polygon, line or rectangle (a table with none draws nothing and the
buffer keeps its picture); `pictureBeyondBuffer` answers for `g_PriorBuffer`. `FiniteFrame` publishes the two
buffer words and the descriptor pair.

## Shown

VS Yoshimitsu vs Xiaoyu (`warp 4/7`, Start pulsed to field 1,000, so the run is deterministic) at 16:9, `ires=0`,
`fps60=1`, sink 3840x2160: the time-out round end, presents 3,276-3,284, keeps both margins filled; two runs are
byte-identical present for present (`scratch/t3ws2/0035_round_end_before_after.jpg`, before on top). The phase-7
present (3,282) draws the stage over the held fighters at 4:3 as well, the guest's own frame.

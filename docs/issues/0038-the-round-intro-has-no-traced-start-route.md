---
id: 38
title: The round intro has no traced Start route
symptom: each round opens with a camera intro and the round call the player does not control, and no route out of it on Start is known
state_items: S012
tags: tekken3,skip,fight
status: open
created: 2026-12-16
updated: 2026-12-16
---

## Known

The VS screen before it is skipped (`ScreenSkip`, mode 8 phase 4 to 5). After phase 7 the fight is one mode 8
phase, 8, whose body loops `FUN_8002AE58` (the per-field fight engine: both fighters, the camera, `StageDraw`,
effects) while it returns 1; the intro is a state inside that engine, not a mode phase, and no Start test was seen
in `FUN_8002AE58`'s own body.

## Next

Find the round state the intro runs in (the callees of `FUN_8002AE58` that read the round timer and the camera's
intro pose, `FightCameraPose` `0x80064080`) and the store that ends it; skip only through that store, or record
that the intro has no terminal transition but its timer.

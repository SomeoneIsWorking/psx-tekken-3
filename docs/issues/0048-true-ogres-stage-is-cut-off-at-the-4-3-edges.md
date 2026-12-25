---
id: 48
title: True Ogre's stage and his tail are cut off at the 4:3 edges at 16:9
symptom: in a fight with True Ogre the ground, his wings and his tail end at a straight vertical line left and right
state_items: S007
tags: tekken3,widescreen,stage
status: resolved
created: 2026-12-25
updated: 2026-12-25
---

Cause: his stage has no walls, only the ground on a black tile, so `StageDraw` never reaches the clipper that tells
`MarginPicture` the margins hold picture, and the frame was treated as a flat 4:3 screen.

Fix: `StageBackdrop::stageDrawOverride` reports the stage as drawn on that branch too (`0x800AFAA0`). The ground grid already
reached past the sides and the black tile already covers them.

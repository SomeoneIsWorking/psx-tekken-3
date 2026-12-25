---
id: 46
title: Fighters' elbows, shoulders, hips and knees move in whole original pixels
symptom: at a high resolution a fighter's joints stand and jump on the original's coarse pixel grid while the limbs between them move smoothly
state_items: S008
tags: tekken3,render,precision,fighter
status: resolved
created: 2026-12-25
updated: 2026-12-25
---

Cause: `FUN_80036CAC` draws one body part. A joint's vertices belong to two parts, and it averages their two projected
screen words on the CPU, which leaves whole pixels only: a third of a fighter's polygons had such a corner.

Fix: `FighterJoints` runs the same stages over the projections' exact places and gives them to the averaged vertices. The
guest's words are unchanged.

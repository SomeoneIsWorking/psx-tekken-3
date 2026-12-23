---
id: 40
title: Tekken Ball's backdrop has a visible seam near the left edge at 16:9
symptom: at 16:9 in Tekken Ball the trees at the left stop at a straight vertical line, and past it the far hills show
state_items: S007
tags: tekken3,widescreen,tekken-ball
status: open
created: 2026-12-24
updated: 2026-12-24
---

## Observed

`warp 2/3/4`, 16:9, hidden, sink 1920x1080: at the serve the trees end at a vertical line about 5% of the width from the
picture's left edge; hills, sea and cloud of another part of the backdrop follow. At 4:3 the line is outside the picture.

## Not measured

`StageBackdrop` draws the columns past retail's fifteen 32x32 ones. The line is probably where the first column meets the
last one drawn again beside it, two edges the disc's picture does not join.

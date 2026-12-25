---
id: 40
title: Tekken Ball's backdrop has a visible seam near the left edge at 16:9
symptom: at 16:9 in Tekken Ball the trees at the left stop at a straight vertical line, and past it the far hills show
state_items: S007
tags: tekken3,widescreen,tekken-ball
status: resolved
created: 2026-12-24
updated: 2026-12-25
---

## Observed

`warp 2/3/4`, 16:9, hidden, sink 1920x1080: at the serve the trees end at a vertical line about 5% of the width from the
picture's left edge; hills, sea and cloud of another part of the backdrop follow. At 4:3 the line is outside the picture.

## Resolved (2026-12-25)

The backdrop is one 32-column picture whose two ends do not join (trees at column 0, rocks and sea at 31). The original
starts at column 2 at least and hides the end; the left margin reached past it. A margin past an end now shows the picture
mirrored there (`panoramaColumn`), so the trees go on into the edge.

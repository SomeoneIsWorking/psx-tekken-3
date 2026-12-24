---
id: 41
title: The game ended once on a quick save on the title
symptom: F5 on the title ended the program with exit code 134
state_items: S016
tags: tekken3,quick-save,abort
status: resolved
created: 2026-12-24
updated: 2026-12-24
---

# 0041 — The game ended once on a quick save on the title

2026-12-24, 20:29, a hidden run on the Ally: F5 on the title ended the program with exit code 134. That is not SIGABRT but psxport's frame watchdog,
the only place that ends with it: no picture for 3 seconds in a hidden run, or 30 in a shown one. The save was most likely waiting for the disk of a
busy machine.

Seen again at will with the save's file a pipe that nobody reads: "STUCK", 134. Fixed in psxport (issue 0293 there): the watchdog waits while
the disk does. With the fix the same run saves when the pipe is read, and goes on.

Beside it, about 1,200 quick saves and 160 loads at uneven moments, in eleven starts, across the opening movie, the title and the main menu,
with pictures taken between: none ended the game.

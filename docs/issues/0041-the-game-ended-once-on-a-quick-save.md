---
id: 41
title: The game ended once on a quick save on the title
symptom: F5 on the title ended the program with SIGABRT
state_items: S016
tags: tekken3,quick-save,abort
status: open
created: 2026-12-24
---

# 0041 — The game ended once on a quick save on the title

2026-12-24, 20:29, a hidden run on the Ally at 1920x1080: 12 seconds after the start, F5 on the title ended the program with SIGABRT. Its log
was lost, so the message is not known.

Later the same evening, with a build of 20:42, nine quick saves went through: eight on the title in five starts, one in a fight. The
newer build also has psxport 6bd4b1ae (the present worker is waited for before a game goes); nothing shows that this was the cause.

Next: when it comes again, keep the run's log, which names what stopped it.

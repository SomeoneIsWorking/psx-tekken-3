---
id: 38
title: The round intro has no traced Start route
symptom: each round opens with a camera intro and the round call the player does not control, and no route out of it on Start is known
state_items: S012
tags: tekken3,skip,fight
status: resolved
created: 2026-12-16
updated: 2026-12-25
---

## Resolved (2026-12-25): nothing long to skip

The round state is `0x80096F2C`, stepped by `FUN_8003CB84`. State 0 is the intro: it counts `0x80095460` to 91 fields
(151 in the first round, `0x80095484` is 1) and stores state 1, the fight. That is 1.5 to 2.5 seconds, and it is the
round call itself: the announcer and the text run on the same count, so a skip would cut them off. The long stretch
after a round, the winner's pose (state 6, up to 300 fields), already ends on Start in the original.

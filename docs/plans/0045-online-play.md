---
id: "0045"
title: Online play for two
status: planned
created: 2026-12-25
---

# 0045: Online play for two

A player asked for online play (passed on by the user, 2026-12-25). The netcode is one owner for every title: psxport plan 0239, its safety rules
included. This plan is what Tekken 3 adds to it.

- Two players, each with their own disc, meet by a code from the menu: no account, no server of ours, no address to type.
- Rollback, not a fixed delay: the game runs at 60 fps and a fighting game is judged by its input delay. That needs a whole-game state saved every frame and up
  to about 8 frames run again within one, so the cost of a state and of a frame without picture and sound is measured first.
- Versus first: character select, stage and rounds, then again without leaving. Tekken Ball after it. Tekken Force and Arcade stay for one player.
- Both players' settings that change the fight (rounds, time, guard damage, characters unlocked) are the host's for the session, and nobody's save changes.
- Speed-up, quick save and quick load are off during a session.

A good first title for the shared netcode, beside the Crash Bash proof the plan names: two pads instead of four, short matches from a fresh start, and
any difference between the two machines shows at once.

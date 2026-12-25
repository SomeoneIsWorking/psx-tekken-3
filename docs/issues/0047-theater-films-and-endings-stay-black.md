---
id: 47
title: A film chosen in the Theater, and a fighter's ending, stays black for ever
symptom: choosing a film in the Theater turns the screen black and the game does not come back; an arcade ending uses the same player
state_items: S008, S012
tags: tekken3,movie,theater,ending,freeze
status: resolved
created: 2026-12-25
updated: 2026-12-25
---

Cause: the movie player is linked twice, into overlay 05 for the title's movie and into overlay 08 for the Theater and the
endings (mode 19, `0x800FF0C4`). Only the first was played by psxport's `Fmv` (issue 0028); the second waited for ever for
the original's own stream.

Fix: `game/movie/title_movie.cpp` holds one description per copy (`kTitle`, `kTheater`) and drives both the same way.

Seen: the opening film plays from the Theater and Start returns to the list. An ending itself was not reached.

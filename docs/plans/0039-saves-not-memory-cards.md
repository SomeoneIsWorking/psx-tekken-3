---
id: 39
title: The game saves by itself and names saves, not memory cards
status: done
created: 2026-12-23
---

# 0039 — The game saves by itself and names saves, not memory cards

The rules are psxport's `docs/plans/0245-fewer-memory-card-screens.md`.

Tekken 3 keeps one file, `BASLUS-00402TEKKEN-3`: the options (0x48 bytes at `0x80097EF0`) and the records and unlocks
(0x1B0 bytes at `0x80097F4C`). Its name and format do not change, and an older save loads.

## The card screens, and what becomes of each

| screen | reached from | becomes |
|---|---|---|
| the load at boot (mode 2 phase 7, `FUN_8004C370`): no text, a failure is silent | every start | stays |
| MEMORY CARD row and page (mode 5 page 3, overlay 05 `0x800DD8B4`) | OPTION MODE | SAVED GAME |
| CARD SAVE: "SAVE: PUSH START / CANCEL", then the result (`0x800DCF28`) | that page | SAVE, which saves at once |
| CARD LOAD: "LOAD: PUSH START / CANCEL", then the result (`0x800DCB7C`) | that page | LOAD, which loads at once |
| AUTO SAVE yes or no, off at first, with its own card check (`0x800DD3C8`) | that page | gone: the game always saves by itself |
| INITIALIZE MEMORY CARD?, NO MEMORY CARD! | save and load | cannot appear: the port's card is there and formatted |
| CARD IS FULL!, SAVE ERROR!, LOAD ERROR!, NO TEKKEN 3 FILE! | save and load | the same results in words about the save |
| AUTO SAVE ERROR! (`FUN_8004C470`) | after a fight or an unlock | COULD NOT SAVE! |

## Autosave

Retail saves in `FUN_8004C3B8` when the loader or the ranking screen runs after a fight's records or an unlock changed, but
only with AUTO SAVE on and only into a file that exists. The port saves at the same places, always, creates the file, and
saves changed options too. The newest save and three backups are kept as host files (`CardAutosave`).

## Continue

Does not apply: there is no game in progress to go back to. The one save is loaded at every start.

The option page of this table is gone since plan 0042: OPTION MODE opens the port's menu, whose backups can be loaded.

## Owners

`game/save/progress_save.*` writes, reads and autosaves.

## Shown (2026-12-24, hidden runs at 16:9, pictures looked at)

- SAVED GAME in the option list; its page with SAVE, LOAD and EXIT; SAVED!, LOADED!, NO SAVED GAME! without a file, and
  NO ROOM LEFT! with fifteen other files.
- Leaving the options unchanged and 110 s of the attract loop save nothing. A changed option saves once on the way back to
  the menu, with the saving sign, and is there after a restart. An arcade fight lost to its end saves by itself.
- With no room, the autosave shows COULD NOT SAVE! and play goes on.

SAVE FAILED and LOAD FAILED were not provoked. A save from an older release was not tried; the file is still written and
read by retail's own routines.

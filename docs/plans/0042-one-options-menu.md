---
id: 42
title: One options menu in the game's own look
status: done
state_items: [S015]
created: 2026-12-24
---

# 0042 — One options menu in the game's own look

The user, 2026-12-24: the plain grey psxport menu does not ship; each game gets one of its own (psxport
`docs/plans/0281-the-games-options-hold-the-pc-options.md`).

- The port's menu takes the look of OPTION MODE (`assets/menu`): dark blue, white slanted titles, pale rows with a black edge, the
  chosen row yellow on a blue bar, values green (Kanit Bold Italic, OFL).
- OPTION MODE on the title opens it (`ui::OptionsMenu`); Esc opens it anywhere.
- The pause menu of a fight has no options entry in the original and gets one, above RESET (`ui::PauseMenu`, the guest's `0x800780BC`
  written out). A fight goes on behind the menu when Esc opens it in play; behind OPTIONS it stays paused.

## The game's option pages, and what becomes of each

| page | becomes |
|---|---|
| GAME OPTION | the Gameplay and Sound pages, kept in the settings file and given to the game whatever a save holds (`ui::GameOptions`). A fight keeps the rules it began with. A player's old save is taken over once |
| RECORDS | still the game's own page: a Records row, on the title only, closes the menu, loads overlay 05 on that page, and comes back to the row |
| KEY CONFIGURATION | the Controls page (plan 0041); its VIBRATION is left out, because the port drives no motor yet |
| DISPLAY ADJUST | gone: it moved the picture on a television |
| SAVED GAME | gone: the game saves by itself, and the menu loads the backups |

The options' addresses, values and defaults are the rows of overlay 05's page table (`0x800EAD24 + page * 52`, rows at `+0x20`):
`0x80097F04` speakers, `F05` music, `F06` difficulty, `F07` fight count, `F08` round time, `F09` guard damage, `F0A` character change,
`F10` quick select, `F19` cursor hold. The speakers' choice is mixed in when the music's volume is set (`0x8006B8BC`).

## Seen, 2026-12-24

Hidden runs on the Ally at 1920x1080: every page but Shapes, Debug and About. Opened and closed from OPTION MODE, from OPTIONS in a fight's pause menu
(the same row and the same moment of the fight after it) and by Esc in a fight. Records from the menu and back to its row. The title does not
fall into the attract loop behind the menu. Changed difficulty, rounds, time, guard damage, music and Mono reached the game's bytes, and the
save followed. CANCEL, COMMAND and RESET still do what they did.

Not heard: the music choice and Mono. Not tried: a save from an older version, the pause menu in Tekken Ball with its fifth row, a real controller.

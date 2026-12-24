---
id: 44
title: Quick save and quick load
status: done
state_items: S016
created: 2026-12-24
---

# 0044 — Quick save and quick load

psxport `docs/plans/0288-speed-up-and-save-states.md`, this game's part.

- `Runtime::quickSaves()` turns it on: F5 and F9, and a Saves page in the port's menu that also holds the older quick save, the undo and the
  three autosave backups. `Runtime::quickSaveReady` answers with `FrameDriver::atRest` and refuses on the
  records page the port opened.
- Esc in play now stops the game behind the menu (psxport `MenuPause`).

## Seen, 2026-12-24

Hidden runs on the Ally:

- saved on the title and in a fight, moved on and loaded: the same clock, places and pose, and the fight goes on; the same from the Saves
  page, from another
  fight after a restart, and on the title of a fresh start of the program;
- Esc in play and over the pause menu: the fight stands still behind the menu.

During the opening movie a load is refused with a notice. One run ended on a quick save on the title: psxport's
watchdog, since fixed (issue 0041).

---
id: 41
title: Controls of its own for keyboard, controller and touch
status: done
state_items: S014
created: 2026-12-24
---

# 0041 — Controls of its own for keyboard, controller and touch

Tekken 3's part of psxport `docs/plans/0282-keyboard-and-mouse-play.md`, where the user's decisions are. The page with the reasons:
`docs/controls.md`.

- `game/runtime/controls.*`: the actions, their keys and buttons, the touch layout, and the game's KEY CONFIG kept at its defaults.

## Seen, 2026-12-24

Hidden runs on the Ally at 2400x1080, the held limbs read from what the game hands its fighters (`0x800A8C48`).

- U gives the left punch, K the right kick, H left punch and left kick, the right trigger both kicks, and the touch button at the lower right
  the right kick. Enter goes through the menus, P pauses the fight, and the Controls page lists the actions.
- A changed KEY CONFIG code was back at its default on the next look.

Not seen: a whole fight, a phone, the other keys' moves on the screen.

## Update, 2026-12-24: four touch buttons

A fight on a touch screen has the stick and the four limbs, punches above kicks, left beside right; pairs are two fingers, or one finger
between two buttons. Pause and Back stand in the top row, Back only
outside a fight (`touchButtonsShown`). The left throw has no button of its own: it is left punch and left kick. Seen in
a fight at 2400x1080: the life bars, names and clock are clear of the controls.

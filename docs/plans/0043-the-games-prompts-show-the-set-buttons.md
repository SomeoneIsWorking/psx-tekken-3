---
id: 43
title: The game's prompts show the set buttons
status: done
state_items: S014
created: 2026-12-24
---

# 0043 — The game's prompts show the set buttons

psxport plan 0282, step 7: every button the game draws or names is the one that is set.

- `ui::PromptIcons` replaces the command list's four-disc picture (CommandListText 0x80077724, characters 91h to A0h, a bit for each limb) by
  one key or button picture for each limb pressed, one above the other where two go together; the arrows stay.
- The records page's buttons go to psxport's prompt drawing.
- "PUSH P1 START BUTTON", "PUSH P1 START" and "PUSH START+SELECT TO EXIT" name the keys, centred again.


A PlayStation pad keeps the game's pictures while each limb is on its own button; moved ones are named (psxport 0307). A touch screen shows the keyboard's keys until psxport has pictures of the touch buttons.

## Seen, 2026-12-24

Hidden runs on the Ally: the records page and the command lists of Eddy and others show the set keys, and an Xbox controller's buttons once one
is used; two limbs pressed together stand one above the other. The kicks were checked against moves whose names say the leg.

Not seen: the three texts that name Start and Select, three or four limbs at once, and a PlayStation pad.

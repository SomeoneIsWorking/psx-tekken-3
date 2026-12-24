# Tekken 3's controls

What the player does, and why each action sits where it does on keyboard, controller and touch screen. The keys are
`game/runtime/controls.cpp`; every one can be changed in the port's menu (Esc, Controls). Sources: the published button list
([psxdatacenter, SLUS-00402](https://psxdatacenter.com/games/U/T/SLUS-00402.html)) and the game's code (`PadParse 0x80029DC0`,
`SelectConfirm 0x80053000`).

## From moment to moment

Two fighters face each other. The game has no "punch" or "special" button: each of the four attack buttons is a limb, and every move is written as limbs and
directions.

- **All the time:** step towards and away from the other fighter. Holding away guards; there is no guard button.
- **All the time:** strings of limbs, tapped one after another with the right hand, often two at once.
- **Often:** a throw, which is two limbs at the same moment, one punch and one kick of the same side. Both punches or both kicks
  together start other moves.
- **Often:** crouch (hold down), jump (hold up), sidestep (tap either).
- **Seldom:** pause.

| action | button | held or tapped | with what |
|---|---|---|---|
| Left Punch, Right Punch | Square, Triangle | tapped | a direction, another limb |
| Left Kick, Right Kick | Cross, Circle | tapped | a direction, another limb |
| Two limbs together | - | at the same moment | a direction |
| Jump, Crouch, Sidestep | up, down | held; tapped | limbs |
| Pause, Confirm | Start | tapped | - |
| Back | Select | tapped | - |

"Left" and "right" are the fighter's own. The directions towards and away change sides with the fighters, so the port names them Left and Right.
The camera moves by itself. Menus use the directions, Start or any limb to choose and Select to go back.

## Keyboard

| action | keys | why there |
|---|---|---|
| Move, guard | A D, Left Right | |
| Jump, Crouch, Sidestep | W S, Up Down | |
| Left Punch, Right Punch | U I, keypad 7 8 | the limbs stand as on the fighter: punches above, kicks below |
| Left Kick, Right Kick | J K, keypad 4 5 | |
| Both Punches, Both Kicks | O, L, keypad 9 6 | the next key in each row |
| Throw (left limbs) | H, keypad 1 | the side its limbs are on |
| Throw (right limbs) | ;, keypad 2 | |
| Pause, Confirm | Enter, P | |
| Back | Backspace, Tab | |

The right hand rests on J K with U I above, one finger for each side. A pair can also be pressed as its two keys; the single keys for pairs are there because
many keyboards and hands miss the same moment. The keypad is for a hand on the arrows.

## Controller

The four face buttons are the four limbs, as on the original: X and Y the punches, A and B the kicks. The original left the shoulders to the player; the
port gives them the pairs, as later games of the series do: left bumper and left trigger the two throws, right bumper both punches, right trigger both
kicks. Menu pauses and confirms, View goes back.

## Touch screen

A stick stands where the left thumb lands. Under the right thumb, four large buttons stand as the limbs do: punches above, kicks below. A
finger presses one button, so a pair takes two fingers; the left throw, the pair needed most, has a button of its own to the left. Pause and Back are small, in the top right corner.

## The game's own button setup

OPTIONS has KEY CONFIG, which puts any limb or pair on any button. The port's Controls page replaces it, because after a swap there "Left Punch" would
kick. The port keeps the game's setup at its defaults for both players (`keepRetailLimbs`), so a change made in KEY CONFIG goes back at once; use Controls
instead. The screen itself is still in OPTIONS.

## Two players

The port answers for one controller port: fights are against the computer, and a second keyboard player gets nothing.

## The game's prompts

The move lists in Practice show the limbs as the game draws them and do not follow the device.

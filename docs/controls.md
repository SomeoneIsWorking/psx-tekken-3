# Tekken 3's controls

What the player does, and why each action sits where it does on keyboard, controller and touch screen. The keys are
`game/runtime/controls.cpp`; every one can be changed in the port's menu (Options, Controls). Sources: the published button list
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
| Pause | Esc, Enter, P | Esc also closes the pause menu, from any row, and the command list |
| Confirm | Enter | |
| Skip a card or a movie | Esc, Enter, Space | A, B or Start on a controller too; the corner names Enter while one begins |
| Back | Backspace, Tab | |
| Speed Up | the key left of 1 | held, or on and off if the options say so; Tab, which other games have for it, is Back here |
| Quick Save, Quick Load | F5, F9 | apart from the game's own saves; also on the menu's Saves page |

The right hand rests on J K with U I above, one finger for each side. A pair can also be pressed as its two keys; the single keys for pairs are there because
many keyboards and hands miss the same moment. The keypad is for a hand on the arrows.

## Controller

The four face buttons are the four limbs, as on the original: X and Y the punches, A and B the kicks. The original left the shoulders to the player; the
port gives them the pairs, as later games of the series do: left bumper and left trigger the two throws, right bumper both punches, right trigger both
kicks. Menu pauses and confirms, View goes back.

## Touch screen

A stick stands where the left thumb lands. Under the right thumb, four large buttons stand as the limbs do: punches above, kicks below. A
finger presses one button, so a pair takes two fingers; the left throw, the pair needed most, can be added as a button of its own under Move
Touch Buttons. Pause and Back are small, in the top right corner; Back is not there in a fight, where it does nothing.

The controls stand in the margins beside the 4:3 picture of a wide phone, and the game's gauges stay at their 4:3 place while the controls
show, so neither covers the other.

## The game's own button setup

The original's OPTION MODE has KEY CONFIG, which puts any limb or pair on any button. The port's Controls page replaces it, because after a
swap there "Left Punch" would kick, and OPTION MODE opens the port's menu (plan 0042). A save can still hold such a swap, so the port keeps
the game's setup at its defaults for both players (`keepRetailLimbs`).

## Two players

The first controller plays as player 1 together with the keyboard, and the second as player 2. With "Keyboard plays with: Nobody" on
the Controls page, the keyboard (and the touch buttons) is player 1 alone and the first controller player 2, so one controller is enough
for two people. Two people on one keyboard are not offered.

## The game's prompts

The command list shows the limbs of a move as four discs in the places of the PlayStation's buttons. It shows the keys or buttons that are
set instead, one above the other where two are pressed together, for the device used last; the arrows stay. The records page's buttons, and START and
SELECT where the game writes them for the first player, follow too. A PlayStation controller keeps the original pictures until a limb is moved to another button. On a touch
screen the keyboard's keys show until psxport has pictures of the touch buttons.

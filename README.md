# Tekken 3 Revamped

Play *Tekken 3* on your PC, from your own PlayStation disc. It runs at 60 fps, as the original does.

![The same forest frame at the original 4:3 and in 16:9](docs/media/widescreen-comparison.png)
*The original 4:3 and 16:9: the stage, trees and floor go on into the wider picture.*

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched. Health bars and text keep their
  size and place.
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **Saves by itself.** Records, unlocked characters and options are saved without asking. Nothing mentions a memory card.
- **Quick save and quick load** in play, with F5 and F9.
- **Two players.** Each has their own controller, or one takes the keyboard.
- **Your own buttons on screen.** The game's button pictures show the key or controller button you have set.
- **No waiting for the disc.** The game's own loading waits are cut short.
- **Updates itself.** The menu says when a newer version is out, and installs it when you ask. On Windows and Linux.
- **Speed up.** The game runs two, three or four times as fast while a key is held.
- **Touch controls** with buttons made for the game, shown at the first touch.
- **Steady 3D.** Textures stay straight and edges still; one switch in the menu brings the console's look back.

## What you need

A disc image of the game. No game files come with the download.

| Game | Version | Disc | CRC32 |
|---|---|---|---|
| Tekken 3 | USA | `SLUS_004.02` | `8131AF42` |

Other regions and revisions are refused. The image can be a `.chd` or a `.bin`/`.cue`. The CRC32 is that of the disc's
raw data track, the `.bin` file; a `.chd` file has a different one.

## Play

1. Download the file for your system from the [latest release](https://github.com/SomeoneIsWorking/psx-tekken-3/releases/latest):

   | System | File |
   |---|---|
   | Windows 10 or 11, 64-bit | `-windows-x86_64.zip`: unpack it and open the `.exe` |
   | Linux, 64-bit, Steam Deck included | `.AppImage`: make it executable and open it |
   | macOS 13.3 or later | `-macos-arm64.zip` for Apple silicon, `-macos-x86_64.zip` for Intel: unpack it and open the app; macOS asks you to allow it the first time |

2. The first screen asks for your disc image. Choose it once; the program remembers it.

   It needs a graphics card with Vulkan support.

Play with a controller, the keyboard or a touch screen. OPTION MODE on the title and OPTIONS in the pause menu open
the port's own menu. Esc pauses. The menu holds the game's options and records, the picture settings and
the saves. F11 switches full screen. Every key and button can be changed in that menu, under Controls.

| Action | Keyboard | Controller |
|---|---|---|
| Move, guard | A D or Left Right | Left stick or d-pad |
| Jump, crouch, sidestep | W S or Up Down | Left stick or d-pad |
| Left Punch, Right Punch | U, I | X, Y |
| Left Kick, Right Kick | J, K | A, B |
| Both Punches, Both Kicks | O, L | Right bumper, right trigger |
| Throws | H, ; | Left bumper, left trigger |
| Pause | Esc, Enter or P | Menu |
| Speed the game up | The key left of 1, held | None until you set one |
| Quick save, quick load | F5, F9 | None until you set one |
| Back | Backspace or Tab | View |

On a touch screen: a stick on the left; the two punches above the two kicks on the right. The buttons come at the
first touch, stand clear of the gauges on a wide phone, and can be moved and resized in the menu.

[docs/controls.md](docs/controls.md) says why they are where they are.

## Screenshots

![Lei and Jin square off on the Hong Kong stage in 16:9](docs/media/fight-hong-kong.png)
![Yoshimitsu and Xiaoyu in the forest, 16:9](docs/media/fight-forest.png)
![Hwoarang's high kick over the temple in the intro, 16:9](docs/media/intro-temple.png)
![A throw from the intro at 60 fps](docs/media/gameplay-60fps.webp)

## Known problems

In v0.5.3, the current release:

- **Testing so far is light.** Arcade, VS and Tekken Ball fights start and run; no mode has been played through to its
  ending in this port.
- **Playing with several controllers has been tried only with simulated ones**, not with real ones.
- The touch controls have been tried only on a PC, not on a real touch screen.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Something wrong? Press B in the game, or choose Report a problem in the menu. Write what is wrong and press Save. Then open the folder it
shows and attach `bug-report.zip` to a [new issue](https://github.com/SomeoneIsWorking/psx-tekken-3/issues/new). After a crash, the port
packs such a report by itself at the next start, in the same `bug-reports` folder. Nothing is sent on its own. The zip holds
pictures of the game, the buttons pressed since the start and the memory card, and no copy of the game.

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Credits

Button pictures by Kenney (www.kenney.nl). Button Icons and Controls by Zacksly (CC BY 3.0, https://zacksly.itch.io), made into a font.

## Legal

The code's licence is in [LICENSE](LICENSE).

This is a fan project, not affiliated with or endorsed by the owners of the game, who hold all rights to it.

Built with AI assistance (Claude and other LLMs).

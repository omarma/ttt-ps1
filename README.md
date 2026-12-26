# Tekken Tag Tournament for PS1

The arcade game Tekken Tag Tournament (Namco, 1999, System 12 board) running on the original PlayStation. It is the
arcade program itself, rebuilt from C code and fitted to the PS1: not a mod of Tekken 3, not a remake.

This repository holds the source code and an installer. **It holds no game data.** The installer makes the disc image on
your computer from two games you own.

This is a fan project, not affiliated with or approved by Namco, Bandai Namco or Sony.

## What works

- Every character of the arcade, all open from the start, plus Unknown (hidden slot to the right of True Ogre), and Dr. Bosconovitch and Gon from Tekken 3.
- Two against two, tags at any time, one or two players.
- Free play from the start; it can be turned off in the service menu.
- The 15 arenas, voices, sound effects, fight music and introduction movies.
- Records and settings saved on a memory card, DualShock sticks and vibration.

The PS1 has a third less processor speed and half the memory of the arcade board, and has to read a CD. What this
version gives up for that is listed, with measurements, in [SACRIFICES.md](SACRIFICES.md).

## What you need

1. **Tekken Tag Tournament, arcade version**, as a MAME ROM archive (`.zip`). Accepted: World C1 (`tektagt`,
   `tektagtc1a`), US C1 (`tektagtuc1`), US B (`tektagtub`), Japan C1 (`tektagtjc1`). If the archive of a version only holds
   the chips that differ, put `tektagt.zip` in the same folder: the installer takes the others from it. The game made
   is the same with any of them.
2. **Tekken 3, PlayStation disc**, as an image: `.cue`, `.bin` or `.iso`. Accepted: USA (SLUS-00402), Europe (SCES-01237),
   Japan (SLPS-01300, both versions).
3. A computer with Windows, Linux or macOS (64 bits), 1.6 GB of free space, and a few minutes.

The installer recognises the files by their content and says what is wrong if it cannot use them. This project does not
provide those games and will not help you find them.

## Making the disc

1. Download the ZIP of your system from the [Releases](https://github.com/omarma/ttt-ps1/releases) page and extract it. It
   brings its own Python: there is nothing to install.
2. Open `TTT-PS1 Setup.exe` on Windows (or `Setup.cmd`), `Setup.sh` on Linux, `Setup.command` on macOS.
3. Choose the two games and a folder, then "Make the disc". You get `TTT-PS1.bin` and `TTT-PS1.cue`.

From the source code, with Python 3.10 to 3.15, and without a window:

```
python -m pip install -r installer/requirements.txt
python installer/setup.py --arcade tektagt.zip --tekken3 "Tekken 3.cue" --output disc
```

Your files are only read. Nothing is sent anywhere. The disc image holds data of both games: keep it for yourself.

Tested on Windows 11 and Ubuntu 24.04. The macOS version uses the same code but has not been tried on a Mac yet.

## Playing

**Emulator**: open `TTT-PS1.cue`. Most checks were made with DuckStation.

**Console**: the image is made for a real PS1, burned on a CD-R, for a console that can already read burned discs. It
holds no Sony licence data, so a console may refuse to start it by itself. This version was played for one filmed session on a
real console: introduction movie, character select, a fight with its tags, pause, service menu. The rest was only seen on the
emulator. An earlier version froze on a console at the first replay of the credits, for a reason that is not proven;
the credits of this one have not been tried there.

| Button | Action |
|---|---|
| Square, Triangle | Left punch, right punch |
| Cross, Circle | Left kick, right kick |
| R1 | Tag |
| Start | Start; pause during a fight (then Select goes back to the title screen) |
| Select, while choosing fighters | Undo the last choice |
| L2 + R2, held on the title screen | Service menu |

The service menu has the game options, the volumes, the position of the picture, the vibration, and tests of the pads and
the screen.

## Known limits

- Loading before each fight: about 18 seconds on a real console, 15 on an emulator.
- Speed of the fights: about 88% of the arcade's on a real console (one match measured), 98% on an emulator.
- With the heaviest teams, mostly those with King, the sound is duller and sometimes the arena is replaced by a dark one.
- The credits have no music.

These are not bugs, nor is anything else in [SACRIFICES.md](SACRIFICES.md): please read it before opening an issue.

## Help make fewer sacrifices

The list in [SACRIFICES.md](SACRIFICES.md) is where this version stands, not a limit proven for the PS1. If you find an
optimisation that brings something back (a faster routine, a smaller format, a better use of the disc), propose it with the
[Fewer sacrifices](https://github.com/omarma/ttt-ps1/issues/new?template=3-fewer-sacrifices.yml) form, or send a pull request.

| To gain on | Start with |
|---|---|
| Speed | `src/port/char_render.c`, the drawing of the fighters, which takes the most time |
| Memory for the animations, and so sound and arenas with heavy teams | `src/port/anims_curves.c`, `installer/convert/anims_build.py` |
| Sound quality | `src/port/sounds.c`, `installer/native/spu_adpcm.c` |
| Arenas | `src/port/decor.c`, `src/port/flat_floor.c`, `installer/convert/stages.py` |
| Loading | `src/port/cdrom.c`, `installer/convert/disc.py` |

- It must run on a standard PS1: 2 MB of memory, normal processor speed, normal CD drive.
- Only a few bytes of program memory are free: new code has to replace some, or go in an overlay
  ([docs/building.md](docs/building.md)).
- Give numbers before and after, and say if they come from a console or an emulator. Say what it costs elsewhere.
- Moves, damage and hits must stay those of the arcade.
- No data from the games in a contribution, only code that reads it from the player's own files.

## Source code

| Folder | Content |
|---|---|
| `src/` | The game in C, and in `src/port/` what replaces the arcade board: disc, sound, pads, memory card, drawing |
| `installer/` | Makes the disc image; `installer/convert/` holds one module for each kind of data |
| `config/` | Layout of the program: order, overlays, library functions left out |
| `tools/`, `packaging/` | Build the program and the releases |

[docs/building.md](docs/building.md) explains how to build the program again from the source code. The installer does not
need it: it brings the compiled code.

Names ending in `_maybe` are guesses.

## Licence

The code written for this project is under the [PolyForm Noncommercial License 1.0.0](LICENSE). It gives no right on the games:
Tekken Tag Tournament, Tekken 3 and their content belong to Bandai Namco Entertainment, and PlayStation is a trademark of
Sony Interactive Entertainment. `src/` was rebuilt from the arcade program, whose rights stay with its owner. Components of others are
listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

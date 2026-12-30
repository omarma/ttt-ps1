# Tekken Tag Tournament for PS1

The arcade game Tekken Tag Tournament (Namco, 1999, System 12 board) running on the original PlayStation. It is the
arcade program itself, rebuilt from C code and fitted to the PS1: not a mod of Tekken 3, not a remake.

This repository holds the source code and an installer. **It holds no game data.** The installer makes the disc image on
your computer from two games you own.

This is a fan project, not affiliated with or approved by Namco, Bandai Namco or Sony.

## What works

- Every character of the arcade, all open from the start, plus Unknown, and Dr. Bosconovitch and Gon from Tekken 3. Mokujin and
  Unknown, hidden on the arcade, have their portrait in the last row.
- Two against two, tags at any time, one or two players.
- A menu of the modes, after Start on the title screen: ARCADE, VS BATTLE, 1 ON 1, 1 ON 1 VS, OPTIONS.
- One against one (1 ON 1), against the machine, with sharper arenas.
- Two players against each other (VS BATTLE): teams of two, a life handicap, the arena you want, and a count of the wins.
  1 ON 1 VS is the same with one fighter each. See [below](#vs-battle).
- Pair play, as on the arcade: two players in the same team, each with a fighter, against the machine; up to four players, two
  against two, with a multitap. See [below](#pair-play).
- The buttons of the fights, chosen by each player.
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

**Emulator**: open `TTT-PS1.cue`. Most checks were made with DuckStation. For the others, see [below](#emulators-and-other-machines).

**Console**: the image is made for a real PS1, burned on a CD-R, for a console that can already read burned discs. It
holds no Sony licence data, so a console may refuse to start it by itself. The discs made while preparing this version were
played on a PSone (SCPH-102), one of them through a whole ARCADE game. The last one, with the work on the speed, was played for ten
fights; the modes for two players were not tried again with it.

**Music or movie that stutters on a console**: try a CD-R of another brand. With one brand, it often happened here; with another one,
never, with the same burner and the same console.

**Black and white picture on a PAL console**: the game runs at 60 Hz on every console. At 60 Hz, a PAL PS1 does not send
standard colours through its composite output (yellow plug), and some televisions and converters then show black and white, as
with games imported from America or Japan. What you can try:

- Turn the console off, unplug the video cable, plug it back and start again. On the PSone used for the tests, the picture is
  sometimes black and white, and unplugging then plugging back is enough to bring the colours back.
- Use an RGB SCART cable, if your television accepts RGB. An adapter fed by the yellow, white and red plugs is not RGB.
- If it stays black and white, open an issue with the model of the console (SCPH number), the cable and the television.

| Button, before any change | Action |
|---|---|
| Square, Triangle | Left punch, right punch |
| Cross, Circle | Left kick, right kick |
| R1 | Tag |
| Start | Start; pause during a fight (then Select goes back to the menu of the modes) |
| Select, while choosing fighters | Undo the last choice |
| L2 + R2, held on the title screen | Service menu |

The service menu has the game options, the buttons, the volumes, the position of the picture, the vibration, and tests of the
pads and the screen.

CONTROLLER SETUP changes the buttons of the fights. It shows the pads of both players, and each one sets their own, with it: on the
line SETTINGS, hold a button and press Left or Right to change what it does. LP and RP are the left and right punch, LK and RK the left
and right kick, TAG calls the partner.

- The same move can be on several buttons: the tag on R1, and also on R3.
- A button can do two moves, or all four punches and kicks: LP+RP on L2, for instance. NO USE: it does nothing.
- L3 and R3, which are the two sticks pressed, need a DualShock in analog mode (red light).
- Each move needs a button besides L3 and R3. When one has none, a red line says so, and leaving the page brings its original
  button back.

DEFAULT brings the original buttons of that player back, EXIT leaves, and so does Start. The menus, the continue screen and the
name entry always keep the buttons of the table above. The choice is saved on the memory card.

### VS BATTLE

It follows the mode of the same name of the PS2 version: two players, no machine, one match after the other. Press Start on the
title screen, then choose VS BATTLE.

1. Each player chooses two fighters.
2. Then the life of the team, from 1 to 150%: left and right by 1, up and down by 10.
3. The first player who is ready can already turn the arenas, with left and right; then both can. Any button confirms. RANDOM picks one.

- Select takes back the last choice. Start then Select, while choosing, goes back to the menu; so does Select during a pause.
- After a match, the wins of both sides and the draws are shown, and the handicaps and the arena are kept. The wins are forgotten when
  you leave the mode.
- The time, the number of rounds and the damage when guarding are those of GAME OPTIONS.
- With one pad, the second side waits for its player. With free play turned off, each player pays to come in, the winner stays, the
  loser pays again, and nobody pays after a draw.
- With PAIR PLAY on and a multitap, four players can play, A and C against B and D. Without a multitap, it is always pad 1 against pad 2.
- Some teams close a few arenas, as on the arcade: two among King, Armor King and Mokujin or
  Tetsujin. The next open one is then shown.
- The records, the rankings and the use of the fighters do not change.

1 ON 1 VS, in the same menu, follows the same rules with one fighter each, and has the sharper arenas of 1 ON 1, all of them open.

### Pair play

It is an option of the arcade, off by default. In the menu after Start, press Left or Right, whatever the mode in the middle: PAIR
PLAY MODE appears under the logo when it is on, dark for the modes played without it. It is the same choice as PAIR PLAY in
the service menu (L2 + R2 on the title screen, or OPTIONS), GAME OPTIONS, and it is saved on the memory card.

| Pads | Players |
|---|---|
| One in each port | Pads 1 and 2 are the left team, against the machine |
| Multitap in port 1 | A and C are the left team, B and D the right one; the pad of port 2 is only read when A is alone |

- Choose ARCADE. The partner presses Start on the character select screen to join; nobody has to: a team with one player gives them
  both fighters.
- The first player chooses the first fighter, the partner the second. In a fight, only the player whose fighter is in the ring can
  attack, and call the partner with the Tag button. Any player can pause.
- If a pad is unplugged during a fight, the other player of the team has both fighters until it is back.
- On the page CONTROLLER SETUP, the left half is for pads 1 or A and C, the right half for pads 2 or B and D.
- On a multitap, DualShocks start in digital mode, which is faster to read. The ANALOG button brings the sticks back, with L3
  and R3.
- 1 ON 1 and 1 ON 1 VS are played without partners: pad 1 against pad 2, or A against B. VS BATTLE has them with a multitap only.

To see which pads are found: PAD TEST, in the service menu. The multitap was only tried in emulators, never on a real one.

### Emulators and other machines

| Where | State |
|---|---|
| DuckStation | Most checks were made there |
| RetroArch, core Beetle PSX | Starts since version 1.1.0; a fight was played with a pad |
| RetroArch, core PCSX-ReARMed | The pads work since version 1.1.0. Thanks to TMST, who reported the problem and sent a fix |
| EmuHawk | Starts since version 1.1.0 |
| PSP | Tested virtually, not physically: with the PS1 emulator of firmware 6.61, on a PC, the menus and the fights work with the buttons. The conversion to an EBOOT was not tried, and saving may not work |
| WiiStation | Tested virtually, not physically: the code that reads its pads was tried on a PC, not on a Wii |
| SuperStation One | Tested virtually, not physically: the fault that seems to stop the game there was imitated in an emulator, and no longer stops it |

If you try one of the last three, please open an issue to say how it goes, good or bad.

## Known limits

- Loading before each fight: about 18 seconds on a real console, 15 on an emulator.
- Speed of the fights: the arcade runs at 60 frames a second, a PSone at 58 to 60 on average. In eight of the ten fights measured, no
  second went below 55; the slowest one was at 54 and at 51 in the two others. On an emulator, 99 to 100% of the arcade's speed.
- With the heaviest teams, mostly those with King, the sound is duller. With King and Dr. Bosconovitch or Gon, the arena is
  sometimes replaced by a dark one.
- The credits are text on black, with their music but without the replays of the fights.

These are not bugs, nor is anything else in [SACRIFICES.md](SACRIFICES.md): please read it before opening an issue.

## Help make fewer sacrifices

The list in [SACRIFICES.md](SACRIFICES.md) is where this version stands, not a limit proven for the PS1. If you find an
optimisation that brings something back (a faster routine, a smaller format, a better use of the disc), propose it with the
[Fewer sacrifices](https://github.com/omarma/ttt-ps1/issues/new?template=3-fewer-sacrifices.yml) form, or send a pull request.

| To gain on | Start with |
|---|---|
| Speed | `src/port/body_draw.c`, the drawing of the fighters, which takes the most time |
| Memory for the animations, and so sound and arenas with heavy teams | `src/port/anims_curves.c`, `installer/convert/anims_build.py` |
| Sound quality | `src/port/sounds.c`, `installer/native/spu_adpcm.c` |
| Arenas | `src/port/decor.c`, `src/port/flat_floor.c`, `installer/convert/stages.py` |
| Loading | `src/port/cdrom.c`, `installer/convert/disc.py` |

- It must run on a standard PS1: 2 MB of memory, normal processor speed, normal CD drive.
- About 24 KB of program memory are free. Code that only one screen or one mode needs goes in an overlay or in a piece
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

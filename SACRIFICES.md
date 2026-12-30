# What the PS1 version gives up

The arcade board has a faster processor (50 MHz against 33.87), twice the memory, and reads its ROM even during a
fight. A CD is too slow for that: a fight must be in memory before it starts.

Arrows go from the arcade to this version. `[measured]`: on the game data, or in MAME; `[bench]`: in DuckStation at
PS1 speed; `[console]`: on a real PS1, a PSone; `[static]`: read in the code; `[estimate]`: calculated on random teams.

Everything here is known: please do not report it as a bug. If you know how to bring something back, see
[Help make fewer sacrifices](README.md#help-make-fewer-sacrifices).

A real console is slower than the emulator: where a figure only comes from `[bench]`, expect a little less there.

## Picture

- **Fights**: 512 × 240 → 368 × 240 stretched to 4:3, life bars included. Menus stay at 512 `[static]`.
- **Hit sparks and impacts** in fights: 64 × 64 images → 32 × 32 `[static]`.
- **Outside fights**: full textures → half size for 3D objects and the moving background of the character select
  `[static]`.
- **Credits**: the K.O. of each fight again between the pages of text, then a pose of the winners → the text alone, on
  black, with its music. The memory of these replays goes to the heavy teams.

## Stages (numbered 0 to 14, as in the game)

- **Scenery**: 3D objects → one blurrier picture on a box around the arena, so near and far objects no longer slide
  past each other. Least faithful: 11 (the ring), with jagged ropes; 3, 7, 9 and 12 can shimmer in slow turns
  `[measured]`.
- **Movement**: Ferris wheel and signs (3), flames (6), moving textures (7) → all still.
- **Effects**: snow (2), storm, thunder and lightning (4), ring floor effect (11) → none.
- **Floor**: 64 × 64 tiles → 32 × 32 in stage 2, and 2 tiles out of 9 at half height in stages 3, 4, 6, 10, 13 and 14
  `[measured]`. The tiles are drawn 1.2 to 1.8 times larger, as in Tekken 3 on PS1, so that the pattern reaches the wall
  in wide views; the last lines before it may be plain, in the mean colour of the tiles.
- **Unknown's arena**: glowing smoke → black background.
- **Rankings**: a 3D stage → the same picture as in 1 ON 1, sharper than in tag fights, and the textured floor.

## Fighters and animations

- **Hands**: up to 41 poses → 2, open and closed `[static]`, with the four fingers in one block on 185 hands out of
  252 `[measured]`.
- **Polygons**: 863 (median) → 648 `[measured]`. 93 heads out of 126 go from 129 to 95 on average. Then triangles are
  joined two by two into one polygon, which draws the same dots; at some angles, small spots may show on King's side or
  Kuma's arms. Fights do not change `[bench]`.
- **Unknown's ghost wolf**: removed.
- **Animations**: exact, 13.75 MiB → compressed, 1.42 MiB at the strongest setting. All 4,271 are there and the body
  moves exactly, but the limbs are slightly off. **Only this cut can change whether a hit lands**: with random button
  presses, 98.87% of 1,687 hits land on the same frame, and 25 attacks out of 2,928 (1 in 117) hit instead of missing
  or the reverse `[measured]`. Good players, who use the full range of their attacks, may see more `[estimate]`.
- **Mokujin and Tetsujin**: a new style each time they come in, tags included → one per round.
- **Unknown as the last opponent**: a new style from move to move → Jun's moves, and two styles drawn for the fight
  among 22, between which she changes. With one team out of 8, the memory leaves room for one style, or none
  `[measured]`. Only this version lets you pick her, with one style per round.

## Speed and controls

- **Speed**: 99.9% `[measured]` → 97 to 100%, or 58 to 60 frames a second on average, in ten fights on a PSone. In
  eight of them no second went below 55 frames; the slowest one was at 54 (against Michelle and Eddy) and at 51
  (against Ganryu and Roger) in the two others `[console]`. On the emulator, 99 to 100% in a whole ARCADE game, with 92% in its slowest
  second, and 98.6% in VS BATTLE `[bench]`. The game slows down, it does not skip.
- **Delay from button to picture**, without the television: 35 ms `[static]` → 42 ms, in version 1.0.0 `[bench]`.
- **Ports without a pad**: read at every frame → every other frame `[static]`.

## Sound and music

- **Effects and voices**: full samples → half the size of normal PS1 sound, so rougher. The few voices above 11.5 kHz
  come down to it `[static]`.
- **Sounds that start together**: all in the same frame → two at most, the next ones 1/60 s later `[static]`.
- **Fight music**: endless → 3 to 5 minutes, a short silence, then again `[measured]`.
- **Music during loading**: plays on → stops, then resumes from the same place.

## Heavy teams

The animations of the four fighters come first in memory. When they take too much, the sound gets a lower sample rate
(duller, down to 20%); past a limit, the stage goes too, and only the floor is lit around the fighters. All figures
are `[estimate]`.

- **Arcade teams**: 96% keep the full rate, 0.4% fall to 46% or less, all keep their stage.
- **King** (long chain throws): reduced in 1 match out of 4. Then Eddy (10%), Nina (9%), Lei, Gun Jack, Xiaoyu and
  Hwoarang (5 to 6%), mostly when King is there too. Without King, 99.5% keep the full rate, none falls below 74%.
- **King with Eddy**: reduced in 6 matches out of 7, to 46% or less in 1 out of 4.
- **Dr. Bosconovitch with Gon**, both added here: reduced in 4 matches out of 10. If King is there too: always reduced,
  and no stage in 1 match out of 5.
- **King with only one of these two**: reduced in 8 matches out of 10, no stage in 1 out of 90.

## Loading

None on the arcade, nor for tags here. Times are those of the emulator `[bench]` unless marked: a real console takes
longer.

- **Character select**: 3 to 4 s before it. No fighters in 3D, only portraits: each move would load for 1 s.
- **Fights**: about 18 s before each `[console]`, 15 s on the emulator; demonstrations load too.
- **New style** of Mokujin, Tetsujin or a player's Unknown: a pause between rounds.
- **During a round**: short stops on some filmed throws, only with King and Dr. Bosconovitch or Gon: 1 team out of 30
  with the three of them, 1 out of 600 with King and one of the two `[estimate]`.
- **Intro videos**: about half of the pictures have a small loss `[measured]`.

## Arcade cabinet

- **Settings, records, rankings**: always kept → saved on a memory card when the title screen returns, lost without a
  card or if you turn off earlier.
- **Characters unlocked over time**: all open from the start.
- **Test mode, coin settings and counters** → free play and a service menu (options, sound, display and controller
  tests).

## VS BATTLE

This mode is not on the arcade: arrows go from the PS2 version to this one. Nothing is taken from the PS2.

- **Selection**: fighters in 3D → portraits, on the title logo behind a blue glass.
- **Arenas**: 20 → the 15 of the arcade, and RANDOM. In 1 ON 1 VS, the same mode with one fighter each, they are the sharper ones of
  1 ON 1.
- **Heavy teams**: the rules above apply. King with Eddy against Dr. Bosconovitch with Gon is played without a stage `[bench]`.

**Kept in full**: arcade characters, costumes, moves, damage, 15 arenas, all music tracks, all other sounds and
voices, camera shots.

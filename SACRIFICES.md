# What the PS1 version gives up

The arcade board has a faster processor (50 MHz against 33.87), twice the memory, and reads its ROM even during a
fight. A CD is too slow for that: a fight must be in memory before it starts.

Arrows go from the arcade to this version. `[measured]`: on the game data, or in MAME; `[bench]`: in DuckStation at
PS1 speed; `[console]`: on one match filmed on a real PS1; `[static]`: read in the code; `[estimate]`: calculated on
random teams.

Everything here is known: please do not report it as a bug. If you know how to bring something back, see
[Help make fewer sacrifices](README.md#help-make-fewer-sacrifices).

A real console is slower than the emulator. The credits of this version have not been seen on one: an earlier version
froze there at their first replay, cause not proven.

## Picture

- **Fights**: 512 × 240 → 368 × 240 stretched to 4:3, life bars included. Menus stay at 512 `[static]`.
- **Hit sparks and impacts** in fights: 64 × 64 images → 32 × 32 `[static]`.
- **Outside fights**: full textures → half size for 3D objects, the moving background of the character select and the
  picture behind the credits `[static]`.

## Stages (numbered 0 to 14, as in the game)

- **Scenery**: 3D objects → one blurrier picture on a box around the arena, so near and far objects no longer slide
  past each other. Least faithful: 11 (the ring), with jagged ropes; 3, 7, 9 and 12 can shimmer in slow turns
  `[measured]`.
- **Movement**: Ferris wheel and signs (3), flames (6), moving textures (7) → all still.
- **Effects**: snow (2), storm, thunder and lightning (4), ring floor effect (11) → none.
- **Floor**: 64 × 64 tiles → 32 × 32 in stage 2, and 2 tiles out of 9 at half height in stages 3, 4, 6, 10, 13 and 14
  `[measured]`. The far edge is nearer in wide views.
- **Unknown's arena**: glowing smoke → black background.
- **Rankings, credits replays, other scenes**: a stage → a plain checkerboard floor.

## Fighters and animations

- **Hands**: up to 41 poses → 2, open and closed `[static]`, with the four fingers in one block on 185 hands out of
  252 `[measured]`.
- **Polygons**: 863 (median) → 787. 93 heads out of 126 go from 129 to 95 on average `[measured]`. Fights do not
  change `[bench]`.
- **Unknown's ghost wolf**: removed.
- **Animations**: exact, 13.75 MiB → compressed, 1.42 MiB at the strongest setting. All 4,271 are there and the body
  moves exactly, but the limbs are slightly off. **Only this cut can change whether a hit lands**: with random button
  presses, 98.87% of 1,687 hits land on the same frame, and 25 attacks out of 2,928 (1 in 117) hit instead of missing
  or the reverse `[measured]`. Good players, who use the full range of their attacks, may see more `[estimate]`.
- **Mokujin and Tetsujin**: a new style each time they come in, tags included → one per round.
- **Unknown as the last opponent**: a new style from move to move → always Jun's moves. Only this version lets you
  pick her, with one style per round.

## Speed and controls

- **Speed**: 99.9% `[measured]` → about 88% on a real console `[console]`. On the emulator, 98.6% in a normal match,
  97.4% in the slowest one tried, and 0.7 point less with DualShock pads `[bench]`. The game slows down, it does not
  skip.
- **Delay from button to picture**, without the television: 35 ms `[static]` → 42 ms `[bench]`.

## Sound and music

- **Effects and voices**: full samples → half the size of normal PS1 sound, so rougher. The few voices above 11.5 kHz
  come down to it `[static]`.
- **Fight music**: endless → 3 to 5 minutes, a short silence, then again `[measured]`.
- **Music during loading**: plays on → stops, then resumes from the same place. At the character select, it stops 0.8
  s early `[bench]`.
- **Credits music**: removed, as loading the replays would keep cutting it.

## Heavy teams

The animations of the four fighters come first in memory. When they take too much, the sound gets a lower sample rate
(duller, down to 20%); past a limit, the stage goes too, and only the floor is lit around the fighters. All figures
are `[estimate]`.

- **Arcade teams**: 85% keep the full rate, 1.1% fall to 26 or 20%.
- **King** (long chain throws): reduced in 3 matches out of 4. Then Eddy (40%), Xiaoyu, Lei, Nina, Hwoarang and Jin
  (15 to 25%). Without King, 94% keep the full rate, none falls below 36%, all keep their stage.
- **King with Eddy**: always reduced, to 26% or less nearly half of the time; no stage in 1 match out of 8.
- **Dr. Bosconovitch with Gon**, both added here: no stage in 1 match out of 10, and nearly always if King is there
  too.

## Loading

None on the arcade, nor for tags here. Times are those of the emulator `[bench]` unless marked: a real console takes
longer.

- **Character select**: 3 to 4 s before it. No fighters in 3D, only portraits: each move would load for 1 s.
- **Fights**: about 18 s before each `[console]`, 15 s on the emulator; demonstrations load too.
- **New style** of Mokujin, Tetsujin or a player's Unknown: a pause between rounds.
- **During a round**: short stops on some filmed throws, in 1 team out of 500, always with King `[estimate]`, and in
  the heaviest teams with Dr. Bosconovitch and Gon.
- **Credits**: 1.5 to 3.9 s more on the champion banner, 2.6 to 3.8 s of white screen, up to 2.3 s more between
  replays.
- **Intro videos**: about half of the pictures have a small loss `[measured]`.

## Arcade cabinet

- **Settings, records, rankings**: always kept → saved on a memory card when the title screen returns, lost without a
  card or if you turn off earlier.
- **Characters unlocked over time**: all open from the start.
- **Test mode, coin settings and counters** → free play and a service menu (options, sound, display and controller
  tests).

**Kept in full**: arcade characters, costumes, moves, damage, 15 arenas, all other music, sounds and voices, camera
shots.

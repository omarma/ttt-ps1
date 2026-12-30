# Building the PS1 program

The installer does not need this: it comes with the compiled code. Build the program to change it.

## What you need

- Python 3.10 or later, on Linux, WSL or Windows. No package to install.
- GCC and the GNU binutils for `mipsel-none-elf`. GCC 15.2 is the version that gives the released program, with
  binutils 2.42 or 2.45. Another one may give larger code: the overlays and the pieces have little room left.
- The arcade ROM of Tekken Tag Tournament, as a MAME archive (`.zip`), in a version that the installer accepts. The
  data of the game and a few routines are read from it.
- The PsyQ 4.4 libraries, converted to ELF objects, from your own copy: a folder with one subfolder per library and
  one object per module (object SYS.o in folder LIBGPU, and so on).

## Building

    python3 tools/build.py --rom tektagt.zip --psyq /path/of/psyq --gcc /path/of/mipsel-none-elf-gcc

`as` and `ld` are looked for next to GCC; `--binutils /usr/bin/mipsel-linux-gnu-` takes others. The settings can
stay in a file `build.ini` at the root of the repository, which git ignores:

    rom = /path/of/tektagt.zip
    psyq = /path/of/psyq
    gcc = /path/of/mipsel-none-elf-gcc

or in the environment: `TTT_ROM`, `TTT_PSYQ`, `TTT_GCC`, `TTT_BINUTILS`. `python3 tools/build.py --help` lists every
option.

The output goes to `build/`:

| File | Content |
|---|---|
| `TTT-PS1.EXE` | the program |
| `ttt-ovl.bin` | the overlays and the pieces: the code that is not always in memory |
| `overlays.tsv` | name, offset and size of each of them in that file |
| `ttt.map` | the address of every function and variable |

## How it works

`config/ttt.ld`, the linker script, gives the order of the whole program. `tools/build.py` builds each object it
names:

- `src/`: the C files. Those of `src/data/game/` say which bytes of the ROM each table holds (`FROM_ROM`); the
  addresses in them are computed again (`tools/data_objects.py`).
- `psyq/`: the modules of the libraries, without the functions that the game does not use (`config/psyq_changes.tsv`,
  `tools/psyq_objects.py`).
- `rom/`: hand-written routines kept from the arcade program (`config/rom_routines.tsv`, `tools/arcade_program.py`).

`config/overlays.tsv` says which functions are in an overlay or in a piece, and which ones are left out
(`tools/overlays.py`):

- An overlay is the code of a screen: `ATTRACT` (movies, title, menu of the modes), `SELECT` (character select), `MENUS`
  (screen before a fight, service menu), `MATCH` (loading of a fight), `FIGHT`, `RANKS` (rankings, credits). They all
  take the same place in memory, one at a time (`src/port/ovl.c`).
- A piece is the code of a kind of fight: `ONE` (one against one), `TEAM` (two against two), `AI` (the machine as an
  opponent). `src/port/rules.c` says which mode needs which pieces, and `match_load` reads them with the fight. The code
  of a new mode goes there, so that it takes no memory in the others.
- `STYLES` is a table, not code: the styles that Unknown can take against each team (`config/unknown_styles.txt`). It
  comes from a calculation on the sizes of the moves, animations and sounds: it is no longer right if they change.

The link stops with "not enough memory left for the stack" when the program is too large: move code to an overlay,
or make it smaller.

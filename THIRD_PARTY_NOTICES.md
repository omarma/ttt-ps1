# Third-party notices

The code of this project is under PolyForm Noncommercial 1.0.0 ([LICENSE](LICENSE)). The components below keep their own licences.

## In this repository

- **MAME** (BSD-3-Clause, [licenses/MAME-BSD-3-Clause.txt](licenses/MAME-BSD-3-Clause.txt)): `installer/native/c352.c` follows its emulation of
  the C352 sound chip, copyright R. Belmont and superctr. The layout of the ROM chips in `installer/convert/rom.py` comes from its System 12
  driver, copyright smf.

## In the release archives

Under `runtime/`, unmodified:

- **CPython 3.13**, built by python-build-standalone, under the PSF License Agreement, with the libraries it bundles (Tcl/Tk, OpenSSL, SQLite,
  libffi, XZ, bzip2, zlib). Their notices are in `LICENSE.txt` beside the interpreter or in `lib/python3.13/`.
- **numpy** (BSD-3-Clause) and **wasmtime** (Apache-2.0 with LLVM exception). Their notices are in their `*.dist-info` folders.

`TTT-PS1 Setup.exe` is built from `packaging/windows/` with Clang and MinGW-w64, and holds small parts of their runtime libraries: LLVM
(Apache-2.0 with LLVM exception) and MinGW-w64 ([notices](licenses/MinGW-w64-runtime.txt)).

## Not included

- The games. The installer reads the player's own copies. `installer/data/program.patch` holds the code compiled from `src/`; the arcade's
  data and the console's library functions are only named by their place in the player's ROM.
- PsyQ, Sony's development kit. It is only needed to build the program again, and must be supplied by whoever does so.

Tekken, Tekken Tag Tournament and Tekken 3 are trademarks of Bandai Namco Entertainment Inc. PlayStation is a trademark of Sony Interactive
Entertainment Inc. This project is not affiliated with either.

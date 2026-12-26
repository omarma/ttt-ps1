#!/usr/bin/env python3
"""Compiles the C helpers of this folder into native.wasm, the one file that every system runs.

    python installer/native/build.py [path of clang]

Needed only after a change to a .c file here (or to src/port/anim_curves.h). Clang 15 or later, with its wasm-ld."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
FLAGS = ["--target=wasm32", "-O2", "-ffreestanding", "-mbulk-memory", "-ffp-contract=off", "-nostdlib", "-Wall", "-Wextra",
         "-Wl,--no-entry", "-Wl,--strip-all"]


def main():
    clang = sys.argv[1] if len(sys.argv) > 1 else shutil.which("clang")
    if not clang:
        sys.exit("clang not found: give its path.")
    new = HERE / "native.wasm.new"
    subprocess.run([clang, *FLAGS, "-I", str(HERE), "-I", str(HERE.parents[1] / "src" / "port"), "-o", str(new),
                    *map(str, sorted(HERE.glob("*.c")))], check=True)
    os.replace(new, HERE / "native.wasm")
    print(f"native.wasm: {(HERE / 'native.wasm').stat().st_size} bytes")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Builds the PS1 program from its sources, the arcade program and the PsyQ 4.4 libraries.

    python3 tools/build.py --rom ROM --psyq FOLDER [--gcc PATH] [--binutils PREFIX]

Written in the output folder: TTT-PS1.EXE, ttt-ovl.bin (the overlays and the pieces of the modes, each one starts on a
sector), overlays.tsv (their names, offsets and sizes in that file) and ttt.map (the address of everything).

--rom, --psyq, --gcc and --binutils can also come from the environment (TTT_ROM, TTT_PSYQ, TTT_GCC, TTT_BINUTILS), or
from the file build.ini at the root of the repository, with lines like `rom = /path/of/the/rom.zip`. The command line
comes first, then the environment. See docs/building.md.
"""
import argparse
import concurrent.futures
import glob
import os
import re
import shutil
import struct
import subprocess
import sys

import arcade_program
import data_objects
import overlays
import psyq_objects
from elf32 import Elf

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONFIG = os.path.join(ROOT, "config")
SYMBOLS = os.path.join(ROOT, "installer/data/symbols.txt")
SETTINGS = {
    "rom": (None, "the arcade ROM of Tekken Tag Tournament, as a MAME archive (.zip); or a folder where the installer "
                  "has already put game.bin, the program that it holds"),
    "psyq": (None, "folder with the objects of the PsyQ 4.4 libraries: LIBGPU/SYS.o, LIBC2/PRINTF.o..."),
    "gcc": ("mipsel-none-elf-gcc", "GCC for mipsel-none-elf"),
    "binutils": (None, "what comes before `as` and `ld` in the names of the GNU binutils (default: the name of GCC "
                       "without its last three letters)"),
}
LOAD_ADDRESS = 0x80010000
STACK_TOP = 0x801FFFF0

ASSEMBLER = ["-EL", "-march=r3000", "-mtune=r3000", "-no-pad-sections", "-G0", "-msoft-float"]
MACHINE = ["-msoft-float", "-G0", "-fno-pic", "-mno-abicalls", "-march=r3000", "-mabi=32"]
COMPILER = [
    "-S", "-nostdinc", "-std=gnu17", "-w", "-fpermissive", *MACHINE, "-mno-check-zero-division",
    # The game's code relies on these: signed overflows, pointers of other types, the null page, objects in their order
    "-fwrapv", "-fno-strict-aliasing", "-fno-delete-null-pointer-checks", "-fno-toplevel-reorder",
    "-fno-reorder-functions", "-fno-merge-constants", "-fcommon", "-fno-ipa-icf",
    # There is no C library behind it
    "-fno-stack-protector", "-fno-tree-loop-distribute-patterns",
    "-DPORT_PS1", "-DPORT_NO_STAGE"]        # printed scenery: without what only the arcade's 3D scenery needs
DATA = ["-O2", "-fno-common", "-fno-zero-initialized-in-bss"]
# Code that runs for every fighter, polygon or picture: for speed. The rest is for size.
FAST_UNITS = {
    "characters/8010D6D8", "characters/80105B34", "characters/80108208", "stage/80153738",
    "port/anims_curves", "port/flat_floor", "port/menus", "port/moves_set", "port/movie", "port/ot"}
# Library functions whose calls go through src/port/frame_queue.c (__wrap_NAME) first
WRAPPED = ["LoadImage", "MoveImage", "ClearImage", "ClearImage2", "memcpy", "PutDispEnv"]

# Size of the linker's table of names. The variables of a file are placed in the order of that table: its size is fixed
# for the same sources to give the same program whatever the linker.
HASH_SIZE = 16381


def main():
    Build(read_settings()).run()


def read_settings():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for name, (default, text) in SETTINGS.items():
        parser.add_argument(f"--{name}", help=text + (f" (default: {default})" if default else ""))
    parser.add_argument("--source", default=os.path.join(ROOT, "src"), help="folder of the C sources (default: src)")
    parser.add_argument("--output", default=os.path.join(ROOT, "build"), help="output folder (default: build)")
    parser.add_argument("--jobs", type=int, default=min(8, os.cpu_count() or 1), help="files compiled at once")
    options = parser.parse_args()
    saved = {}
    path = os.path.join(ROOT, "build.ini")
    if os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            saved = dict(re.findall(r"^\s*(\w+)\s*=\s*(.*?)\s*$", f.read(), re.M))
    for name, (default, _) in SETTINGS.items():
        value = getattr(options, name) or os.environ.get(f"TTT_{name.upper()}") or saved.get(name) or default
        setattr(options, name, value and os.path.expanduser(value))
    options.binutils = options.binutils or re.sub(r"gcc(\.exe)?$", "", options.gcc)
    for name in ("rom", "psyq"):
        if not getattr(options, name):
            parser.error(f"--{name} is not set ({SETTINGS[name][1]})")
    for tool in (options.gcc, options.binutils + "as", options.binutils + "ld"):
        if not shutil.which(tool):
            parser.error(f"{tool} not found: see --gcc and --binutils")
    # They run in the output folder
    options.gcc = os.path.abspath(shutil.which(options.gcc))
    if os.path.dirname(options.binutils):
        options.binutils = os.path.join(os.path.abspath(os.path.dirname(options.binutils)),
                                        os.path.basename(options.binutils))
    return options


class Build:
    def __init__(self, options):
        self.options = options
        self.out = os.path.abspath(options.output)
        self.source = os.path.abspath(options.source)
        with open(os.path.join(CONFIG, "ttt.ld"), encoding="utf-8") as f:
            self.script = f.read()
        self.program = arcade_program.ArcadeProgram(options.rom, SYMBOLS)
        self.routines = arcade_program.read_routines(os.path.join(CONFIG, "rom_routines.tsv"))
        self.data = data_objects.DataObjects(self.program, os.path.join(self.source, "data/game"))
        self.plan = overlays.Plan(os.path.join(CONFIG, "overlays.tsv"))
        self.library_changes = psyq_objects.read_changes(os.path.join(CONFIG, "psyq_changes.tsv"))

    def run(self):
        # The linker script names every object, in the order of the program: X.o comes from src/X.c, from the library
        # module X or from the routine X of the arcade program.
        statements = re.sub(r"^\s*/\*.*?\*/", "", self.script, flags=re.M | re.S)
        placed = dict.fromkeys(re.findall(r"\b((?:src|psyq|rom)/[\w/]+)\.o\b", statements))
        port = sorted(os.path.relpath(p, self.source)[:-2].replace(os.sep, "/")
                      for p in glob.glob(os.path.join(self.source, "port/*.c")))
        units = [n[4:] for n in placed if n.startswith("src/") and not n.startswith("src/port/")]
        units.sort(key=os.path.basename)        # by address in the arcade program: the order of the overlays
        units += port
        for name, routine in self.routines.items():         # the C files include some of them: INCLUDE_ASM(name)
            self.write(f"rom/{name}.s", self.program.routine(name, *routine))
        jobs = [(self.compile, unit) for unit in units]
        jobs += [(self.assemble, n) for n in placed if n.startswith("rom/")]
        jobs += [(self.assemble_library_module, n) for n in placed if n.startswith("psyq/")]
        with concurrent.futures.ThreadPoolExecutor(self.options.jobs) as pool:
            try:
                objects = list(pool.map(lambda job: job[0](job[1]), jobs))
            except BaseException:
                pool.shutdown(cancel_futures=True)
                raise
        self.plan.check()
        stubs = self.plan.stubs([Elf(self.path(o)) for o in objects])
        objects.append(self.assemble("start", "\t.set noreorder\n\tj __SN_ENTRY_POINT\n\tnop\n"))
        objects.append(self.assemble("overlay_stubs", stubs))
        self.link(objects)

    def path(self, name):
        path = os.path.join(self.out, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        return path

    def write(self, name, content):
        with open(self.path(name), "wb") as f:
            f.write(content.encode() if isinstance(content, str) else content)

    def command(self, *arguments):
        """Runs a program in the output folder, where the paths are short and relative."""
        r = subprocess.run(arguments, cwd=self.out, capture_output=True, text=True, encoding="utf-8", errors="replace",
                           stdin=subprocess.DEVNULL)
        if r.returncode:
            program = os.path.basename(arguments[0])
            raise SystemExit(f"{program} failed: {arguments[-1]}\n{r.stdout[-4000:]}{r.stderr[-8000:]}")
        return r.stdout

    def compile(self, unit):
        source = os.path.join(self.source, unit + ".c")
        flags = ["-O2" if unit in FAST_UNITS else "-Os"]
        if unit.startswith("data/"):
            flags = DATA
            with open(source, encoding="utf-8") as f:
                self.write(f"src/{unit}.c", self.data.c_source(f.read()))
            source = self.path(f"src/{unit}.c")
        includes = [f"-I{self.relative(os.path.join(self.source, d))}" for d in ("", "include", "port", "data")]
        text = self.command(self.options.gcc, *COMPILER, *flags, *includes, "-o", "-", self.relative(source))
        text = overlays.name_jump_tables(overlays.clean(text))
        if unit.startswith("port/"):
            text = overlays.without_copies(text)
        if not unit.startswith(("data/", "port/")):
            text = self.plan.arrange(text)
        return self.assemble(f"src/{unit}", text)

    def assemble_library_module(self, name):
        module = name.removeprefix("psyq/")
        sections = re.findall(rf"\b{name}\.o\((\.\w+)\)", self.script)
        changes = self.library_changes.get(module, psyq_objects.Changes())
        path = os.path.join(self.options.psyq, module + ".o")
        return self.assemble(name, psyq_objects.source(path, sections, changes))

    def assemble(self, name, text=None):
        if text:
            self.write(f"{name}.s", text)
        self.command(self.options.binutils + "as", *ASSEMBLER, "-I.", "-o", f"{name}.o", f"{name}.s")
        return f"{name}.o"

    def relative(self, path):
        try:
            return os.path.relpath(path, self.out).replace(os.sep, "/")
        except ValueError:          # another drive of Windows
            return path

    def link(self, objects):
        self.write("removed.ld", "".join(f"{name} = port_removed;\n" for name in sorted(self.plan.removed)))
        self.write("ttt.ld", self.script)
        self.write("objects.txt", "\n".join(objects))
        # The objects come before the script, or its wildcards would take first the ones that it names elsewhere
        self.command(self.options.binutils + "ld", "-EL", f"--hash-size={HASH_SIZE}",
                     *(f"--wrap={name}" for name in WRAPPED), "@objects.txt", "-T", "ttt.ld",
                     "-Map", "ttt.map", "-o", "ttt.elf")
        elf = Elf(self.path("ttt.elf"))
        symbols = {s.name: s.value for s in elf.symbols}
        # The image goes on to the end of the variables: the loader clears them
        image = elf.section(".main").data
        image += bytes(symbols["bss_END"] - LOAD_ADDRESS - len(image))
        self.write("TTT-PS1.EXE", ps_x_exe(image))
        pack, rows = b"", ["overlay\toffset\tsize\n"]
        content = [(f"ovl_{name}", elf.section(f".ovl_{name}").data) for name in self.plan.overlays]
        content += [(f"rules_{name}", elf.section(f".rules_{name}").data) for name in self.plan.pieces]
        content += [(f"rules_{name}", data) for name, data in self.plan.rows.items()]
        for name, data in content:
            assert symbols[f"{name}_offset"] == len(pack) and symbols.get(f"{name}_size", len(data)) == len(data)
            rows.append(f"{name.partition('_')[2]}\t{len(pack):#x}\t{len(data):#x}\n")
            pack += data + bytes(-len(data) % overlays.SECTOR)
        self.write("ttt-ovl.bin", pack)
        self.write("overlays.tsv", "".join(rows))
        free = symbols["stack_BOTTOM"] - symbols["bss_END"]
        print(f"{self.path('TTT-PS1.EXE')}: {len(image)} bytes, {free} free below the stack")
        print(f"{self.path('ttt-ovl.bin')}: {len(rows) - 1} pieces, {len(pack)} bytes")


def ps_x_exe(image):
    """The PS1's format of programs: a header of one sector, then the image."""
    image += bytes(-len(image) % overlays.SECTOR)
    header = bytearray(overlays.SECTOR)
    header[:8] = b"PS-X EXE"
    struct.pack_into("<I", header, 0x10, LOAD_ADDRESS)                  # first instruction
    struct.pack_into("<II", header, 0x18, LOAD_ADDRESS, len(image))
    struct.pack_into("<I", header, 0x30, STACK_TOP)
    region = b"Sony Computer Entertainment Inc. for North America area"
    header[0x4C:0x4C + len(region)] = region
    return bytes(header) + image


if __name__ == "__main__":
    sys.exit(main())

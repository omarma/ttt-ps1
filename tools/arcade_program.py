"""The arcade program that the ROM holds (game.bin), the names of its functions and variables, and the few hand-written
routines that the PS1 version keeps as they are: their code is read from it when the PS1 program is built."""
import hashlib
import os
import re
import struct
import sys

import mips

START = 0x80010000              # where the arcade program is loaded
CHIPS = 0x1FC00000              # where the board sees the program chips
SHA1 = "966afeaffacce5e44f1effb77eb598bd814f476a"
END_OF_CODE = 0x801933D4        # first address after its last function
SYMBOL = re.compile(r"^(\w+) = 0x([0-9A-F]+);", re.M)


def read_game(rom):
    """The content of game.bin: from the folder where the installer has put it, or from the ROM (a .zip)."""
    if os.path.isdir(rom):
        path = os.path.join(rom, "game.bin")
        if not os.path.exists(path):
            raise SystemExit(f"{path} not found")
        with open(path, "rb") as f:
            return f.read()
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "installer"))
    from convert import inputs, rom as converter
    try:
        chips = converter.image(inputs.check_arcade(rom), "maincpu.bin")
    except inputs.WrongFile as e:
        raise SystemExit(str(e))
    source, = struct.unpack_from("<I", chips, converter.BOOT_HEADER + 4)
    return converter.unpack(chips, source - CHIPS)


class ArcadeProgram:
    def __init__(self, rom, symbols_path):
        self.data = read_game(rom)
        if hashlib.sha1(self.data).hexdigest() != SHA1:
            raise SystemExit(f"{rom}: not the program of the expected version")
        self.start, self.end = START, START + len(self.data)
        with open(symbols_path, encoding="utf-8") as f:
            self.names = {int(address, 16): name for name, address in SYMBOL.findall(f.read())}

    def bytes(self, address, size):
        return self.data[address - START:address - START + size]

    def word(self, address):
        return struct.unpack_from("<I", self.data, address - START)[0]

    def name(self, address):
        """Symbol at this address; one without a name is called after its address."""
        prefix = "func" if 0x800F8E38 <= address < END_OF_CODE else "D"
        return self.names.get(address, f"{prefix}_{address:08X}")

    def routine(self, name, address, size, relocated):
        """Assembler source of a routine; relocated: {address of an instruction: symbol whose address it holds}."""
        out = [mips.HEADER, f"\t.globl {name}\n{name}:\n"]
        for a in range(address, address + size, 4):
            word = self.word(a)
            if a in relocated:
                out.append(mips.relocated(word, relocated[a]))
            elif mips.is_jump(word):
                target = a & 0xF0000000 | (word & 0x3FFFFFF) << 2
                inside = address <= target < address + size
                out.append(mips.relocated(word, f"{name} + {target - address}" if inside else self.name(target)))
            else:
                out.append(mips.raw(word))
        return "".join(out)


def read_routines(path):
    """{name: (address, size, relocated)} from config/rom_routines.tsv."""
    routines = {}
    with open(path, encoding="utf-8") as f:
        for line in f:
            if line.strip() and not line.startswith("#"):
                name, address, size, *relocated = line.split()
                relocated = dict(r.split("=") for r in relocated)
                routines[name] = int(address, 16), int(size, 16), {int(a, 16): s for a, s in relocated.items()}
    return routines

"""The data of the arcade program, in the C files src/data/game/SEGMENT_ADDRESS.c. An object whose value is in the ROM
is written there

    u16 table[4] = FROM_ROM(0x80010000, 8);

(address, size in bytes). Before the compiler runs, `c_source` replaces the definition by a declaration and by the bytes
of the arcade program as assembler data. In an object made of words (32-bit integers, pointers, structures), a word that
is the address of something in the program becomes a reference to it: nothing in the PS1 program stays where it was.
"""
import bisect
import glob
import os
import re

DEFINITION = re.compile(r"^(\S.*?\b(\w+)(?:\[\w+\])*) = FROM_ROM\((0x[0-9A-F]+), (\w+)\);\n", re.M)
PATCH = re.compile(r"^PATCH(8|32)\((0x[0-9A-F]+), (\w+)\);\n", re.M)
NO_POINTERS = re.compile(r"(?:const )?(?:char|[us]8|[us]16|Cancel) \w")   # types without a field for an address


class DataObjects:
    def __init__(self, program, folder):
        self.program = program
        self.objects = []       # (address, size, name) of every FROM_ROM object, in order
        self.patches = {}       # address -> text of the value that replaces the arcade's
        for path in sorted(glob.glob(os.path.join(folder, "*.c"))):
            with open(path, encoding="utf-8") as f:
                text = f.read()
            self.objects += [(int(a, 16), int(n, 0), name) for _, name, a, n in DEFINITION.findall(text)]
            self.patches |= {int(a, 16): value for _, a, value in PATCH.findall(text)}
        self.objects.sort()

    def c_source(self, text):
        return PATCH.sub("", DEFINITION.sub(self._define, text))

    def _define(self, m):
        declaration, name, address, size = m[1], m[2], int(m[3], 16), int(m[4], 0)
        alignment = 2 if address % 4 == 0 else address % 2 ^ 1
        lines = [".data", f".align {alignment}", f".globl {name}", f"{name}:"]
        pointers = not NO_POINTERS.match(declaration)
        a, end = address, address + size
        while a < end:
            if a % 4 == 0 and a + 4 <= end and not any(a + k in self.patches for k in (1, 2, 3)):
                value = self.patches.get(a) or pointers and self._reference(self.program.word(a))
                lines.append(f".word {value or hex(self.program.word(a))}")
                a += 4
            else:
                lines.append(f".byte {self.patches.get(a, self.program.bytes(a, 1)[0])}")
                a += 1
        body = "\n".join(f'    "{line}\\n"' for line in lines)
        return (f"extern {declaration};\n"
                f'_Static_assert(sizeof({name}) == {size}, "{name}: not the size of the arcade object");\n'
                f"__asm__(\n{body});\n")

    def _reference(self, value):
        """Text of the reference that this word is, or None if it is a plain number."""
        if value % 4 or not self.program.start <= value < self.program.end:
            return None
        i = bisect.bisect_right(self.objects, (value, 1 << 32)) - 1
        address, size, name = self.objects[i]
        if value < address + size:
            return f"{name} + {value - address}" if value > address else name
        return self.program.name(value)

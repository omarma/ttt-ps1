"""Reader for ELF32 little-endian files: sections, symbols and REL relocations, what the MIPS objects and the linked
program of this build need."""
import struct
from dataclasses import dataclass, field

R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16 = 2, 4, 5, 6
STB_GLOBAL, STB_WEAK = 1, 2
SHT_SYMTAB, SHT_NOBITS, SHT_REL = 2, 8, 9


@dataclass
class Section:
    name: str
    index: int
    type: int
    size: int
    data: bytes
    link: int
    info: int
    relocations: list = field(default_factory=list)


@dataclass
class Symbol:
    name: str
    value: int
    binding: int
    section: int            # index of its section, 0 when it is defined elsewhere


@dataclass
class Relocation:
    offset: int
    type: int
    symbol: Symbol


class Elf:
    def __init__(self, path):
        with open(path, "rb") as f:
            data = f.read()
        if data[:6] != b"\x7fELF\x01\x01":
            raise ValueError(f"{path}: not an ELF32 little-endian file")
        table, = struct.unpack_from("<I", data, 32)
        entry_size, count, names_index = struct.unpack_from("<HHH", data, 46)
        headers = [struct.unpack_from("<10I", data, table + i * entry_size) for i in range(count)]
        names = data[headers[names_index][4]:]
        self.sections = [
            Section(_string(names, name), i, kind, size, b"" if kind == SHT_NOBITS else data[offset:offset + size],
                    link, info)
            for i, (name, kind, _, _, offset, size, link, info, _, _) in enumerate(headers)]
        self.symbols = []
        for s in self.sections:
            if s.type == SHT_SYMTAB:
                strings = self.sections[s.link].data
                for name, value, _, info, _, section in struct.iter_unpack("<IIIBBH", s.data):
                    self.symbols.append(Symbol(_string(strings, name), value, info >> 4, section))
        for s in self.sections:
            if s.type == SHT_REL:
                self.sections[s.info].relocations += [
                    Relocation(offset, info & 0xFF, self.symbols[info >> 8])
                    for offset, info in struct.iter_unpack("<II", s.data)]

    def section(self, name):
        return next((s for s in self.sections if s.name == name), None)

    def undefined(self, left_out=".not_linked"):
        """Names that the object uses and does not define, outside the sections that are left out."""
        return {r.symbol.name for s in self.sections if not s.name.startswith(left_out)
                for r in s.relocations if r.symbol.section == 0}


def _string(table, offset):
    return table[offset:table.index(b"\0", offset)].decode("latin-1")

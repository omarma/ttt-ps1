"""Reads the program and the archive files of the arcade game (maincpu.bin and bankedroms.bin of the work folder).

The program is packed in maincpu.bin and runs at 0x80010000. Its header, at 0x2400C: packing (2), source (0x1FC00000 =
start of the ROM), destination. Its 37 archives are listed at 0x80195E38 as pairs (list of headers, number of headers).
A header is a u32 n, then n pairs (offset from the header, size); the game numbers the files of an archive's headers one
after another. ROM addresses below 0x3800000 are in bankedroms.bin, those from 0x4000000 in maincpu.bin. The files of
archives 2 to 20 are packed one by one, like the program."""
import struct

from .paths import work

LOAD, BOOT_HEADER, BOOT_ROM = 0x80010000, 0x2400C, 0x1FC00000
ARCHIVES, PACKED, PROGRAM_ROM = 0x80195E38, range(2, 21), 0x4000000


def unpack(data, at=0):
    """The arcade's packed files: a byte of flags read from bit 0, whose highest 1 only marks the end; 0 ends the data.
    Flag 1: a plain byte. Flag 0: a copy, in two bytes: 5 bits of length (0 = 32), 11 bits of distance (0 = 2048)."""
    out = bytearray()
    while flags := data[at]:
        at += 1
        while flags >= 2:
            if flags & 1:
                out.append(data[at])
                at += 1
            else:
                word = data[at] << 8 | data[at + 1]
                at += 2
                distance, length = word & 0x7FF or 0x800, word >> 11 or 32
                piece = out[-distance:][:length]
                out += (piece * (length // distance + 1))[:length]      # a copy may overlap what it writes
            flags >>= 1
    return bytes(out)


class Arcade:
    """The unpacked program, and the archive files, unpacked when first asked for."""

    def __init__(self):
        self.bank, self.chips, self._files = work("bankedroms.bin").read_bytes(), work("maincpu.bin").read_bytes(), {}
        mode, source, destination = struct.unpack_from("<3I", self.chips, BOOT_HEADER)
        assert (mode, destination) == (2, LOAD), "unexpected program header"
        self.program = unpack(self.chips, source - BOOT_ROM)

    def rom(self, address, size):
        if address + size <= len(self.bank):
            return self.bank[address:address + size]
        assert PROGRAM_ROM <= address <= PROGRAM_ROM + len(self.chips) - size, hex(address)
        return self.chips[address - PROGRAM_ROM:][:size]

    def bytes_at(self, address, count):
        return self.program[address - LOAD:address - LOAD + count]

    def values(self, address, count, kind="I"):
        """`count` little-endian numbers of the program (kind: a letter of the struct module)."""
        return struct.unpack_from(f"<{count}{kind}", self.program, address - LOAD)

    def file(self, archive, number):
        return self.files(archive)[number]

    def files(self, archive):
        if archive not in self._files:
            out = self._files[archive] = []
            heads, count = self.values(ARCHIVES + 8 * archive, 2)
            for head in self.values(heads, count):
                count, = struct.unpack("<I", self.rom(head, 4))
                table = struct.unpack(f"<{2 * count}I", self.rom(head + 4, 8 * count))
                for offset, size in zip(table[::2], table[1::2]):
                    data = self.rom(head + offset, size)
                    out.append(unpack(data) if archive in PACKED and data else data)
        return self._files[archive]

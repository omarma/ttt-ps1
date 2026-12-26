"""Reads the chips of the arcade board (a MAME archive) and lays their content out as the board sees it.

Files written in the work folder:
    maincpu.bin      program chips, 4 MB
    bankedroms.bin   data chips, 56 MB
    game.bin         the game's program, unpacked from maincpu.bin (loaded at 80010000)
    TTT.EXE          the same behind a PS-X EXE header
    h8.bin           program of the sound processor, 512 KB
    wave.bin         sound samples, 16 MB
"""
import struct

from . import inputs
from .paths import work

# image -> its size and its chips: name in MAME's `tektagt`, place of the first byte, bytes in a row, step to the next ones
IMAGES = {
    "maincpu.bin": (0x400000, [("teg2verc1.2e", 0, 1, 2), ("teg2verc1.2j", 1, 1, 2)]),
    "bankedroms.bin": (0x3800000, [
        ("teg1_rom0e.ic9", 0x0000000, 2, 4), ("teg1_rom0o.ic13", 0x0000002, 2, 4),
        ("teg1_rom1e.ic10", 0x1000000, 2, 4), ("teg1_rom1o.ic14", 0x1000002, 2, 4),
        ("teg1_rom2e.ic11", 0x2000000, 2, 4), ("teg1_rom2o.ic15", 0x2000002, 2, 4),
        ("flel.ic4", 0x3000000, 1, 4), ("fleu.ic5", 0x3000001, 1, 4),
        ("flol.ic6", 0x3000002, 1, 4), ("flou.ic7", 0x3000003, 1, 4)]),
    "wave.bin": (0x1000000, [("teg1_wave0.ic1", 0, 1, 1), ("teg1_wave1.ic12", 0x800000, 1, 1)]),
}
LOAD = 0x80010000
BOOT_HEADER = 0x2400C           # in maincpu.bin: mode (2 = packed), source, destination, size, entry point


def image(archive, name):
    size, chips = IMAGES[name]
    out = bytearray(size)
    for chip, first, width, step in chips:
        data = archive.read(chip)
        end = first + len(data) // width * step
        for k in range(width):
            out[first + k:end:step] = data[k::width]
    return bytes(out)


def unpack(data, place):
    """The LZ format of the boot program: a byte of flags read from its low bit, its highest 1 marks the end; 1 = one byte
    as it is, 0 = two bytes: 5 bits of length (0 = 32), 11 bits of distance (0 = 2,048). A byte of flags 0 ends the data."""
    out = bytearray()
    while flags := data[place]:
        place += 1
        while flags >= 2:
            if flags & 1:
                out.append(data[place])
                place += 1
            else:
                word = data[place] << 8 | data[place + 1]
                place += 2
                distance = word & 0x7FF or 0x800
                for _ in range(word >> 11 or 32):
                    out.append(out[-distance])
            flags >>= 1
    return bytes(out)


def main():
    archive = inputs.check_arcade(work("tektagt.txt").read_text(encoding="utf-8").strip())
    for name in IMAGES:
        data = image(archive, name)
        work(name).write_bytes(data)
        if name == "maincpu.bin":
            mode, source, destination, _, entry = struct.unpack_from("<5I", data, BOOT_HEADER)
            assert (mode, destination, entry) == (2, LOAD, LOAD)
            game = unpack(data, source - 0x1FC00000)
            work("game.bin").write_bytes(game)
            game += bytes(-len(game) % 2048)
            head = bytearray(2048)
            head[:8] = b"PS-X EXE"
            struct.pack_into("<I", head, 0x10, LOAD)
            struct.pack_into("<2I", head, 0x18, LOAD, len(game))
            work("TTT.EXE").write_bytes(head + game)
    data = archive.read("teg1.11s")                     # 16-bit words, high byte first
    swapped = bytearray(len(data))
    swapped[0::2], swapped[1::2] = data[1::2], data[0::2]
    work("h8.bin").write_bytes(swapped)
    print(f"arcade ROM: {archive.version}")


if __name__ == "__main__":
    main()

"""Textured floors of the 15 stages, ready for the video memory of the PS1 (first part of ttt-floors.bin).

A floor of the arcade is a grid of 14 or 15 cells a side that repeats without end. Its tiles are 64 x 64 texels in
4 bits: 1 to 9 a stage, 25 for the snow. They go in two parts of video memory that nothing uses during a match (screen
368 wide):
    (368, 0)    16 words x 448 lines   7 whole tiles, or 28 at quarter size
    (368, 448)  16 words x  32 lines   the palettes, one a line
    (784, 224) 112 words x  32 lines   7 tiles of half height
A stage with more than 7 tiles gets the least used ones at half height; beyond 14, all of them go to quarter size.

File: 15 blocks of BLOCK bytes (little-endian integers); stages.py appends the printed scenery after them.
    0x000 u8[225]    kind of each cell (15 a row)
    0x0E1 u8         columns; 0x0E2 rows; 0x0E3 lighting (0 haze, 2 light in the middle of the fighters)
    0x0E4 s16        side of a cell; 0x0E6 u16 number of kinds; 0x0E8 u8[3] mean colour
    0x0EB u8         1 if the palettes pulse: the order of the 64 frames is then at 0x30C
    0x0EC u8[256]    lighting by distance
    0x1EC u32[40][3] a kind of cell: {palette | uv0, page | uv1, uv3 | uv2}
    0x400 u16[32][16] palettes; 0x800 strip of 16 x 448 words; 0x4000 strip of 112 x 32 words
"""
import struct
from collections import Counter

from .models import archive_entries, exe_offset
from .paths import work
from .symbols import address

BLOCK = 0x6000              # 12 sectors
STAGES = 15
MAX_KINDS = 40
# Side of a cell, in place of 1,000 to 1,500: as Tekken 3 on PS1, so that the tiles the console can draw reach the wall in
# a wide view. The wall of stage 7 is farther.
SIDE, SIDE_FAR = 1800, {7: 2200}
FLOORS = 0x8001A240         # 8 bytes a stage; the second word points to the floor
CELLS = 0x80195140          # 12 bytes a cell: corner of the tile, turn, page, palette
ARCHIVES = 0x80022D98       # u32 a stage: archive with the tiles
NO_ARCHIVE = 14             # this floor is in archive 6 (files 3 to 8); its colours pulse, one palette a frame
PULSE_PALETTES, PULSE_ORDER = 0x80023A10, 0x800289DC


def _corner_table():
    """Corners of a cell (shares of the tile in u and v, 0 or 1) by turn, mirror and flip, as the arcade builds them."""
    table = {}
    for turn, base in enumerate(((2, 3, 0, 1), (3, 1, 2, 0), (1, 0, 3, 2), (0, 2, 1, 3))):
        for mirror in range(2):
            for flip in range(2):
                corners = [base[i ^ (mirror | flip << 1)] for i in range(4)]
                table[turn, mirror, flip] = [(b & 1, b >> 1) for b in corners]
    return table


CORNERS = _corner_table()


def decompress(src):
    """Compressed files of the arcade: flag bytes, read from the low bit, choose a byte or a copy of 1 to 32 bytes."""
    out, i = bytearray(), 0
    while True:
        flags = src[i]
        i += 1
        if flags == 0:
            return bytes(out)
        while flags >= 2:
            if flags & 1:
                out.append(src[i])
                i += 1
            else:
                v = src[i] << 8 | src[i + 1]
                i += 2
                distance = v & 0x7FF or 0x800
                for _ in range(v >> 11 or 0x20):
                    out.append(out[-distance])
            flags >>= 1


def load_tims(vram, data):
    """Puts the TIM images of a file at their place in the video memory of the arcade (1024 x 1024 words)."""
    p = 0
    while p + 8 <= len(data) and struct.unpack_from("<I", data, p)[0] == 0x10:
        flags = struct.unpack_from("<I", data, p + 4)[0]
        p += 8
        for _ in range(1 + (flags >> 3 & 1)):
            size, x, y, w, h = struct.unpack_from("<I4H", data, p)
            for line in range(h):
                start = (y + line) * 1024 + x
                vram[start:start + w] = struct.unpack_from(f"<{w}H", data, p + 12 + line * w * 2)
            p += size & ~3


def read_tile(vram, u, v, page):
    """The 64 x 64 colour numbers of a tile."""
    px, py = (page & 15) * 64, (page >> 4 & 1) * 256 + (page >> 11 & 1) * 512
    assert page >> 7 & 3 == 0, "floor tile that is not in 4 bits"
    return [[vram[(py + v + y) * 1024 + px + (u + x) // 4] >> 4 * (u + x & 3) & 15 for x in range(64)]
            for y in range(64)]


def rgb(c):
    return c & 31, c >> 5 & 31, c >> 10 & 31


def shrink(tile, palette, w, h):
    """Mean of the texels, brought to the closest colour of the same palette (whole numbers only)."""
    step_x, step_y, out = 64 // w, 64 // h, []
    count = step_x * step_y
    colours = [[count * c for c in rgb(p)] for p in palette]
    for y in range(h):
        row = []
        for x in range(w):
            texels = [rgb(palette[tile[y * step_y + j][x * step_x + i]]) for j in range(step_y) for i in range(step_x)]
            total = [sum(t[k] for t in texels) for k in range(3)]
            row.append(min(range(16), key=lambda k: sum((a - b) ** 2 for a, b in zip(colours[k], total))))
        out.append(row)
    return out


def floor_block(exe, rom, n):
    """The block of stage n."""
    def u8(va, count):
        return exe[exe_offset(va):exe_offset(va) + count]

    def u32(va):
        return struct.unpack_from("<I", exe, exe_offset(va))[0]

    vram = [0] * (1024 * 1024)
    if n == NO_ARCHIVE:
        entries = archive_entries(exe, rom, 6)[3:9]
    else:
        entries = archive_entries(exe, rom, u32(ARCHIVES + 4 * n))[1:]
    for start, size in entries:
        load_tims(vram, decompress(rom[start:start + size]))
    pulse = []
    if n == NO_ARCHIVE:
        for i in range(32):
            c = u8(PULSE_PALETTES + 0x30 * i, 0x30)
            pulse.append([c[3 * k] | c[3 * k + 1] << 5 | c[3 * k + 2] << 10 for k in range(16)])

    floor = u32(FLOORS + 8 * n + 4)
    cells = u8(floor, 225)
    columns, rows = u8(floor + 0xE1, 2)
    side, lighting, haze = struct.unpack("<3h", u8(floor + 0xE4, 6))

    def tile_of(cell):
        """(u, v, page, palette) of the tile of a cell."""
        w0, w1 = u32(CELLS + 12 * cell), u32(CELLS + 12 * cell + 4)
        return w0 & 255, w0 >> 8 & 255, w0 >> 16 & 0x9FF, w1 >> 16

    # kinds of cells, and the different tiles by number of cells
    used = [r * 15 + c for r in range(rows) for c in range(columns)]
    kinds, tiles = {}, Counter()
    for k in used:
        kinds.setdefault(cells[k], len(kinds))
        tiles[tile_of(cells[k])] += 1
    assert len(kinds) <= MAX_KINDS and lighting in (0, 2)
    order = [t for t, _ in tiles.most_common()]
    assert len(order) <= 28
    quarter = len(order) > 14

    strip, half = [0] * (16 * 448), [0] * (112 * 32)
    palettes, places, total = [], {}, [0, 0, 0]
    for i, (u, v, page, clut) in enumerate(order):
        palette = pulse[16] if pulse else vram[(clut >> 6) * 1024 + (clut & 63) * 16:][:16]
        tile = read_tile(vram, u, v, page)
        if palette not in palettes:
            palettes.append(palette)
        if quarter:
            w, h, x, y, target, width = 32, 32, i % 2 * 8, i // 2 * 32, strip, 16
            place = 192 + i % 2 * 32, y & 255, 5 | (y >> 8) << 4
        elif i < 7:
            w, h, x, y, target, width = 64, 64, 0, i * 64, strip, 16
            place = 192, y & 255, 5 | (y >> 8) << 4
        else:
            w, h, x, y, target, width = 64, 32, (i - 7) * 16, 0, half, 112
            place = (784 + x) % 64 * 4, 224, (784 + x) // 64
        if (w, h) != (64, 64):
            tile = shrink(tile, palette, w, h)
        for j, row in enumerate(tile):
            for m in range(w // 4):
                target[(y + j) * width + x + m] = sum(row[m * 4 + k] << 4 * k for k in range(4))
            for texel in row:
                for c, value in enumerate(rgb(palette[texel])):
                    total[c] += value * tiles[order[i]] * 4096 // (w * h)
        places[order[i]] = *place, w, h, palettes.index(palette)

    # Lighting, 256 steps. Haze: by depth beyond the middle, in steps of 4 entries of the arcade's table. Light: by the
    # square of the distance to the middle, in steps of 2^20; stage 8 has half the light of the others.
    if lighting == 0:
        light = [max(0, min(0xFE, int(b * haze / 128) + 0x80)) for b in u8(address("ground_tab"), 1024)[::4]]
        near = side * 0x1A36 >> 18          # the arcade gives the same light to all that is less than a cell away
        light[:near] = [light[near]] * near
    else:
        light = [min(0xC0, 0x7A120000 // ((i << 20) + (1 << 19))) >> (n == 8) for i in range(256)]
    mean = [t * 8 // (4096 * len(used)) for t in total]

    b = bytearray(BLOCK)
    for k in used:
        b[k] = kinds[cells[k]]
    b[0xE1:0xE4] = bytes((columns, rows, lighting))
    struct.pack_into("<hH4B", b, 0xE4, SIDE_FAR.get(n, SIDE), len(kinds), *mean, 0)
    b[0xEC:0x1EC] = bytes(light)
    for cell, i in kinds.items():
        w0 = u32(CELLS + 12 * cell)
        u, v, page, w, h, p = places[tile_of(cell)]
        uv = [u + a * (w - 1) | v + c * (h - 1) << 8 for a, c in CORNERS[w0 >> 30, w0 >> 25 & 1, w0 >> 26 & 1]]
        struct.pack_into("<3I", b, 0x1EC + 12 * i, ((448 + p) << 6 | 368 >> 4) << 16 | uv[0], page << 16 | uv[1],
                         uv[3] << 16 | uv[2])
    if pulse:
        assert len(palettes) == 1 and len(kinds) <= 24
        palettes, b[0xEB] = pulse, 1
        b[0x30C:0x34C] = u8(PULSE_ORDER, 64)
    for i, palette in enumerate(palettes):
        struct.pack_into("<16H", b, 0x400 + 32 * i, *palette)
    struct.pack_into(f"<{len(strip)}H", b, 0x800, *strip)
    struct.pack_into(f"<{len(half)}H", b, 0x4000, *half)
    assert len(b) == BLOCK
    return bytes(b)


def main():
    exe = work("TTT.EXE").read_bytes()
    # the two ROMs of the arcade at their addresses: archive 6 is in the second one
    rom = work("bankedroms.bin").read_bytes().ljust(0x4000000, b"\0") + work("maincpu.bin").read_bytes()
    blocks = [floor_block(exe, rom, n) for n in range(STAGES)]
    work("ttt-floors.bin").write_bytes(b"".join(blocks))
    print(f"ttt-floors.bin: {len(blocks)} floors, {sum(map(len, blocks)) // 1024} KB")


if __name__ == "__main__":
    main()

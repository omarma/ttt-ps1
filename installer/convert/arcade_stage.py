"""Decodes a stage of the arcade game: its walls, its video memory, its far background and its floor.

Stage n (0 to 13; 14 has no walls) is the archive whose number is in the table at 0x80022D98: file 0 is the geometry,
the others are textures. Addresses in this file are those of the arcade program.

Geometry (loader 0x80150D90, builder 0x801510F0, drawing 0x80153914 and 0x801542A4):
- u32 0x41, u32 size of a tile, u32 256 tiles (16 x 16), then seven u32 per tile: offset and number of the vertices,
  two unused, offset and number of the primitives, one unused. Offsets count from byte 12.
- Vertices: x, y, z, 0 in s16, a tenth of the world's units, y down, the same origin for all tiles.
- Primitives: a u32 header, whose byte 3 is the GPU code (bit 7: with a texture window) and byte 1 + 1 the size in
  words, then the fields that KINDS places.
- The game draws the tiles by depth slot (a u8 per tile at 0x80026FF8), in two layers. In a slot the last tile and the
  last primitive are drawn first.

True Ogre in a team darkens the stage: the sky is black, all the walls take one grey, other tiles are left out."""
import struct
from dataclasses import dataclass, replace

import numpy as np

STAGE_ARCHIVES, SLOTS, TRUE_OGRE_SHADES = 0x80022D98, 0x80026FF8, 0x80022E4C

# Header: (colours, texture coordinates, vertex indices), as offsets in bytes. A textured primitive has its palette at
# +6 and its page at +10; one without colours is plain 128.
KINDS = {
    0x24000507: ((), (4, 8, 12), (0x12, 0x14, 0x16)),
    0x25010607: ((0x10,), (4, 8, 12), (0x14, 0x16, 0x18)),
    0x2C000709: ((), (4, 8, 12, 16), (0x16, 0x18, 0x1A, 0x1C)),
    0x2D010709: ((0x14,), (4, 8, 12, 16), (0x18, 0x1A, 0x1C, 0x1E)),
    0x29010305: ((4,), (), (8, 10, 12, 14)),
    0x35010809: ((0x10, 0x14, 0x18), (4, 8, 12), (0x1C, 0x1E, 0x20)),
    0x3D010A0C: ((0x14, 0x18, 0x1C, 0x20), (4, 8, 12, 16), (0x24, 0x26, 0x28, 0x2A)),
    # only in the objects apart from the walls, whose normals the game ignores
    0x28000405: ((4,), (), (10, 12, 14, 16)),
    0x30000406: ((4,), (), (10, 14, 18)),
    0x38000508: ((4,), (), (10, 14, 18, 22)),
    0x3C00080C: ((), (4, 8, 12, 16), (0x16, 0x1A, 0x1E, 0x22)),
}
WINDOW = 0x80000000     # flag of a header: texture window, w, h at +14 and x, y at +18
for _header in (0x2C000709, 0x2D010709, 0x3D010A0C):
    KINDS[_header | WINDOW] = KINDS[_header]
# The game draws both sides of this kind in the walls: 0x801544B8 reads the result of its test one instruction too soon.
TWO_SIDED = 0x2C000709

# Lists of s16 of the tiles left out (0x8015D0AC), without and with True Ogre. The first word is 1 when the list names
# the only tiles kept instead; -1 ends it.
SKIPPED = {2: 0x80024038, 4: 0x8002404C, 6: 0x80024054, 9: 0x8002405C, 12: 0x80024064}
SKIPPED_TRUE_OGRE = {0: 0x80024070, 1: 0x800240AC, 2: 0x800240D0, 3: 0x80024110, 4: 0x80024168, 5: 0x8002419C,
                     6: 0x800241C8, 7: 0x800241E0, 8: 0x8002424C, 9: 0x80024280, 10: 0x800242CC, 12: 0x800242FC,
                     13: 0x800242CC}
# Lists of the primitives left out of a tile, as the switches of 0x8015D28C give them: those always left out, -1, those
# left out with True Ogre, -1.
MASKS = {
    0: {0x39: 0x8002436C, 0x47: 0x80024374, 0x48: 0x80024380, 0x49: 0x80024388, 0x57: 0x800243C0, 0x58: 0x800243F0,
        0x59: 0x80024404, 0x66: 0x80024410, 0x67: 0x80024460, 0x68: 0x80024484, 0x69: 0x80024494, 0x74: 0x800244A4,
        0x75: 0x800244AC, 0x76: 0x800244D4, 0x7A: 0x800244EC, 0x85: 0x80024508, 0x86: 0x80024520, 0x8A: 0x80024528,
        0x96: 0x80024530, 0x97: 0x8002453C, 0x9A: 0x80024544, 0xA7: 0x8002454C, 0xA8: 0x8002455C, 0xAA: 0x80024564,
        0xB8: 0x80024580, 0xB9: 0x8002458C, 0xC8: 0x800245A8, 0xC9: 0x800245B0},
    1: {0x67: 0x800245B8, 0x76: 0x800245C4, 0x77: 0x800245D4, 0x78: 0x800245DC, 0x86: 0x800245F0, 0x89: 0x80024600},
    2: {0x56: 0x8002462C, 0x5B: 0x80024638, 0x5C: 0x80024648, 0x64: 0x80024660, 0x66: 0x80024668, 0x6B: 0x80024610,
        0x74: 0x80024680, 0x7B: 0x8002461C, 0x84: 0x80024688, 0x94: 0x80024690, 0x9B: 0x80024698, 0xB6: 0x800246A0,
        0xB7: 0x800246A8, 0xB9: 0x800246B0, 0xD8: 0x800246B8},
    3: {0x2B: 0x800246C0, 0x35: 0x800246C8, 0x41: 0x800246D0, 0x42: 0x800246D8, 0x44: 0x800246E0, 0x45: 0x800246EC,
        0x5B: 0x800246F4, 0x61: 0x800246FC, 0x6B: 0x80024708, 0x7B: 0x80024710, 0x82: 0x80024720, 0x8B: 0x80024728,
        0x9A: 0x80024730, 0x9B: 0x80024754, 0xAB: 0x8002476C, 0xBA: 0x80024774, 0xBB: 0x8002479C, 0xCA: 0x800247AC,
        0xD4: 0x800247D0, 0xD5: 0x800247E0, 0xD7: 0x800247EC, 0xD9: 0x800247F8},
    4: {0x46: 0x80024804, 0x49: 0x8002480C, 0x55: 0x80024814, 0x5A: 0x80024834, 0x65: 0x80024854, 0x6A: 0x8002486C,
        0x95: 0x80024884, 0x9A: 0x8002489C, 0xA5: 0x800248B4, 0xA6: 0x800248BC, 0xA7: 0x800248C8, 0xA8: 0x800248D4,
        0xA9: 0x800248E0, 0xAA: 0x800248EC},
    5: {0x67: 0x800248F4, 0x68: 0x80024918, 0x69: 0x80024944, 0x6A: 0x80024954, 0x75: 0x80024968, 0x76: 0x80024970,
        0x77: 0x8002498C, 0x78: 0x80024994, 0x79: 0x800249A0, 0x7A: 0x800249C0, 0x86: 0x800249C8, 0x87: 0x800249DC,
        0x88: 0x800249F8, 0x89: 0x80024A1C, 0x97: 0x80024A2C, 0x98: 0x80024A4C, 0xA7: 0x80024A80, 0xA8: 0x80024A8C,
        0xB7: 0x80024AA8, 0xB8: 0x80024AC0},
    6: {0x66: 0x80024AD8, 0x67: 0x80024B30, 0x68: 0x80024BB0, 0x69: 0x80024C20, 0x79: 0x80024C88, 0x7A: 0x80024C9C,
        0x89: 0x80024CAC, 0x8A: 0x80024CC4, 0x96: 0x80024CD4, 0x97: 0x80024D2C, 0x98: 0x80024DA8, 0x99: 0x80024E18},
    7: {0x44: 0x80024E80, 0x45: 0x80024E8C, 0x48: 0x80024E98, 0x49: 0x80024ED8, 0x4A: 0x80024F00, 0x4B: 0x80024F28,
        0x4C: 0x80024F54, 0x4D: 0x80024F84, 0x56: 0x80024FAC, 0x57: 0x80024FDC, 0x5D: 0x80025010, 0x65: 0x80025018,
        0x66: 0x80025028, 0x6D: 0x80025034, 0x74: 0x8002503C, 0x75: 0x80025060, 0x7D: 0x8002506C, 0x7F: 0x80025074,
        0x84: 0x80025080, 0x85: 0x80025088, 0x8D: 0x800250A4, 0x8F: 0x800250AC, 0x94: 0x800250BC, 0x95: 0x800250C4,
        0x9F: 0x800250D8, 0xA4: 0x800250E8, 0xA5: 0x800250F0, 0xAF: 0x800250FC, 0xB6: 0x8002510C, 0xB7: 0x80025114,
        0xB8: 0x8002511C, 0xB9: 0x80025124, 0xBC: 0x8002512C, 0xCB: 0x80025134},
    8: {0x66: 0x8002513C, 0x67: 0x80025154, 0x68: 0x80025170, 0x69: 0x80025188, 0x76: 0x800251A0, 0x79: 0x800251B4,
        0x86: 0x800251C8, 0x89: 0x800251DC, 0x96: 0x800251F0, 0x97: 0x80025208, 0x98: 0x80025224, 0x99: 0x8002523C},
    9: {0x2A: 0x800255EC, 0x2B: 0x800255F4, 0x36: 0x800255FC, 0x43: 0x80025630, 0x45: 0x80025638, 0x46: 0x80025658,
        0x47: 0x80025668, 0x48: 0x80025674, 0x53: 0x8002567C, 0x54: 0x80025694, 0x5A: 0x8002569C, 0x5C: 0x800256A4,
        0x5D: 0x800256B0, 0x65: 0x800256B8, 0x73: 0x800256C8, 0x74: 0x800256FC, 0x7B: 0x8002571C, 0x7C: 0x8002572C,
        0x83: 0x80025740, 0x84: 0x8002575C, 0x8B: 0x80025778, 0x94: 0x80025788, 0xA4: 0x800257C0, 0xA8: 0x800257D8,
        0xA9: 0x800257E0, 0xAB: 0x80025804, 0xB3: 0x8002580C, 0xB4: 0x80025818, 0xB5: 0x80025838, 0xB6: 0x80025850,
        0xB7: 0x80025888, 0xB8: 0x800258A4, 0xB9: 0x800258BC, 0xBA: 0x800258F0, 0xC4: 0x800258F8, 0xC7: 0x80025904,
        0xC8: 0x80025920},
    10: {0x66: 0x80025504, 0x67: 0x80025510, 0x69: 0x80025564, 0x7A: 0x80025588, 0xA6: 0x800255A8, 0xA7: 0x800255CC},
    12: {0x14: 0x80025254, 0x15: 0x80025268, 0x1A: 0x80025278, 0x1B: 0x8002528C, 0x22: 0x8002529C, 0x23: 0x800252C0,
         0x24: 0x800252C8, 0x2B: 0x800252D4, 0x2C: 0x800252E0, 0x2D: 0x800252E8, 0x31: 0x80025310, 0x32: 0x8002531C,
         0x3D: 0x80025324, 0x41: 0x80025330, 0x42: 0x80025340, 0x4D: 0x80025350, 0x51: 0x80025368, 0x52: 0x80025370,
         0x5D: 0x80025378, 0x62: 0x80025380, 0x6D: 0x80025388, 0x71: 0x80025390, 0x92: 0x800253A0, 0x9D: 0x800253A8,
         0xA1: 0x800253B0, 0xA2: 0x800253BC, 0xA6: 0x800253C4, 0xAD: 0x800253D0, 0xAE: 0x800253DC, 0xB1: 0x800253E4,
         0xB2: 0x800253F0, 0xBD: 0x80025400, 0xBE: 0x80025414, 0xC1: 0x8002541C, 0xC2: 0x8002542C, 0xCD: 0x80025434,
         0xCE: 0x80025444, 0xD2: 0x8002544C, 0xD3: 0x80025474, 0xD4: 0x8002547C, 0xD5: 0x8002548C, 0xD6: 0x80025498,
         0xDA: 0x800254A0, 0xDB: 0x800254A8, 0xDC: 0x800254B8, 0xDD: 0x800254C8, 0xE7: 0x800254EC, 0xE8: 0x800254F4,
         0xE9: 0x800254FC},
}
MASKS[13] = MASKS[10]
MASKABLE = (0x2D010709, 0x3D010A0C, 0xBD010A0C, 0x2C000709, 0xAD010709, 0x25010607, 0x35010809, 0xAC000709)


@dataclass
class Primitive:
    header: int
    corners: list               # three or four vertices (x, y, z), in tenths of the world's units
    facing: tuple | None        # the three corners whose turn on the screen tells the visible side; None: both visible
    uv: tuple                   # texture coordinates of each corner; empty: no texture
    colours: tuple              # (r, g, b) of each corner, 128 = the texture as it is
    clut: int = 0
    page: int = -1              # -1: no texture
    window: tuple = (0, 0, 0, 0)    # part of the page that repeats: x, y, w, h; w = 0: none
    blended: bool = False       # half transparent


def _tiles(data):
    """For each tile, the list of its primitives."""
    magic, _, tiles = struct.unpack_from("<3I", data)
    assert magic == 0x41
    for tile in range(tiles):
        vertices, count, _, _, at, primitives, _ = struct.unpack_from("<7I", data, 12 + 28 * tile)
        vertices = [struct.unpack_from("<3h", data, 12 + vertices + 8 * i) for i in range(count)]
        out, at = [], at + 12
        for _ in range(primitives):
            header, w1, w2 = struct.unpack_from("<3I", data, at)
            colours, uv, indices = KINDS[header]
            corners = [vertices[struct.unpack_from("<H", data, at + o)[0]] for o in indices]
            colours = [tuple(data[at + o:at + o + 3]) for o in colours] or [(128,) * 3]
            x = Primitive(header, corners, (0, 1, 2 if len(corners) == 3 or header == 0x3D010A0C else 3),
                          tuple((data[at + o], data[at + o + 1]) for o in uv),
                          tuple(colours * len(corners) if len(colours) == 1 else colours))
            if uv:
                x.clut, x.page = w1 >> 16, w2 >> 16
            if header & WINDOW:
                x.window = data[at + 18], data[at + 19], data[at + 14], data[at + 15]
            out.append(x)
            at += ((header >> 8 & 255) + 1) * 4
        yield out


def _list(arcade, address):
    """The s16 numbers from `address` to -1."""
    out = []
    while (value := arcade.values(address + 2 * len(out), 1, "h")[0]) != -1:
        out.append(value)
    return out


def _is_skipped(arcade, stage, tile, true_ogre):
    address = (SKIPPED_TRUE_OGRE if true_ogre else SKIPPED).get(stage)
    if address is None:
        return False
    names_kept = arcade.values(address, 1, "h")[0] == 1
    return (tile in _list(arcade, address + 2)) != names_kept


def _masked(arcade, stage, tile, true_ogre):
    address = MASKS.get(stage, {}).get(tile)
    if address is None:
        return []
    always = _list(arcade, address)
    return always + (_list(arcade, address + 2 * len(always) + 2) if true_ogre else [])


def _is_far_layer(stage, tile):
    """Tiles drawn before all the others (0x801512E8)."""
    if stage == 3:
        return tile <= 15 or tile in (0x17, 0x18)
    if stage == 4:
        return tile < 0x55
    return stage == 11 and tile % 16 in (0, 1, 14, 15) and tile // 16 in (0, 1, 14, 15)


def _page(blending, x, y):
    """Number of a page of 4-bit textures."""
    return blending << 5 | (y & 0x100) >> 4 | x >> 6 | (y & 0x200) << 2


def _clut(x, y):
    """Number of a palette."""
    return y << 6 | x >> 4


# Stage 6's torches, whose textures move (0x80152000): {tile: primitives}, page, palette, texture coordinates, blended.
_FLAME = _clut(0x290, 0x60)
TORCHES = [
    ({0x62: (2, 4), 0x63: (2,), 0x64: (1,), 0x65: (2, 5), 0x9A: (2, 5)}, _page(0, 0, 0x240), _FLAME,
     ((0, 0x7E), (0x3E, 0x7E), (0, 0x40), (0x3E, 0x40)), False),
    ({0x62: (1, 3), 0x63: (1,), 0x64: (0,), 0x65: (1, 4), 0x9A: (1, 4)}, _page(0, 0, 0x200), _FLAME,
     ((0x3E, 0), (0, 0), (0x3E, 0x3E), (0, 0x3E)), False),
    ({0x6A: (2, 5), 0x92: (1, 3), 0x93: (2,), 0x94: (2,), 0x95: (2, 5)}, _page(0, 0, 0x240), _FLAME,
     ((0x3E, 0x7E), (0, 0x7E), (0x3E, 0x40), (0, 0x40)), False),
    ({0x6A: (1, 4), 0x92: (0, 4), 0x93: (1,), 0x94: (1,), 0x95: (1, 4)}, _page(0, 0, 0x200), _FLAME,
     ((0, 0), (0x3E, 0), (0, 0x3E), (0x3E, 0x3E)), False),
    ({0x62: (0, 5), 0x63: (0,), 0x64: (2,), 0x65: (0, 3), 0x9A: (0, 3)}, _page(1, 0x90, 0x230), _clut(0x280, 0x60),
     ((0x40, 0x4E), (0x40, 0x30), (0x7E, 0x4E), (0x7E, 0x30)), True),
    ({0x6A: (0, 3), 0x92: (2, 5), 0x93: (0,), 0x94: (0,), 0x95: (0, 3)}, _page(1, 0x90, 0x230), _clut(0x280, 0x60),
     ((0x40, 0x30), (0x40, 0x4E), (0x7E, 0x30), (0x7E, 0x4E)), True),
]


def _light_torch(x, tile, k):
    """Primitive k of a tile of stage 6; True if the game rewrites it."""
    changed = False
    if x.clut == _clut(0x2D0, 0x60) and x.page & 0x81F == _page(0, 0x58, 0x2C0):
        x, changed = replace(x, page=_page(1, 0x58, 0x2C0), blended=True), True
    for where, page, clut, uv, blended in TORCHES:
        if k in where.get(tile, ()):
            x, changed = replace(x, page=page, clut=clut, uv=uv, blended=x.blended or blended), True
    return x, changed


def _walls(arcade, stage, data, true_ogre, shade):
    """The primitives of the stage in the order the game draws them."""
    slots, tiles = arcade.bytes_at(SLOTS + 256 * stage, 256), []
    for tile, primitives in enumerate(_tiles(data)):
        if _is_skipped(arcade, stage, tile, true_ogre):
            continue
        masked, kept = _masked(arcade, stage, tile, true_ogre), []
        for k, x in enumerate(primitives):
            if k in masked and x.header in MASKABLE:
                continue
            changed = False
            if stage == 6 and x.header == 0x2D010709:
                x, changed = _light_torch(x, tile, k)
            if true_ogre and not changed:
                x.colours = ((shade,) * 3,) * 4
            if x.header == TWO_SIDED:
                x.facing = None
            kept.append(x)
        tiles.append((not _is_far_layer(stage, tile), -slots[tile], -tile, kept[::-1]))
    return [x for *_, kept in sorted(tiles, key=lambda t: t[:3]) for x in kept]


# --- video memory --------------------------------------------------------------------------------------------------

OBJECTS = {3: 22, 11: 21}       # archive of the objects apart from the walls: file 0 textures, then one model a file
# (archive, file) of the textures sent with those of the stage (0x8015C4C0), without and with True Ogre
MORE_TEXTURES = {3: [(5, 7), (5, 8)], 6: [(5, 1), (5, 2), (5, 3)], 7: [(5, 11), (6, 0), (6, 1), (6, 2)],
                 11: [(5, 4), (5, 5)]}
MORE_TEXTURES_TRUE_OGRE = {**MORE_TEXTURES, 7: [(5, 12)]}
# Moving textures (screens, flames, the animal in stage 7's cage; 0x8015EB70). The game copies the picture to show over
# the last one; the files hold only placeholders there. Pictures to print: address of the u16 x, y of the picture in
# the video memory, its width and height, place it is copied to.
SHOWN = {3: [(0x80028378 + 4 * 49, 16, 64, 0x10, 0x280), (0x80028378 + 4 * 6, 16, 64, 0x10, 0x2C0),
             (0x80028378 + 4 * 27, 16, 64, 0x50, 0x300)],
         6: [(0x800285F8 + 4 * 3, 8, 64, 0x58, 0x2C0), (0x80028478 + 4 * 3, 16, 32, 0x90, 0x230),
             (0x80028678 + 8 * 2, 16, 64, 0, 0x240), (0x80028678 + 8 * 2 + 4, 16, 64, 0, 0x200),
             (0x80028718 + 8 * 2, 16, 1, 0x290, 0x60)],
         7: [(0x80028834 + 8 * 20, 16, 64, 0x20, 0x3C0), (0x80028834 + 8 * 20 + 4, 16, 1, 0x2C0, 0x62)]}


def _pictures(data):
    """The rectangles (x, y, w, h, bytes) of a file of textures, each picture followed by its palettes."""
    at = 0
    while at + 4 <= len(data) and struct.unpack_from("<I", data, at)[0] == 0x10:
        at, both = at + 8, []
        for _ in range(2):
            size, x, y, w, h = struct.unpack_from("<I4H", data, at)
            both.append((x, y, w, h, data[at + 12:at + 12 + 2 * w * h]))
            at += size & ~3
        yield from both[::-1]


def _video_memory(arcade, stage, files, true_ogre):
    """1024 x 1024 words, after the stage is loaded (0x80150D90, 0x80156624)."""
    vram, files = np.zeros((1024, 1024), np.uint16), list(files)
    if stage in OBJECTS:
        files.append(arcade.file(OBJECTS[stage], 0))
    files += [arcade.file(*f) for f in (MORE_TEXTURES_TRUE_OGRE if true_ogre else MORE_TEXTURES).get(stage, ())]
    for data in files:
        for x, y, w, h, words in _pictures(data):
            if not (stage == 6 and (x, y) == (0x200, 0x15E)):       # 0x801557D4 does not send this palette
                vram[y:y + h, x:x + w] = np.frombuffer(words, "<u2").reshape(h, w)
    for address, w, h, to_x, to_y in SHOWN.get(stage, ()):
        x, y = arcade.values(address, 2, "H")
        vram[to_y:to_y + h, to_x:to_x + w] = vram[y:y + h, x:x + w].copy()
    return vram


# --- far background ------------------------------------------------------------------------------------------------

BACKGROUNDS, BACKGROUND_COLOURS = 0x8001A2B8, 0x8001A47C
CELLS, GRADIENT, PLAIN = 0, 1, 2
CELL_TEXTURE, CELL_COLOUR, CELL_BOTTOM = 0x31, 0x74, 0x64


@dataclass
class Background:
    """A band of cells of 64 x 32 pixels all around the stage (0x8011C310, 0x8011C7CC)."""
    style: int              # CELLS; GRADIENT: a gradient to black, then the bottom colour; PLAIN: the top colour
    pictures: np.ndarray    # rows x columns, repeated: word of the texture of a cell
    cluts: np.ndarray       # the same size: palettes
    kinds: np.ndarray       # rows x cells of a full turn: CELL_...
    top: int                # line of the 240 of the screen where the band begins, camera level
    degrees: int            # seen in the 512 pixels of the screen
    cell_colour: tuple
    top_colour: tuple
    has_top: int
    bottom_colour: tuple
    has_bottom: int


def _background(arcade, stage):
    columns, rows, pictures, cluts, kinds, top, degrees = struct.unpack(
        "<2h3IhH", arcade.bytes_at(BACKGROUNDS + 20 * stage, 20))
    top >>= 1               # given for the 480 lines of the high resolution
    if stage in (0, 1, 5, 11, 12):
        top = min(top, 0)
    if stage == 11:
        top = max(top, -0x60)

    def table(address, width, kind):
        flat = arcade.values(address, rows * width, kind) if address else [0] * (rows * width)
        return np.array(flat, np.int64).reshape(rows, width)
    c = arcade.bytes_at(BACKGROUND_COLOURS + 12 * stage, 12)
    return Background({3: GRADIENT, 6: PLAIN}.get(stage, CELLS), table(pictures, columns, "H"),
                      table(cluts, columns, "H"), table(kinds, 0x2D000 // degrees >> 6, "B"), top, degrees,
                      tuple(c[:3]), tuple(c[4:7]), c[7], tuple(c[8:11]), c[11])


# --- floor ---------------------------------------------------------------------------------------------------------

FLOORS, FLOOR_CELLS = 0x8001A244, 0x80195140
# Corners of a cell, 1 for the far u and 2 for the far v, for each of its four turns, before mirror and flip
FLOOR_TURNS = ((2, 3, 0, 1), (3, 1, 2, 0), (1, 0, 3, 2), (0, 2, 1, 3))


@dataclass
class Floor:
    """A map of cells that repeats without end (0x8011C204, 0x8011D454)."""
    size: int               # side of a cell, in the world's units
    cells: list             # rows of (texture coordinates of the four corners, palette, page)


def floor_cell_size(arcade, stage):
    return arcade.values(arcade.values(FLOORS + 8 * stage, 1)[0] + 0xE4, 1, "h")[0]


def _floor(arcade, stage):
    at, = arcade.values(FLOORS + 8 * stage, 1)
    kinds, (columns, rows), cells = arcade.bytes_at(at, 225), arcade.bytes_at(at + 0xE1, 2), []
    for r in range(rows):
        cells.append([])
        for kind in kinds[15 * r:15 * r + columns]:
            w0, w1 = arcade.values(FLOOR_CELLS + 12 * kind, 2)
            flips = (w0 >> 25 & 1) | (w0 >> 26 & 1) << 1
            corners = [FLOOR_TURNS[w0 >> 30][k ^ flips] for k in range(4)]
            cells[r].append(([((w0 & 255) + 63 * (k & 1), (w0 >> 8 & 255) + 63 * (k >> 1)) for k in corners],
                             w1 >> 16, w0 >> 16 & 0x39FF))
    return Floor(floor_cell_size(arcade, stage), cells)


class Stage:
    """A decoded stage. shade: the grey that True Ogre gives to its walls, 128 without him."""

    def __init__(self, arcade, number, true_ogre=False):
        self.number, self.true_ogre = number, true_ogre
        geometry, *textures = arcade.files(*arcade.values(STAGE_ARCHIVES + 4 * number, 1))
        shade = arcade.bytes_at(TRUE_OGRE_SHADES + number, 1)[0] if true_ogre else 128
        self.shade = shade or 128
        self.walls = _walls(arcade, number, geometry, true_ogre, shade)
        self.vram = _video_memory(arcade, number, textures, true_ogre)
        self.background, self.floor, self.wheel = _background(arcade, number), _floor(arcade, number), []
        if number == 3 and not true_ogre:               # the big wheel, drawn apart from the walls
            self.wheel = next(_tiles(arcade.file(OBJECTS[3], 1)))[::-1]
            for x in self.wheel:
                x.facing = 0, 1, len(x.corners) - 1

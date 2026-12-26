"""Models and textures of the guest fighters: 3DMK of Tekken 3 PS1 -> 3DMK of TTT.

Both games share the container: a head of 24 bytes (number of rows, scale, "3DMK", 0, place, 0), then rows of 14 words,
one per mesh. Words 0, 1, 2 of a row: its blocks of normals, polygons and textures; 3 to 9: the bone (offset, parent,
turns); 10: the mesh exists; 12 and 13: the positions and the table of the 41 hand poses of the NEXT row. A word up to 2
is not a block. What changes: place of the rows, axes of some bones, fields that weld the parts together, place of the
textures (the arcade game gives each fighter 256 x 128 halfwords of video memory)."""
import struct

ROW = 56
ROWS = 30                           # of a TTT model
# row of Tekken 3 -> row of TTT: root, upper body (2 meshes of 3), pelvis (2 of 3), limbs, head (2 of 3)
ROW_TO_TTT = {0: 0, 1: 1, 2: 2, 3: 4, 4: 5, **{r: r + 2 for r in range(5, 19)}, 19: 21, 20: 22}
# bones with other axes: (axis read, sign) for x, y, z. Shins (7, 10), shoulders (11, 15), hands (14, 18)
AXES = {7: ((0, 1, 2), (-1, -1, 1)), 10: ((0, 1, 2), (-1, -1, 1)),
        11: ((0, 1, 2), (1, -1, -1)), 15: ((0, 1, 2), (1, -1, -1)),
        14: ((0, 2, 1), (1, 1, -1)), 18: ((0, 2, 1), (1, 1, -1))}
FIELD_BITS, FIELD_BITS_TTT = (9, 9, 9, 9, 9, 2), (16, 16, 16, 16, 16, 8)
TEXTURE_WIDTH, TEXTURE_HEIGHT, COLUMN = 256, 128, 64        # halfwords; a texture page starts on every column


def _u32(data, place):
    return struct.unpack_from("<I", data, place)[0]


def _turn(row, vertex):
    axes, signs = AXES.get(row, ((0, 1, 2), (1, 1, 1)))
    return [sign * vertex[axis] for axis, sign in zip(axes, signs)]


# --- positions and normals ---

def _read_fields(data, place, bits):
    """Counted list of small fields packed in words, and the place after it."""
    count, per_word = _u32(data, place), 32 // bits
    words = struct.unpack_from(f"<{-(-count // per_word)}I", data, place + 4)
    fields = [w >> bits * k & (1 << bits) - 1 for w in words for k in range(per_word)]
    return fields[:count], place + 4 + 4 * len(words)


def _write_fields(fields, bits):
    per_word = 32 // bits
    words = [sum(v << bits * k for k, v in enumerate(fields[i:i + per_word])) for i in range(0, len(fields), per_word)]
    return struct.pack(f"<{1 + len(words)}I", len(fields), *words)


def _welds_to_ttt(groups):
    """Fields that weld a part to its neighbours. Tekken 3: 9 bits, index and 0x100 = half (last group: 2 bits, 1 =
    keep). TTT: weight in bits 8 to 12 (0x1000 = one, 0x800 = half), index halved where it names a global entry; bit 12,
    ignored in groups 1 to 4, keeps a field from being 0, which would make the game read one more word."""
    assert all(not f & 1 for g in (0, 1, 3) for f in groups[g]), "odd index of a global entry"
    half = lambda f: 0x800 if f & 0x100 else 0
    whole = [(f & 0xFF) >> 1 | (half(f) or 0x1000) for f in groups[0]]
    others = [[(f & 0xFF) >> (g & 1) | half(f) | 0x1000 for f in groups[g]] for g in (1, 2, 3, 4)]
    return [whole, *others, [0x10 if f == 1 else 0x08 for f in groups[5]]]


def _positions(block, row):
    """Chained lists of a block of positions, one per hand pose: (bytes for TTT, {old place: new place})."""
    out, places, place = b"", {}, 0
    while place + 16 <= len(block):
        places[place] = len(out)
        out += block[place:place + 4]
        place += 4
        for borrowed in (0, 1):             # vertices borrowed from the part before, then from the global entries
            count = _u32(block, place)
            indices = block[place + 4:place + 4 + count]
            if borrowed:
                indices = bytes(i // 2 for i in indices)
            out += struct.pack("<I", count) + indices + b"\0" * (-count % 4)
            place += 4 + count + -count % 4
        count = _u32(block, place)
        out += struct.pack("<I", count)
        for k in range(count):
            *vertex, last = struct.unpack_from("<4h", block, place + 4 + 8 * k)
            out += struct.pack("<4h", *_turn(row, vertex), last)
        place += 4 + 8 * count
        groups = []
        for bits in FIELD_BITS:
            fields, place = _read_fields(block, place, bits)
            groups.append(fields)
        out += b"".join(map(_write_fields, _welds_to_ttt(groups), FIELD_BITS_TTT))
    return out, places


def _normals(block, row):
    """Same format in both games; only the own normals of the part change axes."""
    block, place = bytearray(block), 4
    for _ in range(2):
        count = _u32(block, place)
        place += 4 + count + -count % 4
    for k in range(_u32(block, place)):
        *normal, last = struct.unpack_from("<4h", block, place + 4 + 8 * k)
        struct.pack_into("<4h", block, place + 4 + 8 * k, *_turn(row, normal), last)
    return bytes(block)


def _hand_pose(k):
    """Pose of TTT (0 to 16: hand closing; 17 to 22: poses 2 to 7) -> pose of Tekken 3 for the same gesture."""
    if k <= 16:
        return max(k // 4 - 1, 0)
    return min(k - 13, 40)


# --- textures ---

def read_tims(data):
    """TIM pictures end to end: [(8 bits?, palette (x, y, width, height, bytes) or None, image (same))]."""
    pictures, place = [], 0
    while place + 8 <= len(data) and _u32(data, place) == 0x10:
        flags, blocks = _u32(data, place + 4), []
        place += 8
        for _ in range(2 if flags & 8 else 1):
            length, *box = struct.unpack_from("<I4H", data, place)
            blocks.append((*box, data[place + 12:place + length]))
            place += length
        pictures.append((flags & 7 == 1, blocks[0] if flags & 8 else None, blocks[-1]))
    return pictures


def write_tim(eight_bits, *blocks):
    """A TIM with its palette. The arcade game wants one in every TIM of a fighter, even when it was already sent."""
    return struct.pack("<II", 0x10, 8 | eight_bits) + b"".join(
        struct.pack("<I4H", 12 + len(data), *box) + data for *box, data in blocks)


def _arrange(pictures):
    """Place of each image in the zone of a fighter: tallest first, in the first free place, inside one column."""
    places, taken = {}, []

    def free(x, y, w, h):
        return all(x + w <= a or a + c <= x or y + h <= b or b + d <= y for a, b, c, d in taken)

    textures = [i for i, (_, palette, _) in enumerate(pictures) if palette]     # the others are menu texts
    for i in sorted(textures, key=lambda i: (-pictures[i][2][3], -pictures[i][2][2])):
        w, h = pictures[i][2][2:4]
        places[i] = next((x, y) for column in range(0, TEXTURE_WIDTH, COLUMN)
                         for y in range(0, TEXTURE_HEIGHT - h + 1, 4)
                         for x in range(column, column + COLUMN - w + 1, 4) if free(x, y, w, h))
        taken.append((*places[i], w, h))
    return places


def _texture_block(block, pictures, places):
    """Materials and texture coordinates of a mesh, moved to where the images are.

    Material of Tekken 3, u16: palette (line << 6 | x / 16), column of the texture page << 8, 0x8000 = 8 bits.
    Material of TTT, u32: page (column | 0x80 = 8 bits) << 16 | palette.
    Then, in both: u16 place of the polygons, u16 coordinates (v << 8 | u), and per family (3 or 4 corners, without then
    with shading) a count and the polygons: material and corners, one byte each."""
    start = struct.unpack_from("<H", block)[0]
    materials = struct.unpack_from(f"<{(start - 2) // 2}H", block, 2)
    size = struct.unpack_from("<H", block, start)[0]
    corners = struct.unpack_from(f"<{(size - 2) // 2}H", block, start + 2)

    def move(material, uvs):
        eight_bits, palette, page = material >> 15, material & 0xFF, COLUMN * (material >> 8 & 0x7F)
        per_halfword = 2 if eight_bits else 4
        for i, (wide, clut, (x, y, w, h, _)) in enumerate(pictures):
            if clut and wide == eight_bits and (wide or clut[1] << 6 | clut[0] >> 4 == palette) and all(
                    (x - page) * per_halfword <= u <= (x - page + w) * per_halfword and y <= v <= y + h
                    for u, v in uvs):
                break
        else:
            raise ValueError(f"polygon without image (material {material:#x}, {uvs})")
        new_x, new_y = places[i]
        du, dv = (new_x % COLUMN - (x - page)) * per_halfword, new_y - y
        uvs = [(u + du, v + dv) for u, v in uvs]
        assert all(0 <= u <= 255 and 0 <= v <= 255 for u, v in uvs), uvs
        return (new_x // COLUMN | eight_bits << 7) << 16 | palette, [u | v << 8 for u, v in uvs]

    new_materials, new_corners, polygons, place = {}, {}, b"", start + size
    for family in range(4):
        count, corner_count = block[place], 4 if family & 1 else 3
        polygons += block[place:place + 1]
        place += 1
        for _ in range(count):
            uvs = [(corners[j] & 0xFF, corners[j] >> 8) for j in block[place + 1:place + 1 + corner_count]]
            material, uvs = move(materials[block[place]], uvs)
            place += 1 + corner_count
            polygons += bytes([new_materials.setdefault(material, len(new_materials)),
                               *(new_corners.setdefault(uv, len(new_corners)) for uv in uvs)])
    return (struct.pack(f"<{1 + len(new_materials)}I", 4 + 4 * len(new_materials), *new_materials)
            + struct.pack(f"<{1 + len(new_corners)}H", 2 + 2 * len(new_corners), *new_corners) + polygons)


# --- the whole costume ---

def convert(model, texture_file, extra_rows):
    """Model and textures of a costume -> (3DMK, TIM pictures end to end, {image: (x, y, old x, old y, width, height)}).
    `extra_rows`: rows of accessories that have a bone of their own (row of Tekken 3 -> row of TTT)."""
    pictures = read_tims(texture_file)
    places = _arrange(pictures)
    textures = b"".join(write_tim(wide, clut, (*places[i], *image[2:]))
                        for i, (wide, clut, image) in enumerate(pictures) if i in places)

    source = [struct.unpack_from("<14i", model, 24 + ROW * r) for r in range(_u32(model, 0))]
    starts = sorted({w[k] for w in source for k in (0, 1, 2, 12, 13) if w[k] > 2}) + [len(model)]
    ends = dict(zip(starts, starts[1:]))
    block = lambda place: model[place:ends[place]]

    rows, body = [[0] * 14 for _ in range(ROWS)], bytearray()
    for t, row in enumerate(rows):
        row[6] = {3: 1, 6: 2, 23: 17}.get(t, -1)        # parents of the third meshes, which Tekken 3 does not have
    mapping = {**ROW_TO_TTT, **extra_rows}

    def add(data):
        place = 24 + ROW * ROWS + len(body)
        body.extend(data + b"\0" * (-len(data) % 4))
        return place

    for r, t in mapping.items():
        if r < len(source):
            w = source[r]
            # same skeleton, z the other way
            rows[t][3:10] = [w[3], w[4], -w[5], 0 if r in (2, 4) else w[6], *w[7:10]]
            rows[t][12] = w[12] if 0 <= w[12] <= 2 else 0
    for r, w in enumerate(source):
        if r not in mapping:
            assert not w[10], f"row {r}: mesh without a place in the TTT model"
            continue
        t = mapping[r]
        if r:
            before = source[r - 1]
            rows[t - 1][12] = before[12]
            if before[12] > 2:
                data, moved = _positions(block(before[12]), r)
                rows[t - 1][12] = start = add(data)
                if before[13] > 2:
                    poses = struct.unpack_from("<41I", model, before[13])
                    poses = [poses[_hand_pose(k)] for k in range(41)]
                    rows[t - 1][13] = add(struct.pack("<41I", *(p and start + moved[p - before[12]] for p in poses)))
        if w[10]:
            for k, change in enumerate((lambda b: _normals(b, r), bytes,
                                        lambda b: _texture_block(b, pictures, places))):
                if w[k] > 2:
                    rows[t][k] = add(change(block(w[k])))
            rows[t][10:12] = w[10:12]
    head = struct.pack("<II4sIII", ROWS, _u32(model, 4), b"3DMK", 0, 0x10 + ROW * ROWS, 0)
    model = head + b"".join(struct.pack("<14i", *row) for row in rows) + bytes(body)
    return model, textures, {i: (*places[i], *pictures[i][2][:4]) for i in places}

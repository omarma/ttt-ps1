"""Lighter copies of the 3D models of the characters (ttt-models.bin).

The PS1 draws a character with fewer polygons and less memory than the arcade: the four fingers of a hand become one
block (model_hands), the face loses a quarter of its shaded polygons (model_faces), triangles are joined two by two into
quads (model_quads), and a hand keeps two poses, open and closed. The skeleton does not change: count, scale, place and parent of the parts are copied bit for bit, and so are the
vertices joined to another part.

A model of the arcade ("3DMK", little-endian):
    u32 number of parts, u32 scale, 8 bytes
    0x38 bytes a part: u32 offsets of the vertices (0: no part), of the poses, of the normals, of the polygons and of
                       their textures; then place, parent and other values, not touched here
    poses      u32[41], offsets of vertex lists for the 41 poses of a hand (0: none)
    vertices   u32 index of the first own vertex, 2 * slot + 2
               u32 n, u8[n] copies from the scratchpad, 2 * slot + 2: vertices left there by the parts drawn before
               u32 n, u8[n] copies from a table shared by the whole model
               u32 n, s16[4][n] own vertices, which take the slots after the copies
               joints with other parts, applied to the first own vertices: six lists, described in model_faces
    normals    the same, for the colours: slots * 4 then slots * 2, slot 0 reserved, and two lists of deposits
    polygons   four lists (FT3, FT4, GT3, GT4: flat or shaded, triangle or quad), u32 n then 2 or 3 words each: slots of
               the corners and of the colours, two-sided flag, depth bias; bit 23 of the second word of a quad, only
               here: it folds (model_quads)
    textures   u32 size, u32 (page and palette)[]; u16 size, u16 (u | v << 8)[]; for each list u8 n, then n times the
               index of the texture and those of the coordinates
A quad stores its corners in Z order: its outline is 0, 1, 3, 2.

ttt-models.bin: "3DMK", u16 1, u16 number of guest models, u32 models of archive 0x18, u32 models of archive 0x1B; then
u32 offset and u32 size of each model (0, 0: none), guests last. Everything starts on a sector (2048 bytes).
"""
import multiprocessing
import os
import struct
from concurrent.futures import ProcessPoolExecutor
from typing import NamedTuple

from . import guests, model_faces, model_hands, model_quads
from .paths import work
from .symbols import address

SECTOR = 2048
MAX_MODEL = 0x8000          # memory of a model in the game
MAX_PACKETS = 0x9600        # memory for the drawing packets of a character
PACKET_SIZE = {"FT3": 32, "FT4": 40, "GT3": 40, "GT4": 52}
POLYGON_LISTS = ("FT3", "FT4", "GT3", "GT4")
ARCHIVES = (0x18, 0x1B)
CLOSED_HAND = 16            # pose kept beside the open hand; it replaces poses 8 to 40
OPTIONAL_PARTS = range(24, 30)      # accessories, not always drawn
WORKERS = 6


class NotReadable(ValueError):
    """The file is not a model this module knows."""


class Face(NamedTuple):
    kind: str
    corners: list           # slots
    colours: list           # slots * 4; one for a flat polygon
    uv: list                # u | v << 8 of each corner
    texture: int
    two_sided: int
    bias: int
    folds: int = 0


def exe_offset(va):
    """Offset in the arcade program TTT.EXE of an address."""
    return va - 0x80010000 + 0x800


def archive_entries(exe, bank, index):
    """(offset in the ROM, size) of the files of an archive of the arcade."""
    def u32(va):
        return struct.unpack_from("<I", exe, exe_offset(va))[0]

    directory = address("archive_dir_rom") + index * 8
    groups, count = u32(directory), u32(directory + 4)
    entries = []
    for k in range(count):
        base = u32(groups + k * 4)
        start = base & ~3
        for j in range(struct.unpack_from("<I", bank, start)[0]):
            offset, size = struct.unpack_from("<II", bank, start + 4 + j * 8)
            entries.append((base + offset, size))
    return entries


# --- Reading and writing a model ----------------------------------------------------------------------------------

def _counted(buf, p, size=1):
    """A list with its length in front: (length, bytes padded to 4, offset after them)."""
    n = struct.unpack_from("<I", buf, p)[0]
    end = p + 4 + (n * size + 3) // 4 * 4
    return n, buf[p + 4:end], end


def _slots(raw):
    """Slots of a list of offsets 2 * slot + 2 of the vertices."""
    return {(b - 2) // 2 for b in raw if b >= 2}


def _read_stream(buf, p):
    """The start common to vertices and normals."""
    first = struct.unpack_from("<I", buf, p)[0]
    n_scratch, scratch, p = _counted(buf, p + 4)
    n_shared, shared, p = _counted(buf, p)
    n, own, p = _counted(buf, p, 8)
    return dict(first=first, n_scratch=n_scratch, scratch=scratch, n_shared=n_shared, shared=shared,
                own=list(struct.iter_unpack("<4h", own))), p


def read_vertices(buf, start):
    """Beside the lists of the file: `base` slot of the first own vertex, `joined` slot after the joints; slots read
    from the parts drawn before by the copies (`copied`) and by the joints (`read`), slots written by the joints
    (`left`)."""
    s, p = _read_stream(buf, start)
    lists, begin = [], p
    for size in (2, 2, 2, 2, 2, 1):
        n, raw, p = _counted(buf, p, size)
        lists.append((n, raw))
    s.update(joints=buf[begin:p], base=s["n_scratch"] + s["n_shared"],
             joined=(s["first"] - 2) // 2 + sum(n for n, _ in lists), copied=_slots(s["scratch"][:s["n_scratch"]]),
             read=_slots(lists[2][1][:2 * lists[2][0]:2]), left=_slots(lists[4][1][:2 * lists[4][0]:2]))
    return s


def read_normals(buf, start):
    """As read_vertices."""
    s, p = _read_stream(buf, start)
    n0, _, q = _counted(buf, p)
    n1, scratch, q = _counted(buf, q)
    s.update(joints=buf[p:q], base=1 + s["n_scratch"] + s["n_shared"], joined=s["first"] // 4 + n0 + n1,
             copied={b // 2 for b in s["scratch"][:s["n_scratch"]]}, read=set(), left={b // 2 for b in scratch[:n1]})
    return s


def write_stream(s):
    """Bytes of a list of vertices or normals."""
    return b"".join((struct.pack("<II", s["first"], s["n_scratch"]), s["scratch"], struct.pack("<I", s["n_shared"]),
                     s["shared"], struct.pack("<I", len(s["own"])), *(struct.pack("<4h", *v) for v in s["own"]),
                     s["joints"]))


def read_faces(buf, p, textures):
    size = struct.unpack_from("<I", buf, textures)[0]
    texture = struct.unpack_from(f"<{(size - 4) // 4}I", buf, textures + 4)
    q = textures + size
    size = struct.unpack_from("<H", buf, q)[0]
    uv = struct.unpack_from(f"<{(size - 2) // 2}H", buf, q + 2)
    q += size
    faces = []
    for kind in POLYGON_LISTS:
        quad = kind[2] == "4"
        n = struct.unpack_from("<I", buf, p)[0]
        p += 4
        if n != buf[q]:
            raise NotReadable(f"{kind}: {n} polygons but {buf[q]} textures")
        q += 1
        for _ in range(n):
            w0, w1 = struct.unpack_from("<II", buf, p)
            p += 8
            corners = [w0 >> 2 & 127, w0 >> 9 & 127, w0 >> 16 & 127] + [w0 >> 25] * quad
            colours, flags = [w1 & 0x1FC], (w1 if quad else w0) >> 24
            if kind == "GT3":
                colours += [w1 >> 7 & 0x1FC, w1 >> 16]
            elif kind == "GT4":
                w2 = struct.unpack_from("<I", buf, p)[0]
                p += 4
                colours += [w2 & 0x1FC, w2 >> 7 & 0x1FC, w2 >> 16]
            bias, folds = flags >> 1, w1 >> 23 & 1 if quad else 0
            faces.append(Face(kind, corners, colours, [uv[k] for k in buf[q + 1:q + 1 + len(corners)]],
                              texture[buf[q]], flags & 1, bias - 128 if bias >= 64 else bias, folds))
            q += 1 + len(corners)
    return faces


def write_faces(faces):
    """(polygons, textures) in bytes; each texture and each coordinate is stored once."""
    polygons, indices, texture, uv = bytearray(), bytearray(), {}, {}
    for kind in POLYGON_LISTS:
        chosen = [f for f in faces if f.kind == kind]
        assert len(chosen) <= 255
        polygons += struct.pack("<I", len(chosen))
        indices.append(len(chosen))
        for f in chosen:
            assert all(0 <= v <= 127 for v in f.corners)
            flags = f.two_sided << 24 | (f.bias & 127) << 25
            v, c = f.corners, f.colours
            w0, w1, more = v[0] << 2 | v[1] << 9 | v[2] << 16, c[0], b""
            if len(v) == 4:
                w0 |= v[3] << 25
                w1 |= flags | f.folds << 23
            else:
                w0 |= flags
            if kind == "GT3":
                w1 |= c[1] << 7 | c[2] << 16
            elif kind == "GT4":
                more = struct.pack("<I", c[1] | c[2] << 7 | c[3] << 16)
            polygons += struct.pack("<II", w0, w1) + more
            indices.append(texture.setdefault(f.texture, len(texture)))
            indices.extend(uv.setdefault(x, len(uv)) for x in f.uv)
    return bytes(polygons), b"".join((struct.pack(f"<I{len(texture)}I", 4 + 4 * len(texture), *texture),
                                      struct.pack(f"<H{len(uv)}H", 2 + 2 * len(uv), *uv), indices))


def read_model(data):
    """The parts of a model. `poses`: the other vertex lists of the part; `pose_table`: for each of the 41 poses, None
    or the number of its list (0: the vertices of the part, k: poses[k - 1])."""
    count = struct.unpack_from("<I", data)[0]
    if not 1 <= count <= 30:
        raise NotReadable(f"{count} parts")
    parts = []
    for i in range(count):
        entry = data[0x10 + i * 0x38:][:0x38]
        vertices, poses, normals, polygons, textures = struct.unpack_from("<5I", entry)
        part = dict(index=i, entry=entry, empty=not vertices)
        parts.append(part)
        if not vertices:
            continue
        part.update(vertices=read_vertices(data, vertices), normals=read_normals(data, normals) if normals else None,
                    faces=read_faces(data, polygons, textures) if polygons else None, poses=[], pose_table=None)
        if poses:
            offsets = struct.unpack_from("<41I", data, poses)
            number = {0: None, vertices: 0}
            for offset in offsets:
                if offset not in number:
                    part["poses"].append(read_vertices(data, offset))
                    number[offset] = len(part["poses"])
            part["pose_table"] = [number[offset] for offset in offsets]
    return parts


def write_model(header, parts):
    out = bytearray(header) + bytes(0x38 * len(parts))

    def append(block):
        out.extend(bytes(-len(out) % 4))
        start = len(out)
        out.extend(block + bytes(-len(block) % 4))
        return start

    for p in parts:
        entry = bytearray(p["entry"])
        if not p["empty"]:
            lists = [append(write_stream(v)) for v in (p["vertices"], *p["poses"])]
            table = normals = polygons = textures = 0
            if p["pose_table"] is not None:
                table = append(struct.pack("<41I", *(0 if k is None else lists[k] for k in p["pose_table"])))
            if p["normals"] is not None:
                normals = append(write_stream(p["normals"]))
            if p["faces"] is not None:
                polygons, textures = map(append, write_faces(p["faces"]))
            struct.pack_into("<5I", entry, 0, lists[0], table, normals, polygons, textures)
        start = 0x10 + p["index"] * 0x38
        out[start:start + 0x38] = entry
    return bytes(out)


def packet_bytes(parts):
    return sum(PACKET_SIZE[f.kind] for p in parts if not p["empty"] for f in p["faces"] or ())


# --- Lightening ---------------------------------------------------------------------------------------------------

def keep_two_poses(part, count):
    """Keeps the vertices of the part and, if count is 2, one more pose for the closed hands."""
    table = part["pose_table"]
    if table is None:
        return
    closed = (table[CLOSED_HAND] or next((k for k in reversed(table) if k), 0)) if count > 1 else 0
    part["poses"] = [part["poses"][closed - 1]] if closed else []
    part["pose_table"] = [None if k is None else int(bool(closed and k and pose >= 8)) for pose, k in enumerate(table)]


def read_later(parts, index):
    """Slots of the vertices and of the colours that a part drawn after `index` reads before another one writes them.
    The optional parts read, but may not be there to write."""
    out = []
    for stream, reserved in (("vertices", set()), ("normals", {0})):
        wanted, written = set(), set()
        for p in parts[index + 1:]:
            s = None if p["empty"] else p[stream]
            if s is None:
                continue
            own = set(range(s["base"] + len(s["own"]))) - reserved
            wanted |= (s["copied"] | s["read"] - own) - written
            if p["index"] not in OPTIONAL_PARTS:
                written |= own | s["left"]
        out.append(wanted)
    return out


def drop_unused_normals(normals, faces, wanted):
    """Removes the normals no polygon uses any more, after the last slot that a joint or another part needs."""
    base = normals["base"]
    fixed = max(base, normals["joined"], *(slot + 1 for slot in normals["left"] | wanted))
    used = {c // 4 for f in faces for c in f.colours}
    kept = [base + i for i in range(len(normals["own"])) if base + i < fixed or base + i in used]
    place = {slot * 4: (base + i) * 4 for i, slot in enumerate(kept)}
    return (dict(normals, own=[normals["own"][slot - base] for slot in kept]),
            [f._replace(colours=[place.get(c, c) for c in f.colours]) for f in faces])


def make_mittens(parts):
    for p in parts:
        if p["index"] not in model_hands.HANDS or p["empty"] or not p["faces"] or p["normals"] is None:
            continue
        v = p["vertices"]
        wanted, wanted_colours = read_later(parts, p["index"])
        fixed = set(range(max(v["base"], v["joined"]))) | v["read"] | v["left"] | wanted
        try:
            lists, faces = model_hands.mitten([v, *p["poses"]], p["normals"], p["faces"], fixed)
        except model_hands.NotApplicable:
            continue
        p["vertices"], *p["poses"] = lists
        p["normals"], p["faces"] = drop_unused_normals(p["normals"], faces, wanted_colours)


# --- Checks -------------------------------------------------------------------------------------------------------

def check_model(data, result, face_done):
    """The skeleton, the joints and the bounds of the result; every vertex must still be read where it was written."""
    before, after = read_model(data), read_model(result)
    assert data[:0x10] == result[:0x10] and len(before) == len(after), "header changed"
    for old, new in zip(before, after):
        assert old["entry"][0x14:] == new["entry"][0x14:] and old["empty"] == new["empty"], "skeleton changed"
        if new["empty"]:
            continue
        a, b = old["vertices"], new["vertices"]
        if not (face_done and new["index"] >= model_faces.HEAD[0]):     # those are checked by model_faces
            assert all(a[k] == b[k] for k in ("first", "n_scratch", "scratch", "n_shared", "shared", "joints"))
            joined = max(0, a["joined"] - a["base"])
            assert a["own"][:joined] == b["own"][:joined], "joined vertices changed"
            if new["normals"] is not None:
                assert all(old["normals"][k] == new["normals"][k] for k in ("first", "joints"))
        assert all(len(pose["own"]) == len(b["own"]) for pose in new["poses"]), "poses of different sizes"
        end = b["base"] + len(b["own"])
        assert all(v < end for f in new["faces"] or () for v in f.corners), "corner out of bounds"
    if not face_done:
        for skipped in (None, *OPTIONAL_PARTS):
            assert shared_reads(before, skipped) == shared_reads(after, skipped), "a part reads another value"
    assert packet_bytes(after) <= MAX_PACKETS, "too many polygons"
    return after


def shared_reads(parts, skipped):
    """Plays the slots in drawing order: for each value a part reads from another one, which part wrote what."""
    out = {}
    for stream in ("vertices", "normals"):
        slots = {}
        for p in parts:
            i, s = p["index"], None if p["empty"] else p[stream]
            if s is None or i == skipped:
                continue
            out.update({(stream, i, "copy", slot): slots.get(slot) for slot in s["copied"]})
            slots.update({slot: (i, "copy", slot) for slot in range(s["base"])})
            slots.update({s["base"] + k: (i, v[:3]) for k, v in enumerate(s["own"])})
            out.update({(stream, i, "joint", slot): slots.get(slot) for slot in s["read"]})
            slots.update({slot: (i, "left", slot) for slot in s["left"]})
    return out


# --- The file -----------------------------------------------------------------------------------------------------

def lighten(data, pairs):
    """(lighter model, whether its face was simplified). One pose a hand if two do not fit. pairs: see model_quads."""
    for count in (2, 1):
        parts = read_model(data)
        for p in parts:
            if not p["empty"]:
                keep_two_poses(p, count)
        make_mittens(parts)
        try:
            picture = model_faces.simplify(parts)
        except model_faces.NotApplicable:
            picture = None
        result = write_model(data[:0x10], parts)
        if len(result) <= MAX_MODEL:
            break
    assert len(result) <= MAX_MODEL, "model too large"
    after = check_model(data, result, picture is not None)
    assert picture is None or model_faces.same_picture(picture, model_faces.picture(after)), "face badly written"
    model_quads.join(after, pairs)
    joined = write_model(data[:0x10], after)
    check_model(result, joined, False)
    return joined, picture is not None


def rewrite(data):
    """A guest model, light already: every pose and polygon is kept, only the storage is made smaller."""
    before = read_model(data)
    result = write_model(data[:0x10], before)
    after = check_model(data, result, False)
    assert all(old["empty"] or old["faces"] == new["faces"] for old, new in zip(before, after))
    assert len(result) <= MAX_MODEL, "model too large"
    return result


def main():
    exe, bank = work("TTT.EXE").read_bytes(), work("bankedroms.bin").read_bytes()
    archives = [archive_entries(exe, bank, index) for index in ARCHIVES]
    # some entries are empty: they keep their number
    originals = [bank[start & ~3:(start & ~3) + size] if size >= 16 else b"" for a in archives for start, size in a]
    pairs, workers = model_quads.read_pairs(), min(WORKERS, os.cpu_count() or 1)
    jobs = [(data, pairs.get(k, {})) for k, data in enumerate(originals) if data]
    with ProcessPoolExecutor(workers, mp_context=multiprocessing.get_context("spawn")) as pool:
        done = iter(list(pool.map(lighten, *zip(*jobs))))
    lighter = [next(done) if data else (b"", False) for data in originals]
    guest_models = [rewrite(data) for _, data in sorted(guests.load()["models"].items())]
    models = [data for data, _ in lighter] + guest_models

    table, body = [], bytearray()
    start = -(-(16 + 8 * len(models)) // SECTOR) * SECTOR
    for data in models:
        table += (start + len(body), len(data)) if data else (0, 0)
        body += data + bytes(-len(data) % SECTOR)
    head = struct.pack(f"<4sHHII{len(table)}I", b"3DMK", 1, len(guest_models), *map(len, archives), *table)
    work("ttt-models.bin").write_bytes(head.ljust(start, b"\0") + body)
    print(f"ttt-models.bin: {len(models)} models, {sum(face for _, face in lighter)} simplified faces, "
          f"{(start + len(body)) // 1024} KB")


if __name__ == "__main__":
    main()

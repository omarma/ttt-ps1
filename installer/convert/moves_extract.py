"""Move tables of the arcade game, as they are after moves_init(); writes ttt-moves.bin. The PS1 game reads ttt-moveset.bin
(moves_build.py) instead: this file is only on the disc to leave the others at their tested places.

simulate_moves_init() does the work of moves_init() on the tables of TTT.EXE. The file then holds what at least 20
fighters share, and one packet per move table (0 to 32) with the rest. In both, a list that ends like another one is
stored once.

File (little endian, blocks aligned on 2,048 bytes):
  header   "MOVE", place and size of the common block u32, numbers of common moves, hits and reactions u16, number of
           tables u16, size of the resident part of the common block u32, 0; then {place u32, size u32} of each packet
  common   u32 x 14: size of the resident part, numbers of moves, hits and reactions, places inside the resident part of
           the moves, cancels, properties, u16 lists, base table and poses, then places of the resident part, the hits
           and the reactions; the base table gives for each logical move the common move that most fighters use (u16)
  packet   u32 size of the resident part, u16 x 4 (moves, hits, reactions, deltas), u32 x 8: places inside the resident
           part of the moves, cancels, properties and u16 lists, places of the deltas, resident part, hits and
           reactions; a delta is {logical move u16, move u16}: the common moves first, then those of the packet
Bit 31 of a place in a move: relative to the packet instead of the common block."""
import collections
import struct
from types import SimpleNamespace

from . import guests
from .paths import work
from .symbols import address

MAGIC = 0x45564F4D          # "MOVE"
SECTOR = 2048
COMMON_MIN = 20             # a move used by that many tables goes to the common block
TABLES, LOGICAL = guests.TABLES_ARCADE, guests.LOGICAL_ARCADE
LOGICAL_PADDED = (LOGICAL + 31) // 32 * 32
MOVES = 7326
CANCELS = 33440
HITS = 4170                 # 4147, and 23 more used by moves 7295 to 7325
PROPERTIES = 6006
U16S = 5754 * 2
REACTIONS = 1425
POSES = 434
ANIM_TABLE = 0x3000000      # in the banked ROM: {address u32, size u32} of each animation
PROTECTION = 0x2651         # value given by the protection of the arcade board
CURVES = 0x8002A9E0         # curves that the reactions point to
NONE = 0xFFFFFFFF

# bytes per entry, and the first u16 of the last entry of a list
LISTS = {"cancels": (14, 0x8000), "hits": (10, 0xFFFF), "properties": (4, 0), "u16": (2, 0xFFFF)}


def align4(n):
    return (n + 3) & ~3


def align_sector(n):
    return (n + SECTOR - 1) // SECTOR * SECTOR


def exe_bytes(exe, va, size):
    """Bytes of the arcade program (TTT.EXE) at an address."""
    start = 0x800 + va - 0x80010000
    return exe[start:start + size]


def animation_address(entry):
    """Address in the banked ROM of an entry of the animation table."""
    if entry >> 28 == 9:
        return (entry + PROTECTION + 0xE678B + 0x70000000) & 0xFFFFFFFF
    if entry >> 28 == 10:
        return (entry + 0x63000000) & 0xFFFFFFFF
    return entry


def simulate_moves_init(exe, bank, guest_data=None):
    """The tables of the game after moves_init(), with the moves of the guests added when `guest_data` is given:
    (physical move of each logical move, by table; moves; cancels; hits; properties; u16 lists; [reactions]; animation
    of each pose). The curves of a reaction become offsets from CURVES."""
    def table(name, size):
        return exe_bytes(exe, address(name), size)

    index = list(struct.iter_unpack(f"<{LOGICAL}H", table("move_index_by_char", TABLES * LOGICAL * 2)))
    moves = bytearray(table("moves", MOVES * 52))
    cancels = table("cancels", CANCELS * 14)
    hits = bytearray(table("hit_lists", HITS * 10))
    properties = table("move_props", PROPERTIES * 4)
    u16s = table("move_u16_lists", U16S * 2)

    for move in range(0, MOVES * 52, 52):
        anim, = struct.unpack_from("<I", moves, move)
        at = animation_address(struct.unpack_from("<I", bank, ANIM_TABLE + anim * 8)[0])
        struct.pack_into("<I", moves, move, at)
        moves[move + 0x18] = bank[at & ~3]              # number of frames: first byte of the animation

        # move_props_hit_damage_add(), to the bit: property 0x18 adds to the damage of the hits, twice for the first one
        prop, = struct.unpack_from("<I", moves, move + 0x20)
        first, = struct.unpack_from("<H", moves, move + 0x14)
        while prop != NONE:
            kind, value = struct.unpack_from("<2H", properties, prop * 4)
            if kind == 0:
                break
            if value >> 8 == 0x18:
                def add(hit):
                    damage, = struct.unpack_from("<H", hits, hit * 10 + 2)
                    struct.pack_into("<H", hits, hit * 10 + 2, (damage + (value & 0xFF)) & 0xFFFF)

                add(first)
                if struct.unpack_from("<H", hits, first * 10)[0] != 0xFFFF:
                    hit = first
                    while True:
                        add(hit)
                        hit += 1
                        if struct.unpack_from("<H", hits, hit * 10)[0] == 0xFFFF:
                            break
            prop += 1

    poses = [NONE if k == -1 else struct.unpack_from("<I", moves, k * 52)[0]
             for k in struct.unpack(f"<{POSES}h", table("pose_lists", POSES * 2))]

    reactions = []
    raw = table("reaction_sets", REACTIONS * 56)
    for i in range(REACTIONS):
        record = bytearray(raw[i * 56:(i + 1) * 56])
        for field in (0x04, 0x0C, 0x14, 0x18):
            pointer, = struct.unpack_from("<I", record, field)
            assert pointer == 0 or 0 <= pointer - CURVES < 0x1000, f"curve of reaction {i}: {pointer:#x}"
            struct.pack_into("<I", record, field, pointer - CURVES if pointer else NONE)
        reactions.append(bytes(record))

    tables = index, bytes(moves), cancels, bytes(hits), properties, u16s, reactions
    if guest_data is not None:
        tables = guests.add(guest_data, *tables)
    return (*tables, poses)


def read_list(data, size, first, last):
    """Entries of `size` bytes from number `first`, up to the one that starts with the u16 `last`: a tuple of bytes."""
    end, out = struct.pack("<H", last), []
    for at in range(first * size, len(data), size):
        out.append(data[at:at + size])
        if out[-1][:2] == end:
            break
    return tuple(out)


def _stack(lists, known):
    """Puts lists one after the other, except those of `known`; a list that ends another one shares its entries.
    Returns the entries and {list: its place}, for every end of a list."""
    entries, places = [], {}
    for entry_list in sorted(set(lists), key=lambda l: (-len(l), l)):
        if entry_list in places or entry_list in known:
            continue
        for k in range(len(entry_list)):
            if entry_list[k:] not in known:
                places.setdefault(entry_list[k:], len(entries) + k)
        entries += entry_list
    return entries, places


def _join(parts):
    """The parts one after the other, each padded to 4 bytes, and their places."""
    out, places = bytearray(), []
    for part in parts:
        places.append(len(out))
        out += part
        out += bytes(-len(out) % 4)
    return out, places


def _pack(moves, record_of, lists_of, reactions, common=None):
    """Moves of a block with their lists and reactions, except what `common` (the common block) already holds."""
    out = SimpleNamespace(places={}, entries={}, reactions={}, moves=bytearray())
    known = common.places if common else dict.fromkeys(LISTS, {})
    known_reactions = common.reactions if common else {}
    own = 0x80000000 if common else 0
    lists = {m: dict(lists_of(m)) for m in moves}

    def reaction(old):
        content = reactions[old]
        if content in known_reactions:
            return known_reactions[content]
        return len(known_reactions) + out.reactions.setdefault(content, len(out.reactions))

    for m in moves:
        lists[m]["hits"] = tuple(
            struct.pack("<5H", condition, damage, reaction(r1), reaction(r2), threshold)
            for condition, damage, r1, r2, threshold in (struct.unpack("<5H", hit) for hit in lists[m]["hits"]))
    for name in LISTS:
        out.entries[name], out.places[name] = _stack([l[name] for l in lists.values() if l[name]], known[name])

    def place(m, name):
        content = lists[m][name]
        if content is None:
            return NONE
        if content in known[name]:
            return known[name][content] * LISTS[name][0]
        return own | out.places[name][content] * LISTS[name][0]

    for m in moves:
        record = bytearray(record_of(m))
        hit_list = lists[m]["hits"]
        hit = (known["hits"][hit_list] if hit_list in known["hits"] else
               (len(common.entries["hits"]) if common else 0) + out.places["hits"][hit_list])
        struct.pack_into("<I", record, 0x0C, place(m, "cancels"))
        struct.pack_into("<H", record, 0x14, hit)
        struct.pack_into("<2I", record, 0x1C, place(m, "u16"), place(m, "properties"))
        out.moves += record
    return out


def build(exe, bank):
    """Contents of ttt-moves.bin."""
    index, moves, cancels, hits, properties, u16s, reactions, poses = simulate_moves_init(exe, bank)
    raw = {"cancels": cancels, "hits": hits, "properties": properties, "u16": u16s}
    lists = {name: {} for name in LISTS}

    def record_of(m):
        return moves[m * 52:(m + 1) * 52]

    def lists_of(m):
        cancel, hit, u16, prop = struct.unpack("<12xI4xH6xII16x", record_of(m))
        for name, first in (("cancels", cancel), ("hits", hit), ("u16", u16), ("properties", prop)):
            if first == NONE:
                yield name, None
                continue
            if first not in lists[name]:
                lists[name][first] = read_list(raw[name], LISTS[name][0], first, LISTS[name][1])
            yield name, lists[name][first]

    base = [collections.Counter(row[k] for row in index).most_common(1)[0][0] for k in range(LOGICAL)]
    users = collections.Counter(m for row in index for m in set(row))
    shared = sorted({m for m, n in users.items() if n >= COMMON_MIN} | set(base))
    number = {m: i for i, m in enumerate(shared)}
    common = _pack(shared, record_of, lists_of, reactions)

    def parts(block):
        return [block.moves, *(b"".join(block.entries[name]) for name in ("cancels", "properties", "u16"))]

    padded = [number[m] for m in base] + [0] * (LOGICAL_PADDED - LOGICAL)
    resident, inside = _join([*parts(common), struct.pack(f"<{LOGICAL_PADDED}H", *padded),
                              struct.pack(f"<{POSES}I", *poses)])
    resident_size = len(resident)
    counts = len(shared), len(common.entries["hits"]), len(common.reactions)
    block, places = _join([bytes(56), resident, b"".join(common.entries["hits"]), b"".join(common.reactions)])
    struct.pack_into("<14I", block, 0, resident_size, *counts, *inside, *places[1:], 0)
    blocks = [block]

    for row in index:
        own = sorted(set(row) - set(number))
        packet = _pack(own, record_of, lists_of, reactions, common)
        own_number = {m: len(shared) + i for i, m in enumerate(own)}
        deltas = [struct.pack("<2H", k, number[m] if m in number else own_number[m])
                  for k, m in enumerate(row) if m != base[k]]
        resident, inside = _join(parts(packet))
        block, places = _join([bytes(48), resident, b"".join(packet.entries["hits"]), b"".join(packet.reactions),
                               b"".join(deltas)])
        struct.pack_into("<I4H8I", block, 0, len(resident), len(own), len(packet.entries["hits"]),
                         len(packet.reactions), len(deltas), *inside, places[4], *places[1:4])
        blocks.append(block)

    image, directory = bytearray(align_sector(28 + TABLES * 8)), []
    for block in blocks:
        directory.append((len(image), len(block)))
        image += block + bytes(align_sector(len(block)) - len(block))
    struct.pack_into("<3I4H2I", image, 0, MAGIC, *directory[0], *counts, TABLES, resident_size, 0)
    for t, entry in enumerate(directory[1:]):
        struct.pack_into("<2I", image, 28 + t * 8, *entry)
    return bytes(image)


def main():
    image = build(work("TTT.EXE").read_bytes(), work("bankedroms.bin").read_bytes())
    work("ttt-moves.bin").write_bytes(image)
    print(f"ttt-moves.bin: {len(image)} bytes, {TABLES} move tables")


if __name__ == "__main__":
    main()

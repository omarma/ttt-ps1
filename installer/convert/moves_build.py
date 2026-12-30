"""Moves of the fights: writes ttt-moveset.bin, read by src/port/moves_set.c, which keeps only the part a match needs.

The tables of the arcade game after moves_init() with those of the guests, laid flat, where equal lists are merged; then
the moves that each move table can reach with each partner (anims_build.py) and all those that may follow them: the
computer reads the record of a move before it tests its conditions. The repeated parts of the guests' cancels are shared
(table_sharing.py): an entry 0x800D whose number is above the 782 entries of cancels_shared calls a group stored at the
end of the table of cancels.

File (little endian, sections aligned on 2,048 bytes):
  header     "MSE4", tables, numbers of moves, cancels, hits, properties, u16 lists, reactions, then places: index, own,
             inflicted, moves, cancels, hits, properties, u16 lists, reactions, poses; then for each kind of list: size
             of an entry u8, place of the field in the move u8, end mark u16; then places: voices, loading
  index      physical move u16 of each of the 5,792 logical moves, for each table
  own        one bit per logical move, for each table with any partner; inflicted: the same for each pair (table, table
             of the opponent)
  voices     a block of 1,024 bytes per guest: 5 offsets u16 (cries when knocked out, when waiting, when hit, table of
             the sound sequences, events), then these lists as the game reads them (char_voice_table)
  loading    all that is read when a match loads, compressed, in one go (see loading_section()); the flat sections only
             serve the moves read outside of that set
"""
import struct

from . import guests, lz4, table_sharing
from .anims_build import LOGICAL, SHARED, TABLES, Moves, reachable_moves
from .moves_extract import NONE, SECTOR, align_sector, read_list, simulate_moves_init
from .paths import work

CALL, CALL_END, END = 0x800D, 0x800E, 0x8000    # kinds of cancels: call of a group, end of a group, end of a list
CHUNK_SIZE, CHUNKS_MAX = 8192, 200              # same names in src/port/moves_set.c
VOICE_SIZE = 1024
# kind of list: bytes per entry, place of the field in the move and its format, first u16 of the last entry
LISTS = {"chains": (14, 0x0C, "<I", END), "hits": (10, 0x14, "<H", 0xFFFF),
         "properties": (4, 0x20, "<I", 0), "u16": (2, 0x1C, "<I", 0xFFFF)}


def _share_groups(lists, users):
    """Shares the repeated parts of the guests' cancels, in place; returns the groups."""
    arcade = {first for first, guest in users if not guest}
    own = sorted(first for first in lists if first not in arcade and len(lists[first]) > 4)
    shorter, groups = table_sharing.share([lists[first] for first in own])
    lists.update(zip(own, shorter))
    return groups


def _append_groups(table, groups):
    """Adds the groups after all the lists, where moves_set.c finds them without going back, and writes their numbers in
    the entries that call them."""
    known, places = {}, {}
    for g in sorted(range(len(groups)), key=lambda g: -len(groups[g])):
        if groups[g] not in known:
            known.update((groups[g][k:], len(table) + k) for k in range(len(groups[g]) - 1))
            table += groups[g]
        places[g] = known[groups[g]]
    for i, entry in enumerate(table):
        kind, test, group = struct.unpack_from("<HB3xH", entry)
        if kind == CALL and test == table_sharing.MARK:
            table[i] = entry[:2] + b"\0" + entry[3:6] + struct.pack("<H", places[group]) + entry[8:]
    assert len(table) < 1 << 16


def read(bank):
    """(physical move of each logical move, by table; moves; {kind of list: entries}; reactions; animation of each
    pose), where equal lists and equal reactions are merged."""
    guest_data = guests.load()
    index, moves, cancels, hits, properties, u16s, reactions, poses = simulate_moves_init(
        work("TTT.EXE").read_bytes(), bank, guest_data)
    unique = {}
    number = [unique.setdefault(r, len(unique)) for r in reactions]
    hits = b"".join(struct.pack("<5H", condition, damage, number[r1], number[r2], threshold)
                    for condition, damage, r1, r2, threshold in struct.iter_unpack("<5H", hits))
    raw = {"chains": cancels, "hits": hits, "properties": properties, "u16": u16s}
    moves, out = bytearray(moves), {}
    count, first_guest = len(moves) // 52, min(guest_data["moves"])
    for name, (size, field, form, last) in LISTS.items():
        def first_of(m):
            return struct.unpack_from(form, moves, m * 52 + field)[0]

        lists = {}
        for m in range(count):
            first = first_of(m)
            if first != NONE and first not in lists:
                lists[first] = read_list(raw[name], size, first, last)
        groups = []
        if name == "chains":
            groups = _share_groups(lists, {(first_of(m), m >= first_guest) for m in range(count)})
        # the lists that do not end another one stay in their order: the moves of a character are neighbours there, and
        # fewer sectors are read
        kept, places = [], {}
        for first in sorted(lists, key=lambda first: -len(lists[first])):
            entries = lists[first]
            if entries not in places:
                kept.append(first)
                for k in range(len(entries)):
                    places.setdefault(entries[k:], (first, k))
        table, start = [], {}
        for first in sorted(kept):
            start[first] = len(table)
            table += lists[first]
        for m in range(count):
            first = first_of(m)
            if first != NONE:
                head, k = places[lists[first]]
                struct.pack_into(form, moves, m * 52 + field, start[head] + k)
        if groups:
            _append_groups(table, groups)
        out[name] = b"".join(table)
    return index, bytes(moves), out, list(unique), poses


def move_sets(graph, index, moves, chains):
    """Sets of logical moves that a match keeps: (own[t][table of the partner], inflicted[t][table of the opponent]).
    `graph` is a Moves."""
    def group(i):
        out = set()
        while True:
            kind, move = struct.unpack_from("<H4xH", chains, i * 14)
            if kind == CALL_END:
                return out
            out.add(move)
            i += 1

    def named(first, t):
        out, i, before = set(), first, None
        while True:
            kind, test, move = struct.unpack_from("<HB3xH", chains, i * 14)
            if kind == CALL:
                out |= graph.shared_moves(move) if move < SHARED else group(move)
            elif graph.allows(test, t):
                out.add(move)
            if kind == END:
                break
            before = move if kind != CALL else None
            i += 1
        # the computer reads the last cancel, and the cancels of its move, whatever the character
        if before is not None:
            out.add(before)
        return {k for k in out if k < LOGICAL}

    neighbours = []
    for t in range(TABLES):
        known, row = {}, []
        for k in range(LOGICAL):
            first, = struct.unpack_from("<I", moves, index[t][k] * 52 + 12)
            if first not in known:
                known[first] = named(first, t)
            row.append(known[first])
        neighbours.append(row)

    def extend(t, kept):
        return kept.union(*(neighbours[t][k] for k in kept))

    own, inflicted = reachable_moves(graph)
    return tuple([[extend(t, s) for s in row] for t, row in enumerate(sets)] for sets in (own, inflicted))


def _voice_block(sounds, count):
    """Cries and sound sequences of a guest: they follow the `count` entries of 12 bytes of its sound table."""
    at = 12 * count + 12
    lists = []
    for n in struct.unpack_from("<3H", sounds, 12 * count):         # knocked out, hit, waiting
        lists.append(sounds[at:at + 2 * n])
        at += 2 * n
    sequences, events = struct.unpack_from("<2H", sounds, at)
    at += 4
    lists.append(sounds[at:at + 2 * sequences])
    lists.append(sounds[(at + 2 * sequences + 3) & ~3:])
    assert len(lists[4]) == 4 * events
    block, places = bytearray(12), []
    for i in (0, 2, 1, 3, 4):                                       # order of char_voice_table
        block += bytes(-len(block) % 4)
        places.append(len(block))
        block += lists[i]
    struct.pack_into("<5H", block, 0, *places)
    assert len(block) <= VOICE_SIZE
    return bytes(block) + bytes(VOICE_SIZE - len(block))


def loading_section(index, own, inflicted, arrays):
    """Section read by moves_ps1_match_build(): places u32 of the blocks of the tables (one more than there are tables),
    then of the chunks (one more too), from the start of the section; then the LZ4 blocks, aligned on 4 bytes.

    Block of a table: index as u16 differences, moves inflicted by each opponent, own moves with each partner (bits).
    Chunks of the arrays (moves, cancels, hits, properties, u16 lists, reactions): as many entries as stream() handles
    at once, and the next one."""
    blocks = []
    for t in range(TABLES):
        differences = ((a - b) & 0xFFFF for a, b in zip(index[t], (0, *index[t])))
        blocks.append(struct.pack(f"<{LOGICAL}H", *differences) + b"".join(inflicted[t] + own[t]))
    for data, size in arrays:
        count, step = len(data) // size, CHUNK_SIZE // (32 * size) * 32
        data += bytes(size)
        blocks += [data[i * size:(min(count, i + step) + 1) * size] for i in range(0, count, step)]
    assert len(blocks) - TABLES < CHUNKS_MAX
    places, body = [4 * (len(blocks) + 2)], bytearray()
    for block in blocks:
        body += lz4.compress(block)
        body += bytes(-len(body) % 4)
        places.append(4 * (len(blocks) + 2) + len(body))
    return struct.pack(f"<{len(blocks) + 2}I", *places[:TABLES + 1], *places[TABLES:]) + body


def main():
    bank = guests.bank()
    index, moves, lists, reactions, poses = read(bank)
    own, inflicted = move_sets(Moves(bank), index, moves, lists["chains"])

    def bits(kept):
        return sum(1 << k for k in kept).to_bytes((LOGICAL + 31) // 32 * 4, "little")

    with_any = b"".join(bits(set().union(*row)) for row in own)
    own, inflicted = ([[bits(s) for s in row] for row in sets] for sets in (own, inflicted))
    voices = guests.load()["voices"]
    arrays = [(moves, 52), *((lists[name], LISTS[name][0]) for name in LISTS), (b"".join(reactions), 56)]
    image = bytearray(SECTOR)

    def section(data):
        at = len(image)
        image.extend(data + bytes(align_sector(len(data)) - len(data)))
        return at

    places = [section(b"".join(struct.pack(f"<{LOGICAL}H", *row) for row in index)),
              section(with_any),
              section(b"".join(b"".join(row) for row in inflicted)),
              *(section(data) for data, _ in arrays),
              section(struct.pack(f"<{len(poses)}I", *poses)),
              section(b"".join(_voice_block(voices[k][0], voices[k][2]) for k in sorted(voices))),
              section(loading_section(index, own, inflicted, arrays))]
    counts = [len(data) // size for data, size in arrays]
    struct.pack_into("<4s17I", image, 0, b"MSE4", TABLES, *counts, *places[:10])
    for i, (size, field, _, last) in enumerate(LISTS.values()):
        struct.pack_into("<2BH", image, 72 + i * 4, size, field, last)
    struct.pack_into("<2I", image, 88, *places[10:])
    work("ttt-moveset.bin").write_bytes(image)
    print(f"ttt-moveset.bin: {len(image)} bytes, {counts[0]} moves, {counts[1]} cancels")


if __name__ == "__main__":
    main()

"""Dr. Bosconovitch and Gon, from the player's Tekken 3 PS1 disc. To run before the other converters, which add the two
fighters to their files.

guests.pickle   dictionary read by the other converters through load():
    tables      {table: physical move of each of the 5,515 logical moves}
    moves       {number: (52 bytes, cancels, events, sounds)}, after the moves of the arcade game
    hit_runs    {number: [10 bytes]}
    rsets       {number: 56 bytes}, reactions to a blow
    models      {model number: 3DMK}
    voices      {voice: (directory, samples, number of samples, number of the one that says the name)}
    places      {model number: {image: (x, y, old x, old y, width, height)}}: textures moved from one game to the other
    anims       [(address, size)] of the animations written in ttt-banked.bin
    new_moves   physical moves of the logical moves 5515 and following
ttt-banked.bin  copy of bankedroms.bin with the animations and pictures of the guests in its free end, all zeros in the
                arcade game. The game reads it in place of the original; fixed places, known by src/port/guests.c.
                At the very end, the two pads of the options of Tekken 3, for the service menu (src/port/service.c).

Characters 36 and 37 (34 and 35 mean "none" and "random" in the menus), tables of moves 33 and 34, models 0x78 to 0x7B
(two costumes each). The moves that only a guest makes an opponent suffer become logical moves of their own, the same in
all the tables."""
import pickle
import struct
from collections import Counter

from . import guest_anims, guest_convert, guest_models, guest_pictures, tekken3_disc
from .paths import work

FREE, FREE_END = 0x032D0000, 0x037FF000
TEXTURES, TEXTURE_SIZE = FREE, 0xC000                               # four costumes
THUMBNAILS, THUMBNAIL_SIZE = TEXTURES + 4 * TEXTURE_SIZE, 0x1000
PORTRAITS, PORTRAIT_SIZE = THUMBNAILS + 2 * THUMBNAIL_SIZE, 0xA000
CLOUD = PORTRAITS + 2 * PORTRAIT_SIZE                               # of Gon
NAMES, NAME_SIZE = CLOUD + 0x7000, 0x400
ANIMATIONS = CLOUD + 0x8000
PADS = 0x037F8000                                                   # PORT_PAD_PICTURES in src/port_ps1.h
LOGICAL_ARCADE, LOGICAL = 5515, 5792                                # SET_LOGICAL in src/port/moves_set.c
TABLES_ARCADE, TABLES = 33, 35
CHARACTERS = {36: 33, 37: 34}                                       # character: table of moves


def load():
    """The data of the guests."""
    return pickle.loads(work("guests.pickle").read_bytes())


def bank():
    """The banked ROMs, guests included."""
    return work("ttt-banked.bin").read_bytes()


def base(table):
    """Table compared with the key tests of the cancels: none for a guest (port_key_table)."""
    return 0x7F if table >= TABLES_ARCADE else table


def _new_logical_moves(data):
    """Replaces the provisional numbers of what only a guest makes others suffer, 0x4000 | n (Dr. Bosconovitch) and
    0x6000 | n (Gon), by new logical moves; returns their physical moves."""
    known = {}

    def number(x):
        return known.setdefault(x, LOGICAL_ARCADE + len(known)) if 0x4000 <= x < 0x8000 else x

    for r, reaction in sorted(data["rsets"].items()):
        moves = [number(x) for x in struct.unpack_from("<14H", reaction, 0x1C)]
        data["rsets"][r] = reaction[:0x1C] + struct.pack("<14H", *moves)
    for g, (move, cancels, *rest) in sorted(data["moves"].items()):
        cancels = bytearray(cancels)
        assert len(cancels) % 14 == 0 and cancels[-14:-12] == b"\0\x80", g
        for place in range(0, len(cancels), 14):
            kind, target = struct.unpack_from("<H4xH", cancels, place)
            if kind != 0x800D:
                struct.pack_into("<H", cancels, place + 6, number(target))
        data["moves"][g] = move, bytes(cancels), *rest
    assert LOGICAL_ARCADE + len(known) <= LOGICAL, len(known)
    return [data["tables"][33 if x < 0x6000 else 34][x & 0x1FFF] for x in known]


def _without_yoshimitsu(row, tables):
    """The moves that Dr. Bosconovitch does not have come from Yoshimitsu, his sword included. Each becomes the move
    that the most fighters have. Gon keeps those of Roger."""
    others = [moves for t, moves in enumerate(tables) if t != 15]
    return [Counter(moves[k] for moves in others).most_common(1)[0][0] if g == tables[4][k] else g
            for k, g in enumerate(row)]


def _curve_places(reaction):
    """The push curves of a reaction, from number + 1 (0: none) to place after D_8002A9E0, as moves_extract.py does."""
    reaction = bytearray(reaction)
    for field in (4, 0xC, 0x14, 0x18):
        curve, = struct.unpack_from("<I", reaction, field)
        struct.pack_into("<I", reaction, field, (curve - 1) * 20 if curve else 0xFFFFFFFF)
    return bytes(reaction)


def add(guests, tables, moves, cancels, hits, properties, sounds, reactions):
    """The tables that moves_extract.simulate_moves_init makes, with those of the guests at the end."""
    new = guests["new_moves"] + [tables[0][0]] * (LOGICAL - LOGICAL_ARCADE - len(guests["new_moves"]))
    rows = [*tables, _without_yoshimitsu(guests["tables"][33], tables), guests["tables"][34]]
    moves, cancels, hits, properties, sounds = map(bytearray, (moves, cancels, hits, properties, sounds))
    reactions = list(reactions)

    def put(table, data, size):
        if not data:
            return 0xFFFFFFFF
        table += data
        return (len(table) - len(data)) // size

    for g, (move, *lists) in sorted(guests["moves"].items()):
        assert g == len(moves) // 52, g
        move = bytearray(move)
        for field, table, data, size in zip((0x0C, 0x20, 0x1C), (cancels, properties, sounds), lists, (14, 4, 2)):
            struct.pack_into("<I", move, field, put(table, data, size))
        moves += move
    for number, entries in sorted(guests["hit_runs"].items()):
        assert number * 10 == len(hits), number
        hits += b"".join(entries)
    for number, reaction in sorted(guests["rsets"].items()):
        assert number == len(reactions), number
        reactions.append(_curve_places(reaction))
    return ([(*row, *new) for row in rows], *map(bytes, (moves, cancels, hits, properties, sounds)), reactions)


def main():
    disc = tekken3_disc.Disc(work("tekken3.txt").read_text(encoding="utf-8").strip())
    arcade = guest_convert.Arcade()
    slots, curves = guest_convert.match_slots(disc, arcade), guest_convert.match_curves(disc, arcade)
    data = {key: {} for key in ("tables", "moves", "hit_runs", "rsets", "models", "voices", "places")}
    rom = bytearray(arcade.bank)
    assert not any(rom[FREE:FREE_END]), "the end of bankedroms.bin is not free"

    def put(address, content, size):
        assert len(content) <= size, (hex(address), len(content), size)
        rom[address:address + len(content)] = content

    animations = []
    first = guest_convert.MOVE_COUNT, guest_convert.HIT_COUNT, guest_convert.REACTION_COUNT
    for n, guest in enumerate(guest_convert.GUESTS):
        costumes = disc.costumes(guest["character"])[:2]
        for c, costume in enumerate(costumes):
            model, _, archive = disc.costume_files(costume)
            number = guest["model"] + c
            data["models"][number], textures, data["places"][number] = guest_models.convert(
                model, tekken3_disc.archive_member(archive, 0), guest["extra_rows"])
            put(TEXTURES + (2 * n + c) * TEXTURE_SIZE, textures, TEXTURE_SIZE - 4)
        put(THUMBNAILS + n * THUMBNAIL_SIZE, guest_pictures.thumbnail(disc, guest["character"]), THUMBNAIL_SIZE)
        put(PORTRAITS + n * PORTRAIT_SIZE, guest_pictures.portrait(disc, guest["character"]), PORTRAIT_SIZE)
        put(NAMES + n * NAME_SIZE, guest_pictures.name(guest["name"]), NAME_SIZE)
        codes = guest_convert.voice_codes(disc, guest["voice_t3"])
        moves = guest_convert.Converter(disc, arcade, slots, curves, guest, codes, animations, *first).convert()
        first = first[0] + len(moves.moves), first[1] + len(moves.hits), first[2] + len(moves.reactions)
        data["tables"][guest["table"]] = moves.row
        data["moves"].update(moves.moves)
        data["hit_runs"].update(moves.hits)
        data["rsets"].update(moves.reactions)
        _, header, archive = disc.costume_files(costumes[0])
        data["voices"][guest["voice"]] = guest_convert.convert_voices(
            disc, guest, header, tekken3_disc.archive_member(archive, 2), moves.scripts)
    put(NAMES + 2 * NAME_SIZE, guest_pictures.name("DR.B"), NAME_SIZE)      # for the menus, which halve the names
    put(CLOUD, guest_pictures.cloud(disc), NAMES - CLOUD)
    put(PADS, guest_pictures.pads(disc), FREE_END - PADS)                   # for the service menu

    end, places, addresses = ANIMATIONS, {}, []
    for frames in animations:
        content = guest_anims.encode_ttt(frames)
        if content not in places:
            assert len(frames) < 256 and end + len(content) + 0x130 <= PADS
            put(end, content, len(content))
            places[content] = end
            end += len(content)
        addresses.append(places[content])
    for g, (move, *lists) in data["moves"].items():
        animation, = struct.unpack_from("<I", move)
        data["moves"][g] = struct.pack("<I", addresses[animation]) + move[4:], *lists
    data["anims"] = [(address, len(content)) for content, address in places.items()]
    data["new_moves"] = _new_logical_moves(data)
    work("ttt-banked.bin").write_bytes(rom)
    work("guests.pickle").write_bytes(pickle.dumps(data, protocol=4))
    print(f"guests: {len(data['moves'])} moves, {len(places)} animations, {(end - FREE) // 1024} KB in the banked ROMs")


if __name__ == "__main__":
    main()

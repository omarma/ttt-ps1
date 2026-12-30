"""Animations of the fights as curves: writes ttt-animc.bin, read by src/port/anims_curves.c.

1. encodes every animation of the banked ROM at 5 levels of quality (native/anim_coder.c, which reads each one back with
   the decoder of the game: the root is exact, the error of the bones is measured);
2. finds the animations that each move table can reach with each partner, and those that each opponent inflicts on it;
3. chooses the level of each animation in 14 profiles, from the finest to the most compact, from its probable use
   (data/anim_usage.txt): the game loads the first profile whose animations fit in memory;
4. writes the file.

File (little endian, sections aligned on 2,048 bytes):
  header     "ACP3", number of animations, profiles, tables, then places: codes, keys, order, profiles (and the distance
             between two of them), own, inflicted, loading
  codes      19 x 41 Huffman code lengths
  keys       ROM address u32 of each animation, ascending (the rank of an animation is its place here)
  order      ranks u16, from the most probable use to the least
  profiles   for each: size in words u16 x n, then place in the file u32 x n
  own        one bit per animation (whole 32-bit words), for each move table with any partner: those it plays, and
             the rare reactions that only the pair inflicts
  inflicted  the same for each pair (table, table of the opponent)
  loading    what the game reads when a match loads, in one go (see loading_section())
  records    by level, in the order of the addresses; then, for each of the profiles in COPIES (those the game nearly
             always takes), its animations laid out for the disc (see disc_layout())
"""
import os
import random
import struct
from concurrent.futures import ThreadPoolExecutor
from heapq import heapify, heappop, heappush

import numpy as np

from . import guests, lz4, native
from .anims_extract import animation_sizes
from .moves_extract import SECTOR, align_sector, exe_bytes, simulate_moves_init
from .paths import DATA, work
from .symbols import address

LEVELS = 5
TABLES, LOGICAL = guests.TABLES, guests.LOGICAL
MOKUJIN = 15                    # plays with the moves of the others
SHARED = 782                    # entries of cancels_shared (SHARED_COUNT in src/port/moves_set.c)
THROWS = 560
CODE_TABLES, SYMBOLS, CODE_MAX = 19, 41, 15     # AC_TABLES, AC_SYMS, AC_MAXLEN in src/port/anim_curves.h
BYTE_COSTS = [10 ** (-5.2 + 0.28 * i) for i in range(14)]   # of each profile, in (use x error)
RECORD_MAX = 12288              # a larger record does not fit in the work cache of the game
START = {0, 1, 2, 3, 4, 5, 6, 7, 56, *range(0x1288, 0x1296), 0x154C, 0x154D}   # moves the game starts by itself
POSES = 0x8019E610, 0x8019F0C8, 0x8019F5D0      # poses of two partners: entrances, winners, losers of the match
COPIES = range(9, 14)           # FIRST_PROFILE and PROFILES in src/port/anims_curves.c
BATCH = 64                      # animations encoded by one call: about 20 MB of memory each
WORKERS_MAX = 12


def code_lengths(counts):
    """Huffman code lengths of one table of symbols, 15 bits at most. Every symbol gets a code; between equal weights
    the lowest number goes first."""
    while True:
        heap, parent = [(n + 1, i) for i, n in enumerate(counts)], {}
        heapify(heap)
        root = 2 * SYMBOLS - 2
        for node in range(SYMBOLS, root + 1):
            (a, i), (b, j) = heappop(heap), heappop(heap)
            parent[i] = parent[j] = node
            heappush(heap, (a + b, node))
        depth = {root: 0}
        for node in range(root - 1, -1, -1):
            depth[node] = depth[parent[node]] + 1
        if max(depth.values()) <= CODE_MAX:
            return bytes(depth[i] for i in range(SYMBOLS))
        counts = [n // 2 for n in counts]


def encode(bank, sizes):
    """(code lengths, for each level [(record, mean error)] in the order of `sizes`)"""
    batches, packed = list(sizes.items()), []
    for i in range(0, len(batches), BATCH):
        batch = [(at, size + 3 & ~3) for at, size in batches[i:i + BATCH]]
        packed.append((len(batch), struct.pack("<I", len(batch))
                       + b"".join(struct.pack("<I", size) + bank[at:at + size] for at, size in batch)))
    symbols, levels = CODE_TABLES * SYMBOLS, []
    with ThreadPoolExecutor(min(os.cpu_count() or 1, WORKERS_MAX)) as pool:
        fits = list(pool.map(lambda p: native.call("anim_fit", p[1]), packed))
        used = sum(np.frombuffer(fit, "<u4", symbols).astype(np.int64) for fit in fits)
        codes = b"".join(code_lengths(row.tolist()) for row in used.reshape(CODE_TABLES, SYMBOLS))
        blocks = [codes + b"\0" + data + fit[symbols * 4:] for (_, data), fit in zip(packed, fits)]
        for level in range(LEVELS):
            records = []
            for (count, _), out in zip(packed, pool.map(lambda b: native.call("anim_write", b, level), blocks)):
                at = 0
                for _ in range(count):
                    size, mean, _largest = struct.unpack_from("<3I", out, at)
                    records.append((out[at + 12:at + 12 + size], mean / 16))
                    at += 12 + size
                assert at == len(out)
            levels.append(records)
    return codes, levels


class Moves:
    """Graph of the moves, by table: what may follow each one, the reactions it inflicts, its animation.

    table_of[c]          move table of character c
    anim[t][k]           address of the animation of logical move k of table t
    chains[t][k]         moves that may follow it
    relays[t][k]         {(test, move)}: when k calls the partner in, the move that the partner starts, in its own table
    inflicted[t][k]      reactions of the opponent it hits or throws
    poses[t, u]          moves that fighter_pair_pose_find() gives table t beside a partner of table u, in any costume"""

    def __init__(self, bank):
        exe = work("TTT.EXE").read_bytes()
        index, moves, cancels, hits, _, _, reactions, _ = simulate_moves_init(exe, bank, guests.load())
        # char_variants: 8 costumes per character; the tenth byte of a record is its move table (char_table_of)
        self.table_of = []
        for c in range(34):
            record, = struct.unpack("<I", exe_bytes(exe, address("char_variants") + c * 32, 4))
            self.table_of.append(exe_bytes(exe, record, 10)[9])
        self.table_of += [None, None, *guests.CHARACTERS.values()]      # 34 and 35: menu numbers without a character
        self.characters = [{c for c, u in enumerate(self.table_of) if u == t} for t in range(TABLES)]
        self.poses = {}
        for at in POSES:                # rows {character, costume, move, x, z, angle}, twice, then 4 bytes
            while True:
                a, _, move_a, b, _, move_b = struct.unpack("<2hH6x2hH10x", exe_bytes(exe, at, 28))
                if -1 in (a, b):
                    break
                t, u = self.table_of[a], self.table_of[b]
                self.poses.setdefault((t, u), set()).add(move_a)
                self.poses.setdefault((u, t), set()).add(move_b)
                at += 28
        self.shared = exe_bytes(exe, address("cancels_shared"), SHARED * 14)
        # throw_rec_get_maybe(): the first 8 numbers come from throws_generic, the others from throws
        generic = exe_bytes(exe, address("throws_generic"), 28 * 8)
        throws = exe_bytes(exe, address("throws"), 28 * THROWS)
        self.thrown = [struct.unpack_from("<H", throws if i >= 8 else generic, i * 28)[0] for i in range(THROWS)]
        # throw_start(): reactions of a fighter hit in the air, whatever the move
        self.airborne = {k for k in self.thrown[:8] if k < LOGICAL}
        self.victim = [struct.unpack_from("<14H", r, 0x1C) for r in reactions]
        self.anim, self.chains, self.relays, self.inflicted = [], [], [], []
        reaction_sets = {}
        for t in range(TABLES):
            anim, chains, relays, inflicted, followers = [], [], [], [], {}
            for k in range(LOGICAL):
                move = moves[index[t][k] * 52:index[t][k] * 52 + 52]
                at, first, hit = struct.unpack_from("<I8xI4xH", move)
                frames = move[0x18]
                if first not in followers:
                    followers[first] = self._followers(cancels, first, t)
                if hit not in reaction_sets:
                    reaction_sets[hit] = self._reactions(hits, hit)
                anim.append(at)
                open_to = [f for f in followers[first] if f[0] < LOGICAL and (f[2] or f[1] <= frames)]
                chains.append({n for n, _, _, _ in open_to})
                relays.append({(test, n) for n, _, _, test in open_to if test is not None})
                # a move that does not hit is a throw: fighter_partner_move_start_maybe() gives the victim the first
                # reaction of the move
                result = set(reaction_sets[hit][0 if move[0x2C] or move[0x2D] else 1])
                if 0 < move[0x2F] < THROWS and self.thrown[move[0x2F]] < LOGICAL:
                    result.add(self.thrown[move[0x2F]])
                inflicted.append(result)
            self.anim.append(anim)
            self.chains.append(chains)
            self.relays.append(relays)
            self.inflicted.append(inflicted)

    def allows(self, test, t):
        """Is a cancel open to table t? (hit_cond_test: two of the tests are about the table, two about the character,
        and several characters may share a table)"""
        table = guests.base(t)
        if 1 <= test <= 0x21:
            return test - 1 == table
        if 0x22 <= test <= 0x42:
            return test - 0x22 != table
        if 0x85 <= test <= 0xA6:
            return test - 0x85 in self.characters[t]
        if 0xC9 <= test <= 0xEA:
            return self.characters[t] != {test - 0xC9}
        return True

    def allows_partner(self, test, u):
        """The same for the two tests about the partner, of table u."""
        if 0x64 <= test <= 0x84:
            return test - 0x64 == guests.base(u)
        if 0xA7 <= test <= 0xC8:
            return test - 0xA7 in self.characters[u]
        return True

    def shared_moves(self, i):
        """Moves named by the shared list that starts at entry i of cancels_shared."""
        out = set()
        while i < SHARED:
            kind, move = struct.unpack_from("<H4xH", self.shared, i * 14)
            if kind in (0x8000, 0x800E):
                break
            out.add(move)
            i += 1
        return out

    def _followers(self, cancels, first, t):
        """[(move, first frame, is it the end of the list, test if it calls the partner in, or None)]; 0x800D calls a
        shared list, 0x800E returns from it."""
        out, data, at, back = [], cancels, first * 14, 0
        for _ in range(4000):
            kind, test, move, flags, start = struct.unpack_from("<HB3xHHxB", data, at)
            relay = test if flags & 0x3F80 == 0x2000 else None      # fighter_move_advance() calls swap_tag_partner()
            if kind == 0x8000:
                out.append((move, start, True, relay))
                break
            if kind == 0x800D:
                back, at, data = at, move * 14, self.shared
                continue
            if kind == 0x800E:
                data, at = cancels, back + 14
                continue
            if self.allows(test, t):
                out.append((move, start, False, relay))
            at += 14
        return out

    def _reactions(self, hits, hit):
        """(all the reactions of a hit list, only the first ones)"""
        every, first = set(), set()
        while True:
            condition, r1, r2 = struct.unpack_from("<H2x2H", hits, hit * 10)
            for r in (r1, r2):
                every.update(k for k in self.victim[r] if k < LOGICAL)
                first.update(k for k in self.victim[r][:1] if k < LOGICAL)
            hit += 1
            if condition == 0xFFFF:
                return every, first

    def closure(self, t, start):
        """`start` and all the moves that may follow, for table t."""
        seen, waiting = set(start), list(start)
        while waiting:
            new = self.chains[t][waiting.pop()] - seen
            seen |= new
            waiting += new
        return seen

    def suffered(self, moves, t):
        """Reactions inflicted by an opponent of table t who plays `moves`."""
        return self.airborne.union(*(self.inflicted[t][k] for k in moves))


    def called_in(self, played, u, t):
        """Moves that a partner of table t starts when a fighter of table u, who plays `played`, calls it in."""
        return {n for k in played for test, n in self.relays[u][k] if self.allows_partner(test, t)}

    def paired(self, t, u, alone):
        """Moves of t and moves of u when they are partners: those they reach by themselves (`alone`), then those that
        each one makes the other start."""
        a, b = alone[t], alone[u]
        while True:
            more_a, more_b = self.called_in(b, u, t) - a, self.called_in(a, t, u) - b
            if not more_a and not more_b:
                return a, b
            a, b = a | self.closure(t, more_a), b | self.closure(u, more_b)

    def posed(self, t, u):
        """Moves of the poses of a fighter of table t beside a partner of table u: they touch nobody."""
        return self.closure(t, self.poses.get((t, u), ()))


def _own_moves(moves):
    """(moves that each table reaches by itself, moves of each table (rows) with each partner)"""
    alone = [moves.closure(t, START) for t in range(TABLES)]
    return alone, [[moves.paired(t, u, alone)[0] for u in range(TABLES)] for t in range(TABLES)]


def _inflicted(moves, played):
    """Moves that each table suffers (rows) under each opponent, where table u plays played[u]."""
    direct = [[moves.closure(t, moves.suffered(played[u], u)) for u in range(TABLES)] for t in range(TABLES)]
    # u attacks t: its own moves, then those it may play after a reaction inflicted by t
    return [[direct[t][u] | moves.closure(t, moves.suffered(played[u] | direct[u][t], u)) for u in range(TABLES)]
            for t in range(TABLES)]


def reachable_moves(moves):
    """Sets of logical moves: (own[t][table of the partner], inflicted[t][table of the opponent, with any partner])."""
    own = _own_moves(moves)[1]
    return ([[own[t][u] | moves.posed(t, u) for u in range(TABLES)] for t in range(TABLES)],
            _inflicted(moves, [set().union(*row) for row in own]))


def reachable_animations(moves):
    """Sets of addresses: (own[t][table of the partner], inflicted[t][table of the opponent]).

    Few pairs of partners inflict reactions that neither inflicts alone. These go with the moves of the pair, not of its
    opponents: the animations of a match are common to its fighters, and the other teams do without them."""
    def played(t, reached):
        return {moves.anim[t][k] for k in reached}

    alone, own = _own_moves(moves)
    inflicted = _inflicted(moves, alone)

    def of_pair(t, u):
        out, relayed = played(t, own[t][u] | moves.posed(t, u)), own[t][u] - alone[t]
        for foe in range(TABLES) if relayed else ():
            suffered = moves.closure(foe, moves.suffered(relayed, t))
            answer = moves.closure(t, moves.suffered(suffered, foe))
            out |= played(foe, suffered - alone[foe] - inflicted[foe][t]) | played(t, answer - inflicted[t][foe])
        return out

    return ([[of_pair(t, u) for u in range(TABLES)] for t in range(TABLES)],
            [[played(t, reached) for reached in row] for t, row in enumerate(inflicted)])


def _any(rows):
    return np.logical_or.reduce(rows)


def disc_layout(own, inflicted):
    """Order of the animations in the copy of a profile: one common block, then one block per move table (ranks).
    own[t, partner] and inflicted[t, opponent] are rows of flags, one per animation.

    The game reads the common block, then those of its four tables, in one pass and almost without moving the laser.
    Common block: what more than a team in three asks for. Block of a table: the rest of what its fighters play (own and
    suffered) that few tables share, then the usual reactions it inflicts. An animation may be in several blocks: the
    game takes the first."""
    with_any = own.any(axis=1)
    played = with_any | inflicted.any(axis=1)
    shared = played.sum(axis=0) >= 10
    usual = inflicted.any(axis=0) & shared          # [table that inflicts]
    draw, seen, draws = random.Random(3), np.zeros(own.shape[2], int), 1500
    for _ in range(draws):
        a, b, c, d = draw.sample([t for t in range(TABLES) if t != MOKUJIN], 4)
        fights = [(i, j) for i in (a, b) for j in (c, d)]
        seen += _any([own[a, b], own[b, a], own[c, d], own[d, c],
                      *(inflicted[i, j] | inflicted[j, i] for i, j in fights)])
    common = shared & (seen * 3 >= draws)
    blocks = [common, *(played & ~shared | (usual | with_any) & ~common)]
    for t in range(TABLES):
        for u in range(TABLES):
            assert not ((with_any[t] | inflicted[t, u]) & ~(common | blocks[1 + t] | blocks[1 + u])).any(), (t, u)

    def key(i):
        return shared[i], -seen[i] if shared[i] else 0, i

    return [sorted(np.flatnonzero(block).tolist(), key=key) for block in blocks]


def loading_section(keys, order, sizes, starts, blocks, own, inflicted):
    """Section read by load_tables() in src/port/anims_curves.c; places are counted from the start of the section:

      TABLES + 1 places u32 of the LZ4 blocks of the tables; number of animations of the common block u32; for each
      profile of COPIES, start in the file of the common block and of the block of each table (u32); ranks of the common
      block u16; keys u32; order u16; LZ4 blocks {inflicted by each opponent, own with each partner (bits), number u32,
      ranks u16}; sizes u16 of each profile of COPIES. Everything is aligned on 4 bytes."""
    def u16s(values):
        return struct.pack(f"<{len(values)}H", *values) + bytes(2 * (len(values) & 1))

    body = u16s(blocks[0]) + keys + u16s(order)
    start, places, packed = 4 * (TABLES + 2 + len(COPIES) * (TABLES + 1)) + len(body), [], bytearray()
    for t in range(TABLES):
        ranks = blocks[1 + t]
        places.append(start + len(packed))
        packed += lz4.compress(b"".join(inflicted[t] + own[t]) + struct.pack("<I", len(ranks)) + u16s(ranks))
        packed += bytes(-len(packed) % 4)
    places.append(start + len(packed))
    return b"".join((struct.pack(f"<{TABLES + 2}I", *places, len(blocks[0])),
                     *(struct.pack(f"<{TABLES + 1}I", *s) for s in starts),
                     body, packed, *(u16s(sizes[k]) for k in COPIES)))


def _choose_levels(addresses, levels):
    """(ranks by probable use, for each profile the level of each animation)"""
    usage = {}
    for line in (DATA / "anim_usage.txt").read_text(encoding="utf-8").splitlines():
        if line and not line.startswith("#"):
            at, used, reachable = line.split()
            usage[int(at, 16)] = int(used), int(reachable)
    counts = [usage.get(at, (0, 0)) for at in addresses]
    chance = [(used + 0.08) / (max(used, reachable) + 2) for used, reachable in counts]
    order = sorted(range(len(addresses)), key=lambda i: (-chance[i], i))
    choices = []
    for cost in BYTE_COSTS:
        choice = []
        for i in range(len(addresses)):
            possible = [k for k in range(LEVELS) if len(levels[k][i][0]) <= RECORD_MAX]
            choice.append(min(possible, key=lambda k: (
                (chance[i] + 0.003) * levels[k][i][1] + cost * len(levels[k][i][0]))))
        choices.append(choice)
    return order, choices


def main():
    bank = guests.bank()
    sizes = animation_sizes(bank)
    sizes.update(guests.load()["anims"])
    sizes = dict(sorted(sizes.items()))
    codes, levels = encode(bank, sizes)
    addresses, n = list(sizes), len(sizes)
    order, choices = _choose_levels(addresses, levels)

    def bits(row):
        packed = np.packbits(row, bitorder="little").tobytes()
        return packed + bytes(-len(packed) % 4)

    own, inflicted = (np.array([[np.isin(addresses, list(reached)) for reached in row] for row in sets])
                      for sets in reachable_animations(Moves(bank)))
    own_bits, inflicted_bits = ([[bits(row) for row in rows] for rows in sets] for sets in (own, inflicted))
    blocks = disc_layout(own, inflicted)
    words = [[len(levels[k][i][0]) // 4 for i, k in enumerate(choice)] for choice in choices]

    image = bytearray(SECTOR)

    def pad():
        image.extend(bytes(align_sector(len(image)) - len(image)))

    def section(data):
        at = len(image)
        image.extend(data)
        pad()
        return at

    keys = struct.pack(f"<{n}I", *addresses)
    profile_sizes = (n * 2 + 3) & ~3
    step = align_sector(profile_sizes + n * 4)
    at_codes = section(codes)
    at_keys = section(keys)
    at_order = section(struct.pack(f"<{n}H", *order))
    at_profiles = section(bytes(step * len(choices)))
    at_own = section(b"".join(bits(rows.any(axis=0)) for rows in own))
    at_inflicted = section(b"".join(b"".join(rows) for rows in inflicted_bits))

    def loading(starts):
        return loading_section(keys, order, words, starts, blocks, own_bits, inflicted_bits)

    empty = loading([[0] * (TABLES + 1)] * len(COPIES))     # its size is known before the places it holds
    at_loading = section(empty)

    place = {}
    for level in range(LEVELS):
        for i in range(n):
            if any(choice[i] == level for choice in choices):
                place[level, i] = len(image)
                image += levels[level][i][0]
        pad()
    places = [[place[k, i] for i, k in enumerate(choice)] for choice in choices]
    starts = []
    for profile in COPIES:
        starts.append([])
        for block in blocks:
            starts[-1].append(len(image))
            for i in block:
                places[profile][i] = len(image)
                image += levels[choices[profile][i]][i][0]
        pad()
    table = b"".join(struct.pack(f"<{TABLES + 1}I", *s) for s in starts)
    skip = 4 * (TABLES + 2)
    image[at_loading + skip:at_loading + skip + len(table)] = table
    for k in range(len(choices)):
        at = at_profiles + k * step
        struct.pack_into(f"<{n}H", image, at, *words[k])
        struct.pack_into(f"<{n}I", image, at + profile_sizes, *places[k])
    struct.pack_into("<4s11I", image, 0, b"ACP3", n, len(choices), TABLES, at_codes, at_keys, at_order, at_profiles,
                     step, at_own, at_inflicted, at_loading)
    work("ttt-animc.bin").write_bytes(image)
    print(f"ttt-animc.bin: {len(image)} bytes, {n} animations")


if __name__ == "__main__":
    main()

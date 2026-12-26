"""The two introduction movies: ttt-movie.xa and ttt-video.bin.

Source: archives 0 and 1 of the ROM, 848 pictures of 256 x 240 at 30 per second, in the "BS" version 2 format of the console's
video decoder (MDEC). Their coefficients are kept as they are and written in fewer bits: one Huffman table computed on both
movies, block averages coded as differences. Where the drive is still too slow, the coefficients that cost the most for what
they show are removed or reduced (`lighten`), just enough for every picture to come in time.

Speed: 150 sectors per second; one out of 8 holds the music of the title (request 0x22, 37.8 kHz stereo), the others the
pictures. Everything comes from one continuous read, without moving the head.

ttt-movie.xa, sectors of 2,336 bytes, in groups of 8; right after MUSIC.XA on the disc:
    sector 8k        XA sound (file 1, channel 0), LEAD sectors of silence first
    the others       picture: file 2, 2,324 bytes of the stream, number of the sector in (channel, coding);
                     or filling (file 3) when the game's buffer would be full
    after a movie, GUARD groups of data: the music stops there
ttt-video.bin (src/port/movie.c, struct movie_head):
    u32 "VID1"; for each movie u16 {first group, last group, number of pictures, 0}
    0x040 u8[128]    quantisation tables, 0x0C0 s16[64] transform: sent to the decoder
    0x140 u16[2][848] size of each picture in words of 4 bytes | quantisation step << 13
    0x1000 u32[4096] codes: word of the decoder << 16 | length | 0x20 (16 raw bits follow) | 0x40 (end of the block)
    0x5000 u8[512]   codes of the averages: length << 4 | bits of the difference
Stream of a picture: words of 16 bits, high bit first; for each of the 1,440 blocks (Cr, Cb, 4 Y; macroblocks by columns),
the average, then the codes up to the end of the block. At the end, 32 bits of control: 01, then the last averages of Cr, Cb
and Y (10 bits each). A sector read wrong almost always spoils them when the damage can be seen.
"""
import os
import struct
from collections import Counter
from concurrent.futures import ProcessPoolExecutor

from .models import archive_entries
from .paths import work

PICTURES, BLOCKS, SECTOR, USED = 848, 1440, 2336, 2324
FULL = 46                   # sectors held by the game (55 at most, MOVIE_RING in movie.c); above, filling
READY = 3                   # pictures the game decodes ahead: all their data must have come
DELAY = 12                  # picture 0 is shown DELAY / 30 s after the first sector (MOVIE_DELAY in movie.c)
LEAD = 9                    # sectors of silence (0.053 s each): the music starts with picture 0
GUARD = 6
LONGEST = 12                # length of a code
RARE = 400                  # a value used less often is written raw
LEVELS = 0, 30, 45, 65, 90, 120, 160, 210, 270, 350, 450, 600, 800, 1100, 1500

# codes of the BS format: {code: (zeros skipped, level)}, the sign follows
AC = """11 0 1|011 1 1|0100 0 2|0101 2 1|00101 0 3|00110 4 1|00111 3 1|000100 7 1|000101 6 1|000110 1 2|000111 5 1|
0000100 2 2|0000101 9 1|0000110 0 4|0000111 8 1|00100000 13 1|00100001 0 6|00100010 12 1|00100011 11 1|00100100 3 2|
00100101 1 3|00100110 0 5|00100111 10 1|0000001000 16 1|0000001001 5 2|0000001010 0 7|0000001011 2 3|0000001100 1 4|
0000001101 15 1|0000001110 14 1|0000001111 4 2|000000010000 0 11|000000010001 8 2|000000010010 4 3|000000010011 0 10|
000000010100 2 4|000000010101 7 2|000000010110 21 1|000000010111 20 1|000000011000 0 9|000000011001 19 1|
000000011010 18 1|000000011011 1 5|000000011100 3 3|000000011101 0 8|000000011110 6 2|000000011111 17 1|
0000000010000 10 2|0000000010001 9 2|0000000010010 5 3|0000000010011 3 4|0000000010100 2 5|0000000010101 1 7|
0000000010110 1 6|0000000010111 0 15|0000000011000 0 14|0000000011001 0 13|0000000011010 0 12|0000000011011 26 1|
0000000011100 25 1|0000000011101 24 1|0000000011110 23 1|0000000011111 22 1"""
END, RAW = "stop", "raw"
QUANT = 2, 16, 16, 19, 16, 19, 22, 22       # start of the quantisation table in the program, in zigzag order
PEEK = 17


def bs_table():
    codes = [(c, int(r), int(n)) for c, r, n in (x.split() for x in AC.replace("\n", "").split("|"))]
    codes += [(f"000000000{31 - i:05b}", 0, 16 + i) for i in range(16)]
    codes += [(f"0000000000{24 - i:05b}", 0, 32 + i) for i in range(9)]
    codes += [(f"0000000000{31 - i:05b}", 1, 8 + i) for i in range(7)]
    longer = [(1, 18 - i) for i in range(4)] + [(6, 3)] + [(16 - i, 2) for i in range(6)] + [(31 - i, 1) for i in range(5)]
    codes += [(f"00000000000{16 + i:05b}", r, n) for i, (r, n) in enumerate(longer)]
    table = [None] * (1 << PEEK)

    def put(code, value):
        first = int(code, 2) << (PEEK - len(code))
        for i in range(first, first + (1 << (PEEK - len(code)))):
            table[i] = len(code), value

    for c, r, n in codes:
        put(c + "0", (r, n))
        put(c + "1", (r, -n))
    put("10", END)
    put("000001", RAW)
    return table


def read(picture):
    """A BS version 2 picture: [(average, [(zeros, level)...])] for its 1,440 blocks."""
    if not hasattr(read, "table"):
        read.table = bs_table()
    table = read.table
    _, magic, q, version = struct.unpack_from("<4H", picture)
    assert magic == 0x3800 and 1 <= q <= 3 and version == 2
    n = (len(picture) - 8) // 2
    d = struct.pack(f">{n}H", *struct.unpack_from(f"<{n}H", picture, 8)) + bytes(8)
    p, blocks = 0, []
    for _ in range(BLOCKS):
        x = int.from_bytes(d[p >> 3:(p >> 3) + 5], "big")
        average = (x >> (30 - (p & 7))) & 0x3FF
        p += 10
        levels = []
        while True:
            x = int.from_bytes(d[p >> 3:(p >> 3) + 5], "big")
            length, v = table[(x >> (40 - PEEK - (p & 7))) & ((1 << PEEK) - 1)]
            p += length
            if v is END:
                break
            if v is RAW:
                x = int.from_bytes(d[p >> 3:(p >> 3) + 5], "big")
                y = (x >> (24 - (p & 7))) & 0xFFFF
                p += 16
                v = y >> 10, (y & 0x3FF ^ 0x200) - 0x200
            levels.append(v)
        blocks.append(((average ^ 0x200) - 0x200, levels))
    assert p // 8 + 8 <= len(picture)
    return blocks


def differences(blocks):
    """Distance of each average from the previous one of the same kind (Cr, Cb, Y)."""
    before, out = [0, 0, 0], []
    for b, (average, _) in enumerate(blocks):
        k = min(b % 6, 2)
        out.append(average - before[k])
        before[k] = average
    return out


def huffman_lengths(uses, longest):
    """Lengths of a Huffman code with a limit (package-merge)."""
    leaves = sorted(((n, (s,)) for s, n in uses.items()), key=lambda t: t[0])
    row = []
    for _ in range(longest):
        pairs = [(row[j][0] + row[j + 1][0], row[j][1] + row[j + 1][1]) for j in range(0, len(row) - 1, 2)]
        row = sorted(leaves + pairs, key=lambda t: t[0])
    lengths = Counter()
    for _, symbols in row[:2 * len(leaves) - 2]:
        lengths.update(symbols)
    return lengths


def canonical(lengths):
    """{symbol: (code, length)}"""
    code, before, out = 0, 0, {}
    for s, n in sorted(lengths.items(), key=lambda t: (t[1], str(t[0]))):
        code <<= n - before
        before = n
        out[s] = code, n
        code += 1
    assert code <= 1 << before
    return out


def word(zeros, level):
    return zeros << 10 | level & 0x3FF


def lighten(blocks, threshold, lengths, raw, weights):
    """Brings towards zero, one unit at a time, the coefficients whose error in the picture for each bit won is under the
    threshold; one that reaches zero disappears."""
    if threshold == 0:
        return blocks
    cost = lambda v: lengths.get(v) or raw
    out = []
    for average, levels in blocks:
        places, k = [], 0
        for r, n in levels:
            k += r + 1
            places.append((k, n))
        i = len(places) - 1
        while i >= 0:
            k, n = places[i]
            p = places[i - 1][0] if i else 0
            rest, error, limit = n, 0, threshold / weights[k]
            best = n, 0.0
            while rest and error < 9:
                rest -= 1 if rest > 0 else -1
                error = (n - rest) ** 2
                if rest:
                    won = cost((k - p - 1, n)) - cost((k - p - 1, rest))
                else:
                    won = cost((k - p - 1, n))
                    if i + 1 < len(places):
                        s, m = places[i + 1]
                        won += cost((s - k - 1, m)) - cost((s - p - 1, m))
                balance = won * limit - error
                if balance > best[1]:
                    best = rest, balance
            if best[0] == 0:
                del places[i]
            elif best[0] != n:
                places[i] = k, best[0]
            i -= 1
        levels, p = [], 0
        for k, n in places:
            levels.append((k - p - 1, n))
            p = k
        out.append((average, levels))
    return out


def write(job):
    """A picture written again with the new codes."""
    blocks, threshold, codes, average_codes, scale = job
    lengths = {s: n for s, (_, n) in codes.items()}
    lighter = lighten(blocks, threshold, lengths, lengths[RAW] + 16, [x * x for x in scale])
    bits = []
    put = bits.append
    for e, (_, levels) in zip(differences(lighter), lighter):
        t = abs(e).bit_length()
        put(average_codes[t])
        if t:
            put((e if e > 0 else e + (1 << t) - 1, t))
        for v in levels:
            c = codes.get(v)
            if c:
                put(c)
            else:
                put(codes[RAW])
                put((word(*v), 16))
        put(codes[END])
    cr, cb, y = (lighter[k][0] & 0x3FF for k in (-6, -5, -1))
    put((1 << 30 | cr << 20 | cb << 10 | y, 32))
    text = "".join([f"{c:0{n}b}" for c, n in bits])
    text += "0" * (-len(text) % 32)
    d = int(text, 2).to_bytes(len(text) // 8, "big")
    return struct.pack(f"<{len(d) // 2}H", *struct.unpack(f">{len(d) // 2}H", d))


def fill(sizes):
    """Shares the stream of a movie between its picture sectors: (sectors: number, None for filling, -1 for the sound; late
    passages). Picture i must be complete READY pictures before it is shown; a passage goes from the first picture still to
    be read at the last filling to the late one: making others lighter would not help."""
    ends, total = [], 0
    for x in sizes:
        total += x
        ends.append(total)
    sectors, late, read_so_far, i, k, start, slip = [], [], 0, 0, 0, 0, 0.0
    while read_so_far < -(-total // USED):
        if k % 8 == 0:
            sectors.append(-1)
            k += 1
            continue
        time = k / 5 - DELAY - slip                 # picture on the screen when this sector comes
        decoded = min(int(time) + READY - 1, len(sizes) - 1)
        free = ends[decoded - 1] // USED if decoded > 0 else 0
        if read_so_far - free < FULL:
            sectors.append(read_so_far)
            read_so_far += 1
            while i < len(sizes) and ends[i] <= read_so_far * USED:
                if time > i - READY:
                    late.append((start, i))
                    slip += time - (i - READY)
                    start = i
                i += 1
        else:
            sectors.append(None)
            start = i
        k += 1
    return sectors, late


def step(picture):
    """Quantisation step of a picture, 1 to 3."""
    return struct.unpack_from("<H", picture, 4)[0]


def main(workers=None):
    exe, bank = work("TTT.EXE").read_bytes(), work("bankedroms.bin").read_bytes()
    movies = [[bank[p:p + n] for p, n in archive_entries(exe, bank, a)] for a in (0, 1)]
    assert all(len(m) == PICTURES for m in movies)
    distinct = list(dict.fromkeys(p for m in movies for p in m))        # many are in both movies
    p = exe.find(bytes(QUANT))
    quant = exe[p:p + 128]
    q = exe.find(struct.pack("<8h", *[0x5A82] * 8))
    assert p > 0 and q > 0
    transform = exe[q:q + 128]
    done, plans = {}, []
    with ProcessPoolExecutor(workers or min(6, os.cpu_count() or 1)) as pool:
        blocks = dict(zip(distinct, pool.map(read, distinct, chunksize=16)))
        levels, averages = Counter(), Counter()
        for m in movies:
            for picture in m:
                for e, (_, a) in zip(differences(blocks[picture]), blocks[picture]):
                    averages[abs(e).bit_length()] += 1
                    levels.update(a)
        kept = {s: n for s, n in levels.items() if n >= RARE}
        kept[RAW] = sum(n for n in levels.values() if n < RARE)
        kept[END] = 2 * PICTURES * BLOCKS
        codes, average_codes = canonical(huffman_lengths(kept, LONGEST)), canonical(huffman_lengths(averages, 9))

        for m in movies:
            level = [0] * PICTURES
            while True:
                new = sorted({(distinct.index(c), k) for c, k in zip(m, level) if (c, k) not in done},
                             key=lambda t: (t[1], t[0]))
                jobs = [(blocks[distinct[c]], LEVELS[k], codes, average_codes, [x * step(distinct[c]) for x in quant[:64]])
                        for c, k in new]
                for (c, k), data in zip(new, pool.map(write, jobs, chunksize=8)):
                    done[distinct[c], k] = data
                sectors, late = fill([len(done[c, k]) for c, k in zip(m, level)])
                if not late:
                    break
                for first, last in late:            # the least lightened pictures of the passage first
                    lowest = min(level[first:last + 1])
                    for i in range(first, last + 1):
                        level[i] += level[i] == lowest
            plans.append(([done[c, k] for c, k in zip(m, level)], sectors))

    # the music of the title, taken from ttt-music.xa
    xa = work("ttt-music.xa").read_bytes()
    start, end, _, channel = struct.unpack_from("<4H", xa, 8 + 4 + 8 * (0x22 - 0x10))
    sound = [xa[(8 * i + channel) * SECTOR:][:SECTOR] for i in range(start, end)]
    silence = bytes([1, 0, 0x64, 1] * 2) + (bytes([0x0C] * 16) + bytes(112)) * 18 + bytes(24)
    empty = bytes([0, 0, 8, 0] * 2) + bytes(SECTOR - 8)
    filling = bytes([3, 0, 0x28, 0] * 2) + bytes(SECTOR - 8)
    out, table = bytearray(), b""
    for pictures, sectors in plans:
        stream = b"".join(pictures)
        stream += bytes(-len(stream) % USED)
        groups = max(-(-len(sectors) // 8), -(-(PICTURES + DELAY) * 5 // 8), LEAD + len(sound)) + 1
        first = len(out) // SECTOR // 8
        table += struct.pack("<4H", first, first + groups, PICTURES, 0)
        for n in range(8 * (groups + GUARD)):
            g = n // 8
            k = sectors[n] if n < len(sectors) else None
            if g >= groups:
                out += empty
            elif n % 8 == 0 and LEAD <= g < LEAD + len(sound):
                s = bytearray(sound[g - LEAD])
                s[1] = s[5] = 0
                out += s
            elif n % 8 == 0:
                out += silence
            elif k is None:
                out += filling
            else:
                out += bytes([2, k & 255, 0x28, k >> 8]) * 2 + stream[k * USED:(k + 1) * USED] + bytes(4)
    work("ttt-movie.xa").write_bytes(out)

    code_table, average_table = [0] * (1 << LONGEST), [0] * 512
    for s, (c, n) in codes.items():
        v = 0xFE00 << 16 | 0x40 | n if s is END else 0x20 | n if s is RAW else word(*s) << 16 | n
        for i in range(c << (LONGEST - n), (c + 1) << (LONGEST - n)):
            code_table[i] = v
    for s, (c, n) in average_codes.items():
        for i in range(c << (9 - n), (c + 1) << (9 - n)):
            average_table[i] = n << 4 | s
    head = bytearray(0x5200)
    head[:4] = b"VID1"
    head[4:4 + len(table)] = table
    head[0x40:0xC0] = quant
    head[0xC0:0x140] = transform
    struct.pack_into(f"<{2 * PICTURES}H", head, 0x140,
                     *[step(c) << 13 | len(d) // 4 for m, (pictures, _) in zip(movies, plans) for c, d in zip(m, pictures)])
    struct.pack_into(f"<{1 << LONGEST}I", head, 0x1000, *code_table)
    head[0x5000:0x5200] = bytes(average_table)
    work("ttt-video.bin").write_bytes(head)
    print(f"movies: {len(distinct)} different pictures, {len(out) // SECTOR} sectors")


if __name__ == "__main__":
    main()

"""Sound effects and announcer: ttt-sounds.bin.

Each direct request of the game (sequences 0x100 and 0x103 to 0x106 of the sound driver) plays one sample from end to end at a
constant volume: the samples are taken as they are, at their own rate. The laser (0x12F) and the other sequences the game asks
for (coin, cursor, choice, jingles, the thunder of a stage) are played again (c352.py) and kept as one sound each.

All of them become 2-bit codes, half the size of the console's own format (native/spu_adpcm.c). The file holds the same bank
in several finenesses (FINENESSES, part of the original rate): when a fight loads, the game takes the first one where all the
sounds of its four fighters fit. No sound is removed or replaced. Outside fights, the bank of the menus takes the place of the
animations: names of the fighters, noises of the interface and jingles, at their original rate.

ttt-sounds.bin, read by src/port/sounds.c (little-endian; places and lengths in units of 64 bytes).
First the menus, in the first MENUS bytes:
    head     2,048 bytes: "SNM1", u16 number of sounds, u16 length of the data, then u16 {number, pitch, place}
    data
Then, for each fineness (places counted after the head of 12,288 bytes):
    head     "SND5", u32 position of the next bank in the file (0 = the last one), number n of sounds, number m of voices
             n times u16 {number the game asks for, pitch, place, length}; no length: same data as the sound whose rank is
             in `place`
             m times u16 {number, pitch, place, length}
             42 times u16 {first voice, number of voices}, one for each voice_id
             (padded to 4 bytes) lists of 32 bytes, one bit for each sound: 0 always, 1 to 35 tables of moves, 36 to 77
             voice_id, 78 the stage with the thunder
    data     blocks of 8 bytes; after the last one 0xFF, 0, then u16 how many blocks to go back to loop, or 0
"""
import collections
import os
import struct
from concurrent.futures import ThreadPoolExecutor

import numpy as np

from . import anims_build, c352, guests, moves_build, native, samples
from .paths import work
from .symbols import address

HEAD, UNIT, BLOCK = 12288, 64, 28
VOICES = 42                 # voice_id: 40 of the arcade, then Dr. Bosconovitch and Gon
FINENESSES = 1, .86, .74, .62, .46, .36, .26, .2
VOICE_RATE = 11500          # the few voices above this rate are brought down to it
LASER, LASER_RATE, LASER_VOICES = 0x312F, 14700, (24, 28)       # Devil and Angel
SEQUENCE = 0x3000           # number of a sequence in the bank: 0x3000 + its own
# Divisor of 88,200 Hz: just above the rate of the samples they play. The rumble of the thunder (0x121, 0x123, 0x124) has
# almost nothing above 2 kHz.
SEQUENCES = {0x110: 5, 0x130: 5, 0x111: 8, 0x112: 8, 0x113: 8, 0x114: 14, 0x120: 14, 0x121: 22, 0x122: 8, 0x123: 22,
             0x124: 22}
THUNDER, IN_FIGHT = (0x121, 0x122, 0x123, 0x124), (0x110, 0x111)       # a challenger comes, a coin falls
SEQUENCE_VOLUME = 304       # volume of the sequences in src/port/sounds.c: the loudest jingle just fits
MENUS = 0x24000             # size of the bank of the menus
ENTRIES = 0xDC              # entries of D_80194CA8
# Sounds the code asks for itself, as entries of D_80194CA8.
HITS = {0x44, 0x45, 0x46, 0x47, 0x48, 0x4D, 0x4F, 0x53, 0x54}
CALLS = {0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x3B, 0x3C, 0xDA}
COUNTDOWN = set(range(0x05, 0x0D))                  # the "continue" screen
METAL, METALLIC = {0x5D, 0x98, 0x99}, (0x12, 0x1E, 0x23)
WOOD, MOKUJIN = {0x7A, 0x7B}, 16
DRAWS = [("D_800113F8", 5), ("D_80011404", 3), ("D_80011418", 3), ("D_80011420", 2), ("D_80011424", 1),
         ("D_80011428", 2), ("D_8001142C", 3), ("D_80011434", 2), ("D_80011438", 2), ("D_8001143C", 2),
         ("D_80011E14", 3), ("D_80195018", 16)]


class Guest:
    """The voice of a guest (guest_convert.py), sounds 0x700 and up."""

    def __init__(self, directory, sounds, count, name):
        self.name, first, self.sounds = name, name & 0xFE0, {}
        for i in range(count):
            place, blocks, pitch = struct.unpack_from("<I2H", directory, 12 * i)
            self.sounds[first + i] = decode(sounds[place:place + 8 * blocks]), pitch * 8.0, None
        numbers = struct.unpack_from("<6H", directory, 12 * count)[:3]
        p = 12 * count + 12
        self.cries = [s for s in dict.fromkeys(struct.unpack_from(f"<{numbers[0] - 4}H", directory, p + 8)) if s]
        p += 2 * sum(numbers)
        count, _ = struct.unpack_from("<2H", directory, p)
        starts = struct.unpack_from(f"<{count}H", directory, p + 4)
        self.scripts, p = [], (p + 4 + 2 * count + 3) & ~3
        for k in starts:
            script = []
            while directory[p + 4 * k]:
                script.append(struct.unpack_from("<BBH", directory, p + 4 * k))
                k += 1
            self.scripts.append(script)


class Program:
    def __init__(self):
        self.exe = work("TTT.EXE").read_bytes()
        self.base = struct.unpack_from("<I", self.exe, 0x18)[0]

    def words(self, name, count, form="H", skip=0):
        return struct.unpack_from(f"<{count}{form}", self.exe, address(name) - self.base + 2048 + skip)

    def at(self, place):
        return place - self.base + 2048


def sounds_of_moves(program, voices):
    """For each table of moves, the entries of D_80194CA8 that its moves, and those it suffers, can ask for."""
    bank = guests.bank()
    mic, mv, lists, _, _ = moves_build.read(bank)
    own, suffered = moves_build.move_sets(anims_build.Moves(bank), mic, mv, lists["chains"])
    index = program.words("D_8001622C", 674, "h")
    known = {}

    def script(n):
        if n not in known:
            out, steps = set(), []
            if n >= 0x400:                          # those of a guest
                steps = voices[(n >> 8) - 4].scripts[n & 0xFF]
            else:
                k = index[n]
                while (step := program.words("seq_8011454C", 1, "BBH", 4 * k))[0]:
                    steps.append(step)
                    k += 1
            for _, kind, value in steps:
                if kind == 0 or kind in (1, 2) and not 2 <= value >> 12 < 6:
                    out.add(value & 0xFFF)
            known[n] = out
        return known[n]

    def asked(moves):
        out = set()
        for m in moves:
            first, = struct.unpack_from("<I", mv, m * 52 + 0x1C)
            for i in range(3 if first != 0xFFFFFFFF else 0):
                c, = struct.unpack_from("<H", lists["u16"], (first + i) * 2)
                if c == 0xFFFF:
                    break
                if c >> 12 in (1, 4, 5, 7):
                    out.add(c & 0xFFF)
                elif c >> 12 == 8 and (0 < c & 0xFFF < len(index) or c & 0xFFF >= 0x400):
                    out |= script(c & 0xFFF)
        return {e for e in out if 0 < e < ENTRIES}

    return [asked({mic[t][k] for k in set().union(*own[t], *suffered[t])}) for t in range(guests.TABLES)]


def voice_of(program, table, v):
    """Samples of char_voice_table[v]: attack, pain, K.O., others."""
    place = program.at(program.words("char_voice_table", 5, "I", 20 * v)[0])
    numbers = struct.unpack_from("<4h", program.exe, place)
    return [n for n in dict.fromkeys(struct.unpack_from(f"<{sum(numbers)}H", program.exe, place + 8))
            if n and table[n].end - table[n].start > 40]


def lowered(x, step):
    """One sample out of `step`, after a smoothing window."""
    return np.convolve(x, np.hanning(2 * step + 1) / step, "same")[:len(x) // step * step:step]


def sequences(table, wave):
    """Number -> (sound, pitch, None). The arcade plays the thunder with its two sides in opposition: only the right one is
    kept, the game makes the opposition again."""
    pieces, out = c352.pieces("sound_registers.json.gz"), {}
    unit = chip_level(table, wave) * SEQUENCE_VOLUME / 0xD0
    for n, step in SEQUENCES.items():
        piece = pieces[n]
        x = c352.render(piece["init"], c352.timed(piece["writes"], float("inf")), piece["seam"]).astype(float)
        x = (x[:, 1 if n in THUNDER else 0] + x[:, 1]) / 2 / unit
        x = lowered(x, step)
        assert np.abs(x).max() < 32768, hex(n)
        out[SEQUENCE | n] = x, 65536 / step, None
    piece, start = pieces[0x12F], 45096
    x = c352.render(piece["init"], c352.timed(piece["writes"], float("inf")), start + 2 * c352.RATE)[start:].astype(float)
    x = (x[:, 0] + x[:, 1]) / 2 / unit
    out[LASER] = np.clip(lowered(x, c352.RATE // LASER_RATE), -32768, 32767), LASER_RATE * 65536 / c352.RATE, None
    return out


def chip_level(table, wave):
    """What the chip gives for a voice at volume 0xD0, compared with the sample itself (measured on a hit)."""
    bank, flags, start, end = table[0x304].segments[0]
    registers = 0xD0D0, 0xD0D0, 0x4000, 0x4000 | flags, bank, start, end, 0
    writes = [(0, r, value, 0xFFFF) for r, value in enumerate(registers)] + [(5, 0x202, 0x20, 0xFFFF)]
    x, _, _ = sample(table[0x304], wave)
    return np.abs(c352.render([], writes, 40000)[:, 0].astype(float)).max() / np.abs(x[:9000]).max()


def sample(e, wave):
    """(samples, pitch: 65536 is 88,200 Hz, start of the loop or None)."""
    b = np.frombuffer(wave[e.start:e.end + 1], np.uint8)
    x = samples.mulaw_table()[b] if e.mulaw else b.astype(np.int8).astype(int) << 8
    if e.backwards:
        x = x[::-1]
    return x.astype(float), 16384 * 2 ** ((e.pitch - 8960) / 3072), None if e.loop is None else e.loop - e.start


def fitted(x, pitch, loop):
    """The inaudible end is cut; a loop is stretched to a whole number of blocks."""
    if loop is not None:
        length = max(BLOCK, round((len(x) - loop) / BLOCK) * BLOCK)
        r = length / (len(x) - loop)
        start = -(-round(loop * r) // BLOCK) * BLOCK
        place = (np.arange(start + length) - start) / r + loop
        again = np.interp(loop, np.arange(len(x)), x)
        return np.interp(np.maximum(place, 0), np.arange(len(x) + 1), np.append(x, again)), pitch * r, start
    loud = np.flatnonzero(np.abs(x) > max(64, np.abs(x).max() / 400))
    return x[:loud[-1] + 1] if len(loud) else x[:BLOCK], pitch, -1


def slower(x, pitch, loop, part, rate=1e9):
    """The same sound at `part` of its rate, and at `rate` Hz at most."""
    p = min(part, rate / (pitch * c352.RATE / 65536))
    if p >= 1:
        return x, pitch, loop
    m = -(-int(len(x) * p) // 2) * 2
    y = np.fft.irfft(np.fft.rfft(x)[:m // 2 + 1], m) * m / len(x)
    return y, pitch * m / len(x), None if loop is None else loop * m / len(x)


def encode(sounds, pool):
    """The blocks of each sound, with their end mark."""
    lots = min(16, len(sounds))

    def one(k):
        data = b"".join(struct.pack("<Ii", len(x), loop) + np.clip(np.round(x), -32768, 32767).astype("<i2").tobytes() +
                        bytes(len(x) % 2 * 2) for x, _, loop in sounds[k::lots])
        return native.call("spu_encode", data)

    done, places, out = list(pool.map(one, range(lots))), [0] * lots, []
    for i, (x, _, loop) in enumerate(sounds):
        k, blocks = i % lots, -(-len(x) // BLOCK)
        end = struct.pack("<2BH", 0xFF, 0, blocks - loop // BLOCK if loop >= 0 else 0)
        out.append(done[k][places[k]:places[k] + 8 * blocks] + end)
        places[k] += 8 * blocks
    return out


def decode(blocks):
    """The samples of sound blocks in the console's own format (16 bytes for 28 samples), as Tekken 3 holds them."""
    out, a, b = [], 0, 0
    for p in range(0, len(blocks), 16):
        k, shift = blocks[p] >> 4, blocks[p] & 15
        for i in range(BLOCK):
            code = blocks[p + 2 + i // 2] >> 4 * (i & 1) & 15
            v = ((code << 12 ^ 0x8000) - 0x8000 >> shift) + ((a * (0, 60, 115, 98, 122)[k] +
                                                              b * (0, 0, -52, -55, -60)[k] + 32) >> 6)
            a, b = max(-32768, min(32767, v)), a
            out.append(a)
    return np.array(out, float)


def menu_bank(sounds, pool):
    data, listing = bytearray(), b""
    for (n, sound), b in zip(sounds.items(), encode(list(sounds.values()), pool)):
        listing += struct.pack("<3H", n, round(sound[1] / 8), len(data) // UNIT)
        data += b + bytes(-len(b) % UNIT)
    head = struct.pack("<4s2H", b"SNM1", len(sounds), len(data) // UNIT) + listing
    assert len(head) <= 2048 and 2048 + len(data) <= MENUS
    return head + bytes(2048 - len(head)) + data + bytes(MENUS - 2048 - len(data))


def fight_bank(raw, order, voices, masks, part, pool):
    """(listing, data) of the bank at one fineness."""
    sounds = [fitted(*slower(*raw[n], part)) for n in order]
    names = sorted(set().union(*voices))
    cries = {n: fitted(*slower(*raw[n][:2], None, part, VOICE_RATE * part)) for n in names}
    codes, cry_codes = encode(sounds, pool), dict(zip(names, encode(list(cries.values()), pool)))
    data, seen, listed, listed_voices, index, known = bytearray(), {}, [], [], [], {}

    def put(n, pitch, b):
        out = [n, round(pitch / 8), len(data) // UNIT, -(-len(b) // UNIT)]
        data.extend(b + bytes(-len(b) % UNIT))
        return out

    for i, (n, (x, pitch, loop), b) in enumerate(zip(order, sounds, codes)):
        key = x.tobytes(), loop
        listed.append([n, round(pitch / 8), seen[key], 0] if key in seen else put(n, pitch, b))
        seen.setdefault(key, i)
    for voice in map(tuple, voices):
        if voice not in known:
            known[voice] = len(listed_voices), len(voice)
            listed_voices += [put(n, cries[n][1], cry_codes[n]) for n in voice]
        index += known[voice]
    assert len(data) // UNIT < 65536
    listing = b"".join(struct.pack(f"<{len(e)}H", *e) for e in (*listed, *listed_voices, index))
    return struct.pack("<2H", len(listed), len(listed_voices)) + listing + bytes(-len(listing) % 4) + masks, data


def main():
    program, wave = Program(), work("wave.bin").read_bytes()
    table = samples.read_table(work("h8.bin").read_bytes())
    number = program.words("D_80194CA8", 2 * ENTRIES)[::2]          # entry -> sample
    both = [Guest(*guests.load()["voices"][v]) for v in (40, 41)]

    def heard(entries):
        return {number[e] for e in entries if e and table[number[e]].end - table[number[e]].start > 40}

    drawn = lambda name, count: {x & 0xFFF for x in program.words(name, count)}
    always = HITS | CALLS | COUNTDOWN | drawn("D_8001121C", 5) | set().union(*(drawn(*d) for d in DRAWS))
    lists = [heard(always) | {SEQUENCE | n for n in IN_FIGHT}] + [heard(s) for s in sounds_of_moves(program, both)]
    for v in range(VOICES):
        own = (METAL if v in METALLIC else set()) | (WOOD | drawn("D_8001140C", 5) if v == MOKUJIN else set())
        lists.append(heard(own) | ({LASER} if v in LASER_VOICES else set()))
    lists.append({SEQUENCE | n for n in THUNDER})
    voices = [voice_of(program, table, v) for v in range(VOICES - 2)] + [g.cries for g in both]
    names = {number[program.words("char_voice_table", 5, "I", 20 * v)[4] & 0xFFF] for v in range(VOICES - 2)}
    menus = heard({0x01}) | {n for n in names if n} | {g.name for g in both} | {0x304}
    menus |= {SEQUENCE | n for n in SEQUENCES if n not in THUNDER}

    raw = sequences(table, wave)
    raw |= {n: sample(table[n], wave) for n in sorted(set().union(*lists, *voices, menus))
            if n < SEQUENCE and not 0x700 <= n < 0x740}
    for g in both:
        raw |= g.sounds

    # the most shared ones first: the game then reads the disc in long pieces
    use = collections.Counter(n for some in lists[1:] for n in some)
    order = sorted(set().union(*lists), key=lambda n: (n not in lists[0], -use[n], n))
    assert len(order) <= 256
    rank = {n: i for i, n in enumerate(order)}
    masks = b"".join(sum(1 << rank[n] for n in some).to_bytes(32, "little") for some in lists)

    with ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as pool:
        out = bytearray(menu_bank({n: fitted(*raw[n]) for n in sorted(menus)}, pool))
        for part in FINENESSES:
            listing, data = fight_bank(raw, order, voices, masks, part, pool)
            data += bytes(-len(data) % 2048)
            following = 0 if part == FINENESSES[-1] else len(out) + HEAD + len(data)
            head = struct.pack("<4sI", b"SND5", following) + listing
            assert len(head) <= HEAD
            out += head + bytes(HEAD - len(head)) + data
    work("ttt-sounds.bin").write_bytes(out)
    print(f"sounds: {len(order)} sounds, {len(set().union(*voices))} voices, {len(FINENESSES)} finenesses")


if __name__ == "__main__":
    main()

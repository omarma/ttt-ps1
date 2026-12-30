"""The music of the disc, from the player's ROM: ttt-music.xa.

The 14 pieces of the stages (requests 0x10 to 0x1C and 0x1E of the sound driver), continue (0x1D), rankings (0x1F),
selection (0x20), ending (0x21) and title (0x22) are played again (c352.py), then encoded as CD-XA: 37,800 Hz stereo,
4 bits, one sector out of 8 at double speed.

A piece holds its introduction and several turns of its loop, joined without a seam, stretched by less than 0.1% so that
those turns fill a whole number of sectors. At the end the game goes back to the first sector of the loop: the head has
to move, which leaves a short silence, hence several turns.

ttt-music.xa: sectors of 2,336 bytes.
    sectors 0 to 7   data; sector 0 holds "MUS1" then, for each request 0x10 to 0x22, four u16 { start, end, back,
                     channel }: sector = 8 x value + channel; end = 0: no piece; back = end: played once
    then             8 interleaved channels, the pieces one after the other in each. Each piece is followed by GUARD
                     data sectors: the drive only tells the game about those, never about the sound sectors.
"""
import os
import struct
from concurrent.futures import ThreadPoolExecutor

import numpy as np

from . import c352, native
from .paths import work

FIGHT = [0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1E]
ELSEWHERE = [0x1D, 0x1F, 0x20, 0x21, 0x22]
REQUESTS = range(0x10, 0x23)
TURNS, TURNS_ELSEWHERE = 3, 8           # the loops played outside fights are short, about 15 s
GAIN = 5.0
XA_RATE = 37800
CHANNELS = 8
PER_SECTOR = 2016                       # pairs of samples
SECTOR = 2336
GUARD = 6                               # 0.32 s
PART = 1 << 16                          # samples made louder at once
EMPTY = bytes([0, 0, 8, 0] * 2) + bytes(SECTOR - 8)     # a data sector


def resampling_filter():
    """88,200 x 3 / 7 = 37,800 Hz: 141 values, Kaiser window (beta 5)."""
    n = np.arange(141) - 70.0
    h = np.sinc(n / 7) / 7 * np.i0(5 * np.sqrt(1 - (n / 70) ** 2)) / np.i0(5.0)
    return h / h.sum() * 3


def sectors(number, piece, turns, taps):
    """(sound sectors of a piece, sector where its loop starts)."""
    end, loop, fade = piece["seam"], piece["loop"], piece["fade"]
    x = c352.render(piece["init"], c352.timed(piece["writes"], end), end).copy()
    if loop is not None:
        i = np.arange(fade, dtype=np.float64)[:, None]
        x[end - fade:] = np.trunc((x[end - fade:] * (fade - i) + x[loop - fade:loop] * i) / fade)
    gain = min(GAIN, 32000 / max(int(x.max()), -int(x.min()), 1))
    for i in range(0, end, PART):           # in place, a part at a time: a piece in f64 takes 140 MB
        x[i:i + PART] = np.clip(np.round(x[i:i + PART] * gain), -32768, 32767)
    pairs = -(-3 * (end + (turns - 1) * (end - (loop or 0))) // 7)
    if loop is None:
        looped, length, before = 0, pairs, 0
    else:
        start = loop * XA_RATE / c352.RATE
        looped = max(1, round((pairs - start) / PER_SECTOR))        # sectors of the turns
        start = round(start * looped * PER_SECTOR / (pairs - start))
        length, before = start + looped * PER_SECTOR, -start % PER_SECTOR
    head = struct.pack("<6I", end, loop or 0, turns, pairs, length, before)
    sound = native.call("xa_music", head + taps.astype("<f8").tobytes() + x.tobytes())
    count = len(sound) // (18 * 128)
    return number, sound, count, count - looped


def main(workers=None):
    pieces, taps = c352.pieces("music_registers.json.gz"), resampling_filter()
    jobs = [(n, pieces[n], 1 if pieces[n]["loop"] is None else TURNS if n in FIGHT else TURNS_ELSEWHERE)
            for n in FIGHT + ELSEWHERE]
    with ThreadPoolExecutor(workers or min(8, os.cpu_count() or 1)) as pool:
        done = list(pool.map(lambda job: sectors(*job, taps), jobs))
    # the longest first, each in the channel with the least in it
    full, out, table = [1] * CHANNELS, {}, {}
    for number, sound, count, back in sorted(done, key=lambda d: -d[2]):
        channel = min(range(CHANNELS), key=lambda c: full[c])
        first = full[channel]
        head = bytes([1, channel, 0x64, 1] * 2)
        for i in range(count):
            out[CHANNELS * (first + i) + channel] = head + sound[i * 2304:(i + 1) * 2304] + bytes(24)
        table[number] = first, first + count, first + back, channel
        full[channel] = first + count + GUARD
    total = CHANNELS * max(full)
    head = b"MUS1" + b"".join(struct.pack("<4H", *table.get(n, (0, 0, 0, 0))) for n in REQUESTS)
    with open(work("ttt-music.xa"), "wb") as f:
        f.write(EMPTY[:8] + head + bytes(SECTOR - 8 - len(head)))
        for i in range(1, total):
            f.write(out.get(i, EMPTY))
    print(f"music: {len(jobs)} pieces, {total} sectors")


if __name__ == "__main__":
    main()

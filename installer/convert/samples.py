"""Table of the arcade's sound samples, read from the program of the sound processor (h8.bin).

The second pointer of the sound data header (8002, little-endian) leads to it: for each sample a 16-bit pointer to a record
of little-endian words:

    pitch, in 1/256 semitone: 8960 is 22,050 Hz
    then one or more segments: bank (low byte), flags of the C352, start, end
      flag 0x0020: the sample goes on in the next segment (the next bank);
      otherwise, with flag 0x0002 (loop), one more word gives the loop point;
      flag 0x0008: mu-law, otherwise signed 8 bits; 0x0001: played backwards, the start is above the end.

A sample is in one piece in the 16 MB of the chip (wave.bin)."""
from typing import NamedTuple, Optional

import numpy as np


class Sample(NamedTuple):
    pitch: int
    segments: list              # (bank, flags, start, end)
    start: int
    end: int                    # included
    loop: Optional[int]
    mulaw: bool
    backwards: bool


def mulaw_table():
    """The table of the chip: 128 growing steps, then their complement."""
    out, step = [], 0
    for i in range(128):
        out.append(step << 5)
        step += 1 if i < 16 else 2 if i < 24 else 4 if i < 48 else 8 if i < 100 else 16
    out += [~v & 0xFFE0 for v in out]
    return np.array([v - 0x10000 if v & 0x8000 else v for v in out])


def read_table(h8):
    word = lambda a: h8[a] | h8[a + 1] << 8
    base, out = word(0x8002), []
    for i in range((word(base) - base) // 2):
        record = word(base + 2 * i)
        p, segments, loop = record + 2, [], None
        while True:
            segments.append((word(p) & 0xFF, word(p + 2), word(p + 4), word(p + 6)))
            p += 8
            if not segments[-1][1] & 0x20 or len(segments) == 64:
                break
        bank, flags, start, _ = segments[0]
        last_bank, last_flags, _, end = segments[-1]
        start, end = bank << 16 | start, last_bank << 16 | end
        if last_flags & 0x02:
            loop = last_bank << 16 | word(p)
        if flags & 0x03 == 0x01:                        # backwards; 0x03 is a loop played to and fro
            start, end = end, start
            if start > end:
                start -= 0x10000
        elif end < start:                               # the end is in the next bank
            end += 0x10000
        out.append(Sample(word(record), segments, start, end, loop, bool(flags & 0x08), bool(flags & 0x01)))
    return out

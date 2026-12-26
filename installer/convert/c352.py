"""Plays pieces of the arcade's sound driver again.

The driver wrote numbers into the registers of the board's sound chip. Those writes were recorded once for each piece
(installer/data/*registers.json.gz): numbers only. The sound itself comes from the sample chips of the player's ROM
(work file wave.bin), through native/c352.c, which computes what the chip computes."""
import gzip
import json
import struct

import numpy as np

from . import native
from .paths import DATA, work

RATE = 88200


def pieces(name):
    """{number: piece} of a register file. A piece: `init` [register, value] when it starts, `writes` [samples since the
    previous write, register, value, mask (all bits if absent)], `loop` (first sample of the loop or None), `seam` (its
    end) and `fade` (samples over which the end of the loop fades into its start)."""
    with gzip.open(DATA / name, "rt", encoding="utf-8") as f:
        data = json.load(f)
    assert data["rate"] == RATE
    return {int(number, 16): piece for number, piece in data["pieces"].items()}


def timed(writes, end):
    """The writes before sample `end`, at their own sample instead of a distance from the previous one."""
    out, t = [], 0
    for delay, register, value, *mask in writes:
        t += delay
        if t >= end:
            break
        out.append((t, register, value, mask[0] if mask else 0xFFFF))
    return out


def render(init, writes, samples):
    """Left and right (array of samples x 2, s16) for `samples` samples; writes: (sample, register, value, mask)."""
    data = struct.pack("<3I", len(init), len(writes), samples) + np.array(init, "<u4").tobytes() + \
        np.array(writes, "<u4").tobytes() + work("wave.bin").read_bytes()
    return np.frombuffer(native.call("c352_render", data), "<i2").reshape(-1, 2)

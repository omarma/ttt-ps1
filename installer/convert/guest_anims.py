"""Animations: decoder of Tekken 3 PS1, conversion to the skeleton of TTT, coder and decoder of TTT.

Tekken 3: 49 tracks of 16 bits per frame: position of the root, targets of the hands and feet, angles of the elbows and
knees, then turns of 10 parts. The limbs are solved from their targets. TTT: 57 tracks, position of the root (angle,
height, distance) then the turns of 18 parts.

All computations are made of integers and of additions, products, divisions and square roots: same bytes on every
computer (arcade_math.py)."""
import math
import struct

import numpy as np

from .arcade_math import arctan2, sin_cos

TRACKS_T3, TRACKS = 49, 57
TURN = 65536 / (2 * math.pi)        # angle units per radian

PARENT = [-1, 0, 1, 1, 3, 4, 5, 1, 7, 8, 9, 0, 11, 12, 13, 11, 15, 16]
# The bones of some parts have other axes in TTT: TTT part = AXES[parent] x Tekken 3 part x inverse of AXES[part]
AXES = np.array([np.eye(3)] * 18)
AXES[[0, 3, 7]] = np.diag([1, -1, -1])                      # root, shoulders
AXES[[6, 10]] = [[1, 0, 0], [0, 0, 1], [0, -1, 0]]          # hands
AXES[[14, 17]] = np.diag([-1, -1, 1])                       # feet


# --- arrays of 3 x 3 matrices, without the matrix library: its rounding depends on the processor ---

def _multiply(a, b):
    return a[..., :, 0:1] * b[..., 0:1, :] + a[..., :, 1:2] * b[..., 1:2, :] + a[..., :, 2:3] * b[..., 2:3, :]


def _apply(m, v):
    return m[..., :, 0] * v[..., 0:1] + m[..., :, 1] * v[..., 1:2] + m[..., :, 2] * v[..., 2:3]


def _transpose(m):
    return np.swapaxes(m, -1, -2)


def _matrices(*cells):
    return np.stack(np.broadcast_arrays(*cells), -1).reshape(-1, 3, 3)


class Converter:
    def __init__(self, disc):
        weights = disc.data(disc.at.curve_weights, 0x606)
        self.weight_places = np.frombuffer(weights, np.uint8, 0x200).astype(np.int64)
        self.weights = np.frombuffer(weights, "<u2").astype(np.int64)
        self.shifts = disc.data(disc.at.track_shifts, TRACKS_T3)
        self.joint_slots = disc.data(disc.at.joint_slots, 10)
        self.shoulder = np.array(disc.unpack("<9h", disc.at.shoulder_matrix)).reshape(1, 3, 3) / 4096
        self.offsets = np.array(disc.unpack("<24i", disc.at.limb_offsets), float).reshape(8, 1, 3)
        sine, cosine = sin_cos(np.arange(4096) * (2 * math.pi / 4096))
        self.sine, self.cosine = sine, cosine
        self.sine_4096, self.cosine_4096 = (np.rint(x * 4096).astype(np.int64) for x in (sine, cosine))

    # --- decoder of Tekken 3 ---

    def _curve(self, words, count, shift):
        """Values 0 to count - 1 of a track stored as keys: a first value, then per key 11 bits of change and 5 bits of
        distance (minus 1). Between two keys, a sum of their neighbours with weights read from tables."""
        values, frames, k = [int(words[0])], [0], 1
        while frames[-1] < count - 1:
            word = int(words[k])
            k += 1
            values.append(values[-1] + ((word >> 5) << shift))
            frames.append(frames[-1] + (word & 31) + 1)
        out = np.empty(count, np.int64)
        weight = lambda place: self.weights[place // 2]
        for s in range(len(frames) - 1):
            length = frames[s + 1] - frames[s]
            x = np.arange(1, length + 1)
            row = 2 * self.weight_places[0x420 - 32 * length - x if length > 16 else 32 * length + x - 0x21]
            if s == 0:
                row = np.concatenate(([0], row))
            here, there = values[s], values[s + 1] - values[s]
            after = values[min(s + 2, len(values) - 1)] - here
            if s == 0:
                total = weight(0x300 - row) * after + weight(0x504 - row) * there
            elif frames[s + 1] >= count - 1:
                total = (weight(0x200 + row) * (values[s - 1] - here)
                         + (weight(0x504 - row) + weight(0x300 - row) + 0x2AAB) * there)
            else:
                total = (weight(0x200 + row) * (values[s - 1] - here) + weight(0x300 - row) * after
                         + weight(0x402 - row) * there)
            first = frames[s] + (s > 0)
            total = (total.astype(np.int32) >> 16) + here       # 32-bit sums, as on the console
            out[first:frames[s + 1] + 1] = total[:count - first]
        return out

    def decode(self, data, start):
        """All the frames of an animation: frames x 49 tracks, signed 16 bits."""
        count, sizes = data[start], data[start + 1:start + 1 + TRACKS_T3]
        assert count
        words, place = np.frombuffer(data, "<i2", sum(sizes), start + 0x32), 0
        out = np.zeros((count, TRACKS_T3), np.int64)
        for track, size in enumerate(sizes):
            values = words[place:place + size].astype(np.int64)
            place += size
            if size == 0:
                line = 0
            elif size == 1:
                line = values[0]
            elif size == 2:
                slope = values[1] * np.arange(count)
                line = values[0] + (slope if count < 10 else slope >> 5)
            elif size == count:
                line = values
            else:
                line = self._curve(values, count, self.shifts[track])
            out[:, track] = line
            if track & 1:                           # the odd tracks are stored from the last frame to the first
                out[:, track] = out[::-1, track].copy()
        return (out * 2).astype(np.int16).astype(np.int64)

    # --- skeleton ---

    def _turns(self, angles):
        """Matrices Rz Ry Rx of n x 3 angles x, y, z (4096 steps per turn, as on the console)."""
        k = angles >> 4 & 0xFFF
        (cx, cy, cz), (sx, sy, sz) = self.cosine[k].T, self.sine[k].T
        return _matrices(cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx,
                         sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx,
                         -sy, cy * sx, cy * cx)

    def _limb(self, target, angle, arm):
        """Turns of the two parts of a limb whose end is at `target` (n x 3), in the whole-number arithmetic of the
        console (4096 = 1). Out of reach, the limb is straight."""
        x, y, z = np.rint(target).astype(np.int64).T
        length = np.floor(np.sqrt(x * x + y * y + z * z)).astype(np.int64)
        assert length.all()
        inverse = 0x400000 // length
        x, y, z = (v * inverse >> 10 for v in (x, y, z))
        a = x + 0x1000
        assert a.all()
        far = a >= 0x2000
        a = np.where(far, -0x800, -(0x1000000 // a))
        b = np.where(far, -y >> 1, a * y >> 12)
        c = a * z >> 12
        x1 = x + 0x1000
        p, q = b * x1 >> 12, c * x1 >> 12
        p1, q1 = (b * y >> 12) + 0x1000, c * y >> 12
        p2, q2 = b * z >> 12, (c * z >> 12) + 0x1000
        k = angle >> 4 & 0xFFF
        cosine, sine = self.cosine_4096[k], self.sine_4096[k]
        rows = [[first, cosine * p + sine * q >> 12, -sine * p + cosine * q >> 12]
                for first, p, q in ((x, p, q), (y, p1, q1), (z, p2, q2))]

        # lengths of the two parts: law of cosines
        shortest, longest, change, k1, k2, k3 = (
            (0x47, 0x216, 0x9204, 0xD9, 0x11A, 0x14D4) if arm else (3, 0x37C, 0x6F8, 0x92, 0x93, 0x1012))
        bent = (length >= shortest) & (length < longest)
        si = ((length << 11) + (inverse * change >> 11)) * k1 >> 16
        co = ((length << 11) - (inverse * change >> 11)) * k2 >> 16
        si, co = np.where(bent, si, 0x1000), np.where(bent, co, 0x1000)
        assert max(np.abs(si).max(), np.abs(co).max()) <= 0x1000
        w = np.floor(np.sqrt(0x1000000 - si * si)).astype(np.int64)
        w = w if arm else -w                                    # elbows and knees bend opposite ways
        lower = -w * k3 >> 12
        first = _matrices(*(v for x, y, z in rows for v in (x * si + y * w >> 12, -x * w + y * si >> 12, z)))
        c2 = np.trunc((si * co + w * lower) / 4096)
        s2 = np.trunc((-w * co + si * lower) / 4096)
        return first / 4096, _matrices(c2, -s2, 0, s2, c2, 0, 0, 0, 4096) / 4096

    def _parts(self, frames):
        """Turns of the 18 parts of Tekken 3, each in the axes of its parent."""
        part = [None] * 18
        for i, slot in enumerate(self.joint_slots):
            part[slot] = self._turns(frames[:, 19 + 3 * i:22 + 3 * i])
        for slot in (2, 3, 7):
            part[slot] = _multiply(part[slot], self.shoulder)
        body = _multiply(part[0], part[1])
        neck = frames[:, 0:3] + _apply(part[0], self.offsets[0])
        for limb, (slot, parent, origin) in enumerate(((3, body, neck), (7, body, neck),
                                                       (11, part[0], frames[:, 0:3]), (11, part[0], frames[:, 0:3]))):
            base = _multiply(parent, part[slot])
            place = origin + _apply(parent, self.offsets[(1, 2, 3, 3)[limb]])
            target = _apply(_transpose(base), frames[:, 3 + 3 * limb:6 + 3 * limb] - place) + self.offsets[4 + limb]
            upper = (4, 8, 12, 15)[limb]
            part[upper], part[upper + 1] = self._limb(target, frames[:, 15 + limb], limb < 2)
        return part

    def convert(self, data, start):
        """An animation of Tekken 3 -> frames x 57 tracks of TTT, unsigned 16 bits."""
        frames = self.decode(data, start)
        x, y, z = frames[:, 0:3].T
        still = (x == 0) & (z == 0)
        angle = np.where(still, 0, arctan2(x, np.where(still, 1, z)))
        tracks = [np.rint(angle * TURN), -y, np.rint(np.sqrt(x * x + z * z))]
        for j, part in enumerate(self._parts(frames)):
            m = _multiply(_multiply(AXES[max(PARENT[j], 0)], part), AXES[j].T)
            s = np.clip(-m[:, 2, 0], -1, 1)
            c = np.sqrt(1 - s * s)
            flat = c <= 1e-5                        # the part points along its own axis: one angle is enough
            turn_x = arctan2(np.where(flat, -m[:, 1, 2], m[:, 2, 1]), np.where(flat, m[:, 1, 1], m[:, 2, 2]))
            turn_z = arctan2(np.where(flat, 0, m[:, 1, 0]), np.where(flat, 1, m[:, 0, 0]))
            tracks += [np.rint(-TURN * turn_x), np.rint(-TURN * arctan2(s, c)), np.rint(TURN * turn_z)]
        return (np.stack(tracks, 1).astype(np.int64) & 0xFFFF).tolist()


# --- format of TTT (anim_decode in the arcade program) ---
#
# u16 number of frames, first frame, last frame (57 u16 each), then groups of 16 frames for those in between: u16 place
# of each group, in halfwords. In a group, per track, bits from the lowest: 4 bits length in halfwords, then per frame a
# 4-bit code: 0 same value, 1 to 6 a small change, 7 a new value on 12 bits; code + 8 and 4 bits: the code repeated.
# Values are multiples of 4 (height and distance of the root) or 16.

CHANGES = {1: (6, -84), 2: (4, -20), 3: (2, -4), 4: (2, 1), 5: (4, 5), 6: (6, 21)}      # code: (bits, smallest change)


def _precision(track):
    return 2 if track in (1, 2) else 4


def decode_ttt(data, start):
    """Frames of an animation of the arcade game: list of 57 values each."""
    count = data[start]
    first, last = (struct.unpack_from(f"<{TRACKS}H", data, start + 2 + 2 * TRACKS * k) for k in (0, 1))
    middle = [[0] * TRACKS for _ in range(max(count - 2, 0))]
    for group in range((len(middle) + 15) // 16):
        frames = middle[16 * group:16 * group + 16]
        place = start + 2 * struct.unpack_from("<H", data, start + 0xE6 + 2 * group)[0]
        for track in range(TRACKS):
            size = 2 * (data[place] & 15)
            bits = int.from_bytes(data[place:place + size], "little") >> 4
            place += size

            def take(n):
                nonlocal bits
                value = bits & (1 << n) - 1
                bits >>= n
                return value

            value, code, repeat = first[track], 0, 0
            for frame in frames:
                if repeat:
                    repeat -= 1
                else:
                    code = take(4)
                    if code >= 8:
                        code, repeat = code - 8, take(4) + 1 & 15
                if code == 7:
                    value = take(12) << _precision(track)
                elif code:
                    width, smallest = CHANGES[code]
                    value += take(width) + smallest << _precision(track)
                frame[track] = value & 0xFFFF
    return [first, *middle, last][:count] if count > 1 else [last]


def _encode_track(value, targets, precision):
    """Up to 16 frames of one track, from the value of the first frame of the animation."""
    half, codes = 1 << precision - 1, []            # (code, number, bits of the number)
    for target in targets:
        change = (target - value + 0x8000 & 0xFFFF) - 0x8000
        change = change + half >> precision if change >= 0 else -(-change + half >> precision)
        if change == 0:
            codes.append((0, 0, 0))
            continue
        for code, (width, smallest) in CHANGES.items():
            if 0 <= change - smallest < 1 << width:
                codes.append((code, change - smallest, width))
                value = value + (change << precision) & 0xFFFF
                break
        else:
            number = (target + half & 0xFFFF) >> precision
            assert number < 4096
            codes.append((7, number, 12))
            value = number << precision
    bits, used = 0, 4

    def put(number, width):
        nonlocal bits, used
        bits |= number << used
        used += width

    k = 0
    while k < len(codes):
        run = 1
        while k + run < len(codes) and codes[k + run][0] == codes[k][0]:
            run += 1
        if run > 1:
            put(codes[k][0] + 8, 4)
            put(run - 2, 4)
        else:
            put(codes[k][0], 4)
        for _, number, width in codes[k:k + run]:
            put(number, width)
        k += run
    size = (used + 15) // 16
    assert size <= 15
    return (bits | size).to_bytes(2 * size, "little")


def encode_ttt(frames):
    """An animation in the format of the arcade game; its length is a multiple of 4."""
    middle = frames[1:-1]
    groups = [middle[k:k + 16] for k in range(0, len(middle), 16)]
    head = struct.pack(f"<{1 + 2 * TRACKS}H", len(frames), *frames[0], *frames[-1])
    places, body = [], b""
    start = len(head) + 2 * len(groups) + 3 & ~3
    for group in groups:
        data = b"".join(_encode_track(first, track, _precision(k))
                        for k, (first, track) in enumerate(zip(frames[0], zip(*group))))
        assert len(data) <= 0x5FC                   # buffer of the decoder
        places.append((start + len(body)) // 2)
        body += data + b"\0" * (-len(data) % 4)
    return (head + struct.pack(f"<{len(places)}H", *places)).ljust(start, b"\0") + body

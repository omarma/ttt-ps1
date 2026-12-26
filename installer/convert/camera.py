"""Camera tracks of the throws, packed without loss: writes ttt-camera.bin.

The arcade reads its tracks from the program ROM, 64 bytes at a time, during the throw (camera_stream_read). From a disc
each filmed throw would freeze the fight: the tracks that the four fighters may ask for are loaded before the match
(src/port/camera.c).

A track has eight values per frame (position, point looked at, roll, focal length). Coding: difference with the straight
continuation of the two previous frames, in blocks of 8 frames, in the width that suits each value (Rice code).

The last 24 of the 473 tracks only serve a sequence that the game never calls: they are left out.

File (little endian):
    u16[480]   start of each track, in units of 64 bytes from the start of the file; then the end
    a track    u16 number of frames, u8 first byte (reference of the axis), u8 0, then 32-bit words read from the
               low bit up
"""
import struct

from .moves_extract import exe_bytes
from .paths import work
from .symbols import address

TRACKS = 449            # CAM_TRACKS in src/port/port.h
UNIT = 64
HEADER = 960
KEY = 0x552E0000 + 0xAEE761A0           # added by camera_stream_read to the addresses of camera_stream_tab
TRACK_MAX = 1280                        # CAM_BYTES in src/port/camera.c
MAINCPU = 0x04000000                    # address of the program ROM (maincpu.bin)


def _s16(x):
    return (x + 32768 & 0xFFFF) - 32768


def read_tracks():
    """[(first byte, [frames of eight values])]"""
    rom = work("maincpu.bin").read_bytes()
    table = exe_bytes(work("TTT.EXE").read_bytes(), address("camera_stream_tab"), 4 * (TRACKS + 1))
    starts = [(KEY + entry & 0xFFFFFFFF) - MAINCPU for entry in struct.unpack(f"<{TRACKS + 1}I", table)]
    assert starts == sorted(starts)
    tracks = []
    for n, (start, end) in enumerate(zip(starts, starts[1:])):
        at, value, speed, frames = start + 1, [0] * 8, [0] * 8, []
        while at < end:
            modes = rom[at] | rom[at + 1] << 8      # two bits per value: 0 stop, 1 same speed, 2 and 3 new speed
            at += 2
            for i in range(8):
                mode = modes >> 2 * i & 3
                if mode == 0:
                    speed[i] = 0
                elif mode == 2:
                    speed[i], = struct.unpack_from("<b", rom, at)
                    at += 1
                elif mode == 3:
                    speed[i], = struct.unpack_from("<h", rom, at)
                    at += 2
                value[i] = value[i] + speed[i] if i > 5 else _s16(value[i] + speed[i])
            frames.append(list(value))
        assert at == end, n
        tracks.append((rom[start], frames))
    return tracks


def _residuals(frames):
    out, last, speed = [], [0] * 8, [0] * 8
    for k, frame in enumerate(frames):
        out.append([_s16(x - a - v) for x, a, v in zip(frame, last, speed)])
        speed = [0] * 8 if k == 0 else [_s16(x - a) for x, a in zip(frame, last)]
        last = frame
    return out


def _width(z, k):
    return 31 if z >> k >= 15 else (z >> k) + 1 + k


def encode(frames):
    """Each block of 8 frames starts with the mode of the eight values, 4 bits each: 0 nothing, 1 to 14 Rice code of
    parameter mode - 1 (15 ones: 16 plain bits follow), 15 plain 16 bits."""
    value = bits = 0

    def put(x, n):
        nonlocal value, bits
        value |= x << bits
        bits += n

    residuals = _residuals(frames)
    for i in range(0, len(residuals), 8):
        block, modes = [[2 * x if x >= 0 else -2 * x - 1 for x in v] for v in residuals[i:i + 8]], []
        for c in range(8):
            z = [v[c] for v in block]
            cost = [1 << 30 if any(z) else 0] + [sum(_width(x, k) for x in z) for k in range(14)] + [16 * len(z)]
            modes.append(cost.index(min(cost)))
            put(modes[-1], 4)
        for v in block:
            for z, mode in zip(v, modes):
                if mode == 15:
                    put(z, 16)
                elif mode:
                    k = mode - 1
                    if z >> k >= 15:
                        put(0x7FFF, 15)
                        put(z, 16)
                    else:
                        put((1 << (z >> k)) - 1, (z >> k) + 1)
                        put(z & (1 << k) - 1, k)
    return value.to_bytes((bits + 31) // 32 * 4, "little")


def main():
    tracks = read_tracks()
    starts, body = [], bytearray()
    for first, frames in tracks:
        track = struct.pack("<HBB", len(frames), first, 0) + encode(frames)
        assert len(track) <= TRACK_MAX, len(track)
        starts.append((HEADER + len(body)) // UNIT)
        body += track + bytes(-len(track) % UNIT)
    starts.append((HEADER + len(body)) // UNIT)
    data = struct.pack(f"<{len(starts)}H", *starts)
    data += bytes(HEADER - len(data)) + body + bytes(TRACK_MAX)     # the game always reads TRACK_MAX bytes
    data += bytes(-len(data) % 2048)
    work("ttt-camera.bin").write_bytes(data)
    print(f"ttt-camera.bin: {len(data)} bytes, {len(tracks)} camera tracks")


if __name__ == "__main__":
    main()

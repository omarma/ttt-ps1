"""The disc image, disc.bin (2,352 bytes per sector, one data track), from the files of the work folder.

    SYSTEM.CNF   starts cdrom:\\SLUS_019.99;1
    SLUS_019.99  the program, without its variables (see PROGRAM)
    OVL.BIN      its overlays: the code that is not always in memory, of each screen and of each mode
    then the data files, placed so that the drive's head moves as little as possible, among them:
    RANGE.BIN    copies of the pieces of files that each screen, fighter and stage reads, in the order they are read:
                 one pack for each (installer/data/disc_layout.txt)
    MUSIC.XA and MOVIE.XA, whose sectors are already made
    then empty sectors (AFTER)

RANGE.BIN, read by src/port/cdrom.c: sector 0 = "RNG2", number of packs, then the first sector of each one (u16, 0 = none).
A pack: one sector of table (u32 number of pieces; for each one u32 file << 28 | place; for each one u16 length in words)
then the copies, end to end.

The system area (sectors 0 to 15) stays empty: nothing of Sony's is on the disc. A console with a modchip or an emulator that
skips that check starts it. Its sectors are of the same kinds as on a disc from a shop, see SYSTEM_AREA."""
import json
import os
import struct
from concurrent.futures import ThreadPoolExecutor

from . import native
from .paths import DATA, work

# Name of the program on the disc. The console takes any name, but Beetle PSX refuses to read a disc that has neither Sony's
# licence text nor a program named like a serial number, at the root. This one is American, for a 60 Hz game; no game has it.
PROGRAM = "SLUS_019.99"
# file of the work folder -> its name on the disc, in the order of the disc; the same names are in src/port/cdrom.c
FILES = [
    ("SYSTEM.CNF", "SYSTEM.CNF"),
    ("PROGRAM.EXE", PROGRAM),
    ("OVL.BIN", "OVL.BIN"),
    ("ttt-video.bin", "VIDEO.BIN"),
    ("ttt-models.bin", "MODELS.BIN"),
    ("ttt-moveset.bin", "MOVESET.BIN"),
    ("ttt-moves.bin", "MOVES.BIN"),
    ("RANGE.BIN", "RANGE.BIN"),
    ("ttt-camera.bin", "CAMERA.BIN"),
    ("ttt-sounds.bin", "SOUNDS.BIN"),
    ("ttt-floors.bin", "FLOORS.BIN"),
    ("ttt-animc.bin", "ANIMC.BIN"),
    ("maincpu.bin", "MAINCPU.BIN"),
    ("ttt-banked.bin", "BANKED.BIN"),
    ("ttt-anims.bin", "ANIMS.BIN"),
    ("ttt-music.xa", "MUSIC.XA"),
    ("ttt-movie.xa", "MOVIE.XA"),
]
SYSTEM_CNF = f"BOOT = cdrom:\\{PROGRAM};1\r\nTCB = 4\r\nEVENT = 10\r\nSTACK = 801FFFF0\r\n".encode()
# numbers of the files in src/port/cdrom.c
NUMBERS = {"OVL.BIN": 0, "ttt-models.bin": 2, "ttt-moveset.bin": 3, "ttt-moves.bin": 4, "ttt-animc.bin": 5,
           "ttt-anims.bin": 6, "maincpu.bin": 7, "ttt-banked.bin": 8, "ttt-floors.bin": 11}
MOST_PIECES = 200           # CD_RANGES in src/port/cdrom.c
# numbers of the packs, CD_PACK_* in src/port/port.h; the first ones are those of the overlays
PACK_START, PACK_END, PACK_STAGES, PACK_FIGHTERS, PACK_FINE, PACKS = 8, 9, 10, 25, 149, 149 + 15
STAGES, FLOOR_SIZE, STAGE_SIZE, FINE_STAGE_SIZE = 15, 0x6000, 0x11800, 0x31800
DATE = 2026, 12, 26         # the same on every disc made
SECTOR, RAW, FIRST = 2048, 2352, 23         # first sector after the system ones
# Sectors 0 to 11, where a disc from a shop has Sony's text and logo, are data sectors (form 1) full of zeros; the four after
# them are empty ones (form 2). Mednafen, and so BizHawk, only takes a disc for a PS1 one if it can read 4 to 11 as data.
SYSTEM_AREA = 12
AT_ONCE = 4096              # sectors
# Empty sectors after the last file. The PS1 emulator of the PSP cannot read the last sector of an image, and one for the PS2
# seems to refuse the last 150: that was the end of the movies.
AFTER = 150


def packs():
    """{number: [(file of the work folder, start, end)]}."""
    overlays = json.loads(work("overlays.json").read_text(encoding="utf-8"))
    names = {name: k for k, (name, _, _) in enumerate(overlays)}
    models = work("ttt-models.bin").read_bytes()
    _, _, guests, n18, n1b = struct.unpack_from("<IHHII", models)
    out, pieces = {}, None
    for line in (DATA / "disc_layout.txt").read_text(encoding="utf-8").splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        word, *rest = line.split()
        if word == "pack":
            if rest[0] == "fighter":
                k = PACK_FIGHTERS + int(rest[1])
            else:
                k = {"START": PACK_START, "END": PACK_END}.get(rest[0], names.get(rest[0]))
            pieces = out.setdefault(k, [])
            if rest[0] in names:                    # the code of the screen first
                _, start, size = overlays[names[rest[0]]]
                pieces.append(("OVL.BIN", start, start + (size + 3 & ~3)))
        elif word == "code":                        # a piece of the modes: src/port/rules.c
            _, start, size = overlays[names[rest[0]]]
            pieces.append(("OVL.BIN", start, start + (size + 3 & ~3)))
        elif word == "model":                       # the same choice as src/port/models_ps1.c
            archive, i = int(rest[0], 16), int(rest[1])
            if archive == 0x1B:
                i += n18
            elif 0 <= i - 0x78 < guests:
                i += n18 + n1b - 0x78
            start, size = struct.unpack_from("<II", models, 16 + 8 * i)
            pieces.append(("ttt-models.bin", 0, 16 + 8 * (n18 + n1b + guests)))
            if size >= 5:
                pieces.append(("ttt-models.bin", start, start + (size + 3 & ~3)))
        else:
            pieces.append((word, int(rest[0], 16), int(rest[1], 16)))
    for k in range(STAGES):                         # src/port/flat_floor.c: the stage, then the floor
        stage = STAGES * FLOOR_SIZE + k * STAGE_SIZE
        out[PACK_STAGES + k] = [("ttt-floors.bin", stage, stage + STAGE_SIZE),
                                ("ttt-floors.bin", k * FLOOR_SIZE, (k + 1) * FLOOR_SIZE)]
        fine = STAGES * (FLOOR_SIZE + 2 * STAGE_SIZE) + k * FINE_STAGE_SIZE     # 1 ON 1: the finer print
        out[PACK_FINE + k] = [("ttt-floors.bin", fine, fine + FINE_STAGE_SIZE), out[PACK_STAGES + k][1]]
    return out


def make_range():
    files, table, out = {}, [0] * PACKS, bytearray(SECTOR)
    for k, pieces in sorted(packs().items()):
        starts, sizes, copies = [], [], bytearray()
        for name, start, end in pieces:
            if name not in files:
                files[name] = work(name).read_bytes()
            assert start < end <= len(files[name]) and start < 1 << 28 and not (start | end) & 3, (k, name, start, end)
            copies += files[name][start:end]
            while start < end:                      # the length of a piece is a u16, in words
                size = min(end - start, 0x3FFFC)
                starts.append(NUMBERS[name] << 28 | start)
                sizes.append(size // 4)
                start += size
        assert len(starts) <= MOST_PIECES, (k, len(starts))
        table[k] = len(out) // SECTOR
        unused = [0] * (MOST_PIECES - len(starts))
        head = struct.pack(f"<I{MOST_PIECES}I{MOST_PIECES}H", len(starts), *starts, *unused, *sizes, *unused)
        out += head + bytes(SECTOR - len(head)) + copies + bytes(-len(copies) % SECTOR)
    out[:8 + 2 * PACKS] = b"RNG2" + struct.pack(f"<I{PACKS}H", PACKS, *table)
    work("RANGE.BIN").write_bytes(out)


def both(form, value):
    """A number in both byte orders, as ISO 9660 wants it."""
    return struct.pack("<" + form, value) + struct.pack(">" + form, value)


def entry(name, place, size, kind):
    """A directory record. `kind`: 0x0D55 data, 0x3D55 sound, 0x8D55 directory (CD-XA attributes)."""
    padding = bytes(len(name) + 1 & 1)
    body = both("I", place) + both("I", size) + bytes([DATE[0] - 1900, DATE[1], DATE[2], 0, 0, 0, 0])
    body += bytes([2 if kind == 0x8D55 else 0, 0, 0]) + both("H", 1) + bytes([len(name)]) + name + padding
    body += struct.pack(">3H", 0, 0, kind) + b"XA" + bytes([1 if kind == 0x3D55 else 0]) + bytes(5)
    return bytes([len(body) + 2, 0]) + body


def system_sectors(files, total):
    """Sectors 16 to 22: volume descriptor, its end, four path tables, root directory."""
    text = lambda s, n: s.encode().ljust(n)
    root = entry(b"\0", 22, SECTOR, 0x8D55)
    listing = root + entry(b"\1", 22, SECTOR, 0x8D55)
    for name, place, size, sound in sorted(files):
        listing += entry(name.encode() + b";1", place, size, 0x3D55 if sound else 0x0D55)
    assert len(listing) <= SECTOR
    day = "%04d%02d%02d" % DATE + "0" * 8
    volume = b"\1CD001\1\0" + text("PLAYSTATION", 32) + text("TTT_PS1", 32) + bytes(8) + both("I", total) + bytes(32)
    volume += both("H", 1) * 2 + both("H", SECTOR) + both("I", 10) + struct.pack("<2I", 18, 19) + struct.pack(">2I", 20, 21)
    volume += b"\x22" + root[1:33] + b"\0" + text("", 3 * 128) + text("PLAYSTATION", 128) + text("", 3 * 37)
    volume += day.encode() + b"\0" + (b"0" * 16 + b"\0") * 3 + b"\1"
    volume = volume.ljust(1024, b"\0") + b"CD-XA001"
    little, big = struct.pack("<2BIH2B", 1, 0, 22, 1, 0, 0), struct.pack(">2BIH2B", 1, 0, 22, 1, 0, 0)
    return [s.ljust(SECTOR, b"\0") for s in (volume, b"\xffCD001\1", little, little, big, big, listing)]


def main():
    work("SYSTEM.CNF").write_bytes(SYSTEM_CNF)
    make_range()
    files, jobs, place = [], [], FIRST
    for name, on_disc in FILES:
        path, sound = work(name), name.endswith(".xa")
        size = path.stat().st_size
        content = 2336 if sound else SECTOR
        sectors = -(-size // content)
        files.append((on_disc, place, sectors * SECTOR if sound else size, sound))
        for i in range(0, sectors, AT_ONCE):
            jobs.append((path, i * content, content, place + i, 0x89 if i + AT_ONCE >= sectors else 0x08))
        place += sectors

    def make(job):
        path, start, content, first, mark = job
        with open(path, "rb") as f:
            f.seek(start)
            data = f.read(AT_ONCE * content)
        return native.call("cd_sectors", data + bytes(-len(data) % content), first, content, mark)

    total = place + AFTER
    system = system_sectors(files, total)
    with open(work("disc.bin"), "wb") as f, ThreadPoolExecutor(min(4, os.cpu_count() or 1)) as pool:
        f.write(native.call("cd_sectors", bytes(SYSTEM_AREA * SECTOR), 0, SECTOR, 0x08))
        f.write(native.call("cd_sectors", b"", SYSTEM_AREA, 0, 16 - SYSTEM_AREA))
        f.write(native.call("cd_sectors", system[0], 16, SECTOR, 0x09))
        for i, data in enumerate(system[1:], 17):
            f.write(native.call("cd_sectors", data, i, SECTOR, 0x89))
        for k in range(0, len(jobs), 8):            # a few at a time: the whole image does not have to fit in memory
            for sectors in pool.map(make, jobs[k:k + 8]):
                f.write(sectors)
        f.write(native.call("cd_sectors", b"", place, 0, AFTER))
        assert f.tell() == total * RAW
    print(f"disc: {total} sectors, {total * RAW / 1e6:.0f} MB")


if __name__ == "__main__":
    main()

"""Animations of the fighters in the arcade format: writes ttt-anims.bin. The PS1 game reads ttt-animc.bin (anims_build.py)
instead: this file is only on the disc to leave the others at their tested places.

File (little endian, sections aligned on 2,048 bytes):
  header     u32 x 6: "ANI3", first ROM address of the second zone, difference between ROM address and place in the file
             for each of the two zones, number of resident animations, place of the resident packet
  zones      the two parts of the banked ROM that hold the animations, as they are: the place of an animation follows
             from its address, without an index. The second byte of an animation, always zero in the ROM and ignored by
             anim_decode(), holds its size in units of 72 bytes, so that a cache miss costs a single seek
  residents  the common animations of data/resident_anims.txt: 96 entries (ROM address u32, row u16, height u16), then
             960 rows of 128 bytes, read at once when a match starts and kept in video memory
"""
import struct

from .moves_extract import ANIM_TABLE, SECTOR, align4, align_sector, animation_address
from .paths import DATA, work

MAGIC = 0x33494E41          # "ANI3"
ZONES = (480, 224, 256)     # rows of 128 bytes in video memory: (448,0), (384,256), (384,0); Ogre's fire takes the last
RESIDENTS_MAX, ROW = 96, 128
UNIT = 72                   # unit of the size kept in the second byte
GAP_MAX = 1 << 20           # a larger gap between two animations starts a new zone
TABLE_SIZE = 0xE4F0         # of the animation table, in bytes
HEADER_MIN = 0x130          # anim_decode() always reads that much for the header of an animation


def animation_sizes(bank):
    """{address in the banked ROM: largest size given by the table}, by address."""
    sizes = {}
    for entry, size in struct.iter_unpack("<2I", bank[ANIM_TABLE:ANIM_TABLE + TABLE_SIZE]):
        at = animation_address(entry)
        assert 0 < size and at + size <= len(bank) and at % 4 == 0, hex(at)
        sizes[at] = max(size, sizes.get(at, 0))
    return dict(sorted(sizes.items()))


def _resident_packet(records):
    """Lays the resident animations out in the three zones of video memory; none lies across two zones."""
    entries, rows = [], bytearray(sum(ZONES) * ROW)
    free = [sum(ZONES[:z]) for z in range(3)]
    for line in (DATA / "resident_anims.txt").read_text(encoding="utf-8").splitlines():
        line = line.split("#")[0].split()
        if not line:
            continue
        zone, at = int(line[0]), int(line[1], 16)
        record = records[at]
        height = -(-len(record) // ROW)
        assert free[zone] + height <= sum(ZONES[:zone + 1]), f"zone {zone} is full: {at:#x}"
        entries.append((at, free[zone], height))
        rows[free[zone] * ROW:free[zone] * ROW + len(record)] = record
        free[zone] += height
    assert len(entries) <= RESIDENTS_MAX
    directory = b"".join(struct.pack("<I2H", *e) for e in entries)
    return directory + bytes(RESIDENTS_MAX * 8 - len(directory)) + rows, len(entries)


def main():
    bank = work("bankedroms.bin").read_bytes()
    sizes = animation_sizes(bank)
    addresses = list(sizes)
    # 4 more bytes: anim_decode() reads 16 bits ahead
    stored = {at: (max(size, HEADER_MIN) + 4 + UNIT - 1) // UNIT * UNIT for at, size in sizes.items()}
    cuts = [i for i in range(1, len(addresses)) if addresses[i] - addresses[i - 1] > GAP_MAX]
    assert len(cuts) == 1, "two zones of animations expected"

    image, differences, place = bytearray(SECTOR), [], {}
    for zone in (addresses[:cuts[0]], addresses[cuts[0]:]):
        start, end = zone[0], max(at + stored[at] for at in zone)
        differences.append(start - len(image))
        place.update((at, at - differences[-1]) for at in zone)
        image += bank[start:end] + bytes(max(0, end - len(bank)))
        image += bytes(align_sector(len(image)) - len(image))
    for at, where in place.items():
        assert image[where + 1] == 0 and stored[at] // UNIT < 256, hex(at)
        image[where + 1] = stored[at] // UNIT

    records = {at: bytes(image[where:where + align4(max(sizes[at], HEADER_MIN) + 4)]) for at, where in place.items()}
    packet, count = _resident_packet(records)
    struct.pack_into("<6I", image, 0, MAGIC, addresses[cuts[0]], *(d & 0xFFFFFFFF for d in differences), count,
                     len(image))
    work("ttt-anims.bin").write_bytes(image + packet)
    print(f"ttt-anims.bin: {len(image) + len(packet)} bytes, {len(sizes)} animations, {count} of them resident")


if __name__ == "__main__":
    main()

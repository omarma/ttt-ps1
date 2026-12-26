"""Reads the Tekken 3 PlayStation disc of the player: files of the image (ISO 9660), program, numbered files of
TEKKEN3.BNS, compressed pictures.

The image may have raw sectors of 2352 bytes (.bin) or sectors of 2048 bytes (.iso). Four versions of the disc hold the
same data for the two guest fighters, at other addresses of the program: see VERSIONS."""
import struct
import zlib
from types import SimpleNamespace

SECTOR = 2048

# Places in the program of the USA disc (addresses in memory unless said otherwise)
USA = dict(
    files=0x80024400,               # files of TEKKEN3.BNS: u32 sector, u32 size...
    files_step=8,                   # ... bytes per entry
    file_numbers=0x80098574,        # u16: number in that table of each logical file (0x4A + n: moves of fighter n)
    costumes=0x800958C4,            # 4 s8 per character: costumes, -1 for none
    curve_weights=0x8009671C,       # weights of the animation curves
    track_shifts=0x80096C24,        # 49 u8: shift of the steps of each animation track
    joint_slots=0x8001A330,         # 10 u8: part turned by each triple of tracks from track 19
    shoulder_matrix=0x80096EAC,     # 9 s16 (4096 = 1): turn applied to parts 2, 3 and 7
    limb_offsets=0x80096ECC,        # 8 x 3 s32: neck, shoulders, pelvis, then corrections of the four limb targets
    cancel_groups=0x80017C78,       # cancels shared by the fighters
    limb_presets=0x80017C18,        # 12 x { u16 key, u16, pointer to 4 u8 }: limbs that hit
    commands_a=0x800954D0,          # pointers to the inputs of commands 0xC00E to 0xC04C
    commands_b=0x800955CC,          # ... 0xC7FF to 0xC827
    reactions=0x80010CE8,           # reactions to a blow, 42 bytes each: 14 u16 moves, 7 s16
    throw_victims=0x800174C4,       # u16: move suffered, by number of throw
    push_curves=0x8001075C,         # 71 curves of 10 s16: how a blow pushes back
    voices=0x8001AD54,              # 24 bytes per voice
    sound_keys=0x80097050,          # u16 per sound effect: bank, program, tone
    sound_scripts=0x800971F8,       # 470 pointers to timed series of sounds
    pitches=0x8009AD18,             # 12 x 16 u16: pitches of the sound chip over an octave
    pictures=0xA9558,               # place in the program FILE of its archive of compressed pictures
    cloud_palette=120,              # number in that archive of the picture that holds the palette of Gon's cloud
)
# CRC-32 of the program -> (its name, places that differ from the USA version)
VERSIONS = {
    0x798E25FA: ("SLUS_004.02", {}),                                # USA
    0xF4EC8A5D: ("SCES_012.37", dict(                               # Europe
        file_numbers=0x8009853C, costumes=0x8009588C, curve_weights=0x800966E4, track_shifts=0x80096BEC,
        shoulder_matrix=0x80096E74, limb_offsets=0x80096E94, commands_a=0x80095498, commands_b=0x80095594,
        sound_keys=0x80097018, sound_scripts=0x800971C0, pitches=0x8009ACE0, pictures=0xA9678, cloud_palette=124)),
    0x1D24C0AD: ("SLPS_013.00", dict(                               # Japan, first version (also sold in Asia)
        files=0x800244C8, files_step=12, file_numbers=0x8009994C, costumes=0x80096D1C, curve_weights=0x80097B74,
        track_shifts=0x8009807C, joint_slots=0x8001A194, shoulder_matrix=0x80098304, limb_offsets=0x80098324,
        commands_a=0x80096928, commands_b=0x80096A24, voices=0x8001ABB8, sound_keys=0x800984A8,
        sound_scripts=0x80098650, pitches=0x8009C0B4, pictures=0xAAC28)),
    0xA17E6857: ("SLPS_013.00", dict(                               # Japan, Rev 1
        files=0x8002466C, file_numbers=0x80098954, costumes=0x80095CE8, curve_weights=0x80096B40,
        track_shifts=0x80097048, shoulder_matrix=0x800972D0, limb_offsets=0x800972F0, commands_a=0x800958F4,
        commands_b=0x800959F0, sound_keys=0x80097474, sound_scripts=0x8009761C, pitches=0x8009B0BC, pictures=0xA9B78)),
}


def open_disc(path):
    """(open file, bytes per sector, place of the data in a sector, volume descriptor), or None if it is not a disc."""
    f = open(path, "rb")
    for stride, start in ((2352, 24), (SECTOR, 0)):
        f.seek(16 * stride + start)
        volume = f.read(SECTOR)
        if len(volume) == SECTOR and volume[1:6] == b"CD001":
            return f, stride, start, volume
    f.close()
    return None


def read_sectors(f, stride, start, sector, size):
    """`size` bytes from the beginning of a sector."""
    f.seek(sector * stride)
    raw = memoryview(f.read(-(-size // SECTOR) * stride))
    return b"".join(raw[k + start:k + start + SECTOR] for k in range(0, len(raw), stride))[:size]


def find_files(f, stride, start, volume):
    """{name in capitals: (sector, size)} of every file of the disc, folders left out of the names."""
    files = {}

    def walk(sector, size):
        raw = read_sectors(f, stride, start, sector, size)
        place = 0
        while place < len(raw):
            length = raw[place]
            if not length:                  # no entry crosses a sector: go to the next one
                place = (place // SECTOR + 1) * SECTOR
                continue
            name_length = raw[place + 32]
            name = raw[place + 33:place + 33 + name_length].decode("ascii", "replace").split(";")[0].upper()
            entry = struct.unpack_from("<I4xI", raw, place + 2)
            if not raw[place + 25] & 2:
                files[name] = entry
            elif name_length > 1:           # the one-letter names are the folder itself and its parent
                walk(*entry)
            place += length

    walk(*struct.unpack_from("<I4xI", volume, 158))
    return files


def lz_decode(data, place=0):
    """Unpacks a compressed file of the game. Each control byte gives, lowest bit first and until only its highest set
    bit remains, a byte to copy (1) or a piece already written (0): 5 bits length, 11 bits distance, 0 for the most."""
    out = bytearray()
    while data[place]:
        control = data[place]
        place += 1
        while control >= 2:
            if control & 1:
                out.append(data[place])
                place += 1
            else:
                pair = data[place] << 8 | data[place + 1]
                place += 2
                source = len(out) - (pair & 0x7FF or 0x800)
                for k in range(source, source + (pair >> 11 or 0x20)):
                    out.append(out[k] if k >= 0 else 0)
            control >>= 1
    return bytes(out)


def archive_member(archive, k, start=0):
    """Member k of an archive: u32 count, then u32 place and size of each."""
    offset, size = struct.unpack_from("<II", archive, start + 4 + 8 * k)
    return archive[start + offset:start + offset + size]


class Disc:
    """Tekken 3: `at` holds the addresses of its version, the methods read its program and its files."""

    def __init__(self, path):
        disc = open_disc(path)
        assert disc is not None, f"{path}: not a disc image"
        *self._image, volume = disc
        files = find_files(*self._image, volume)
        for name in dict.fromkeys(name for name, _ in VERSIONS.values() if name in files):
            self.program = read_sectors(*self._image, *files[name])
            version = VERSIONS.get(zlib.crc32(self.program))
            if version:
                break
        else:
            raise RuntimeError(f"no known version of Tekken 3 in {path}")
        self.at = SimpleNamespace(**{**USA, **version[1]})
        self._first = files["TEKKEN3.BNS"][0]
        self._read = {}

    @staticmethod
    def place(address):
        """Place in the program file of an address in memory."""
        return address - 0x80010000 + 0x800

    def data(self, address, size):
        return self.program[self.place(address):self.place(address) + size]

    def unpack(self, layout, address):
        return struct.unpack_from(layout, self.program, self.place(address))

    def u16(self, address):
        return self.unpack("<H", address)[0]

    def u32(self, address):
        return self.unpack("<I", address)[0]

    def file(self, number):
        if number not in self._read:
            sector, size = self.unpack("<II", self.at.files + self.at.files_step * number)
            self._read[number] = read_sectors(*self._image, self._first + sector, size)
        return self._read[number]

    def costumes(self, character):
        return [c for c in self.unpack("<4b", self.at.costumes + 4 * character) if c >= 0]

    def costume_files(self, costume):
        """(model, header of the voices, archive with the textures as member 0 and the samples of the voices as 2)"""
        return [self.file(71 + 4 * costume + k) for k in range(3)]

    def moves_file(self, fighter):
        return self.file(self.u16(self.at.file_numbers + 2 * (0x4A + fighter)))

    def picture(self, k):
        """Picture k of the program, unpacked: a TIM."""
        return lz_decode(archive_member(self.program, k, self.at.pictures))

    def command_inputs(self, code):
        """Inputs of a command, 0xC00E to 0xC04C or 0xC7FF to 0xC827, final 0 included."""
        table, first = (self.at.commands_a, 0xC00E) if code <= 0xC04C else (self.at.commands_b, 0xC7FF)
        address, inputs = self.u32(table + 4 * (code - first)), []
        while not inputs or inputs[-1]:
            inputs.append(self.u16(address + 2 * len(inputs)))
        return tuple(inputs)

    def limb_presets(self):
        """{key of a move: its 4 limbs that hit}"""
        entries = (self.unpack("<H2xI", self.at.limb_presets + 8 * k) for k in range(12))
        return {key: tuple(self.data(address, 4)) for key, address in entries}

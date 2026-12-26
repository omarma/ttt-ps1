"""Which versions of the two games did the player give? Tells it in plain words before anything is made from them.

Accepted, recognised by their content (CRC-32) and not by their file names:

    Tekken Tag Tournament, arcade, as a MAME archive: World C1 (two chip layouts), US C1, US B, Japan C1. They hold the same
    game program and the same data; only a header of the program chips changes (date, region).
    Tekken 3, PlayStation, for Dr. Bosconovitch and Gon: USA, Europe, Japan (both versions). The data of the two
    characters is the same, at other places on the disc.

MAME keeps in the archive of a version only the chips that differ from `tektagt`: those missing are taken from the
archives named tektagt*.zip next to it.

Refused: Japan B and Japan A3, whose older program has other tables at other places.
"""
import re
import struct
import zipfile
import zlib
from pathlib import Path

from . import tekken3_disc

# MAME set -> (version, CRC-32 of its two program chips)
ARCADE = {
    "tektagt": ("World, TEG2/VER.C1", 0xc6da0717, 0x25a1d2ff),
    "tektagtc1a": ("World, TEG2/VER.C1, set 2", 0xc0800960, 0xc0476713),
    "tektagtuc1": ("US, TEG3/VER.C1", 0x1efb7b85, 0x7caef9b2),
    "tektagtub": ("US, TEG3/VER.B", 0x97df2855, 0x1dbe7591),
    "tektagtjc1": ("Japan, TEG1/VER.C1", 0xadbdfc2e, 0x2fa33418),
    "tektagtjb": ("Japan, TEG1/VER.B", 0xca6c305f, 0x5413e2ed),
    "tektagtja3": ("Japan, TEG1/VER.A3", 0x17c4bf36, 0x97cd9524),
}
OLDER = ("tektagtjb", "tektagtja3")
PROGRAM = ("teg2verc1.2e", "teg2verc1.2j")
# data chips of `tektagt`, also those of the other sets but one
DATA = {
    "teg1_rom0e.ic9": 0xc962a373, "teg1_rom0o.ic13": 0xbadb7dcf, "teg1_rom1e.ic10": 0xb3d56124,
    "teg1_rom1o.ic14": 0x2434ceb6, "teg1_rom2e.ic11": 0x6e5c3428, "teg1_rom2o.ic15": 0x21ce9dfa,
    "flel.ic4": 0x88b3823c, "fleu.ic5": 0x36df0867, "flol.ic6": 0x03a76765, "flou.ic7": 0x6d6947d1,
    "teg1.11s": 0x67d0c469, "teg1_wave0.ic1": 0x4bd99104, "teg1_wave1.ic12": 0xdbc74fff,
}
# `tektagtc1a` holds the same data in other chips: each chip above = two of these end to end, or one byte in
# two of one of them
SPLIT = {
    "teg1_rom0e.ic9": (0xcf984e85, 0xea088657), "teg1_rom0o.ic13": (0x927723a5, 0xa85aa306),
    "teg1_rom1e.ic10": (0x8552f0ef, 0x86eb5abe), "teg1_rom1o.ic14": (0x13eb424b, 0x25131a87),
    "teg1_rom2e.ic11": (0xabdfc6ca, 0x8c03b301), "teg1_rom2o.ic15": (0xed5ec7f7, 0xc873c362),
    "flel.ic4": (0x612f6a37, slice(0, None, 2)), "fleu.ic5": (0x612f6a37, slice(1, None, 2)),
    "flol.ic6": (0x0c9292ce, slice(0, None, 2)), "flou.ic7": (0x0c9292ce, slice(1, None, 2)),
    "teg1_wave0.ic1": (0x1865336f, 0xbc0325bf), "teg1_wave1.ic12": (0xf5ab70e6, 0x6c654921),
}
# the one byte of the dump of `tektagtc1a` that no other set has: chip, place, value everywhere else
ODD_BYTE = ("teg1_rom1o.ic14", 0x3D0000, 0)
# program of the disc -> (serial number, version, CRC-32 of the program and of TEKKEN3.BNS)
TEKKEN3 = {
    "SLUS_004.02": (("SLUS-00402", "USA", 0x798e25fa, 0xa2631bd2),),
    "SCES_012.37": (("SCES-01237", "Europe", 0xf4ec8a5d, 0xb1c00f78),),
    "SLPS_013.00": (("SLPS-01300", "Japan", 0x1d24c0ad, 0xb0745980), ("SLPS-01300", "Japan, Rev 1", 0xa17e6857, 0x11e27494)),
}
NEED_ARCADE = """The port needs the arcade version of Tekken Tag Tournament, as a MAME archive (.zip): World C1, US C1, US B or
Japan C1 (tektagt, tektagtc1a, tektagtuc1, tektagtub, tektagtjc1). If your archive only holds the chips of its version,
put the archive of the World version, tektagt.zip, in the same folder."""
NEED_TEKKEN3 = """Dr. Bosconovitch and Gon come from the PlayStation disc of Tekken 3: USA (SLUS-00402), Europe (SCES-01237) or
Japan (SLPS-01300), as an image (.cue, .bin or .iso)."""


class WrongFile(Exception):
    """The player gave a file that cannot be used; the message says why and what is needed."""

    def __init__(self, path, found, need):
        super().__init__(f"{path}\n{found}\n\n{need}")


class Arcade:
    """An accepted archive: read(chip of `tektagt`) gives the same bytes whatever the version, except the program chips."""

    def __init__(self, path, version, chips, members):
        self.path, self.version, self.chips, self.members = path, version, chips, members

    def _part(self, crc):
        path, member = self.members[crc]
        with zipfile.ZipFile(path) as z:
            return z.read(member)

    def read(self, name):
        how = self.chips[name]
        if isinstance(how, int):
            return self._part(how)
        first = self._part(how[0])
        data = first[how[1]] if isinstance(how[1], slice) else first + self._part(how[1])
        if name == ODD_BYTE[0]:
            data = data[:ODD_BYTE[1]] + bytes([ODD_BYTE[2]]) + data[ODD_BYTE[1] + 1:]
        if zlib.crc32(data) != DATA[name]:
            raise WrongFile(self.path, f"Damaged data ({name}).", NEED_ARCADE)
        return data


def _members(path):
    """{CRC-32: (archive, name in it)}"""
    with zipfile.ZipFile(path) as z:
        return {i.CRC: (path, i.filename) for i in z.infolist() if i.file_size}


def _find_data(members):
    """(where each data chip is, as in Arcade.chips; names of those missing)"""
    chips, missing = {}, []
    for name, crc in DATA.items():
        split = SPLIT.get(name)
        if crc in members:
            chips[name] = crc
        elif split and all(isinstance(c, slice) or c in members for c in split):
            chips[name] = split
        else:
            missing.append(name)
    return chips, missing


def check_arcade(path):
    """The archive as an Arcade. Stops on anything that is not accepted."""
    path = Path(path)
    if not path.is_file():
        raise WrongFile(path, "File not found.", NEED_ARCADE)
    try:
        members = _members(path)
    except (zipfile.BadZipFile, OSError):
        raise WrongFile(path, "Not a readable .zip archive. A disc image (PlayStation 2 version) cannot be used.",
                           NEED_ARCADE) from None
    sets = [g for g, (_, *program) in ARCADE.items() if all(c in members for c in program)]
    if not sets:
        if {Path(n).name for _, n in members.values()} & {*PROGRAM, *DATA}:
            raise WrongFile(path, "The program chips are missing, damaged or modified.", NEED_ARCADE)
        raise WrongFile(path, "No known version of Tekken Tag Tournament in this archive.", NEED_ARCADE)
    if sets[0] in OLDER:
        raise WrongFile(path, f"Found: Tekken Tag Tournament ({ARCADE[sets[0]][0]}), MAME set {sets[0]}. "
                           "This older version of the program cannot be used.", NEED_ARCADE)
    version, *program = ARCADE[sets[0]]
    chips, missing = _find_data(members)
    if missing:
        for other in sorted(path.absolute().parent.glob("*")):
            if re.fullmatch(r"tektagt.*\.zip", other.name, re.I) and other.name != path.name:
                try:
                    members = {**_members(other), **members}
                except (zipfile.BadZipFile, OSError):
                    continue
        chips, missing = _find_data(members)
    if missing:
        what = ("only the chips of this version, without the data chips" if len(missing) == len(DATA) else
                f"{len(missing)} data chip(s) missing or damaged: {', '.join(missing)}")
        raise WrongFile(path, f"Found: Tekken Tag Tournament ({version}), {what}.", NEED_ARCADE)
    chips.update(zip(PROGRAM, program))
    return Arcade(path, version, chips, members)


def data_track(path):
    """The first file named by a .cue, or the path itself."""
    path = Path(path)
    if path.suffix.lower() == ".cue" and path.is_file():
        m = re.search(r'^\s*FILE\s+"([^"]+)"', path.read_text(encoding="utf-8", errors="replace"), re.M)
        if m:
            return path.parent / m[1]
    return path


def check_tekken3(path):
    """Path of the data track of Tekken 3 and its version. Stops on anything that is not accepted."""
    path = data_track(path)
    if not path.is_file():
        raise WrongFile(path, "File not found.", NEED_TEKKEN3)
    disc = tekken3_disc.open_disc(path)
    if disc is None:
        raise WrongFile(path, "Not a disc image that can be read: give the .cue, the .bin of track 1, or an .iso "
                           "(no .chd, .ecm, .pbp or .zip).", NEED_TEKKEN3)
    f, stride, start, pvd = disc
    with f:
        try:
            files = tekken3_disc.find_files(f, stride, start, pvd)
            read = lambda name: tekken3_disc.read_sectors(f, stride, start, *files[name])
            boot = read("SYSTEM.CNF").decode("ascii", "replace") if "SYSTEM.CNF" in files else ""
        except (struct.error, IndexError):
            raise WrongFile(path, "The list of files of this disc is damaged.", NEED_TEKKEN3) from None
        m = re.search(r"([A-Z]{4})[_-](\d{3})\.?(\d\d)", boot.upper())
        serial = f"{m[1]}-{m[2]}{m[3]}" if m else "no serial number"
        if "BOOT2" in boot.upper():
            raise WrongFile(path, f"Found: a PlayStation 2 disc ({serial}).", NEED_TEKKEN3)
        if "TEKKEN3.BNS" not in files and "TEKKEN3" not in boot.upper():
            raise WrongFile(path, f"Found: another disc ({serial}), not Tekken 3.", NEED_TEKKEN3)
        for name, versions in TEKKEN3.items():
            if name not in files:
                continue
            program = zlib.crc32(read(name))
            for number, version, *crcs in versions:
                if program == crcs[0]:
                    if zlib.crc32(read("TEKKEN3.BNS")) == crcs[1]:
                        return path, f"{version}, {number}"
                    raise WrongFile(path, f"Found: Tekken 3 ({version}), {number}, but damaged or modified: TEKKEN3.BNS.",
                                       NEED_TEKKEN3)
            raise WrongFile(path, f"Found: Tekken 3, {serial}, but damaged or modified: {name}.", NEED_TEKKEN3)
        raise WrongFile(path, f"Found: Tekken 3, {serial}. This version is not known.", NEED_TEKKEN3)

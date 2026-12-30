"""Pictures of the guest fighters, in the image formats of TTT.

    name        TIM of archive 0x21 (100 x 14 dots, 4 bits), written with the letters of the names of the arcade game
    thumbnail   TIM of archive 0x22 (one cell of the selection grid, 8 bits), from the selection portrait of Tekken 3
    portrait    TIM of archive 0x20 (152 x 256 dots, 8 bits), from the large portrait of Tekken 3
    cloud       palette (32 bytes) then 64 x 128 halfwords at 4 bits: the 27 frames of Gon's cloud, eight per line
    pads        two palettes (1024 bytes) then 100 x 136 halfwords at 8 bits: the digital pad above the DualShock

Resizing and choice of colours follow the integer arithmetic of the Pillow library (8-bit resampling with 22-bit
coefficients, then median cut), rewritten here: same picture to the byte, without the library."""
import math
import struct

import numpy as np

from . import tekken3_disc
from .guest_models import read_tims, write_tim
from .paths import work

PROGRAM_BASE = 0x80010000
ARCHIVE_DIRECTORY = 0x80195E38          # archive_dir_rom: one pointer per archive, every 8 bytes
NAMES, THUMBNAILS = 0x21, 0x22          # archives of the arcade game


def rom_bytes(address, size):
    """Bytes at a ROM address: the banked ROMs, then the program ROM from 0x04000000."""
    with open(work("maincpu.bin" if address >> 26 else "bankedroms.bin"), "rb") as f:
        f.seek(address & 0x03FFFFFF)
        return f.read(size)


def archive_member(archive, k):
    with open(work("game.bin"), "rb") as f:
        f.seek(ARCHIVE_DIRECTORY - PROGRAM_BASE + 8 * archive)
        entry, = struct.unpack("<I", f.read(4))
        f.seek(entry - PROGRAM_BASE)
        start, = struct.unpack("<I", f.read(4))
    offset, size = struct.unpack("<II", rom_bytes(start + 4 + 8 * k, 8))
    return rom_bytes(start + offset, size)


# --- resizing ---

def _triangle(x):
    return max(0.0, 1.0 - abs(x))


def _lanczos3(x):
    def sinc(x):
        x *= math.pi
        return math.sin(x) / x if x else 1.0
    return sinc(x) * sinc(x / 3) if -3.0 <= x < 3.0 else 0.0


BILINEAR, LANCZOS = (_triangle, 1.0), (_lanczos3, 3.0)      # kernel, half width


def _weights(size, new_size, kernel):
    """[(first source dot, whole weights that add up to about 2^22)], one per dot of the new line."""
    kernel, half_width = kernel
    scale = size / new_size
    spread = max(scale, 1.0)
    half_width *= spread
    result = []
    for x in range(new_size):
        centre = (x + 0.5) * scale
        first = max(int(centre - half_width + 0.5), 0)
        last = min(int(centre + half_width + 0.5), size)
        w = [kernel((s - centre + 0.5) * (1.0 / spread)) for s in range(first, last)]
        total = 0.0
        for v in w:                         # one by one: sum() of recent Pythons rounds differently
            total += v
        w = [v * (1.0 / total) * (1 << 22) for v in w]
        result.append((first, np.array([int(v - 0.5) if v < 0 else int(v + 0.5) for v in w], dtype=np.int64)))
    return result


def resize(image, width, height, kernel):
    """Height x width x channels image of bytes, resized one direction after the other and rounded in between. The lines
    come first, except when only the height shrinks."""
    image = image.astype(np.int64)
    directions = [(1, width), (0, height)]
    if height < image.shape[0] and width >= image.shape[1]:
        directions.reverse()
    for axis, size in directions:
        source = np.moveaxis(image, axis, 0)
        lines = [np.tensordot(w, source[first:first + len(w)], 1)
                 for first, w in _weights(len(source), size, kernel)]
        image = np.moveaxis(np.clip((np.array(lines) + (1 << 21)) >> 22, 0, 255), 0, axis)
    return image


# --- choice of colours ---

class _Heap:
    """Binary heap, largest number of dots first. Boxes of equal size must leave in this precise order."""

    def __init__(self):
        self.items = [None]

    def add(self, box):
        items = self.items
        items.append(box)
        k = len(items) - 1
        while k > 1 and box.dots > items[k // 2].dots:
            items[k] = items[k // 2]
            k //= 2
        items[k] = box

    def remove(self):
        items = self.items
        top, last = items[1], items.pop()
        count, k = len(items) - 1, 1
        if not count:                       # it was the only one
            return top
        while 2 * k <= count:
            child = 2 * k
            if child < count and items[child].dots < items[child + 1].dots:
                child += 1
            if last.dots > items[child].dots:
                break
            items[k] = items[child]
            k = child
        items[k] = last
        return top


class _Box:
    def __init__(self, colours, counts):
        self.colours, self.counts, self.dots, self.halves = colours, counts, int(counts.sum()), ()
        self.spread = colours.max(0) - colours.min(0)

    def split(self):
        """In two along the widest axis (weights of brightness), at the median dot; equal values stay together."""
        axis = int(np.argmax(self.spread * (77, 150, 29)))
        value = self.colours[:, axis]
        order = np.argsort(-value, kind="stable")
        middle = np.flatnonzero(np.cumsum(self.counts[order]) * 2 > self.dots)[0]
        limit = value[order[middle]]
        high = value >= limit if limit > value.min() else value > limit
        self.halves = [_Box(self.colours[part], self.counts[part]) for part in (high, ~high)]
        return self.halves

    def leaves(self):
        return [leaf for half in self.halves for leaf in half.leaves()] if self.halves else [self]


def quantize(image, limit):
    """Median cut of a height x width x 3 image: (palette of at most `limit` colours, number of each dot's colour)."""
    dots = image.reshape(-1, 3).astype(np.int64)
    colours, inverse, counts = np.unique(dots, axis=0, return_inverse=True, return_counts=True)
    root = _Box(colours, counts)
    heap = _Heap()
    heap.add(root)
    left = limit - 1
    while left and len(heap.items) > 1:
        box = heap.remove()
        if box.spread.any():                # a single colour is not split
            left -= 1
            for half in box.split():
                heap.add(half)
    leaves = root.leaves()
    palette = np.array([(2 * (b.colours * b.counts[:, None]).sum(0) + b.dots) // (2 * b.dots) for b in leaves])
    own = {tuple(c): i for i, b in enumerate(leaves) for c in b.colours.tolist()}
    # nearest colour of the palette; between equals, that of the box, then the nearest to it
    number = np.empty(len(colours), dtype=np.int64)
    for i, c in enumerate(colours):
        mine = own[tuple(c.tolist())]
        distance = ((palette - c) ** 2).sum(1)
        best = np.flatnonzero(distance == distance.min())
        if mine in best:
            number[i] = mine
        else:
            number[i] = best[np.argmin(((palette[best] - palette[mine]) ** 2).sum(1))]
    return palette.tolist(), number[inverse.reshape(-1)].reshape(image.shape[:2])


# --- pictures of the fighters ---

def _rgb(colours):
    """15-bit colours of the console -> an array with a last axis of 3 bytes."""
    colours = np.asarray(colours, np.int64)
    return np.stack([(colours >> k & 31) * 255 // 31 for k in (0, 5, 10)], -1)


def _rgb15(palette, rounding=0):
    red, green, blue = (np.minimum(np.array(palette) + rounding >> 3, 31)).T
    return red | green << 5 | blue << 10


def _picture8(tim, width, height):
    """(256 colours, height x width numbers) of an 8-bit TIM."""
    (eight_bits, palette, image), = read_tims(tim)
    assert eight_bits and palette[2:4] == (256, 1) and image[2:4] == (width // 2, height), (palette[:4], image[:4])
    return np.frombuffer(palette[4], "<u2"), np.frombuffer(image[4], np.uint8).reshape(height, width)


def thumbnail(disc, character):
    """Cell of the selection grid: 42 x 27 dots with their grey frame, in a picture of 64 x 32."""
    palette, dots = _picture8(disc.picture(9 + character), 32, 58)
    cell = np.full((27, 42, 3), 128)
    cell[1:-1, 1:-1] = resize(_rgb(palette[dots]), 40, 25, LANCZOS)
    colours, dots = quantize(cell, 254)
    # number 0 is transparent, and so is black: a black dot takes the darkest other colour
    palette = np.ones(256, "<u2")
    palette[0] = 0
    palette[1:1 + len(colours)] = np.maximum(_rgb15(colours), 1)
    picture = np.zeros((32, 64), np.uint8)
    picture[:27, :42] = dots + 1
    head = archive_member(THUMBNAILS, 0xBF)
    return head[:20] + palette.tobytes() + head[532:544] + picture.tobytes()


def portrait(disc, character):
    """Large portrait, mirrored because the fighters of TTT face right. Number 0 is transparent; the other colours have
    their transparency bit, which the fade at the bottom of the picture needs."""
    # file 9 of the disc is the selection screen: its portraits are an archive
    palette, dots = _picture8(tekken3_disc.lz_decode(tekken3_disc.archive_member(disc.file(9), character, 0x3D4)),
                              126, 252)
    # each band of 64 lines has its own 64 colours
    colours = palette[(dots[:, ::-1] + np.arange(252)[:, None] // 64 * 64) & 0xFF]
    image = resize(_rgb(colours), 152, 256, LANCZOS)
    opaque = resize((colours[..., None] != 0) * 255, 152, 256, BILINEAR)[..., 0] >= 128
    colours, dots = quantize(np.where(opaque[..., None], image, 0), 255)
    palette = np.zeros(256, "<u2")
    values = _rgb15(colours, 4)
    palette[1:1 + len(colours)] = np.where(values == 0, 0x0421, values) | 0x8000
    dots = np.where(opaque, dots + 1, 0).astype(np.uint8)
    return write_tim(True, (0, 0, 256, 1, palette.tobytes()), (0, 0, 152 // 2, 256, dots.tobytes()))


def cloud(disc):
    (_, _, page), = read_tims(disc.picture(8))                  # effects: 256 x 256 dots at 4 bits
    palette = disc.picture(disc.at.cloud_palette)               # a TIM with a palette and no image
    assert page[:4] == (960, 256, 64, 256) and struct.unpack_from("<4H", palette, 12) == (96, 503, 16, 1)
    # cells of 16 bytes x 32 lines; the frames follow each other from the second cell of the second line
    cells = np.frombuffer(page[4], np.uint8).reshape(8, 32, 8, 16).swapaxes(1, 2).reshape(64, 32, 16)
    frames = np.zeros((32, 32, 16), np.uint8)
    frames[:27] = cells[9:36]
    return palette[20:52] + frames.reshape(4, 8, 32, 16).swapaxes(1, 2).tobytes()


# --- pads of the page CONTROLLER SETUP of the service menu ---

def pads(disc):
    """The two pads of the KEY CONFIGURATION page of Tekken 3, at the size that they have there, for a screen of 512 x 240:
    200 x 68 dots each. Number 0 is transparent. Nothing if they are not found: the page works without them."""
    code = disc.file(10)                                        # menus: the pictures of the options are an archive
    for start in range(0, len(code) - 20, 4):
        if struct.unpack_from("<II", code, start) == (2, 20) and code[start + 20:start + 24] != bytes(4):
            try:
                tims = [tekken3_disc.lz_decode(tekken3_disc.archive_member(code, k, start)) for k in (0, 1)]
            except (IndexError, ValueError, struct.error):
                continue                                        # two numbers that look like the head of an archive
            if all(len(tim) == 20128 and tim[0] == 0x10 for tim in tims):
                break
    else:
        print("  no picture of the pads on this disc: the page CONTROLLER SETUP will do without")
        return b""
    palettes, images = b"", b""
    for tim in tims:
        palette, dots = _picture8(tim, 144, 136)
        colours = palette[dots]
        image = resize(_rgb(colours), 200, 68, LANCZOS)
        opaque = resize((colours[..., None] != 0) * 255, 200, 68, BILINEAR)[..., 0] >= 128
        colours, dots = quantize(np.where(opaque[..., None], image, 0), 255)
        palette = np.zeros(256, "<u2")
        palette[1:1 + len(colours)] = np.maximum(_rgb15(colours, 4), 0x0421)
        palettes += palette.tobytes()
        images += np.where(opaque, dots + 1, 0).astype(np.uint8).tobytes()
    return palettes + images


# --- names ---

# letter: (member of the archive of names, level from which dots belong to a letter, rank of the letter in the name)
LETTERS = {
    "B": (5, 6, 0), "R": (5, 6, 1), "C": (5, 6, 3),             # BRUCE
    "O": (29, 6, 0), "G": (29, 6, 1),                           # OGRE
    "I": (14, 6, 1), "N": (14, 6, 2),                           # JIN
    "D": (7, 8, 0), "V": (7, 8, 2),                             # DEVIL
    ".": (32, 6, 1),                                            # P.JACK
    "H": (10, 6, 0),                                            # HEIHACHI
    "T": (35, 6, 0),                                            # TIGER
    "S": (37, 8, 2),                                            # YOSHIMITSU
}
AROUND = [(0, -1), (0, 1), (-1, 0), (1, 0), (-1, -1), (-1, 1), (1, -1), (1, 1)]


def _cut_letter(member, level, rank):
    """One letter of a name, as an array of dots: its bright dots touch each other, its soft edge goes to the nearest
    letter."""
    (_, _, (_, _, width, height, data)), = read_tims(archive_member(NAMES, member))
    data = np.frombuffer(data, np.uint8).reshape(height, 2 * width)
    dots = np.stack([data & 15, data >> 4], -1).reshape(height, 4 * width)

    def spread(start, wanted, directions):
        """The places reached from `start`, one step in each direction."""
        return {(y + dy, x + dx) for y, x in start for dy, dx in directions} & wanted

    free, letters = set(zip(*(k.tolist() for k in np.nonzero(dots >= level)))), []
    while free:
        letter = edge = {min(free)}
        while edge:
            free -= edge
            edge = spread(edge, free, AROUND[:4])
            letter = letter | edge
        letters.append(letter)
    middle = lambda letter: min(x for _, x in letter) + max(x for _, x in letter)
    letters.sort(key=lambda letter: (middle(letter), min(letter)))
    free = set(zip(*(k.tolist() for k in np.nonzero(dots)))).difference(*letters)
    edges = letters[:]
    while any(edges):
        for k, edge in enumerate(edges):
            edges[k] = spread(edge, free, AROUND)
            free -= edges[k]
            letters[k] = letters[k] | edges[k]
    columns = [x for _, x in letters[rank]]
    cut = np.zeros((height, max(columns) - min(columns) + 1), int)
    for y, x in letters[rank]:
        cut[y, x - min(columns)] = dots[y, x]
    return cut


def _squeeze(line, width, light):
    """A line of dots made narrower: each new dot is the average light of what it covers, drawn to the brightest."""
    scale, out = len(line) / width, []
    for x in range(width):
        left, right = x * scale, (x + 1) * scale
        whole = covered = total = 0.0
        brightest = 0
        for k in range(int(left), min(len(line) - 1, int(right)) + 1):
            part = min(right, k + 1.0) - max(left, float(k))
            if part <= 0:
                continue
            whole += part
            if line[k]:
                covered += part
                total += part * light[line[k]]
                brightest = max(brightest, line[k])
        cover = covered / whole
        if cover < 0.38:
            out.append(0)
            continue
        target = total / covered * 0.78 + light[brightest] * 0.22
        if cover < 0.78:
            target *= cover / 0.78
        out.append(min(range(1, 16), key=lambda k: abs(light[k] - target)))
    return out


def name(text):
    """A name written with the letters of the names of the arcade game, in their palette, centred on 100 x 14 dots."""
    model = archive_member(NAMES, 5)
    (_, palette, _), = read_tims(model)
    light = [red * 0.299 + green * 0.587 + blue * 0.114
             for red, green, blue in _rgb(np.frombuffer(palette[4], "<u2")).tolist()]
    placed, x = [], 0
    for character in text:                  # the letters overlap by one dot, the full stop by two
        letter = _cut_letter(*LETTERS[character])
        placed.append((x - (character == "."), letter))
        x += letter.shape[1] - 1
    line = np.zeros((14, max(x + letter.shape[1] for x, letter in placed)), int)
    for x, letter in placed:
        part = line[:, x:x + letter.shape[1]]
        np.maximum(part, letter, out=part)
    if line.shape[1] > 98:
        line = np.array([_squeeze(dots, 98, light) for dots in line.tolist()])
    picture = np.zeros((14, 100), np.uint8)
    left = (100 - line.shape[1]) // 2
    picture[:, left:left + line.shape[1]] = line
    return model[:-700] + (picture[:, ::2] | picture[:, 1::2] << 4).tobytes()

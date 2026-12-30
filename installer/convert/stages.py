"""Prints the 3D stages of the arcade on boxes without seams, the way of the PS1 (second part of ttt-floors.bin).

1. The box follows the real walls: CONTOURS goes through the corners of the arena, so that a fold of the box falls on a
   real corner and straight lines stay straight.
2. One picture, all around. Each column of texels is seen by the fight's camera turned towards it, DISTANCE behind
   the middle of the arena: the eye slides from one column to the next without a jump, even around the corners.
3. Shared edges. A tile covers 31 steps of 32 texels: its last texel is the first one of its neighbour, and both sides
   of an edge show the same texel.
4. Small panels, because the GPU ignores perspective inside a panel: large ones wave when the camera turns.
5. Palettes of 16 colours, chosen for each tile with more weight on its edges, then put in common.

File: after the 15 floors of floors.py, one block of BLOCK bytes per stage, zero without a printed scenery (stage 14),
then 15 more for the fights with True Ogre, who puts out the sky and darkens the walls. Then the same 30 again for 1 ON 1,
finer: the room of the partners holds four more pages. Little-endian integers:
    0x000 u8         columns; 0x001 u8 rows; 0x002 u16 first line of the palettes, at x 384, 4 a line
    0x004 s16[6]     heights of the edges of the rows, from top to bottom
    0x010 u8[4]      steps of texels in each row
    0x014 s16[80][2] contour: x, z of each edge of a column
    0x154 u16[320]   tile (column x rows + row): v | u / 32 << 8 | page << 11 (a rank in PAGES)
    0x3D4 u8[320]    palette of the tile
    0x514 u8[3]      red, green, blue above the wall: mean of its top line
    0x517 u8         light of the tiles (128 = as they are); 0: as they are
    0x800 u16[480][64] picture at (448, 0); 0xF800 u16[64][64] picture at (384, 256), palettes included
    0x11800 u16[256][256] picture at (512, 256), in the blocks of 1 ON 1 only
"""
import math
import os
import struct
from concurrent.futures import ProcessPoolExecutor
from functools import lru_cache
from multiprocessing import get_context

import numpy as np

from .arcade_data import Arcade
from .arcade_stage import floor_cell_size
from .arcade_math import main_axis, sin_cos
from .paths import work
from .stage_scene import EYE, FLOOR_BLOCK, Scene

FLOORS, BLOCK, FINE_BLOCK = 15 * FLOOR_BLOCK, 0x11800, 0x31800
FINE = FLOORS + 30 * BLOCK
# x, y, lines; the last four in 1 ON 1 only
PAGES = ((448, 0, 256), (448, 256, 224), (384, 256, 64), *((x, 256, 256) for x in range(512, 768, 64)))
COLUMNS, TILES = 80, 320    # at most
DISTANCE = 5000.            # from the camera to the middle of the fighters (median of the fights)
STEPS = 31                  # texels of a tile, plus the one shared with its neighbour
SCALE_X, SCALE_Y = 503., 415.   # zoom of the fights: pixels per unit at the distance 1
SAMPLES = 3                 # the picture is drawn 3 x 3 times larger, then averaged
TOP_ANGLE, SEEN_ANGLE = 24., 15.5   # degrees above the horizon: top of the wall; seen without the camera looking up
PALETTES, FINE_PALETTES = 76, 128   # at most, 4 a line at the bottom of the third page
DITHER = .7                 # strength of the dithering, in steps of the 5-bit colours
# Stage and True Ogre: (screen pixels per texel, how much coarser the top row is, palettes at most) instead of the
# result of `resolution`, outside 1 ON 1. In stage 4 a larger choice of palettes groups better, and only 76 of them end up used.
SETTINGS = {(4, False): (2., 3., 128)}

# Corners (x, z) of the box, by growing angle (0 towards +z, 90 degrees towards +x); or the radius of a round box, for
# the open arenas: about the distance of what is seen.
CONTOURS = {
    0: [(0, 14100), (14100, 0), (12500, -7500), (3500, -12500), (0, -14100), (-14100, 0)],
    1: [(16500, 11400), (15500, 5500), (11500, -7500), (8500, -11500), (-10500, -13300), (-16300, -9500),
        (-16300, 11400)],
    2: 13500,
    3: 20000,
    4: [(10000, 10040), (10000, -11000), (-10000, -11000), (-10000, 10040)],
    5: [(4500, 13000), (13800, -4500), (9500, -11500), (-9700, -11000), (-15000, -4500), (-3800, 13000)],
    6: [(15500, 11500), (15500, -11500), (-15500, -11500), (-15500, 11500)],
    7: 22000,
    8: [(12500, 10050), (12500, -10500), (-12500, -10500), (-12500, 10050)],
    9: 16000,
    10: 13500,
    11: [(10600, 10600), (10600, -10600), (-10600, -10600), (-10600, 10600)],
    12: [(9000, 15000), (15000, 9000), (15000, -9000), (9000, -15000), (-9000, -15000), (-15000, -9000), (-15000, 9000),
         (-9000, 15000)],
    13: 13500,
}


# --- the box -------------------------------------------------------------------------------------------------------

def tangent(degrees):
    s, c = sin_cos(degrees * math.pi / 180)
    return float(s) / float(c)


def sides(stage):
    """The straight sides of a contour: (corner, next corner, length, distance to the middle)."""
    c = CONTOURS[stage]
    for (x0, z0), (x1, z1) in zip(c, c[1:] + c[:1]):
        length = math.sqrt((x1 - x0) ** 2 + (z1 - z0) ** 2)
        yield (x0, z0), (x1, z1), length, abs(x0 * z1 - x1 * z0) / length


def panels(stage, grain):
    """Corners of the panels around the box: the same width on the screen, and one on every corner of the contour."""
    c = CONTOURS[stage]
    if not isinstance(c, list):
        count = round(2 * math.pi * c * SCALE_X / (c + DISTANCE) / (STEPS * grain))
        return (np.stack(sin_cos(np.arange(count) * 2 * math.pi / count), -1) * c).round().astype(int)
    points = []
    for (x0, z0), (x1, z1), length, middle in sides(stage):
        count = max(1, round(length * SCALE_X / (middle + DISTANCE) / (STEPS * grain)))
        points += [(x0 + (x1 - x0) * i / count, z0 + (z1 - z0) * i / count) for i in range(count)]
    return np.array(points).round().astype(int)


def rows(stage, cell, grain, coarser):
    """(top, bottom, texels) of the rows: first what only a camera looking up sees, `coarser` times larger, then what
    the fights show, down to under the floor. cell: side of a cell of the floor."""
    c = CONTOURS[stage]
    near, far = (min(d for *_, d in sides(stage)), max(math.sqrt(x * x + z * z) for x, z in c)) \
        if isinstance(c, list) else (c, c)
    # Seen from the camera, the foot covers the edge of the floor drawn by the game (26 quarters of a cell beyond the
    # fighters), even in the corners. 420 is enough for stage 4.
    foot = 420 if stage == 4 else max(420, round(-EYE * ((far + DISTANCE) / (26 * cell / 4 + DISTANCE) - 1)))
    near += DISTANCE
    top, seen = EYE - near * tangent(TOP_ANGLE), EYE - near * tangent(SEEN_ANGLE)
    texel = near / SCALE_Y * grain
    steps, edges = round((foot - seen) / texel / 3), [seen + (foot - seen) * i / 3 for i in range(4)]
    out = [(top, seen, max(8, round((seen - top) / texel / coarser)))]
    out += [(a, b, steps) for a, b in zip(edges, edges[1:])]
    return [(round(a), round(b), steps) for a, b, steps in out]


def place_tiles(columns, heights, palette_lines, fine):
    """Places of the tiles in the pages: {(row, column): (page, pile, line)}, or None if they do not fit. A page has 8
    piles; the highest tiles go first, each on the first pile where it fits."""
    pages = range(len(PAGES) if fine else 3)
    used, places = [[0] * 8 for _ in pages], {}
    room = [PAGES[p][2] - palette_lines * (p == 2) for p in pages]
    if columns > COLUMNS or columns * len(heights) > TILES:
        return None
    for r in sorted(range(len(heights)), key=lambda r: -heights[r]):
        for i in range(columns):
            p, u = next(((p, u) for p in pages for u in range(8) if used[p][u] + heights[r] <= room[p]), (None, 0))
            if p is None:
                return None
            places[r, i] = p, u, used[p][u]
            used[p][u] += heights[r]
    return places


def resolution(stage, cell, fine):
    """The finest print, from 2 screen pixels per texel (1 in 1 ON 1), whose tiles and palettes fit in the game's room,
    then the finest top row with it."""
    lines = -(-(FINE_PALETTES if fine else PALETTES) // 4)

    def fits(grain, coarser):
        heights = [steps + 1 for *_, steps in rows(stage, cell, grain, coarser)]
        return place_tiles(len(panels(stage, grain)), heights, lines, fine) is not None
    grain = 1. if fine else 2.
    while not fits(grain, 3.):
        grain = round(grain + .02, 2)
    return grain, next(c for c in (1., 1.2, 1.4, 1.6, 1.8, 2., 2.25, 2.5, 3.) if fits(grain, c))


def print_box(scene, corners, bands):
    """The picture of each row: (steps + 1) x (STEPS x columns) texels in 0 to 255. Its last line is the first one of
    the next row."""
    t = (np.arange(STEPS * SAMPLES) + .5) / (STEPS * SAMPLES)
    points = (corners[:, None] + (np.roll(corners, -1, 0) - corners)[:, None] * t[:, None]).reshape(-1, 2)
    heights = [y0 + (y1 - y0) * ((np.arange((steps + 1) * SAMPLES) + .5) / SAMPLES - .5) / steps
               for y0, y1, steps in bands]
    out = []
    for image in scene.columns(points, heights):
        image = np.roll(image, SAMPLES // 2, 1)         # texel 0 is centred on the edge of the panel
        image = np.minimum(image, 255).reshape(len(image) // SAMPLES, SAMPLES, -1, SAMPLES, 3)
        out.append(image.mean((1, 3)))
    for a, b in zip(out, out[1:]):
        a[-1] = b[0] = (a[-1] + b[0]) / 2
    return out


# --- palettes ------------------------------------------------------------------------------------------------------

BAYER = (np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) + .5) / 16 - .5


def count_colours(image):
    """(colours, weights) of a tile in 0 to 31: the colours rounded to a half, as one number, and their weight, which is
    4 for each texel of the edges."""
    weights = np.ones(image.shape[:2])
    weights[[0, -1]] = weights[:, [0, -1]] = 4
    r, g, b = np.moveaxis(np.round(image * 2).astype(np.int64), -1, 0)
    return merge((r << 12 | g << 6 | b).ravel(), weights.ravel())


def merge(colours, weights):
    colours, inverse = np.unique(colours, return_inverse=True)
    return colours, np.bincount(inverse, weights)


def halves(colours):
    """Red, green and blue, in halves, of the numbers of count_colours."""
    return np.stack([colours >> 12, colours >> 6 & 63, colours & 63], -1)


def choose_colours(colours, weights, rounds):
    """16 colours for these: weighted k-means that starts from the quantiles of the main axis."""
    c = halves(colours) / 2
    if len(c) > 16:
        r, g, b = (c - (c * weights[:, None]).sum(0) / weights.sum()).T
        x, y, z = main_axis([[float((i * weights * j).sum()) for j in (r, g, b)] for i in (r, g, b)])
        order = np.argsort(r * x + g * y + b * z, kind="stable")
        q = np.searchsorted(np.cumsum(weights[order]), (np.arange(16) + .5) / 16 * weights.sum())
        k = c[order[np.minimum(q, len(order) - 1)]]
        for _ in range(rounds):
            near = squares(c, k).argmin(1)
            total = np.bincount(near, weights, 16)
            for j in range(16):
                if total[j]:
                    s = near == j
                    k[j] = (c[s] * weights[s, None]).sum(0) / total[j]
                else:                                   # useless colour: sent where the error is the worst
                    k[j] = c[(((c - k[near]) ** 2).sum(1) * weights).argmax()]
        c = k
    return np.concatenate([c, np.repeat(c[-1:], 16 - len(c), 0)])


def squares(c, k):
    """Squared distances between the colours c and k."""
    r, g, b = (c[..., i, None] - k[:, i] for i in range(3))
    return r * r + g * g + b * b


def errors(tiles, palettes):
    """Error of each tile (its colours and weights) with each palette. Whole numbers only."""
    every, inverse = np.unique(np.concatenate([c for c, _ in tiles]), return_inverse=True)
    k = np.clip(np.round(np.array(palettes)), 0, 31).astype(np.int32).reshape(-1, 3) * 2
    found = squares(halves(every).astype(np.int32), k).reshape(len(every), -1, 16).min(2)
    ends = np.cumsum([len(c) for c, _ in tiles])
    return np.array([(found[inverse[end - len(c):end]] * w[:, None]).sum(0) for (c, w), end in zip(tiles, ends)])


def make_palettes(images, most):
    """16-colour tiles: (colour numbers, palette) of each, and the palettes, `most` at most, in 15-bit words."""
    images = [x * 31 / 255 for x in images]
    tiles = [count_colours(x) for x in images]
    group = list(range(len(tiles)))
    if len(tiles) <= most:
        palettes = [choose_colours(*x, 14) for x in tiles]
    else:                   # every tile chooses one of the palettes, which are then chosen again for their tiles
        flatness = [-x.std() for x in images]           # settles the draws: the most contrasted tile goes first
        order = np.lexsort((flatness, [x.mean() for x in images]))
        palettes = [choose_colours(*tiles[i], 14) for i in order[np.linspace(0, len(tiles) - 1, most).astype(int)]]
        for _ in range(8):
            error = errors(tiles, palettes)
            group, worst = error.argmin(1), np.lexsort((flatness, -error.min(1))).tolist()
            for j in range(most):
                mine = [tiles[i] for i in np.flatnonzero(group == j)]
                # a useless palette goes to the tile that has the worst one
                palettes[j] = choose_colours(*merge(*map(np.concatenate, zip(*mine))), 5) if mine else \
                    choose_colours(*tiles[worst.pop(0)], 14)
        group = errors(tiles, palettes).argmin(1).tolist()
    palettes, numbers = [np.clip(np.round(k), 0, 31).astype(int) for k in palettes], []
    for image, g in zip(images, group):
        y, x = np.indices(image.shape[:2]) % 4
        numbers.append(squares(image + BAYER[y, x][..., None] * DITHER, palettes[g].astype(float)).argmin(-1))
    words = [k[:, 0] | k[:, 1] << 5 | k[:, 2] << 10 for k in palettes]
    return numbers, group, [np.where(w == 0, 0x8000, w) for w in words]      # 0 would be transparent


# --- the file ------------------------------------------------------------------------------------------------------

arcade_files = lru_cache(None)(Arcade)      # one per process


def make_block(stage, true_ogre, fine):
    """The block of a stage."""
    arcade = arcade_files()
    cell = floor_cell_size(arcade, stage)
    grain, coarser, most = not fine and SETTINGS.get((stage, true_ogre)) or \
        (*resolution(stage, cell, fine), FINE_PALETTES if fine else PALETTES)
    corners, bands = panels(stage, grain), rows(stage, cell, grain, coarser)
    scene, columns, tiles = Scene(arcade, stage, true_ogre, DISTANCE), len(corners), []
    for image in print_box(scene, corners, bands):
        image = np.concatenate([image, image[:, :1]], 1)
        tiles += [image[:, STEPS * i:STEPS * (i + 1) + 1] for i in range(columns)]
    numbers, group, palettes = make_palettes(tiles, most)

    head, vram = bytearray(0x800), np.zeros((512, 1024), np.uint16)
    used = sorted(set(group))
    lines = -(-len(used) // 4)
    first = 320 - lines
    places = place_tiles(columns, [steps + 1 for *_, steps in bands], lines, fine)
    assert places, f"stage {stage} does not fit"
    struct.pack_into("<2BH", head, 0, columns, len(bands), first)
    struct.pack_into(f"<{len(bands) + 1}h", head, 4, *(top for top, *_ in bands), bands[-1][1])
    head[0x10:0x10 + len(bands)] = bytes(steps for *_, steps in bands)
    struct.pack_into(f"<{2 * columns}h", head, 0x14, *corners.ravel().tolist())
    for i, g in enumerate(used):
        vram[first + i // 4, 384 + 16 * (i % 4):][:16] = palettes[g]
    for (r, i), (page, pile, line) in places.items():
        k, (x, y, _) = r * columns + i, PAGES[page]
        n = numbers[k].astype(np.uint16)
        vram[y + line:y + line + len(n), x + 8 * pile:x + 8 * pile + 8] = \
            n[:, 0::4] | n[:, 1::4] << 4 | n[:, 2::4] << 8 | n[:, 3::4] << 12
        struct.pack_into("<H", head, 0x154 + 2 * (i * len(bands) + r), line | pile << 8 | page << 11)
        head[0x3D4 + i * len(bands) + r] = used.index(group[k])
    shade = scene.stage.shade
    top = np.concatenate([palettes[group[k]][numbers[k][0]] for k in range(columns)])
    mean = [float(np.mean(top >> shift & 31)) * 255 / 31 for shift in (0, 5, 10)]
    head[0x514:0x518] = *(round(m * shade / 128) for m in mean), shade & 127
    pictures = [vram[:480, 448:512], vram[256:320, 384:448]] + [vram[256:, 512:768]] * fine
    block = bytes(head) + b"".join(x.astype("<u2").tobytes() for x in pictures)
    assert len(block) == (FINE_BLOCK if fine else BLOCK)
    return block


def main():
    path = work("ttt-floors.bin")
    floors = path.read_bytes()[:FLOORS]
    assert len(floors) == FLOORS, "the floors are made first"
    data = bytearray(FINE + 30 * FINE_BLOCK)
    data[:FLOORS] = floors
    jobs = [(stage, true_ogre, fine) for fine in (True, False) for true_ogre in (False, True) for stage in CONTOURS]
    with ProcessPoolExecutor(min(os.cpu_count() or 1, 8), get_context("spawn")) as pool:
        for (stage, true_ogre, fine), block in zip(jobs, pool.map(make_block, *zip(*jobs))):
            at = (FINE if fine else FLOORS) + (stage + 15 * true_ogre) * len(block)
            data[at:at + len(block)] = block
    path.write_bytes(data)
    print(f"stages: {len(jobs)} printed")


if __name__ == "__main__":
    main()

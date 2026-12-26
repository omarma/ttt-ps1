"""An arcade stage as triangles in the world of the game, and the picture of it seen column by column.

World: y down, the fighters' floor at y = 0, the middle of the fighters at the origin.

Columns: each column of the picture has its own camera, turned towards its point (x, z) of the contour, `distance`
behind the middle of the arena and EYE above the floor. It sees only what the vertical plane through the middle, itself
and its point crosses. `columns` draws many at once, with true perspective and a depth buffer, and gives exactly what
drawing the triangles one after another in the game's order would give.

The results must be the same on every processor: only plain operations on arrays and arcade_math here, no matrix product
or einsum, which round differently with and without fused multiply-add."""
import math
from functools import cached_property

import numpy as np

from .arcade_math import arctan2, fused, hypotenuse, sin_cos
from .arcade_stage import CELL_BOTTOM, CELL_COLOUR, CELL_TEXTURE, GRADIENT, PLAIN, Stage
from .paths import work

EYE = -1050.            # height of the camera (median of the fights)
NEAR = 40.              # what is closer to the camera is cut off
TURN = 4096             # units of angle in a turn
FLOOR_BLOCK = 0x6000    # floors.py: a stage's floor in ttt-floors.bin
FLOOR_REACH = 14        # cells of floor drawn on each side of the middle
CHUNK = 96              # columns drawn at once


def texels(vram, u, v, clut, page):
    """15-bit colours of the texels (u, v); 0 is transparent. Bits of a page: 0-3 x / 64, 4 y / 256, 7 on: 8-bit
    texels, off: 4-bit, 11 y / 512."""
    x, y = (page & 15) * 64, (page >> 4 & 1) * 256 + (page >> 11 & 1) * 512
    wide = page >> 7 & 1                                # 4 texels a word, or 2
    word = vram[y + v & 1023, x + (u >> (2 - wide)) & 1023].astype(np.int64)
    number = word >> (u << (2 + wide) & 12) & np.where(wide, 255, 15)
    return vram[clut >> 6 & 1023, (clut & 63) * 16 + number & 1023].astype(np.int64)


def rgb(words):
    return np.stack([words & 31, words >> 5 & 31, words >> 10 & 31], -1) * (255 / 31)


class Triangles:
    """points (n, 3, 3); uv (n, 3, 2); colours (n, 3, 3), 128 = the texture as it is; facing (n, 3, 3): the points whose
    turn tells the visible side; two_sided, clut, page (-1: no texture), window (n, 4), blended."""

    def __init__(self, triangles):
        points, uv, colours, facing, clut, page, window, blended = zip(*triangles)
        self.points, self.uv, self.colours = (np.array(x, float) for x in (points, uv, colours))
        self.two_sided = np.array([x is None for x in facing])
        self.facing = np.array([x or [(0, 0, 0)] * 3 for x in facing], float)
        self.clut, self.page, self.window = (np.array(x, np.int64) for x in (clut, page, window))
        self.blended = np.array(blended)
        assert not (self.page[self.page >= 0] & 0x100).any(), "a texture without a palette"


def _halves(x, points, light):
    """The one or two triangles of a primitive."""
    uv, facing = x.uv or ((0, 0),) * 4, x.facing and [points[k] for k in x.facing]
    for corners in ((0, 1, 2), (1, 2, 3))[:len(points) - 2]:
        yield ([points[k] for k in corners], [uv[k] for k in corners],
               [[c * light for c in x.colours[k]] for k in corners], facing, x.clut, x.page, x.window, x.blended)


class Scene:
    """A stage without the grey of True Ogre: the console puts it back when it draws."""

    def __init__(self, arcade, number, true_ogre, distance):
        self.stage = stage = Stage(arcade, number, true_ogre)
        self.distance = distance
        light, triangles = 128 / stage.shade, list(self._floor(128 / stage.shade))
        for x in stage.walls:
            points = [(10. * x_, 10. * y + 50., 10. * z) for x_, y, z in x.corners]
            triangles += _halves(x, points, light)
        for x in stage.wheel:                           # in the position it has when a round begins
            s, c = (float(v) for v in sin_cos(0x555 * 2 * math.pi / TURN))
            points = [(10. * (px * c + pz * s), 10. * (py - 0x16B) + 50., 10. * (pz * c - px * s - 0x1022))
                      for px, py, pz in x.corners]
            triangles += _halves(x, points, 1.)
        self.mesh = Triangles(triangles)

    def _floor(self, light):
        """The floor under its own light, which depends only on the distance: floors.py wrote its 256 greys."""
        stage, size = self.stage, self.stage.floor.size
        block = work("ttt-floors.bin").read_bytes()[stage.number * FLOOR_BLOCK:][:FLOOR_BLOCK]
        kind, greys = block[0xE3], [float(g) for g in block[0xEC:0x1EC]]
        if stage.true_ogre and kind == 0:               # True Ogre: one light in the middle of the fighters
            kind, greys = 2, [float(min(0xC0, 0x7A120000 // ((k << 20) + (1 << 19)))) for k in range(256)]
        cells = stage.floor.cells
        for j in range(-FLOOR_REACH, FLOOR_REACH):
            for i in range(-FLOOR_REACH, FLOOR_REACH):
                uv, clut, page = cells[j % len(cells)][i % len(cells[0])]
                points = [((i + a) * size, 0, (j + b) * size) for b in (0, 1) for a in (0, 1)]
                colours = []
                for x, _, z in points:
                    square = x * x + z * z
                    k = int(max(math.sqrt(square), size) * 0x1A36 / 262144) if kind == 0 else square >> 20
                    colours.append((greys[min(k, 255)] * light,) * 3)
                for corners in ((0, 1, 2), (1, 2, 3)):
                    yield ([points[k] for k in corners], [uv[k] for k in corners], [colours[k] for k in corners], None,
                           clut, page, (0, 0, 0, 0), False)

    # --- far background

    def sky(self, angle, flat, slope):
        """Colours of the far background. Each column looks in a direction (x, z): angle = arctan2(-x, z), flat = the
        length of (x, z). slope (rows, columns or 1): how much it goes down."""
        sky, shape = self.stage.background, (len(slope), len(angle))
        image = np.zeros((*shape, 3))
        if self.stage.true_ogre:
            return image
        if sky.style == PLAIN:
            image[:] = sky.top_colour
            return image
        # line of the arcade's screen where this height falls, the camera level
        line = 120. - 375. * np.clip(-slope / flat, -6, 6)
        if sky.style == GRADIENT:
            image[:] = np.array((0x1F, 0x21, 0x70), float) * (1 - np.clip((line - sky.top) / 96, 0, 1)[..., None])
            image[line >= sky.top + 96] = sky.bottom_colour
            return image
        across = -(angle * TURN / (2 * math.pi)) % TURN * 512. / (sky.degrees * TURN / 360.) + 256.
        column = np.floor(across / 64).astype(np.int64)
        u = np.broadcast_to(np.clip(np.floor(across - 64 * column), 0, 63).astype(np.int64), shape)
        row = np.floor((line - sky.top) / 32).astype(np.int64)
        v = np.clip(np.floor((line - sky.top - 32 * row) * 2), 0, 63).astype(np.int64)
        # above and below the band: the arcade's plain colour, else the first or last line goes on
        above, below, rows = row < 0, row >= len(sky.kinds), np.clip(row, 0, len(sky.kinds) - 1)
        plain = np.zeros(shape, bool)
        if sky.has_top and any(sky.top_colour):
            plain |= above
            image[above] = sky.top_colour
        if sky.has_bottom:
            plain |= below
            image[below] = sky.bottom_colour
        v = np.where(above, 0, np.where(below, 63, v))
        kind = sky.kinds[rows, column % sky.kinds.shape[1]]
        textured = ~plain & (kind == CELL_TEXTURE)
        if self.stage.number == 5:                      # its last row is upside down (0x8011C7CC)
            v = np.where(rows == 3, 63 - v, v)
        columns = column % sky.pictures.shape[1]
        picture, clut = sky.pictures[rows, columns][textured], sky.cluts[rows, columns][textured]
        page = (picture >> 4 & 0x100) >> 4 | picture >> 8 & 15 | (picture >> 4 & 0x200) << 2
        u, v = (picture * 32 & 255) + u[textured], ((picture & 0x38) * 4 & 255) + v[textured]
        image[textured] = rgb(texels(self.stage.vram, u, v, clut, page))        # 0, the transparent one, is black
        # Above the band without a plain colour the arcade shows nothing: there the first line fades into its mean
        # colour, instead of making stripes.
        fading = ~plain & above & textured.any(0)
        if fading.any():
            share = np.clip((sky.top - line[fading]) / 40, 0, 1)[:, None]
            image[fading] = image[fading] * (1 - share) + self._sky_top * share
        image[~plain & (kind == CELL_COLOUR)] = sky.cell_colour
        image[~plain & (kind == CELL_BOTTOM)] = sky.bottom_colour
        return image

    @cached_property
    def _sky_top(self):
        """Mean colour of the first line of the band."""
        s, c = sin_cos(np.arange(0, TURN, 8) * 2 * math.pi / TURN)
        slope = (self.stage.background.top + 1 - 120.) / 375.
        return self.sky(arctan2(-s, c), np.sqrt(s * s + c * c), np.array([[slope]]))[0].mean(0)

    # --- the print

    def columns(self, points, bands):
        """Pictures (heights, columns, 3) in 0 to 255, of each band (heights at the contour, evenly spaced)."""
        parts = [self._columns(points[k:k + CHUNK], bands) for k in range(0, len(points), CHUNK)]
        return [np.concatenate(images, 1) for images in zip(*parts)]

    def _columns(self, points, bands):
        reach = hypotenuse(points[:, 0], points[:, 1])
        x, z = points[:, 0] / reach, points[:, 1] / reach
        angle = x if self.stage.true_ogre else arctan2(-x, z)       # without a sky the angle is of no use
        flat = np.sqrt(x * x + z * z)
        seen = self._seen(x, z)
        out = []
        for heights in bands:
            step = heights[1] - heights[0]
            scale, horizon = (reach + self.distance) / step, (EYE - heights[0]) / step + .5
            slope = (np.arange(len(heights))[:, None] + .5 - horizon) / scale
            image = self.sky(angle, flat, slope)
            self._draw(seen, scale, horizon, image)
            out.append(image)
        return out

    def _seen(self, x, z):
        """The triangles each column may see, column by column and in drawing order, from its camera: column, triangle,
        points (n, 3, 3) (to the right, down, away), uv, colours."""
        mesh = self.mesh
        px, py, pz = np.moveaxis(mesh.points, -1, 0)
        x_, z_ = x[:, None, None], z[:, None, None]
        side = px * z_ - pz * x_
        # the plane of the column crosses it, with some margin
        column, triangle = np.nonzero((side.min(-1) <= 200) & (side.max(-1) >= -200))
        x_, z_, px, pz = x[column, None], z[column, None], px[triangle], pz[triangle]
        side = fused(pz, -x_, px * z_)
        away = fused(pz, z_, px * x_) + self.distance
        # visible side: the sign of the volume made by the camera and the three points
        fx, fy, fz = np.moveaxis(mesh.facing[triangle], -1, 0)
        fx, fy, fz = fx + self.distance * x_, fy - EYE, fz + self.distance * z_
        volume = (fx[:, 0] * (fy[:, 1] * fz[:, 2] - fz[:, 1] * fy[:, 2])
                  + fy[:, 0] * (fz[:, 1] * fx[:, 2] - fx[:, 1] * fz[:, 2])
                  + fz[:, 0] * (fx[:, 1] * fy[:, 2] - fy[:, 1] * fx[:, 2]))
        front = away > NEAR
        keep = front.any(1) & (mesh.two_sided[triangle] | (volume > 0))
        column, triangle, front = column[keep], triangle[keep], front[keep]
        seen = np.stack([side[keep], py[triangle] - EYE, away[keep]], -1)
        uv, colours = mesh.uv[triangle], mesh.colours[triangle]
        cut = np.nonzero(~front.all(1))[0]
        if len(cut):
            order, corners = [np.nonzero(front.all(1))[0]], [np.concatenate([seen, uv, colours], -1)[front.all(1)]]
            for k in cut:
                shape = _cut(np.concatenate([seen[k], uv[k], colours[k]], -1))
                for j in range(1, len(shape) - 1):
                    order.append([k])
                    corners.append(np.array([[shape[0], shape[j], shape[j + 1]]]))
            order, corners = np.concatenate(order), np.concatenate(corners)
            sort = np.argsort(order, kind="stable")
            order, corners = order[sort], corners[sort]
            column, triangle = column[order], triangle[order]
            seen, uv, colours = corners[..., :3], corners[..., 3:5], corners[..., 5:]
        return column, triangle, seen, uv, colours

    def _draw(self, seen, scale, horizon, image):
        """Draws the triangles of `_seen` over the image. scale: pixels per unit at the distance 1, for each column."""
        column, triangle, points, uv, colours = seen
        mesh, (height, width) = self.mesh, image.shape[:2]
        # corners on the screen, where the column is the pixel from x = 0 to 1
        depth, scale = points[..., 2], scale[column, None]
        x, y = points[..., 0] / depth * scale + .5, points[..., 1] / depth * scale + horizon
        area = (x[:, 1] - x[:, 0]) * (y[:, 2] - y[:, 0]) - (x[:, 2] - x[:, 0]) * (y[:, 1] - y[:, 0])
        first = np.maximum(np.trunc(y.min(1) - .5), 0).astype(np.int64)
        count = np.minimum(np.trunc(y.max(1) + .5), height - 1).astype(np.int64) - first + 1
        keep = np.nonzero((x.min(1) <= 1) & (x.max(1) >= 0) & (count > 0) & (np.abs(area) >= 1e-9))[0]
        # one line per triangle and pixel of its height; shares of its corners
        first, count = first[keep], count[keep]
        which = np.repeat(np.arange(len(keep)), count)
        line = np.arange(len(which)) - np.repeat(np.cumsum(count) - count - first, count)
        middle = line + .5
        x, y, area = x[keep] - .5, y[keep], area[keep]
        y0, y1, y2 = (y[which, k] - middle for k in range(3))
        a = (x[which, 1] * y2 - x[which, 2] * y1) / area[which]
        b = (x[which, 2] * y0 - x[which, 0] * y2) / area[which]
        c = 1 - a - b
        inside = np.nonzero((a >= -1e-9) & (b >= -1e-9) & (c >= -1e-9))[0]
        which, line, a, b, c = keep[which[inside]], line[inside], a[inside], b[inside], c[inside]
        a, b, c = a / depth[which, 0], b / depth[which, 1], c / depth[which, 2]
        near = a + b + c                                # inverse of the distance
        # the first triangle of every pixel, then the second...
        pixel = line * width + column[which]
        order = np.argsort(pixel, kind="stable")
        which, pixel, a, b, c, near = which[order], pixel[order], a[order], b[order], c[order], near[order]
        starts = np.flatnonzero(np.r_[True, pixel[1:] != pixel[:-1]]) if len(pixel) else np.zeros(0, np.int64)
        left = np.diff(np.r_[starts, len(pixel)])
        image, nearest, layer = image.reshape(-1, 3), np.zeros(height * width), 0
        while len(starts):
            at = starts + layer
            at = at[near[at] > nearest[pixel[at]] * (1 - 2e-4)]
            self._paint(at, which, pixel, (a, b, c), near, triangle, uv, colours, image, nearest)
            layer += 1
            starts, left = starts[left > layer], left[left > layer]

    def _paint(self, at, which, pixel, shares, near, triangle, uv, colours, image, nearest):
        """One triangle at most in each pixel."""
        mesh, w = self.mesh, which[at]
        t, (a, b, c), distance = triangle[w], (s[at] for s in shares), near[at]
        colour = [(a * colours[w, 0, k] + b * colours[w, 1, k] + c * colours[w, 2, k]) / distance for k in range(3)]
        colour = np.stack(colour, -1)
        opaque = np.ones(len(at), bool)
        textured = np.nonzero(mesh.page[t] >= 0)[0]
        if len(textured):
            place, window, ws = [], mesh.window[t[textured]], w[textured]
            for k in range(2):
                q = np.floor((a[textured] * uv[ws, 0, k] + b[textured] * uv[ws, 1, k] + c[textured] * uv[ws, 2, k])
                             / distance[textured] + .5).astype(np.int64) & 255
                size = window[:, 2 + k]
                place.append(np.where(window[:, 2] > 0, window[:, k] + q % np.maximum(size, 1), q))
            found = texels(self.stage.vram, *place, mesh.clut[t[textured]], mesh.page[t[textured]])
            colour[textured] = np.minimum(rgb(found) * colour[textured] / 128, 255)
            opaque[textured] = found != 0
        blended = mesh.blended[t]
        k = np.nonzero(opaque & blended)[0]
        image[pixel[at[k]]] = (image[pixel[at[k]]] + colour[k]) / 2
        k = np.nonzero(opaque & ~blended)[0]
        image[pixel[at[k]]] = colour[k]
        nearest[pixel[at[k]]] = distance[k]


def _cut(corners):
    """The part of a triangle beyond NEAR. A corner: across, down, away, u, v, r, g, b."""
    out = []
    for a, b in zip(corners, np.roll(corners, -1, 0)):
        if a[2] > NEAR:
            out.append(a)
        if (a[2] > NEAR) != (b[2] > NEAR):
            out.append(a + (NEAR - a[2]) / (b[2] - a[2]) * (b - a))
    return out

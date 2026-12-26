"""Mathematics that give the same bits on every computer, which keeps the printed stages identical.

The mathematical libraries of the systems, matrix products and numpy's versions for each kind of processor differ in the
last digit, and a last digit can change a palette. All here is made of additions, products, divisions and square roots,
one operation at a time, or of decimal numbers."""
import math
from decimal import Decimal, localcontext

import numpy as np


def _product(a, b):
    """a * b rounded, and what the rounding took away."""
    p, (a0, a1), (b0, b1) = a * b, _split(a), _split(b)
    return p, ((a0 * b0 - p) + a0 * b1 + a1 * b0) + a1 * b1


def _split(a):
    """a as the sum of two halves of 26 bits."""
    t = 134217729. * a
    high = t - (t - a)
    return high, a - high


def fused(a, b, c):
    """a * b + c rounded only once, as a processor with fused multiply-add gives it."""
    p, lost = _product(a, b)
    s = p + c
    v = s - p
    return s + (((p - (s - v)) + (c - v)) + lost)


def hypotenuse(x, y):
    """Square root of x * x + y * y, correct to the last digit."""
    x, y = np.maximum(np.abs(x), np.abs(y)), np.minimum(np.abs(x), np.abs(y))
    root = np.sqrt(x * x + y * y)
    (xx, x_), (yy, y_), (rr, r_) = _product(x, x), _product(y, y), _product(root, root)
    return root + (((xx - rr) + yy) + ((x_ - r_) + y_)) / (2 * root)


# Polynomials of sine and cosine from -pi / 4 to pi / 4, the usual ones (those of fdlibm)
SINE = (-0.16666666666666666, 0.00833333333333095, -0.00019841269836761127, 2.7557316103728802e-06,
        -2.5051132068021698e-08, 1.5918144304485914e-10)
COSINE = (0.041666666666666664, -0.0013888888888887398, 2.480158729876704e-05, -2.755731727234419e-07,
          2.0876146382232963e-09, -1.1382639806794487e-11)
HALF_PI = 1.57079632673412561417, 6.07710050650619224932e-11    # in two parts: the first has zeros at its end
PI, TENTH = Decimal("3.14159265358979323846264338327950288419717"), Decimal("0.1")


def _polynomial(x, factors):
    total = factors[-1]
    for f in reversed(factors[:-1]):
        total = fused(x, total, f)
    return total


def sin_cos(angle):
    """Sine and cosine of angles in radians, a few turns at most."""
    angle = np.asarray(angle, float)
    quarter = np.floor(angle * (2 / np.pi) + .5)
    # x + rest: what is left after the quarters of a turn
    high, low = fused(-quarter, HALF_PI[0], angle), quarter * HALF_PI[1]
    x = high - low
    rest = (high - x) - low
    xx = x * x
    xxx, s, c = xx * x, _polynomial(xx, SINE[1:]), _polynomial(xx, COSINE)
    half = .5 * xx
    top = 1 - half
    first = quarter == 0
    s = np.where(first, fused(xxx, fused(xx, s, SINE[0]), x),
                 x - ((xx * (.5 * rest - xxx * s) - rest) - xxx * SINE[0]))
    c = np.where(first, fused(xx, fused(xx, c, -.5), 1.), top + ((((1 - top) - half) - x * rest) + xx * xx * c))
    k = quarter.astype(np.int64) & 3
    return np.choose(k, (s, c, -s, -c)), np.choose(k, (c, -s, -c, s))


def _angle(y, x):
    if x == 0:
        angle = PI / 2
    else:
        t, doubled = abs(Decimal(y) / Decimal(x)), 1
        while t > TENTH:                                # half the angle
            t, doubled = t / (1 + (1 + t * t).sqrt()), 2 * doubled
        angle = term = t
        for k in range(3, 41, 2):
            term *= -t * t
            angle += term / k
        angle *= doubled
        if x < 0:
            angle = PI - angle
    return float(angle.copy_sign(Decimal(y)))


def arctan2(y, x):
    """Angles of the directions (x, y), from -pi to pi, correct to the last digit."""
    with localcontext() as context:
        context.prec = 36
        return np.array([_angle(*d) for d in zip(y.tolist(), x.tolist())])


def main_axis(rows):
    """Unit vector along the eigenvector of the largest eigenvalue of a symmetric 3 x 3 matrix (numpy.linalg.eigh).

    An eigenvector has two directions, and the users of this one depend on which: the steps are those of LAPACK (a
    reflection to make the matrix tridiagonal, then implicit QL sweeps), which settle on the same one. When all other
    eigenvalues are 0, LAPACK follows rounding noise: here the sum of the vector is then positive."""
    (a, b, c), (_, p, q), (_, _, r) = rows
    size = math.copysign(math.sqrt(b * b + c * c), -b)
    u, v = (b / size, c / size) if c else (1., 0.)
    d = [a, u * u * p + 2 * u * v * q + v * v * r, v * v * p - 2 * u * v * q + u * u * r]
    e = [size, u * v * (p - r) + (v * v - u * u) * q]
    axes = [(1., 0., 0.), (0., u, v), (0., v, -u)]
    if not c:
        d, e, axes = [a, p, r], [b, q], [(1., 0., 0.), (0., 1., 0.), (0., 0., 1.)]
    line = max(abs(d[2]), abs(e[1])) <= 1e-12 * (d[0] + d[1]) and d[0] * d[1] - e[0] * e[0] <= 1e-12 * d[0] * d[1]
    flipped = abs(d[2]) < abs(d[0])
    if flipped:
        d, e, axes = d[::-1], e[::-1], axes[::-1]

    def turn(i, j, c, s):
        axes[i], axes[j] = ([c * x + s * y for x, y in zip(axes[i], axes[j])],
                            [c * y - s * x for x, y in zip(axes[i], axes[j])])

    def done(k):
        return e[k] * e[k] <= 2. ** -106 * abs(d[k] * d[k + 1]) + 1e-300
    first = 0
    while first < 2:
        if done(first):
            first += 1
        elif first == 1 or done(1):                     # two by two: solved at once
            i, j = (first + 1, first) if flipped else (first, first + 1)
            gap, twice = d[i] - d[j], 2 * e[first]
            root = math.sqrt(gap * gap + twice * twice)
            c, s = (-gap - root, -twice) if gap >= 0 else (twice, root - gap)
            size = math.sqrt(c * c + s * s)
            turn(i, j, c / size, s / size)
            d[i], d[j] = (d[i] + d[j] + root) / 2, (d[i] + d[j] - root) / 2
            first += 2
        else:
            g = (d[1] - d[0]) / (2 * e[0])
            g = d[2] - d[0] + e[0] / (g + math.copysign(math.sqrt(g * g + 1), g))
            s, c, p = 1., 1., 0.
            for i in (1, 0):
                f, b = s * e[i], c * e[i]
                r = math.copysign(math.sqrt(f * f + g * g), g)
                c, s = abs(g / r), f / r
                if i == 0:
                    e[1] = r
                g = d[i + 1] - p
                r = (d[i] - g) * s + 2 * c * b
                p = s * r
                d[i + 1] = g + p
                g = c * r - b
                turn(i, i + 1, c, -s)
            d[0] -= p
            e[0] = g
    axis = axes[d.index(max(d))]
    return [-x for x in axis] if line and sum(axis) < 0 else axis

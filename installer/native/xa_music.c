/* Music for the disc: CD-XA, 4 bits per sample, stereo, 37,800 Hz.
 *
 * xa_music     in:  u32 pairs of samples, u32 first pair of the loop, u32 turns of the loop, u32 length of the whole once
 *                   resampled, u32 length to stretch it to (the same: no stretch), u32 silent pairs to add before it,
 *                   141 f64: the resampling filter; then the piece, s16 left and right, 88,200 Hz
 *              out: the sound groups (18 of 128 bytes) of each sector of 2,016 pairs, silence after the end
 *
 * A group holds 8 units of 28 samples, left and right in turn. For each unit, every filter is tried with the shift that
 * just fits its largest step and with the two next to it; the smallest error wins, the first one found if equal. */
#include "base.h"

#define UNIT 28
#define FILTERS 4

#define SECTOR 2016
#define UP 3                        /* 88,200 x 3 / 7 = 37,800 */
#define DOWN 7
#define HALF 70                     /* the filter has 2 x HALF + 1 values */
#define KEPT 128                    /* resampled pairs kept for the stretch */

static const int K1[FILTERS] = {0, 60, 115, 98}, K2[FILTERS] = {0, 0, -52, -55};

typedef struct {
    int a, b;                       /* the last two decoded samples */
} State;

static int fitting_shift(State s, const s16 *x, int filter)
{
    int low = 0, high = 0, right = 0;

    for (int i = 0; i < UNIT; i++) {
        int d = x[2 * i] - ((K1[filter] * s.a + K2[filter] * s.b + 32) >> 6);

        low = d < low ? d : low;
        high = d > high ? d : high;
        s.b = s.a;
        s.a = x[2 * i];
    }
    while (right < 12 && (high >> right) > 7)
        right++;
    while (right < 12 && (low >> right) < -8)
        right++;
    return 12 - right;
}

static s64 encode(State *s, const s16 *x, int filter, int shift, u8 *codes)
{
    s64 error = 0;

    for (int i = 0; i < UNIT; i++) {
        int guess = (K1[filter] * s->a + K2[filter] * s->b + 32) >> 6;
        int c = (((x[2 * i] - guess) << shift) + 2048) >> 12, v;

        c = c < -8 ? -8 : c > 7 ? 7 : c;
        v = ((c * 4096) >> shift) + guess;
        v = v < -32768 ? -32768 : v > 32767 ? 32767 : v;
        codes[i] = c & 15;
        error += (s64)(v - x[2 * i]) * (v - x[2 * i]);
        s->b = s->a;
        s->a = v;
    }
    return error;
}

/* --- The piece followed by the other turns of its loop, at 37,800 Hz. */
static const s16 *piece;
static const double *filter_of;
static int length, loop, whole, resampled;
static double recent[KEPT][2];
static int known;                   /* pairs resampled so far */

static const s16 *source(int i)
{
    if (i >= length)
        i = loop + (i - length) % (length - loop);
    return piece + 2 * i;
}

static const double *at(int i)
{
    static const double silence[2];

    if (i < 0 || i >= resampled)
        return silence;
    for (; known <= i; known++) {
        int center = DOWN * known + HALF, n = (center - 2 * HALF + UP - 1) / UP;
        double *y = recent[known % KEPT];

        if (center - 2 * HALF < 0)
            n = 0;
        y[0] = y[1] = 0;
        for (; n < whole && UP * n <= center; n++) {
            const s16 *x = source(n);
            double h = filter_of[center - UP * n];

            y[0] += x[0] * h;
            y[1] += x[1] * h;
        }
    }
    return recent[i % KEPT];
}

/* sine and cosine of 0 <= x < pi by their series */
static void trig(double x, double *s, double *c)
{
    double half = x * .5, q = -half * half, sine = 0, cosine = 0;

    for (int k = 22; k > 0; k -= 2) {
        sine = (1 + sine) * q / (k * (k + 1));
        cosine = (1 + cosine) * q / (k * (k - 1));
    }
    sine = half * (1 + sine);
    cosine += 1;
    *s = 2 * sine * cosine;
    *c = 1 - 2 * sine * sine;
}

/* Pair i of the music stretched from `resampled` to `wanted` pairs: windowed sinc on 32 points. */
static void stretched(int i, double ratio, double *y)
{
    const double pi = 3.141592653589793;
    static double turn[33][2];
    double place = i * ratio, whole_part = floor(place), f = place - whole_part, s, c, s16th, c16th;

    if (turn[0][1] == 0)
        for (int t = 0; t < 33; t++)
            sin_cos(pi * (t - 16) / 16, &turn[t][0], &turn[t][1]);
    trig(pi * f, &s, &c);
    trig(pi * f / 16, &s16th, &c16th);
    y[0] = y[1] = 0;
    for (int t = -15; t <= 16; t++) {
        const double *x = at((int)whole_part + t);
        double u = f - t, w = 1;

        if (u != 0)
            w = (t & 1 ? -s : s) / (pi * u) * (.5 + .5 * (c16th * turn[t + 16][1] + s16th * turn[t + 16][0]));
        y[0] += x[0] * w;
        y[1] += x[1] * w;
    }
}

static void write_groups(const s16 *x, State *state, u8 *out)
{
    for (int g = 0; g < SECTOR / (UNIT * 4); g++, x += UNIT * 4 * 2, out += 128) {
        for (int unit = 0; unit < 8; unit++) {
            const s16 *in = x + (unit >> 1) * UNIT * 2 + (unit & 1);
            State *now = &state[unit & 1], best = *now;
            s64 least = 1ll << 50;
            u8 codes[UNIT], kept[UNIT];
            int head = 0;

            for (int filter = 0; filter < FILTERS; filter++) {
                int fit = fitting_shift(*now, in, filter);

                for (int shift = fit ? fit - 1 : 0; shift <= fit + 1 && shift <= 12; shift++) {
                    State s = *now;
                    s64 error = encode(&s, in, filter, shift, codes);

                    if (error < least) {
                        least = error;
                        best = s;
                        head = filter << 4 | shift;
                        memcpy(kept, codes, UNIT);
                    }
                }
            }
            *now = best;
            out[4 + unit] = head;
            for (int i = 0; i < UNIT; i++)
                out[16 + 4 * i + (unit >> 1)] |= kept[i] << (unit & 1 ? 4 : 0);
        }
        memcpy(out, out + 4, 4);
        memcpy(out + 12, out + 8, 4);
    }
}

Output *EXPORT(xa_music)(const u32 *in, u32 size)
{
    int turns = in[2], wanted = in[4], before = in[5], sectors = (before + wanted + SECTOR - 1) / SECTOR;
    Output *o = output_new(sectors * (SECTOR / (UNIT * 4)) * 128);
    State state[2] = {{0, 0}, {0, 0}};
    s16 x[SECTOR * 2];

    (void)size;
    length = in[0];
    loop = in[1];
    resampled = in[3];
    whole = length + (turns - 1) * (length - loop);
    filter_of = (const double *)(in + 6);
    piece = (const s16 *)(filter_of + 2 * HALF + 1);
    for (int s = 0; s < sectors; s++) {
        for (int i = 0; i < SECTOR; i++) {
            int n = s * SECTOR + i - before;
            double y[2] = {0, 0};

            if (n >= 0 && n < wanted) {
                if (wanted == resampled)
                    memcpy(y, at(n), 16);
                else
                    stretched(n, (double)resampled / wanted, y);
            }
            for (int c = 0; c < 2; c++) {
                double v = __builtin_roundeven(y[c]);

                x[2 * i + c] = v < -32768 ? -32768 : v > 32767 ? 32767 : (s16)v;
            }
        }
        write_groups(x, state, o->bytes + s * (SECTOR / (UNIT * 4)) * 128);
    }
    return o;
}

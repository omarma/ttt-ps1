/* Animation encoder: the frames of the arcade game become curves through a few key frames, at 5 levels of quality.
 *
 * anim_fit    in:  u32 n, then n times { u32 size, the animation in the arcade format (size rounded up to 4 bytes) }
 *             out: 19 x 41 u32 (how often each symbol is used), then the curves of each animation and level, for anim_write
 * anim_write  in:  19 x 41 code lengths and a zero byte, the same animations, their curves
 *             argument: the level
 *             out: for each animation u32 size in bytes, u32 mean error and u32 largest error (1/16 unit), its record
 *
 * Every record is read back by the decoder of the game (src/port/anim_curves.h); the root must be exact. */
#include "base.h"
#include "anim_curves.h"

#define PI 3.14159265358979
#define LEVELS 5
#define MAX_FRAMES 256
#define LEVER_MIN 100.
#define RECORD_MAX 40008
#define SYMBOLS_MAX (MAX_FRAMES * 3 + AC_BONES * 4 * MAX_FRAMES + 8)

/* tolerated distance of a joint, base-2 logarithm of the angle step */
static const struct {
    double tolerance;
    int q;
} level[LEVELS] = {{7.5, 2}, {15, 3}, {28, 4}, {56, 5}, {112, 5}};

/* The skeleton all fighters share: parent and offset of each bone, in units of the game. */
static const int parent[AC_BONES] = {-1, 0, 1, 1, 3, 4, 5, 1, 7, 8, 9, 0, 11, 12, 13, 11, 15, 16};
static const double offset[AC_BONES][3] = {
    {0, 0, 0}, {0, 0, 0}, {399, 0, 0}, {309, 0, -100}, {139, 0, 0}, {299, 0, 0}, {229, 0, 0}, {309, 0, 100}, {140, 0, 0},
    {300, 0, 0}, {229, 0, 0}, {0, 0, 0}, {159, 0, -99}, {440, 0, 0}, {439, 0, 0}, {159, 0, 100}, {439, 0, 0}, {440, 0, 0}};
static double lever[AC_BONES];      /* longest chain of bones a joint moves */

typedef struct {
    int keys;
    u8 t[MAX_FRAMES];
    s16 v[MAX_FRAMES][3];
} Curve;

typedef struct {
    u8 table, symbol, bits;
    int extra;
} Symbol;

typedef struct {
    int frames;
    u16 p[MAX_FRAMES][57];
    u16 drop[3];                    /* per block of 16 frames: the low bits vanish inside it */
    u8 drop_at[3][16];
} Anim;

/* Scratch memory of the fit. */
typedef struct {
    double M[260][7], B[260][3], Y[256][3], O[256][3], R[256][9];
} Fit;

static int absolute(int x) { return x < 0 ? -x : x; }

/* --- Arcade format (same result as anim_decode() in the game). */
static void read_arcade(const u8 *b, Anim *a)
{
    static const int V[7][2] = {{0, 0}, {-0x54, 6}, {-0x14, 4}, {-4, 2}, {1, 2}, {5, 4}, {0x15, 6}};
    const u16 *w = (const u16 *)b;
    int N = a->frames = b[0], blocks = N > 2 ? (N - 2 + 15) / 16 : 0;

    memcpy(a->p[0], w + 1, 114);
    for (int block = 0; block < blocks; block++) {
        int pos = w[0x73 + block], n = N - 2 - block * 16 < 16 ? N - 2 - block * 16 : 16;

        for (int ch = 0; ch < 57; ch++) {
            const u16 *p = w + pos;
            u32 bits = *p++;
            int left = 12, length = bits & 15, shift = ch == 1 || ch == 2 ? 2 : 4, repeat = 0, code = 0;
            u16 v = a->p[0][ch];

            bits >>= 4;
            for (int j = 0; j < n; j++) {
                if (left < 16) {
                    bits += (u32)*p++ << left;
                    left += 16;
                }
                if (!repeat) {
                    code = bits & 15;
                    bits >>= 4;
                    left -= 4;
                    if (code >= 8) {
                        repeat = (bits + 1) & 15;
                        bits >>= 4;
                        left -= 4;
                        code -= 8;
                    }
                } else
                    repeat--;
                if (code == 7) {
                    if (left < 12) {
                        bits += (u32)*p++ << left;
                        left += 16;
                    }
                    v = (bits & 0xFFF) << shift;
                    bits >>= 12;
                    left -= 12;
                    if (ch < 3 && !(a->drop[ch] >> block & 1)) {
                        a->drop[ch] |= 1 << block;
                        a->drop_at[ch][block] = j;
                    }
                } else if (code) {
                    v += (V[code][0] + (int)(bits & ((1 << V[code][1]) - 1))) << shift;
                    bits >>= V[code][1];
                    left -= V[code][1];
                }
                a->p[1 + block * 16 + j][ch] = v;
            }
            pos += length;
        }
    }
    if (N > 1)
        memcpy(a->p[N - 1], w + 0x3A, 114);
}

/* --- Rotations. The angles are whole numbers (4096 per turn): their sines are computed once. */
#define TRIG 16384
static double sines[2 * TRIG][2];
static u8 sine_known[2 * TRIG];

/* The disc was first made with the GNU C library, whose sine (then cosine) of these angles is one unit off in its last
 * digit: larger, or smaller (negative numbers). Some choices between equal errors hang on it, so the same values are used. */
static const s16 off_by_one[2][30] = {
    {318, 1557, -3723, 4576, -5578, -5867, -6733, 7670, 8459, 8862, -9698, 9931, 10122, -10141, -10446, -11648, 11675,
     -12383, -12408, 12449, 13844, 14431, -14615, 15760, -15799, 15928, -15993, 16125, -16293},
    {2866, 3458, -4598, -5270, 5500, -9013, 9037, 9442, -9743, -10991, 11387, -11405, 11469, -12485, -13454, -15008, 15540}};

static void one_off(double *x, int step)
{
    u64 bits;

    memcpy(&bits, x, 8);
    bits += step;                   /* the next number away from zero, or towards it */
    memcpy(x, &bits, 8);
}

static void trig(double angle, double *s, double *c)
{
    int i = (int)angle + TRIG;

    if ((u32)i >= 2 * TRIG) {
        sin_cos(angle * 2 * PI / 4096, s, c);
        return;
    }
    if (!sine_known[i]) {
        sin_cos(angle * 2 * PI / 4096, &sines[i][0], &sines[i][1]);
        for (int k = 0; k < 2; k++)
            for (int j = 0; off_by_one[k][j]; j++)
                if (absolute(off_by_one[k][j]) == absolute(i - TRIG))
                    one_off(&sines[i][k], off_by_one[k][j] > 0 ? 1 : -1);
        sine_known[i] = 1;
    }
    *s = sines[i][0];
    *c = sines[i][1];
}

static void rotation(const double *a, double m[9])
{
    double cx, sx, cy, sy, cz, sz;

    trig(-a[0], &sx, &cx);
    trig(-a[1], &sy, &cy);
    trig(a[2], &sz, &cz);
    m[0] = cz * cy;
    m[1] = cz * sy * sx - sz * cx;
    m[2] = cz * sy * cx + sz * sx;
    m[3] = sz * cy;
    m[4] = sz * sy * sx + cz * cx;
    m[5] = sz * sy * cx - cz * sx;
    m[6] = -sy;
    m[7] = cy * sx;
    m[8] = cy * cx;
}

static double distance(const double *a, const double *b)
{
    double s = 0;

    for (int i = 0; i < 9; i++)
        s += (a[i] - b[i]) * (a[i] - b[i]);
    return s;
}

/* angle between two rotations, from the distance of their matrices */
static double angle(double s)
{
    s = sqrt(s / 8);
    return 2 * arc_sin(s < 1 ? s : 1);
}

static double wrap(double d) { return d - 4096 * floor((d + 2048) / 4096); }

/* --- Fit of a curve through given key frames: least squares, a matrix with 7 diagonals. */
static void weights(int keys, const int *t, int s, int i, double w[4])
{
    double h = t[s + 1] - t[s], u = (i - t[s]) / h, u2 = u * u, u3 = u2 * u;
    double h0 = 2 * u3 - 3 * u2 + 1, h1 = (u3 - 2 * u2 + u) * h, h2 = -2 * u3 + 3 * u2, h3 = (u3 - u2) * h;

    w[0] = 0;
    w[1] = h0;
    w[2] = h2;
    w[3] = 0;
    if (s > 0) {
        double g = t[s] - t[s - 1], a = h / (h + g) / g, b = g / (h + g) / h;

        w[0] -= h1 * a;
        w[1] += h1 * (a - b);
        w[2] += h1 * b;
    } else {
        w[1] -= h1 / h;
        w[2] += h1 / h;
    }
    if (s < keys - 2) {
        double g = t[s + 2] - t[s + 1], a = g / (h + g) / h, b = h / (h + g) / g;

        w[1] -= h3 * a;
        w[2] += h3 * (a - b);
        w[3] += h3 * b;
    } else {
        w[1] -= h3 / h;
        w[2] += h3 / h;
    }
}

static void solve(Fit *z, int keys, const int *t, int N, double (*v)[3], int Q)
{
    memset(z->M, 0, sizeof z->M);
    memset(z->B, 0, sizeof z->B);
    for (int s = 0; s < keys - 1; s++)
        for (int i = t[s]; i <= t[s + 1]; i++) {
            double w[4], p = i == 0 || i == N - 1 ? 8 : 1;

            if (i == t[s] && s > 0)
                continue;
            weights(keys, t, s, i, w);
            for (int a = 0; a < 4; a++) {
                int A = s - 1 + a;

                if (A < 0 || A >= keys || w[a] == 0)
                    continue;
                for (int d = 0; d < 3; d++)
                    z->B[A][d] += p * w[a] * z->Y[i][d];
                for (int b = 0; b < 4; b++) {
                    int C = s - 1 + b;

                    if (C >= 0 && C < keys)
                        z->M[A][C - A + 3] += p * w[a] * w[b];
                }
            }
        }
    for (int k = 0; k < keys; k++) {
        z->M[k][3] += 1e-3;
        for (int d = 0; d < 3; d++)
            z->B[k][d] += 1e-3 * z->Y[t[k]][d];
    }
    for (int k = 0; k < keys; k++)
        for (int j = 1; j <= 3 && k + j < keys; j++) {
            double f = z->M[k + j][3 - j] / z->M[k][3];

            if (f == 0)
                continue;
            for (int c = 0; c <= 3; c++)
                if (3 - j + c < 7)
                    z->M[k + j][3 - j + c] -= f * z->M[k][3 + c];
            for (int d = 0; d < 3; d++)
                z->B[k + j][d] -= f * z->B[k][d];
        }
    for (int k = keys - 1; k >= 0; k--)
        for (int d = 0; d < 3; d++) {
            double x = z->B[k][d];

            for (int c = 1; c <= 3 && k + c < keys; c++)
                x -= z->M[k][3 + c] * v[k + c][d];
            v[k][d] = x / z->M[k][3];
        }
    for (int k = 0; k < keys; k++)
        for (int d = 0; d < 3; d++)
            v[k][d] = Q * floor(v[k][d] / Q + .5);
}

/* Tries key frames T: returns the largest error and its frame. */
static double attempt(Fit *z, int keys, int *T, int N, double (*V)[3], int Q, int *worst)
{
    double top = 0;

    solve(z, keys, T, N, V, Q);
    for (int s = 0; s < keys - 1; s++)
        for (int i = T[s]; i <= T[s + 1]; i++) {
            double k[4];

            weights(keys, T, s, i, k);
            for (int d = 0; d < 3; d++) {
                double x = k[1] * V[s][d] + k[2] * V[s + 1][d];

                if (s > 0)
                    x += k[0] * V[s - 1][d];
                if (s < keys - 2)
                    x += k[3] * V[s + 2][d];
                z->O[i][d] = floor(x + .5);
            }
        }
    for (int t = 0; t < N; t++) {
        double m[9], s;

        rotation(z->O[t], m);
        s = distance(m, z->R[t]);
        /* the angle grows with the distance: it is only needed when two of them are too close to tell */
        if (t && (s <= top || (s < top * (1 + 1e-12) && angle(s) <= angle(top))))
            continue;
        top = s;
        *worst = t;
    }
    return angle(top);
}

static void sort(int *t, int n)
{
    for (int i = 1; i < n; i++) {
        int x = t[i], j = i;

        for (; j > 0 && t[j - 1] > x; j--)
            t[j] = t[j - 1];
        t[j] = x;
    }
}

static void fit(Fit *z, const Anim *an, int b, double tolerance, int q, Curve *c)
{
    int N = an->frames, T[260], keys = 0, Q = 1 << (q + AC_FINE(b)), at = 0;
    double V[260][3], tol = tolerance / lever[b];
    char in[258] = {0};

    for (int t = 0; t < N; t++) {
        double a[3];

        for (int k = 0; k < 3; k++)
            a[k] = an->p[t][3 + 3 * b + k] >> 4;
        rotation(a, z->R[t]);
        if (t) {        /* continuity: whole turns, and the other three angles that give the same rotation */
            double other[3] = {a[0] + 2048, 2048 - a[1], a[2] + 2048}, e1 = 0, e2 = 0, *p = z->Y[t - 1];

            for (int k = 0; k < 3; k++) {
                a[k] = p[k] + wrap(a[k] - p[k]);
                other[k] = p[k] + wrap(other[k] - p[k]);
                e1 += fabs(a[k] - p[k]);
                e2 += fabs(other[k] - p[k]);
            }
            memcpy(z->Y[t], e2 < e1 ? other : a, 24);
        } else
            memcpy(z->Y[0], a, 24);
    }
    if (N == 1) {
        c->keys = 1;
        c->t[0] = 0;
        for (int d = 0; d < 3; d++)
            c->v[0][d] = (int)floor(z->Y[0][d] / Q + .5);
        return;
    }
    T[keys++] = 0;
    T[keys++] = N - 1;
    in[0] = in[N - 1] = 1;
    while (attempt(z, keys, T, N, V, Q, &at) > tol) {
        if (in[at]) {   /* the error is on a key frame: hold it between two neighbours */
            int before = at > 0 && !in[at - 1], after = at < N - 1 && !in[at + 1];

            if (!before && !after) {        /* the nearest frame still free */
                int r = 2;

                while (r < N && !(at - r >= 0 && !in[at - r]) && !(at + r < N && !in[at + r]))
                    r++;
                if (r >= N)
                    break;
                at = at - r >= 0 && !in[at - r] ? at - r : at + r;
            } else if (before) {
                if (after) {
                    in[at + 1] = 1;
                    T[keys++] = at + 1;
                }
                at--;
            } else
                at++;
        }
        in[at] = 1;
        T[keys++] = at;
        sort(T, keys);
        if (keys >= N) {
            attempt(z, keys, T, N, V, Q, &at);
            break;
        }
    }
    for (int pass = 0; pass < 2; pass++)    /* key frames that are not needed any more */
        for (int k = 1; k < keys - 1;) {
            int S[260];

            memcpy(S, T, sizeof S);
            memmove(T + k, T + k + 1, (keys - k - 1) * sizeof *T);
            if (attempt(z, keys - 1, T, N, V, Q, &at) <= tol)
                keys--;
            else {
                memcpy(T, S, sizeof S);
                k++;
            }
        }
    attempt(z, keys, T, N, V, Q, &at);
    if (keys == 2 && V[0][0] == V[1][0] && V[0][1] == V[1][1] && V[0][2] == V[1][2])
        keys = 1;
    c->keys = keys;
    for (int k = 0; k < keys; k++) {
        c->t[k] = T[k];
        for (int d = 0; d < 3; d++) {
            int v = (int)(V[k][d] / Q);

            if (v != (s16)v)
                fail("angle out of range");
            c->v[k][d] = v;
        }
    }
}

/* --- Symbols, in the order the decoder needs them. */
static int bit_length(u32 x)
{
    int n = 0;

    for (; x; x >>= 1)
        n++;
    return n;
}

static int context(int x)
{
    int n = bit_length(x);

    return n < 7 ? n : 7;
}

static void residual(Symbol **o, int table, int r)
{
    int a = absolute(r), k;
    Symbol *s = (*o)++;

    s->table = table;
    if (a <= 10) {
        s->symbol = r + 10;
        s->bits = 0;
        s->extra = 0;
        return;
    }
    k = bit_length(a);
    s->symbol = 17 + k;
    s->bits = k;
    s->extra = (a - (1 << (k - 1))) << 1 | (r < 0);
    if (s->symbol >= AC_SYMS)
        fail("step too large");
}

typedef struct {
    int gap, activity, delta[3];
} Previous;

static Symbol *key_frame(Symbol *o, const Curve *c, int k, Previous *p)
{
    int g = c->t[k] - c->t[k - 1], f = 0, total = 0;

    o->table = p->gap == 0 ? 0 : p->gap < 8 ? 1 : 2;
    o->symbol = (g < 40 ? g : 40) - 1;
    o->bits = g >= 40 ? 8 : 0;
    o->extra = g - 40;
    o++;
    if (p->gap) {
        f = 141 * g / p->gap;
        if (f > 160)
            f = 160;
    }
    for (int e = 0; e < 3; e++) {
        int d = c->v[k][e] - c->v[k - 1][e], r = d - ((p->delta[e] * f + 128) >> 8);

        residual(&o, AC_T_ANGLE + context(e ? p->activity + 2 * total : p->activity), r);
        total += absolute(r);
        p->delta[e] = d;
    }
    p->activity = total;
    p->gap = g;
    return o;
}

/* Symbols of one animation at one level; `*root` of them, the first ones, are the root's. */
static int symbols(const Anim *a, const Curve *curves, Symbol *out, int *root)
{
    Symbol *o = out;
    int d1[3] = {0}, d2[3] = {0}, activity[3] = {0}, now[AC_BONES] = {0}, sent[AC_BONES];
    Previous before[AC_BONES] = {0};

    for (int i = 1; i < a->frames; i++)
        for (int c = 0; c < 3; c++) {
            int shift = c ? 2 : 4, m = c ? 16384 : 4096, x = (a->p[i][c] >> shift) - (a->p[i - 1][c] >> shift);
            int d = ((x + m / 2) & (m - 1)) - m / 2, p = i > 2 ? (3 * d1[c] - d2[c]) >> 1 : i == 2 ? d1[c] : 0;
            int r = ((d - p + m / 2) & (m - 1)) - m / 2;

            residual(&o, AC_T_ROOT + context(activity[c]), r);
            activity[c] = absolute(r) + (activity[c] >> 1);
            d2[c] = d1[c];
            d1[c] = d;
        }
    *root = o - out;
    for (int b = 0; b < AC_BONES; b++) {
        before[b].activity = 9;
        sent[b] = 1;
        for (int k = 1; k <= 2 && k < curves[b].keys; k++) {
            o = key_frame(o, &curves[b], k, &before[b]);
            sent[b] = k + 1;
        }
    }
    for (int i = 1; i < a->frames; i++)
        for (int b = 0; b < AC_BONES; b++) {
            const Curve *c = &curves[b];

            if (c->keys > 1 && now[b] + 2 < c->keys && c->t[now[b] + 1] <= i) {
                now[b]++;
                if (sent[b] < c->keys)
                    o = key_frame(o, c, sent[b]++, &before[b]);
            }
        }
    return o - out;
}

/* --- Records. */
typedef struct {
    u32 *w;
    u32 pos;
} Stream;

static void put(Stream *f, u32 v, int n)
{
    for (int i = n - 1; i >= 0; i--, f->pos++)
        if (v >> i & 1)
            f->w[f->pos >> 5] |= 0x80000000u >> (f->pos & 31);
}

static u32 code[AC_TABLES][AC_SYMS];

/* Writes a record; returns its length in words. */
static int write_record(const Anim *a, const Curve *curves, int q, const Symbol *s, int count, int root, const u8 *lengths, u32 *record)
{
    int blocks = a->frames > 2 ? (a->frames + 13) / 16 : 0, n;
    Stream f = {record + 2, 0};
    const u16 *last = a->p[a->frames - 1];

    memset(record, 0, RECORD_MAX);
    for (int c = 0; c < 3; c++)
        put(&f, a->p[0][c], 16);
    for (int c = 0; c < 3; c++)
        if (a->p[0][c] & (c ? 3 : 15) && blocks) {
            for (int b = 0; b < blocks; b++)
                put(&f, a->drop[c] >> b & 1, 1);
            for (int b = 0; b < blocks; b++)
                if (a->drop[c] >> b & 1)
                    put(&f, a->drop_at[c][b], 4);
        }
    put(&f, (last[0] & 15) << 4 | (last[1] & 3) << 2 | (last[2] & 3), 8);
    for (int i = 0; i <= count; i++) {
        if (i == root) {
            record[1] = f.pos;
            for (int b = 0; b < AC_BONES; b++) {
                put(&f, curves[b].keys == 1, 1);
                for (int d = 0; d < 3; d++)
                    put(&f, curves[b].v[0][d], 12 - q - AC_FINE(b));
            }
        }
        if (i < count) {
            put(&f, code[s[i].table][s[i].symbol], lengths[s[i].table * AC_SYMS + s[i].symbol]);
            put(&f, s[i].extra, s[i].bits);
        }
    }
    n = 2 + (f.pos + 31) / 32;
    record[0] = a->frames | q << 8 | n << 16;
    return n;
}

/* Places of the joints for the 54 angles of a frame. */
static void joints(const u16 *p, double P[AC_BONES][3])
{
    double W[AC_BONES][9];

    for (int b = 0; b < AC_BONES; b++) {
        double a[3] = {p[b * 3] >> 4, p[b * 3 + 1] >> 4, p[b * 3 + 2] >> 4}, m[9];
        int f = parent[b];

        rotation(a, m);
        if (f < 0) {
            memcpy(W[b], m, 72);
            memset(P[b], 0, 24);
            continue;
        }
        for (int r = 0; r < 3; r++) {
            P[b][r] = P[f][r];
            for (int k = 0; k < 3; k++) {
                P[b][r] += W[f][3 * r + k] * offset[b][k];
                W[b][3 * r + k] = W[f][3 * r] * m[k] + W[f][3 * r + 1] * m[3 + k] + W[f][3 * r + 2] * m[6 + k];
            }
        }
    }
}

static const u8 *read_anims(const u8 *in, u32 *n, Anim **anims)
{
    *n = *(const u32 *)in;
    in += 4;
    *anims = block_new(*n * sizeof **anims);
    for (u32 i = 0; i < *n; i++) {
        u32 size = *(const u32 *)in;

        read_arcade(in + 4, &(*anims)[i]);
        in += 4 + ((size + 3) & ~3u);
    }
    return in;
}

Output *EXPORT(anim_fit)(const u8 *in, u32 length)
{
    u32 n, size = 0, *used;
    Anim *anims;
    Fit *z = block_new(sizeof *z);
    Symbol *s = block_new(sizeof *s * SYMBOLS_MAX);
    Curve *all;
    Output *o;
    u8 *w;

    (void)length;
    for (int b = 0; b < AC_BONES; b++) {
        lever[b] = LEVER_MIN;
        for (int d = 0; d < AC_BONES; d++) {
            double l = 0;
            int k = d;

            for (; k >= 0 && k != b; k = parent[k])
                l += sqrt(offset[k][0] * offset[k][0] + offset[k][1] * offset[k][1] + offset[k][2] * offset[k][2]);
            if (k == b && l > lever[b])
                lever[b] = l;
        }
    }
    read_anims(in, &n, &anims);
    all = block_new(n * LEVELS * AC_BONES * sizeof *all);
    used = block_new(AC_TABLES * AC_SYMS * 4);
    for (u32 i = 0; i < n; i++)
        for (int k = 0; k < LEVELS; k++) {
            Curve *c = &all[(i * LEVELS + k) * AC_BONES];
            int count, root;

            for (int b = 0; b < AC_BONES; b++) {
                fit(z, &anims[i], b, level[k].tolerance, level[k].q, &c[b]);
                size += 2 + 7 * c[b].keys;
            }
            count = symbols(&anims[i], c, s, &root);
            for (int j = 0; j < count; j++)
                used[s[j].table * AC_SYMS + s[j].symbol]++;
        }
    o = output_new(AC_TABLES * AC_SYMS * 4 + size);
    memcpy(o->bytes, used, AC_TABLES * AC_SYMS * 4);
    w = o->bytes + AC_TABLES * AC_SYMS * 4;
    for (u32 i = 0; i < n * LEVELS * AC_BONES; i++) {
        *w++ = all[i].keys & 255;
        *w++ = all[i].keys >> 8;
        memcpy(w, all[i].t, all[i].keys);
        w += all[i].keys;
        memcpy(w, all[i].v, 6 * all[i].keys);
        w += 6 * all[i].keys;
    }
    return o;
}

Output *EXPORT(anim_write)(const u8 *in, u32 length, u32 which)
{
    const u8 *lengths = in, *r;
    u32 n, size = 0;
    Anim *anims;
    Curve *c = block_new(AC_BONES * sizeof *c);
    Symbol *s = block_new(sizeof *s * SYMBOLS_MAX);
    struct ac_bones *bones = block_new(sizeof *bones);
    u32 *record = block_new(RECORD_MAX);
    Output *o;

    (void)length;
    for (int t = 0; t < AC_TABLES; t++) {
        u32 next = 0;

        for (int l = 1; l <= AC_MAXLEN; l++) {
            next <<= 1;
            for (int y = 0; y < AC_SYMS; y++)
                if (lengths[t * AC_SYMS + y] == l)
                    code[t][y] = next++;
        }
    }
    ac_tables_init(lengths);
    r = read_anims(in + AC_TABLES * AC_SYMS + 1, &n, &anims);
    o = output_new(n * (12 + RECORD_MAX));
    for (u32 i = 0; i < n; i++) {
        const Anim *a = &anims[i];
        u32 *head = (u32 *)(o->bytes + size), words = 0;
        double total = 0, largest = 0;
        struct ac_root root_state;

        for (u32 k = 0; k < LEVELS; k++) {
            for (int b = 0; b < AC_BONES; b++) {
                c[b].keys = r[0] | r[1] << 8;
                memcpy(c[b].t, r + 2, c[b].keys);
                memcpy(c[b].v, r + 2 + c[b].keys, 6 * c[b].keys);
                r += 2 + 7 * c[b].keys;
            }
            if (k == which) {
                int root, count = symbols(a, c, s, &root);

                words = write_record(a, c, level[k].q, s, count, root, lengths, record);
            }
        }
        root_state.cur = bones->cur = -1;
        for (int t = 0; t < a->frames; t++) {
            u16 p[57];
            double P[2][AC_BONES][3], m = 0;

            ac_root_get(&root_state, record, t, p);
            ac_bones_get(bones, record, t, p + 3);
            if (memcmp(p, a->p[t], 6))
                fail("the root must be exact");
            joints(p + 3, P[0]);
            joints(a->p[t] + 3, P[1]);
            for (int b = 0; b < AC_BONES; b++) {
                double d = 0;

                for (int e = 0; e < 3; e++)
                    d += (P[0][b][e] - P[1][b][e]) * (P[0][b][e] - P[1][b][e]);
                d = sqrt(d);
                if (d > m)
                    m = d;
            }
            total += m;
            if (m > largest)
                largest = m;
        }
        head[0] = words * 4;
        head[1] = (u32)(total / a->frames * 16);
        head[2] = (u32)(largest * 16);
        memcpy(head + 3, record, words * 4);
        size += 12 + words * 4;
    }
    o->length = size;
    return o;
}

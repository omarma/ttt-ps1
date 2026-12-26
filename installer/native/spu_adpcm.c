/* Sound effects: 8 bytes for 28 samples, played by the PS1 sound chip once src/port/sounds.c has unfolded them.
 *
 * spu_encode  in:  for each sound: u32 number of samples, s32 start of the loop (multiple of 28) or -1, the s16 samples
 *             out: for each sound, in the same order, its blocks
 *
 * A block keeps the filter and the shift of the chip; each 2-bit code picks one of the four values of a table (BOOK, four
 * tables). Byte 0: (shift x 5 + filter) x 4 + table; bytes 1 to 7: the codes, the first one in the low bits. The first
 * block, and the one a loop comes back to, only use filter 0: the chip does not clear its memory.
 *
 * Beam search: several sequences of codes are followed at once, the best one is kept. */
#include "base.h"

#define N 28
#define BETWEEN 6                   /* sequences kept from one block to the next */
#define INSIDE 4                    /* sequences kept inside a block */
#define SHIFTS 12
#define FILTERS 5
#define TABLES 4

typedef struct {
    int a, b;                       /* the last two decoded samples */
    double error;
    u8 head, codes[N];
} Sequence;

static const int K1[FILTERS] = {0, 60, 115, 98, 122}, K2[FILTERS] = {0, 0, -52, -55, -60};
static const int BOOK[TABLES][4] = {{-7, -2, 2, 7}, {-6, -1, 1, 6}, {-5, -2, 2, 5}, {-6, 0, 1, 6}};

static int clamp(int x) { return x < -32768 ? -32768 : x > 32767 ? 32767 : x; }
static int distance(int x, int y) { return x < y ? y - x : x - y; }

/* The best sequence of a block after `s`: at each sample, the two closest values of the table are tried. */
static Sequence block(const Sequence *s, const s16 *x, int filter, int shift, int table)
{
    typedef struct {
        int a, b, from, code;
        double error;
    } Step;
    Step now[INSIDE], next[2 * INSIDE], kept[N][INSIDE];
    int count = 1, best = 0;
    Sequence r;

    now[0].a = s->a;
    now[0].b = s->b;
    now[0].error = s->error;
    for (int i = 0; i < N; i++) {
        int m = 0;

        for (int j = 0; j < count; j++) {
            int p = (now[j].a * K1[filter] + now[j].b * K2[filter] + 32) >> 6, v[4], first = 0, second = -1;

            for (int d = 0; d < 4; d++) {
                v[d] = clamp(((BOOK[table][d] * 4096) >> shift) + p);
                if (d && distance(v[d], x[i]) < distance(v[first], x[i])) {
                    second = first;
                    first = d;
                } else if (d && (second < 0 || distance(v[d], x[i]) < distance(v[second], x[i])))
                    second = d;
            }
            for (int d = 0; d < 2; d++, first = second)
                next[m++] = (Step){v[first], now[j].a, j, first,
                                   now[j].error + (double)(v[first] - x[i]) * (v[first] - x[i])};
        }
        for (count = 0; count < INSIDE && m; count++) {
            int w = 0;

            for (int j = 1; j < m; j++)
                if (next[j].error < next[w].error)
                    w = j;
            now[count] = kept[i][count] = next[w];
            next[w] = next[--m];
        }
    }
    for (int j = 1; j < count; j++)
        if (now[j].error < now[best].error)
            best = j;
    r.a = now[best].a;
    r.b = now[best].b;
    r.error = now[best].error;
    r.head = (shift * 5 + filter) * 4 + table;
    for (int i = N - 1; i >= 0; i--) {
        r.codes[i] = kept[i][best].code;
        best = kept[i][best].from;
    }
    return r;
}

static Sequence tried[BETWEEN * FILTERS * SHIFTS * TABLES];
static u16 order[BETWEEN * FILTERS * SHIFTS * TABLES];

static int more(int i, int j) { return tried[order[i]].error > tried[order[j]].error; }

static void swap(int i, int j)
{
    u16 k = order[i];

    order[i] = order[j];
    order[j] = k;
}

/* Sorts `order` by error. Equal errors are common and their order decides what is kept, so this quicksort (median of
 * three, selection sort up to 8 items) is part of the format: another sort would give other files, as good as these. */
static void sort(int low, int high)
{
    while (high - low >= 8) {
        int middle = low + (high - low + 1) / 2, up = low, down = high;

        if (more(low, middle))
            swap(low, middle);
        if (more(low, high))
            swap(low, high);
        if (more(middle, high))
            swap(middle, high);
        for (;;) {
            if (up < middle)
                do
                    up++;
                while (up < middle && !more(up, middle));
            if (up >= middle)
                do
                    up++;
                while (up <= high && !more(up, middle));
            do
                down--;
            while (down > middle && more(down, middle));
            if (down < up)
                break;
            swap(up, down);
            if (middle == down)
                middle = up;
        }
        down++;
        if (middle < down)
            do
                down--;
            while (down > middle && !more(down, middle) && !more(middle, down));
        if (middle >= down)
            do
                down--;
            while (down > low && !more(down, middle) && !more(middle, down));
        if (low < down)
            sort(low, down);
        low = up;
    }
    for (; high > low; high--) {
        int largest = low;

        for (int i = low + 1; i <= high; i++)
            if (more(i, largest))
                largest = i;
        swap(largest, high);
    }
}

static u8 *encode(const s16 *x, u32 blocks, int loop, u8 *out)
{
    Sequence now[BETWEEN] = {0};
    int count = 1;

    for (u32 p = 0; p < blocks; p++) {
        const Sequence *best;
        int m = 0;

        for (int j = 0; j < count; j++)
            for (int filter = 0; filter < (p && (int)(p * N) != loop ? FILTERS : 1); filter++)
                for (int shift = 0; shift < SHIFTS; shift++)
                    for (int table = 0; table < TABLES; table++, m++) {
                        tried[m] = block(&now[j], x + p * N, filter, shift, table);
                        order[m] = m;
                    }
        sort(0, m - 1);
        best = &tried[order[0]];
        *out++ = best->head;
        for (const u8 *c = best->codes; c < best->codes + N; c += 4)
            *out++ = c[0] | c[1] << 2 | c[2] << 4 | c[3] << 6;
        /* the block is written: only the sequences that end with it go on */
        count = 0;
        for (int j = 0; j < m && count < BETWEEN; j++) {
            const Sequence *s = &tried[order[j]];
            int z = 0;

            if (s->head != best->head || memcmp(s->codes, best->codes, N))
                continue;
            while (z < count && (now[z].a != s->a || now[z].b != s->b))
                z++;
            if (z == count)
                now[count++] = *s;
        }
    }
    return out;
}

Output *EXPORT(spu_encode)(const u8 *in, u32 length)
{
    const u8 *end = in + length, *p;
    u32 size = 0;
    Output *o;
    u8 *out;

    for (p = in; p < end; p += 8 + 2 * ((*(const u32 *)p + 1) & ~1u))
        size += (*(const u32 *)p + N - 1) / N * 8;
    o = output_new(size);
    out = o->bytes;
    for (p = in; p < end;) {
        u32 n = *(const u32 *)p, blocks = (n + N - 1) / N;
        s16 *x = block_new(blocks * N * 2 + 2);

        memcpy(x, p + 8, 2 * n);
        out = encode(x, blocks, *(const s32 *)(p + 4), out);
        block_free(x);
        p += 8 + 2 * ((n + 1) & ~1u);       /* the samples are padded to 4 bytes */
    }
    return o;
}

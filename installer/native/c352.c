/* The sound chip of the arcade board (Namco C352), replayed from the values its driver writes.
 *
 * c352_render  in:  u32 number of initial values, u32 number of writes, u32 samples wanted;
 *                   initial values { u32 register, u32 value }; writes { u32 sample, u32 register, u32 value, u32 mask };
 *                   then the 16 MB of the chip's samples
 *              out: front left and right, s16, 88,200 Hz
 *
 * Follows c352.cpp of MAME by R. Belmont and superctr (BSD-3-Clause, licenses/MAME-BSD-3-Clause.txt). */
#include "base.h"

enum {
    BUSY = 0x8000, KEYON = 0x4000, KEYOFF = 0x2000, LOOPED = 0x800, INVERT_LEFT = 0x100, INVERT_RIGHT = 0x80,
    BACKWARDS = 0x40, LINK = 0x20, NOISE = 0x10, MULAW = 8, NO_FILTER = 4, LOOP = 2, REVERSE = 1,
    KEY_REGISTER = 0x202, VOICES = 32
};
enum { VOLUME, REAR, FREQUENCY, FLAGS, BANK, START, END, LOOP_START };

typedef struct {
    u32 r[8], pos, counter, volume[2];
    s32 sample, last;
} Voice;

static Voice voices[VOICES];
static s16 mulaw[256];

static void step(Voice *v, const u8 *wave, u32 *noise)
{
    u32 f = v->r[FLAGS], p = v->pos & 0xFFFF;

    v->last = v->sample;
    if (f & NOISE) {
        *noise = (*noise >> 1) ^ (-(*noise & 1) & 0xFFF6);
        v->sample = (s16)*noise;
        return;
    }
    v->sample = f & MULAW ? mulaw[wave[v->pos & 0xFFFFFF]] : (s16)(wave[v->pos & 0xFFFFFF] << 8);
    if (f & LOOP && f & REVERSE) {
        if (f & BACKWARDS && p == v->r[LOOP_START])
            f &= ~BACKWARDS;
        else if (!(f & BACKWARDS) && p == v->r[END])
            f |= BACKWARDS;
        v->pos += f & BACKWARDS ? -1 : 1;
    } else if (p == v->r[END]) {
        if (f & LINK && f & LOOP) {
            v->pos = v->r[START] << 16 | v->r[LOOP_START];
            f |= LOOPED;
        } else if (f & LOOP) {
            v->pos = (v->pos & 0xFF0000) | v->r[LOOP_START];
            f |= LOOPED;
        } else {
            f = (f | KEYOFF) & ~BUSY;
            v->sample = 0;
        }
    } else
        v->pos += f & REVERSE ? -1 : 1;
    v->r[FLAGS] = f;
}

static void keys(void)
{
    for (int i = 0; i < VOICES; i++) {
        Voice *v = &voices[i];
        u32 f = v->r[FLAGS];

        if (f & KEYON) {
            v->pos = v->r[BANK] << 16 | v->r[START];
            v->sample = v->last = 0;
            v->counter = 0xFFFF;
            f = (f | BUSY) & ~(KEYON | LOOPED);
            v->volume[0] = v->volume[1] = 0;
        }
        if (f & KEYOFF) {
            f &= ~(BUSY | KEYOFF);
            v->counter = 0xFFFF;
        }
        v->r[FLAGS] = f;
    }
}

Output *EXPORT(c352_render)(const u32 *in, u32 length)
{
    u32 inits = in[0], writes = in[1], samples = in[2], noise = 0x1234, k = 0;
    const u32 *init = in + 3, *w = init + 2 * inits;
    const u8 *wave = (const u8 *)(w + 4 * writes);
    Output *o = output_new(samples * 4);
    s16 *out = (s16 *)o->bytes;

    if (length != (u32)(wave - (const u8 *)in) + 0x1000000)
        fail("wrong size of the sample memory");
    for (int i = 0, j = 0; i < 128; i++) {
        mulaw[i] = j << 5;
        mulaw[i + 128] = ~(j << 5) & 0xFFE0;
        j += i < 16 ? 1 : i < 24 ? 2 : i < 48 ? 4 : i < 100 ? 8 : 16;
    }
    for (u32 i = 0; i < inits; i++)
        voices[init[2 * i] / 8].r[init[2 * i] % 8] = init[2 * i + 1] & ~BUSY;
    for (u32 n = 0; n < samples; n++) {
        s32 sum[2] = {0, 0};

        for (; k < writes && w[4 * k] <= n; k++) {
            u32 r = w[4 * k + 1], value = w[4 * k + 2], mask = w[4 * k + 3];

            if (r < 8 * VOICES)
                voices[r / 8].r[r % 8] = (voices[r / 8].r[r % 8] & ~mask) | (value & mask);
            else if (r == KEY_REGISTER && mask == 0xFFFF)
                keys();
        }
        for (int i = 0; i < VOICES; i++) {
            Voice *v = &voices[i];
            u32 next;
            s32 s;

            if (!(v->r[FLAGS] & BUSY))
                continue;
            next = v->counter + v->r[FREQUENCY];
            if (next & 0x10000)
                step(v, wave, &noise);
            if ((next ^ v->counter) & 0x18000)      /* the volume moves by one step at a time */
                for (int c = 0; c < 2; c++) {
                    u32 target = c ? v->r[VOLUME] & 0xFF : v->r[VOLUME] >> 8;

                    if (v->volume[c] != target)
                        v->volume[c] += v->volume[c] < target ? 1 : -1;
                }
            v->counter = next & 0xFFFF;
            s = v->sample;
            if (!(v->r[FLAGS] & NO_FILTER))
                s = v->last + (s32)(((s64)v->counter * (s - v->last)) >> 16);
            sum[0] += ((v->r[FLAGS] & INVERT_LEFT ? -s : s) * (s32)v->volume[0]) >> 8;
            sum[1] += ((v->r[FLAGS] & INVERT_RIGHT ? -s : s) * (s32)v->volume[1]) >> 8;
        }
        out[2 * n] = sum[0] >> 3;
        out[2 * n + 1] = sum[1] >> 3;
    }
    return o;
}

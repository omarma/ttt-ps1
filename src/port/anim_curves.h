/* Animation format "ACP3": curves, read by the game (anims_curves.c) with integers only, one frame after the other.
 * Written by installer/convert/anims_build.py and installer/native/anim_coder.c, which checks each record with this
 * decoder.
 *
 * A record stores, for `frames` images, the root channels losslessly (rotation, height, advance: 16 bits each) and
 * each of the 18 bones as a cubic Hermite curve through adaptive knots. Both parts are Huffman coded and stored in
 * the order in which forward playback needs them, so one frame costs a few symbols.
 *
 * Record: word 0 = frames | q << 8 | size in words << 16; word 1 = bit position of the knots; then the bit stream
 * (most significant bit first inside little-endian words, positions counted from word 2). */
#ifndef ANIM_CURVES_H
#define ANIM_CURVES_H

#define AC_BONES        18
#define AC_TABLES       19      /* 3 gap, 8 angle, 8 root */
#define AC_SYMS         41
#define AC_MAXLEN       15
#define AC_ESC          0x40
#define AC_FAST         6       /* codes of that many bits or less come from a table */
#define AC_T_ANGLE      3
#define AC_T_ROOT       11

#define AC_FRAMES(rec)  ((rec)[0] & 0xFF)
#define AC_Q(rec)       (((rec)[0] >> 8) & 0xF)
#define AC_WORDS(rec)   ((rec)[0] >> 16)

/* Angle step of a bone: 2^(q + AC_FINE), 4096 per turn. The less it moves the joints after it, the coarser: trunk,
 * upper arms and thighs 0, forearms and shins 1, hands 2, tips (head, fingers, feet) 3. */
#define AC_FINE(i)      (0x34393930u >> (2u * (u32)((i) > 15 ? (i) - 3 : (i))) & 3u)   /* bones 16, 17 as 13, 14 */

struct ac_table {
    s16 fast[1 << AC_FAST];     /* by the first bits: (symbol - 10) << 8 | length, 0 = longer code; + AC_ESC: symbol over 20 */
    u32 last[AC_MAXLEN];        /* greatest left-justified 32-bit window of the codes of length i + 1 or less */
    s16 off[AC_MAXLEN];         /* symbol rank minus code value */
    u8 min;                     /* shortest length */
    u8 sym[AC_SYMS];
};

struct ac_root {
    u32 pos;
    s16 cur;                    /* frame held in val, -1: closed */
    u16 val[3];                 /* without the low bits */
    s16 d1[3], d2[3], act[3];
    u8 low[3];                  /* low bits of the first frame */
    u16 drop[3];                /* per 16-frame block: the low bits vanish inside it */
    u32 drop_pos[3];            /* bit position of the 4-bit frames of those blocks */
    u32 last_low;
};

struct ac_key {
    s16 v[3];
    u8 t, unused;
};

struct ac_bone {
    struct ac_key key[4];       /* a ring: knots before, start, end, after are at o, o + 1... */
    s16 pd[3];                  /* previous knot delta */
    s16 pa;                     /* previous residual activity */
    u8 pg;                      /* previous gap */
    u8 o;
    u8 fixed, has0, has3;
    u8 todo;                    /* tangents not computed yet: a segment without an inner frame never needs them */
    s32 m0[3], m1[3];           /* tangents times segment length, 4 fractional bits */
    u32 inv;                    /* 2^31 / segment length, rounded up */
};
#define AC_KEY(b, k)    (&(b)->key[((b)->o + (k)) & 3])

struct ac_bones {
    u32 pos;
    s16 cur;                    /* frame up to which the segments are advanced, -1: closed */
    s16 soon;                   /* first frame with a knot */
    s16 due[AC_BONES];          /* the same, by bone */
    struct ac_bone b[AC_BONES];
};
#define AC_NEVER        0x7FFF

static struct ac_table ac_tab[AC_TABLES];
static u8 ac_len_tab[64];       /* bit length of 0..63, filled by ac_tables_init */
static u16 ac_angle_at[65];     /* by activity, 64 at most: place in ac_tab of the table of an angle */

static void ac_tables_init(const u8 *len /* [AC_TABLES][AC_SYMS] */)
{
    s32 t, l, s;

    for (t = 0; t < AC_TABLES; t++, len += AC_SYMS) {
        struct ac_table *a = &ac_tab[t];
        u32 code = 0, rank = 0;

        a->min = 0;
        for (l = 1; l <= AC_MAXLEN; l++) {
            code <<= 1;
            a->off[l - 1] = (s16)(rank - code);
            for (s = 0; s < AC_SYMS; s++)
                if (len[s] == l) {
                    a->sym[rank++] = (u8)s;
                    code++;
                    if (a->min == 0)
                        a->min = (u8)l;
                }
            a->last[l - 1] = (code << (32 - l)) - 1u;   /* a complete code ends on 0xFFFFFFFF */
        }
    }
    for (t = 0; t < AC_TABLES; t++)
        for (s = 0; s < 1 << AC_FAST; s++) {
            struct ac_table *a = &ac_tab[t];
            u32 w = (u32)s << (32 - AC_FAST), n = a->min;

            while (n <= AC_FAST && w > a->last[n - 1])
                n++;
            if (n > AC_FAST)
                a->fast[s] = 0;
            else {
                l = a->sym[(s32)(w >> (32 - n)) + a->off[n - 1]];
                a->fast[s] = (s16)((l - 10) * 256 + (s32)n + (l > 20 ? AC_ESC : 0));
            }
        }
    for (t = 1; t < 64; t++)
        ac_len_tab[t] = (u8)(ac_len_tab[t >> 1] + 1);
    for (t = 0; t < 65; t++)
        ac_angle_at[t] = (u16)((AC_T_ANGLE + (t == 64 ? 7 : ac_len_tab[t])) * sizeof(struct ac_table));
}

static inline u32 ac_peek(const u32 *s, u32 pos)
{
    u32 sh = pos & 31u, w = s[pos >> 5];

    return sh ? w << sh | s[(pos >> 5) + 1] >> (32u - sh) : w;
}

static inline u32 ac_bits(const u32 *s, u32 *pos, u32 n)
{
    u32 w = ac_peek(s, *pos);

    *pos += n;
    return w >> (32u - n);
}

static inline s32 ac_len(u32 x)     /* bit length, at most 7 */
{
    return x >= 64 ? 7 : ac_len_tab[x];
}

static inline u32 ac_symbol(const struct ac_table *a, u32 w, u32 *len)
{
    u32 l = a->min;

    while (w > a->last[l - 1])
        l++;
    *len = l;
    return a->sym[(s32)(w >> (32u - l)) + a->off[l - 1]];
}

static inline s32 ac_residual(const u32 *s, u32 *pos, s32 table)
{
    u32 w = ac_peek(s, *pos), l, k, e;
    u32 y = ac_symbol(&ac_tab[table], w, &l);
    s32 r;

    if (y <= 20) {
        *pos += l;
        return (s32)y - 10;
    }
    k = y - 17;
    w <<= l;
    *pos += l + k;
    e = w >> (32u - k);
    r = (s32)(1u << (k - 1) | e >> 1);
    return e & 1 ? -r : r;
}

/* --- Root */

static void ac_root_open(struct ac_root *r, const u32 *rec)
{
    const u32 *s = rec + 2;
    u32 pos = 0, n = AC_FRAMES(rec), blocks = n > 2 ? (n - 2 + 15) >> 4 : 0;
    s32 c;

    for (c = 0; c < 3; c++) {
        u32 v = ac_bits(s, &pos, 16), m = c ? 3 : 15;
        r->low[c] = (u8)(v & m);
        r->val[c] = (u16)(v & ~m);
        r->d1[c] = r->d2[c] = r->act[c] = 0;
        r->drop[c] = 0;
    }
    for (c = 0; c < 3; c++)
        if (r->low[c] && blocks) {
            u32 i, m = ac_bits(s, &pos, blocks);
            for (i = 0; i < blocks; i++)
                if (m >> (blocks - 1 - i) & 1)
                    r->drop[c] |= (u16)(1u << i);
            r->drop_pos[c] = pos;
            for (i = 0; i < blocks; i++)
                if (r->drop[c] >> i & 1)
                    pos += 4;
        }
    r->last_low = ac_bits(s, &pos, 8);
    r->pos = pos;
    r->cur = 0;
}

static u32 ac_root_low(const struct ac_root *r, const u32 *rec, s32 c, s32 t)
{
    s32 blk, i;
    u32 pos;

    if (t == 0)
        return r->low[c];
    if (t == (s32)AC_FRAMES(rec) - 1)
        return c == 0 ? r->last_low >> 4 : c == 1 ? r->last_low >> 2 & 3 : r->last_low & 3;
    blk = (t - 1) >> 4;
    if (!(r->drop[c] >> blk & 1))
        return r->low[c];
    pos = r->drop_pos[c];
    for (i = 0; i < blk; i++)
        if (r->drop[c] >> i & 1)
            pos += 4;
    return (s32)ac_bits(rec + 2, &pos, 4) <= ((t - 1) & 15) ? 0 : r->low[c];
}

static void ac_root_advance(struct ac_root *r, const u32 *rec, s32 t)
{
    const u32 *s = rec + 2;
    s32 c;

    while (r->cur < t) {
        s32 i = ++r->cur;
        for (c = 0; c < 3; c++) {
            s32 sh = c ? 2 : 4;
            s32 p = i > 2 ? (3 * r->d1[c] - r->d2[c]) >> 1 : i == 2 ? r->d1[c] : 0;
            s32 e = ac_residual(s, &r->pos, AC_T_ROOT + ac_len((u32)r->act[c]));
            s32 d = (s32)((u32)(p + e) << (16 + sh)) >> (16 + sh);      /* 12 or 14 bits, signed */
            r->act[c] = (s16)((e < 0 ? -e : e) + (r->act[c] >> 1));
            r->d2[c] = r->d1[c];
            r->d1[c] = (s16)d;
            r->val[c] = (u16)(r->val[c] + (d << sh));
        }
    }
}

/* Frame t (0 .. frames - 1) of the root, exactly as in the arcade. */
static void ac_root_get(struct ac_root *r, const u32 *rec, s32 t, u16 *out)
{
    s32 c;

    if (r->cur < 0 || t < r->cur)
        ac_root_open(r, rec);
    ac_root_advance(r, rec, t);
    for (c = 0; c < 3; c++)
        out[c] = (u16)(r->val[c] | ac_root_low(r, rec, c, t));
}

/* --- Bones */

/* A code that the short table does not hold whole: its value in the form of that table. */
static __attribute__((noinline)) s32 ac_code_long(const struct ac_table *a, u32 w)
{
    u32 l;
    s32 y = (s32)ac_symbol(a, w, &l);

    return (y - 10) * 256 + (s32)l + (y > 20 ? AC_ESC : 0);
}

/* Reads the knot k of bone b at bit pos of the stream; returns the position after it. One reading of the stream serves
 * several codes, which have AC_MAXLEN bits at most: w holds the bits from pos on, good until `full`. */
static u32 ac_knot(const u32 *s, u32 pos, struct ac_bone *b, s32 k)
{
    const struct ac_key *p = AC_KEY(b, k - 1);
    struct ac_key *n = AC_KEY(b, k);
    u32 w = ac_peek(s, pos), pg = b->pg, full = pos + 32 - AC_MAXLEN, l;
    s32 g, c, e, x, f = 0, tot = 0, act = b->pa;
    const struct ac_table *a = &ac_tab[pg == 0 ? 0 : pg < 8 ? 1 : 2];

    e = a->fast[w >> (32 - AC_FAST)];
    if (e == 0)
        e = ac_code_long(a, w);
    l = (u32)e & 31u;
    g = (e >> 8) + 11;
    pos += l;
    w <<= l;
    if (g >= 40) {
        g = 40 + (s32)ac_bits(s, &pos, 8);
        w = ac_peek(s, pos);
        full = pos + 32 - AC_MAXLEN;
    }
    if (pg) {
        f = 141;
        if (g != (s32)pg) {
            f = 141 * g / (s32)pg;
            if (f > 160)
                f = 160;
        }
    }
    for (c = 0; c < 3; c++) {
        if (pos > full) {
            w = ac_peek(s, pos);
            full = pos + 32 - AC_MAXLEN;
        }
        a = (const struct ac_table *)((const u8 *)ac_tab + ac_angle_at[act > 64 ? 64 : act]);
        e = a->fast[w >> (32 - AC_FAST)];
        if (e == 0)
            e = ac_code_long(a, w);
        l = (u32)e & 31u;
        pos += l;
        w <<= l;
        x = e >> 8;
        if (e & AC_ESC) {
            l = (u32)x - 7;
            e = (s32)ac_bits(s, &pos, l);
            x = (s32)(1u << (l - 1) | (u32)e >> 1);
            if (e & 1)
                x = -x;
            w = ac_peek(s, pos);
            full = pos + 32 - AC_MAXLEN;
        }
        tot += x < 0 ? -x : x;
        act = b->pa + 2 * tot;
        x += (b->pd[c] * f + 128) >> 8;
        b->pd[c] = (s16)x;
        n->v[c] = (s16)(p->v[c] + x);
    }
    b->pa = (s16)tot;
    b->pg = (u8)g;
    n->t = (u8)(p->t + g);
    return pos;
}

static void ac_tangents(struct ac_bone *b)
{
    const struct ac_key *k0 = AC_KEY(b, 0), *k1 = AC_KEY(b, 1), *k2 = AC_KEY(b, 2), *k3 = AC_KEY(b, 3);
    s32 h = k2->t - k1->t, g0 = k1->t - k0->t, g1 = k3->t - k2->t, c;

    b->inv = 0x7FFFFFFFu / (u32)h + 1u;
    for (c = 0; c < 3; c++) {
        s32 d = (k2->v[c] - k1->v[c]) * 16;
        b->m0[c] = b->m1[c] = d;
        if (b->has0) {
            s32 e = (k1->v[c] - k0->v[c]) * 16;
            b->m0[c] = (e * h / g0 * h + d * g0) / (h + g0);
        }
        if (b->has3) {
            s32 e = (k3->v[c] - k2->v[c]) * 16;
            b->m1[c] = (d * g1 + e * h / g1 * h) / (h + g1);
        }
    }
}

static void ac_bones_open(struct ac_bones *d, const u32 *rec)
{
    const u32 *s = rec + 2;
    u32 pos = rec[1], n = AC_FRAMES(rec), q = AC_Q(rec);
    s32 i, c;

    for (i = 0; i < AC_BONES; i++) {
        struct ac_bone *b = &d->b[i];
        b->fixed = (u8)ac_bits(s, &pos, 1);
        for (c = 0; c < 3; c++) {
            b->key[1].v[c] = (s16)ac_bits(s, &pos, 12 - q - AC_FINE(i));
            b->pd[c] = 0;
        }
        b->o = 0;
        b->pa = 9;
        b->pg = 0;
        b->key[1].t = 0;
        b->has0 = b->has3 = 0;
    }
    d->soon = AC_NEVER;
    for (i = 0; i < AC_BONES; i++) {
        struct ac_bone *b = &d->b[i];
        d->due[i] = AC_NEVER;
        if (b->fixed)
            continue;
        pos = ac_knot(s, pos, b, 2);
        if (b->key[2].t < n - 1) {
            pos = ac_knot(s, pos, b, 3);
            b->has3 = 1;
            d->due[i] = b->key[2].t;
            if (d->due[i] < d->soon)
                d->soon = d->due[i];
        }
        b->todo = 1;
    }
    d->pos = pos;
    d->cur = 0;
}

static void ac_bones_advance(struct ac_bones *d, const u32 *rec, s32 t)
{
    const u32 *s = rec + 2;
    u32 pos = d->pos;
    s32 last = (s32)AC_FRAMES(rec) - 1, i, f, soon, due;

    /* Knots are stored frame by frame, then bone by bone: the same order must be followed when frames are skipped. */
    for (f = d->soon; f <= t; f = soon) {
        soon = AC_NEVER;
        for (i = 0; i < AC_BONES; i++) {
            due = d->due[i];
            if (due == f) {
                struct ac_bone *b = &d->b[i];
                b->o = (u8)((b->o + 1) & 3);
                b->has0 = 1;
                b->has3 = 0;
                b->todo = 1;
                due = AC_KEY(b, 2)->t;
                if (due < last) {
                    pos = ac_knot(s, pos, b, 3);
                    b->has3 = 1;
                } else
                    due = AC_NEVER;
                d->due[i] = (s16)due;
            }
            if (due < soon)
                soon = due;
        }
        d->soon = (s16)soon;
    }
    d->pos = pos;
    d->cur = (s16)t;
}

/* Frame t of the 18 bones: 54 angles, 4096 units per turn, shifted left by 4 as in the original format. */
static void ac_bones_get(struct ac_bones *d, const u32 *rec, s32 t, u16 *out)
{
    s32 i;

    if (d->cur < 0 || t < d->cur)
        ac_bones_open(d, rec);
    if (d->cur < t)
        ac_bones_advance(d, rec, t);
    for (i = 0; i < AC_BONES; i++, out += 3) {
        struct ac_bone *b = &d->b[i];
        const struct ac_key *k1 = AC_KEY(b, 1), *k2 = AC_KEY(b, 2);
        s32 u, u2, u3, h1, h2, h3, c;
        u32 q = AC_Q(rec) + AC_FINE(i);

        if (b->fixed || t == k1->t) {
            for (c = 0; c < 3; c++)
                out[c] = (u16)((u32)k1->v[c] << (q + 4));
            continue;
        }
        if (b->todo) {
            ac_tangents(b);
            b->todo = 0;
        }
        u = (s32)((unsigned long long)((u32)(t - k1->t) << 13) * b->inv >> 32);      /* the exact quotient: t is under 2^8 */
        u2 = u * u >> 12;
        u3 = u2 * u >> 12;
        h2 = 3 * u2 - 2 * u3;
        h1 = u3 - 2 * u2 + u;
        h3 = u3 - u2;
        for (c = 0; c < 3; c++) {
            s32 y = (k1->v[c] << 16) + h2 * ((k2->v[c] - k1->v[c]) * 16) + h1 * b->m0[c] + h3 * b->m1[c];
            out[c] = (u16)(((y + (1 << (15 - q))) >> (16 - q)) << 4);
        }
    }
}

#endif

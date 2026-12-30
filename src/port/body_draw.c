/* The bodies of the fighters, the most expensive work of a fight: the loop over the parts, their matrices and their drawing,
 * one after the other in memory. Compiled with -Os, they are little larger than the instruction cache (4 KB): from one part
 * to the next, nearly nothing has to be read again. The lighting comes last, half of the frames do without it. This is why
 * the lists that differ only by their addresses share one loop.
 *
 * Replaces fighter_part_draw and the hand-written char_render of the game, with the same data, the same outputs and fewer
 * cycles. See the comment of char_render in characters/8010D6D8.c for the format of the streams and of the tables. What
 * changes:
 * - the copy lists decode a whole index word at a time (a word holds 4 indices, never zero inside a list);
 * - vertices: only two words of the next packet are read by the CPU while the GTE projects, the other four go
 *   straight to the GTE;
 * - polygons: the packets are written through KUSEG, where the address of a packet is already the 24-bit link of the
 *   ordering table (same RAM, same cache); the entries of the table hold 24-bit links, they need no mask;
 * - no filler: the nops of the original are gone, the remaining waits are those of the GTE. */
#include "port.h"
#include "ps1_asm.h"
#include "gte.h"

extern u8 D_802DEDD6[];     /* welded SZ, shared by the parts of a fighter */
extern u8 gte_work_a[];     /* welded XY */
extern u8 gte_work_b[];     /* welded colours */
extern u32 D_802436A8[];    /* base colour of the lighting */

#define SCR_XY  0x1F800000u     /* projected XY, 4 bytes per vertex; list indices are 2 * vertex + 2 */
#define SCR_SZ  0x1F8001B8u     /* SZ >> 5, 2 bytes per vertex */
#define SCR_COL 0x1F800290u     /* colours, vertex k at 4 * k + 4 */

#define AT16(a)  (*(s16 *)(a))
#define ATU16(a) (*(u16 *)(a))
#define AT32(a)  (*(u32 *)(a))

/* Weighting of a vertex by w / 4096: z and both halves of xy, saturated to 16 bits. BEFORE, two instructions at least,
 * leaves the GTE the time to see its registers; MEANWHILE runs with it. */
#define SCALE(w, z, xy, BEFORE, MEANWHILE) \
    do { \
        u32 hi_ = (xy) >> 16, lo_; \
        gte_mtc2_4(w, GTE_IR0, z, GTE_IR1, xy, GTE_IR2, hi_, GTE_IR3); \
        BEFORE \
        gte_gpf(1); \
        MEANWHILE \
        gte_mfc2(z, GTE_IR1); \
        gte_mfc2(lo_, GTE_IR2); \
        gte_mfc2(hi_, GTE_IR3); \
        (xy) = (lo_ & 0xFFFF) | (hi_ << 16); \
    } while (0)

static void matrices_set(const void *light, const void *world, const void *part);
static void part_render(u32 **model, u32 *packets, u8 *ot, s32 lit);

#define PARTS   24
struct part {
    s32 on, pad;
    u32 **model[3];
    s32 pad2[2];
    u32 *packets[3][2];
};
extern u8 part_joint_index_maybe[];
extern s32 world_matrix[];
extern s32 ot_active_buffer;
void body_point(u8 *p, s32 joint);          /* characters/8010D6D8.c */

/* lit: this frame computes the colours. */
void port_body_draw(u8 *p, s32 lit, const void *light)
{
    const u8 *joint = part_joint_index_maybe, *end = joint + PARTS;
    struct part *r = (struct part *)(p + 0x574);
    u8 *ot = (u8 *)((u32 *)ot_current)[1];
    s32 b = ot_active_buffer;

    do {
        s32 j = *joint++, l = lit, k;

        if (r->on) {
            if (j == 10 && *(u32 *)(p + 0x1268) & 0x10)
                l = 0;
            matrices_set(l ? light : 0, world_matrix, p + 0xA78 + j * 0x50);
            if (r->model[0])
                part_render(r->model[0], r->packets[0][b], ot, l);
            for (k = 1; k < 3 && r->model[k]; k++)
                part_render(r->model[k], r->packets[k][b], ot, l);
            if (0x24804 >> j & 1)               /* joints 2, 11, 14 and 17 */
                body_point(p, j);
        }
        r++;
    } while (joint != end);
}

#define W(p, o) (*(const u32 *)((const u8 *)(p) + (o)))
#define H(p, o) (*(const u16 *)((const u8 *)(p) + (o)))
#define HIGH 0xFFFF0000u

struct cols { u32 x0, z0, x1, z1, x2, z2; };
struct rot { u32 w0, w1, w2, w3, w4; };

#define LOAD_ROT(a) \
    do { \
        u32 r0 = W(a, 0), r1 = W(a, 4), r2 = W(a, 8), r3 = W(a, 12), r4 = W(a, 16); \
        gte_ctc2(r0, GTE_R11R12); \
        gte_ctc2(r1, GTE_R13R21); \
        gte_ctc2(r2, GTE_R22R23); \
        gte_ctc2(r3, GTE_R31R32); \
        gte_ctc2(r4, GTE_R33); \
    } while (0)

static inline __attribute__((always_inline)) struct cols columns(const void *b)
{
    struct cols c;
    u32 b0 = W(b, 0), b1 = W(b, 4), b2 = W(b, 8), b3 = W(b, 12);

    c.x0 = (b0 & 0xFFFF) | (b1 & HIGH);
    c.x1 = (b0 >> 16) | (b2 << 16);
    c.x2 = (b1 & 0xFFFF) | (b2 & HIGH);
    c.z0 = b3;
    c.z1 = b3 >> 16;
    c.z2 = W(b, 16);
    return c;
}

/* Rotation of the GTE x the columns c */
static inline __attribute__((always_inline)) struct rot rot_mul(struct cols c)
{
    struct rot r;
    u32 x, y, z, x1, y1, z1, x2, y2;

    gte_mtc2_2(c.x0, GTE_VXY0, c.z0, GTE_VZ0);
    gte_nop();
    gte_mvmva(1, 0, 0, 3, 0);
    gte_mfc2(x, GTE_IR1);
    gte_mfc2(y, GTE_IR2);
    gte_mfc2(z, GTE_IR3);
    gte_mtc2_2(c.x1, GTE_VXY0, c.z1, GTE_VZ0);
    x &= 0xFFFF;
    KEEP(x);
    gte_mvmva(1, 0, 0, 3, 0);
    gte_mfc2(x1, GTE_IR1);
    gte_mfc2(y1, GTE_IR2);
    gte_mfc2(z1, GTE_IR3);
    gte_mtc2_2(c.x2, GTE_VXY0, c.z2, GTE_VZ0);
    r.w0 = x | (x1 << 16);
    KEEP(r.w0);
    gte_mvmva(1, 0, 0, 3, 0);
    r.w3 = (z & 0xFFFF) | (z1 << 16);
    gte_mfc2(x2, GTE_IR1);
    gte_mfc2(y2, GTE_IR2);
    gte_mfc2(r.w4, GTE_IR3);
    r.w1 = (x2 & 0xFFFF) | (y << 16);
    r.w2 = (y1 & 0xFFFF) | (y2 << 16);
    return r;
}

/* Rotation of the GTE x t, 32-bit t = h * 0x8000 + l by sign and magnitude, plus the translation o */
#define SPLIT(v, h) \
    if (v < 0) { \
        h = -(-v >> 15); \
        v = -(-v & 0x7FFF); \
    } else { \
        h = v >> 15; \
        v &= 0x7FFF; \
    }

static inline __attribute__((always_inline)) void long_mul(const s32 *t, const s32 *o, s32 *x, s32 *y, s32 *z)
{
    s32 tx = t[0], ty = t[1], tz = t[2], hx, hy, hz;

    SPLIT(tx, hx)
    SPLIT(ty, hy)
    SPLIT(tz, hz)
    gte_mtc2_3(hx, GTE_IR1, hy, GTE_IR2, hz, GTE_IR3);
    gte_nop();
    gte_mvmva(0, 0, 3, 3, 0);
    gte_mfc2(hx, GTE_MAC1);
    gte_mfc2(hy, GTE_MAC2);
    gte_mfc2(hz, GTE_MAC3);
    gte_mtc2_3(tx, GTE_IR1, ty, GTE_IR2, tz, GTE_IR3);
    hx = (hx << 3) + o[0];
    KEEP(hx);
    gte_mvmva(1, 0, 3, 3, 0);
    hy = (hy << 3) + o[1];
    hz = (hz << 3) + o[2];
    gte_mfc2(tx, GTE_MAC1);
    gte_mfc2(ty, GTE_MAC2);
    gte_mfc2(tz, GTE_MAC3);
    *x = tx + hx;
    *y = ty + hy;
    *z = tz + hz;
}

#define STORE_ROT(r, m) \
    do { \
        u32 *d_ = (u32 *)(m); \
        d_[0] = (r).w0; \
        d_[1] = (r).w1; \
        d_[2] = (r).w2; \
        d_[3] = (r).w3; \
        d_[4] = (r).w4; \
    } while (0)

static __attribute__((noinline)) void matrices_set(const void *light, const void *world, const void *part)
{
    struct cols c = columns(part);
    struct rot m;
    s32 x, y, z;

    if (light) {
        LOAD_ROT(light);
        m = rot_mul(c);
        gte_ctc2(m.w0, GTE_L11L12);
        gte_ctc2(m.w1, GTE_L13L21);
        gte_ctc2(m.w2, GTE_L22L23);
        gte_ctc2(m.w3, GTE_L31L32);
        gte_ctc2(m.w4, GTE_L33);
    }
    LOAD_ROT(world);
    m = rot_mul(c);
    long_mul((const s32 *)part + 5, (const s32 *)world + 5, &x, &y, &z);
    gte_ctc2(m.w0, GTE_R11R12);
    gte_ctc2(m.w1, GTE_R13R21);
    gte_ctc2(m.w2, GTE_R22R23);
    gte_ctc2(m.w3, GTE_R31R32);
    gte_ctc2(m.w4, GTE_R33);
    gte_ctc2(x, GTE_TRX);
    gte_ctc2(y, GTE_TRY);
    gte_ctc2(z, GTE_TRZ);
}

static __attribute__((noinline)) void part_render(u32 **model, u32 *packets, u8 *ot, s32 lit)
{
    u32 *s = model[0];
    u32 sz, xy, n, bits, first;

    if (!s)
        return;
    first = *s++;
    sz = SCR_SZ;
    xy = SCR_XY;

    /* 1a. Vertices already projected by another part: from the scratchpad, then from the global tables */
    {
        u32 szb = SCR_SZ - 2, xyb = SCR_XY - 4, sh = 0;

        KEEP(szb);
        KEEP(xyb);
        for (;;) {
            n = *s++;
            if (n != 0) {
                u32 end = sz + n * 2;
#define COPY(E, SH) \
                { \
                    u32 i_ = ((SH) ? (bits >> (SH)) & 0xFF : bits & 0xFF) << sh; \
                    AT16(sz + 2 * (E)) = AT16(szb + i_); \
                    AT32(xy + 4 * (E)) = AT32(xyb + i_ * 2); \
                }
                for (;;) {
                    bits = *s++;
                    COPY(0, 0)
                    if (--n == 0) break;
                    COPY(1, 8)
                    if (--n == 0) break;
                    COPY(2, 16)
                    if (--n == 0) break;
                    COPY(3, 24)
                    sz += 8;
                    xy += 16;
                    if (--n == 0) break;
                }
                sz = end;
                xy = (sz - SCR_SZ) * 2 + SCR_XY;
            }
            if (sh)
                break;
            szb = (u32)D_802DEDD6;
            xyb = (u32)gte_work_a;
            sh = 1;
        }
    }

    /* 1b. Projection of the own vertices, three at a time, the next packet being read meanwhile */
    n = *s++;
    if (n == 0)
        return;
    if ((s32)(n -= 3) >= 0) {
        u32 a, b;
        s32 z0, z1, z2;

        gte_lwc2(GTE_VXY0, s, 0);
        gte_lwc2(GTE_VZ0, s, 4);
        gte_lwc2(GTE_VXY1, s, 8);
        gte_lwc2(GTE_VZ1, s, 12);
        gte_lwc2(GTE_VXY2, s, 16);
        gte_lwc2(GTE_VZ2, s, 20);
        s += 6;
        KEEP(s);
        gte_rtpt();
        sz += 6;
        xy += 12;
        KEEP(sz);       /* no second pointer in the loop */
        KEEP(xy);
        if ((s32)(n -= 3) >= 0) do {
            a = s[0];
            b = s[1];
            gte_swc2(GTE_SXY0, xy, -12);
            gte_swc2(GTE_SXY1, xy, -8);
            gte_swc2(GTE_SXY2, xy, -4);
            gte_lwc2(GTE_VXY1, s, 8);
            gte_lwc2(GTE_VZ1, s, 12);
            gte_lwc2(GTE_VXY2, s, 16);
            gte_lwc2(GTE_VZ2, s, 20);
            gte_mfc2(z0, GTE_SZ1);
            gte_mfc2(z1, GTE_SZ2);
            gte_mfc2(z2, GTE_SZ3);
            gte_mtc2_2(a, GTE_VXY0, b, GTE_VZ0);
            s += 6;
            KEEP(s);
            gte_rtpt();
            AT16(sz - 6) = z0 >> 5;
            AT16(sz - 4) = z1 >> 5;
            AT16(sz - 2) = z2 >> 5;
            sz += 6;
            xy += 12;
            KEEP(sz);
            KEEP(xy);
        } while ((s32)(n -= 3) >= 0);
        gte_swc2(GTE_SXY0, xy, -12);
        gte_swc2(GTE_SXY1, xy, -8);
        gte_swc2(GTE_SXY2, xy, -4);
        gte_mfc2(z0, GTE_SZ1);
        gte_mfc2(z1, GTE_SZ2);
        gte_mfc2(z2, GTE_SZ3);
        AT16(sz - 6) = z0 >> 5;
        AT16(sz - 4) = z1 >> 5;
        AT16(sz - 2) = z2 >> 5;
    }
    if ((s32)(n += 2) >= 0) {
        s32 z0, z1;

        gte_lwc2(GTE_VXY0, s, 0);
        gte_lwc2(GTE_VZ0, s, 4);
        if (n != 0) {
            gte_lwc2(GTE_VXY1, s, 8);
            gte_lwc2(GTE_VZ1, s, 12);
            gte_nop();
            gte_nop();
            gte_rtpt();
            s += 4;
            gte_swc2(GTE_SXY0, xy, 0);
            gte_swc2(GTE_SXY1, xy, 4);
            gte_mfc2(z0, GTE_SZ1);
            gte_mfc2(z1, GTE_SZ2);
            AT16(sz) = z0 >> 5;
            AT16(sz + 2) = z1 >> 5;
        } else {
            gte_nop();
            gte_nop();
            gte_rtps();
            s += 2;
            gte_swc2(GTE_SXY2, xy, 0);
            gte_mfc2(z0, GTE_SZ3);
            AT16(sz) = z0 >> 5;
        }
    }

    /* 1c. Welds, on the vertices that start at index "first" */
    sz = SCR_SZ - 2 + first;
    xy = SCR_XY - 4 + first * 2;

    /* A: vertex = weighted(vertex) + global table, stored in both (weight 0x1000 = one).
     * The addresses of the welded vertex, i << SH from SZB and twice that from XYB, are worked out while the GTE is not
     * ready, in two halves (AT_1, AT_2). */
#define WELD_LIST_AT(SZB, XYB, SH, MASK, BODY) \
    n = *s++; \
    if (n != 0) { \
        bits = 0; \
        do { \
            u32 w, i, pz, px, q, z, z0, q0; \
            if (bits == 0) \
                bits = *s++; \
            z = ATU16(sz); \
            q = AT32(xy); \
            w = bits & (MASK); \
            i = bits & 0xFF; \
            bits >>= 16; \
            sz += 2; \
            KEEP(sz);           /* no second pointer in the loop */ \
            xy += 4; \
            KEEP(xy); \
            BODY(SZB, XYB, SH) \
        } while (--n != 0); \
    }
#define AT_1(SH) \
            pz = i << (SH); \
            KEEP(pz); \
            px = pz << 1; \
            KEEP(px);
#define AT_2(SZB, XYB) \
            pz += (SZB); \
            px += (XYB); \
            KEEP(pz); \
            KEEP(px);
#define LOAD_WELD(SZB, XYB) \
            AT_2(SZB, XYB) \
            z0 = ATU16(pz); \
            q0 = AT32(px); \
            KEEP(z0); \
            KEEP(q0);
#define BODY_A(SZB, XYB, SH) \
            if (w != 0x1000) { \
                SCALE(w, z, q, AT_1(SH), LOAD_WELD(SZB, XYB)); \
            } else { \
                AT_1(SH) \
                LOAD_WELD(SZB, XYB) \
            } \
            z += z0; \
            q += q0; \
            AT16(pz) = z; \
            AT16(sz - 2) = z; \
            AT32(px) = q; \
            AT32(xy - 4) = q;
    {
        u32 szb = (u32)D_802DEDD6, xyb = (u32)gte_work_a;

        KEEP(szb);
        KEEP(xyb);
        WELD_LIST_AT(szb, xyb, 1, 0x1F00, BODY_A)
    }

    /* B: vertex = source + weighted(vertex) (zero weight: none); sources in the global tables, then the scratchpad.
     * C: destination = weighted(vertex), in the same order; the vertex itself is weighted too. */
#define BODY_B(SZB, XYB, SH) \
            if (w != 0) { \
                SCALE(w, z, q, AT_1(SH), LOAD_WELD(SZB, XYB)); \
            } else { \
                AT_1(SH) \
                LOAD_WELD(SZB, XYB) \
            } \
            AT16(sz - 2) = z0 + z; \
            AT32(xy - 4) = q0 + q;
#define BODY_C(SZB, XYB, SH) \
            if (w != 0) { \
                SCALE(w, z, q, AT_1(SH), AT_2(SZB, XYB)); \
                AT16(sz - 2) = z; \
                AT32(xy - 4) = q; \
            } else { \
                AT_1(SH) \
                AT_2(SZB, XYB) \
            } \
            AT16(pz) = z; \
            AT32(px) = q;
    /* The global tables, then the scratchpad */
#define TWICE(BODY) \
    { \
        u32 szb = (u32)D_802DEDD6, xyb = (u32)gte_work_a, sh = 1; \
        for (;;) { \
            WELD_LIST_AT(szb, xyb, sh, 0xF00, BODY) \
            if (sh == 0) \
                break; \
            szb = SCR_SZ - 2; \
            xyb = SCR_XY - 4; \
            sh = 0; \
        } \
    }
    TWICE(BODY_B)
    TWICE(BODY_C)

    /* D: weighting in place, one byte per vertex (the next word is read as soon as the rest of this one is zero) */
    n = *s++;
    if (n != 0) {
        bits = 0;
        do {
            u32 w;

            if (bits == 0)
                bits = *s++;
            w = (bits & 0xF) << 8;
            bits >>= 8;
            sz += 2;
            xy += 4;
            if (w != 0) {
                u32 z = ATU16(sz - 2), q = AT32(xy - 4);
                SCALE(w, z, q, gte_nop();, );
                AT16(sz - 2) = z;
                AT32(xy - 4) = q;
            }
        } while (--n != 0);
    }

    /* 2. Colours of the vertices */
    if (lit != 0) {
        u32 scr = SCR_COL, glo = (u32)gte_work_b, col = SCR_COL + 4;

        KEEP(scr);
        KEEP(glo);
        s = model[2];
        first = *s++;
#define EACH_BYTE(BODY, STEP) \
        n = *s++; \
        if (n != 0) { \
            u32 end_ = STEP + n * 4; \
            for (;;) { \
                bits = *s++; \
                BODY((bits & 0xFF) * 2, 0) \
                if (--n == 0) break; \
                BODY((bits >> 7) & 0x1FE, 4) \
                if (--n == 0) break; \
                BODY((bits >> 15) & 0x1FE, 8) \
                if (--n == 0) break; \
                BODY((bits >> 24) * 2, 12) \
                STEP += 16; \
                if (--n == 0) break; \
            } \
            STEP = end_; \
        }
#define FROM(I, O) AT32(col + (O)) = AT32(from + (I));
#define TO(I, O)   AT32(to + (I)) = AT32(col + (O));
        {
            u32 from = scr;

            for (;;) {
                EACH_BYTE(FROM, col)
                if (from == glo)
                    break;
                from = glo;
            }
        }

        /* Lighting of the own normals; RGBC stays in the GTE */
        n = *s++;
        bits = D_802436A8[0];
        gte_mtc2(bits, GTE_RGBC);
        if ((s32)(n -= 3) >= 0) {
            u32 x0, x1, x2, x3, x4, x5;

            gte_lwc2(GTE_VXY0, s, 0);
            gte_lwc2(GTE_VZ0, s, 4);
            gte_lwc2(GTE_VXY1, s, 8);
            gte_lwc2(GTE_VZ1, s, 12);
            gte_lwc2(GTE_VXY2, s, 16);
            gte_lwc2(GTE_VZ2, s, 20);
            s += 6;
            KEEP(s);
            gte_ncct();
            col += 12;
            while ((s32)(n -= 3) >= 0) {
                x0 = s[0];
                x1 = s[1];
                x2 = s[2];
                x3 = s[3];
                x4 = s[4];
                x5 = s[5];
                s += 6;
                gte_swc2(GTE_RGB0, col, -12);
                gte_swc2(GTE_RGB1, col, -8);
                gte_swc2(GTE_RGB2, col, -4);
                gte_mtc2_v012(x0, x1, x2, x3, x4, x5);
                gte_nop();
                gte_ncct();
                col += 12;
            }
            gte_swc2(GTE_RGB0, col, -12);
            gte_swc2(GTE_RGB1, col, -8);
            gte_swc2(GTE_RGB2, col, -4);
        }
        for (n += 3; n != 0; n--) {
            gte_lwc2(GTE_VXY0, s, 0);
            gte_lwc2(GTE_VZ0, s, 4);
            s += 2;
            KEEP(s);
            gte_nop();
            gte_nccs();
            gte_swc2(GTE_RGB2, col, 0);
            col += 4;
        }

        /* Welded colours sent to the global table, then to the scratchpad */
        col = SCR_COL + first;
        {
            u32 to = glo;

            for (;;) {
                EACH_BYTE(TO, col)
                if (to == scr)
                    break;
                to = scr;
            }
        }
    }

    /* 3. Polygons: back faces rejected (unless flagged double-sided), depth entry from two SZ, link, XY, colours */
    {
        u32 xyb = SCR_XY, szb = SCR_SZ, colb = SCR_COL, dbl = 0x01800000, tag, code;   /* double-sided, folded */
        u32 *p = model[3], *end;
        u32 *pkt = (u32 *)((u32)packets & 0xFFFFFF);

        KEEP(xyb);
        KEEP(szb);
        KEEP(colb);
        KEEP(dbl);

/* The order of the statements is that of the instructions (gcc does not move anything across a GTE macro): each load
 * slot is filled, and the SZ are added while NCLIP runs.
 * HEAD loads the vertices that decide the visible side and starts NCLIP; sz0, sz1 = addresses of the two SZ. */
#define HEAD(STEP, I2) \
                u32 w = p[0], i0, i1, i2, sz0, sz1, d, *e; \
                s32 mac0; \
                p += (STEP); \
                KEEP(p); \
                i0 = w & 0x1FC; \
                i1 = (w >> 7) & 0x1FC; \
                i2 = (I2); \
                gte_lwc2(GTE_SXY0, xyb + i0, 0); \
                gte_lwc2(GTE_SXY1, xyb + i1, 0); \
                gte_lwc2(GTE_SXY2, xyb + i2, 0); \
                sz0 = szb + (i0 >> 1); \
                sz1 = szb + (i2 >> 1); \
                KEEP(sz0); \
                KEEP(sz1); \
                gte_nclip();

/* Triangles: a face seen from behind is dropped, or, if it is double-sided, has its depth offset reversed */
#define TRI_SIDE(SKIP) \
                s32 bias = (s32)w >> 25; \
                d = ATU16(sz0) + ATU16(sz1); \
                KEEP(d); \
                KEEP(bias); \
                gte_mfc2(mac0, GTE_MAC0); \
                i0 = w & dbl; \
                d -= bias; \
                KEEP(i0); \
                KEEP(d); \
                if (mac0 <= 0) { \
                    if (i0 == 0) \
                        goto SKIP; \
                    d += bias * 2; \
                }

/* Quads: the flags and the offset are in the second word */
#define QUAD_SIDE(STEP, SKIP, FOLDED, SEEN) \
                u32 w1 = p[1 - (STEP)]; \
                gte_mfc2(mac0, GTE_MAC0); \
                i0 = w1 & dbl; \
                d = ATU16(sz0); \
                KEEP(i0); \
                KEEP(d); \
                if (mac0 <= 0) { \
                    if (i0 == 0) \
                        goto SKIP; \
                    goto FOLDED; \
                } \
            SEEN: \
                i1 = ATU16(sz1); \
                d -= (s32)w1 >> 25; \
                KEEP(d); \
                d += i1;

/* Two triangles joined across a joint: the halves (0, 1, 2) and (1, 3, 2) may face opposite ways. A face that seems to be
 * seen from behind is dropped only if both of them are; if not, the hidden half is flattened on the vertex 1. */
#define FOLD(SKIP, FOLDED, SEEN) \
                if (0) { \
                    u32 a0, a1, a2, a3; \
                    s32 other; \
            FOLDED: \
                    if (i0 & 0x01000000) \
                        goto SEEN; \
                    a2 = AT32(xyb + ((w >> 14) & 0x1FC)); \
                    a3 = AT32(xyb + i2); \
                    gte_mtc2(a2, GTE_SXY2); \
                    a1 = AT32(xyb + i1); \
                    a0 = AT32(xyb + (w & 0x1FC)); \
                    KEEP(a1); \
                    KEEP(a0); \
                    gte_nop(); \
                    gte_nclip(); \
                    gte_mfc2(mac0, GTE_MAC0); \
                    gte_mtc2(a3, GTE_SXY0); \
                    gte_nop(); \
                    gte_nop(); \
                    gte_nclip(); \
                    gte_mfc2(other, GTE_MAC0); \
                    if (mac0 <= 0) { \
                        if (other >= 0) \
                            goto SKIP; \
                        a0 = a1; \
                    } else if (other >= 0) { \
                        a3 = a1; \
                    } \
                    gte_mtc2(a0, GTE_SXY0); \
                    gte_mtc2(a3, GTE_SXY2); \
                    goto SEEN; \
                }

/* Link: d becomes the previous head of the entry, the packet the new one */
#define LINK \
                e = (u32 *)(ot + ((d << 1) & 0xFFC)); \
                d = *e; \
                *e = (u32)pkt;

        /* POLY_FT3: 2 list words, 8 packet words */
        n = *p++;
        if (n != 0) {
            tag = 0x07000000;
            code = 0x24000000;
            KEEP(tag);
            KEEP(code);
            end = p + n * 2;
            do {
                HEAD(2, (w >> 14) & 0x1FC)
                TRI_SIDE(skip3)
                LINK
                if (lit != 0)
                    pkt[1] = AT32(colb + p[-1]) | code;
                d |= tag;
                gte_swc2(GTE_SXY0, pkt, 8);
                gte_swc2(GTE_SXY1, pkt, 16);
                gte_swc2(GTE_SXY2, pkt, 24);
                pkt[0] = d;
            skip3:
                pkt += 8;
            } while (p != end);
        }

        /* POLY_FT4: 2 list words, 10 packet words; side from the vertices 0, 1 and 3 */
        n = *p++;
        if (n != 0) {
            tag = 0x09000000;
            code = 0x2C000000;
            KEEP(tag);
            KEEP(code);
            end = p + n * 2;
            do {
                HEAD(2, w >> 23)
                QUAD_SIDE(2, skip4, fold4, seen4)
                LINK
                w = xyb + ((w >> 14) & 0x1FC);
                if (lit != 0) {
                    i0 = AT32(colb + (w1 & 0x1FC));
                    i1 = AT32(w);
                    pkt[1] = i0 + code;
                } else {
                    i1 = AT32(w);
                }
                d |= tag;
                pkt[6] = i1;
                gte_swc2(GTE_SXY0, pkt, 8);
                gte_swc2(GTE_SXY1, pkt, 16);
                gte_swc2(GTE_SXY2, pkt, 32);
                pkt[0] = d;
                FOLD(skip4, fold4, seen4)
            skip4:
                pkt += 10;
            } while (p != end);
        }

        /* POLY_GT3: 2 list words, 10 packet words */
        n = *p++;
        if (n != 0) {
            tag = 0x09000000;
            code = 0x34000000;
            KEEP(tag);
            KEEP(code);
            end = p + n * 2;
            do {
                HEAD(2, (w >> 14) & 0x1FC)
                TRI_SIDE(skip5)
                LINK
                if (lit != 0) {
                    w = p[-1];
                    d |= tag;
                    KEEP(d);
                    i0 = AT32(colb + (w & 0x1FC));
                    i1 = AT32(colb + ((w >> 7) & 0x1FC));
                    i2 = AT32(colb + (w >> 16));
                    pkt[1] = i0 + code;
                    pkt[4] = i1;
                    pkt[7] = i2;
                } else {
                    d |= tag;
                }
                gte_swc2(GTE_SXY0, pkt, 8);
                gte_swc2(GTE_SXY1, pkt, 20);
                gte_swc2(GTE_SXY2, pkt, 32);
                pkt[0] = d;
            skip5:
                pkt += 10;
            } while (p != end);
        }

        /* POLY_GT4: 3 list words, 13 packet words; side from the vertices 0, 1 and 3 */
        n = *p++;
        if (n != 0) {
            tag = 0x0C000000;
            code = 0x3C000000;
            KEEP(tag);
            KEEP(code);
            end = p + n * 3;
            do {
                HEAD(3, w >> 23)
                QUAD_SIDE(3, skip6, fold6, seen6)
                LINK
                w = AT32(xyb + ((w >> 14) & 0x1FC));
                d |= tag;
                KEEP(d);
                pkt[8] = w;
                if (lit != 0) {
                    w = p[-1];
                    i0 = AT32(colb + (w1 & 0x1FC));
                    i1 = AT32(colb + (w & 0x1FC));
                    i2 = AT32(colb + ((w >> 7) & 0x1FC));
                    w = AT32(colb + (w >> 16));
                    pkt[1] = i0 + code;
                    pkt[4] = i1;
                    pkt[7] = i2;
                    pkt[10] = w;
                }
                gte_swc2(GTE_SXY0, pkt, 8);
                gte_swc2(GTE_SXY1, pkt, 20);
                gte_swc2(GTE_SXY2, pkt, 44);
                pkt[0] = d;
                FOLD(skip6, fold6, seen6)
            skip6:
                pkt += 13;
            } while (p != end);
        }
    }
}

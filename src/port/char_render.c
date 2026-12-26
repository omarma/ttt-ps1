/* Drawing of a part of a fighter, the most expensive routine of a fight (compiled with -Os: smaller, it fits better
 * in the instruction cache). Replaces the hand-written char_render of the game, with the same data, the same outputs
 * and fewer cycles.
 *
 * See the comment of char_render in characters/8010D6D8.c for the format of the streams and of the tables. What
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

/* Weighting of a vertex by w / 4096: z and both halves of xy, saturated to 16 bits. MEANWHILE runs with the GTE. */
#define SCALE(w, z, xy, MEANWHILE) \
    do { \
        u32 hi_ = (xy) >> 16, lo_; \
        gte_mtc2_4(w, GTE_IR0, z, GTE_IR1, xy, GTE_IR2, hi_, GTE_IR3); \
        gte_nop(); \
        gte_gpf(1); \
        MEANWHILE \
        gte_mfc2(z, GTE_IR1); \
        gte_mfc2(lo_, GTE_IR2); \
        gte_mfc2(hi_, GTE_IR3); \
        (xy) = (lo_ & 0xFFFF) | (hi_ << 16); \
    } while (0)

void char_render(u32 **model, u32 *packets, u8 *ot, s32 lit)
{
    u32 *s = model[0];
    u32 sz, xy, n, bits, first;

    if (!s)
        return;
    first = *s++;
    sz = SCR_SZ;
    xy = SCR_XY;

    /* 1a. Vertices already projected by another part: from the scratchpad, then from the global tables */
#define COPY(SZB, XYB, SZM, E, SH) \
        { \
            u32 i_ = (SH) ? (bits >> (SH)) & 0xFF : bits & 0xFF; \
            AT16(sz + 2 * (E)) = AT16((SZB) + i_ * (SZM)); \
            AT32(xy + 4 * (E)) = AT32((XYB) + i_ * 2 * (SZM)); \
        }
#define COPY_LIST(SZB, XYB, SZM) \
    n = *s++; \
    if (n != 0) { \
        u32 end_ = sz + n * 2; \
        for (;;) { \
            bits = *s++; \
            COPY(SZB, XYB, SZM, 0, 0) \
            if (--n == 0) break; \
            COPY(SZB, XYB, SZM, 1, 8) \
            if (--n == 0) break; \
            COPY(SZB, XYB, SZM, 2, 16) \
            if (--n == 0) break; \
            COPY(SZB, XYB, SZM, 3, 24) \
            sz += 8; \
            xy += 16; \
            if (--n == 0) break; \
        } \
        sz = end_; \
        xy = (sz - SCR_SZ) * 2 + SCR_XY; \
    }
    {
        u32 szb = SCR_SZ - 2, xyb = SCR_XY - 4;
        KEEP(szb);
        KEEP(xyb);
        COPY_LIST(szb, xyb, 1)
    }
    {
        u32 szb = (u32)D_802DEDD6, xyb = (u32)gte_work_a;
        KEEP(szb);
        KEEP(xyb);
        COPY_LIST(szb, xyb, 2)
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

    /* A: vertex = weighted(vertex) + global table, stored in both (weight 0x1000 = one) */
#define WELD_LIST(SZB, XYB, SZM, MASK, BODY) \
    n = *s++; \
    if (n != 0) { \
        bits = 0; \
        do { \
            u32 w, pz, px, q, z, z0, q0; \
            if (bits == 0) \
                bits = *s++; \
            z = ATU16(sz); \
            q = AT32(xy); \
            sz += 2; \
            xy += 4; \
            pz = (SZB) + (bits & 0xFF) * (SZM); \
            px = (XYB) + (bits & 0xFF) * 2 * (SZM); \
            w = bits & (MASK); \
            bits >>= 16; \
            BODY \
        } while (--n != 0); \
    }
#define LOAD_WELD \
            z0 = ATU16(pz); \
            q0 = AT32(px); \
            KEEP(z0); \
            KEEP(q0);
#define BODY_A \
            if (w != 0x1000) { \
                SCALE(w, z, q, LOAD_WELD); \
            } else { \
                LOAD_WELD \
            } \
            z += z0; \
            q += q0; \
            AT16(pz) = z; \
            AT16(sz - 2) = z; \
            AT32(px) = q; \
            AT32(xy - 4) = q;
    WELD_LIST((u32)D_802DEDD6, (u32)gte_work_a, 2, 0x1F00, BODY_A)

    /* B: vertex = source + weighted(vertex) (zero weight: none); sources in the global tables, then the scratchpad.
     * C: destination = weighted(vertex), in the same order; the vertex itself is weighted too. */
#define BODY_B \
            if (w != 0) { \
                SCALE(w, z, q, LOAD_WELD); \
            } else { \
                LOAD_WELD \
            } \
            AT16(sz - 2) = z0 + z; \
            AT32(xy - 4) = q0 + q;
#define BODY_C \
            if (w != 0) { \
                SCALE(w, z, q, ); \
                AT16(sz - 2) = z; \
                AT32(xy - 4) = q; \
            } \
            AT16(pz) = z; \
            AT32(px) = q;
    WELD_LIST((u32)D_802DEDD6, (u32)gte_work_a, 2, 0xF00, BODY_B)
    WELD_LIST(SCR_SZ - 2, SCR_XY - 4, 1, 0xF00, BODY_B)
    WELD_LIST((u32)D_802DEDD6, (u32)gte_work_a, 2, 0xF00, BODY_C)
    WELD_LIST(SCR_SZ - 2, SCR_XY - 4, 1, 0xF00, BODY_C)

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
                SCALE(w, z, q, );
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
#define FROM_SCR(I, O) AT32(col + (O)) = AT32(scr + (I));
#define FROM_GLO(I, O) AT32(col + (O)) = AT32(glo + (I));
#define TO_GLO(I, O)   AT32(glo + (I)) = AT32(col + (O));
#define TO_SCR(I, O)   AT32(scr + (I)) = AT32(col + (O));
        EACH_BYTE(FROM_SCR, col)
        EACH_BYTE(FROM_GLO, col)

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
        EACH_BYTE(TO_GLO, col)
        EACH_BYTE(TO_SCR, col)
    }

    /* 3. Polygons: back faces rejected (unless flagged double-sided), depth entry from two SZ, link, XY, colours */
    {
        u32 xyb = SCR_XY, szb = SCR_SZ, colb = SCR_COL, dbl = 0x01000000, tag, code;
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

/* Quads: the flag and the offset are in the second word */
#define QUAD_SIDE(STEP, SKIP) \
                u32 w1 = p[1 - (STEP)]; \
                gte_mfc2(mac0, GTE_MAC0); \
                i0 = w1 & dbl; \
                d = ATU16(sz0); \
                KEEP(i0); \
                KEEP(d); \
                if (mac0 <= 0 && i0 == 0) \
                    goto SKIP; \
                i1 = ATU16(sz1); \
                d -= (s32)w1 >> 25; \
                KEEP(d); \
                d += i1;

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
                QUAD_SIDE(2, skip4)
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
                QUAD_SIDE(3, skip6)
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
            skip6:
                pkt += 13;
            } while (p != end);
        }
    }
}

/* Arcade program, 80153738 to 80156CB8: drawing of the scenery, creation of the hit effects. */
#include "common.h"

void ClearOTagR(void *ot, s32 n);
void ground_draw_prims(s32 a, s32 b);
void stage_camera_tiles_draw(void);
s16 vec_atan2(s32, s32);
void vec_dir_angles(s32, s32, s32, u16 *);
FxObj *fx_alloc(void);
s32 fx_spawn_type3(s32);

typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
} OtTag_80153738;

void stage_draw(void)
{
#ifdef PORT_PS1
    port_frame_gpu_wait();
#endif
    ClearOTagR((u32 *)D_8033FF90 + ot_active_buffer * 16, 0x10);
    ClearOTagR((u32 *)D_80340010 + ot_active_buffer * 16, 0x10);
#ifndef PORT_PS1
    ground_draw_prims(ot_active_buffer, *(s32 *)D_802E0794 - *(s32 *)D_802439E4);
#endif
    stage_camera_tiles_draw();
    if (stage_id != 3) {
        ((OtTag_80153738 *)((u32 *)D_8033FF90 + ot_active_buffer * 16))->addr =
            ((OtTag_80153738 *)(((u8 *)ot_current->org) + 0xF8C))->addr;
        ((OtTag_80153738 *)(((u8 *)ot_current->org) + 0xF8C))->addr =
            (u32)((u32 *)D_8033FF90 + ot_active_buffer * 16 + 15);
        ((OtTag_80153738 *)((u32 *)D_80340010 + ot_active_buffer * 16))->addr =
            ((OtTag_80153738 *)(((u8 *)ot_current->org) + 0xFF4))->addr;
        ((OtTag_80153738 *)(((u8 *)ot_current->org) + 0xFF4))->addr =
            (u32)((u32 *)D_80340010 + ot_active_buffer * 16 + 15);
    } else {
        ((OtTag_80153738 *)((u32 *)D_8033FF90 + ot_active_buffer * 16))->addr =
            ((OtTag_80153738 *)(((u8 *)ot_current->org) + 0xFF4))->addr;
        ((OtTag_80153738 *)(((u8 *)ot_current->org) + 0xFF4))->addr =
            (u32)((u32 *)D_8033FF90 + ot_active_buffer * 16 + 15);
        ((OtTag_80153738 *)((u32 *)D_80340010 + ot_active_buffer * 16))->addr =
            ((OtTag_80153738 *)(((u8 *)ot_current->org) + 0xFF8))->addr;
        ((OtTag_80153738 *)(((u8 *)ot_current->org) + 0xFF8))->addr =
            (u32)((u32 *)D_80340010 + ot_active_buffer * 16 + 15);
    }
}

void stage_event_step(void);
s32 stage_axis_step(void);
void RotMatrix(void *, void *);
void ApplyMatrix(void *, void *, void *);
void stage_tiles_visible(s32, s32, s32, s32, s32, s32, s32 *);
s32 player_in_move_ae_find_maybe(void);
void MulMatrix2(void *, void *);
void SetRotMatrix(void *);
void SetTransMatrix(void *);
void vec_project_list(s32, s32, void *, s32);
void func_801542A4(void *, void *);
void stage_extra_layer_draw(s32, void *, void *);

extern const s16 T_80027EF8[] ALIAS("D_80027EF8");
typedef void (*Ray12)(s32, s32, s32, s32, s32, s32, s32 *, s32, s32, s32, s32, s32);

typedef struct {
    s16 m[3][3];
    s32 t[3];
} Mat_80153914;

void stage_camera_tiles_draw(void)
{
    s16 v[3];
    s32 out[3];
    s16 r[3];
    Mat_80153914 m50;
    Mat_80153914 m70;
    s32 cnt[0x100];
    s32 buf[0x80];
    s32 avg[2][4];
    s32 pk[4];
    s32 flag;
    u8 *c1;
    u8 *c;
    s32 sx;
    s32 sz;
    s32 y;
    s32 a;
    s32 b;
    s32 i;

    stage_event_step();
    flag = 0;
    if (D_80243A0C[0] == 0x14) {
        D_80243A0C[0] = D_80243A0C[0] - 1;
    } else {
        D_80243A0C[0] = D_80243A0C[0] - 1;
        if (D_80243A0C[0] > 0) {
            flag = 1;
        } else {
            D_80243A0C[0] = 0;
        }
    }
    D_80243A20 = (D_80243A20 + 1) & 3;

    if (*(s16 *)D_8024356A != 7 && replay_playing == 0 &&
        (((players[0].move->flags >> 20) & 3) == 2 ||
         ((players[1].move->flags >> 20) & 3) == 2)) {
        s32 *tab = D_803400A0;
        s32 *p1 = (s32 *)((D_80243A20 << 4) + (s32)tab);
        p1[0] = camera_fighter_points[0];
        p1[2] = camera_fighter_points[2];
        p1[16] = camera_fighter_points[4];
        p1[18] = camera_fighter_points[6];
    } else {
        s32 *p2 = (s32 *)((D_80243A20 << 4) + (s32)D_803400A0);
        p2[0] = players[0].cur[0];
        p2[2] = players[0].cur[2];
        p2[16] = players[1].cur[0];
        p2[18] = players[1].cur[2];
    }

    *(s32 *)D_802439E4 = (*(s32 *)D_802439E4 + stage_axis_step()) & 0xFFF;
    v[2] = 0;
    v[0] = 0;
    v[1] = D_802439E4[0];
    RotMatrix(v, &m50);

    {
    s32 *p3 = (s32 *)((D_80243A20 << 4) + (s32)D_803400A0);
    { s32 a = p3[16]; s32 b = p3[0]; s16 h = p3[0];
    c1 = stage_camera;
    v[1] = 0;
    v[0] = FIELD(c1, u16, 0x14) - (h + ((a - b) >> 1)); }
    v[2] = FIELD(c1, u16, 0x1C) - (p3[2] + ((p3[18] - p3[2]) >> 1));
    }
    ApplyMatrix(&m50, v, out);

    if (STAGE_DECOR_ACTIVE()) {
        if (*(s16 *)D_8024356A != 2) {
            ((Ray12)stage_tiles_visible)(stage_id,
                          T_80027EF8[D_802434B8 - 0x190],
                          FIELD(c1, s32, 4) - *(s32 *)D_802439E4,
                          out[0], out[2], D_80243A00, cnt, D_802439E0,
                          D_802439D0, D_802439D4, D_802439D8, D_802439DC);
        } else {
            ((Ray12)stage_tiles_visible)(stage_id,
                          (T_80027EF8[D_802434B8 - 0x190] * 11) / 10,
                          FIELD(c1, s32, 4) - *(s32 *)D_802439E4,
                          out[0], out[2], D_80243A00, cnt, D_802439E0,
                          D_802439D0, D_802439D4, D_802439D8, D_802439DC);
        }
    }

    c = stage_camera;
    r[0] = FIELD(c, u16, 0x0) & 0xFFF;
    r[1] = FIELD(c, u16, 0x4) & 0xFFF;
    r[2] = FIELD(c, u16, 0x8) & 0xFFF;
    RotMatrix(r, &m50);

    {
    s32 x0 = -0x20; s32 y0 = -0xC; s32 x1 = 0x220; s32 y1 = 0x200;
    D_80340120[0] = x0;
    D_80340120[1] = y0;
    D_80340120[2] = x1;
    D_80340120[3] = y0;
    D_80340120[4] = x0;
    D_80340120[5] = y1;
    D_80340120[6] = x1;
    D_80340120[7] = y1;
    }
    D_80340130[0] = -0x200000;
    D_80340130[1] = 0x2200000;
    D_80340130[2] = -0xC0000;
    D_80340130[3] = 0x2000000;

    v[0] = 0;
    v[2] = 0;
    v[1] = -*(volatile s16 *)D_802439E4 & 0xFFF;
    RotMatrix(v, &m70);

    m70.m[1][0] = (m70.m[1][0] * 95) / 100;
    m50.m[1][0] = ((m50.m[1][0] * 10) << D_802438B0[0]) >> 4;
    m70.m[1][1] = (m70.m[1][1] * 95) / 100;
    m50.m[1][1] = ((m50.m[1][1] * 10) << D_802438B0[0]) >> 4;
    m70.m[1][2] = (m70.m[1][2] * 95) / 100;
    m50.m[1][2] = ((m50.m[1][2] * 10) << D_802438B0[0]) >> 4;

    switch (player_in_move_ae_find_maybe()) {
    case -1:
        {
        s32 *p4 = (s32 *)((D_80243A20 << 4) + (s32)D_803400A0);
        sx = ((p4[0] + p4[16]) >> 1) - FIELD(c, s16, 0x14);
        sz = ((p4[2] + p4[18]) >> 1) - FIELD(c, s16, 0x1C);
        }
        break;
    case 0: {
        s32 *q = D_803400A0;
        Player *pl = players;
        s32 q2;
        a = (q[0] + q[4] + q[8] + q[12]) >> 2;
        q2 = q[2];
        sx = ((a + pl[1].cur[0]) >> 1) - FIELD(c, s16, 0x14);
        b = (q2 + q[6] + q[10] + q[14]) >> 2;
        avg[0][0] = a;
        avg[0][2] = b;
        sz = ((b + pl[1].cur[2]) >> 1) - FIELD(c, s16, 0x1C);
        }
        break;
    case 1: {
        s32 *q = D_803400A0;
        Player *pl = players;
        s32 q2;
        a = (q[16] + q[20] + q[24] + q[28]) >> 2;
        q2 = q[18];
        sx = ((a + pl[0].cur[0]) >> 1) - FIELD(c, s16, 0x14);
        b = (q2 + q[22] + q[26] + q[30]) >> 2;
        avg[1][0] = a;
        avg[1][2] = b;
        sz = ((b + pl[0].cur[2]) >> 1) - FIELD(c, s16, 0x1C);
        }
        break;
    }

    y = 0x32 - D_802E07A8[0];
    if (flag != 0) {
        s32 x = D_80340090[0];
        s32 z = D_80340090[2];
        x += (sx - x) >> 3;
        sx = x;
        z += (sz - z) >> 3;
        sz = z;
        D_80340090[0] = sx;
        D_80340090[2] = sz;
    } else {
        D_80340090[0] = sx;
        D_80340090[2] = sz;
    }

    v[0] = sx;
    v[1] = y;
    v[2] = sz;
    v[0] = v[0] / 10;
    v[1] = v[1] / 10;
    v[2] = v[2] / 10;
    ApplyMatrix(&m50, v, m50.t);
    MulMatrix2(&m50, &m70);
    SetRotMatrix(&m70);
    SetTransMatrix(&m50);

    if (STAGE_DECOR_ACTIVE()) {
        s32 *rec = (s32 *)stage_work;
        for (i = 0; i < D_80243A08; i++, rec += 12) {
            if (cnt[rec[0]] > 0) {
                if (rec[7] == 0) {
                    D_80243A18 = (s32)(D_8033FF90 + ot_active_buffer * 64);
                } else {
                    D_80243A18 = (s32)(D_80340010 + ot_active_buffer * 64);
                }
                D_80243A18 = D_80243A18 + 4;
                D_80243A18 = D_80243A18 + rec[6] * 4;
                vec_project_list(rec[4], 0x1F800000, buf, rec[5]);
                { s32 t; s32 a0 = rec[3]; s32 a1 = ot_active_buffer * 0xFA00; t = rec[1] * 4 + (s32)stage_packets; a1 += t;
                pk[0] = a0; pk[1] = a1; pk[2] = D_80243A18; pk[3] = rec[2];
                D_80243A24 = a0; D_80243A1C = a1; }
                func_801542A4(pk, D_80340130);
            }
        }
    }
#ifdef PORT_PS1
    flat_floor_draw();
#endif
    stage_extra_layer_draw(ot_active_buffer, &m50, &m70);
}

void stage_camera_smooth_set(void)
{
    D_80243A0C[0] = 0x14;
}

#ifdef C_EQUIVALENT
/* Scenery rendering: C equivalent of a routine written by hand in assembler. Converts a list of primitives (quads
   and triangles) into GPU packets, linked at the head of an ordering table entry. The vertices are already
   projected: a primitive gives them as byte indices of SXY words of the scratchpad (1F800000 + 4 * index). Only the
   tag and the vertices of a packet are written: colours, texture coordinates and set-up packets are prepared in the
   output buffer.
   arg: {primitive list, output buffer, address of the ordering table entry, number of primitives}.
   lim: screen bounds {x min << 16, x max << 16, y min << 16}.
   The first word of a primitive gives its type, hence its size in the list and in the output (also when it is not
   drawn). In the column of the indices, 5h = bits 16-23 of the word 5, 6l = bits 0-7 of the word 6.
     code      packet  list  output  screen test  indices of the vertices
     2C000709  FT4     0x20  0x28    yes          5h 6l 6h 7l
     2D010709  FT4     0x20  0x28    yes          6l 6h 7l 7h
     3D010A0C  GT4     0x2C  0x34    yes          9l 9h 10l 10h
     AD010709  FT4     0x20  0x40    no           6l 6h 7l 7h    set-up packets at +0x28 and +0x34
     BD010A0C  GT4     0x2C  0x4C    no           9l 9h 10l 10h  set-up packets at +0x34 and +0x40
     AC000709  FT4     0x20  0x40    no           5h 6l 6h 7l    set-up packets at +0x28 and +0x34
     35010809  GT3     0x24  0x28    no           7l 7h 8l
     25010607  FT3     0x1C  0x20    no           5l 5h 6l
     24000507  FT3     0x18  0x20    no           4h 5l 5h
   FFFFFF00 to FFFFFF07: primitives not drawn, skipped with their size. Any other code: the list does not advance.
   A back face (nclip <= 0) is not drawn. Screen test: at least one of the three vertices given to nclip must be
   inside the bounds. The GPU runs the set-up packet that follows the polygon in memory first, then the polygon, then
   the other set-up packet. */
/* end of a primitive */
#define DEC_NEXT() do { n--; if (n > 0) goto top; return; } while (0)
/* type test */
#define DEC_IS(c) (h == (c))
/* scratchpad vertex (SXY word, 1F800000 + 4 * index) designated by byte 0 or byte 2 of a word of the primitive */
#define DEC_OLO(w) (((w) << 2) & 0x3FC)
#define DEC_OHI(w) (((w) >> 14) & 0x3FC)
#define DEC_LO(w) (spad + DEC_OLO(w))
#define DEC_HI(w) (spad + DEC_OHI(w))
/* screen test of a vertex (SXY word): y >= ymin, then x = word << 16, x >= xmin and x <= xmax. DEC_ON: a vertex
   inside the screen jumps to yes; DEC_OFF (last vertex): a vertex outside the screen jumps to no */
#define DEC_ON(p, yes) \
    do { \
        v = *(s32 *)(p); \
        if (v >= ymin) { x = v << 16; \
            if (x >= xmin) { if (x <= xmax) goto yes; } } \
    } while (0)
#define DEC_OFF(p, no) \
    do { \
        v = *(s32 *)(p); \
        if (v < ymin) goto no; \
        x = v << 16; \
        if (x < xmin) goto no; \
        if (x > xmax) goto no; \
    } while (0)
/* a or b inside the screen: go on to yes; d outside the screen: the primitive is skipped (no); else continue */
#define DEC_CLIP3(pa, pb, pd, yes, no) \
    do { DEC_ON(pa, yes); DEC_ON(pb, yes); DEC_OFF(pd, no); yes:; } while (0)
/* vertices a, b, d into SXY0-2 */
#define DEC_LOAD3(a, b, d) \
    do { gte_lwc2(GTE_SXY0, a, 0); gte_lwc2(GTE_SXY1, b, 0); gte_lwc2(GTE_SXY2, d, 0); } while (0)
/* nclip of the vertices a, b, d (mac0 > 0: front face); the fourth vertex (c) is read while the command runs. The
   three forms differ only by the place of the nop. mfc2 gives its value one instruction later. */
#define DEC_NCLIP4(a, b, cexpr, d) \
    do { DEC_LOAD3(a, b, d); pc = (cexpr); gte_nclip(); gte_nop(); vc = *(u32 *)pc; gte_mfc2(mac0, GTE_MAC0); } while (0)
#define DEC_NCLIP4_NAL(a, b, off, d) \
    do { DEC_LOAD3(a, b, d); o = (off); gte_nclip(); gte_nop(); pc = spad + o; vc = *(u32 *)pc; gte_mfc2(mac0, GTE_MAC0); } while (0)
#define DEC_NCLIP4_ANL(a, b, off, d) \
    do { DEC_LOAD3(a, b, d); o = (off); gte_nclip(); pc = spad + o; gte_nop(); vc = *(u32 *)pc; gte_mfc2(mac0, GTE_MAC0); } while (0)
/* packet of len words (in the top byte) linked at the head of the ordering table entry */
#define DEC_LINK(p, len) \
    do { head = *ot; DEC_LINKH(p, len); } while (0)
/* same with the head already read */
#define DEC_LINKH(p, len) \
    do { lnk = (u32)(p) & mask; tv = (head & mask) | (len); *ot = lnk; (p)[0] = tv; } while (0)

void func_801542A4(void *arg, void *lim)
{
    u32 *pk = arg;
    s32 xmin = ((s32 *)lim)[0];
    s32 xmax = ((s32 *)lim)[1];
    s32 ymin = ((s32 *)lim)[2];
    u32 *out = (u32 *)pk[1];
    u32 *ot = (u32 *)pk[2];
    s32 n = pk[3];
    u32 *src = (u32 *)pk[0];
    u8 *spad;
    u32 mask;
    u32 h, w1, w2, w3, head, vc, tag, tag2;
    u8 *pa, *pb, *pc, *pd;
    s32 mac0, v, x, face;
    u32 o, lnk, tv;

    spad = (u8 *)0x1F800000;
    mask = 0xFFFFFF;
top:
    h = src[0];
    if (DEC_IS(0x2C000709)) {
        /* POLY_FT4: textured quad, with screen test on the vertices a, b, d (eight words of the list) */
        w1 = src[5]; w2 = src[6]; w3 = src[7];
        pa = DEC_HI(w1); pb = DEC_LO(w2); pd = DEC_LO(w3);
        o = w2 >> 14;
        DEC_CLIP3(pa, pb, pd, vis_2c, adv_2c);
        DEC_NCLIP4(pa, pb, (o & 0x3FC) + spad, pd);
        head = *ot;
        /* Bug of the arcade program, kept: the face test reads the address of the vertex a in the scratchpad (always
           > 0) instead of MAC0, so this type is never rejected as a back face. */
        face = (s32)pa;
        if (face > 0) {
            lnk = (u32)out & mask;
            out[0] = (head & mask) | 0x09000000;
            gte_swc2(GTE_SXY0, out, 8);
            gte_swc2(GTE_SXY1, out, 16);
            out[6] = vc;
            gte_swc2(GTE_SXY2, out, 32);
            *ot = lnk;
        }
    adv_2c:
        src += 8;
        out += 10;
        DEC_NEXT();
    } else if (DEC_IS(0x2D010709)) {
        /* same, indices from word 6 */
        w1 = src[6]; w2 = src[7];
        pa = DEC_LO(w1); pb = DEC_HI(w1); pd = DEC_HI(w2);
        DEC_CLIP3(pa, pb, pd, vis_2d, adv_2d);
        DEC_NCLIP4_NAL(pa, pb, DEC_OLO(w2), pd);
        head = *ot;
        if (mac0 > 0) {
            lnk = (u32)out & mask;
            out[0] = (head & mask) | 0x09000000;
            gte_swc2(GTE_SXY0, out, 8);
            gte_swc2(GTE_SXY1, out, 16);
            out[6] = vc;
            gte_swc2(GTE_SXY2, out, 32);
            *ot = lnk;
        }
    adv_2d:
        src += 8;
        out += 10;
        DEC_NEXT();
    } else if (DEC_IS(0x3D010A0C)) {
        /* POLY_GT4: shaded textured quad, with screen test (eleven words of the list, 13 words of the packet) */
        w1 = src[9]; w2 = src[10];
        pa = DEC_LO(w1); pb = DEC_HI(w1); pd = DEC_LO(w2);
        DEC_CLIP3(pa, pb, pd, vis_3d, adv_3d);
        DEC_NCLIP4_ANL(pa, pb, DEC_OHI(w2), pd);
        head = *ot;
        if (mac0 > 0) {
            lnk = (u32)out & mask;
            out[0] = (head & mask) | 0x0C000000;
            gte_swc2(GTE_SXY0, out, 8);
            gte_swc2(GTE_SXY1, out, 20);
            gte_swc2(GTE_SXY2, out, 32);
            out[11] = vc;
            *ot = lnk;
        }
    adv_3d:
        src += 11;
        out += 13;
        DEC_NEXT();
    } else if (DEC_IS(0xAD010709)) {
        /* POLY_FT4 between two setup packets of 2 words (+0x28 and +0x34), without screen test; GPU execution
           order: setup +0x28, polygon, setup +0x34 */
        w1 = src[6]; w2 = src[7];
        pa = DEC_LO(w1); pb = DEC_HI(w1); pd = DEC_HI(w2);
        DEC_NCLIP4_ANL(pa, pb, DEC_OLO(w2), pd);
        tag = 0x09000000;
        if (mac0 > 0) {
            tag2 = 0x02000000;
            DEC_LINK(out + 13, tag2);
            DEC_LINK(out, tag);
            gte_swc2(GTE_SXY0, out, 8);
            gte_swc2(GTE_SXY1, out, 16);
            out[6] = vc;
            gte_swc2(GTE_SXY2, out, 32);
            DEC_LINK(out + 10, tag2);
        }
        src += 8;
        out += 16;
        DEC_NEXT();
    } else if (DEC_IS(0xBD010A0C)) {
        /* POLY_GT4 between two setup packets (+0x34 and +0x40), without screen test */
        w1 = src[9]; w2 = src[10];
        pa = DEC_LO(w1); pb = DEC_HI(w1); pd = DEC_HI(w2);
        DEC_NCLIP4_ANL(pa, pb, DEC_OLO(w2), pd);
        tag = 0x0C000000;
        if (mac0 > 0) {
            tag2 = 0x02000000;
            DEC_LINK(out + 16, tag2);
            DEC_LINK(out, tag);
            gte_swc2(GTE_SXY0, out, 8);
            gte_swc2(GTE_SXY1, out, 20);
            out[8] = vc;
            gte_swc2(GTE_SXY2, out, 44);
            DEC_LINK(out + 13, tag2);
        }
        src += 11;
        out += 19;
        DEC_NEXT();
    } else if (DEC_IS(0x35010809)) {
        /* POLY_GT3: shaded textured triangle, without screen test */
        w1 = src[7]; w2 = src[8];
        pa = DEC_LO(w1); pb = DEC_HI(w1); pc = DEC_LO(w2);
        DEC_LOAD3(pa, pb, pc);
        tag = 0x09000000;
        gte_nop();
        gte_nclip();
        gte_nop();
        gte_nop();
        gte_nop();
        gte_mfc2(mac0, GTE_MAC0);
        head = *ot;
        if (mac0 > 0) {
            lnk = (u32)out & mask;
            out[0] = (head & mask) | tag;
            gte_swc2(GTE_SXY0, out, 8);
            gte_swc2(GTE_SXY1, out, 20);
            gte_swc2(GTE_SXY2, out, 32);
            *ot = lnk;
        }
        src += 9;
        out += 10;
        DEC_NEXT();
    } else if (DEC_IS(0x25010607)) {
        /* POLY_FT3: textured triangle, without screen test */
        w1 = src[5]; w2 = src[6];
        pa = DEC_LO(w1); pb = DEC_HI(w1); pc = DEC_LO(w2);
        DEC_LOAD3(pa, pb, pc);
        tag = 0x07000000;
        gte_nop();
        gte_nclip();
        gte_mfc2(mac0, GTE_MAC0);
        head = *ot;
        if (mac0 > 0) {
            lnk = (u32)out & mask;
            out[0] = (head & mask) | tag;
            gte_swc2(GTE_SXY0, out, 8);
            gte_swc2(GTE_SXY1, out, 16);
            gte_swc2(GTE_SXY2, out, 24);
            *ot = lnk;
        }
        src += 7;
        out += 8;
        DEC_NEXT();
    } else if (DEC_IS(0xAC000709)) {
        /* like 2C000709 without screen test, between two set-up packets (+0x28 and +0x34) */
        w1 = src[5]; w2 = src[6]; w3 = src[7];
        pa = DEC_HI(w1); pb = DEC_LO(w2); pd = DEC_LO(w3);
        DEC_LOAD3(pa, pb, pd);
        tag2 = 0x02000000;
        o = DEC_OHI(w2);
        gte_nclip();
        pc = spad + o;
        gte_nop();
        vc = *(u32 *)pc;
        gte_mfc2(mac0, GTE_MAC0);
        head = *ot;
        if (mac0 > 0) {
            tag = 0x09000000;
            DEC_LINKH(out + 13, tag2);
            DEC_LINK(out, tag);
            gte_swc2(GTE_SXY0, out, 8);
            gte_swc2(GTE_SXY1, out, 16);
            out[6] = vc;
            gte_swc2(GTE_SXY2, out, 32);
            DEC_LINK(out + 10, tag2);
        }
        src += 8;
        out += 16;
        DEC_NEXT();
    } else if (DEC_IS(0x24000507)) {
        /* POLY_FT3 (six words of the list) */
        w1 = src[4]; w2 = src[5];
        pa = DEC_HI(w1); pb = DEC_LO(w2); pc = DEC_HI(w2);
        DEC_LOAD3(pa, pb, pc);
        tag = 0x07000000;
        gte_nop();
        gte_nclip();
        src += 6;
        gte_nop();
        gte_nop();
        gte_mfc2(mac0, GTE_MAC0);
        head = *ot;
        if (mac0 > 0) {
            lnk = (u32)out & mask;
            out[0] = (head & mask) | tag;
            gte_swc2(GTE_SXY0, out, 8);
            gte_swc2(GTE_SXY1, out, 16);
            gte_swc2(GTE_SXY2, out, 24);
            *ot = lnk;
        }
        out += 8;
        DEC_NEXT();
    } else if (DEC_IS(0xFFFFFF03)) {
        /* primitives not drawn, skipped with the size of 2C000709, 2D010709, 3D010A0C, AD010709, BD010A0C, 35010809,
           25010607 and AC000709, in this order */
        src += 8; out += 10;
        DEC_NEXT();
    } else if (DEC_IS(0xFFFFFF00)) {
        src += 8; out += 10;
        DEC_NEXT();
    } else if (DEC_IS(0xFFFFFF01)) {
        src += 11; out += 13;
        DEC_NEXT();
    } else if (DEC_IS(0xFFFFFF04)) {
        src += 8; out += 16;
        DEC_NEXT();
    } else if (DEC_IS(0xFFFFFF02)) {
        src += 11; out += 19;
        DEC_NEXT();
    } else if (DEC_IS(0xFFFFFF06)) {
        src += 9; out += 10;
        DEC_NEXT();
    } else if (DEC_IS(0xFFFFFF05)) {
        src += 7; out += 8;
        DEC_NEXT();
    } else if (DEC_IS(0xFFFFFF07)) {
        src += 8; out += 16;
        DEC_NEXT();
    }
    /* other code: neither src nor out advances (the same primitive is read again at the next iteration) */
    n--;
    if (n > 0)
        goto top;
}

#undef DEC_NEXT
#undef DEC_IS
#undef DEC_OLO
#undef DEC_OHI
#undef DEC_LO
#undef DEC_HI
#undef DEC_ON
#undef DEC_OFF
#undef DEC_CLIP3
#undef DEC_LOAD3
#undef DEC_NCLIP4
#undef DEC_NCLIP4_NAL
#undef DEC_NCLIP4_ANL
#undef DEC_LINK
#else
INCLUDE_ASM(func_801542A4);
#endif

#ifdef C_EQUIVALENT
/* C equivalent of a routine written by hand in assembler. Links a GPU packet of 9 words (b) into the ordering table
   c: depth = bits 21-30 of the first word of a, shifted by the high half of the word d+0xC if its bit 0x20 is set
   (never below 0); the four vertices come from the scratchpad (1F800000-1F80000C). */
void func_80154B34(void *a, void *b, s32 c, void *d)
{
    u32 *prim = b;
    u32 *pad = (u32 *)0x1F800000;
    u32 *ot;
    u32 v0, v1, v2, v3, link;
    s32 z = (*(u32 *)a >> 21) & 0x3FF;
    s32 f = ((s32 *)d)[3];

    if ((f & 0x20) == 0x20)
    {
        z += f >> 16;
        if (z < 0)
        {
            z = 0;
        }
    }
    ot = (u32 *)(c + z * 4);
    v0 = pad[0];
    v1 = pad[1];
    v2 = pad[2];
    v3 = pad[3];
    link = *ot;
    prim[2] = v0;
    prim[4] = v1;
    prim[6] = v2;
    prim[8] = v3;
    prim[0] = (link & 0xFFFFFF) | 0x09000000;
    *ot = (u32)prim & 0xFFFFFF;
}
#else
INCLUDE_ASM(func_80154B34);
#endif

s32 stage_cell_distance(s32 *tab, s32 x0, s32 y0, s32 x, s32 y);

void stage_tiles_visible(s32 unused, s32 w, s32 ang, s32 x, s32 z, s32 scale, s32 *grid)
{
    s32 i;
    s32 j;
    s32 k;
    s32 m;
    s32 c;
    s32 bx;
    s32 bz;
    s32 a;
    s32 dx;
    s32 dy;
    s32 px;
    s32 py;
    s32 lx;
    s32 ly;
    s32 cx;
    s32 cy;
    s32 ex;
    s32 ey;
    s32 best;
    s32 r;
    s32 *p;

    c = scale * 14 / 20;
    ang = -ang;
    bx = -scale * 8;
    bz = bx;
    for (best = 255; best >= 0; best--)
        grid[best] = 0;

    if (x < -scale * 7)
        x = -scale * 8;
    if (x >= scale * 7)
        x = scale * 8 - 1;
    if (z < -scale * 7)
        z = -scale * 8;
    if (z >= scale * 7)
        z = scale * 8 - 1;

    a = ang - w / 2;
    a &= 0xFFF;
    dy = c * sin_table[a];
    i = c * sin_table[a + 0x400];
    px = x - bz;
    py = z - bx;
    dx = dy >> 15;
    dy = i >> 15;
    for (;;) {
        lx = px / scale;
        ly = py / scale;
        if ((u32)lx >= 0x10 || (u32)ly >= 0x10)
            break;
        px += dx;
        cx = lx;
        cy = ly;
        grid[((s16 *)stage_cell_index_table_maybe)[ly * 16 + lx]] = 1;
        py += dy;
    }

    a = ang + w / 2;
    a &= 0xFFF;
    w = c * sin_table[a];
    dy = c * sin_table[a + 0x400];
    px = x - bz;
    py = z - bx;
    dx = w >> 15;
    dy >>= 15;
    for (;;) {
        lx = px / scale;
        ly = py / scale;
        if ((u32)lx >= 0x10 || (u32)ly >= 0x10)
            break;
        px += dx;
        py += dy;
        ex = lx;
        grid[((s16 *)stage_cell_index_table_maybe)[ly * 16 + lx]] = 1;
        ey = ly;
    }

    while (1) {
        if (cy == 15 && cx < 15) {
            cx++;
            *(s32 *)(((cx + 0xF0) << 2) + (s32)grid) = 1;
            if (cx == ex && ey == cy)
                break;
        }
        if (cx == 15 && cy > 0) {
            cy--;
            *(s32 *)(((cy * 16 + 15) << 2) + (s32)grid) = 1;
            if (ex == cx && cy == ey)
                break;
        }
        if (cy == 0 && cx > 0) {
            cx--;
            *(s32 *)((cx << 2) + (s32)grid) = 1;
            if (cx == ex && ey == cy)
                break;
        }
        if (cx == 0 && cy < 15) {
            cy++;
            *(s32 *)((cy << 6) + (s32)grid) = 1;
            if (ex == cx && cy == ey)
                break;
        }
    }

    for (best = 0; best < 16; best++) {
        for (r = 0; r < 16; r++) {
            if (grid[best * 16 + r] != 0) {
                for (k = 15; r < k; k--) {
                    if (grid[best * 16 + k] != 0) {
                        for (m = r; m < k; m++)
                            grid[best * 16 + m] = 1;
                    }
                }
            }
        }
    }

    lx = (x - bz) / scale;
    ly = (z - bx) / scale;
    best = 0x7FFF;
    grid[ly * 16 + lx] = -2;
    r = stage_cell_distance(grid, lx, ly, 7, 7);
    if (r < best)
        best = r;
    r = stage_cell_distance(grid, lx, ly, 7, 8);
    if (r < best)
        best = r;
    r = stage_cell_distance(grid, lx, ly, 8, 7);
    if (r < best)
        best = r;
    r = stage_cell_distance(grid, lx, ly, 8, 8);
    if (r < best)
        best = r;

    for (r = 0; r < 16; r++) {
        for (k = 0; k < 16; k++) {
            p = (s32 *)(((r * 16 + k) << 2) + (s32)grid);
            if (*p != 0) {
                if (best >= stage_cell_distance(grid, lx, ly, k, r))
                    *p = 0;
            }
        }
    }
}

void stage_cell_offsets_init(s32 n)
{
    s32 i;
    s32 x;

    for (i = 0; i < 0x100; i++) {
        x = i & 0xF;
        if (x < 8) {
            ((s32 *)D_80340140)[i] = -((7 - x) * n + n / 2) >> 8;
        } else {
            ((s32 *)D_80340140)[i] = ((x - 8) * n + n / 2) >> 8;
        }
        if (i < 0x80) {
            ((s32 *)D_80340540)[i] = -((7 - ((i >> 4) & 0xF)) * n + n / 2) >> 8;
        } else {
            ((s32 *)D_80340540)[i] = ((((i >> 4) & 0xF) - 8) * n + n / 2) >> 8;
        }
    }
}

s32 stage_cell_distance(s32 *tab, s32 x0, s32 y0, s32 x, s32 y)
{
    s32 dy;
    s32 dx;

    if (tab[y * 16 + x] == 0)
        return 0x7FFF;
    dx = x - x0;
    dy = y - y0;
    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;
    return dx + dy;
}

s16 vec_atan2(s32, s32);
s32 round_phase_get(s32, s32, s32, s32);

s32 stage_axis_step(void)
{
    u8 *q = stage_camera;
    s32 idx;
    s32 x, y, a1, a2, a3, n, ang, d1, r2, m;
    u16 ang2;
    s16 d, r;
    s32 f;
    s32 t;
    s32 u;

    x = camera_ahead_x;
    y = camera_ahead_z;
    D_802439F0 = x;
    D_802439F4 = y;
    f = (s16)vec_atan2(x - FIELD(q, s32, 0x14), y - FIELD(q, s32, 0x1C));

    a3 = FIELD(q, s32, 0x4) & 0xFFF;
    idx = (-a3) & 0xFFF;
    {
        s16 *tab = sin_table;
        s16 *p1 = &tab[idx];
        s16 *p2;
        idx = idx + 0x400;
        p2 = &tab[idx];
        n = *(s32 *)stage_cam_yaw;
        a1 = *p1;
        a2 = *p2;
        u = FIELD(q, s32, 0x14);
    }
    ang = (f - 0x400) & 0xFFF;

    *(s32 *)stage_cam_yaw = a3;
    n &= 0xFFF;
    camera_ahead_x = a1;
    a1 += u;
    *(volatile s32 *)D_802439E8 = n;
    t = *(volatile s32 *)(q + 0x1C);
    camera_ahead_z = a2;
    camera_ahead_x = a1;
    a2 += t;
    camera_ahead_z = a2;
    ang2 = ang;

    if (round_phase_get(t, a1, a2, a3) == 0)
        return 0;

    d1 = (((u16 *)D_802439E8)[0] << 4) - (((u16 *)stage_cam_yaw)[0] << 4);
    d = d1;
    if (d < 0)
        d = -d;
    if (d >= 0x11)
        return 0;

    r2 = (ang << 4) - (((u16 *)stage_cam_yaw)[0] << 4);
    r = r2;
    if (r >= 0) {
        d = r / 24;
        if (d >= 0xAB)
            d = 0xAA;
        return d & 0xFFF;
    }

    m = (*(s32 *)stage_cam_yaw - ang2) << 4;
    m = (s32)(m & 0xFFFF) / 24;
    if (m >= 0xAB)
        m = 0xAA;
    return (-m) & 0xFFF;
}

s32 vec_atan_angle(s32 a, s32 b)
{
    s16 v = vec_atan2(a, b);
    return (v - 0x400) & 0xFFF;
}

s16 vec_atan2(s32, s32);
s32 vec_length_by_angle(s32, s32, s32);

void vec_dir_angles(s32 a0, s32 a1, s32 a2, u16 *a3)
{
    s16 a;
    s32 b;
    s32 t;
    u16 u;

    a = vec_atan2(a0, a2);
    t = (a - 0x400) & 0xFFF;
    a3[1] = t;
    b = vec_atan2(a1, vec_length_by_angle(a0, a2, t));
    u = (b - 0x400) & 0xFFF;
    a3[0] = u;
}

s32 vec_length_by_angle(s32 x, s32 y, s32 a)
{
    s32 ax;
    s32 ay;
    s32 r;
    s32 i;

    ax = x;
    ay = y;
    i = a & 0xFFF;
    if (x < 0)
        ax = -x;
    if (y < 0)
        ay = -y;
    if (ay < ax) {
        s16 d;
        d = sin_table[i];
        d <<= 3;
        if (d == 0)
            d = 1;
        r = (x << 16) / d;
    } else {
        s16 d;
        d = sin_table[i + 0x400];
        d <<= 3;
        if (d == 0)
            d = 1;
        r = (y << 16) / d;
    }
    return (r >> 1) < 0 ? -(r >> 1) : (r >> 1);
}

void vec_offset_by_angle(s32 arg0, s32 arg1, s32 *arg2, s32 *arg3)
{
    s32 temp_a0;
    s32 t1;
    s32 p1;
    s32 l1;
    s32 r1;
    s32 r2;
    s32 p2;

    temp_a0 = -arg0 & 0xFFF;
    l1 = *(s16 *)(temp_a0 * 2 + (u32)sin_table);
    p1 = arg1 * l1;
    t1 = temp_a0 + 0x400;
    p2 = arg1 * *(s16 *)(t1 * 2 + (u32)sin_table);
    r1 = p1 >> 12;
    *arg2 = r1;
    r2 = p2 >> 12;
    *arg3 = r2;
}

void fx_ground_slide(FxMotion *p)
{
    s32 i;
    s32 j;
    s32 a;
    s32 b;

    i = (-AS(s16, p->yaw)) & 0xFFF;
    a = p->speed * sin_table[i];
    j = i + 0x400;
    b = (FIELD(p, s32, 0x8) << 16 >> 16) * sin_table[j];
    FIELD(p, s32, 0xC) = a;
    FIELD(p, s32, 0x14) = b;
}

void fx_random_direction(FxMotion *p)
{
    s32 a1;
    s32 ix;
    s32 iz;
    s32 c;
    s32 s;
    s32 t;
    s32 r1;
    s32 r2;

    do {
        a1 = p->speed;
        ix = (-AS(s16, p->pitch)) & 0xFFF;
        c = a1 * sin_table[ix + 0x400];
        s = a1 * sin_table[ix];
        iz = (-AS(s16, p->yaw)) & 0xFFF;
        t = c >> 12;
        r1 = t * sin_table[iz];
        r2 = t * sin_table[iz + 0x400];
        FIELD(p, s32, 0x10) = s;
        FIELD(p, s32, 0xC) = r1;
        FIELD(p, s32, 0x14) = r2;
    } while (0);
}

void *OpenTIM(void *);
void *ReadTIM(void *);
void LoadImage(void *, void *);
void DrawSync(s32);

#ifdef PORT_PS1
/* Page 14 (896,0) is the fire of character 0x14 (fx types 6 and 11, its only users). In combat the 1 MiB atlas
 * keeps the shared hit sheets 0 and 2 there: the fire goes to (384,0), outside the 368-wide framebuffers, and
 * only when that character takes part and once that mode is active (port_display_sync calls back). */
int fx_fire_page_needed(void)
{
    s32 *sel = (s32 *)char_select;

    s32 i;

    for (i = 0; i < 4; i++)
        if (sel[i] == 0x14 || sel[i] == PORT_CHAR_GON)
            return 1;
    return 0;
}
#endif

s32 vram_tim_list_load(void *a0)
{
    struct {
        u32 mode;
        s16 *crect;
        void *caddr;
        void *prect;
        void *paddr;
    } t;
    u8 *p;
    s32 n;

    p = a0;
    n = 0;
    for (;;) {
        if (*(u32 *)p != 0x10)
            return n;
        if (OpenTIM(p) != (void *)-1) {
            ReadTIM(&t);
            if (t.mode & 8) {
                if (stage_id != 6) {
                    LoadImage(t.crect, t.caddr);
                    DrawSync(0);
                } else if (t.crect[0] != 0x200 || t.crect[1] != 0x15E) {
                    LoadImage(t.crect, t.caddr);
                    DrawSync(0);
                }
#ifdef PORT_PS1
                if (((s16 *)t.prect)[0] == 0x380 && port_vram_combat()) {
                    if (fx_fire_page_needed() && port_display_is_368()) {
                        ((s16 *)t.prect)[0] = 0x180;
                    } else {
                        ((s16 *)t.prect)[2] = 0;
                    }
                }
                if (((s16 *)t.prect)[2] != 0)
#endif
                LoadImage(t.prect, t.paddr);
                DrawSync(0);
                p += 8;
                p += ((*(u32 *)p) >> 2) << 2;
                p += ((*(u32 *)p) >> 2) << 2;
            }
        }
        n++;
    }
}

void SetRotMatrix(void *);
void ApplyRotMatrix(void *, void *);
void hit_light_set(s32 *, u8 *);

void fx_special_fire_maybe(Player *p)
{
    s32 buf[8];
    s32 flag = 0;
    s32 i;
    s32 *q;
    FxObj *e;

    if ((p->slot == 0 && D_80243A60 != 0) ||
        (p->slot != 0 && D_80243A5C != 0))
        flag = 1;
    SetRotMatrix((u8 *)p + 0xB18);
    for (i = 0; i < 2; i++) {
        q = &buf[i * 4];
#ifdef PORT_PS1
        if (p->character == PORT_CHAR_GON) {
            static const s16 mouth[2][4] = {{300, 0, 50}, {800, 0, 50}};
            ApplyRotMatrix((void *)mouth[i], q);
        } else
#endif
        ApplyRotMatrix(D_8019C874 + ((p->slot * 2 + i) * 8), q);
        q[0] += p->bones[2].world.t[0];
        q[1] += p->bones[2].world.t[1];
        q[2] += p->bones[2].world.t[2];
    }
    e = fx_alloc();
    if (e != (void *)-1) {
        e->type = (flag != 0) ? 8 : 6;
#ifdef PORT_PS1
        e->link = p->character == PORT_CHAR_GON;    /* a single ball that flies straight */
        if (e->link)
            e->type = 6;
#endif
        if (p->slot == 0)
            e->flags |= 8;
        else
            e->flags |= 4;
        e->motion.pos.x = buf[0];
        e->motion.pos.y = buf[1];
        e->motion.pos.z = buf[2];
        e = (u8 *)e + 0x14;
        vec_dir_angles(buf[4] - buf[0], buf[5] - buf[1], buf[6] - buf[2], e);
    }
    hit_light_set(buf, fx_fire_light_maybe);
}

void vec_dir_angles(s32, s32, s32, u16 *);
FxObj *fx_alloc(void);
void SetRotMatrix(void *);
void ApplyRotMatrix(void *, void *);

typedef struct V4_80155A98 {
    s32 x, y, z, w;
} V4_80155A98;

s32 fx_special_25(Player *p)
{
    V4_80155A98 v[2];
    s32 i;
    u8 *m;
    FxObj *f;
    V4_80155A98 *q;
#ifdef PORT_PS1
    static const s16 behind[2][4] = {{0, 200}, {0, 600}};
    s32 b = p->character == PORT_CHAR_GON && p->move->active_start == 26 ? 11 : 2;

    SetRotMatrix((u8 *)&p->bones[b].world);
    i = 0;
    m = b == 2 ? D_8019C894 : (u8 *)behind;
#else
    enum { b = 2 };

    SetRotMatrix((u8 *)p + 0xB18);
    i = 0;
    m = D_8019C894;
#endif
loop:
    q = &v[i];
    ApplyRotMatrix(m, q);
    q->x += p->bones[b].world.t[0];
    q->y += p->bones[b].world.t[1];
    q->z += p->bones[b].world.t[2];
    m += 8;
    if (++i < 2)
        goto loop;

    f = fx_alloc();
    if (f != (FxObj *)-1) {
        f->type = 0xA;
        if (p->slot == 0)
            f->flags |= 8;
        else
            f->flags |= 4;
#ifdef PORT_PS1
        f->link = PORT_IS_GUEST(p->character);      /* the cloud of the guest characters */
#endif
        f->motion.pos.x = v[0].x;
        f->motion.pos.y = v[0].y;
        f->motion.pos.z = v[0].z;
        vec_dir_angles(v[1].x - v[0].x, v[1].y - v[0].y, v[1].z - v[0].z, (u16 *)&f->motion);
    }
}

s32 replay_fighter_active_sync_maybe(Player *, s16);

void fighter_active_limbs_update(void)
{
    s32 vals[4];
    s32 i;
    s32 j;
    s32 t;
    u8 *tab;
    s32 *out;
    Player *p;
    Move *m;
    s32 *o;
    s32 *v;
    s32 one;
    u32 hi;

    i = 0;
    tab = D_80022E88;
    out = &D_80243A48;
    D_80243A48 = 0;
    D_80243A4C = 0;
    do {
        p = &players[i];
        m = p->move;
        if (replay_fighter_active_sync_maybe(p, p->unk_14A) != 0) {
            if ((m->limbs[0] + m->limbs[1] + m->limbs[2] + m->limbs[3]) == 0) {
                *out |= 0x440;
            } else if (!(p->anim_frame > m->active_end)) {
                vals[0] = m->limbs[0];
                vals[1] = m->limbs[1];
                vals[2] = m->limbs[2];
                vals[3] = m->limbs[3];
                j = 0;
                o = out;
                one = 1;
                hi = 0x80000000;
                v = vals;
                do {
                    t = *(s32 *)(((*v << 3) | 4) + (u32)tab);
                    if (t != 0) {
                        *o = *o | (one << t) | hi;
                    }
                    j++;
                    v++;
                } while (j < 4);
            }
        }
        out++;
        i++;
    } while (i < 2);
}

void fx_type0_update(void *p);
void fx_type1_update(void *p);
void fx_type2_update(void *p);
void fx_type3_update(void *p);
void fx_type4_update(void *p);
void fx_type5_update(void *p);
void fx_type6_update_maybe(void *p);
void fx_type7_update(void *p);
void fx_type9_update(void *p);
void fx_type10_update(void *p);
void fx_type11_update(void *p);
void fx_type12_update(void *p);
void fx_type13_update(void *p);
void fx_type15_update(void *p);
void fx_type18_update(void *p);
void fx_type19_update(void *p);
void fx_type20_update(void *p);
void fx_type21_update(void *p);
void fx_type22_update(void *p);
void fighter_active_limbs_update(void);
void fx_pool_init(void);
void fx_spawn_type15_timed(s32 arg0);
void fx_spawn_type18_chain(void);
s32 fx_spawn_type3(s32);
void func_80154B34(void *a, void *b, s32 c, void *d);
FxObj *fx_alloc(void);
s32 GsGetActiveBuff(void);
void RotMatrix(void *, void *);
void SetRotMatrix(void *);
void SetTransMatrix(void *);
void ApplyMatrix(void *, void *, void *);
void RotTransPersN(void *, void *, void *, void *, void *, s32);

typedef struct {
    s16 m[9];
    s32 t[3];
} Mat_80155D34;

void fx_update_draw(s32 arg0)
{
  s16 sp18[4];
  s16 sp20[4];
  FxObj *new_var2;
  Mat_80155D34 mat;
  Mat_80155D34 mat2;
  u16 sp68[4];
  s16 sp70[4];
  s16 sp78[4];
  s32 s6;
  s32 other;
  FxObj *s3;
  FxObj *s1;
  u8 *new_var;
  u8 *cam;
  FxObj *src;
  FxObj *dst;
  s32 r;
  s32 n;
  s6 = ((s32 *) ot_current)[1];
#ifdef PORT_PS1
  p2_fx_capsule_count_maybe[0] = ot_active_buffer;
#else
  p2_fx_capsule_count_maybe[0] = GsGetActiveBuff();
#endif
  other = p2_fx_capsule_count_maybe[0];
  other = (other + 1) & 1;
  p1_fx_capsule_count = 0;
  fx_frame_counter_maybe = 0;
  D_80243A64[0] = 0;
  if (arg0 != 0)
  {
    D_80243A60 = 0;
    D_80243A5C = 0;
    D_802431E0++;
    fighter_active_limbs_update();
    if (stage_id == 2)
    {
      s32 b;
      s32 k;
      FxObj *e;
      b = D_80243A42[0];
      D_80243A44[0]++;
      if ((b != 0) || (((s16) D_80243A44[0]) >= 10))
      {
        D_80243A44[0] = 0;
        if (D_80243A40 < 0x50)
        {
          k = (b != 0) ? (0xF) : (1);
          if ((*((s16 *) D_8024356A)) == 7)
          {
            k = k << 1;
          }
          if (k > 0)
          {
            do
            {
              e = fx_alloc();
              if (e == ((u8 *) (-1)))
              {
                break;
              }
              k--;
              e->type = 0xF;
              e->counter = b;
            }
            while (k > 0);
          }
        }
      }
      D_80243A42[0] = 0;
    }
  }
  if (D_80243A3C == 0)
  {
    if (((u32) (round_kind - 5)) < 5U)
    {
      fx_pool_init();
      D_80243A38 = 0;
      D_80243A3C = 0;
      fx_frame_counter_maybe = 0;
      p1_fx_capsule_count = 0;
      D_80243A5C = 0;
      D_80243A60 = 0;
      D_80243A58[0] = 0;
      D_80243A48 = 0;
      D_80243A4C = 0;
      if ((*((s16 *) D_8024356A)) != 7)
      {
        fx_spawn_type3(6);
        fx_spawn_type3(0xA);
        fx_spawn_type3(0xE);
        fx_spawn_type3(0x11);
        fx_spawn_type3(0x8006);
        fx_spawn_type3(0x800A);
        fx_spawn_type3(0x800E);
        fx_spawn_type3(0x8011);
      }
      if (stage_id == 2)
      {
        fx_spawn_type15_timed(1);
      }
      if (STAGE_SELECTOR() == 0xE)
      {
        fx_spawn_type18_chain();
      }
      D_80243A3C++;
    }
  }
  cam = stage_camera;
  sp18[0] = (FIELD(cam, u16, 0)) & 0xFFF;
  sp18[1] = (FIELD(cam, u16, 4)) & 0xFFF;
  sp18[2] = (FIELD(cam, u16, 8)) & 0xFFF;
  RotMatrix(sp18, &mat);
  sp20[0] = 0;
  sp20[1] = 0;
  sp20[2] = 0;
  RotMatrix(sp20, &mat2);
  s3 = D_80243A34;
  mat.m[3] = (s16) (((((s32) mat.m[3]) * 10) << D_802438B0[0]) >> 4);
  mat.m[4] = (s16) (((((s32) mat.m[4]) * 10) << D_802438B0[0]) >> 4);
  new_var = (u8 *) cam;
  mat.m[5] = (s16) (((((s32) mat.m[5]) * 10) << D_802438B0[0]) >> 4);
  mat2.m[3] = (s16) (((((s32) mat2.m[3]) * 10) << D_802438B0[0]) >> 4);
  mat2.m[4] = (s16) (((((s32) mat2.m[4]) * 10) << D_802438B0[0]) >> 4);
  mat2.m[5] = (s16) (((((s32) mat2.m[5]) * 10) << D_802438B0[0]) >> 4);
  next:
  s1 = s3;

  if (s1 == ((FxObj *) (&fx_active_list)))
  {
    goto end;
  }
  s3 = s1->next;
  if (arg0 != 0)
  {
    switch (s1->type)
    {
      case 0:
        fx_type0_update(s1);
        break;

      case 1:
        fx_type1_update(s1);
        break;

      case 2:
        fx_type2_update(s1);
        break;

      case 3:
        fx_type3_update(s1);
        break;

      case 4:
        fx_type4_update(s1);
        break;

      case 5:
        fx_type5_update(s1);
        break;

      case 6:
        fx_type6_update_maybe(s1);
        break;

      case 7:

      case 8:
        fx_type7_update(s1);
        break;

      case 9:
        fx_type9_update(s1);
        break;

      case 10:
        fx_type10_update(s1);
        break;

      case 11:
        fx_type11_update(s1);
        break;

      case 12:
        fx_type12_update(s1);
        break;

      case 13:
        fx_type13_update(s1);
        break;

      case 15:
        fx_type15_update(s1);
        break;

      case 18:
        fx_type18_update(s1);
        break;

      case 19:
        fx_type19_update(s1);
        break;

      case 20:
        fx_type20_update(s1);
        break;

      case 21:
        fx_type21_update(s1);
        break;

      case 22:
        fx_type22_update(s1);
        break;

    }

    if ((s1->flags) & 2)
    {
      Capsule *q;
      if ((s1->flags) & 8)
      {
        q = (Capsule *)D_80345E90 + fx_frame_counter_maybe;
        fx_frame_counter_maybe++;
      }
      else
      {
        q = (Capsule *)D_80346AC0 + p1_fx_capsule_count;
        p1_fx_capsule_count++;
      }
      q->p1.x = s1->unk_038;
      q->p1.y = s1->unk_03C;
      q->p1.z = s1->unk_040;
      q->p0.x = s1->motion.pos.x;
      q->p0.y = s1->motion.pos.y;
      q->p0.z = s1->motion.pos.z;
    }
  }
  if (!((s1->flags) & 0x40))
  {
    goto next;
  }
  if (arg0 == 0)
  {
    src = (FxObj *)((u8 *)s1 + (other * 0x28));
    dst = (FxObj *)((u8 *)s1 + (p2_fx_capsule_count_maybe[0] * 0x28));
    dst->prims[0].tpage = src->prims[0].tpage;
    new_var2 = dst;
    do {
        new_var2->prims[0].clut = src->prims[0].clut;
        dst->prims[0].u0 = src->prims[0].u0;
        s1->prims[p2_fx_capsule_count_maybe[0]].v0 = src->prims[0].v0;
        s1->prims[p2_fx_capsule_count_maybe[0]].u1 = src->prims[0].u1;
        s1->prims[p2_fx_capsule_count_maybe[0]].v1 = src->prims[0].v1;
        s1->prims[p2_fx_capsule_count_maybe[0]].u2 = src->prims[0].u2;
    } while (0);
    s1->prims[p2_fx_capsule_count_maybe[0]].v2 = src->prims[0].v2;
    s1->prims[p2_fx_capsule_count_maybe[0]].u3 = src->prims[0].u3;
    s1->prims[p2_fx_capsule_count_maybe[0]].v3 = src->prims[0].v3;
  }
  sp20[0] = (FIELD(s1, u16, 0x2C)) - (*((u16 *) (new_var + 0x14)));
  sp20[1] = (FIELD(s1, u16, 0x30)) - (*((u16 *) (new_var + 0x18)));
  sp20[2] = (FIELD(s1, u16, 0x34)) - (*((u16 *) (new_var + 0x1C)));
  ApplyMatrix(&mat, sp20, mat.t);
  SetRotMatrix(&mat2);
  SetTransMatrix(&mat);
  RotTransPersN(s1->quad, (void *) 0x1F800000, sp68, sp70, sp78, 4);
  FIELD(s1, u16, 0x54) = sp68[0];
  n = sp68[0] >> 5;
  switch (s1->type)
  {
    default:
      r = n < 0x14;
      break;

    case 6:
      r = n < 0x5A;
      break;

    case 11:
      r = n < 0x46;
      break;

  }

  if (r)
  {
    goto next;
  }
  func_80154B34(sp68, (u8 *)s1 + ((p2_fx_capsule_count_maybe[0] * 0x28) + 0x58), s6, s1);
  goto next;
  end:
  D_80243A40 = D_80243A64[0];

}

void fx_pool_init(void)
{
    s32 i;
    FxObj *p;
    FxObj **q;
    s32 v;

    p = D_80340940;
    D_80243A42[0] = 1;
    q = &D_80243A34;
    fx_free_list = &p[129];
    D_80243A2C = p;
    v = (s32)(q - 1);
    D_80243A34 = (FxObj *)v;
    q[-1] = (FxObj *)v;

    for (i = 0; i < 0x82; i++) {
        D_80340940[i].prev = &D_80340940[i - 1];
        D_80340940[i].next = &D_80340940[i + 1];
    }
    D_80340940[0].prev = (FxObj *)&fx_free_list;
    D_80340940[129].next = (FxObj *)&fx_free_list;
}

void fx_spawn_type15_timed(s32 arg0)
{
    s32 s0;
    u16 t;
    FxObj *r;

    t = D_80243A44[0] + 1;
    D_80243A44[0] = t;
    if (arg0 != 0 || (s16)t >= 10) {
        D_80243A44[0] = 0;
        if (D_80243A40 < 0x50) {
            s0 = (arg0 != 0) ? 0xF : 1;
            if (*(s16 *)D_8024356A == 7)
                s0 <<= 1;
            if (s0 > 0) {
                do {
                    r = fx_alloc();
                    if (r == (void *)-1)
                        break;
                    s0--;
                    r->type = 0xF;
                    r->counter = arg0;
                } while (s0 > 0);
            }
        }
    }
}

void stage_textures_load(void);
void slot_pair_codes_update(void);

void stage_post_load_init(void)
{
    stage_textures_load();
    slot_pair_codes_update();
    D_80243A42[0] = 0;
}

void fx_pool_init(void);
void fx_spawn_type15_timed(s32);
void fx_spawn_type18_chain(void);

void stage_fx_init(void)
{
    fx_pool_init();
    D_80243A38 = 0;
    D_80243A3C = 0;
    fx_frame_counter_maybe = 0;
    p1_fx_capsule_count = 0;
    D_80243A5C = 0;
    D_80243A60 = 0;
    D_80243A58[0] = 0;
    D_80243A48 = 0;
    D_80243A4C = 0;
    if (*(s16 *)D_8024356A != 7) {
        fx_spawn_type3(6);
        fx_spawn_type3(0xA);
        fx_spawn_type3(0xE);
        fx_spawn_type3(0x11);
        fx_spawn_type3(0x8006);
        fx_spawn_type3(0x800A);
        fx_spawn_type3(0x800E);
        fx_spawn_type3(0x8011);
    }
    if (stage_id == 2) {
        fx_spawn_type15_timed(1);
    }
    if (STAGE_SELECTOR() == 0xE) {
        fx_spawn_type18_chain();
    }
}

void fx_spawn_type18_chain(void)
{
    s32 i;
    FxObj *p;

    p = fx_alloc();
    if (p == (void *)-1)
        goto end;
    i = 0;
    p->type = 0x12;
    do {
        p = fx_alloc();
        if (p == (void *)-1)
            goto end;
        p->counter = i;
        i++;
        p->type = 0x13;
    } while (i < 2);

    p = fx_alloc();
    if (p == (void *)-1)
        goto end;
    i = 0;
    p->type = 0x14;
    do {
        p = fx_alloc();
        if (p == (void *)-1)
            goto end;
        p->counter = i;
        i++;
        p->type = 0x16;
    } while (i < 2);

end:
    return;
}

void fx_spawn_type1_hit(s32 a0, FxHitPoint *src)
{
    s32 i = 0;
    FxObj *p;

    do {
        p = fx_alloc();
        if (p == (u8 *)-1)
            break;
        i++;
        p->type = 1;
        p->motion.pos.x = src->x;
        p->motion.pos.y = src->y;
        p->motion.pos.z = src->z;
        p->motion.pitch = AS(u16, src->dx);
        p->motion.yaw = AS(u16, src->dy);
    } while (i < 10);
}

void fx_spawn_particles_maybe(s32 unused, FxHitPoint *a)
{
    s32 n = 0;
    FxObj *p;

    do {
        p = fx_alloc();
        if ((s32)p == -1)
            break;
        n++;
        p->type = 2;
        p->motion.pos.x = a->x;
        p->motion.pos.y = a->y;
        p->motion.pos.z = a->z;
        p->motion.pitch = AS(u16, a->dx);
        p->motion.yaw = AS(u16, a->dy);
    } while (n < 0x19);
}

void fx_spawn_type12_hit(s32 unused, FxHitPoint *src)
{
    s32 i = 0;
    FxObj *p;

    do {
        p = fx_alloc();
        if ((s32)p == -1)
            break;
        p->type = 0xC;
        p->motion.pos.x = src->x;
        p->motion.pos.y = src->y;
        p->motion.pos.z = src->z;
        p->motion.pitch = AS(u16, src->dx);
        p->motion.yaw = AS(u16, src->dy);
        i++;
    } while (i < 10);
}

FxObj *fx_alloc(void);

void fx_spawn_type13_hit(s32 a0, FxHitPoint *src)
{
    s32 n;
    FxObj *p;

    n = 0;
    do {
        p = (s32)fx_alloc();
        if (p == -1)
            break;
        n++;
        p->type = 0xD;
        p->motion.pos.x = src->x;
        p->motion.pos.y = src->y;
        p->motion.pos.z = src->z;
        p->motion.pitch = AS(u16, src->dx);
        p->motion.yaw = AS(u16, src->dy);
    } while (n < 25);
}

FxObj *fx_alloc(void);

s32 fx_spawn_type3(s32 arg0)
{
    FxObj *r;

    r = (u8 *)fx_alloc();
    if (r == (u8 *)-1)
        return -1;
    r->type = 3;
    r->counter = arg0;
}

void fx_spawn_type11_char14(s32 arg0)
{
    s32 n;
    s32 i;
    u32 *s0;
    FxObj *f;
    s32 m1;
    s32 c;
    u32 v;

    n = 10;
#ifdef PORT_PS1
    if (players[arg0].character == 0x14 || players[arg0].character == PORT_CHAR_GON) {
#else
    if (players[arg0].character == 0x14) {
#endif
        i = 0;
        m1 = -1;
        c = 0xB;
        s0 = (u32 *)D_80022E60;
        do {
            f = fx_alloc();
            if ((s32)f == m1)
                break;
            i++;
            v = *s0;
            f->type = c;
            f->frame = arg0;
            AS(u32, f->link) = v;
            s0++;
        } while (i < n);
    }
}

void fx_special_fire_maybe(Player *);
s32 fx_special_25(Player *);

void fx_special_update(Player *p, s32 arg)
{
    Move *m;
    s16 v;
    if (arg != 0) {
        if (D_80243A3C == 0) {
            m = p->move;
            switch (m->limbs[0]) {
            case 0x18:
#ifdef PORT_PS1
                if (p->character == 0x14 || p->character == PORT_CHAR_GON) {
#else
                if (p->character == 0x14) {
#endif
                    v = p->anim_frame;
                    if (v >= m->active_start && m->active_end >= v) {
                        fx_special_fire_maybe(p);
                    }
                }
                break;
            case 0x19:
                v = p->anim_frame;
                if (v >= m->active_start && m->active_end >= v) {
                    fx_special_25(p);
                }
                break;
            }
        }
    }
}

FxObj *fx_alloc(void)
{
    FxObj *n;

    n = D_80243A2C;
    if (n == (FxObj *)&fx_free_list)
        return (FxObj *)-1;
    D_80243A2C = n->next;
    D_80243A2C->prev = (FxObj *)&fx_free_list;
    AS_RAW(FxObj *, n->next) = (FxObj *)&fx_active_list;
    AS_RAW(FxObj *, n->prev) = fx_active_list;
    fx_active_list = n;
    AS_RAW(FxObj *, AS_RAW(FxObj *, n->prev)->next) = n;
    n->flags = 0x80;
    n->state = 0;
    return n;
}

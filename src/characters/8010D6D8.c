/* Characters: functions 8010D6D8-8010FBA4 of the arcade program. */
#include "common.h"

s32 tag_entrance_flag_get_maybe(s16);
void back_color_uniform_set(s16);
s32 light_matrix_get(void);
void MulMatrix0(s32, void *, void *);
void SetLightMatrix(void *);
void SetRotMatrix(void *);
void ApplyRotMatrixLV(void *, void *);
void SetTransMatrix(void *);
void SetMulRotMatrix(void *);
void char_render(s32, s32, s32, s32);
s32 vec_project_point(s32, s32, s32, u16 *);
void stage_light_back_color_set(u16);

typedef struct {
    s32 a;
    s32 pad_04;
    s32 b;
    s32 c;
    s32 d;
    s32 pad_14[2];
    s32 e0[2];
    s32 e1[2];
    s32 e2[2];
} PartRec;

typedef struct {
    u8 pad[0x574];
    PartRec r[24];
} PartPlayer;

#ifdef PORT_PS1
void port_body_draw(Player *p, s32 lit, const void *light);

/* Where some joints are on the screen, the matrix of their part being set. */
void body_point(Player *p, s32 s0)
{
    u16 sp50;

    switch (s0) {
    case 0xB:
#ifdef PORT_PS1
        if (port_display_is_368()) {
            port_gte_512_push();
            p->unk_11DE =
                vec_project_point(0, 0, 0, (u16 *)((u8 *)p + 0x11DC));
            port_gte_512_pop();
        } else
#endif
        p->unk_11DE =
            vec_project_point(0, 0, 0, (u16 *)((u8 *)p + 0x11DC));
        break;
    case 2:
#ifdef PORT_PS1
        if (port_display_is_368()) {
            port_gte_512_push();
            vec_project_point(0, 0, 0, &sp50);
            port_gte_512_pop();
        } else
#endif
        vec_project_point(0, 0, 0, &sp50);
        AS(u16, p->unk_11E0) = sp50;
        break;
    case 0xE:
#ifdef PORT_PS1
        if (port_display_is_368()) {
            port_gte_512_push();
            vec_project_point(0, 0, 0, &sp50);
            port_gte_512_pop();
        } else
#endif
        vec_project_point(0, 0, 0, &sp50);
        AS(u16, p->unk_11E2) = sp50;
        break;
    case 0x11:
#ifdef PORT_PS1
        if (port_display_is_368()) {
            port_gte_512_push();
            vec_project_point(0, 0, 0, &sp50);
            port_gte_512_pop();
        } else
#endif
        vec_project_point(0, 0, 0, &sp50);
        AS(u16, p->unk_11E4) = sp50;
        break;
    }
}
#endif

void fighter_part_draw(Player *p)
{
    MATRIX mm[2];
    u16 sp50;
    s32 fp;
    s32 s2;
    s32 i;
    s32 t;
    s32 s0;
    s32 w;
    u8 *s1;
    s32 *m;
    void *q;
    s32 g;

    fp = 1;
    g = *(s16 *)D_8024356A;
    if ((g ^ 5) != 0) {
        fp = 0;
        if (((D_802436B0[0] ^ (D_802436B0[0] >> 1) ^ p->slot) & 1) ||
            tag_entrance_flag_get_maybe(p->slot))
            fp = 1;
#ifdef PORT_PS1
        if (port_light_due[ot_active_buffer] >> p->slot & 1) {      /* just back from a rest */
            port_light_due[ot_active_buffer] ^= 1 << p->slot;
            fp = 1;
        }
#endif
    }

    q = p->unk_1208;
    if (q != NULL) {
        if (*(s16 *)q >= 0)
            back_color_uniform_set(*(s16 *)q);
        w = ((s32 *)p->unk_1208)[1];
        if (w >= 0)
            D_802436A8[0] = w;
    }
    i = 0;
    m = (s32 *)world_matrix;

#ifdef PORT_PS1
    port_body_draw(p, fp, (const void *)light_matrix_get());
#else
    for (; i < 0x18; i++) {
        s0 = part_joint_index_maybe[i];
        s2 = fp;
        if (((PartPlayer *)p)->r[i].a != 0) {
            s1 = (u8 *)(s0 * 0x50 + (s32)p) + 0xA78;
            if ((p->unk_1268 & 0x10) && s0 == 0xA)
                s2 = 0;
            if (s2 != 0) {
                MulMatrix0(light_matrix_get(), s1, &mm[0]);
                SetLightMatrix(&mm[0]);
            }
            SetRotMatrix(m);
            ApplyRotMatrixLV(s1 + 0x14, (s32 *)((u8 *)mm + 0x34));
            mm[1].t[0] += m[5];
            mm[1].t[1] += m[6];
            mm[1].t[2] += m[7];
            SetTransMatrix(&mm[1]);
            SetMulRotMatrix(s1);

            t = ((PartPlayer *)p)->r[i].b;
            if (t != 0)
                char_render(t, ((PartPlayer *)p)->r[i].e0[ot_active_buffer],
                            FIELD((void *)ot_current, s32, 4), s2);
            t = ((PartPlayer *)p)->r[i].c;
            if (t != 0) {
                char_render(t, ((PartPlayer *)p)->r[i].e1[ot_active_buffer],
                            FIELD((void *)ot_current, s32, 4), s2);
                t = ((PartPlayer *)p)->r[i].d;
                if (t != 0)
                    char_render(t, ((PartPlayer *)p)->r[i].e2[ot_active_buffer],
                                FIELD((void *)ot_current, s32, 4), s2);
            }

            switch (s0) {
            case 0xB:
                p->unk_11DE =
                    vec_project_point(0, 0, 0, (u16 *)((u8 *)p + 0x11DC));
                break;
            case 2:
                vec_project_point(0, 0, 0, &sp50);
                AS(u16, p->unk_11E0) = sp50;
                break;
            case 0xE:
                vec_project_point(0, 0, 0, &sp50);
                AS(u16, p->unk_11E2) = sp50;
                break;
            case 0x11:
                vec_project_point(0, 0, 0, &sp50);
                AS(u16, p->unk_11E4) = sp50;
                break;
            }
        }
    }
#endif

    if (p->unk_1208 != NULL)
        stage_light_back_color_set(stage_id);
}

void light_matrix_mul_set(void *arg0)
{
    s32 m[8];

    MulMatrix0((s32)light_matrix_get(), arg0, m);
    SetLightMatrix(m);
}

void SetRotMatrix(void *);
void ApplyRotMatrixLV(void *, void *);
void SetTransMatrix(void *);
void SetMulRotMatrix(void *);

void gte_mat_compose_set(MATRIX *p, MATRIX *m)
{
    struct {
        s32 t[3];
        u8 pad[8];
        s32 v[3];
    } loc;

    SetRotMatrix(p);
    ApplyRotMatrixLV((u8 *)m + 0x14, loc.v);
    loc.v[0] += p->t[0];
    loc.v[1] += p->t[1];
    loc.v[2] += p->t[2];
    SetTransMatrix(loc.t);
    SetMulRotMatrix(m);
}

void draw_frame_counter_step(void)
{
    D_802436B0[0]++;
}

#ifdef C_EQUIVALENT
/* Projects the vertices of the part *model (8-byte vectors from +4: VXY then VZ) in packets of three (RTPT) and
   stores the three SXY of each packet one after the other in sxy (scratchpad); n is the number of vertices of the
   part. There is always at least one packet, and a whole packet even if 1 or 2 vertices remain (the RTPT then reads
   what follows the part, as in the original). Returns the end of sxy. The CPU reads the next packet during the RTPT
   of the previous one. */
s32 *shadow_vertices_project(s32 **model, s32 *sxy, s32 n)
{
    s32 *v;
    s32 t0;
    s32 t1;
    s32 t2;
    s32 t3;
    s32 t4;
    s32 t5;
    s32 *r;

    v = *model;
    gte_lwc2(GTE_VXY0, v, 4);
    gte_lwc2(GTE_VZ0, v, 8);
    gte_lwc2(GTE_VXY1, v, 12);
    gte_lwc2(GTE_VZ1, v, 16);
    gte_lwc2(GTE_VXY2, v, 20);
    gte_lwc2(GTE_VZ2, v, 24);
    gte_rtpt();
    v += 7;
    goto entry;
loop:
    gte_swc2(GTE_SXY0, sxy, -12);       /* the first swc2 waits for the end of the previous RTPT */
    gte_swc2(GTE_SXY1, sxy, -8);
    gte_swc2(GTE_SXY2, sxy, -4);
    v += 6;
    gte_mtc2(t0, GTE_VXY0);
    gte_mtc2(t1, GTE_VZ0);
    gte_mtc2(t2, GTE_VXY1);
    gte_mtc2(t3, GTE_VZ1);
    gte_mtc2(t4, GTE_VXY2);
    gte_mtc2(t5, GTE_VZ2);
    gte_rtpt();
entry:
    n -= 3;
    t0 = v[0];
    t1 = v[1];
    t2 = v[2];
    sxy += 3;
    if (n > 0) {
        t3 = v[3];
        t4 = v[4];
        t5 = v[5];
    }
    if (n > 0) {
        goto loop;
    }
    gte_swc2(GTE_SXY0, sxy, -12);
    gte_swc2(GTE_SXY1, sxy, -8);
    gte_swc2(GTE_SXY2, sxy, -4);
    v += 6;
    r = sxy;
    return r;
}
#else
INCLUDE_ASM(shadow_vertices_project);
#endif

#ifdef C_EQUIVALENT
/* Fills the shadow primitives: from the list tab[2], n1 triangles (one index word = three byte fields, five words
   per triangle) then n2 quads (four fields, six words), each field indexes the projected XY in the scratchpad at
   1F800200; p is the packet; only the first word receives tag | 0x04000000. Returns the (24-bit) address of the last
   quad. A zero count loops 2^32 times, like the original (the game never has one). */
u32 fighter_shadow_fill(u32 **tab, u32 *p, u32 tag)
{
    u32 *list;
    u8 *scr;
    u32 r;
    u32 n;
    u32 w;
    u32 a;
    u32 b;
    u32 c;
    u32 d;

    list = tab[2];
    scr = (u8 *)0x1F800200;
    n = *list++;
    p[0] = tag | 0x04000000;
    do {
        w = *list;
        p += 5;
        n--;
        a = *(u32 *)(scr + (w & 0x3FC));
        b = *(u32 *)(scr + ((w >> 8) & 0x3FC));
        c = *(u32 *)(scr + ((w >> 18) & 0x3FC));
        p[-3] = a;
        p[-2] = b;
        p[-1] = c;
        list++;
    } while (n != 0);
    n = *list++;
    do {
        w = *list;
        p += 6;
        n--;
        a = *(u32 *)(scr + ((w << 2) & 0x3FC));
        b = *(u32 *)(scr + ((w >> 6) & 0x3FC));
        c = *(u32 *)(scr + ((w >> 14) & 0x3FC));
        d = *(u32 *)(scr + ((w >> 22) & 0x3FC));
        p[-4] = a;
        p[-3] = b;
        p[-2] = c;
        p[-1] = d;
        list++;
    } while (n != 0);
    p -= 6;
    r = (u32)p & 0xFFFFFF;
    return r;
}
#else
INCLUDE_ASM(fighter_shadow_fill);
#endif

#ifndef PORT_PS1    /* replaced by src/port/body_draw.c */
#ifdef C_EQUIVALENT
/* GTE rendering of a character model (the routine of the game that takes the most time). Called by
   fighter_part_draw for each part of the character (up to three models per part).

   Inputs: a0 = model, array of pointers to the model's streams: [0] vertices, [1] unread, [2] colours, [3] polygons;
   a1 = GPU packet buffer (written one after the other, tag, colours, XY); a2 = ordering table (OT, 1,024 words); a3
   = lit (0: model without lighting, the polygon colours stay those of the prepared packets).

   Three phases, all on the scratchpad (XY of the projected vertices at 1F800000 + 4k, SZ >> 5 at 1F8001B8 + 2k,
   colours at 1F800294 + 4k, for vertex k; the stream indices are bytes at "2k + 2" for the vertices, "4k + 4" in
   bytes for the colours, "4k" for the polygons) and two global tables (D_802DEDD6: SZ, gte_work_a: XY, gte_work_b:
   colours) through which the model's parts pass their welded vertices to each other:
   1. vertices (stream [0]): two copy lists (scratchpad then global tables, four 8-bit indices per word); projection
     of the own vertices (8-byte SVECTOR, rtpt by three, a two-vertex rtpt or an rtps for the rest, the loop is
     pipelined: the XY of one iteration are stored at the next one); then the welds on the sequence of vertices that
     starts at *model[0]: A = sum with the global table (5-bit weight, 0x1000 = weight one, otherwise GTE weighting
     by gpf), B = same in two lists (global tables, then scratchpad) with zero weight = no weighting, C = storing
     into two lists (global tables, then scratchpad) of the weighted value, D = in-place weighting (weight in the low
     4 bits of each byte). Two 16-bit elements per word in A, B and C, four bytes in D; the next word is read when
     the rest of the current word is 0 (like the original, a zero element would be skipped);
   2. if lit != 0, colours (stream [2]): copy (scratchpad then global table), lighting of the own normals (ncct by
     three, nccs for one or two leftovers, base colour D_802436A8[0]), sending the welded colours back to the two
     tables;
   3. polygons (stream [3]): POLY_FT3 (tag 7, code 24), FT4 (tag 9, code 2C), GT3 (tag 9, code 34), GT4 (tag 12, code
     3C), the packet is prepared in advance: only tag, colours if lit, and XY are written. nclip (back faces rejected
     except flag 24 "double-sided"), OT index = ((sz_a + sz_b - offset) << 1) & 0xFFC (offset = bits 25-31 signed,
     inverted for a double-sided triangle seen from behind), OT link on 24 bits. The buffer also advances for a
     rejected face. A double-sided quad always keeps its offset: the original tests the wrong register there.

   The order of the instructions follows the original, because the GTE runs beside the CPU. A gte_nop() is a nop of
   the original, or stands for an instruction of the original that has no equivalent in C, so that both take the same
   time. */
#define SCR_SXY ((u8 *)0x1F800000)    /* projected XY, 4 bytes per vertex */
#define SCR_SZ ((u8 *)0x1F8001B8)     /* SZ >> 5, 2 bytes per vertex */
#define SCR_COL ((u8 *)0x1F800290)    /* colours (vertex k at +4k+4) */

/* Weighting (GPF) of a vertex: z and the two halfwords of xy multiplied by w / 4096 (saturated to 16 bits); w serves
   as a scratch (it is no longer read afterwards), xy too (rewritten by the mfc2 and the assembly) */
#define SCALE(w, z, xy) \
    do { \
        gte_mtc2(w, GTE_IR0); \
        gte_mtc2(z, GTE_IR1); \
        gte_mtc2(xy, GTE_IR2); \
        xy = (u32)(xy) >> 16; \
        gte_mtc2(xy, GTE_IR3); \
        gte_nop(); \
        gte_gpf(1); \
        gte_nop(); \
        gte_nop(); \
        gte_nop(); \
        gte_nop(); \
        gte_mfc2(z, GTE_IR1); \
        gte_mfc2(xy, GTE_IR2); \
        gte_mfc2(w, GTE_IR3); \
        xy = (s32)(((u32)(xy) & 0xFFFF) + ((u32)(w) << 16)); \
        gte_nop(); \
    } while (0)

void char_render(s32 a0, s32 a1, s32 a2, s32 a3)
{
    /* each variable is a register of the original */
    u32 **model = (u32 **)a0;    /* a0 */
    u32 *pkt = (u32 *)a1;        /* a1: current packet */
    u8 *ot = (u8 *)a2;           /* a2 */
    s32 lit = a3;                /* a3 */
    u8 *b0;                     /* s0: scratchpad SZ - 2, then colours, */
    u8 *b1;                     /* s1: scratchpad XY - 4, then SZ of the polygons, */
    u8 *b2;                     /* s2: global SZ table, then colour table, then XY, */
    u8 *b3;                     /* s3: global XY table, then mask 0xFFFFFF of the polygons */
    u32 *stream;                /* t8: current stream (then 0x01000000: double-sided flag) */
    s32 n;                      /* t9: element counter */
    u32 bits;                    /* v1: list word being decoded */
    s32 pass;                    /* v0: pass number (0 = first list) */
    s16 *sz_cur;                /* t6: SZ of the current vertex */
    s32 *sxy_cur;               /* t7: XY of the current vertex */
    u32 *col_cur;               /* t7: current colour */
    u32 *poly;                   /* a0: polygon stream */

    stream = model[0];
    if (stream == NULL) {
        gte_nop();
        gte_nop();
        gte_nop();
        gte_nop();
        gte_nop();
        gte_nop();
        gte_nop();
        gte_nop();
        gte_nop();
        return;
    }
    b0 = (u8 *)0x1F8001B6;
    b1 = (u8 *)0x1F7FFFFC;
    b2 = D_802DEDD6;
    b3 = gte_work_a;
    sz_cur = (s16 *)(b0 + 2);
    sxy_cur = (s32 *)(b1 + 4);
    (void)*(volatile u32 *)stream; /* dead read of the original, on the first word of the stream */
    stream++;
    gte_nop();
    gte_nop();
    gte_nop();

    /* 1a. copy of the already projected vertices: pass 0 from the scratchpad, pass 1 from the global tables */
    pass = 0;
    do {
        n = *stream++;
        bits = 0;
        if (n != 0) {
            do {
                s16 *pz;
                s32 *pxy;
                n--;
                if (bits == 0) {
                    bits = *stream++;
                }
                {
                    u32 idx = bits & 0xFF;
                    bits >>= 8;
                    if (pass == 0) {
                        gte_nop();
                        pz = (s16 *)(b0 + idx);
                        pxy = (s32 *)(b1 + idx * 2);
                    } else {
                        pz = (s16 *)(b2 + idx * 2);
                        pxy = (s32 *)(b3 + idx * 4);
                    }
                }
                {
                    s32 zq = *pz;
                    s32 xq;
                    sz_cur++;
                    sz_cur[-1] = zq;
                    xq = *pxy;
                    sxy_cur++;
                    sxy_cur[-1] = xq;
                }
            } while (n != 0);
        }
        if (pass == 0) {
            pass++;
            continue;
        }
        pass++;
        break;
    } while (1);

    /* 1b. projection of the own vertices: rtpt by three (pipelined loop), then a two-vertex rtpt or an rtps */
    n = *stream++;
    if (n == 0) {
        return;
    }
    n -= 3;
    if (n >= 0) {
        gte_lwc2(GTE_VXY0, stream, 0);
        gte_lwc2(GTE_VZ0, stream, 4);
        gte_lwc2(GTE_VXY1, stream, 8);
        gte_lwc2(GTE_VZ1, stream, 12);
        gte_lwc2(GTE_VXY2, stream, 16);
        gte_lwc2(GTE_VZ2, stream, 20);
        stream += 6;
        gte_rtpt();
        n -= 3;
        goto down;
        do {
            u32 x0, x1, x2, x3, x4, x5;
            s32 z0, z1, z2;
            /* SXY0 is stored twice, as in the original: here and after the reads */
            gte_swc2(GTE_SXY0, sxy_cur, -12);
            x0 = stream[0];
            x1 = stream[1];
            x2 = stream[2];
            x3 = stream[3];
            x4 = stream[4];
            x5 = stream[5];
            gte_swc2(GTE_SXY0, sxy_cur, -12);
            gte_swc2(GTE_SXY1, sxy_cur, -8);
            gte_swc2(GTE_SXY2, sxy_cur, -4);
            gte_mtc2(x0, GTE_VXY0);
            gte_mtc2(x1, GTE_VZ0);
            gte_mtc2(x2, GTE_VXY1);
            gte_mtc2(x3, GTE_VZ1);
            gte_mtc2(x4, GTE_VXY2);
            gte_mtc2(x5, GTE_VZ2);
            gte_mfc2(z0, GTE_SZ1);
            gte_mfc2(z1, GTE_SZ2);
            gte_mfc2(z2, GTE_SZ3);
            z0 >>= 5;
            gte_rtpt();
            z1 >>= 5;
            z2 >>= 5;
            sz_cur[-3] = z0;
            sz_cur[-2] = z1;
            sz_cur[-1] = z2;
            stream += 6;
            n -= 3;
        down:
            sxy_cur += 3;
            sz_cur += 3;
        } while (n >= 0);
        {
            s32 z0, z1, z2;
            gte_swc2(GTE_SXY0, sxy_cur, -12);
            gte_swc2(GTE_SXY1, sxy_cur, -8);
            gte_swc2(GTE_SXY2, sxy_cur, -4);
            gte_mfc2(z0, GTE_SZ1);
            gte_mfc2(z1, GTE_SZ2);
            gte_mfc2(z2, GTE_SZ3);
            sz_cur[-3] = z0 >> 5;
            sz_cur[-2] = z1 >> 5;
            sz_cur[-1] = z2 >> 5;
        }
    }
    n += 2;
    if (n >= 0) {
        s32 z0, z1;
        gte_lwc2(GTE_VXY0, stream, 0);
        gte_lwc2(GTE_VZ0, stream, 4);
        if (n != 0) {
            gte_lwc2(GTE_VXY1, stream, 8);
            gte_lwc2(GTE_VZ1, stream, 12);
            stream += 4;
            gte_rtpt();
            sxy_cur += 2;
            sz_cur += 2;
            gte_swc2(GTE_SXY0, sxy_cur, -8);
            gte_swc2(GTE_SXY1, sxy_cur, -4);
            gte_mfc2(z0, GTE_SZ1);
            gte_mfc2(z1, GTE_SZ2);
            gte_nop();
            sz_cur[-2] = z0 >> 5;
            sz_cur[-1] = z1 >> 5;
        } else {
            stream += 2;
            gte_rtps();
            sxy_cur += 1;
            sz_cur += 1;
            gte_swc2(GTE_SXY2, sxy_cur, -4);
            gte_mfc2(z0, GTE_SZ3);
            gte_nop();
            sz_cur[-1] = z0 >> 5;
        }
    }

    gte_nop();
    gte_nop();
    gte_nop();
    /* 1c. welds: the cursor is the vertex with index "first word of the stream" */
    {
        u32 idx = *model[0];
        sz_cur = (s16 *)(b0 + idx);
        sxy_cur = (s32 *)(b1 + idx * 2);
    }

    /* A: vertex = weighted(vertex) + global table, stored in both; 5-bit weight, 0x1000 = weight one */
    pass = 0x1000;
    n = *stream++;
    bits = 0;
    if (n != 0) {
        do {
            u32 pz;
            u32 pxy;
            s32 z;
            s32 xy;
            u32 w;
            s32 q;
            n--;
            if (bits == 0) {
                bits = *stream++;
            }
            pz = bits & 0xFF;
            w = bits & 0x1F00;
            pz <<= 1;
            pxy = pz << 1;
            pz += (u32)b2;
            pxy += (u32)b3;
            z = *sz_cur;
            xy = *sxy_cur;
            if (w == pass) {
                goto aident;
            }
            SCALE(w, z, xy);
            w = *(s16 *)pz;
            q = *(s32 *)pxy;
            z += w;
            xy += q;
            *(s32 *)pxy = xy;
            *sxy_cur = xy;
            *(s16 *)pz = z;
            *sz_cur = z;
            gte_nop();
            gte_nop();
            sz_cur++;
            sxy_cur++;
            bits >>= 16;
            if (n != 0) {
                continue;
            }
            gte_nop();
            goto aexit;
        aident:
            gte_nop();
            gte_nop();
            w = *(s16 *)pz;
            q = *(s32 *)pxy;
            z += w;
            xy += q;
            *(s16 *)pz = z;
            *sz_cur = z;
            *(s32 *)pxy = xy;
            *sxy_cur = xy;
            sz_cur++;
            sxy_cur++;
            bits >>= 16;
        } while (n != 0);
    }
aexit:

    /* B: vertex = source + weighted(vertex) (zero weight: no weighting); pass 0 global table, pass 1 scratchpad */
    pass = 0;
    do {
        n = *stream++;
        bits = 0;
        if (n != 0) {
            do {
                s16 *pz;
                s32 *pxy;
                s32 z;
                s32 xy;
                u32 w;
                n--;
                if (bits == 0) {
                    bits = *stream++;
                }
                {
                    u32 idx = bits & 0xFF;
                    w = bits & 0xF00;
                    if (pass == 0) {
                        pz = (s16 *)(b2 + idx * 2);
                        pxy = (s32 *)(b3 + idx * 4);
                    } else {
                        pz = (s16 *)(b0 + idx);
                        pxy = (s32 *)(b1 + idx * 2);
                    }
                }
                z = *sz_cur;
                {
                    s32 x0 = *pz;
                    s32 x1 = *pxy;
                    xy = *sxy_cur;
                    bits >>= 16;
                    if (w != 0) {
                        SCALE(w, z, xy);
                    }
                    *sz_cur = x0 + z;
                    *sxy_cur = x1 + xy;
                }
                sz_cur++;
                sxy_cur++;
            } while (n != 0);
        }
        if (pass == 0) {
            pass++;
            continue;
        }
        pass++;
        break;
    } while (1);

    /* C: destination = weighted(vertex), the vertex is also weighted in place; pass 0 global table, pass 1
       scratchpad */
    pass = 0;
    do {
        n = *stream++;
        bits = 0;
        if (n != 0) {
            do {
                s16 *pz;
                s32 *pxy;
                s32 z;
                s32 xy;
                u32 w;
                n--;
                if (bits == 0) {
                    bits = *stream++;
                }
                {
                    u32 idx = bits & 0xFF;
                    w = bits & 0xF00;
                    if (pass == 0) {
                        pz = (s16 *)(b2 + idx * 2);
                        pxy = (s32 *)(b3 + idx * 4);
                    } else {
                        pz = (s16 *)(b0 + idx);
                        pxy = (s32 *)(b1 + idx * 2);
                    }
                }
                z = *sz_cur;
                xy = *sxy_cur;
                bits >>= 16;
                if (w != 0) {
                    SCALE(w, z, xy);
                    *sz_cur = z;
                    *sxy_cur = xy;
                }
                *pz = z;
                *pxy = xy;
                sz_cur++;
                sxy_cur++;
            } while (n != 0);
        }
        if (pass == 0) {
            pass++;
            continue;
        }
        pass++;
        break;
    } while (1);

    /* D: in-place weighting, one byte per element (weight = low 4 bits, zero = nothing) */
    n = *stream++;
    bits = 0;
    if (n != 0) {
        do {
            u32 w;
            gte_nop();
            n--;
            if (bits == 0) {
                bits = *stream++;
            }
            w = (bits & 0xF) << 8;
            bits >>= 8;
            if (w != 0) {
                s32 z = *sz_cur;
                s32 xy = *sxy_cur;
                SCALE(w, z, xy);
                *sz_cur = z;
                *sxy_cur = xy;
            }
            sz_cur++;
            sxy_cur++;
        } while (n != 0);
    }

    /* 2. vertex colours */
    if (lit != 0) {
        u32 rgbc;
        gte_nop();
        gte_nop();
        gte_nop();
        b0 = SCR_COL;
        b2 = gte_work_b;
        stream = model[2] + 1;
        col_cur = (u32 *)(b0 + 4);
        pass = 0;
        do {
            n = *stream++;
            bits = 0;
            if (n != 0) {
                gte_nop();
                do {
                    u32 x0;
                    n--;
                    if (bits == 0) {
                        bits = *stream++;
                    }
                    {
                        u32 idx = bits & 0xFF;
                        bits >>= 8;
                        if (pass == 0) {
                            gte_nop();
                            x0 = *(u32 *)(b0 + idx * 2);
                        } else {
                            x0 = *(u32 *)(b2 + idx * 2);
                        }
                    }
                    gte_nop();
                    col_cur++;
                    col_cur[-1] = x0;
                } while (n != 0);
            }
            if (pass == 0) {
                pass++;
                continue;
            }
            pass++;
            break;
        } while (1);

        /* lighting of the own normals: ncct by three (pipelined loop), nccs for one or two leftovers */
        n = *stream++;
        n -= 3;
        rgbc = D_802436A8[0];
        if (n >= 0) {
            gte_lwc2(GTE_VXY0, stream, 0);
            gte_lwc2(GTE_VZ0, stream, 4);
            gte_lwc2(GTE_VXY1, stream, 8);
            gte_lwc2(GTE_VZ1, stream, 12);
            gte_lwc2(GTE_VXY2, stream, 16);
            gte_lwc2(GTE_VZ2, stream, 20);
            goto ncct;
            do {
                u32 x0, x1, x2, x3, x4, x5;
                x0 = stream[0];
                x1 = stream[1];
                x2 = stream[2];
                x3 = stream[3];
                x4 = stream[4];
                x5 = stream[5];
                gte_swc2(GTE_RGB0, col_cur, -12);
                gte_swc2(GTE_RGB1, col_cur, -8);
                gte_swc2(GTE_RGB2, col_cur, -4);
                gte_mtc2(x0, GTE_VXY0);
                gte_mtc2(x1, GTE_VZ0);
                gte_mtc2(x2, GTE_VXY1);
                gte_mtc2(x3, GTE_VZ1);
                gte_mtc2(x4, GTE_VXY2);
                gte_mtc2(x5, GTE_VZ2);
            ncct:
                gte_mtc2(rgbc, GTE_RGBC);
                n -= 3;
                gte_ncct();
                stream += 6;
                col_cur += 3;
            } while (n >= 0);
            gte_swc2(GTE_RGB0, col_cur, -12);
            gte_swc2(GTE_RGB1, col_cur, -8);
            gte_swc2(GTE_RGB2, col_cur, -4);
        }
        n += 2;
        if (n >= 0) {
            gte_lwc2(GTE_VXY0, stream, 0);
            gte_lwc2(GTE_VZ0, stream, 4);
            gte_mtc2(rgbc, GTE_RGBC);
            if (n != 0) {
                u32 x0;
                u32 x1;
                u32 x2;
                stream += 4;
                gte_nccs();
                x0 = stream[-2];
                x1 = stream[-1];
                gte_mtc2(x0, GTE_VXY0);
                gte_mtc2(x1, GTE_VZ0);
                gte_mtc2(rgbc, GTE_RGBC);
                gte_mfc2(x2, GTE_RGB2);
                col_cur += 2;
                gte_nccs();
                col_cur[-2] = x2;
            } else {
                stream += 2;
                gte_nccs();
                col_cur += 1;
            }
            /* last colour, one or two leftovers */
            gte_swc2(GTE_RGB2, col_cur, -4);
        }

        /* sending the welded colours back to both tables: pass 0 global table, pass 1 scratchpad */
        col_cur = (u32 *)(b0 + *model[2]);
        pass = 0;
        do {
            n = *stream++;
            bits = 0;
            if (n != 0) {
                gte_nop();
                do {
                    u32 x0;
                    n--;
                    if (bits == 0) {
                        bits = *stream++;
                    }
                    {
                        u32 idx = bits & 0xFF;
                        bits >>= 8;
                        x0 = *col_cur;
                        if (pass == 0) {
                            gte_nop();
                            *(u32 *)(b2 + idx * 2) = x0;
                        } else {
                            *(u32 *)(b0 + idx * 2) = x0;
                        }
                    }
                    gte_nop();
                    col_cur++;
                } while (n != 0);
            }
            if (pass == 0) {
                pass++;
                continue;
            }
            pass++;
            break;
        } while (1);
    }

    /* 3. polygons: nclip, OT index, packet. b1 = SZ (1F8001B8), b2 = XY (1F800000), b3 = 0xFFFFFF, k24 = 0x01000000
       (double-sided flag), ktag = tag, kcod = code */
    {
        u32 k24;
        poly = model[3];
        b1 = SCR_SZ;
        b2 = SCR_SXY;
        b3 = (u8 *)0xFFFFFF;
        k24 = 0x01000000;

        /* POLY_FT3: 8 packet words, 2 list words (three vertex indices, offset, flag; colour offset) */
        n = *poly++;
        if (n != 0) {
            u32 ktag;
            u32 kcod;
            ktag = 0x07000000;
            kcod = 0x24000000;
            do {
                u32 w = poly[0];
                u32 i0 = w & 0x1FC;
                u32 i1 = (w >> 7) & 0x1FC;
                u32 i2 = (w >> 14) & 0x1FC;
                u32 sum, d, pk, flag;
                s32 bias, mac0;
                u32 h0 = i0 >> 1;
                u32 h2 = i2 >> 1;
                u8 *p0;
                u8 *p2;
                gte_lwc2(GTE_SXY0, b2 + i0, 0);
                gte_lwc2(GTE_SXY1, b2 + i1, 0);
                gte_lwc2(GTE_SXY2, b2 + i2, 0);
                p0 = b1 + h0;
                p2 = b1 + h2;
                gte_nclip();
                sum = *(u16 *)p0 + *(u16 *)p2;
                n--;
                flag = w & k24;
                bias = (s32)w >> 25;
                gte_nop();
                gte_mfc2(mac0, GTE_MAC0);
                pk = (u32)pkt & (u32)b3;
                if (flag != 0) {
                    d = sum - bias;
                    if (mac0 <= 0) {
                        bias = -bias;
                        d = sum - bias;
                    }
                } else {
                    d = sum - bias;
                    if (mac0 <= 0) {
                        goto skip3;
                    }
                }
                {
                    u32 *ot_entry = (u32 *)(ot + ((d << 1) & 0xFFC));
                    u32 tag = *ot_entry;
                    if (lit != 0) {
                        pkt[1] = *(u32 *)(b0 + poly[1]) | kcod;
                    }
                    gte_swc2(GTE_SXY0, pkt, 8);
                    gte_swc2(GTE_SXY1, pkt, 16);
                    gte_swc2(GTE_SXY2, pkt, 24);
                    pkt[0] = (tag & (u32)b3) | ktag;
                    *ot_entry = pk;
                }
            skip3:
                poly += 2;
                pkt += 8;
            } while (n != 0);
        }

        /* POLY_FT4: 10 packet words, 2 list words; nclip on the vertices 0, 1 and 3 (the fourth index is the high
           byte, not masked); the flag and the offset are in the second word */
        n = *poly++;
        if (n != 0) {
            u32 ktag;
            u32 kcod;
            ktag = 0x09000000;
            kcod = 0x2C000000;
            do {
                u32 w = poly[0];
                u32 i0 = w & 0x1FC;
                u32 i1 = (w >> 7) & 0x1FC;
                u32 i3 = w >> 23;
                u32 w1, s0, s3, flag, d, pk;
                s32 bias, mac0;
                u32 h0 = i0 >> 1;
                u32 h3;
                u8 *p0;
                u8 *p3;
                gte_lwc2(GTE_SXY0, b2 + i0, 0);
                gte_lwc2(GTE_SXY1, b2 + i1, 0);
                gte_lwc2(GTE_SXY2, b2 + i3, 0);
                p0 = b1 + h0;
                h3 = i3 >> 1;
                gte_nclip();
                p3 = b1 + h3;
                w1 = poly[1];
                s0 = *(u16 *)p0;
                flag = w1 & k24;
                n--;
                s3 = *(u16 *)p3;
                gte_mfc2(mac0, GTE_MAC0);
                bias = (s32)w1 >> 25;
                flag |= (u32)(mac0 > 0);
                if (flag == 0) {
                    goto skip4;
                }
                {
                    u32 *ot_entry;
                    u32 tag;
                    s32 xy;
                    pk = (u32)pkt & (u32)b3;
                    d = s0 - bias + s3;
                    ot_entry = (u32 *)(ot + ((d << 1) & 0xFFC));
                    xy = *(s32 *)(b2 + ((w >> 14) & 0x1FC));
                    tag = *ot_entry;
                    if (lit != 0) {
                        pkt[1] = *(u32 *)(b0 + (w1 & 0x1FC)) + kcod;
                    }
                    gte_swc2(GTE_SXY0, pkt, 8);
                    gte_swc2(GTE_SXY1, pkt, 16);
                    pkt[6] = xy;
                    gte_swc2(GTE_SXY2, pkt, 32);
                    pkt[0] = (tag & (u32)b3) | ktag;
                    *ot_entry = pk;
                }
            skip4:
                poly += 2;
                pkt += 10;
            } while (n != 0);
        }

        /* POLY_GT3: 10 packet words, 2 list words (the second carries the three colour offsets) */
        n = *poly++;
        if (n != 0) {
            u32 ktag;
            u32 kcod;
            ktag = 0x09000000;
            kcod = 0x34000000;
            do {
                u32 w = poly[0];
                u32 i0 = w & 0x1FC;
                u32 i1 = (w >> 7) & 0x1FC;
                u32 i2 = (w >> 14) & 0x1FC;
                u32 sum, d, pk, flag;
                s32 bias, mac0;
                u32 h0 = i0 >> 1;
                u32 h2 = i2 >> 1;
                u8 *p0;
                u8 *p2;
                gte_lwc2(GTE_SXY0, b2 + i0, 0);
                gte_lwc2(GTE_SXY1, b2 + i1, 0);
                gte_lwc2(GTE_SXY2, b2 + i2, 0);
                p0 = b1 + h0;
                p2 = b1 + h2;
                gte_nclip();
                sum = *(u16 *)p0 + *(u16 *)p2;
                n--;
                flag = w & k24;
                bias = (s32)w >> 25;
                gte_nop();
                gte_mfc2(mac0, GTE_MAC0);
                pk = (u32)pkt & (u32)b3;
                if (flag != 0) {
                    d = sum - bias;
                    if (mac0 <= 0) {
                        bias = -bias;
                        d = sum - bias;
                    }
                } else {
                    d = sum - bias;
                    if (mac0 <= 0) {
                        goto skip5;
                    }
                }
                {
                    u32 *ot_entry = (u32 *)(ot + ((d << 1) & 0xFFC));
                    u32 tag = *ot_entry;
                    if (lit != 0) {
                        u32 w1 = poly[1];
                        u32 c0 = *(u32 *)(b0 + (w1 & 0x1FC));
                        u32 c1 = *(u32 *)(b0 + ((w1 >> 7) & 0x1FC));
                        u32 c2 = *(u32 *)(b0 + (w1 >> 16));
                        pkt[1] = c0 + kcod;
                        pkt[4] = c1;
                        pkt[7] = c2;
                    }
                    gte_swc2(GTE_SXY0, pkt, 8);
                    gte_swc2(GTE_SXY1, pkt, 20);
                    gte_swc2(GTE_SXY2, pkt, 32);
                    pkt[0] = (tag & (u32)b3) | ktag;
                    *ot_entry = pk;
                }
            skip5:
                poly += 2;
                pkt += 10;
            } while (n != 0);
        }

        /* POLY_GT4: 13 packet words, 3 list words; nclip on the vertices 0, 1 and 3 */
        n = *poly++;
        if (n != 0) {
            u32 ktag;
            u32 kcod;
            ktag = 0x0C000000;
            kcod = 0x3C000000;
            do {
                u32 w = poly[0];
                u32 i0, i1, i3, h0;
                u32 h3;
                u8 *p0;
                u8 *p3;
                u32 pk;
                u32 w1, flag, i2;
                s32 bias, mac0;
                i0 = w & 0x1FC;
                i1 = (w >> 7) & 0x1FC;
                i3 = w >> 23;
                h0 = i0 >> 1;
                gte_lwc2(GTE_SXY0, b2 + i0, 0);
                gte_lwc2(GTE_SXY1, b2 + i1, 0);
                gte_lwc2(GTE_SXY2, b2 + i3, 0);
                p0 = b1 + h0;
                h3 = i3 >> 1;
                gte_nclip();
                p3 = b1 + h3;
                w1 = poly[1];
                n--;
                flag = w1 & k24;
                i2 = w >> 14;
                gte_mfc2(mac0, GTE_MAC0);
                bias = (s32)w1 >> 25;
                flag |= (u32)(mac0 > 0);
                if (flag == 0) {
                    goto skip6;
                }
                {
                    u32 a0v = *(u16 *)p0;
                    u32 a3v = *(u16 *)p3;
                    u32 d, *ot_entry, tag;
                    s32 xy;
                    i2 &= 0x1FC;
                    d = a0v + a3v - bias;
                    ot_entry = (u32 *)(ot + ((d << 1) & 0xFFC));
                    xy = *(s32 *)(b2 + i2);
                    tag = *ot_entry;
                    if (lit != 0) {
                        u32 r0;
                        u32 r1;
                        u32 r2;
                        u32 r3;
                        r1 = poly[2];
                        r0 = w1 & 0x1FC;
                        r2 = r1 >> 7;
                        r3 = r1 >> 16;
                        r1 &= 0x1FC;
                        r2 &= 0x1FC;
                        r0 += (u32)b0;
                        r1 += (u32)b0;
                        r2 += (u32)b0;
                        r3 += (u32)b0;
                        r0 = *(u32 *)r0;
                        r1 = *(u32 *)r1;
                        r2 = *(u32 *)r2;
                        r3 = *(u32 *)r3;
                        gte_nop();
                        pkt[1] = r0 + kcod;
                        pkt[4] = r1;
                        pkt[7] = r2;
                        pkt[10] = r3;
                    }
                    pk = (u32)pkt & (u32)b3;
                    gte_swc2(GTE_SXY0, pkt, 8);
                    gte_swc2(GTE_SXY1, pkt, 20);
                    pkt[8] = xy;
                    gte_swc2(GTE_SXY2, pkt, 44);
                    pkt[0] = (tag & (u32)b3) | ktag;
                    *ot_entry = pk;
                }
            skip6:
                poly += 3;
                pkt += 13;
            } while (n != 0);
        }
    }
}
#else
INCLUDE_ASM(char_render);
#endif
#endif

#ifdef C_EQUIVALENT
/* Projects a point: VXY0 = (x & 0xFFFF) + (y << 16), VZ0 = z, RTPS; SXY2 is stored in *sxy, SZ3 is returned. */
s32 vec_project_point(s32 x, s32 y, s32 z, u16 *sxy)
{
    s32 sz;

    gte_mtc2((u32)(x & 0xFFFF) + ((u32)y << 16), GTE_VXY0);
    gte_mtc2(z, GTE_VZ0);
    gte_nop();
    gte_rtps();
    gte_nop();
    gte_swc2(GTE_SXY2, sxy, 0);
    gte_mfc2(sz, GTE_SZ3);
    return sz;
}
#else
INCLUDE_ASM(vec_project_point);
#endif

s32 vec_project_otz(void *v, void *sxy)
{
    s32 z;

    gte_ldv0(v);
    gte_nop();
    gte_rtps();
    gte_nop();
    gte_stsxy2(sxy);
    gte_mfc2(z, GTE_SZ3);
    return z >> 2;
}

#ifdef C_EQUIVALENT
/* Projects n 8-byte vectors (VXY, VZ) read from src in packets of 3 (RTPT): SXY0..2 into sxy[], SZ1..3 >> 5 into
   sz[] (s16). Called for each piece of the stage, the end confetti and the sword glow. The CPU reads the next packet
   during the RTPT of the previous one. Remainder of 2: an RTPT whose V2 is the one left in the GTE; remainder of 1:
   an RTPS; n <= 0: nothing. */
void vec_project_list(s32 *src, s32 *sxy, s16 *sz, s32 n)
{
    s32 t0;
    s32 t1;
    s32 t2;
    s32 t3;
    s32 t4;
    s32 t5;
    s32 z0;
    s32 z1;
    s32 z2;
    s32 r;

    n -= 3;
    gte_lwc2(GTE_VXY0, src, 0);
    r = n + 2;
    if (n < 0) {
        goto rest;
    }
    gte_lwc2(GTE_VZ0, src, 4);
    gte_lwc2(GTE_VXY1, src, 8);
    gte_lwc2(GTE_VZ1, src, 12);
    gte_lwc2(GTE_VXY2, src, 16);
    gte_lwc2(GTE_VZ2, src, 20);
    gte_rtpt();
    src += 6;
    n -= 3;
    sxy += 3;
    sz += 3;
    if (n < 0) {
        goto last;
    }
loop:
    gte_swc2(GTE_SXY0, sxy, -12);
    t0 = src[0];
    t1 = src[1];
    t2 = src[2];
    t3 = src[3];
    t4 = src[4];
    t5 = src[5];
    gte_swc2(GTE_SXY0, sxy, -12);
    gte_swc2(GTE_SXY1, sxy, -8);
    gte_swc2(GTE_SXY2, sxy, -4);
    gte_mtc2(t0, GTE_VXY0);
    gte_mtc2(t1, GTE_VZ0);
    gte_mtc2(t2, GTE_VXY1);
    gte_mtc2(t3, GTE_VZ1);
    gte_mtc2(t4, GTE_VXY2);
    gte_mtc2(t5, GTE_VZ2);
    gte_mfc2(z0, GTE_SZ1);
    gte_mfc2(z1, GTE_SZ2);
    gte_mfc2(z2, GTE_SZ3);
    z0 >>= 5;
    gte_rtpt();
    sz[-3] = z0;
    sz[-2] = z1 >> 5;
    sz[-1] = z2 >> 5;
    src += 6;
    n -= 3;
    sxy += 3;
    sz += 3;
    if (n >= 0) {
        goto loop;
    }
last:
    gte_swc2(GTE_SXY0, sxy, -12);
    gte_swc2(GTE_SXY1, sxy, -8);
    gte_swc2(GTE_SXY2, sxy, -4);
    gte_mfc2(z0, GTE_SZ1);
    gte_mfc2(z1, GTE_SZ2);
    gte_mfc2(z2, GTE_SZ3);
    sz[-3] = z0 >> 5;
    sz[-2] = z1 >> 5;
    sz[-1] = z2 >> 5;
    r = n + 2;
rest:
    if (r < 0) {
        return;
    }
    gte_lwc2(GTE_VXY0, src, 0);
    gte_lwc2(GTE_VZ0, src, 4);
    if (r != 0) {
        gte_lwc2(GTE_VXY1, src, 8);
        gte_lwc2(GTE_VZ1, src, 12);
        gte_nop();
        gte_rtpt();
        sxy += 2;
        sz += 2;
        gte_swc2(GTE_SXY0, sxy, -8);
        gte_swc2(GTE_SXY1, sxy, -4);
        gte_mfc2(z0, GTE_SZ1);
        gte_mfc2(z1, GTE_SZ2);
        sz[-2] = z0 >> 5;
        sz[-1] = z1 >> 5;
        gte_nop();
        gte_nop();
    } else {
        gte_nop();
        gte_rtps();
        sxy += 1;
        sz += 1;
        gte_swc2(GTE_SXY2, sxy, -4);
        gte_mfc2(z0, GTE_SZ3);
        gte_nop();
        sz[-1] = z0 >> 5;
    }
}
#else
INCLUDE_ASM(vec_project_list);
#endif

#ifdef C_EQUIVALENT
/* Rotates a list of n 8-byte vectors (VXY0 at word 0, VZ0 at word 1) by the rotation matrix RT of the GTE (MVMVA, no
   translation, sf 1), IR1..IR3 stored as three s16 (step 8 in the output). One vector more than the list is read, as
   in the original. */
void func_8010EA9C(s32 *src, s16 *dst, s32 n)
{
    s32 x;
    s32 z;
    s32 ir1;
    s32 ir2;
    s32 ir3;

    x = src[0];
    if (n <= 0) {
        return;
    }
    z = src[1];
    do {
        gte_mtc2(x, GTE_VXY0);
        gte_mtc2(z, GTE_VZ0);
        src += 2;
        gte_mvmva(1, 0, 0, 3, 0);
        x = src[0];
        z = src[1];
        dst += 4;
        n--;
        gte_mfc2(ir1, GTE_IR1);
        gte_mfc2(ir2, GTE_IR2);
        gte_mfc2(ir3, GTE_IR3);
        dst[-4] = ir1;
        dst[-3] = ir2;
        dst[-2] = ir3;
    } while (n > 0);
}
#else
INCLUDE_ASM(func_8010EA9C);
#endif

s32 frame_time_up(void);

#ifndef PORT_PS1
void ot_compact(void)
{
    s32 *g;
    s32 *p;
    s32 *q;
    s32 n;
    s32 k;
    s32 a;

    g = (s32 *)ot_current;
    p = (s32 *)FIELD(g, s32, 0x10);
    n = 1 << FIELD(g, s32, 0);
    q = 0;
    k = 0;
    if (n > 0) {
        do {
            if (frame_time_up() != 0)
                break;
            a = *p;
            if (((u32)a & 0xFFFFFF) == (((u32)p - 4) & 0xFFFFFF)) {
                if (q == 0)
                    q = p;
            } else {
                if (q != 0) {
                    *q = a;
                    q = 0;
                }
            }
            k++;
            p--;
        } while (k < n);
    }
}
#endif

u32 costume_slot_valid_test(s32 arg0) {
    return (u32) ~(s8) D_8001110C[arg0] >> 0x1F;
}

void fighter_model_id_set(Player *p)
{
    u16 v = AS(u16, p->id_costume);
#ifdef PORT_PS1
    if (v < PORT_COSTUMES)
#else
    if (v < 0x110)
#endif
        p->charno = (s8)D_8001110C[(s16)v];
    else
        p->charno = -1;
}

/* Looks for the byte c in the table D_8001110C, stores its index at +0x16 (0 when it is not there) and the character
   at +0x1E. */
void player_find_char(Player *p, s32 c)
{
    s32 i;
    u16 v;

    AS(u16, p->id_costume) = 0;
    for (i = 0; i < 0x110; i++) {
        if (c == (s8)D_8001110C[i]) {
            AS(u16, p->id_costume) = i;
            break;
        }
    }
    v = AS(u16, p->id_costume);
    if (v < 0x110) {
        p->charno = (s8)D_8001110C[(s16)v];
    } else {
        p->charno = -1;
    }
}

u8 table_byte_80194364_get(s32 arg0) {
    return D_80194364[arg0];
}

u8 char_shadow_model_id_get(Player *p)
{
    s32 v = p->charno;
    if ((u32)v < 0x7D)
        return D_801943D8[v];
    return 0;
}

u8 char_hand_pose_default_get(Player *p)
{
    s32 v = p->charno;
    if ((u32)v < 0x7D)
        return D_80194458[v];
    return 0;
}

u8 char_hand_pose_hit_get(Player *p)
{
    s32 v = p->charno;
    if ((u32)v < 0x7D)
        return D_801944D8[v];
    return 0;
}

u8 char_hand_pose_alt_get_maybe(Player *p)
{
    s32 v = p->charno;
    if ((u32)v < 0x7D)
        return D_80194558[v];
    return 0;
}

u8 char_face_idle_get(Player *p)
{
    s32 v = p->charno;
    if ((u32)v < 0x7D)
        return D_801949C0[v];
    return 0;
}

u8 char_face_move_flag_get_maybe(Player *p)
{
    s32 v = p->charno;
    if ((u32)v < 0x7D)
        return D_80194A40[v];
    return 0;
}

u8 char_face_move_attr_get_maybe(Player *p)
{
    s32 v = p->charno;
    if ((u32)v < 0x7D)
        return D_80194AC0[v];
    return 0;
}

void fighter_move_prev_save(Player *);
s32 anim_blend_pose(Player *);
void fighter_blend_delta_set(Player *);
void fighter_blend_counter_step(Player *);
s32 fighter_blend_next_move_start(Player *);
s32 fighter_anim_tail_frames_maybe(Player *);

void fighter_blend_update(Player *p)
{
    s32 s1;
    s32 a1;
    s32 state;
    s32 i;
    u32 v;
    u8 *q;
    Move *m;

    if (fight_freeze_maybe == 0 && pause_request_maybe == 0) {
        if (pose_blend_hold_maybe[0] != 0) {
            pose_blend_hold_maybe[0]--;
            fighter_move_prev_save(p);
            i = 2;
            q = (u8 *)p + 4;
            p->unk_17AC = 0;
            p->unk_17A8 = 0;
            p->unk_1A44 = 0;
            p->unk_1A4C = 0;
            AS(u16, p->unk_1A50) = 0;
            do {
                FIELD(q, u16, 0x1A3C) = 0;
                i--;
                q -= 2;
            } while (i >= 0);
            goto f08c;
        }
        if (replay_playing != 0)
            goto f08c;

        a1 = 0;
        m = p->move;
        p->unk_17AC = 0;
        v = m->flags;
        s1 = a1;
        if ((v & 1) || p->hit_this_move || (v & 0x180) ||
            ((p->unk_17B4->flags & 0x40) && (v & 0x40))) {
            a1 = 1;
        }
        if ((p->move->flags & 2) || AS(u16, p->unk_15A) ||
            (p->move->active_start != 0 &&
             !(p->anim_frame > p->move->active_end)) ||
            p->air_hits != 0 ||
            (p->in_air != 0 && p->hit_this_move != 0)) {
            s1 = 1;
        }
        if (p->got_hit != 0) {
            s1 = 1;
            a1 = s1;
        }

        state = p->unk_17A8;
        if (state == 1)
            goto efc0;
        if (state < 2)
            goto f02c;
        if (state == 2)
            goto efe0;
        if (state == 3)
            goto effc;
        goto f02c;

efc0:
        if (p->unk_1A4C == 0)
            goto f028;
        if (a1 == 0)
            goto f034;
        p->unk_17A8 = 0;
        goto f02c;

efe0:
        if (p->unk_1A4C == p->unk_1A44)
            goto f028;
        goto f020;

effc:
        if (p->unk_1A4C == p->unk_1A44)
            goto f028;
        if (p->anim_new != 0)
            goto f028;
f020:
        if (s1 == 0)
            goto f02c;

f028:
        p->unk_17A8 = 0;

f02c:
        if (a1 != 0)
            goto f044;

f034:
        if (anim_blend_pose(p) != 0)
            goto f08c;

f044:
        state = p->unk_17A8;
        if (state == 1)
            goto f08c;
        if (s1 != 0)
            goto f08c;
        if (state == 2)
            goto f08c;
        if (fighter_blend_next_move_start(p) != 0)
            goto f08c;
        if (p->unk_17A8 != 0)
            goto f08c;
        fighter_anim_tail_frames_maybe(p);

f08c:
        if (p->unk_17AC != 0) {
            fighter_blend_delta_set(p);
        } else {
            fighter_blend_counter_step(p);
        }
    }
    p->unk_17B4 = p->move;
    p->unk_179E = p->unk_022;
    p->unk_17BC = p->anim_frame;
}

s32 anim_blend_pose(Player *p)
{
    s32 a3, lim, cur, n, c1;

    if ((s32)p->unk_17B4 == (s32)p->move && p->move_change_kind != 3)
        return 0;
    if (p->anim_new != 0 || (s32)p->unk_17B4 != (s32)p->move) {
        cur = p->anim_frame;
        a3 = p->move->frames - cur;
        lim = 0;
        if (a3 < 0)
            a3 = 0;
        if (a3 != 0) {
            if (p->move->active_start != 0) {
                n = p->move->active_start;
                if (cur < n - 1) {
                    c1 = cur + 1;
                    lim = n - c1;
                    if (lim >= 0x11)
                        lim = 0x10;
                }
            } else {
                lim = 4;
                if (p->held < 0)
                    lim = 0x10;
            }
        }
        if (a3 < lim)
            lim = a3;
        if (lim >= 2) {
            p->unk_17AC = 1;
            p->unk_17A8 = 1;
            p->unk_17B0 = lim;
        }
    }
    return p->unk_17AC;
}

s16 fighter_transition_frame_get(Player *p, s16 n);
void anim_decode_count57_scaled_pair(s32, void *, s32, Player *);
void func_8010D5B0(void *, void *);
Move *move_ptr_get(Player *p, s16 n);

typedef struct {
    s16 v[4];
} SVec8;

void fighter_blend_delta_set(Player *p)
{
    SVec8 b;
    MATRIX c;
    SVec8 a;
    MATRIX o1;
    MATRIX o2;
    u16 *s1;
    u16 *s0;
    s32 i;
    s32 j;
    s16 *d;
    s16 *q;
    u16 *x;
    u16 *y;
    Move *m;
    s32 st;

    m = p->move;
    switch (p->unk_17A8) {
    case 1:
        if (replay_playing != 0) {
            p->unk_1A4C = p->unk_1A44 - 1;
        } else {
            p->unk_1A54 = p->unk_17B4;
            p->unk_1A58 = p->move;
            p->unk_1A5C = (u8)p->prev_anim_frame - 1;
            p->unk_1A44 = p->unk_17B0;
            p->unk_1A4C = p->unk_1A44 - 1;
            p->unk_1A5D = (u8)p->anim_frame - 1;
        }
        break;
    case 2:
        if (replay_playing == 0) {
            p->unk_1A54 = m;
            p->unk_1A5C = (u8)p->move_frame;
            p->unk_1A58 = move_ptr_get(p, p->next_move_no);
            p->unk_1A5D = ((s16 (*)(Player *))fighter_transition_frame_get)(p);
            st = p->unk_17B0;
            p->unk_1A4C = 0;
            p->unk_1A44 = st;
        } else {
            p->unk_1A4C = 0;
        }
        break;
    case 3:
        if (replay_playing != 0) {
            p->unk_1A4C = 0;
        } else {
            u8 t = m->frames;
            p->unk_1A54 = m;
            if (p->frame_step > 0)
                p->unk_1A5C = t;
            else
                p->unk_1A5C = 0;
            p->unk_1A58 =
                move_ptr_get(p, p->move->move_no);
            st = p->unk_17B0;
            p->unk_1A5D = 0;
            p->unk_1A4C = 0;
            p->unk_1A44 = st;
        }
        break;
    }

    switch (p->unk_17A8) {
    case 1:
        s0 = (u16 *)0x1F800072;
        anim_decode_count57_scaled_pair(p->unk_1A58->anim, (void *)0x1F800072,
                      p->unk_1A5D, p);
        i = 0;
        q = (s16 *)p;
    l1:
        i++;
        FIELD(q, s16, 0x1A3C) = FIELD(q, u16, 0x179C) - *s0++;
        q++;
        if (i < 3)
            goto l1;
        i = 0;
        do {
            b.v[0] = -*s0++;
            b.v[1] = -*s0++;
            b.v[2] = *s0++;
            func_8010D5B0(&b, &c);
            d = (s16 *)((u8 *)p + 0x17FC + i * 0x20);
            y = (u16 *)((u8 *)p + 0x155C + i * 0x20);
            x = (u16 *)c.m;
            j = 0;
            do {
                j++;
                *d = *y - *x; d++; y++; x++;
            } while (j < 9);
            i++;
        } while (i < 18);
        break;
    case 2:
    case 3:
        s1 = (u16 *)0x1F800000;
        s0 = (u16 *)0x1F800072;
        anim_decode_count57_scaled_pair(p->unk_1A54->anim, s1,
                      p->unk_1A5C, p);
        i = 0;
        anim_decode_count57_scaled_pair(p->unk_1A58->anim, (void *)0x1F800072,
                      p->unk_1A5D, p);
        q = (s16 *)p;
        do {
            i++;
            FIELD(q, s16, 0x1A3C) = *s0++ - *s1++;
            q++;
        } while (i < 3);
        i = 0;
        do {
            a.v[0] = -*s1++;
            a.v[1] = -*s1++;
            a.v[2] = *s1++;
            func_8010D5B0(&a, &o1);
            a.v[0] = -*s0++;
            a.v[1] = -*s0++;
            a.v[2] = *s0++;
            func_8010D5B0(&a, &o2);
            d = (s16 *)((u8 *)p + 0x17FC + i * 0x20);
            y = (u16 *)o2.m;
            x = (u16 *)o1.m;
            j = 0;
            do {
                j++;
                *d = *y - *x; d++; y++; x++;
            } while (j < 9);
            i++;
        } while (i < 18);
        break;
    }
}

void fighter_move_prev_save(Player *);
void fighter_blend_delta_set(Player *);

void fighter_blend_update_select(Player *p)
{
    s32 i;
    s32 *t;
    s32 s;
    s32 a;
    s32 g;
    u8 *q;
    Move *m;

    g = fight_freeze_maybe;
    p->frame_step = 1;
    if (g == 0) {
        if (pose_blend_hold_maybe[0] != 0 || ((s32 *)D_802E05D8)[p->slot] != 0) {
            if (pose_blend_hold_maybe[0] > 0) {
                pose_blend_hold_maybe[0] -= 1;
            }
            t = (s32 *)D_802E05D8;
            t += p->slot;
            if (*t > 0) {
                *t = *t - 1;
            }
            fighter_move_prev_save(p);
            i = 2;
            q = (u8 *)p + 4;
            p->unk_17AC = 0;
            p->unk_17A8 = 0;
            p->unk_1A44 = 0;
            p->unk_1A4C = 0;
            AS(u16, p->unk_1A50) = 0;
            do {
                FIELD(q, u16, 0x1A3C) = 0;
                i--;
                q -= 2;
            } while (i >= 0);
            goto f788;
        }
        s = p->unk_17A8;
        p->unk_17AC = 0;
        if (s == 1)
            goto f6b0;
        if (s < 2)
            goto f720;
        if (s == 2)
            goto f6c8;
        if (s == 3)
            goto f6f8;
        goto f720;
f6b0:
        if (p->unk_1A4C != 0)
            goto f720;
        p->unk_17A8 = 0;
        goto f720;
f6c8:
        if (p->unk_1A4C != p->unk_1A44)
            goto f720;
        p->unk_17A8 = 0;
        goto f720;
f6e4:
        p->unk_17AC = 1;
        p->unk_17A8 = 1;
        p->unk_17B0 = 0x10;
        goto f788;
f6f8:
        if (p->unk_1A4C == p->unk_1A44)
            goto f71c;
        if (p->anim_new == 0)
            goto f720;
f71c:
        p->unk_17A8 = 0;
f720:
        m = p->move;
        a = m->frames;
        if (p->unk_17B4 != m) {
            if (p->move_no != p->unk_152)
                goto f6e4;
        }
        if (p->unk_17A8 != 3) {
            s32 d;
            d = a - p->anim_frame;
            if (d < 0x10) {
                d += 1;
                if (d >= 2) {
                    p->unk_17A8 = 3;
                    p->unk_17AC = 1;
                    p->unk_17B0 = d;
                }
            }
        }
f788:
        if (p->unk_17AC != 0) {
            fighter_blend_delta_set(p);
        } else {
            switch (p->unk_17A8) {
            case 0:
                p->unk_1A4C = 0;
                p->unk_1A44 = 0;
                goto end;
            case 1: {
                s32 w = p->unk_1A4C;
                if (w > 0) {
                    p->unk_1A4C = w - 1;
                    goto end;
                }
                if (w < 0) {
                    p->unk_1A4C = 0;
                    goto end;
                }
                goto end;
            }
            case 2:
            case 3: {
                s32 v;
                s32 u;
                v = p->unk_1A4C;
                u = p->unk_1A44;
                if (v < u) {
                    p->unk_1A4C = v + 1;
                    goto end;
                }
                if (u < v) {
                    p->unk_1A4C = u;
                }
                break;
            }
            }
        }
    }
end:
    p->unk_17B4 = p->move;
    p->unk_179E = p->unk_022;
    p->unk_17BC = p->anim_frame;
    AS(u16, p->unk_152) = AS(u16, p->move_no);
}

void fighter_move_prev_save(Player *p)
{
    p->unk_17B4 = p->move;
    p->unk_179E = p->unk_022;
    p->unk_17BC = p->anim_frame;
}

void fighter_blend_counter_step(Player *p)
{
    s32 v;
    s32 t;

    switch (p->unk_17A8) {
    case 0:
        p->unk_1A4C = 0;
        p->unk_1A44 = 0;
        return;
    case 1: {
        s32 w = p->unk_1A4C;
        if (w > 0) {
            p->unk_1A4C = w - 1;
            return;
        }
        if (w < 0) {
            p->unk_1A4C = 0;
            return;
        }
        return;
    }
    case 2:
    case 3:
        v = p->unk_1A4C;
        t = p->unk_1A44;
        if (v < t) {
            p->unk_1A4C = v + 1;
            return;
        }
        if (t < v) {
            p->unk_1A4C = t;
        }
        break;
    }
}

Move *move_ptr_get(Player *p, s16 n);
s16 fighter_transition_frame_get(Player *p, s16 n);

s32 fighter_blend_next_move_start(Player *p)
{
    Move *m;
    Move *q;
    s32 v;
    s32 a;

    if (p->move_rec != 0 && p->move_change_kind != 3 &&
        p->anim_frame < p->move_frame) {
        q = move_ptr_get(p, p->next_move_no);
        v = p->anim_frame;
        p->unk_17B0 = p->move_frame - v + 1;
        m = p->move;
        if (m->active_end < v) {
            if (q->active_start != 0) {
                a = fighter_transition_frame_get(p, v) + 1;
                if (!(a < q->active_start) && !(q->active_end < a)) {
                    p->unk_17B0 = 0;
                }
            }
        } else {
            p->unk_17B0 = 0;
        }
        if (p->unk_17B0 < 2) {
            p->unk_17B0 = 0;
        } else {
            p->unk_17A8 = 2;
            p->unk_17AC = 1;
        }
    }
    return p->unk_17AC;
}

s32 fighter_anim_tail_frames_maybe(Player *p)
{
    Move *m;
    u8 t;
    s16 a;
    s32 v;
    s32 var;

    m = p->move;
    t = m->frames;
    if (p->move_rec == 0) {
        a = p->anim_frame;
        v = t - a;
        if (v < 0x10) {
            var = v + 1;
            if (p->frame_step <= 0)
                var = a;
            if (var >= 2) {
                p->unk_17A8 = 3;
                p->unk_17AC = 1;
                p->unk_17B0 = var;
            }
        }
    }
    return p->unk_17AC;
}

void fighter_blend_reset(Player *);

void players_blend_reset_all(void)
{
    s32 i;
    Player *p;

    i = 0;
    pose_blend_hold_maybe[0] = 0x14;
    p = players;
    do {
        fighter_blend_reset(p);
        i++;
        p++;
#ifdef PORT_PS1
    } while (i < 4);                    /* Unknown's wolf (player_5) has no memory here: the replay record follows */
#else
    } while (i < 5);
#endif
}

void fighter_blend_reset(Player *);

void fighter_blend_reset_hold20(Player *p)
{
    pose_blend_hold_maybe[0] = 0x14;
    fighter_blend_reset(p);
}

void fighter_blend_reset(Player *);

void fighter_blend_reset_hold_set(Player *p, s32 a1)
{
    pose_blend_hold_maybe[0] = a1;
    fighter_blend_reset(p);
}

void fighter_move_prev_save(Player *);

void fighter_blend_reset(Player *p)
{
    s32 i;
    u8 *q;

    fighter_move_prev_save(p);
    i = 2;
    q = (u8 *)p + 4;
    p->unk_17AC = 0;
    p->unk_17A8 = 0;
    p->unk_1A44 = 0;
    p->unk_1A4C = 0;
    AS(u16, p->unk_1A50) = 0;
    do {
        FIELD(q, u16, 0x1A3C) = 0;
        i--;
        q -= 2;
    } while (i >= 0);
}

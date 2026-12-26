/* Fight: functions 80102A38-80105B34 of the arcade program. */
#include "common.h"

extern u8 cmd_codes[];
extern u8 D_80010A14[];
extern u8 D_80010A20[];

u8 *command_ptr_get(u16 a)
{
    u32 v = a;
    u8 *r;
    if (v <= 0x800E) {
        switch (v) {
        case 0x8001:
            r = D_80010A14;
            break;
        case 0x8002:
            r = D_80010A20;
            break;
        default:
            r = NULL;
            break;
        }
    } else {
        r = cmd_codes - 0x1001E + v * 2;
    }
    return r;
}

void pads_combo_scene10_set(void)
{
    s32 v;

    v = *(s32 *)pad_held_maybe & *(s32 *)p2_pad_held_maybe;
    if ((v & 0x380) == 0x380) {
        *(s16 *)D_8024356A = 0xA;
        *(s16 *)D_80243580 = 0;
    }
}

extern s32 D_80242EB8;

void func_80102ACC(void)
{
    D_80242EB8 = 0;
}

void func_80102AD8(void) {
    D_80242EB8 = 1;
}

void scene11_nop(void)
{
}

void OpenTIM(void *);
void ReadTIM(void *);
void DrawSync(s32);
void LoadImage(void *, u32);
s32 rom_read_sync(u32, u32, s32);
void SetPolyFT4_maybe(void *);

typedef struct {
    u8 b[13];
} Uv13;

void sword_glow_init_maybe(Player *pl)
{
    struct {
        u32 mode;
        RECT *crect;
        u32 caddr;
        RECT *prect;
        u32 paddr;
    } tim;
    RECT rc;
    u8 tbuf[0x244];
    u16 st;
    s16 t;
    s16 idx;
    s32 i;
    s32 off;
    s32 tpage;
    s32 clut;
    POLY_FT4 *base;
    Uv13 *uv;
    s32 rv;

    if (*(s16 *)D_8024356A == 5)
        return;
    st = pl->unk_1268;
    if (!(st & 8) && !(*(s32 *)&pl->table == 0xF0004 && !(st & 0x100)) &&
        pl->character != 0x21)
        return;
    idx = pl->slot;
    if (idx == 4)
        return;

    *(u16 *)((idx << 1) + (u32)D_80243610) = 0;
#ifdef PORT_PS1
    if (port_glow_loaded >> (pl->unk_11EE >> 4) & 1)    /* already in the textures of the fighter: no disc read */
        goto loaded;
#endif
    rom_read_sync((u32)tbuf, 0x0421DC0C, 0x244);
    OpenTIM(tbuf);
    ReadTIM(&tim);

    rc = *tim.prect;
    rc.x += pl->unk_11E8;
    rc.y += pl->unk_11EA;
    LoadImage(&rc, tim.paddr);
    DrawSync(0);

    {
        RECT *r2 = &rc;
        *r2 = *tim.crect;
        rc.x += pl->unk_11EC;
        rc.y += pl->unk_11EE;
        LoadImage(r2, tim.caddr);
    }
    DrawSync(0);
#ifdef PORT_PS1
    if (*(s16 *)D_8024356A == 4)
        port_glow_loaded |= 1 << (pl->unk_11EE >> 4);
loaded:
#endif

    t = pl->charno;
    if (t == 8) {
        { s32 k = pl->slot << 2; *(u8 **)(k + (u32)D_80243618) = D_80193A44; }
    } else if (t == 9) {
        { s32 k = pl->slot << 2; *(u8 **)(k + (u32)D_80243618) = D_80193A44; }
    } else if (t == 0x4F) {
        { s32 k = pl->slot << 2; *(u8 **)(k + (u32)D_80243618) = D_80193A44; }
    } else if (t == 0x1E) {
        goto a64;
    } else if (t == 0x1F) {
        goto a64;
    } else if (t == 0x65) {
a64:
        { s32 k = pl->slot << 2; *(u8 **)(k + (u32)D_80243618) = D_80193A64; }
    }
    off = 0x40;

    tpage = (0 << 7) | (1 << 5) | (((pl->unk_11EA + off) & 0x100) >> 4) |
            (((pl->unk_11E8 + 0xC0) & 0x3FF) >> 6) |
            (((pl->unk_11EA + off) & 0x200) << 2);
    clut = ((pl->unk_11EE + 7) << 6) | ((pl->unk_11EC >> 4) & 0x3F);
    if (pl->unk_11F8 != 0)
        off = 0xC0;

    i = 0;
    base = (POLY_FT4 *)(pl->slot * 0x320 + D_802C2230);
    uv = (Uv13 *)D_801939C0;
    do {
        SetPolyFT4_maybe(base);
        t = pl->charno;
        if (t == 8) {
            base->r0 = 0x10;
            base->g0 = 0x28;
            base->b0 = 0;
        } else if (t == 9) {
            base->r0 = 0x40;
            base->g0 = 0x20;
            base->b0 = 0;
        } else if (t == 0x4F) {
            base->r0 = 0;
            base->g0 = 0x10;
            base->b0 = 0x50;
        } else if (pl->character == 0x21) {
            base->r0 = 0x40;
            base->g0 = 0x40;
            base->b0 = 0xC0;
        } else {
            base->r0 = 0x28;
            base->g0 = 0x18;
            base->b0 = 0;
        }
        base->u0 = uv[i].b[4];
        base->v0 = uv[i].b[5] + off;
        base->u1 = uv[i].b[6];
        base->v1 = uv[i].b[7] + off;
        base->u2 = uv[i].b[8];
        base->v2 = uv[i].b[9] + off;
        base->u3 = uv[i].b[0xA];
        base->v3 = uv[i].b[0xB] + off;
        base->tpage = tpage;
        base->clut = clut;
        base->code |= 2;
        i++;
        base++;
    } while (i < 10);

    i = 0;
    base = (POLY_FT4 *)(pl->slot * 0x320 + D_802C23C0);
    uv = (Uv13 *)D_801939C0;
    do {
        SetPolyFT4_maybe(base);
        t = pl->charno;
        if (t == 8) {
            base->r0 = 0x20;
            base->g0 = 0x40;
            base->b0 = 0;
        } else if (t == 9) {
            rv = 0x60;
            goto tail9;
        } else if (t == 0x4F) {
            base->g0 = 0x14;
            base->r0 = 0;
            base->b0 = 0xA0;
        } else if (pl->character == 0x21) {
            base->r0 = 0x40;
            base->g0 = 0x40;
            base->b0 = 0xC0;
        } else {
            rv = 0x50;
tail9:
            base->r0 = rv;
            base->g0 = 0x28;
            base->b0 = 0;
        }
        base->u0 = uv[i].b[4];
        base->v0 = uv[i].b[5] + off;
        base->u1 = uv[i].b[6];
        base->v1 = uv[i].b[7] + off;
        base->u2 = uv[i].b[8];
        base->v2 = uv[i].b[9] + off;
        base->u3 = uv[i].b[0xA];
        base->v3 = uv[i].b[0xB] + off;
        base->tpage = tpage;
        base->clut = clut;
        base->code |= 2;
        i++;
        base++;
    } while (i < 10);
}

void hand_pose_request(Player *, s32, s32, s32);
void gte_mat_compose_set(u8 *, void *);
void vec_project_list(u8 *, void *, void *, s32);
s32 ratan2(s32 dx, s32 dy);

typedef struct {
    s16 x, y;
} Pt;

void sword_glow_draw_maybe(Player *p)
{
    Pt P[18];
    s16 len[4];
    u16 ang[4];
    Pt seg[2];
    s16 *slot;
    u8 *tbl;
    u8 *rec;
    u8 *tb;
    u8 *base;
    POLY_FT4 *prim;
    u32 *ot;
    u32 *e;
    s32 i, s1, t3, a, t;
    u16 f;
    u8 *pb;
    s32 o1, o2;
    s16 *sn;
    s16 *sl;
    Pt *pp;
    u32 msk;

    if (*(s16 *)D_8024356A == 5)
        return;

    f = p->unk_1268;
    if (!((f & 0x8) != 0 ||
          (*(s32 *)&p->table == 0xF0004 && (f & 0x100) == 0) ||
          (p->character == 0x21 &&
           (p->table == 4 || p->table == 0x1A))))
        return;

    if (p->character == 0x21) {
        s16 *sl = (s16 *)D_80243610;
        slot = sl + p->slot;
        if (*slot < 0x100)
            *slot = *slot + 0x20;

        if (p->table == 0x1A) {
            hand_pose_request(p, 2, 1, 1);
            gte_mat_compose_set((u8 *)world_matrix, (u8 *)p + 0xC58);
            {
                s32 v = -(sl[p->slot] * 0x1EA);
                u8 *t = D_80193A84;
                FIELD(t, s16, 0x1C) = v / 256 - 0x14;
                vec_project_list(t, &P[1], len, 4);
            }
        } else {
            hand_pose_request(p, 1, 1, 1);
            gte_mat_compose_set((u8 *)world_matrix, (u8 *)p + 0xD98);
            {
                s32 v = sl[p->slot] * 0x3B6;
                u8 *t = D_80193AA4;
                FIELD(t, s16, 0x1C) = v / 256 + 0x14;
                vec_project_list(t, &P[1], len, 4);
            }
        }
        if (len[0] != 0)
            s1 = 0x4B0 / len[0];
        else
            s1 = 0x4B0;
    } else {
        gte_mat_compose_set((u8 *)world_matrix, (u8 *)p + 0xD98);
        {
            void *r5 = &P[1];
            s16 *r6 = len;
            s32 n = p->slot;
            vec_project_list(((u8 **)D_80243618)[n], r5, r6, 4);
        }
        if (len[0] != 0)
            s1 = 0x7D0 / len[0];
        else
            s1 = 0x7D0;
    }

    i = 0;
    pb = (u8 *)P;
    sn = sin_table;
    o1 = 4;
    o2 = 8;
    for (; i < 2; i++) {
        a = ratan2(((Pt *)(pb + o2))->x - ((Pt *)(pb + o1))->x, ((Pt *)(pb + o2))->y - ((Pt *)(pb + o1))->y);
        {
            s32 m; s32 k = (a & 0xFFF) + 0x400; m = sn[k] * s1;
            ang[i] = a;
            seg[i].x = m / 4096;
        }
        seg[i].y = (sn[ang[i] & 0xFFF] * s1) / 4096;
        o1 += 8;
        o2 += 8;
    }
    P[0].x = P[1].x - seg[0].y;
    P[0].y = P[1].y - seg[0].x;
    P[5].x = P[4].x + seg[1].y;
    P[5].y = P[4].y + seg[1].x;
    i = 0;
    t3 = i;
    for (; i < 6; i++) {
        if (i >= 3)
            t3 = 1;
        P[6 + i].x = P[i].x + seg[t3].x;
        P[6 + i].y = P[i].y - seg[t3].y;
        P[12 + i].x = P[i].x - seg[t3].x;
        P[12 + i].y = P[i].y + seg[t3].y;
    }

    i = 0;
    pp = P;
    msk = 0xFFFFFF;
    tb = D_801939C0;
    {
        s32 q = p->slot * 800;
        s32 b = ot_active_buffer * 400 + (s32)D_802C2230;
        prim = (POLY_FT4 *)(q + b);
        base = (u8 *)b;
    }
    rec = tb;
    ot = ((u32 **)ot_current)[1];
    do {
        if (p->character == 0x21) {
            if (i == 0) {
                rec = tb + 0x27;
                i = 3;
            } else if (i == 5) {
                rec = tb + 0x68;
                i = 8;
            }
            prim = (POLY_FT4 *)(p->slot * 800 + (s32)base) + i;
        }
        prim->x0 = *(s16 *)((u32)pp + (rec[0] << 2));
        prim->y0 = *(s16 *)((u32)pp + (rec[0] << 2) + 2);
        prim->x1 = *(s16 *)((u32)pp + (rec[1] << 2));
        prim->y1 = *(s16 *)((u32)pp + (rec[1] << 2) + 2);
        prim->x2 = *(s16 *)((u32)pp + (rec[2] << 2));
        prim->y2 = *(s16 *)((u32)pp + (rec[2] << 2) + 2);
        prim->x3 = *(s16 *)((u32)pp + (rec[3] << 2));
        i++;
        prim->y3 = *(s16 *)((u32)pp + (rec[3] << 2) + 2);
        t = len[rec[0xC]];
        rec += 13;
        e = (u32 *)(((t - 8) & 0x3FF) * 4 + (u32)ot);
        prim->tag = (*e & msk) | 0x09000000;
        *e = (*e & 0xFF000000) | ((u32)prim & msk);
        prim++;
    } while (i < 10);
}

void fighter_quad_strip_f001a_init_maybe(Player *a, s32 arg1, s32 arg2);
void SetPolyFT4_maybe(void *);

void fighter_quad_strip_f0004_init_maybe(Player *a)
{
    s32 a1;
    s32 a2;
    s32 s4;
    s32 s5;
    s32 fp;
    s32 i;
    s32 v;
    s32 k80;
    u16 t;
    s32 tpage;
    s32 clut;
    u8 *p;
    u8 *src;
    u8 *base;
    u8 tmp;
    s32 cy;

    s5 = 0;
    if (*(s32 *)&a->table != 0xF0004) {
        ((void (*)(Player *))fighter_quad_strip_f001a_init_maybe)(a);
        return;
    }

    s4 = 0;
    cy = 0;
    v = a->charno;
    a1 = s4;
    if (v == 0x1E) {
        a2 = 0x10;
    } else if (v == 0x1F) {
        a2 = 0x60;
    } else if (v == 0x64) {
        goto both;
    } else if (v == 0x65) {
        a2 = 0;
        a1 = 1;
        s5 = a1;
    } else if (v == 0x6B) {
both:
        a2 = 0;
        s4 = 0x40;
        a1 = 1;
    }

    fp = 0;
    if (AS(u16, a->slot) & 1) {
        s4 += 0x80;
    }

    k80 = 0x80;
    base = D_802C2870;
    t = a->unk_11EA;
    tpage = (a1 << 7) | ((t & 0x100) >> 4) |
            ((a->unk_11E8 & 0x3FF) >> 6) | ((t & 0x200) << 2);
    clut = ((cy + a->unk_11EE) << 6) |
           ((((s32)(a2 + a->unk_11EC)) >> 4) & 0x3F);

    do {
        i = 0;
        p = (u8 *)((AS(u16, a->slot) & 1) * 0x5A0 + (u32)base);
        src = D_80193E3C;
        do {
            SetPolyFT4_maybe(p);
            p[0xC] = src[4] >> s5;
            p[0xD] = src[5] + s4;
            p[0x14] = src[6] >> s5;
            p[0x15] = src[7] + s4;
            p[0x1C] = src[8] >> s5;
            i++;
            p[0x1D] = src[9] + s4;
            p[0x24] = src[10] >> s5;
            tmp = src[11];
            src += 12;
            p[4] = k80;
            p[5] = k80;
            p[6] = k80;
            *(u16 *)(p + 0x16) = tpage;
            p[0x25] = tmp + s4;
            *(u16 *)(p + 0xE) = clut;
            p += 0x28;
        } while (i < 0x12);
        fp++;
        base += 0x2D0;
    } while (fp < 2);
}

typedef struct Bytes4 {
    u8 b[4];
} Bytes4;

void gte_mat_compose_set(u8 *, void *);
void vec_project_list(u8 *, void *, void *, s32);
void fighter_quad_strip_f001a_draw_maybe(Player *);

void fighter_quad_strip_f0004_draw_maybe(Player *p)
{
    u32 *ptr;
    u32 *prim;
    u32 *ot;
    u32 *scr;
    u16 *zb;
    u32 *k;
    s32 i;
    u32 w;
    u32 p1, p2;
    u32 sum;
    u32 i0, i3;
    u32 code;
    u32 mask;
    Bytes4 b;
    u8 pad[0x20];

    {
        if (*(s32 *)&p->table == 0xF0004) {
            scr = (u32 *)0x1F800000;
            zb = (u16 *)0x1F8003C0;
            b = *(Bytes4 *)D_80242EBC;
            ot = ((u32 **)ot_current)[1];
            gte_mat_compose_set(world_matrix, (u8 *)p + 0xD98);
            vec_project_list(D_80193BC4, (void *)0x1F800000, (void *)0x1F8003C0, 0x14);
            ptr = (u32 *)D_80193E3C;
            i = 0;
            mask = 0xFFFFFF;
            prim = (u32 *)(((AS(u16, p->slot) & 1) * 0x5A0 + D_802C2870) + ot_active_buffer * 0x2D0);
            code = (D_802436A8[0] & mask) | 0x2C000000;
            do {
                w = *ptr;
                i0 = w >> 24;
                p1 = *(u32 *)((((w >> 16) & 0xFF) << 2) + (u32)scr);
                p2 = *(u32 *)((((w >> 8) & 0xFF) << 2) + (u32)scr);
                i3 = w & 0xFF;
                sum = *(u16 *)((i0 << 1) + (u32)zb) + *(u16 *)((i3 << 1) + (u32)zb);
                i0 = *(u32 *)((i0 << 2) + (u32)scr);
                i3 = *(u32 *)((i3 << 2) + (u32)scr);
                if ((s16)(p2 - i0) * (s16)((p1 >> 16) - (p2 >> 16)) - (s16)((p2 >> 16) - (i0 >> 16)) * (s16)(p1 - p2) > 0) {
                    sum = (sum >> 1) & 0x3FF;
                    k = (u32 *)((sum << 2) + (u32)ot);
                    prim[2] = i0;
                    prim[4] = p1;
                    prim[6] = p2;
                    prim[8] = i3;
                    prim[1] = code;
                    prim[0] = ((*k & mask) & mask) | 0x09000000;
                    *k = (*k & 0xFF000000) | ((u32)prim & mask);
                }
                i++;
                ptr += 3;
                prim += 10;
            } while (i < 0x12);
            return;
        }
        fighter_quad_strip_f001a_draw_maybe(p);
    }
}

void fighter_quad_strip_char21_init_maybe(Player *);
void SetPolyFT4_maybe(void *);

void fighter_quad_strip_f001a_init_maybe(Player *a, s32 arg1, s32 arg2)
{
    s32 a1;
    s32 a2;
    s32 s4;
    s32 s5;
    s32 fp;
    s32 i;
    s32 v;
    s32 k80;
    u16 t;
    s32 tpage;
    s32 clut;
    u8 *p;
    u8 *src;
    u8 *base;
    u8 tmp;
    s32 cy;

    a1 = arg1;
    a2 = arg2;
    s5 = 0;

    if (*(s32 *)&a->table != 0xF001A) {
        fighter_quad_strip_char21_init_maybe(a);
        return;
    }
    if (*(s16 *)D_8024356A == 5) {
        return;
    }

    s4 = 0;
    cy = 0;
    v = a->charno;
    if (v == 0x1E) {
        a2 = 0x10;
    } else if (v == 0x1F) {
        a2 = 0x60;
    } else if (v == 0x64) {
        goto both;
    } else if (v == 0x65) {
        a2 = 0;
        a1 = 1;
        s5 = a1;
    } else if (v == 0x6B) {
both:
        a2 = 0;
        s4 = 0x40;
        a1 = 1;
    }

    fp = 0;
    if (AS(u16, a->slot) & 1) {
        s4 += 0x80;
    }

    k80 = 0x80;
    base = D_802C2870;
    t = a->unk_11EA;
    tpage = ((a1 & 3) << 7) | ((t & 0x100) >> 4) |
            ((a->unk_11E8 & 0x3FF) >> 6) | ((t & 0x200) << 2);
    clut = ((cy + a->unk_11EE) << 6) |
           ((((s32)(a2 + a->unk_11EC)) >> 4) & 0x3F);

    do {
        i = 0;
        p = (u8 *)((AS(u16, a->slot) & 1) * 0x5A0 + (u32)base);
        src = D_80193F14;
        do {
            SetPolyFT4_maybe(p);
            p[0xC] = src[4] >> s5;
            p[0xD] = src[5] + s4;
            p[0x14] = src[6] >> s5;
            p[0x15] = src[7] + s4;
            p[0x1C] = src[8] >> s5;
            i++;
            p[0x1D] = src[9] + s4;
            p[0x24] = src[10] >> s5;
            tmp = src[11];
            src += 12;
            p[4] = k80;
            p[5] = k80;
            p[6] = k80;
            *(u16 *)(p + 0x16) = tpage;
            p[0x25] = tmp + s4;
            *(u16 *)(p + 0xE) = clut;
            p += 0x28;
        } while (i < 0x11);
        fp++;
        base += 0x2D0;
    } while (fp < 2);
}

typedef struct B4_80103E18 {
    u8 b[4];
} B4_80103E18;

void gte_mat_compose_set(u8 *, void *);
void vec_project_list(u8 *, void *, void *, s32);
void fighter_quad_strip_char21_draw_maybe(Player *);

void fighter_quad_strip_f001a_draw_maybe(Player *p)
{
    u32 *ptr;
    u32 *prim;
    u32 *ot;
    u32 *scr;
    u16 *zb;
    u32 *k;
    s32 i;
    u32 w;
    u32 p1, p2;
    u32 sum;
    u32 i0, i3;
    u32 code;
    u32 mask;
    B4_80103E18 b;

    if (*(s16 *)D_8024356A != 5) {
        if (*(s32 *)&p->table == 0xF001A) {
            scr = (u32 *)0x1F800000;
            zb = (u16 *)0x1F8003C0;
            b = *(B4_80103E18 *)D_80242EBC;
            ot = ((u32 **)ot_current)[1];
            gte_mat_compose_set(world_matrix, (u8 *)p + 0xC58);
            vec_project_list(D_80193C64, (void *)0x1F800000, (void *)0x1F8003C0, 0x11);
            ptr = (u32 *)D_80193F14;
            i = 0;
            mask = 0xFFFFFF;
            prim = (u32 *)(((AS(u16, p->slot) & 1) * 0x5A0 + D_802C2870) + ot_active_buffer * 0x2D0);
            code = (D_802436A8[0] & mask) | 0x2C000000;
            do {
                w = *ptr;
                i0 = w >> 24;
                p1 = *(u32 *)((((w >> 16) & 0xFF) << 2) + (u32)scr);
                p2 = *(u32 *)((((w >> 8) & 0xFF) << 2) + (u32)scr);
                i3 = w & 0xFF;
                sum = *(u16 *)((i0 << 1) + (u32)zb) + *(u16 *)((i3 << 1) + (u32)zb);
                i0 = *(u32 *)((i0 << 2) + (u32)scr);
                i3 = *(u32 *)((i3 << 2) + (u32)scr);
                if ((s16)(p2 - i0) * (s16)((p1 >> 16) - (p2 >> 16)) - (s16)((p2 >> 16) - (i0 >> 16)) * (s16)(p1 - p2) > 0) {
                    sum = (sum >> 1) & 0x3FF;
                    k = (u32 *)((sum << 2) + (u32)ot);
                    prim[2] = i0;
                    prim[4] = p1;
                    prim[6] = p2;
                    prim[8] = i3;
                    prim[1] = code;
                    prim[0] = ((*k & mask) & mask) | 0x09000000;
                    *k = (*k & 0xFF000000) | ((u32)prim & mask);
                }
                i++;
                ptr += 3;
                prim += 10;
            } while (i < 0x11);
            return;
        }
        fighter_quad_strip_char21_draw_maybe(p);
    }
}

void SetPolyFT4_maybe(void *);

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} Prim;

typedef struct {
    u8 pad[4];
    u8 u0, v0, u1, v1, u2, v2, u3, v3;
} UvRec;

void fighter_quad_strip_char21_init_maybe(Player *p)
{
    UvRec *tab;
    UvRec *src;
    Prim *prim;
    s32 tpage;
    s32 clut;
    s32 tx;
    s32 cx;
    s32 cy;
    s32 v;
    s32 ty;
    s32 i;
    s32 j;

    if (p->character != 0x21)
        return;
    if (*(s16 *)D_8024356A == 5)
        return;

    if (p->charno == 0x70) {
        cx = 0;
        cy = 2;
        tx = 0x98;
        v = cx;
        tab = (UvRec *)D_80193CEC;
    } else {
        cx = 0;
        cy = 1;
        tx = 0x98;
        v = 0x60;
        tab = (UvRec *)D_80193D94;
    }

    ty = v + p->unk_11EA;
    tpage = (((1) & 0x3) << 7) | (((0) & 0x3) << 5) | ((ty & 0x100) >> 4)
          | (((tx + p->unk_11E8) & 0x3FF) >> 6) | ((ty & 0x200) << 2);
    clut = ((cy + p->unk_11EE) << 6) | (((cx + p->unk_11EC) >> 4) & 0x3F);

    if (AS(u16, p->slot) & 1)
        v += 0x80;

    for (i = 0; i < 2; i++) {
        src = tab;
        prim = (Prim *)D_802C2870 + (AS(u16, p->slot) & 1) * 36 + i * 18;
        for (j = 0; j < 14; j++, prim++, src++) {
            SetPolyFT4_maybe(prim);
            prim->u0 = src->u0;
            prim->v0 = src->v0 + v;
            prim->u1 = src->u1;
            prim->v1 = src->v1 + v;
            prim->u2 = src->u2;
            prim->v2 = src->v2 + v;
            prim->u3 = src->u3;
            prim->v3 = src->v3 + v;
            prim->r0 = 0x80;
            prim->g0 = 0x80;
            prim->b0 = 0x80;
            prim->tpage = tpage;
            prim->clut = clut;
        }
    }
}

typedef struct B4_801042B0 {
    u8 b[4];
} B4_801042B0;

void gte_mat_compose_set(u8 *, void *);
void vec_project_list(u8 *, void *, void *, s32);

void fighter_quad_strip_char21_draw_maybe(Player *p)
{
    u32 *ptr;
    u32 *prim;
    u32 *ot;
    u32 *scr;
    u16 *zb;
    u32 *k;
    s32 i;
    u32 w;
    u32 p1, p2;
    u32 sum;
    u32 i0, i3;
    u32 code;
    u32 mask;
    B4_801042B0 b;

    if (*(s16 *)D_8024356A != 5 && p->character == 0x21 &&
        (p->table == 0x1A || p->table == 4)) {
        {
            zb = (u16 *)0x1F8003C0;
            b = *(B4_801042B0 *)D_80242EBC;
            ot = ((u32 **)ot_current)[1];
            scr = (u32 *)0x1F800000;
            if (p->table == 0x1A) {
                gte_mat_compose_set(world_matrix, (u8 *)p + 0xC58);
                vec_project_list(D_80193B44, (void *)0x1F800000, (void *)0x1F8003C0, 0x10);
            } else {
                gte_mat_compose_set(world_matrix, (u8 *)p + 0xD98);
                vec_project_list(D_80193AC4, (void *)0x1F800000, (void *)0x1F8003C0, 0x10);
            }
            ptr = (u32 *)D_80193D94;
            i = 0;
            mask = 0xFFFFFF;
            prim = (u32 *)(((AS(u16, p->slot) & 1) * 0x5A0 + D_802C2870) + ot_active_buffer * 0x2D0);
            code = (D_802436A8[0] & mask) | 0x2C000000;
            do {
                w = *ptr;
                i0 = w >> 24;
                p1 = *(u32 *)((((w >> 16) & 0xFF) << 2) + (u32)scr);
                p2 = *(u32 *)((((w >> 8) & 0xFF) << 2) + (u32)scr);
                i3 = w & 0xFF;
                sum = *(u16 *)((i0 << 1) + (u32)zb) + *(u16 *)((i3 << 1) + (u32)zb);
                i0 = *(u32 *)((i0 << 2) + (u32)scr);
                i3 = *(u32 *)((i3 << 2) + (u32)scr);
                if ((s16)(p2 - i0) * (s16)((p1 >> 16) - (p2 >> 16)) - (s16)((p2 >> 16) - (i0 >> 16)) * (s16)(p1 - p2) > 0) {
                    sum = (sum >> 1) & 0x3FF;
                    k = (u32 *)((sum << 2) + (u32)ot);
                    prim[2] = i0;
                    prim[4] = p1;
                    prim[6] = p2;
                    prim[8] = i3;
                    prim[1] = code;
                    prim[0] = ((*k & mask) & mask) | 0x09000000;
                    *k = (*k & 0xFF000000) | ((u32)prim & mask);
                }
                i++;
                ptr += 3;
                prim += 10;
            } while (i < 0xE);
        }
    }
}

void sword_glow_ramp_clear_maybe(s32 arg0)
{
    *(u16 *)((u8 *)D_80243610 + ((s32)(arg0 << 0x10) >> 0xF)) = 0;
}

void skeleton_rot_entry_get(s32 n, s16 *out);
s32 replay_fighter_extra_gauge_sync(void *, s16);
void func_8010D5B0(s16 *, void *);

#define SF(p, T, off) (((struct { u8 pad[off]; T f; } *)(p))->f)

void fighter_joint_sway(Player *p, s32 arg1, void **out)
{
    void *s4;
    s32 s3;
    s32 n, k, t, a2v, t0, a3, i, tv;
    s32 sh;
    s16 (*q)[3];

    switch (arg1) {
    case 5:
        n = 0;
        k = 0x12;
        if (pause_request_maybe == 0 && fight_freeze_maybe == 0)
            p->sway_tick = p->sway_tick + 1;
        sway_phase_a_maybe = (SF(p, s16, 0x122A) << 5) & 0xFFF;
        D_80243624 = (SF(p, s16, 0x122A) << 6) & 0xFFF;
        t = -SF(p, s32, 0xC70) / 2;
        sway_amplitude[0] = t;
        if (t >= 0x101)
            sway_amplitude[0] = 0x100;
        else if (t < 0)
            sway_amplitude[0] = 0;
        break;
    case 6:
        n = 1;
        k = 5;
        break;
    case 0x12:
        n = 2;
        k = 0x13;
        break;
    case 0x13:
        n = 3;
        k = 6;
        break;
    default:
        n = -1;
        k = arg1;
        break;
    }

    s4 = (u8 *)(k * 80 + (s32)p) + 0xA58;

    if (pause_request_maybe == 0 && fight_freeze_maybe == 0 && n >= 0) {
        { s16 *o; o = (s16 *)D_80243638; skeleton_rot_entry_get(5, o); }
        s3 = D_8024363C[0] / 4;
        tv = replay_fighter_extra_gauge_sync(p, p->extra_gauge);
        a2v = (sway_amplitude[0] * (0x100 - tv)) / 256;

        if (arg1 == 6) {
            { s16 *tbl = sin_table;
            D_80243630 = 0x4000;
            D_80243632 = (((s16)((u16 *)tbl)[(sway_phase_a_maybe + (n << 10)) & 0xFFF] / 2) * a2v) / 256;
            D_80243634[0] = (tbl[(D_80243624 + (n << 10)) & 0xFFF] * a2v) / 256 + s3;
            }
        } else if (arg1 >= 0x12) {
            { s16 *tbl = sin_table;
            D_80243630 = 0;
            { s32 x = (((s16)((u16 *)tbl)[(sway_phase_a_maybe + (n << 10)) & 0xFFF] / 2) * a2v) / 256;
            s32 t = tbl[(D_80243624 + (n << 10)) & 0xFFF];
            D_80243634[0] = -x;
            D_80243632 = (t * a2v) / 256 + s3; }
            }
        } else {
            { s16 *tbl = sin_table;
            D_80243630 = 0;
            D_80243632 = (((s16)((u16 *)tbl)[(sway_phase_a_maybe + (n << 10)) & 0xFFF] / 2) * a2v) / 256;
            D_80243634[0] = (tbl[(D_80243624 + (n << 10)) & 0xFFF] * a2v) / 256 + s3;
            }
        }

        func_8010D5B0(&D_80243630, s4);

        t0 = tv / 4 + 0x100;
        a3 = tv / 8 + 0x100;
        if (arg1 == 0x13)
            t0 = 0x200 - t0;

        q = (s16 (*)[3])s4;
        for (i = 0; i < 3; i++) {
            q[i][0] = (q[i][0] * t0) / 256;
            q[i][1] = (q[i][1] * a3) / 256;
            q[i][2] = (q[i][2] * a3) / 256;
        }
    }
    *out = s4;
}

void vram_task_add(u16 *, s32, s32);

void fighter_face_vram_init(Player *p)
{
    u16 b[4];
    s8 *e;
    s32 k;
    s32 i1;
    s32 i2;
    u16 *t;
    u16 *u;
    s16 *w;
    s32 c1;
    s32 c2;

    p->unk_1228 = 0;
    p->unk_1226 = 0;
    e = (s8 *)(D_801945D8 + p->charno * 8);
    k = e[0];
    if (k == -1)
        return;
    t = (u16 *)((u8 *)D_80193FE0 + k * 4);
    i1 = e[1];
    i2 = e[2];
    b[0] = t[0];
    b[1] = t[1];
    u = (u16 *)((u8 *)D_801940CC + i1 * 4);
    b[2] = u[0];
    b[3] = u[1];
    w = (s16 *)((u8 *)D_80193FE0 + i2 * 4);
    c1 = w[0];
    c2 = w[1];
    b[0] += p->unk_11E8;
    b[1] += p->unk_11EA;
    c1 += p->unk_11E8;
    c2 += p->unk_11EA;
    if (*(s16 *)D_8024356A != 2)
        vram_task_add(b, c1, c2);
}

void vram_task_add(u16 *, s32, s32);

void char_face_vram_load(s16 n, s32 x, s32 y)
{
    u16 b[4];
    s8 *e;
    s32 k;
    s32 i1;
    s32 i2;
    u16 *t;
    u16 *u;
    s16 *w;
    s32 c1;
    s32 c2;
    s32 v;
    u16 *q;
    u16 t2;

    e = (s8 *)(D_801945D8 + n * 8);
    k = e[0];
    if (k == -1)
        return;
    t = (u16 *)((u8 *)D_80193FE0 + k * 4);
    i1 = e[1];
    i2 = e[2];
    b[0] = t[0];
    b[1] = t[1];
    u = (u16 *)((u8 *)D_801940CC + i1 * 4);
    b[2] = u[0];
    b[3] = u[1];
    w = (s16 *)((u8 *)D_80193FE0 + i2 * 4);
    c1 = w[0];
    c2 = w[1];
    b[0] += x;
    b[1] += y;
    c1 += x;
    c2 += y;
    if (*(s16 *)D_8024356A != 2)
        vram_task_add(b, c1, c2);
    switch (n) {
    case 0x12:
        v = 4;
        break;
    case 0x13:
        v = 6;
        break;
    case 0x58:
        v = 0;
        break;
    case 0x59:
        v = 2;
        break;
    case 0x28:
        v = 8;
        break;
    default:
        v = -1;
        break;
    }
    if (v < 0)
        return;
    c1 = x + 0xB0;
    q = (u16 *)D_801940E4;
    b[0] = q[v] + x;
    t2 = *(u16 *)(((v + 1) << 1) + (u32)q);
    b[2] = 0x10;
    b[3] = 0x20;
    b[1] = t2 + y;
    c2 = y + 0x60;
    if (*(s16 *)D_8024356A != 2)
        vram_task_add(b, c1, c2);
}

s32 slot_timer_tick(s16, s32);
void vram_task_add(u16 *, s32, s32);

void fighter_face_expression_set(Player *p, s32 arg1, s32 arg2)
{
    u16 sp[4];
    s8 *t;
    u16 *q;
    u16 *r;
    s16 *e;
    u16 x;
    u16 y;
    s32 ex;
    s32 ey;
    s32 k;
    s32 k2;
    s32 j;
    u8 *b;

    if (slot_timer_tick(p->slot, 0) & 0xF) {
        p->unk_1228 = 0;
        p->unk_1226 = 0;
        return;
    }
    if (arg1 >= 6)
        return;
    p->unk_1228 = arg2;
    if (AS(s16, p->unk_1226) == arg1)
        return;
    t = (s8 *)D_801945D8 + p->charno * 8;
    if ((t + arg1)[2] == -1)
        return;
    if (t[0] == -1)
        return;
    p->unk_1226 = arg1;

    b = D_80193FE0;
    q = (u16 *)(b + (t + arg1)[2] * 4);
    e = (s16 *)(b + t[0] * 4);
    r = (u16 *)(D_801940CC + t[1] * 4);
    sp[0] = q[0];
    sp[1] = q[1];
    sp[2] = r[0];
    sp[3] = r[1];
    ex = e[0];
    ey = e[1];
    sp[0] += p->unk_11E8;
    sp[1] += p->unk_11EA;
    ex += p->unk_11E8;
    ey += p->unk_11EA;
    if (*(s16 *)D_8024356A != 2)
        vram_task_add(sp, ex, ey);

    if (!(p->unk_1268 & 0x1000))
        return;

    k = AS(u16, p->id_costume) & 7;
    sp[2] = 0x10;
    sp[3] = 0x20;
    k2 = k * 2;
    if (arg1 == 5) {
        sp[0] = ((u16 *)D_80194104)[k * 2] + p->unk_11E8;
        {
            s32 j = k2 + 1;
            sp[1] = ((u16 *)D_80194104)[j] + p->unk_11EA;
        }
    } else {
        sp[0] = p->unk_11E8 + 0xB0;
        sp[1] = p->unk_11EA + 0x60;
    }
    if (*(s16 *)D_8024356A != 2) {
        s32 j;
        vram_task_add(sp, ((s16 *)D_801940E4)[k2] + p->unk_11E8,
                      ((s16 *)D_801940E4)[j = k2 + 1] + p->unk_11EA);
    }
}

void fighter_face_expression_set(Player *, s32, s32);

void hand_pose_request(Player *p, s32 mask, s32 n, s32 v)
{
    s32 i;
    s32 tgt;
    s32 d;
    s16 t;

    if (n >= 10) {
        fighter_face_expression_set(p, n - 10, v);
        return;
    }
    if (n >= 8)
        return;
    i = 0;
    if (p->unk_1268 & 1) {
        if (v == 0)
            v = 1;
        if (v >= 0) {
            d = 0x100 / (v + 1);
        } else {
            d = 0x100 / (-v + 1);
        }
        p->extra_speed = 0;
        if (n == 2) {
            tgt = 0x100;
            p->extra_target = tgt;
            if (p->extra_gauge < tgt)
                p->extra_speed = d;
        } else {
            tgt = 0;
            if (n == 3) {
                p->extra_target = 0x100;
                if (p->extra_gauge < 0x100)
                    p->extra_speed = d;
            } else {
                p->extra_target = 0;
                if (p->extra_gauge > 0)
                    p->extra_speed = d;
            }
        }
        p->hand_target[0] = tgt;
        p->hand_speed[0] = d;
        return;
    }
    do {
        if ((i + 1) & mask) {
            tgt = 0;
            if (n != 0) {
                tgt = 0x100;
                if (n != 1)
                    tgt = n + 0xFF;
            }
            if (p->hand_gauge[i] >= 0x101 || tgt >= 0x101) {
                p->hand_gauge[i] = tgt;
                p->hand_speed[i] = 0;
            } else if (v != 0) {
                if (v >= 0) {
                    p->hand_speed[i] = 0x100 / (v + 1);
                } else {
                    p->hand_speed[i] = 0x100 / (-v + 1);
                }
                t = p->hand_speed[i];
                p->hand_speed[i] = t / 2;
            }
            p->hand_target[i] = tgt;
        }
        i++;
    } while (i < 2);
}

s32 replay_fighter_part1_sync(Player *p, s32 a1);
s32 replay_fighter_hand_sync(Player *p, s32 a1, s32 i);

typedef struct Anm {
    u32 cur;
    u32 *tab;
} Anm;

typedef struct Part {
    Anm *a;
    Anm *b;
    Anm *c;
    u8 pad[0x28];
} Part;

typedef struct PX {
    u8 pad[0x57C];
    Part parts[20];
} PX;

#define SETF(mm, k) { Anm *m = (mm); \
    if (m != NULL && m->cur != 0 && m->tab != NULL && m->tab[k] != 0) \
        m->cur = m->tab[k]; }

#define SETK(mm, ix) { Anm **pp = &(mm); s32 k = (ix); Anm *m = *pp;     if (m != NULL && m->cur != 0 && m->tab != NULL && m->tab[k] != 0)         m->cur = m->tab[k]; }

#define STEP(q, X, T, S)     { s16 a = FIELD(q, s16, X); s16 b = FIELD(q, s16, T);       u16 c = FIELD(q, u16, X); u16 t = FIELD(q, u16, T);       if (a < b) {         FIELD(q, u16, X) = c + FIELD(q, u16, S);         if (FIELD(q, s16, X) >= b) {             FIELD(q, u16, S) = 0;             FIELD(q, u16, X) = t;         }       } else if (b < a) {         FIELD(q, u16, X) = c - FIELD(q, u16, S);         if (FIELD(q, s16, X) <= b) {             FIELD(q, u16, S) = 0;             FIELD(q, u16, X) = t;         }       } }

#define QQ ((u8 *)p + s3 * 2)
#define LOOP(LBL) \
    do { \
    STEP(QQ, 0x121A, 0x121E, 0x1222); \
    a1 = FIELD(QQ, u16, 0x121A); \
    if (a1 > 0x100) a1 -= 0xF0; else a1 >>= 4; \
    s0 = 0xC; \
    if (s3 == 0) { \
        s0 = 0x11; \
        if (FIELD(p, u16, 0x1268) & 0x40) { \
            SETK(((PX *)p)->parts[0x11].b, a1); \
            SETK(((PX *)((s32)p + s0 * 0x34))->parts[0].c, a1); \
        } else { \
            s0 = 0x10; \
        } \
    } \
    if (*(s16 *)D_8024356A != 5) \
        a1 = replay_fighter_hand_sync(p, a1, s3); \
    SETK(((PX *)((s32)p + s0 * 0x34))->parts[0].a, a1); \
    } while (++s3 < 2);

void fighter_hand_anim_update(Player *p)
{
    s32 s3;
    s32 s0;
    s16 a1;
    s32 va;
    u8 *q;

    if (pause_request_maybe != 0 || fight_freeze_maybe != 0)
        return;

    s3 = 0;
    if (p->unk_1268 & 2) {
        switch (p->unk_1218) {
        case 0:
            if (p->unk_1214 != 0) {
                p->unk_1216 += 1;
                if (D_80194124[p->unk_1216] == 0xFF) {
                    p->unk_1218 = 1;
                    p->unk_1216 = 0;
                }
            } else if (p->unk_1216 != 0) {
                p->unk_1216 -= 1;
            }
            break;
        case 1:
            if (p->unk_1214 != 0) {
                p->unk_1216 += 1;
                if (D_80194138[p->unk_1216] == 0xFF)
                    p->unk_1216 = 0;
            } else {
                p->unk_1216 += 1;
                if (D_80194138[p->unk_1216] == 0xFF) {
                    p->unk_1216 = 0x10;
                    p->unk_1218 = 0;
                }
            }
            break;
        }
        if (p->unk_1218 != 0)
            va = D_80194138[p->unk_1216];
        else
            va = D_80194124[p->unk_1216];
        if (*(s16 *)D_8024356A != 5)
            va = replay_fighter_part1_sync(p, va);

        SETF(((PX *)p)->parts[1].a, va);
        SETF(((PX *)p)->parts[1].b, va);
        SETF(((PX *)p)->parts[1].c, va);

        s3 = 0;
        if (p->unk_1268 & 1) {
            STEP(p, 0x121A, 0x121E, 0x1222);
            STEP(p, 0x122C, 0x122E, 0x1230);
            va = (s16)replay_fighter_hand_sync(p, (s16)p->hand_gauge[0] >> 4, 0);
            SETF(((PX *)p)->parts[19].a, va);
            return;
        }
        LOOP(l1)
    } else {
        LOOP(l2)
    }
}

void func_801058FC(void)
{
}

void fighter_face_expression_set(Player *, s32, s32);
s32 char_face_idle_get(Player *);
s32 char_face_move_flag_get_maybe(Player *);
s32 char_face_move_attr_get_maybe(Player *);
s32 rand(void);

void fighter_face_expression_update(Player *p)
{
    Move *m;
    u32 props;
    s32 v;

    m = p->move;
    props = m->flags;
    if (props & 0x800) {
        v = char_face_move_flag_get_maybe(p);
        goto block_call;
    }
    if ((m->attrs & 4) && !((props >> 22) & 1)) {
        v = char_face_move_attr_get_maybe(p);
block_call:
        fighter_face_expression_set(p, v & 0xFF, 2);
    }
    if (AS(s16, p->unk_1228) == 0) {
        if (AS(s16, p->unk_1226) != 0) {
            s32 r = rand();
            fighter_face_expression_set(p, 0, (r & 0xFE) | 1);
        } else {
            v = char_face_idle_get(p);
            fighter_face_expression_set(p, v & 0xFF, 3);
        }
    }
    AS(s16, p->unk_1228) = (s16)(p->unk_1228 - 1);
}

u8 char_hand_pose_default_get(Player *);
u8 char_hand_pose_hit_get(Player *);
void hand_pose_request(Player *, s32, s32, s32);

void hand_pose_reset_request(Player *a, Player *b)
{
    hand_pose_request(a, 3, char_hand_pose_default_get(a), (s32)b);
}

u8 char_hand_pose_hit_get(Player *);
void hand_pose_request(Player *, s32, s32, s32);

void hand_pose_hit_request(Player *p, s32 arg)
{
    hand_pose_request(p, 3, char_hand_pose_hit_get(p), arg);
}

u8 char_hand_pose_alt_get_maybe(Player *);
void hand_pose_request(Player *, s32, s32, s32);

/* Requests the hand pose 3 of the fighter p, with the value returned by char_hand_pose_alt_get_maybe as the pose
   argument and the second argument passed through unchanged. */
void hand_pose_prop_request(Player *p, s32 arg)
{
    hand_pose_request(p, 3, char_hand_pose_alt_get_maybe(p), arg);
}

u8 char_hand_pose_default_get(Player *);

void fighter_hands_reset(Player *p)
{
    s32 i;
    u16 v;
    for (i = 0; i < 2; i++) {
        v = char_hand_pose_default_get(p) & 0xFF;
        AS(u16, p->hand_target[i]) = v;
        AS(u16, p->hand_gauge[i]) = v;
        AS(u16, p->hand_speed[i]) = 0;
    }
    AS(u16, p->unk_1214) = 0;
    AS(u16, p->unk_1216) = 0;
    AS(u16, p->unk_1218) = 0;
    AS(u16, p->extra_gauge) = 0;
    AS(u16, p->extra_target) = 0;
    AS(u16, p->extra_speed) = 0;
}

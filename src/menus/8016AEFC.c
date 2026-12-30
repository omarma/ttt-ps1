/* Arcade program, 8016AEFC to 80175E6C: loading and drawing of pictures, life bars, character select screen, VS
   screen. */
#include "common.h"

u32 archive_file_size_get(s32 idx, u32 archive);
u32 archive_file_load_size(s32 idx, u32 archive, u32 dest);
void tim_load_sprite_entry(u8 *tim, u16 mode, s16 x, s16 y, s16 cx, s16 cy, u16 w, u8 flag);

/* Load file idx of an archive into a stack buffer and upload the TIM (mode, position, clut, size); returns the file
   size */
s32 tim_load_from_archive(s32 archive, u16 mode, s32 idx, s16 x, s16 y, s16 cx, s16 cy, u16 w, u8 flag)
{
#ifdef PORT_PS1
    u8 *buf = port_scratch_lo();
#else
    u8 unused[0x28];
    u8 buf[0x11000];
#endif
    s32 size;

    size = archive_file_size_get(idx, archive);
    archive_file_load_size(idx, archive, (u32)buf);
    tim_load_sprite_entry(buf, mode, x, y, cx, cy, w, flag);
    return size;
}

#ifdef PORT_PS1
#define GUEST_FACE 0x40
#define GUEST_CELLS 37          /* cells of the grid after the 36 of the arcade and the empty one */

/* TIM k (0 and 1: icon, 2 and 3: name, 4: short name of Dr. B.) of the guest characters, loaded as sprite id */
void guest_sprite_load(s32 k, u16 id, s16 x, s16 y, s16 dx, s16 dy, u16 clut_y, u8 mode)
{
    u8 *buf = port_scratch_lo();

    rom_read((u32)buf, k < 2 ? PORT_GUEST_ICONS + k * PORT_GUEST_ICON : PORT_GUEST_NAMES + (k - 2) * 0x400, 0xA20, 0);
    tim_load_sprite_entry(buf, id, x, y, dx, dy, clut_y, mode);
}
#endif

u32 archive_file_size_get(s32 idx, u32 archive);
u32 archive_file_load_size(s32 idx, u32 archive, u32 dest);
s32 OpenTIM(void *);
void ReadTIM(void *);
void LoadImage(void *, void *);
s32 DrawSync(s32);

/* Load file idx of an archive into a stack buffer, upload its clut at (0x300, clut_y + 0xDC) and its image at (x +
   dx, y + dy); returns the file size */
s32 tim_load_at(u32 archive, s32 idx, s32 x, s32 y, s32 dx, s32 dy, s32 clut_y)
{
    typedef struct {
        s16 x, y, w, h;
    } Rect;
    typedef struct {
        u32 mode;
        Rect *crect;
        u32 *caddr;
        Rect *prect;
        u32 *paddr;
    } TimImage;
    typedef struct {
        TimImage tim;
        u32 pad;
        Rect prect;
        Rect crect;
    } TimLoad;
#ifdef PORT_PS1
    u8 *buf = port_scratch_lo();
#else
    u8 unused[0x28];
    u8 buf[0x11000];
#endif
    TimLoad tl;
    TimLoad *t;
    s32 size;

    size = archive_file_size_get(idx, archive);
    archive_file_load_size(idx, archive, (u32)buf);
    t = &tl;
    OpenTIM(buf);
    ReadTIM(&t->tim);
    t->crect.x = 0x300;
    t->crect.y = clut_y + 0xDC;
    t->crect.w = t->tim.crect->w;
    t->crect.h = t->tim.crect->h;
    LoadImage(&t->crect, t->tim.caddr);
    DrawSync(0);
    t->prect.x = x + dx;
    t->prect.y = y + dy;
    t->prect.w = t->tim.prect->w;
    t->prect.h = t->tim.prect->h;
    LoadImage(&t->prect, t->tim.paddr);
    DrawSync(0);
    return size;
}

s32 AddPrim(s32, s32);
void SetSemiTrans_maybe(s32, s32);
void SetPolyGT4_maybe(s32);

/* Queue a POLY_GT4 from 4 points, 4 colours, a uv rectangle and the tpage/clut of the texture table D_803A5388 */
void draw_gouraud_textured_quad(s16 *xy0, s16 *xy1, s16 *xy2, s16 *xy3, u8 *c0, u8 *c1, u8 *c2, u8 *c3,
                   u16 tp_row, u16 clut_row, u8 *uv, u16 abr, u16 tp_col)
{
    typedef struct { u8 pad[0xC]; u16 tpage[3]; u16 clut; } TexRow_8016B1A4;
    typedef struct { u8 pad[0xE]; u16 clut; } PolyClut_8016B1A4;
    POLY_GT4 *p;
    s32 sf;
    s32 tex_off;
    u8 *tbl;

    p = (POLY_GT4 *)D_80243550;
    D_80243550 = (s32)p + 0x34;
    SetPolyGT4_maybe((s32)p);
    p->r0 = c0[0];
    p->g0 = c0[1];
    p->b0 = c0[2];
    p->r1 = c1[0];
    p->g1 = c1[1];
    p->b1 = c1[2];
    p->r2 = c2[0];
    p->g2 = c2[1];
    p->b2 = c2[2];
    p->r3 = c3[0];
    p->g3 = c3[1];
    p->b3 = c3[2];
    SetSemiTrans_maybe((s32)p, abr);
    sf = D_802434F2;
    p->x0 = xy0[0];
    p->y0 = xy0[1] >> sf;
    p->x1 = xy1[0];
    p->y1 = xy1[1] >> sf;
    p->x2 = xy2[0];
    p->y2 = xy2[1] >> sf;
    p->x3 = xy3[0];
    p->y3 = xy3[1] >> sf;
    p->u0 = uv[0];
    p->v0 = uv[2];
    p->u1 = uv[0] + uv[4];
    p->v1 = uv[2];
    p->u2 = uv[0];
    p->v2 = uv[2] + uv[6];
    p->u3 = uv[0] + uv[4];
    p->v3 = uv[2] + uv[6];
    tbl = D_803A5388;
    tex_off = tp_col * 2;
    tex_off += tp_row * 20;
    p->tpage = ((TexRow_8016B1A4 *)(tbl + tex_off))->tpage[0];
    ((PolyClut_8016B1A4 *)p)->clut = ((TexRow_8016B1A4 *)tbl)[clut_row].clut;
    AddPrim(ui_ot, (s32)p);
}

s32 AddPrim(s32, s32);
s32 SetPolyF4_maybe(s32);
u16 GetTPage(s32, s32, s32, s32);
void SetDrawTPage(s32, s32, s32, s32);
void SetSemiTrans_maybe(s32, s32);

/* Queue a flat POLY_F4 (x, y, w, h, grey shade) preceded by a DR_TPAGE of texture page tp */
void draw_flat_quad_tpage(s16 x, s16 y, s16 w, s16 h, s32 shade, s32 tp)
{
    POLY_F4 *base;
    s32 mode;
    s32 y0;
    s32 y1;
    s32 ot;
    s32 sf;

    base = (POLY_F4 *)D_80243550;
    D_80243550 = (s32)base + 0x20;
    ((void (*)(s32))SetPolyF4_maybe)((s32)base);
    mode = (s32)base + 0x18;
    SetDrawTPage(mode, 0, 0, GetTPage(0, tp, 0, 0));
    AS(s8, base->b0) = shade;
    AS(s8, base->g0) = shade;
    AS(s8, base->r0) = shade;
    SetSemiTrans_maybe((s32)base, 1);
    ot = D_802434FC;
    sf = D_802434F2;
    base->x0 = x;
    base->x1 = x + w;
    base->x2 = x;
    base->x3 = x + w;
    y0 = y >> sf;
    y1 = (y + h) >> sf;
    base->y0 = y0;
    base->y1 = y0;
    base->y2 = y1;
    base->y3 = y1;
    ((void (*)(s32, s32))AddPrim)(ot, (s32)base);
    ((void (*)(s32, s32))AddPrim)(D_802434FC, mode);
}

s32 AddPrim(s32, s32);
s32 SetPolyF4_maybe(s32);
u16 GetTPage(s32, s32, s32, s32);
void SetDrawTPage(s32, s32, s32, s32);
void SetSemiTrans_maybe(s32, s32);

typedef struct {
    s16 x, y, w, h;
} Rect16_8016B57C;

/* Queue a flat POLY_F4 over rect (x, y, w, h) in colour rgb, preceded by a DR_TPAGE of texture page tp */
void draw_flat_rect_tpage(Rect16_8016B57C *rect, u8 *rgb, s32 tp)
{
    typedef struct {
        u32 tag;
        u8 r0, g0, b0, code;
        s16 x0, y0;
        s16 x1, y1;
        s16 x2, y2;
        s16 x3, y3;
    } PolyF4_8016B57C;
    PolyF4_8016B57C *p;
    s32 mode;
    s32 sf;

    p = (PolyF4_8016B57C *)D_80243550;
    D_80243550 = (s32)p + 0x20;
    ((void (*)(s32))SetPolyF4_maybe)((s32)p);
    mode = (s32)p + 0x18;
    SetDrawTPage(mode, 0, 0, GetTPage(0, tp, 0, 0));
    p->r0 = rgb[0];
    p->g0 = rgb[1];
    p->b0 = rgb[2];
    SetSemiTrans_maybe((s32)p, 1);
    sf = D_802434F2;
    p->x0 = rect->x;
    p->y0 = rect->y >> sf;
    p->x1 = rect->x + rect->w;
    p->y1 = rect->y >> sf;
    p->x2 = rect->x;
    p->y2 = (rect->y + rect->h) >> sf;
    p->x3 = rect->x + rect->w;
    p->y3 = (rect->y + rect->h) >> sf;
    ((void (*)(s32, s32))AddPrim)(D_802434FC, (s32)p);
    ((void (*)(s32, s32))AddPrim)(D_802434FC, mode);
}

s32 AddPrim(s32, s32);
s32 SetPolyF4_maybe(s32);

void ui_flat_rect_draw(s32 arg0, s32 arg1, s32 arg2, s32 arg3)
{
    POLY_F4 *base;
    s32 s2;
    s32 v;
    s32 w;
    s32 pa;
    s32 sf;

    base = (POLY_F4 *)D_80243550;
    D_80243550 = (s32)base + 0x18;
    SetPolyF4_maybe((s32)base);
    s2 = arg0 + arg2;
    AS(s8, base->b0) = 1;
    AS(s8, base->g0) = 1;
    AS(s8, base->r0) = 1;
    pa = ui_ot;
    sf = D_802434F2;
    base->x0 = arg0;
    base->x1 = s2;
    base->x2 = arg0;
    base->x3 = s2;
    v = (s16)arg1 >> sf;
    w = ((s16)arg1 + (s16)arg3) >> sf;
    base->y0 = v;
    base->y1 = v;
    base->y2 = w;
    base->y3 = w;
    AddPrim(pa, (s32)base);
}

s32 flag_array_first_new_index(u8 *arg0, u8 *arg1)
{
    s32 i;

    i = 0;
    do {
        if (arg0[i] != 0) {
            if (arg1[i] == 0) {
                return i;
            }
        }
        i++;
    } while (i < 0x22);
    return -1;
}

s32 fighter_tex_layout_set(s32, s32, s32);
s32 effects_bind_entry_and_reset(s32, s32, s32);
s32 draw_lock_set(s32);
s32 fighter_face_hands_reset(Player *);

void side_active_fighter_rebind_maybe(s32 arg0)
{
    CharSelect *base;
    s32 idx;
    s32 *temp_s0;

    draw_lock_set(1);
    fighter_face_hands_reset(&players[arg0]);
    base = (CharSelect *)char_select;
    idx = arg0 << 2;
    temp_s0 = (s32 *)((u8 *)base + idx);
    fighter_tex_layout_set(arg0, temp_s0[8], 0);
    effects_bind_entry_and_reset(arg0, temp_s0[8], 0);
    draw_lock_set(0);
}

s32 DrawSync(s32);
s32 MoveImage(s16 *, s32, s32);
s32 MoveImage2(s16 *, s32, s32);

void framebuffer_snapshot_copy(void)
{
    s16 rect[4];

    if (D_802434F2 == 0) {
        rect[0] = 0;
        rect[1] = 0;
        rect[2] = 0x200;
        rect[3] = 0xF0;
        MoveImage(rect, 0, 0x200);
        DrawSync(0);
        rect[1] = 0xF0;
        MoveImage(rect, 0, 0x300);
        return;
    }
    rect[2] = 0x200;
    rect[0] = 0;
    rect[1] = 0;
    rect[3] = 0x1E0;
    MoveImage2(rect, 0, 0x200);
}

s32 AddPrim(s32, s32);
void SetPolyFT4_maybe(void *);
u16 GetTPage(s32, s32, s32, s32);

/* Queue a 128x240 POLY_FT4 at tile (x, y) of the VRAM page, grey level shade */
void draw_textured_tile(s32 x, s32 y, s32 shade)
{
    typedef struct { u8 pad[0x16]; u16 tpage; } PolyTp;
    u8 *p;
    s32 top;

    p = (u8 *)D_80243550;
    D_80243550 = (s32)(p + 0x28);
    SetPolyFT4_maybe(p);
    x *= 128;
    top = y * 0xF0;
    p[6] = shade;
    p[5] = shade;
    p[4] = shade;
    *(s16 *)(p + 0x8) = x;
    *(s16 *)(p + 0xA) = top;
    *(s16 *)(p + 0x10) = x + 0x80;
    *(s16 *)(p + 0x12) = top;
    *(s16 *)(p + 0x18) = x;
    *(s16 *)(p + 0x1A) = top + 0xF0;
    *(s16 *)(p + 0x20) = x + 0x80;
    *(s16 *)(p + 0x22) = top + 0xF0;
    p[0xC] = 0;
    p[0xD] = 0;
    p[0x14] = 0x80;
    p[0x15] = 0;
    p[0x1C] = 0;
    p[0x1D] = 0xF0;
    p[0x24] = 0x80;
    p[0x25] = 0xF0;
    ((PolyTp *)p)->tpage = GetTPage(2, 0, x, (y << 8) + 0x200);
    AddPrim(ui_ot, (s32)p);
}

typedef struct {
    s8 c[0x66];
} Tab_8016BA1C;

typedef struct {
    s8 c[4];
} Extra_8016BA1C;

typedef struct {
    u8 a, b;
} Pair_8016BA1C;

void flag_array_copy(u8 *arg0, u8 *arg1);
s32 ai_rand_range(s32);
s32 flag_array_count(u8 *arg0);

static inline u8 costume_8016BA1C(u8 c, u8 v)
{
    u8 r;

    switch (v) {
    case 0:
        r = 2;
        if ((s8)D_8001110C[c * 8 + 2] == -1 || D_802FE1F0[c] == 0) {
            r = 1;
        }
        break;
    case 1:
        r = 3;
        if ((s8)D_8001110C[c * 8 + 3] == -1 || D_802FE1F0[c] == 0) {
            r = 0;
        }
        break;
    case 3:
        r = 1;
        break;
    case 2:
    case 4:
    case 7:
        r = 0;
        break;
    }
    return r;
}

/* Build the 7 random tag teams of the VS ladder (the player's partners, character pairs from D_80029984, one random
   slot, then each team's costume per character) */
void vs_teams_randomize(s32 side)
{
    u8 avail[0x28];
    u8 avail2[0x28];
    u8 orig[0x28];
    u8 list[0x28];
    u8 used[8];
    Pair_8016BA1C pairs[0x4C];
    s32 res[2];
    Tab_8016BA1C tab;
    Extra_8016BA1C extra;
    u8 order[1];
    s32 i;
    s32 j;
    s32 k;
    s32 m;
    s32 ch;
    s32 ch2;
    s32 a;
    s32 b;
    s32 r;
    u8 n;
    u8 npairs;
    s32 v;
    u8 *team;

    tab = *(Tab_8016BA1C *)D_80029B00;
    extra = *(Extra_8016BA1C *)D_8024325C;
    for (j = 0; j < 7; j++) {
        for (i = 0; i < 2; i++) {
            D_803A61D0[i + j * 5 + 2] = 5;
        }
    }
    flag_array_copy(D_802FE1C8, avail);
    {
        u8 *pb = char_select;
        ch = *(s32 *)(pb + side * 8);
        ch2 = *(s32 *)(pb + side * 8 + 4);
    }
    avail[ch] = 0;
    avail[ch2] = 0;
    avail[0x21] = 0;
    for (i = 0; i < 2; i++) {
        m = 0;
        do {
            if (m == 3) {
                a = 0x22;
            } else {
                a = tab.c[m + port_char_idx(ch) * 3];
            }
            if (a == 0x22) {
                for (k = 0; k < 4; k++) {
                    a = extra.c[k];
                    if (avail[a] != 0) {
                        break;
                    }
                }
                goto store;
            }
            m++;
            if (avail[a] != 0) {
            store:
                res[i] = a;
                avail[a] = 0;
                break;
            }
        } while (m < 4);
        ch = ch2;
    }
    flag_array_copy(avail, orig);
    m = 0;
    avail[0xE] = 0;
    avail[0x14] = 0;
    avail[0x1D] = 0;
    avail[0xF] = 0;
    for (i = 0; i < 0x4C; i++) {
        a = (s8)D_80029984[i * 5];
        b = (s8)D_80029984[i * 5 + 2];
        if (a != 0x22 && b != 0x22 && avail[a] != 0 && avail[b] != 0 && a != b) {
            pairs[m].a = a;
            pairs[m].b = b;
            m++;
        }
    }
    npairs = m;
    {
        u8 *pu;
        for (i = 5, pu = &used[5]; i >= 0; i--) {
            *pu = 0;
            pu--;
        }
    }
    {
        u8 *pu;
        for (i = 5, pu = &list[5]; i >= 0; i--) {
            *pu = i;
            pu--;
        }
    }
    n = 6;
    for (i = 0; i < 1; i++) {
        r = ai_rand_range(n);
        n--;
        order[i] = list[r];
        used[list[r]] = 1;
        for (m = r; m < n; m++) {
            list[m] = list[m + 1];
        }
    }
    for (i = 0; i < 1; i++) {
        r = ai_rand_range(npairs);
        a = pairs[r].a;
        b = pairs[r].b;
        avail[a] = 0;
        avail[b] = 0;
        D_803A61D0[order[i] * 5] = a;
        D_803A61D0[order[i] * 5 + 1] = b;
    again:
        {
            m = 0;
            if (npairs != 0) {
                do {
                    if (pairs[m].a == a || pairs[m].b == a || pairs[m].a == b || pairs[m].b == b) {
                        npairs--;
                        for (k = m; k < npairs; k++) {
                            pairs[k].a = pairs[k + 1].a;
                            pairs[k].b = pairs[k + 1].b;
                        }
                        goto again;
                    }
                    m++;
                } while (m < npairs);
            }
        }
    }
    team = D_803A61D0;
    for (j = 0; j < 6; j++) {
        if (used[j] != 1) {
            if (j == 3) {
                if (orig[0xE] != 0) {
                    avail[0xE] = 1;
                }
                if (orig[0x14] != 0) {
                    avail[0x14] = 1;
                }
                if (orig[0x1D] != 0) {
                    avail[0x1D] = 1;
                }
                if (orig[0xF] != 0) {
                    avail[0xF] = 1;
                }
            }
            n = 0;
            for (i = 0; i < 0x22; i++) {
                if (avail[i] != 0) {
                    list[n] = i;
                    n++;
                }
            }
            a = list[ai_rand_range(n)];
            team[j * 5] = a;
            avail[a] = 0;
            flag_array_copy(avail, avail2);
            for (i = 0; i < npairs; i++) {
                if (flag_array_count(avail2) >= 2) {
                    m = 0;
                    k = 1;
                    for (; m < 2; m++) {
                        if (((u8 *)pairs)[m + (i << 1)] == a) {
                            avail2[((u8 *)pairs)[k + (i << 1)]] = 0;
                        }
                        k = 0;
                    }
                }
            }
            n = 0;
            {
                u8 *src;

                for (i = 0, src = avail2; i < 0x22; i++) {
                    if (src[i] != 0) {
                        list[n] = i;
                        n++;
                    }
                }
            }
            b = list[ai_rand_range(n)];
            team[j * 5 + 1] = b;
            avail[b] = 0;
        }
    }
    D_803A61D0[0x23] = 0x21;
    D_803A61D0[0x24] = 0x21;
    D_803A61D0[0x1E] = res[0];
    D_803A61D0[0x1F] = res[1];
    {
        u8 *pb = char_select;
        ch = *(s32 *)(pb + side * 8);
        ch2 = *(s32 *)(pb + side * 8 + 4);
    }
    for (j = 0; j < 7; j++) {
        for (i = 0, m = 1; i < 2; i++) {
            v = (u8)ai_rand_range(5);
            a = D_803A61D0[i + j * 5];
            b = D_803A61D0[m + j * 5];
            if (a == 0x1D) {
                v = 0;
            } else if (a == 0xB && (ch == 0 || ch2 == 0)) {
                v = 2;
            } else if (a == 0xB && b == 7) {
                v = 1;
            } else if (a == 0xB && (b == 0xD || b == 0)) {
                v = 2;
            } else if (a == 0x1E && v == 4) {
                v = 0;
            } else if (a == 0x17 && v == 4) {
                v = 0;
            } else if (a == 0x12 && v == 3) {
                v = 1;
            }
            if (v == 2 || v == 3) {
                if ((s8)D_8001110C[a * 8 + v] == -1 || D_802FE1F0[a] == 0) {
                    v = costume_8016BA1C(a, v);
                }
            } else if (v >= 4) {
                if ((s8)D_8001110C[a * 8 + v] == -1) {
                    v = costume_8016BA1C(a, v);
                }
            }
            D_803A61D0[i + j * 5 + 2] = v;
            m = 0;
        }
    }
    if (D_802FE1E5 != 0) {
        D_803A61D0[0x25] = ai_rand_range(2);
        D_803A61D0[0x26] = 0;
    } else {
        D_803A61D0[0x25] = 0;
        D_803A61D0[0x26] = 0;
    }
#ifdef PORT_PS1
    D_803A61D0[0x25] = 0;   /* Unknown's introduction is always in her first costume: she fights in it too */
#endif
}

s32 rand(void);
s32 timecue_kind2_arg_get(void);
u8 flag_byte_get(s32 a, s32 b);
s32 ai_rand_range(s32);
s32 timecue_kind4_recent_test(s32 arg0);

static inline u8 vs_costume_fallback_8016C47C(u8 chr, u8 mode)
{
    u8 r;

    switch (mode) {
    case 0:
        r = 2;
        if ((s8)D_8001110C[chr * 8 + 2] == -1) {
            r = 1;
        } else if (D_802FE1F0[chr] == 0) {
            r = 1;
        }
        break;
    case 1:
        r = 3;
        if ((s8)D_8001110C[chr * 8 + 3] == -1) {
            r = 0;
        } else if (D_802FE1F0[chr] == 0) {
            r = 0;
        }
        break;
    case 3:
        r = 1;
        break;
    case 2:
    case 4:
    case 7:
        r = 0;
        break;
    case 5:
    case 6:
        break;
    }
    return r;
}

/* Pick the 4 random characters (and costumes) of the VS mode teams, avoiding the arcade-unlocked special one unless
   forced */
void demo_teams_randomize(void)
{
    s32 pool[34];
    s32 side;
    s32 special;
    s32 forced;
    s32 count;
    s32 i;
    s32 slot;
    s32 chr;
    s32 alt;
    u32 soff;

    special = -1;
    if (rand() & 1) {
        special = timecue_kind2_arg_get();
        if (special >= 0) {
            forced = rand() & 1;
        }
    }
    count = 0;
    i = 0;
    do {
        if (((s32 (*)(s32, s32))flag_byte_get)((s32)D_802FE178, i) && special != i) {
            pool[count] = i;
            count++;
        }
        i++;
    } while (i < 0x22);
    for (side = 0; side < 2; side++) {
        for (slot = 0; slot < 2; slot++) {
            if (special != -1 && forced == 0) {
                chr = special;
            } else {
                {
                    s32 r = ai_rand_range(count);
                    chr = pool[r];
                    count--;
                    i = r;
                }
                for (; i < count; i++) {
                    pool[i] = pool[i + 1];
                }
            }
            forced--;
            alt = ai_rand_range(5) & 0xFF;
            if (rand() & 1) {
                if (timecue_kind4_recent_test(10) != 0) {
                    alt = (rand() & 1) + 2;
                }
            } else if (chr == 0x1E && alt == 4) {
                alt = 0;
            } else if (chr == 0x17 && alt == 4) {
                alt = 0;
            } else if (chr == 0x12 && alt == 3) {
                alt = 1;
            }
            if ((u32)(alt - 2) < 2) {
                if ((s8)D_8001110C[chr * 8 + alt] == -1 || D_802FE1F0[chr] == 0) {
                    alt = vs_costume_fallback_8016C47C(chr, alt);
                }
            } else if (alt >= 4 && (s8)D_8001110C[chr * 8 + alt] == -1) {
                alt = vs_costume_fallback_8016C47C(chr, alt);
            }
            soff = slot << 2;
            {
                u8 *base = char_select;
                s32 *e = (s32 *)(soff + (side << 3) + (u32)base);
                e[0] = chr;
                e[4] = alt;
            }
        }
    }
}

s32 ai_rand_range(s32);

/* Draw 6 distinct random ids from 0..14 (6, 9 and 14 excluded) into the 5-byte slots of D_803A61D0, then force slots
   6 and 7 to 6 and 14 */
void vs_pick_random_slots(void)
{
    typedef struct { u8 pad[4]; u8 id; } Slot;
    s32 pool[34];
    s32 count;
    s32 i;
    s32 k;
    s32 v;

    count = 0;
    for (i = 0; i < 15; i++) {
        if (i != 9 && i != 6 && i != 14) {
            pool[count++] = i;
        }
    }
    for (k = 0; k < 6; k++) {
        i = ai_rand_range(count--);
        v = pool[i];
        while (i < count) {
            pool[i] = pool[i + 1];
            i++;
        }
        ((Slot *)D_803A61D0)[k].id = v;
    }
    D_803A61D0[0x22] = 6;
    D_803A61D0[0x27] = 0xE;
}

/* Costume that replaces the costume mode of character chr when another fighter already wears it (0 and 1: only if
   the character has the other one and it is available); def is returned for modes 5 and 6 */
u8 select_slot_state(u8 chr, u8 mode, u8 def)
{
    u8 r;

    r = def;
    switch (mode) {
    case 0:
        r = 2;
        if ((s8)D_8001110C[chr * 8 + 2] == -1) {
            r = 1;
        } else if (D_802FE1F0[chr] == 0) {
            r = 1;
        }
        break;
    case 1:
        r = 3;
        if ((s8)D_8001110C[chr * 8 + 3] == -1) {
            r = 0;
        } else if (D_802FE1F0[chr] == 0) {
            r = 0;
        }
        break;
    case 3:
        r = 1;
        break;
    case 2:
    case 4:
    case 7:
        r = 0;
        break;
    case 5:
    case 6:
        break;
    }
    return r;
}

s32 ai_rand_range(s32);
s32 random_bag_draw(s32 refill, s32 last);

/* Draw (and remove) a random id from the bag D_803A61C0; refill==1 (or an empty bag) refills it with 0..13 except
   last */
s32 random_bag_draw(s32 refill, s32 last)
{
    s32 i;
    s32 pick;
    s32 k;
    s32 bag;

    if (refill == 1) {
        D_80243C18[0] = 0;
        for (i = 0; i < 15; i++) {
            if (i != 14 && last != i) {
                D_803A61C0[i] = i;
                D_80243C18[0]++;
            }
        }
        return 0;
    }
    {
        s32 r = ai_rand_range(D_80243C18[0]);
        bag = (s32)D_803A61C0;
        pick = *(u8 *)(r + bag);
        i = r;
    }
    for (D_80243C18[0]--; i < D_80243C18[0]; i = k) {
        k = i + 1;
        *(u8 *)(i + bag) = *(u8 *)(k + bag);
    }
    if (D_80243C18[0] == 0) {
        random_bag_draw(1, pick);
    }
    return pick;
}

s32 tim_load_from_archive(s32 archive, u16 mode, s32 idx, s16 x, s16 y, s16 cx, s16 cy, u16 w, u8 flag);

/* Reset the loaded-portrait flags D_803A6248 and upload the loading screen TIMs (the four chosen characters'
   portraits, with costume variants) */
void loading_screen_load_images(void)
{
    s32 portrait[40];
    u8 chr[4];
    u8 alt[4];
    u8 i;

    portrait[0] = 0x1f;
    portrait[1] = 0x15;
    portrait[2] = 0x17;
    portrait[3] = 0x12;
    portrait[4] = 0x25;
    portrait[5] = 0x1b;
    portrait[6] = 0xb;
    portrait[7] = 0x18;
    portrait[8] = 0x8;
    portrait[9] = 0xe;
    portrait[10] = 0xf;
    portrait[11] = 0x13;
    portrait[12] = 0x6;
    portrait[13] = 0xa;
    portrait[14] = 0x1d;
    portrait[15] = 0x1a;
    portrait[16] = 0xd;
    portrait[17] = 0x21;
    portrait[18] = 0x3;
    portrait[19] = 0x11;
    portrait[20] = 0x1c;
    portrait[21] = 0xc;
    portrait[22] = 0x20;
    portrait[23] = 0x19;
    portrait[24] = 0x24;
    portrait[25] = 0x16;
    portrait[26] = 0x0;
    portrait[27] = 0x9;
    portrait[28] = 0x14;
    portrait[29] = 0x7;
    portrait[30] = 0x10;
    portrait[31] = 0x5;
    portrait[32] = 0x4;
    portrait[33] = 0x4;
    portrait[34] = 0x23;
    portrait[35] = 0x1e;
    portrait[36] = 0x2;
    portrait[37] = 0x1;
    portrait[38] = 0x22;
    portrait[39] = 0x2f;
    D_803A6248[0] = 1;
    D_803A6248[1] = 1;
    D_803A6248[2] = 1;
    D_803A6248[3] = 1;
    D_803A6248[4] = 0;
    D_803A6248[5] = 1;
    D_803A6248[6] = 0;
    D_803A6248[7] = 0;
    D_803A6248[8] = 0;
    D_803A6248[9] = 1;
    D_803A6248[10] = 0;
    D_803A6248[11] = 0;
    D_803A6248[12] = 0;
    D_803A6248[13] = 0;
    D_803A6248[14] = 0;
    D_803A6248[15] = 0;
    D_803A6248[16] = 0;
    D_803A6248[17] = 0;
    D_803A6248[18] = 1;
    D_803A6248[19] = 0;
    D_803A6248[20] = 0;
    D_803A6248[21] = 0;
    D_803A6248[22] = 0;
    D_803A6248[23] = 0;
    D_803A6248[24] = 1;
    D_803A6248[25] = 1;
    D_803A6248[26] = 0;
    D_803A6248[27] = 0;
    D_803A6248[28] = 0;
    D_803A6248[29] = 0;
    D_803A6248[30] = 1;
    D_803A6248[31] = 0;
    D_803A6248[32] = 0;
    D_803A6248[33] = 0;
    if (D_802FE218[0] == 1) {
        if (D_802434DA == 1) {
        tim_load_from_archive(0x24, 0x0, 0x57, 0x340, 0x0, 0x0, 0x0, 0x0, 0x0);
        tim_load_from_archive(0x24, 0x1, 0x58, 0x340, 0x0, 0x0, 0x20, 0x0, 0x0);
        } else {
        tim_load_from_archive(0x24, 0x0, 0x55, 0x340, 0x0, 0x0, 0x0, 0x0, 0x0);
        tim_load_from_archive(0x24, 0x1, 0x56, 0x340, 0x0, 0x0, 0x20, 0x0, 0x0);
        }
    }
    tim_load_from_archive(0x24, 0x3, 0x42, 0x300, 0x0, 0x0, 0x30, 0x2, 0x0);
    tim_load_from_archive(0x24, 0x5, 0x43, 0x300, 0x0, 0x4, 0x30, 0x4, 0x0);
    tim_load_from_archive(0x24, 0x7, 0x44, 0x300, 0x0, 0x8, 0x30, 0x6, 0x0);
    tim_load_from_archive(0x24, 0x9, 0x45, 0x300, 0x0, 0x14, 0x30, 0x8, 0x0);
    tim_load_from_archive(0x24, 0xb, 0x46, 0x300, 0x0, 0x18, 0x30, 0xa, 0x0);
    tim_load_from_archive(0x24, 0xd, 0x47, 0x300, 0x0, 0xc, 0x30, 0xc, 0x0);
    tim_load_from_archive(0x24, 0x2, 0x0, 0x300, 0x0, 0x0, 0x30, 0x1, 0x0);
    tim_load_from_archive(0x24, 0x4, 0x1, 0x300, 0x0, 0x4, 0x30, 0x3, 0x0);
    tim_load_from_archive(0x24, 0x6, 0x2, 0x300, 0x0, 0x8, 0x30, 0x5, 0x0);
    tim_load_from_archive(0x24, 0x8, 0x3, 0x300, 0x0, 0x14, 0x30, 0x7, 0x0);
    tim_load_from_archive(0x24, 0xa, 0x4, 0x300, 0x0, 0x18, 0x30, 0x9, 0x0);
    tim_load_from_archive(0x24, 0xc, 0x5, 0x300, 0x0, 0xc, 0x30, 0xb, 0x0);
    tim_load_from_archive(0x1f, 0x10, 0x9, 0x300, 0x0, 0x1c, 0x30, 0xf, 0x0);
    tim_load_from_archive(0x1f, 0x11, 0xa, 0x300, 0x0, 0x0, 0x4c, 0xf, 0x0);
    chr[0] = char_select[0];
    chr[1] = char_select[4];
    chr[2] = char_select[8];
    chr[3] = char_select[0xC];
    alt[0] = char_select[0x10];
    alt[1] = char_select[0x14];
    alt[2] = char_select[0x18];
    alt[3] = char_select[0x1C];
    for (i = 0; i < 4; i++) {
#ifdef PORT_PS1
        chr[i] = port_char_idx(chr[i]);     /* the name of a guest is loaded over that one, below */
#endif
        if (chr[i] == 8 && alt[i] == 4) {
            chr[i] = 0x22;
        } else if (chr[i] == 0xB && (alt[i] == 1 || alt[i] == 3)) {
            chr[i] = 0x23;
        } else if (chr[i] == 0x1D && alt[i] == 4) {
            chr[i] = 0x24;
        } else if (chr[i] == 0x11 && alt[i] == 1) {
            chr[i] = 0x25;
        } else if (chr[i] == 0xF && (alt[i] == 0 || alt[i] == 7)) {
            chr[i] = 0x26;
        } else if (chr[i] == 0x21) {
            chr[i] = 0x27;
        }
    }
    if (chr[0] >= 0x27) {
        tim_load_from_archive(0x24, 0x15, portrait[chr[0]], 0x300, 0, 0x1C, 0x52, 0x13, 0);
    } else {
        tim_load_from_archive(0x21, 0x15, portrait[chr[0]], 0x300, 0, 0x1C, 0x52, 0x13, 0);
    }
    if (chr[1] >= 0x27) {
        tim_load_from_archive(0x24, 0x16, portrait[chr[1]], 0x300, 0, 0x1C, 0x60, 0x13, 0);
    } else {
        tim_load_from_archive(0x21, 0x16, portrait[chr[1]], 0x300, 0, 0x1C, 0x60, 0x13, 0);
    }
    if (chr[2] >= 0x27) {
        tim_load_from_archive(0x24, 0x17, portrait[chr[2]], 0x300, 0, 0x1C, 0x6E, 0x13, 0);
    } else {
        tim_load_from_archive(0x21, 0x17, portrait[chr[2]], 0x300, 0, 0x1C, 0x6E, 0x13, 0);
    }
    if (chr[3] >= 0x27) {
        tim_load_from_archive(0x24, 0x18, portrait[chr[3]], 0x300, 0, 0, 0x6E, 0x13, 0);
    } else {
        tim_load_from_archive(0x21, 0x18, portrait[chr[3]], 0x300, 0, 0, 0x6E, 0x13, 0);
    }
#ifdef PORT_PS1
    for (i = 0; i < 4; i++) {
        s32 c = ((s32 *)char_select)[i];

        if (PORT_IS_GUEST(c)) {
            guest_sprite_load(2 + c - PORT_CHAR_DRB, 0x15 + i, 0x300, 0, i < 3 ? 0x1C : 0, i < 3 ? 0x52 + 14 * i : 0x6E,
                              0x13, 0);
        }
    }
#endif
    if (D_802434F2 == 0) {
        tim_load_from_archive(0x24, 0x12, 0xD, 0x300, 0, 0x36, 0x30, 0x10, 0);
        tim_load_from_archive(0x24, 0x13, 0x59, 0x300, 0, 0x36, 0x50, 0x11, 0);
        tim_load_from_archive(0x1F, 0x14, 0xC, 0x300, 0, 0x36, 0x62, 0x12, 0);
    } else {
        tim_load_from_archive(0x24, 0x12, 0xC, 0x300, 0, 0x36, 0x30, 0x10, 0);
        tim_load_from_archive(0x24, 0x13, 0x5A, 0x300, 0, 0x36, 0x50, 0x11, 0);
        tim_load_from_archive(0x1F, 0x14, 0xE, 0x300, 0, 0x36, 0x62, 0x12, 0);
    }
}

void SetPolyFT4_maybe(void *);
s32 AddPrim(s32, s32);
void SetSemiTrans_maybe(s32, s32);

#ifndef PORT_PS1                        /* port/life_bars.c */
/* Queue two POLY_FT4 from the texture table D_803A5388 (frame of side/slot, then the chosen character's portrait) */
void life_bar_portrait_draw(s32 side, s32 slot, s32 x, s32 y)
{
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
    } PolyFT4_8016D4AC;
    typedef struct {
        s16 u, v, w, h;
        u8 pad[4];
        u16 tpage[3];
        u16 clut;
    } TexRec_8016D4AC;
    PolyFT4_8016D4AC *p;
    PolyFT4_8016D4AC *q;
    TexRec_8016D4AC *t;
    s32 idx;
    TexRec_8016D4AC *tab;
    s32 grey;

    idx = side * 2 + slot + 0x15;
    p = (PolyFT4_8016D4AC *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    do {
        grey = 0x83;
    } while (0);
    tab = (TexRec_8016D4AC *)D_803A5388;
    t = &tab[idx];
    p->r0 = grey;
    p->g0 = grey;
    p->b0 = grey;
    p->tpage = t->tpage[0];
    p->clut = t->clut;
    p->u0 = t->u;
    p->v0 = t->v;
    p->u1 = t->u + t->w;
    p->v1 = t->v;
    p->u2 = t->u;
    p->v2 = t->v + t->h;
    p->u3 = t->u + t->w;
    p->v3 = t->v + t->h;
    p->x0 = x;
    p->y0 = y >> D_802434F2;
    p->x1 = t->w + x;
    p->y1 = y >> D_802434F2;
    p->x2 = x;
    p->y2 = (y + t->h) >> D_802434F2;
    p->x3 = t->w + x;
    p->y3 = (y + t->h) >> D_802434F2;
    AddPrim(ui_ot, (s32)p);

    q = (PolyFT4_8016D4AC *)D_80243550;
    D_80243550 = (s32)(q + 1);
    SetPolyFT4_maybe(q);
    q->r0 = 0x7A;
    q->g0 = 0x7A;
    q->b0 = 0x7A;
    idx = D_803A6248[port_char_idx(*(s32 *)(char_select + slot * 4 + side * 8))] + 0x10;
    SetSemiTrans_maybe((s32)q, 1);
    t = &tab[idx];
    q->tpage = t->tpage[1];
    q->clut = t->clut;
    q->u0 = t->u;
    q->v0 = t->v;
    q->u1 = t->u + t->w;
    q->v1 = t->v;
    q->u2 = t->u;
    q->v2 = t->v + t->h;
    q->u3 = t->u + t->w;
    q->v3 = t->v + t->h;
    q->x0 = x;
    q->y0 = y >> D_802434F2;
    q->x1 = t->w + x;
    q->y1 = y >> D_802434F2;
    q->x2 = x;
    q->y2 = (y + t->h) >> D_802434F2;
    q->x3 = t->w + x;
    q->y3 = (y + t->h) >> D_802434F2;
    AddPrim(ui_ot, (s32)q);
}
#endif

s32 AddPrim(s32, s32);

typedef struct {
    u32 tag;
    u32 mode;
    u8 r, g, b, code;
    s16 x, y;
    u8 u, v;
    u16 clut;
    s16 w, h;
} TSprt_8016D7D8;

typedef struct {
    s16 u, v, uw, vh, w, h;
    u16 tpage[3];
    u16 clut;
} TexRec_8016D7D8;

/* Draw the two round-start sprites, then for each side the won-round marks (lit / unlit) with the blink of the
   newest one */
void draw_round_win_marks(void)
{
    TSprt_8016D7D8 *p;
    TexRec_8016D7D8 *t;
    Player *pl;
    s32 *flash;
    s32 side;
    s32 off;
    s32 i;
    s16 x;
    s32 y;
    s16 dx;
    s32 one;
    s16 h;
    s32 ot;
    u32 m;
    s32 tg;
    u32 c48;
    s32 cd;

    if (D_802434B0 != 0) {
        TexRec_8016D7D8 *tb;

        m = 0xE1000200;
        tb = (TexRec_8016D7D8 *)D_803A5388;
        p = (TSprt_8016D7D8 *)D_80243550;
        D_80243550 = (s32)(p + 1);
        p->tag = 0x05000000;
        p->code = 0x64;
        {
            u32 tp = tb[18].tpage[0];

            p->r = 0x80;
            p->g = 0x80;
            p->b = 0x80;
            p->mode = tp | m;
        }
        p->clut = tb[18].clut;
        p->u = tb[18].u;
        p->v = tb[18].v;
        p->w = tb[18].w;
        p->h = tb[18].h;
        p->x = 0xA;
        p->y = 0x1B8 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
    }
    if (D_802434B4 != 0) {
        TexRec_8016D7D8 *tb;

        m = 0xE1000200;
        tb = (TexRec_8016D7D8 *)D_803A5388;
        p = (TSprt_8016D7D8 *)D_80243550;
        D_80243550 = (s32)(p + 1);
        p->tag = 0x05000000;
        p->code = 0x64;
        {
            u32 tp = tb[18].tpage[0];

            p->r = 0x80;
            p->g = 0x80;
            p->b = 0x80;
            p->mode = tp | m;
        }
        p->clut = tb[18].clut;
        p->u = tb[18].u;
        p->v = tb[18].v;
        p->w = tb[18].w;
        p->h = tb[18].h;
        p->x = 0x1E0;
        p->y = 0x1B8 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
    }
    if (rounds_to_win >= 2) {
        side = 0;
        one = 1;
        pl = players;
        off = 0;
        flash = D_80243C48;
        cd = 0x64;
        tg = 0x05000000;
        c48 = (u32)D_80243C48;
    next_side:
        x = 0x124;
            if (side == 0) {
                x = 0xC8;
                y = 0x4F;
                dx = -0x12;
            } else {
                y = 0x4F;
                dx = 0x12;
            }
#ifdef PORT_PS1
            if (port_one)               /* as high as the only bar */
                y -= 8;
#endif
            if (pl->round_wins == 0) {
                *(s32 *)(off + (u32)D_80243C28) = 0;
            } else if (*(s32 *)(off + (u32)D_80243C28) < pl->round_wins) {
                *(s32 *)(off + (u32)&D_80243C20) = one;
                *(s32 *)(off + (u32)D_80243C28) = pl->round_wins;
                *(s32 *)(off + (u32)&D_80243C30) = 0xB4;
                *(s32 *)(off + (u32)&D_80243C38) = 0xB;
                *(s32 *)(off + (u32)&D_80243C40) = 0;
                *flash = one;
            }
            if (*(s32 *)(off + (u32)&D_80243C20) == one) {
                if (*(s32 *)(off + (u32)&D_80243C30) > 0) {
                    *(s32 *)(off + (u32)&D_80243C30) -= 1;
                    *(s32 *)(off + (u32)&D_80243C40) += 1;
                    if (*(s32 *)(off + (u32)&D_80243C38) == *(s32 *)(off + (u32)&D_80243C40)) {
                        *flash ^= 1;
                        *(s32 *)(off + (u32)&D_80243C40) = 0;
                        { s32 f = *flash; *(s32 *)(off + (u32)&D_80243C38) -= f; }
                        if (*(s32 *)(off + (u32)&D_80243C38) == one) {
                            *(s32 *)(off + (u32)&D_80243C38) = 2;
                        }
                    }
                } else {
                    *(s32 *)(off + c48) = one;
                }
            }
            i = 0;
            if (rounds_to_win != 0) {
                s32 o2 = off;
                s32 y2;
                u32 mm;
                t = (TexRec_8016D7D8 *)D_803A5388;
                y2 = y;
            next_mark:
                if (i < pl->round_wins
                    && !(*(s32 *)(o2 + (u32)&D_80243C20) == one
                         && *(s32 *)(o2 + (u32)D_80243C28) - 1 == i
                         && *(s32 *)(o2 + c48) == 0)) {
                    mm = 0xE1000200;
                    p = (TSprt_8016D7D8 *)D_80243550;
                    D_80243550 = (s32)(p + 1);
                    p->tag = tg;
                    p->code = cd;
                    {
                        u32 tp = t[19].tpage[0];

                        p->r = 0xA0;
                        p->g = 0xA0;
                        p->b = 0xA0;
                        p->mode = tp | mm;
                    }
                    p->clut = t[19].clut;
                    p->u = t[19].u;
                    p->v = t[19].v;
                    p->w = t[19].w;
                    ot = ui_ot;
                    h = t[19].h;
                } else {
                    mm = 0xE1000200;
                    p = (TSprt_8016D7D8 *)D_80243550;
                    D_80243550 = (s32)(p + 1);
                    p->tag = tg;
                    p->code = cd;
                    {
                        u32 tp = t[20].tpage[0];

                        p->r = 0x80;
                        p->g = 0x80;
                        p->b = 0x80;
                        p->mode = tp | mm;
                    }
                    p->clut = t[20].clut;
                    p->u = t[20].u;
                    p->v = t[20].v;
                    p->w = t[20].w;
                    ot = ui_ot;
                    h = t[20].h;
                }
                p->x = x;
                p->y = y2 >> D_802434F2;
                do {
                    p->h = h;
                    AddPrim(ot, (s32)p);
                } while (0);
                i++;
                x += dx;
                if (i < rounds_to_win) {
                    goto next_mark;
                }
            }
            pl++;
            off += 4;
            side++;
            flash++;
            if (side < 2) {
                goto next_side;
            }
    }
}

void SetPolyFT4_maybe(void *);
s32 AddPrim(s32, s32);
void life_bar_portrait_draw(s32 side, s32 slot, s32 x, s32 y);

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
} PolyFT4_8016DD38;

typedef struct {
    s16 u, v, w, h;
    u8 pad[4];
    u16 tpage[3];
    u16 clut;
} TexRec_8016DD38;

typedef struct {
    s32 pad0[12];
    s32 hp[2][2];
    s32 x40[2][2];
    s32 hp_max[2][2];
    s32 x60[2][2];
} CharSel_8016DD38;

#define AT_8016DD38(a) (*(s32 *)((side * 8 + slot * 4) + (u32)(a)))
#define CS_8016DD38 ((CharSel_8016DD38 *)((side * 8 + slot * 4) + (u32)char_select))
/* word of the array a, and character record, of the fighter (side, slot) */
#define ATP_8016DD38(a) ((s32 *)((slot * 4 + side * 8) + (u32)(a)))
#define CSP_8016DD38 ((CharSel_8016DD38 *)((slot * 4 + side * 8) + (u32)char_select))

#define POLY_TEX(p, t, col)                     \
    (p)->r0 = (p)->g0 = (p)->b0 = (col);        \
    (p)->u0 = (t)->u;                           \
    (p)->v0 = (t)->v;                           \
    (p)->u1 = (t)->u + (t)->w;                  \
    (p)->v1 = (t)->v;                           \
    (p)->u2 = (t)->u;                           \
    (p)->v2 = (t)->v + (t)->h;                  \
    (p)->u3 = (t)->u + (t)->w;                  \
    (p)->v3 = (t)->v + (t)->h;                  \
    (p)->tpage = (t)->tpage[0];                 \
    (p)->clut = (t)->clut;

#define POLY_XY(p, l, r, top, bot)              \
    (p)->x0 = (l);                              \
    (p)->y0 = (top);                            \
    (p)->x1 = (r);                              \
    (p)->y1 = (top);                            \
    (p)->x2 = (l);                              \
    (p)->y2 = (bot);                            \
    (p)->x3 = (r);                              \
    (p)->y3 = (bot);

#ifndef PORT_PS1                        /* port/life_bars.c */
/* Life bar of one fighter (side, slot): blink when low, damage trail easing down, then seven POLY_FT4 (frame, trail,
   life, recoverable part, two end caps) */
void draw_life_bar(s32 side, s32 slot, s32 y, s32 mode)
{
    PolyFT4_8016DD38 *p;
    TexRec_8016DD38 *t;
    s32 *trail;
    s32 flash;
    s32 w;
    s32 top;
    s32 bot;
    s32 left;
    s32 right;
    s32 cap0;
    s32 cap1;
    s32 a;
    s32 b;
    s32 c;
    s32 col;
    CharSel_8016DD38 *cs;
    u8 *pl;
    s32 k;
    s32 idx;

    pl = (u8 *)players;
    k = side << 1;
    idx = (((((((k + side) << 2) + side) << 2) + side) << 2) - side) << 5;
    k = 1;
    if (pl[idx + 0x112] == k) {
        if (AT_8016DD38(D_803A6228) == 0) {
            AT_8016DD38(D_803A6228) = 4;
        }
        if (AT_8016DD38(D_803A6228) >= 3) {
            AT_8016DD38(D_803A6218) = (s32)((double)(AT_8016DD38(D_803A6208) - CS_8016DD38->x40[0][0]) * 0.4);
            AT_8016DD38(D_803A6218) = AT_8016DD38(D_803A6218) + CS_8016DD38->x40[0][0];
        } else {
            AT_8016DD38(D_803A6218) = 0;
        }
        AT_8016DD38(D_803A6228)--;
    } else {
        AT_8016DD38(D_803A6208) = CS_8016DD38->x40[0][0];
        AT_8016DD38(D_803A6218) = 0;
        AT_8016DD38(D_803A6228) = 0;
    }
    mode = mode * 40;
    if (CS_8016DD38->x60[0][0] >= 0x78) {
        s32 *blink = &AT_8016DD38(D_803A61F8);

        if (*blink == 0) {
            *blink = 8;
        }
        flash = 0;
        if (*blink >= 4) {
            flash = 1;
            if (mode != 40) {
                mode = 20;
            }
        }
        AT_8016DD38(D_803A61F8)--;
    } else {
        AT_8016DD38(D_803A61F8) = 0;
        flash = 0;
    }

    /* frame */
    p = (PolyFT4_8016DD38 *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    w = 0xC3;
    w = (CS_8016DD38->hp[0][0] / 100) * w;
    w = w / (CS_8016DD38->hp_max[0][0] / 100);
    t = &((TexRec_8016DD38 *)&D_803A5388[2])[flash];
    top = (0x31 - y) >> D_802434F2;
    bot = top + (0x1B >> D_802434F2);
#ifdef PORT_PS1
#define BAR_OUT (port_one ? 6 : y)      /* 1 ON 1: the only bar of a side is lower than the first one, not nearer the edge */
#else
#define BAR_OUT y
#endif
    if (side == 0) {
        right = 0xD9 - BAR_OUT;
        left = right - w;
        cap0 = 0x10 - BAR_OUT;
        cap1 = cap0 + 0xC9;
        if (mode == 40) {
            life_bar_portrait_draw(0, slot, cap0, 0x4F - y);
        }
    } else {
        left = BAR_OUT + 0x125;
        right = left + w;
        cap0 = BAR_OUT + 0x11F;
        cap1 = BAR_OUT + 0x1E8;
        if (mode == 40) {
            life_bar_portrait_draw(side, slot, BAR_OUT + 0x18A, 0x4F - y);
        }
    }
    POLY_XY(p, left, right, top, bot);
    POLY_TEX(p, t, mode + 0x58);
    AddPrim(ui_ot, (s32)p);

    /* trail */
    {
        u8 *base = char_select;

        cs = (CharSel_8016DD38 *)((slot * 4 + side * 8) + (u32)base);
    }
    trail = ATP_8016DD38(D_803A6238);
    if (cs->hp[0][0] < *trail) {
        *trail = *trail - cs->hp_max[0][0] / 400;
    }
    if (cs->hp[0][0] > *trail) {
        *trail = cs->hp[0][0];
    }
    if (cs->hp[0][0] == 0) {
        *trail = 0;
        cs->x40[0][0] = 0;
    }
    p = (PolyFT4_8016DD38 *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    {
        s32 *hpm = cs->hp_max[0];

        w = 0xC3;
        w = ((*trail - cs->hp[0][0]) / 100) * w;
        w = w / (hpm[0] / 100);
    }
    t = &((TexRec_8016DD38 *)&D_803A5388[4])[flash];
    b = left;
    if (side == 0) {
        a = left - w;
    } else {
        a = right;
        b = a + w;
    }
    POLY_XY(p, a, b, top, bot);
    POLY_TEX(p, t, mode + 0x58);
    AddPrim(ui_ot, (s32)p);

    /* recoverable part */
    p = (PolyFT4_8016DD38 *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    w = 0xC3;
    w = (CS_8016DD38->x40[0][0] / 100) * w;
    w = w / (CS_8016DD38->hp_max[0][0] / 100);
    t = &((TexRec_8016DD38 *)&D_803A5388[12])[flash];
    if (side == 0) {
        y = a;
        c = right - w;
    } else {
        c = b;
        y = left + w;
    }
    POLY_XY(p, c, y, top, bot);
    POLY_TEX(p, t, mode + 0x58);
    AddPrim(ui_ot, (s32)p);

    /* pending recovery */
    if (AT_8016DD38(D_803A6218) != 0) {
        p = (PolyFT4_8016DD38 *)D_80243550;
        D_80243550 = (s32)(p + 1);
        SetPolyFT4_maybe(p);
        w = 0xC3;
        w = (AT_8016DD38(D_803A6218) / 100) * w;
        w = w / (CS_8016DD38->hp_max[0][0] / 100);
        t = &((TexRec_8016DD38 *)&D_803A5388[12])[flash];
        if (side == 0) {
            y = c;
            c = right - w;
        } else {
            do {
                c = y;
                y = left + w;
            } while (0);
        }
        POLY_XY(p, c, y, top, bot);
        POLY_TEX(p, t, mode + 0x58);
#ifdef PORT_PS1
        port_addprim((void *)(ui_ot), (void *)((s32)p));
#else
        AddPrim(ui_ot, (s32)p);
#endif
    }

    /* inner edge */
    p = (PolyFT4_8016DD38 *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    t = &((TexRec_8016DD38 *)&D_803A5388[6])[flash];
    {
        s32 l;
        s32 r;

        if (side == 0) {
            r = c;
            l = cap0 + 6;
        } else {
            l = y;
            r = cap1;
        }
        col = mode + 0x58;
        POLY_XY(p, l, r, top, bot);
        POLY_TEX(p, t, col);
    }
#ifdef PORT_PS1
    port_addprim((void *)(ui_ot), (void *)((s32)p));
#else
    AddPrim(ui_ot, (s32)p);
#endif

    /* end caps */
    p = (PolyFT4_8016DD38 *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    t = &((TexRec_8016DD38 *)&D_803A5388[8])[flash];
    POLY_XY(p, cap0, cap0 + 8, top, bot);
    POLY_TEX(p, t, col);
    AddPrim(ui_ot, (s32)p);

    p = (PolyFT4_8016DD38 *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    t = &((TexRec_8016DD38 *)&D_803A5388[8])[flash + 2];
    POLY_XY(p, cap1, cap1 + 8, top, bot);
    POLY_TEX(p, t, col);
#ifdef PORT_PS1
    port_addprim((void *)(ui_ot), (void *)((s32)p));
#else
    AddPrim(ui_ot, (s32)p);
#endif
}
#endif

#undef AT_8016DD38
#undef CS_8016DD38
#undef ATP_8016DD38
#undef CSP_8016DD38
#undef POLY_TEX
#undef POLY_XY

s32 text_width(char *s, u8 n, s32 size);
void draw_text_scaled(char *, s32, s32, s32, s32, s32);

/* Equalise the two 0x3E4 gauges (bonus 10 on a tie), then print both as a percentage */
void vs_health_bar_percent(Player *p1, Player *p2)
{
    s32 bonus;
    s32 cost;
    u16 hp1;
    u16 hp2;
    s32 col1;
    s32 col2;

    bonus = 0;
    cost = 0;
    if (p1->life_ratio * 100 / 4096 == p2->life_ratio * 100 / 4096) {
        if (p1->life_ratio * 100 / 4096 == 100) {
            cost = 10;
        }
        bonus = 10;
    }
    hp1 = p1->life_ratio;
    hp2 = p2->life_ratio;
    if (hp1 > hp2) {
        col1 = 0xD;
        p1->life_ratio = hp1 + (bonus - cost);
        col2 = 0xE;
        p2->life_ratio -= cost;
    } else if (hp1 < hp2) {
        col1 = 0xE;
        p2->life_ratio = hp2 + (bonus - cost);
        col2 = 0xD;
        p1->life_ratio -= cost;
    } else {
        col1 = 0;
        col2 = 0;
    }
    draw_text_scaled(D_80243260,
                  0xB6 - text_width(D_80243260, p1->life_ratio * 100 / 4096, 0x14),
                  100, col1, p1->life_ratio * 100 / 4096, 0x14);
    draw_text_scaled(D_80243260, 0x14A, 100, col2, p2->life_ratio * 100 / 4096, 0x14);
}

void SetPolyFT4_maybe(void *);
s32 AddPrim(s32, s32);

/* Queue the two grey POLY_FT4 plates of texture records 0 and 1 (at x 0x4D and 0x14C, y 0x1B3) */
void demo_name_plates_draw(void)
{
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
    } PolyFT4;
    typedef struct {
        s16 u, v, w, h;
        u8 pad[4];
        u16 tpage[3];
        u16 clut;
    } TexRec;
    PolyFT4 *p;
    PolyFT4 *q;
    TexRec *t;
    s32 grey;
    s32 y;

    p = (PolyFT4 *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    grey = 0x83;
    t = (TexRec *)D_803A5388;
    y = 0x1B3;
    p->r0 = grey;
    p->g0 = grey;
    p->b0 = grey;
    p->tpage = t[0].tpage[0];
    p->clut = t[0].clut;
    p->u0 = t[0].u;
    p->v0 = t[0].v;
    p->u1 = t[0].u + t[0].w;
    p->v1 = t[0].v;
    p->u2 = t[0].u;
    p->v2 = t[0].v + t[0].h;
    p->u3 = t[0].u + t[0].w;
    p->v3 = t[0].v + t[0].h;
    p->x0 = 0x4D;
    p->y0 = y >> D_802434F2;
    p->x1 = t[0].w + 0x4D;
    p->y1 = y >> D_802434F2;
    p->x2 = 0x4D;
    p->y2 = (t[0].h + y) >> D_802434F2;
    p->x3 = t[0].w + 0x4D;
    p->y3 = (t[0].h + y) >> D_802434F2;
    AddPrim(ui_ot, (s32)p);

    q = (PolyFT4 *)D_80243550;
    D_80243550 = (s32)(q + 1);
    SetPolyFT4_maybe(q);
    q->r0 = grey;
    q->g0 = grey;
    q->b0 = grey;
    q->tpage = t[1].tpage[0];
    q->clut = t[1].clut;
    q->u0 = t[1].u;
    q->v0 = t[1].v;
    q->u1 = t[1].u + t[1].w;
    q->v1 = t[1].v;
    q->u2 = t[1].u;
    q->v2 = t[1].v + t[1].h;
    q->u3 = t[1].u + t[1].w;
    q->v3 = t[1].v + t[1].h;
    q->x0 = 0x14C;
    y >>= D_802434F2;
    q->y0 = y;
    q->x1 = t[1].w + 0x14C;
    q->y1 = y;
    q->x2 = 0x14C;
    q->y2 = (t[1].h + 0x1B3) >> D_802434F2;
    q->x3 = t[1].w + 0x14C;
    q->y3 = (t[1].h + 0x1B3) >> D_802434F2;
    AddPrim(ui_ot, (s32)q);
}

void life_bar_trail_init(void)
{
    CharSelect *src;

    src = (CharSelect *)char_select;
    D_803A6238[0] = src->life[0][0];
    D_803A6238[2] = (s32) src->life[1][0];
    D_803A6238[1] = (s32) src->life[0][1];
    D_803A6238[3] = (s32) src->life[1][1];
}

void round_win_marks_blink_reset(void)
{
    D_80243C20 = 0;
    D_80243C24 = 0;
    D_80243C30 = 0;
    D_80243C34 = 0;
    D_80243C38 = 0;
    D_80243C40 = 0;
    D_80243C3C = 0;
    D_80243C44 = 0;
    *D_80243C48 = 1;
}

s32 player_status_bits(s32 n);

typedef struct {
    u8 id;
    u8 next[4];
    u8 pad;
    s16 chr;
    u8 pad2[4];
} SelCell;

extern u8 D_8019FAE4_grid[] ALIAS("D_8019FAE4");

static inline s32 select_find_cell(s32 *sel, s32 chr)
{
    s32 i;
    SelCell *c;

    c = (SelCell *)D_8019FAE4_grid;
#ifdef PORT_PS1
    if (chr < 0x22 || PORT_IS_GUEST(chr)) {
        for (i = 0; i < GUEST_CELLS + 2; i++, c++) {
#else
    if (chr < 0x22) {
        for (i = 0; i < 0x24; i++, c++) {
#endif
            if (chr == c->chr) {
                sel[1] = i;
                return chr;
            }
        }
    }
    sel[1] = 0;
    return D_8019FAEA[0];
}

/* Place the selection cursor from the side's mode (player_status_bits): reset, or back on the grid cell of the saved
   character D_802434D0 */
void select_cursor_set_from_pick(s32 unused, s32 *sel, s32 side)
{
    s32 chr;
    s32 alt;

    switch (player_status_bits(side)) {
    case 0:
        chr = 0;
        alt = 0;
        break;
    case 1:
        chr = 0;
        alt = 0;
        break;
    case 2:
        chr = *(u16 *)((side << 2) + (u8 *)&D_802434D0);
        alt = 0;
        chr = select_find_cell(sel, chr);
        break;
    case 3:
        chr = *(u16 *)((side << 2) + (u8 *)&D_802434D0);
        alt = 0;
        chr = select_find_cell(sel, chr);
        break;
    }
    sel[4] = chr;
    sel[5] = alt;
}

u8 flag_byte_get(s32 a, s32 b);

/* Every 3 ticks, advance the slot cursor to the next available character (0..0x21) that differs from the chosen one */
void select_cycle_auto_pick(s32 arg0, s32 arg1)
{
    s32 *timer;
    s32 *sel;
    s32 *chosen;
    s32 ok;
    s32 v;

    timer = (s32 *)D_80243C50 + arg0;
    if (++*timer >= 3) {
        *timer = 0;
        sel = &D_80243C70[arg0];
        { u8 *b = char_select; chosen = (s32 *)(b + arg0 * 8); }
    next:
        v = *sel + 1;
        *sel = v;
        if (v == 0x22) {
            *sel = 0;
        }
        if (arg1 < 0xB4) {
            ok = ((s32 (*)(s32, s32))flag_byte_get)((s32)D_802FE178, *sel);
        } else {
            ok = ((s32 (*)(s32, s32))flag_byte_get)((s32)D_802FE1C8, *sel);
        }
        if (ok == 0) {
            goto next;
        }
        if (*sel == *chosen) {
            goto next;
        }
    }
}

void select_cycle_auto_pick(s32 arg0, s32 arg1);
void sound_slot_play(s32 arg0, s32 arg1);

extern u8 D_8019FAE4_grid[] ALIAS("D_8019FAE4");

/* Move the selection cursor on the character grid D_8019FAE4 by pad direction (skipping empty cells, random cell
   0x23), remember the previous cell */
void select_move_cursor(s32 unused, s32 *sel, s32 pad, s32 last_pad, s32 *changed, s32 side, s32 autopick)
{
    typedef struct {
        u8 id;
        u8 next[4];
        u8 pad;
        s16 chr;
        u8 pad2[4];
    } Cell;
    s32 cur;
    s32 next;

    select_cycle_auto_pick(side, autopick);
    cur = sel[1];
    if (autopick == 0) {
        if (((Cell *)D_8019FAE4_grid)[cur].chr != 0x23 && pad == 0xFFFF) {
            next = 0;
        } else {
            next = cur;
        }
        goto play;
    }
    if (pad & 0xC00) {
        pad &= 0xC00;
    }
    switch (pad) {
    case 0x800:
        next = ((Cell *)D_8019FAE4_grid)[cur].next[2];
        break;
    case 0x400:
        next = ((Cell *)D_8019FAE4_grid)[cur].next[3];
        break;
    case 0x2000:
        next = ((Cell *)D_8019FAE4_grid)[cur].next[0];
        break;
    case 0x1000:
        next = ((Cell *)D_8019FAE4_grid)[cur].next[1];
        break;
    default:
        sel[4] = ((Cell *)D_8019FAE4_grid)[sel[1]].chr;
        if (sel[4] == 0x23) {
            *(s32 *)((side << 2) + D_80243C78) = 1;
            sel[4] = D_80243C70[side];
            *changed = 1;
        } else {
            *(s32 *)((side << 2) + D_80243C78) = 0;
            *changed = 0;
        }
        return;
    }
check:
    if (((Cell *)D_8019FAE4_grid)[next].chr == 0x23 && last_pad != pad) {
        next = 0x24;
    }
play:
    select_cycle_auto_pick(side, autopick);
    *changed = 0;
    sound_slot_play(0x113, 0x15);
    if (((Cell *)D_8019FAE4_grid)[next].chr == 0x22) {
        switch (pad) {
        case 0x800:
            next = ((Cell *)D_8019FAE4_grid)[next].next[2];
            break;
        case 0x400:
            next = ((Cell *)D_8019FAE4_grid)[next].next[3];
            break;
        case 0x2000:
            next = ((Cell *)D_8019FAE4_grid)[next].next[0];
            break;
        case 0x1000:
            next = ((Cell *)D_8019FAE4_grid)[next].next[1];
            break;
        }
        goto check;
    }
    if (next != 0x24 && next != cur) {
        {
            u16 *hist = (u16 *)(side * 4 + (u32)&D_80243C80);
            hist[1] = hist[0];
            hist[0] = sel[1];
        }
        sel[1] = next;
        sel[5] = 0;
        *changed = 1;
    }
    sel[4] = ((Cell *)D_8019FAE4_grid)[sel[1]].chr;
    *(s32 *)((side << 2) + D_80243C78) = 0;
    if (sel[4] == 0x23) {
        *(s32 *)((side << 2) + D_80243C78) = 1;
        sel[4] = D_80243C70[side];
        *changed = 1;
    }
}

s32 ai_rand_range(s32);
u8 select_slot_state(u8 chr, u8 mode, u8 def);
s32 select_costume_override_apply_maybe(s32 arg0, s32 arg1, s32 *arg2);
s32 char_record_lookup(s32 arg0, s32 arg1);
void sound_slot_play_dup(s32 arg0, s32 arg1);
s32 sound_entry_play(s16 arg0);
void sound_slot_play(s32 arg0, s32 arg1);

/* Turn the pressed button into the costume (sel[5]) of the cursor character, avoid the opponent's pair, then preview
   voice and sound */
s32 select_apply_costume_button(s32 *ctl, s32 *sel, s32 side, s32 pad)
{
    typedef struct {
        s32 chr[2][2];
        s32 alt[2][2];
        u8 pad[0x50];
        s32 f70;
        s32 f74;
        s32 human[2];
    } SelState_8016F68C;
    typedef struct {
        u8 pad[0x10];
        s16 voice;
        u8 pad2[2];
    } CharRec_8016F68C;
    s32 other;
    s32 i;
    s32 chr;
    s32 alt;
    u8 *rec;

    other = side == 0;
    if (ctl[2] != 0) {
        s32 mask = 0x3E0;
        if (D_802434BE == 0) {
            mask = 0x83E0;
        }
        if ((mask & pad) == 0) {
            return 1;
        }
    } else {
        pad = 0x200;
    }
#ifdef PORT_PS1
    if (sel[1] < 36 && D_80029C08[sel[1]] == 0x23) {
#else
    if (D_80029C08[sel[1]] == 0x23) {
#endif
        switch (ai_rand_range(5)) {
        case 0:
            pad = 0x200;
            break;
        case 1:
            pad = 0x100;
            break;
        case 2:
            pad = 0x80;
            break;
        case 3:
            pad = 0x40;
            break;
        case 4:
            pad = 0x20;
            break;
        }
    }
    if (((SelState_8016F68C *)char_select)->human[side] == 1 && ((SelState_8016F68C *)char_select)->chr[side][0] == sel[4]) {
        return 1;
    }
    if (pad & 0x200) {
        sel[5] = 0;
    } else if (pad & 0x40) {
        sel[5] = 1;
    } else if (pad & 0x100) {
        s32 c = sel[4];
        if ((s8)D_8001110C[c * 8 + 2] == -1 || D_802FE1F0[c] == 0) {
            sel[5] = 0;
        } else {
            sel[5] = 2;
        }
    } else if (pad & 0x20) {
        s32 c = sel[4];
        if ((s8)D_8001110C[c * 8 + 3] == -1 || D_802FE1F0[c] == 0) {
            sel[5] = 1;
        } else {
            sel[5] = 3;
        }
    } else if (pad & 0x80) {
        if ((s8)D_8001110C[sel[4] * 8 + 4] == -1) {
            sel[5] = 0;
        } else {
            sel[5] = 4;
        }
    } else if (pad & 0x8000) {
        if (D_802434BE == 0) {
            if ((s8)D_8001110C[sel[4] * 8 + 4] == -1) {
                return 1;
            }
            sel[5] = 4;
        }
    }
    if (*(s32 *)((side << 2) + D_80243C78) == 1) {
        s32 c = sel[4];
        if (c == 7 && ai_rand_range(6) == 0) {
            sel[5] = c;
        }
    }
    if (((SelState_8016F68C *)char_select)->f70 == 0 && ((SelState_8016F68C *)char_select)->f74 == 0) {
        for (i = 0; i < 2; i++) {
            if (((SelState_8016F68C *)char_select)->chr[other][i] == sel[4] && ((SelState_8016F68C *)char_select)->alt[other][i] == sel[5]) {
                sel[5] = ((u8 (*)(u8, u8))select_slot_state)(sel[4], sel[5]);
            }
        }
    }
    select_costume_override_apply_maybe(side, sel[4], &sel[5]);
    chr = sel[4];
    alt = sel[5];
    {
        s32 c = chr;
        s32 c7;
        s32 a8;

        c7 = c;
        a8 = alt;
        sel[7] = c7;
        sel[8] = a8;
        rec = (u8 *)char_record_lookup(c, alt);
    }
    if (chr == 15 && (alt == 0 || alt == 7)) {
        sound_slot_play_dup(0x120, 0x14);
    } else {
        sound_entry_play(((CharRec_8016F68C *)char_voice_table)[rec[8]].voice);
    }
    sound_slot_play(((SelState_8016F68C *)char_select)->human[side] == 0 ? 0x112 : 0x114, 0x1E);
    return 0;
}

void select_cursor_set_from_pick(s32 unused, s32 *sel, s32 side);
s32 player_status_bits(s32 n);
s32 select_costume_override_apply_maybe(s32 arg0, s32 arg1, s32 *arg2);
void select_slot_set(s32 arg0, s16 arg1, s16 arg2, s16 arg3);
#define select_slot_set_w ((void (*)(s32, s32, s32, s32))select_slot_set)
void select_slot_move_reset(s32 arg0);
void select_move_cursor(s32 unused, s32 *sel, s32 pad, s32 last_pad, s32 *changed, s32 side, s32 autopick);
s32 select_apply_costume_button(s32 *ctl, s32 *sel, s32 side, s32 pad);
s32 player_join_with_credit(s32 n);
void sound_slot_release(s32 arg0);
void sound_slot_play(s32 arg0, s32 arg1);
void select_wait_timer_set_maybe(void);
void select_fighter_setup_step(s32, s32, s32);
void text_glyph_draw(u8 *, s32, s32, s32, s32);
void draw_text_scaled(char *, s32, s32, s32, s32, s32);
void draw_side_select_texts(s32);
s32 char_record_lookup(s32 arg0, s32 arg1);
void h8_slot_byte9_set(s32 n, u8 v);

typedef struct {
    s32 chr[2][2];
    s32 alt[2][2];
    u8 pad[0x50];
    s32 cpu[2];
    s32 human[2];
} SelState_8016FA84;
#define SEL_8016FA84 ((SelState_8016FA84 *)char_select)

typedef struct {
    u8 id;
    u8 next[4];
    u8 pad;
    s16 chr;
    u8 pad2[4];
} SelCell_8016FA84;

typedef struct {
    u16 v;
} Flag_8016FA84;

extern SelCell_8016FA84 D_8019FAE4_8016FA84[] ALIAS("D_8019FAE4");

/* Per-frame state machine of one side of the character select (init, cursor and costume input, wait for the partner,
   done), then draw the side's name, voice and blink; returns done */
s32 select_side_update(s32 *ctl, s32 side)
{
    s32 alt;      /* costume of the chosen cell (mode 2) */
    s32 changed;  /* set by select_move_cursor when the cursor moved */
    s32 alt2;
    s32 done;
    s32 *st;
    s32 mode;
    s32 pad;
    s32 last;
    s32 chr;

    st = (s32 *)((u8 *)ctl + (side * 0x24 + 0x14));
    done = 0;
    if (st[6] > 0) {
        st[6]--;
    }
    switch (st[0]) {
    case 0:
        ctl[3] = 0x3C;
        ctl[2] = 0x960;
        st[6] = 0;
        *(s16 *)&D_80243C60 = 0x5A;
        if (((Flag_8016FA84 *)((side << 1) + (u8 *)&sel_chosen))->v != 0) {
            SEL_8016FA84->human[side] = 2;
            st[6] = 0x5A;
        } else if (((u16 *)&human_players_maybe)[side] == 0) {
            SEL_8016FA84->human[side] = 2;
            SEL_8016FA84->cpu[side] = 1;
        } else {
            SEL_8016FA84->cpu[side] = 0;
            SEL_8016FA84->human[side] = 0;
            SEL_8016FA84->chr[side][0] = -1;
            SEL_8016FA84->chr[side][1] = -1;
            SEL_8016FA84->alt[side][0] = -1;
            SEL_8016FA84->alt[side][1] = -1;
        }
        do {
            select_cursor_set_from_pick((s32)ctl, st, side);
        } while (0);
        mode = player_status_bits(side);
        switch (mode) {
        case 0:
        case 1:
            st[0] = 2;
            break;
        case 2:
            chr = D_8019FAE4_8016FA84[st[1]].chr;
            alt = 0;
            select_costume_override_apply_maybe(side, chr, &alt);
            select_slot_set_w(side, chr, alt, 0);
            st[0] = 1;
            *(s32 *)((side << 2) + (u8 *)&D_80243C68) = 0x14;
            break;
        case 3:
            select_costume_override_apply_maybe(side, SEL_8016FA84->chr[side][0], &SEL_8016FA84->alt[side][0]);
            select_slot_set_w(side, SEL_8016FA84->chr[side][0], SEL_8016FA84->alt[side][0], 1);
            select_slot_move_reset(side);
            select_costume_override_apply_maybe(side, SEL_8016FA84->chr[side][1], &SEL_8016FA84->alt[side][1]);
            select_slot_set_w(side + 2, SEL_8016FA84->chr[side][1], SEL_8016FA84->alt[side][1], 1);
            select_slot_move_reset(side + 2);
            st[0] = mode;
            break;
        }
        break;
    case 1:
        {
            pad = *(s32 *)((side << 2) + (u8 *)&D_80243538) & ~0x3000;
            pad |= ((s32 *)pad_pressed)[side] & 0x3000;
            if ((&D_80243C68)[side] >= 2) {
                (&D_80243C68)[side] -= 2;
                last = 0;
            } else {
                last = ((s32 *)pad_pressed)[side];
                if ((&D_80243C68)[side] == 1) {
                    last = 0;
                }
            }
        }

        for (;;) {
            select_move_cursor((s32)ctl, st, pad, *(s32 *)((side << 2) + (u8 *)pad_pressed), &changed, side, ctl[2]);
            if (SEL_8016FA84->human[side] == 1 && st[4] == SEL_8016FA84->chr[side][0]) {
                D_80243C8A[side] = 0;
            } else {
                D_80243C8A[side] = 1;
            }
            if (changed != 0) {
                alt2 = 0;
                select_costume_override_apply_maybe(side, st[4], &alt2);
                select_slot_set_w(side + SEL_8016FA84->human[side] * 2, st[4], alt2, 0);
            }
            if (select_apply_costume_button(ctl, st, side, last) == 0) {
                st[6] = 0x5A;
                {
                    u16 *hist = &D_80243C80 + side * 2;

                    hist[1] = hist[0];
                    hist[0] = st[1];
                }
                (&D_80243C68)[side] = 0x14;
                SEL_8016FA84->chr[side][SEL_8016FA84->human[side]] = st[7];
                SEL_8016FA84->alt[side][SEL_8016FA84->human[side]] = st[8];
                if (st[8] != 0) {
                    if (select_costume_override_apply_maybe(side, SEL_8016FA84->chr[side][SEL_8016FA84->human[side]], &SEL_8016FA84->alt[side][SEL_8016FA84->human[side]]) == 0) {
                        select_slot_set_w(side + (SEL_8016FA84->human[side] << 1), SEL_8016FA84->chr[side][SEL_8016FA84->human[side]], SEL_8016FA84->alt[side][SEL_8016FA84->human[side]], 1);
                    }
                }
                select_slot_move_reset(side + SEL_8016FA84->human[side] * 2);
#ifdef PORT_PS1
                if (port_one) {         /* one choice a side: the second place is a copy */
                    SEL_8016FA84->chr[side][1] = SEL_8016FA84->chr[side][0];
                    SEL_8016FA84->alt[side][1] = SEL_8016FA84->alt[side][0];
                    SEL_8016FA84->human[side] = 1;
                }
#endif
                if (++SEL_8016FA84->human[side] == 2) {
                    st[0] = 3;
                    break;
                }
            }
            if (ctl[2] != 0) {
                break;
            }
            pad = 0xFFFF;
        }
        break;
    case 2:
        if (D_802FE21A[0] != 0 && player_join_with_credit(side) != 0) {
            st[0] = 0;
            sound_slot_release(0);
            sound_slot_play(0x110, 0);
            select_wait_timer_set_maybe();
        } else {
            done = 1;
        }
        break;
    case 3:
        if (st[6] == 0) {
            done = 1;
        }
        break;
    }
    select_fighter_setup_step(side, 0, 0);
#ifdef PORT_PS1
    if (port_one)                       /* one fighter: neither the second one nor "1ST" and "2ND" */
        goto drawn;
#endif
    if (((u8 *)D_80243C8A)[side] != 0) {
        select_fighter_setup_step(side + 2, 0, 0);
#ifdef PORT_PS1
    } else if (st[6] == 0 && SEL_8016FA84->human[side] != 2 && D_802434BE == 0 && !port_vs) {
#else
    } else if (st[6] == 0 && SEL_8016FA84->human[side] != 2 && D_802434BE == 0) {
#endif
        if (side == 0) {
            text_glyph_draw(D_80243264, 0x32, 0x15E, 0, 0);
            draw_text_scaled(D_80243268, 0x54, 0x172, 0, 0, 0x14);
        } else {
            text_glyph_draw(D_80243264, 0x180, 0x15E, 0, 0);
            draw_text_scaled(D_80243268, 0x1A2, 0x172, 0, 0, 0x14);
        }
    }
    draw_side_select_texts(side);
#ifdef PORT_PS1
drawn:
#endif
    h8_slot_byte9_set(side, ((u8 *)char_record_lookup(st[4], st[5]))[7]);
    do {
        if (ctl[2] != 0) {
            u8 *t = &D_80029C2C[st[0] * 2];

            st[2] = t[0];
            st[3] = t[1];
        }
    } while (0);
    return done;
}
#undef SEL_8016FA84
#undef select_slot_set_w

void select_picks_save(s16 *arg0, u8 *arg1)
{
    s32 i;
    s32 other;
    s32 slot;
    s32 flag;
    s32 *sel;
    s32 *opp;
    u8 *picks;
    s32 *rec;
    s32 packed;
    u16 *dst_a;
    u16 *dst_b;

    i = 0;
    other = 1;
    picks = char_select;
    rec = (s32 *)arg1;
    sel = (s32 *)picks;
    do {
        slot = -1;
        flag = -1;
        if ((&human_players_maybe)[i] != 0) {
            if (sel[i * 2] == 0x1D && sel[i * 2 + 4] == 4) {
                if (sel[i * 2 + 1] == 0x13) {
                    slot = 0;
                }
            }
            if (sel[i * 2 + 1] == 0x1D && sel[i * 2 + 5] == 4) {
                if (sel[i * 2] == 0x13) {
                    slot = 1;
                }
            }
        }
        if (slot != -1) {
            if ((&human_players_maybe)[other] != 0) {
                opp = (s32 *)(other * 8 + (s32)picks);
                if (opp[0] == 0x1D) {
                    flag = opp[4];
                }
                if (opp[1] == 0x1D) {
                    flag = opp[5];
                }
            }
            if (flag != 0) {
                flag = 0;
            } else {
                flag = 1;
            }
            *(s32 *)((i * 8 + slot * 4) + (s32)picks + 0x10) = flag;
        }
        packed = rec[12] << 3;
        packed |= rec[13] & 7;
        if ((&human_players_maybe)[i] != 0) {
            arg0[i + 8] = packed;
        }
        if ((&human_players_maybe)[i] != 0) {
            dst_a = (u16 *)(i * 4 + (s32)&D_802434D0);
            dst_a[0] = sel[i * 2];
            dst_b = (u16 *)(i * 4 + (s32)D_80243558);
            dst_b[0] = sel[i * 2 + 4];
            dst_a[1] = sel[i * 2 + 1];
            dst_b[1] = sel[i * 2 + 5];
            (&sel_chosen)[i] = 1;
            (&D_802434CC)[i] = 0;
        }
        i++;
        rec += 9;
        other = 0;
    } while (i < 2);
}

void SetPolyFT4_maybe(void *);
s32 AddPrim(s32, s32);
extern u16 D_803A614A_a[] ALIAS("D_803A614A");

extern u16 D_803A615E_a[] ALIAS("D_803A615E");

void select_char_strip_draw(s32 player, s32 side, s32 chara, s32 costume)
{
    typedef struct {
        u8 u;
        u8 pad1;
        u8 v;
        u8 pad3;
        u16 w;
        u16 pad6;
        u16 pad8[2];
        u16 tpage;
        u16 pad0e[2];
        u16 clut;
    } SprDesc_80170360;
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
        u16 pad;
        s16 x3, y3;
        u8 u3, v3;
        u16 pad2;
    } PolyFT4_80170360;
    s16 x;
    s16 y;
    s32 row;
    s32 v;
    PolyFT4_80170360 *p;
    SprDesc_80170360 *d;

    if (side == 0) {
        if (player == 0) {
            x = 0x6F;
            y = *(u16 *)D_802438BA + 0x104;
        } else {
            x = 0x12D;
            y = *(u16 *)D_802438BA + 0x104;
        }
    } else {
        if (player == 0) {
            x = 0x21;
            y = *(u16 *)D_802438BA + 0xE9;
        } else {
            x = 0x17C;
            y = *(u16 *)D_802438BA + 0xE9;
        }
    }
#ifdef PORT_PS1
    if (port_vs) {                      /* over the pictures of the team */
        x = player == 0 ? 98 - side * 44 : 312 + side * 44;
        y = VERSUS_NAMES - side * 18;
    }
    if (PORT_IS_GUEST(chara)) {
        row = PORT_GUEST_SPRITES + 2 + chara - PORT_CHAR_DRB;
        v = D_803A5388[row].v;
    } else
#endif
    if (chara == 8 && costume == 4) {
        v = D_803A615E_a[0];
        row = 0xB1;
    } else if (chara == 0xB && (costume == 1 || costume == 3)) {
        row = 0xB0;
        v = D_803A5388[0xB0].v + 0xD2;
    } else if (chara == 0x1D && costume == 4) {
        row = 0xB0;
        v = D_803A5388[0xB0].v + 0xEE;
    } else if (chara == 0x11 && costume == 1) {
        row = 0xB0;
        v = D_803A5388[0xB0].v + 0xE0;
    } else if (chara == 0xF && (costume == 0 || costume == 7)) {
        row = 0xB1;
        v = D_803A5388[0xB1].v + 0xE;
    } else if (chara == 0x21) {
        row = 0xB1;
        v = D_803A5388[0xB1].v + 0x1C;
    } else if (chara < 0x12) {
        row = 0xAF;
        {
            u16 *base = &D_803A5388[0xAF].v;
            s32 off = chara * 14;
            s32 v0 = base[0];
            v = off + v0;
        }
    } else {
        row = 0xB0;
        {
            u16 *base = D_803A614A_a;
            s32 off = (chara - 0x12) * 14;
            s32 v0 = *base;
            v = v0 + off;
        }
    }
    if (((u8 *)D_80243C8A)[player] != 0 || side != 1) {
        p = (PolyFT4_80170360 *)D_80243550;
        D_80243550 = (s32)p + 0x28;
        SetPolyFT4_maybe(p);
        p->r0 = 0x83;
        p->g0 = 0x83;
        p->b0 = 0x83;
#ifdef PORT_PS1
        if (port_vs && ((s32 *)char_select)[0x78 / 4 + player] <= side) {
            p->g0 = 0x60;               /* gold until it is chosen */
            p->b0 = 0x18;
        }
#endif
        {
            u8 *tb = D_803A5388;
            d = (SprDesc_80170360 *)(row * 0x14 + (s32)tb);
        }
        p->tpage = d->tpage;
        p->clut = d->clut;
        p->u0 = d->u;
        p->v0 = v;
        p->u1 = d->u + d->w;
        p->v1 = v;
        p->u2 = d->u;
        p->v2 = v + 14;
        p->u3 = d->u + d->w;
        p->v3 = v + 14;
        p->x0 = x;
        p->y0 = y >> D_802434F2;
        p->x1 = x + d->w;
        p->y1 = y >> D_802434F2;
        p->x2 = x;
        p->y2 = (y + 14) >> D_802434F2;
        p->x3 = x + d->w;
        p->y3 = (y + 14) >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
    }
}

void snd_play_cue_pos_gated(s32, s32, s32, s32);
void select_char_strip_draw(s32, s32, s32, s32);
void text_glyph_draw(u8 *, s32, s32, s32, s32);
void draw_text_scaled(char *, s32, s32, s32, s32, s32);

extern u8 D_8024326C_arr[] ALIAS("D_8024326C");

void select_side_strips_draw(u8 *arg0)
{
    s32 i;
    s32 *cur;
    s32 *pick;
    u8 *base;
    s32 x;
    s32 n;

    i = 0;
    base = char_select;
    cur = (s32 *)(arg0 + 0x28);
    pick = (s32 *)base;
    x = 0x84;
loop:
    switch (cur[-2]) {
    case 0:
        break;
    case 2:
        if (D_80243574 == 0) {
            snd_play_cue_pos_gated(i, x, 0x190, 3);
        }
        break;
    case 1:
        n = *(s32 *)(base + i * 4 + 0x78);
#ifdef PORT_PS1
        if (port_one) {                 /* one name, without "1ST" */
            select_char_strip_draw(i, 0, n > 0 ? pick[0] : cur[-1], n > 0 ? pick[4] : cur[0]);
            break;
        }
#endif
        if (n >= 2) {
            select_char_strip_draw(i, 1, pick[1], pick[5]);
            select_char_strip_draw(i, 0, pick[0], pick[4]);
        } else if (n > 0) {
            if (cur[-1] != pick[0]) {
                select_char_strip_draw(i, 1, cur[-1], cur[0]);
            }
            select_char_strip_draw(i, 0, pick[0], pick[4]);
        } else {
            select_char_strip_draw(i, 0, cur[-1], cur[0]);
#ifdef PORT_PS1
            if (D_802434BE == 0 && !port_vs) {
#else
            if (D_802434BE == 0) {
#endif
                if (i == 0) {
                    text_glyph_draw(D_8024326C_arr, 0x32, 0x15E, 0, 0);
                    draw_text_scaled(D_80243270, 0x4F, 0x172, 0, 0, 0x14);
                } else {
                    text_glyph_draw(D_8024326C_arr, 0x180, 0x15E, 0, 0);
                    draw_text_scaled(D_80243270, 0x19D, 0x172, 0, 0, 0x14);
                }
            }
        }
        break;
    }
    pick += 2;
    x += 0xF4;
    i++;
    cur += 9;
    if (i < 2)
        goto loop;
}

s32 AddPrim(s32, s32);

void select_portrait_grid_draw(u8 *cursor)
{
    typedef struct {
        u8 u;
        u8 pad1;
        u8 v;
        u8 pad3[5];
        u16 w;
        u16 h;
        u16 tpage;
        u16 pad0e[2];
        u16 clut;
    } SprDesc80170804;
    typedef struct {
        u32 tag;
        u32 tpage;
        u8 r, g, b, code;
        s16 x, y;
        u8 u, v;
        u16 clut;
        s16 w, h;
    } SprtTpage80170804;
    typedef struct {
        u8 pad0[5];
        u8 shown;
        s16 id;
        u16 x;
        s16 y;
    } Slot80170804;
    SprDesc80170804 *desc;
    Slot80170804 *slot;
    s32 i;
    s32 shade;
    s32 who;
    s32 id;
    s32 k;
    s32 *pk;
    s32 idx;
    s32 idx2;
    SprDesc80170804 *d2;
    SprDesc80170804 *d;
    s32 normal;
    u32 tag;
    u8 code;

    shade = 0x80;
    i = 0;
    normal = shade;
    tag = 0x05000000;
    code = 0x64;
    desc = (SprDesc80170804 *)D_803A5388;
    {
        u8 *b = D_8019FAE4;

        slot = (Slot80170804 *)b;
    }
    do {
        if (slot->shown != 0) {
            id = slot->id;
            if (i == FIELD(cursor, s32, 0x18) && FIELD(cursor, s32, 0x1C) == 1) {
                who = 0;
                if (id == *(s32 *)char_select) {
                    shade = 0x30;
                } else {
                    shade = 0xA0;
                }
            }
            if (i == FIELD(cursor, s32, 0x3C) && FIELD(cursor, s32, 0x40) == 1) {
                who = 1;
                {
                    s32 *pw = (s32 *)char_select;

                    if (id == pw[2] && shade != 0xA0) {
                        shade = 0x30;
                    } else {
                        shade = 0xA0;
                    }
                }
            }
            if (shade != normal) {
                if (id == 0x23) {
                    SprtTpage80170804 *p;
                    u32 tp;

                    tp = 0xE1000000;
                    p = (SprtTpage80170804 *)D_80243550;
                    D_80243550 = (s32)p + 0x18;
                    p->tag = tag;
                    p->code = code;
                    pk = &D_80243C70[who];
                    k = *pk;
                    k += 0x8B;
                    tp |= 0x200;
                    p->tpage = desc[k].tpage | tp;
                    p->r = 0xA0;
                    p->g = 0xA0;
                    p->b = 0xA0;
                    k = *pk;
                    k += 0x8B;
                    p->clut = desc[k].clut;
                    k = *pk;
                    k += 0x8B;
                    p->u = desc[k].u;
                    k = *pk;
                    k += 0x8B;
                    p->v = desc[k].v;
                    k = *pk;
                    k += 0x8B;
                    p->w = desc[k].w;
                    k = *pk;
                    k += 0x8B;
                    p->h = desc[k].h;
                    p->x = slot->x;
                    p->y = slot->y >> D_802434F2;
                    AddPrim(ui_ot, (s32)p);
                } else {
                    SprtTpage80170804 *p;
                    u32 tp;

                    tp = 0xE1000000;
                    p = (SprtTpage80170804 *)D_80243550;
                    D_80243550 = (s32)p + 0x18;
                    p->tag = tag;
                    p->code = code;
                    idx = id + 0x8B;
#ifdef PORT_PS1
                    if (PORT_IS_GUEST(id))
                        idx += PORT_GUEST_SPRITES - 0x8B - PORT_CHAR_DRB;
#endif
                    d = (SprDesc80170804 *)(idx * 20 + (u32)desc);
                    tp |= 0x200;
                    p->tpage = d->tpage | tp;
                    p->r = shade;
                    p->g = shade;
                    p->b = shade;
                    p->clut = d->clut;
                    p->u = d->u;
                    p->v = d->v;
                    p->w = d->w;
                    p->h = d->h;
                    p->x = slot->x;
                    p->y = slot->y >> D_802434F2;
                    AddPrim(ui_ot, (s32)p);
                }
                shade = 0x80;
            }
            id = slot->id;
#ifdef PORT_PS1
            /* the frame of the grid, drawn again each time, covers the ends of the last row */
            if (i >= 34 || i == D_80243C80 || i == D_80243C84 || i == D_80243C82 || i == D_80243C86 || D_80243C88[0] < 2) {
#else
            if (i == D_80243C80 || i == D_80243C84 || i == D_80243C82 || i == D_80243C86 || D_80243C88[0] < 2) {
#endif
                if (id == 0x22) {
                    SprtTpage80170804 *p;
                    u32 tp;

                    tp = 0xE1000000;
                    p = (SprtTpage80170804 *)D_80243550;
                    D_80243550 = (s32)p + 0x18;
                    p->tag = tag;
                    p->code = code;
                    tp |= 0x200;
                    p->tpage = desc[0xAD].tpage | tp;
                    p->r = normal;
                    p->g = normal;
                    p->b = normal;
                    p->clut = desc[0xAD].clut;
                    p->u = desc[0xAD].u;
                    p->v = desc[0xAD].v;
                    p->w = desc[0xAD].w;
                    p->h = desc[0xAD].h;
                    p->x = slot->x;
                    p->y = slot->y >> D_802434F2;
                    AddPrim(ui_ot, (s32)p);
                } else if (id == 0x23) {
                    SprtTpage80170804 *p;
                    u32 tp;

                    tp = 0xE1000000;
                    p = (SprtTpage80170804 *)D_80243550;
                    D_80243550 = (s32)p + 0x18;
                    p->tag = tag;
                    p->code = code;
                    tp |= 0x200;
                    p->tpage = desc[0xAE].tpage | tp;
                    p->r = normal;
                    p->g = normal;
                    p->b = normal;
                    p->clut = desc[0xAE].clut;
                    p->u = desc[0xAE].u;
                    p->v = desc[0xAE].v;
                    p->w = desc[0xAE].w;
                    p->h = desc[0xAE].h;
                    p->x = slot->x;
                    p->y = slot->y >> D_802434F2;
                    AddPrim(ui_ot, (s32)p);
                } else {
                    SprtTpage80170804 *p;
                    u32 tp;

                    tp = 0xE1000000;
                    p = (SprtTpage80170804 *)D_80243550;
                    D_80243550 = (s32)p + 0x18;
                    p->tag = tag;
                    p->code = code;
                    idx2 = id + 0x8B;
#ifdef PORT_PS1
                    if (PORT_IS_GUEST(id))
                        idx2 += PORT_GUEST_SPRITES - 0x8B - PORT_CHAR_DRB;
#endif
                    d2 = (SprDesc80170804 *)(idx2 * 20 + (u32)desc);
                    tp |= 0x200;
                    p->tpage = d2->tpage | tp;
                    p->r = 0x70;
                    p->g = 0x70;
                    p->b = 0x70;
                    p->clut = d2->clut;
                    p->u = d2->u;
                    p->v = d2->v;
                    p->w = d2->w;
                    p->h = d2->h;
                    p->x = slot->x;
                    p->y = slot->y >> D_802434F2;
                    AddPrim(ui_ot, (s32)p);
                }
            }
        }
        i++;
        slot++;
#ifdef PORT_PS1
    } while (i < GUEST_CELLS + 2);
#else
    } while (i < 0x24);
#endif
    D_80243C88[0]++;
}

void SetPolyFT4_maybe(void *);
s32 AddPrim(s32, s32);

extern u8 D_8019FAE4_arr[] ALIAS("D_8019FAE4");

/* For each of the two cursors shown, draws a grey frame (sprite k + 2) and the sprite k with a pulsing brightness
   (0x60..0xF0, D_80243274/D_8024327C) */
void menu_draw_pulsing_cursors(u8 *sel)
{
    typedef struct {
        u8 u;
        u8 pad1;
        u8 v;
        u8 pad3;
        s16 w;
        s16 h;
        u16 pad8[2];
        u16 tpage;
        u16 pad0e[2];
        u16 clut;
    } SprDesc80170D3C;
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
        u16 pad;
        s16 x3, y3;
        u8 u3, v3;
        u16 pad2;
    } PolyFT4_80170D3C;
    typedef struct {
        u8 pad0[5];
        u8 shown;
        s16 id;
        u16 x;
        s16 y;
    } Slot80170D3C;
    PolyFT4_80170D3C *p;
    PolyFT4_80170D3C *p2;
    SprDesc80170D3C *d;
    SprDesc80170D3C *d2;
    Slot80170D3C *slots;
    SprDesc80170D3C *desc;
    s32 *cur;
    s32 i;
    s32 off;
    u16 k;
    u32 kk;
    s16 w;

    i = 0;
    slots = (Slot80170D3C *)D_8019FAE4_arr;
    desc = (SprDesc80170D3C *)D_803A5388;
    cur = (s32 *)(sel + 0x18);
    off = 0;
    do {
        if (slots[cur[0]].shown != 0) {
            switch (cur[1]) {
            case 1:
                *(s32 *)(D_80243274 + off) += *(s32 *)(D_8024327C + off);
                if (*(s32 *)(D_80243274 + off) > 0xF0) {
                    *(s32 *)(D_8024327C + off) = -6;
                }
                if (*(s32 *)(D_80243274 + off) < 0x60) {
                    *(s32 *)(D_8024327C + off) = 6;
                }
                break;
            case 0:
            case 2:
                goto next;
            }
            k = i + 0xB2;
            if (i == 0 && FIELD(sel, s32, 0x18) == FIELD(sel, s32, 0x3C) && FIELD(sel, s32, 0x40) == 1) {
                w = desc[k].w / 3;
            } else {
                w = desc[k].w;
            }
            p = (PolyFT4_80170D3C *)D_80243550;
            D_80243550 = (s32)p + 0x28;
            SetPolyFT4_maybe(p);
            p->r0 = 0x83;
            p->g0 = 0x83;
            p->b0 = 0x83;
            kk = k;
            { s32 j = kk + 2; d = (SprDesc80170D3C *)(j * 20 + (u32)desc); }
            p->tpage = d->tpage;
            p->clut = d->clut;
            p->u0 = d->u;
            p->v0 = d->v;
            p->u1 = d->u + d->w;
            p->v1 = d->v;
            p->u2 = d->u;
            p->v2 = d->v + d->h;
            p->u3 = d->u + d->w;
            p->v3 = d->v + d->h;
            p->x0 = slots[cur[0]].x;
            p->y0 = (slots[cur[0]].y + 0x2A) >> D_802434F2;
            p->x1 = slots[cur[0]].x + d->w;
            p->y1 = (slots[cur[0]].y + 0x2A) >> D_802434F2;
            p->x2 = slots[cur[0]].x;
            p->y2 = (slots[cur[0]].y + 0x2A + d->h) >> D_802434F2;
            p->x3 = slots[cur[0]].x + d->w;
            p->y3 = (slots[cur[0]].y + 0x2A + d->h) >> D_802434F2;
            AddPrim(ui_ot, (s32)p);
            p2 = (PolyFT4_80170D3C *)D_80243550;
            D_80243550 = (s32)p2 + 0x28;
            SetPolyFT4_maybe(p2);
            p2->r0 = *(s32 *)(D_80243274 + off);
            p2->g0 = *(s32 *)(D_80243274 + off);
            p2->b0 = *(s32 *)(D_80243274 + off);
            d2 = (SprDesc80170D3C *)(kk * 20 + (u32)desc);
            p2->tpage = d2->tpage;
            p2->clut = d2->clut;
            p2->u0 = d2->u;
            p2->v0 = d2->v;
            p2->u1 = d2->u + w;
            p2->v1 = d2->v;
            p2->u2 = d2->u;
            p2->v2 = d2->v + d2->h;
            p2->u3 = d2->u + w;
            p2->v3 = d2->v + d2->h;
            p2->x0 = slots[cur[0]].x;
            p2->y0 = slots[cur[0]].y >> D_802434F2;
            p2->x1 = slots[cur[0]].x + w;
            p2->y1 = slots[cur[0]].y >> D_802434F2;
            p2->x2 = slots[cur[0]].x;
            p2->y2 = (slots[cur[0]].y + d2->h) >> D_802434F2;
            p2->x3 = slots[cur[0]].x + w;
            p2->y3 = (slots[cur[0]].y + d2->h) >> D_802434F2;
            AddPrim(ui_ot, (s32)p2);
        }
    next:
        off += 4;
        i++;
        cur += 9;
    } while (i < 2);
}

typedef struct {
    s16 x, y, w, h;
} DrawRect_8017137C;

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
} PolyFT4_8017137C;

typedef struct {
    s16 u, v, w, h;
    u8 pad[4];
    u16 tpage[3];
    u16 clut;
} TexRec_8017137C;

typedef struct {
    u8 pad[5];
    u8 flag;
    s16 id;
    u8 pad2[4];
} Slot_8017137C;

typedef struct {
    s32 a;
    u8 pad[0x18];
    s32 row;
    s32 col;
} Side_8017137C;

typedef struct {
    s32 f0;
    s32 frame;
    s32 timer;
    s32 step;
    s32 fade;
    Side_8017137C side[2];
} Menu_8017137C;

extern Slot_8017137C X_slots_8017137C[] ALIAS("D_8019FAE4");
extern DrawRect_8017137C D_rect_8017137C ALIAS("D_802438B8");

void draw_flat_quad_tpage(s16 x, s16 y, s16 w, s16 h, s32 a4, s32 a5);
u8 flag_byte_get(s32 a, s32 b);
s32 draw_lock_set(s32);
void tim_load_archive_all(s32 a, s32 b);
void ui_images_load(void);
void text_glyph_table_init(void);
s32 tim_load_from_archive(s32 archive, u16 mode, s32 idx, s16 x, s16 y, s16 cx, s16 cy, u16 w, u8 flag);
s32 select_screen_init(void);
s32 select_side_update(s32 *ctl, s32 side);
void eep_pending_update(void);
void draw_sprite(s16 x, s16 y, u16 id);
void draw_sprite_mirrored_2(s16 x, s16 y, u16 id);
void select_screen_view_update(void);
void select_picks_save(s16 *arg0, u8 *arg1);
void draw_frame_counter_step(void);
void sound_slot_play(s32 arg0, s32 arg1);
void draw_two_digit_number(s16 x, s16 y, s32 value);
void select_side_strips_draw(u8 *arg0);
void menu_draw_pulsing_cursors(u8 *arg0);
void select_portrait_grid_draw(u8 *arg0);
void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(s32, s32);
s32 AddPrim(s32, s32);
void *prim_drawarea_link(u32 *ot, u32 *prim, DrawRect_8017137C *r);
void h8_slots_send_select(void);

#ifdef PORT_PS1
/* Select: the last pick of the player is taken back, and the cursor returns to it. Start then Select, held together
   or within 40 frames: the game is left (returns 1). */
static s32 select_picks_back(Menu_8017137C *menu)
{
    typedef struct {
        s32 chr[2][2], alt[2][2];
        u8 pad[0x58];
        s32 human[2];
    } Picks;
    Picks *p = (Picks *)char_select;
    s32 pressed = port_select_pressed(), side, n;

    for (side = 0; side < 2; side++) {
        s32 *st = &menu->side[side].a;

        if (*(s32 *)(pad_held_maybe + side * 2) & 0x8000)
            port_since_start[side] = 40;
        else if (port_since_start[side])
            port_since_start[side]--;
        if (!(pressed >> side & 1))
            continue;
        if (port_since_start[side]) {
            port_since_start[side] = 0;
            return 1;
        }
        if (port_vs && versus_back(side))
            continue;
        n = p->human[side] - 1;
        if (port_one && n > 0)
            n = 0;                      /* both places at once */
        if (n < 0 || (&sel_chosen)[side] != 0 || (st[0] != 1 && st[0] != 3))
            continue;                   /* a team kept from the previous match stays */
        st[4] = select_find_cell(st, p->chr[side][n]);
        st[5] = 0;
        st[6] = 0;
        st[0] = 1;
        p->human[side] = n;
        p->chr[side][n] = p->alt[side][n] = -1;
        select_slot_set(side + n * 2, st[4], 0, 0);
        D_80243C60[0] = 0x5A;           /* the wait before the match starts again */
        /* the buttons are read again (the value is 1 once both teams are made: never) */
        (&D_80243C68)[side] = 0x14;
        D_80243574 = 0;
        sound_slot_play(0x113, 0x15);
    }
    return 0;
}
#endif

/* State machine of the character select screen (init of the 36 slots and the VRAM portrait loads, fade-in, per-frame
   countdown, cursor and frame primitives, exit to the chosen mode) */
s32 char_select_screen_run(void)
{
    Menu_8017137C *menu = (Menu_8017137C *)D_803A62D0;
    s16 *py = (s16 *)D_802438BA;
    u8 *sel = D_802FE218;
    s32 i;
    s32 j;
    s16 x;
    s32 id;
    s32 v;
    s32 n;
    s32 tex;
    u8 *pl;
    PolyFT4_8017137C *p1;
    PolyFT4_8017137C *p2;
    PolyFT4_8017137C *p3;
    PolyFT4_8017137C *p4;
    PolyFT4_8017137C *p5;
    TexRec_8017137C *t1;
    TexRec_8017137C *t3;
    TexRec_8017137C *t5;
    TexRec_8017137C *tw;
    s32 top;
    s32 bot;
    TexRec_8017137C *tab;
    u32 *next;
    u8 unused[8];
    DrawRect_8017137C r;

    switch (D_80243580[0]) {
    case 0:
        D_80243C5C = 0;
        D_80243C70[0] = 0;
        D_80243580[0] = 1;
        return 0;
    case 1:
        if (D_80243C5C < 10) {
            draw_flat_quad_tpage(D_rect_8017137C.x, *py, D_rect_8017137C.w, D_rect_8017137C.h, 0x3F, 1);
            D_80243C5C++;
        } else {
            D_80243C5C = 0;
            D_80243580[0] = 2;
        }
        return 0;
    case 2:
        /* init: 36 selectable slots, VRAM loads of the portraits (two layouts by D_802434F2), cursors */
#ifdef PORT_PS1
        if (port_vs)
            versus_open();
#endif
        D_80243C68 = 1;
        D_80243C6C = 1;
        D_80243574 = 1;
        D_80243C08[0] = 0;
        {
            CharSelect *pl = (CharSelect *)char_select;
            pl->rounds[0] = 0;
            pl->rounds[1] = 0;
        }
        menu->f0 = sel[0];
        {
        Slot_8017137C *s = X_slots_8017137C;
        s32 k;
#ifdef PORT_PS1
        s32 down = 18 - ((s16 *)s)[5] + (port_vs ? VERSUS_DOWN : 0);

        for (k = 0; k < 0x24; k++)
            ((s16 *)(s + k))[5] += down;
#endif
        for (k = 0; k < 0x24; k++) {
            id = D_80029C08[k];
            s->flag = 1;
            if (((s32 (*)(s32, s32))flag_byte_get)((s32)D_802FE178, id) != 0 || id == 0x23) {
                s->id = id;
            } else {
                s->id = 0x22;
            }
            s++;
        }
        }
        {
#ifdef PORT_PS1
        /* The last row, to the width of the others: the two hidden cells of the arcade (Mokujin, Unknown) are shown at
         * its ends, and the guests beyond. */
        s32 k;

        for (k = port_guests_present() ? 0 : 2; k < 4; k++) {
            static const u8 ends[4][5] = {  /* cell; next one up, left and right; half of its place */
                {GUEST_CELLS, 18, GUEST_CELLS + 1, 34, 23}, {GUEST_CELLS + 1, 27, 35, GUEST_CELLS, 212},
                {34, 19, 35, 28, 44}, {35, 26, 33, 34, 191},
            };
            const u8 *e = ends[k];
            SelCell_8016FA84 *grid = D_8019FAE4_8016FA84, *c = &grid[e[0]];

            c->id = e[0];
            c->next[0] = e[1];
            c->next[1] = 36;
            c->next[2] = e[2];
            c->next[3] = e[3];
            c->pad = 1;
            c->chr = k < 2 ? PORT_CHAR_DRB + k : k == 2 ? 0xF : 0x21;
            ((s16 *)c)[4] = e[4] * 2;
            ((s16 *)c)[5] = 180 + (port_vs ? VERSUS_DOWN : 0);
            grid[e[1]].next[1] = e[0];
        }
        if (port_guests_present()) {
            D_8019FAE4_8016FA84[34].next[2] = GUEST_CELLS;
            D_8019FAE4_8016FA84[35].next[3] = GUEST_CELLS + 1;
        }
#else
        Slot_8017137C *slot = (Slot_8017137C *)D_8019FAE4;
        slot[34].flag = 0;
        slot[35].flag = 0;
        slot[35].id = 0x22;
#endif
        }
        menu->frame = 0;
        menu->fade = 0x12;
        draw_lock_set(1);
        tim_load_archive_all(2, 1);
        ui_images_load();
        text_glyph_table_init();
#ifdef PORT_PS1
        if (!port_vs)                       /* the moving background: VS BATTLE has the logo in its place */
#endif
        for (i = 0, j = 0; i < 0x10; i++) {
            x = i << 6;
            tim_load_from_archive(0x22, j + 2, j + 7, x, 0x200, 0, 0, 2, 0);
            tim_load_from_archive(0x22, j + 0x2F, j + 0x34, x, 0x200, 0, 0x64, 2, 0);
            tim_load_from_archive(0x22, j + 0x5C, j + 0x61, x, 0x200, 0x20, 0x64, 2, 0);
            tim_load_from_archive(0x22, j + 3, j + 8, x, 0x200, 0, 0x80, 2, 0);
            tim_load_from_archive(0x22, j + 0x30, j + 0x35, x, 0x200, 0, 0xE4, 2, 0);
            tim_load_from_archive(0x22, j + 0x5D, j + 0x62, x, 0x200, 0x20, 0xE4, 2, 0);
            j += 2;
        }
#ifdef PORT_PS1
        if (!port_vs)
#endif
        for (i = 0, j = 0x20; i < 6; i++) {
            x = i << 6;
            tim_load_from_archive(0x22, j + 2, j + 7, x, 0x300, 0, 0, 2, 0);
            tim_load_from_archive(0x22, j + 0x2F, j + 0x34, x, 0x300, 0, 0x64, 2, 0);
            tim_load_from_archive(0x22, j + 0x5C, j + 0x61, x, 0x300, 0x20, 0x64, 2, 0);
            tim_load_from_archive(0x22, j + 3, j + 8, x, 0x300, 0, 0x80, 2, 0);
            tim_load_from_archive(0x22, j + 0x30, j + 0x35, x, 0x300, 0, 0xE4, 2, 0);
            tim_load_from_archive(0x22, j + 0x5D, j + 0x62, x, 0x300, 0x20, 0xE4, 2, 0);
            j += 2;
        }
        tim_load_from_archive(0x22, 0x8A, 0x8F, 0x180, 0x300, 0, 0, 4, 0);
        tim_load_from_archive(0x22, 0x89, 0x8E, 0x1C0, 0x300, 0, 0, 3, 0);
        tim_load_from_archive(0x24, 0xB1, 0x2C, 0x180, 0x300, 0, 0x80, 9, 0);
        tim_load_from_archive(0x22, 0xB4, 0, 0x180, 0x300, 0, 0xC0, 7, 0);
        tim_load_from_archive(0x22, 0xB5, 1, 0x180, 0x300, 0x10, 0xC0, 8, 0);
        tim_load_from_archive(0x22, 0xB2, 0xD6, 0x180, 0x300, 0x20, 0xC0, 5, 0);
        tim_load_from_archive(0x22, 0xB3, 0xD7, 0x180, 0x300, 0x30, 0xC0, 6, 0);
        tim_load_from_archive(0x22, 0, 5, 0x380, 0x300, 0, 0, 0, 1);
        tim_load_from_archive(0x22, 1, 6, 0x3C0, 0x300, 0, 0, 1, 1);
        tim_load_from_archive(0x22, 0xAF, 2, 0x300, 0x300, 0, 0, 9, 0);
        tim_load_from_archive(0x22, 0xB0, 3, 0x300, 0x300, 0x20, 0, 9, 0);
#ifdef PORT_PS1
        select_faces_load();                /* port/versus.c */
#else
        if (D_802434F2 == 0) {
            tim_load_from_archive(0x22, 0x8B, 0xCF, 0x200, 0x300, 0, 0, 0xA, 1);
            tim_load_from_archive(0x22, 0x8C, 0xC6, 0x200, 0x300, 0, 0x40, 0xB, 1);
            tim_load_from_archive(0x22, 0x8D, 0xC8, 0x200, 0x300, 0, 0x80, 0xC, 1);
            tim_load_from_archive(0x22, 0x8E, 0xA0, 0x340, 0x300, 0, 0, 0xD, 1);
            tim_load_from_archive(0x22, 0x8F, 0xD5, 0x200, 0x300, 0x20, 0, 0xE, 1);
            tim_load_from_archive(0x22, 0x90, 0xCC, 0x200, 0x300, 0x20, 0x40, 0xF, 1);
            tim_load_from_archive(0x22, 0x91, 0x99, 0x200, 0x300, 0x20, 0x80, 0x10, 1);
            tim_load_from_archive(0x24, 0x92, 0x52, 0x340, 0x300, 0x20, 0, 0x11, 1);
            tim_load_from_archive(0x22, 0x93, 0x96, 0x240, 0x300, 0, 0, 0x12, 1);
            tim_load_from_archive(0x22, 0x94, 0x9C, 0x240, 0x300, 0, 0x40, 0x13, 1);
            tim_load_from_archive(0x22, 0x95, 0x9D, 0x240, 0x300, 0, 0x80, 0x14, 1);
            tim_load_from_archive(0x22, 0x96, 0xA1, 0x340, 0x300, 0, 0x40, 0x15, 1);
            tim_load_from_archive(0x22, 0x97, 0x94, 0x240, 0x300, 0x20, 0, 0x16, 1);
            tim_load_from_archive(0x22, 0x98, 0x98, 0x240, 0x300, 0x20, 0x40, 0x17, 1);
            tim_load_from_archive(0x22, 0x99, 0xCE, 0x240, 0x300, 0x20, 0x80, 0x18, 1);
            tim_load_from_archive(0x22, 0xAB, 0x92, 0x340, 0x300, 0x20, 0x40, 0x2A, 1);
            tim_load_from_archive(0x22, 0x9B, 0x9B, 0x280, 0x300, 0, 0, 0x1A, 1);
            tim_load_from_archive(0x22, 0x9C, 0xD2, 0x280, 0x300, 0, 0x40, 0x1B, 1);
            tim_load_from_archive(0x22, 0x9D, 0x91, 0x280, 0x300, 0, 0x80, 0x1C, 1);
            tim_load_from_archive(0x22, 0x9E, 0x9F, 0x340, 0x300, 0, 0x80, 0x1D, 1);
            tim_load_from_archive(0x22, 0x9F, 0xCD, 0x280, 0x300, 0x20, 0, 0x1E, 1);
            tim_load_from_archive(0x22, 0xA0, 0x9A, 0x280, 0x300, 0x20, 0x40, 0x1F, 1);
            tim_load_from_archive(0x22, 0xA1, 0xD0, 0x280, 0x300, 0x20, 0x80, 0x20, 1);
            tim_load_from_archive(0x22, 0xA2, 0xCA, 0x340, 0x300, 0x20, 0x80, 0x21, 1);
            tim_load_from_archive(0x22, 0xA3, 0xD4, 0x2C0, 0x300, 0, 0, 0x22, 1);
            tim_load_from_archive(0x22, 0xA4, 0xC7, 0x2C0, 0x300, 0, 0x40, 0x23, 1);
            tim_load_from_archive(0x22, 0xA5, 0x90, 0x2C0, 0x300, 0, 0x80, 0x24, 1);
            tim_load_from_archive(0x22, 0xA6, 0x97, 0x340, 0x300, 0, 0xC0, 0x25, 1);
            tim_load_from_archive(0x22, 0xA7, 0xA2, 0x2C0, 0x300, 0x20, 0, 0x26, 1);
            tim_load_from_archive(0x22, 0xA8, 0x95, 0x2C0, 0x300, 0x20, 0x40, 0x27, 1);
            tim_load_from_archive(0x22, 0xA9, 0x9E, 0x2C0, 0x300, 0x20, 0x80, 0x28, 1);
            tim_load_from_archive(0x22, 0xAA, 0x93, 0x340, 0x300, 0x20, 0xC0, 0x29, 1);
            tim_load_from_archive(0x24, 0xAD, 0x53, 0x180, 0x300, 0x20, 0x80, 0x2B, 1);
            tim_load_from_archive(0x22, 0x9A, 0xCB, 0x380, 0x300, 0, 0xC0, 0x19, 1);
            tim_load_from_archive(0x22, 0xAE, 0xD1, 0x380, 0x300, 0x20, 0xC0, 0x2C, 1);
            tim_load_from_archive(0x24, 0xAC, 0x54, 0x3C0, 0x300, 0, 0xC0, 0x2D, 1);
        } else {
            tim_load_from_archive(0x22, 0x8B, 0xBF, 0x200, 0x300, 0, 0, 0xA, 1);
            tim_load_from_archive(0x22, 0x8C, 0xB6, 0x200, 0x300, 0, 0x40, 0xB, 1);
            tim_load_from_archive(0x22, 0x8D, 0xB8, 0x200, 0x300, 0, 0x80, 0xC, 1);
            tim_load_from_archive(0x22, 0x8E, 0xB3, 0x340, 0x300, 0, 0, 0xD, 1);
            tim_load_from_archive(0x22, 0x8F, 0xC5, 0x200, 0x300, 0x20, 0, 0xE, 1);
            tim_load_from_archive(0x22, 0x90, 0xBC, 0x200, 0x300, 0x20, 0x40, 0xF, 1);
            tim_load_from_archive(0x22, 0x91, 0xAC, 0x200, 0x300, 0x20, 0x80, 0x10, 1);
            tim_load_from_archive(0x24, 0x92, 0x50, 0x340, 0x300, 0x20, 0, 0x11, 1);
            tim_load_from_archive(0x22, 0x93, 0xA9, 0x240, 0x300, 0, 0, 0x12, 1);
            tim_load_from_archive(0x22, 0x94, 0xAF, 0x240, 0x300, 0, 0x40, 0x13, 1);
            tim_load_from_archive(0x22, 0x95, 0xB0, 0x240, 0x300, 0, 0x80, 0x14, 1);
            tim_load_from_archive(0x22, 0x96, 0xB4, 0x340, 0x300, 0, 0x40, 0x15, 1);
            tim_load_from_archive(0x22, 0x97, 0xA7, 0x240, 0x300, 0x20, 0, 0x16, 1);
            tim_load_from_archive(0x22, 0x98, 0xAB, 0x240, 0x300, 0x20, 0x40, 0x17, 1);
            tim_load_from_archive(0x22, 0x99, 0xBE, 0x240, 0x300, 0x20, 0x80, 0x18, 1);
            tim_load_from_archive(0x22, 0xAB, 0xA5, 0x340, 0x300, 0x20, 0x40, 0x2A, 1);
            tim_load_from_archive(0x22, 0x9B, 0xAE, 0x280, 0x300, 0, 0, 0x1A, 1);
            tim_load_from_archive(0x22, 0x9C, 0xC2, 0x280, 0x300, 0, 0x40, 0x1B, 1);
            tim_load_from_archive(0x22, 0x9D, 0xA4, 0x280, 0x300, 0, 0x80, 0x1C, 1);
            tim_load_from_archive(0x22, 0x9E, 0xB2, 0x340, 0x300, 0, 0x80, 0x1D, 1);
            tim_load_from_archive(0x22, 0x9F, 0xBD, 0x280, 0x300, 0x20, 0, 0x1E, 1);
            tim_load_from_archive(0x22, 0xA0, 0xAD, 0x280, 0x300, 0x20, 0x40, 0x1F, 1);
            tim_load_from_archive(0x22, 0xA1, 0xC0, 0x280, 0x300, 0x20, 0x80, 0x20, 1);
            tim_load_from_archive(0x22, 0xA2, 0xBA, 0x340, 0x300, 0x20, 0x80, 0x21, 1);
            tim_load_from_archive(0x22, 0xA3, 0xC4, 0x2C0, 0x300, 0, 0, 0x22, 1);
            tim_load_from_archive(0x22, 0xA4, 0xB7, 0x2C0, 0x300, 0, 0x40, 0x23, 1);
            tim_load_from_archive(0x22, 0xA5, 0xA3, 0x2C0, 0x300, 0, 0x80, 0x24, 1);
            tim_load_from_archive(0x22, 0xA6, 0xAA, 0x340, 0x300, 0, 0xC0, 0x25, 1);
            tim_load_from_archive(0x22, 0xA7, 0xB5, 0x2C0, 0x300, 0x20, 0, 0x26, 1);
            tim_load_from_archive(0x22, 0xA8, 0xA8, 0x2C0, 0x300, 0x20, 0x40, 0x27, 1);
            tim_load_from_archive(0x22, 0xA9, 0xB1, 0x2C0, 0x300, 0x20, 0x80, 0x28, 1);
            tim_load_from_archive(0x22, 0xAA, 0xA6, 0x340, 0x300, 0x20, 0xC0, 0x29, 1);
            tim_load_from_archive(0x22, 0xAD, 0xC3, 0x180, 0x300, 0x20, 0x80, 0x2B, 1);
            tim_load_from_archive(0x22, 0x9A, 0xBB, 0x380, 0x300, 0, 0xC0, 0x19, 1);
            tim_load_from_archive(0x22, 0xAE, 0xC1, 0x380, 0x300, 0x20, 0xC0, 0x2C, 1);
            tim_load_from_archive(0x24, 0xAC, 0x51, 0x3C0, 0x300, 0, 0xC0, 0x2D, 1);
        }
#endif
#ifdef PORT_PS1
        if (port_guests_present()) {
            for (i = 0; i < 2; i++) {
                guest_sprite_load(i, PORT_GUEST_SPRITES + i, 0x200, 0x300, i * 0x20, 0x20, 0x2E + i, 1);
                guest_sprite_load(4 - i, PORT_GUEST_SPRITES + 2 + i, 0x380, 0x300, 0, 0xA0 + i * 14, 9, 0);
            }
        }
#endif
        draw_lock_set(0);
        ((s32 (*)(s32))select_screen_init)(0);
        {
        s32 *pa;
        s32 *pc;
        u16 *ps;
        s32 k;
        pa = &menu->side[0].a;
        k = 0;
        pc = &menu->side[0].col;
        ps = (u16 *)sel;
        for (; k < 2; ps++, k++, pc += 9, pa += 9) {
            *pa = 0;
            v = ps[8];
            pc[-1] = v / 8;
            *pc = v & 7;
            select_side_update((s32 *)menu, k);
        }
        }
        D_80243574 = 0;
        eep_pending_update();
        D_80243C88[0] = 0;
        D_80243C84 = 0;
        D_80243C80 = 0;
        D_80243C86 = 0;
        D_80243C82 = 0;
        D_80243C8A[0] = 1;
#ifdef PORT_PS1
        if (port_vs)
            versus_ground(1);
        else {
#endif
        draw_sprite(0, D_rect_8017137C.y, 0x89);
        draw_sprite_mirrored_2(0xFF, D_rect_8017137C.y, 0x89);
        draw_sprite(0x1C, 0x10, 0);
        draw_sprite(0x180, 0x10, 1);
        draw_flat_quad_tpage(D_rect_8017137C.x, D_rect_8017137C.y, D_rect_8017137C.w, D_rect_8017137C.h, 0xFF, 2);
#ifdef PORT_PS1
        }
#endif
        D_80243580[0] = 3;
        break;
    case 3:
        D_80243574 = 0;
#ifdef PORT_PS1
        if (port_vs)
            versus_ground(1);
        else {
#endif
        draw_sprite(0, D_rect_8017137C.y, 0x89);
        draw_sprite_mirrored_2(0xFF, D_rect_8017137C.y, 0x89);
        draw_sprite(0x1C, 0x10, 0);
        draw_sprite(0x180, 0x10, 1);
        draw_flat_quad_tpage(D_rect_8017137C.x, D_rect_8017137C.y, D_rect_8017137C.w, D_rect_8017137C.h, 0xFF, 2);
#ifdef PORT_PS1
        }
#endif
        D_80243580[0] = 4;
        break;
    case 4:
#ifdef PORT_PS1
        if (menu->timer > 0 && !port_vs) {
#else
        if (menu->timer > 0) {
#endif
            menu->timer--;
        }
#ifdef PORT_PS1
        if (select_picks_back(menu)) {
            port_game_leave();
            return 1;
        }
#endif
        select_screen_view_update();
        select_side_update((s32 *)menu, 0);
        select_side_update((s32 *)menu, 1);
        pl = (u8 *)char_select;
#ifdef PORT_PS1
        if (port_vs && !versus_step()) {        /* the handicaps, the stage */
            break;
        }
#endif
        if (((CharSelect *)pl)->rounds[0] == 2 && ((CharSelect *)pl)->rounds[1] == ((CharSelect *)pl)->rounds[0]) {
            D_80243C68 = 1;
            D_80243C6C = 1;
            if (D_80243C60[0] > 0) {
                if (D_80243C60[0] < 5) {
                    D_80243574 = 1;
                }
                D_80243C60[0]--;
            } else {
                D_80243580[0] = 5;
            }
        }
        break;
    case 5:
        select_picks_save((s16 *)sel, (u8 *)menu);
        *(s16 *)D_8024356A = sel[0xD];
        D_80243580[0] = sel[0xE];
        return 1;
    }
    draw_frame_counter_step();
    if (menu->fade != 0) {
        if (--menu->fade == 0) {
            sound_slot_play(0x20, 0);
        }
    }
    if (++menu->frame >= 3) {
        n = (menu->timer + menu->step - 1) / menu->step;
        n--;
        if (n < 0) {
            n = 0;
        }
        if (n >= 7) {
            D_80243C58 = 0;
        }
        if (n < 6 && (menu->timer + 1) % 30 == 0) {
            D_80243C58 = 8;
        }
#ifdef PORT_PS1
        if (port_vs) {
            versus_draw();
        } else
#endif
        if (D_80243C58 == 0) {
            draw_two_digit_number(0xE1, D_rect_8017137C.y + 0xFE, n);
        } else {
            D_80243C58--;
        }
        select_side_strips_draw((u8 *)menu);
        menu_draw_pulsing_cursors((u8 *)menu);
        select_portrait_grid_draw((u8 *)menu);
#ifdef PORT_PS1
        if (port_vs)
            versus_ground(0);
        else {
#endif
        draw_sprite(0, D_rect_8017137C.y + 0xD7, 0x8A);
        draw_sprite_mirrored_2(0xFF, D_rect_8017137C.y + 0xD7, 0x8A);
        if (++*(s32 *)D_80243284 >= 0x2C) {
            *(s32 *)D_80243284 = 0;
        }

        top = 0xB6;
        bot = 0xEB;
        tex = D_80243284[0] + 2;
        p1 = (PolyFT4_8017137C *)D_80243550;
        D_80243550 = (s32)(p1 + 1);
        SetPolyFT4_maybe(p1);
        p1->r0 = 0x83;
        p1->g0 = 0x83;
        p1->b0 = 0x83;
        SetSemiTrans_maybe((s32)p1, 1);
        tab = (TexRec_8017137C *)D_803A5388;
        t1 = &tab[(u16)tex];
        p1->tpage = t1->tpage[0];
        p1->clut = t1->clut;
        p1->u0 = t1->u;
        p1->v0 = t1->v;
        p1->u1 = t1->u + t1->w;
        p1->v1 = t1->v;
        p1->u2 = t1->u;
        p1->v2 = t1->v + t1->h;
        p1->u3 = t1->u + t1->w;
        p1->v3 = t1->v + t1->h;
        p1->x0 = D_rect_8017137C.x;
        p1->y0 = (D_rect_8017137C.y + 0xFF) >> D_802434F2;
        p1->x1 = D_rect_8017137C.w + 1;
        p1->y1 = (D_rect_8017137C.y + 0xFF) >> D_802434F2;
        p1->x2 = D_rect_8017137C.x;
        p1->y2 = (D_rect_8017137C.y + D_rect_8017137C.h - 10) >> D_802434F2;
        p1->x3 = D_rect_8017137C.w + 1;
        p1->y3 = (D_rect_8017137C.y + D_rect_8017137C.h - 10) >> D_802434F2;
        AddPrim(D_802434FC, (s32)p1);

        p2 = (PolyFT4_8017137C *)D_80243550;
        D_80243550 = (s32)(p2 + 1);
        SetPolyFT4_maybe(p2);
        p2->r0 = 0x83;
        p2->g0 = 0x83;
        p2->b0 = 0x83;
        SetSemiTrans_maybe((s32)p2, 1);
        tw = &tab[0x89];
        p2->tpage = tw->tpage[0];
        p2->clut = tw->clut;
        p2->u0 = tw->u + 0x21;
        p2->v0 = tw->v + top - D_rect_8017137C.y;
        p2->u1 = tw->u + 0x7E;
        p2->v1 = tw->v + top - D_rect_8017137C.y;
        p2->u2 = tw->u + 0x21;
        p2->v2 = tw->v - D_rect_8017137C.y + bot;
        p2->u3 = tw->u + 0x7E;
        p2->v3 = tw->v - D_rect_8017137C.y + bot;
        p2->x0 = 0x21;
        p2->y0 = top >> D_802434F2;
        p2->x1 = 0x7E;
        p2->y1 = top >> D_802434F2;
        p2->x2 = 0x21;
        p2->y2 = bot >> D_802434F2;
        p2->x3 = 0x7E;
        p2->y3 = bot >> D_802434F2;
        AddPrim(ui_ot, (s32)p2);

        tex = D_80243284[0] + 0x2F;
        p3 = (PolyFT4_8017137C *)D_80243550;
        D_80243550 = (s32)(p3 + 1);
        SetPolyFT4_maybe(p3);
        p3->r0 = 0x83;
        p3->g0 = 0x83;
        p3->b0 = 0x83;
        SetSemiTrans_maybe((s32)p3, 1);
        t3 = &tab[(u16)tex];
        p3->tpage = t3->tpage[0];
        p3->clut = t3->clut;
        p3->u0 = t3->u;
        p3->v0 = t3->v;
        p3->u1 = t3->u + t3->w;
        p3->v1 = t3->v;
        p3->u2 = t3->u;
        p3->v2 = t3->v + t3->h;
        p3->u3 = t3->u + t3->w;
        p3->v3 = t3->v + t3->h;
        p3->x0 = 0x21;
        p3->y0 = top >> D_802434F2;
        p3->x1 = 0x7E;
        p3->y1 = top >> D_802434F2;
        p3->x2 = 0x21;
        p3->y2 = bot >> D_802434F2;
        p3->x3 = 0x7E;
        p3->y3 = bot >> D_802434F2;
        AddPrim(ui_ot, (s32)p3);

        p4 = (PolyFT4_8017137C *)D_80243550;
        D_80243550 = (s32)(p4 + 1);
        SetPolyFT4_maybe(p4);
        p4->r0 = 0x83;
        p4->g0 = 0x83;
        p4->b0 = 0x83;
        SetSemiTrans_maybe((s32)p4, 1);
        p4->tpage = tw->tpage[0];
        p4->clut = tw->clut;
        p4->u0 = tw->u + 0x21;
        p4->v0 = tw->v + top - D_rect_8017137C.y;
        p4->u1 = tw->u + 0x7E;
        p4->v1 = tw->v + top - D_rect_8017137C.y;
        p4->u2 = tw->u + 0x21;
        p4->v2 = tw->v - D_rect_8017137C.y + bot;
        p4->u3 = tw->u + 0x7E;
        p4->v3 = tw->v - D_rect_8017137C.y + bot;
        p4->x0 = 0x1DC;
        p4->y0 = top >> D_802434F2;
        p4->x1 = 0x17F;
        p4->y1 = top >> D_802434F2;
        p4->x2 = 0x1DC;
        p4->y2 = bot >> D_802434F2;
        p4->x3 = 0x17F;
        p4->y3 = bot >> D_802434F2;
        AddPrim(ui_ot, (s32)p4);

        tex = D_80243284[0] + 0x5C;
        p5 = (PolyFT4_8017137C *)D_80243550;
        D_80243550 = (s32)(p5 + 1);
        SetPolyFT4_maybe(p5);
        p5->r0 = 0x83;
        p5->g0 = 0x83;
        p5->b0 = 0x83;
        SetSemiTrans_maybe((s32)p5, 1);
        t5 = &tab[(u16)tex];
        p5->tpage = t5->tpage[0];
        p5->clut = t5->clut;
        p5->u0 = t5->u;
        p5->v0 = t5->v;
        p5->u1 = t5->u + t5->w;
        p5->v1 = t5->v;
        p5->u2 = t5->u;
        p5->v2 = t5->v + t5->h;
        p5->u3 = t5->u + t5->w;
        p5->v3 = t5->v + t5->h;
        p5->x0 = 0x17F;
        p5->y0 = top >> D_802434F2;
        p5->x1 = 0x1DC;
        p5->y1 = top >> D_802434F2;
        p5->x2 = 0x17F;
        p5->y2 = bot >> D_802434F2;
        p5->x3 = 0x1DC;
        p5->y3 = bot >> D_802434F2;
        AddPrim(ui_ot, (s32)p5);
#ifdef PORT_PS1
        }
#endif

        next = prim_drawarea_link(((u32 **)ot_current)[1] + 10, (u32 *)D_80243550, (DrawRect_8017137C *)(py - 1));
        r = D_rect_8017137C;
        r.y += 0xD7;
        r.h -= 0xE1;
#ifdef PORT_PS1
        if (port_vs) {                          /* the grid is lower: drawn once, as the arcade's */
            r.y += VERSUS_DOWN;
            r.h -= VERSUS_DOWN;
        }
#endif
        D_80243550 = (s32)prim_drawarea_link(((u32 **)ot_current)[1] + 0x3E1, next, &r);
    }
    h8_slots_send_select();
    return 0;
}

void select_wait_timer_set_maybe(void)
{
    *D_803A62E0 = 0x3C;
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(s32, s32);
s32 AddPrim(s32, s32);
void draw_gouraud_textured_quad(s16 *xy0, s16 *xy1, s16 *xy2, s16 *xy3, u8 *c0, u8 *c1, u8 *c2, u8 *c3,
                   u16 tp_row, u16 clut_row, u8 *uv, u16 abr, u16 tp_col);

/* Queue a 9-slice window from sprite id + 8 of D_803A5388: grey POLY_FT4 centre, then edges and corners shaded by
   draw_gouraud_textured_quad (mode 1 = top border only, 2 = bottom only) */
void draw_menu_window(s32 x, s32 y, s32 id, s32 flip, s32 mode, s32 shade)
{
    typedef struct {
        s16 u, v, w, h;
        u8 pad[4];
        u16 tpage0;
        u16 tpage1;
        u16 pad10;
        u16 clut;
    } Spr_80173228;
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
    } PolyFT4_80173228;
    typedef struct {
        s16 x, y;
    } Pt_80173228;
    typedef struct {
        u8 r, g, b, cd;
    } Col_80173228;
    typedef struct {
        s16 x, y, w, h;
    } Rect_80173228;
    Pt_80173228 p0;
    Pt_80173228 p1;
    Pt_80173228 p2;
    Pt_80173228 p3;
    Col_80173228 c0;
    Col_80173228 c1;
    Col_80173228 c2;
    Col_80173228 c3;
    Rect_80173228 r;
    PolyFT4_80173228 *p;
    s16 bw;
    u16 n;
    u16 m;
    u16 top;
    u16 cut;

    bw = 20;
    if (mode == 1) {
        top = bw;
        cut = bw;
    } else if (mode == 2) {
        top = 0;
        cut = bw;
    } else {
        top = bw;
        cut = bw * 2;
    }

    {
    Spr_80173228 *s;

    /* centre */
    n = id + 8;
    p = (PolyFT4_80173228 *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    p->r0 = 0x83;
    p->g0 = 0x83;
    p->b0 = 0x83;
    if (shade == 1) {
        Spr_80173228 *t;
        Spr_80173228 *s;

        SetSemiTrans_maybe((s32)p, 1);
        t = (Spr_80173228 *)D_803A5388;
        s = &t[(u16)n];
        p->tpage = s->tpage1;
        p->clut = s->clut;
    } else {
        Spr_80173228 *t = (Spr_80173228 *)D_803A5388;
        Spr_80173228 *s = &t[(u16)n];

        p->tpage = s->tpage0;
        p->clut = s->clut;
    }
    if (flip != 1) {
        Spr_80173228 *t = (Spr_80173228 *)D_803A5388;
        Spr_80173228 *q = &t[(u16)n];

        p->u0 = q->u + bw;
        p->v0 = q->v + top;
        p->u1 = q->u + bw + (q->w - bw * 2);
        p->v1 = q->v + top;
        p->u2 = q->u + bw;
        p->v2 = q->v + top + (q->h - cut);
        p->u3 = q->u + bw + (q->w - bw * 2);
        p->v3 = q->v + top + (q->h - cut);
        p->x0 = bw + x;
        p->y0 = (top + y) >> D_802434F2;
        p->x1 = bw + x + (q->w - bw * 2);
        p->y1 = (top + y) >> D_802434F2;
        p->x2 = bw + x;
        p->y2 = (top + y + (q->h - cut)) >> D_802434F2;
        p->x3 = bw + x + (q->w - bw * 2);
        p->y3 = (top + y + (q->h - cut)) >> D_802434F2;
    } else {
        Spr_80173228 *t = (Spr_80173228 *)D_803A5388;
        Spr_80173228 *q = &t[(u16)n];

        p->u0 = q->u + bw;
        p->v0 = q->v + top;
        p->u1 = q->u + bw + (q->w - bw * 2);
        p->v1 = q->v + top;
        p->u2 = q->u + bw;
        p->v2 = q->v + top + (q->h - cut);
        p->u3 = q->u + bw + (q->w - bw * 2);
        p->v3 = q->v + top + (q->h - cut);
        p->x0 = q->w + (bw + x) - bw * 2;
        p->y0 = (top + y) >> D_802434F2;
        p->x1 = bw + x;
        p->y1 = (top + y) >> D_802434F2;
        p->x2 = q->w + (bw + x) - bw * 2;
        p->y2 = (top + y + q->h - cut) >> D_802434F2;
        p->x3 = bw + x;
        p->y3 = (top + y + q->h - cut) >> D_802434F2;
    }
    AddPrim(ui_ot, (s32)p);

    }

    /* top edge */
    if (mode != 2) {
        Spr_80173228 *s;
        s16 *q2;

        n = id + 8;
        m = id + 8;
        s = &((Spr_80173228 *)D_803A5388)[(u16)n];
        p0.x = bw + x;
        p0.y = y;
        p1.x = p0.x + s->w - bw * 2;
        p1.y = p0.y;
        p2.x = p0.x;
        p2.y = y + 20;
        p3.x = p1.x;
        p3.y = p2.y;
        c0.b = 3;
        c0.g = 3;
        c0.r = 3;
        c1.b = 3;
        c1.g = 3;
        c1.r = 3;
        c2.b = 0x83;
        c2.g = 0x83;
        c2.r = 0x83;
        c3.b = 0x83;
        c3.g = 0x83;
        c3.r = 0x83;
        r.x = s->u + bw;
        r.y = s->v;
        r.w = s->w - bw * 2;
        r.h = bw;
        if (flip != 1) {
            q2 = (s16 *)&p2;
            draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, q2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, q2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        } else {
            draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        }
    }

    /* bottom edge */
    if (mode != 1) {
        Spr_80173228 *s;

        n = id + 8;
        m = id + 8;
        s = &((Spr_80173228 *)D_803A5388)[(u16)n];
        p0.x = bw + x;
        p0.y = s->h + y - 20;
        p1.x = p0.x + s->w - bw * 2;
        p1.y = p0.y;
        p2.y = p0.y + bw;
        p3.y = p2.y;
        c0.b = 0x83;
        c0.g = 0x83;
        c0.r = 0x83;
        c1.b = 0x83;
        c1.g = 0x83;
        c1.r = 0x83;
        p2.x = p0.x;
        p3.x = p1.x;
        c2.b = 3;
        c2.g = 3;
        c2.r = 3;
        c3.b = 3;
        c3.g = 3;
        c3.r = 3;
        r.x = s->u + bw;
        r.y = s->v + s->h - bw;
        r.w = s->w - bw * 2;
        r.h = bw;
        if (flip != 1) {
            draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        } else {
            draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        }
    }

    /* left edge */
    {
        Spr_80173228 *s;

        n = id + 8;
        m = id + 8;
        if (flip != 1) {
            {
                Spr_80173228 *t = (Spr_80173228 *)D_803A5388;

                p0.x = t[(u16)n].w + x - 20;
            }
        } else {
            p0.x = x;
        }
        s = &((Spr_80173228 *)D_803A5388)[(u16)n];
        p0.y = top + y;
        p1.y = p0.y;
        p1.x = p0.x + 20;
        p2.x = p0.x;
        p2.y = p0.y + s->h - cut;
        p3.x = p1.x;
        p3.y = p2.y;
        c0.b = 0x83;
        c0.g = 0x83;
        c0.r = 0x83;
        c1.b = 3;
        c1.g = 3;
        c1.r = 3;
        c2.b = 0x83;
        c2.g = 0x83;
        c2.r = 0x83;
        c3.b = 3;
        c3.g = 3;
        c3.r = 3;
        r.x = s->u + s->w - 20;
        r.y = s->v + top;
        r.w = bw;
        r.h = s->h - cut;
        if (flip != 1) {
            draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            n = id + 8;
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        } else {
            draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            n = id + 8;
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        }
    }

    /* right edge */
    {
        Spr_80173228 *s;

        n = id + 8;
        m = id + 8;
        if (flip != 1) {
            p0.x = x;
        } else {
            {
                Spr_80173228 *t = (Spr_80173228 *)D_803A5388;

                p0.x = t[(u16)n].w + x - 20;
            }
        }
        s = &((Spr_80173228 *)D_803A5388)[(u16)n];
        p0.y = top + y;
        p1.y = p0.y;
        p1.x = p0.x + 20;
        p2.x = p0.x;
        p2.y = p0.y + s->h - cut;
        p3.x = p1.x;
        p3.y = p2.y;
        c0.b = 3;
        c0.g = 3;
        c0.r = 3;
        c1.b = 0x83;
        c1.g = 0x83;
        c1.r = 0x83;
        c2.b = 3;
        c2.g = 3;
        c2.r = 3;
        c3.b = 0x83;
        c3.g = 0x83;
        c3.r = 0x83;
        r.x = s->u;
        r.y = s->v + top;
        r.w = bw;
        r.h = s->h - cut;
        if (flip != 1) {
            draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            n = id + 8;
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        } else {
            draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            n = id + 8;
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        }
    }

    /* top-left corner */
    if (mode != 2) {
        Spr_80173228 *s;

        n = id + 8;
        m = id + 8;
        if (flip != 1) {
            {
                Spr_80173228 *t = (Spr_80173228 *)D_803A5388;

                p0.x = t[(u16)n].w + x - 20;
            }
        } else {
            p0.x = x;
        }
        {
            Spr_80173228 *t = (Spr_80173228 *)D_803A5388;

            s = &t[(u16)n];
        }
        c0.b = 3;
        c0.g = 3;
        p1.x = p0.x + 20;
        c0.r = 3;
        c1.b = 3;
        c1.g = 3;
        c1.r = 3;
        c3.b = 3;
        c3.g = 3;
        p0.y = y;
        p1.y = y;
        p2.x = p0.x;
        p2.y = y + 20;
        p3.y = y + 20;
        c2.b = 0x83;
        c2.g = 0x83;
        c2.r = 0x83;
        c3.r = 3;
        p3.x = p1.x;
        r.x = s->u + s->w - 20;
        r.y = s->v;
        r.w = bw;
        r.h = bw;
        if (flip != 1) {
            draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            n = id + 8;
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        } else {
            draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            n = id + 8;
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        }
    }

    /* top-right corner */
    if (mode != 2) {
        Spr_80173228 *s;

        n = id + 8;
        m = id + 8;
        if (flip != 1) {
            p0.x = x;
        } else {
            {
                Spr_80173228 *t = (Spr_80173228 *)D_803A5388;

                p0.x = t[(u16)n].w + x - 20;
            }
        }
        {
            Spr_80173228 *t = (Spr_80173228 *)D_803A5388;

            s = &t[(u16)n];
        }
        p0.y = y;
        p1.y = y;
        p1.x = p0.x + 20;
        p2.x = p0.x;
        p2.y = y + 20;
        p3.y = y + 20;
        c0.b = 3;
        c0.g = 3;
        c0.r = 3;
        c1.b = 3;
        c1.g = 3;
        c1.r = 3;
        c2.b = 3;
        c2.g = 3;
        c2.r = 3;
        c3.b = 0x83;
        c3.g = 0x83;
        c3.r = 0x83;
        p3.x = p1.x;
        r.x = s->u;
        r.y = s->v;
        r.w = bw;
        r.h = bw;
        if (flip != 1) {
            draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            n = id + 8;
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        } else {
            draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            n = id + 8;
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        }
    }

    /* bottom-left corner */
    if (mode != 1) {
        Spr_80173228 *s;

        n = id + 8;
        m = id + 8;
        if (flip != 1) {
            {
                Spr_80173228 *t = (Spr_80173228 *)D_803A5388;

                p0.x = t[(u16)n].w + x - 20;
            }
        } else {
            p0.x = x;
        }
        {
            Spr_80173228 *t = (Spr_80173228 *)D_803A5388;

            s = &t[(u16)n];
        }
        p0.y = s->h + y - 20;
        p1.x = p0.x + 20;
        p1.y = p0.y;
        p2.x = p0.x;
        p2.y = p0.y + bw;
        p3.x = p1.x;
        p3.y = p2.y;
        c0.b = 0x83;
        c0.g = 0x83;
        c0.r = 0x83;
        c1.b = 3;
        c1.g = 3;
        c1.r = 3;
        c2.b = 3;
        c2.g = 3;
        c2.r = 3;
        c3.b = 3;
        c3.g = 3;
        c3.r = 3;
        r.x = s->u + s->w - 20;
        r.y = s->v + s->h - 20;
        r.w = bw;
        r.h = bw;
        if (flip != 1) {
            draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            n = id + 8;
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        } else {
            draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            n = id + 8;
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        }
    }

    /* bottom-right corner */
    if (mode != 1) {
        Spr_80173228 *s;

        n = id + 8;
        m = id + 8;
        if (flip != 1) {
            p0.x = x;
        } else {
            {
                Spr_80173228 *t = (Spr_80173228 *)D_803A5388;

                p0.x = t[(u16)n].w + x - 20;
            }
        }
        {
            Spr_80173228 *t = (Spr_80173228 *)D_803A5388;

            s = &t[(u16)n];
        }
        p0.y = s->h + y - 20;
        p1.x = p0.x + 20;
        p1.y = p0.y;
        p2.x = p0.x;
        p2.y = p0.y + bw;
        p3.x = p1.x;
        p3.y = p2.y;
        c0.b = 3;
        c1.b = 0x83;
        c1.g = 0x83;
        c1.r = 0x83;
        c0.g = 3;
        c0.r = 3;
        c2.b = 3;
        c2.g = 3;
        c2.r = 3;
        c3.b = 3;
        c3.g = 3;
        c3.r = 3;
        r.x = s->u;
        r.y = s->v + s->h - 20;
        r.w = bw;
        r.h = bw;
        if (flip != 1) {
            draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            n = id + 8;
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p0, (s16 *)&p1, (s16 *)&p2, (s16 *)&p3, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        } else {
            draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, m, (u8 *)&r, 1, 1);
            n = id + 8;
            if (shade == 0) {
                draw_gouraud_textured_quad((s16 *)&p1, (s16 *)&p0, (s16 *)&p3, (s16 *)&p2, (u8 *)&c0, (u8 *)&c1, (u8 *)&c2, (u8 *)&c3, n, 0xF, (u8 *)&r, 1, 2);
            }
        }
    }
}

void draw_menu_window(s32, s32, s32, s32, s32, s32);

/* Draws the left then the right group of pieces (draw_menu_window) slid by t (x = t*30, y = t*3), with four extra
   pieces for a side when its two words of char_select are both 0x21 */
void draw_slide_pieces(s32 t)
{
#ifdef PORT_PS1
    /* 1 ON 1: one portrait a side, halfway up; Unknown keeps her picture for two */
    if (port_one) {
        s32 side, x;

        for (side = 0; side < 2; side++) {
            x = side ? 0x288 - t * 30 : t * 30 - 0x120;
            if (((s32 *)char_select)[side * 2] == 0x21) {
                draw_menu_window(x, 0xD8 - t * 3, 2 + side, side, 0, 0);
                if (side)
                    x = 0x236 - t * 30;
                draw_menu_window(x, t * 3 + 0x14, 5, side, 1, 1);
                draw_menu_window(x, t * 3 + 0x113, 6, side, 2, 1);
                draw_menu_window(x, t * 3 + 0x14, side, side, 1, 0);
                draw_menu_window(x, t * 3 + 0x113, 4, side, 2, 0);
            } else {
                draw_menu_window(side ? x - 8 : x + 8, 0xD8 - 60 - t * 3, side, side, 0, 0);
            }
        }
        return;
    }
#endif
    draw_menu_window(t * 30 - 0x120, 0xD8 - t * 3, 2, 0, 0, 0);
    if (*(s32 *)char_select == 0x21 && ((s32 *)char_select)[1] == *(s32 *)char_select) {
        draw_menu_window(t * 30 - 0x120, t * 3 + 0x14, 5, 0, 1, 1);
        draw_menu_window(t * 30 - 0x120, t * 3 + 0x113, 6, 0, 2, 1);
        draw_menu_window(t * 30 - 0x120, t * 3 + 0x14, 0, 0, 1, 0);
        draw_menu_window(t * 30 - 0x120, t * 3 + 0x113, 4, 0, 2, 0);
    } else {
        draw_menu_window(t * 30 - 0xCE, t * 3 + 0x14, 0, 0, 0, 0);
    }
    draw_menu_window(0x288 - t * 30, 0xD8 - t * 3, 3, 1, 0, 0);
    {
        s32 *s2 = (s32 *)char_select;

        if (s2[2] == 0x21 && s2[3] == s2[2]) {
            draw_menu_window(0x236 - t * 30, t * 3 + 0x14, 5, 1, 1, 1);
            draw_menu_window(0x236 - t * 30, t * 3 + 0x113, 6, 1, 2, 1);
            draw_menu_window(0x236 - t * 30, t * 3 + 0x14, 1, 1, 1, 0);
            draw_menu_window(0x236 - t * 30, t * 3 + 0x113, 4, 1, 2, 0);
        } else {
            draw_menu_window(0x236 - t * 30, t * 3 + 0x14, 1, 1, 0, 0);
        }
    }
}

void ui_flat_rect_draw(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void SetPolyFT4_maybe(void *);
s32 AddPrim(s32, s32);
void draw_slide_pieces(s32 t);

void vs_screen_draw(s32 *ctx, s32 state, s32 n)
{
    typedef struct {
        u8 u;
        u8 pad1;
        u8 v;
        u8 pad3;
        u16 fw;
        s16 fh;
        u16 w;
        u16 h;
        u16 tpage;
        u16 pad0e[2];
        u16 clut;
    } SprDesc80174D80;
    typedef struct {
        u32 tag;
        u32 tpage;
        u8 r, g, b, code;
        s16 x, y;
        u8 u, v;
        u16 clut;
        s16 w, h;
    } SprtTpage80174D80;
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
        u16 pad;
        s16 x3, y3;
        u8 u3, v3;
        u16 pad2;
    } PolyFT4_80174D80;
    SprtTpage80174D80 *p;
    PolyFT4_80174D80 *q;
    SprDesc80174D80 *desc;
    u8 shade;

    if (n >= 10) {
        n = 10;
    }
    switch (state) {
    case 0:
        break;
    case 1:
    default:
        ui_flat_rect_draw(0, 0, 0x200, 0x1E0);
        break;
    case 2:
    case 3:
        if (state != 2) {
            SprDesc80174D80 *ft;

            q = (PolyFT4_80174D80 *)D_80243550;
            D_80243550 = (s32)q + 0x28;
            SetPolyFT4_maybe(q);
            ft = (SprDesc80174D80 *)D_803A5388;
            q->r0 = 0x83;
            q->g0 = 0x83;
            q->b0 = 0x83;
            q->tpage = ft[16].tpage;
            q->clut = ft[16].clut;
            q->u0 = ft[16].u;
            q->v0 = ft[16].v;
            q->u1 = ft[16].u + ft[16].fw;
            q->v1 = ft[16].v;
            q->u2 = ft[16].u;
            q->v2 = ft[16].v + ft[16].fh;
            q->u3 = ft[16].u + ft[16].fw;
            q->v3 = ft[16].v + ft[16].fh;
            q->x0 = 0xC8;
            q->y0 = 0x154 >> D_802434F2;
            q->x1 = ft[16].fw + 0xC8;
            q->y1 = 0x154 >> D_802434F2;
            q->x2 = 0xC8;
            q->y2 = (ft[16].fh + 0x154) >> D_802434F2;
            q->x3 = ft[16].fw + 0xC8;
            q->y3 = (ft[16].fh + 0x154) >> D_802434F2;
            AddPrim(ui_ot, (s32)q);
        }
        draw_slide_pieces(n);
        desc = (SprDesc80174D80 *)D_803A5388;
        shade = n * 11;
        p = (SprtTpage80174D80 *)D_80243550;
        D_80243550 = (s32)p + 0x18;
        p->tag = 0x05000000;
        p->code = 0x64;
        p->tpage = desc[0].tpage | 0xE1000200;
        p->r = shade;
        p->g = shade;
        p->b = shade;
        p->clut = desc[0].clut;
        p->u = desc[0].u;
        p->v = desc[0].v;
        p->w = desc[0].w;
        p->h = desc[0].h;
        p->x = 0;
        p->y = 0x14 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
        p = (SprtTpage80174D80 *)D_80243550;
        D_80243550 = (s32)p + 0x18;
        p->tag = 0x05000000;
        p->code = 0x64;
        p->tpage = desc[1].tpage | 0xE1000200;
        p->r = shade;
        p->g = shade;
        p->b = shade;
        p->clut = desc[1].clut;
        p->u = desc[1].u;
        p->v = desc[1].v;
        p->w = desc[1].w;
        p->h = desc[1].h;
        p->x = 0x80;
        p->y = 0x14 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
        p = (SprtTpage80174D80 *)D_80243550;
        D_80243550 = (s32)p + 0x18;
        p->tag = 0x05000000;
        p->code = 0x64;
        p->tpage = desc[2].tpage | 0xE1000200;
        p->r = shade;
        p->g = shade;
        p->b = shade;
        p->clut = desc[2].clut;
        p->u = desc[2].u;
        p->v = desc[2].v;
        p->w = desc[2].w;
        p->h = desc[2].h;
        p->x = 0x100;
        p->y = 0x14 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
        p = (SprtTpage80174D80 *)D_80243550;
        D_80243550 = (s32)p + 0x18;
        p->tag = 0x05000000;
        p->code = 0x64;
        p->tpage = desc[3].tpage | 0xE1000200;
        p->r = shade;
        p->g = shade;
        p->b = shade;
        p->clut = desc[3].clut;
        p->u = desc[3].u;
        p->v = desc[3].v;
        p->w = desc[3].w;
        p->h = desc[3].h;
        p->x = 0x180;
        p->y = 0x14 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
        if (D_802434F2 == 0) {
            p = (SprtTpage80174D80 *)D_80243550;
            D_80243550 = (s32)p + 0x18;
            p->tag = 0x05000000;
            p->code = 0x64;
            p->tpage = desc[4].tpage | 0xE1000200;
            p->r = shade;
            p->g = shade;
            p->b = shade;
            p->clut = desc[4].clut;
            p->u = desc[4].u;
            p->v = desc[4].v;
            p->w = desc[4].w;
            p->h = desc[4].h;
            p->x = 0;
            p->y = 0x112 >> D_802434F2;
            AddPrim(ui_ot, (s32)p);
            p = (SprtTpage80174D80 *)D_80243550;
            D_80243550 = (s32)p + 0x18;
            p->tag = 0x05000000;
            p->code = 0x64;
            p->tpage = desc[5].tpage | 0xE1000200;
            p->r = shade;
            p->g = shade;
            p->b = shade;
            p->clut = desc[5].clut;
            p->u = desc[5].u;
            p->v = desc[5].v;
            p->w = desc[5].w;
            p->h = desc[5].h;
            p->x = 0x80;
            p->y = 0x112 >> D_802434F2;
            AddPrim(ui_ot, (s32)p);
            p = (SprtTpage80174D80 *)D_80243550;
            D_80243550 = (s32)p + 0x18;
            p->tag = 0x05000000;
            p->code = 0x64;
            p->tpage = desc[6].tpage | 0xE1000200;
            p->r = shade;
            p->g = shade;
            p->b = shade;
            p->clut = desc[6].clut;
            p->u = desc[6].u;
            p->v = desc[6].v;
            p->w = desc[6].w;
            p->h = desc[6].h;
            p->x = 0x100;
            p->y = 0x112 >> D_802434F2;
            AddPrim(ui_ot, (s32)p);
            p = (SprtTpage80174D80 *)D_80243550;
            D_80243550 = (s32)p + 0x18;
            p->tag = 0x05000000;
            p->code = 0x64;
            p->tpage = desc[7].tpage | 0xE1000200;
            p->r = shade;
            p->g = shade;
            p->b = shade;
            p->clut = desc[7].clut;
            p->u = desc[7].u;
            p->v = desc[7].v;
            p->w = desc[7].w;
            p->h = desc[7].h;
            p->x = 0x180;
            p->y = 0x112 >> D_802434F2;
            AddPrim(ui_ot, (s32)p);
        }
        break;
    }
}

void sound_slot_release(s32 arg0);
s32 draw_lock_set(s32);
s32 tim_load_from_archive(s32 archive, u16 mode, s32 idx, s16 x, s16 y, s16 cx, s16 cy, u16 w, u8 flag);
s32 select_costume_override_apply_maybe(s32 arg0, s32 arg1, s32 *arg2);
void vs_screen_draw(s32 *ctx, s32 state, s32 n);

/* One step of the VS screen setup (textures, character portraits, then a short countdown); returns 1 when finished */
s32 vs_screen_step(u8 *arg0)
{
    s32 chara[4];
    s32 costume[4];
    s32 *sel;
    s32 state;
    s32 done;
    s32 i;
    s32 idx;
    s32 *ctx;
    s32 v;

    done = 0;
    ctx = D_803A6360;
    switch (ctx[0]) {
    case 0:
        D_80243C90[0] = 0;
        sound_slot_release(0);
        D_803A6330[0] = 0x2B;
        D_803A6330[1] = 0x21;
        D_803A6330[2] = 0x23;
        D_803A6330[3] = 0x1E;
        D_803A6330[4] = 0x31;
        D_803A6330[5] = 0x27;
        D_803A6330[6] = 0x17;
        D_803A6330[7] = 0x24;
        D_803A6330[8] = 0x14;
        D_803A6330[9] = 0x1A;
        D_803A6330[10] = 0x1B;
        D_803A6330[11] = 0x1F;
        D_803A6330[12] = 0x12;
        D_803A6330[13] = 0x16;
        D_803A6330[14] = 0x29;
        D_803A6330[15] = 0x26;
        D_803A6330[16] = 0x19;
        D_803A6330[17] = 0x2D;
        D_803A6330[18] = 0xF;
        D_803A6330[19] = 0x1D;
        D_803A6330[20] = 0x28;
        D_803A6330[21] = 0x18;
        D_803A6330[22] = 0x2C;
        D_803A6330[23] = 0x25;
        D_803A6330[24] = 0x30;
        D_803A6330[25] = 0x22;
        D_803A6330[26] = 0xC;
        D_803A6330[27] = 0x15;
        D_803A6330[28] = 0x20;
        D_803A6330[29] = 0x13;
        D_803A6330[30] = 0x1C;
        D_803A6330[31] = 0x11;
        D_803A6330[32] = 0x10;
        D_803A6330[34] = 0x2F;
        D_803A6330[35] = 0x2A;
        D_803A6330[36] = 0xE;
        D_803A6330[37] = 0xD;
        D_803A6330[38] = 0x2E;
        D_803A6330[33] = 0xB;
    case 1:
        state = 1;
        ctx[0] += 1;
        break;
    case 2:
        draw_lock_set(1);
        if (human_players_maybe != 0 && D_80243566 != 0) {
            idx = 0x3D;
        } else {
            idx = D_802FE244[0];
            if (idx == 7) {
                idx = 9;
            }
            idx += 0x33;
        }
        tim_load_from_archive(0x20, 0x10, idx, 0, 0x300, 0, 0, 7, 0);
        if (D_802434F2 == 0) {
            tim_load_from_archive(0x20, 0, 0, 0x80, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x20, 1, 1, 0xC0, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x20, 2, 2, 0x100, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x20, 3, 3, 0x140, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x20, 4, 4, 0x180, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x20, 5, 5, 0x1C0, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x20, 6, 6, 0x200, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x20, 7, 7, 0x240, 0x300, 0, 0, 0, 1);
        } else {
            tim_load_from_archive(0x20, 0, 8, 0x80, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x20, 1, 9, 0xC0, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x20, 2, 0xA, 0x100, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x20, 3, 0xB, 0x140, 0x300, 0, 0, 0, 1);
        }
        if (*arg0 != 1) {
            s32 *q4;
            s32 *q5;

            i = 0;
            {
                s32 *base = (s32 *)char_select;

                q5 = base + 5;
                sel = base;
            }
            q4 = sel + 4;
            for (; i < 2; i++) {
                select_costume_override_apply_maybe(i, sel[0], q4);
                q4 += 2;
                select_costume_override_apply_maybe(i, sel[1], q5);
                q5 += 2;
                sel += 2;
            }
        }
        chara[0] = ((s32 *)char_select)[0];
        chara[1] = ((s32 *)char_select)[2];
        chara[2] = ((s32 *)char_select)[1];
        chara[3] = ((s32 *)char_select)[3];
        costume[0] = ((s32 *)char_select)[4];
        costume[1] = ((s32 *)char_select)[6];
        costume[2] = ((s32 *)char_select)[5];
        costume[3] = ((s32 *)char_select)[7];
        for (i = 0; i < 4; i++) {
#ifdef PORT_PS1
            if (PORT_IS_GUEST(chara[i])) {
                chara[i] += GUEST_FACE - PORT_CHAR_DRB;     /* 0x22 to 0x26 are costumes of other characters */
            } else
#endif
            if (chara[i] == 8 && costume[i] == 4) {
                chara[i] = 0x22;
            } else if (chara[i] == 0xB && (costume[i] == 1 || costume[i] == 3)) {
                chara[i] = 0x23;
            } else if (chara[i] == 0x1D && costume[i] == 4) {
                chara[i] = 0x24;
            } else if (chara[i] == 0x11 && costume[i] == 1) {
                chara[i] = 0x25;
            } else if (chara[i] == 0xF && (costume[i] == 0 || costume[i] == 7)) {
                chara[i] = 0x26;
            }
        }
#ifdef PORT_PS1
        for (i = 0; i < 4; i++) {
            s32 x = i < 2 ? 0x280 : 0x200 + (i << 7), y = i ? 0x300 : 0x200;

            if (port_one && i >= 2)
                break;

            if (chara[i] >= GUEST_FACE) {
                u8 *buf = port_scratch_lo();

                rom_read((u32)buf, PORT_GUEST_PORTRAITS + (chara[i] - GUEST_FACE) * PORT_GUEST_PORTRAIT, PORT_GUEST_PORTRAIT, 0);
                tim_load_sprite_entry(buf, 8 + i, x, y, 0, 0, 1 + i, 1);
            } else if (chara[i] == 0x21) {
                tim_load_from_archive(0x24, 8 + i, D_803A6351[0], x, y, 0, 0, 1 + i, 1);
            } else {
                tim_load_from_archive(0x20, 8 + i, ((u8 *)D_803A6330)[chara[i]], x, y, 0, 0, 1 + i, 1);
            }
        }
#else
        if (chara[0] == 0x21) {
            tim_load_from_archive(0x24, 8, D_803A6351[0], 0x280, 0x200, 0, 0, 1, 1);
        } else {
            tim_load_from_archive(0x20, 8, ((u8 *)D_803A6330)[chara[0]], 0x280, 0x200, 0, 0, 1, 1);
        }
        if (chara[1] == 0x21) {
            tim_load_from_archive(0x24, 9, D_803A6351[0], 0x280, 0x300, 0, 0, 2, 1);
        } else {
            tim_load_from_archive(0x20, 9, ((u8 *)D_803A6330)[chara[1]], 0x280, 0x300, 0, 0, 2, 1);
        }
        if (chara[2] == 0x21) {
            tim_load_from_archive(0x24, 0xA, D_803A6351[0], 0x300, 0x300, 0, 0, 3, 1);
        } else {
            tim_load_from_archive(0x20, 0xA, ((u8 *)D_803A6330)[chara[2]], 0x300, 0x300, 0, 0, 3, 1);
        }
        if (chara[3] == 0x21) {
            tim_load_from_archive(0x24, 0xB, D_803A6351[0], 0x380, 0x300, 0, 0, 4, 1);
        } else {
            tim_load_from_archive(0x20, 0xB, ((u8 *)D_803A6330)[chara[3]], 0x380, 0x300, 0, 0, 4, 1);
        }
#endif
        if (((s32 *)char_select)[0] == 0x21 && ((s32 *)char_select)[1] == ((s32 *)char_select)[0]) {
            tim_load_from_archive(0x24, 8, 7, 0, 0x200, 0, 0, 1, 1);
            tim_load_from_archive(0x24, 0xC, 8, 0x80, 0x200, 0, 0, 1, 1);
            tim_load_from_archive(0x24, 0xA, 0xB, 0x300, 0x300, 0, 0, 3, 1);
            tim_load_from_archive(0x24, 0xD, 9, 0x100, 0x200, 0, 0, 5, 0);
            tim_load_from_archive(0x24, 0xE, 0xA, 0x180, 0x200, 0, 0, 5, 0);
        }
        {
            s32 *chk = (s32 *)char_select;

            if (chk[2] == 0x21 && chk[3] == chk[2]) {
                tim_load_from_archive(0x24, 9, 7, 0, 0x200, 0, 0, 2, 1);
                tim_load_from_archive(0x24, 0xC, 8, 0x80, 0x200, 0, 0, 2, 1);
                tim_load_from_archive(0x24, 0xB, 0xB, 0x380, 0x300, 0, 0, 4, 1);
                tim_load_from_archive(0x24, 0xD, 9, 0x100, 0x200, 0, 0, 5, 0);
                tim_load_from_archive(0x24, 0xE, 0xA, 0x180, 0x200, 0, 0, 5, 0);
            }
        }
        tim_load_from_archive(0x20, 0xF, 0x32, 0x300, 0x200, 0, 0, 6, 1);
        draw_lock_set(0);
        state = 1;
        ctx[2] = 8;
        ctx[0] = 3;
        break;
    case 3:
        state = 2;
        if (--ctx[2] <= 0) {
            state = 3;
            ctx[0] = 4;
        }
        break;
    case 4:
        state = 3;
        ctx[0] = 5;
        break;
    case 5:
        state = 0;
        done = 1;
        break;
    }
    vs_screen_draw(ctx, state, D_80243C90[0]);
    D_80243C90[0]++;
    return done;
}

/* Attract mode and rankings: functions 80132030-80135000 of the arcade program. */
#include "common.h"

void DecDCTvlc(void *bs, u32 *buf);
void DecDCTin(u32 *buf, s32 mode);
void DecDCTout(s32 out, s32 size);

#ifndef PORT_PS1
/* Decode one MDEC frame (VLC into a w*h stack buffer, then DecDCTin/DecDCTout). */
s32 mdec_decode_frame(s32 w, s32 h, void *bs, s32 out)
{
    s32 n;

    n = w * h;
    {
        u32 buf[n];

        DecDCTvlc(bs, buf);
        DecDCTin(buf, 1);
        DecDCTout(out, n * 3 / 4);
    }
    return 1;
}
#endif

typedef struct {
    u32 a;
    u32 b;
} __attribute__((packed)) P8;

void DecDCTReset(s32);
s32 mdec_movie_file_get(u32);
s32 archive_file_count(u32 n);
void ClearImage2(void *, s32, s32, s32);
void DrawSync(s32);
void display_mode_set(s32 arg0);

s32 mdec_movie_start(s32 arg0)
{
    P8 rect;
    s32 r;
    u32 t;

#ifdef PORT_PS1
    (void)t;
    r = movie_start(arg0);              /* 0: attract_title_update goes on at once */
#else
    DecDCTReset(0);
    D_80243908 = 0;
    t = mdec_movie_file_get(arg0);
    D_8024390C = t;
    r = archive_file_count(t);
#endif
#ifdef PORT_PS1
    *(P8 *) &rect = *(P8 *) D_80243118; /* both buffers */
#else
    *(P8 *) &rect = *(P8 *) D_8024314C;
#endif
    ClearImage2(&rect, 0, 0, 0);
    DrawSync(0);
    display_mode_set(6);
    return r;
}

s32 mdec_movie_next_frame_decode(s32 arg0, s32 arg1, s32 arg2);
void DecDCToutSync(s32);
void LoadImage2(u16 *rect, s32 p);
void DrawSync(s32);

/* Decode the next movie frame, then upload it to VRAM in 16 strips of 24x228. */
s32 mdec_frame_upload(void)
{
    u16 rect[4];
    s32 ok;
    s32 off;
    s32 i;
    s32 half;

    D_80243148 |= 1;
#ifdef PORT_PS1
    (void)rect;
    (void)off;
    (void)i;
    (void)half;
    ok = movie_frame();
#else
    ok = mdec_movie_next_frame_decode(0x100, 0xF0, D_8024313C);
    DecDCToutSync(0);
    if (ok != 0) {
        i = 0;
        off = 0;
        rect[2] = 0x18;
        rect[0] = 0;
        rect[3] = 0xE4;
        half = ot_active_buffer & 1;
        rect[1] = half * 0xF0 + 0x20A;
        for (i = 0; i < 0x10; i++) {
            LoadImage2(rect, D_8024313C + off + 0x1E0);
            rect[0] += 0x18;
            off += 0x2D00;
        }
        DrawSync(0);
    }
#endif
    return ok;
}

#ifndef PORT_PS1
s32 archive_file_load(u32 dest, u32 archive, s32 idx);
s32 mdec_decode_frame(s32, s32, void *, s32);

s32 mdec_movie_next_frame_decode(s32 arg0, s32 arg1, s32 arg2)
{
    u8 buf[0x10000];
    s32 t;
    s32 ok;

    archive_file_load((u32) buf, D_8024390C, D_80243908);
    ok = mdec_decode_frame(arg0, arg1, buf, arg2);
    t = D_80243908;
    t += 1;
    D_80243908 = t;
    return ok;
}

s32 mdec_movie_file_get(u32 arg0)
{
    if (arg0 >= 2U) {
        return 0;
    }
    return *(s32 *) ((arg0 * 4) + (u32) &D_80243140);
}
#endif

s32 text_width(u8 *, s32, s32);
s32 text_glyph_draw(u8 *, s32, s32, s32, s32);
s32 draw_text_scaled(s32, s32, s32, s32, s32, s32);

extern u8 D_80243154_arr[] ALIAS("D_80243154");

/* Draw rank + 1 (99 when it is above 100) right-aligned, followed by its ordinal suffix (st, nd, rd, th). */
void rank_number_draw(s32 rank, s32 x, s32 y, s32 attr)
{
    s32 n;
    u8 *fmt;

    n = rank;
    n = n + 1;
    if (n >= 0x65) {
        n = 0x63;
    }
    if (n < 0xA) {
        x -= 0x14;
    }
    fmt = D_80243154_arr;
    text_glyph_draw(fmt, x - text_width(fmt, n & 0xFF, 0x28), y, attr, n);
    switch (n) {
    case 1:
        draw_text_scaled((s32)D_80243158, x, y + 0x14, attr, 0, 0x14);
        break;
    case 2:
        draw_text_scaled((s32)D_8024315C, x, y + 0x14, attr, 0, 0x14);
        break;
    case 3:
        draw_text_scaled((s32)D_80243160, x, y + 0x14, attr, 0, 0x14);
        break;
    case 21:
        draw_text_scaled((s32)D_80243158, x, y + 0x14, attr, 0, 0x14);
        break;
    case 22:
        draw_text_scaled((s32)D_8024315C, x, y + 0x14, attr, 0, 0x14);
        break;
    case 23:
        draw_text_scaled((s32)D_80243160, x, y + 0x14, attr, 0, 0x14);
        break;
    case 31:
        draw_text_scaled((s32)D_80243158, x, y + 0x14, attr, 0, 0x14);
        break;
    case 32:
        draw_text_scaled((s32)D_8024315C, x, y + 0x14, attr, 0, 0x14);
        break;
    case 33:
        draw_text_scaled((s32)D_80243160, x, y + 0x14, attr, 0, 0x14);
        break;
    default:
        draw_text_scaled((s32)D_80243164, x, y + 0x14, attr, 0, 0x14);
        break;
    }
}

s32 draw_text_scaled(s32, s32, s32, s32, s32, s32);

extern u8 D_80243168_arr[] ALIAS("D_80243168");

/* Draw a time given in frames as minutes, seconds and hundredths (clamped to 99:59.99). */
void rank_time_draw(s32 t, s32 x, s32 y, s32 attr)
{
    s32 frames;
    s32 sec;
    s32 cs;
    s32 h;
    s32 yu;
    u8 *num;

    if (t > 359999) {
        t = 359999;
    }
    {
        s32 q = t / 60;

        frames = t - q * 60;
        t = q;
    }
    sec = t % 60;
    t = t / 60;
    cs = frames * 100 / 60;
    num = D_80243168_arr;
    h = 0x14;
    draw_text_scaled((s32)num, x, y, attr, t, h);
    yu = y - 4;
    draw_text_scaled((s32)D_8024316C, x + 0x24, yu, attr, t, h);
    draw_text_scaled((s32)num, x + 0x2C, y, attr, sec, h);
    draw_text_scaled((s32)D_80243170, x + 0x53, yu, attr, t, h);
    draw_text_scaled((s32)num, x + 0x5E, y, attr, cs, h);
}

s32 text_width(u8 *, s32, s32);
s32 draw_text_scaled(s32, s32, s32, s32, s32, s32);

extern u8 D_80243168_arr[] ALIAS("D_80243168");
extern u8 D_8024316C_arr[] ALIAS("D_8024316C");
extern u8 D_80243170_arr[] ALIAS("D_80243170");

/* Draw a time given in frames (minutes, seconds, hundredths) centred on x. */
void champion_time_draw(s32 t, s32 x, s32 y, s32 attr)
{
    s32 frames;
    s32 sec;
    s32 cs;
    s32 w;
    s32 h;
    s32 m8;
    u8 *num;
    u8 *colon;
    u8 *dot;
    s32 yu;

    if (t > 359999) {
        t = 359999;
    }
    {
        s32 q = t / 60;

        frames = t - q * 60;
        t = q;
    }
    cs = frames * 100 / 60;
    sec = t % 60;
    t = t / 60;
    num = D_80243168_arr;
    m8 = t & 0xFF;
    w = text_width(num, m8, 0x28) + 2;
    colon = D_8024316C_arr;
    w += text_width(colon, m8, 0x28);
    w += text_width(num, sec & 0xFF, 0x28);
    w += 2;
    dot = D_80243170_arr;
    w += text_width(dot, m8, 0x28);
    w += text_width(num, cs & 0xFF, 0x28);
    x -= w / 2;
    h = 0x28;
    x += draw_text_scaled((s32)num, x, y, attr, t, h);
    yu = y - 4;
    x += draw_text_scaled((s32)colon, x + 2, yu, attr, t, h);
    x += draw_text_scaled((s32)num, x, y, attr, sec, h);
    x += draw_text_scaled((s32)dot, x + 2, yu, attr, t, h);
    draw_text_scaled((s32)num, x, y, attr, cs, h);
}

void *add_quad_prim(u32 *ot, void *p, s32 xy0, s32 xy1, s32 xy2, s32 xy3, u32 uv0, u32 uv1, u32 uv2, u32 uv3);
void *ot_packet5_add(s32 *arg0, void *arg1, s32 arg2, u32 arg3, u32 arg4, u32 arg5, u32 arg6);
u8 *prim_drawmode_link(u32 *ot, u32 *prim, s32 tp);

/* Draw a horizontal gauge (value 0-1000 -> 0-170 px, growing left from x) with its shadow, colours from the 20-byte
   table D_8001F2A8. */
void rank_gauge_draw(s32 kind, s32 val, s32 x, s32 y)
{
    u32 *ot;
    s16 w;
    s32 *col;
    s32 x0;
    u32 tl;
    u32 tr;
    u32 bl;
    u32 br;
    u32 shtl;
    s32 shy;
    void *p;
    s32 ca;
    s32 cb;

    ot = (u32 *)(ui_ot + 4);
    p = (void *)D_80243550;
    if (val > 1000) {
        val = 1000;
    }
    w = val * 170 / 1000;
    if (w != 0) {
        {
            u32 tbl = (u32)D_8001F2A8;

            col = (s32 *)(kind * 20 + tbl);
        }
        ca = col[1];
        cb = col[2];
        x0 = x - w;
        tl = (x0 & 0xFFFF) | (y << 16);
        tr = (x & 0xFFFF) | (y << 16);
        bl = (x0 & 0xFFFF) | ((y + 0x18) << 16);
        br = (x & 0xFFFF) | ((y + 0x18) << 16);
        p = add_quad_prim(ot, p, ca | 0x38000000, cb, ca, cb, tl, tr, bl, br);
        shy = (y - 8) << 16;
        shtl = ((x0 - 8) & 0xFFFF) | shy;
        ca = col[0];
        p = ot_packet5_add((s32 *)ot, p, ca | 0x28000000, shtl, tl, ((x0 - 8) & 0xFFFF) | ((y + 0x10) << 16), bl);
        ca = col[3];
        cb = col[4];
        p = add_quad_prim(ot, p, ca | 0x38000000, cb, ca, cb, shtl, ((x - 8) & 0xFFFF) | shy, tl, tr);
        D_80243550 = (s32)prim_drawmode_link(ot, p, 0);
    }
}

typedef struct {
    u16 u;
    u16 v;
    u16 w;
    u16 h;
    u16 pad8[2];
    u16 tpage;
    u16 padE[2];
    u16 clut;
} Spr_80132A1C;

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
} Poly_80132A1C;

void SetPolyFT4_maybe();
void AddPrim(void *ot, void *p);

/* Draw the two grey separator strips (sprites 5 and 6 of D_803A5388) under a ranking line. */
void rank_separator_draw(s32 y)
{
    Poly_80132A1C *p;
    Spr_80132A1C *tbl;
    Spr_80132A1C *s;
    s32 grey;
    s32 y_top;
    s32 y_bot;
    s32 y_top_sh;
    s32 y_bot_sh;

    p = (Poly_80132A1C *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    grey = 0x50;
    tbl = (Spr_80132A1C *)D_803A5388;
    s = &tbl[5];
    p->r0 = grey;
    p->g0 = grey;
    p->b0 = grey;
    p->tpage = s->tpage;
    p->clut = s->clut;
    p->u0 = s->u;
    p->v0 = s->v;
    p->u1 = s->u + s->w;
    p->v1 = s->v;
    p->u2 = s->u;
    p->v2 = s->v + s->h;
    p->u3 = s->u + s->w;
    p->v3 = s->v + s->h;
    y_top = y + 6;
    y_bot = y + 0x12;
    p->x0 = 0;
    p->x1 = 0xA0;
    p->x2 = 0;
    p->y0 = y_top >> D_802434F2;
    p->y1 = y_top >> D_802434F2;
    p->y2 = y_bot >> D_802434F2;
    p->x3 = 0xA0;
    p->y3 = y_bot >> D_802434F2;
    AddPrim((void *)ui_ot, p);

    p = (Poly_80132A1C *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    s = &tbl[6];
    p->r0 = grey;
    p->g0 = grey;
    p->b0 = grey;
    p->tpage = s->tpage;
    p->clut = s->clut;
    p->u0 = s->u;
    p->v0 = s->v;
    p->u1 = s->u + s->w;
    p->v1 = s->v;
    p->u2 = s->u;
    p->v2 = s->v + s->h;
    p->u3 = s->u + s->w;
    p->v3 = s->v + s->h;
    p->x0 = 0;
    p->x2 = 0;
    p->x1 = 0x200;
    y_top_sh = y_top >> D_802434F2;
    y_bot_sh = y_bot >> D_802434F2;
    p->y0 = y_top_sh;
    p->y1 = y_top_sh;
    p->y2 = y_bot_sh;
    p->x3 = 0x200;
    p->y3 = y_bot_sh;
    AddPrim((void *)ui_ot, p);
}

#ifdef PORT_PS1
#define RANK_ICON(c) (PORT_IS_GUEST(c) ? PORT_GUEST_SPRITES + (c) - PORT_CHAR_DRB : (c) + 7)
#else
#define RANK_ICON(c) ((c) + 7)
#endif

typedef struct {
    u16 u;
    u16 v;
    u16 w;
    u16 h;
    u16 pad8[2];
    u16 tpage;
    u16 padE[2];
    u16 clut;
} SprDef;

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

void SetPolyFT4_maybe(PolyFT4 *p);
void AddPrim(void *ot, void *p);

/* Draw the 14-pixel strip of a character name/icon (sprite 0x29/0x2A/0x2B of D_803A5388) as a PolyFT4. */
void rank_char_icon_draw(s32 chr, s32 x, s32 y)
{
    s32 spr;
    s32 v;
    PolyFT4 *p;
    SprDef *s;

#ifdef PORT_PS1
    if (PORT_IS_GUEST(chr)) {
        spr = PORT_GUEST_SPRITES + 2 + chr - PORT_CHAR_DRB;
        v = D_803A5388[spr].v;
    } else
#endif
    if (chr == 0x21) {
        spr = 0x2B;
        v = D_803A5388[0x2B].v + 0x1C;
    } else {
        spr = 0x29;
        if (chr < 0x12) {
            u32 tb = (u32)&D_803A5388[0x29].v;
            s32 a1 = chr * 14;

            v = a1 + *(u16 *)tb;
        } else {
            s32 a2;
            s32 b2;
            spr = 0x2A;
            {
                u32 tb = (u32)&D_803A5388[0x2A].v;

                b2 = (chr - 0x12) * 14;
                a2 = *(u16 *)tb;
            }
            v = a2 + b2;
        }
    }
    p = (PolyFT4 *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    p->r0 = 0x83;
    p->g0 = 0x83;
    p->b0 = 0x83;
    {
        u32 tbl = (u32)D_803A5388;

        s = (SprDef *)(spr * 0x14 + tbl);
    }
    p->tpage = s->tpage;
    p->clut = s->clut;
    p->u0 = s->u;
    p->v0 = v;
    p->u1 = s->u + s->w;
    p->v1 = v;
    p->u2 = s->u;
    p->v2 = v + 14;
    p->u3 = s->u + s->w;
    p->v3 = v + 14;
    p->x0 = x + 0xA2;
    p->y0 = (y - 0x38) >> D_802434F2;
    p->x1 = x + (s->w + 0xA2);
    p->y1 = (y - 0x38) >> D_802434F2;
    p->x2 = x + 0xA2;
    p->y2 = (y - 0x2A) >> D_802434F2;
    p->x3 = x + (s->w + 0xA2);
    p->y3 = (y - 0x2A) >> D_802434F2;
    AddPrim((void *)ui_ot, p);
}

typedef struct {
    u16 u;
    u16 v;
    u16 pad4[2];
    u16 w;
    u16 h;
    u16 tpage;
    u16 padE[2];
    u16 clut;
} SprPart_80132E28;

typedef struct {
    u32 tag;
    u32 mode;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u16 w, h;
} TSprt_80132E28;

typedef struct {
    s16 x, y, w, h;
} Rect_80132E28;

typedef struct {
    u8 pad[4];
    u16 n;
} Cnt_80132E28;

void AddPrim(void *ot, void *p);
void rank_char_icon_draw(s32 chr, s32 x, s32 y);
s32 text_width(u8 *, s32, s32);
void draw_flat_rect_tpage(void *, void *, s32);
void rank_number_draw(s32 rank, s32 x, s32 y, s32 attr);
void rank_time_draw(s32 t, s32 x, s32 y, s32 attr);
s32 text_glyph_draw(u8 *, s32, s32, s32, s32);
void rank_separator_draw(s32 y);
void draw_flat_quad_tpage(s16 x, s16 y, s32 a2, s16 a3, s32 a4, s32 a5);
s32 draw_text_scaled(s32, s32, s32, s32, s32, s32);

extern u16 D_8030475C_arr[] ALIAS("D_8030475C");

/* Draw one ranking line with both character portraits, names, time and the blinking cursor. */
void rank_entry_draw_full(s32 rank, s32 idx, u8 *ent, s32 x, s32 y0, s32 flag)
{
    s32 y = y0;
    TSprt_80132E28 *p;
    SprPart_80132E28 *s;
    s32 c1;
    s32 c2;
    s32 i;
    s32 w;
    Rect_80132E28 rect;
    u8 col[4];
    u8 ch[2];
    u32 tbl;
    u32 dm;
    u8 *cnt;
    u32 tag;
    s32 code;
    s32 tx;
    s32 ty;
    s32 d914;
    RankBoard *rk;
    s32 ph;
    s32 v;
    SprPart_80132E28 *s2;
    s32 q;

    if ((u32)y < 0x23E) {
        dm = 0xE1000200;
        tag = 0x05000000;
        code = 0x64;
        tbl = (u32)D_803A5388;
        c1 = ent[4];
        q = D_80243550;
        c2 = ent[5];
        p = (TSprt_80132E28 *)q;
        D_80243550 = (s32)(p + 1);
        p->tag = tag;
        p->code = code;
        s = (SprPart_80132E28 *)(RANK_ICON(c1) * 0x14 + tbl);
        {
            u32 tp = s->tpage;

            p->r0 = 0x80;
            p->g0 = 0x80;
            p->b0 = 0x80;
            p->mode = tp | dm;
        }
        p->clut = s->clut;
        p->u0 = s->u;
        p->v0 = s->v;
        p->w = s->w;
        p->h = s->h;
        p->x0 = x + 0x73;
        p->y0 = (s32)(y - 0x52) >> D_802434F2;
        AddPrim((void *)ui_ot, p);
        p = (TSprt_80132E28 *)D_80243550;
        D_80243550 = (s32)(p + 1);
        p->tag = tag;
        p->code = code;
        s2 = (SprPart_80132E28 *)(RANK_ICON(c2) * 0x14 + tbl);
        s = s2;
        {
            u32 tp = s->tpage;

            p->r0 = 0x80;
            p->g0 = 0x80;
            p->b0 = 0x80;
            p->mode = tp | dm;
        }
        p->clut = s->clut;
        p->u0 = s->u;
        p->v0 = s->v;
        p->w = s->w;
        p->h = s->h;
        p->x0 = x + 0x9B;
        p->y0 = (s32)(y - 0x40) >> D_802434F2;
        AddPrim((void *)ui_ot, p);
        rank_char_icon_draw(c1, x, y - 0x18);
        rank_char_icon_draw(c2, x + 0x28, y - 6);
        if (flag == 1 && ((Cnt_80132E28 *)D_80304758)->n < 3) {
            w = 0;
            for (i = 0; i < ((Cnt_80132E28 *)D_80304758)->n; i++) {
                ch[0] = (ent + i)[6];
                ch[1] = 0;
                w += text_width(ch, 0, 0x28);
            }
            {
                s32 t = w + 0x186;

                rect.x = x + t;
            }
            rect.y = y - 0xE;
            rect.w = 0x26;
            rect.h = 4;
            rk = (RankBoard *)D_802FDE58;
            ph = rk->pulse;
            col[0] = 0xFF;
            col[1] = ph * 2 + 1;
            col[2] = ph * 2 + 1;
            if ((u32)(ph - 5) >= 0x6C) {
                rk->pulse_dir = ~rk->pulse_dir;
            }
            rk->pulse = ph + rk->pulse_dir * 5;
            draw_flat_rect_tpage(&rect, col, 1);
            rank_number_draw(rank, x + 0x52, y - 0x36, 0xD);
            rank_time_draw(*(s32 *)ent, x + 0xF0, y - 0x22, 0xD);
            text_glyph_draw(ent + 6, x + 0x186, y - 0x36, 0xD, 0);
        } else {
            rank_number_draw(rank, x + 0x52, y - 0x36, 0x10);
            rank_time_draw(*(s32 *)ent, x + 0xF0, y - 0x22, 0xB);
            text_glyph_draw(ent + 6, x + 0x186, y - 0x36, 0x10, 0);
        }
        rank_separator_draw(y - 0xE);
        if (flag == 1 && D_8030475C_arr[0] < 3) {
            draw_flat_quad_tpage(x, y - *(u16 *)D_80243914 - 4, 0x200, *(u16 *)D_80243914, 0x90, 0);
            v = D_802FE0C8[0];
            tx = x + 0x17C;
            d914 = y - *(s32 *)D_80243914;
            ty = d914 + 4;
            if (v != 0) {
                v = (v + 0x3B) / 60;
            }
            draw_text_scaled((s32)D_80243154, tx, ty, 0, v, 0x14);
        }
    }
}

typedef struct {
    u16 u;
    u16 v;
    u16 pad4[2];
    u16 w;
    u16 h;
    u16 tpage;
    u16 padE[2];
    u16 clut;
} SprPart_80133278;

typedef struct {
    u32 tag;
    u32 mode;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u16 w, h;
} TSprt_80133278;

typedef struct {
    s16 x, y, w, h;
} Rect_80133278;

typedef struct {
    u8 pad[4];
    u16 n;
} Cnt_80133278;

void AddPrim(void *ot, void *p);
void rank_char_icon_draw(s32 chr, s32 x, s32 y);
s32 text_width(u8 *, s32, s32);
void draw_flat_rect_tpage(void *, void *, s32);
void rank_number_draw(s32 rank, s32 x, s32 y, s32 attr);
s32 draw_text_scaled(s32, s32, s32, s32, s32, s32);
s32 text_glyph_draw(u8 *, s32, s32, s32, s32);
void draw_flat_quad_tpage(s16 x, s16 y, s32 a2, s16 a3, s32 a4, s32 a5);
void rank_separator_draw(s32 y);

extern char D_80243174_k[4] ALIAS("D_80243174");
extern char D_8024317C_k[4] ALIAS("D_8024317C");

/* Draw one line of the wins ranking (portraits, names, win count, cursor). */
void rank_wins_entry_draw(s32 rank, u8 *ent, s32 x, s32 y, s32 flag)
{
    TSprt_80133278 *p;
    s32 c1;
    s32 c2;
    s32 i;
    s32 w;
    Rect_80133278 rect;
    u8 col[4];
    u8 ch[2];
    u32 tbl;
    u32 dm;
    u32 tag;
    s32 code;
    s32 tx;
    s32 ty;
    s32 d914;
    RankBoard *rk;
    s32 ph;
    s32 v;
    s32 q;
    s32 n;
    s32 yy;
    s8 *sel;
    u32 dm2;
    s32 nx;
    s32 ny;

    if ((u32)y < 0x23E) {
        n = FIELD(ent, u16, 2);
        if (n >= 1000) {
            n = 999;
        }
        dm = 0xE1000200;
        tag = 0x05000000;
        code = 0x64;
        tbl = (u32)D_803A5388;
        q = D_80243550;
        c1 = ent[0];
        c2 = ent[1];
        p = (TSprt_80133278 *)q;
        D_80243550 = (s32)(p + 1);
        p->tag = tag;
        p->code = code;
        {
            SprPart_80133278 *sq = (SprPart_80133278 *)(RANK_ICON(c1) * 0x14 + tbl);

            {
                u32 tp = sq->tpage;

                p->r0 = 0x80;
                p->g0 = 0x80;
                p->b0 = 0x80;
                p->mode = tp | dm;
            }
            p->clut = sq->clut;
            p->u0 = sq->u;
            p->v0 = sq->v;
            p->w = sq->w;
            p->h = sq->h;
            p->x0 = x + 0x73;
            p->y0 = (s32)(y - 0x52) >> D_802434F2;
        }
        AddPrim((void *)ui_ot, p);
        p = (TSprt_80133278 *)D_80243550;
        D_80243550 = (s32)(p + 1);
        p->tag = tag;
        p->code = code;
        {
            SprPart_80133278 *sq = (SprPart_80133278 *)(RANK_ICON(c2) * 0x14 + tbl);

            {
                u32 tp = sq->tpage;

                p->r0 = 0x80;
                p->g0 = 0x80;
                p->b0 = 0x80;
                p->mode = tp | dm;
            }
            p->clut = sq->clut;
            p->u0 = sq->u;
            p->v0 = sq->v;
            p->w = sq->w;
            p->h = sq->h;
            p->x0 = x + 0x9B;
            p->y0 = (s32)(y - 0x40) >> D_802434F2;
        }
        AddPrim((void *)ui_ot, p);
        rank_char_icon_draw(c1, x, y - 0x18);
        rank_char_icon_draw(c2, x + 0x28, y - 6);
        if (flag == 1 && ((Cnt_80133278 *)D_80304758)->n < 3) {
            w = 0;
            for (i = 0; i < ((Cnt_80133278 *)D_80304758)->n; i++) {
                ch[0] = (ent + i)[4];
                ch[1] = 0;
                w += text_width(ch, 0, 0x28);
            }
            {
                s32 t = w + 0x186;

                rect.x = x + t;
            }
            rect.y = y - 0xE;
            rect.w = 0x26;
            rect.h = 4;
            rk = (RankBoard *)D_802FDE58;
            ph = rk->pulse;
            col[0] = 0xFF;
            col[1] = ph * 2 + 1;
            col[2] = ph * 2 + 1;
            if ((u32)(ph - 0x10) >= 0x61) {
                rk->pulse_dir = ~rk->pulse_dir;
            }
            rk->pulse = ph + rk->pulse_dir * 5;
            draw_flat_rect_tpage(&rect, col, 1);
            rank_number_draw(rank, x + 0x52, y - 0x36, 0xD);
            yy = y - 0x22;
            ny = y - 0x35;
            nx = x + 0xDC;
            if (n >= 100) {
                draw_text_scaled((s32)D_80243154, nx + draw_text_scaled((s32)D_80243174, nx, yy, 0xD, 0, 0x14), ny, 0xD, n, 0x28);
            } else {
                draw_text_scaled((s32)D_80243154, nx + draw_text_scaled((s32)D_8024317C, nx, yy, 0xD, 0, 0x14), ny, 0xD, n, 0x28);
            }
            text_glyph_draw(ent + 4, x + 0x186, y - 0x36, 0xD, 0);
            draw_flat_quad_tpage(x, y - *(u16 *)D_80243914 - 4, 0x200, *(u16 *)D_80243914, 0x90, 0);
            v = D_802FE0C8[0];
            tx = x + 0x17C;
            d914 = y - *(s32 *)D_80243914;
            ty = d914 + 4;
            if (v != 0) {
                v = (v + 0x3B) / 60;
            }
            draw_text_scaled((s32)D_80243154, tx, ty, 0, v, 0x14);
        } else {
            rank_number_draw(rank, x + 0x52, y - 0x36, 0x12);
            yy = y - 0x22;
            ny = y - 0x35;
            nx = x + 0xDC;
            if (n >= 100) {
                draw_text_scaled((s32)D_80243154, nx + draw_text_scaled((s32)D_80243174, nx, yy, 0xE, 0, 0x14), ny, 0xD, n, 0x28);
            } else {
                draw_text_scaled((s32)D_80243154, nx + draw_text_scaled((s32)D_8024317C, nx, yy, 0xE, 0, 0x14), ny, 0xE, n, 0x28);
            }
            text_glyph_draw(ent + 4, x + 0x186, y - 0x36, 0x12, 0);
            if (ent[8] == 1) {
                TSprt_80133278 *pl;
                SprPart_80133278 *sl;

                dm2 = 0xE1000200;
                pl = (TSprt_80133278 *)D_80243550;
                D_80243550 = (s32)(pl + 1);
                pl->tag = 0x05000000;
                pl->code = 0x64;
                sl = (SprPart_80133278 *)D_803A5388;
                {
                    u32 tp = sl->tpage;

                    pl->r0 = 0x80;
                    pl->g0 = 0x80;
                    pl->b0 = 0x80;
                    pl->mode = tp | dm2;
                }
                pl->clut = sl->clut;
                pl->u0 = sl->u;
                pl->v0 = sl->v;
                pl->w = sl->w;
                pl->h = sl->h;
                pl->x0 = x + 0x17C;
                pl->y0 = (s32)(y - 0x54) >> D_802434F2;
                AddPrim((void *)ui_ot, pl);
            }
        }
        rank_separator_draw(y - 0xE);
    }
}

typedef struct {
    u16 u;
    u16 v;
    u16 pad4[2];
    u16 w;
    u16 h;
    u16 tpage;
    u16 padE[2];
    u16 clut;
} SprPart_80133880;

typedef struct {
    u32 tag;
    u32 mode;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u16 w, h;
} TSprt_80133880;

void rank_number_draw(s32 rank, s32 x, s32 y, s32 attr);
void AddPrim(void *ot, void *p);
void rank_char_icon_draw(s32 chr, s32 x, s32 y);
s32 draw_text_scaled(s32, s32, s32, s32, s32, s32);
s32 text_width(u8 *, s32, s32);
s32 text_glyph_draw(u8 *, s32, s32, s32, s32);
void rank_gauge_draw(s32 kind, s32 val, s32 x, s32 y);
void rank_separator_draw(s32 y);

extern u8 D_80243154_arr[] ALIAS("D_80243154");

/* Draw one ranking line (rank, character icon and name, score with its decimal, ratio gauge). */
void rank_entry_draw(s32 rank, s32 chr, s32 a, s32 b, s32 c, s32 x, u32 y)
{
    s32 ratio;
    s32 score;
    TSprt_80133880 *p;
    SprPart_80133880 *s;
    s32 sc;
    s32 ty;
    s32 tx;
    u32 tens;
    s32 units;
    s32 w;
    s32 prod;
    u8 *fmt;
    s32 h;
    u32 dm;

    if (y < 0x230) {
        ratio = 0;
        if (b == 0) {
            score = 0;
        } else {
            prod = a * c;
            score = prod >> 6;
            ratio = (prod * 1000 / b) >> 6;
        }
        rank_number_draw(rank, x + 0x52, y - 0x36, 0x11);
        dm = 0xE1000200;
        p = (TSprt_80133880 *)D_80243550;
        D_80243550 = (s32)(p + 1);
        p->tag = 0x05000000;
        p->code = 0x64;
        {
            u32 tbl = (u32)D_803A5388;

            s = (SprPart_80133880 *)(RANK_ICON(chr) * 0x14 + tbl);
        }
        {
            u32 tp = s->tpage;

            p->r0 = 0x80;
            p->g0 = 0x80;
            p->b0 = 0x80;
            p->mode = tp | dm;
        }
        p->clut = s->clut;
        p->u0 = s->u;
        p->v0 = s->v;
        p->w = s->w;
        p->h = s->h;
        p->x0 = x + 0x73;
        p->y0 = (s32)(y - 0x40) >> D_802434F2;
        AddPrim((void *)ui_ot, p);
        rank_char_icon_draw(chr, x, y);
        sc = score;
        do { ty = y - 0x32; } while (0);
        if (sc >= 1000) {
            sc = 999;
        }
        tx = x + 0x1B8;
        tens = sc / 10;
        units = sc % 10;
        draw_text_scaled((s32)D_80243184, x + 0x1DC, y - 0x1C, 0x11, 0, 0x14);
        if (tens / 10 != 0) {
            w = text_width(D_80243154, (tens / 10) & 0xFF, 0x28);
        } else {
            w = 0;
        }
        fmt = D_80243154_arr;
        text_glyph_draw(fmt, tx - w - 0x1E, ty, 0x11, tens);
        h = 0x14;
        {
            s32 ty2 = ty + 0x14;

            draw_text_scaled((s32)fmt, tx + draw_text_scaled((s32)D_80243188, tx, ty2, 0x11, 0, h), ty2, 0x11, units, h);
        }
        rank_gauge_draw(chr, ratio, x + 0x168, y - 0x22);
        rank_separator_draw(y - 0xE);
    }
}

typedef struct {
    s32 score;
    u8 pad[8];
} RankEnt;

void flag_array_copy(u8 *arg0, u8 *arg1);
s32 flag_array_count(u8 *arg0);
u8 flag_byte_get(s32 a, s32 b);
void sort_records_w1(s32 *keys, s32 n, s32 mode);

/* Collect the entries of one ranking that pass flag_byte_get, sort them by score into rk+0x278, return the rank of
   the current entry. */
s32 ranking_build_order(RankBoard *rk)
{
    u8 name[0x28];
    s32 keys[0x44];
    s32 *k;
    s32 i;
    u32 n;
    RankEnt *ent;

    ent = (RankEnt *)((u8 *)rk + 8);
    AS(s16, rk->hold_frames) = D_80243910 * 0x96;
    /* the original passes a 3rd argument to flag_array_copy */
    ((void (*)(u8 *, u8 *, s32))flag_array_copy)(D_802FE178, name, D_80243910);
    name[0x21] = 0;
    n = flag_array_count(name);
    rk->count = n;
    k = keys;
    i = 0;
    do {
        if (((s32 (*)(u8 *, s32))flag_byte_get)(name, i) != 0) {
            k[0] = i;
            k[1] = ent[i].score;
            k += 2;
        }
        i++;
    } while (i < 0x22);
    k = keys;
    sort_records_w1(k, n, 1);
    for (i = 0; i < n; i++) {
        rk->order[i] = *(u16 *)&k[i * 2];
    }
    for (i = 0; i < n; i++) {
        if ((u32)((u8 *)rk + (rk->order[i] * 12 + 8)) == (u32)rk->best_row) {
            return i;
        }
    }
    return -1;
}

void string_copy_end(u8 *arg0, u8 *arg1);
void sort_records_w1(s32 *keys, s32 n, s32 mode);

/* Sort the 10 ranking records (10 bytes each) by score through sort_records_w1, return the old index of cur. */
s32 ranking_sort_table(u8 *tbl, u8 *cur)
{
    u8 *base; /* cur in the first loop, then the copy */
    s32 found;
    s32 *k;
    s32 i;
    u8 *dst;
    u8 *src;
    s32 w;
    s32 keys[20];
    u8 tmp[100];

    base = cur;
    found = -1;
    k = keys;
    i = 0;
    dst = tmp;
    src = tbl;
    do {
        dst[0] = src[0];
        dst[1] = src[1];
        w = FIELD(src, u16, 2);
        FIELD(dst, u16, 2) = w;
        string_copy_end(dst + 4, src + 4);
        dst[8] = src[8];
        if (src == base) {
            found = i;
        }
        dst += 10;
        src += 10;
        k[0] = i;
        i += 1;
        k[1] = w;
        k += 2;
    } while (i < 10);
    sort_records_w1(keys, 10, 0);
    k = keys;
    i = 0;
    base = tmp;
    dst = tbl;
    do {
        w = k[0];
        src = base + ((w * 5) << 1);
        dst[0] = src[0];
        dst[1] = src[1];
        FIELD(dst, u16, 2) = FIELD(src, u16, 2);
        string_copy_end(dst + 4, src + 4);
        i += 1;
        k += 2;
        dst[8] = src[8];
        dst += 10;
    } while (i < 10);
    return found;
}

void flag_array_copy(u8 *arg0, u8 *arg1);
s32 flag_array_first_new_index(u8 *arg0, u8 *arg1);
s32 char_stat_games_sum(s32 n);
s32 flag_array_count(u8 *arg0);
u8 flag_byte_get(s32 a, s32 b);
u32 ratio_permille_get(u32 a0, u32 a1);
void sort_records_w1(s32 *keys, s32 n, s32 mode);

/* Build the overall ranking (every character's count, its share of the total, sorted order). */
void ranking_build_all(RankBoard *rk)
{
    u8 name[0x28];
    s32 keys[0x44];
    s32 *k;
    s32 i;
    s32 total;
    u32 n;
    s32 sel;
    s32 c;

    flag_array_copy(D_802FE178, name);
    sel = flag_array_first_new_index(D_802FE1C8, D_802FE178);
    if (sel != -1 && char_stat_games_sum(sel) != 0) {
        name[sel] = 1;
    }
    name[0x21] = 0;
    total = 0;
    for (i = 0; i < 0x22; i++) {
        total += char_stat_games_sum(i);
    }
    n = flag_array_count(name);
    rk->count = n;
    k = keys;
    for (i = 0; i < 0x22; i++) {
        if (((s32 (*)(u8 *, s32))flag_byte_get)(name, i) != 0) {
            k[0] = i;
            c = char_stat_games_sum(i);
            k[1] = c;
            k += 2;
            ((u16 *)((u8 *)rk + 0x2C4))[i] = ratio_permille_get(c, total);
        }
    }
    k = keys;
    sort_records_w1(k, n, 0);
    for (i = 0; i < n; i++) {
        ((u16 *)((u8 *)rk + 0x278))[i] = *(u16 *)&k[i * 2];
    }
    AS(s16, rk->hold_frames) = D_80243910 * 130;
    rk->unk_308 = *(u16 *)((u32)(u8 *)rk + (keys[0] << 1) + 0x2C4);
}

void rank_entry_draw_full(s32 i, s32 idx, u8 *ent, s32 a3, s32 y, s32 a5);
void rank_wins_entry_draw(s32 i, u8 *ent, s32 a2, s32 y, s32 a4);
void rank_entry_draw(s32 rank, s32 chr, s32 a, s32 b, s32 c, s32 x, u32 y);

/* Draw every line of the ranking table D_802FDE58 in the given layout (0, 1 or 2), lines 0x5E apart. */
void rank_list_draw(s32 mode)
{
    s32 i;
    u16 idx;
    s32 c;
    s32 pad[2];

    switch (mode) {
    case 0: {
        RankBoard *rk = (RankBoard *)D_802FDE58;

        for (i = 0; i < rk->count; i++) {
            idx = ((u16 *)((u8 *)rk + 0x278))[i];
            rank_entry_draw_full(i, idx, (u8 *)rk + (idx * 12 + 8), 0, rk->list_y + i * 0x5E, 0);
        }
        break;
    }
    case 1: {
        RankBoard *rk = (RankBoard *)D_802FDE58;

        for (i = 0; i < rk->count; i++) {
            idx = ((u16 *)((u8 *)rk + 0x278))[i];
            rank_wins_entry_draw(i, (u8 *)rk + (idx * 10 + 0x1A0), 0, rk->list_y + i * 0x5E, 0);
        }
        break;
    }
    case 2: {
        RankBoard *rk = (RankBoard *)D_802FDE58;

        for (i = 0; i < rk->count; i++) {
            s32 k = ((u16 *)((u8 *)rk + 0x278))[i];
            s32 a = *(u16 *)((u32)(u8 *)rk + (k << 1) + 0x2C4);

            if (i < rk->visible_count) {
                c = 0;
            } else {
                c = rk->row_alpha;
            }
            /* called with an 8th argument (0) */
            ((void (*)(s32, s32, s32, s32, s32, s32, s32, s32))rank_entry_draw)(i, k,
                a, rk->unk_308, c, 0,
                rk->list_y + *(s32 *)D_80243914 * i, 0);
        }
        break;
    }
    }
}

typedef struct {
    u8 a, b;
} Pair_80134168;

typedef struct {
    Pair_80134168 p[0x22];
} Init44_80134168;

typedef struct {
    Pair_80134168 p[10];
} Init14_80134168;

typedef struct {
    u8 a;
    u8 b;
    s16 n;
    u8 name[4];
    u8 x8;
    u8 pad9;
} Top_80134168;

void flag_array_copy(u8 *arg0, u8 *arg1);
void text_entry_copy3(u8 *arg0, s32 arg1);
s32 ranking_sort_table(u8 *tbl, u8 *cur);
void eep_record1_save_set(void);

/* Reset the ranking tables to their defaults (times, default names) and sort them. */
void ranking_reset(void)
{
    Init44_80134168 chars;
    Init14_80134168 top;
    u8 name[0x28];
    RankBoard *rk;
    s32 i;
    u8 *nm;
    Top_80134168 *tp;
    Pair_80134168 *pr;
    s32 *tm; /* time field of each ranking entry */
    s32 a, b, nine;

    rk = (RankBoard *)D_802FDE58;
    chars = *(Init44_80134168 *)D_8001F550;
    top = *(Init14_80134168 *)D_8001F594;
    flag_array_copy(D_8001EBD4, name);
    tm = (s32 *)((u8 *)rk + 8);
    for (i = 0; i < 0x22; i++) {
        *tm = 0x57030;
        nm = (u8 *)(i * 12 + 0xE + (s32)rk);
        nm[-2] = i;
        nm[-1] = chars.p[i].b;
        text_entry_copy3(nm, i);
        tm += 3;
    }
    tp = (Top_80134168 *)((u8 *)rk + 0x1A0);
    for (i = 0, nine = 9, pr = top.p; i < 10; pr++, i++, tp++) {
        a = pr->a;
        b = pr->b;
        nm = (u8 *)(i * 10 + 0x1A8 + (s32)rk);
        tp->a = a;
        nm[-7] = b;
        *(s16 *)(nm - 6) = ((nine - i) >> 1) + 1;
        text_entry_copy3(tp->name, a);
        *nm = 0;
    }
    ranking_sort_table((u8 *)rk + 0x1A0, 0);
    eep_record1_save_set();
}

void h8_slots_send_state1(void);
s32 start_press_check(void);
s32 name_entry(u8 *, s32);
void string_copy_end(u8 *arg0, u8 *arg1);
void ranking_name_entry_nop(void);
void eep_record1_save_set(void);
s32 ranking_build_order(RankBoard *rk);
s32 ranking_sort_table(u8 *tbl, u8 *cur);
void ranking_build_all(RankBoard *rk);
void name_entry_init(void *arg0, s16 arg1, s16 arg2, s16 arg3);
void ranking_state0_nop(void);
void sound_stop_all(s32 arg0);
void sound_slot_release(s32);
void sound_slot_play(s32, s32);
void draw_lock_set(s32 a0);
void tim_load_archive_all(s32, s32);
void ui_images_load(void);
void text_glyph_table_init(void);
void ui_sprite1_image_load_maybe(void);
void ranking_stage_next_load(void);
void ranking_screen_images_load(void);
void ranking_banner_images_load(s32);
u32 *fade_draw(u32 *ot, u32 *p, s32 n);
void sound_slot_stop(s32, s32);
void scene_set_via_logo(s8 arg0);
void *add_quad_prim4(s32 *arg0, void *arg1, s32 arg2, u32 arg3, u32 arg4);
void draw_ranking_banner(void);
void rank_list_draw(s32 mode);
void rank_entry_draw_full(s32 i, s32 idx, u8 *ent, s32 a3, s32 y, s32 a5);
void rank_wins_entry_draw(s32 i, u8 *ent, s32 a2, s32 y, s32 a4);
void ranking_stage_draw(void);
#ifdef PORT_PS1
void ranks_scenery_load(void);      /* src/port/flat_floor.c */
#endif

/* Ranking screen state machine (mode choice, fade in, scrolling the list, name entry for a new record, fade out) and
   its drawing. */
s32 ranking_screen_update(void)
{
    RankBoard *rk;
    u8 *ne;
    s32 mode;
    s32 r;
    s32 i;
    s32 k;
    s32 r2;
    s32 r1;
    u8 *ne2;
    s32 st;
    s32 done;
    Player *pl;
    s32 cur;

    h8_slots_send_state1();
    rk = (RankBoard *)D_802FDE58;
    if (D_80243580[0] != 0 && start_press_check() != 0) {
        if (rk->flags != 0) {
            ne = D_80304758;
            name_entry(ne, 2);
            if (rk->flags & 1) {
                string_copy_end(*(u8 **)D_802FDE58 + 6, ne);
            }
            if (rk->flags & 2) {
                string_copy_end(rk->win_row + 4, ne);
            }
            ((void (*)(s32, s32, s32, u8 *))ranking_name_entry_nop)(1, FIELD(ne, u16, 0xE), FIELD(ne, u16, 0xA), ne);
            rk->flags = 0;
            eep_record1_save_set();
        }
        return 1;
    }
    switch (D_80243580[0]) {
    case 0:
        if (rk->flags == 0) {
            mode = rk->screen_mode;
            D_80243910 = 1;
            if (*(s32 *)p2_pad_held_maybe & 0x200) {
                mode = 0;
                D_80243910 = 3;
            } else if (*(s32 *)p2_pad_held_maybe & 0x100) {
                mode = 1;
                D_80243910 = 3;
            } else if (*(s32 *)p2_pad_held_maybe & 0x80) {
                mode = 2;
                D_80243910 = 3;
            }
            rk->screen_mode = mode;
            switch (mode) {
            case 0:
                ranking_build_order(rk);
                *(s32 *)D_80243914 = 0x5E;
                *(s32 *)D_80243918 = 4;
                *(s32 *)D_8024391C = 0xBE;
                break;
            case 1:
                r1 = ranking_sort_table((u8 *)rk + 0x1A0, rk->win_row);
                if (r1 != -1) {
                    rk->win_row = (u8 *)rk + (r1 * 10 + 0x1A0);
                }
                rk->count = 10;
                k = 9;
                {
                    u8 *o = (u8 *)rk + 0x12;

                    do {
                        FIELD(o, s16, 0x278) = k;
                        k--;
                        o -= 2;
                    } while (k >= 0);
                }
                *(s32 *)D_80243914 = 0x5E;
                *(s32 *)D_80243918 = 4;
                *(s32 *)D_8024391C = 0xBE;
                AS(s16, rk->hold_frames) = D_80243910 * 150;
                break;
            case 2:
                ranking_build_all(rk);
                *(s32 *)D_80243914 = 0x50;
                *(s32 *)D_80243918 = 5;
                *(s32 *)D_8024391C = 0x96;
                break;
            }
            rk->cursor_maybe = 0xFFFF;
            h8_slots_send_state1();
        } else {
            s32 one;

            rk->pulse = 0x40;
            one = 1;
            *(s32 *)D_80243914 = 0x5E;
            *(s32 *)D_80243918 = 4;
            rk->pulse_dir = one;
            *(s32 *)D_8024391C = 0xBE;
            if (rk->flags & one) {
                rk->screen_mode = 0;
                rk->cursor_maybe = ranking_build_order(rk);
            } else if (rk->flags & 2) {
                rk->screen_mode = 1;
                r2 = ranking_sort_table((u8 *)rk + 0x1A0, rk->win_row);
                if (r2 != -1) {
                    rk->win_row = (u8 *)rk + (r2 * 10 + 0x1A0);
                }
                rk->count = 10;
                k = 9;
                {
                    u8 *o = (u8 *)rk + 0x12;

                    do {
                        FIELD(o, s16, 0x278) = k;
                        k--;
                        o -= 2;
                    } while (k >= 0);
                }
                rk->cursor_maybe = r2;
                AS(s16, rk->hold_frames) = D_80243910 * 150;
            } else {
                rk->screen_mode = 2;
                rk->flags = 0;
                break;
            }
            name_entry_init(D_80304758, rk->who, rk->who_a, rk->who_a);
            ranking_state0_nop();
        }
        sound_stop_all(1);
        rk->timer = 0;
        rk->phase = 0;
        D_80243580[0] = 1;
        break;
    case 1:
        if (rk->flags != 0) {
            sound_slot_release(0);
            sound_slot_play(0x1F, 0);
        }
        D_80243580[0] = 2;
        break;
    case 2:
        draw_lock_set(1);
        tim_load_archive_all(2, 1);
        ui_images_load();
        text_glyph_table_init();
        ui_sprite1_image_load_maybe();
        i = 0;
        pl = players;
        for (; i < 2; i++) {
            pl->character = 0;
            pl->id_costume = 0;
            pl->table = 0;
            pl->charno = 0;
            pl++;
        }
        ranking_stage_next_load();
        ranking_screen_images_load();
        if (D_802434F2 == 0) {
            switch (rk->screen_mode) {
            case 0:
                ranking_banner_images_load(0x1C);
                break;
            case 1:
                ranking_banner_images_load(0x24);
                break;
            case 2:
                ranking_banner_images_load(0x20);
                break;
            }
        } else {
            switch (rk->screen_mode) {
            case 0:
                ranking_banner_images_load(0xC);
                break;
            case 1:
                ranking_banner_images_load(0x14);
                break;
            case 2:
                ranking_banner_images_load(0x10);
                break;
            }
        }
#ifdef PORT_PS1
        ranks_scenery_load();
#endif
        draw_lock_set(0);
        D_80243580[0] = 3;
        break;
    case 3:
        rk->phase = 1;
        state_timer_maybe = 0;
        D_80243580[0] = 4;
    case 4:
        D_80243550 = (s32)fade_draw((u32 *)(ui_ot + 0x1C), (u32 *)D_80243550, state_timer_maybe);
        state_timer_maybe += 8;
        if (state_timer_maybe >= 0x100) {
            if (rk->flags == 0) {
                D_80243580[0] = 5;
            } else {
                D_80243580[0] = 0xB;
            }
        }
        break;
    case 5:
        {
            s32 m;
            s32 n = rk->count;

            m = n % *(s32 *)D_80243918;

            rk->visible_count = n;
            if (m == 0) {
                m = *(s32 *)D_80243918;
            }
            st = *(volatile s32 *)((u8 *)rk + 0x2C0) * *(s32 *)D_80243914;
            rk->scroll_index = n - m;
            rk->phase = 2;
            D_80243580[0] = 6;
            rk->list_y = *(u16 *)D_8024391C - st;
        }
        break;
    case 6:
        AS(u16, rk->list_y_target) = *(u16 *)D_8024391C - rk->scroll_index * *(s32 *)D_80243914;
        rk->list_y += 0xC;
        if (rk->list_y >= rk->list_y_target) {
            AS(u16, rk->list_y) = AS(u16, rk->list_y_target);
            rk->timer = 0;
            rk->row_alpha = 0;
            D_80243580[0] = 7;
            rk->visible_count = rk->scroll_index;
        }
        break;
    case 7:
        if (rk->timer < 0x40) {
            rk->row_alpha = rk->timer;
        } else {
            rk->row_alpha = 0x40;
        }
        rk->timer += 1;
        if (rk->timer >= rk->hold_frames) {
            cur = rk->scroll_index;
            if (cur > 0) {
                D_80243580[0] = 6;
                rk->scroll_index = cur - *(s32 *)D_80243918;
            } else {
                state_timer_maybe = 0;
                D_80243580[0] = 8;
            }
        }
        break;
    case 8:
        state_timer_maybe += 1;
        if (state_timer_maybe >= 0x3C) {
            D_80243580[0] = 9;
        }
        break;
    case 9:
        state_timer_maybe = 0x100;
        D_80243580[0] = 0xA;
    case 10:
        D_80243550 = (s32)fade_draw((u32 *)(ui_ot + 0x1C), (u32 *)D_80243550, state_timer_maybe);
        state_timer_maybe -= 8;
        if (state_timer_maybe <= 0) {
            rk->phase = 0;
            D_80243580[0] = 0xF;
        }
        break;
    case 11:
        {
            s32 st2;

            cur = rk->cursor_maybe;
            done = rk->count;

            if (cur < 2) {
                rk->scroll_index = 0;
                rk->unk_30A = cur;
            } else if (done - 3 < cur) {
                rk->scroll_index = done - *(s32 *)D_80243918;
                rk->unk_30A = *(u16 *)D_80243918 - (done - cur);
            } else {
                rk->scroll_index = cur - 2;
                rk->unk_30A = 2;
            }
            st2 = rk->count * *(s32 *)D_80243914;
            rk->visible_count = 0;
            rk->phase = 2;
            rk->row_alpha = 0x40;
            D_80243580[0] = 0xC;
            rk->list_y = *(u16 *)D_8024391C - st2;
        }
        break;
    case 12:
        {
            s16 tgt = *(u16 *)D_8024391C - rk->scroll_index * *(s32 *)D_80243914;
            u16 e;
            s32 d = ((tgt - rk->list_y) + 0xF) >> 4;

            rk->list_y_target = tgt;
            if (d == 0) {
                d = 1;
            } else if (d >= 0x11) {
                d = 0x10;
            }
            rk->list_y += d;
            e = AS(u16, rk->list_y_target);
            if (rk->list_y >= rk->list_y_target) {
                rk->timer = 0xBB8;
                rk->phase = 3;
                AS(u16, rk->list_y) = e;
                D_80243580[0] = 0xD;
            }
        }
        break;
    case 13:
        ne2 = D_80304758;
        rk->timer -= 1;
        done = name_entry(ne2, rk->timer == 0);
        if (rk->flags & 1) {
            string_copy_end(rk->best_row + 6, ne2);
        }
        if (rk->flags & 2) {
            string_copy_end(rk->win_row + 4, ne2);
        }
        if (ne2[6] != 0) {
            sound_slot_play(0x112, 0x15);
        }
        if (ne2[7] != 0) {
            sound_slot_play(0x113, 0x15);
        }
        r = 0;
        if (done != 0) {
            rk->flags = 0;
            eep_record1_save_set();
            r = 1;
            rk->phase = 4;
            state_timer_maybe = 0;
            D_80243580[0] = 0xE;
        }
        ((void (*)(s32, s32, s32, u8 *))ranking_name_entry_nop)(r, FIELD(ne2, u16, 0xE), FIELD(ne2, u16, 0xA), ne2);
        break;
    case 14:
        state_timer_maybe += 1;
        if (state_timer_maybe >= 0x78) {
            sound_slot_stop(0x1F, 0);
            D_80243580[0] = 9;
        }
        break;
    case 15:
        rk->phase = 0;
        rk->screen_mode = (rk->screen_mode + 1) % 3;
        scene_set_via_logo(2);
        break;
    }
    switch (rk->phase) {
    case 0:
        D_80243550 = (s32)add_quad_prim4((s32 *)ui_ot, (void *)D_80243550, 0x60000000, 0, 0x01E00200);
        return;
    case 1:
        draw_ranking_banner();
        break;
    case 2:
        draw_ranking_banner();
        rank_list_draw(rk->screen_mode);
        break;
    case 3:
    case 4:
        draw_ranking_banner();
        switch (rk->screen_mode) {
        case 0:
            {
                RankBoard *t = (RankBoard *)D_802FDE58;
                s32 j;

                for (j = 0; j < t->count; j++) {
                    s32 id = ((u16 *)((u8 *)t + 0x278))[j];

                    rank_entry_draw_full(j, id, (u8 *)t + (id * 12 + 8), 0, t->list_y + j * 0x5E, t->cursor_maybe == j);
                }
            }
            break;
        case 1:
            {
                RankBoard *t = (RankBoard *)D_802FDE58;
                s32 j;

                for (j = 0; j < t->count; j++) {
                    s32 id = ((u16 *)((u8 *)t + 0x278))[j];

                    rank_wins_entry_draw(j, (u8 *)t + (id * 10 + 0x1A0), 0, t->list_y + j * 0x5E, t->cursor_maybe == j);
                }
            }
            break;
        }
        break;
    default:
        return;
    }
    ranking_stage_draw();
}

s32 f_8012DDAC(void) ALIAS("eep_record1_load");

void ranking_init(void)
{
    u8 *p;

    p = (RankBoard *)D_802FDE58;
    *(s16 *)(p + 0x264) = 0;
    *(u8 *)(p + 0x266) = 0;
    if (f_8012DDAC() != 0) {
        ranking_reset();
    }
}

s32 draw_text_scaled(s32, s32, s32, s32, s32, s32);

void text_label_number_draw_maybe(s32 n, s32 x, s32 y, s32 a3)
{
    s32 w;
    s32 y2;

    y2 = y - 0x13;
    if (n >= 0x64) {
        w = draw_text_scaled((s32)D_80243174, x, y, a3, 0, 0x14);
        draw_text_scaled((s32)D_80243154, x + w, y2, 0xD, n, 0x28);
    } else {
        w = draw_text_scaled((s32)D_8024317C, x, y, a3, 0, 0x14);
        draw_text_scaled((s32)D_80243154, x + w, y2, a3, n, 0x28);
    }
}

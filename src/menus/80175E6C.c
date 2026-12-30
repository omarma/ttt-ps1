/* Arcade program, 80175E6C to 8017A000: title, copyright, champion and ranking pictures, glyph table texts, match
   camera script. */
#include "common.h"

void vs_screen_step_reset(void)
{
    *D_803A6360 = 0;
}

s32 DrawSync(s32);
s32 draw_lock_set(s32);
s32 tim_load_from_archive(s32, s32, s32, s32, s32, s32, s32, s32, s32);

#ifndef PORT_PS1    /* src/port/modes.c */
void logo_title_images_load(void)
{
    draw_lock_set(1);
    DrawSync(0);
    if (D_802434F2 == 0) {
        if (D_802434BE != 0) {
            tim_load_from_archive(0x24, 0, 0x31, 0, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x24, 1, 0x32, 0x40, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x24, 2, 0x33, 0x80, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x24, 3, 0x34, 0xC0, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x24, 4, 0x35, 0, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x24, 5, 0x36, 0x40, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x24, 6, 0x37, 0x80, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x24, 7, 0x38, 0xC0, 0x300, 0, 0, 0, 1);
        } else {
            tim_load_from_archive(0x23, 0, 0x28, 0, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x23, 1, 0x29, 0x40, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x23, 2, 0x2A, 0x80, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x23, 3, 0x2B, 0xC0, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x23, 4, 0x2C, 0, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x23, 5, 0x2D, 0x40, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x23, 6, 0x2E, 0x80, 0x300, 0, 0, 0, 1);
            tim_load_from_archive(0x23, 7, 0x2F, 0xC0, 0x300, 0, 0, 0, 1);
        }
        tim_load_from_archive(0x23, 8, 0x18, 0, 0x300, 0, 0xCC, 1, 0);
        tim_load_from_archive(0x24, 9, 0x28, 0x80, 0x300, 0, 0xCC, 2, 0);
    } else {
        if (D_802434BE != 0) {
            tim_load_from_archive(0x24, 0, 0x3A, 0, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x24, 1, 0x3B, 0x40, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x24, 2, 0x3C, 0x80, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x24, 3, 0x3D, 0xC0, 0x200, 0, 0, 0, 1);
        } else {
            tim_load_from_archive(0x23, 0, 0x30, 0, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x23, 1, 0x31, 0x40, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x23, 2, 0x32, 0x80, 0x200, 0, 0, 0, 1);
            tim_load_from_archive(0x23, 3, 0x33, 0xC0, 0x200, 0, 0, 0, 1);
        }
        tim_load_from_archive(0x23, 8, 0x19, 0, 0x300, 0, 0xCC, 1, 0);
        tim_load_from_archive(0x24, 9, 0x29, 0x80, 0x300, 0, 0xCC, 2, 0);
    }
    tim_load_from_archive(0x24, 0x12, 0x3E, 0x100, 0x200, 0, 0, 4, 0);
    tim_load_from_archive(0x24, 0x13, 0x3F, 0x140, 0x200, 0, 0, 4, 0);
    tim_load_from_archive(0x24, 0x14, 0x40, 0x180, 0x200, 0, 0, 4, 0);
    tim_load_from_archive(0x24, 0x15, 0x41, 0x1C0, 0x200, 0, 0, 4, 0);
    draw_lock_set(0);
}
#endif

s32 DrawSync(s32);
s32 draw_lock_set(s32);
s32 tim_load_from_archive(s32, s32, s32, s32, s32, s32, s32, s32, s32);

void champion_images_load(void)
{
    draw_lock_set(1);
    DrawSync(0);
    if (D_802434F2 == 0) {
        tim_load_from_archive(0x23, 0xA, 0, 0, 0x200, 0, 0, 0, 1);
        tim_load_from_archive(0x23, 0xB, 1, 0x40, 0x200, 0, 0, 0, 1);
        tim_load_from_archive(0x23, 0xC, 2, 0x80, 0x200, 0, 0, 0, 1);
        tim_load_from_archive(0x23, 0xD, 3, 0xC0, 0x200, 0, 0, 0, 1);
        tim_load_from_archive(0x23, 0xE, 4, 0, 0x300, 0, 0, 0, 1);
        tim_load_from_archive(0x23, 0xF, 5, 0x40, 0x300, 0, 0, 0, 1);
        tim_load_from_archive(0x23, 0x10, 6, 0x80, 0x300, 0, 0, 0, 1);
        tim_load_from_archive(0x23, 0x11, 7, 0xC0, 0x300, 0, 0, 0, 1);
    } else {
        tim_load_from_archive(0x23, 0xA, 8, 0, 0x200, 0, 0, 0, 1);
        tim_load_from_archive(0x23, 0xB, 9, 0x40, 0x200, 0, 0, 0, 1);
        tim_load_from_archive(0x23, 0xC, 0xA, 0x80, 0x200, 0, 0, 0, 1);
        tim_load_from_archive(0x23, 0xD, 0xB, 0xC0, 0x200, 0, 0, 0, 1);
    }
    draw_lock_set(0);
}

s32 AddPrim(s32, s32);

#ifndef PORT_PS1    /* src/port/modes.c */
/* Queues the copyright screen sprites (descriptor 8, then 0-3, plus 4-7 in full-height mode) */
void draw_copyright_sprites(void)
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
    } SprDesc80176624;
    typedef struct {
        u32 tag;
        u32 tpage;
        u8 r, g, b, code;
        s16 x, y;
        u8 u, v;
        u16 clut;
        s16 w, h;
    } SprtTpage80176624;
    SprtTpage80176624 *p;
    SprDesc80176624 *desc;

    desc = (SprDesc80176624 *)D_803A5388;
    p = (SprtTpage80176624 *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = desc[8].tpage | 0xE1000200;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = desc[8].clut;
    p->u = desc[8].u;
    p->v = desc[8].v;
    p->w = desc[8].w;
    p->h = desc[8].h;
    p->x = 0xD0;
    p->y = 0x177 >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
    p = (SprtTpage80176624 *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = desc[0].tpage | 0xE1000200;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = desc[0].clut;
    p->u = desc[0].u;
    p->v = desc[0].v;
    p->w = desc[0].w;
    p->h = desc[0].h;
    p->x = 0;
    p->y = 0x14 >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
    p = (SprtTpage80176624 *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = desc[1].tpage | 0xE1000200;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = desc[1].clut;
    p->u = desc[1].u;
    p->v = desc[1].v;
    p->w = desc[1].w;
    p->h = desc[1].h;
    p->x = 0x80;
    p->y = 0x14 >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
    p = (SprtTpage80176624 *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = desc[2].tpage | 0xE1000200;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = desc[2].clut;
    p->u = desc[2].u;
    p->v = desc[2].v;
    p->w = desc[2].w;
    p->h = desc[2].h;
    p->x = 0x100;
    p->y = 0x14 >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
    p = (SprtTpage80176624 *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = desc[3].tpage | 0xE1000200;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = desc[3].clut;
    p->u = desc[3].u;
    p->v = desc[3].v;
    p->w = desc[3].w;
    p->h = desc[3].h;
    p->x = 0x180;
    p->y = 0x14 >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
    if (D_802434F2 == 0) {
        p = (SprtTpage80176624 *)D_80243550;
        D_80243550 = (s32)p + 0x18;
        p->tag = 0x05000000;
        p->code = 0x64;
        p->tpage = desc[4].tpage | 0xE1000200;
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->clut = desc[4].clut;
        p->u = desc[4].u;
        p->v = desc[4].v;
        p->w = desc[4].w;
        p->h = desc[4].h;
        p->x = 0;
        p->y = 0x112 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
        p = (SprtTpage80176624 *)D_80243550;
        D_80243550 = (s32)p + 0x18;
        p->tag = 0x05000000;
        p->code = 0x64;
        p->tpage = desc[5].tpage | 0xE1000200;
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->clut = desc[5].clut;
        p->u = desc[5].u;
        p->v = desc[5].v;
        p->w = desc[5].w;
        p->h = desc[5].h;
        p->x = 0x80;
        p->y = 0x112 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
        p = (SprtTpage80176624 *)D_80243550;
        D_80243550 = (s32)p + 0x18;
        p->tag = 0x05000000;
        p->code = 0x64;
        p->tpage = desc[6].tpage | 0xE1000200;
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->clut = desc[6].clut;
        p->u = desc[6].u;
        p->v = desc[6].v;
        p->w = desc[6].w;
        p->h = desc[6].h;
        p->x = 0x100;
        p->y = 0x112 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
        p = (SprtTpage80176624 *)D_80243550;
        D_80243550 = (s32)p + 0x18;
        p->tag = 0x05000000;
        p->code = 0x64;
        p->tpage = desc[7].tpage | 0xE1000200;
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->clut = desc[7].clut;
        p->u = desc[7].u;
        p->v = desc[7].v;
        p->w = desc[7].w;
        p->h = desc[7].h;
        p->x = 0x180;
        p->y = 0x112 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
    }
}
#endif

s32 AddPrim(s32, s32);

/* Queues the 4 top sprites (descriptors 10-13) and, in full-height mode, the 4 bottom ones (14-17) of the champion
   screen */
void draw_champion_banner(void)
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
    } SprDesc;
    typedef struct {
        u32 tag;
        u32 tpage;
        u8 r, g, b, code;
        s16 x, y;
        u8 u, v;
        u16 clut;
        s16 w, h;
    } SprtTpage;
    SprtTpage *p;
    SprDesc *desc;

    desc = (SprDesc *)D_803A5388;
    p = (SprtTpage *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = desc[10].tpage | 0xE1000200;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = desc[10].clut;
    p->u = desc[10].u;
    p->v = desc[10].v;
    p->w = desc[10].w;
    p->h = desc[10].h;
    p->x = 0;
    p->y = 0x14 >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
    p = (SprtTpage *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = desc[11].tpage | 0xE1000200;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = desc[11].clut;
    p->u = desc[11].u;
    p->v = desc[11].v;
    p->w = desc[11].w;
    p->h = desc[11].h;
    p->x = 0x80;
    p->y = 0x14 >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
    p = (SprtTpage *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = desc[12].tpage | 0xE1000200;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = desc[12].clut;
    p->u = desc[12].u;
    p->v = desc[12].v;
    p->w = desc[12].w;
    p->h = desc[12].h;
    p->x = 0x100;
    p->y = 0x14 >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
    p = (SprtTpage *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = desc[13].tpage | 0xE1000200;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = desc[13].clut;
    p->u = desc[13].u;
    p->v = desc[13].v;
    p->w = desc[13].w;
    p->h = desc[13].h;
    p->x = 0x180;
    p->y = 0x14 >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
    if (D_802434F2 == 0) {
        p = (SprtTpage *)D_80243550;
        D_80243550 = (s32)p + 0x18;
        p->tag = 0x05000000;
        p->code = 0x64;
        p->tpage = desc[14].tpage | 0xE1000200;
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->clut = desc[14].clut;
        p->u = desc[14].u;
        p->v = desc[14].v;
        p->w = desc[14].w;
        p->h = desc[14].h;
        p->x = 0;
        p->y = 0x112 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
        p = (SprtTpage *)D_80243550;
        D_80243550 = (s32)p + 0x18;
        p->tag = 0x05000000;
        p->code = 0x64;
        p->tpage = desc[15].tpage | 0xE1000200;
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->clut = desc[15].clut;
        p->u = desc[15].u;
        p->v = desc[15].v;
        p->w = desc[15].w;
        p->h = desc[15].h;
        p->x = 0x80;
        p->y = 0x112 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
        p = (SprtTpage *)D_80243550;
        D_80243550 = (s32)p + 0x18;
        p->tag = 0x05000000;
        p->code = 0x64;
        p->tpage = desc[16].tpage | 0xE1000200;
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->clut = desc[16].clut;
        p->u = desc[16].u;
        p->v = desc[16].v;
        p->w = desc[16].w;
        p->h = desc[16].h;
        p->x = 0x100;
        p->y = 0x112 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
        p = (SprtTpage *)D_80243550;
        D_80243550 = (s32)p + 0x18;
        p->tag = 0x05000000;
        p->code = 0x64;
        p->tpage = desc[17].tpage | 0xE1000200;
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->clut = desc[17].clut;
        p->u = desc[17].u;
        p->v = desc[17].v;
        p->w = desc[17].w;
        p->h = desc[17].h;
        p->x = 0x180;
        p->y = 0x112 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
    }
}

void SetPolyFT4_maybe(void *);
s32 AddPrim(s32, s32);
void ui_flat_rect_draw(s32 arg0, s32 arg1, s32 arg2, s32 arg3);

/* Queue the grey (0x83) POLY_FT4 sprites of entries 18.. of D_803A5388 that frame the screen */
void draw_grey_sprite_frame(void)
{
    typedef struct {
        u8 u;
        u8 pad1;
        u8 v;
        u8 pad3;
        u16 w;
        u16 h;
        u16 pad8[2];
        u16 tpage;
        u16 pad0e[2];
        u16 clut;
    } SprDesc801770A8;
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
    } PolyFT4_801770A8;
    SprDesc801770A8 *d;
    SprDesc801770A8 *tbl;
    s32 g;

    {
        PolyFT4_801770A8 *p;

        p = (PolyFT4_801770A8 *)D_80243550;
        D_80243550 = (s32)p + 0x28;
        SetPolyFT4_maybe(p);
        {
            g = 0x83;
            tbl = (SprDesc801770A8 *)D_803A5388;
            d = tbl + 18;
            p->r0 = g;
            p->g0 = g;
            p->b0 = g;
        }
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
        p->x0 = 0;
        p->y0 = 0x14 >> D_802434F2;
        p->x1 = 0x80;
        p->y1 = 0x14 >> D_802434F2;
        p->x2 = 0;
        p->y2 = 0x1E0 >> D_802434F2;
        p->x3 = 0x80;
        p->y3 = 0x1E0 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
    }
    {
        PolyFT4_801770A8 *p;

        p = (PolyFT4_801770A8 *)D_80243550;
        D_80243550 = (s32)p + 0x28;
        SetPolyFT4_maybe(p);
        d = tbl + 19;
        p->r0 = g;
        p->g0 = g;
        p->b0 = g;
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
        p->x0 = 0x80;
        p->y0 = 0x14 >> D_802434F2;
        p->x1 = 0x100;
        p->y1 = 0x14 >> D_802434F2;
        p->x2 = 0x80;
        p->y2 = 0x1E0 >> D_802434F2;
        p->x3 = 0x100;
        p->y3 = 0x1E0 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
    }
    {
        PolyFT4_801770A8 *p;

        p = (PolyFT4_801770A8 *)D_80243550;
        D_80243550 = (s32)p + 0x28;
        SetPolyFT4_maybe(p);
        d = tbl + 20;
        p->r0 = g;
        p->g0 = g;
        p->b0 = g;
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
        p->x0 = 0x100;
        p->y0 = 0x14 >> D_802434F2;
        p->x1 = 0x180;
        p->y1 = 0x14 >> D_802434F2;
        p->x2 = 0x100;
        p->y2 = 0x1E0 >> D_802434F2;
        p->x3 = 0x180;
        p->y3 = 0x1E0 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
    }
    {
        PolyFT4_801770A8 *p;

        p = (PolyFT4_801770A8 *)D_80243550;
        D_80243550 = (s32)p + 0x28;
        SetPolyFT4_maybe(p);
        d = tbl + 21;
        p->r0 = g;
        p->g0 = g;
        p->b0 = g;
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
        p->x0 = 0x17E;
        p->y0 = 0x14 >> D_802434F2;
        p->x1 = 0x1FE;
        p->y1 = 0x14 >> D_802434F2;
        p->x2 = 0x17E;
        p->y2 = 0x1E0 >> D_802434F2;
        p->x3 = 0x1FE;
        p->y3 = 0x1E0 >> D_802434F2;
        AddPrim(ui_ot, (s32)p);
    }
    ui_flat_rect_draw(0, 0, 0x200, 0x1E0);
}

s32 DrawSync(s32);
s32 draw_lock_set(s32);
s32 tim_load_at(s32, s32, s32, s32, s32, s32, s32);

void ui_images_load(void)
{
    draw_lock_set(1);
    DrawSync(0);
    tim_load_at(0x1E, 5, 0x300, 0, 0, 0x80, 3);
    tim_load_at(0x1E, 6, 0x300, 0, 0, 0x80, 4);
    tim_load_at(0x1E, 7, 0x300, 0, 0, 0x80, 5);
    tim_load_at(0x1E, 4, 0x300, 0, 0, 0x80, 0xB);
    tim_load_at(0x24, 0x16, 0x300, 0, 0, 0x80, 6);
    tim_load_at(0x24, 0x17, 0x300, 0, 0, 0x80, 7);
    tim_load_at(0x24, 0x18, 0x300, 0, 0, 0x80, 8);
    tim_load_at(0x24, 0x19, 0x300, 0, 0, 0x80, 9);
    tim_load_at(0x24, 0x1A, 0x300, 0, 0, 0x80, 0xA);
    tim_load_at(0x24, 0x1B, 0x300, 0, 0, 0x80, 0xC);
    tim_load_at(0x24, 0x1C, 0x300, 0, 0, 0x80, 0xD);
    tim_load_at(0x24, 0x1D, 0x300, 0, 0, 0x80, 0xE);
    tim_load_at(0x24, 0x1E, 0x300, 0, 0, 0x80, 0xF);
    tim_load_at(0x24, 0x1F, 0x300, 0, 0, 0x80, 0x10);
    tim_load_at(0x24, 0x20, 0x300, 0, 0, 0x80, 0x11);
    tim_load_at(0x24, 0x21, 0x300, 0, 0, 0x80, 0x12);
    tim_load_at(0x24, 0x22, 0x300, 0, 0, 0x80, 0x13);
    tim_load_at(0x24, 0x23, 0x300, 0, 0, 0x80, 0x14);
    tim_load_at(0x24, 0x48, 0x300, 0, 0, 0x80, 0x15);
    tim_load_at(0x24, 0x49, 0x300, 0, 0, 0x80, 0x16);
    tim_load_at(0x24, 0x4A, 0x300, 0, 0, 0x80, 0x17);
    tim_load_at(0x24, 0x4B, 0x300, 0, 0, 0x80, 0x18);
    tim_load_at(0x24, 0x4C, 0x300, 0, 0, 0x80, 0x19);
    tim_load_at(0x24, 0x4D, 0x300, 0, 0, 0x80, 0x1A);
    tim_load_at(0x24, 0x4E, 0x300, 0, 0, 0x80, 0x1B);
    tim_load_at(0x24, 0x4F, 0x300, 0, 0, 0x80, 0x1C);
    if (D_802434F2 == 0) {
        tim_load_at(0x24, 0xE, 0x300, 0, 0, 0x80, 1);
        tim_load_at(0x24, 0x12, 0x3C0, 0, 0x20, 0xD2, 2);
        tim_load_at(0x24, 0x10, 0x340, 0, 0, 0, 2);
        tim_load_at(0x1E, 2, 0x300, 0, 0, 0, 0);
        draw_lock_set(0);
        return;
    } else {
        tim_load_at(0x24, 0xF, 0x300, 0, 0, 0x80, 1);
        tim_load_at(0x24, 0x15, 0x3C0, 0, 0x20, 0xD2, 2);
        tim_load_at(0x24, 0x13, 0x340, 0, 0, 0, 2);
        tim_load_at(0x1E, 3, 0x300, 0, 0, 0, 0);
    }
    draw_lock_set(0);
}

s32 AddPrim(s32, s32);
void SetPolyFT4_maybe(void *);

/* Queue one POLY_FT4 icon (UV record idx of D_803A6370, clut row from clut) at x, y of size w x h */
void draw_icon_ft4(s32 x, s32 y, s32 idx, s32 w, s32 h, s32 clut)
{
    POLY_FT4 *p;
    u8 *uv;
    s32 x1;
    s32 ot;
    u16 tp;

    p = (POLY_FT4 *)D_80243550;
    D_80243550 = (s32)p + 0x28;
    SetPolyFT4_maybe((void *)p);
    x1 = x + w;
    p->b0 = 0x80;
    p->g0 = 0x80;
    p->r0 = 0x80;
    y >>= D_802434F2;
    h >>= D_802434F2;
    p->x0 = x;
    p->x1 = x1;
    p->x2 = x;
    p->x3 = x1;
    p->y0 = y;
    p->y1 = y;
    y += h;
    uv = (u8 *)(idx * 8 + (u32)D_803A6370);
    p->y2 = y;
    p->y3 = y;
    p->u0 = uv[1];
    p->v0 = uv[2];
    p->u1 = uv[1] + 0x28;
    p->v1 = uv[2];
    p->u2 = uv[1];
    p->v2 = uv[2] + (0x28 >> D_802434F2);
    p->u3 = uv[1] + 0x28;
    p->v3 = uv[2] + (0x28 >> D_802434F2);
    ot = ui_ot;
    tp = *(u16 *)(uv + 4);
    p->clut = ((clut + 0xDE) << 6) | 0x30;
    p->tpage = tp;
#ifdef PORT_PS1
    port_addprim((void *)(ot), (void *)((s32)p));
#else
    AddPrim(ot, (s32)p);
#endif
}

void draw_icon_ft4(s32, s32, s32, s32, s32, s32);

/* Draws a string with the glyph table at a given scale ('#'/'$' stand for a number), returns its width */
s32 draw_text_scaled(u8 *str, s32 x, s32 y, s32 depth, s32 num, s32 scale)
{
    typedef struct {
        u8 ch;
        u8 u;
        u8 v;
        u8 pad3;
        u16 tpage;
        u8 w;
        u8 pad7;
    } Glyph_80177BAC;
    s32 width;
    s32 ch;
    s32 i;
    s32 hundreds;
    s32 tens;
    s32 units;
    s32 t;

    width = 0;
    while ((ch = *str++) != 0) {
        for (i = 0; i < 0x2E; i++) {
            if (((Glyph_80177BAC *)D_803A6370)[i].ch == (u8)ch) {
                draw_icon_ft4(x + width, y, i, scale, scale, depth);
                width += ((Glyph_80177BAC *)D_803A6370)[i].w * scale / 40;
                break;
            }
        }
        if ((u8)ch == ' ') {
            width += scale * 30 / 40;
        } else if ((u32)(ch - '#') < 2) {
            hundreds = num / 100;
            tens = num / 10;
            t = tens;
            tens -= hundreds * 10;
            hundreds %= 10;
            units = num;
            units -= t * 10;
            if (num >= 100) {
                draw_icon_ft4(x + width, y, hundreds, scale, scale, depth);
                width += ((Glyph_80177BAC *)D_803A6370)[hundreds].w * scale / 40;
            }
            if (num >= 10 || (u8)ch == '$') {
                draw_icon_ft4(x + width, y, tens, scale, scale, depth);
                width += ((Glyph_80177BAC *)D_803A6370)[tens].w * scale / 40;
            }
            draw_icon_ft4(x + width, y, units, scale, scale, depth);
            width += ((Glyph_80177BAC *)D_803A6370)[units].w * scale / 40;
        }
    }
    return width;
}

s32 AddPrim(s32, s32);

typedef struct {
    u8 ch;
    u8 u;
    u8 v;
    u8 pad3;
    u16 tpage;
    u8 w;
    u8 pad7;
} Glyph_80177ED0;

typedef struct {
    u32 tag;
    u32 tpage;
    u8 r, g, b, code;
    s16 x, y;
    u8 u, v;
    u16 clut;
    s16 w, h;
} SprtTpage_80177ED0;

static inline void draw_glyph_80177ED0(Glyph_80177ED0 *tbl, s32 idx, s16 x, s32 clut, s32 y)
{
    SprtTpage_80177ED0 *p;
    s32 grey;
    s32 sz;

    p = (SprtTpage_80177ED0 *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = tbl[idx].tpage | 0xE1000200;
    grey = 0x40;
    grey <<= 1;
    p->r = grey;
    p->g = grey;
    p->b = grey;
    p->clut = clut;
    p->u = tbl[idx].u;
    p->v = tbl[idx].v;
    sz = 0x14;
    sz <<= 1;
    p->w = sz;
    p->h = sz;
    p->x = x;
    p->y = y >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
}

/* Draws a string with the glyph table ('#' stands for a two-digit number), returns its width */
s32 text_glyph_draw(u8 *str, s16 x, s16 y, s32 clut, u8 num)
{
    s32 width;
    u8 c;
    s32 i;
    s32 tens;
    s32 units;
    s32 n;
    Glyph_80177ED0 *tbl;

    width = 0;
    while ((c = *str++) != 0) {
        tbl = (Glyph_80177ED0 *)D_803A6370;
        for (i = 0; i < 0x2E; i++) {
            if (tbl[i].ch == c) {
                draw_glyph_80177ED0(tbl, i, x + width, ((clut + 0xDE) << 6) | 0x30, y);
                width += tbl[i].w;
                break;
            }
        }
        if (c == ' ') {
            width += 0x1E;
        } else if (c == '#') {
            n = num & 0xFF;
            tens = n / 10;
            units = n;
            n = 0;
            tens = tens % 10;
            units = units % 10;
            if (num >= 10) {
                draw_glyph_80177ED0(tbl, tens, x + width, ((clut + 0xDE) << 6) | 0x30, y);
                width += tbl[tens].w;
            }
            draw_glyph_80177ED0(tbl, units, x + width, ((clut + 0xDE) << 6) | 0x30, y);
            width += tbl[units].w;
        }
    }
    return width;
}

typedef struct {
    u8 ch;
    u8 u;
    u8 v;
    u8 pad3;
    u16 tpage;
    u8 w;
    u8 pad7;
} Glyph_80178220;

/* Width of a string drawn with the glyph table at a given scale ('#'/'$' stand for a number) */
s32 text_width(u8 *str, u8 num, s32 scale)
{
    s32 width;
    s32 ch;
    s32 i;
    s32 hundreds;
    s32 tens;
    s32 units;
    s32 k;

    width = 0;
    while ((ch = *str++) != 0) {
        for (i = 0; i < 0x2E; i++) {
            if (((Glyph_80178220 *)D_803A6370)[i].ch == (u8)ch) {
                width += ((Glyph_80178220 *)D_803A6370)[i].w * scale / 40;
                break;
            }
        }
        if ((u8)ch == ' ') {
            width += scale * 30 / 40;
        } else if ((u32)(ch - '#') < 2) {
            k = num & 0xFF;
            hundreds = k / 100;
            tens = k;
            tens = tens / 10;
            units = k;
            k = 0;
            hundreds = hundreds % 10;
            tens = tens % 10;
            units = units % 10;
            if (num >= 100) {
                width += ((Glyph_80178220 *)D_803A6370)[hundreds].w * scale / 40;
            }
            if (num >= 10 || (u8)ch == '$') {
                width += ((Glyph_80178220 *)D_803A6370)[tens].w * scale / 40;
            }
            width += ((Glyph_80178220 *)D_803A6370)[units].w * scale / 40;
        }
    }
    return width;
}

u16 GetTPage(s32, s32, s32, s32);

typedef struct {
    u8 ch;
    u8 u;
    u8 v;
    u8 pad3;
    u16 tpage;
    u8 w;
    u8 pad7;
} Glyph_80178488;

static inline void set_glyph(u8 n, u8 ch, s32 u, u8 v, s32 tp, u8 w)
{
    Glyph_80178488 *g;

    D_803A6370[n * 8] = ch;
    g = (Glyph_80178488 *)(D_803A6370 + n * 8);
    {
        s32 uu = u;

        g->u = uu;
    }
    g->v = v;
    g->tpage = tp;
    g->w = w;
}

static inline void set_glyph_pu(u8 n, u8 ch, s32 u, u8 v, s32 tp, u8 w)
{
    Glyph_80178488 *g;

    D_803A6370[n * 8] = ch;
    g = (Glyph_80178488 *)(D_803A6370 + n * 8);
    g->u = u;
    g->v = v;
    g->tpage = tp;
    g->w = w;
}

static inline void set_glyph_sv(u8 n, u8 ch, s32 u, s32 v, s32 tp, u8 w)
{
    Glyph_80178488 *g;

    D_803A6370[n * 8] = ch;
    g = (Glyph_80178488 *)(D_803A6370 + n * 8);
    {
        s32 uu = u;

        g->u = uu;
    }
    g->v = v;
    g->tpage = tp;
    g->w = w;
}

/* Fills the 46-entry glyph table D_803A6370 (char, u, v, tpage, width) for '0'-'9', 'A'-'Z' and punctuation */
void text_glyph_table_init(void)
{
    s32 tp;
    Glyph_80178488 *g;
    u8 w1;

    tp = GetTPage(0, 0, 0x340, 0);
    D_803A6370[0] = 0x30;
    ((Glyph_80178488 *)D_803A6370)->u = 0;
    ((Glyph_80178488 *)D_803A6370)->v = 0;
    ((Glyph_80178488 *)D_803A6370)->tpage = tp;
    ((Glyph_80178488 *)D_803A6370)->w = 0x26;
    D_803A6370[8] = 0x31;
    g = (Glyph_80178488 *)(D_803A6370 + 8);
    {
        s32 u1 = 0x28;

        g->u = u1;
    }
    w1 = 0x20;
    g->w = w1;
    w1 = 0;
    g->v = 0;
    g->tpage = tp;
    set_glyph(2, 0x32, 0x50, 0, tp, 0x22);
    set_glyph(3, 0x33, 0x78, 0, tp, 0x22);
    set_glyph(4, 0x34, 0xA0, 0, tp, 0x22);
    set_glyph(5, 0x35, 0xC8, 0, tp, 0x22);
    set_glyph_sv(6, 0x36, 0, 0x28, tp, 0x22);
    set_glyph(7, 0x37, 0x28, 0x28, tp, 0x22);
    set_glyph(8, 0x38, 0x50, 0x28, tp, 0x22);
    set_glyph(9, 0x39, 0x78, 0x28, tp, 0x22);
    set_glyph(0xA, 0x41, 0xA0, 0x28, tp, 0x24);
    set_glyph(0xB, 0x42, 0xC8, 0x28, tp, 0x21);
    set_glyph(0xC, 0x43, 0, 0x50, tp, 0x24);
    set_glyph(0xD, 0x44, 0x28, 0x50, tp, 0x24);
    set_glyph(0xE, 0x45, 0x50, 0x50, tp, 0x22);
    set_glyph(0xF, 0x46, 0x78, 0x50, tp, 0x24);
    set_glyph(0x10, 0x47, 0xA0, 0x50, tp, 0x20);
    set_glyph(0x11, 0x48, 0xC8, 0x50, tp, 0x24);
    set_glyph(0x12, 0x49, 0, 0x78, tp, 0x18);
    set_glyph(0x13, 0x4A, 0x28, 0x78, tp, 0x20);
    set_glyph(0x14, 0x4B, 0x50, 0x78, tp, 0x24);
    set_glyph(0x15, 0x4C, 0x78, 0x78, tp, 0x20);
    set_glyph(0x16, 0x4D, 0xA0, 0x78, tp, 0x24);
    set_glyph(0x17, 0x4E, 0xC8, 0x78, tp, 0x24);
    set_glyph(0x18, 0x4F, 0, 0, tp, 0x26);
    set_glyph(0x19, 0x2D, 0, 0xA0, tp, 0x1A);
    set_glyph(0x1A, 0x50, 0x28, 0xA0, tp, 0x22);
    set_glyph(0x1B, 0x51, 0x50, 0xA0, tp, 0x26);
    set_glyph(0x1C, 0x52, 0x78, 0xA0, tp, 0x22);
    set_glyph(0x1D, 0x53, 0xA0, 0xA0, tp, 0x20);
    set_glyph(0x1E, 0x54, 0xC8, 0xA0, tp, 0x1E);
    set_glyph(0x1F, 0x55, 0, 0xC8, tp, 0x22);
    {
        Glyph_80178488 *q;

        D_803A6370[0x100] = 0x56;
        q = (Glyph_80178488 *)(D_803A6370 + 0x100);
        {
            s32 uu = 0x28;

            q->u = uu;
        }
        q->v = 0xC8;
        q->tpage = tp;
        q->w = 0x20;
    }
    set_glyph(0x21, 0x57, 0x50, 0xC8, tp, 0x22);
    set_glyph(0x22, 0x58, 0x78, 0xC8, tp, 0x24);
    set_glyph(0x23, 0x59, 0xA0, 0xC8, tp, 0x1C);
    set_glyph(0x24, 0x5A, 0xC8, 0xC8, tp, 0x24);
    tp = GetTPage(0, 0, 0x300, 0);
    set_glyph_sv(0x25, 0x21, 0, (s8)0x80, tp, 0x24);
    set_glyph_sv(0x26, 0x3F, 0x28, (s8)0x80, tp, 0x24);
    set_glyph_sv(0x27, 0x2E, 0x50, (s8)0x80, tp, 0x1E);
    set_glyph_sv(0x28, 0x27, 0, (s8)0xA8, tp, 0x1A);
    set_glyph_sv(0x29, 0x3A, 0x28, (s8)0xA8, tp, 0x24);
    set_glyph_sv(0x2A, 0x22, 0x50, (s8)0xA8, tp, 0x1A);
    tp = GetTPage(0, 0, 0x3C0, 0);
    set_glyph(0x2B, 0x25, 0x80, 0xD2, tp, 0x24);
    set_glyph_pu(0x2C, 0x3C, 0xA8, 0xD2, tp, 0x24);
    set_glyph_pu(0x2D, 0x3D, 0xD0, 0xD2, tp, 0x24);
}

s32 AddPrim(s32, s32);

typedef struct {
    u32 tag;
    u32 tpage;
    u8 r, g, b, code;
    s16 x, y;
    u8 u, v;
    u16 clut;
    s16 w, h;
} SprtTpage;

/* Queues a 36x45 sprite (with its tpage) showing one digit 0-9 */
void draw_digit_sprite(s16 x, s16 y, s32 digit)
{
    SprtTpage *p;

    p = (SprtTpage *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = 0x3770;
    p->tpage = 0xE100020C;
    p->x = x;
    p->y = y >> D_802434F2;
    switch (digit) {
    case 0:
        p->u = 0x90;
        p->v = 0x80;
        break;
    case 1:
        p->u = 0xB4;
        p->v = 0x80;
        break;
    case 2:
        p->u = 0xD8;
        p->v = 0x80;
        break;
    case 3:
        p->u = 0;
        p->v = 0xAD;
        break;
    case 4:
        p->u = 0x24;
        p->v = 0xAD;
        break;
    case 5:
        p->u = 0x48;
        p->v = 0xAD;
        break;
    case 6:
        p->u = 0x6C;
        p->v = 0xAD;
        break;
    case 7:
        p->u = 0x90;
        p->v = 0xAD;
        break;
    case 8:
        p->u = 0xB4;
        p->v = 0xAD;
        break;
    case 9:
        p->u = 0xD8;
        p->v = 0xAD;
        break;
    }
    p->w = 0x24;
    p->h = 0x2D;
    AddPrim(ui_ot, (s32)p);
}

void draw_digit_sprite(s16 x, s16 y, s32 digit);

/* Draws value as two digits (tens, then units 30 px to the right) */
void draw_two_digit_number(s16 x, s16 y, s32 value)
{
    s32 tens;
    s32 units;

    tens = value / 10;
    units = value % 10;
    draw_digit_sprite(x, y, tens % 10);
    draw_digit_sprite(x + 0x1E, y, units);
}

void ui_sprite1_image_load_maybe(void)
{
    s32 var_a0;
    s32 var_a1;
    s32 r6;
    s32 r7;

    draw_lock_set(1);
    DrawSync(0);
    var_a1 = 0x14;
    if (D_802434F2 == 0) {
        var_a0 = 0x24;
        var_a1 = 0x11;
    } else {
        var_a0 = 0x24;
    }
    r6 = 0x300;
    r7 = 0;
    tim_load_at(var_a0, var_a1, r6, r7, 0, 0xA8, 1);
    draw_lock_set(0);
}

s32 tim_load_from_archive(s32, s32, s32, s32, s32, s32, s32, s32, s32);

void ranking_banner_images_load(s32 arg0)
{
    tim_load_from_archive(0x23, 1, arg0, 0x200, 0x200, 0, 0, 0x31, 1);
    tim_load_from_archive(0x23, 2, arg0 + 1, 0x240, 0x200, 0, 0, 0x31, 1);
    tim_load_from_archive(0x23, 3, arg0 + 2, 0x280, 0x200, 0, 0, 0x31, 1);
    tim_load_from_archive(0x23, 4, arg0 + 3, 0x2C0, 0x200, 0, 0, 0x31, 1);
    tim_load_from_archive(0x24, 5, 0x24, 0x200, 0x200, 0, 0x40, 0xC, 0);
    tim_load_from_archive(0x24, 6, 0x25, 0x200, 0x200, 0, 0x50, 0xD, 0);
}

s32 tim_load_from_archive(s32, s32, s32, s32, s32, s32, s32, s32, s32);

void ranking_screen_images_load(void)
{
    tim_load_from_archive(0x24, 0x29, 0x2A, 0x300, 0x300, 0, 0, 0xE, 0);
    tim_load_from_archive(0x24, 0x2A, 0x2B, 0x300, 0x300, 0x20, 0, 0xE, 0);
    tim_load_from_archive(0x24, 0x2B, 0x2D, 0x380, 0x300, 0, 0, 0xE, 0);
    if (D_802434F2 == 0) {
        tim_load_from_archive(0x24, 0, 0xD, 0x300, 0, 0x36, 0x30, 0, 0);
        tim_load_from_archive(0x22, 7, 0xCF, 0x200, 0x300, 0, 0, 0xF, 1);
        tim_load_from_archive(0x22, 8, 0xC6, 0x200, 0x300, 0, 0x40, 0x10, 1);
        tim_load_from_archive(0x22, 9, 0xC8, 0x200, 0x300, 0, 0x80, 0x11, 1);
        tim_load_from_archive(0x22, 0xA, 0xA0, 0x340, 0x300, 0, 0, 0x12, 1);
        tim_load_from_archive(0x22, 0xB, 0xD5, 0x200, 0x300, 0x20, 0, 0x13, 1);
        tim_load_from_archive(0x22, 0xC, 0xCC, 0x200, 0x300, 0x20, 0x40, 0x14, 1);
        tim_load_from_archive(0x22, 0xD, 0x99, 0x200, 0x300, 0x20, 0x80, 0x15, 1);
        tim_load_from_archive(0x24, 0xE, 0x52, 0x340, 0x300, 0x20, 0, 0x16, 1);
        tim_load_from_archive(0x22, 0xF, 0x96, 0x240, 0x300, 0, 0, 0x17, 1);
        tim_load_from_archive(0x22, 0x10, 0x9C, 0x240, 0x300, 0, 0x40, 0x18, 1);
        tim_load_from_archive(0x22, 0x11, 0x9D, 0x240, 0x300, 0, 0x80, 0x19, 1);
        tim_load_from_archive(0x22, 0x12, 0xA1, 0x340, 0x300, 0, 0x40, 0x1A, 1);
        tim_load_from_archive(0x22, 0x13, 0x94, 0x240, 0x300, 0x20, 0, 0x1B, 1);
        tim_load_from_archive(0x22, 0x14, 0x98, 0x240, 0x300, 0x20, 0x40, 0x1C, 1);
        tim_load_from_archive(0x22, 0x15, 0xCE, 0x240, 0x300, 0x20, 0x80, 0x1D, 1);
        tim_load_from_archive(0x22, 0x27, 0x92, 0x340, 0x300, 0x20, 0x40, 0x2F, 1);
        tim_load_from_archive(0x22, 0x17, 0x9B, 0x280, 0x300, 0, 0, 0x1F, 1);
        tim_load_from_archive(0x22, 0x18, 0xD2, 0x280, 0x300, 0, 0x40, 0x20, 1);
        tim_load_from_archive(0x22, 0x19, 0x91, 0x280, 0x300, 0, 0x80, 0x21, 1);
        tim_load_from_archive(0x22, 0x1A, 0x9F, 0x340, 0x300, 0, 0x80, 0x22, 1);
        tim_load_from_archive(0x22, 0x1B, 0xCD, 0x280, 0x300, 0x20, 0, 0x23, 1);
        tim_load_from_archive(0x22, 0x1C, 0x9A, 0x280, 0x300, 0x20, 0x40, 0x24, 1);
        tim_load_from_archive(0x22, 0x1D, 0xD0, 0x280, 0x300, 0x20, 0x80, 0x25, 1);
        tim_load_from_archive(0x22, 0x1E, 0xCA, 0x340, 0x300, 0x20, 0x80, 0x26, 1);
        tim_load_from_archive(0x22, 0x1F, 0xD4, 0x2C0, 0x300, 0, 0, 0x27, 1);
        tim_load_from_archive(0x22, 0x20, 0xC7, 0x2C0, 0x300, 0, 0x40, 0x28, 1);
        tim_load_from_archive(0x22, 0x21, 0x90, 0x2C0, 0x300, 0, 0x80, 0x29, 1);
        tim_load_from_archive(0x22, 0x22, 0x97, 0x340, 0x300, 0, 0xC0, 0x2A, 1);
        tim_load_from_archive(0x22, 0x23, 0xA2, 0x2C0, 0x300, 0x20, 0, 0x2B, 1);
        tim_load_from_archive(0x22, 0x24, 0x95, 0x2C0, 0x300, 0x20, 0x40, 0x2C, 1);
        tim_load_from_archive(0x22, 0x25, 0x9E, 0x2C0, 0x300, 0x20, 0x80, 0x2D, 1);
        tim_load_from_archive(0x22, 0x26, 0x93, 0x340, 0x300, 0x20, 0xC0, 0x2E, 1);
        tim_load_from_archive(0x22, 0x16, 0xCB, 0x380, 0x300, 0, 0xC0, 0x1E, 1);
        tim_load_from_archive(0x24, 0x28, 0x54, 0x3C0, 0x300, 0, 0xC0, 0x30, 1);
    } else {
        tim_load_from_archive(0x24, 0, 0xC, 0x300, 0, 0x36, 0x30, 0, 0);
        tim_load_from_archive(0x22, 7, 0xBF, 0x200, 0x300, 0, 0, 0xF, 1);
        tim_load_from_archive(0x22, 8, 0xB6, 0x200, 0x300, 0, 0x40, 0x10, 1);
        tim_load_from_archive(0x22, 9, 0xB8, 0x200, 0x300, 0, 0x80, 0x11, 1);
        tim_load_from_archive(0x22, 0xA, 0xB3, 0x340, 0x300, 0, 0, 0x12, 1);
        tim_load_from_archive(0x22, 0xB, 0xC5, 0x200, 0x300, 0x20, 0, 0x13, 1);
        tim_load_from_archive(0x22, 0xC, 0xBC, 0x200, 0x300, 0x20, 0x40, 0x14, 1);
        tim_load_from_archive(0x22, 0xD, 0xAC, 0x200, 0x300, 0x20, 0x80, 0x15, 1);
        tim_load_from_archive(0x24, 0xE, 0x50, 0x340, 0x300, 0x20, 0, 0x16, 1);
        tim_load_from_archive(0x22, 0xF, 0xA9, 0x240, 0x300, 0, 0, 0x17, 1);
        tim_load_from_archive(0x22, 0x10, 0xAF, 0x240, 0x300, 0, 0x40, 0x18, 1);
        tim_load_from_archive(0x22, 0x11, 0xB0, 0x240, 0x300, 0, 0x80, 0x19, 1);
        tim_load_from_archive(0x22, 0x12, 0xB4, 0x340, 0x300, 0, 0x40, 0x1A, 1);
        tim_load_from_archive(0x22, 0x13, 0xA7, 0x240, 0x300, 0x20, 0, 0x1B, 1);
        tim_load_from_archive(0x22, 0x14, 0xAB, 0x240, 0x300, 0x20, 0x40, 0x1C, 1);
        tim_load_from_archive(0x22, 0x15, 0xBE, 0x240, 0x300, 0x20, 0x80, 0x1D, 1);
        tim_load_from_archive(0x22, 0x27, 0xA5, 0x340, 0x300, 0x20, 0x40, 0x2F, 1);
        tim_load_from_archive(0x22, 0x17, 0xAE, 0x280, 0x300, 0, 0, 0x1F, 1);
        tim_load_from_archive(0x22, 0x18, 0xC2, 0x280, 0x300, 0, 0x40, 0x20, 1);
        tim_load_from_archive(0x22, 0x19, 0xA4, 0x280, 0x300, 0, 0x80, 0x21, 1);
        tim_load_from_archive(0x22, 0x1A, 0xB2, 0x340, 0x300, 0, 0x80, 0x22, 1);
        tim_load_from_archive(0x22, 0x1B, 0xBD, 0x280, 0x300, 0x20, 0, 0x23, 1);
        tim_load_from_archive(0x22, 0x1C, 0xAD, 0x280, 0x300, 0x20, 0x40, 0x24, 1);
        tim_load_from_archive(0x22, 0x1D, 0xC0, 0x280, 0x300, 0x20, 0x80, 0x25, 1);
        tim_load_from_archive(0x22, 0x1E, 0xBA, 0x340, 0x300, 0x20, 0x80, 0x26, 1);
        tim_load_from_archive(0x22, 0x1F, 0xC4, 0x2C0, 0x300, 0, 0, 0x27, 1);
        tim_load_from_archive(0x22, 0x20, 0xB7, 0x2C0, 0x300, 0, 0x40, 0x28, 1);
        tim_load_from_archive(0x22, 0x21, 0xA3, 0x2C0, 0x300, 0, 0x80, 0x29, 1);
        tim_load_from_archive(0x22, 0x22, 0xAA, 0x340, 0x300, 0, 0xC0, 0x2A, 1);
        tim_load_from_archive(0x22, 0x23, 0xB5, 0x2C0, 0x300, 0x20, 0, 0x2B, 1);
        tim_load_from_archive(0x22, 0x24, 0xA8, 0x2C0, 0x300, 0x20, 0x40, 0x2C, 1);
        tim_load_from_archive(0x22, 0x25, 0xB1, 0x2C0, 0x300, 0x20, 0x80, 0x2D, 1);
        tim_load_from_archive(0x22, 0x26, 0xA6, 0x340, 0x300, 0x20, 0xC0, 0x2E, 1);
        tim_load_from_archive(0x22, 0x16, 0xBB, 0x380, 0x300, 0, 0xC0, 0x1E, 1);
        tim_load_from_archive(0x24, 0x28, 0x51, 0x3C0, 0x300, 0, 0xC0, 0x30, 1);
    }
#ifdef PORT_PS1
    if (port_guests_present()) {
        s32 i;

        for (i = 0; i < 2; i++) {
            guest_sprite_load(i, PORT_GUEST_SPRITES + i, 0x3C0, 0x300, i * 0x20, 0xE0, 0x32 + i, 1);
            guest_sprite_load(4 - i, PORT_GUEST_SPRITES + 2 + i, 0x380, 0x300, 0, 0xA0 + i * 14, 0xE, 0);
        }
    }
#endif
}

s32 AddPrim(s32, s32);

/* Queues the 4 sprites (descriptors 1-4) of the ranking screen banner */
void draw_ranking_banner(void)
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
    } SprDesc;
    typedef struct {
        u32 tag;
        u32 tpage;
        u8 r, g, b, code;
        s16 x, y;
        u8 u, v;
        u16 clut;
        s16 w, h;
    } SprtTpage;
    SprtTpage *p;
    SprDesc *desc;

    desc = (SprDesc *)D_803A5388;
    p = (SprtTpage *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = desc[1].tpage | 0xE1000200;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = desc[1].clut;
    p->u = desc[1].u;
    p->v = desc[1].v;
    p->w = desc[1].w;
    p->h = desc[1].h;
    p->x = 0;
    p->y = 0x14 >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
    p = (SprtTpage *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = desc[2].tpage | 0xE1000200;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = desc[2].clut;
    p->u = desc[2].u;
    p->v = desc[2].v;
    p->w = desc[2].w;
    p->h = desc[2].h;
    p->x = 0x80;
    p->y = 0x14 >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
    p = (SprtTpage *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = desc[3].tpage | 0xE1000200;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = desc[3].clut;
    p->u = desc[3].u;
    p->v = desc[3].v;
    p->w = desc[3].w;
    p->h = desc[3].h;
    p->x = 0x100;
    p->y = 0x14 >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
    p = (SprtTpage *)D_80243550;
    D_80243550 = (s32)p + 0x18;
    p->tag = 0x05000000;
    p->code = 0x64;
    p->tpage = desc[4].tpage | 0xE1000200;
    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->clut = desc[4].clut;
    p->u = desc[4].u;
    p->v = desc[4].v;
    p->w = desc[4].w;
    p->h = desc[4].h;
    p->x = 0x180;
    p->y = 0x14 >> D_802434F2;
    AddPrim(ui_ot, (s32)p);
}

void *memset(void *, s32, u32);
s32 ai_rand_range(s32);
void RotMatrixYXZ(s16 *, void *);
void ApplyMatrixLV(void *m, s32 *v0, s32 *v1);
void camera_look_angles(s32 *p, s32 *q);
s32 camera_apply_stage(u8 *);

/* Places the match camera from the per-frame camera script (D_80029FF0/D_80029CA8) around the two players */
void set_match_camera(Player *a, Player *b)
{
    typedef struct {
        s16 mode;
        s16 pad2;
        s16 rx;
        s16 ry;
        s16 rz;
        s16 drx;
        s16 dry;
        s16 drz;
        s16 dist;
        s16 ddist;
    } CamRec80179D94;
    s32 buf[10];
    s32 vec[4];
    s16 rot[4];
    s32 mat[8];
    CamRec80179D94 *rec;
    Player *near;
    s32 *target;
    s32 cnt;
    s32 r;
    s32 z;
    s16 x;

    cnt = D_80243C9C + 1;
    rec = (CamRec80179D94 *)D_80029CA8 + D_80029FF0[cnt + D_80243C98 * 4];
    D_80243C9C = cnt;
    memset(vec, 0, 0x10);
    x = a->round_result;
    near = a;
    if (x < 0) {
        near = b;
    }
    if (x < 0) {
        b = a;
    }
    target = b->cur;
    if (D_80243CA0 == 0) {
        switch (rec->mode) {
        case 0:
            target = near->cur;
            break;
        case 1:
            break;
        case 2:
        default:
            target = (s32 *)D_803A6500;
            break;
        }
    }
    if (*(s16 *)D_8024356A == 8 && D_80243C9C == 3) {
        target = near->cur;
    }
    rot[0] = rec->rx + rec->drx - ai_rand_range(rec->drx * 2);
    if (D_80243CA0 != 0 && (*(s16 *)D_8024356A != 8 || D_80243C9C != 3)) {
        rot[1] = rec->dry + (rec->ry + b->rot2 / 16) - ai_rand_range(rec->dry * 2);
    } else {
        rot[1] = rec->dry + (rec->ry + near->rot2 / 16) - ai_rand_range(rec->dry * 2);
    }
    rot[2] = rec->rz + rec->drz - ai_rand_range(rec->drz * 2);
    vec[2] = rec->dist + rec->ddist - ai_rand_range(rec->ddist * 2);
    vec[2] = vec[2] * D_8030583C[0] / 600;
    if (D_80243C9C != 0) {
        D_80243CA4 = b->rot2;
    }
    RotMatrixYXZ(rot, mat);
    ApplyMatrixLV(mat, vec, vec);
    D_803A64E0[0] = target[0] + vec[0];
    D_803A64E0[1] = target[1] + vec[1];
    D_803A64E0[2] = target[2] + vec[2];
    if (D_803A64E0[1] > -0x5DC) {
        D_803A64E0[1] = -0x5DC;
    }
    D_803A64E0[3] = target[0];
    D_803A64E0[4] = target[1];
    D_803A64E0[5] = target[2];
    if (D_803A64E0[4] < -0x708) {
        D_803A64E0[4] = -0x708;
    }
    D_803A64E0[6] = 0;
    D_803A64E0[7] = 0;
    camera_look_angles(D_803A64E0, buf);
    buf[0] %= 0x1000;
    if (buf[0] > 0x2AA) {
        buf[0] = 0x2AA;
    }
    camera_apply_stage((u8 *)buf);
}

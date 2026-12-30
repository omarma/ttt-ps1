/* Life bars of the rounds, in place of draw_life_bar() and life_bar_portrait_draw() (menus/8016AEFC.c): same state, same
 * picture. The quads are written once, in words, already at the scale of the 368-pixel screen, where port_scale_ui_ot()
 * has nothing left to do on them (PORT_UI_SCALED); those of no width are left out. */
#include "port.h"

typedef struct {
    s16 u, v, w, h;
    u8 pad[4];
    u16 tpage[3];
    u16 clut;
} TexRec;

typedef struct {                        /* char_select, from the entry of a fighter */
    s32 chr, pad0[11];
    s32 hp, pad1[3];
    s32 back, pad2[3];                  /* what is recovered at rest */
    s32 hp_max, pad3[3];
    s32 rage;
} Fighter;

extern u8 char_select[], players[], D_803A5388[];
extern s32 ui_ot;
extern s32 D_803A61F8[], D_803A6208[], D_803A6218[], D_803A6228[], D_803A6238[];
extern s32 D_803A6248[];
extern u16 D_802434F2;
s32 port_char_idx(s32 chr);

#define PLAYER_SIZE     0x1A60

static __attribute__((optimize("O2"))) void quad(const TexRec *t, u32 rgbc, u32 tpage, s32 l, s32 r, u32 top, u32 bot)
{
    u32 *p = (u32 *)D_80243550, *ot = (u32 *)ui_ot, scaled = 0, uv, u1, v0, v1;

    if (port_display_is_368()) {
        l = (l * 23 + (l >= 0 ? 16 : -16)) >> 5;
        r = (r * 23 + (r >= 0 ? 16 : -16)) >> 5;
        scaled = PORT_UI_SCALED;
    }
    if (l == r)
        return;
    D_80243550 = (u32)(p + 10);
    l &= 0xFFFF;
    r &= 0xFFFF;
    top <<= 16;
    bot <<= 16;
    uv = (u8)t->u;
    u1 = (u8)(uv + (u32)t->w);
    v0 = (u8)t->v;
    v1 = (u8)(v0 + (u32)t->h) << 8;
    v0 <<= 8;
    p[1] = rgbc;
    p[2] = top | (u32)l;
    p[3] = (u32)t->clut << 16 | v0 | uv;
    p[4] = top | (u32)r;
    p[5] = scaled | tpage << 16 | v0 | u1;
    p[6] = bot | (u32)l;
    p[7] = v1 | uv;
    p[8] = bot | (u32)r;
    p[9] = v1 | u1;
    p[0] = (*ot & 0xFFFFFF) | 9u << 24;
    *ot = (*ot & 0xFF000000) | ((u32)p & 0xFFFFFF);
}

#define GREY(g)         ((u32)(g) * 0x10101u | 0x2C000000u)

/* The frame of the portrait, then the face of the fighter who plays. */
void life_bar_portrait_draw(s32 side, s32 slot, s32 x, s32 y)
{
    const TexRec *tab = (const TexRec *)D_803A5388, *t = &tab[side * 2 + slot + 0x15];
    s32 down = D_802434F2;

    quad(t, GREY(0x83), t->tpage[0], x, x + t->w, (u32)(y >> down), (u32)((y + t->h) >> down));
    t = &tab[D_803A6248[port_char_idx(*(s32 *)(char_select + slot * 4 + side * 8))] + 0x10];
    quad(t, GREY(0x7A) | 0x02000000u, t->tpage[1], x, x + t->w, (u32)(y >> down), (u32)((y + t->h) >> down));
}

/* Bar of the fighter (side, slot): mode 1 = the one who plays. It blinks when low; behind the life, what a hit has
 * taken goes down slowly. */
void draw_life_bar(s32 side, s32 slot, s32 y, s32 mode)
{
    s32 k = side * 2 + slot, flash = 0, out = port_one ? 6 : y, *trail = &D_803A6238[k];     /* 1 ON 1: lower, not nearer the edge */
    Fighter *f = (Fighter *)(char_select + k * 4);
    const TexRec *t;
    u32 top, bot, grey;
    s32 full, w, left, right, cap0, cap1, a, b, c, d;

    if (players[side * PLAYER_SIZE + 0x112] == 1) {
        if (D_803A6228[k] == 0)
            D_803A6228[k] = 4;
        if (D_803A6228[k] >= 3) {
            D_803A6218[k] = (s32)((double)(D_803A6208[k] - f->back) * 0.4);
            D_803A6218[k] += f->back;
        } else
            D_803A6218[k] = 0;
        D_803A6228[k]--;
    } else {
        D_803A6208[k] = f->back;
        D_803A6218[k] = 0;
        D_803A6228[k] = 0;
    }
    mode *= 40;
    if (f->rage >= 0x78) {
        s32 *blink = &D_803A61F8[k];

        if (*blink == 0)
            *blink = 8;
        if (*blink >= 4) {
            flash = 1;
            if (mode != 40)
                mode = 20;
        }
        (*blink)--;
    } else
        D_803A61F8[k] = 0;

    if (f->hp < *trail)
        *trail -= f->hp_max / 400;
    if (f->hp > *trail)
        *trail = f->hp;
    if (f->hp == 0) {
        *trail = 0;
        f->back = 0;
    }
    {
        u32 key[6] = {(u32)f->hp, (u32)*trail, (u32)f->back, (u32)D_803A6218[k], (u32)(mode << 9 | flash << 8 | y), (u32)f->chr};

        if (port_ui_keep(PORT_UI_BAR + (u32)k, 0, key))
            return;
    }

    t = (const TexRec *)D_803A5388 + 2 + flash;
    grey = GREY(mode + 0x58);
    top = (u32)((0x31 - y) >> D_802434F2);
    bot = top + (0x1Bu >> D_802434F2);
    full = f->hp_max / 100;
    w = f->hp / 100 * 0xC3 / full;
    if (side == 0) {
        right = 0xD9 - out;
        left = right - w;
        cap0 = 0x10 - out;
        cap1 = cap0 + 0xC9;
        if (mode == 40)
            life_bar_portrait_draw(0, slot, cap0, 0x4F - y);
    } else {
        left = out + 0x125;
        right = left + w;
        cap0 = out + 0x11F;
        cap1 = out + 0x1E8;
        if (mode == 40)
            life_bar_portrait_draw(side, slot, out + 0x18A, 0x4F - y);
    }
    quad(t, grey, t->tpage[0], left, right, top, bot);

    w = (*trail - f->hp) / 100;
    if (w)
        w = w * 0xC3 / full;
    if (side == 0) {
        a = left - w;
        b = left;
    } else {
        a = right;
        b = a + w;
    }
    t += 2;
    quad(t, grey, t->tpage[0], a, b, top, bot);

    w = f->back / 100;                  /* what can be recovered */
    if (w)
        w = w * 0xC3 / full;
    if (side == 0) {
        d = a;
        c = right - w;
    } else {
        c = b;
        d = left + w;
    }
    t += 8;
    quad(t, grey, t->tpage[0], c, d, top, bot);
    if (D_803A6218[k] != 0) {
        w = D_803A6218[k] / 100 * 0xC3 / full;
        if (side == 0) {
            d = c;
            c = right - w;
        } else {
            c = d;
            d = left + w;
        }
        quad(t, grey, t->tpage[0], c, d, top, bot);
    }

    t -= 6;                             /* the rest of the bar, then its two ends */
    if (side == 0)
        quad(t, grey, t->tpage[0], cap0 + 6, c, top, bot);
    else
        quad(t, grey, t->tpage[0], d, cap1, top, bot);
    t += 2;
    quad(t, grey, t->tpage[0], cap0, cap0 + 8, top, bot);
    t += 2;
    quad(t, grey, t->tpage[0], cap1, cap1 + 8, top, bot);
    port_ui_kept();
}

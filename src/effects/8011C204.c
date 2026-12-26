/* Effects: functions 8011C204-8011D454 of the arcade program. */
#include "common.h"

GroundCfg *ground_cfg_get(s32 arg0);
s32 fighter_char_in_use_test(s32 a0);
void ground_build(s32);
void effects_mid_point_ground_render(Player *a, Player *b);

/* Stores arg0 modulo 15 in D_8024375C, reads the slot state, then according to it installs the effect function and
   builds the ground. */
void effects_slot_pick(s16 arg0)
{
    s16 r;
    s32 s0;
    s32 v;

    r = arg0 % 15;
    if (r < 0) {
        r += 15;
    }
    s0 = r;
    D_8024375C = s0;
    DrawSync(0);
    D_80243794 = ground_cfg_get(s0)->mode;
    v = ground_cfg_get(s0)->mode;
    switch (v) {
    case 0:
        if (fighter_char_in_use_test(0x14) != 0) {
            D_80243758 = (s32)effects_mid_point_ground_render;
            D_80243794 = 2;
        } else {
            D_80243758 = (s32)effects_mid_point_ground_render;
        }
        ground_build(s0);
        break;
    case 1:
    case 2:
        D_80243758 = (s32)effects_mid_point_ground_render;
        ground_build(r);
        break;
    }
}

typedef struct {
    u8 c[4]; /* r, g, b, extra (stored to D_8024378C / D_8024378E) */
} Col_8011C310;

typedef struct {
    Col_8011C310 c[3];
} ColSet_8011C310;

extern ColSet_8011C310 colsets_8011C310[] ALIAS("D_8001A47C");

typedef struct {
    u32 tag;
    u8 r, g, b, code;
    s16 x, y;
    s16 w, h;
} Tile_8011C310;

typedef struct {
    s16 x;
    s16 y;
    s32 c4;
    s32 c8;
    s32 cC;
    u16 w;
    u16 d;
} Mode_8011C310;

extern s32 D_802438B0[2];
s32 fighter_char_in_use_test(s32 a0);
void func_8018CA4C(void *);
void SetPolyG4_maybe(void *);
void SetShadeTex_maybe(u8 *p, s32 v);
void func_8018CA2C(void *);
void SetPolyFT4_maybe(void *);

/* Sets up the primitive tables (colours, tiles, sprites, textured quads) of the two ranking boards for screen mode
   arg0. */
void ranking_tiles_init(s32 arg0)
{
    Col_8011C310 col;
    s32 i;
    s32 j;
    s32 k;
    s32 off;   /* i * 99 tiles of 0x10 bytes in D_802E1E20 */
    s32 s;     /* cell index j * 9 + k */
    s32 half;
    u8 *p4;
    u8 *b4;
    Mode_8011C310 *m;
    s32 q;
    s32 d;

    D_80243790[0] = 0;
    if (fighter_char_in_use_test(0x14) != 0) {
        D_80243790[0] = 1;
    }
    m = (Mode_8011C310 *)(arg0 * 0x14 + (u32)D_8001A2B8);
    d = m->d;
    D_80243784 = arg0;
    D_80243760 = m->x;
    D_80243764 = m->y;
    D_80243768 = m->c4;
    D_8024376C = m->c8;
    D_80243770 = m->cC;
    D_80243778 = d;
    D_8024377C = 0x2D000 / d / 64;
    D_80243788 = D_802438B0[0];
    {
        u32 w = m->w;
        half = (s16)w;
        if (D_802438B0[0] == 0) {
            half = (s16)w >> 1;
        }
    }
    {
        u32 v = *(u16 *)(arg0 * 2 + (u32)D_8001A45C);
        s32 h2;

        D_80243774[0] = half;

        h2 = (s16)v;
        if (D_802438B0[0] == 0) {
            h2 = (s16)v >> 1;
        }
        D_80243780 = h2;
    }
    off = 0;
    b4 = D_802E2A80;
    for (i = 0; i < 2; i++) {
        p4 = b4 + i * 0x10;
        col = colsets_8011C310[D_80243784].c[1];
        D_8024378C = col.c[3];
        if (D_80243790[0] != 0) {
            p4[4] = 0;
            p4[5] = 0;
            p4[6] = 0;
        } else {
            p4[4] = col.c[0];
            p4[5] = col.c[1];
            p4[6] = col.c[2];
        }
        func_8018CA4C(p4);
        col = colsets_8011C310[D_80243784].c[2];
        D_8024378E = col.c[3];
        {
            u8 *pa = D_802E2AA0 + i * 0x10;

            pa[4] = col.c[0];
            pa[5] = col.c[1];
            pa[6] = col.c[2];
            func_8018CA4C(pa);
        }
        if (arg0 == 3) {
            u32 sb;
            u8 *pb;

            sb = (u32)D_802E49B0;
            pb = (u8 *)(sb + i * 0x24);
            sb = 0;

            pb[4] = 0x1F;
            pb[5] = 0x21;
            pb[6] = 0x70;
            pb[0xC] = 0x1F;
            pb[0xD] = 0x21;
            pb[0xE] = 0x70;
            pb[0x14] = 0;
            pb[0x15] = 0;
            pb[0x16] = 0;
            pb[0x1C] = 0;
            pb[0x1D] = 0;
            pb[0x1E] = 0;
            SetPolyG4_maybe(pb);
        } else {
            col = *(Col_8011C310 *)(D_80243784 * 0xC + (u32)D_8001A47C);
            for (j = 0; j < D_80243764; j++) {
                for (k = 0; k < 9; k++) {
                    u8 *ps;    /* tile of the cell (D_802E1E20, 0x10 bytes) */
                    u8 *bs;
                    u8 *b2;    /* textured quads D_802E2AC0, 99 * 0x28 bytes per board */
                    s32 po;    /* i * 99 * 0x28 */
                    s32 ww;
                    s32 hr;
                    s32 hh;    /* tile height: 64 in hi-res, 32 otherwise */

                    s = j * 9 + k;
                    b2 = D_802E2AC0;
                    bs = D_802E1E20;
                    po = i * 0xF78;
                    ps = &D_802E1E20[off + s * 0x10];
                    ((Tile_8011C310 *)ps)->r = col.c[0];
                    ((Tile_8011C310 *)ps)->g = col.c[1];
                    ((Tile_8011C310 *)ps)->b = col.c[2];
                    hh = 0x40;
                    do {
                    } while (0);
                    hr = D_80243788;
                    ww = hh;
                    ((Tile_8011C310 *)ps)->w = ww;
                    if (hr == 0) {
                        hh = 0x20;
                    }
                    ((Tile_8011C310 *)ps)->h = hh;
                    func_8018CA4C((u8 *)(off + (s * 0x10 + (s32)bs)));
                    if (D_80243788 != 0 && (D_80243784 != 5 || j != 3)) {
                        /* sprite cell: D_802E0870, 99 * 0x14 bytes per board */
                        u8 *b3 = D_802E0870;
                        u8 *pt = (u8 *)(i * 0x7BC + (s * 0x14 + (s32)b3));
                        u8 *qt = (u8 *)((i * 0x7BC + s * 0x14) + (s32)b3);

                        qt[4] = 0x80;
                        qt[5] = 0x80;
                        qt[6] = 0x80;
                        *(s16 *)(qt + 0x10) = 0x40;
                        *(s16 *)(qt + 0x12) = 0x40;
                        SetShadeTex_maybe(pt, 1);
                        func_8018CA2C(pt);
                    } else {
                        u8 *pu = (u8 *)(po + (s * 0x28 + (s32)b2));
                        u8 *qu = (u8 *)((po + s * 0x28) + (s32)b2);

                        qu[4] = 0x80;
                        qu[5] = 0x80;
                        qu[6] = 0x80;
                        SetShadeTex_maybe(pu, 1);
                        SetPolyFT4_maybe(pu);
                    }
                }
            }
        }
        off += 0x630;
    }
}

typedef struct {
    u32 tag;
    u8 r, g, b, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad2;
    s16 x3, y3;
    u8 u3, v3;
} PolyFT4_8011C7CC;

typedef struct {
    u32 tag;
    u8 r, g, b, code;
    s16 x, y;
    u8 u, v;
    u16 clut;
    s16 w, h;
} Sprt_8011C7CC;

typedef struct {
    u32 tag;
    u8 r, g, b, code;
    s16 x, y;
    s16 w, h;
} Tile_8011C7CC;

typedef struct {
    u8 pad[3];
    u8 len;
    u32 mode;
} DrMode_8011C7CC;

typedef struct {
    u32 tag;
    u32 pad4;
    s16 x0, y0;
    s16 pad_c, pad_e;
    s16 x1, y1;
    s16 pad_14, pad_16;
    s16 x2, y2;
    s16 pad_1c, pad_1e;
    s16 x3, y3;
    s32 pad_24;
} Quad_8011C7CC;

typedef struct {
    u8 r, g, b, pad;
} Col_8011C7CC;

typedef struct {
    s32 w0, w1;
    Col_8011C7CC c;
} Ent_8011C7CC;

extern Quad_8011C7CC quads_8011C7CC[] ALIAS("D_802E49B0");
extern Tile_8011C7CC bars_8011C7CC[] ALIAS("D_802E2A80");
extern Tile_8011C7CC bars2_8011C7CC[] ALIAS("D_802E2AA0");
extern DrMode_8011C7CC drs_8011C7CC[][99] ALIAS("D_802E17F0");
extern Sprt_8011C7CC sprs_8011C7CC[][99] ALIAS("D_802E0870");

void AddPrim(s32 ot, void *p);

/* Queues the scrolling ground of one effect slot (9-column strip of 64-pixel cells: POLY_FT4, SPRT + DR_MODE, TILE
   prims) in the ordering table. */
void ground_draw_prims(s32 arg0, s32 arg1)
{
    s32 ang;
    s32 off_x;
    s32 off_y;
    s32 cell_x;
    s32 cell_y;
    s32 ymax;
    s32 tile_tbl;
    s32 clut_tbl;
    DrMode_8011C7CC *dr_cur;
    Sprt_8011C7CC *spr_cur;
    DrMode_8011C7CC *dr;
    Sprt_8011C7CC *spr;
    s16 hdg;
    s32 ytop;
    s32 y;
    s32 lim;
    s32 x;
    s32 row;
    s32 col;
    s32 cell;
    s32 ch;
    s32 map_idx;
    u32 e;
    s32 tmp;
    s32 tp;
    s32 u;
    s32 v;
    u8 *pbase;
    u8 *tbase;

    ang = ((-arg1 & 0xFFF) << 9) / ((D_80243778 << 12) / 360);
    off_x = ang % (D_80243760 << 6);
    ymax = 0xF0 << D_80243788;
    off_y = ang % (D_8024377C << 6);
    cell_x = off_x / 64;
    cell_y = off_y / 64;
    hdg = *(s16 *)stage_camera;
    if (hdg >= 0x800) {
        hdg -= 0x1000;
    }
    ytop = (-hdg * D_80243780) / 256 + D_80243774[0];
    dr_cur = drs_8011C7CC[arg0];
    spr_cur = sprs_8011C7CC[arg0];
    tile_tbl = D_80243768;
    clut_tbl = D_8024376C;
    if (D_80243790[0] != 0) {
        u8 *bb = (u8 *)D_802E2A80;
        Tile_8011C7CC *bar = (Tile_8011C7CC *)(bb + arg0 * 0x10);

        bar->w = 0x200;
        bar->h = ymax;
        bar->x = 0;
        bar->y = 0;
        AddPrim((s32)ot_current->org + 0xFFC, bar);
        return;
    }
    if (D_80243784 == 3) {
        Quad_8011C7CC *quad;
        u8 *qb;
        u8 *bb;
        Tile_8011C7CC *bar;

        if (ytop > 0) {
            ytop = 0;
        }
        y = ytop + 0xC0;
        if (D_80243788 == 0) {
            y = ytop + 0x60;
        }
        qb = (u8 *)D_802E49B0;
        quad = (Quad_8011C7CC *)(qb + arg0 * 0x24);
        quad->x0 = 0;
        quad->y0 = ytop;
        quad->x1 = 0x200;
        quad->y1 = ytop;
        quad->x2 = 0;
        quad->y2 = y;
        quad->x3 = 0x200;
        quad->y3 = y;
        AddPrim((s32)ot_current->org + 0xFFC, quad);
        bb = (u8 *)D_802E2AA0;
        bar = (Tile_8011C7CC *)(bb + arg0 * 0x10);
        bar->w = 0x200;
        bar->x = 0;
        bar->y = y;
        bar->h = ymax * 75 / 100 - y;
        AddPrim((s32)ot_current->org + 0xFFC, bar);
        return;
    }
    if (D_80243784 == 6 || D_80243784 == 0xE) {
        u8 *bb = (u8 *)D_802E2A80;
        Tile_8011C7CC *bar = (Tile_8011C7CC *)(bb + arg0 * 0x10);

        bar->w = 0x200;
        bar->h = ymax;
        bar->x = 0;
        bar->y = 0;
        AddPrim((s32)ot_current->org + 0xFFC, bar);
        return;
    }
    if ((u32)D_80243784 < 2 || D_80243784 == 5 || D_80243784 == 0xC || D_80243784 == 0xB) {
        if (ytop > 0) {
            ytop = 0;
        }
        if (D_80243784 == 0xB) {
            lim = -0xC0;
            if (D_80243788 == 0) {
                lim = -0x60;
            }
            if (ytop < lim) {
                ytop = lim;
            }
        }
    }
    if (ytop > 0 && D_8024378C != 0) {
        u8 *bb = (u8 *)D_802E2A80;
        Tile_8011C7CC *bar = (Tile_8011C7CC *)(bb + arg0 * 0x10);

        bar->w = 0x200;
        bar->h = ytop;
        bar->x = 0;
        bar->y = 0;
        AddPrim((s32)ot_current->org + 0xFFC, bar);
    }
    y = ytop;
    for (row = 0; row < D_80243764; row++) {
        col = 0;
        x = (off_x / 64) * 64 - off_x;
        dr = dr_cur;
        spr = spr_cur;
        for (; col < 9; col++, x += 0x40) {
            tbase = (u8 *)D_802E1E20;
            pbase = (u8 *)D_802E2AC0;
            if (y >= -0x40 && y <= ymax) {
                ch = *(u8 *)(D_80243770 + (row * D_8024377C + (cell_y + col) % D_8024377C));
                cell = col + row * 9;
                tp = row * D_80243760;
                map_idx = (cell_x + col) % D_80243760 + tp;
                switch (ch) {
                case 0x31:
                    e = *(u16 *)(map_idx * 2 + tile_tbl);
                    tmp = ((e >> 12) & 3) << 8;
                    tp = ((tmp & 0x100) >> 4) | ((e >> 8) & 0xF) | ((tmp & 0x200) << 2);
                    u = (e & 7) << 5;
                    v = (e << 2) & 0xE0;
                    if (D_80243788 != 0) {
                        if (D_80243784 == 5 && row == 3) {
                            u16 cl = *(u16 *)(map_idx * 2 + clut_tbl);
                            PolyFT4_8011C7CC *poly;

                            poly = (PolyFT4_8011C7CC *)(pbase + (cell * 0x28 + arg0 * 3960));

                            poly->tpage = tp;
                            poly->u0 = u;
                            poly->v0 = v + 0x3F;
                            poly->u1 = u + 0x3F;
                            poly->v1 = v + 0x3F;
                            poly->u2 = u;
                            poly->v2 = v;
                            poly->u3 = u + 0x3F;
                            poly->v3 = v;
                            poly->x0 = x;
                            poly->y0 = y;
                            poly->x1 = x + 0x40;
                            poly->y1 = y;
                            poly->x2 = x;
                            poly->y2 = y + 0x40;
                            poly->x3 = x + 0x40;
                            poly->y3 = y + 0x40;
                            poly->clut = cl;
#ifdef PORT_PS1
                            port_addprim((void *)((s32)ot_current->org + 0xFFC), (void *)(arg0 * 3960 + (s32)(cell * 0x28 + (u32)pbase)));
#else
                            AddPrim((s32)ot_current->org + 0xFFC, (void *)(arg0 * 3960 + (s32)(cell * 0x28 + (u32)pbase)));
#endif
                        } else {
                            spr_cur++;
                            spr->clut = *(u16 *)(map_idx * 2 + clut_tbl);
                            dr->len = 1;
                            dr->mode = (tp & 0x9FF) | 0xE1000000;
                            spr->u = u;
                            spr->v = v;
                            spr->x = x;
                            spr->y = y;
                            AddPrim((s32)ot_current->org + 0xFFC, spr++);
                            dr_cur++;
#ifdef PORT_PS1
                            port_addprim((void *)((s32)ot_current->org + 0xFFC), (void *)(dr++));
#else
                            AddPrim((s32)ot_current->org + 0xFFC, dr++);
#endif
                        }
                    } else {
                        u16 cl = *(u16 *)(map_idx * 2 + clut_tbl);

                        PolyFT4_8011C7CC *poly;

                        poly = (PolyFT4_8011C7CC *)(pbase + (cell * 0x28 + arg0 * 3960));
                        poly->y2 = y + 0x20;
                        poly->y3 = y + 0x20;
                        poly->clut = cl;
                        poly->tpage = tp;
                        poly->x0 = x;
                        poly->y0 = y;
                        poly->x1 = x + 0x40;
                        poly->y1 = y;
                        poly->x2 = x;
                        poly->x3 = x + 0x40;
                        if (D_80243784 == 5 && row == 3) {
                            poly->u0 = u;
                            poly->v0 = v + 0x3F;
                            poly->u1 = u + 0x3F;
                            poly->v1 = v + 0x3F;
                            poly->u2 = u;
                            poly->v2 = v;
                            poly->u3 = u + 0x3F;
                            poly->v3 = v;
                        } else {
                            PolyFT4_8011C7CC *poly2 = (PolyFT4_8011C7CC *)(arg0 * 3960 + cell * 0x28 + (u32)pbase);

                            poly2->u0 = u;
                            poly2->v0 = v;
                            poly2->u1 = u + 0x3F;
                            poly2->v1 = v;
                            poly2->u2 = u;
                            poly2->v2 = v + 0x3F;
                            poly2->u3 = u + 0x3F;
                            poly2->v3 = v + 0x3F;
                        }
#ifdef PORT_PS1
                        port_addprim((void *)((s32)ot_current->org + 0xFFC), (void *)(arg0 * 3960 + (s32)(cell * 0x28 + (u32)pbase)));
#else
                        AddPrim((s32)ot_current->org + 0xFFC, (void *)(arg0 * 3960 + (s32)(cell * 0x28 + (u32)pbase)));
#endif
                    }
                    break;
                case 0x30: /* empty cell */
                    break;
                case 0x74: {
                    Tile_8011C7CC *tile = (Tile_8011C7CC *)(tbase + (arg0 * 0x630 + cell * 0x10));

                    tile->x = x;
                    tile->y = y;
#ifdef PORT_PS1
                    port_addprim((void *)((s32)ot_current->org + 0xFFC), (void *)(arg0 * 0x630 + (s32)(tbase + cell * 0x10)));
#else
                    AddPrim((s32)ot_current->org + 0xFFC, (void *)(arg0 * 0x630 + (s32)(tbase + cell * 0x10)));
#endif
                    break;
                }
                case 0x64: {
                    Col_8011C7CC col4;
                    Tile_8011C7CC *tile;

                    col4 = ((Ent_8011C7CC *)D_8001A47C)[D_80243784].c;
                    tile = (Tile_8011C7CC *)(tbase + (arg0 * 0x630 + cell * 0x10));
                    tile->r = col4.r;
                    tile->g = col4.g;
                    tile->b = col4.b;
                    tile->x = x;
                    tile->y = y;
#ifdef PORT_PS1
                    port_addprim((void *)((s32)ot_current->org + 0xFFC), (void *)(arg0 * 0x630 + (s32)(tbase + cell * 0x10)));
#else
                    AddPrim((s32)ot_current->org + 0xFFC, (void *)(arg0 * 0x630 + (s32)(tbase + cell * 0x10)));
#endif
                    break;
                }
                }
            }
        }
        if (D_80243788 != 0) {
            y += 0x40;
        } else {
            y += 0x20;
        }
    }
    if (y < ymax && D_8024378E != 0) {
        Tile_8011C7CC *bar;
        u8 *bb;

        if (y < 0) {
            y = 0;
        }
        bb = (u8 *)D_802E2AA0;
        bar = (Tile_8011C7CC *)(bb + arg0 * 0x10);
        bar->w = 0x200;
        bar->x = 0;
        bar->y = y;
        bar->h = ymax * 75 / 100 - y;
        AddPrim((s32)ot_current->org + 0xFFC, bar);
    }
}

GroundCfg *ground_cfg_get(s32 arg0)
{
    u32 base;

    base = (u32)D_8001A240;
    return *(GroundCfg **)(arg0 * 8 + base + 4);
}

void effects_callback_call(void) {
    ((s32 (*)()) D_80243758)();
}

s32 camera_matrix_build(u8 *, u8 *);

void effects_frame_render(s32 arg0, s32 arg1) {
#ifdef PORT_PS1
    port_frame_gpu_wait();
#endif
    camera_matrix_build(stage_camera, world_matrix);
    ((s32 (*)(s32, s32)) D_80243758)(arg0, arg1);
}

s32 camera_track_enabled_test(void)
{
    return 0x1;
}

void effects_entry_pair_load(s16 arg0)
{
    s32 *temp_v1;
    s32 t0;
    s32 t1;

    temp_v1 = (s32 *)((arg0 * 0x14) + D_8001A2B8);
    t0 = temp_v1[1];
    t1 = temp_v1[2];
    D_80243768 = t0;
    D_8024376C = t1;
}

void SetPolyGT4_maybe(u8 *p);
void SetSemiTrans_maybe(u8 *p, s32 v);
void SetShadeTex_maybe(u8 *p, s32 v);
void SetPolyGT3_maybe(u8 *p);

typedef struct { u8 b[52]; } Tile_8011D248;
typedef struct { u8 b[40]; } Edge_8011D248;
extern Tile_8011D248 tiles_8011D248[][225] ALIAS("ground_tiles");
extern Edge_8011D248 edges_8011D248[][44] ALIAS("D_802EC630");

/* Resets the floor tile records (2 groups of 225 records of 52 bytes at ground_tiles) and the edge records (2 groups
   of 44 records of 40 bytes at D_802EC630), then sets their 0x80 marks. */
void fx_init_floor_tiles(void)
{
#ifdef PORT_PS1
    DrawSync(0);
    return;
#else
    s16 a;
    s16 b;     /* tile index, then edge group */
    s16 y;

    DrawSync(0);
    for (a = 0; a < 2; a++) {
        for (b = 0; b < 225; b++) {
            SetPolyGT4_maybe(tiles_8011D248[a][b].b);
            SetSemiTrans_maybe(tiles_8011D248[a][b].b, 0);
            SetShadeTex_maybe(tiles_8011D248[a][b].b, 0);
            (tiles_8011D248[a] + b)->b[4] = 0x80;
            (tiles_8011D248[a] + b)->b[5] = 0x80;
            (tiles_8011D248[a] + b)->b[6] = 0x80;
            (tiles_8011D248[a] + b)->b[0x10] = 0x80;
            (tiles_8011D248[a] + b)->b[0x11] = 0x80;
            (tiles_8011D248[a] + b)->b[0x12] = 0x80;
            (tiles_8011D248[a] + b)->b[0x1C] = 0x80;
            (tiles_8011D248[a] + b)->b[0x1D] = 0x80;
            (tiles_8011D248[a] + b)->b[0x1E] = 0x80;
            (tiles_8011D248[a] + b)->b[0x28] = 0x80;
            (tiles_8011D248[a] + b)->b[0x29] = 0x80;
            (tiles_8011D248[a] + b)->b[0x2A] = 0x80;
        }
    }
    for (b = 0; b < 2; b++) {
        for (y = 0; y < 44; y++) {
            SetPolyGT3_maybe(edges_8011D248[b][y].b);
            SetSemiTrans_maybe(edges_8011D248[b][y].b, 0);
            SetShadeTex_maybe(edges_8011D248[b][y].b, 0);
            (edges_8011D248[b] + y)->b[4] = 0x80;
            (edges_8011D248[b] + y)->b[5] = 0x80;
            (edges_8011D248[b] + y)->b[6] = 0x80;
            (edges_8011D248[b] + y)->b[0x10] = 0x80;
            (edges_8011D248[b] + y)->b[0x11] = 0x80;
            (edges_8011D248[b] + y)->b[0x12] = 0x80;
            (edges_8011D248[b] + y)->b[0x1C] = 0x80;
            (edges_8011D248[b] + y)->b[0x1D] = 0x80;
            (edges_8011D248[b] + y)->b[0x1E] = 0x80;
        }
    }
#endif
}

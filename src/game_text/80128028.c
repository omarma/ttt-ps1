/* Arcade program, 80128028 to 80129A24: screen primitives, player messages, win and time records, Mokujin styles,
   logo. */
#include "common.h"

typedef struct {
    u32 tag;
    s32 xy0;
    u32 uv0;
    s32 xy1;
    u32 uv1;
    s32 xy2;
    u32 uv2;
    s32 xy3;
    u32 uv3;
} QuadPrim9;

/* Fills a 9-word primitive (4 xy, 4 uv words; upper halfword of each uv word halved when D_802438AC is set), links
   it into the ordering table entry ot with length 8, returns the next free primitive */
void *add_quad_prim(u32 *ot, QuadPrim9 *p, s32 xy0, s32 xy1, s32 xy2, s32 xy3, u32 uv0, u32 uv1, u32 uv2, u32 uv3)
{
    if (D_802438AC != 0) {
        uv0 = (uv0 & 0xFFFF) | ((uv0 >> 1) & 0xFFFF0000);
        uv1 = (uv1 & 0xFFFF) | ((uv1 >> 1) & 0xFFFF0000);
        uv2 = (uv2 & 0xFFFF) | ((uv2 >> 1) & 0xFFFF0000);
        uv3 = (uv3 & 0xFFFF) | ((uv3 >> 1) & 0xFFFF0000);
    }
    p->xy0 = xy0;
    p->xy1 = xy1;
    p->xy2 = xy2;
    p->xy3 = xy3;
    p->uv0 = uv0;
    p->uv1 = uv1;
    p->uv2 = uv2;
    p->uv3 = uv3;
    p->tag = (*ot & 0xFFFFFF) | 0x08000000;
    *ot = ((u32)p & 0xFFFFFF) | (*ot & 0xFF000000);
    return (u8 *)p + 0x24;
}

typedef struct {
    u32 tag;
    s32 xy0;
    u32 uv0;
    u32 w0C;
    s32 xy1;
    u32 uv1;
    u32 w18;
    s32 xy2;
    u32 uv2;
    u32 w24;
    s32 xy3;
    u32 uv3;
    u32 w30;
} QuadPrim13;

/* Fills a 13-word primitive (4 xy, 4 uv with the interlace halving of D_802438AC, three extra words, the last split
   in two halfwords), links it into ot with length 12, returns the next free primitive */
void *add_quad_prim13(u32 *ot, QuadPrim13 *p, s32 xy0, s32 xy1, s32 xy2, s32 xy3, u32 uv0, u32 uv1, u32 uv2, u32 uv3, u32 c0, u32 c1, u32 c2)
{
    u32 c = c2;

    if (D_802438AC != 0) {
        uv0 = (uv0 & 0xFFFF) | ((uv0 >> 1) & 0xFFFF0000);
        uv1 = (uv1 & 0xFFFF) | ((uv1 >> 1) & 0xFFFF0000);
        uv2 = (uv2 & 0xFFFF) | ((uv2 >> 1) & 0xFFFF0000);
        uv3 = (uv3 & 0xFFFF) | ((uv3 >> 1) & 0xFFFF0000);
    }
    p->xy0 = xy0;
    p->xy1 = xy1;
    p->xy2 = xy2;
    p->xy3 = xy3;
    p->uv0 = uv0;
    p->uv1 = uv1;
    p->uv2 = uv2;
    p->uv3 = uv3;
    p->w0C = c0;
    p->w18 = c1;
    p->w24 = c & 0xFFFF;
    p->w30 = c >> 16;
    p->tag = (*ot & 0xFFFFFF) | 0x0C000000;
    *ot = ((u32)p & 0xFFFFFF) | (*ot & 0xFF000000);
    return (u8 *)p + 0x34;
}

typedef struct {
    u32 tag;
    s32 xy0;
    u32 uv0;
    s32 xy1;
    u32 uv1;
} QuadPrim5;

/* 4-word primitive of add_quad_prim4 (tag, xy, two uv words) */
typedef struct {
    u32 tag;
    s32 xy0;
    u32 uv0;
    u32 uv1;
} QuadPrim4;

/* Fills a 5-word primitive (xy0, uv0, xy1, uv1; upper halfword of each uv word halved when D_802438AC is set), links
   it into ot with length 4, returns the next free primitive */
void *add_uv_prim(u32 *ot, QuadPrim5 *p, s32 xy0, u32 uv0, u32 uv1, s32 xy1)
{
    if (D_802438AC != 0) {
        uv0 = (uv0 & 0xFFFF) | ((uv0 >> 1) & 0xFFFF0000);
        uv1 = (uv1 & 0xFFFF) | ((uv1 >> 1) & 0xFFFF0000);
    }
    p->xy0 = xy0;
    p->uv0 = uv0;
    p->uv1 = uv1;
    p->xy1 = xy1;
    p->tag = (*ot & 0xFFFFFF) | 0x04000000;
    *ot = ((u32)p & 0xFFFFFF) | (*ot & 0xFF000000);
    return (u8 *)p + 0x14;
}

void *add_quad_prim4(s32 *arg0, QuadPrim4 *arg1, s32 arg2, u32 arg3, u32 arg4)
{
    u32 var_a3;
    u32 var_t0;

    var_a3 = arg3;
    var_t0 = arg4;
    if (D_802438AC != 0) {
        var_a3 = (var_a3 & 0xFFFF) | ((var_a3 >> 1) & 0xFFFF0000);
        var_t0 = (var_t0 & 0xFFFF) | ((var_t0 >> 1) & 0xFFFF0000);
    }
    arg1->xy0 = arg2;
    arg1->uv0 = var_a3;
    arg1->uv1 = var_t0;
    arg1->tag = (s32)((*arg0 & 0xFFFFFF) | 0x03000000);
    *arg0 = ((s32)arg1 & 0xFFFFFF) | (*arg0 & 0xFF000000);
    return (u8 *)arg1 + 0x10;
}

void *add_quad_prim4_twin(u32 *a0, u32 *a1, u32 a2, u32 a3, u32 a4)
{
    if (D_802438AC != 0) {
        a3 = (a3 & 0xFFFF) | ((a3 >> 1) & 0xFFFF0000);
        a4 = (a4 & 0xFFFF) | ((a4 >> 1) & 0xFFFF0000);
    }
    a1[1] = a2;
    a1[2] = a3;
    a1[3] = a4;
    a1[0] = (a0[0] & 0xFFFFFF) | 0x3000000;
    a0[0] = ((u32)a1 & 0xFFFFFF) | (a0[0] & 0xFF000000);
    return (u8 *)a1 + 0x10;
}

void SetDrawMode(u8 *, s32, s32, s32, void *);

/* Turns the 3-word primitive prim into a draw mode with the texture page tp, links it into the ordering table entry
   ot with length 2, returns the next free primitive */
u8 *prim_drawmode_link(u32 *ot, u32 *prim, s32 tp)
{
    SetDrawMode((u8 *)prim, 0, 1, tp, NULL);
    *prim = (*ot & 0xFFFFFF) | 0x02000000;
    *ot = ((u32)prim & 0xFFFFFF) | (*ot & 0xFF000000);
    return (u8 *)prim + 0xC;
}

typedef struct {
    u16 x, y;
    u16 w, h;
} DrawRect;

void SetDrawArea(void *p, DrawRect *r);

/* Sets a DR_AREA primitive for r (in interlaced mode D_802438AC: y halved plus the field offset D_802434D8, h
   halved, r restored after), links it into ot, returns the next primitive */
void *prim_drawarea_link(u32 *ot, u32 *prim, DrawRect *r)
{
    s32 y;
    s32 h;

    if (D_802438AC != 0) {
        y = (s16)r->y;
        h = (s16)r->h;
        r->y = D_802434D8 + (y >> 1);
        r->h = h >> 1;
        SetDrawArea(prim, r);
        r->y = y;
        r->h = h;
    } else {
        SetDrawArea(prim, r);
    }
    *prim = (*ot & 0xFFFFFF) | 0x02000000;
    *ot = ((u32)prim & 0xFFFFFF) | (*ot & 0xFF000000);
    return (u8 *)prim + 0xC;
}

/* Scales the three 8-bit components of the colour rgb by k / 256, each clamped to 0xFF */
u32 scale_rgb(u32 rgb, u32 k)
{
    u32 r;
    u32 g;
    u32 b;

    r = rgb & 0xFF;
    r = r * k >> 8;
    g = rgb >> 8;
    if (r >= 0x100) {
        r = 0xFF;
    }
    g = g & 0xFF;
    g = g * k >> 8;
    b = rgb >> 16;
    if (g >= 0x100) {
        g = 0xFF;
    }
    b = b & 0xFF;
    b = b * k >> 8;
    if (b >= 0x100) {
        b = 0xFF;
    }
    return r | (g << 8) | (b << 16);
}

/* X & 0x1FF folded back above 0xFF (0..255..0) */
u32 triangle_wave_9bit(u32 x)
{
    x &= 0x1FF;
    if (x >= 0x100) {
        x = 0x1FF - x;
    }
    return x;
}

void text_printf();
s32 player_join_timer_seconds_get(s32 arg0);
s32 draw_text_scaled(s32, s32, s32, s32, s32, s32);
void snd_play_cue_pos_gated(s32, s32, s32, s32);

extern s16 D_8001E884_t[] ALIAS("D_8001E884");
extern const s16 D_8001E88C_t[] ALIAS("D_8001E88C");

typedef struct {
    u8 mode;            /* 0x00 */
    u8 pad1[0x2B];
    s32 count;          /* 0x2C */
    u8 pad30[4];
    s32 time;           /* 0x34 */
    u8 pad38[4];
    s32 time_total;     /* 0x3C */
} MsgBlock_80128558;

/* Draws the message of player n for the kind chosen by player_message_kinds (0 none, 1 continue/credits, 2 press
   start, 3 entry, 4 wins and the total time mm:ss.cc of the record) */
void player_message_draw(u8 *arg0, s32 n, s32 kind)
{
    s32 y;
    s32 h;
    u32 total;
    u32 min;
    u32 sec;
    u32 cs;
    s32 count;

    y = D_8001E884_t[n];
    h = 0x18;
    if (((MsgBlock_80128558 *)arg0)->mode == 1) {
        text_printf(D_8001E890, 2, 0, 0xCB, 0x104);
    }
    switch (kind) {
    case 0:
        break;
    case 1:
        draw_text_scaled((s32)D_8001E8A4, D_8001E88C_t[n], 0x1B0, 0, player_join_timer_seconds_get(n), 0x14);
    case 2:
        if (D_80243580[0] != 0xC) {
            snd_play_cue_pos_gated(n, ((s16 *)D_8001E888)[n], h, 3);
        }
        break;
    case 3:
        text_printf(D_8001E890, 2, 0, y + 0x20, h);
        break;
    case 4:
        total = ((MsgBlock_80128558 *)arg0)->time + ((MsgBlock_80128558 *)arg0)->time_total;
        count = ((MsgBlock_80128558 *)arg0)->count + 1;
        if (total > 0x57E3F) {
            cs = 99;
            sec = 59;
            min = 99;
        } else {
            cs = (total % 60) * 100 / 60;
            {
                u32 q = total / 60;
                sec = q % 60;
                min = q / 60;
            }
        }
#ifdef PORT_PS1
        {
            u32 key[6] = {(u32)count, count < 8 || (*(s32 *)vsync_stamp & 0x20), (u32)y};

            if (port_ui_keep(PORT_UI_TEXT, 7, key))
                goto kept;
        }
#endif
        if (count < 8 || (*(s32 *)vsync_stamp & 0x20)) {
            text_printf(D_8001E834, 0, 0, y, h, count);
        } else {
            text_printf(D_8001E848, 0, 0, y, h);
        }
        text_printf(D_8001E858, 5, 0, y + 0x7F, h - 2, y + 0xA0);
#ifdef PORT_PS1
        port_ui_kept();
    kept:
#endif
        text_printf(D_8001E868, 5, 0, y + 0x68, h, min, y + 0x88, sec, y + 0xAB, cs);
        break;
    }
}

void player_message_draw(u8 *, s32, s32);

/* For each player, chooses the message kind (0-4) from the mode block D_802FE218 and the per-player flags, then
   draws it with player_message_draw */
void player_message_kinds(void)
{
    GameMode *m;
    s32 i;
    s32 mode;

    m = (GameMode *)D_802FE218;
    i = 0;
    do {
        mode = 0;
        switch (m->mode) {
        case 0:
            switch (m->players) {
            case 0:
                break;
            case 1:
                if (i == m->human_side) {
                    mode = 2;
                    if ((&human_players_maybe)[i] != 0) {
                        mode = 4;
                    }
                } else {
                    mode = 3;
                    if (m->unk_0B == 0) {
                        if (D_80243574 != 0) {
                            mode = 0;
                            if (m->unk_0C == 0) {
                                mode = 3;
                            }
                        } else {
                            mode = 0;
                            if (m->unk_0C == 0) {
                                mode = 2;
                                if (((u16 *)&D_802434C8)[i] != 0) {
                                    mode = 1;
                                }
                            }
                        }
                    }
                }
                break;
            case 2:
#ifdef PORT_PS1
                if (port_vs)            /* nobody is out: the selection comes again */
                    break;
#endif
                if (m->result != 0) {
                    if (m->result != 3 && m->loser == i && (*(s32 *)vsync_stamp & 0x18)) {
                        mode = 3;
                    }
                }
                break;
            }
            break;
        case 1:
            mode = 2;
            break;
        }
        player_message_draw(m, i, mode);
        i++;
    } while (i < 2);
}

void text_wins_set(void)
{
    s32 var_v0;
    s32 v1;

    v1 = D_802434FA;
    var_v0 = v1 < 0x3E8;
    if (v1 != 0) {
        D_80242FBC = (s32) *win_streak_side_maybe;
        var_v0 = v1 < 0x3E8;
    } else {
        D_80242FBC = 0;
    }
    if (var_v0 == 0) {
        D_80242FC0 = 0x3E7;
        return;
    }
    D_80242FC0 = v1;
}

s32 draw_text_scaled(s32, s32, s32, s32, s32, s32);

void text_wins_draw_maybe(void)
{
    s32 n;
    s32 f;
    u8 *rec;

    n = D_80242FC0;
    if (n != 0) {
        f = D_80242FBC != 0;
        if (n < 2) {
            rec = D_8001E814;
        } else if (n < 0xA) {
            rec = D_8001E81C;
        } else if (n < 0x64) {
            rec = D_8001E824;
        } else {
            rec = D_8001E82C;
        }
        draw_text_scaled(*(s32 *)rec, *(u16 *)(rec + (f << 1) + 4), 0x1B0, 0, n, 0x14);
    }
}

void string_copy_end(u8 *arg0, u8 *arg1);
void sort_records_w1(void *keys, s32 n, s32 order);
void eep_record1_save_set(void);

typedef struct {
    u8 a;
    u8 b;
    u16 score;
    u8 name[4];
    u8 c;
    u8 pad;
} RankEntry_80128A90;

typedef struct {
    s32 idx;
    s32 score;
} RankKey_80128A90;

static inline s32 rank_of_80128A90(s32 score)
{
    RankEntry_80128A90 *e;
    s32 i;

    e = (RankEntry_80128A90 *)D_802FDFF8;
    for (i = 0; i < 10; i++, e++) {
        if (e->score < score) {
            return i + 1;
        }
    }
    return 0;
}

/* Inserts (score, a, b, name, c) into the 10-entry ranking D_802FDFF8 when the score qualifies (sorted by
   sort_records_w1); returns 1 when inserted */
s32 ranking_wins_insert_named(s32 score, s32 a, s32 b, u8 *name, s32 c)
{
    RankEntry_80128A90 tmp[11];
    RankKey_80128A90 keys[11];
    RankEntry_80128A90 *s;
    RankEntry_80128A90 *d;
    RankKey_80128A90 *k;
    RankKey_80128A90 *k2;
    RankEntry_80128A90 *o;
    s32 sc;
    s32 i;

    if (rank_of_80128A90(score) == 0) {
        return 0;
    }
    k = keys;
    s = (RankEntry_80128A90 *)D_802FDFF8;
    d = tmp;
    for (i = 0; i < 10; i++, s++, d++, k++) {
        d->a = s->a;
        d->b = s->b;
        sc = s->score;
        d->score = sc;
        string_copy_end(d->name, s->name);
        d->c = s->c;
        k->idx = i;
        k->score = sc;
    }
    d->a = a;
    d->b = b;
    d->score = score;
    o = (RankEntry_80128A90 *)D_802FDFF8;
    string_copy_end(d->name, name);
    d->c = c;
    k->idx = i;
    k->score = score;
    k2 = keys;
    sort_records_w1((RankKey_80128A90 *)((s32)k2 + ((((s32)k2) << 8) & 0xFF) + ((((s32)k2) << 9) & 0xFF) + ((((s32)k2) << 10) & 0xFF) + ((((s32)k2) << 11) & 0xFF) + ((((s32)k2) << 12) & 0xFF) + ((((s32)k2) << 13) & 0xFF) + ((((s32)k2) << 14) & 0xFF) + ((((s32)k2) << 15) & 0xFF) + ((((s32)k2) << 16) & 0xFF)), 11, 0);
    for (i = 0; i < 10; k2++, i++) {
        {
            s32 idx = k2->idx;
            RankEntry_80128A90 *tb = tmp;
            d = &tb[idx];
        }
        o[i].a = d->a;
        o[i].b = d->b;
        o[i].score = d->score;
        string_copy_end(o[i].name, d->name);
        o[i].c = d->c;
    }
    D_802FE0BC[0] = 1;
    eep_record1_save_set();
    return 1;
}

void string_copy_end(u8 *arg0, u8 *arg1);

#ifndef RECORD12_DEFINED
#define RECORD12_DEFINED
/* 12-byte records of D_802FE05C (8 of them) */
typedef struct {
    s32 value;
    u16 w4;
    u8 b6;
    u8 b7;
    u8 b8;
    u8 b9;
    u8 padA[2];
} Record12;
#endif

typedef struct {
    u32 time;
    u8 chr;
    u8 b5;
    u8 name[6];
} BestTime_80128C6C;

typedef struct {
    BestTime_80128C6C *last;         /* 0x000 */
    u8 pad4[4];
    BestTime_80128C6C best[34];      /* 0x008 (D_802FDE60) */
    u8 pad1A0[0x64];
    Record12 rec[8];        /* 0x204 (D_802FE05C) */
    u16 f264;
    u8 flags;               /* 0x266 */
    u8 f267;
    u8 f268;
} BestBoard_80128C6C;

static inline s32 best_check_80128C6C(Record12 *out)
{
    BestBoard_80128C6C *g;
    u32 sum;
    s32 i;
    Record12 *r;
    s32 w4;
    s32 b6;
    s32 b8;
    s32 b7;
    s32 b9;

    sum = 0;
    g = (BestBoard_80128C6C *)D_802FDE58;
    r = g->rec;
    w4 = g->rec[7].w4;
    b6 = g->rec[7].b6;
    b8 = g->rec[7].b8;
    b7 = g->rec[7].b7;
    b9 = g->rec[7].b9;
    for (i = 0; i < 8; i++, r++) {
        if (w4 != r->w4 || b6 != r->b6) {
            return 0;
        }
        if (b8 != r->b8) {
            return 0;
        }
        sum += r->value;
    }
    out->w4 = w4;
    out->value = sum;
    out->b6 = b6;
    out->b7 = b7;
    out->b8 = b8;
    out->b9 = b9;
#ifdef PORT_PS1
    if (b6 >= 34) {         /* no best time for the guest characters */
        return 0;
    }
#endif
    {
        s32 off = b6 * 12;
        return sum < *(u32 *)(off + (u32)D_802FDE60);
    }
}

/* When the 8 records of the board all have the same character/costume, sums their times and, if better than
   best[b6], stores it (default name D_80242FD4) and returns 1 */
s32 best_time_update(void)
{
    Record12 tmp;
    BestBoard_80128C6C *g;
    BestTime_80128C6C *e;
    s32 ok;
    s32 b8;

#ifdef PORT_PS1
    if (!port_rules.records)
        return 0;
#endif
    ok = best_check_80128C6C(&tmp);
    if (ok == 0) {
        return 0;
    }
    {
        g = (BestBoard_80128C6C *)D_802FDE58;
        g->f264 = 0;
        g->flags |= 1;
        e = &g->best[tmp.b6];
        b8 = tmp.b8;
        g->last = e;
        g->f268 = tmp.b6;
        g->f267 = tmp.w4;
        e->chr = tmp.b6;
        e->b5 = b8;
        e->time = tmp.value;
        string_copy_end(e->name, D_80242FD4);
    }
    return 1;
}

void string_copy_end(u8 *arg0, u8 *arg1);
void sort_records_w1(void *keys, s32 n, s32 order);

typedef struct {
    u8 a;
    u8 b;
    u16 score;
    u8 name[4];
    u8 c;
    u8 pad;
} RankEntry2_80128DB8;

typedef struct {
    s32 idx;
    s32 score;
} RankKey2_80128DB8;

static inline s32 rank_of2_80128DB8(s32 score)
{
    RankEntry2_80128DB8 *e;
    s32 i;

    e = (RankEntry2_80128DB8 *)D_802FDFF8;
    for (i = 0; i < 10; i++, e++) {
        if (e->score < score) {
            return i + 1;
        }
    }
    return 0;
}

typedef struct {
    u8 pad0[4];
    RankEntry2_80128DB8 *newest;     /* 0x004 */
    u8 pad8[0x198];
    RankEntry2_80128DB8 rank[10];    /* 0x1A0 (D_802FDFF8) */
    u8 pad204[0x60];
    u16 f264;
    u8 flags;               /* 0x266 */
    u8 who;                 /* 0x267 */
    u8 who_a;               /* 0x268 */
} RankBoard_80128DB8;

static inline RankBoard_80128DB8 *board_set_80128DB8(RankBoard_80128DB8 *board, s32 who, s32 a)
{
    board->f264 = 1;
    board->who = who;
    board->who_a = a;
    return board;
}

/* Same insertion into the ranking of the board D_802FDE58 (+0x1A0 = D_802FDFF8) with the default name D_80242FD4;
   remembers the new entry at +4 and sets flag 2 at +0x266 */
s32 ranking_wins_insert_pending(s32 who, s32 a, s32 b, s32 score, s32 c)
{
    RankEntry2_80128DB8 tmp[11];
    RankKey2_80128DB8 keys[11];
    RankBoard_80128DB8 *g;
    RankEntry2_80128DB8 *s;
    RankEntry2_80128DB8 *d;
    RankKey2_80128DB8 *k;
    RankKey2_80128DB8 *k2;
    s32 sc;
    s32 i;

#ifdef PORT_PS1
    if (!port_rules.records)
        return 0;
#endif
    if (rank_of2_80128DB8(score) == 0) {
        return 0;
    }
    k = keys;
    g = board_set_80128DB8((RankBoard_80128DB8 *)D_802FDE58, who, a);
    s = g->rank;
    d = tmp;
    for (i = 0; i < 10; i++, s++, d++, k++) {
        d->a = s->a;
        d->b = s->b;
        sc = s->score;
        d->score = sc;
        string_copy_end(d->name, s->name);
        d->c = s->c;
        k->idx = i;
        k->score = sc;
    }
    d->a = a;
    d->b = b;
    d->score = score;
    string_copy_end(d->name, D_80242FD4);
    d->c = c;
    k->idx = i;
    k->score = score;
    k2 = keys;
    sort_records_w1(k2, 11, 0);
    for (i = 0; i < 10; i++) {
        sc = k2[i].idx;
        d = &tmp[sc];
        s = &g->rank[i];
        if (sc == 10) {
            g->newest = s;
        }
        s->a = d->a;
        s->b = d->b;
        s->score = d->score;
        string_copy_end(s->name, d->name);
        s->c = d->c;
    }
    g->flags |= 2;
    return 1;
}

void records_clear(void)
{
    s32 var_a0;
    Record12 *p;

    p = (Record12 *)D_802FE05C;
    var_a0 = 0;
    do {
        var_a0 += 1;
        p->value = 0;
        p->w4 = 0;
        p->b6 = 0;
        p->b7 = 0;
        p->b8 = 0;
        p->b9 = 0;
    } while (var_a0 < 8);
}

#ifndef RECORD12_DEFINED
#define RECORD12_DEFINED
typedef struct {
    s32 value;
    u16 w4;
    u8 b6;
    u8 b7;
    u8 b8;
    u8 b9;
    u8 padA[2];
} Record12;
#endif

/* Fills the 12-byte record i of D_802FE05C (word at 0 summed by sum_records_capped, halfword at 4, four bytes at
   6-9) */
void set_record(s32 i, s32 b6, s32 b7, s32 b8, s32 b9, s32 w4, s32 value)
{
    Record12 *r;

    r = &((Record12 *)D_802FE05C)[i];
    r->value = value;
    r->w4 = w4;
    r->b6 = b6;
    r->b7 = b7;
    r->b8 = b8;
    r->b9 = b9;
}

/* Sums the first word of the first n (at most 8) 12-byte records of D_802FE05C, capped at 359999 frames, the largest
   time that can be shown (99 min 59 s and 59 frames) */
s32 sum_records_capped(s32 n)
{
    s32 *p;
    s32 i;
    s32 sum;

    p = (s32 *)D_802FE05C;
    sum = 0;
    if (n >= 9) {
        n = 8;
    }
    for (i = 0; i < n; i++, p += 3) {
        sum += *p;
    }
    if (sum > 0x57E3F) {
        sum = 0x57E3F;
    }
    return sum;
}

s32 records_sum_all_capped(void)
{
    s32 temp_v0;
    s32 var_a1;
    s32 var_v1;
    u8 *var_a0;

    var_a0 = D_802FE05C;
    var_a1 = 0;
    var_v1 = 7;
    do {
        var_v1 -= 1;
        temp_v0 = *(s32 *)var_a0;
        var_a0 += 0xC;
        var_a1 += temp_v0;
    } while (var_v1 >= 0);
    if (var_a1 > 0x57E3F) {
        var_a1 = 0x57E3F;
    }
    return var_a1;
}

s32 best_time_name_pending_test(void)
{
    return D_802FE0BE & 1;
}

s32 ranking_wins_position_get(s32 arg0)
{
    s32 var_v1;
    RankEntry_80128A90 *var_a1;

    var_a1 = (RankEntry_80128A90 *)D_802FDFF8;
    var_v1 = 0;
loop_1:
    if ((s32) var_a1->score >= arg0) {
        var_v1 += 1;
        var_a1++;
        if (var_v1 >= 0xA) {
            return 0;
        }
        goto loop_1;
    }
    return var_v1 + 1;
}

void ranking_view_mode_init(void)
{
    *D_802FE0BC = 2;
}

u16 champion_side_get_maybe(void)
{
    return D_802FE0B4[0];
}

#ifndef RECORD12_DEFINED
#define RECORD12_DEFINED
typedef struct {
    s32 value;
    u16 w4;
    u8 b6;
    u8 b7;
    u8 b8;
    u8 b9;
    u8 padA[2];
} Record12;
#endif

/* Copies the 12-byte record i of D_802FE05C to dst; returns 1 when i >= 8 (no record), 0 otherwise */
s32 get_record(Record12 *dst, s32 i)
{
    Record12 *r;

    if (i < 8) {
        r = (Record12 *)D_802FE05C + i;
        dst->value = r->value;
        dst->w4 = r->w4;
        dst->b6 = r->b6;
        dst->b7 = r->b7;
        dst->b8 = r->b8;
        dst->b9 = r->b9;
        return 0;
    }
    return 1;
}

#ifndef RECORD12_DEFINED
#define RECORD12_DEFINED
typedef struct {
    s32 value;
    u16 w4;
    u8 b6;
    u8 b7;
    u8 b8;
    u8 b9;
    u8 padA[2];
} Record12;
#endif

/* 1 when the 8 records of D_802FE05C all have the halfword at 4 and the bytes at 6 and 8 of the first one */
s32 records_all_same(void)
{
    Record12 *r;
    u8 *p;
    s32 i;
    u16 w4;
    u8 b6;
    u8 b8;

    r = (Record12 *)D_802FE05C;
    do {
        i = 1;
    } while (0);
    p = &r[1].b8;
    w4 = r[0].w4;
    b6 = r[0].b6;
    b8 = r[0].b8;
loop:
    if (w4 != *(u16 *)(p - 4) || b6 != p[-2]) {
    fail:
        return 0;
    }
    if (b8 != p[0]) {
        goto fail;
    }
    i++;
    p += 12;
    if (i < 8) {
        goto loop;
    }
    return 1;
}

s32 char_record_get(s32 n)
{
#ifdef PORT_PS1
    if (n >= PORT_COSTUMES) {
#else
    if (n >= 0x118) {
#endif
        n = 0x110;
    }
    return ((s32 *)char_variants)[n];
}

s32 char_record_lookup(s32 arg0, s32 arg1)
{
    s32 var_a0;

    var_a0 = (arg0 * 8) | arg1;
#ifdef PORT_PS1
    if (var_a0 >= PORT_COSTUMES) {
#else
    if (var_a0 >= 0x118) {
#endif
        var_a0 = 0x110;
    }
    return *(s32 *)((var_a0 * 4) + char_variants);
}

s32 flag_array_copy(u8 *, u8 *);
s32 flag_array_clear(u8 *);

void char_roster_sets_init(void)
{
    flag_array_copy(D_8001EBD4, D_802FE178);
    flag_array_copy(D_8001EBD4, D_802FE1C8);
    flag_array_clear(D_802FE1A0);
    flag_array_clear(D_802FE1F0);
}

s32 flag_array_clear(u8 *);
s32 flag_byte_set_on(u8 *, s32);
s32 flag_array_overlap_test(u8 *, u8 *);
s32 flag_array_union_set(u8 *, u8 *, u8 *);

void char_roster_add_maybe(s32 arg0)
{
    u8 sp10[0x28];

    if (arg0 < 0x22) {
        flag_array_clear(sp10);
        flag_byte_set_on(sp10, arg0);
        if (flag_array_overlap_test(D_8001EBF8, sp10) != 0) {
            flag_array_union_set(sp10, D_802FE178, D_802FE178);
        }
    }
}

s32 flag_array_clear(u8 *);
s32 flag_byte_set_on(u8 *, s32);
s32 flag_array_overlap_test(u8 *, u8 *);
s32 flag_array_union_set(u8 *, u8 *, u8 *);

void char_roster_bonus_add_maybe(s32 arg0)
{
    u8 buf[0x28];

    if (arg0 < 0x22) {
        flag_array_clear(buf);
        flag_byte_set_on(buf, arg0);
        if (flag_array_overlap_test(D_8001EBF8, buf) != 0) {
            if (flag_array_overlap_test(D_802FE178, buf) != 0) {
                flag_array_union_set(buf, D_802FE1A0, D_802FE1A0);
            }
        }
    }
}

s32 char_costume_id_pack(s32 arg0, s32 arg1)
{
    if (arg0 < 0x22) {
        if (arg1 < 8) {
            goto end;
        }
    }
    arg0 = 0x22;
    arg1 = 0;
end:
    return (arg0 << 3) | arg1;
}

s32 f_ret(void) ALIAS("game_rand");
s16 f_ct(s32, s32) ALIAS("char_table_of");

#ifdef PORT_PS1
/* The arcade draws another style each time Mokujin / Tetsujin enters, a tag included: its moves and animations are
   all in ROM. Here they come from the disc, so the style is drawn once per round and kept for the round:
   mokujin_styles_draw() before a match (match_load) and before each following round (mokujin_round_load), then
   mokujin_pick_moveset() gives the style of the round to whoever loads the fighter.
   Unknown follows the same rule in a player's team, with the styles the arcade gives her (not 11, 14 to 17, 20 to
   22, 27 and 29). Alone, as the last opponent, she fills both places of the team, starts each round with her own
   moves and changes during it (src/port/unknown.c). */
extern u8 mokujin_style[4];                     /* src/port/memory.c: move table; fighters 0-1: side 0, 2-3: side 1 */

/* Unknown without a partner: only the last opponent, who fills both places of the team. In 1 ON 1 she is a fighter
 * like the others, as on the PS2: the life of everybody, no recovery. */
int port_unknown_alone(int side)
{
    const s32 *sel = (const s32 *)char_select + side * 2;

    return !port_one && sel[0] == 0x21 && sel[1] == 0x21;
}

/* k: place in char_select */
static int style_drawn(s32 k)
{
    const s32 *sel = (const s32 *)char_select;

    return sel[k] == 0xF || (sel[k] == 0x21 && (port_one ? fight_human_mask >> (k >> 1) & 1 : sel[k ^ 1] != 0x21));
}

int port_table_at(int k)
{
    const s32 *sel = (const s32 *)char_select;
    s32 v = sel[k] * 8 + (sel[4 + k] & 7);

    return style_drawn(k) ? mokujin_style[k] : f_ct(v, sel[k]);
}

int mokujin_styles_draw(void)
{
    s32 allowed[10], k, i, n, changed = 0;
    const s32 *sel = (const s32 *)char_select;  /* 4 characters, then 4 costumes */

    for (k = 0; k < 4; k++) {
        if (port_one && (k & 1)) {      /* the copy */
            mokujin_style[k] = mokujin_style[k - 1];
            continue;
        }
        if (!style_drawn(k))
            continue;
        if (sel[k] == 0x21) {
            do {
                i = (f_ret() & 0xFFF) % 0x21;
            } while (i < 0x20 && (0x2873C800u >> i & 1) != 0);
        } else {
            flag_array_intersect_set(D_802FE178, D_8001EC1C, allowed);
            n = (f_ret() & 0xFFF) % flag_array_count(allowed);
            for (i = 0; i < 0x22; i++)
                if (flag_byte_get(allowed, i) != 0 && n-- == 0)
                    break;
        }
        i = f_ct(i << 3, i);
        changed |= mokujin_style[k] != i;
        mokujin_style[k] = (u8)i;
    }
    return changed;
}

void mokujin_pick_moveset(Player *p)
{
    const s32 *sel = (const s32 *)char_select;
    s32 k, own = (p->slot & 1) * 2;

    if (p->character != 0xF && p->character != 0x21)
        return;
    /* The win pose of a pair puts the partner in the slot of the other side: the costume tells who it is. */
    for (k = 0; k < 4; k++)
        if (sel[own ^ k] == p->character && style_drawn(own ^ k) && (sel[4 + (own ^ k)] & 7) == (p->id_costume & 7))
            break;
    if (k == 4 && p->character == 0x21)
        return;
    p->table = mokujin_style[k < 4 ? own ^ k : own];
}
#else
void mokujin_pick_moveset(Player *a0)
{
    s32 sp10[10];
    s32 n;
    s32 rem;
    s32 i;
    s32 cnt;
    s32 a1;
    s32 raw;

    if (a0->character == 0xF) {
        flag_array_intersect_set(D_802FE178, D_8001EC1C, sp10);
        n = flag_array_count(sp10);
        raw = f_ret();
        i = 0;
        rem = (raw & 0xFFF) % n;
        cnt = 0;
loop:
        if (flag_byte_get(sp10, i) != 0) {
            if (cnt == rem) {
                a1 = i;
                goto done;
            }
            cnt++;
        }
        i++;
        if (i < 0x22) {
            goto loop;
        }
        a1 = 0;
done:
        a0->table = f_ct(a1 << 3, a1);
    }
}
#endif

s32 char_table_of(s32);
s32 fighter_model_id_set(void *);

void fighter_character_set(Player *arg0, s32 arg1, s32 arg2)
{
    u32 base;
    s32 temp_v0;
    s32 temp_a2;

    temp_a2 = arg2 & 7;
    temp_v0 = (arg1 << 3) + temp_a2;
    arg0->character = arg1;
    arg0->id_costume = temp_v0;
    arg0->table = char_table_of((s16)temp_v0);
    base = (u32)char_variants;
    arg0->voice_id = *(u8 *)(*(s32 *)((arg0->id_costume << 2) + base) + 8);
    fighter_model_id_set(arg0);
}

u8 costume_hit_fx_set_get(s32 a0)
{
    return ((u8 **)char_variants)[a0][0xA];
}

s32 flag_byte_set_on(u8 *, s32);
s32 flag_array_overlap_test(u8 *, u8 *);
s32 flag_array_union_set(u8 *, u8 *, u8 *);
s32 flag_array_clear(u8 *);

void char_roster_ext_add_maybe(s32 arg0)
{
    s32 buf[10];

    if (arg0 < 0x22) {
        flag_array_clear((u8 *)buf);
        flag_byte_set_on((u8 *)buf, arg0);
        if (flag_array_overlap_test(D_8001EBF8, (u8 *)buf) != 0) {
            flag_array_union_set((u8 *)buf, D_802FE1C8, D_802FE1C8);
        }
    }
}

void char_costume_avail_load_maybe(void)
{
    flag_array_copy(D_8001EC88, D_802FE1F0);
}

void game_mode_char_set_maybe(s32 arg0)
{
    GameMode *p;

    p = (GameMode *)D_802FE218;
    if (!(arg0 < 0x22)) {
        arg0 = 0x22;
    }
    p->unk_1D = arg0;
    p->unk_1C = 0;
}

s32 start_press_check(void);
void *add_quad_prim4(s32 *arg0, QuadPrim4 *arg1, s32 arg2, u32 arg3, u32 arg4);
void h8_slots_send_state1(void);
void logo_title_images_load(void);
u32 *fade_draw(u32 *ot, u32 *p, s32 n);
void eep_pending_update(void);
void draw_grey_sprite_frame(void);
s32 AddPrim(s32, s32);

typedef struct {
    u32 tag;
    u32 tpage;
    u8 r, g, b, code;
    s16 x, y;
    u8 u, v;
    u16 clut;
    u16 w, h;
} Sprite_80129620;

/* Boot logo state machine (fade in with fade_draw, wait, fade out, then the attract or the next mode); draws the
   logo sprite each frame; returns 1 when a credit starts the game */
s32 logo_sequence(void)
{
    u8 *g;
    Sprite_80129620 *p;
    u32 mode;
    u8 *tim;
    s32 ot;

    g = &D_802430B0;
    if (g[0] != 0 && D_80243580[0] >= 3 && start_press_check() != 0) {
        return 1;
    }
    switch (D_80243580[0]) {
    case 0:
    case 1:
#ifdef PORT_PS1
        port_card_logo(D_80243580[0], g[0] == 0 ? 2 : g[1]);
#endif
        D_80243550 = (s32)add_quad_prim4((s32 *)ui_ot, (void *)D_80243550, 0x60000000, 0, 0x1E00200);
        D_80243580[0]++;
        return 0;
    case 2:
#ifdef PORT_PS1
        port_card_write();
#endif
        D_80243522[0] = 1;
        h8_slots_send_state1();
        if (g[0] == 0) {
            g[1] = 2;
            g[2] = 4;
            g[3] = 0;
            g[0] = 1;
        }
        if (g[2] == 1 || g[2] == 3) {
            if (g[3] >= 2) {
                g[3] = 2;
            }
        } else {
            g[3] = 0;
        }
        logo_title_images_load();
        if (g[3] < 2) {
            g[3] = 2;
        }
        if (g[1] != 2) {
            goto reset;
        }
        if (g[5] == 1) {
            goto reset;
        }
        if (g[5] == 3) {
            goto reset;
        }
        if (D_802434DA == 3) {
            D_80243580[0] = 9;
            goto wait;
        }
        state_timer_maybe = 0;
        D_80243580[0] = 3;
        goto fade_in;
    case 9:
    wait:
        state_timer_maybe = 180;
        D_80243580[0] = 10;
    case 10:
        draw_grey_sprite_frame();
        if (--state_timer_maybe <= 0) {
            state_timer_maybe = 0;
            D_80243580[0] = 3;
        }
        return 0;
    case 3:
    fade_in:
        D_80243550 = (s32)fade_draw((u32 *)(ui_ot + 0x1C), (u32 *)D_80243550, state_timer_maybe * 8);
        if (++state_timer_maybe >= 0x21) {
            D_80243580[0] = 4;
            state_timer_maybe = *(s32 *)vsync_stamp;
        }
        break;
    case 4:
        eep_pending_update();
        D_80243580[0] = 5;
    case 5:
        if ((u32)(*(s32 *)vsync_stamp - state_timer_maybe) >= 0x5B) {
            state_timer_maybe = 0x20;
            D_80243580[0] = 6;
        }
        break;
    case 6:
        if (--state_timer_maybe <= 0) {
            state_timer_maybe = 0;
            D_80243580[0] = 7;
        }
        D_80243550 = (s32)fade_draw((u32 *)(ui_ot + 0x1C), (u32 *)D_80243550, state_timer_maybe * 8);
        break;
    case 7:
    reset:
        D_80243550 = (s32)add_quad_prim4((s32 *)(ui_ot + 0x1C), (void *)D_80243550, 0x60000000, 0, 0x1E00200);
        D_80243580[0] = 0;
        *(s16 *)D_8024356A = g[1];
    case 8:
        break;
    }
    mode = 0xE1000200;
    tim = D_803A5388;
    p = (Sprite_80129620 *)D_80243550;
    D_80243550 = (s32)(p + 1);
    p->tag = 0x05000000;
    p->code = 0x64;
    {
        u32 tp = *(u16 *)(tim + 0xC0);

        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->tpage = tp | mode;
    }
    p->clut = *(u16 *)(tim + 0xC6);
    p->u = tim[0xB4];
    p->v = tim[0xB6];
    p->w = *(u16 *)(tim + 0xBC);
    ot = ui_ot;
    {
        u16 h = *(u16 *)(tim + 0xBE);
        u16 sh = D_802434F2;

        p->x = 0xBE;
        p->y = 0xE6 >> sh;
        p->h = h;
    }
    return AddPrim(ot, (s32)p);
}

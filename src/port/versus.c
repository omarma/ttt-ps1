/* VS BATTLE, as on the PS2: two players, two fighters each, then a handicap each and the stage; after the match, the
 * wins of both sides and the selection again, with the same handicaps and the same stage. 1 ON 1 VS is the same with one
 * fighter each: port_vs and port_one together.
 *
 * The choice of the fighters is the arcade's (menus/8016AEFC.c), without its countdown. This file adds what follows it,
 * and the look of the PS2's screen: only with pictures, letters and sounds of the arcade, and plain colours. The rest of
 * the mode is in the match (game_text/80129A24.c). The whole file is linked in the overlay of the character select. */
#include "common.h"

s32 draw_text_scaled(const char *s, s32 x, s32 y, s32 palette, s32 n, s32 size);
s32 text_width(const char *s, s32 n, s32 size);
void sound_slot_play(s32 id, s32 a);
s32 tim_load_from_archive(s32 archive, u16 mode, s32 idx, s16 x, s16 y, s16 cx, s16 cy, u16 w, u8 flag);

#define ENTRY(f)    f##__ovl
#define PAD_OK      0x83E0                      /* Start and the five buttons */
#define PICKED(side) (((s32 *)char_select)[0x78 / 4 + (side)])  /* fighters chosen */
#define GOLD        0x30C0F8
#define STAGES      16                          /* RANDOM is the last one */

enum { FIGHTERS, HANDICAP, DONE };
static u8 step[2], slide[2], stage, stage_set, frames;

/* In the order of the PS2, whose five other stages the arcade does not have. */
static const u8 stage_ids[STAGES] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 13, 11, 12, 14, PORT_STAGE_ANY};
static const char stage_names[] =               /* one after the other, without a table of addresses */
    "PAUL\0" "LAW\0" "YOSHIMITSU\0" "XIAOYU\0" "HWOARANG\0" "LEI\0" "OGRE\0" "SCHOOL\0"
    "JIN\0" "NINA\0" "EDDY-A\0" "EDDY-B\0" "KING\0" "HEIHACHI\0" "UNKNOWN\0" "RANDOM";

#define both (human_players_maybe != 0 && D_80243566 != 0)

/* Before the fighters: who plays. In free play, everybody whose pad is plugged in; the others can still come in with
 * Start, as in the arcade. With coins, those who have paid. */
void ENTRY(versus_open)(void)
{
    u32 pads = port_pads_there() & (port_one ? 3 : 15), seats;      /* 1 ON 1: without partners */
    s32 side;

    if (D_802FE218[0xA] == 0) {                 /* first selection since the menu of the modes */
        port_wins[0] = port_wins[1] = port_wins[2] = 0;
        port_handicap[0] = port_handicap[1] = 100;
        stage = STAGES - 1;
        D_802FE218[5] = 1;                      /* a draw in the last round ends the match */
    }
    step[0] = step[1] = FIGHTERS;
    stage_set = 0;
    for (side = 0; side < 2 && D_80243834[0] != 0; side++) {
        seats = (pads >> side & 1) | (pads >> (side + 2) & 1) << 1;
        (&human_players_maybe)[side] = (&D_80243528)[side] = seats != 0;
        if (seats) {
            ((s32 *)D_80243BE0)[side] = seats == 2;     /* first of its two seats, bit mask of those that play */
            ((s32 *)D_80243BE8)[side] = seats;
        }
    }
}

/* The arcade keeps nine stages only for a team of two among the characters 3, 15 and 26 (arcade_state_step). */
static u32 stages_open(void)
{
    const s32 *chr = (const s32 *)char_select;
    s32 i, n;
    u32 open = 0xFFFF;

    for (i = 0; i < 4; i += 2) {
#define LIMITED(c) ((c) == 3 || (c) == 0xF || (c) == 0x1A)
        n = LIMITED(chr[i]) + LIMITED(chr[i + 1]);
        if (n == 2 && chr[i] != chr[i + 1])
            open = 1u << PORT_STAGE_ANY | 0x48F7;
    }
    return open;
}

/* Each frame, after the choice of the fighters. Returns 1 once everything is chosen. */
s32 ENTRY(versus_step)(void)
{
    s32 side, move, turn = 1, v;

    frames++;
    for (side = 0; side < 2; side++) {
        s32 held = ((s32 *)&D_80243538)[side], ok = ((s32 *)pad_pressed)[side] & PAD_OK;

        if ((&human_players_maybe)[side] == 0 || PICKED(side) != 2) {
            step[side] = FIGHTERS;
            continue;
        }
        move = (held >> 10 & 1) - (held >> 11 & 1);
        switch (step[side]) {
        case FIGHTERS:
            step[side] = HANDICAP;
            break;
        case HANDICAP:
            if (side == 0)                      /* both bars grow outwards */
                move = -move;
            if (move == 0)
                move = ((held >> 13 & 1) - (held >> 12 & 1)) * 10;
            v = port_handicap[side] + move;
            v = v < 1 ? 1 : v > 150 ? 150 : v;
            if (v != port_handicap[side])
                sound_slot_play(0x113, 0x15);
            port_handicap[side] = (u8)v;
            if (ok) {
                step[side] = DONE;
                sound_slot_play(0x112, 0x15);
            }
            break;
        case DONE:                              /* the first one ready turns the stages, then both */
            if (stage_set || !both)
                break;
            if (ok) {
                stage_set = 1;
                sound_slot_play(0x112, 0x15);
            } else if (move) {
                turn = move;
                stage = (u8)(stage + move) % STAGES;
                sound_slot_play(0x113, 0x15);
            }
            break;
        }
    }
    while (!(stages_open() >> stage_ids[stage] & 1)) {
        stage = (u8)(stage + turn) % STAGES;
        stage_set = 0;
    }
    port_stage = stage_ids[stage];
    return step[0] == DONE && step[1] == DONE && stage_set;
}

/* Select, on the pad of a side: its handicap is taken back, and the stage with it; 0 when it had not chosen it. */
s32 ENTRY(versus_back)(s32 side)
{
    if (step[side] != DONE)
        return 0;
    step[side] = HANDICAP;
    stage_set = 0;
    D_80243C60[0] = 0x5A;                       /* the wait before the match starts again */
    D_80243574 = 0;
    sound_slot_play(0x113, 0x15);
    return 1;
}

/* The screen of the PS2: the logo of the title behind a blue glass, the grid, and for each side the names, the pictures
 * and the handicap of its team. Lines of the arcade (480) but where it says so. */
#define GLASS       0xB03010                    /* its colour in the middle of the screen, black at both ends */
#define LOGO_LIGHT  0x505050
#define GREY        0x808080
#define FIRST_LINE  10                          /* lines of the PS1 */
#define END_LINE    238
#define LOGO_UP     20                          /* its last line is behind the grid */
#define TEAM_Y      334
#define BAR_LINE    199
#define BAR         2                           /* its sprites: life, more than 100, none, both ends */

/* A packet of n words at the head of an ordering table, behind what is already there. */
static u32 *packet(s32 table, u32 n)
{
    u32 *p = (u32 *)D_80243550, *ot = (u32 *)table;

    p[0] = n << 24 | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)p & 0xFFFFFF);
    D_80243550 = (s32)(p + n + 1);
    return p + 1;
}

static void rect(s32 table, s32 rgb, s32 x, s32 y, s32 w, s32 h)
{
    u32 *p = packet(table, 3);

    p[0] = 0x60000000 | rgb;
    p[1] = (u32)y >> 1 << 16 | (x & 0xFFFF);
    p[2] = (u32)h >> 1 << 16 | (u32)w;
}

/* Light added to the picture, from the colours of the left or upper side to those of the other one; lines of the PS1. */
static void glow(s32 table, s32 x0, s32 y0, s32 x1, s32 y1, u32 c0, u32 c1, u32 c2, u32 c3)
{
    u32 *p = packet(table, 9);

    p[0] = 0xE1000220;
    p[1] = 0x3A000000 | c0;
    p[2] = (u32)y0 << 16 | (u32)x0;
    p[3] = c1;
    p[4] = (u32)y0 << 16 | (u32)x1;
    p[5] = c2;
    p[6] = (u32)y1 << 16 | (u32)x0;
    p[7] = c3;
    p[8] = (u32)y1 << 16 | (u32)x1;
}

static void picture(s32 table, u32 tpage, u32 rgb, s32 x, s32 line, u32 clut_uv, s32 w, s32 h)
{
    u32 *p = packet(table, 5);

    p[0] = 0xE1000200 | tpage;
    p[1] = 0x64000000 | rgb;
    p[2] = (u32)line << 16 | (u32)x;
    p[3] = clut_uv;
    p[4] = (u32)h << 16 | (u32)w;
}

/* The loads of the portraits (menus/8016AEFC.c), in the order of the arcade: sprite; picture for each of the two heights
   of the screen; page of the video memory, 0x10: right half, 0x20 a step of 64 lines; palette, 0x40 and 0x80: from
   archive 0x24 for each height. */
static const u8 face_loads[36][5] = {
    {0x8B, 0xCF, 0xBF, 0x08, 0x0A}, {0x8C, 0xC6, 0xB6, 0x28, 0x0B}, {0x8D, 0xC8, 0xB8, 0x48, 0x0C}, {0x8E, 0xA0, 0xB3, 0x0D, 0x0D},
    {0x8F, 0xD5, 0xC5, 0x18, 0x0E}, {0x90, 0xCC, 0xBC, 0x38, 0x0F}, {0x91, 0x99, 0xAC, 0x58, 0x10}, {0x92, 0x52, 0x50, 0x1D, 0xD1},
    {0x93, 0x96, 0xA9, 0x09, 0x12}, {0x94, 0x9C, 0xAF, 0x29, 0x13}, {0x95, 0x9D, 0xB0, 0x49, 0x14}, {0x96, 0xA1, 0xB4, 0x2D, 0x15},
    {0x97, 0x94, 0xA7, 0x19, 0x16}, {0x98, 0x98, 0xAB, 0x39, 0x17}, {0x99, 0xCE, 0xBE, 0x59, 0x18}, {0xAB, 0x92, 0xA5, 0x3D, 0x2A},
    {0x9B, 0x9B, 0xAE, 0x0A, 0x1A}, {0x9C, 0xD2, 0xC2, 0x2A, 0x1B}, {0x9D, 0x91, 0xA4, 0x4A, 0x1C}, {0x9E, 0x9F, 0xB2, 0x4D, 0x1D},
    {0x9F, 0xCD, 0xBD, 0x1A, 0x1E}, {0xA0, 0x9A, 0xAD, 0x3A, 0x1F}, {0xA1, 0xD0, 0xC0, 0x5A, 0x20}, {0xA2, 0xCA, 0xBA, 0x5D, 0x21},
    {0xA3, 0xD4, 0xC4, 0x0B, 0x22}, {0xA4, 0xC7, 0xB7, 0x2B, 0x23}, {0xA5, 0x90, 0xA3, 0x4B, 0x24}, {0xA6, 0x97, 0xAA, 0x6D, 0x25},
    {0xA7, 0xA2, 0xB5, 0x1B, 0x26}, {0xA8, 0x95, 0xA8, 0x3B, 0x27}, {0xA9, 0x9E, 0xB1, 0x5B, 0x28}, {0xAA, 0x93, 0xA6, 0x7D, 0x29},
    {0xAD, 0x53, 0xC3, 0x56, 0x6B}, {0x9A, 0xCB, 0xBB, 0x6E, 0x19}, {0xAE, 0xD1, 0xC1, 0x7E, 0x2C}, {0xAC, 0x54, 0x51, 0x6F, 0xED},
};

void ENTRY(select_faces_load)(void)
{
    s32 low = D_802434F2 != 0, k;
    const u8 *f;

    for (f = face_loads[0]; f < face_loads[36]; f += 5)
        tim_load_from_archive(f[4] & (low ? 0x80 : 0x40) ? 0x24 : 0x22, f[0], f[1 + low], (f[3] & 15) << 6, 0x300,
                              (f[3] & 0x10) << 1, (f[3] >> 5) << 6, f[4] & 0x3F, 1);
    if (!port_vs)
        return;
    for (k = 0; k < 4; k++)                     /* the logo, where the moving background goes (port/menus_lists.h) */
        tim_load_from_archive(0x23, k, 0x30 + k, k * 0x40, 0x200, 0, 0, 0, 1);
    for (k = 0; k < 5; k++)                     /* the life bar of the fight, at its own place; both ends: one palette */
        tim_load_from_archive(0x24, BAR + k, k, 0x300, 0, k * 4, 0x30, k < 4 ? k + 1 : 4, 0);
}

/* What stands behind everything: whole on the first two pictures, then only what is under the grid, which stays. */
void ENTRY(versus_ground)(s32 whole)
{
    s32 table = D_802434FC, k, top = whole ? FIRST_LINE : (20 + 0xD7 + VERSUS_DOWN) / 2, v = top - FIRST_LINE + LOGO_UP;

    for (k = 0; k < 4 && whole; k++) {          /* seen between the portraits */
        s32 wide = k == 1 || k == 2 || (k == 3 && port_guests_present());

        rect(table, GREY, wide ? 44 : 86, 16 + VERSUS_DOWN + k * 54, wide ? 422 : 338, 56);
    }
    glow(table, 0, 124, 512, END_LINE, GLASS, GLASS, 0, 0);
    if (whole)
        glow(table, 0, FIRST_LINE, 512, 124, 0, 0, GLASS, GLASS);
    for (k = 0; k < 3; k++)
        picture(table, 0x98 + k, LOGO_LIGHT, k * 128, top, 0x78000000 | (u32)v << 8, 128, 228 - v);
    if (whole)
        picture(table, 0x9B, LOGO_LIGHT, 384, top, 0x78000000 | (u32)v << 8, 128, 128 - v);
    v = whole ? 0 : v - 128;
    picture(table, 0x9D, LOGO_LIGHT, 384, FIRST_LINE - LOGO_UP + 128 + v, 0x78000000 | (u32)v << 8, 128, 100 - v);
    rect(table, 0, 0, top * 2, 512, (END_LINE - top) * 2);
}

static void centred(const char *s, s32 x, s32 y, s32 palette, s32 n, s32 size)
{
    draw_text_scaled(s, x - text_width(s, n, size) / 2, y, palette, n, size);
}

/* A piece of the life bar, stretched to w dots. */
static void bar_piece(s32 k, s32 x, s32 w)
{
    const u16 *d = (const u16 *)D_803A5388 + 10 * (BAR + k);
    u32 *p, uv = (u32)d[1] << 8 | d[0], left = (u32)x & 0xFFFF, right = (u32)(x + w) & 0xFFFF;

    if (w <= 0)
        return;
    p = packet(ui_ot, 9);
    p[0] = 0x2C808080;
    p[1] = (u32)BAR_LINE << 16 | left;
    p[2] = (u32)d[9] << 16 | uv;
    p[3] = (u32)BAR_LINE << 16 | right;
    p[4] = (u32)d[6] << 16 | (uv + d[2]);
    p[5] = (u32)(BAR_LINE + 13) << 16 | left;
    p[6] = uv + (27 << 8);
    p[7] = (u32)(BAR_LINE + 13) << 16 | right;
    p[8] = uv + (27 << 8) + d[2];
}

/* The life of a side: as in the fight up to 100, in yellow above; both bars grow outwards. */
static void bar_draw(s32 side, s32 v)
{
    s32 x = side ? 360 + slide[1] : 32 - slide[0], k, from = 0;

    for (k = 0; k < 3; k++) {
        s32 to = (k == 0 ? v < 100 ? v : 100 : k == 1 ? v : 150) * 4 / 5;

        bar_piece(k, side ? x + from : x + 120 - to, to - from);
        if (to > from)
            from = to;
    }
    bar_piece(3, x - 6, 8);
    bar_piece(4, x + 120, 8);
}

/* Beside "SCENE"; lines of the PS1. */
static void arrow(s32 base, s32 point)
{
    u32 *p = packet(ui_ot, 4);

    p[0] = 0x20000000 | GOLD;
    p[1] = 147u << 16 | (u32)base;
    p[2] = 156u << 16 | (u32)base;
    p[3] = 151u << 16 | (u32)point;
}

/* A fighter of a team: the one chosen, the one under the cursor (the frame shines), or a question mark. */
static void team_draw(s32 side)
{
    const s32 *cursor = (const s32 *)D_803A62D0 + 8 + side * 9;     /* state, character */
    s32 m, x, id, shine = frames & 31;

    if (shine > 15)
        shine = 31 - shine;
    for (m = 0; m < 2 - port_one; m++) {
        const u16 *d;
        s32 frame = 0x606060, light = 0x808080;

        id = 0x23;
        if ((&human_players_maybe)[side] == 0)
            ;                                   /* nobody yet: question marks */
        else if (PICKED(side) > m)
            id = ((s32 *)char_select)[side * 2 + m];
        else if (PICKED(side) == m && cursor[0] == 1) {
            id = cursor[1];
            frame = (0x50 + shine * 11) * 0x10101;
            if (m && id == ((s32 *)char_select)[side * 2])
                light = 0x404040;               /* already in the team */
        }
        d = (const u16 *)D_803A5388 + 10 * (PORT_IS_GUEST(id) ? PORT_GUEST_SPRITES + id - PORT_CHAR_DRB : 0x8B + id);
        x = side ? 342 + m * 44 : 128 - m * 44;
        picture(ui_ot, d[6], light, x, TEAM_Y / 2, (u32)d[9] << 16 | (u32)d[1] << 8 | d[0], 40, 26);
        rect(ui_ot, frame, x - 2, TEAM_Y - 2, 44, 56);
        /* the line under its name */
        if (side)
            glow(ui_ot, 312 + m * 44, (VERSUS_NAMES + 14) / 2 - m * 9, 472, (VERSUS_NAMES + 18) / 2 - m * 9,
                 0xC0C0C0, 0, 0xC0C0C0, 0);
        else
            glow(ui_ot, 40, (VERSUS_NAMES + 14) / 2 - m * 9, 200 - m * 44, (VERSUS_NAMES + 18) / 2 - m * 9,
                 0, 0xC0C0C0, 0, 0xC0C0C0);
    }
}

/* What does not move on the screen; the first two: the title of each mode. */
static const struct {
    const char *s;
    u16 x, y;
    u8 palette, win, size;                      /* win: of port_wins, for "$" */
} texts[] = {
    {"VS BATTLE SELECT", 256, 0x28, 0, 0, 0x14}, {"1 ON 1 VS SELECT", 256, 0x28, 0, 0, 0x14},
    {"$", 226, 0x14C, 13, 0, 0x18}, {"-", 256, 0x14C, 13, 0, 0x18}, {"$", 286, 0x14C, 13, 1, 0x18},
    {"DRAW", 256, 0x168, 0, 0, 0x10}, {"$", 256, 0x179, 13, 2, 0x10},
};

/* In place of the countdown. */
void ENTRY(versus_draw)(void)
{
    s32 side, v, size, blink = frames & 4 ? 13 : 0;

    for (v = 0; v < 7; v++)
        if (v != !port_one)
            centred(texts[v].s, texts[v].x, texts[v].y, texts[v].palette, port_wins[texts[v].win], texts[v].size);
    for (side = 0; side < 2; side++) {
        team_draw(side);
        if (step[side] == FIGHTERS) {
            slide[side] = 160;
            continue;
        }
        if (slide[side])                        /* the bar comes in from the edge */
            slide[side] -= 16;
        v = port_handicap[side];
        centred("#%", side ? 318 + slide[side] : 194 - slide[side], 401, step[side] == HANDICAP ? blink : 0, v, 0x14);
        bar_draw(side, v);
    }
    if (both && (step[0] == DONE || step[1] == DONE)) { /* PRESS START is there for a missing player */
        const char *name = stage_names;

        for (v = stage; v; )
            if (*name++ == 0)
                v--;
        centred("SCENE", 256, 0x126, 0, 0, 0x10);
        for (size = 0x12; text_width(name, 0, size) > 104; size--)
            ;                                   /* between the names of the fighters */
        centred(name, 256, 0x137, stage_set ? 0 : blink, 0, size);
        if (!stage_set && frames & 16) {
            arrow(212, 204);
            arrow(300, 308);
        }
    }
}

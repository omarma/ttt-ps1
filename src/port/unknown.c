/* Unknown, the last opponent, changes style during the rounds.
 *
 * The arcade gives her any of 23 move tables each time: they are all in ROM. Here the moves, the animations and the
 * sounds of the match must be in memory before the first round. So one or two styles are drawn when the match loads,
 * and she goes from one to the other, or back to her own, until its end.
 *
 * Which ones fit depends on the team of the player. The answers are worked out beforehand and
 * kept in the overlay file: one row of bits a team, the only one read. */
#include "port.h"
#include "port_ps1.h"

#define UNKNOWN         0x21
#define TRUE_OGRE       0x14
#define FIRE            35u             /* the class of True Ogre, whose fire takes a page of VRAM */
#define STYLES          22u             /* bits of a row: each style alone, then the pairs (i, j), i < j */
#define BITS            (STYLES + STYLES * (STYLES - 1u) / 2u)
#define NONE            0xFFu
#define TABLES          0x65E637FFu     /* the move tables of the styles, in order: a bit each */

extern const u32 rules_STYLES[];        /* ovl_gen.s: place in the overlay file, size */
extern s32 char_select[];
extern u16 fight_human_mask;
s32 game_rand(void);

u8 match_styles, style_tables[2];
static u8 drawn[2];                     /* for the whole match, whatever Mokujin becomes */

OVL_MATCH static int has(const u32 *row, u32 i)
{
    return row[i >> 5] >> (i & 31u) & 1u;
}

OVL_MATCH static u8 style_of(u32 i)
{
    u32 t;

    for (t = 0; !(TABLES >> t & 1u) || i--; t++)
        ;
    return (u8)t;
}

/* One of the bits set in [from, to), at random, or `to`. */
OVL_MATCH static u32 choose(const u32 *row, u32 from, u32 to)
{
    u32 i, n = 0;

    for (i = from; i < to; i++)
        n += (u32)has(row, i);
    if (n == 0)
        return to;
    n = ((u32)game_rand() >> 16) % n;
    for (i = from; !has(row, i) || n--; i++)
        ;
    return i;
}

OVL_MATCH static u32 class_at(s32 k)
{
    return char_select[k] == TRUE_OGRE ? FIRE : (u32)port_table_at(k);
}

/* Before the moves of a match are chosen: her styles for this match. again: Mokujin has changed in the team of the
 * player, and what no longer fits is left out for the round. */
OVL_MATCH void OVL_ENTRY(unknown_styles)(s32 again)
{
    u32 row[8], at[2], a, b, i, j;
    s32 side;

    match_styles = 0;
    for (side = 0; side < 2; side++)
        if (port_one ? char_select[side * 2] == UNKNOWN && !(fight_human_mask >> side & 1) : port_unknown_alone(side))
            break;
    if (side == 2)
        return;
    a = class_at((side ^ 1) * 2);
    b = class_at((side ^ 1) * 2 + 1);
    if (a > b) {
        i = a;
        a = b;
        b = i;
    }
    at[0] = rules_STYLES[0] + (b * (b + 1u) / 2u + a) * sizeof(row);
    at[1] = sizeof(row);
    ovl_read(at, row);

    if (!again) {
        drawn[0] = drawn[1] = NONE;
        j = choose(row, STYLES, BITS);
        if (j < BITS) {
            for (i = 0, j -= STYLES; j >= STYLES - 1u - i; i++)
                j -= STYLES - 1u - i;
            drawn[1] = (u8)(i + 1u + j);
        } else
            i = choose(row, 0, STYLES);
        if (i < STYLES)
            drawn[0] = (u8)i;
    }
    i = drawn[0];
    j = drawn[1];
    if (j != NONE && !has(row, STYLES + i * (2u * STYLES - 1u - i) / 2u + j - i - 1u)) {
        if (!has(row, i))
            i = j;
        j = NONE;
    }
    if (i == NONE || !has(row, i))
        return;
    match_styles = (u8)(side + 1);
    style_tables[0] = style_of(i);
    style_tables[1] = j == NONE ? NONE : style_of(j);
}

/* The tables of the match are known: her styles take the second place of her side, where she would be her own partner,
 * and a fifth one. */
OVL_MATCH void unknown_styles_place(void)
{
    if (match_styles == 0)
        return;
    match_tables[match_styles * 2u - 1u] = style_tables[0];
    if (style_tables[1] != NONE)
        match_tables[match_places++] = style_tables[1];
}

/* What the fighter in place i has to do with the one in place j: 1 for its partner (itself, for Unknown), 2 for an
 * opponent, else 0. */
OVL_MATCH u32 place_tie(u32 i, u32 j)
{
    u32 lone = match_styles - 1u, a = i == 4u ? lone : i >> 1, b = j == 4u ? lone : j >> 1;

    if (a != b)
        return 2u;
    return j == (a == lone ? i : i ^ 1u);
}

/* In the middle of a round (fighter_move_advance): another of her styles, the arcade's char_variant_pick(). */
s32 unknown_style_next(s32 side, s32 table)
{
    u32 n = match_places - 2u, i;

    if (match_styles != side + 1)
        return table;
    for (i = 0; i < n - 1u; i++)
        if (match_tables[i < 2u ? (u32)side * 2u + i : 4u] == table)
            break;
    i = (i + 1u + ((u32)game_rand() >> 16) % (n - 1u)) % n;
    return match_tables[i < 2u ? (u32)side * 2u + i : 4u];
}

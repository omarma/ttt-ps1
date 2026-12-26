/* Arcade program, 8017B480 to 8017B74C: values read from the character table D_8002A47C. */
#include "common.h"

void fighter_move_history_clear(s32 arg0)
{
    s16 *var_v0_2;
    s32 var_a1;
    s32 var_v0;
    s32 var_v1;
    s32 var_a2;

    var_v0 = arg0 + 0x50;
    var_a2 = 0x12F5;
    var_a1 = 1;
    do {
        var_v1 = 0x13;
        var_v0_2 = var_v0 + 0x26;
loop_2:
        *var_v0_2 = var_a2;
        var_v1 -= 1;
        var_v0_2 -= 1;
        if (var_v1 >= 0) {
            goto loop_2;
        }
        var_a1 -= 1;
        var_v0 = arg0 + 0x78;
    } while (var_a1 >= 0);
}

s32 char_series0_get(Player *arg0)
{
    return D_8002A47C[arg0->character].unk_000[*D_80243530];
}

s32 slot_series0_get(Player *arg0)
{
    s16 t;
    u8 *q;
    u8 *p;
    s32 x;
    s32 f;
    s32 y;
    u32 d;

    t = arg0->slot;
    d = (u32)char_select;
    q = (u8 *)(t * 4 + d);
    x = *(s32 *)(q + 0x28);
    p = (u8 *)(x * 4 + t * 8 + d);
    d = (u32)D_8002A47C;
    f = D_80243530[0];
    y = *(s32 *)p;
    return *(s32 *)(y * 0x28 + f * 4 + d);
}

s32 char_series1_get(Player *arg0)
{
    return D_8002A47C[arg0->character].unk_014[*D_80243530];
}

/* Field 0x14 of the D_8002A47C entry of the resting character of arg0's slot (word 0x28 + slot * 4 of char_select) */
s32 slot_series1_get(Player *arg0)
{
    u32 base;
    s16 slot;
    s32 char_id;
    s32 *p;

    base = (u32)char_select;
    slot = arg0->slot;
    char_id = *(s32 *)(base + slot * 4 + 0x28);
    p = (s32 *)(char_id * 4 + slot * 8 + base);
    return D_8002A47C[*p].unk_014[*D_80243530];
}

/* k = 1 + rounds won by both fighters, clamped to 0..9; returns x * k * D_8019FF60[k] >> 12, rounded towards zero,
   where x comes from the D_8002A47C entry of arg0's character */
s32 scale_char_pair(Player *arg0, Player *arg1)
{
    s32 k;
    s32 lt10;
    s32 x;
    s32 v;

    k = arg0->round_wins + arg1->round_wins + 1;
    lt10 = k < 10;
    if (k < 0) {
        k = 0;
    } else if (!lt10) {
        k = 9;
    }
    x = D_8002A47C[arg0->character].unk_014[*D_80243530];
    v = x * k * ((s32 *)D_8019FF60)[k];
    if (v < 0) {
        v += 0xFFF;
    }
    return v >> 12;
}

/* Like scale_char_pair, but x comes from the D_8002A47C table indexed by the character of arg0's slot */
s32 scale_slot_char_pair(Player *arg0, Player *arg1)
{
    u32 base;
    s16 slot;
    s32 idx;
    s32 *p;
    s32 char_id;
    s32 k;
    s32 x;
    s32 v;

    base = (u32)char_select;
    slot = arg0->slot;
    idx = *(s32 *)(base + slot * 4 + 0x28);
    k = arg0->round_wins + arg1->round_wins + 1;
    p = (s32 *)(idx * 4 + slot * 8 + base);
    char_id = *p;
    if (k < 0) {
        k = 0;
    } else if (k >= 10) {
        k = 9;
    }
    x = D_8002A47C[char_id].unk_014[*D_80243530];
    v = x * k * ((s32 *)D_8019FF60)[k];
    if (v < 0) {
        v += 0xFFF;
    }
    return v >> 12;
}

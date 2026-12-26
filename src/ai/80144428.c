/* AI: functions 80144428-8014671C of the arcade program. */
#include "common.h"

s32 rand();
void ai_candidate_filter_set(void);
void ai_side_script_start(s32 idx);

/* Side to turn to (0 or 1, swapped when D_80243934 is right of D_8024392C at +0x11DC), from D_8024392C+0x2A in
   0x101..0x7FFF or 0x8001..0xFEFE; -1 when the move of D_80243934 has flag 0x400000 or fighters_distance > 7000.
   Starts the side script when found. */
static inline s32 ai_turn_side_80144428(void)
{
    Player *self;
    Player *opp;
    s32 behind;
    u16 a;
    s32 r;

    self = (u8 *)D_80243934;
    opp = (u8 *)D_8024392C;
    behind = self->head_screen_x > opp->head_screen_x;
    a = AS(u16, opp->unk_02A);
    if (!(AS(s32, self->move->attrs) & 0x400000) && (u32)fighters_distance <= 7000) {
        r = 0;
        if (a > 0x100 && a < 0x8000) {
            goto found;
        }
        r = 1;
        if (a > 0x8000 && a < 0xFEFF) {
            goto found;
        }
    }
    return -1;
found:
    if (behind) {
        r = 1 - r;
    }
    ai_side_script_start(r);
    return r;
}

s32 ai_hook_vs_1449_maybe(void)
{
    Move *mi;
    s32 act;
    s32 frame;
    s32 d;
    s32 n;
    s32 t;
    s32 r;
    AiState *q;
    Player *o;
    AiState *st;

    o = D_8024392C;
    q = (u8 *)D_80243930;
    mi = o->move;
    act = o->move_no;
    frame = o->anim_frame;
    switch (act) {
    case 0x1449:
        q->unk_0D0 = 8;
        if (frame >= 9 && frame <= 13 && q->unk_020 < 2 && !(rand() & 0x1F)) {
            ai_candidate_filter_set();
            D_80243930->unk_094 = -1;
            return 0x400;
        }
        if (frame < mi->active_start - 30) {
            st = D_80243930;
            n = st->unk_020;
            if (n < 2) {
                st->unk_094 = -1;
                return 0x400;
            }
            if (n < 3) {
                st->unk_094 -= 4;
                return 0x400;
            }
            if (D_80243934->opp_angle_diff >= 0x3800) {
                d = ai_turn_side_80144428();
                if (d == -1) {
                    return 0x400;
                }
                ai_side_script_start(d);
                return -2;
            } else {
                d = ai_turn_side_80144428();
                if (d == -1) {
                    return 0x400;
                }
                ai_side_script_start(d);
                return -2;
            }
        }
        if (frame < mi->active_start - 20) {
            if (D_80243934->opp_angle_diff >= 0x3800) {
                if (D_80243930->unk_020 < 3) {
                    return 0x400;
                }
                d = ai_turn_side_80144428();
                if ((u32)d < 2) {
                    ai_side_script_start(d);
                    return -2;
                }
                return 0x400;
            }
            n = D_80243930->unk_020;
            if (n < 3) {
                return 0;
            }
            if (n < 4) {
                return 0x400;
            }
            return ((rand() & 7) == 0) << 10;
        }
        if (frame < mi->active_end) {
            t = D_80243934->opp_angle_diff;
            if (t >= 0x6000) {
                D_80243930->unk_094 = 8;
                return 0x800;
            }
            if (t >= 0x3800) {
                if (D_80243930->unk_020 < 2) {
                    D_80243930->unk_094 = 8;
                    return 0;
                }
                return 0x400;
            }
            d = ai_turn_side_80144428();
            if (d != -1) {
                ai_side_script_start(d);
                return -2;
            }
            return (D_80243934->unk_02E == 0) << 10;
        }
        if (frame < mi->active_end + 40) {
            if (D_80243930->unk_020 < 2) {
                D_80243930->unk_094 = -1;
                return 0x400;
            }
            return ((rand() & 7) == 0) << 10;
        }
        if (D_80243930->unk_020 < 3) {
            D_80243930->unk_094 = -1;
            return 0x400;
        }
        return ((rand() & 7) == 0) << 10;
    case 0x1448:
        q->unk_0D0 = 8;
        if (frame < mi->active_start - 8) {
            Player *opp = (u8 *)D_8024392C;
            Player *self = D_80243934;
            s32 b;
            s32 a;

            b = self->head_screen_x;
            a = opp->head_screen_x;
            r = -1;
            if ((u16)(AS(u16, self->unk_02A) + 0x2000) <= 0x4000
                && !(AS(s32, self->move->attrs) & 0x400000)) {
                r = b < a;
                if ((u32)fighters_distance > 7000) {
                    r = -1;
                }
            }
            if (D_80243930->unk_020 <= 0) {
                D_80243930->unk_094 = -1;
                return 0x1400;
            }
            if (D_80243930->unk_020 < 3) {
                return 0x1400;
            }
            if (!(rand() & 7) && D_80243934->unk_02E == 0 && (u32)r < 2) {
                ai_side_script_start(r);
                return -2;
            }
            if ((rand() & 7) == 0) {
                return 0x1400;
            }
            return 0;
        }
        if (frame < mi->active_end) {
            if (D_80243934->unk_02E != 0) {
                n = q->unk_020;
                if (n < 2) {
                    u16 *tab = (u16 *)D_8001FBD4;

                    return tab[rand() & 3];
                }
                if (n < 3) {
                    return 0x1400;
                }
                if ((rand() & 7) == 0) {
                return 0x1400;
            }
            return 0;
            }
            if ((u32)fighters_distance > 7000) {
                return 0;
            }
            return 0x1400;
        }
        return -1;
    }
    return -1;
}

void ai_candidate_filter_set(void);
void ai_script_decode_a_maybe(void);
void ai_side_script_start(s32);
s32 rand();

s32 ai_hook_vs_1a5_maybe(void)
{
    s32 g;
    s32 b4;
    s32 mv;
    u16 h;
    s32 k;
    s32 r;
    s32 n;
    s32 lim;
    u8 *o;

    g = fighters_distance;
    b4 = AS(u16, D_8024392C->anim_frame) << 16;
    mv = D_8024392C->move_no;
    h = AS(u16, D_8024392C->opp_angle_diff);
    k = D_80243930->unk_2A0;
    r = -1;
    switch (mv) {
    case 0x1A5:
        if (D_80243930->unk_024 < 3) {
            D_80243930->unk_094 = r;
        }
        return -1;
    case 0x5C4:
        if (D_80243930->unk_024 >= 3) {
            goto ret400;
        }
        D_80243930->unk_0D0 = 4;
        ai_candidate_filter_set();
        D_80243930->unk_094 = r;
        goto rm1;
    case 0x5C7:
    case 0x5C8:
    case 0x5C9:
        n = D_80243930->unk_020;
        if (n <= 0) {
            u8 *mv0;

            mv0 = ((u8 *)D_8024392C->move);
            if ((b4 >> 16) < mv0[0x2C] || mv0[0x2D] < (b4 >> 16)) {
                ai_candidate_filter_set();
                D_80243930->unk_094 = r;
                D_80243930->unk_0D0 = 4;
                return -2;
            }
            goto ret0;
        }
        if ((u16)(h - 0x2000) > 0x4000) {
            r = 0x400;
            if (n >= 3) {
                D_80243930->unk_0D0 = 0xA;
                n = D_80243930->unk_020;
                lim = 2;
            } else {
                if (rand() & 7) {
                    goto ret0;
                }
                if (D_80243930->unk_328 & 0x400001) {
                    goto ret0;
                }
                ai_side_script_start(-1);
                return -2;
            }
        } else {
            D_80243930->unk_0D0 = 0x14;
            n = D_80243930->unk_020;
            if (n < 2) {
                goto stop;
            }
            r = 0x400;
            lim = 1;
        }
        if (n <= lim) {
            r = -1;
        }
        if (r < 0) {
            goto rm1;
        }
        return r;
    stop:
        ai_candidate_filter_set();
        D_80243930->unk_094 = r;
        goto rm1;
    case 0x5E0:
        return -1;
    case 0x19E:
    case 0x5A6:
        o = ((u8 *)D_8024392C->move);
        if (o[0x2C] != 0 && o[0x2D] < D_8024392C->anim_frame) {
            D_80243930->unk_094 = -1;
            return 0;
        }
        if ((s16)h > 0x1000) {
            if (D_80243930->unk_024 >= 2) {
                return 0x400;
            }
            return -1;
        }
        if (D_80243930->unk_024 >= 3 && g < 0xA8D) {
            ai_script_decode_a_maybe();
            return -2;
        }
        o = (u8 *)D_80243930;
        if (((AiState *)o)->unk_024 < 2 && k >= 0xB) {
            return -1;
        }
        if (D_80243930->unk_024 >= 3 || k < 0xB) {
            goto ret0;
        }
        ai_side_script_start(rand() & 1);
        return -2;
    case 0x5EB:
        return -1;
    case 0x5C6:
    case 0x620:
    case 0x621:
    case 0x622:
        if ((s16)h >= 0x4000) {
            if (D_80243930->unk_020 < 2) {
                D_80243930->unk_094 = -1;
            }
            return -1;
        }
        n = D_80243930->unk_020;
        if (n < 2) {
            D_80243930->unk_094 = 1;
        ret0:
            return 0;
        }
        if (n >= 3) {
        ret400:
            return 0x400;
        }
        ai_candidate_filter_set();
        D_80243930->unk_094 = -1;
        break;
    }
rm1:
    return -1;
}

s32 rand();
void ai_candidate_filter_set(void);
void ai_side_script_start(s32 idx);

/* As ai_turn_side_80144428. */
static inline s32 ai_turn_side_80144EF8(void)
{
    Player *self;
    Player *opp;
    s32 behind;
    u16 a;
    s32 r;

    self = (u8 *)D_80243934;
    opp = (u8 *)D_8024392C;
    behind = self->head_screen_x > opp->head_screen_x;
    a = AS(u16, opp->unk_02A);
    if (!(AS(s32, self->move->attrs) & 0x400000) && (u32)fighters_distance <= 7000) {
        r = 0;
        if (a > 0x100 && a < 0x8000) {
            goto found;
        }
        r = 1;
        if (a > 0x8000 && a < 0xFEFF) {
            goto found;
        }
    }
    return -1;
found:
    if (behind) {
        r = 1 - r;
    }
    ai_side_script_start(r);
    return r;
}

s32 ai_hook_vs_ba2_maybe(void)
{
    Move *mi;
    s32 act;
    s32 frame;
    s32 d;
    s32 n;
    s32 t;
    s32 r;
    AiState *q;
    Player *o;
    AiState *st;

    o = D_8024392C;
    q = (u8 *)D_80243930;
    mi = o->move;
    act = o->move_no;
    frame = o->anim_frame;
    switch (act) {
    case 0xBA2:
        q->unk_0D0 = 8;
        if (frame >= 9 && frame <= 13 && q->unk_020 < 2 && !(rand() & 0x1F)) {
            ai_candidate_filter_set();
            D_80243930->unk_094 = -1;
            return 0x400;
        }
        if (frame < mi->active_start - 30) {
            st = D_80243930;
            n = st->unk_020;
            if (n < 2) {
                st->unk_094 = -1;
                return 0x400;
            }
            if (n < 3) {
                st->unk_094 -= 4;
                return 0x400;
            }
            if (D_80243934->opp_angle_diff >= 0x3800) {
                d = ai_turn_side_80144EF8();
                if (d == -1) {
                    return 0x400;
                }
                ai_side_script_start(d);
                return -2;
            } else {
                d = ai_turn_side_80144EF8();
                if (d == -1) {
                    return 0x400;
                }
                ai_side_script_start(d);
                return -2;
            }
        }
        if (frame < mi->active_start - 20) {
            if (D_80243934->opp_angle_diff >= 0x3800) {
                if (D_80243930->unk_020 < 3) {
                    return 0x400;
                }
                d = ai_turn_side_80144EF8();
                if ((u32)d < 2) {
                    ai_side_script_start(d);
                    return -2;
                }
                return 0x400;
            }
            n = D_80243930->unk_020;
            if (n < 3) {
                return 0;
            }
            if (n < 4) {
                return 0x400;
            }
            return ((rand() & 7) == 0) << 10;
        }
        if (frame < mi->active_end) {
            t = D_80243934->opp_angle_diff;
            if (t >= 0x6000) {
                D_80243930->unk_094 = 8;
                return 0x800;
            }
            if (t >= 0x3800) {
                if (D_80243930->unk_020 < 2) {
                    D_80243930->unk_094 = 8;
                    return 0;
                }
                return 0x400;
            }
            d = ai_turn_side_80144EF8();
            if (d != -1) {
                ai_side_script_start(d);
                return -2;
            }
            return (D_80243934->unk_02E == 0) << 10;
        }
        if (frame < mi->active_end + 40) {
            if (D_80243930->unk_020 < 2) {
                D_80243930->unk_094 = -1;
                return 0x400;
            }
            return ((rand() & 7) == 0) << 10;
        }
        if (D_80243930->unk_020 < 3) {
            D_80243930->unk_094 = -1;
            return 0x400;
        }
        return ((rand() & 7) == 0) << 10;
    case 0x1A3:
        q->unk_0D0 = 8;
        if (frame < mi->active_start - 8) {
            Player *opp = (u8 *)D_8024392C;
            Player *self = D_80243934;
            s32 b;
            s32 a;

            b = self->head_screen_x;
            a = opp->head_screen_x;
            r = -1;
            if ((u16)(AS(u16, self->unk_02A) + 0x2000) <= 0x4000
                && !(AS(s32, self->move->attrs) & 0x400000)) {
                r = b < a;
                if ((u32)fighters_distance > 7000) {
                    r = -1;
                }
            }
            if (D_80243930->unk_020 <= 0) {
                D_80243930->unk_094 = -1;
                return 0x400;
            }
            if (D_80243930->unk_020 < 3) {
                return 0x400;
            }
            if (!(rand() & 7) && D_80243934->unk_02E == 0 && (u32)r < 2) {
                ai_side_script_start(r);
                return -2;
            }
            return ((rand() & 7) == 0) << 10;
        }
        if (frame < mi->active_end) {
            if (D_80243934->unk_02E != 0) {
                n = q->unk_020;
                if (n < 2) {
                    u16 *tab = (u16 *)D_8001FBDC;

                    return tab[rand() & 3];
                }
                if (n < 3) {
                    return 0x1400;
                }
                return ((rand() & 7) == 0) << 10;
            }
            if ((u32)fighters_distance > 7000) {
                return 0;
            }
            return 0x1400;
        }
        return -1;
    }
    return -1;
}

s32 rand();

s32 ai_hook_own_key3(void)
{
    s32 r;
    s32 lt;

    r = rand();
    {
        AiState *q = (u8 *)D_80243930;

        {
            s32 t;

            t = r & 0xFFF;
            lt = t < q->unk_356;
        }
        if (q->unk_094 > 0) {
            return -1;
        }
    }
    if (!lt) {
        return -1;
    }
    if ((rand() & 7) == 0) {
        AiState *q = (u8 *)D_80243930;

        if ((q->unk_334 & 2) && q->unk_020 < 3) {
            Player *p = (u8 *)D_8024392C;

            if (p->in_air == 0 && p->unk_11E == 0) {
                Player *o = D_80243934;

                if (o->move->active_start == 0 && q->unk_2A0 >= 9
                    && o->unk_02E == 0 && p->unk_02E == 0 && ai_move_reachable(0x3D)) {
                    s32 k = (rand() & 0xFFF) % 3;

                    ai_script_start(D_8001FC1E + k * 14);
                    D_80243930->unk_14C = 1;
                    return -2;
                }
            }
        }
    }
    {
        AiState *q = (u8 *)D_80243930;

        if ((q->unk_334 & 1) && q->unk_020 < 2) {
            Player *p = (u8 *)D_8024392C;

            if (p->unk_11E == 0) {
                Player *o = D_80243934;

                if (o->move->active_start == 0 && q->unk_2A0 >= 9
                    && o->unk_02E == 0 && p->unk_02E == 0 && ai_cancel_to_400000_exists_maybe()) {
                    ai_script_start(D_8001FC02 + (rand() & 1) * 14);
                    return -2;
                }
            }
        }
    }
    {
        AiState *q = (u8 *)D_80243930;
        Player *p;
        Player *o;

        if (q->unk_29C == 0) {
            return -1;
        }
        if (q->unk_020 >= 2) {
            return -1;
        }
        p = (u8 *)D_8024392C;
        if (p->unk_02E != 0 && p->unk_02E != 2) {
            return -1;
        }
        o = (u8 *)D_80243934;
        if (o->unk_02E != 0) {
            return -1;
        }
        if (p->unk_11E != 0) {
            return -1;
        }
        if (o->move->active_start != 0) {
            return -1;
        }
        if (q->unk_2A0 < 9) {
            return -1;
        }
        if (q->unk_0C8 != 0) {
            return -1;
        }
    }
    if (ai_cancel_to_400000_exists_maybe() == 0) {
        return -1;
    }
    ai_script_start(D_8001FBE6 + (rand() & 1) * 14);
    return -2;
}

s32 rand();
void ai_candidate_filter_set(void);
void ai_side_script_start(s32 idx);

/* As ai_turn_side_80144428. */
static inline s32 ai_turn_side_80145910(void)
{
    Player *self;
    Player *opp;
    s32 behind;
    u16 a;
    s32 r;

    self = (u8 *)D_80243934;
    opp = (u8 *)D_8024392C;
    behind = self->head_screen_x > opp->head_screen_x;
    a = AS(u16, opp->unk_02A);
    if (!(AS(s32, self->move->attrs) & 0x400000) && (u32)fighters_distance <= 7000) {
        r = 0;
        if (a > 0x100 && a < 0x8000) {
            goto found;
        }
        r = 1;
        if (a > 0x8000 && a < 0xFEFF) {
            goto found;
        }
    }
    return -1;
found:
    if (behind) {
        r = 1 - r;
    }
    ai_side_script_start(r);
    return r;
}

/* AI answer to the opponent's moves 0x1449 / 0xBA2 (same code) and 0x1448 / 0x1A3 (same code), by frame of the move
   (+0xB4 of D_8024392C against bytes +0x2C/+0x2D of its move data): turn to the side (-2), 0x400 / 0x800 / 0x1400
   reactions, a random table entry of D_8001FBDC, or -1. */
s32 ai_answer_throw_maybe(void)
{
    Move *mi;
    s32 act;
    s32 frame;
    s32 d;
    s32 n;
    s32 r;
    AiState *q;
    Player *o;
    AiState *st;

    o = (u8 *)D_8024392C;
    q = (u8 *)D_80243930;
    mi = ((u8 *)o->move);
    act = o->move_no;
    frame = o->anim_frame;
    switch (act) {
    case 0x1449:
        q->unk_0D0 = 8;
        if (frame >= 9 && frame <= 13 && q->unk_020 < 2 && !(rand() & 0x1F)) {
            ai_candidate_filter_set();
            D_80243930->unk_094 = -1;
            return 0x400;
        }
        if (frame < mi->active_start - 30) {
            st = D_80243930;
            n = st->unk_020;
            if (n < 2) {
                st->unk_094 = -1;
                return 0x400;
            }
            if (n < 3) {
                st->unk_094 -= 4;
                return 0x400;
            }
            if (D_80243934->opp_angle_diff >= 0x3800) {
                d = ai_turn_side_80145910();
                if (d == -1) {
                    return 0x400;
                }
                ai_side_script_start(d);
                return -2;
            } else {
                d = ai_turn_side_80145910();
                if (d == -1) {
                    return 0x400;
                }
                ai_side_script_start(d);
                return -2;
            }
        }
        if (frame < mi->active_start - 20) {
            if (D_80243934->opp_angle_diff >= 0x3800) {
                if (D_80243930->unk_020 < 3) {
                    return 0x400;
                }
                d = ai_turn_side_80145910();
                if ((u32)d < 2) {
                    ai_side_script_start(d);
                    return -2;
                }
                return 0x400;
            }
            n = D_80243930->unk_020;
            if (n < 3) {
                return 0;
            }
            if (n < 4) {
                return 0x400;
            }
            return ((rand() & 7) == 0) << 10;
        }
        if (frame < mi->active_end) {
            if (D_80243934->opp_angle_diff >= 0x6000) {
                D_80243930->unk_094 = 8;
                return 0x800;
            }
            if (D_80243934->opp_angle_diff >= 0x3800) {
                if (D_80243930->unk_020 < 2) {
                    D_80243930->unk_094 = 8;
                    return 0;
                }
                return 0x400;
            }
            d = ai_turn_side_80145910();
            if (d != -1) {
                ai_side_script_start(d);
                return -2;
            }
            return (D_80243934->unk_02E == 0) << 10;
        }
        if (frame < mi->active_end + 40) {
            if (D_80243930->unk_020 < 2) {
                D_80243930->unk_094 = -1;
                return 0x400;
            }
            return ((rand() & 7) == 0) << 10;
        }
        if (D_80243930->unk_020 < 3) {
            D_80243930->unk_094 = -1;
            return 0x400;
        }
        return ((rand() & 7) == 0) << 10;
    case 0x1448:
        q->unk_0D0 = 8;
        if (frame < mi->active_start - 8) {
            Player *opp = (u8 *)D_8024392C;
            Player *self = D_80243934;
            s32 b;
            s32 a;

            b = self->head_screen_x;
            a = opp->head_screen_x;
            r = -1;
            if ((u16)(AS(u16, self->unk_02A) + 0x2000) <= 0x4000
                && !(AS(s32, self->move->attrs) & 0x400000)) {
                r = b < a;
                if ((u32)fighters_distance > 7000) {
                    r = -1;
                }
            }
            if (D_80243930->unk_020 <= 0) {
                D_80243930->unk_094 = -1;
                return 0x400;
            }
            if (D_80243930->unk_020 < 3) {
                return 0x400;
            }
            if (!(rand() & 7) && D_80243934->unk_02E == 0 && (u32)r < 2) {
                ai_side_script_start(r);
                return -2;
            }
            return ((rand() & 7) == 0) << 10;
        }
        if (frame < mi->active_end) {
            if (D_80243934->unk_02E != 0) {
                n = q->unk_020;
                if (n < 2) {
                    u16 *tab = (u16 *)D_8001FBDC;

                    return tab[rand() & 3];
                }
                if (n < 3) {
                    return 0x1400;
                }
                return ((rand() & 7) == 0) << 10;
            }
            if ((u32)fighters_distance > 7000) {
                return 0;
            }
            return 0x1400;
        }
        return -1;
    case 0xBA2:
        q->unk_0D0 = 8;
        if (frame >= 9 && frame <= 13 && q->unk_020 < 2 && !(rand() & 0x1F)) {
            ai_candidate_filter_set();
            D_80243930->unk_094 = -1;
            return 0x400;
        }
        if (frame < mi->active_start - 30) {
            st = D_80243930;
            n = st->unk_020;
            if (n < 2) {
                st->unk_094 = -1;
                return 0x400;
            }
            if (n < 3) {
                st->unk_094 -= 4;
                return 0x400;
            }
            if (D_80243934->opp_angle_diff >= 0x3800) {
                d = ai_turn_side_80145910();
                if (d == -1) {
                    return 0x400;
                }
                ai_side_script_start(d);
                return -2;
            } else {
                d = ai_turn_side_80145910();
                if (d == -1) {
                    return 0x400;
                }
                ai_side_script_start(d);
                return -2;
            }
        }
        if (frame < mi->active_start - 20) {
            if (D_80243934->opp_angle_diff >= 0x3800) {
                if (D_80243930->unk_020 < 3) {
                    return 0x400;
                }
                d = ai_turn_side_80145910();
                if ((u32)d < 2) {
                    ai_side_script_start(d);
                    return -2;
                }
                return 0x400;
            }
            n = D_80243930->unk_020;
            if (n < 3) {
                return 0;
            }
            if (n < 4) {
                return 0x400;
            }
            return ((rand() & 7) == 0) << 10;
        }
        if (frame < mi->active_end) {
            if (D_80243934->opp_angle_diff >= 0x6000) {
                D_80243930->unk_094 = 8;
                return 0x800;
            }
            if (D_80243934->opp_angle_diff >= 0x3800) {
                if (D_80243930->unk_020 < 2) {
                    D_80243930->unk_094 = 8;
                    return 0;
                }
                return 0x400;
            }
            d = ai_turn_side_80145910();
            if (d != -1) {
                ai_side_script_start(d);
                return -2;
            }
            return (D_80243934->unk_02E == 0) << 10;
        }
        if (frame < mi->active_end + 40) {
            if (D_80243930->unk_020 < 2) {
                D_80243930->unk_094 = -1;
                return 0x400;
            }
            return ((rand() & 7) == 0) << 10;
        }
        if (D_80243930->unk_020 < 3) {
            D_80243930->unk_094 = -1;
            return 0x400;
        }
        return ((rand() & 7) == 0) << 10;
    case 0x1A3:
        q->unk_0D0 = 8;
        if (frame < mi->active_start - 8) {
            Player *opp = D_8024392C;
            Player *self = D_80243934;
            s32 b;
            s32 a;

            b = self->head_screen_x;
            a = opp->head_screen_x;
            r = -1;
            if ((u16)(AS(u16, self->unk_02A) + 0x2000) <= 0x4000
                && !(AS(s32, self->move->attrs) & 0x400000)) {
                r = b < a;
                if ((u32)fighters_distance > 7000) {
                    r = -1;
                }
            }
            if (D_80243930->unk_020 <= 0) {
                D_80243930->unk_094 = -1;
                return 0x400;
            }
            if (D_80243930->unk_020 < 3) {
                return 0x400;
            }
            if (!(rand() & 7) && D_80243934->unk_02E == 0 && (u32)r < 2) {
                ai_side_script_start(r);
                return -2;
            }
            return ((rand() & 7) == 0) << 10;
        }
        if (frame < mi->active_end) {
            if (D_80243934->unk_02E != 0) {
                n = q->unk_020;
                if (n < 2) {
                    u16 *tab = (u16 *)D_8001FBDC;

                    return tab[rand() & 3];
                }
                if (n < 3) {
                    return 0x1400;
                }
                return ((rand() & 7) == 0) << 10;
            }
            if ((u32)fighters_distance > 7000) {
                return 0;
            }
            return 0x1400;
        }
        return -1;
    }
    return -1;
}

s32 ai_hook_vs_key3_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key0_move_39a_press(void)
{
    Player *p;
    AiState *q;
    s32 b4;

    p = (void *)D_8024392C;
    q = (void *)D_80243930;
    b4 = AS(u16, p->anim_frame) << 16;
    switch (p->move_no) {
    case 0x399:
        break;
    case 0x39A:
        if (q->unk_024 < 3) {
            if ((b4 >> 16) >= 0x10) {
                return 0x800;
            }
            q->unk_094 = -1;
        }
        break;
    }
    return -1;
}

s32 ai_hook_vs_key10_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key24_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key28_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key13_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key19_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key26_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key27_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key16_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key21_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key22_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key25_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key7_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key1_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key2_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key6_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key15_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key9_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key8_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key18_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key12_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key11_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key17_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key5_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key23_none(void)
{
    return -0x1;
}

s32 ai_hook_vs_key33_none(void)
{
    return -0x1;
}

s32 ai_hook_own_key4_none(void)
{
    return -0x1;
}

s32 rand(s32);

s32 ai_hook_own_key6_move_a85_press(void)
{
    Player *p;

    p = D_80243934;
    if (p->move_no != 0xA85) {
        return -1;
    }
    if ((u32) (AS(u16, p->anim_frame) - 0xD) < 5U) {
        if (D_80243930->unk_2A0 < 0xA) {
            return -1;
        }
    }
    if (rand((s32) p) & 0xF) {
        return 0x400;
    }
    return -1;
}

typedef struct Rec12_801466C0 {
    s32 key;
    s32 a;
    s32 b;
} Rec12_801466C0;

/* Looks for a1 in the 0x22 records of D_8001FC48 (12 bytes: key, a, b); returns b when a0 is 0,
   a otherwise, 0 when the key is not found. */
s32 ai_char_hook_find(s32 a0, s32 a1)
{
    s32 r;
    u32 i;
    Rec12_801466C0 *t;

    r = 0;
    i = r;
    t = (Rec12_801466C0 *)D_8001FC48;
    for (; i < 0x22; i++) {
        if (a1 == t[i].key) {
            if (a0 == 0) {
                r = t[i].b;
            } else {
                r = t[i].a;
            }
            break;
        }
    }
    return r;
}

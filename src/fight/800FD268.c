/* Fight: functions 800FD268-80102A38 of the arcade program. */
#include "common.h"

s32 rand(void);
Move *move_ptr_get(Player *p, s16 n);
s32 tag_entrance_flag_get_maybe(void);
s32 fighter_move_key_value_get(Player *, s16);
s16 transition_resolve(Player *p, s16 n);
void fighter_move_advance(Player *, Player *);

void fighter_round_start_move(Player *p, Player *b)
{
    u16 c;
    u16 *q;
    s16 s1;
    s16 t;
    Move *m;
    Move *mv;
    s32 v;
    s16 r;

    if (p->slot == 0)
        c = pad_held_maybe[0];
    else
        c = p2_pad_held_maybe[0];
    if (round_no == 1) {
        q = p->unk_1234;
        if (q == NULL) {
            if (c & 0x300)
                AS(u16, p->next_move_no) = 4;
            else if (c & 0x60)
                AS(u16, p->next_move_no) = 6;
            else if (rand() & 1)
                AS(u16, p->next_move_no) = 4;
            else
                AS(u16, p->next_move_no) = 6;
        } else {
            AS(u16, p->next_move_no) = *q;
        }
    } else {
        AS(u16, p->next_move_no) = 5;
    }
    m = move_ptr_get(p, p->next_move_no);
    p->move = m;
    p->pose_move = m;
    p->move_rec = m;
    if (tag_entrance_flag_get_maybe()) {
        s32 w = fighter_move_key_value_get(p, p->next_move_no);
        s1 = w;
        mv = p->move;
        if (mv->frames < (s16)w + 0x5A)
            s1 = mv->frames - 0x5A;
    } else if (round_no == 1) {
        v = p->move->frames;
        if (v >= 0x97)
            s1 = v - 0x95;
        else
            s1 = 1;
    } else {
        s1 = 1;
    }
    p->anim_frame = 1;
    p->move_frame = 1;
    if (tag_entrance_flag_get_maybe() || D_802FE218[0] == 1)
        p->transition = transition_resolve(p, 6);
    else
        p->transition = transition_resolve(p, 0);
    p->transition_flag_hi = 0;
    p->unk_15A = 0;
    p->unk_15E = 0;
    p->unk_15C = 0;
    fighter_move_advance(p, b);
    p->pose_frame = s1;
    p->anim_frame = s1;
}

void fighter_pair_bones_set(Player *, Player *);
Move *move_ptr_get(Player *p, s16 n);
s16 transition_resolve(Player *, s16);
void fighter_move_advance(Player *, Player *);

void fighter_win_pose_start(Player *a, Player *b, s16 v)
{
    u16 f;
    u16 *t;
    u16 w;
    Move *mv;
    s16 c;

    if (a->slot == 0)
        f = *(u16 *)pad_held_maybe;
    else
        f = *(u16 *)p2_pad_held_maybe;

    if (f & 0x20)
        v = 3;
    if (f & 0x40)
        v = 2;
    if (f & 0x100)
        v = 1;
    if (f & 0x200)
        v = 0;

    switch (v) {
    case 0:
        a->next_move_no = 0x1292;
        break;
    case 1:
        a->next_move_no = 0x1293;
        break;
    case 2:
        a->next_move_no = 0x1294;
        break;
    case 3:
        a->next_move_no = 0x1295;
        break;
    }

    if (a->charno == 0x27 && a->next_move_no == 0x1292) {
        switch (*(u32 *)vsync_stamp % 3) {
        case 0:
        default:
            c = 0x1293;
            break;
        case 1:
            c = 0x1294;
            break;
        case 2:
            c = 0x1295;
            break;
        }
        a->next_move_no = c;
    }

    t = a->unk_1234;
    if (t != NULL) {
        AS(u16, a->next_move_no) = t[0];
        a->x = ((s16 *)t)[1];
        a->z = ((s16 *)t)[2];
        w = t[3];
        AS(u16, a->opp_angle_diff) = w;
        AS(u16, a->rot2) = w;
        AS(u16, a->rot) = w;
        fighter_pair_bones_set(a, b);
    }

    mv = move_ptr_get(a, a->next_move_no);
    a->move = mv;
    a->pose_move = mv;
    a->move_rec = mv;
    a->anim_frame = 1;
    a->move_frame = 1;
    a->transition = transition_resolve(a, 6);
    a->transition_flag_hi = 0;
    a->unk_15A = 0;
    a->unk_15E = 0;
    a->unk_15C = 0;

    switch (v) {
    case 0:
        b->next_move_no = 0x1292;
        break;
    case 1:
        b->next_move_no = 0x1293;
        break;
    case 2:
        b->next_move_no = 0x1294;
        break;
    case 3:
        b->next_move_no = 0x1295;
        break;
    }

    if (b->charno == 0x27 && b->next_move_no == 0x1292) {
        switch (*(u32 *)vsync_stamp % 3) {
        case 0:
        default:
            c = 0x1293;
            break;
        case 1:
            c = 0x1294;
            break;
        case 2:
            c = 0x1295;
            break;
        }
        b->next_move_no = c;
    }

    t = b->unk_1234;
    if (t != NULL) {
        AS(u16, b->next_move_no) = t[0];
        b->x = ((s16 *)t)[1];
        b->z = ((s16 *)t)[2];
        w = t[3];
        AS(u16, b->opp_angle_diff) = w;
        AS(u16, b->rot2) = w;
        AS(u16, b->rot) = w;
        fighter_pair_bones_set(a, b);
    }

    mv = move_ptr_get(b, b->next_move_no);
    b->move = mv;
    b->pose_move = mv;
    b->move_rec = mv;
    b->anim_frame = 1;
    b->move_frame = 1;
    b->transition = transition_resolve(b, 6);
    b->transition_flag_hi = 0;
    b->unk_15A = 0;
    b->unk_15E = 0;
    b->unk_15C = 0;

    fighter_move_advance(a, b);
}

void reaction_choose(Player *, Player *);
Move *move_ptr_get(Player *p, s16 n);
s32 throw_move_no_38_get(void);
s32 throw_move_no_4e_get(void);
s16 throw_start(Player *, Player *);
u16 *throw_rec_get_maybe(s16);
s16 transition_resolve(Player *p, s16 n);
void fighter_move_advance(Player *, Player *);
/* the callers below pass (u32, s16, Player *, Player *); cancel_next itself is defined (Cancel *, u16, Player *,
   s32) */
Cancel *cancel_next_call(u32, s16, Player *, Player *) ALIAS("cancel_next");
void fighter_angle_sectors_update_maybe(Player *, Player *);

long long fighter_cancel_step(Player *a, Player *b)
{
    Cancel *p;
    Cancel *c;
    Move *m2;
    u16 s0;
    u16 b4;
    u16 n;
    s16 t;
    s32 r;
    s32 tt;

    a->cancel_frame_delta = -1;
    if (a->hit_this_frame != 0) {
        switch (a->unk_108) {
        case 1:
            break;
        case 2:
            if (a->in_air != 0 || (a->move_attr & 4))
                break;
        case 0:
            reaction_choose(a, b);
            a->move_change_kind = 1;
            r = 0;
#ifdef PORT_PS1
            if (port_unknown_alone(a->slot)) {
#else
            if (a->character == 0x21) {
#endif
                if (a->unk_3D4 == 0)
                    r = a->got_hit != 0;
            } else {
                if (a->life == 0)
                    r = a->got_hit != 0;
            }
            if (r) {
                p = (Cancel *)move_ptr_get(a, a->next_move_no);
                if ((s0 = AS(u16, ((Move *)p)->move_no)) == (s16)throw_move_no_38_get()
                    || (s0 = AS(u16, ((Move *)p)->move_no)) == (s16)throw_move_no_4e_get()) {
                    t = throw_start(a, b);
                    a->air_reaction = t;
                    n = *throw_rec_get_maybe(t);
                    a->next_move_no = n;
                    m2 = move_ptr_get(a, (s16)n);
                    a->move = m2;
                    a->pose_move = m2;
                    a->move_rec = m2;
                    a->transition = transition_resolve(a, 0x26);
                    a->transition_flag_hi = 0;
                    a->unk_15A = 0;
                    a->unk_15E = 0;
                    a->unk_15C = 0;
                    a->hit_guarded = 0;
                    a->got_hit = 1;
                    AS(s16, a->hit_level) = 0;
                    fighter_move_advance(a, b);
                }
            }
            return;
        }
    }

    if (((void *)a->move_rec) == NULL) {
        {
            s32 k = a->slot;
            if (*(s32 *)((u32)D_80242EA0 + (k << 2)) >= 0x1A)
                return;
        }
        c = cancel_next_call(a->move->cancels, a->anim_frame, a, b);
        if (c->type != 0x8000) {
            n = c->next;
            a->next_move_no = n;
            a->move_rec = move_ptr_get(a, (s16)n);
            a->cancel_frame_delta = c->frame_max - AS(u16, a->anim_frame);
            a->transition = transition_resolve(a, c->kind & 0x7F);
            a->transition_flag_hi = c->kind & 0x8000;
            a->unk_15A = c->kind & 0x4000;
            a->unk_15C = c->kind & 0x2000;
            a->unk_15E = (c->kind & 0x1F80) >> 7;
            if (a->frame_step < 0)
                a->move_frame = c->frame_max;
            else
                a->move_frame = c->count;
            if (a->move_frame == 0xFF)
                a->move_frame = a->move->frames;
            a->move_change_kind = 2;
            return;
        }

        if ((a->anim_frame >= c->frame_min - 5
             && a->anim_frame < c->frame_min
             && a->frame_step > 0
             && ((*(u16 *)((u32)a + (a->history_pos << 1) + 0x404)) & 0x1F0))
            || (a->anim_frame >= c->frame_min
                && a->anim_frame <= c->frame_max
                && a->frame_step > 0)) {
            m2 = move_ptr_get(a, AS(s16, c->next));
            s0 = AS(u16, a->rot2);
            p = (Cancel *)m2->cancels;
            AS(u16, a->rot2) = s0 + a->move->cancel_rot;
            fighter_angle_sectors_update_maybe(a, b);
            p = cancel_next_call((u32)p, 1, a, b);
            AS(u16, a->rot2) = s0;
            fighter_angle_sectors_update_maybe(a, b);
            if (p->type != 0x8000) {
                n = p->next;
                a->next_move_no = n;
                a->move_rec = move_ptr_get(a, (s16)n);
                b4 = AS(u16, a->anim_frame);
                a->move_frame = c->frame_min;
                a->cancel_frame_delta = p->frame_max - b4;
                a->transition = transition_resolve(a, p->kind & 0x7F);
                a->transition_flag_hi = p->kind & 0x8000;
                a->unk_15A = c->kind & 0x4000;
                a->unk_15C = c->kind & 0x2000;
                a->unk_15E = (c->kind & 0x1F80) >> 7;
                *(s32 *)((a->slot << 2) + (u32)D_80242EA8) = 1;
                a->move_change_kind = 3;
                return;
            }
        }

        tt = a->anim_frame + a->frame_step;
        if (a->move->frames < tt || tt <= 0) {
            a->move_frame = AS(u16, a->anim_frame);
            n = c->next;
            a->next_move_no = n;
            a->move_rec = move_ptr_get(a, (s16)n);
            a->transition = transition_resolve(a, c->kind & 0x7F);
            a->transition_flag_hi = c->kind & 0x8000;
            a->unk_15A = c->kind & 0x4000;
            a->unk_15C = c->kind & 0x2000;
            a->unk_15E = (c->kind & 0x1F80) >> 7;
            *(s32 *)((a->slot << 2) + (u32)D_80242EA8) = 1;
            a->move_change_kind = 4;
        }
    }
}

s32 char_table_of(s32);

typedef struct { s32 c[2][2]; u8 pad[0x18]; s32 slot[2]; } Sel;
#define SEL_T(t) (((Sel *)char_select)->c[t][((Sel *)char_select)->slot[t]])

s32 hit_cond_test(Player *a, Player *arg1, s32 arg2)
{
    s16 c = arg2;

    if (c == 0)
        return 1;
#ifdef PORT_PS1
    if (port_one && ((c >= 0x64 && c < 0x85) || (c >= 0xA7 && c < 0xC9)))
        return 0;               /* what asks for a given partner */
#endif

    if (c >= 0xEB) {
        if (c == 0xEB) {
            u16 x = AS(u16, a->unk_3E6);
            s32 v = 0;
            if ((u32)(x - 1) >= 2)
                v = (u32)v < (u32)~(s16)x;
            return v;
        }
        if (c == 0xEC) {
            s32 t = a->slot;
            s32 v = SEL_T(t);
            s32 r = 0;
            if ((a->character == 0x13 && v == 0x1D) || (a->character == 0x1D && v == 0x13))
                r = 1;
            return r;
        }
        if (c == 0xED) {
            s32 t = a->slot;
            s32 v = SEL_T(t);
            s32 r = 0;
            if ((a->character != 0x13 || v != 0x1D) && (a->character != 0x1D || v != 0x13))
                r = 1;
            return r;
        }
    } else if (c >= 0xC9) {
        return ((c - 0xC9) ^ a->character) != 0;
    } else if (c >= 0xA7) {
        s32 t = a->slot;
        return ((c - 0xA7) ^ SEL_T(t)) == 0;
    } else if (c >= 0x85) {
        return ((c - 0x85) ^ a->character) == 0;
    } else if (c >= 0x64) {
        s32 t = a->slot;
        return ((c - 0x64) ^ port_key_table(char_table_of(SEL_T(t) << 3))) == 0;
    } else if (c >= 0x43) {
        return ((c - 0x43) ^ port_key_table(arg1->table)) == 0;
    } else if (c >= 0x22) {
        return ((c - 0x22) ^ port_key_table(a->table)) != 0;
    } else {
        return ((c - 1) ^ port_key_table(a->table)) == 0;
    }
    return 0xED;
}

void cancel_cond_cache_clear(s32 n);
s32 fighter_command_test(Player *, void *, u16, u16);
s32 hit_cond_test(Player *, Player *, s32);
/* cancel_next passes (u16 *, Player *, s32); cancel_cond_test is defined below as (Cancel *, Player *, Player *) */
s32 cancel_cond_test_call(void *, Player *, s32) ALIAS("cancel_cond_test");

typedef struct {
    u8 b[9];
} Tab9;

Cancel *cancel_next(Cancel *p, u16 n, Player *pl, s32 arg3)
{
    Cancel *last;
    u16 s7;
    u16 s6;
    u16 flags;
    Tab9 tab;
    u8 c;
    u8 mk;
    s32 t;
    s32 k;
    s32 o;

    o = pl->history_pos * 2;
    flags = *(u16 *)((u8 *)pl + o + 0x404);
    s7 = pl->input_dirs;
    s6 = pl->buttons_new;
    tab = *(Tab9 *)D_8001034C;
    c = ((u8 *)&tab)[(flags & 0xF) - 1];
    if (flags & 0x1F0)
        c |= 0x20;
    mk = c;
    cancel_cond_cache_clear(pl->slot);

top:
    while (p->type != 0x8000) {
        if (p->type == 0x800D) {
            last = p;
            p = (Cancel *)port_cancel_call(p);
        } else if (p->type == 0x800E) {
            p = last;
            goto next;
        }
        if (!(mk & p->dir_mask))
            goto next;
        if (fighter_command_test(pl, p, s7, s6) == 0)
            goto next;
        if ((s16)n < p->frame_min)
            goto next;
        if (p->frame_max < (s16)n)
            goto next;
        if (hit_cond_test(pl, arg3, p->key_test) == 0)
            goto next;
        t = p->cond;
        if ((t & 0x7F) < 0x60) {
            if (t == 0)
                goto found;
            if (cancel_cond_test_call(p, pl, arg3))
                goto found;
        }
next:
        p++;
    }
found:
    if (p->kind == 0x2E) {
        if (p->type != 0x8000) {
            do {
                p++;
            } while (p->type != 0x8000);
        }
    }
    if (p->kind == 0x1C && p->type != 0x8000) {
        k = pl->slot;
        if (*(s32 *)((u32)D_80242EA0 + (k << 2)) != 0) {
            p++;
            goto top;
        }
    }
    return p;
}

s16 fighter_screen_side_get(s32);
s32 fighter_screen_side_prev_get(s32);
void cancel_cond_cache_fill_call(s32, Player *, Player *) ALIAS("cancel_cond_cache_fill");
s32 round_end_time_up_test(void);

s32 cancel_cond_test(Cancel *c, Player *a, Player *b)
{
    s32 r;
    s32 v;
    s32 t1;
    s32 t2;
    s32 t4;
    s16 x;

    if (c->cond & 0x80) {
        if (c->value != 0) {
            if (b->unk_111 != 0 &&
                fighter_screen_side_get(a->slot) + 1 != b->unk_111)
                return 0;
        } else {
            if (b->unk_111 != 0 &&
                fighter_screen_side_get(a->slot) + 1 == b->unk_111)
                return 0;
        }
    }

    switch (c->cond & 0x7F) {
    case 1:
        r = a->hit_landed != 0;
        break;
    case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10:
    case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19:
        if (((s32 *)cancel_cond_cache)[a->slot] == 0)
            cancel_cond_cache_fill_call(a->slot, a, b);
        r = 0;
        if ((c->cond & 0x7F) == ((s32 *)cancel_cond_cache)[a->slot])
            { u32 t = c->value; r = t >= (u32)D_80243600[0]; }
        break;
    case 20:
        if (((s32 *)cancel_cond_cache)[a->slot] == 0)
            cancel_cond_cache_fill_call(a->slot, a, b);
        r = 0;
        if (c->value >= (u32)D_80243600[0]) {
            v = ((s32 *)cancel_cond_cache)[a->slot];
            if (v == 2 || v == 6)
                r = 1;
        }
        break;
    case 21:
        if (((s32 *)cancel_cond_cache)[a->slot] == 0)
            cancel_cond_cache_fill_call(a->slot, a, b);
        r = 0;
        if (c->value >= (u32)D_80243600[0]) {
            v = ((s32 *)cancel_cond_cache)[a->slot];
            if (v == 3 || v == 7)
                r = 1;
        }
        break;
    case 22:
        if (((s32 *)cancel_cond_cache)[a->slot] == 0)
            cancel_cond_cache_fill_call(a->slot, a, b);
        r = 0;
        if (c->value >= (u32)D_80243600[0]) {
            v = ((s32 *)cancel_cond_cache)[a->slot];
            if (v == 4 || v == 8)
                r = 1;
        }
        break;
    case 23:
        if (((s32 *)cancel_cond_cache)[a->slot] == 0)
            cancel_cond_cache_fill_call(a->slot, a, b);
        r = 0;
        if (c->value >= (u32)D_80243600[0]) {
            v = ((s32 *)cancel_cond_cache)[a->slot];
            if (v == 5 || v == 9)
                r = 1;
        }
        break;
    case 25:
        { u32 t = c->value; r = t <= (u32)fighters_distance; }
        break;
    case 26:
        r = a->hit_landed != 0 && !(a->move_id & b->hit_level);
#ifdef PORT_PS1
        /* The launchers of the guests end later than the frame of the hit: tag while the opponent is in the air. */
        if (!r && PORT_IS_GUEST(a->character) && c->next == 5430 && a->unk_0DD != 0 && b->in_air != 0)
            r = 1;
#endif
        break;
    case 27:
        r = b->hit_guarded;
        break;
    case 28:
        r = a->whiffed;
        break;
    case 29:
        r = b->transition != 0x20;
        break;
    case 30:
        r = b->attack_damage != 0;
        break;
    case 31:
        r = b->attack_damage != 0 && ((u16)b->move_attr & 7) == 2;
        break;
    case 32:
        r = b->attack_damage != 0 && ((u16)b->move_attr & 7) == 1;
        break;
    case 33:
        r = b->attack_damage == 0;
        break;
    case 34:
        r = (b->move_attr & 0x407) == 2;
        break;
    case 35:
        r = (b->move_attr & 0x407) == 1;
        break;
    case 36:
        r = a->opp_angle_diff > 0x4000;
        break;
    case 37:
        r = a->opp_angle_diff <= 0x4000;
        break;
    case 38:
        r = a->unk_02A < 0;
        break;
    case 39:
        r = a->unk_02A >= 0;
        break;
    case 40:
        r = a->unk_02A >= 0x4E38;
        break;
    case 41:
        r = a->unk_02A < 0 && AS(u16, a->unk_02A) <= 0xB1C6;
        break;
    case 42:
        r = a->unk_02E == 0;
        break;
    case 43:
        r = a->unk_02E == 1;
        break;
    case 44:
        r = a->unk_02E == 3;
        break;
    case 45:
        r = a->unk_02E == 2;
        break;
    case 46:
        r = b->unk_02E == 0;
        break;
    case 47:
        r = b->unk_02E == 1;
        break;
    case 48:
        r = b->unk_02E == 3;
        break;
    case 49:
        r = b->unk_02E == 2;
        break;
    case 51:
        r = b->move_id == 0x412 &&
            b->move->active_end >= b->anim_frame &&
            (u32)fighters_distance < 0x700;
        break;
    case 52:
        r = *(s32 *)&a->knock_accum; r = r == 0;
        break;
    case 53:
        r = *(s32 *)&a->knock_accum; r = r != 0;
        break;
    case 54:
        r = 0;
        if (a->push.x != 0 || a->push.y != 0 ||
            a->push.z != 0)
            r = 1;
        break;
    case 55:
        r = 0;
        if (!((a->push.x != 0 || a->push.y != 0 ||
               a->push.z != 0) &&
              b->in_air == 0 && !(b->move_attr & 4)))
            break;
    case 0:
        r = 1;
        break;
    case 56:
        r = b->move_attr & 4;
        break;
    case 57:
        r = (b->move_attr & 4) == 0;
        break;
    case 58:
        r = 0;
        if (!(b->move_attr & 4))
            break;
        if (b->move->air_start != 0)
            break;
    case 24:
        { u32 t = c->value; r = t >= (u32)fighters_distance; }
        break;
    case 59:
        r = (b->move_attr & 4) && a->opp_angle_diff >= 0x4000;
        break;
    case 60:
        r = b->counter_hit != 0 && b->in_air == 0;
        break;
    case 61:
        r = a->press_10;
        a->unk_0E4 = 1;
        break;
    case 62:
        r = a->press_20;
        a->unk_0E4 = 1;
        break;
    case 63:
        r = a->press_both;
        a->unk_0E4 = 1;
        break;
    case 64:
        r = a->life == 0;
        break;
    case 65:
        return fighter_screen_side_get(a->slot) == 0;
    case 66:
        return fighter_screen_side_get(a->slot) != 0;
    case 67:
        t1 = 0;
        if (fighter_screen_side_get(a->slot) == 0)
            t1 = a->opp_angle_diff > 0x4000;
        return t1;
    case 68:
        t1 = 0;
        if (fighter_screen_side_get(a->slot) != 0)
            t1 = a->opp_angle_diff > 0x4000;
        return t1;
    case 69:
        t2 = 0;
        if (a->unk_0E6 == 0)
            t2 = AS(u32, a->life) != 0;
        return t2;
    case 70:
        return a->unk_14A != 0;
    case 71:
        return a->unk_14A == 0;
    case 72:
        return (u32)(a->unk_038 - 0x200) < 0x200;
    case 73:
        return (u32)(a->unk_038 - 0x400) < 0x200;
    case 74:
        return (u32)(a->unk_038 - 0xA00) < 0x200;
    case 75:
        return (u32)(a->unk_038 - 0xC00) < 0x200;
    case 76:
        t2 = 0;
        if ((u32)(a->unk_038 - 0x200) < 0x200)
            t2 = a->opp_angle_diff > 0x4000;
        return t2;
    case 77:
        t2 = 0;
        if ((u32)(a->unk_038 - 0x400) < 0x200)
            t2 = a->opp_angle_diff > 0x4000;
        return t2;
    case 78:
        t2 = 0;
        if ((u32)(a->unk_038 - 0xA00) < 0x200)
            t2 = a->opp_angle_diff > 0x4000;
        return t2;
    case 79:
        t2 = 0;
        if ((u32)(a->unk_038 - 0xC00) < 0x200)
            t2 = a->opp_angle_diff > 0x4000;
        return t2;
    case 80:
        return a->unk_040 == 1;
    case 81:
        return a->unk_040 == 2;
    case 82:
        return a->unk_040 == 0;
    case 83:
        return a->unk_040 == 3;
    case 84:
        r = 0;
        if (a->unk_040 == 1)
            r = fighter_screen_side_get(a->slot) == 0;
        break;
    case 85:
        r = 0;
        if (a->unk_040 == 2)
            r = fighter_screen_side_get(a->slot) == 0;
        break;
    case 86:
        t2 = 0;
        if (a->unk_040 == 0)
            t2 = fighter_screen_side_get(a->slot) == 0;
        return t2;
    case 87:
        r = 0;
        if (a->unk_040 == 3)
            r = fighter_screen_side_get(a->slot) == 0;
        break;
    case 88:
        r = 0;
        if (a->unk_040 == 1)
            r = fighter_screen_side_get(a->slot) != 0;
        break;
    case 89:
        r = 0;
        if (a->unk_040 == 2)
            r = fighter_screen_side_get(a->slot) != 0;
        break;
    case 90:
        t2 = 0;
        if (a->unk_040 == 0)
            t2 = fighter_screen_side_get(a->slot) != 0;
        return t2;
    case 91:
        r = 0;
        if (a->unk_040 == 3)
            r = fighter_screen_side_get(a->slot) != 0;
        break;
    case 92:
        v = a->unk_11E0;
        if (v > 0x100)
            r = v > 0x214 && a->unk_11E2 > 0x214 &&
                a->unk_11E4 > 0x214;
        else
            r = v < -0x14 && a->unk_11E2 < -0x14 &&
                a->unk_11E4 < -0x14;
        break;
    case 93:
        return (u32)fighters_distance < 0x1D01;
    case 94:
        x = fighter_screen_side_get(a->slot);
        return x != fighter_screen_side_prev_get(a->slot);
    case 95:
        t4 = 0;
        if (a->round_result < 0 && round_end_time_up_test() != 0) {
            if (!(round_no < rounds_max && a->round_wins < rounds_to_win &&
                  b->round_wins < rounds_to_win))
                t4 = 1;
        }
        return t4;
    case 50:
    default:
        r = 0;
        break;
    }
    return r;
}

s32 move_limb_test(u8 *p, u16 n);
s32 pose_list_test(s32 anim, s16 n);

s32 cancel_on_hit_cond_test(Cancel *p, Player *pl, Player *o)
{
    s32 r;
    s32 c;
    Move *m;
    Move *m2;
    u16 w;

    c = p->cond & 0x7F;
    r = 0;
    switch (c) {
    case 0x60:
        r = 0;
        if (pl->hit_this_frame == 0)
            break;
        goto e30;
    case 0x61:
        m = o->move;
        r = 0;
        if (m->flags & 0x8)
            break;
        if (pl->opp_angle_diff >= 0x2AAA)
            break;
        if (o->opp_angle_diff >= 0x2AAA)
            break;
        if (o->move_id == 0x412)
            goto e08;
        break;
    case 0x62:
        m = o->move;
        r = 0;
        if (m->flags & 0x8)
            break;
        if (pl->opp_angle_diff >= 0x2AAA)
            break;
        if (o->opp_angle_diff >= 0x2AAA)
            break;
        if (o->move_id == 0x217)
            goto e08;
        break;
    case 0x63:
        m = o->move;
        r = 0;
        if (m->flags & 0x8)
            break;
        if (pl->opp_angle_diff >= 0x2AAA)
            break;
        if (o->opp_angle_diff >= 0x2AAA)
            break;
        if (o->move_id == 0x10F)
            goto e08;
        break;
    case 0x64:
        m = o->move;
        r = 0;
        if (m->flags & 0x8)
            break;
        if (pl->opp_angle_diff >= 0x2AAA)
            break;
        if (o->opp_angle_diff >= 0x2AAA)
            break;
        w = o->move_id;
        if (w == 0x412)
            goto e08;
        if (w != 0x217)
            break;
    e08:
        r = move_limb_test((u8 *)m + 0x28, p->value);
        break;
    case 0x65:
        r = 0;
        if (p->value != o->move_no)
            break;
    e30:
        if (pl->opp_angle_diff < 0x2AAA)
            r = o->opp_angle_diff < 0x2AAA;
        break;
    case 0x66:
        r = 0;
        if (pl->opp_angle_diff >= 0x2AAA)
            break;
        if (o->opp_angle_diff >= 0x2AAA)
            break;
        m2 = o->move;
        r = pose_list_test(m2->anim, AS(s16, p->value));
        break;
    }
    return r;
}

s16 transition_resolve(Player *, s16);
s16 throw_start(Player *, Player *);
u16 *throw_rec_get_maybe(s16);
Move *move_ptr_get(Player *p, s16 n);

void reaction_choose(Player *a, Player *b)
{
    s32 v;

    if (a->hit_level & b->move_id) {
        a->transition = transition_resolve(a, 0x25);
        if (a->move_attr & 0x2) {
            a->next_move_no = a->reactions->victim[10];
        } else {
            a->next_move_no = a->reactions->victim[11];
        }
    } else if (a->in_air != 0 || (a->move->attrs & 0x400)) {
        a->transition = transition_resolve(a, 0x26);
        a->air_reaction = throw_start(a, b);
        a->next_move_no = *throw_rec_get_maybe(a->air_reaction);
    } else {
        v = a->move_attr;
        if (v & 0x200) {
            a->transition = transition_resolve(a, 0x27);
            a->next_move_no = a->reactions->victim[13];
        } else if (v & 0x4) {
            a->transition = transition_resolve(a, 0x27);
            a->next_move_no = a->reactions->victim[12];
        } else if (a->counter_hit != 0 && a->unk_02E == 0) {
            a->transition = transition_resolve(a, 0x28);
            if (a->move_attr & 0x2) {
                a->next_move_no = a->reactions->victim[2];
            } else {
                a->next_move_no = a->reactions->victim[3];
            }
        } else {
            switch (a->unk_02E) {
            case 0:
                a->transition = transition_resolve(a, 0x2C);
                if (a->move_attr & 0x2) {
                    a->next_move_no = a->reactions->victim[0];
                } else {
                    a->next_move_no = a->reactions->victim[1];
                }
                break;
            case 1:
                a->transition = transition_resolve(a, 0x29);
                if (a->move_attr & 0x2) {
                    a->next_move_no = a->reactions->victim[4];
                } else {
                    a->next_move_no = a->reactions->victim[5];
                }
                break;
            case 2:
                a->transition = transition_resolve(a, 0x2D);
                if (a->move_attr & 0x2) {
                    a->next_move_no = a->reactions->victim[8];
                } else {
                    a->next_move_no = a->reactions->victim[9];
                }
                break;
            case 3:
                a->transition = transition_resolve(a, 0x2A);
                if (a->move_attr & 0x2) {
                    a->next_move_no = a->reactions->victim[6];
                } else {
                    a->next_move_no = a->reactions->victim[7];
                }
                break;
            }
        }
    }
    a->transition_flag_hi = 0;
    a->unk_15A = 0;
    a->unk_15E = 0;
    a->unk_15C = 0;
    AS(u16, a->move_frame) = AS(u16, a->anim_frame);
    a->move_rec = move_ptr_get(a, a->next_move_no);
}

u8 char_variant_pick(s32 arg0, s32 arg1);
void move_ptrs_fill(Player *);
void swap_tag_partner(s16);
void fighter_opponent_angle_update(Player *a, Player *b);
void fighter_attack_damage_set(Player *pl, s32 arg, Move *m);
void sprite_slot_update(Player *, Player *);
void fighter_button_buffer_open(Player *p);
void fighter_button_buffer_close(Player *p);
void fighter_button_buffer_next(Player *p);
void fighter_angle_sectors_update_maybe(Player *, Player *);
s32 fighter_screen_side_prev_get(s32);
s32 move_active_pending_test(Player *p);
u16 *throw_rec_get_maybe(s16);
void reaction_air_arc_pair_setup(Player *, Player *);
HitEntry *hit_list_select(Player *, s32, Move *);
void fighter_sound_script_reset(Player *);
void fighter_rep_count_update(Player *p);
Move *move_ptr_get(Player *p, s16 n);
s16 transition_resolve(Player *, s16);

#define STEP_FRAME(a)                                                           \
    if (move_active_pending_test(a) != 0) {                                               \
        FIELD(a, s16, 0xB4)++;                                                 \
        FIELD(a, s16, 0xAC)++;                                                 \
    } else {                                                                   \
        FIELD(a, s16, 0xB4) = 1;                                               \
        FIELD(a, s16, 0xAC) = 1;                                               \
    }                                                                          \
    if (FIELD(FIELD(a, Move *, 0x164), u8, 0x18) < FIELD(a, s16, 0xB4)) {      \
        FIELD(a, s16, 0xAC) = FIELD(a, s16, 0xB4) = FIELD(FIELD(a, Move *, 0x164), u8, 0x18); \
    }

void fighter_move_advance(Player *a, Player *b)
{
    s32 r;
    s32 s2;
    Cancel *c;
    u16 n;
    u16 *p;

    if (a->active == 0)
        return;

    ((s32 *)D_80242EA0)[a->slot]--;
    if (((s32 *)D_80242EA0)[a->slot] < 0)
        ((s32 *)D_80242EA0)[a->slot] = 0;

    r = 1;
    if (a->move_rec != NULL) {
        if (a->frame_step > 0) {
            r = 0;
            if (a->anim_frame >= a->move_frame || a->anim_frame >= a->move->frames)
                r = 1;
        } else if (a->frame_step < 0) {
            r = 0;
            if (a->anim_frame <= a->move_frame || a->anim_frame <= 0)
                r = 1;
        }
    } else {
        r = 0;
    }

    if (r == 0) {
        a->anim_new = 0;
        a->move_tick++;
        if (a->hit_freeze > 0 && a->air_active != 0)
            a->hit_freeze = 0;
        if (a->hit_freeze >= 0) {
            if (a->hit_freeze <= 0 || a->air_active != 0)
                goto c6;
            a->hit_freeze--;
        } else {
            a->hit_freeze++;
        }
        if (a->hit_freeze == 0) {
            a->pose_frame = a->anim_frame = a->anim_frame + 1;
            a->pose_move = a->move;
        }
        return;
    c6:
        if (a->hold_at_frame >= 0) {
            if (a->anim_frame == a->move->hold_frame) {
                if (a->hold_at_frame > 0) {
                    a->hold_at_frame--;
                    a->pose_frame++;
                } else if (a->hold_at_frame == 0) {
                    a->pose_frame = a->anim_frame = a->anim_frame + 1;
                    a->pose_move = a->move;
                }
            } else {
                a->anim_frame++;
                a->pose_frame++;
            }
        } else if (a->air_active != 0) {
            if (a->anim_frame != a->move->hold_frame) {
                a->pose_frame = a->anim_frame = a->anim_frame + 1;
            }
        } else {
            a->anim_frame += a->frame_step;
            if (a->anim_frame <= 0)
                a->anim_frame = 1;
            a->pose_frame = a->anim_frame;
        }
        return;
    }

    if (AS(u16, a->unk_15C) != 0) {
        if (D_802435DC != 0) {
            c = (Cancel *)a->move->cancels;
            while (c->type != 0x8000)
                c++;
            n = c->next;
            a->next_move_no = n;
            a->move_rec = move_ptr_get(a, n);
            a->cancel_frame_delta = c->frame_max - a->anim_frame;
            a->transition = transition_resolve(a, c->kind & 0x7F);
            a->transition_flag_hi = c->kind & 0x8000;
            a->unk_15A = c->kind & 0x4000;
            AS(u16, a->unk_15C) = 0;
            AS(u16, a->unk_15E) = 0;
            if (a->frame_step < 0)
                a->move_frame = c->frame_max;
            else
                a->move_frame = c->count;
            if (a->move_frame == 0xFF)
                a->move_frame = a->move->frames;
            a->move_change_kind = 2;
            *(s32 *)((a->slot << 2) + D_80242EA0 + 8) = 1;
        } else {
            if (AS(u16, a->unk_15E) != 0) {
#ifdef PORT_PS1
                a->table = unknown_style_next(a->slot, a->table);
#else
                a->table = ((s16 (*)(s32, s32))char_variant_pick)(a->table, (s16)AS(u16, a->unk_15E));
#endif
                move_ptrs_fill(a);
#ifdef PORT_PS1
            } else if (!port_alone(a->slot)) {  /* in a player's team Unknown changes like the others */
                rules_code.tag(a->slot);
#else
            } else if (a->character != 0x21) {
                swap_tag_partner(a->slot);
#endif
                a->unk_1302 = 1;
                fighter_opponent_angle_update(a, b);
            }
            a->move_rec = move_ptr_get(a, a->next_move_no);
            fighter_attack_damage_set(b, (s32)a, b->move);
        }
        if (b->move->attrs & 0x400)
            b->air_hits = -1;
        AS(u16, a->unk_15E) = 0;
        AS(u16, a->unk_15C) = 0;
    }
    sprite_slot_update(a, b);
    if (a->move_change_kind == 3)
        a->move_frame = 1;
    a->unk_0DE = 0;
    a->root_follow_mode = 0;
    a->dash_state = 0;
    a->rot_mode = 0;
    a->hold_at_frame = -1;
    a->opp_x = b->cur[0];
    a->opp_z = b->cur[2];
    a->frame_step = 1;
    a->unk_0DD = 0;
    a->unk_032 = 0;
    a->unk_106 = 0;
    a->unk_0E4 = 0;
    a->unk_10B = 0;
    a->hit_freeze = 0;
    a->unk_10C = 0;
    a->hit_cooldown = 0;
    if (a->forced_damage != 0)
        a->attack_damage = a->forced_damage;
    else
        fighter_attack_damage_set(a, (s32)b, a->move_rec);
    a->move_attr = a->move_rec->attrs;
    a->move_id = FIELD(a->move_rec, u16, 8);
    a->hit_level = a->move_attr & 0x18;
    a->window_kind_maybe = (a->move_attr >> 11) & 0x1F;
    a->unk_0C4 = a->move_id >> 8;
    if (a->unk_3E6 >= 3 && (a->move_attr & 0x100)) {
        a->move_attr &= ~0x18;
        a->hit_level &= 0xFFE7;
    } else if (D_80243526 == 0 && (a->move_attr & 0x100)) {
        a->move_attr &= ~0x18;
        a->hit_level &= 0xFFE7;
    }
    if (a->move_rec->flags & 0x20) {
        a->unk_105 = 1;
        fighter_button_buffer_open(a);
    } else {
        a->unk_105 = 0;
        fighter_button_buffer_close(a);
    }
    fighter_button_buffer_next(a);
    if (a->hit_guarded != 0)
        a->unk_0E1 = 1;
    else
        a->unk_0E1 = 0;
    if (a->hit_this_frame == 0) {
        a->hit_this_move = 0;
        a->air_active = 0;
        a->air_hits = 0;
    }
    if (a->hit_landed == 0)
        a->hit_connected = 0;
    a->got_hit_move = a->got_hit;
    if (a->hit_this_frame != 0 && a->life != 0)
        a->hit_freeze = a->hitstun;
    if (a->move_change_kind == 3 || a->move_change_kind == 1 ||
        a->move_rec->anim != a->move->anim)
        a->anim_new = 1;
    s2 = a->move->flags >> 19;
    s2 &= 1;
    if (a->move->flags & 0x200)
        a->unk_14A = 0x78;
    if (a->move_rec->flags & 8)
        a->unk_144 = 9;
    if (a->transition_flag_hi != 0) {
        a->transition_flag_hi = 0;
        a->rot2 -= 0x8000;
        a->rot -= 0x8000;
    }
    if (*(s32 *)((a->slot << 2) + D_80242EA0 + 8) != 0 && a->transition != 0x24) {
        a->rot = a->rot2 = a->rot2 + a->move->cancel_rot;
    }
    *(s32 *)((a->slot << 2) + D_80242EA0 + 8) = 0;
    fighter_angle_sectors_update_maybe(a, b);
    if (a->move_rec->attrs & 0x1000000)
        a->unk_111 = fighter_screen_side_prev_get(a->slot) + 1;
    else
        a->unk_111 = 0;

    switch (a->transition) {
    case 0:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->held = 0;
        a->pose_move = a->move_rec;
        a->rot = a->rot2 = a->angle_opp;
        a->x = a->cur[0];
        a->z = a->cur[2];
        break;
    case 1:
        a->rot = a->rot2;
    case 2:
    case 3:
        STEP_FRAME(a);
        a->rot_mode = 0xB;
        a->held = 0;
        a->reanchor_pending = 1;
        a->pose_move = a->move_rec;
        a->x = a->cur[0];
        a->z = a->cur[2];
        break;
    case 4:
        a->anim_frame = 1;
        a->pose_frame++;
        if (a->pose_move->frames < a->pose_frame)
            a->pose_frame = a->pose_move->frames;
        a->rot_mode = 0xB;
        a->hold_at_frame = a->cancel_frame_delta;
        a->rot = a->rot2;
        if (a->opp_angle_diff < 0x4FA5) {
            a->turn_frames = a->move_rec->active_start - 1;
            if (a->turn_frames <= 0)
                a->turn_frames = 1;
            a->turn_step = (s16)(a->angle_opp - a->rot2) / a->turn_frames;
        }
        a->held = 0;
        break;
    case 5:
        a->anim_frame = 1;
        a->pose_frame++;
        if (a->pose_move->frames < a->pose_frame)
            a->pose_frame = a->pose_move->frames;
        a->hold_at_frame = a->cancel_frame_delta;
        a->rot = a->rot2;
        if (a->opp_angle_diff < 0x4FA4)
            a->rot_mode = 4;
        else
            a->rot_mode = 6;
        a->turn_frames = 0;
        a->turn_step = 0;
        a->held = 0;
        break;
    case 6:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->pose_move = a->move_rec;
        a->rot = a->rot2;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        a->held = 0;
        break;
    case 7:
        a->pose_frame = a->anim_frame = a->move_rec->frames;
        a->pose_move = a->move_rec;
        a->rot = a->rot2;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        a->frame_step = -1;
        a->held = 0;
        break;
    case 8:
        a->anim_frame--;
        if (a->anim_frame <= 0)
            a->anim_frame = 1;
        a->frame_step = -1;
        a->reanchor_pending = 1;
        a->held = 0;
        a->pose_frame = a->anim_frame;
        a->pose_move = a->move_rec;
        a->rot = a->rot2;
        a->x = a->cur[0];
        a->z = a->cur[2];
        break;
    case 9:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->rot_mode = 5;
        a->held = 0;
        a->turn_frames = 0;
        a->turn_step = 0;
        a->pose_move = a->move_rec;
        a->rot = a->heading;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 10:
        a->rot = a->rot2;
        goto turn;
    case 11:
        a->rot = a->heading;
    turn:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->pose_move = a->move_rec;
        if (a->move_rec->active_start != 0)
            *(volatile s16 *)((u8 *)a + 0x13C) = a->move_rec->active_start - 1;
        else if (a->move->frames < 0x10)
            *(volatile s16 *)((u8 *)a + 0x13C) = a->move->frames;
        else
            *(volatile s16 *)((u8 *)a + 0x13C) = 0x10;
        if (a->turn_frames <= 0)
            a->turn_frames = 1;
        if (AS(u16, a->opp_angle_diff) < 0x4000)
            a->heading = a->angle_opp;
        else
            a->heading = a->angle_opp - 0x8000;
        a->turn_step = (s16)(a->heading - a->rot2) / a->turn_frames;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        a->rot_mode = 0xB;
        a->held = 0;
        break;
    case 12:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->pose_move = a->move_rec;
        if (a->opp_angle_diff < 0x4FA4) {
            a->rot_mode = 4;
            a->rot = a->angle_opp;
        } else {
            a->rot_mode = 6;
            a->rot = a->heading;
        }
        a->held = 0;
        a->turn_frames = 0;
        a->turn_step = 0;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 13:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->pose_move = a->move_rec;
        a->rot = a->heading;
        if (a->opp_angle_diff < 0x4FA4) {
            a->rot_mode = 3;
            a->rot = a->angle_opp;
        } else {
            a->rot_mode = 6;
            a->rot = a->heading;
        }
        a->held = 0;
        a->turn_frames = 0;
        a->turn_step = 0;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 14:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->pose_move = a->move_rec;
        a->rot = a->heading;
        if (a->opp_angle_diff < 0x4FA4) {
            a->rot_mode = 2;
            a->rot = a->angle_opp;
        } else {
            a->rot_mode = 6;
            a->rot = a->heading;
        }
        a->held = 0;
        a->turn_frames = 0;
        a->turn_step = 0;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 15:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->rot_mode = 1;
        a->held = 0;
        a->turn_frames = 0;
        a->turn_step = 0;
        a->pose_move = a->move_rec;
        a->rot = a->heading;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 16:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->rot_mode = 0xB;
        a->pose_move = a->move_rec;
        a->rot = a->angle_opp;
        a->turn_frames = a->move_rec->active_start - 1;
        if (a->turn_frames <= 0)
            a->turn_frames = 1;
        a->held = 0;
        a->dash_state = 1;
        a->dash_vx = 0;
        a->dash_vz = 0;
        a->turn_step = (s16)(a->angle_opp - a->rot2) / a->turn_frames;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 17:
        break;
    case 18:
        STEP_FRAME(a);
        a->dash_state = 1;
        a->held = 0;
        a->dash_vx = 0;
        a->dash_vz = 0;
        a->rot_mode = 0xB;
        a->pose_move = a->move_rec;
        a->rot = a->angle_opp;
        a->turn_frames = a->move_rec->active_start - 1;
        if (a->turn_frames <= 0)
            a->turn_frames = 1;
        a->turn_step = (s16)(a->angle_opp - a->rot2) / a->turn_frames;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 19:
        STEP_FRAME(a);
        a->dash_state = 1;
        a->rot_mode = 0xB;
        a->held = 0;
        a->dash_vx = 0;
        a->dash_vz = 0;
        a->pose_move = a->move_rec;
        a->rot = a->angle_opp;
        a->rot2 -= 0x8000;
        a->turn_frames = a->move_rec->active_start - 1;
        if (a->turn_frames <= 0)
            a->turn_frames = 1;
        a->turn_step = (s16)(a->angle_opp - a->rot2) / a->turn_frames;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 20:
        STEP_FRAME(a);
        a->pose_move = a->move_rec;
        if (a->opp_angle_diff < 0x4FA4)
            a->rot_mode = 4;
        else
            a->rot_mode = 6;
        a->held = 0;
        a->turn_frames = 0;
        a->turn_step = 0;
        a->reanchor_pending = 1;
        a->x = a->cur[0];
        a->z = a->cur[2];
        break;
    case 21:
        STEP_FRAME(a);
        a->pose_move = a->move_rec;
        if (a->opp_angle_diff < 0x4FA4)
            a->rot_mode = 2;
        else
            a->rot_mode = 6;
        a->held = 0;
        a->turn_frames = 0;
        a->turn_step = 0;
        a->reanchor_pending = 1;
        a->x = a->cur[0];
        a->z = a->cur[2];
        break;
    case 22:
        STEP_FRAME(a);
        a->rot_mode = 8;
        a->held = 0;
        a->turn_frames = 0;
        a->turn_step = 0;
        a->reanchor_pending = 1;
        a->pose_move = a->move_rec;
        a->x = a->cur[0];
        a->z = a->cur[2];
        break;
    case 23:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->pose_move = a->move_rec;
        a->rot = a->rot2;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        a->rot_mode = 9;
        a->held = 0;
        break;
    case 24:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->held = 0;
        a->rot_mode = 8;
        a->pose_move = a->move_rec;
        a->rot = a->heading;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 25:
        a->held = 0;
        STEP_FRAME(a);
        a->rot_mode = 8;
        a->reanchor_pending = 1;
        a->pose_move = a->move_rec;
        a->x = a->cur[0];
        a->z = a->cur[2];
        break;
    case 26:
    case 27:
        a->anim_frame++;
        a->pose_frame++;
        if (a->anim_frame > a->move_rec->frames) {
            a->pose_frame = a->anim_frame = a->move_rec->frames;
        }
        a->rot = a->rot2;
        a->pose_move = a->move_rec;
        if (a->transition == 0x1A)
            a->unk_106 = 1;
        else
            a->unk_106 = 2;
        break;
    case 28:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->rot_mode = 0xA;
        a->held = 0;
        a->turn_frames = 0;
        a->turn_step = 0;
        a->rot = a->rot2;
        a->pose_move = a->move_rec;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        ((s32 *)D_80242EA0)[a->slot] = 0x18;
        break;
    case 29:
        STEP_FRAME(a);
        a->rot_mode = 0xA;
        a->held = 0;
        a->turn_frames = 0;
        a->turn_step = 0;
        a->rot = a->rot2;
        a->pose_move = a->move_rec;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 30:
        a->air_reaction = 4;
        a->unk_0E6 = 1;
        a->y = a->cur[1];
        a->next_move_no = *throw_rec_get_maybe(a->air_reaction);
        reaction_air_arc_pair_setup(a, b);
        a->anim_frame = a->move_frame;
        a->pose_frame = a->move_frame;
        a->root_follow_mode = 1;
        a->air_active = 1;
        a->held = 0;
        a->pose_move = a->move_rec;
        a->air_hits++;
        {
            s16 t = 0;
            if (!(a->move->flags & 0x10))
                t = AS(s16, a->hit_damage_abs) + a->knock_accum / 2;
            if (t >= 0x42)
                t = 0x42;
            a->recover_frames = a->move_rec->frames;
            a->knock_accum = t;
            a->rot_mode = 0xB;
        }
        if (a->move->flags & 0x10)
            a->rot = a->heading + (u16)a->reactions->damage;
        else
            a->rot = a->heading;
        a->turn_frames = 0;
        a->turn_step = 0;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 31:
    case 32:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->pose_move = a->move_rec;
        if (a->held == 0) {
            a->rot2 = a->angle_opp - 0x8000;
            switch (b->unk_02E) {
            case 0:
                break;
            case 1:
                a->rot2 += 0x4000;
                break;
            case 2:
                a->rot2 -= 0x8000;
                break;
            case 3:
                a->rot2 -= 0x4000;
                break;
            }
            {
                s16 d = 0x10;
                a->turn_frames = d;
                a->rot = a->rot2;
                a->turn_step = (s16)(b->rot2 - a->rot) / d;
            }
            a->x = b->cur[0];
            a->z = b->cur[2];
        } else if (a->held < 0) {
            a->rot = a->rot2 = b->rot;
            a->x = b->cur[0];
            a->z = b->cur[2];
        } else if (a->move_rec->flags & 0x1000) {
            a->rot2 += a->move->cancel_rot;
            a->rot = a->rot2 = b->rot;
            a->x = b->cur[0];
            a->z = b->cur[2];
        }
        a->push_duration = 0;
        a->push_velocity = 0;
        a->push_frames = 0;
        if (a->held < 0)
            a->held = 1;
        else
            a->held++;
        break;
    case 36:
        if (a->held >= 0) {
            if ((AS(s16, hit_list_select(a, (s32)b, a->move)->damage) != 0 &&
                 a->anim_frame < a->move->active_start) ||
                b->unk_14A != 0)
                a->unk_10C = 1;
        }
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->unk_0DE = 1;
        a->pose_move = a->move_rec;
        if (a->held >= 0) {
            a->rot = a->rot2 = a->rot2 - 0x8000;
            a->x = a->cur[0];
            a->z = a->cur[2];
            fighter_sound_script_reset(a);
        } else if (a->move_rec->flags & 0x1000) {
            a->rot = a->rot2 = a->rot2 + a->move->cancel_rot;
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        if (a->held > 0)
            a->held = -1;
        else
            a->held--;
        if (b->move_rec->hold_frame != 0) {
            a->recover_frames = b->move_rec->hold_frame + a->move_rec->frames;
        } else {
            r = b->move_rec->frames - a->move_rec->frames;
            if (r > 0)
                a->recover_frames = a->move_rec->frames + r;
            else
                a->recover_frames = b->move_rec->frames;
            if (a->recover_frames < 0)
                a->recover_frames = 0;
            if (a->recover_frames > 0x12C)
                a->recover_frames = 0x12C;
        }
        a->knock_accum = (AS(s16, hit_list_select(b, (s32)a, b->move_rec)->damage) << 5) / 45 + 0x22;
        if (a->knock_accum >= 0x42)
            a->knock_accum = 0x42;
        if (a->knock_accum < 0x23)
            a->knock_accum = 0x22;
        a->push_duration = 0;
        a->push_velocity = 0;
        a->push_frames = 0;
        break;
    case 37:
        a->push_curve = p = ((u16 *)a->reactions->curve_d);
    r37:
        a->push_duration = p[0];
        a->push_curve = p + 1;
        a->push_velocity = p[1];
        a->push_curve = p + 2;
        a->push_frames = 8;
        {
            s16 k;
            k = (s16)a->reactions->damage - 0x8000;
            a->anim_frame = 1;
            a->pose_frame = 1;
            a->held = 0;
            a->pose_move = a->move_rec;
            a->push_angle = a->angle_opp + k;
        }
        if (a) {
            a->rot_mode = 7;
            a->turn_frames = 0;
            a->turn_step = 0;
            a->rot = a->heading;
        } else {
            a->rot_mode = 7;
            a->turn_frames = 0;
            a->turn_step = 0;
            a->rot = a->heading;
        }
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 38:
        a->y = a->cur[1];
        reaction_air_arc_pair_setup(a, b);
        a->anim_frame = a->move_frame;
        a->pose_frame = a->move_frame;
        a->root_follow_mode = 1;
        a->air_active = 1;
        a->held = 0;
        a->pose_move = a->move_rec;
        a->air_hits++;
        {
            s16 t = 0;
            if (!(a->move->flags & 0x10))
                t = AS(s16, a->hit_damage_abs) + a->knock_accum / 2;
            if (t >= 0x42)
                t = 0x42;
            a->recover_frames = a->move_rec->frames;
            a->knock_accum = t;
            a->rot_mode = 0xB;
        }
        if (a->move->flags & 0x10)
            a->rot = a->heading + (u16)a->reactions->damage;
        else
            a->rot = a->heading;
        a->turn_frames = 0;
        a->turn_step = 0;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 39:
        {
            s16 t = 0;
            if (!(a->move->flags & 0x10))
                t = AS(s16, a->hit_damage_abs) + a->knock_accum / 2;
            if (t >= 0x42)
                t = 0x42;
            a->recover_frames = a->move_rec->frames;
            a->knock_accum = t;
        }
        {
            u16 *q = ((u16 *)a->reactions->curve_c);
            a->push_curve = q;
            a->push_duration = q[0];
            a->push_curve = q + 1;
            a->push_velocity = q[1];
            a->push_curve = q + 2;
        }
        a->push_frames = 8;
        {
            s16 k;
            k = FIELD(a->reactions, s16, 0x10) - 0x8000;
            a->anim_frame = 1;
            a->pose_frame = 1;
            a->knock_accum = 0;
            a->held = 0;
            a->pose_move = a->move_rec;
            a->push_angle = a->angle_opp + k;
        }
        goto r41;
    case 40:
        {
            s16 t = 0;
            if (!(a->move->flags & 0x10))
                t = AS(s16, a->hit_damage_abs) + a->knock_accum / 2;
            if (t >= 0x42)
                t = 0x42;
            a->recover_frames = a->move_rec->frames;
            a->knock_accum = t;
        }
        a->push_curve = p = ((u16 *)a->reactions->curve_b);
        goto r37;
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
        {
            s16 t = 0;
            if (!(a->move->flags & 0x10))
                t = AS(s16, a->hit_damage_abs) + a->knock_accum / 2;
            if (t >= 0x42)
                t = 0x42;
            a->recover_frames = a->move_rec->frames;
            a->knock_accum = t;
        }
        {
            u16 *q = ((u16 *)a->reactions->curve_a);
            a->push_curve = q;
            a->push_duration = q[0];
            a->push_curve = q + 1;
            a->push_velocity = q[1];
            a->push_curve = q + 2;
        }
        a->push_frames = 8;
        if (a->transition == 0x2C) {
            s16 k = (s16)a->reactions->damage - 0x8000;
            a->push_angle = a->heading + k;
        } else {
            s16 k = (s16)a->reactions->damage - 0x8000;
            a->push_angle = a->angle_opp + k;
        }
        fighter_rep_count_update(a);
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->held = 0;
        a->pose_move = a->move_rec;
    r41:
        a->rot_mode = 0xB;
        a->turn_frames = 0;
        a->turn_step = 0;
        a->rot = a->rot2;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 33:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->held = 0;
        a->rot_mode = 8;
        a->pose_move = a->move_rec;
        a->rot = a->rot2 = a->angle_opp;
        a->x = a->cur[0];
        a->z = a->cur[2];
        break;
    case 34:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->held = 0;
        a->rot_mode = 0xC;
        a->pose_move = a->move_rec;
        a->rot = a->heading;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    case 35:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->held = 0;
        a->rot_mode = 0xD;
        a->pose_move = a->move_rec;
        a->rot = a->heading;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    default:
        a->anim_frame = 1;
        a->pose_frame = 1;
        a->pose_move = a->move_rec;
        a->rot2 = a->rot = a->angle_opp;
        if (s2) {
            a->x = a->cur[0];
            a->z = a->cur[2];
        }
        break;
    }
    a->move = a->move_rec;
    a->move_rec = NULL;
    a->unk_152 = a->move_no;
    a->move_no = a->next_move_no;
    a->next_move_no = -1;
    if (a->move->active_start != 0) {
        if (a->move->limbs[2] != 0)
            a->unk_104 = 2;
        else if (a->move->limbs[0] != 0)
            a->unk_104 = 1;
        else
            a->unk_104 = 0;
    } else {
        a->unk_104 = 0;
    }
    if (a->anim_new != 0)
        a->move_tick = 1;
    else
        a->move_tick = a->anim_frame;
    a->last_transition = a->transition;
    a->transition = 0;
    a->transition_flag_hi = 0;
    a->unk_15A = 0;
#ifdef PORT_PS1
    if (a->table == PORT_TABLE_GON && a->anim_frame == 1 && a->move->air_start != a->anim_frame)
        a->y = 0;
#endif
}

#undef STEP_FRAME

void cancel_cond_cache_fill(s32 n, Player *p, Player *q)
{
    s32 v = -1;
    s16 h;
    s16 k;
    s32 t;

    if (p->hit_landed != 0 && q->in_air == 0 && q->unk_11E == 0) {
        h = p->opp_angle_diff;
        if (h < 0x2AAA) {
            t = AS(s32, q->move_attr);
            if (t & 0x80) {
                if (t & 0x200) {
                    k = q->unk_02E;
                    if (k == 0) {
                        v = 0xE;
                    } else if (k == 1) {
                        v = 0x10;
                    } else if (k == 3) {
                        v = 0x11;
                    } else if (k == 2) {
                        v = 0xF;
                    }
                } else {
                    k = q->unk_02E;
                    if (k == 0) {
                        v = 0xA;
                    } else if (k == 1) {
                        v = 0xC;
                    } else if (k == 3) {
                        v = 0xD;
                    } else if (k == 2) {
                        v = 0xB;
                    }
                }
            } else if (t & 0x40) {
                k = q->unk_02E;
                if (k == 0) {
                    v = 2;
                } else if (k == 1) {
                    v = 4;
                } else if (k == 3) {
                    v = 5;
                } else if (k == 2) {
                    v = 3;
                }
            } else if (t & 0x20) {
                k = q->unk_02E;
                if (k == 0) {
                    v = 6;
                } else if (k == 1) {
                    v = 8;
                } else if (k == 3) {
                    v = 9;
                } else if (k == 2) {
                    v = 7;
                }
            }
        } else if (h >= 0x5556 && (AS(s32, q->move_attr) & 2)) {
            k = q->unk_02E;
            if (k == 0) {
                v = 0x12;
            } else if (k == 2) {
                v = 0x13;
            }
        }
    }
    {
        s32 k2 = n << 2;
        *(s32 *)(k2 + (s32)cancel_cond_cache) = v;
    }
}

s32 ai_rand_range(s32);
s32 flag_byte_get(u8 *, s32);

u8 char_variant_pick(s32 arg0, s32 arg1)
{
    s16 t;
    s32 r;
    s32 v;
    u8 *e;
    u8 *p;
    u8 *tbl;
    s32 a;

    t = arg1 - 1;
    if (t == 0xF) {
        a = (s16)arg0;
        tbl = char_variants;
loop:
        v = ai_rand_range(0x22) & 0xFF;
        if (flag_byte_get(D_802FE178, v) == 0)
            goto loop;
        e = *(u8 **)((v << 5) + (s32)tbl);
        if (a == e[9])
            goto loop;
        if (v == 0xF)
            goto loop;
        if (v == 0x21)
            goto loop;
        return ((volatile u8 *)e)[9];
        do { } while (0);
    }
    if (t == 0x22) {
        for (;;) {
            r = ai_rand_range(0x22);
            switch (r & 0xFF) {
            case 11: case 14: case 15: case 16: case 17:
            case 20: case 21: case 22: case 27: case 29: case 33:
                break;
            default:
                return (*(u8 **)(((r & 0xFF) << 5) + (s32)char_variants))[9];
            }
        }
    } else {
        { u8 *b = char_variants; return (*(u8 **)((t << 5) + (s32)b))[9]; }
    }
}

s32 hit_cond_test(Player *, Player *, s32);

HitEntry *hit_list_select(Player *pl, s32 arg1, Move *m)
{
    HitEntry *p;
    u16 c;

    p = (HitEntry *)hit_lists + m->hits;
    c = p->cond;
    if (c != 0xFFFF) {
        do {
            if (hit_cond_test(pl, arg1, (s16)c))
                return p;
            p++;
            c = p->cond;
        } while (c != 0xFFFF);
    }
    return p;
}

void fighter_move_12c0_start_maybe(Player *p, Player *q)
{
    s16 n;
    Move *r;
    s16 v;

    n = 0x12C0;
    p->next_move_no = n;
    r = move_ptr_get(p, n);
    p->move = r;
    p->pose_move = r;
    p->move_rec = r;
    p->anim_frame = 1;
    p->move_frame = 1;
    v = transition_resolve(p, 0);
    p->transition = v;
    p->transition_flag_hi = 0;
    p->unk_15A = 0;
    p->unk_15E = 0;
    p->unk_15C = 0;
    fighter_move_advance(p, q);
}

void fighter_pair_bones_set(Player *, Player *);
s16 transition_resolve(Player *, s16);
Move *move_ptr_get(Player *, s16);
void fighter_move_advance(Player *, Player *);

void fighters_loser_alive_move_start(Player *a, Player *b)
{
    Player *p;
    u16 *q;
    Move *m;
    u16 t;
    s32 i = 0;

    p = a;
    do {
        q = p->unk_1234;
        if (q == NULL) {
            AS(u16, p->next_move_no) = 0x129C;
        } else {
            AS(u16, p->next_move_no) = q[0];
            p->x = ((s16 *)q)[1];
            p->z = ((s16 *)q)[2];
            t = q[3];
            AS(u16, p->opp_angle_diff) = t;
            AS(u16, p->rot2) = t;
            AS(u16, p->rot) = t;
            if (i == 1)
                fighter_pair_bones_set(a, b);
        }
        m = move_ptr_get(p, (s16)AS(u16, p->next_move_no));
        i++;
        p->move = m;
        p->pose_move = m;
        p->move_rec = m;
        p->anim_frame = 1;
        p->move_frame = 1;
        p->transition = transition_resolve(p, 6);
        AS(u16, p->transition_flag_hi) = 0;
        AS(u16, p->unk_15A) = 0;
        p = b;
        AS(u16, a->unk_15E) = 0;
        AS(u16, a->unk_15C) = 0;
    } while (i < 2);
    fighter_move_advance(a, b);
}

void fighter_move_advance(Player *, Player *);
s16 transition_resolve(Player *, s16);
Move *move_ptr_get(Player *, s16);

void fighters_loser_ko_move_1290_start(Player *p, Player *q)
{
    Player *cur;
    s32 i;
    Move *m;
    s16 k;
    s16 t;

    i = 0;
    cur = p;
    k = 0x1290;
    do {
        cur->next_move_no = k;
        m = move_ptr_get(cur, 0x1290);
        cur->move = m;
        cur->pose_move = m;
        cur->move_rec = m;
        cur->anim_frame = 1;
        cur->move_frame = 1;
        t = transition_resolve(cur, 6);
        i++;
        cur->transition = t;
        cur->transition_flag_hi = 0;
        cur->unk_15A = 0;
        cur = q;
        p->unk_15E = 0;
        p->unk_15C = 0;
    } while (i < 2);
    fighter_move_advance(p, q);
}

HitEntry *hit_list_select(Player *, s32, Move *);
Move *move_ptr_get(Player *, s16);
s16 transition_resolve(Player *, s16);

void fighter_partner_move_start_maybe(Player *p, Player *q)
{
    HitEntry *h;
    u16 v;
    s16 r;

    h = hit_list_select(q, (s32)p, q->move_rec);
    v = ((ReactionSet *)reaction_sets)[h->reactions].victim[0];
    AS(u16, p->next_move_no) = v;
    p->move_rec = move_ptr_get(p, (s16)v);
    p->anim_frame = 1;
    p->move_frame = 1;
    r = transition_resolve(p, 0x24);
    p->transition = r;
    AS(u16, p->unk_15E) = 0;
    AS(u16, p->unk_15C) = 0;
    AS(u16, p->transition_flag_hi) = AS(u16, q->transition_flag_hi);
    AS(u16, q->transition_flag_hi) = 0;
    AS(u16, p->unk_15A) = 0;
}

void fighter_move_advance(Player *, Player *);
s16 transition_resolve(Player *, s16);
Move *move_ptr_get(Player *, s16);

void fighter_ko_move_start(Player *arg0, Player *arg1)
{
    Move *temp_v0;

    temp_v0 = move_ptr_get(arg0, 0x1291);
    arg0->move = temp_v0;
    arg0->pose_move = temp_v0;
    arg0->move_rec = temp_v0;
    arg0->anim_frame = 1;
    arg0->move_frame = 1;
    arg0->transition = transition_resolve(arg0, 6);
    arg0->transition_flag_hi = 0;
    arg0->unk_15A = 0;
    arg0->unk_15E = 0;
    arg0->unk_15C = 0;
    AS(s8, arg0->hit_guarded) = 0;
    AS(s8, arg0->got_hit) = 1;
    AS(s16, arg0->hit_level) = 0;
    fighter_move_advance(arg0, arg1);
}

s16 throw_start(Player *, Player *);
u16 *throw_rec_get_maybe(s16);
Move *move_ptr_get(Player *p, s16 n);
s16 transition_resolve(Player *p, s16 n);
void fighter_move_advance(Player *a, Player *b);

/* Start the throw chosen by throw_start (move, timers, flags), then fighter_move_advance. */
void fighter_throw_begin(Player *p, Player *opp)
{
    s16 thr;
    Move *m;
    u16 id;

    thr = throw_start(p, opp);
    p->air_reaction = thr;
    id = *throw_rec_get_maybe(thr);
    AS(u16, p->next_move_no) = id;
    m = move_ptr_get(p, (s16)id);
    p->move = m;
    p->pose_move = m;
    p->move_rec = m;
    p->transition = transition_resolve(p, 0x26);
    p->transition_flag_hi = 0;
    p->unk_15A = 0;
    p->unk_15E = 0;
    p->unk_15C = 0;
    AS(s8, p->hit_guarded) = 0;
    AS(s8, p->got_hit) = 1;
    AS(s16, p->hit_level) = 0;
    fighter_move_advance(p, opp);
}

Cancel *cancel_on_hit_find(Cancel *p, s16 n, Player *pl, s32 arg3);
Move *move_ptr_get(Player *p, s16 n);
s16 transition_resolve(Player *p, s16 n);

void fighter_hit_cancel_try(Player *a, Player *b)
{
    Move *m;
    Cancel *p;
    Cancel *c;
    u16 b4;
    s16 nx;
    s32 e;

#ifdef PORT_PS1
    if (b->character == PORT_CHAR_GON)      /* Tekken 3: no throw follows a hit on him */
        return;
#endif
    a->forced_damage = 0;
    if (a->hit_this_frame != 0) {
        m = a->move;
        p = cancel_on_hit_find((Cancel *)m->cancels, a->anim_frame, a, (s32)b);
        if (p->type != 0x8000) {
            c = p;
            nx = (s16)c->next;
            a->next_move_no = nx;
            a->move_rec = move_ptr_get(a, nx);
            b4 = AS(u16, a->anim_frame);
            a->move_frame = c->count;
            e = c->frame_max;
            a->hit_this_move = 0;
            a->hit_this_frame = 0;
            a->hit_guarded = 0;
            a->got_hit = 0;
            AS(u16, a->hit_cooldown) = 0;
            a->cancel_frame_delta = e - b4;
            b->hit_landed = 0;
            b->unk_0DD = 0;
            b->hit_connected = 0;
            a->transition = transition_resolve(a, c->kind & 0x7F);
            a->transition_flag_hi = 0;
            a->unk_15A = 0;
            a->unk_15C = 0;
            a->unk_15E = 0;
            a->unk_15C = 0;
            a->forced_damage = b->attack_damage / 2 + 0x19;
        }
    }
}

s32 fighter_transition_frame_get(Player *p)
{
    switch (p->transition) {
    case 0:
    default:
        return 0;
    case 2: case 18: case 19: case 20: case 21: case 22: case 25: case 26: case 29: case 46:
        return p->move_frame;
    case 7: case 8:
        return 0;
    }
}

s32 hit_cond_test(Player *, Player *, s32);

void fighter_attack_damage_set(Player *pl, s32 arg, Move *m)
{
    HitEntry *e;
    u16 d;
    s32 v;

    e = (HitEntry *)((u8 *)hit_lists + m->hits * 10);
    while (e->cond != 0xFFFF) {
        if (hit_cond_test(pl, arg, (s16)e->cond) != 0)
            break;
        e++;
    }
    d = e->damage;
    AS(u16, pl->attack_damage) = d;
    v = d & 0xC000;
    pl->unk_107 = v >> 14;
    AS(u16, pl->attack_damage) = AS(u16, pl->attack_damage) & 0x3FFF;
    if (pl->unk_107 == 1)
        AS(u16, pl->attack_damage) = 0;
}

s32 fighter_command_test(Player *, void *, u16, u16);
s32 hit_cond_test(Player *, Player *, s32);
s32 cancel_on_hit_cond_test(Cancel *, Player *, Player *);

Cancel *cancel_on_hit_find(Cancel *p, s16 n, Player *pl, s32 arg3)
{
    Cancel *last;
    u16 s6 = pl->input_dirs;
    u16 s5 = pl->buttons_new;
    s32 t;

    while (p->type != 0x8000) {
        if (p->type == 0x800D) {
            last = p;
            p = (Cancel *)port_cancel_call(p);
        } else if (p->type == 0x800E) {
            p = last;
            goto next;
        }
        if (n < p->frame_min)
            goto next;
        if (p->frame_max < n)
            goto next;
        if (fighter_command_test(pl, p, s6, s5) == 0)
            goto next;
        if (hit_cond_test(pl, arg3, p->key_test) == 0)
            goto next;
        t = p->cond;
        t &= 0x7F;
        if (t < 0x61)
            goto next;
        if (cancel_on_hit_cond_test(p, pl, (Player *)arg3))
            return p;
next:
        p++;
    }
    return p;
}

/* Returns 1 when n is 0, or when n is one of the first 4 bytes at p. */
s32 move_limb_test(u8 *p, u16 n)
{
    s16 i;
    s32 r;

    r = 0;
    if (n == 0) {
        r = 1;
    } else {
        for (i = 0; i < 4; i++) {
            if (*p++ == n) {
                r = 1;
                break;
            }
        }
    }
    return r;
}

s32 move_active_pending_test(Player *p)
{
    Move *m;
    u8 v;

    m = p->move_rec;
    if (p->move_change_kind == 3)
        return 0;
    v = m->active_start;
    if (v != 0) {
        if (m->frames < v || m->active_end < p->anim_frame)
            return 0;
        return 1;
    }
    return 1;
}

s32 move_active_ahead_test(Player *p);

s16 transition_resolve(Player *p, s16 n)
{
    s16 s;
    s32 x;

    s = n;
    switch (n) {
    case 2:
        if (move_active_ahead_test(p) != 0)
            s = 0x14;
        break;
    case 12:
    case 13:
    case 14:
    case 15:
        x = p->move_rec->active_start;
        goto tail;
    case 20:
    case 21:
        x = move_active_ahead_test(p);
    tail:
        if (x == 0)
            s = 0xB;
        break;
    case 25:
        if (move_active_ahead_test(p) != 0)
            s = 0x16;
        break;
    case 16:
        s = 0x10;
        break;
    }
    return (s16)s;
}

void fighter_rep_count_update(Player *p)
{
    u16 a = AS(u16, p->transition);
    if ((u16)(a - 0x29) < 2 || (s16)a == 0x2D) {
        s32 t;
        if (p->rep_timer != 0) {
            if (p->rep_transition == (s16)a)
                p->rep_count = p->rep_count + 1;
        } else {
            p->rep_count = 0;
        }
        t = p->move_rec->frames + 0xA;
        p->rep_transition = AS(u16, p->transition);
        p->rep_timer = t;
    }
}

void cancel_cond_cache_clear(s32 n)
{
    n <<= 2;
    *(s32 *)((u8 *)cancel_cond_cache + n) = 0;
}

s32 angle_sin(s16);
s32 angle_cos(s16);

void fighter_dir_xz_set_maybe(void *arg0, void *arg1) {
    s16 temp_v1;

    temp_v1 = FIELD(arg0, s16, 0xFA);
    if ((temp_v1 == 0x1E) || (temp_v1 == 0x26)) {
        FIELD(arg0, s16, 0xF2) = (s16) ((FIELD(arg0, s16, 0xF0) * angle_sin(FIELD(arg1, s16, 0x26))) / 32767);
        FIELD(arg0, s16, 0xF6) = (s16) ((FIELD(arg0, s16, 0xF0) * angle_cos(FIELD(arg1, s16, 0x26))) / 32767);
    }
}

s32 move_active_ahead_test(Player *p)
{
    u8 *q;
    s32 r = 0;

    q = ((u8 *)p->move_rec);
    if (q[0x2C] != 0) {
        if (p->move_frame + 1 < q[0x2D]) {
            r = !(q[0x18] < q[0x2D]);
        }
    }
    return r;
}

s16 fighter_screen_side_get(s32);
void ai_pad_update_relay_maybe(Player *, u16 *, u16 *);
void fighter_apply_input(Player *, s16, u16, u16);

#ifdef PORT_PS1
/* The code of the computer is in memory only for the modes where it can play (port/rules.c). */
#define ai_pad_update_relay_maybe(p, held, pressed) \
    (port_rules.ai ? ai_pad_update_relay_maybe(p, held, pressed) : (void)(*(held) = *(pressed) = 0))
#endif

void fighter_input_update(Player *p)
{
    u16 sp10;
    u16 sp12;
    u16 c;
    s16 n;

    if (D_80243C08[0] == 0) {
        switch (p->unk_3E6) {
        case 1:
            if (D_80243608[0] != 0) {
                D_80243608[0] = 0;
                D_80242EB4[0] = (u16)pad_held_maybe[0];
            }
            n = fighter_screen_side_get(0);
            c = (u16)pad_held_maybe[0];
            sp10 = c;
            sp12 = c & (c ^ D_80242EB4[0]);
            D_80242EB4[0] = c;
            break;
        case 2:
            if (D_80243608[1] != 0) {
                D_80243608[1] = 0;
                D_80242EB4[1] = (u16)p2_pad_held_maybe[0];
            }
            n = fighter_screen_side_get(1);
            c = (u16)p2_pad_held_maybe[0];
            sp10 = c;
            sp12 = c & (c ^ D_80242EB4[1]);
            D_80242EB4[1] = c;
            break;
        case -1:
            n = -1;
            sp10 = 0;
            sp12 = 0;
            break;
        default:
            n = 0;
            ai_pad_update_relay_maybe(p, &sp10, &sp12);
            break;
        }
    } else {
        n = 0;
        ai_pad_update_relay_maybe(p, &sp10, &sp12);
    }
    fighter_apply_input(p, n, sp10, sp12);
}

void fighter_apply_input(Player *p, s16 n, u16 a2, u16 a3)
{
    u16 t2 = a2;
    u16 t1;
    s32 t8;
    s32 k;
    u32 v1;
    u16 *q;
    u16 t3;
    u16 a3v;
    u16 s3;
    s32 s2, s1, s0;
    u16 t9, t7;
    s32 t6, t5, t4;
    u16 a0v;
    u16 a1v, a2v;
    u16 old;
    s32 one;

    {
    s32 k0 = p->slot;
    t1 = a3;
#ifdef PORT_PS1
    if ((*(u32 *)((k0 << 2) + (u32)D_80243598) >= 0x1D15) || D_802435DC != 0 || port_one) {   /* nobody to call in */
#else
    if ((*(u32 *)((k0 << 2) + (u32)D_80243598) >= 0x1D15) || D_802435DC != 0) {
#endif
        t2 = a2 & 0xFF7F;
        t1 = a3 & 0xFF7F;
    }
    }

    v1 = 0;
    if (AS(u32, p->history_pos) < 0x3B)
        v1 = AS(u32, p->history_pos) + 1;
    AS(u32, p->history_pos) = v1;

    t8 = 5;
    if ((u16)n < 2) {
        q = (u16 *)(n * 18 + (u32)D_80010734);
        for (k = 1; k < 10; k++) {
            if (*q++ == (t2 & 0x3C00))
                break;
        }
        if (k < 10)
            t8 = k;
    }

    {
        u16 m = t2 & 0x200;
        t3 = m != 0;
    }
    a3v = t3 << 4;
    s3 = t2 & 0x100;
    if (s3)
        a3v |= 0x20;
    s2 = t2 & 0x40;
    if (s2)
        a3v |= 0x40;
    s1 = t2 & 0x20;
    if (s1)
        a3v |= 0x80;
    s0 = t2 & 0x80;
    if (s0)
        a3v |= 0x100;
    p->unk_3F4 = a3v | t8;

    a0v = 0;
    t9 = t1 & 0x200;
    if (t9) {
        a0v = 0x10;
        p->unk_508 += 1;
    }
    t7 = t1 & 0x100;
    if (t7) {
        a0v |= 0x20;
        p->unk_50C += 1;
    }
    t6 = t1 & 0x40;
    if (t6) {
        a0v |= 0x40;
        p->unk_510 += 1;
    }
    t5 = t1 & 0x20;
    if (t5) {
        a0v |= 0x80;
        p->unk_514 += 1;
    }
    t4 = t1 & 0x80;
    if (t4) {
        a0v |= 0x100;
        p->unk_518 += 1;
    }

    a1v = 0;
    a2v = t3;
    *(u16 *)((u8 *)p + (p->history_pos << 1) + 0x404) = a0v | t8;
    if (s3)
        a2v = t3 | 2;
    if (s2)
        a2v |= 4;
    if (s1)
        a2v |= 8;
    if (s0)
        a2v |= 0x4000;
    if (t9)
        a1v = 1;
    if (t7)
        a1v |= 2;
    if (t6)
        a1v |= 4;
    if (t5)
        a1v |= 8;
    if (t4)
        a1v |= 0x4000;
    {
    s32 sh = (t8 & 0xF) + 4;
    p->unk_3EC = a2v;
    one = 1;
    p->buttons_new = a1v;
    AS(s16, p->input_dirs) = one << sh;
    }

    old = *(u16 *)((u8 *)p + (p->history_pos << one) + 0x490);
    if (old & 0x200)
        p->unk_508 -= 1;
    if (old & 0x100)
        p->unk_50C -= 1;
    if (old & 0x40)
        p->unk_510 -= 1;
    if (old & 0x20)
        p->unk_514 -= 1;
    if (old & 0x80)
        p->unk_518 -= 1;
    *(u16 *)((u8 *)p + (p->history_pos << 1) + 0x490) = t1;

    if (p->unk_0E4 == 0 || !(*(u32 *)&p->clean_hit & 0xFFFFFF00)) {
        s32 e1 = (u16)(t1 & 0x200);
        s32 e2 = (u16)(t1 & 0x100);
        s32 b = (t2 & 0x300) == 0x300;
        if (b) {
            if (e1) goto s123;
            if (e2) {
s123:
                p->press_both = one;
                goto done;
            }
        }
        if (e1) {
            p->press_10 = 1;
        } else if (e2) {
            p->press_20 = 1;
        } else {
            p->press_both = 0;
            p->press_10 = 0;
            p->press_20 = 0;
        }
    }
done:
    if (AS(u32, p->btnbuf_count) < 10) {
        if (p->btnbuf_timer > 0)
            p->btnbuf_timer -= 1;
        if (a0v != 0) {
            if (p->btnbuf_timer > 0) {
                if ((a3v & ~a0v) == (p->btnbuf[p->btnbuf_count] & 0xF0)) {
                    p->btnbuf[p->btnbuf_count] = a3v + t8;
                    goto set3;
                }
            }
            if (p->btnbuf_count < 9) {
                p->btnbuf_count += 1;
                p->btnbuf[p->btnbuf_count] = a3v + t8;
set3:
                p->btnbuf_timer = 3;
            }
        }
    }
}

s32 fighter_button_buffer_test(Player *p, u16 n)
{
    s32 cnt = p->btnbuf_count;
    s32 idx = p->btnbuf_read;
    s32 o;
    u16 e;
    u16 hi;
    u16 lo;
    u16 m;

    if (idx >= cnt)
        return 0;
    o = idx * 2;
    e = *(u16 *)((u8 *)p + o + 0x47C);
    lo = e & 0xF;
    hi = e >> 4;
    if ((n & 0x3FE0) != 0 && !(((s16)n >> (lo + 4)) & 1))
        return 0;
    if ((n & 0x1F) == 0x10)
        return 1;
    if (n & 0x10) {
        m = n & 0xF;
        if (!(hi & m))
            return 0;
        return (hi & ~m) == 0;
    }
    m = n & 0xF;
    return hi == m;
}

s32 input_sequence_match(Player *p, s16 *seq)
{
    s32 r = 0;
    s32 idx = p->history_pos;
    s32 n = seq[0];
    s16 *t = seq + 1;
    u16 cur, h, bc;
    s16 bits;
    u16 dirs;
    s32 ok, ok2, o;
    s16 c1;
    u16 h1;
    u16 bc1;

    while (*t != 0)
        t++;
    t--;
    cur = *t;
    if ((cur & 0xF) == cur) {
        idx = ((u32)idx < 0x3B) ? idx + 1 : 0;
    } else {
        h = (o = idx * 2, *(u16 *)((u8 *)p + o + 0x404));
        if ((cur & 0xF) != (h & 0xF))
            goto end;
        c1 = cur >> 8;
        bc1 = p->unk_3EC;
        h1 = p->buttons_new;
        if ((c1 & 0x1F) == 0x10) {
            ok = 1;
        } else if (c1 & 0x10) {
            ok = c1 & (h1 & 0x400F);
        } else {
            s32 q;
            q = 0;
            if ((c1 & 0xF) == 0 && h1 == 0) {
                ok = 1;
            } else {
                cur = c1 & 0x400F;
                if (h1 & cur)
                    q = cur == (bc1 & cur);
                ok = q;
            }
        }
        if (!ok)
            goto end;
        t--;
        if (t == seq) {
            r = 1;
            goto end;
        }
        cur = *t;
    }

    while (n > 0) {
        idx = (idx > 0) ? idx - 1 : 0x3B;
        h = (o = idx * 2, *(u16 *)((u8 *)p + o + 0x404));
        if ((cur & 0xF) != (h & 0xF))
            ok2 = 0;
        else if (bits = cur >> 8, dirs = h >> 4, (bits & 0x1F) == 0x10)
            ok2 = 1;
        else if (bits & 0x10)
            ok2 = dirs & (bits & 0xF);
        else
            ok2 = ((dirs ^ bits) & 0xF) == 0;
        if (ok2) {
            t--;
            n--;
            if (t == seq) {
                r = 1;
                break;
            }
            cur = *t;
        } else {
            n--;
            if ((h >> 4) != 0)
                break;
        }
    }
end:
    return r;
}

extern u8 cmd_codes[];
s32 fighter_button_buffer_test(Player *p, u16 n);
s32 input_sequence_match(Player *p, s16 *seq);

s32 fighter_command_test(Player *p, void *in, u16 a2, u16 a3)
{
    u16 c;
    u16 bc;
    u16 m;
    u32 v;
    s32 idx;
    s32 n;
    s32 k;
    s32 o;
    u16 h;

    c = *(u16 *)in;
    if (*(s16 *)in >= 0) {
        if ((c & 0x3FE0) && !(c & a2)) {
        ret0:
            return 0;
        }
        bc = p->unk_3EC;
        if ((c & 0x401F) == 0x10)
            return 1;
        if (c & 0x10)
            { m = a3 & 0x400F; return c & m; }
        idx = 0;
        if ((c & 0x400F) == 0 && a3 == 0)
            return 1;
        m = c & 0x400F;
        if (a3 & m)
            idx = m == (bc & m);
        return idx;
    }
    v = c;
    if (v <= 0x800E) {
    switch (v) {
    case 0x8000:
    default:
        goto ret0;
    case 0x8001:
        c = 0;
        idx = p->history_pos;
        k = 6;
        if (((o = idx * 2, *(u16 *)((u8 *)p + o + 0x404)) & 0xF) == k) {
            idx = (idx > 0) ? idx - 1 : 0x3B;
            if (((o = idx * 2, *(u16 *)((u8 *)p + o + 0x404)) & 0xF) != 5)
                goto out1;
            n = 0x13;
            do {
                idx = (idx > 0) ? idx - 1 : 0x3B;
                h = ((o = idx * 2, *(u16 *)((u8 *)p + o + 0x404)) & 0xF);
                if (h == 5)
                    n--;
                else if (k == h)
                    break;
                else
                    goto out1;
            } while (n > 0);
            if (n <= 0)
                goto out1;
            do {
                idx = (idx > 0) ? idx - 1 : 0x3B;
                if (k != ((o = idx * 2, *(u16 *)((u8 *)p + o + 0x404)) & 0xF))
                    break;
                n--;
            } while (n > 0);
            if (n <= 0)
                goto out1;
            c = 1;
        }
    out1:
        return c;
    case 0x8002:
        c = 0;
        idx = p->history_pos;
        k = 4;
        if (((o = idx * 2, *(u16 *)((u8 *)p + o + 0x404)) & 0xF) == k) {
            idx = (idx > 0) ? idx - 1 : 0x3B;
            if (((o = idx * 2, *(u16 *)((u8 *)p + o + 0x404)) & 0xF) != 5)
                goto out2;
            n = 0x13;
            do {
                idx = (idx > 0) ? idx - 1 : 0x3B;
                h = ((o = idx * 2, *(u16 *)((u8 *)p + o + 0x404)) & 0xF);
                if (h == 5)
                    n--;
                else if (k == h)
                    break;
                else
                    goto out2;
            } while (n > 0);
            if (n <= 0)
                goto out2;
            do {
                idx = (idx > 0) ? idx - 1 : 0x3B;
                if (k != ((o = idx * 2, *(u16 *)((u8 *)p + o + 0x404)) & 0xF))
                    break;
                n--;
            } while (n > 0);
            if (n <= 0)
                goto out2;
            c = 1;
        }
    out2:
        return c;
    case 0x8007:
        return !(p->unk_508 < 4);
    case 0x8008:
        return !(p->unk_50C < 4);
    case 0x8009:
        return !(p->unk_510 < 4);
    case 0x800A:
        return !(p->unk_514 < 4);
    case 0x800B:
        if (p->unk_113 == 0)
            goto ret0;
        p->unk_113 = 0;
        return 1;
    case 0x800C:
        return fighter_button_buffer_test(p, ((u16 *)in)[2]);
    }
    } else {
        return input_sequence_match(p, (s16 *)(cmd_codes - 0x1001E + v * 2));
    }
}

void fighter_input_reset(Player *p)
{
    u16 *a;
    u16 *b;
    s32 n;

    a = (u16 *)((u8 *)p + 0x404);
    b = (u16 *)((u8 *)p + 0x490);
    n = 0x3C;
    do {
        *a = 5;
        a++;
        *b = 0;
        b++;
        n--;
    } while (n > 0);
    p->btnbuf_count = -1;
    p->btnbuf_read = -1;
    AS(s16, p->input_dirs) = 0x200;
    p->history_pos = 0;
    p->unk_508 = 0;
    p->unk_50C = 0;
    p->unk_510 = 0;
    p->unk_514 = 0;
    p->unk_518 = 0;
    AS(s16, p->buttons_new) = 0;
    AS(s16, p->unk_3EC) = 0;
    D_80243608[p->slot] = 1;
}

/* Opens the button buffer: clears its three words when its count is negative. */
void fighter_button_buffer_open(Player *p)
{
    if (p->btnbuf_count < 0) {
        p->btnbuf_count = 0;
        p->btnbuf_read = 0;
        p->btnbuf_timer = 0;
    }
}

void fighter_button_buffer_close(Player *p)
{
    if (p->btnbuf_count >= 0) {
        p->btnbuf_count = -1;
        p->btnbuf_read = -1;
        p->btnbuf_timer = -1;
    }
}

void fighter_button_buffer_next(Player *p)
{
    s32 a = p->btnbuf_count;
    s32 b = p->btnbuf_read;
    if (b < a)
        p->btnbuf_read = b + 1;
}

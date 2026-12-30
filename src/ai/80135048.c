/* AI: functions 80135048-8013E780 of the arcade program. */
#include "common.h"

/* Unknown has none as the last opponent; in 1 ON 1 nobody has. */
#ifdef PORT_PS1
#define AI_HAS_PARTNER (D_80243934->character != 0x21 && !port_one)
#else
#define AI_HAS_PARTNER (D_80243934->character != 0x21)
#endif

s32 func_80135048(void)
{
    return 0;
}

s32 func_80135050(void)
{
    return 0;
}

void ai_load_params(void)
{
    typedef struct {
        s32 w[32];
    } AiParams;
    s32 mode;
    s32 level;
    s32 stage;
    s16 v;
    s32 off;
    s32 mode_off;
    u8 *table;

    switch (D_802434DA) {
    case 0:
        mode = 0;
        break;
    case 1:
        mode = 0;
        break;
    case 2:
    default:
        mode = 1;
        break;
    }
    level = D_8024356E;
    if (D_80243572[0] < 8) {
        stage = D_802FE244[0];
    } else {
        stage = 8;
    }
    if (D_80243522[0] != 0) {
        stage = 8;
    }
    if (mode >= 2 || level >= 9 || stage >= 8) {
        mode = 0;
        level = 1;
        stage = 6;
    }
    /* table of AiParams [2 modes][9 levels][8 stages] */
    table = D_8019602C;
    off = stage * 0x80 + level * 0x400;
    mode_off = mode * 0x2400;
    *(AiParams *)((u8 *)D_80243930 + 0x33C) = *(AiParams *)(off + mode_off + table);

    v = D_80243930->unk_372;
    if (v < D_80243930->unk_376) {
        v = D_80243930->unk_376;
    }
    D_80243930->unk_25C = v;
}

Move **char_data_ptr_get(s32 n);
void ai_load_params(void);
s32 ai_char_hook_find(s32 a0, s32 a1);
s32 rand(void);

void ai_init_players_maybe(void)
{
    AiState *st;
    s32 i;
    s32 k;
    s32 c;
    u32 w;
    Move **move_tbl;
    Player *pl;
    s32 v;
    s32 v2;
    s32 n;
    Player *self;
    Player *opp;

    for (i = 0; i < 2; i++) {
        {
            AiState *cur = (u8 *)(i * 0x3DC + (u32)D_80304768);
            D_80243930 = (s32)cur;
            cur->player = i;
            cur->unk_004 = i;
        }
        self = &players[i];
        D_80243934 = (s32)self;
        D_8024392C = (s32)&players[1 - i];
        D_80243930->unk_010 = char_data_ptr_get(i);
        move_tbl = char_data_ptr_get(i);
        k = 2;
        st = D_80243930;
        pl = (u8 *)D_80243934;
        *(Move ***)((i << k) + (u32)D_80243920) = move_tbl;
        st->input_prev = 0;
        AS(u16, st->input) = 0;
        st->unk_040 = pl->life;
        st->unk_044 = -1;
        st->unk_048 = 0;
        st->unk_054 = 0;
        st->unk_070 = -1;
        st->unk_074 = 0;
        st->unk_0CC = -1;
        st->unk_06C = -1;
        st->unk_04C = -1;
        st->unk_050 = 0;
        st->unk_088 = 0;
        st->unk_108 = 0;
        st->unk_084 = -1;
        st->unk_058 = 0;
        st->unk_068 = -1;
        st->unk_064 = -1;
        st->unk_078 = -1;
        st->unk_03C = 0;
        st->unk_038 = 0;
        st->unk_060 = -1;
        st->unk_090 = 0;
        st->unk_028 = 0;
        st->unk_02C = 0;
        st->unk_0D0 = -1;
        st->unk_31C = 0;
        st->unk_318 = -1;
        st->unk_320 = 0;
        st->unk_09C = -1;
        st->unk_098 = 0;
        st->unk_0B0 = 0;
        st->unk_0AC = 0;
        st->unk_12C = 0;
        st->unk_130 = 0;
        st->unk_144 = 0;
        st->unk_150 = 0;
        st->unk_214 = 0;
        st->unk_21C = 0;
        st->unk_220 = 0;
        st->unk_224 = 0;
        st->unk_250 = 0;
        st->unk_258 = 0;
        st->unk_0FC = 0;
        st->unk_100 = 0;
        st->unk_124 = -1;
        st->unk_128 = 0;
        st->unk_260 = 0;
        st->unk_268 = 0;
        st->unk_26C = 0;
        st->unk_270 = 0;
        st->unk_274 = 0;
        st->unk_278 = 0;
        st->script = 0;
        st->unk_00A = 0;
        st->unk_0A4 = 0;
        st->unk_0A8 = 0;
        st->unk_0A0 = 0;
        st->unk_2B8 = -1;
        st->unk_2BC = 0;
        for (; k >= 0; k--) {
            ((s32 *)((u8 *)st + 0x280))[k] = 0;
        }
        for (k = 0x13; k >= 0; k--) {
            ((s32 *)((u8 *)D_80243930 + 0x2C8))[k] = 0;
        }
        {
            AiState *s2 = (u8 *)D_80243930;
            s2->unk_0E4 = 0;
            s2->unk_0E0 = 0;
            s2->unk_0EC = 0;
            s2->unk_0E8 = 0;
            s2->unk_0F0 = 0;
            s2->unk_0F4 = 0;
            s2->unk_0F8 = 0;
        }
        ai_load_params();
        D_80243930->unk_3BC = ((AiRange12 *)D_8019A82C)[port_char_idx(D_80243934->character)];
        D_80243930->unk_3C8 = ((AiRange12 *)D_8019A82C)[port_char_idx(D_8024392C->character)];
        opp = &players[1 - i];
        D_80243930->unk_0B4 = ai_char_hook_find(1, port_table_base(opp->table));
        v = ai_char_hook_find(0, port_table_base(self->table));
        {
            AiState *s3;
            s32 flag;
            s3 = (u8 *)D_80243930;
            flag = D_80243522[0];
            s3->unk_0B8 = v;
            if (flag != 0) {
                s3->unk_346 = s3->unk_346 / 2;
                s3->unk_348 = s3->unk_348 / 2;
                s3->unk_34A = s3->unk_34A / 2;
                s3->unk_34C = s3->unk_34C / 2;
                s3->unk_35C = s3->unk_35C / 4;
            }
        }
        w = (rand() + D_80243928) & 0x7FFF;
        v = D_80243930->unk_346 * (w >> 8);
        D_80243928 = D_80243928 * 5 + 3;
        D_80243930->unk_094 = v / 256 + 0x3C;
        n = 0x30;
        v2 = n * ((rand() + D_80243928) & 0x7FFF);
        D_80243928 = D_80243928 * 5 + 3;
        D_80243930->unk_05C = (v2 >> 15) + 0x32;
        for (c = 0xB3; c >= 0; c--) {
            D_80304F28[c].state = -1;
        }
    }
}

s32 rand(void);

typedef struct {
    u8 pad_000[0x58];
    s32 x58;
    u8 pad_05C[0x94 - 0x5C];
    s32 x94;
    u8 pad_098[0x280 - 0x98];
    void *a280[3];
    s32 x28C;
    s32 x290;
    u8 pad_294[0x2B0 - 0x294];
    s32 x2B0;
} AiState_80135610;

#define MIN_ST(a, b) (FIELD(D_80243930, s16, a) < FIELD(D_80243930, s16, b) ? FIELD(D_80243930, s16, a) : FIELD(D_80243930, s16, b))

void ai_timers_tick_maybe(void)
{
    s32 flags;
    s32 flag;
    s32 k;
    AiState *st;
    Player *opp;
    AiState *p;
    Move *mv;

    flags = D_80243930->unk_328;
    D_80243930->unk_054 = (flags & 0x205) == 1;
    if (((u8 *)D_80243930->unk_08C) != 0 && D_80243930->unk_06C < 0 && D_80243930->unk_08C->air_start != 0) {
        D_80243930->unk_06C = D_80243930->unk_08C->air_start;
    }
    if (D_80243930->unk_06C >= 0) {
        D_80243930->unk_06C--;
    }
    if (D_80243930->unk_04C >= 0) {
        D_80243930->unk_04C--;
    }
    if (D_80243930->unk_05C >= 0) {
        D_80243930->unk_05C--;
    }
    if (D_80243930->unk_084 >= 0) {
        D_80243930->unk_084--;
    }
    if (D_80243930->unk_068 >= 0) {
        D_80243930->unk_068--;
    }
    if (D_80243930->unk_064 >= 0) {
        D_80243930->unk_064--;
    }
    if (D_80243930->unk_060 >= 0) {
        D_80243930->unk_060--;
    }
    if (D_80243930->unk_0CC >= 0) {
        D_80243930->unk_0CC--;
    }
    if (D_80243930->unk_0D0 >= 0) {
        D_80243930->unk_0D0--;
    }
    if (D_80243930->unk_318 >= 0) {
        D_80243930->unk_318--;
    }
    opp = (u8 *)D_8024392C;
    D_80243930->unk_2B0 = D_80243930->unk_2A4;
    st = (u8 *)D_80243930;
    flag = 0;
    if (opp->table == 0xE && (opp->move_no == 0xBA2 || opp->move_no == 0x1A3)) {
        flag = 1;
    }
    st->unk_28C = flag;
    flags &= 0xFFFF;
    if (D_80243930->unk_0A4 != 0 && D_80243930->unk_0A8 != D_80243934->move) {
        D_80243930->unk_0A8 = 0;
        D_80243930->unk_0A4 = 0;
    }
    if (D_80243930->unk_058 != 0) {
        p = (u8 *)D_80243930;
        p->unk_058 = flags == 0x1052 || flags == 0x2829;
        if (D_80243930->unk_058 == 0 && D_80243930->unk_0F4 != 0) {
            D_80243930->unk_0F4 = 0;
        }
    } else {
        D_80243930->unk_058 = flags == 0x1052 || flags == 0x2829;
        D_80243930->unk_0F4 = 0;
    }
    if (D_80243934->hit_this_frame != 0) {
        D_80243930->unk_05C = 0x28;
        D_80243930->unk_050 = 0;
        D_80243930->unk_04C = 0;
        D_80243930->unk_06C = -1;
        D_80243930->unk_220 = 0;
        D_80243930->unk_12C = 0;
        D_80243930->unk_14C = 0;
        D_80243930->unk_100 = 0;
    }
    if (D_80243934->whiffed != 0 && D_80243930->unk_024 < 3) {
        D_80243930->unk_084 = 0x1E;
    }
    if (D_8024392C->whiffed != 0 && D_80243930->unk_020 < 2 && (rand() & 0xFFF) < D_80243930->unk_360) {
        D_80243930->unk_094 -= 3;
    }
    if (!((rand() & 0xFFF) < D_80243930->unk_386) && D_80243934->life < D_80243930->unk_040) {
        D_80243930->unk_094 -= 3;
        mv = ((void *)D_8024392C->move);
        k = 3;
        do {
            ((AiState_80135610 *)D_80243930)->a280[k] = ((AiState_80135610 *)D_80243930)->a280[k - 1];
        } while (--k > 0);
        ((AiState_80135610 *)D_80243930)->a280[0] = mv;
        D_80243930->unk_290 = mv == ((AiState_80135610 *)D_80243930)->a280[1] && mv == ((AiState_80135610 *)D_80243930)->a280[2];
    }
    D_80243930->unk_040 = D_80243934->life;
    if (D_80243934->hit_this_frame != 0 && D_80243522[0] == 0) {
        D_80243930->unk_094 = D_80243930->unk_094;
        D_80243930->unk_05C = 0x28;
        D_80243930->unk_06C = -1;
        D_80243930->unk_050 = 0;
        D_80243930->unk_04C = 0;
        D_80243930->unk_35C += 10;
        D_80243930->unk_360 += 10;
        D_80243930->unk_35C = MIN_ST(0x35C, 0x35E);
        D_80243930->unk_360 = MIN_ST(0x360, 0x362);
        if (D_80243930->unk_2B8 != 0) {
            if (D_80243930->unk_2B8 > 0) {
            D_80243930->unk_36A += 0x28;
            D_80243930->unk_366 += 0x14;
            D_80243930->unk_36A = MIN_ST(0x36A, 0x36C);
            D_80243930->unk_366 = MIN_ST(0x366, 0x368);
            }
        }
    }
}

#undef MIN_ST
#undef ST

s32 ai_next_command_maybe(void);
s32 ai_state_update(void);
s32 ai_continue_string_maybe(void);
s32 ai_move_attr_4c02_cancel_pick_maybe(void);
s32 ai_player_move_rec_test(void);
s32 ai_move_attr_404_choice_run_maybe(void);
s32 ai_routine_b4_run(void);
s32 ai_answer_throw_run_maybe(void);
s32 ai_routine_b8_run(void);
s32 ai_countdown_update_maybe(void);
s32 ai_buttons_1800_press_maybe(void);
s32 ai_input_hold_buttons_maybe(void);
s32 ai_candidates_update_maybe(void);
s32 ai_entries_activate_maybe(void);
s32 ai_mark_candidates_maybe(void);
s32 ai_reaction_window_run_maybe(void);
s32 ai_reaction_run_maybe(void);
s32 ai_cancel_flags_pick_maybe(void);
s32 ai_chain_choose_maybe(void);
s32 ai_cancel_list_play_maybe(void);
s32 ai_cancel_full_window_play_maybe(void);
s32 ai_cancel_pending_step(void);
s32 ai_opp_angle_input_set(void);
s32 ai_attack_commit_maybe(void);
s32 ai_action_plan_run_maybe(void);
s32 ai_input_timers_apply(void);
void ai_timers_tick_maybe(void);

s32 ai_update_maybe(void)
{
    AiState *st;
    Player *pl;
    Player *op;
    Player *self;
    s32 cur;
    s32 prev;

    st = (u8 *)D_80243930;
    self = (u8 *)D_80243934;
    st->unk_08C = 0;
    cur = self->anim_frame;
    prev = st->unk_044;
    st->unk_044 = cur;
    if (cur != prev) {
        st->unk_004 = st->unk_004 + 1;
    }
    pl = (u8 *)D_80243934;
    st = (u8 *)D_80243930;
    st->unk_324 = AS(s32, pl->move->id_flags);
    st->unk_328 = AS(s32, pl->move->attrs);
    op = (u8 *)D_8024392C;
    st->unk_32C = FIELD(pl->move, u16, 8);
    st->unk_330 = AS(s32, op->move->id_flags);
    st->unk_334 = AS(s32, op->move->attrs);
    st->unk_338 = FIELD(op->move, u16, 8);
    if (ai_next_command_maybe()) {
        D_8024318C = 0;
    } else if (ai_state_update()) {
        D_8024318C = 1;
    } else if (ai_continue_string_maybe()) {
        D_8024318C = 2;
    } else if (ai_move_attr_4c02_cancel_pick_maybe()) {
        D_8024318C = 3;
    } else if (ai_player_move_rec_test()) {
        D_8024318C = 5;
    } else if (ai_move_attr_404_choice_run_maybe()) {
        D_8024318C = 4;
    } else if (ai_routine_b4_run()) {
        D_8024318C = 6;
    } else if (ai_answer_throw_run_maybe()) {
        D_8024318C = 0x16;
    } else if (ai_routine_b8_run()) {
        D_8024318C = 7;
    } else if (ai_countdown_update_maybe()) {
        D_8024318C = 0x17;
    } else if (ai_buttons_1800_press_maybe()) {
        D_8024318C = 8;
    } else if (ai_input_hold_buttons_maybe()) {
        D_8024318C = 9;
    } else if (ai_candidates_update_maybe()) {
        D_8024318C = 0xA;
    } else if (ai_entries_activate_maybe()) {
        D_8024318C = 0x16;
    } else if (ai_mark_candidates_maybe()) {
        D_8024318C = 0xB;
    } else if (ai_reaction_window_run_maybe()) {
        D_8024318C = 0xC;
    } else if (ai_reaction_run_maybe()) {
        D_8024318C = 0xD;
    } else if (ai_cancel_flags_pick_maybe()) {
        D_8024318C = 0x14;
    } else if (ai_chain_choose_maybe()) {
        D_8024318C = 0xE;
    } else if (ai_cancel_list_play_maybe()) {
        D_8024318C = 0xF;
    } else if (ai_cancel_full_window_play_maybe()) {
        D_8024318C = 0x10;
    } else if (ai_cancel_pending_step()) {
        D_8024318C = 0x15;
    } else if (ai_opp_angle_input_set()) {
        D_8024318C = 0x11;
    } else if (ai_attack_commit_maybe()) {
        D_8024318C = 0x12;
    } else if (ai_action_plan_run_maybe()) {
        D_8024318C = 0x13;
    } else if (ai_input_timers_apply()) {
        D_8024318C = 0x63;
    }
    if (D_80243934->character == 0x21 && (AS(u16, D_80243930->input) & 0x80)) {
        AS(u16, D_80243930->input) = 0;
    }
    ai_timers_tick_maybe();
    return 0;
}

u8 *command_ptr_get(u16 a);

s32 ai_set_command(u16 id, Move *move)
{
    u8 *info;
    u16 *seq;
    u16 out;
    u16 *tab;
    u16 flags;
    u16 pad;
    s32 ret;
    u32 dir;
    u16 hi;
    u16 stick;
    u16 bits;
    s32 i;

    if (id == 0x800B) {
        D_80243934->unk_113 = 1;
        AS(u16, D_80243930->input) = 0;
        return 1;
    }
    if (id > 0x800E || id == 0x8001 || id == 0x8002) {
        info = command_ptr_get(id);
        seq = (u16 *)(info + 4);
        flags = FIELD(info, u16, 2);
        if (*seq == 0) {
            D_80243930->script = 0;
        } else {
            D_80243930->script = seq;
        }
        pad = ((flags & 0x100) != 0) << 9;
        if (flags & 0x200) {
            pad |= 0x100;
        }
        if (flags & 0x400) {
            pad |= 0x40;
        }
        ret = -1;
        if (flags & 0x800) {
            pad |= 0x20;
        }
        tab = (u16 *)D_8001F684;
        AS(u16, D_80243930->input) = pad | tab[flags & 0xF];
    } else {
        dir = (id >> 5) & 0x1FF;
        bits = 0;
        hi = (id >> 14) & 1;
        for (i = 9; i > 0; i--) {
            if (((u16 *)D_8001F6A4)[i] & dir) {
                break;
            }
        }
        stick = ((u16 *)D_8001F6B8)[i];
        for (i = 0; i < 4; i++, id >>= 1) {
            bits |= (id & 1) ? ((u16 *)D_8001F6CC)[i] : 0;
        }
        if (hi) {
            /* D_8001F6D4, entry 4 of the button table */
            bits = ((u16 *)D_8001F6CC)[4] | bits;
        }
        AS(u16, D_80243930->input) = stick | bits;
        ret = AS(u16, D_80243930->input);
    }
    D_80243930->unk_08C = move;
    return ret;
}

s32 ai_next_command_maybe(void)
{
    AiState *st;
    u16 *seq;
    u16 flags;
    u16 pad;
    u16 *tab;
    s32 ret;

    st = (u8 *)D_80243930;
    if (st->unk_00A != 0) {
        AS(u16, st->input) = st->unk_00A;
        st->unk_00A = 0;
        return 1;
    }
    seq = st->script;
    if (seq == 0) {
        return 0;
    }
    flags = seq[0];
    st->script = seq + 1;
    if (((s16 *)seq)[1] == 0) {
        st->script = 0;
    }
    pad = ((flags & 0x100) != 0) << 9;
    if (flags & 0x200) {
        pad |= 0x100;
    }
    if (flags & 0x400) {
        pad |= 0x40;
    }
    ret = 1;
    if (flags & 0x800) {
        pad |= 0x20;
    }
    tab = (u16 *)D_8001F684;
    AS(u16, D_80243930->input) = pad | tab[flags & 0xF];
    return ret;
}

s32 rand(void);
s32 cancel_cond_test(u8 *c, Player *a, Player *b);

s32 ai_cancel_pick_random_maybe(void)
{
    Cancel *buf[16];
    Cancel **out;
    Cancel *list;
    Cancel *c;
    Cancel *pick;
    s32 count;
    s32 k;
    s32 i;
    s32 n;
    s32 found;
    s32 ok;
    s32 res;
    s32 stop;
    Player *self;

    out = buf;
    n = 0;
    list = (Cancel *)D_80243934->move->cancels;
    stop = 0;
    while (list->type != 0x8000 && !stop) {
        count = 1;
        if (list->type == 0x800D) {
            count = list->count;
            c = (Cancel *)port_cancel_call(list);
        } else {
            c = list;
        }
        for (k = 0; k < count; k++, c++) {
            self = (Player *)D_80243934;
            found = 0;
            if (self->anim_frame >= c->frame_min && c->frame_max >= self->anim_frame
                && (c->key_test == 0 || (c->key_test < 0x22 && port_key_table(self->table) == c->key_test - 1)
                    || (c->key_test < 0x43 && port_key_table(self->table) == c->key_test - 0x22))) {
                ok = 1;
                switch (c->next) {
                case 0xEDC:
                    ok = 0;
                    if (D_80243522[0] == 0 || D_80243934->table != 4) {
                        ok = 1;
                    }
                    break;
                case 0x1252:
                    if (D_80243934->table == 4) {
                        ok = (rand() & 0x70) != 0;
                    }
                    break;
                case 0x1235:
                case 0x1243:
                    if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                        ok = (rand() & 0x70) == 0;
                    }
                    break;
                case 0x3B9:
                    if (D_80243934->table == 0) {
                        ok = (rand() & 0x70) == 0;
                    }
                    break;
                case 0x1236:
                case 0x1245:
                    if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                        goto zero;
                    }
                    break;
                case 0x4C7:
                zero:
                    res = 0;
                    goto test;
                }
                res = ok;
            test:
                if (res && (cancel_cond_test((u8 *)c, self, (Player *)D_8024392C)
                            || c->cond == 0x3F || c->cond == 0x3D || c->cond == 0x3E)) {
                    found = 1;
                }
            }
            if (found) {
                *out++ = c;
                n++;
            }
        }
        list++;
    }
    if (n <= 0) {
        return 0;
    }
    i = (n * ((rand() + D_80243928) & 0x7FFF)) >> 15;
    D_80243928 = D_80243928 * 5 + 3;
    pick = buf[i];
    if (pick->cond == 0x3F) {
        return 3;
    }
    if (pick->cond == 0x3D) {
        return 1;
    }
    if (pick->cond == 0x3E) {
        return 2;
    }
    return pick->type;
}

s32 rand(void);
s32 cancel_cond_test(u8 *c, Player *a, Player *b);

s32 ai_list_string_moves_maybe(u8 **list)
{
    Cancel *rec;
    Cancel *e;
    s32 n;
    s32 j;
    s32 count;
    s32 stop;
    s32 ok;
    s32 res;

    n = 0;
    rec = (Cancel *)D_80243934->move->cancels;
    stop = n;
    while (rec->type != 0x8000 && stop == 0) {
        count = 1;
        if (rec->type == 0x800D) {
            count = rec->count;
            e = (Cancel *)port_cancel_call(rec);
        } else {
            e = rec;
        }
        for (j = 0; j < count; j++, e++) {
            if (!(e->key_test == 0
                  || (e->key_test < 0x22 && port_key_table(D_80243934->table) == e->key_test - 1)
                  || (e->key_test < 0x43 && port_key_table(D_80243934->table) == e->key_test - 0x22))) {
                continue;
            }
            ok = 1;
            switch (e->next) {
            case 0xEDC:
                ok = 0;
                if (D_80243522[0] == 0 || D_80243934->table != 4) {
                    ok = 1;
                }
                break;
            case 0x1252:
                if (D_80243934->table == 4) {
                    ok = (rand() & 0x70) != 0;
                }
                break;
            case 0x1235:
            case 0x1243:
                if (D_80243934->table != 0 && D_80243934->table != 0xD) {
                    break;
                }
                goto roll;
            case 0x3B9:
                if (D_80243934->table != 0) {
                    break;
                }
            roll:
                ok = (rand() & 0x70) == 0;
                break;
            case 0x1236:
            case 0x1245:
                if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                    goto refuse;
                }
                break;
            case 0x4C7:
            refuse:
                res = 0;
                goto test;
            }
            res = ok;
        test:
            if (res && cancel_cond_test((u8 *)e, (Player *)D_80243934, (Player *)D_8024392C)) {
                *list = (u8 *)e;
                n++;
                list++;
                if (n >= 6) {
                    break;
                }
            }
        }
        rec++;
    }
    return n;
}

s32 rand(void);
s32 ai_list_string_moves_maybe(u8 **list);

void ai_pick_string_move_maybe(void)
{
    u8 *list[6];
    s32 n;
    u8 **pick;
    u8 *el;
    s32 next;
    s32 w;

    if (D_80243930->unk_0FC >= 0 && D_80243930->unk_0FC < D_80243930->unk_34E - 1
        && (rand() & 0xFFF) < 0xB33) {
        n = ai_list_string_moves_maybe(list);
        if (n > 0) {
            D_80243930->unk_108 = (s32)D_80243934->move;
            D_80243930->unk_0FC = D_80243930->unk_0FC + 1;
            w = (rand() + D_80243928) & 0x7FFF;
            next = D_80243928 * 5;
            pick = &list[(n * w) >> 15];
            el = *pick;
            D_80243928 = next + 3;
            D_80243930->unk_124 = FIELD(el, u8, 0xB) + 1;
            D_80243930->unk_128 = *pick;
        } else {
            D_80243930->unk_0FC = -1;
            D_80243930->unk_124 = -1;
            D_80243930->unk_128 = 0;
        }
    }
}

void ai_pick_string_move_maybe(void);
s32 ai_set_command(u16 id, Move *move);
s32 rand(void);
s32 ai_cancel_pick_random_maybe(void);

s32 ai_continue_string_maybe(void)
{
    Cancel *pick;
    s32 cur;
    s32 same;
    s32 id;

    if (D_80243934->held == 0) {
        D_80243930->unk_108 = 0;
        D_80243930->unk_0FC = 0;
        D_80243930->unk_124 = -1;
        D_80243930->unk_128 = 0;
        return 0;
    }
    D_80243930->unk_05C = 0x28;
    D_80243930->unk_050 = 0;
    D_80243930->unk_04C = 0;
    D_80243930->unk_06C = -1;
    cur = (s32)D_80243934->move;
    same = cur == D_80243930->unk_108;
    if (D_80243934->held > 0) {
        if (!same) {
            ai_pick_string_move_maybe();
        }
        if (D_80243934->anim_frame == D_80243930->unk_124) {
            pick = D_80243930->unk_128;
#ifdef PORT_PS1
            ai_set_command(pick->type, moves_ps1_get(D_80243934->slot, pick->next));
#else
            ai_set_command(pick->type,
                          *(u8 **)(pick->next * 4
                                   + *(u32 *)(D_80243934->slot * 4 + (u32)D_80243920)));
#endif
            return 1;
        }
        D_80243930->input = 0;
    } else if (same) {
        D_80243930->input = 0;
    } else {
        D_80243930->unk_108 = cur;
        D_80243930->unk_0FC = D_80243930->unk_0FC - 1;
        if ((rand() & 0xFFF) < D_80243930->unk_352) {
            id = ai_cancel_pick_random_maybe();
            if (id != 0) {
                ai_set_command(id, 0);
                return 1;
            }
            D_80243930->input = 0;
        }
    }
    return 1;
}

s32 rand(void);
s32 ai_opp_move_history_count_maybe(void);
extern AiState *ai_state_80136958 ALIAS("D_80243930");

s32 ai_state_update(void)
{
    typedef struct {
        u8 pad[0x20];
        s32 cur[2];
        s32 other[2];
        s32 hp[2][2];
        u8 pad40[0x10];
        s32 hpmax[2][2];
    } Team_80136958;
    typedef struct {
        u8 pad[0x2C8];
        u8 *hist[21];
    } AiHist_80136958;
    s32 t;
    s32 i;
    Move *mv;
    s32 hp;
    s32 hpmax;
    s32 ohp;
    s32 ohpmax;

    {
        AiState *ai = (u8 *)D_80243930;
        Player *self = D_80243934;

        ai->unk_0BC = 0;
        if (!(AS(s32, self->move->flags) & 0x20)) {
            ai->unk_144 = 0;
        }
    }
    {
        AiState *ai = (u8 *)D_80243930;
        Player *op = D_8024392C;
        s32 e0 = ai->unk_0E0;
        s32 e8 = ai->unk_0E8;
        s32 low;

        ai->unk_0E0 = 0;
        ai->unk_0E8 = 0;
        ai->unk_0E4 = e0;
        ai->unk_0EC = e8;
        low = op->unk_3D4 / 10 >= op->life;
        if (low) {
            ai->unk_358 = 0;
            ai->unk_35A = 0;
            ai->unk_360 = 0;
            ai->unk_362 = 0;
        }
    }
    if ((rand() & 0xFFF) >= D_80243930->unk_386 && D_80243934->opp_angle_diff >= 0x2000
        && D_8024392C->opp_angle_diff < 0x6001 && D_80243930->unk_024 < 3) {
        D_80243930->unk_0E4 = 1;
    }
    {
        Player *self = D_80243934;
        AiState *ai = D_80243930;
        Player *op;
        s32 f = 0;
        s32 g;

        if (((u8 *)self->move) != ((u8 *)ai->unk_088) || self->anim_frame < ai->unk_078) {
            f = 1;
        }
        op = (u8 *)D_8024392C;
        ai->unk_01C = f;
        ai = (u8 *)D_80243930;
        g = 0;
        if (((u8 *)op->move) != ((u8 *)ai->unk_27C) || op->anim_frame < ai->unk_298) {
            g = 1;
        }
        ai->unk_294 = g;
    }
    if (D_80243930->unk_088 == ((u8 *)D_80243934->move)) {
        D_80243930->unk_03C++;
    } else {
        D_80243930->unk_03C = 0;
    }
    {
        Player *self = D_80243934;
        AiState *ai = D_80243930;

        ai->unk_088 = self->move;
        ai->unk_078 = self->anim_frame;
        if (ai->unk_328 & 0x400000) {
            ai->unk_05C = 0x28;
            ai->unk_050 = 0;
            ai->unk_04C = 0;
            ai->unk_06C = -1;
        }
    }
    {
        Player *pl = D_80243934;
        Move *mv = pl->move;

        if (mv->active_start != 0 && mv->active_start == pl->anim_frame) {
            D_80243930->unk_258++;
        } else if (mv->active_start == 0 && !(D_80243930->unk_324 & 0x80000) && D_8024392C->hit_this_move == 0) {
            D_80243930->unk_258 = 0;
        }
    }
    {
        Player *pl = D_8024392C;
        Move *mv = pl->move;

        if (mv->active_start != 0 && mv->active_start == pl->anim_frame) {
            D_80243930->unk_2B8++;
        } else if (mv->active_start == 0 && !(D_80243930->unk_330 & 0x80000) && D_80243934->hit_this_move == 0) {
            D_80243930->unk_2B8 = -1;
        }
    }
    {
        AiState *ai;
        s32 phase;
        s32 s;
        s32 now;
        s32 prev;
        s32 rr = rand() & 0x3F;

        ai = (u8 *)D_80243930;
        phase = ai->unk_02C + rr;
        s = sin_table[phase & 0xFFF] * 0xC0;
        ai->unk_02C = phase;
        ai->unk_028 = s / 4096;
        now = fighters_distance;
        ai->unk_034 = now - ai->unk_030;
        ai->unk_030 = now;
        t = now - ai->unk_3C8.v[5] + ai->unk_028 - 0x80;
        if (t < ai->unk_3BC.v[0]) {
            if (D_80243934->push.x != 0 || D_80243934->push.y != 0
                || D_80243934->push.z != 0 || D_8024392C->push.x != 0
                || D_8024392C->push.y != 0 || D_8024392C->push.z != 0) {
                D_80243930->unk_020 = 0;
                if (D_80243930->unk_07C == 0) {
                    D_80243930->unk_094--;
                }
            } else {
                D_80243930->unk_020 = 1;
            }
            if (D_80243930->unk_07C == 0) {
                D_80243930->unk_094--;
            }
            D_80243930->unk_038 = 0;
        } else if (t < ai->unk_3BC.v[1]) {
            ai->unk_020 = 2;
            ai->unk_038 = 0;
        } else if (t < ai->unk_3BC.v[2]) {
            ai->unk_020 = 3;
            ai->unk_038 = 0;
        } else if (t < ai->unk_3BC.v[3]) {
            ai->unk_020 = 4;
            {
                s32 r = (u32)((rand() + D_80243928) & 0x7FFF) >> 14;

                D_80243928 = D_80243928 * 5 + 3;
                D_80243930->unk_038 += 4 + r;
            }
        } else {
            ai->unk_020 = 5;
            {
                s32 k = 3;
                s32 r = (k * ((rand() + D_80243928) & 0x7FFF)) >> 15;

                D_80243928 = D_80243928 * 5 + 3;
                D_80243930->unk_038 += 5 + r;
            }
        }
    }
    if (D_80243930->unk_07C == 0 || D_8024392C->in_air != 0) {
        D_80243930->unk_094--;
    }
    {
        AiState *ai = D_80243930;

        t = fighters_distance - ai->unk_3BC.v[5] + ai->unk_028;
        if (ai->unk_034 < 0) {
            t += ai->unk_034;
        }
        if (t < ai->unk_3C8.v[0] + 0x80) {
            ai->unk_024 = 1;
        } else if (t < ai->unk_3C8.v[1] + 0x100) {
            ai->unk_024 = 2;
        } else if (t < ai->unk_3C8.v[2] + 0x200) {
            ai->unk_024 = 3;
        } else if (t < ai->unk_3C8.v[3] + 0x280) {
            ai->unk_024 = 4;
        } else {
            ai->unk_024 = 5;
        }
    }
    if (D_8024392C->move->active_start == 0 && (D_80243930->unk_334 & 0x80000)) {
        D_80243930->unk_2A8++;
    } else {
        D_80243930->unk_2A8 = 0;
    }
    {
        AiState *ai = D_80243930;
        s32 f = 0;

        if (ai->unk_2A8 > 0
            || (D_8024392C->move->active_start != 0
                && D_8024392C->move->active_end + 1 >= D_8024392C->anim_frame)) {
            f = 1;
        }
        ai->unk_2A4 = f;
    }
    if (D_80243930->unk_2A4 != 0
        && D_8024392C->anim_frame < D_8024392C->move->active_start - 3) {
        D_80243930->unk_0C0++;
    } else {
        D_80243930->unk_0C0 = 0;
    }
    if (D_80243934->move->active_start != 0
        && D_8024392C->move->active_end + 1 < D_8024392C->anim_frame) {
        D_80243930->unk_0C4++;
    } else {
        D_80243930->unk_0C4 = 0;
    }
    if (D_80243930->unk_2A4 == 0) {
        D_80243930->unk_09C = -1;
    } else if (D_80243930->unk_09C > 0) {
        D_80243930->unk_09C--;
    }
    if (D_80243930->unk_2A4 == 0 && (D_80243930->unk_334 & 0x200000)) {
        D_80243930->unk_2A4 = 1;
    }
    if (D_80243930->unk_334 & 0x80000) {
        D_80243930->unk_2AC++;
    } else {
        D_80243930->unk_2AC = 0;
    }
    {
        AiState *ai = D_80243930;
        s32 f = 0;

        if ((ai->unk_330 & 0x400000)
            && (D_8024392C->move->active_start == 0
                || D_8024392C->move->active_end >= D_8024392C->anim_frame)) {
            f = 1;
        }
        ai->unk_2B4 = f;
    }
    {
        AiState *ai = D_80243930;

        if (ai->unk_2A4 != 0 || ai->unk_2B4 != 0) {
            Player *op = D_8024392C;
            Move *mv = op->move;

            if (mv->active_start != 0) {
                if (mv->active_end < op->anim_frame) {
                    ai->unk_2B4 = 0;
                    ai->unk_2A4 = 0;
                    ai->unk_2A0 = 0x3E5;
                } else {
                    ai->unk_2A0 = mv->active_start - op->anim_frame;
                    if (ai->unk_2A0 >= 0x65) {
                        ai->unk_2B4 = 0;
                        ai->unk_2A4 = 0;
                        ai->unk_2A0 = 0x3E6;
                    }
                }
            } else {
                ai->unk_2A0 = 0xA;
                ai->unk_2A0 = ((Cancel *)op->move->cancels)->frame_max
                                                     - op->anim_frame + 1;
            }
        } else {
            ai->unk_2A0 = 0x3E7;
            ai->unk_0F0 = 0;
        }
    }
    D_80243930->unk_2C4 = D_8024392C->bones[2].world.t[1] < -0xC1B;
    D_80243930->unk_2BC = D_8024392C->bones[2].world.t[1];
    if (D_8024392C->opp_angle_diff >= 0x3001
        || (!(D_80243930->unk_334 & 0x200000) && D_80243930->unk_338 != 0x607
            && D_80243930->unk_338 != 0x706)) {
        D_80243930->unk_0F8 = 0;
    }
    if (D_80243930->unk_084 >= 0 && D_80243930->unk_024 < 2
        && (rand() & 0xFFF) >= D_80243930->unk_386) {
        D_80243930->unk_0F0 = 1;
    }
    {
        AiState *ai = D_80243930;
        s32 m = ai->unk_334;
        s32 f = 0;

        if ((m & 0x204) && (m & 0xFFFF) != 0x4C02) {
            f = D_8024392C->in_air == 0;
        }
        ai->unk_29C = f;
    }
    {
        Player *op = D_8024392C;
        AiState *ai = D_80243930;
        s32 f = 0;

        if (op->table == 4) {
            f = op->move_no == 0x5C4;
        }
        ai->unk_0C8 = f;
        if (f) {
            ai->unk_2B8 = -1;
        }
    }
    {
        AiState *ai = D_80243930;
        s32 cmd = FIELD(ai, u16, 0x328);
        s32 f;

        if ((u32)fighters_distance < 0xB87 && ai->unk_0C8 == 0) {
            if (ai->unk_2B4 != 0) {
                if (ai->unk_338 == 0x217) {
                    goto none;
                }
                f = 0;
                if (cmd == 0x2021 || cmd == 0x2829) {
                    f = 1;
                }
                ai->unk_098 = f;
            } else {
                if (ai->unk_2A4 == 0 || D_80243934->opp_angle_diff >= 0x3001) {
                    goto none;
                }
                switch ((u32)ai->unk_338) {
                case 0x412:
                    f = 0;
                    if (cmd == 0x2021 || cmd == 0x2829 || cmd == 0x1052) {
                        f = 1;
                    }
                    ai->unk_098 = f;
                    break;
                case 0x217:
                    ai->unk_098 = cmd == 0x1052;
                    break;
                case 0x31F:
                    ai = ai_state_80136958;
                    f = 0;
                    if (cmd == 0x2829 || cmd == 0x1052) {
                        f = 1;
                    }
                    ai->unk_098 = f;
                    break;
                case 0x10F:
                    ai_state_80136958->unk_098 = cmd == 0x2829;
                    break;
                case 0x706:
                    f = 0;
                    if (cmd == 0x2829 || cmd == 0x2021) {
                        f = 1;
                    }
                    ai->unk_098 = f;
                    break;
                /* 0x50F is a guess: one more value was listed here, with the same result as the default */
                case 0x50F:
                case 0x607:
                default:
                    D_80243930->unk_098 = 0;
                    break;
                }
            }
        } else {
        none:
            ai->unk_098 = 0;
        }
    }
    if (D_80243930->unk_328 & 1) {
        if (D_80243930->unk_054 > 0) {
            D_80243930->unk_070 = D_80243930->unk_070 - 1;
        } else if (!(AS(s32, D_80243934->move->flags) & 0x10)) {
            D_80243930->unk_070 = (rand() & 7) + 0x14 + (rand() & 0xF) + (rand() & 7);
        }
    } else {
        D_80243930->unk_070 = -1;
    }
    if (D_80243934->move->active_start != 0) {
        D_80243930->unk_07C = 1;
    } else {
        D_80243930->unk_07C = 0;
    }
    {
        Player *self = D_80243934;
        AiState *ai = D_80243930;
        s32 f = 0;

        if ((AS(s32, self->move->attrs) & 0x200000) && (AS(s32, self->move->id_flags) & 0x200000)) {
            f = self->anim_frame <= self->move->active_end;
        }
        ai->unk_080 = f;
    }
    {
        s32 side = D_80243934->slot;

        hp = ((Team_80136958 *)char_select)->hp[side][((Team_80136958 *)char_select)->cur[side]];
        hpmax = ((Team_80136958 *)char_select)->hpmax[side][((Team_80136958 *)char_select)->cur[side]];
        ohp = ((Team_80136958 *)char_select)->hp[side][((Team_80136958 *)char_select)->other[side]];
        ohpmax = ((Team_80136958 *)char_select)->hpmax[side][((Team_80136958 *)char_select)->other[side]];
    }
    {
        AiState *ai = D_80243930;
        s32 f = 0;

        if (AI_HAS_PARTNER) {
            if ((hp < hpmax >> 1 && hp < ohp && ohp >= (ohpmax * 11) >> 4)
                || (hp < hpmax / 3 && ohp >= ohpmax >> 1 && hp < ohp)
                || (hp < hpmax >> 3 && ohpmax / 6 < ohp)) {
                f = 1;
            }
        }
        ai->unk_3D4 = f;
    }
    {
        AiState *ai = D_80243930;
        s32 f = 0;

        if (AI_HAS_PARTNER) {
            f = hp < ohp;
        }
        ai->unk_3D8 = f;
        if (ai->unk_294 != 0) {
            mv = D_8024392C->move;
            if (mv->active_start != 0 && !(AS(s32, mv->id_flags) & 0x400000)) {
                for (i = 0x14; i > 0; i--) {
                    ((AiHist_80136958 *)ai)->hist[i] = ((AiHist_80136958 *)ai)->hist[i - 1];
                }
                D_80243930->unk_2C8 = ((u8 *)D_8024392C->move);
            }
        }
    }
    ai_opp_move_history_count_maybe();
    {
        AiState *ai = D_80243930;
        Player *self = D_80243934;

        ai->unk_27C = D_8024392C->move;
        if (self->hit_this_move != 0) {
            ai->unk_26C = 0;
        }
    }
    D_80243930->unk_274--;
    return 0;
}

s32 rand(void);
s32 hit_cond_test(Player *a, s32 arg1, s32 arg2);
s32 cancel_cond_test(u8 *c, Player *a, Player *b);
s32 ai_entries_clear_if_maybe(s32 (*test)(AiCandidate *));

#ifdef PORT_PS1
/* The candidates of the arcade function below, in the same order and with the same draws, from one loop instead of the
 * four of its lists: hundreds of cancels in some frames. */
struct ai_collect {
    AiCandidate *cand;
    s32 n, avoid;
    s32 key, key_ok;                    /* last key_test and its answer: hit_cond_test() depends on nothing else here */
};

static s32 ai_next_allowed(s32 next)
{
    s32 table = D_80243934->table;

    switch (next) {
    case 0xEDC:
        return D_80243522[0] == 0 || table != 4;
    case 0x1252:
        return table != 4 || (rand() & 0x70) != 0;
    case 0x1235:
    case 0x1243:
        return (table != 0 && table != 0xD) || (rand() & 0x70) == 0;
    case 0x3B9:
        return table != 0 || (rand() & 0x70) == 0;
    case 0x1236:
    case 0x1245:
        return table != 0 && table != 0xD;
    case 0x4C7:
        return 0;
    }
    return 1;
}

/* Cancels c and next ones: `count` of them, or for count < 0 all those before a call or the end. young: only those
 * whose window starts before the frame 2. Returns the first cancel left, 0 when the table is full. */
__attribute__((optimize("O2"), noinline)) static Cancel *ai_collect_list(struct ai_collect *w, Cancel *c, s32 count, s32 young)
{
    Player *self = D_80243934;
    s32 frame = self->anim_frame;

    for (;; c++) {
        s32 next;
        Move *m;

        if (count < 0) {
            if (c->type == 0x8000 || c->type == 0x800D)
                return c;
        } else if (count-- == 0)
            return c;
        if (frame < c->frame_min || frame > c->frame_max || (young && c->frame_min >= 2))
            continue;
        if (c->key_test != 0) {
            if (c->key_test != w->key) {
                w->key = c->key_test;
                w->key_ok = hit_cond_test(self, D_8024392C, c->key_test);
            }
            if (w->key_ok == 0)
                continue;
        }
        next = c->next;
        if (((u32)(next - 0x1235) <= 0x1252 - 0x1235 || next == 0xEDC || next == 0x3B9 || next == 0x4C7)
            && !ai_next_allowed(next))
            continue;
        if (c->cond != 0 && !cancel_cond_test((u8 *)c, self, (Player *)D_8024392C))
            continue;
        if (w->n >= 0xB4)
            return 0;
        m = (Move *)moves_ps1_dir_get(D_80243930->unk_010, next);
        w->cand->move = (u8 *)m;
        if (AS(s32, m->attrs) & 0x800000)
            continue;
        if (w->avoid && (u8 *)m == (u8 *)D_80243930->unk_090) {
            w->avoid = 0;
            continue;
        }
        w->cand->state = 0;
        w->cand->cancel = c;
        w->cand++;
        w->n++;
    }
}

/* All the lists of a move. Returns the last cancel seen, a call or the end apart; 0 when the table is full. */
static Cancel *ai_collect_move(struct ai_collect *w, Cancel *rec, s32 young)
{
    Cancel *c = rec, *end;

    while (rec->type != 0x8000) {
        if (rec->type == 0x800D) {
            c = ai_collect_list(w, (Cancel *)port_cancel_call(rec), rec->count, young);
            if (!c)
                return 0;
            rec++;
        } else {
            end = ai_collect_list(w, rec, -1, young);
            if (!end)
                return 0;
            rec = end;
            c = end - 1;
        }
    }
    return c;
}

s32 ai_collect_candidates_maybe(void)
{
    Player *self = (Player *)D_80243934;
    struct ai_collect w;
    Cancel *c;
    Move *cur;

    w.cand = D_80304F28;
    w.n = 0;
    w.key = 0;
    w.avoid = (rand() & 7) != 0 || D_80243522[0] != 0;
    c = ai_collect_move(&w, (Cancel *)D_80243930->unk_088->cancels, 0);
    if (c && c->frame_min <= self->anim_frame && c->frame_max >= self->anim_frame) {
        cur = (Move *)moves_ps1_get(self->slot, c->next);
        if ((u8 *)cur != (u8 *)self->move)
            ai_collect_move(&w, (Cancel *)cur->cancels, 1);
    }
    if (D_80243930->unk_0BC != 0) {
        D_80243930->unk_0AC = w.n;
        w.n -= ai_entries_clear_if_maybe(D_80243930->unk_0BC);
    }
    return w.n;
}
#else
s32 ai_collect_candidates_maybe(void)
{
    s32 avoid;
    u8 **move_tbl;
    Cancel *rec;
    s32 count;
    s32 full;
    Player *self;
    AiCandidate *cand;
    Cancel *c;
    Move *m;
    Move *cur;
    s32 n;
    s32 j;
    s32 hit;
    s32 hit2;
    s32 hit3;
    s32 ok;
    s32 res;

    self = (Player *)D_80243934;
    cand = D_80304F28;
    n = 0;
    avoid = 0;
    if ((rand() & 7) != 0 || D_80243522[0] != 0) {
        avoid = 1;
    }
    rec = (Cancel *)D_80243930->unk_088->cancels;
    full = 0;
    c = rec;
    move_tbl = D_80243930->unk_010;
    for (; rec->type != 0x8000; rec++) {
        if (rec->type == 0x800D) {
            count = rec->count;
            c = (Cancel *)port_cancel_call(rec);
            for (j = 0; j < count; j++, c++) {
                hit = 0;
                if (self->anim_frame >= c->frame_min && c->frame_max >= self->anim_frame
                    && hit_cond_test(self, D_8024392C, c->key_test)) {
                    ok = 1;
                    switch (c->next) {
                    case 0xEDC:
                        ok = 0;
                        if (D_80243522[0] == 0 || D_80243934->table != 4) {
                            ok = 1;
                        }
                        break;
                    case 0x1252:
                        if (D_80243934->table == 4) {
                            ok = (rand() & 0x70) != 0;
                        }
                        break;
                    case 0x1235:
                    case 0x1243:
                        if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                            ok = (rand() & 0x70) == 0;
                        }
                        break;
                    case 0x3B9:
                        if (D_80243934->table == 0) {
                            ok = (rand() & 0x70) == 0;
                        }
                        break;
                    case 0x1236:
                    case 0x1245:
                        if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                            goto zero1;
                        }
                        break;
                    case 0x4C7:
                    zero1:
                        res = 0;
                        goto test1;
                    }
                    res = ok;
                test1:
                    if (res && cancel_cond_test((u8 *)c, self, (Player *)D_8024392C)) {
                        hit = 1;
                    }
                }
                if (hit) {
                    if (n >= 0xB4) {
                        full = 1;
                        break;
                    }
#ifdef PORT_PS1
                    m = (u8 *)moves_ps1_dir_get(move_tbl, c->next);
#else
                    m = move_tbl[c->next];
#endif
                    cand->move = m;
                    if (!(AS(s32, m->attrs) & 0x800000)) {
                        if (avoid && m == D_80243930->unk_090) {
                            avoid = 0;
                        } else {
                            cand->state = 0;
                            cand->cancel = c;
                            cand++;
                            n++;
                        }
                    }
                }
            }
            if (full) {
                break;
            }
        } else {
            c = rec;
            hit2 = 0;
            if (self->anim_frame >= rec->frame_min && rec->frame_max >= self->anim_frame
                && hit_cond_test(self, D_8024392C, rec->key_test)) {
                ok = 1;
                switch (rec->next) {
                case 0xEDC:
                    ok = 0;
                    if (D_80243522[0] == 0 || D_80243934->table != 4) {
                        ok = 1;
                    }
                    break;
                case 0x1252:
                    if (D_80243934->table == 4) {
                        ok = (rand() & 0x70) != 0;
                    }
                    break;
                case 0x1235:
                case 0x1243:
                    if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                        ok = (rand() & 0x70) == 0;
                    }
                    break;
                case 0x3B9:
                    if (D_80243934->table == 0) {
                        ok = (rand() & 0x70) == 0;
                    }
                    break;
                case 0x1236:
                case 0x1245:
                    if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                        goto zero2;
                    }
                    break;
                case 0x4C7:
                zero2:
                    res = 0;
                    goto test2;
                }
                res = ok;
            test2:
                if (res && cancel_cond_test((u8 *)c, self, (Player *)D_8024392C)) {
                    hit2 = 1;
                }
            }
            if (hit2) {
                if (n >= 0xB4) {
                    full = 1;
                    break;
                }
#ifdef PORT_PS1
                m = (u8 *)moves_ps1_dir_get(move_tbl, c->next);
#else
                m = move_tbl[c->next];
#endif
                cand->move = m;
                if (!(AS(s32, m->attrs) & 0x800000)) {
                    if (avoid && m == D_80243930->unk_090) {
                        avoid = 0;
                    } else {
                        cand->state = 0;
                        cand->cancel = c;
                        cand++;
                        n++;
                    }
                }
            }
        }
    }
    if (full) {
        goto end;
    }
    if (c->frame_min > self->anim_frame || c->frame_max < self->anim_frame) {
        goto end;
    }
#ifdef PORT_PS1
    cur = (u8 *)moves_ps1_get(self->slot, c->next);
#else
    cur = *(u8 **)(c->next * 4 + *(u32 *)(self->slot * 4 + (u32)D_80243920));
#endif
    if (cur == ((u8 *)self->move)) {
        goto end;
    }
    for (rec = (Cancel *)cur->cancels; rec->type != 0x8000; rec++) {
        if (rec->type == 0x800D) {
            count = rec->count;
            c = (Cancel *)port_cancel_call(rec);
            for (j = 0; j < count; j++, c++) {
                if (c->frame_min >= 2) {
                    continue;
                }
                hit3 = 0;
                if (self->anim_frame >= c->frame_min && c->frame_max >= self->anim_frame
                    && hit_cond_test(self, D_8024392C, c->key_test)) {
                    ok = 1;
                    switch (c->next) {
                    case 0xEDC:
                        ok = 0;
                        if (D_80243522[0] == 0 || D_80243934->table != 4) {
                            ok = 1;
                        }
                        break;
                    case 0x1252:
                        if (D_80243934->table == 4) {
                            ok = (rand() & 0x70) != 0;
                        }
                        break;
                    case 0x1235:
                    case 0x1243:
                        if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                            ok = (rand() & 0x70) == 0;
                        }
                        break;
                    case 0x3B9:
                        if (D_80243934->table == 0) {
                            ok = (rand() & 0x70) == 0;
                        }
                        break;
                    case 0x1236:
                    case 0x1245:
                        if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                            goto zero3;
                        }
                        break;
                    case 0x4C7:
                    zero3:
                        res = 0;
                        goto test3;
                    }
                    res = ok;
                test3:
                    if (res && cancel_cond_test((u8 *)c, self, (Player *)D_8024392C)) {
                        hit3 = 1;
                    }
                }
                if (hit3) {
                    if (n >= 0xB4) {
                        full = 1;
                        break;
                    }
#ifdef PORT_PS1
                    m = (u8 *)moves_ps1_dir_get(move_tbl, c->next);
#else
                    m = move_tbl[c->next];
#endif
                    cand->move = m;
                    if (!(AS(s32, m->attrs) & 0x800000)) {
                        if (avoid && m == D_80243930->unk_090) {
                            avoid = 0;
                        } else {
                            cand->state = 0;
                            cand->cancel = c;
                            cand++;
                            n++;
                        }
                    }
                }
            }
            if (full) {
                break;
            }
        } else {
            c = rec;
            if (rec->frame_min >= 2) {
                continue;
            }
            hit2 = 0;
            if (self->anim_frame >= rec->frame_min && rec->frame_max >= self->anim_frame
                && hit_cond_test(self, D_8024392C, rec->key_test)) {
                ok = 1;
                switch (rec->next) {
                case 0xEDC:
                    ok = 0;
                    if (D_80243522[0] == 0 || D_80243934->table != 4) {
                        ok = 1;
                    }
                    break;
                case 0x1252:
                    if (D_80243934->table == 4) {
                        ok = (rand() & 0x70) != 0;
                    }
                    break;
                case 0x1235:
                case 0x1243:
                    if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                        ok = (rand() & 0x70) == 0;
                    }
                    break;
                case 0x3B9:
                    if (D_80243934->table == 0) {
                        ok = (rand() & 0x70) == 0;
                    }
                    break;
                case 0x1236:
                case 0x1245:
                    if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                        goto zero4;
                    }
                    break;
                case 0x4C7:
                zero4:
                    res = 0;
                    goto test4;
                }
                res = ok;
            test4:
                if (res && cancel_cond_test((u8 *)c, self, (Player *)D_8024392C)) {
                    hit2 = 1;
                }
            }
            if (hit2) {
                if (n >= 0xB4) {
                    full = 1;
                    break;
                }
#ifdef PORT_PS1
                m = (u8 *)moves_ps1_dir_get(move_tbl, c->next);
#else
                m = move_tbl[c->next];
#endif
                cand->move = m;
                if (!(AS(s32, m->attrs) & 0x800000)) {
                    if (avoid && m == D_80243930->unk_090) {
                        avoid = 0;
                    } else {
                        cand->state = 0;
                        cand->cancel = c;
                        cand++;
                        n++;
                    }
                }
            }
        }
    }
end:
    if (D_80243930->unk_0BC != 0) {
        D_80243930->unk_0AC = n;
        n -= ai_entries_clear_if_maybe(D_80243930->unk_0BC);
    }
    return n;
}
#endif

s32 hit_cond_test(Player *a, s32 arg1, s32 arg2);
s32 rand(void);
s32 cancel_cond_test(u8 *c, Player *a, Player *b);

s32 ai_cancel_candidates_collect_maybe(void)
{
    Cancel *list;
    Cancel *c;
    s32 count;
    s32 k;
    s32 n;
    s32 found;
    s32 ok;
    s32 res;
    s32 stop;
    Player *self;
    Move **move_tbl;
    AiCandidate *out;
    Move *m;

    out = D_80304F28;
    n = 0;
    self = (Player *)D_80243934;
    list = (Cancel *)D_80243930->unk_088->cancels;
    move_tbl = D_80243930->unk_010;
    stop = 0;
    while (list->type != 0x8000 && !stop) {
        count = 1;
        if (list->type == 0x800D) {
            count = list->count;
            c = (Cancel *)port_cancel_call(list);
        } else {
            c = list;
        }
        for (k = 0; k < count; k++, c++) {
            found = 0;
            if (self->anim_frame >= c->frame_min && c->frame_max >= self->anim_frame
                && hit_cond_test(self, D_8024392C, c->key_test)) {
                ok = 1;
                switch (c->next) {
                case 0xEDC:
                    ok = 0;
                    if (D_80243522[0] == 0 || D_80243934->table != 4) {
                        ok = 1;
                    }
                    break;
                case 0x1252:
                    if (D_80243934->table == 4) {
                        ok = (rand() & 0x70) != 0;
                    }
                    break;
                case 0x1235:
                case 0x1243:
                    if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                        ok = (rand() & 0x70) == 0;
                    }
                    break;
                case 0x3B9:
                    if (D_80243934->table == 0) {
                        ok = (rand() & 0x70) == 0;
                    }
                    break;
                case 0x1236:
                case 0x1245:
                    if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                        goto zero;
                    }
                    break;
                case 0x4C7:
                zero:
                    res = 0;
                    goto test;
                }
                res = ok;
            test:
                if (res && cancel_cond_test((u8 *)c, self, (Player *)D_8024392C)) {
                    found = 1;
                }
            }
            if (found) {
                if (n >= 0xB4) {
                    break;
                }
#ifdef PORT_PS1
                m = (Move *)moves_ps1_dir_get(move_tbl, c->next);
#else
                m = move_tbl[c->next];
#endif
                out->move = m;
                if (!(AS(s32, m->attrs) & 0x800000)
                    && (!(c->type & 0x4000) || D_80243930->unk_3D4 != 0)) {
                    out->state = 0;
                    out->cancel = c;
                    out++;
                    n++;
                }
            }
        }
        list++;
    }
    return n;
}

s32 rand(void);
s32 cancel_cond_test(u8 *c, Player *a, Player *b);
s32 hit_cond_test(Player *a, s32 arg1, s32 arg2);

s32 ai_cancel_to_400000_exists_maybe(void)
{
    Cancel *rec;
    Cancel *e;
    Player *self;
    u8 **move_tbl;
    s32 found;
    s32 j;
    s32 count;
    s32 stop;
    s32 hit;
    s32 ok;
    s32 res;

    self = (u8 *)D_80243934;
    rec = (Cancel *)self->move->cancels;
    move_tbl = D_80243930->unk_010;
    found = 0;
    stop = 0;
    while (rec->type != 0x8000 && stop == 0) {
        count = 1;
        if (rec->type == 0x800D) {
            count = rec->count;
            e = (Cancel *)port_cancel_call(rec);
        } else {
            e = rec;
        }
        for (j = 0; j < count; j++, e++) {
            hit = 0;
            if (self->anim_frame < e->frame_min || e->frame_max < self->anim_frame) {
                goto check;
            }
            if (!hit_cond_test((Player *)self, D_8024392C, e->key_test)) {
                goto check;
            }
            ok = 1;
            switch (e->next) {
            case 0xEDC:
                ok = 0;
                if (D_80243522[0] == 0 || D_80243934->table != 4) {
                    ok = 1;
                }
                break;
            case 0x1252:
                if (D_80243934->table == 4) {
                    ok = (rand() & 0x70) != 0;
                }
                break;
            case 0x1235:
            case 0x1243:
                if (D_80243934->table != 0 && D_80243934->table != 0xD) {
                    break;
                }
                goto roll;
            case 0x3B9:
                if (D_80243934->table != 0) {
                    break;
                }
            roll:
                ok = (rand() & 0x70) == 0;
                break;
            case 0x1236:
            case 0x1245:
                if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                    goto refuse;
                }
                break;
            case 0x4C7:
            refuse:
                res = 0;
                goto test;
            }
            res = ok;
        test:
            if (res && cancel_cond_test((u8 *)e, (Player *)self, (Player *)D_8024392C)) {
                hit = 1;
            }
        check:
#ifdef PORT_PS1
            if (hit && (FIELD((u8 *)moves_ps1_dir_get(move_tbl, e->next), u32, 8) & 0x400000))
#else
            if (hit && (FIELD(move_tbl[e->next], u32, 8) & 0x400000))
#endif
            {
                found = 1;
                break;
            }
        }
        rec++;
    }
    return found;
}

s32 ai_move_id_vs_opp_attrs_test_maybe(Move *arg0, s32 arg1)
{
    u32 flags;
    u32 id;
    u32 low;

    flags = AS(u32, D_80243930->unk_334);
    id = FIELD(arg0, u16, 8);
    low = flags & 0xFFFF;
    switch (arg1) {
    case 0:
        if (low == 0x4C02) {
            return 1;
        }
        if (flags & 0x400) {
            return id == 0x412 || id == 0x217 || id == 0x31F;
        }
        if (flags & 4) {
            return id == 0x10F || id == 0x51F;
        }
        if (flags & 1) {
            return id == 0x217;
        }
        if (flags & 2) {
            return id == 0x10F;
        }
        break;
    case 1:
        if (low == 0x4C02) {
            return 1;
        }
        if (flags & 0x400) {
            return id == 0x412 || id == 0x217 || id == 0x31F;
        }
        if (flags & 4) {
            return id == 0x10F || id == 0x51F;
        }
        if (flags & 1) {
            return id == 0x217 || id == 0x10F;
        }
        if (flags & 2) {
            return id == 0x10F || id == 0x217 || id == 0x412;
        }
        break;
    }
    return 0;
}

s32 ai_candidate_cancel_flags_test(AiCandidate *arg0);

s32 ai_candidate_hit_test_maybe(AiCandidate *arg0)
{
    Move *m;
    u16 *cmd;
    u32 flags;
    u32 a0;
    u32 v1;

    m = arg0->move;
    cmd = (u16 *)arg0->cancel;
    flags = m->attrs;
    if (m->air_start != 0 && (flags & 0x80000) == 0 && (m->id_flags & 0x200000) == 0) {
        return 0;
    }
    if (*cmd == 0x8001) {
        goto yes;
    }
    if ((flags & 0x80000) != 0 && ai_candidate_cancel_flags_test(arg0) == 0) {
        return 1;
    }
    if (ai_candidate_cancel_flags_test(arg0) != 0 && D_80243930->unk_3D4 != 0) {
        return 1;
    }
    if (m->active_start == 0) {
        goto no;
    }
    if ((arg0->move->id_flags & 0x400000) != 0) {
        goto no;
    }
    if ((flags & 0x20000) != 0) {
        return 0;
    }
    a0 = m->id_flags & 0xFFFF0000;
    v1 = AS(u32, D_80243930->unk_020);
    if ((a0 & 0x1C0000) == 0) {
        a0 |= 0xC0000;
    }
    if ((a0 & *(u32 *)(v1 * 4 + (u32)ai_cand_table_maybe)) != 0 || (flags & 0x10000) != 0) {
        return 1;
    }
no:
    return 0;
yes:
    return 1;
}

s32 ai_candidate_mask_or_attr_test_maybe(AiCandidate *arg0)
{
    Move *m;
    u32 flags;
    u32 kind;
    u32 a0;
    u32 v1;

    m = arg0->move;
    flags = m->attrs;
    if (m->air_start != 0 && (flags & 0x80000) == 0 && (m->id_flags & 0x200000) == 0) {
        goto no;
    }
    goto go;
no:
    return 0;
go:
    if (m->active_start == 0) {
        goto no;
    }
    kind = m->id_flags;
    if ((kind & 0xFFFF) == 0x412) {
        goto no;
    }
    if ((kind & 0xFFFF) == 0x706) {
        goto no;
    }
    if ((arg0->move->id_flags & 0x400000) != 0) {
        goto no;
    }
    if ((flags & 0x20000) != 0) {
        goto no;
    }
    a0 = kind & 0xFFFF0000;
    v1 = AS(u32, D_80243930->unk_020);
    if ((a0 & 0x1C0000) == 0) {
        a0 |= 0xC0000;
    }
    if ((a0 & *(u32 *)(v1 * 4 + (u32)ai_cand_table_maybe)) != 0 || (flags & 0x10000) != 0) {
        return 1;
    }
    goto no;
}

HitEntry *hit_list_select(Player *pl, s32 arg1, Move *m);

s32 ai_candidate_damage_early_test_maybe(AiCandidate *arg0)
{
    Move *m;
    Move *m2;
    u32 flags;
    u32 s0;
    u32 a0;
    u32 v1;
    HitEntry *h;

    m = arg0->move;
    flags = m->attrs;
    h = hit_list_select((Player *)D_80243934, D_8024392C, (Move *)m);
    if (AS(s16, h->damage) <= 0) {
        goto no;
    }
    m2 = arg0->move;
    if ((m2->attrs & 0x800000) != 0) {
        return 0;
    }
    s0 = m->active_start;
    if (s0 == 0) {
        return 0;
    }
    if (m2->air_start != 0) {
        return 0;
    }
    if ((m2->id_flags & 0x400000) != 0) {
        return 0;
    }
    if (s0 >= 0xC) {
        goto no;
    }
    if ((flags & 0x20000) != 0) {
        return 0;
    }
    a0 = m->id_flags & 0xFFFF0000;
    v1 = AS(u32, D_80243930->unk_020);
    if ((a0 & 0x1C0000) == 0) {
        a0 |= 0xC0000;
    }
    if ((a0 & *(u32 *)(v1 * 4 + (u32)ai_cand_table_maybe)) != 0 || (flags & 0x10000) != 0) {
        return 1;
    }
no:
    return 0;
}

HitEntry *hit_list_select(Player *pl, s32 arg1, Move *m);

s32 ai_candidate_kind_exclude_test_maybe(AiCandidate *arg0)
{
    Move *m;
    HitEntry *h;
    u32 kind;
    u32 a0;
    u32 fl;
    u32 v1;
    u32 ex;

    m = arg0->move;
    if ((m->attrs & 0x20000) != 0) {
        goto no;
    }
    if ((m->id_flags & 0x400000) != 0) {
        goto no;
    }
    if (m->active_start == 0) {
        goto no;
    }
    if (m->air_start != 0) {
        goto no;
    }
    h = hit_list_select((Player *)D_80243934, D_8024392C, (Move *)m);
    if (AS(s16, h->damage) < 0) {
        goto no;
    }
    if ((arg0->move->attrs & 0x800000) != 0) {
        goto no;
    }
    kind = m->id_flags;
    a0 = kind & 0xFFFF0000;
    v1 = AS(u32, D_80243930->unk_020);
    if ((a0 & 0x1C0000) == 0) {
        a0 |= 0xC0000;
    }
    if ((a0 & *(u32 *)(v1 * 4 + (u32)ai_cand_table_maybe)) == 0) {
        goto no;
    }
    fl = AS(u32, D_80243930->unk_334);
    if (fl & 2) {
        ex = 0x412;
        fl = kind & 0xFFFF;
        goto cmp;
    }
    if (fl & 1) {
        fl = kind & 0xFFFF;
        if (fl == 0x412) {
            goto no;
        }
        ex = 0x10F;
        goto cmp;
    }
    if (fl & 4) {
        fl = kind & 0xFFFF;
        if (fl == 0x412) {
            goto no;
        }
        ex = 0x217;
    cmp:
        if (fl != ex) {
            return 1;
        }
    no:
        return 0;
    }
    return 1;
}

HitEntry *hit_list_select(Player *pl, s32 arg1, Move *m);

s32 ai_candidate_cancel_bits_test_maybe(AiCandidate *arg0)
{
    Move *m;
    Move *m2;
    s32 ok;
    HitEntry *h;
    u32 kind;
    u32 v1;
    u32 a0;

    m = arg0->move;
    ok = 0;
    if (m->active_start == 0) {
        goto done;
    }
    if ((m->attrs & 0x20000) != 0) {
        goto done;
    }
    h = hit_list_select((Player *)D_80243934, D_8024392C, (Move *)m);
    if (AS(s16, h->damage) < 0) {
        goto done;
    }
    m2 = arg0->move;
    if ((m2->attrs & 0x800000) != 0) {
        goto done;
    }
    kind = m2->id_flags;
    if ((kind & 0x400000) != 0) {
        goto done;
    }
    if (m2->air_start != 0) {
        goto done;
    }
    a0 = kind & 0xFFFF0000;
    v1 = AS(u32, D_80243930->unk_020);
    if ((a0 & 0x1C0000) == 0) {
        a0 |= 0xC0000;
    }
    if ((a0 & *(u32 *)(v1 * 4 + (u32)ai_cand_table_maybe)) == 0) {
        goto done;
    }
    if ((arg0->cancel->type & 0x3FE0) != 0) {
        goto done;
    }
    ok = 1;
done:
    return ok;
}

HitEntry *hit_list_select(Player *pl, s32 arg1, Move *m);

s32 ai_candidate_damage_limit_air_ok_test_maybe(AiCandidate *arg0)
{
    Move *m;
    Move *m2;
    s32 s0;
    s32 s2;
    HitEntry *h;
    u32 v1;
    u32 a0;
    u32 t;

    m = arg0->move;
    s0 = m->active_start;
    s2 = 0;
    if ((m->id_flags & 0x400000) != 0) {
        goto done;
    }
    h = hit_list_select((Player *)D_80243934, D_8024392C, (Move *)m);
    if (AS(s16, h->damage) <= 0) {
        goto done;
    }
    m2 = arg0->move;
    v1 = m2->attrs;
    if ((v1 & 0x800000) != 0) {
        goto done;
    }
    if (s0 == 0) {
        goto done;
    }
    if (m2->air_start != 0 && (v1 & 0x80000) == 0) {
        goto done;
    }
    if (!(s0 < D_80243930->unk_2A0)) {
        goto done;
    }
    if ((v1 & 0x20000) != 0) {
        goto done;
    }
    a0 = FIELD(m2, u32, 8) & 0xFFFF0000;
    v1 = AS(u32, D_80243930->unk_020);
    if ((a0 & 0x1C0000) == 0) {
        a0 |= 0xC0000;
    }
    t = *(u32 *)(v1 * 4 + (u32)ai_cand_table_maybe);
    if ((a0 & t) == 0) {
        goto done;
    }
    s2 = 1;
done:
    return s2;
}

HitEntry *hit_list_select(Player *pl, s32 arg1, Move *m);

s32 ai_candidate_damage_limit_not_412_test_maybe(AiCandidate *arg0)
{
    Move *m;
    Move *m2;
    s32 power;
    s32 ok;
    HitEntry *h;
    u32 flags;
    u32 kind;
    u32 a0;
    u32 v1;

    m = arg0->move;
    power = m->active_start;
    ok = 0;
    if ((m->id_flags & 0x400000) != 0) {
        goto done;
    }
    h = hit_list_select((Player *)D_80243934, D_8024392C, (Move *)m);
    if (AS(s16, h->damage) <= 0) {
        goto done;
    }
    m2 = arg0->move;
    flags = m2->attrs;
    if ((flags & 0x800000) != 0) {
        goto done;
    }
    if (power == 0) {
        goto done;
    }
    kind = m2->id_flags;
    if ((kind & 0xFFFF) == 0x412) {
        goto done;
    }
    if (power >= D_80243930->unk_2A0) {
        goto done;
    }
    if ((flags & 0x20000) != 0) {
        goto done;
    }
    a0 = kind & 0xFFFF0000;
    v1 = AS(u32, D_80243930->unk_020);
    if ((a0 & 0x1C0000) == 0) {
        a0 |= 0xC0000;
    }
    if ((a0 & *(u32 *)(v1 * 4 + (u32)ai_cand_table_maybe)) == 0) {
        goto done;
    }
    ok = 1;
done:
    return ok;
}

s32 ai_cancel_target_mask_or_attr_test_maybe(Cancel *arg0)
{
    Move *m;
    u32 tab;
    u32 flags;
    u32 kind;
    u32 a0;
    u32 v1;

#ifdef PORT_PS1
    tab = *(u32 *)(D_80243934->slot * 4 + (u32)D_80243920);
    m = (u8 *)moves_ps1_dir_get((void *)tab, arg0->next);
#else
    tab = *(u32 *)(D_80243934->slot * 4 + (u32)D_80243920);
    m = *(u8 **)(arg0->next * 4 + tab);
#endif
    flags = m->attrs;
    if (m->air_start != 0 && (flags & 0x80000) == 0 && (m->id_flags & 0x200000) == 0) {
        goto no;
    }
    goto go;
no:
    return 0;
go:
    if (m->active_start == 0) {
        goto no;
    }
    kind = m->id_flags;
    if ((kind & 0x400000) != 0) {
        goto no;
    }
    if ((flags & 0x20000) != 0) {
        goto no;
    }
    a0 = kind & 0xFFFF0000;
    v1 = AS(u32, D_80243930->unk_020);
    if ((a0 & 0x1C0000) == 0) {
        a0 |= 0xC0000;
    }
    if ((a0 & *(u32 *)(v1 * 4 + (u32)ai_cand_table_maybe)) != 0 || (flags & 0x10000) != 0) {
        return 1;
    }
    goto no;
}

s32 rand(void);
s32 ai_candidate_move_attr_1_active_zero_test(AiCandidate *arg0);
s32 ai_candidate_cancel_8002_test(AiCandidate *arg0);
s32 ai_candidate_attr_1052_not_cancel_8002_test(AiCandidate *arg0);

s32 ai_mark_candidates_by_state_maybe(void)
{
    AiCandidate *rec;
    Player *opp1;
    Player *opp2;
    AiState *ai;
    s32 i;
    s32 n;
    s32 k;
    s32 j;
    s32 m;
    s32 total;
    s32 d;
    s32 x;
    s32 r;
    s32 w;
    s32 seed;
    s32 (*chk1)(AiCandidate *);
    s32 (*chk2)(AiCandidate *);
    s32 (*chk3)(AiCandidate *);
    s32 (*chk4)(AiCandidate *);
    s32 (*chk5)(AiCandidate *);
    s32 (*chk6)(AiCandidate *);
    s32 (*chk7)(AiCandidate *);
    s32 (*chk8)(AiCandidate *);
    s32 (*chk9)(AiCandidate *);
    s32 (*chk10)(AiCandidate *);
    s32 (*chk11)(AiCandidate *);
    s32 (*chk12)(AiCandidate *);

    total = 0;
    if ((u32)fighters_distance >= 0xB87) {
        return total;
    }
    if (D_80243930->unk_2B4 != 0) {
        if (D_80243930->unk_338 != 0x217) {
            n = 0;
            rec = D_80304F28;
            i = n;
            chk1 = ai_candidate_move_attr_1_active_zero_test;
            for (; i < D_80243930->unk_0AC; i++, rec++) {
                if (rec->state == 0 && chk1(rec) != 0) {
                    rec->state = 1;
                    n++;
                }
            }
            total = n;
            D_80243930->unk_0B0 += total;
        }
        if (D_80243930->unk_024 >= 3) {
            rec = D_80304F28;
            chk2 = ai_candidate_cancel_8002_test;
            m = 0;
            j = m;
            for (; j < D_80243930->unk_0AC; j++, rec++) {
                if (rec->state == 0 && chk2(rec) != 0) {
                    rec->state = 1;
                    m++;
                }
            }
            total += m;
            D_80243930->unk_0B0 += m;
        }
        return total;
    }
    if (D_80243930->unk_2A4 != 0) {
        switch (AS(u32, D_80243930->unk_338)) {
        case 0x412:
            if (FIELD(D_80243934, u16, 0xBC) == 0x2021 || FIELD(D_80243934, u16, 0xBC) == 0x2829) {
                n = 0;
                rec = D_80304F28;
                i = n;
                chk3 = ai_candidate_move_attr_1_active_zero_test;
                for (; i < D_80243930->unk_0AC; i++, rec++) {
                    if (rec->state == 0 && chk3(rec) != 0) {
                        rec->state = 1;
                        n++;
                    }
                }
                total = n;
                D_80243930->unk_0B0 += total;
            } else {
                n = 0;
                rec = D_80304F28;
                i = n;
                chk4 = ai_candidate_attr_1052_not_cancel_8002_test;
                for (; i < D_80243930->unk_0AC; i++, rec++) {
                    if (rec->state == 0 && chk4(rec) != 0) {
                        rec->state = 1;
                        n++;
                    }
                }
                D_80243930->unk_0B0 += n;
                total = n;
                if ((rand() & 0xFFF) % 50 == 0) {
                    rec = D_80304F28;
                    chk5 = ai_candidate_move_attr_1_active_zero_test;
                    m = 0;
                    j = m;
                    for (; j < D_80243930->unk_0AC; j++, rec++) {
                        if (rec->state == 0 && chk5(rec) != 0) {
                            rec->state = 1;
                            m++;
                        }
                    }
                    total += m;
                    D_80243930->unk_0B0 += m;
                }
                if (D_80243930->unk_024 >= 3) {
                    rec = D_80304F28;
                    chk6 = ai_candidate_cancel_8002_test;
                    m = 0;
                    j = m;
                    for (; j < D_80243930->unk_0AC; j++, rec++) {
                        if (rec->state == 0 && chk6(rec) != 0) {
                            rec->state = 1;
                            m++;
                        }
                    }
                    total += m;
                    D_80243930->unk_0B0 += m;
                }
            }
            break;
        case 0x217:
            n = 0;
            rec = D_80304F28;
            i = n;
            chk7 = ai_candidate_attr_1052_not_cancel_8002_test;
            for (; i < D_80243930->unk_0AC; i++, rec++) {
                if (rec->state == 0 && chk7(rec) != 0) {
                    rec->state = 1;
                    n++;
                }
            }
            total = n;
            D_80243930->unk_0B0 += total;
            break;
        case 0x31F:
            k = 0x3FFF;
            r = (k * ((rand() + D_80243928) & 0x7FFF)) >> 15;
            D_80243928 = D_80243928 * 5 + 3;
            if (r != 0) {
                n = 0;
                rec = D_80304F28;
                i = n;
                chk8 = ai_candidate_attr_1052_not_cancel_8002_test;
                for (; i < D_80243930->unk_0AC; i++, rec++) {
                    if (rec->state == 0 && chk8(rec) != 0) {
                        rec->state = 1;
                        n++;
                    }
                }
                total = n;
                D_80243930->unk_0B0 += total;
                break;
            }
            ai = (u8 *)D_80243930;
            opp1 = (u8 *)D_8024392C;
            ai->unk_26C = 1;
            d = opp1->move->active_start - opp1->anim_frame;
            x = d - 4;
            if (x > 0) {
                w = (x * ((rand() + D_80243928) & 0x7FFF)) >> 15;
                D_80243928 = D_80243928 * 5 + 3;
                D_80243930->unk_270 = w + 4;
            } else if (d > 0) {
                w = rand();
                seed = D_80243928;
                D_80243928 = seed * 5 + 3;
                D_80243930->unk_270 = (u32)((w + seed) & 0x7FFF) >> 13;
            } else {
                D_80243930->unk_270 = 0;
            }
            return -1;
        case 0x10F:
            if (D_80243930->unk_024 >= 3) {
                n = 0;
                rec = D_80304F28;
                i = n;
                chk9 = ai_candidate_cancel_8002_test;
                for (; i < D_80243930->unk_0AC; i++, rec++) {
                    if (rec->state == 0 && chk9(rec) != 0) {
                        rec->state = 1;
                        n++;
                    }
                }
                total += n;
                D_80243930->unk_0B0 += n;
                break;
            }
            ai = (u8 *)D_80243930;
            opp2 = (u8 *)D_8024392C;
            ai->unk_26C = 1;
            d = opp2->move->active_start - opp2->anim_frame;
            x = d - 4;
            if (x > 0) {
                w = (x * ((rand() + D_80243928) & 0x7FFF)) >> 15;
                D_80243928 = D_80243928 * 5 + 3;
                D_80243930->unk_270 = w + 4;
            } else if (d > 0) {
                w = rand();
                seed = D_80243928;
                D_80243928 = seed * 5 + 3;
                D_80243930->unk_270 = (u32)((w + seed) & 0x7FFF) >> 13;
            } else {
                D_80243930->unk_270 = 0;
            }
            return -1;
        case 0x706:
            n = 0;
            rec = D_80304F28;
            i = n;
            chk10 = ai_candidate_move_attr_1_active_zero_test;
            for (; i < D_80243930->unk_0AC; i++, rec++) {
                if (rec->state == 0 && chk10(rec) != 0) {
                    rec->state = 1;
                    n++;
                }
            }
            total = n;
            D_80243930->unk_0B0 += total;
            if (D_80243930->unk_024 >= 3) {
                rec = D_80304F28;
                chk11 = ai_candidate_cancel_8002_test;
                m = 0;
                j = m;
                for (; j < D_80243930->unk_0AC; j++, rec++) {
                    if (rec->state == 0 && chk11(rec) != 0) {
                        rec->state = 1;
                        m++;
                    }
                }
                total += m;
                D_80243930->unk_0B0 += m;
            }
            break;
        }
    }
    if (D_80243930->unk_034 < -0x46 && D_80243930->unk_024 < 3) {
        rec = D_80304F28;
        i = 0;
        n = i;
        chk12 = ai_candidate_cancel_8002_test;
        for (; i < D_80243930->unk_0AC; i++, rec++) {
            if (rec->state == 0 && chk12(rec) != 0) {
                rec->state = 1;
                n++;
            }
        }
        total = n;
        D_80243930->unk_0B0 += total;
    }
    return total;
}

s32 rand(void);
s32 ai_candidate_move_400000_cancel_8200_test(AiCandidate *arg0);
s32 ai_candidate_move_400000_cancel_clear_test(AiCandidate *arg0);

s32 ai_mark_candidates_chance_maybe(void)
{
    AiCandidate *rec;
    s32 i;
    s32 n;
    s32 j;
    s32 m;
    s32 found;
    s32 (*check)(AiCandidate *);

    found = 0;
    if (D_80243930->unk_020 >= 2) {
        return found;
    }
    if ((rand() & 0xFFF) < D_80243930->unk_356) {
        n = 0;
        rec = D_80304F28;
        i = n;
        check = ai_candidate_move_400000_cancel_8200_test;
        for (; i < D_80243930->unk_0AC; i++, rec++) {
            if (rec->state == 0 && check(rec) != 0) {
                rec->state = 1;
                n++;
            }
        }
        found = n;
        D_80243930->unk_0B0 += found;
        if (found <= 0 && D_80243930->unk_020 < 2) {
            rec = D_80304F28;
            j = 0;
            m = j;
            check = ai_candidate_move_400000_cancel_clear_test;
            for (; (found = j) < D_80243930->unk_0AC; j++, rec++) {
                if (rec->state == 0 && check(rec) != 0) {
                    rec->state = 1;
                    m++;
                }
            }
            found = m;
            D_80243930->unk_0B0 += found;
        } else {
            D_80243930->unk_100 = 1;
        }
    } else if (D_80243930->unk_020 < 2) {
        n = 0;
        rec = D_80304F28;
        i = n;
        check = ai_candidate_move_400000_cancel_clear_test;
        for (; i < D_80243930->unk_0AC; i++, rec++) {
            if (rec->state == 0 && check(rec) != 0) {
                rec->state = 1;
                n++;
            }
        }
        found = n;
        D_80243930->unk_0B0 += found;
    }
    return found;
}

s32 rand(void);
s32 ai_candidate_cancel_8001_test(AiCandidate *arg0);
s32 ai_candidate_damage_limit_air_ok_test_maybe(AiCandidate *arg0);
s32 ai_candidate_damage_limit_not_412_test_maybe(AiCandidate *arg0);

s32 ai_mark_candidates_by_range_maybe(void)
{
    AiState *st;
    AiCandidate *rec;
    s32 r;
    s32 total;
    s32 i;
    s32 n;
    s32 (*check)(AiCandidate *);
    s32 (*check2)(u8 *);
    s32 (*check3)(AiCandidate *);
    s32 (*check4)(u8 *);

    st = (u8 *)D_80243930;
    total = 0;
    r = (rand() >> 1) & 0xFFF;
    switch (st->unk_020) {
    case 1:
    default:
        break;
    case 2:
        if (r < 0x20) {
            n = 0;
            rec = D_80304F28;
            i = n;
            check = ai_candidate_cancel_8001_test;
            for (; i < D_80243930->unk_0AC; i++, rec++) {
                if (rec->state == 0 && check(rec) != 0) {
                    rec->state = 1;
                    n++;
                }
            }
            total = n;
            D_80243930->unk_0B0 += total;
        }
        break;
    case 3:
        if (r < 0x400) {
            n = 0;
            rec = D_80304F28;
            i = n;
            check3 = ai_candidate_cancel_8001_test;
            for (; i < D_80243930->unk_0AC; i++, rec++) {
                if (rec->state == 0 && check3(rec) != 0) {
                    rec->state = 1;
                    n++;
                }
            }
            total = n;
            D_80243930->unk_0B0 += total;
        }
        break;
    }
    /* second pass: n walks the candidates, i counts the marked ones */
    if (D_80243930->unk_334 & 1) {
        rec = D_80304F28;
        check2 = ai_candidate_damage_limit_not_412_test_maybe;
        n = 0;
        i = n;
        for (; n < D_80243930->unk_0AC; n++, rec++) {
            if (rec->state == 0 && check2(rec) != 0) {
                rec->state = 1;
                i++;
            }
        }
    } else {
        rec = D_80304F28;
        check4 = ai_candidate_damage_limit_air_ok_test_maybe;
        n = 0;
        i = n;
        for (; n < D_80243930->unk_0AC; n++, rec++) {
            if (rec->state == 0 && check4(rec) != 0) {
                rec->state = 1;
                i++;
            }
        }
    }
    total += i;
    D_80243930->unk_0B0 += i;
    return total;
}

s32 rand(void);
s32 ai_set_command(u16 id, Move *move);

s32 ai_pick_candidate_maybe(void)
{
    AiCandidate *c;
    Move *mv;
    AiState *st;
    s32 n;
    s32 k;
    s32 i;
    s32 sel;
    s32 r;
    AiCandidate *base;
    Cancel *rcmd;
    s32 v;
    u8 *p;

    n = D_80243930->unk_0B0;
    if (n <= 0) {
        return -1;
    }
    k = (n * ((rand() + D_80243928) & 0x7FFF)) >> 15;
    D_80243928 = D_80243928 * 5 + 3;
    if ((D_80243930->unk_004 & 1) == D_80243930->player) {
        for (i = 0; i < D_80243930->unk_0AC; i++) {
            if (D_80304F28[i].state > 0 && --k < 0) {
                sel = i;
                goto found;
            }
        }
        sel = -1;
    } else {
        for (i = D_80243930->unk_0AC - 1; i >= 0; i--) {
            if (D_80304F28[i].state > 0 && --k < 0) {
                sel = i;
                goto found;
            }
        }
        sel = -1;
    }
found:
    if (sel < 0) {
        return -1;
    }
    base = D_80304F28;
    c = &base[sel];
    ai_set_command(c->cancel->type, c->move);
    rcmd = c->cancel;
#ifdef PORT_PS1
    mv = (u8 *)moves_ps1_get(D_80243934->slot, rcmd->next);
#else
    mv = *(u8 **)(rcmd->next * 4 + *(u32 *)(D_80243934->slot * 4 + (u32)D_80243920));
#endif
    if (mv->id_flags & 0x400000) {
        D_80243930->unk_0FC = D_80243930->unk_0FC + 1;
    }
    if (mv->active_start != 0) {
        r = rand();
        st = (u8 *)D_80243930;
        p = (u8 *)st + ((r & 3) + 1) * 2;
        v = st->unk_344 + FIELD(p, s16, 0x344);
        st->unk_064 = -1;
        st->unk_094 = v;
        if (st->unk_068 > 0) {
            st->unk_068 = -1;
        }
        D_80243930->unk_050 = 0;
        D_80243930->unk_04C = 0;
        D_80243930->unk_05C = 0x28;
        D_80243930->unk_06C = -1;
    }
    return sel;
}

s32 rand(void);
s32 ai_cancel_target_mask_or_attr_test_maybe(Cancel *arg0);
s32 ai_set_command(u16 id, Move *move);

s32 ai_pick_candidate_delayed_maybe(void)
{
    AiCandidate *pick;
    AiCandidate *cand;
    AiCandidate *table;
    AiCandidate *c;
    AiCandidate *cands;
    u8 *cmd;
    u8 *cmd2;
    Move *mv;
    AiState *st;
    AiState *ai;
    u8 *p;
    s32 n;
    s32 k;
    s32 i;
    s32 sel;
    s32 r;
    s32 ok;
    s32 lo;
    s32 t;
    s32 base;
    s32 half;
    s32 span;
    s32 sum;
    s32 r1;
    s32 r2;
    s32 v;
    Cancel *rcmd;

    n = D_80243930->unk_0B0;
    if (n <= 0) {
        return -1;
    }
    k = (n * ((rand() + D_80243928) & 0x7FFF)) >> 15;
    D_80243928 = D_80243928 * 5 + 3;
    if ((D_80243930->unk_004 & 1) == D_80243930->player) {
        for (i = 0; i < D_80243930->unk_0AC; i++) {
            if (D_80304F28[i].state > 0 && --k < 0) {
                sel = i;
                goto found;
            }
        }
        sel = -1;
    } else {
        for (i = D_80243930->unk_0AC - 1; i >= 0; i--) {
            if (D_80304F28[i].state > 0 && --k < 0) {
                sel = i;
                goto found;
            }
        }
        sel = -1;
    }
found:
    if (sel < 0) {
        return -1;
    }
    pick = (AiCandidate *)(sel * 12 + (u32)D_80304F28);
    cmd = pick->cancel;
    ok = 0;
    if (cmd[0xB] == 1 && cmd[0xC] > cmd[0xD] && cmd[0xD] != 1 && cmd[0xC] != 0xFF) {
        ok = ai_cancel_target_mask_or_attr_test_maybe(cmd) != 0;
    }
    if (ok && (rand() & 0xFFF) < D_80243930->unk_3B0) {
        table = D_80304F28;
        cand = &table[sel];
        cmd2 = cand->cancel;
        lo = cmd2[0xD];
        t = D_80243934->anim_frame;
        if (lo >= t) {
            do {
                base = lo - t + 1;
                half = (cmd2[0xC] - lo) >> 1;
                r1 = (half * ((rand() + D_80243928) & 0x7FFF)) >> 15;
                D_80243928 = D_80243928 * 5 + 3;
                ai = (u8 *)D_80243930;
                sum = base + ((cand->cancel->frame_max - cand->cancel->count) >> 1);
                ai->unk_260 = 1;
                ai->input = 0;
                ai->unk_268 = sum + r1;
                ai->unk_264 = cand->cancel;
            } while (0);
        } else {
            span = cmd2[0xC] - t;
            r2 = (span * ((rand() + D_80243928) & 0x7FFF)) >> 15;
            D_80243930->unk_260 = 1;
            D_80243930->input = 0;
            D_80243930->unk_268 = r2;
            D_80243928 = D_80243928 * 5 + 3;
            D_80243930->unk_264 = cand->cancel;
        }
        return sel;
    }
    cands = D_80304F28;
    c = &cands[sel];
    ai_set_command(c->cancel->type, c->move);
    rcmd = c->cancel;
#ifdef PORT_PS1
    mv = (u8 *)moves_ps1_get(D_80243934->slot, rcmd->next);
#else
    mv = *(u8 **)(rcmd->next * 4 + *(u32 *)(D_80243934->slot * 4 + (u32)D_80243920));
#endif
    if (mv->id_flags & 0x400000) {
        D_80243930->unk_0FC = D_80243930->unk_0FC + 1;
    }
    if (mv->active_start != 0) {
        r = rand();
        st = (u8 *)D_80243930;
        p = (u8 *)st + ((r & 3) + 1) * 2;
        v = st->unk_344 + FIELD(p, s16, 0x344);
        st->unk_064 = -1;
        st->unk_094 = v;
        if (st->unk_068 > 0) {
            st->unk_068 = -1;
        }
        D_80243930->unk_050 = 0;
        D_80243930->unk_04C = 0;
        D_80243930->unk_05C = 0x28;
        D_80243930->unk_06C = -1;
    }
    return sel;
}

s32 ai_collect_chain_moves_maybe(void)
{
    Cancel *rec;
    Cancel *e;
    Cancel **out;
    s32 n;
    s32 j;
    s32 count;
    s32 stop;

    n = 0;
    rec = (Cancel *)D_80243930->unk_088->cancels;
    out = (Cancel **)((u8 *)D_80243930 + 0x134);
    stop = n;
    while (rec->type != 0x8000 && stop == 0) {
        count = 1;
        if (rec->type == 0x800D) {
            count = rec->count;
            e = (Cancel *)port_cancel_call(rec);
        } else {
            e = rec;
        }
        for (j = 0; j < count; j++, e++) {
            if (e->key_test == 0
                || (e->key_test < 0x22 && port_key_table(D_80243934->table) == e->key_test - 1)
                || (e->key_test < 0x43 && port_key_table(D_80243934->table) == e->key_test - 0x22)) {
#ifdef PORT_PS1
                if (AS(s32, ((Move *)moves_ps1_get(D_80243934->slot, e->next))->flags) & 0x20)
#else
                if (AS(s32, (*(Move **)(e->next * 4 + *(u32 *)(D_80243934->slot * 4 + (u32)D_80243920)))->flags) & 0x20)
#endif
                {
                    *out = e;
                    n++;
                    out++;
                    if (n >= 4) {
                        break;
                    }
                }
            }
        }
        rec++;
    }
    D_80243930->unk_130 = n;
    return n;
}

s32 rand(void);

s32 ai_cancel_list_collect_maybe(void)
{
    Cancel *rec;
    Cancel *e;
    Cancel **out;
    Move *mv;
    s32 r;
    s32 n;
    s32 j;
    s32 count;
    s32 stop;
    s32 ok;
    u32 kind;
    u32 a0;
    u32 v1;

    out = (Cancel **)((u8 *)D_80243930 + 0x154);
    r = rand() & 0xFFF;
    rec = (Cancel *)D_80243930->unk_088->cancels;
    n = 0;
    stop = 0;
    while (rec->type != 0x8000 && stop == 0) {
        count = 1;
        if (rec->type == 0x800D) {
            count = rec->count;
            e = (Cancel *)port_cancel_call(rec);
        } else {
            e = rec;
        }
        for (j = 0; j < count; j++, e++) {
            if (!(e->key_test == 0
                  || (e->key_test < 0x22 && port_key_table(D_80243934->table) == e->key_test - 1)
                  || (e->key_test < 0x43 && port_key_table(D_80243934->table) == e->key_test - 0x22))) {
                continue;
            }
#ifdef PORT_PS1
            mv = (u8 *)moves_ps1_get(D_80243934->slot, e->next);
#else
            mv = *(u8 **)(e->next * 4 + *(u32 *)(D_80243934->slot * 4 + (u32)D_80243920));
#endif
            if (D_80243930->unk_29C != 0 && (mv->id_flags & 0x400000)) {
                continue;
            }
            kind = mv->id_flags;
            if (!(kind & 0x200000) && !(mv->attrs & 0x80000)) {
                if (!(kind & 0x400000)) {
                    continue;
                }
                if ((rand() & 0xFFF) >= D_80243930->unk_356) {
                    continue;
                }
            }
            if (mv->attrs & 0x20000) {
                continue;
            }
            ok = mv->air_start == 0 || D_80243934->table != 0 || r < 0xD;
            if (!ok) {
                continue;
            }
            a0 = mv->id_flags & 0xFFFF0000;
            v1 = AS(u32, D_80243930->unk_020);
            if ((a0 & 0x1C0000) == 0) {
                a0 |= 0xC0000;
            }
            if ((a0 & *(u32 *)(v1 * 4 + (u32)ai_cand_table_maybe)) == 0) {
                continue;
            }
            *out = e;
            n++;
            out++;
            if (n >= 0x30) {
                break;
            }
        }
        rec++;
    }
    D_80243930->unk_150 = n;
    return n;
}

s32 rand(void);

s32 ai_cancel_full_window_collect(void)
{
    Cancel *rec;
    Cancel *e;
    AiState *st;
    Move *plan;
    s32 n;
    s32 j;
    s32 count;
    s32 stop;
    s32 off;

    n = 0;
    stop = n;
    if (D_80243930->unk_21C != 0) {
        D_80243930->unk_21C = 0;
        return n;
    }
    plan = D_80243930->unk_088;
    D_80243930->unk_254 = 0;
    rec = (Cancel *)plan->cancels;
    while (rec->type != 0x8000 && stop == 0) {
        count = 1;
        if (rec->type == 0x800D) {
            count = rec->count;
            e = (Cancel *)port_cancel_call(rec);
        } else {
            e = rec;
        }
        for (j = 0; j < count; j++, e++) {
            if (e->frame_min != 1 || e->frame_max != e->count) {
                continue;
            }
            if (!(e->key_test == 0
                  || (e->key_test < 0x22 && port_key_table(D_80243934->table) == e->key_test - 1)
                  || (e->key_test < 0x43 && port_key_table(D_80243934->table) == e->key_test - 0x22))) {
                continue;
            }
#ifdef PORT_PS1
            if ((AS(s32, ((Move *)moves_ps1_get(D_80243934->slot, e->next))->flags) & 0x20)
                && (rand() & 0xFFF) < D_80243930->unk_386)
#else
            if ((AS(s32, (*(Move **)(e->next * 4 + *(u32 *)(D_80243934->slot * 4 + (u32)D_80243920)))->flags) & 0x20)
                && (rand() & 0xFFF) < D_80243930->unk_386)
#endif
            {
                continue;
            }
            st = (u8 *)D_80243930;
            if (st->unk_3D4 == 0 && (e->type & 0x4000)) {
                continue;
            }
            off = n * 4;
            st->unk_228[n] = e;
            if (e->frame_max < 0x3C && st->unk_254 < e->frame_max) {
                st->unk_254 = e->frame_max;
            }
            n++;
            if (n >= 10) {
                break;
            }
        }
        rec++;
    }
    D_80243930->unk_224 = n;
    return n;
}

s32 ai_collect_chain_moves_maybe(void);
s32 ai_cancel_list_collect_maybe(void);
s32 ai_cancel_full_window_collect(void);
s32 ai_collect_candidates_maybe(void);
s32 ai_pick_candidate_maybe();
s32 ai_candidate_cancel_flag_4000_clear_test(AiCandidate *arg0);

s32 ai_candidates_update_maybe(void)
{
    AiState *st;
    Player *pl;
    AiCandidate *rec;
    s32 i;
    s32 found;
    s32 n;
    s32 done;
    s32 (*check)(AiCandidate *);

    st = (u8 *)D_80243930;
    done = 0;
    st->unk_0B0 = 0;
    st->unk_0AC = 0;
    if (st->unk_01C != 0) {
        pl = (u8 *)D_80243934;
        st->unk_088 = pl->move;
        st->unk_078 = pl->anim_frame;
        st->unk_260 = 0;
        st->unk_270 = 0;
        st->unk_26C = 0;
        if (st->unk_12C > 0) {
            if (ai_collect_chain_moves_maybe() > 0) {
                goto set;
            }
            D_80243930->unk_130 = 0;
            D_80243930->unk_12C = 0;
        } else if (st->unk_14C > 0) {
            if (ai_cancel_list_collect_maybe() > 0) {
            set:
                done = 1;
                AS(u16, D_80243930->input) = D_80243930->input_prev & 0x3C00;
            } else {
                D_80243930->unk_150 = 0;
                D_80243930->unk_14C = 0;
            }
        } else if (st->unk_080 == 0) {
            if (pl->move->active_start != 0) {
                if (ai_cancel_full_window_collect() > 0) {
                    done = 1;
                    AS(u16, D_80243930->input) = D_80243930->input_prev & 0x3C00;
                    D_80243930->unk_220 += done;
                } else {
                    D_80243930->unk_224 = 0;
                    D_80243930->unk_220 = 0;
                }
            } else {
                st->unk_224 = 0;
                st->unk_150 = 0;
                st->unk_130 = 0;
                st->unk_220 = 0;
                st->unk_14C = 0;
                st->unk_12C = 0;
                st->unk_100 = 0;
            }
        }
    }
    D_80243930->unk_078 = D_80243934->anim_frame;
    n = ai_collect_candidates_maybe();
    D_80243930->unk_0AC = n;
    if (D_80243930->unk_03C >= 0xDD) {
        rec = D_80304F28;
        check = ai_candidate_cancel_flag_4000_clear_test;
        i = 0;
        found = i;
        for (; i < D_80243930->unk_0AC; i++, rec++) {
            if (rec->state == 0 && check(rec) != 0) {
                rec->state = 1;
                found++;
            }
        }
        D_80243930->unk_0B0 += found;
        if (found > 0) {
            ai_pick_candidate_maybe();
            return 1;
        }
    }
    do {
        return done;
    } while (0);
}

s32 hit_cond_test(Player *a, s32 arg1, s32 arg2);
s32 rand(void);
s32 cancel_cond_test(u8 *c, Player *a, Player *b);

s32 ai_move_reachable(s16 move)
{
    Player *self;
    Cancel *list;
    Cancel *c;
    Move *next;
    s32 result;
    s32 count;
    s32 k;
    s32 found;
    s32 found2;
    s32 ok;
    s32 res;
    s32 stop;
    s32 stop2;

    self = (Player *)D_80243934;
    list = (Cancel *)self->move->cancels;
    result = 0;
    stop = 0;
    while (list->type != 0x8000 && !stop) {
        count = 1;
        if (list->type == 0x800D) {
            count = list->count;
            c = (Cancel *)port_cancel_call(list);
        } else {
            c = list;
        }
        for (k = 0; k < count; k++, c++) {
            if (c->next != move) {
                continue;
            }
            found = 0;
            if (self->anim_frame >= c->frame_min && c->frame_max >= self->anim_frame
                && hit_cond_test(self, D_8024392C, c->key_test)) {
                ok = 1;
                switch (c->next) {
                case 0xEDC:
                    ok = 0;
                    if (D_80243522[0] == 0 || D_80243934->table != 4) {
                        ok = 1;
                    }
                    break;
                case 0x1252:
                    if (D_80243934->table == 4) {
                        ok = (rand() & 0x70) != 0;
                    }
                    break;
                case 0x1235:
                case 0x1243:
                    if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                        ok = (rand() & 0x70) == 0;
                    }
                    break;
                case 0x3B9:
                    if (D_80243934->table == 0) {
                        ok = (rand() & 0x70) == 0;
                    }
                    break;
                case 0x1236:
                case 0x1245:
                    if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                        goto zero;
                    }
                    break;
                case 0x4C7:
                zero:
                    res = 0;
                    goto test;
                }
                res = ok;
            test:
                if (res && cancel_cond_test((u8 *)c, self, (Player *)D_8024392C)) {
                    found = 1;
                }
            }
            if (found) {
                result = 1;
                break;
            }
        }
        list++;
    }
    if (result == 0) {
#ifdef PORT_PS1
        next = (Move *)moves_ps1_get(self->slot, list->next);
#else
        next = ((Move ***)D_80243920)[self->slot][list->next];
#endif
        if (next != self->move && list->frame_min <= self->anim_frame
            && list->frame_max >= self->anim_frame) {
            list = (Cancel *)next->cancels;
            stop2 = 0;
            goto check2;
            do {
                count = 1;
                if (list->type == 0x800D) {
                    count = list->count;
                    c = (Cancel *)port_cancel_call(list);
                } else {
                    c = list;
                }
                for (k = 0; k < count; k++, c++) {
                    if (c->next != move || c->frame_min != 1) {
                        continue;
                    }
                    found2 = 0;
                    if (self->anim_frame >= c->frame_min && c->frame_max >= self->anim_frame
                        && hit_cond_test(self, D_8024392C, c->key_test)) {
                        ok = 1;
                        switch (c->next) {
                        case 0xEDC:
                            ok = 0;
                            if (D_80243522[0] == 0 || D_80243934->table != 4) {
                                ok = 1;
                            }
                            break;
                        case 0x1252:
                            if (D_80243934->table == 4) {
                                ok = (rand() & 0x70) != 0;
                            }
                            break;
                        case 0x1235:
                        case 0x1243:
                            if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                                ok = (rand() & 0x70) == 0;
                            }
                            break;
                        case 0x3B9:
                            if (D_80243934->table == 0) {
                                ok = (rand() & 0x70) == 0;
                            }
                            break;
                        case 0x1236:
                        case 0x1245:
                            if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                                goto zero2;
                            }
                            break;
                        case 0x4C7:
                        zero2:
                            res = 0;
                            goto test2;
                        }
                        res = ok;
                    test2:
                        if (res && cancel_cond_test((u8 *)c, self, (Player *)D_8024392C)) {
                            found2 = 1;
                        }
                    }
                    if (found2) {
                        result = 1;
                        break;
                    }
                }
                list++;
            check2:;
            } while (list->type != 0x8000 && !stop2);
        }
    }
    return result;
}

s32 ai_pick_candidate_maybe();
s32 ai_candidate_cancel_flag_4000_clear_test(AiCandidate *arg0);

s32 ai_mark_candidates_maybe(void)
{
    AiCandidate *rec;
    s32 i;
    s32 found;
    s32 (*check)(AiCandidate *);

    if (D_80243930->unk_080 == 0) {
        return 0;
    }
    if (D_80243930->unk_0AC == 0) {
        return 0;
    }
    if (D_80243930->unk_28C != 0) {
        return 0;
    }
    if (D_80243930->unk_2A0 >= D_80243934->move->active_start - D_80243934->anim_frame
        && D_80243930->unk_020 < 3 && D_80243934->unk_02E != 2) {
        return 1;
    }
    rec = D_80304F28;
    check = ai_candidate_cancel_flag_4000_clear_test;
    i = 0;
    found = i;
    for (; i < D_80243930->unk_0AC; i++, rec++) {
        if (rec->state == 0 && check(rec) != 0) {
            rec->state = 1;
            found++;
        }
    }
    D_80243930->unk_0B0 += found;
    if (found > 0 && ai_pick_candidate_maybe() >= 0) {
        D_80243930->unk_094 = -1;
        return 1;
    }
    return 1;
}

s32 rand(void);
s32 fighter_move_id_is_3b(Player *p);
void ai_side_script_start(s32 idx);
s32 ai_move_reachable(s16 move);
s32 ai_candidate_hit_test_maybe(AiCandidate *arg0);
s32 ai_candidate_mask_or_attr_test_maybe(AiCandidate *arg0);
s32 ai_candidate_damage_early_test_maybe(AiCandidate *arg0);
s32 ai_candidate_kind_exclude_test_maybe(AiCandidate *arg0);
s32 ai_candidate_cancel_bits_test_maybe(AiCandidate *arg0);
s32 ai_mark_candidates_chance_maybe(void);
s32 ai_mark_candidates_by_range_maybe(void);
s32 ai_candidate_move_flag_20_test(AiCandidate *);
s32 ai_candidate_move_attr_80000_ground_test(AiCandidate *);
s32 ai_candidate_table_mask_test_maybe(AiCandidate *);
s32 ai_candidate_table_mask_except_412_test_maybe(AiCandidate *);
s32 ai_candidate_cancel_8001_or_attr_test(AiCandidate *);
s32 ai_candidate_move_id_51f_or_flag_test(AiCandidate *);
s32 ai_candidate_move_id_10f_51f_or_flag_test(AiCandidate *);
s32 ai_candidate_first_cancel_cond_38_test(AiCandidate *);
s32 ai_candidate_move_attr_1_active_zero_test(AiCandidate *arg0);
s32 ai_candidate_move_flag_10000_active_zero_test(AiCandidate *);
s32 ai_candidate_cancel_8001_test(AiCandidate *arg0);
s32 ai_candidate_cancel_8002_test(AiCandidate *arg0);
s32 ai_candidate_move_attr_20000_test(AiCandidate *);
s32 ai_candidate_no_active_next_not_in_pair_test(AiCandidate *);
s32 ai_candidate_air_flags_test_maybe(AiCandidate *);
s32 ai_candidate_active_flags_test_maybe(AiCandidate *);

/* Marks the free candidates (state 0) of the table D_80304F28 (12-byte records) that test accepts (state 1) and
   counts them in cnt, a variable of the caller. */
#define AI_MARK_8013B9E4(test, cnt)                                              \
    {                                                                            \
        AiCandidate *e_;                                                                  \
        s32 i_;                                                                  \
        s32 (*check_)(u8 *);                                                     \
                                                                                 \
        e_ = D_80304F28;                                                         \
        cnt = 0;                                                                 \
        i_ = cnt;                                                                \
        check_ = test;                                                           \
        for (; i_ < D_80243930->unk_0AC; i_++, e_++) {             \
            if (e_->state == 0 && check_(e_) != 0) {                            \
                e_->state = 1;                                                  \
                cnt++;                                                           \
            }                                                                    \
        }                                                                        \
    }

/* The same loop, for the 0x4C02 block. */
#define AI_MARKL_8013B9E4(test, cnt)                                  \
    {                                                                 \
        AiCandidate *e_;                                                       \
        s32 i_;                                                       \
        s32 (*check_)(u8 *);                                          \
                                                                      \
        cnt = 0;                                                      \
        e_ = D_80304F28;                                              \
        i_ = cnt;                                                     \
        check_ = test;                                                \
        for (; i_ < D_80243930->unk_0AC; i_++, e_++) {  \
            if (e_->state == 0 && check_(e_) != 0) {                 \
                e_->state = 1;                                       \
                cnt++;                                                \
            }                                                         \
        }                                                             \
    }

/* 16-byte records of D_8001F824, indexed by the character (+0x18 of D_80243934): +0xC the strings (8-byte entries:
   s16 threshold, s16 move, u16 *script; a negative threshold ends the list). */
typedef struct {
    u8 pad[0xC];
    u8 *strings;
} StrSet_8013B9E4;

/* A draw in 0..n-1 from the AI seed D_80243928, as ai_rand_range. */
static inline s32 ai_rand_8013B9E4(s32 n)
{
    s32 t;

    t = n * ((rand() + D_80243928) & 0x7FFF);
    D_80243928 = D_80243928 * 5 + 3;
    return t >> 15;
}

extern const u16 ai_cmd_table_ro_8013B9E4[] ALIAS("D_8001F684");

/* As ai_script_start: the script word at start sets the command +0x6 (bits 8-11 and the entry of D_8001F684 for its
   low 4 bits) and +0xC points at the next word (NULL when it is 0). */
static inline void ai_script_8013B9E4(u16 *script)
{
    u32 word;
    s32 b;
    s16 cmd;

    word = script[0];
    script++;
    if (*script == 0) {
        D_80243930->script = NULL;
    } else {
        D_80243930->script = script;
    }
    b = ((word & 0x100) != 0) << 9;
    cmd = b;
    if (word & 0x200) {
        cmd = b | 0x100;
    }
    if (word & 0x400) {
        cmd |= 0x40;
    }
    if (word & 0x800) {
        cmd |= 0x20;
    }
    D_80243930->input = cmd | ai_cmd_table_ro_8013B9E4[word & 0xF];
}

/* AI decision of the frame (called by ai_attack_commit_maybe with +0x94): drops the candidates refused by
   ai_candidate_move_flag_20_test, then picks which candidates of D_80304F28 to activate (one filter function per
   situation), plays a scripted string (D_8001F70A, D_8001F824 tables) or calls ai_mark_candidates_by_range_maybe /
   ai_mark_candidates_chance_maybe. Returns the number of candidates activated, -1 for a script, 0 when nothing. */
s32 ai_decide_candidates_maybe(s32 range)
{
    s32 thr;
    s32 res;
    s32 n;
    s32 n2;
    s32 m;
    s32 r2;
    s32 flag;

    thr = D_80243930->unk_350;
    res = 0;
    if (D_80243930->unk_144 != 0) {
        AiCandidate *e;
        s32 i;
        s32 cnt;
        s32 (*check)(u8 *);

        cnt = res;
        e = D_80304F28;
        i = res;
        check = ai_candidate_move_flag_20_test;
        for (; i < D_80243930->unk_0AC; i++, e++) {
            if (e->state >= 0 && check(e) != 0) {
                if (e->state > 0) {
                    cnt++;
                }
                e->state = -1;
            }
        }
        D_80243930->unk_0B0 -= cnt;
    }
    if (D_80243930->unk_0C0 >= 0x1A && D_80243930->unk_09C < 0
        && D_80243930->unk_098 == 0) {
        s32 t;
        s32 v;

        t = (rand() & 7) + 4;
        v = D_80243930->unk_2A0 - t;
        D_80243930->unk_09C = v;
        if (v < 4) {
            D_80243930->unk_09C = 3;
        }
    }
    if (D_80243930->unk_09C > 0) {
        return 0;
    }
    if (D_80243930->unk_0E4 != 0 || D_80243930->unk_0EC != 0
        || (D_80243930->unk_0C0 >= 0x1A && (rand() & 0xFFF) >= D_80243930->unk_386 / 2)
        || ((u32)(D_80243930->unk_0C4 - 1) < 0x13 && (rand() & 0xFFF) >= D_80243930->unk_386)) {
        range = -1;
    }
    if ((rand() & 0xFFF) < D_80243930->unk_388 && D_8024392C->in_air != 0
        && FIELD(D_80243930, u16, 0x334) != 0x4C02) {
        u8 *mv;
        s32 lo;
        s32 hi;
        s32 f;

        mv = ((u8 *)D_8024392C->move);
        hi = mv[0x1A];
        lo = mv[0x19];
        f = D_8024392C->anim_frame;
        if (f >= lo + ((hi - lo) >> 1) && hi >= f && D_80243934->opp_angle_diff < 0x4001
            && D_80243930->unk_020 == 2) {
            D_80243930->unk_094 = -1;
        }
    }
    if (fighter_move_id_is_3b((Player *)D_8024392C) != 0 && D_80243930->unk_020 < 3
        && (rand() & 0xFFF) < D_80243930->unk_360) {
        D_80243930->unk_094 -= 2;
    }
    flag = 0;
    if ((D_80243930->unk_334 & 0x605) || D_8024392C->in_air != 0
        || D_8024392C->unk_11E != 0 || D_80243930->unk_2A0 < 10) {
        flag = 1;
    }
    if (flag) {
        thr = 0;
        D_80243930->unk_0EC = 0;
    }

    if (D_80243930->unk_29C != 0 && D_80243930->unk_0C8 == 0) {
        r2 = range;
        n = 0;
        if (D_80243930->unk_07C == 0) {
            s32 v;

            if ((rand() & 0xFFF) >= D_80243930->unk_386) {
                r2 = -1;
            }
            if (D_80243934->opp_angle_diff >= 0x4001 && (rand() & 7) == 0) {
                s32 k;

                AI_MARK_8013B9E4(ai_candidate_move_attr_20000_test, k);
                n = k;
                D_80243930->unk_0B0 += n;
                if (n > 0) {
                    goto done;
                }
            }
            if (r2 >= 0) {
                goto done;
            }
            v = rand() & 0xFFF;
            if (v < 0x334) {
                AI_MARK_8013B9E4(ai_candidate_first_cancel_cond_38_test, res);
                n = res;
                D_80243930->unk_0B0 += n;
            } else if (v < 0x3AF) {
                ai_side_script_start(rand() & 1);
                n = -1;
            } else if (v < 0x6E2) {
                AI_MARK_8013B9E4(ai_candidate_move_id_51f_or_flag_test, res);
                n = res;
                D_80243930->unk_0B0 += n;
            } else if (v < 0x75D && !(D_80243930->unk_328 & 1)) {
                AI_MARK_8013B9E4(ai_candidate_move_attr_1_active_zero_test, res);
                n = res;
                D_80243930->unk_0B0 += n;
            } else if (v < 0x829) {
                AI_MARK_8013B9E4(ai_candidate_cancel_8002_test, res);
                n = res;
                D_80243930->unk_0B0 += n;
            } else if ((u32)(D_80243930->unk_020 - 2) < 2 && v < 0x9C3) {
                ai_script_8013B9E4((u16 *)D_8001F70A);
                n = -1;
            } else {
                AI_MARK_8013B9E4(ai_candidate_move_id_10f_51f_or_flag_test, res);
                n = res;
                D_80243930->unk_0B0 += n;
            }
        }
    done:
        res = n;
        if (res >= 0) {
            goto out;
        }
        return -1;
    }

    if (FIELD(D_80243930, u16, 0x334) == 0x4C02 && (rand() & 0xFFF) < D_80243930->unk_37C
        && !(D_80243930->unk_334 & 2)) {
        s32 k;

        n2 = 0;
        k = D_80243930->unk_020;
        if (k >= 3) {
            if (D_80243930->unk_034 >= 0x33 || (rand() & 7) != 0) {
                s32 c1;

                AI_MARKL_8013B9E4(ai_candidate_cancel_8001_test, c1);
                n2 = c1;
                D_80243930->unk_0B0 += n2;
                if (n2 > 0) {
                    D_80243930->unk_050 = 2;
                    D_80243930->unk_04C = 0xFA;
                    D_80243930->unk_05C = 0x136;
                }
            } else {
                s32 c2;

                AI_MARKL_8013B9E4(ai_candidate_move_flag_10000_active_zero_test, c2);
                n2 = c2;
                D_80243930->unk_0B0 += n2;
            }
        } else if (k >= 2) {
            if (rand() & 0xF) {
                s32 c3;

                AI_MARKL_8013B9E4(ai_candidate_move_flag_10000_active_zero_test, c3);
                n2 = c3;
                D_80243930->unk_0B0 += n2;
            } else {
                s32 c4;

                AI_MARKL_8013B9E4(ai_candidate_cancel_8001_test, c4);
                n2 = c4;
                D_80243930->unk_0B0 += n2;
            }
        }
        res = n2;
        if (D_80243930->unk_020 < 4) {
            if (D_80243930->unk_2C4 != 0) {
                goto out;
            }
            if ((rand() & 0xFFF) >= D_80243930->unk_386) {
                D_80243930->unk_094 = -1;
                if (D_8024392C->in_air == 0 && (rand() & 0x3F) < 0x20
                    && D_80243930->unk_0BC == 0) {
                    AI_MARK_8013B9E4(ai_candidate_table_mask_except_412_test_maybe, m);
                } else {
                    AI_MARK_8013B9E4(ai_candidate_table_mask_test_maybe, m);
                }
                n2 += m;
                D_80243930->unk_0B0 += m;
            }
            res = n2;
        }
        goto out;
    }

    if (D_80243930->unk_068 >= 0) {
        AI_MARK_8013B9E4(ai_candidate_active_flags_test_maybe, res);
        D_80243930->unk_0B0 += res;
        if (res > 0) {
            D_80243930->unk_068 = -1;
        }
        goto out;
    }
    if (D_80243930->unk_2A8 != 0) {
        if (D_80243930->unk_0E4 != 0 || (rand() & 0xFFF) < D_80243930->unk_360) {
            goto call;
        }
        if (range > 0) {
            goto out;
        }
        if (D_80243930->unk_334 & 1) {
            AI_MARK_8013B9E4(ai_candidate_mask_or_attr_test_maybe, res);
            D_80243930->unk_0B0 += res;
        } else {
            AI_MARK_8013B9E4(ai_candidate_hit_test_maybe, res);
            D_80243930->unk_0B0 += res;
        }
        goto out;
    }
    if ((D_80243930->unk_2A4 != 0 || D_80243930->unk_2B4 != 0)
        && D_80243930->unk_0C8 == 0) {
        if (D_80243930->unk_0E4 != 0 || (rand() & 0xFFF) < D_80243930->unk_360) {
        call:
            res = ai_mark_candidates_by_range_maybe();
            goto out;
        }
        if (range > 0) {
            goto out;
        }
        if (D_80243930->unk_334 & 1) {
            AI_MARK_8013B9E4(ai_candidate_mask_or_attr_test_maybe, res);
            D_80243930->unk_0B0 += res;
        } else {
            AI_MARK_8013B9E4(ai_candidate_hit_test_maybe, res);
            D_80243930->unk_0B0 += res;
        }
        goto out;
    }
    if (range > 0) {
        if (D_80243930->unk_020 >= 3) {
            return 0;
        }
        if ((rand() & 0xFFF) >= 4) {
            return 0;
        }
        if (D_80243930->unk_328 & 1) {
            return 0;
        }
        AI_MARK_8013B9E4(ai_candidate_move_attr_1_active_zero_test, res);
        D_80243930->unk_0B0 += res;
        if (res > 0) {
            return res;
        }
        return 0;
    }
    if (D_80243930->unk_064 >= 0) {
        AI_MARK_8013B9E4(ai_candidate_move_attr_80000_ground_test, res);
        D_80243930->unk_064 = -1;
        D_80243930->unk_0B0 += res;
        goto out;
    }
    if (D_80243930->unk_0EC != 0 || (rand() & 0xFFF) < thr) {
        res = ai_mark_candidates_chance_maybe();
        if (res != 0) {
            goto out;
        }
    }
    {
        u8 *tbl;
        s32 ok;

        tbl = ((StrSet_8013B9E4 *)D_8001F824)[port_table_base(D_80243934->table)].strings;
        if (D_80243930->unk_060 < 0 && tbl != NULL && D_80243930->unk_07C == 0
            && !(D_80243930->unk_328 & 1) && D_80243934->move_no != *(s16 *)(tbl + 2)
            && D_80243934->opp_angle_diff < 0x2001 && D_80243934->in_air == 0
            && D_80243930->unk_020 < 3) {
            if (D_80243930->unk_29C != 0) {
                ok = 0;
            } else {
                s32 v;

                v = rand() & 0xFFF;
                if (*(s16 *)tbl < v) {
                    s32 w;

                    tbl += 8;
                    do {
                        w = *(s16 *)tbl;
                        if (w < 0) {
                            goto none;
                        }
                        tbl += 8;
                    } while (w < v);
                    tbl -= 8;
                }
                if (ai_move_reachable(*(s16 *)(tbl + 2)) == 0) {
                    goto none;
                }
                ai_script_8013B9E4(*(u16 **)(tbl + 4) + 1);
                D_80243930->unk_14C = 1;
                D_80243930->unk_060 = (rand() & 0xF) + 0x1C;
                ok = 1;
            }
        } else {
        none:
            ok = 0;
        }
        if (ok) {
            return -1;
        }
    }
    if (D_80243930->unk_020 < 3 && (rand() & 0x3F) < 10 && D_80243934->in_air == 0
        && !(D_80243930->unk_328 & 1)) {
        AI_MARK_8013B9E4(ai_candidate_move_attr_1_active_zero_test, res);
        D_80243930->unk_0B0 += res;
        goto out;
    }
    if ((rand() & 0x3F) < 0x20) {
        if (rand() & 1) {
            AI_MARK_8013B9E4(ai_candidate_cancel_8001_or_attr_test, res);
            D_80243930->unk_0B0 += res;
        } else {
            AI_MARK_8013B9E4(ai_candidate_table_mask_test_maybe, res);
            D_80243930->unk_0B0 += res;
        }
        goto out;
    }
    if (D_80243930->unk_064 < 0 && D_80243930->unk_068 < 0
        && !(D_80243930->unk_328 & 1) && D_80243934->in_air == 0
        && (rand() & 0xFFF) < 0x198) {
        AI_MARK_8013B9E4(ai_candidate_move_attr_1_active_zero_test, res);
        D_80243930->unk_0B0 += res;
        if (res > 0) {
            D_80243930->unk_064 = 0x12;
            D_80243930->unk_094 = -1;
            goto out;
        }
    }
    if ((rand() & 0xFFF) < D_80243930->unk_358) {
        AI_MARK_8013B9E4(ai_candidate_kind_exclude_test_maybe, res);
    } else if ((rand() & 0xFFF) < D_80243930->unk_35A) {
        AI_MARK_8013B9E4(ai_candidate_damage_early_test_maybe, res);
    } else if ((D_80243930->unk_334 & 1) && (rand() & 0xFFF) >= D_80243930->unk_386) {
        AI_MARK_8013B9E4(ai_candidate_mask_or_attr_test_maybe, res);
    } else if ((rand() & 0x3F) < 10) {
        AI_MARK_8013B9E4(ai_candidate_cancel_bits_test_maybe, res);
    } else {
        if (D_80243934->in_air == 0 && D_80243930->unk_068 < 0
            && ai_rand_8013B9E4(0x1000) < 0x200) {
            AI_MARK_8013B9E4(ai_candidate_air_flags_test_maybe, res);
            D_80243930->unk_0B0 += res;
            if (res > 0) {
                D_80243930->unk_068 = 4;
                D_80243930->unk_068 = ai_rand_8013B9E4(4) + ai_rand_8013B9E4(4) + ai_rand_8013B9E4(4) + 1;
                goto last;
            }
        }
        if (ai_rand_8013B9E4(0x1000) < 10) {
            AI_MARK_8013B9E4(ai_candidate_no_active_next_not_in_pair_test, res);
        } else {
            AI_MARK_8013B9E4(ai_candidate_hit_test_maybe, res);
        }
    }
    D_80243930->unk_0B0 += res;
last:
    AI_MARK_8013B9E4(ai_candidate_cancel_8001_or_attr_test, m);
    res += m;
    D_80243930->unk_0B0 += m;
out:
    return res;
}

#undef AI_MARK_8013B9E4
#undef AI_MARKL_8013B9E4

s32 rand(void);
s32 ai_decide_candidates_maybe(s32);
s32 ai_candidate_move_flag_200_test(AiCandidate *arg0);
s32 ai_candidate_cancel_flags_test(AiCandidate *arg0);
s32 ai_pick_candidate_delayed_maybe(void);
extern u16 D_80243522_v ALIAS("D_80243522");
extern AiState *ai_state_8013D66C ALIAS("D_80243930");

#define CMD_FLAGS(c) (((c)->type & 0x4000) || ((c)->kind & 0x2000))

s32 ai_attack_commit_maybe(void)
{
    s32 r;
    s32 r1;
    u32 r2;
    u32 r3;
    s32 m;
    s32 sel;
    s32 k;
    s32 f;
    Move *mv;
    Cancel *c;
    s32 off;
    s32 off2;

    if (D_80243930->unk_074 > 0) {
        D_80243930->unk_074--;
        AS(u16, D_80243930->input) = D_80243930->input_prev & 0x3C00;
        return 1;
    }
    if (D_80243930->unk_064 >= 5) {
        AS(u16, D_80243930->input) = D_80243930->input_prev & 0x3C00;
        return 1;
    }
    if (D_80243930->unk_020 < 4 && D_80243930->unk_2C4 == 0 && D_80243930->unk_258 < D_80243930->unk_25C) {
        if (D_80243930->unk_020 < 3) {
            goto near;
        }
        m = 0xC;
        r1 = (rand() + D_80243928) & 0x7FFF;
        D_80243928 = D_80243928 * 5 + 3;
        if ((r1 * m) >> 15 == 0) {
            goto near;
        }
    }
fail:
    return 0;
near:
    if (D_80243930->unk_020 >= 2) {
        r2 = (rand() + D_80243928) & 0x7FFF;
        D_80243928 = D_80243928 * 5 + 3;
        if (r2 >> 12 == 0) {
            goto fail;
        }
    }
    if (D_80243930->unk_050 != 0) {
        if (D_80243930->unk_09C > 0 || (D_80243930->unk_2A4 != 0 && D_80243930->unk_024 < 4)) {
            AS(u16, D_80243930->input) = 0x800;
            return 1;
        }
        if (D_80243930->unk_334 & 4) {
            r3 = (rand() + D_80243928) & 0x7FFF;
            D_80243928 = D_80243928 * 5 + 3;
            if ((s32)(r3 >> 3) < 0x100) {
                goto fail;
            }
        }
    }
    k = ai_decide_candidates_maybe(D_80243930->unk_094);
    if (k == 0 && D_80243930->unk_024 >= 3 && D_80243934->unk_14A == 0
        && D_80243934->unk_3D4 / 10 >= D_80243934->life
        && (rand() & 3) == 0 && (rand() & 0xFFF) < D_80243930->unk_360) {
        {
            s32 (*test)(AiCandidate *);
            s32 i;
            s32 cnt;
            AiCandidate *e;

            cnt = 0;
            e = D_80304F28;
            i = cnt;
            test = ai_candidate_move_flag_200_test;
            for (; i < D_80243930->unk_0AC; i++, e++) {
                if (e->state == 0 && test(e) != 0) {
                    e->state = 1;
                    cnt++;
                }
            }
            k = cnt;
        }
        D_80243930->unk_0B0 += k;
    }
    if (k < 0) {
        D_80243930->unk_05C = 0x28;
        D_80243930->unk_050 = 0;
        D_80243930->unk_04C = 0;
        D_80243930->unk_06C = -1;
        return 1;
    }
    if (D_80243930->unk_3D8 != 1) {
        s32 (*test)(u8 *);
        s32 i;
        s32 cnt;
        AiCandidate *e;

        e = D_80304F28;
        i = 0;
        cnt = i;
        test = ai_candidate_cancel_flags_test;
        for (; i < D_80243930->unk_0AC; i++, e++) {
            if (e->state >= 0 && test(e) != 0) {
                if (e->state > 0) {
                    cnt++;
                }
                e->state = -1;
            }
        }
        D_80243930->unk_0B0 -= cnt;
    }
    sel = ai_pick_candidate_delayed_maybe();
    if (sel < 0) {
        goto fail;
    }
    D_80243930->unk_05C = 0x28;
    D_80243930->unk_06C = -1;
    D_80243930->unk_050 = 0;
    D_80243930->unk_04C = 0;
    mv = ((AiCandidate *)(sel * 12 + (u32)D_80304F28))->move;
    if (D_80243522_v == 0 && (AS(s32, mv->flags) & 0x20)) {
        D_80243930->unk_12C = 1;
    } else if ((D_80243930->unk_328 & 0x80000) && (rand() & 0x3F) < 0x20) {
        D_80243930->unk_14C = 1;
    } else if (AS(s32, mv->attrs) & 0x80000) {
        off = sel * 12;
        c = ((AiCandidate *)(off + (u32)D_80304F28))->cancel;
        f = CMD_FLAGS(c);
        if (!f) {
            D_80243930->unk_14C = 1;
        } else if (AS(s32, mv->attrs) & 0x80000) {
            off2 = sel * 12;
            c = ((AiCandidate *)(off2 + (u32)D_80304F28))->cancel;
            f = CMD_FLAGS(c);
            if (f && D_80243930->unk_3D8 != 0 && (rand() & 0x3F) < 0x30) {
                D_80243930->unk_14C = 1;
            }
        }
    }
    r = 0;
    if (ai_state_8013D66C->unk_08C != 0) {
        r = FIELD(ai_state_8013D66C->unk_08C, u16, 4);
    }
    if (r == 0x2021 || r == 0x2829) {
        D_80243930->unk_074 = 0xC;
    }
    if (mv->active_start != 0 || (AS(s32, mv->attrs) & 0x80000)) {
        D_80243930->unk_090 = mv;
    }
    return 1;
}

#undef CMD_FLAGS
#undef ST

s32 rand(void);
s32 cancel_cond_test(u8 *c, Player *a, Player *b);
s32 hit_cond_test(Player *a, s32 arg1, s32 arg2);
s32 ai_set_command(u16 id, Move *move);

s32 ai_chain_choose_maybe(void)
{
    Cancel *list[4];
    Cancel **pick;
    Cancel *e;
    Player *self;
    Move *mv;
    Move *mv2;
    AiState *st;
    s32 n;
    s32 i;
    s32 k;
    s32 w;
    s32 next;
    s32 hit;
    s32 ok;
    s32 res;
    s32 cnt;
    s32 seed;
    s32 r;
    s32 off;
    s32 idx;
    Cancel *el;

    n = 0;
    if (D_80243930->unk_12C <= 0) {
        return n;
    }
    for (i = 0; i < D_80243930->unk_130; i++) {
        off = i * 4;
        e = D_80243930->unk_134[i];
        self = (u8 *)D_80243934;
        hit = 0;
        if (self->anim_frame < e->frame_min || e->frame_max < self->anim_frame) {
            goto check;
        }
        if (!hit_cond_test((Player *)self, D_8024392C, e->key_test)) {
            goto check;
        }
        ok = 1;
        switch (e->next) {
        case 0xEDC:
            ok = 0;
            if (D_80243522[0] == 0 || D_80243934->table != 4) {
                ok = 1;
            }
            break;
        case 0x1252:
            if (D_80243934->table == 4) {
                ok = (rand() & 0x70) != 0;
            }
            break;
        case 0x1235:
        case 0x1243:
            if (D_80243934->table != 0 && D_80243934->table != 0xD) {
                break;
            }
            goto roll;
        case 0x3B9:
            if (D_80243934->table != 0) {
                break;
            }
        roll:
            ok = (rand() & 0x70) == 0;
            break;
        case 0x1236:
        case 0x1245:
            if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                goto refuse;
            }
            break;
        case 0x4C7:
        refuse:
            res = 0;
            goto test;
        }
        res = ok;
        test:
        if (res && cancel_cond_test((u8 *)e, (Player *)self, (Player *)D_8024392C)) {
            hit = 1;
        }
    check:
        if (hit) {
            list[n] = e;
            n++;
        }
    }
    if (n <= 0 || D_80243934->opp_angle_diff >= 0x2000) {
        st = (u8 *)D_80243930;
        goto fail;
    }
    if ((rand() & 0xFFF) >= D_80243930->unk_370) {
        AS(u16, D_80243930->input) = D_80243930->input_prev & 0x3C00;
        return 1;
    }
    w = (rand() + D_80243928) & 0x7FFF;
    next = D_80243928 * 5;
    k = (n * w) >> 15;
    {
#ifdef PORT_PS1
        u32 row = *(u32 *)(D_80243934->slot * 4 + (u32)D_80243920);
        mv = (u8 *)moves_ps1_dir_get((void *)row, list[k]->next);
#else
        u32 row = *(u32 *)(D_80243934->slot * 4 + (u32)D_80243920);
        mv = *(u8 **)(list[k]->next * 4 + row);
#endif
    }
    next += 3;
    D_80243928 = next;
    if (mv->active_start != 0) {
        st = (u8 *)D_80243930;
        cnt = st->unk_12C + 1;
        st->unk_12C = cnt;
        if (st->unk_36E < cnt || st->unk_2A0 < mv->active_start) {
        fail:
            st->unk_12C = 0;
            st->unk_130 = 0;
            st->unk_144 = 1;
            return 0;
        }
    }
    pick = &list[k];
#ifdef PORT_PS1
    idx = D_80243934->slot;
    ai_set_command((*pick)->type, moves_ps1_get(idx, (*pick)->next));
    idx = D_80243934->slot;
    mv2 = (u8 *)moves_ps1_get(idx, (*pick)->next);
#else
    idx = D_80243934->slot;
    ai_set_command((*pick)->type, *(u8 **)((*pick)->next * 4 + *(u32 *)(idx * 4 + (u32)D_80243920)));
    idx = D_80243934->slot;
    mv2 = *(u8 **)((*pick)->next * 4 + *(u32 *)(idx * 4 + (u32)D_80243920));
#endif
    if (mv2->id_flags & 0x400000) {
        D_80243930->unk_0FC = D_80243930->unk_0FC + 1;
    }
    if (mv2->active_start != 0) {
        u8 *p;
        s32 v;
        AiState *ai;
        s32 r = rand();
        ai = (u8 *)D_80243930;
        p = (u8 *)ai + ((r & 3) + 1) * 2;
        v = ai->unk_344 + FIELD(p, s16, 0x344);
        ai->unk_064 = -1;
        ai->unk_094 = v;
        if (ai->unk_068 > 0) {
            ai->unk_068 = -1;
        }
        D_80243930->unk_050 = 0;
        D_80243930->unk_04C = 0;
        D_80243930->unk_05C = 0x28;
        D_80243930->unk_06C = -1;
    }
    return 1;
}

s32 hit_cond_test(Player *a, s32 arg1, s32 arg2);
s32 rand(void);
s32 cancel_cond_test(u8 *c, Player *a, Player *b);
s32 ai_set_command(u16 id, Move *move);

typedef struct {
    u8 pad[0x344];
    s16 prm[8];
} AiList_8013E160;

s32 ai_cancel_list_play_maybe(void)
{
    Cancel *buf[48];
    Cancel **pp;
    Cancel *c;
    Move *mv;
    AiState *st;
    Move *p;
    Player *self;
    s32 n;
    s32 i;
    s32 k;
    s32 r;
    s32 v;
    s32 found;
    s32 keep;
    s32 ok;
    s32 res;
    s32 next;
    Cancel *rc;

    n = 0;
    if (D_80243930->unk_14C <= 0) {
        return n;
    }
    for (i = 0; i < D_80243930->unk_150; i++) {
        self = (Player *)D_80243934;
        c = D_80243930->unk_154[i];
        found = 0;
        if (self->anim_frame >= c->frame_min && c->frame_max >= self->anim_frame
            && hit_cond_test(self, D_8024392C, c->key_test)) {
            ok = 1;
            switch (c->next) {
            case 0xEDC:
                ok = 0;
                if (D_80243522[0] == 0 || D_80243934->table != 4) {
                    ok = 1;
                }
                break;
            case 0x1252:
                if (D_80243934->table == 4) {
                    ok = (rand() & 0x70) != 0;
                }
                break;
            case 0x1235:
            case 0x1243:
                if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                    ok = (rand() & 0x70) == 0;
                }
                break;
            case 0x3B9:
                if (D_80243934->table == 0) {
                    ok = (rand() & 0x70) == 0;
                }
                break;
            case 0x1236:
            case 0x1245:
                if (D_80243934->table == 0 || D_80243934->table == 0xD) {
                    goto zero;
                }
                break;
            case 0x4C7:
            zero:
                res = 0;
                goto test;
            }
            res = ok;
        test:
            if (res && cancel_cond_test((u8 *)c, self, (Player *)D_8024392C)) {
                found = 1;
            }
        }
        if (found && (D_80243930->unk_3D4 != 0 || !(c->type & 0x4000))) {
            buf[n++] = D_80243930->unk_154[i];
        }
    }
    if (n <= 0 || D_80243934->opp_angle_diff >= 0x2000) {
        D_80243930->unk_14C = 0;
        D_80243930->unk_150 = 0;
        return 0;
    }
    k = (n * ((rand() + D_80243928) & 0x7FFF)) >> 15;
    next = D_80243928 * 5;
#ifdef PORT_PS1
    mv = (u8 *)moves_ps1_get(D_80243934->slot, buf[k]->next);
#else
    mv = ((Move ***)D_80243920)[D_80243934->slot][buf[k]->next];
#endif
    D_80243928 = next + 3;
    if (mv->id_flags & 0x200000) {
        D_80243930->unk_14C++;
    }
    if (mv->active_start != 0) {
        if (D_80243930->unk_2A0 >= mv->active_start && D_80243930->unk_14C <= D_80243930->unk_372
            && D_80243930->unk_258 < D_80243930->unk_25C) {
            keep = 0;
            if (!((rand() & 0xFFF) < D_80243930->unk_386) && (rand() & 0x1F) != 0) {
                if ((D_80243930->unk_020 < 2 && D_80243930->unk_084 >= 0)
                    || D_80243930->unk_020 >= 4
                    || ((D_80243930->unk_334 & 4) && D_8024392C->in_air == 0
                        && !(mv->id_flags & 0x10000) && FIELD(mv, u16, 4) != 0x10F && FIELD(mv, u16, 4) != 0x51F)
                    || D_80243934->opp_angle_diff > 0x3800) {
                    keep = 1;
                }
            }
            if (!keep) {
                goto go;
            }
        }
        D_80243930->unk_14C = 0;
        D_80243930->unk_150 = 0;
        AS(u16, D_80243930->input) = D_80243930->input_prev & 0x3C00;
        return 1;
    }
go:
    if (!(mv->attrs & 0x80000) && !((rand() & 0xFFF) < D_80243930->unk_374)) {
        D_80243930->unk_14C = 0;
        D_80243930->unk_150 = 0;
    }
    pp = &buf[k];
    ai_set_command((*pp)->type, mv);
    rc = *pp;
#ifdef PORT_PS1
    p = (Move *)moves_ps1_get(D_80243934->slot, rc->next);
#else
    p = ((Move ***)D_80243920)[D_80243934->slot][rc->next];
#endif
    if (p->id_flags & 0x400000) {
        D_80243930->unk_0FC = D_80243930->unk_0FC + 1;
    }
    if (p->active_start != 0) {
        r = rand();
        st = (u8 *)D_80243930;
        v = ((AiList_8013E160 *)st)->prm[0] + ((AiList_8013E160 *)st)->prm[(r & 3) + 1];
        st->unk_064 = -1;
        st->unk_094 = v;
        if (st->unk_068 > 0) {
            st->unk_068 = -1;
        }
        D_80243930->unk_050 = 0;
        D_80243930->unk_04C = 0;
        D_80243930->unk_05C = 0x28;
        D_80243930->unk_06C = -1;
    }
    return 1;
}

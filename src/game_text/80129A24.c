/* Arcade program, 80129A24 to 8012D000: arcade match flow, continue and join, name entry, bookkeeping pages of the
   test mode. */
#include "common.h"

void scene_set_via_logo(s8 arg0)
{
    u8 old;

    old = *(u8 *)D_8024356A;
    D_802430B1 = arg0;
    *(s16 *)D_8024356A = 1;
    D_80243580[0] = 0;
    D_802430B2[0] = old;
}

s32 arcade_exit_route_test_maybe(void)
{
    if ((*D_802430B5 == 0) || (*D_802430B5 == 2)) {
        return 1;
    }
    return 0;
}

void copyright_flag_toggle_maybe(void)
{
    *D_802430B5 = (*D_802430B5 + 2) & 2;
}

s32 credit_port_changed_test();
s32 credit_use(s32 a);
void sound_start_play(void);
s32 sound_entry_play(s32);
s32 text_glyph_draw(char *, s32, s32, s32, s32);

typedef struct {
    u8 pad[0x14];
    u16 continues;
} ContinueBlock;

/* CONTINUE screen of player n: start + credit continues (returns 1 or 2), buttons speed the timer up, 0 = time out
   (returns -1); draws the remaining seconds and plays the countdown voice */
s32 continue_countdown(s32 n)
{
    if (credit_port_changed_test(n) != 0) {
        state_timer_maybe = 900;
    }
    if ((*(s32 *)((n << 2) + (u32)pad_pressed) & 0x8000) && credit_use(n) != 0) {
        ((ContinueBlock *)D_802FE218)->continues++;
        (&human_players_maybe)[n] = 1;
        (&D_80243528)[n]++;
        sound_start_play();
        if (*(u16 *)D_802434BC == 0) {
            (&sel_chosen)[n] = 1;
            return 1;
        }
        (&sel_chosen)[n] = 0;
        return 2;
    }
    if ((pad_pressed[0] | D_80243544[0]) & 0x3E0) {
        if (state_timer_maybe < 100) {
            state_timer_maybe = 0;
        } else {
            state_timer_maybe -= 100;
        }
    }
    if (state_timer_maybe == 0) {
        *(s16 *)((n << 1) + (u32)&D_80243528) = 0;
        return -1;
    }
    if (state_timer_maybe > 0) {
        state_timer_maybe--;
    }
    D_8024387A = (state_timer_maybe + 100) / 100;
    D_8024387C[0] = (state_timer_maybe + 100) % 100;
    if (D_8024387A < 9) {
        if (D_8024387A == 0) {
            if ((u16)D_8024387C[0] == 99) {
                sound_entry_play(0x1017);
            }
        } else if ((u16)D_8024387C[0] == 99) {
            sound_entry_play(D_8024387A + 0x1004);
        }
    }
    text_glyph_draw(D_8001ECD8, 0x46, 0x104, 0, D_8024387A);
    return 0;
}

s32 credit_port_changed_test();
extern s16 T_c8[] ALIAS("D_802434C8");
extern u16 T_40[] ALIAS("pad_pressed");
extern s16 T_28[] ALIAS("D_80243528");
extern s32 T_b0[] ALIAS("D_802434B0");

s32 player_join_timer_step(s32 a0)
{
    u16 *p;
    u16 v;
    u32 o;

    p = (u16 *)(a0 * 2 + (u32)T_c8);
    if (*p != 0) {
        if (credit_port_changed_test(a0) != 0)
            *p = 0x384;
        v = *p;
        *p = v - 1;
        {
            u32 q = a0 * 4;
            if (*(s32 *)(q + (u32)T_40) & 0x3E0) {
                if ((u16)(v - 1) < 0x64)
                    *p = 0;
                else
                    *p = v - 0x65;
            }
        }
        o = a0 * 2;
        if (*(u16 *)(o + (u32)T_c8) == 0) {
            *(s16 *)(o + (u32)T_28) = 0;
            {
                u32 q;
                q = a0 * 4;
                *(s32 *)(q + (u32)T_b0) = 0;
            }
            if (a0 == 0) {
                D_802434D0 = 7;
                D_802434D2 = 0;
            } else {
                D_802434D4 = 9;
                D_802434D6 = 0;
            }
        }
    }
}

void continue_countdown_init(void)
{
    state_timer_maybe = 0x382;
    D_8024387A = 9;
    *D_8024387C = 0;
}

s32 player_join_timer_seconds_get(s32 arg0)
{
    return ((*(u16 *)((arg0 << 1) + (s32)&D_802434C8)) + 0x63) / 100;
}

void player_join_timer_start(s32 arg0)
{
    s32 k;

    k = arg0 << 1;
    *(s16 *)(k + (u32) &human_players_maybe) = 0;
    *(s16 *)(k + (u32) &sel_chosen) = 0;
    *(s16 *)(k + (u32) &D_802434C8) = 0x382;
}

void player_join_timers_clear(void)
{
    s32 i;
    s16 *a;
    s16 *b;

    i = 0;
    a = &D_80243528;
    b = &D_802434C8;
    do {
        if (*(u16 *)b != 0) {
            *b = 0;
            *a = 0;
        }
        a++;
        i++;
        b++;
    } while (i < 2);
}

u8 select_slot_state(u8 chr, u8 mode, u8 def);
s32 random_bag_draw(s32 refill, s32 last);

/* At arcade start, copies the stage's fighters and costumes (D_803A61D0[D_802FE218+0x2C]) for human players and
   changes a costume that clashes with the other side; then sets the stage and the next state */
void fix_costume_clash(GameMode *m)
{
    u32 sel;
    u8 *tab;
    u8 i;
    s32 other;
    u8 j;
    u8 k;
    u8 mode;
    s32 v;
    s32 *a;
    s32 *b;
    s32 o8;

    mode = m->players;
    if (mode == 1) {
        i = 0;
        other = 1;
        sel = (u32)char_select;
        /* tab is set inside the index; both masked terms are always 0 */
        (&D_802434CC)[m->unk_25 + (0 & (s32)(tab = D_803A61D0)) + ((((s32)sel) << 9) & 0xFF)] = mode;
        do {
            if (*(s32 *)((i << 2) + sel + 0x70) == 1) {
                {
                    s32 *d = (s32 *)((i << 3) + sel);
                    d[0] = tab[m->stage_index * 5 + 0];
                    d[4] = tab[m->stage_index * 5 + 2];
                    d[1] = tab[m->stage_index * 5 + 1];
                    j = 0;
                    d[5] = tab[m->stage_index * 5 + 3];
#ifdef PORT_PS1
                    if (port_one) {
                        d[1] = d[0];
                        d[5] = d[4];
                    }
#endif
                }
                o8 = (u8)other << 3;
            jloop:
                k = 0;
                b = (s32 *)((j << 2) + o8 + sel);
            kloop:
                a = (s32 *)((k << 2) + (i << 3) + sel);
                if (b[0 + ((((s32)b) << 8) & 0xFF)] == a[0] && b[4] == a[4]) {
                    /* called with two arguments: the third parameter (def) is whatever is in a2, here 'other' */
                    a[4] = ((u8 (*)(u8, u8))select_slot_state)(a[0], a[4]);
                }
                k++;
                if (k < 2) goto kloop;
                j++;
                if (j < 2) goto jloop;
            }
            i++;
            other--;
        } while (i < 2);
        stage_id = D_803A61D0[m->stage_index * 5 + 4];
    }
    if (m->players < 2) {
        if (m->stage_index == 7) {
            m->unk_26 = 0;
        } else {
            m->unk_26 = D_80243588[0];
        }
        return;
    }
    m->unk_26 = D_8024358A[0];
#ifdef PORT_PS1
    if (port_vs && port_stage != PORT_STAGE_ANY) {
        stage_id = port_stage;
        return;
    }
#endif
    do {
        v = random_bag_draw(0, -1);
        stage_id = v;
    } while (m->mode == 1 && (u16)v == 9);
}

void set_record(s32 i, s32 b6, s32 b7, s32 b8, s32 b9, s32 w4, s32 value);
s32 ranking_wins_insert_pending(s32 who, s32 a, s32 b, s32 score, s32 c);
void best_time_update(void);
void credit_rec_a_inc(s32 n);
void credit_flags_clear(void);
void eep_record0_save_set(void);
void h8_slots_send_mode(s32);
void credit_flags_join_end(void);
void credit_rec_win_loss_inc(s32 a, s32 b);
void credit_rec_pair_d_inc(s32 n, s32 m);
void credit_flags_solo_set_maybe(void);
void name_entry_arm(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void player_join_timer_start(s32 arg0);
void win_streak_update(s32 arg0);

typedef struct {
    u16 a;
    u16 b;
} PairU16_8012A160;

typedef struct {
    u8 pad0[0x22];
    u8 mode;        /* 0x22 */
    u8 pad23;
    u8 x24;         /* 0x24 */
    u8 pad25[2];
    u8 x27;         /* 0x27 */
    u8 winner;      /* 0x28 */
    u8 loser;       /* 0x29 */
    u8 pad2A[2];
    u32 count;      /* 0x2C */
    s32 f30;        /* 0x30 */
    s32 f34;        /* 0x34 */
    s32 f38;        /* 0x38 */
    s32 f3C;        /* 0x3C */
    u8 pad40[4];
    s32 f44;        /* 0x44 */
    s32 f48;        /* 0x48 */
} MatchBlock_8012A160;

/* End of a match (mode 1: winner kept -> records the win with set_record, after 8 wins the ranking with
   ranking_wins_insert_pending, reset; loser side -> continue), mode 2: continue/next screen */
void match_result_update(MatchBlock_8012A160 *m)
{
    PairU16_8012A160 *chr;
    PairU16_8012A160 *cos;
    s32 mode;
    s32 w;
    u32 n;

#ifdef PORT_PS1
    if (port_vs) {              /* the win is counted, then the selection again, without records nor continue */
        n = m->x27 == 3 ? 2 : m->winner;
        if (port_wins[n] < 99)
            port_wins[n]++;
        sel_chosen = 0;
        D_80243562 = 0;
        if (n < 2 && D_80243834[0] == 0)        /* with coins, the winner stays and the loser pays again */
            (&human_players_maybe)[m->loser] = 0;
        sound_stop_all(0);
        D_80243580[0] = 0;
        return;
    }
#endif
    mode = m->mode;
    switch (mode) {
    case 0:
        break;
    case 1:
        if (m->winner == m->x24) {
            chr = (PairU16_8012A160 *)&D_802434D0;
            cos = (PairU16_8012A160 *)D_80243558;
            m->f38 = 0;
            {
                s32 a3c = m->f3C;
                s32 a34 = m->f34;
                m->f3C = a3c + a34;
            }
            set_record(m->count, chr[m->winner].a, cos[m->winner].a, chr[m->winner].b, cos[m->winner].b, m->winner, m->f34);
            n = ++m->count;
            D_8024356C[0] = m->count;
            if (n < 8) {
                D_80243580[0] = 2;
                return;
            }
            {
                s32 wv = m->winner;
                s32 x;
                s32 who;
                who = wv;
                x = wv;
                m->f44 = wv;
                m->f48 = chr[x].a * 4 + cos[x].a;
                if (ranking_wins_insert_pending(who, chr[who].a, chr[who].b, D_802434FA, (&D_802434B0)[who]) == 0) {
                    best_time_update();
                }
            }
            credit_rec_a_inc(chr[m->winner].a);
            credit_rec_a_inc(chr[m->winner].b);
            {
                u32 idx = m->winner << 1;
                D_80243568 = 0;
                *(u16 *)(idx + (u32)&human_players_maybe) = 0;
            }
            D_8024352A = 0;
            D_80243528 = 0;
            D_802434C8 = 0;
            D_802434CA = 0;
            credit_flags_clear();
            eep_record0_save_set();
            h8_slots_send_mode(0);
            *(s16 *)D_8024356A = 8;
            D_80243580[0] = 0;
        } else {
            m->f38 = m->f34;
            *(u16 *)((m->loser << 1) + (u32)&human_players_maybe) = 0;
            (&sel_chosen)[m->loser] = 0;
            chr = (PairU16_8012A160 *)&D_802434D0;
            credit_rec_a_inc(chr[m->loser].a);
            credit_rec_a_inc(chr[m->loser].b);
            D_80243580[0] = 9;
        }
        break;
    case 2:
        credit_flags_join_end();
        m->f30++;
        if (D_80243520 != 0) {
            switch (m->x27) {
            case 1:
            case 2:
                chr = (PairU16_8012A160 *)&D_802434D0;
                credit_rec_win_loss_inc(chr[m->winner].a, chr[m->loser].a);
                credit_rec_win_loss_inc(chr[m->winner].b, chr[m->loser].b);
                credit_rec_a_inc(chr[m->winner].a);
                credit_rec_a_inc(chr[m->winner].b);
                break;
            case 3:
                credit_rec_pair_d_inc(D_802434D0, D_802434D4);
                credit_rec_pair_d_inc(D_802434D2, D_802434D6);
                break;
            }
            credit_flags_clear();
            D_80243580[0] = 0xF;
            return;
        }
        chr = (PairU16_8012A160 *)&D_802434D0;
        credit_rec_win_loss_inc(chr[m->winner].a, chr[m->loser].a);
        credit_rec_win_loss_inc(chr[m->winner].b, chr[m->loser].b);
        if (win_streak_side_maybe[0] != m->winner) {
            credit_flags_solo_set_maybe();
            name_entry_arm(m->loser, chr[m->loser].a, chr[m->loser].b, D_802434FA, (&D_802434B0)[m->loser]);
        }
        player_join_timer_start(m->loser);
        win_streak_update(m->winner);
        D_80243580[0] = mode;
        break;
    }
}

s32 start_press_check(void);
void demo_teams_randomize(void);
void vs_teams_randomize(s32 a);
void vs_pick_random_slots(void);
void fix_costume_clash(GameMode *m);
s32 random_bag_draw(s32 refill, s32 last);
void vs_screen_step_reset(void);
void vs_banner_setup(void);
s32 vs_screen_step(u8 *arg0);
void side_pad_flags_update(void);
void match_load(s32 arg0, s32 arg1);
void player_press_start_flag(s32 player);
void sound_slot_release(s32 arg0);
void sound_slot_play(s32 arg0, s32 arg1);
s32 tag_reload_fighters_step(void);
void round_start(void);
void round_win_marks_blink_reset(void);
void name_entry_update(void);
s32 player_join_with_credit(s32 n);
s32 round_start_step(void);
void match_banner_setup(void);
s16 match_frame(void);
void replay_slot_save(void);
void name_entry_run_pending(void);
void match_result_update();
s32 sound_entry_play(s32);
void continue_countdown_init(void);
s32 continue_countdown(s32 n);
void credit_flags_vs_set(void);
void credit_game_kind_count_inc(s32 arg0);
void name_entry_arm(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void win_streak_reset(u8 arg0);
s32 ranking_wins_insert_pending(s32 who, s32 a, s32 b, s32 score, s32 c);
void sound_slot_stop(s32 arg0, s32 arg1);
void h8_slots_send_state13(void);
s32 text_glyph_draw(char *, s32, s32, s32, s32);
void credit_flags_clear(void);
void eep_record0_save_set(void);
void sound_channels_arm(void);
s32 game_mode_word_08_test_maybe(void);
void h8_slots_send_state3(void);
s32 tag_entrance_flag_get_maybe(void);
void draw_text_scaled(u16 *, s32, s32, s32, s32, s32);
void sound_stop_all(s32 arg0);
s32 arcade_exit_route_test_maybe(void);
void scene_set_via_logo(s8 arg0);
void h8_slots_round_step(void);

/* Arcade/VS match flow state machine (D_80243580[0]): setup, stage draw avoiding a fighter clash, loading, fight,
   continue screen, ranking entry, ending states; returns 1 when the setup state leaves, 0 on state 13, else the
   result of h8_slots_round_step */
s32 arcade_state_step(void)
{
    s32 music[15];
    GameMode *g;
    u8 *p;
    s32 *sel;
    s32 mode;
    s32 a;
    s32 b;
    s32 n;
    u8 id3;
    s32 st;
    s32 x;
    s32 key;

    g = (GameMode *)D_802FE218;
    if (g->mode == 1 && start_press_check() != 0) {
        return 1;
    }
    switch (D_80243580[0]) {
    case 0:
        mode = g->mode;
        if (mode != 1) {
            g->unk_0D = 4;
            g->unk_0E = 1;
            *(s16 *)D_8024356A = 5;
            D_80243580[0] = 0;
            return 1;
        }
        demo_teams_randomize();
        D_802434B0 = 0;
        D_802434B4 = 0;
        D_80243C08[0] = mode;
        D_802434CC = 0;
        D_802434CE = 0;
        human_players_maybe = mode;
        D_80243566 = mode;
        {
            s32 *t = (s32 *)char_select;

            t[0x78 / 4] = 2;
            t[0x7C / 4] = 2;
        }
        D_80243880[0] = 0;
        D_80243580[0] = mode;
    case 1:
        if (g->mode == 0 && g->unk_0A == 0) {
            vs_teams_randomize(human_players_maybe == 0);
            vs_pick_random_slots();
            D_802434B0 = 0;
            D_802434B4 = 0;
        }
        g->unk_0A = 1;
        D_80243580[0] = 2;
    case 2:
        b = 0;
        a = 0;
        {
        s32 *pr2 = (s32 *)char_select;

        pr2[0x74 / 4] = 1;
        pr2[0x70 / 4] = 1;
        if (human_players_maybe != 0) {
            a = 1;
            pr2[0x70 / 4] = 0;
        }
        if (D_80243566 != 0) {
            b = 1;
            pr2[0x74 / 4] = 0;
        }
        }
        g->human_mask = a | (b << 1);
        g->players = a + b;
        fight_human_mask = g->human_mask;
        switch (g->human_mask) {
        case 1:
            g->human_side = 0;
            g->unk_25 = 1;
            break;
        case 2:
            g->human_side = 1;
            goto clear25;
        case 3:
        case 0:
            g->human_side = 0;
        clear25:
            g->unk_25 = 0;
            break;
        }
        g->result = 0;
        g->winner = 0;
        g->loser = 0;
        g->unk_34 = g->unk_38;
        id3 = 3;
        fix_costume_clash(g);
        sel = (s32 *)char_select;
        if ((sel[0] == 3 && (sel[1] == 0x1A || sel[1] == 0xF))
            || (sel[0] == 0x1A && (sel[1] == 3 || sel[1] == 0xF))
            || (sel[0] == 0xF && (sel[1] == 3 || sel[1] == 0x1A))) {
            goto reroll;
        }
        if (char_select) {
            sel = (s32 *)char_select;
        } else {
            sel = (s32 *)char_select;
        }
        if ((sel[2] == 3 && (sel[3] == 0x1A || sel[3] == 0xF))
            || (sel[2] == 0x1A && (sel[3] == 3 || sel[3] == 0xF))
            || (sel[2] == 0xF && (sel[3] == id3 || sel[3] == 0x1A))) {
        reroll:
            for (;;) {
                switch (stage_id) {
                case 0:
                case 1:
                case 2:
                case 4:
                case 5:
                case 6:
                case 7:
                case 11:
                case 14:
                    goto stage_ok;
                }
                stage_id = random_bag_draw(0, -1);
            }
        }
    stage_ok:
        state_timer_maybe = *(s32 *)vsync_stamp;
        ((void (*)(u8 *))vs_screen_step_reset)(g);
        D_80243580[0] = 3;
        if (g->mode != 1) {
            vs_banner_setup();
        }
    case 3:
        if (vs_screen_step(g) != 0) {
            D_80243580[0] = 4;
        }
        break;
    case 4:
        side_pad_flags_update();
        match_load(D_802434CC, D_802434CE);
        D_80243580[0] = 5;
    case 5:
#ifdef PORT_PS1
        if (g->mode != 1)       /* the loading has shown the VS screen for longer than that */
            state_timer_maybe -= 0x5A;
#endif
        player_press_start_flag(0);
        player_press_start_flag(1);
        if ((u32)(*(s32 *)vsync_stamp - state_timer_maybe) >= 0x5A || (p = D_802FE218, AS(u16, ((GameMode *)p)->start_flag[0]) == 1)
            || AS(u16, ((GameMode *)p)->start_flag[1]) == 1) {
            if (g->mode == 1) {
                goto state6;
            }
            music[0] = 0x11;
            music[1] = 0x1E;
            music[2] = 0x16;
            music[3] = 0x10;
            music[4] = 0x19;
            music[5] = 0x13;
            music[6] = 0x1C;
            music[7] = 0x1B;
            music[8] = 0x17;
            music[9] = 0x15;
            music[10] = 0x18;
            music[11] = 0x14;
            music[12] = 0x1A;
            music[13] = 0x18;
            music[14] = 0x12;
            sound_slot_release(0);
            sound_slot_play(music[stage_id], 0);
            st = 6;
            goto set_state;
        }
        break;
    case 6:
        D_80243568 = 1;
#ifdef PORT_PS1
        if (round_no != 0 && D_80243BD0 == 0 && mokujin_round_load()) {
            break;
        }
#endif
        if (round_no != 0 && tag_reload_fighters_step() == 0) {
            break;
        }
#ifdef PORT_PS1
        cd_music_start();       /* cut by the new style of Mokujin */
#endif
        round_start();
        D_80243574 = 0;
        g->unk_0C = 0;
        if (g->mode == 1 || (player_press_start_flag(0), player_press_start_flag(1), g->mode == 1)) {
            D_80243580[0] = 8;
            break;
        }
        round_win_marks_blink_reset();
#ifdef PORT_PS1
        if (round_no == 1 && rules_code.entrance) {     /* 7: the entrance of the partners */
#else
        if (round_no == 1) {
#endif
            st = 7;
            goto set_state;
        }
        goto state8;
    case 7:
        name_entry_update();
        if (g->unk_02 != 0) {
            x = player_join_with_credit(0) | player_join_with_credit(1);
            if (x != 0) {
                goto state13;
            }
        }
#ifdef PORT_PS1
        if (rules_code.entrance() == 0) {
#else
        if (round_start_step() == 0) {
#endif
            break;
        }
    state8:
        D_80243580[0] = 8;
        ((void (*)(s32))match_banner_setup)(0);
        break;
    case 8:
#ifdef PORT_PS1
        if (port_pause_step() != 0) {
            break;
        }
        if (port_paused) {
            goto fight_frame;
        }
#endif
        name_entry_update();
        if (g->unk_02 != 0) {
            x = player_join_with_credit(0) | player_join_with_credit(1);
            if (x != 0) {
            state13:
                D_80243580[0] = 0xD;
                return 0;
            }
        }
#ifdef PORT_PS1
    fight_frame:
#endif
        key = ((s32 (*)(void))match_frame)();
        if (g->mode == 1) {
            n = ++D_80243880[0];
            if (key >= 3 || n >= 0x709) {
                goto state16;
            }
        }
        if (key < 7) {
            break;
        }
        if (key == 9) {
            D_80243580[0] = 0x11;
            break;
        }
        replay_slot_save();
        if (g->result == 0) {
        state6:
            st = 6;
        set_state:
            D_80243580[0] = st;
            D_80243BD0 = 0;
            break;
        }
        if (char_select) {
            name_entry_run_pending();
        } else {
            name_entry_run_pending();
        }
        switch (g->mode) {
        case 0:
            match_result_update(g);
            break;
        case 1:
        state16:
            D_80243580[0] = 0x10;
            break;
        }
        break;
    case 9:
        sound_slot_release(0);
        sound_entry_play(0x1016);
        sound_slot_play(0x1D, 0);
        continue_countdown_init();
        g->unk_0B = 1;
        D_80243580[0] = 0xA;
    case 10:
        match_frame();
        a = ((s32 (*)(s32, s32))continue_countdown)(g->loser, g->winner);
        switch (a) {
        case 0:
            break;
        case 1:
            D_80243580[0] = 2;
            goto cont;
        case 2:
            D_80243580[0] = 0;
        cont:
            g->unk_0B = 0;
            credit_flags_vs_set();
            credit_game_kind_count_inc(1);
            {
                u16 *tp = &D_802434D0;
                s32 *tb;
                s32 k = g->loser;
                s32 o = k << 2;

                tp = (u16 *)(o + (u32)tp);
                tb = (s32 *)(o + (u32)&D_802434B0);
                name_entry_arm(k, tp[0], tp[1], D_802434FA, *tb);
            }
            name_entry_run_pending();
            win_streak_reset(g->winner);
            break;
        default:
            D_80243580[0] = 0xB;
            g->unk_0B = 0;
            break;
        }
        break;
    case 11:
        {
            u16 *tp = &D_802434D0;
            s32 *tb = &D_802434B0;
            s32 k = g->loser;
            s32 o = k << 2;

            ranking_wins_insert_pending(k, ((u16 *)(o + (u32)tp))[0], ((u16 *)(o + (u32)tp))[1], D_802434FA, *(s32 *)(o + (u32)tb));
            (&human_players_maybe)[g->loser] = 0;
            *(s32 *)((g->loser << 2) + (u32)tb) = 0;
        }
        if (g->loser == 0) {
            D_802434D0 = 7;
            D_802434D2 = 0;
        } else {
            D_802434D4 = 9;
            D_802434D6 = 0;
        }
        state_timer_maybe = 0;
        D_8024352A = 0;
        D_80243528 = 0;
        D_802434C8 = 0;
        D_802434CA = 0;
        sound_slot_stop(0x14D, 0);
        sound_entry_play(0x1017);
        sound_slot_play(0x64, 0);
        h8_slots_send_state13();
        D_80243580[0] = 0xC;
    case 12:
        text_glyph_draw(D_8001ECE4, 0x64, 0xDC, 1, 0);
        match_frame();
        if (++state_timer_maybe >= 0x97) {
            credit_flags_clear();
            eep_record0_save_set();
            goto back7;
        }
        break;
    case 13:
        sound_channels_arm();
        sound_slot_release(0);
        sound_slot_play(0x110, 0);
        name_entry_run_pending();
        state_timer_maybe = 8;
        g->unk_0C = 1;
        D_80243574 = 1;
        if (game_mode_word_08_test_maybe() != 0) {
            goto done14;
        }
        D_80243580[0] = 0xE;
        h8_slots_send_state3();
        if (tag_entrance_flag_get_maybe() != 0) {
            fight_freeze_maybe = 1;
        }
    case 14:
        if (((s32 (*)(void))match_frame)() > 0 || state_timer_maybe >= 0x18) {
            fight_freeze_maybe = 1;
        }
        if (state_timer_maybe & 0x18) {
            draw_text_scaled((u16 *)D_8001ECF0, 0x19, 0xDC, 2, 0, 0x20);
        }
        if (++state_timer_maybe < 0x5B) {
            break;
        }
    done14:
        if (g->unk_03 != 0) {
            D_80243562 = 0;
            sel_chosen = 0;
        }
        D_80243580[0] = 0;
        break;
    case 15:
        sound_stop_all(1);
        D_80243566 = 0;
        human_players_maybe = 0;
        D_80243562 = 0;
        sel_chosen = 0;
        D_8024352A = 0;
        D_80243528 = 0;
        D_802434CA = 0;
        D_802434C8 = 0;
        goto back7;
    case 16:
        sound_stop_all(1);
        if (arcade_exit_route_test_maybe() != 0) {
        back7:
            *(s16 *)D_8024356A = 7;
            D_80243580[0] = 0;
            break;
        }
        scene_set_via_logo(2);
        break;
    case 17:
    default:
        scene_set_via_logo(3);
        break;
    }
    h8_slots_round_step();
}

s32 arcade_state_7_test_maybe(void)
{
    return *D_80243580 == 7;
}

s32 player_join_timer_step(s32 a0);
s32 credit_use(s32 a);
s32 init_side_select_state(s32 a, s32 b);
void credit_flags_join_set(void);
void credit_game_kind_count_inc(s32 arg0);
void win_streak_rival_side_set_maybe(s8 arg0);

extern s16 continues_ro ALIAS("D_80243528");

typedef struct {
    u8 pad[0x16];
    u16 credits_used;
    u16 pressed[2];
} JoinBlock;

/* Player n pressed start (or a pending press): unless locked, uses a credit, counts it, plays the join voice and
   resets the player's continue state; returns 1 when the player joined */
s32 player_join_with_credit(s32 n)
{
    s32 *input;
    s32 voice;

    player_join_timer_step(n);
    input = (s32 *)((n << 2) + (u32)pad_pressed);
    if ((*input & 0x8000) || ((JoinBlock *)D_802FE218)->pressed[n] != 0) {
        ((JoinBlock *)D_802FE218)->pressed[n] = 0;
        if (D_80243574 == 0) {
            if ((&human_players_maybe)[n] == 0 && credit_use(n) != 0) {
                if ((*input & 0x8000) && D_802434BE != 0) {
                    init_side_select_state(n, 0);
                }
                ((JoinBlock *)D_802FE218)->credits_used++;
                credit_flags_join_set();
                voice = 2;
                if (*(u16 *)((n << 1) + (u32)&continues_ro) != 0) {
                    voice = 3;
                }
                credit_game_kind_count_inc(voice);
                {
                    s32 i = n;
                    s32 k;

                    k = i << 1;

                    *(u16 *)(k + (u32)&human_players_maybe) = 1;
                    *(s32 *)((i << 2) + (u32)&D_802434B0) = 0;
                    *(s16 *)(k + (u32)&sel_chosen) = 0;
                    *(s16 *)(k + (u32)&D_80243528) = 1;
                    *(s16 *)(k + (u32)&D_802434C8) = 0;
                    ((void (*)(s32))win_streak_rival_side_set_maybe)(i);
                }
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

s32 credit_use(s32 a);
void scene_set_via_logo(s8 arg0);
s32 game_start(s32 a, s32 b);
s32 init_side_select_state(s32 a, s32 b);

s32 start_press_check(void)
{
    s32 var_s0;
    s32 var_s2;
    s32 *var_s1;
    s32 var_v0;
    s32 one;

#ifdef PORT_PS1
    if (port_service_asked() != 0) {
        scene_set_via_logo(13); /* service menu (src/port/service.c), same way out of the attract as a coin */
        return 1;
    }
#endif
    var_s2 = 0;
    var_s0 = var_s2;
    one = 1;
    var_s1 = (s32 *)pad_pressed;
    do {
        if ((*var_s1 & 0x8000) && (credit_use(var_s0) != 0)) {
            var_s2 |= one << var_s0;
            if (D_802434BE != 0) {
                init_side_select_state(var_s0, 1);
            }
        }
        var_s0 += 1;
        var_s1 += 1;
    } while (var_s0 < 2);
    if (var_s2 != 0) {
#ifdef PORT_PS1
        port_mode_sides = var_s2;   /* the menu of the modes (src/port/modes.c) starts the game */
        var_s2 = *(s16 *)D_8024356A;
        scene_set_via_logo(14);
        if (var_s2 != 4) {          /* as game_start does; a demonstration has the sounds of a fight: the menu does it */
            D_80243522[0] = 0;
            sound_stop_all(0);
            sound_start_play();
        }
        if (var_s2 == 3)
            *(s16 *)D_8024356A = 14;    /* the title is there, and stays */
#else
        game_start(0, var_s2);
#endif
        return 1;
    }
    if (*(s16 *)D_8024356A != 3) {
        if (D_802434EC & 0x8003) {
            scene_set_via_logo(3);
            return 1;
        }
    }
    return 0;
}

void win_streak_reset(u8 arg0)
{
    *win_streak_side_maybe = arg0;
    *D_802435A0 = (arg0 + 1) & 1;
    D_802434FA = 0;
}

void win_streak_update(s32 arg0)
{
    if (arg0 == *win_streak_side_maybe) {
        D_802434FA += 1;
        return;
    }
    *D_802435A0 = (arg0 + 1) & 1;
    *win_streak_side_maybe = arg0;
    D_802434FA = 1;
}

void win_streak_rival_side_set_maybe(s8 arg0)
{
    *D_802435A0 = arg0;
}

s32 game_mode_word_08_test_maybe(void)
{
    return *D_802FE220 != 0;
}

s32 init_side_select_state(s32 a, s32 b);

typedef struct {
    u8 pad[0x18];
    s16 flag;
} PlayerFlagAt18;

/* When the player's input word has bit 0x8000, sets the player's flag at D_802FE218+0x18 and calls
   init_side_select_state(player, 2) if human_players_maybe[player] is clear and D_802434BE set */
void player_press_start_flag(s32 player)
{
    if (*(s32 *)((player << 2) + (u32)pad_pressed) & 0x8000) {
        ((PlayerFlagAt18 *)((s16 *)D_802FE218 + player))->flag = 1;
        if ((&human_players_maybe)[player] == 0 && D_802434BE != 0) {
            init_side_select_state(player, 2);
        }
    }
}

/* Bit 1 = human_players_maybe[n] set, bit 0 = sel_chosen[n] set (n = player) */
s32 player_status_bits(s32 n)
{
    u16 *flag_a;
    u16 *flag_b;
    s32 a;
    s32 b;

    flag_a = &human_players_maybe + n;
    flag_b = (u16 *)&sel_chosen + n;
    a = *flag_a != 0;
    b = *flag_b != 0;
    return (a << 1) | b;
}

s32 human_won_test(void)
{
    GameMode *b;
    s32 var_v0;

    b = (GameMode *) D_802FE218;
    if ((b->result == 3) || ((var_v0 = 0, (b->result != 0)) && (var_v0 = 1, (b->winner != b->human_side)))) {
        var_v0 = 0;
    }
    return var_v0;
}

/* Fills the 34 percentages of D_802FE2E8 (100 to 120 %) that percent_of_base applies */
void init_percent_table(void)
{
    s16 *p;

    p = (s16 *)D_802FE2E8;
    p[9] = 0x6C;
    D_802FE2E8[0] = 0x64;
    p[3] = 0x6D;
    p[1] = 0x64;
    p[2] = 0x6C;
    p[5] = 0x64;
    p[4] = 0x6C;
    p[7] = 0x64;
    p[6] = 0x6C;
    p[8] = 0x6C;
    p[11] = 0x78;
    p[10] = 0x6C;
    p[16] = 0x78;
    p[12] = 0x6C;
    p[13] = 0x64;
    p[20] = 0x78;
    p[21] = 0x78;
    p[23] = 0x64;
    p[30] = 0x64;
    p[14] = 0x73;
    p[25] = 0x6C;
    p[18] = 0x6C;
    p[32] = 0x6C;
    p[26] = 0x6F;
    p[22] = 0x78;
    p[27] = 0x6F;
    p[28] = 0x64;
    p[31] = 0x6C;
    p[24] = 0x64;
    p[19] = 0x6C;
    p[29] = 0x78;
    p[17] = 0x64;
    p[15] = 0x6C;
    p[33] = 0x64;
}

void player_life_clear(s32 arg0)
{
    Player *temp_v0;

    temp_v0 = &players[arg0];
    temp_v0->life = 0;
    temp_v0->unk_3E0 = 0;
}

void player_pair_life_save(Player *arg0, Player *arg1)
{
    s32 var_a2;
    Player *var_v1;

    var_a2 = 0;
    do {
        var_v1 = arg1;
        if (var_a2 == 0) {
            var_v1 = arg0;
        }
        var_a2 += 1;
        var_v1->unk_3E0 = (s32) var_v1->life;
    } while (var_a2 < 2);
}

/* k * D_802FE2E8[n] / 100; the base k comes from the table D_8001EDC8 for the modes D_802FE218[0] 0 (entry
   D_8024351C or D_80243592[0]) and 1 (entry 0), and is used as passed for the others */
s32 percent_of_base(s32 n, s32 k)
{
    u16 i;

    switch (D_802FE218[0]) {
    case 0:
        if (D_802FE218[0x22] != 2) {
            i = D_80243592[0];
        } else {
            i = D_8024351C;
        }
        k = D_8001EDC8[i];
        break;
    case 1:
        k = D_8001EDC8[0];
        break;
    }
#ifdef PORT_PS1
    if (PORT_IS_GUEST(n))
        return n == PORT_CHAR_GON ? k * 9 / 10 : k;
#endif
    return k * D_802FE2E8[n] / 100;
}

#ifdef PORT_PS1
/* The full lives of the four fighters of char_select; in VS BATTLE, with the handicap of each side. */
void port_lives_set(s32 *c)
{
    s32 i, v;

    init_percent_table();
    for (i = 0; i < 4; i++) {
        v = ((s32 (*)(s32))percent_of_base)(c[i]);
        if (port_vs)
            v = v * port_handicap[i >> 1] / 100;
        c[20 + i] = v;
    }
}
#endif

s32 value_wrap_range(s32 arg0, s32 arg1, s32 arg2);
s32 text_prefix_cmp(u8 *a0, u8 *a1);
s32 char_record_get(s32 n);

typedef struct {
    u8 name[4];     /* 0x0: three letters and a 0 */
    u16 pos;        /* 0x4: cursor */
    u8 decided;     /* 0x6 */
    u8 moved;       /* 0x7 */
    u16 sel;        /* 0x8: letter under the cursor (0..0x29) */
    u16 chr;        /* 0xA: character, for the default name */
    u16 padC;
    u16 player;     /* 0xE */
} NameEntry_8012B790;

static inline void name_set_default_8012B790(NameEntry_8012B790 *e)
{
    u8 *dst;
    u8 *src;
    s32 i;
    u8 c;

    dst = e->name;
    src = *(u8 **)char_record_get(e->chr * 8);
    i = 0;
    do {
        c = *src;
        src++;
        i++;
        *dst = c;
        dst++;
    } while (i < 3);
    *dst = 0;
}

static inline s32 name_is_forbidden_8012B790(NameEntry_8012B790 *e)
{
    u8 **bad;
    u32 i;

    for (i = 0; i < 6; i++) {
        if (text_prefix_cmp(((u8 **)D_80195D24)[i], e->name) == 0) {
            return 1;
        }
    }
    return 0;
}

static inline void name_finish_8012B790(NameEntry_8012B790 *e)
{
    s32 i;

    for (i = e->pos; i < 3; i++) {
        e->name[i] = ' ';
    }
    e->name[3] = 0;
    e->pos = 3;
    if (name_is_forbidden_8012B790(e)) {
        name_set_default_8012B790(e);
    }
}

#define NE ((NameEntry_8012B790 *)arg0)
/* Three-letter name entry (mode 0: one frame of input, the letter wheel moves with the pad, a button types, 0x3C
   erases, 0x3D or the third letter ends; 1: end now; 2: default name); a forbidden name (table D_80195D24) is
   replaced by the character's default name; returns 1 when the name is final */
s32 name_entry(u16 *arg0, s32 mode)
{
    s32 d;
    u16 rep;
    u16 pad;
    u8 c;

    NE->decided = 0;
    NE->moved = 0;
    switch (mode) {
    case 0:
        {
            u32 p4 = NE->player << 2;
            s32 sel = NE->sel;

            rep = *(u16 *)(p4 + (u32)&D_80243538);
            pad = *(u16 *)(p4 + (u32)pad_pressed);
            d = ((rep >> 10) & 1) - ((rep >> 11) & 1);
            if (d != 0) {
                NE->moved = 1;
            }
            NE->sel = value_wrap_range(0, sel + d, 0x2A);
        }
        if (NE->pos < 3) {
            c = D_8001EDE8[NE->sel];
        } else {
            c = 0;
        }
        NE->name[NE->pos] = c;
        if (pad & 0x360) {
            NE->decided = 1;
            switch (c) {
            case 0x3D:
                name_finish_8012B790(NE);
                return 1;
            case 0x3C:
                if (NE->pos != 0) {
                    NE->name[NE->pos] = ' ';
                    NE->pos--;
                }
                break;
            default:
                NE->name[NE->pos] = c;
                NE->pos++;
                if (NE->pos >= 3) {
                    name_finish_8012B790(NE);
                    return 1;
                }
                break;
            }
        }
        break;
    case 1:
        name_finish_8012B790(NE);
        return 1;
    case 2:
        name_set_default_8012B790(NE);
        NE->pos = 3;
        return 1;
    }
    return 0;
}
#undef NE

s32 name_entry(u16 *, s32);
s32 ranking_wins_insert_named(u16, u16, u16, u16 *, s32);
void text_label_number_draw_maybe(s32 n, s32 x, s32 y, s32 a3);
void draw_text_scaled(u16 *, s32, s32, s32, s32, s32);
s32 text_width(u8 *, s32, s32);
void draw_flat_rect_tpage(void *, void *, s32);
#ifdef PORT_PS1
void draw_flat_quad_tpage(s16 x, s16 y, s16 w, s16 h, s32 shade, s32 tp);
extern s32 D_80243550;                  /* the next primitive */
#endif

typedef struct {
    u16 x0, y0;
    u16 x1, y1;
} NameEntryPos;

typedef struct {
    u8 lo;
    u8 hi;
    u8 pad[2];
} PadBytes;

typedef struct {
    s16 x, y, w, h;
} CursorRect;

/* Runs the name entry of D_802FE330 (time limit 1800 frames, 600 without input), then draws the entered name and its
   cursor at the player's position */
void name_entry_update(void)
{
    NameEntryCtl *req;
    u16 *entry;
    NameEntryPos *pos;
    s32 mode;
    s32 i;
    s32 width;
    CursorRect rect;
#ifdef PORT_PS1
    u8 *p;
#else
    u8 col[8];
#endif
    u8 ch[2];

    req = (NameEntryCtl *)D_802FE330;
    entry = req->entry;
    switch (req->state) {
    case 0:
        break;
    case 1:
        if (entry[3] != 0) {
            req->idle = 0;
        }
        if (req->time++ >= 1800 || req->idle++ >= 600) {
            mode = 1;
        } else {
            mode = (((PadBytes *)pad_pressed)[req->player].hi >> 7) * 2;
        }
        if (name_entry(entry, mode) != 0) {
            ranking_wins_insert_named(req->arg3, req->arg1, req->arg2, entry, req->arg4);
            req->state = 2;
            req->idle = 0;
        }
        break;
    case 2:
        if (req->idle++ >= 60) {
            D_802FE330[0] = 0;
        }
        break;
    }
    if (req->state != 0) {
        pos = (NameEntryPos *)D_80195D3C;
        text_label_number_draw_maybe(req->arg3, pos[req->player].x0, pos[req->player].y0, 0);
        draw_text_scaled(entry, pos[req->player].x1, pos[req->player].y1, 0, 0, 20);
        if (entry[2] < 3) {
            width = 0;
            for (i = 0; i < entry[2]; i++) {
                ch[0] = ((u8 *)entry)[i];
                ch[1] = 0;
                width += text_width(ch, 0, 20);
            }
            rect.x = ((NameEntryPos *)D_80195D3C)[req->player].x1 + width;
            rect.y = ((NameEntryPos *)D_80195D3C)[req->player].y1 + 0x1A;
            rect.w = 0x12;
            rect.h = 3;
#ifdef PORT_PS1
            /* The same rectangle by a function that stays in memory: this name is entered during the next match, and
             * draw_flat_rect_tpage is in RANKS. */
            p = (u8 *)D_80243550;
            draw_flat_quad_tpage(rect.x, rect.y, rect.w, rect.h, 1, 0);
            p[4] = 0x80;                /* r0 */
#else
            col[0] = 0x80;
            col[1] = 1;
            col[2] = 1;
            draw_flat_rect_tpage(&rect, col, 0);
#endif
        }
    }
}

void name_entry_clear(void)
{
    *D_802FE330 = 0;
}

s32 ranking_wins_position_get(s32);
void string_copy_end(void *, char *);

void name_entry_arm(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4)
{
    NameEntryCtl *base;
    u16 *temp_s0;

    base = (NameEntryCtl *)D_802FE330;
    temp_s0 = base->entry;
#ifdef PORT_PS1
    if (!port_rules.records)
        return;
#endif
    if (ranking_wins_position_get(arg3) != 0) {
        temp_s0[5] = arg1;
        temp_s0[6] = arg2;
        temp_s0[7] = arg0;
        string_copy_end(temp_s0, D_802430CC);
        temp_s0[2] = 0;
        temp_s0[4] = 0;
        ((u8 *)temp_s0)[6] = 0;
        ((u8 *)temp_s0)[7] = 0;
        base->state = 1;
        base->player = arg0;
        base->arg1 = arg1;
        base->arg2 = arg2;
        base->arg3 = arg3;
        base->time = 0;
        base->idle = 0;
        base->arg4 = arg4;
    }
}

s32 ranking_wins_insert_named(u16, u16, u16, u16 *, s32);
s32 name_entry(u16 *, s32);

/* Runs the name entry requested by name_entry_arm (state 1 in D_802FE330), then clears the request */
void name_entry_run_pending(void)
{
    NameEntryCtl *req;
    u16 *entry;

    req = (NameEntryCtl *)D_802FE330;
    entry = req->entry;
    if (req->state == 1) {
        name_entry(entry, 2);
        ranking_wins_insert_named(req->arg3, req->arg1, req->arg2, entry, req->arg4);
    }
    req->state = 0;
}

s32 char_record_get(s32 n);

void text_entry_copy3(u8 *arg0, s32 arg1)
{
    s32 i;
    u8 *src;
    u8 *dst;
    u8 c;

    dst = arg0;
    src = *(u8 **)char_record_get(arg1 * 8);
    i = 0;
    do {
        c = *src;
        src++;
        i++;
        *dst = c;
        dst++;
    } while (i < 3);
    *dst = 0;
}

void string_copy_end(void *, char *);

void name_entry_init(u16 *arg0, s16 arg1, s16 arg2, s16 arg3)
{
    arg0[7] = arg1;
    arg0[5] = arg2;
    arg0[6] = arg3;
    string_copy_end(arg0, D_802430CC);
    arg0[2] = 0;
    arg0[4] = 0;
    ((u8 *)arg0)[6] = 0;
    ((u8 *)arg0)[7] = 0;
}

void test_printf(char *fmt, ...);
u32 ratio_permille_get(u32 a0, u32 a1);

/* prints a time in frames as h:m:s: a total (clamped to 0x80BEFBFF) or an average per play (clamped to 0x14996FF) */
static inline void print_time_8012BFD0(s32 avg, u32 frames)
{
    u32 t;
    u32 sec;
    u32 min;

    t = frames;
    if (avg) {
        if (t > 0x14996FF) {
            t = 0x14996FF;
        }
    } else {
        if (t > 0x80BEFBFF) {
            t = 0x80BEFBFF;
        }
    }
    t /= 60;
    sec = t % 60;
    t /= 60;
    min = t % 60;
    t /= 60;
    test_printf(avg ? D_8001EE54 : D_8001EE68, 0, t, min, sec);
}

/* Test mode bookkeeping, coin page: coin counters, play times (total and average per play, h:m:s) for each mode, and
   the ratios */
void bookkeeping_coin_page(void)
{
    u16 *w;
    Credits *c;
    u32 total;
    u32 t1;
    u32 t2;
    u32 t3;
    u32 t4;
    u32 n1;
    u32 n2;
    u32 n3;
    u32 n4;
    u32 r;

    w = D_802FE3C4;
    test_printf(D_8001EE7C, 0, 8, 6, w[0]);
    test_printf(D_8001EE94, 0, 8, 7, w[1]);
    test_printf(D_8001EEAC, 0, 8, 8, w[2]);
    test_printf(D_8001EEC4, 0, 0x1D, 0x13);
    test_printf(D_8001EED4, 0, 0x1D, 0x14, w[7]);
    c = (Credits *)(w - 10);
    n1 = w[3];
    n2 = w[4];
    n3 = w[5] + w[6];
    total = D_80243890;
    t1 = c->cnt[2];
    t2 = c->cnt[4];
    t3 = c->cnt[3];
    t4 = c->cnt[1];
    n4 = n1 + n2 + n3;
    test_printf(D_8001EEE4, 0, 1, 0xA);
    test_printf(D_8001EF10, 0, 1, 0xB);
    print_time_8012BFD0(0, t1);
    test_printf(D_802430DC, 0, n1);
    print_time_8012BFD0(1, n1 != 0 ? t1 / n1 : 0);
    test_printf(D_8001EF20, 0, 1, 0xC);
    print_time_8012BFD0(0, t2);
    test_printf(D_802430DC, 0, n2);
    print_time_8012BFD0(1, n2 != 0 ? t2 / n2 : 0);
    test_printf(D_8001EF30, 0, 1, 0xD);
    print_time_8012BFD0(0, t3);
    test_printf(D_802430DC, 0, n3);
    print_time_8012BFD0(1, n3 != 0 ? t3 / n3 : 0);
    test_printf(D_8001EF40, 0, 1, 0xF);
    print_time_8012BFD0(0, t4);
    test_printf(D_802430DC, 0, n4);
    print_time_8012BFD0(1, n4 != 0 ? t4 / n4 : 0);
    test_printf(D_8001EF50, 0, 1, 0x10);
    print_time_8012BFD0(0, total);
    test_printf(D_8001EF60, 0, 1, 0x12);
    r = ratio_permille_get(t4, total);
    if (r == 0) {
        test_printf(D_8001EE30, 0, 0x25);
    } else if (r == 1000) {
        test_printf(D_8001EE3C, 3, 0x25);
    } else {
        test_printf(D_8001EE48, 0, r / 10, r % 10, 0x25);
    }
    test_printf(D_8001EF78, 0, 1, 0x13);
    r = ratio_permille_get(t1 + t2, t4);
    if (r == 0) {
        test_printf(D_8001EE30, 0, 0x25);
    } else if (r == 1000) {
        test_printf(D_8001EE3C, 3, 0x25);
    } else {
        test_printf(D_8001EE48, 0, r / 10, r % 10, 0x25);
    }
    test_printf(D_8001EF90, 0, 1, 0x14);
    r = ratio_permille_get(t3, t4);
    if (r == 0) {
        test_printf(D_8001EE30, 0, 0x25);
    } else if (r == 1000) {
        test_printf(D_8001EE3C, 3, 0x25);
    } else {
        test_printf(D_8001EE48, 0, r / 10, r % 10, 0x25);
    }
}

void test_printf(char *fmt, ...);
s32 char_record_get(s32 n);
u32 func_80186A0C(char *s);
u32 ratio_permille_get(u32 a0, u32 a1);

/* Test mode bookkeeping, character page: scrollable list (16 rows) of characters with their play count, share of all
   plays (per mille of D_8024388C) and details */
void bookkeeping_char_page(void)
{
    CreditRec *rec;
    char **name;
    s32 n;
    s32 i;
    u32 k;
    u32 v;
    u32 total;
    u32 t;

    n = D_80243889[0];
    if (n >= 0x11) {
        n = 0x10;
    }
    i = D_80243898;
    if (D_80243889[0] >= 0x11) {
        t = D_80243CF4;
        t = ((t >> 12) & 1) - ((t >> 13) & 1);
        v = i + t;
        if (v < (u32)(D_80243889[0] - 0xF)) {
            i = v;
        }
    } else {
        i = 0;
    }
    D_80243898 = i;
    k = i;
    test_printf(D_8001EFA8, 0, 0xE, 6);
    test_printf(D_8001EFC0, 0, 0xD, 8);
    for (i = 0; i < n; i++, k++) {
        {
            u32 j8;

            v = D_802FE358[k];
            j8 = v * 8;
            rec = (CreditRec *)(j8 + (u32)D_802FE3D4);
            name = (char **)char_record_get(j8);
        }
        t = func_80186A0C(*name) >> 1;
        test_printf(D_8001EFE0, 0, 6 - t, i + 9, *name);
        total = rec->a + rec->c + rec->d;
        test_printf(D_802430E4, 0xD, rec->d);
        t = ratio_permille_get(total, D_8024388C);
        if (t == 0) {
            test_printf(D_8001EE30, 0, 0x25);
        } else if (t == 1000) {
            test_printf(D_8001EE3C, 3, 0x25);
        } else {
            test_printf(D_8001EE48, 0, t / 10, t % 10, 0x25);
        }
        test_printf(D_8001EFEC, 0, total, rec->a, rec->c + rec->d);
    }
}

void test_printf(char *fmt, ...);
s32 char_record_get(s32 n);
u32 func_80186A0C(char *s);
u32 ratio_permille_get(u32 a0, u32 a1);

/* Test mode bookkeeping, VS page: scrollable list (16 rows) of characters with win ratio (per mille from
   ratio_permille_get) and win/lose/draw counts */
void bookkeeping_vs_page(void)
{
    CreditRec *rec;
    char **name;
    s32 n;
    s32 i;
    u32 k;
    u32 v;
    u32 t;

    n = D_80243889[0];
    if (n >= 0x11) {
        n = 0x10;
    }
    i = D_8024389A;
    if (D_80243889[0] >= 0x11) {
        t = D_80243CF4;
        t = ((t >> 12) & 1) - ((t >> 13) & 1);
        v = i + t;
        if (v < (u32)(D_80243889[0] - 0xF)) {
            i = v;
        }
    } else {
        i = 0;
    }
    D_8024389A = i;
    k = i;
    test_printf(D_8001EFFC, 0, 6, 6);
    test_printf(D_8001F020, 0, 0xD, 8);
    for (i = 0; i < n; i++, k++) {
        {
            u32 j8;

            v = D_802FE388[k];
            j8 = v * 8;
            rec = (CreditRec *)(j8 + (u32)D_802FE3D4);
            name = (char **)char_record_get(j8);
        }
        t = func_80186A0C(*name) >> 1;
        test_printf(D_8001EFE0, 0, 6 - t, i + 9, *name);
        test_printf(D_802430E4, 0xD);
        t = ratio_permille_get(rec->b, rec->b + rec->c);
        if (t == 0) {
            test_printf(D_8001EE30, 0, 0x25);
        } else if (t == 1000) {
            test_printf(D_8001EE3C, 3, 0x25);
        } else {
            test_printf(D_8001EE48, 0, t / 10, t % 10, 0x25);
        }
        test_printf(D_8001EFEC, 0, rec->b + rec->c + rec->d, rec->b, rec->c);
    }
}

s32 value_wrap_range(s32 arg0, s32 arg1, s32 arg2);
void flag_array_copy(u8 *arg0, u8 *arg1);
void flag_byte_set_on(u8 *set, s32 i);
s32 flag_byte_get(u8 *set, s32 i);
s32 flag_array_count(u8 *set);
void sort_records_w1(void *keys, s32 n, s32 order);
u32 ratio_permille_get(u32 a0, u32 a1);
void test_printf(char *fmt, ...);
void bookkeeping_coin_page(void);
void bookkeeping_char_page(void);
void bookkeeping_vs_page(void);

typedef struct {
    s32 idx;
    s32 value;
} SortKey_8012CD78;

/* plays of character i (a + c + d of its record), read from the base of D_802FE3B0 */
static inline u32 plays_8012CD78(s32 i)
{
    Credits *c;

    c = (Credits *)((CreditRec *)&D_802FE3B0 + i % 34);
    return c->rec[0].a + c->rec[0].c + c->rec[0].d;
}

/* Test mode bookkeeping; page 0 builds the character lists (D_802FE358 by plays, D_802FE388 by wins, sorted when
   D_80243CF4 bit 10 is clear) and the totals, pages 1-3 show coins, characters and VS; then the header and the total
   play time h:m:s */
void ads_page(void)
{
    u8 set[40];
    SortKey_8012CD78 keys[34];
    SortKey_8012CD78 *k;
    CreditRec *r;
    u8 *p;
    u8 *b;
    u8 *b2;
    s32 i;
    s32 n;
    s32 c;
    u32 t;

    if (D_80243580[0] != 0 && D_80243CF4 == 0x200) {
        D_80243580[0]++;
        D_80243580[0] = value_wrap_range(1, D_80243580[0], 3);
    }
    switch (D_80243580[0]) {
    case 0:
        D_80243888 = (((u32)D_80243CF4 >> 10) ^ 1) & 1;
        flag_array_copy(D_8001EBD4, set);
        for (c = 0; c < 34; c++) {
            if (plays_8012CD78(c) != 0) {
                flag_byte_set_on(set, c);
            }
        }
        if (D_80243888 == 0) {
            p = D_802FE358;
            b = set;
            n = 0;
            for (c = 0; c < 34; c++) {
                if (flag_byte_get(b, c) != 0) {
                    *p++ = c;
                    n++;
                }
            }
            D_80243889[0] = n;
            p = D_802FE388;
            b2 = set;
            for (c = 0; c < 34; c++) {
                if (flag_byte_get(b2, c) != 0) {
                    *p++ = c;
                }
            }
        } else {
            D_80243889[0] = flag_array_count(set);
            k = keys;
            for (i = 0; i < 34; i++) {
                if (flag_byte_get(set, i) != 0) {
                    k->idx = i;
                    k->value = plays_8012CD78(i);
                    k++;
                }
            }
            sort_records_w1(keys, D_80243889[0], 0);
            for (c = 0; c < D_80243889[0]; c++) {
                D_802FE358[c] = keys[c].idx;
            }
            k = keys;
            for (i = 0; i < 34; i++) {
                if (flag_byte_get(set, i) != 0) {
                    k->idx = i;
                    r = &D_802FE3D4[i % 34];
                    k->value = (ratio_permille_get(r->b, r->b + r->c) << 20) + (r->b + r->c + r->d);
                    k++;
                }
            }
            sort_records_w1(keys, D_80243889[0], 0);
            for (c = 0; c < D_80243889[0]; c++) {
                D_802FE388[c] = keys[c].idx;
            }
        }
        D_8024388C = 0;
        for (c = 0; c < D_80243889[0]; c++) {
            D_8024388C += plays_8012CD78(D_802FE358[c]);
        }
        D_80243894[0] = 0;
        D_8024389A = 0;
        D_80243898 = 0;
        D_80243890 = D_802FE3B0.cnt[0];
        D_80243580[0]++;
        break;
    case 1:
        bookkeeping_coin_page();
        break;
    case 2:
        bookkeeping_char_page();
        break;
    case 3:
        bookkeeping_vs_page();
        break;
    }
    test_printf(D_8001F040, 0, 0xF, 2, D_80243580[0]);
    test_printf(D_8001F060, 0, 0x13, 3);
    t = D_802FE3B0.cnt[0];
    if (t > 0x80BEFBFF) {
        t = 0x80BEFBFF;
    }
    t /= 60;   /* frames -> seconds */
    {
        u32 sec;
        u32 min;

        sec = t % 60;
        t /= 60;
        min = t % 60;
        t /= 60;
        test_printf(D_8001EE68, 0, t, min, sec);
    }
    test_printf(D_8001F070, 0, 4, 0x19, 1);
}

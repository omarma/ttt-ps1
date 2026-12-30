/* Arcade program, 801103C8 to 80113ADC: course of a round (intro, end, banners, result), motion of the fighters. */
#include "common.h"

void round_start_banner(void);
void round_intro_announce(void);
void blink_side_name_tags(void);
void ko_banner(void);
void vs_health_bar_percent(Player *, Player *);
void round_end_voice_play(void);
void round_result_banner(void);
void round_result_voice_play(void);
void text_wins_draw_maybe(void);
void demo_name_plates_draw(void);
void draw_round_win_marks(void);
void player_message_kinds(void);
s32 slot_timer_tick(s32 arg0, s32 arg1);
void draw_life_bar(s32, s32, s32, s32);
void draw_two_digit_number(s32, s32, s32);

void round_hud_update_maybe(Player *p, Player *q)
{
    s32 saved;
    s32 i;
    s32 *t;
    s32 a;
    s32 b;
    s32 n;
    s32 k;
    u8 *base;
    s32 *c;

    if (D_80243522[0] == 0 && D_802FE224 == 0) {
        switch (round_phase) {
        case 0:
            D_802436C0 = 0;
            D_802436C4 = 0;
            if (round_frame[0] != 0) {
                round_start_banner();
                round_intro_announce();
            }
            break;
        case 1:
            blink_side_name_tags();
            break;
        case 2:
            ko_banner();
            if (round_end_flags & 1) {
                vs_health_bar_percent(p, q);
            }
            if (D_802435E4 == 0) {
                round_end_voice_play();
            }
            break;
        case 3:
        case 4:
        case 5:
            if (round_end_flags & 1) {
                vs_health_bar_percent(p, q);
            }
            break;
        case 6:
        case 7:
            round_result_banner();
            if (round_end_flags & 1) {
                vs_health_bar_percent(p, q);
            }
            if (D_802FE23F[0] != 0 || D_802435C4 == 0 || D_802435E4 != 0) {
                round_result_voice_play();
            }
            break;
        }
    }
    if (D_80243568 != 0) {
        saved = ui_ot;
        if (D_802FE218[4] != 0) {
            text_wins_draw_maybe();
        }
        if (D_802FE218[0] != 1) {
            ui_ot = D_802434FC;
        } else {
            demo_name_plates_draw();
        }
#ifdef PORT_PS1
        {
            /* a mark that blinks is drawn at each frame */
            u32 key[6] = {(u32)D_802434B0, (u32)D_802434B4, rounds_to_win, (u32)players[0].round_wins, (u32)players[1].round_wins, port_one};

            s32 moves = 0;

            for (i = 0; i < 2; i++)
                moves |= D_80243C28[i] != players[i].round_wins
                    || ((&D_80243C20)[i] == 1 && ((&D_80243C30)[i] > 0 || D_80243C48[i] != 1));
            if (moves)
                draw_round_win_marks();
            else if (!port_ui_keep(PORT_UI_MARKS, 0, key)) {
                draw_round_win_marks();
                port_ui_kept();
            }
        }
#else
        draw_round_win_marks();
#endif
        player_message_kinds();
        base = char_select;
        c = (s32 *)base;
        t = &D_802436C0;
        for (k = i = 0; i < 2; i++) {
            a = 0;
            b = 0xF;
            if (*t == 0 && slot_timer_tick(i, a) != 0 && slot_timer_tick(i, a) < 0x10) {
                *t = 0x1E;
            }
            if (*t != 0) {
                *t -= 1;
                a = *t / 2;
                b = 0xF - a;
            }
#ifdef PORT_PS1
            if (port_one) {             /* the only bar of a side, between the places of the two */
                draw_life_bar(i, 0, 8, 1);
                goto next;
            }
#endif
            if (*(s32 *)(k + (u32)base + 0x20) == 0) {
                draw_life_bar(i, 0, a, 1);
                if (c[0] == 0x21 && c[1] == 0x21) {
                    goto next;
                }
                draw_life_bar(i, 1, b, 0);
            } else {
                draw_life_bar(i, 1, a, 1);
                draw_life_bar(i, 0, b, 0);
            }
        next:
            c += 2;
            k += 4;
            t++;
        }
        n = D_802434E0;
        n = n * 6 / 7;
#ifdef PORT_PS1
        {
            u32 key[6] = {(u32)((n - 1) / 60)};

            if (!port_ui_keep(PORT_UI_TIMER, 0, key)) {
                draw_two_digit_number(0xE1, 0x19, (n - 1) / 60);
                port_ui_kept();
            }
        }
#else
        draw_two_digit_number(0xE1, 0x19, (n - 1) / 60);
#endif
        ui_ot = saved;
    }
}

s32 f_call(s32) ALIAS("sound_entry_play");

#ifdef PORT_PS1
#define LAST_ROUND (port_rules.last_round ? rounds_max : 99)
#else
#define LAST_ROUND rounds_max
#endif

void round_intro_announce(void)
{
    s32 a0;

    if (round_no == 1) {
        if (round_frame[0] == 0x3D) {
            goto b4;
        }
    } else if (round_frame[0] == 1) {
b4:
        a0 = 0x10DA;
        if (round_no < (s32)LAST_ROUND) {
            a0 = 0x103B;
        }
        f_call(a0);
    }
    if (round_no == 1) {
        if (round_frame[0] == 0x64) {
            goto b11;
        }
    } else if (round_frame[0] == 0x28) {
b11:
        if (round_no < (s32)LAST_ROUND) {
            { s32 k; u32 b; b = (u32)D_8001121C; k = round_no - 1; f_call(*(u16 *)(k * 2 + b)); }
        }
    }
    if (round_no == 1) {
        if (round_frame[0] == 0x96) {
            goto b17;
        }
        return;
    } else if (round_frame[0] == 0x5A) {
b17:
        f_call(0x103C);
    }
}

void h8_slots_pair_state10_set(void);
s32 f5(s8 *, s32, s32, s32, s32) ALIAS("text_glyph_draw");

void round_start_banner(void)
{
    if ((round_no == 1 ? round_frame[0] < 0x69 : round_frame[0] < 0x2D)
        && (round_no == 1 ? round_frame[0] >= 0x42 : round_frame[0] >= 6)) {
        if (LAST_ROUND == 1) {
            f5(D_80011230, 0x5B, 0xDC, 2, 0);
        } else {
            f5(D_80242F18, 0x97, 0xDC, 2, round_no);
        }
    } else if (round_no == 1 ? round_frame[0] >= 0x6A : round_frame[0] >= 0x2E) {
        h8_slots_pair_state10_set();
        f5(D_80242F20, 0xA0, 0xDC, 2, 0);
    }
}

s32 sound_entry_play(s32);

typedef struct {
    u8 pad[0x12];
    s16 voice;
} CharVoice;

void round_result_voice_play(void)
{
    s32 w;
    s32 voice;
    Player *p;
    CharVoice *t;

    if (round_phase_frames == 1) {
        p = players;
        if (p[0].round_result == p[1].round_result) {
            voice = 0x1014;
        } else {
            w = !(p[1].round_result < p[0].round_result);
            if (fight_human_mask == 3) {
                t = (CharVoice *)char_voice_table;
                voice = t[p[w].voice_id].voice;
            } else {
                voice = 0x1012;
                if ((fight_human_mask >> w) & 1) {
                    voice = 0x1011;
                }
            }
        }
        sound_entry_play(voice);
    }
}

s32 char_record_get(s32 n);
s32 f5(s8 *, s32, s32, s32, s32) ALIAS("text_glyph_draw");
s32 draw_text_scaled(s8 *, s32, s32, s32, s32, s32);

void round_result_banner(void)
{
    s32 w;
    s32 l;
    Player *p;

    p = players;
    if (p[0].round_result == p[1].round_result) {
        f5(D_80242F38, 0xB9, 0xDC, 0xE, 0);
        return;
    }
    if (p[1].round_result < p[0].round_result) {
        w = 0;
        l = 1;
    } else {
        w = 1;
        l = 0;
    }
    if (fight_human_mask == 3) {
        {
            Player *q = players;
            char_record_get(q[w].id_costume);
        }
        f5(D_80011254, 0x88, 0xDC, 2, 0);
#ifdef PORT_PS1
        if (port_one) {
            if (D_802FE218[0x27] != 0 && D_802FE218[0] == 0) {
                draw_text_scaled((s8 *)"WINNER", w * 0xE0 + 0x4E, 0x82, 2, 0, 0x14);
                draw_text_scaled((s8 *)"LOSER", l * 0xE0 + 0x57, 0x82, 0xE, 0, 0x14);
            }
            return;
        }
#endif
        if (D_802FE218[0x27] != 0 && D_802FE218[0] == 0) {
            draw_text_scaled(D_80242F40, w * 0x10E + 0x42, 0x82, 2, 0, 0x14);
            draw_text_scaled(D_80242F48, l * 0xFF + 0x4B, 0x82, 0xE, 0, 0x14);
        }
    } else if ((fight_human_mask >> w) & 1) {
        f5(D_80011254, 0x88, 0xDC, 2, 0);
    } else if (D_80243580[0] < 10) {
        f5(D_80011260, 0x88, 0xDC, 0xE, 0);
    }
}

void life_ratio_update_maybe(Player *p, Player *q)
{
    s32 i;
    u8 *e;
    u32 r1;
    u32 r2;
    s32 n;
    s32 d;

    i = 0;
    e = char_select;
loop:
#ifdef PORT_PS1
    if (port_alone(i)) {                /* with a partner, both lives count */
#else
    if (FIELD(e, s32, 0) == 0x21) {
#endif
        n = FIELD(e, s32, 0x30);
        d = FIELD(e, s32, 0x50);
        n = n + ((u32)n >> 31);
        r1 = n >> 1;
        d = d + ((u32)d >> 31);
        r2 = d >> 1;
        r2 = (r1 << 12) / r2;
        r1 = r2;
    } else {
        n = FIELD(e, s32, 0x30);
        d = FIELD(e, s32, 0x50);
        n = n + ((u32)n >> 31);
        r1 = n >> 1;
        d = d + ((u32)d >> 31);
        r2 = d >> 1;
        r1 = (r1 << 12) / r2;
        r2 = FIELD(e, s32, 0x34) / 2;
        r2 = (r2 << 12) / (FIELD(e, s32, 0x54) / 2);
    }
    p->life_ratio = (r1 + r2) >> 1;
    if (r1 == 0 || r2 == 0) {
        p->life_ratio = 0;
    }
    p = q;
    e += 8;
    if (++i < 2) {
        goto loop;
    }
}

void match_result_set(Player *p, Player *q);
void match_side_marks_setup(s32);

void round_winner_set(Player *p, Player *q)
{
    Player *a;
    Player *b;
    s32 v;
    u16 t;
    s32 x;
    s32 y;

    if (p->life_ratio > q->life_ratio) {
        p->round_result = 1;
        q->round_result = -1;
        p->round_wins++;
    } else if (p->life_ratio < q->life_ratio) {
        p->round_result = -1;
        q->round_result = 1;
        q->round_wins++;
    } else {
        t = rounds_max;
        x = p->round_wins;
        y = q->round_wins;
        rounds_max = t - 1;
        if (y < x) {
            goto pa;
        }
        if (x < y) {
            goto qa;
        }
        switch (fight_human_mask) {
        case 0:
        default:
            v = 0;
            break;
        case 1:
            v = 1;
            break;
        case 2:
            v = 0;
            break;
        case 3:
            v = win_streak_side_maybe[0];
            break;
        }
        if (v != 0) {
            goto qa;
        }
    pa:
        a = p;
        b = q;
        goto both;
    qa:
        a = q;
        b = p;
    both:
        a->round_wins++;
        b->round_wins++;
        a->round_result = -1;
        FIELD(b, s16, 0xA0) = -1;
        if (D_802FE21D != 0) {
            if (a->round_wins >= rounds_to_win) {
                if (b->round_wins < rounds_to_win) {
                    a->round_result = 1;
                }
            }
        } else {
            if (a->round_wins >= rounds_to_win) {
                a->round_result = 1;
            }
            if (b->round_wins >= rounds_to_win) {
                b->round_wins--;
            }
        }
    }
    if (!(round_no < (s32)rounds_max && p->round_wins < rounds_to_win && q->round_wins < rounds_to_win)) {
        match_result_set(p, q);
    }
    if (D_802FE218[0] != 1) {
        match_side_marks_setup(p->round_result == q->round_result ? 0 : p->round_result);
    }
}

s32 fighter_pair_hide_test_maybe(Player *, Player *);
s32 fighter_pair_special_test(Player *, Player *);
void camera_ko_view_set_maybe(Player *, Player *, s32);

void round_end_kind_set(Player *p, Player *q)
{
    q->active = 1;
    p->active = 1;
    if (D_802FE218[0] == 1) {
        return;
    }
    if ((p->round_wins < rounds_to_win && q->round_wins < rounds_to_win)
        || D_802FE218[7] == 1
        || (p->unk_3E6 < 3 && p->end_pose > 0)
        || (q->unk_3E6 < 3 && q->end_pose > 0)) {
        if (p->end_pose > 0) {
            round_kind = 5;
            if (fighter_pair_hide_test_maybe(p, q) || fighter_pair_special_test(p, q)) {
                q->active = 0;
            }
        } else if (q->end_pose > 0) {
            round_kind = 6;
            if (fighter_pair_hide_test_maybe(p, q) || fighter_pair_special_test(p, q)) {
                p->active = 0;
            }
        } else {
            round_kind = 4;
        }
    } else if (p->round_result > 0) {
        camera_ko_view_set_maybe(q, p, 1);
        round_kind = 9;
        if (fighter_pair_hide_test_maybe(p, q)) {
            p->active = 0;
        }
        if (fighter_pair_special_test(p, q)) {
            p->active = 0;
        }
    } else if (q->round_result > 0) {
        camera_ko_view_set_maybe(p, q, 1);
        round_kind = 8;
        if (fighter_pair_hide_test_maybe(p, q)) {
            q->active = 0;
        }
        if (fighter_pair_special_test(p, q)) {
            q->active = 0;
        }
    } else {
        round_kind = 4;
    }
}

s32 replay_end_test(void);
s32 hit_fx_clear();
s32 fx_scatter_init_maybe();
s32 replay_playback_init();
s32 replay_slot_save();
s32 replay_state_step(void);
void stage_fx_init(void);
void replay_record_set(void);
void replay_end_set(void);
void set_match_camera(Player *, Player *);
void namco_io_pair_hit_check(Player *, Player *);
void fx_scatter_rec_enabled_set(void);
void fx_replay_rec_enabled_set(void);
void fx_scatter_rec_enabled_clear(void);
void fx_replay_rec_enabled_clear(void);

s32 round_ko_replay_step(Player *p, Player *q)
{
    s32 r;
    u8 *m;

    r = 0;
    switch (round_phase_frames) {
    case 1:
        break;
    case 0x10:
        D_80243568 = 0;
        D_802FE259[0] = 1;
        replay_request = 1;
        set_match_camera(p, q);
        round_kind = 3;
        fx_scatter_rec_enabled_clear();
        fx_replay_rec_enabled_clear();
        break;
    case 0x11:
        m = D_802FE218;
        D_80242F00 = 1;
        if (m[0x41] == 0) {
            break;
        }
        if (replay_end_test()) {
            hit_fx_clear();
            fx_scatter_init_maybe();
            if (m[0x41] < 3) {
                replay_request = 1;
                replay_playback_init();
                hit_fx_clear();
                fx_scatter_init_maybe();
                if (replay_request == 2) {
                    replay_slot_save();
                }
                replay_request = 0;
                replay_playing = replay_state_step();
                stage_fx_init();
                round_kind = 3;
                round_phase_frames--;
                m[0x41]++;
                set_match_camera(p, q);
            } else {
                D_80243568 = 1;
                D_80242F00 = 0;
                replay_record_set();
                fx_scatter_rec_enabled_set();
                fx_replay_rec_enabled_set();
            }
        } else {
            round_phase_frames--;
        }
        break;
    case 0x32:
        if (!(round_no < (s32)rounds_max && p->round_wins < rounds_to_win && q->round_wins < rounds_to_win)) {
            namco_io_pair_hit_check(p, q);
        }
        break;
    case 0x6E:
        replay_end_set();
        fx_scatter_rec_enabled_clear();
        fx_replay_rec_enabled_clear();
        break;
    case 0x87:
        r = 1;
        break;
    }
    return r;
}

void round_phase_reset(void)
{
    round_phase = 0;
    round_phase_frames = 0;
}

s32 round_fight_or_end_test(void) {
    return (u32) (round_phase - 1) < 2U;
}

s32 round_phase_get(void) {
    return round_phase;
}

extern s32 replay_request;

void replay_request_clear(void)
{
    replay_request = 0;
}

s32 replay_playback_init();
s32 replay_slot_save();
s32 hit_fx_clear();
s32 fx_scatter_init_maybe();

void replay_request_run(void) {
    if (replay_request != 0) {
        replay_playback_init();
        hit_fx_clear();
        fx_scatter_init_maybe();
        if (replay_request == 2) {
            replay_slot_save();
        }
    }
    replay_request = 0;
}

void round_end_flags_set(void *arg0, Player *arg1)
{
    s32 var_a2;
    Player *var_a0;
    Player *var_v1;
    u16 temp_v0;
    u16 temp_v1;
    u16 temp_v1_2;

    var_a0 = arg0;
    var_a2 = 0;
    if ((D_802434E0 <= 0) && (var_a0->life_ratio != 0)) {
        var_a2 = (u32)var_a2 < arg1->life_ratio;
    }
    temp_v1 = var_a0->life_ratio;
    temp_v0 = arg1->life_ratio;
    if (temp_v1 == temp_v0) {
        var_a2 |= 0x20;
        if (temp_v1 == 0) {
            var_a2 |= 6;
        }
    } else {
        if (temp_v0 < temp_v1) {
            var_v1 = var_a0;
            var_a0 = arg1;
        } else {
            var_v1 = arg1;
        }
        if (var_a0->life_ratio == 0) {
            temp_v1_2 = var_v1->life_ratio;
            var_a2 |= 2;
            if (temp_v1_2 == 0x1000) {
                var_a2 |= 8;
            } else if (temp_v1_2 < 0xCD) {
                var_a2 |= 0x10;
            }
        }
    }
    round_end_flags = var_a2;
}

void match_result_set(Player *p, Player *q)
{
    s32 x;
    s32 y;
    s32 n;
    s32 a;
    s32 b;
    s32 v;
    u8 *m;

    x = p->round_wins;
    y = q->round_wins;
    n = 0;
    if (y < x) {
        a = 0;
        b = 1;
        n = 1;
    } else if (x < y) {
        a = 1;
        b = 0;
        n = 2;
    } else if (x == y) {
        switch (fight_human_mask) {
        case 0:
            v = 0;
            break;
        default:
            v = 0;
            break;
        case 1:
            v = 1;
            break;
        case 2:
            v = 0;
            break;
        case 3:
            v = win_streak_side_maybe[0];
            break;
        }
        a = v;
        b = (a + 1) & 1;
        n = 3;
    }
    m = D_802FE218;
    m[0x27] = n;
    m[0x28] = a;
    m[0x29] = b;
}

s32 round_end_test(void *arg0, void *arg1) {
    s32 var_v1;

    var_v1 = 0;
    if ((FIELD(arg0, s32, 0x3D0) == 0) || (FIELD(arg1, s32, 0x3D0) == 0) || (D_802434E0 <= 0)) {
        var_v1 = 1;
    }
    return var_v1;
}

void fighter_blend_reset_hold20(Player *p);
void fighter_win_pose_start(Player *a, Player *b, s16 v);

void round_win_pose_start(Player *p0, Player *p1)
{
    s32 n;

    n = D_8024358E & 1;
    if (p0->round_result > 0) {
        p0->end_pose = n + 1;
        fighter_blend_reset_hold20(p0);
        fighter_blend_reset_hold20(p1);
        fighter_win_pose_start(p0, p1, n);
    } else if (p1->round_result > 0) {
        p1->end_pose = n + 1;
        fighter_blend_reset_hold20(p0);
        fighter_blend_reset_hold20(p1);
        fighter_win_pose_start(p1, p0, n);
    }
}

void round_timeup_end_pose_set(Player *p, Player *q)
{
    if (round_end_flags & 1) {
        s16 a = p->round_result;
        if (a != q->round_result) {
            if (a < 0) {
                p->end_pose = p->round_result;
            }
            if (q->round_result < 0) {
                q->end_pose = q->round_result;
            }
        } else {
            p->end_pose = 0;
            q->end_pose = 0;
        }
    }
}

void fighters_loser_alive_move_start(Player *, Player *);
void fighters_loser_ko_move_1290_start(Player *p, Player *q);

/* For each fighter who lost the round (round_result negative), starts his end-of-round move against the other one:
   fighters_loser_alive_move_start, or fighters_loser_ko_move_1290_start when his life is zero. The first fighter is
   tested before the second. */
void round_losers_move_start(Player *p, Player *q)
{
    if (p->round_result < 0) {
        if (p->life != 0) {
            fighters_loser_alive_move_start(p, q);
        } else {
            fighters_loser_ko_move_1290_start(p, q);
        }
    }
    if (q->round_result < 0) {
        if (q->life != 0) {
            fighters_loser_alive_move_start(q, p);
        } else {
            fighters_loser_ko_move_1290_start(q, p);
        }
    }
}

s32 f5(s8 *, s32, s32, s32, s32) ALIAS("text_glyph_draw");

void ko_banner(void)
{
    u16 f;

    f = round_end_flags;
    if (f & 1) {
        f5(D_80242F28, 0x97, 0xDC, 0xE, 0);
    } else if (f & 8) {
        f5(D_8001123C, 0x88, 0xDC, 0xD, 0);
    } else if (f & 4) {
        f5(D_80011248, 0x5B, 0xDC, 0xE, 0);
    } else {
        f5(D_80242F30, 0xC4, 0xDC, 0xE, 0);
    }
}

s32 sound_entry_play(s32);

void round_end_voice_play(void) {
    s32 var_a0;

    if (round_phase_frames == 1) {
        var_a0 = 0x1013;
        if (!(round_end_flags & 1)) {
            var_a0 = 0x1019;
            if (!(round_end_flags & 8)) {
                var_a0 = 0x1015;
                if (!(round_end_flags & 4)) {
                    var_a0 = 0x101A;
                    if (round_end_flags & 0x10) {
                        var_a0 = 0x1018;
                    }
                }
            }
        }
        sound_entry_play(var_a0);
    }
}

s32 round_end_time_up_test(void) {
    return round_end_flags & 1;
}

s32 round_end_winner_full_life_test(void) {
    return ((u16) round_end_flags >> 3) & 1;
}

s32 round_end_winner_life_low_test(void) {
    return ((u16) round_end_flags >> 4) & 1;
}

typedef struct {
    u8 pad[0x2F0];
    u16 v;
} SlotAt;

#define SLOT(i) (((SlotAt *)((u8 *)p + (i) * 0x10))->v)

s32 fighter_push_radii_set(Player *p, Player *q, s16 mode)
{
    u16 *tab;
    s32 i;
    s32 f;

    f = 0;
    tab = ((u16 **)D_80194B60)[port_char_idx(p->character)];
    if ((mode & 0xF) != 0) {
        switch (mode & 0xF) {
        case 1:
            for (i = 0; i < 8; i++) {
                if (i == 0) {
                    SLOT(i) = tab[i];
                } else if (i == 3) {
                    SLOT(i) = tab[i];
                } else {
                    SLOT(i) = 1;
                }
            }
            break;
        case 2:
            for (i = 0; i < 8; i++) {
                SLOT(i) = 1;
            }
            break;
        case 3:
            for (i = 0; i < 8; i++) {
                SLOT(i) = (s16)tab[i] >> 1;
            }
            break;
        case 4:
            for (i = 0; i < 8; i++) {
                SLOT(i) = 0;
            }
            break;
        case 5:
        case 6:
            for (i = 0; i < 8; i++) {
                if (i == 0) {
                    SLOT(i) = (s16)tab[i] >> 1;
                } else if (i == 3) {
                    SLOT(i) = (s16)tab[i] >> 1;
                } else {
                    SLOT(i) = 1;
                }
            }
            break;
        case 7:
            for (i = 0; i < 8; i++) {
                if (i == 0) {
                    SLOT(i) = tab[i] + 0x3C;
                } else if (i == 6 || i == 7 || i == 4 || i == 5) {
                    SLOT(i) = 1;
                } else {
                    SLOT(i) = tab[i];
                }
            }
            break;
        case 9:
            for (i = 0; i < 8; i++) {
                if (i == 0) {
                    SLOT(i) = tab[i] + 0x3C;
                } else {
                    SLOT(i) = 1;
                }
            }
            break;
        case 8:
            for (i = 0; i < 8; i++) {
                SLOT(i) = tab[i] + 100;
            }
            break;
        default:
            for (i = 0; i < 8; i++) {
                SLOT(i) = tab[i];
            }
            break;
        }
    } else {
        if (((u16)mode >> 12 & 1) && p->move->active_start != 0) {
            if (p->move->active_start - 8 < p->anim_frame) {
                f = p->anim_frame < p->move->active_end;
            }
        } else {
            f = 1;
        }
        for (i = 0; i < 8; i++) {
            if (f && ((mode >> (i + 4)) & 1)) {
                SLOT(i) = 0;
            } else {
                SLOT(i) = tab[i];
            }
        }
    }
    for (i = 0; i < 8; i++) {
        if (p->move->active_start != 0) {
            if (i == 1 || i == 2) {
                SLOT(i) = 0;
            }
        } else if (p->in_air != 0 && p->hit_this_move != 0) {
            if (i == 6 || i == 7) {
                SLOT(i) = 0;
            }
        } else if (AS(s32, p->move->flags) & 0x400) {
            if (i == 6 || i == 7 || i == 4 || i == 5) {
                SLOT(i) = 0;
            }
        }
    }
}

#undef SLOT

s32 fighter_push_radii_set(Player *, Player *, s16);

void fighters_push_radii_pair_set(Player *arg0, Player *arg1) {
    u16 temp_a2;
    u16 var_s2;

    var_s2 = arg1->move->push_radii_flags;
    temp_a2 = arg0->move->push_radii_flags;
    if (temp_a2 == 6) {
        var_s2 = 6;
    }
    fighter_push_radii_set(arg0, arg1, (s16) temp_a2);
    fighter_push_radii_set(arg1, arg0, (s16) var_s2);
}

void fighter_hurt_radii_init(Player *p)
{
    s32 i;
    s16 *s;
    s32 v;

#ifdef PORT_PS1
    if (p->character == PORT_CHAR_GON) {        /* smaller than every body of the table */
        for (i = 0; i < 14; i++) {
            v = i < 2 ? 300 : i < 4 ? 200 : i == 6 || i == 7 ? 150 : i >= 12 ? 600 : i == 8 || i == 11 ? 400 : 450;
            p->points_a[i].radius = v;
            p->points_a[i].radius_sq = v * v;
        }
        return;
    }
#endif
    i = 0;
    s = ((s16 **)D_80194C20)[port_char_idx(p->character)];
    do {
        v = *s;
        s++;
        p->points_a[i].radius = v;
        p->points_a[i].radius_sq = v * v;
        i++;
    } while (i < 14);
}

void fighter_angle_sectors_update_maybe_c(Player *, Player *) ALIAS("fighter_angle_sectors_update_maybe");
s32 sin_80111F04(u32 a) ALIAS("angle_sin");
s32 cos_80111F04(u32 a) ALIAS("angle_cos");
s16 clamp_abs_s16(s16 a0, s32 a1);
s32 step_excess_80111F04(s16, s16, s32) ALIAS("range_overshoot_maybe");
u32 angle_to_80111F04(s32, s32) ALIAS("angle_to_opponent");
void fighter_motion_hook_nop_c(Player *) ALIAS("fighter_motion_hook_nop");
void fighter_window_flag_set(Player *p);
void hand_pose_hit_request(Player *p, s32 arg);
s32 round_fight_or_end_test();
void hand_pose_reset_request_c(Player *, s32) ALIAS("hand_pose_reset_request");
s32 move_sound_index(u8 *p);
void h8_slots_send_state16(s32, s32);

/* Motion of the two fighters, one after the other: fall, dash toward the opponent (+0xDC), knock back (+0xEA), move
   push, slide (+0x130/+0x134), rotation modes (+0x10A), then flags of the frame (capsules, recovery, guard input,
   hand poses). */
void fighter_motion_update(Player *a, Player *b)
{
    Player *p;
    Player *opp;
    s32 i;
    s16 sp;
    s32 sum;
    s32 n;
    Move *m;
    u8 dash;
    s32 d;
    s32 ang;

    i = 0;
    p = a;
    opp = a;
    for (; i < 2; i++) {
        p->jump_landed = 0;
        p->landed = 0;
        p->unk_11E = 0;
        p = b;
    }
    fighter_angle_sectors_update_maybe_c(p, opp);

    for (i = 0, p = a, opp = b; i < 2; i++) {
        if (p->hit_freeze >= 0) {
            if (p->y < 0) {
                p->vel_y += 6;
                p->y += p->vel_y;
            } else {
                p->vel_y = 0;
                p->y = 0;
            }
        }

        dash = p->dash_state;
        if (dash == 1) {
            {
                s32 dd;
                u32 t;

                if (p->anim_frame >= p->pose_move->air_start) {
                    dd = p->pose_move->air_end - p->anim_frame;
                    if (dd == 0) {
                        dd = 1;
                    }
                    p->dash_state = 2;
                    if ((u32)fighters_distance > 0xC00) {
                        t = 0xC00;
                    } else {
                        t = fighters_distance;
                    }
                    sp = (s32)(t - 500) / dd;
                    p->dash_vx = sp * sin_80111F04(p->angle_opp) / 0x7FFF;
                    p->dash_vz = sp * cos_80111F04(p->angle_opp) / 0x7FFF;
                    p->root_follow_mode = 2;
                }
            }
        } else if (dash == 2) {
            p->x += p->dash_vx;
            p->z += p->dash_vz;
            if (p->anim_frame >= p->pose_move->air_end) {
                p->dash_state = 0;
                p->dash_vx = 0;
                p->dash_vz = 0;
                p->x = p->cur[0];
                p->z = p->cur[2];
            }
        }

        if (p->air_active != 0 && p->hit_freeze >= 0) {
            p->x += p->unk_0F2;
            p->z += p->air_speed;
            if (p->vel_y >= 0 && p->y >= -p->unk_0EE) {
                p->x = p->cur[0];
                p->y = 0;
                p->z = p->cur[2];
                if (p->air_reaction == 4) {
                    p->jump_landed = 1;
                } else {
                    p->landed = 1;
                }
                p->air_active = 0;
                p->unk_0F2 = 0;
                p->vel_y = 0;
                p->air_speed = 0;
                p->root_follow_mode = 2;
                p->unk_112 = 0;
            }
        } else {
            Move *m = p->move;

            if (m->air_start != 0 && p->anim_frame >= m->air_start - 1 && p->anim_frame <= m->air_end) {
                s16 push = m->push;

                if (push != 0) {
                    s32 x0 = p->x;
                    s32 z0 = p->z;

                    ((s32 *)D_802436C8)[i] += push * sin_80111F04(p->rot) / 0x7FFF;
                    ((s32 *)D_802436D0)[i] += push * cos_80111F04(p->rot) / 0x7FFF;
                    p->x -= ((s32 *)D_802436C8)[i] >> 8;
                    p->z -= ((s32 *)D_802436D0)[i] >> 8;
                    ((s32 *)D_802436C8)[i] += (p->x - x0) << 8;
                    ((s32 *)D_802436D0)[i] += (p->z - z0) << 8;
                }
            }
        }

        if (p->in_air == 0) {
            p->unk_0E6 = 0;
        }
#ifdef PORT_PS1
        if (p->character == PORT_CHAR_GON && p->got_hit_move != 0 && p->air_hits == 0) {
            if (p->in_air != 0) {               /* Gon borrows the falls of larger fighters, whose root is higher */
                s32 h = p->cur[1] + 0x80;

                if (h < 0)
                    p->y = h >> 1;
            } else
                p->y = 0;
        }
#endif
        if (p->turn_frames != 0) {
            p->turn_frames--;
            p->rot2 += p->turn_step;
            if (p->held == 1) {
                p->rot = p->rot2;
            }
        }

        sum = 0;
        if (p->push_duration > 0) {
            sum = p->push_velocity;
            p->push_duration--;
        }
        if (p->push_frames > 0) {
            p->push_frames--;
            sum += *FIELD(p, s16 *, 0x138)++;
            n = AS(s16, p->rep_count);
            if (n > 0) {
                sum += (n * 25 - (n - 1) * 5) * 2;
            }
        }
        if (sum != 0) {
            p->x += sum * sin_80111F04(p->push_angle) / 0x7FFF;
            p->z += sum * cos_80111F04(p->push_angle) / 0x7FFF;
        }

        switch (p->rot_mode) {
        case 0:
            p->rot2 = p->rot;
            break;
        case 1:
            {
                s16 cnt;
                s16 step;
                s16 v;

                cnt = p->move->active_start + 1 - p->anim_frame;
                if (cnt <= 0) {
                    cnt = 1;
                }
                step = clamp_abs_s16((s16)(p->heading - p->rot2) / cnt, 0x1555);
                v = step_excess_80111F04(step, p->unk_032, 0x7FFF);
                if (v != 0) {
                    p->rot_mode = 6;
                    step = v;
                }
                p->unk_032 += step;
                p->rot2 += step;
                p->rot = p->rot2;
                if (p->anim_frame >= p->move->active_start) {
                    p->rot_mode = 6;
                }
            }
            break;
        case 2:
        case 3:
            if (opp->unk_144 != 0 && p->unk_104 != 0 && p->move_tick < 9) {
                goto turn_to_opp;
            }
            {
                s16 cnt;
                s16 lim;
                s16 step;
                s16 v;

                cnt = p->move->active_start + 1 - p->anim_frame;
                if (cnt <= 0) {
                    cnt = 1;
                }
                if (p->in_air != 0) {
                    lim = 1;
                } else if (p->move_tick >= 8) {
                    lim = 14;
                } else {
                    lim = 3;
                }
                lim = lim * 0xFFFF / 360;
                {
                    s32 three = 3;

                    if (p->rot_mode == three) {
                        lim >>= 1;
                    }
                }
                step = clamp_abs_s16((s16)(p->angle_opp - p->rot2) / cnt, lim);
                v = ((s16 (*)(s16, s16, s32))step_excess_80111F04)(step, p->unk_032, 0x5555);
                if (v != 0) {
                    p->rot_mode = 6;
                    step = v;
                }
                p->unk_032 += step;
                p->rot2 += step;
                if (p->anim_frame >= p->move->active_start) {
                    p->rot_mode = 6;
                }
            }
            break;
        case 4:
            if (p->turn_frames != 0) {
                break;
            }
            if (opp->unk_144 != 0 && p->unk_104 != 0) {
                break;
            }
            {
                s16 cnt;
                s16 lim;
                s16 step;
                s16 v;

                cnt = p->move->active_start + 1 - p->anim_frame;
                if (cnt <= 0) {
                    cnt = 1;
                }
                step = (s16)(p->angle_opp - p->rot2) / cnt;
                if (p->in_air != 0) {
                    lim = 1;
                } else if (p->move_tick >= 8) {
                    lim = 3;
                } else {
                    lim = 2;
                }
                step = clamp_abs_s16(step, (s16)(lim * 0xFFFF / 360));
                v = step_excess_80111F04(step, p->unk_032, 0xE38);
                if (v != 0) {
                    p->rot_mode = 6;
                    step = v;
                }
                p->unk_032 += step;
                p->rot2 += step;
                if (p->anim_frame >= p->move->active_start) {
                    p->rot_mode = 6;
                }
            }
            break;
        case 5:
            if (opp->unk_144 != 0 && p->unk_104 != 0 && p->move_tick < 9) {
            turn_to_opp:
                p->turn_frames = p->move->active_start - p->anim_frame;
                if (p->turn_frames <= 0) {
                    p->turn_frames = 1;
                }
                p->turn_step = (s16)(p->angle_opp - p->rot2) / p->turn_frames;
                p->turn_step = clamp_abs_s16(p->turn_step, 0x9F4);
                p->rot_mode = 14;
                break;
            }
            {
                s16 cnt;
                s16 lim;
                s16 step;
                s16 v;

                cnt = p->move->active_start + 1 - p->anim_frame;
                if (cnt <= 0) {
                    cnt = 1;
                }
                if (p->in_air != 0) {
                    lim = 4;
                } else if (p->move_tick >= 8) {
                    lim = 100;
                } else {
                    lim = 3;
                }
                step = clamp_abs_s16((s16)(p->angle_opp - p->rot2) / cnt, (s16)(lim * 0xFFFF / 360));
                v = step_excess_80111F04(step, p->unk_032, 0x9554);
                if (v != 0) {
                    p->rot_mode = 6;
                    step = v;
                }
                p->unk_032 += step;
                p->rot2 += step;
                if (p->anim_frame >= p->move->active_start) {
                    p->rot_mode = 6;
                }
            }
            break;
        case 6:
            {
                s32 f;

                if (p->attack_damage != 0 && p->move->air_start != 0 && p->in_air == 0
                    && p->anim_frame >= p->move->active_end) {
                    p->turn_frames = 0;
                    p->turn_step = 0;
                    break;
                }
                {
                    Move *m = p->move;

                    if (p->anim_frame > m->active_start) {
                        f = p->anim_frame - m->active_start;
                        if (f % 5 == 0 && p->opp_angle_diff <= 0x5555) {
                            if (m->frames - p->anim_frame >= 6) {
                                p->turn_frames = m->frames - p->anim_frame;
                            } else {
                                p->turn_frames = 5;
                            }
                            if (p->turn_frames < 0) {
                                p->turn_frames = 0;
                                break;
                            }
                            p->turn_step = (s16)(p->heading - p->rot2) / p->turn_frames;
                            p->turn_step = clamp_abs_s16(p->turn_step, 0x222);
                        }
                    }
                }
            }
            break;
        case 7:
            {
                s32 len;
                s32 f;
                s16 diff;
                s32 t;

                u8 *mm = ((u8 *)p->move);

                if (mm[0x1A] != 0) {
                    len = mm[0x1A];
                } else {
                    len = mm[0x18];
                }
                f = p->anim_frame;
                if (f > len) {
                    break;
                }
                t = AS(u16, p->heading);
                ang = AS(u16, p->rot2);
                t -= ang;
                diff = t;
                if (len == 0) {
                    len = 1;
                }
                p->rot2 += clamp_abs_s16(diff * f / len, 0x38E);
            }
            break;
        case 8:
            {
                s32 cnt;
                s32 lim;

                cnt = p->move_tick;
                lim = 8;
                if (cnt > 8) {
                    cnt = lim;
                }
                if (cnt > lim) {
                    break;
                }
                d = AS(u16, p->heading);
                d -= AS(u16, p->rot2);
                d <<= 16;
                d >>= 16;
                p->rot2 += clamp_abs_s16(d * cnt / lim, 0x71C);
            }
            break;
        case 9:
            if ((u32)fighters_distance < 0x4B0) {
                break;
            }
            {
                s32 dx;
                s32 dz;
                s32 diff;
                s32 t;

                dx = p->opp_x - p->cur[0];
                dz = p->opp_z - p->cur[2];
                ang = angle_to_80111F04(dz, dx);
                d = AS(u16, p->rot) - ang;
                if ((s16)d >= 0) {
                    diff = d;
                } else {
                    diff = ~d;
                }
                if ((u16)diff >= 0x4000) {
                    t = ang - 0x8000;
                } else {
                    t = ang;
                }
                p->rot += clamp_abs_s16((s16)(t - p->rot) * p->anim_frame / p->move->frames, 0x5B0);
                p->reanchor_pending = 1;
                p->rot2 = p->rot;
            }
            break;
        case 10:
            {
                s32 f;
                s16 r;
                s32 q;

                f = p->anim_frame;
                if (p->move->frames < f) {
                    break;
                }
                if (p->table == 7 && p->unk_02E == 2) {
                    if (AS(s16, p->unk_020) < 0) {
                        r = 0x71C;
                    } else {
                        r = -0x71C;
                    }
                } else if (AS(s16, p->unk_020) < 0) {
                    r = -0x11C7;
                } else {
                    r = 0x11C7;
                }
                q = r * f / p->move->frames;
                p->reanchor_pending = 1;
                p->rot = p->heading + q;
                p->rot2 = p->rot;
            }
            break;
        case 12:
            {
                s32 cnt;
                s32 lim;

                cnt = p->move_tick;
                lim = 8;
                if (cnt > 8) {
                    cnt = lim;
                }
                if (cnt > lim) {
                    break;
                }
                d = p->unk_03C;
                d -= AS(u16, p->rot2);
                d <<= 16;
                d >>= 16;
                p->rot2 += clamp_abs_s16(d * cnt / lim, 0x71C);
                p->rot = p->rot2;
            }
            break;
        case 13:
            {
                s32 cnt;
                s32 lim;

                cnt = p->move_tick;
                lim = 8;
                if (cnt > 8) {
                    cnt = lim;
                }
                if (cnt > lim) {
                    break;
                }
                d = p->unk_03E;
                d -= AS(u16, p->rot2);
                d <<= 16;
                d >>= 16;
                p->rot2 += clamp_abs_s16(d * cnt / lim, 0x71C);
                p->rot = p->rot2;
            }
            break;
        case 11:
        case 14:
            break;
        }
        p = b;
        opp = a;
    }

    for (i = 0, p = a, opp = b; i < 2; i++) {
        if (p->unk_144 > 0) {
            p->unk_144--;
        }
        if (p->hit_cooldown > 0) {
            p->hit_cooldown--;
        }
        {
            u8 *mc = ((u8 *)p->move);

            if (p->anim_frame >= mc[0x2C] && p->anim_frame <= mc[0x2D]) {
                if (mc[0x2A] != 0) {
                    p->n_capsules = 2;
                } else {
                    p->n_capsules = 1;
                }
            } else {
                p->n_capsules = 0;
            }
        }
        if (p->air_hits != 0
            || (p->anim_frame >= p->move->air_start
                && p->anim_frame <= p->move->air_end)) {
            p->in_air = 1;
        } else {
            p->in_air = 0;
        }
        if (p->anim_frame == p->move->air_end && p->hold_at_frame == -1
            && p->anim_frame != 1 && p->root_follow_mode != 2) {
            if (p->hit_this_move != 0 && p->air_reaction != 4
                && (p->window_kind_maybe == 9 || (AS(s32, p->move_attr) & 4))) {
                p->landed = 1;
                p->unk_112 = 0;
            } else {
                p->jump_landed = 1;
            }
        }
        if (p->recover_frames != 0) {
            p->recover_frames--;
            if (p->recover_frames < 0) {
                p->recover_frames = 0;
            }
            if (p->got_hit != 0) {
                p->recover_frames = 0;
            }
        }
        if (p->recover_frames < 31 && p->knock_accum != 0) {
            s32 dec;
            s32 in;

            p->knock_accum--;
            in = p->history[p->history_pos];
            dec = 0;
            if (in & 0x20) {
                dec = 3;
            } else if (in & 0xF0) {
                dec = 1;
            }
            p->knock_accum -= dec;
            if (p->knock_accum < 0) {
                p->knock_accum = 0;
            }
        }
        if (p->attack_damage != 0) {
            s32 hi;
            s32 lo;

            hi = p->move->active_start;
            lo = hi - 3;
            if (lo < 0) {
                lo = 1;
            }
            if (p->anim_frame >= lo && p->anim_frame <= hi) {
                p->unk_11E = 1;
            }
        }
        if (p->move->flags & 4) {
            p->unk_11E = 1;
        }
#ifdef PORT_PS1
        if (p->character == PORT_CHAR_GON && opp->character != PORT_CHAR_GON)
            p->unk_11E = 1;
#endif

        m = p->move;
        if (m->flags & 0x40) {
            s32 bt;

            bt = p->history[p->history_pos] & 0xF;
            if (p->unk_3E6 < 3 && D_80243526 != 0) {
                if (bt == 4 || bt == 5) {
                    AS(s32, p->move_attr) = 0x1052;
                    p->hit_level = (u16)p->move_attr & 0x18;
                } else if (bt == 1 || bt == 2) {
                    AS(s32, p->move_attr) = 0x2829;
                    p->hit_level = (u16)p->move_attr & 0x18;
                }
            } else if (bt == 4) {
                AS(s32, p->move_attr) = 0x1052;
                p->hit_level = (u16)p->move_attr & 0x18;
            } else if (bt == 1) {
                AS(s32, p->move_attr) = 0x2829;
                p->hit_level = (u16)p->move_attr & 0x18;
            }
        } else if (m->flags & 0x100) {
            switch (p->history[p->history_pos] & 0xF) {
            case 5:
                AS(s32, p->move_attr) = 0x1952;
                break;
            case 2:
                AS(s32, p->move_attr) = 0x3129;
                break;
            case 4:
                AS(s32, p->move_attr) = 0x1052;
                break;
            case 3:
                AS(s32, p->move_attr) = 0x2021;
                break;
            case 6:
            case 7:
            case 8:
            case 9:
            default:
                AS(s32, p->move_attr) = 0x842;
                break;
            case 1:
                AS(s32, p->move_attr) = 0x2829;
                break;
            }
            p->hit_level = (u16)p->move_attr & 0x18;
        } else if (p->unk_106 != 0) {
            s32 bt;

            bt = p->history[p->history_pos] & 0xF;
            if (bt == 4) {
                AS(s32, p->move_attr) = 0x1052;
                p->hit_level = (u16)p->move_attr & 0x18;
            } else if (bt == 1) {
                AS(s32, p->move_attr) = 0x2829;
                p->hit_level = (u16)p->move_attr & 0x18;
            } else {
                AS(s32, p->move_attr) = (s16)m->attrs;
                p->hit_level = (u16)p->move_attr & 0x18;
                if ((AS(s32, p->move_attr) & 0x100) && !(p->unk_3E6 < 3 && D_80243526 != 0)) {
                    AS(s32, p->move_attr) &= ~0x18;
                    p->hit_level &= ~0x18;
                }
            }
        }

        if (p->in_air != 0 || p->opp_angle_diff >= 0x4000) {
            p->hit_level = 0;
        } else {
            p->hit_level = (u16)p->move_attr & 0x18;
        }

        fighter_motion_hook_nop_c(p);
        fighter_window_flag_set(p);
        if (p->got_hit != 0) {
            hand_pose_hit_request(p, 10);
        } else if (p->unk_10B == 0) {
            if (p->anim_new != 0 && p->attack_damage == 0 && p->got_hit_move == 0
                && round_fight_or_end_test() != 0) {
                hand_pose_reset_request_c(p, 10);
            }
            if (p->attack_damage != 0 && p->move->active_start - p->anim_frame < 8
                && p->move->limbs[0] < 12) {
                hand_pose_reset_request_c(p, 10);
            }
        }
        if (p->anim_new != 0) {
            s32 r = move_sound_index((u8 *)p);

            if (r != 0) {
                h8_slots_send_state16(p->slot, r - 1);
            }
        }
        if (p->hit_freeze < 0) {
            p->unk_12CC = 1;
        } else {
            p->unk_12CC = 0;
        }
        if (p->got_hit_move == 0 && p->in_air != 0) {
            p->unk_1214 = 1;
        } else {
            p->unk_1214 = 0;
        }
        if (p->got_hit != 0 || opp->got_hit != 0) {
            p->unk_14A = 0;
        } else if (p->unk_14A != 0) {
            p->hit_level &= ~0x18;
            p->unk_14A--;
            if (p->unk_14A < 0) {
                p->unk_14A = 0;
            }
        }
        if (p->in_air != 0) {
            p->rep_timer = 0;
        }
        if (p->rep_timer > 0) {
            p->rep_timer--;
        } else {
            p->rep_timer = 0;
        }
        if (p->rep_timer == 0) {
            AS(s16, p->rep_count) = 0;
        }
        p = b;
        opp = a;
    }
}

s16 vec_atan2(s32, s32);

void fighter_angle_sectors_update_maybe(Player *p, Player *q)
{
    Player *a;
    Player *b;
    s32 k;
    s32 i;
    s32 v;
    s32 w;
    u16 d;
    s32 e;
    s32 f;
    s32 e2;
    s32 f2;
    s32 x;
    s32 y;
    s32 z;
    u16 h;
    s32 m;

    i = 0;
    a = p;
    b = q;
    do {
        AS(u16, a->unk_02A) = d = AS(u16, a->rot2) - AS(u16, a->angle_opp);
        AS(u16, a->unk_02E) = h = d + 0x2000;
        if (h < 0x4000) {
            AS(u16, a->unk_02E) = 0;
        } else if ((s16)h >= 0) {
            AS(u16, a->unk_02E) = 1;
        } else if (h <= 0xBFFF) {
            AS(u16, a->unk_02E) = 2;
        } else {
            AS(u16, a->unk_02E) = 3;
        }
        AS(u16, a->opp_angle_diff) = AS(u16, a->unk_02A);
        if ((s16)AS(u16, a->opp_angle_diff) < 0) {
            AS(u16, a->opp_angle_diff) = 0xFFFF - AS(u16, a->opp_angle_diff);
        }
        if ((u32)fighters_distance > 0x200) {
            if (AS(u16, a->opp_angle_diff) < 0x4000) {
                a->heading = AS(u16, a->angle_opp);
            } else {
                z = -0x8000;
                a->heading = AS(u16, a->angle_opp) + z;
            }
        }
        k = 4;
        v = vec_atan2(a->cur[0] - b->cur[0], a->cur[2] - b->cur[2])
            - *(s32 *)(stage_camera + k);
        a->unk_038 = v % 0x1000;
        if (a->unk_038 < 0) {
            a->unk_038 += 0x1000;
        }
        z = AS(u16, a->rot2) - a->unk_034;
        f = z;
        if ((s16)z < 0) {
            f = 0;
            f = 0xFFFF - z;
        }
        x = a->unk_034;
        if ((u16)f >= 0x4000) {
            x = 0;
            x = a->unk_034 - 0x8000;
        }
        AS(s16, a->unk_03C) = x;
        y = AS(s16, a->unk_034) - 0x4000;
        y %= 0x10000;
        w = AS(u16, a->rot2) - y;
        f = w;
        if ((s16)w < 0) {
            f = 0;
            f = 0xFFFF - w;
        }
        if ((u16)f >= 0x4000) {
            y -= 0x8000;
        }
        AS(s16, a->unk_03E) = y;
        k = 4;
        e = *(s32 *)(stage_camera + k);
        w = e;
        if (e < 0) {
            w = e + 0xFFF;
        }
        w >>= 12;
        w <<= 12;
        w = e - w;
        z = (0x400 - w) * 16;
        e = z % 0x10000;
        m = AS(u16, a->rot2) - e;
        z = m;
        m += 0x2000;
        if ((u16)m < 0x4000) {
            AS(u16, a->unk_040) = 0;
        } else if ((s16)m >= 0) {
            AS(u16, a->unk_040) = 1;
        } else if ((u16)m <= 0xBFFF) {
            AS(u16, a->unk_040) = 2;
        } else {
            AS(u16, a->unk_040) = 3;
        }
        if ((s16)(z + 0x4000) >= 0) {
            a->unk_042 = 0;
        } else {
            a->unk_042 = 2;
        }
        m = z + 0x1000;
        if ((u16)m < 0x2000) {
            a->unk_044 = 0;
        } else if ((u16)m < 0x4000) {
            a->unk_044 = 1;
        } else if ((u16)m < 0x6000) {
            a->unk_044 = 2;
        } else if ((s16)m >= 0) {
            a->unk_044 = 3;
        } else if ((u16)m <= 0x9FFF) {
            a->unk_044 = 4;
        } else if ((u16)m <= 0xBFFF) {
            a->unk_044 = 5;
        } else if ((u16)m <= 0xDFFF) {
            a->unk_044 = 6;
        } else {
            a->unk_044 = 7;
        }
        i++;
        a = q;
        b = p;
    } while (i < 2);
}

void fighter_motion_hook_nop(void)
{
}

void fighter_window_flag_set(Player *p)
{
    Move *m;

    switch (p->window_kind_maybe) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        break;
    case 9:
        m = p->move;
        if (m->air_start != 0) {
            if (p->anim_frame >= m->air_start) {
                AS(s32, p->move_attr) = AS(s32, p->move_attr) | 4;
            }
        }
        break;
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
        break;
    }
}

s32 range_overshoot_maybe(s16 a, s16 b, s32 lim)
{
    s32 ab;
    s16 r;

    ab = b >= 0 ? b : -b;
    if (a >= 0 ? lim < ab + a : lim < ab - a) {
        if (b >= 0) {
            r = lim - b;
        } else {
            r = b + lim;
        }
        if (a < 0) {
            return -r;
        }
        return r;
    }
    return 0;
}

s16 clamp_abs_s16(s16 a0, s32 a1)
{
    if (a0 < 0) {
        a1 = -a1;
        if (a0 >= a1) {
            return a0;
        }
        return a1;
    }
    if (a1 < a0) {
        return a1;
    }
    return a0;
}

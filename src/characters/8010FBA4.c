/* Characters: functions 8010FBA4-80110000 of the arcade program. */
#include "common.h"

void fighter_blend_slot_hold_clear_all(void)
{
    s32 i;
    u8 *p;

    i = 4;
    p = D_802E05D8;
    p += 0x10;
    do {
        *(s32 *)p = 0;
        i--;
        p -= 4;
    } while (i >= 0);
}

void fighter_blend_slot_hold_set(Player *p)
{
    ((s32 *)D_802E05D8)[p->slot] = 5;
}

void life_ratio_update_maybe(Player *, Player *);
void round_winner_set(Player *, Player *);
void round_end_kind_set(Player *, Player *);
s32 round_ko_replay_step(Player *, Player *);
void replay_request_run(void);
void round_end_flags_set(Player *, Player *);
s32 round_end_test(Player *, Player *);
void round_win_pose_start(Player *, Player *);
void round_timeup_end_pose_set(Player *, Player *);
void round_losers_move_start(Player *, Player *);
void fighter_sound_script_reset(Player *);
void hit_fx_clear(void);
void fx_scatter_init_maybe(void);
void sound_channels_arm(void);
void player_join_timers_clear(void);
void player_pair_life_save(Player *, Player *);
void side_pad_flags_update(void);
#ifdef PORT_PS1
#define round_end_partner_load_step rules_code.win_load     /* who takes the win pose: a rule of the mode (port/rules.c) */
#else
s32 round_end_partner_load_step(Player *, Player *, s32);
#endif
void tag_entrance_flag_clear_maybe(void);
void apply_pending_character_changes(void);
void pick_pair_state(Player *, Player *);
void pick_pair_override_flag_set(s32);
void namco_io_pair_hit_check(Player *, Player *);
void players_blend_reset_all(void);
s32 fight_pad_pressed(void);

/* The u16 at +0x14A of a Player. */
typedef struct { u8 pad[0x14A]; u16 f; } S14A;

void round_phase_step(Player *arg0, Player *arg1)
{
    s32 temp;
    s32 v;
    s32 a;
    s32 b;
    u8 st;
    u8 *p;

    D_80242F00 = 0;
    D_80242F04 = D_8024358E & 1;
    if (round_phase >= 2) {
        round_phase_frames++;
    }
    switch (round_phase) {
    case 0:
        temp = round_frame[0] + 1;
        round_frame[0] = temp;
        if (round_no == 1) {
            if (temp >= 0x97)
                goto set1;
            break;
        }
        if (temp < 0x5B)
            break;
    set1:
        arg1->unk_10E = 1;
        arg0->unk_10E = 1;
        round_phase = 1;
        break;
    case 1:
        round_frame[0] += 1;
        if ((D_802435DC = round_end_test(arg0, arg1)) == 0) {
            {
                s32 *q = (s32 *)D_802FE218;
                a = D_802434E0;
                b = q[0x34 / 4];
                D_802434E0 = a - 1;
                q[0x34 / 4] = b + 1;
            }
            break;
        }
        if (arg0->hit_this_frame == 0) {
            arg0->move_rec = 0;
            arg0->move_frame = arg0->move->frames;
        }
        if (arg1->hit_this_frame == 0) {
            arg1->move_rec = 0;
            arg1->move_frame = arg1->move->frames;
        }
        life_ratio_update_maybe(arg0, arg1);
        round_end_flags_set(arg0, arg1);
        round_winner_set(arg0, arg1);
        pick_pair_state(arg0, arg1);
        player_pair_life_save(arg0, arg1);
        p = D_802FE218;
        if (p[0x27] != 0) {
            if (D_802FE218[0] == 0 && ((p[0x23] >> p[0x29]) & 1)) {
                D_80243574 = 1;
                player_join_timers_clear();
            }
        }
        round_timeup_end_pose_set(arg0, arg1);
        if (round_end_flags & 1) {
            round_phase_timeout = 0x5A;
            arg1->unk_10E = 0;
            arg0->unk_10E = 0;
        } else {
            round_phase_timeout = 0xF0;
        }
        round_phase = 2;
        apply_pending_character_changes();
        round_phase_advance = 0;
        break;
    case 2:
        if ((round_end_flags & 1) || (arg0->unk_3E6 >= 3)) {
            if ((arg0->move_attr & 4) && arg0->life != 0 &&
                arg0->round_result > 0) {
                arg0->unk_10E = 2;
                arg0->knock_accum = 0;
                { s32 o = arg0->history_pos * 2; *(s16 *)((u8 *)arg0 + o + 0x404) = 8; }
            } else {
                arg0->unk_10E = 0;
            }
        }
        if ((round_end_flags & 1) || (arg1->unk_3E6 >= 3)) {
            if ((arg1->move_attr & 4) && arg1->life != 0 &&
                arg1->round_result > 0) {
                arg1->unk_10E = 2;
                arg1->knock_accum = 0;
                { s32 o = arg1->history_pos * 2; *(s16 *)((u8 *)arg1 + o + 0x404) = 8; }
            } else {
                arg1->unk_10E = 0;
            }
        }
        if (round_end_flags & 1) {
            if (round_phase_frames == 0xA0) {
                pick_pair_override_flag_set(1);
                replay_request = 1;
                replay_request_run();
                round_phase_advance = 1;
            } else if (round_phase_frames == 0x32 &&
                       (round_no >= (s32)rounds_max ||
                        arg0->round_wins >= (s32)rounds_to_win ||
                        arg1->round_wins >= (s32)rounds_to_win)) {
                namco_io_pair_hit_check(arg0, arg1);
            }
        } else {
            if (round_end_flags & 0x1E) {
                if (D_80243522[0] != 0) {
                    if (round_phase_frames >= 0x78) {
                        round_phase_advance = 1;
                    }
                } else {
                    round_phase_advance = round_ko_replay_step(arg0, arg1);
                }
            } else {
                if (round_phase_frames >= 0x258) {
                    round_phase_advance = 1;
                }
            }
        }
        if (round_phase_advance == 0) {
            break;
        }
        arg1->unk_10E = 0;
        arg0->unk_10E = 0;
        fighter_sound_script_reset(arg0);
        fighter_sound_script_reset(arg1);
        sound_channels_arm();
        round_phase = 3;
        D_80243BD0 = 0;
        /* fall through */
    case 3:
        st = D_8024356C[0];
        if (st == 7 &&
            (arg0->unk_3E6 >= 3 || arg1->unk_3E6 >= 3)) {
            p = D_802FE218;
            if (p[0x27] != 0 && ((fight_human_mask >> p[0x28]) & 1)) {
                replay_request = 2;
                replay_request_run();
                round_phase = st;
                break;
            }
        }
        pose_blend_hold_maybe[0] = 2;
        hit_fx_clear();
        fx_scatter_init_maybe();
        fighter_sound_script_reset(arg0);
        fighter_sound_script_reset(arg1);
        p = D_802FE218;
        if (p[0x27] != 0 && !((fight_human_mask >> p[0x28]) & 1)) {
            if (round_end_partner_load_step(arg0, arg1, 1) == 0) {
                break;
            }
            round_losers_move_start(arg0, arg1);
        } else {
            if (round_end_partner_load_step(arg0, arg1, 0) == 0) {
                break;
            }
            round_win_pose_start(arg0, arg1);
        }
        round_end_kind_set(arg0, arg1);
        players_blend_reset_all();
        round_phase += 1;
        /* fall through */
    case 5:
        pose_blend_hold_maybe[0] = 2;
        round_phase_timeout = 0x12C;
        ((S14A *)arg1)->f = 0;
        ((S14A *)arg0)->f = 0;
        round_phase_frames = 0;
        round_phase_advance = 0;
        round_phase += 1;
        if (D_802FE21E[0] != 0) {
            arg0->life = arg0->unk_3E0;
            arg1->life = arg1->unk_3E0;
        }
        /* fall through */
    case 6:
        pose_blend_hold_maybe[0] = 2;
        if (round_kind == 4) {
            if (round_phase_frames == 0x4B) {
                round_phase_advance = 1;
            }
        } else if ((u32)(round_kind - 8) < 2U) {
            if (round_phase_frames == 0x3C) {
                round_phase_advance = 1;
            }
        } else if (round_kind == 7) {
            if (arg0->anim_frame >= arg0->move->frames - 1) {
                round_phase_advance = 1;
            }
            if (arg1->anim_frame >= arg1->move->frames - 1) {
                round_phase_advance = 1;
            }
        }
        round_phase_timeout -= 1;
        if (round_phase_timeout < 0) {
            round_phase_timeout = 0;
        }
        if (round_phase_advance != 0 || round_phase_timeout <= 0 ||
            (D_802FE218[0x27] == 0 && D_802435C4 != 0 && round_phase_frames >= 2) ||
            ((fight_human_mask != 3 || D_80243520 == 0) && (fight_pad_pressed() & 0x8000))) {
            side_pad_flags_update();
            tag_entrance_flag_clear_maybe();
            round_phase = round_phase + 1;
        }
        break;
    case 7:
    default:
        break;
    }
}

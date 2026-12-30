/* Arcade program, 800F9828 to 800FA9DC: match loading, start of a round, one frame of a match. */
#include "common.h"

/* Integer square root (Newton, starting from a power of two). */
u32 isqrt(u32 n)
{
    u32 r = 1, x;
    if (n == 0)
        return 0;
    x = n;
    while (r < x) {
        r <<= 1;
        x >>= 1;
    }
    do {
        x = r;
        r = (n / x + x) >> 1;
    } while (r < x);
    return x;
}

void fighter_character_set(Player *p, s32 a, s32 b);
void check_special_character_pick(Player *p);
s32 fighter_tex_load(s32 a, s16 b, s32 c, s32 d);
void fighter_model_load(s32 a, s32 b);
void set_character_extra_parts(Player *p);
void fighter_scroll_tiles_vram_add(Player *p);
void effects_bind_load_entry(s32 a, s32 b, Player *p);
void mokujin_pick_moveset(Player *p);
void move_ptrs_fill(Player *p);
void fighter_hurt_radii_init(Player *p);
void fighter_tex_layout_set(s32 a, s32 b, s32 c);
void char_models_load(s32 a, s32 b, s32 c);
s16 fighter_move_key(s16 n);
void shadow_matrix_init(s32 a0);
void text_wins_set(void);
void init_percent_table(void);
s32 percent_of_base(s32 a);
void fighter_move_history_clear(Player *p);
void replay_mode_set(s32 a0);
void hit_fx_load_sets(void);
void effects_bind_entry_and_reset(s32 a, s32 b, s32 c);
void ui_images_load(void);
void text_glyph_table_init(void);
void loading_screen_load_images(void);
void stage_light_record_apply(s32 arg0);
void stage_load(u16 a);
void stage_post_load_init(void);
void effects_slot_pick(s16 a);
void display_buffer_clear(void);
void draw_lock_set(s32 a0);
s32 side_start_fighter_index_get(s32 a);
void side_name_blink_reset_pair(void);
void slot_timer_clear(void);

/* The last opponent, without a partner, has more life; not in 1 ON 1, where everybody is alone. */
#ifdef PORT_PS1
#define UNKNOWN_STRONG (!port_one)
#else
#define UNKNOWN_STRONG 1
#endif

/* Loads the four fighters of a match (textures, models, moves, effects), then resets the round counters */
void match_load(s32 arg0, s32 arg1)
{
    s32 r[2];
    Player *p;
    s32 i;
    s32 *s2;
    s32 *base;
    s32 *t;
    s32 *s4;
    s32 k;
    s32 *c;
    s32 *d;
    s32 *e;
    s32 l0, l1, l2, l3;
    u16 v;
    s32 v2;
    s32 r1v;

    side_name_blink_reset_pair();
#ifdef PORT_PS1
    port_rules_load();
    sound_release();
    moves_ps1_match_reset();
    anims_ps1_match_reset();
    (void)mokujin_styles_draw();
    unknown_styles(0);
#endif
    draw_lock_set(1);
    D_80243C10 = 0;
    D_80243C14 = 0;
    r[0] = side_start_fighter_index_get(0);
    r1v = side_start_fighter_index_get(1);
    i = 0;
    {
        s32 *T = (s32 *)char_select;
        s2 = T;
    }
    base = s2;
    s4 = s2;
    r[1] = r1v;
    s2[9] = r[1];
    s2[8] = r[0];
    s2[11] = r[1] ^ 1;
    s2[10] = r[0] ^ 1;
    slot_timer_clear();
    p = players;
loop:
    fighter_character_set(p, s4[0], s4[4]);
    check_special_character_pick(p);
#ifdef PORT_PS1
    mokujin_pick_moveset(p);
    moves_ps1_preload_table(p->table);
    cd_pack(CD_PACK_FIGHTERS + p->charno);
#endif
    *(s32 *)((i << 2) + (s32)D_802435A8) = fighter_tex_load(i, p->charno, 0, 0x17);
    fighter_model_load(i, 0);
    set_character_extra_parts(p);
    k = i * 8;
    if (p->unk_11FC != 0)
        fighter_scroll_tiles_vram_add(p);
    effects_bind_load_entry(i, 0, p);
#ifdef PORT_PS1
    if (port_one) {             /* a copy of the first: the same tables, nothing else to load */
        moves_ps1_preload_table(p->table);
        goto placed;
    }
#endif
    fighter_character_set(p, s4[1], s4[5]);
    check_special_character_pick(p);
#ifdef PORT_PS1
    mokujin_pick_moveset(p);
    moves_ps1_preload_table(p->table);
    cd_pack(CD_PACK_FIGHTERS + p->charno);
#endif
    do {
    *(s32 *)((i << 2) + (s32)D_802435A8) = fighter_tex_load(i + 2, p->charno, 0, 0x17);
    fighter_model_load(i, 1);
    } while (0);
    set_character_extra_parts(p);
    if (p->unk_11FC != 0)
        fighter_scroll_tiles_vram_add(p);
    effects_bind_load_entry(i, 1, p);
#ifdef PORT_PS1
    /* the sword glow of the fighter at rest, which would otherwise be read at the tag change */
    t = (s32 *)((s2[10] * 4 + k) + (s32)base);
    fighter_character_set(p, t[0], t[4]);
    mokujin_pick_moveset(p);
    fighter_tex_layout_set(i, s2[10], 0);
placed:
#endif
    t = (s32 *)((s2[8] * 4 + k) + (s32)base);
    fighter_character_set(p, t[0], t[4]);
    s4 += 2;
    mokujin_pick_moveset(p);
    move_ptrs_fill(p);
    fighter_hurt_radii_init(p);
    fighter_tex_layout_set(i, s2[8], 0);
    p++;
    char_models_load(i, s2[8], 0);
    s2++;
    i++;
    if (i < 2)
        goto loop;
#ifdef PORT_PS1
    moves_ps1_match_build();
    cd_pack(CD_PACK_END);
    port_shadows_rebuild();
#endif

    round_no = 0;
    v = D_802FE23A[4] + 1;
    rounds_to_win = v;
    if (v >= 6)
        rounds_to_win = 5;
    p = players;
    rounds_max = rounds_to_win * 2 - 1;
    p->table = fighter_move_key(p->table);
    p[1].table = fighter_move_key(p[1].table);

    do {
    if ((s16)arg0 == 0) {
        p->unk_3E6 = arg0 + 1;
    } else if ((s16)arg0 > 0) {
        p->unk_3E6 = (s16)arg0 * 2 + 1;
    }
    if ((s16)arg1 == 0) {
        D_802A0D3E[0] = arg1 + 2;
    } else if ((s16)arg1 > 0) {
        D_802A0D3E[0] = (s16)arg1 * 2 + 2;
    }
    } while (0);

    shadow_matrix_init(stage_id);
    c = (s32 *)char_select;
    text_wins_set();
#ifdef PORT_PS1
    port_lives_set(c);
#else
    init_percent_table();

    c[20] = percent_of_base(c[0]);
    c[22] = percent_of_base(c[2]);
    c[21] = percent_of_base(c[1]);
    ((volatile s32 *)c)[23] = percent_of_base(c[3]);
#endif
    v2 = *(volatile s32 *)char_select;
    if (UNKNOWN_STRONG && v2 == 0x21 && c[1] == v2) {
        c[21] = 1;
        c[20] = c[20] << 1;
    }
    d = (s32 *)char_select;
    if (UNKNOWN_STRONG && d[2] == 0x21 && d[3] == d[2]) {
        d[23] = 1;
        d[22] = d[22] << 1;
    }
    {
    Player *q = players;
    e = (s32 *)char_select;
    l0 = e[20];
    l2 = e[22];
    l1 = e[21];
    l3 = e[23];
    e[24] = 100;
    e[26] = 100;
    e[25] = 100;
    e[27] = 100;

    q[1].round_wins = 0;
    q->round_wins = 0;
    q->unk_048[1] = 0;
    q->unk_048[0] = 0;
    q[1].unk_048[1] = 0;
    q[1].unk_048[0] = 0;
    q->unk_04C[1] = 0;
    q->unk_04C[0] = 0;
    q[1].unk_04C[1] = 0;
    q[1].unk_04C[0] = 0;

    e[16] = l0;
    e[18] = l2;
    e[17] = l1;
    e[19] = l3;
    e[12] = l0;
    e[14] = l2;
    e[13] = l1;
    e[15] = l3;

    q->life = l0;
    q[1].life = l2;
    q->unk_3D4 = l0;
    q[1].unk_3D4 = l2;
    q->life_max = l0;
    q[1].life_max = l2;

    fighter_move_history_clear(q);
    fighter_move_history_clear(q + 1);
    }
    replay_mode_set(1);
    hit_fx_load_sets();
    effects_bind_entry_and_reset(0, 0, 0);
    effects_bind_entry_and_reset(1, 0, 0);
    ui_images_load();
    text_glyph_table_init();
    loading_screen_load_images();
    stage_light_record_apply(stage_id);
    stage_load(stage_id);
    stage_post_load_init();
    effects_slot_pick((s16)stage_id);
#ifdef PORT_PS1
    /* fills both scratch buffers: no use of port_scratch_hi() before the first round */
    anims_ps1_match_preload();
    sound_match_load();
#endif
    display_buffer_clear();
    draw_lock_set(0);
}

#ifdef PORT_PS1
extern u8 mokujin_wait;                 /* src/port/memory.c */
void ui_text(const char *fmt, ...) __asm__("text_printf");

/* Before each round but the first: a new style for Mokujin / Tetsujin. The moves of the four fighters are loaded
 * again, as by match_load(), and the animations that the new style adds (anims_ps1_round_change). Without him, or with
 * the same style, nothing is read and it returns 0. Otherwise it returns 1 for the frames that write LOADING at the
 * bottom right of both frame buffers, over the last win pose (nothing clears them), then loads and returns 0.
 * tag_reload_fighters_step() follows and loads the two fighters who start. */
int mokujin_round_load(void)
{
    s32 k;

    if (mokujin_wait == 0 && !mokujin_styles_draw())
        return 0;
    if (mokujin_wait++ < 3) {
        ui_text("%c%f%H%V%s", 6, 0, 392, 432, "LOADING");
        return 1;
    }
    mokujin_wait = 0;
    sound_release();
    cd_rings_hold(animc_spill_end);     /* no read-ahead over the animations of the match */
    moves_ps1_match_reset();
    unknown_styles(1);
    for (k = 0; k < 4; k++) {
        Player *p = &players[k >> 1];

        fighter_character_set(p, ((s32 *)char_select)[k], ((s32 *)char_select)[4 + k]);
        mokujin_pick_moveset(p);
        moves_ps1_preload_table(p->table);
    }
    moves_ps1_match_build();
    if (!anims_ps1_round_change()) {
        anims_ps1_match_reset();
        anims_ps1_match_preload();
        anims_ps1_match_residents();
        anims_ps1_residents_upload();
    }
    sound_match_load();
    port_shadows_rebuild();
    return 0;
}
#endif

void draw_lock_set(s32 a0);
void round_flag_clear_maybe(void);
void round_phase_reset(void);
void special_pick_flags_set(Player *, Player *);
void replay_mode_set(s32 a0);
void fighter_blend_reset_hold20(Player *);
void stage_axis_init(void);
void stage_fx_init(void);
void stage_extra_layer_init(void);
void stage_extra_layer_update(void);
void stage_vram_anim_update(void);
void push_ref_points_init_maybe(void);
void hit_fx_reset(void);
void fx_scatter_and_rec_init(void);
void camera_script_reset(void);
void fighter_input_reset(Player *p);
void fighter_pair_start_set(Player *, Player *);
void fighter_anim_decode(Player *);
void cam_pair_step(s16, Player *, Player *);
void camera_keys_reset(Player *, Player *);
void camera_follow_init(s32, Player *, Player *);
void ai_init_players_relay_maybe(void);
void life_bar_trail_init(void);
void head_aim_init(void);
void laser_state_clear(void);
void hit_light_clear(void);
void replay_request_clear(void);
void pulse_light_phase_clear(void);
void sound_slot0_stop();

void round_start(void)
{
    Player *a;
    Player *b;
    s32 v;
    u8 *q;

    a = players;
    b = &players[1];

    draw_lock_set(1);
    DrawSync(0);
    round_frame[0] = 0;
    D_802435D0 = 0;
    D_802435BC = 0;
    round_no += 1;

    switch (D_80243530[0]) {
    case 0:
        v = 0x870;
        break;
    case 1:
        v = 0xB04;
        break;
    case 2:
        v = 0x10A4;
        break;
    case 3:
        v = 0x1608;
        break;
    case 4:
        v = 0x1B30;
        break;
    default:
        goto skip;
    }
    D_802434E0 = v;
skip:

    D_802435DC = 0;
    round_kind = 0;
    fight_freeze_maybe = 0;
    D_802435E4 = 0;
    pause_request_maybe = 0;
    round_end_flags = 0;
    D_802435B4[0] = 0;

    round_flag_clear_maybe();

    b->active = 1;
    a->active = 1;
    D_802435D8 = 0;
    D_802435C4 = 0;
    replay_playing = 0;

    round_phase_reset();

    a->unk_10E = 0;
    b->unk_10E = 0;
    a->unk_0A4 = 0;
    b->unk_0A4 = 0;

    special_pick_flags_set(a, b);
    replay_mode_set(2);
    fighter_blend_reset_hold20(a);
    fighter_blend_reset_hold20(b);
    stage_axis_init();
    stage_fx_init();
    stage_extra_layer_init();
    stage_extra_layer_update();
    stage_vram_anim_update();
    D_80243B6C = 0;
    push_ref_points_init_maybe();
    hit_fx_reset();
    fx_scatter_and_rec_init();
    camera_script_reset();
    fighter_input_reset(a);
    fighter_input_reset(b);
    fighter_pair_start_set(a, b);

    if (a->character != 0xB)
        fighter_anim_decode(a);
    if (b->character != 0xB)
        fighter_anim_decode(b);

    cam_pair_step(D_802435B0[0], a, b);
    camera_keys_reset(a, b);
    camera_follow_init(0, a, b);
#ifdef PORT_PS1
    if (port_rules.ai)          /* its code is not in memory otherwise */
#endif
    ai_init_players_relay_maybe();
    life_bar_trail_init();
    head_aim_init();
    laser_state_clear();
    hit_light_clear();
    replay_request_clear();
    pulse_light_phase_clear();

    if (D_80242E84 != 0)
        sound_slot0_stop();
    D_80242E84 = 0;

    q = (u8 *)D_802FE218;
    q[0x41] = 0;
    q[0x42] = 2;
    draw_lock_set(0);
    *(s32 *)replay_step = 1;
}

void tag_partner_regen(void);
void replay_request_run(void);
s32 replay_state_step(void);
void round_phase_step(Player *a, Player *b);
s32 replay_step_get(void);
void camera_round_update(s32 a, s32 b);
void camera_script_step(void);
void effects_frame_render(Player *a, Player *b);
void stage_extra_layer_update(void);
void stage_vram_anim_update(void);
void pulse_light_vector(void);
void fighters_anim_draw(Player *a, Player *b);
void stage_draw(void);
void laser_select(Player *p, s32 v);
void laser_draw(Player *p);
void fx_special_update(Player *p, s32 arg);
void fx_update_draw(s32 n);
void camera_entry_queue_flush(s32 n);
void fx_replay_update(s32 n);
void round_hud_update_maybe(Player *a, Player *b);
void fighter_capsule_update(Player *p);
void fighters_move_advance(Player *a, Player *b);
void fighter_opponent_angle_update(Player *a, Player *b);
void fighter_pair_distance_update(void);
void fighter_opponent_dist_update(void);
void fighter_motion_update(Player *a, Player *b);
void push_ref_points_set(Player *a, Player *b);
void fighter_pos_delta_update(Player *p);
void fighter_body_points_update(Player *p);
void fx_scatter_spawn_cam_rec(u8 *p);
void camera_script_start(s32 n);
void fighters_push_radii_pair_set(Player *a, Player *b);
void fighters_push_apply_maybe(Player *a, Player *b);
void hit_detect(Player *a, Player *b);
void fighter_attack_vec_update(Player *a, Player *b);
void fighters_hit_cancel_try(Player *a, Player *b);
void fighters_move_prop_effects(Player *a, Player *b);
void hit_resolve_pair(Player *a, Player *b);
void ko_voice_choose(Player *a, Player *b);
s32 round_kind_is_8_to_9(void);
void hit_fx_update_rec(void);
void fx_scatter_and_rec_update(void);
void fighter_input_step(Player *p);
void fighters_cancel_step(Player *a, Player *b);
void fx_scatter_tick(s32 n);
void hit_fx_sprites_update(s32 n);
s16 round_phase_get(void);

#ifdef PORT_PS1
/* Vibration for the player who takes the hit: a tap when he guards, else as strong as the damage, long on a K.O. */
static void port_rumble_hit(Player *p)
{
    s32 d = p->hit_damage_abs, pad;

    if ((&human_players_maybe)[p->slot] == 0 || D_802FE218[0] == 1)     /* the attract demo counts as player 1 */
        return;
    pad = port_side_pad(p->slot);
    if (d > 0 && p->ko != 0)
        pad_rumble(pad, 0, 255, 36);
    else if (d > 0)
        pad_rumble(pad, 0, d < 40 ? 128 + d * 3 : 255, d < 40 ? 8 + d / 4 : 18);  /* the motor starts from 0x60 */
    else if (p->hit_guarded != 0)
        pad_rumble(pad, 4, 0, 0);
}
#endif

typedef struct { u8 pad[0x20]; s32 sel[2]; s32 sel2[2]; u8 pad2[0x60 - 0x30]; s32 v[2][2]; } Chosen;
s16 match_frame(void)
{
    Player *a = players;
    Player *b = &players[1];
    Player *p;
    s32 i;
    u8 *base;
    s32 *q;
    s32 off;
    s32 t;

    for (i = 0; i < 2; i++) {
        if (((Chosen *)char_select)->v[i][((Chosen *)char_select)->sel[i]] >= 0x78) {
            ((Chosen *)char_select)->v[i][((Chosen *)char_select)->sel[i]]--;
            a[i].unk_3DC = 1;
        } else {
            a[i].unk_3DC = 0;
        }
        if (((Chosen *)char_select)->v[i][((Chosen *)char_select)->sel2[i]] >= 0x78) {
            ((Chosen *)char_select)->v[i][((Chosen *)char_select)->sel[i]] = 0x64;
            a[i].unk_3DC = 0;
        }
    }

    *(volatile s32 *)&D_802435E4 = 0;
#ifdef PORT_PS1
    *(volatile s32 *)&pause_request_maybe = port_paused;
#else
    *(volatile s32 *)&pause_request_maybe = 0;
#endif
    *(s32 *)replay_step = 1;

    if (*(volatile s32 *)&fight_freeze_maybe == 0 && pause_request_maybe == 0) {
        tag_partner_regen();
#ifdef PORT_PS1
        rules_code.frame();
#endif
        replay_request_run();
        replay_playing = replay_state_step();
#ifdef PORT_PS1
        if (round_phase != 1)           /* before and after the fight, fighters are loaded here: their packets change */
            port_frame_gpu_wait();
#endif
        round_phase_step(a, b);
        if (replay_playing != 0) {
            *(s32 *)replay_step = replay_step_get();
            camera_round_update((s32)a, (s32)b);
            camera_script_step();
            effects_frame_render(a, b);
            stage_extra_layer_update();
            stage_vram_anim_update();
            pulse_light_vector();
            fighters_anim_draw(a, b);
            stage_draw();
            laser_select(a, *(s32 *)replay_step);
            laser_select(b, *(s32 *)replay_step);
            laser_draw(a);
            laser_draw(b);
            fx_special_update(a, *(s32 *)replay_step);
            fx_special_update(b, *(s32 *)replay_step);
            fx_update_draw(*(s32 *)replay_step);
            camera_entry_queue_flush(replay_step[0]);
            fx_replay_update(replay_step[0]);
        } else {
            round_hud_update_maybe(a, b);
            camera_round_update((s32)a, (s32)b);
            camera_script_step();
            effects_frame_render(a, b);
            stage_vram_anim_update();
            stage_extra_layer_update();
            fighter_capsule_update(a);
            fighter_capsule_update(b);
            fighters_move_advance(a, b);
            fighter_opponent_angle_update(a, b);
            fighter_pair_distance_update();
            fighter_opponent_dist_update();
            fighter_motion_update(a, b);
            if (a->held == 0 && b->held == 0) {
                push_ref_points_set(a, b);
            }
            pulse_light_vector();
            fighters_anim_draw(a, b);
            stage_draw();
            laser_select(a, 1);
            laser_select(b, 1);
            laser_draw(a);
            laser_draw(b);
            fx_special_update(a, 1);
            fx_special_update(b, 1);
            fx_update_draw(*(s32 *)replay_step);
            fighter_pos_delta_update(a);
            fighter_pos_delta_update(b);
            fighter_body_points_update(a);
            fighter_body_points_update(b);
            if (a->landed != 0 && a->active != 0) {
                fx_scatter_spawn_cam_rec(D_8029F434);
                camera_script_start(0);
            }
            if (b->landed != 0 && b->active != 0) {
                fx_scatter_spawn_cam_rec(D_802A0E94);
                camera_script_start(0);
            }
            fighters_push_radii_pair_set(a, b);
            if (round_kind < 5) {
                fighters_push_apply_maybe(a, b);
            }
            hit_detect(a, b);
            fighter_attack_vec_update(a, b);
            fighter_attack_vec_update(b, a);
            fighters_hit_cancel_try(a, b);
            fighters_move_prop_effects(a, b);
            hit_resolve_pair(a, b);
#ifdef PORT_PS1
            port_rumble_hit(a);
            port_rumble_hit(b);
#endif
            if (D_80242F00 == 0) {
                if (a->active != 0) {
                    ko_voice_choose(a, b);
                }
                if (b->active != 0) {
                    ko_voice_choose(b, a);
                }
            }
            if (round_kind_is_8_to_9() == 0) {
                hit_fx_update_rec();
                fx_scatter_and_rec_update();
            }
            fighter_input_step(a);
            fighter_input_step(b);
            a->prev_anim_frame = AS(u16, a->anim_frame);
            b->prev_anim_frame = AS(u16, b->anim_frame);
            fighters_cancel_step(a, b);
            D_802435D0 = round_frame[0];
        }
    } else {
#ifdef PORT_PS1
        if (!port_paused)
#endif
        tag_partner_regen();
        if (replay_playing != 0) {
            effects_frame_render(a, b);
            fighters_anim_draw(a, b);
            stage_draw();
            laser_select(a, 1);
            laser_select(b, 1);
            laser_draw(a);
            laser_draw(b);
            fx_special_update(a, 0);
            fx_special_update(b, 0);
            fx_update_draw(0);
            camera_entry_queue_flush(0);
            fx_replay_update(0);
        } else {
            a->unk_12CC = 1;
            b->unk_12CC = 1;
            round_hud_update_maybe(a, b);
            effects_frame_render(a, b);
            fighters_anim_draw(a, b);
            stage_draw();
            laser_draw(a);
            laser_draw(b);
            fx_update_draw(0);
            fx_scatter_tick(0);
            hit_fx_sprites_update(0);
            fighter_input_step(a);
            fighter_input_step(b);
        }
    }
    return round_phase_get();
}

void fighter_round_start_move(Player *, Player *);
void copy_selected_player_pose(u8);
void fighter_combat_state_clear(Player *);
void fighter_sound_script_reset(Player *);
void fighter_hurt_radii_init(Player *);
void hand_pose_reset_request(Player *, s32);
void fighter_root_update(Player *);
void fighter_pos_prev_save(Player *);
void sound_channels_arm(void);
void init_percent_table(void);
s32 percent_of_base(s32);

/* Puts both fighters at their starting places (x = -1000 and 1000, facing each other), sets the life of the four
   characters at the start of a match, and clears the state kept from the previous round */
void fighter_pair_start_set(Player *a, Player *b)
{
    s32 i;
    s32 *c;
    s32 v;
    u16 w;
    Player *p;
    Player *o;

    i = 0;
    p = a;
    o = b;
    do {
        c = (s32 *)char_select;
        p->unk_1234 = 0;
        fighter_round_start_move(p, o);
        if (i == 0)
            p->x = -0x3E8;
        else
            p->x = 0x3E8;
        p->y = 0;
        p->z = 0;
        p->unk_000 = 0;
        if (i == 0)
            p->rot = 0x4000;
        else
            p->rot = -0x4000;
        p->unk_004 = 0;
        AS(u16, p->rot2) = AS(u16, p->rot);
        AS(u16, p->opp_angle_diff) = AS(u16, p->rot);
        if (i == 0)
            p->head_screen_x = -0x64;
        else
            p->head_screen_x = 0x64;

        p->cur[0] = p->x;
        p->cur[2] = p->z;
        if (p->unk_3DD != 0)
            copy_selected_player_pose(p->unk_3DD);

        p->bones[2].world.t[1] = -0x591;
        p->bones[1].world.t[1] = -0x41B;
        p->push.x = 0;
        p->push.y = 0;
        p->push.z = 0;
        p->bones[2].world.t[0] = p->x;
        p->bones[2].world.t[2] = p->z;
        p->bones[1].world.t[0] = p->x;
        p->bones[1].world.t[2] = p->z;

        if (*D_802FE21E == 0) {
            s32 *tA;
            s32 *tB;
            s32 e20, e21, e22, e23;
#ifdef PORT_PS1
            port_lives_set(c);
#else
            init_percent_table();
            c[20] = percent_of_base(*(s32 *)char_select);
            c[22] = percent_of_base(c[2]);
            c[21] = percent_of_base(c[1]);
            ((volatile s32 *)c)[23] = percent_of_base(c[3]);
#endif
            v = *(volatile s32 *)char_select;
            if (UNKNOWN_STRONG && v == 0x21 && c[1] == v) {
                c[20] = c[20] * 1.5;
                c[21] = 1;
            }
            if (UNKNOWN_STRONG && c[2] == 0x21 && c[3] == c[2]) {
                c[22] = c[22] * 1.5;
                c[23] = 1;
            }
            e20 = c[20];
            e22 = c[22];
            e21 = c[21];
            e23 = c[23];
            c[24] = 100;
            c[26] = 100;
            c[25] = 100;
            c[27] = 100;
            c[16] = e20;
            c[12] = e20;
            tA = (s32 *)(c[8] * 4 + (s32)c);
            c[18] = e22;
            c[17] = e21;
            c[19] = e23;
            c[14] = e22;
            c[13] = e21;
            c[15] = e23;
            tB = (s32 *)(c[9] * 4 + (s32)c);
            players[0].life = tA[12];
            players[1].life = tB[14];
            (&players[0].life)[1] = tA[16];
            (&players[1].life)[1] = tB[18];
            (&players[0].life)[2] = tA[20];
            (&players[1].life)[2] = tB[22];
        } else {
            v = p->unk_3E0;
            p->life = v;
            if (v == 0 || p->unk_3D4 < v)
                p->life = p->unk_3D4;
        }

        AS(s16, p->life_ratio) = 0;
        fighter_combat_state_clear(p);
        fighter_sound_script_reset(p);
        fighter_hurt_radii_init(p);
        hand_pose_reset_request(p, 0xA);
        fighter_root_update(p);
        fighter_pos_prev_save(p);
        p->unk_1300 = 1;
        p->unk_1302 = 0;
        p->unk_112 = 0;
        p->unk_113 = 0;
        sound_channels_arm();

        i++;
        p = b;
        o = a;
    } while (i < 2);
}

s32 round_kind_is_0_to_1_or_demo(void) {
    s32 var_v1;

    var_v1 = 0;
    if (((u32) round_kind < 2U) || (*D_80243522 != 0)) {
        var_v1 = 1;
    }
    return var_v1;
}

s32 round_kind_is_8_to_9(void)
{
    return (u32)(round_kind - 8) < 2;
}

s32 round_kind_is_4(void)
{
    return round_kind == 4;
}

void camera_phase_update(s32, s32, s32 *);
void fighter_screen_side_update(s32, s32);

void camera_round_update(s32 a, s32 b)
{
    camera_phase_update(a, b, &round_kind);
    fighter_screen_side_update(a, b);
}

/* Scene 5, 6 or 7. */
s32 round_kind_is_5_to_7(void)
{
    s32 r = 0;
    if (round_kind == 7 || round_kind == 5 || round_kind == 6)
        r = 1;
    return r;
}

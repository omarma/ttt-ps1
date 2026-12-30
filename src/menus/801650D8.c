/* Arcade program, 801650D8 to 80167CF8: character flag sets, set-up of the select-screen fighters, partner loads at
   the start and end of a round. */
#include "common.h"

void vec3_rotate_y(s32 arg0, Vec3 *arg1, Vec3 *arg2)
{
    s16 temp_t0;
    s16 temp_v1;
    s32 temp_a0;

    temp_t0 = sin_table[(arg0 & 0xFFF) + 0x400];
    temp_a0 = arg0 & 0xFFF;
    temp_v1 = sin_table[temp_a0];
    arg2->x = (s32) ((s32) ((arg1->x * temp_t0) + (arg1->z * temp_v1)) / 4096);
    arg2->y = (s32) arg1->y;
    arg2->z = (s32) ((s32) ((arg1->x * temp_v1) + (arg1->z * temp_t0)) / 4096);
}

u8 char_table_of(s32 arg0)
{
    u32 base;
    u8 *p;

    base = (u32)char_variants;
    p = *(u8 **)(((s32)(arg0 << 0x10) >> 0xE) + base);
    return p[9];
}

void flag_byte_set_on(s32 a, s32 b)
{
    *(u8 *)(a + b) = 1;
}

s32 flag_array_overlap_test(u8 *arg0, u8 *arg1)
{
    s32 i;

    i = 0;
    do {
        if (arg0[i] != 0) {
            if (arg1[i] != 0) {
                return 1;
            }
        }
        i++;
    } while (i < 0x22);
    return 0;
}

void flag_array_union_set(u8 *arg0, u8 *arg1, u8 *arg2)
{
    s32 i;
    u8 r;
    u8 *d;

    i = 0;
    do {
        r = 0;
        d = arg2 + i;
        if (arg0[i] != 0 || arg1[i] != 0) {
            r = 1;
        }
        i++;
        *d = r;
    } while (i < 0x22);
}

void flag_array_copy(u8 *arg0, u8 *arg1)
{
    s32 i;
    u8 *d;
    u8 c;

    i = 0;
    d = arg1 + i;
    do {
        c = arg0[i];
        i++;
        *d = c;
        d = arg1 + i;
    } while (i < 0x22);
}

void flag_array_clear(s32 arg0)
{
    s32 var_v0;
    s8 *var_a0;

    var_v0 = 0x21;
    var_a0 = arg0 + 0x21;
    do {
        *var_a0 = 0;
        var_v0 -= 1;
        var_a0 -= 1;
    } while (var_v0 >= 0);
}

u8 flag_byte_get(s32 a, s32 b)
{
    return *(u8 *)(a + b);
}

void flag_byte_set_off(s32 a, s32 b)
{
    *(u8 *)(b + a) = 0;
}

void flag_array_intersect_set(u8 *arg0, u8 *arg1, u8 *arg2)
{
    s32 i;
    u8 r;
    u8 *d;

    i = 0;
    do {
        r = 0;
        d = arg2 + i;
        if (arg0[i] != 0) {
            r = arg1[i] != 0;
        }
        i++;
        *d = r;
    } while (i < 0x22);
}

s32 flag_array_count(u8 *arg0)
{
    s32 n;
    s32 i;

    n = 0;
    i = n;
    do {
        if (arg0[i] != 0) {
            n++;
        }
        i++;
    } while (i < 0x22);
    return n;
}

typedef struct {
    s16 x, y, z, pad;
} Vert;

/* Scale the vertices of the 18 objects of the model at 0x11D4 by 0x11D8 / 256 (0x11D8 set to 0x100) */
void model_scale_vertices(Player *p)
{
    u8 *ofs; /* model header, then its table of 18 object offsets at +0x14 */
    s32 j;

    ofs = ((u8 *)p->unk_11D4);
    if (ofs == NULL) {
        return;
    }
    FIELD(p, s32, 0x11D8) = 0x100;
    ofs += 0x14;
    j = 0;
    do {
        u32 o = *(u16 *)ofs;
        if (o != 0) {
            u32 *obj;
            u32 k;
            Vert *v;

            o &= 0xFFFC;
            k = 0;
            obj = (u32 *)(((u8 *)p->unk_11D4) + o);
            v = (Vert *)(obj + 1);
            if (obj[0] != 0) {
                do {
                    v->x = v->x * FIELD(p, s32, 0x11D8) / 256;
                    v->y = v->y * FIELD(p, s32, 0x11D8) / 256;
                    v->z = v->z * FIELD(p, s32, 0x11D8) / 256;
                    k++;
                    v++;
                } while (k < obj[0]);
            }
        }
        j++;
        ofs += 4;
    } while (j < 0x12);
}

static inline StageIntro *stage_entry_or_null(StageIntro *e)
{
    if (e->unk_00 < 0 && e->unk_04 < 0) {
        return NULL;
    }
    return e;
}

/* Pick the intro/camera entry 0x1208 of the two special characters (0x64, 0x6B) for the current stage, NULL when the
   entry is empty */
void set_stage_intro_entry(Player *p)
{
    if (*(s16 *)D_8024356A == 5) {
        p->unk_1208 = NULL;
        if (p->charno == 0x64 || p->charno == 0x6B) {
            p->unk_1208 = D_80243224;
        }
        return;
    }
    switch (p->charno) {
    case 0x64:
        p->unk_1208 = stage_entry_or_null((StageIntro *)(stage_id * 8 + D_8019E3E4));
        break;
    case 0x6B:
        p->unk_1208 = stage_entry_or_null((StageIntro *)(stage_id * 8 + D_8019E45C));
        break;
    default:
        p->unk_1208 = NULL;
        break;
    }
}

s32 fighter_hands_reset();

void fighter_face_hands_reset(Player *arg0)
{
    AS(s16, arg0->unk_1228) = 0;
    AS(s16, arg0->unk_1226) = 0;
    fighter_hands_reset(arg0);
}

s32 sword_glow_init_maybe(void *);
s32 fighter_quad_strip_f0004_init_maybe(void *);
s32 fighter_hands_reset(void *);
s32 set_accessory_flags();
s32 set_character_extra_parts(Player *);

void fighter_appearance_setup_maybe(Player *arg0)
{
    set_accessory_flags(arg0);
    AS(s16, arg0->unk_1228) = 0;
    AS(s16, arg0->unk_1226) = 0;
    fighter_hands_reset(arg0);
    sword_glow_init_maybe(arg0);
    fighter_quad_strip_f0004_init_maybe(arg0);
    set_character_extra_parts(arg0);
}

s32 select_costume_override_apply_maybe(s32 arg0, s32 arg1, s32 *arg2)
{
    s32 var_v1;

    var_v1 = 0;
    if ((D_802FE195 != 0) && (arg0 == *win_streak_side_maybe) && ((u16) D_802434FA >= 0xAU) && (arg1 == 0xF)) {
        *arg2 = 7;
        var_v1 = 1;
    }
    return var_v1;
}

void fighter_combat_state_clear(Player *arg0)
{
    arg0->hold_at_frame = -1;
    arg0->hit_freeze = 0;
    AS(s8, arg0->dash_state) = 0;
    arg0->air_active = 0;
    arg0->air_hits = 0;
    arg0->unk_0F2 = 0;
    arg0->vel_y = 0;
    arg0->air_speed = 0;
    AS(s8, arg0->unk_105) = 0;
    AS(s8, arg0->hit_this_move) = 0;
    AS(s8, arg0->unk_0E1) = 0;
    AS(s8, arg0->got_hit_move) = 0;
    AS(s8, arg0->unk_107) = 0;
    AS(s8, arg0->unk_0E4) = 0;
    AS(s8, arg0->unk_10C) = 0;
    AS(s8, arg0->root_follow_mode) = 0;
    arg0->round_result = 0;
    arg0->end_pose = 0;
    arg0->hit_cooldown = 0;
    arg0->push_duration = 0;
    arg0->push_frames = 0;
    arg0->turn_frames = 0;
    arg0->turn_step = 0;
    arg0->knock_accum = 0;
    arg0->recover_frames = 0;
    AS(s16, arg0->rep_count) = 0;
    arg0->rep_timer = 0;
    arg0->unk_14A = 0;
    AS(s8, arg0->hit_this_frame) = 0;
    AS(s8, arg0->hit_landed) = 0;
    AS(s8, arg0->whiffed) = 0;
    AS(s8, arg0->counter_hit) = 0;
    AS(s8, arg0->clean_hit) = 0;
    AS(s8, arg0->hit_guarded) = 0;
    AS(s8, arg0->got_hit) = 0;
    AS(s8, arg0->ko) = 0;
    AS(s16, arg0->hit_damage_abs) = 0;
    AS(s8, arg0->in_air) = 0;
    arg0->throw_damage = 0;
    arg0->hitstun = 0;
    AS(s8, arg0->reanchor_pending) = 0;
    arg0->unk_1A44 = 0;
    arg0->unk_1A4C = 0;
    arg0->unk_1A50 = 0;
    FIELD(arg0, s16, 0x1A3C) = 0;
    arg0->unk_1A3E = 0;
    FIELD(arg0, s16, 0x1A40) = 0;
    arg0->push.x = 0;
    arg0->push.y = 0;
    arg0->push.z = 0;
}

void side_pad_flags_update(void)
{
    s32 a0;
    s32 v1;

    a0 = 0;
    if (*(s32 *)pad_held_maybe & 0x80) {
        a0 = (u32)a0 < (u32)(u16)human_players_maybe;
    }
    D_80243BB0 = a0;
    v1 = 0;
    if (*(s32 *)p2_pad_held_maybe & 0x80) {
        v1 = (u32)v1 < (u32)(u16)D_80243566;
    }
    D_80243BB1[0] = v1;
}

s32 side_start_fighter_index_get(s32 arg0)
{
    u32 base;
    s32 temp_a1;
    s32 temp_v0;
    s32 var_a2;
    s32 *temp_v1;

    base = (u32)char_select;
    temp_v1 = (s32 *)((arg0 << 3) + base);
    temp_a1 = temp_v1[0];
    var_a2 = 0;
#ifdef PORT_PS1
    if (port_one)
        return 0;
#endif
    if (temp_a1 == 0x21) {
        temp_v0 = temp_v1[1];
        if (temp_v0 == temp_a1) {
            return var_a2;
        }
    }
    if (*(u8 *)(arg0 + (u32)&D_80243BB0) != 0) {
        var_a2 = 1;
    }
    return var_a2;
}

void GsSetRefView2(void *p);

void select_camera_view_set(void)
{
    s32 rv[8];
    s32 t;
    s32 x;
    s32 y;
    s32 b;

    rv[3] = 0;
    rv[4] = -0x400;
    t = (sin_table[0] * 9) << 9;
    rv[5] = 0;
    if (t < 0)
        t += 0xFFF;
    b = sin_table[0x1300];
    x = t >> 12;
    t = x * b;
    if (t < 0)
        t += 0xFFF;
    rv[0] = t >> 12;
    t = (sin_table[0xF00] * 9) << 9;
    if (t < 0)
        t += 0xFFF;
    y = t >> 12;
    rv[1] = -0x800 - y;
    t = (sin_table[0x400] * 9) << 9;
    if (t < 0)
        t += 0xFFF;
    x = t >> 12;
    t = x * b;
    if (t < 0)
        t += 0xFFF;
    rv[2] = t >> 12;
    rv[6] = 0x168;
    rv[7] = 0;
    GsSetRefView2(rv);
}

void replay_mode_set(s32 a0);
void replay_request_clear(void);
s32 func_8018D5BC(s32);
void slot_timer_clear(void);
void stage_lights_set(s32 arg0);
void fighter_combat_state_clear(Player *arg0);
void fighter_pos_prev_save(Player *p);
void players_blend_reset_all(void);
void fighter_blend_slot_hold_clear_all(void);
void players_sound_script_reset(void);

s32 select_screen_init(void)
{
    s32 i;
    u8 *s1;
    u8 *s2;
    SelectSlot *s0;
    u8 *p;

    replay_mode_set(1);
    replay_mode_set(2);
    replay_request_clear();
    i = 0;
    D_802435D8 = 0;
    D_802435C4 = 0;
    replay_playing = 0;
    D_802434B8 = 0x352;
    func_8018D5BC(0x352);
    slot_timer_clear();
    stage_id = 0x11;
    stage_lights_set(0x11);
    s1 = (u8 *)players;
    s2 = s1 + 0xD0;
    s0 = D_80354018;
    do {
        fighter_combat_state_clear(s1);
        AS(u16, s0->state) = 0;
        AS(u16, s0->move) = 0;
        *(u16 *)(s2 + 0x28) = 0;
        fighter_pos_prev_save((Player *)s1);
        s0++;
        i++;
        *(u16 *)s2 = 0;
        s2 += 0x1A60;
        s1 += 0x1A60;
    } while (i < 4);
    p = stage_camera;
    fight_freeze_maybe = 0;
    pause_request_maybe = 0;
    *(s32 *)(p + 0x1C) = 0;
    *(s32 *)(p + 0x18) = 0;
    *(s32 *)(p + 0x14) = 0;
    players_blend_reset_all();
    fighter_blend_slot_hold_clear_all();
    players_sound_script_reset();
    if (D_802434BE == 1) {
        p = char_select;
        *(s32 *)(p + 0x20) = 0;
        *(s32 *)(p + 0x24) = 0;
    }
}

Move *move_ptr_get(Player *p, s16 n);
void move_prop_effects(Player *p);
void fighter_anim_update(Player *p);
void fighter_move_sound_start(void *a0);
s32 voice_script_step(Player *, Player *);
void hand_pose_reset_request(Player *a, Player *b);

/* Advance a select-screen fighter's animation; restart its move once the frame counter reaches the move's length */
void select_screen_step_player_move(s32 slot)
{
    Player *player;
    u16 *frame;
    SelectSlot *anim;
    Move *move;
    s32 next;

    {
        u32 table;
        table = (u32)D_80354018;
        anim = (SelectSlot *)(slot * 0xE + table);
    }
    {
        s32 offset;
        offset = slot * 0x1A60;
        player = (u8 *)(offset + (u32)players);
    }
    move = move_ptr_get((Player *)player, anim->move);
    player->move = move;
    player->pose_move = move;
    if (anim->frame < player->move->frames) {
        goto advance;
    }
    if (anim->move == 3) {
        player->move_no = 0;
        anim->move = 0;
        move = move_ptr_get((Player *)player, 0);
        player->move = move;
        player->pose_move = move;
    }
    ((void (*)(Player *, s32))hand_pose_reset_request)((Player *)player, 5);
    player->root_follow_mode = 0;
    anim->frame = 0;
advance:
    {
        u32 table;
        table = (u32)D_80354018;
        frame = (u16 *)(slot * 0xE + table);
    }
    next = *frame + 1;
    player->unk_1300 = 0;
    AS(u16, player->anim_frame) = next;
    AS(u16, player->pose_frame) = next;
    fighter_anim_update((Player *)player);
    player->active = 1;
    move_prop_effects((Player *)player);
    player->prev_anim_frame = AS(u16, player->anim_frame);
    fighter_move_sound_start(player);
    if (player->sound_script != -1) {
        voice_script_step((Player *)player, (Player *)player);
    }
    *frame += 1;
}

u8 char_table_of(s32 arg0);
s32 set_accessory_flags();
void mokujin_pick_moveset(void *a0);
void move_ptrs_fill(Player *p);
void select_char_tex_load(s32 arg0);
s32 DrawSync(s32);
void fighter_model_reload(s32 arg0);
void fighter_slot_setup(s32 arg0);
void hand_pose_reset_request(Player *a, Player *b);
void fighter_blend_slot_hold_set(Player *p);
void select_screen_step_player_move(s32 slot);

/* Per-slot setup state machine of a select-screen fighter (D_80354018 state +2): character/costume, model buffer,
   palette, position, then loads, then the idle animation */
void select_fighter_setup_step(s32 slot)
{
    Player *p;
    SelectCfg *cfg;
    SelectSlot *st;
    s32 cos;
    s32 state;

    p = (u8 *)&players[slot];
    cfg = &D_8019E4D4[slot];
    {
        u32 tb = (u32)D_80354018;
        SelectSlot *e = (SelectSlot *)(slot * 0xE + tb);
        state = e->state;
        cos = e->costume;
    }
    switch (state) {
    case 0:
        break;
    case 1:
        {
        u32 tsel = (u32)char_select;

        if (((CharSelect *)tsel)->rounds[slot & 1] < 2) {
            if (*(s32 *)(pad_held_maybe + (slot & 1) * 2) & 0xC00) {
                if (slot & 2) {
                    break;
                }
                {
                    u32 tb = (u32)D_80354018;

                    if (((SelectSlot *)((slot ^ 2) * 0xE + tb))->state != 0) {
                        break;
                    }
                }
            }
        }
#ifdef PORT_PS1
        ((u8 **)D_802DDC38)[slot] = char_models + ((slot & 1) * 2 + ((slot & 2) >> 1)) * PORT_MODEL_SLOT_SIZE;
#else
        ((u8 **)D_802DDC38)[slot] = char_models + ((slot & 1) * 2 + ((slot & 2) >> 1)) * 0x14000;
#endif
        {
            u32 tb = (u32)D_80354018;
            st = (SelectSlot *)(slot * 0xE + tb);
        }
        p->id_costume = st->chr + cos * 8;
        p->charno = (s8)D_8001110C[p->id_costume];
        p->table = ((s32 (*)(s32))char_table_of)(p->id_costume);
        p->character = p->id_costume / 8;
        p->voice_id = FIELD(((u8 **)char_variants)[p->id_costume], u8, 8);
        {
            Player *q = (u8 *)&players[slot];
            SelectCfg *c = &D_8019E4D4[slot];
            q->unk_11F0 = c->unk_00;
            q->unk_11F4 = c->unk_04;
            q->unk_11F8 = c->unk_08;
            q->unk_11E8 = c->vram[0];
            q->unk_11EA = c->vram[1];
            q->unk_11EC = c->vram[2];
            q->unk_11EE = c->vram[3];
        }
        set_accessory_flags(p);
        p->x = cfg->x;
        p->y = cfg->y;
        {
            s32 z = cfg->z;
            p->unk_000 = 0;
            p->unk_004 = 0;
            p->z = z;
        }
        {
            u16 a = cfg->rot;
            AS(u16, p->rot2) = a;
            AS(u16, p->rot) = a;
        }
        st->frame = 0;
        p->y += ((s16 *)D_8019E5CC)[port_char_idx(p->character)];
        p->root_follow_mode = 0;
        p->cur[0] = p->x;
        p->cur[1] = p->y;
        p->cur[2] = p->z;
        mokujin_pick_moveset(p);
        move_ptrs_fill((Player *)p);
#ifdef PORT_PS1   /* no 3D fighter on the select screen: no texture, model or animation read */
        st->state = 0;
#else
        st->state = 2;
#endif
        }
        break;
    case 2:
        select_char_tex_load(slot);
        DrawSync(0);
        {
            u32 tb = (u32)D_80354018;
            ((SelectSlot *)(slot * 0xE + tb))->state = 3;
        }
        break;
    case 3:
        fighter_model_reload(slot);
        {
            u32 tb = (u32)D_80354018;
            ((SelectSlot *)(slot * 0xE + tb))->state = 4;
        }
        break;
    case 4:
        fighter_slot_setup(slot);
        {
            u32 tb = (u32)D_80354018;
            ((SelectSlot *)(slot * 0xE + tb))->state = 5;
        }
        ((void (*)(Player *, s32))hand_pose_reset_request)((Player *)p, 5);
        p->unk_3DD = 0;
        p->root_follow_mode = 0;
        fighter_blend_slot_hold_set((Player *)p);
        break;
    case 5:
        select_screen_step_player_move(slot);
        break;
    }
}

s32 func_8018D5BC(s32);

void projection_default_set(void)
{
    D_802434B8 = 0x352;
    func_8018D5BC(0x352);
}

void player_select_cfg_load(s32 arg0)
{
    SelectCfg *r;
    Player *p;

    p = (u8 *)(arg0 * 0x1A60 + (u32)players);
    r = (SelectCfg *)(arg0 * 36 + (u32)D_8019E4D4);
    p->unk_11F0 = r->unk_00;
    p->unk_11F4 = r->unk_04;
    p->unk_11F8 = r->unk_08;
    p->unk_11E8 = r->vram[0];
    p->unk_11EA = r->vram[1];
    p->unk_11EC = r->vram[2];
    p->unk_11EE = r->vram[3];
}

void select_slot_move_reset(s32 arg0)
{
    SelectSlot *t;
    Player *p;
    u32 base;

    p = (u8 *)((arg0 * 0x1A60) + (u32)players);
    p->move_no = 3;
    base = (u32)D_80354018;
    t = (SelectSlot *)((arg0 * 0xE) + base);
    t->move = 3;
    t->frame = 0;
}

s32 shadow_matrix_update();
s32 stage_base_color_set(s32);
void select_camera_view_set(void);
s32 notify_side_flags_once(s32);

void select_screen_view_update(void)
{
    CharSelect *base;
    s32 temp_v1;
    s32 temp_a0;

    select_camera_view_set();
    stage_base_color_set(0x11);
    shadow_matrix_update();
    if (D_802434BE == 1) {
        base = (CharSelect *)char_select;
        temp_v1 = base->rounds[0];
        temp_a0 = base->rounds[1];
        temp_v1 = temp_v1 > 0;
        temp_a0 = temp_a0 > 0;
        base->cur[0] = temp_v1;
        base->cur[1] = temp_a0;
        notify_side_flags_once(temp_a0);
    }
}

/* Count down the wait field (+8) of a 14-byte D_80354018 record; 1 while it was still running, 0 once over */
s32 select_anim_wait_tick(s32 slot)
{
    u32 base;
    SelectSlot *rec;
    s32 wait;
    s32 raw;

    base = (u32)D_80354018;
    rec = (SelectSlot *)(slot * 0xE + base);
    wait = rec->wait;
    raw = AS(u16, rec->wait);
    if (wait > 0) {
        rec->wait = raw - 1;
        return 1;
    }
    return 0;
}

void select_slot_set(s32 arg0, s16 arg1, s16 arg2, s16 arg3)
{
    u32 base;
    SelectSlot *p;

    base = (u32)D_80354018;
    p = (SelectSlot *)(arg0 * 0xE + base);
    p->state = 1;
    p->costume = arg1;
    AS(s16, p->chr) = arg2;
    p->wait = 8;
    p->unk_0A = arg3;
}

void fighter_round_start_move(Player *p, Player *b);

typedef struct {
    s16 chr_a;
    s16 cos_a;
    s16 data_a[1];
    s16 x_a;
    s16 z_a;
    u16 ang_a;
    s16 chr_b;
    s16 cos_b;
    s16 data_b[1];
    s16 x_b;
    s16 z_b;
    u16 ang_b;
    s16 pad[2];
} Pose_801660BC;

static inline void set_xz_801660BC(Player *q, s32 x0, s32 z0, s32 x1, s32 z1)
{
    q->bones[2].world.t[0] = x0;
    q->bones[2].world.t[2] = z0;
    q->bones[1].world.t[0] = x1;
    q->bones[1].world.t[2] = z1;
}

static inline void place_801660BC(Player *a, Player *b, Pose_801660BC *r)
{
    s32 k;
    Player *q;

    a->cur[0] = 0;
    a->x = 0;
    a->cur[2] = 0;
    a->z = 0;
    b->cur[0] = 0;
    b->x = 0;
    b->cur[2] = 0;
    b->z = 0;
    a->unk_004 = 0;
    a->unk_000 = 0;
    {
        u16 v = r->ang_a;
        AS(u16, a->rot) = v;
        AS(u16, a->opp_angle_diff) = v;
        AS(u16, a->rot2) = v;
    }
    b->unk_004 = 0;
    b->unk_000 = 0;
    {
        u16 v = r->ang_b;
        AS(u16, b->rot) = v;
        AS(u16, b->opp_angle_diff) = v;
        AS(u16, b->rot2) = v;
    }
    fighter_round_start_move((Player *)a, (Player *)b);
    fighter_round_start_move((Player *)b, (Player *)a);
    a->x = r->x_a;
    a->z = r->z_a;
    b->x = r->x_b;
    b->z = r->z_b;
    for (k = 0, q = a; k < 2; k++, q = b) {
        s32 x = q->x;
        s32 z = q->z;

        q->bones[2].world.t[1] = -0x591;
        q->bones[1].world.t[1] = -0x41B;
        q->cur[0] = x;
        q->cur[2] = z;
        {
            s32 x0;
            s32 z0;
            s32 x1;
            s32 z1;

            x0 = x;
            z0 = z;
            x1 = x;
            z1 = z;
            set_xz_801660BC(q, x0, z0, x1, z1);
        }
    }
}

/* Look up the two-fighter intro pose (characters, costumes) in tbl, point both 0x1234 at it and, for the D_8019E610
   table, place the fighters and their cameras; 1 when found */
s32 fighter_pair_pose_find(Player *a, Player *b, u8 *tbl)
{
    Pose_801660BC *r;
    s32 found;
    s32 bad;

    FIELD(a, s32, 0x1234) = 0;
    FIELD(b, s32, 0x1234) = 0;
    found = 0;
    for (r = (Pose_801660BC *)tbl; r->chr_a != -1; r++) {
        if (r->chr_b == -1) {
            break;
        }
        if (r->chr_a == a->character && r->chr_b == b->character) {
            bad = 0;
            if (r->cos_a != -1) {
                bad = (u32)bad < (u32)(r->cos_a ^ (AS(u16, a->id_costume) & 7));
            }
            if (r->cos_b != -1 && r->cos_b != (AS(u16, b->id_costume) & 7)) {
                bad = 1;
            }
            if (bad == 0) {
                FIELD(a, s16 *, 0x1234) = r->data_a;
                FIELD(b, s16 *, 0x1234) = r->data_b;
                if (tbl == D_8019E610) {
                    place_801660BC(a, b, r);
                }
                found = 1;
                break;
            }
        } else if (r->chr_a == b->character && r->chr_b == a->character) {
            bad = 0;
            if (r->cos_a != -1) {
                bad = (u32)bad < (u32)(r->cos_a ^ (AS(u16, b->id_costume) & 7));
            }
            if (r->cos_b != -1 && r->cos_b != (AS(u16, a->id_costume) & 7)) {
                bad = 1;
            }
            if (bad == 0) {
                FIELD(b, s16 *, 0x1234) = r->data_a;
                FIELD(a, s16 *, 0x1234) = r->data_b;
                if (tbl == D_8019E610) {
                    place_801660BC(b, a, r);
                }
                found = 1;
                break;
            }
        }
    }
    return found;
}

void stage_light_yaw_apply(s32 arg0, s16 arg1);
void shadow_proj_matrix_set(s32 a0, s16 n);
void draw_lock_set(s32 a0);
void fighter_character_set(void *arg0, s32 arg1, s32 arg2);
void fighter_face_hands_reset(Player *arg0);
void mokujin_pick_moveset(void *a0);
void move_ptrs_fill(Player *p);
void fighter_tex_layout_set(s32 a0, s32 a1, s32 a2);
void effects_bind_entry_and_reset(s32 a, s32 b, s32 c);
void char_models_load(s32 arg0, s32 arg1, s32 arg2);
s32 fighter_pair_pose_find(Player *a, Player *b, u8 *tbl);
void fighter_round_start_move(Player *p, Player *b);
void cam_blend_duration_set(s32 arg0, s32 arg1, s32 arg2);
void cam_pair_keys_build(Player *a, Player *b, s32 c, s32 d);
void h8_slots_pair_state7_set(s32 a, s32 b);
void camera_round_update(s32 a, s32 b);
void fighters_move_advance(Player *a, Player *b);
void effects_frame_render(Player *a, Player *b);
void fighters_anim_draw(Player *a, Player *b);
void stage_extra_layer_update(void);
void stage_draw(void);
void fx_update_draw(s32 arg0);
void stage_vram_anim_update(void);
void fighters_move_prop_effects(Player *a, Player *b);
void hit_fx_update_rec(void);
void fx_scatter_and_rec_update(void);
u16 fight_pad_pressed(void);
void fighter_blend_reset_hold_set(Player *p, s32 a1);
void h8_slots_pair_state8_set(s32 a, s32 b);
void fighters_cancel_step(Player *a, Player *b);
void fx_scatter_clear(void);
void stage_light_record_apply(s32 arg0);
void shadow_matrix_init(s32 a0);
void special_pick_flags_set(u8 *a, u8 *b);
void fighter_pair_start_set(Player *a, Player *b);

typedef struct {
    u8 pad[0x16];
    s16 chr;
} Chr_80166440;

static inline void set_xz_80166440(Player *q, s32 x0, s32 z0, s32 x1, s32 z1)
{
    q->bones[2].world.t[0] = x0;
    q->bones[2].world.t[2] = z0;
    q->bones[1].world.t[0] = x1;
    q->bones[1].world.t[2] = z1;
}

static inline void cams_80166440(Player *a, Player *b)
{
    s32 k;
    Player *q;

    for (k = 0, q = (u8 *)a; k < 2; k++, q = (u8 *)b) {
        s32 x = q->x;
        s32 z = q->z;

        q->bones[2].world.t[1] = -0x591;
        q->bones[1].world.t[1] = -0x41B;
        q->cur[0] = x;
        q->cur[2] = z;
        {
            s32 x0;
            s32 z0;
            s32 x1;
            s32 z1;

            x0 = x;
            z0 = z;
            x1 = x;
            z1 = z;
            set_xz_80166440(q, x0, z0, x1, z1);
        }
    }
}

/* One step per call of the tag partner change in a match (state D_80243BD0, sub-step D_80243BB8): reload the
   incoming fighter, intro pose lookup and placement, run the frames, then reload the outgoing side; 1 once done */
s32 round_start_step(void)
{
    s32 done;
    Player *p1;
    Player *p2;
    s32 both;
    Player *a;
    Player *b;
    s32 k;
    s32 side;
    s32 other;
    s32 r;

    done = 0;
    p1 = players;
    p2 = p1 + 1;
    switch (D_80243BD0) {
    case 0:
        D_80243BB8 = 3;
        D_80243BC4 = 0;
        D_80243BC8 = p1->table;
        D_80243BCC = p2->table;
        stage_light_yaw_apply(stage_id, 0x400);
        shadow_proj_matrix_set(stage_id, 0x400);
        if (human_players_maybe != 0) {
            D_80243BBC = 1;
        } else {
            D_80243BBC = 0;
        }
        p1->unk_1300 = 0;
        p2->unk_1300 = 0;
        D_80243BC0 = D_80243BBC;
        draw_lock_set(1);
    case 1:
        {
            CharSelect *tbl;
            Player *pl;
            Player *ps;
            Player *po;
            s32 f;
            tbl = (CharSelect *)char_select;
            pl = players;
            side = D_80243BBC;
            other = side ^ 1;
            r = tbl->other[other];
            ps = &pl[side];

            fighter_character_set(ps, tbl->chr[other][r], tbl->costume[other][r]);
            fighter_face_hands_reset(ps);
            mokujin_pick_moveset(ps);
            move_ptrs_fill(ps);
            fighter_tex_layout_set(side, r, 1);
            effects_bind_entry_and_reset(side, r, 1);
            char_models_load(side, r, 1);
            po = &pl[other];
            D_80243BC4 = 1;
            f = po->character == 0x21 && ps->character == 0x21;
            if (f) {
                po->unk_3DD = 1;
            } else {
                po->unk_3DD = 0;
            }
            ps->unk_3DD = 0;
            if (fighter_pair_pose_find((u8 *)p1, (u8 *)p2, D_8019E610) == 0) {
                p1->cur[0] = -0x1F4;
                p1->x = -0x1F4;
                p1->cur[2] = 0;
                p1->z = 0;
                p1->rot = 0;
                p1->opp_angle_diff = 0;
                p1->rot2 = 0;
                p1->unk_000 = 0;
                p1->unk_004 = 0;
                p2->cur[0] = 0x1F4;
                p2->x = 0x1F4;
                p2->cur[2] = 0;
                p2->z = 0;
                p2->unk_000 = 0;
                p2->unk_004 = 0;
                p2->rot = 0;
                p2->opp_angle_diff = 0;
                p2->rot2 = 0;
                fighter_round_start_move(p1, p2);
                fighter_round_start_move(p2, p1);
                cams_80166440(p1, p2);
                if (side != 0) {
                    p1->z += 0x5DC;
                    p1->bones[2].world.t[2] += 0x5DC;
                } else {
                    p1->z -= 0x5DC;
                    p1->bones[2].world.t[2] -= 0x5DC;
                }
                cam_blend_duration_set((s32)p1, (s32)p2, 0x5A);
                b = p2;
                if (D_80243BBC != 0) {
                    a = p1;
                    k = 0;
                } else {
                    a = p2;
                    b = p1;
                    k = 1;
                }
                cam_pair_keys_build(a, b, k, 0);
                both = p1->character == 0x21 && p2->character == 0x21;
                if (both) {
                    players[side].active = 0;
                }
            } else {
                s32 i;
                s32 found;
                Player *bp;

                bp = players;
                for (i = 0; found = 1, i < 2; i++) {
                    if (bp[i].character == 0x13) {
                        s16 c = bp[i ^ 1].charno;

                        if (c == 0x42 || c == 0x6E) {
                            goto hit1;
                        }
                    }
                }
                found = 0;
            hit1:
                if (found) {
                    players[side].active = 0;
                }
                cam_blend_duration_set((s32)p1, (s32)p2, 0x5A);
                b = p2;
                if (D_80243BBC != 0) {
                    a = p1;
                    k = 0;
                } else {
                    a = p2;
                    b = p1;
                    k = 1;
                }
                cam_pair_keys_build(a, b, k, 1);
            }
        }
        draw_lock_set(0);
        D_80243BD4 = 0x5A;
        D_80243BD0 = 2;
        round_kind = 2;
        h8_slots_pair_state7_set(FIELD(((u8 **)char_variants)[((Chr_80166440 *)p2)->chr], u8, 7),
                      FIELD(((u8 **)char_variants)[((Chr_80166440 *)p1)->chr], u8, 7));
        break;
    case 2:
        if (D_80243BD4-- < 0) {
            D_80243BD0 = 3;
            D_80243BB8 = 3;
            D_802FE21A[0] = 0;
        } else {
            camera_round_update((s32)p1, (s32)p2);
            fighters_move_advance(p1, p2);
        }
        effects_frame_render(p1, p2);
        fighters_anim_draw(p1, p2);
        stage_extra_layer_update();
        stage_draw();
        fx_update_draw(1);
        stage_vram_anim_update();
        fighters_move_prop_effects(p1, p2);
        hit_fx_update_rec();
        fx_scatter_and_rec_update();
        if (fight_pad_pressed() & 0x8000) {
            D_802FE21A[0] = 0;
            D_80243BB8 = 3;
            D_80243BD0 = 6;
            break;
        }
        p1->prev_anim_frame = AS(u16, p1->anim_frame);
        p2->prev_anim_frame = AS(u16, p2->anim_frame);
        fighters_cancel_step(p1, p2);
        break;
    case 3:
        {
            CharSelect *tbl;
            s32 off;
            s32 st;
            tbl = (CharSelect *)char_select;
            side = D_80243BBC;
            off = side * 4;
            r = tbl->cur[side];
            st = --D_80243BB8;

            if (st == 2) {
                Player *ps;

                draw_lock_set(1);
                ps = &players[side];
                fighter_character_set(ps, tbl->chr[side][r], tbl->costume[side][r]);
                fighter_face_hands_reset(ps);
#ifdef PORT_PS1
                mokujin_pick_moveset(ps);       /* Unknown too has a style of the round */
#else
                if (ps->character == 0xF) {
                    ps->table = *(u16 *)(off + (u8 *)&D_80243BC8);
                }
#endif
                move_ptrs_fill(ps);
                fighter_tex_layout_set(side, r, 0);
                effects_bind_entry_and_reset(side, r, 0);
            } else if (st == 1) {
                char_models_load(side, r, 0);
            } else if (st == 0) {
                p2->active = 1;
                p1->active = 1;
                D_80243BD4 = 0x5A;
                D_80243BD0 = 4;
                D_80243BB8 = 3;
                D_80243BBC ^= 1;
            }
        }
        break;
    case 4:
        {
            CharSelect *tbl;
            s32 st;
            tbl = (CharSelect *)char_select;
            side = D_80243BBC;
            other = side ^ 1;
            r = tbl->other[other];
            st = --D_80243BB8;

            if (st == 2) {
                Player *ps = &players[side];

                fighter_character_set(ps, tbl->chr[other][r], tbl->costume[other][r]);
                fighter_face_hands_reset(ps);
#ifdef PORT_PS1
                mokujin_pick_moveset(ps);       /* Unknown too has a style of the round */
#else
                if (ps->character == 0xF) {
                    ps->table = *(u16 *)((side << 2) + (u32)&D_80243BC8);
                }
#endif
                move_ptrs_fill(ps);
                fighter_tex_layout_set(side, r, 1);
                effects_bind_entry_and_reset(side, r, 1);
            } else if (st == 1) {
                Player *pl;
                Player *po;
                Player *ps;
                s32 f;

                char_models_load(side, r, 1);
                po = &players[other];
                ps = &players[side];
                D_80243BC4 = 1;
                f = po->character == 0x21 && ps->character == 0x21;
                if (f) {
                    po->unk_3DD = 1;
                } else {
                    po->unk_3DD = 0;
                }
                ps->unk_3DD = 0;
                if (fighter_pair_pose_find((u8 *)p1, (u8 *)p2, D_8019E610) == 0) {
                    s32 now;

                    now = D_80243BBC;

                    p1->cur[0] = -0x1F4;
                    p1->x = -0x1F4;
                    p1->cur[2] = 0;
                    p1->z = 0;
                    p1->rot = 0;
                    p1->opp_angle_diff = 0;
                    p1->rot2 = 0;
                    p1->unk_000 = 0;
                    p1->unk_004 = 0;
                    p2->cur[0] = 0x1F4;
                    p2->x = 0x1F4;
                    p2->cur[2] = 0;
                    p2->z = 0;
                    p2->unk_000 = 0;
                    p2->unk_004 = 0;
                    p2->rot = 0;
                    p2->opp_angle_diff = 0;
                    p2->rot2 = 0;
                    fighter_round_start_move(p1, p2);
                    fighter_round_start_move(p2, p1);
                    cams_80166440(p1, p2);
                    if (now != 0) {
                        p1->z += 0x5DC;
                        p1->bones[2].world.t[2] += 0x5DC;
                    } else {
                        p1->z -= 0x5DC;
                        p1->bones[2].world.t[2] -= 0x5DC;
                    }
                    cam_blend_duration_set((s32)p1, (s32)p2, 0x5A);
                    b = p2;
                    if (D_80243BBC != 0) {
                        a = p1;
                        k = 0;
                    } else {
                        a = p2;
                        b = p1;
                        k = 1;
                    }
                    cam_pair_keys_build(a, b, k, 0);
                    both = p1->character == 0x21 && p2->character == 0x21;
                    if (both) {
                        players[side].active = 0;
                    }
                } else {
                    s32 i;
                    s32 found;
                    Player *bp;

                    bp = players;
                    for (i = 0; found = 1, i < 2; i++) {
                        if (bp[i].character == 0x13) {
                            s16 c = bp[i ^ 1].charno;

                            if (c == 0x42 || c == 0x6E) {
                                goto hit4;
                            }
                        }
                    }
                    found = 0;
                hit4:
                    if (found) {
                        players[side].active = 0;
                    }
                    cam_blend_duration_set((s32)p1, (s32)p2, 0x5A);
                    a = p1;
                    if (D_80243BBC != 0) {
                        b = p2;
                        k = 0;
                    } else {
                        a = p2;
                        b = p1;
                        k = 1;
                    }
                    cam_pair_keys_build(a, b, k, 1);
                }
            } else if (st == 0) {
                draw_lock_set(0);
                D_80243BD4 = 0x5A;
                D_80243BD0 = 5;
                fighter_blend_reset_hold_set(p1, 8);
                fighter_blend_reset_hold_set(p2, 8);
                D_80243BB8 = 3;
                round_kind = 2;
                h8_slots_pair_state8_set(FIELD(((u8 **)char_variants)[((Chr_80166440 *)p2)->chr], u8, 7),
                              FIELD(((u8 **)char_variants)[((Chr_80166440 *)p1)->chr], u8, 7));
                D_802FE21A[0] = 1;
            }
        }
        break;
    case 5:
        if (D_80243BD4-- < 0) {
            D_80243BD0 = 8;
            D_80243BB8 = 3;
            D_802FE21A[0] = 0;
        } else {
            camera_round_update((s32)p1, (s32)p2);
            fighters_move_advance(p1, p2);
        }
        effects_frame_render(p1, p2);
        fighters_anim_draw(p1, p2);
        stage_extra_layer_update();
        stage_draw();
        fx_update_draw(1);
        stage_vram_anim_update();
        fighters_move_prop_effects(p1, p2);
        hit_fx_update_rec();
        fx_scatter_and_rec_update();
        if (fight_pad_pressed() & 0x8000) {
            D_80243BD0 = 6;
            D_80243BB8 = 3;
            D_802FE21A[0] = 0;
            break;
        }
        p1->prev_anim_frame = AS(u16, p1->anim_frame);
        p2->prev_anim_frame = AS(u16, p2->anim_frame);
        fighters_cancel_step(p1, p2);
        break;
    case 6:
        fx_scatter_clear();
        effects_frame_render(p1, p2);
        fighters_anim_draw(p1, p2);
        stage_extra_layer_update();
        stage_draw();
        fx_update_draw(1);
        stage_vram_anim_update();
        fighters_move_prop_effects(p1, p2);
        hit_fx_update_rec();
        fx_scatter_and_rec_update();
        D_80243BD0 = 7;
        break;
    case 7:
        {
            CharSelect *tbl;
            s32 off;
            s32 st;
            tbl = (CharSelect *)char_select;
            side = D_80243BC0;
            off = side * 4;
            r = tbl->cur[side];
            st = --D_80243BB8;

            if (st == 2) {
                Player *ps;

                stage_light_record_apply(stage_id);
                shadow_matrix_init(stage_id);
                ps = &players[side];
                fighter_character_set(ps, tbl->chr[side][r], tbl->costume[side][r]);
                fighter_face_hands_reset(ps);
#ifdef PORT_PS1
                mokujin_pick_moveset(ps);       /* Unknown too has a style of the round */
#else
                if (ps->character == 0xF) {
                    ps->table = *(u16 *)(off + (u8 *)&D_80243BC8);
                }
#endif
                move_ptrs_fill(ps);
                draw_lock_set(1);
                fighter_tex_layout_set(side, r, 0);
                effects_bind_entry_and_reset(side, r, 0);
            } else if (st == 1) {
                char_models_load(side, r, 0);
            } else if (st == 0) {
                D_80243BD4 = 0x5A;
                D_80243BD0 = 8;
                D_80243BB8 = 3;
            }
        }
        break;
    case 8:
        {
            CharSelect *tbl;
            s32 off;
            s32 st;
            tbl = (CharSelect *)char_select;
            side = D_80243BC0 ^ 1;
            off = side * 4;
            r = tbl->cur[side];
            st = --D_80243BB8;

            if (st == 2) {
                Player *ps;

                stage_light_record_apply(stage_id);
                shadow_matrix_init(stage_id);
                ps = &players[side];
                fighter_character_set(ps, tbl->chr[side][r], tbl->costume[side][r]);
                fighter_face_hands_reset(ps);
#ifdef PORT_PS1
                mokujin_pick_moveset(ps);       /* Unknown too has a style of the round */
#else
                if (ps->character == 0xF) {
                    ps->table = *(u16 *)(off + (u8 *)&D_80243BC8);
                }
#endif
                move_ptrs_fill(ps);
                draw_lock_set(1);
                fighter_tex_layout_set(side, r, 0);
                effects_bind_entry_and_reset(side, r, 0);
                fx_scatter_clear();
            } else if (st == 1) {
                char_models_load(side, r, 0);
            } else if (st == 0) {
                p2->active = 1;
                p1->active = 1;
                D_80243BC4 = 0;
                special_pick_flags_set((u8 *)p1, (u8 *)p2);
                p1->x = 0;
                p1->cur[0] = 0;
                p1->z = 0;
                p1->cur[2] = 0;
                p2->x = 0;
                p2->cur[0] = 0;
                p2->z = 0;
                p2->cur[2] = 0;
                fighter_pair_start_set(p1, p2);
                cams_80166440(p1, p2);
                round_kind = 0;
                fighter_blend_reset_hold_set(p1, 8);
                fighter_blend_reset_hold_set(p2, 8);
                draw_lock_set(0);
                done = 1;
                D_802FE21A[0] = 1;
                D_80243BD0++;
            }
        }
        break;
    }
    return done;
}

s32 side_start_fighter_index_get(s32 arg0);
void fighter_character_set(void *arg0, s32 arg1, s32 arg2);
void fighter_face_hands_reset(Player *arg0);
void mokujin_pick_moveset(void *a0);
void move_ptrs_fill(Player *p);
void draw_lock_set(s32 a0);
void fighter_tex_layout_set(s32 a0, s32 a1, s32 a2);
void effects_bind_entry_and_reset(s32 a, s32 b, s32 c);
void char_models_load(s32 arg0, s32 arg1, s32 arg2);

/* One step per call of reloading both fighters (state D_80243BD0: 0-1 reset side 1, 2 load its models, 3 reset side
   2, 4 load its models), 1 once done */
s32 tag_reload_fighters_step(void)
{
    s32 done;
    Player *p1;
    Player *p2;
    s32 side;

    done = 0;
    p1 = players;
    p2 = p1 + 1;
    switch (D_80243BD0) {
    case 0:
    case 1:
        {
            u8 *tbl = char_select;
            u8 *sel;
            s32 r;
            u8 *e;

            side = p1->slot;
            sel = side * 4 + tbl;
            r = side_start_fighter_index_get(side);

            FIELD(sel, s32, 0x28) = r ^ 1;
            e = r * 4 + side * 8 + tbl;
            FIELD(sel, s32, 0x20) = r;
            fighter_character_set(p1, FIELD(e, s32, 0), FIELD(e, s32, 0x10));
            fighter_face_hands_reset(p1);
            mokujin_pick_moveset(p1);
            move_ptrs_fill(p1);
            draw_lock_set(1);
            fighter_tex_layout_set(side, r, 0);
            effects_bind_entry_and_reset(side, r, 0);
            draw_lock_set(0);
        }
        D_80243BD0 = 2;
        break;
    case 2:
        side = p1->slot;
        {
            CharSelect *tbl = (CharSelect *)char_select;
            char_models_load(side, tbl->cur[side], 0);
        }
        D_80243BD0 = 3;
        break;
    case 3:
        {
            u8 *tbl = char_select;
            u8 *sel;
            s32 r;
            u8 *e;

            side = p2->slot;
            sel = side * 4 + tbl;
            r = side_start_fighter_index_get(side);

            FIELD(sel, s32, 0x28) = r ^ 1;
            e = r * 4 + side * 8 + tbl;
            FIELD(sel, s32, 0x20) = r;
            fighter_character_set(p2, FIELD(e, s32, 0), FIELD(e, s32, 0x10));
            fighter_face_hands_reset(p2);
            mokujin_pick_moveset(p2);
            move_ptrs_fill(p2);
            draw_lock_set(1);
            fighter_tex_layout_set(side, r, 0);
            effects_bind_entry_and_reset(side, r, 0);
            draw_lock_set(0);
        }
        D_80243BD0 = 4;
        break;
    case 4:
        side = p2->slot;
        {
            CharSelect *tbl = (CharSelect *)char_select;
            char_models_load(side, tbl->cur[side], 0);
        }
        done = 1;
        break;
    }
    return done;
}

void slot_timer_set(s32 n, s32 v);
void fighter_character_set(void *arg0, s32 arg1, s32 arg2);
void fighter_face_hands_reset(Player *arg0);
void mokujin_pick_moveset(void *a0);
void move_ptrs_fill(Player *p);
void draw_lock_set(s32 a0);
void fighter_tex_layout_set(s32 a0, s32 a1, s32 a2);
void effects_bind_entry_and_reset(s32 a, s32 b, s32 c);
s32 fighter_pair_pose_find(Player *a, Player *b, u8 *tbl);
void char_models_load(s32 arg0, s32 arg1, s32 arg2);
void copy_selected_player_pose(void);
void fighter_pair_bones_set(Player *arg0, Player *arg1);

static inline void set_xz_801676D0(Player *q, s32 x0, s32 z0, s32 x1, s32 z1)
{
    q->bones[2].world.t[0] = x0;
    q->bones[2].world.t[2] = z0;
    q->bones[1].world.t[0] = x1;
    q->bones[1].world.t[2] = z1;
}

typedef struct {
    u8 pad[0x3D0];
    s32 life;
} Life_801676D0;

#ifdef PORT_PS1
/* 1 ON 1, in place of the next one: no partner to load, the winner alone, in the middle, with a pose of its own. */
s32 round_end_alone_step(Player *a, Player *b, s32 mode)
{
    Player *p;

    (void)mode;
    if (a->round_result <= 0 && b->round_result <= 0)
        return 1;
    D_80243BC4 = 1;
    for (p = players; p < players + 2; p++) {
        p->unk_1234 = 0;
        if (p->life == 0)
            p->life = 10;
        p->x = p->y = p->z = 0;
        p->rot = p->rot2 = 0;
        p->push_duration = p->push_velocity = 0;
    }
    fighter_pair_bones_set(players, players + 1);
    return 1;
}
#endif

/* One step of the end-of-round partner change (state D_80243BD0): reload the winning side partner, intro pose
   lookup, models, fighter placement; 1 once done */
s32 round_end_partner_load_step(Player *a, Player *b, s32 mode)
{
    s32 done;
    Player *w;
    s32 slot;
    s32 other;
    s32 r;

    done = 0;
    if (mode == 0) {
        if (a->round_result > 0) {
            w = b;
        } else if (b->round_result > 0) {
            w = a;
        } else {
            return 1;
        }
    } else {
        if (a->round_result > 0) {
            w = a;
        } else if (b->round_result > 0) {
            w = b;
        } else {
            return 1;
        }
    }
    slot = w->slot;
    other = (s16)(AS(u16, w->slot) ^ 1);
    {
        CharSelect *tb = (CharSelect *)char_select;
        r = tb->other[other];
    }
    switch (D_80243BD0) {
    case 0:
        D_80243BC4 = 1;
        slot_timer_set(slot, 0x14);
        D_80243BD0 = 1;
    case 1:
        {
            CharSelect *tb = (CharSelect *)char_select;
            fighter_character_set(w, tb->chr[other][r], tb->costume[other][r]);
        }
        fighter_face_hands_reset(w);
        mokujin_pick_moveset(w);
        move_ptrs_fill((Player *)w);
        draw_lock_set(1);
        fighter_tex_layout_set(slot, r, 1);
        effects_bind_entry_and_reset(slot, r, 1);
        {
            Player *po;
            Player *ps;
            s32 f;
            s32 pl = (s32)players;

            {
                s32 o = other * 0x1A60;
                po = (Player *)(o + pl);
            }
            {
                s32 o = slot * 0x1A60;
                ps = (Player *)(o + pl);
            }
            f = 0;

            if (po->character == 0x21) {
                f = ps->character == 0x21;
            }
            if (f) {
                po->unk_3DD = 1;
            } else {
                po->unk_3DD = 0;
            }
            ps->unk_3DD = 0;
        }
        if (mode == 0) {
            fighter_pair_pose_find(a, b, D_8019F0C8);
        } else if (mode == 1) {
            fighter_pair_pose_find(a, b, D_8019F5D0);
        }
        D_80243BD0 = 2;
        if (a->life == 0) {
            a->life = 10;
        }
        if (b->life == 0) {
            b->life = 10;
        }
        draw_lock_set(0);
        break;
    case 2:
        char_models_load(slot, r, 1);
        D_80243BD0 = 3;
        a->x = 0;
        b->x = 0x400;
        a->y = 0;
        b->y = 0;
        {
            Player *pl = players;
            pl[other].z = 0;
        }
        if (mode == 0) {
            w->z = -0xC00;
        } else {
            w->z = 0;
        }
        b->rot2 = 0;
        b->rot = 0;
        a->rot2 = 0;
        a->rot = 0;
        {
            s32 k;
            Player *q;

            for (k = 0, q = a; k < 2; k++, q = b) {
                s32 x = q->x;
                s32 z = q->z;

                q->bones[2].world.t[1] = -0x591;
                q->bones[1].world.t[1] = -0x41B;
                q->cur[0] = x;
                q->cur[2] = z;
                {
                    s32 x0;
                    s32 z0;
                    s32 x1;
                    s32 z1;

                    x0 = x;
                    z0 = z;
                    x1 = x;
                    z1 = z;
                    set_xz_801676D0(q, x0, z0, x1, z1);
                }
            }
        }
        if (a->unk_3DD) {
            copy_selected_player_pose();
        }
        if (b->unk_3DD) {
            copy_selected_player_pose();
        }
    case 3:
        slot_timer_set(slot, 0);
        done = 1;
        a->push_duration = 0;
        a->push_velocity = 0;
        b->push_duration = 0;
        b->push_velocity = 0;
        break;
    }
    return done;
}

void fighter_pair_bones_set(Player *arg0, Player *arg1)
{
    s32 temp_v0;
    s32 temp_v1;
    s32 var_t1;
    s32 c1;
    s32 c2;
    s32 x0;
    s32 x1;
    s32 x2;
    s32 x3;
    Player *var_t0;
    Player *keep;

    keep = arg1;
    var_t1 = 0;
    var_t0 = arg0;
    c1 = -0x591;
    c2 = -0x41B;
    do {
        temp_v0 = var_t0->x;
        temp_v1 = var_t0->z;
        var_t1 += 1;
        var_t0->bones[2].world.t[1] = c1;
        var_t0->bones[1].world.t[1] = c2;
        x0 = temp_v0;
        x1 = temp_v1;
        x2 = temp_v0;
        x3 = temp_v1;
        var_t0->cur[0] = temp_v0;
        var_t0->cur[2] = temp_v1;
        var_t0->bones[2].world.t[0] = x0;
        var_t0->bones[2].world.t[2] = x1;
        var_t0->bones[1].world.t[0] = x2;
        var_t0->bones[1].world.t[2] = x3;
        var_t0 = keep;
    } while (var_t1 < 2);
}

u16 char_flag_bit1_flip_maybe(u16 a0, s32 a1)
{
    u16 v1;

    v1 = a1;
    if (D_8001EC88[a0] != 0)
        v1 = a1 ^ 2;
    return v1;
}

s32 fighter_pair_hide_test_maybe(void)
{
    s32 k;
    Player *p;
    u8 *base;
    s32 i;
    s16 v;
    s32 c13;
    s32 c42;
    s32 c6e;
    Player *q;

    i = 0;
    c13 = 0x13;
    c42 = 0x42;
    c6e = 0x6E;
    base = (u8 *)players;
    p = players;
loop_1:
    if (FIELD(p, s16, 0x1A) == c13) {
        k = i ^ 1;
        q = (u8 *)(k * 0x1A60 + (s32)base);
        v = q->charno;
        if (v == c42) {
            return 1;
        }
        i += 1;
        if (v == c6e) {
            return 1;
        }
        goto block_6;
    }
    i += 1;
block_6:
    p = (Player *)((u8 *)p + 0x1A60);
    if (i < 2) {
        goto loop_1;
    }
    return 0;
}

s32 fighter_pair_special_test(Player *arg0, Player *arg1)
{
    s32 var_a2;

#ifdef PORT_PS1
    if (port_one)               /* only the winner is shown */
        return 1;
#endif
    var_a2 = 0;
    if (arg0->character == 0x21) {
        var_a2 = arg1->character == 0x21;
    }
    return var_a2;
}

extern s32 D_80243BC4;

void tag_entrance_flag_clear_maybe(void)
{
    D_80243BC4 = 0;
}

s32 tag_entrance_flag_get_maybe(void)
{
    return D_80243BC4;
}

s32 set_character_extra_parts(Player *);

/* Per character id (0x1E), set the extra model/effect pointers 0x11FC-0x120C and their screen offset 0x1210/0x1212 */
s32 set_character_extra_parts(Player *arg0)
{
    Player *p;
    s16 v;
    s16 unused_frame[4]; /* never read */

    p = (u8 *)arg0;
    p->unk_11FC = 0;
    p->unk_1200 = 0;
    v = AS(u16, p->charno) - 0x3A;
    p->unk_1204 = 0;
    switch (v) {
    case 42:
    case 49:
        p->unk_11FC = (s32)D_8019FA4C;
        p->unk_1200 = (s32)D_8019FA4C + 0x10;
        break;
    case 20:
        p->unk_1204 = (s32)D_8019FA6C;
        p->unk_120C = (s32)p + 0xD74;
        p->unk_1210 = p->unk_11E8 + 0x40;
        p->unk_1212 = p->unk_11EA + 0x70;
        break;
    case 0:
        p->unk_1204 = (s32)D_8019FA7C;
        p->unk_120C = (s32)p + 0xC34;
        p->unk_1210 = p->unk_11E8 + 0x90;
        p->unk_1212 = p->unk_11EA + 0x58;
        break;
    case 1:
        p->unk_1204 = (s32)D_8019FA7C;
        p->unk_120C = (s32)p + 0xC34;
        p->unk_1210 = p->unk_11E8 + 0x90;
        p->unk_1212 = p->unk_11EA + 0x70;
        break;
    case 57:
        p->unk_1204 = (s32)D_8019FA8C;
        p->unk_120C = (s32)p + 0xC34;
        p->unk_1210 = p->unk_11E8 + 0x40;
        p->unk_1212 = p->unk_11EA + 0x70;
        break;
    }
}

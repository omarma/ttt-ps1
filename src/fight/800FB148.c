/* Fight: functions 800FB148-800FC654 of the arcade program. */
#include "common.h"

s32 hit_detect_capsules_test(Player *, Player *, void *, void *);
HitEntry *hit_list_select(Player *, Player *, Move *);

void hit_detect(Player *a, Player *b)
{
    s16 n;
    s16 v;
    Player *p;
    Player *x;
    Player *y;
    Move *mv;
    HitEntry *h;
    s16 mask;
    s32 r;
    u16 k;
    u32 idx;

    n = 0;
    p = a;
    do {
        n++;
        p->hit_this_frame = 0;
        p->hit_landed = 0;
        p->whiffed = 0;
        p->hitstun = 0;
        p->clean_hit = 0;
        p = b;
    } while (n < 2);

    r = hit_detect_capsules_test(a, b, (u8 *)a + 0x378, (u8 *)b + 0x378);

    for (x = a, y = b, mask = 1, n = 0; n < 2; n++, x = b, y = a, mask = 2) {
        if (x->move_id == 0x10F && y->window_kind_maybe == 0xD) {
            mv = y->move;
            v = y->anim_frame;
            if (!(v < mv->air_start || mv->air_end - 5 < v))
                continue;
            if (y->in_air != 0)
                continue;
        }

        if (x->move_id == 0x907) {
            if (y->in_air == 0 &&
                (y->move->attrs & 0x400) == 0)
                continue;
        }

        if (y->unk_1302 != 0)
            continue;

        k = x->move_id;
        if (y->unk_106 == 2)
            k |= 1;
        if (x->active == 0)
            continue;
        if (y->active == 0)
            continue;
        if (x->unk_0DD != 0)
            continue;
        if ((mask & r) == 0)
            continue;
        if ((k & (u16)y->move_attr & 7) == 0)
            continue;
        if (x->attack_damage == 0) {
            if (y->life == 0 || y->unk_11E != 0)
                continue;
        }

        x->unk_0DD = 1;
        x->hit_connected = 1;
        x->hit_landed = 1;
        y->hit_this_move = 1;
        y->hit_this_frame = 1;
        y->hitstun = (s8)x->move->hitstun;
        y->unk_108 = x->unk_107;

        h = hit_list_select(x, y, x->move);
        if ((u32)fighters_distance < h->threshold) {
            h = hit_list_select(x, y, x->move);
            idx = h->reactions_counter;
            y->clean_hit = 1;
            y->reactions = &((ReactionSet *)reaction_sets)[idx];
        } else {
            h = hit_list_select(x, y, x->move);
            idx = h->reactions;
            y->reactions = &((ReactionSet *)reaction_sets)[idx];
        }

        if (x->attack_damage != 0 || y->in_air != 0)
            y->hit_cooldown = 4;

    }
    n = 0;
    x = a;
    do {
        if (x->move->active_end == x->anim_frame) {
            if (x->hit_connected == 0)
                x->whiffed = 1;
        }
        n++;
        x = b;
    } while (n < 2);
}

double __floatsidf(s32);
double __muldf3(double, double);
double __subdf3(double, double);
s32 __fixdfsi(double);
void replay_start_frame_set(Player *p);
void hit_spark_spawn_rec(s32, void *);
s32 apply_pair_rules(u8, u8, u8, u8, s32, s32);
void hit_impact(s16, Player *, s16, void *);

void hit_resolve_pair(Player *a, Player *b)
{
    void *ref;
    s32 k;
    s32 sp20;
    s32 life;
    Player *s;
    s32 spd;
    s32 w;
    Player *o;
    s32 i;
    Player *p;
    u8 *tbl;
    u8 *tb2;
    s32 d;
    s32 v;
    s32 r;
    s32 ec;
    s16 raw;
    s16 n;
    u8 *t1;
    u8 *t2;

    sp20 = 0;
    i = 0;
    p = a;
    do {
        i++;
        p->counter_hit = 0;
        p->ko = 0;
        p->hit_damage_abs = 0;
        p->hit_guarded = 0;
        p->got_hit = 0;
        p = b;
    } while (i < 2);

    i = 0;
    s = a;
    o = p;
    do {
        ref = (u8 *)s + 0x378;
        life = s->life;

        if (o->throw_dmg_state == 1) {
            w = o->throw_damage;
            if (w == 0) {
                w = o->attack_damage;
            }
            d = w << 12;
            if (o->unk_14A == 0 && s->unk_14A == 0 && o->unk_3DC != 0) {
                w = (w * 13) / 10;
                d = w << 12;
            }
            s->life = s->life - d;
            s->unk_3D4 = __fixdfsi(__subdf3(__floatsidf(s->unk_3D4),
                __muldf3(__floatsidf(d), 0.6)));
            s->hit_damage_abs = s->hit_damage_abs + w;
        }

        if (s->throw_dmg_state == 2) {
            w = s->throw_damage;
            if (w == 0) {
                w = s->attack_damage;
            }
            d = w << 12;
            if (o->unk_14A == 0 && s->unk_14A == 0 && o->unk_3DC != 0) {
                w = (w * 13) / 10;
                d = w << 12;
            }
            s->life = s->life - d;
            s->unk_3D4 = __fixdfsi(__subdf3(__floatsidf(s->unk_3D4),
                __muldf3(__floatsidf(d), 0.6)));
            s->hit_damage_abs = s->hit_damage_abs + w;
        }

        if (s->throw_dmg_state == 3) {
            w = s->throw_damage;
            if (w == 0) {
                w = o->attack_damage;
            }
            s->life = s->life + (w << 12);
        }

        if (s->hit_this_frame != 0) {
            raw = AS(u16, o->attack_damage);
            spd = raw;
            if (spd < 0) {
                spd = -spd;
            }
            k = spd;
            if (spd > 0) {
                if ((s->hit_level & o->move_id) && s->opp_angle_diff < 0x4000) {
                    if (D_80243590 != 0 || o->unk_14A != 0) {
                        s->hit_guarded = 1;
                        sp20 = (raw * 0xA000) / 100;
                        s->life = s->life - sp20;
                    }
                    if (s->life > 0) {
                        hit_spark_spawn_rec(2, ref);
                        s->hit_guarded = 1;
                    } else {
                        hit_impact(sp20 >> 16, s, (s16)(1 - i), ref);
                        s->got_hit = 1;
                    }
                } else {
                    if (s->clean_hit != 0) {
                        spd = spd + spd / 2;
                    }
                    if ((s->attack_damage != 0 &&
                         s->anim_frame < s->move->active_start) ||
                        s->unk_14A != 0 || o->unk_14A != 0) {
                        s->counter_hit = 1;
                        v = s->attack_damage;
                        if (v < 0) {
                            v = -v;
                        }
                        if (o->unk_14A != 0 || s->unk_14A != 0) {
                            v = (spd * 2 + spd) / 10;
                        } else {
                            n = s->move->active_start;
                            if (n == 0 || n < s->anim_frame) {
                                n = AS(u16, s->anim_frame);
                            }
                            v = ((v * 2 + v) / 10 * s->anim_frame) / n;
                        }
                        spd = ((spd * 12) / 10) + v;
                    }
                    if (s->in_air != 0 || (s->move->attrs & 0x400)) {
                        ec = s->air_hits;
                        if (ec != 0) {
                            if (ec > 0)
                                goto half;
                            if (ec != -1)
                                goto half;
                            s->unk_112 = 1;
                            AS(u16, s->air_hits) = AS(u16, s->air_hits) + 1;
                            spd = (s16)((spd * 80) / 100);
                            goto done;
                        } else {
                            if (o->unk_3DD == 1) {
                                s->unk_112 = 1;
                            }
                            spd = (s16)((spd * 80) / 100);
                            goto done;
                        }
half:
                        spd = (s16)(spd / 2);
done:;
                    }
                    d = spd << 12;
                    if (o->unk_14A == 0 && s->unk_14A == 0 && o->unk_3DC != 0) {
                        spd = (spd * 13) / 10;
                        d = spd << 12;
                    }
                    s->life = s->life - d;
                    if (s->unk_112 == 1) {
                        r = __fixdfsi(__subdf3(__floatsidf(s->unk_3D4),
                            __muldf3(__floatsidf(d), 1.4)));
                        s->unk_3D4 = r;
                        if (r < s->life) {
                            s->unk_3D4 = s->life;
                        }
                    } else {
                        s->unk_3D4 = __fixdfsi(__subdf3(__floatsidf(s->unk_3D4),
                            __muldf3(__floatsidf(d), 0.6)));
                    }
                    v = spd;
                    if (spd < k) {
                        v = k;
                    }
                    hit_impact(v, s, (s16)(1 - i), ref);
                    s->got_hit = 1;
                    tbl = char_select;
                    {
                    u8 *x1 = (u8 *)(FIELD(tbl + s->slot * 4, s32, 0x28) * 4 + s->slot * 8 + (s32)tbl);
                    u8 *x2 = (u8 *)(FIELD(tbl + s->slot * 4, s32, 0x20) * 4 + s->slot * 8 + (s32)tbl);
                    r = apply_pair_rules(x1[0], x1[0x10], x2[0], x2[0x10], 4, 1);
                    }
                    {
                    u8 *x3 = (u8 *)(FIELD(tbl + s->slot * 4, s32, 0x28) * 4 + s->slot * 8 + (s32)tbl);
                    FIELD(x3, s32, 0x60) += r;
                    }
                    s->hit_damage_abs = s->hit_damage_abs + spd;
                }
            } else if (spd == 0) {
                s->hit_guarded = 1;
                tb2 = char_select;
                {
                u8 *x1 = (u8 *)(FIELD(tb2 + s->slot * 4, s32, 0x28) * 4 + s->slot * 8 + (s32)tb2);
                u8 *x2 = (u8 *)(FIELD(tb2 + s->slot * 4, s32, 0x20) * 4 + s->slot * 8 + (s32)tb2);
                r = apply_pair_rules(x1[0], x1[0x10], x2[0], x2[0x10], 6, 1);
                }
                {
                u8 *x3 = (u8 *)(FIELD(tb2 + s->slot * 4, s32, 0x28) * 4 + s->slot * 8 + (s32)tb2);
                FIELD(x3, s32, 0x60) += r;
                }
                hit_spark_spawn_rec(1, ref);
            }
        }

        if (D_802435DC != 0) {
            s->life = life;
        }
        if (s->unk_3D4 < 0) {
            s->unk_3D4 = 0;
        }
        if (s->unk_3DD == 1 && s->unk_3D4 != 0) {
            if (s->life <= 0) {
                s->life = 1;
            }
        } else if (s->life < 0) {
            s->life = 0;
        }
        if (s->life > s->unk_3D4) {
            s->life = s->unk_3D4;
        }
        i++;
        s = b;
        o = a;
    } while (i < 2);

    i = 0;
    s = o;
    o = b;
    do {
        if (s->life == 0 && D_802435DC == 0) {
            s->ko = 1;
            if (D_802435D8 == 0) {
                replay_start_frame_set(o);
                D_802435D8 = 1;
            }
        }
        i++;
        s = b;
        o = a;
    } while (i < 2);
}

void hit_fx_spawn_rec(s32, void *, s32);
void hit_spark_spawn_rec(s32, void *);
s32 char_hand_pose_alt_get_maybe(Player *p);
s32 char_hand_pose_default_get(Player *p);
void hand_pose_request(Player *, s32, s32, s32);
void camera_script_start(s32);
void fx_scatter_spawn_cam_rec(void *);
void fighter_face_hands_reset(Player *);

typedef struct {
    s32 x, y, z, pad;
    s16 a, b, c;
    u8 pad2[0xA];
} PropVec;

void move_prop_effects(Player *p)
{
    PropVec s;
    u16 *q;
    u16 n;
    u16 w;
    u16 t;
    s32 arg;
    Player *r;
    s32 d;
    s32 hi;
    s32 lo;

    n = AS(u16, p->slot);
    q = (u16 *)p->move->props;
    p->throw_dmg_state = 0;
    if (p->active == 0 || q == NULL || *q == 0)
        return;
    do {
        if (p->anim_frame >= q[0] && AS(s16, p->prev_anim_frame) < q[0]) {
            w = q[1];
            arg = w & 0xFF;
            t = w >> 8;
            if (t >= 10 && t < 24) {
                r = (u8 *)p + arg * 0x50;
                s.x = r->bones[0].world.t[0];
                s.y = r->bones[0].world.t[1];
                s.z = r->bones[0].world.t[2];
                s.a = 0;
                s.b = 0;
                s.c = 0;
                switch (t) {
                case 10:
                    hit_fx_spawn_rec((s16)n, &s, 0);
                    break;
                case 11:
                    hit_fx_spawn_rec(1 - (s16)n, &s, 0);
                    break;
                case 12:
                    hit_spark_spawn_rec(0, &s);
                    break;
                case 13:
                    hit_spark_spawn_rec(1, &s);
                    break;
                case 14:
                    hit_spark_spawn_rec(3, &s);
                    break;
                case 15:
                    hit_spark_spawn_rec(2, &s);
                    break;
                case 23:
                    break;
                }
            } else if (t >= 0x1B && t < 0x4B) {
                p->unk_10B = 1;
                d = t - 0x1B;
                hi = d / 16;
                if (hi == 0)
                    hi = 3;
                lo = d % 16;
                if (t == 0x21) {
                    hand_pose_request(p, hi, char_hand_pose_alt_get_maybe(p), arg);
                } else if (t == 0x22) {
                    hand_pose_request(p, hi, char_hand_pose_default_get(p), arg);
                } else {
                    hand_pose_request(p, hi, lo, ((u8 *)q)[2]);
                }
            } else {
                switch (t) {
                case 1:
                    camera_script_start(0);
                    break;
                case 2:
                    camera_script_start(1);
                    break;
                case 3:
                    camera_script_start(2);
                    break;
                case 4:
                    fx_scatter_spawn_cam_rec((u8 *)p + 0x53C);
                    break;
                case 6:
                    fighter_face_hands_reset(p);
                    (&D_80243C10)[(s16)n] = 1;
                    break;
                case 7:
                    p->unk_51C = 1;
                    break;
                case 8:
                    p->unk_51C = 0;
                    break;
                case 9:
                    *(Move **)(D_80243A80 + (p->slot << 2)) = p->move;
                    D_80243A78[p->slot] = 1;
                    D_80243A76[p->slot] = arg;
                    break;
                case 24:
                    p->throw_dmg_state = 1;
                    p->throw_damage = arg;
                    break;
                case 25:
                    p->throw_dmg_state = 2;
                    p->throw_damage = arg;
                    break;
                case 26:
                    p->throw_dmg_state = 3;
                    p->throw_damage = arg;
                    break;
                }
            }
        }
        q += 2;
    } while (*q != 0);
}

void loop_players_state_clear(void)
{
    D_80242E88[0] = 0;
}

u16 fight_pad_pressed(void)
{
    u16 a, b;
    switch (fight_human_mask) {
    case 0:
        break;
    case 1:
        return pad_pressed[0];
    case 2:
        return D_80243544[0];
    case 3:
        a = pad_pressed[0];
        b = D_80243544[0];
        return b | a;
    }
    return 0;
}

void fighter_input_reset();
void fighter_input_update(Player *);
void h8_slot_side_id_set(s16, s32, u16);

void fighter_input_step(Player *p)
{
    u8 v = p->unk_10E;

    switch (v) {
    case 0:
        fighter_input_reset(p);
        break;
    case 1:
        if (p->life == 0 ||
            (p->unk_3E6 >= 3 && D_802435DC != 0)) {
            fighter_input_reset(p);
            break;
        }
        fighter_input_update(p);
        {
            u8 *q = (u8 *)p + p->history_pos * 2;
            h8_slot_side_id_set(p->slot, p->unk_3E6 >= 3,
                          FIELD(q, u16, 0x404));
        }
        break;
    case 2:
        break;
    }
}

s16 angle_to_opponent(s32, s32);

/* Angle from a to b in the 4096-step table; a gets it, b the opposite one. */
void fighter_opponent_angle_update(Player *a, Player *b)
{
    s16 ang;
    s32 v;
    s32 t;
    s32 rem;
    s32 dx;
    s32 dz;
    s32 k;

    k = -0x8000;
    dx = b->cur[0] - a->cur[0];
    dz = b->cur[2] - a->cur[2];
    ang = angle_to_opponent(dz, dx);
    FIELD(a, s16, 0x26) = ang;
    D_8024358C = ang;
    v = *(s32 *)D_802E0794;
    t = v;
    if (t < 0)
        t += 0xFFF;
    rem = v - ((t >> 12) << 12);
    a->unk_034 = ((0x400 - rem) * 16) % 65535;
    b->angle_opp = ang + k;
    b->unk_034 = a->unk_034 + k;
}

/* Keeps x and z of players 0 and 1, resets three counters. */
void fighter_pos_save_init(void)
{
    s32 i;
    for (i = 0; i < 2; i++) {
        D_802A72D8[i].x = players[i].x;
        D_802A72D8[i].z = players[i].z;
    }
    D_802435F0[0] = 100;
    D_802435FC = 0;
    D_802435F8 = 0;
}

void stage_base_color_set(s32);
void hit_light_tick(void);
void shadow_matrix_update(void);
void draw_frame_counter_step(void);
void fighter_anim_step(Player *);

void fighters_anim_draw(Player *a, Player *b)
{
    stage_base_color_set(stage_id);
    hit_light_tick();
    shadow_matrix_update();
    draw_frame_counter_step();
    if (a->active)
        fighter_anim_step(a);
    if (b->active)
        fighter_anim_step(b);
}

/* Copies cur to prev (no delta). */
void fighter_pos_prev_save(Player *p)
{
    p->prev[0] = p->cur[0];
    p->prev[1] = p->cur[1];
    p->prev[2] = p->cur[2];
}

/* Speed of a player: delta = cur - prev, prev = cur. */
void fighter_pos_delta_update(Player *p)
{
    p->delta[0] = p->cur[0] - p->prev[0];
    p->delta[1] = p->cur[1] - p->prev[1];
    p->delta[2] = p->cur[2] - p->prev[2];
    p->prev[0] = p->cur[0];
    p->prev[1] = p->cur[1];
    p->prev[2] = p->cur[2];
}

/* Vector of the first capsule of a (p1 to p0), copied to b when the hit of a has landed. */
void fighter_attack_vec_update(Player *a, Player *b)
{
    a->attack_vec[0] = a->capsules[0].p0.x - a->capsules[0].p1.x;
    a->attack_vec[1] = a->capsules[0].p0.y - a->capsules[0].p1.y;
    a->attack_vec[2] = a->capsules[0].p0.z - a->capsules[0].p1.z;
    if (a->hit_landed != 0) {
        b->hit_attack_vec[0] = a->attack_vec[0];
        b->hit_attack_vec[1] = a->attack_vec[1];
        b->hit_attack_vec[2] = a->attack_vec[2];
    }
}

void fighter_body_push_pair();

void fighters_push_apply_maybe(Player *a, Player *b)
{
    s32 i;
    Player *x;

    if (a->held == 0 && b->held == 0) {
        fighter_body_push_pair(a, b);
        i = 0;
        x = a;
        do {
            i++;
            x->x += x->push.x;
            x->y += x->push.y;
            x->z += x->push.z;
            x->cur[0] += x->push.x;
            x->cur[1] += x->push.y;
            x->cur[2] += x->push.z;
            x = b;
        } while (i < 2);
    }
}

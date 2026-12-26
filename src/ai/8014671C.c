/* AI: functions 8014671C-8014C000 of the arcade program. */
#include "common.h"

typedef struct {
    s32 flag;
    s32 a[5];
    s32 b[5];
} AiWork_8014671C;

/* Resets the AI work area camera_work (words): clears the five pairs [1..5] and [6..10], then sets
   the defaults (word 1 = 0x1000, word 0 = 1, the -1 markers) and D_80243938 = 1. */
void ai_work_reset_maybe(void)
{
    s32 i;
    AiWork_8014671C *w;

    w = (AiWork_8014671C *)camera_work;
    i = 0;
    do {
        w->b[i] = 0;
        w->a[i] = 0;
        i++;
    } while (i < 5);
    camera_work[1] = 0x1000;
    camera_work[0] = 1;
    camera_work[14] = -1;
    camera_work[17] = -1;
    camera_work[16] = -1;
    camera_work[15] = -1;
    camera_work[20] = -1;
    camera_work[19] = -1;
    camera_work[11] = 0;
    camera_work[46] = 0;
    camera_work[48] = -1;
    camera_work[47] = -1;
    camera_work[32] = 0;
    camera_work[31] = 0;
    D_80243938[0] = 1;
}

void camera_targets_update_maybe(Player *arg0, Player *arg1, s32 snap);
s32 camera_shot_start_maybe(Player *arg0, Player *arg1);
s32 camera_throw_shot_pick(u8 *p1, u8 *p2, s32 use2, s32 a3);
s32 camera_seq_shot_angles_set_maybe(Player *arg0, Player *arg1);
s32 camera_throw_shot_over(u8 *p, u8 *q);
s32 camera_seq_record_field2_get(void);
s32 camera_shot_field6_get(void);
s16 camera_shot_kind_get(void);
void camera_key_copy_to_slot4(s32 n);
s32 camera_seq_shot_update(void *arg0, void *arg1, s32 a2, s32 a3, s32 a4);
s32 camera_track_aux_clear_maybe();
void ai_work_reset_maybe(void);
void camera_shot_update_maybe(void *arg0, void *arg1, s32 a2, s32 a3, s32 a4);
s32 camera_follow_update(s32 a0, s32 a1, s32 a2, s32 a3);
s32 camera_key_apply(s32 i);
s32 camera_key_default_maybe(void *dst, s32 n);

typedef struct {
    s32 w[7];
} Rec28_80146798;

s32 camera_key_blend_80146798(Rec28_80146798, Rec28_80146798, s32) ALIAS("camera_key_blend");

typedef struct {
    s32 flag;
    s32 cur[5];
    s32 prev[5];
} AiCam_80146798;

/* +0x7C: the move each player held when the camera state last looked (index = player +0x14). */
typedef struct {
    s32 pad[0x1F];
    s32 move[2];
} CamHeld_80146798;

#define KIND_80146798(p) ((p)->move->flags >> 23)

s32 camera_state_update_maybe(Player *arg0, Player *arg1)
{
    s32 r;
    s32 f;
    s32 m;
    s32 bit;
    s32 i;
    s32 j;
    Rec28_80146798 a3k;
    Rec28_80146798 b3k;
    Rec28_80146798 a5k;
    Rec28_80146798 b5k;
    Rec28_80146798 a17k;
    Rec28_80146798 b17k;
    Rec28_80146798 a18k;
    Rec28_80146798 b18k;

    if (D_80243938[0] == 0) {
        return 0;
    }
    camera_targets_update_maybe(arg0, arg1, 0);
    if ((D_803057DC[0] == 0 && arg0->held == 0) || (D_803057DC[0] == 1 && arg1->held == 0)) {
        D_803057DC[0] = -1;
    }
    {
        s32 v = 0;
        Player *pl = players;

        /* which player (0 or 1) is in move kind 0xAE, -1 for none */
        if (KIND_80146798(pl) != 0xAE) {
            v = -1;
            pl++;
            if (KIND_80146798(pl) == 0xAE) {
                v = 1;
            }
        }
        camera_work[0x30] = v;
    }
    if (((CamHeld_80146798 *)camera_work)->move[arg0->slot] != 0
        && ((CamHeld_80146798 *)camera_work)->move[arg0->slot] != (s32)arg0->move) {
        ((CamHeld_80146798 *)camera_work)->move[arg0->slot] = 0;
    }
    if (((CamHeld_80146798 *)camera_work)->move[arg1->slot] != 0
        && ((CamHeld_80146798 *)camera_work)->move[arg1->slot] != (s32)arg1->move) {
        ((CamHeld_80146798 *)camera_work)->move[arg1->slot] = 0;
    }
    switch (camera_work[0]) {
    case 1:
        camera_work[0x15] = -1;
        camera_work[0xF] = -1;
        camera_work[0x14] = -1;
        camera_work[0x2F] = -1;
        if (camera_shot_start_maybe(arg0, arg1) == 0 && camera_work[0x11] < 0) {
            s32 d = arg0->held;

            if (d > 0 || arg1->held > 0) {
                s32 side;

                if ((u32)(KIND_80146798(arg0) - 0x11) < 0x58 && (u32)(KIND_80146798(arg1) - 0x11) < 0x58) {
                    break;
                }
                side = -1;
                {
                    s32 near = d < 1;
                    s32 a;
                    s32 b;

                    camera_work[0xC] = near;
                    camera_work[0x11] = near;
                    if (near == 0) {
                        s32 *t = D_80243948;

                        a = t[0];
                        b = t[1];
                        if (a == b) {
                            t = D_80243978;
                            a = t[0];
                            b = t[1];
                        }
                    } else {
                        s32 *t = D_80243948;

                        a = t[1];
                        b = t[0];
                        if (a == b) {
                            t = D_80243978;
                            a = t[1];
                            b = t[0];
                        }
                    }
                    if (a != b) {
                        side = (a < b) ^ 1;
                    }
                }
                camera_work[0xD] = side;
                camera_work[0x14] = -1;
                r = camera_throw_shot_pick(arg0, arg1, camera_work[0xC], side);
                if (r < 0) {
                    camera_work[0x15] = -1;
                    break;
                }
                if (camera_work[0x16] < 0) {
                    camera_work[0xE] = -1;
                    camera_work[0] = 6;
                    camera_work[0x10] = r;
                    camera_work[0xF] = r;
                } else {
                    camera_seq_shot_angles_set_maybe(arg0, arg1);
                    camera_work[0xE] = 0x10;
                    camera_work[0] = 3;
                    camera_work[0x10] = r;
                    camera_work[0xF] = r;
                }
            }
        }
        break;
    case 2:
        camera_work[2] = 0x1000;
        camera_work[3] = 0;
        camera_work[1] = 0;
        if (camera_shot_start_maybe(arg0, arg1) != 0) {
            camera_work[0x15] = -1;
            camera_work[2] = 0;
            camera_work[5] = 0x1000;
            camera_work[3] = 0;
            camera_work[1] = 0;
            break;
        }
        if ((camera_work[0xC] == 0 && camera_throw_shot_over(arg0, arg1) != 0) || (camera_work[0xC] == 1 && camera_throw_shot_over(arg1, arg0) != 0)) {
            r = camera_seq_record_field2_get();
            camera_work[0] = 4;
            camera_work[0x10] = r;
            camera_work[0xF] = r;
        }
        break;
    case 8:
        r = camera_work[0x13];
        camera_work[2] = 0x1000;
        camera_work[3] = 0;
        camera_work[1] = 0;
        r--;
        camera_work[0x13] = r;
        if (camera_shot_field6_get() < r) {
            break;
        }
        r = camera_shot_field6_get();
        camera_shot_kind_get();
        camera_work[0] = 9;
        camera_work[0x10] = r;
        camera_work[0xF] = r;
        break;
    case 14:
        if (camera_work[0xE] >= 0) {
            if ((camera_work[0xE] = camera_work[0xE] - 1) == 0) {
                camera_key_copy_to_slot4(3);
            }
            break;
        }
        {
            s32 n = camera_work[0xF];
            s32 t = (n << 12) / camera_work[0x10];

            camera_work[2] = 0;
            camera_work[3] = 0;
            camera_work[0xF] = --n;
            camera_work[0x13]--;
            camera_work[1] = t;
            camera_work[5] = 0x1000 - t;
            if (n <= 0) {
                camera_work[0] = 0xF;
            }
        }
        break;
    case 15:
        r = camera_work[0x13];
        camera_work[5] = 0x1000;
        camera_work[2] = 0;
        camera_work[1] = 0;
        camera_work[3] = 0;
        r--;
        camera_work[0x13] = r;
        if (camera_shot_field6_get() < r) {
            break;
        }
        r = camera_shot_field6_get();
        camera_work[0] = 5;
        camera_work[0x10] = r;
        camera_work[0xF] = r;
        break;
    case 12:
        if (camera_work[0xE] >= 0) {
            camera_work[0xE]--;
            break;
        }
        {
            s32 n = camera_work[0xF];
            s32 t = (n << 12) / camera_work[0x10];

            camera_work[1] = 0;
            camera_work[3] = 0;
            camera_work[0xF] = --n;
            camera_work[0x13]--;
            camera_work[5] = t;
            camera_work[2] = 0x1000 - t;
            if (n <= 0) {
                camera_work[0] = 8;
            }
        }
        break;
    case 7:
        if (camera_work[0xE] >= 0) {
            camera_work[0xE]--;
            break;
        }
        {
            s32 n = camera_work[0xF];
            s32 t = (n << 12) / camera_work[0x10];

            camera_work[5] = 0;
            camera_work[3] = 0;
            camera_work[0xF] = --n;
            camera_work[0x13]--;
            camera_work[1] = t;
            camera_work[2] = 0x1000 - t;
            if (n <= 0) {
                camera_work[0] = 8;
            }
        }
        break;
    case 10:
        if (camera_work[0xE] >= 0) {
            camera_work[0xE]--;
            if (KIND_80146798(arg0) == 3 || KIND_80146798(arg1) == 3) {
                camera_work[0x15] = -1;
                camera_work[0xE] = -1;
                camera_work[0] = 1;
            }
            break;
        }
        {
            s32 n = camera_work[0xF];
            s32 t = (n << 12) / camera_work[0x10];

            camera_work[5] = 0;
            camera_work[3] = 0;
            camera_work[0xF] = --n;
            camera_work[0x13]--;
            camera_work[1] = t;
            camera_work[2] = 0x1000 - t;
            if (n <= 0) {
                camera_work[0] = 8;
            }
        }
        break;
    case 13:
        if (camera_work[0xE] >= 0) {
            camera_work[0xE]--;
            if (KIND_80146798(arg0) == 3 || KIND_80146798(arg1) == 3) {
                camera_work[0x15] = -1;
                camera_work[0xE] = -1;
                camera_work[0] = 1;
            }
            break;
        }
        {
            s32 n = camera_work[0xF];
            s32 t = (n << 12) / camera_work[0x10];

            camera_work[1] = 0;
            camera_work[3] = 0;
            camera_work[0xF] = --n;
            camera_work[0x13]--;
            camera_work[5] = t;
            camera_work[2] = 0x1000 - t;
            if (n <= 0) {
                camera_work[0] = 8;
            }
        }
        break;
    case 3:
        if (camera_work[0xE] >= 0) {
            camera_work[0xE]--;
            if (KIND_80146798(arg0) == 3 || KIND_80146798(arg1) == 3) {
                camera_work[0x15] = -1;
                camera_work[0xE] = -1;
                camera_work[0] = 1;
            }
            break;
        }
        {
            s32 t = (camera_work[0xF] << 12) / camera_work[0x10];

            camera_work[1] = t;
            camera_work[2] = 0x1000 - t;
        }
        if ((camera_work[0xC] == 0 && camera_throw_shot_over(arg0, arg1) != 0) || (camera_work[0xC] == 1 && camera_throw_shot_over(arg1, arg0) != 0)) {
            r = camera_seq_record_field2_get();
            camera_work[0x10] = r;
            camera_work[0xF] = r;
            if (camera_work[2] == 0) {
                camera_work[0] = 1;
            } else if (camera_work[1] == 0) {
                camera_work[0] = 4;
            } else {
                camera_work[5] = 0x1000;
                camera_work[2] = 0;
                camera_work[1] = 0;
                camera_work[0] = 5;
                camera_key_copy_to_slot4(3);
            }
        } else {
            if (--camera_work[0xF] < 0) {
                camera_work[0] = 2;
            }
        }
        break;
    case 6:
        {
            s32 first = 0;
            s32 pos;

            if (camera_work[0x2E] != 0) {
                camera_work[0xE] = -3;
                camera_work[0x2E] = 0;
            } else if (camera_work[0xE] == -1) {
                first = 1;
                camera_work[0xE] = -2;
            }
            pos = camera_seq_shot_update(arg0, arg1, first, camera_work[0x29] * 1900 / 256, camera_work[0xC]);
            if (pos < 0) {
                return 0;
            }
            camera_work[1] = pos << 5;
            camera_work[3] = 0x1000 - (pos << 5);
            camera_work[2] = 0;
            if (KIND_80146798(arg0) == 3 || KIND_80146798(arg1) == 3) {
                camera_seq_record_field2_get();
                camera_work[0x10] = 8;
                camera_work[0xF] = 8;
                if (pos == 0x80) {
                    camera_work[0] = 1;
                } else {
                    camera_work[5] = 0x1000;
                    camera_work[3] = 0;
                    camera_work[1] = 0;
                    camera_work[0] = 5;
                    camera_key_copy_to_slot4(3);
                }
                camera_work[0xE] = -1;
                camera_work[0x15] = -1;
                break;
            }
            if ((camera_work[0xC] == 0 && arg0->held < 0) || (camera_work[0xC] == 1 && arg1->held < 0)) {
                camera_work[0x10] = 0x23;
                camera_work[0xF] = 0x23;
                camera_work[5] = 0x1000;
                camera_work[3] = 0;
                camera_work[1] = 0;
                camera_work[0] = 5;
                camera_key_copy_to_slot4(3);
                camera_work[0xE] = -1;
                camera_work[0x15] = -1;
                break;
            }
            if (camera_work[0xE] == -2 && pos == 0) {
                camera_work[0xE] = -3;
            } else if (camera_work[0xE] == -3 && pos == 0x80) {
                r = camera_seq_record_field2_get();
                camera_work[0x10] = r;
                camera_work[0xF] = r;
                camera_work[0] = 1;
                camera_work[0xE] = -1;
                camera_track_aux_clear_maybe();
            }
            if (camera_shot_start_maybe(arg0, arg1) != 0) {
                camera_work[0x15] = -1;
                camera_work[2] = 0;
                camera_work[5] = 0x1000;
                camera_work[3] = 0;
                camera_work[1] = 0;
            }
        }
        break;
    case 4:
        {
            s32 n = camera_work[0xF];
            s32 t = (n << 12) / camera_work[0x10];

            camera_work[0xF] = --n;
            camera_work[1] = 0x1000 - t;
            camera_work[2] = t;
            if (n < 0) {
                camera_work[0x10] = -1;
                camera_work[0xF] = -1;
                camera_work[0] = 1;
            }
        }
        break;
    case 9:
        {
            s32 n = camera_work[0xF];
            s32 t = (n << 12) / camera_work[0x10];

            camera_work[5] = 0;
            camera_work[3] = 0;
            camera_work[0xF] = --n;
            camera_work[0x13]--;
            camera_work[1] = 0x1000 - t;
            camera_work[2] = t;
            if (n <= 0) {
                camera_work[0x10] = -1;
                camera_work[0xF] = -1;
                camera_work[0x14] = -1;
                camera_work[1] = 0x1000;
                camera_work[3] = 0;
                camera_work[2] = 0;
                camera_work[0] = 1;
            }
        }
        break;
    case 11:
        {
            s32 n = camera_work[0xF];
            s32 t = (n << 12) / camera_work[0x10];

            camera_work[1] = 0;
            camera_work[3] = 0;
            camera_work[0xF] = --n;
            camera_work[0x13]--;
            camera_work[5] = 0x1000 - t;
            camera_work[2] = t;
            if (n <= 0) {
                camera_work[0x10] = 5;
                camera_work[0xF] = 5;
                camera_work[0x14] = -1;
                camera_work[5] = 0x1000;
                camera_work[3] = 0;
                camera_work[2] = 0;
                camera_work[1] = 0;
                camera_work[0] = 5;
            }
        }
        break;
    case 5:
        {
            s32 n = camera_work[0xF];
            s32 t = (n << 12) / camera_work[0x10];

            camera_work[0xF] = --n;
            camera_work[5] = t;
            camera_work[1] = 0x1000 - t;
            if (n < 0) {
                camera_work[0] = 1;
            }
        }
        break;
    default:
        ai_work_reset_maybe();
        break;
    }
    if (camera_work[2] > 0) {
        f = camera_work[7] < 1;

        if (camera_work[0x14] < 0) {
            camera_seq_shot_update(arg0, arg1, f, camera_work[0x29] * 1900 / 256, camera_work[0xC]);
        } else {
            camera_shot_update_maybe(arg0, arg1, f, camera_work[0x29] * 1900 / 256, camera_work[0xC]);
        }
    }
    if (camera_work[1] > 0) {
        f = camera_work[6] < 1;
        camera_follow_update((s32)arg0, (s32)arg1, f, camera_work[0x29] * 1900 / 256);
    }
    bit = 1;
    m = 0;
    for (i = 0; i < 5; i++, bit <<= 1) {
        if (((AiCam_80146798 *)camera_work)->cur[i] > 0) {
            m |= bit;
        }
    }
    switch (m) {
    case 1:
        camera_key_apply(0);
        break;
    case 2:
        camera_key_apply(1);
        break;
    case 4:
        camera_key_apply(2);
        break;
    case 3:
        camera_key_default_maybe(&a3k, 0);
        camera_key_default_maybe(&b3k, 1);
        camera_key_blend_80146798(a3k, b3k, D_8030579C);
        break;
    case 5:
        camera_key_default_maybe(&a5k, 0);
        camera_key_default_maybe(&b5k, 2);
        camera_key_blend_80146798(a5k, b5k, D_8030579C);
        break;
    case 16:
        camera_key_apply(4);
        break;
    case 17:
        camera_key_default_maybe(&a17k, 0);
        camera_key_default_maybe(&b17k, 4);
        {
            u16 *tab = (u16 *)sin_table;
            s16 s = tab[(D_8030579C / 2 - 0x400) & 0xFFF];

            camera_key_blend_80146798(a17k, b17k, s / 2 + 0x800);
        }
        break;
    case 18:
        camera_key_default_maybe(&a18k, 1);
        camera_key_default_maybe(&b18k, 4);
        {
            u16 *tab = (u16 *)sin_table;
            s16 s = tab[(D_803057A0 / 2 - 0x400) & 0xFFF];

            camera_key_blend_80146798(a18k, b18k, s / 2 + 0x800);
        }
        break;
    default:
        ai_work_reset_maybe();
        break;
    }
    for (j = 0; j < 5; j++) {
        ((AiCam_80146798 *)camera_work)->prev[j] = ((AiCam_80146798 *)camera_work)->cur[j];
    }
    return 0;
}

#undef KIND_80146798

typedef struct {
    s32 w[7];
} Rec28_801479C4;

typedef struct {
    s32 state;
    s32 cur[5];
    s32 prev[5];
} AiCam_801479C4;

void camera_track_count_clear(void);
s32 camera_key_default_maybe(void *dst, s32 n);
s32 camera_key_apply(s32 i);
s32 camera_key_blend_call(Rec28_801479C4, Rec28_801479C4, s32) ALIAS("camera_key_blend");

s32 camera_intro_step(void *arg0, void *arg1)
{
    s32 *c;
    s32 v;
    s32 m;
    s32 bit;
    s32 i;
    s32 j;
    Rec28_801479C4 a;
    Rec28_801479C4 b;

    if (D_80243938[0] == 0) {
        return 0;
    }
    camera_targets_update_maybe(arg0, arg1, 0);
    c = camera_work;
    c[0x15] = -1;
    camera_track_count_clear();
    v = camera_intro_update();
    c[1] = 0x1000 - v;
    c[3] = v;
    if (c[1] > 0) {
        camera_follow_update(arg0, arg1, c[6] < 1, c[0x29] * 1900 / 256);
    }
    bit = 1;
    m = 0;
    for (i = 0; i < 5; i++, bit <<= 1) {
        if (((AiCam_801479C4 *)camera_work)->cur[i] > 0) {
            m |= bit;
        }
    }
    switch (m) {
    case 1:
        camera_key_apply(0);
        break;
    case 4:
        camera_key_apply(2);
        break;
    case 5:
        camera_key_default_maybe(&a, 0);
        camera_key_default_maybe(&b, 2);
        camera_key_blend_call(a, b, D_8030579C);
        break;
    default:
        ai_work_reset_maybe();
        break;
    }
    for (j = 0; j < 5; j++) {
        ((AiCam_801479C4 *)camera_work)->prev[j] = ((AiCam_801479C4 *)camera_work)->cur[j];
    }
    if (camera_work[3] <= 0) {
        camera_work[0] = 1;
        camera_work[1] = 0x1000;
        camera_work[3] = 0;
        return 1;
    }
    return 0;
}

s32 camera_track_aux_clear_maybe();
void camera_stream_load_eye(s32 a0);
s32 camera_move_seq_pick_set(s32, s32, s32, s32);

s32 camera_track_shot_start_aim(s32 a0, s32 a1, Player *opp, s32 a3)
{
    CameraWork *c;
    CameraWork *w;
    s32 r;

    c = (u8 *)camera_work;
    c->unk_034 = a0;
    c->unk_050 = -1;
    c->unk_044 = c->unk_030;
    r = camera_move_seq_pick_set(a1, (s32)opp, a0, a3);
    if (r < 0) {
        c->shot_id = -1;
    } else if (c->unk_058 < 0) {
        c->yaw = -(opp->rot / 16 + 0xA00) & 0xFFF;
        do {
            c->pivot_x = opp->cur[0];
            c->pivot_y = opp->y;
            c->pivot_z = opp->cur[2];
            c->unk_0A0 = 0;
            c->unk_084 = 0;
            camera_stream_load_eye(-c->unk_058);
            c->unk_0B8 = 1;
            c->unk_038 = -1;
            camera_work[0] = 6;
            c->unk_040 = r;
            c->unk_03C = r;
        } while (0);
    } else {
        c->unk_038 = 0x10;
        camera_work[0] = 2;
        c->unk_040 = 1;
        c->unk_03C = 1;
        camera_track_aux_clear_maybe();
    }
    w = (u8 *)camera_work;
    w->unk_038 = -1;
    w->unk_00C = 0x1000;
    w->unk_008 = 0;
    w->unk_004 = 0;
    w->unk_048 = 1;
    return 0;
}

s32 camera_track_aux_clear_maybe();
void camera_stream_load_eye(s32 a0);
s32 camera_move_seq_pick_set(s32, s32, s32, s32);

s32 camera_move_shot_start_at(s32 a0, s32 a1, Player *opp, s32 a3)
{
    CameraWork *c;
    CameraWork *w;
    s32 r;

    c = (u8 *)camera_work;
    c->unk_034 = a0;
    c->unk_050 = -1;
    c->unk_044 = c->unk_030;
    r = camera_move_seq_pick_set(a1, (s32)opp, a0, a3);
    if (r < 0) {
        c->shot_id = -1;
    } else if (c->unk_058 < 0) {
        c->yaw = (0x400 - opp->rot / 16) & 0xFFF;
        do {
            c->pivot_x = opp->cur[0];
            c->pivot_y = opp->y;
            c->pivot_z = opp->cur[2];
            c->unk_084 = 0;
            camera_stream_load_eye(-c->unk_058);
            c->unk_0B8 = 1;
            c->unk_038 = -1;
            camera_work[0] = 6;
            c->unk_040 = r;
            c->unk_03C = r;
        } while (0);
    } else {
        c->unk_038 = 0x10;
        camera_work[0] = 2;
        c->unk_040 = 1;
        c->unk_03C = 1;
        camera_track_aux_clear_maybe();
    }
    w = (u8 *)camera_work;
    w->unk_038 = -1;
    w->unk_008 = 0x1000;
    w->unk_004 = 0;
    w->unk_00C = 0;
    w->unk_048 = 1;
    return 0;
}

s32 camera_phase_update(void *arg0, void *arg1, s32 *arg2)
{
    s32 temp;
    s32 t;
    u32 t2;
    Player *var_a0;
    void *var_a1;

    D_803057C4[0] = 0;
    temp = *arg2;
    switch (temp) {
    case 0:
        ai_work_reset_maybe();
        camera_keys_reset(arg0, arg1);
        camera_follow_init(1, arg0, arg1);
        camera_track_aux_clear_maybe();
        camera_replay_clear_maybe();
        camera_work_shot_id_clear();
        camera_track_count_clear();
        *arg2 = 1;
        /* fallthrough */
    case 1:
        if (camera_intro_step(arg0, arg1) != 0) {
            *arg2 = 4;
        }
        break;
    case 4:
        camera_state_update_maybe(arg0, arg1);
        break;
    case 5:
    case 6:
        camera_script_reset();
        t = *arg2;
        var_a0 = arg1;
        if (t == 5) {
            var_a0 = arg0;
        }
        var_a1 = arg0;
        if (t == 5) {
            var_a1 = arg1;
        }
        camera_shot_a_set(var_a0, var_a1, D_8024319C[0] & 1);
        *arg2 = 7;
        /* fallthrough */
    case 7:
        camera_shot_a_step();
        break;
    case 8:
    case 9:
        camera_script_reset();
        t2 = *arg2;
        var_a0 = arg1;
        if (t2 == 8) {
            var_a0 = arg0;
        }
        var_a1 = arg0;
        if (t2 == 8) {
            var_a1 = arg1;
        }
        camera_end_view_step(var_a0, var_a1, var_a0->life == 0);
        break;
    case 3:
        cam_pair_follow_update(arg0, arg1);
        break;
    case 2:
        cam_keys_blend_update(arg0, arg1);
        break;
    case 10:
        break;
    }
    return 0;
}

typedef struct {
    s16 v[5];
} Rec10_80148044;

s32 func_8018D5BC(s32, s32 *);

void camera_range_preset_set_maybe(void)
{
    u32 idx;
    Rec10_80148044 *tab;
    Rec10_80148044 *e;
    CameraWork *q;
    s32 v;
    s32 r;
    s32 a;
    s32 lo;
    s32 hi;
    s32 d;
    s32 f;

    idx = stage_id;
    if (idx >= 0x11) {
        idx = 0;
    }
    tab = (Rec10_80148044 *)D_800201C0;
    e = &tab[idx];
    a = e->v[0];
    lo = e->v[1];
    hi = e->v[2];
    d = e->v[3];
    f = e->v[4];
    q = (CameraWork *)camera_work;
    q->unk_0A4 = a;
    q->unk_0A8 = lo;
    q->unk_0AC = hi;
    q->unk_0B0 = d;
    q->unk_0B4 = f;
    v = q->unk_0A4;
    if (v < lo) {
        r = lo;
    } else {
        r = (v > hi) ? hi : v;
    }
    v = r;
    D_802434B8 = v;
#ifdef PORT_PS1
    ((s32 (*)(s32))func_8018D5BC)(port_display_is_368() ? ((v * 23) >> 5) : v);
#else
    ((s32 (*)(s32))func_8018D5BC)(v);
#endif
}

typedef struct {
    s32 x, y, z;
    s32 rx, ry, rz;
    s32 w6;
} Rec28_801480F4;

u32 isqrt(u32 n);

/* Target of camera key c: d = mean of the distances from the eye to the two fighter points
   (camera_fighter_points[0..2], [4..6]); out = eye + d along the key's pitch (rx) and yaw (ry + a quarter turn),
   from the sine table sin_table (cosine at +0x400). Returns d. */
s32 camera_key_target(Rec28_801480F4 c, s32 *out)
{
    s32 *pt;
    s32 sum1;
    s32 sum2;
    s32 k;
    s32 j;
    s32 jm;
    s32 jc;
    s32 d;
    s32 sx;
    s32 cx;
    s32 sy;
    s32 cy;

    c.ry += 0x10000;
    k = (c.rx / 64) & 0xFFF;
    sx = sin_table[k];
    cx = sin_table[k + 0x400];
    j = c.ry / 64;
    pt = camera_fighter_points;
    sum1 = (pt[0] - c.x) * (pt[0] - c.x) + (pt[1] - c.y) * (pt[1] - c.y) + (pt[2] - c.z) * (pt[2] - c.z);
    jm = j & 0xFFF;
    sy = sin_table[jm];
    jc = jm + 0x400;
    cy = sin_table[jc];
    sum2 = (pt[4] - c.x) * (pt[4] - c.x) + (pt[5] - c.y) * (pt[5] - c.y) + (pt[6] - c.z) * (pt[6] - c.z);
    d = ((s32)isqrt(sum1) + (s32)isqrt(sum2)) / 2;
    out[0] = c.x + d * cy / 4096 * cx / 4096;
    out[1] = c.y + d * sx / 4096;
    out[2] = c.z + d * sy / 4096 * cx / 4096;
    return d;
}

s32 camera_hit_shot_pick(u8 *p, u8 *q);
/* called with (p, q, v, side), which the function does not read */
s32 camera_shot_field4_get_flag_set_call(void *, void *, s32, s32) ALIAS("camera_shot_field4_get_flag_set");
s32 camera_shot_kind_get_call(void) ALIAS("camera_shot_kind_get");
void camera_key_copy_to_slot4(s32 arg0);

s32 camera_shot_start_maybe(Player *p, Player *q)
{
    CameraWork *w;
    s32 v;
    s32 side;
    s32 s;

    w = (CameraWork *)camera_work;
    if (w->unk_07C != 0) {
        return 0;
    }
    if (w->unk_080 != 0) {
        return 0;
    }
    v = camera_hit_shot_pick(p, q);
    if (v < 0) {
        return 0;
    }
    w->unk_030 = v;
    side = -1;
    if (v == 0) {
        if (D_80243948[0] != D_80243948[1]) {
            side = D_80243948[0] >= D_80243948[1];
        } else if (D_80243978[0] != D_80243978[1]) {
            side = D_80243978[0] >= D_80243978[1];
        }
    } else {
        if (D_80243948[1] != D_80243948[0]) {
            side = D_80243948[1] >= D_80243948[0];
        } else if (D_80243978[1] != D_80243978[0]) {
            side = D_80243978[1] >= D_80243978[0];
        }
    }
    w = (u8 *)camera_work;
    w->unk_034 = side;
    s = camera_shot_field4_get_flag_set_call(p, q, v, side);
    if (s < 0 || w->unk_058 < 0) {
        goto done;
    }
    switch (camera_shot_kind_get_call()) {
    case 3:
    case 6:
        w = (u8 *)camera_work;
        w->unk_038 = 0x10;
        camera_work[0] = 0xA;
        w->unk_040 = s;
        w->unk_03C = s;
        w->unk_04C = w->unk_050 = camera_shot_field2_get();
        if (w->unk_030 != 0) {
            w->unk_074 = q->rot2 / 16;
        } else {
            w->unk_074 = p->rot2 / 16;
        }
        break;
    case 11:
    case 14:
        w = (u8 *)camera_work;
        w->unk_038 = 0x10;
        camera_work[0] = 0xD;
        w->unk_040 = s;
        w->unk_03C = s;
        w->unk_04C = w->unk_050 = camera_shot_field2_get();
        if (w->unk_030 != 0) {
            w->unk_074 = q->rot2 / 16;
        } else {
            w->unk_074 = p->rot2 / 16;
        }
        camera_key_copy_to_slot4(3);
        goto one;
    case 10:
        if (camera_shot_pitch2_get()) {
            D_803057D0[0] = camera_shot_pitch2_get();
        } else {
            D_803057D0[0] = -1;
        }
        if (s == 1) {
            CameraWork *c = (CameraWork *)camera_work;

            if (c->unk_038 == -1) {
                camera_work[0] = 0xF;
                c->unk_040 = 0;
                c->unk_03C = 0;
                camera_key_copy_to_slot4(3);
                goto set1;
            }
        }
        {
            CameraWork *c = (CameraWork *)camera_work;

            camera_work[0] = 0xE;
            c->unk_040 = s;
            c->unk_03C = s;
        }
    set1:
        {
            s32 t = camera_shot_field2_get();
            CameraWork *c = (CameraWork *)camera_work;

            c->unk_04C = c->unk_050 = t;
        }
        goto one;
    case 12:
    case 13:
    case 15:
    case 16:
    case 17:
        if (camera_shot_pitch2_get()) {
            D_803057D0[0] = camera_shot_pitch2_get();
        } else {
            D_803057D0[0] = -1;
        }
        if (s == 1) {
            CameraWork *c = (CameraWork *)camera_work;

            if (c->unk_038 == -1) {
                camera_work[0] = 8;
                c->unk_040 = 0;
                c->unk_03C = 0;
                goto set2;
            }
        }
        {
            CameraWork *c = (CameraWork *)camera_work;

            camera_work[0] = 0xC;
            c->unk_040 = s;
            c->unk_03C = s;
        }
    set2:
        {
            s32 t = camera_shot_field2_get();
            CameraWork *c = (CameraWork *)camera_work;

            c->unk_04C = c->unk_050 = t;
            if (c->unk_030 != 0) {
                c->unk_074 = q->rot2 / 16;
            } else {
                c->unk_074 = p->rot2 / 16;
            }
        }
        break;
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
        if (camera_shot_pitch2_get()) {
            D_803057D0[0] = camera_shot_pitch2_get();
        } else {
            D_803057D0[0] = -1;
        }
        if (s == 1) {
            CameraWork *c = (CameraWork *)camera_work;

            if (c->unk_038 == -1) {
                camera_work[0] = 8;
                c->unk_040 = 0;
                c->unk_03C = 0;
                goto set3;
            }
        }
        {
            CameraWork *c = (CameraWork *)camera_work;

            camera_work[0] = 7;
            c->unk_040 = s;
            c->unk_03C = s;
        }
    set3:
        {
            s32 t = camera_shot_field2_get();
            CameraWork *c = (CameraWork *)camera_work;

            c->unk_04C = c->unk_050 = t;
            if (c->unk_030 != 0) {
                c->unk_074 = q->rot2 / 16;
            } else {
                c->unk_074 = p->rot2 / 16;
            }
        }
        break;
    default:
        w->unk_038 = -1;
        if (s == 1) {
            camera_work[0] = 8;
            w->unk_040 = 0;
            w->unk_03C = 0;
        } else {
            camera_work[0] = 7;
            w->unk_040 = s;
            w->unk_03C = s;
        }
        {
            s32 t = camera_shot_field2_get();
            CameraWork *c = (CameraWork *)camera_work;

            c->unk_04C = c->unk_050 = t;
            if (c->unk_030 != 0) {
                c->unk_074 = q->rot2 / 16;
            } else {
                c->unk_074 = p->rot2 / 16;
            }
        }
        break;
    }
    camera_key_copy_to_slot4(3);
one:
done:
    {
        CameraWork *c = (CameraWork *)camera_work;

        c->unk_040 = s;
        c->unk_03C = s;
    }
    return 1;
}

/* Which of the two players (players[0], [1]) is in the move whose word +0x24 has 0xAE in its
   top 9 bits: 0, 1, or -1 for none. */
s32 player_in_move_ae_find_maybe(void)
{
    if (players[0].move->flags >> 23 == 0xAE) {
        return 0;
    }
    if (players[1].move->flags >> 23 == 0xAE) {
        return 1;
    }
    return -1;
}

s32 camera_track_aux_clear_maybe();
s32 camera_move_seq_pick_set(s32, s32, s32, s32);

s32 camera_track_shot_start_noaim(s32 arg0, s32 arg1, s32 arg2)
{
    CameraWork *p;
    s32 t;
    s32 temp_v0;

    p = (CameraWork *)camera_work;
    t = p->unk_030;
    p->unk_034 = arg0;
    p->unk_050 = -1;
    p->unk_044 = t;
    temp_v0 = camera_move_seq_pick_set(arg1, arg2, t, arg0);
    if (temp_v0 < 0) {
        p->shot_id = -1;
    } else if (p->unk_058 < 0) {
        p->unk_038 = -1;
        camera_work[0] = 6;
        p->unk_040 = temp_v0;
        p->unk_03C = temp_v0;
    } else {
        p->unk_038 = 0x10;
        camera_work[0] = 2;
        p->unk_040 = 1;
        p->unk_03C = 1;
        camera_track_aux_clear_maybe();
    }
    {
        CameraWork *q;
        q = (CameraWork *)camera_work;
        q->unk_038 = -1;
        q->unk_008 = 0x1000;
        q->unk_004 = 0;
        q->unk_00C = 0;
        q->unk_048 = 1;
    }
    return 0;
}

s32 round_flag_clear_maybe(void)
{
    D_80243190 = 0;
    return 0;
}

s32 func_8018D5BC(s32, s32 *);

s32 camera_range_clamp_apply(s32 arg0)
{
    CameraWork *p;
    s32 v;
    s32 w;

    p = (CameraWork *)camera_work;
    v = p->unk_0A8;
    if (arg0 >= v) {
        w = p->unk_0AC;
        v = w;
        if (v >= arg0) {
            v = arg0;
        }
    }
    D_802434B8 = v;
#ifdef PORT_PS1
    func_8018D5BC(port_display_is_368() ? ((v * 23) >> 5) : v, p);
#else
    func_8018D5BC(v, p);
#endif
    return 0;
}

s16 camera_stage_preset_v0_get(void)
{
    u16 var_a0;

    var_a0 = stage_id;
    if (var_a0 >= 0x11U) {
        var_a0 = 0;
    }
    return *(s16 *)((var_a0 * 0xA) + D_800201C0);
}

/* 1 when the first word of camera_work is 1. */
s32 camera_state_is_1(void)
{
    return camera_work[0] == 1;
}

typedef struct {
    s32 v[7];
} Rec28_80148974;

typedef struct {
    Vec3 ang;
    s32 pad[2];
    Vec3 pos;
    s32 pad2[2];
} CamSet;

s32 camera_range_clamp_apply(s32 arg0);

s32 camera_key_apply(s32 i)
{
    Rec28_80148974 *tab;
    Rec28_80148974 *r;
    CamSet c;
    s32 k;
    u16 s;
    u16 co;
    s32 n;
    s32 k2;

    tab = (Rec28_80148974 *)camera_keys;
    r = &tab[i];
    c.pos.x = r->v[0];
    c.ang.x = r->v[3];
    c.pos.y = r->v[1];
    c.ang.y = r->v[4];
    c.pos.z = r->v[2];
    c.ang.z = r->v[5];
    tab[3] = *r;
    ((CamSet *)stage_camera)->pos.x = c.pos.x;
    ((CamSet *)stage_camera)->pos.y = c.pos.y;
    ((CamSet *)stage_camera)->pos.z = c.pos.z;
    ((CamSet *)stage_camera)->ang.x = c.ang.x / 64;
    ((CamSet *)stage_camera)->ang.y = c.ang.y / 64;
    ((CamSet *)stage_camera)->ang.z = c.ang.z / 64;
    k = ((CamSet *)stage_camera)->ang.x & 0xFFF;
    s = ((u16 *)sin_table)[k];
    k2 = k + 0x400;
    co = ((u16 *)sin_table)[k2];
    n = r->v[6];
    D_802436EA[0] = s;
    D_802436E8 = co;
    camera_range_clamp_apply(n);
    return 0;
}

u32 isqrt(u32 n);
s32 vec_atan2(s32, s32);
s32 camera_key_apply(s32 i);
s32 camera_range_clamp_apply(s32 arg0);

/* camera key of camera_keys (28 bytes): eye, angles (0x40000 = full turn), projection */
typedef struct {
    s32 x;
    s32 y;
    s32 z;
    s32 pitch;
    s32 yaw;
    s32 roll;
    s32 proj;
} Key_80148AC0;

typedef struct {
    s32 vx;
    s32 vy;
    s32 vz;
    s32 pad;
} Vec_80148AC0;

s32 key_target_80148AC0(Key_80148AC0, Vec_80148AC0 *) ALIAS("camera_key_target");

/* Key placed at eye, looking at c, with its roll and projection. */
static inline void key_look_at_80148AC0(Key_80148AC0 *k, Vec_80148AC0 eye, Vec_80148AC0 c, s32 roll, s32 proj)
{
    Vec_80148AC0 v;

    k->x = eye.vx;
    k->y = eye.vy;
    k->z = eye.vz;
    v.vx = c.vx - eye.vx;
    v.vy = c.vy - eye.vy;
    v.vz = c.vz - eye.vz;
    k->pitch = vec_atan2(isqrt(v.vx * v.vx + v.vz * v.vz), v.vy) << 6;
    k->yaw = (vec_atan2(v.vx, v.vz) - 0x400) << 6;
    k->roll = roll;
    k->proj = proj;
}

/* Stores the key in slot n of the key table and applies it to the camera. */
static inline void key_set_80148AC0(Key_80148AC0 k, s32 n)
{
    ((Key_80148AC0 *)camera_keys)[n] = k;
    camera_key_apply(n);
}

/* from + w/4096 of the shortest way to `to`, angles on 18 bits (0x40000 = full turn). */
static inline s32 key_lerp_angle_80148AC0(s32 from, s32 to, s32 w)
{
    s32 d = to - from;

    return from + (!(d & 0x20000) ? d & 0x3FFFF : d | ~0x3FFFF) * w / 4096;
}

/* Camera between two keys a and b, t = weight of a (0x1000 = all a): targets and distances from camera_key_target,
   angles and projection blended, eye put back at the blended distance from the blended target, the key goes to slot
   3 (camera_key_apply), the projection to camera_range_clamp_apply. */
s32 camera_key_blend(Key_80148AC0 a, Key_80148AC0 b, s32 t)
{
    Vec_80148AC0 ang;
    Vec_80148AC0 eye;
    Vec_80148AC0 ta;
    Vec_80148AC0 tb;
    Vec_80148AC0 at;
    Key_80148AC0 k;
    s32 u;
    s32 dist;
    s32 proj;
    s32 sp, cp, cy, sy;
    s32 i;
    s32 j;

    u = 0x1000 - t;
    dist = (key_target_80148AC0(a, &ta) * t + key_target_80148AC0(b, &tb) * u) / 4096;
    at.vx = (ta.vx * t + tb.vx * u) / 4096;
    at.vy = (ta.vy * t + tb.vy * u) / 4096;
    at.vz = (ta.vz * t + tb.vz * u) / 4096;
    ang.vx = key_lerp_angle_80148AC0(a.pitch, b.pitch, u);
    ang.vy = key_lerp_angle_80148AC0(a.yaw, b.yaw, u);
    ang.vz = key_lerp_angle_80148AC0(a.roll, b.roll, u);
    i = (ang.vx / 64) & 0xFFF;
    sp = sin_table[i];
    cp = sin_table[i + 0x400];
    j = (ang.vy / 64 + 0x400) & 0xFFF;
    cy = sin_table[j + 0x400];
    sy = sin_table[j];
    eye.vx = at.vx - dist * cy / 4096 * cp / 4096;
    eye.vy = at.vy - dist * sp / 4096;
    eye.vz = at.vz - dist * sy / 4096 * cp / 4096;
    proj = (a.proj * t + b.proj * u) / 4096;
    key_look_at_80148AC0(&k, eye, at, ang.vz, proj);
    key_set_80148AC0(k, 3);
    camera_range_clamp_apply(proj);
    return 0;
}

s32 fighter_pair_move_1578_range_test(Player *arg0, Player *arg1)
{
    s16 temp_a1;
    s16 temp_v1;
    s32 var_v0;

    temp_v1 = arg0->unk_152;
    var_v0 = 0;
    if ((temp_v1 == 0x1578) || (temp_a1 = arg1->unk_152, (temp_a1 == 0x1578)) || (temp_v1 == 0x1579) || (temp_a1 == 0x1579) || (temp_v1 == 0x157A) || (temp_a1 == 0x157A) || (temp_v1 == 0x157B) || (temp_a1 == 0x157B) || (temp_v1 == 0x157C) || (temp_a1 == 0x157C) || (temp_v1 == 0x157D) || (temp_a1 == 0x157D) || (temp_v1 == 0x157E) || (temp_a1 == 0x157E) || (temp_v1 == 0x157F) || (temp_a1 == 0x157F) || (temp_v1 == 0x1580) || (temp_a1 == 0x1580) || (temp_v1 == 0x1581) || (temp_a1 == 0x1581) || (temp_v1 == 0x1582) || (temp_a1 == 0x1582) || (temp_v1 == 0x1583) || (temp_a1 == 0x1583) || (temp_v1 == 0x1584) || (temp_a1 == 0x1584) || (temp_v1 == 0x1585) || (temp_a1 == 0x1585) || (temp_v1 == 0x1586) || (temp_a1 == 0x1586) || (temp_v1 == 0x1587) || (temp_a1 == 0x1587)) {
        var_v0 = 1;
    }
    return var_v0;
}

s32 csqrt(s32 x);
s32 fighter_pair_move_1578_range_test(Player *arg0, Player *arg1);

extern s32 last_11dc_801490FC[2] ALIAS("D_80243948");

typedef struct {
    s32 vx;
    s32 vy;
    s32 vz;
    s32 pad;
} Vec_801490FC;

void camera_targets_update_maybe(Player *arg0, Player *arg1, s32 snap)
{
    Player *pl[2] = { arg0, arg1 };
    s32 kind[2] = { arg0->move->flags >> 23,
                    arg1->move->flags >> 23 };
    s32 tag[2] = { (u32)(kind[0] - 0x17) < 4, (u32)(kind[1] - 0x17) < 4 };
    s32 mode[2] = { (arg0->move->flags >> 20) & 3,
                    (arg1->move->flags >> 20) & 3 };
    s32 flag[2] = { mode[0] != 2 && kind[0] != 0x19, mode[1] != 2 && kind[1] != 0x19 };
    s32 d0[2] = { arg0->held, arg1->held };
    s32 *tg;
    s32 lock;
    s32 i;

    lock = 0;
    arg0->held = (arg0->unk_0C4 == 8 || arg0->held != 0) && tag[0] == 0 && tag[1] == 0;
    arg1->held = (arg1->unk_0C4 == 8 || arg1->held != 0) && tag[0] == 0 && tag[1] == 0;
    if (fighter_pair_move_1578_range_test(arg0, arg1) != 0) {
        mode[0] = mode[1] = 1;
    }
    for (i = 0; i < 2; i++) {
        if (kind[1 - i] != 0x19) {
            if (flag[i] == 0 && kind[i] == 0x19) {
                Player *p = pl[i];
                s16 x = p->unk_11E0;

                if (x > 0x100) {
                    if (x < 0x1EC && p->unk_11E2 < 0x1EC && p->unk_11E4 < 0x1EC) {
                        flag[i] = 1;
                    }
                } else if (x >= 0x15 && p->unk_11E2 >= 0x15 && p->unk_11E4 >= 0x15) {
                    flag[i] = 1;
                }
            }
            if (*(s32 *)((i << 2) + (u32)D_80243950) == 0x19 && ((s32 *)D_80243968)[i] == 1 && kind[i] == 0x19) {
                flag[i] = 1;
            }
        }
    }
    if (arg0->held != 0 || arg1->held != 0) {
        snap = 1;
        D_80243964 = 0;
        D_80243960 = 0;
    }
    for (i = 0; i < 2; i++) {
        if (((s32 *)D_80243968)[i] == 0 && flag[i] == 1) {
            Player *p = pl[i];
            s16 x = p->unk_11E0;

            if (x > 0x100) {
                if (x >= 0x201 || p->unk_11E2 >= 0x201 || p->unk_11E4 >= 0x201) {
                    (&D_80243960)[i] = 2;
                } else {
                    (&D_80243960)[i] = 4;
                }
            } else if (x < 0 || p->unk_11E2 < 0 || p->unk_11E4 < 0) {
                (&D_80243960)[i] = 2;
            } else {
                (&D_80243960)[i] = 4;
            }
            *(s32 *)((i << 2) + (u32)D_80243970) = 0;
        }
        ((s32 *)D_80243968)[i] = flag[i];
        ((s32 *)D_80243950)[i] = kind[i];
    }
    for (i = 0; i < 2; i++) {
        Vec_801490FC *cur = (Vec_801490FC *)camera_fighter_points;
        Vec_801490FC *prev = (Vec_801490FC *)D_80305A60;

        *(s32 *)((i << 2) + (u32)D_80243978) = last_11dc_801490FC[i];
        if (D_80305858 != i || (AS(u16, pl[i]->anim_frame) & 1)) {
            if (mode[i] == 1 || pl[i]->held != 0 || (mode[i] == 0 && *(tg = &tag[i]) == 0)
                || flag[i] != 0) {
                if (mode[i] == 1 || pl[i]->held != 0 || mode[i] == 2) {
                    cur[i].vx = pl[i]->cur[0];
                    cur[i].vz = pl[i]->cur[2];
                } else {
                    cur[i].vx = pl[i]->x;
                    cur[i].vz = pl[i]->z;
                }
                if ((&D_80243960)[i] != 0 && *(tg = &tag[1 - i]) == 0 && lock == 0) {
                    cur[i].vx = prev[i].vx + (cur[i].vx - prev[i].vx) / 4;
                    cur[i].vz = prev[i].vz + (cur[i].vz - prev[i].vz) / 4;
                    (&D_80243960)[i]--;
                }
            } else if (mode[1 - i] != 2 || (*(tg = &tag[1 - i]) != 0 && D_80243958[0] == 0)) {
                if (i == 0) {
                    if (mode[1] == 1 || pl[0]->held != 0 || (mode[1] == 0 && tag[1] == 0)) {
                        if (mode[1] == 1 || snap != 0) {
                            Player *o = pl[1];

                            cur[1].vx = o->cur[0];
                            cur[1].vz = o->cur[2];
                        } else {
                            cur[1].vx = pl[1]->x;
                            cur[1].vz = pl[1]->z;
                        }
                        if (D_80243964 != 0 && tag[0] == 0 && lock == 0) {
                            cur[1].vx = prev[1].vx + (cur[1].vx - prev[1].vx) / 4;
                            cur[1].vz = prev[1].vz + (cur[1].vz - prev[1].vz) / 4;
                            D_80243964--;
                        }
                    }
                }
                cur[i].vx += cur[1 - i].vx - prev[1 - i].vx;
                cur[i].vz += cur[1 - i].vz - prev[1 - i].vz;
                prev[i].vx += cur[1 - i].vx - prev[1 - i].vx;
                prev[i].vz += cur[1 - i].vz - prev[1 - i].vz;
            } else {
                cur[i].vx = prev[i].vx;
                cur[i].vz = prev[i].vz;
            }
            last_11dc_801490FC[i] = pl[i]->head_screen_x;
            if (mode[i] != 2) {
                cur[i].vy = FIELD(pl[i], s32, 0xB30) - 0x122;
            } else {
                cur[i].vy = prev[i].vy;
            }
        }
    }
    for (i = 0; i < 2; i++) {
        Vec_801490FC *cur = (Vec_801490FC *)camera_fighter_points;
        Vec_801490FC *prev = (Vec_801490FC *)D_80305A60;

        if (tag[i] != 0 && tag[1 - i] == 0 && snap == 0) {
            switch (kind[i]) {
            case 0x17:
                cur[i].vx = prev[i].vx + ((cur[1 - i].vx - prev[i].vx) * 6 >> 7);
                cur[i].vz = prev[i].vz + ((cur[1 - i].vz - prev[i].vz) * 6 >> 7);
                break;
            case 0x19:
                break;
            case 0x18:
            case 0x1A:
                {
                    s32 dx = camera_fighter_points[0] - camera_fighter_points[4];
                    s32 dz = camera_fighter_points[2] - camera_fighter_points[6];
                    s32 d = 0x2198 - csqrt(dx * dx + dz * dz) / 64;

                    cur[i].vx = prev[i].vx + ((cur[1 - i].vx - prev[i].vx) * (d / 1250) >> 7);
                    cur[i].vz = prev[i].vz + ((cur[1 - i].vz - prev[i].vz) * (d / 1250) >> 7);
                }
                break;
            }
        }
    }
    {
        s32 x = camera_fighter_points[0];

        if (x == camera_fighter_points[4]) {
            s32 z = camera_fighter_points[2];

            if (z == camera_fighter_points[6]) {
                camera_fighter_points[0] = x - 1;
                camera_fighter_points[2] = z - 1;
                camera_fighter_points[4] = x + 1;
                camera_fighter_points[6] = z + 1;
            }
        }
    }
    for (i = 0; i < 2; i++) {
        ((Vec_801490FC *)D_80305A60)[i] = ((Vec_801490FC *)camera_fighter_points)[i];
    }
    arg0->held = d0[0];
    arg1->held = d0[1];
}

typedef struct {
    s32 w[15];
} Slot3C_80149C94;

/* Clears the first nine words of the five 0x3C-byte records of camera_yaw_states. */
void ai_slots_clear_maybe(void)
{
    s32 i;
    Slot3C_80149C94 *p;

    p = (Slot3C_80149C94 *)camera_yaw_states;
    i = 0;
    do {
        p[i].w[2] = 0;
        p[i].w[1] = 0;
        p[i].w[0] = 0;
        p[i].w[6] = 0;
        p[i].w[4] = 0;
        p[i].w[3] = 0;
        p[i].w[5] = 0;
        p[i].w[7] = 0;
        p[i].w[8] = 0;
        i++;
    } while (i < 5);
}

s32 vec_atan2(s32, s32);
s32 camera_yaw_offset_stub_maybe_c(s32, s32) ALIAS("camera_yaw_offset_stub_maybe");

/* camera key of camera_keys (28 bytes) */
typedef struct {
    s32 x;
    s32 y;
    s32 z;
    s32 pitch;
    s32 yaw;
    s32 roll;
    s32 proj;
} Key_80149CDC;

/* yaw state of a camera key, records of 0x3C bytes at camera_yaw_states */
typedef struct {
    s32 state;          /* 0: still, 1: turning */
    s32 offset;         /* yaw added to the key's (<< 6 units, >> 6 when added) */
    s32 speed;          /* added to offset each frame while turning */
    s32 shift;          /* record 0: current shift */
    s32 shift_target;   /* record 0: shift aimed at, from the drift */
    s32 shift_step;     /* record 0: last step of shift, within -256..256 */
    s32 drift;          /* |yaw between the fighters - key yaw|, 18-bit angle */
    s32 drift_count;    /* frames with drift > 0xE38D */
    s32 count;          /* frames of the current phase */
    s32 shift_on;       /* record 0: nonzero, shift eased toward shift_target */
    s32 unk28[3];
    s32 aux[2];
} Yaw_80149CDC;

typedef struct {
    s32 *a;
    s32 *b;
} PtPair_80149CDC;

typedef struct {
    u32 a;
    u32 b;
} MovePair_80149CDC;

/* Yaw of camera key n turned toward the line between the fighters: *out = key yaw + offset of the turn; the turn
   starts when the drift stays beyond 0xE38, eases while it is under 0x38E4, and is bounded by the kind of the moves
   played; key 0 also eases its shift. */
s32 camera_yaw_compute(Player *pa, Player *pb, s32 *out, s32 reset, s32 n)
{
    Key_80149CDC k;
    s32 *p;
    s32 *q;
    s32 ang;
    s32 d;
    s32 x;
    s32 lim;
    s32 m;
    s32 delta;
    s32 step;
    s32 idx;
    s32 sign = 0;
    s32 add = 0;
    /* the points of the two fighters: theirs (+0x53C) while the move state is 2, else the defaults */
    PtPair_80149CDC pp = {
        ((((Player *)pa)->move->flags >> 20) & 3) == 2 ? (s32 *)((u8 *)pa + 0x53C) : camera_fighter_points,
        ((((Player *)pb)->move->flags >> 20) & 3) == 2 ? (s32 *)((u8 *)pb + 0x53C) : (s32 *)D_80305A90
    };
    PtPair_80149CDC pt;

    k = ((Key_80149CDC *)camera_keys)[n];
    k = ((Key_80149CDC *)camera_keys)[3];
    if (pa->head_screen_x < pb->head_screen_x) {
        p = pp.b;
        q = pp.a;
    } else {
        p = pp.a;
        q = pp.b;
    }
    ang = vec_atan2(p[0] - q[0], p[2] - q[2]);
    ang <<= 6;
    x = ang - k.yaw;
    d = !(x & 0x20000) ? x & 0x3FFFF : x | ~0x3FFFF;
    if (d > 0) {
        sign = 1;
    } else if (d < 0) {
        d = -d;
        sign = -1;
    }
    if (reset) {
        ((Yaw_80149CDC *)camera_yaw_states)[n].offset = 0;
        ((Yaw_80149CDC *)camera_yaw_states)[n].speed = 0;
        ((Yaw_80149CDC *)camera_yaw_states)[n].aux[0] = 0;
        ((Yaw_80149CDC *)camera_yaw_states)[n].aux[1] = 0;
        ((Yaw_80149CDC *)camera_yaw_states)[n].shift_target = 0;
        ((Yaw_80149CDC *)camera_yaw_states)[n].shift = 0;
        ((Yaw_80149CDC *)camera_yaw_states)[n].shift_step = 0;
        *out = ang;
        return reset;
    }
    if (n != 0 || d > 0x1AAAA || (u32)fighters_distance < 200) {
        ((Yaw_80149CDC *)camera_yaw_states)[n].aux[0] = 0;
        ((Yaw_80149CDC *)camera_yaw_states)[n].aux[1] = 0;
        *out = k.yaw;
        return 0;
    }
    switch (((Yaw_80149CDC *)camera_yaw_states)[0].state) {
    case 0:
        if (d >= 0xE38) {
            ((Yaw_80149CDC *)camera_yaw_states)[0].count++;
        } else {
            ((Yaw_80149CDC *)camera_yaw_states)[0].count = 0;
        }
        if (((Yaw_80149CDC *)camera_yaw_states)[n].count > 0) {
            ((Yaw_80149CDC *)camera_yaw_states)[n].state = 1;
            ((Yaw_80149CDC *)camera_yaw_states)[n].speed += sign * 0x600;
            ((Yaw_80149CDC *)camera_yaw_states)[n].count = 0;
        }
        break;
    case 1:
        {
            Yaw_80149CDC *s0 = (Yaw_80149CDC *)camera_yaw_states;
            MovePair_80149CDC mk;

            if (d < 0x38E4) {
                s0->speed -= s0->speed >> 1;
                s0->offset -= s0->offset * 14 >> 7;
                s0->speed += sign * 0x300;
                if (d <= 0xE38) {
                    s0->speed -= s0->speed / 2;
                    if (++s0->count >= 32) {
                        s0->offset = 0;
                        s0->state = 0;
                        s0->count = 0;
                    }
                } else {
                    s0->count = 0;
                }
            } else if (sign > 0) {
                s0->speed += 0x600;
            } else if (sign < 0) {
                s0->speed -= 0x600;
            }
            ((Yaw_80149CDC *)camera_yaw_states)[n].offset += ((Yaw_80149CDC *)camera_yaw_states)[n].speed;
            {
                MovePair_80149CDC t;

                t.a = players[0].move->flags >> 23;
                t.b = players[1].move->flags >> 23;
                mk = t;
            }
            lim = -1;
            if (mk.a == 0x13 || mk.b == 0x13) {
                lim = 0x200;
            } else if (mk.a == 0x14 || mk.b == 0x14) {
                lim = 0x180;
            } else if (mk.a == 0x15 || mk.b == 0x15) {
                lim = 0x80;
            } else if (mk.a == 0x16 || mk.b == 0x16) {
                lim = 0x40;
            }
            if (lim > 0) {
                Yaw_80149CDC *s;

                {
                    Yaw_80149CDC *tbl = (Yaw_80149CDC *)camera_yaw_states;

                    s = &tbl[n];
                }

                m = lim * 0xDDD0;
                if (m >> 8 < s->offset) {
                    s->offset = m >> 8;
                    s->speed -= 0x600;
                } else if (s->offset < -m >> 8) {
                    s->offset = -m >> 8;
                    s->speed += 0x600;
                }
            } else {
                Yaw_80149CDC *s;

                {
                    Yaw_80149CDC *tbl = (Yaw_80149CDC *)camera_yaw_states;

                    s = &tbl[n];
                }

                if (s->offset > 0xDDD0) {
                    s->offset = 0xDDD0;
                    s->speed -= 0x600;
                } else if (s->offset < -0xDDD0) {
                    s->offset = -0xDDD0;
                    s->speed += 0x600;
                }
            }
            add = ((Yaw_80149CDC *)camera_yaw_states)[n].offset >> 6;
        }
        break;
    }
    ((Yaw_80149CDC *)camera_yaw_states)[n].drift = d;
    if (d > 0xE38D) {
        ((Yaw_80149CDC *)camera_yaw_states)[n].drift_count++;
    } else {
        ((Yaw_80149CDC *)camera_yaw_states)[n].drift_count = 0;
    }
    camera_yaw_offset_stub_maybe_c(add / 8, 0);
    if (n == 0) {
        if (d >= 0x38E3) {
            idx = (d - 0x38E3) * 4096 / 50973;
            ((Yaw_80149CDC *)camera_yaw_states)->shift_target = sin_table[(idx / 256) & 0xFFF] * 0x44440 >> 12;
        } else {
            D_80305940[0] = 0;
        }
        if (((Yaw_80149CDC *)camera_yaw_states)->shift_on != 0) {
            delta = -((Yaw_80149CDC *)camera_yaw_states)->shift + ((Yaw_80149CDC *)camera_yaw_states)->shift_target;
            if (delta < 0) {
                step = delta >> 4;
            } else if (delta > 0) {
                step = delta >> 4;
            } else {
                step = 0;
            }
            if (step > 0x100) {
                step = 0x100;
            } else if (step < -0x100) {
                step = -0x100;
            }
            ((Yaw_80149CDC *)camera_yaw_states)->shift_step = step;
            ((Yaw_80149CDC *)camera_yaw_states)->shift += step;
        } else {
            ((Yaw_80149CDC *)camera_yaw_states)->shift_step = 0;
        }
        camera_yaw_offset_stub_maybe_c(D_8030593C[0] >> 5, 1);
    }
    *out = k.yaw + add;
    return reset;
}

void *memset(void *, s32, u32);

typedef struct {
    s32 vx, vy, vz, pad;
} Vec_8014A418;

/* camera key of camera_keys (28 bytes): eye, angles (0x40000 = full turn), roll (5th argument), projection */
typedef struct {
    s32 x, y, z;
    s32 pitch;
    s32 yaw;
    s32 roll;
    s32 proj;
} Key_8014A418;

/* follow state n of camera_yaw_states (0x3C bytes): zoom_step +0x28, zoom +0x2C, fit +0x30 */
typedef struct {
    u8 pad[0x28];
    s32 zoom_step;
    s32 zoom;
    s32 fit;
    s32 pad_34[2];
} Yaw_8014A418;

/* step toward the target key: angle deltas, eye delta at +0x14 */
typedef struct {
    Vec_8014A418 ang;
    s32 pad_10;
    Vec_8014A418 pos;
} Step_8014A418;

typedef struct {
    s32 a, b;
} Pair_8014A418;

/* kinds of the moves of the two fighters (word +0x24 of their move >> 23) */
static inline Pair_8014A418 move_kinds_8014A418(Player *a, Player *b)
{
    Pair_8014A418 r;

    r.a = a->move->flags >> 23;
    r.b = b->move->flags >> 23;
    return r;
}

/* kind 0x17, 0x18 or 0x1A */
static inline Pair_8014A418 kinds_low_8014A418(Pair_8014A418 *k)
{
    Pair_8014A418 r;

    r.a = k->a == 0x17 || k->a == 0x18 || k->a == 0x1A;
    r.b = k->b == 0x17 || k->b == 0x18 || k->b == 0x1A;
    return r;
}

static inline void key_store_8014A418(Key_8014A418 k, s32 n)
{
    ((Key_8014A418 *)camera_keys)[n] = k;
}

static inline void key_toward_8014A418(Key_8014A418 *k, Vec_8014A418 *at, s32 x1, s32 x2, s32 y, s32 z1, s32 z2, s32 pitch,
                                       s32 yaw, s32 roll, s32 n)
{
    Step_8014A418 d;
    s32 a;
    s32 b;

    d.pos.vx = at->vx + ((x1 + x2) >> 12) - k->x;
    d.pos.vy = at->vy + y - k->y;
    d.pos.vz = at->vz + ((z1 + z2) >> 12) - k->z;
    a = pitch - k->pitch;
    a = !(a & 0x20000) ? a & 0x3FFFF : a | ~0x3FFFF;
    d.ang.vx = a;
    b = yaw - k->yaw;
    b = !(b & 0x20000) ? b & 0x3FFFF : b | ~0x3FFFF;
    {
        Step_8014A418 *e = &d;

        e->pos.vx = d.pos.vx;
        e->pos.vy = d.pos.vy;
        e->pos.vz = d.pos.vz;
        e->ang.vx = d.ang.vx;
    }
    d.ang.vy = b;
    if (n == 0) {
        if (d.pos.vx * d.pos.vx + d.pos.vz * d.pos.vz > 1000) {
            D_80305954[0] = 1;
        } else {
            D_80305954[0] = 0;
        }
    }
    k->roll = roll;
    k->x += d.pos.vx;
    k->y += d.pos.vy;
    k->z += d.pos.vz;
    k->pitch += d.ang.vx;
    k->yaw += d.ang.vy;
}

s32 camera_yaw_apply(Player *a, Player *b, s32 pitch, s32 yaw, s32 roll, s32 start, s32 dist, s32 n)
{
    Vec_8014A418 off;
    Vec_8014A418 c;
    Vec_8014A418 p[2];
    Key_8014A418 k;
    Key_8014A418 k0;
    Pair_8014A418 kinds;
    s32 flag;
    s32 m;
    s32 h;
    s32 sp, cp, sy, cy;
    s32 cx, cz;
    s32 i;
    s32 ip, iy, ia, ib;
    s32 dy;
    s32 z;
    s32 mid, hy, sh, lim;
    s32 sl, sr;
    s32 il, ir;
    s32 u, e, zf, f;
    s32 lim1, lim2;
    s32 top, fy;
    s32 base;
    s32 lift;
    s32 kk;
    s32 den;
    s32 tilt;
    s32 back;
    s32 dd;
    s32 scale;
    s32 ip2, iy2;
    s32 cy2, sp2, cp2, sy2;
    s32 oz, oy;
    s32 ax, az, bx, bz;

    memset(&off, 0, sizeof(Vec_8014A418));
    kinds = move_kinds_8014A418((u8 *)a, (u8 *)b);
    flag = 0;
    h = D_8030583C[0];
    if (kinds.a == 0x17 || kinds.b == 0x17 || kinds.a == 0x18 || kinds.b == 0x18 || kinds.a == 0x19 || kinds.b == 0x19
        || kinds.a == 0x1A || kinds.b == 0x1A) {
        flag = 1;
    }
    if (dist < 0x321) {
        dist = 0x320;
    }
    k = ((Key_8014A418 *)camera_keys)[n];
    k0 = k;
    ip = (-pitch / 64) & 0xFFF;
    sp = sin_table[ip];
    cp = sin_table[ip + 0x400];
    iy = (-yaw / 64) & 0xFFF;
    sy = sin_table[iy];
    cy = sin_table[iy + 0x400];
    cx = (camera_fighter_points[0] + camera_fighter_points[4]) >> 1;
    cz = (camera_fighter_points[2] + camera_fighter_points[6]) >> 1;
    if (start) {
        s32 cs, sn;

        ia = ((yaw + 0x30000) / 64) & 0xFFF;
        cs = sin_table[ia + 0x400];
        sn = sin_table[ia];
        c.vx = cx + (dist * cs >> 12);
        c.vz = cz + (dist * sn >> 12);
        c.vy = k.y;
    } else {
        s32 ang, w, ex, ez, cs, sn;

        ang = yaw - k.yaw;
        w = ang & 0x3FFFF;
        ex = k.x - cx;
        ez = k.z - cz;
        if (ang & 0x20000) {
            w |= 0xFFFC0000;
        }
        ib = (w / 64) & 0xFFF;
        cs = sin_table[ib + 0x400];
        sn = sin_table[ib];
        c.vx = cx + ((cs * ex - sn * ez) >> 12);
        c.vz = cz + ((sn * ex + cs * ez) >> 12);
        c.vy = k.y;
    }
    {
        s32 depth[2];

        for (i = 0; i < 2; i++) {
            s32 lx, ly, lz, lr;

            lx = ((Vec_8014A418 *)camera_fighter_points)[i].vx - c.vx;
            lz = ((Vec_8014A418 *)camera_fighter_points)[i].vz - c.vz;
            ly = ((Vec_8014A418 *)camera_fighter_points)[i].vy - c.vy;
            p[i].vx = (cy * lx - sy * lz) >> 12;
            lr = (sy * lx + cy * lz) >> 12;
            p[i].vz = (cp * lr - sp * ly) >> 12;
            p[i].vy = (sp * lr + cp * ly) >> 12;
            depth[i] = lr;
        }
        z = (depth[0] + depth[1]) >> 1;
    }
    dy = -0x1C2 - c.vy;
    mid = (cp * z - sp * dy) >> 12;
    hy = (sp * z + cp * dy) >> 12;
    m = mid;
    sh = dist - mid;
    lim = -(D_8030583C[0] * 3300);
    if (sh < lim / 256) {
        sh = lim / 256;
    }
    m += sh;
    off.vz -= sh;
    p[0].vz += sh;
    p[1].vz += sh;
    if (p[0].vx < p[1].vx) {
        p[0].vx -= 150;
        sl = p[0].vx * h / p[0].vz;
        p[1].vx += 150;
        il = 0;
        ir = 1;
        sr = p[1].vx * h / p[1].vz;
    } else {
        p[1].vx -= 150;
        sl = p[1].vx * h / p[1].vz;
        p[0].vx += 150;
        il = 1;
        ir = 0;
        sr = p[0].vx * h / p[0].vz;
    }
    if (sr - sl >= 0x189) {
        D_80243958[0] = 1;
    } else {
        D_80243958[0] = 0;
    }
    scale = 16;
    if (flag) {
        scale = 8;
    }
    if (sr - sl >= 0x189) {
        u = (h * (p[ir].vx - p[il].vx) - (p[ir].vz - p[il].vz) * 196) / 392;
        zf = p[il].vz - u;
        if (start) {
            ((Yaw_8014A418 *)camera_yaw_states)[n].fit = zf;
            off.vz += zf;
        } else {
            f = ((Yaw_8014A418 *)camera_yaw_states)[n].fit;
            if (f < zf) {
                zf = f + ((zf - f) * 4 >> 7);
                ((Yaw_8014A418 *)camera_yaw_states)[n].fit = zf;
                off.vz += zf;
            } else {
                zf = f - ((f - zf) * 16 >> 7);
                ((Yaw_8014A418 *)camera_yaw_states)[n].fit = zf;
                off.vz += zf;
            }
        }
        e = -(u * 196) / h;
        off.vx = (p[il].vx - e) * scale >> 7;
        p[0].vz -= zf;
        p[1].vz -= zf;
        m -= zf;
    } else if (start || (lim1 = p[ir].vz * 68 / h, lim2 = -(p[il].vz * 68) / h, lim1 - (p[ir].vx - p[il].vx) < lim2)) {
        off.vx = (p[il].vx + (p[ir].vx - p[il].vx) * p[il].vz / (p[il].vz + p[ir].vz)) * scale >> 7;
        if (!start) {
            {
                s32 g;

                zf = 0;
                g = ((Yaw_8014A418 *)camera_yaw_states)[n].fit;
                if (g < 0) {
                    zf = g + -g / 32;
                } else if (g > start) {
                    zf = g - (g >> 3);
                }
                m -= zf;
                ((Yaw_8014A418 *)camera_yaw_states)[n].fit = zf;
                off.vz += zf;
                p[0].vz -= zf;
                p[1].vz -= zf;
            }
        } else {
            ((Yaw_8014A418 *)camera_yaw_states)[n].fit = 0;
        }
    } else if (sl < -68) {
        off.vx += (p[il].vx - lim2) * scale >> 7;
        {
            s32 g;

            zf = 0;
            g = ((Yaw_8014A418 *)camera_yaw_states)[n].fit;
            if (g < 0) {
                zf = g + -g / 32;
            } else if (g > start) {
                zf = g - (g >> 3);
            }
            m -= zf;
            ((Yaw_8014A418 *)camera_yaw_states)[n].fit = zf;
            off.vz += zf;
            p[0].vz -= zf;
            p[1].vz -= zf;
        }
    } else if (sr > 68) {
        off.vx += (p[ir].vx - lim1) * scale >> 7;
        {
            s32 g;

            zf = 0;
            g = ((Yaw_8014A418 *)camera_yaw_states)[n].fit;
            if (g < 0) {
                zf = g + -g / 32;
            } else if (g > start) {
                zf = g - (g >> 3);
            }
            m -= zf;
            ((Yaw_8014A418 *)camera_yaw_states)[n].fit = zf;
            off.vz += zf;
            p[0].vz -= zf;
            p[1].vz -= zf;
        }
    } else {
        {
            s32 g;

            zf = 0;
            g = ((Yaw_8014A418 *)camera_yaw_states)[n].fit;
            if (g < 0) {
                zf = g + -g / 32;
            } else if (g > start) {
                zf = g - (g >> 3);
            }
            m -= zf;
            ((Yaw_8014A418 *)camera_yaw_states)[n].fit = zf;
            off.vz += zf;
            p[0].vz -= zf;
            p[1].vz -= zf;
        }
    }
    lift = 140;
    kk = -156;
    if (p[0].vy * h / p[0].vz < p[1].vy * h / p[1].vz) {
        top = p[0].vy;
        z = p[0].vz;
        fy = D_80305A84 * cp >> 12;
    } else {
        top = p[1].vy;
        z = p[1].vz;
        fy = D_80305A94 * cp >> 12;
    }
    if (n == 1 && pitch < 0) {
        lift += 40;
    }
    base = 0;
    if (n == 1 && pitch > 0) {
        if (fy >= -1000) {
            base = (fy + 1000) * 512 / 640;
        }
        if (!start) {
            if (camera_lift_base_maybe < base) {
                if (base - camera_lift_base_maybe >= 29) {
                    base = camera_lift_base_maybe + 28;
                }
            } else if (base < camera_lift_base_maybe) {
                if (camera_lift_base_maybe - base >= 29) {
                    base = camera_lift_base_maybe - 28;
                }
            }
        }
        camera_lift_base_maybe = base;
    }
    tilt = cp * (lift - h * 450 / dist) >> 12;
    den = tilt - kk;
    back = ((z - m) * kk - h * (top - hy)) / den - m;
    if (back < 0) {
        back = 0;
    }
    if (start) {
        back = 0;
        ((Yaw_8014A418 *)camera_yaw_states)[n].zoom_step = 0;
    } else if (back < ((Yaw_8014A418 *)camera_yaw_states)[n].zoom) {
        back = ((Yaw_8014A418 *)camera_yaw_states)[n].zoom - back;
        if (back > 0x4B0) {
            back = 0x4B0;
        }
        ((Yaw_8014A418 *)camera_yaw_states)[n].zoom_step = (back * 120 >> 7) - back;
        back = ((Yaw_8014A418 *)camera_yaw_states)[n].zoom + ((Yaw_8014A418 *)camera_yaw_states)[n].zoom_step;
    } else if (((Yaw_8014A418 *)camera_yaw_states)[n].zoom < back) {
        s32 q;

        dd = back - ((Yaw_8014A418 *)camera_yaw_states)[n].zoom;
        if (dd > 0x320) {
            dd = 0x320;
        }
        if (kinds.a == 0x19 || kinds.b == 0x19) {
            q = 4;
        } else if (flag) {
            q = 10;
        } else {
            q = 16;
        }
        ((Yaw_8014A418 *)camera_yaw_states)[n].zoom_step = dd * q >> 7;
        back = ((Yaw_8014A418 *)camera_yaw_states)[n].zoom + ((Yaw_8014A418 *)camera_yaw_states)[n].zoom_step;
    }
    ((Yaw_8014A418 *)camera_yaw_states)[n].zoom = back;
    if (back > 0) {
        m += back;
        off.vz -= back;
        p[0].vz += back;
        p[1].vz += back;
    }
    {
        Pair_8014A418 low;

        low = kinds_low_8014A418(&kinds);
        if (off.vz < 0 && (low.a || low.b)) {
            if ((a->hit_this_move != 0 && ((AS(s32, a->move->attrs) & 0x400) || a->in_air != 0))
                || (b->hit_this_move != 0 && ((AS(s32, b->move->attrs) & 0x400) || b->in_air != 0))) {
                if (ir != 0) {
                    if (low.a == 0) {
                        off.vx = off.vz * 0x17FA00 / D_802434B8 / 4096;
                    } else {
                        off.vx = -off.vz * 0x17FA00 / D_802434B8 / 4096;
                    }
                } else {
                    if (low.a != 0) {
                        off.vx = off.vz * 0x17FA00 / D_802434B8 / 4096;
                    } else {
                        off.vx = -off.vz * 0x17FA00 / D_802434B8 / 4096;
                    }
                }
            }
        }
    }
    off.vy = hy - tilt * m / h + base;
    ip2 = (pitch / 64) & 0xFFF;
    sp2 = sin_table[ip2];
    cp2 = sin_table[ip2 + 0x400];
    iy2 = (yaw / 64) & 0xFFF;
    oz = (off.vz * cp2 - off.vy * sp2) >> 12;
    oy = (off.vz * sp2 + off.vy * cp2) >> 12;
    cy2 = sin_table[iy2 + 0x400];
    sy2 = sin_table[iy2];
    ax = off.vx * cy2;
    az = off.vx * sy2;
    bx = oz * -sy2;
    bz = oz * cy2;
    if (start) {
        k.x = c.vx + ((ax + bx) >> 12);
        k.y = c.vy + oy;
        k.z = c.vz + ((az + bz) >> 12);
        k.pitch = pitch;
        k.yaw = yaw;
        k.roll = roll;
    } else {
        key_toward_8014A418(&k, &c, ax, bx, oy, az, bz, pitch, yaw, roll, n);
    }
    key_store_8014A418(k, n);
    return 0;
}

typedef struct {
    s32 w[7];
} Rec28_8014B764;

typedef struct {
    s32 w[15];
} Rec3C_8014B764;

void camera_range_preset_set_maybe(void);

s32 camera_keys_reset(void *arg0, void *arg1)
{
    s32 i;
    Rec3C_8014B764 *p;
    s32 unused[10];
    Rec28_8014B764 t;
    Rec28_8014B764 r;
    Rec28_8014B764 r2;

    camera_range_preset_set_maybe();
    camera_targets_update_maybe(arg0, arg1, 0);
    camera_targets_update_maybe(arg0, arg1, 0);
    for (i = 1; i >= 0; i--) {
        (&D_80243964)[i - 1] = 0;
    }
    for (i = 1; i < 5; i++) {
        p = &((Rec3C_8014B764 *)camera_yaw_states)[i];
        p->w[13] = 0;
        p->w[14] = 0;
        p->w[10] = 0;
        p->w[12] = 0;
        p->w[11] = 0;
        p->w[9] = 0;
    }
    D_80243940 = 0;
    D_80243942[0] = 0;
    unused[8] = 0;
    t.w[0] = 0;
    t.w[1] = -0x4B0;
    t.w[2] = -0x1F40;
    t.w[3] = 0;
    t.w[4] = 0;
    t.w[5] = 0;
    t.w[6] = D_8030583C[0];
    r = t;
    ((Rec28_8014B764 *)camera_keys)[0] = r;
    r2 = t;
    ((Rec28_8014B764 *)camera_keys)[1] = r2;
    ai_slots_clear_maybe();
    return 0;
}

s32 vec_atan2(s32, s32);
s32 ai_rand_range(s32);
s32 camera_seq_shot_angles(s32, s32 *, s32 *);

s32 camera_seq_shot_angles_set_maybe(Player *arg0, Player *arg1)
{
    s32 a;
    s32 b;
    s32 ang;
    s32 off;

    ai_rand_range(0xE3);
    off = 0;
    if (arg0->head_screen_x < arg1->head_screen_x) {
        ang = vec_atan2(camera_fighter_points[4] - camera_fighter_points[0], camera_fighter_points[6] - camera_fighter_points[2]) << 6;
    } else {
        ang = vec_atan2(camera_fighter_points[0] - camera_fighter_points[4], camera_fighter_points[2] - camera_fighter_points[6]) << 6;
    }
    camera_seq_shot_angles(camera_work[0x16] - 1, &a, &b);
    if (camera_work[0xD] == 0) {
        ang = ang + b + off;
    } else {
        ang = ang - b + off;
    }
    camera_work[0x1A] = ang;
    camera_work[0x1B] = 0;
    camera_work[0x19] = a;
    return 0;
}

s32 camera_yaw_apply(Player *, Player *, s32, s32, s32, s32, s32, s32);
void ai_work_reset_maybe(void);
s32 camera_move_shot_start_at_call(s32, void *, void *) ALIAS("camera_move_shot_start_at");
s32 camera_track_shot_update(s32, void *, void *);
extern s32 cam_b[] ALIAS("camera_work");

s32 camera_seq_shot_update(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4)
{
    Player *p;
    void *q;
    Move *m;
    s32 x;
    u32 k;
    s32 r;
    CameraWork *w;
    CameraWork *c;

    if (arg4 == 0) {
        p = arg0;
        q = arg1;
    } else {
        p = arg1;
        q = arg0;
    }
    c = (u8 *)camera_work;
    x = c->unk_058;
    if (x < 0) {
        x = -x;
        if (arg2 == 0) {
            x = 0;
        }
        return camera_track_shot_update(x, p, q);
    }
    if (x <= 0) {
        goto reset;
    }
    arg3 = arg3 * 0x72 / 128;
    {
        s32 pitch;
        s32 yaw;
        s32 roll;

        pitch = c->pitch;
        yaw = c->yaw;
        roll = c->unk_06C;
        camera_yaw_apply((s32)arg0, (s32)arg1, pitch, yaw, roll, arg2, arg3, 1);
    }
    if (arg2 == 0) {
        w = (u8 *)cam_b;
        m = ((void *)p->move);
        if (m != w->last_move) {
            if (p->held > 0 && (m->flags >> 23) != 0x11) {
                w->last_move = m;
                k = p->move->flags >> 23;
                if (k == 0x71 || k == 0xA2 || k == 0xA1 || k == 0xA3) {
                    if (D_8030584C[0] != 2) {
                        r = 1;
                        goto done;
                    }
                }
                r = 0;
            done:
                if (r != 0) {
                    if (r == 1) {
                        do {
                            camera_move_shot_start_at_call(D_803057CC[0], p, q);
                        } while (0);
                    }
                }
            }
        }
    }
    return 0;
reset:
    ai_work_reset_maybe();
    return 0;
}

typedef struct Rec28_BBEC {
    s32 a;
    s32 b;
    s32 c;
    s32 d;
    s32 e;
    s32 f;
    s32 g;
} Rec28_BBEC;

s32 camera_key_default_maybe(void *dst, s32 n)
{
    u8 *base;
    Rec28_BBEC *s;

    base = (u8 *)camera_keys;
    s = (Rec28_BBEC *)((((n << 3) - n) << 2) + (u32)base);
    *(Rec28_BBEC *)dst = *s;
    return 0;
}

typedef struct Rec28_BC44 {
    s32 a;
    s32 b;
    s32 c;
    s32 d;
    s32 e;
    s32 f;
    s32 g;
} Rec28_BC44;

s32 camera_key_set(Rec28_BC44 r, s32 n)
{
    u8 *base;

    base = (u8 *)camera_keys;
    *(Rec28_BC44 *)((n * 28) + (u32)base) = r;
    return 0;
}

u32 isqrt(u32 n);
s32 vec_atan2(s32, s32);

typedef struct Vec4 {
    s32 x, y, z, pad;
} Vec4;

s32 camera_view_build(s32 *q, Vec4 a, Vec4 b, Vec4 c)
{
    s32 d[3];
    s32 n;
    s32 m;

    q[0] = a.x;
    q[1] = a.y;
    q[2] = a.z;
    n = c.x;
    m = c.y;
    d[0] = b.x - a.x;
    d[1] = b.y - a.y;
    d[2] = b.z - a.z;
    q[3] = vec_atan2(isqrt(d[0] * d[0] + d[2] * d[2]), d[1]) << 6;
    q[4] = (vec_atan2(d[0], d[2]) - 0x400) << 6;
    q[5] = n;
    q[6] = m;
    return 0;
}

typedef struct {
    s32 v[7];
} Rec28;

void key_target_8014BDA0(Rec28, s32 *) ALIAS("camera_key_target");

s32 camera_key_get(s32 *arg0, s32 arg1)
{
    s32 out[3];

    if (arg1 >= 0) {
        if (arg1 < 3 || arg1 == 4) {
            key_target_8014BDA0(((Rec28 *)camera_keys)[arg1], out);
            arg0[0] = ((Rec28 *)camera_keys)[arg1].v[0];
            arg0[3] = out[0];
            arg0[1] = ((Rec28 *)camera_keys)[arg1].v[1];
            arg0[4] = out[1];
            arg0[2] = ((Rec28 *)camera_keys)[arg1].v[2];
            arg0[5] = out[2];
            arg0[6] = ((Rec28 *)camera_keys)[arg1].v[6];
            arg0[7] = 0;
        }
    }
    return 0;
}

typedef struct N8014BE88 {
    s32 w[7];
} N8014BE88;

void camera_key_copy_to_slot4(s32 arg0)
{
    u8 *base;
    N8014BE88 *s;
    N8014BE88 *d;

    base = (u8 *)camera_keys;
    s = (N8014BE88 *)(arg0 * 0x1C + (s32)base);
    d = (N8014BE88 *)(base + 0x70);
    *d = *s;
}

s32 camera_move_class_test_maybe(Player *arg0)
{
    u32 k;

    k = arg0->move->flags >> 23;
    if (k == 0x71 || k == 0xA2 || k == 0xA1 || k == 0xA3) {
        if (D_8030584C[0] != 2) {
            return 1;
        }
    }
    return 0;
}

s32 camera_yaw_compute(Player *, Player *, s32 *, s32, s32);
s32 camera_yaw_apply(Player *, Player *, s32, s32, s32, s32, s32, s32);

typedef struct {
    s16 x;
    u16 step;
} YawStep_8014BF38;

/* camera_yaw_compute(a0, a1, &out, a2, 0), then steps the yaw phase D_80243942 by the step of entry D_80243940 of
   D_80020364 and calls camera_yaw_apply with D_8030593C[0], out, the computed value and a3. */
s32 camera_follow_update(s32 a0, s32 a1, s32 a2, s32 a3)
{
    s32 out;
    s32 ang;
    YawStep_8014BF38 *steps;
    s32 *cams;
    YawStep_8014BF38 *st;
    s32 prod;

    steps = (YawStep_8014BF38 *)D_80020364;
    a2 = camera_yaw_compute(a0, a1, &out, a2, 0);
    ang = D_80243942[0];
    cams = D_8030593C;
    st = steps + D_80243940;
    prod = st->x * sin_table[(ang / 0x1000) & 0xFFF];
    {
        s32 cam = cams[0];
        s32 o = out;

        D_80243942[0] += st->step;
        camera_yaw_apply(a0, a1, cam, o, 0, a2, a3, 0);
    }
    return 0;
}

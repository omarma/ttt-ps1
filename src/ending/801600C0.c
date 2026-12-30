/* Ending and rankings scenery: functions 801600C0-80163554 of the arcade program. */
#include "common.h"

void ClearOTagR(void *ot, s32 n);
s32 fighter_char_in_use_test(s32 a0);
s32 stage3_model_draw(s32, s32, s32);
s32 stage11_ranking_models_draw_maybe(s32, s32, s32);

typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
} OtTag_801600C0;

/* For stage_id 3 (stage_id), or stage_id 0xB in scene 7 (rankings), clears ordering table id (0x80 entries of
   D_80353120), draws into it and links it in front of entry 0x3FE of the current frame's table. */
void stage_extra_layer_draw(s32 id, s32 a, s32 b)
{
    s32 off;
    u8 *base;
    u32 *ot;
    s32 kv;

    if (fighter_char_in_use_test(0x14) != 0) {
        return;
    }
    switch (STAGE_SELECTOR()) {
    case 3:
        off = id << 9;
        base = D_80353120;
        ot = (u32 *)(off + (s32)base);
        ClearOTagR(ot, 0x80);
        stage3_model_draw(id, a, b);
        break;
    case 0xB:
        kv = *(s16 *)D_8024356A;
        if ((kv ^ 7) != 0) {
            return;
        }
        if (kv == 8) {
            return;
        }
        off = id << 9;
        base = D_80353120;
        ot = (u32 *)(off + (s32)base);
        ClearOTagR(ot, 0x80);
        stage11_ranking_models_draw_maybe(id, a, b);
        break;
    default:
        return;
    }
    base += 0x1FC;
    ((OtTag_801600C0 *)ot)->addr = ((OtTag_801600C0 *)(((u8 *)ot_current->org) + 0xFF8))->addr;
    off += (s32)base;
    ((OtTag_801600C0 *)(((u8 *)ot_current->org) + 0xFF8))->addr = off;
}

typedef struct {
    s16 m[3][3];
    s16 pad;
    s32 t[3];
} Mat_80160210;

void RotMatrix(void *, void *);
void MulMatrix2(void *, void *);
void ApplyMatrix(void *, void *, void *);
void SetRotMatrix(void *);
void SetTransMatrix(void *);
void vec_project_list(s32, void *, s32, s32);
s32 func_8015E4E0(s32 *, u8 *, s32);

/* Builds the rotation D_80353520 from the angles D_803535B0, places the model at D_803535D0 relative to pos and
   draws it into ordering table id. */
s32 stage3_model_draw(s32 id, s32 pos, s32 view)
{
    Mat_80160210 m;
    s32 arg[5];
    ModelScene *scene;
    s32 first;
    s32 idsh;
    s32 *pargs;

    D_80243ABC = (ModelScene *)D_803530E0;
    RotMatrix(D_803535B0, D_80353520);
    MulMatrix2((void *)view, D_80353520);
    ApplyMatrix((void *)view, D_803535D0, m.t);
    m.t[0] += FIELD(pos, s32, 0x14);
    m.t[1] += FIELD(pos, s32, 0x18);
    m.t[2] += FIELD(pos, s32, 0x1C);
    SetRotMatrix(D_80353520);
    SetTransMatrix(&m);
    vec_project_list(D_80243ABC->verts, (void *)0x1F800000, D_802431E4, D_80243ABC->vert_count);
    scene = D_80243ABC;
    first = scene->first;
    pargs = arg;
    arg[1] = (s32)((s32 *)(D_8034FBC0 + id * 0x1A90) + D_803535A0[0]);
    idsh = id << 9;
    arg[0] = first;
    arg[2] = idsh + (s32)D_80353120;
    arg[3] = scene->unk_00;
    arg[4] = D_802431E4;
    return func_8015E4E0(pargs, D_8019C9CC, scene);
}

typedef struct {
    s16 m[3][3];
    s16 pad;
    s32 t[3];
} Mat_80160370;

void RotMatrixYXZ(void *, void *);
void MulMatrix2(void *, void *);
void ApplyMatrix(void *, void *, void *);
void SetRotMatrix(void *);
void SetTransMatrix(void *);
void vec_project_list(s32, void *, s32, s32);
s32 func_8015E4E0(s32 *, u8 *, s32);

/* As stage3_model_draw for the two models of scene 0xB (rotation YXZ, second model chained to the first). */
s32 stage11_ranking_models_draw_maybe(s32 id, s32 pos, s32 view)
{
    Mat_80160370 m;
    s32 arg[5];
    u8 *mdl;
    u8 *fmt;
    s32 *ord;

    D_80243AC0[0] = (id << 9) + (s32)D_80353120;
    mdl = D_803530E0;
    D_80243ABC = (ModelScene *)mdl;
    RotMatrixYXZ(D_803535B0, D_80353520);
    MulMatrix2((void *)view, D_80353520);
    ApplyMatrix((void *)view, D_803535D0, m.t);
    m.t[0] += FIELD(pos, s32, 0x14);
    m.t[1] += FIELD(pos, s32, 0x18);
    m.t[2] += FIELD(pos, s32, 0x1C);
    SetRotMatrix(D_80353520);
    SetTransMatrix(&m);
    vec_project_list(D_80243ABC->verts, (void *)0x1F800000, D_802431E4, D_80243ABC->vert_count);
    arg[0] = D_80243ABC->first;
    arg[1] = (s32)((s32 *)(D_8034FBC0 + id * 0x1A90) + (ord = D_803535A0)[0]);
    arg[2] = D_80243AC0[0];
    arg[3] = D_80243ABC->unk_00;
    arg[4] = D_802431E4;
    fmt = D_8019C9CC;
    func_8015E4E0(arg, fmt, D_80243ABC);

    D_80243ABC = (ModelScene *)(mdl + 0x10);
    RotMatrixYXZ(D_803535B0 + 4, (Mat_80160370 *)D_80353520 + 1);
    MulMatrix2(D_80353520, (Mat_80160370 *)D_80353520 + 1);
    ApplyMatrix(D_80353520, D_803535D0 + 4, ((Mat_80160370 *)D_80353520 + 1)->t);
    m.t[0] += FIELD(D_80353520, s32, 0x34);
    m.t[1] += FIELD(D_80353520, s32, 0x38);
    m.t[2] += FIELD(D_80353520, s32, 0x3C);
    SetRotMatrix((Mat_80160370 *)D_80353520 + 1);
    SetTransMatrix(&m);
    vec_project_list(D_80243ABC->verts, (void *)0x1F800000, D_802431E4, D_80243ABC->vert_count);
    {
    s32 o = *(volatile s32 *)&ord[1];
    s32 mp = *(volatile s32 *)&D_80243ABC;
    { s32 a1w = ((ModelScene *)mp)->first; arg[0] = a1w; }
    arg[1] = (s32)((s32 *)(D_8034FBC0 + id * 0x1A90) + o);
    arg[2] = D_80243AC0[0];
    arg[3] = ((ModelScene *)mp)->unk_00;
    arg[4] = D_802431E4;
    return func_8015E4E0(arg, fmt, mp);
    }
}

void stage_model_prim_offset_set(s32 n, s32 v)
{
    D_803535A0[n] = v;
}

s32 scene_is_ranking(void)
{
    return *(s16 *)D_8024356A == 7;
}

/* The rest of the file declares it as s32, but it returns nothing: it is defined as void under the same symbol. */
void stage11_scene_state_init_void(void) ALIAS("stage11_scene_state_init");

/* Sets the end-scene camera vectors D_803535B0/D_803535D0 and its state words, the variant from the inputs
   pad_held_maybe. */
void stage11_scene_state_init_void(void)
{
    s32 flags;
    s16 big;
    s16 neg;
    s16 step;

    ((s16 *)D_803535B0)[0] = -0x9F;
    ((s16 *)D_803535B0)[1] = 0x71C;
    ((s16 *)D_803535B0)[2] = 0;
    ((s16 *)D_803535B0)[4] = 0;
    ((s16 *)D_803535B0)[5] = 0;
    ((s16 *)D_803535B0)[6] = 0;
    ((s16 *)D_803535B0)[8] = 0;
    ((s16 *)D_803535B0)[9] = 0;
    ((s16 *)D_803535B0)[10] = 0;
    ((s16 *)D_803535D0)[0] = 0;
    ((s16 *)D_803535D0)[1] = -0x190;
    big = 0x1068;
    ((s16 *)D_803535D0)[5] = -0x12C;
    ((s16 *)D_803535D0)[9] = 0x118;
    ((s16 *)D_803535D0)[10] = -0x4CE;
    neg = -1;
    step = 0x20;
    ((s16 *)D_803535D0)[2] = big;
    ((s16 *)D_803535D0)[4] = 0;
    ((s16 *)D_803535D0)[6] = 0;
    ((s16 *)D_803535D0)[8] = 0;
    *(volatile s16 *)&D_80243AD2 = 0x80;
    *(volatile s16 *)&D_80243ADA = -2;
    *(volatile s16 *)&D_80243ADE = 0;
    *(volatile s16 *)&D_80243AF6 = 0;
    *(volatile s16 *)&D_80243AD0 = neg;
    *(volatile s16 *)&D_80243B06 = step;
    *(volatile s16 *)&D_80243AD4 = neg;
    *(volatile s16 *)&D_80243AD6 = step;
    *(volatile s16 *)&D_80243AD8 = neg;
    *(volatile s16 *)&D_80243ADC = 0;
    *(volatile s16 *)&D_80243AE0 = 0;
    *(volatile s16 *)&D_80243AE2 = 0;
    *(volatile s16 *)&D_80243AE4 = 0;
    *(volatile s16 *)&D_80243AFA = 0;
    *(volatile s16 *)&D_80243AEA = 0;
    *(volatile s16 *)&D_80243AF4 = 0;
    *(volatile s16 *)&D_80243AFE = -0x46;
    *(volatile s16 *)&D_80243B00 = 0x46;
    *(volatile s16 *)&D_80243AF8 = 0;
    *(volatile s16 *)&D_80243B02 = 1;
    *(volatile s16 *)&D_80243AE8 = 1;
    *(volatile s16 *)&D_80243B08 = big;
    *(volatile s16 *)&D_80243ACE = 1;
    *(volatile s16 *)&D_80243AF2 = *(u16 *)vsync_stamp & 3;
    flags = *(s32 *)pad_held_maybe;
    if (flags & 0x200) {
        D_80243AF2 = 0;
    } else if (flags & 0x100) {
        D_80243AF2 = 1;
    } else if (flags & 0x40) {
        D_80243AF2 = 2;
    } else if (flags & 0x20) {
        D_80243AF2 = 3;
    }
}

/* The rest of the file declares it as s32, but it returns nothing: it is defined as void under the same symbol. */
void stage11_ranking_camera_trigger_step_void(void) ALIAS("stage11_ranking_camera_trigger_step");

/* Masks the camera angles, then in step 0 triggers a sound (D_8019C9E4 far, D_8019C9DC near) when the camera moved
   0x17D or more since D_80243AFA, else counts the step; steps 1-3 set flag 0x1000. */
void stage11_ranking_camera_trigger_step_void(void)
{
    u16 angle;
    u16 flags;
    u16 now;
    s16 last;
    s32 d;

    D_80243AE0 &= 0xFFF;
    angle = D_803535B0[1] & 0xFFF;
    D_803535B0[1] = angle;
    switch (D_80243AF2) {
    case 0:
        flags = D_80243ADE;
        now = *(u16 *)D_802E0794;
        D_80243AFC = now;
        if (flags & 2) {
            return;
        }
        last = D_80243AFA;
        if (last < (s16)now) {
            d = (s16)now - last;
            if (d >= 0x353) {
                D_80243ADE = flags | 7;
                D_80243AFA = now;
                D_80243AE0 = angle;
                D_80243ADC = 0;
                D_80243AC8 = (s32)D_8019C9E4;
                return;
            }
            if (d >= 0x17D) {
                D_80243ADE = flags | 7;
                D_80243AFA = now;
                D_80243AE0 = angle;
                D_80243ADC = 0;
                D_80243AC8 = (s32)D_8019C9DC;
                return;
            }
            D_80243AF8++;
            return;
        }
        d = last - (s16)now;
        if (d >= 0x353) {
            D_80243ADE = flags | 0x23;
            D_80243AFA = now;
            D_80243AE0 = angle;
            D_80243ADC = 0;
            D_80243AC8 = (s32)D_8019C9E4;
            return;
        }
        if (d >= 0x17D) {
            D_80243ADE = flags | 0x23;
            D_80243AFA = now;
            D_80243AE0 = angle;
            D_80243ADC = 0;
            D_80243AC8 = (s32)D_8019C9DC;
            return;
        }
        D_80243AF8++;
        return;
    case 1:
        D_80243ADE |= 0x1000;
        D_80243AF8++;
        return;
    case 2:
        D_80243ADE |= 0x1000;
        D_80243AF8++;
        return;
    case 3:
        D_80243ADE |= 0x1000;
        D_80243AF8++;
        return;
    }
}

void end_camera_orbit(void);
void end_camera_orbit_back(void);
void end_camera_script1(void);
void end_camera_script2(void);
void end_camera_script3(void);

/* The rest of the file declares it as s32, but it returns nothing: it is defined as void under the same symbol. */
void stage11_ranking_scene_update_void(void) ALIAS("stage11_ranking_scene_update");

/* Per-frame sway of the end-scene camera angles D_803535B0/D_803535D0 (triangle counters D_80243AD2, D_80243B06 and
   D_80243AD6 reversing their steps), then the camera script of step D_80243AF2. */
void stage11_ranking_scene_update_void(void)
{
    u16 cnt;

    D_803535B0[5] -= 0x29F;
    D_803535B0[8] += 0x29F;
    if (!(D_80243ADE & 1) || D_80243AF2 != 2) {
        cnt = D_80243AD2;
        if (cnt & 2) {
            D_803535B0[1] += D_80243AD4;
        }
        D_80243AD2 = cnt + 1;
        if ((s16)(cnt + 1) == 0x100) {
            D_80243AD2 = 0;
            D_80243AD4 *= -1;
        }
    } else {
        end_camera_orbit();
        end_camera_orbit_back();
    }
    if ((D_80243ADE & 0x1001) != 0x1001) {
        if (D_80243AD0 > 0) {
            D_803535D0[1]++;
        } else {
            D_803535D0[1]--;
        }
        D_80243B06++;
        if ((s16)D_80243B06 == 0x40) {
            D_80243B06 = 0;
            D_80243AD0 *= -1;
        }
        D_803535B0[2] += D_80243AD8;
        D_80243AD6++;
        if ((s16)D_80243AD6 == 0x40) {
            D_80243AD6 = 0;
            D_80243AD8 = (s16)D_80243AD8 * -1;
        }
    }
    if (D_80243ADE & 0x1000) {
        switch (D_80243AF2) {
        case 1:
            end_camera_script1();
            break;
        case 2:
            end_camera_script2();
            break;
        case 3:
            end_camera_script3();
            break;
        }
    }
}

extern const s16 sin_table_ro[] ALIAS("sin_table");

typedef struct {
    s16 speed;      /* +0 */
    s16 turn;       /* +2 */
    s16 range;      /* +4 */
    s16 time;       /* +6 */
} CamRec_80160AA8;

/* Camera orbit of the end scene: raise (flag 4), orbit around the target with the sine table until the record of
   D_80243AC8 says (flag 8), then turn back (flag 0x10). */
void end_camera_orbit(void)
{
    u16 flags;
    s32 d;
    s32 a2;
    s32 a1;
    s32 sum;
    s32 ang;
    s16 k;
    u16 f2;
    s32 lim;

    flags = D_80243ADE;
    if (flags & 4) {
        if (D_80243ADC < 0x20) {
            D_80243ADC++;
            D_803535B0[1] += 0x10;
            D_803535D0[1] += 8;
        } else {
            s32 m = ~4;

            D_80243ADC = 0;
            D_80243ADE = (flags & m) | 8;
            D_80243AE8 = 0;
            D_80243AEA = 0;
        }
    }
    if (D_80243ADE & 8) {
        D_80243AEC = ((s16)D_80243AEA >> 1) + 2;
        a2 = (s16)D_80243AE2;
        a1 = D_80243AE4;
        lim = *(s16 *)(D_80243AC8 + 4);
        if (a2 - a1 >= 0) {
            if (a2 - a1 < lim) {
                goto near;
            }
            goto far;
        } else if (a1 - a2 < lim) {
        near:
            if ((s16)D_80243AEC < ((CamRec_80160AA8 *)D_80243AC8)->speed) {
                D_80243AEA++;
            } else {
                D_80243AEC = ((CamRec_80160AA8 *)D_80243AC8)->speed;
            }
        } else {
        far:
            f2 = D_80243ADE;
            if (!(f2 & 0x10)) {
                CamRec_80160AA8 *rec;
                s32 b2;
                s32 e0;
                s32 turn;

                rec = (CamRec_80160AA8 *)D_80243AC8;
                b2 = D_803535B2[0];
                e0 = D_80243AE0;
                D_80243ADE = f2 | 0x10;
                D_80243AF0 = rec->time;
                d = b2 - e0;
                turn = rec->turn;
                if (d >= 0) {
                    D_80243AE6 = (d + turn) & 0xFFF;
                } else {
                    D_80243AE6 = ((e0 - b2) + turn) & 0xFFF;
                }
            }
            D_80243AEA--;
            if ((s16)D_80243AEA < 0) {
                D_80243AEA = 0;
                D_80243AE4 += ((CamRec_80160AA8 *)D_80243AC8)->turn;
                D_80243ADE &= ~8;
            }
        }
        sum = D_80243AE2 + D_80243AEC;
        D_80243AE2 = sum;
        D_803535D0[0] = sin_table_ro[-sum & 0xFFF] * 0x1068 / 4096;
        D_803535D0[2] = sin_table_ro[(-sum + 0x400) & 0xFFF] * 0x1068 / 4096;
        if (D_80243AE8 < 0x1E) {
            D_80243AE8++;
            D_803535B0[2] -= 0xA;
        }
    }
    if (D_80243ADE & 0x10) {
        if (D_80243ADC < 0x20) {
            D_803535D0[1] -= 8;
        }
        D_80243ADC++;
        if ((s16)D_80243ADC >= 0x25) {
            D_80243AF0--;
        }
        if (D_80243AF0 < 0) {
            D_80243AF0 = 0;
        }
        k = D_80243AF0 * 2 + 2;
        D_80243AEE = k;
        D_803535B0[1] -= k;
        D_80243AE6 -= k;
        if ((s16)D_80243AE6 < 0) {
            D_80243ADC = 0;
            D_80243ADE &= 0xFFEC;
        }
        if (D_80243AE8 > 0) {
            D_80243AE8--;
            D_803535B0[2] += 0xA;
        }
    }
}

extern const s16 sin_table_ro[] ALIAS("sin_table");

typedef struct {
    s16 speed;      /* +0 */
    s16 turn;       /* +2 */
    s16 range;      /* +4 */
    s16 time;       /* +6 */
} CamRec_80160E10;

/* Mirror of end_camera_orbit (flags 0x20/0x40/0x80, orbit in the other direction). */
void end_camera_orbit_back(void)
{
    u16 flags;
    s32 d;
    s32 a2;
    s32 a1;
    s32 sum;
    s32 ang;
    s16 k;
    u16 f2;
    s32 lim;

    flags = D_80243ADE;
    if (flags & 0x20) {
        if (D_80243ADC < 0x20) {
            D_80243ADC++;
            D_803535B0[1] -= 0x10;
            D_803535D0[1] += 8;
        } else {
            s32 m = ~0x20;

            D_80243ADC = 0;
            D_80243ADE = (flags & m) | 0x40;
            D_80243AE8 = 0;
            D_80243AEA = 0;
        }
    }
    if (D_80243ADE & 0x40) {
        D_80243AEC = ((s16)D_80243AEA >> 1) + 2;
        a2 = (s16)D_80243AE2;
        a1 = D_80243AE4;
        lim = *(s16 *)(D_80243AC8 + 4);
        if (a2 - a1 >= 0) {
            if (a2 - a1 < lim) {
                goto near;
            }
            goto far;
        } else if (a1 - a2 < lim) {
        near:
            if ((s16)D_80243AEC < ((CamRec_80160E10 *)D_80243AC8)->speed) {
                D_80243AEA++;
            } else {
                D_80243AEC = ((CamRec_80160E10 *)D_80243AC8)->speed;
            }
        } else {
        far:
            f2 = D_80243ADE;
            if (!(f2 & 0x80)) {
                CamRec_80160E10 *rec;
                s32 b2;
                s32 e0;
                s32 turn;

                rec = (CamRec_80160E10 *)D_80243AC8;
                b2 = D_803535B2[0];
                e0 = D_80243AE0;
                D_80243ADE = f2 | 0x80;
                D_80243AF0 = rec->time;
                d = b2 - e0;
                turn = rec->turn;
                if (d >= 0) {
                    D_80243AE6 = (d + turn) & 0xFFF;
                } else {
                    D_80243AE6 = ((e0 - b2) + turn) & 0xFFF;
                }
            }
            D_80243AEA--;
            if ((s16)D_80243AEA < 0) {
                D_80243AEA = 0;
                D_80243AE4 -= ((CamRec_80160E10 *)D_80243AC8)->turn;
                D_80243ADE &= ~0x40;
            }
        }
        sum = D_80243AE2 - D_80243AEC;
        D_80243AE2 = sum;
        D_803535D0[0] = sin_table_ro[-sum & 0xFFF] * 0x1068 / 4096;
        D_803535D0[2] = sin_table_ro[(-sum + 0x400) & 0xFFF] * 0x1068 / 4096;
        if (D_80243AE8 < 0x1E) {
            D_80243AE8++;
            D_803535B0[2] += 0xA;
        }
    }
    if (D_80243ADE & 0x80) {
        if (D_80243ADC < 0x20) {
            D_803535D0[1] -= 8;
        }
        D_80243ADC++;
        if ((s16)D_80243ADC >= 0x25) {
            D_80243AF0--;
        }
        if (D_80243AF0 < 0) {
            D_80243AF0 = 0;
        }
        k = D_80243AF0 * 2 + 2;
        D_80243AEE = k;
        D_803535B0[1] += k;
        D_80243AE6 -= k;
        if ((s16)D_80243AE6 < 0) {
            D_80243ADE &= 0xFF7C;
        }
        if (D_80243AE8 > 0) {
            D_80243AE8--;
            D_803535B0[2] -= 0xA;
        }
    }
}

extern const s16 sin_table_ro[] ALIAS("sin_table");

/* Camera script of end step 1: sub-steps D_80243AF6 (turn, swing around the target with the sine table, settle)
   timed by D_80243AF8. */
void end_camera_script1(void)
{
    s32 t;
    s32 now;
    s16 e;
    s32 sum;
    u16 step;
    s32 ang;

    switch (D_80243AF6) {
    case 0:
        if (D_80243AF8 >= 0xC8) {
            goto restart;
        }
    turn_left:
        D_803535B0[1] += 4;
        return;
    restart:
        D_80243AF6 = 2;
        D_80243AF8 = 0;
        D_80243ACC = 1;
    default:
        return;
    case 1:
        if (D_80243AF8 < 0x118) {
            goto turn_left;
        }
        goto restart;
    case 2:
        now = D_80243AF8;
        D_80243AEC = ((s16)D_80243AEA >> 3) | 1;
        if (now == 0x1F4) {
            D_80243ACC = 0;
        }
        if (D_80243ACC != 0) {
            if (now < 0x1F) {
                D_803535B0[2] -= D_80243AE8 * 6;
            }
            if (D_80243AF8 < 0x3D) {
                D_803535B0[0]--;
            }
            e = D_80243AEC;
            if (e >= 0) {
                if (e >= 8) {
                    goto big;
                }
                goto slow;
            } else if (-e >= 8) {
            big:
                if (D_80243ACE != 0) {
                    *(s16 *)&D_80243AEC = 8;
                } else {
                    *(s16 *)&D_80243AEC = -8;
                }
                goto swing;
            }
        slow:
            if (D_80243ACE != 0) {
                D_80243AEA++;
            } else {
                D_80243AEA--;
            }
        } else {
            if (now < 0x212) {
                D_803535B0[2] += D_80243AE8 * 6;
            }
            if (D_80243AF8 < 0x230) {
                D_803535B0[0] += 4;
            }
            if (D_80243ACE != 0) {
                D_80243AEA--;
            } else {
                D_80243AEA++;
            }
            if (*(s16 *)&D_80243AEA == 0) {
                D_80243AF6 = 5;
                D_80243AF8 = 0;
            }
        }
    swing:
        sum = D_80243AE2;
        step = D_80243AEC;
        sum += step;
        ang = -sum;
        D_80243AE2 = sum;
        D_803535D0[0] = sin_table_ro[ang & 0xFFF] * 0x1068 / 4096;
        D_803535D0[2] = sin_table_ro[(ang + 0x400) & 0xFFF] * 0x1068 / 4096;
        D_803535B0[1] -= step;
        return;
    case 4:
        if (D_80243AF8 >= 0x118) {
            goto restart;
        }
    turn_right:
        D_803535B0[1] -= 4;
        return;
    case 5:
        t = D_80243AF8;
        if (t < 0x1E) {
            return;
        }
        if (t < 0xD2) {
            D_803535B0[0]--;
        }
        if (t < 0x138) {
            if (D_80243ACE != 0) {
                goto turn_right;
            }
            goto turn_left;
        }
        D_80243AF8 = 0;
        D_80243AF6 = 2;
        if (*(s16 *)&D_80243AEA == 0) {
            D_80243ACE = 1 - D_80243ACE;
        }
        D_80243ACC = 1;
        D_80243AE8 *= -1;
    case 3:
        break;
    }
}

extern const s16 sin_table_ro[] ALIAS("sin_table");

/* Camera script of end step 2: sub-steps D_80243AF6 0-7 (dolly, zoom with D_80243B08, swing around the target with
   the sine table) timed by D_80243AF8. */
void end_camera_script2(void)
{
    s32 t;
    s32 now;
    s32 e;
    s16 a;
    s16 a3;
    s16 a6;
    s32 now3;
    s32 e3;
    s32 e6;
    s32 sum;
    s32 ang;
    s16 r;
    u16 step;

    switch (D_80243AF6) {
    case 0:
        if (D_80243AF8 < 0x1E) {
            D_803535B0[2] -= 8;
        }
        if (D_80243AF8 >= 0x82 && D_80243AF8 < 0xA0) {
            D_803535B0[2] += 8;
        }
        if (D_80243AF8 < 0xA0) {
            D_803535B0[1] -= 0xB;
        }
        now = D_80243AF8;
        if (now == 0x8C) {
            D_80243ACC = 1;
        }
        if (now < 0x8D) {
            break;
        }
        e = 5;
        if ((s16)D_80243AEA >= 2) {
            e = 0x19;
        }
        a = D_80243AEA;
        D_80243AEC = e;
        if (now == 0x15E) {
            D_80243ACC = 0;
        }
        if (D_80243ACC != 0) {
            if (e > 0xC8) {
                D_80243AEC = 0xC8;
            }
            D_80243AEA = a + 1;
        } else {
            s16 b = a - 1;

            D_80243AEA = b;
            if (b == 0) {
                D_80243AF6 = 2;
                D_80243AF8 = 0;
            }
        }
        D_80243B08[0] += D_80243AEC;
        D_803535D0[0] = (s16)D_80243B08[0] * sin_table_ro[-D_80243AE2 & 0xFFF] / 4096;
        D_803535D0[2] = (s16)D_80243B08[0] * sin_table_ro[(-D_80243AE2 + 0x400) & 0xFFF] / 4096;
        return;
    case 2:
        if (D_80243AF8 < 0x50) {
            D_803535B0[1] -= 0xB;
            D_803535B0[2] -= 3;
            return;
        }
        D_80243ACC = 1;
        D_80243AF6 = 3;
        D_80243AF8 = 0;
        D_80243AE2 = 0;
        D_80243AEA = 0;
        D_803535B0[1] -= 0xB;
        D_803535B0[2] -= 5;
        return;
    case 3:
        if (D_80243AF8 < 0x14) {
            D_803535B0[1] -= 0x16;
            D_803535B0[2] -= 5;
        } else {
            D_803535B0[1] -= D_80243AEC;
        }
        a3 = D_80243AEA;
        now3 = D_80243AF8;
        e3 = ((s16)a3 >> 3) | 1;
        D_80243AEC = e3;
        if (now3 == 0x578) {
            D_80243ACC = 0;
        }
        if (D_80243ACC != 0) {
            if ((s16)e3 >= 9) {
                D_80243AEC = 8;
            } else {
                D_80243AEA = a3 + 1;
            }
        } else {
            a3--;
            D_80243AEA = a3;
            if (a3 == 0) {
                D_80243AF6 = 4;
                D_80243AF8 = 0;
            }
        }
        sum = D_80243AE2 + D_80243AEC;
        D_80243B08[0] -= 0xA;
        D_80243AE2 = sum;
        if ((s16)D_80243B08[0] < 0x1068) {
            D_80243B08[0] = 0x1068;
        }
        D_803535D0[0] = (s16)D_80243B08[0] * sin_table_ro[-sum & 0xFFF] / 4096;
        D_803535D0[2] = (s16)D_80243B08[0] * sin_table_ro[(-sum + 0x400) & 0xFFF] / 4096;
        return;
    case 4:
        if (D_80243AF8 < 0x64) {
            D_803535B0[2] += 3;
        }
        if (D_80243AF8 >= 0xA1) {
            D_80243AF8 = 0;
            D_80243AF6 = 5;
        }
    default:
        return;
    case 5:
        if (D_80243AF8 < 0x15E) {
            D_803535B0[1] -= 5;
        } else if (D_80243AF8 < 0x1D6) {
            D_803535B0[2] += 2;
        }
        t = D_80243AF8;
        if (t < 0x3C) {
            D_803535B0[0]++;
        }
        if (t < 0x78) {
            D_803535B0[2] -= 2;
        }
        if (D_80243AF8 >= 0x209) {
            D_80243AF6 = 6;
            D_80243AF8 = 0;
            D_80243ACC = 1;
        }
        return;
    case 6:
        t = D_80243AF8;
        if (t < 0x1E) {
            D_803535B0[0]--;
        }
        if (t < 0x50) {
            D_803535B0[2] += 4;
        }
        a6 = D_80243AEA;
        e6 = ((s16)a6 >> 3) | 1;
        D_80243AEC = e6;
        if (D_80243ACC != 0) {
            if ((s16)e6 >= 9) {
                D_80243AEC = 8;
            } else {
                D_80243AEA = a6 + 1;
            }
        } else {
            a6--;
            D_80243AEA = a6;
            if (a6 == 0) {
                D_80243AF6 = 7;
                D_80243AF8 = 0;
            }
        }
        sum = D_80243AE2;
        step = D_80243AEC;
        sum -= step;
        ang = -sum;
        D_80243AE2 = sum;
        D_803535D0[0] = sin_table_ro[ang & 0xFFF] * 0x1068 / 4096;
        D_803535D0[2] = sin_table_ro[(ang + 0x400) & 0xFFF] * 0x1068 / 4096;
        D_803535B0[1] += step;
        return;
    case 1:
    case 7:
        break;
    }
}

extern const s16 sin_table_ro[] ALIAS("sin_table");

/* Camera script of end step 3: sub-steps D_80243AF6 0-8 (pan, sway with D_80243B04, half turn, swing around the
   target with the sine table) timed by D_80243AF8, bit 2 of D_80243ADE toggled. */
void end_camera_script3(void)
{
    s32 t;
    s32 t6;
    s32 t5;
    u16 u;
    s16 a;
    s32 half;
    s32 e;
    s32 sum;
    s32 ang;
    u16 step;

    switch (D_80243AF6) {
    case 0:
        t = D_80243AF8;
        if (t < 0x1E) {
            D_803535B0[0]--;
        }
        if (t < 0x10E) {
            D_803535D0[1] += 0xA;
            return;
        }
        D_80243AF6 = 1;
        D_80243AF8 = 0;
        if (D_80243B02 != 0) {
            D_80243B04 = D_80243AFE;
        } else {
            D_80243B04 = D_80243B00;
            return;
        }
    default:
        return;
    case 1:
        if (D_80243AF8 < 0x79) {
            if (D_80243B02 != 0) {
                D_803535D0[2] += D_80243B04;
            } else {
                D_803535D0[0] += D_80243B04;
            }
            return;
        }
        D_80243AF8 = 0;
        if (D_80243B02 != 0) {
            D_80243AFE *= -1;
        } else {
            D_80243B00 *= -1;
        }
        D_80243AF6 = 2;
        D_80243B02 = 1 - D_80243B02;
        return;
    case 2:
        if (D_80243AF8 < 0x41) {
            D_803535B0[1] += 0x20;
            return;
        }
        D_80243AF6 = 3;
        D_80243AF8 = 0;
        D_80243AE2 += 0x800;
        return;
    case 3:
        u = D_80243AF8;
        if (u >= 0xF1 && u < 0x10E) {
            D_803535B0[0]++;
        }
        if ((s16)u < 0x10E) {
            D_803535D0[1] -= 0xA;
            return;
        }
        D_80243AF6 = 4;
        D_80243AF8 = 0;
        D_80243ADE &= ~2;
        return;
    case 4:
        if (D_80243AF8 < 0x79) {
            return;
        }
        D_80243AF8 = 0;
        D_80243AF6 = 5;
        D_80243ADE |= 2;
        return;
    case 5:
        t5 = D_80243AF8;
        if (t5 < 0x32) {
            D_803535B0[0] += 3;
            D_803535B0[1]--;
            D_803535D0[1]--;
            return;
        }
        if (t5 < 0x118) {
            D_803535D0[1] -= 6;
            D_803535B0[1] -= 5;
            return;
        }
        D_80243AF6 = 6;
        D_80243AF8 = 0;
        D_80243ACC = 1;
        D_80243ADE &= ~2;
        return;
    case 6:
        a = D_80243AEA;
        t6 = D_80243AF8;
        half = (a >> 4) << 1;
        e = half + 1;
        D_80243AEC = e;
        if (t6 == 0x66) {
            D_80243ACC = 0;
        }
        if (D_80243ACC != 0) {
            if (e >= 0xB) {
                D_80243AEC = 0xA;
            } else {
                D_80243AEA = a + 1;
            }
        } else {
            a--;
            D_80243AEA = a;
            if (a == 0) {
                D_80243AEC = half + 5;
                D_80243AF6 = 7;
                D_80243AF8 = 0;
                D_80243ADE &= ~2;
            }
        }
        sum = D_80243AE2;
        step = D_80243AEC;
        sum -= step;
        ang = -sum;
        D_80243AE2 = sum;
        D_803535D0[0] = sin_table_ro[ang & 0xFFF] * 0x1068 / 4096;
        D_803535D0[2] = sin_table_ro[(ang + 0x400) & 0xFFF] * 0x1068 / 4096;
        D_803535B0[1] += step;
        return;
    case 7:
        t = D_80243AF8;
        if (t < 0x12C) {
            D_803535B0[1] += 4;
            if (t < 0x11E) {
                D_803535D0[1] += 5;
            }
        }
        u = D_80243AF8;
        if (u >= 0xC9 && u < 0x15E) {
            D_803535B0[0]--;
        }
        if ((s16)u < 0x15F) {
            return;
        }
        D_80243AF8 = 0;
        D_80243AF6 = 8;
        D_80243ADE &= ~2;
        return;
    case 8:
        if (D_80243AF8 < 0x79) {
            return;
        }
        D_80243AF8 = 0;
        D_80243AF6 = 0;
        D_80243ADE |= 2;
        return;
    }
}

s32 scene_is_ranking();
s32 stage11_ranking_camera_trigger_step();
s32 stage11_ranking_scene_update();
s32 stage3_model_yaw_step();

void stage_extra_layer_update(void)
{
    switch (STAGE_SELECTOR()) {
    case 11:
        if (scene_is_ranking() != 0) {
            if (D_80243AF4 >= 0x79) {
                stage11_ranking_camera_trigger_step();
            } else {
                D_80243AF4 = (u16) D_80243AF4 + 1;
            }
            stage11_ranking_scene_update();
            return;
        }
        return;
    case 3:
        stage3_model_yaw_step();
        break;
    }
}

s32 stage11_scene_state_init();
s32 stage3_model_pose_init();

void stage_extra_layer_init(void)
{
    switch (STAGE_SELECTOR()) {
    case 11:
        stage11_scene_state_init();
        return;
    case 3:
        stage3_model_pose_init();
        return;
    }
}

s32 stage3_model_pose_init();

typedef struct {
    u16 a;
    s16 b;
    s16 c;
    u8 pad[2];
} Rec8;

s32 stage3_model_pose_init(void)
{
    Rec8 *p;
    s16 y;
    s16 x;
    s32 i;

    i = 0;
    x = -0x16B;
    y = -0x1022;
    p = (Rec8 *)D_803535D0;
    do {
        p->a = 0;
        p->b = x;
        p->c = y;
        p++;
        i++;
    } while (i < 3);
    ((Rec8 *)D_803535B0)->a = 0;
    ((Rec8 *)D_803535B0)->b = 0x555;
    ((Rec8 *)D_803535B0)->c = 0;
    D_80243B0C = 0;
    D_80243B10[0] = 0x5550;
}

/* The rest of the file declares it as s32, but it returns nothing: it is defined as void under the same symbol. */
void stage3_model_yaw_step_void(void) ALIAS("stage3_model_yaw_step");

/* Scrolls a value down by 0x40 per frame (written >> 4 to D_803535B2) and wraps it every 0x2AAA units. */
void stage3_model_yaw_step_void(void)
{
    s32 rest;

    *(s16 *)D_803535B2 = D_80243B10[0] >> 4;
    D_80243B10[0] -= 0x40;
    D_80243B0C += 0x40;
    if (D_80243B0C >= 0x2AAA) {
        rest = D_80243B0C % 10922;
        D_80243B0C = 0;
        D_80243B10[0] = 0x5550 - rest;
    }
}

void RotMatrix(void *, void *);
void ApplyMatrix(void *, void *, void *);
void effects_frame_render(Player *a, Player *b);
void stage_extra_layer_update(void);
void stage_vram_anim_update(void);
void stage_draw(void);
void fx_update_draw(s32 n);

void ranking_stage_draw(void)
{
    s16 v[4];
    s32 out[3];
    u8 mat[0x20];
    s32 t;

    v[0] = 0;
    t = *(u16 *)&D_80243B2A - 2;
    D_80243B2A = t;
    v[1] = -t;
    v[2] = 0;
    RotMatrix(v, mat);
    ApplyMatrix(mat, &D_80243B20, out);
    *(s32 *)stage_camera = D_80243B28;
    *(s32 *)(stage_camera + 4) = D_80243B2A;
    *(s32 *)(stage_camera + 8) = D_80243B2C[0];
    *(s32 *)(stage_camera + 0x14) = out[0];
    *(s32 *)(stage_camera + 0x18) = out[1];
    *(s32 *)(stage_camera + 0x1C) = out[2];
    effects_frame_render(players, &players[1]);
    stage_extra_layer_update();
    stage_vram_anim_update();
    stage_draw();
    fx_update_draw(1);
}

s32 effects_slot_pick(s16);
s32 camera_range_preset_set_maybe();
s32 stage_axis_init();
s32 stage_post_load_init();
s32 stage_fx_init();
s32 stage_load(u16);

void ranking_stage_next_load(void)
{
    u8 temp_v0;
    s32 temp_v1;
    Player *pl;

    temp_v0 = *D_80243B18 + 1;
    *D_80243B18 = temp_v0;
    if ((u32) (temp_v0 & 0xFF) >= 0xEU) {
        *D_80243B18 = 0;
    }
    pl = players;
    pl->cur[0] = -0x3E8;
    pl[1].cur[0] = 0x3E8;
    temp_v1 = *D_80243B18;
    pl->cur[2] = 0;
    pl[1].cur[2] = 0;
    D_80243B22 = -0x400;
    *D_80243B24 = -0x1800;
    D_80243B28 = 0;
    D_80243B2A = 0;
    *D_80243B2C = 0;
    D_80243B20 = 0;
    *D_80243522 = 1;
    stage_id = temp_v1;
    camera_range_preset_set_maybe();
    stage_load(stage_id);
    stage_axis_init();
    stage_post_load_init();
    stage_fx_init();
    effects_slot_pick((s16) stage_id);
    stage_extra_layer_init();
}

typedef struct {
    s32 text;
    u8  height;
    u8  attr;
    u8 pad[2] ;
} Line_801623BC;

s32 text_width(s32 text, s32 a, s32 b);
s32 draw_text_scaled(s32 text, s32 x, s32 y, s32 attr, s32 e, s32 h);

/* Draws page 'page' of the records/credits lines (table D_8019C9EC, 8 bytes per line) revealed by time; returns 1
   when the page is complete. */
s32 draw_records_page(u32 page, s32 time)
{
    s32 clipped;
    s32 last;
    s32 first;
    s32 n;
    s32 k;
    s32 i;
    s32 y;
    s32 rest;
    s32 text;
    u8 height;
    u8 attr;
    Line_801623BC *line;

    clipped = 0;
    switch (page) {
    case 0:
        last = 0x16;
        first = 0;
        break;
    case 1:
        last = 0x14;
        first = 0x16;
        break;
    case 2:
        last = 0x14;
        first = 0x2A;
        break;
    case 3:
        last = 0x13;
        first = 0x3E;
        break;
    case 4:
        last = 0x13;
        first = 0x51;
        break;
    case 5:
        last = 0x11;
        first = 0x64;
        break;
    case 6:
        last = 9;
        first = 0x75;
        if ((*(s32 *)pad_held_maybe & 0x200) && (*(s32 *)p2_pad_held_maybe & 0x200)) {
            D_8019CDD9[0] = 7;
        } else {
            D_8019CDD9[0] = 0x11;
        }
        break;
    }
    k = (time + 5) / 5;
    if (k <= last) {
        n = k;
    } else {
        clipped = 1;
        n = last;
    }
    y = 0;
    i = 0;
    if (n + 1 > 0) {
        rest = time;
        { u8 *tb = D_8019C9EC; line = (Line_801623BC *)(tb + first * 8); }
    loop:
        do {
            text = line->text;
            height = line->height;
            attr = line->attr;
            line++;
            if (i == last) {
                text = D_802431F0;
                height = D_802431F4;
                attr = D_802431F5[0];
            }
            text_width(text, 0, 0xF);
            y += height;
            if (i == n && clipped == 0) {
                s32 t = rest + 5;
                t *= 3;
                draw_text_scaled(text, 0x64, y + 0x14, attr, 0, t);
            } else {
                draw_text_scaled(text, 0x64, y + 0x14, attr, 0, 0xF);
            }
            rest -= 5;
            i++;
        } while (0);
        if (i < n + 1) {
            goto loop;
        }
    }
    return clipped;
}

u32 champion_side_get_maybe(void);
void h8_slots_send_mode(s32 mode);
void sound_stop_all(s32 arg0);
void draw_lock_set(s32 a0);
void DrawSync(s32);
void champion_images_load(void);
void ui_sprite1_image_load_maybe(void);
s32 replay_slot_costume_get(s32 a0, s32 a1);
void sound_slot_release(s32 arg0);
void sound_slot_play(s32 arg0, s32 arg1);
s32 records_sum_all_capped(s32 t);
void champion_time_draw(s32 t, s32 x, s32 y, s32 attr);
s32 best_time_name_pending_test(void);
u32 *fade_draw(u32 *ot, u32 *p, s32 n);
void draw_champion_banner(void);
s32 VSync(s32);
void ui_flat_rect_draw(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void framebuffer_snapshot_copy(void);
void draw_textured_tile(s32 x, s32 y, s32 shade);
s32 replay_slot_load(s32 arg0, s32 *arg1);
void champion_page_advance_nop(void);
#ifdef PORT_PS1
extern u32 frame_vblanks;
#define CREDITS_CLOCK ((s32)frame_vblanks)
#else
#define CREDITS_CLOCK VSync(-1)
#endif
s32 match_frame(void);
void replay_pass_count_clear(void);
s32 replay_idle_test(void);
s32 char_table_of(s32 arg0);
void mokujin_pick_moveset(void *a0);
void fighter_model_id_set(Player *p);
void shadow_matrix_init(s32 a0);
void fighter_load(s32 arg0);
void move_ptrs_fill(Player *p);
void hit_fx_round_init(Player *a, Player *b);
void fighter_pair_bones_set(Player *a, Player *b);
void round_win_pose_start(Player *p0, Player *p1);
void round_end_kind_set(Player *p, Player *q);
Move *char_block_move_get_maybe(Player *p);
void replay_off_set_maybe(void);
s32 tim_load_from_archive(s32 archive, u16 mode, s32 idx, s16 x, s16 y, s16 cx, s16 cy, u16 w, u8 flag);
s32 AddPrim(s32, s32);
void text_printf(char *s, s32 a1, s32 a2, s32 a3, s32 a4);
void sound_slot_stop(s32 a0, s32 a1);

#define T_801625DC (*(s32 *)D_80243B30)

#ifdef PORT_CREDITS_TEXT
/* End credits without the replays of the knock-outs nor the last pose of the team: the banner, the seven pages of
 * text on black, the copyright and "GAME OVER". Everything is read before the banner: the drive has nothing else to
 * do than the music, from the banner to the end. The lengths follow the music 0x21, played once: its last chord falls
 * 86.7 s after its start, with "GAME OVER", then it dies away with the picture. */
#define CREDITS_PAGES   7
#define CREDITS_PAGE    650             /* VBlanks of a page: 10.9 s (arcade: 10.5 s with its replay) */
#define CREDITS_LOGO    326             /* frames of the copyright: up to the chord */
#define CD_VOLUME(k)    (*(volatile u16 *)(0x1F801DB0 + 2 * (k)))       /* sound of the drive: left, right */
#endif

/* Ending sequence state machine (D_80243580): champion banner, record entry pages, the winner pose with both
   fighters, then the fade out back to the title. */
s32 champion_screen(void)
{
    u16 side;
    Player *me;
    Player *opp;
    s32 y;

    side = champion_side_get_maybe();
    me = &players[(s16)side];
    opp = &players[(s16)(side ^ 1)];
    if ((*(s32 *)(((s16)side << 2) + (u32)pad_pressed) & 0x8000) && D_80243580[0] >= 4) {
        h8_slots_send_mode(2);
        sound_stop_all(1);
        *(s16 *)D_8024356A = 7;
        D_80243580[0] = 0;
        return 0;
    }
    switch (D_80243580[0]) {
    case 0: {
        s32 s;

        D_80243B4C = 0;
        h8_slots_send_mode(0);
        D_80243B6C = 0;
        D_80243B34 = 0;
        draw_lock_set(1);
        DrawSync(0);
        champion_images_load();
        ui_sprite1_image_load_maybe();
#if defined(PORT_PS1) && !defined(PORT_CREDITS_TEXT)
        credits_open();
#endif
#ifdef PORT_CREDITS_TEXT
        D_80243580[0] = 4;              /* the place of a picture in VRAM is the one of the state (port/menus.c) */
        tim_load_from_archive(0x24, 9, 0x28 + (D_802434F2 != 0), 0x380, 0, 0, 0, 2, 0);
        D_80243580[0] = 0;
#endif
        draw_lock_set(0);
        s = (s16)side;
        if (replay_slot_costume_get(s, 0) == 9 && replay_slot_costume_get(s, 1) == 9 && replay_slot_costume_get(s, 2) == 9 &&
            replay_slot_costume_get(s, 3) == 9 && replay_slot_costume_get(s, 4) == 9 && replay_slot_costume_get(s, 5) == 9 &&
            replay_slot_costume_get(s, 6) == 9 && replay_slot_costume_get(s, 7) == 9) {
            D_80243B64 = 1;
            sound_slot_release(0);
#if !defined(PORT_PS1) || defined(PORT_CREDITS_TEXT)    /* from the disc, it would be cut before each replay */
            sound_slot_play(0x1E, 0);
#endif
        } else {
            D_80243B64 = 0;
            sound_slot_release(0);
#if !defined(PORT_PS1) || defined(PORT_CREDITS_TEXT)
            sound_slot_play(0x21, 0);
#endif
        }
        D_80243B50 = -1;
        D_80243B60 = 0;
        T_801625DC = 0;
        D_80243580[0]++;
    }
    case 1:
        T_801625DC++;
        if (T_801625DC < 0x40) {
            y = 0x1FF - T_801625DC * 4;
            D_80243B68 = 0;
        } else if (T_801625DC < 0x121) {
            s32 r;

            r = records_sum_all_capped(T_801625DC);
            y = 0xCA;
            draw_text_scaled((s32)D_802431FC, 0xC8, 0x78, 0xD, 0, 0x14);
            draw_text_scaled((s32)D_80243204, 0xE6, 0xA0, 0xD, 0, 0x14);
            draw_text_scaled((s32)D_80029348, 0x6E, 0xC8, 0xD, 0, 0x28);
            draw_text_scaled((s32)D_80243208, 0xC8, 0x156, 0xD, 0, 0x14);
            champion_time_draw(r, 0xFF, 0x172, 0xD);
            if (best_time_name_pending_test() != 0) {
                if (D_80243B68 == 0) {
                    D_80243B68 = 0x32;
                } else if (D_80243B68 < 0x1E) {
                    draw_text_scaled((s32)D_80029354, 0x46, 0x122, 0xD, 0, 0x28);
                }
                D_80243B68--;
            }
#if defined(PORT_PS1) && !defined(PORT_CREDITS_TEXT)
            /* The fighters and the moves of the first replay are read behind the banner rather than on the white screen
             * that follows; the effects, whose sheets take the place of its pictures in VRAM, come after it. */
            if (T_801625DC == 0x120 && replay_slot_load(0, (s32 *)D_80243B44) != 0)
                replay_moves_load(0);
#endif
        } else {
#ifdef PORT_CREDITS_TEXT
            y = 0xCA - (T_801625DC - 0x120) * 3;        /* to black rather than to white */
#else
            y = (T_801625DC - 0x120) * 5 + 0xCA;
#endif
            if (T_801625DC >= 0x161) {
                D_80243580[0] = 4;
            }
        }
        D_80243550 = (s32)fade_draw((u32 *)(ui_ot + 0x1C), (u32 *)D_80243550, y);
        draw_champion_banner();
        break;
#ifdef PORT_CREDITS_TEXT
    case 4:
        D_80243B50 = 0;                                 /* page; when it began */
        D_80243B40 = CREDITS_CLOCK;
        D_80243580[0]++;
    case 5:
        y = CREDITS_CLOCK - D_80243B40;                 /* a full page takes two VBlanks to draw on a console */
        draw_records_page(D_80243B50, y);
        ui_flat_rect_draw(0, 0, 0x200, 0x1E0);          /* the black behind the text */
        if (y >= CREDITS_PAGE) {
            D_80243B40 += CREDITS_PAGE;
            if (++D_80243B50 == CREDITS_PAGES) {
                replay_off_set_maybe();
                T_801625DC = 0;
                D_80243580[0] = 54;
            }
        }
        break;
#else
    case 2:
    case 3:
    case 4:
        D_80243B40 = CREDITS_CLOCK;
#ifdef PORT_PS1
        cd_pack(CD_PACK_END);
#endif
    case 5:
    case 8:
    case 9:
    case 12:
    case 13:
    case 16:
    case 17:
    case 20:
    case 21:
    case 24:
    case 25:
    case 28:
    case 29:
    case 32:
    case 33:
    case 36:
    case 37:
    case 40:
    case 41:
    case 44:
    case 45:
    case 48:
    case 49:
        D_80243B58 = 0x80;
        D_80243B54 = 0;
        D_80243B5C = 0;
        if (D_80243B60 == 1) {
            ui_flat_rect_draw(0, 0, 0x200, 0x1E0);
        }
        D_80243B60 = 0;
        D_80243580[0]++;
        break;
    case 6:
        D_80243B54 = -1;
    case 10:
    case 14:
    case 18:
    case 22:
    case 26:
    case 30:
    case 34:
    case 38:
    case 42:
    case 46:
    case 50:
#ifdef PORT_PS1
        /* The next replay, if there is one, is read behind the page as soon as it is complete: it stays on screen. */
        y = *(u16 *)(D_802C33B0 + (D_80243580[0] - 4) / 4 * 4) == 0x17 ? CREDITS_CLOCK - D_80243B40 - 0x274 : D_80243B5C - 4;
        if (y < 0 && D_80243580[0] != 6) {
#else
        if (VSync(-1) - D_80243B40 < 0x274 && D_80243580[0] != 6) {
#endif
            if (D_80243B54 == 0) {
                framebuffer_snapshot_copy();
            }
            D_80243B54++;
            if (D_80243B58 > 0x50) {
                D_80243B58--;
            }
            if (D_80243B5C < 0xC8) {
                if (draw_records_page(D_80243B50, D_80243B54) != 0) {
                    D_80243B5C++;
                }
                draw_textured_tile(0, 0, D_80243B58);
                draw_textured_tile(1, 0, D_80243B58);
                draw_textured_tile(2, 0, D_80243B58);
                draw_textured_tile(3, 0, D_80243B58);
                draw_textured_tile(0, 1, D_80243B58);
                draw_textured_tile(1, 1, D_80243B58);
                draw_textured_tile(2, 1, D_80243B58);
                draw_textured_tile(3, 1, D_80243B58);
                ui_flat_rect_draw(0, 0, 0x200, 0x1E0);
            }
            break;
        }
        ui_flat_rect_draw(0, 0, 0x200, 0x1E0);
        D_80243B50++;
#ifdef PORT_PS1
        y = D_80243B40;
#endif
        D_80243B40 = CREDITS_CLOCK;
        if (replay_slot_load((D_80243580[0] - 4) >> 2, (s32 *)D_80243B44) == 0) {
            D_80243B60 = 1;
            if ((D_80243580[0] - 4) >> 2 < 7) {
                D_80243580[0] += 2;
                break;
            }
            goto to_pose;
        }
#ifdef PORT_PS1
        replay_moves_load((D_80243580[0] - 4) >> 2);
        while (CREDITS_CLOCK - y < 0x274 && D_80243580[0] != 6)
            VSync(0);                   /* the page keeps its time */
        D_80243B40 = CREDITS_CLOCK;     /* the arcade loads at once: its 10.5 s start with the replay */
#endif
        champion_page_advance_nop();
        T_801625DC = 0;
        D_80243B6C = 0;
        D_80243B4C++;
        D_80243580[0]++;
    case 7:
    case 11:
    case 15:
    case 19:
    case 23:
    case 27:
    case 31:
    case 35:
    case 39:
    case 43:
    case 47:
    case 51:
        if (match_frame() >= 3) {
            replay_pass_count_clear();
            if ((D_80243580[0] - 7) >> 2 < 7) {
                if (D_80243B6C > 0) {
                    D_80243580[0]++;
                } else {
                    fight_freeze_maybe = 1;
                    D_80243B6C++;
                }
            } else {
                D_80243580[0] = 0x34;
                T_801625DC = 0;
            }
        } else if (replay_idle_test() != 0) {
            replay_pass_count_clear();
            if ((D_80243580[0] - 7) >> 2 >= 7) {
            to_pose:
                D_80243580[0] = 0x34;
                T_801625DC = 0;
            } else if (D_80243B6C > 0) {
                D_80243580[0]++;
            } else {
                fight_freeze_maybe = 1;
                D_80243B6C++;
            }
        }
        break;
    case 52: {
        s32 k;
        u16 *sel;
        u8 *base;

        base = char_select;
        k = *(s32 *)((s16)side * 4 + base + 0x28);
        draw_lock_set(1);
        sel = (u16 *)((k * 4 + (s16)side * 8) + base);
        opp->character = sel[0];
        opp->id_costume = sel[8] + opp->character * 8;
        opp->table = char_table_of(opp->id_costume);
        opp->voice_id = ((u8 **)char_variants)[opp->id_costume][8];
        mokujin_pick_moveset(opp);
        fighter_model_id_set(opp);
        shadow_matrix_init(stage_id);
        fighter_load(opp->slot);
        opp->unk_3DD = 0;
        move_ptrs_fill(opp);
        hit_fx_round_init(&players[0], &players[1]);
        me->x = 0;
        me->y = 0;
        me->z = 0;
        me->rot2 = 0;
        me->rot = 0;
        me->push_duration = 0;
        me->push_velocity = 0;
        opp->x = 0x400;
        opp->y = 0;
        opp->z = -0xC00;
        opp->rot2 = 0;
        opp->rot = 0;
        opp->push_duration = 0;
        opp->push_velocity = 0;
        fighter_pair_bones_set(me, opp);
        round_win_pose_start(&players[0], &players[1]);
        round_end_kind_set(&players[0], &players[1]);
        draw_lock_set(0);
        D_80243580[0]++;
        break;
    }
    case 53:
        D_80243B38 = (s32)char_block_move_get_maybe(me);
        D_80243B3C = (s32)char_block_move_get_maybe(opp);
        replay_off_set_maybe();
        T_801625DC = 0;
        me->x = me->cur[0];
        me->z = me->cur[2];
        {
            s32 ox = opp->cur[0];
            s32 oz = opp->cur[2];

            D_80243580[0]++;
            opp->x = ox;
            opp->z = oz;
        }
        draw_lock_set(1);
        DrawSync(0);
        if (D_802434F2 == 0) {
            tim_load_from_archive(0x24, 9, 0x28, 0x380, 0, 0, 0, 2, 0);
        } else {
            tim_load_from_archive(0x24, 9, 0x29, 0x380, 0, 0, 0, 2, 0);
        }
        draw_lock_set(0);
#endif
    case 54:
#ifdef PORT_CREDITS_TEXT
        if (T_801625DC == CREDITS_LOGO - 1) {
            T_801625DC = 0x140;
            D_80243580[0]++;
        }
#else
        {
            s32 m0 = D_80243B38;
            s16 t = T_801625DC;
            s32 m1 = D_80243B3C;

            pose_blend_hold_maybe[0] = 2;
            me->move = (Move *)m0;
            me->pose_move = (Move *)m0;
            me->anim_frame = t;
            opp->move = (Move *)m1;
            opp->pose_move = (Move *)m1;
            opp->anim_frame = t;
        }
        if (T_801625DC == ((Move *)D_80243B38)->frames - 1 || T_801625DC == ((Move *)D_80243B3C)->frames - 1) {
            T_801625DC = 0x140;
            D_80243580[0]++;
        }
        match_frame();
#endif
        if (T_801625DC >= 0x1F) {
            u8 *p;
            u8 *tab;
            s32 ot;
            u16 h;
            s16 e;

            h8_slots_send_mode(1);
            p = (u8 *)D_80243550;
            D_80243550 = (s32)(p + 0x18);
            tab = D_803A5388;
            FIELD(p, u32, 0) = 0x05000000;
            FIELD(p, u8, 0xB) = 0x64;
            FIELD(p, u32, 0x4) = FIELD(tab, u16, 0xC0) | 0xE1000200;
            FIELD(p, u8, 0x8) = 0x80;
            FIELD(p, u8, 0x9) = 0x80;
            FIELD(p, u8, 0xA) = 0x80;
            FIELD(p, u16, 0x12) = FIELD(tab, u16, 0xC6);
            FIELD(p, u8, 0x10) = FIELD(tab, u8, 0xB4);
            FIELD(p, u8, 0x11) = FIELD(tab, u8, 0xB6);
            ot = ui_ot;
            FIELD(p, u16, 0x14) = FIELD(tab, u16, 0xBC);
            h = FIELD(tab, u16, 0xBE);
            e = 0xE6 >> D_802434F2;
            FIELD(p, s16, 0xC) = 0xBE;
            FIELD(p, s16, 0xE) = e;
            FIELD(p, u16, 0x16) = h;
            AddPrim(ot, (s32)p);
            text_printf(D_80029360, 6, 0, 0x30, 0x190);
            text_printf(D_80029388, 6, 0, 0x30, 0x1A4);
        }
#ifdef PORT_CREDITS_TEXT
        ui_flat_rect_draw(0, 0, 0x200, 0x1E0);
#endif
        T_801625DC++;
        break;
    case 55:
        h8_slots_send_mode(2);
        D_802434D0 = 7;
        D_802434D4 = 9;
        D_802434B0 = 0;
        D_802434B4 = 0;
        D_802434D2 = 0;
        D_802434D6 = 0;
#ifndef PORT_CREDITS_TEXT         /* both tracks go on to the end */
        if (D_80243B64 == 1) {
            sound_slot_stop(0x1E, 0);
        }
#endif
        D_80243580[0]++;
    case 56: {
        s32 f;

        T_801625DC--;
        if (T_801625DC > 0x100) {
            f = (0x140 - T_801625DC) * 4;
        } else if (T_801625DC > 0x80) {
            f = 0x100;
        } else if (T_801625DC > 0) {
            f = T_801625DC * 2;
#ifdef PORT_CREDITS_TEXT
            /* the music goes with the picture; the next one sets its own volume (cd_music_step) */
            CD_VOLUME(0) = CD_VOLUME(1) = CD_VOLUME(0) * (T_801625DC - 1) / T_801625DC;
#endif
        } else {
            f = 0;
            sound_stop_all(1);
            *(s16 *)D_8024356A = 7;
            D_80243580[0] = 0;
        }
        D_80243550 = (s32)fade_draw((u32 *)(ui_ot + 0x1C), (u32 *)D_80243550, f);
        draw_text_scaled((s32)D_800293B4, 0x64, 0xDC, 0xD, 0, 0x28);
    }
    }
    return 0;
}

#undef T_801625DC

s32 rand(void);
void RotMatrixY(s32 angle, void *m);
void VectorNormalSS(s16 *v0, s16 *v1);
s32 GetTPage(s32 tp, s32 abr, s32 x, s32 y);
s32 GetClut(s32 x, s32 y);
void SetPolyGT4_maybe(s32 prim);
void SetSemiTrans_maybe(s32 prim, s32 n);

/* Resets the particles' rotation D_80353FD8 and, in scene 4 on stage_id 0xB, sets up the falling particles (random
   direction, 2 x 2 x 2 x 6 primitives of D_80353618 coloured from D_8019CE64); then randomises both slots' timers. */
void stage11_particles_init(Player *p)
{
    s32 i;
    s32 j;
    s32 k;
    s32 m;
    s32 n;
    s32 off;
    s32 base;
    s32 kk;
    s32 tpage;
    s32 clut;
    s16 s;
    u32 ang;
    u8 *col;
    u8 *q;

    i = 0;
    if (p->slot == 0) {
        D_80353FD8[8] = 0x1000;
        D_80353FD8[4] = 0x1000;
        D_80353FD8[0] = 0x1000;
        D_80353FD8[7] = 0;
        D_80353FD8[6] = 0;
        D_80353FD8[5] = 0;
        D_80353FD8[3] = 0;
        D_80353FD8[2] = 0;
        D_80353FD8[1] = 0;
        ((s32 *)D_80353FD8)[7] = 0;
        ((s32 *)D_80353FD8)[6] = 0;
        ((s32 *)D_80353FD8)[5] = 0;
        D_80243BAC[0] = 0;
        D_80243BAA = 0;
        D_80243BA8 = 0;
        { s32 odd;
        s = FIELD((u8 *)p, u16, 0x1268);
        D_80243B74 = 0;
        do { odd = s & 1; } while (0);
        if (odd || *(s16 *)D_8024356A != 4 || stage_id != 0xB) {
            goto tail;
        } }
        D_80243B74 = rand() & 0xE00;
        RotMatrixY(D_80243B74 + 0x800, D_80353FD8);
        { s16 *tb = (s16 *)sin_table; ang = D_80243B74 & 0xFFF; s = tb[ang];
        if (s > 0) {
            D_80243BA8 = 1;
        }
        if (s < 0) {
            D_80243BA8 = -1;
        }
        { u32 k2 = ang + 0x400; s = tb[k2]; } }
        if (s > 0) {
            D_80243BAC[0] = 1;
        }
        if (s < 0) {
            D_80243BAC[0] = -1;
        }
        VectorNormalSS(&D_80243BA8, &D_80243B78);
        FIELD((u8 *)p, s16, 0x12F4) = -(rand() & 0x1FE);
        FIELD((u8 *)p, s16, 0x12FE) = -(rand() & 0x1FE);
        tpage = GetTPage(0, 1, 0x1C0, 0x200) & 0xFFFF;
        clut = GetClut(0x200, 0x9F) & 0xFFFF;
        m = 0;
        base = 0;
        do {
    outer:
        k = 0;
    mid:
        do {
            j = 0;
            kk = k * 2;
        } while (0);
    inner:
        do { do {
            i = 0;
            off = (kk + j) * 0x270;
            n = 0;
        } while (0); } while (0);
    row:
        do { do { do {
            { u8 *a = D_80353618; a += base; D_80243B70 = (s32)((u8 *)(off + (s32)a) + n); }
            SetPolyGT4_maybe(D_80243B70);
            col = D_8019CE64 + i * 16;
            D_80243B70->r0 = col[0];
            D_80243B70->g0 = col[1];
            D_80243B70->b0 = col[2];
            D_80243B70->r1 = col[4];
            D_80243B70->g1 = col[5];
            D_80243B70->b1 = col[6];
            D_80243B70->tpage = tpage;
            D_80243B70->clut = clut;
            SetSemiTrans_maybe(D_80243B70, 1);
            n += 0x34;
            i++;
        } while (0); } while (0); } while (0);
        do { do { do { if (i < 6) goto row; } while (0); } while (0); } while (0);
        do { do { j++; if (j < 2) goto inner; } while (0); } while (0);
        do { k++; if (k < 2) goto mid; } while (0);
        m++;
        base += 0x138;
        if (m < 2) {
            goto outer;
        }
        } while (0);
        i = 0;
    }
tail:
    j = 1;
    q = (u8 *)p;
tl:
        FIELD(q, s16, 0x12F2) = j;
        FIELD(q, s16, 0x12EC) = rand() & 0x3F;
        FIELD(q, s16, 0x12F0) = 0;
        FIELD(q, s16, 0x12EE) = (rand() & 0x3F) + 1;
        q += 0xA;
        do { i++; if (i < 2) goto tl; } while (0);
}

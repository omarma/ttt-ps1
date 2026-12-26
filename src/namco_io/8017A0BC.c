/* Arcade program, 8017A0BC to 8017B480: scripted cameras around the two fighters, grid mesh, sprite slot, hit test
   of a pair. */
#include "common.h"

void camera_look_angles(s32 *p, s32 *q);
void camera_apply_stage(s32 *cam);

/* Pick the follow point (arg or arg + 0x53C) from the view table, ease the camera toward it, clamp its height, then
   build the camera */
void cam_pair_follow_update(Player *arg0, Player *arg1)
{
    u8 *p1;
    u8 *p2;
    s32 *tgt;
    u8 *ent;
    s32 mode;
    s16 flip;
    s32 cam[10];

    flip = arg0->round_result;
    p2 = arg0;
    if (flip < 0) {
        p2 = arg1;
    }
    p1 = arg1;
    if (flip < 0) {
        p1 = arg0;
    }

    ent = D_80029CA8 + D_80029FF0[D_80243C9C + D_80243C98 * 4] * 20;
    if (D_80243CA0 != 0) {
        tgt = (s32 *)(p1 + 0x53C);
    } else {
        mode = FIELD(ent, s16, 2);
        if (mode != 1) {
            tgt = 0;
            if (mode < 2) {
                if (mode == 0) {
                    tgt = (s32 *)(p2 + 0x53C);
                }
            }
        } else {
            tgt = (s32 *)(p1 + 0x53C);
        }
    }
    if (*(s16 *)D_8024356A == 8 && D_80243C9C == 3) {
        tgt = (s32 *)(p2 + 0x53C);
    }

    if (tgt != 0) {
        D_803A64E0[3] = D_803A64E0[3] + (tgt[0] - D_803A64E0[3]) * 6 / 128;
        D_803A64E0[4] = D_803A64E0[4] + (tgt[1] - D_803A64E0[4]) * 6 / 128;
        D_803A64E0[5] = D_803A64E0[5] + (tgt[2] - D_803A64E0[5]) * 6 / 128;
    }
    if (D_803A64E0[4] < -0x708) {
        D_803A64E0[4] = -0x708;
    }

    camera_look_angles(D_803A64E0, cam);
    cam[0] = cam[0] % 4096;
    if (cam[0] >= 0x2AB) {
        cam[0] = 0x2AA;
    }
    camera_apply_stage(cam);
}

s32 ai_rand_range(s32);

typedef struct { s32 w[4]; } Q4_8017A294;

/* Takes the active object (arg0 if its field 0xA0 is negative, else arg1), copies its 4 words 0x378..0x384 into
   D_803A6500 (16-byte structure copy) and sets the flags D_80243C9C/C98/CA0 */
void pick_pair_state(Player *arg0, Player *arg1)
{
    u8 *sel;
    s32 r;
    s32 d0;

    sel = arg1;
    if (arg0->round_result < 0) {
        sel = arg0;
    }
    D_80243C9C = -1;
    r = ai_rand_range(0xE);
    *(Q4_8017A294 *)D_803A6500 = *(Q4_8017A294 *)(sel + 0x378);
    d0 = arg0->held;
    D_80243C98 = r;
    if (d0 != 0 || arg1->held != 0
        || arg0->unk_0C4 == 8 || arg1->unk_0C4 == 8
        || (u32)(arg0->throw_dmg_state - 1) < 3
        || (u32)(arg1->throw_dmg_state - 1) < 3) {
        D_80243CA0 = 1;
        return;
    }
    D_80243CA0 = 0;
}

void pick_pair_state_get(s32 *p)
{
    s32 *s;
    s32 a;
    s32 b;
    s32 c;

    s = (s32 *)D_803A6500;
    a = s[0];
    b = s[1];
    c = s[2];
    p[0] = a;
    p[1] = b;
    p[2] = c;
    a = s[3];
    p[3] = a;
}

s32 pick_pair_override_flag_get(void) {
    return D_80243CA0;
}

void pick_pair_override_flag_set(s32 arg0) {
    D_80243CA0 = arg0;
}

s16 pick_pair_rot2_get(Player *arg0, Player *arg1) {
    Player *var_a1;

    var_a1 = arg1;
    if (arg0->round_result < 0) {
        var_a1 = arg0;
    }
    return var_a1->rot2;
}

void pick_pair_rot2_set(Player *arg0, Player *arg1, s16 arg2) {
    if (arg0->round_result < 0) {
        arg0->rot2 = arg2;
        return;
    }
    arg1->rot2 = arg2;
}

typedef struct { s32 w[3]; } Tmpl_8017A424;
typedef struct { s32 w[7]; } Hdr_8017A424;
typedef struct { s32 w[2]; } Trail_8017A424;
typedef struct { u8 idx[4]; } Quad_8017A424;
typedef struct { s16 y; s16 x; } Vert_8017A424;

/* Mesh builder: writes a 12-byte template, a 7-word header, a quad index list (4 bytes per cell) and a centred
   vertex grid of (s16 y, s16 x) pairs into p; returns the byte count */
s32 build_grid_mesh(s32 w, s32 h, s32 scale, u8 *p)
{
    u8 *out;
    Hdr_8017A424 hdr;
    s32 i;
    s32 j;
    s32 base;
    s32 top;
    s32 x;
    s32 x0;
    s32 y;
    s32 nq;
    s32 nv;
    Quad_8017A424 quad;
    Vert_8017A424 vert;
    Trail_8017A424 tr;

    nq = w * h;
    nv = w + 1;
    nv *= h + 1;   /* vertex count (w + 1) * (h + 1) */
    out = p;
    *(Tmpl_8017A424 *)p = *(Tmpl_8017A424 *)D_8002A428;
    p += 0xC;
    hdr.w[3] = 1;
    hdr.w[6] = 0;
    hdr.w[4] = 0x1C;
    hdr.w[5] = nq;
    hdr.w[0] = nq * 4 + 0x1C;
    hdr.w[1] = nv;
    hdr.w[2] = hdr.w[0] + nv * 4;
    *(Hdr_8017A424 *)p = hdr;
    p += 0x1C;

    for (j = 0; j < h; j++) {
        for (i = 0; i < w; i++) {
            base = j * (h + 1);
            top = (j + 1) * (h + 1);
            quad.idx[0] = base + i;
            quad.idx[1] = base + i + 1;
            quad.idx[2] = top + i;
            quad.idx[3] = top + i + 1;
            *(Quad_8017A424 *)p = quad;
            p += 4;
        }
    }

    y = -(((h & 1) ? h + 1 : h) / 2) * scale;
    x = -(((w & 1) ? w + 1 : w) / 2) * scale;
    x0 = x;
    for (j = 0; j < h + 1; j++) {
        for (i = 0; i < w + 1; i++) {
            vert.x = x;
            x += scale;
            vert.y = y;
            *(Vert_8017A424 *)p = vert;
            p += 4;
        }
        x = x0;
        y += scale;
    }

    tr.w[0] = 0xF0;
    tr.w[1] = 0;
    *(Trail_8017A424 *)p = tr;
    p += 8;
    return (s32)(p - (u8 *)out);
}

typedef struct Vec_8017A650 {
    s32 vx, vy, vz, pad;
} Vec_8017A650;

typedef struct SVec_8017A650 {
    s16 vx, vy, vz, pad;
} SVec_8017A650;

typedef union Rot_8017A650 {
    Vec_8017A650 v;
    SVec_8017A650 s;
} Rot_8017A650;

typedef struct Mat_8017A650 {
    s16 m[3][3];
    s32 t[3];
} Mat_8017A650;

void RotMatrixYXZ(SVec_8017A650 *, Mat_8017A650 *);
void ApplyMatrixLV(Mat_8017A650 *, Vec_8017A650 *, Vec_8017A650 *);
void camera_look_angles(s32 *p, s32 *q);
void camera_apply_stage(s32 *cam);

/* Build the camera keys of one scripted view (table D_8002A434, 0x24 bytes per view) from the pair of fighters,
   three key points rotated by the view angles and stored in D_803A6530, then build the camera */
/* a, b: the two fighters (position of their bone 2); idx: view number; flag0: 0 = one key point turns around each
   fighter, nonzero = both turn around the midpoint, with one coordinate scaled by 0x1333 / 4096 (1.2) */
void cam_pair_keys_build(Player *a, Player *b, s32 idx, s32 flag0)
{
    CamKeyView *ent;
    s32 flag;
    s32 cam[10];
    Vec_8017A650 v;
    Rot_8017A650 off;
    Mat_8017A650 mat;
    Vec_8017A650 mid2;
    Vec_8017A650 mid;

    ent = D_8002A434 + idx;
    off.v.vx = ent->pt0[0];
    off.v.vy = ent->pt0[1];
    off.v.vz = ent->pt0[2];
    off.v.pad = 0;
    v = off.v;
    flag = flag0;
    memset(&mid, 0, 0x10);
    mid.vx = (b->bones[2].world.t[0] + a->bones[2].world.t[0]) / 2;
    mid.vy = (b->bones[2].world.t[1] + a->bones[2].world.t[1]) / 2;
    mid.vz = (b->bones[2].world.t[2] + a->bones[2].world.t[2]) / 2;
    mid2 = mid;
    if (flag == 0) {
        mid2.vx = b->bones[2].world.t[0];
        mid2.vy = b->bones[2].world.t[1];
        mid2.vz = b->bones[2].world.t[2];
    }
    off.s.vx = ent->rot_a[0];
    off.s.vy = ent->rot_a[1];
    off.s.vz = ent->rot_a[2];
    RotMatrixYXZ(&off.s, &mat);
    v.vx = ent->pt0[0] * D_8030583C[0] / 600;
    v.vy = ent->pt0[1] * D_8030583C[0] / 600;
    v.vz = ent->pt0[2] * D_8030583C[0] / 600;
    if (flag != 0) {
        v.vy = v.vy * 0x1333 / 4096;
    }
    ApplyMatrixLV(&mat, &v, &v);
    D_803A6530[0] = (u16)mid2.vx + (u16)v.vx;
    D_803A6530[1] = (u16)mid2.vy + (u16)v.vy;
    D_803A6530[2] = (u16)mid2.vz + (u16)v.vz;
    v.vx = ent->pt1[0] * D_8030583C[0] / 600;
    v.vy = ent->pt1[1] * D_8030583C[0] / 600;
    v.vz = ent->pt1[2] * D_8030583C[0] / 600;
    if (flag != 0) {
        v.vz = v.vz * 0x1333 / 4096;
    }
    ApplyMatrixLV(&mat, &v, &v);
    D_803A6530[6] = (u16)mid2.vx + (u16)v.vx;
    D_803A6530[7] = (u16)mid2.vy + (u16)v.vy;
    D_803A6530[8] = (u16)mid2.vz + (u16)v.vz;
    if (flag == 0) {
        mid2.vx = a->bones[2].world.t[0];
        mid2.vy = a->bones[2].world.t[1];
        mid2.vz = a->bones[2].world.t[2];
    }
    off.s.vx = ent->rot_b[0];
    off.s.vy = ent->rot_b[1];
    off.s.vz = ent->rot_b[2];
    RotMatrixYXZ(&off.s, &mat);
    v.vx = ent->pt2[0] * camera_work[0x29] / 600;
    v.vy = ent->pt2[1] * camera_work[0x29] / 600;
    v.vz = ent->pt2[2] * camera_work[0x29] / 600;
    ApplyMatrixLV(&mat, &v, &v);
    D_803A6530[3] = (u16)mid2.vx + (u16)v.vx;
    D_803A6530[4] = (u16)mid2.vy + (u16)v.vy;
    D_803A6530[5] = (u16)mid2.vz + (u16)v.vz;
    v.vx = ent->pt3[0] * camera_work[0x29] / 600;
    v.vy = ent->pt3[1] * camera_work[0x29] / 600;
    v.vz = ent->pt3[2] * camera_work[0x29] / 600;
    if (flag != 0) {
        v.vz = v.vz * 0x1333 / 4096;
    }
    ApplyMatrixLV(&mat, &v, &v);
    D_803A6510[6] = 0;
    D_803A6510[7] = 0;
    D_803A6530[9] = (u16)mid2.vx + (u16)v.vx;
    D_803A6530[10] = (u16)mid2.vy + (u16)v.vy;
    D_803A6530[11] = (u16)mid2.vz + (u16)v.vz;
    D_803A6510[3] = D_803A6530[0];
    D_803A6510[4] = D_803A6530[1];
    D_803A6510[5] = D_803A6530[2];
    D_803A6510[0] = D_803A6530[6];
    D_803A6510[1] = D_803A6530[7];
    D_803A6510[2] = D_803A6530[8];
    camera_look_angles(D_803A6510, cam);
    camera_apply_stage(cam);
}

void camera_look_angles(s32 *p, s32 *q);
void camera_apply_stage(s32 *cam);

/* Blend two camera key-point pairs by the time ratio into D_803A6510, then build the camera */
void cam_keys_blend_update(void)
{
    s32 cam[10];
    s16 t;

    t = sin_table[((D_80243CAC - D_80243BD4) << 10) / D_80243CAC & 0xFFF];
    D_803A6510[3] = D_803A6530[0] + (D_803A6530[3] - D_803A6530[0]) * t / 4096;
    D_803A6510[4] = D_803A6530[1] + (D_803A6530[4] - D_803A6530[1]) * t / 4096;
    D_803A6510[5] = D_803A6530[2] + (D_803A6530[5] - D_803A6530[2]) * t / 4096;
    D_803A6510[0] = D_803A6530[6] + (D_803A6530[9] - D_803A6530[6]) * t / 4096;
    D_803A6510[1] = D_803A6530[7] + (D_803A6530[10] - D_803A6530[7]) * t / 4096;
    D_803A6510[2] = D_803A6530[8] + (D_803A6530[11] - D_803A6530[8]) * t / 4096;
    D_803A6510[6] = 0;
    D_803A6510[7] = 0;
    camera_look_angles(D_803A6510, cam);
    camera_apply_stage(cam);
}

void cam_blend_duration_set(s32 arg0, s32 arg1, s32 arg2)
{
    D_80243CA8 = -1;
    D_80243CAC = arg2;
}

s32 fighter_move_key_value_get(Player *arg0, s32 arg1)
{
    u32 base;
    KeyList *temp_v0;
    s32 temp_a0;
    s32 var_a2;
    KeyPair *var_v1;

    base = (u32)D_8019FE50;
    temp_v0 = (KeyList *)((port_table_base(arg0->table) << 3) + base);
    temp_a0 = temp_v0->count;
    var_v1 = temp_v0->pairs;
    var_a2 = 0;
    if (temp_a0 > 0) {
loop_1:
        var_a2 += 1;
        if (var_v1->key == arg1) {
            return var_v1->value;
        }
        var_v1++;
        if (var_a2 < temp_a0) {
            goto loop_1;
        }
    }
    return 1;
}

/* Advances the sprite's animation counter (0x48/0x4C of arg0) and shifts its table by 0x14 halfwords, according to
   the flags 0x4000/0x8000 and the value at 0x160 */
void sprite_slot_update(Player *arg0)
{
    u8 *t2;
    u8 *q;
    s32 *base;
    u32 tb;
    s32 idx;
    s32 off;
    s32 flags;
    s32 j;
    s32 cnt;
    s16 t0v;

    tb = (u32)char_select;
    base = (s32 *)(arg0->slot * 4 + tb);
    idx = base[8];
    off = idx * 0x28 + 0x50;
    t2 = (u8 *)arg0 + off;
    if (D_802435DC == 0) {
        flags = AS(s32, arg0->move_rec->flags);
        if (flags & 0x4000) {
            FIELD((u8 *)arg0 + (idx << 1), u16, 0x48) += 1;
        } else if (flags & 0x8000) {
            FIELD((u8 *)arg0 + (idx << 1), u16, 0x48) += 2;
        }
        j = 0x13;
        if (arg0->move_rec->active_start != 0) {
            q = t2 + 0x26;
            do {
                j -= 1;
                FIELD(q, u16, 0) = FIELD(q, u16, -2);
                q -= 2;
            } while (j > 0);
            j = 1;
            cnt = 0;
            t0v = AS(u16, arg0->next_move_no);
            FIELD(t2, u16, 0) = AS(u16, arg0->next_move_no);
            do {
                if (t0v == FIELD(t2, s16, j * 2)) {
                    cnt += 1;
                }
                j += 1;
            } while (j < 0x14);
            if (cnt >= 2) {
                FIELD((u8 *)arg0 + (idx << 1), u16, 0x4C) += 1;
            }
        }
    }
}

extern s32 Flags_8017AFDC[] ALIAS("D_802434B0");

#define FLG_8017AFDC(n) (*(s32 *)(((n) << 2) + (u32)Flags_8017AFDC))
/* Flags[n] = 0 */
#define CLR_8017AFDC(n) { s32 idx_; idx_ = (n) << 2; *(s32 *)(idx_ + (u32)Flags_8017AFDC) = 0; }
/* Compares two objects (position +0x46), takes the more advanced one, tests its 4 points against the corridor
   D_8002A47C; D_802434B0[slot] = 1 and signal 0x1001 on a hit */
void namco_io_pair_hit_check(Player *a, Player *b)
{
    s32 pa;
    s32 pb;
    s32 sum;
    s32 slot;
    s32 t5;
    s32 t7;
    s32 t1;
    s32 t9;
    s32 dist;
    s32 flag;
    s32 span;
    s32 q;
    Player *hi;
    s32 *tab;
    s32 *row1;
    s32 *row2;
    s32 *rowb;
    u32 lb;
    s32 *p;

    pa = a->round_wins;
    pb = b->round_wins;
    hi = (pb < pa) ? a : b;
    tab = (s32 *)char_select;
    slot = hi->slot;
    t5 = tab[slot + 8];
    t7 = tab[slot + 10];
    t1 = *(s32 *)((slot * 8 + t5 * 4) + (u32)tab);
    t9 = *(s32 *)((slot * 8 + t7 * 4) + (u32)tab);
    sum = pa + pb;
    if (sum < 0) {
        sum = 0;
    } else if (sum >= 10) {
        sum = 9;
    }
    dist = ((s32 *)D_8019FF60)[sum];

    if (a->round_wins == b->round_wins) {
        return;
    }
    if ((u32)(AS(u16, hi->unk_3E6) - 1) >= 2) {
        return;
    }
    if (D_802FE23A[0] != 2) {
        return;
    }
    if (D_80243520 != 0) {
        return;
    }

    p = &FLG_8017AFDC(slot);
    if (*p == 0) {
        flag = 0;
        lb = (u32)D_8002A47C;
        row1 = (s32 *)((D_80243530[0] * 4 + t1 * 40) + lb);
        if (!(*(s16 *)((u32)hi + (t5 << 1) + 0x48) < (row1[0] * sum * dist) / 4096)) {
            flag |= 1;
        }
        row2 = (s32 *)((D_80243530[0] * 4 + t9 * 40) + lb);
        if (!(*(s16 *)((u32)hi + (t7 << 1) + 0x48) < (row2[0] * sum * dist) / 4096)) {
            flag |= 1;
        }
        if (!(*(s16 *)((u32)hi + (t5 << 1) + 0x4C) < (row1[5] * sum * dist) / 4096)) {
            flag |= 1;
        }
        if (!(*(s16 *)((u32)hi + (t7 << 1) + 0x4C) < (row2[5] * sum * dist) / 4096)) {
            flag |= 1;
        }
        if (flag) {
            *p = 1;
            sound_entry_play(0x1001);
        } else {
            CLR_8017AFDC(slot);
        }
    } else {
        flag = 0;
        switch (D_80243530[0]) {
        case 0:
            span = 0x870;
            break;
        case 1:
            span = 0xB04;
            break;
        case 2:
            span = 0x10A4;
            break;
        case 3:
            span = 0x1608;
            break;
        case 4:
            span = 0x1B30;
            break;
        }
        {
            u32 lb2 = (u32)D_8002A47C;

            rowb = (s32 *)((D_80243530[0] * 4 + t1 * 40) + lb2);
        }
        q = rowb[0] * sum * 6 / 10;
        q = q * (span - D_802434E0) / span;
        if (!(*(s16 *)((u32)hi + (t5 << 1) + 0x48) < q)) {
            flag |= 1;
        }
        if (!(*(s16 *)((u32)hi + (t7 << 1) + 0x48) < q)) {
            flag |= 1;
        }
        q = rowb[5] * sum * 6 / 10;
        q = q * (span - D_802434E0) / span;
        if (!(*(s16 *)((u32)hi + (t5 << 1) + 0x4C) < q)) {
            flag |= 1;
        }
        if (!(*(s16 *)((u32)hi + (t7 << 1) + 0x4C) < q)) {
            flag |= 1;
        }
        if (flag) {
            FLG_8017AFDC(slot) = 1;
            sound_entry_play(0x1001);
        } else {
            CLR_8017AFDC(slot);
        }
    }
}

/* Characters: functions 8010BC88-8010D6D8 of the arcade program. */
#include "common.h"

typedef struct {
    u16 a;
    u16 b;
    u16 c;
    u8 pad[0x0A];
    u8 d;
    u8 e;
    u8 pad2[2];
} Rec14;

void head_aim_init(void)
{
    s32 i;

    i = 0;
    do {
        ((Rec14 *)head_aims_maybe)[i].a = 0;
        ((Rec14 *)head_aims_maybe)[i].b = 0x38E;
        ((Rec14 *)head_aims_maybe)[i].c = 0;
        ((Rec14 *)head_aims_maybe)[i].d = 0;
        ((Rec14 *)head_aims_maybe)[i].e = 1;
        i++;
    } while (i < 2);
}

u32 isqrt(u32 n);
void SetColorMatrix(s16 *m);
void SetBackColor(u32 r, u32 g, u32 b);

void stage_lights_apply(LightRec *a, StageLight *b)
{
    s32 *q1;
    s32 *q2;
    s32 lo;
    s32 d;
    s32 e;
    s32 f;
    u32 c;

    lo = a[0].v[0] * a[0].v[0];

    a[1].v[0] = 0;
    a[1].v[1] = 0;
    a[1].v[2] = 0;
    a[1].c[0] = 0;
    a[1].c[1] = 0;
    a[1].c[2] = 0;
    a[2].v[0] = 0;
    a[2].v[2] = 0;
    a[2].v[1] = -100;
    a[2].c[0] = b->light_r >> 1;
    a[2].c[1] = b->light_g >> 1;
    a[2].c[2] = b->light_b >> 1;

    d = (s32)isqrt(lo + a[0].v[1] * a[0].v[1]
                           + a[0].v[2] * a[0].v[2]);
    if (d != 0) {
        a[0].v[0] = (a[0].v[0] << 12) / d;
        a[0].v[1] = (a[0].v[1] << 12) / d;
        a[0].v[2] = (a[0].v[2] << 12) / d;
    }

    q1 = a[1].v;
    e = (s32)isqrt(a[1].v[0] * a[1].v[0]
                           + q1[1] * q1[1] + q1[2] * q1[2]);
    if (e != 0) {
        a[1].v[0] = (a[1].v[0] << 12) / e;
        q1[1] = (q1[1] << 12) / e;
        q1[2] = (q1[2] << 12) / e;
    }

    q2 = a[2].v;
    f = (s32)isqrt(a[2].v[0] * a[2].v[0]
                           + q2[1] * q2[1] + q2[2] * q2[2]);
    if (f != 0) {
        a[2].v[0] = (a[2].v[0] << 12) / f;
        q2[1] = (q2[1] << 12) / f;
        q2[2] = (q2[2] << 12) / f;
    }

    light_matrix[0] = -(u16)a[0].v[0];
    light_matrix[1] = -(u16)a[0].v[1];
    light_matrix[2] = -(u16)a[0].v[2];
    light_matrix[3] = -(u16)a[1].v[0];
    light_matrix[4] = -(u16)a[1].v[1];
    light_matrix[5] = -(u16)a[1].v[2];
    light_matrix[6] = -(u16)a[2].v[0];
    light_matrix[7] = -(u16)a[2].v[1];
    light_matrix[8] = -(u16)a[2].v[2];

    color_matrix[0] = a[0].c[0] << 4;
    color_matrix[1] = a[1].c[0] << 4;
    color_matrix[2] = a[2].c[0] << 4;
    color_matrix[3] = a[0].c[1] << 4;
    color_matrix[4] = a[1].c[1] << 4;
    color_matrix[5] = a[2].c[1] << 4;
    color_matrix[6] = a[0].c[2] << 4;
    color_matrix[7] = a[1].c[2] << 4;
    color_matrix[8] = a[2].c[2] << 4;
    SetColorMatrix(color_matrix);

    c = b->back_color >> 4;
    SetBackColor(c, c, c);
}

void stage_lights_apply(LightRec *, StageLight *);

void stage_light_record_apply(s32 arg0)
{
    LightRec t[3];
    StageLight *r;

    r = &stage_light_table_1_maybe[arg0];
    t[0].v[0] = (sin_table[((r->light_yaw - 0x800) & 0xFFF) + 0x400] *
           sin_table[(r->light_pitch & 0xFFF) + 0x400]) / 4096;
    t[0].v[1] = sin_table[r->light_pitch & 0xFFF];
    t[0].v[2] = (sin_table[(r->light_yaw - 0x800) & 0xFFF] *
           sin_table[(r->light_pitch & 0xFFF) + 0x400]) / 4096;
    t[0].c[0] = r->light_r;
    t[0].c[1] = r->light_g;
    t[0].c[2] = r->light_b;
    stage_lights_apply(t, r);
}

void stage_lights_apply(LightRec *, StageLight *);

void stage_light_yaw_apply(s32 arg0, s16 arg1)
{
    LightRec t[3];
    StageLight *r;

    r = &stage_light_table_1_maybe[arg0];
    t[0].v[0] = (sin_table[(((s32)arg1 - 0x800) & 0xFFF) + 0x400] *
           sin_table[(r->light_pitch & 0xFFF) + 0x400]) / 4096;
    t[0].v[1] = sin_table[r->light_pitch & 0xFFF];
    t[0].v[2] = (sin_table[((arg1 - 0x800) & 0xFFF)] *
           sin_table[(r->light_pitch & 0xFFF) + 0x400]) / 4096;
    t[0].c[0] = r->light_r;
    t[0].c[1] = r->light_g;
    t[0].c[2] = r->light_b;
    stage_lights_apply(t, r);
}

u32 isqrt(u32 n);
void SetColorMatrix(s16 *m);
void SetBackColor(u32 r, u32 g, u32 b);

void stage_lights_set(s32 arg0)
{
    LightRec t[3];
    StageLight *r;
    s32 *v;
    s32 n0;
    s32 n;
    u32 c;

    r = &stage_light_table_1_maybe[arg0];

    t[0].v[0] = (sin_table[((r->light_yaw - 0x800) & 0xFFF) + 0x400] *
                 sin_table[(r->light_pitch & 0xFFF) + 0x400]) / 4096;
    t[0].v[1] = sin_table[r->light_pitch & 0xFFF];
    t[0].v[2] = (sin_table[(r->light_yaw - 0x800) & 0xFFF] *
                 sin_table[(r->light_pitch & 0xFFF) + 0x400]) / 4096;
    t[0].c[0] = r->light_r;
    t[0].c[1] = r->light_g;
    t[0].c[2] = r->light_b;

    r = &stage_light_table_1_maybe[arg0 + 1];

    t[1].v[0] = (sin_table[((r->light_yaw - 0x800) & 0xFFF) + 0x400] *
                 sin_table[(r->light_pitch & 0xFFF) + 0x400]) / 4096;
    t[1].v[1] = sin_table[r->light_pitch & 0xFFF];
    t[1].v[2] = (sin_table[(r->light_yaw - 0x800) & 0xFFF] *
                 sin_table[(r->light_pitch & 0xFFF) + 0x400]) / 4096;
    t[1].c[0] = r->light_r;
    t[1].c[1] = r->light_g;
    t[1].c[2] = r->light_b;

    t[2].v[0] = 0;
    t[2].v[1] = 0;
    t[2].v[2] = 0;
    t[2].c[0] = 0;
    t[2].c[1] = 0;
    t[2].c[2] = 0;

    v = t[0].v;
    n0 = isqrt(t[0].v[0] * t[0].v[0] + v[1] * v[1] + v[2] * v[2]);
    if (n0 != 0) {
        t[0].v[0] = (t[0].v[0] << 12) / n0;
        v[1] = (v[1] << 12) / n0;
        v[2] = (v[2] << 12) / n0;
    }

    n = isqrt(t[1].v[0] * t[1].v[0] + t[1].v[1] * t[1].v[1] + t[1].v[2] * t[1].v[2]);
    if (n != 0) {
        t[1].v[0] = (t[1].v[0] << 12) / n;
        t[1].v[1] = (t[1].v[1] << 12) / n;
        t[1].v[2] = (t[1].v[2] << 12) / n;
    }

    n = isqrt(t[2].v[0] * t[2].v[0] + t[2].v[1] * t[2].v[1] + t[2].v[2] * t[2].v[2]);
    if (n != 0) {
        t[2].v[0] = (t[2].v[0] << 12) / n;
        t[2].v[1] = (t[2].v[1] << 12) / n;
        t[2].v[2] = (t[2].v[2] << 12) / n;
    }

    light_matrix[0] = -(u16)t[0].v[0];
    light_matrix[1] = -(u16)t[0].v[1];
    light_matrix[2] = -(u16)t[0].v[2];
    light_matrix[3] = -(u16)t[1].v[0];
    light_matrix[4] = -(u16)t[1].v[1];
    light_matrix[5] = -(u16)t[1].v[2];
    light_matrix[6] = -(u16)t[2].v[0];
    light_matrix[7] = -(u16)t[2].v[1];
    light_matrix[8] = -(u16)t[2].v[2];

    color_matrix[0] = t[0].c[0] << 4;
    color_matrix[1] = t[1].c[0] << 4;
    color_matrix[2] = t[2].c[0] << 4;
    color_matrix[3] = t[0].c[1] << 4;
    color_matrix[4] = t[1].c[1] << 4;
    color_matrix[5] = t[2].c[1] << 4;
    color_matrix[6] = t[0].c[2] << 4;
    color_matrix[7] = t[1].c[2] << 4;
    color_matrix[8] = t[2].c[2] << 4;

    SetColorMatrix(color_matrix);
    c = r->back_color >> 4;
    SetBackColor(c, c, c);
}

void shadow_matrix_init(s32 a0);
void stage_lights_set(s32 arg0);
void pose_text_8010C9E8(char *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5) ALIAS("debug_printf_stub");

/* Pose editor of the debug menu: toggles the edited slot on a button, nudges its two u16 coordinates with the pad,
   prints them. */
void debug_print_pose(void)
{
    StageLight *ent;

    if (*(s32 *)pad_pressed & 0x10) {
        D_80242EF8 ^= 1;
    }
    ent = &D_801942FC[D_80242EF8];
    if (D_80243538 & 0x2000) {
        ent->light_pitch -= 0x20;
    }
    if (D_80243538 & 0x1000) {
        ent->light_pitch += 0x20;
    }
    if (D_80243538 & 0x400) {
        ent->light_yaw -= 0x20;
    }
    if (D_80243538 & 0x800) {
        ent->light_yaw += 0x20;
    }
    if (D_80242EF8 == 0) {
        pose_text_8010C9E8(D_80011054, 1, 2, 0x19, ent->light_yaw, ent->light_pitch);
    } else {
        pose_text_8010C9E8(D_80011070, 1, 0x14, 0x19, ent->light_yaw, ent->light_pitch);
    }
    shadow_matrix_init(0x10);
    stage_lights_set(0x10);
}

s32 isqrt_lzcs(s32, void *, s32, s32);

void hit_light_fade(s32 *p)
{
    s32 v[3];
    s32 d, k, a, b, c;

    if (hit_light_timer > 0) {
        v[0] = p[0] - hit_light_pos[0];
        v[1] = p[1] - hit_light_pos[1];
        v[2] = p[2] - hit_light_pos[2];
        d = isqrt_lzcs(v[0] * v[0] + v[1] * v[1] + v[2] * v[2], p, v[1] * v[1], v[0] * v[0]);
        if (d != 0) {
            k = ((0x04000000 / d) * hit_light_timer) / 48;
            a = v[0] * k;
            if (a < 0)
                a += 0x3FFF;
            b = v[1] * k;
            v[0] = a >> 14;
            if (b < 0)
                b += 0x3FFF;
            c = v[2] * k;
            v[1] = b >> 14;
            if (c < 0)
                c += 0x3FFF;
            v[2] = c >> 14;
        }
        light_matrix[3] = -(u16)v[0];
        light_matrix[4] = -(u16)v[1];
        light_matrix[5] = -(u16)v[2];
    }
}

void SetBackColor(u32, u32, u32);

void fighter_back_color_set(Player *p, s32 n)
{
    StageLight *b0;
    StageLight *q;
    s32 t;
    s32 r;
    s32 g;
    s32 b;
    s32 c;
    s32 v;
    s32 s;

    b0 = D_80194164;
    n++;
    q = b0 + n;
    c = q->back_color;
    if (((u8 *)&back_flash_by_player_maybe)[p->slot] != 0) {
        v = ((u8 *)&back_flash_by_player_maybe)[p->slot];
        s = (0x11 - v) << 8;
        t = ((0x2000 - c) * s) / 4096 + c;
        if (v & 1) {
            r = t >> 4;
            g = r;
            b = r;
        } else {
            r = t >> 4;
            g = r;
            b = (u32)c >> 4;
        }
        SetBackColor(r, g, b);
        ((u8 *)&back_flash_by_player_maybe)[p->slot] += 1;
        if (((u8 *)&back_flash_by_player_maybe)[p->slot] >= 0x11)
            ((u8 *)&back_flash_by_player_maybe)[p->slot] = 0;
    } else {
        r = c >> 4;
        SetBackColor(r, r, r);
    }
}

void stage_base_color_set(s32 n)
{
    StageLight *p;
    p = &stage_light_table_1_maybe[n];
    D_802436A8[0] = p->unk_004;
}

s16 *light_matrix_get(void)
{
    return (s16 *)light_matrix;
}

void stage_dir_angles_get(s32 n, s32 *a, s32 *b)
{
    StageLight *p;
    p = &stage_light_table_1_maybe[n];
    *a = p->dir_angle_a;
    *b = p->dir_angle_b;
}

s32 stage_base_color_get(s32 n)
{
    StageLight *b;
    StageLight *p;

    b = D_80194164;
    n++;
    p = b + n;
    return p->unk_004;
}

s32 stage_shadow_color_get(s32 n)
{
    StageLight *b;
    StageLight *p;

    b = D_80194164;
    n++;
    p = b + n;
    return p->unk_010;
}

void hit_light_clear(void)
{
    hit_light_timer = 0;
    light_matrix[5] = 0;
    light_matrix[4] = 0;
    light_matrix[3] = 0;
}

void SetColorMatrix(s16 *);

void hit_light_set(s32 *a0, u8 *a1)
{
    hit_light_pos[0] = a0[0];
    hit_light_pos[1] = a0[1];
    hit_light_pos[2] = a0[2];
    color_matrix[1] = a1[0] << 4;
    color_matrix[4] = a1[1] << 4;
    color_matrix[7] = a1[2] << 4;
    SetColorMatrix(color_matrix);
    hit_light_timer = 0x30;
}

void hit_light_tick(void)
{
    s32 v;

    v = hit_light_timer;
    if (v > 0) {
        v--;
        hit_light_timer = v;
        if (v <= 0) {
            light_matrix[5] = 0;
            light_matrix[4] = 0;
            light_matrix[3] = 0;
        }
    }
}

void back_flash_clear_maybe(void) {
    *D_802436A5 = 0;
    back_flash_by_player_maybe = 0;
}

void func_8010CF44(void)
{
}

void SetBackColor(u32, u32, u32);

void stage_light_back_color_set(s32 arg0)
{
    StageLight *r;
    u32 c;

    r = &stage_light_table_1_maybe[arg0];
    c = (u32)r->back_color >> 4;
    SetBackColor(c, c, c);
    D_802436A8[0] = r->unk_004;
}

void SetBackColor(u32, u32, u32);

void back_color_uniform_set(u16 a)
{
    SetBackColor(a, a, a);
}

void stage_light_angles_get(s32 arg0, u16 *arg1, u16 *arg2) {
    StageLight *temp_v1;

    temp_v1 = &stage_light_table_1_maybe[arg0];
    *arg1 = temp_v1->light_yaw;
    *arg2 = temp_v1->light_pitch;
}

void stage_light_angles_set(s32 arg0, s16 arg1, s16 arg2) {
    StageLight *temp_v1;

    temp_v1 = &stage_light_table_1_maybe[arg0];
    AS(s16, temp_v1->light_yaw) = arg1;
    AS(s16, temp_v1->light_pitch) = arg2;
    AS(s16, temp_v1->dir_angle_a) = arg1;
    AS(s16, temp_v1->dir_angle_b) = arg2;
}

void SetBackColor(u32 r, u32 g, u32 b);

/* Sets the background colour from the table D_8001108C: the entry is chosen by the low 5 bits of
   D_802431E0, four bytes per entry (r, g, b). */
void back_color_from_table(void)
{
    u8 *c;

    c = D_8001108C + (D_802431E0 & 0x1F) * 4;
    SetBackColor(c[0], c[1], c[2]);
}

void SetBackColor(u32, u32, u32);

void back_color_black_set(void)
{
    SetBackColor(0, 0, 0);
}

void SetBackColor(u32, u32, u32);

void back_color_fade_blue(s16 arg0, s16 arg1)
{
    s32 i;
    s32 t;
    s32 r;
    s32 g;

    i = stage_id;
    i++;
    t = D_80194164[i].back_color >> 4;
    r = ((-t * arg0) / arg1 + t) & 0xFF;
    g = (((0xFF - t) * arg0) / arg1 + t) & 0xFF;
    SetBackColor(r, r, g);
}

void SetBackColor(u32, u32, u32);

void back_color_fade_magenta(s16 arg0, s16 arg1)
{
    s32 t;
    s32 g;
    s32 rr;
    s32 i;
    StageLight *r;
    StageLight *p;

    r = D_80194164;
    i = stage_id + 1;
    p = r + i;
    t = p->back_color >> 4;
    g = ((((-t) * arg0) / arg1) + t) & 0xFF;
    rr = ((((0xFF - t) * arg0) / arg1) + t) & 0xFF;
    SetBackColor(rr, g, rr);
}

void SetBackColor(u32, u32, u32);

void back_color_fade_white(s16 arg0, s16 arg1)
{
    s32 v;
    s32 t;
    s32 r;

    v = stage_id + 1;
    t = D_80194164[v].back_color >> 4;
    r = (((0xFF - t) * arg0) / arg1 + t) & 0xFF;
    SetBackColor(r, r, r);
}

void SetBackColor(u32, u32, u32);

void back_color_fade_white_raw(s16 arg0, s16 arg1)
{
    u8 *base;
    u8 *r;
    u32 t;
    s32 v;

    base = (u8 *)D_80194164;
    r = base + (stage_id + 1) * 24;
    t = ((StageLight *)r)->back_color >> 4;
    v = ((s32)((0xFF - t) * arg0) / arg1) + t;
    v &= 0xFF;
    SetBackColor(v, v, v);
}

void SetBackColor(u32, u32, u32);

void back_color_fade_blue_tab(s16 arg0, s16 arg1)
{
    StageLight *tab;
    s32 i;
    u32 t;
    s32 v;

    i = stage_id + 1;
    tab = D_80194164;
    t = tab[i].back_color >> 4;
    v = (((-(s32)t * arg0) / arg1) + (s32)t) & 0xFF;
    SetBackColor(v, v, ((((s32)(0xFF - t) * arg0) / arg1) + (s32)t) & 0xFF);
}

typedef struct Oct {
    s32 w[8];
} Oct;

void bone_parent_init(s32 a0, Bone *a1)
{
    *(Oct *)((u8 *)a1 + 0x04) = *(Oct *)D_80194344;
    a1->parent = (Bone *)a0;
    a1->unk_00 = 0;
    if ((u32)a0 >= 2) {
        a1->parent->unk_4C = a1;
    }
}

s32 SetRotMatrix();
s32 SetTransMatrix(s32);

void gte_rot_trans_load(s32 arg0) {
    SetRotMatrix();
    SetTransMatrix(arg0);
}

s32 ApplyRotMatrixLV(s32, s32);
s32 MulRotMatrix(void *);
s32 SetRotMatrix();

void mat_compose_in_place(MATRIX *arg0, MATRIX *arg1) {
    s32 temp_a0;

    SetRotMatrix();
    temp_a0 = (s32)arg1->t;
    ApplyRotMatrixLV(temp_a0, temp_a0);
    arg1->t[0] = (s32) (arg1->t[0] + arg0->t[0]);
    arg1->t[1] = (s32) (arg1->t[1] + arg0->t[1]);
    arg1->t[2] = (s32) (arg1->t[2] + arg0->t[2]);
    MulRotMatrix(arg1);
}

#ifdef C_EQUIVALENT
/* Body of func_8010D5B0 and mat_rot_zyx. rx, ry, rz: the three angles (only bits 4..15 of each count: index into the
   sine table, 2 bytes per entry, the cosine 0x800 bytes further); m: 3x3 matrix of s16 stored by rows. Rotation of
   Z, Y then X: the three-factor products go through GPF (sf = 1), the others are mult >> 12. Each mult runs while
   the GTE works. A gte_nop() is a nop of the original, or stands for an instruction of the original that has no
   equivalent in C, so that both take the same time. */
#ifndef MAT_ROT_ZYX
#define MAT_ROT_ZYX(rx, ry, rz, m)                                                                 \
    do {                                                                                          \
        u8 *px, *py, *pz;                                                                         \
        s32 sx, sy, sz, cx, cy, cz;                                                               \
        s32 lo;                                                                                   \
        s32 xcy, xcz, xsz;      /* sx * (cy, cz, sz) */                                           \
        s32 cxcy, cxcz, cxsz;   /* cx * (cy, cz, sz) */                                          \
        s32 ycxcz, ycxsz, yxcz; /* sy * (cx*cz, cx*sz, sx*cz) */                                  \
        s32 p0, p1, p2;                                                                           \
        px = (u8 *)sin_table + (((u32)(rx) >> 3) & 0x1FFE);                                      \
        py = (u8 *)sin_table + (((u32)(ry) >> 3) & 0x1FFE);                                      \
        pz = (u8 *)sin_table + (((u32)(rz) >> 3) & 0x1FFE);                                      \
        sx = *(s16 *)px;                                                                          \
        sy = *(s16 *)py;                                                                          \
        sz = *(s16 *)pz;                                                                          \
        cx = *(s16 *)(px + 0x800);                                                                \
        cy = *(s16 *)(py + 0x800);                                                                \
        cz = *(s16 *)(pz + 0x800);                                                                \
        gte_mtc2(sx, GTE_IR0);                                                                    \
        gte_mtc2(cy, GTE_IR1);                                                                    \
        gte_mtc2(cz, GTE_IR2);                                                                    \
        gte_mtc2(sz, GTE_IR3);                                                                    \
        gte_nop();                                                                                  \
        gte_gpf(1);                                                                               \
        lo = cy * sz;                                                                             \
        (m)[6] = -sy;                                                                             \
        gte_nop();                                                                                \
        gte_nop();                                                                                \
        gte_mfc2(xcy, GTE_IR1);                                                                   \
        gte_mfc2(xcz, GTE_IR2);                                                                   \
        gte_mfc2(xsz, GTE_IR3);                                                                   \
        p0 = lo;                /* cy * sz */                                                     \
        gte_mtc2(cx, GTE_IR0);                                                                    \
        gte_mtc2(cy, GTE_IR1);                                                                    \
        gte_mtc2(cz, GTE_IR2);                                                                    \
        gte_mtc2(sz, GTE_IR3);                                                                    \
        lo = cy * cz;                                                                             \
        gte_gpf(1);                                                                               \
        (m)[3] = p0 >> 12;                                                                        \
        (m)[7] = xcy;                                                                             \
        gte_mfc2(cxcy, GTE_IR1);                                                                  \
        gte_mfc2(cxcz, GTE_IR2);                                                                  \
        gte_mfc2(cxsz, GTE_IR3);                                                                  \
        p1 = lo;                /* cy * cz */                                                     \
        gte_mtc2(sy, GTE_IR0);                                                                    \
        gte_mtc2(cxcz, GTE_IR1);                                                                  \
        gte_mtc2(cxsz, GTE_IR2);                                                                  \
        gte_mtc2(xcz, GTE_IR3);                                                                   \
        lo = xsz * sy;                                                                            \
        gte_gpf(1);                                                                               \
        (m)[0] = p1 >> 12;                                                                        \
        (m)[8] = cxcy;                                                                            \
        gte_mfc2(ycxcz, GTE_IR1);                                                                 \
        gte_mfc2(ycxsz, GTE_IR2);                                                                 \
        gte_mfc2(yxcz, GTE_IR3);                                                                  \
        gte_nop();                                                                                         \
        p2 = lo;                /* sx * sz * sy */                                                \
        (m)[1] = yxcz - cxsz;                                                                     \
        (m)[4] = (p2 >> 12) + cxcz;                                                               \
        (m)[2] = ycxcz + xsz;                                                                     \
        (m)[5] = ycxsz - xcz;                                                                     \
    } while (0)
#endif

/* Rotation matrix m from the three angles of the vector v (s16 at offsets 0, 2, 4; the word at 0 gives x and y). In
   the original, a second entry of mat_rot_zyx: it loads the angles and falls into it. */
void func_8010D5B0(s16 *v, s16 *m)
{
    s16 *mm;
    s32 w, y, z;

    mm = m;
    z = v[2];
    w = *(s32 *)v;
    gte_nop();
    y = w >> 16;
    MAT_ROT_ZYX(w, y, z, mm);
}
#else
INCLUDE_ASM(func_8010D5B0);
#endif

#ifdef C_EQUIVALENT

/* 3x3 rotation matrix of s16 (stored by rows in m) from the three angles x, y, z (4096 << 4 = full turn). Only bits
   4..15 of the angles count, hence u32: func_8010D5B0 passes whole words, with another angle in the high half. */
void mat_rot_zyx(u32 x, u32 y, u32 z, s16 *m)
{
    MAT_ROT_ZYX(x, y, z, m);
}
#else
INCLUDE_ASM(mat_rot_zyx);
#endif

/* Effects: functions 80123794-80125188 of the arcade program. */
#include "common.h"

/* Angle of the vector (x, y) on 0x1000 = 360 degrees, from the one-octant arc tangent table. */
s16 vec_atan2(s32 x, s32 y)
{
    s32 n;

    if (x == 0 && y == 0) {
        return 0;
    }
    if (x >= 0) {
        if (y >= 0) {
            if (x >= y) {
                return atan_table[(y << 10) / x];
            } else {
                return 0x400 - atan_table[(x << 10) / y];
            }
        } else {
            n = -y;
            if (x >= n) {
                return 0x1000 - atan_table[(n << 10) / x];
            } else {
                return atan_table[(x << 10) / n] + 0xC00;
            }
        }
    } else {
        if (y >= 0) {
            x = -x;
            if (x >= y) {
                return 0x800 - atan_table[(y << 10) / x];
            } else {
                return atan_table[(x << 10) / y] + 0x400;
            }
        } else {
            if (-x >= -y) {
                return atan_table[(y << 10) / x] + 0x800;
            } else {
                return 0xC00 - atan_table[(x << 10) / y];
            }
        }
    }
}

/* Signed arc tangent of the 16-bit angle (table atan_table, indexed by |angle/4|). */
s16 atan_table_lookup(s32 arg)
{
    u16 *tab;
    s32 v;
    s32 idx;
    s32 q;
    s32 t;
    s32 off;

    v = (s16)arg;
    idx = v;
    tab = (u16 *)atan_table;
    if (v < 0) {
        idx = v + 3;
    }
    q = idx >> 2;
    if (q < 0) {
        q = -q;
    }
    off = q << 1;
    t = *(u16 *)((u32)tab + off);
    if ((s16)arg < 0) {
        t = -t;
    }
    return (s16)t;
}

s16 vec_atan2(s32 x, s32 y);

/* Takes |x|, |y| (signs kept), brings them under 0x1FFFFF by shifts, then calls vec_atan2 with the signs restored. */
s16 scaled_hypot_or_angle_pair(s32 arg0, s32 arg1)
{
    s32 x;
    s32 y;
    s32 sx;
    s32 sy;

    sx = arg0;
    sy = arg1;
    x = sx;
    if (x < 0) {
        x = -x;
    }
    y = sy;
    if (y < 0) {
        y = -y;
    }
    while (x > 0x1FFFFF || y > 0x1FFFFF) {
        x = x >> 1;
        y = y >> 1;
    }
    if (sx < 0) {
        x = -x;
    }
    if (sy < 0) {
        y = -y;
    }
    return (s16)vec_atan2(x, y);
}

/* Writes D_802F3A10: words 0-2, a point around the fighter at a random angle from the LCG lcg_seed (minus yaw / 16)
   and a radius from D_802434B8; words 3-5, the point above the fighter; then zero. */
void fx_scatter_points(Player *p)
{
    s32 *out;
    s32 seed;
    s32 rnd;
    s32 ang;
    s32 radius;
    s32 sx;
    s32 sy;
    s32 yaw;
    s16 *tab;
    s32 idx;
    s32 c1;
    s32 c2;
    s32 t;

    yaw = p->rot;
    lcg_seed = (lcg_seed + 1) * 69069;
    seed = lcg_seed;
    rnd = ((((u32)seed >> 16) * 1025) >> 16) + 0x200;
    if (yaw < 0) {
        yaw += 0xF;
    }
    t = rnd - (yaw >> 4);
    tab = sin_table;
    ang = t & 0xFFF;
    idx = ang + 0x400;
    c1 = tab[idx];
    radius = (D_802434B8 * 4100) / 955 + 0x2D0;
    c2 = tab[ang];
    out = D_802F3A10;
    sx = radius * c1;
    if (sx < 0) {
        sx += 0xFFF;
    }
    sy = radius * c2;
    out[0] = p->cur[0] + (sx >> 12);
    out[1] = -0x2BC;
    if (sy < 0) {
        sy += 0xFFF;
    }
    out[2] = p->cur[2] + (sy >> 12);
    out[3] = p->cur[0];
    out[4] = -0x591;
    out[5] = p->cur[2];
    out[6] = 0;
    out[7] = 0;
}

s32 isqrt_lzcs(s32);
void camera_look_angles(s32 *p, s32 *q);
extern s32 D_802F3A10[];
extern s32 D_802434B8;

/* Moves the camera towards its target (point D_802F3A10) according to the distance, then clamps the angle and
   applies it. */
void cam_track_target(Player *cam)
{
    s32 *s;
    s32 *p;
    s32 dx;
    s32 dz;
    s32 dist;
    s32 angle;
    s32 sign;
    s32 tmp[10];

    s = D_802F3A10;
    dx = s[3] - s[0];
    dz = s[5] - s[2];
    dist = isqrt_lzcs(dx * dx + dz * dz);
    if (dist - (D_802434B8 * 4100) / 955 > 0) {
        s[0] += (6 * dx) / dist;
        s[2] += (6 * dz) / dist;
    }
    s[3] += (6 * (cam->cur[0] - s[3])) / 128;
    s[4] += (6 * (cam->bones[2].world.t[1] - s[4])) / 128;
    p = s;
    p[5] = s[5] + (6 * (cam->cur[2] - s[5])) / 128;
    camera_look_angles(p, tmp);
    angle = tmp[0] & 0xFFF;
    if (tmp[0] & 0x800) {
        angle -= 0x1000;
    }
    tmp[0] = angle;
    sign = angle;
    if (sign > 0) {
        sign = 0;
    }
    tmp[0] = sign;
    camera_apply_stage(tmp);
}

s32 camera_apply_stage(u8 *);

/* Fills a block of 8 words (0x400, 0x800 - rot / 16, 0, two words not set, x of the fighter, -(D_802434B8 * 8000 /
   955), z of the fighter) and calls camera_apply_stage. */
void build_timing_block_and_call(Player *p)
{
    s32 buf[10];
    s32 v;
    s32 a5;

    a5 = p->rot;
    if (a5 < 0) {
        a5 += 0xF;
    }
    v = D_802434B8 * 8000;
    buf[2] = 0;
    buf[1] = 0x800 - (a5 >> 4);
    buf[0] = 0x400;
    buf[5] = p->cur[0];
    buf[6] = -(v / 955);
    buf[7] = p->cur[2];
    camera_apply_stage((u8 *)buf);
}

void cam_init_pair();
s32 camera_fighter_follow_scaled_update(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
s32 camera_scaled_step(s32 a0, s32 a1, s32 a2, s32 a3);

extern u16 D_80243814_t_80123F48[2] ALIAS("D_80243814");

static inline u32 fx_rand_80123F48(void)
{
    lcg_seed = (lcg_seed + 1) * 0x10DCD;
    return (u32)lcg_seed >> 16;
}

/* 4-state machine (D_80243812): open at 0x177 (camera_scaled_step), wait D_80243814 frames, start a swirl from a
   random angle (camera_fighter_follow_scaled_update), then keep it turning. */
void cam_mode0_step_maybe(s32 arg0, s32 arg1)
{
    u32 angle;
    s16 step;
    u16 temp;
    u16 timer;
    u16 next;

    switch ((s16)D_80243812) {
    case 0:
        cam_init_pair(arg0, arg1);
        D_80243818 = 0x177;
        camera_scaled_step(arg0, arg1, 0x177, 1);
        D_80243814_t_80123F48[0] = 0x258;
        next = D_80243812 + 1;
        D_80243812 = next;
        return;
    case 1:
        camera_scaled_step(arg0, arg1, D_80243818, 0);
        timer = D_80243814_t_80123F48[0] - 1;
        D_80243814_t_80123F48[0] = timer;
        if ((timer << 0x10) <= 0) {
            next = D_80243812 + 1;
            D_80243812 = next;
        }
        return;
    case 2:
        D_80243818 = -0x38;
        angle = (fx_rand_80123F48() * 0x1001) >> 16;
        D_80243814[1] = angle;
        step = 1;
        if (fx_rand_80123F48() <= 0x7FFF) {
            step = -1;
        }
        D_8024381A[0] = step;
        camera_fighter_follow_scaled_update(arg0, arg1, (s16)angle, -0x38, 1);
        D_80243814_t_80123F48[0] = 0x258;
        next = D_80243812 + 1;
        D_80243812 = next;
        return;
    case 3:
        temp = D_80243814[1] + D_8024381A[0];
        D_80243814[1] = temp;
        camera_fighter_follow_scaled_update(arg0, arg1, (s16)temp, D_80243818, 0);
        break;
    }
}

s32 camera_fighter_follow_scaled_update(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
s32 camera_scaled_step(s32 a0, s32 a1, s32 a2, s32 a3);

extern u16 D_80243814_t_80124120[2] ALIAS("D_80243814");

static inline u32 fx_rand_80124120(void)
{
    lcg_seed = (lcg_seed + 1) * 0x10DCD;
    return (u32)lcg_seed >> 16;
}

/* 4-state machine (D_80243812): swirl from a random angle at 0x238 for D_80243814 frames
   (camera_fighter_follow_scaled_update), then close (camera_scaled_step), then hold. */
void cam_mode2_step_maybe(s32 arg0, s32 arg1)
{
    u32 angle;
    s16 step;
    u16 temp;
    u16 timer;
    u16 next;

    switch ((s16)D_80243812) {
    case 0:
        D_80243818 = 0x238;
        angle = (fx_rand_80124120() * 0x1001) >> 16;
        D_80243814[1] = angle;
        step = 2;
        if (fx_rand_80124120() <= 0x7FFF) {
            step = -2;
        }
        D_8024381A[0] = step;
        camera_fighter_follow_scaled_update(arg0, arg1, angle, 0x238, 1);
        D_80243814_t_80124120[0] = 0x258;
        next = D_80243812 + 1;
        D_80243812 = next;
        return;
    case 1:
        temp = D_80243814[1] + D_8024381A[0];
        D_80243814[1] = temp;
        camera_fighter_follow_scaled_update(arg0, arg1, (s16)temp, D_80243818, 0);
        timer = D_80243814_t_80124120[0] - 1;
        D_80243814_t_80124120[0] = timer;
        if ((timer << 0x10) <= 0) {
            next = D_80243812 + 1;
            D_80243812 = next;
        }
        return;
    case 2:
        D_80243818 = 0;
        camera_scaled_step(arg0, arg1, 0, 1);
        D_80243814_t_80124120[0] = 0x258;
        next = D_80243812 + 1;
        D_80243812 = next;
        return;
    case 3:
        camera_scaled_step(arg0, arg1, D_80243818, 0);
        break;
    }
}

void cam_init_pair();
s32 camera_scaled_step(s32 a0, s32 a1, s32 a2, s32 a3);
void camera_point_rotate_init_maybe(s16 arg0, Player *arg1, s32 arg2);
void camera_angle_step(void *arg0, s32 arg1);

/* 4-state machine (D_80243812): open at 0x200, sine fade over 600 frames (D_80243814), then
   camera_point_rotate_init_maybe, then camera_angle_step. */
void fx_fade_state_step(void *arg0, s32 arg1)
{
    s16 next_state;
    s32 sine_scaled;
    u16 timer;
    u16 next;

    switch ((s16)D_80243812) {
    case 0:
        cam_init_pair(arg0, arg1);
        D_80243818 = 0x200;
        camera_scaled_step((s32)arg0, arg1, 0x200, 1);
        *(s16 *)D_80243814 = 0x258;
        next = D_80243812 + 1;
        D_80243812 = next;
        return;
    case 1:
        sine_scaled = sin_table[(((s16)*(u16 *)D_80243814 << 0xB) / 600) & 0xFFF] * 0x88;
        if (sine_scaled < 0) {
            sine_scaled += 0xFFF;
        }
        next_state = 0x200 - (sine_scaled >> 0xC);
        D_80243818 = next_state;
        camera_scaled_step((s32)arg0, arg1, next_state, 0);
        timer = *(u16 *)D_80243814 - 1;
        *(u16 *)D_80243814 = timer;
        if ((timer << 0x10) <= 0) {
            next = D_80243812 + 1;
            D_80243812 = next;
        }
        return;
    case 2:
        camera_point_rotate_init_maybe(0, arg0, arg1);
        *(s16 *)D_80243814 = 0x258;
        next = D_80243812 + 1;
        D_80243812 = next;
        return;
    case 3:
        camera_angle_step(arg0, arg1);
        break;
    }
}

void camera_track_step_mode0_scratch(u32 a0, u16 *a1);
void camera_point_rotate_init_maybe(s16 arg0, Player *arg1, s32 arg2);
void cam_mode0_step_maybe();
void cam_init_pair();
void camera_angle_step(void *, s32);
void cam_mode2_step_maybe();
void fx_fade_state_step();

void cam_mode_step_maybe(s32 arg0, s32 arg1)
{
    s32 v1;
    u16 v0;

    switch (D_80243810) {
    case 0:
        cam_mode0_step_maybe(arg0, arg1);
        break;
    case 1:
        v1 = *(s16 *)&D_80243812;
        switch (v1) {
        case 0:
            cam_init_pair(arg0, arg1);
            goto common;
        case 1:
            camera_track_step_mode0_scratch(arg0, arg1);
            v0 = D_80243814[0] - 1;
            D_80243814[0] = v0;
            if ((s16)v0 > 0) {
                break;
            }
            v0 = D_80243812 + 1;
            D_80243812 = v0;
            break;
        case 2:
            camera_point_rotate_init_maybe(1, (void *)arg0, arg1);
common:
            v0 = D_80243812;
            D_80243814[0] = 0x258;
            D_80243812 = v0 + 1;
            break;
        case 3:
            camera_angle_step(arg0, arg1);
            break;
        }
        break;
    case 2:
        cam_mode2_step_maybe(arg0, arg1);
        break;
    case 3:
        fx_fade_state_step(arg0, arg1);
        break;
    }
}

void cam_mode_step_maybe(s32 arg0, s32 arg1);

/* D_80243810 = |arg0| modulo 4, D_80243812 = 0, then cam_mode_step_maybe(arg1, arg2). */
void store_abs_and_remainder4(s32 arg0, s32 arg1, s32 arg2)
{
    s32 a;
    s32 b;

    a = (s16)arg0;
    a = a >= 0 ? a : -a;
    D_80243810 = a;
    b = (s16)a;
    D_80243810 = b % 4;
    D_80243812 = 0;
    cam_mode_step_maybe(arg1, arg2);
}

s16 vec_atan2(s32 x, s32 y);

/* Pick the x and y offsets (dx, dy) from the mode D_80243820 and the angle word D_80243822, scale them by the
   sin/cos table, place the point of arg2 relative to the two objects and return the yaw and the distance. */
s32 camera_point_rotate(Player *arg0, s32 arg1, StageCam *arg2)
{
    s16 dx;
    s16 dy;
    s32 cs;
    s16 sn;
    u16 v;
    s32 avg_x;
    s32 avg_y;
    s32 yaw;
    s32 idx;
    Player *other;

    other = (Player *)arg1;
    switch (D_80243820) {
    case 0:
        dx = -5000;
        dy = 0;
        break;
    case 1:
        dx = sin_table[((D_80243822 << 11) / 600) & 0xFFF] * 1500 / 4096 - 4500;
        dy = (D_80243822 * 8000) / 600 - 4000;
        break;
    case 2:
        dx = -2000 - sin_table[((D_80243822 << 11) / 600) & 0xFFF] * 1000 / 4096;
        dy = (D_80243822 * 8000) / 600 - 4000;
        break;
    }
    if (arg0->unk_0DE == 0) {
        v = 0x400 - (arg0->rot / 16);
        D_80243824[0] = v;
    } else {
        v = D_80243824[0];
    }
    cs = sin_table[(v & 0xFFF) + 0x400];
    sn = sin_table[v & 0xFFF];
    arg2->x = arg0->cur[0] - cs * 5000 / 4096;
    arg2->y = dx;
    arg2->z = arg0->cur[2] - sn * 5000 / 4096;
    arg2->x = arg2->x + dy * sn / 4096;
    arg2->z = arg2->z - dy * cs / 4096;
    avg_x = (other->cur[0] + arg0->cur[0]) / 2 - arg2->x;
    avg_y = (other->cur[2] + arg0->cur[2]) / 2 - arg2->z;
    yaw = vec_atan2(avg_x, avg_y) - 0x400;
    arg2->yaw = yaw;
    idx = (-yaw) & 0xFFF;
    arg2->pitch = vec_atan2((sin_table[idx] * (arg0->cur[0] - arg2->x) + sin_table[idx + 0x400] * (arg0->cur[2] - arg2->z)) / 4096, -arg2->y) - 0x6C;
    arg2->roll = 0;
}

s32 camera_apply_stage(u8 *);
s32 camera_point_rotate(Player *, s32, StageCam *);

void camera_point_rotate_init_maybe(s16 arg0, Player *arg1, s32 arg2)
{
    u16 v;

    D_80243820 = arg0;
    v = AS(u16, arg1->rot);
    D_80243822 = 0;
    D_80243824[0] = v;
    camera_point_rotate(arg1, arg2, (StageCam *)D_802F3A30);
    camera_apply_stage(D_802F3A30);
}

s32 camera_point_rotate(Player *, s32, StageCam *);

/* Fills a 9-word record through camera_point_rotate, copies it to stage_camera, reads sin/cos from sin_table at
   rec[0] & 0xFFF, advances D_80243822 (capped at 0x258). */
void camera_angle_step(void *arg0, s32 arg1)
{
    StageCam rec;
    u32 base;
    u32 p1;
    u32 p2;
    u16 si;
    u16 co;
    s32 a;

    camera_point_rotate(arg0, arg1, &rec);
    *(StageCam *)stage_camera = rec;
    base = (u32)sin_table;
    a = rec.pitch & 0xFFF;
    p1 = base + a * 2;
    p2 = base + (a + 0x400) * 2;
    si = *(u16 *)p1;
    co = *(u16 *)p2;
    D_80243822 = D_80243822 + 1;
    D_802436EA[0] = si;
    D_802436E8 = co;
    if ((s16)D_80243822 >= 0x258) {
        D_80243822 = 0x258;
    }
}

void SetPolyFT4_maybe(void *);
void SetShadeTex_maybe(void *, s32);
void SetSemiTrans_maybe(void *, s32);
void LoadImage(void *, void *);
void DrawSync(s32);

/* Set up the 2x8 POLY_FT4 of the beam (yellow, additive, 16-texel strip) and upload its 16-colour CLUT and 16 texels
   to VRAM. */
void laser_beam_prims_init(void)
{
    s16 rect[4];
    s32 buf;
    s32 seg;
    POLY_FT4 *prim;
    POLY_FT4 *row;
    s32 u_left;
    s32 v_row;

    /* D_802F3A58: POLY_FT4 beam[8][2] (0x28 bytes each), one per segment and per frame buffer */
    buf = 0;
    u_left = 0x80;  /* u of the strip's left edge */
    v_row = 0xC0;   /* v of the single texel row */
    row = D_802F3A58;
next_buf:
    {
        seg = 0;
        prim = row;
    next_seg:
        {
            SetPolyFT4_maybe(prim);
            SetShadeTex_maybe(prim, 0);     /* colour modulates the texture */
            SetSemiTrans_maybe(prim, 1);
#ifdef PORT_PS1
            prim->clut = 0x7E08;  /* clut: x = 0x08*16 = 128, y = 504 (native 1 MiB CLUT strip) */
#else
            prim->clut = 0x3FE7;  /* clut: x = 0x27*16 = 624, y = 255 */
#endif
            prim->tpage = 0x2F;   /* tpage: x 960, y 0, abr 1 (B+F additive), 4-bit */
            prim->u1 = 0x8F;               /* u1, u3 = 143: strip u 128..143 (16 texels) */
            prim->u3 = 0x8F;
            prim->u0 = u_left;                /* u0, u2 = 128 */
            prim->v0 = v_row;                /* v0..v3 = 192: a single texel row */
            prim->v1 = v_row;
            prim->u2 = u_left;
            prim->v2 = v_row;
            prim->v3 = v_row;
            prim->r0 = 0xFF;                /* r g b = FF FF 00: yellow tint */
            prim->g0 = 0xFF;
            prim->b0 = 0;
            prim += 2;
            if (++seg < 8) {
                goto next_seg;
            }
        }
        buf++;
        row += 1;
        if (buf < 2) {
            goto next_buf;
        }
    }
#ifdef PORT_PS1
    /* CLUT: 16 colours at VRAM (128, 504) in the native 1 MiB CLUT strip */
    rect[0] = 0x80;
    rect[1] = 0x1F8;
#else
    /* CLUT: 16 colours at VRAM (624, 255) */
    rect[0] = 0x270;
    rect[1] = 0xFF;
#endif
    rect[2] = 0x10;
    rect[3] = 1;
    LoadImage(rect, D_8001E19C);
    DrawSync(0);
    /* texels: 4 halfwords = 16 4-bit texels at VRAM (992, 192) = tpage 960 + u 128/4, v 192 */
    rect[0] = 0x3E0;
    rect[1] = 0xC0;
    rect[2] = 4;
    rect[3] = 1;
    LoadImage(rect, D_80242FAC);
    DrawSync(0);
}

void mat_world_origin_set(s32 arg0, s32 arg1, s32 arg2);
s32 vec_project_otz(void *v, void *sxy);
s32 isqrt_lzcs(s32);

typedef struct { s32 vx, vy, vz, pad; } Vec_80124BDC;
typedef struct { s16 vx, vy, vz, pad; } SVec_80124BDC;
typedef struct { s16 x, y; } Sxy_80124BDC;  /* GTE SXY */

/* Project one beam segment (from..to) through the GTE and queue its POLY_FT4 as a screen-space strip of perspective
   width. */
void laser_beam_segment_draw(s32 seg, Vec_80124BDC *from, Vec_80124BDC *to, u8 *rgb, s32 width)
{
    Vec_80124BDC mid;
    SVec_80124BDC rel;
    s32 sxy0;           /* packed screen xy of the start (GTE SXY) */
    s32 sxy1;           /* packed screen xy of the end */
    Sxy_80124BDC *s0;
    Sxy_80124BDC *s1;
    GsOT *db;
    POLY_FT4 *prim;
    s32 z0;
    s32 z1;
    s32 ny;
    s32 dx;
    s32 len;
    s32 w;
    s32 sz;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    u32 slot;

    /* D_802F3A58: POLY_FT4 [8 segments][2 buffers], ot_active_buffer = buffer being built */
    prim = (POLY_FT4 *)((u8 *)D_802F3A58 + seg * 0x50 + ot_active_buffer * 0x28);
    prim->r0 = rgb[0];
    prim->g0 = rgb[1];
    prim->b0 = rgb[2];
    /* the GTE translation is put on the segment's midpoint, the ends are projected as offsets from it */
    mid.vx = (from->vx + to->vx) / 2;
    mid.vy = (from->vy + to->vy) / 2;
    mid.vz = (from->vz + to->vz) / 2;
    mat_world_origin_set(mid.vx, mid.vy, mid.vz);
    s0 = (Sxy_80124BDC *)&sxy0;
    s1 = (Sxy_80124BDC *)&sxy1;
    rel.vx = from->vx - mid.vx;
    rel.vy = from->vy - mid.vy;
    rel.vz = from->vz - mid.vz;
    z0 = vec_project_otz(&rel, s0);      /* RotTransPers: screen xy, returns SZ / 4 */
    rel.vx = to->vx - mid.vx;
    rel.vy = to->vy - mid.vy;
    rel.vz = to->vz - mid.vz;
    z1 = vec_project_otz(&rel, s1);
    /* screen direction, y rescaled by the aspect (2560 << interlace) * 95 / 100 */
    ny = ((s1->y - s0->y) << 12) / ((0xA00 << D_802438B0[0]) * 95 / 100);
    dx = s0->x - s1->x;
#ifdef PORT_PS1
    if (port_display_is_368())
        dx = dx * 32 / 23;      /* x is projected at 23/32: measure the direction in 512-wide space */
#endif
    len = isqrt_lzcs(ny * ny + dx * dx);     /* sqrt */
    if (len == 0 || z0 == 0 || z1 == 0) {
        return;
    }
    /* (x, y): screen offset across the beam, perpendicular to it, of length width * H / SZ pixels
       (H = D_802434B8, projection distance); the y part is scaled back by the aspect */
    w = width * D_802434B8;
    sz = z0 * 4;                        /* SZ of the start */
    x0 = ny * w / sz / len;
    y0 = w * ((0xA00 << D_802438B0[0]) * 95 / 100) / 4096 * dx / sz / len;
    sz = z1 * 4;                        /* SZ of the end */
    x1 = ny * w / sz / len;
    y1 = w * ((0xA00 << D_802438B0[0]) * 95 / 100) / 4096 * dx / sz / len;
#ifdef PORT_PS1
    if (port_display_is_368()) {
        x0 = x0 * 23 / 32;
        x1 = x1 * 23 / 32;
    }
#endif
    s0->x -= x0 / 2;
    s0->y -= y0 / 2;
    s1->x -= x1 / 2;
    s1->y -= y1 / 2;
    /* each end is centred: vertices 0-1 across the start, 2-3 across the end */
    prim->x0 = s0->x;
    prim->y0 = s0->y;
    prim->x1 = s0->x + x0;
    db = ot_current;
    prim->y1 = s0->y + y0;
    prim->x2 = s1->x;
    prim->y2 = s1->y;
    prim->x3 = s1->x + x0;  /* the far edge reuses the near end's width */
    FIELD(prim, s16, 0x22) = s1->y + y0;
    /* addPrim: OT index = mean OTZ / 8 (z0, z1 are SZ / 4), 1024 entries */
    slot = (((z0 + z1) / 2) >> 3) & 0x3FF;
    prim->tag = (prim->tag & 0xFF000000)
                 | (db->org[slot] & 0xFFFFFF);
    db->org[slot] = (db->org[slot] & 0xFF000000) | ((u32)prim & 0xFFFFFF);
}

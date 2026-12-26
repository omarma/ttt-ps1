/* Arcade program, 8011707C to 80119438: Devil/Angel laser beams, debug tools, camera matrices and angles. */
#include "common.h"

void laser_spark_spawn(s32 arg0, s32 arg1, s32 arg2);

/* Places the Devil/Angel beam each frame (start = body point 2 + per-slot offset, end = start + beam vector), clamps
   the end to the floor and spawns a ground spark every 8 frames there */
void laser_common_update(Player *p)
{
    u8 *bone;       /* p + 0xA0: body point records (0x50 bytes each from p + 0xA8C), this is point 2 */
    s32 slot;
    s32 *ofs;       /* D_80195038[slot]: two offset vectors (x, y, z), 24 bytes per slot */
    s32 *beam;      /* D_802E0650[slot]: beam start (x, y, z) then end (x, y, z), 24 bytes per slot */
    s32 *len;       /* D_80195068[slot]: beam vector end - start (x, y, z), 12 bytes per slot */
    s32 ox, oy, oz;
    u16 *tick;      /* D_80242F6C[slot]: frames spent with the end on the floor */
    u16 t;

    slot = p->slot;
    ofs = (s32 *)D_80195038;
    ofs += slot * 6;
    beam = (s32 *)D_802E0650 + slot * 6;
    bone = (u8 *)p + 0xA0;
    /* beam for the drawing: start = point + first offset (y up is negative: the offset is subtracted) */
    ox = ofs[0];
    oy = ofs[1];
    oz = ofs[2];
    beam[0] = FIELD(bone, s32, 0xA8C) + ox;
    beam[1] = FIELD(bone, s32, 0xA90) - oy;
    beam[2] = FIELD(bone, s32, 0xA94) + oz;
    len = (s32 *)D_80195068 + slot * 3;
    beam[3] = FIELD(bone, s32, 0xA8C) + ox + len[0];
    beam[4] = FIELD(bone, s32, 0xA90) - oy + len[1];
    beam[5] = FIELD(bone, s32, 0xA94) + oz + len[2];
    /* same segment from the second offset, kept in the player: start +0x16C..0x174, end +0x178..0x180 */
    ox = ofs[3];
    oy = ofs[4];
    oz = ofs[5];
    p->capsules[0].p1.x = FIELD(bone, s32, 0xA8C) + ox;
    p->capsules[0].p1.y = FIELD(bone, s32, 0xA90) - oy;
    p->capsules[0].p1.z = FIELD(bone, s32, 0xA94) + oz;
    p->capsules[0].p0.x = FIELD(bone, s32, 0xA8C) + ox + len[0];
    p->capsules[0].p0.y = FIELD(bone, s32, 0xA90) - oy + len[1];
    p->capsules[0].p0.z = FIELD(bone, s32, 0xA94) + oz + len[2];
    /* end at or below the floor (y >= 0): clamp both ends to y = 0, spark on frames 0, 8, 16... */
    if (beam[4] >= 0) {
        tick = (u16 *)D_80242F6C + slot;
        beam[4] = 0;
        p->capsules[0].p0.y = 0;
        t = *tick;
        *tick = t + 1;
        if (!(t & 7)) {
            laser_spark_spawn(beam[3], beam[4] + 0xA, beam[5]); /* spark 10 units below the floor line */
        }
    }
}

void laser_beam_segment_draw(s32 prim, s32 *start, s32 *end, u8 *rgb, s32 width);

/* Draws the Devil/Angel beam of a player while it is active: tint and width fade with the time spent in the move's
   beam window; one sprite from start to end, or four quarter segments when replay_playing is set */
void laser_draw(Player *p)
{
    s32 slot;
    Move *m;
    s32 span;       /* frames over which the beam fades: window length + 30 */
    s32 elapsed;    /* frames since the start of the window */
    s32 fade;       /* 1.0 (0x1000) at the window start, decreasing linearly */
    u8 rgb[3];      /* tint passed to the sprite */
    s32 width;
    s32 i;
    s32 *beam;      /* D_802E0650[slot]: start (x, y, z), end (x, y, z) */
    s32 *seg;       /* D_802E0680[slot * 4 + i]: quarter segment, same layout */
    s32 x, y, z;
    s32 dx, dy, dz;
    s32 k;

    m = p->move;
    slot = p->slot;
    /* move +0x2C / +0x2D: first and last frame of the beam window; p +0xB4: current frame of the move */
    span = m->active_end - m->active_start + 0x1E;
    elapsed = p->anim_frame - m->active_start;
    if (*(s16 *)((slot << 1) + (u32)&D_80242F58) == 0) { /* beam state: 0 idle, 1 active */
        return;
    }
    if (span <= 0) {
        span = 1;
    }
    do { fade = ((span - elapsed) << 12) / span; } while (0);
    /* tint = constant colour D_80242F74..76 (FF, FF, 00: yellow) scaled by fade */
    rgb[0] = D_80242F74 * fade / 4096;
    rgb[1] = D_80242F75 * fade / 4096;
    rgb[2] = D_80242F76[0] * fade / 4096;
    /* width class D_80242F64[slot], set by the laser_* functions: 0 Inferno / Air Inferno, 1 Blasters and the
       sweeping beam; width = base + amplitude * fade */
    switch (*(s32 *)((slot << 2) + (u32)&D_80242F64)) {
    case 0:
    default:
        width = fade * 100 / 4096 + 50;
        break;
    case 1:
        width = fade * 130 / 4096 + 70;
        break;
    case 2:
    case 3:
        width = fade * 160 / 4096 + 80;
        break;
    case 4:
        width = fade * 260 / 4096 + 180;
        break;
    case 5:
        width = fade * 260 / 4096 + 140;
        break;
    }
    i = 0;
    if (replay_playing == 0) {
        /* one sprite, primitive number = slot */
        laser_beam_segment_draw(slot, (s32 *)(slot * 24 + D_802E0650), (s32 *)(slot * 24 + (D_802E0650 + 0xC)), rgb, width);
        return;
    }
    /* replay_playing set: the beam is cut into four equal segments (step = (end - start) / 4, by >> 2) */
    { u8 *tb = D_802E0650; beam = (s32 *)(slot * 24 + (u32)tb); }
    x = beam[0];
    y = beam[1];
    z = beam[2];
    dx = (beam[3] - x) >> 2;
    dy = (beam[4] - y) >> 2;
    dz = (beam[5] - z) >> 2;
    do {
        k = (slot * 4 + i) * 24;
        seg = (s32 *)(k + D_802E0680);
        seg[0] = x;
        x += dx;
        seg[1] = y;
        y += dy;
        seg[2] = z;
        z += dz;
        seg[3] = x;
        seg[4] = y;
        seg[5] = z;
        /* primitive number slot * 2 + i (0-3 for slot 0, 2-5 for slot 1: they overlap), record slot * 4 + i */
        laser_beam_segment_draw(slot * 2 + i, seg, (s32 *)(k + D_802E068C), rgb, width);
        i++;
    } while (i < 4);
}

s32 sin_80117544(u32 a) ALIAS("angle_sin");
s32 cos_80117544(u32 a) ALIAS("angle_cos");
void laser_common_update(Player *p);

/* Type 1 beam (Inferno), each frame: the beam tip runs 200 units per frame horizontally along the yaw p+0x28, the
   start points sit at a fixed offset from joint 0 (Devil 50/170, Angel 70/140), then laser_common_update builds the
   world points */
void laser_inferno(Player *p)
{
    s16 slot;
    s32 step_x;
    s32 step_z;
    s32 t;
    s32 *reach;
    s16 *ofs;
    s16 fwd;
    s32 up;
    s32 *start;
    s32 x;
    s32 z;

    slot = p->slot;
    /* 200 units per frame along the yaw p+0x28 (angle 0x10000 = 360 deg; sin/cos = +-0x7FF8 = 1.0) */
    step_x = sin_80117544(p->rot2) * 200 / 32767;
    step_z = cos_80117544(p->rot2) * 200 / 32767;
    /* frames since the start of the active window (p+0xB4 = frame of the move, move+0x2C = first active frame) */
    t = p->anim_frame - p->move->active_start;
    if (t < 0) {
        t = 0;
    }
    {
        u32 base = (u32)D_80195068;

        reach = (s32 *)(slot * 12 + base); /* D_80195068[slot]: start -> tip vector (x, y, z) */
    }
    reach[1] = 0; /* horizontal beam */
    reach[0] = t * step_x;
    reach[2] = t * step_z;
    /* D_8001110C[char * 8 + costume] = model; 0x43 = Angel (Devil 0x42 / 0x6E) */
    if ((s8)D_8001110C[p->id_costume] != 0x43) {
        ofs = (s16 *)D_80016850; /* Devil: 50 behind, 170 up */
    } else {
        ofs = (s16 *)D_80016854; /* Angel: 70 behind, 140 up */
    }
    fwd = ofs[0];
    up = ofs[1];
    /* offsets along yaw + 0x8000 (half a turn): opposite to the tip direction */
    x = fwd * sin_80117544(p->rot2 + 0x8000) / 32767;
    z = fwd * cos_80117544(p->rot2 + 0x8000) / 32767;
    ofs = (s16 *)D_80016850;
    fwd = ofs[0];
    {
        u32 sbase = (u32)D_80195038;

        start = (s32 *)(slot * 0x18 + sbase); /* D_80195038[slot]: two offsets from joint 0, y up */
    }
    /* first offset: start of the drawn beam (D_802E0650[slot]) */
    start[0] = x;
    start[1] = up;
    start[2] = z;
    up = ofs[1];
    x = fwd * sin_80117544(p->rot2 + 0x8000) / 32767;
    z = fwd * cos_80117544(p->rot2 + 0x8000) / 32767;
    /* second offset: start of the hit segment p+0x16C (always 50 / 170) */
    start[3] = x;
    start[4] = up;
    start[5] = z;
    laser_common_update(p);
    *(s32 *)((slot << 2) + (u32)&D_80242F64) = 0;
}

s32 sin_801177F8(u32 a) ALIAS("angle_sin");
s32 cos_801177F8(u32 a) ALIAS("angle_cos");
void laser_common_update(Player *p);

/* Devil Blaster / Reverse Blaster (types 2 and 5), each frame of the active window: beam tip = origin + t * (102
   sin, 110, 102 cos) of the facing (down-forward ray, 150 units per frame) */
void laser_blaster(Player *p)
{
    u16 slot;
    s32 vx;     /* tip speed per frame (world units): x, y (down), z */
    s32 vy;
    s32 vz;
    s32 t;      /* frames since the first active frame of the move */
    s32 *tip;   /* D_80195068[slot]: s32[3], tip offset from the origin */
    s16 *ofs;   /* {radius, height} of the origin offset (D_80016858 Devil, D_8001685C model 0x43 Angel) */
    s32 *org;   /* D_80195038[slot]: s32[6], origin offset of the drawn beam then of the hit segment */
    s16 r;
    s32 h;
    s32 x;
    s32 z;

    slot = AS(u16, p->slot);
    vy = 0x6E;  /* 110 units per frame downwards */
    /* facing p+0x28 (65536 = 360 degrees); sin/cos return +-32760, so 102 units per frame horizontally */
    vx = sin_801177F8(p->rot2) * 102 / 32767;
    vz = cos_801177F8(p->rot2) * 102 / 32767;
    t = p->anim_frame - p->move->active_start;    /* frame counter - first active frame */
    if (t < 0) {
        t = 0;
    }
    {
        u32 tb = (u32)D_80195068;

        tip = (s32 *)((s16)slot * 12 + tb);
    }
    tip[0] = t * vx;
    tip[1] = t * vy;
    tip[2] = t * vz;
    /* model of the costume (char * 8 + costume -> model): 0x43 = Angel */
    if ((s8)D_8001110C[p->id_costume] != 0x43) {
        ofs = (s16 *)D_80016858;
    } else {
        ofs = (s16 *)D_8001685C;
    }
    /* both tables hold {-100, 160}: 100 units ahead of the facing, 160 above the head joint */
    r = ofs[0];
    h = ofs[1];
    x = r * sin_801177F8(p->rot2 + 0x8000) / 32767;
    z = r * cos_801177F8(p->rot2 + 0x8000) / 32767;
    ofs = (s16 *)D_80016858;
    r = ofs[0];
    {
        u32 to = (u32)D_80195038;

        org = (s32 *)((s16)slot * 24 + to);
    }
    org[0] = x;     /* drawn beam origin (model dependent) */
    org[1] = h;
    org[2] = z;
    h = ofs[1];
    x = r * sin_801177F8(p->rot2 + 0x8000) / 32767;
    z = r * cos_801177F8(p->rot2 + 0x8000) / 32767;
    org[3] = x;     /* hit segment origin (always the Devil table) */
    org[4] = h;
    org[5] = z;
    laser_common_update(p);   /* beam ends and hit segment p+0x16C..0x180, ground clamp and sparks */
    *(s32 *)(((s16)slot << 2) + (u32)&D_80242F64) = 1;    /* draw style 1 (blaster width) */
}

s32 rand(void);
s32 sin_800F9790(u32 a) ALIAS("angle_sin"); /* angle 0x10000 = 360 deg, result +-0x7FF8 = 1.0 */
s32 cos_800F97D8(u32 a) ALIAS("angle_cos");
void laser_common_update(Player *p);

/* Type 3 Devil/Angel beam, each frame: rises straight up 200 units per frame for 9 frames (to 1800), then stays 1800
   high while its tip leans a random 0..1023 units toward an azimuth that sweeps +-0x3000 (+-67.5 deg) around the yaw
   at 0x200 per frame; start offset 140 behind, 160 up; then laser_common_update builds the world points */
void laser_sweep(Player *p)
{
    s16 slot;
    s16 *phase;     /* D_80242F70[slot]: 0 start, 1 rising, 2 sweeping */
    s32 x;
    s32 z;
    s32 *off;

    slot = p->slot;
    phase = (s16 *)D_80242F70 + slot;
    switch (*phase) {
    case 0:
        /* shared by both slots (not per player): sweep angle, sweep direction, rise frame counter */
        D_80242F78 = 0;
        D_80242F7A = 0;
        *(s16 *)D_80242F7C = 0;
        ((s16 *)D_80242F70)[slot]++;
        /* fall through: the first frame already rises */
    case 1:
        {
            s32 *tbl = (s32 *)D_80195068;
            s32 *dir = tbl + slot * 3;    /* D_80195068[slot]: start -> tip vector (x, y, z), y up is negative */

            dir[0] = 0;
            dir[2] = 0;
            dir[1] -= 200; /* 200 units up per frame */
            if (dir[1] < -10000) {
                dir[1] = -10000; /* never reached: 9 frames give -1800 */
            }
        }
        /* rise frames 0..8, the 9th frame (counter 8) switches to the sweep */
        if ((s16)D_80242F7C[0]++ >= 8) {
            ((s16 *)D_80242F70)[slot]++;
        }
        break;
    case 2:
        /* sweep angle D_80242F78 (u16, read as s16): +-0x200 per frame (2.8125 deg), direction D_80242F7A */
        if (D_80242F7A == 0) {
            D_80242F78 += 0x200;
        } else {
            D_80242F78 -= 0x200;
        }
        /* outside -0x2FFF..0x2FFF (|angle| >= 0x3000 = 67.5 deg): turn back */
        if ((u16)(D_80242F78 + 0x2FFF) >= 0x5FFF) {
            D_80242F7A = (D_80242F7A + 1) & 1;
        }
        {
            s32 *tbl;
            s32 *dir;
            s32 lean;

            /* tip x/z: random length 0..1023 toward yaw + sweep angle; y keeps -1800 */
            lean = (rand() & 0x3FF) * sin_800F9790(p->rot2 + (s16)D_80242F78);
            tbl = (s32 *)D_80195068;
            dir = tbl + slot * 3;
            dir[0] = lean / 32767;
            dir[2] = (rand() & 0x3FF) * cos_800F97D8(p->rot2 + (s16)D_80242F78) / 32767;
        }
        break;
    }
    /* first start offset (drawn beam): 140 units along yaw + half a turn, 160 up (p+0x28 = yaw) */
    x = sin_800F9790(p->rot2 + 0x8000) * 140 / 32767;
    z = cos_800F97D8(p->rot2 + 0x8000) * 140 / 32767;
    {
        s32 *tbl = (s32 *)D_80195038;
        off = tbl + slot * 6; /* D_80195038[slot]: two offsets (x, y up, z); the second is left as is */
    }
    off[0] = x;
    off[1] = 160;
    off[2] = z;
    laser_common_update(p);
    *(s32 *)((slot << 2) + (u32)&D_80242F64) = 1; /* width class 1 for laser_draw (70 + 130 * fade) */
}

/* angle 0x10000 = 360 degrees, result about +-32760 */
s32 sin_80117DD0(u32 a) ALIAS("angle_sin");
s32 cos_80117DD0(u32 a) ALIAS("angle_cos");
void laser_common_update(Player *p);

/* Laser kind 4, per frame: beam vector = frames * 300 units pitched -0xAAA (15 deg), eye offsets, then the common
   update */
void laser_air_inferno(Player *p)
{
    s16 slot;
    s32 horiz; /* horizontal part of the 300-unit step */
    s32 dx;
    s32 dz;
    s32 dy;
    s32 t;     /* frames since the start of the active window */
    s32 *beam; /* D_80195068[slot]: beam vector (tip - origin), 3 s32 */
    u16 *eye;  /* (radius, height) of the eye offset, 2 s16 */
    s32 *ofs;  /* D_80195038[slot]: two origin offsets, 6 s32 */
    s16 r;
    s32 h;
    s32 ox;
    s32 oz;

    slot = AS(u16, p->slot);
    /* step of 300 units per frame, pitch -0xAAA (-15 degrees): horiz = 289, dy = -77 */
    horiz = 300 * cos_80117DD0(-0xAAA) / 32767;
    dx = horiz * sin_80117DD0(p->rot2) / 32767; /* +0x28: yaw */
    dz = horiz * cos_80117DD0(p->rot2) / 32767;
    dy = 300 * sin_80117DD0(-0xAAA) / 32767;
    /* +0xB4: frame counter of the move; move+0x2C: first active frame */
    t = p->anim_frame - p->move->active_start;
    if (t < 0) {
        t = 0;
    }
    {
        s32 *base = (s32 *)D_80195068;
        beam = base + slot * 3;
    }
    beam[0] = t * dx;
    beam[1] = t * dy; /* y < 0 is up: the beam climbs 77 per frame */
    beam[2] = t * dz;
    /* 0x43 = Angel: D_80016874 (-90, 130), else D_80016870 (-40, 170) */
    if ((s8)D_8001110C[p->id_costume] != 0x43) {
        eye = D_80016870;
    } else {
        eye = (u16 *)D_80016874;
    }
    r = eye[0];
    h = (s16)eye[1];
    /* offset r behind the yaw (yaw + 180 degrees): with r < 0, |r| in front */
    ox = r * sin_80117DD0(p->rot2 + 0x8000) / 32767;
    oz = r * cos_80117DD0(p->rot2 + 0x8000) / 32767;
    eye = D_80016870; /* the second offset always uses Devil's values */
    r = eye[0];
    {
        s32 *base = (s32 *)D_80195038;
        ofs = base + slot * 6;
    }
    ofs[0] = ox;
    ofs[1] = h;
    ofs[2] = oz;
    h = (s16)eye[1];
    ox = r * sin_80117DD0(p->rot2 + 0x8000) / 32767;
    oz = r * cos_80117DD0(p->rot2 + 0x8000) / 32767;
    ofs[3] = ox;
    ofs[4] = h;
    ofs[5] = oz;
    laser_common_update(p);
    *(s32 *)((slot << 2) + (u32)&D_80242F64) = 0; /* D_80242F64[slot] (s32) cleared every frame */
}

s32 laser_beam_prims_init();

void laser_state_clear(void) {
    laser_beam_prims_init();
    D_80242F5A = 0;
    D_80242F58 = 0;
    D_80242F60 = 0;
    D_80242F5C = 0;
    D_80242F68 = 0;
    D_80242F64 = 0;
}

s32 hit_fx_spawn(s32, s32, s32 *, s32);

void laser_spark_spawn(s32 arg0, s32 arg1, s32 arg2)
{
    u8 *temp_v1;

    FIELD(D_802E0610, s32, 0) = arg0;
    temp_v1 = (u8 *)D_802E0610 + 0x10;
    FIELD(D_802E0610, s32, 4) = arg1;
    FIELD(D_802E0610, s32, 8) = arg2;
    FIELD(D_802E0610, s16, 0x10) = 0;
    FIELD(temp_v1, s16, 2) = 0;
    FIELD(temp_v1, s16, 4) = 0;
    hit_fx_spawn(2, 3, D_802E0610, 0);
}

s32 hit_fx_spawn_rec(s32, s32 *, s32) ALIAS("hit_fx_spawn_rec");

void fx_spawn_rec_at_player0_maybe(void)
{
    s32 *p;
    u8 *q;
    u8 *r;
    s32 v;
    s32 w;
    s32 x;

    p = D_802E0630;
    q = (u8 *)players;
    *(s16 *)((u8 *)p + 0x10) = 0;
    v = *(s32 *)(q + 0xDAC);
    w = *(s32 *)(q + 0xDB0);
    x = *(s32 *)(q + 0xDB4);
    r = (u8 *)p + 0x10;
    *(s16 *)(r + 2) = 0;
    *(s16 *)(r + 4) = 0;
    D_802E0630[0] = v;
    p[1] = w;
    p[2] = x;
    hit_fx_spawn_rec(0, p, 0);
}

u32 angle_to_opponent(s32 a, s32 b);
void cam_aim_angles(s32 *v);

/* Debug, never called: moves a probe point D_802E0740[5..7] with the 2P pad, 70 units per frame toward / away from /
   around the player p, then hands probe and player positions to cam_aim_angles */
void debug_probe_move(Player *p)
{
    s32 dx;
    s32 dz;
    u32 ang;
    u32 a;
    s32 c;
    s32 s;
    s32 ns;
    s32 cv;
    s32 sv;
    s32 buf[8];

    /* probe (D_802E0740[5], [6], [7] = x, y, z) -> player p+0x53C..0x544 (cur[3]) */
    dx = p->cur[0] - D_802E0740[5];
    dz = p->cur[2] - D_802E0740[7];
    if (dx != 0 || dz != 0) {
        ang = angle_to_opponent(dz, dx);
    } else {
        ang = 0;
    }
    a = ~ang & 0xFFFF; /* angle 0x10000 = 360 deg */
    cv = sin_table[(a >> 4) + 0x400]; /* cosine, 4096 = 1.0 */
    sv = sin_table[a >> 4];           /* sine */
    c = cv * 70 / 4096;
    s = sv * 70 / 4096;
    ns = -s;
    /* p2_pad_held_maybe = pad word of the 2P side (pad_held_maybe = 1P) */
    if (*(s32 *)p2_pad_held_maybe & 0x400) { /* along (cos, sin) */
        D_802E0740[5] += c;
        D_802E0740[7] += s;
    }
    if (*(s32 *)p2_pad_held_maybe & 0x800) { /* back */
        D_802E0740[5] -= c;
        D_802E0740[7] -= s;
    }
    if (*(s32 *)p2_pad_held_maybe & 0x2000) { /* sideways (-sin, cos) */
        D_802E0740[5] += ns;
        D_802E0740[7] += c;
    }
    if (*(s32 *)p2_pad_held_maybe & 0x1000) { /* other side */
        D_802E0740[5] -= ns;
        D_802E0740[7] -= c;
    }
    if (*(s32 *)p2_pad_held_maybe & 0x200) { /* y - 70 (up, y points down) */
        D_802E0740[6] -= 70;
    }
    if (*(s32 *)p2_pad_held_maybe & 0x40) { /* y + 70 (down) */
        D_802E0740[6] += 70;
    }
    buf[0] = D_802E0740[5];
    buf[1] = D_802E0740[6];
    buf[2] = D_802E0740[7];
    buf[3] = p->cur[0];
    buf[4] = p->cur[1];
    buf[5] = p->cur[2];
    buf[6] = 0;
    buf[7] = 0;
    cam_aim_angles(buf);
}

void camera_apply_stage(s32 *cam);

/* Pad-driven free camera D_802E0740 (pitch, yaw, position), toggled by button 0x100; debug, never called */
void debug_free_camera(void)
{
    s32 *cam;   /* D_802E0740: s32[9], [0] pitch, [1] yaw (4096 = 360 degrees), [5] [6] [7] position x y z */
    s32 c;      /* 70 * cos(yaw) */
    s32 s;      /* 70 * sin(yaw) */
    s32 ns;
    s32 held;   /* buttons held */

    /* button 0x100 pressed (D_80243544: pressed this frame) toggles the camera off / on */
    if (*(s32 *)D_80243544 & 0x100) {
        D_80242F80 = (D_80242F80 + 1) & 1;
    }
    if (D_80242F80 == 0) {
        {
            s32 cv = sin_table[(D_802E0740[1] & 0xFFF) + 0x400];
            s32 sv = sin_table[D_802E0740[1] & 0xFFF];

            c = cv * 70 / 4096;     /* sine table sin_table: 4096 = 1.0, cosine a quarter turn further */
            s = sv * 70 / 4096;
        }
        ns = -s;
        cam = D_802E0740;
        held = *(s32 *)p2_pad_held_maybe;
        if ((held & 0x240) == 0x240) {
            /* both buttons: 0x2000 / 0x1000 move forward / back, 0x800 / 0x400 turn by 5 */
            if (held & 0x2000) {
                cam[5] += ns;
                cam[7] += c;
            }
            if (held & 0x1000) {
                cam[5] -= ns;
                cam[7] -= c;
            }
            if (held & 0x800) {
                cam[1] += 5;
            }
            if (held & 0x400) {
                cam[1] -= 5;
            }
        } else if (held & 0x200) {
            /* 0x200: 0x2000 / 0x1000 raise / lower by 70 (y down), 0x400 / 0x800 strafe */
            if (held & 0x2000) {
                cam[6] -= 70;
            }
            if (held & 0x1000) {
                cam[6] += 70;
            }
            if (held & 0x400) {
                cam[5] += c;
                cam[7] += s;
            }
            if (held & 0x800) {
                cam[5] -= c;
                cam[7] -= s;
            }
        } else if (held & 0x40) {
            /* 0x40: 0x2000 / 0x1000 pitch by 5, 0x400 / 0x800 turn by 5 */
            if (held & 0x2000) {
                cam[0] += 5;
            }
            if (held & 0x1000) {
                cam[0] -= 5;
            }
            if (held & 0x400) {
                cam[1] += 5;
            }
            if (held & 0x800) {
                cam[1] -= 5;
            }
        } else {
            /* no modifier: 0x2000 / 0x1000 forward / back, 0x400 / 0x800 strafe, 70 units per frame */
            if (held & 0x2000) {
                cam[5] += ns;
                cam[7] += c;
            }
            if (held & 0x1000) {
                cam[5] -= ns;
                cam[7] -= c;
            }
            if (held & 0x400) {
                cam[5] += c;
                cam[7] += s;
            }
            if (held & 0x800) {
                cam[5] -= c;
                cam[7] -= s;
            }
        }
    }
    camera_apply_stage(D_802E0740);  /* build the view from the camera record */
}

s32 vec_atan2(s32, s32);
u32 isqrt(u32 n);
void debug_printf_stub(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void debug_lines_init(void);
void debug_line_draw(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);

/* Debug view of the two fighters: angle between them, free camera moved 9000 units from their midpoint on that
   angle, a line drawn, life copied */
void debug_print_distance(void)
{
    Player *a;
    Player *b;
    s32 ax;
    s32 bx;
    s32 az;
    s32 bz;
    s32 cx;
    s32 cz;
    s32 dx;
    s32 dz;
    s16 ang;
    s32 s;
    s32 c;
    s32 k1;
    s32 k2;
    s32 x1;
    s32 z1;
    s32 la;
    s32 lb;
    s32 *cam;
    s32 r;

    a = players;
    b = a + 1;
    ax = a->cur[0];
    bx = b->cur[0];
    az = a->cur[2];
    bz = b->cur[2];
    cx = (bx + ax) / 2;
    cz = (bz + az) / 2;
    if (a->head_screen_x < b->head_screen_x) { /* screen x of the two heads */
        r = bx - ax;
        dx = r;
        dz = bz - az;
    } else {
        dx = ax - bx;
        dz = az - bz;
    }
    r = vec_atan2(dx, dz); /* 0x1000 = 360 deg */
    ang = r;
    cam = D_802E0740;
    cam[1] = ang;
    /* integer sqrt of the camera distance, result unused */
    isqrt((cam[5] - cx) * (cam[5] - cx) + (cam[7] - cz) * (cam[7] - cz));
    /* camera placed 9000 units from the midpoint on the angle, line end 2250 units away */
    s = sin_table[(0x1800 - ang) & 0xFFF];
    k1 = 0x8CA;
    k2 = 0x2328;
    x1 = cx + s * k1 / 4096;
    c = sin_table[((0x1800 - ang) & 0xFFF) + 0x400];
    z1 = cz + c * k1 / 4096;
    cam[5] = cx + s * k2 / 4096;
    cam[7] = cz + c * k2 / 4096;
    /* empty function in the released game */
    ((void (*)(char *, s32, s32, s32, s32))debug_printf_stub)(D_800168A8, ang, x1, z1, k2);
    debug_lines_init();
    debug_line_draw(cx, -0x640, cz, x1, -0x640, z1);
    /* life bar values reset to the maximum */
    la = a->life_max;
    lb = b->life_max;
    a->unk_3D4 = la;
    b->unk_3D4 = lb;
    a->life = a->unk_3D4;
    b->life = b->unk_3D4;
}

void debug_free_camera_init(void)
{
    u8 *q;
    u8 *end;
    s32 a;
    s32 b;
    s32 c;
    s32 d;
    u8 *p;

    p = (u8 *)D_802E0740;
    q = stage_camera;
    end = q + 0x20;
loop:
    a = *(s32 *)(q + 0);
    b = *(s32 *)(q + 4);
    c = *(s32 *)(q + 8);
    d = *(s32 *)(q + 0xC);
    *(s32 *)(p + 0) = a;
    *(s32 *)(p + 4) = b;
    *(s32 *)(p + 8) = c;
    *(s32 *)(p + 0xC) = d;
    q += 0x10;
    p += 0x10;
    if (q != end)
        goto loop;
    a = *(s32 *)q;
    *(s32 *)p = a;
    D_80242F80 = 0;
}

typedef struct LineF2_80118908 {
    u32 tag;                    /* +0x00 */
    u8 r0, g0, b0, code;        /* +0x04 */
    s16 x0, y0;                 /* +0x08 */
    s16 x1, y1;                 /* +0x0C */
} LineF2_80118908;

/* Once (flag debug_lines_ready_maybe): sets up the two LINE_F2 primitives of debug_lines_maybe (16 bytes each), white,
   all four coordinates at 0. */
void debug_lines_init(void)
{
    LineF2_80118908 *p;
    s32 c;
    s32 i;

    if (((s32 *)&debug_lines_ready_maybe)[0] == 0) {
        ((s32 *)&debug_lines_ready_maybe)[0] = 1;
        i = 0;
        c = 0xFF;
        p = (LineF2_80118908 *)debug_lines_maybe;
    loop:
        SetLineF2_maybe((u8 *)p);
        p->r0 = c;
        p->g0 = c;
        p->b0 = c;
        p->x0 = 0;
        p->y0 = 0;
        p->x1 = 0;
        p->y1 = 0;
        p++;
        i++;
        if (i < 2)
            goto loop;
    }
}

s32 AddPrim(s32, void *);
s32 vec_project_otz(s32 *, s32 *);
void mat_world_origin_set(s32, s32, s32);
void SetLineF2_maybe(void *);

void debug_line_draw(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5)
{
    s32 sp10[2];
    s32 sp18[2];
    s32 sp20;
    s32 sp24;
    LINE_F2 *temp_s0;
    LINE_F2 *q;
    s32 v;
    s32 w;
    s32 pa;

    temp_s0 = (LINE_F2 *)(ot_active_buffer * 0x10 + (u32)debug_lines_maybe);
    SetLineF2_maybe(temp_s0);
    temp_s0->r0 = 0xFF;
    temp_s0->g0 = 0xFF;
    temp_s0->b0 = 0;
    memset(sp10, 0, 8);
    mat_world_origin_set(arg0, arg1, arg2);
    vec_project_otz(sp10, &sp20);
    v = sp20;
    w = v >> 16;
    temp_s0->x0 = v;
    temp_s0->y0 = w;
    memset(sp18, 0, 8);
    mat_world_origin_set(arg3, arg4, arg5);
    vec_project_otz(sp18, &sp24);
    q = temp_s0;
    v = sp24;
    pa = ui_ot;
    w = v >> 16;
    q->x1 = v;
    q->y1 = w;
    AddPrim(pa, q);
}

void debug_printf_stub(s32 arg0, s32 arg1, s32 arg2, s32 arg3)
{
}

s32 SetGraphDebug(s32);
void debug_graph_init_stub_1(void);
void debug_graph_init_stub_2(void);
s32 display_mode_set(s32);

void debug_graph_init(void) {
    SetGraphDebug(0);
    display_mode_set(4);
    debug_graph_init_stub_1();
    debug_graph_init_stub_2();
}

s32 LoadImage(s16 *, void *);

void tim_clut_image_load(s16 arg0, s16 arg1, s16 arg2, s16 arg3, u8 *arg4)
{
    s16 sp10[4];
    u32 w;

    sp10[0] = arg0;
    sp10[1] = arg1;
    arg4 = arg4 + 8;
    sp10[2] = FIELD(arg4, u16, 8);
    sp10[3] = FIELD(arg4, u16, 0xA);
    LoadImage(sp10, arg4 + 0xC);
    w = FIELD(arg4, u32, 0);
    sp10[0] = arg2;
    sp10[1] = arg3;
    arg4 = arg4 + ((w >> 2) * 4);
    sp10[2] = FIELD(arg4, u16, 8);
    sp10[3] = FIELD(arg4, u16, 0xA);
    LoadImage(sp10, arg4 + 0xC);
}

void debug_graph_init_stub_1(void)
{
}

void debug_graph_init_stub_2(void)
{
}

void main_frame_hook_nop(void)
{
}

typedef struct MATRIX_80118BA4 {
    s16 m[3][3]; /* +0x00 */
    s32 t[3];    /* +0x14 translation */
} MATRIX_80118BA4;

/* sine table: 4096 entries for 360 degrees, 0x1000 = 1.0; the cosine is 0x400 entries further */
extern const u16 sin_ro_80118BA4[] ALIAS("sin_table");
void MulMatrix(void *, void *);
void MulMatrix2(void *, void *);
void gte_apply_matrixl(u8 *m, s32 a1, s32 a2, s32 a3, s32 *x, s32 *y, s32 *z);

/* World matrix from the camera angles (rotations by -z, -y, -x), row 1 scaled by the zoom (0xA00 << level) * 95/100,
   translation = rotated negated camera position */
/* cam: s32 angles x, y, z at +0/+4/+8, position at +0x14/+0x18/+0x1C; m: MATRIX built */
void camera_matrix_build(u8 *cam, u8 *m)
{
    s16 loc[16]; /* MATRIX of 0x20 bytes (m[3][3] then t[3]) */
    s16 sn;
    s16 cs;
    s32 v3;
    s32 v4;
    s32 v5;
    s32 k;

    /* rotation about z */
    {
        s32 a = -((s32 *)cam)[2];

        loc[2] = 0;
        loc[5] = 0;
        loc[6] = 0;
        loc[7] = 0;
        loc[8] = 0x1000;
        sn = sin_ro_80118BA4[a & 0xFFF];
        cs = sin_ro_80118BA4[(a & 0xFFF) + 0x400];
        loc[0] = cs;
        loc[1] = -sn;
        loc[3] = sn;
        loc[4] = cs;
    }
    /* rotation about y, straight into m */
    {
        s32 a = -((s32 *)cam)[1];

        ((s16 *)m)[1] = 0;
        ((s16 *)m)[3] = 0;
        ((s16 *)m)[4] = 0x1000;
        ((s16 *)m)[5] = 0;
        ((s16 *)m)[7] = 0;
        sn = sin_ro_80118BA4[a & 0xFFF];
        cs = sin_ro_80118BA4[(a & 0xFFF) + 0x400];
        ((s16 *)m)[0] = cs;
        ((s16 *)m)[2] = -sn;
        ((s16 *)m)[6] = sn;
        ((s16 *)m)[8] = cs;
    }
    MulMatrix(m, loc);
    /* rotation about x */
    {
        s32 a = -((s32 *)cam)[0];

        loc[0] = 0x1000;
        loc[1] = 0;
        loc[2] = 0;
        loc[3] = 0;
        loc[6] = 0;
        sn = sin_ro_80118BA4[a & 0xFFF];
        cs = sin_ro_80118BA4[(a & 0xFFF) + 0x400];
        loc[4] = cs;
        loc[5] = sn;
        loc[7] = -sn;
        loc[8] = cs;
    }
    MulMatrix2(loc, m);
    /* row 1 scaled by the zoom */
    k = (0xA00 << D_802438B0[0]) * 95 / 100;
#ifdef PORT_PS1
    if (port_display_is_368()) {
        k = (k * 32) / 23;
    }
#endif
    v3 = ((s16 *)m)[3] * k;
    if (v3 < 0) {
        v3 += 0xFFF;
    }
    ((s16 *)m)[3] = v3 >> 12;
    v4 = ((s16 *)m)[4] * k;
    if (v4 < 0) {
        v4 += 0xFFF;
    }
    ((s16 *)m)[4] = v4 >> 12;
    v5 = ((s16 *)m)[5] * k;
    if (v5 < 0) {
        v5 += 0xFFF;
    }
    ((s16 *)m)[5] = v5 >> 12;
    ((MATRIX_80118BA4 *)m)->t[2] = 0;
    ((MATRIX_80118BA4 *)m)->t[1] = 0;
    ((MATRIX_80118BA4 *)m)->t[0] = 0;
    gte_apply_matrixl(m, -((s32 *)cam)[5], -((s32 *)cam)[6], -((s32 *)cam)[7],
                      (s32 *)(m + 0x14), (s32 *)(m + 0x18), (s32 *)(m + 0x1C));
}

u32 isqrt(u32 n);
s32 vec_atan2(s32, s32);
void camera_matrix_build(u8 *, u8 *);

struct blk_80118DD4 {
    s32 w[9];
};

/* Aim angles (pitch, yaw) from a point pair, table scales, then copy the 9-word block */
void cam_aim_angles(s32 *v)
{
    u16 *p;
    s32 *tab;
    s32 *q;
    s16 dx;
    s16 dy;
    s16 dz;
    s32 len3;
    s32 len2;
    s32 pitch;
    s32 yaw;
    u16 scale_y;
    u16 scale_xz;

    p = (u16 *)v;
    dx = p[6] - p[0];
    dz = p[10] - p[4];
    dy = p[8] - p[2];
    len3 = isqrt(dx * dx + dz * dz + dy * dy);
    len2 = isqrt(dx * dx + dz * dz);
    D_802436EA[0] = (dy << 12) / len3;
    D_802436E8 = (len2 << 12) / len3;
    pitch = vec_atan2(len2, dy);
    tab = (s32 *)stage_camera;
    tab[0] = (s16)pitch;
    yaw = vec_atan2(dx, dz);
    tab[1] = (s16)yaw - 0x400;
    tab[2] = v[6];
    q = (s32 *)tab;
    q[5] = v[0];
    q[6] = v[1];
    q[7] = v[2];
    v[7] = 0;
    {
        struct blk_80118DD4 *src = (struct blk_80118DD4 *)q;
        struct blk_80118DD4 *dst = (struct blk_80118DD4 *)q;
        *dst = *src;
    }
    scale_y = sin_table[q[0] & 0xFFF];
    scale_xz = sin_table[(*(volatile s32 *)q & 0xFFF) + 0x400];
    D_802436EA[0] = scale_y;
    D_802436E8 = scale_xz;
    camera_matrix_build((u8 *)q, world_matrix);
}

u32 isqrt(u32 n);
s32 vec_atan2(s32, s32);

void camera_look_angles(s32 *p, s32 *q)
{
    s32 s3;
    s32 s2;
    s32 s0;
    s32 r;
    s32 v;

    s3 = p[3] - p[0];
    s2 = p[5] - p[2];
    s0 = p[4] - p[1];
    r = (s16)vec_atan2(isqrt(s3 * s3 + s2 * s2), s0);
    v = r & 0xFFF;
    q[0] = r;
    if (r & 0x800) {
        v -= 0x1000;
    }
    q[0] = v;
    q[1] = (s16)vec_atan2(s3, s2) - 0x400;
    q[2] = p[6];
    q[5] = p[0];
    q[6] = p[1];
    q[7] = p[2];
}

u32 isqrt(u32 n);
s32 vec_atan2(s32, s32);

void camera_look_angles_x64(s32 *p, s32 *q)
{
    s32 a;
    s32 b;
    s32 c;
    s32 t;
    s32 u;
    s32 m;
    s32 r;
    s32 v;

    t = p[3];
    u = p[0];
    a = t - u;
    t = p[5];
    u = p[2];
    b = t - u;
    c = p[4];
    c -= p[1];
    m = a * a;
    t = b * b;
    r = (s16)vec_atan2(isqrt(m + t), c);
    v = r & 0xFFF;
    q[0] = r;
    if (r & 0x800) {
        v -= 0x1000;
    }
    q[0] = v;
    q[1] = (s16)vec_atan2(a, b) - 0x400;
    q[2] = p[6];
    q[5] = p[0];
    q[6] = p[1];
    q[7] = p[2];
    q[0] <<= 6;
    q[1] <<= 6;
    q[2] <<= 6;
}

void camera_matrix_build(u8 *, u8 *);

typedef struct CamRec_80119204 {
    s32 w[9];
} CamRec_80119204;

/* Copy camera record cam to the stage camera stage_camera, cache sin/cos of its first angle in D_802436EA /
   D_802436E8, then build the world matrix */
void camera_apply_stage(s32 *cam)
{
    s32 *src;
    u8 *world;
    s32 w1;
    s32 w2;
    u32 base;
    u32 p1;
    u32 p2;
    u16 si;
    u16 co;

    src = cam;
    *(CamRec_80119204 *)stage_camera = *(CamRec_80119204 *)src;
    base = (u32)sin_table;
    world = (u8 *)world_matrix;
    w1 = src[0];
    w2 = src[0];
    p1 = base + (w1 & 0xFFF) * 2;
    p2 = base + ((w2 & 0xFFF) + 0x400) * 2;
    si = *(u16 *)p1;
    co = *(u16 *)p2;
    D_802436EA[0] = si;
    D_802436E8 = co;
    camera_matrix_build((u8 *)src, world);
}

void camera_pitch_sincos_get(u16 *arg0, u16 *arg1) {
    *arg0 = *D_802436EA;
    *arg1 = D_802436E8;
}

void fighter_screen_side_update(void *arg0, void *arg1) {
    D_802436E4 = (s16) FIELD(D_802436E0, u16, 0);
    D_802436E6 = (s16) D_802436E0[1];
    FIELD(D_802436E0, u16, 0) = FIELD(arg0, s16, 0x11DC) >= FIELD(arg1, s16, 0x11DC);
    D_802436E0[1] = FIELD(arg1, s16, 0x11DC) >= FIELD(arg0, s16, 0x11DC);
}

s16 fighter_screen_side_get(s32 arg0) {
    return *(s16 *)(((s32) (arg0 << 0x10) >> 0xF) + (u32) D_802436E0);
}

void camera_matrix_build(u8 *, u8 *);

typedef struct CamRec_80119334 {
    s32 w[9]; /* w[0..2] angles (x64 in the record), then position and the rest */
} CamRec_80119334;

/* Copy a 36-byte camera record into the stage camera, scale its three angles by 1/64, cache sin/cos of the first
   angle, then build the world matrix */
void camera_apply_scaled(s32 *rec)
{
    CamRec_80119334 *cam;
    s32 v;
    s32 w;
    s32 x;
    s32 a;
    u16 co;
    u16 si;

    *(CamRec_80119334 *)stage_camera = *(CamRec_80119334 *)rec;
    cam = (CamRec_80119334 *)stage_camera;
    v = cam->w[0];
    if (v < 0) {
        v += 0x3F;
    }
    a = v >> 6;
    cam->w[0] = a;
    w = cam->w[1];
    if (w < 0) {
        w += 0x3F;
    }
    cam->w[1] = w >> 6;
    x = cam->w[2];
    if (x < 0) {
        x += 0x3F;
    }
    si = sin_table[a & 0xFFF];          /* sine table, 4096 = 1.0 */
    co = sin_table[(a & 0xFFF) + 0x400]; /* cosine: a quarter turn further */
    cam->w[2] = x >> 6;
    D_802436EA[0] = si;
    D_802436E8 = co;
    camera_matrix_build((u8 *)cam, world_matrix);
}

s16 fighter_screen_side_prev_get(s32 arg0)
{
    return *(s16 *)(((s32)(arg0 << 0x10) >> 0xF) + (u32)&D_802436E4);
}

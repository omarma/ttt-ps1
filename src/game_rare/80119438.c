/* Arcade program, 80119438 to 8011C000: match camera (tracking of the two fighters) and close-up cameras. */
#include "common.h"

void camera_fighter_points_update(void *a0, void *a1)
{
    typedef struct {
        s32 a;
        s32 b;
        s32 c;
    } Rec;
    s32 i;
    Rec *v3;
    Rec *a2;
    Player *p;

    i = 0;
    v3 = (Rec *)D_802E07E8;
    a2 = (Rec *)D_802E0808;
    p = a0;
    do {
        a2[i] = v3[i];
        if (((p->move->flags >> 20) & 3) != 0 || p->held != 0) {
            v3[i].a = p->cur[0];
            v3[i].b = p->bones[2].world.t[1] - 0x122;
            v3[i].c = p->cur[2];
        } else {
            v3[i].a = p->x;
            v3[i].b = p->bones[2].world.t[1] - 0x122;
            v3[i].c = p->z;
        }
        i++;
        p = a1;
    } while (i < 2);
}

void camera_fighter_points_update(void *, void *);
s32 isqrt_lzcs(s32);
s16 vec_atan2(s32, s32);

typedef struct Vec3_80119504 {
    s32 x, y, z;
} Vec3_80119504;

/* fighter side (0x11DC), kept in the low half of a word */
typedef union Side_80119504 {
    s32 w;
    s16 h;
} Side_80119504;

/* 12-bit angles: 0x1000 = 360 degrees */
#define SEXT12_80119504(x) ((((x) & 0x800) == 0) ? ((x) & 0xFFF) : ((x) | -0x1000))
#define ABS_80119504(x) ((x) < 0 ? -(x) : (x))

/* Steer the match camera toward the pair of fighters: steady counter D_802436FC, target yaw D_802436F8 with a dead
   zone D_802436FE, smoothed yaw D_80243704 (<< 6) whose catch-up speed D_80243720 follows the drift of the look-at
   points; snaps (returns 1) when the view lines up with the fighters, or on request (arg2) */
s32 camera_track_pair(Player *arg0, Player *arg1, s16 arg2)
{
    s32 unused[10];
    Side_80119504 side0, side1;
    s32 snapped;
    s16 yaw_bias;   /* always 0 */
    s16 zoom_min;   /* always 0x71: smallest dead zone */
    s32 dist_sum;
    s16 yaw;        /* yaw of the line between the two look-at points */
    s32 turn;
    s32 tmp;
    s32 diff;
    s32 delta;      /* signed yaw error, 12 bits */
    s32 err;        /* |delta| */
    s32 step;
    s32 base;
    Vec3_80119504 *cur;
    Vec3_80119504 *tgt;
    s32 dx, dy, dz;
    s32 diff18;
    s32 delta18;
    s32 err18;
    s32 rate;
    s32 clipped;
    s32 move;

    snapped = 0;
    camera_fighter_points_update((void *)arg0, (void *)arg1);
    if (arg0->unk_0DE == 0 && arg1->unk_0DE == 0) {
        D_80243701[0] = 1;
    } else {
        D_80243700 = 1;
    }
    side0.h = AS(u16, arg0->head_screen_x);
    side1.h = AS(u16, arg1->head_screen_x);
    /* D_802E07E8: the two look-at points (x, y, z) */
    if (side0.h < side1.h) {
        yaw = vec_atan2(D_802E07E8[3] - D_802E07E8[0], D_802E07E8[5] - D_802E07E8[2]);
    } else {
        yaw = vec_atan2(D_802E07E8[0] - D_802E07E8[3], D_802E07E8[2] - D_802E07E8[5]);
    }
    /* steady counter D_802436FC: grows to 0x30 while the yaw moves less than 0x17 per frame */
    turn = (D_802436FA - yaw) & 0xFFF;
    if (turn >= 0x800) {
        tmp = 0x1000 - turn;
    } else {
        tmp = turn;
    }
    if (tmp >= 0x17) {
        D_802436FC = 0;
    } else if (D_802436FC < 0x30) {
        D_802436FC++;
    }
    D_802436FA = yaw;
    if (D_80243700 != 0) {
        D_802436FC = 0;
    }
    if (D_80243701[0] != 0 && D_80243700 != 0) {
        D_80243700 = 0;
        D_80243701[0] = 0;
        D_802436FC = 0x15;
    }
    /* steady: turn the camera yaw D_802436F8 toward yaw, the dead zone D_802436FE shrinking to 0x71 */
    if (D_802436FC >= 0x30) {
        D_802436FC = 0x30;
        diff = yaw - D_802436F8;
        delta = SEXT12_80119504(diff);
        err = ABS_80119504(delta);
        if (err < D_802436FE && err >= 0x71) {
            D_802436FE = err;
        }
        if (D_802436FE < err) {
            tmp = D_802436F8;
            if (delta != 0) {
                step = err - D_802436FE;
                if (delta < 0) {
                    tmp -= step;
                } else {
                    tmp += step;
                }
            }
            D_802436F8 = tmp;
        }
    }
    dist_sum = 0;
    yaw_bias = 0;
    zoom_min = 0x71;
    /* drift: distance between the smoothed points D_802E0808 and the look-at points D_802E07E8 (height / 4 with a
       dead zone of 25) */
    cur = (Vec3_80119504 *)D_802E0808;
    do {
        base = (s32)cur;
    } while (0);
    tgt = (Vec3_80119504 *)D_802E07E8;
again:
    dx = tgt->x - cur->x;
    dy = (tgt->y - cur->y) / 4;
    if (dy >= 0 ? dy < 0x19 : -dy < 0x19) {
        dy = 0;
    }
    dz = tgt->z - cur->z;
    dist_sum += isqrt_lzcs(dx * dx + dy * dy + dz * dz);
    cur++;
    tgt++;
    if ((s32)cur < base + 0x18) {
        goto again;
    }
    dist_sum <<= 2;
    if (D_80243700 != 0) {
        dist_sum = 0;
    }
    /* catch-up speed D_80243720 moves a quarter of the way toward 4 * drift */
    diff = dist_sum - D_80243720[0];
    diff -= diff * 0x60 / 128;
    D_80243720[0] += diff;
    /* D_80243704 (yaw << 6, 18 bits) moves toward D_802436F8 << 6 by at most the catch-up speed, then at most 0x91 */
    diff18 = (D_802436F8 << 6) - D_80243704;
    if ((diff18 & 0x20000) == 0) {
        delta18 = diff18 & 0x3FFFF;
    } else {
        delta18 = diff18 | 0xFFFC0000;
    }
    err18 = delta18;
    if (err18 < 0) {
        err18 = -err18;
    }
    rate = 0;
    if (delta18 != 0) {
        rate = D_80243720[0];
        if (delta18 < 0) {
            rate = -rate;
        }
    }
    if (rate >= 0) {
        if (err18 >= rate) {
            clipped = rate;
        } else {
            goto clip_err;
        }
    } else {
        if (err18 < -rate) {
clip_err:
            if (rate != 0) {
                clipped = err18;
                if (rate < 0) {
                    clipped = -clipped;
                }
            } else {
                clipped = 0;
            }
        } else {
            clipped = rate;
        }
    }
    rate = clipped;
    if (rate >= 0) {
        move = rate;
        if (rate >= 0x92) {
            goto clip_max;
        }
    } else {
        move = rate;
        if (-rate >= 0x92) {
clip_max:
            move = 0;
            if (rate != 0) {
                move = 0x91;
                if (rate < 0) {
                    move = -0x91;
                }
            }
        }
    }
    D_80243704 += move;
    /* framing check on the fighters' positions (0x53C x, 0x544 z) */
    if (D_802436FC >= 0x15) {
        s32 px, pz, qx, qz;
        s16 yaw_pair;   /* yaw of the line between the fighters */
        s16 yaw_mid;    /* yaw from the camera (stage_camera +0x14 x, +0x1C z) to their mid-point */
        s16 yaw_perp;
        s16 off;
        Camera *cam;
        s32 mid_x;

        px = arg0->cur[0];
        pz = arg0->cur[2];
        qx = arg1->cur[0];
        qz = arg1->cur[2];
        if (side0.h < side1.h) {
            yaw_pair = vec_atan2(qx - px, qz - pz);
        } else {
            yaw_pair = vec_atan2(px - qx, pz - qz);
        }
        mid_x = (px + qx) / 2;
        cam = stage_camera;
        yaw_mid = vec_atan2(mid_x - cam->x, (pz + qz) / 2 - cam->z);
        yaw_perp = vec_atan2(px - qx, pz - qz);
        off = ABS_80119504(SEXT12_80119504(yaw_mid - yaw_perp));
        if (off > 0x400) {
            off = 0x800 - off;
        }
        /* the view direction is within 0x271 (55 degrees) of the fighters' line: snap */
        if (off < 0x271) {
            D_802436FE = zoom_min;
            D_802436F8 = yaw_pair + yaw_bias;
            D_80243704 = D_802436F8 << 6;
            camera_fighter_points_update((void *)arg0, (void *)arg1);
            snapped = rate = 1;
            ((Vec3_80119504 *)D_802E0808)[0] = ((Vec3_80119504 *)D_802E07E8)[0];
            ((Vec3_80119504 *)D_802E0808)[1] = ((Vec3_80119504 *)D_802E07E8)[1];
            D_80243720[0] = 0;
        }
    }
    /* forced snap requested by the caller */
    if (arg2 != 0) {
        D_802436FE = zoom_min;
        D_802436F8 = yaw + yaw_bias;
        D_80243704 = D_802436F8 << 6;
        camera_fighter_points_update((void *)arg0, (void *)arg1);
        ((Vec3_80119504 *)D_802E0808)[0] = ((Vec3_80119504 *)D_802E07E8)[0];
        ((Vec3_80119504 *)D_802E0808)[1] = ((Vec3_80119504 *)D_802E07E8)[1];
        D_80243720[0] = 0;
    }
    return snapped;
}

typedef struct Cam_80119B68 {
    s32 w[9];
} Cam_80119B68;

s32 isqrt_lzcs(s32);
s16 vec_atan2(s32, s32);
void memset(void *, s32, s32);

/* One step of the match camera: aims at the two fighters (records at D_802E07E8), eases the zoom and the angle,
   writes the camera record D_802E07B8 and copies it to stage_camera */
s32 camera_follow_step(s32 unused0, s32 unused1, s16 yaw, s16 pitch, s32 dist, s32 arg5)
{
    s32 tgt[3];
    s32 sp20[4];
    s32 sp30[3];
    s32 rec[2][3];
    s32 sp58[2];
    s32 ret;
    u16 flag;
    s16 i;
    s32 b, c, d, e;
    s32 bmin, ofs;
    s32 mid_x, mid_z;
    s32 cs, sn;
    s16 cos_y, sin_y, cos_p, sin_p;
    s32 lo, k0, k1, nx, ny;
    s32 *near_r, *far_r;
    s32 *fbase;
    s16 zoom;
    s32 zt, za;
    s16 ya, yb;
    s32 lim, t4, t6;
    s32 q0, q1, qa, qb, mag;
    s32 tz, ty;
    s32 cz, dz;

    memset(sp20, 0, 0x10);
    ret = 0;
    flag = arg5;
    if ((arg5 << 16) != 0) {
        s16 fcs, fsn;
        s32 *fb;
        s32 fmx, fmz;
        s16 yi;
        fb = D_802E07E8;
        fmx = (fb[0] + fb[3]) / 2;
        fmz = (fb[2] + fb[5]) / 2;
        yi = yaw + 0xC00;
        fcs = sin_table[(yi & 0xFFF) + 0x400];
        fsn = sin_table[yi & 0xFFF];
        tgt[0] = fmx + (dist * fcs) / 4096;
        tz = fmz + (dist * fsn) / 4096;
        ty = D_802E07D0;
    } else {
        s32 ang, ai, dx, dz;
        s32 ecs, esn;
        {
            s32 *fe;
            fe = D_802E07E8;
            {
                s32 *cb;
                cb = D_802E07B8;
                ang = yaw - cb[1];
            }
            ai = ang & 0xFFF;
            mid_x = (fe[0] + fe[3]) / 2;
            mid_z = (fe[2] + fe[5]) / 2;
        }
        dx = D_802E07B8[5] - mid_x;
        dz = D_802E07B8[7] - mid_z;
        if (ang & 0x800) {
            ai |= ~0xFFF;
        }
        ecs = sin_table[(ai & 0xFFF) + 0x400];
        esn = sin_table[ai & 0xFFF];
        tgt[0] = (ecs * dx - esn * dz) / 4096 + mid_x;
        tz = (esn * dx + ecs * dz) / 4096;
        ty = D_802E07B8[6];
        tz += mid_z;
    }
    tgt[2] = tz;
    tgt[1] = ty;
    do {
    } while (0);
    memset(sp30, 0, 0xC);
    i = 0;
    fbase = D_802E07E8;
    cos_y = sin_table[((-yaw) & 0xFFF) + 0x400];
    sin_y = sin_table[(-yaw) & 0xFFF];
    cos_p = sin_table[((-pitch) & 0xFFF) + 0x400];
    sin_p = sin_table[(-pitch) & 0xFFF];
    for (; i < 2; i++) {
        s32 dx, dy, dz, q;
        s32 *fp;
        fp = (s32 *)(i * 12 + (u32)fbase);
        dx = fp[0] - tgt[0];
        dz = fp[2] - tgt[2];
        dy = fp[1] - tgt[1];
        rec[i][0] = (cos_y * dx - sin_y * dz) / 4096;
        q = (sin_y * dx + cos_y * dz) / 4096;
        sp58[i] = q;
        rec[i][2] = (cos_p * q - sin_p * dy) / 4096;
        rec[i][1] = (sin_p * q + cos_p * dy) / 4096;
    }
    if (rec[0][0] < rec[1][0]) {
        rec[0][0] -= 0x12C;
        rec[1][0] += 0x12C;
    } else {
        rec[0][0] += 0x12C;
        rec[1][0] -= 0x12C;
    }
    bmin = sp58[1];
    if (sp58[0] < bmin) {
        bmin = sp58[0];
    }
    e = -0x1C2 - tgt[1];
    t4 = (cos_p * bmin - sin_p * e) / 4096;
    t6 = (sin_p * bmin + cos_p * e) / 4096;
    e = -0x370 - tgt[1];
    ofs = dist - (cos_p * bmin - sin_p * e) / 4096;
    k0 = rec[0][2] + ofs;
    q0 = (rec[0][0] * D_802434B8) / k0;
    k1 = rec[1][2] + ofs;
    q1 = (rec[1][0] * D_802434B8) / k1;
    rec[0][2] = k0;
    rec[1][2] = k1;
    sp30[2] -= ofs;
    do {
    } while (0);
    t4 += ofs;
    if (q0 < q1) {
        near_r = rec[0];
        far_r = rec[1];
    } else {
        near_r = rec[1];
        far_r = rec[0];
        q0 ^= q1;
        q1 ^= q0;
        q0 ^= q1;
    }
    d = q0 - q1;
    if (d >= 0 ? d - 0x178 > 0 : (q1 - q0) - 0x178 > 0) {
        s32 n0, sl;
        sl = (D_802434B8 * (far_r[0] - near_r[0]) - (far_r[2] - near_r[2]) * 0xBC) / 376;
        sp30[0] = near_r[0] - (-(sl * 0xBC)) / D_802434B8;
        n0 = near_r[2] - sl;
        t4 -= n0;
        sp30[2] += n0;
        rec[0][2] -= n0;
        rec[1][2] -= n0;
    } else {
        s32 n0, f0;
        nx = (far_r[2] * 0x8C) / D_802434B8;
        ny = (-(near_r[2] * 0x8C)) / D_802434B8;
        n0 = near_r[0];
        f0 = far_r[0];
        if (nx - (f0 - n0) < ny || (flag << 16) != 0) {
            sp30[0] = n0 - ((n0 - f0) * near_r[2]) / (near_r[2] + far_r[2]);
        } else if (q0 < -0x8C) {
            sp30[0] = n0 - ny;
        } else if (q1 >= 0x8D) {
            sp30[0] = f0 - nx;
        }
    }
    zt = (sin_table[(pitch & 0xFFF) + 0x400] * (0x94 - (D_802434B8 * 0x1C2) / dist)) / 4096;
    za = zt + 0x80;
    zoom = zt;
    ya = (rec[0][1] * D_802434B8) / rec[0][2];
    yb = (rec[1][1] * D_802434B8) / rec[1][2];
    if (ya < yb) {
        cz = rec[0][1];
        dz = rec[0][2];
    } else {
        cz = rec[1][1];
        dz = rec[1][2];
    }
    lim = dz - t4;
    lim = lim * (zoom - (s16)za);
    lim = (lim - D_802434B8 * (cz - t6)) / (s16)za - t4;
    if (lim > 0) {
        t4 += lim;
        sp30[2] -= lim;
        rec[0][2] += lim;
        rec[1][2] += lim;
    }
    lo = zoom * t4;
    cs = sin_table[(pitch & 0xFFF) + 0x400];
    sn = sin_table[pitch & 0xFFF];
    b = t6 - lo / D_802434B8;
    sp30[1] = b;
    qa = (sp30[2] * cs - b * sn) / 4096;
    qb = (sp30[2] * sn + b * cs) / 4096;
    {
        s32 p0, p1, p2, p3;
        s32 cs, sn;
        cs = sin_table[(yaw & 0xFFF) + 0x400];
        sn = sin_table[yaw & 0xFFF];
        p0 = sp30[0] * cs;
        p1 = qa * -sn;
        p2 = sp30[0] * sn;
        p3 = qa * cs;
        sp20[0] = (p0 + p1) / 4096;
        sp20[2] = (p2 + p3) / 4096;
    }
    sp20[1] = qb;
    sp20[0] += tgt[0] - D_802E07B8[5];
    sp20[1] += tgt[1] - D_802E07B8[6];
    sp20[2] += tgt[2] - D_802E07B8[7];
    if ((flag << 16) != 0) {
        D_802436F0 = (s16)yaw << 6;
        D_802436F4 = (s16)pitch << 6;
        D_802E07B8[5] += sp20[0];
        D_802E07B8[6] += sp20[1];
        D_802E07B8[7] += sp20[2];
    } else {
        s32 da, wr, sh;
        {
            s32 hd;
            hd = vec_atan2(sp20[0], sp20[2]) - 0x400;
            da = D_802E07B8[1] - hd;
        }
        if (!(da & 0x800)) {
            wr = da & 0xFFF;
        } else {
            wr = da | ~0xFFF;
        }
        mag = wr;
        if (mag < 0) {
            mag = -mag;
        }
        if (mag >= 0x400) {
            c = 0x10;
        } else {
            c = (mag * 12) / 1024 + 4;
        }
        da = yaw - D_802E07BC;
        if (!(da & 0x800)) {
            wr = da & 0xFFF;
        } else {
            wr = da | ~0xFFF;
        }
        sh = wr << 6;
        *(volatile s32 *)&D_802436F0 += sh - (sh * (0x80 - c)) / 128;
        da = pitch - *(volatile s32 *)D_802E07B8;
        if (!(da & 0x800)) {
            wr = da & 0xFFF;
        } else {
            wr = da | ~0xFFF;
        }
        {
            s32 sp;
            sp = wr;
            sp <<= 6;
            D_802436F4 += sp - (sp * (0x80 - c)) / 128;
        }
        sp30[0] = (sp20[0] * c) / 128;
        sp30[1] = (sp20[1] * c) / 128;
        sp30[2] = (sp20[2] * c) / 128;
        D_802E07B8[5] += sp30[0];
        D_802E07B8[6] += sp30[1];
        D_802E07B8[7] += sp30[2];
        ret = isqrt_lzcs(sp30[0] * sp30[0] + sp30[1] * sp30[1] + sp30[2] * sp30[2]);
    }
    D_802E07B8[1] = D_802436F0 / 64;
    D_802E07B8[0] = D_802436F4 / 64;
    D_802E07B8[2] = 0;
    *(Cam_80119B68 *)stage_camera = *(Cam_80119B68 *)D_802E07B8;
    {
        s32 ai;
        u16 su, cu;
        s16 *tb;
        tb = sin_table;
        ai = D_802E07B8[0] & 0xFFF;
        su = tb[ai];
        cu = sin_table[ai + 0x400];
        D_802436EA[0] = su;
        D_802436E8 = cu;
    }
    return ret;
}

typedef struct {
    s32 w[3];
} Rec12_8011A980;
typedef struct {
    s32 pad0[4];
    s32 z;
} Pos_8011A980;
void camera_apply_stage(s32 *cam);
void camera_fighter_points_update(void *a0, void *a1);

/* Reset the camera globals, fill the camera record D_802E07B8 from the two fighters' positions and the scale table,
   call camera_apply_stage, then copy the record to D_802E0808 */
void cam_init_pair(Player *arg0, Player *arg1)
{
    s32 sum;
    s32 scale;
    s32 temp_v0;
    s32 k;
    s32 kv;
    s32 h;
    s32 t;
    s32 sgn;
    s32 zs;

    sum = arg0->x + arg1->x;
    kv = D_802434B8;
    D_802E07B8[6] = -0x4EB;
    D_80243708[0] = 0;
    D_802436F8 = 0;
    D_80243704 = 0;
    D_80243720[0] = 0;
    D_802436FA = 0;
    t = D_80016B48[0];
    D_802436F0 = 0;
    scale = t << 6;
    h = sum + ((u32)sum >> 31);
    k = kv * 0x6E0;
    sgn = k >> 31;
    D_802E07B8[5] = h >> 1;
    D_802436F4 = scale + ((sgn << 8) & 0xFF);
    /* z midpoint minus the depth offset; the (zs << n) & 0xFF terms are always 0 */
    zs = ((Pos_8011A980 *)arg0)->z + ((Pos_8011A980 *)arg1)->z;
    D_802E07B8[7] = zs / 2 - k / 212 + ((zs << 8) & 0xFF) + ((zs << 9) & 0xFF) + ((zs << 10) & 0xFF);
    do {
    } while (0);
    D_802E07B8[0] = scale / 64;
    D_802E07B8[1] = 0;
    D_802E07B8[2] = 0;
    D_802E07B8[8] = 0;
    camera_apply_stage(D_802E07B8);

    D_80243700 = 0;
    D_80243701[0] = 0;
    D_8024370A = 0;
    D_80243714[0] = 0;
    D_80243718 = 0;
    D_8024371C = 0;
    D_802436FC = 0x30;
    D_802436FE = 0x71;
    temp_v0 = (D_802434B8 * 0x6E0) / 212;
    D_8024370C = temp_v0;
    D_80243710 = temp_v0;
    camera_fighter_points_update(arg0, arg1);

    *(Rec12_8011A980 *)D_802E0808 = *(Rec12_8011A980 *)D_802E07E8;
    ((Rec12_8011A980 *)D_802E0808)[1] = ((Rec12_8011A980 *)D_802E07E8)[1];
    D_80243720[0] = 0;
}

s32 camera_track_pair(Player *, Player *, s16);
s32 camera_follow_step(s32, s32, s16, s16, s32, s32);
s32 camera_track_enabled_test();

/* One fixed-point tracking step of the camera accumulator (D_8024371C) toward a target (D_80243718, 18-bit wrap),
   re-seeding the target with an LCG (x*69069) when it is reached */
void camera_track_step(u32 arg0, u16 *arg1, s32 arg2)
{
    s16 n;
    s32 moved;
    s32 active;
    s32 speed;
    s32 diff;
    s32 step;
    s32 mag;
    s32 seed;
    s32 x;
    s32 target;
    s32 new_target;
    u32 cnt_lo;
    s32 cnt_raw;

    n = (s16)arg2;
    moved = camera_track_pair((s32)arg0, (s32)arg1, n);
    cnt_raw = D_80243704;
    cnt_lo = (u32)cnt_raw >> 6;
    if (cnt_raw < 0) {
        cnt_raw += 0x3F;
        cnt_lo = (u32)cnt_raw >> 6;
    }
    active = 0;
    if (n != 0 || moved != 0) {
        active = 1;
    }
    speed = camera_follow_step((s32)arg0, (s32)arg1, (s16)cnt_lo, (s16)(D_8024371C / 64), D_80243710, active);
    if (camera_track_enabled_test() != 0) {
        diff = D_80243718 - D_8024371C;
        if ((diff & 0x20000) == 0) {
            diff = diff & 0x3FFFF;
        } else {
            diff = diff | 0xFFFC0000;
        }
        step = 0;
        if (diff != 0) {
            if (diff < 0) {
                step = -(speed << 6) / 1024;
            } else {
                step = speed / 16;
            }
        }
        mag = diff;
        if (mag < 0) {
            mag = -mag;
        }
        if (step >= 0 ? mag < step : mag < -step) {
            if (step != 0) {
                if (step < 0) {
                    mag = -mag;
                }
            } else {
                mag = 0;
            }
        } else {
            mag = step;
        }

        D_8024371C += mag;
        target = D_80243718;
        if (D_8024371C == target) {
            D_80243714[0] = D_80243714[0] + 1;
        }
        if (D_80243714[0] == 1) {
            D_80243714[0] = 0;
            if (target == 0) {
                seed = lcg_seed + 1;
                x = seed * 69069;
                lcg_seed = x;
                new_target = 728 * ~((u32)x >> 30);
            } else {
                new_target = 0;
            }
            D_80243718 = new_target;
        }
    }
}

void camera_track_step_mode0_scratch(u32 a0, u16 *a1)
{
    camera_track_step(a0, a1, 0);
}

void camera_track_step(u32, u16 *, s32);

void camera_track_step_mode1(s32 a0, s32 a1)
{
    camera_track_step((u32)a0, (u16 *)a1, 1);
}

void camera_fighter_points_update(void *, void *);
s32 camera_follow_step(s32, s32, s16, s16, s32, s32);

void camera_fighter_follow_scaled_update(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4)
{
    camera_fighter_points_update(arg0, arg1);
    camera_follow_step(arg0, arg1, (s16)arg2, (s16)arg3, (D_802434B8 * 0x6E0) / 212, (s16)arg4);
}

s32 camera_track_pair(Player *, Player *, s16);
s32 camera_follow_step(s32, s32, s16, s16, s32, s32);

/* Call camera_track_pair on the pair, then camera_follow_step with D_80243704 / 64 and D_802434B8 * 0x6E0 / 212; the
   last argument is 1 if the angle a3 or the first result is nonzero */
s32 camera_scaled_step(s32 a0, s32 a1, s32 a2, s32 a3)
{
    s32 k2;
    s16 s0;
    s32 r;
    s32 flag;
    s32 fl;

    k2 = a2;
    s0 = (s16)a3;
    r = camera_track_pair(a0, a1, s0);
    flag = 0;
    if (s0 != 0 || r != 0) {
        flag = 1;
    }
    fl = flag;
    flag = 0;
    return camera_follow_step(a0, a1, (s16)(D_80243704 / 64), (s16)k2, (D_802434B8 * 0x6E0) / 212, fl);
}

void camera_track_hold_set_maybe(void)
{
    D_80243700 = 1;
}

void camera_track_release_set_maybe(void)
{
    D_80243701[0] = 1;
}

void camera_track_flags_mask_maybe(void) {
    *D_80243708 &= 3;
}

typedef struct CamRec_8011AF94 {
    s32 w[9];
} CamRec_8011AF94;

/* Copy the 36-byte camera script record D_802E07B8 to rec, rec->w[1] = D_802436F0 / 64 */
void camera_pitch_script_load(CamRec_8011AF94 *rec)
{
    *rec = *(CamRec_8011AF94 *)D_802E07B8;
    rec->w[1] = D_802436F0 / 64;
}

typedef struct CamRec_8011AFF0 {
    s32 w[9];
} CamRec_8011AFF0;

/* Copy a 36-byte camera script record to D_802E07B8, then D_802436F0 = rec[1] << 6, D_802436F8 = (s16)rec[1] */
void camera_pitch_script_step(CamRec_8011AFF0 *rec)
{
    *(CamRec_8011AFF0 *)D_802E07B8 = *rec;
    D_802436F0 = rec->w[1] << 6;
    D_802436F8 = rec->w[1];
}

void camera_fighter_points_update(void *, void *);
s32 camera_follow_step(s32, s32, s16, s16, s32, s32);

s32 camera_fighter_follow_update(s32 arg0, s32 arg1, s16 arg2, s16 arg3, s32 arg4, s16 arg5)
{
    camera_fighter_points_update(arg0, arg1);
    camera_follow_step(arg0, arg1, arg2, arg3, arg4, arg5);
}

typedef struct CamRec_8011B0E0 {
    s32 w[9];
} CamRec_8011B0E0;

/* Copy the camera script record D_802E07B8 to the stage camera stage_camera, cache sin/cos of its first angle in
   D_802436EA / D_802436E8 */
void camera_script_to_stage(void)
{
    s32 a;
    u32 base;
    u32 p1;
    u32 p2;
    u16 si;
    u16 co;

    *(CamRec_8011B0E0 *)stage_camera = *(CamRec_8011B0E0 *)D_802E07B8;
    base = (u32)sin_table;
    a = D_802E07B8[0] & 0xFFF;
    p1 = base + a * 2;
    p2 = base + (a + 0x400) * 2;
    si = *(u16 *)p1;
    co = *(u16 *)p2;
    D_802436EA[0] = si;
    D_802436E8 = co;
}

typedef struct CamRec_8011B174 {
    s32 w[9];
} CamRec_8011B174;

/* Copy a camera record to the stage camera stage_camera, cache sin/cos of its first angle in D_802436EA / D_802436E8 */
void camera_arg_to_stage(CamRec_8011B174 *rec)
{
    s32 a;
    s32 w1;
    s32 w2;
    u32 base;
    u32 p1;
    u32 p2;
    u16 si;
    u16 co;

    *(CamRec_8011B174 *)stage_camera = *rec;
    base = (u32)sin_table;
    w1 = rec->w[0];
    w2 = rec->w[0];
    p1 = base + (w1 & 0xFFF) * 2;
    p2 = base + ((w2 & 0xFFF) + 0x400) * 2;
    si = *(u16 *)p1;
    co = *(u16 *)p2;
    D_802436EA[0] = si;
    D_802436E8 = co;
}

void cam_aim_angles(s32 *v);

typedef struct {
    s32 w[9]; /* camera script record: w[5..7] = position */
} CamRec_8011B20C;

/* eye offsets, 14 rows of x, y, z */
typedef struct { s16 x, y, z; } Off_8011B20C;
extern Off_8011B20C Offs_8011B20C[] ALIAS("D_80016B50");

/* Step the lap counter D_80242F98 (|count| % 14 picks an eye offset), set both fighters' camera fields, reset the
   camera, then key the eye at script position + offset and the target at the script position (height = mean of both
   fighters), and hand eye and target to cam_aim_angles */
void cam_pair_step(s32 unused, Player *arg1, Player *arg2)
{
    CamRec_8011B20C rec;
    s32 blk[8]; /* cam_aim_angles block: eye xyz, target xyz, two zero words */
    u16 raw;
    s32 sx;
    s16 cnt;
    s16 idx;
    s32 ox;
    s32 oy;
    s32 oz;
    s32 half;
    s32 px;
    s32 py;
    s32 pz;

    raw = D_80242F98[0];
    arg1->head_screen_x = -0x64;
    arg2->head_screen_x = 0x64;
    sx = (s16)raw;
    sx = sx >= 0 ? sx : -sx;
    cnt = sx;
    idx = cnt % 14;
    D_80242F98[0] = raw + 1;
    cam_init_pair((void *)arg1, (void *)arg2);
    camera_track_step_mode1(arg1, arg2);
    camera_pitch_script_load((void *)&rec);

    px = rec.w[5];
    py = rec.w[6];
    pz = rec.w[7];
    half = (arg1->z + arg2->z) / 2;
    D_80243728 = 0x35;
    D_8024372A = 0;
    blk[6] = 0;
    blk[7] = 0;
    ox = Offs_8011B20C[idx].x;
    oy = Offs_8011B20C[idx].y;
    oz = Offs_8011B20C[idx].z;
    D_80243738 = px;
    D_8024373C = py;
    D_80243740 = pz;
    D_80243744 = px;
    D_80243748 = py;
    /* the (half << n) & 0xFF terms are always 0 */
    D_8024374C = half + ((half << 8) & 0xFF);
    D_8024372C = px + ox;
    D_80243730 = py + oy;
    D_80243734 = pz + oz;
    blk[0] = D_8024372C;
    blk[1] = D_80243730;
    blk[2] = D_80243734;
    blk[3] = px;
    blk[4] = py;
    blk[5] = half + ((half << 9) & 0xFF);
    cam_aim_angles(blk);
}

typedef struct {
    s32 rec[5]; /* angles: [0] pitch (atan2 of height over ground distance), [1] yaw - 0x400, [2] roll */
    s32 pos[5]; /* eased eye position x, y, z */
    s32 blk[8]; /* cam_aim_angles block: eye xyz, target xyz, two zero words */
} Loc_8011B37C;
extern const s16 sin_table_c_8011B37C[] ALIAS("sin_table");
void cam_aim_angles(s32 *v);
s32 isqrt_lzcs(s32);
s16 vec_atan2(s32 x, s32 y);

/* Ease the camera position from key D_8024372C to key D_80243738 (sine-eased step D_8024372A / D_80243728), aim it
   at the target D_80243744, hand eye and target to cam_aim_angles, then advance the step or reset the camera angles */
s32 cam_lerp_step(void)
{
    Loc_8011B37C L;
    s16 ratio;
    s32 dx;
    s32 dz;

    ratio = sin_table_c_8011B37C[((D_8024372A << 10) / D_80243728) & 0xFFF];
    L.pos[0] = D_8024372C + ((D_80243738 - D_8024372C) * ratio) / 4096;
    L.pos[1] = D_80243730 + ((D_8024373C - D_80243730) * ratio) / 4096;
    L.pos[2] = D_80243734 + ((D_80243740 - D_80243734) * ratio) / 4096;
    dx = D_80243744 - L.pos[0];
    dz = D_8024374C - L.pos[2];
    L.rec[0] = vec_atan2(isqrt_lzcs(dx * dx + dz * dz), D_80243748 - L.pos[1]);
    L.rec[1] = vec_atan2(dx, dz) - 0x400;
    L.rec[2] = 0;
    L.blk[6] = 0;
    L.blk[7] = 0;
    L.blk[3] = D_80243744;
    L.blk[4] = D_80243748;
    L.blk[5] = D_8024374C;
    L.blk[0] = L.pos[0];
    L.blk[1] = L.pos[1];
    L.blk[2] = L.pos[2];
    cam_aim_angles(L.blk);

    if (D_8024372A >= D_80243728) {
        L.rec[1] = 0;
        L.rec[0] = 0;
        camera_pitch_script_step((void *)L.rec);
        return 1;
    }
    D_8024372A = (u16)D_8024372A + 1;
    return 0;
}

void camera_look_angles_x64(s32 *p, s32 *q);

static inline void camera_aim_8011B558(u8 *obj, s32 *src, s32 *dst)
{
    s32 p[8];
    s32 q[10];
    s32 *cam;
    s32 *aim;
    s32 t;
    s32 r;
    s32 v;

    dst[5] = src[0];
    dst[6] = src[1];
    dst[7] = src[2];
    p[6] = 0;
    p[0] = dst[5];
    p[1] = dst[6];
    p[2] = dst[7];
    cam = (s32 *)(obj + 0x53C);
    aim = (s32 *)(obj + 0xB2C);
    p[3] = cam[0];
    p[4] = cam[1];
    p[5] = cam[2];
    camera_look_angles_x64(p, dst);
    p[4] = aim[1] - 0x122;
    camera_look_angles_x64(p, q);
    t = q[0] + 0xFA4;
    v = dst[0];
    r = t;
    if (v < t) {
        r = v;
    }
    dst[0] = r;
    p[4] = 0;
    camera_look_angles_x64(p, q);
    t = q[0] - 0x1B05;
    v = dst[0];
    r = t;
    if (v < t) {
        r = v;
    }
    dst[0] = r;
    if (D_8030584C[0] != 0 && r < 0) {
        dst[0] = 0;
    }
}

/* Picks a random eye point around the fighter (angle from the LCG lcg_seed minus yaw/16, radius from D_802434B8,
   sin/cos table sin_table) in words 5..7 of camera_shot_a, then aims at the fighter (inlined camera_aim_fighter
   body) */
void camera_shot_a_random_place(void *arg0)
{
    Player *p;
    s32 *vec;
    s32 *aux;
    s32 *out;
    s16 *tab;
    s32 seed;
    s32 yaw;
    s32 rnd;
    s32 t;
    s32 ang;
    s32 idx;
    s32 c1;
    s32 c2;
    s32 radius;
    s32 sx;
    s32 sz;
    s32 px;
    s32 pz;
    s32 py;
    s32 pos[3];

    p = (Player *)arg0;
    vec = p->cur;
    aux = (s32 *)((u8 *)p + 0xB2C);
    yaw = p->rot;
    lcg_seed = (lcg_seed + 1) * 69069;
    seed = lcg_seed;
    rnd = ((((u32)seed >> 16) * 227) >> 16) + 0x38F;
    if (yaw < 0) {
        yaw += 0xF;
    }
    t = rnd - (yaw >> 4);
    tab = sin_table;
    ang = t & 0xFFF;
    idx = ang + 0x400;
    c1 = tab[idx];
    radius = (D_802434B8 * 0x1450) / 955 + 0x5A0;
    c2 = tab[ang];
    out = camera_shot_a;
    sx = radius * c1;
    if (sx < 0) {
        sx += 0xFFF;
    }
    sz = radius * c2;
    px = p->cur[0] + (sx >> 12);
    out[5] = px;
    pos[0] = px;
    if (sz < 0) {
        sz += 0xFFF;
    }
    pz = vec[2] + (sz >> 12);
    out[7] = pz;
    pos[2] = pz;
    if (D_8030584C[0] != 0) {
        py = aux[1] - 0x122;
        out[6] = py;
        pos[1] = py;
    }
    if (D_8030584C[0] != 0) {
        py = aux[1] - 0x122;
    } else {
        py = -0x352;
    }
    out[6] = py;
    pos[1] = py;
    camera_aim_8011B558((u8 *)p, pos, camera_shot_a);
}

s32 isqrt_lzcs(s32);
void camera_look_angles_x64(s32 *p, s32 *q);
void camera_apply_scaled(s32 *rec);

/* same work as camera_aim_fighter */
static inline void camera_aim_8011B7D0(Player *p, s32 *src, s32 *dst)
{
    s32 *cur;
    s32 *joint;
    s32 a[7];
    s32 out[10];
    s32 v;

    dst[5] = src[0];
    dst[6] = src[1];
    dst[7] = src[2];
    a[6] = 0;
    a[0] = dst[5];
    a[1] = dst[6];
    a[2] = dst[7];
    cur = p->cur;
    a[3] = cur[0];
    a[4] = cur[1];
    a[5] = cur[2];
    joint = (s32 *)((u8 *)p + 0xB2C);
    camera_look_angles_x64(a, dst);

    a[4] = joint[1] - 0x122;
    camera_look_angles_x64(a, out);
    v = out[0] + 0xFA4;
    if (dst[0] < v) v = dst[0];
    dst[0] = v;

    a[4] = 0;
    camera_look_angles_x64(a, out);
    v = out[0] - 0x1B05;
    if (dst[0] < v) v = dst[0];
    dst[0] = v;
    if (D_8030584C[0] != 0 && v < 0) {
        dst[0] = 0;
    }
}

/* Moves the camera eye (words 5..7 of camera_shot_a) toward the fighter, aims at it, then eases the two angles 1/32
   of the way */
void camera_shot_a_update(Player *p)
{
    s32 in[3];
    s32 out[10];
    s32 *g;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 d;
    s32 t;
    s32 v;
    s32 x;
    s32 *q;
    s32 *h;
    s32 *cur;

    g = camera_shot_a;
    cur = p->cur;
    dx = cur[0] - g[5];
    dy = cur[1] - g[6];
    dz = cur[2] - g[7];
    d = isqrt_lzcs(dx * dx + dy * dy + dz * dz);
    if (d - (D_802434B8 * 0x1450) / 955 > 0) {
        g[5] += dx * 8 / d;
        g[6] += dy * 8 / d;
        g[7] += dz * 8 / d;
    }
    in[0] = g[5];
    in[1] = g[6];
    in[2] = g[7];
    camera_aim_8011B7D0(p, in, out);

    /* ease the two angles 1/32 of the way (differences on 18 bits) */
    x = camera_shot_a[0];
    t = out[0];
    t -= x;
    q = camera_shot_a;
    if (!(t & 0x20000)) {
        v = (t & 0x3FFFF) / 32;
    } else {
        v = (s32)(t | 0xFFFC0000) / 32;
    }
    q[0] = x + v;

    h = camera_shot_a;
    x = h[1];
    t = out[1] - x;
    if (!(t & 0x20000)) {
        v = (t & 0x3FFFF) / 32;
    } else {
        v = (s32)(t | 0xFFFC0000) / 32;
    }
    h[1] = x + v;

    camera_apply_scaled(camera_shot_a);
}

void camera_look_angles_x64(s32 *p, s32 *q);

/* Copy src into dst[5..7], run camera_look_angles_x64 on the fighter's aim block and clamp dst[0] between two bounds
   from its result, zero it when D_8030584C is set and dst[0] < 0 */
void camera_aim_fighter(u8 *obj, s32 a1, s32 *src, s32 *dst)
{
    s32 p[8];
    s32 q[10];
    s32 *cam;
    s32 *aim;
    s32 t;
    s32 r;
    s32 v;

    dst[5] = src[0];
    dst[6] = src[1];
    dst[7] = src[2];
    p[6] = 0;
    p[0] = dst[5];
    p[1] = dst[6];
    p[2] = dst[7];
    cam = (s32 *)(obj + 0x53C);
    aim = (s32 *)(obj + 0xB2C);
    p[3] = cam[0];
    p[4] = cam[1];
    p[5] = cam[2];
    camera_look_angles_x64(p, dst);
    p[4] = aim[1] - 0x122;
    camera_look_angles_x64(p, q);
    t = q[0] + 0xFA4;
    v = dst[0];
    r = t;
    if (v < t) {
        r = v;
    }
    dst[0] = r;
    p[4] = 0;
    camera_look_angles_x64(p, q);
    t = q[0] - 0x1B05;
    v = dst[0];
    r = t;
    if (v < t) {
        r = v;
    }
    dst[0] = r;
    if (D_8030584C[0] != 0 && r < 0) {
        dst[0] = 0;
    }
}

void camera_aim_fighter(u8 *obj, s32 a1, s32 *src, s32 *dst);
/* camera_aim_fighter reads its source in the third argument and writes to the fourth, but the arcade program calls
   it here with three arguments: kept as it is (no direct call of camera_shot_b_init was found) */
void camera_aim_fighter_8011BC48(u8 *obj, s32 *in, s32 *dst) ALIAS("camera_aim_fighter");

extern const s16 D_80016BAC_ro_8011BC48[] ALIAS("D_80016BAC");
extern const s16 D_80016BA4_ro_8011BC48[] ALIAS("D_80016BA4");
extern const s16 D_80016BB4_ro_8011BC48[] ALIAS("D_80016BB4");

/* Places the camera point around the fighter p: three draws of the lcg pick a distance, a side offset and a height,
   the offsets are turned by the fighter's angle, a fourth draw mirrors them, then the point is added to p's camera
   pivot and camera_aim_fighter adjusts it */
void camera_shot_b_init(Player *p)
{
    s32 in[3];
    u32 r1;
    u32 r2;
    u32 r3;
    u32 r4;
    s32 dist;
    s32 side;
    s32 height;
    s32 k;
    s32 co;
    s32 s;
    s32 z1;
    s32 z2;
    s32 *g;
    s32 x1;
    s32 x2;
    s32 y1;
    s32 y2;

    r1 = (lcg_seed + 1) * 69069;
    lcg_seed = r1;
    side = D_80016BA4_ro_8011BC48[((r1 >> 16) * 3) >> 16];
    r2 = (r1 + 1) * 69069;
    lcg_seed = r2;
    dist = D_80016BAC_ro_8011BC48[((r2 >> 16) * 3) >> 16];
    r3 = (r2 + 1) * 69069;
    lcg_seed = r3;
    height = D_80016BB4_ro_8011BC48[((r3 >> 16) * 3) >> 16];
    if (height < -0x79D) {
        dist = 0x898;
    }
    k = 0x400 - p->rot / 16;
    s = sin_table[(k & 0xFFF) + 0x400];
    co = *(s16 *)((u32)sin_table + (k & 0xFFF) * 2);
    camera_shot_b_drift_maybe[0] = -s / 512;
    D_80243754[0] = -co / 512;
    x1 = dist * co;
    x2 = dist * -s;
    y1 = side * s;
    y2 = side * co;
    r4 = (r3 + 1) * 69069;
    lcg_seed = r4;
    if ((r4 >> 16) <= 0x7FFF) {
        x1 = -x1;
        x2 = -x2;
    }
    z1 = y1 + x1;
    g = camera_shot_b;
    g[5] = p->cur[0] + z1 / 4096;
    in[0] = g[5];
    z2 = y2 + x2;
    g[6] = height;
    in[1] = height;
    g[7] = p->cur[2] + z2 / 4096;
    in[2] = g[7];
    camera_aim_fighter_8011BC48((u8 *)p, in, g);
}

s32 isqrt_lzcs(s32 n);
void camera_apply_scaled(s32 *rec);
void camera_aim_fighter(u8 *obj, s32 a1, s32 *src, s32 *dst);
void camera_aim_fighter_3(u8 *obj, s32 *in, s32 *dst) ALIAS("camera_aim_fighter");

/* Per-frame update of the camera point camera_shot_b: drift, pull back toward the fighter within a distance limit,
   aim (camera_aim_fighter), ease pitch (1/32) and yaw (1/16), raise the eye according to the pitch */
void camera_shot_b_update(Player *p)
{
    s32 in[3];
    s32 out[10];
    s32 *g;
    s32 *q;
    s32 *h;
    s32 *k;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 xx;
    s32 zz;
    s32 t;
    s32 r;
    s32 v;
    s32 x;
    s32 u;
    s32 w;

    g = camera_shot_b;
    g[5] += camera_shot_b_drift_maybe[0];
    g[7] += D_80243754[0];
    dx = p->cur[0] - g[5];
    xx = dx * dx;
    dy = p->cur[1] - g[6];
    dz = p->cur[2] - g[7];
    zz = dz * dz;
    t = (D_802434B8 * 4410) / 955 - isqrt_lzcs(xx + dy * dy + zz);
    if (t > 0) {
        r = isqrt_lzcs(xx + zz);
        g[5] -= t * dx / r / 16;
        g[7] -= t * dz / r / 16;
    }
    q = camera_shot_b;
    in[0] = q[5];
    in[1] = q[6];
    in[2] = q[7];
    camera_aim_fighter_3((u8 *)p, in, out);
    if ((((s32)q << 8) & 0xFF) != 0) x = 0;
    x = camera_shot_b[0];
    u = out[0] - x;
    if (!(u & 0x20000)) {
        v = (u & 0x3FFFF) / 32;
    } else {
        v = (s32)(u | 0xFFFC0000) / 32;
    }
    q[0] = x + v;

    h = camera_shot_b;
    x = h[1];
    u = out[1] - x;
    if (!(u & 0x20000)) {
        v = (u & 0x3FFFF) / 16;
    } else {
        v = (s32)(u | 0xFFFC0000) / 16;
    }
    h[1] = x + v;

    k = camera_shot_b;
    if (camera_shot_b[0] > 0) {
        w = -(sin_table[(camera_shot_b[0] >> 6) & 0xFFF] * 7500) / 4096;
        if (w < k[6]) {
            k[6] += (w - k[6]) / 16;
        }
    }
    camera_apply_scaled(camera_shot_b);
}

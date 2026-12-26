/* Camera: functions 8014C00C-80150000 of the arcade program. */
#include "common.h"

void camera_work_shot_id_clear(void) {
    *D_803057EC = -1;
}

s32 vec_atan2(s32, s32, s32);

s32 camera_pair_yaw_get(Player *a0, Player *a1)
{
    s32 r;

    if (a0->head_screen_x < a1->head_screen_x) {
        r = vec_atan2(camera_fighter_points[4] - camera_fighter_points[0], camera_fighter_points[6] - camera_fighter_points[2], camera_fighter_points[4]);
    } else {
        r = vec_atan2(camera_fighter_points[0] - camera_fighter_points[4], camera_fighter_points[2] - camera_fighter_points[6], camera_fighter_points[0]);
    }
    return r << 6;
}

s32 cam8(s32, s32, s32, s32, s32, s32, s32, s32) ALIAS("camera_yaw_apply");

s32 camera_yaw_apply_shot_clear(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6)
{
    D_803057EC[0] = -1;
    cam8(a0, a1, a4, a5, a6, 1, a3, 0);
    return 0;
}

typedef struct {
    u8 buf[0x3000];
    u8 *rd;
    u8 *wr;
    s32 avail;
} CamStream_8014C0D4;

s32 rand(void);
s32 rom_read_sync(u32 dest, u32 addr, s32 len);

#ifndef PORT_PS1   /* replaced by src/port/camera.c */
s32 camera_stream_read(s32 a, u16 *b, s32 c)
{
    CamStream_8014C0D4 *st;
    s32 *acc;
    s32 i;
    s32 k;
    s32 ret;
    u32 addr;
    s32 off;
    s32 used;
    s32 len;
    s32 n;
    u32 bits;
    s16 v;
    s32 t;
    s16 h;
    s32 w;
    CamStream_8014C0D4 *cs;

    if (a != 0) {
        ret = -1;
        a += ret;
        for (k = 0; k < 8; k++) {
            ((s32 *)D_80305AA0)[k] = 0;
            ((s32 *)D_80305AC0)[k] = 0;
            ((s16 *)D_80305AE0)[k] = 0;
        }
        st = (CamStream_8014C0D4 *)camera_stream_buf;
        st->wr = (u8 *)st;
        st->rd = (u8 *)st;
        *(volatile u16 *)0x1FB80000 = rand();
        *(volatile u32 *)0x1FB00000 = (u32)(camera_scripts - 0x50) ^ 0xAAAAAAAA;
        *(volatile u32 *)0x1FB00000 = ((u32)(D_80020364 + 0x7AC) & 0x55005555) | 0xA90000;
        *(volatile u32 *)0x1FB00000;
        addr = *(volatile u32 *)0x1FB80000 & 0xFFFF0000;
        addr += 0xAEE761A0;
        addr += ((u32 *)camera_stream_tab)[a];
        off = addr & 3;
        addr -= off;
        D_80243980 = addr;
        rom_read_sync((u32)st->wr, addr, 0x40);
        len = 0x40;
        n = len - off;
        st->avail = len;
        st->wr += st->avail;
        st->avail = n;
        D_80243980 += 0x40;
        st->rd += off;
        if (c == 0) {
            ret = *st->rd++;
            st->avail = n - 1;
        }
        return ret;
    }
    st = (CamStream_8014C0D4 *)camera_stream_buf;
    if (st->avail < 0x21) {
        rom_read_sync((u32)st->wr, D_80243980, 0x40);
        st->wr += 0x40;
        st->avail += 0x40;
        D_80243980 += 0x40;
    }
    used = 2;
    i = 0;
    cs = st;
    bits = *cs->rd++;
    bits |= *cs->rd++ << 8;
    for (; i < 8; i++) {
        acc = (s32 *)D_80305AC0;
        t = bits & 3;
        bits >>= 2;
        switch (t) {
        case 0:
            v = 0;
            break;
        case 1:
            v = ((s16 *)D_80305AE0)[i];
            break;
        case 2:
            used += 1;
            v = (s8)*cs->rd++;
            break;
        case 3:
            used += 2;
            v = *cs->rd++;
            v |= *cs->rd++ << 8;
            break;
        }
        ((s16 *)D_80305AE0)[i] = v;
        /* delta-coded channels: accumulate and write to their slot of the output record */
        switch (i) {
        case 0:
            h = v + *(s32 *)D_80305AC0;
            b[1] = h;
            *(s32 *)D_80305AC0 = h;
            break;
        case 1:
            h = v + acc[1];
            b[5] = h;
            acc[1] = h;
            break;
        case 2:
            h = v + acc[2];
            b[0] = h;
            acc[2] = h;
            break;
        case 3:
            h = v + acc[3];
            b[2] = h;
            acc[3] = h;
            break;
        case 4:
            h = v + acc[4];
            b[4] = h;
            acc[4] = h;
            break;
        case 5:
            h = v + acc[5];
            b[6] = h;
            acc[5] = h;
            break;
        case 6:
            w = v + acc[6];
            *(s32 *)(b + 10) = w;
            acc[6] = w;
            break;
        case 7:
            w = v + acc[7];
            *(s32 *)(b + 8) = w;
            acc[7] = w;
            break;
        }
    }
    if (c != 0) {
        *(s32 *)(b + 8) = 0x80;
    }
    ((CamStream_8014C0D4 *)camera_stream_buf)->avail -= used;
}
#endif

typedef struct {
    s16 x;
    s16 z;
    s16 pad[2];
} Pt2_8014C4E8;

s32 cam_read_8014C4E8(s32 a, u16 *b, s32 c) ALIAS("camera_stream_read");
s32 cam_side_8014C4E8(Pt2_8014C4E8 *, Pt2_8014C4E8 *, Pt2_8014C4E8 *) ALIAS("func_8019078C");
s32 camera_track_shot_start_noaim(s32 arg0, s32 arg1, s32 arg2);
s32 cam_dir_8014C4E8(s32, u8 *, u8 *) ALIAS("camera_track_shot_start_aim");
s32 camera_seq_value_get_maybe(Player *arg0);
s32 camera_seq_shot_index_get(u32 a0);
s32 camera_track_view(u8 *p, u8 *q);
void ai_work_reset_maybe(void);
extern s32 cam_state_8014C4E8[] ALIAS("D_803057F0");

s32 camera_track_shot_update(s32 a0, Player *p, Player *q)
{
    Pt2_8014C4E8 lim;
    Pt2_8014C4E8 a;
    Pt2_8014C4E8 mid;
    Pt2_8014C4E8 spare;
    s32 side;
    s32 v;
    s32 seg;
    s32 n;
    s32 ang;
    s32 m;
    s32 old;
    s32 kind;
    s32 r;
    s32 *cam;
    s32 *c;
    s32 *c2;

    if (a0 != 0) {
        D_8030581C[0] = 0;
        n = cam_read_8014C4E8(a0, 0, 0);
        cam_read_8014C4E8(0, camera_eye, 0);
        switch (n) {
        case 0:
            ang = (0x400 - q->rot / 16) & 0xFFF;
            break;
        case 4:
            ang = (0x400 - q->rot / 16) & 0xFFF;
            break;
        case 1:
            ang = (0x800 - q->rot / 16) & 0xFFF;
            break;
        case 2:
            ang = -(q->rot / 16) & 0xFFF;
            break;
        case 3:
        case 5:
            ang = -(q->rot / 16 + 0x400) & 0xFFF;
            break;
        }
        c = camera_work;
        c[0x68 / 4] = ang;
        c[0x8C / 4] = q->x;
        c[0x90 / 4] = q->y;
        c[0x94 / 4] = q->z;
    } else {
        c2 = camera_work;
        if ((s32)p->move == c2[0x60 / 4]) {
            goto test;
        }
        if (p->held <= 0) {
            goto test;
        }
        if ((p->move->flags >> 23) == 0x11) {
            goto test;
        }
        old = ((Move *)c2[0x60 / 4])->flags >> 23;
        c2[0x60 / 4] = (s32)p->move;
        kind = p->move->flags >> 23;
        if (kind < 0x68) {
            m = 1;
        } else if (old != 0x9E) {
            m = 0;
        } else {
            m = (kind != 0x9F) << 1;
        }
        switch (m) {
        case 1:
            a.x = (s16)p->cur[0];
            a.z = (s16)q->cur[0];
            mid.x = (p->cur[0] + q->cur[0]) / 2;
            mid.z = (p->cur[2] + q->cur[2]) / 2;
            lim.x = camera_eye[0];
            lim.z = camera_eye[2];
            side = cam_side_8014C4E8(&a, &mid, &lim);
            m = 0;
            if (side <= 0) {
                m = side < 0;
            }
            camera_track_shot_start_noaim(m, (s32)p, (s32)q);
            return -1;
        case 2:
            cam_dir_8014C4E8(0, p, q);
        case 0:
            break;
        }
        seg = camera_seq_value_get_maybe(p);
        cam = camera_work;
        cam[0x54 / 4] = seg;
        v = camera_seq_shot_index_get(seg);
        cam[0x58 / 4] = v;
        cam_read_8014C4E8(-v, 0, 0);
        cam_read_8014C4E8(0, camera_eye, 0);
        cam[0x84 / 4] = 0;
    }
test:
    if (cam_state_8014C4E8[0] < 0) {
        r = camera_track_view(p, q);
    } else {
        ai_work_reset_maybe();
    }
    return r;
}

typedef struct {
    s16 x, y, z, w;
} SVec_8014C81C;

typedef struct {
    SVec_8014C81C a;
    SVec_8014C81C b;
    s32 ret;
    s32 n;
    s32 pad;
} SVec2_8014C81C;

typedef struct {
    s32 x, y, z, pad;
} Vec4_8014C81C;

typedef struct {
    s32 w[7];
} Rec28_8014C81C;

s32 cam_look_8014C81C(s32 *q, Vec4_8014C81C a, Vec4_8014C81C b, s32 n, s32 m) ALIAS("camera_view_build");
s32 cam_store_8014C81C(Rec28_8014C81C r, s32 n) ALIAS("camera_key_set");

s32 camera_track_view(u8 *p, u8 *q0)
{
    s32 spare[2];
    SVec2_8014C81C v[2];
    Rec28_8014C81C q;
    Vec4_8014C81C A;
    Vec4_8014C81C B;
    s32 *c;
    s32 *c2;
    SVec2_8014C81C *d;
    s32 n;
    s32 ret;
    s32 sn;
    s32 cs;
    s32 k;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 ang;

    d = (SVec2_8014C81C *)camera_eye;
    n = d->n;
    v[1].a = ((SVec2_8014C81C *)camera_eye)->a;
    c = camera_work;
    v[1].b = d->b;
    if (c[0xA0 / 4] != 0) {
        v[1].a.z = -v[1].a.z;
        v[1].b.z = -v[1].b.z;
    }
    ang = c[0x68 / 4] & 0xFFF;
    sn = sin_table[ang];
    cs = sin_table[ang + 0x400];
    if (c[0xB0 / 4] != 0) {
        k = c[0xA4 / 4];
        dx = v[1].a.x * k / n;
        dy = v[1].a.y * k / n;
        dz = v[1].a.z * k / n;
        v[1].a.x = v[1].b.x + dx;
        v[1].a.y = v[1].b.y + dy;
        v[1].a.z = v[1].b.z + dz;
        n = k;
    } else {
        v[1].a.x = v[1].b.x + v[1].a.x;
        v[1].a.y = v[1].b.y + v[1].a.y;
        v[1].a.z = v[1].b.z + v[1].a.z;
    }
    c2 = camera_work;
    A.x = c2[0x8C / 4] + (cs * v[1].a.x - sn * v[1].a.z) / 4096;
    A.z = c2[0x94 / 4] + (sn * v[1].a.x + cs * v[1].a.z) / 4096;
    B.x = c2[0x8C / 4] + (cs * v[1].b.x - sn * v[1].b.z) / 4096;
    B.z = c2[0x94 / 4] + (sn * v[1].b.x + cs * v[1].b.z) / 4096;
    A.y = c2[0x90 / 4] + v[1].a.y;
    B.y = c2[0x90 / 4] + v[1].b.y;
    cam_look_8014C81C(q.w, A, B, 0, n);
    cam_store_8014C81C(q, 2);
    c2[0x84 / 4]++;
    ret = ((SVec2_8014C81C *)camera_eye)->ret;
    camera_stream_read(0, camera_eye, 0);
    return ret;
}

typedef struct {
    s16 x, y, z, w;
} SVec_8014CBC8;

typedef struct {
    SVec_8014CBC8 a;
    SVec_8014CBC8 b;
    s32 ret;
    s32 n;
    s32 pad;
} SVec2_8014CBC8;

typedef struct {
    s32 x, y, z, pad;
} Vec4_8014CBC8;

typedef struct {
    s32 w[7];
} Rec28_8014CBC8;

s32 cam_look_8014CBC8(s32 *q, Vec4_8014CBC8 a, Vec4_8014CBC8 b, s32 n, s32 m) ALIAS("camera_view_build");
s32 cam_store_8014CBC8(Rec28_8014CBC8 r, s32 n) ALIAS("camera_key_set");

s32 camera_seq_shot_index_get(u32 a0);
extern s16 *const cam_tab_ro_8014CBC8[] ALIAS("D_8019AA24");

s32 camera_stream_track_step_maybe(void)
{
    s32 spare[2];
    SVec2_8014CBC8 v[2];
    Rec28_8014CBC8 q;
    Vec4_8014CBC8 A;
    Vec4_8014CBC8 B;
    s32 *c;
    s32 *c2;
    SVec2_8014CBC8 *d;
    s32 n;
    s32 ret;
    s32 sn;
    s32 cs;
    s32 k;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 ang;
    u16 *e;
    s32 sh;
    s32 seg;

    d = (SVec2_8014CBC8 *)camera_eye;
    n = d->n;
    v[1].a = ((SVec2_8014CBC8 *)camera_eye)->a;
    c = camera_work;
    v[1].b = d->b;
    ang = c[0x68 / 4] & 0xFFF;
    sn = sin_table[ang];
    cs = sin_table[ang + 0x400];
    ret = 0;
    if (c[0xB0 / 4] != 0) {
        k = c[0xA4 / 4];
        dx = v[1].a.x * k / n;
        dy = v[1].a.y * k / n;
        dz = v[1].a.z * k / n;
        v[1].a.x = v[1].b.x + dx;
        v[1].a.y = v[1].b.y + dy;
        v[1].a.z = v[1].b.z + dz;
        n = k;
    } else {
        v[1].a.x = v[1].b.x + v[1].a.x;
        v[1].a.y = v[1].b.y + v[1].a.y;
        v[1].a.z = v[1].b.z + v[1].a.z;
    }
    c2 = camera_work;
    A.x = c2[0x8C / 4] + (cs * v[1].a.x - sn * v[1].a.z) / 4096;
    A.z = c2[0x94 / 4] + (sn * v[1].a.x + cs * v[1].a.z) / 4096;
    B.x = c2[0x8C / 4] + (cs * v[1].b.x - sn * v[1].b.z) / 4096;
    B.z = c2[0x94 / 4] + (sn * v[1].b.x + cs * v[1].b.z) / 4096;
    A.y = c2[0x90 / 4] + v[1].a.y;
    B.y = c2[0x90 / 4] + v[1].b.y;
    cam_look_8014CBC8(q.w, A, B, 0, n);
    cam_store_8014CBC8(q, 2);
    c2[0x84 / 4]++;
    e = camera_eye;
    camera_stream_read(0, e, 1);
    if ((s16)e[5] + (s16)e[1] >= 0) {
        D_80243984++;
        sh = cam_tab_ro_8014CBC8[D_80243988][D_80243984];
        if (sh < 0) {
            seg = -1;
        } else {
            seg = -camera_seq_shot_index_get(sh);
        }
        if (seg < 0) {
            ret = 1;
        } else {
            D_8030581C[0] = 0;
            camera_stream_read(seg, 0, 1);
            camera_stream_read(0, camera_eye, 1);
        }
    }
    return ret;
}

s32 camera_seq_shot_index_get(u32 a0);
s32 camera_stream_read(s32 a, u16 *b, s32 c);
void camera_replay_clear_maybe(void);
s32 camera_stream_track_step_maybe(void);
s32 camera_key_apply(s32);
extern s16 *const cam_tab_ro[] ALIAS("D_8019AA24");

s32 camera_track_start_step(s32 a0)
{
    s32 v;
    s32 r;
    s32 *c;

    if (a0 != 0) {
        if ((u32)(a0 - 1) >= 2) {
            a0 = 1;
        }
        a0 = a0 - 1;
        {
            s16 *const *t = cam_tab_ro;
            v = t[a0][0];
        }
        D_80243988 = a0;
        D_80243984 = 0;
        if (v < 0) {
            a0 = -1;
        } else {
            a0 = -camera_seq_shot_index_get(v);
        }
        camera_work[0x58 / 4] = -1;
        camera_work[0xC / 4] = 0x1000;
        camera_work[0xA8 / 4] = 0x258;
        camera_work[0x84 / 4] = 0;
        D_80243938[0] = 0;
        camera_work[0x8C / 4] = 0;
        camera_work[0x90 / 4] = 0;
        camera_work[0x94 / 4] = 0;
        camera_work[0x68 / 4] = 0;
        camera_work[0xA0 / 4] = 0;
        camera_work[0x4 / 4] = 0;
        camera_work[0x8 / 4] = 0;
        camera_work[0xB0 / 4] = 0;
        camera_work[0xAC / 4] = 0x7D0;
        camera_stream_read(a0, 0, 1);
        camera_stream_read(0, camera_eye, 1);
        camera_replay_clear_maybe();
    }
    c = camera_work;
    if (c[0x58 / 4] < 0) {
        c[0x68 / 4] = 0;
        r = camera_stream_track_step_maybe();
        camera_key_apply(2);
        return r;
    }
    return 1;
}

void camera_track_count_clear(void)
{
    s32 *p;

    p = camera_work;
    p[0x21] = -1;
    p[0x27] = 0;
    D_8024398C = -1;
}

s32 camera_track_aux_clear_maybe(void) {
    *D_80305834 = 0;
    D_8024398C = -1;
    return 0;
}

s32 camera_seq_shot_index_get(u32 a0);
extern s16 *const cam_tab_ro[] ALIAS("D_8019AA24");

s32 camera_track_seg_get(s32 arg0)
{
    s16 r;

    r = cam_tab_ro[D_80243988][arg0];
    if (r < 0) {
        return -1;
    }
    return -camera_seq_shot_index_get(r);
}

typedef struct {
    s16 x;
    s16 z;
    s16 pad[2];
} Pt2;

s32 func_8019078C(Pt2 *, Pt2 *, Pt2 *);

s32 camera_eye_side_test_maybe(Player *p1, Player *p2)
{
    Pt2 lim;
    Pt2 a;
    Pt2 mid;
    s32 r;

    a.x = (s16)p1->cur[0];
    a.z = (s16)p2->cur[0];
    mid.x = (p1->cur[0] + p2->cur[0]) / 2;
    mid.z = (p1->cur[2] + p2->cur[2]) / 2;
    lim.x = camera_eye[0];
    lim.z = camera_eye[2];
    r = func_8019078C(&a, &mid, &lim);
    if (r > 0) {
        return 0;
    }
    return r < 0;
}

s32 camera_stream_read(s32 a, u16 *b, s32 c);

/* Calls camera_stream_read twice: with a0, a null pointer and 0, then with 0, camera_eye and 0. */
void camera_stream_load_eye(s32 a0)
{
    camera_stream_read(a0, NULL, 0);
    camera_stream_read(0, camera_eye, 0);
}

typedef struct {
    u16 flags;
    s16 chance;
    s16 value[2];
} CamStep_8014D268;

typedef struct {
    CamStep_8014D268 *steps;
    s16 count;
    s16 start;
    s16 mark;
    s16 first;
} CamScript_8014D268;

extern const CamScript_8014D268 cam_scripts_ro[] ALIAS("camera_scripts");

s32 camera_scripts_init_maybe(void)
{
    u32 j;
    s32 i;
    s32 total;
    s32 acc;
    s32 first;
    s32 mark;
    CamStep_8014D268 *c;
    s32 one;

    if (D_802431A8 != 0) {
        return 0;
    }
    for (j = 0; j < 0x128; j++) {
        acc = 0;
        first = -1;
        mark = -1;
        total = 0;
        c = cam_scripts_ro[j].steps;
        for (i = 0; i < cam_scripts_ro[j].count; i++) {
            if ((c->flags & 3) && first < 0) {
                first = acc;
            }
            if (c->flags & 0x10) {
                c->flags &= ~0x10;
                if (mark < 0) {
                    mark = acc;
                    if (mark <= 0) {
                        mark = -1;
                    }
                }
            }
            one = 1;
            if ((c->flags & 3) == one && c->value[0] != c->value[1]) {
                c->flags = (c->flags & ~3) | 2;
            }
            total += c->chance;
            c->chance += acc;
            acc = c->chance;
            c++;
        }
        c = cam_scripts_ro[j].steps;
        for (i = 0; i < cam_scripts_ro[j].count; i++) {
            c->chance = (c->chance << 12) / total;
            c++;
        }
        if (mark < 0) {
            ((CamScript_8014D268 *)cam_scripts_ro)[j].mark = 0x1000;
        } else {
            ((CamScript_8014D268 *)cam_scripts_ro)[j].mark = (mark << 12) / total;
        }
        ((CamScript_8014D268 *)cam_scripts_ro)[j].start = 0x1000;
        ((CamScript_8014D268 *)cam_scripts_ro)[j].first = first;
    }
    D_802431A8 = 1;
    return 0;
}

typedef struct {
    u16 flags;
    s16 chance;
    s16 value[2];
} CamStep;

typedef struct {
    CamStep *steps;
    s16 pad[2];
    s16 range[2];
} CamScript;

s32 rand(void);
s32 ai_rand_range(s32);

s32 camera_seq_pick(u32 kind, u32 side, s32 *out)
{
    s32 t;
    CamStep *s;
    s32 cnt;
    s32 mode;
    u32 pick;
    s32 v;
    s32 *cam;

    if (kind >= 0x128) {
        kind = 0;
    }
    switch (D_8030584C[0]) {
    case 0:
        t = rand() & 0xFFF;
        break;
    case 1:
        t = ai_rand_range(((CamScript *)camera_scripts)[kind].range[0]);
        break;
    case 2:
        t = ai_rand_range(((CamScript *)camera_scripts)[kind].range[1]);
        break;
    }
    s = ((CamScript *)camera_scripts)[kind].steps;
    cnt = 0;
    while (s->chance < t) {
        s++;
        cnt++;
    }
    mode = 0;
    pick = mode < side;
    *out = cnt;
    v = s->value[pick];
    cam = camera_work;
    if ((s->flags & 3) == 1) {
        mode = pick;
    }
    cam[0xA0 / 4] = mode;
    D_802431B0 = kind;
    D_802431AC = v;
    return v;
}

s32 camera_seq_value_get_maybe(Player *arg0)
{
    u32 idx;
    s32 mode;
    s32 *cam;
    u32 n;
    u32 side;
    u8 *p;
    u16 h;
    s32 r;

    idx = (u32)arg0->move->flags >> 23;
    cam = camera_work;
    n = cam[0x34 / 4];
    if (idx >= 0x128) {
        idx = 0;
    }
    mode = 0;
    side = (u32)mode < n;
    p = *(u8 **)(camera_scripts + idx * 0xC);
    p = p + (cam[0x5C / 4] << 3);
    h = FIELD(p, u16, 0);
    r = FIELD(p + (side << 1), s16, 4);
    if ((h & 3) == 1) {
        mode = side;
    }
    cam[0xA0 / 4] = mode;
    D_802431B8 = idx;
    D_802431B4 = r;
    return r;
}

s32 camera_throw_shot_over(Player *p, Player *q)
{
    Move *pm;
    Move *qm;
    u16 *a2;
    u16 *a3;
    s32 k1;
    s32 k2;
    s32 t0;
    s32 t1;

    if (p->held <= 0) {
        if (q->held >= 0)
            goto one;
    }
    pm = ((u8 *)p->move);
    if ((pm->flags >> 23) == 3)
        goto one;
    t1 = -1;
    if (D_803057E0[0] == 1)
        goto none;
    qm = ((u8 *)q->move);
    a2 = (u16 *)pm->props;
    k1 = p->anim_frame;
    k2 = q->anim_frame;
    a3 = (u16 *)qm->props;
    t0 = t1;
    if (qm->attrs & 0x400000)
        goto one;
    if (a2 != NULL && *a2 != 0) {
        do {
            if ((a2[1] & 0xFF00) == 0x1800)
                t1 = a2[0] - k1;
            a2 += 2;
        } while (*a2 != 0);
    }
    if (a3 != NULL && *a3 != 0) {
        do {
            if ((a3[1] & 0xFF00) == 0x1900)
                t0 = a3[0] - k2;
            a3 += 2;
        } while (*a3 != 0);
    }
    if (t1 < 0) {
        if (t0 < 0) {
none:
            return 0;
        }
    }
    if (t0 < t1) {
        if (t1 != 0 || p->transition == 0x20)
            goto zero;
one:
        return 1;
    }
    if (t0 != 0)
        goto zero;
    if (p->transition != 0x20)
        return 1;
zero:
    return 0;
}

void ai_work_reset_maybe(void);
s32 camera_seq_pick(u32, u32, s32 *);

s32 camera_throw_shot_pick(Player *p1, Player *p2, s32 use2, s32 a3)
{
    s32 *cam;
    s32 n;
    s32 v;
    s32 t;
    s32 r;
    s32 out;
    u8 *b;
    s32 off;

    if (use2 == 0) {
        p2 = p1;
    }
    cam = camera_work;
    r = 0;
    if (cam[0x54 / 4] >= 0) {
        ai_work_reset_maybe();
        return -1;
    }
    n = camera_seq_pick((u32)p2->move->flags >> 23, a3, &out);
    cam[0x54 / 4] = n;
    cam[0x5C / 4] = out;
    if (n < 0) {
        return -1;
    } else {
        if ((u32)n < 0x1E) {
            v = ((s16 *)camera_seq_shot_index)[n];
        } else if ((u32)n < 0x232) {
            t = n + -0x1D;
            v = -t;
        } else {
            v = 0;
        }
        camera_work[0x58 / 4] = v;
        if (v < 0) {
            camera_work[0x60 / 4] = (s32)p2->move;
            camera_work[0x48 / 4] = 0;
        } else if (v > 0) {
            b = camera_seq_shots_table;
            n = camera_work[0x54 / 4];
            {
                s32 w;
                s32 idx;

                if ((u32)n < 0x1E) {
                    w = ((s16 *)camera_seq_shot_index)[n];
                    idx = w - 1;
                } else {
                    if ((u32)n < 0x232) {
                        t = n + -0x1D;
                        w = -t;
                    } else {
                        w = 0;
                    }
                    idx = w - 1;
                }
                off = idx * 20;
            }
            r = *(s16 *)(b + off);
            camera_work[0x60 / 4] = (s32)p2->move;
            camera_work[0x48 / 4] = r < 2;
        } else {
            return -1;
        }
    }
    return r;
}

void ai_work_reset_maybe(void);
s32 camera_seq_pick(u32, u32, s32 *);

s32 camera_move_seq_pick_set(Player *p2, s32 a1, s32 a3)
{
    s32 *cam;
    s32 n;
    s32 v;
    s32 t;
    s32 r;
    s32 out;
    u8 *b;
    s32 off;

    cam = camera_work;
    r = 0;
    if (cam[0x54 / 4] < 0) {
        ai_work_reset_maybe();
        return -1;
    }
    n = camera_seq_pick((u32)p2->move->flags >> 23, a3, &out);
    cam[0x54 / 4] = n;
    cam[0x5C / 4] = out;
    if (n < 0) {
        return -1;
    } else {
        if ((u32)n < 0x1E) {
            v = ((s16 *)camera_seq_shot_index)[n];
        } else if ((u32)n < 0x232) {
            t = n + -0x1D;
            v = -t;
        } else {
            v = 0;
        }
        camera_work[0x58 / 4] = v;
        if (v < 0) {
            camera_work[0x60 / 4] = (s32)p2->move;
            camera_work[0x48 / 4] = 0;
        } else if (v > 0) {
            b = camera_seq_shots_table;
            n = camera_work[0x54 / 4];
            {
                s32 w;
                s32 idx;

                if ((u32)n < 0x1E) {
                    w = ((s16 *)camera_seq_shot_index)[n];
                    idx = w - 1;
                } else {
                    if ((u32)n < 0x232) {
                        t = n + -0x1D;
                        w = -t;
                    } else {
                        w = 0;
                    }
                    idx = w - 1;
                }
                off = idx * 20;
            }
            r = *(s16 *)(b + off);
            D_803057E0[0] = r < 2;
        } else {
            return -1;
        }
    }
    return r;
}

s32 camera_seq_shot_index_get(u32 a0)
{
    s32 x;

    if (a0 < 0x1E) {
        return *(s16 *)(a0 * 2 + (u32)camera_seq_shot_index);
    }
    if (a0 >= 0x232) {
        return 0;
    }
    x = (s32)a0 + -0x1D;
    return -x;
}

s32 camera_seq_record_field2_get(void)
{
    s32 x;
    s32 v;
    s32 idx;
    s32 t;
    s32 off;
    u8 *b;

    b = camera_seq_shots_table;
    x = D_803057EC[0];
    if ((u32)x < 0x1E) {
        v = ((s16 *)camera_seq_shot_index)[x];
        idx = v - 1;
    } else {
        if ((u32)x < 0x232) {
            t = x - 0x1D;
            v = -t;
        } else {
            v = 0;
        }
        idx = v - 1;
    }
    off = idx * 20;
    return *(s16 *)(b + off + 2);
}

typedef struct {
    s16 a;
    s16 b;
    s16 yaw[4];
    s16 pitch[4];
} CamAngles;

s32 rand(void);

s32 camera_seq_shot_angles(s32 kind, s32 *yaw, s32 *pitch)
{
    s32 r;
    u32 base;

    r = rand();
    base = (u32)camera_seq_shots_table;
    *yaw = ((CamAngles *)(kind * 20 + (r & 3) * 2 + base))->yaw[0] << 5;
    *pitch = ((CamAngles *)(kind * 20 + (rand() & 3) * 2 + base))->pitch[0] << 6;
    if (*yaw < 0 && D_8030584C[0] == 2) {
        *yaw = 0;
    }
    if (D_8030584C[0] != 0) {
        *yaw /= 2;
    }
    return 0;
}

typedef struct {
    s16 id;
    s16 chance;
    s16 *script[4];
} CamChoice_8014DC38;

typedef struct {
    CamChoice_8014DC38 *list;
    s32 count;
} CamChoiceSet_8014DC38;

extern const CamChoiceSet_8014DC38 cam_choice_sets_ro[] ALIAS("camera_shot_weight_sets");

s32 camera_shot_weights_init(void)
{
    u32 j;
    s32 i;
    s32 total;
    s32 acc;
    CamChoice_8014DC38 *c;

    if (camera_shot_weights_ready_maybe != 0) {
        return 0;
    }
    for (j = 0; j < 76; j++) {
        total = 0;
        acc = 0;
        c = cam_choice_sets_ro[j].list;
        for (i = 0; i < cam_choice_sets_ro[j].count; i++) {
            total += c->chance;
            c->chance += acc;
            acc = c->chance;
            c++;
        }
        c = cam_choice_sets_ro[j].list;
        for (i = 0; i < cam_choice_sets_ro[j].count; i++) {
            c->chance = (c->chance << 12) / total;
            c++;
        }
    }
    camera_shot_weights_ready_maybe = 1;
    return 0;
}

typedef struct {
    s16 id;
    s16 chance;
    s16 *script[4];
} CamChoice_8014DD48;

typedef struct {
    s32 key;
    s16 b;
    s16 pad;
    s32 idx;
} CamKey_8014DD48;

s32 rand(void);

s32 camera_hit_shot_pick(Player *p, Player *q)
{
    Player *cur;
    Player *other;
    CamKey_8014DD48 *e;
    CamChoice_8014DD48 *c;
    s32 i;
    u32 j;
    u32 kind;
    s32 type;
    s32 side;
    s32 k;
    s32 r;
    s32 ok;
    s16 *s;
    s32 *cam;
    s32 w;
    s32 v;

    cur = p;
    other = q;
    type = 0;
    if (cur->got_hit != 0 && other->got_hit != 0) {
        return -1;
    }
    for (i = 0; i < 2;) {
        kind = other->move->flags >> 23;
        if (cur->got_hit == 0 && !(kind - 0x23 < 0x44)) {
            goto next;
        }
        side = 0;
        if (kind - 0x1C < 5) {
            type = 1;
        } else if (kind - 0x23 < 0x44) {
            type = 2;
        } else {
            side = 2;
            if (cur->counter_hit == 0) {
                side = cur->clean_hit != 0;
            }
        }
        switch (type) {
        case 0:
            e = (CamKey_8014DD48 *)D_80022848;
            break;
        case 1:
            e = (CamKey_8014DD48 *)(kind * 12 + (u32)D_80022728);
            break;
        case 2:
            e = (CamKey_8014DD48 *)(kind * 12 + (u32)D_80022710);
            break;
        }
        j = 0;
        cam = camera_work;
        for (; j < 0x4D; j++, e++) {
            if (side == 3) {
                continue;
            }
            if ((other->table == e->key && other->move_no == e->b && type == 0) || type != 0) {
                k = e->idx;
                r = rand() & 0xFFF;
                k -= 300;
                c = *(CamChoice_8014DD48 **)(camera_shot_weight_sets + k * 8);
                while (c->chance < r) {
                    c++;
                    if (c->chance > 0x1000) {
                        ok = 0;
                        goto done;
                    }
                }
                s = c->script[side];
                if (*s == -1) {
                    ok = 0;
                } else {
                    camera_shot_ptr_maybe = (s32)s;
                    ok = 1;
                }
            done:
                if (ok == 0) {
                    return -1;
                }
                if (type == 2) {
                    w = *(s16 *)camera_shot_ptr_maybe;
                    if (w != 9 && w != 0x11) {
                        if (w == 4 && cur->got_hit == 0) {
                            return -1;
                        }
                        D_80308B20[0] = cur->cur[0];
                        D_80308B20[1] = cur->cur[1];
                        D_80308B20[2] = cur->cur[2];
                        goto set;
                    }
                }
                D_80308B20[0] = cur->unk_378[0];
                D_80308B20[1] = cur->unk_378[1];
                D_80308B20[2] = cur->unk_378[2];
            set:
                w = other->slot;
                v = (s32)other->move;
                D_80243994 = 0;
                cam[w + 0x1F] = v;
                return i;
            }
        }
    next:
        i++;
        cur = q;
        other = p;
    }
    camera_shot_ptr_maybe = 0;
    return -1;
}

typedef struct {
    s32 x, y, z, pad;
} Vec4_8014E078;

typedef struct {
    s32 w[7];
} Rec28_8014E078;

typedef struct {
    s16 vx, vy, vz, pad;
} SVec_8014E078;

typedef struct {
    s16 m[3][3];
    s32 t[3];
} Mat_8014E078;

/* camera script record pointed to by camera_shot_ptr_maybe */
typedef struct {
    s16 kind;
    s16 pad[3];
    s32 dist0;
    s32 dist1;
    s16 yaw[4];
    s16 pitch[4];
} CamShot_8014E078;

s32 cam_look_8014E078(s32 *q, Vec4_8014E078 a, Vec4_8014E078 b, s32 n, s32 m) ALIAS("camera_view_build");
s32 cam_store_8014E078(Rec28_8014E078 r, s32 n) ALIAS("camera_key_set");
s32 cam8(s32, s32, s32, s32, s32, s32, s32, s32) ALIAS("camera_yaw_apply");
s32 camera_pair_yaw_get(Player *a0, Player *a1);
s32 ai_rand_range(s32);
s32 camera_key_default_maybe(s16 *, s32);
s32 rand(void);
void ai_work_reset_maybe(void);
void *memset(void *, s32, s32);
s32 abs(s32);
void RotMatrixYXZ(SVec_8014E078 *, Mat_8014E078 *);
void ApplyMatrixLV(Mat_8014E078 *, Vec4_8014E078 *, Vec4_8014E078 *);

s32 camera_shot_update_maybe(Player *p, Player *q, s32 start, s32 a3, s32 other)
{
    Player *r;
    CamShot_8014E078 *sc;
    s32 *cam;
    s32 *out;
    s32 ang;
    s32 pitch;
    s32 k;
    s32 dist;
    s32 ret;

    r = q;
    if (other == 0) {
        r = p;
    }
    switch (((CamShot_8014E078 *)camera_shot_ptr_maybe)->kind) {
    case 0:
        {
            s32 o1;
            s32 o2;
            s32 z;
            s32 *po1;
            s32 *po2;
            s32 yw;
            s32 pt;

            a3 = a3 * 114 / 128;
            if (start != 0) {
                z = 0;
                po1 = &o1;
                po2 = &o2;
                ai_rand_range(0xE3);
                ang = camera_pair_yaw_get(p, q);
                yw = ((CamShot_8014E078 *)camera_shot_ptr_maybe)->yaw[rand() & 3] << 6;
                pt = ((CamShot_8014E078 *)camera_shot_ptr_maybe)->pitch[rand() & 3] << 6;
                switch (D_8030584C[0]) {
                case 0:
                    break;
                case 1:
                case 2:
                    yw = z;
                    break;
                }
                *po1 = yw;
                *po2 = pt;
                if (D_803057CC[0] == 0) {
                    ang = ang + o2 + z;
                } else {
                    ang = ang - o2 + z;
                }
                camera_work[0x68 / 4] = ang;
                camera_work[0x6C / 4] = 0;
                pitch = o1;
                camera_work[0x64 / 4] = pitch;
                dist = 0;
            } else {
                pitch = camera_work[0x64 / 4];
                ang = camera_work[0x68 / 4];
                dist = camera_work[0x6C / 4];
            }
            cam8((s32)p, (s32)q, pitch, ang, dist, start, a3, 1);
            ret = 0;
        }
        break;
    case 1:
        {
            s32 o1;
            s32 o2;
            s32 z;
            s32 *po1;
            s32 *po2;
            s32 yw;
            s32 pt;
            Rec28_8014E078 key;
            Vec4_8014E078 eye;
            s32 *cam;
            CamShot_8014E078 *sc;
            s32 k;
            s32 dist;
            s32 i;
            s32 j;
            s32 sn1, cs1, sn2, cs2;
            s32 *out;

            if (start != 0) {
                z = 0;
                po1 = &o1;
                po2 = &o2;
                ai_rand_range(0xE3);
                ang = camera_pair_yaw_get(p, q);
                yw = ((CamShot_8014E078 *)camera_shot_ptr_maybe)->yaw[rand() & 3] << 6;
                pt = ((CamShot_8014E078 *)camera_shot_ptr_maybe)->pitch[rand() & 3] << 6;
                switch (D_8030584C[0]) {
                case 0:
                    break;
                case 1:
                case 2:
                    yw = z;
                    break;
                }
                *po1 = yw;
                *po2 = pt;
                if (D_803057CC[0] == 0) {
                    ang = ang + o2 + z;
                } else {
                    ang = ang - o2 + z;
                }
                camera_work[0x68 / 4] = ang;
                camera_work[0x6C / 4] = 0;
                pitch = o1;
                camera_work[0x64 / 4] = pitch;
            } else {
                pitch = camera_work[0x64 / 4];
                ang = camera_work[0x68 / 4];
            }
            cam = camera_work;
            k = (cam[0x4C / 4] << 12) / cam[0x50 / 4] - 0x400;
            if (k <= 0) {
                k = 0;
            }
            sc = (CamShot_8014E078 *)camera_shot_ptr_maybe;
            dist = (sc->dist0 - sc->dist1) * k / 4096;
            dist = (dist + sc->dist1) * cam[0xA4 / 4] / 955;
            i = (pitch / 64) & 0xFFF;
            sn1 = sin_table[i];
            cs1 = sin_table[i + 0x400];
            j = ((ang / 64) + 0x400) & 0xFFF;
            cs2 = sin_table[j + 0x400];
            sn2 = sin_table[j];
            out = D_80308B20;
            eye.x = out[0] - dist * cs2 / 4096 * cs1 / 4096;
            eye.y = out[1] - dist * sn1 / 4096;
            eye.z = out[2] - dist * sn2 / 4096 * cs1 / 4096;
            cam_look_8014E078(key.w, eye, *(Vec4_8014E078 *)D_80308B20, 0, cam[0xA4 / 4]);
            cam_store_8014E078(key, 1);
            ret = 0;
        }
        break;
    case 3:
    case 4:
    case 5:
    case 11:
    case 12:
    case 13:
        {
            Vec4_8014E078 v;
            SVec_8014E078 rot;
            Mat_8014E078 m;
            s32 *pos;
            u16 p0;
            u16 p1;
            u16 y0;
            u16 y1;
            s32 w;
            s16 hd;
            s32 dist;
            s16 e;

            memset(&v, 0, 16);
            cam = camera_work;
            sc = (CamShot_8014E078 *)camera_shot_ptr_maybe;
            p0 = sc->pitch[0];
            p1 = sc->pitch[1];
            y0 = sc->yaw[0];
            y1 = sc->yaw[1];
            pos = (s32 *)((u8 *)r + 0x53C);
            if (cam[0x34 / 4] != 0) {
                p0 = 0x1000 - p0;
                p1 = 0x1000 - p1;
            }
            k = ((cam[0x50 / 4] - cam[0x4C / 4]) << 12) / cam[0x50 / 4];
            if (k <= 0) {
                k = 0;
            }
            y0 = y0 + ((s16)y1 - (s16)y0) * k / 4096;
            p1 = p0 + ((s16)p1 - (s16)p0) * k / 4096;
            w = r->rot2 / 16;
            hd = w % 4096;
            if (hd < 0) {
                hd += 0x1000;
            }
            if (abs(cam[0x74 / 4] - hd) <= 0x400) {
                cam[0x74 / 4] = hd;
            }
            rot.vx = y0;
            rot.vz = 0;
            rot.vy = cam[0x74 / 4] + p1;
            dist = sc->dist0 + (sc->dist1 - sc->dist0) * k / 4096;
            dist = dist * cam[0xA4 / 4] / 955;
            v.z = dist;
            RotMatrixYXZ(&rot, &m);
            ApplyMatrixLV(&m, &v, &v);
            if (((r->move->flags >> 20) & 3) == 2) {
                D_80243994 = 1;
            }
            {
                Vec4_8014E078 eye;
                Rec28_8014E078 key;

                if (D_80243994 == 0) {
                    out = D_80308B20;
                    e = ((u16 *)camera_shot_ptr_maybe)[10];
                    D_80308B20[0] += (pos[0] - D_80308B20[0]) / 2;
                    out[1] += (pos[1] - out[1]) / 2;
                    out[2] += (pos[2] - out[2]) / 2;
                    eye.x = out[0] + v.x;
                    eye.y = out[1] + v.y;
                    eye.z = out[2] + v.z;
                    if (out[1] >= -0x383) {
                        out[1] = -0x384;
                    } else if (out[1] < -0x578) {
                        out[1] = -0x578;
                    }
                    if (eye.y >= -0x383) {
                        eye.y = -0x384;
                    } else if (eye.y < -0x578) {
                        eye.y = -0x578;
                    }
                    cam_look_8014E078(key.w, eye, *(Vec4_8014E078 *)D_80308B20, 0, D_8030583C[0]);
                    key.w[1] += e;
                    cam_store_8014E078(key, 1);
                } else {
                    camera_key_default_maybe((s16 *)&key, 3);
                    cam_store_8014E078(key, 1);
                }
                ret = 0;
            }
        }
        break;
    case 6:
    case 7:
    case 8:
    case 14:
    case 15:
    case 16:
        {
            s32 *pos;
            u16 y0, y1, p0, p1;
            s32 yaw;
            s32 *cam;
            CamShot_8014E078 *sc;
            s32 k;
            s32 dist;
            s32 i;
            s32 j;
            s32 sn1, cs1, sn2, cs2;
            s32 *out;
            s16 e;

            cam = camera_work;
            y0 = ((CamShot_8014E078 *)camera_shot_ptr_maybe)->yaw[0];
            y1 = ((CamShot_8014E078 *)camera_shot_ptr_maybe)->yaw[1];
            p0 = ((CamShot_8014E078 *)camera_shot_ptr_maybe)->pitch[0];
            p1 = ((CamShot_8014E078 *)camera_shot_ptr_maybe)->pitch[1];
            if (cam[0x4C / 4] == cam[0x50 / 4] - 2 || cam[0x4C / 4] == cam[0x50 / 4] - 1) {
                ang = camera_pair_yaw_get(p, q);
                cam[0x74 / 4] = ang;
            } else {
                ang = cam[0x74 / 4];
            }
            k = ((camera_work[0x50 / 4] - camera_work[0x4C / 4]) << 12) / camera_work[0x50 / 4];
            if (k <= 0) {
                k = 0;
            }
            pitch = (s16)y0 + ((s16)y1 - (s16)y0) * k / 4096;
            yaw = (s16)p0 + ((s16)p1 - (s16)p0) * k / 4096;
            pitch <<= 6;
            yaw <<= 6;
            if (camera_work[0x34 / 4] == 0) {
                ang += yaw;
            } else {
                ang -= yaw;
            }
            k = ((camera_work[0x50 / 4] - camera_work[0x4C / 4]) << 12) / camera_work[0x50 / 4];
            pos = (s32 *)((u8 *)r + 0x53C);
            camera_work[0x68 / 4] = ang;
            camera_work[0x64 / 4] = pitch;
            camera_work[0x6C / 4] = 0;
            if (k <= 0) {
                k = 0;
            }
            sc = (CamShot_8014E078 *)camera_shot_ptr_maybe;
            dist = sc->dist0 + (sc->dist1 - sc->dist0) * k / 4096;
            dist = dist * camera_work[0xA4 / 4] / 955;
            i = (pitch / 64) & 0xFFF;
            sn1 = sin_table[i];
            cs1 = sin_table[i + 0x400];
            j = ((ang / 64) + 0x400) & 0xFFF;
            sn2 = sin_table[j];
            cs2 = sin_table[j + 0x400];
            if (((r->move->flags >> 20) & 3) == 2) {
                D_80243994 = 1;
            }
            {
                Rec28_8014E078 key;
                Vec4_8014E078 eye;

                if (D_80243994 == 0) {
                    out = D_80308B20;
                    e = sc->yaw[2];
                    D_80308B20[0] += (r->cur[0] - D_80308B20[0]) / 2;
                    out[1] += (pos[1] - out[1]) / 2;
                    out[2] += (pos[2] - out[2]) / 2;
                    eye.x = out[0] - dist * cs2 / 4096 * cs1 / 4096;
                    eye.y = out[1] - dist * sn1 / 4096;
                    eye.z = out[2] - dist * sn2 / 4096 * cs1 / 4096;
                    if (out[1] >= -0x383) {
                        out[1] = -0x384;
                    } else if (out[1] < -0x578) {
                        out[1] = -0x578;
                    }
                    if (eye.y >= -0x383) {
                        eye.y = -0x384;
                    } else if (eye.y < -0x578) {
                        eye.y = -0x578;
                    }
                    cam_look_8014E078(key.w, eye, *(Vec4_8014E078 *)D_80308B20, 0, D_8030583C[0]);
                    key.w[1] += e;
                    cam_store_8014E078(key, 1);
                } else {
                    camera_key_default_maybe((s16 *)&key, 3);
                    cam_store_8014E078(key, 1);
                }
                ret = 0;
            }
        }
        break;
    case 9:
    case 17:
        {
            Rec28_8014E078 key;
            Vec4_8014E078 eye;
            u16 y0, y1, p0, p1;
            s32 yaw;
            s32 *cam;
            CamShot_8014E078 *sc;
            s32 k;
            s32 k2;
            s32 dist;
            s32 i;
            s32 j;
            s32 sn1, cs1, sn2, cs2;
            s32 *out;

            cam = camera_work;
            y0 = ((CamShot_8014E078 *)camera_shot_ptr_maybe)->yaw[0];
            y1 = ((CamShot_8014E078 *)camera_shot_ptr_maybe)->yaw[1];
            p0 = ((CamShot_8014E078 *)camera_shot_ptr_maybe)->pitch[0];
            p1 = ((CamShot_8014E078 *)camera_shot_ptr_maybe)->pitch[1];
            if (cam[0x4C / 4] == cam[0x50 / 4] - 2 || cam[0x4C / 4] == cam[0x50 / 4] - 1) {
                ang = camera_pair_yaw_get(p, q);
                cam[0x74 / 4] = ang;
            } else {
                ang = cam[0x74 / 4];
            }
            k = ((camera_work[0x50 / 4] - camera_work[0x4C / 4]) << 12) / camera_work[0x50 / 4];
            if (k <= 0) {
                k = 0;
            }
            pitch = (s16)y0 + ((s16)y1 - (s16)y0) * k / 4096;
            yaw = (s16)p0 + ((s16)p1 - (s16)p0) * k / 4096;
            pitch <<= 6;
            yaw <<= 6;
            if (camera_work[0x34 / 4] == 0) {
                ang += yaw;
            } else {
                ang -= yaw;
            }
            k2 = ((camera_work[0x50 / 4] - camera_work[0x4C / 4]) << 12) / camera_work[0x50 / 4];
            camera_work[0x68 / 4] = ang;
            camera_work[0x64 / 4] = pitch;
            camera_work[0x6C / 4] = 0;
            if (k2 <= 0) {
                k2 = 0;
            }
            sc = (CamShot_8014E078 *)camera_shot_ptr_maybe;
            dist = sc->dist0 + (sc->dist1 - sc->dist0) * k2 / 4096;
            dist = dist * camera_work[0xA4 / 4] / 955;
            i = (pitch / 64) & 0xFFF;
            sn1 = sin_table[i];
            cs1 = sin_table[i + 0x400];
            j = ((ang / 64) + 0x400) & 0xFFF;
            cs2 = sin_table[j + 0x400];
            sn2 = sin_table[j];
            out = D_80308B20;
            eye.x = out[0] - dist * cs2 / 4096 * cs1 / 4096;
            eye.y = out[1] - dist * sn1 / 4096;
            eye.z = out[2] - dist * sn2 / 4096 * cs1 / 4096;
            if (out[1] >= -0x383) {
                out[1] = -0x384;
            } else if (out[1] < -0x578) {
                out[1] = -0x578;
            }
            if (eye.y >= -0x383) {
                eye.y = -0x384;
            } else if (eye.y < -0x578) {
                eye.y = -0x578;
            }
            cam_look_8014E078(key.w, eye, *(Vec4_8014E078 *)D_80308B20, 0, D_8030583C[0]);
            cam_store_8014E078(key, 1);
            ret = 0;
        }
        break;
    default:
        ai_work_reset_maybe();
        break;
    }
    return ret;
}

typedef struct {
    s16 id;
    s16 chance;
    s16 *script[4];
} CamChoice;

s32 rand();

s32 camera_shot_pick_maybe(s32 kind, s32 side)
{
    CamChoice *c;
    s32 r;
    s16 *s;

    r = rand() & 0xFFF;
    kind -= 300;
    c = *(CamChoice **)(camera_shot_weight_sets + kind * 8);
    while (c->chance < r) {
        c++;
        if (c->chance > 0x1000) {
            return 0;
        }
    }
    s = c->script[side];
    if (*s != -1) {
        camera_shot_ptr_maybe = (s32)s;
        return 1;
    }
    return 0;
}

extern s32 D_8014F244_arr[] ALIAS("D_803057F0");

s16 camera_shot_field4_get_flag_set(void)
{
    D_8014F244_arr[0] = 1;
    return *(s16 *)(camera_shot_ptr_maybe + 4);
}

s16 camera_shot_field6_get(void) {
    return FIELD(camera_shot_ptr_maybe, s16, 6);
}

s16 camera_shot_field2_get(void) {
    return FIELD(camera_shot_ptr_maybe, s16, 2);
}

s16 camera_shot_kind_get(void)
{
    return *(s16 *)camera_shot_ptr_maybe;
}

s32 ratan2(s32, s32, s32);

void fighter_pair_angle_get_maybe(void *arg0, void *arg1) {
    s32 temp_a2;

    temp_a2 = FIELD(arg0, s32, 0x544);
    ratan2(temp_a2 - FIELD(arg1, s32, 0x544), FIELD(arg0, s32, 0x53C) - FIELD(arg1, s32, 0x53C), temp_a2);
}

s16 camera_shot_pitch2_get(void) {
    return FIELD(camera_shot_ptr_maybe, s16, 0x1C);
}

s32 camera_key_default_maybe(s16 *, s32);
s32 camera_follow_update(s32, s32, s32, s32);

s32 camera_follow_init(s32 arg0, s32 arg1, s32 arg2) {
    s32 var_v0;
    s32 flag;
    s16 *b;
    s16 *s0;
    u8 *c;

    if (arg0 != 0) {
        b = D_80308B50;
        flag = D_8030584C[0];
        c = (u8 *)D_80022C38;
loop_2:
        b[2] = 0;
        D_802431C0 += 1;
        if (flag != 0) {
            if (FIELD(c, s16, 0xC) == 0) {
            } else {
                goto loop_2;
            }
        }
    } else {
        D_80308B54[0] = 0;
    }
    s0 = D_80308B50;
    s0[1] = 0x35;
    D_80308B50[0] = 0x35;
    s0[1] = 0x5A;
    D_80308B50[0] = 0x5A;
    var_v0 = D_8030583C[0] * 0x76C;
    if (var_v0 < 0) {
        var_v0 += 0xFF;
    }
    camera_follow_update(arg1, arg2, 1, var_v0 >> 8);
    camera_key_default_maybe(s0 + 4, 0);
    return 0;
}

typedef struct {
    s32 x, y, z, pad;
} Vec4_8014F3C4;

typedef struct {
    s32 w[7];
} Rec28_8014F3C4;

s32 camera_key_default_maybe(s16 *, s32);
extern const s16 cam_rows_ro_8014F3C4[][7] ALIAS("D_80022C38");
s32 cam_look_8014F3C4(s32 *q, Vec4_8014F3C4 a, Vec4_8014F3C4 b, s32 n, s32 m) ALIAS("camera_view_build");
s32 cam_store_8014F3C4(Rec28_8014F3C4 r, s32 n) ALIAS("camera_key_set");

s32 camera_intro_update(void)
{
    Vec4_8014F3C4 a;
    Vec4_8014F3C4 b;
    Rec28_8014F3C4 q;
    s32 n;
    s32 k;
    s16 t;

    camera_key_default_maybe((s16 *)&q, 0);
    k = sin_table[(((D_80308B50[0] << 10) / D_80308B50[1]) + 0xC00) & 0xFFF] + 0x1000;
    n = D_80308B50[2];
    a.x = FIELD(D_80308B50, s32, 8) - cam_rows_ro_8014F3C4[n][0] * k / 4096;
    a.y = FIELD(D_80308B50, s32, 12) - cam_rows_ro_8014F3C4[n][1] * k / 4096;
    a.z = FIELD(D_80308B50, s32, 16) - cam_rows_ro_8014F3C4[n][2] * k / 4096;
    b.x = FIELD(D_80308B50, s32, 8) + cam_rows_ro_8014F3C4[n][3] * k / 4096;
    b.y = FIELD(D_80308B50, s32, 12) + cam_rows_ro_8014F3C4[n][4] * k / 4096;
    b.z = cam_rows_ro_8014F3C4[n][5] * k / 4096;
    cam_look_8014F3C4(q.w, a, b, 0, q.w[6]);
    cam_store_8014F3C4(q, 2);
    t = --D_80308B50[0];
    if (t >= 9) {
        return 0x1000;
    }
    return t << 9;
}

s32 camera_ko_view_set_maybe(Player *p, Player *q)
{
    s32 *pa;
    s32 *qa;
    s32 *pb;
    s32 *qb;
    s32 *cam;
    s32 *out;
    s32 mid;
    s32 ang;
    s32 r;
    s32 d;
    s32 cs;
    s32 sn;
    s32 tmp[4];

    pa = (s32 *)((u8 *)p + 0x53C);
    qa = pa;
    if (q != 0) {
        qa = (s32 *)((u8 *)q + 0x53C);
    }
    pb = (s32 *)((u8 *)p + 0xB2C);
    qb = pb;
    if (q != 0) {
        qb = (s32 *)((u8 *)q + 0xB2C);
    }
    cam = camera_work;
    cam[1] = 0x1000;
    cam[2] = 0;
    cam[3] = 0;
    mid = (p->rot + q->rot) >> 1;
    /* random yaw around the middle of the two fighters */
    lcg_seed = (lcg_seed + 1) * 69069;
    r = ((((u32)lcg_seed >> 16) * 455) >> 16) + 0x31D;
    ang = (r - mid / 16) & 0xFFF;
    cs = sin_table[ang + 0x400];
    sn = sin_table[ang];
    d = cam[0xA4 / 4] * 7000 / 955 + cam[0xA4 / 4] * 600 / 955;
    out = camera_end_view_maybe;
    camera_end_view_maybe[0] = ((p->cur[0] + qa[0]) >> 1) + d * cs / 4096;
    out[1] = -0x4B0;
    out[2] = ((pa[2] + qa[2]) >> 1) + d * sn / 4096;
    out[3] = (p->cur[0] + qa[0]) >> 1;
    out[4] = (pb[1] + qb[1]) >> 1;
    if (out[4] >= -0x590) {
        out[4] = -0x591;
    }
    out[5] = (pa[2] + qa[2]) >> 1;
    out[6] = 0;
    out[7] = 0;
}

s32 isqrt_lzcs(s32);
void camera_look_angles(s32 *p, s32 *q);
void camera_apply_stage(s32 *);

void camera_end_view_update(Player *p, Player *q)
{
    s32 buf[10];
    s32 *pa;
    s32 *qa;
    s32 *pb;
    s32 *qb;
    s32 dx;
    s32 dz;
    s32 r;
    s32 k;
    s32 s;
    s32 y;
    s32 a;
    s32 b;

    dx = camera_end_view_maybe[3] - camera_end_view_maybe[0];
    dz = camera_end_view_maybe[5] - camera_end_view_maybe[2];
    r = isqrt_lzcs(dx * dx + dz * dz);
    k = r - camera_work[0xA4 / 4] * 7000 / 955;
    pa = (s32 *)((u8 *)p + 0x53C);
    qa = pa;
    if (q != 0) {
        qa = (s32 *)((u8 *)q + 0x53C);
    }
    pb = (s32 *)((u8 *)p + 0xB2C);
    qb = pb;
    if (q != 0) {
        qb = (s32 *)((u8 *)q + 0xB2C);
    }
    y = (pb[1] + qb[1]) >> 1;
    if (k > 0) {
        s = camera_work[0xA4 / 4] / 191;
        camera_end_view_maybe[0] += s * dx / r;
        camera_end_view_maybe[2] += s * dz / r;
    }
    if (y >= -0x18F) {
        y = -0x190;
    }
    camera_end_view_maybe[3] += (((p->cur[0] + qa[0]) >> 1) - camera_end_view_maybe[3]) * 6 / 128;
    camera_end_view_maybe[4] += (y - camera_end_view_maybe[4]) * 6 / 128;
    camera_end_view_maybe[5] += (((pa[2] + qa[2]) >> 1) - camera_end_view_maybe[5]) * 6 / 128;
    if (camera_work[0xB4 / 4] == 2 && camera_end_view_maybe[1] - camera_end_view_maybe[4] < -0x190) {
        camera_end_view_maybe[4] = camera_end_view_maybe[1] + 0x190;
    }
    camera_look_angles(camera_end_view_maybe, buf);
    a = buf[0] & 0xFFF;
    if (buf[0] & 0x800) {
        a -= 0x1000;
    }
    buf[0] = a;
    b = a;
    if (b > 0) {
        b = 0;
    }
    buf[0] = b;
    camera_apply_stage(buf);
}

s32 camera_yaw_apply_shot_clear(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6);
s32 rand(void);
extern const s32 D_8019C724_ro[] ALIAS("D_8019C724");
extern const s32 D_8019C744_ro[] ALIAS("D_8019C744");

s32 camera_pair_orbit_update(s32 a0, s32 a1, s32 a2)
{
    s32 d;

    if (a2 < 0) {
        switch (D_8030584C[0]) {
        case 0:
            D_802431C4 = D_8019C724_ro[rand() & 7] << 6;
            break;
        case 1:
            D_802431C4 = D_8019C724_ro[rand() & 3] << 5;
            break;
        case 2:
            D_802431C4 = D_8019C724_ro[rand() & 1] << 4;
            break;
        }
        D_802431C8 = (rand() & 0xFFF) << 6;
        D_802431D0 = D_8019C744_ro[rand() & 1] << 6;
    }
    d = D_8030583C[0] * 0x76C;
    D_802431C8 = (D_802431C8 + D_802431D0) & 0x3FFFF;
    camera_yaw_apply_shot_clear(a0, a1, 1, (d / 256) * 10 / 9, D_802431C4, D_802431C8, D_802431CC);
    return 0;
}

typedef struct {
    s32 w[7];
} Rec28_8014FCEC;

s32 cam_store_8014FCEC(Rec28_8014FCEC r, s32 n) ALIAS("camera_key_set");
s32 cam_roll_8014FCEC(void) ALIAS("camera_stage_preset_v0_get");
s32 cam_atan_8014FCEC(s32, s32) ALIAS("vec_atan2");

s32 camera_behind_key_set(Player *p0, Player *q, s32 n)
{
    Player *p = p0;
    Rec28_8014FCEC r;
    s32 d;
    s32 h;
    s32 e;
    s32 v;
    s32 k;
    s32 a;
    s32 *pk;
    s32 c;
    s32 s;
    s16 *tab;

    d = (camera_work[0xA4 / 4] * 1900 / 256) * 10 / 9 * 96 / 128;
    if (n < 0) {
        camera_behind_angle = p->rot;
        camera_behind_mode_maybe = ~n;
        camera_behind_count = 0;
    }
    switch (camera_behind_mode_maybe) {
    case 0:
        h = -0x530;
        if (camera_work[0xB4 / 4] == 0) {
            h = -0x898;
        }
        e = 0;
        break;
    case 1:
        if (camera_work[0xB4 / 4] != 0) {
            goto far;
        }
        h = sin_table[((camera_behind_count << 11) / 720) & 0xFFF] * 500 / 4096 - 0x5DC;
        goto step;
    case 2:
        if (camera_work[0xB4 / 4] != 0) {
            goto far;
        }
        h = -0x5DC - sin_table[((camera_behind_count << 11) / 720) & 0xFFF] * 500 / 4096;
        goto step;
    far:
        h = sin_table[((camera_behind_count << 11) / 720) & 0xFFF] * 100 / 4096 - 0x4B0;
    step:
        e = camera_behind_count * 8000 / 720 - 0xFA0;
        break;
    }
    camera_behind_count++;
    if (p->unk_0DE == 0) {
        camera_behind_angle = v = 0x400 - p->rot / 16;
    } else {
        v = camera_behind_angle;
    }
    k = (v / 64) & 0xFFF;
    tab = sin_table;
    c = tab[(k + 0x400) & 0x1FFF];
    s = tab[*(pk = &k)];
    r.w[0] = p->cur[0] - d * c / 4096;
    r.w[1] = h;
    r.w[2] = p->cur[2] - d * s / 4096;
    r.w[0] = r.w[0] + e * s / 4096;
    r.w[2] = r.w[2] - e * c / 4096;
    r.w[4] = (cam_atan_8014FCEC((q->cur[0] + p->cur[0]) / 2 - r.w[0],
                                (q->cur[2] + p->cur[2]) / 2 - r.w[2]) - 0x400) << 6;
    a = -r.w[4];
    {
        s32 dx;
        s32 dz;

        dx = p->cur[0] - r.w[0];
        dz = p->cur[2] - r.w[2];
        k = (a / 64) & 0xFFF;
        s = tab[k];
        c = tab[(k + 0x400) & 0x1FFF];
        r.w[3] = (cam_atan_8014FCEC((s * dx + c * dz) / 4096, -r.w[1]) << 6) - 0x2400;
    }
    r.w[5] = 0;
    r.w[6] = cam_roll_8014FCEC();
    cam_store_8014FCEC(r, 0);
    return 0;
}

/* Arcade program, 801501C4 to 80153738: scenery sequence, replay cameras, building of the scenery packets. */
#include "common.h"

typedef struct Vec4_801501C4 {
    s32 x, y, z, pad;
} Vec4_801501C4;

typedef struct Rec28_801501C4 {
    s32 w[7];
} Rec28_801501C4;

void camera_targets_update_maybe(void *arg0, void *arg1, s32 snap);
s32 camera_follow_update(s32 a0, s32 a1, s32 a2, s32 a3);
s32 camera_behind_key_set(u8 *p0, u8 *q, s32 n);
s32 camera_pair_orbit_update(s32 a0, s32 a1, s32 a2);
s32 cam_look_801501C4(s32 *q, Vec4_801501C4 a, Vec4_801501C4 b, s32 n, s32 m) ALIAS("camera_view_build");
s32 cam_store_801501C4(Rec28_801501C4 r, s32 n) ALIAS("camera_key_set");
extern s16 D_802439A4_x[] ALIAS("D_802439A6");
extern const u16 T_80022C30_801501C4[] ALIAS("D_80022C30");
void camera_keys_reset(s32, s32);
void camera_key_apply(s32);

/* Next step of the sequence: D_802439A4 (seen as D_802439A6[-1]) counts modulo 4 into the table D_80022C30. The
   masked term is always 0. */
#define SEQ_NEXT() do {                                         \
    u16 nx;                                                     \
    const u16 *tbl;                                             \
    tbl = T_80022C30_801501C4;                                  \
    idx = D_802439A4_x[-1] + 1;                                 \
    nx = tbl[(idx & 3) + ((((u32)tbl) << 8) & 0xFF)];           \
    D_802439A4_x[-1] = idx;                                     \
    D_802439A6 = nx;                                            \
} while (0)

/* Scenery step according to the counter D_802439A6 (42-case table); advances the sequence D_80022C30 when the delay
   D_802431D4 expires */
s32 scenery_step_advance(Player *obj_a, Player *obj_b)
{
    s16 step;
    s32 t;
    Rec28_801501C4 rec;
    Vec4_801501C4 va;
    Vec4_801501C4 vb;
    u16 idx;

    camera_targets_update_maybe(obj_a, obj_b, 0);
    step = D_802439A6 - 10;
    switch (step) {
    case 0:
        t = D_8030583C[0];
        camera_follow_update((s32)obj_a, (s32)obj_b, 1, (t * 1900) / 256);
        D_802431D4 = 720;
        D_802439A6 += 1;
        break;
    case 1:
        t = D_8030583C[0];
        camera_follow_update((s32)obj_a, (s32)obj_b, 0, (t * 1900) / 256);
        D_802431D4 -= 1;
        if (D_802431D4 < 0) SEQ_NEXT();
        break;
    case 10:
        camera_behind_key_set(obj_a, obj_b, -1);
        D_802431D4 = 720;
        D_802439A6 += 1;
        break;
    case 11:
        camera_behind_key_set(obj_a, obj_b, 0);
        D_802431D4 -= 1;
        if (D_802431D4 < 0) SEQ_NEXT();
        break;
    case 20:
        camera_pair_orbit_update((s32)obj_a, (s32)obj_b, -1);
        D_802431D4 = 720;
        D_802439A6 += 1;
        break;
    case 21:
        camera_pair_orbit_update((s32)obj_a, (s32)obj_b, 0);
        D_802431D4 -= 1;
        if (D_802431D4 < 0) SEQ_NEXT();
        break;
    case 30:
        camera_behind_key_set(obj_a, obj_b, -2);
        D_802431D4 = 720;
        D_802439A6 += 1;
        break;
    case 31:
        camera_behind_key_set(obj_a, obj_b, 0);
        D_802431D4 -= 1;
        if (D_802431D4 < 0) SEQ_NEXT();
        break;
    case 40:
        va.x = (obj_a->bones[2].world.t[0] + obj_b->bones[2].world.t[0]) / 2;
        va.y = obj_a->bones[11].world.t[1] - 0x1F4;
        va.z = (obj_a->bones[2].world.t[2] + obj_b->bones[2].world.t[2]) / 2;
        vb.x = obj_b->bones[2].world.t[0];
        vb.y = obj_b->bones[2].world.t[1];
        vb.z = obj_b->bones[2].world.t[2];
        cam_look_801501C4(rec.w, va, vb, 0, D_8030583C[0]);
        cam_store_801501C4(rec, 0);
        D_802431D4 = 720;
        D_802439A6 += 1;
        break;
    case 41:
        va.x = (obj_a->bones[2].world.t[0] + obj_b->bones[2].world.t[0]) / 2;
        va.y = obj_a->bones[11].world.t[1] - 0x1F4;
        va.z = (obj_a->bones[2].world.t[2] + obj_b->bones[2].world.t[2]) / 2;
        vb.x = obj_b->bones[2].world.t[0];
        vb.y = obj_b->bones[2].world.t[1];
        vb.z = obj_b->bones[2].world.t[2];
        cam_look_801501C4(rec.w, va, vb, 0, D_8030583C[0]);
        cam_store_801501C4(rec, 0);
        D_802431D4 -= 2;
        if (D_802431D4 < 0) SEQ_NEXT();
        break;
    default:
        D_802439A4 = 0;
        D_802439A6 = D_80022C30[0];
        camera_keys_reset((s32)obj_a, (s32)obj_b);
        break;
    }
    camera_key_apply(0);
    return 0;
}

void camera_shot_a_random_place();

s32 camera_shot_a_set(s32 arg0, s32 arg1)
{
    s32 *p;

    D_80308B80[0] = 0;
    p = D_80308B80;
    D_80243938[0] = 0;
    p[1] = arg0;
    p[2] = arg1;
    camera_shot_a_random_place(arg0);
    return 0;
}

void camera_shot_a_update(s32, s32);

s32 camera_shot_a_step(void)
{
    s32 *p = D_80308B80;
    *(volatile s32 *)D_80243938 = 0;
    camera_shot_a_update(*(volatile s32 *)&p[1], *(volatile s32 *)&p[2]);
    return 0;
}

void camera_apply_stage(s32 *cam);

/* Builds a 9-word camera record (angle from the object's s16 at +2, x at 0x53C, z at 0x544, height from the
   D_8030583C scale) and calls camera_apply_stage with it */
void camera_from_object(u8 *arg0)
{
    s32 cam[9];
    s32 t;
    s32 u;

    t = 0xC00 - *(s16 *)(arg0 + 2) / 16;
    u = D_802439AC - 0x400;
    cam[1] = t + u;
    cam[0] = 0x400;
    cam[2] = 0;
    cam[5] = *(s32 *)(arg0 + 0x53C);
    cam[6] = -((D_8030583C[0] * 0x1F40) / 955) - D_802439A8;
    cam[7] = *(s32 *)(arg0 + 0x544);
    camera_apply_stage(cam);
}

void camera_end_view_update(s32, s32, s32);
s32 camera_end_view_step(s32 a, s32 b, s32 c)
{
    c &= 1;
    D_80243938[0] = 0;
    if (c < 2) {
        if (c >= 0) goto ok;
    }
    b = 0;
ok:
    camera_end_view_update(a, b, c);
    return 0;
}

void camera_keys_reset(s32, s32);
extern const u16 T_80022C30[] ALIAS("D_80022C30");

s32 scenery_step_set(s32 arg0, s32 arg1, s32 arg2)
{
    s16 temp_a0;

    temp_a0 = arg0 & 3;
    D_802439A4 = temp_a0;
    D_802439A6 = T_80022C30[temp_a0];
    camera_keys_reset(arg1, arg2);
    return 0;
}

s32 player_in_move_ae_find_maybe(void);

/* Every 4 frames, or on each frame when no fighter is in a move found by player_in_move_ae_find_maybe(), copies the
   position of both fighters to camera_fighter_points */
void fighter_pos_sample(void)
{
    s32 i;
    s32 *v3;
    s32 *w;
    s32 *o;
    u8 *pp;
    u8 *pq;
    s32 v;
    s32 *r;
    s32 j;
    s32 k;
    s32 a0;
    s32 b;

    v = player_in_move_ae_find_maybe();
    fighter_pos_samples_maybe[0] = v;
    if (v < 0) {
        fighter_pos_samples_maybe[0] = -1;
        fighter_pos_samples_maybe[1] = 0;
    } else {
        fighter_pos_samples_maybe[1] = fighter_pos_samples_maybe[1] + 1;
    }
    i = 0;
    j = 0;
    do {
        pp = D_8029F41C + j * 0x698; pq = D_8029F41C + 0x530 + j * 0x698;
        r = &fighter_pos_samples_maybe[j];
        v3 = (s32 *)(pp + 4);
        w = (s32 *)(pq + 0xC4);
        if (fighter_pos_samples_maybe[0] < 0 || (fighter_pos_samples_maybe[1] & 3) == 0) {
            r[2] = v3[5];
            r[4] = v3[7];
            a0 = v3[6];
            b = w[6];
            if (b < a0) {
                k = i << 4;
                a0 = b;
            } else {
                k = i << 4;
            }
            o = (s32 *)(k + (u8 *)camera_fighter_points);
            r[3] = a0;
            o[0] = r[2];
            o[1] = r[3];
            o[2] = r[4];
        }
        j += 4;
        i++;
    } while (i < 2);
}

void camera_yaw_apply(s32, s32, s32, s32, s32, s32, s32, s32);
void camera_key_apply(s32);
void fighter_pos_sample(void);

void camera_replay_update_maybe(s32 arg0, s32 arg1)
{
    s32 pos;

    if (D_802431D8[0] != 0) {
        fighter_pos_sample();
        if (D_80308BB0[0] < 2) {
            if (D_80308BB0[0] >= 0) {
                camera_yaw_apply(arg0, arg1, D_80308BB0[3], D_80308BB0[5] + D_80308BB0[8], 0,
                                 D_80308BB0[1], D_80308BB0[7], 1);
                {
                    s32 *q;
                    s32 temp;
                    s32 v;

                    q = D_80308BB0;
                    pos = q[5];
                    temp = q[6] - pos;
                    q[1] = 0;
                    if (!(temp & 0x20000)) {
                        v = temp & 0x3FFFF;
                        if (v < 0)
                            v += 0x7F;
                        pos += v >> 7;
                    } else {
                        v = (temp | 0xFFFC0000) + 0x7F;
                        pos += v >> 7;
                    }
                    q[5] = pos;
                }
                {
                    s32 *q;
                    s32 w;

                    q = D_80308BB0;
                    w = (D_8030583C[0] * 0x76C) / 256;
                    pos = q[7];
                    q[7] = pos + (((w - pos) * 6) / 256);
                }
            }
        }
        camera_key_apply(1);
        D_80243938[0] = 0;
    }
}

void ai_work_reset_maybe(void);
void camera_keys_reset(s32, s32);
void camera_replay_update_maybe(s32, s32);
s32 vec_atan2(s32, s32, s32);
s32 ai_rand_range(s32);
s32 rand(void);

/* Starts a replay camera, alternately of two kinds, with a random angle around the line between the two fighters */
void camera_replay_init_maybe(s32 arg0, s32 arg1)
{
    s32 *w;
    s32 *c;
    s32 t;
    s32 r;

    ai_work_reset_maybe();
    camera_keys_reset(arg0, arg1);
    fighter_pos_samples_maybe[0] = -1;
    {s32 n = 1; s32 t0;
    fighter_pos_samples_maybe[1] = -1;
    w = camera_work;
    ((volatile s32 *)w)[1] = 0;
    ((volatile s32 *)w)[2] = 0x1000;
    ((volatile s32 *)w)[3] = 0;
    c = D_80308BB0;
    D_802431D8[0] = n;
    c[1] = n;
    t0 = *(volatile s32 *)&c[0] + n;
    t0 = t0 - (((t0 + ((s32)((u32)t0 >> 31))) >> n) << n);
    c[0] = t0;
    if (t0 == 0) {
        c[3] = 0;
        c[8] = (s32)(vec_atan2(camera_fighter_points[4] - camera_fighter_points[0],
                                   camera_fighter_points[6] - camera_fighter_points[2],
                                   camera_fighter_points[4]) << 16) >> 10;
        c[7] = (w[0x29] * 0x76C) / 256 * 2;
        if (rand() & 1)
            c[8] = c[8] + 0x20000;
        r = ai_rand_range(0xE38E);
        {s32 t1 = c[8] - 0x71C7;
        t1 = t1 + r;
        c[8] = t1;}
        if (rand() & 1) {
            c[5] = ((ai_rand_range(0x1E) + 0x19) << 18) / 360;
            c[6] = -(((ai_rand_range(0x1E) + 0x19) << 18) / 360);
        } else {
            c[5] = -(((ai_rand_range(0x1E) + 0x19) << 18) / 360);
            c[6] = ((ai_rand_range(0x1E) + 0x19) << 18) / 360;
        }
    } else {
        s32 *p = c;
        p[3] = 0;
        {s32 q = vec_atan2(camera_fighter_points[4] - camera_fighter_points[0],
                                   camera_fighter_points[6] - camera_fighter_points[2],
                                   camera_fighter_points[4]);
        s32 k = w[0x29];
        p[8] = (s32)(q << 16) >> 10;
        p[7] = (k * 0x76C) / 256 * 2;}
        if (rand() & 1)
            p[8] = p[8] + 0x20000;
        r = ai_rand_range(0x15555);
        c[5] = 0;
        c[6] = 0;
        {s32 t2 = c[8] + (s32)0xFFFF5556;
        t2 = t2 + r;
        c[8] = t2;}
    }
    }
    camera_replay_update_maybe(arg0, arg1);
}

s32 vec_atan2(s32, s32, s32);

s32 camera_fighter_yaw_get(void)
{
    s32 *p;
    s32 a2;
    s32 r;
    s32 v;

    p = (s32 *)camera_fighter_points;
    a2 = p[4];
    r = camera_fighter_points[0];
    v = p[6] - p[2];
    r = vec_atan2(a2 - r, v, a2);
    return (s32)(r << 16) >> 10;
}

void camera_replay_clear_maybe(void)
{
    D_802431D8[0] = 0;
}

s32 func_80150D60(void)
{
    return 0;
}

s32 func_80150D68(void)
{
    return 0;
}

s32 func_80150D70(void)
{
    return 0;
}

s32 camera_yaw_offset_stub_maybe(void)
{
    return 0;
}

s32 func_80150D80(void)
{
    return 0;
}

s32 func_80150D88(void)
{
    return 0;
}

void stage_event_init(void);
s32 fighter_char_in_use_test(s32);
u16 GetTPage(s32, s32, s32, s32);
u16 GetClut(s32, s32);
u32 archive_file_count(u32);
s32 archive_file_load(u32 dest, u32 archive, s32 idx);
void portrait_decode(u8 *, u8 *);
void vram_tim_list_load(u8 *);
void stage_cell_offsets_init(s32);
void stage_packets_build(u8 *, s32, s32, s32, s32, u8 *);
void ranking_tiles_init(u16);
void stage_extra_scenery_load(void);

void stage_load(void)
{
    u8 table[0x100];
#ifdef PORT_PS1
    u8 *portrait = 0;
    u8 *big = 0;
#else
    u8 portrait[0x14F88];
    u8 big[0x14F88];
#endif
    u8 c;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    s32 cnt;
    s32 a;
    s32 b;
    u32 arch;
    StageBlockHdr *p;

    stage_event_init();
    D_80243A04 = 3;
    *(s32 *)D_802439E4 = 0;
    D_802439B0 = 0;
    if (*(s16 *)D_8024356A != 7) {
        if (fighter_char_in_use_test(0x14) != 0) {
            c = D_80022E4C[stage_id];
            D_802439B0 = 1;
            D_802439B2[0] = c;
        }
    }
    i = 0;
    do {
        table[i] = stage_tab[i + (stage_id << 8)];
        i++;
    } while (i < 0x100);
    if (stage_id == 6) {
        D_802439CE = GetTPage(0, 0, 0x58, 0x2C0) & 0x81F;
        D_802439C4 = GetClut(0x2D0, 0x60);
        D_802439C6 = GetClut(0x280, 0x60);
        D_802439C8 = GetClut(0x220, 0x61);
        D_802439CA = GetClut(0x2C0, 0x60);
        D_802439CC = GetClut(0x2D0, 0x60);
    }
    D_80243A08 = 0;
    D_802439C0 = 0;
    D_802439BC = 0;
    n = *(u32 *)D_802E0794 & 0xFFF;
    arch = *(u32 *)(D_80022D98 + stage_id * 4);
    *(s32 *)D_802439E8 = n;
    *(s32 *)stage_cam_yaw = n;
    cnt = archive_file_count(arch);
    if (STAGE_DECOR_ACTIVE()) {
        for (i = 1; i < cnt; i++) {
            archive_file_load((u32)stage_file, arch, i);
            portrait_decode(stage_file, portrait);
            vram_tim_list_load(portrait);
        }
        archive_file_load((u32)big, arch, 0);
        portrait_decode(big, stage_file);
    }
    p = (StageBlockHdr *)stage_file;
    if (STAGE_DECOR_ACTIVE()) {
        k = 0;
        i = 0;
        D_80243A00 = p->unk_004 * 10;
        stage_cell_offsets_init(D_80243A00);
        a = (-D_80243A00 / 2) * 15;
        D_802439D0 = -D_80243A00 * 8;
        D_802439D4 = -D_80243A00 * 8;
        D_802439D8 = D_80243A00 * 7;
        D_802439DC = D_80243A00 * 8;
        D_802439E0 = (D_80243A00 * 14) / 20;
        do {
            j = 0;
            b = (D_80243A00 / 2) * -15;
            do {
                stage_packets_build(stage_file, b, 0, a, k, table);
                k++;
                j++;
                b += D_80243A00;
            } while (j < 0x10);
            i++;
            a += D_80243A00;
        } while (i < 0x10);
    }
#ifndef PORT_PS1
    ranking_tiles_init(stage_id);
    stage_extra_scenery_load();
#endif
}

typedef struct Packet_801510F0 {
    s32 stage;   /* 0x00 stage number (arg4) */
    s32 cursor;  /* 0x04 D_802439C0 when the packet was opened */
    s32 nsteps;  /* 0x08 commands processed so far */
    s32 tbl_b;   /* 0x0C stream start (D_802439B4 after setup) */
    s32 tbl_a;   /* 0x10 table start (D_802439B8) */
    u32 size;    /* 0x14 size word of the stage entry (must be <= 0x100) */
    s32 arg;     /* 0x18 arg5[stage] */
    s32 flag;    /* 0x1C 1 for the stages listed per mode stage_id */
    s16 s20;
    s16 s22;
    s16 s24;
    s16 s26;
    s16 s28;
    s16 s2A;
    s16 s2C;
} Packet_801510F0;

s32 stage_packet_skip_test(s32 arg0, s32 arg1);
s32 stage_cmd_recode_test(s32 arg0, s32 arg1, s32 arg2);
void stage_f3_build(s32 a0, s32 a1, s32 flag);
void stage_ft3_build(s32 a0, s32 a1, s32 flag);
void stage_g3_build(s32 a0, s32 a1, s32 flag);
void stage_gt3_build(s32 a0, s32 a1, s32 flag);
void stage_f4_build(s32 a0, s32 a1, s32 flag);
void stage_ft4_build(s32 a0, s32 a1, s32 flag, s32 code, s32 mode);
void stage_g4_build(s32 a0, s32 a1, s32 flag);
void stage_gt4_build(s32 a0, s32 a1, s32 flag);
void stage_ft4_texwin_build(s32 a0, s32 a1, s32 flag);
void stage_gt4_texwin_build(s32 a0, s32 a1, s32 flag);

/* Builds the next scenery packet (table stage_work, 0x30 bytes) from the entry of stage arg4 in the block arg0
   (entries of 0x1C bytes after a 0xC header), then walks the stage's command stream D_802439B4: each command word
   (kind << 24 | sizes) calls its stage_*_build(pkt, slot, flag) function and advances the stream pointer D_802439B4
   and the vertex cursor D_802439C0 by the command's sizes. */
void stage_packets_build(u8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5)
{
    s32 base;   /* block start + header */
    s32 count;  /* number of commands */
    s32 i;
    s32 ta;
    s32 tb;
    u32 *w;
    Packet_801510F0 *pkt;

    if (stage_packet_skip_test(arg4, D_802439B0) != 0) {
        return;
    }
    arg0 += 0xC;  /* skip the block header; arg0 is then moved to the stage entry */
    base = (s32)arg0;
    D_802439B4 = (StageCmd *)base;
    D_802439B8 = base;
    arg0 += arg4 * 0x1C;
    ta = base + *(s32 *)arg0;
    D_802439B8 = ta;
    tb = base + *(s32 *)(arg0 + 0x10);
    D_802439B4 = (StageCmd *)tb;
    count = *(s32 *)(arg0 + 0x14);
    if (count == 0) {
        return;
    }
    if (count < 0) {
        return;
    }
    pkt = (Packet_801510F0 *)(stage_work + D_802439BC * 0x30);
    pkt->stage = arg4;
    pkt->cursor = D_802439C0;
    pkt->nsteps = 0;
    pkt->s28 = arg1;
    pkt->s2A = arg2;
    pkt->s2C = arg3;
    pkt->s24 = 0;
    pkt->s22 = 0;
    pkt->s20 = 0;
    pkt->tbl_b = tb;
    pkt->tbl_a = ta;
    pkt->size = *(s32 *)(arg0 + 4);
    pkt->arg = arg5[arg4];
    pkt->flag = 0;
    if (stage_id == 3) {
        if (pkt->stage < 16) {
            pkt->flag = 1;
        } else if (pkt->stage == 23) {
            pkt->flag = 1;
        } else if (pkt->stage == 24) {
            pkt->flag = 1;
        }
    } else if (stage_id == 4) {
        if (pkt->stage < 0x55) {
            pkt->flag = 1;
        }
    } else if (stage_id == 11) {
        switch (pkt->stage) {
        case 0: case 1:
        case 14: case 15: case 16: case 17:
        case 30: case 31:
        case 224: case 225:
        case 238: case 239: case 240: case 241:
        case 254: case 255:
            pkt->flag = 1;
            break;
        }
    }
    if (pkt->size >= 0x101) {
        return;
    }
    for (i = 0; i < count; i++) {
#ifdef PORT_PS1
        s32 port_cursor = D_802439C0;
#endif
        if (stage_cmd_recode_test(pkt->stage, i, D_802439B0) != 0) {
            /* some command words are rewritten to a short code -0x100..-0xF9 first */
            w = (u32 *)D_802439B4;
            switch (*w) {
            case 0x2D010709: *w = -0x100; break;
            case 0x3D010A0C: *w = -0xFF; break;
            case 0xBD010A0C: *w = -0xFE; break;
            case 0x2C000709: *w = -0xFD; break;
            case 0xAD010709: *w = -0xFC; break;
            case 0x25010607: *w = -0xFB; break;
            case 0x35010809: *w = -0xFA; break;
            case 0xAC000709: *w = -0xF9; break;
            }
        }
        switch (*(u32 *)D_802439B4) {
        case 0x20000304:
            stage_f3_build((s32)pkt, 0, 0);
            D_802439C0 += 5; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x10);
            break;
        case 0x24000507:
            stage_ft3_build((s32)pkt, 1, 0);
            D_802439C0 += 8; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x18);
            break;
        case 0x30000406:
            stage_g3_build((s32)pkt, 2, 0);
            D_802439C0 += 7; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x14);
            break;
        case 0x34000609:
            stage_gt3_build((s32)pkt, 3, 0);
            D_802439C0 += 0xA; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x1C);
            break;
        case 0x28000405:
            stage_f4_build((s32)pkt, 4, 0);
            D_802439C0 += 6; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x14);
            break;
        case 0x2C000709:
            ((void (*)(s32, s32, s32))stage_ft4_build)((s32)pkt, 5, 0);
        case 0xFFFFFF03:
            D_802439C0 += 0xA; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x20);
            break;
        case 0x38000508:
            stage_g4_build((s32)pkt, 6, 0);
            D_802439C0 += 9; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x18);
            break;
        case 0x3C00080C:
            stage_gt4_build((s32)pkt, 7, 0);
            D_802439C0 += 0xD; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x24);
            break;
        case 0x21010304:
            stage_f3_build((s32)pkt, 8, 1);
            D_802439C0 += 5; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x10);
            break;
        case 0x25010607:
            stage_ft3_build((s32)pkt, 9, 1);
        case 0xFFFFFF05:
            D_802439C0 += 8; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x1C);
            break;
        case 0x31010506:
            stage_g3_build((s32)pkt, 0xA, 1);
            D_802439C0 += 7; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x18);
            break;
        case 0x35010809:
            stage_gt3_build((s32)pkt, 0xB, 1);
        case 0xFFFFFF06:
            D_802439C0 += 0xA; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x24);
            break;
        case 0x29010305:
            stage_f4_build((s32)pkt, 0xC, 1);
            D_802439C0 += 6; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x10);
            break;
        case 0x2D010709:
            stage_ft4_build((s32)pkt, 0xD, 1, pkt->stage, i);
        case 0xFFFFFF00:
            D_802439C0 += 0xA; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x20);
            break;
        case 0x39010608:
            stage_g4_build((s32)pkt, 0xE, 1);
            D_802439C0 += 9; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x1C);
            break;
        case 0x3D010A0C:
            stage_gt4_build((s32)pkt, 0xF, 1);
        case 0xFFFFFF01:
            D_802439C0 += 0xD; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x2C);
            break;
        case 0xAD010709:
            stage_ft4_texwin_build((s32)pkt, 0x10, 1);
        case 0xFFFFFF04:
            D_802439C0 += 0x10; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x20);
            break;
        case 0xBD010A0C:
            stage_gt4_texwin_build((s32)pkt, 0x11, 1);
        case 0xFFFFFF02:
            D_802439C0 += 0x13; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x2C);
            break;
        case 0xAC000709:
            stage_ft4_texwin_build((s32)pkt, 0x12, 0);
        case 0xFFFFFF07:
            D_802439C0 += 0x10; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x20);
            break;
        case 0xBC00080C:
            stage_gt4_texwin_build((s32)pkt, 0x13, 0);
            D_802439C0 += 0x13; D_802439B4 = (StageCmd *)((u8 *)D_802439B4 + 0x24);
            break;
        default:
            return;
        }
#ifdef PORT_PS1
        port_stage_packet(port_cursor, D_802439C0);
#endif
        pkt->nsteps += 1;
    }
    D_802439BC += 1;
    D_80243A08 += 1;
}

void SetPolyFT3_maybe(void *);

void stage_ft3_build(s32 a0, s32 a1, s32 flag)
{
    POLY_FT3 *q;
    StageCmd *s1;
    u8 *base;
    StageCmd *t;
    s32 i;
    s32 off;
    u8 d;

    i = 0;
    s1 = D_802439B4;
    base = stage_packets;
    off = i;
loop:
    q = (POLY_FT3 *)(off + (D_802439C0 * 4 + (s32)base));
    SetPolyFT3_maybe(q);
    if (flag != 0) {
        t = D_802439B4;
        q->clut = STAGE_WORD(s1->g[0]);
        q->tpage = STAGE_WORD(s1->g[1]);
        q->u0 = t->g[0].a;
        q->v0 = D_802439B4->g[0].b;
        q->u1 = D_802439B4->g[1].a;
        q->v1 = D_802439B4->g[1].b;
        q->u2 = D_802439B4->g[2].a;
        q->v2 = D_802439B4->g[2].b;
        q->r0 = D_802439B4->g[3].a;
        q->g0 = D_802439B4->g[3].b;
        q->b0 = D_802439B4->g[3].c;
    } else {
        t = D_802439B4;
        q->clut = STAGE_WORD(s1->g[0]);
        q->tpage = STAGE_WORD(s1->g[1]);
        q->u0 = t->g[0].a;
        q->v0 = D_802439B4->g[0].b;
        q->u1 = D_802439B4->g[1].a;
        q->v1 = D_802439B4->g[1].b;
        q->u2 = D_802439B4->g[2].a;
        d = D_802439B4->g[2].b;
        q->r0 = 0x80;
        q->g0 = 0x80;
        q->b0 = 0x80;
        q->v2 = d;
    }
    if (D_802439B0 != 0) {
        q->r0 = D_802439B2[0];
        q->g0 = D_802439B2[0];
        q->b0 = D_802439B2[0];
    }
    off += 0xFA00;
    i++;
    if (i < 2)
        goto loop;
}

void SetPolyG3_maybe(void *);

void stage_g3_build(s32 a0, s32 a1, s32 flag)
{
    s32 i;
    s32 off;
    POLY_G3 *p;
    u8 *base;
    s32 c;

    i = 0;
    base = stage_packets;
    c = 0x80;
    off = i;
    do {
        p = (POLY_G3 *)(off + (D_802439C0 * 4 + (s32)base));
        SetPolyG3_maybe(p);
        if (flag != 0) {
            p->r0 = D_802439B4->g[0].a;
            p->g0 = D_802439B4->g[0].b;
            p->b0 = D_802439B4->g[0].c;
            p->r1 = D_802439B4->g[1].a;
            p->g1 = D_802439B4->g[1].b;
            p->b1 = D_802439B4->g[1].c;
            p->r2 = D_802439B4->g[2].a;
            p->g2 = D_802439B4->g[2].b;
            p->b2 = D_802439B4->g[2].c;
        } else {
            p->r0 = c;
            p->g0 = c;
            p->b0 = c;
            p->r1 = c;
            p->g1 = c;
            p->b1 = c;
            p->r2 = c;
            p->g2 = c;
            p->b2 = c;
        }
        if (D_802439B0 != 0) {
            p->r0 = D_802439B2[0];
            p->g0 = D_802439B2[0];
            p->b0 = D_802439B2[0];
            p->r1 = D_802439B2[0];
            p->g1 = D_802439B2[0];
            p->b1 = D_802439B2[0];
            p->r2 = D_802439B2[0];
            p->g2 = D_802439B2[0];
            p->b2 = D_802439B2[0];
        }
        off += 0xFA00;
        i++;
    } while (i < 2);
}

void SetPolyGT3_maybe(void *);

void stage_gt3_build(s32 a0, s32 a1, s32 flag)
{
    StageCmd *src;
    s32 i;
    s32 off;
    POLY_GT3 *d;
    StageCmd *q;
    s32 c;

    src = D_802439B4;
    i = 0;
    c = 0x80;
    off = i;
loop:
    {
        { s32 b; b = D_802439C0 * 4 + (s32)stage_packets; d = (POLY_GT3 *)(off + b); }
        SetPolyGT3_maybe(d);
        if (flag != 0) {
            q = D_802439B4;
            d->clut = STAGE_WORD(src->g[0]);
            d->tpage = STAGE_WORD(src->g[1]);
            d->u0 = q->g[0].a;
            d->v0 = D_802439B4->g[0].b;
            d->u1 = D_802439B4->g[1].a;
            d->v1 = D_802439B4->g[1].b;
            d->u2 = D_802439B4->g[2].a;
            d->v2 = D_802439B4->g[2].b;
            d->r0 = D_802439B4->g[3].a;
            d->g0 = D_802439B4->g[3].b;
            d->b0 = D_802439B4->g[3].c;
            d->r1 = D_802439B4->g[4].a;
            d->g1 = D_802439B4->g[4].b;
            d->b1 = D_802439B4->g[4].c;
            d->r2 = D_802439B4->g[5].a;
            d->g2 = D_802439B4->g[5].b;
            d->b2 = D_802439B4->g[5].c;
        } else {
            q = D_802439B4;
            d->clut = STAGE_WORD(src->g[0]);
            d->tpage = STAGE_WORD(src->g[1]);
            d->u0 = q->g[0].a;
            d->v0 = D_802439B4->g[0].b;
            d->u1 = D_802439B4->g[1].a;
            d->v1 = D_802439B4->g[1].b;
            d->u2 = D_802439B4->g[2].a;
            d->v2 = D_802439B4->g[2].b;
            d->r0 = c;
            d->g0 = c;
            d->b0 = c;
            d->r1 = c;
            d->g1 = c;
            d->b1 = c;
            d->r2 = c;
            d->g2 = c;
            d->b2 = c;
        }
        if (D_802439B0 != 0) {
            d->r0 = D_802439B2[0];
            d->g0 = D_802439B2[0];
            d->b0 = D_802439B2[0];
            d->r1 = D_802439B2[0];
            d->g1 = D_802439B2[0];
            d->b1 = D_802439B2[0];
            d->r2 = D_802439B2[0];
            d->g2 = D_802439B2[0];
            d->b2 = D_802439B2[0];
        }
        off += 0xFA00;
    }
    i++;
    if (i < 2)
        goto loop;
}

u16 GetClut(s32, s32);
u16 GetTPage(s32, s32, s32, s32);
void SetSemiTrans_maybe(void *, s32);
void SetPolyFT4_maybe(void *);

void stage_ft4_build(s32 a0, s32 a1, s32 flag, s32 code, s32 mode)
{
    StageCmd *sp10;
    s32 i;
    s32 off;
    s32 used;
    StageCmd *q;
    POLY_FT4 *p;
    u16 cl;
    u16 tp;
    u8 *base;

    i = 0;
    off = 0;
    sp10 = D_802439B4;
    do {
        used = 0;
        base = stage_packets + D_802439C0 * 4;
        p = (POLY_FT4 *)(off + (s32)base);
        SetPolyFT4_maybe(p);
        if (flag != 0) {
            q = D_802439B4;
            p->clut = STAGE_WORD(sp10->g[0]);
            p->tpage = STAGE_WORD(sp10->g[1]);
            p->u0 = q->g[0].a;
            p->v0 = D_802439B4->g[0].b;
            p->u1 = D_802439B4->g[1].a;
            p->v1 = D_802439B4->g[1].b;
            p->u2 = D_802439B4->g[2].a;
            p->v2 = D_802439B4->g[2].b;
            p->u3 = D_802439B4->g[3].a;
            p->v3 = D_802439B4->g[3].b;
            p->r0 = D_802439B4->g[4].a;
            p->g0 = D_802439B4->g[4].b;
            p->b0 = D_802439B4->g[4].c;
            if (stage_id == 6) {
                if (p->clut == D_802439C4 &&
                    (p->tpage & 0x81F) == D_802439CE) {
                    p->tpage = GetTPage(0, 1, 0x58, 0x2C0);
                    SetSemiTrans_maybe(p, 1);
                    used = 1;
                }
                if ((code == 0x62 && (mode == 2 || mode == 4)) ||
                    (code == 0x63 && mode == 2) ||
                    (code == 0x64 && mode == 1) ||
                    (code == 0x65 && (mode == 2 || mode == 5)) ||
                    (code == 0x9A && (mode == 2 || mode == 5))) {
                    p->tpage = GetTPage(0, 0, 0, 0x240);
                    p->clut = GetClut(0x290, 0x60);
                    used = 1;
                    p->u0 = 0;
                    p->v0 = 0x7E;
                    p->u1 = 0x3E;
                    p->v1 = 0x7E;
                    p->u2 = 0;
                    p->v2 = 0x40;
                    p->u3 = 0x3E;
                    p->v3 = 0x40;
                }
                if ((code == 0x62 && (mode == 1 || mode == 3)) ||
                    (code == 0x63 && mode == 1) ||
                    (code == 0x64 && mode == 0) ||
                    (code == 0x65 && (mode == 1 || mode == 4)) ||
                    (code == 0x9A && (mode == 1 || mode == 4))) {
                    p->tpage = GetTPage(0, 0, 0, 0x200);
                    p->clut = GetClut(0x290, 0x60);
                    used = 1;
                    p->u0 = 0x3E;
                    p->v0 = 0;
                    p->u1 = 0;
                    p->v1 = 0;
                    p->u2 = 0x3E;
                    p->v2 = 0x3E;
                    p->u3 = 0;
                    p->v3 = 0x3E;
                }
                if ((code == 0x6A && (mode == 2 || mode == 5)) ||
                    (code == 0x92 && (mode == 1 || mode == 3)) ||
                    (code == 0x93 && mode == 2) ||
                    (code == 0x94 && mode == 2) ||
                    (code == 0x95 && (mode == 2 || mode == 5))) {
                    p->tpage = GetTPage(0, 0, 0, 0x240);
                    p->clut = GetClut(0x290, 0x60);
                    used = 1;
                    p->u0 = 0x3E;
                    p->v0 = 0x7E;
                    p->u1 = 0;
                    p->v1 = 0x7E;
                    p->u2 = 0x3E;
                    p->v2 = 0x40;
                    p->u3 = 0;
                    p->v3 = 0x40;
                }
                if ((code == 0x6A && (mode == 1 || mode == 4)) ||
                    (code == 0x92 && (mode == 0 || mode == 4)) ||
                    (code == 0x93 && mode == 1) ||
                    (code == 0x94 && mode == 1) ||
                    (code == 0x95 && (mode == 1 || mode == 4))) {
                    p->tpage = GetTPage(0, 0, 0, 0x200);
                    p->clut = GetClut(0x290, 0x60);
                    used = 1;
                    p->u0 = 0;
                    p->v0 = 0;
                    p->u1 = 0x3E;
                    p->v1 = 0;
                    p->u2 = 0;
                    p->v2 = 0x3E;
                    p->u3 = 0x3E;
                    p->v3 = 0x3E;
                }
                if ((code == 0x62 && (mode == 0 || mode == 5)) ||
                    (code == 0x63 && mode == 0) ||
                    (code == 0x64 && mode == 2) ||
                    (code == 0x65 && (mode == 0 || mode == 3)) ||
                    (code == 0x9A && (mode == 0 || mode == 3))) {
                    tp = GetTPage(0, 1, 0x90, 0x230);
                    cl = D_802439C6;
                    p->tpage = tp;
                    p->u0 = 0x40;
                    p->v0 = 0x4E;
                    p->u1 = 0x40;
                    p->v1 = 0x30;
                    p->u2 = 0x7E;
                    p->v2 = 0x4E;
                    p->u3 = 0x7E;
                    p->v3 = 0x30;
                    p->clut = cl;
                    SetSemiTrans_maybe(p, 1);
                    used = 1;
                }
                if ((code == 0x6A && (mode == 0 || mode == 3)) ||
                    (code == 0x92 && (mode == 2 || mode == 5)) ||
                    (code == 0x93 && mode == 0) ||
                    (code == 0x94 && mode == 0) ||
                    (code == 0x95 && (mode == 0 || mode == 3))) {
                    tp = GetTPage(0, 1, 0x90, 0x230);
                    cl = D_802439C6;
                    p->tpage = tp;
                    p->u0 = 0x40;
                    p->v0 = 0x30;
                    p->u1 = 0x40;
                    p->v1 = 0x4E;
                    p->u2 = 0x7E;
                    p->v2 = 0x30;
                    p->u3 = 0x7E;
                    p->v3 = 0x4E;
                    p->clut = cl;
                    SetSemiTrans_maybe(p, 1);
                    used = 1;
                }
            }
        } else {
            q = D_802439B4;
            p->clut = STAGE_WORD(sp10->g[0]);
            p->tpage = STAGE_WORD(sp10->g[1]);
            p->u0 = q->g[0].a;
            p->v0 = D_802439B4->g[0].b;
            p->u1 = D_802439B4->g[1].a;
            p->v1 = D_802439B4->g[1].b;
            p->u2 = D_802439B4->g[2].a;
            p->v2 = D_802439B4->g[2].b;
            p->u3 = D_802439B4->g[3].a;
            p->v3 = D_802439B4->g[3].b;
            p->r0 = 0x80;
            p->g0 = 0x80;
            p->b0 = 0x80;
        }
        if (D_802439B0 != 0 && used == 0) {
            p->r0 = D_802439B2[0];
            p->g0 = D_802439B2[0];
            p->b0 = D_802439B2[0];
        }
        off += 0xFA00;
        i++;
    } while (i < 2);
}

void SetPolyG4_maybe(void *);

void stage_g4_build(s32 a0, s32 a1, s32 flag)
{
    s32 i;
    s32 off;
    POLY_G4 *p;
    u8 *base;
    s32 c;

    i = 0;
    base = stage_packets;
    c = 0x80;
    off = i;
    do {
        p = (POLY_G4 *)(off + (D_802439C0 * 4 + (s32)base));
        SetPolyG4_maybe(p);
        if (flag != 0) {
            p->r0 = D_802439B4->g[0].a;
            p->g0 = D_802439B4->g[0].b;
            p->b0 = D_802439B4->g[0].c;
            p->r1 = D_802439B4->g[1].a;
            p->g1 = D_802439B4->g[1].b;
            p->b1 = D_802439B4->g[1].c;
            p->r2 = D_802439B4->g[2].a;
            p->g2 = D_802439B4->g[2].b;
            p->b2 = D_802439B4->g[2].c;
            p->r3 = D_802439B4->g[3].a;
            p->g3 = D_802439B4->g[3].b;
            p->b3 = D_802439B4->g[3].c;
        } else {
            p->r0 = c;
            p->g0 = c;
            p->b0 = c;
            p->r1 = c;
            p->g1 = c;
            p->b1 = c;
            p->r2 = c;
            p->g2 = c;
            p->b2 = c;
            p->r3 = c;
            p->g3 = c;
            p->b3 = c;
        }
        if (D_802439B0 != 0) {
            p->r0 = D_802439B2[0];
            p->g0 = D_802439B2[0];
            p->b0 = D_802439B2[0];
            p->r1 = D_802439B2[0];
            p->g1 = D_802439B2[0];
            p->b1 = D_802439B2[0];
            p->r2 = D_802439B2[0];
            p->g2 = D_802439B2[0];
            p->b2 = D_802439B2[0];
            p->r3 = D_802439B2[0];
            p->g3 = D_802439B2[0];
            p->b3 = D_802439B2[0];
        }
        off += 0xFA00;
        i++;
    } while (i < 2);
}

void SetPolyGT4_maybe(void *);

void stage_gt4_build(s32 a0, s32 a1, s32 flag)
{
    StageCmd *s;
    POLY_GT4 *r;
    StageCmd *t;
    s32 off;
    s32 i;
    s32 c;
    u8 v;

    s = D_802439B4;
    i = 0;
    c = 0x80;
    off = i;
    do {
        r = (POLY_GT4 *)((u8 *)off + (D_802439C0 * 4 + (s32)stage_packets));
        SetPolyGT4_maybe(r);
        if (flag != 0) {
            t = D_802439B4;
            r->clut = STAGE_WORD(s->g[0]);
            r->tpage = STAGE_WORD(s->g[1]);
            r->u0 = t->g[0].a;
            r->v0 = D_802439B4->g[0].b;
            r->u1 = D_802439B4->g[1].a;
            r->v1 = D_802439B4->g[1].b;
            r->u2 = D_802439B4->g[2].a;
            r->v2 = D_802439B4->g[2].b;
            r->u3 = D_802439B4->g[3].a;
            r->v3 = D_802439B4->g[3].b;
            r->r0 = D_802439B4->g[4].a;
            r->g0 = D_802439B4->g[4].b;
            r->b0 = D_802439B4->g[4].c;
            r->r1 = D_802439B4->g[5].a;
            r->g1 = D_802439B4->g[5].b;
            r->b1 = D_802439B4->g[5].c;
            r->r2 = D_802439B4->g[6].a;
            r->g2 = D_802439B4->g[6].b;
            r->b2 = D_802439B4->g[6].c;
            r->r3 = D_802439B4->g[7].a;
            r->g3 = D_802439B4->g[7].b;
            r->b3 = D_802439B4->g[7].c;
        } else {
            t = D_802439B4;
            r->clut = STAGE_WORD(s->g[0]);
            r->tpage = STAGE_WORD(s->g[1]);
            r->u0 = t->g[0].a;
            r->v0 = D_802439B4->g[0].b;
            r->u1 = D_802439B4->g[1].a;
            r->v1 = D_802439B4->g[1].b;
            r->u2 = D_802439B4->g[2].a;
            r->v2 = D_802439B4->g[2].b;
            r->u3 = D_802439B4->g[3].a;
            v = D_802439B4->g[3].b;
            r->r0 = c;
            r->g0 = c;
            r->b0 = c;
            r->r1 = c;
            r->g1 = c;
            r->v3 = v;
            r->b1 = c;
            r->r2 = c;
            r->g2 = c;
            r->b2 = c;
            r->r3 = c;
            r->g3 = c;
            r->b3 = c;
        }
        if (D_802439B0 != 0) {
            r->r0 = D_802439B2[0];
            r->g0 = D_802439B2[0];
            r->b0 = D_802439B2[0];
            r->r1 = D_802439B2[0];
            r->g1 = D_802439B2[0];
            r->b1 = D_802439B2[0];
            r->r2 = D_802439B2[0];
            r->g2 = D_802439B2[0];
            r->b2 = D_802439B2[0];
            r->r3 = D_802439B2[0];
            r->g3 = D_802439B2[0];
            r->b3 = D_802439B2[0];
        }
        off += 0xFA00;
        i++;
    } while (i < 2);
}

void SetPolyFT4_maybe(void *);
void SetTexWindow(void *, void *);

void stage_ft4_texwin_build(s32 a0, s32 a1, s32 flag)
{
    StageCmd *s;
    POLY_FT4 *p;
    StageCmd *q;
    s32 off;
    s32 i;
    s16 win[8];

    s = D_802439B4;
    i = 0;
    off = i;
loop:
    {
        { s32 b; b = D_802439C0 * 4 + (s32)stage_packets; p = (POLY_FT4 *)(off + b); }
        SetPolyFT4_maybe(p);
        if (flag != 0) {
            q = D_802439B4;
            p->clut = STAGE_WORD(s->g[0]);
            p->tpage = STAGE_WORD(s->g[1]);
            p->u0 = q->g[0].a;
            p->v0 = D_802439B4->g[0].b;
            p->u1 = D_802439B4->g[1].a;
            p->v1 = D_802439B4->g[1].b;
            p->u2 = D_802439B4->g[2].a;
            p->v2 = D_802439B4->g[2].b;
            p->u3 = D_802439B4->g[3].a;
            p->v3 = D_802439B4->g[3].b;
            p->r0 = D_802439B4->g[4].a;
            p->g0 = D_802439B4->g[4].b;
            p->b0 = D_802439B4->g[4].c;
        } else {
            u8 t;
            q = D_802439B4;
            p->clut = STAGE_WORD(s->g[0]);
            p->tpage = STAGE_WORD(s->g[1]);
            p->u0 = q->g[0].a;
            p->v0 = D_802439B4->g[0].b;
            p->u1 = D_802439B4->g[1].a;
            p->v1 = D_802439B4->g[1].b;
            p->u2 = D_802439B4->g[2].a;
            p->v2 = D_802439B4->g[2].b;
            p->u3 = D_802439B4->g[3].a;
            t = D_802439B4->g[3].b;
            p->r0 = 0x80;
            p->g0 = 0x80;
            p->b0 = 0x80;
            p->v3 = t;
        }
        if (D_802439B4->code < 0) {
            win[0] = D_802439B4->g[3].c;
            win[1] = D_802439B4->g[3].d;
            win[2] = D_802439B4->g[2].c;
            win[3] = D_802439B4->g[2].d;
            win[4] = 0;
            win[5] = 0;
            win[6] = 0;
            win[7] = 0;
            SetTexWindow((u8 *)p + 0x28, &win[0]);
            SetTexWindow((u8 *)p + 0x34, &win[4]);
        }
        if (D_802439B0 != 0) {
            p->r0 = D_802439B2[0];
            p->g0 = D_802439B2[0];
            p->b0 = D_802439B2[0];
        }
        off += 0xFA00;
    }
    i++;
    if (i < 2)
        goto loop;
}

void SetTexWindow(void *, void *);
void SetPolyGT4_maybe(void *);

void stage_gt4_texwin_build(s32 a0, s32 a1, s32 flag)
{
    s16 a[4];
    s16 b[4];
    s32 i;
    s32 c;
    POLY_GT4 *d;
    StageCmd *src;
    StageCmd *t;

    src = D_802439B4;
    i = 0;
    c = 0x80;
    do {
        d = (POLY_GT4 *)&((u8 (*)[0xFA00])stage_packets)[i][D_802439C0 * 4];
        SetPolyGT4_maybe(d);
        if (flag != 0) {
            t = D_802439B4;
            d->clut = STAGE_WORD(src->g[0]);
            d->tpage = STAGE_WORD(src->g[1]);
            d->u0 = t->g[0].a;
            d->v0 = D_802439B4->g[0].b;
            d->u1 = D_802439B4->g[1].a;
            d->v1 = D_802439B4->g[1].b;
            d->u2 = D_802439B4->g[2].a;
            d->v2 = D_802439B4->g[2].b;
            d->u3 = D_802439B4->g[3].a;
            d->v3 = D_802439B4->g[3].b;
            d->r0 = D_802439B4->g[4].a;
            d->g0 = D_802439B4->g[4].b;
            d->b0 = D_802439B4->g[4].c;
            d->r1 = D_802439B4->g[5].a;
            d->g1 = D_802439B4->g[5].b;
            d->b1 = D_802439B4->g[5].c;
            d->r2 = D_802439B4->g[6].a;
            d->g2 = D_802439B4->g[6].b;
            d->b2 = D_802439B4->g[6].c;
            d->r3 = D_802439B4->g[7].a;
            d->g3 = D_802439B4->g[7].b;
            d->b3 = D_802439B4->g[7].c;
        } else {
            t = D_802439B4;
            d->clut = STAGE_WORD(src->g[0]);
            d->tpage = STAGE_WORD(src->g[1]);
            d->u0 = t->g[0].a;
            d->v0 = D_802439B4->g[0].b;
            d->u1 = D_802439B4->g[1].a;
            d->v1 = D_802439B4->g[1].b;
            d->u2 = D_802439B4->g[2].a;
            d->v2 = D_802439B4->g[2].b;
            d->u3 = D_802439B4->g[3].a;
            d->v3 = D_802439B4->g[3].b;
            d->r0 = c;
            d->g0 = c;
            d->b0 = c;
            d->r1 = c;
            d->g1 = c;
            d->b1 = c;
            d->r2 = c;
            d->g2 = c;
            d->b2 = c;
            d->r3 = c;
            d->g3 = c;
            d->b3 = c;
        }
        if (D_802439B4->code < 0) {
            a[0] = D_802439B4->g[3].c;
            a[1] = D_802439B4->g[3].d;
            a[2] = D_802439B4->g[2].c;
            a[3] = D_802439B4->g[2].d;
            b[0] = 0;
            b[1] = 0;
            b[2] = 0;
            b[3] = 0;
            SetTexWindow((u8 *)d + 0x34, a);
            SetTexWindow((u8 *)d + 0x40, b);
        }
        if (D_802439B0 != 0) {
            d->r0 = D_802439B2[0];
            d->g0 = D_802439B2[0];
            d->b0 = D_802439B2[0];
            d->r1 = D_802439B2[0];
            d->g1 = D_802439B2[0];
            d->b1 = D_802439B2[0];
            d->r2 = D_802439B2[0];
            d->g2 = D_802439B2[0];
            d->b2 = D_802439B2[0];
            d->r3 = D_802439B2[0];
            d->g3 = D_802439B2[0];
            d->b3 = D_802439B2[0];
        }
        i++;
    } while (i < 2);
}

void stage7_anim_init(void);
extern const s32 tbl_80022DD4[] ALIAS("D_80022DD4");

void stage_axis_init(void)
{
    *(s32 *)D_802439E4 = tbl_80022DD4[(stage_id << 1) | 1];
    stage7_anim_init();
    D_80243A0C[0] = 0;
}

void SetPolyF3_maybe(void *);

void stage_f3_build(s32 a0, s32 a1, s32 flag)
{
    s32 i;
    s32 off;
    POLY_F3 *p;
    u8 *base;
    s32 c;

    i = 0;
    base = stage_packets;
    c = 0x80;
    off = i;
    do {
        p = (POLY_F3 *)(off + (D_802439C0 * 4 + (s32)base));
        SetPolyF3_maybe(p);
        if (flag != 0) {
            p->r0 = D_802439B4->g[0].a;
            p->g0 = D_802439B4->g[0].b;
            p->b0 = D_802439B4->g[0].c;
        } else {
            p->r0 = c;
            p->g0 = c;
            p->b0 = c;
        }
        if (D_802439B0 != 0) {
            p->r0 = D_802439B2[0];
            p->g0 = D_802439B2[0];
            p->b0 = D_802439B2[0];
        }
        off += 0xFA00;
        i++;
    } while (i < 2);
}

void SetPolyF4_maybe(u8 *);

void stage_f4_build(s32 a0, s32 a1, s32 flag)
{
    s32 i;
    POLY_F4 *p;
    u8 *q;

    i = 0;
    do {
        q = (u8 *)((u32 *)stage_packets + D_802439C0); p = (POLY_F4 *)(i * 0xFA00 + (s32)q);
        SetPolyF4_maybe(p);
        if (flag != 0) {
            p->r0 = D_802439B4->g[0].a;
            p->g0 = D_802439B4->g[0].b;
            p->b0 = D_802439B4->g[0].c;
        } else {
            p->r0 = 0x80;
            p->g0 = 0x80;
            p->b0 = 0x80;
        }
        if (D_802439B0 != 0) {
            p->r0 = D_802439B2[0];
            p->g0 = D_802439B2[0];
            p->b0 = D_802439B2[0];
        }
        i += 1;
    } while (i < 2);
}

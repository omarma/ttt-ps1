/* Characters: functions 80105B34-80108208 of the arcade program. */
#include "common.h"

s32 rom_read_async(u32 dest, u32 addr, s32 len);
s32 rom_read_wait(void);

#ifndef PORT_PS1   /* replaced by src/port/anim_decode.c */
void anim_decode(u32 src, u16 *dst, s32 n, s32 count)
{
    u16 hdr[0x98];
    u8 blk[0x600];
    u16 *p;
    u16 *tp;
    u32 off;
    u16 *d;
    s32 idx;
    s32 bits, bn, i, code, sh, val, shift, mask;
    s32 k, j;
    u16 a;

    rom_read_async((u32)hdr, src, 0x130);
    d = dst;
    rom_read_wait();

    if (n + 1 >= ((u8 *)hdr)[0]) {
        p = hdr + 0x74 / 2;
        for (i = 0; i < count; i++) {
            *d++ = *p++;
        }
        return;
    }

    if (n != 0) {
        idx = (n - 1) / 16 + 0x73;
        off = src + hdr[idx] * 2;
        j = (u32)blk;
        rom_read_async(j, off & ~3, 0x600);
    }

    p = hdr + 1;
    for (i = 0; i < count; i++) {
        *d++ = *p++;
    }

    if (n == 0) {
        return;
    }

    p = (u16 *)(blk + (off & 2));
    bn = 0;
    bits = 0;
    n = ((n - 1) & 0xF) + 1;
    d = dst;
    rom_read_wait();

    for (i = 0; i < count; i++) {
        tp = p;
        if (bn < 4) {
            bits += *p++ << bn;
            bn += 16;
        }
        tp += bits & 0xF;
        bits >>= 4;
        bn -= 4;
        a = *d;
        sh = 4;
        if ((u32)(i - 1) < 2)
            sh = 2;
        k = 0;
        j = 0;
        if (n != 0) {
            do {
                if (bn < 16) {
                    bits += *p++ << bn;
                    bn += 16;
                }
                if (k == 0) {
                    code = bits & 0xF;
                    bits >>= 4;
                    bn -= 4;
                    if (code >= 8) {
                        k = (bits + 1) & 0xF;
                        bits >>= 4;
                        bn -= 4;
                        code -= 8;
                    }
                } else {
                    k--;
                }
                switch (code) {
                case 0:
                    continue;
                case 1:
                    val = -0x54;
                    shift = 6;
                    mask = 0x3F;
                    break;
                case 2:
                    val = -0x14;
                    shift = 4;
                    mask = 0xF;
                    break;
                case 3:
                    val = -4;
                    shift = 2;
                    mask = 3;
                    break;
                case 4:
                    val = 1;
                    shift = 2;
                    mask = 3;
                    break;
                case 5:
                    val = 5;
                    shift = 4;
                    mask = 0xF;
                    break;
                case 6:
                    val = 0x15;
                    shift = 6;
                    mask = 0x3F;
                    break;
                case 7:
                    if (bn < 12) {
                        bits += *p++ << bn;
                        bn += 16;
                    }
                    a = (bits & 0xFFF) << sh;
                    bits >>= 12;
                    bn -= 12;
                    continue;
                }
                a += (val + (bits & mask)) << sh;
                bits >>= shift;
                bn -= shift;
            } while (++j < n);
        }
        *d++ = a;
        p = tp;
        bn = 0;
        bits = 0;
    }
}
#endif

void anim_decode(u32, u16 *, s32, s32);

void anim_decode_count57(s32 a0, s32 a1, s32 a2)
{
    anim_decode((u32)a0, (u16 *)a1, a2, 0x39);
}

void anim_decode(u32, u16 *, s32, s32);

void anim_decode_count3_scaled_pair(void *a0, s16 *q, s32 a2, Player *pl)
{
    s32 s1;

    if (pl->held < 0) {
        if (pl == players)
            s1 = AS(s32, pl[1].unk_520);
        else
            s1 = AS(s32, players[0].unk_520);
    } else {
        s1 = AS(s32, pl->unk_520);
    }
    anim_decode((u32)a0, (u16 *)q, a2, 3);
    q++;
    *q = (*q * s1) / 4096;
    q++;
    *q = (*q * s1) / 4096;
}

void anim_decode(u32, u16 *, s32, s32);

void anim_decode_count57_scaled_pair(void *a0, s16 *a1, s32 a2, Player *a3)
{
    s16 *p;
    s16 *q;
    s32 k;
    s32 v;

    p = a1;
    if (a3->held < 0) {
        if (a3 == players)
            k = AS(s32, a3[1].unk_520);
        else
            k = AS(s32, players[0].unk_520);
    } else {
        k = AS(s32, a3->unk_520);
    }
    anim_decode((u32)a0, (u16 *)p, a2, 0x39);
    p++;
    q = p;
    v = *p * k;
    p++;
    if (v < 0)
        v += 0xFFF;
    *q = (s16)(v >> 12);
    v = *p * k;
    if (v < 0)
        v += 0xFFF;
    *p = (s16)(v >> 12);
}

s32 portrait_decode(u8 *src, u8 *dst)
{
    s32 t;
    u8 *start;
    u8 *m;
    s32 w;
    s32 n;
    s32 i;

    t = *src++;
    start = dst;
    while (t != 0) {
        while (t >= 2) {
            if (t & 1) {
                *dst++ = *src++;
            } else {
                w = *src++;
                w = (w << 8) + *src;
                src++;
                n = w & 0x7FF;
                if (n == 0)
                    n = 0x800;
                m = dst - n;
                n = (w >> 11) & 0x1F;
                if (n == 0)
                    n = 0x20;
                for (i = 0; i < n; i++) {
                    *dst++ = *m++;
                }
            }
            t >>= 1;
        }
        t = *src++;
    }
    return dst - start;
}

/* Returns the pointer to entry idx of a table (count first, word pairs); leaves if the word is misaligned. */
u8 *table_entry_ptr(s32 idx, s32 *tbl)
{
    s32 count;
    s32 w;
    u8 *p;

    count = tbl[0];
    w = tbl[idx * 2 + 1];
    if (count - 1 < idx) {
        return 0;
    }
    p = (u8 *)tbl + ((w >> 2) << 2);
    if ((w & 3) != 0) {
        exit(1);
    }
    return p;
}

s32 s32_ptr_get(s32 *arg0) {
    return *arg0;
}

s32 archive_member_size(s32 n, u8 *base)
{
    return AS(s32, ((ArchiveEntry *)base)[n + 1].addr);
}

/* Copies entry idx of a table (count first, word pairs) to dst, returns the end aligned to 4. */
u32 table_entry_copy(s32 idx, s32 *tbl, s32 *dst)
{
    s32 *tmp;
    s32 count;
    s32 sz;
    s32 sz2;
    s32 rem;
    s32 *src;
    s32 *d;

    count = tbl[0];
    sz = tbl[idx * 2 + 1];
    src = 0;
    if (count - 1 >= idx) {
        tmp = (s32 *)((u8 *)tbl + ((sz >> 2) << 2));
        if ((sz & 3) != 0) {
            exit(1);
        }
        src = tmp;
    }
    sz2 = tbl[idx * 2 + 2];
    if ((sz2 & 3) != 0) {
        exit(1);
    }
    rem = sz2;
    d = dst;
    if (rem >= 16) {
        do {
            d[0] = src[0];
            d[1] = src[1];
            d[2] = src[2];
            d[3] = src[3];
            d += 4;
            src += 4;
            rem -= 16;
        } while (rem >= 16);
    }
    if (rem > 0) {
        do {
            *d = *src;
            src++;
            d++;
            rem -= 4;
        } while (rem > 0);
    }
    return (u32)((sz2 + 3) & ~3);
}

void hit_fx_clear(void);
void fx_replay_rec_enabled_clear(void);
void fx_replay_rd_set(s16);
void fx_scatter_init_maybe(void);
void fx_scatter_rec_enabled_clear(void);
void fx_scatter_rec_rd_set(s16);

typedef struct {
    u8 pad[0x30];
    u16 a;
    u16 b;
    u16 c;
} Rec36;

void replay_playback_init(void)
{
    s32 i;
    s32 v;
    s32 t[2];
    Player *p;
    Rec36 *d;

    i = 0;
    p = players;
    d = (Rec36 *)D_802C3530;
    D_802C33D0[0] = stage_id;
    do {
        d[i].a = AS(u16, p[i].id_costume);
        d[i].b = AS(u16, p[i].table);
        d[i].c = AS(u16, p[i].voice_id);
        i++;
    } while (i < 2);

    if (replay_start_pos >= 0) {
        t[0] = replay_rec_frame - (replay_start_pos >> 1);
        if (t[0] < 0) {
            t[0] += 0x1E00;
        }
        t[0] = t[0] % 120;
        if (t[0] < 0x96) {
            replay_start_pos = (replay_rec_frame - 0x96) * 2;
        }
        if (replay_start_pos < 0) {
            replay_start_pos += 0x1E00;
        }
        replay_start_pos = (replay_rec_frame - 0x14) * 2;
        if (replay_start_pos < 0) {
            replay_start_pos += 0x1E00;
        }
        replay_state[0] = 2;
        pose_blend_hold_maybe[0] = 0x14;
        replay_start_pos = replay_start_pos % 240;
        replay_play_pos = replay_start_pos;
        t[0] = replay_rec_frame - (replay_start_pos >> 1);
        if (t[0] < 0) {
            t[0] += 0x1E00;
        }
        t[0] = t[0] % 120;
        fx_scatter_init_maybe();
        hit_fx_clear();
        fx_scatter_rec_rd_set((s16)t[0]);
        fx_replay_rd_set((s16)t[0]);
    } else {
        replay_state[0] = 5;
        v = replay_rec_frame * 2;
        replay_start_pos = v - 0x140;
        if (replay_start_pos < 0) {
            replay_start_pos = v + 0x1CC0;
        }
        replay_start_pos = replay_start_pos % 0xF0;
    }
    fx_scatter_rec_enabled_clear();
    fx_replay_rec_enabled_clear();
}

void effects_copy_blocks_and_ring(s16 a);
void camera_table_fill(s16 a);
void pick_pair_state_get(void *a);
s32 pick_pair_rot2_get(Player *a, Player *b);
s32 pick_pair_override_flag_get(void);

typedef struct {
    u16 v[3];
} Rec6_6460;

typedef struct {
    Rec6_6460 e[9];
} Row9_6460;

typedef struct {
    u16 a;
    u16 b;
} Rec4_6460;

typedef struct {
    u32 w[12];
} Rec30_6460;

typedef struct {
    Rec30_6460 r[2][120];
} RecSet_6460;

typedef struct {
    u8 pad[0x16800];
    Rec30_6460 r[2][120];
} Big8_6460;

#define IDX (*(u16 *)D_8024356C)

#ifdef PORT_CREDITS_TEXT
/* No replay in the credits: of each match remain the costumes, which choose the last music (champion_screen). */
void replay_slot_save(void)
{
    s32 j;

    if (!((players[0].round_result > 0 && human_players_maybe != 0) ||
          (players[1].round_result > 0 && D_80243566 != 0)))
        return;

    if (replay_start_pos >= 0) {
        D_80243648 = 1;
    } else if (D_80243648 != 0) {
        return;
    }

    for (j = 0; j < 2; j++) {
        ((Row9_6460 *)D_802C3530)[j].e[IDX] = ((Row9_6460 *)D_802C3530)[j].e[8];
    }
}
#else
void replay_slot_save(void)
{
    Player *p;
    u8 *buf;
    u8 *tab;
    Player *pl;
    s32 s0;
    s32 s1;
    s32 j;
    s32 k;
    s32 v;
    u16 idx;
    u16 idx2;
    u16 *d;

    p = players;
    if (!((p->round_result > 0 && human_players_maybe != 0) ||
          (p[1].round_result > 0 && D_80243566 != 0)))
        return;

    if (replay_start_pos >= 0) {
        D_80243648 = 1;
    } else if (D_80243648 != 0) {
        return;
    }

    idx = IDX;
    ((s32 *)D_802C33B0)[idx] = ((s32 *)D_802C33B0)[8];
    if (D_80243664 > 0x78)
        D_80243664 = 0x78;
    ((s32 *)D_802C33E0)[idx] = D_80243664 - 1;
    effects_copy_blocks_and_ring((s16)idx);
    camera_table_fill(*(s16 *)D_8024356C);

    for (j = 0; j < 2; j++) {
        *(Rec6_6460 *)(IDX * 6 + ((j * 0x1B) << 1) + (s32)D_802C3530) = ((Row9_6460 *)D_802C3530)[j].e[8];
    }

    s0 = 0;
    if (D_80243664 >= 0x78)
        s0 = replay_rec_frame;

    s1 = 0;
    buf = char_work;
    for (; s1 < 0x78; s1++) {
        for (j = 0; j < 2; j++) {
            *(Rec30_6460 *)((s1 * 0x30 + j * 0x1680) + ((IDX * 0x2D) << 8) + char_work) = ((Big8_6460 *)char_work)->r[j][s0];
        }
        tab = D_802C35A0;
        *(Rec4_6460 *)((s1 << 2) + ((IDX * 15) << 5) + (s32)tab) = ((Rec4_6460 *)tab)[s0 + 960];
        s0++;
        if (s0 >= 0x78)
            s0 = 0;
        pl = players;
        pick_pair_state_get(D_802C3410 + IDX * 16);
        ((s32 *)D_802C34D0)[IDX] = pick_pair_rot2_get(pl, pl + 1);
        v = pick_pair_override_flag_get();
        idx2 = IDX;
        ((s32 *)D_802C34A0)[idx2] = v;
        d = (u16 *)(D_802C3500 + idx2 * 4);
        d[0] = AS(u16, pl->round_result);
        d[1] = AS(u16, pl[1].round_result);
    }
}
#endif

void camera_replay_init_maybe(Player *, Player *, s32);
void fighter_hands_reset(Player *);
void effects_restore_blocks_and_ring(s32, s32);
void camera_table_refill(s32, s32);
void set_match_camera(Player *, Player *);
void replay_sound_play(void);
void players_blend_reset_all(void);
void replay_sound_unrecord(void);

typedef struct {
    u8 pad[0x14];
    s32 v[3];
    u8 pad2[0x10];
} Rec48;

typedef struct {
    Rec48 r[9][2][120];
} Buf48;

s32 replay_state_step(void)
{
    s32 a1;
    s32 j;
    s32 k;
    s32 t;
    s32 u;
    s32 sp10;
    s32 v;
    s32 j2;
    s32 k2;

    a1 = replay_rec_frame * 2 - 2;
    if (a1 < 0) {
        a1 = 0xEE;
    }
    switch (replay_state[0]) {
    case 2:
        replay_state[0] = 3;
        for (k = 0; k < 2; k++) {
            for (j = 0; j < 3; j++) {
                ((Rec48 *)(D_802DDB80 + k * 0x30 + j * 4))->v[0] = players[k].cur[j];
                players[k].cur[j] =
                    ((Buf48 *)char_work)->r[replay_buffer_maybe[0]][k][replay_play_pos >> 1].v[j];
            }
        }
        camera_replay_init_maybe(players, &players[1], 0);
        fighter_hands_reset(players);
        fighter_hands_reset(&players[1]);
        break;
    case 3:
        replay_state[0] = 1;
        D_8024365C = 0;
        break;
    case 1:
        t = replay_play_pos;
        replay_play_pos = t + 2;
        if (replay_play_pos < 0) {
            replay_play_pos = t + 0x1E02;
        }
        replay_play_pos = replay_play_pos % 240;
        if (replay_play_pos == a1 || D_8024365C != 0) {
            replay_state[0] = 4;
        }
        replay_sound_play();
        break;
#ifndef PORT_CREDITS_TEXT
    case 6:
        if (D_80243668 >= 0) {
            if (D_80243668 < 3) {
                replay_play_pos = replay_play_pos + 2;
                goto added;
            }
        }
        replay_play_pos = replay_play_pos + 1;
    added:
        if (replay_play_pos < 0) {
            replay_play_pos += 0x1E00;
        }
        replay_play_pos = replay_play_pos % 0xF0;
        if (D_80243668 != 3) {
            a1 = replay_rec_frame * 2 - 0xAA;
            if (a1 < 0) {
                a1 = 0x46;
            }
        } else {
            a1 = replay_rec_frame * 2 - 0x2A;
            if (a1 < 0) {
                a1 = 0xC6;
            }
        }
        if (replay_play_pos == a1) {
            D_80243668++;
            if (D_80243668 == 4) {
                D_80243660 = 0;
            } else {
                t = replay_rec_frame;
                u = t - 0x77;
                sp10 = u;
                if (u < 0) {
                    *(volatile s32 *)&sp10 = t + 0x1D89;
                }
                *(volatile s32 *)&sp10 = *(volatile s32 *)&sp10 % 0x78;
                effects_restore_blocks_and_ring(D_8024366C[0], *(s16 *)&sp10);
                camera_table_refill(D_8024366C[0], *(s16 *)&sp10);
                replay_play_pos = (replay_rec_frame - 0x76) * 2;
                if (replay_play_pos < 0) {
                    replay_play_pos += 0x1E00;
                }
                replay_play_pos = replay_play_pos % 240;
                for (k2 = 0; k2 < 2; k2++) {
                    for (j2 = 0; j2 < 3; j2++) {
                        players[k2].cur[j2] =
                            ((Buf48 *)char_work)->r[replay_buffer_maybe[0]][k2][replay_play_pos >> 1].v[j2];
                    }
                }
                round_kind = 3;
                set_match_camera(players, &players[1]);
            }
        }
        replay_sound_play();
        break;
#endif
    case 4:
        replay_state[0] = 5;
        players_blend_reset_all();
        break;
    case 7:
        D_80243664++;
        t = replay_rec_frame;
        replay_rec_frame = t + 1;
        if (replay_rec_frame < 0) {
            replay_rec_frame = t + 0x1E01;
        }
        replay_rec_frame = replay_rec_frame % 120;
        replay_sound_unrecord();
        break;
    case 8:
        break;
    }
    v = replay_state[0];
    if (v == 5 || v == 7 || v == 8) {
        v = 0;
    }
    return v;
}

typedef struct {
    u8 pad[0x14];
    s32 pos[3];
    u8 pad2[0x10];
} PosRec14;

void replay_fighter_pos_sync(Player *p)
{
    s32 f[2];
    s32 pl;
    s32 h;
    s32 i;
    s32 m;
    s32 g;
    s32 k;
    s32 x;
    s32 base;
    s32 b1;
    s32 a;

    pl = p != players;
    m = replay_state[0];
    if (m == 1 || m == 3 || m == 6) {
        h = *(volatile s32 *)&replay_play_pos >> 1;
        x = h + 1;
        f[0] = x;
        if (x < 0)
            f[0] = h + 0x1E01;
        f[0] = f[0] % 120;
        g = replay_play_pos;
        k = replay_buffer_maybe[0];
        for (i = 0; i < 3; i++) {
            b1 = (s32)char_work;
            if (g & 1) {
                p->cur[i] = (((PosRec14 *)(((g >> 1) * 48 + i * 4) + ((pl * 0x2D) << 7) + ((k * 0x2D) << 8) + b1))->pos[0]
                           + ((PosRec14 *)((f[0] * 48 + i * 4) + ((pl * 0x2D) << 7) + ((k * 0x2D) << 8) + b1))->pos[0]) / 2;
            } else {
                p->cur[i] = ((PosRec14 *)(((g >> 1) * 48 + i * 4) + ((pl * 0x2D) << 7) + ((k * 0x2D) << 8) + b1))->pos[0];
            }
        }
    } else if (m == 4) {
        for (i = 0; i < 3; i++)
            p->cur[i] = ((PosRec14 *)(pl * 48 + i * 4 + (s32)D_802DDB80))->pos[0];
    }
    if (replay_state[0] == 7) {
        for (i = 0; i < 3; i++) {
            base = (s32)char_work;
            a = (replay_rec_frame * 48 + i * 4) + ((pl * 0x2D) << 7) + base;
            ((PosRec14 *)a)[1920].pos[0] = p->cur[i];
        }
    }
}

typedef struct {
    u8 pad[0x20];
    u16 x;
    u16 y;
    u16 z;
    u8 pad2[0xA];
} Rec_80106ED4;

typedef struct {
    u8 pad[0x16800];
    Rec_80106ED4 r[2][120];
} Buf_80106ED4;

void replay_fighter_rot_sync(Player *p, u16 *v)
{
    s32 k;
    Rec_80106ED4 *s;
    u8 *b;

    k = (s32)p != (s32)players;
    if (replay_state[0] == 3) {
        ((Rec_80106ED4 *)D_802DDB80)[k].x = v[0];
        ((Rec_80106ED4 *)D_802DDB80)[k].y = v[1];
        ((Rec_80106ED4 *)D_802DDB80)[k].z = v[2];
    }
    if (replay_state[0] == 1 || replay_state[0] == 3 || replay_state[0] == 6) {
        b = char_work; s = (Rec_80106ED4 *)&b[(replay_play_pos >> 1) * 0x30 + k * 0x1680 + replay_buffer_maybe[0] * 0x2D00];
        v[0] = s->x;
        v[1] = s->y;
        v[2] = s->z;
    } else if (replay_state[0] == 4) {
        v[0] = ((Rec_80106ED4 *)D_802DDB80)[k].x;
        v[1] = ((Rec_80106ED4 *)D_802DDB80)[k].y;
        v[2] = ((Rec_80106ED4 *)D_802DDB80)[k].z;
    }
    if (replay_state[0] == 7) {
        ((Buf_80106ED4 *)char_work)->r[k][replay_rec_frame].x = v[0];
        ((Buf_80106ED4 *)char_work)->r[k][replay_rec_frame].y = v[1];
        ((Buf_80106ED4 *)char_work)->r[k][replay_rec_frame].z = v[2];
    }
}

typedef struct {
    u32 a;
    u32 b;
    u32 c;
    u8 d;
    u8 e;
    u8 f;
    u8 g;
    u8 h;
    u8 i;
    u8 pad[0x1A];
    u16 j;
    u8 pad2[2];
} FrameRec;

typedef struct {
    u8 pad[0x16800];
    FrameRec r[2][120];
} FrameBuf;

void replay_fighter_state_rec(Player *p)
{
    s32 k;

    k = (s32)p != (s32)players;
    if (replay_state[0] == 7) {
#ifdef PORT_PS1
        ((FrameBuf *)char_work)->r[k][replay_rec_frame].a = moves_ps1_pack_ptr(p->move);
        ((FrameBuf *)char_work)->r[k][replay_rec_frame].b = moves_ps1_pack_ptr(p->unk_1A54);
        ((FrameBuf *)char_work)->r[k][replay_rec_frame].c = moves_ps1_pack_ptr(p->unk_1A58);
#else
        ((FrameBuf *)char_work)->r[k][replay_rec_frame].a = (u32)p->move;
        ((FrameBuf *)char_work)->r[k][replay_rec_frame].b = (u32)p->unk_1A54;
        ((FrameBuf *)char_work)->r[k][replay_rec_frame].c = (u32)p->unk_1A58;
#endif
        ((FrameBuf *)char_work)->r[k][replay_rec_frame].d = p->unk_1A5C;
        ((FrameBuf *)char_work)->r[k][replay_rec_frame].e = p->unk_1A5D;
        ((FrameBuf *)char_work)->r[k][replay_rec_frame].f = (u8)p->anim_frame;
        ((FrameBuf *)char_work)->r[k][replay_rec_frame].g = (u8)p->unk_1A44;
        ((FrameBuf *)char_work)->r[k][replay_rec_frame].h = (u8)p->unk_17A8;
        ((FrameBuf *)char_work)->r[k][replay_rec_frame].i = (u8)p->unk_17AC;
        ((FrameBuf *)char_work)->r[k][replay_rec_frame].j = AS(u16, p->table);
    }
}

void move_ptrs_fill(Player *p);

typedef struct {
    u32 a;
    u32 b;
    u32 c;
    u8 d;
    u8 e;
    u8 f;
    u8 g;
    u8 h;
    u8 i;
    u8 pad[0x1A];
    u16 j;
    u8 pad2[2];
} SaveRec;

void replay_fighter_state_sync(Player *p)
{
    s32 k;
    s32 v;
    SaveRec *s;

    k = (s32)p != (s32)players;

    if (replay_state[0] == 3) {
        ((SaveRec *)D_802DDB80)[k].a = (u32)p->move;
        ((SaveRec *)D_802DDB80)[k].b = (u32)p->unk_1A54;
        ((SaveRec *)D_802DDB80)[k].c = (u32)p->unk_1A58;
        ((SaveRec *)D_802DDB80)[k].d = p->unk_1A5C;
        ((SaveRec *)D_802DDB80)[k].e = p->unk_1A5D;
        ((SaveRec *)D_802DDB80)[k].f = (u8)p->anim_frame;
        ((SaveRec *)D_802DDB80)[k].g = (u8)p->unk_1A44;
        ((SaveRec *)D_802DDB80)[k].h = (u8)p->unk_17A8;
        ((SaveRec *)D_802DDB80)[k].i = (u8)p->unk_17AC;
        ((SaveRec *)D_802DDB80)[k].j = AS(u16, p->table);
    }

    v = replay_state[0];
    if (v == 1 || v == 3 || v == 6) {
        s = (SaveRec *)&char_work[(replay_play_pos >> 1) * 0x30 + k * 0x1680
                        + replay_buffer_maybe[0] * 0x2D00];
#ifdef PORT_PS1
        if (p->table != AS(s16, s->j)) {
            AS(u16, p->table) = s->j;
            move_ptrs_fill(p);
        }
        p->move = (Move *)(p->pose_move = (Move *)moves_ps1_unpack_ptr(s->a));
        p->unk_1A54 = (Move *)moves_ps1_unpack_ptr(s->b);
        p->unk_1A58 = (Move *)moves_ps1_unpack_ptr(s->c);
#else
        p->move = (Move *)(p->pose_move = (Move *)s->a);
        p->unk_1A54 = (Move *)s->b;
        p->unk_1A58 = (Move *)s->c;
#endif
        p->unk_1A5C = s->d;
        s = (SaveRec *)&char_work[(replay_play_pos >> 1) * 0x30 + k * 0x1680
                        + replay_buffer_maybe[0] * 0x2D00];
        p->unk_1A5D = s->e;
        s = (SaveRec *)&char_work[(replay_play_pos >> 1) * 0x30 + k * 0x1680
                        + replay_buffer_maybe[0] * 0x2D00];
        p->anim_frame = s->f;
        AS(u32, p->unk_1A44) = s->g;
        AS(u32, p->unk_17A8) = s->h;
        AS(u32, p->unk_17AC) = s->i;
#ifndef PORT_PS1
        if (p->table != AS(s16, s->j)) {
            AS(u16, p->table) = s->j;
            move_ptrs_fill(p);
        }
#endif
    } else if (v == 4) {
        p->move = (Move *)(p->pose_move = (Move *)((SaveRec *)D_802DDB80)[k].a);
        p->unk_1A54 = (Move *)((SaveRec *)D_802DDB80)[k].b;
        p->unk_1A58 = (Move *)((SaveRec *)D_802DDB80)[k].c;
        p->unk_1A5C = ((SaveRec *)D_802DDB80)[k].d;
        p->unk_1A5D = ((SaveRec *)D_802DDB80)[k].e;
        p->anim_frame = ((SaveRec *)D_802DDB80)[k].f;
        AS(u32, p->unk_1A44) = ((SaveRec *)D_802DDB80)[k].g;
        AS(u32, p->unk_17A8) = ((SaveRec *)D_802DDB80)[k].h;
        AS(u32, p->unk_17AC) = ((SaveRec *)D_802DDB80)[k].i;
        AS(u16, p->table) = ((SaveRec *)D_802DDB80)[k].j;
    }
}

typedef struct {
    u8 pad[0x26];
    s16 v;
    u8 pad2[0x08];
} Rec30;

typedef struct {
    Rec30 r[9][2][120];
} FrameBuf30;

s32 replay_fighter_part1_sync(Player *p, s32 a1)
{
    s32 r;
    s32 k;

    r = a1;
    k = p != players;
    if (replay_state[0] == 3) {
        ((Rec30 *)D_802DDB80)[k].v = r;
    }
    if (replay_state[0] == 1 || replay_state[0] == 3 || replay_state[0] == 6) {
        r = ((FrameBuf30 *)char_work)->r[replay_buffer_maybe[0]][k][replay_play_pos >> 1].v;
    } else if (replay_state[0] == 4) {
        r = ((Rec30 *)D_802DDB80)[k].v;
    } else if (replay_state[0] == 7) {
        ((FrameBuf30 *)char_work)->r[8][k][replay_rec_frame].v = r;
    }
    return r;
}

typedef struct {
    u8 pad[0x28];
    u8 v[8];
} Rec30b;

typedef struct {
    Rec30b r[9][2][120];
} FrameBuf30b;

s32 replay_fighter_hand_sync(Player *p, s32 a1, s32 i)
{
    s32 r;
    s32 k;

    r = a1;
    k = p != players;
    if (replay_state[0] == 3) {
        ((Rec30b *)D_802DDB80)->v[i + k * 0x30] = r;
    }
    if (replay_state[0] == 1 || replay_state[0] == 3 || replay_state[0] == 6) {
        r = ((FrameBuf30b *)char_work)->r[replay_buffer_maybe[0]][k][replay_play_pos >> 1].v[i];
    } else if (replay_state[0] == 4) {
        r = ((Rec30b *)D_802DDB80)->v[i + k * 0x30];
    } else if (replay_state[0] == 7) {
        ((FrameBuf30b *)char_work)->r[8][k][replay_rec_frame].v[i] = r;
    }
    return r;
}

typedef struct {
    u8 pad[0x2B];
    u8 v;
    u8 pad2[4];
} Rec30b2B;

typedef struct {
    u8 pad[0x16800];
    Rec30b2B r[2][120];
} RecBuf2B;

s32 replay_fighter_extra_gauge_sync(Player *p, s32 a1)
{
    s32 idx;

    idx = p != players;
    if (replay_state[0] == 3) {
        ((Rec30b2B *)D_802DDB80)[idx].v = a1 / 2;
    }
    if (replay_state[0] == 1 || replay_state[0] == 3 || replay_state[0] == 6) {
        a1 = char_work[(replay_play_pos >> 1) * 0x30 + idx * 0x1680 + replay_buffer_maybe[0] * 0x2D00 + 0x2B] * 2;
    } else if (replay_state[0] == 4) {
        a1 = ((Rec30b2B *)D_802DDB80)[idx].v * 2;
    } else if (replay_state[0] == 7) {
        ((RecBuf2B *)char_work)->r[idx][replay_rec_frame].v = a1 / 2;
    }
    return a1;
}

typedef struct {
    u8 pad[0x2A];
    u8 v;
    u8 pad2[5];
} Rec30b2A;

typedef struct {
    u8 pad[0x16800];
    Rec30b2A r[2][120];
} RecBuf2A;

s32 replay_fighter_active_sync_maybe(s32 a0, s32 a1)
{
    s32 c;
    s32 r;

    r = a1;
    c = a0 != (s32)players;
    if (replay_state[0] == 3)
        D_802DDB80[c * 0x30 + 0x2A] = r;
    if (replay_state[0] == 1 || replay_state[0] == 3 || replay_state[0] == 6) {
        r = char_work[(replay_play_pos >> 1) * 0x30 + c * 0x1680 + replay_buffer_maybe[0] * 0x2D00 + 0x2A];
    } else if (replay_state[0] == 4) {
        r = D_802DDB80[c * 0x30 + 0x2A];
    } else if (replay_state[0] == 7) {
        ((RecBuf2A *)char_work)->r[c][replay_rec_frame].v = r;
    }
    return r;
}

void sound_key_play_rec(u16 a);
void sound_event_replay(u8 a, s16 b, u16 c);
void sfx_play_rec(u8 a, u16 b);

typedef struct {
    u8 kind;
    u8 who;
    u16 val;
} SeqRec;

typedef struct {
    u8 pad[0x1C];
    s16 v;
    u8 pad2[0x1A60 - 0x1E];
} PlayerX;

void replay_sound_play(void)
{
    SeqRec *p;
    u8 t;
    u8 n;

    s32 o;
    u8 *b;
    if (!(replay_play_pos & 1)) {
        o = replay_play_pos >> 1;
        b = D_802C35A0;
        p = (SeqRec *)(b + (o * 4 + replay_buffer_maybe[0] * 0x1E0));
        t = p->kind;
        if (t == 1) {
            sound_key_play_rec(p->val);
        } else if (t == 2) {
            if (replay_state[0] != 6) {
                n = p->who;
                sound_event_replay(n, ((PlayerX *)players)[n].v, p->val);
            }
        } else if (t == 3) {
            sfx_play_rec(p->who, p->val);
        }
    }
}

void draw_lock_set(s32 a);
void fighter_model_id_set(Player *p);
void shadow_matrix_init(s32 a);
void fighter_load(s32 a);
void fighters_move_ptrs_fill(Player *a, Player *b);
void hit_fx_round_init(Player *a, Player *b);
void effects_restore_blocks_and_ring(s32, s32);
void camera_table_refill(s32, s32);
void stage_light_record_apply(s32 arg0);
void stage_load(s32 a);
void stage_post_load_init(void);
void effects_slot_pick(s16 a);
void round_start(void);
void fighter_blend_reset_hold20(Player *p);
void check_special_character_pick(Player *p);
void pick_pair_rot2_set(Player *a, Player *b, s32 c);
void pick_pair_state(Player *a, Player *b);
void pick_pair_override_flag_set(s32 a);
void set_match_camera(Player *a, Player *b);

typedef struct {
    u8 pad[0x14];
    s32 v[3];
    u8 pad2[0x10];
} Rec30_7ADC;

typedef struct {
    Rec30_7ADC r[2][120];
} RecBuf_7ADC;

extern Rec30_7ADC T4680[][2][120] ALIAS("char_work");

typedef struct {
    s32 w[4];
} Q16_7ADC;

#ifndef PORT_CREDITS_TEXT
s32 replay_slot_load(s32 arg0, s32 *arg1)
{
    s32 sp10[2];
    s32 i;
    s32 k;
    s32 t;
    s32 f;
    u16 v;
    u16 *q;
    u16 *w;
    Player *p;

    v = *(u16 *)(D_802C33B0 + arg0 * 4);
    stage_id = v;
    if (v == 0x17) {
        return 0;
    }
    D_80243648 = 0;
    *(s32 *)D_8024366C = arg0;
    draw_lock_set(1);

    for (i = 0; i < 2; i++) {
        p = &players[i];
        q = (u16 *)(D_802C3530 + (arg0 * 6 + i * 0x36));
        p->character = q[0] >> 3;
        AS(u16, p->id_costume) = q[0];
        AS(u16, p->voice_id) = q[2];
        p->table = q[1];
        fighter_model_id_set(p);
    }

    shadow_matrix_init(stage_id);
    fighter_load(0);
    fighter_load(1);
    fighters_move_ptrs_fill(&players[0], &players[1]);
#ifdef PORT_PS1
    if (D_80243580[0] == 1) {           /* behind the banner of the end credits: no more than that */
        draw_lock_set(0);
        return 1;
    }
#endif

    replay_rec_frame = *(s32 *)(D_802C33E0 + arg0 * 4) - 1;
    *arg1 = replay_rec_frame;
    hit_fx_round_init(&players[0], &players[1]);

    t = replay_rec_frame;
    sp10[0] = t - 0x77;
    if (sp10[0] < 0)
        sp10[0] = t + 0x1D89;
    sp10[0] = sp10[0] % 0x78;
    effects_restore_blocks_and_ring((s16)arg0, *(s16 *)sp10);
    camera_table_refill((s16)arg0, *(s16 *)sp10);
    stage_light_record_apply(stage_id);
    stage_load(stage_id);
    stage_post_load_init();
    effects_slot_pick((s16)stage_id);
    round_start();

    replay_play_pos = (replay_rec_frame - 0x76) * 2;
    if (replay_play_pos < 0)
        replay_play_pos += 0x1E00;

    {
        Player *p0 = &players[0];
    f = replay_play_pos;
    i = 0;
    w = (u16 *)(D_802C3500 + arg0 * 4);
    AS(u16, players[0].round_result) = *w++;
    replay_buffer_maybe[0] = arg0;
    replay_state[0] = 6;
    AS(u16, players[1].round_result) = *w;
    D_80243660 = 1;
    f = f % 240;
    replay_play_pos = f;
    fighter_blend_reset_hold20(p0);
    }
    fighter_blend_reset_hold20(&players[1]);
    for (; i < 2; i++) {
        for (k = 0; k < 3; k++) {
            players[i].cur[k] =
                T4680[replay_buffer_maybe[0]][i][replay_play_pos >> 1].v[k];
        }
    }

    check_special_character_pick(&players[0]);
    check_special_character_pick(&players[1]);

    *(Q16_7ADC *)((u8 *)&players[0] + 0x378) = ((Q16_7ADC *)D_802C3410)[arg0];
    *(Q16_7ADC *)((u8 *)&players[1] + 0x378) = ((Q16_7ADC *)D_802C3410)[arg0];

    f = *(s32 *)(D_802C34D0 + arg0 * 4);
    pick_pair_rot2_set(&players[0], &players[1], f);
    pick_pair_state(&players[0], &players[1]);
    pick_pair_override_flag_set(*(s32 *)(D_802C34A0 + arg0 * 4));
    set_match_camera(&players[0], &players[1]);

    round_kind = 3;
    D_80243668 = 0;
    draw_lock_set(0);
    return 1;
}
#endif

void replay_mode_set(s32 a0)
{
    s32 i;
    s32 *p;
    s32 v;

    switch (a0) {
    case 0:
        v = 0x17;
        i = 8;
        p = (s32 *)D_802C33B0;
        p += 8;
        do {
            *p = v;
            i--;
            p--;
        } while (i >= 0);
        return;
    case 1:
        D_80243648 = 0;
        return;
    case 2:
        replay_state[0] = 7;
        replay_start_pos = -2;
        replay_rec_frame = 0;
        replay_play_pos = 0;
        replay_sound_count = 0;
        replay_buffer_maybe[0] = 8;
        D_8024365C = 0;
        D_80243664 = 0;
        return;
    }
}

void replay_start_frame_set(Player *p)
{
    s32 t;

    t = (replay_rec_frame - p->anim_frame - 0x1E) * 2;
    replay_start_pos = t;
    if (t < 0)
        replay_start_pos = t + 0x1E00;
    replay_start_pos = replay_start_pos % 0xF0;
}

typedef struct {
    u8 pad[0xF00];
    u8 f;
} Rec0F00;

void replay_sound_unrecord(void)
{
    s32 sp0;
    s32 *q;
    s32 t;
    s32 a;

    q = &sp0;
    if (replay_sound_count > 0)
        replay_sound_count--;
    t = replay_rec_frame + replay_sound_count;
    sp0 = t;
    if (t < 0)
        sp0 = t + 0x1E00;
    a = *q;
    a = a % 120;
    *q = a;
    ((Rec0F00 *)(D_802C35A0 + a * 4))->f = 0;
}

s32 replay_idle_test(void)
{
    return D_80243660 == 0;
}

void replay_off_set_maybe(void)
{
    replay_state[0] = 8;
}

s32 replay_off_test_maybe(void)
{
    return replay_state[0] == 8;
}

s32 replay_end_test(void)
{
    return replay_state[0] == 5;
}

void replay_stop_request(void) {
    D_8024365C = 1;
}

typedef struct {
    u8 a;
    u8 b;
    u16 c;
} Rec4;

typedef struct {
    u8 pad[0xF00];
    Rec4 r[120];
} Rec4Buf;

void replay_sound_record(u8 arg0, u8 arg1, u16 arg2)
{
    s32 sp0;
    s32 t;
    s32 n;

    if (replay_state[0] == 7) {
        t = replay_rec_frame + replay_sound_count;
        sp0 = t;
        if (t < 0)
            sp0 = t + 0x1E00;
        n = *(volatile s32 *)&sp0;
        n = n % 120;
        *(volatile s32 *)&replay_sound_count = *(volatile s32 *)&replay_sound_count + 1;
        sp0 = n;
        ((Rec4Buf *)D_802C35A0)->r[n].a = arg0;
        ((Rec4Buf *)D_802C35A0)->r[*(volatile s32 *)&sp0].b = arg1;
        ((Rec4Buf *)D_802C35A0)->r[*(volatile s32 *)&sp0].c = arg2;
    }
}

s32 replay_step_get(void)
{
    return (replay_play_pos ^ 1) & 1;
}

u16 replay_slot_costume_get(s32 a0, s32 a1)
{
    u16 *t = (u16 *)D_802C3530;
    s32 c = a1 * 3;
    return t[a0 * 27 + c];
}

extern s32 D_80243668;

void replay_pass_count_clear(void)
{
    D_80243668 = 0;
}

void replay_record_set(void)
{
    replay_state[0] = 7;
}

void replay_end_set(void)
{
    replay_state[0] = 5;
}

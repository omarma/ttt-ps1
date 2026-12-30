/* Arcade program, 8012D31C to 8012D974: play statistics of the characters. */
#include "common.h"

s32 eep_record0_load(void);
void eep_record0_save_set(void);

void credit_block_init(void)
{
    s32 i;
    s32 j;
    s32 k;
    u16 *w;
    CreditRec *r;
    u8 *f;
    Credits *b;

    k = 4;
    f = (u8 *)&D_802FE3B0 + k;
    do { f[0x134] = 0; f--; } while (--k >= 0);
    b = &D_802FE3B0;
    k = 1;
    b->flag[0] = k;
    if (eep_record0_load() != 0) {
        w = (u16 *)D_802FE3B0.w;
        w[1] = 0;
        w[0] = 0;
        w[2] = 0;
        w[4] = 0;
        w[3] = 0;
        w[6] = 0;
        w[5] = 0;
        w[7] = 0;
        for (j = 0; j < 5; j++) {
            D_802FE3B0.cnt[j] = 0;
            D_802FE3B0.flag[j] = 0;
        }
        D_80243890 = 0;
        D_802FE3B0.flag[0] = 1;
        r = D_802FE3B0.rec;
        i = 0;
        do {
            i++;
            r->a = 0;
            r->b = 0;
            r->c = 0;
            r->d = 0;
            r++;
        } while (i < 34);
        eep_record0_save_set();
    }
}

/* Counters of the credit block: +1 where the flag is set. */
void credit_count_tick(void)
{
    s32 i;
    s32 *p;
    for (i = 0, p = D_802FE3B0.cnt; i < 5; i++, p++) {
        if (D_802FE3B0.flag[i])
            (*p)++;
    }
}

void credit_flags_solo_set_maybe(void)
{
    s32 one = 1;
    D_802FE3B0.flag[1] = one;
    D_802FE3B0.flag[2] = one;
    D_802FE3B0.flag[4] = 0;
    D_8024389C[0] = 0;
}

void credit_flags_vs_set(void)
{
    s32 v = 1;
    D_802FE3B0.flag[2] = 0;
    D_802FE3B0.flag[4] = v;
    D_8024389C[0] = v;
}

void credit_flags_clear(void)
{
    u8 *b = (u8 *)&D_802FE3B0;
    b[0x135] = 0;
    b[0x136] = 0;
    b[0x137] = 0;
    b[0x138] = 0;
}

void credit_flags_join_set(void)
{
    s32 one = 1;
    D_802FE3B0.flag[3] = one;
    D_802FE3B0.flag[2] = 0;
    D_802FE3B0.flag[4] = 0;
}

void credit_flags_join_end(void)
{
    s32 i = 4;
    if (D_8024389C[0] == 0)
        i = 2;
    if (i < 5)
        D_802FE3B0.flag[i] = 1;
    D_802FE3B0.flag[3] = 0;
}

void credit_flag_set(s32 arg0, u8 arg1) {
    if (arg0 < 5) {
        D_802FE3B0.flag[arg0] = arg1;
    }
}

#ifdef PORT_PS1
/* One more in field k of record n. The guests have no record. */
static void credit_rec_inc(s32 n, s32 k)
{
    u16 *q = (u16 *)D_802FE3D4 + n * 4 + k;

    if ((u32)n < 34u && *q != 0xFFFF && port_rules.records)
        ++*q;
}

void credit_rec_a_inc(s32 n)
{
    credit_rec_inc(n, 0);
    D_802430D0[0]++;
}

void credit_rec_win_loss_inc(s32 a, s32 b)
{
    credit_rec_inc(a, 1);
    credit_rec_inc(b, 2);
    D_802430D2++;
}

void credit_rec_pair_d_inc(s32 n, s32 m)
{
    credit_rec_inc(n, 3);
    credit_rec_inc(m, 3);
    D_802430D2++;
}
#else
/* One more on record n (saturated at FFFF), and on the counter D_802430D0. */
void credit_rec_a_inc(s32 n)
{
    CreditRec *r = &D_802FE3D4[n % 34];
    s32 v = r->a;
    v++;
    if (v > 0xFFFF)
        v = 0xFFFF;
    r->a = v;
    D_802430D0[0]++;
}

void credit_rec_win_loss_inc(s32 a, s32 b)
{
    CreditRec *r;
    u16 *q;
    s32 v;
    s32 w;

    r = (CreditRec *)D_802FE3D6 + a % 34;
    v = r->a;
    v++;
    if (v > 0xFFFF)
        v = 0xFFFF;
    r->a = v;
    b = b % 34;
    q = (u16 *)(b * 8 + (D_802FE3D6 + 2));
    w = *q;
    w++;
    if (w > 0xFFFF)
        w = 0xFFFF;
    *q = w;
    D_802430D2++;
}

void credit_rec_pair_d_inc(s32 n, s32 m)
{
    u16 *r;
    s32 v;

    n = n % 34;
    r = (u16 *)(D_802FE3DA + n * 8);
    v = *r;
    v++;
    if (v > 0xFFFF)
        v = 0xFFFF;
    *r = v;
    m = m % 34;
    r = (u16 *)(D_802FE3DA + m * 8);
    v = *r;
    v++;
    if (v > 0xFFFF)
        v = 0xFFFF;
    *r = v;
    D_802430D2++;
}
#endif

void credit_word_add(s32 n, s32 add)
{
    ((Credits *)((u16 *)&D_802FE3B0 + n))->w[0].x += add;
}

void credit_pair1_x_inc(void)
{
    D_802FE3B0.w[1].x += 1;
}

s32 credit_free_play_get(void);

void credit_game_kind_count_inc(s32 arg0)
{
    u16 *p = D_802FE3C4;

    switch (arg0) {
    case 0:
        p[3]++;
        break;
    case 1:
        p[4]++;
        break;
    case 2:
        p[5]++;
        break;
    case 3:
        p[6]++;
        break;
    }
    if (credit_free_play_get() != 0)
        p[7]++;
}

s32 char_stat_games_sum(s32 n)
{
    n = n % 34;
    return D_802FE3B0.rec[n].a + D_802FE3B0.rec[n].c + D_802FE3B0.rec[n].d;
}

void text_printf();

void copyright_status_line_draw(s32 arg0, s32 arg1)
{
    s32 s1 = 0x20;
    s32 s0;

    if (D_80243590 != 0)
        s1 = 0x3A;
    if (D_802434A8[0] != 0)
        s0 = 0x2E;
    else
        s0 = 0x45;
    text_printf(D_802430D4, arg0, arg1);
    text_printf(D_8001EE14, 6, D_8024356E, D_80243592[0], D_8024351C, s1, D_802430D0[0], D_802430D2, s0);
}

void scene_substate_clear(void)
{
    D_80243580[0] = 0;
}

void credit_recs_clear(void)
{
    s32 i;
    s16 *a;
    volatile s16 *v;

    a = (s16 *)D_802FE3D4;
    i = 0;
    v = (volatile s16 *)((u8 *)D_802FE3D4 + 6);
    do {
        i++;
        *a = 0;
        v[-2] = 0;
        v[-1] = 0;
        v[0] = 0;
        v += 4;
        a += 4;
    } while (i < 0x22);
}

/* Arcade program, 80125188 to 80125B74: sound commands, coin and credit counters. */
#include "common.h"

/* When D_80243516 is set or D_80243522 is clear, start the seven indirect channels 0x100..0x106 (slots 0x14..0x1A =
   0x4100+k) with sample 0x105 in registers 0x10..0x16 */
void sound_channels_arm(void)
{
    if (D_80243516[0] != 0 || D_80243522[0] == 0) {
        *(volatile u16 *)H8_RAM(0x0128) = 0x4100;
        *(volatile u16 *)H8_RAM(0x0220) = 0x105;
    }
    if (D_80243516[0] != 0 || D_80243522[0] == 0) {
        *(volatile u16 *)H8_RAM(0x012A) = 0x4101;
        *(volatile u16 *)H8_RAM(0x0222) = 0x105;
    }
    if (D_80243516[0] != 0 || D_80243522[0] == 0) {
        *(volatile u16 *)H8_RAM(0x012C) = 0x4102;
        *(volatile u16 *)H8_RAM(0x0224) = 0x105;
    }
    if (D_80243516[0] != 0 || D_80243522[0] == 0) {
        *(volatile u16 *)H8_RAM(0x012E) = 0x4103;
        *(volatile u16 *)H8_RAM(0x0226) = 0x105;
    }
    if (D_80243516[0] != 0 || D_80243522[0] == 0) {
        *(volatile u16 *)H8_RAM(0x0130) = 0x4104;
        *(volatile u16 *)H8_RAM(0x0228) = 0x105;
    }
    if (D_80243516[0] != 0 || D_80243522[0] == 0) {
        *(volatile u16 *)H8_RAM(0x0132) = 0x4105;
        *(volatile u16 *)H8_RAM(0x022A) = 0x105;
    }
    if (D_80243516[0] != 0 || D_80243522[0] == 0) {
        *(volatile u16 *)H8_RAM(0x0134) = 0x4106;
        *(volatile u16 *)H8_RAM(0x022C) = 0x105;
    }
}

void sound_slot_play_dup(s32 arg0, s32 arg1) {
    if ((*D_80243516 != 0) || (*D_80243522 == 0)) {
        *(volatile u16 *)(H8_RAM(0x0100) + (arg1 * 2)) = (s16) (arg0 | 0x4000);
    }
}

void sound_slot_play(s32 arg0, s32 arg1) {
    if ((*D_80243516 != 0) || (*D_80243522 == 0)) {
        *(volatile u16 *)(H8_RAM(0x0100) + (arg1 * 2)) = (s16) (arg0 | 0x4000);
    }
}

void sound_slot_stop(s32 arg0, s32 arg1) {
    if ((*D_80243516 != 0) || (*D_80243522 == 0)) {
        *(volatile u16 *)(H8_RAM(0x0100) + (arg1 * 2)) = (s16) (arg0 | 0x2000);
    }
}

void sound_slot_play_reg(s32 a0, s32 a1, s32 a2, s32 a3)
{
    s32 t0;

    t0 = a0;
    if (D_80243516[0] != 0) {
        goto body;
    }
    if (D_80243522[0] != 0) {
        goto end;
    }
body:
    *(volatile u16 *)(a1 * 2 + H8_RAM(0x0100)) = t0 | 0x4000;
    *(volatile u16 *)(a2 * 2 + H8_RAM(0x0200)) = a3;
end:
    ;
}

void sound_slot_play_reg_dup(s32 a0, s32 a1, s32 a2, s32 a3)
{
    s32 t0;

    t0 = a0;
    if (D_80243516[0] != 0) {
        goto body;
    }
    if (D_80243522[0] != 0) {
        goto end;
    }
body:
    *(volatile u16 *)(a1 * 2 + H8_RAM(0x0100)) = t0 | 0x4000;
    *(volatile u16 *)(a2 * 2 + H8_RAM(0x0200)) = a3;
end:
    ;
}

void sound_coin_play(void)
{
    *(volatile u16 *)H8_RAM(0x013E) = 0x4111;
}

void sound_start_play(void)
{
    if (D_80243516[0] == 0 && D_80243522[0] != 0) {
    } else {
        *(volatile u16 *)H8_RAM(0x0208) = 0x30;
    }
    *(volatile u16 *)H8_RAM(0x012E) = 0x4103;
    *(volatile u16 *)H8_RAM(0x0226) = 0x304;
}

void sound_stop_all(s32 arg0)
{
    u8 *var_a1;
    s32 var_v1;

    var_a1 = (u8 *)H8_RAM(0x0100);
    var_v1 = 0;
    do {
        if ((arg0 == 0) || (var_v1 != 0x1F)) {
            *(s16 *)var_a1 = 0;
            var_a1 += 2;
        }
        var_v1 += 1;
    } while (var_v1 < 0x20);
    *(volatile u16 *)H8_RAM(0x0200) = 0;
}

void sound_slot_stop_reg_set(s32 arg0, s32 arg1, s32 arg2, s16 arg3) {
    if ((*D_80243516 != 0) || (*D_80243522 == 0)) {
        *(volatile u16 *)(H8_RAM(0x0100) + (arg1 * 2)) = (s16) (arg0 & 0xFFF);
        *(volatile u16 *)(H8_RAM(0x0200) + (arg2 * 2)) = arg3;
    }
}

void sound_slot0_stop(void)
{
    *(volatile u16 *)H8_RAM(0x0100) = 0xfff;
}

void sound_slot_release(s32 arg0) {
    u32 base;
    s32 temp_a0;

    base = H8_RAM(0x0100);
    temp_a0 = arg0 * 2;
    *(volatile u16 *)(temp_a0 + base) = (u16) (*(volatile u16 *)(temp_a0 + base) & 0x7FFF);
}

void sound_reg_set(s32 arg0, s16 arg1) {
    if ((*D_80243516 != 0) || (*D_80243522 == 0)) {
        *(volatile u16 *)(H8_RAM(0x0200) + (arg0 * 2)) = arg1;
    }
}

s32 sound_is_playing(s32 a0)
{
    s32 v;

    v = *(volatile u16 *)(a0 * 2 + H8_RAM(0x0100));
    v = v & 0x8000;
    return v != 0;
}

void credit_pair1_x_inc(void);
void credit_word_add(s32 n, s32 add);
void sound_coin_play(void);

typedef struct { u16 v; } Half_801256B0;

/* Reads the coin and credit counters of the I/O board: sends the amounts spent that wait, records the counters that
   changed, flags them in D_802434EC (with a sound), then adds up the counters of both chutes */
void snd_poll_hw_ports(void)
{
    s32 i;
    u32 val_a;
    u32 val_b;
    s32 flags;
    volatile u16 *port;
    volatile u16 *ack;
    u16 *src;
    u16 *dst;

    D_802434EC = 0;
    /* service credits: counters 0x1F083200.., amounts spent 0x1F083240.. */
    port = (volatile u16 *)H8_RAM(0x3200);
    ack = (volatile u16 *)H8_RAM(0x3240);
    for (i = 0; i < 2; i++, port++, ack++) {
        if (*ack == 0) {
            if (*(u16 *)((u8 *)D_80243848 + (i << 1)) != 0) {
                /* amount spent: send it and clear it */
                *ack = *(u16 *)((u8 *)D_80243848 + (i << 1));
                *(u16 *)((u8 *)D_80243848 + (i << 1)) = 0;
            } else {
                val_a = *port;
                if (val_a != *(u16 *)((u8 *)&D_80243840 + (i << 1))) {
                    ((Half_801256B0 *)((u8 *)&D_80243840 + (i << 1)))->v = val_a;
                    flags = D_802434EC | 0x8000;
                    D_802434EC = flags | (1 << (i + 16));
                    credit_pair1_x_inc();
                }
            }
        }
    }
    /* coins: counters 0x1F083900.., amounts spent 0x1F083940.. */
    port = (volatile u16 *)H8_RAM(0x3900);
    ack = (volatile u16 *)H8_RAM(0x3940);
    for (i = 0; i < 2; i++, port++, ack++) {
        if (*ack == 0) {
            if (*(u16 *)((u8 *)D_8024383C + (i << 1)) != 0) {
                *ack = *(u16 *)((u8 *)D_8024383C + (i << 1));
                *(u16 *)((u8 *)D_8024383C + (i << 1)) = 0;
            } else {
                val_b = *port;
                if (val_b != *(u16 *)((u8 *)&D_80243828 + (i << 1))) {
                    ((Half_801256B0 *)((u8 *)&D_80243828 + (i << 1)))->v = val_b;
                    {
                        u32 bit = 1;

                        bit <<= i;
                        D_802434EC = D_802434EC | bit;
                    }
                    credit_word_add(i, 1);
                }
            }
        }
    }
    /* totals of both chutes: coins, service credits */
    i = 0;
    dst = (u16 *)&D_80243840;
    src = (u16 *)&D_80243828;
    D_8024382C = 0;
    D_80243844[0] = 0;
    for (; i < 2; i++) {
        D_8024382C += *src;
        src++;
        D_80243844[0] += *dst;
        dst++;
    }
    if (D_802434EC != 0) {
        sound_coin_play();
    }
}

void credit_state_init(void)
{
    s32 var_t4;
    u8 *var_t0;
    u8 *var_t2;
    u8 *var_t1;
    u8 *var_t3;

    u8 *s;

    s = (u8 *)D_803A6688;
    var_t4 = 0;
    var_t3 = D_80243848;
    var_t2 = (u8 *)&D_80243840;
    var_t1 = D_8024383C;
    var_t0 = (u8 *)&D_80243828;
    D_8024383A = (s16) FIELD(s, u8, 0x2B);
    D_80243838 = (s16) FIELD(s, u8, 0x2A);
    D_8024382E = (u16) FIELD(s, u8, 0x28);
    D_80243830 = (u16) FIELD(s, u8, 0x29);
    D_80243832 = (u8) FIELD(s, u8, 0x2E) > 0U;
    *D_8024384C = (u8) FIELD(s, u8, 0x2F) > 0U;
    *D_80243834 = (u8) FIELD(s, u8, 0x30) > 0U;
    do {
        *(u16 *)var_t0 = 0;
        *(u16 *)var_t1 = 0;
        *(u16 *)var_t2 = 0;
        *(u16 *)var_t3 = 0;
        var_t3 += 2;
        var_t2 += 2;
        var_t1 += 2;
        var_t4 += 1;
        var_t0 += 2;
    } while (var_t4 < 2);
    D_8024382C = 0;
    *D_80243844 = 0;
    D_802434EC = 0;
}

/* Spend one service credit, or the price in coins, for the player slot: take it from the player's own chute first,
   then the remainder from both, and update the totals; returns 0 when there is not enough */
s32 credit_use(s32 slot)
{
    s32 sel;
    s32 rem;
    s32 amt;
    s32 amt_b;
    s32 take;
    s32 k;
    s32 idx;
    u16 *have;
    u16 *used;
    u16 *p;
    u16 *q;
    u16 *pb;
    u16 *qb;
    u16 *have_b;
    u16 *used_b;

    if (D_80243834[0] != 0) { /* free play */
    one:
        return 1;
    }
    sel = 2; /* total of both chutes */
    if (D_80243832 != 0) {
        sel = slot;
    }

    /* a service credit is available: spend one */
    idx = sel << 1;
    have = &D_80243840;
    if (*(u16 *)((u32)have + idx) != 0) {
        used = (u16 *)D_80243848;
        rem = 1;
        amt = rem;
        D_80243844[0] -= 1;
        p = &have[slot];
        q = &used[slot];
        if (*p < rem) {
            amt = *p;
        }
        *q += amt;
        rem -= amt;
        *p -= amt;
        k = 0;
        if (rem != 0) {
            do {
                take = rem;
                if (have[k] < rem) {
                    take = have[k];
                }
                rem -= take;
                used[k] += take;
                have[k] -= take;
                k++;
                if (k >= 2) {
                    goto one;
                }
            } while (rem != 0);
        }
        goto one;
    }

    /* pay the price in coins (two prices chosen by D_80243528[slot]) */
    if (*(u16 *)((u32)&D_80243528 + (slot << 1)) != 0) {
        rem = D_80243830;
    } else {
        rem = D_8024382E;
    }
    idx = sel << 1;
    have_b = &D_80243828;
    if (*(u16 *)((u32)have_b + idx) >= rem) {
        amt_b = rem;
        D_8024382C -= rem;
        used_b = (u16 *)D_8024383C;
        pb = &have_b[slot];
        qb = &used_b[slot];
        if (*pb < rem) {
            amt_b = *pb;
        }
        *qb += amt_b;
        rem -= amt_b;
        *pb -= amt_b;
        k = 0;
        if (rem != 0) {
            do {
                take = rem;
                if (have_b[k] < rem) {
                    take = have_b[k];
                }
                rem -= take;
                used_b[k] += take;
                have_b[k] -= take;
                k++;
            } while (k < 2 && rem != 0);
        }
        return 1;
    }
    {
        s32 ret;

        ret = 0;
        return ret;
    }
}

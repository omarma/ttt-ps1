/* Attract mode and rankings: functions 80130000-80132030 of the arcade program. */
#include "common.h"

typedef struct {
    u8 state;
    u8 count;
    u8 b2;
    u8 nibble;
    u16 w2;
    u16 w3;
    u8 prev;
    u8 pad[11];
} H8SlotRec80130000;

/* Marks each of the 1 or 2 slot records with state 1 and the low nibble of D_802438F0, and copies a changed record
   (4 words) to its H8 slot. */
void h8_slots_send_state1(void)
{
    H8SlotRec80130000 *rec;
    s32 i;
    s32 c;
    s32 n;
    s32 v;
    s32 s;

    c = D_80243578[0] >= 2;
    n = c + 1;
    i = 0;
    if (n != 0) {
        s = 1;
        do {
            rec = &((H8SlotRec80130000 *)D_80304700)[i];
            rec->state = s;
            do { v = s; } while (0);
            rec->nibble = D_802438F0[0] & 0xF;
            if (v != rec->prev) {
                u32 h8 = H8_RAM(0x3820);

                h8 = h8 + (i << 3);
                rec->prev = v;
                rec->count++;
                ((u16 *)h8)[3] = ((u16 *)rec)[3];
                ((u16 *)h8)[2] = ((u16 *)rec)[2];
                ((u16 *)h8)[1] = ((u16 *)rec)[1];
                ((u16 *)h8)[0] = ((u16 *)rec)[0];
            }
            i++;
        } while (i < n);
    }
    D_802438E4 = 0;
}

s32 champion_side_get_maybe(void);

typedef struct {
    u8 state;
    u8 count;
    u8 b2;
    u8 b3;
    u16 w2;
    u16 w3;
    u8 prev;
    u8 pad[11];
} H8SlotRec801300B0;

/* Marks the 1 or 2 slot records with state 0xF (mode 1), 0xD (mode 2) or 0xE and the byte 7 of the two chosen
   characters (name table), and copies a changed record to its H8 slot. */
void h8_slots_send_mode(s32 mode)
{
    H8SlotRec801300B0 *rec;
    u8 *flag;
    u8 *ab;
    s32 state;
    s32 i;
    s32 c;
    s32 n;
    u8 a;
    u8 b;
    u8 v;

    flag = D_80304700;
    switch (mode) {
    case 1:
        state = 0xF;
        b = a = 0;
        break;
    case 2:
        state = 0xD;
        b = a = 0;
        break;
    default: {
        s32 k;
        u8 *chosen;
        s32 *sel;
        s32 i0;
        s32 i1;

        state = 0xE;
        k = champion_side_get_maybe();
        chosen = char_select;
        sel = (s32 *)(chosen + k * 8);
        i0 = sel[0] * 8 + sel[4];
        i1 = sel[1] * 8 + sel[5];
        a = ((u8 **)char_variants)[i0][7];
        b = ((u8 **)char_variants)[i1][7];
        break;
    }
    }
    c = D_80243578[0] >= 2;
    n = c + 1;
    i = 0;
    if (n != 0) {
        ab = flag + 2;
        do {
            rec = &((H8SlotRec801300B0 *)D_80304700)[i];
            *flag = state;
            ab[1] = a;
            ab[0] = b;
            v = rec->state;
            if (v != rec->prev) {
                u32 h8 = H8_RAM(0x3820);

                h8 = h8 + (i << 3);
                rec->prev = v;
                rec->count++;
                ((u16 *)h8)[3] = rec->w3;
                ((u16 *)h8)[2] = rec->w2;
                ((u16 *)h8)[1] = ((u16 *)rec)[1];
                ((u16 *)h8)[0] = ((u16 *)rec)[0];
            }
            i++;
            ab += 0x14;
            flag += 0x14;
        } while (i < n);
    }
    D_802438E4 = 0;
}

typedef struct {
    u8 state;
    u8 count;
    u8 lo;
    u8 hi;
    u8 kind;
    u8 b5;
    u16 w3;
    u8 prev;
    u8 b9;
    u8 timer;
    u8 pad[9];
} H8SlotRec80130218;

/* For each of the 1 or 2 slot records selected by the mask (D_802FE23B, all when one slot), sets state 0x10, kind
   1/2 and the two bytes of arg, sends the record to its H8 slot when its state changed, arms the 0x32 timer and
   keeps the previous state. */
void h8_slots_send_state16(s32 i, s32 arg)
{
    H8SlotRec80130218 *rec;
    s32 c;
    s32 n;
    s32 kind;
    s32 hi;
    s32 lo;
    s32 lo_byte;
    s32 mask;
    s32 state;
    s32 v;
    s32 old;
    s32 cur;
    s32 off;
    u8 *base;
    s32 timer;

    if (D_80243522[0] != 0)
        return;
    kind = 1;
    hi = (arg & 0xFF00) >> 8;
    lo = arg & 0xFF;
    state = 0x10;
    if (i != 0)
        kind = 2;
    mask = D_802FE23B[0];
    c = D_80243578[0] >= 2;
    n = c + 1;
    if (n == 1)
        mask = 1;
    if (n != 0) {
        i = 0;
        lo_byte = lo;
        do { base = D_80304700; } while (0);
        do { timer = 0x32; } while (0);
        off = 0;
        do {
            do {
                if ((mask >> i) & 1) {
                    rec = (H8SlotRec80130218 *)((u32)off + (u32)base);
                    cur = rec->prev;
                    rec->state = state;
                    do { v = state; } while (0);
                    rec->hi = hi;
                    rec->lo = lo_byte;
                    rec->b5 = 0;
                    rec->kind = kind;
                    old = cur;
                    if (v != cur) {
                        u32 h8 = H8_RAM(0x3820);

                        h8 = h8 + (i << 3);
                        rec->prev = v;
                        rec->count++;
                        ((u16 *)h8)[3] = ((u16 *)rec)[3];
                        ((u16 *)h8)[2] = ((u16 *)rec)[2];
                        ((u16 *)h8)[1] = ((u16 *)rec)[1];
                        ((u16 *)h8)[0] = ((u16 *)rec)[0];
                    }
                    rec->timer = timer;
                    do { do { rec->prev = old; } while (0); } while (0);
                }
                i++;
                off += 0x14;
            } while (i < n);
        } while (0);
    }
}

typedef struct {
    s32 chr[2][2];
    s32 costume[2][2];
    s32 pad20[2];
    s32 active[2];
    s32 hp[2][2];
    s32 pad40[4];
    s32 hp_max[2][2];
    s32 x60[2][2];
    s32 flag70[2];
} CharSel;

typedef struct {
    s32 chr;
    s32 pad04[3];
    s32 costume;
    s32 pad14[7];
    s32 hp;
    s32 pad34[7];
    s32 hp_max;
    s32 pad54[3];
    s32 x60;
} CharSlot;

/* Per player, kind byte of the active fighter and a 0-4 condition from its life (half, quarter). */
void fighter_condition_update(void)
{
    s32 i;
    CharSel *sel;
    s32 kind;
    CharSlot *cs;

    sel = (CharSel *)char_select;
    for (i = 0; i < 2; i++) {
        {
            CharSlot *c0 = (CharSlot *)(((sel->active[i] << 2) + i * 8) + (u32)sel);

            kind = ((u8 **)char_variants)[c0->chr * 8 + c0->costume][7];
        }
        (&D_80243900)[i] = kind;
        if (kind == 0x26 && sel->flag70[i] != 0) {
            (&D_802438F8)[i] = 4;
        } else {
            cs = (CharSlot *)(((sel->active[i] << 2) + i * 8) + (u32)sel);
            if (cs->x60 >= 0x78) {
                (&D_802438F8)[i] = 3;
            } else if (cs->hp >= cs->hp_max >> 1) {
                (&D_802438F8)[i] = 0;
            } else if (cs->hp >= cs->hp_max >> 2) {
                (&D_802438F8)[i] = 1;
            } else {
                (&D_802438F8)[i] = 2;
            }
        }
    }
}

s16 round_phase_get(void);
void system_sequencer_step(void *a, void *b, s32 c, s32 d, s32 e, s32 f);

typedef struct {
    u8 state;
    u8 count;
    u8 b2;
    u8 b3;
    u8 b4;
    u8 b5;
    u16 w3;
    u8 prev;
    u8 b9;
    u8 timer;
    u8 bB;
    u8 cC;
    u8 cD;
    u8 pad[6];
} H8SlotRec80130450;

#define H8_SEND(rec, v, addr)                                   \
    if ((v) != (rec)->prev) {                                   \
        volatile u16 *h8 = (volatile u16 *)(addr);              \
                                                                \
        (rec)->prev = (v);                                      \
        (rec)->count++;                                         \
        h8[3] = ((u16 *)(rec))[3];                              \
        h8[2] = ((u16 *)(rec))[2];                              \
        h8[1] = ((u16 *)(rec))[1];                              \
        h8[0] = ((u16 *)(rec))[0];                              \
    }

#define H8_COPY(rec, addr)                                      \
    {                                                           \
        volatile u16 *h8 = (volatile u16 *)(addr);              \
                                                                \
        h8[3] = ((u16 *)(rec))[3];                              \
        h8[2] = ((u16 *)(rec))[2];                              \
        h8[1] = ((u16 *)(rec))[1];                              \
        h8[0] = ((u16 *)(rec))[0];                              \
    }

/* Per round phase (D_802438E4 1, 2 or 3) marks the two slot records (shown side, timers, state 0xC) and sends the
   changed records to their H8 slots. */
void h8_slots_round_step(void)
{
    H8SlotRec80130450 *r0;
    H8SlotRec80130450 *r1;
    u8 *side;
    s32 phase;
    s32 v;
    s32 sel;
    s32 sel1;
    s32 c1;
    s32 c2;
    s32 c3;
    u8 a;
    u8 b;

    side = D_802FE218;
    if (D_80243522[0] != 0) {
        return;
    }
    r0 = (H8SlotRec80130450 *)D_80304700;
    r1 = r0 + 1;
    r0->b5 = r0->cC;
    r0->b4 = r1->cC;
    r1->b5 = r0->cC;
    r1->b4 = r1->cC;
    phase = D_802438E4;
    switch (phase) {
    case 0:
        break;
    case 1:
        c1 = D_80243578[0] >= 2;
        if (c1) {
            sel1 = side[0x23];
            switch (sel1) {
            case 1:
                v = r0->state;
                H8_SEND(r0, v, H8_RAM(0x3820));
                r0[1].state = 2;
                H8_SEND(r1, 2, H8_RAM(0x3828));
                break;
            case 2:
                r0->state = sel1;
                H8_SEND(r0, sel1, H8_RAM(0x3820));
                v = r0[1].state;
                H8_SEND(r1, v, H8_RAM(0x3828));
                break;
            case 3:
                v = r0->state;
                H8_SEND(r0, v, H8_RAM(0x3820));
                v = r0[1].state;
                H8_SEND(r1, v, H8_RAM(0x3828));
                break;
            }
        } else {
            sel = side[0x23];
            if (sel < 4 && sel != 0) {
                v = r0->state;
                H8_SEND(r0, v, H8_RAM(0x3820));
            }
        }
        D_802438E4++;
        break;
    case 2:
        if (r0->timer != 0) {
            r0->timer--;
        }
        if (r1->timer != 0) {
            r1->timer--;
        }
        if (round_phase_get() == 1) {
            fighter_condition_update();
            c2 = D_80243578[0] >= 2;
            if (c2) {
                switch (side[0x23]) {
                case 1:
                    system_sequencer_step(r0, NULL, D_80243900, D_802438F8, D_80243904, D_802438FC);
                    r0[1].state = phase;
                    H8_SEND(r1, phase, H8_RAM(0x3828));
                    break;
                case 2:
                    r0->state = phase;
                    H8_SEND(r0, phase, H8_RAM(0x3820));
                    system_sequencer_step(NULL, r1, D_80243900, D_802438F8, D_80243904, D_802438FC);
                    break;
                case 3:
                    system_sequencer_step(r0, r1, D_80243900, D_802438F8, D_80243904, D_802438FC);
                    break;
                }
            } else {
                sel = side[0x23];
                if (sel < 4 && sel != 0) {
                    system_sequencer_step(r0, NULL, D_80243900, D_802438F8, D_80243904, D_802438FC);
                }
            }
        }
        break;
    case 3:
        if (r0->timer != 0) {
            r0->timer--;
        }
        if (r1->timer != 0) {
            r1->timer--;
        }
        a = r0->bB;
        b = r1->bB;
        r0->state = 0xC;
        r0[1].state = 0xC;
        r0->b3 = a;
        r1->b3 = b;
        c3 = D_80243578[0] >= 2;
        if (c3) {
            sel = side[0x23];
            switch (sel) {
            case 1:
                if (r0->timer == 0) {
                    if (r0->prev != 0xC) {
                        r0->prev = 0xC;
                        r0->count++;
                    }
                    H8_COPY(r0, H8_RAM(0x3820));
                }
                break;
            case 2:
                if (r1->timer == 0) {
                    if (r1->prev != 0xC) {
                        r1->prev = 0xC;
                        r1->count++;
                    }
                    H8_COPY(r1, H8_RAM(0x3828));
                }
                break;
            case 3:
                if (r0->timer == 0) {
                    if (r0->prev != 0xC) {
                        r0->prev = 0xC;
                        r0->count++;
                    }
                    H8_COPY(r0, H8_RAM(0x3820));
                }
                if (r1->timer == 0) {
                    H8SlotRec80130450 *base = (H8SlotRec80130450 *)D_80304700;
                    H8SlotRec80130450 *rec = base + 1;

                    s32 v3 = base[1].state;

                    if (v3 != rec->prev) {
                        rec->prev = v3;
                        rec->count++;
                    }
                    H8_COPY(rec, H8_RAM(0x3828));
                }
                break;
            }
        } else {
            if (r0->timer == 0) {
                if (r0->prev != 0xC) {
                    r0->prev = 0xC;
                    r0->count++;
                }
                H8_COPY(r0, H8_RAM(0x3820));
            }
        }
        break;
    }
    *(u16 *)&r0->cC = 0;
    *(u16 *)&r1->cC = 0;
}

#undef H8_SEND
#undef H8_COPY

typedef struct {
    u8 state;
    u8 count;
    u8 b2;
    u8 b3;
    u16 w2;
    u16 w3;
    u8 prev;
    u8 pad[11];
} H8SlotRec80130B5C;

#define H8_SEND(rec, v, addr)                                   \
    if ((v) != (rec)->prev) {                                   \
        volatile u16 *h8 = (volatile u16 *)(addr);                                \
                                                                \
        (rec)->prev = (v);                                      \
        (rec)->count++;                                         \
        h8[3] = ((u16 *)(rec))[3];                              \
        h8[2] = ((u16 *)(rec))[2];                              \
        h8[1] = ((u16 *)(rec))[1];                              \
        h8[0] = ((u16 *)(rec))[0];                              \
    }

/* Marks the two slot records with the select-screen state of each player (4, 2 or 5 when the side is set) and sends
   every changed record to its H8 slot. */
void h8_slots_send_select(void)
{
    H8SlotRec80130B5C *r0;
    H8SlotRec80130B5C *r1;
    s32 who;
    s32 v;
    s32 c;
    s32 *sel;

    who = human_players_maybe != 0;
    if (D_80243566 != 0) {
        who |= 2;
    }
    r0 = (H8SlotRec80130B5C *)D_80304700;
    r0->state = 4;
    r0[1].state = 4;
    r1 = r0 + 1;
    c = D_80243578[0] >= 2;
    if (c) {
        switch (who) {
        case 1:
            if (D_80354100[0] == 2) {
                r0->state = 5;
            }
            v = r0->state;
            H8_SEND(r0, v, H8_RAM(0x3820));
            r0[1].state = 2;
            H8_SEND(r1, 2, H8_RAM(0x3828));
            break;
        case 2:
            if (D_80354104 == who) {
                r0[1].state = 5;
            }
            {
                s32 v2 = r0[1].state;

                H8_SEND(r1, v2, H8_RAM(0x3828));
            }
            r0->state = who;
            H8_SEND(r0, who, H8_RAM(0x3820));
            break;
        case 3:
            sel = (s32 *)char_select;
            if (sel[0x1E] == 2) {
                r0->state = 5;
            }
            v = r0->state;
            H8_SEND(r0, v, H8_RAM(0x3820));
            if (sel[0x1F] == 2) {
                r0[1].state = 5;
            }
            v = r0[1].state;
            H8_SEND(r1, v, H8_RAM(0x3828));
            break;
        }
        return;
    }
    switch (who) {
    case 1:
        if (D_80354100[0] == 2) {
            r0->state = 5;
        }
        v = r0->state;
        H8_SEND(r0, v, H8_RAM(0x3820));
        break;
    case 2:
        if (D_80354104 == 2) {
            r0->state = 5;
        }
        v = r0->state;
        H8_SEND(r0, v, H8_RAM(0x3820));
        break;
    case 3:
        {
            s32 *sel2 = (s32 *)char_select;

            if (sel2[0x1E] == 2 && sel2[0x1F] == sel2[0x1E]) {
                r0->state = 5;
            }
        }
        {
            H8SlotRec80130B5C *rec = (H8SlotRec80130B5C *)D_80304700;

            v = rec->state;
            H8_SEND(rec, v, H8_RAM(0x3820));
        }
        break;
    }
    D_802438E4 = 0;
}

#undef H8_SEND

typedef struct {
    u16 w[4];
    u8 prev;
    u8 pad[11];
} H8SlotRec80130F38;

/* Test mode: marks each of the 1 or 2 slot records with state 3 and copies a changed record (4 words) to its H8
   slot. */
void h8_slots_send_state3(void)
{
    H8SlotRec80130F38 *rec;
    u8 *flag;
    s32 i;
    s32 c;
    s32 n;
    u8 v;

    flag = D_80304700;
    c = D_80243578[0] >= 2;
    n = c + 1;
    i = 0;
    if (n != 0) {
        do {
            rec = &((H8SlotRec80130F38 *)D_80304700)[i];
            *flag = 3;
            v = ((u8 *)rec)[0];
            if (v != rec->prev) {
                u32 h8 = H8_RAM(0x3820);

                h8 = h8 + (i << 3);
                rec->prev = v;
                ((u8 *)rec)[1]++;
                ((u16 *)h8)[3] = rec->w[3];
                ((u16 *)h8)[2] = rec->w[2];
                ((u16 *)h8)[1] = rec->w[1];
                ((u16 *)h8)[0] = rec->w[0];
            }
            i++;
            flag += 0x14;
        } while (i < n);
    }
    D_802438E4 = 0;
}

typedef struct {
    u16 w[4];
    u8 prev;
    u8 pad[11];
} H8SlotRec80130FE8;

/* Test mode: marks each of the 1 or 2 slot records with state 13 and copies a changed record (4 words) to its H8
   slot. */
void h8_slots_send_state13(void)
{
    H8SlotRec80130FE8 *rec;
    u8 *flag;
    s32 i;
    s32 c;
    s32 n;
    u8 v;

    flag = D_80304700;
    c = D_80243578[0] >= 2;
    n = c + 1;
    i = 0;
    if (n != 0) {
        do {
            rec = &((H8SlotRec80130FE8 *)D_80304700)[i];
            *flag = 0xD;
            v = ((u8 *)rec)[0];
            if (v != rec->prev) {
                u32 h8 = H8_RAM(0x3820);

                h8 = h8 + (i << 3);
                rec->prev = v;
                ((u8 *)rec)[1]++;
                ((u16 *)h8)[3] = rec->w[3];
                ((u16 *)h8)[2] = rec->w[2];
                ((u16 *)h8)[1] = rec->w[1];
                ((u16 *)h8)[0] = rec->w[0];
            }
            i++;
            flag += 0x14;
        } while (i < n);
    }
    D_802438E4 = 0;
}

/* Set the side marks of the two banner records from the side (-1, 0, 1) and the game mode. */
void match_side_marks_setup(s32 side)
{
    u8 *cfg;
    u8 *p1;
    u8 *p2;
    s32 a;
    s32 b;
    s32 c;

    cfg = D_802FE218;
    p1 = D_80304700;
    p2 = p1 + 0x14;
    switch (side) {
    case -1:
        a = 3;
        b = 2;
        c = 1;
        break;
    case 1:
        a = 2;
        b = 3;
        c = 0;
        break;
    case 0:
    default:
        a = 4;
        b = 4;
        c = 4;
        break;
    }
    {
        s32 versus = D_80243578[0] >= 2;

        if (versus) {
            p1[0xB] = a;
            p2[0xB] = b;
        } else {
            switch (cfg[0x23]) {
            case 1:
                p1[0xB] = a;
                break;
            case 2:
                p1[0xB] = b;
                break;
            case 3:
                p1[0xB] = c;
                break;
            }
        }
    }
    D_802438EC = side;
    D_802438E4 = 3;
}

void h8_slot_side_id_set(s32 arg0, s32 arg1, s32 arg2)
{
    s32 var_v0;
    s32 var_a1;
    s32 r0;
    s32 idx;
    H8Slot *pb;

    r0 = arg0;
    if (arg1 != 0) {
        var_a1 = D_80195FE0[arg2 & 0xF];
        var_v0 = arg2 >> 2;
    } else {
        var_a1 = 0;
        var_v0 = arg2 >> 2;
    }
    var_a1 = var_a1 | (var_v0 & 0xC);
    var_v0 = arg2 >> 6;
    var_a1 = var_a1 | (var_v0 & 3);
    idx = r0 * 0x14;
    pb = (H8Slot *)(idx + (s32)D_80304700);
    pb->side_id = (s16)var_a1;
}

/* Set up the two VS screen banner records and the side flags. */
void vs_banner_setup(void)
{
    H8Slot *p1;
    H8Slot *p2;
    s32 t;
    s32 one;
    GameMode *b;

    p1 = D_80304700;
    p2 = p1 + 1;
    p1->side_id = 0;
    p2->side_id = 1;
    p1->timer = 0;
    p2->timer = 0;
    p1->b_0B = 0;
    p2->b_0B = 0;
    D_80304700[0].state = 6;
    p2->state = 6;
    b = (GameMode *)D_802FE218;
    if (b->players != 2) {
        t = *(u8 *)&b->stage_index + 1;
        p1->b3 = t;
        p2->b3 = t;
    } else {
        p1->b3 = 0;
        p2->b3 = 0;
    }
    if (D_80243578[0] == 2) {
        s32 f;

        f = human_players_maybe != 0;
        D_802438F4 = f;
        if (D_80243566 != 0) {
            D_802438F4 = f | 2;
        }
        one = 1;
    } else {
        one = 1;
        D_802438F4 = 0;
    }
    D_802438E4 = one;
}

/* Set up the two banner records for a match (count clamped to 10) and clear the score tables. */
void match_banner_setup(void)
{
    s32 count;
    H8Slot *p;
    H8Slot *q;
    u8 t;
    s32 lim;
    s32 cur;

    count = 0xA;
    p = D_80304700;
    q = p + 1;
    lim = rounds_max;
    cur = round_no;
    p->side_id = 0;
    q->side_id = 1;
    p->timer = 0;
    q->timer = 0;
    p->b_0B = 0;
    q->b_0B = 0;
    if (cur < lim) {
        count = cur;
    }
    D_802438E4 = 1;
    *(s32 *)D_802438E8 = count;
    p->state = 9;
    q->state = 9;
    do { t = D_802438E8[0]; } while (0);
    D_80304728[0] = 0;
    D_80304728[1] = 0;
    D_80304728[2] = 0;
    D_80304728[3] = 0;
    D_80304728[4] = 0;
    D_80304740[0] = 0;
    D_80304740[1] = 0;
    D_80304740[2] = 0;
    D_80304740[3] = 0;
    D_80304740[4] = 0;
    p->b3 = t;
    q->b3 = t;
}

void h8_slot_recs_init(void)
{
    u8 *a0;
    u8 *v1;
    s32 a1;
    s32 a3;
    s32 a2;

    a0 = D_80304700;
    a1 = 0;
    a3 = 0x51;
    a2 = 0xFF;
    v1 = a0 + 9;
    do {
        a1 += 1;
        *a0 = 0;
        ((H8Slot *)(v1 - 9))->count = a3;
        ((H8Slot *)(v1 - 9))->b3 = 0;
        ((H8Slot *)(v1 - 9))->b2 = 0;
        ((H8Slot *)(v1 - 9))->b5 = 0;
        ((H8Slot *)(v1 - 9))->b4 = 0;
        FIELD(v1, u8, -2) = 0;
        FIELD(v1, u8, -3) = 0;
        ((H8Slot *)(v1 - 9))->prev = a2;
        ((H8Slot *)(v1 - 9))->b9 = 0;
        v1 += 0x14;
        a0 += 0x14;
    } while (a1 < 2);
}

/* Stores the byte v at +9 of the 20-byte record n of the table D_80304700. */
void h8_slot_byte9_set(s32 n, u8 v)
{
    H8Slot *p;

    p = &D_80304700[n];
    p->b9 = v;
}

void sequencer_states_clear(void)
{
    D_80304728[0] = 0;
    D_80304728[1] = 0;
    D_80304728[2] = 0;
    D_80304728[3] = 0;
    D_80304728[4] = 0;
    D_80304740[0] = 0;
    D_80304740[1] = 0;
    D_80304740[2] = 0;
    D_80304740[3] = 0;
    D_80304740[4] = 0;
}

typedef struct {
    u16 w[4];
    u8 prev;
    u8 pad[11];
} H8SlotRec8013140C;

/* Test mode: marks each of the 1 or 2 slot records with state 0 and copies a changed record (4 words) to its H8
   slot. */
void h8_slots_send_state0(void)
{
    H8SlotRec8013140C *rec;
    u8 *flag;
    s32 i;
    s32 c;
    s32 n;
    u8 v;

    flag = D_80304700;
    c = D_80243578[0] >= 2;
    n = c + 1;
    i = 0;
    if (n != 0) {
        do {
            rec = &((H8SlotRec8013140C *)D_80304700)[i];
            *flag = 0;
            v = ((u8 *)rec)[0];
            if (v != rec->prev) {
                u32 h8 = H8_RAM(0x3820);

                h8 = h8 + (i << 3);
                rec->prev = v;
                ((u8 *)rec)[1]++;
                ((u16 *)h8)[3] = rec->w[3];
                ((u16 *)h8)[2] = rec->w[2];
                ((u16 *)h8)[1] = rec->w[1];
                ((u16 *)h8)[0] = rec->w[0];
            }
            i++;
            flag += 0x14;
        } while (i < n);
    }
    D_802438E4 = 0;
}

void champion_page_advance_nop(void)
{
}

void ranking_state0_nop(void)
{
}

void ranking_name_entry_nop(void)
{
}

void h8_slots_pair_state7_set(s8 arg0, s8 arg1)
{
    s32 temp_a2;
    s8 var_a1;
    H8Slot *q;
    H8Slot *p;
    s32 v;

    p = D_80304700;
    q = p + 1;
    var_a1 = arg1;
    temp_a2 = (u8)arg0;
    p->side_id = 0;
    q->side_id = 1;
    p->timer = 0;
    q->timer = 0;
    p->b_0B = 0;
    q->b_0B = 0;
    if (temp_a2 == 0x26) {
        if ((var_a1 & 0xFF) == temp_a2) {
            var_a1 = 0x27;
        }
    }
    v = 7;
    p->state = v;
    q->state = v;
    p->b3 = arg0;
    p->b2 = var_a1;
    q->b3 = arg0;
    q->b2 = var_a1;
    D_802438E4 = 1;
}

void h8_slots_pair_state8_set(s8 arg0, s8 arg1)
{
    s32 temp_a2;
    s8 var_a1;
    H8Slot *q;
    H8Slot *p;
    s32 v;

    p = D_80304700;
    q = p + 1;
    var_a1 = arg1;
    temp_a2 = (u8)arg0;
    p->side_id = 0;
    q->side_id = 1;
    p->timer = 0;
    q->timer = 0;
    p->b_0B = 0;
    q->b_0B = 0;
    if (temp_a2 == 0x26) {
        if ((var_a1 & 0xFF) == temp_a2) {
            var_a1 = 0x27;
        }
    }
    v = 8;
    p->state = v;
    q->state = v;
    p->b3 = arg0;
    p->b2 = var_a1;
    q->b3 = arg0;
    q->b2 = var_a1;
    D_802438E4 = 1;
}

void h8_slots_pair_state10_set(void)
{
    u8 *p;
    u8 *q;

    p = D_80304700;
    q = p + 0x14;
    *(s16 *)(p + 0xC) = 0;
    *(s16 *)(q + 0xC) = 1;
    p[0xA] = 0;
    q[0xA] = 0;
    p[0xB] = 0;
    q[0xB] = 0;
    D_802438E4 = 1;
    D_80304700[0].state = 0xA;
    p[0x14] = 0xA;
    p[3] = 0xB;
    q[3] = 0xB;
}

s32 add_quad_prim4(s32, s32, s32, s32, s32);
s32 fade_draw(s32, s32, s32);
s32 text_printf(s8 *, s32, s32, s32);
s32 copyright_status_line_draw(s32, s32);
s32 frame_clock_draw(s32, s32);
u32 frame_stopwatch(s32);
s32 mdec_frame_upload();
s32 draw_copyright_sprites();
s32 copyright_draw_pair();
s32 snd_play_cue_attract();

void copyright_draw(u32 arg0)
{
    s32 var_v0;
    u32 r;

    switch (arg0) {
    case 0:
        var_v0 = add_quad_prim4(ui_ot, D_80243550, 0x60000000, 0, 0x01E00200);
        D_80243550 = var_v0;
        return;
    case 1:
        mdec_frame_upload();
#ifdef PORT_PS1
        (void)r;                        /* movie_frame paces itself */
#else
        do {
            r = frame_stopwatch(2);
        } while (r < 2U);
#endif
        return;
    case 6:
        copyright_draw_pair();
        return;
    case 2:
        snd_play_cue_attract();
        copyright_draw_pair();
        /* fallthrough */
    case 3:
        draw_copyright_sprites();
        /* fallthrough */
    case 4:
        text_printf(D_8001F1D8, 6, 0x30, 0x19C);
        text_printf(D_8001F200, 6, 0x30, 0x1B0);
        if (D_80243108 != 0) {
            copyright_status_line_draw(0x168, 0x19C);
            frame_clock_draw(0x30, 0x1B0);
        }
        /* fallthrough */
    case 5:
        draw_copyright_sprites();
        return;
    case 8:
        return;
    default:
        var_v0 = fade_draw(ui_ot + 0x1C, D_80243550, 0);
        D_80243550 = var_v0;
        return;
    }
}

typedef struct {
    u32 a;
    u32 b;
} __attribute__((packed)) Rect_80131740;

s32 start_press_check(void);
void ClearImage2(void *, s32, s32, s32);
void DrawSync(s32);
void display_mode_set(s32 arg0);
s32 bios_rom_check(void);
s32 mdec_movie_start(s32 arg0);
void sound_slot_release(s32);
void sound_slot_play(s32, s32);
s32 fade_draw(s32, s32, s32);
void logo_title_images_load(void);
void game_start(s32 mode, s32 sides);
void copyright_draw(u32 arg0);

/* Title / attract state machine (logo, secret code entry, fades, copyright, then the VS demo). */
s32 attract_title_update(void)
{
    u8 *cfg;
    Rect_80131740 r0;
    Rect_80131740 r1;
    Rect_80131740 r2;
    Rect_80131740 r3;
    s16 next;
    u16 lock;
    s32 key;
    s32 n;
    s32 t2;
    s32 t7;
    s32 t8;
    s32 t12;
    s32 t13;
    s32 t14;

    cfg = &D_802430B0;
    if (start_press_check() != 0) {
#ifdef PORT_PS1
        cd_movie_stop();
#endif
        if (D_80243148 & 2) {
            r0 = *(Rect_80131740 *)D_80243118;
            ClearImage2(&r0, 0, 0, 0);
            DrawSync(0);
        }
        display_mode_set(4);
        return 1;
    }
    switch (D_80243580[0]) {
    case 0:
        n = cfg[5];
        if (n != 0) {
            if (n >= 0) {
                if (n < 4) {
                    next = 6;
                    goto set0;
                }
            }
        }
        if (bios_rom_check() != 0) {
            for (;;) {
            }
        }
        next = 1;
    set0:
        D_80243580[0] = next;
        D_8024310A = 0;
        D_8024310C[0] = 0;
        D_80243108 = 0;
        D_80243114 = 7;
        state_timer_maybe = 0;
        break;
    case 1:
        D_80243114 = 0;
        if (D_802434DA == 1) {
            D_80243110 = mdec_movie_start(0);
        } else {
            D_80243110 = mdec_movie_start(1);
        }
        sound_slot_release(0);
        sound_slot_play(0x22, 0);
        D_80243580[0] = 2;
        break;
    case 2:
        D_80243114 = 1;
        if (D_8024310C[0] != 0) {
            lock = 0;
        } else if (D_8024310A == 8) {
            lock = 1;
        } else if ((*(s32 *)pad_held_maybe & 0x360) != 0x140) {
            lock = 0;
        } else {
            key = *(s32 *)pad_pressed & 0x3C00;
            if (key == 0) {
                lock = 0;
            } else if (key == ((u16 *)D_8001F22C)[D_8024310A]) {
                D_8024310A += 1;
                lock = 0;
            } else {
                D_8024310C[0] = 1;
                lock = 0;
            }
        }
        D_80243108 = lock;
        t2 = state_timer_maybe + 1;
        state_timer_maybe = t2;
        if (D_80243110 < t2) {
            D_80243580[0] = 9;
        }
        break;
    case 6:
        D_80243114 = 0;
        state_timer_maybe = 0;
        D_80243580[0] = 7;
    case 7:
        t7 = state_timer_maybe;
        state_timer_maybe = t7 + 10;
        if (t7 + 10 < 0x100) {
            t7 += 0x10A;
            D_80243550 = fade_draw(ui_ot + 0xC, D_80243550, t7);
            break;
        }
        state_timer_maybe = 0;
        D_80243580[0] = 8;
    case 8:
        D_80243550 = fade_draw(ui_ot + 0xC, D_80243550, 0x200);
        t8 = state_timer_maybe + 1;
        state_timer_maybe = t8;
        if (t8 < 0xB) {
            break;
        }
        D_80243580[0] = 0xB;
        break;
    case 9:
        D_80243114 = 8;
        if (D_80243570 == 0) {
            r1 = *(Rect_80131740 *)D_80243120;
            r2 = *(Rect_80131740 *)D_80243128;
            ClearImage2(&r1, 0xFF, 0xFF, 0xFF);
            ClearImage2(&r2, 0xFF, 0xFF, 0xFF);
        } else {
            r3 = *(Rect_80131740 *)D_80243130;
            ClearImage2(&r3, 0xFF, 0xFF, 0xFF);
        }
        DrawSync(0);
        display_mode_set(4);
        D_80243580[0] = 0xA;
        break;
    case 10:
        logo_title_images_load();
    case 3:
        D_80243580[0] = 0xB;
        break;
    case 11:
        D_80243114 = 5;
        state_timer_maybe = 0x100;
        D_80243580[0] = 0xC;
    case 12:
        t12 = state_timer_maybe;
        if (t12 > 0) {
            state_timer_maybe = t12 - 3;
            D_80243550 = fade_draw(ui_ot + 0xC, D_80243550, t12 + 0xFD);
            break;
        }
        state_timer_maybe = 0x12C;
        D_80243580[0] = 0xD;
        break;
    case 13:
        t13 = state_timer_maybe - 1;
        D_80243114 = 2;
        state_timer_maybe = t13;
        if (t13 == 0) {
            state_timer_maybe = 0x100;
            D_80243580[0] = 0xE;
        }
        break;
    case 14:
        t14 = state_timer_maybe;
        if (t14 > 0) {
            t14 -= 8;
            state_timer_maybe = t14;
            D_80243550 = fade_draw(ui_ot + 0x1C, D_80243550, t14);
            break;
        }
        D_80243114 = 7;
        D_80243580[0] = 0xF;
        break;
    case 15:
    default:
        cfg[5] = 0;
        D_80243114 = 7;
        game_start(1, 0);
        break;
    }
    copyright_draw(D_80243114);
}

s32 start_press_check(void);
void copyright_flag_toggle_maybe(void);
void sound_stop_all(s32 arg0);
void scene_set_via_logo(s8 arg0);
void copyright_draw(u32 arg0);

/* Copyright screen step (stop sounds, wait 480 frames or a button, then leave). */
s32 copyright_screen_update(void)
{
    s16 step;
    u16 step_u;
    s32 timer;

    if (start_press_check() != 0) {
        return 1;
    }
    step = D_80243580[0];
    step_u = D_80243580[0];
    switch (step) {
    case 0:
        copyright_flag_toggle_maybe();
        sound_stop_all(1);
        state_timer_maybe = 0;
        D_80243580[0] = (u16)D_80243580[0] + 1;
        break;
    case 1:
        if (D_802434EC & 0x8003) {
            state_timer_maybe = 0;
        }
        timer = state_timer_maybe + 1;
        state_timer_maybe = timer;
        if (timer >= 0x1E1) {
            D_80243580[0] = step_u + 1;
        }
        break;
    default:
        scene_set_via_logo(2);
        break;
    }
    copyright_draw(2);
}

void sound_stop_all(s32 arg0);
void sound_start_play(void);
void player_life_clear(s32 arg0);
void replay_mode_set(s32 a0);
void timecue_run_due(void);
void win_streak_reset(u8 arg0);
void credit_flags_solo_set_maybe(void);
void credit_game_kind_count_inc(s32 arg0);
void credit_flags_join_set(void);
void name_entry_clear(void);
void records_clear(void);
void ranking_view_mode_init(void);

/* Starts a game, mode 0 (played: Start with a credit, sides = mask of the entered sides) or 1 (demo of the attract):
   resets the game state D_802FE218, the two sides' counters and flags, then sets up the mode. */
void game_start(s32 mode, s32 sides)
{
    s32 i;
    GameMode *st;

    sound_stop_all(0);
    st = (GameMode *)D_802FE218;
#ifdef PORT_PS1
    port_rules_set(mode != 1 ? port_mode_next : RULES_TEAM);
#endif
    if (mode != 1) {
        sound_start_play();
    }
    st->mode = mode;
    st->unk_0A = 0;
    st->unk_0C = 0;
    st->unk_0B = 0;
    st->unk_14 = 0;
    st->unk_16 = 0;
    for (i = 0; i < 2; i++) {
        player_life_clear(i);
        st->unk_10[i] = 0x110;
        st->start_flag[i] = 0;
        (&sel_chosen)[i] = 0;
        (&human_players_maybe)[i] = 0;
        (&D_80243528)[i] = 0;
        (&D_802434C8)[i] = 0;
    }
    replay_mode_set(0);
    st->stage_index = 0;
    st->unk_30 = 0;
    st->unk_34 = 0;
    st->unk_38 = 0;
    st->unk_3C = 0;
    timecue_run_due();
    D_80243572[0] = 0;
    D_80243574 = 0;
    D_80243522[0] = 0;
    D_802434F8 = 0;
    st->unk_09 = D_802434BC[0];
    st->unk_26 = D_80243588[0];
    D_8024356C[0] = st->stage_index;
    if (mode == 0 && D_80243520 != 0) {
        sides = 3;
    }
    for (i = 0; i < 2; i++) {
        if ((sides >> i) & 1) {
            /* called with the int index, without the u8 extension of its prototype */
            ((void (*)(s32))win_streak_reset)(i);
            (&human_players_maybe)[i] = 1;
            (&D_80243528)[i] = 1;
        }
    }
    switch (mode) {
    case 0:
        credit_flags_solo_set_maybe();
        if (D_80243520 == 0) {
            credit_game_kind_count_inc(0);
        }
        if (sides == 3) {
            credit_flags_join_set();
            credit_game_kind_count_inc(2);
        }
        name_entry_clear();
        st->unk_01 = 1;
        st->unk_02 = 1;
        st->unk_04 = 1;
        st->unk_03 = D_8024354A[0];
        if (D_80243520 != 0) {
            st->unk_05 = 1;
        } else {
            st->unk_05 = 0;
        }
        st->unk_06 = 0;
        st->unk_07 = 0;
        st->unk_08 = 0;
        records_clear();
        ranking_view_mode_init();
        break;
    case 1:
        st->unk_01 = 0;
        st->unk_02 = 0;
        st->unk_03 = 0;
        st->unk_04 = 0;
        st->unk_05 = 0;
        st->unk_06 = 0;
        st->unk_07 = mode;
        st->unk_08 = 0;
        D_80243522[0] = mode;
        break;
    }
    *(s16 *)D_8024356A = 4;
    D_80243580[0] = 0;
}

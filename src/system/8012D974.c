/* Arcade program, 8012D974 to 8012E3C8: records saved in the EEPROM, frame clock, characters opened by date. */
#include "common.h"

void eep_record0_save_set(void);
void credit_block_clear(void)
{
    s32 i;
    u16 *q;
    Credits *c;
    CreditRec *r;
    Credits *f;

    i = 0;
    q = D_802FE3C4;
    c = (Credits *)(q - 10);

    q[1] = 0;
    q[0] = 0;
    q[2] = 0;
    q[4] = 0;
    q[3] = 0;
    q[6] = 0;
    q[5] = 0;
    q[7] = 0;

    f = c;
    do {
        c->cnt[i] = 0;
        ((Credits *)(i + (s32)f))->flag[0] = 0;
        i++;
    } while (i < 5);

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

s32 rand(void);

s32 eep_record_encode(u8 *dst, u8 *src, s32 len)
{
    u8 buf[0x400];
    u8 *p;
    u8 *q;
    u8 *r;
    s32 i;
    s32 n;
    s32 sum;
    u8 v;
    s32 t;
    s32 c;

    sum = 0;
    for (i = 0; (u32)i < 0x400; i++) {
        if (i < len)
            buf[i] = src[i];
        else
            buf[i] = 0;
    }

    p = buf + len;
    src = D_80195D4C;
    i = 0;
    do {
        i++;
        *p++ = *src++;
    } while ((u32)i < 9);

    *p++ = *(u8 *)vsync_stamp;
    *p = rand();

    p = buf;
    q = dst;
    n = len + 0xB;
    for (i = 0; i < n; i++) {
        sum += *p++;
    }

    r = buf;
    v = sum;
    for (i = 0; i < n; i++) {
        t = (v & 0xFF) * 5 + 1;
        c = *r++ + t;
        v = c;
        *q++ = c;
    }
    *q++ = sum;
    *q = sum >> 8;

    return len + 0xD;
}

void halfwords_to_bytes(u8 *, u32, s32);

struct DE {
    u8 *dst;
    u32 *src;
    u16 len;
};

s32 eep_record_load(s32 arg0)
{
    u8 buf[0x400];
    struct DE *e = (struct DE *)D_8001F094 + arg0;
    s32 i;
    u8 *p;
    u8 *t0;
    u32 sum;
    s32 n;
    s32 len;
    u8 *dst;
    s32 acc;
    u32 prev;
    u32 v;

    halfwords_to_bytes(buf, *e->src, e->len + 0xD);

    t0 = buf;
    p = t0;
    len = e->len;
    dst = e->dst;
    n = len + 0xB;
    i = 0;
    if (n != 0) {
    l1:
        i++;
        p++;
        do {
        if (i < n)
            goto l1;
        } while (0);
    }
    sum = p[0];
    sum |= p[1] << 8;
    p = t0;
    acc = 0;
    i = acc;
    prev = sum;
    for (; i < n;) {
        i++;
        v = (prev & 0xFF) * 5 + 1;
        prev = *p;
        v = prev - v;
        acc += v & 0xFF;
        *p = v;
        p++;
    }
    if (sum != acc)
        return 1;

    prev = (u32)D_80195D4C;
    p = t0 + len;
    if (*(u8 *)prev != 0) {
        do {
            if (*p != *(u8 *)prev)
                return 1;
            prev++;
            p++;
        } while (*(u8 *)prev != 0);
    }

    for (i = 0; i < len; i++)
        *dst++ = *t0++;
    return 0;
}

typedef struct EepRec {
    s32 data;
    void *ptr;
    u16 len;
} EepRec;

s32 eeprom_write(s32, void *, s32);
s32 eep_record_encode(u8 *, u8 *, s32);
u32 frame_clock_hour_get(void);

void eep_pending_update(void)
{
    u8 buf[0x400];

    if (D_802430EA[0] != 0) {
        EepRec *e;
        s32 d;
        e = (EepRec *)D_8001F094;
        d = e[2].data;
        e += 2;
        eeprom_write(*(s32 *)e->ptr, buf, eep_record_encode(buf, d, e->len));
        D_802430EA[0] = 0;
    }
    if (D_802430E8 != 0) {
        EepRec *e;
        s32 d;
        e = (EepRec *)D_8001F094;
        d = e->data;
        eeprom_write(*(s32 *)e->ptr, buf, eep_record_encode(buf, d, e->len));
        D_802438A0[0] = frame_clock_hour_get();
        D_802430E8 = 0;
    }
    if (D_802430E9 != 0) {
        EepRec *e;
        s32 d;
        e = (EepRec *)D_8001F094;
        d = e[1].data;
        e += 1;
        eeprom_write(*(s32 *)e->ptr, buf, eep_record_encode(buf, d, e->len));
        D_802430E9 = 0;
    }
}

s32 eep_record_load(s32);

s32 eep_record0_load(void)
{
    return eep_record_load(0);
}

s32 eep_record_load(s32);

s32 eep_record1_load(void)
{
    return eep_record_load(1);
}

s32 eep_record_load(s32);

s32 eep_record2_load(void)
{
    return eep_record_load(2);
}

void eep_record0_save_set(void)
{
    D_802430E8 = 1;
}

u32 frame_clock_hour_get(void);

void eep_record0_save_tick(void)
{
    if (frame_clock_hour_get() >= (u32)(D_802438A0[0] + 4))
        D_802430E8 = 1;
}

void eep_record0_pending_clear(void)
{
    D_802430E8 = 0;
}

void eep_record1_save_set(void)
{
    D_802430E9 = 1;
}

void eep_record2_save_set(void)
{
    D_802430EA[0] = 1;
}

u32 frame_clock_hour_get(void)
{
    return D_802FE4F4[0];
}

u32 frame_clock_hw_changes_get(void)
{
    return D_802FE4FC[0];
}

s32 eep_record2_load(void);
void eep_record2_save_set(void);

void frame_clock_init(void)
{
    FrameClock *p = &D_802FE4F0;
    if (D_802430EC == 0) {
        D_802430EC = 1;
        D_802FE4F0.frames = 0;
        p->hour = 0;
        p->next_hour_frame = 0x34BC0;
    }
    if (eep_record2_load() != 0) {
        p->hw_changes_maybe = 0;
        p->hw_latch_maybe = 0;
        eep_record2_save_set();
    }
}

void eep_record2_save_set(void);
void eep_record0_save_tick(void);

/* Frame clock D_802FE4F0: an hour is 0x34BC0 frames (60 per second), a day 24 hours. At hour 6, the hardware value
   at 0x1F083032 is latched and, when it changed, counted. At each hour, eep_record0_save_tick() decides whether the
   record 0 is saved. */
void frame_counter_tick(void)
{
    FrameClock *rec;
    s32 n;
    u16 hw;
    s32 changed;

    rec = &D_802FE4F0;
    n = rec->frames + 1;
    rec->frames = n;
    if ((u32)n >= (u32)rec->next_hour_frame) {
        rec->next_hour_frame = rec->next_hour_frame + 0x34BC0;
        rec->hour = rec->hour + 1;
        if ((u32)rec->hour >= 0x18) {
            rec->frames = n + 0xFFB0E600;
            rec->next_hour_frame = 0x34BC0;
            rec->hour = 0;
        }
        if (rec->hour == 6) {
            hw = *(volatile u16 *)H8_RAM(0x3032);
            if (hw != rec->hw_latch_maybe) {
                changed = 1;
                rec->hw_latch_maybe = hw;
            } else {
                if (hw == 0xFFFF) {
                    rec->hw_latch_maybe = 0;
                }
                changed = 0;
            }
            if (changed != 0) {
                rec->hw_changes_maybe = rec->hw_changes_maybe + 1;
                eep_record2_save_set();
            }
        }
        eep_record0_save_tick();
    }
}

void text_printf();

void frame_clock_draw(s32 arg0, s32 arg1)
{
    u32 m = (u32)D_802FE4F0.frames / 60;
    u32 h = m / 60;
    u32 r = h % 60;
    u32 s = h / 60;
    text_printf(D_8001F0B8, 6, arg0, arg1, D_802FE4F0.hw_changes_maybe, s, r);
}

void char_roster_sets_init(void);
void flag_array_copy(u8 *src, void *dst);
void char_roster_ext_add_maybe(s32 a);
void char_roster_add_maybe(s32 a);
void char_roster_bonus_add_maybe(s32 a);
void char_costume_avail_load_maybe(void);
void char_unlock_level_set_maybe(void);

typedef struct Rec {
    u16 time;
    u16 type;
    s32 arg;
} Rec;

void timecue_run_due(void)
{
    u32 t;
    u32 t2;
    Rec *p;
    Rec *v;

#ifdef PORT_PS1
    t = 0xFFFE;     /* the arcade opens its characters week after week: a console has them all at once */
#else
    t = frame_clock_hw_changes_get();
#endif
    char_roster_sets_init();
    flag_array_copy(D_8001EC64, D_802FE1A0);
    p = (Rec *)D_80195D58;
    for (;;) {
        if (p->time == 0xFFFF || t < p->time)
            break;
        switch (p->type) {
        case 1:
            char_roster_ext_add_maybe(p->arg);
            break;
        case 2:
            char_roster_add_maybe(p->arg);
            break;
        case 3:
            char_roster_bonus_add_maybe(p->arg);
            break;
        case 4:
            char_costume_avail_load_maybe();
            break;
        case 0:
        case 5:
        case 6:
        default:
            break;
        }
        p++;
    }
    char_unlock_level_set_maybe();
    t2 = frame_clock_hw_changes_get();
    v = (Rec *)D_80195D58;
    for (;;) {
        if (v->time == 0xFFFF || t2 < v->time)
            break;
        v++;
    }
}

void char_flags_init_gated(s32 arg0) {
    if (arg0 == 0) {
        char_roster_sets_init();
    }
}

u32 frame_clock_hw_changes_get(void);

typedef struct { u16 t; u16 kind; u16 pad[2]; } Ent8012E1B0;

s32 timecue_kind4_recent_test(s32 arg0)
{
    s32 found = 0;
    u32 t = frame_clock_hw_changes_get();
    Ent8012E1B0 *p = (Ent8012E1B0 *)D_80195D58;
    u32 v;

    while (1) {
        if (p->t == 0xFFFF)
            break;
        v = p->t;
        if (t < v)
            break;
        if (p->kind == 4) {
            if (v + arg0 >= t) {
                found = 1;
                break;
            }
        }
        p++;
    }
    return found;
}

u32 frame_clock_hw_changes_get(void);

s32 timecue_kind2_arg_get(void)
{
    s32 s0 = -1;
    u32 a1 = frame_clock_hw_changes_get();
    TimeCue *p = (TimeCue *)D_80195D58;

    for (;;) {
        u16 key = p->time;
        if (key == 0xFFFF) {
            s0 = -1;
            break;
        }
        if (a1 < key)
            break;
        if (p->kind == 2)
            s0 = p->arg;
        p++;
    }
    return s0;
}

u32 frame_clock_hw_changes_get(void);

s32 timecue_kind2_next_arg_get(void)
{
    s32 s0;
    TimeCue *a0;
    u16 t;
    s32 c;
    u32 v1;
    s32 k;

    s0 = -1;
    v1 = frame_clock_hw_changes_get();
    a0 = (TimeCue *)D_80195D58;
    k = 0xFFFF;
loop:
    t = a0->time;
    if (t == k) {
        s0 = -1;
        goto ret;
    }
    c = v1 < t;
    if (c) {
        if (a0->kind == 2) {
            s0 = a0->arg;
        }
        goto ret;
    }
    a0++;
    goto loop;
ret:
    return s0;
}

void credit_flags_clear(void);
void eep_record0_pending_clear(void);
void eep_pending_update(void);
void h8_slots_send_state0(void);
void h8_slots_reset_sync(void);

void test_enter_reset(void)
{
    credit_flags_clear();
    eep_record0_pending_clear();
    eep_pending_update();
    h8_slots_send_state0();
    h8_slots_reset_sync();
}

void frame_counter_tick(void);
void credit_count_tick(void);

void frame_tick_vsync(void)
{
    frame_counter_tick();
    credit_count_tick();
}

void eep_record0_save_set(void);
void eep_pending_update(void);

void test_exit_eep_save(void)
{
    eep_record0_save_set();
    eep_pending_update();
}

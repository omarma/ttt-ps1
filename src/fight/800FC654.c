/* Fight: functions 800FC654-800FD268 of the arcade program. */
#include "common.h"

void fighter_hit_cancel_try(Player *, Player *);

/* Calls with the two players, (a, b) when D_80242F04 is set, (b, a) otherwise. */
void fighters_hit_cancel_try(Player *a, Player *b)
{
    Player *x, *y;
    if (D_80242F04) {
        x = a;
        y = b;
    } else {
        x = b;
        y = a;
    }
    fighter_hit_cancel_try(x, y);
    fighter_hit_cancel_try(y, x);
}

long long fighter_cancel_step(Player *, Player *);

void fighters_cancel_step(Player *a, Player *b)
{
    Player *x, *y;
    if (D_80242F04) {
        x = a;
        y = b;
    } else {
        x = b;
        y = a;
    }
    fighter_cancel_step(x, y);
    fighter_cancel_step(y, x);
}

void fighter_partner_move_start_maybe(Player *, Player *);
void fighter_move_advance(Player *, Player *);

void fighters_move_advance(Player *a, Player *b)
{
    Player *x, *y;
    s32 f1, f0;

    if (D_80242F04) {
        x = a;
        y = b;
    } else {
        x = b;
        y = a;
    }
    f1 = 0;
    if (x->move_rec != 0)
        f1 = x->anim_frame >= x->move_frame;
    f0 = 0;
    if (y->move_rec != 0)
        f0 = y->anim_frame >= y->move_frame;
    if (f1 != 0 && x->transition == 0x20) {
        fighter_partner_move_start_maybe(y, x);
        fighter_move_advance(y, x);
        fighter_move_advance(x, y);
    } else {
        if (f0 != 0 && y->transition == 0x20)
            fighter_partner_move_start_maybe(x, y);
        fighter_move_advance(x, y);
        fighter_move_advance(y, x);
    }
}

void move_prop_effects(Player *);

void fighters_move_prop_effects(Player *a, Player *b)
{
    move_prop_effects(a);
    move_prop_effects(b);
}

u32 isqrt(u32 n);

void fighter_opponent_dist_update(void)
{
    s32 i;
    s32 *pl[2] = { (s32 *)D_8029F434, (s32 *)(D_8029F434 + 0x1A60) };
    PosSave *base;
    PosSave *a;
    s32 *b;
    s32 dx;
    s32 dz;
    s32 s;

    i = 0;
    base = D_802A72D8;
loop:
    do {
        a = (PosSave *)(((1 - i) << 4) + (s32)base);
        s = i * 4;
        b = *(s32 **)((u8 *)pl + s);
        dx = a->x - b[0];
        dz = a->z - b[2];
        i++;
        *(u32 *)(D_80243598 + s) = isqrt(dx * dx + dz * dz);
        if (i < 2)
            goto loop;
    } while (0);
}

/* Read the pad words at 0x1F083140 (and the console word at 0x1F083380), keep the pressed and released edges, and
   for each of the two slots build a 16-bit button word with auto-repeat bits (every 4 frames after 0x14 held
   frames). */
void input_read(void)
{
    s32 sp[2];      /* pad word of each slot */
    s32 pad[4];     /* unused */
    s32 pad_now;
    s32 changed;
    s32 i;
    s32 v;
    s32 bits;
    s32 old;
    s32 bit;
    u16 acc;        /* never initialised in the original: 16 shifts per slot flush it */
    s32 raw;
    u16 edge;
    u16 held;       /* copy of raw, shifted out bit by bit */
    s32 cnt;

    pad_now = *(volatile u16 *)H8_RAM(0x3380) & 0x807C;
    changed = D_802434C4 ^ pad_now;
    D_802434F4 = changed & pad_now;
    D_802434E8 = changed & ~pad_now;
    D_802434C4 = pad_now;
    if (D_802434BE != 0) {
        if (*(s16 *)D_8024356A >= 4 + ((pad_now << 8) & 0xFF) && (*(s16 *)D_8024356A < 6 || *(s16 *)D_8024356A == 7)) {
            /* per slot, port select D_80243BE0 (+ chosen character parity when the mode D_80243BE8 is 3) */
            for (i = 0; i < 2; i++) {
                do {
                    if (*(s32 *)(D_80243BE8 + i * 4) == 3) {
                        s32 *q = (s32 *)(char_select + i * 4);
                        v = (*(s32 *)(D_80243BE0 + i * 4) + q[8]) & 1;
                        sp[i] = *(volatile u16 *)(v * 4 + i * 2 + H8_RAM(0x3140));
                    } else {
                        v = *(s32 *)(D_80243BE0 + i * 4);
                        sp[i] = *(volatile u16 *)(v * 4 + i * 2 + H8_RAM(0x3140));
                    }
                } while (0);
            }
        } else {
            sp[0] = *(volatile u16 *)H8_RAM(0x3140);
            sp[1] = *(volatile u16 *)H8_RAM(0x3142) & 0xFFFF;
        }
#ifdef PORT_PS1
        /* But to choose a fighter and to fight, the partners of a side both have a hand on it: menus, continue, name,
           handicap and stage of VS BATTLE. */
        for (i = 0; i < 2; i++) {
            if (*(s16 *)D_8024356A == 5 ? port_vs && ((s32 *)char_select)[0x78 / 4 + i] == 2
                                        : !(*(s16 *)D_8024356A == 4 && (&human_players_maybe)[i] != 0))
                sp[i] = *(volatile u16 *)(i * 2 + H8_RAM(0x3140)) | *(volatile u16 *)(i * 2 + H8_RAM(0x3144));
        }
#endif
        sp[0] |= (*(volatile u16 *)H8_RAM(0x3140) | *(volatile u16 *)H8_RAM(0x3144)) & 0x8000;
        sp[1] |= (*(volatile u16 *)H8_RAM(0x3142) | *(volatile u16 *)H8_RAM(0x3146)) & 0x8000;
        bits = *(volatile u16 *)H8_RAM(0x3140) >> 15;
        if (*(volatile u16 *)H8_RAM(0x3142) & 0x8000) {
            bits |= 2;
        }
        if (*(volatile u16 *)H8_RAM(0x3144) & 0x8000) {
            bits |= 4;
        }
        if (*(volatile u16 *)H8_RAM(0x3146) & 0x8000) {
            bits |= 8;
        }
        old = D_80243BD8;
        D_80243BD8 = bits;
        D_80243BDC = (old ^ bits) & bits;
    } else {
        sp[0] = *(volatile u16 *)H8_RAM(0x3140);
        sp[1] = *(volatile u16 *)H8_RAM(0x3142) & 0xFFFF;
    }
    for (i = 0; i < 2; i++) {
        raw = sp[i];
        held = raw;
        *(s32 *)((u8 *)pad_pressed + i * 4) = (*(s32 *)((u8 *)pad_held_maybe + i * 4) ^ raw) & raw;
        *(s32 *)((u8 *)pad_held_maybe + i * 4) = raw;
        edge = *(u16 *)((u8 *)pad_pressed + i * 4);
        /* hold counters D_802A72F8[slot][bit]: auto-repeat after 0x14 frames, every 4 frames */
        for (bit = 0; bit < 16; bit++) {
            acc <<= 1;
            if (!(held & 0x8000)) {
                *(u16 *)(D_802A72F8 + i * 32 + bit * 2) = 0;
            } else if (edge & 0x8000) {
                *(u16 *)(D_802A72F8 + i * 32 + bit * 2) = 1;
                acc |= 1;
            } else {
                cnt = *(u16 *)(D_802A72F8 + i * 32 + bit * 2) + 1;
                *(u16 *)(D_802A72F8 + i * 32 + bit * 2) = cnt;
                if ((u16)cnt >= 0x14 && !(*(volatile u16 *)(D_802A72F8 + i * 32 + bit * 2) & 3)) {
                    acc |= 1;
                }
            }
            held <<= 1;
            edge <<= 1;
        }
        *(s32 *)((u8 *)&D_80243538 + i * 4) = acc;
    }
}

void input_state_clear(void)
{
    D_802434E8 = 0;
    D_802434F4 = 0;
    D_802434C4 = 0;
    *(s32 *)p2_pad_held_maybe = 0;
    *(s32 *)pad_held_maybe = 0;
    *(s32 *)D_80243544 = 0;
    *(s32 *)pad_pressed = 0;
    D_8024353C = 0;
    D_80243538 = 0;
}

s32 rom_read_sync(u32 dest, u32 addr, s32 len);
void move_props_hit_damage_add(Move *pl);
extern char D_80010340[];
/* Key of the protection (0x1FB00000): the address &D_80242E90[1] as a number. */
extern u8 KEY_80242E94[];
SYM_ABSOLUTE(KEY_80242E94, 0x80242E94);

/* Once at start-up, read the packed move data through the protected ROM window and turn the move tables' indices
   into pointers. */
void moves_init(void)
{
#ifdef PORT_PS1
    if (D_80242E90[0] == 0) {
        moves_ps1_init();
        D_80242E90[0] = 1;
    }
#else
    u8 tmp[8];   /* 4 bytes read back after each ROM fetch */
    u32 buf[0x393C];   /* ROM window copied to the stack: 8-byte entries indexed by animation number */
    u32 base;
    u32 raw;
    s32 i;
    Move *m;
    u32 a;

    if (D_80242E90[0] == 0) {
        *(volatile u16 *)0x1FB80000 = *(u16 *)vsync_stamp;
        *(volatile u32 *)0x1FB00000 = ((u32)KEY_80242E94 & 0xDA00ADAD) | 0x4C0000;
        *(volatile u32 *)0x1FB00000 = (u32)D_80010340 ^ 0x55555555;
        *(volatile u32 *)0x1FB00000;
        raw = *(volatile u32 *)0x1FB80000 & 0xFFFF;
        raw += 0xE678B;
        rom_read_sync((u32)buf, 0x3000000, 0xE4F0);
        base = raw + 0x70000000;
        for (i = 0; i < 7326; i++) {
            m = &moves[i];
            a = buf[m->anim * 2];
            switch (a & 0xF0000000) {
            case 0x90000000:
                a += base;
                break;
            case 0xA0000000:
                a += 0x63000000;
                break;
            case 0xB0000000:
                break;
            }
            m->anim = a;
            rom_read_sync((u32)tmp, a, 4);
            m->frames = tmp[0];
            m->cancels = (u32)cancels + m->cancels * 14;
            if (m->props == -1) {
                m->props = 0;
            } else {
                m->props = (u32)move_props + m->props * 4;
                move_props_hit_damage_add(m);
            }
            if (m->list_u16 == -1) {
                m->list_u16 = 0;
            } else {
                m->list_u16 = (u32)move_u16_lists + m->list_u16 * 2;
            }
        }
        D_80242E90[0] = 1;
    }
#endif
}

/* Fills the player's slot of move_ptrs from its character's table (move_index_by_char). */
void move_ptrs_fill(Player *p)
{
#ifdef PORT_PS1
    moves_ps1_fill_slot(p->slot, p->table);
#else
    s32 i = 0;
    Move **d = move_ptrs[p->slot];
    u16 *s = move_index_by_char[p->table];
    do {
        *d++ = &moves[*s++];
        i++;
    } while (i < 5515);
    char_data_ptrs[p->slot] = move_ptrs[p->slot];
#endif
}

/* Move of logical number n for the player (its slot of move_ptrs). */
Move *move_ptr_get(Player *p, s16 n)
{
#ifdef PORT_PS1
    return (Move *)moves_ps1_get(p->slot, (u16)n);
#else
    return char_data_ptrs[p->slot][n];
#endif
}

Move *char_block_move_get_maybe(Player *p)
{
#ifdef PORT_PS1
    if (p->charno == 0x27)
        return (Move *)moves_ps1_get(p->slot, 0x4A4C / 4);
    return (Move *)moves_ps1_get(p->slot, 0x4A48 / 4);
#else
    if (p->charno == 0x27)
        return char_data_ptrs[p->slot][0x4A4C / 4];
    return char_data_ptrs[p->slot][0x4A48 / 4];
#endif
}

s32 throw_move_no_38_get(void)
{
    return 0x38;
}

s32 throw_move_no_4e_get(void)
{
    return 0x4E;
}

s32 laser_move_no_1449_get(void)
{
    return 0x1449;
}

s32 laser_move_no_1448_get(void)
{
    return 0x1448;
}

s32 laser_move_no_1292_get(void)
{
    return 0x1292;
}

s32 move_no_1293_get_maybe(void)
{
    return 0x1293;
}

s32 laser_move_no_1294_get(void)
{
    return 0x1294;
}

s32 move_no_1295_get_maybe(void)
{
    return 0x1295;
}

s32 move_no_12f4_get_maybe(void)
{
    return 0x12f4;
}

s32 move_no_158b_get_maybe(void)
{
    return 0x158b;
}

void move_ptrs_fill(Player *);

void fighters_move_ptrs_fill(Player *a, Player *b)
{
    move_ptrs_fill(a);
    move_ptrs_fill(b);
}

s16 fighter_move_key(s16 n)
{
#ifdef PORT_PS1
    if (n > PORT_TABLE_GON)
        n = PORT_TABLE_GON;
#else
    if (n > 0x20)
        n = 0x20;
#endif
    return n;
}

s32 laser_move_no_1252_get(void)
{
    return 0x1252;
}

s32 laser_move_no_1253_get(void)
{
    return 0x1253;
}

s32 laser_move_no_1254_get(void)
{
    return 0x1254;
}

s32 laser_move_no_144b_get(void)
{
    return 0x144B;
}

/* Tests whether the move list at logical number n (ends with FFFF) contains the animation anim. */
s32 pose_list_test(s32 anim, s16 n)
{
#ifdef PORT_PS1
    return moves_ps1_pose_list_test(anim, n);
#else
    s16 *p = (s16 *)(pose_lists + n * 2);
    s32 r = 0;
    u16 k;

    while (*p != -1) {
        k = *(u16 *)p;
        p++;
        if (anim == moves[(s16)k].anim) {
            r = 1;
            break;
        }
    }
    return r;
#endif
}

void move_props_hit_damage_add(Move *pl)
{
    u16 *p;
    HitEntry *e;
    HitEntry *f;
    s32 a;
    u16 k;
    u16 w;

    p = (u16 *)pl->props;
    if (*p != 0) {
        do {
            w = p[1];
            a = w & 0xFF;
            k = a;
            if ((w >> 8) == 0x18) {
                e = (HitEntry *)(hit_lists + pl->hits * 10);
                e->damage += a;
                if (e->cond != 0xFFFF) {
                    u32 end = 0xFFFF;
                    f = e;
                    do {
                        f->damage += k;
                        f++;
                    } while (f->cond != end);
                }
            }
            p += 2;
        } while (*p != 0);
    }
}

Move **char_data_ptr_get(s32 n)
{
    return char_data_ptrs[n];
}

Move *move_table_entry_get(s32 arg0) {
#ifdef PORT_PS1
    (void)arg0;
    return 0;
#else
    return &moves[arg0];
#endif
}

u16 fighter_move_index_get(void *a0, s16 a1)
{
#ifdef PORT_PS1
    (void)a0;
    (void)a1;
    return 0;
#else
    return move_index_by_char[FIELD(a0, s16, 0x18)][a1];
#endif
}

s32 laser_move_no_144c_get(void)
{
    return 0x144C;
}

s32 move_no_12f5_get_maybe(void)
{
    return 0x12f5;
}

/* Arcade program, 80167CF8 to 8016AEFC: scrolling tiles, select-screen texts, BIOS check, model of Unknown's wolf,
   tag change, sprites of the menus. */
#include "common.h"

s32 vram_task_add(s16 *, s32, s32);

/* Draw the two scrolling texture tiles of 0x11FC as four wrapped pieces (scroll from the camera angle and from 0x22) */
void draw_scrolling_tiles(Player *p)
{
    s16 rc[4];
    s32 i;
    ExtraTile *t;
    s32 dx, dy;
    s32 u0, v0, u1, v1;
    s32 a, b;
    u8 *cam;

    cam = stage_camera;
    for (i = 0; i < 2; i++) {
        {
            s32 off = i * 4;

            t = *(ExtraTile **)((u8 *)p + off + 0x11FC);
        }
        if (t != NULL) {
            u1 = p->unk_11E8 + t->x1;
            v1 = p->unk_11EA + t->y1;
            u0 = p->unk_11E8 + t->x0;
            v0 = p->unk_11EA + t->y0;
            {
                s32 q = ((-FIELD(cam, s32, 4) >> 6) & 0x3F) * t->w;

                if (q >= 0) {
                    dx = q / 64;
                } else {
                    dx = -q / 64;
                }
                dx &= 0x3F;
            }
            {
                s32 q = (((u8 *)p)[0x22] >> 2) * t->h;

                if (q < 0) {
                    dy = -q / 64;
                } else {
                    dy = q / 64;
                }
            }
            a = u1 + dx;
            b = v1 + dy;
            rc[0] = a;
            rc[1] = b;
            rc[2] = t->w - dx;
            rc[3] = t->h - dy;
            vram_task_add(rc, u0, v0);
            rc[0] = u1;
            rc[1] = b;
            rc[2] = dx;
            rc[3] = t->h - dy;
            vram_task_add(rc, u0 + t->w - dx, v0);
            rc[0] = a;
            rc[1] = v1;
            rc[2] = t->w - dx;
            rc[3] = dy;
            vram_task_add(rc, u0, v0 + t->h - dy);
            rc[0] = u1;
            rc[1] = v1;
            rc[2] = dx;
            rc[3] = dy;
            vram_task_add(rc, u0 + t->w - dx, v0 + t->h - dy);
        }
    }
}

void VectorNormalS(void *v0, void *v1);
void ApplyMatrixSV(void *m, void *v0, void *v1);
s32 vram_task_add(s16 *, s32, s32);

typedef struct {
    s16 vx, vy, vz, pad;
} SVec_80167F08;

typedef struct {
    s32 vx, vy, vz, pad;
} Vec_80167F08;

/* Pick one of 32 sprite cells from the angle between the model forward vector and the camera, and draw it at
   0x1210/0x1212 */
void draw_facing_icon(Player *p)
{
    s16 rc[4];
    Vec_80167F08 d;
    u8 pad[8];
    SVec_80167F08 fwd;
    SVec_80167F08 n;
    SVec_80167F08 r;
    u8 *cam;
    u32 dir;
    s32 col;
    s32 u;

    fwd = *(SVec_80167F08 *)D_80243234;
    cam = stage_camera;
    d.vx = FIELD(cam, s32, 0x14) - ((Bone *)p->unk_120C)->world.t[0];
    d.vy = FIELD(cam, s32, 0x18) - ((Bone *)p->unk_120C)->world.t[1];
    d.vz = FIELD(cam, s32, 0x1C) - ((Bone *)p->unk_120C)->world.t[2];
    VectorNormalS(&d, &n);
    ApplyMatrixSV(&((Bone *)p->unk_120C)->parent->world, &fwd, &r);
    dir = (((r.vx * n.vx + r.vy * n.vy + r.vz * n.vz) >> 17) + 8) & 0x1F;
    col = dir >> 3;
    u = (dir & 4) * 4;
    col = col * 4;
    rc[0] = *(u16 *)(col + p->unk_1204) + (p->unk_11E8 + u);
    rc[1] = *(u16 *)(col + p->unk_1204 + 2) + (p->unk_11EA + (dir & 3) * 12);
    rc[2] = 0x10;
    rc[3] = 0xC;
    vram_task_add(rc, p->unk_1210, p->unk_1212);
}

s32 vram_task_add(s16 *, s32, s32);

void fighter_scroll_tiles_vram_add(Player *arg0)
{
    s16 sp10[4];
    s32 var_s2;
    ExtraTile *temp_a2;
    void *var_s1;
    Player *base;

    base = arg0;
    var_s2 = 0;
    var_s1 = base;
    do {
        temp_a2 = (ExtraTile *)FIELD(var_s1, void *, 0x11FC);
        if (temp_a2 != NULL) {
            sp10[0] = base->unk_11E8 + temp_a2->x0;
            sp10[1] = base->unk_11EA + temp_a2->y0;
            sp10[2] = temp_a2->w;
            sp10[3] = temp_a2->h;
            vram_task_add(sp10, base->unk_11E8 + temp_a2->x1, base->unk_11EA + temp_a2->y1);
        }
        var_s2 += 1;
        var_s1 += 4;
    } while (var_s2 < 2);
}

void watchdog_clear_maybe(void);

/* Boot/test: when the H8 link is on (D_802434BE), writes the slot headers (2 sides or 1), resets the 28 slot words
   to 0xFFFF, then posts 0x3163 and waits for the H8 to clear it */
void h8_slots_init(void)
{
    u16 *p;
    s32 i;
    u16 n;
    u16 on;

    n = D_80243578[0];
    on = 0;
    if (n != 0)
        on = D_80243576 != 0;
    D_802434BE = on;
    if (D_802434BE == 0)
        return;
    if (n >= 2) {
        u16 *q;
        s32 k;

        *(u16 *)H8_RAM(0x3100) = 0x200;
        *(u16 *)H8_RAM(0x3102) = 0x100;
        *(u16 *)H8_RAM(0x3104) = 0x201;
        *(u16 *)H8_RAM(0x3106) = 0x101;
        q = (u16 *)H8_RAM(0x3108);
        {
            u16 v = 0xFFFF;

            k = 0x1B;
            do {
                *q = v;
                k--;
                do { q++; } while (0);
            } while (k >= 0);
        }
#ifdef PORT_PS1
        *(volatile u16 *)H8_RAM(0x30F0) = 0;
#else
        *(volatile u16 *)H8_RAM(0x30F0) = 0x3163;
#endif
        while (*(volatile u16 *)H8_RAM(0x30F0) != 0)
            watchdog_clear_maybe();
    } else if (n == 1) {
        *(u16 *)H8_RAM(0x3100) = 0x100;
        *(u16 *)H8_RAM(0x3102) = 0xFFFF;
        *(u16 *)H8_RAM(0x3104) = 0x101;
        *(u16 *)H8_RAM(0x3106) = 0xFFFF;
        p = (u16 *)H8_RAM(0x3108);
        {
            u16 v = 0xFFFF;

            i = 0x1B;
            do {
                *p = v;
                i--;
                do { p++; } while (0);
            } while (i >= 0);
        }
#ifdef PORT_PS1
        *(volatile u16 *)H8_RAM(0x30F0) = 0;
#else
        *(volatile u16 *)H8_RAM(0x30F0) = 0x3163;
#endif
        while (*(volatile u16 *)H8_RAM(0x30F0) != 0)
            watchdog_clear_maybe();
    }
}

void text_printf();
s32 draw_text_scaled(s32, s32, s32, s32, s32, s32);
s32 rand(void);
extern s32 X_tab_801682B0[] ALIAS("D_8019FABC");

typedef struct {
    u8 pad[0x78];
    s32 rounds;
} Sel_801682B0;

/* The cabinet calls its two seats LEFT PLAYER and RIGHT PLAYER, after their place at the controls. */
#ifdef PORT_PS1
#define SEAT_NAME(side, mate) ((s32)port_seat_name(side, mate))
#else
#define SEAT_NAME(side, mate) (((s32 *)D_8019FA9C)[mate])
#endif

/* Print the texts of a side on the select screen (labels at the positions of D_8019FAAC/FAB4/FABC, pick and side
   texts) */
void draw_side_select_texts(s32 side)
{
    char *pick_txt[2];
#ifndef PORT_PS1
    char *side_txt[2];
#endif
    s32 ch;
    s32 t;
    u8 *sel;

    if (D_802434BE == 0) {
        return;
    }
    pick_txt[0] = D_8024323C;
    pick_txt[1] = D_80243244;
    {
        u8 *tb = char_select;
        sel = side * 4 + tb;
    }
    if (FIELD(sel, s32, 0x78) >= 2) {
        return;
    }
    if (((s32 *)D_80243BE8)[side] == 3) {
        t = (FIELD(sel, s32, 0x20) + ((s32 *)D_80243BE0)[side]) & 1;
    } else {
        t = ((s32 *)D_80243BE0)[side] & 1;
    }
    ch = t;
#ifdef PORT_PS1
    if (!port_vs)                       /* its pictures of the teams show it */
#endif
    text_printf(D_80029850, 1, ((s32 *)D_8019FAAC)[side], 0x190);
    if (*(s32 *)vsync_stamp & 0x30) {
        draw_text_scaled(SEAT_NAME(side, ch), ((s32 *)D_8019FAA4)[side], 0x1B8, 0, 0, 0x14);
    }
#ifdef PORT_PS1
    if (!port_vs)
#endif
    text_printf(D_80029860, 1, ((s32 *)D_8019FAB4)[side], 0x1A4, pick_txt[((Sel_801682B0 *)(char_select + side * 4))->rounds]);
    if (((s32 *)D_80243BE8)[side] == 3) {
        return;
    }
#ifdef PORT_PS1
    text_printf("%c%H%V%s", 5, X_tab_801682B0[side], port_vs ? 0x188 : 0x12C, port_seat_name(side, ch ^ 1));
    if (*(s32 *)vsync_stamp & 0x40)
        text_printf("%c%H%VPUSH %cSTART", 6, X_tab_801682B0[side], port_vs ? 0x19C : 0x140, rand() & 7);
    else
        text_printf(D_800298AC, 6, X_tab_801682B0[side] + 0x1E, port_vs ? 0x19C : 0x140);
#else
    side_txt[0] = D_8024324C;
    side_txt[1] = D_80243254;
    if (ch == 0) {
        text_printf(D_80029874, 5, X_tab_801682B0[side] - 8, 0x12C);
    } else {
        text_printf(D_80029888, 5, X_tab_801682B0[side] + 8, 0x12C);
    }
    if (*(s32 *)vsync_stamp & 0x40) {
        text_printf(D_8002989C, 6, X_tab_801682B0[side], 0x140, rand() & 7, side_txt[ch ^ 1]);
    } else {
        text_printf(D_800298AC, 6, X_tab_801682B0[side] + 0x1E, 0x140, side_txt[ch ^ 1]);
    }
#endif
}

s32 draw_text_scaled(s32, s32, s32, s32, s32, s32);

/* For both sides in state 3, count down the name-tag timer and draw the name (blinking on bits 0x30) */
void blink_side_name_tags(void)
{
    s32 *timer;
    s32 off;
    s32 side;
#ifndef PORT_PS1
    s32 *names;
#endif
    u8 *pick;
    s32 *pal;
    s32 *mode;
    s32 three;

    if (D_802434BE == 0) {
        return;
    }
    do {
        side = 0;
        three = 3;
    } while (0);
#ifndef PORT_PS1
    names = (s32 *)D_8019FA9C;
#endif
    off = 0;
    pal = (s32 *)D_80243BE0;
    pick = char_select;
    mode = (s32 *)D_80243BE8;
    do {
        if (*(u16 *)((side << 1) + (u32)&human_players_maybe) != 0) {
            if (*mode == three) {
                timer = (s32 *)((u8 *)&D_80243BF0 + off);
                if (*timer > 0) {
                    if (*timer & 0x30) {
                        draw_text_scaled(SEAT_NAME(side, (FIELD(pick, s32, 0x20) + *pal) & 1), *(s32 *)(D_8019FAA4 + off), 0x6E, 0, 0, 0x14);
                    }
                    *timer = *timer - 1;
                }
            }
        }
        off += 4;
        pal++;
        pick += 4;
        side++;
        mode++;
    } while (side < 2);
}

void sound_slot_release(s32 arg0);
void sound_slot_play(s32 arg0, s32 arg1);
void select_wait_timer_set_maybe(void);

/* For both sides, play the sound 0x130 once per new D_80243BDC bit (side, side + 2) and mark it in D_80243BE8 */
void notify_side_flags_once(void)
{
    s32 i;
    s32 one;
    u8 *tbl;
    s32 *flags;
    s32 *mode;
    s32 off;

    i = 0;
    tbl = char_select;
    one = 1;
    flags = (s32 *)D_80243BE8;
    mode = (s32 *)D_80243BE0;
    off = i;
    do {
        if (FIELD(off + (u32)tbl, s32, 0x78) < 2 && *(u16 *)((i << 1) + (u32)&human_players_maybe) != 0) {
            if (*mode != 0) {
                if (!(*flags & 1) && (D_80243BDC & (one << i))) {
                    sound_slot_release(0);
                    sound_slot_play(0x130, 0);
                    select_wait_timer_set_maybe();
                    *flags |= 1;
                }
            }
            if (*mode != one && !(*flags & 2) && (D_80243BDC & (one << (i + 2)))) {
                sound_slot_release(0);
                sound_slot_play(0x130, 0);
                select_wait_timer_set_maybe();
                *flags |= 2;
            }
        }
        flags++;
        mode++;
        i++;
        off += 4;
    } while (i < 2);
}

void watchdog_clear_maybe(void);

/* Test mode: resets the 30 H8 slot words to 0xFFFF, then posts 0x3163 and waits for the H8 to clear it */
void h8_slots_reset_sync(void)
{
    u16 *p;
    s32 i;

    if (D_80243578[0] < 2)
        return;
    *(u16 *)H8_RAM(0x3100) = 0x200;
    *(u16 *)H8_RAM(0x3102) = 0x100;
    p = (u16 *)H8_RAM(0x3104);
    {
        u16 v = 0xFFFF;

        i = 0x1D;
        do {
            *p = v;
            i--;
            do { p++; } while (0);
        } while (i >= 0);
    }
#ifdef PORT_PS1
    *(volatile u16 *)H8_RAM(0x30F0) = 0;
#else
    *(volatile u16 *)H8_RAM(0x30F0) = 0x3163;
#endif
    while (*(volatile u16 *)H8_RAM(0x30F0) != 0)
        watchdog_clear_maybe();
}

void side_name_blink_reset_pair(void)
{
    if (D_802434BE != 0) {
        D_80243BF0 = 0x12C;
        D_80243BF4 = 0x12C;
    }
}

void side_name_blink_reset(s32 arg0)
{
    s32 i;

    if (D_802434BE != 0) {
        i = arg0 << 2;
        *(s32 *)(i + (u32)&D_80243BF0) = 0x12C;
    }
}

/* Set the two per-side select states from bit (side + 2) of D_80243BDC */
void init_side_select_state(s32 side)
{
    s32 mask = 1 << (side + 2);
    if ((D_80243BDC & mask) != 0) {
        s32 o = side * 4;
        *(s32 *)(o + (u32)D_80243BE0) = 1;
        *(s32 *)(o + (u32)D_80243BE8) = 2;
    } else {
        s32 o = side * 4;
        *(s32 *)(o + (u32)D_80243BE0) = 0;
        *(s32 *)(o + (u32)D_80243BE8) = 1;
    }
}

/* MD4 of n words at buf, already padded (unlike the standard, round 3 takes the words in the order of round 2);
   returns the 4-word digest in D_80354050 */
#define MD4_F(x, y, z) (((x) & (y)) | (~(x) & (z)))
#define MD4_G(x, y, z) (((x) & ((y) | (z))) | ((y) & (z)))
#define MD4_H(x, y, z) ((x) ^ (y) ^ (z))
#define MD4_ROTL(v, s) (((v) << (s)) | ((v) >> (32 - (s))))

#ifndef PORT_PS1
u32 *md4_digest(s32 n, u32 *buf)
{
    s32 i;
    u32 a;
    u32 b;
    u32 c;
    u32 d;
    u32 aa;
    u32 bb;
    u32 cc;
    u32 dd;
    u32 x0;
    u32 x1;
    u32 x2;
    u32 x3;
    u32 x4;
    u32 x5;
    u32 x6;
    u32 x7;
    u32 x9;
    u32 x10;
    u32 x11;
    u32 x12;
    u32 x13;
    u32 x14;
    u32 x15;
    u32 x8;

    a = 0x67452301;
    b = 0xEFCDAB89;
    c = 0x98BADCFE;
    d = 0x10325476;
    for (i = 0; i < n / 16; i++) {
        x0 = buf[i * 16];
        x1 = buf[i * 16 + 1];
        x2 = buf[i * 16 + 2];
        x3 = buf[i * 16 + 3];
        x4 = buf[i * 16 + 4];
        x5 = buf[i * 16 + 5];
        x6 = buf[i * 16 + 6];
        x7 = buf[i * 16 + 7];
        x8 = buf[i * 16 + 8];
        x9 = buf[i * 16 + 9];
        x10 = buf[i * 16 + 10];
        x11 = buf[i * 16 + 11];
        x12 = buf[i * 16 + 12];
        x13 = buf[i * 16 + 13];
        x14 = buf[i * 16 + 14];
        x15 = buf[i * 16 + 15];
        aa = a;
        bb = b;
        cc = c;
        dd = d;
        a = MD4_ROTL(a + MD4_F(b, c, d) + x0, 3);
        d = MD4_ROTL(d + MD4_F(a, b, c) + x1, 7);
        c = MD4_ROTL(c + MD4_F(d, a, b) + x2, 11);
        b = MD4_ROTL(b + MD4_F(c, d, a) + x3, 19);
        a = MD4_ROTL(a + MD4_F(b, c, d) + x4, 3);
        d = MD4_ROTL(d + MD4_F(a, b, c) + x5, 7);
        c = MD4_ROTL(c + MD4_F(d, a, b) + x6, 11);
        b = MD4_ROTL(b + MD4_F(c, d, a) + x7, 19);
        a = MD4_ROTL(a + MD4_F(b, c, d) + x8, 3);
        d = MD4_ROTL(d + MD4_F(a, b, c) + x9, 7);
        c = MD4_ROTL(c + MD4_F(d, a, b) + x10, 11);
        b = MD4_ROTL(b + MD4_F(c, d, a) + x11, 19);
        a = MD4_ROTL(a + MD4_F(b, c, d) + x12, 3);
        d = MD4_ROTL(d + MD4_F(a, b, c) + x13, 7);
        c = MD4_ROTL(c + MD4_F(d, a, b) + x14, 11);
        b = MD4_ROTL(b + MD4_F(c, d, a) + x15, 19);
        a = MD4_ROTL(a + MD4_G(b, c, d) + x0 + 0x5A827999, 3);
        d = MD4_ROTL(d + MD4_G(a, b, c) + x4 + 0x5A827999, 5);
        c = MD4_ROTL(c + MD4_G(d, a, b) + x8 + 0x5A827999, 9);
        b = MD4_ROTL(b + MD4_G(c, d, a) + x12 + 0x5A827999, 13);
        a = MD4_ROTL(a + MD4_G(b, c, d) + x1 + 0x5A827999, 3);
        d = MD4_ROTL(d + MD4_G(a, b, c) + x5 + 0x5A827999, 5);
        c = MD4_ROTL(c + MD4_G(d, a, b) + x9 + 0x5A827999, 9);
        b = MD4_ROTL(b + MD4_G(c, d, a) + x13 + 0x5A827999, 13);
        a = MD4_ROTL(a + MD4_G(b, c, d) + x2 + 0x5A827999, 3);
        d = MD4_ROTL(d + MD4_G(a, b, c) + x6 + 0x5A827999, 5);
        c = MD4_ROTL(c + MD4_G(d, a, b) + x10 + 0x5A827999, 9);
        b = MD4_ROTL(b + MD4_G(c, d, a) + x14 + 0x5A827999, 13);
        a = MD4_ROTL(a + MD4_G(b, c, d) + x3 + 0x5A827999, 3);
        d = MD4_ROTL(d + MD4_G(a, b, c) + x7 + 0x5A827999, 5);
        c = MD4_ROTL(c + MD4_G(d, a, b) + x11 + 0x5A827999, 9);
        b = MD4_ROTL(b + MD4_G(c, d, a) + x15 + 0x5A827999, 13);
        a = MD4_ROTL(a + MD4_H(b, c, d) + x0 + 0x6ED9EBA1, 3);
        d = MD4_ROTL(d + MD4_H(a, b, c) + x4 + 0x6ED9EBA1, 9);
        c = MD4_ROTL(c + MD4_H(d, a, b) + x8 + 0x6ED9EBA1, 11);
        b = MD4_ROTL(b + MD4_H(c, d, a) + x12 + 0x6ED9EBA1, 15);
        a = MD4_ROTL(a + MD4_H(b, c, d) + x1 + 0x6ED9EBA1, 3);
        d = MD4_ROTL(d + MD4_H(a, b, c) + x5 + 0x6ED9EBA1, 9);
        c = MD4_ROTL(c + MD4_H(d, a, b) + x9 + 0x6ED9EBA1, 11);
        b = MD4_ROTL(b + MD4_H(c, d, a) + x13 + 0x6ED9EBA1, 15);
        a = MD4_ROTL(a + MD4_H(b, c, d) + x2 + 0x6ED9EBA1, 3);
        d = MD4_ROTL(d + MD4_H(a, b, c) + x6 + 0x6ED9EBA1, 9);
        c = MD4_ROTL(c + MD4_H(d, a, b) + x10 + 0x6ED9EBA1, 11);
        b = MD4_ROTL(b + MD4_H(c, d, a) + x14 + 0x6ED9EBA1, 15);
        a = MD4_ROTL(a + MD4_H(b, c, d) + x3 + 0x6ED9EBA1, 3);
        d = MD4_ROTL(d + MD4_H(a, b, c) + x7 + 0x6ED9EBA1, 9);
        c = MD4_ROTL(c + MD4_H(d, a, b) + x11 + 0x6ED9EBA1, 11);
        b = MD4_ROTL(b + MD4_H(c, d, a) + x15 + 0x6ED9EBA1, 15);
        a += aa;
        b += bb;
        c += cc;
        d += dd;
    }
    ((u32 *)D_80354050)[0] = a;
    ((u32 *)D_80354050)[1] = b;
    ((u32 *)D_80354050)[2] = c;
    ((u32 *)D_80354050)[3] = d;
    return (u32 *)D_80354050;
}
#endif

#undef MD4_F
#undef MD4_G
#undef MD4_H
#undef MD4_ROTL

s32 printf(char *fmt, ...);
u32 *md4_digest(s32 n, u32 *buf);

/* MD4 of two areas of the BIOS ROM (0x20010 bytes at 0x1FC00000, 0x3C00 bytes at 0x1FC20400) checked against the
   expected digests; returns 1 on a mismatch */
s32 bios_rom_check(void)
{
#ifdef PORT_PS1
    return 0;
#else
    u32 buf[0x8014];
    u32 *src;
    u32 *dst;
    u32 *digest;
    s32 i;
    s32 n;
    u32 bits;
    u32 pad;

    for (i = 0; i <= 0x8003; i++) {
        buf[i] = ((u32 *)0x1FC00000)[i];
    }
    {
        u32 *end = &buf[0x8004];
        *end = 0x10000000;
    }
    n = 0x8005;
    {
        u32 pad;

        i = 0;
        pad = 14 - (n & 0xF);
        for (; i < pad; i++) {
            buf[n++] = 0;
        }
    }
    buf[n++] = 0;
    bits = 0x100080;
    buf[n++] = bits;
    printf(D_800298BC, n, bits);
    digest = md4_digest(n, buf);
    if (digest[0] != D_8019FAC4[0] || digest[1] != D_8019FAC4[1] || digest[2] != D_8019FAC4[2] ||
        digest[3] != D_8019FAC4[3]) {
        printf(D_800298DC, digest[0], digest[1], digest[2], digest[3], D_8019FAC4[0], D_8019FAC4[1],
               D_8019FAC4[2], D_8019FAC4[3]);
        return 1;
    }
    i = 0;
    dst = buf;
    src = (u32 *)0x1FC20400;
    for (; i < 0xF00; i++) {
        *dst++ = *src++;
    }
    buf[0xF00] = 0x10000000;
    n = 0xF01;
    {
        u32 pad;

        i = 0;
        pad = 14 - (n & 0xF);
        for (; i < pad; i++) {
            buf[n++] = 0;
        }
    }
    buf[n++] = 0;
    bits = 0x1E000;
    buf[n++] = bits;
    printf(D_80029908, n, bits);
    digest = md4_digest(n, buf);
    if (digest[0] != D_8019FAD4[0] || digest[1] != D_8019FAD4[1] || digest[2] != D_8019FAD4[2] ||
        digest[3] != D_8019FAD4[3]) {
        printf(D_80029928, digest[0], digest[1], digest[2], digest[3], D_8019FAD4[0], D_8019FAD4[1],
               D_8019FAD4[2], D_8019FAD4[3]);
        return 1;
    }
    printf(D_80029954);
    return 0;
#endif
}

void fighter_character_set(void *arg0, s32 arg1, s32 arg2);
void player_select_cfg_load(s32 arg0);
void select_char_tex_load(s32 arg0);
void fighter_model_reload(s32 arg0);
void fighter_slot_setup(s32 arg0);
void vec3_rotate_y(s32 arg0, void *arg1, void *arg2);

typedef struct {
    s32 w[4];
} Quad4_801694A8;

static inline void copy_pose_801694A8(void)
{
    s32 vec[4];
    s32 out[3];
    Player *dst;
    Player *src;
    s32 angle;

    *(Quad4_801694A8 *)vec = *(Quad4_801694A8 *)D_80029964;
    dst = &player_5;
    {
        /* the four players precede player_5 (4 * 0x1A60 = 0x6980) */
        s32 offset = D_80243C00[0] * 0x1A60;
        u8 *player_base = (u8 *)dst - 0x6980;
        src = (Player *)(offset + player_base);
    }
    angle = AS(u16, src->rot);
    AS(u16, dst->rot) = angle;
    vec3_rotate_y(((s16)angle) >> 4, vec, out);
    dst->cur[0] = src->cur[0] + out[0];
    dst->cur[1] = src->cur[1] + out[1];
    dst->cur[2] = src->cur[2] + out[2];
}

/* same as copy_pose_801694A8, and clears the word 0x11D4 of player_5 */
static inline void copy_pose_clear_801694A8(void)
{
    s32 vec[4];
    s32 out[3];
    Player *dst;
    Player *src;
    s32 angle;

    dst = &player_5;
    {
        s32 idx = *(volatile s32 *)D_80243C00;
        s32 offset = idx * 0x1A60;
        u8 *player_base = (u8 *)dst - 0x6980;
        src = (Player *)(offset + player_base);
    }
    *(volatile s32 *)((u8 *)dst + 0x11D4) = 0;
    *(Quad4_801694A8 *)vec = *(Quad4_801694A8 *)D_80029964;
    angle = AS(u16, src->rot);
    AS(u16, dst->rot) = angle;
    vec3_rotate_y(((s16)angle) >> 4, vec, out);
    dst->cur[0] = src->cur[0] + out[0];
    dst->cur[1] = src->cur[1] + out[1];
    dst->cur[2] = src->cur[2] + out[2];
}

/* Load the model of the special character (Unknown's wolf) into the fifth player record and place it twice on the
   selected side */
void player5_special_char_load(s32 side)
{
#ifdef PORT_PS1
    /* The PS1 has no memory for Unknown's wolf (player_5, stage_file, stage_packets): it is not loaded. */
    return;
#endif
    D_802DDC48[0] = (s32)stage_file;
    fighter_character_set(&player_5, 0x21, 7);
    player_select_cfg_load(4);
    select_char_tex_load(4);
    fighter_model_reload(4);
    fighter_slot_setup(4);
    D_80243C00[0] = side;
    copy_pose_801694A8();
    copy_pose_clear_801694A8();
}

void vec3_rotate_y(s32 arg0, void *arg1, void *arg2);
s32 rand(void);

typedef struct {
    s32 w[4];
} Quad4_8016968C;

/* Copy the rotation of src to dst, ease dst angle and position toward src (+ rotated D_80029974 offset, kept in
   D_80354060) and add a random sine wobble */
void actor_follow_ease(Player *src, Player *dst)
{
    s32 vec[4];
    s32 out[3];
    s32 i;
    s32 j;
    s32 row;
    s32 o;
    s32 d;
    u16 angle;
    u16 *tbl;

    *(Quad4_8016968C *)vec = *(Quad4_8016968C *)D_80029974;
    if (pause_request_maybe == 0 && fight_freeze_maybe == 0) {
        for (i = 0, row = 0; i < 3; i++, row += 6) {
            for (j = 0, o = row; j < 3; o += 2, j++) {
                *(u16 *)((u8 *)dst + o + 0x528) = *(u16 *)((u8 *)src + o + 0x528);
            }
        }
        angle = AS(u16, src->rot);
        D_80243BF8[0] = angle;
        d = (s16)angle - dst->rot;
        AS(u16, dst->rot) = AS(u16, dst->rot) + d / 32;
        vec3_rotate_y(dst->rot >> 4, (Vec3 *)vec, (Vec3 *)out);
        D_80354060[0] = src->cur[0] + out[0];
        D_80354060[1] = src->cur[1] + out[1];
        D_80354060[2] = src->cur[2] + out[2];
        dst->cur[0] += (D_80354060[0] - dst->cur[0]) / 6;
        dst->cur[1] += (D_80354060[1] - dst->cur[1]) / 8;
        dst->cur[2] += (D_80354060[2] - dst->cur[2]) / 8;
        D_80243BFC += 0x40;
        tbl = (u16 *)sin_table;
        {
            s32 k = (((D_80243BFC + (rand() & 0x3F)) / 2) & 0xFFF) + 0x400;
            dst->cur[0] += (s16)((s16)tbl[k] / 192);
        }
        dst->cur[1] += (s16)((s16)tbl[(D_80243BFC + (rand() & 0x3F)) & 0xFFF] / 192);
        dst->cur[2] += (s16)((s16)tbl[((D_80243BFC + (rand() & 0x3F)) / 2) & 0xFFF] / 192);
    }
}

void CompMatrix(void *m0, void *m1, void *m2);
void actor_follow_ease(Player *src, Player *dst);

typedef struct {
    s32 w[8];
} Mtx_80169968;

static inline void nodes_world_80169968(u8 *p)
{
    Mtx_80169968 *scratch;
    u8 *loc;   /* node local matrices, stride 0x50 */
    s32 i;
    Mtx_80169968 *world;   /* node world matrices (+0x24 of the node), parent pointer at +0x24 */
    u8 *flag;

    scratch = (Mtx_80169968 *)0x1F800140;
    loc = p + 0xA54;
    i = 0;
    world = (Mtx_80169968 *)(p + 0xA78);
    flag = p;
    *(Mtx_80169968 *)0x1F800100 = *(Mtx_80169968 *)D_802DDC68;
    *(Mtx_80169968 *)0x1F800120 = *(Mtx_80169968 *)D_802DDC88;
    do {
        if (FIELD(flag, s32, 0x578) != 0) {
            CompMatrix(FIELD(world, u8 *, 0x24) + 0x24, loc + 4, scratch);
            *world = *scratch;
        }
        flag += 0x34;
        i++;
        world = (Mtx_80169968 *)((u8 *)world + 0x50);
        loc += 0x50;
    } while (i < 0x12);
}

/* Copy a model pose (actor_follow_ease, then the 18 node rotations) into the fifth player record and rebuild its
   world matrices */
void player5_follow_update_maybe(u8 *src)
{
#ifdef PORT_PS1
    return;
#endif
    Player *dst;
    s32 i;
    s32 off;

    dst = &player_5;
    actor_follow_ease(src, (u8 *)dst);
    *(Mtx_80169968 *)((u8 *)dst + 0x548) = *(Mtx_80169968 *)((u8 *)dst + 0x528);
    for (i = 0, off = 0xA54; i < 0x12; i++, off += 0x50) {
        u16 *s = (u16 *)(src + off + 4);
        u16 *d = (u16 *)((u8 *)dst + off + 4);
        s32 k;

        for (k = 0; k < 9; k++) {
            *d++ = *s++;
        }
    }
    nodes_world_80169968((u8 *)dst);
}

u16 champion_side_get_maybe(void);

static inline s32 special_pick_80169B6C(Player *p)
{
    u8 special;
    u8 *cfg;
    s32 *pick;

#ifdef PORT_PS1
    if (port_one)       /* 1 ON 1: a fighter like the others, as on the PS2: she falls once her life is empty, whatever is left in red */
        return 0;
#endif
    special = 0;
    cfg = D_802FE218;
    if (*(s16 *)D_8024356A != 5 && cfg[0x22] == 1) {
        if (*(s16 *)D_8024356A != 8) {
            {
                u8 *picks = char_select;
                pick = (s32 *)(p->slot * 8 + (u32)picks);
            }
            special = pick[0] == 0x21 && pick[1] == 0x21;
        } else {
            if (((s32 (*)(void))champion_side_get_maybe)() != p->slot && p->character == 0x21) {
                special = 1;
            }
        }
    }
    return special;
}

/* Set flag 0x3DD of both fighters (same test as is_special_character_pick) */
void special_pick_flags_set(Player *a, Player *b)
{
    a->unk_3DD = special_pick_80169B6C(a);
    b->unk_3DD = special_pick_80169B6C(b);
}

void vec3_rotate_y(s32 arg0, void *arg1, void *arg2);

typedef struct {
    s32 w[4];
} Quad4;

/* Copy the selected fighter's angle to the fifth player record and offset its position by the rotated D_80029964
   vector */
void copy_selected_player_pose(void)
{
#ifdef PORT_PS1
    return;
#endif
    s32 vec[4];
    s32 out[3];
    Player *dst;
    Player *src;
    s32 angle;

    *(Quad4 *)vec = *(Quad4 *)D_80029964;
    dst = &player_5;
    {
        /* the four players precede player_5 (4 * 0x1A60 = 0x6980) */
        s32 offset = D_80243C00[0] * 0x1A60;
        u8 *player_base = (u8 *)dst - 0x6980;
        src = (Player *)(offset + player_base);
    }
    angle = AS(u16, src->rot);
    AS(u16, dst->rot) = angle;
    vec3_rotate_y(((s16)angle) >> 4, vec, out);
    dst->cur[0] = src->cur[0] + out[0];
    dst->cur[1] = src->cur[1] + out[1];
    dst->cur[2] = src->cur[2] + out[2];
}

void CompMatrix(void *m0, void *m1, void *m2);

typedef struct {
    s32 w[8];
} Mtx_80169DC4;

/* Copy the two camera matrices to the scratchpad, then world = parent world * local for the 18 enabled nodes */
void model_nodes_world_matrices(u8 *p)
{
    Mtx_80169DC4 *scratch;
    u8 *loc;   /* node local matrices, stride 0x50 */
    s32 i;
    Mtx_80169DC4 *world;   /* node world matrices (+0x24 of the node), parent pointer at +0x24 */
    u8 *flag;

    scratch = (Mtx_80169DC4 *)0x1F800140;
    loc = p + 0xA54;
    i = 0;
    world = (Mtx_80169DC4 *)(p + 0xA78);
    flag = p;
    *(Mtx_80169DC4 *)0x1F800100 = *(Mtx_80169DC4 *)D_802DDC68;
    *(Mtx_80169DC4 *)0x1F800120 = *(Mtx_80169DC4 *)D_802DDC88;
    do {
        if (FIELD(flag, s32, 0x578) != 0) {
            CompMatrix(FIELD(world, u8 *, 0x24) + 0x24, loc + 4, scratch);
            *world = *scratch;
        }
        flag += 0x34;
        i++;
        world = (Mtx_80169DC4 *)((u8 *)world + 0x50);
        loc += 0x50;
    } while (i < 0x12);
}

u16 champion_side_get_maybe(void);

/* 1 when the side picked the special character (0x21, both slots, or the forced pick of mode 8) */
s32 is_special_character_pick(Player *p)
{
    u8 special;
    u8 *cfg;
    s32 *pick;

    special = 0;
    cfg = D_802FE218;
    if (*(s16 *)D_8024356A != 5 && cfg[0x22] == 1) {
        if (*(s16 *)D_8024356A != 8) {
            {
                u8 *picks = char_select;
                pick = (s32 *)(p->slot * 8 + (u32)picks);
            }
            special = pick[0] == 0x21 && pick[1] == 0x21;
        } else {
            if (((s32 (*)(void))champion_side_get_maybe)() != p->slot && p->character == 0x21) {
                special = 1;
            }
        }
    }
    return special;
}

u16 champion_side_get_maybe(void);
void player5_special_char_load(s32 arg0);

/* Flag 0x3DD when the picked character is the special one (0x21, both slots or the forced pick of mode 8) and set up
   its select-screen model */
void check_special_character_pick(Player *p)
{
#ifdef PORT_PS1
    p->unk_3DD = special_pick_80169B6C(p);      /* the same test, and no wolf to load */
#else
    u8 special;
    u8 *cfg;
    s32 *pick;

    special = 0;
    cfg = D_802FE218;
    if (*(s16 *)D_8024356A != 5 && cfg[0x22] == 1) {
        if (*(s16 *)D_8024356A != 8) {
            {
                u8 *picks = char_select;
                pick = (s32 *)(p->slot * 8 + (u32)picks);
            }
            special = pick[0] == 0x21 && pick[1] == 0x21;
        } else {
            if (((s32 (*)(void))champion_side_get_maybe)() != p->slot && p->character == 0x21) {
                special = 1;
            }
        }
    }
    {
        s32 flag = special;
        p->unk_3DD = flag;
        if (flag) {
            player5_special_char_load(p->slot);
        }
    }
#endif
}

/* Walk the 76 five-byte rules of D_80029984 (char 1, mask 1, char 2, mask 2, op; 0x22 = any char) and add, subtract
   or reset value by step for each rule that matches the pair */
s32 apply_pair_rules(u8 c1, u8 b1, u8 c2, u8 b2, s32 value, s32 step)
{
    s32 i;
    s32 any;
    s32 k1;
    s32 k2;
    s32 k3;
    s32 k4;
    s8 *tab;
    s8 *p;
    u32 m;

#ifdef PORT_PS1
    if (PORT_IS_GUEST(c1) || PORT_IS_GUEST(c2)) {       /* partners that each guest likes, then dislikes */
        static const u8 likes[2][6] = {{4, 16, 17, 21, 22, PORT_CHAR_GON}, {17, 11, 20}};

        if (!PORT_IS_GUEST(c1)) {
            m = c1;
            c1 = c2;
            c2 = m;
        }
        for (i = 0; i < 6; i++)
            if (c2 != 0 && likes[c1 - PORT_CHAR_DRB][i] == c2)
                return value + step;
        return c1 == PORT_CHAR_DRB && (c2 == 12 || c2 == 13) ? value - step : value;
    }
#endif
    i = 0;
    any = 0x22;
    k4 = 4;
    k3 = 3;
    k2 = 2;
    k1 = 1;
    tab = (s8 *)D_80029984;
    p = tab;
loop:
    if ((*p == c1 || *p == any) && (m = 1, m <<= b1, *(s8 *)(k1 + (s32)tab) & m)
        && (*(s8 *)(k2 + (s32)tab) == c2 || *(s8 *)(k2 + (s32)tab) == any)
        && (m = 1, m <<= b2, *(s8 *)(k3 + (s32)tab) & m)) {
        switch (*(s8 *)(k4 + (s32)tab)) {
        case 1:
            value += step;
            break;
        case -1:
            value -= step;
            break;
        case -9:
            value = 0;
            break;
        }
    }
    k4 += 5;
    k3 += 5;
    k2 += 5;
    k1 += 5;
    i++;
    p += 5;
    if (i < 0x4C) {
        goto loop;
    }
    return value;
}

void stage_camera_smooth_set(void);
s32 apply_pair_rules(u8, u8, u8, u8, s32, s32);
void fighter_face_hands_reset(void *arg0);
void fighter_character_set(void *arg0, s32 arg1, s32 arg2);
void mokujin_pick_moveset(void *a0);
void move_ptrs_fill(Player *p);
void fighter_hurt_radii_init(u8 *p);

/* Tag change of a side: swap active/partner (0x20/0x28), store the new active fighter life, refresh the partner
   entry and reload the fighter */
void swap_tag_partner(s32 side)
{
    Player *p;
    u8 *tbl;
    u8 *sel;

    {
        u8 *pl = (u8 *)players;
        p = (Player *)(side * 0x1A60 + pl);
    }
    tbl = char_select;
    sel = side * 4 + tbl;
    {
        u8 *e = FIELD(sel, s32, 0x28) * 4 + side * 8 + tbl;
        p->life = FIELD(e, s32, 0x30);
    }
    {
        u8 *e = FIELD(sel, s32, 0x28) * 4 + side * 8 + tbl;
        p->unk_3D4 = FIELD(e, s32, 0x40);
    }
    FIELD(sel, s32, 0x20) ^= 1;
    FIELD(sel, s32, 0x28) ^= 1;
    stage_camera_smooth_set();
    {
        u8 *e = FIELD(sel, s32, 0x28) * 4 + side * 8 + tbl;
        FIELD(e, s32, 0x60) = 0x64;
    }
    {
        u8 *a = FIELD(sel, s32, 0x20) * 4 + side * 8 + tbl;
        if (FIELD(a, s32, 0x60) >= 0x78) {
            u8 *b = FIELD(sel, s32, 0x28) * 4 + side * 8 + tbl;
            s32 r = apply_pair_rules(a[0], a[0x10], b[0], b[0x10], 0x12C, 0x3C);
            {
                u8 *e = FIELD(sel, s32, 0x20) * 4 + side * 8 + tbl;
                FIELD(e, s32, 0x60) = r;
            }
            {
                u8 *e = FIELD(sel, s32, 0x20) * 4 + side * 8 + tbl;
                FIELD(e, s32, 0x60) += 0x64;
            }
        }
    }
    {
        s32 v = 2;
        D_80354070[side] = v;
    }
    fighter_face_hands_reset(p);
    {
        u8 *a = FIELD(sel, s32, 0x20) * 4 + side * 8 + tbl;
        fighter_character_set(p, FIELD(a, s32, 0), FIELD(a, s32, 0x10));
    }
    mokujin_pick_moveset(p);
    move_ptrs_fill((Player *)p);
    fighter_hurt_radii_init(p);
}

typedef struct {
    s32 w[4];
} Quad8016A3B4;

void char_models_load(s32, s32, s32);
s32 fighter_face_expression_set(Player *, s32, s32);
s32 hand_pose_reset_request(Player *, s32);
s32 draw_lock_set(s32);
void side_name_blink_reset(s32);

void side_active_fighter_reload(s32 arg0)
{
    Quad8016A3B4 q0;
    Quad8016A3B4 q1;
    Player *s0;
    s32 *cp;
    u8 *base;
    u8 *b2;
    s32 r4;

    draw_lock_set(1);
    r4 = arg0;
    base = (u8 *)players;
    s0 = (Player *)((arg0 * 0x1A60) + (s32)base);
    b2 = (u8 *)char_select;
    cp = (s32 *)((s32)b2 + (arg0 << 2));
    q0 = *(Quad8016A3B4 *)((u8 *)s0 + 0x528);
    q1 = *(Quad8016A3B4 *)((u8 *)s0 + 0x538);
    char_models_load(r4, cp[8], 0);
    *(Quad8016A3B4 *)((u8 *)s0 + 0x528) = q0;
    *(Quad8016A3B4 *)((u8 *)s0 + 0x538) = q1;
    hand_pose_reset_request(s0, 1);
    fighter_face_expression_set(s0, 0, 1);
    s0->unk_1302 = 0;
    side_name_blink_reset(arg0);
    draw_lock_set(0);
}

s32 draw_lock_set(s32);
void fighter_face_hands_reset(void *arg0);
void fighter_tex_layout_set(s32 a0, s32 a1, s32 a2);
void effects_bind_entry_and_reset(s32 a, s32 b, s32 c);
void side_active_fighter_reload(s32 arg0);

/* Per side, reload a fighter on request 1, else (outside D_802435DC) regenerate the life of the active and resting
   partners (0x3D8 and +0x50 rates / 6000) and store them in char_select */
void tag_partner_regen(void)
{
    s32 side;
    u8 *tbl;
    u8 *sel;
    Player *p;
    s32 row;
    s32 *pick;
    s32 *request;

    side = 0;
    tbl = char_select;
    sel = tbl;
    p = players;
    row = side;
    pick = (s32 *)tbl;
    request = D_80354070;
loop:
    *(volatile s32 *)request;
    switch (*(volatile s32 *)request) {
    case 0:
        if (D_802435DC == 0) {
            s32 cur = FIELD(sel, s32, 0x20);
            s32 other = FIELD(sel, s32, 0x28);

#ifdef PORT_PS1
            if (port_unknown_alone(side) && p->hit_level == 0) {
#else
            if (pick[0] == 0x21 && pick[1] == pick[0] && p->hit_level == 0) {
#endif
                p->life += p->life_max / 6000;
                if (p->unk_3D4 < p->life) {
                    p->life = p->unk_3D4;
                }
            }
            {
                u8 *e = (u8 *)(cur * 4 + row + (s32)tbl);
                FIELD(e, s32, 0x30) = p->life;
                FIELD(e, s32, 0x40) = p->unk_3D4;
            }
            {
                u8 *f = (u8 *)(other * 4 + row + (s32)tbl);
                FIELD(f, s32, 0x30) += FIELD(f, s32, 0x50) / 6000;
                if (FIELD(f, s32, 0x40) < FIELD(f, s32, 0x30)) {
                    FIELD(f, s32, 0x30) = FIELD(f, s32, 0x40);
                }
            }
        }
        break;
    case 1:
#ifdef PORT_PS1
        port_tag_quick = port_partner_parts[side] == PORT_PARTS;
#endif
        draw_lock_set(1);
        fighter_face_hands_reset(p);
        fighter_tex_layout_set(side, FIELD(sel, s32, 0x20), 0);
        effects_bind_entry_and_reset(side, FIELD(sel, s32, 0x20), 0);
        draw_lock_set(0);
        side_active_fighter_reload(side);
#ifdef PORT_PS1
        port_tag_quick = 0;
#endif
        break;
    }
    sel += 4;
    p++;
    row += 8;
    pick += 2;
    side++;
    request++;
    if (side < 2) {
        goto loop;
    }
}

s32 draw_lock_set(s32);
void fighter_face_hands_reset(void *arg0);
void fighter_tex_layout_set(s32 a0, s32 a1, s32 a2);
void effects_bind_entry_and_reset(s32 a, s32 b, s32 c);
void side_active_fighter_reload(s32 arg0);

/* For both sides whose change request D_80354070[i] is 1, reload the fighter (model, moves, palette) and clear the
   request */
void apply_pending_character_changes(void)
{
    s32 *request;
    s32 side;
    u8 *pick;
    Player *player;

    side = 0;
    request = D_80354070;
    pick = char_select;
    player = players;
loop:
    /* the first read of the request has no effect */
    *(volatile s32 *)request;
    switch (*(volatile s32 *)request) {
    case 0:
        break;
    case 1:
#ifdef PORT_PS1
        port_tag_quick = port_partner_parts[side] == PORT_PARTS;
#endif
        draw_lock_set(1);
        fighter_face_hands_reset(player);
        fighter_tex_layout_set(side, FIELD(pick, s32, 0x20), 0);
        effects_bind_entry_and_reset(side, FIELD(pick, s32, 0x20), 0);
        draw_lock_set(0);
        side_active_fighter_reload(side);
#ifdef PORT_PS1
        port_tag_quick = 0;
#endif
        break;
    }
    *request = 0;
    request++;
    pick += 4;
    player++;
    side++;
    if (side < 2) {
        goto loop;
    }
}

void *OpenTIM(void *);
void *ReadTIM(void *);
void LoadImage(void *rect, void *p);
void DrawSync(s32);
u16 GetTPage(s32, s32, s32, s32);
u16 GetClut(s32, s32);

typedef struct {
    s16 x, y, w, h;
} Rect_8016A794;

typedef struct {
    u32 mode;
    Rect_8016A794 *crect;
    u32 *caddr;
    Rect_8016A794 *prect;
    u32 *paddr;
    u32 pad;
} Tim_8016A794;

typedef struct {
    u16 u, v;
    u16 w, h;
    u16 pw, ph;
    u16 tpage[3];
    u16 clut;
} Spr_8016A794;

/* Load a TIM (CLUT, then pixels at (vx + du, vy + dv)) to VRAM and fill sprite entry id of D_803A5388: tpages, clut,
   uv and size by colour mode */
void tim_load_sprite_entry(u8 *data, u16 id, s16 vx, s16 vy, s16 du, s16 dv, u16 cy, u8 mode)
{
    Tim_8016A794 tim;
    Rect_8016A794 pr;
    Rect_8016A794 cr;
    Spr_8016A794 *s;
    s32 m;
    u16 y;

    OpenTIM(data);
    ReadTIM(&tim);
    y = cy;
    if (y >= 12 && mode != 0) {
        cr.x = 0x200;
        cr.y = cy + 0x3B4;
    } else {
        cr.x = 0;
        {
            u16 t = y + 0x1E0;
            cr.y = t;
        }
    }
    cr.w = tim.crect->w;
    cr.h = tim.crect->h;
    LoadImage(&cr, tim.caddr);
    DrawSync(0);
    pr.x = vx + du;
    pr.y = vy + dv;
    pr.w = tim.prect->w;
    pr.h = tim.prect->h;
    LoadImage(&pr, tim.paddr);
    DrawSync(0);
    m = mode;
    {
        u16 tp = GetTPage(m, 0, vx, vy);
        u8 *tb = D_803A5388;
        s = (Spr_8016A794 *)(tb + id * 0x14);
        s->tpage[0] = tp;
    }
    s->tpage[1] = GetTPage(m, 1, vx, vy);
    s->tpage[2] = GetTPage(m, 2, vx, vy);
    s->clut = GetClut(cr.x, cr.y);
    s->v = dv;
    {
        u16 h = tim.prect->h;
        s->ph = h;
        s->h = h - 1;
    }
    if (m == 0) {
        s->u = du * 4;
        s->pw = tim.prect->w * 4;
    } else if (m == 1) {
        s->u = du * 2;
        s->pw = tim.prect->w * 2;
    } else {
        s->u = du;
        s->pw = tim.prect->w;
    }
    {
        u8 *tb = D_803A5388;
        Spr_8016A794 *e = (Spr_8016A794 *)(tb + id * 0x14);
        e->w = e->pw - 1;
    }
}

s32 AddPrim(s32, s32);
void SetPolyFT4_maybe(void *);

typedef struct {
    u16 u;
    u16 v;
    u16 w;
    s16 h;
    u8 pad8[4];
    u16 tpage;
    u8 padE[4];
    u16 clut;
} Sprite;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} PolyFT4;

/* Queue a POLY_FT4 of sprite id (D_803A5388 table of 0x14-byte entries) at (x, y), mirrored horizontally, y scaled
   by D_802434F2, in list ui_ot */
void draw_sprite_mirrored(s16 x, s16 y, u16 id)
{
    PolyFT4 *p;
    Sprite *s;
    s32 top;

    p = (PolyFT4 *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    do {
        p->b0 = 0x80;
        p->g0 = 0x80;
        p->r0 = 0x80;
        {
            u8 *sprites = D_803A5388;
            s = (Sprite *)(sprites + id * 0x14);
        }
        p->x0 = x + s->w;
        p->x1 = x;
        top = y >> D_802434F2;
        p->y0 = top;
        p->y1 = top;
        p->x2 = x + s->w;
        p->y2 = (y + s->h) >> D_802434F2;
        p->x3 = x;
        p->y3 = (y + s->h) >> D_802434F2;
        p->u0 = s->u;
        p->v0 = s->v;
        p->u1 = s->u + s->w;
    } while (0);
    p->v1 = s->v;
    p->u2 = s->u;
    p->v2 = s->v + s->h;
    p->u3 = s->u + s->w;
    p->v3 = s->v + s->h;
    p->tpage = s->tpage;
    p->clut = s->clut;
    AddPrim(ui_ot, (s32)p);
}

s32 AddPrim(s32, s32);
void SetPolyFT4_maybe(void *);

typedef struct {
    u16 u;
    u16 v;
    u16 w;
    s16 h;
    u8 pad8[4];
    u16 tpage;
    u8 padE[4];
    u16 clut;
} Sprite_8016AB78;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} PolyFT4_8016AB78;

/* Queue a POLY_FT4 of sprite id (D_803A5388 table of 0x14-byte entries) at (x, y), y scaled by D_802434F2, in list
   D_802434FC */
void draw_sprite(s16 x, s16 y, u16 id)
{
    PolyFT4_8016AB78 *p;
    Sprite_8016AB78 *s;
    s32 top;
    s32 sh;

    p = (PolyFT4_8016AB78 *)D_80243550;
    do {
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    p->b0 = 0x80;
    p->g0 = 0x80;
    p->r0 = 0x80;
    {
        u8 *sprites = D_803A5388;
        s = (Sprite_8016AB78 *)(sprites + id * 0x14);
    }
    p->x0 = x;
    sh = D_802434F2;
    top = y >> sh;
    p->y0 = top;
    } while (0);
    {
        s32 w = s->w;

        p->y1 = top;
        p->x2 = x;
        p->x1 = x + w;
    }
    p->y2 = (y + s->h) >> sh;
    p->x3 = x + s->w;
    p->y3 = (y + s->h) >> sh;
    p->u0 = s->u;
    p->v0 = s->v;
    p->u1 = s->u + s->w;
    p->v1 = s->v;
    p->u2 = s->u;
    p->v2 = s->v + s->h;
    p->u3 = s->u + s->w;
    p->v3 = s->v + s->h;
    p->tpage = s->tpage;
    p->clut = s->clut;
    AddPrim(D_802434FC, (s32)p);
}

s32 AddPrim(s32, s32);
void SetPolyFT4_maybe(void *);

typedef struct {
    u16 u;
    u16 v;
    u16 w;
    s16 h;
    u8 pad8[4];
    u16 tpage;
    u8 padE[4];
    u16 clut;
} Sprite_8016AD08;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} PolyFT4_8016AD08;

/* Same as draw_sprite_mirrored, in list D_802434FC */
void draw_sprite_mirrored_2(s16 x, s16 y, u16 id)
{
    PolyFT4_8016AD08 *p;
    Sprite_8016AD08 *s;
    s32 top;

    p = (PolyFT4_8016AD08 *)D_80243550;
    D_80243550 = (s32)(p + 1);
    SetPolyFT4_maybe(p);
    do {
        p->b0 = 0x80;
        p->g0 = 0x80;
        p->r0 = 0x80;
        {
            u8 *sprites = D_803A5388;
            s = (Sprite_8016AD08 *)(sprites + id * 0x14);
        }
        p->x0 = x + s->w;
        p->x1 = x;
        top = y >> D_802434F2;
        p->y0 = top;
        p->y1 = top;
        p->x2 = x + s->w;
        p->y2 = (y + s->h) >> D_802434F2;
        p->x3 = x;
        p->y3 = (y + s->h) >> D_802434F2;
        p->u0 = s->u;
        p->v0 = s->v;
        p->u1 = s->u + s->w;
    } while (0);
    p->v1 = s->v;
    p->u2 = s->u;
    p->v2 = s->v + s->h;
    p->u3 = s->u + s->w;
    p->v3 = s->v + s->h;
    p->tpage = s->tpage;
    p->clut = s->clut;
    AddPrim(D_802434FC, (s32)p);
}

s32 slot_timer_tick(s32 arg0, s32 arg1)
{
    s32 *temp_a0;
    s32 temp_v0;

    {
        u8 *b = (u8 *)D_80354070;

        temp_a0 = (s32 *)(b + arg0 * 4);
    }
    temp_v0 = *temp_a0;
    if (temp_v0 > 0) {
        *temp_a0 = temp_v0 - arg1;
    }
    return *temp_a0;
}

void slot_timer_clear(void)
{
    D_80354070[0] = 0;
    D_80354070[1] = 0;
    D_80354070[2] = 0;
    D_80354070[3] = 0;
    D_80354070[5] = 0;
}

void slot_timer_set(s32 n, s32 v)
{
    D_80354070[n] = v;
}

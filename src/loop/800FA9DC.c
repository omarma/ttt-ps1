/* Arcade program, 800FA9DC to 800FB148: start of the fight loop, distance between the fighters. */
#include "common.h"

s16 match_frame(void);
void fighter_sound_script_reset(Player *p);
void hit_fx_clear(void);
void fx_scatter_init_maybe(void);

/* Arms both fighters (index arg0 and its neighbour) for the fight loop, first pass (state 0) or resume (state 1)
   according to D_80242E88 */
void loop_players_start(s32 arg0)
{
    Player *p0;
    Player *p1;
    s32 mode;

    p0 = &players[arg0];
    p1 = &players[(arg0 + 1) & 1];
    p0->unk_10E = 0;
    p1->unk_10E = 0;
    mode = D_80242E88[0];
    switch (mode) {
    case 0:
        fighter_sound_script_reset(p0);
        fighter_sound_script_reset(p1);
        p0->anim_new = 1;
        hit_fx_clear();
        fx_scatter_init_maybe();
        if (arg0 == 0) {
            round_kind = 5;
        } else {
            round_kind = 6;
        }
        D_80242E88[0] += 1;
        break;
    case 1:
        p0->active = 1;
        p1->active = 1;
        p0->round_result = 1;
        p1->round_result = -1;
        round_kind = 7;
        break;
    }
    p0->active = 1;
    p1->active = 1;
    p0->round_result = 1;
    p1->round_result = -1;
    match_frame();
}

u32 isqrt(u32 n);

typedef struct {
    s32 v[2];
} FlPair;

/* Keeps the two fighters less than 0x1D00 units apart, unless their moves have the flag 0x2000: a fighter who goes
   further is put back at the last valid place (D_802A72D8). Then stores the distance in fighters_distance, and in
   D_80243600 less 40 per fighter of character id 0xB or 0x14. */
void fighter_pair_distance_update(void)
{
    s32 ok[2] = { 1, 1 };
    s32 *pc[2];
    FlPair fl;
    FlPair t;
    Player *pl;
    PosSave *ps;
    s32 *d;
    s32 *q;
    u8 *b;
    s32 i, o, dx, dz, ex, ez, k;
    u32 r, r2;

    b = D_8029F434;
    pc[0] = (s32 *)b;
    pc[1] = (s32 *)(b + 0x1A60);
    pl = (Player *)(b - 0x53C);
    t.v[0] = AS(s32, pl[0].move->flags) & 0x7FFFF;
    t.v[1] = AS(s32, pl[1].move->flags) & 0x7FFFF;
    fl = t;
    dx = pc[1][0] - pc[0][0];
    dz = pc[1][2] - pc[0][2];
    r = isqrt(dx * dx + dz * dz);

    if (r >= 0x1D00) {
        ps = D_802A72D8;
        d = &D_802435F8;
        q = &D_802435F8;
        for (i = 0; i < 2; d++, i++) {
            if (fl.v[i] & 0x2000)
                goto l_d88;
            if (fl.v[1 - i] & 0x2000)
                goto l_da8;
            if (*d & 0x2000)
                goto l_b;
            pl[i].x += ps[i].x - pc[i][0];
            pl[i].z += ps[i].z - pc[i][2];
            pc[i][0] = ps[i].x;
            pc[i][2] = ps[i].z;
            goto l_store;
        l_b:
            pl[i].x += (ps[i].x - pc[i][0]) / 8;
            pl[i].z += (ps[i].z - pc[i][2]) / 8;
            pc[i][0] = ps[i].x + (pc[i][0] - ps[i].x) / 8;
            pc[i][2] = ps[i].z + (pc[i][2] - ps[i].z) / 8;
            goto l_ok;
        l_d88:
            if (!(fl.v[1 - i] & 0x2000))
                goto l_store;
        l_da8:
            if (fl.v[i] & 0x2000) {
                ex = *d | 0x2000;
                goto l_store_v;
            }
            if (!(fl.v[1 - i] & 0x2000))
                goto l_store;
            dx = ps[1 - i].x - pc[i][0];
            dz = ps[1 - i].z - pc[i][2];
            if (isqrt(dx * dx + dz * dz) < 0x1D00)
                continue;
            if (!(q[i] & 0x2000)) {
                pl[i].x += ps[i].x - pc[i][0];
                pl[i].z += ps[i].z - pc[i][2];
                pc[i][0] = ps[i].x;
                pc[i][2] = ps[i].z;
                q[i] = fl.v[i];
                continue;
            }
            pl[i].x += (ps[i].x - pc[i][0]) / 8;
            pl[i].z += (ps[i].z - pc[i][2]) / 8;
            pc[i][0] = ps[i].x + (pc[i][0] - ps[i].x) / 8;
            pc[i][2] = ps[i].z + (pc[i][2] - ps[i].z) / 8;
        l_ok:
            ok[i] = 0;
            continue;
        l_store:
            ex = fl.v[i];
        l_store_v:
            *d = ex;
        }
    } else {
        for (i = 0; i < 2; i++) {
            (&D_802435F8)[i] = fl.v[i];
        }
    }

    dx = pc[1][0] - pc[0][0];
    dz = pc[1][2] - pc[0][2];
    r2 = isqrt(dx * dx + dz * dz);
    fighters_distance = r2;
    ps = D_802A72D8;
    for (i = 0; i < 2; i++) {
        if ((!(fl.v[i] & 0x2000) || r2 < 0x1D01) && ok[i] != 0) {
            ps[i].x = pc[i][0];
            ps[i].z = pc[i][2];
        }
    }

    k = 0;
    if (D_8029EF12[0] == 0xB || D_8029EF12[0] == 0x14)
        k = 1;
    if (D_802A0972[0] == 0xB || D_802A0972[0] == 0x14)
        k++;
    D_80243600[0] = fighters_distance - k * 40;
}

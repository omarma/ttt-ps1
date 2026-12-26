/* Arcade program, 8015A584 to 8015CE68: hit effects (types 0 to 22), scenery events, loading of the scenery
   textures. */
#include "common.h"

void fx_type19_follow_bone_anim(FxObj *p)
{
#ifdef PORT_PS1
    return;
#endif
    s32 i;
    s32 n;
    s32 v;
    u8 *t;
    FxObj *q;
    u16 *tb;

    i = 0x10;
    if (p->counter == 0)
        i = 0xD;

    p->motion.pos.x = player_5.bones[i].world.t[0];
    p->motion.pos.y = player_5.bones[i].world.t[1];
    p->motion.pos.z = player_5.bones[i].world.t[2];
    i = ++p->duration;
    if (i >= 0x2D) {
        p->duration = 0;
        i = 0;
    }

    t = D_80023688 + i * 2;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x3F;
    tb = (u16 *)fx_tpages;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x3F;
    q = (FxObj *)((u8 *)p + p2_fx_capsule_count_maybe[0] * 40);
    q->prims[0].tpage = tb[D_800236E4[i] * 2];
}

void fx_type20_init(FxObj *);
void fx_type20_follow_bone_anim(FxObj *);
s32 camera_state_is_1(void);
s32 fx_type11_char21_active_test(void);

s32 fx_type20_update(FxObj *p)
{
#ifdef PORT_PS1
    p->flags &= 0xFFBF;
    return 0;
#endif
    s32 v;
    Player *q;

    switch (p->state) {
    case 0:
        fx_type20_init(p);
        /* fallthrough */
    case 1:
        fx_type20_follow_bone_anim(p);
        break;
    }

    q = players;
    if (q->unk_3DD != 0 || FIELD(q, u8, 0x1E3D) != 0) {
        p->flags = p->flags | 0x40;
        if (camera_state_is_1() != 0 && fx_type11_char21_active_test() == 0) {
            v = p->link;
            if (v == 0x80)
                goto done;
            v += 4;
            p->link = v;
            if (v > 0x80)
                p->link = 0x80;
        } else {
            v = p->link;
            if (v == 0)
                goto clear;
            v -= 4;
            p->link = v;
            if (v < 0)
                p->link = 0;
        }
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).r0 = FIELD(p, u8, 0x50);
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).g0 = FIELD(p, u8, 0x50);
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).b0 = FIELD(p, u8, 0x50);
    } else {
clear:
        p->flags = p->flags & 0xFFBF;
    }
done:
    D_80243A58[0] = 0;
}

void fx_type20_follow_bone_anim(FxObj *p)
{
#ifdef PORT_PS1
    return;
#endif
    Player *q;
    s32 n;
    s32 i;
    s32 a;
    s32 b;
    s32 c;
    u8 *t;
    u8 *r;
    FxObj *e;

    q = &player_5;
    a = q->bones[1].world.t[0];
    p->motion.pos.x = a;
    n = p->counter + 1;
    b = q->bones[1].world.t[1];
    p->motion.pos.y = b;
    c = q->bones[1].world.t[2];
    i = n >> 1;
    p->counter = n;
    p->motion.pos.z = c;
    if (i >= 0x24) {
        p->counter = 0;
        i = 0;
    }
    t = &D_80023734[i * 2];
    r = fx_tpages;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x7F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x7F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x7F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x7F;
    e = (FxObj *)((u8 *)p + p2_fx_capsule_count_maybe[0] * 40);
    e->prims[0].tpage = *(u16 *)(r + D_8002377C[i] * 4);
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
s32 rand();

void fx_type21_init(FxObj *p)
{
    void *s2;
    void *s1;
    u16 *a;
    u16 *b;
    s32 r;
    s32 t;

    s2 = (u8 *)p + 0x58;
    p->unk_00E = -10;
    p->state += 1;
    p->flags |= 0x60;
    SetPolyFT4_maybe(s2);
    s1 = (u8 *)p + 0x80;
    SetPolyFT4_maybe(s1);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    a = (u16 *)fx_tpages;
    p->prims[0].tpage = a[0x12];
    p->prims[1].tpage = a[0x12];
    b = (u16 *)D_80347710;
    p->prims[0].clut = b[0x12];
    p->prims[1].clut = b[0x12];
    SetSemiTrans_maybe(s2, 1);
    SetSemiTrans_maybe(s1, 1);
    p->quad = D_800237B0;
    { s32 rr = rand() & 0x1FF; p->motion.pos.x -= 0xFF; p->motion.pos.x += rr; }
    p->motion.pos.y += 0xF1;
    { s32 rr = rand() & 0x1FF; p->motion.pos.z -= 0xFF; p->motion.pos.z += rr; }
    FIELD(p, s32, 0x20) = ((rand() & 0x7FFF) - 0x3FFF) << 7;
    FIELD(p, s32, 0x24) = 0;
    FIELD(p, s32, 0x28) = ((rand() & 0x7FFF) - 0x3FFF) << 7;
    p->counter = 0;
    p->duration = 0x80;
}

void fx_obj_retire(Player *);

void fx_type21_chase_step(FxObj *p)
{
    s32 v;
    s32 n;
    u8 *t;
    FxObj *q;

    v = p->duration - 1;
    p->duration = v;
    if (v < 0) {
        fx_obj_retire(p);
        return;
    }
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).r0 = FIELD(p, u8, 0x48);
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).g0 = FIELD(p, u8, 0x48);
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).b0 = FIELD(p, u8, 0x48);

    q = (FxObj *)p->unk_038;
    if (p->motion.pos.x < q->motion.pos.x) FIELD(p, s32, 0x20) += 0x18000; else FIELD(p, s32, 0x20) -= 0x18000;
    if (p->motion.pos.z < q->motion.pos.z) FIELD(p, s32, 0x28) += 0x18000; else FIELD(p, s32, 0x28) -= 0x18000;

    FIELD(p, s32, 0x24) += 0x9000;
    p->motion.pos.x += p->motion.vx;
    p->motion.pos.z += p->motion.vz;
    p->motion.pos.y -= p->motion.vy;

    n = p->counter + 1;
    p->counter = n;
    t = &D_800237A0[(n >> 1) & 0xE];

    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x1F;
}

void fx_type22_follow_bone_loop(FxObj *p)
{
#ifdef PORT_PS1
    return;
#endif
    s32 i;
    u8 *t;
    s32 n;
    s32 tmp;

    i = 0x10;
    if (p->counter == 0)
        i = 0xD;
    *(volatile s32 *)((u8 *)p + 0x2C) = player_5.bones[i].world.t[0];
    n = *(volatile s32 *)((u8 *)p + 0x48) + 1;
    p->motion.pos.y = player_5.bones[i].world.t[1];
    tmp = player_5.bones[i].world.t[2];
    i = n & 7;
    p->duration = n;
    n = p2_fx_capsule_count_maybe[0];
    p->motion.pos.z = tmp;
    t = D_800237D0 + i * 2;
    FX_PRIM(p, n).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x1F;
}

s32 fx_type11_char21_active_test(void)
{
    if (D_8029EF12[0] == 0x21 && (D_80243A58[0] & 1)) {
        return 1;
    }
    if (D_802A0972[0] == 0x21) {
        if (D_80243A58[0] & 2) {
            return 1;
        }
    }
    return 0;
}

void fx_type0_init(FxObj *);
void fx_type0_countdown(FxObj *);

void fx_type0_update(FxObj *p)
{
    u8 v = p->state;
    if (v != 0) {
        if (v != 1)
            return;
    } else {
        fx_type0_init(p);
    }
    fx_type0_countdown(p);
}

void fx_type0_init(FxObj *p)
{
    u8 v = p->state;
    p->counter = 2;
    p->state = v + 1;
}

void fx_free();

void fx_type0_countdown(FxObj *p)
{
    s32 n = p->counter - 1;
    p->counter = n;
    if (n <= 0)
        fx_free(p);
}

void fx_type1_init(void *);
void fx_type1_particle_step(void *);

void fx_type1_update(FxObj *p)
{
    u8 v = p->state;
    if (v != 0) {
        if (v != 1)
            return;
    } else {
        fx_type1_init(p);
    }
    fx_type1_particle_step(p);
}

void fx_type2_init(void *);
void fx_type2_particle_step(void *);

void fx_type2_update(FxObj *p)
{
    u8 v = p->state;
    if (v != 0) {
        if (v != 1)
            return;
    } else {
        fx_type2_init(p);
    }
    fx_type2_particle_step(p);
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);

void fx_type3_init(FxObj *p)
{
    u8 *s1;
    u8 *s2;
    u16 *t;

    p->unk_00E = -5;
    p->state += 1;
    p->flags |= 0x60;
    s2 = (u8 *)p + 0x58;
    SetPolyFT4_maybe(s2);
    s1 = (u8 *)p + 0x80;
    SetPolyFT4_maybe(s1);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    AS_RAW(u16, p->prims[0].tpage) = *(volatile u16 *)fx_tpages;
    p->prims[1].tpage = *(volatile u16 *)fx_tpages;
    t = (u16 *)D_80347710;
    p->prims[0].clut = t[2];
    p->prims[1].clut = t[2];
    SetSemiTrans_maybe(s2, 1);
    SetSemiTrans_maybe(s1, 1);
    p->quad = D_80023060;
    p->duration = -1;
}

void fx_type4_init(Player *);
void fx_type4_step(Player *);

void fx_type4_update(FxObj *p)
{
    u8 v = p->state;
    if (v != 0) {
        if (v != 1)
            return;
    } else {
        fx_type4_init(p);
    }
    fx_type4_step(p);
}

void fx_type5_init(FxObj *);
void fx_type5_step(Player *);

void fx_type5_update(FxObj *p)
{
    u8 v = p->state;
    if (v != 0) {
        if (v != 1)
            return;
    } else {
        fx_type5_init(p);
    }
    fx_type5_step(p);
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
s32 rand(void);

void fx_type5_init(FxObj *p)
{
    u8 *q;
    u8 *r;
    u16 *d;
    s32 t;

    q = (u8 *)p + 0x58;
    p->state += 1;
    p->flags |= 0x40;
    SetPolyFT4_maybe(q);
    r = (u8 *)p + 0x80;
    SetPolyFT4_maybe(r);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    AS_RAW(u16, p->prims[0].tpage) = *(volatile u16 *)fx_tpages;
    p->prims[1].tpage = *(volatile u16 *)fx_tpages;
    d = (u16 *)D_80347710;
    p->prims[0].clut = d[2];
    p->prims[1].clut = d[2];
    SetSemiTrans_maybe(q, 1);
    SetSemiTrans_maybe(r, 1);
    p->quad = D_80023324;
    p->counter = -1;
    FIELD(p, s32, 0x24) = 0;
    t = rand();
    t |= rand() << 16;
    p->motion.pos.x += (t & 0xFF) - 0x7F;
    p->motion.pos.z += ((t >> 4) & 0xFF) - 0x7F;

}

void fx_type7_init(void *);
void fx_type7_state1_uv(void *);
void fx_type7_state2_uv(void *);
void fx_obj_retire(Player *);

void fx_type7_update(FxObj *p)
{
    u8 v = p->state;
    switch (v) {
    case 0:
        fx_type7_init(p);
    case 1:
        fx_type7_state1_uv(p);
        break;
    case 2:
        fx_type7_state2_uv(p);
        break;
    }
    FIELD(p, s32, 0x24) += 0xFFFD0000;
    p->motion.pos.y += p->motion.vy;
    p->motion.pos.x += p->motion.vx;
    p->motion.pos.z += p->motion.vz;
    if (p->motion.pos.y >= 0)
        fx_obj_retire(p);
}

void fx_type9_init(FxObj *);
void fx_type9_state1_uv(Player *);
void fx_type9_state2_fall_uv(Player *);
void *fx_alloc(void);
s32 rand(void);

s32 fx_type9_update(FxObj *p)
{
    s32 w;
    FxObj *e;

    switch (p->state) {
    case 0:
        fx_type9_init(p);
    case 1:
        fx_type9_state1_uv(p);
        break;
    case 2:
        fx_type9_state2_fall_uv(p);
        break;
    }
    if ((rand() & 0x1F) == 0) {
        e = fx_alloc();
        if (e != (void *)-1) {
            e->type = 7;
            e->motion.pos.x = p->motion.pos.x;
            e->motion.pos.y = p->motion.pos.y;
            w = p->motion.pos.z;
            AS(s16, e->motion.pitch) = 0x400;
            AS(s16, e->motion.yaw) = 0;
            e->motion.pos.z = w;
        }
    }
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
s32 rand(void);

void fx_type9_init(FxObj *p)
{
    u8 *q;
    u8 *t;
    u8 *b;
    s32 v;
    s32 a;

    q = (u8 *)p + 0x58;
    p->state += 1;
    p->flags |= 0x40;
    SetPolyFT4_maybe(q);
    t = (u8 *)p + 0x80;
    SetPolyFT4_maybe(t);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    AS_RAW(u16, p->prims[0].tpage) = *(volatile u16 *)fx_tpages;
    AS_RAW(u16, p->prims[1].tpage) = *(volatile u16 *)fx_tpages;
    b = D_80347710;
    AS_RAW(u16, p->prims[0].clut) = *(volatile u16 *)(b + 8);
    p->prims[1].clut = *(volatile u16 *)(b + 8);
    SetSemiTrans_maybe(q, 1);
    SetSemiTrans_maybe(t, 1);
    p->quad = D_8002347C;
    a = rand();
    v = rand();
    v = a | (v << 16);
    p->motion.pos.y = -0x100;
    FIELD(p, s32, 0x24) = 0;
    p->counter = v >> 2;
    p->duration = (v & 0x1F) + 0x3C;
}

void fx_type10_init(void *);
void fx_type10_frame_anim(void *);
s32 fighter_move_active_wait_test(s32 a0, s32 a1);

void fx_type10_update(FxObj *p)
{
    u8 v;
    s32 x;
    s32 *o;
    s32 *q;

    if (p->flags & 2) {
        if (fighter_move_active_wait_test(p->flags, 0x19) != 0) {
            p->flags &= 0xFFFD;
        }
    }
    v = p->state;
    if (v != 0) {
        if (v == 1)
            fx_type10_frame_anim(p);
    } else {
        fx_type10_init(p);
        fx_type10_frame_anim(p);
    }
    p->unk_038 = p->motion.pos.x; p->unk_03C = p->motion.pos.y; p->unk_040 = p->motion.pos.z; p->motion.pos.x += p->motion.vx; p->motion.pos.y += p->motion.vy; p->motion.pos.z += p->motion.vz;
}

void fx_type11_init(Player *);
void fx_type11_follow_bone(Player *);
void fx_type11_state2_uv(Player *);
void hit_light_set(void *, u8 *);
void fx_obj_retire(Player *);

void fx_type11_update(FxObj *p)
{
    s32 k;
    s32 v;

    switch (p->state) {
    case 0:
        fx_type11_init(p);
    case 1:
        fx_type11_follow_bone(p);
        break;
    case 2:
        fx_type11_state2_uv(p);
        break;
    }
    if (p->state == 1 && (k & 0xF) == 0)
        hit_light_set((u8 *)p + 0x2C, fx_fire_light_maybe);
    if (p->frame != 0)
        v = D_8029EF12[0];
    else
        v = D_802A0972[0];
    if (p->unk_038 != v)
        fx_obj_retire(p);
}

void fx_type12_init(void *);
void fx_type12_particle_step(void *);

void fx_type12_update(FxObj *p)
{
    u8 v = p->state;
    if (v != 0) {
        if (v != 1)
            return;
    } else {
        fx_type12_init(p);
    }
    fx_type12_particle_step(p);
}

void fx_type13_init(void *);
void fx_type13_particle_step(void *);

void fx_type13_update(FxObj *p)
{
    u8 v = p->state;
    if (v != 0) {
        if (v != 1)
            return;
    } else {
        fx_type13_init(p);
    }
    fx_type13_particle_step(p);
}

void fx_type15_init(void *);
void fx_type15_step(FxObj *);

void fx_type15_update(FxObj *p)
{
    u8 v = p->state;
    if (v != 0) {
        if (v != 1)
            return;
    } else {
        fx_type15_init(p);
    }
    fx_type15_step(p);
}

void fx_obj_retire(Player *);

void fx_type15_step(FxObj *p)
{
    p->motion.pos.x = p->motion.pos.x + FIELD(p, s32, 0x20);
    p->motion.pos.y = p->motion.pos.y + FIELD(p, s32, 0x24);
    p->motion.pos.z = p->motion.pos.z + FIELD(p, s32, 0x28);
    if (p->motion.pos.y > 0)
        fx_obj_retire(p);
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);

void fx_type18_init(FxObj *p)
{
    u8 *s1;
    u8 *s2;
    volatile u16 *q;

    s2 = (u8 *)p + 0x58;
    p->unk_00E = -0x14;
    p->state = p->state + 1;
    p->flags = p->flags | 0x60;
    SetPolyFT4_maybe(s2);
    s1 = (u8 *)p + 0x80;
    SetPolyFT4_maybe(s1);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    q = (volatile u16 *)D_80347710;
    p->prims[0].clut = q[0x1C / 2];
    p->prims[1].clut = q[0x1C / 2];
    SetSemiTrans_maybe(s2, 1);
    SetSemiTrans_maybe(s1, 1);
    p->quad = D_80023648;
    p->duration = 0;
    p->frame = 0;
    p->link = 0x80;
}

void fx_type19_init(FxObj *);
void fx_type19_follow_bone_anim(FxObj *);

void fx_type19_update(FxObj *p)
{
    u8 v = p->state;
    u16 w;
    Player *q;

    switch (v) {
    case 0:
        fx_type19_init(p);
        /* fallthrough */
    case 1:
        fx_type19_follow_bone_anim(p);
        break;
    }
#ifdef PORT_PS1
    p->flags &= 0xFFBF;
    return;
#endif
    q = &players[0];
    if (q->unk_3DD != 0 || FIELD(q, u8, 0x1E3D) != 0)
        w = p->flags | 0x40;
    else
        w = p->flags & 0xFFBF;
    p->flags = w;
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);

void fx_type19_init(FxObj *p)
{
    u16 *t;
    u8 *b;
    u8 *a;

    a = (u8 *)p + 0x58;
    p->unk_00E = -0xF;
    p->state += 1;
    p->flags |= 0x60;
    SetPolyFT4_maybe(a);
    b = (u8 *)p + 0x80;
    SetPolyFT4_maybe(b);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    t = (u16 *)D_80347710;
    p->prims[0].clut = t[0x10];
    p->prims[1].clut = t[0x10];
    SetSemiTrans_maybe(a, 1);
    SetSemiTrans_maybe(b, 1);
    p->quad = D_80023668;
    if (p->counter == 0) {
        p->duration = 0;
    } else {
        p->duration = 0x16;
    }
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);

void fx_type20_init(FxObj *p)
{
    u8 *b;
    u8 *a;
    u16 *t;

    a = (u8 *)p + 0x58;
    p->unk_00E = -0x1E;
    p->state = p->state + 1;
    p->flags = p->flags | 0x60;
    SetPolyFT4_maybe(a);
    b = (u8 *)p + 0x80;
    SetPolyFT4_maybe(b);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    t = (u16 *)D_80347710;
    p->prims[0].clut = t[0x14];
    p->prims[1].clut = t[0x14];
    SetSemiTrans_maybe(a, 1);
    SetSemiTrans_maybe(b, 1);
    p->quad = D_80023714;
    p->counter = 0;
    p->link = 0x80;
}

void fx_type21_init(FxObj *);
void fx_type21_chase_step(FxObj *);

void fx_type21_update(FxObj *p)
{
#ifdef PORT_PS1
    p->flags &= 0xFFBF;
    return;
#endif
    u16 c;

    switch (p->state) {
    case 0:
        fx_type21_init(p);
    case 1:
        fx_type21_chase_step(p);
        break;
    }
    if (players[0].unk_3DD != 0 || players[1].unk_3DD != 0) {
        c = p->flags | 0x40;
    } else {
        c = p->flags & 0xFFBF;
    }
    p->flags = c;
}

void fx_type22_init(FxObj *);
void fx_type22_follow_bone_loop(FxObj *);

void fx_type22_update(FxObj *p)
{
#ifdef PORT_PS1
    p->flags &= 0xFFBF;
    return;
#endif
    u8 v = p->state;
    Player *q;
    u16 f;

    switch (v) {
    case 0:
        fx_type22_init(p);
        /* fallthrough */
    case 1:
        fx_type22_follow_bone_loop(p);
        break;
    }

    q = players;
    if (q->unk_3DD != 0 || FIELD(q, u8, 0x1E3D) != 0) {
        f = p->flags | 0x40;
    } else {
        f = p->flags & 0xFFBF;
    }
    p->flags = f;
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);

void fx_type22_init(FxObj *p)
{
    u8 *a;
    u8 *b;
    u16 *t;
    u16 *u;

    p->unk_00E = -7;
    p->state += 1;
    p->flags |= 0x60;
    a = (u8 *)p + 0x58;
    SetPolyFT4_maybe(a);
    b = (u8 *)p + 0x80;
    SetPolyFT4_maybe(b);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    t = (u16 *)fx_tpages;
    p->prims[0].tpage = t[0x12];
    p->prims[1].tpage = t[0x12];
    u = (u16 *)D_80347710;
    p->prims[0].clut = u[0x12];
    p->prims[1].clut = u[0x12];
    SetSemiTrans_maybe(a, 1);
    SetSemiTrans_maybe(b, 1);
    p->quad = D_800237E0;
    if (p->counter == 0) {
        p->duration = 0;
    } else {
        p->duration = 4;
    }
}

s32 fighter_move_active_wait_test(s32 a0, s32 a1)
{
    Player *p;
    Move *m;

    if (a0 & 8)
        p = players;
    else
        p = (Player *)D_802A0958;
    m = p->move;
    if (a1 != m->limbs[0])
        return 1;
    return p->anim_frame < m->active_start;
}

void scene10_nop(void)
{
}

void scene12_nop(void)
{
}

void RotMatrix(s16 *, void *);
void ApplyMatrix(void *, s16 *, s32 *);
s32 vec_atan_angle();
s32 vec_length_by_angle(s16, s16, s32);
void sound_slot_play(s32, s32);
s32 rand(void);
s32 sound_is_playing(s32);

s32 stage_event_pick(void)
{
    s32 mat[8];
    s16 m[4];
    s32 out[4];
    unsigned short n0;
    s32 i;
    s32 s3;
    s32 s2;
    s32 r;
    s32 zz;
    s32 k;
    s32 t2;
    s16 *q;
    s16 *base;
    s16 *p;
    Player *pl;
    u8 *e;
    Player *pn;
    u16 t;

    i = 0;
    do {
        D_80347700[i] = (u16)D_80347700[i] + (rand() & 0xF);
        i++;
    } while (i < 5);

    t = D_80243A6C[0] + 1;
    D_80243A6C[0] = t;
    if ((s16)t == 0x3C) {
        D_80347708[0] = 0x7FFF;
    } else if ((s16)t == 0x82) {
        D_80347706[0] = 0x7FFF;
    }

    i = 0;
    pl = players;
    e = stage_camera;
    base = D_80347700;
    n0 = 0;
    q = base;
loop:
    if (*q > *(s16 *)(D_80023818 + i * 4)) {
        s3 = (pl[0].cur[0] + pl[1].cur[0]) >> 1;
        m[0] = (u16)pl[0].cur[0] - s3;
        pn = &pl[n0];
        s2 = (pl[0].cur[2] + pl[1].cur[2]) >> 1;
        m[2] = (u16)pn->cur[2] - s2;
        r = vec_atan_angle(m[0], m[2]);
        do {
            do {
                r = vec_length_by_angle(m[0], m[2], r);
                zz = (r >> 1) + r;
                m[0] = FIELD(e, u16, 0x14) - s3;
                m[2] = FIELD(e, u16, 0x1C) - s2;
                k = -vec_atan_angle(m[0], m[2]);
            } while (0);
            t2 = rand();
            m[0] = 0;
            { s32 u = k - 0x3FF; k = u + (t2 & 0x7FF); }
            m[1] = k;
            m[2] = 0;
            RotMatrix(m, mat);
            m[0] = 0;
            m[1] = 0;
            m[2] = zz;
            ApplyMatrix(mat, m, out);
            D_803476F0[0] = out[0] + s3;
            D_803476F0[2] = out[2] + s2;
        } while (0);
        D_803476F0[1] = -(rand() & 0x7FF) - 0x600;
        D_80243A6A = i;
        *q = 0;
        if (i >= 3) {
            s32 j = 0;
            p = base;
            do {
                *p -= *p >> 2;
                p++;
            } while (++j < 5);
        }
        switch (i) {
        case 0:
            if (sound_is_playing(0x1C) != 0)
                return 1;
            sound_slot_play(0x121, 0x1C);
            break;
        case 1:
            if (sound_is_playing(0x1C) != 0)
                return 1;
            sound_slot_play(0x123, 0x1C);
            break;
        case 2:
            if (sound_is_playing(0x1C) != 0)
                return 1;
            sound_slot_play(0x124, 0x1C);
            break;
        case 3:
        case 4:
            sound_slot_play(0x122, 0x1D);
            break;
        }
        return 1;
    }
    i++;
    q++;
    if (i < 5)
        goto loop;
    return 0;
}

void effects_entry_pair_load(s32);
s32 stage_event_pick(void);
void hit_light_set(void *, u8 *);

void stage_event_step(void)
{
    u8 *s0;
    s32 s1;
    s32 temp;

    if (STAGE_SELECTOR() == 4 && (D_80243A68 != -1 || stage_event_pick() != 0)) {
        D_80243A68 = (u16)D_80243A68 + 1;
        switch (D_80243A6A) {
        case 0:
            s0 = D_80023830;
            s1 = 0xF;
            break;
        case 1:
            s0 = D_80023854;
            s1 = 0x10;
            break;
        case 2:
            s0 = D_80023878;
            s1 = 0x11;
            break;
        case 3:
            s0 = D_8002389C;
            s1 = 0x12;
            break;
        case 4:
            s0 = D_800238A4;
            s1 = 0x13;
            break;
        case 5:
            s0 = D_800238AC;
            s1 = 0x14;
            break;
        }
        if (D_80243A6A == 4 && (s8)s0[D_80243A68] == -1) {
            s0 = D_800238AC;
            s1 = 0x14;
            D_80243A6A = 5;
            D_80243A68 = 0;
        }
        temp = (s8)s0[D_80243A68];
        switch (temp) {
        case -1:
            D_80243A68 = (s16)temp;
        case 0:
            effects_entry_pair_load(4);
            break;
        case 1:
            effects_entry_pair_load(s1);
            hit_light_set(D_803476F0, (u8 *)(D_80023800 + D_80243A6A * 4));
            break;
        }
    }
}

s32 rand(void);

void stage_event_init(void)
{
    s16 *p;

    D_80243A68 = -1;
    D_80243A6C[0] = 0;
    D_80347700[0] = rand() & 0x3FF;
    p = D_80347700;
    p[1] = rand() & 0x3FF;
    p[2] = rand() & 0x3FF;
    p[3] = rand() & 0x7FF;
    p[4] = rand() & 0x7FF;
}

void archive_file_count(u32 n);
s32 archive_file_load(u32 dest, u32 archive, s32 idx);
void portrait_decode(void *src, void *dst);
s32 vram_tim_list_load(void *a0);
s32 stage7_anim_disable_test(void);
void *OpenTIM(void *);
void *ReadTIM(void *);
s32 GetTPage(s32, s32, s32, s32);
s32 GetClut(s32, s32);
s32 LoadClut2(void *, s32, s32);
void DrawSync(s32);

void stage_textures_load(void)
{
    struct {
        u32 mode;
        s16 *crect;
        void *caddr;
        void *prect;
        void *paddr;
    } t;
#ifdef PORT_PS1
    u8 *arc = port_scratch_lo();
    u8 *sp28 = port_scratch_hi();
#else
    u8 sp28[0x26548];
    u8 arc[0x19808];
#endif
    u16 clut[16];
    s32 n;
    s32 i;
    s32 j;
    u8 *p;

#ifdef PORT_PS1
    if (!port_credits_kept(10, 1))
#endif
    {
    archive_file_count(5);
    archive_file_load((u32)arc, 5, 0);
    portrait_decode(arc, sp28);
    vram_tim_list_load(sp28);
    }

    ((s32 *)fx_tpages)[0x00] = GetTPage(0, 1, 0x3C0, 0) & 0xFFFF;
    ((s32 *)fx_tpages)[0x01] = GetTPage(0, 1, 0x380, 0) & 0xFFFF;
#ifdef PORT_PS1
    if (port_vram_combat())
        ((s32 *)fx_tpages)[0x01] = GetTPage(0, 1, 0x180, 0) & 0xFFFF;   /* see vram_tim_list_load */
#endif
    ((s32 *)fx_tpages)[0x02] = GetTPage(0, 0, 0x380, 0x300) & 0xFFFF;
    ((s32 *)fx_tpages)[0x03] = GetTPage(0, 0, 0x3C0, 0x300) & 0xFFFF;
    ((s32 *)fx_tpages)[0x04] = GetTPage(0, 1, 0, 0x200) & 0xFFFF;
    ((s32 *)fx_tpages)[0x05] = GetTPage(0, 1, 0, 0x300) & 0xFFFF;
    ((s32 *)fx_tpages)[0x06] = GetTPage(0, 1, 0x40, 0x200) & 0xFFFF;
    ((s32 *)fx_tpages)[0x07] = GetTPage(0, 1, 0x40, 0x300) & 0xFFFF;
    ((s32 *)fx_tpages)[0x08] = GetTPage(0, 1, 0x80, 0x200) & 0xFFFF;
    ((s32 *)fx_tpages)[0x09] = GetTPage(0, 1, 0x80, 0x300) & 0xFFFF;
    ((s32 *)fx_tpages)[0x0A] = GetTPage(0, 1, 0xC0, 0x200) & 0xFFFF;
    ((s32 *)fx_tpages)[0x0B] = GetTPage(0, 1, 0xC0, 0x300) & 0xFFFF;
    ((s32 *)fx_tpages)[0x0C] = GetTPage(0, 1, 0x100, 0x200) & 0xFFFF;
    ((s32 *)fx_tpages)[0x0D] = GetTPage(0, 1, 0x100, 0x300) & 0xFFFF;
    ((s32 *)fx_tpages)[0x0E] = GetTPage(0, 1, 0x140, 0x200) & 0xFFFF;
    ((s32 *)fx_tpages)[0x0F] = GetTPage(0, 1, 0x140, 0x300) & 0xFFFF;
    ((s32 *)fx_tpages)[0x10] = GetTPage(0, 1, 0x180, 0x200) & 0xFFFF;
    ((s32 *)fx_tpages)[0x11] = GetTPage(0, 1, 0x180, 0x300) & 0xFFFF;
    ((s32 *)fx_tpages)[0x12] = GetTPage(0, 1, 0x1C0, 0x200) & 0xFFFF;
    ((s32 *)fx_tpages)[0x13] = GetTPage(0, 1, 0x1C0, 0x300) & 0xFFFF;

    ((s32 *)D_80347710)[0x00] = GetClut(0x200, 0xFF) & 0xFFFF;
    ((s32 *)D_80347710)[0x01] = GetClut(0x210, 0xFF) & 0xFFFF;
    ((s32 *)D_80347710)[0x02] = GetClut(0x220, 0xFF) & 0xFFFF;
    ((s32 *)D_80347710)[0x03] = GetClut(0x230, 0xFF) & 0xFFFF;
    ((s32 *)D_80347710)[0x04] = GetClut(0x240, 0xFF) & 0xFFFF;
    ((s32 *)D_80347710)[0x05] = GetClut(0x250, 0xFF) & 0xFFFF;
    ((s32 *)D_80347710)[0x06] = GetClut(0x260, 0xFF) & 0xFFFF;
    ((s32 *)D_80347710)[0x07] = GetClut(0x200, 0xF3) & 0xFFFF;
    ((s32 *)D_80347710)[0x08] = GetClut(0x210, 0xF3) & 0xFFFF;
    ((s32 *)D_80347710)[0x09] = GetClut(0x220, 0xF3) & 0xFFFF;
    ((s32 *)D_80347710)[0x0A] = GetClut(0x230, 0xF3) & 0xFFFF;

    n = 5;
    switch (STAGE_SELECTOR()) {
    case 2:
        archive_file_load((u32)arc, n, 9);
        portrait_decode(arc, sp28);
        OpenTIM(sp28);
        ReadTIM(&t);
        LoadClut2(t.caddr, 0x270, 0x40);
        DrawSync(0);
        archive_file_load((u32)arc, n, 0xA);
        portrait_decode(arc, sp28);
        OpenTIM(sp28);
        ReadTIM(&t);
        *(s32 *)D_8034772C = LoadClut2(t.caddr, 0x270, 0xFF) & 0xFFFF;
        DrawSync(0);
        break;
    case 3:
        archive_file_load((u32)arc, n, 7);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        archive_file_load((u32)arc, n, 8);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        break;
    case 4:
        archive_file_load((u32)arc, n, 6);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        break;
    case 6:
        archive_file_load((u32)arc, n, 1);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        archive_file_load((u32)arc, n, 2);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        archive_file_load((u32)arc, n, 3);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        break;
    case 7:
        if (stage7_anim_disable_test() != 0) {
            archive_file_load((u32)arc, n, 0xC);
            portrait_decode(arc, sp28);
            vram_tim_list_load(sp28);
        } else {
            archive_file_load((u32)arc, n, 0xB);
            portrait_decode(arc, sp28);
            vram_tim_list_load(sp28);
        }
        break;
    case 11:
        archive_file_load((u32)arc, n, 4);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        archive_file_load((u32)arc, n, 5);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        break;
    }

    archive_file_count(6);
    if (D_802434E6 != 0) {
        archive_file_load((u32)arc, 6, 9);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
    }

    switch (STAGE_SELECTOR()) {
    case 7:
        if (stage7_anim_disable_test() == 0) {
            archive_file_load((u32)arc, 6, 0);
            portrait_decode(arc, sp28);
            vram_tim_list_load(sp28);
            archive_file_load((u32)arc, 6, 1);
            portrait_decode(arc, sp28);
            vram_tim_list_load(sp28);
            archive_file_load((u32)arc, 6, 2);
            portrait_decode(arc, sp28);
            vram_tim_list_load(sp28);
        }
        return;
    case 14:
        archive_file_load((u32)arc, 6, 3);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        archive_file_load((u32)arc, 6, 4);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        archive_file_load((u32)arc, 6, 5);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        archive_file_load((u32)arc, 6, 6);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        archive_file_load((u32)arc, 6, 7);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        archive_file_load((u32)arc, 6, 8);
        portrait_decode(arc, sp28);
        vram_tim_list_load(sp28);
        for (i = 0; i < 0x20; i++) {
            p = (u8 *)(i * 48 + (u32)D_80023A10);
            for (j = 0; j < 0x10; j++, p += 3) {
                clut[j] = p[0] | (p[1] << 5) | (p[2] << 10);
            }
            LoadClut2(clut, ((struct { s16 x; s16 y; } *)D_80023990)[i].x, ((struct { s16 x; s16 y; } *)D_80023990)[i].y);
            DrawSync(0);
        }
        break;
    }
}

extern const u8 code_table_8015CD78[] ALIAS("D_8001110C");

typedef struct {
    u8 a;
    u8 b;
    u8 flag;
} Rec3_8015CD78;

/* Looks up one byte per fighter slot in the 8-column table D_8001110C (row = word k of char_select, column = word
   k+4), stores the four bytes as two (a, b) pairs at D_80243A70, then flags each pair whose two bytes are both in
   0x40-0x43 or equal to 0x6E */
void slot_pair_codes_update(void)
{
    Rec3_8015CD78 *r;
    s32 i;
    u8 c0;
    u8 c1;
    u8 c2;
    u8 c3;
    u32 v;
    u32 a;

    c0 = code_table_8015CD78[((s32 *)char_select)[0] * 8 + ((s32 *)char_select)[4]];
    c1 = code_table_8015CD78[((s32 *)char_select)[1] * 8 + ((s32 *)char_select)[5]];
    c2 = code_table_8015CD78[((s32 *)char_select)[2] * 8 + ((s32 *)char_select)[6]];
    c3 = code_table_8015CD78[((s32 *)char_select)[3] * 8 + ((s32 *)char_select)[7]];
    D_80243A71[0] = c1;
    D_80243A73 = c2;
    D_80243A70 = c0;
    D_80243A74[0] = c3;

    r = (Rec3_8015CD78 *)&D_80243A70;
    for (i = 0; i < 2; i++) {
        v = r[i].a;
        a = r[i].b;
        if ((((v - 0x40) < 4U) || v == 0x6E) &&
            (((a - 0x40) < 4U) || a == 0x6E)) {
            r[i].flag = 1;
        } else {
            r[i].flag = 0;
        }
    }
}

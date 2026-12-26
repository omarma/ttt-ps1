/* Arcade program, 80156CB8 to 8015A584: hit effects, one state machine per type (1 to 18). */
#include "common.h"

void fx_free(FxObj *p)
{
    FxObj *h;
    FxObj *a;
    FxObj *b;

    if (p->flags & 0x80) {
        a = p->prev;
        b = p->next;
        h = fx_free_list;
        AS_RAW(FxObj *, a->next) = b;
        b->prev = p->prev;
        h->next = p;
        p->prev = h;
        AS_RAW(FxObj *, p->next) = (FxObj *)&fx_free_list;
        fx_free_list = p;
        p->flags = 0;
    }
}

void fx_obj_retire(FxObj *p)
{
    p->type = 0;
    p->state = 0;
    p->flags = 0x80;
}

void SetSemiTrans_maybe(void *, s32);
void SetPolyFT4_maybe(void *);
s32 rand(void);

void fx_type1_init(FxObj *p)
{
    s32 a;
    s32 b;
    s32 r;

    p->state = p->state + 1;
    p->flags = p->flags | 0x40;
    SetPolyFT4_maybe((u8 *)p + 0x58);
    SetPolyFT4_maybe((u8 *)p + 0x80);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    AS_RAW(u16, p->prims[0].tpage) = *(volatile u16 *)fx_tpages;
    AS_RAW(u16, p->prims[1].tpage) = *(volatile u16 *)fx_tpages;
    AS_RAW(u16, p->prims[0].clut) = *(volatile u16 *)D_80347710;
    p->prims[1].clut = *(volatile u16 *)D_80347710;
    SetSemiTrans_maybe((u8 *)p + 0x58, 1);
    SetSemiTrans_maybe((u8 *)p + 0x80, 1);
    p->quad = D_80022FFC;
    a = rand();
    b = rand();
    r = a | (b << 16);
    p->duration = ((r >> 4) & 0x1F) + 0xA;
    p->frame = (r >> 6) & 0x1FF;
    p->counter = 0;
    p->link = ((r >> 8) & 0x1FF) + 0x680;
    p->motion.pitch = p->motion.pitch + ((((r & 0x7FF) - 0x3FF) * 2) / 3);
    p->motion.yaw = p->motion.yaw + (((((r >> 2) & 0x7FF) - 0x3FF) * 2) / 3);
}

void fx_obj_retire(FxObj *);
void fx_random_direction(FxMotion *);

void fx_type1_particle_step(FxObj *p)
{
    s32 n;
    s32 k;
    u8 *t;

    n = p->counter + 1;
    p->counter = n;
    if (n < p->duration) {
        k = p->duration >> 1;
        if (k == 0)
            k = 1;
        k = (n * 16) / k;
        t = &D_80022FB8[k * 2];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u0 = t[0];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0xF;
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0xF;
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0xF;
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0xF;

        k = (p->counter * 0x7FF) / p->duration;
        k &= 0xFFF;
        k = sin_table[k + 0x400];
        k = (k + 0x7FFF) / 2;
        p->motion.speed = (s16)(FIELD(p, u16, 0x4C) +
            (((p->link - p->frame) * k) >> 15));
        fx_random_direction(&p->motion);

        p->motion.pos.x += p->motion.vx;
        p->motion.pos.y += p->motion.vy;
        p->motion.pos.z += p->motion.vz;
        if (p->motion.pos.y < 0)
            return;
    }
    fx_obj_retire(p);
}

void fx_random_direction(FxMotion *);
void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
s32 rand(void);

void fx_type2_init(FxObj *p)
{
    u8 *s0;
    u8 *s1;
    s32 r;
    s32 v;
    s32 a;
    s32 b;
    s32 c;
    s32 d;
    s32 e;

    s1 = (u8 *)p + 0x58;
    p->state = p->state + 1;
    p->flags |= 0x40;
    SetPolyFT4_maybe(s1);
    s0 = (u8 *)p + 0x80;
    SetPolyFT4_maybe(s0);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    AS_RAW(u16, p->prims[0].tpage) = *(volatile u16 *)fx_tpages;
    AS_RAW(u16, p->prims[1].tpage) = *(volatile u16 *)fx_tpages;
    AS_RAW(u16, p->prims[0].clut) = *(volatile u16 *)D_80347710;
    p->prims[1].clut = *(volatile u16 *)D_80347710;
    SetSemiTrans_maybe(s1, 1);
    SetSemiTrans_maybe(s0, 1);
    p->quad = D_80022FFC;
    r = rand();
    r = r | (rand() << 16);
    v = ((r >> 12) & 0x7FF) * 5;
    p->duration = ((r >> 10) & 0x1F) + 0x14;
    p->counter = 0;
    a = p->motion.pos.x - 0x7F;
    p->motion.pos.x = a + (r & 0xFF);
    b = p->motion.pos.y - 0x7F;
    p->motion.pos.y = b + ((r >> 2) & 0xFF);
    c = p->motion.pos.z - 0x7F;
    p->motion.pos.z = c + ((r >> 4) & 0xFF);
    d = p->motion.pitch - 0x3F;
    p->motion.pitch = d + ((r >> 6) & 0x7F);
    e = p->motion.yaw - 0x3F;
    p->motion.yaw = e + ((r >> 8) & 0x7F);
    if (v < 0) {
        v += 3;
    }
    p->motion.speed = v >> 2;
    fx_random_direction(&p->motion);
    p->motion.pos.x = p->motion.pos.x + (FIELD(p, s32, 0x20) >> 13);
    p->motion.pos.y = p->motion.pos.y + (FIELD(p, s32, 0x24) >> 13);
    p->motion.pos.z = p->motion.pos.z + (FIELD(p, s32, 0x28) >> 13);
}

void fx_obj_retire(FxObj *);

void fx_type2_particle_step(FxObj *p)
{
    s32 n;
    s32 k;
    u8 *t;

    n = p->counter + 1;
    p->counter = n;
    if (n < p->duration) {
        k = p->duration >> 1;
        if (k == 0)
            k = 1;
        k = (n * 16) / k;
        t = &D_80022FB8[k * 2];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u0 = t[0];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0xF;
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0xF;
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0xF;
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0xF;
        p->motion.pos.x += p->motion.vx;
        p->motion.pos.y += p->motion.vy;
        p->motion.pos.z += p->motion.vz;
        if (p->motion.pos.y < 0)
            return;
    }
    fx_obj_retire(p);
}

void fx_type3_init(void *);
void fx_type3_follow_limb(FxObj *);
FxObj *fx_alloc(void);
s32 rand(void);
void hit_light_set(void *, u8 *);

void fx_type3_update(FxObj *p)
{
    u8 v;
    s32 var;
    FxObj *e;
    s32 r;

    v = p->state;
    switch (v) {
    case 0:
        fx_type3_init(p);
        /* fallthrough */
    case 1:
        fx_type3_follow_limb(p);
        break;
    }
    if (p->counter & 0x8000)
        var = D_80243A4C;
    else
        var = D_80243A48;
    if ((var >> p->counter) & 1)
        p->flags = p->flags | 0x40;
    else
        p->flags = p->flags & 0xFFBF;
    if (p->flags & 0x40) {
        if (var < 0) {
            e = fx_alloc();
            if (e != (void *)-1) {
                e->type = 4;
                e->motion.pos.x = p->motion.pos.x;
                e->motion.pos.y = p->motion.pos.y;
                e->motion.pos.z = p->motion.pos.z;
            }
        }
        r = rand();
        if ((r & 0xF) == 0) {
            e = fx_alloc();
            if (e != (void *)-1) {
                e->type = 5;
                e->motion.pos.x = p->motion.pos.x;
                e->motion.pos.y = p->motion.pos.y;
                e->motion.pos.z = p->motion.pos.z;
            }
        }
        if (r & 0x80)
            hit_light_set((u8 *)p + 0x2C, D_80023080);
    }
}

void SetRotMatrix(void *);
void ApplyRotMatrix(void *, s32 *);

void fx_type3_follow_limb(FxObj *p)
{
    Player *q;
    Player *b;
    u8 *t;
    s32 r[3];
    s32 n;
    s32 m;
    s32 k;
    s32 j;

    n = p->counter;
    q = &players[(n & 0x8000) >> 15];
    m = n & 0x7FFF;

    if (m == 6) {
        if (q->character != 0x14) {
            SetRotMatrix((u8 *)q + 0xC58);
            ApplyRotMatrix(D_80023084 + port_char_idx(q->character) * 16, r);
            b = (Player *)((u8 *)q + 0x1E0);
            p->motion.pos.x = r[0] + b->bones[0].world.t[0];
            p->motion.pos.y = r[1] + b->bones[0].world.t[1];
            p->motion.pos.z = r[2] + b->bones[0].world.t[2];
        } else {
            SetRotMatrix((u8 *)q + 0x1068);
            ApplyRotMatrix(D_80023084 + port_char_idx(q->character) * 16, r);
            p->motion.pos.x = r[0] + q->bones[19].world.t[0];
            p->motion.pos.y = r[1] + q->bones[19].world.t[1];
            p->motion.pos.z = r[2] + q->bones[19].world.t[2];
        }
    } else if (m == 0xA) {
        SetRotMatrix((u8 *)q + 0xD98);
        ApplyRotMatrix(D_8002308C + port_char_idx(q->character) * 16, r);
        b = (Player *)((u8 *)q + 0x320);
        p->motion.pos.x = r[0] + b->bones[0].world.t[0];
        p->motion.pos.y = r[1] + b->bones[0].world.t[1];
        p->motion.pos.z = r[2] + b->bones[0].world.t[2];
    } else {
        p->motion.pos.x = q->bones[m].world.t[0];
        p->motion.pos.y = q->bones[m].world.t[1];
        p->motion.pos.z = q->bones[m].world.t[2];
    }

    k = p->duration;
    j = p2_fx_capsule_count_maybe[0];
    k = k + 1;
    p->duration = k;
    t = (u8 *)D_8002301C + (k & 7) * 2;
    FX_PRIM(p, j).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0xF;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0xF;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0xF;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0xF;
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
s32 rand(void);

void fx_type4_init(FxObj *p)
{
    u8 *s1;
    u8 *s2;
    u16 *t;
    s32 x;
    s32 y;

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
    p->quad = D_800232C4;
    p->duration = -1;
    {
    s32 r;
    r = rand();
    r = r | (rand() << 16);
    FIELD(p, s32, 0x24) = 0;
    p->motion.pos.x += (r & 0x7F) - 0x3F;
    p->motion.pos.y += ((r >> 2) & 0x7F) - 0x3F;
    p->motion.pos.z += ((r >> 4) & 0x7F) - 0x3F;
    }
}

void fx_obj_retire(FxObj *);

void fx_type4_step(FxObj *p)
{
    s32 n;
    u8 *t;
    s32 v;

    n = p->duration + 1;
    p->duration = n;
    if (n >= 0x10) {
        fx_obj_retire(p);
        return;
    }
    t = &D_800232A4[n * 2];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0xF;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0xF;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0xF;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0xF;
    v = FIELD(p, s32, 0x24) + 0x12000;
    FIELD(p, s32, 0x24) = v;
    p->motion.pos.y -= v >> 16;
}

void fx_obj_retire(FxObj *);

void fx_type5_step(FxObj *p)
{
    s32 n;
    u8 *t;
    s32 v;

    n = p->counter + 1;
    p->counter = n;
    if (n >= 0x20) {
        fx_obj_retire(p);
        return;
    }
    t = &D_800232E4[n * 2];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0xF;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0xF;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0xF;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0xF;
    v = FIELD(p, s32, 0x24) + 0x12000;
    FIELD(p, s32, 0x24) = v;
    p->motion.pos.y -= v >> 16;
}

s32 fighter_move_active_wait_test(u16 a, s32 b);
void fx_type6_init(FxObj *);
void fx_type6_grow(FxObj *);
void fx_type6_state2_uv(FxObj *);
s32 fx_type6_state3_uv(FxObj *);
FxObj *fx_alloc(void);
void fx_ground_slide(FxMotion *);
void hit_light_set(void *, u8 *);
s32 rand(void);

s32 fx_type6_update_maybe(FxObj *p)
{
    s32 r;
    u8 t;
    FxObj *q;

    if ((p->flags & 2) && fighter_move_active_wait_test(p->flags, 0x18) != 0) {
        p->flags = p->flags & 0xFFFD;
    }
#ifdef PORT_PS1
    if (p->link != 0 && (p->flags & 2) && (u32)(p->state - 1) < 2) {    /* ball of Gon: ends on the opponent */
        Player *opp = &players[(p->flags & 8) != 0];

        if (opp->got_hit != 0) {
            fx_obj_retire(p);
            return 0;
        }
        if (opp->hit_guarded != 0) {
            p->state = 3;
            p->frame = -1;
            p->motion.vx = p->motion.vy = p->motion.vz = 0;
        }
    }
#endif

    t = p->state;
    switch (t) {
    case 0:
        fx_type6_init(p);
    case 1:
        fx_type6_grow(p);
        break;
    case 2:
        fx_type6_state2_uv(p);
        break;
    case 3:
        fx_type6_state3_uv(p);
        break;
    }

    p->unk_038 = p->motion.pos.x;
    p->unk_03C = p->motion.pos.y;
    p->unk_040 = p->motion.pos.z;
    p->motion.pos.x += p->motion.vx;
    p->motion.pos.y += p->motion.vy;
    p->motion.pos.z += p->motion.vz;

    if (p->motion.pos.y >= -0xD7) {
        p->motion.pos.y = -0xD8;
        AS(s16, p->motion.pitch) = 0;
        FIELD(p, s32, 0x24) = 0;
        fx_ground_slide(&p->motion);
    }

    r = rand();
    if ((r & 0x3F) == 0) {
        q = fx_alloc();
        if (q != (void *)-1) {
            q->type = 7;
            q->motion.pos.x = p->motion.pos.x;
            q->motion.pos.y = p->motion.pos.y;
            q->motion.pos.z = p->motion.pos.z;
            q->motion.pitch = p->motion.pitch;
            q->motion.yaw = p->motion.yaw;
        }
    }

#ifdef PORT_PS1
    if (p->motion.pos.y == -0xD8 && p->link == 0) {
#else
    if (p->motion.pos.y == -0xD8) {
#endif
        r = rand();
        if ((r & 0x7F) == 0) {
            q = fx_alloc();
            if (q != (void *)-1) {
                q->type = 9;
                q->motion.pos.x = p->motion.pos.x;
                q->motion.pos.z = p->motion.pos.z;
            }
        }
    }

    if ((u32)(p->state - 1) < 2 && (r & 0xF) == 0)
        hit_light_set((u8 *)p + 0x2C, fx_fire_light_maybe);
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
void fx_random_direction(FxMotion *);
s32 rand(void);

void fx_type6_init(FxObj *p)
{
    void *a;
    void *b;
    s32 t;
    u8 *v;
    u16 *q;
    u16 *r;
    s32 x;
    u16 y;

    a = (u8 *)p + 0x58;
    p->state += 1;
    p->flags |= 0x42;
    SetPolyFT4_maybe(a);
    b = (u8 *)p + 0x80;
    SetPolyFT4_maybe(b);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    q = (u16 *)(fx_tpages + 0);
    p->prims[0].tpage = q[2];
    p->prims[1].tpage = q[2];
    r = (u16 *)(D_80347710 + 0);
    p->prims[0].clut = r[8];
    p->prims[1].clut = r[8];
    SetSemiTrans_maybe(a, 1);
    SetSemiTrans_maybe(b, 1);
    t = rand();
    t |= rand() << 16;
#ifdef PORT_PS1
    if (p->link != 0) {
#define BALL 300
        static const s16 ball[2][4][4] = {{{BALL, -BALL}, {-BALL, -BALL}, {BALL, BALL}, {-BALL, BALL}},
                                          {{-BALL, -BALL}, {BALL, -BALL}, {-BALL, BALL}, {BALL, BALL}}};
        p->quad = (void *)ball[t & 1];
        p->duration = ((t >> 2) & 3) + 5;
        AS(u16, p->motion.speed) = 0x800;
        p->counter = 0;
        p->frame = 0;
        fx_random_direction(&p->motion);
        return;
    }
#endif
    p->quad = (t & 1) ? D_80023344 : D_80023364;
    p->duration = ((t >> 2) & 3) + 5;
    AS(u16, p->motion.speed) = 0xA00;
    p->counter = 0;
    p->frame = 0;
    x = p->motion.pitch;
    y = p->motion.yaw;
    x = x - 0x3F;
    x += (t >> 4) & 0x7F;
    y = y - 0x1F;
    y += (t >> 6) & 0x3F;
    p->motion.pitch = x;
    p->motion.yaw = y;
    fx_random_direction(&p->motion);
}

s32 rand(void);
void fx_random_direction(FxMotion *);

void fx_type6_grow(FxObj *p)
{
    s32 n;
    u8 *t;

    t = &D_80023384[(p->frame & 7) * 2];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x3F;
    n = p->frame + 1;
    p->frame = n;
    if (n >= 8) {
        p->state = p->state + 1;
        p->frame = rand();
#ifdef PORT_PS1
        if (p->link != 0)
            return;
#endif
        p->motion.speed = 0x1000;
        fx_random_direction(&p->motion);
    }
}

void fx_type6_state2_uv(FxObj *p)
{
    s32 n;
    s32 c;
    s32 k;
    u8 *t;

    n = p->frame;
    k = p2_fx_capsule_count_maybe[0];
    n = n + 1;
    p->frame = n;
#ifdef PORT_PS1
    if (p->link != 0)
        n &= 3;
#endif
    t = &D_80023394[(n & 7) * 2];
    FX_PRIM(p, k).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x3F;
    c = p->counter + 1;
    p->counter = c;
    if (c < p->duration)
        return;
    p->frame = -1;
    p->state += 1;
}

void fx_obj_retire(FxObj *);

s32 fx_type6_state3_uv(FxObj *p)
{
    FxObj *q;
    s32 n;
    s32 a;
    u8 *t;
    u16 v;

    q = (FxObj *)((u8 *)p + p2_fx_capsule_count_maybe[0] * 40);
    AS_RAW(u16, q->prims[0].tpage) = *(u16 *)fx_tpages;
    AS_RAW(u16, q->prims[0].clut) = *(u16 *)(D_80347710 + 0x14);
    n = p->frame + 1;
    p->frame = n;
    if (n >= 7) {
        fx_obj_retire(p);
        return;
    }
    a = n & 7;
    t = &D_800233A4[a * 2];
    AS_RAW(u8, q->prims[0].u0) = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x1F;
    v = p->flags;
    if (v & 2) {
        if (D_800233B4[a] == 0) {
            p->flags = v & 0xFFFD;
        }
    }
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
void fx_random_direction(FxMotion *);
s32 rand(void);

void fx_type7_init(FxObj *p)
{
    u8 *q;
    u8 *r;
    volatile u16 *w;
    s32 t;
    s32 v;
    s32 x;
    s32 y;

    q = (u8 *)p + 0x58;
    p->state = p->state + 1;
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
    w = (volatile u16 *)D_80347710;
    p->prims[0].clut = w[4];
    p->prims[1].clut = w[4];
    SetSemiTrans_maybe(q, 1);
    SetSemiTrans_maybe(r, 1);
    t = rand();
    t = t | (rand() << 16);
    v = ((t >> 12) & 0x3FF) * 5;
    p->counter = 0;
    p->motion.speed = v / 4 + 0x200;
    if (p->type == 7) {
        p->quad = D_800233FC;
        p->duration = (t >> 10) & 0x1F;
        p->motion.pos.x += (t & 0xFF) - 0x7F;
        p->motion.pos.y += ((t >> 2) & 0xFF) - 0x7F;
        p->motion.pos.z += ((t >> 4) & 0xFF) - 0x7F;
    } else {
        p->quad = D_8002341C;
        p->duration = 0;
    }
    x = p->motion.pitch;
    y = p->motion.yaw;
    x = x - 0x3F;
    x = x + ((t >> 6) & 0x7F);
    y = y - 0x3F;
    y = y + ((t >> 8) & 0x7F);
    p->motion.pitch = x;
    p->motion.yaw = y;
    fx_random_direction(&p->motion);
}

void fx_type7_state1_uv(FxObj *p)
{
    s32 n;
    s32 k;
    u8 *t;

    n = p->counter + 1;
    k = p2_fx_capsule_count_maybe[0];
    p->counter = n;
    t = &D_800233BC[n & 0x1E];
    FX_PRIM(p, k).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x1F;
    if (p->counter >= p->duration) {
        p->counter = -1;
        p->state += 1;
    }
}

void fx_obj_retire(FxObj *);

void fx_type7_state2_uv(FxObj *p)
{
    FxObj *q;
    u8 *t;

    p->counter = p->counter + 1;
    if (p->counter >= 0x10) {
        fx_obj_retire(p);
        return;
    }
    q = (FxObj *)((u8 *)p + p2_fx_capsule_count_maybe[0] * 40);
    q->prims[0].clut = D_8034771C[0];
    t = &D_800233DC[p->counter * 2];
    q->prims[0].u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x1F;
}

void fx_type9_state1_uv(FxObj *p)
{
    s32 n;
    s32 k;
    u8 *t;
    s32 v;

    k = p2_fx_capsule_count_maybe[0];
    n = p->counter + 1;
    p->counter = n;
    t = &D_8002343C[n & 0x1E];
    FX_PRIM(p, k).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x1F;
    v = p->duration - 1;
    p->duration = v;
    if (v < 0) {
        p->counter = -1;
        p->state += 1;
    }
}

void fx_obj_retire(FxObj *);

void fx_type9_state2_fall_uv(FxObj *p)
{
    s32 n;
    u8 *t;
    s32 v;
    FxObj *e;

    n = p->counter + 1;
    p->counter = n;
    if (n >= 0x20) {
        fx_obj_retire(p);
        return;
    }
    e = (FxObj *)((u8 *)p + p2_fx_capsule_count_maybe[0] * 40);
    e->prims[0].clut = D_8034771C[0];
    v = FIELD(p, s32, 0x24) + 0xFFFDC000;
    FIELD(p, s32, 0x24) = v;
    p->motion.pos.y += v >> 16;
    t = &D_8002345C[p->counter & 0x1E];
    e->prims[0].u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x1F;
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
void fx_random_direction(FxMotion *);
s32 rand(void);

void fx_type10_init(FxObj *p)
{
    void *s1;
    void *s2;
    volatile u8 *q;
    s32 r1;
    s32 r2;
    s32 t;
    s32 x;
    s32 y;

    s2 = (u8 *)p + 0x58;
    p->state = p->state + 1;
    p->flags |= 0x42;
    SetPolyFT4_maybe(s2);
    s1 = (u8 *)p + 0x80;
    SetPolyFT4_maybe(s1);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    q = (volatile u8 *)D_80347710;
    AS_RAW(u16, p->prims[0].clut) = *(volatile u16 *)(q + 0x18);
    p->prims[1].clut = *(volatile u16 *)(q + 0x18);
#ifdef PORT_PS1
    if (p->link != 0) {
        Player *o = &players[(p->flags & 8) == 0];

        p->prims[0].clut = p->prims[1].clut = GetClut(AS(s16, o->unk_11EC) + PORT_GAS_CLUT_X, AS(s16, o->unk_11EE));
    }
#endif
    SetSemiTrans_maybe(s2, 1);
    SetSemiTrans_maybe(s1, 1);
    p->quad = D_8002349C;
    r1 = rand();
    t = r1 | (rand() << 16);
    *(volatile s32 *)((u8 *)p + 0x4C) = -1;
    *(volatile u16 *)((u8 *)p + 0x1C) = 0x300;
    x = *(volatile u16 *)((u8 *)p + 0x14);
    y = *(u16 *)((u8 *)p + 0x16);
    p->motion.pitch = x - 0x7F + (t & 0xFF);
    p->motion.yaw = y - 0x7F + ((t >> 2) & 0xFF);
    fx_random_direction(&p->motion);
}

void fx_obj_retire(FxObj *);

void fx_type10_frame_anim(FxObj *p)
{
    s32 n;
    u8 *t;
    u8 *q;
    FxObj *e;
    u16 f;

    n = p->frame + 1;
    p->frame = n;
    if (n >= 0x15) {
        fx_obj_retire(p);
        return;
    }
    t = &D_800234BC[n * 2];
#ifdef PORT_PS1
    if (port_vram_combat()) {
        /* The 64x64 frames of shared hit sheet 3 (4 x 4 per page at (896,768) and (960,768)) are halved in 1 MiB of
           VRAM: 8 x 2 frames of 32x32 per page at (512,64) and (576,64). */
        s32 k = (((s32 *)D_800234E8)[n] - 2) * 16 + (t[1] >> 6) * 4 + (t[0] >> 6);
        s32 u = (k & 7) << 5;
        s32 v = 0x40 + ((k & 8) << 2);
        s32 page = 8 + (k >> 4);

        if (p->link != 0) {     /* 27 frames, 8 to a row, beside the textures of the fighter (fighter_tex_load) */
            Player *o = &players[(p->flags & 8) == 0];

            k = n * 9 / 7;
            u = (k & 7) << 5;
            v = (AS(s16, o->unk_11EA) & 0x80) + ((k & 0x18) << 2);
            page = ((AS(s16, o->unk_11E8) + PORT_GAS_X) >> 6) | ((AS(s16, o->unk_11EA) & 0x100) >> 4);
        }
        e = (FxObj *)((u8 *)p + p2_fx_capsule_count_maybe[0] * 40);
        e->prims[0].u0 = u;
        e->prims[0].v0 = v;
        e->prims[0].u1 = u + 0x1F;
        e->prims[0].v1 = v;
        e->prims[0].u2 = u;
        e->prims[0].v2 = v + 0x1F;
        e->prims[0].u3 = u + 0x1F;
        e->prims[0].v3 = v + 0x1F;
        e->prims[0].tpage = (*(u16 *)(fx_tpages + 2 * 4) & 0x1E0) | page;
        f = p->flags;
        if ((f & 2) && D_8002353C[n] == 0)
            p->flags = f & 0xFFFD;
        return;
    }
#endif
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x3F;
    f = p->flags;
    if (f & 2) {
        if (D_8002353C[p->frame] == 0) {
            p->flags = f & 0xFFFD;
        }
    }
    e = (FxObj *)((u8 *)p + p2_fx_capsule_count_maybe[0] * 40);
    q = fx_tpages;
    e->prims[0].tpage =
        *(u16 *)(q + ((s32 *)D_800234E8)[p->frame] * 4);
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
s32 rand(void);

void fx_type11_init(FxObj *p)
{
    u8 *s0;
    u8 *s1;
    s32 a;
    s32 v;
    volatile u16 *q;
    volatile u16 *r;

    s1 = (u8 *)p + 0x58;
    p->state = p->state + 1;
    p->flags |= 0x40;
    SetPolyFT4_maybe(s1);
    s0 = (u8 *)p + 0x80;
    SetPolyFT4_maybe(s0);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    q = (volatile u16 *)fx_tpages;
    p->prims[0].tpage = q[2];
    p->prims[1].tpage = q[2];
    r = (volatile u16 *)D_80347710;
    p->prims[0].clut = r[8];
    p->prims[1].clut = r[8];
    SetSemiTrans_maybe(s1, 1);
    SetSemiTrans_maybe(s0, 1);
    p->quad = D_80023344;
    a = rand();
    v = (a << 16) | rand();
    p->counter = (v & 0xF) + 0x3C;
    p->duration = v >> 2;
    if (p->frame != 0) {
        p->unk_038 = D_8029EF12[0];
        return;
    }
    p->unk_038 = D_802A0972[0];
}

FxObj *fx_alloc(void);
s32 rand(void);

void fx_type11_follow_bone(FxObj *p)
{
    s32 c;
    s32 one;
    s32 v;
    Player *b;
    u8 *t;
    FxObj *e;

    p->duration = p->duration + 1;
    if (p->frame != 0)
        b = &players[0];
    else
        b = &players[1];
    {
    s32 i;
    i = p->link;
    p->motion.pos.x = b->bones[i].world.t[0];
    p->motion.pos.y = b->bones[i].world.t[1];
    p->motion.pos.z = b->bones[i].world.t[2];
    }
    t = &D_80023394[p->duration & 0xE];
    FX_PRIM(p, *(s32 *)((u32)p2_fx_capsule_count_maybe)).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x3F;
    if ((rand() & 0x1F) == 0) {
        e = fx_alloc();
        if (e != (void *)-1) {
            e->type = 7;
            e->motion.pos.x = p->motion.pos.x;
            e->motion.pos.y = p->motion.pos.y;
            e->motion.pos.z = p->motion.pos.z;
            e->motion.pitch = 0x400;
            e->motion.yaw = 0;
        }
    }
    c = p->counter - 1;
    p->counter = c;
    if (c < 0) {
        p->counter = -1;
        FIELD(p, s32, 0x24) = 0;
        p->state = p->state + 1;
    }
    one = 1;
    if (p->frame != 0) {
        D_80243A5C = one;
        D_80243A58[0] |= one;
    } else {
        D_80243A60 = one;
        D_80243A58[0] |= 2;
    }
}

typedef struct { u8 pad[0x24]; s32 a24; u8 pad2[8]; s32 a30; } S80159548;
void fx_obj_retire(FxObj *);

void fx_type11_state2_uv(FxObj *p)
{
    s32 n;
    u8 *t;
    s32 v;
    s32 k;
    FxObj *q;

    n = p->counter + 1;
    p->counter = n;
    if (n >= 0x10) {
        fx_obj_retire(p);
        return;
    }
    t = &D_800233A4[n & 0xE];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x1F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x1F;
    ((S80159548 *)p)->a24 += 0xFFFE8000;
    ((S80159548 *)p)->a30 += ((S80159548 *)p)->a24 >> 16;
    k = *(s32 *)((u32)p2_fx_capsule_count_maybe);
    q = (FxObj *)((u8 *)p + k * 40);
    q->prims[0].tpage = *(u16 *)fx_tpages;
    q->prims[0].clut = D_80347724[0];
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
s32 rand(void);

void fx_type12_init(FxObj *p)
{
    u8 *s2;
    u8 *s0;
    s32 a;
    s32 b;
    s32 r;
    u16 *q;

    s2 = (u8 *)p + 0x58;
    p->state = p->state + 1;
    p->flags |= 0x40;
    SetPolyFT4_maybe(s2);
    s0 = (u8 *)p + 0x80;
    SetPolyFT4_maybe(s0);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    AS_RAW(u16, p->prims[0].tpage) = *(volatile u16 *)fx_tpages;
    p->prims[1].tpage = *(volatile u16 *)fx_tpages;
    q = (u16 *)D_80347710;
    p->prims[0].clut = q[2];
    p->prims[1].clut = q[2];
    SetSemiTrans_maybe(s2, 1);
    SetSemiTrans_maybe(s0, 1);
    p->quad = D_80023598;
    a = rand();
    b = rand();
    r = a | (b << 16);
    p->duration = ((r >> 4) & 0x1F) + 0xA;
    p->frame = (r >> 6) & 0x1FF;
    p->counter = 0;
    p->link = ((r >> 8) & 0x1FF) + 0x680;
    p->motion.pitch = p->motion.pitch + ((((r & 0x7FF) - 0x3FF) * 2) / 3);
    p->motion.yaw = p->motion.yaw + (((((r >> 2) & 0x7FF) - 0x3FF) * 2) / 3);
}

void fx_obj_retire(FxObj *);
void fx_random_direction(FxMotion *);

void fx_type12_particle_step(FxObj *p)
{
    s32 n;
    s32 d;
    s32 k;
    s32 m;
    u8 *t;

    n = p->counter + 1;
    d = p->duration;
    p->counter = n;
    if (n < d) {
        k = d >> 1;
        m = n << 4;
        if (k == 0)
            k = 1;
        k = m / k;
        t = &D_80023554[k * 2];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u0 = t[0];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0xF;
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0xF;
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0xF;
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0xF;
        k = (p->counter * 0x7FF) / p->duration;
        k &= 0xFFF;
        k = sin_table[k + 0x400];
        k = (k + 0x7FFF) / 2;
        p->motion.speed = FIELD(p, u16, 0x4C) +
            (((p->link - p->frame) * k) >> 15);
        fx_random_direction(&p->motion);
        p->motion.pos.x += p->motion.vx;
        p->motion.pos.y += p->motion.vy;
        p->motion.pos.z += p->motion.vz;
        if (p->motion.pos.y < 0)
            return;
    }
    fx_obj_retire(p);
}

void SetSemiTrans_maybe(void *, s32);
void SetPolyFT4_maybe(void *);
s32 rand(void);
void fx_random_direction(FxMotion *);

void fx_type13_init(FxObj *p)
{
    void *s1;
    void *s0;
    u16 *t;
    s32 r;
    s32 a;

    s1 = (u8 *)p + 0x58;
    p->state += 1;
    p->flags |= 0x40;
    SetPolyFT4_maybe(s1);
    s0 = (u8 *)p + 0x80;
    SetPolyFT4_maybe(s0);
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
    SetSemiTrans_maybe(s1, 1);
    SetSemiTrans_maybe(s0, 1);
    p->quad = D_80023598;
    r = rand();
    r |= rand() << 16;
    a = ((r >> 12) & 0x7FF) * 5;
    p->duration = ((r >> 10) & 0x1F) + 0x14;
    p->counter = 0;
    p->motion.pos.x += (r & 0xFF) - 0x7F;
    p->motion.pos.y += ((r >> 2) & 0xFF) - 0x7F;
    p->motion.pos.z += ((r >> 4) & 0xFF) - 0x7F;
    p->motion.pitch = (s16)p->motion.pitch - 0x3F + ((r >> 6) & 0x7F);
    p->motion.yaw = (s16)p->motion.yaw - 0x3F + ((r >> 8) & 0x7F);
    if (a < 0) {
        a += 3;
    }
    p->motion.speed = a >> 2;
    fx_random_direction(&p->motion);
    p->motion.pos.x = p->motion.pos.x + (FIELD(p, s32, 0x20) >> 13);
    p->motion.pos.y = p->motion.pos.y + (FIELD(p, s32, 0x24) >> 13);
    p->motion.pos.z = p->motion.pos.z + (FIELD(p, s32, 0x28) >> 13);
}

void fx_obj_retire(FxObj *);

void fx_type13_particle_step(FxObj *p)
{
    s32 n;
    s32 k;
    u8 *t;

    n = p->counter + 1;
    p->counter = n;
    if (n < p->duration) {
        k = p->duration >> 1;
        if (k == 0)
            k = 1;
        k = (n * 16) / k;
        t = &D_80023554[k * 2];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u0 = t[0];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0xF;
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0xF;
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0xF;
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0xF;
        p->motion.pos.x += p->motion.vx;
        p->motion.pos.y += p->motion.vy;
        p->motion.pos.z += p->motion.vz;
        if (p->motion.pos.y < 0)
            return;
    }
    fx_obj_retire(p);
}

void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
s32 vec_atan_angle(s32, s32);
s32 rand(void);
void RotMatrixYXZ(s16 *, void *);
void ApplyMatrix(void *, s16 *, s32 *);

void fx_type15_init(FxObj *p)
{
    s16 v[3];
    s32 o[3];
    u8 m[0x20];
    u8 *s0;
    u8 *s1;
    u16 *tb;
    s16 t;
    s32 r;
    s32 i;
    u8 *b;
    u8 *q;
    u8 *w;
    s32 k;
    s32 g;

    s1 = (u8 *)p + 0x58;
    p->state = p->state + 1;
#ifndef PORT_PS1
    p->flags = p->flags | 0x40;
#endif
    SetPolyFT4_maybe(s1);
    s0 = (u8 *)p + 0x80;
    SetPolyFT4_maybe(s0);
    p->prims[0].r0 = 0x80;
    p->prims[0].g0 = 0x80;
    p->prims[0].b0 = 0x80;
    p->prims[1].r0 = 0x80;
    p->prims[1].g0 = 0x80;
    p->prims[1].b0 = 0x80;
    AS_RAW(u16, p->prims[0].tpage) = *(volatile u16 *)fx_tpages;
    p->prims[1].tpage = *(volatile u16 *)fx_tpages;
    tb = (u16 *)D_80347710;
    p->prims[0].clut = tb[2];
    p->prims[1].clut = tb[2];
    SetSemiTrans_maybe(s1, 1);
    SetSemiTrans_maybe(s0, 1);
    k = -0x100;
    g = D_802434B8;
    p->quad = D_800235BC;
    FIELD(p, s32, 0x24) = 0;

    t = ((s16)(vec_atan_angle(k, g) * 2) * 11) / 10;
    r = rand();
    v[2] = 0;
    v[0] = (FIELD(stage_camera, u16, 0) + (((t * 2) / 3) >> 1)) & 0xFFF;
    v[1] = ((((t * r) >> 15) - (t >> 1)) - FIELD(stage_camera, u16, 4)) & 0xFFF;
    RotMatrixYXZ(v, m);
    v[0] = 0;
    v[1] = 0;
    v[2] = (rand() & 0x1FFF) + 0xA00;
    ApplyMatrix(m, v, o);
    p->motion.pos.x = o[0] + FIELD(stage_camera, s32, 0x14);
    p->motion.pos.y = o[1] + FIELD(stage_camera, s32, 0x18);
    p->motion.pos.z = o[2] + FIELD(stage_camera, s32, 0x1C);
    if (p->counter != 0) {
        p->motion.pos.y = (p->motion.pos.y * (rand() & 0xFFFF)) >> 15;
    }
    FIELD(p, s32, 0x20) = rand() & 0xF;
    FIELD(p, s32, 0x28) = -(rand() & 0xF);
    FIELD(p, s32, 0x24) = 0x18;
    rand();

    b = D_800235B8;
    for (i = 0; i < 2; i++) {
        q = (u8 *)p + i * 0x28;
        w = q + 0x58;
        w[0xC] = b[0];
        w[0xD] = b[1];
        w[0x14] = b[0] + 0xF;
        w[0x15] = b[1];
        w[0x1C] = b[0];
        w[0x1D] = b[1] + 0xF;
        w[0x24] = b[0] + 0xF;
        w[0x25] = b[1] + 0xF;
    }
}

s32 camera_state_is_1(void);
s32 fx_type18_follow_bones_mid(FxObj *);
s32 fx_type11_char21_active_test(void);
void fx_type18_init(Player *);

s32 fx_type18_update(FxObj *p)
{
#ifdef PORT_PS1
    p->flags &= 0xFFBF;
    return 0;
#endif
    s32 n;
    Player *q;
    u8 v = p->state;

    switch (v) {
    case 0:
        fx_type18_init(p);
    case 1:
        fx_type18_follow_bones_mid(p);
        break;
    }
    q = players;
    if (q->unk_3DD != 0 || FIELD(q, u8, 0x1E3D) != 0) {
        p->flags |= 0x40;
        if (camera_state_is_1() != 0 && fx_type11_char21_active_test() == 0) {
            n = p->link;
            if (n == 0x80)
                return;
            n += 4;
            p->link = n;
            if (n > 0x80)
                p->link = 0x80;
        } else {
            n = p->link;
            if (n == 0)
                goto clear;
            n -= 4;
            p->link = n;
            if (n < 0)
                p->link = 0;
        }
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).r0 = FIELD(p, u8, 0x50);
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).g0 = FIELD(p, u8, 0x50);
        FX_PRIM(p, p2_fx_capsule_count_maybe[0]).b0 = FIELD(p, u8, 0x50);
        return;
    }
clear:
    p->flags &= 0xFFBF;
}

FxObj *fx_alloc(void);

/* Follows the middle of the bones 13 and 16 of player_5 (Unknown's wolf, which the PS1 does not load), with an
   animation of 36 pictures */
s32 fx_type18_follow_bones_mid(FxObj *p)
{
#ifdef PORT_PS1
    return 0;
#endif
    Player *g;
    s32 n;
    s32 idx;
    s32 k;
    s32 v;
    u8 *t;
    FxObj *e;
    u8 *b;

    g = &player_5;
    p->motion.pos.x = (g->bones[13].world.t[0] + g->bones[16].world.t[0]) >> 1;
    p->motion.pos.y = (g->bones[13].world.t[1] + g->bones[16].world.t[1]) >> 1;
    n = p->duration + 1;
    idx = n >> 1;
    p->motion.pos.z = (g->bones[13].world.t[2] + g->bones[16].world.t[2]) >> 1;
    p->duration = n;
    if (idx >= 0x24) {
        p->duration = 0;
        idx = 0;
    }
    t = &D_800235DC[idx * 2];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u0 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v0 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u1 = t[0] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v1 = t[1];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u2 = t[0];
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v2 = t[1] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).u3 = t[0] + 0x3F;
    FX_PRIM(p, p2_fx_capsule_count_maybe[0]).v3 = t[1] + 0x3F;
    b = fx_tpages;
    e = (FxObj *)((u8 *)p + p2_fx_capsule_count_maybe[0] * 40);
    e->prims[0].tpage = *(u16 *)(b + D_80023624[idx] * 4);
    k = p->frame + 1;
    p->frame = k;
    if ((k & 0x1F) == 0) {
        e = fx_alloc();
        if (e != (FxObj *)-1) {
            e->type = 0x15;
            e->motion.pos.x = p->motion.pos.x;
            e->motion.pos.y = p->motion.pos.y;
            v = p->motion.pos.z;
            e->unk_038 = (s32)p;
            e->motion.pos.z = v;
        }
    }
}

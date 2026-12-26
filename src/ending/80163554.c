/* Ending and rankings scenery: functions 80163554-80165000 of the arcade program. */
#include "common.h"

void VectorNormalS(s32 *v0, s16 *v1);
void gte_mat_compose_set(Player *p, u8 *m);
void vec_project_list(s32, void *, s32, s32);
s32 rand(void);
void AddPrim(s32 ot, s32 prim);

extern u8 D_8019CEC4_b[] ALIAS("D_8019CEC4");

/* Animates and draws the two slots' falling particles (fade by D_80243B78 facing, 6 primitives each from D_80353618,
   uv from the scratchpad). */
void stage11_particles_draw(Player *pp)
{
    Player *p = pp;
    s32 d[6];
    s32 dot;
    s32 i;
    s32 j;
    s32 k;
    s32 off;
    s32 fade;
    s32 a;
    u16 t;
    u16 *pt;
    u8 *rec;
    u8 *col;
    u8 *uv;
    u8 *u0;
    u8 *u1;
    s16 *rot;
    s32 *cam;
    u8 *sc;
    u8 *tb;
    u8 *tb2;

    if (D_80243B78 == 0 && D_80243B7A == 0 && D_80243B7C[0] == 0) {
        return;
    }
    cam = (s32 *)stage_camera;
    d[0] = cam[5] - FIELD(p, s32, 0xA8C);
    d[1] = cam[6] - FIELD(p, s32, 0xA90);
    d[2] = cam[7] - FIELD(p, s32, 0xA94);
    VectorNormalS(d, &D_80243B80);
    dot = D_80243B78 * D_80243B80 + D_80243B7A * D_80243B82 + D_80243B7C[0] * D_80243B84[0];
    dot >>= 12;
    rot = D_80353FD8;
    tb = D_8019CEC4;
    tb2 = D_8019CEC4_b;
    i = 0;
loop:
    {
        pt = (u16 *)((u8 *)p + (i * 10 + 0x12EC));
        if (pause_request_maybe == 0 && fight_freeze_maybe == 0) {
            pt[4] += 2;
        }
        if ((s16)pt[4] < 0) {
            goto next;
        }
        if ((s16)pt[4] >= 0x20) {
            a = dot >= 0 ? dot : -dot;
            if (a >= 0xF81) {
                return;
            }
            pt[4] = 0;
        }
        j = i * 2 + i + 0xE;
        rec = (u8 *)p + j * 0x50;
        fade = -(pt[4] & 0x1F);
        if (FIELD(rec, s32, 0xA90) < -0x100) {
            goto next;
        }
        ((s32 *)rot)[5] = FIELD(rec, s32, 0xA8C);
        ((s32 *)rot)[6] = 0;
        ((s32 *)rot)[7] = FIELD(rec, s32, 0xA94);
        gte_mat_compose_set((Player *)world_matrix, (u8 *)rot);
        vec_project_list((s32)D_8019CDDC, (void *)0x1F800000, 0x1F8003C0, 0xE);
        sc = (u8 *)0x1F800000;
        t = pt[0];
        { u16 n = t - 1; pt[0] = n; }
        if ((s16)t <= 0) {
            pt[0] = rand() & 0x3F;
            pt[3] = -pt[3];
            pt[1] = (rand() & 0x3F) + 1;
        }
        if (pause_request_maybe == 0 && fight_freeze_maybe == 0) {
            pt[2] += pt[1] * pt[3];
        }
        if ((s16)pt[2] < 0) {
            pt[2] = 0;
        }
        if ((s16)pt[2] > 0x100) {
            pt[2] = 0x100;
        }
#ifdef PORT_PS1
        goto next;      /* its texture comes with the scenery, which the flat floor leaves out: dark boxes otherwise */
#endif
        j = 0;
        off = 0;
    prim:
            { u8 *so = (u8 *)((p->slot * 2 + i) * 0x270); u8 *bs = ot_active_buffer * 0x138 + D_80353618; D_80243B70 = (s32)(so + (s32)bs + off); }
            col = D_8019CE64 + j * 16;
            uv = D_8019CE4C + j * 4;
            D_80243B70->r2 = col[8] * (s16)pt[2] / 256;
            D_80243B70->g2 = col[9] * (s16)pt[2] / 256;
            D_80243B70->b2 = col[0xA] * (s16)pt[2] / 256;
            D_80243B70->r3 = col[0xC] * (s16)pt[2] / 256;
            D_80243B70->g3 = col[0xD] * (s16)pt[2] / 256;
            D_80243B70->b3 = col[0xE] * (s16)pt[2] / 256;
            AS(u16, D_80243B70->x0) = *(u16 *)(uv[0] * 4 + (u32)sc);
            AS(u16, D_80243B70->y0) = *(u16 *)(uv[0] * 4 + (u32)sc + 2);
            AS(u16, D_80243B70->x1) = *(u16 *)(uv[1] * 4 + (u32)sc);
            AS(u16, D_80243B70->y1) = *(u16 *)(uv[1] * 4 + (u32)sc + 2);
            AS(u16, D_80243B70->x2) = *(u16 *)(uv[2] * 4 + (u32)sc);
            AS(u16, D_80243B70->y2) = *(u16 *)(uv[2] * 4 + (u32)sc + 2);
            AS(u16, D_80243B70->x3) = *(u16 *)(uv[3] * 4 + (u32)sc);
            AS(u16, D_80243B70->y3) = *(u16 *)(uv[3] * 4 + (u32)sc + 2);
            k = j;
            if (j >= 3) {
                k = j - 3;
            }
            u0 = (u8 *)(k * 2 + (u32)tb);
            k++;
            u1 = (u8 *)(k * 2 + (u32)tb2);
            { s32 t0 = u0[0] + 0xC0; D_80243B70->u0 = fade + t0; }
            D_80243B70->v0 = 0;
            D_80243B70->u1 = u1[0] + fade - 0x40;
            D_80243B70->v1 = 0;
            { s32 t0 = u0[0] + 0xC0; D_80243B70->u2 = fade + t0; }
            D_80243B70->v2 = 0x14;
            D_80243B70->u3 = u1[0] + fade - 0x40;
            D_80243B70->v3 = 0x14;
            AddPrim(FIELD(((u8 *)ot_current->org), s32, 0x14) & 0xFFFFFF, D_80243B70);
            off += 0x34;
            j++;
            if (j < 6) {
                goto prim;
            }
    }
next:
    i++;
    if (i < 2) {
        goto loop;
    }
}

typedef struct {
    s16 m[3][3];
    s16 pad;
    s32 t[3];
} Mat_80163B68;

typedef struct Joint_80163B68 {
    s32 unk_00;
    Mat_80163B68 local;                 /* +0x04 */
    Mat_80163B68 world;                 /* +0x24 */
    s32 unk_44;
    struct Joint_80163B68 *parent;      /* +0x48 */
    s32 unk_4C;
} Joint_80163B68;

typedef struct {
    s16 limit;          /* +0x00 */
    s16 smooth;         /* +0x02 */
    s16 w_target;       /* +0x04 */
    s16 w_swing;        /* +0x06 */
    s16 length;         /* +0x08 */
    s16 gravity;        /* +0x0A */
    u16 mode;           /* +0x0C */
    u8 pad_0E[8];
    s16 bound;          /* +0x16 */
} AccParams_80163B68;

typedef struct {
    u8 pad[4];
    s8 w_pitch;
    s8 w_yaw;
} AccBound_80163B68;

typedef struct {
    u16 x, y, z, w;
} AccRot_80163B68;

typedef struct {
    s32 x, y, z, pad;
} Vec_80163B68;

typedef struct {
    s32 v[4];
} VecA_80163B68;

typedef struct {
    s32 v[4];
} AccSmooth_80163B68;

typedef struct {
    u8 pad_000[0x1E];
    s16 charno;                         /* +0x1E */
    u8 pad_020[0xA54 - 0x20];
    Joint_80163B68 j[0x18];             /* +0xA54 */
    u8 pad_11D4[0x1238 - 0x11D4];
    AccRot_80163B68 rot[6];             /* +0x1238 rest angles of the accessory bones */
    u16 flags;                          /* +0x1268 */
    u8 pad_126A[2];
    AccSmooth_80163B68 smooth[6];       /* +0x126C smoothed direction */
    u8 pad_12CC[2];
    u8 started[6];                      /* +0x12CE */
    AccParams_80163B68 *prm[6];         /* +0x12D4 */
} Acc_80163B68;

void mat_rot_zyx(s16 x, s16 y, s16 z, void *m);
void MulMatrix0(void *a, void *b, void *c);
void TransposeMatrix(void *a, void *b);
void ApplyMatrixLV(void *m, s32 *v0, s32 *v1);
void SetRotMatrix(void *m);
void ApplyRotMatrixLV(void *v0, void *v1);
void VectorNormal(void *v0, void *v1);
void ApplyRotMatrix(void *v, s32 *out);
void accessory_bound_collide(Player *p, s32 joint, void *m);
void accessory_bound_target(Player *p, s32 joint, void *m);
s32 accessory_target_dir_compute(u8 *p, s32 k, void *m);
s32 ratan2(s32 y, s32 x);
s32 SquareRoot0(s32 a);

#define ACC_80163B68 ((Acc_80163B68 *)p)

/* Accessory bone (hair, tail...) solver of joint 0x12..0x17: rest angles on the first frame, then the bone pointed
   to a smoothed mix of target and swing directions, turned into yaw/pitch and the local matrix. */
void accessory_bone_solve(Player *p, s32 joint)
{
    s16 inv[16];
    s16 grav[4];
    AccParams_80163B68 *prm;
    AccRot_80163B68 *rot;
    s32 *js;
    Joint_80163B68 *jr;
    s32 *d;
    s32 *s;
    s32 *lim;
    s32 i;
    s32 n;
    s32 chr;
    s32 free;
    s32 g;
    s32 sm;
    u16 mode;
    s32 yaw;
    s32 pitch;
    AccBound_80163B68 *b;

    free = 1;
    n = joint - 0x12;
    prm = ACC_80163B68->prm[n];
    rot = &ACC_80163B68->rot[n];
    chr = ACC_80163B68->charno;
    if (prm->limit == 0) {
        return;
    }
    if ((ACC_80163B68->flags & free) && n < 2) {
        mat_rot_zyx(0, 0, 0, &ACC_80163B68->j[joint].local);
        return;
    }
    if (ACC_80163B68->started[n] == 0) {
        ACC_80163B68->started[n] = 1;
        mat_rot_zyx(rot->x, rot->y, rot->z, &ACC_80163B68->j[joint].local);
        return;
    }
    mat_rot_zyx(rot->x, rot->y, rot->z, (void *)0x1F800000);
    MulMatrix0(&ACC_80163B68->j[joint].parent->world, (void *)0x1F800000, (void *)0x1F800020);
    TransposeMatrix((void *)0x1F800020, inv);
    jr = (Joint_80163B68 *)((u8 *)p + (joint * 0x50 + 0xA54));
    ((Vec_80163B68 *)D_80243210)->z = 0;
    ((Vec_80163B68 *)D_80243210)->y = 0;
    ((Vec_80163B68 *)D_80243210)->x = prm->length;
    ApplyMatrixLV(&jr->world, (s32 *)D_80243210, (s32 *)D_80243218);
    js = jr->world.t;
    for (i = 2; i >= 0; i--) {
        ((VecA_80163B68 *)D_80243218)->v[i] += js[i];
    }
    s = ACC_80163B68->smooth[n].v;
    sm = prm->smooth;
    g = sm - 1;                 /* g is used again below for the gravity weight */
    for (i = 2; i >= 0; i--) {
        ((VecA_80163B68 *)D_80243218)->v[i] = s[i] = (((VecA_80163B68 *)D_80243218)->v[i] + s[i] * g) / sm;
    }
    ApplyMatrixLV(&ACC_80163B68->j[joint].parent->world, ACC_80163B68->j[joint].local.t, (s32 *)D_80243214);
    d = (s32 *)D_80243214;
    s = ACC_80163B68->j[joint].parent->world.t;
    for (i = 2; i >= 0; i--) {
        d[i] += s[i];
    }
    if (((Vec_80163B68 *)D_80243218)->y >= 0) {
        free = 0;
        ((Vec_80163B68 *)D_80243218)->y = 0;
    }
    for (i = 2; i >= 0; i--) {
        ((VecA_80163B68 *)D_80243218)->v[i] -= ((VecA_80163B68 *)D_80243214)->v[i];
    }
    SetRotMatrix(inv);
    ApplyRotMatrixLV((s32 *)D_80243218, (s32 *)D_80243218);
    VectorNormal((s32 *)D_80243218, (s32 *)D_80243220);
    ((Vec_80163B68 *)D_8024321C)->z = 0;
    ((Vec_80163B68 *)D_8024321C)->y = 0;
    ((Vec_80163B68 *)D_8024321C)->x = 0;
    if (free != 0) {
        g = prm->gravity;
        grav[1] = (0x100 - g) * 16;
        grav[0] = D_80243B90 * g / 256;
        grav[2] = D_80243B94[0] * g / 256;
        ApplyRotMatrix(grav, (s32 *)D_8024321C);
    }
    i = 2;
    for (; i >= 0; i--) {
        ((VecA_80163B68 *)D_80243210)->v[i] = ((VecA_80163B68 *)D_80243220)->v[i] * prm->w_target;
        ((VecA_80163B68 *)D_80243210)->v[i] = ((VecA_80163B68 *)D_80243210)->v[i] + ((VecA_80163B68 *)D_8024321C)->v[i] * prm->w_swing;
        ((VecA_80163B68 *)D_80243210)->v[i] = ((VecA_80163B68 *)D_80243210)->v[i] / 256;
    }
    ((Vec_80163B68 *)D_80243210)->x += (0x100 - (prm->w_target + prm->w_swing)) << 4;
    mode = prm->mode;
    if (mode == 2) {
        accessory_bound_collide(p, joint, inv);
    } else if (mode == 1) {
        accessory_bound_target(p, joint, inv);
    }
    if ((u32)(chr - 0x24) < 2 && n == 1) {
        D_80243210 = accessory_target_dir_compute((u8 *)p, joint, inv);
    }
    yaw = ratan2(-((Vec_80163B68 *)D_80243210)->z, ((Vec_80163B68 *)D_80243210)->x);
    pitch = ratan2(((Vec_80163B68 *)D_80243210)->y,
                   SquareRoot0(((Vec_80163B68 *)D_80243210)->x * ((Vec_80163B68 *)D_80243210)->x +
                               ((Vec_80163B68 *)D_80243210)->z * ((Vec_80163B68 *)D_80243210)->z));
    if (mode == 1) {
        { u8 *tb = D_8019E22C; b = (AccBound_80163B68 *)(tb + prm->bound * 6); }
        lim = (s32 *)D_80353FF8;
        if (b->w_yaw * yaw + b->w_pitch * pitch > b->w_yaw * lim[1] + b->w_pitch * lim[2]) {
            yaw = lim[1];
            pitch = lim[2];
        }
    }
    yaw <<= 4;
    pitch <<= 4;
    if ((u32)(chr - 0x24) < 2 && n == 1) {
        if (((Vec_80163B68 *)D_80243210)->x < 0) {
            pitch -= 0x4000;
        }
        if ((s16)yaw < 0x1000) {
            yaw = 0x1000;
        }
    }
    mat_rot_zyx(0, yaw, pitch, (void *)0x1F800020);
    MulMatrix0((void *)0x1F800000, (void *)0x1F800020, &ACC_80163B68->j[joint].local);
}

#undef ACC_80163B68

typedef struct {
    s16 m[3][3];
    s16 pad;
    s32 t[3];
} Mat_80164160;

typedef struct {
    s32 unk_00;
    Mat_80164160 local;                 /* +0x04 */
    Mat_80164160 world;                 /* +0x24 */
    s32 unk_44;
    void *parent;                       /* +0x48 */
    s32 unk_4C;
} Joint_80164160;

typedef struct {
    u8 pad_00[0xE];
    u16 ref;            /* +0x0E joint the bone is bounded by */
    s16 v[3];           /* +0x10 */
} AccParams_80164160;

typedef struct {
    s32 v[4];
} VecA_80164160;

typedef struct {
    u8 pad[0x12D4];
    AccParams_80164160 *prm[6];
} AccHead_80164160;

s32 ratan2(s32 y, s32 x);
s32 SquareRoot0(s32 a);
void ApplyMatrixLV(void *m, s32 *v0, s32 *v1);

/* Direction from the joint prm->ref (offset prm->v, minus the tip D_80243214) in the frame m, stored as yaw/pitch in
   D_80353FF8[1..2] (the bound of mode 1). */
void accessory_bound_target(Player *p, s32 joint, void *m)
{
    s32 unused[16];
    s32 v[4];
    s32 unused2[4];
    AccParams_80164160 *prm;
    Joint_80164160 *jr;
    s32 *d;
    s32 *js;
    s32 i;
    s32 n;
    s16 *s;
    u16 ref;

    d = v;
    i = 2;
    n = joint - 0x12;
    prm = ((AccHead_80164160 *)p)->prm[n];
    s = &prm->v[2];
    ref = prm->ref;
    for (; i >= 0; i--) {
        d[i] = *s;
        s--;
    }
    jr = (Joint_80164160 *)((u8 *)p + ((s16)ref * 0x50 + 0xA54));
    ApplyMatrixLV(&jr->world, v, v);
    js = jr->world.t;
    for (i = 2; i >= 0; i--) {
        d[i] += js[i];
    }
    for (i = 2; i >= 0; i--) {
        d[i] -= ((VecA_80164160 *)D_80243214)->v[i];
    }
    ApplyMatrixLV(m, v, v);
    ((VecA_80164160 *)D_80353FF8)->v[1] = ratan2(-v[2], v[0]);
    ((VecA_80164160 *)D_80353FF8)->v[2] = ratan2(v[1], SquareRoot0(v[0] * v[0] + v[2] * v[2]));
}

typedef struct {
    s16 m[3][3];
    s16 pad;
    s32 t[3];
} Mat_801642B8;

typedef struct {
    s32 unk_00;
    Mat_801642B8 local;                 /* +0x04 */
    Mat_801642B8 world;                 /* +0x24 */
    s32 unk_44;
    void *parent;                       /* +0x48 */
    s32 unk_4C;
} Joint_801642B8;

typedef struct {
    u8 pad_00[8];
    s16 length;         /* +0x08 */
    u8 pad_0A[4];
    u16 ref;            /* +0x0E joint the bone is bounded by */
    s16 v[3];           /* +0x10 */
    s16 radius;         /* +0x16 */
} AccParams_801642B8;

typedef struct {
    u8 pad[0x12D4];
    AccParams_801642B8 *prm[6];
} AccHead_801642B8;

typedef struct {
    s32 v[4];
} VecA_801642B8;

extern s32 D_80243B88_s ALIAS("D_80243B88");

void SetRotMatrix(void *m);
void ApplyRotMatrixLV(void *v0, void *v1);
s32 SquareRoot0(s32 a);

/* Keeps the accessory tip outside the sphere of radius prm->radius around the segment of joint prm->ref (mode 2 of
   accessory_bone_solve). */
void accessory_bound_collide(Player *p, s32 joint, void *m)
{
    s32 a[4];
    s32 b[4];
    s32 c[4];
    s32 pad0[4];
    s32 q[4];
    s32 pad1[4];
    s32 in[4];
    s32 r[4];
    AccParams_801642B8 *prm;
    Joint_801642B8 *jr;
    s32 *t;
    s32 n;
    s32 tv;
    s32 i;
    s32 len;
    s32 dot;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 d2;
    s32 s;
    s32 *rp;
    s32 *qp;
    s32 *bp;
    s32 *cp;
    u16 ref;

    n = joint - 0x12;
    {
        u8 *pp = (u8 *)p + n * 4;
        rp = r;
        prm = *(AccParams_801642B8 **)(pp + 0x12D4);
    }
    ref = prm->ref;
    len = prm->length;
    tv = 0x1000;
    in[0] = tv;
    jr = (Joint_801642B8 *)((u8 *)p + ((s16)ref * 0x50 + 0xA54));
    in[1] = prm->v[1] << 12;
    in[2] = prm->v[2] << 12;
    SetRotMatrix(&jr->world);
    t = jr->world.t;
    ApplyRotMatrixLV(in, rp);
    for (i = 2; i >= 0; i--) {
        r[i] += t[i] << 12;
    }
    in[0] = 0;
    ApplyRotMatrixLV(in, q);
    qp = q;
    for (i = 2; i >= 0; i--) {
        qp[i] += t[i] << 12;
    }
    SetRotMatrix(m);
    for (i = 2; i >= 0; i--) {
        qp[i] -= ((VecA_801642B8 *)D_80243214)->v[i] << 12;
    }
    ApplyRotMatrixLV(q, q);
    for (i = 2; i >= 0; i--) {
        rp[i] -= ((VecA_801642B8 *)D_80243214)->v[i] << 12;
    }
    ApplyRotMatrixLV(r, r);
    bp = b;
    for (i = 2; i >= 0; i--) {
        a[i] = qp[i] - ((VecA_801642B8 *)D_80243210)->v[i] * len;
        bp[i] = rp[i] - qp[i];
    }
    dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    dot /= 4096;
    cp = c;
    for (i = 2; i >= 0; i--) {
        bp[i] = bp[i] * dot;
        bp[i] = bp[i] / 4096;
        cp[i] = (qp[i] - bp[i]) / 4096;
    }
    dx = ((VecA_801642B8 *)D_80243210)->v[0] * len / 4096 - c[0];
    dy = ((VecA_801642B8 *)D_80243210)->v[1] * len / 4096 - c[1];
    dz = ((VecA_801642B8 *)D_80243210)->v[2] * len / 4096 - c[2];
    D_80243B88_s = prm->radius;
    d2 = dx * dx + dy * dy + dz * dz;
    if (d2 < prm->radius * prm->radius) {
        s = SquareRoot0(d2);
        do {
        if (s == 0) {
            s = 1;
        }
        } while (0);
        {
        s32 *cq;
        for (i = 2, cq = cp + 2; i >= 0; i--) {
            ((VecA_801642B8 *)D_80243210)->v[i] =
                (((VecA_801642B8 *)D_80243210)->v[i] * len / 4096 - *cq) * D_80243B88_s / s + *cq;
            cq--;
        }
        }
    }
}

s32 SquareRoot0(s32 a);
void ApplyMatrixLV(void *m, s32 *v0, s32 *v1);

/* Point 0x140 units from the position at +0xE9C toward the one at +0xF8C, made relative to record k (+0xA8C, 0x50
   bytes each) and transformed by m into D_80243210 (returned); unchanged when both are closer than 0x140. */
s32 accessory_target_dir_compute(u8 *p, s32 k, void *m)
{
    s32 d[4];
    s32 v[4];
    s32 *from;
    s32 *to;
    s32 n;
    s32 *sub;
    s32 *out;
    s32 i;

    from = (s32 *)(p + 0xE9C);
    to = (s32 *)(p + 0xF8C);
    d[0] = to[0] - from[0];
    d[1] = to[1] - from[1];
    d[2] = to[2] - from[2];
    n = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
    if (n > 0x18FFF) {
        n = SquareRoot0(n);
        if (n == 0) {
            n = 1;
        }
        out = v;
        for (i = 2; i >= 0; i--) {
            out[i] = d[i] * 0x140 / n + from[i];
        }
        sub = (s32 *)(k * 0x50 + (s32)p + 0xA8C);
        for (i = 2; i >= 0; i--) {
            out[i] -= sub[i];
        }
        ApplyMatrixLV(m, v, (s32 *)D_80243210);
    }
    return D_80243210;
}

void func_80164894(void)
{
}

s32 fighter_extra_part_flag_test(s32 n, s32 i)
{
    s32 k;
    s32 j;
    u8 *b;
    s32 v;

    k = n;
    if (i < 0x12) {
        return 0;
    }
    b = char_flags;
    j = i - 0x12;
    j = j << 2;
    j = j + k * 24;
    v = *(s32 *)(j + (u32)b);
    return v != 0;
}

typedef struct { u16 x, y, z, w; } EndingPos_801648E0;
typedef struct { s32 a, b, c, d; } EndingQuad_801648E0;
typedef struct { s32 state; u8 pad[0x30]; } EndingRec_801648E0;
typedef struct {
    u8 pad0[0x574];
    EndingRec_801648E0 rec[0x18];
} EndingRecs_801648E0;
typedef struct {
    u8 pad0[0x1238];
    EndingPos_801648E0 pos[6];
    u8 pad1[0x126C - 0x1268];
    EndingQuad_801648E0 q[6];
    u8 pad2[0x12CE - 0x12CC];
    u8 flag[6];
    s32 val[6];
} EndingWork_801648E0;

extern s16 D_80243B92_a[1] ALIAS("D_80243B92");
extern s16 D_80243B90_a[1] ALIAS("D_80243B90");
extern s32 char_flags_flags[][6] ALIAS("char_flags");

/* Reads the per-character flag of slot n-0x12 and, when set, resets that slot. */
void fighter_extra_part_enable_maybe(s32 n, Player *p, u8 *src)
{
    s32 k;
    s32 v;

    k = n - 0x12;
    v = char_flags_flags[p->charno][k];
    ((EndingWork_801648E0 *)p)->val[k] = v;
    if (v != 0) {
        ((EndingRecs_801648E0 *)p)->rec[n].state = 2;
        ((EndingWork_801648E0 *)p)->pos[k].x = FIELD(src, u16, 0x24);
        ((EndingWork_801648E0 *)p)->pos[k].y = FIELD(src, u16, 0x28);
        ((EndingWork_801648E0 *)p)->pos[k].z = FIELD(src, u16, 0x2C);
        ((EndingWork_801648E0 *)p)->q[k].c = 0;
        ((EndingWork_801648E0 *)p)->q[k].b = 0;
        ((EndingWork_801648E0 *)p)->q[k].a = 0;
        D_80243B94[0] = 0;
        D_80243B92_a[0] = 0;
        D_80243B90_a[0] = 0;
        ((EndingWork_801648E0 *)p)->flag[k] = 0;
    }
}

extern s32 D_80243B98;

void pulse_light_phase_clear(void)
{
    D_80243B98 = 0;
}

s32 VectorNormalSS(s16 *, s16 *);

/* Advances a triangle-wave phase, scales the base vector by it and normalizes the result. */
void pulse_light_vector(void)
{
    s32 phase;
    s32 b;
    s16 unused[4];

    phase = D_80243B98 + 0x20;
    D_80243B98 = phase;
    *(s32 *)D_80243B9C = phase;
    if (phase & 0x100) {
        *(s32 *)D_80243B9C = -(phase + 1);
    }
    b = D_80243B9C[0];
    *(s32 *)D_80243B9C = b;
    D_80243B90 = D_80243BA8 * b;
    D_80243B92 = D_80243BAA * b;
    D_80243B94[0] = D_80243BAC[0] * b;
    D_80243B92 += 0x100;
    D_80243B92 -= b;
    VectorNormalSS(&D_80243B90, &D_80243B90);
}

u32 archive_file_size_get(s32 idx, u32 archive);
u32 archive_file_load_size(s32 idx, u32 archive, u32 dest);

void char_extra_tim_list_load(s32 a0, s32 a1)
{
    if ((s32)archive_file_size_get(a0, 0x1C) >= 5) {
        archive_file_load_size(a0, 0x1C, a1);
    }
}

s32 char_alt_archive_index_find(s32 arg0)
{
    s32 var_a2;
    s32 var_v1;
    s16 *var_a1;

    var_a2 = -1;
    var_v1 = 0;
    var_a1 = (s16 *)D_8019E3B4;
loop_1:
    if (arg0 == *var_a1) {
        var_a2 = var_v1;
    } else {
        var_v1 += 1;
        var_a1 += 1;
        if (var_v1 < 0x17) {
            goto loop_1;
        }
    }
    return var_a2;
}

u32 archive_file_size_get(s32 idx, u32 archive);
u32 archive_file_load_size(s32 idx, u32 archive, u32 dest);

/* index of key in the table of 0x17 ids D_8019E3B4, or -1 */
static inline s32 find_id_80164ACC(s32 key)
{
    s32 found;
    s32 i;
    s16 *tab;

    found = -1;
    for (i = 0, tab = (s16 *)D_8019E3B4; i < 0x17; i++, tab++) {
        if (key == *tab) {
            found = i;
            break;
        }
    }
    return found;
}

/* Mode 0 loads entry id of archive 0x18 (entry found of archive 0x1B when id is in the table D_8019E3B4), otherwise
   entry id of archive 0x19, if its size is at least 5. */
void char_model_entry_load(s32 mode, s16 id, u32 dest)
{
    s32 found;
    u32 archive;
    s16 file;

    if (mode == 0) {
        found = find_id_80164ACC(id);
#ifdef PORT_PS1
        if ((u32)(id - PORT_MODEL_DRB) < 4u) {
            found = -1;                 /* the table has these numbers, without a model behind them */
        }
#endif
        archive = 0x18;
        if (found != -1) {
            archive = 0x1B;
            id = found;
        }
        file = id;
#ifdef PORT_PS1
        models_ps1_load(archive, file, (void *)dest);
#else
        if ((s32)archive_file_size_get(file, archive) >= 5) {
            archive_file_load_size(file, archive, dest);
        }
#endif
    } else {
        file = id;
        if ((s32)archive_file_size_get(file, 0x19) >= 5) {
            archive_file_load_size(file, 0x19, dest);
        }
    }
}

u32 archive_file_size_get(s32 idx, u32 archive);
u32 archive_file_load_size(s32 idx, u32 archive, u32 dest);

/* index of key in the table of 0x17 ids D_8019E3B4, or -1 */
static inline s32 find_id_80164BAC(s32 key)
{
    s32 found;
    s32 i;
    s16 *tab;

    found = -1;
    i = 0;
    tab = (s16 *)D_8019E3B4;
loop:
    if (key == *tab) {
        found = i;
    } else {
        do {
            i++;
        } while (0);
        tab++;
        if (i < 0x17) {
            goto loop;
        }
    }
    return found;
}

/* Loads entry id of an archive (entry found of archive 0x1A when id is in the table D_8019E3B4) if its size is at
   least 5. */
void char_texture_entry_load(s16 id, u32 dest, u32 archive)
{
    s32 found;
    s16 file;

#ifdef PORT_PS1
    if ((u32)(id - PORT_MODEL_DRB) < 4u) {
        rom_read(dest, PORT_GUEST_TEXTURES + (id - PORT_MODEL_DRB) * PORT_GUEST_TEXTURE, PORT_GUEST_TEXTURE, 0);
        return;
    }
#endif
    found = find_id_80164BAC(id);
    if (found != -1) {
        archive = 0x1A;
        id = found;
    }
    file = id;
    if ((s32)archive_file_size_get(file, archive) >= 5) {
        archive_file_load_size(file, archive, dest);
    }
}

typedef struct {
    u32 data;           /* +0x00 word offset (bytes / 4 << 2) of the object's data in the model */
    u32 links;          /* +0x04 offset of the list of the data blocks sharing this one */
    u8 pad_08[0xC];
    s32 pos[3];         /* +0x14 */
    u8 pad_20[0x18];
} Obj_80164C64;

typedef struct {
    u32 count;          /* +0x00 objects */
    u32 scale;          /* +0x04 */
    u8 pad_08[8];
    Obj_80164C64 obj[1];  /* +0x10 */
} Model_80164C64;

/* Scales a model (positions of its objects and their vertices, and the blocks shared through the link lists) by
   scale/256, or by the character's factor D_8019E588 when scale < 0. */
void model_scale(Model_80164C64 *m, Player *p, s16 scale)
{
    s32 k;
    u32 i;
    u32 j;
    u32 j2;             /* own counter for the shared blocks */
    u32 t;
    u32 n;
    u32 c;
    u32 *q;
    u32 *l;
    s16 *v;
    Obj_80164C64 *o;
    s32 *ol;

#ifdef PORT_PS1
    if (scale == 0x100 || (scale < 0 && PORT_IS_GUEST(p->character))) { /* the guests are at their final size */
#else
    if (scale == 0x100) {
#endif
        return;
    }
    if (scale < 0) {
        scale = ((s16 *)D_8019E588)[p->character];
    }
    m->scale = (u32)(m->scale * scale) >> 8;
    o = m->obj;
    i = 0;
    if (m->count == 0) {
        return;
    }
    k = scale;
    ol = (s32 *)&m->obj[0].links;
next_obj:
    if (o->data != 0) {
        ol[4] = ol[4] * k / 256;
        ol[5] = ol[5] * k / 256;
        ol[6] = ol[6] * k / 256;
        do {
            q = (u32 *)((u8 *)m + (o->data >> 2) * 4);
            q++;
            n = *q;
            q++;
            t = n >> 2;
            if (n & 3) {
                t++;
            }
            q += t;
            n = *q;
            q++;
            t = n >> 2;
            if (n & 3) {
                t++;
            }
            q += t;
            t = *q;
            q++;
            v = (s16 *)q;
        } while (0);
        for (j = 0; j < t;) {
            v[0] = v[0] * k / 256;
            v[1] = v[1] * k / 256;
            v[2] = v[2] * k / 256;
            j++;
            v += 4;
        }
        if ((u32)*ol != 0) {
            /* q is used again as the word offset of the vertices in the data block */
            q = (u32 *)((s32)((u8 *)q - ((u8 *)m + (o->data >> 2) * 4)) >> 2);
            l = (u32 *)((u8 *)m + ((u32)*ol >> 2) * 4);
#ifdef PORT_PS1
            {
                u32 *l0 = l;
                for (c = 1; c < 0x29; c++) {
                    u32 off = l0[c];
                    u32 d;
                    s32 dup = 0;
                    if (off == 0 || off == o->data) {
                        continue;
                    }
                    for (d = 1; d < c; d++) {
                        if (l0[d] == off) {
                            dup = 1;
                            break;
                        }
                    }
                    if (dup) {
                        continue;
                    }
                    v = (s16 *)((u32 *)m + ((off >> 2) + (s32)q));
                    for (j2 = 0; j2 < t; j2++) {
                        v[0] = v[0] * k / 256;
                        v[1] = v[1] * k / 256;
                        v[2] = v[2] * k / 256;
                        v += 4;
                    }
                }
            }
#else
            for (c = 1; c < 0x29; c++) {
                l++;
                if (o->data == *l) {
                    break;
                }
                v = (s16 *)((u32 *)m + ((*l >> 2) + (s32)q));
                for (j2 = 0; j2 < t;) {
                    v[0] = v[0] * k / 256;
                    v[1] = v[1] * k / 256;
                    v[2] = v[2] * k / 256;
                    j2++;
                    v += 4;
                }
            }
#endif
        }
    }
    i++;
    ol += 14;
    o++;
    if (i < m->count) {
        goto next_obj;
    }
}

/* Sets the accessory flags (+0x1268) by character and the accessory record (+0x1208) of characters 0x64 / 0x6B. */
void set_accessory_flags(Player *p)
{
    StageIntro *e;
    StageIntro *tab;
    StageIntro *r;

    p->unk_1268 = 0;
    switch ((s16)(AS(u16, p->charno) - 8)) {
    case 0xA:
    case 0xB:
    case 0x20:
    case 0x50:
    case 0x51:
        p->unk_1268 = 0x1000;
        break;
    case 0x18:
    case 0x19:
    case 0x5E:
    case 0x5F:
        p->unk_1268 = 3;
        break;
    case 0x3A:
    case 0x66:
        p->unk_1268 = 0x202;
        break;
    case 0x3B:
        p->unk_1268 = 0x402;
        break;
    case 0x0:
    case 0x1:
    case 0x47:
        p->unk_1268 = 0xC;
        break;
    case 0x46:
        p->unk_1268 = 0x14;
        break;
    case 0x32:
    case 0x33:
    case 0x6B:
        p->unk_1268 = 0x20;
        break;
    case 0x16:
    case 0x17:
    case 0x5C:
    case 0x5D:
    case 0x63:
        p->unk_1268 = 0x80;
        if (p->charno == 0x64 || p->charno == 0x6B) {
            p->unk_1268 = 0x180;
        }
        if (FIELD(p, s32, 0x18) != 0xF0004) {
            p->unk_1268 |= 0x800;
        }
        break;
    case 0xE:
    case 0xF:
    case 0x54:
    case 0x55:
#ifdef PORT_PS1
    case PORT_MODEL_GON - 8:            /* the head follows the gauge of the first hand: his jaw */
    case PORT_MODEL_GON - 7:
#endif
        p->unk_1268 = 0x40;
        break;
    }
    if (*(s16 *)D_8024356A == 5) {
        p->unk_1208 = NULL;
        if (p->charno == 0x64 || p->charno == 0x6B) {
            p->unk_1208 = (StageIntro *)D_80243224;
        }
        return;
    }
    if (p->charno == 0x64) {
        tab = (StageIntro *)D_8019E3E4;
        e = tab + stage_id;
    } else if (p->charno == 0x6B) {
        goto other;
    } else {
        p->unk_1208 = NULL;
        return;
    }
found:
    r = e;
    if (e->unk_00 < 0 && r->unk_04 < 0) {
        r = NULL;
    }
    p->unk_1208 = r;
    return;
other:
    tab = (StageIntro *)D_8019E45C;
    e = tab + stage_id;
    goto found;
}

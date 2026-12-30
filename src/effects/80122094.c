/* Effects: functions 80122094-80123794 of the arcade program. */
#include "common.h"

#ifdef C_EQUIVALENT
void *stack_pointer_get(void)
{
    register void *sp __asm__("$29");

    return sp;
}
#else
INCLUDE_ASM(stack_pointer_get);
#endif

/* Starts the next scatter effect (2 slots) at a world point. */
s32 fx_scatter_spawn(point)
    s32 *point; /* K&R definition: fx_scatter_spawn_cam_rec calls it without argument */
{
    s16 next;
    s32 slot;
    s32 x;
    FxScatterSlot *fx;
    FxSprite *spr;
    u16 vx;

    slot = fx_scatter_next[0];
    next = *(u16 *)fx_scatter_next + 1;
    fx = (FxScatterSlot *)(fx_scatter_slots_maybe + slot * 0x358);
    fx_scatter_next[0] = next;
    if (next >= 2) {
        fx_scatter_next[0] = 0;
    }
    fx->tick = 1;
    x = point[0];
    fx->y = -0x7D00;
    fx->x = x << 7;
    fx->z = point[2] << 7;
    spr = fx->sprites;
    spr->life = 1;
    spr->row = 0;
    spr->frame = 0;
    vx = fx->vram_x;
    spr->vram_x = vx;
    spr->u = vx;
    spr->v = spr->vram_y;
    spr->x = fx->x + (fx_scatter_offsets[0] << 7);
    spr->y = fx->y + (fx_scatter_offsets[1] << 7);
    spr->z = fx->z + (fx_scatter_offsets[2] << 7);
}

s32 fx_sprites_update(s32 a, u8 *b, u8 *c, s32 d);

/* Steps the 2 scatter effects, starts one sprite every other tick, draws them. */
void fx_scatter_update(s16 update)
{
    s16 n;
    s32 flags;
    s32 k;
    u8 *slot;
    FxSprite *spr;
    s16 *ofs;
    u16 tick;
    u16 vx;
    s16 *tab;

    n = 0;
    slot = fx_scatter_slots_maybe;
    do {
        if (((FxScatterSlot *)slot)->tick > 0) {
            flags = 0;
            if (update != 0) {
                tick = *(volatile u16 *)slot; /* read again after the test */
                if (!(tick & 1)) {
                    k = (s16)tick / 2;
                    if (k < 6) {
                        spr = (FxSprite *)((u8 *)(k * 0x3C + (s32)slot) + 0x10);
                        spr->life = 1;
                        spr->row = 0;
                        spr->frame = 0;
                        vx = ((FxScatterSlot *)slot)->vram_x;
                        tab = fx_scatter_offsets;
                        ofs = (s16 *)(k * 8 + (u32)tab);
                        spr->vram_x = vx;
                        spr->u = vx;
                        spr->v = spr->vram_y;
                        spr->x = ((FxScatterSlot *)slot)->x + (ofs[0] << 7);
                        spr->y = ((FxScatterSlot *)slot)->y + (ofs[1] << 7);
                        spr->z = ((FxScatterSlot *)slot)->z + (ofs[2] << 7);
                    }
                }
                ((FxScatterSlot *)slot)->tick = ((FxScatterSlot *)slot)->tick + 1;
                if (update != 0) {
                    flags |= 1;
                }
            }
            if ((s16)fx_sprites_update(6, slot + 0x10, slot + (ot_active_buffer * 0xF0 + 0x178), flags | 2) == 1) {
                ((FxScatterSlot *)slot)->tick = 0;
            }
        }
        n++;
        slot += 0x358;
    } while (n < 2);
}

void fx_scatter_update(s16 a);

void fx_scatter_tick(s16 a)
{
    fx_scatter_update(a);
}

void fx_scatter_clear(void)
{
    s16 temp_v0;
    s16 temp_v0_2;
    s16 var_a0;
    s16 var_a2;
    FxScatterSlot *var_a1;
    FxSprite *var_v1;

    *fx_scatter_next = 0;
    var_a2 = 0;
    var_a1 = (FxScatterSlot *)fx_scatter_slots_maybe;
    do {
        var_a0 = 0;
        var_v1 = var_a1->sprites;
loop_2:
        var_v1->life = 0;
        temp_v0_2 = var_a0 + 1;
        var_a0 = temp_v0_2;
        var_v1++;
        if (temp_v0_2 < 6) {
            goto loop_2;
        }
        var_a1->tick = 0;
        temp_v0 = var_a2 + 1;
        var_a2 = temp_v0;
        var_a1++;
    } while (temp_v0 < 2);
}

void fx_scatter_init_maybe(void);
void fx_scatter_rec_init(void);

void fx_scatter_and_rec_init(void)
{
    fx_scatter_init_maybe();
    fx_scatter_rec_init();
}

s32 fx_scatter_spawn();
void camera_script_record_push(s32);

void fx_scatter_spawn_cam_rec(s32 arg0) {
    fx_scatter_spawn();
    camera_script_record_push(arg0);
}

void fx_scatter_update(s16 a);
void fx_scatter_rec_step(void);

void fx_scatter_and_rec_update(void)
{
    fx_scatter_update(1);
    fx_scatter_rec_step();
}

typedef struct Rec_80122440 {
    s32 w[4];
} Rec_80122440;

#ifndef PORT_CREDITS_TEXT
/* Copies 20 blocks of 16 bytes from D_802F3010 + arg0*320 to D_802F1FD0, then copies 120 words from D_802F2110 +
   arg0*480 to D_802F1DF0, and sets D_802437E8 according to arg1. */
void camera_table_refill(s32 arg0, s32 arg1)
{
    s16 n;
    s16 i;
    s32 idx;
    s32 k;
    u8 *dstb;
    u8 *srcb;
    u8 *dst2;
    u8 *src2;

    n = arg0;
    i = 0;
    do {
        dstb = (u8 *)D_802F1FD0;
        srcb = (u8 *)D_802F3010;
        idx = i << 4;
        *(Rec_80122440 *)(dstb + idx) = *(Rec_80122440 *)(srcb + (idx + (((s16)arg0 * 5) << 6)));
        i = i + 1;
    } while (i < 0x14);

    i = 0;
    do {
        dst2 = (u8 *)D_802F1DF0;
        src2 = (u8 *)D_802F2110;
        k = (i << 16) >> 14;
        i = i + 1;
        *(s32 *)(dst2 + k) = *(s32 *)(src2 + (k + (((n * 15)) << 5)));
    } while (i < 0x78);

    D_802437E8 = (s32)D_802F1DF0 + ((0x77 - (s16)arg1) << 2);
}
#endif

void fx_scatter_rec_init(void) {
    *D_802437E0 = 1;
    D_802437E4 = (s32) D_802F1DF0;
    *D_802437F0 = (s32) D_802F1FD0;
    *D_802437EC = 0;
    ((s8 *)D_802F1DF0)[3] = 0;
    D_802F1DF0[0] = (D_802F1DF0[0] & 0xFF000000) | ((s32) D_802F1FD0 & 0xFFFFFF);
}

typedef struct Rec_80122590 {
    s32 w[4];
} Rec_80122590;

/* If active, counts the step (D_802437EC < 0x15), advances the byte counter of D_802437E4, copies 16 bytes of arg0
   into the queue (D_802437F0, ring of 0x14 entries from D_802F1FD0). */
void camera_script_record_push(s32 arg0)
{
    Rec_80122590 *dst;
    Rec_80122590 *next;

    if (D_802437E0[0] != 0) {
        D_802437EC[0] = D_802437EC[0] + 1;
        if (D_802437EC[0] < 0x15) {
            *(u8 *)(D_802437E4 + 3) = *(u8 *)(D_802437E4 + 3) + 1;
            dst = (Rec_80122590 *)D_802437F0[0];
            next = dst;
            next = next + 1;
            *dst = *(Rec_80122590 *)arg0;
            D_802437F0[0] = (s32)next;
            if ((u32)(((s32)next - (s32)D_802F1FD0) >> 4) >= 0x14) {
                D_802437F0[0] = (s32)D_802F1FD0;
            }
        }
    }
}

void fx_scatter_rec_step(void)
{
    s32 *p;

    if (D_802437E0[0] != 0) {
        D_802437E4 += 4;
        if (!((u32) ((D_802437E4 - (s32) D_802F1DF0) >> 2) < 0x78)) {
            D_802437E4 = (s32) D_802F1DF0;
            D_802437EC[0] = 0;
        }
        *(u8 *) (D_802437E4 + 3) = 0;
        p = (s32 *) D_802437E4;
        *p = (*p & 0xFF000000) | (D_802437F0[0] & 0xFFFFFF);
    }
}

void fx_scatter_rec_enabled_clear(void) {
    *D_802437E0 = 0;
}

void fx_scatter_rec_rd_set(s32 a0)
{
    s32 t;

    t = D_802437E4 - ((a0 << 16) >> 14);
    D_802437E8 = t;
    if (t - (s32)D_802F1DF0 < 0) {
        D_802437E8 = t + 0x1E0;
    }
}

s32 fx_scatter_spawn();
void fx_scatter_tick(s16 a);

/* If arg0 != 0, sends the queue entries (counter in byte 3 of the word pointed to by D_802437E8) to fx_scatter_spawn
   with ring D_802F1FD0, then advances D_802437E8 by 4 (ring of 0x78 entries from D_802F1DF0); calls
   fx_scatter_tick(arg0). */
void camera_entry_queue_flush(s16 arg0)
{
    s32 *head;
    u8 *cur;
    u8 *base;
    u32 count;
    s16 left;
    u32 word;
    s32 *p;

    if (arg0 != 0) {
        head = (s32 *)D_802437E8;
        word = (u32)*head & 0xFFFFFF;
        count = ((u8 *)head)[3];
        base = D_802F1FD0;
        cur = (u8 *)(word | ((u32)base & 0xFF000000));
        left = count;
        if (count != 0) {
            u8 *ring;

            ring = base;
            do {
                fx_scatter_spawn(cur);
                cur = cur + 16;
                if ((u32)(((s32)cur - (s32)ring) >> 4) >= 0x14) {
                    cur = ring;
                }
            } while (--left > 0);
        }
        p = (s32 *)D_802437E8 + 1;
        D_802437E8 = (s32)p;
        if ((u32)(((s32)p - (s32)D_802F1DF0) >> 2) >= 0x78) {
            D_802437E8 = (s32)D_802F1DF0;
        }
    }
    fx_scatter_tick(arg0);
}

typedef struct Rec_801227C8 {
    s32 w[4];
} Rec_801227C8;

#ifndef PORT_CREDITS_TEXT
/* Copies 20 blocks of 16 bytes from D_802F1FD0 to D_802F3010 (shifted by arg0 * 320), then fills 120 words of
   D_802F22EC from the queue D_802437E4 (ring D_802F1DF0). */
void camera_table_fill(s32 arg0)
{
    s16 n;
    s16 i;
    s32 idx;
    s32 m;
    u8 *dstb;
    s32 *q;
    s32 *p;
    s16 cnt;

    n = arg0;
    i = 0;
    do {
        dstb = (u8 *)D_802F3010;
        idx = i << 4;
        *(Rec_801227C8 *)(dstb + (idx + (((s16)arg0 * 5) << 6))) = *(Rec_801227C8 *)((u8 *)D_802F1FD0 + idx);
        i = i + 1;
    } while (i < 0x14);

    p = (s32 *)D_802437E4;
    m = n * 15;
    q = (s32 *)((u8 *)D_802F22EC + (m << 5));
    cnt = 0x78;
    do {
        if ((s32)p - (s32)D_802F1DF0 < 0) {
            p = D_802F1DF0 + 119;
        }
        *q = *p;
        p = p - 1;
        cnt = cnt - 1;
        q = q - 1;
    } while (cnt > 0);
}
#endif

void fx_scatter_rec_enabled_set(void) {
    *D_802437E0 = 1;
}

void camera_script_reset(void) {
    D_802437F8 = (s32) D_8001B0B4;
    *D_802437FC = 0;
}

void camera_script_start(s32 arg0)
{
    u32 base;
    s32 temp_v1;

    base = (u32)D_80195804;
    temp_v1 = *(s32 *)(((s32)(arg0 << 0x10) >> 0xE) + base);
    D_802437FC[0] = 1;
    D_802437F8 = temp_v1;
}

/* If D_802437FC != 0, reads a 16-bit word from the stream D_802437F8 (-0x8000 = end, back to the start D_8001B0B4),
   adds it to the first word of stage_camera, then looks up sin/cos in sin_table for this word & 0xFFF. */
void camera_script_step(void)
{
    s32 raw;
    StageCam *cam;
    u32 base;
    u32 p1;
    u32 p2;
    s32 a;
    u16 si;
    u16 co;

    if (D_802437FC[0] != 0) {
        raw = *(u16 *)D_802437F8;
        D_802437F8 = D_802437F8 + 2;
        if ((s16)raw == -0x8000) {
            raw = 0;
            D_802437F8 = (s32)D_8001B0B4;
            D_802437FC[0] = 0;
        }
        cam = (StageCam *)stage_camera;
        *(s32 *)stage_camera = *(s32 *)stage_camera + (s16)raw;
        *(StageCam *)stage_camera = *cam;
        base = (u32)sin_table;
        a = ((StageCam *)stage_camera)->pitch & 0xFFF;
        p1 = base + a * 2;
        p2 = base + (a + 0x400) * 2;
        si = *(u16 *)p1;
        co = *(u16 *)p2;
        D_802436EA[0] = si;
        D_802436E8 = co;
    }
}

void srand(u32);

void rand_seed_from_scratchpad(void)
{
    s32 sum;
    s32 *p;
    s16 i;
    s16 t;

    p = (s32 *) 0x1F800000;
    i = 0;
    do {
        t = i + 1;
        i = t;
        sum += *p;
        p += 1;
    } while (t < 0x100);
    srand(sum);
    lcg_seed = sum;
}

void gte_apply_matrixl(u8 *m, s32 a1, s32 a2, s32 a3, s32 *x, s32 *y, s32 *z);
void SetRotMatrix(u8 *m);
void SetTransMatrix(s32 *m);

/* Applies world_matrix to the vector (arg0, arg1, arg2) through the GTE, writing the result into the translation of
   a local matrix (+0x14..+0x1C), adds the translation of world_matrix, then sets the rotation of world_matrix and
   the translation of the local matrix. */
void mat_world_origin_set(s32 arg0, s32 arg1, s32 arg2)
{
    MATRIX mat;

    gte_apply_matrixl(world_matrix, arg0, arg1, arg2, &mat.t[0], &mat.t[1], &mat.t[2]);
    mat.t[0] += ((MATRIX *)world_matrix)->t[0];
    mat.t[1] += ((MATRIX *)world_matrix)->t[1];
    mat.t[2] += ((MATRIX *)world_matrix)->t[2];
    SetRotMatrix(world_matrix);
    SetTransMatrix((s32 *)&mat);
}

void input_edge_clear(void) {
    D_80243808 = 0;
    D_8024380C = 0;
    D_80243800 = 0;
}

void input_edge_update(s32 arg0) {
    s32 temp_v0;

    temp_v0 = D_80243800;
    D_80243808 = arg0;
    D_80243800 = arg0;
    D_8024380C = (arg0 ^ temp_v0) & arg0;
}

/* Returns a*a + b*b, computed by the GTE (IR1 = a, IR2 = b, SQR, MAC1 + MAC2). */
s32 gte_sum_squares_2(s32 a, s32 b)
{
    s32 m1;
    s32 m2;

    gte_mtc2(a, GTE_IR1);
    gte_mtc2(b, GTE_IR2);
    gte_nop();
    gte_nop();
    gte_sqr(0);
    gte_nop();
    gte_nop();
    gte_nop();
    gte_nop();
    gte_mfc2(m1, GTE_MAC1);
    gte_mfc2(m2, GTE_MAC2);
    return m1 + m2;
}

/* Returns a*a + b*b + c*c, computed by the GTE (IR1 = a, IR2 = b, IR3 = c, SQR, MAC1 + MAC2 + MAC3). */
s32 gte_sum_squares_3(s32 a, s32 b, s32 c)
{
    s32 m1;
    s32 m2;
    s32 m3;

    gte_mtc2(a, GTE_IR1);
    gte_mtc2(b, GTE_IR2);
    gte_mtc2(c, GTE_IR3);
    gte_nop();
    gte_nop();
    gte_sqr(0);
    gte_nop();
    gte_nop();
    gte_nop();
    gte_nop();
    gte_mfc2(m1, GTE_MAC1);
    gte_mfc2(m2, GTE_MAC2);
    gte_mfc2(m3, GTE_MAC3);
    return m1 + m2 + m3;
}

#ifdef C_EQUIVALENT
/* Fixed-point square root, the SquareRoot0 of libgte: returns isqrt(a << 12) to within the rounding of the table
   (sqrt(a) * 64), and 0 for a == 0.
   The GTE counts the leading bits of a (LZCR), made even (bit 0 at 0); the mantissa m = a >> (24 - lz), or a << (lz
   - 24) when 24 - lz is negative, is 64..255; table[m - 64] (192 s16 at func_80122BEC: table[i] = isqrt((i + 64) <<
   18)) is shifted left by (31 - lz) / 2 then right by 12.
   For a < 0 (which the callers do not give: sum of squares) it reads outside the table, like the original. */
extern const s16 func_80122BEC[];   /* table of roots */

s32 isqrt_lzcs(s32 a)
{
    s32 c31;
    s32 lz;
    s32 c24;
    s32 m;
    s32 sh;

    gte_mtc2(a, GTE_LZCS);
    c24 = 24;
    c31 = 31;
    gte_mfc2(lz, GTE_LZCR);
    if (a == 0)
        return 0;
    lz &= 0xFFFE;
    sh = c24 - lz;
    if (sh < 0)
        m = a << (lz - 24);
    else
        m = a >> sh;
    return (u32)((s32)(func_80122BEC - 64)[m] << ((c31 - lz) >> 1)) >> 12;
}
#else
INCLUDE_ASM(isqrt_lzcs);
#endif

#ifdef C_EQUIVALENT
/* 80122BEC-80122EC3 is not a routine but a block of data followed by dead code:
   - 80122BEC-80122D6B: the square-root table read by isqrt_lzcs: 192 s16, table[i] = isqrt((i + 64) << 18), that is
     sqrt(m) * 4096 for the mantissa m = 64 + i;
   - 80122D6C, 80122D8C, 80122E28: three small hand-written (GTE) routines that nothing calls.
   The table is computed here by the preprocessor: integer root by Newton's method from the tangent at 64 (4096 + 32
   i), four steps, then a correction of one unit for excess (r * r > x). */

#define SQRT_STEP(x, r) (((r) + (x) / (r)) >> 1)
#define SQRT_4(x, r) SQRT_STEP(x, SQRT_STEP(x, SQRT_STEP(x, SQRT_STEP(x, r))))
#define SQRT_X(i) (((i) + 64) << 18)
#define SQRT_R(i) SQRT_4(SQRT_X(i), 4096 + 32 * (i))
#define SQRT_T(i) (SQRT_R(i) - (SQRT_R(i) * SQRT_R(i) > SQRT_X(i)))
#define SQRT_T8(i) SQRT_T(i), SQRT_T((i) + 1), SQRT_T((i) + 2), SQRT_T((i) + 3), \
                   SQRT_T((i) + 4), SQRT_T((i) + 5), SQRT_T((i) + 6), SQRT_T((i) + 7)

const s16 func_80122BEC[192] = {
    SQRT_T8(0),   SQRT_T8(8),   SQRT_T8(16),  SQRT_T8(24),  SQRT_T8(32),  SQRT_T8(40),
    SQRT_T8(48),  SQRT_T8(56),  SQRT_T8(64),  SQRT_T8(72),  SQRT_T8(80),  SQRT_T8(88),
    SQRT_T8(96),  SQRT_T8(104), SQRT_T8(112), SQRT_T8(120), SQRT_T8(128), SQRT_T8(136),
    SQRT_T8(144), SQRT_T8(152), SQRT_T8(160), SQRT_T8(168), SQRT_T8(176), SQRT_T8(184),
};

/* 80122D6C (dead): IR0 = a, the factor of the gpf that follow. */
void func_80122D6C(s32 a)
{
    gte_mtc2(a, GTE_IR0);
}

/* 80122D8C (dead): n colours (n >= 1): each component of col (s8, step of 4 bytes) multiplied by IR0 (gpf,
   sf = 0), rounded (+ 0x200) then shifted by 10, added to that of base (s8, step of 4 bytes), taken on 5 bits and
   stored as 15 bits (r | g << 5 | b << 10) in out (u16). */
void func_80122D8C(s32 n, s8 *base, s8 *col, u16 *out)
{
    s32 r, g, b, b0, b1, b2;

    do {
        gte_mtc2((s32)col[0], GTE_IR1);
        gte_mtc2((s32)col[1], GTE_IR2);
        gte_mtc2((s32)col[2], GTE_IR3);
        gte_nop();
        gte_gpf(0);
        b0 = base[0];
        b1 = base[1];
        b2 = base[2];
        gte_mfc2(r, GTE_IR1);
        gte_mfc2(g, GTE_IR2);
        gte_mfc2(b, GTE_IR3);
        r = (((r + 0x200) >> 10) + b0) & 0x1F;
        g = (((g + 0x200) >> 10) + b1) & 0x1F;
        b = (((b + 0x200) >> 10) + b2) & 0x1F;
        *out = r | (g << 5) | (b << 10);
        base += 4;
        col += 4;
        out++;
        n--;
    } while (n != 0);
}

/* 80122E28 (dead): 17 vectors v (SVECTOR, 8 bytes) scaled by k (5th argument, on the stack; gpf, sf = 1),
   then (x + o.x, y - o.y, z - o.z) with o the 17 s16[3] of ofs, stored in out1 and out2 (SVECTOR). */
void func_80122E28(s16 *ofs, s16 *v, s16 *out1, s16 *out2, s32 k)
{
    s32 i, x, y, z, ox, oy, oz, w, vz;

    gte_mtc2(k, GTE_IR0);
    i = 17;
    do {
        w = *(s32 *)v;   /* v[0] and v[1] at once: the GTE keeps only 16 bits of IR1 */
        vz = v[2];
        gte_mtc2(w, GTE_IR1);
        gte_mtc2(w >> 16, GTE_IR2);
        gte_mtc2(vz, GTE_IR3);
        gte_nop();
        gte_gpf(1);
        ox = ofs[0];
        oy = -ofs[1];
        oz = -ofs[2];
        gte_mfc2(x, GTE_IR1);
        gte_mfc2(y, GTE_IR2);
        gte_mfc2(z, GTE_IR3);
        x += ox;
        y += oy;
        z += oz;
        out1[0] = x;
        out1[1] = y;
        out1[2] = z;
        ofs += 3;
        v += 4;
        out2[0] = x;
        out2[1] = y;
        out2[2] = z;
        out1 += 4;
        out2 += 4;
        i--;
    } while (i != 0);
}
#else
INCLUDE_ASM(func_80122BEC);
#endif

/* Rotates the 3 rows of a matrix by the current GTE rotation, loads the product as the new rotation, then rotates
   one vector by it.
   rows: 3 SVECTORs (x, y, z, pad) rotated with mvmva (RT x V0 -> IR1-3); rows_out: the 3 rotated rows as s32 (first
   row only stored, the matrix goes to R11-R33); v: SVECTOR rotated by the new matrix into v_out (IR1-3). */
void mat_rot_compose_apply(void *rows, void *rows_out, void *v, void *v_out)
{
    s32 *p;
    s32 w0;
    s32 w1;
    s32 m11;
    s32 m12;
    s32 m13;
    s32 m21;
    s32 m22;
    s32 m23;
    s32 m31;
    s32 m32;
    s32 m33;

    p = rows;
    gte_ldv0(p);
    gte_nop();
    gte_nop();
    gte_mvmva(1, 0, 0, 3, 0); /* IR = RT x V0 */
    p += 2;
    w0 = p[0];
    w1 = p[1];
    gte_mfc2(m11, GTE_IR1);
    gte_mfc2(m12, GTE_IR2);
    gte_mfc2(m13, GTE_IR3);
    gte_mtc2(w0, GTE_VXY0);
    gte_mtc2(w1, GTE_VZ0);
    p += 2;
    gte_nop();
    gte_mvmva(1, 0, 0, 3, 0);
    w0 = p[0];
    w1 = p[1];
    gte_mfc2(m21, GTE_IR1);
    gte_mfc2(m22, GTE_IR2);
    gte_mfc2(m23, GTE_IR3);
    gte_mtc2(w0, GTE_VXY0);
    gte_mtc2(w1, GTE_VZ0);
    p += 2;
    gte_nop();
    gte_mvmva(1, 0, 0, 3, 0);
    gte_mfc2(m31, GTE_IR1);
    gte_mfc2(m32, GTE_IR2);
    gte_mfc2(m33, GTE_IR3);
    ((s32 *)rows_out)[0] = m11;
    ((s32 *)rows_out)[1] = m12;
    ((s32 *)rows_out)[2] = m13;
    w0 = m12 << 16;
    m11 &= 0xFFFF;
    w0 |= m11;
    gte_ctc2(w0, GTE_R11R12);
    w0 = m21 << 16;
    m13 &= 0xFFFF;
    w0 |= m13;
    gte_ctc2(w0, GTE_R13R21);
    w0 = m23 << 16;
    m22 &= 0xFFFF;
    w0 |= m22;
    gte_ctc2(w0, GTE_R22R23);
    w0 = m32 << 16;
    m31 &= 0xFFFF;
    w0 |= m31;
    gte_ctc2(w0, GTE_R31R32);
    gte_ctc2(m33, GTE_R33);
    gte_ldv0(v);
    gte_nop();
    gte_nop();
    gte_mvmva(1, 0, 0, 3, 0);
    gte_swc2(GTE_IR1, v_out, 0);
    gte_swc2(GTE_IR2, v_out, 4);
    gte_swc2(GTE_IR3, v_out, 8);
    gte_nop();
}

typedef union {
    u16 w;
    struct {
        u16 r : 5;
        u16 g : 5;
        u16 b : 5;
        u16 a : 1;
    } c;
} Rgb555_80122FB4;

typedef struct {
    u16 x;
    u16 y;
    s16 w;
    s16 h;
} PortraitRect_80122FB4;

/* PsyQ TIM_IMAGE (OpenTIM/ReadTIM) */
typedef struct {
    u32 mode;
    PortraitRect_80122FB4 *crect;
    u16 *caddr;
    PortraitRect_80122FB4 *prect;
    u16 *paddr;
} PortraitTim_80122FB4;

s32 archive_pair_load(u32 dest, s32 idx);
s32 portrait_decode(u8 *src, u8 *dst);
s32 OpenTIM(void *);
void ReadTIM(void *);
void LoadImage(void *, void *);
void DrawSync(s32);

/* Loads portrait archive idx (DrawSync first), decodes it into a TIM stream, scales the RGB555 colours of the first
   TIM's CLUT by tint[0..2] / 128 (clamped to 31; alt_pal != 0 swaps the channels: r = g, g = r / 2) and sends that
   CLUT to VRAM at rect[0..1], then sends every TIM image on a 4x4 grid starting at rect[2..3] (next column group
   0x40 to the right). */
void portrait_tim_upload_tinted(s32 idx, u16 *rect, s16 *tint, s16 alt_pal)
{
    PortraitTim_80122FB4 tim;
#ifdef PORT_PS1
    u8 *dec = port_scratch_lo();
    u8 *archive = port_scratch_hi();
#else
    u8 dec[0x12000];      /* decoded TIM stream */
    u8 archive[0x12000];  /* raw archive entry */
#endif
    u8 *blk;              /* current TIM block of the stream */
    u16 *dst;
    s32 first;            /* 1 until the CLUT has been uploaded */
    s16 col;
    s16 row;
    u16 base_x;
    u16 base_y;
    u16 cur_x;
    u16 cur_y;
    Rgb555_80122FB4 px;
    s16 h;
    s16 w;
    s32 rc, gc, bc, c, br;

#ifdef PORT_PS1
    if (port_credits_kept(((u32)rect - (u32)D_801957C4) >> 3, idx + 1))
        return;
#endif
    DrawSync(0);
    if (D_802434E6 == 0) {
        alt_pal = 0;
    }
    if (archive_pair_load((u32)archive, idx) != 0) {
        portrait_decode(archive, dec);
        blk = dec;
        col = 0;
        row = 0;
        first = 1;
        base_x = rect[2];
        base_y = rect[3];
        cur_x = base_x;
        cur_y = base_y;
        if (*(s32 *)dec == 0x10) {
            do {
                OpenTIM(blk);
                ReadTIM(&tim);
                if (first == 1) {
                    first = 0;
                    h = tim.crect->h;
                    dst = tim.caddr;
                    if (h > 0) {
                        do {
                            w = tim.crect->w;
                            if (w > 0) {
                                do {
                                    if (*dst != 0) {
                                        px.w = *dst;
                                        rc = (px.c.r * tint[0]) / 128;
                                        c = 0x1F;
                                        if (rc < 0x20) c = rc;
                                        rc = c;
                                        gc = (px.c.g * tint[1]) / 128;
                                        c = 0x1F;
                                        if (gc < 0x20) c = gc;
                                        gc = c;
                                        br = (px.c.b * tint[2]) / 128;
                                        bc = 0x1F;
                                        if (br < 0x20) bc = br;
                                        px.c.r = rc;
                                        px.c.g = gc;
                                        px.c.b = bc;
                                        if (alt_pal != 0) {
                                            px.c.r = gc;
                                            px.c.g = rc / 2;
                                            px.c.b = bc;
                                        }
                                        if ((px.w & 0x7FFF) == 0) {
                                            px.c.b = 1; /* never fully black (black is transparent) */
                                        }
                                        *dst = px.w;
                                    }
                                    dst++;
                                } while (--w > 0);
                            }
                        } while (--h > 0);
                    }
                    tim.crect->x = rect[0];
                    tim.crect->y = rect[1];
                    LoadImage(tim.crect, tim.caddr);
                    DrawSync(0);
                }
#ifdef PORT_PS1
                if (base_y < 0x100) {
                    s16 max_col = (base_y == 0x40) ? 8 : 4;
                    s16 max_row = (base_y == 0x40) ? 2 : 4;
                    port_vram_upload_half4(cur_x, cur_y, tim.prect->w, tim.prect->h, tim.paddr);
                    col = col + 1;
                    cur_x += tim.prect->w >> 1;
                    if (col >= max_col) {
                        cur_y += tim.prect->h >> 1;
                        row = row + 1;
                        if (row >= max_row) {
                            row = 0;
                            cur_y = base_y;
                            base_x += (base_y == 0x40) ? 0x40 : 0x20;
                        }
                        col = 0;
                        cur_x = base_x;
                    }
                } else {
                    tim.prect->x = cur_x;
                    tim.prect->y = cur_y;
                    LoadImage(tim.prect, tim.paddr);
                    DrawSync(0);
                    col = col + 1;
                    cur_x += tim.prect->w;
                    if (col >= 4) {
                        cur_y += tim.prect->h;
                        row = row + 1;
                        if (row >= 4) {
                            row = 0;
                            cur_y = base_y;
                            base_x += 0x40;
                        }
                        col = 0;
                        cur_x = base_x;
                    }
                }
#else
                tim.prect->x = cur_x;
                tim.prect->y = cur_y;
                LoadImage(tim.prect, tim.paddr);
                DrawSync(0);
                col = col + 1;
                cur_x += tim.prect->w;
                if (col >= 4) {
                    cur_y += tim.prect->h;
                    row = row + 1;
                    if (row >= 4) {
                        row = 0;
                        cur_y = base_y;
                        base_x += 0x40;
                    }
                    col = 0;
                    cur_x = base_x;
                }
#endif
                blk = blk + 8;
                blk = blk + ((*(u32 *)blk >> 2) << 2);
                blk = blk + ((*(u32 *)blk >> 2) << 2);
            } while (*(s32 *)blk == 0x10);
        }
    }
}

typedef union {
    u16 w;
    struct {
        u16 r : 5;
        u16 g : 5;
        u16 b : 5;
        u16 a : 1;
    } c;
} Rgb555_801233A8;

typedef struct {
    u16 x;
    u16 y;
    s16 w;
    s16 h;
} PortraitRect_801233A8;

/* PsyQ TIM_IMAGE (OpenTIM/ReadTIM) */
typedef struct {
    u32 mode;
    PortraitRect_801233A8 *crect;
    u16 *caddr;
    PortraitRect_801233A8 *prect;
    u16 *paddr;
} PortraitTim_801233A8;

s32 archive_pair_load(u32 dest, s32 idx);
s32 portrait_decode(u8 *src, u8 *dst);
s32 OpenTIM(void *);
void ReadTIM(void *);
void LoadImage(void *, void *);
void DrawSync(s32);

/* Same as portrait_tim_upload_tinted without the initial DrawSync, with an unused first argument and alt_pal read
   from the stack: loads portrait archive idx, decodes it, tints and sends the first TIM's CLUT at rect[0..1], then
   every TIM image on a 4x4 grid starting at rect[2..3]. */
void portrait_tim_upload_tinted_b(s32 unused, s32 idx, u16 *rect, s16 *tint, s16 alt_pal)
{
    PortraitTim_801233A8 tim;
#ifdef PORT_PS1
    u8 *dec = port_scratch_lo();
    u8 *archive = port_scratch_hi();
#else
    u8 dec[0x12000];      /* decoded TIM stream */
    u8 archive[0x12000];  /* raw archive entry */
#endif
    u8 *blk;              /* current TIM block of the stream */
    u16 *dst;
    s32 first;            /* 1 until the CLUT has been uploaded */
    s16 col;
    s16 row;
    u16 base_x;
    u16 base_y;
    u16 cur_x;
    u16 cur_y;
    Rgb555_801233A8 px;
    s16 h;
    s16 w;
    s32 rc, gc, bc, c, br;

    blk = dec;
    if (D_802434E6 == 0) {
        alt_pal = 0;
    }
    if (archive_pair_load((u32)archive, idx) != 0) {
        portrait_decode(archive, dec);
        col = 0;
        row = 0;
        first = 1;
        base_x = rect[2];
        base_y = rect[3];
        cur_x = base_x;
        cur_y = base_y;
        if (*(s32 *)dec == 0x10) {
            do {
                OpenTIM(blk);
                ReadTIM(&tim);
                if (first == 1) {
                    first = 0;
                    h = tim.crect->h;
                    dst = tim.caddr;
                    if (h > 0) {
                        do {
                            w = tim.crect->w;
                            if (w > 0) {
                                do {
                                    if (*dst != 0) {
                                        px.w = *dst;
                                        rc = (px.c.r * tint[0]) / 128;
                                        c = 0x1F;
                                        if (rc < 0x20) c = rc;
                                        rc = c;
                                        gc = (px.c.g * tint[1]) / 128;
                                        c = 0x1F;
                                        if (gc < 0x20) c = gc;
                                        gc = c;
                                        br = (px.c.b * tint[2]) / 128;
                                        bc = 0x1F;
                                        if (br < 0x20) bc = br;
                                        px.c.r = rc;
                                        px.c.g = gc;
                                        px.c.b = bc;
                                        if (alt_pal != 0) {
                                            px.c.r = gc;
                                            px.c.g = rc / 2;
                                            px.c.b = bc;
                                        }
                                        if ((px.w & 0x7FFF) == 0) {
                                            px.c.b = 1; /* never fully black (black is transparent) */
                                        }
                                        *dst = px.w;
                                    }
                                    dst++;
                                } while (--w > 0);
                            }
                        } while (--h > 0);
                    }
                    tim.crect->x = rect[0];
                    tim.crect->y = rect[1];
                    LoadImage(tim.crect, tim.caddr);
                    DrawSync(0);
                }
#ifdef PORT_PS1
                if (base_y < 0x100) {
                    s16 max_col = (base_y == 0x40) ? 8 : 4;
                    s16 max_row = (base_y == 0x40) ? 2 : 4;
                    port_vram_upload_half4(cur_x, cur_y, tim.prect->w, tim.prect->h, tim.paddr);
                    col = col + 1;
                    cur_x += tim.prect->w >> 1;
                    if (col >= max_col) {
                        cur_y += tim.prect->h >> 1;
                        row = row + 1;
                        if (row >= max_row) {
                            row = 0;
                            cur_y = base_y;
                            base_x += (base_y == 0x40) ? 0x40 : 0x20;
                        }
                        col = 0;
                        cur_x = base_x;
                    }
                } else {
                    tim.prect->x = cur_x;
                    tim.prect->y = cur_y;
                    LoadImage(tim.prect, tim.paddr);
                    DrawSync(0);
                    col = col + 1;
                    cur_x += tim.prect->w;
                    if (col >= 4) {
                        cur_y += tim.prect->h;
                        row = row + 1;
                        if (row >= 4) {
                            row = 0;
                            cur_y = base_y;
                            base_x += 0x40;
                        }
                        col = 0;
                        cur_x = base_x;
                    }
                }
#else
                tim.prect->x = cur_x;
                tim.prect->y = cur_y;
                LoadImage(tim.prect, tim.paddr);
                DrawSync(0);
                col = col + 1;
                cur_x += tim.prect->w;
                if (col >= 4) {
                    cur_y += tim.prect->h;
                    row = row + 1;
                    if (row >= 4) {
                        row = 0;
                        cur_y = base_y;
                        base_x += 0x40;
                    }
                    col = 0;
                    cur_x = base_x;
                }
#endif
                blk = blk + 8;
                blk = blk + ((*(u32 *)blk >> 2) << 2);
                blk = blk + ((*(u32 *)blk >> 2) << 2);
            } while (*(s32 *)blk == 0x10);
        }
    }
}

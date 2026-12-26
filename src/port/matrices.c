/* Matrix products of the port, in place of the PsyQ ones (renamed in port_ps1.h): the same GTE commands on the same
 * columns, so the same bits and the same GTE state, without the calls and the waits between them: the columns of b
 * are packed while the GTE works.
 *
 * Columns of b (rows in memory): x0 = m[0][0] | m[1][0] << 16, z0 = m[2][0], and so on. */
#include "port.h"
#include "ps1_asm.h"
#include "gte.h"

#define W(p, o) (*(const u32 *)((const u8 *)(p) + (o)))
#define H(p, o) (*(const u16 *)((const u8 *)(p) + (o)))
#define HIGH 0xFFFF0000u

struct cols { u32 x0, z0, x1, z1, x2, z2; };
struct rot { u32 w0, w1, w2, w3, w4; };

#define LOAD_ROT(a) \
    do { \
        u32 r0 = W(a, 0), r1 = W(a, 4), r2 = W(a, 8), r3 = W(a, 12), r4 = W(a, 16); \
        gte_ctc2(r0, GTE_R11R12); \
        gte_ctc2(r1, GTE_R13R21); \
        gte_ctc2(r2, GTE_R22R23); \
        gte_ctc2(r3, GTE_R31R32); \
        gte_ctc2(r4, GTE_R33); \
    } while (0)

static inline __attribute__((always_inline)) struct cols columns(const void *b)
{
    struct cols c;
    u32 b0 = W(b, 0), b1 = W(b, 4), b2 = W(b, 8), b3 = W(b, 12);

    c.x0 = (b0 & 0xFFFF) | (b1 & HIGH);
    c.x1 = (b0 >> 16) | (b2 << 16);
    c.x2 = (b1 & 0xFFFF) | (b2 & HIGH);
    c.z0 = b3;
    c.z1 = b3 >> 16;
    c.z2 = W(b, 16);
    return c;
}

/* Rotation of the GTE x the columns c */
static inline __attribute__((always_inline)) struct rot rot_mul(struct cols c)
{
    struct rot r;
    u32 x, y, z, x1, y1, z1, x2, y2;

    gte_mtc2_2(c.x0, GTE_VXY0, c.z0, GTE_VZ0);
    gte_nop();
    gte_mvmva(1, 0, 0, 3, 0);
    gte_mfc2(x, GTE_IR1);
    gte_mfc2(y, GTE_IR2);
    gte_mfc2(z, GTE_IR3);
    gte_mtc2_2(c.x1, GTE_VXY0, c.z1, GTE_VZ0);
    x &= 0xFFFF;
    KEEP(x);
    gte_mvmva(1, 0, 0, 3, 0);
    gte_mfc2(x1, GTE_IR1);
    gte_mfc2(y1, GTE_IR2);
    gte_mfc2(z1, GTE_IR3);
    gte_mtc2_2(c.x2, GTE_VXY0, c.z2, GTE_VZ0);
    r.w0 = x | (x1 << 16);
    KEEP(r.w0);
    gte_mvmva(1, 0, 0, 3, 0);
    r.w3 = (z & 0xFFFF) | (z1 << 16);
    gte_mfc2(x2, GTE_IR1);
    gte_mfc2(y2, GTE_IR2);
    gte_mfc2(r.w4, GTE_IR3);
    r.w1 = (x2 & 0xFFFF) | (y << 16);
    r.w2 = (y1 & 0xFFFF) | (y2 << 16);
    return r;
}

/* Rotation of the GTE x t, 32-bit t = h * 0x8000 + l by sign and magnitude, plus the translation o */
#define SPLIT(v, h) \
    if (v < 0) { \
        h = -(-v >> 15); \
        v = -(-v & 0x7FFF); \
    } else { \
        h = v >> 15; \
        v &= 0x7FFF; \
    }

static inline __attribute__((always_inline)) void long_mul(const s32 *t, const s32 *o, s32 *x, s32 *y, s32 *z)
{
    s32 tx = t[0], ty = t[1], tz = t[2], hx, hy, hz;

    SPLIT(tx, hx)
    SPLIT(ty, hy)
    SPLIT(tz, hz)
    gte_mtc2_3(hx, GTE_IR1, hy, GTE_IR2, hz, GTE_IR3);
    gte_nop();
    gte_mvmva(0, 0, 3, 3, 0);
    gte_mfc2(hx, GTE_MAC1);
    gte_mfc2(hy, GTE_MAC2);
    gte_mfc2(hz, GTE_MAC3);
    gte_mtc2_3(tx, GTE_IR1, ty, GTE_IR2, tz, GTE_IR3);
    hx = (hx << 3) + o[0];
    KEEP(hx);
    gte_mvmva(1, 0, 3, 3, 0);
    hy = (hy << 3) + o[1];
    hz = (hz << 3) + o[2];
    gte_mfc2(tx, GTE_MAC1);
    gte_mfc2(ty, GTE_MAC2);
    gte_mfc2(tz, GTE_MAC3);
    *x = tx + hx;
    *y = ty + hy;
    *z = tz + hz;
}

#define STORE_ROT(r, m) \
    do { \
        u32 *d_ = (u32 *)(m); \
        d_[0] = (r).w0; \
        d_[1] = (r).w1; \
        d_[2] = (r).w2; \
        d_[3] = (r).w3; \
        d_[4] = (r).w4; \
    } while (0)

/* r = a x b, 32-bit translation of b */
void *port_CompMatrixLV(const void *a, const void *b, void *r)
{
    struct rot m;
    s32 x, y, z;

    LOAD_ROT(a);
    m = rot_mul(columns(b));
    long_mul((const s32 *)b + 5, (const s32 *)a + 5, &x, &y, &z);
    STORE_ROT(m, r);
    ((s32 *)r)[5] = x;
    ((s32 *)r)[6] = y;
    ((s32 *)r)[7] = z;
    return r;
}

/* r = a x b, 16-bit translation of b */
void *port_CompMatrix(const void *a, const void *b, void *r)
{
    struct rot m;
    const s32 *o = (const s32 *)a + 5;
    s32 x, y, z;

    LOAD_ROT(a);
    m = rot_mul(columns(b));
    x = H(b, 0x14) | (W(b, 0x18) << 16);
    z = W(b, 0x1C);
    gte_mtc2_2(x, GTE_VXY0, z, GTE_VZ0);
    gte_nop();
    gte_mvmva(1, 0, 0, 3, 0);
    gte_mfc2(x, GTE_MAC1);
    gte_mfc2(y, GTE_MAC2);
    gte_mfc2(z, GTE_MAC3);
    x += o[0];
    y += o[1];
    z += o[2];
    STORE_ROT(m, r);
    ((s32 *)r)[5] = x;
    ((s32 *)r)[6] = y;
    ((s32 *)r)[7] = z;
    return r;
}

/* r = a x b, rotations only */
void *port_MulMatrix0(const void *a, const void *b, void *r)
{
    struct rot m;

    LOAD_ROT(a);
    m = rot_mul(columns(b));
    STORE_ROT(m, r);
    return r;
}

/* What fighter_part_draw sets up for each part: light matrix = light x part (unless light is null), then rotation and
 * translation = world x part. */
void part_matrices_set(const void *light, const void *world, const void *part)
{
    struct cols c = columns(part);
    struct rot m;
    s32 x, y, z;

    if (light) {
        LOAD_ROT(light);
        m = rot_mul(c);
        gte_ctc2(m.w0, GTE_L11L12);
        gte_ctc2(m.w1, GTE_L13L21);
        gte_ctc2(m.w2, GTE_L22L23);
        gte_ctc2(m.w3, GTE_L31L32);
        gte_ctc2(m.w4, GTE_L33);
    }
    LOAD_ROT(world);
    m = rot_mul(c);
    long_mul((const s32 *)part + 5, (const s32 *)world + 5, &x, &y, &z);
    gte_ctc2(m.w0, GTE_R11R12);
    gte_ctc2(m.w1, GTE_R13R21);
    gte_ctc2(m.w2, GTE_R22R23);
    gte_ctc2(m.w3, GTE_R31R32);
    gte_ctc2(m.w4, GTE_R33);
    gte_ctc2(x, GTE_TRX);
    gte_ctc2(y, GTE_TRY);
    gte_ctc2(z, GTE_TRZ);
}

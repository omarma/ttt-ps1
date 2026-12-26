/* Scenery of the stage in the matches: the 3D stage of the arcade printed on a box without a roof around the arena,
 * as Tekken 3 does on PS1. The box is a ring of columns, each of up to 4 textured quads; neighbours share their edge
 * texels and the picture is continuous all around, corners included, so that no seam shows
 * (installer/convert/stages.py).
 *
 * As on the arcade board, the scenery follows the middle of the fighters (D_80340090, smoothed by the stage code)
 * and turns with the axis of the fight (D_802439E4). It is drawn after the floor, whose far edge it covers.
 *
 * VRAM: (448,0) 64 x 480 and (384,256) 64 x 64, the same place for every stage; anims_curves.c has the rest of the
 * strip. Main RAM: the undo log of vram.c, which serves only outside the 368-wide matches; port_vram_combat() is
 * true long before decor_load() and the log is empty by then (its first two words stay its own). */
#include "port.h"
#include "gte.h"
#include "ps1_asm.h"

#define DECOR_AT        (15u * 0x6000u)     /* in ttt-floors.bin, after the floors */
#define DECOR_BLOCK     0x11800u
#define DECOR_STRIP_AT  0x800u
#define DECOR_REST_AT   0xF800u
#define DECOR_QUADS     48u                 /* 40 at most in a fight */
#define DECOR_LEVELS    6                   /* two RTPT a column */
#define DECOR_OT        (0xFF0 / 4)         /* just before the floor (0xFF4) in depth: drawn after it */

typedef struct {
    u8 cols, rows;
    u16 clut_y;                 /* palettes from (384, clut_y), 4 a line */
    s16 y[DECOR_LEVELS];        /* edges of the rows, downwards */
    u8 height[4];               /* texel steps of each row */
    s16 at[64][2];              /* x, z of the left edge of each column, clockwise seen from above */
    u16 tile[256];              /* v | u / 32 << 8 | page << 11 */
    u8 clut[256];
    u8 top[4];                  /* colour above the wall; brightness of the tiles, 0: as they are */
} DecorHead;                    /* start of a block of the file */

typedef struct {                /* what stays in main RAM */
    s32 cols, rows;
    s32 y[DECOR_LEVELS];        /* high half of the vertices */
    s32 v[4];                   /* texel steps of each row, high byte of the coordinates */
    u16 at[64][2];
    u32 tile[256];              /* clut << 16 | uv of the first corner */
    u8 page[256];
} Decor;

extern u32 vram_log[];                      /* 1 536 words */
#define decor           (*(Decor *)(vram_log + 2))
#define decor_packets   (vram_log + 2 + sizeof(Decor) / 4u)
typedef char decor_room[2u + sizeof(Decor) / 4u + 2u * DECOR_QUADS * 10u <= 1536u ? 1 : -1];

s32 decor_ready;
u8 decor_top[4];                            /* top of the head of the block */
u32 decor_quads;                            /* of the last frame */

extern s32 ot_active_buffer, D_80340090[], D_802439E4[];
extern u16 stage_id;
extern u8 stage_camera[], animc_scenery;    /* anims_curves.c */
extern u8 floor_ogre;                       /* flat_floor.c */
extern const s16 sin_table[];
void mat_world_origin_set(s32 x, s32 y, s32 z);

/* From floor_load(), video output blanked. buf: DECOR_BLOCK bytes, zero afterwards. */
OVL_MATCH void decor_load(s32 fd, u32 *buf)
{
    static RECT strip = {448, 0, 64, 480}, rest = {384, 256, 64, 64};
    static const u8 page[3] = {0x07, 0x17, 0x16};
    const DecorHead *f = (const DecorHead *)buf;
    u32 i;

    decor_ready = 0;
    if (!animc_scenery)
        return;                             /* the animations of these fighters have the room */
    pc_lseek(fd, DECOR_AT + (stage_id % 15u + (floor_ogre ? 15u : 0u)) * DECOR_BLOCK, 0);
    pc_read(fd, DECOR_BLOCK, buf);
    if (f->cols == 0)
        return;                             /* no scenery for this stage */
    decor.cols = f->cols;
    decor.rows = f->rows;
    for (i = 0; i < DECOR_LEVELS; i++)
        decor.y[i] = f->y[i] << 16;
    for (i = 0; i < 4; i++)
        decor.v[i] = f->height[i] << 8;
    for (i = 0; i < 4; i++)
        decor_top[i] = f->top[i];
    for (i = 0; i < 64; i++) {
        decor.at[i][0] = (u16)f->at[i][0];
        decor.at[i][1] = (u16)f->at[i][1];
    }
    for (i = 0; i < 256; i++) {
        u32 t = f->tile[i], c = f->clut[i];

        decor.tile[i] = (((f->clut_y + (c >> 2)) << 6) | (24 + (c & 3))) << 16 | (t & 0xFF) << 8 | (t & 0x700) >> 3;
        decor.page[i] = page[t >> 11 & 3];
    }
    for (i = 0; i < 2u * DECOR_QUADS; i++) {        /* the words that never change; each packet points at the last */
        u32 *q = decor_packets + i * 10u;

        q[0] = 9u << 24 | ((u32)(q - 10) & 0xFFFFFF);
        /* textured quad, colours of the texture as they are, or darker */
        q[1] = decor_top[3] ? 0x2C000000u | decor_top[3] * 0x10101u : 0x2D808080u;
    }
    LoadImage(&strip, buf + DECOR_STRIP_AT / 4);
    LoadImage(&rest, buf + DECOR_REST_AT / 4);
    DrawSync(0);
    for (i = 0; i < DECOR_BLOCK / 4; i++)
        buf[i] = 0;
    decor_ready = 1;
}

/* The scratchpad is free here (flat_floor.c). */
/* Every frame: speed first. */
#define HOT __attribute__((optimize("O2")))

#define DECOR_SCR ((s32 (*)[DECOR_LEVELS])0x1F800000)

/* Projects the left edge of column k. Returns -1 left of the picture, 1 right of it or too close, else 0. */
static HOT s32 decor_edge(s32 k, s32 *xy)
{
    const Decor *h = &decor;
    s32 x = h->at[k][0], z = h->at[k][1], y0 = h->y[0] | x, y1 = h->y[1] | x, y2 = h->y[2] | x, sz, i;

    gte_mtc2_3(z, GTE_VZ0, z, GTE_VZ1, z, GTE_VZ2);
    gte_mtc2_3(y0, GTE_VXY0, y1, GTE_VXY1, y2, GTE_VXY2);
    y0 = h->y[3] | x;
    gte_nop();
    gte_rtpt();
    y1 = h->y[4] | x;
    y2 = h->y[5] | x;
    gte_swc2(GTE_SXY0, xy, 0);
    gte_swc2(GTE_SXY1, xy, 4);
    gte_swc2(GTE_SXY2, xy, 8);
    gte_mfc2(sz, GTE_SZ3);
    gte_mtc2_3(y0, GTE_VXY0, y1, GTE_VXY1, y2, GTE_VXY2);
    if (sz < 0x400)
        return 1;
    gte_nop();
    gte_rtpt();
    gte_swc2(GTE_SXY0, xy, 12);
    gte_swc2(GTE_SXY1, xy, 16);
    gte_swc2(GTE_SXY2, xy, 20);
    /* an edge is nearly upright on the screen: its two ends tell */
    x = (s16)xy[0];
    i = (s16)xy[h->rows];
    if ((x & i) < 0)
        return -1;
    return x >= 368 && i >= 368;
}

static HOT u32 *decor_column(s32 k, const s32 *a, const s32 *b, u32 *q, const u32 *end)
{
    const Decor *h = &decor;
    s32 n = k * h->rows;
    const u32 *t = h->tile + n, *last = t + h->rows;
    const u8 *page = h->page + n;
    const s32 *v = h->v;
    s32 a0 = *a++, b0 = *b++;

    for (; t != last; t++, page++, v++) {
        s32 a1 = *a++, b1 = *b++;
        u32 uv = *t;

        if ((a1 & b1) >= 0) {               /* else above the picture */
            if ((a0 >= 240 << 16 && b0 >= 240 << 16) || q == end)
                break;
            q[2] = a0;
            q[3] = uv;
            uv &= 0xFFFF;
            q[4] = b0;
            q[5] = (uv + 31) | (u32)*page << 16;
            uv += *v;
            q[6] = a1;
            q[7] = uv;
            q[8] = b1;
            q[9] = uv + 31;
            q += 10;
        }
        a0 = a1;
        b0 = b1;
    }
    return q;
}

/* From flat_floor_draw(), once a frame: the stage code has just updated the middle and the axis. */
void decor_draw(void)
{
    static u8 middle;                       /* column in front of the camera at the last frame */
    const Decor *h = &decor;
    const s32 *cam = (const s32 *)stage_camera;
    u32 *start = decor_packets + ot_active_buffer * (DECOR_QUADS * 10u), *q = start;
    u32 *ot = (u32 *)((u32 *)ot_current)[1] + DECOR_OT;
    u32 r0, r1, r2, r3, r4;
    s32 m[3][3], i, k, c, s, trx, n = h->cols, side;

    if (!decor_ready || !port_display_is_368())
        return;
    mat_world_origin_set(D_80340090[0] + cam[5], 0, D_80340090[2] + cam[7]);

    /* rotation of the camera times that of the box: -axis around y */
    i = D_802439E4[0] & 0xFFF;
    s = sin_table[i];
    c = sin_table[i + 0x400];
    gte_cfc2(r0, GTE_R11R12);
    gte_cfc2(r1, GTE_R13R21);
    gte_cfc2(r2, GTE_R22R23);
    gte_cfc2(r3, GTE_R31R32);
    gte_cfc2(r4, GTE_R33);
    m[0][0] = (s16)r0;       m[0][1] = r0 >> 16;       m[0][2] = (s16)r1;
    m[1][0] = (s32)r1 >> 16; m[1][1] = r2 & 0xFFFF;    m[1][2] = (s32)r2 >> 16;
    m[2][0] = (s16)r3;       m[2][1] = r3 >> 16;       m[2][2] = (s16)r4;
    for (i = 0; i < 3; i++) {
        s32 a = m[i][0], b = m[i][2];

        m[i][0] = (a * c + b * s) >> 12;
        m[i][2] = (b * c - a * s) >> 12;
    }
    gte_ctc2((m[0][0] & 0xFFFF) | m[0][1] << 16, GTE_R11R12);
    gte_ctc2((m[0][2] & 0xFFFF) | m[1][0] << 16, GTE_R13R21);
    gte_ctc2((m[1][1] & 0xFFFF) | m[1][2] << 16, GTE_R22R23);
    gte_ctc2((m[2][0] & 0xFFFF) | m[2][1] << 16, GTE_R31R32);
    gte_ctc2(m[2][2], GTE_R33);
    gte_cfc2(trx, GTE_TRX);

    /* The camera is inside the box: the column in front of it is where x changes sign, reached the short way. */
#define DECOR_X(k) (((m[0][0] * (s16)h->at[k][0] + m[0][2] * (s16)h->at[k][1]) >> 12) + trx)
    k = middle < n ? middle : 0;
    for (i = 0; i < n && DECOR_X(k) > 0; i++)
        k = k ? k - 1 : n - 1;
    for (i = 0; i < n; i++) {
        s32 next = k + 1 < n ? k + 1 : 0;

        if (DECOR_X(next) > 0)
            break;
        k = next;
    }
    middle = k;

    /* From there to the right, then to the left. */
    for (side = 0; side < 2; side++) {
        s32 *a = DECOR_SCR[0], *b = DECOR_SCR[1], *t;

        k = middle;
        i = decor_edge(k, a);
        if (i > 0)
            break;                          /* the camera is out of the box, or against it */
        if (side && i)
            break;                          /* already left of the picture */
        for (i = 0; i < n / 2; i++) {
            s32 out;

            if (side == 0) {
                s32 col = k;

                k = k + 1 < n ? k + 1 : 0;
                out = decor_edge(k, b);
                q = decor_column(col, a, b, q, start + DECOR_QUADS * 10u);
            } else {
                k = k ? k - 1 : n - 1;
                out = decor_edge(k, b);
                q = decor_column(k, b, a, q, start + DECOR_QUADS * 10u);
            }
            if (out)
                break;
            t = a;
            a = b;
            b = t;
        }
    }
    decor_quads = (u32)(q - start) / 10u;
    if (q == start)
        return;
    *start = 9u << 24 | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)(q - 10) & 0xFFFFFF);
}

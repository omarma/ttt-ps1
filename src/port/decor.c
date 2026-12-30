/* Scenery of the stage in the matches: the 3D stage of the arcade printed on a box without a roof around the arena,
 * as Tekken 3 does on PS1. The box is a ring of columns, each of up to 4 textured quads; neighbours share their edge
 * texels and the picture is continuous all around, corners included, so that no seam shows
 * (installer/convert/stages.py).
 *
 * As on the arcade board, the scenery follows the middle of the fighters (D_80340090, smoothed by the stage code)
 * and turns with the axis of the fight (D_802439E4). It is drawn after the floor, whose far edge it covers.
 *
 * VRAM: (448,0) 64 x 480 and (384,256) 64 x 64, the same place for every stage; anims_curves.c has the rest of the
 * strip. In 1 ON 1 the picture is finer: it also has the room of the partners, (512,256) 256 x 256.
 * Main RAM: the undo log of vram.c, which serves only outside the 368-wide matches; port_vram_combat() is
 * true long before decor_load() and the log is empty by then (its first two words stay its own).
 *
 * The rankings, 512 wide and without fighters, show the finer picture too: textures in the holes of that screen, the
 * rest in the room of the models (decor_ranks_load). */
#include "port.h"
#include "gte.h"
#include "ps1_asm.h"

#define DECOR_AT        (15u * 0x6000u)     /* in ttt-floors.bin, after the floors */
#define DECOR_BLOCK     0x11800u
#define DECOR_STRIP_AT  0x800u
#define DECOR_REST_AT   0xF800u
#define DECOR_FINE_AT   (DECOR_AT + 30u * DECOR_BLOCK)      /* 1 ON 1: the same 30 blocks, each with one more picture */
#define DECOR_FINE_MORE 0x20000u
#define DECOR_QUADS     60u                 /* fighters as far apart as they can be: 60 at most, 95 in 1 ON 1 */
#define DECOR_FINE_QUADS 96u
#define DECOR_RANKS_QUADS 96u
#define DECOR_COLS      80
#define DECOR_TILES     320
#define DECOR_LEVELS    6                   /* two RTPT a column */
#define DECOR_OT        (0xFF0 / 4)         /* just before the floor (0xFF4) in depth: drawn after it */

typedef struct {
    u8 cols, rows;
    u16 clut_y;                 /* palettes from (384, clut_y), 4 a line */
    s16 y[DECOR_LEVELS];        /* edges of the rows, downwards */
    u8 height[4];               /* texel steps of each row */
    s16 at[DECOR_COLS][2];      /* x, z of the left edge of each column, clockwise seen from above */
    u16 tile[DECOR_TILES];      /* v | u / 32 << 8 | page << 11 */
    u8 clut[DECOR_TILES];
    u8 top[4];                  /* colour above the wall; brightness of the tiles, 0: as they are */
} DecorHead;                    /* start of a block of the file */

typedef struct {                /* what stays in main RAM */
    s32 cols, rows;
    s32 y[DECOR_LEVELS];        /* high half of the vertices */
    s32 v[4];                   /* texel steps of each row, high byte of the coordinates */
    u16 at[DECOR_COLS][2];
    u32 tile[DECOR_TILES];      /* clut << 16 | uv of the first corner, a multiple of 32 | page. The packets follow the
                                 * last one that is used */
} Decor;

extern u32 vram_log[];                      /* 1 536 words */
#define decor           (*(Decor *)(vram_log + 2))
/* 1 ON 1 draws more quads: they take the room of the model of a partner. */
#define DECOR_MAX       (port_one ? DECOR_FINE_QUADS : DECOR_QUADS)
#define decor_packets(f) (port_one ? (u32 *)(char_models + 2u * 0x8000u) : decor.tile + (f)->cols * (f)->rows)
#define DECOR_TILES_MAX 176u                /* of a stage, but for the finer pictures */
typedef char decor_room[2u + sizeof(Decor) / 4u - DECOR_TILES + DECOR_TILES_MAX + 2u * DECOR_QUADS * 10u <= 1536u ? 1 : -1];
#define DECOR_RANKS     ((Decor *)char_models)
#define DECOR_RANKS_PACKETS ((u32 *)(char_models + 0x8000u))

s32 decor_ready;
u8 decor_top[4];                            /* top of the head of the block */
u32 decor_quads;                            /* of the last frame */
s32 decor_foot, decor_head;                 /* line << 16 of the highest point of its foot, of the lowest one of its top */
#define DECOR_HOLE (-0x7FFFFFFF)            /* decor_foot: a column may be missing */

extern s32 ot_active_buffer, D_80340090[], D_802439E4[];
extern u16 stage_id;
extern u8 stage_camera[], animc_scenery;    /* anims_curves.c */
extern u8 floor_ogre;                       /* flat_floor.c */
extern u8 char_models[];
extern const s16 sin_table[];
void mat_world_origin_set(s32 x, s32 y, s32 z);

/* What the drawing needs of the head of a block, and the words of the packets that never change: each one points at the
 * last. In both overlays. */
static inline __attribute__((always_inline)) void decor_head_read(Decor *d, const DecorHead *f, const u8 *page,
                                                                 u32 *packets, u32 quads)
{
    u32 i;

    d->cols = f->cols;
    d->rows = f->rows;
    for (i = 0; i < DECOR_LEVELS; i++)
        d->y[i] = f->y[i] << 16;
    for (i = 0; i < 4; i++)
        d->v[i] = f->height[i] << 8;
    for (i = 0; i < 4; i++)
        decor_top[i] = f->top[i];
    for (i = 0; i < DECOR_COLS; i++) {
        d->at[i][0] = (u16)f->at[i][0];
        d->at[i][1] = (u16)f->at[i][1];
    }
    for (i = 0; i < DECOR_TILES; i++) {
        u32 t = f->tile[i], c = f->clut[i];

        d->tile[i] = (((f->clut_y + (c >> 2)) << 6) | (24 + (c & 3))) << 16 | (t & 0xFF) << 8 | (t & 0x700) >> 3 |
                     page[t >> 11 & 7];
    }
    for (i = 0; i < quads; i++) {
        u32 *q = packets + i * 10u;

        q[0] = 9u << 24 | ((u32)(q - 10) & 0xFFFFFF);
        /* textured quad, colours of the texture as they are, or darker */
        q[1] = decor_top[3] ? 0x2C000000u | decor_top[3] * 0x10101u : 0x2D808080u;
    }
}

/* From floor_load(), video output blanked. buf: DECOR_BLOCK bytes, zero afterwards. */
OVL_MATCH void decor_load(s32 fd, u32 *buf)
{
    static RECT strip = {448, 0, 64, 480}, rest = {384, 256, 64, 64};
    static const u8 page[8] = {0x07, 0x17, 0x16, 0x18, 0x19, 0x1A, 0x1B};
    const DecorHead *f = (const DecorHead *)buf;
    u32 i, block = stage_id % 15u + (floor_ogre ? 15u : 0u);

    decor_ready = 0;
    if (!animc_scenery)
        return;                             /* the animations of these fighters have the room */
    pc_lseek(fd, port_one ? DECOR_FINE_AT + block * (DECOR_BLOCK + DECOR_FINE_MORE) : DECOR_AT + block * DECOR_BLOCK, 0);
    pc_read(fd, DECOR_BLOCK, buf);
    if (f->cols == 0)
        return;                             /* no scenery for this stage */
    decor_head_read(&decor, f, page, decor_packets(f), 2u * DECOR_MAX);
    LoadImage(&strip, buf + DECOR_STRIP_AT / 4);
    LoadImage(&rest, buf + DECOR_REST_AT / 4);
    DrawSync(0);
    if (port_one)
        for (i = 0; i < 2; i++) {
            RECT more = {512, 256, 256, 128};

            more.y += i << 7;
            pc_read(fd, DECOR_FINE_MORE / 2, buf);
            LoadImage(&more, buf);
            DrawSync(0);
        }
    for (i = 0; i < DECOR_BLOCK / 4; i++)
        buf[i] = 0;
    decor_ready = 1;
}

/* From ranks_scenery_load(), uploads as they are (vram_raw). The seven pages of the picture go to (896,0), the holes of
 * (512,40) and (576,40), (576,192) with the palettes, and (512,256) 256 x 256: src/port/menus_lists.h keeps clear of
 * them. The second page is cut between two lines of tiles. */
OVL_RANKS void decor_ranks_load(s32 fd, u32 *buf)
{
    static const u8 page[8] = {0x0E, 0x08, 0x09, 0x18, 0x19, 0x1A, 0x1B};
    const DecorHead *f = (const DecorHead *)buf;
    Decor *d = DECOR_RANKS;
    u32 i, cut;
    RECT r;

    decor_ready = 0;
    pc_lseek(fd, DECOR_FINE_AT + stage_id * (DECOR_BLOCK + DECOR_FINE_MORE), 0);
    pc_read(fd, DECOR_BLOCK, buf);
    if (f->cols == 0)
        return;
    decor_head_read(d, f, page, DECOR_RANKS_PACKETS, 2u * DECOR_RANKS_QUADS);
    cut = 4u * (f->height[1] + 1u);
    for (i = 0; i < DECOR_TILES; i++) {
        u32 t = f->tile[i], v = t & 0xFF, add = 0;

        t >>= 11;
        if (t == 1) {
            add = 40;
            if (v >= cut) {
                add -= cut;
                d->tile[i]++;               /* page 9 */
            }
        } else if (t == 2) {
            add = 192;
        }
        d->tile[i] += (((192u - 256u) << 6) + (576u - 384u) / 16u << 16) + (add << 8);
    }
    buf += DECOR_STRIP_AT / 4;              /* 32 words a line */
    r.x = 896;
    r.y = 0;
    r.w = 64;
    r.h = 256;
    LoadImage(&r, buf);
    r.x = 512;
    r.y = 40;
    r.h = cut;
    LoadImage(&r, buf + 256 * 32);
    r.x = 576;
    r.h = 224 - cut;
    LoadImage(&r, buf + (256 + cut) * 32);
    r.y = 192;
    r.h = 64;
    LoadImage(&r, buf + 480 * 32);
    DrawSync(0);
    r.x = 512;
    r.w = 256;
    r.h = 128;
    for (i = 256; i < 512; i += 128) {
        r.y = i;
        pc_read(fd, DECOR_FINE_MORE / 2, buf);
        LoadImage(&r, buf);
        DrawSync(0);
    }
    decor_ready = 1;
}

static const Decor *decor_now;              /* of this frame, with the width of the picture */
static s32 decor_width;
static u32 decor_mark;                      /* bit 31 of a page in the rankings: walk() leaves the quad alone */

/* The scratchpad is free here (flat_floor.c). */
/* Every frame: speed first. */
#define HOT __attribute__((optimize("O2")))

#define DECOR_SCR ((s32 (*)[DECOR_LEVELS])0x1F800000)

/* Projects the left edge of column k. Returns -1 left of the picture, 1 right of it or too close, else 0. */
static HOT s32 decor_edge(s32 k, s32 *xy)
{
    const Decor *h = decor_now;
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
    if (sz < 0x400) {
        decor_foot = DECOR_HOLE;
        return 1;
    }
    gte_nop();
    gte_rtpt();
    gte_swc2(GTE_SXY0, xy, 12);
    gte_swc2(GTE_SXY1, xy, 16);
    gte_swc2(GTE_SXY2, xy, 20);
    if (xy[0] > decor_head)                 /* x is in the same word: the line decides */
        decor_head = xy[0];
    if (xy[h->rows] < decor_foot)
        decor_foot = xy[h->rows];
    /* an edge is nearly upright on the screen: its two ends tell */
    x = (s16)xy[0];
    i = (s16)xy[h->rows];
    if ((x & i) < 0)
        return -1;
    return x >= decor_width && i >= decor_width;
}

static HOT u32 *decor_column(s32 k, const s32 *a, const s32 *b, u32 *q, const u32 *end)
{
    const Decor *h = decor_now;
    const u32 *t = h->tile + k * h->rows, *last = t + h->rows;
    const s32 *v = h->v;
    const u32 mark = decor_mark;
    s32 a0 = *a++, b0 = *b++;

    for (; t != last; t++, v++) {
        s32 a1 = *a++, b1 = *b++;
        u32 uv = *t, page = uv & 31;

        if ((a1 & b1) >= 0) {               /* else above the picture */
            if ((a0 >= 240 << 16 && b0 >= 240 << 16) || q == end)
                break;
            uv -= page;
            q[2] = a0;
            q[3] = uv;
            uv &= 0xFFFF;
            q[4] = b0;
            q[5] = (uv + 31) | page << 16 | mark;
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
    const s32 ranks = !port_display_is_368();
    const Decor *h = ranks ? DECOR_RANKS : &decor;
    const s32 *cam = (const s32 *)stage_camera;
    const u32 room = (ranks ? DECOR_RANKS_QUADS : DECOR_MAX) * 10u;
    u32 *start = (ranks ? DECOR_RANKS_PACKETS : decor_packets(&decor)) + ot_active_buffer * room, *q = start;
    u32 *ot = (u32 *)((u32 *)ot_current)[1] + DECOR_OT;
    u32 r0, r1, r2, r3, r4;
    s32 m[3][3], i, k, c, s, trx, n = h->cols, side;

    decor_now = h;
    decor_width = port_view_width();
    decor_mark = (u32)ranks << 31;
    decor_foot = 0x7FFFFFFF;
    decor_head = -0x7FFFFFFF;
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
        if (i > 0) {
            decor_foot = DECOR_HOLE;        /* the camera is out of the box, or against it */
            break;
        }
        if (side && i)
            break;                          /* already left of the picture */
        for (i = 0; i < n / 2; i++) {
            s32 out;

            if (side == 0) {
                s32 col = k;

                k = k + 1 < n ? k + 1 : 0;
                out = decor_edge(k, b);
                q = decor_column(col, a, b, q, start + room);
            } else {
                k = k ? k - 1 : n - 1;
                out = decor_edge(k, b);
                q = decor_column(k, b, a, q, start + room);
            }
            if (out)
                break;
            t = a;
            a = b;
            b = t;
        }
    }
    if (q == start + room)
        decor_foot = DECOR_HOLE;
    decor_quads = (u32)(q - start) / 10u;
    if (q == start)
        return;
    *start = 9u << 24 | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)(q - 10) & 0xFFFFFF);
}

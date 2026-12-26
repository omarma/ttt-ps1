/* Floor and backdrop, in place of the 3D stages of the arcade (decor.c draws the printed scenery):
 * - a flat full-screen sky TILE (height 0x100);
 * - a ground backdrop along the horizon, which comes from the rotation matrix of the GTE;
 * - in the matches, the textured floor of the stage (floor_tiles_draw): the grid of the arcade, as Tekken 3 does on
 *   PS1;
 * - in the other scenes, or without the file of the floors, a 12x12 flat-shaded checkerboard (POLY_F4).
 *
 * The textures lie in two parts of VRAM that nothing uses in 368-wide matches (installer/convert/floors.py). The
 * primitives live in their own double buffer (floor_packets, 2 x 3,584 bytes), so that they never collide with
 * stage_packets (used by Unknown's wolf on stage 14), and are linked into entry 14 of the ordering table of the
 * stage (D_8033FF90). */
#include "port.h"
#include "gte.h"
#include "ps1_asm.h"

extern s32 ot_active_buffer;
extern u8 D_8033FF90[];

#define FLOOR_N       12
#define FLOOR_TILE_SZ 700
#define FLOOR_ZMIN    0x100
#define FLOOR_OT_IDX  14
#define FLOOR_YMAX    240       /* height of the picture */
#define FLOOR_CLIP_Y  10        /* lines of the picture in the matches (vram.c) */
#define FLOOR_CLIP_H  228
#define FLOOR_COLS    15        /* most cells on a side of a stage floor */
#define FLOOR_HEAD    18        /* words before the tiles: sky, two modes, ground, fill below the ground */
/* 16 (sky) + 16 (fill) + 8 (tw) + 8 (dm) + 24 (ground) + 144 * 24 (checkerboard) = 3,528 bytes of 3,584 (896 words) */
#define FLOOR_BUF_WORDS 896

/* Code of a few passes a frame: size first. The checkerboard is only drawn outside the matches. */
#define FLOOR_SMALL __attribute__((optimize("Os")))

static u32 floor_packets[2][FLOOR_BUF_WORDS];

typedef struct {
    u32 tag;
    u8 r, g, b, code;
    s16 x0, y0, x1, y1, x2, y2, x3, y3;
} FloorF4;

typedef struct {
    u32 tag;
    u8 r, g, b, code;
    s16 x, y, w, h;
} FloorTile;

typedef struct {
    u32 tag;
    u32 mode;
} FloorMode;

static inline s32 floor_y_far(s32 xy)
{
    return (u32)(xy + (0x100 << 16)) >= 0x200u << 16;
}

static s32 floor_too_big(s32 a, s32 b, s32 c, s32 d, s32 max)
{
    s32 lo = a, hi = a;

    if (b < lo) lo = b;
    if (c < lo) lo = c;
    if (d < lo) lo = d;
    if (b > hi) hi = b;
    if (c > hi) hi = c;
    if (d > hi) hi = d;
    return hi - lo > max;
}

/* Projected row of the grid: room for the last RTPT packet of 16 vertices. */
#define FLOOR_ROW 18            /* from any first vertex on: 16 + 2 */

typedef struct {
    s32 xy[FLOOR_ROW];
    s32 z[FLOOR_ROW];
    u8 light[FLOOR_ROW + 2];
} FloorRow;

/* The stage pass leaves the scratchpad free: each routine that uses it fills it again before reading it. */
#define FLOOR_SCR ((FloorRow *)0x1F800000)

/* Projects n vertices of a row of the grid (y = 0), from number `at` of the row on. VZ is the same for the 3
 * vertices of every packet: loaded once. */
static void floor_row_project(FloorRow *r, s32 at, s32 x, s32 z, s32 size, s32 n)
{
    s32 *xy = r->xy + at;
    s32 *end = xy + n;

    gte_mtc2_3(z, GTE_VZ0, z, GTE_VZ1, z, GTE_VZ2);
    do {
        s32 x0 = x & 0xFFFF, x1 = (x + size) & 0xFFFF, x2 = (x + 2 * size) & 0xFFFF;
        gte_mtc2_3(x0, GTE_VXY0, x1, GTE_VXY1, x2, GTE_VXY2);
        x += 3 * size;
        xy += 3;
        gte_nop();
        gte_rtpt();
        gte_swc2(GTE_SXY0, xy, -12);
        gte_swc2(GTE_SXY1, xy, -8);
        gte_swc2(GTE_SXY2, xy, -4);
        gte_swc2(GTE_SZ1, xy, 60);      /* r->z: FLOOR_ROW words after r->xy */
        gte_swc2(GTE_SZ2, xy, 64);
        gte_swc2(GTE_SZ3, xy, 68);
    } while (xy < end);
}

typedef char floor_row_check[FLOOR_ROW == 18 ? 1 : -1];     /* 60 = 4 * FLOOR_ROW - 12 */

/* 1 if a vertex is so far outside that the GPU drops the tile: wider than 1023 or taller than 511. */
static inline __attribute__((always_inline)) s32 floor_tile_big(s32 a, s32 b, s32 c, s32 d)
{
    s32 ax = (s16)a, bx = (s16)b, cx = (s16)c, dx = (s16)d;

    if ((u32)(ax + 0x200) > 0x3FF || (u32)(bx + 0x200) > 0x3FF || (u32)(cx + 0x200) > 0x3FF ||
        (u32)(dx + 0x200) > 0x3FF || floor_y_far(a) || floor_y_far(b) || floor_y_far(c) || floor_y_far(d))
        return floor_too_big(ax, bx, cx, dx, 1023) || floor_too_big(a >> 16, b >> 16, c >> 16, d >> 16, 511);
    return 0;
}

/* 1 if the tile cannot be seen, or if the GPU would drop it. */
static FLOOR_SMALL __attribute__((noinline)) s32 floor_tile_out(s32 a, s32 b, s32 c, s32 d, s32 xmax)
{
    s32 ax = (s16)a, bx = (s16)b, cx = (s16)c, dx = (s16)d;

    /* The four vertices above the picture (sign of y), below it, or on one side of it */
    if ((a & b & c & d) < 0)
        return 1;
    if (a >= FLOOR_YMAX << 16 && b >= FLOOR_YMAX << 16 && c >= FLOOR_YMAX << 16 && d >= FLOOR_YMAX << 16)
        return 1;
    if ((ax & bx & cx & dx) < 0 || (ax >= xmax && bx >= xmax && cx >= xmax && dx >= xmax))
        return 1;
    return floor_tile_big(a, b, c, d);
}

/* --- Textured floor of the stage. Block of the file (installer/convert/floors.py): this head, the palettes, the two
 * images. */
#define FLOOR_BLOCK     0x6000u
#define FLOOR_CLUTS_AT  0x400u
#define FLOOR_STRIP_AT  0x800u
#define FLOOR_HALVES_AT 0x4000u

static struct {
    u8 cell[225];               /* kind of each cell, 15 a row */
    u8 cols, rows, lamp;        /* lamp: 0 fog by depth, 2 a light between the fighters */
    s16 size;                   /* side of a cell */
    u16 kinds;
    u8 far[3];                  /* colour of the backdrop */
    u8 pulse;                   /* 1: another palette each frame, in the order kept after 24 kinds (stage 14) */
    u8 light[256];
    u32 kind[40][3];            /* clut | uv0, page | uv1, uv3 | uv2 */
} floor_head;
static s32 floor_ready;
#define FLOOR_CUT_MAX   26
#define FLOOR_CUT_MIN   12
s32 floor_cut = FLOOR_CUT_MAX;  /* depth drawn beyond the fighters, in quarters of a cell: less when the view is wide */
u32 floor_tiles, floor_dropped; /* tiles of the last frame; frames started again */

extern u16 stage_id;
extern u8 world_matrix[], stage_camera[], D_802E0794[];
extern s16 sin_table[];
void mat_world_origin_set(s32 x, s32 y, s32 z);
s32 SquareRoot0(s32 a);
void decor_load(s32 fd, u32 *buf);      /* decor.c */
void decor_draw(void);
s32 fighter_char_in_use_test(s32 character);
extern s32 decor_ready;
extern u8 decor_top[], animc_scenery;    /* anims_curves.c */

u8 floor_ogre;                          /* True Ogre is in a team: the arcade darkens the stage */
static u8 floor_black;                  /* the floor fades out into a black backdrop */

/* When a match goes 368 wide, video output blanked (vram.c). buf: FLOOR_BLOCK bytes, zero afterwards. */
OVL_MATCH void OVL_ENTRY(floor_load)(u32 *buf)
{
    static RECT cluts = {368, 448, 16, 32}, strip = {368, 0, 16, 448}, halves = {784, 224, 112, 32};
    static s32 fd;                  /* + 1: 0 = not opened yet */
    u32 i;
    s32 dark;

    floor_ready = 0;
    if (fd == 0)
        fd = pc_open("ttt-floors.bin", 0) + 1;
    if (fd <= 0)
        return;
    floor_ogre = fighter_char_in_use_test(0x14) != 0;
    dark = floor_ogre | !animc_scenery;             /* no room for the scenery: the same darkness hides it */
    cd_pack(CD_PACK_STAGES + stage_id % 15u);
    decor_load(fd - 1, buf);
    pc_lseek(fd - 1, stage_id % 15u * FLOOR_BLOCK, 0);
    pc_read(fd - 1, FLOOR_BLOCK, buf);
    for (i = 0; i < sizeof floor_head / 4; i++)
        ((u32 *)&floor_head)[i] = buf[i];
    floor_black = floor_head.pulse | dark;    /* stage 14 has nothing around the floor */
    if (dark) {
        floor_head.far[0] = floor_head.far[1] = floor_head.far[2] = 0;
        if (floor_head.lamp == 0) {     /* light between the fighters, as in floors.py */
            floor_head.lamp = 2;
            for (i = 0; i < 256; i++) {
                u32 l = 0x7A120000u / ((i << 20) + (1u << 19));

                floor_head.light[i] = l < 0xC0 ? l : 0xC0;
            }
        }
    }
    LoadImage(&cluts, buf + FLOOR_CLUTS_AT / 4);
    LoadImage(&strip, buf + FLOOR_STRIP_AT / 4);
    LoadImage(&halves, buf + FLOOR_HALVES_AT / 4);
    DrawSync(0);
    for (i = 0; i < FLOOR_BLOCK / 4; i++)
        buf[i] = 0;
    floor_ready = 1;
}

/* Lights n vertices of a row, the first one at (x, z) from the middle of the fighters; depth of that middle. */
static void floor_row_light(const s32 *sz, u8 *out, s32 x, s32 z, s32 depth, s32 n)
{
    s32 k, size = floor_head.size;
    u8 *end = out + n;

    if (floor_head.lamp == 0) {
        do {
            k = *sz++ - depth;
            if (k < size)
                k = size;
            k = (k * 0x1A36) >> 18;
            *out++ = floor_head.light[k < 255 ? k : 255];
        } while (out != end);
    } else {
        z *= z;
        do {
            k = (x * x + z) >> 20;
            *out++ = floor_head.light[k < 255 ? k : 255];
            x += size;
        } while (out != end);
    }
}

/* Cells first..last of each row between the planes of the view: near, far (depth `cut`), left, right and bottom. Along
 * the grid the distance to a plane is a * column + b * row + c, so that a row needs one division a plane. */
static void floor_ranges(s8 *first, s8 *last, s32 x0, s32 z0, s32 size, s32 cols, s32 rows, s32 cut)
{
    u32 r1, r13, r22, r31, r33, h;
    s32 trx, try, trz, ofx, ofy, v[3][3], i, j;
    s32 (*p)[3] = (s32 (*)[3])0x1F800000;       /* the rows of vertices take its place afterwards */

    gte_cfc2(r1, GTE_R11R12);
    gte_cfc2(r13, GTE_R13R21);
    gte_cfc2(r22, GTE_R22R23);
    gte_cfc2(r31, GTE_R31R32);
    gte_cfc2(r33, GTE_R33);
    gte_cfc2(trx, GTE_TRX);
    gte_cfc2(try, GTE_TRY);
    gte_cfc2(trz, GTE_TRZ);
    gte_cfc2(ofx, GTE_OFX);
    gte_cfc2(ofy, GTE_OFY);
    gte_cfc2(h, GTE_H);
    ofx >>= 16;
    ofy >>= 16;
    v[0][0] = (s16)r1;
    v[0][1] = (s16)r13;
    v[0][2] = trx;
    v[1][0] = (s32)r13 >> 16;
    v[1][1] = (s32)r22 >> 16;
    v[1][2] = try;
    v[2][0] = (s16)r31;
    v[2][1] = (s16)r33;
    v[2][2] = trz;
    for (i = 0; i < 3; i++) {
        v[i][2] += (v[i][0] * x0 + v[i][1] * z0) >> 12;
        v[i][0] = (v[i][0] * size) >> 12;
        v[i][1] = (v[i][1] * size) >> 12;
    }
    for (i = 0; i < 3; i++) {
        p[0][i] = v[2][i];
        p[1][i] = -v[2][i];
        p[2][i] = ofx * v[2][i] + (s32)h * v[0][i];
        p[3][i] = (368 - ofx) * v[2][i] - (s32)h * v[0][i];
        p[4][i] = (FLOOR_CLIP_Y + FLOOR_CLIP_H - ofy) * v[2][i] - (s32)h * v[1][i];
    }
    p[0][2] -= FLOOR_ZMIN + 32;
    p[1][2] += cut;
    for (i = 0; i < 5; i++) {       /* the best corner of a cell must pass, all of them for the near plane */
        for (j = 0; j < 2; j++)
            if ((p[i][j] < 0) == (i == 0))
                p[i][2] += p[i][j];
    }
    for (j = 0; j < rows; j++) {
        s32 lo = 0, hi = cols - 1, *q;

        for (q = p[0]; q != p[5]; q += 3) {
            s32 a = q[0], d = q[2];

            q[2] = d + q[1];
            if (a == 0)
                a = 1;
            if (a > 0) {                /* a division costs several products: only when the plane cuts the range */
                if (d < 0 && -d > lo * a)
                    lo = (a - 1 - d) / a;
            } else if (d < 0) {
                hi = -1;
            } else if (hi >= 0 && d < -a * hi) {
                hi = d / -a;
            }
        }
        if (hi < lo) {
            lo = FLOOR_COLS;        /* empty: the unions below ignore it */
            hi = -1;
        }
        first[j] = lo;
        last[j] = hi;
    }
}

/* The tiles of one row, columns first..last, between two lines of vertices. Each packet points at the one before it:
 * the first is linked by the caller. Returns the end of the packets, or 0 if there is no room left. */
static u32 *floor_row_tiles(u32 *q, const FloorRow *r0, const FloorRow *r1, const u8 *cell, s32 first, s32 last,
                            s32 col, u32 pal)
{
    const u32 *end = floor_packets[ot_active_buffer] + FLOOR_BUF_WORDS - 13;
    s32 i, cols = floor_head.cols;

    for (i = first; i <= last; i++) {
        const u32 *k = floor_head.kind[cell[col]];
        s32 a = r0->xy[i], b = r0->xy[i + 1], c = r1->xy[i], d = r1->xy[i + 1];

        if (++col == cols)
            col = 0;
        if (floor_tile_big(a, b, c, d))
            continue;
        if (q > end)
            return 0;
        q[0] = 12u << 24 | ((u32)(q - 13) & 0xFFFFFF);
        q[1] = 0x3C000000u | r0->light[i] * 0x10101u;
        q[2] = a;
        q[3] = k[0] + pal;
        q[4] = r0->light[i + 1] * 0x10101u;
        q[5] = b;
        q[6] = k[1];
        q[7] = r1->light[i] * 0x10101u;
        q[8] = c;
        q[9] = k[2];
        q[10] = r1->light[i + 1] * 0x10101u;
        q[11] = d;
        q[12] = k[2] >> 16;
        q += 13;
    }
    return q;
}

/* Called in place of ground_render (effects/8011D454.c) with the middle of the fighters: same grid, same place, same
 * light. The matrices of the camera are set; the packets follow those of flat_floor_draw. */
void floor_tiles_draw(s32 *pos)
{
    s32 size = floor_head.size, cols = floor_head.cols, rows = floor_head.rows;
    s32 mx = pos[0], mz = pos[2], x, z, ix, iz, col0, row0, row, i, j, x0, z0, depth;
    u32 pal = 0;
    static u8 beat;
    s8 first[FLOOR_COLS + 1], last[FLOOR_COLS + 1];
    s32 *cam = (s32 *)stage_camera;
    u32 *q, *start = floor_packets[ot_active_buffer] + FLOOR_HEAD;
    u32 *ot = (u32 *)((u32 *)ot_current)[1] + 0xFF4 / 4;

    if (!floor_ready || !port_display_is_368())
        return;
    /* the grid moves forward along the view, more so when the camera looks down */
    x = sin_table[cam[0] & 0xFFF];
    x = size + size * ((x < 0 ? -x : x) << 2) / 4096;
    i = *(s32 *)D_802E0794 & 0xFFF;
    z = mz + sin_table[i + 0x400] * x / 4096 + (size >> 1);
    x = mx - sin_table[i] * x / 4096 + (size >> 1);
    ix = x / size - (x < 0);
    iz = z / size - (z < 0);
    col0 = ix % cols;
    if (col0 < 0)
        col0 += cols;
    row0 = iz % rows;
    if (row0 < 0)
        row0 += rows;
    row0 = rows - 1 - row0;
    x = ix * size;
    z = iz * size;
    mat_world_origin_set(x, 0, z);
    x0 = -((cols + 1) >> 1) * size;
    if (floor_head.pulse)
        pal = (u32)((u8 *)floor_head.kind[24])[beat++ & 63] << 22;
    depth = SquareRoot0((cam[5] - mx) * (cam[5] - mx) + (cam[7] - mz) * (cam[7] - mz));

again:
    q = start;
    z0 = -((rows + 1) >> 1) * size;
    floor_ranges(first, last, x0, z0, size, cols, rows, depth + floor_cut * size / 4);
    first[rows] = FLOOR_COLS;
    last[rows] = -1;

    /* Vertices of a line of the grid: those of the cells on either side. */
    for (j = 0, row = row0; j <= rows; j++, z0 += size) {
        FloorRow *r1 = &FLOOR_SCR[j & 1];
        s32 lo = first[j], hi = last[j];

        if (j > 0) {
            if (first[j - 1] < lo)
                lo = first[j - 1];
            if (last[j - 1] > hi)
                hi = last[j - 1];
        }
        if (lo <= hi) {
            floor_row_project(r1, lo, x0 + lo * size, z0, size, hi + 2 - lo);
            floor_row_light(r1->z + lo, r1->light + lo, x + x0 + lo * size - mx, z + z0 - mz, depth, hi + 2 - lo);
        }
        if (j == 0)
            continue;
        i = first[j - 1];
        q = floor_row_tiles(q, &FLOOR_SCR[(j & 1) ^ 1], r1, floor_head.cell + row * 15, i, last[j - 1],
                            (col0 + i) % cols, pal);
        if (q == 0) {                   /* the view has just widened: start again with less depth */
            floor_dropped++;
            floor_cut -= 3;
            goto again;
        }
        if (--row < 0)
            row = rows - 1;
    }
    if (q == start)
        return;
    *start = (*start & 0xFF000000) | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)(q - 13) & 0xFFFFFF);
    floor_tiles = (q - start) / 13;
    /* Room for 67 tiles: the far edge comes closer before it runs out, one step a frame, then goes back. */
    if (floor_tiles > 61) {
        if (floor_cut > FLOOR_CUT_MIN)
            floor_cut--;
    } else if (floor_tiles < 54 && floor_cut < FLOOR_CUT_MAX) {
        floor_cut++;
    }
}

FLOOR_SMALL void flat_floor_draw(void)
{
    FloorTile *sky = (FloorTile *)floor_packets[ot_active_buffer];
    FloorMode *tw = (FloorMode *)(sky + 1);
    FloorMode *dm = tw + 1;
    FloorF4 *ground = (FloorF4 *)(dm + 1);
    FloorTile *fill = (FloorTile *)(ground + 1);
    FloorF4 *p = (FloorF4 *)(fill + 1);
    u32 r12, r22, r32, ofx, ofy, hh;
    s32 yl, yr, den, num;
    void *ot = (u32 *)D_8033FF90 + ot_active_buffer * 16 + FLOOR_OT_IDX;
    u32 *ot_bg = (u32 *)((u32 *)ot_current)[1] + 0xFFC / 4;
    s32 i, j, textured = floor_ready && port_display_is_368();

    /* Full-screen sky backdrop (0x100 fits 9-bit GPU height and covers 240 scanlines) */
    sky->tag = 3u << 24;
    sky->r = 0x20;
    sky->g = 0x28;
    sky->b = 0x38;
    sky->code = 0x60;
    sky->x = 0;
    sky->y = 0;
    sky->w = port_display_is_368() ? 368 : 512;
    sky->h = 0x100;
    if (port_display_is_368()) {
        /* Fast fill of the GPU, several times cheaper than a tile: absolute VRAM position, no clipping, 16-pixel steps.
         * The buffers are swapped before the frame is sent: it is drawn in the other one (D_802434D8). */
        sky->code = 2;
        sky->y = (ot_active_buffer ^ 1) * 240 + FLOOR_CLIP_Y;
        sky->h = FLOOR_CLIP_H;
    }

    if (textured && decor_ready) {
        /* The floor and the wall cover the picture: two fills, no horizon, in case the camera sees past them. The
         * one of the top grows as the camera looks up. */
        gte_cfc2(r32, GTE_R31R32);
        i = 48 - (((s32)r32 >> 16) * 415 >> 12);
        if (i > 16) {
            *fill = *sky;
            fill->r = decor_top[0];
            fill->g = decor_top[1];
            fill->b = decor_top[2];
            fill->h = i < FLOOR_CLIP_H ? i : FLOOR_CLIP_H;
            AddPrim(ot_bg, fill);
        }
        sky->r = floor_head.far[0];
        sky->g = floor_head.far[1];
        sky->b = floor_head.far[2];
        AddPrim(ot_bg, sky);
        tw->tag = 2u << 24;
        tw->mode = 0xE2000000u;
        dm->tag = 0xE1000600u;              /* second word of the same packet */
        AddPrim(ot_bg, tw);
        decor_draw();
        return;
    }

    if (textured && floor_black) {
        sky->r = floor_head.far[0];
        sky->g = floor_head.far[1];
        sky->b = floor_head.far[2];
        AddPrim(ot_bg, sky);
        tw->tag = 2u << 24;
        tw->mode = 0xE2000000u;
        dm->tag = 0xE1000600u;              /* second word of the same packet */
        AddPrim(ot_bg, tw);
        return;
    }

    /* Horizon line from the 2nd column of the GTE rotation matrix: y = OFY - (H*R32 + R12*(x - OFX)) / R22 */
    gte_cfc2(r12, GTE_R11R12);
    gte_cfc2(r22, GTE_R22R23);
    gte_cfc2(r32, GTE_R31R32);
    gte_cfc2(ofx, GTE_OFX);
    gte_cfc2(ofy, GTE_OFY);
    gte_cfc2(hh, GTE_H);
    r12 = (u32)(s16)(r12 >> 16);
    r22 = (u32)(s16)r22;
    r32 = (u32)(s16)(r32 >> 16);
    ofx = (u32)((s32)ofx >> 16);
    ofy = (u32)((s32)ofy >> 16);
    den = (s32)r22;
    {
        s32 xr = port_display_is_368() ? 432 : 576;
        if (den > -64 && den < 64) {
            yl = yr = (s32)ofy;
        } else {
            num = (s32)hh * (s32)r32 + (s32)r12 * (-64 - (s32)ofx);
            yl = (s32)ofy - num / den;
            num = (s32)hh * (s32)r32 + (s32)r12 * (xr - (s32)ofx);
            yr = (s32)ofy - num / den;
        }
        if (yl < -100) yl = -100;
        if (yl > 300)  yl = 300;
        if (yr < -100) yr = -100;
        if (yr > 300)  yr = 300;

        ground->tag = 5u << 24;
        ground->r = textured ? floor_head.far[0] : 0x50;
        ground->g = textured ? floor_head.far[1] : 0x58;
        ground->b = textured ? floor_head.far[2] : 0x68;
        ground->code = 0x28;
        ground->x0 = -64; ground->y0 = (s16)yl;
        ground->x1 = (s16)xr; ground->y1 = (s16)yr;
        ground->x2 = -64; ground->y2 = 300;
        ground->x3 = (s16)xr; ground->y3 = 300;
    }

    /* Below the lower end of the horizon, a fast fill too: the quad keeps the slanted part. */
    i = yl > yr ? yl : yr;
    if (i < FLOOR_CLIP_Y)
        i = FLOOR_CLIP_Y;
    if (port_display_is_368() && i < FLOOR_CLIP_Y + FLOOR_CLIP_H) {
        *fill = *sky;
        fill->r = ground->r;
        fill->g = ground->g;
        fill->b = ground->b;
        fill->y = (ot_active_buffer ^ 1) * 240 + i;
        fill->h = FLOOR_CLIP_Y + FLOOR_CLIP_H - i;
        ground->y2 = ground->y3 = i;
        AddPrim(ot_bg, fill);
    }
    AddPrim(ot_bg, ground);
    AddPrim(ot_bg, sky);

    /* Reset texture window and draw mode */
    tw->tag = 1u << 24;
    tw->mode = 0xE2000000u;
    AddPrim(ot_bg, tw);
    dm->tag = 1u << 24;
    dm->mode = 0xE1000600u;
    AddPrim(ot_bg, dm);
    if (textured)
        return;                         /* floor_tiles_draw draws the tiles */

    /* Project the (FLOOR_N + 1) x (FLOOR_N + 1) grid with the GTE, one row ahead of the tiles, and link the tiles
     * that may be seen. The packets are chained here, then the entry of the OT receives the last one. */
    {
        u32 *q = (u32 *)p;
        u32 next = *(u32 *)ot & 0xFFFFFF;
        u32 shade = 0x28685850, other = 0x28706058;
        s32 xmax = port_display_is_368() ? 368 : 512;

        floor_row_project(&FLOOR_SCR[0], 0, -FLOOR_N / 2 * FLOOR_TILE_SZ, -FLOOR_N / 2 * FLOOR_TILE_SZ, FLOOR_TILE_SZ,
            FLOOR_N + 1);
        for (j = 0; j < FLOOR_N; j++) {
            FloorRow *r0 = &FLOOR_SCR[j & 1], *r1 = &FLOOR_SCR[(j & 1) ^ 1];
            s32 *t0 = r0->xy, *t1 = r1->xy;
            s32 a, c, za, zc;

            floor_row_project(r1, 0, -FLOOR_N / 2 * FLOOR_TILE_SZ, (j + 1 - FLOOR_N / 2) * FLOOR_TILE_SZ, FLOOR_TILE_SZ,
                FLOOR_N + 1);
            a = t0[0];
            c = t1[0];
            za = t0[FLOOR_ROW];
            zc = t1[FLOOR_ROW];
            for (i = 0; i < FLOOR_N; i++) {
                s32 b = *++t0, d = *++t1;
                s32 zb = t0[FLOOR_ROW], zd = t1[FLOOR_ROW];
                s32 a0 = a, c0 = c, za0 = za, zc0 = zc;
                u32 col = shade;

                a = b;
                c = d;
                za = zb;
                zc = zd;
                shade = other;
                other = col;
                if (za0 < FLOOR_ZMIN || zb < FLOOR_ZMIN || zc0 < FLOOR_ZMIN || zd < FLOOR_ZMIN)
                    continue;
                if (floor_tile_out(a0, b, c0, d, xmax))
                    continue;
                q[0] = 5u << 24 | next;
                q[1] = col;
                q[2] = a0;
                q[3] = b;
                q[4] = c0;
                q[5] = d;
                next = (u32)q & 0xFFFFFF;
                q += 6;
            }
            /* The checkerboard shifts by one tile on the next row */
            {
                u32 col = shade;
                shade = other;
                other = col;
            }
        }
        *(u32 *)ot = (*(u32 *)ot & 0xFF000000) | next;
    }
}

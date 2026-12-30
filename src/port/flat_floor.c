/* Floor and backdrop, in place of the 3D stages of the arcade (decor.c draws the printed scenery):
 * - a flat full-screen sky TILE (height 0x100);
 * - a ground backdrop along the horizon, which comes from the rotation matrix of the GTE;
 * - in the matches and behind the rankings, the textured floor of the stage (floor_tiles_draw): the grid of the arcade
 *   with larger cells, 1,800 a side as in Tekken 3 on PS1, so that fewer of them reach the wall. If they do not, a plain
 *   floor of the same colour (floor_far_draw);
 * - in the other scenes, or without the file of the floors, a 12x12 flat-shaded checkerboard (POLY_F4).
 *
 * The textures lie in two parts of VRAM that nothing uses in 368-wide matches (installer/convert/floors.py); the first
 * one goes elsewhere in the rankings (ranks_scenery_load). The
 * primitives live in their own double buffer (floor_packets, 2 x 3,856 bytes), so that they never collide with
 * stage_packets (used by Unknown's wolf on stage 14), and are linked into entry 14 of the ordering table of the
 * stage (D_8033FF90). */
#include "port.h"
#include "gte.h"
#include "ps1_asm.h"

extern s32 ot_active_buffer;
extern u8 lists_set;                    /* frame_queue.c */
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
/* The checkerboard needs 16 (sky) + 16 (fill) + 8 (tw) + 8 (dm) + 24 (ground) + 144 * 24 = 3,528 bytes. The matches need
 * more when the fighters are far apart: 70 tiles, and the plain floor. */
#define FLOOR_BUF_WORDS (FLOOR_HEAD + 70 * 13 + FLOOR_FAR_WORDS)

/* Code of a few passes a frame: size first. The checkerboard is only drawn outside the matches. */
#define FLOOR_SMALL __attribute__((optimize("Os")))

#define FLOOR_FAR_WORDS (4 * 9)       /* the plain floor beyond the tiles, at most */

static u32 floor_packets[3][FLOOR_BUF_WORDS];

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
    return floor_too_big(ax, bx, cx, dx, 1023) || floor_too_big(a >> 16, b >> 16, c >> 16, d >> 16, 511);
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
    u8 mean[3];                 /* mean colour of the tiles */
    u8 pulse;                   /* 1: another palette each frame, in the order kept after 24 kinds (stage 14) */
    u8 light[256];
    u32 kind[40][3];            /* clut | uv0, page | uv1, uv3 | uv2 */
} floor_head;
static s32 floor_ready, floor_fd;       /* number of the open file + 1 */
#define FLOOR_CUT_MAX   26
s32 floor_cut = FLOOR_CUT_MAX;  /* depth drawn beyond the fighters, in quarters of a cell: up to the wall if it fits */
static u32 *floor_last;         /* packet that the next one points at */
static struct {
    s32 f, y0, z0, yb, zb;      /* line where the plain floor starts: distance, height, depth; one near the horizon */
    s32 side, depth;            /* camera: to the right of the middle of the fighters, and how far behind */
    s32 top;                    /* line of the foot of the wall, or near the horizon */
    u32 *q, *start;             /* end of the tiles, first one, which is drawn last; 0: none in this frame */
} floor_far;
u32 floor_tiles, floor_dropped; /* tiles of the last frame; frames started again */

extern u16 stage_id;
extern u8 world_matrix[], stage_camera[], D_802E0794[];
extern s16 sin_table[];
void mat_world_origin_set(s32 x, s32 y, s32 z);
s32 SquareRoot0(s32 a);
void decor_load(s32 fd, u32 *buf);      /* decor.c */
void decor_ranks_load(s32 fd, u32 *buf);
void decor_draw(void);
s32 fighter_char_in_use_test(s32 character);
extern s32 decor_ready, decor_foot, decor_head;
extern u8 decor_top[], animc_scenery;    /* anims_curves.c */

u8 floor_ogre;                          /* True Ogre is in a team: the arcade darkens the stage */
static u8 floor_black;                  /* the floor fades out into a black backdrop */

static const char floor_file[] = "ttt-floors.bin";

/* When a match goes 368 wide, video output blanked (vram.c). buf: FLOOR_BLOCK bytes, zero afterwards. */
OVL_MATCH void OVL_ENTRY(floor_load)(u32 *buf)
{
    static RECT cluts = {368, 448, 16, 32}, strip = {368, 0, 16, 448}, halves = {784, 224, 112, 32};
    u32 i;
    s32 dark;

    floor_ready = 0;
    if (floor_fd == 0)
        floor_fd = pc_open(floor_file, 0) + 1;
    if (floor_fd <= 0)
        return;
    floor_ogre = fighter_char_in_use_test(0x14) != 0;
    dark = floor_ogre | !animc_scenery;             /* no room for the scenery: the same darkness hides it */
    cd_pack((port_one ? CD_PACK_FINE : CD_PACK_STAGES) + stage_id % 15u);
    decor_load(floor_fd - 1, buf);
    pc_lseek(floor_fd - 1, stage_id % 15u * FLOOR_BLOCK, 0);
    pc_read(floor_fd - 1, FLOOR_BLOCK, buf);
    for (i = 0; i < sizeof floor_head / 4; i++)
        ((u32 *)&floor_head)[i] = buf[i];
    floor_black = floor_head.pulse | dark;    /* stage 14 has nothing around the floor */
    if (dark) {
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

/* The scenery of stage_id (0 to 13) behind the rankings, once their images are in: that screen is 512 wide, so that the
 * strip of the floor, 64 texels wide, goes to (960,0) in four piles of blocks of 64 lines, the palettes after the last
 * block; the tiles of half height stay in place. No fighter is loaded: no True Ogre, and all the room of the scenery. */
OVL_RANKS void ranks_scenery_load(void)
{
    static RECT cluts = {1008, 64, 16, 32}, halves = {784, 224, 112, 32};
    u32 *buf = (u32 *)port_scratch_hi(), i, j;
    RECT r;

    floor_ready = floor_ogre = 0;
    if (floor_fd == 0)
        floor_fd = pc_open(floor_file, 0) + 1;
    if (floor_fd <= 0)
        return;
    vram_raw = 1;
    cd_pack(CD_PACK_FINE + stage_id);
    decor_ranks_load(floor_fd - 1, buf);
    pc_lseek(floor_fd - 1, stage_id * FLOOR_BLOCK, 0);
    pc_read(floor_fd - 1, FLOOR_BLOCK, buf);
    for (i = 0; i < sizeof floor_head / 4; i++)
        ((u32 *)&floor_head)[i] = buf[i];
    floor_black = 0;
    for (i = 0; i < 40; i++) {
        u32 *k = floor_head.kind[i], page = k[1] >> 16, line = (page & 16) << 4;

        k[0] += (((64u - 448u) << 6) + (1008u - 368u) / 16u) << 16;
        if ((page & 15) == 5) {             /* strip: four coordinates, the third and the fourth in one word */
            u32 uv[4] = {k[0] & 0xFFFF, k[1] & 0xFFFF, k[2] & 0xFFFF, k[2] >> 16};

            for (j = 0; j < 4; j++) {
                u32 y = line + (uv[j] >> 8), b = y >> 6;

                uv[j] = ((b >> 2) << 6 | (y & 63)) << 8 | (b & 3) << 6 | (uv[j] & 63);
            }
            k[0] = (k[0] & 0xFFFF0000u) | uv[0];
            k[1] = 15u << 16 | uv[1];
            k[2] = uv[3] << 16 | uv[2];
        }
        k[1] |= 0x80000000u;                /* walk() leaves it alone */
    }
    r.w = 16;
    r.h = 64;
    for (i = 0; i < 7; i++) {
        r.x = 960 + (i & 3) * 16;
        r.y = (i >> 2) << 6;
        LoadImage(&r, buf + FLOOR_STRIP_AT / 4 + i * (64 * 8));
    }
    LoadImage(&cluts, buf + FLOOR_CLUTS_AT / 4);
    LoadImage(&halves, buf + FLOOR_HALVES_AT / 4);
    DrawSync(0);
    vram_raw = 0;
    floor_ready = 1;
}

/* The textured floor and the scenery are in VRAM, and it is their screen. */
static s32 floor_textured(void)
{
    return floor_ready && (port_display_is_368() || D_8024356A == 7);
}

/* Lights n vertices of a row, the first one at (x, z) from the middle of the fighters; depth of that middle. */
static void floor_row_light(const s32 *sz, u8 *out, s32 x, s32 z, s32 depth, s32 n)
{
    s32 k;
    u8 *end = out + n;

    if (floor_head.lamp == 0) {
        do {
            k = *sz++ - depth;
            if (k < 0)
                k = 0;
            k = (k * 0x1A36) >> 18;
            *out++ = floor_head.light[k < 255 ? k : 255];
        } while (out != end);
    } else {
        z *= z;
        do {
            k = (x * x + z) >> 20;
            *out++ = floor_head.light[k < 255 ? k : 255];
            x += floor_head.size;
        } while (out != end);
    }
}

/* Cells first..last of each row between the planes of the view: near, far (depth `cut`), left, right and bottom. Along
 * the grid the distance to a plane is a * column + b * row + c, so that a row needs one division a plane. */
static void floor_ranges(s8 *first, s8 *last, s32 x0, s32 z0, s32 size, s32 cols, s32 rows, s32 cut)
{
    u32 r1, r13, r22, r31, r33, h;
    s32 trx, try, trz, ofx, ofy, v[3][3], i, j, w = port_view_width();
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
        p[3][i] = (w - ofx) * v[2][i] - (s32)h * v[0][i];
        p[4][i] = (FLOOR_CLIP_Y + FLOOR_CLIP_H - ofy) * v[2][i] - (s32)h * v[1][i];
    }
    p[0][2] -= FLOOR_ZMIN + 32;
    p[1][2] += cut;
    for (i = 0; i < 5; i++) {       /* the best corner of a cell must pass; for the near plane its middle, so that */
        for (j = 0; j < 2; j++)     /* floor_tile_split has a quarter to draw */
            if (i == 0)
                p[i][2] += p[i][j] >> 1;
            else if (p[i][j] >= 0)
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
                if (d < 0 && -d > lo * a) {
                    lo = (a - 1 - d) / a;
                    if (lo > cols)      /* empty; not more, or lo * a overflows with the next planes */
                        lo = cols;
                }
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

/* A tile that the GPU would drop, close to the camera or partly behind it: four quarters, 13 words each. The GPU drops
 * those that are still too big: a corner behind the camera goes to line 1023. (x, z): its first corner. l: lights of the
 * corners, a byte each. */
static FLOOR_SMALL __attribute__((noinline)) void floor_tile_split(u32 *q, s32 x, s32 z, const u32 *k, u32 pal, u32 l,
                                                                   u32 link)
{
    FloorRow *r = FLOOR_SCR + 2;
    u32 *points = (u32 *)(r + 1), *p = points, w[4];        /* three rows of three: colour, xy, uv */
    s32 half = floor_head.size >> 1, i, c;

    w[0] = k[0];
    w[1] = k[1];
    w[2] = k[2];
    w[3] = k[2] >> 16;
    for (i = 0; i < 4; i++) {           /* u, v and light of a corner, 10 bits each: room for the sum of four */
        w[i] = (w[i] & 0xFF) | (w[i] & 0xFF00) << 2 | (l & 0xFF) << 20;
        l >>= 8;
    }
    w[2] -= w[0];
    w[3] -= w[1];
    w[0] *= 2;
    w[1] *= 2;
    for (i = 0; i < 3; i++) {
        u32 s = w[0] * 2;

        floor_row_project(r, 0, x, z, half, 3);
        for (c = 0; c < 3; c++) {
            *p++ = 0x3C000000u | (s >> 22) * 0x10101u;
            *p++ = r->xy[c];
            *p++ = (s >> 2 & 0xFF) | (s >> 4 & 0xFF00);
            s += w[1] - w[0];
        }
        w[0] += w[2];
        w[1] += w[3];
        z += half;
    }
    for (i = 0; i < 4; i++) {
        q[0] = 12u << 24 | link;
        link = (u32)q & 0xFFFFFF;
        for (c = 0; c < 12; c++)
            q[c + 1] = points[(i + (i >> 1)) * 3 + c + (c >= 6 ? 3 : 0)];
        q[3] |= (k[0] + pal) & 0xFFFF0000u;
        q[6] |= k[1] & 0xFFFF0000u;
        q += 13;
    }
}

/* The tiles of one row, columns first..last, between two lines of vertices, from (x, z) on. Each packet points at the
 * one before it: the first is linked by the caller. Returns the end of the packets, or 0 if there is no room left. */
static u32 *floor_row_tiles(u32 *q, const FloorRow *r0, const FloorRow *r1, const u8 *cell, s32 first, s32 last,
                            s32 col, u32 pal, s32 x, s32 z)
{
    const u32 *end = floor_packets[lists_set] + FLOOR_BUF_WORDS - FLOOR_FAR_WORDS - 13;
    u32 *before = floor_last;
    s32 i, cols = floor_head.cols;

    for (i = first; i <= last; i++) {
        const u32 *k = floor_head.kind[cell[col]];
        s32 a = r0->xy[i], b = r0->xy[i + 1], c = r1->xy[i], d = r1->xy[i + 1];
        s32 la = r0->light[i], lb = r0->light[i + 1], lc = r1->light[i], ld = r1->light[i + 1];
        u32 link = (u32)before & 0xFFFFFF;

        if (++col == cols)
            col = 0;
        if (floor_tile_big(a, b, c, d)) {
            if (q > end - 3 * 13)
                return 0;
            floor_tile_split(q, x + i * floor_head.size, z, k, pal, la | lb << 8 | lc << 16 | ld << 24, link);
            q += 4 * 13;
            before = q - 13;
            continue;
        }
        if (q > end)
            return 0;
        before = q;
        q[2] = a;
        q[3] = k[0] + pal;
        if ((u32)((la - lb + 1) | (la - lc + 1) | (la - ld + 1)) < 4) {
            q[0] = 9u << 24 | link;         /* the same light all over: a shorter packet, the same picture */
            q[1] = 0x2C000000u | la * 0x10101u;
            q[4] = b;
            q[5] = k[1];
            q[6] = c;
            q[7] = k[2];
            q[8] = d;
            q[9] = k[2] >> 16;
            q += 10;
            continue;
        }
        q[0] = 12u << 24 | link;
        q[1] = 0x3C000000u | la * 0x10101u;
        q[4] = lb * 0x10101u;
        q[5] = b;
        q[6] = k[1];
        q[7] = lc * 0x10101u;
        q[8] = c;
        q[9] = k[2];
        q[10] = ld * 0x10101u;
        q[11] = d;
        q[12] = k[2] >> 16;
        q += 13;
    }
    floor_last = before;
    return q;
}

/* Mean colour of the floor under a light (0x80: as it is), by the GTE: the product and the limit at 255. */
static __attribute__((noinline)) u32 floor_colour(u32 light)
{
    const u8 *m = floor_head.mean;
    u32 r = m[0] << 5, g = m[1] << 5, b = m[2] << 5;

    gte_mtc2(light << 4, GTE_IR0);
    gte_mtc2_3(r, GTE_IR1, g, GTE_IR2, b, GTE_IR3);
    gte_nop();
    gte_nop();
    gte_gpf(1);
    gte_mfc2(r, GTE_RGB2);
    return r & 0xFFFFFF;
}

/* The floor beyond the tiles, up to the foot of the wall: at that distance a tile is a few lines high, and its mean
 * colour under the same light looks the same. A band of shaded quads across the picture, drawn over the ragged edge of
 * the tiles. Along a line of the picture the depth is the same, and 1 / depth follows the height: two projected points
 * give all of them. high: height of the band, from the line floor_far.y0 up. */
static FLOOR_SMALL void floor_far_draw(s32 high)
{
    u32 *q = floor_far.q, *start = floor_far.start, link = *start;
    u32 *old = (u32 *)0x1F800000;           /* colours of a line */
    s32 view = port_view_width(), w = view, r, h, y = 0, z0 = floor_far.z0, zb = floor_far.zb, sz = z0;

    if (floor_head.lamp)
        w = view >> 2;
    gte_cfc2(h, GTE_H);
    gte_nop();
    for (r = 0; r < 2; r++) {
        s32 x, up = (floor_far.y0 - high * r) << 16;
        s32 l = floor_far.side - sz * (view >> 1) / h, step = sz * w / h;
        u32 *c = old, before = 0;

        for (x = 0; x <= view; x += w, l += step) {
            u32 col, last = *c;
            u8 light;

            floor_row_light(&sz, &light, l, floor_far.f + sz - z0, floor_far.depth, 1);
            col = floor_colour(light);
            *c++ = col;
            if (r && x) {
                q[0] = 8u << 24 | (link & 0xFFFFFF);
                q[1] = 0x38000000u | before;
                q[2] = y + x - w;
                q[3] = last;
                q[4] = y + x;
                q[5] = c[-2];
                q[6] = up + x - w;
                q[7] = col;
                q[8] = up + x;
                link = (u32)q;
                q += 9;
            }
            before = last;
        }
        y = up;
        sz = z0 * (zb >> 4) / ((zb - high * (zb - z0) / (floor_far.y0 - floor_far.yb)) >> 4);
    }
    *start = (*start & 0xFF000000) | (link & 0xFFFFFF);
}

/* Called in place of ground_render (effects/8011D454.c) with the middle of the fighters: same grid, same place, same
 * light. The matrices of the camera are set; the packets follow those of flat_floor_draw. */
void floor_tiles_draw(s32 *pos)
{
    s32 size = floor_head.size, cols = floor_head.cols, rows = floor_head.rows;
    s32 mx = pos[0], mz = pos[2], x, z, ix, iz, col0, row0, row, i, j, x0, z0, depth, sn, cs, n;
    u32 pal = 0;
    static u8 beat;
    s8 first[FLOOR_COLS + 1], last[FLOOR_COLS + 1];
    s32 *cam = (s32 *)stage_camera;
    u32 *q, *start = floor_packets[lists_set] + FLOOR_HEAD;
    u32 *ot = (u32 *)((u32 *)ot_current)[1] + 0xFF4 / 4;

    if (!floor_textured())
        return;
    /* the grid moves forward along the view, by two cells: from the bottom of the picture to the wall */
    i = *(s32 *)D_802E0794 & 0xFFF;
    sn = sin_table[i];
    cs = sin_table[i + 0x400];
    z = mz + (cs * size >> 11) + (size >> 1);
    x = mx - (sn * size >> 11) + (size >> 1);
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
    n = 0;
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
        if (i <= last[j - 1])
            n += last[j - 1] + 1 - i;
        q = floor_row_tiles(q, &FLOOR_SCR[(j & 1) ^ 1], r1, floor_head.cell + row * 15, i, last[j - 1],
                            (col0 + i) % cols, pal, x0, z0 - size);
        if (q == 0) {                   /* the view has just widened: start again with less depth */
            floor_dropped++;
            floor_cut -= 3;
            goto again;
        }
        if (--row < 0)
            row = rows - 1;
    }
    floor_tiles = n;
    if (q != start) {
        *start = (*start & 0xFF000000) | (*ot & 0xFFFFFF);
        *ot = (*ot & 0xFF000000) | ((u32)floor_last & 0xFFFFFF);
        floor_far.start = start;
    }

    /* For floor_far_draw, once the wall is there: a line that the tiles reach everywhere, and one near the horizon. */
    floor_far.f = i = (floor_cut - 1) * size >> 2;
    x0 = (mx - x - (sn * i >> 12)) & 0xFFFF;
    z0 = mz - z + (cs * i >> 12);
    gte_mtc2(x0, GTE_VXY0);
    gte_mtc2(z0, GTE_VZ0);
    x0 = (mx - x - (sn * 24000 >> 12)) & 0xFFFF;
    z0 = mz - z + (cs * 24000 >> 12);
    gte_mtc2_4(x0, GTE_VXY1, z0, GTE_VZ1, x0, GTE_VXY2, z0, GTE_VZ2);
    gte_nop();
    gte_nop();
    gte_rtpt();
    gte_mfc2(i, GTE_SXY0);
    gte_mfc2(j, GTE_SXY1);
    gte_mfc2(floor_far.z0, GTE_SZ1);
    gte_mfc2(floor_far.zb, GTE_SZ2);
    floor_far.y0 = i >> 16;
    floor_far.yb = j >> 16;
    floor_far.side = ((cam[5] - mx) * cs + (cam[7] - mz) * sn) >> 12;
    floor_far.depth = depth;
    floor_far.q = q;

    /* The far edge of the tiles goes to the foot of the wall, one step a frame. It comes closer when there are too many
     * tiles, or when they go on behind the wall. A row is 11 tiles at most: no swinging between the two. */
    i = floor_far.y0 - floor_far.top;
    if (n > 67 || i < -6)
        floor_cut--;
    else if (n < 56 && i > 0 && floor_cut < FLOOR_CUT_MAX)
        floor_cut++;
}

FLOOR_SMALL void flat_floor_draw(void)
{
    FloorTile *sky = (FloorTile *)floor_packets[lists_set];
    FloorMode *tw = (FloorMode *)(sky + 1);
    FloorMode *dm = tw + 1;
    FloorF4 *ground = (FloorF4 *)(dm + 1);
    FloorTile *fill = (FloorTile *)(ground + 1);
    FloorF4 *p = (FloorF4 *)(fill + 1);
    u32 r12, r22, r32, ofx, ofy, hh;
    s32 yl, yr, den, num;
    void *ot = (u32 *)D_8033FF90 + ot_active_buffer * 16 + FLOOR_OT_IDX;
    u32 *ot_bg = (u32 *)((u32 *)ot_current)[1] + 0xFFC / 4;
    s32 i, j, w = port_view_width(), textured = floor_textured();

    /* Full-screen sky backdrop (0x100 fits 9-bit GPU height and covers 240 scanlines) */
    sky->tag = 3u << 24;
    sky->r = 0x20;
    sky->g = 0x28;
    sky->b = 0x38;
    sky->code = 0x60;
    sky->x = 0;
    sky->y = 0;
    sky->w = w;
    sky->h = 0x100;
    if (w == 368 || textured) {
        /* Fast fill of the GPU, several times cheaper than a tile: absolute VRAM position, no clipping, 16-pixel steps.
         * The buffers are swapped before the frame is sent: it is drawn in the other one (D_802434D8). */
        sky->code = 2;
        sky->y = (ot_active_buffer ^ 1) * 240 + FLOOR_CLIP_Y;
        sky->h = FLOOR_CLIP_H;
    }

    if (textured) {
        /* The floor and the wall cover the picture. Two fills for the rest, no horizon: above the wall, and below its
         * foot, with the colour of the floor under the fighters, for the corners of a close view, where the GPU drops
         * tiles that are too big. The whole picture when the wall has a hole; stage 11 shows it, darker, through its
         * own. */
        u32 far = floor_black ? 0 : floor_colour(floor_head.light[stage_id == 11 ? 255 : 0]);

        sky->r = far;
        sky->g = far >> 8;
        sky->b = far >> 16;
        i = floor_far.yb;
        if (decor_ready) {
            decor_draw();
            j = (decor_head >> 16) + 1 - FLOOR_CLIP_Y;
            if (j > 0) {
                *fill = *sky;
                fill->r = decor_top[0];
                fill->g = decor_top[1];
                fill->b = decor_top[2];
                fill->h = j < FLOOR_CLIP_H ? j : FLOOR_CLIP_H;
                AddPrim(ot_bg, fill);
            }
            j = decor_foot >> 16;
            if (j > i)
                i = j;
            j -= FLOOR_CLIP_Y;
            if (stage_id != 11 && j > 0) {
                if (j > FLOOR_CLIP_H - 1)
                    j = FLOOR_CLIP_H - 1;
                sky->y += j;
                sky->h -= j;
            }
        }
        if (i < FLOOR_CLIP_Y)
            i = FLOOR_CLIP_Y;
        floor_far.top = i;
        if (floor_far.start && floor_far.y0 > i)
            floor_far_draw(floor_far.y0 - i);
        floor_far.start = 0;
        AddPrim(ot_bg, sky);
        tw->tag = 2u << 24;
        tw->mode = 0xE2000000u;
        dm->tag = 0xE1000600u;              /* second word of the same packet */
        AddPrim(ot_bg, tw);
        return;                             /* floor_tiles_draw draws the tiles */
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
        s32 xr = w + 64;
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
        ground->r = 0x50;
        ground->g = 0x58;
        ground->b = 0x68;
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
    if (w == 368 && i < FLOOR_CLIP_Y + FLOOR_CLIP_H) {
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

    /* Project the (FLOOR_N + 1) x (FLOOR_N + 1) grid with the GTE, one row ahead of the tiles, and link the tiles
     * that may be seen. The packets are chained here, then the entry of the OT receives the last one. */
    {
        u32 *q = (u32 *)p;
        u32 next = *(u32 *)ot & 0xFFFFFF;
        u32 shade = 0x28685850, other = 0x28706058;
        s32 xmax = w;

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

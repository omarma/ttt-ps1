/* Effects: functions 8011D454-80122094 of the arcade program. */
#include "common.h"

GroundCfg *ground_cfg_get(s32 arg0);
s32 build_grid_mesh(s32 w, s32 h, s32 scale, u8 *p);
void SetShadeTex_maybe(void *, s32);
void build_palette_strips(void);
void GsMapModelingData(u8 *);

typedef union {
    u32 w[3];
    u8 b[12];
} Cell_8011D454;

/* Rebuilds the floor grid of the stage (15 x 15 cells in 2 halves): distinct cell keys, height table, the 2 tile
   sets and the packed texcoords of each cell. */
s32 ground_build(s16 arg0)
{
#ifdef PORT_PS1
    (void)arg0;
    return 0;
#else
    u32 keys[40];
    s16 n_keys;
    s16 idx;
    s16 row;
    s16 col;
    s32 half;
    s32 i;
    u32 key;
    s32 hgt;
    s16 found;
    u32 a2;
    u32 a3;
    u32 top;
    u32 lo1;
    u32 lo3;
    u32 t2;
    u32 x3;
    Cell_8011D454 b;
    Cell_8011D454 c;
    u8 *bp;
    s32 k;
    u8 *rbase;

    n_keys = 0;
    D_8024379C = ground_cfg_get(arg0);
    build_grid_mesh(D_8024379C->cols, D_8024379C->rows,
                  D_8024379C->grid, D_802ED6A0);
    GsMapModelingData(D_802ED6A0 + 4);

    for (row = n_keys; row < 15; row++) {
        for (col = 0; col < 15; col++) {
            key = *(u32 *)(D_80195140 + D_8024379C->cell[col + ((row << 4) - row)] * 12) & 0x39FFFFFF;
            found = 0;
            for (idx = found; idx < n_keys; idx++) {
                if (key == keys[idx]) {
                    found = 1;
                    break;
                }
            }
            if (found) {
                D_802ED3F0[col + row * 15] = idx;
            } else {
                D_802ED3F0[col + row * 15] = n_keys;
                keys[n_keys++] = key;
            }
        }
    }
    D_80243798[0] = n_keys;
    if (n_keys >= 0x29) {
        return -1;
    }

    for (half = 0; half < 2; half++) {
        for (i = 0; i < 225; i++) {
            if (D_8024379C->height_scale != 0) {
                SetShadeTex_maybe(ground_tiles + half * 0x2DB4 + i * 0x34, 0);
            } else {
                SetShadeTex_maybe(ground_tiles + half * 0x2DB4 + i * 0x34, 1);
            }
        }
    }

    D_802437A0 = arg0;

    if (D_80243794 == 0) {
        for (i = 0; i < 0x400U; i++) {
            hgt = ((s32)(ground_tab[i] * D_8024379C->height_scale) / 128) + 0x80;
            if (hgt < 0) {
                hgt = 0;
            } else if (hgt >= 0xFF) {
                hgt = 0xFE;
            }
            ((s32 *)ground_work)[i] = hgt;
        }
    }

    for (row = 0; row < 15; row++) {
        for (col = 0; col < 15; col++) {
            u32 *tbl = (u32 *)D_80195140;
            u32 *entry;
            k = col;
            k += (row << 4) - row;
            entry = tbl + D_8024379C->cell[k] * 3;
            tbl = entry;
            a2 = entry[0];
            a3 = tbl[1];
            do { } while (0);
            top = a2 & 0x39FF0000;
            lo1 = a2 & 0xFFFF;
            t2 = a2 & 0xC0000000;
    if (t2 == 0) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[0] = top | (lo1 + 0x3F3F); } else { c.w[0] = top | (lo1 + 0x3F); }
        } else {
            if (!(a2 & 0x04000000)) { c.w[0] = top | (lo1 + 0x3F00); } else { c.w[0] = top | lo1; }
        }
    } else if (t2 == 0x40000000) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[0] = top | (lo1 + 0x3F); } else { c.w[0] = top | lo1; }
        } else {
            if (!(a2 & 0x04000000)) { c.w[0] = top | (lo1 + 0x3F3F); } else { c.w[0] = top | (lo1 + 0x3F00); }
        }
    } else if (t2 == 0x80000000) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[0] = top | lo1; } else { c.w[0] = top | (lo1 + 0x3F00); }
        } else {
            if (!(a2 & 0x04000000)) { c.w[0] = top | (lo1 + 0x3F); } else { c.w[0] = top | (lo1 + 0x3F3F); }
        }
    } else if (t2 == 0xC0000000) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[0] = top | (lo1 + 0x3F00); } else { c.w[0] = top | (lo1 + 0x3F3F); }
        } else {
            if (!(a2 & 0x04000000)) { c.w[0] = top | lo1; } else { c.w[0] = top | (lo1 + 0x3F); }
        }
    } else {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[0] = top | (lo1 + 0x3F3F); } else { c.w[0] = top | (lo1 + 0x3F); }
        } else {
            if (!(a2 & 0x04000000)) { c.w[0] = top | (lo1 + 0x3F00); } else { c.w[0] = top | lo1; }
        }
    }
    t2 = a2 & 0xC0000000;
    lo1 = a2 & 0xFFFF;
    if (t2 == 0) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[1] = a3 | (lo1 + 0x3F00); } else { c.w[1] = a3 | lo1; }
        } else {
            if (!(a2 & 0x04000000)) { c.w[1] = a3 | (lo1 + 0x3F3F); } else { c.w[1] = a3 | (lo1 + 0x3F); }
        }
    } else if (t2 == 0x40000000) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[1] = a3 | (lo1 + 0x3F3F); } else { c.w[1] = a3 | (lo1 + 0x3F00); }
        } else {
            if (!(a2 & 0x04000000)) { c.w[1] = a3 | (lo1 + 0x3F); } else { c.w[1] = a3 | lo1; }
        }
    } else if (t2 == 0x80000000) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[1] = a3 | (lo1 + 0x3F); } else { c.w[1] = a3 | (lo1 + 0x3F3F); }
        } else {
            if (!(a2 & 0x04000000)) { c.w[1] = a3 | lo1; } else { c.w[1] = a3 | (lo1 + 0x3F00); }
        }
    } else if (t2 == 0xC0000000) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[1] = a3 | lo1; } else { c.w[1] = a3 | (lo1 + 0x3F); }
        } else {
            if (!(a2 & 0x04000000)) { c.w[1] = a3 | (lo1 + 0x3F00); } else { c.w[1] = a3 | (lo1 + 0x3F3F); }
        }
    } else {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[1] = a3 | (lo1 + 0x3F00); } else { c.w[1] = a3 | lo1; }
        } else {
            if (!(a2 & 0x04000000)) { c.w[1] = a3 | (lo1 + 0x3F3F); } else { c.w[1] = a3 | (lo1 + 0x3F); }
        }
    }
    t2 = a2 & 0xC0000000;
    lo3 = a2 & 0xFFFF;
    if (t2 == 0) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { x3 = lo3; } else { x3 = lo3 + 0x3F00; }
        } else {
            if (!(a2 & 0x04000000)) { x3 = lo3 + 0x3F; } else { x3 = lo3 + 0x3F3F; }
        }
    } else if (t2 == 0x40000000) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { x3 = lo3 + 0x3F00; } else { x3 = lo3 + 0x3F3F; }
        } else {
            if (!(a2 & 0x04000000)) { x3 = lo3; } else { x3 = lo3 + 0x3F; }
        }
    } else if (t2 == 0x80000000) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { x3 = lo3 + 0x3F3F; } else { x3 = lo3 + 0x3F; }
        } else {
            if (!(a2 & 0x04000000)) { x3 = lo3 + 0x3F00; } else { x3 = lo3; }
        }
    } else if (t2 == 0xC0000000) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { x3 = lo3 + 0x3F; } else { x3 = lo3; }
        } else {
            if (!(a2 & 0x04000000)) { x3 = lo3 + 0x3F3F; } else { x3 = lo3 + 0x3F00; }
        }
    } else {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { x3 = lo3; } else { x3 = lo3 + 0x3F00; }
        } else {
            if (!(a2 & 0x04000000)) { x3 = lo3 + 0x3F; } else { x3 = lo3 + 0x3F3F; }
        }
    }
    t2 = a2 & 0xC0000000;
    if (t2 == 0) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[2] = x3 | ((lo3 + 0x3F) << 16); } else { c.w[2] = x3 | ((lo3 + 0x3F3F) << 16); }
        } else {
            if (!(a2 & 0x04000000)) { c.w[2] = x3 | (lo3 << 16); } else { c.w[2] = x3 | ((lo3 + 0x3F00) << 16); }
        }
    } else if (t2 == 0x40000000) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[2] = x3 | (lo3 << 16); } else { c.w[2] = x3 | ((lo3 + 0x3F) << 16); }
        } else {
            if (!(a2 & 0x04000000)) { c.w[2] = x3 | ((lo3 + 0x3F00) << 16); } else { c.w[2] = x3 | ((lo3 + 0x3F3F) << 16); }
        }
    } else if (t2 == 0x80000000) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[2] = x3 | ((lo3 + 0x3F00) << 16); } else { c.w[2] = x3 | (lo3 << 16); }
        } else {
            if (!(a2 & 0x04000000)) { c.w[2] = x3 | ((lo3 + 0x3F3F) << 16); } else { c.w[2] = x3 | ((lo3 + 0x3F) << 16); }
        }
    } else if (t2 == 0xC0000000) {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[2] = x3 | ((lo3 + 0x3F3F) << 16); } else { c.w[2] = x3 | ((lo3 + 0x3F00) << 16); }
        } else {
            if (!(a2 & 0x04000000)) { c.w[2] = x3 | ((lo3 + 0x3F) << 16); } else { c.w[2] = x3 | (lo3 << 16); }
        }
    } else {
        if (!(a2 & 0x02000000)) {
            if (!(a2 & 0x04000000)) { c.w[2] = x3 | ((lo3 + 0x3F) << 16); } else { c.w[2] = x3 | ((lo3 + 0x3F3F) << 16); }
        } else {
            if (a2 & 0x04000000) { c.w[2] = x3 | ((lo3 + 0x3F00) << 16); } else { c.w[2] = x3 | (lo3 << 16); }
        }
    }
    b = c;
    rbase = D_802E49F8;
    {
        s32 cx = col;
        s32 r45 = row * 0x2D;
        *(Cell_8011D454 *)(rbase + (cx * 3 + r45) * 4) = b;
    }
    bp = b.b;
    *(s16 *)(ground_uv_mid + col * 2 + row * 0x1E) =
        (((bp[1] + b.b[9]) >> 1) << 8) | ((b.b[0] + b.b[8]) >> 1);
        }
    }

    if (arg0 == 0xB) {
        build_palette_strips();
    }
    return 0;
#endif
}

typedef struct {
    s32 vx, vy, vz, pad;
} Vec_8011DD28;

s32 isqrt_lzcs(s32 n);

extern const s16 sin_8011DD28[] ALIAS("sin_table");
extern const StageCam cam_8011DD28 ALIAS("stage_camera");

/* Point of the floor (x, z) the camera looks at, pulled back inside the floor tiles around it. */
void stage_floor_view_center(Vec_8011DD28 *out)
{
    s32 y;          /* camera height */
    s32 dist;       /* ground distance from the camera to the point it looks at */
    s32 r;          /* view radius (slant distance * 256 / 536) */
    s32 c;          /* cos and sin of the view heading */
    s32 s;
    s32 x;
    s32 z;
    s32 k;
    s32 quad;       /* quadrant of the heading (0..3) */
    s32 odd;
    s32 w;          /* margin pulled back from the edge, at most 0x20D0 */
    s32 a;          /* pitch index in the sine table */
    s32 b;          /* heading index (yaw + 90 degrees) */
    s32 t;

    y = sin_8011DD28[0];
    a = (cam_8011DD28.pitch + 0xEF) & 0xFFF;
    y = cam_8011DD28.y;
    dist = (y < 0 ? -y : y) * sin_8011DD28[a + 0x400] / sin_8011DD28[a];
    r = (isqrt_lzcs(dist * dist + y * y) << 8) / 536;
    b = (cam_8011DD28.yaw + 0x400) & 0xFFF;
    c = sin_8011DD28[b + 0x400];
    s = sin_8011DD28[b];
    x = cam_8011DD28.x + dist * c / 4096;
    z = cam_8011DD28.z + dist * s / 4096;
    k = (cam_8011DD28.yaw + 0x600) & 0xFFF;
    quad = k / 1024;
    odd = (k / 512) & 1;
    w = (-0x4CE - y) * 4;
    w = (w > 0x20D0) ? 0x20D0 : w;
    switch (quad) {
    case 0:
        if (odd == 0) {
            t = x + r * s / 4096;
        } else {
            t = x - r * s / 4096;
        }
        t -= 600;
        x = t + w;
        z = s * (x - cam_8011DD28.x) / c + cam_8011DD28.z;
        break;
    case 1:
        if (odd == 0) {
            t = z - r * c / 4096;
        } else {
            t = z + r * c / 4096;
        }
        t -= 600;
        z = t + w;
        x = c * (z - cam_8011DD28.z) / s + cam_8011DD28.x;
        break;
    case 2:
        if (odd == 0) {
            t = x + r * s / 4096;
        } else {
            t = x - r * s / 4096;
        }
        t += 600;
        x = t - w;
        z = s * (x - cam_8011DD28.x) / c + cam_8011DD28.z;
        break;
    case 3:
        if (odd == 0) {
            t = z - r * c / 4096;
        } else {
            t = z + r * c / 4096;
        }
        t += 600;
        z = t - w;
        x = c * (z - cam_8011DD28.z) / s + cam_8011DD28.x;
        break;
    }
    out->vx = x;
    out->vz = z;
}

#define DIST(i) (dist[i])
void mat_world_origin_set(s32, s32, s32);
void vec_project_points(s32, s32, u16 *, s32);
void vec_project_points_tail(s32, s32, u16 *, s32);
s32 SquareRoot0(s32);
s32 round_phase_get(void);

typedef struct {
    s32 v[4];
} GrV4;

#define ABS(x) ((x) < 0 ? -(x) : (x))

void ground_render(s32 *pos)
{
    s32 cpos[4];
    u8 lum[0x400];
    u16 dist[0x200];
    s32 s2;
    u8 *sc;
    s32 col;
    s32 cols;
    s32 rows;
    s32 hz0, hz1;
    s32 a, b, vx, vz, x, z, ix, iz;
    s32 s0;
    s32 *p;
    u32 *otb;
    u32 *ot;
    s32 iy;
    s32 nsplit;
    s32 cnt;
    s32 limit;
    u8 *rowp;
    u8 *rowd;
    s32 n;
    s32 i;
    s32 *pa, *pb;
    s16 *g;
    s32 fp, s1, t4, k, k2, j;
    POLY_GT4 *prim;
    u32 new_var;

    s2 = D_8024379C->grid;
    cols = D_8024379C->cols;
    rows = D_8024379C->rows | ((hz0 << 8) & 0xFF) | ((hz1 << 8) & 0xFF);
    if (D_802437A0 == 0xB) {
        D_802437A8[0]++;
        if ((u32)D_802437A8[0] >= 0xF0)
            D_802437A8[0] = 0;
    }
    a = s2 + s2 * (ABS(sin_table[*(s32 *)stage_camera & 0xFFF]) << 2) / 4096;
    vx = sin_table[b = *(s32 *)D_802E0794 & 0xFFF] * a / 4096;
    vz = sin_table[b + 0x400] * a;
    pos[0] -= vx;
    pos[2] += vz / 4096;
    x = pos[0] + (s2 >> 1);
    z = pos[2] + (s2 >> 1);
    ix = x / s2;
    if (x < 0)
        ix--;
    x = ix * s2;
    iz = z / s2;
    if (z < 0)
        iz--;
    col = ix % cols;
    z = iz * s2;
    p = cpos;
    cpos[0] = x;
    p[2] = z;
    if (col < 0)
        col += cols;
    s0 = iz % rows;
    if (s0 < 0)
        s0 += rows;
    {
        s32 t = s0 + 1;
        s0 = rows - t;
    }
    mat_world_origin_set(x, 0, z);
    sc = (u8 *)0x1F800000;
    if ((u32)D_802ED6AC[1] < 0x100)
        vec_project_points(D_802ED6AC[0], (s32)sc, dist, D_802ED6AC[1]);
    else
        vec_project_points_tail(D_802ED6AC[0], (s32)sc, dist, 0x100);
    n = (cols + 1) * (rows + 1);
    g = (s16 *)D_802ED6AC[0];
    {
        Player *pl = players;
        s32 c = 0x141C;
        if (FIELD(&pl[0], s16, 0xF8) == c) {
            pa = (s32 *)D_802E6328;
        } else {
            pa = pl[0].cur;
            ((GrV4 *)D_802E6328)[0] = *(GrV4 *)pa;
        }
    }
    {
        Player *pl = players;
        s32 c = 0x141C;
        if (FIELD(&pl[1], s16, 0xF8) == c) {
            pb = (s32 *)D_802E6338;
        } else {
            GrV4 *pv = (GrV4 *)D_802E6328;
            pb = pl[1].cur;
            pv[1] = *(GrV4 *)pb;
        }
    }

    switch (D_80243794) {
    case 0: {
        s32 x, z, d, v, r;
        {
            s32 *cam = (s32 *)stage_camera;
            x = (pa[0] + pb[0]) >> 1;
            x = cam[5] - x;
            z = (pa[2] + pb[2]) >> 1;
            z = cam[7] - z;
        }
        iz = x;
        vx = z;
        d = SquareRoot0(iz * iz + vx * vx);
        for (i = 0; i < n; i++) {
            v = DIST(i) - d;
            v = (v < s2) ? s2 : v;
            v = (v * 0x1A36) >> 16;
            r = 0x3FF;
            if (v < 0x400)
                r = v;
            lum[i] = ground_work[r * 4];
        }
        break;
    }
    case 2: {
        s32 mx, my, x, z, d, v, num, r;
        mx = (pa[0] + pb[0]) >> 1;
        my = (pa[2] + pb[2]) >> 1;
        num = 0x7A120000;
        if (D_802437A0 == 8) {
            for (i = 0; i < n; i++) {
                x = g[1];
                x = mx - (p[0] + x);
                r = x * x;
                x = g[0];
                x = my - (p[2] + x);
                x = x * x;
                d = r + x;
                if (d == 0)
                    d = 1;
                x = num / d;
                r = 0xC0;
                if (x < 0xC1)
                    r = x;
                lum[i] = r >> 1;
                g += 2;
            }
        } else {
            for (i = 0; i < n; i++) {
                x = g[1];
                x = mx - (p[0] + x);
                r = x * x;
                x = g[0];
                x = my - (p[2] + x);
                x = x * x;
                d = r + x;
                if (d == 0)
                    d = 1;
                x = num / d;
                r = 0xC0;
                if (x < 0xC1)
                    r = x;
                lum[i] = r;
                g += 2;
            }
        }
        break;
    }
    case 1: {
        s32 ax, az, bx, bz, gx, gz, d, v, num, r, r2;
        num = 0xF200000;
        ax = pa[0] - p[0];
        az = pa[2] - p[2];
        bx = pb[0] - p[0];
        bz = pb[2] - p[2];
        for (i = 0; i < n; i++) {
            gx = g[1];
            new_var = g[0];
            gz = new_var;
            iz = ax - gx;
            r = iz * iz;
            iz = az - gz;
            d = r + iz * iz;
            if (d == 0) {
                if (d)
                    d = 1;
                else
                    d = 1;
            }
            v = num / d;
            iz = bx - gx;
            r2 = iz * iz;
            iz = bz - gz;
            d = r2 + iz * iz;
            if (d == 0)
                d = 1;
            v += num / d;
            d = 0xFE;
            if (v < 0xFF)
                d = v;
            lum[i] = d;
            g += 2;
        }
        break;
    }
    }

    ot = (u32 *)D_802ED6AC[4];
    nsplit = 0;
    cnt = 0;
    fp = 0xF0 << D_802438B0[0];
    otb = (u32 *)((s32)ot_current->org + 0xFF4);
    {
        s32 k;
        k = (*(s32 *)stage_camera + 0xEF) & 0xFFF;
        s1 = (sin_table[k] << 12) / sin_table[k + 0x400];
    }
    {
        s32 h, d;
        s32 v;
        if (round_phase_get() == 1)
            h = s2 / 3;
        else
            h = s2;
        v = (h / 2) * sin_table[((*(s32 *)stage_camera + 0xEF) & 0xFFF) + 0x400] / 4096;
        v = v * (0x2000 - sin_table[(((s32 *)stage_camera)[1] & 0xFFF) + 0x400]) / 4096;
        limit = (ABS(((s32 *)stage_camera)[6]) << 12) / s1 + v;
    }

    prim = (POLY_GT4 *)(ot_active_buffer * 0x2DB4 + (s32)ground_tiles);
    for (iy = 0; iy < rows; iy++) {
        rowp = (u8 *)(s0 * 0xB4 + (s32)D_802E49F8);
        rowd = (u8 *)(s0 * 15 + (s32)D_802ED3F0);
        t4 = col;
        for (j = 0; j < cols; j++, ot++) {
            u32 w, i0, i1, i2, i3;
            w = *ot;
            i0 = w & 0xFF;
            i1 = (w >> 8) & 0xFF;
            i2 = (w >> 16) & 0xFF;
            i3 = w >> 24;
            if (DIST(i0) != 0 && DIST(i1) != 0 && DIST(i2) != 0 && DIST(i3) != 0) {
                u16 *q0, *q1, *q2, *q3;
                q0 = (u16 *)(sc + i0 * 4);
                q1 = (u16 *)(sc + i1 * 4);
                q2 = (u16 *)(sc + i2 * 4);
                q3 = (u16 *)(sc + i3 * 4);
                if ((((s16 *)q0)[1] < fp || ((s16 *)q1)[1] < fp || ((s16 *)q2)[1] < fp ||
                     ((s16 *)q3)[1] < fp) &&
                    (q0[0] < 0x200 || q1[0] < 0x200 || q2[0] < 0x200 || q3[0] < 0x200)) {
                    u32 *t1;
                    u32 depth;
                    *(u32 *)&prim->x0 = *(u32 *)q0;
                    *(u32 *)&prim->x1 = *(u32 *)q1;
                    *(u32 *)&prim->x2 = *(u32 *)q2;
                    *(u32 *)&prim->x3 = *(u32 *)q3;
                    depth = rowd[t4];
                    t1 = (u32 *)(rowp + t4 * 12);
                    if (D_802437A0 == 0xB) {
                        switch (s0 % 4) {
                        case 0: {
                            s32 idx;
                            u32 lo;
                            idx = D_802437A8[0] * 8;
                            lo = t1[1] & 0xFFFF;
                            if (!(t4 & 3))
                                idx += 4;
                            t1[1] = lo | *(u32 *)(D_802E6348 + idx);
                            break;
                        }
                        case 2: {
                            s32 idx;
                            u32 lo;
                            idx = D_802437A8[0] * 8;
                            lo = t1[1] & 0xFFFF;
                            if (t4 % 4 == s0 % 4)
                                idx += 4;
                            t1[1] = lo | *(u32 *)(D_802E6348 + idx);
                            break;
                        }
                        }
                    }
                    {
                        u32 ww;
                        u8 *pp, *pq;
                        k = 4;
                        pp = (u8 *)prim + k;
                        ww = w;
                        pq = (u8 *)prim + 5;
                        do {
                            u8 c;
                            k--;
                            c = lum[ww & 0xFF];
                            ww >>= 8;
                            pq[1] = c;
                            pq[0] = c;
                            pq += 12;
                            *pp = c;
                            pp += 12;
                        } while (k > 0);
                    }
                    if (DIST(i0) < limit && cnt < 11) {
                        u32 *ot3;
                        POLY_FT4 *tri;
                        u32 t6, s2w, t5, s1w, w2lo, w2hi;
                        s32 mx, my, mc;
                        cnt++;
                        k2 = 0;
                        ot3 = otb - depth;
                        tri = (POLY_FT4 *)(D_802EC630 + ot_active_buffer * 0x6E0 + nsplit * 40);
                        t6 = t1[0] & 0xFFFF0000;
                        s2w = t1[0] & 0xFFFF;
                        t5 = (t1[1] & 0xFFFF0000) | ((u16 *)ground_uv_mid)[s0 * 15 + t4];
                        s1w = t1[1] & 0xFFFF;
                        w2lo = t1[2] & 0xFFFF;
                        w2hi = t1[2] >> 16;
                        mx = (prim->x1 + prim->x2) >> 1;
                        my = (prim->y1 + prim->y2) >> 1;
                        mc = (prim->r1 + prim->r2) >> 1;
                        for (; k2 < 4; k2++, tri += 1) {
                            switch (k2) {
                            case 0:
                                tri->x0 = mx;
                                tri->y0 = my;
                                *(u16 *)&tri->u1 = AS(u16, prim->x0);
                                tri->tpage = AS(u16, prim->y0);
                                AS(u16, tri->x3) = AS(u16, prim->x1);
                                AS(u16, tri->y3) = AS(u16, prim->y1);
                                tri->r0 = mc;
                                tri->g0 = mc;
                                tri->b0 = mc;
                                *(u32 *)&tri->x1 = *(u32 *)&prim->r0;
                                *(u32 *)&tri->u2 = *(u32 *)&prim->r1;
                                *(u32 *)&tri->u0 = t5;
                                *(u32 *)&tri->x2 = t6 | s1w;
                                *(u32 *)&tri->u3 = s2w;
                                break;
                            case 1:
                                tri->x0 = mx;
                                tri->y0 = my;
                                *(u16 *)&tri->u1 = AS(u16, prim->x1);
                                tri->tpage = AS(u16, prim->y1);
                                AS(u16, tri->x3) = AS(u16, prim->x3);
                                AS(u16, tri->y3) = AS(u16, prim->y3);
                                tri->r0 = mc;
                                tri->g0 = mc;
                                tri->b0 = mc;
                                *(u32 *)&tri->x1 = *(u32 *)&prim->r1;
                                *(u32 *)&tri->u2 = *(u32 *)&prim->r3;
                                *(u32 *)&tri->u0 = t5;
                                *(u32 *)&tri->x2 = t6 | s2w;
                                *(u32 *)&tri->u3 = w2hi;
                                break;
                            case 2:
                                tri->x0 = mx;
                                tri->y0 = my;
                                *(u16 *)&tri->u1 = AS(u16, prim->x3);
                                tri->tpage = AS(u16, prim->y3);
                                AS(u16, tri->x3) = AS(u16, prim->x2);
                                AS(u16, tri->y3) = AS(u16, prim->y2);
                                tri->r0 = mc;
                                tri->g0 = mc;
                                tri->b0 = mc;
                                *(u32 *)&tri->x1 = *(u32 *)&prim->r3;
                                *(u32 *)&tri->u2 = *(u32 *)&prim->r2;
                                *(u32 *)&tri->u0 = t5;
                                *(u32 *)&tri->x2 = t6 | w2hi;
                                *(u32 *)&tri->u3 = w2lo;
                                break;
                            case 3:
                                tri->x0 = mx;
                                tri->y0 = my;
                                *(u16 *)&tri->u1 = AS(u16, prim->x2);
                                tri->tpage = AS(u16, prim->y2);
                                AS(u16, tri->x3) = AS(u16, prim->x0);
                                AS(u16, tri->y3) = AS(u16, prim->y0);
                                tri->r0 = mc;
                                tri->g0 = mc;
                                tri->b0 = mc;
                                *(u32 *)&tri->x1 = *(u32 *)&prim->r2;
                                *(u32 *)&tri->u2 = *(u32 *)&prim->r0;
                                *(u32 *)&tri->u0 = t5;
                                *(u32 *)&tri->x2 = t6 | w2lo;
                                *(u32 *)&tri->u3 = s1w;
                                break;
                            }
                            *(u32 *)tri = (*ot3 & 0xFFFFFF) | 0x09000000;
                            *ot3 = (*ot3 & 0xFF000000) | ((u32)tri & 0xFFFFFF);
                        }
                        nsplit += 4;
                    } else {
                        u32 *ot2;
                        *(u32 *)&prim->u0 = t1[1];
                        *(u32 *)&prim->u1 = t1[0];
                        *(u32 *)&prim->u2 = t1[2];
                        *(u32 *)&prim->u3 = ((u16 *)t1)[5];
                        ot2 = otb - depth;
                        *(u32 *)prim = (*ot2 & 0xFFFFFF) | 0x0C000000;
                        *ot2 = (*ot2 & 0xFF000000) | ((u32)prim & 0xFFFFFF);
                    }
                }
            }
            prim += 1;
            t4++;
            if (t4 >= cols)
                t4 = 0;
        }
        s0--;
        if (s0 < 0)
            s0 = rows - 1;
    }
}

typedef struct Rect_8011F1B4 {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} Rect_8011F1B4;

typedef struct Seg_8011F1B4 {
    u32 w0;
    u32 w1;
} Seg_8011F1B4;

typedef struct Px_8011F1B4 {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} Px_8011F1B4;

void DrawSync(s32);
void LoadImage(void *, void *);
void StoreImage(void *, void *);
s32 csin(s32);
s32 csqrt(s32);

/* Reads the 16-colour rectangle at D_80242F9C (StoreImage), then uploads 4 x 120 one-row CLUT strips (LoadImage, one
   row of 16 colours per strip, shaded by a sine of the row in passes 1 and 4) and fills the strip index words of
   D_802E6348. */
void build_palette_strips(void)
{
    Px_8011F1B4 dst[16];
    Px_8011F1B4 src[16];
    u16 pal[16];
    Rect_8011F1B4 rc;
    s32 x;
    s32 y;
    s32 row;
    s32 t2;
    s32 i;

    x = 0x10;
    y = 0x1E0;
    rc = *(Rect_8011F1B4 *)D_80242F9C;
    StoreImage(&rc, pal);
    DrawSync(0);

    for (i = 0; i < 16; i++) {
        src[i].r = pal[i] & 0x1F;
        src[i].g = (pal[i] >> 5) & 0x1F;
        src[i].b = (pal[i] >> 10) & 0x1F;
        src[i].a = pal[i] >> 15;
    }

    /* pass 1: shaded strips, word 0 of rows 0..119 */
    for (row = 0; row < 120; row++) {
        s32 mag;
        s32 den;
        s32 sh;
        s32 wv;
        for (i = 0; i < 16; i++) {
            mag = csqrt(src[i].r * src[i].r + src[i].g * src[i].g + src[i].b * src[i].b);
            den = csqrt(0xB43);
            wv = csin(((row << 12) / 120) - 0x400) + 0x1000;
            sh = wv / 2;
            if (src[i].a == 0) {
                if ((u32)(i - 14) < 2) {
                    dst[i].r = (mag * (sh << 2)) / 4096 / den + 1;
                    dst[i].g = (mag * (sh << 4)) / 4096 / den + 5;
                    dst[i].b = (mag * (((sh << 3) - sh) << 1)) / 4096 / den + 4;
                    if (dst[i].r == 0 && dst[i].g == 0 && dst[i].b == 0) {
                        dst[i].b = 1;
                        dst[i].g = 1;
                        dst[i].r = 1;
                    }
                    if (dst[i].r >= 0x20) {
                        dst[i].r = 0x1F;
                    }
                    if (dst[i].g >= 0x20) {
                        dst[i].g = 0x1F;
                    }
                    if (dst[i].b >= 0x20) {
                        dst[i].b = 0x1F;
                    }
                } else {
                    dst[i] = src[i];
                }
            } else {
                dst[i].b = 0;
                dst[i].g = 0;
                dst[i].r = 0;
            }
            {
                s32 g5;  /* green << 5 */
                s32 b10; /* blue << 10 */
                s32 rr;  /* red */
                u16 *p;
                s32 ga;
                s32 v;
                t2 = i << 1;
                p = (u16 *)((u32)pal + t2);
                g5 = dst[i].g << 5;
                b10 = dst[i].b << 10;
                rr = dst[i].r;
                if (dst[i].a == 1) {
                    ga = g5 | 0x8000;
                    v = rr | ga;
                } else {
                    v = rr | g5;
                }
                *p = v | b10;
            }
        }
        rc.x = x;
        rc.y = y;
        rc.w = 16;
        rc.h = 1;
        LoadImage(&rc, pal);
        DrawSync(0);
        ((Seg_8011F1B4 *)D_802E6348)[row].w0 = ((x / 16) | (y << 6)) << 16;
        y++;
        if (y >= 0x200) {
            y = 0x1E0;
            x += 0x10;
        }
    }

    /* pass 2: flat strips (the shade is constant 0), word 0 of rows 120..239 */
    for (row = 0; row < 120; row++) {
        for (i = 0; i < 16; i++) {
            csqrt(src[i].r * src[i].r + src[i].g * src[i].g + src[i].b * src[i].b);
            csqrt(0xB43);
            csin(((row << 12) / 120) - 0x400);
            if (src[i].a == 0) {
                if ((u32)(i - 14) < 2) {
                    dst[i].r = 1;
                    dst[i].g = 5;
                    dst[i].b = 4;
                } else {
                    dst[i] = src[i];
                }
            } else {
                dst[i].b = 0;
                dst[i].g = 0;
                dst[i].r = 0;
            }
            {
                s32 g5;  /* green << 5 */
                s32 b10; /* blue << 10 */
                s32 rr;  /* red */
                u16 *p;
                s32 ga;
                s32 v;
                t2 = i << 1;
                p = (u16 *)((u32)pal + t2);
                g5 = dst[i].g << 5;
                b10 = dst[i].b << 10;
                rr = dst[i].r;
                if (dst[i].a == 1) {
                    ga = g5 | 0x8000;
                    v = rr | ga;
                } else {
                    v = rr | g5;
                }
                *p = v | b10;
            }
        }
        rc.x = x;
        rc.y = y;
        rc.w = 16;
        rc.h = 1;
        LoadImage(&rc, pal);
        DrawSync(0);
        {
            s32 rw; /* strip index of rows 120..239 */
            Seg_8011F1B4 *sg;
            sg = (Seg_8011F1B4 *)D_802E6348;
            rw = row + 120;
            sg[rw].w0 = ((x / 16) | (y << 6)) << 16;
        }
        y++;
        if (y >= 0x200) {
            y = 0x1E0;
            x += 0x10;
        }
    }

    /* pass 3: flat strips, word 1 of rows 0..119 */
    for (row = 0; row < 120; row++) {
        for (i = 0; i < 16; i++) {
            csqrt(src[i].r * src[i].r + src[i].g * src[i].g + src[i].b * src[i].b);
            csqrt(0xB43);
            csin(((row << 12) / 120) - 0x400);
            if (src[i].a == 0) {
                if ((u32)(i - 14) < 2) {
                    dst[i].r = 1;
                    dst[i].g = 5;
                    dst[i].b = 4;
                } else {
                    dst[i] = src[i];
                }
            } else {
                dst[i].b = 0;
                dst[i].g = 0;
                dst[i].r = 0;
            }
            {
                s32 g5;  /* green << 5 */
                s32 b10; /* blue << 10 */
                s32 rr;  /* red */
                u16 *p;
                s32 ga;
                s32 v;
                t2 = i << 1;
                p = (u16 *)((u32)pal + t2);
                g5 = dst[i].g << 5;
                b10 = dst[i].b << 10;
                rr = dst[i].r;
                if (dst[i].a == 1) {
                    ga = g5 | 0x8000;
                    v = rr | ga;
                } else {
                    v = rr | g5;
                }
                *p = v | b10;
            }
        }
        rc.x = x;
        rc.y = y;
        rc.w = 16;
        rc.h = 1;
        LoadImage(&rc, pal);
        DrawSync(0);
        ((Seg_8011F1B4 *)D_802E6348)[row].w1 = ((x / 16) | (y << 6)) << 16;
        y++;
        if (y >= 0x200) {
            y = 0x1E0;
            x += 0x10;
        }
    }

    /* pass 4: shaded strips, word 1 of rows 120..239 */
    for (row = 0; row < 120; row++) {
        s32 mag;
        s32 den;
        s32 sh;
        s32 wv;
        for (i = 0; i < 16; i++) {
            mag = csqrt(src[i].r * src[i].r + src[i].g * src[i].g + src[i].b * src[i].b);
            den = csqrt(0xB43);
            wv = csin(((row << 12) / 120) - 0x400) + 0x1000;
            sh = wv / 2;
            if (src[i].a == 0) {
                if ((u32)(i - 14) < 2) {
                    dst[i].r = (mag * (sh << 2)) / 4096 / den + 1;
                    dst[i].g = (mag * (sh << 4)) / 4096 / den + 5;
                    dst[i].b = (mag * (((sh << 3) - sh) << 1)) / 4096 / den + 4;
                    if (dst[i].r == 0 && dst[i].g == 0 && dst[i].b == 0) {
                        dst[i].b = 1;
                        dst[i].g = 1;
                        dst[i].r = 1;
                    }
                    if (dst[i].r >= 0x20) {
                        dst[i].r = 0x1F;
                    }
                    if (dst[i].g >= 0x20) {
                        dst[i].g = 0x1F;
                    }
                    if (dst[i].b >= 0x20) {
                        dst[i].b = 0x1F;
                    }
                } else {
                    dst[i] = src[i];
                }
            } else {
                dst[i].b = 0;
                dst[i].g = 0;
                dst[i].r = 0;
            }
            {
                s32 g5;  /* green << 5 */
                s32 b10; /* blue << 10 */
                s32 rr;  /* red */
                u16 *p;
                s32 ga;
                s32 v;
                t2 = i << 1;
                p = (u16 *)((u32)pal + t2);
                g5 = dst[i].g << 5;
                b10 = dst[i].b << 10;
                rr = dst[i].r;
                if (dst[i].a == 1) {
                    ga = g5 | 0x8000;
                    v = rr | ga;
                } else {
                    v = rr | g5;
                }
                *p = v | b10;
            }
        }
        rc.x = x;
        rc.y = y;
        rc.w = 16;
        rc.h = 1;
        LoadImage(&rc, pal);
        DrawSync(0);
        {
            s32 rw; /* strip index of rows 120..239 */
            Seg_8011F1B4 *sg;
            sg = (Seg_8011F1B4 *)D_802E6348;
            rw = row + 120;
            sg[rw].w1 = ((x / 16) | (y << 6)) << 16;
        }
        y++;
        if (y >= 0x200) {
            y = 0x1E0;
            x += 0x10;
        }
    }
}

void ground_render(s32 *pos);
extern const s16 sin_table_ro[] ALIAS("sin_table");

/* Renders at the midpoint (fields 0x53C and 0x544) of two objects when a sine-table value is positive. */
void effects_mid_point_ground_render(Player *a, Player *b)
{
    s32 pos[3];
    s16 s;

    s = sin_table_ro[(*(s32 *)stage_camera + 0xEF) & 0xFFF];
    D_802437A4 = s > 0;
    if (s > 0) {
        pos[0] = (a->cur[0] + b->cur[0]) >> 1;
        pos[2] = (a->cur[2] + b->cur[2]) >> 1;
#ifdef PORT_PS1
        floor_tiles_draw(pos);      /* src/port/flat_floor.c */
#else
        ground_render(pos);
#endif
    }
}

/* Perspective-projects n ground points (rtpt, 3 at a time), screen xy and depth out.
   src: one word per point, x in the high half, z in the low half, y = 0 (VXY = x, VZ = word); sxy: screen xy words
   (SXY0-2), sz: depths (SZ1-3). */
void vec_project_points(s32 src_arg, s32 sxy_arg, u16 *sz_arg, s32 n_arg)
{
    s32 src;
    s32 sxy = sxy_arg;
    u16 *sz = sz_arg;
    s32 n = n_arg;
    u32 w0;
    u32 w1;
    u32 w2;
    s32 z0;
    s32 z1;
    s32 z2;

    if (n > 0) {
        src = src_arg;
        w0 = ((u32 *)src)[0];
        w1 = ((u32 *)src)[1];
        w2 = ((u32 *)src)[2];
        gte_mtc2(w0, GTE_VZ0);
        gte_mtc2(w1, GTE_VZ1);
        gte_mtc2(w2, GTE_VZ2);
        w0 >>= 16;
        w1 >>= 16;
        w2 >>= 16;
        do {
            gte_mtc2(w0, GTE_VXY0);
            gte_mtc2(w1, GTE_VXY1);
            gte_mtc2(w2, GTE_VXY2);
            src += 12;
            gte_rtpt();
            w0 = ((u32 *)src)[0];
            w1 = ((u32 *)src)[1];
            w2 = ((u32 *)src)[2];
            gte_mtc2(w0, GTE_VZ0);
            gte_mtc2(w1, GTE_VZ1);
            gte_mtc2(w2, GTE_VZ2);
            w0 >>= 16;
            w1 >>= 16;
            w2 >>= 16;
            gte_swc2(GTE_SXY0, sxy, 0);
            gte_swc2(GTE_SXY1, sxy, 4);
            gte_swc2(GTE_SXY2, sxy, 8);
            gte_mfc2(z0, GTE_SZ1);
            gte_mfc2(z1, GTE_SZ2);
            gte_mfc2(z2, GTE_SZ3);
            sz[0] = z0;
            sz[1] = z1;
            sz[2] = z2;
            n -= 3;
            sxy += 12;
            sz += 3;
        } while (n > 0);
    }
}

/* Perspective-projects n ground points like vec_project_points (rtpt, 3 at a time), but the last point goes through
   a single rtps. */
void vec_project_points_tail(s32 src_arg, s32 sxy_arg, u16 *sz_arg, s32 n_arg)
{
    s32 src;
    s32 sxy = sxy_arg;
    u16 *sz = sz_arg;
    s32 n = n_arg;
    u32 w0;
    u32 w1;
    u32 w2;
    s32 z0;
    s32 z1;
    s32 z2;

    if (n > 0) {
        n -= 1;
        src = src_arg;
        w0 = ((u32 *)src)[0];
        w1 = ((u32 *)src)[1];
        w2 = ((u32 *)src)[2];
        gte_mtc2(w0, GTE_VZ0);
        gte_mtc2(w1, GTE_VZ1);
        gte_mtc2(w2, GTE_VZ2);
        w0 >>= 16;
        w1 >>= 16;
        w2 >>= 16;
        do {
            gte_mtc2(w0, GTE_VXY0);
            gte_mtc2(w1, GTE_VXY1);
            gte_mtc2(w2, GTE_VXY2);
            src += 12;
            gte_rtpt();
            w0 = ((u32 *)src)[0];
            w1 = ((u32 *)src)[1];
            w2 = ((u32 *)src)[2];
            gte_mtc2(w0, GTE_VZ0);
            gte_mtc2(w1, GTE_VZ1);
            gte_mtc2(w2, GTE_VZ2);
            w0 >>= 16;
            w1 >>= 16;
            w2 >>= 16;
            gte_swc2(GTE_SXY0, sxy, 0);
            gte_swc2(GTE_SXY1, sxy, 4);
            gte_swc2(GTE_SXY2, sxy, 8);
            gte_mfc2(z0, GTE_SZ1);
            gte_mfc2(z1, GTE_SZ2);
            gte_mfc2(z2, GTE_SZ3);
            sz[0] = z0;
            sz[1] = z1;
            sz[2] = z2;
            n -= 3;
            sxy += 12;
            sz += 3;
        } while (n > 0);

        /* last point: rtps */
        gte_mtc2(w0, GTE_VXY0);
        gte_nop();
        gte_nop();
        gte_rtps();
        gte_stsxy2(sxy);
        gte_mfc2(z0, GTE_SZ3);
        gte_nop();
        *sz = z0;
    }
}

/* Fills 2 banks x 13 prim entries (D_802EDEA0, stride 0x28) with u/v/clut/tpage and links them into the display
   list; bank 0 is the tinted one (col 0x20, tpage bit 0x10). */
void fx_build_prim_rows(void)
{
    s32 bank;
    s32 bank_off;
    s32 row;
    s32 x;
    s32 tint;
    s32 col;
    s32 neg;
    s32 tint_hi;
    s32 tmp_x;
    s32 tmp_x2;
    POLY_FT4 *prim;
    u8 *obj;

    bank = 0;
    bank_off = 0;
    do {
        tint = (bank == 0);
        tint <<= 8;
        col = 0x30;
        if (tint != 0) {
            col = 0x20;
        }
        obj = &D_802EDEA0[bank_off];
        row = 0;
        x = 0x30;
        tint_hi = tint >> 4;
        neg = col - 0x55;
        prim = (POLY_FT4 *)(obj - 0x28);
loop_row:
        SetPolyFT4_maybe(obj);
        SetSemiTrans_maybe(obj, 0);
        SetShadeTex_maybe(obj, 1);
        AS(s16, prim[1].tpage) =(s16)((tint_hi | 0x100) | ((s32)(x & 0x3FF) >> 6));
        tmp_x = x % 64;
        tmp_x2 = tmp_x + 0x1F;
        AS(s8, prim[1].u0) = tmp_x;
        AS(s8, prim[1].v0) = col;
        AS(s8, prim[1].u1) = tmp_x2;
        AS(s8, prim[1].v1) = col;
        AS(s8, prim[1].u2) = tmp_x;
        AS(s8, prim[1].v2) = neg;
        AS(s8, prim[1].u3) = tmp_x2;
        AS(s8, prim[1].v3) = neg;
        if (row > 0) {
            AddPrim(prim, obj);
        }
        row += 1;
        prim += 1;
        obj += 0x28;
        x += 0x20;
        if (row < 0xD) {
            goto loop_row;
        }
        bank += 1;
        bank_off += 0x208;
    } while (bank < 2);
}

/* Fills a column of 13 quads (2 banks x 13 prims of D_802EDEA0, stride 0x28, vertical offset spread by 192/13)
   around screen position (arg0 scroll, arg1 x) and submits it with AddPrims. */
void fx_quad_column_build(s32 arg0, s32 arg1)
{
    DrawEnv env;
    s32 pal;
    s32 wrapped;
    s32 y0;
    s32 xa;
    s32 xb;
    s32 y;
    s32 i;
    s32 k1;
    s32 y_new;
    POLY_FT4 *quad;
    s32 off;
    s16 xl;

    GetDrawEnv(&env);
    pal = env.clip.y < 0xF0;
    wrapped = arg0 % 0x400;
    if (wrapped < -0x1FF) {
        wrapped += 0x400;
    }
    y0 = 0xA0 - wrapped;
    xa = arg1 - 0x6D;
    if (((u32)(y0 + 0xBF) < 0x2BFU) && (arg1 - 0x1E > 0) && (xa < 0xF0)) {
        xl = xa;
        y = y0;
        i = 0;
        quad = (POLY_FT4 *)((pal * 0x208) + D_802EDEA0);
        do {
            k1 = i + 1;
            y_new = y + ((k1 * 0xC0) / 13 - (i * 0xC0) / 13);
            xb = arg1 - 0x1F;
            quad->x1 = y_new;
            quad->x3 = y_new;
            quad->x0 = y;
            quad->y0 = xl;
            quad->y1 = xl;
            quad->x2 = y;
            quad->y2 = xb;
            quad->y3 = xb;
            quad += 1;
            y = y_new;
            i = k1;
        } while (i < 0xD);
        off = pal * 0x208;
        AddPrims((s32)ot_current->org + 0xFFC, D_802EDEA0 + off, D_802EDEA0 + off + 0x1E0, i);
    }
}

void func_8012015C(void)
{
}

typedef struct FxSet_80120164 {
    s32 image;      /* +0x00 */
    s32 pad_04[2];
    s16 rect[3];    /* +0x0C */
    s16 count;      /* +0x12 */
    s32 pad_14;
} FxSet_80120164;

typedef struct Spark_80120164 {
    s16 tick;       /* +0x00 */
    s16 life;       /* +0x02 */
    s32 pad[14];
} Spark_80120164;

void DrawSync(s32);
s32 costume_hit_fx_set_get(s32 a0);
void portrait_tim_upload_tinted(s32, u8 *, s16 *, s32);
void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
void SetShadeTex_maybe(void *, s32);

/* Load the hit effect sprite sets of both fighters and the shared ones, reset the spark polygons. */
void hit_fx_round_init(Player *arg0, Player *arg1)
{
    s16 i;
    s16 j;
    s16 n;
    s32 k; /* sprite set of the character */
    Player *p;
    u8 *slot;
    u8 *poly;

    DrawSync(0);
    i = 0;
    p = arg0;
    D_802437BA[0] = 0;
    /* per fighter: its sprite set (D_8001AD30) goes to VRAM slot D_801957C4[i]; D_802EE460[i * 4] = set,
       D_802437B0[i] = slot */
    do {
        k = costume_hit_fx_set_get(p->id_costume);
        slot = D_801957C4 + i * 8;
        portrait_tim_upload_tinted(((FxSet_80120164 *)D_8001AD30)[k].image, slot, ((FxSet_80120164 *)D_8001AD30)[k].rect,
                      ((FxSet_80120164 *)D_8001AD30)[k].count);
        ((FxSet_80120164 **)D_802EE460)[i * 4] = &((FxSet_80120164 *)D_8001AD30)[k];
        *(u8 **)((i << 2) + (u32)D_802437B0) = slot;
        i++;
        p = arg1;
    } while (i < 2);

    /* shared sets 0..3 (D_8001AFD0) to D_801957E4[j], table D_802EE460[8 + j]; set 4 replaces set 0 when D_802437BA
       == 1, set 5 always replaces set 3 */
    j = 0;
    do {
        if (D_802437BA[0] == 1 && j == 0) {
            portrait_tim_upload_tinted(D_8001B030[0], D_801957E4 + j * 8, ((FxSet_80120164 *)D_8001B030)->rect,
                          ((FxSet_80120164 *)D_8001B030)->count);
            {
                FxSet_80120164 **t = (FxSet_80120164 **)(D_802EE460 + j * 4);
                t[8] = (FxSet_80120164 *)D_8001B030;
            }
        } else if (j == 3) {
            D_80242FA4++;
            portrait_tim_upload_tinted(D_8001B048[0], D_801957E4 + j * 8, ((FxSet_80120164 *)D_8001B048)->rect,
                          ((FxSet_80120164 *)D_8001B048)->count);
            {
                FxSet_80120164 **t = (FxSet_80120164 **)(D_802EE460 + j * 4);
                t[8] = (FxSet_80120164 *)D_8001B048;
            }
        } else {
            portrait_tim_upload_tinted(((FxSet_80120164 *)D_8001AFD0)[j].image, D_801957E4 + j * 8,
                          ((FxSet_80120164 *)D_8001AFD0)[j].rect, ((FxSet_80120164 *)D_8001AFD0)[j].count);
            {
                FxSet_80120164 **t = (FxSet_80120164 **)(D_802EE460 + j * 4);
                t[8] = &((FxSet_80120164 *)D_8001AFD0)[j];
            }
        }
        j++;
    } while (j < 4);

    /* spark polygons: 2 buffers x 3 (hit_fx_prims), grey 0x80, semi-transparent */
    hit_fx_next = 0;
    n = 0;
    do {
        j = 0;
        poly = hit_fx_prims + n * 0x78;
        do {
            ((Spark_80120164 *)hit_fx_sprites)[j].life = 0;
            SetPolyFT4_maybe(poly);
            SetSemiTrans_maybe(poly, 1);
            SetShadeTex_maybe(poly, 0);
            j++;
            poly[4] = 0x80;
            poly[5] = 0x80;
            poly[6] = 0x80;
            poly += 0x28;
        } while (j < 3);
        n++;
    } while (n < 2);
}

typedef struct FxSprite_80120420 {
    s16 tick;       /* +0x00 */
    s16 life;       /* +0x02 */
    s16 life_max;   /* +0x04 */
    s16 w;          /* +0x06 cell width */
    s16 h;          /* +0x08 cell height */
    s16 du;         /* +0x0A u step per frame */
    s16 frames;     /* +0x0C frames per row */
    s16 frame;      /* +0x0E */
    s16 rows;       /* +0x10 */
    s16 row;        /* +0x12 */
    u16 vram_x;     /* +0x14 */
    u16 vram_y;     /* +0x16 */
    s16 u;          /* +0x18 */
    s16 v;          /* +0x1A */
    u16 clut_x;     /* +0x1C */
    u16 clut_y;     /* +0x1E */
    s32 x;          /* +0x20 world position (1/128 units) */
    s32 y;          /* +0x24 */
    s32 z;          /* +0x28 */
    s32 vx;         /* +0x2C */
    s32 vy;         /* +0x30 */
    s32 vz;         /* +0x34 */
    s16 flip;       /* +0x38 mirrored in u */
    s16 mode;       /* +0x3A blend rate */
} FxSprite_80120420;

typedef struct HitPoint_80120420 {
    s32 x;          /* +0x00 */
    s32 y;          /* +0x04 */
    s32 z;          /* +0x08 */
    s32 pad_0C;
    s16 dx;         /* +0x10 direction of the hit (pitch, yaw, power of hit_impact read as a vector) */
    s16 dy;         /* +0x12 */
    s16 dz;         /* +0x14 */
} HitPoint_80120420;

void fx_spawn_type1_hit(s32 a0, u8 *src);
void fx_spawn_particles_maybe(s32 unused, u8 *a);
void fx_spawn_type11_char14(s32 arg0);
void fx_spawn_type12_hit(s32 unused, void *src);
void fx_spawn_type13_hit(s32 a0, u8 *src);
s32 isqrt_lzcs(s32);
void hit_light_set(s32 *a0, u8 *a1);

void hit_fx_spawn_80120420(s16 side, s32 fx, HitPoint_80120420 *hit, s32 still) ALIAS("hit_fx_spawn");

/* Spawns a hit effect: particles (fx_flags 0x80 | kind) or the next of 3 hit sprites from the sprite set of the
   side.
   side: 0/1 fighter, 2 = neutral; fx: 0x80 | kind for particles, else the sprite set index; still: no velocity. */
void hit_fx_spawn_80120420(s16 side, s32 fx, HitPoint_80120420 *hit, s32 still)
{
    FxSprite_80120420 *s;
    FxSet *set;
    FxTex *slot;
    s32 k;
    s16 v;
    s32 n;
    s32 x;
    s32 z;
    s32 a;
    s32 b;
    s32 c;
    s32 d;
    s32 f;
    s16 g;
    StageCam *cam;

    g = fx;
    if (fx & 0x80) {
        switch (fx & 0x7F) {
        case 0:
            ((void (*)(s32, u8 *, s32))fx_spawn_type1_hit)(side, (u8 *)hit, hit->dz);
            break;
        case 1:
            ((void (*)(s32, u8 *, s32))fx_spawn_particles_maybe)(side, (u8 *)hit, hit->dz);
            break;
        case 2:
            ((void (*)(s32, u8 *, s32))fx_spawn_type11_char14)(side, (u8 *)hit, hit->dz);
            break;
        case 3:
            ((void (*)(s32, u8 *, s32))fx_spawn_type12_hit)(side, (u8 *)hit, hit->dz);
            break;
        case 4:
            ((void (*)(s32, u8 *, s32))fx_spawn_type13_hit)(side, (u8 *)hit, hit->dz);
            break;
        }
    } else {
        f = (s16)fx;
        k = hit_fx_next;
        v = (u16)hit_fx_next + 1;
        hit_fx_next = v;
        s = (FxSprite_80120420 *)hit_fx_sprites + k;
        if (v >= 3) {
            hit_fx_next = 0;
        }
        {
            s32 sd = side;
            u32 t = (u32)D_802EE460;
            set = *(u8 **)((f << 2) + (sd << 4) + t);
        }
        if (side < 2) {
            slot = ((u8 **)D_802437B0)[side];
        } else {
            slot = D_801957E4 + f * 8;
        }
        s->tick = 0;
        s->life_max = set->life_max;
        s->w = set->w;
        s->h = set->h;
#ifdef PORT_PS1
        s->du = (s16)((AS(s16, set->w) / 4) >> 1);
        if (slot->vram_y >= 0x100) {    /* outside combat: full-size sheet at its original place */
            s->du = AS(s16, set->w) / 4;
            s->frames = 0x40 / s->du;
            s->rows = 0x100 / AS(s16, set->h);
        } else if (slot->vram_y == 0x40) {
            s->frames = 8;
            s->rows = 2;
        } else {
            s->frames = 4;
            s->rows = 4;
        }
        s->frame = 0;
        s->row = 0;
#else
        s->du = AS(s16, set->w) / 4;
        s->frames = 0x40 / s->du;
        s->frame = 0;
        s->rows = 0x100 / AS(s16, set->h);
        s->row = 0;
#endif
        s->mode = set->mode;
        s->vram_x = s->u = slot->vram_x;
        s->vram_y = s->v = slot->vram_y;
        s->clut_x = slot->clut_x;
        s->clut_y = slot->clut_y;
        s->life = 1;
        if (side < 2) {
            u32 t = (u32)D_802EE460;
            hit_light_set((s32 *)hit, *(u8 **)((g << 2) + (side << 4) + t) + 0x14);
        }
        s->x = hit->x << 7;
        s->y = hit->y << 7;
        s->z = hit->z << 7;
        if (still == 0 && (n = isqrt_lzcs(hit->dx * hit->dx + hit->dy * hit->dy + hit->dz * hit->dz)) != 0) {
            s->vx = (hit->dx * 0x1900) / n;
            s->vy = (hit->dy * 0x1900) / n;
            s->vz = (hit->dz * 0x1900) / n;
        } else {
            s->vz = 0;
            s->vy = 0;
            s->vx = 0;
        }
        cam = (StageCam *)stage_camera;
        x = hit->x;
        a = hit->z - hit->dz - cam->z;
        z = hit->z;
        b = x - cam->x;
        c = cam->x - (x - hit->dx);
        d = z - cam->z;
        s->flip = (u32)(a * b + c * d) >> 31;
    }
}

s32 hit_fx_spawn(s16, s32, s32, s32);
s32 fx_replay_record(s16, s32, s32, s32);
void fx_spawn_type11_char14(s32 arg0);
void vec_dir_angles(s32 a0, s32 a1, s32 a2, u16 *a3);
void fx_spawn_particles_maybe(s32 unused, u8 *a);
void fx_spawn_type1_hit(s32 a0, u8 *src);
void fx_spawn_type13_hit(s32 a0, u8 *src);
void fx_spawn_type12_hit(s32 unused, void *src);

/* Spawn the effects of a hit (sparks, then by power and attacking limb the particles), recorded for the replay. */
void hit_impact(s16 power, Player *unused, s16 side, void *point)
{
    u16 dir[20];
    struct {
        s32 v[4];   /* +0x00 hit position (x, y, z) */
        u16 h[8];   /* +0x10 pitch, yaw of the capsule, power */
    } r;
    Player *a;
    u8 limb;

    hit_fx_spawn(2, 0, (s32)point, 0);
    fx_replay_record(2, 0, (s32)point, 0);
    if (power >= 0x15) {
        hit_fx_spawn(side, 0, (s32)point, 1);
        fx_replay_record(side, 0, (s32)point, 1);
    }
    if (side != 0) {
        a = D_802A0958;
    } else {
        a = (u8 *)players;
    }
    limb = a->move->limbs[0];
    if (limb == 0x19) {
        return;
    }
    if (limb == 0x18) {
        fx_spawn_type11_char14(side);
        fx_replay_record(side, 0x82, (s32)&r, 1);
    } else if (power >= 0x15) {
        if (side != 0) {
            a = D_802A0958;
        } else {
            a = (u8 *)players;
        }
        /* capsule of the attacking limb: p1 at +0x16C, p0 at +0x178 */
        vec_dir_angles(a->capsules[0].p0.x - a->capsules[0].p1.x,
                      a->capsules[0].p0.y - a->capsules[0].p1.y,
                      a->capsules[0].p0.z - a->capsules[0].p1.z, dir);
        r.v[0] = ((s32 *)point)[0];
        r.v[1] = ((s32 *)point)[1];
        r.v[2] = ((s32 *)point)[2];
        r.h[0] = dir[0];
        r.h[1] = dir[1];
        r.h[2] = power;
        if (a->unk_14A == 0 && a->unk_3DC == 0) {
            u8 *q;

            q = (u8 *)&r;
            ((void (*)(s32, u8 *, s32))fx_spawn_particles_maybe)(side, q, power);
            fx_replay_record(side, 0x81, (s32)q, 1);
            ((void (*)(s32, u8 *, s32))fx_spawn_type1_hit)(side, q, power);
            fx_replay_record(side, 0x80, (s32)q, 1);
        } else {
            u8 *q;

            q = (u8 *)&r;
            ((void (*)(s32, u8 *, s32))fx_spawn_type13_hit)(side, q, power);
            fx_replay_record(side, 0x84, (s32)q, 1);
            ((void (*)(s32, u8 *, s32))fx_spawn_type12_hit)(side, q, power);
            fx_replay_record(side, 0x83, (s32)q, 1);
        }
    }
}

typedef struct {
    s16 tick;       /* +0x00 counts up from a negative delay, one animation step when > 0 */
    s16 life;       /* +0x02 age, > 0 while alive, back to 0 past life_max */
    s16 life_max;   /* +0x04 */
    s16 w;          /* +0x06 cell width (texels) */
    s16 h;          /* +0x08 cell height */
    s16 du;         /* +0x0A u step per frame */
    s16 frames;     /* +0x0C frames per row */
    s16 frame;      /* +0x0E */
    s16 rows;       /* +0x10 */
    s16 row;        /* +0x12 */
    s16 u_row;      /* +0x14 u of the first frame of the current row */
    s16 v_start;    /* +0x16 v of the first row */
    s16 u;          /* +0x18 texture x in VRAM (tpage and u) */
    s16 v;          /* +0x1A texture y in VRAM (tpage and v) */
    u16 clut_x;     /* +0x1C */
    u16 clut_y;     /* +0x1E */
    s32 x;          /* +0x20 world position (1/128 units), y kept <= -32000 */
    s32 y;          /* +0x24 */
    s32 z;          /* +0x28 */
    s32 vx;         /* +0x2C velocity, damped by 118/128 each step */
    s32 vy;         /* +0x30 */
    s32 vz;         /* +0x34 */
    s16 flip;       /* +0x38 mirrored in u */
    s16 mode;       /* +0x3A blend rate (tpage abr); 1: also fades out over the last 10 ticks */
} FxSprite_80120B2C;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} PolyFT4_80120B2C;

typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
} PTag_80120B2C;

typedef struct {
    u32 length;
    u32 *org;
} GsOT_80120B2C;

typedef struct {
    s16 vx, vy, vz, pad;
} SVec_80120B2C;

void mat_world_origin_set(s32, s32, s32);
s32 vec_project_otz(void *v, void *sxy);

/* fx and prim: the parameters b and c seen through their true types (FxSprite *, POLY_FT4 *) */
#define fx ((FxSprite_80120B2C *)b)
#define prim ((PolyFT4_80120B2C *)c)
/* Projects, sizes, textures and links the effect sprites in the ordering table, then moves and animates them;
   returns 1 when none is left alive. */
s32 fx_sprites_update(s32 a, u8 *b, u8 *c, s32 d)
{
    SVec_80120B2C zero;
    s16 xy[2];
    s32 alive;
    s16 n;
    s16 i;
    s32 j;
    s32 y;
    s32 z;
    s16 w;
    s16 h;
    s16 x0;
    s16 y0;
    u16 sx;
    s32 sy;
    u16 u;
    s16 v;
    u8 col;
    s32 t;
    s32 idx;
    s32 step;
    s32 scale;
    s32 aspect;

    alive = 1;
    memset(&zero, 0, 8);
    n = a;
    for (i = 0; i < n; i++, b += sizeof(FxSprite_80120B2C), c += sizeof(PolyFT4_80120B2C)) {
        if (fx->life <= 0) {
            continue;
        }
        y = -32000;
        if (fx->y <= -32000) {
            y = fx->y;
        }
        fx->y = y;
        mat_world_origin_set(fx->x / 128, y / 128, fx->z / 128);
        z = vec_project_otz(&zero, xy);
        if (z != 0) {
            scale = D_802434B8 * 720480 / 61120;
            aspect = ((0xA00 << D_802438B0[0]) * 95 / 100) >> 2;
            w = fx->w * scale / (z * 4);
#ifdef PORT_PS1
            if (port_display_is_368()) {
                w = (w * 23) >> 5;
            }
#endif
            sx = xy[0];
            sy = xy[1];
            h = fx->h * scale * aspect / 1024 / (z * 4);
            x0 = sx - w / 2;
            prim->x0 = x0;
            prim->x1 = x0 + w;
            prim->x2 = x0;
            prim->x3 = x0 + w;
            y0 = sy - h / 2;
            prim->y0 = y0;
            prim->y1 = y0;
            prim->y2 = y0 + h;
            prim->y3 = y0 + h;
            prim->tpage = ((fx->mode & 3) << 5) | ((s16)(fx->v & 0x100) >> 4) | ((fx->u & 0x3FF) >> 6) | ((fx->v & 0x200) << 2);
            prim->clut = (fx->clut_y << 6) | ((fx->clut_x >> 4) & 0x3F);
            u = (fx->u % 64) * 4;
            v = fx->v % 256;
#ifdef PORT_PS1
            {
                s32 half = fx->v_start < 0x100;  /* combat slots hold halved sheets */
                u16 uw = fx->w >> half;
                s16 vh = fx->h >> half;
                if (fx->flip != 0) {
                    prim->u0 = uw + u - 1;
                    prim->v0 = v;
                    prim->u1 = u;
                    prim->v1 = v;
                    prim->u2 = uw + u - 1;
                    prim->v2 = vh + v - 1;
                    prim->u3 = u;
                    prim->v3 = vh + v - 1;
                } else {
                    prim->u0 = u;
                    prim->v0 = v;
                    prim->u1 = uw + u - 1;
                    prim->v1 = v;
                    prim->u2 = u;
                    prim->v2 = vh + v - 1;
                    prim->u3 = uw + u - 1;
                    prim->v3 = vh + v - 1;
                }
            }
#else
            if (fx->flip != 0) {
                prim->u0 = fx->w + u - 1;
                prim->v0 = v;
                prim->u1 = u;
                prim->v1 = v;
                prim->u2 = fx->w + u - 1;
                prim->v2 = fx->h + v - 1;
                prim->u3 = u;
                prim->v3 = fx->h + v - 1;
            } else {
                prim->u0 = u;
                prim->v0 = v;
                prim->u1 = fx->w + u - 1;
                prim->v1 = v;
                prim->u2 = u;
                prim->v2 = fx->h + v - 1;
                prim->u3 = fx->w + u - 1;
                prim->v3 = fx->h + v - 1;
            }
#endif
            if (fx->mode == 1) {
                t = fx->life - fx->life_max + 10;
                if (t > 0) {
                    col = 0x80 - t * 0x9999 / 4096;
                } else {
                    col = 0x80;
                }
            } else {
                col = 0x80;
            }
            prim->r0 = col;
            prim->g0 = col;
            prim->b0 = col;
            if (d & 2) {
                idx = 1;
            } else {
                idx = (z - 0x6E) >> 3;
            }
            idx &= 0x3FF;
            ((PTag_80120B2C *)prim)->addr = ((PTag_80120B2C *)(ot_current->org + idx))->addr;
            ((PTag_80120B2C *)(ot_current->org + idx))->addr = (u32)prim;
        }
        if (d & 1) {
            step = 0;
            fx->vx = fx->vx * 118 / 128;
            fx->vy = fx->vy * 118 / 128;
            fx->vz = fx->vz * 118 / 128;
            fx->x += fx->vx;
            fx->y += fx->vy;
            fx->z += fx->vz;
            if (++fx->tick > 0) {
                fx->tick = 0;
                step = 1;
            }
            if (step) {
                for (j = 0; j < 1; j++) {
                    fx->life++;
                    fx->u += fx->du;
                    if (++fx->frame >= fx->frames) {
#ifdef PORT_PS1
                        fx->v += fx->h >> (fx->v_start < 0x100);
#else
                        fx->v += fx->h;
#endif
                        if (++fx->row >= fx->rows) {
                            fx->row = 0;
                            fx->v = fx->v_start;
                            fx->u_row += fx->du * fx->frames;
                        }
                        fx->frame = 0;
                        fx->u = fx->u_row;
                    }
                }
            }
            if (fx->life > fx->life_max) {
                fx->life = 0;
            }
        }
        if (fx->life > 0) {
            alive = 0;
        }
    }
    return alive;
}
#undef fx
#undef prim

typedef struct FxSet_801211F4 {
    s32 image;      /* +0x00 */
    s32 pad_04[2];
    s16 rect[3];    /* +0x0C */
    s16 count;      /* +0x12 */
    s32 pad_14;
} FxSet_801211F4;

typedef struct Spark_801211F4 {
    s16 tick;       /* +0x00 */
    s16 life;       /* +0x02 */
    s32 pad[14];
} Spark_801211F4;

void portrait_tim_upload_tinted(s32, u8 *, s16 *, s32);
void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
void SetShadeTex_maybe(void *, s32);

/* Load the shared hit effect sprite sets (set 4 replaces set 0 when D_802437BA == 1, set 5 always replaces set 3)
   into D_801957E4 and reset the spark polygons. */
void hit_fx_load_sets(void)
{
    s16 j;
    s16 n;
    u8 *poly;

    j = 0;
    D_802437BA[0] = 0;
    do {
        if (D_802437BA[0] == 1 && j == 0) {
            portrait_tim_upload_tinted(D_8001B030[0], D_801957E4 + j * 8, ((FxSet_801211F4 *)D_8001B030)->rect,
                          ((FxSet_801211F4 *)D_8001B030)->count);
            {
                FxSet_801211F4 **t = (FxSet_801211F4 **)(D_802EE460 + j * 4);
                t[8] = (FxSet_801211F4 *)D_8001B030;
            }
        } else if (j == 3) {
            D_80242FA8++;
            portrait_tim_upload_tinted(D_8001B048[0], D_801957E4 + j * 8, ((FxSet_801211F4 *)D_8001B048)->rect,
                          ((FxSet_801211F4 *)D_8001B048)->count);
            {
                FxSet_801211F4 **t = (FxSet_801211F4 **)(D_802EE460 + j * 4);
                t[8] = (FxSet_801211F4 *)D_8001B048;
            }
        } else {
            portrait_tim_upload_tinted(((FxSet_801211F4 *)D_8001AFD0)[j].image, D_801957E4 + j * 8,
                          ((FxSet_801211F4 *)D_8001AFD0)[j].rect, ((FxSet_801211F4 *)D_8001AFD0)[j].count);
            {
                FxSet_801211F4 **t = (FxSet_801211F4 **)(D_802EE460 + j * 4);
                t[8] = &((FxSet_801211F4 *)D_8001AFD0)[j];
            }
        }
        j++;
    } while (j < 4);

    /* spark polygons: 2 buffers x 3 (hit_fx_prims), grey 0x80, semi-transparent */
    hit_fx_next = 0;
    n = 0;
    do {
        j = 0;
        poly = hit_fx_prims + n * 0x78;
        do {
            ((Spark_801211F4 *)hit_fx_sprites)[j].life = 0;
            SetPolyFT4_maybe(poly);
            SetSemiTrans_maybe(poly, 1);
            SetShadeTex_maybe(poly, 0);
            j++;
            poly[4] = 0x80;
            poly[5] = 0x80;
            poly[6] = 0x80;
            poly += 0x28;
        } while (j < 3);
        n++;
    } while (n < 2);
}

typedef struct HitFx_80121404 {
    s16 kind;
    s16 active;
    u8 pad[56];
} HitFx_80121404;

/* hit_fx_next = 0 and clear field +2 of the three 60-byte records of hit_fx_sprites. */
void hit_fx_clear(void)
{
    s16 i;

    hit_fx_next = 0;
    for (i = 0; i < 3; i++) {
        ((HitFx_80121404 *)hit_fx_sprites)[i].active = 0;
    }
}

void hit_fx_sprite_init(FxSprite *arg0, s32 arg1, s32 arg2)
{
    s32 temp_v1;
    s32 temp_v2;
    u16 temp_v0;
    u16 temp_v0_2;
    FxSet *temp_t0;
    FxTex *var_a1;

    temp_t0 = *(void **)((arg1 * 0x10) + (arg2 * 4) + (u32)D_802EE460);
    if (arg1 < 2) {
        var_a1 = *(void **)((arg1 * 4) + (u32)D_802437B0);
        arg0->tick = 0;
    } else {
        var_a1 = (void *)((arg2 * 8) + (u32)D_801957E4);
        arg0->tick = 0;
    }
    AS(u16, arg0->life_max) = (u16) temp_t0->life_max;
    AS(u16, arg0->w) = (u16) temp_t0->w;
    AS(u16, arg0->h) = (u16) temp_t0->h;
    temp_v1 = AS(s16, temp_t0->w) / 4;
#ifdef PORT_PS1
    arg0->du = (s16)(temp_v1 >> 1);
    arg0->frame = 0;
    if (var_a1->vram_y >= 0x100) {
        arg0->du = (s16)temp_v1;
        arg0->frames = (s16)(0x40 / temp_v1);
        arg0->rows = (s16)(0x100 / (s16)temp_t0->h);
    } else if (var_a1->vram_y == 0x40) {
        arg0->frames = 8;
        arg0->rows = 2;
    } else {
        arg0->frames = 4;
        arg0->rows = 4;
    }
    arg0->row = 0;
#else
    arg0->du = (s16) temp_v1;
    arg0->frame = 0;
    arg0->frames = (s16) (0x40 / temp_v1);
    temp_v2 = (s16) (0x100 / (s16) temp_t0->h);
    arg0->row = 0;
    arg0->rows = (s16) temp_v2;
#endif
    AS(u16, arg0->mode) = (u16) temp_t0->mode;
    temp_v0 = var_a1->vram_x;
    AS(u16, arg0->u) = temp_v0;
    arg0->vram_x = temp_v0;
    temp_v0_2 = var_a1->vram_y;
    AS(u16, arg0->v) = temp_v0_2;
    arg0->vram_y = temp_v0_2;
    arg0->clut_x = (u16) var_a1->clut_x;
    arg0->clut_y = (u16) var_a1->clut_y;
}

s32 fx_replay_record(s16, s32, s32, s32);
s32 hit_fx_spawn(s16, s32, s32, s32);

void hit_fx_spawn_rec(s16 arg0, s32 arg1, s32 arg2) {
    hit_fx_spawn(arg0, 0, arg1, arg2);
    fx_replay_record(arg0, 0, arg1, arg2);
}

s32 fx_sprites_update(s32 a, u8 *b, u8 *c, s32 d);

void hit_fx_sprites_update(s16 a)
{
    fx_sprites_update(3, hit_fx_sprites, hit_fx_prims + ot_active_buffer * 120, a != 0);
}

s32 costume_hit_fx_set_get(s32 a0);
void portrait_tim_upload_tinted_b(s32, s32, void *, void *, s32);

/* Stores in D_802EE490[bank * 2 + slot] a pointer to the 24-byte D_8001AD30 entry selected by costume_hit_fx_set_get
   for the fighter, and calls portrait_tim_upload_tinted_b with it. */
void effects_bind_load_entry(s32 bank, s32 slot, Player *obj)
{
    s32 idx;
    u8 *ent;
    s32 k;
    s32 w;
    s32 h;

    idx = bank + (slot << 1);
    k = costume_hit_fx_set_get(obj->id_costume);
    {
        u8 *b8 = (u8 *)D_8001AD30;
        ent = b8 + k * 24;
    }
    h = *(s16 *)(ent + 0x12);
    w = *(s32 *)ent;
    portrait_tim_upload_tinted_b(idx, w, (void *)(D_801957C4 + (idx << 3)), (void *)(k * 24 + (u8 *)(D_8001AD30 + 0xC)), h);
    {
        u8 *tb = (u8 *)D_802EE490;
        *(s32 *)((slot << 2) + (bank << 3) + tb) = (s32)ent;
    }
}

s32 tag_entrance_flag_get_maybe(void **, s32 *, u8 *, s32);
typedef struct { s16 a; s16 b; u8 pad[56]; } Ent_8012171C;
extern Ent_8012171C hit_fx_sprites_e[] ALIAS("hit_fx_sprites");

/* Copies the D_802EE490 entry (bank a0, slot a1, flag a0 or a0^1) to the pointer table, calls
   tag_entrance_flag_get_maybe, and clears the 3 entries of hit_fx_sprites on failure. */
void effects_bind_entry_and_reset(s32 a0, s32 a1, s32 a2)
{
    s32 flag;
    void **slot;
    u8 *dst;
    s32 ret;
    s16 i;

    flag = a0;
    if (a2 != 0) {
        flag = a0 ^ 1;
    }
    {
        u8 *d0 = (u8 *)D_802EE460;
        dst = d0 + (a0 << 4);
    }
    {
        u8 *tbl = (u8 *)D_802EE490;
        *(s32 *)dst = *(s32 *)((a1 << 2) + (flag << 3) + tbl);
    }
    slot = (void **)((u8 *)D_802437B0 + (a0 << 2));
    *slot = (void *)(D_801957C4 + ((flag + (a1 << 1)) << 3));
    ret = tag_entrance_flag_get_maybe(slot, (s32 *)dst, (u8 *)D_802EE460, flag);
    if (ret != 0 || round_kind == 7) {
        hit_fx_next = 0;
        for (i = 0; i < 3; i++) {
            hit_fx_sprites_e[i].b = 0;
        }
    }
}

void portrait_tim_upload_tinted(s32, u8 *, s16 *, s32);

typedef struct {
    u8 pad0[0x60];
    s32 id;        /* 0x60 */
    u8 pad1[8];
    s16 pos[3];    /* 0x6C */
    s16 arg;       /* 0x72 */
    u8 pad2[4];
} Rec_80121808;    /* 0x78 bytes */

extern const Rec_80121808 D_8001AD30_ro_80121808[] ALIAS("D_8001AD30");

/* Sends two fixed 16-bit rectangles to portrait_tim_upload_tinted with the first two records of D_8001AD30. */
void effects_rects_upload(void)
{
    s16 rect[4];

    rect[0] = 0x280;
    rect[1] = 0x40;
    rect[2] = 0x200;
    rect[3] = 0x200;
    portrait_tim_upload_tinted(D_8001AD30_ro_80121808[0].id, (u8 *)rect, (s16 *)D_8001AD30_ro_80121808[0].pos, D_8001AD30_ro_80121808[0].arg);
    rect[0] = 0x290;
    rect[1] = 0x40;
    rect[2] = 0x280;
    rect[3] = 0x200;
    portrait_tim_upload_tinted(D_8001AD30_ro_80121808[1].id, (u8 *)rect, (s16 *)D_8001AD30_ro_80121808[1].pos, D_8001AD30_ro_80121808[1].arg);
}

void hit_spark_spawn_rec(s16 arg0, s32 arg1) {
    hit_fx_spawn(2, arg0, arg1, 0);
    fx_replay_record(2, arg0, arg1, 0);
}

typedef struct HitFx_801218F4 {
    s16 kind;
    s16 active;
    u8 pad[56];
} HitFx_801218F4;

void fx_replay_rec_init(void);

/* Same clear as hit_fx_clear (hit_fx_next = 0, field +2 of the three 60-byte records of hit_fx_sprites), then
   fx_replay_rec_init. */
void hit_fx_reset(void)
{
    s16 i;

    hit_fx_next = 0;
    for (i = 0; i < 3; i++) {
        ((HitFx_801218F4 *)hit_fx_sprites)[i].active = 0;
    }
    fx_replay_rec_init();
}

void fx_replay_rec_step(void);

void hit_fx_update_rec(void)
{
    fx_sprites_update(3, hit_fx_sprites, (u8 *)((ot_active_buffer * 120) + (u32)hit_fx_prims), 1);
    fx_replay_rec_step();
}

typedef struct {
    s32 pos[3];     /* +0x00 hit point */
    s32 unk_0C;
    u16 pitch;      /* +0x10 */
    u16 yaw;        /* +0x12 */
    u16 power;      /* +0x14 */
    u8 fx_set;      /* +0x16 hit_fx_spawn a0 */
    u8 fx_flags;    /* +0x17 hit_fx_spawn a1 */
} FxReplayRec_801219C4;

typedef struct {
    s32 pos[3];
    s32 pad;   /* +0x0C */
    u16 h[6];  /* +0x10 pitch, yaw, power */
} FxArg_801219C4;

s32 hit_fx_spawn(s16, s32, s32, s32);
void hit_fx_sprites_update(s16 a);

/* Replays the hit effects recorded for the current replay frame, then advances the frame ring and updates the hit
   effects. */
void fx_replay_update(s16 n)
{
    FxArg_801219C4 r;
    FxReplayRec_801219C4 *e;
    s16 cnt;
    u8 *frame;
    s32 n_recs;  /* records of this frame */

    if (n != 0) {
        frame = (u8 *)fx_replay_frame_rd;
        n_recs = frame[3];
        /* frame word: low 24 bits = address of the first record, high byte = record count */
        e = (FxReplayRec_801219C4 *)((*(u32 *)frame & 0xFFFFFF) | ((u32)D_802EE680 & 0xFF000000));
        cnt = n_recs;
        if (n_recs != 0) {
            do {
                r.pos[0] = e->pos[0];
                r.pos[1] = e->pos[1];
                r.pos[2] = e->pos[2];
                r.h[0] = e->pitch;
                r.h[1] = e->yaw;
                r.h[2] = e->power;
                hit_fx_spawn(e->fx_set, e->fx_flags, (s32)&r, 0);
                e++;
                if ((u32)(e - (FxReplayRec_801219C4 *)D_802EE680) >= 40) { /* ring of 40 records */
                    e = (FxReplayRec_801219C4 *)D_802EE680;
                }
                cnt--;
            } while (cnt > 0);
        }
        fx_replay_frame_rd += 4;
        if ((u32)((s32 *)fx_replay_frame_rd - D_802EE4A0) >= 120) { /* ring of 120 frames */
            fx_replay_frame_rd = (s32)D_802EE4A0;
        }
    }
    hit_fx_sprites_update(n);
}

typedef struct {
    s32 w[6];
} Blk_80121B28;
extern Blk_80121B28 D_802EF940_r[][40] ALIAS("D_802EF940"); /* rows of 40 blocks (960 bytes) */
extern Blk_80121B28 D_802EE680_b[] ALIAS("D_802EE680");

#ifndef PORT_CREDITS_TEXT
/* Copies 40 24-byte blocks from D_802EE680 into row arg0 of D_802EF940, then 120 words backwards from the ring
   buffer pointer D_802437C4 (wrapping inside D_802EE4A0) into row arg0 of D_802EEC1C. */
void effects_copy_blocks_and_ring(s16 arg0)
{
    s16 i;
    s32 *ptr;
    s32 *q;
    s16 n;
    s32 v;

    for (i = 0; i < 0x28; i++) {
        D_802EF940_r[arg0][i] = D_802EE680_b[i];
    }
    ptr = (s32 *)D_802437C4;
    q = (s32 *)((u8 *)D_802EEC1C + arg0 * 480);
    n = 0x78;
    do {
        if ((s32)ptr - (s32)D_802EE4A0 < 0) {
            ptr = (s32 *)((u8 *)D_802EE4A0 + 0x1DC);
        }
        v = *ptr;
        ptr = ptr - 1;
        n = n - 1;
        *q = v;
        q = q - 1;
    } while (n > 0);
}

typedef struct {
    s32 w[6];
} Blk_80121C28;
extern Blk_80121C28 D_802EF940_r_80121C28[][40] ALIAS("D_802EF940");
extern Blk_80121C28 D_802EE680_b_80121C28[] ALIAS("D_802EE680");
extern s32 D_802EEA40_r_80121C28[][120] ALIAS("D_802EEA40");

/* Copies 40 24-byte blocks from row arg0 of D_802EF940 into D_802EE680, then 120 words from row arg0 of D_802EEA40
   into D_802EE4A0 and points the ring pointer fx_replay_frame_rd at element 119 - arg1. */
void effects_restore_blocks_and_ring(s16 arg0, s16 arg1)
{
    s16 i;

    for (i = 0; i < 0x28; i++) {
        D_802EE680_b_80121C28[i] = D_802EF940_r_80121C28[arg0][i];
    }
    for (i = 0; i < 0x78; i++) {
        D_802EE4A0[i] = D_802EEA40_r_80121C28[arg0][i];
    }
    fx_replay_frame_rd = (s32)(D_802EE4A0 + (0x77 - arg1));
}
#endif

void fx_replay_rec_init(void) {
    *D_802437C0 = 1;
    D_802437C4 = (s32) D_802EE4A0;
    *fx_replay_rec_wr = (s32) D_802EE680;
    *D_802437CC = 0;
    ((s8 *)D_802EE4A0)[3] = 0;
    D_802EE4A0[0] = (D_802EE4A0[0] & 0xFF000000) | ((s32) D_802EE680 & 0xFFFFFF);
}

typedef struct HitPoint_80121D94 {
    s32 x;      /* +0x00 world position */
    s32 y;      /* +0x04 */
    s32 z;      /* +0x08 */
    s32 pad_0C;
    u16 pitch;  /* +0x10 */
    u16 yaw;    /* +0x12 */
    u16 power;  /* +0x14 */
    u16 pad_16;
} HitPoint_80121D94;

typedef struct FxReplayRec_80121D94 {
    s32 x;      /* +0x00 */
    s32 y;      /* +0x04 */
    s32 z;      /* +0x08 */
    s32 unk_0C;
    u16 pitch;  /* +0x10 */
    u16 yaw;    /* +0x12 */
    u16 power;  /* +0x14 */
    u8 fx_set;  /* +0x16 hit_fx_spawn a0 */
    u8 fx_flags; /* +0x17 hit_fx_spawn a1 */
} FxReplayRec_80121D94;

/* Records a hit effect (point, angles, power, effect set and flags) for the replay, ring of 40 records.
   D_802437C0: recording on; D_802437CC: records this round; D_802437C4: replay frame (byte +3 = records in it);
   fx_replay_rec_wr: write pointer into the ring D_802EE680. arg3 is unused. */
s32 fx_replay_record(s16 fx_set, s32 fx_flags, s32 hit_arg, s32 arg3)
{
    HitPoint_80121D94 *hit;
    FxReplayRec_80121D94 *rec;
    u16 power;

    hit = (HitPoint_80121D94 *)hit_arg;
    if (D_802437C0[0] != 0) {
        if (++D_802437CC[0] <= 40) {
            ((u8 *)D_802437C4)[3]++;
            rec = *(FxReplayRec_80121D94 **)fx_replay_rec_wr;
            rec->x = hit->x;
            rec->y = hit->y;
            rec->z = hit->z;
            rec->pitch = hit->pitch;
            rec->yaw = hit->yaw;
            power = hit->power;
            rec->fx_set = fx_set;
            rec->power = power;
            (*(FxReplayRec_80121D94 **)fx_replay_rec_wr)->fx_flags = fx_flags;
            fx_replay_rec_wr[0] += sizeof(FxReplayRec_80121D94);
            if ((u32)((FxReplayRec_80121D94 *)fx_replay_rec_wr[0] - (FxReplayRec_80121D94 *)D_802EE680) >= 40) {
                fx_replay_rec_wr[0] = (s32)D_802EE680;
            }
        }
    }
}

void fx_replay_rec_step(void)
{
    s32 *p;

    if (D_802437C0[0] != 0) {
        D_802437C4 += 4;
        if (!((u32) ((D_802437C4 - (s32) D_802EE4A0) >> 2) < 0x78)) {
            D_802437C4 = (s32) D_802EE4A0;
            D_802437CC[0] = 0;
        }
        *(u8 *) (D_802437C4 + 3) = 0;
        p = (s32 *) D_802437C4;
        *p = (*p & 0xFF000000) | (fx_replay_rec_wr[0] & 0xFFFFFF);
    }
}

void fx_replay_rec_enabled_clear(void) {
    *D_802437C0 = 0;
}

void fx_replay_rd_set(s32 a0)
{
    s32 t;

    t = D_802437C4 - ((a0 << 16) >> 14);
    fx_replay_frame_rd = t;
    if (t - (s32)D_802EE4A0 < 0) {
        fx_replay_frame_rd = t + 0x1E0;
    }
}

void fx_replay_rec_enabled_set(void) {
    *D_802437C0 = 1;
}

void hit_fx_sprite_init(FxSprite *arg0, s32 arg1, s32 arg2);
void SetPolyFT4_maybe(void *);
void SetSemiTrans_maybe(void *, s32);
void SetShadeTex_maybe(void *, s32);

/* Reset the scatter effect slots of both players (sprites and their polygons). */
void fx_scatter_init_maybe(void)
{
    s16 player;
    s16 i;
    s16 j;
    u8 *base;
    FxSprite *sprite;
    POLY_FT4 *poly;
    u8 *top; /* first slot, holds the shared field +0x28 */

    player = 0;
    top = fx_scatter_slots_maybe;
    base = top;
    fx_scatter_next[0] = 0;
    do {
        i = 0;
        sprite = ((FxScatterSlot *)base)->sprites;
        do {
            hit_fx_sprite_init(sprite, 2, 3);
            i++;
            sprite->life = 0;
            sprite->vz = 0;
            sprite->vy = 0;
            sprite->vx = 0;
            AS(u16, sprite->flip) = 0;
            sprite++;
        } while (i < 6);
        *(u16 *)base = 0;
        ((FxScatterSlot *)base)->vram_x = AS(u16, ((FxScatterSlot *)top)->sprites[0].u);
        j = 0;
        do {
            poly = ((FxScatterSlot *)base)->prims[j];
            i = 0;
            do {
                SetPolyFT4_maybe(poly);
                SetSemiTrans_maybe(poly, 1);
                SetShadeTex_maybe(poly, 1);
                i++;
                poly++;
            } while (i < 6);
            j++;
        } while (j < 2);
        player++;
        base += 0x358;
    } while (player < 2);
}

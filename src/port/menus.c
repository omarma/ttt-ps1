/* Full-resolution copies of menu and HUD strips in 1024x512 PS1 VRAM.
 *
 * 1:1 menu sprites (title, VS, character select, rankings, ending) cannot be halved cleanly:
 * during LoadImage, selected bands are copied at full resolution into free VRAM regions for the
 * active scene, and their E1 / sprite / CLUT commands are redirected to those copies. */
#include "port.h"
#include "port_ps1.h"

#define NO_HALF     0x0800      /* skip the halved copy (first record of the page) */
#define CLUT_ONLY   0x1000      /* CLUT only (E1 not redirected) */
#define POLY_COPY   0x2000      /* read by polygons (menu_poly), not by sprites or E1 */

#define REC(col, row, v0, v1, pcol, prow, v, flags) \
    ((col) + 16 * (row)) | (((pcol) + 16 * (prow)) << 6) | (flags), \
    (v0) | ((v1) << 8), ((v) - (v0)) & 255

#define FLAMES REC(2, 3, 128, 191, 11, 0, 136, POLY_COPY)

u8 menu_act[64];
#define ACT(page) (menu_act[page] * 2)

#define OFF_T 24
#define OFF_V (OFF_T + 2 * (6 * 3 + 1))
#define OFF_VS (OFF_V + 2 * (4 * 3 + 1))
#define OFF_S (OFF_VS + 2 * 5 * 3)
#define OFF_R (OFF_S + 2 * (15 * 3 + 1))
#define OFF_C (OFF_R + 2 * (26 * 3 + 1))
#define OFF_N (OFF_C + 2 * (4 * 3 + 1))
#define OFF_F (OFF_N + 2 * (2 * 3 + 1))

struct menu_data {
    u16 cls[12];
    u16 recs[(OFF_F - OFF_T) / 2 + 1 * 3 + 1];
};

static struct menu_data menu_data = {
    {0, OFF_T, OFF_T, OFF_T, 0, OFF_S, OFF_V, OFF_R, OFF_C, OFF_VS, OFF_N, OFF_F},
    {
#include "menus_lists.h"
    },
};

typedef char check_menu_data_size[sizeof(struct menu_data) <= 2 * 255 ? 1 : -1];
#define REC_AT(off) ((const u16 *)((u8 *)&menu_data + (off)))
#define PAGE_TPAGE(t) (((t) & 15) | ((((t) >> 4) & 1) << 4) | (((t) >> 6) & 0x20))

u32 menu_pick(u32 page)
{
    u32 scene = (u16)D_8024356A, sub = (u16)D_80243580, act = 0, no_half = 0, list;
    if (scene == 4 && sub < 4)
        scene = 6;
    else if (scene == 4 && D_802FE244[0] >= 7)
        scene = 11;
    else if (scene == 8 && sub >= 4)
        scene = 10;
    else if (scene == 5 && port_vs)
        scene = 9;
    if (scene < 12 && (list = menu_data.cls[scene]) != 0) {
        const u16 *r;
        for (r = REC_AT(list); r[0] != 0xFFFF; r += 3) {
            if ((r[0] & 63) == page) {
                act = (u32)((const u8 *)r - (const u8 *)&menu_data);
                no_half = r[0] & NO_HALF;
                break;
            }
        }
    }
    menu_act[page] = (u8)(act / 2);
    return no_half;
}

void menu_copy_sprite(u32 x, u32 end, u32 y, const u16 *src)
{
    u32 page = (((y >> 8) & 3) << 4) | ((x >> 6) & 15), act = ACT(page);
    const u16 *r;
    if (!act)
        return;
    for (r = REC_AT(act); (r[0] & 63) == page; r += 3) {
        u32 v = y & 255, pp;
        if (v < (r[1] & 255) || (r[1] >> 8) < v)
            continue;
        pp = (r[0] >> 6) & 31;
        vram_copy_row(((pp & 15) << 6) | (x & 63), ((v + r[2]) & 255) + ((pp & 16) << 4), (s32)(end - x), src);
    }
}

u32 menu_e1(u32 e1)
{
    u32 act;
    const u16 *r;
    if ((e1 & 0x81F) == 0x1C)
        return (e1 ^ (0x1C ^ 0x14)) & 0xFFFFu;
    act = ACT(PAGE_TPAGE(e1));
    if (!act)
        return 0xFFFFFFFFu;
    r = REC_AT(act);
    if (r[0] & (CLUT_ONLY | POLY_COPY))
        return 0xFFFFFFFFu;
    return (e1 & 0xF7E0u) | ((r[0] >> 6) & 31);
}

u32 menu_sprite_uv(u32 e1, u32 uv)
{
    u32 page, act, v = uv >> 8;
    const u16 *r;
    if ((e1 & 0x81F) == 0x1C)
        return v < 24 ? (uv + (232u << 8)) & 0xFFFFu : 0xFFFFFFFFu;
    page = PAGE_TPAGE(e1);
    act = ACT(page);
    if (!act)
        return 0xFFFFFFFFu;
    for (r = REC_AT(act); (r[0] & 63) == page; r += 3) {
        if (r[0] & (CLUT_ONLY | POLY_COPY))
            continue;
        if (v < (r[1] & 255) || (r[1] >> 8) < v)
            continue;
        return (uv + ((u32)r[2] << 8)) & 0xFFFFu;
    }
    return 0xFFFFFFFFu;
}

u32 menu_clut(u32 c)
{
    u32 cy, cx, page, act;
    const u16 *r;
    if (!(c & 0x8000))
        return 0xFFFFFFFFu;
    cy = (c >> 6) & 1023;
    cx = (c & 63) << 4;
    page = (((cy >> 8) & 3) << 4) | (cx >> 6);
    act = ACT(page);
    if (!act)
        return 0xFFFFFFFFu;
    for (r = REC_AT(act); (r[0] & 63) == page; r += 3) {
        u32 v = cy & 255, pp;
        if (v < (r[1] & 255) || (r[1] >> 8) < v)
            continue;
        pp = (r[0] >> 6) & 31;
        return ((pp & 15) << 2) | ((cx & 63) >> 4) | ((((v + r[2]) & 255) + ((pp & 16) << 4)) << 6);
    }
    return 0xFFFFFFFFu;
}

u32 menu_poly(u32 page, u32 v)
{
    const u16 *r;
    for (r = REC_AT(ACT(page)); (r[0] & 63) == page; r += 3) {
        if (!(r[0] & POLY_COPY))
            continue;
        if (v < (r[1] & 255) || (r[1] >> 8) < v)
            continue;
        return ((r[0] >> 6) & 31) | ((u32)r[2] << 8);
    }
    return 0xFFFFFFFFu;
}

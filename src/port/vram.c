/* From the 1024x1024 VRAM of the System 12 to the 1024x512 of the PS1.
 *
 * In 512x240 with two buffers (boot.c), the framebuffers take (0,0)-(511,479). The two routines of libgpu that talk
 * to the GPU (libgpu_tab[6] = walk, libgpu_tab[8] = dws) move the System 12 pages:
 * - rows 0 and 1 in place (framebuffers, CLUTs 512-767 x 0-255, HUD fonts 768-895 x 0-255), except (896,0) skipped,
 *   backup page (960,256-511), and pages 8..14 + (960,0) halved;
 * - rows 2 and 3 halved in X and Y into 512-1023 x 256-383 and 384-511;
 * - HUD icons (768-831 x 256-279) copied at full resolution into 256-319 x 488-511;
 * - full-resolution menu copies and ending screen capture (menus.c and capture_chain).
 *
 * Each transfer to VRAM in send_row() is atomic (IRQs masked, DMA2 idle and GPU ready), so that the scanline-23
 * callback never puts a DMA list in the middle of one. */
#include "port.h"
#include "ps1_asm.h"

/* Per System 12 page (col + 16 * row):
 * bits 0-4 = PS1 col/row (tpage), bit 5 = +32 in X, bit 6 = +128 in Y,
 * bit 13 = backup page, bit 14 = skipped, bit 15 = in place. */
u16 vram_tab[64];

static int combat_disp_active;

int port_display_is_368(void)
{
    return combat_disp_active;
}

int port_view_width(void)
{
    return combat_disp_active ? 368 : 512;
}

static void fx_slots_select(int combat);

/* Combat data parked right of the 368-wide framebuffers becomes visible again in 512-wide modes: erase it, with the
 * part of the native particle page that the halved layout of the other scenes never writes. */
void port_display_reset(void)
{
    static RECT side = {368, 0, 144, 480}, page15 = {952, 128, 40, 128};

    if (combat_disp_active) {
        DrawSync(0);
        ClearImage(&side, 0, 0, 0);
        ClearImage(&page15, 0, 0, 0);
        DrawSync(0);
    }
    combat_disp_active = 0;
    anims_ps1_vram_drop();
}

/* Called at the head of each frame. The native atlas is in use from match_load() on (sub-state 4), but the loading
 * screen stays displayed, 512 wide, until the first round starts (sub-state 6). */
void port_display_sync(void)
{
    static u8 masked;
    int want = port_vram_combat();

    if (masked) {
        masked = 0;
        GPU_STAT = 0x03000000;
    }
    fx_slots_select(want);
    want = want && (u16)D_80243580 >= 6;
    if (want == combat_disp_active)
        return;
    port_frame_flush();
    if (want) {
        DrawSync(0);
        combat_disp_active = 1;
        static RECT clip368 = {0, 10, 368, 228}, frames = {0, 0, 368, 480};
        GsInitGraph2(368, 240, 4, 1, 0);
        func_8018D2BC(&clip368);
        GsDefDispBuff(0, 0, 0, 240);
        /* libgpu opens a 384-pixel window (2688 GPU clocks) in this mode, which shows the VRAM right of the
         * framebuffer. 245/256 of it = 2572 clocks = 368 pixels; x = 9 aligns it with the 512-wide window, which is
         * in the middle. */
        D_803A81E8[0] = 9;
        D_803A81E8[1] = D_80243D22;
        D_803A81E8[2] = 245;
        D_803A81E8[3] = 240;
        func_8019054C(184, 120);
        func_8018D5BC((D_802434B8 * 23) >> 5);
        /* Loads what the 368-wide mode leaves room for. Until the swap that ends this frame, the video output still
         * shows this area: blank it during the uploads and for the rest of the frame. */
        anims_ps1_match_residents();
        masked = 1;
        GPU_STAT = 0x03000001;
        ClearImage(&frames, 0, 0, 0);   /* the first frame would show the left part of the loading screen */
        anims_ps1_residents_upload();
        if (fx_fire_page_needed())
            stage_textures_load();
        floor_load((u32 *)port_scratch_hi());
        port_shadows_rebuild();         /* the scratch of these loads spans the shadow slots (80108208.c) */
        cd_music_start();               /* the last read is done; heard before the first picture */
    } else {
        display_mode_set(D_802438A8);
        DrawSync(0);
        sound_menu_load();
    }
}

void port_gte_512_push(void)
{
    func_8019054C(256, 120);
    func_8018D5BC(D_802434B8);
}

void port_gte_512_pop(void)
{
    func_8019054C(184, 120);
    func_8018D5BC((D_802434B8 * 23) >> 5);
}

static inline __attribute__((always_inline)) s16 scale_x368(s16 x)
{
    return (s16)((x * 23 + (x >= 0 ? 16 : -16)) >> 5);
}

__attribute__((optimize("O2"))) void port_ui_scale(u32 *p, u32 buf_end)
{
    u32 *prev = 0, *ft4 = (u32 *)(((u32)D_80243550 + 3u) & ~3u);
    u32 cur_tp = 0;

    for (;;) {
        u32 hdr = p[0], next = hdr & 0xFFFFFFu;
        s32 n = (s32)(hdr >> 24);
        if (n) {
            u32 *q = p + 1;
            u32 c = q[0], tp = cur_tp;
            s32 m = n;

            /* Quads: those of the life bars are at the scale already (life_bars.c). */
            if (n == 9 && (c >> 26) == 0x2Cu >> 2) {
                u32 page = p[5];

                if (page & PORT_UI_SCALED) {
                    p[5] = page & ~PORT_UI_SCALED;
                    cur_tp = page >> 16 & 0x1FFu;
                    prev = p;
                    if (next == 0xFFFFFFu)
                        break;
                    p = (u32 *)(0x80000000u | next);
                    continue;
                }
            }

            /* Textured sprites, alone or after a texture page word (TSprt), become horizontally scaled POLY_FT4
             * allocated from the active half of D_802F3D78, so that glyphs, timer digits and round marks scale
             * cleanly to 368x240 with exact 4:3 proportions and zero overlap. */
            if ((c >> 24) == 0xE1u && m >= 4) {
                tp = c;
                q++;
                c = q[0];
                m--;
            }
            if ((c >> 29) == 3 && (c & 0x04000000u) && m == (((c & 0x18000000u) == 0) ? 4 : 3)
                && prev && (u32)ft4 + 40u <= buf_end) {
                u32 xy = q[1], uv = q[2], wh, u1, v1, x0, x1, y0, y1;
                s32 x = (s16)xy;

                cur_tp = tp;
                if (m == 4)
                    wh = q[3];
                else
                    wh = ((c >> 27) & 3) == 1 ? 0x10001u : ((c >> 27) & 3) == 2 ? 0x80008u : 0x100010u;
                x0 = (u16)scale_x368((s16)x);
                x1 = (u16)scale_x368((s16)(x + wh));
                y0 = xy & 0xFFFF0000u;
                y1 = y0 + (wh & 0xFFFF0000u);
                u1 = (uv & 0xFFu) + (wh & 0xFFFFu);
                v1 = ((uv >> 8) & 0xFFu) + (wh >> 16);
                if (u1 > 255u)
                    u1 = 255u;
                if (v1 > 255u)
                    v1 = 255u;
                ft4[0] = (9u << 24) | next;
                ft4[1] = (c & 0x03FFFFFFu) | 0x2C000000u;
                ft4[2] = y0 | x0;
                ft4[3] = uv;
                ft4[4] = y0 | x1;
                ft4[5] = ((tp & 0x1FFu) << 16) | (uv & 0xFF00u) | u1;
                ft4[6] = y1 | x0;
                v1 <<= 8;
                ft4[7] = v1 | (uv & 0xFFu);
                ft4[8] = y1 | x1;
                ft4[9] = v1 | u1;
                *prev = (*prev & 0xFF000000u) | ((u32)ft4 & 0xFFFFFFu);
                prev = ft4;
                ft4 += 10;
                if (next == 0xFFFFFFu)
                    break;
                p = (u32 *)(0x80000000u | next);
                continue;
            }
            q = p + 1;
            while (n > 0) {
                u32 cmd = ((u8 *)q)[3];
                s32 sz = 1;
                u32 cls = cmd >> 5;
                if (cls == 1) {
                    s32 nv = 3 + (s32)((cmd >> 3) & 1);
                    u32 g = (cmd >> 4) & 1, t = (cmd >> 2) & 1;
                    u32 step = 1 + g + t;
                    s32 k = nv;
                    u32 *v = q + 1;

                    do {
                        s32 x = ((s16 *)v)[0];

                        k--;
                        ((s16 *)v)[0] = scale_x368((s16)x);
                        v += step;
                    } while (k != 0);
                    if (t)
                        cur_tp = *(u16 *)((u8 *)q + (g << 2) + 18) & 0x1FFu;
                    sz = 1 + nv * (s32)step - (s32)g;
                } else if (cls == 3) {
                    u32 tex = (cmd >> 2) & 1;
                    u32 var_sz = ((cmd & 0x18) == 0);
                    s16 x = ((s16 *)(q + 1))[0];
                    s16 x0 = scale_x368(x);
                    ((s16 *)(q + 1))[0] = x0;
                    if (!tex && var_sz) {
                        s16 w = ((s16 *)(q + 2))[0];
                        ((s16 *)(q + 2))[0] = (s16)(scale_x368((s16)(x + w)) - x0);
                    }
                    sz = 2 + (s32)tex + (s32)var_sz;
                } else if (cls == 2) {
                    sz = (cmd & 8) ? n : ((cmd & 0x10) ? 4 : 3);
                } else if (cls == 4) {
                    sz = 4;
                } else if (cls == 5) {
                    sz = n;
                } else if (cls == 6) {
                    sz = 3;
                } else if (cmd == 0xE1u) {
                    cur_tp = q[0] & 0x1FFu;
                    sz = 1;
                } else if (cmd == 2) {
                    sz = 3;
                }
                q += sz;
                n -= sz;
            }
        }
        prev = p;
        if (next == 0xFFFFFFu)
            break;
        p = (u32 *)(0x80000000u | next);
    }
    D_80243550 = (u32)ft4;
}

void port_scale_ui_ot(u32 *ui_ot_head, u32 *bg_ot_head)
{
    u32 buf_end = port_ui_base() + port_ui_size() - (port_ui_round() ? PORT_UI_KEPT : 0);
    port_ui_scale(ui_ot_head, buf_end);
    port_ui_scale(bg_ot_head, buf_end);
    port_ui_link();
}

/* Combat uses the native 1 MiB hit-FX slots (below). The other scenes that replay fights (scene 8, staff roll) still
 * use the halved System 12 layout, where these slots would overwrite fighter textures: they keep the original ones
 * (all Y >= 256), which is how the effect code tells them apart. */
static void fx_slots_select(int combat)
{
    /* Native 1 MiB combat hit-FX slots: halved 4-bit 32x32 frames (all Y < 256), CLUTs at Y = 504.
     * Page 15 (960,0) belongs to the particles (fx_tpages[0]), uploaded by stage_textures_load after these
     * sheets: no slot there. Page 14 (896,0) holds sheets 0 and 2: vram_tim_list_load moves its fire. */
    static u32 orig[16];
    static s8 current = -1;
    u16 *c4 = (u16 *)D_801957C4;
    u16 *e4 = (u16 *)D_801957E4;
    u32 i;

    if (current == combat)
        return;
    if (current < 0)
        for (i = 0; i < 8; i++) {
            orig[i] = D_801957C4[i];
            orig[8 + i] = D_801957E4[i];
        }
    current = (s8)combat;
    if (!combat) {
        for (i = 0; i < 8; i++) {
            D_801957C4[i] = orig[i];
            D_801957E4[i] = orig[8 + i];
        }
        return;
    }
    for (i = 0; i < 4; i++) {
        c4[i * 4 + 0] = (u16)(i * 16);
        c4[i * 4 + 1] = 504;
        c4[i * 4 + 2] = (u16)(512 + i * 64);
        c4[i * 4 + 3] = 128;
        e4[i * 4 + 0] = (u16)(64 + i * 16);
        e4[i * 4 + 1] = 504;
    }
    e4[0 * 4 + 2] = 896; e4[0 * 4 + 3] = 0;
    e4[1 * 4 + 2] = 640; e4[1 * 4 + 3] = 64;
    e4[2 * 4 + 2] = 896; e4[2 * 4 + 3] = 128;
    e4[3 * 4 + 2] = 512; e4[3 * 4 + 3] = 64;
}

int port_vram_combat(void)
{
    return (u16)D_8024356A == 4 && (u16)D_80243580 >= 4;
}

void vram_init(void)
{
    u32 c;
    for (c = 0; c < 16; c++) {
        u32 k = c - 8;
        u32 half = ((k >> 1) & 1) | (k >= 4 ? 0x40 : 0) | ((c & 1) << 5);
        vram_tab[c] = c == 14 ? 0xC000 : c == 15 ? (u16)(0x0E | half) : 0x8000;
        vram_tab[16 + c] = c == 15 ? 0x2000 : c >= 8 ? (u16)(0x0E | half) : 0x8000;
        vram_tab[32 + c] = (u16)((0x18 + (c >> 1)) | ((c & 1) << 5));
        vram_tab[48 + c] = (u16)((0x58 + (c >> 1)) | ((c & 1) << 5));
    }
}

/* Undo log of the words changed by the last walk: [0] end pointer (0 if empty), then (addr, old, new). The longest
 * one, in the menus, takes 5.2 of its 6 KiB; it stays empty in the matches. */
#define LOG_WORDS (0x1800 / 4)
u32 vram_log[LOG_WORDS];
u32 vram_log_peak;
/* Current texture bit depth (0 = 4-bit, 1 = 8-bit), inferred from the most recent CLUT upload. */
u32 vram_depth;

#define PAGE_TPAGE(t) (((t) & 15) | ((((t) >> 4) & 1) << 4) | (((t) >> 6) & 0x20))

/* Translate a System 12 (x, y) coordinate to PS1 VRAM. Returns 0 (halved), 2 (in place), or 3 (skipped). */
static inline u32 map_xy(u32 *px, u32 *py)
{
    u32 x = *px, y = *py;
    u32 e = vram_tab[(((y >> 8) & 3) << 4) | ((x >> 6) & 15)];
    if (e & 0x2000) {
        *px = ((x >> 1) & 7) + (((y >> 6) & 3) << 3) + 480;
        *py = ((y >> 1) & 31) + 480;
        return 0;
    }
    if (e >> 14)
        return e >> 14;
    *px = ((e & 15) << 6) | ((x & 63) >> 1) | (e & 0x20);
    *py = ((e & 0x10) << 4) + ((y & 255) >> 1) + ((e & 0x40) << 1);
    return 0;
}

static inline void write16(u32 **logp, void *a, u32 v)
{
    u32 *log = *logp;
    if (!log) {
        *(u16 *)a = (u16)v;
        return;
    }
    if (log < vram_log + LOG_WORDS - 3) {
        u32 *w = (u32 *)((u32)a & ~3u);
        log[0] = (u32)w;
        log[1] = *w;
        *(u16 *)a = (u16)v;
        log[2] = *w;
        *logp = log + 3;
    }
}

static inline s32 poly_words(u32 cmd)
{
    s32 nv = 3 + ((cmd >> 3) & 1);
    s32 n = nv + 1;
    if (cmd & 0x10)
        n += nv - 1;
    if (cmd & 4)
        n += nv;
    return n;
}

/* Capture of the screen in the credits (MoveImage 512x480 from (0,0) to (0,512)): reduced by the GPU with four
 * 15-bit quads. */
#define CAP_TAG(n, k) ((u32)(capture_chain + (k)) - 0x80000000u + ((u32)(n) << 24))
#define CAP_XY(x, y)  (((u32)(y) << 16) | (u32)(x))
#define CAP_QUAD(k, x, y, h, v, tp) \
    CAP_TAG(9, (k) + 10), 0x2D808080u, CAP_XY(x, y), 0u, CAP_XY((x) + 128, y), ((u32)(tp) << 16) | 255u, \
    CAP_XY(x, (y) + (h)), (u32)(v) << 8, CAP_XY((x) + 128, (y) + (h)), ((u32)(v) << 8) | 255u
#define CAP_HEAD \
    CAP_TAG(6, 7), 0x02000000u, CAP_XY(512, 256), CAP_XY(256, 240), \
    0xE3000000u | (256u << 10) | 512u, 0xE4000000u | (495u << 10) | 767u, 0xE5000000u
#define CAP_QUADS \
    CAP_QUAD(7, 512, 256, 128, 255, 0x100), CAP_QUAD(17, 640, 256, 128, 255, 0x104), \
    CAP_QUAD(27, 512, 384, 112, 224, 0x110), CAP_QUAD(37, 640, 384, 112, 224, 0x114)
#define CAP_LAST 37

static u32 capture_chain[7 + 4 * 10] = {CAP_HEAD, CAP_QUADS};

static void walk_packet(u32 *hdr, u32 *q, s32 n, u32 **log, u32 *last_e1)
{
    while (n > 0) {
        u32 cmd = ((u8 *)q)[3];
        s32 sz = 1;
        switch (cmd >> 5) {
        case 1: {
            u32 quad = (cmd >> 3) & 1, g = (cmd >> 4) & 1;
            if (cmd & 4) {
                u16 tp = *(u16 *)((u8 *)q + (g << 2) + 18);
                if (tp & 0x8000) {
                    sz = 7 + 2 * (s32)quad + (g ? 2 + (s32)quad : 0);
                    break;
                }
            }
            {
                s32 nv = 3 + (s32)quad, k;
                u32 step = 8 + 4 * g;
                u8 *a;
                u32 e, tp, add, c;
                sz = nv + 1 + (g ? nv - 1 : 0);
                if (!(cmd & 4))
                    break;
                sz += nv;
                a = (u8 *)q + step;
                if (*(u16 *)(a + 10) & 0x8000)
                    break;
                c = menu_clut(*(u16 *)((u8 *)q + 10));
                if (c != 0xFFFFFFFFu)
                    write16(log, (u8 *)q + 10, c);
                tp = *(u16 *)(a + 10);
                e = vram_tab[PAGE_TPAGE(tp)];
                c = 0xFFFFFFFFu;
                if (menu_act[PAGE_TPAGE(tp)])
                    c = menu_poly(PAGE_TPAGE(tp), ((u8 *)q)[9]);
                if (c != 0xFFFFFFFFu) {
                    e = c & 0x1F;
                    add = c & 0xFF00;
                } else if (e >> 14) {
                    break;
                } else {
                    add = ((e & 0x20) ? 0x80u >> ((tp >> 7) & 3) : 0) | ((e & 0x40) << 9);
                }
                write16(log, a + 10, (tp & 0xF7E0) | (e & 0x1F) | (*log ? 0 : 0x8000));
                a = (u8 *)q + 8;
                for (k = 0; k < nv; k++, a += step) {
                    u32 uv = *(u16 *)a;
                    if (c == 0xFFFFFFFFu)
                        uv = ((uv >> 9) << 8) | ((uv & 0xFF) >> 1);
                    write16(log, a, uv + add);
                }
            }
            break;
        }
        case 2:
            sz = (cmd & 8) ? n : ((cmd & 0x10) ? 4 : 3);
            break;
        case 3: {
            u32 tex = (cmd >> 2) & 1;
            if (!*log) {
                sz = n;
                break;
            }
            sz = 2 + (s32)tex + ((cmd & 0x18) ? 0 : 1);
            if (tex) {
                u32 v = menu_sprite_uv(*last_e1, *(u16 *)((u8 *)q + 8));
                if (v != 0xFFFFFFFFu)
                    write16(log, (u8 *)q + 8, v);
                v = menu_clut(*(u16 *)((u8 *)q + 10));
                if (v != 0xFFFFFFFFu)
                    write16(log, (u8 *)q + 10, v);
            }
            break;
        }
        case 4: {
            u32 x, y, kind;
            if (!*log) {
                sz = n;
                break;
            }
            sz = 4;
            if (n == 4 && q[1] == 0 && q[2] == (512u << 16) && q[3] == ((480u << 16) | 512u)) {
                capture_chain[CAP_LAST] = (9u << 24) | (hdr[0] & 0xFFFFFFu);
                write16(log, hdr, (u32)capture_chain & 0xFFFFu);
                write16(log, (u16 *)hdr + 1, ((u32)capture_chain >> 16) & 0xFFu);
                break;
            }
            x = ((u16 *)q)[2];
            y = ((u16 *)q)[3];
            kind = map_xy(&x, &y);
            write16(log, (u16 *)q + 2, x);
            write16(log, (u16 *)q + 3, y);
            x = ((u16 *)q)[4];
            y = ((u16 *)q)[5];
            map_xy(&x, &y);
            write16(log, (u16 *)q + 4, x);
            write16(log, (u16 *)q + 5, y);
            if (kind == 0) {
                write16(log, (u16 *)q + 6, (((u16 *)q)[6] + 1) >> 1);
                write16(log, (u16 *)q + 7, (((u16 *)q)[7] + 1) >> 1);
            }
            break;
        }
        case 5:
            sz = n;
            break;
        case 6:
            sz = 3;
            break;
        case 7:
            if (!*log)
                break;
            if (cmd == 0xE1) {
                u32 v;
                *last_e1 = q[0];
                v = menu_e1(q[0]);
                if (v != 0xFFFFFFFFu)
                    write16(log, q, v);
            } else if (cmd == 0xE2) {
                u32 l = *last_e1, w = q[0], e = vram_tab[PAGE_TPAGE(l)], v;
                if (e >> 14)
                    break;
                v = 0xE2000000u | (((w & 0x1F) >> 1) | 0x10) | (((((w >> 5) & 0x1F) >> 1) | 0x10) << 5)
                    | (((w >> 11) & 0x0F) << 10) | (((w >> 16) & 0x0F) << 15);
                if (e & 0x20)
                    v |= (16u >> ((l >> 7) & 3)) << 10;
                if (e & 0x40)
                    v |= 0x80000u;
                write16(log, q, v & 0xFFFFu);
                write16(log, (u8 *)q + 2, v >> 16);
            }
            break;
        default:
            if (cmd == 2)
                sz = 3;
            break;
        }
        q += sz;
        n -= sz;
    }
}

void port_srcx(void *start, void *end, int words)
{
    u32 *log = 0, e1 = 0;
    u32 *p;
    for (p = (u32 *)start; p < (u32 *)end;) {
        s32 n = words ? words : poly_words(((u8 *)p)[7]);
        walk_packet(p, p + 1, n, &log, &e1);
        p += n + 1;
    }
}

int walk(u32 *list)
{
    u32 *base = vram_log + 2, *log = (u32 *)vram_log[0], *p = list, e1 = 0;

    if (!log)
        log = base;
    while (log != base) {
        u32 *w;
        log -= 3;
        w = (u32 *)log[0];
        if (log[2] == *w)
            *w = log[1];
    }

    /* The last frame of a match is sent once the scene has changed: it is laid out for the match all the same, and the
     * log would overwrite the packets of its scenery (decor.c). */
    if (combat_disp_active || port_vram_combat()) {
        vram_log[0] = (u32)base;
        return _cwc(list);
    }

    for (;;) {
        u32 hdr = p[0], next = hdr & 0xFFFFFFu;
        s32 n = (s32)(hdr >> 24);
        if (n) {
            u32 *q = p + 1, cmd = ((u8 *)q)[3];
            if ((cmd & 0xE4) != 0x24 || !(*(u16 *)((u8 *)q + ((cmd & 0x10) >> 2) + 18) & 0x8000)
                || n != (s32)(7 + 2 * ((cmd >> 3) & 1) + ((cmd & 0x10) ? 2 + ((cmd >> 3) & 1) : 0)))
                walk_packet(p, q, n, &log, &e1);
        }
        if (next == 0xFFFFFFu)
            break;
        p = (u32 *)(0x80000000u | next);
    }

    vram_log[0] = (u32)log;
    {
        u32 used = (u32)(log - base);
        if (used > vram_log_peak)
            vram_log_peak = used;
    }
    return _cwc(list);
}

static inline u32 pack_texels(const u16 *src, u32 depth)
{
    u32 a = src[0], b = src[1];
    if (depth == 0)
        return (a & 0xF) | ((a >> 4) & 0xF0) | ((b & 0xF) << 8) | ((b << 4) & 0xF000);
    if (depth == 1)
        return (a & 0xFF) | ((b & 0xFF) << 8);
    return a;
}

/* Waits for a bit of the status, interrupts off. A console raises both at once: bit 28 (FIFO empty) is 1 while an upload
 * waits for its data. The PS1 emulator of the PSP keeps it at 0 there: a bit that does not come is no longer awaited. */
static void gpu_wait(u32 bit)
{
    static u32 given_up;
    u32 k = 0x40000;

    while (!((GPU_STAT | given_up) & bit))
        if (--k == 0)
            given_up |= bit;
}

static void send_row(u32 dx, u32 dy, s32 n, const u16 *src, s32 halved, u32 depth)
{
    u32 w, sr = irq_off(), k = 0x200000;

    while (DMA2_CHCR & 0x01000000u)
        if (--k == 0)
            DMA2_CHCR = 0;              /* a transfer that never ends is given up */
    gpu_wait(0x04000000u);
    GPU_DATA = 0xA0000000u;
    GPU_DATA = (dy << 16) | dx;
    GPU_DATA = 0x10000u | (u32)n;
    do {
        if (!(GPU_STAT & 0x10000000u))
            gpu_wait(0x10000000u);
        w = src[0] | ((u32)src[1] << 16);
        if (halved) {
            w = pack_texels(src, depth);
            src += 2;
            w |= pack_texels(src, depth) << 16;
        }
        GPU_DATA = w;
        src += 2;
        n -= 2;
    } while (n > 0);
    irq_restore(sr);
}

void vram_copy_row(u32 dx, u32 dy, s32 n, const u16 *src)
{
    send_row(dx, dy, n, src, 0, 0);
}

void port_vram_upload_half4(u32 dx, u32 dy, s32 w, s32 h, const u16 *src)
{
    s32 y;
    s32 nw = (w + 1) >> 1;
    GPU_STAT = 0x04000000u;
    GPU_DATA = 0x01000000u;
    for (y = 0; y < h; y += 2)
        send_row(dx, dy + (u32)(y >> 1), nw, src + y * w, 1, 0);
}

u8 vram_raw;                                /* the uploads are laid out for the PS1 (flat_floor.c) */

int dws(RECT *r, u32 *data)
{
    u32 x0 = (u16)r->x, y = (u16)r->y, w = (u16)r->w, h = (u16)r->h, yend, depth;
    const u16 *row = (const u16 *)data;

    if (port_vram_combat() && y < 512)
        return func_80189950(r, data);
    if (movie_on | vram_raw)
        return func_80189950(r, data);
    if (h == 1 && (w == 16 || w == 256))
        vram_depth = (w == 256);
    depth = vram_depth;
    if (x0 & 0x8000) {
        depth = (x0 >> 13) & 3;
        x0 &= 0x3FF;
    }
    yend = y + h;
    GPU_STAT = 0x04000000u;
    GPU_DATA = 0x01000000u;
    for (; y < yend; y++, row += w) {
        u32 x, end;
        for (x = x0; x < x0 + w; x = end) {
            u32 dx = x, dy = y, kind;
            end = (x | 63) + 1;
            if (end >= x0 + w)
                end = x0 + w;
            if ((x >> 6) == 12 && y - 256 < 24)
                send_row(x - 512, y + 232, (s32)(end - x), row + (x - x0), 0, 0);
            kind = map_xy(&dx, &dy);
            if (menu_pick((((y >> 8) & 3) << 4) | ((x >> 6) & 15)))
                kind = 3;
            if (kind == 2)
                send_row(dx, dy, (s32)(end - x), row + (x - x0), 0, 0);
            else if (kind == 0 && !(y & 1))
                send_row(dx, dy, (s32)((end - x + 1) >> 1), row + (x - x0), 1, depth);
            menu_copy_sprite(x, end, y, row + (x - x0));
        }
    }
    return 0;
}

void port_addprim(void *ot, void *prim)
{
    if (!port_vram_combat()) {
        u32 cmd = ((u8 *)prim)[7];
        if ((cmd >> 5) == 1 && (cmd & 4))
            port_srcx(prim, (u32 *)((u8 *)prim + 1), 0);
    }
    AddPrim(ot, prim);
}

#ifndef PORT_NO_STAGE
void port_stage_packet(int old_idx, int new_idx)
{
    u32 *p = stage_packets + old_idx;
    s32 words = new_idx - old_idx - 1;
    port_srcx(p, (u32 *)((u8 *)p + 1), words);
    p = (u32 *)((u8 *)p + 0xFA00);
    port_srcx(p, (u32 *)((u8 *)p + 1), words);
}
#endif

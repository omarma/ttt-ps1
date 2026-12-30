/* Menu of the modes, after Start on the title: ARCADE, VS BATTLE, 1 ON 1, 1 ON 1 VS, OPTIONS.
 *
 * It looks and moves like the main menu of the PS2 game: the title stays on, the modes turn below it like a wheel, the
 * chosen one in the middle, on a band of light and between two arrows. Without a touch for 8 seconds, back to the title.
 * The PS2's other modes are not in this port, and are not shown. Only the letters and the sounds of the arcade are used.
 * Left or Right, whatever the mode and whoever presses, turns PAIR PLAY on or off: the same option as in the service
 * menu. PAIR PLAY MODE is written under the logo when it is on, dark when the mode in the middle is played without it.
 *
 * Scene 14, reached from the title, which stays on, or from elsewhere the way the title is (scene_set_via_logo), which
 * loads its picture. The whole file is linked in the overlay of the title screen, whose picture it also draws. */
#include "port.h"

extern u32 ui_ot, D_80243550;       /* UI ordering table (8 entries, the last in front), next free primitive */
extern u8 D_803A6370[], D_803A5388[];
extern u16 pad_held_maybe[], pad_pressed[];     /* a word a player */
extern u16 D_80243834[];            /* free play */
extern s16 D_80243522[];
extern u8 port_mode_sides;
extern u8 D_802430B2[], D_802FE218[];          /* scene before this one, state of the game (0: 1 = demonstration) */

void sound_stop_all(s32 a);
void sound_start_play(void);
void sound_slot_play(s32 id, s32 a);
void ui_images_load(void);
void text_glyph_table_init(void);
void scene_set_via_logo(s8 scene);
s32 game_start(s32 mode, s32 sides);
s32 credit_use(s32 player);
void *add_quad_prim4(u32 ot, u32 prim, s32 rgbc, u32 xy, u32 wh);
#define MODES_ENTRY mode_menu_update__ovl   /* `mode_menu_update` is the resident thunk that loads the overlay */

#define PAD_START   0x8000
#define PAD_UP      0x2000
#define PAD_DOWN    0x1000
#define PAD_SIDES   0x0C00          /* Left and Right */
#define PAD_OK      0x83E0          /* Start and the five buttons */
#define BTN_SELECT  0x0001          /* of the PS1 pad */
extern u16 D_80243576, D_802434BE, D_80243578[];    /* PAIR PLAY: the option, in use, pairs of controls more (fake_h8.c) */
extern u8 D_803A66BB[], D_802430B2[];           /* options of the game, 12 = PAIR PLAY (service.c); scene before this one */
extern s32 D_80243BE0[2], D_80243BE8[2];        /* by side: first of its two seats, bit mask of those that play */

enum { MODE_ARCADE, MODE_VS, MODE_ONE, MODE_ONE_VS, MODE_OPTIONS, MODES };
static const struct {
    const char *name;
    u8 palette, r, g, b;            /* of the letters of the announcements */
    u8 rules;
} mode[MODES] = {
    {"ARCADE", 13, 128, 128, 128, RULES_TEAM},
    {"VS BATTLE", 16, 150, 110, 140, RULES_VS},
    {"1 ON 1", 16, 150, 110, 140, RULES_ONE},
    {"1 ON 1 VS", 16, 150, 110, 140, RULES_ONE_VS},
    {"OPTIONS", 16, 128, 128, 128, 0},
};

/* Lines of the PS2, 448 on the screen; the middle row is between 353 and 380. */
#define LINE(y)     ((y) * 15 / 28)
#define ROW_TOP     357
#define ROW_PITCH   26
#define SLIDE_SPEED 4
#define HOLD_FRAMES 18
#define IDLE_FRAMES 480
#define PAIR_FRAMES 3               /* from Left or Right to the change */

static u8 mm_row, mm_wait, mm_band, mm_select, mm_rise, mm_pair;
static u16 mm_last;                 /* PAIR PLAY has just changed: 1 and what was held then, 0 = no */
static s8 mm_slide;
static u16 mm_blink, mm_idle;

struct glyph {
    u8 ch, u, v, pad;
    u16 tpage;
    u8 w, pad7;
};

static void prim_add(u32 *p, u32 words, u32 entry)
{
    u32 *ot = (u32 *)ui_ot + entry;

    p[0] = words << 24 | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)p & 0xFFFFFF);
    D_80243550 = (u32)(p + words + 1);
}

/* What the two masks over the wheel leave of a line, in 64ths. */
static s32 mask_at(s32 y)
{
    s32 a = y < 354 ? (y - 315) * 64 / 39 : y > 380 ? (419 - y) * 64 / 39 : 64;

    return a < 0 ? 0 : a;
}

static const struct glyph *glyph_find(u32 ch)
{
    const struct glyph *g = (const struct glyph *)D_803A6370;
    s32 i;

    for (i = 0; i < 0x2E; i++)
        if (g[i].ch == ch)
            return &g[i];
    return 0;
}

/* The letters at half their size, as draw_text_scaled; top: line of the PS2. */
static void name_draw(u32 m, s32 top)
{
    const char *s;
    const struct glyph *g;
    s32 width = 0, x, y = LINE(top), a = mask_at(top), b = mask_at(top + 18);
    u32 light[2];

    if (a == 0 && b == 0)
        return;
    light[0] = (mode[m].b * a >> 6) << 16 | (mode[m].g * a >> 6) << 8 | mode[m].r * a >> 6;
    light[1] = (mode[m].b * b >> 6) << 16 | (mode[m].g * b >> 6) << 8 | mode[m].r * b >> 6;
    for (s = mode[m].name; *s; s++) {
        g = glyph_find((u8)*s);
        width += g ? g->w / 2 : 15;
    }
    x = 256 - width / 2;
    for (s = mode[m].name; *s; s++) {
        u32 *p = (u32 *)D_80243550, uv;

        g = glyph_find((u8)*s);
        if (!g) {
            x += 15;
            continue;
        }
        uv = g->v << 8 | g->u;
        p[1] = 0x3C000000 | light[0];
        p[2] = (u32)y << 16 | (u32)x;
        p[3] = (u32)((mode[m].palette + 0xDE) << 6 | 0x30) << 16 | uv;
        p[4] = light[0];
        p[5] = (u32)y << 16 | (u32)(x + 20);
        p[6] = (u32)g->tpage << 16 | (uv + 0x28);
        p[7] = light[1];
        p[8] = (u32)(y + 10) << 16 | (u32)x;
        p[9] = uv + (0x14 << 8);
        p[10] = light[1];
        p[11] = (u32)(y + 10) << 16 | (u32)(x + 20);
        p[12] = uv + (0x14 << 8) + 0x28;
        prim_add(p, 12, 6);
        x += g->w / 2;
    }
}

/* Half of the band of light behind the chosen mode: from black at the edge of the screen to the middle. */
static void band_draw(s32 edge)
{
    u32 *p = (u32 *)D_80243550;
    u32 v = mm_band * 0xC0 >> 7, light = (u32)(mm_band * 0xFF >> 7) << 16 | v << 8 | v;

    p[1] = 0x38000000;
    p[2] = (u32)LINE(353) << 16 | (u32)edge;
    p[3] = light;
    p[4] = (u32)LINE(353) << 16 | 256;
    p[5] = 0;
    p[6] = (u32)LINE(380) << 16 | (u32)edge;
    p[7] = light;
    p[8] = (u32)LINE(380) << 16 | 256;
    prim_add(p, 8, 5);
}

static void arrow_draw(s32 base, s32 point)
{
    u32 *p = (u32 *)D_80243550;

    p[1] = 0x20000000 | 0x30C0F8;
    p[2] = 192u << 16 | (u32)base;
    p[3] = 201u << 16 | (u32)base;
    p[4] = 196u << 16 | (u32)point;
    prim_add(p, 4, 6);
}

/* The picture of the title is four tiles side by side: the logo, on black. The arcade has a second one for PAIR PLAY, the
 * same logo 16 lines higher with PAIR PLAY MODE under it. Here the first one does for both, moved up, and only these
 * twelve lines of the second one are kept, below the framebuffers: they come and go without the disc. */
#define TILES       4
#define TILE_W      0x80
#define TITLE_Y     10
#define TITLE_H     228
#define PAIR_RISE   16
#define PAIR_LINE   137             /* of the second picture */
#define PAIR_H      12
#define PAIR_END    36              /* width in the last tile: next comes TM */
#define PAIR_Y      496             /* in VRAM; the CLUT is the line after */
#define PAIR_LIGHT  0x808080

s32 tim_load_from_archive(s32 archive, u16 id, s32 file, s16 x, s16 y, s16 dx, s16 dy, u16 clut_y, u8 mode);
s32 rom_read_sync(u32 dest, u32 addr, s32 len);
s32 draw_lock_set(s32 on);
extern struct {
    struct {
        u32 addr, size;
    } *files;
    s32 count;
} archive_dir_rom[];

void logo_title_images_load(void)
{
    RECT r = {0, PAIR_Y + PAIR_H, 256, 1};
    u8 *buf = port_scratch_lo();
    u16 *clut = (u16 *)buf;
    s32 i;

    draw_lock_set(1);
    DrawSync(0);
    for (i = 0; i < TILES; i++)
        tim_load_from_archive(0x23, (u16)i, 0x30 + i, (s16)(i * 0x40), 0x200, 0, 0, 0, 1);
    tim_load_from_archive(0x23, 8, 0x19, 0, 0x300, 0, 0xCC, 1, 0);
    tim_load_from_archive(0x24, 9, 0x29, 0x80, 0x300, 0, 0xCC, 2, 0);
    for (i = 0; i < 4; i++)
        tim_load_from_archive(0x24, (u16)(0x12 + i), 0x3E + i, (s16)(0x100 + i * 0x40), 0x200, 0, 0, 4, 0);

    /* TIM of 8 bits: the 256 colours, the same for the four, at 0x14 and the pixels at 0x220. */
    vram_raw = 1;
    rom_read_sync((u32)buf, archive_dir_rom[0x24].files[0x3A].addr + 0x14, 0x200);
    for (i = 0; i < 256; i++)
        if (clut[i] == 1)               /* the black around the letters: not drawn */
            clut[i] = 0;
    LoadImage(&r, (u32 *)buf);
    DrawSync(0);
    r.y = PAIR_Y;
    r.w = TILE_W / 2;
    r.h = PAIR_H;
    for (i = 0; i < TILES; i++, r.x += TILE_W / 2) {
        rom_read_sync((u32)buf, archive_dir_rom[0x24].files[0x3A + i].addr + 0x220 + PAIR_LINE * TILE_W, PAIR_H * TILE_W);
        LoadImage(&r, (u32 *)buf);
        DrawSync(0);
    }
    vram_raw = 0;
    draw_lock_set(0);
}

static void sprite_draw(u32 tpage, u32 light, s32 x, s32 y, u32 clut_uv, u32 w, u32 h)
{
    u32 *p = (u32 *)D_80243550;

    p[1] = 0xE1000200 | tpage;
    p[2] = 0x64000000 | light;
    p[3] = (u32)y << 16 | (u32)x;
    p[4] = clut_uv;
    p[5] = h << 16 | w;
    prim_add(p, 5, 0);
}

/* Picture `id` of the table, without its first lines. */
static void picture_draw(u32 id, s32 x, s32 y, u32 cut)
{
    const u8 *d = D_803A5388 + id * 0x14;

    sprite_draw(*(const u16 *)(d + 12), 0x808080, x, y, (u32)*(const u16 *)(d + 18) << 16 | (d[2] + cut) << 8 | d[0],
        *(const u16 *)(d + 8), *(const u16 *)(d + 10) - cut);
}

/* The title, without what is written at the bottom: `rise` lines higher, and PAIR PLAY MODE in that light (0: not there). The
 * last one added is drawn first. */
static void title_draw(s32 rise, u32 light)
{
    s32 i;

    for (i = 0; i < TILES && light; i++)
        sprite_draw(0x90 + (u32)i, light, i * TILE_W, TITLE_Y + PAIR_RISE + PAIR_LINE - rise,
            (u32)(PAIR_Y + PAIR_H) << 22 | (PAIR_Y & 255) << 8, i == TILES - 1 ? PAIR_END : TILE_W, PAIR_H);
    if (rise)                           /* the black of the picture, under it: in lines of 480 */
        D_80243550 = (u32)add_quad_prim4(ui_ot, D_80243550, 0x60000008, (u32)(TITLE_Y + TITLE_H - rise) << 17,
            (u32)rise << 17 | 512);
    for (i = 0; i < TILES; i++)
        picture_draw((u32)i, i * TILE_W, TITLE_Y, (u32)rise);
}

/* The title screen. */
void draw_copyright_sprites(void)
{
    picture_draw(8, 0xD0, 0x177 >> 1, 0);
    title_draw(D_80243576 ? PAIR_RISE : 0, D_80243576 ? PAIR_LIGHT : 0);
}

/* PAIR PLAY serves in this mode: in VS BATTLE with a multitap only, never in 1 ON 1 (fake_h8). The PS2 has it in TIME ATTACK,
 * SURVIVAL and TEKKEN BOWL too; not in TEAM BATTLE. */
static s32 pair_serves(u32 m)
{
    return m == MODE_ARCADE || (m == MODE_VS && D_80243578[0] == 2);
}

static void menu_draw(void)
{
    s32 i, top = ROW_TOP - 2 * ROW_PITCH + mm_slide;

    title_draw(mm_rise, D_80243576 == 0 ? 0 : pair_serves(mm_row) ? PAIR_LIGHT : PAIR_LIGHT / 4);
    band_draw(0);
    band_draw(512);
    for (i = -2; i <= 2; i++, top += ROW_PITCH)
        name_draw((u32)(mm_row + i + 2 * MODES) % MODES, top);
    if ((mm_blink / 24 & 1) && mm_band == 0x80 && mm_idle < IDLE_FRAMES - 8) {
        arrow_draw(159, 146);
        arrow_draw(356, 369);
    }
}

/* PAIR PLAY: who of the two players of a side has chosen, as init_side_select_state for Start. */
static void seats_set(s32 side)
{
    const volatile u16 *w = (const volatile u16 *)(h8_ram + 0x3140) + side;
    s32 play = ((w[0] & PAD_OK) != 0) | ((w[2] & PAD_OK) != 0) << 1;

    if (D_802434BE == 0)
        return;
    D_80243BE0[side] = play == 2;
    D_80243BE8[side] = play;
}

void MODES_ENTRY(void);
void MODES_ENTRY(void)
{
    const u32 *held = (const u32 *)pad_held_maybe, *edge = (const u32 *)pad_pressed;
    u32 now[2], press, all = held[0] | held[1], d;
    s32 i;

    for (i = 0; i < 2; i++)
        now[i] = mm_last ? held[i] & ~mm_last : edge[i];
    press = now[0] | now[1];
    mm_last = 0;
    if (D_80243580 == 0) {
        D_80243580 = 1;
        D_80243522[0] = 0;              /* the attract is silent, the menu is not (as in game_start) */
        d = D_802430B2[0];
        if (d == 4 || d == 5 || d == 13) {      /* elsewhere Start has just sounded (start_press_check) */
            sound_stop_all(0);
            if (d == 4 && D_802FE218[0] == 1)   /* the demonstration: its sounds have only now made room */
                sound_start_play();
        }
        ui_images_load();
        text_glyph_table_init();
        mm_slide = 0;
        mm_band = 0;
        mm_blink = mm_idle = 0;
        mm_pair = 0;
        mm_rise = D_80243576 || D_802430B2[0] != 3 ? PAIR_RISE : 0;     /* where the title has left it */
        mm_wait = HOLD_FRAMES;
        mm_select = 1;
        press = 0;
    }
    if (mm_band < 0x80)
        mm_band += 8;
    if (mm_rise < PAIR_RISE)
        mm_rise += 2;
    mm_blink++;
    if (press | all)
        mm_idle = 0;
    /* A credit already paid waits for its game. */
    d = pads_held() & BTN_SELECT;
    i = d && !mm_select;                /* Select goes back too, but where it is a coin */
    mm_select = (u8)d;
    if (D_80243834[0] != 0 && (i || ++mm_idle > IDLE_FRAMES)) {
        scene_set_via_logo(3);
        return;
    }
    if (mm_wait < HOLD_FRAMES)
        mm_wait++;
    if (mm_slide == 0) {
        /* A press turns the wheel at once; held, it goes on 18 frames later, then without a stop. */
        d = mm_wait < HOLD_FRAMES ? press : all;
        i = d & PAD_UP ? -1 : d & PAD_DOWN ? 1 : 0;
        if (press & (PAD_UP | PAD_DOWN))
            mm_wait = 0;
        if (i) {
            sound_slot_play(0x113, 0x15);
            mm_row = (u8)((mm_row + i + MODES) % MODES);
            mm_slide = (s8)(i * ROW_PITCH);
        }
    } else
        mm_band = 0, mm_blink = 0;
    if (mm_slide > 0)
        mm_slide = mm_slide > SLIDE_SPEED ? mm_slide - SLIDE_SPEED : 0;
    else if (mm_slide < 0)
        mm_slide = mm_slide < -SLIDE_SPEED ? mm_slide + SLIDE_SPEED : 0;
    /* PAIR PLAY. A wheel turned askew is not a choice: nothing with Up or Down, even a little late. */
    if (all & (PAD_UP | PAD_DOWN))
        mm_pair = 0;
    else if (press & PAD_SIDES)
        mm_pair = PAIR_FRAMES;
    if (mm_pair && (--mm_pair == 0 || press & PAD_OK)) {
        mm_pair = 0;
        sound_slot_play(0x113, 0x15);
        D_803A66BB[12] = D_80243576 = !D_80243576;
        /* The pads change seats before the next picture (pad_seat): what is held now is not a press there, but for a
         * choice made this very moment, which waits for it. */
        mm_last = (u16)(1 | (all & ~(press & PAD_OK)));
    }
    menu_draw();
    if (mm_last)
        return;
    for (i = 0, d = 0; i < 2; i++) {
        if (D_80243834[0] == 0 && !(port_mode_sides >> i & 1)) {
            if (now[i] & PAD_START && credit_use(i))   /* the other player pays too */
                port_mode_sides |= 1 << i, seats_set(i);
        } else if (now[i] & PAD_OK) {
            d |= 1u << i;
            if (D_80243834[0] != 0)
                seats_set(i);
        }
    }
    if (d == 0)
        return;
    if (D_80243834[0] != 0)             /* free play: the players are those who choose */
        port_mode_sides = (u8)d;
    sound_slot_play(0x112, 0x15);
    if (mm_row == MODE_OPTIONS) {
        scene_set_via_logo(13);
        return;
    }
    port_mode_next = mode[mm_row].rules;
    if (mm_row != MODE_ARCADE && D_80243578[0] == 1)    /* two pads without a multitap: not partners in these modes */
        port_mode_sides = (u8)D_80243BE8[0];
    game_start(0, port_mode_sides);
}

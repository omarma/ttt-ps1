/* Service menu, in place of the Test Mode of the cabinet.
 *
 * L2 + R2 held on either pad during the attract (title, demo, rankings): start_press_check leaves the attract the
 * way a coin does, for scene 13 (service_update). OPTIONS in the menu of the modes (modes.c) opens it too. EXIT goes
 * back to the title or to that menu, which saves the settings on the memory card (card.c).
 *
 * The whole file is linked in the overlay of the VS screen (MENUS), which has room for it: only its few variables stay in
 * memory during the game.
 *
 * Pages: game options (table D_80193880 of the game, values D_803A66BB), buttons (those of the fights, for each
 * player), pads (type, buttons, stick, motors), display (grid, colours), sound (levels, stereo, sound test), system
 * (counters of the port, to take a picture of when something goes wrong). */
#include "port.h"
#include "settings.h"
#include "port_ps1.h"

extern u32 D_80193880[];            /* option table: pointers to {title, min, max, def, pad[5], labels[]} */
extern u8 D_803A66BB[];             /* active value per option (D_803A6688 + 0x33) */
extern u16 D_80243834[];            /* free play */
extern u32 ui_ot, D_80243550;       /* UI ordering table (8 entries, the last in front), next free primitive */
extern u32 frame_gpu_late, frame_flushes, ovl_loads, moves_loads;
extern volatile u32 moves_err;
extern u32 cd_reads, cd_retries;
extern volatile u32 cd_err, cd_err_info;
extern volatile u32 spu_rereads, spu_lost;
extern u32 spu_rewrites, spu_copy_max;
extern u32 sound_plays, sound_missing, sound_missing_id, sound_dropped, sound_late, sound_mute_start, sound_mute,
    sound_mute_last, sound_again, sound_stopped, sound_replaced, sound_rereads, sound_bad, sound_frame_max;
extern u8 D_802430B2[];             /* scene before this one */
#define SERVICE_ENTRY service_update__ovl   /* `service_update` is the resident thunk that loads the overlay */

void text_printf(const char *fmt, ...);
u32 strlen(const char *s);
void *add_quad_prim4(u32 ot, u32 prim, s32 rgbc, u32 xy, u32 wh);
void scene_set_via_logo(s8 scene);

#define BTN_SELECT  0x0001
#define BTN_START   0x0008
#define BTN_L2      0x0100
#define BTN_CIRCLE  0x2000
#define BTN_CROSS   0x4000
#define BTN_SQUARE  0x8000

/* Game text palettes (%c): 0 violet, 1 teal, 2 red, 3 green, 4 pink, 5 gold, 6 white, 7 orange. */
#define PAL_TITLE           5
#define PAL_NAME            6
#define PAL_SELECTED        5
#define PAL_VALUE           3
#define PAL_VALUE_SELECTED  7
#define PAL_HELP            1
#define PAL_ERROR           2
#define COL_NAME            0x28
#define COL_VALUE           0x138

struct opt_entry {
    const char *title;
    u8 min, max, def, pad[5];
    const char *labels[1];
};

/* The pages in the order of their lines in the main menu. */
enum { PAGE_MAIN, PAGE_OPTIONS, PAGE_BUTTONS, PAGE_PADS, PAGE_DISPLAY, PAGE_SYSTEM, PAGE_SOUND };
enum { M_OPTIONS, M_BUTTONS, M_PADS, M_DISPLAY, M_SYSTEM, M_SOUND, M_FREE, M_VIBRATION, M_DEFAULTS, M_EXIT, M_COUNT };

static u8 sv_open, sv_page, sv_cursor, sv_main, sv_picture, sv_note, sv_line[2];
static u8 sv_track, sv_noise, sv_sheet;
static u16 sv_prev, sv_held[2];

/* By bit of the pad. */
static const char *const button_names[16] = {
    "SELECT", "L3", "R3", "START", "UP", "RIGHT", "DOWN", "LEFT",
    "L2", "R2", "L1", "R1", "TRIANGLE", "CIRCLE", "CROSS", "SQUARE",
};

static void text(s32 pal, s32 x, s32 y, const char *s)
{
    text_printf("%c%f%H%V%s", pal, 0, x, y, s);
}

static void quad(u32 entry, u32 rgb, s32 x, s32 y, s32 w, s32 h)
{
    D_80243550 = (u32)add_quad_prim4(ui_ot + entry * 4, D_80243550, 0x60000000 | rgb, (u32)y << 16 | (u32)x,
        (u32)h << 16 | (u32)w);
}

/* Same entry of the table as the texts: what is added first is drawn in front. */
static void rect(u32 rgb, s32 x, s32 y, s32 w, s32 h)
{
    quad(7, rgb, x, y, w, h);
}

static void hex(s32 pal, s32 x, s32 y, u32 v, s32 digits)
{
    char s[9];

    s[digits] = 0;
    while (digits-- > 0) {
        u32 d = v & 15;
        s[digits] = (char)(d < 10 ? '0' + d : 'A' + d - 10);
        v >>= 4;
    }
    text(pal, x, y, s);
}

static const struct opt_entry *opt(s32 i)
{
    return (const struct opt_entry *)D_80193880[i];
}

static s32 opt_count(void)
{
    s32 n = 0;
    while (D_80193880[n])
        n++;
    return n;
}

/* Three original titles do not fit beside their values on a 512-pixel line: short port labels. */
static const char *opt_title(const struct opt_entry *o, s32 i)
{
    switch (i) {
    case 8:
        return "CHANGE AT CONTINUE";
    case 9:
        return "CHANGE AT VS";
    case 12:
        return "PAIR PLAY";
    default:
        return o->title;
    }
}

static void page_title(const char *title, const char *help)
{
    text(PAL_TITLE, COL_NAME, 0x28, title);
    text(PAL_HELP, COL_NAME, 0x1A8, help);
}

static s32 cursor_move(u32 edge, s32 cursor, s32 n)
{
    if (edge & PAD_UP)
        cursor = cursor ? cursor - 1 : n - 1;
    if (edge & PAD_DOWN)
        cursor = cursor + 1 < n ? cursor + 1 : 0;
    return cursor;
}

static void defaults(void)
{
    s32 i, n = opt_count();

    for (i = 0; i < n; i++)
        D_803A66BB[i] = opt(i)->def;
    settings_apply();
    D_80243834[0] = FREE_PLAY_DEFAULT;
    pad_vibration = 1;
    for (i = 0; i < 2 * PAD_MOVES; i++)
        pad_buttons[0][i] = 0;
    screen_shift = 0;
    sound_music = sound_effects = SOUND_LEVELS;
    sound_mono = 0;
    sound_mono_set();
}

static void main_switch(s32 i, s32 on)
{
    text(i == sv_main ? PAL_VALUE_SELECTED : PAL_VALUE, COL_VALUE, 0x60 + i * 0x20, on ? "ON" : "OFF");
}

/* The two pads of the options of Tekken 3 (installer/convert/guest_pictures.py), read when the page of the buttons opens,
 * in a part of the VRAM that the title and this menu leave empty. */
#define PICTURE_X       768
#define PICTURE_Y       256
#define PICTURE_CLUT_Y  392
#define PICTURE_W       200
#define PICTURE_H       68          /* lines of 240, like PANEL_TOP; the texts count 480 */
#define PANEL_TOP       66

static void pads_picture_load(void)
{
    static const RECT palettes = {PICTURE_X, PICTURE_CLUT_Y, 256, 2};
    static const RECT dots = {PICTURE_X, PICTURE_Y, PICTURE_W / 2, 2 * PICTURE_H};
    u32 *buf = (u32 *)port_scratch_hi();

    rom_read((u32)buf, PORT_PAD_PICTURES, 1024 + PICTURE_W * 2 * PICTURE_H, 0);
    vram_raw = 1;
    LoadImage((RECT *)&palettes, buf);
    LoadImage((RECT *)&dots, buf + 256);
    DrawSync(0);
    vram_raw = 0;
}

static void page_main(u32 edge)
{
    static const char *const names[M_COUNT] = {
        "GAME OPTIONS", "CONTROLLER SETUP", "PAD TEST", "DISPLAY TEST", "SYSTEM INFO", "SOUND", "FREE PLAY", "VIBRATION",
        "DEFAULT SETTINGS", "EXIT",
    };
    s32 y = 0x60;

    sv_main = (u8)cursor_move(edge, sv_main, M_COUNT);
    if ((edge & (PAD_LEFT | PAD_RIGHT) && (sv_main == M_FREE || sv_main == M_VIBRATION))
            || edge & (BTN_CROSS | BTN_START)) {
        switch (sv_main) {
        case M_FREE:
            D_80243834[0] = !D_80243834[0];
            break;
        case M_VIBRATION:
            pad_vibration = !pad_vibration;
            for (y = 0; y < PADS; y++)
                pad_rumble(y, 0, 200, 15);
            break;
        case M_DEFAULTS:
            defaults();
            text(PAL_VALUE, COL_VALUE, y + M_DEFAULTS * 0x20, "DONE");
            break;
        case M_EXIT:
            sv_open = 0;
            scene_set_via_logo(D_802430B2[0] == 14 ? 14 : 2);   /* back where it was opened */
            break;
        default:
            sv_page = (u8)(PAGE_OPTIONS + sv_main);
            sv_cursor = sv_picture = sv_note = sv_line[0] = sv_line[1] = 0;
            sv_held[0] = sv_held[1] = 0xFFFF;
            if (sv_page == PAGE_BUTTONS)
                pads_picture_load();
            break;
        }
    }
    page_title("SERVICE MODE", "UP DOWN SELECT   CROSS ENTER");
    for (y = 0; y < M_COUNT; y++)
        text(y == sv_main ? PAL_SELECTED : PAL_NAME, COL_NAME, 0x60 + y * 0x20, names[y]);
    main_switch(M_FREE, D_80243834[0]);
    main_switch(M_VIBRATION, pad_vibration);
}

static void page_options(u32 edge)
{
    s32 i, n = opt_count(), y = 0x58;

    sv_cursor = (u8)cursor_move(edge, sv_cursor, n);
    if (edge & (PAD_LEFT | PAD_RIGHT)) {
        const struct opt_entry *o = opt(sv_cursor);
        u8 *v = &D_803A66BB[sv_cursor];
        if (*v > o->max || *v < o->min)
            *v = o->def;
        if (edge & PAD_RIGHT)
            *v = *v >= o->max ? o->min : *v + 1;
        else
            *v = *v <= o->min ? o->max : *v - 1;
        settings_apply();
    }
    page_title("GAME OPTIONS", "LEFT RIGHT CHANGE   CIRCLE BACK");
    for (i = 0; i < n; i++, y += 0x16) {
        const struct opt_entry *o = opt(i);
        u8 v = D_803A66BB[i];
        s32 sel = i == sv_cursor;
        if (v > o->max || v < o->min)
            v = o->def;
        text(sel ? PAL_SELECTED : PAL_NAME, COL_NAME, y, opt_title(o, i));
        text(sel ? PAL_VALUE_SELECTED : PAL_VALUE, COL_VALUE, y, o->labels[v - o->min]);
    }
}

/* Buttons of the fights (fake_h8.c), laid out as on the PS2: the pad of each player, who sets it with that very pad. On the
 * first line a button is held, and left and right change what it does: one move, several at once, or nothing. The same
 * move can be on several buttons. L3 and R3 need the analog mode of a DualShock. */
enum { LINE_SETTINGS, LINE_VIBRATION, LINE_DEFAULT, LINE_EXIT, LINES };
static void pad_picture_draw(s32 x, u32 dual, u32 id)
{
    u32 *q = (u32 *)D_80243550, *ot = (u32 *)ui_ot + 5;
    u32 xy = (u32)PANEL_TOP << 16 | (u32)x, uv = dual * PICTURE_H << 8;

    q[0] = 9u << 24 | (*ot & 0xFFFFFF);
    q[1] = id ? 0x2C808080 : 0x2C383838;
    q[2] = xy;
    q[3] = ((PICTURE_CLUT_Y + dual) << 6 | PICTURE_X / 16) << 16 | uv;
    q[4] = xy + PICTURE_W;
    q[5] = (0x8080u | 16 | PICTURE_X / 64) << 16 | (uv + PICTURE_W);        /* 0x8000: walk() leaves it alone */
    q[6] = xy + (PICTURE_H << 16);
    q[7] = uv + (PICTURE_H << 8);
    q[8] = xy + (PICTURE_H << 16) + PICTURE_W;
    q[9] = uv + (PICTURE_H << 8) + PICTURE_W;
    *ot = (*ot & 0xFF000000) | ((u32)q & 0xFFFFFF);
    D_80243550 = (u32)(q + 10);
}

/* What a button can do, in the order of the PS2; bits: the moves in the order of pad_buttons. */
#define SETS 17
static const u8 sets[SETS] = {1, 2, 8, 16, 3, 24, 9, 18, 17, 10, 4, 5, 6, 12, 20, 27, 0};
static const char set_names[SETS + 1][7] = {
    "LP", "RP", "LK", "RK", "LP+RP", "LK+RK", "LP+LK", "RP+RK", "LP+RK", "LK+RP",
    "TAG", "LP+TAG", "RP+TAG", "LK+TAG", "RK+TAG", "ALL 4", "NO USE",
    "MIXED",                                    /* three moves: an old save, or an original button that came back */
};

static s32 set_find(u32 set)
{
    s32 i = 0;

    while (i < SETS && sets[i] != set)
        i++;
    return i;
}

static void page_buttons(void)
{
    static const struct {
        u8 bit, x, y;               /* of the pad; middle and top of the label */
        u32 rgb;
    } spots[10] = {
        {8, 46, 0, 0}, {9, 154, 0, 0}, {10, 46, 20, 0}, {11, 154, 20, 0},
        {12, 110, 78, 0x80C020}, {15, 92, 98, 0xC040C0}, {13, 124, 118, 0x3030D0}, {14, 110, 138, 0xE06040},
        {1, 58, 172, 0}, {2, 142, 172, 0},
    };
    static const char *const lines[LINES] = {"SETTINGS", "VIBRATION", "DEFAULT", "EXIT"};
    s32 p, i, k, out = 0;

    text(PAL_NAME, 160, 0x28, "CONTROLLER SETUP");
    text(PAL_HELP, COL_NAME, 0x1A8, "HOLD A BUTTON   LEFT RIGHT CHANGE");
    for (p = 0; p < 2; p++) {
        u32 b = h8_state[0].prev[p] | h8_state[1].prev[p], edge = b & ~sv_held[p], set;
        const struct pad_state *pad = &pads[pads[p].id ? p : p + 2];
        u32 id = pad->id, analog = id == 0x73, dual = analog | (pad->step == PAD_READY);
        s32 x = COL_NAME + p * 0xE0, turn = (s32)(edge >> 5 & 1) - (s32)(edge >> 7 & 1), held = 0, lost = -1;
        u16 *change = pad_buttons[p];

        sv_held[p] = (u16)b;
        if (edge)
            sv_note = 0;
        for (i = 0; i < (analog ? 10 : 8); i++) {
            u32 bit = spots[i].bit, y = 0x60 + spots[i].y, name;
            s32 mine = !held && sv_line[p] == LINE_SETTINGS && b >> bit & 1;

            for (k = 0, set = 0; k < PAD_MOVES; k++)
                set |= ((change[k] ^ PAD_MOVE(k)) >> bit & 1u) << k;
            name = (u32)set_find(set);
            if (mine) {
                held = 1;
                if (turn) {
                    name = (name + SETS + (u32)turn) % SETS;
                    for (k = 0, set ^= sets[name]; k < PAD_MOVES; k++)
                        change[k] ^= (set >> k & 1) << bit;
                }
            }
            text(mine ? PAL_VALUE_SELECTED : PAL_NAME, x + spots[i].x - strlen(set_names[name]) * 6, (s32)y,
                set_names[name]);
            quad(6, mine ? 0x700000 : 0x02000000 | spots[i].rgb, x + spots[i].x - 40, (s32)y - 2, 80, 20);
        }
        if (dual & !analog)                     /* as they start on a multitap */
            text(PAL_HELP, x + 4, 0x10C, "ANALOG FOR L3 R3");
        pad_picture_draw(x, dual, id);
        for (k = 0; k < PAD_MOVES; k++)
            if (!((change[k] ^ PAD_MOVE(k)) & PAD_FACES))
                lost = k;
        if (lost >= 0)
            text_printf("%c%f%H%V%s NEEDS A BUTTON", PAL_ERROR, 0, x, 0x17A, set_names[set_find(1u << lost)]);

        text(PAL_TITLE, x, 0x126, pad_tap ? p ? "BD" : "AC" : p ? "P2" : "P1");
        if (!id) {
            text(PAL_HELP, x + 0x24, 0x126, "NO PAD");
            continue;
        }
        if (!held)
            sv_line[p] = (u8)cursor_move(edge, sv_line[p], LINES);
        if (sv_line[p] == LINE_VIBRATION && turn) {
            pad_vibration ^= 1;
            pad_rumble(p, 0, 200, 15);
        }
        if (sv_line[p] == LINE_DEFAULT && edge & PAD_FACES)
            for (k = 0; k < PAD_MOVES; k++)
                change[k] = 0;
        if (edge & BTN_START || (sv_line[p] == LINE_EXIT && edge & PAD_FACES))
            out = 1;
        quad(1, 0x505000, x + 0x20, 0x124 + sv_line[p] * 0x14, 0xA8, 0x14);
        for (i = 0; i < LINES; i++)
            text(i == sv_line[p] ? PAL_SELECTED : PAL_NAME, x + 0x24, 0x126 + i * 0x14, lines[i]);
        text(PAL_VALUE, x + 0x9C, 0x13A, pad_vibration ? "ON" : "OFF");
    }
    if (out) {
        /* A move keeps a button that every pad has: without one, it gets its original button back, before the way out. */
        sv_page = PAGE_MAIN;
        for (p = 0; p < 2; p++)
            for (k = 0; k < PAD_MOVES; k++)
                if (!((pad_buttons[p][k] ^ PAD_MOVE(k)) & PAD_FACES)) {
                    pad_buttons[p][k] &= PAD_STICKS;
                    sv_page = PAGE_BUTTONS;
                    sv_note = 1;
                }
    }
    for (i = 0; i < 32; i++)
        quad(0, (u32)(i < 16 ? i : 31 - i) * 0x080000, i * 16, 0, 16, 480);
    text(sv_note ? PAL_ERROR : PAL_HELP, COL_NAME, 0x190,
        sv_note ? "ORIGINAL BUTTON BACK   EXIT AGAIN" : "FIGHTS ONLY   MENUS UNCHANGED");
}

/* Every button lights up; Square and Cross also run the small and the big motor of the pad that presses them. */
static void page_pads(void)
{
    static const u8 order[16] = {4, 6, 7, 5, 15, 12, 14, 13, 10, 11, 8, 9, 0, 3, 1, 2};
    s32 port, k;

    page_title("PAD TEST", "SQUARE CROSS VIBRATE");
    text(PAL_HELP, COL_NAME, 0x1BA, "START AND SELECT BACK");
    /* Multitap: the pair that was used last, A and B or C and D. */
    if (pad_tap == TAP_NONE || h8_state[0].prev[0] | h8_state[0].prev[1])
        sv_picture = 0;
    else if (h8_state[1].prev[0] | h8_state[1].prev[1])
        sv_picture = 2;
    if (pad_tap)
        text(PAL_HELP, COL_VALUE, 0x28, pad_tap == TAP_LONG ? "MULTITAP L" : "MULTITAP");
    for (port = 0; port < 2; port++) {
        s32 pad = sv_picture + port;
        const struct pad_state *p = &pads[pad];
        s32 x = COL_NAME + port * 0xE8;
        u32 b = p->buttons | h8_state[pad >> 1].forced[port];

        if (b & BTN_SQUARE)
            pad_rumble(pad, 2, 0, 0);
        if (b & BTN_CROSS)
            pad_rumble(pad, 0, 255, 2);
        text(PAL_TITLE, x, 0x54, pad_tap ? port_seat_name(port, pad >> 1) : port ? "PLAYER 2" : "PLAYER 1");
        text(PAL_VALUE, x, 0x6C, p->id == 0 ? "NO PAD" : p->step == PAD_PLAIN ? "DIGITAL PAD"
            : p->id == 0x73 ? "DUALSHOCK ANALOG" : "DUALSHOCK DIGITAL");
        for (k = 0; k < 16; k++)
            text(b >> order[k] & 1 ? PAL_VALUE_SELECTED : PAL_HELP, x + (k & 1) * 0x68, 0x90 + (k >> 1) * 0x18,
                button_names[order[k]]);
        text(PAL_NAME, x, 0x158, "STICK");
        hex(PAL_VALUE, x + 0x68, 0x158, p->sx, 2);
        hex(PAL_VALUE, x + 0x90, 0x158, p->sy, 2);
        rect(0x00C0FF, x + p->sx * 0x7A / 256, 0x16C + p->sy * 0x2C / 256, 6, 4);
        rect(0x404040, x, 0x16C, 0x80, 0x30);
    }
}

/* Picture 0: edges, grid of squares, height on the television. Picture 1: colour ramps. */
static void page_display(u32 edge)
{
    s32 i, k;

    if (edge & (BTN_CROSS | PAD_LEFT | PAD_RIGHT))
        sv_picture ^= 1;
    if (sv_picture) {
        static const u32 step[4] = {0x000011, 0x001100, 0x110000, 0x111111};
        for (k = 0; k < 4; k++)
            for (i = 0; i < 16; i++)
                rect(step[k] * (u32)i, i * 32, k * 120, 32, 120);
        return;
    }
    if (edge & PAD_UP && screen_shift > -SCREEN_SHIFT_MAX)
        screen_shift--;
    if (edge & PAD_DOWN && screen_shift < SCREEN_SHIFT_MAX)
        screen_shift++;
    text(PAL_TITLE, 0x68, 0x64, "THE RED FRAME IS THE EDGE");
    text(PAL_NAME, 0x68, 0x84, screen_shift < 0 ? "HEIGHT  UP" : screen_shift ? "HEIGHT  DOWN" : "HEIGHT  NORMAL");
    if (screen_shift)
        hex(PAL_VALUE, COL_VALUE, 0x84, (u32)(screen_shift < 0 ? -screen_shift : screen_shift), 1);
    text(PAL_HELP, 0x68, 0x184, "UP DOWN MOVE THE PICTURE");
    text(PAL_HELP, 0x68, 0x1A4, "CROSS NEXT   CIRCLE BACK");
    rect(0x0000FF, 0, 20, 512, 2);          /* the game draws lines 20 to 475 of 480 (GsSetClip2D) */
    rect(0x0000FF, 0, 474, 512, 2);
    rect(0x0000FF, 0, 0, 2, 480);
    rect(0x0000FF, 510, 0, 2, 480);
    for (i = 0; i <= 16; i++)
        rect(0xC0C0C0, i < 16 ? i * 32 : 511, 0, 1, 480);
    for (i = 0; i <= 15; i++)
        rect(0xC0C0C0, 0, i < 15 ? i * 32 : 478, 512, 2);
}

static void sound_line(s32 i, const char *name)
{
    text(i == sv_cursor ? PAL_SELECTED : PAL_NAME, COL_NAME, 0x60 + i * 0x20, name);
}

/* Levels of the port (the cabinet has only its amplifier), its STEREO / MONO switch, tracks of the disc and sounds of
 * the menus. The music stops when the page is left. */
static void page_sound(u32 edge)
{
    volatile u16 *slot = (volatile u16 *)(h8_ram + 0x100);
    s32 i, d = edge & PAD_RIGHT ? 1 : edge & PAD_LEFT ? -1 : 0;
    u32 id = sound_menu_id(sv_noise);

    sv_cursor = (u8)cursor_move(edge, sv_cursor, 5);
    if (d || edge & BTN_CROSS)
        switch (sv_cursor) {
        case 0:
        case 1: {
            u8 *level = sv_cursor ? &sound_effects : &sound_music;

            if (*level + d >= 0 && *level + d <= (s32)SOUND_LEVELS)
                *level = (u8)(*level + d);
            if (sv_cursor)
                slot[0x15] = 0x4113;
            else
                spu_music_volume(*slot >> 15);
            break;
        }
        case 2:
            sound_mono ^= 1;
            sound_mono_set();
            break;
        case 3:
            sv_track = (u8)((sv_track + 19 + d) % 19);
            if (d == 0)                 /* the same one again: stop */
                *slot = *slot == (0x8010u + sv_track) ? 0 : (u16)(0x4010u + sv_track);
            break;
        case 4:
            sv_noise = (u8)((s32)sv_noise + d < 0 ? 255 : sv_noise + d);
            id = sound_menu_id(sv_noise);
            if (id == 0) {              /* past the end: the first; before the first: the last */
                while (d < 0 && sv_noise && !sound_menu_id(sv_noise))
                    sv_noise--;
                if (d > 0)
                    sv_noise = 0;
                id = sound_menu_id(sv_noise);
            }
            if (d == 0 && id >= 0x3000u)
                slot[0x1E] = (u16)(0x4000u | (id & 0xFFFu));
            else if (d == 0) {
                *(volatile u16 *)(h8_ram + 0x202) = 0;
                *(volatile u16 *)(h8_ram + 0x220) = (u16)id;
                slot[0x14] = 0x4100;
            }
            break;
        }
    page_title("SOUND", "LEFT RIGHT CHANGE   CROSS PLAY");
    sound_line(0, "MUSIC");
    sound_line(1, "SOUND EFFECTS");
    sound_line(2, "OUTPUT");
    sound_line(3, "MUSIC TEST");
    sound_line(4, "SOUND TEST");
    for (i = 0; i < 5; i++) {
        s32 pal = i == sv_cursor ? PAL_VALUE_SELECTED : PAL_VALUE, y = 0x60 + i * 0x20;

        if (i == 2)
            text(pal, COL_VALUE, y, sound_mono ? "MONO" : "STEREO");
        else if (i < 2)
            hex(pal, COL_VALUE, y, (i ? sound_effects : sound_music) == SOUND_LEVELS ? 0x10
                : i ? sound_effects : sound_music, 2);
        else
            hex(pal, COL_VALUE, y, i == 3 ? 0x10u + sv_track : id, 3);
    }
}

/* The counters of the port: the disc and the pictures, then the sounds of the matches (sounds.c). */
static void page_system(u32 edge)
{
    static const u32 build = 0x25;      /* version of the disc, read as decimal */
    static const struct {
        const char *name;
        const volatile u32 *v;
    } counters[2][16] = {{
        {"BUILD", &build},
        {"GPU LATE", &frame_gpu_late},
        {"FRAME WAITS", &frame_flushes},
        {"CODE LOADS", &ovl_loads},
        {"MOVE ERROR", &moves_err},
        {"CD READS", &cd_reads},
        {"CD RETRIES", &cd_retries},
        {"CD ERROR", &cd_err},
        {"CD ERROR INFO", &cd_err_info},
        {"FILM PICTURES", &movie_shown},       /* the last movie: 350 (848 pictures) when all is well */
        {"FILM LATE", &movie_late},
        {"FILM FAULTS", &movie_faults},
        {"FILM SOUND", &movie_xa},             /* drive << 16 | SPU, 350 and about 2F when all is well */
        {"FILM DAMAGED", &movie_damaged},      /* pictures left out: wrong bytes from the disc */
        {"SOUND REREADS", &spu_rereads},       /* reads of sound RAM that had to be made again, 256 bytes each */
        {"SOUND LOST", &spu_lost},             /* given up, taken from the disc */
    }, {
        {"SOUNDS PLAYED", &sound_plays},
        {"SOUNDS MISSING", &sound_missing},
        {"LAST MISSING", &sound_missing_id},
        {"NO ROOM", &sound_dropped},
        {"CUT TOO LATE", &sound_late},
        {"CUT AT START", &sound_mute_start},
        {"CUT BEFORE END", &sound_mute},
        {"LAST CUT", &sound_mute_last},
        {"STARTED AGAIN", &sound_again},
        {"STOPPED BY GAME", &sound_stopped},
        {"REPLACED", &sound_replaced},
        {"SOUND REREADS", &sound_rereads},
        {"BAD BLOCKS", &sound_bad},
        {"REWRITES", &spu_rewrites},
        {"LONGEST COPY", &spu_copy_max},
        {"LONGEST FRAME", &sound_frame_max},
    }};
    s32 i;

    if (edge & (PAD_LEFT | PAD_RIGHT))
        sv_sheet ^= 1;
    page_title(sv_sheet ? "SYSTEM INFO 2" : "SYSTEM INFO",
        sv_sheet ? "LEFT RIGHT PAGE 1   CIRCLE BACK" : "LEFT RIGHT PAGE 2   CIRCLE BACK");
    for (i = 0; i < 16; i++) {
        text(PAL_NAME, COL_NAME, 0x58 + i * 0x14, counters[sv_sheet][i].name);
        hex(PAL_VALUE, COL_VALUE, 0x58 + i * 0x14, *counters[sv_sheet][i].v, 8);
    }
}

/* Scene 13. */
void SERVICE_ENTRY(void);
void SERVICE_ENTRY(void)
{
    u32 b = pads_held(), edge;

    if (!sv_open) {                     /* L2 and R2 still held: only new presses count */
        sv_open = 1;
        sv_page = PAGE_MAIN;
        sv_main = 0;
        sv_prev = 0xFFFF;
        *(volatile u16 *)(h8_ram + 0x100) = 0;      /* music of the title screen */
    }
    edge = b & ~sv_prev;
    sv_prev = (u16)b;

    if (sv_page == PAGE_PADS) {         /* every button is under test there: both together leave */
        if ((b & (BTN_START | BTN_SELECT)) == (BTN_START | BTN_SELECT))
            sv_page = PAGE_MAIN;
    } else if (sv_page != PAGE_MAIN && sv_page != PAGE_BUTTONS && edge & (BTN_CIRCLE | BTN_START)) {
        if (sv_page == PAGE_SOUND)
            *(volatile u16 *)(h8_ram + 0x100) = 0;
        sv_page = PAGE_MAIN;
        edge = 0;
    }
    switch (sv_page) {
    case PAGE_OPTIONS:
        page_options(edge);
        break;
    case PAGE_BUTTONS:
        page_buttons();
        break;
    case PAGE_PADS:
        page_pads();
        break;
    case PAGE_DISPLAY:
        page_display(edge);
        break;
    case PAGE_SYSTEM:
        page_system(edge);
        break;
    case PAGE_SOUND:
        page_sound(edge);
        break;
    default:
        page_main(edge);
        break;
    }
    quad(0, 0, 0, 0, 512, 480);         /* backdrop */
}

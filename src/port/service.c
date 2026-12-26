/* Service menu, in place of the Test Mode of the cabinet.
 *
 * L2 + R2 held on either pad during the attract (title, demo, rankings): start_press_check leaves the attract the
 * way a coin does, for scene 13 (service_update). EXIT goes back to the title, which saves the settings on the
 * memory card (card.c).
 *
 * The whole file is linked in the overlay of the title screen: only its few variables stay in memory during the
 * game.
 *
 * Pages: game options (table D_80193880 of the game, values D_803A66BB), pads (type, buttons, stick, motors),
 * display (grid, colours), sound (levels, stereo, sound test), system (counters of the port, to take a picture of
 * when something goes wrong). */
#include "port.h"

extern u32 D_80193880[];            /* option table: pointers to {title, min, max, def, pad[5], labels[]} */
extern u8 D_803A66BB[];             /* active value per option (D_803A6688 + 0x33) */
extern u8 D_803A6688[];             /* settings block (0xDC bytes) */
extern u16 D_8024356E, D_80243592, D_8024351C, D_80243590, D_80243526, D_80243530[], D_80243516, D_802434E6, D_80243576,
    D_80243520, D_80243570, D_802434DA;
extern s16 D_80243588, D_8024358A, D_802434BC, D_8024354A, D_80243554[];
extern u16 D_80243834[];            /* free play */
extern u32 ui_ot, D_80243550;       /* UI ordering table (8 entries, the last in front), next free primitive */
extern u32 frame_gpu_late, frame_flushes, ovl_loads, moves_loads;
extern volatile u32 moves_err;
extern u32 cd_reads, cd_retries;
extern volatile u32 cd_err, cd_err_info;
extern volatile u32 spu_rereads, spu_lost;
#define SERVICE_ENTRY service_update__ovl   /* `service_update` is the resident thunk that loads the overlay */

void text_printf(const char *fmt, ...);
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
#define COL_NAME            0x28
#define COL_VALUE           0x138

struct opt_entry {
    const char *title;
    u8 min, max, def, pad[5];
    const char *labels[1];
};

enum { PAGE_MAIN, PAGE_OPTIONS, PAGE_PADS, PAGE_DISPLAY, PAGE_SYSTEM, PAGE_SOUND };
enum { M_OPTIONS, M_PADS, M_DISPLAY, M_SYSTEM, M_SOUND, M_FREE, M_VIBRATION, M_DEFAULTS, M_EXIT, M_COUNT };

static u8 sv_open, sv_page, sv_cursor, sv_main, sv_picture;
static u8 sv_track, sv_noise;
static u16 sv_prev;

static void text(s32 pal, s32 x, s32 y, const char *s)
{
    text_printf("%c%f%H%V%s", pal, 0, x, y, s);
}

/* Same entry of the table as the texts: what is added first is drawn in front. */
static void rect(u32 rgb, s32 x, s32 y, s32 w, s32 h)
{
    D_80243550 = (u32)add_quad_prim4(ui_ot + 0x1C, D_80243550, 0x60000000 | rgb, (u32)y << 16 | (u32)x,
        (u32)h << 16 | (u32)w);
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

/* Bytes 0x33..0xD9 of the settings block D_803A6688 -> variables of the game. */
void settings_apply(void)
{
    const u8 *c = D_803A6688;
    D_8024356E = c[0x33];
    D_80243588 = c[0x34];
    D_8024358A = c[0x35];
    D_80243592 = c[0x36];
    D_8024351C = c[0x37];
    D_80243590 = c[0x39];
    D_80243526 = c[0x3A];
    D_80243530[0] = c[0x38];
    D_802434BC = c[0x3B];
    D_8024354A = c[0x3C];
    D_80243516 = c[0x3D];
    D_802434E6 = c[0x40];
    D_80243576 = c[0x3F];
    D_80243520 = c[0x3E];
    D_80243570 = c[0xD4];
    D_80243554[0] = c[0xD7];
    D_802434DA = c[0xD8] | (c[0xD9] << 8);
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
    screen_shift = 0;
    sound_music = sound_effects = SOUND_LEVELS;
    sound_mono = 0;
    sound_mono_set();
}

static void main_line(s32 i, const char *name)
{
    text(i == sv_main ? PAL_SELECTED : PAL_NAME, COL_NAME, 0x60 + i * 0x20, name);
}

static void main_switch(s32 i, s32 on)
{
    text(i == sv_main ? PAL_VALUE_SELECTED : PAL_VALUE, COL_VALUE, 0x60 + i * 0x20, on ? "ON" : "OFF");
}

static void page_main(u32 edge)
{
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
            pad_rumble(0, 0, 200, 15);
            pad_rumble(1, 0, 200, 15);
            break;
        case M_DEFAULTS:
            defaults();
            text(PAL_VALUE, COL_VALUE, y + M_DEFAULTS * 0x20, "DONE");
            break;
        case M_EXIT:
            sv_open = 0;
            scene_set_via_logo(2);
            break;
        default:
            sv_page = (u8)(PAGE_OPTIONS + sv_main);
            sv_cursor = sv_picture = 0;
            break;
        }
    }
    page_title("SERVICE MODE", "UP DOWN SELECT   CROSS ENTER");
    main_line(M_OPTIONS, "GAME OPTIONS");
    main_line(M_PADS, "PAD TEST");
    main_line(M_DISPLAY, "DISPLAY TEST");
    main_line(M_SYSTEM, "SYSTEM INFO");
    main_line(M_SOUND, "SOUND");
    main_line(M_FREE, "FREE PLAY");
    main_switch(M_FREE, D_80243834[0]);
    main_line(M_VIBRATION, "VIBRATION");
    main_switch(M_VIBRATION, pad_vibration);
    main_line(M_DEFAULTS, "DEFAULT SETTINGS");
    main_line(M_EXIT, "EXIT");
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

static void key(u32 pressed, s32 x, s32 k, const char *name)
{
    text(pressed ? PAL_VALUE_SELECTED : PAL_HELP, x + (k & 1) * 0x68, 0x90 + (k >> 1) * 0x18, name);
}

/* Every button lights up; Square and Cross also run the small and the big motor of the pad that presses them. */
static void page_pads(void)
{
    s32 port;

    page_title("PAD TEST", "SQUARE CROSS VIBRATE");
    text(PAL_HELP, COL_NAME, 0x1BA, "START AND SELECT BACK");
    for (port = 0; port < 2; port++) {
        const struct pad_state *p = &pads[port];
        s32 x = COL_NAME + port * 0xE8;
        u32 b = p->buttons | h8_state.forced[port];

        if (b & BTN_SQUARE)
            pad_rumble(port, 2, 0, 0);
        if (b & BTN_CROSS)
            pad_rumble(port, 0, 255, 2);
        text(PAL_TITLE, x, 0x54, port ? "PLAYER 2" : "PLAYER 1");
        text(PAL_VALUE, x, 0x6C, p->id == 0 ? "NO PAD" : p->step == PAD_PLAIN ? "DIGITAL PAD"
            : p->id == 0x73 ? "DUALSHOCK ANALOG" : "DUALSHOCK DIGITAL");
        key(b & 0x0010, x, 0, "UP");
        key(b & 0x0040, x, 1, "DOWN");
        key(b & 0x0080, x, 2, "LEFT");
        key(b & 0x0020, x, 3, "RIGHT");
        key(b & 0x8000, x, 4, "SQUARE");
        key(b & 0x1000, x, 5, "TRIANGLE");
        key(b & 0x4000, x, 6, "CROSS");
        key(b & 0x2000, x, 7, "CIRCLE");
        key(b & 0x0400, x, 8, "L1");
        key(b & 0x0800, x, 9, "R1");
        key(b & 0x0100, x, 10, "L2");
        key(b & 0x0200, x, 11, "R2");
        key(b & 0x0001, x, 12, "SELECT");
        key(b & 0x0008, x, 13, "START");
        key(b & 0x0002, x, 14, "L3");
        key(b & 0x0004, x, 15, "R3");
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

static void counter(s32 i, const char *name, u32 v)
{
    text(PAL_NAME, COL_NAME, 0x58 + i * 0x14, name);
    hex(PAL_VALUE, COL_VALUE, 0x58 + i * 0x14, v, 8);
}

static void page_system(void)
{
    page_title("SYSTEM INFO", "CIRCLE BACK");
    counter(0, "BUILD", 0x25);          /* version of the disc, read as decimal */
    counter(1, "GPU LATE", frame_gpu_late);
    counter(2, "FRAME WAITS", frame_flushes);
    counter(3, "CODE LOADS", ovl_loads);
    counter(4, "MOVE ERROR", moves_err);
    counter(5, "CD READS", cd_reads);
    counter(6, "CD RETRIES", cd_retries);
    counter(7, "CD ERROR", cd_err);
    counter(8, "CD ERROR INFO", cd_err_info);
    counter(9, "FILM PICTURES", movie_shown);   /* the last movie: 350 (848 pictures) when all is well */
    counter(10, "FILM LATE", movie_late);
    counter(11, "FILM FAULTS", movie_faults);
    counter(12, "FILM SOUND", movie_xa);        /* drive << 16 | SPU, 350 and about 2F when all is well */
    counter(13, "FILM DAMAGED", movie_damaged); /* pictures left out: wrong bytes from the disc */
    counter(14, "SOUND REREADS", spu_rereads);  /* reads of sound RAM that had to be made again, 256 bytes each */
    counter(15, "SOUND LOST", spu_lost);        /* given up, taken from the disc */
}

/* Scene 13. */
void SERVICE_ENTRY(void);
void SERVICE_ENTRY(void)
{
    u32 b = h8_state.prev[0] | h8_state.prev[1], edge;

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
    } else if (sv_page != PAGE_MAIN && edge & (BTN_CIRCLE | BTN_START)) {
        if (sv_page == PAGE_SOUND)
            *(volatile u16 *)(h8_ram + 0x100) = 0;
        sv_page = PAGE_MAIN;
        edge = 0;
    }
    switch (sv_page) {
    case PAGE_OPTIONS:
        page_options(edge);
        break;
    case PAGE_PADS:
        page_pads();
        break;
    case PAGE_DISPLAY:
        page_display(edge);
        break;
    case PAGE_SYSTEM:
        page_system();
        break;
    case PAGE_SOUND:
        page_sound(edge);
        break;
    default:
        page_main(edge);
        break;
    }
    rect(0, 0, 0, 512, 480);            /* backdrop, added last */
}

/* Way back, which the cabinet does not have:
 * - in a fight, Start stops the game, as in Tekken 3 on PS1; then Start goes on, Select goes to the menu
 *   of the modes (modes.c);
 * - on the character select, Select takes the last pick back (select_picks_back, 8016AEFC.c), Start then Select goes
 *   to the menu of the modes.
 *
 * Everywhere else, and for a side without a player, Select stays the coin (fake_h8.c). */
#include "common.h"

void text_printf(const char *fmt, ...);
void scene_set_via_logo(s8 scene);
void sound_stop_all(s32 a);
void name_entry_clear(void);
void *add_quad_prim4(s32 ot, s32 prim, s32 rgbc, u32 xy, u32 wh);
void spu_music_volume(s32 on);
extern u8 h8_ram[], sound_music;

u8 port_paused;                 /* 1 + side of the player who stopped the game */
u8 port_since_start[2];
static u8 select_edges;

/* Select has just been pressed on this pad: is it a coin? */
s32 port_select_coin(s32 port)
{
    s32 scene = *(s16 *)D_8024356A;

    if ((&human_players_maybe)[port] == 0 || !(port_paused || (scene == 5 && D_80243580[0] == 4)))
        return 1;
    select_edges |= 1 << port;
    return 0;
}

s32 port_select_pressed(void)
{
    s32 e = select_edges;

    select_edges = 0;
    return e;
}

/* The game is given up: no player, no team, no pending name; the credits stay. */
void port_game_leave(void)
{
    s32 i;

    port_paused = 0;
    pause_request_maybe = 0;
    fight_freeze_maybe = 0;
    sound_stop_all(1);
    for (i = 0; i < 2; i++) {
        (&human_players_maybe)[i] = 0;
        (&sel_chosen)[i] = 0;
        (&D_80243528)[i] = 0;
        (&D_802434C8)[i] = 0;
        (&D_802434B0)[i] = 0;
    }
    name_entry_clear();
    D_80243574 = 0;
    /* Free play: the menu of the modes (modes.c). With coins, the title: that menu is behind a credit. */
    scene_set_via_logo(D_80243834[0] != 0 ? 14 : 3);
}

static void pause_set(s32 who)
{
    u8 level = sound_music;

    if (who)
        sound_music = level / 4;
    spu_music_volume(*(volatile u16 *)(h8_ram + 0x100) >> 15);
    sound_music = level;
    port_paused = (u8)who;
    select_edges = 0;
}

/* Each frame of a fight, before match_frame(). Returns 1 when the player leaves the game. */
s32 port_pause_step(void)
{
    s32 i, start = 0;

    if (D_802FE218[0] == 1)             /* demo */
        return 0;
    for (i = 0; i < 2; i++)
        if ((&human_players_maybe)[i] != 0 && ((s32 *)pad_pressed)[i] & 0x8000)
            start = i + 1;
    if (port_paused) {
        if (port_select_pressed()) {
            port_game_leave();
            return 1;
        }
        if (start)
            pause_set(0);
    } else if (start && round_phase == 1 && replay_playing == 0 && fight_freeze_maybe == 0)
        pause_set(start);
    if (port_paused) {
        text_printf("%c%f%H%V%s", 5, 0, 0xDC, 0xB8, "PAUSE");
        text_printf("%c%f%H%V%s", 6, 0, 0x98, 0xE0, "START   CONTINUE");
        text_printf("%c%f%H%V%s", 6, 0, 0x98, 0xF8, "SELECT  MAIN MENU");
        D_80243550 = (s32)add_quad_prim4(ui_ot, D_80243550, 0x60000000, 0xACu << 16 | 0x88, 0x60u << 16 | 0xF4);
    }
    return 0;
}

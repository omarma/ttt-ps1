/* Arcade program, 800F8E38 to 800F9828: program entry and main loop, bus settings, angle functions. */
#include "common.h"

/* Key of the arcade board's protection (0x1FB00000): the number 0x80242E74, written as an absolute symbol */
extern u8 KEY_80242E74[];
SYM_ABSOLUTE(KEY_80242E74, 0x80242E74);
extern u32 VectorNormalSS[];

void main_entry_hook_nop(void);
void func_8018666C();
s32 rand(void);
void ResetCallback(void);
void func_8018D5BC(s32);
void debug_graph_init(void);
void fx_init_floor_tiles(void);
void GsInitVcount(void);
s32 GsGetActiveBuff(void);
void GsClearOt(s32, s32, s32);
void GsSortClear(s32, s32, s32, s32);
void ResetGraph(s32);
void test_menu_main(void);
void AddPrims(s32, s32, s32);

void main_800F8E38(void) ALIAS("main");
/* Game entry (I/O board seed/checksum registers, code self-check of VectorNormalSS, player slots, subsystem init),
   then the endless per-frame loop with the scene switch on D_8024356A. In a C function named `main`, gcc adds a call
   to __main: this one is defined as main_800F8E38 and gets the symbol name `main` through ALIAS. */
void main_800F8E38(void)
{
    s32 buf;
    u16 v1;
    u32 t;
    u32 u;
    u32 *vns;
    Player *pl;

    main_entry_hook_nop();
#ifdef PORT_PS1
    port_init();
    t = 0x8000;
    u = 0x36E2;
#else
    *(volatile u16 *)0x1FB80000 = *(u16 *)vsync_stamp;
    *(volatile u32 *)0x1FB00000 = ((u32)KEY_80242E74 & 0xDA00ADAD) | 0x6D0000;
    *(volatile u32 *)0x1FB00000 = (u32)D_80010240 ^ 0x55555555;
    t = *(volatile u32 *)0x1FB00000;
    u = *(volatile u32 *)0x1FB80000;
#endif
    /* magic number of the protection handshake, not an address of the program */
#ifdef PORT_PS1
    u = 0x801FFFE0u;
#else
    u = (u & 0xFFFF) + (0x80000000 | 0x003FC8FE);
#endif
    fight_freeze_maybe += t;
    pause_request_maybe = u;
    func_8018666C(u);
    __asm__ volatile("sw $sp, 0(%0)" : : "r"(0x1F800000) : "memory");
#ifdef PORT_PS1
    (void)rand();
    fight_freeze_maybe += 0x8000;
    D_802434A0[0] = (0x41860000u & 0xFFFF0000u) + 0xDD7A8000u;
#else
    *(volatile u16 *)0x1FB80000 = rand();
    *(volatile u32 *)0x1FB00000 = (u32)D_8001024C ^ 0xAAAAAAAA;
    *(volatile u32 *)0x1FB00000 = ((u32)D_80010240 & 0x55005555) | 0x820000;
    fight_freeze_maybe += *(volatile u32 *)0x1FB00000;
    D_802434A0[0] = (*(volatile u32 *)0x1FB80000 & 0xFFFF0000) + 0xDD7A8000;
#endif
    ResetCallback();
    D_802434A8[0] = 1;
    vns = VectorNormalSS;
    if (vns[0x50 / 4] == 0x16C5820)
        vns[0x50 / 4] = 0x16C5821;
    else if (vns[0x50 / 4] != 0x16C5821)
        D_802434A8[0] = 0;
    if (vns[0x54 / 4] == 0x16D1020)
        vns[0x54 / 4] = 0x16D1021;
    else if (vns[0x54 / 4] != 0x16D1021)
        D_802434A8[0] = 0;
    pl = players;
    pl[1].slot = 1;
    pl[2].slot = 2;
    pl[3].slot = 3;
    pl[0].slot = 0;
    pl[4].slot = 4;
    if (bios_rom_check())
        for (;;)
            ;
    io_bus_delays_set();
    dma_callback_5_clear();
    archive_dir_init();
    loop_settings_load();
    frame_stopwatch(0);
    frame_clock_init();
    credit_block_init();
    ranking_init();
    debug_graph_init();
    moves_init();
    credit_state_init();
    input_state_clear();
    vram_task_clear();
    sound_stop_all(0);
    h8_slot_recs_init();
    timecue_run_due();
    func_8018D5BC(D_802434B8 = 0x352);
    *(s16 *)D_8024356A = 0;
    *(s16 *)D_80243580 = 0;
    D_8024358E = 0;
    D_80242E70[0] = 0;
    D_80243566 = 0;
    human_players_maybe = 0;
    D_8024352A = 0;
    D_80243528 = 0;
    D_802434CA = 0;
    D_802434C8 = 0;
    *(u16 *)D_80243522 = 1;
    ot_current = (s32)D_80245D80;
    GsInitVcount();
    buf = GsGetActiveBuff();
    ot_active_buffer = buf;
    ui_ot_buffer_init(buf);
    GsClearOt(0, 0, ot_current);
    GsSortClear(0, 0, 0, ot_current);
    rand_seed_from_scratchpad();
    fx_init_floor_tiles();
    camera_scripts_init_maybe();
    camera_shot_weights_init();
    ResetGraph(8);
    fight_freeze_maybe = 0;
    pause_request_maybe = 0;
    random_bag_draw(1, -1);
    D_802434D0 = 7;
    D_802434B0 = 0;
    D_802434B4 = 0;
    D_802434D2 = 0;
    D_802434D4 = 9;
    D_802434D6 = 0;
    frame_end_clear();
    for (;;) {
        do {
            ot_compact();
            D_80243148 *= 2;
            frame_end_wait();
#ifndef PORT_PS1
            test_menu_main();
#endif
            *(u16 *)D_802434A0[0] = 0;
            D_8024358E += 1;
            if (*(s16 *)D_8024356A > 0 && ((D_802434F4 | D_802434E8) & 0x20))
                D_80242E70[0] = (D_80242E70[0] + 1) & 1;
        } while (D_80242E70[0] != 0);
#ifdef PORT_PS1
        port_display_sync();
        buf = port_frame_buffer();
#else
        buf = GsGetActiveBuff();
#endif
        ot_active_buffer = buf;
        v1 = 0;
        if (buf == 0)
            v1 = 0xF0;
        D_802434D8 = v1;
        if (D_802438B0[0] != 0)
            D_802434D8 = 0;
#ifdef PORT_PS1
        ot_current = port_lists_open(buf);
#else
        ot_current = (s32)(D_80245D80 + buf * 0x14);
#endif
        ui_ot_buffer_init(buf);
        GsClearOt(0, 0, ot_current);
        main_frame_hook_nop();
        switch (*(s16 *)D_8024356A) {
        case 0:
            loop_init_step();
            break;
        case 1:
            logo_sequence();
            break;
        case 2:
            attract_title_update();
            break;
        case 3:
            copyright_screen_update();
            break;
        case 4:
            arcade_state_step();
            break;
        case 5:
            char_select_screen_run();
            break;
        case 7:
            ranking_screen_update();
            break;
        case 8:
            champion_screen();
            break;
        case 10:
            scene10_nop();
            break;
        case 12:
            scene12_nop();
            break;
#ifdef PORT_PS1
        case 13:
            service_update();
            break;
        case 14:
            mode_menu_update();
            break;
#endif
        case 11:
            scene11_nop();
            break;
        }
#ifdef PORT_PS1
        if (port_display_is_368())
            port_scale_ui_ot((u32 *)ui_ot, (u32 *)D_802434FC);
#endif
        AddPrims(((s32 *)ot_current)[1] + 0x20, ui_ot, ui_ot + 0x20);
        AddPrims(((s32 *)ot_current)[1] + 0xF80, D_802434FC, D_802434FC + 0x20);
    }
}

void h8_slots_init(void);
s32 io_board_init(s8 *, s8 *, u8 *, s32);

/* Copies the loop settings (bytes 0x33..0xD8 of D_803A6688) into the globals, then sends them to the hardware
   (h8_slots_init takes no argument) */
void loop_settings_load(void)
{
    LoopSettings *cfg;

    io_board_init((s8 *)D_8001024C, (s8 *)D_80010240, char_packets, 0);
    cfg = D_803A6688;
    D_8024356E = cfg->unk_033;
    *(s16 *)D_80243588 = cfg->unk_034;
    *(s16 *)D_8024358A = cfg->unk_035;
    *(u16 *)D_80243592 = cfg->unk_036;
    D_8024351C = cfg->unk_037;
    D_80243590 = cfg->unk_039;
    D_80243526 = cfg->unk_03A;
    *(u16 *)D_80243530 = cfg->unk_038;
    *(s16 *)D_802434BC = cfg->unk_03B;
    *(s16 *)D_8024354A = cfg->unk_03C;
    *(u16 *)D_80243516 = cfg->unk_03D;
    D_802434E6 = cfg->unk_040;
    D_80243576 = cfg->unk_03F;
    D_80243520 = cfg->unk_03E;
    D_80243570 = cfg->unk_0D4;
    *(s16 *)D_80243554 = cfg->unk_0D7;
    D_802434DA = cfg->unk_0D8;
    *(u16 *)D_80243578 = *(volatile u16 *)H8_RAM(0x3004);
    h8_slots_init();
}

void tim_load_archive_all(s32 a, s32 b);
void ui_images_load(void);
void text_glyph_table_init(void);
void scene_set_via_logo(s32 a);

void loop_init_step(void)
{
    s16 k = D_80243580[0];
    u16 st = ((u16 *)D_80243580)[0];

    switch (k) {
    case 0:
        tim_load_archive_all(2, 1);
        ui_images_load();
        text_glyph_table_init();
        D_8024351E = 0;
        ((u16 *)D_80243580)[0] += 1;
        break;
    case 1: {
        u16 c = D_8024351E;
        D_8024351E = c + 1;
        if ((s16)c >= 0)
            ((u16 *)D_80243580)[0] = st + 1;
        break;
    }
    case 2:
        scene_set_via_logo(2);
        break;
    }
}

void io_counter_write(s32 reg, s32 value);

/* EXP1 / EXP3 bus delays. */
void io_bus_delays_set(void)
{
    io_counter_write(2, 0x1730FF);
    io_counter_write(3, 0x1536FF);
}

void watchdog_clear_maybe(void)
{
    *(u16 *)D_802434A0[0] = 0;
}

/* Angle of the vector (a, b), 0x10000 = 360 degrees: 0 along +a, 0x4000 along +b */
s32 atan_table_lookup(u32);

u32 angle_to_opponent(s16 a, s16 b)
{
    s16 x;
    s16 y;
    u16 ta, tb;
    u16 r;
    s32 t;

    x = a;
    y = b;
    if (a < 0) {
        s32 w = (u16)a;
        x = -w;
    }
    if (b < 0) {
        s32 w = (u16)b;
        y = -w;
    }
    ta = x;
    tb = y;
    if (ta == tb)
        r = 0x200;
    else if (tb < ta)
        r = atan_table_lookup(((u32)tb << 12) / ta);
    else
        r = 0x400 - atan_table_lookup(((u32)ta << 12) / tb);
    t = r << 4;
    r = t;
    if (a >= 0) {
        if (b >= 0)
            return r;
        return (~t) & 0xFFFF;
    } else {
        if (b < 0)
            return (t + 0x8000) & 0xFFFF;
        return (0x7FFF - t) & 0xFFFF;
    }
}

/* Sine of an angle (sin_table, 4096 steps), clamped, scaled by 8. */
s16 angle_sin(u32 a)
{
    s32 v = sin_table[(a >> 4) & 0xFFF];
    if (v > 0xFFF)
        v = 0xFFF;
    if (v < -0xFFF)
        v = -0xFFF;
    return v << 3;
}

/* Cosine: the same table a quarter turn further. */
s16 angle_cos(u32 a)
{
    s32 v = sin_table[((a << 16) >> 20) + 0x400];
    if (v > 0xFFF)
        v = 0xFFF;
    if (v < -0xFFF)
        v = -0xFFF;
    return v << 3;
}

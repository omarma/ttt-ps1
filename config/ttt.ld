/* Memory of the PS1 program, in order: data, code, more data, variables, window of the overlays.

   tools/build.py reads the names of the objects here and builds them:
     src/FOLDER/UNIT.o       from the C file; every file of src/port is taken as well, by the wildcards
     psyq/LIBRARY/MODULE.o   from the PsyQ 4.4 libraries, changed by config/psyq_changes.tsv
     rom/ROUTINE.o           from the arcade program (config/rom_routines.tsv)
   A name like 800F8E38 is the address of the unit in the arcade program, whose order is kept.
   .rodata.table.FUNCTION.N is the Nth jump table of a function, .ovl.X the code of the overlay X, .rules.X the piece X of
   the code of the modes (tools/overlays.py). ". += N" is a gap that the data after it needs. */
ENTRY(__SN_ENTRY_POINT)
SECTIONS
{
  .main 0x80010000 : SUBALIGN(4)
  {
    start.o(.text);

    /* ---- data, first part */
    src/data/game/data1_80010008.o(.data);
    . += 0x3;
    src/fight/800FB148.o(.rodata.table.move_prop_effects.0);
    src/fight/800FB148.o(.rodata.table.move_prop_effects.1);
    src/data/game/data1_80010340.o(.data);
    src/fight/800FD268.o(.rodata.table.cancel_cond_test.0);
    src/fight/800FD268.o(.rodata.table.cancel_on_hit_cond_test.0);
    src/fight/800FD268.o(.rodata.table.fighter_move_advance.0);
    src/data/game/data1_80010734.o(.data);
    src/fight/800FD268.o(.rodata.table.fighter_command_test.0);
    src/data/game/data1_80010790.o(.data);
    src/characters/80105B34.o(.rodata.table.replay_state_step.0);
    src/data/game/data1_80010E7C.o(.data);
    src/data/game/data1_80010F38.o(.data);
    src/data/game/data1_8001100C.o(.data);
    . += 0x3;
    src/characters/8010FBA4.o(.rodata.table.round_phase_step.0);
    src/rules/801103C8.o(.rodata.table.round_hud_update_maybe.0);
    src/data/game/data1_800112AC.o(.data);
    src/rules/801103C8.o(.rodata.table.fighter_push_radii_set.0);
    src/rules/801103C8.o(.rodata.table.fighter_motion_update.0);
    src/rules/801103C8.o(.rodata.table.fighter_motion_update.1);
    src/data/game/data1_800113F8.o(.data);
    src/rules/80113ADC.o(.rodata.table.ko_voice_choose.0);
    src/data/game/data1_80011468.o(.data);
    src/rules/80113ADC.o(.rodata.table.laser_select.0);
    src/data/game/data1_800168A8.o(.data);
    src/effects/8011D454.o(.rodata.table.hit_fx_spawn.0);
    src/data/game/data1_8001B074.o(.data);
    src/sound/80125B74.o(.rodata.table.text_printf.0);
    src/data/game/data1_8001E808.o(.data);
    . += 0x4;
    src/data/game/data1_8001E8C8.o(.data);
    src/game_text/80128028.o(.rodata.table.logo_sequence.0);
    src/data/game/data1_8001ECD8.o(.data);
    . += 0x2;
    src/data/game/data1_8001ED88.o(.data);
    . += 0x3;
    src/data/game/data1_8001F0EC.o(.data);
    src/system/8012F5B8.o(.rodata.table.vram_task_run.0);
    src/system/8012F5B8.o(.rodata.table.system_sequencer_step.0);
    src/system/8012F5B8.o(.rodata.table.system_sequencer_step.1);
    src/data/game/data1_8001F1D8.o(.data);
    src/attract/80130000.o(.rodata.table.copyright_draw.0);
    src/attract/80130000.o(.rodata.table.attract_title_update.0);
    src/data/game/data1_8001F2A8.o(.data);
    src/data/game/data1_8001F684.o(.data);
    src/ai/8013E780.o(.rodata.table.ai_action_class_draw_maybe.0);
    src/ai/8013E780.o(.rodata.table.ai_action_class_draw_maybe.1);
    src/ai/8013E780.o(.rodata.table.ai_action_plan_run_maybe.0);
    src/ai/8013E780.o(.rodata.table.ai_reaction_run_maybe.0);
    src/ai/8013E780.o(.rodata.table.ai_reaction_run_maybe.1);
    src/data/game/data1_8001FBD4.o(.data);
    src/ai/8014671C.o(.rodata.table.camera_state_update_maybe.0);
    src/ai/8014671C.o(.rodata.table.camera_state_update_maybe.1);
    src/ai/8014671C.o(.rodata.table.camera_phase_update.0);
    src/ai/8014671C.o(.rodata.table.camera_shot_start_maybe.0);
    src/data/game/data1_80020364.o(.data);
    src/camera/8014C00C.o(.rodata.table.camera_track_shot_update.0);
    src/data/game/data1_80020B54.o(.data);
    src/data/game/data1_80022C30.o(.data);
    src/data/game/data1_80022CF0.o(.data);
    src/stage/80153738.o(.rodata.table.fx_update_draw.0);
    src/data/game/data1_80022FB8.o(.data);
    src/data/game/data1_800238E8.o(.data);
    src/data/game/data1_80024038.o(.data);
    src/data/game/data1_80026DF8.o(.data);
    src/stage/8015CE68.o(.rodata.table.stage_vram_anim_update.0);
    src/data/game/data1_80028AA4.o(.data);
    . += 0x6;
    src/ending/801600C0.o(.rodata.table.draw_records_page.0);
    src/data/game/data1_800294C8.o(.data);
    src/menus/801650D8.o(.rodata.table.select_fighter_setup_step.0);
    src/menus/801650D8.o(.rodata.table.round_start_step.0);
    src/data/game/data1_80029834.o(.data);
    src/menus/8016AEFC.o(.rodata.table.select_slot_state.0);
    src/data/game/data1_80029C08.o(.data);
    src/menus/8016AEFC.o(.rodata.table.char_select_screen_run.0);
    src/menus/8016AEFC.o(.rodata.table.vs_screen_step.0);
    src/menus/80175E6C.o(.rodata.table.draw_digit_sprite.0);
    src/data/game/data1_80029CA8.o(.data);
    src/data/game/data1_8002A9E0.o(.data);
    . += 0x4;
    src/data/game/data1_800F7114.o(.data);
    src/data/game/data1_800F74A8.o(.data);
    . += 0x6;
    src/data/game/data1_800F7A0C.o(.data);
    . += 0x3;
    src/data/game/data1_800F7C60.o(.data);
    . += 0x2;
    psyq/LIBC2/PRNT.o(.rdata);
    psyq/LIBGPU/SYS.o(.rdata);
    psyq/LIBGPU/TMD.o(.rdata);
    psyq/LIBGS/GS_123.o(.rdata);
    psyq/LIBETC/VSYNC.o(.rdata);
    psyq/LIBC2/PUTS.o(.rdata);
    psyq/LIBETC/INTR.o(.rdata);
    psyq/LIBETC/INTR_DMA.o(.rdata);
    psyq/LIBSN/_UDIVMOD.o(.rdata);

    /* ---- code of the game */
    src/loop/800F8E38.o(.text);
    src/loop/800F9828.o(.text);
    src/loop/800FA9DC.o(.text);
    src/fight/800FB148.o(.text);
    src/fight/800FC654.o(.text);
    src/fight/800FD268.o(.text);
    src/fight/80102A38.o(.text);
    src/characters/80105B34.o(.text);
    src/characters/80108208.o(.text);
    src/characters/8010BC88.o(.text);
    src/characters/8010D6D8.o(.text);
    src/characters/8010FBA4.o(.text);
    src/rules/801103C8.o(.text);
    src/rules/80113ADC.o(.text);
    src/game_rare/8011707C.o(.text);
    src/game_rare/80119438.o(.text);
    src/effects/8011C204.o(.text);
    src/effects/8011D454.o(.text);
    src/effects/80122094.o(.text);
    src/effects/80123794.o(.text);
    src/sound/80125188.o(.text);
    src/sound/80125B74.o(.text);
    src/game_text/80128028.o(.text);
    src/game_text/80129A24.o(.text);
    src/system/8012D31C.o(.text);
    src/system/8012D974.o(.text);
    src/system/8012E3C8.o(.text);
    src/system/8012F5B8.o(.text);
    src/attract/80130000.o(.text);
    src/attract/80132030.o(.text);
    src/ai/80135048.o(.text);
    src/ai/8013E780.o(.text);
    src/ai/80143C84.o(.text);
    src/ai/80144428.o(.text);
    src/ai/8014671C.o(.text);
    src/camera/8014C00C.o(.text);
    src/stage/801501C4.o(.text);
    src/stage/80153738.o(.text);
    src/stage/80156CB8.o(.text);
    src/stage/8015A584.o(.text);
    src/stage/8015CE68.o(.text);
    src/ending/801600C0.o(.text);
    src/ending/80163554.o(.text);
    src/menus/801650D8.o(.text);
    src/menus/80167CF8.o(.text);
    src/menus/8016AEFC.o(.text);
    src/menus/80175E6C.o(.text);
    src/namco_io/8017A0BC.o(.text);
    src/namco_io/8017B480.o(.text);
    src/namco_io/8017B74C.o(.text);
    src/namco_io/8017B794.o(.text);
    src/namco_io/8017B9E0.o(.text);
    rom/func_8018666C.o(.text);
    src/loop/*.o(.rodata .rdata);
    src/fight/*.o(.rodata .rdata);
    src/characters/*.o(.rodata .rdata);
    src/rules/*.o(.rodata .rdata);
    src/game_rare/*.o(.rodata .rdata);
    src/effects/*.o(.rodata .rdata);
    src/sound/*.o(.rodata .rdata);
    src/game_text/*.o(.rodata .rdata);
    src/system/*.o(.rodata .rdata);
    src/attract/*.o(.rodata .rdata);
    src/ai/*.o(.rodata .rdata);
    src/camera/*.o(.rodata .rdata);
    src/stage/*.o(.rodata .rdata);
    src/ending/*.o(.rodata .rdata);
    src/menus/*.o(.rodata .rdata);
    src/namco_io/*.o(.rodata .rdata);
    src/[!p]*/*.o(.rodata.table.*);

    /* ---- libraries */
    . = ALIGN(16);
    rom/SetRCnt.o(.text);
    rom/GetRCnt.o(.text);
    rom/StartRCnt.o(.text);
    rom/StopRCnt.o(.text);
    rom/ResetRCnt_maybe.o(.text);
    rom/ChangeClearPAD.o(.text);
    rom/counters_end.o(.text);
    psyq/LIBC2/MEMSET.o(.text);
    psyq/LIBC2/RAND.o(.text);
    psyq/LIBC2/STRLEN.o(.text);
    psyq/LIBC2/PRINTF.o(.text);
    psyq/LIBC2/PRNT.o(.text);
    psyq/LIBC2/MEMCHR.o(.text);
    psyq/LIBC2/PUTCHAR.o(.text);
    psyq/LIBAPI/A53.o(.text);
    psyq/LIBC2/EXIT.o(.text);
    psyq/LIBGPU/SYS.o(.text);
    psyq/LIBAPI/C73.o(.text);
    psyq/LIBC2/MEMCPY.o(.text);
    psyq/LIBGPU/TMD.o(.text);
    psyq/LIBGPU/P00.o(.text);
    psyq/LIBGPU/P01.o(.text);
    psyq/LIBGPU/P06.o(.text);
    psyq/LIBGPU/P07.o(.text);
    psyq/LIBGPU/P10.o(.text);
    psyq/LIBGPU/P11.o(.text);
    psyq/LIBGPU/P16.o(.text);
    psyq/LIBGPU/P17.o(.text);
    psyq/LIBGPU/P19.o(.text);
    psyq/LIBGPU/P33.o(.text);
    psyq/LIBGPU/P41.o(.text);
    psyq/LIBGS/GS_001.o(.text);
    psyq/LIBGS/GS_002.o(.text);
    psyq/LIBGS/GS_003.o(.text);
    psyq/LIBGS/GS_006.o(.text);
    psyq/LIBGS/GS_007.o(.text);
    psyq/LIBGS/GS_010.o(.text);
    psyq/LIBGS/GS_013.o(.text);
    psyq/LIBGS/GS_101.o(.text);
    psyq/LIBGS/GS_102.o(.text);
    psyq/LIBGS/GS_103.o(.text);
    psyq/LIBGS/GS_104.o(.text);
    psyq/LIBGS/GS_106.o(.text);
    psyq/LIBGS/GS_111.o(.text);
    psyq/LIBGS/GS_113.o(.text);
    psyq/LIBGS/GS_115.o(.text);
    psyq/LIBGS/GS_121.o(.text);
    psyq/LIBGS/GS_123.o(.text);
    psyq/LIBGS/GS_131.o(.text);
    psyq/LIBGS/MATRIX.o(.text);
    psyq/LIBGS/GS_119.o(.text);
    psyq/LIBGS/GS_133.o(.text);
    psyq/LIBGTE/GEO_00.o(.text);
    psyq/LIBGTE/GEO_01.o(.text);
    psyq/LIBGTE/COR_05.o(.text);
    psyq/LIBGTE/MSC00.o(.text);
    psyq/LIBGTE/MSC01.o(.text);
    psyq/LIBGTE/MSC02.o(.text);
    psyq/LIBGTE/MTX_004.o(.text);
    psyq/LIBGTE/MTX_005.o(.text);
    psyq/LIBGTE/MTX_01.o(.text);
    psyq/LIBGTE/MTX_02.o(.text);
    psyq/LIBGTE/MTX_03.o(.text);
    psyq/LIBGTE/MTX_04.o(.text);
    psyq/LIBGTE/MTX_05.o(.text);
    psyq/LIBGTE/MTX_06.o(.text);
    psyq/LIBGTE/MTX_09.o(.text);
    psyq/LIBGTE/MTX_11.o(.text);
    psyq/LIBGTE/MTX_12.o(.text);
    psyq/LIBGTE/REG10.o(.text);
    psyq/LIBGTE/REG11.o(.text);
    psyq/LIBGTE/REG12.o(.text);
    psyq/LIBGTE/REG13.o(.text);
    psyq/LIBGTE/SMP_00.o(.text);
    psyq/LIBGTE/SMP_05.o(.text);
    psyq/LIBGTE/CMB_16.o(.text);
    psyq/LIBGTE/FGO_00.o(.text);
    psyq/LIBGTE/FGO_01.o(.text);
    psyq/LIBGTE/FGO_02.o(.text);
    psyq/LIBGTE/FGO_05.o(.text);
    psyq/LIBGTE/RATAN.o(.text);
    psyq/LIBGTE/PATCHGTE.o(.text);
    psyq/LIBAPI/A36.o(.text);
    psyq/LIBAPI/A37.o(.text);
    psyq/LIBAPI/C68.o(.text);
    psyq/LIBETC/VSYNC.o(.text);
    psyq/LIBAPI/L10.o(.text);
    psyq/LIBC2/PUTS.o(.text);
    psyq/LIBETC/INTR.o(.text);
    psyq/LIBAPI/A23.o(.text);
    psyq/LIBAPI/A24.o(.text);
    psyq/LIBAPI/A25.o(.text);
    rom/_96_remove.o(.text);
    psyq/LIBC2/SETJMP.o(.text);
    psyq/LIBETC/INTR_VB.o(.text);
    psyq/LIBETC/INTR_DMA.o(.text);
    psyq/LIBETC/VMODE.o(.text);
    psyq/LIBMATH/FIXDFSI.o(.text);
    psyq/LIBMATH/DBSHIFT.o(.text);
    psyq/LIBMATH/FLTSIDF.o(.text);
    psyq/LIBMATH/DBSHIFTU.o(.text);
    psyq/LIBMATH/MULDF3.o(.text);
    psyq/LIBMATH/ADDMANT.o(.text);
    psyq/LIBMATH/SUBDF3.o(.text);
    psyq/LIBMATH/ADDDF3.o(.text);
    psyq/LIBMATH/MAINASU.o(.text);
    psyq/LIBMATH/NEGDF2.o(.text);
    psyq/LIBMATH/FERR.o(.text);
    psyq/LIBAPI/A07.o(.text);
    psyq/LIBSN/_DIVDI3.o(.text);
    psyq/LIBSN/_UDIVMOD.o(.text);

    /* ---- code of the port */
    EXCLUDE_FILE(src/port/card.o src/port/modes.o src/port/service.o src/port/versus.o) src/port/*.o(.text .text.*);
    overlay_stubs.o(.text);

    /* ---- data, second part */
    data2_START = .;
    src/data/game/data2_801933D4.o(.data);
    src/data/game/data2_8019340C.o(.data);
    src/data/game/data2_80193458.o(.data);
    psyq/LIBC2/CTYPE.o(.data);
    psyq/LIBC2/PUTCHAR.o(.data);
    psyq/LIBGPU/SYS.o(.data);
    psyq/LIBGTE/SINCOS.o(.data);
    psyq/LIBGTE/MSC00.o(.data);
    psyq/LIBGTE/SQRTBL.o(.data);
    psyq/LIBGTE/MSC02.o(.data);
    psyq/LIBGTE/CSTBL.o(.data);
    psyq/LIBGTE/RATAN.o(.data);
    psyq/LIBETC/VSYNC.o(.data);
    psyq/LIBETC/INTR.o(.data);
    psyq/LIBETC/INTR_VB.o(.data);
    psyq/LIBETC/INTR_DMA.o(.data);
    psyq/LIBETC/VMODE.o(.data);
    psyq/LIBMATH/FERR.o(.data);
    src/data/game/data2_80242CB8.o(.data);
    . += 0x2;
    EXCLUDE_FILE(src/port/card.o src/port/modes.o src/port/service.o src/port/versus.o) src/port/*.o(.rodata .rodata.* .data .data.*);
    overlay_stubs.o(.data);
  }
  /* What the start code puts in $gp, as the arcade does; nothing is addressed through it */
  _gp = data2_START + 0xaf8ec;

  .bss ALIGN(16) (NOLOAD) : SUBALIGN(4)
  {
    bss_START = .;
    src/data/game/bss_802434A0.o(.bss);
    psyq/LIBC2/RAND.o(.bss);
    psyq/LIBC2/PUTCHAR.o(.bss);
    psyq/LIBGPU/SYS.o(.bss);
    _que = .;            . += 0x300;
    psyq/LIBGPU/TMD.o(.bss);
    psyq/LIBGS/GS_001.o(.bss);
    PSDOFSX = .;         . += 0x4;
    PSDOFSY = .;         . += 0x4;
    PSDBASEX = .;        . += 0x4;
    PSDBASEY = .;        . += 0x4;
    POSITION = .;        . += 0x8;
    GsDRAWENV = .;       . += 0x60;
    GsDISPENV = .;       . += 0x14;
    GsORGOFSX = .;       . += 0x2;
    GsORGOFSY = .;       . += 0x2;
    CLIP2 = .;           . += 0x8;
    PSDCNT = .;          . += 0x4;
    PSDIDX = .;          . += 0x2;
    PSDGPU = .;          . += 0x2;
    HWD0 = .;            . += 0x4;
    VWD0 = .;            . += 0x4;
    GsCLIP3far = .;      . += 0x4;
    GsLIGHT_MODE = .;    . += 0x4;
    GsCLIP3near = .;     . += 0x8;
    GsLIGHTWSMATRIX = .; . += 0x20;
    _LC = .;             . += 0x20;
    GsWSMATRIX_ORG = .;  . += 0x20;
    GsWSMATRIX = .;      . += 0x20;
    GsIDMATRIX2 = .;     . += 0x20;
    DSTACK = .;          . += 0x80;
    psyq/LIBGTE/PATCHGTE.o(.bss);
    src/port/*.o(.bss .bss.* .sbss .sbss.* COMMON .scommon);
    . = ALIGN(16);
    ovl_slot_START = .;
  }

  /* ---- overlays: all at the same address, the game's functions in the order of the units, then those of the port */
  OVERLAY ovl_slot_START : NOCROSSREFS AT(0x90000000)
  {
    .ovl_ATTRACT
    {
      src/[!p]*/*.o(.ovl.ATTRACT);
      . = ALIGN(16); src/port/modes.o(.text);
      . = ALIGN(16); src/port/modes.o(.rodata);
      . = ALIGN(16); src/port/card.o(.text);
      . = ALIGN(16); src/port/card.o(.rodata.table.*);
      . = ALIGN(16); src/port/card.o(.rodata);
      . = ALIGN(16); src/port/cdrom.o(.ovl.ATTRACT);
      . = ALIGN(16); src/port/moves_set.o(.ovl.ATTRACT);
      . = ALIGN(16); src/port/movie.o(.ovl.ATTRACT);
      . = ALIGN(16); src/port/rules.o(.ovl.ATTRACT);
      . = ALIGN(16); src/port/spu_store.o(.ovl.ATTRACT);
    }
    .ovl_FIGHT
    {
      src/[!p]*/*.o(.ovl.FIGHT);
    }
    .ovl_MATCH
    {
      src/[!p]*/*.o(.ovl.MATCH);
      . = ALIGN(16); src/port/anims_curves.o(.ovl.MATCH);
      . = ALIGN(16); src/port/decor.o(.ovl.MATCH);
      . = ALIGN(16); src/port/flat_floor.o(.ovl.MATCH);
      . = ALIGN(16); src/port/lz4.o(.ovl.MATCH);
      . = ALIGN(16); src/port/moves_set.o(.ovl.MATCH);
      . = ALIGN(16); src/port/rules.o(.ovl.MATCH);
      . = ALIGN(16); src/port/sounds.o(.ovl.MATCH);
      . = ALIGN(16); src/port/unknown.o(.ovl.MATCH);
    }
    .ovl_MENUS
    {
      src/[!p]*/*.o(.ovl.MENUS);
      . = ALIGN(16); src/port/service.o(.text);
      . = ALIGN(16); src/port/service.o(.rodata);
      . = ALIGN(16); src/port/service.o(.rodata.table.*);
    }
    .ovl_RANKS
    {
      src/[!p]*/*.o(.ovl.RANKS);
      . = ALIGN(16); src/port/decor.o(.ovl.RANKS);
      . = ALIGN(16); src/port/flat_floor.o(.ovl.RANKS);
    }
    .ovl_SELECT
    {
      src/[!p]*/*.o(.ovl.SELECT);
      . = ALIGN(16); src/port/versus.o(.text);
      . = ALIGN(16); src/port/versus.o(.rodata);
    }
  }
  . = ALIGN(16);
  ovl_slot_END = .;

  /* ---- code of the modes (src/port/rules.c): the piece of the mode being played, then the computer */
  rules_slot_START = .;
  rules_code = .;
  OVERLAY rules_slot_START : NOCROSSREFS AT(0xA0000000)
  {
    .rules_ONE
    {
      src/port/rules.o(.rules.ONE.head);
      src/[!p]*/*.o(.rules.ONE);
      src/port/rules.o(.rules.ONE);
    }
    .rules_TEAM
    {
      src/port/rules.o(.rules.TEAM.head);
      src/[!p]*/*.o(.rules.TEAM);
    }
  }
  . = ALIGN(16);
  rules_ai_START = .;
  .rules_AI rules_ai_START : AT(0xA1000000)
  {
    src/[!p]*/*.o(.rules.AI);
  }
  . = ALIGN(16);
  rules_slot_END = .;
  bss_END = .;

  /DISCARD/ : { *(*); }
}

/* The end of the variables must stay below the stack */
stack_BOTTOM = 0x801FDE00;
ASSERT(bss_END <= stack_BOTTOM, "not enough memory left for the stack");

/* Places of the overlays, then of the pieces of the modes, in their file: each one starts on a sector */
ovl_ATTRACT_size = SIZEOF(.ovl_ATTRACT);
ovl_FIGHT_size = SIZEOF(.ovl_FIGHT);
ovl_MATCH_size = SIZEOF(.ovl_MATCH);
ovl_MENUS_size = SIZEOF(.ovl_MENUS);
ovl_RANKS_size = SIZEOF(.ovl_RANKS);
ovl_SELECT_size = SIZEOF(.ovl_SELECT);
rules_AI_size = SIZEOF(.rules_AI);
rules_ONE_size = SIZEOF(.rules_ONE);
rules_TEAM_size = SIZEOF(.rules_TEAM);
ovl_ATTRACT_offset = 0;
ovl_FIGHT_offset = ovl_ATTRACT_offset + ALIGN(ovl_ATTRACT_size, 2048);
ovl_MATCH_offset = ovl_FIGHT_offset + ALIGN(ovl_FIGHT_size, 2048);
ovl_MENUS_offset = ovl_MATCH_offset + ALIGN(ovl_MATCH_size, 2048);
ovl_RANKS_offset = ovl_MENUS_offset + ALIGN(ovl_MENUS_size, 2048);
ovl_SELECT_offset = ovl_RANKS_offset + ALIGN(ovl_RANKS_size, 2048);
rules_AI_offset = ovl_SELECT_offset + ALIGN(ovl_SELECT_size, 2048);
rules_ONE_offset = rules_AI_offset + ALIGN(rules_AI_size, 2048);
rules_TEAM_offset = rules_ONE_offset + ALIGN(rules_ONE_size, 2048);
rules_STYLES_offset = rules_TEAM_offset + ALIGN(rules_TEAM_size, 2048);

/* Functions of the arcade that are not in the program: port_removed stops it and shows who called */
INCLUDE removed.ld

/* Tables that the port keeps elsewhere, and names of a place inside an object */
reaction_sets = moves_dyn;
hit_lists = moves_dyn;
char_work = replay_frames - 0x16800;
D_802C35A0 = replay_sounds - 0xF00;
D_803A8350 = bss_END;
D_802430D2 = D_802430D0 + 0x2;
D_8029EF12 = players + 0x1A;
D_8029F41C = players + 0x524;
D_8029F434 = players + 0x53C;
D_802A0958 = players + 0x1A60;
D_802A0972 = players + 0x1A7A;
D_802A0D3E = players + 0x1E46;
D_802A0E94 = players + 0x1F9C;
D_802FDE60 = D_802FDE58 + 0x8;
D_802FDFF8 = D_802FDE58 + 0x1A0;
D_802FE05C = D_802FDE58 + 0x204;
D_802FE0B4 = D_802FDE58 + 0x25C;
D_802FE0BC = D_802FDE58 + 0x264;
D_802FE0BE = D_802FDE58 + 0x266;
D_802FE0C8 = D_802FDE58 + 0x270;
D_802FE21A = D_802FE218 + 0x2;
D_802FE21D = D_802FE218 + 0x5;
D_802FE21E = D_802FE218 + 0x6;
D_802FE220 = D_802FE218 + 0x8;
D_802FE224 = D_802FE218 + 0xC;
D_802FE23A = D_802FE218 + 0x22;
D_802FE23B = D_802FE218 + 0x23;
D_802FE23F = D_802FE218 + 0x27;
D_802FE244 = D_802FE218 + 0x2C;
D_802FE3C4 = D_802FE3B0 + 0x14;
D_802FE3D4 = D_802FE3B0 + 0x24;
D_802FE4F4 = D_802FE4F0 + 0x4;
D_802FE4FC = D_802FE4F0 + 0xC;
D_8031DB90 = stage_packets;
D_80354100 = char_select + 0x78;
D_80354104 = char_select + 0x7C;
D_80354108 = char_models;
D_803A614A = D_803A5388 + 0xDC2;
D_803A615E = D_803A5388 + 0xDD6;
D_803A66B0 = D_803A6688 + 0x28;
D_803A66BB = D_803A6688 + 0x33;
D_803A675C = D_803A6688 + 0xD4;
D_803A6760 = D_803A6688 + 0xD8;
GsIDMATRIX = D_80194344;

/* Library functions and variables under the names that src/ gives them */
D_803A81E8 = GsDISPENV + 8;
GsDrawOt_maybe = GsDrawOt;
SetPolyF4_maybe = SetPolyF4;
SetPolyFT4_maybe = SetPolyFT4;
SetPolyGT4_maybe = SetPolyGT4;
SetSemiTrans_maybe = SetSemiTrans;
SetShadeTex_maybe = SetShadeTex;
func_801867FC = ChangeClearPAD;
func_80186A0C = strlen;
func_8018D2BC = GsSetClip2D;
func_8018D3EC = GsSetOrign;
func_8018D40C = GsSetNearClip;
func_8018D41C = GsSetFarClip;
func_8018D5BC = GsSetProjection;
func_8019054C = SetGeomOffset;
func_8019078C = NormalClip;
libgpu_tab = GPU_printf - 0x44;
world_matrix = GsWSMATRIX;

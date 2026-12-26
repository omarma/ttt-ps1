/* Functions of src/port/ that the code of the game calls under #ifdef PORT_PS1. Included by common.h in the PS1
 * build only. */
#ifndef PORT_PS1_H
#define PORT_PS1_H

int movie_start(int film);
int movie_frame(void);
void cd_movie_stop(void);               /* cdrom.c: at once, whatever the movie was doing */

/* Shared RAM of the H8 coprocessor (0x1F080000-0x1F083FFF on the arcade board), simulated; the settings EEPROM of
 * the cabinet has a part of it (fake_h8.c, cabinet.c). */
extern unsigned char h8_ram[];
void port_card_logo(int step, int scene);       /* memory card, on the way to the title (card.c) */
void port_card_write(void);

/* Called at the start of main: the port takes over the two routines of libgpu that talk to the GPU, display in
 * 512x240 with two buffers (boot.c). */
void port_init(void);

/* Data of the ROM boards, read from the disc (host_rom.c). rom = 0: banked ROMs, rom = 1: main program ROM (address
 * 0x04000000 + offset). Returns dest. */
unsigned int rom_read(unsigned int dest, unsigned int addr, int len, int rom);

/* Once per frame inside frame_end_wait, in place of snd_poll_hw_ports (which it calls afterwards): pads, coins
 * (Select), h8_ram (fake_h8.c). */
void fake_h8(void);

/* Called in the wait of frame_end_wait: reads the pads during VBlank when the frame is early enough. */
void pads_read_ahead(void);

/* One frame of advance during the rounds (frame_queue.c). */
void port_frame_commit(void);
int port_frame_free(void);
int port_frame_buffer(void);
int port_lists_open(int b);
unsigned int port_ui_base(void);
unsigned int port_ui_size(void);
void port_frame_gpu_wait(void);
void port_frame_flush(void);
void port_frame_presented(void);
void port_frame_vblank(void);
int port_frame_gpu_late(void);
extern int vram_task_limit;             /* end of the VRAM tasks of the queued frame */
unsigned int port_tasks_open(void);
void port_tasks_close(unsigned int sr);
void port_tasks_done(void);

/* Mokujin and Tetsujin: another style in each round. */
int anims_ps1_round_change(void);       /* anims_curves.c: its animations */
int mokujin_styles_draw(void);          /* game_text/80128028.c */
int mokujin_round_load(void);           /* loop/800F9828.c */

/* Service menu, in place of test_menu_main: opened by L2 + R2 held during the attract. Pause, vibration of the pads. */
void service_update(void);              /* service.c, scene 13 */
int port_service_asked(void);           /* fake_h8.c */
void pad_rumble(int port, int small, int big, int frames);
extern unsigned char port_paused;       /* pause.c */
int port_pause_step(void);
int port_select_pressed(void);          /* Select on the pads of the players, one bit each, since the last call */
void port_game_leave(void);
extern unsigned char port_since_start[2];    /* character select: frames left to press Select after Start */

/* The matches have their own layout of the VRAM (four fighters at full resolution) and a display 368 pixels wide;
 * their HUD is laid out for 512 and scaled (vram.c). */
int port_vram_combat(void);
int port_display_is_368(void);
void port_vram_upload_half4(unsigned int dx, unsigned int dy, int w, int h, const unsigned short *src);
void port_display_sync(void);
void port_display_reset(void);
void port_gte_512_push(void);
void port_gte_512_pop(void);
void port_scale_ui_ot(unsigned int *ui_ot_head, unsigned int *bg_ot_head);

/* Polygon packets [start, end): texture coordinates and pages of the System 12 -> VRAM of the PS1, and a mark (bit
 * 15 of the page) that says so. words = size of a packet in words, or 0 (from its command). */
void port_srcx(void *start, void *end, int words);

/* AddPrim for the code that writes CLUT, page and UV again every frame: translates, marks, then AddPrim. */
void port_addprim(void *ot, void *prim);

/* Ground record of 3 words (ground_build): translated by way of an FT4; copy receives the same result. */
void port_ground_rec(unsigned int *rec, unsigned int *copy);

/* Stage packet made at stage_packets + 4 * old (and + 0xFA00) up to new (stage_packets_build). */
void port_stage_packet(int old_idx, int new_idx);

/* Partner change without a rebuild (characters/80108208.c, port_partner_step). */
extern unsigned char port_shadow_due[2];        /* shadow chains to write, a bit per fighter, for each buffer */
#define PORT_PARTS 24
extern unsigned char port_light_due[2];         /* fighters to light in this buffer: their packets hold old colours */
extern unsigned char port_partner_parts[2];     /* parts of the resting fighter already prepared, by side */
extern unsigned char port_partner_far;          /* a bit per side: the active fighter is in the packet slot side + 2 */
extern unsigned char port_partner_lost;         /* same bits: that slot has served as loading scratch since */
extern unsigned char port_tag_quick;            /* a partner change that writes no packet is under way */
extern unsigned char port_glow_loaded;          /* a bit per texture zone: its sword glow is in VRAM */
void port_partner_step(void);

/* Buffers that are idle while something loads (memory.c). */
unsigned char *port_scratch_lo(void);
unsigned char *port_scratch_hi(void);
unsigned char *port_scratch_mdec(void);
void port_mdec_tables_load(void);

/* Move tables of the match (moves_set.c). */
void moves_ps1_init(void);
void moves_ps1_match_reset(void);
void moves_ps1_preload_table(int table);
void moves_ps1_fill_slot(int slot, int table);
void *moves_ps1_get(int slot, int n);
void *moves_ps1_dir_get(const void *dir_ptr, int n);
int moves_ps1_pose_list_test(int anim, short n);
unsigned int moves_ps1_pack_ptr(const void *ptr);
void *moves_ps1_unpack_ptr(unsigned int tok);
void *moves_ps1_mdec_buf(void);
void moves_ps1_match_build(void);
void *moves_ps1_spare(unsigned int *size);
void anims_curves_store_drop(void);
void sound_match_load(void);                    /* sounds.c */
void sound_release(void);
void cd_rings_hold(unsigned int top);           /* cdrom.c */
void cd_pack(unsigned int n);                   /* cdrom.c: where the next reads are on the disc, as in port/port.h */
void credits_open(void);                        /* moves_set.c: end credits, nothing is in place yet */
int port_credits_kept(unsigned int i, unsigned int id);         /* moves_set.c: 1 if it is still there */
void replay_moves_load(int slot);               /* moves_set.c */
void cd_pack_ahead(unsigned int n, int start);  /* the start of that pack, while the screen before it ends */
#define CD_PACK_MENUS       2           /* the overlay after the selection */
#define CD_AHEAD_FRAMES     48          /* pause, seek and 80 KB */
#define CD_PACK_END         9
#define CD_PACK_FIGHTERS    25          /* + Player.charno */
extern unsigned int animc_spill_end;            /* anims_curves.c: end of the animations in sound RAM */

/* Lightened character models and the size of their GPU packets (models_ps1.c). */
#define PORT_MODEL_SLOT_SIZE 0x8000
#define PORT_PKT_SLOT_SIZE   0x9600     /* the largest model needs 38,296 bytes (installer/convert/models.py) */
#define PORT_SHAD_SLOT_SIZE  0x0600
#define PORT_PKT_BUF_STRIDE  (4 * PORT_PKT_SLOT_SIZE + 4 * PORT_SHAD_SLOT_SIZE)

void models_ps1_load(unsigned int archive, short file, void *dest);

/* Guests from Tekken 3 on PS1 (installer/convert/guests.py). 0x22 and 0x23 mean "none" and "random" in the menus.
 * The tables indexed by character or by move table have no row for them: they borrow one from a TTT fighter. */
#define PORT_CHAR_DRB       0x24
#define PORT_CHAR_GON       0x25
#define PORT_IS_GUEST(c)    ((unsigned int)((c) - PORT_CHAR_DRB) < 2u)
#define PORT_TABLE_DRB      33
#define PORT_TABLE_GON      34
#define PORT_MODEL_DRB      0x78
#define PORT_MODEL_GON      0x7A
#define PORT_COSTUMES       0x130
#define PORT_GUEST_TEXTURES     0x032D0000u                             /* in ttt-banked.bin */
#define PORT_GUEST_TEXTURE      0xC000u
#define PORT_GUEST_ICONS        (PORT_GUEST_TEXTURES + 4u * PORT_GUEST_TEXTURE)
#define PORT_GUEST_ICON         0x1000u
#define PORT_GUEST_PORTRAITS    (PORT_GUEST_ICONS + 2u * PORT_GUEST_ICON)
#define PORT_GUEST_PORTRAIT     0xA000u
#define PORT_GUEST_GAS          (PORT_GUEST_PORTRAITS + 2u * PORT_GUEST_PORTRAIT)
#define PORT_GUEST_NAMES        (PORT_GUEST_GAS + 0x7000u)
#define PORT_GAS_X          128         /* their cloud, in the free part of the VRAM of the fighter: 64 x 128 */
#define PORT_GAS_CLUT_X     224
int port_guests_present(void);
void gon_face_load(int model, int px, int py, int cx, int cy);
#define PORT_GUEST_SPRITES 0xB6           /* of D_803A5388: icons of the two guests, then their names */
void guest_sprite_load(int k, unsigned short id, short x, short y, short dx, short dy, unsigned short clut_y,
    unsigned char mode);
int port_char_idx(int c);               /* guests.c: the character whose rows serve for c */
int port_table_base(int t);             /* the move table whose scripts (AI) serve for t */
void *port_cancel_call(const void *c);  /* moves_set.c: the shared entries that a cancel 0x800D calls */
int port_key_table(int t);              /* the one that the tests of the cancels (key_test) see: none for the guests */
const void *moves_ps1_guest_script(int id);     /* sound script 0x4xx (Dr. B.) or 0x5xx (Gon) */

/* Matrix products of the port, in place of the PsyQ ones (matrices.c). */
#define CompMatrixLV port_CompMatrixLV
#define CompMatrix   port_CompMatrix
#define MulMatrix0   port_MulMatrix0
void part_matrices_set(const void *light, const void *world, const void *part);

/* Animations of the match (anims_curves.c). */
void anims_ps1_init(void);
void anims_ps1_match_reset(void);
void anims_ps1_match_preload(void);
const unsigned short *anims_ps1_get(unsigned int rom_addr);
void anims_curves_match_table(int side, int member, int table);
void anims_curves_decode(unsigned int rom_addr, unsigned short *dst, int n, int count);

#endif

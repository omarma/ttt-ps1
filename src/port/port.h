/* Shared by the files of src/port/: base types, hardware registers of the PS1, symbols of the game, declarations of
 * the modules. Compiled with GCC 15.2 for MIPS (-march=r3000 -mabi=32 -G0). */
#ifndef PORT_H
#define PORT_H

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

#include "rules.h"

/* PS1 hardware registers (volatile: every access is emitted in order). */
#define HW8(a)  (*(volatile u8 *)(a))
#define HW16(a) (*(volatile u16 *)(a))
#define HW32(a) (*(volatile u32 *)(a))

#define JOY_DATA        HW8(0x1F801040)
#define JOY_STAT        HW16(0x1F801044)
#define JOY_MODE        HW16(0x1F801048)
#define JOY_CTRL        HW16(0x1F80104A)
#define JOY_BAUD        HW16(0x1F80104E)

#define TIMER_VALUE(n)  HW16(0x1F801100 + 0x10 * (n))  /* timer 1: HBlank scanlines */
#define TIMER_MODE(n)   HW16(0x1F801104 + 0x10 * (n))
#define TIMER_TARGET(n) HW16(0x1F801108 + 0x10 * (n))

#define GPU_DATA        HW32(0x1F801810)
#define GPU_STAT        HW32(0x1F801814)
#define DMA2_CHCR       HW32(0x1F8010A8)

/* --- Symbols of the game and of PsyQ (D_ and func_: named after their address in the arcade program). */
typedef struct {
    s16 x, y, w, h;
} RECT;

struct ot_desc {                /* current ordering table (OT) descriptor */
    s32 len;                    /* +0x00: log2 of entry count */
    s32 pad[3];
    u32 *last;                  /* +0x10: last entry (drawn first) */
};

extern struct ot_desc *ot_current;
extern volatile s32 D_802430FC;      /* != 0 during VBlank (set by VSync callback) */
extern s16 D_8024356A;               /* current scene */
extern s16 D_80243580;               /* scene sub-state */
extern s32 D_802FE244[];             /* Arcade stage index (7: final boss) */
extern s32 D_802439C0;               /* stage packets: next free word index */
extern u32 stage_packets[];
extern s16 D_8023C338[];             /* current libgpu DRAWENV: x, y, w, h */
extern void (*libgpu_tab[])();       /* libgpu driver executors (+0x18 lists, +0x20 LoadImage) */
extern u8 D_8019340C[];              /* default display mode per cabinet type */
extern u32 D_801957C4[];             /* per-fighter hit-FX VRAM slots */
extern u32 D_801957E4[];             /* shared hit-FX VRAM slots */
extern s32 D_802434B8;               /* GTE projection distance H */
extern s16 D_803A81E8[];             /* GsDISPENV.screen: x, y, w, h (w = 256: full width) */
extern u16 D_80243D22;               /* screen y adjustment */
extern s32 D_802438A8;               /* active display_modes index */
extern u32 D_80243550;               /* current HUD/UI primitive write cursor in D_802F3D78 */
extern u8 D_802F3D78[];              /* HUD primitives, 0x7000 bytes: two buffers, three in the rounds */
u32 port_ui_base(void);
u32 port_ui_size(void);

void AddPrim(void *ot, void *p);
void LoadImage(RECT *r, u32 *p);
void StoreImage(RECT *r, u32 *p);
int ClearImage(RECT *r, u8 red, u8 green, u8 blue);
s32 DrawSync(s32 mode);
void GsInitGraph2(u16 x, u16 y, u16 mode, u16 dither, u16 vram);
void GsDefDispBuff(u16 x0, u16 y0, u16 x1, u16 y1);
void func_8018D2BC(RECT *clip);      /* GsSetClip2D */
void func_8019054C(s32 ofx, s32 ofy);/* SetGeomOffset */
void func_8018D5BC(s32 h);           /* SetGeomScreen */
void display_mode_set(s32 mode);
int _cwc(u32 *list);                 /* libgpu linked-list executor (DMA 2) */
int func_80189950(RECT *r, u32 *p);  /* LoadImage executor */
void snd_poll_hw_ports(void);

/* --- Internal port modules. */
extern u8 h8_ram[0x4000];

/* Buttons of the pads (fake_h8.c), two pads in each: at the last frame; forced from outside the program, for tests
 * (always 0 in the game); left stick forced likewise, x | y << 8, 0 = none. */
struct h8_state {
    u16 prev[2];
    u16 forced[2];
    u16 forced_stick[2];
};
extern struct h8_state h8_state[2];
static inline u32 pads_held(void)
{
    return h8_state[0].prev[0] | h8_state[0].prev[1] | h8_state[1].prev[0] | h8_state[1].prev[1];
}

/* Pads (fake_h8.c). Buttons as in h8_state: 1 = pressed. */
#define PAD_UP      0x0010
#define PAD_RIGHT   0x0020
#define PAD_DOWN    0x0040
#define PAD_LEFT    0x0080
#define PAD_L2R2    0x0300
#define SERVICE_HOLD 8

enum { PAD_NEW, PAD_ENTER, PAD_ANALOG, PAD_MOTORS, PAD_LEAVE, PAD_FIRST, PAD_READY, PAD_PLAIN };

struct pad_state {
    u8 step;                /* PAD_...: READY = DualShock with its motors, PLAIN = digital pad */
    u8 id;                  /* 0 = nothing, 0x41 digital, 0x73 analog */
    u8 lost, analog;
    u8 sx, sy;              /* left stick, 0x80 = centre */
    u16 buttons;
    u8 small_t, big_t, big; /* motors: frames left, strength of the big one */
};
#define PADS        4       /* ports 1 and 2, or A to D of a multitap in port 1 */
extern struct pad_state pads[PADS];
enum { TAP_NONE, TAP_SLOTS, TAP_LONG };     /* no multitap; its pads read one by one; all in one packet */
extern u8 pad_tap;
extern u8 pad_vibration, pad_service_hold;
/* Buttons of the fights: for each player, the buttons of each of the five moves, in the order of the word of the System 12
 * (left punch, right punch, Tag, left kick, right kick). A move can have several buttons, a button several moves.
 * pad_word[] has the original ones, after Start and the directions. pad_buttons holds the choice ^ the original ones: 0,
 * also in a save without them, is no change. */
#define PAD_MOVES   5
#define PAD_MOVE(k) pad_word[6 + (k)]
#define PAD_STICKS  0x0006          /* L3 and R3: only on a DualShock in analog mode */
#define PAD_FACES   0xFF00          /* the buttons that every pad has: a move always keeps one of them */
extern const u16 pad_word[6 + PAD_MOVES];
extern u16 pad_buttons[2][PAD_MOVES];
void pad_rumble(s32 pad, s32 small, s32 big, s32 frames);
s32 port_side_pad(s32 side);
char *port_seat_name(s32 side, s32 mate);
s32 port_service_asked(void);
#define eeprom (h8_ram + 0x1900)        /* 0xB00 bytes, between the sounds (0x18C0) and the ports of the cabinet
                                         * (0x3000) */
void halfwords_to_bytes(u8 *dst, u32 src, s32 len);

/* Memory card (card.c), in the overlay of the title screen. */
#define CARD_ENTRY(n) n##__ovl
#define CARD_OPTS 32
#define CARD_OPTS_SUMMED 8          /* those of v1.0.0, which leaves 0 in the next ones */
#define CARD_OPTS_BUTTONS 12        /* pad_buttons; before it, the buttons in the form of a test version */
#define SCREEN_SHIFT_MAX 8          /* lines */
extern s8 screen_shift;             /* frame_queue.c: picture lower (> 0) or higher on the television */
enum { CARD_NONE, CARD_UNFORMATTED, CARD_FULL, CARD_EMPTY, CARD_READY, CARD_LOADED, CARD_SAVED, CARD_OTHER,
    CARD_DAMAGED, CARD_ERROR };
extern u8 card_dirty, card_status;
/* Free play without a memory card and after "defaults". */
#define FREE_PLAY_DEFAULT 1

s32 port_card_load(void);               /* thunk: for the resident code */
s32 CARD_ENTRY(eep_record0_load)(void);
s32 CARD_ENTRY(eep_record1_load)(void);
s32 CARD_ENTRY(eep_record2_load)(void);

void vram_init(void);
void pads_read_ahead(void);              /* fake_h8.c */
void port_frame_flush(void);             /* frame_queue.c: before the game writes VRAM itself */
int port_vram_combat(void);
void port_vram_upload_half4(u32 dx, u32 dy, s32 w, s32 h, const u16 *src);
void port_display_sync(void);
void port_display_reset(void);
void anims_ps1_match_residents(void);
void anims_ps1_residents_upload(void);
void floor_load(u32 *buf);               /* flat_floor.c: textures of the floor of the stage */
int anims_ps1_round_change(void);       /* anims_curves.c */
void port_shadows_rebuild(void);         /* characters/80108208.c: shadow chains written again */
void stage_textures_load(void);      /* stage/8015A584.c */
void anims_ps1_vram_drop(void);
int fx_fire_page_needed(void);       /* stage/80153738.c */
u8 *port_scratch_lo(void);
u8 *port_scratch_hi(void);
/* Attract movies (movie.c), read by cdrom.c. Sectors of the ring in char_models and picture bytes in each. */
#define MOVIE_RING      55u
#define MOVIE_BYTES     2324u
extern volatile s32 movie_on, movie_fault;      /* a movie is being read; the drive stopped */
extern u32 movie_shown, movie_late, movie_faults, movie_xa, movie_damaged;     /* last movie, for the service menu */
extern volatile u32 movie_at, movie_have;       /* last sector of the disc; number of the next picture sector */
#define MOVIE_TAGS      ((volatile u16 *)(char_models + MOVIE_RING * MOVIE_BYTES))      /* number held by each slot */
u32 cd_movie_file(void);                /* first sector of MOVIE.XA, 0 = not on the disc */
void cd_movie_read(u32 lba);
void cd_movie_stop(void);
void port_beacon(u32 bgr);     /* cdrom.c: whole VRAM in one colour, where a console boot stops */
void port_watch_beat(void);     /* watchdog.c: the game moves on (frame end, disc read) */
void port_watch_start(void);    /* watchdog.c: VSync callback of the game, wrapped */
/* Sound RAM: [0x1000, SPU_CD_BASE) animations of the match (anims_curves.c), above it the CD read-ahead (cdrom.c).
 * Once a match is loaded, its samples follow the animations, over the read-ahead if need be (sounds.c). */
#define SPU_CD_BASE     0x5A000u
void spu_store_write(u32 addr, const void *src, u32 bytes);  /* spu_store.c */
void spu_store_write_late(u32 addr, const void *src, u32 bytes);
void spu_store_begun(void);
void spu_store_write_sure(u32 addr, const void *src, u32 bytes);
s32 spu_store_read(u32 addr, void *dst, u32 bytes);     /* 0: unreadable, dst is not to be used */
void spu_sound_init(void);              /* boot: voices off, main volume up */
void spu_music_volume(s32 on);
void cd_music_step(void);               /* cdrom.c, once per frame */
void cd_music_start(void);              /* the same: the music now, once the loading is over */
void ovl_match_end(void);               /* ovl.c: the code of the fight and of its end, just before that */
void ovl_read(const u32 *at, void *dst);        /* the same: a piece of the overlay file */
/* Pieces of files copied side by side in RANGE.BIN, in the order of reading (installer/convert/disc.py): one pack
 * per overlay (its number), then these. cd_pack() (cdrom.c) makes one current; nothing depends on it but the time. */
#define CD_PACK_BOOT        8
#define CD_PACK_END         9           /* match_load(), after the fighters and their animations */
#define CD_PACK_STAGES      10
#define CD_PACK_FIGHTERS    25          /* + Player.charno */
#define CD_PACK_FINE        (CD_PACK_FIGHTERS + 124)    /* 15: the finer scenery of 1 ON 1 */
#define CD_PACKS            (CD_PACK_FINE + 15)
void cd_pack(u32 n);
const u8 *lz4_unpack(const u8 *src, u8 *dst, u32 size);   /* lz4.c, overlay MATCH */
void cd_rings_hold(u32 top);            /* cdrom.c: no read-ahead below that sound RAM address */
extern u32 animc_spill_end;             /* anims_curves.c: end of the animations in sound RAM */
#define PLACES          5u
extern u8 match_tables[PLACES], match_places;           /* moves_set.c: move tables of the match */
extern u8 match_styles;                 /* unknown.c: 1 + side of the last opponent if she changes style, else 0 */
void unknown_styles_place(void);
u32 place_tie(u32 i, u32 j);
void sound_step(void);                  /* sounds.c, once per frame */
void sound_match_load(void);
void sound_release(void);
#define CAM_TRACKS      449u            /* installer/convert/camera.py */
#define CAM_UNIT        64u
#define CAM_FILE        0x8000u         /* place of a track that is only in the file */
extern u32 camera_store;                /* camera.c */
const u8 *moves_ps1_set_moves(u32 *n);  /* moves_set.c, during the loading */
void sound_menu_load(void);
void sound_jingle(u32 n);
u32 sound_menu_id(u32 i);               /* number of the i-th sound in sound RAM, 0 past the last */
void sound_mono_set(void);              /* cdrom.c: music as sound_mono says */
#define SOUND_LEVELS    10u
extern u8 sound_effects, sound_music, sound_mono;       /* levels 0 to SOUND_LEVELS, service menu */
void spu_store_selftest(u32 *buf);      /* boot: sound RAM pattern written and read back */
void port_watch_report(u32 bgr, u32 a, u32 b, u32 c, u32 d, u32 e);   /* watchdog.c: five lines, then stop */
int port_display_is_368(void);
int port_view_width(void);               /* 368 in the matches, 512 elsewhere */
extern u8 vram_raw;
void port_gte_512_push(void);
void port_gte_512_pop(void);
void port_scale_ui_ot(u32 *ui_ot_head, u32 *bg_ot_head);
#include "ui_keep.h"
void port_ui_scale(u32 *list, u32 end);
#define PORT_UI_SCALED  0x80000000u     /* texture page word of a quad that is not to be scaled any more (life_bars.c) */
void port_srcx(void *start, void *end, int words);
int walk(u32 *list);
int dws(RECT *r, u32 *p);
void vram_copy_row(u32 dx, u32 dy, s32 n, const u16 *src);

/* menus.c: full-resolution copies for menus and HUD. */
extern u8 menu_act[64];
u32 menu_pick(u32 page);
void menu_copy_sprite(u32 x, u32 end, u32 y, const u16 *src);
u32 menu_e1(u32 e1);
u32 menu_sprite_uv(u32 e1, u32 uv);
u32 menu_clut(u32 clut);
u32 menu_poly(u32 page, u32 v);

/* Code that only runs between the rounds, in a unit whose rest is resident: the build moves these sections to their
 * overlay. An entry called by resident code has its thunk listed in overlays.tsv. Resident code of the same unit
 * must not call the others: refused at link time. */
#define OVL_MATCH       __attribute__((section(".ovl.MATCH")))
#define OVL_ATTRACT     __attribute__((section(".ovl.ATTRACT")))
#define OVL_RANKS       __attribute__((section(".ovl.RANKS")))
#define OVL_ENTRY(f)    f##__ovl
#define CREDITS_LIST    40u             /* moves or animations of a replay of the end credits (16 seen) */
struct credits_list { u32 n, v[CREDITS_LIST]; };
void OVL_ENTRY(credits_anims_load)(const struct credits_list *l);       /* anims_curves.c */
void OVL_ENTRY(spu_store_read_once)(u32 addr, void *dst, u32 bytes);   /* spu_store.c */

#endif

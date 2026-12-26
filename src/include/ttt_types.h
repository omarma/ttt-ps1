/* Types of the game: integers, access to a field by its offset, hardware of the arcade board and of the PS1,
   structures. Offsets are those that the code uses; what no code reads is padding (pad_XXX). */
#ifndef TTT_TYPES_H
#define TTT_TYPES_H

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

#define NULL 0

/* A field that is not in a structure: FIELD(p, s16, 0x154) = *(s16 *)((u8 *)p + 0x154) */
#define FIELD(p, type, off) (*(type *)((u8 *)(p) + (off)))
/* A named field read or written with the other signedness: AS(u16, p->anim_frame) = *(u16 *)&p->anim_frame. Only
   between the signed and the unsigned type of the same width, as the aliasing rule of C allows. */
#define AS(type, lv) (*(type *)&(lv))
/* Size of a structure checked when compiling: SIZE_CHECK(Player, 0x1A60) */
#define SIZE_CHECK(s, n) typedef char size_check_##s[(sizeof(s) == (n)) ? 1 : -1]

/* ---------------------------------------------------------------- hardware */
#define HW8(a) (*(volatile u8 *)(a))
#define HW16(a) (*(volatile u16 *)(a))
#define HW32(a) (*(volatile u32 *)(a))
/* PS1: 1F801000-1F802FFF; System 12: EXP1 1F000000 (C352 sound, H8 shared RAM 1F080000-1F083FFF),
   protection 1FB00000 / 1FB80000. */
/* H8_RAM(off): 0x1F080000 + off on System 12; RAM array h8_ram + off under PORT_PS1. */
#ifdef PORT_PS1
extern unsigned char h8_ram[];
#define H8_RAM(off) ((int)h8_ram + (off))
#else
#define H8_RAM(off) (0x1F080000 + (off))
#endif
#define TIMER_VALUE(n) HW16(0x1F801100 + (n) * 0x10)

/* ---------------------------------------------------------------- PsyQ (libgpu, libgte, libgs) */
/* Layouts and member names of the PsyQ headers (LIBGPU.H, LIBGTE.H, LIBGS.H) */
typedef struct RECT {
    s16 x;                      /* +0x00 */
    s16 y;                      /* +0x02 */
    s16 w;                      /* +0x04 */
    s16 h;                      /* +0x06 */
} RECT;                     /* 0x8 */
SIZE_CHECK(RECT, 0x8);

typedef struct SVECTOR {
    s16 vx;                     /* +0x00 */
    s16 vy;                     /* +0x02 */
    s16 vz;                     /* +0x04 */
    s16 pad;                    /* +0x06 */
} SVECTOR;                  /* 0x8 */
SIZE_CHECK(SVECTOR, 0x8);

typedef struct VECTOR {
    s32 vx;                     /* +0x00 */
    s32 vy;                     /* +0x04 */
    s32 vz;                     /* +0x08 */
    s32 pad;                    /* +0x0C */
} VECTOR;                   /* 0x10 */
SIZE_CHECK(VECTOR, 0x10);

typedef struct MATRIX {
    s16 m[3][3];                /* +0x00 */
    s32 t[3];                   /* +0x14 translation */
} MATRIX;                   /* 0x20 */
SIZE_CHECK(MATRIX, 0x20);

typedef struct CVECTOR {
    u8 r;                       /* +0x00 */
    u8 g;                       /* +0x01 */
    u8 b;                       /* +0x02 */
    u8 cd;                      /* +0x03 */
} CVECTOR;                  /* 0x4 */
SIZE_CHECK(CVECTOR, 0x4);

typedef struct Vec3 {
    s32 x;                      /* +0x00 */
    s32 y;                      /* +0x04 */
    s32 z;                      /* +0x08 */
} Vec3;                     /* 0xC */
SIZE_CHECK(Vec3, 0xC);

typedef struct POLY_F3 {
    u32 tag;                    /* +0x00 */
    u8 r0;                      /* +0x04 */
    u8 g0;                      /* +0x05 */
    u8 b0;                      /* +0x06 */
    u8 code;                    /* +0x07 */
    s16 x0;                     /* +0x08 */
    s16 y0;                     /* +0x0A */
    s16 x1;                     /* +0x0C */
    s16 y1;                     /* +0x0E */
    s16 x2;                     /* +0x10 */
    s16 y2;                     /* +0x12 */
} POLY_F3;                  /* 0x14 */
SIZE_CHECK(POLY_F3, 0x14);

typedef struct POLY_G3 {
    u32 tag;                    /* +0x00 */
    u8 r0;                      /* +0x04 */
    u8 g0;                      /* +0x05 */
    u8 b0;                      /* +0x06 */
    u8 code;                    /* +0x07 */
    s16 x0;                     /* +0x08 */
    s16 y0;                     /* +0x0A */
    u8 r1;                      /* +0x0C */
    u8 g1;                      /* +0x0D */
    u8 b1;                      /* +0x0E */
    u8 pad1;                    /* +0x0F */
    s16 x1;                     /* +0x10 */
    s16 y1;                     /* +0x12 */
    u8 r2;                      /* +0x14 */
    u8 g2;                      /* +0x15 */
    u8 b2;                      /* +0x16 */
    u8 pad2;                    /* +0x17 */
    s16 x2;                     /* +0x18 */
    s16 y2;                     /* +0x1A */
} POLY_G3;                  /* 0x1C */
SIZE_CHECK(POLY_G3, 0x1C);

typedef struct POLY_FT3 {
    u32 tag;                    /* +0x00 */
    u8 r0;                      /* +0x04 */
    u8 g0;                      /* +0x05 */
    u8 b0;                      /* +0x06 */
    u8 code;                    /* +0x07 */
    s16 x0;                     /* +0x08 */
    s16 y0;                     /* +0x0A */
    u8 u0;                      /* +0x0C */
    u8 v0;                      /* +0x0D */
    u16 clut;                   /* +0x0E */
    s16 x1;                     /* +0x10 */
    s16 y1;                     /* +0x12 */
    u8 u1;                      /* +0x14 */
    u8 v1;                      /* +0x15 */
    u16 tpage;                  /* +0x16 */
    s16 x2;                     /* +0x18 */
    s16 y2;                     /* +0x1A */
    u8 u2;                      /* +0x1C */
    u8 v2;                      /* +0x1D */
    u16 pad1;                   /* +0x1E */
} POLY_FT3;                 /* 0x20 */
SIZE_CHECK(POLY_FT3, 0x20);

typedef struct POLY_GT3 {
    u32 tag;                    /* +0x00 */
    u8 r0;                      /* +0x04 */
    u8 g0;                      /* +0x05 */
    u8 b0;                      /* +0x06 */
    u8 code;                    /* +0x07 */
    s16 x0;                     /* +0x08 */
    s16 y0;                     /* +0x0A */
    u8 u0;                      /* +0x0C */
    u8 v0;                      /* +0x0D */
    u16 clut;                   /* +0x0E */
    u8 r1;                      /* +0x10 */
    u8 g1;                      /* +0x11 */
    u8 b1;                      /* +0x12 */
    u8 p1;                      /* +0x13 */
    s16 x1;                     /* +0x14 */
    s16 y1;                     /* +0x16 */
    u8 u1;                      /* +0x18 */
    u8 v1;                      /* +0x19 */
    u16 tpage;                  /* +0x1A */
    u8 r2;                      /* +0x1C */
    u8 g2;                      /* +0x1D */
    u8 b2;                      /* +0x1E */
    u8 p2;                      /* +0x1F */
    s16 x2;                     /* +0x20 */
    s16 y2;                     /* +0x22 */
    u8 u2;                      /* +0x24 */
    u8 v2;                      /* +0x25 */
    u16 pad2;                   /* +0x26 */
} POLY_GT3;                 /* 0x28 */
SIZE_CHECK(POLY_GT3, 0x28);

typedef struct POLY_F4 {
    u32 tag;                    /* +0x00 */
    u8 r0;                      /* +0x04 */
    u8 g0;                      /* +0x05 */
    u8 b0;                      /* +0x06 */
    u8 code;                    /* +0x07 */
    s16 x0;                     /* +0x08 */
    s16 y0;                     /* +0x0A */
    s16 x1;                     /* +0x0C */
    s16 y1;                     /* +0x0E */
    s16 x2;                     /* +0x10 */
    s16 y2;                     /* +0x12 */
    s16 x3;                     /* +0x14 */
    s16 y3;                     /* +0x16 */
} POLY_F4;                  /* 0x18 */
SIZE_CHECK(POLY_F4, 0x18);

typedef struct POLY_G4 {
    u32 tag;                    /* +0x00 */
    u8 r0;                      /* +0x04 */
    u8 g0;                      /* +0x05 */
    u8 b0;                      /* +0x06 */
    u8 code;                    /* +0x07 */
    s16 x0;                     /* +0x08 */
    s16 y0;                     /* +0x0A */
    u8 r1;                      /* +0x0C */
    u8 g1;                      /* +0x0D */
    u8 b1;                      /* +0x0E */
    u8 pad1;                    /* +0x0F */
    s16 x1;                     /* +0x10 */
    s16 y1;                     /* +0x12 */
    u8 r2;                      /* +0x14 */
    u8 g2;                      /* +0x15 */
    u8 b2;                      /* +0x16 */
    u8 pad2;                    /* +0x17 */
    s16 x2;                     /* +0x18 */
    s16 y2;                     /* +0x1A */
    u8 r3;                      /* +0x1C */
    u8 g3;                      /* +0x1D */
    u8 b3;                      /* +0x1E */
    u8 pad3;                    /* +0x1F */
    s16 x3;                     /* +0x20 */
    s16 y3;                     /* +0x22 */
} POLY_G4;                  /* 0x24 */
SIZE_CHECK(POLY_G4, 0x24);

typedef struct POLY_FT4 {
    u32 tag;                    /* +0x00 */
    u8 r0;                      /* +0x04 */
    u8 g0;                      /* +0x05 */
    u8 b0;                      /* +0x06 */
    u8 code;                    /* +0x07 */
    s16 x0;                     /* +0x08 */
    s16 y0;                     /* +0x0A */
    u8 u0;                      /* +0x0C */
    u8 v0;                      /* +0x0D */
    u16 clut;                   /* +0x0E */
    s16 x1;                     /* +0x10 */
    s16 y1;                     /* +0x12 */
    u8 u1;                      /* +0x14 */
    u8 v1;                      /* +0x15 */
    u16 tpage;                  /* +0x16 */
    s16 x2;                     /* +0x18 */
    s16 y2;                     /* +0x1A */
    u8 u2;                      /* +0x1C */
    u8 v2;                      /* +0x1D */
    u16 pad1;                   /* +0x1E */
    s16 x3;                     /* +0x20 */
    s16 y3;                     /* +0x22 */
    u8 u3;                      /* +0x24 */
    u8 v3;                      /* +0x25 */
    u16 pad2;                   /* +0x26 */
} POLY_FT4;                 /* 0x28 */
SIZE_CHECK(POLY_FT4, 0x28);

typedef struct POLY_GT4 {
    u32 tag;                    /* +0x00 */
    u8 r0;                      /* +0x04 */
    u8 g0;                      /* +0x05 */
    u8 b0;                      /* +0x06 */
    u8 code;                    /* +0x07 */
    s16 x0;                     /* +0x08 */
    s16 y0;                     /* +0x0A */
    u8 u0;                      /* +0x0C */
    u8 v0;                      /* +0x0D */
    u16 clut;                   /* +0x0E */
    u8 r1;                      /* +0x10 */
    u8 g1;                      /* +0x11 */
    u8 b1;                      /* +0x12 */
    u8 p1;                      /* +0x13 */
    s16 x1;                     /* +0x14 */
    s16 y1;                     /* +0x16 */
    u8 u1;                      /* +0x18 */
    u8 v1;                      /* +0x19 */
    u16 tpage;                  /* +0x1A */
    u8 r2;                      /* +0x1C */
    u8 g2;                      /* +0x1D */
    u8 b2;                      /* +0x1E */
    u8 p2;                      /* +0x1F */
    s16 x2;                     /* +0x20 */
    s16 y2;                     /* +0x22 */
    u8 u2;                      /* +0x24 */
    u8 v2;                      /* +0x25 */
    u16 pad2;                   /* +0x26 */
    u8 r3;                      /* +0x28 */
    u8 g3;                      /* +0x29 */
    u8 b3;                      /* +0x2A */
    u8 p3;                      /* +0x2B */
    s16 x3;                     /* +0x2C */
    s16 y3;                     /* +0x2E */
    u8 u3;                      /* +0x30 */
    u8 v3;                      /* +0x31 */
    u16 pad3;                   /* +0x32 */
} POLY_GT4;                 /* 0x34 */
SIZE_CHECK(POLY_GT4, 0x34);

typedef struct SPRT {
    u32 tag;                    /* +0x00 */
    u8 r0;                      /* +0x04 */
    u8 g0;                      /* +0x05 */
    u8 b0;                      /* +0x06 */
    u8 code;                    /* +0x07 */
    s16 x0;                     /* +0x08 */
    s16 y0;                     /* +0x0A */
    u8 u0;                      /* +0x0C */
    u8 v0;                      /* +0x0D */
    u16 clut;                   /* +0x0E */
    s16 w;                      /* +0x10 */
    s16 h;                      /* +0x12 */
} SPRT;                     /* 0x14 */
SIZE_CHECK(SPRT, 0x14);

typedef struct TILE {
    u32 tag;                    /* +0x00 */
    u8 r0;                      /* +0x04 */
    u8 g0;                      /* +0x05 */
    u8 b0;                      /* +0x06 */
    u8 code;                    /* +0x07 */
    s16 x0;                     /* +0x08 */
    s16 y0;                     /* +0x0A */
    s16 w;                      /* +0x0C */
    s16 h;                      /* +0x0E */
} TILE;                     /* 0x10 */
SIZE_CHECK(TILE, 0x10);

typedef struct LINE_F2 {
    u32 tag;                    /* +0x00 */
    u8 r0;                      /* +0x04 */
    u8 g0;                      /* +0x05 */
    u8 b0;                      /* +0x06 */
    u8 code;                    /* +0x07 */
    s16 x0;                     /* +0x08 */
    s16 y0;                     /* +0x0A */
    s16 x1;                     /* +0x0C */
    s16 y1;                     /* +0x0E */
} LINE_F2;                  /* 0x10 */
SIZE_CHECK(LINE_F2, 0x10);

typedef struct DR_MODE {
    u32 tag;                    /* +0x00 */
    u32 code[2];                /* +0x04 */
} DR_MODE;                  /* 0xC */
SIZE_CHECK(DR_MODE, 0xC);

typedef struct DR_TPAGE {
    u32 tag;                    /* +0x00 */
    u32 code[1];                /* +0x04 texture page command (0xE1...) */
} DR_TPAGE;                 /* 0x8 */
SIZE_CHECK(DR_TPAGE, 0x8);

/* ---------------------------------------------------------------- moves */
/* moves 80036768: 7 326 x 52 bytes. */
typedef struct Move {
    u32 anim;                   /* +0x00 animation number (ROM address after 800FCC8C) */
    u32 attrs;                  /* +0x04 attributes (bit 0x400 tested by hit_detect) */
    u32 id_flags;               /* +0x08 low half: move id (Player.move_id), high half: flags 0x10000, 0x200000,
                                   0x400000 tested by the AI and cancel_on_hit_cond_test (the low half alone stays
                                   FIELD(m, u16, 8)) */
    u32 cancels;                /* +0x0C index of cancels (chains), a pointer after 800FC654 */
    s16 move_no;                /* +0x10 number of the move */
    u16 cancel_rot;             /* +0x12 rotation added at the cancel (fighter_cancel_step adds it to rot2) */
    u16 hits;                   /* +0x14 index of the hit list */
    s16 push;                   /* +0x16 push per frame in the window air_start..air_end (fighter_motion_update) */
    u8 frames;                  /* +0x18 length of the move */
    u8 air_start;               /* +0x19 frame where the move leaves the ground */
    u8 air_end;                 /* +0x1A landing frame */
    u8 hold_frame;              /* +0x1B frame held (fighter_move_advance) */
    u32 list_u16;               /* +0x1C index in move_u16_lists, a pointer after 800FC654 */
    u32 props;                  /* +0x20 index in move_props, a pointer after 800FC654 */
    u32 flags;                  /* +0x24 flags (cancel_on_hit_cond_test, fighter_face_expression_update,
                                   fighter_blend_update) */
    u8 limbs[4];                /* +0x28 striking limbs (fighter_active_limbs_update, fighter_capsule_update) */
    u8 active_start;            /* +0x2C first active frame */
    u8 active_end;              /* +0x2D last active frame */
    u8 hitstun;                 /* +0x2E copied to the victim's hitstun (Player +0x12C) by hit_detect */
    u8 throw_no;                /* +0x2F throw number (throws 800F6AC0) */
    u16 push_radii_flags;       /* +0x30 bits 0-3 kind, 4-11 mask, 12 window of the push radii
                                   (fighters_push_radii_pair_set passes it to fighter_push_radii_set) */
    u8 pad_32[0x02];
} Move;                         /* 0x34 */
SIZE_CHECK(Move, 0x34);

/* cancels 801B6204 / cancels_shared 801B3740: 14 bytes; type 8000 = end, 800D = shared. */
typedef struct Cancel {
    u16 type;                   /* +0x0 type or command */
    u8 key_test;                /* +0x2 test of move_key / character */
    u8 cond;                    /* +0x3 condition */
    u16 value;                  /* +0x4 operand of the condition */
    u16 next;                   /* +0x6 logical number of the next move */
    u16 kind;                   /* +0x8 kind of the move it leads to, 0x1C / 0x2E tested by cancel_next and
                                   cancel_on_hit_find, low 7 bits + flags 0x8000 / 0x4000 / 0x2000 / 0x1F80 read by
                                   fighter_cancel_step */
    u8 dir_mask;                /* +0xA mask of the input directions that allow the cancel: cancel_next tests (mk &
                                   dir_mask), mk built from the direction of the ring history */
    u8 frame_min;               /* +0xB window on anim_frame */
    u8 frame_max;               /* +0xC */
    u8 count;                   /* +0xD */
} Cancel;                       /* 0xE */
SIZE_CHECK(Cancel, 0xE);

/* hit_lists 800EC8BC: 10 bytes, end FFFF. */
typedef struct HitEntry {
    u16 cond;                   /* +0x0 condition (800FDCCC) */
    u16 damage;                 /* +0x2 */
    u16 reactions;              /* +0x4 reaction set, normal */
    u16 reactions_counter;      /* +0x6 reaction set, counter hit */
    u16 threshold;              /* +0x8 */
} HitEntry;                     /* 0xA */
SIZE_CHECK(HitEntry, 0xA);

/* reaction_sets 8019FF88: 1 425 x 56 bytes. */
typedef struct ReactionSet {
    u32 damage;                 /* +0x00 */
    void *curve_a;              /* +0x04 */
    u32 pad_08;
    void *curve_b;              /* +0x0C */
    u32 pad_10;
    void *curve_c;              /* +0x14 */
    void *curve_d;              /* +0x18 */
    u16 victim[14];             /* +0x1C logical numbers of the victim */
} ReactionSet;

/* throws 800F6AC0 / throws_generic 80016770: 28 bytes. */
typedef struct Throw {
    u16 victim;                 /* +0 logical number of the victim */
    u8 pad_02[26];
} Throw;

/* ---------------------------------------------------------------- players */
/* Attack capsule of a fighter (0x18 bytes). */
typedef struct Capsule {
    Vec3 p1;                    /* +0x00 */
    Vec3 p0;                    /* +0x0C */
} Capsule;                      /* 0x18 */
SIZE_CHECK(Capsule, 0x18);

/* Body points of a fighter (fighter_body_points_update, characters/80108208): with the square of the radius, or
   without */
typedef struct PointA {
    Vec3 v;                     /* +0x00 */
    s16 radius;                 /* +0x0C sphere radius */
    s16 pad_0E;
    s32 radius_sq;              /* +0x10 squared radius */
} PointA;                       /* 0x14 */
SIZE_CHECK(PointA, 0x14);
typedef struct PointB {
    Vec3 v;                     /* +0x00 */
    s16 radius;                 /* +0x0C sphere radius, 0 = no body push */
    s16 pad_0E;
} PointB;                       /* 0x10 */
SIZE_CHECK(PointB, 0x10);

/* Drawn part of a fighter (0x34 bytes, 24 at Player +0x574): fighter_part_setup sets state (0, or 2 when the part has
   primitives) and joint (the bone it hangs from); fighter_skeleton_update composes the bone only when joint is set. */
typedef struct FighterPart {
    s32 state;                  /* +0x00 0 = absent, 2 = drawn (fighter_part_setup) */
    struct Bone *joint;         /* +0x04 bone the part hangs from, NULL = none (fighter_part_setup) */
    s32 model[3];               /* +0x08 model record of side 0, 1, 2, 0 = none (fighter_part_prims_init) */
    u8 pad_14[0x8];
    u32 prims[6];               /* +0x1C first primitives of side s and frame buffer b at [s * 2 + b]
                                   (fighter_part_prims_init, cursors fighter_prim_cursors) */
} FighterPart;                  /* 0x34 */
SIZE_CHECK(FighterPart, 0x34);

/* Bone of a fighter's skeleton (0x50 bytes, 24 at Player +0xA54; fighter_skeleton_update: "+4 local matrix, +0x24
   world matrix, +0x48 parent"). */
typedef struct Bone {
    s32 unk_00;                 /* +0x00 */
    MATRIX local;               /* +0x04 local matrix (func_8010D5B0 builds it from the pose angles) */
    MATRIX world;               /* +0x24 world matrix: parent->world x local (CompMatrix, fighter_skeleton_update) */
    u8 pad_44[0x4];
    struct Bone *parent;        /* +0x48 parent bone, whose world matrix is composed (fighter_skeleton_update) */
    struct Bone *unk_4C;        /* +0x4C set to the bone itself in the parent (bone_parent_init: parent->unk_4C =
                                   bone), a child link */
} Bone;                         /* 0x50 */
SIZE_CHECK(Bone, 0x50);

/* players 8029EEF8: 4 x 0x1A60 (+ player_5 802A5878). One field per offset that the code uses, with the functions
   that use it. An access of another width at the same place is written FIELD. */
typedef struct Player {
    s16 unk_000;                /* +0x000 fighter_pair_start_set, fighter_root_update, round_start_step */
    s16 rot;                    /* +0x002 camera_shot_b_init, champion_screen, copy_pose_801694A8 */
    s16 unk_004;                /* +0x004 fighter_pair_start_set, fighter_root_update, round_start_step */
    u8 pad_006[0x2];
    s32 x;                      /* +0x008 fighter_motion_update, fighter_root_reanchor, fighter_win_pose_start */
    s32 y;                      /* +0x00C height: cur[1] copied here, vel_y added (fighter_motion_update);
                                   fighter_motion_update, fighter_move_advance, fighters_push_apply_maybe */
    s32 z;                      /* +0x010 fighter_motion_update, fighter_root_reanchor, fighter_win_pose_start */
    s16 slot;                   /* +0x014 ai_collect_candidates_maybe, cancel_next, fighter_anim_update */
    s16 id_costume;             /* +0x016 champion_screen, fighter_model_id_set, fighter_face_expression_set */
    s16 table;                  /* +0x018 ai_cancel_pick_random_maybe, ai_init_players_maybe, fighter_motion_update */
    s16 character;              /* +0x01A fighter_cancel_step, round_start, sword_glow_init_maybe */
    s16 voice_id;               /* +0x01C champion_screen, replay_slot_load, gte_mat_compose_set */
    s16 charno;                 /* +0x01E fighter_face_vram_init, fighter_part_setup, fighter_win_pose_start */
    u16 unk_020;                /* +0x020 fighter_anim_update, fighter_motion_update, move_props_hit_damage_add */
    u16 unk_022;                /* +0x022 fighter_anim_update, fighter_anim_decode, fighter_blend_update */
    u16 root_ofs;               /* +0x024 fighter_anim_update, fighter_anim_decode */
    s16 angle_opp;              /* +0x026 fighter_angle_sectors_update_maybe, fighter_motion_update,
                                   fighter_move_advance */
    s16 rot2;                   /* +0x028 champion_screen, fighter_angle_sectors_update_maybe, fighter_cancel_step */
    s16 unk_02A;                /* +0x02A cancel_cond_test, fighter_angle_sectors_update_maybe */
    s16 opp_angle_diff;         /* +0x02C cancel_cond_test, cancel_on_hit_cond_test,
                                   fighter_angle_sectors_update_maybe */
    s16 unk_02E;                /* +0x02E cancel_cond_test, fighter_angle_sectors_update_maybe, fighter_motion_update */
    s16 heading;                /* +0x030 fighter_angle_sectors_update_maybe, fighter_motion_update,
                                   fighter_move_advance */
    s16 unk_032;                /* +0x032 fighter_motion_update, fighter_move_advance */
    u16 unk_034;                /* +0x034 fighter_angle_sectors_update_maybe, fighter_opponent_angle_update */
    u8 pad_036[0x2];
    s32 unk_038;                /* +0x038 cancel_cond_test, fighter_angle_sectors_update_maybe */
    u16 unk_03C;                /* +0x03C fighter_angle_sectors_update_maybe, fighter_motion_update */
    u16 unk_03E;                /* +0x03E fighter_angle_sectors_update_maybe, fighter_motion_update */
    s16 unk_040;                /* +0x040 cancel_cond_test, fighter_angle_sectors_update_maybe */
    u16 unk_042;                /* +0x042 fighter_angle_sectors_update_maybe */
    u16 unk_044;                /* +0x044 fighter_angle_sectors_update_maybe */
    s16 round_wins;             /* +0x046 cancel_cond_test, match_load, round_phase_step */
    u16 unk_048[2];             /* +0x048 counter per slot (sprite_slot_update: += 1 or 2 by the move flags 0x4000 /
                                   0x8000, indexed by the slot of char_select + 0x20), cleared by match_load */
    u16 unk_04C[2];             /* +0x04C counter per slot (sprite_slot_update: += 1 when the move number is already
                                   2 times in unk_050 history), cleared by match_load */
    u16 unk_050[2][20];         /* +0x050 history per slot of the 20 last next_move_no (sprite_slot_update shifts the
                                   0x14 half-words and stores next_move_no in [0]; 0x28 bytes per slot) */
    s16 round_result;           /* +0x0A0 cancel_cond_test, replay_slot_save, round_phase_step */
    s16 end_pose;               /* +0x0A2 round_end_kind_set, round_timeup_end_pose_set, round_win_pose_start */
    s16 unk_0A4;                /* +0x0A4 round_start, ko_voice_choose */
    u8 pad_0A6[0x2];
    Move *pose_move;            /* +0x0A8 champion_screen, fighter_anim_update, fighter_cancel_step */
    s16 pose_frame;             /* +0x0AC fighter_anim_update, fighter_move_advance, fighter_root_reanchor */
    u8 pad_0AE[0x2];
    Move *move;                 /* +0x0B0 ai_collect_candidates_maybe, ai_move_reachable, cancel_on_hit_cond_test */
    s16 anim_frame;             /* +0x0B4 ai_cancel_candidates_collect_maybe, ai_cancel_pick_random_maybe,
                                   ai_collect_candidates_maybe */
    u16 prev_anim_frame;        /* +0x0B6 fighter_blend_delta_set, round_start_step, match_frame */
    s16 move_tick;              /* +0x0B8 fighter_motion_update, fighter_move_advance */
    s16 attack_damage;          /* +0x0BA cancel_cond_test, fighter_hit_cancel_try, fighter_motion_update */
    u32 move_attr;              /* +0x0BC cancel_cond_test, fighter_cancel_step, fighter_motion_update */
    u16 move_id;                /* +0x0C0 cancel_cond_test, cancel_on_hit_cond_test, fighter_move_advance */
    u16 hit_level;              /* +0x0C2 cancel_cond_test, fighter_cancel_step, fighter_ko_move_start */
    u8 unk_0C4;                 /* +0x0C4 fighter_move_advance */
    u8 window_kind_maybe;       /* +0x0C5 fighter_motion_update, fighter_move_advance, fighter_window_flag_set */
    s16 hold_at_frame;          /* +0x0C6 fighter_motion_update, fighter_move_advance */
    s16 cancel_frame_delta;     /* +0x0C8 fighter_cancel_step, fighter_hit_cancel_try, fighter_move_advance */
    s16 frame_step;             /* +0x0CA fighter_anim_tail_frames_maybe, fighter_cancel_step, fighter_move_advance */
    s16 sound_script;           /* +0x0CC fighter_sound_script_reset, ko_voice_choose, move_sound_special */
    s16 sound_script_last;      /* +0x0CE fighter_sound_script_reset, ko_voice_choose, move_sound_special */
    s16 held;                   /* +0x0D0 anim_blend_pose, fighter_motion_update, fighter_move_advance */
    s16 hit_freeze;             /* +0x0D2 fighter_motion_update, fighter_move_advance */
    s32 dash_vx;                /* +0x0D4 fighter_motion_update, fighter_move_advance */
    s32 dash_vz;                /* +0x0D8 fighter_motion_update, fighter_move_advance */
    u8 dash_state;              /* +0x0DC fighter_motion_update, fighter_move_advance */
    u8 unk_0DD;                 /* +0x0DD fighter_hit_cancel_try, fighter_move_advance, hit_detect */
    u8 unk_0DE;                 /* +0x0DE fighter_move_advance */
    u8 hit_this_move;           /* +0x0DF fighter_hit_cancel_try, fighter_motion_update, fighter_move_advance */
    u8 hit_connected;           /* +0x0E0 fighter_hit_cancel_try, fighter_move_advance, hit_detect */
    u8 unk_0E1;                 /* +0x0E1 fighter_move_advance */
    u8 got_hit_move;            /* +0x0E2 fighter_motion_update, fighter_move_advance */
    u8 move_change_kind;        /* +0x0E3 anim_blend_pose, fighter_cancel_step, fighter_move_advance */
    u8 unk_0E4;                 /* +0x0E4 cancel_cond_test, fighter_apply_input, fighter_move_advance */
    u8 pad_0E5[0x1];
    s16 unk_0E6;                /* +0x0E6 cancel_cond_test, fighter_motion_update, fighter_move_advance */
    s16 air_reaction;           /* +0x0E8 fighter_cancel_step, fighter_motion_update, fighter_move_advance */
    s16 air_active;             /* +0x0EA fighter_motion_update, fighter_move_advance */
    s16 air_hits;               /* +0x0EC fighter_motion_update, fighter_move_advance, hit_resolve_pair */
    s16 unk_0EE;                /* +0x0EE fighter_motion_update, reaction_air_arc_setup */
    s16 unk_0F0;                /* +0x0F0 reaction_air_arc_setup */
    s16 unk_0F2;                /* +0x0F2 fighter_motion_update, reaction_air_arc_setup */
    s16 vel_y;                  /* +0x0F4 fighter_motion_update, reaction_air_arc_setup */
    s16 air_speed;              /* +0x0F6 fighter_motion_update, reaction_air_arc_setup */
    s16 move_no;                /* +0x0F8 cancel_on_hit_cond_test, fighter_move_advance, fighter_move_id_is_3b */
    s16 last_transition;        /* +0x0FA fighter_move_advance */
    s32 opp_x;                  /* +0x0FC fighter_motion_update, fighter_move_advance */
    s32 opp_z;                  /* +0x100 fighter_motion_update, fighter_move_advance */
    u8 unk_104;                 /* +0x104 fighter_motion_update, fighter_move_advance, fighter_capsule_update */
    u8 unk_105;                 /* +0x105 fighter_move_advance */
    u8 unk_106;                 /* +0x106 fighter_motion_update, fighter_move_advance, hit_detect */
    u8 unk_107;                 /* +0x107 fighter_attack_damage_set, hit_detect */
    u8 unk_108;                 /* +0x108 fighter_cancel_step, hit_detect */
    u8 root_follow_mode;        /* +0x109 fighter_motion_update, fighter_move_advance, fighter_root_update */
    u8 rot_mode;                /* +0x10A fighter_motion_update, fighter_move_advance */
    u8 unk_10B;                 /* +0x10B fighter_motion_update, fighter_move_advance, move_prop_effects */
    u8 unk_10C;                 /* +0x10C fighter_move_advance */
    u8 reanchor_pending;        /* +0x10D fighter_motion_update, fighter_move_advance, fighter_root_reanchor */
    u8 unk_10E;                 /* +0x10E round_start, fighter_input_step, round_phase_step */
    u8 active;                  /* +0x10F fighter_move_advance, round_start, hit_detect */
    u8 pad_110[0x1];
    u8 unk_111;                 /* +0x111 cancel_cond_test, fighter_move_advance */
    u8 unk_112;                 /* +0x112 fighter_motion_update, fighter_pair_start_set, hit_resolve_pair */
    u8 unk_113;                 /* +0x113 fighter_pair_start_set, fighter_command_test */
    u8 hit_this_frame;          /* +0x114 cancel_on_hit_cond_test, fighter_cancel_step, fighter_hit_cancel_try */
    u8 hit_guarded;             /* +0x115 cancel_cond_test, fighter_cancel_step, fighter_hit_cancel_try */
    u8 got_hit;                 /* +0x116 fighter_cancel_step, fighter_hit_cancel_try, fighter_ko_move_start */
    u8 hit_landed;              /* +0x117 cancel_cond_test, fighter_hit_cancel_try, fighter_move_advance */
    u8 whiffed;                 /* +0x118 cancel_cond_test, hit_detect */
    u8 anim_new;                /* +0x119 anim_blend_pose, fighter_motion_update, fighter_move_advance */
    u8 in_air;                  /* +0x11A cancel_cond_test, fighter_cancel_step, fighter_motion_update */
    u8 jump_landed;             /* +0x11B fighter_motion_update, ko_voice_choose */
    u8 landed;                  /* +0x11C fighter_motion_update, ko_voice_choose, match_frame */
    u8 ko;                      /* +0x11D hit_resolve_pair, ko_voice_choose */
    u8 unk_11E;                 /* +0x11E fighter_motion_update, hit_detect */
    u8 counter_hit;             /* +0x11F cancel_cond_test, hit_resolve_pair, reaction_choose */
    u8 clean_hit;               /* +0x120 fighter_apply_input, hit_resolve_pair, hit_detect */
    u8 press_10;                /* +0x121 cancel_cond_test, fighter_apply_input */
    u8 press_20;                /* +0x122 cancel_cond_test, fighter_apply_input */
    u8 press_both;              /* +0x123 cancel_cond_test, fighter_apply_input */
    u8 n_capsules;              /* +0x124 fighter_motion_update */
    u8 throw_dmg_state;         /* +0x125 hit_resolve_pair, move_prop_effects */
    u16 hit_damage_abs;         /* +0x126 fighter_move_advance, hit_resolve_pair, reaction_air_arc_setup */
    s16 forced_damage;          /* +0x128 fighter_hit_cancel_try, fighter_move_advance */
    s16 throw_damage;           /* +0x12A hit_resolve_pair, move_prop_effects */
    s16 hitstun;                /* +0x12C fighter_move_advance, hit_detect */
    s16 hit_cooldown;           /* +0x12E fighter_hit_cancel_try, fighter_motion_update, fighter_move_advance */
    s16 push_duration;          /* +0x130 champion_screen, fighter_motion_update, fighter_move_advance */
    s16 push_velocity;          /* +0x132 champion_screen, fighter_motion_update, fighter_move_advance */
    s16 push_frames;            /* +0x134 fighter_motion_update, fighter_move_advance, reaction_air_arc_setup */
    s16 push_angle;             /* +0x136 fighter_motion_update, fighter_move_advance, reaction_air_arc_setup */
    u16 *push_curve;            /* +0x138 fighter_motion_update, fighter_move_advance, reaction_air_arc_setup */
    s16 turn_frames;            /* +0x13C fighter_motion_update, fighter_move_advance */
    s16 turn_step;              /* +0x13E fighter_motion_update, fighter_move_advance */
    s16 knock_accum;            /* +0x140 cancel_cond_test, fighter_motion_update, fighter_move_advance */
    s16 recover_frames;         /* +0x142 fighter_motion_update, fighter_move_advance */
    s16 unk_144;                /* +0x144 fighter_motion_update, fighter_move_advance */
    s16 sound_script_cmd;       /* +0x146 fighter_sound_script_reset, move_sound_special, voice_script_step */
    s16 sound_script_frame;     /* +0x148 fighter_sound_script_reset, move_sound_special, voice_script_step */
    s16 unk_14A;                /* +0x14A cancel_cond_test, fighter_active_limbs_update, fighter_motion_update */
    u16 rep_count;              /* +0x14C fighter_motion_update, fighter_rep_count_update */
    s16 rep_timer;              /* +0x14E fighter_motion_update, fighter_rep_count_update */
    s16 rep_transition;         /* +0x150 fighter_rep_count_update */
    s16 unk_152;                /* +0x152 fighter_move_advance, fighter_blend_update_select */
    s16 move_frame;             /* +0x154 fighter_cancel_step, fighter_hit_cancel_try, fighter_ko_move_start */
    s16 transition;             /* +0x156 cancel_cond_test, fighter_cancel_step, fighter_hit_cancel_try */
    s16 transition_flag_hi;     /* +0x158 fighter_cancel_step, fighter_hit_cancel_try, fighter_ko_move_start */
    s16 unk_15A;                /* +0x15A fighter_cancel_step, fighter_hit_cancel_try, fighter_ko_move_start */
    s16 unk_15C;                /* +0x15C fighter_cancel_step, fighter_hit_cancel_try, fighter_ko_move_start */
    s16 unk_15E;                /* +0x15E fighter_cancel_step, fighter_hit_cancel_try, fighter_ko_move_start */
    s16 next_move_no;           /* +0x160 move to start; fighter_cancel_step, fighter_hit_cancel_try,
                                   fighter_move_advance */
    u8 pad_162[0x2];
    Move *move_rec;             /* +0x164 move record set by the move starters and posed as the next move by
                                   reaction_choose (was next_b in E1 reading); fighter_anim_tail_frames_maybe,
                                   fighter_cancel_step, fighter_ko_move_start */
    ReactionSet *reactions;     /* +0x168 reaction set set by the attacker; hit_detect, reaction_choose */
    Capsule capsules[4];        /* +0x16C attack capsules; attack_vec = capsules[0].p0 - p1
                                   (fighter_attack_vec_update), laser_common_update, fighter_capsule_update */
    PointA points_a[14];        /* +0x1CC body points (PJ of fighter_body_points_update) */
    PointB points_b[8];         /* +0x2E4 body points of the push (PJ of fighter_body_points_update) */
    Vec3 point0;                /* +0x364 copy of points_a[0] (fighter_body_points_update) */
    u8 pad_370[0x8];
    s32 unk_378[3];             /* +0x378 vector written by hit_detect_capsules_test (hit_detect passes p + 0x378),
                                   read by camera_hit_shot_pick */
    u8 pad_384[0x10];
    s32 prev[3];                /* +0x394 position of the previous frame */
    s32 delta[3];               /* +0x3A0 position - prev; [1] read by reaction_air_arc_setup */
    s32 attack_vec[3];          /* +0x3AC capsules[0].p0 - capsules[0].p1 (fighter_attack_vec_update) */
    s32 hit_attack_vec[3];      /* +0x3B8 attacker's attack_vec copied by fighter_attack_vec_update */
    Vec3 push;                  /* +0x3C4 displacement that separates the two bodies, added to x and cur
                                   (fighters_push_apply_maybe) */
    s32 life;                   /* +0x3D0 cancel_cond_test, fighter_cancel_step, fighter_move_advance */
    s32 unk_3D4;                /* +0x3D4 debug_print_distance, fighter_cancel_step, match_load */
    s32 life_max;               /* +0x3D8 debug_print_distance, match_load */
    u8 unk_3DC;                 /* +0x3DC hit_resolve_pair */
    u8 unk_3DD;                 /* +0x3DD champion_screen, fighter_skeleton_update, fighter_pair_start_set */
    u8 pad_3DE[0x2];
    s32 unk_3E0;                /* +0x3E0 fighter_pair_start_set, round_phase_step */
    u16 life_ratio;             /* +0x3E4 fighter_pair_start_set, life_ratio_update_maybe, round_winner_set */
    s16 unk_3E6;                /* +0x3E6 fighter_motion_update, fighter_move_advance, match_load */
    u16 input_dirs;             /* +0x3E8 cancel_next, cancel_on_hit_find, fighter_apply_input */
    u16 buttons_new;            /* +0x3EA cancel_next, cancel_on_hit_find, fighter_apply_input */
    u16 unk_3EC;                /* +0x3EC fighter_apply_input, fighter_input_reset, fighter_command_test */
    u8 pad_3EE[0x2];
    s32 history_pos;            /* +0x3F0 cancel_next, fighter_apply_input, fighter_cancel_step */
    s16 unk_3F4;                /* +0x3F4 fighter_apply_input */
    u8 pad_3F6[0x2];
    s32 btnbuf_count;           /* +0x3F8 fighter_apply_input, fighter_button_buffer_close,
                                   fighter_button_buffer_next */
    s32 btnbuf_read;            /* +0x3FC fighter_button_buffer_close, fighter_button_buffer_next,
                                   fighter_button_buffer_open */
    s32 btnbuf_timer;           /* +0x400 fighter_apply_input, fighter_button_buffer_close,
                                   fighter_button_buffer_open */
    u16 history[60];            /* +0x404 input ring indexed by history_pos (fighter_apply_input,
                                   fighter_motion_update, cancel_next: (history[pos] & 0xF) = direction, & 0x1F0 =
                                   buttons) */
    u16 btnbuf[10];             /* +0x47C button buffer indexed by btnbuf_count (fighter_apply_input) */
    u16 history_pressed[60];    /* +0x490 (fighter_apply_input) */
    s32 unk_508;                /* +0x508 fighter_apply_input, fighter_input_reset, fighter_command_test */
    s32 unk_50C;                /* +0x50C fighter_apply_input, fighter_input_reset, fighter_command_test */
    s32 unk_510;                /* +0x510 fighter_apply_input, fighter_input_reset, fighter_command_test */
    s32 unk_514;                /* +0x514 fighter_apply_input, fighter_input_reset, fighter_command_test */
    s32 unk_518;                /* +0x518 fighter_apply_input, fighter_input_reset */
    s32 unk_51C;                /* +0x51C move_prop_effects */
    u32 unk_520;                /* +0x520 char_models_load, anim_decode_count3_scaled_pair,
                                   anim_decode_count57_scaled_pair */
    u8 pad_524[0x4];
    s16 root_rot[9];            /* +0x528 rotation of the root matrix whose t is cur; first half copied to root_world
                                   by fighter_skeleton_update */
    u8 pad_53A[0x2];
    s32 cur[3];                 /* +0x53C position x, y, z; copy_pose_801694A8, copy_selected_player_pose,
                                   fighter_head_aim */
    MATRIX root_world;          /* +0x548 copy of the root matrix (fighter_skeleton_update) */
    u8 pad_568[0xC];
    FighterPart parts[24];      /* +0x574 drawn parts, 0x34 bytes (fighter_part_setup, fighter_skeleton_update) */
    Bone bones[24];             /* +0xA54 skeleton, 0x50 bytes (fighter_skeleton_update: 18 bones, then 6 accessory
                                   bones); bones[1].world.t, bones[2].world.t read by fighter_head_aim */
    void *unk_11D4;             /* +0x11D4 char_models_load, fighter_skeleton_update, fighter_slot_setup */
    u8 pad_11D8[0x4];
    s16 head_screen_x;          /* +0x11DC debug_print_distance, fighter_pair_start_set */
    s16 unk_11DE;               /* +0x11DE fighter_part_draw */
    s16 unk_11E0;               /* +0x11E0 cancel_cond_test, fighter_part_draw */
    s16 unk_11E2;               /* +0x11E2 cancel_cond_test, fighter_part_draw */
    s16 unk_11E4;               /* +0x11E4 cancel_cond_test, fighter_part_draw */
    u8 pad_11E6[0x2];
    u16 unk_11E8;               /* +0x11E8 fighter_face_vram_init, sword_glow_init_maybe,
                                   fighter_quad_strip_f0004_init_maybe */
    u16 unk_11EA;               /* +0x11EA fighter_face_vram_init, sword_glow_init_maybe,
                                   fighter_quad_strip_f0004_init_maybe */
    u16 unk_11EC;               /* +0x11EC sword_glow_init_maybe, fighter_quad_strip_f0004_init_maybe,
                                   fighter_quad_strip_f001a_init_maybe */
    u16 unk_11EE;               /* +0x11EE sword_glow_init_maybe, fighter_quad_strip_f0004_init_maybe,
                                   fighter_quad_strip_f001a_init_maybe */
    s32 unk_11F0;               /* +0x11F0 fighter_part_prims_init, fighter_tex_layout_set */
    s32 unk_11F4;               /* +0x11F4 fighter_part_prims_init, fighter_tex_layout_set */
    s32 unk_11F8;               /* +0x11F8 fighter_part_prims_init, sword_glow_init_maybe, fighter_tex_layout_set */
    s32 unk_11FC;               /* +0x11FC match_load, fighter_load, fighter_draw */
    s32 unk_1200;               /* +0x1200 0 or D_8019FA4C + 0x10 (set_character_extra_parts) */
    s32 unk_1204;               /* +0x1204 fighter_draw */
    void *unk_1208;             /* +0x1208 fighter_part_draw, set_accessory_flags (Rec8_80164F54 * in
                                   ending/80163554) */
    s32 unk_120C;               /* +0x120C address of bones[10] or bones[7] (set_character_extra_parts), read by
                                   draw_facing_icon */
    s16 unk_1210;               /* +0x1210 x from unk_11E8 (set_character_extra_parts, draw_facing_icon) */
    s16 unk_1212;               /* +0x1212 y from unk_11EA (set_character_extra_parts, draw_facing_icon) */
    s16 unk_1214;               /* +0x1214 fighter_hands_reset, fighter_motion_update, fighter_hand_anim_update */
    s16 unk_1216;               /* +0x1216 fighter_hands_reset, fighter_hand_anim_update, fighter_slot_setup */
    s16 unk_1218;               /* +0x1218 fighter_hands_reset, fighter_hand_anim_update */
    s16 hand_gauge[2];          /* +0x121A one per hand (hand_pose_request, fighter_hands_reset loop i < 2);
                                   fighter_hand_anim_update */
    s16 hand_target[2];         /* +0x121E one per hand (hand_pose_request, fighter_hands_reset) */
    s16 hand_speed[2];          /* +0x1222 one per hand (hand_pose_request, fighter_hands_reset) */
    u16 unk_1226;               /* +0x1226 fighter_face_vram_init, fighter_face_expression_set,
                                   fighter_face_expression_update */
    u16 unk_1228;               /* +0x1228 fighter_face_vram_init, fighter_face_expression_set,
                                   fighter_face_expression_update */
    u16 sway_tick;              /* +0x122A fighter_joint_sway */
    s16 extra_gauge;            /* +0x122C fighter_hands_reset, fighter_joint_sway, hand_pose_request */
    s16 extra_target;           /* +0x122E fighter_hands_reset, hand_pose_request */
    s16 extra_speed;            /* +0x1230 fighter_hands_reset, hand_pose_request */
    u8 pad_1232[0x2];
    u16 *unk_1234;              /* +0x1234 fighter_round_start_move, fighter_win_pose_start, fighter_pair_start_set */
    u8 pad_1238[0x30];
    u16 unk_1268;               /* +0x1268 fighter_skeleton_update, sword_glow_init_maybe,
                                   fighter_face_expression_set */
    u8 pad_126A[0x62];
    u8 unk_12CC;                /* +0x12CC fighter_motion_update, match_frame */
    u8 unk_12CD;                /* +0x12CD fighter_skeleton_update */
    u8 pad_12CE[0x32];
    s16 unk_1300;               /* +0x1300 fighter_head_aim, fighter_pair_start_set, round_start_step */
    s16 unk_1302;               /* +0x1302 fighter_move_advance, fighter_pair_start_set, side_active_fighter_reload */
    u8 part_parent_maybe[24];   /* +0x1304 parent part index per part (written by fighter_part_setup, s0 =
                                   ModelPart.parent) */
    u8 pad_131C[0x482];
    u16 unk_179E;               /* +0x179E fighter_root_update, fighter_blend_update, fighter_blend_update_select */
    u8 pad_17A0[0x8];
    s32 unk_17A8;               /* +0x17A8 anim_blend_pose, fighter_anim_tail_frames_maybe, fighter_skeleton_update */
    s32 unk_17AC;               /* +0x17AC anim_blend_pose, fighter_anim_tail_frames_maybe, replay_fighter_state_rec */
    s32 unk_17B0;               /* +0x17B0 anim_blend_pose, fighter_anim_tail_frames_maybe, fighter_blend_delta_set */
    Move *unk_17B4;             /* +0x17B4 anim_blend_pose, fighter_blend_update, fighter_blend_delta_set */
    u8 pad_17B8[0x4];
    s32 unk_17BC;               /* +0x17BC fighter_blend_update, fighter_blend_update_select, fighter_move_prev_save */
    u8 pad_17C0[0x27E];
    s16 unk_1A3E;               /* +0x1A3E anim_blend_root_y */
    u8 pad_1A40[0x4];
    s32 unk_1A44;               /* +0x1A44 replay_fighter_state_rec, replay_fighter_state_sync, fighter_root_update */
    u8 pad_1A48[0x4];
    s32 unk_1A4C;               /* +0x1A4C fighter_root_update, fighter_blend_update, fighter_blend_delta_set */
    s16 unk_1A50;               /* +0x1A50 anim_blend_root_y, fighter_root_update, fighter_blend_update */
    u8 pad_1A52[0x2];
    Move *unk_1A54;             /* +0x1A54 move recorded for the pose blend (fighter_blend_delta_set: = m or
                                   unk_17B4; replay records replay_fighter_state_rec, replay_fighter_state_sync) */
    Move *unk_1A58;             /* +0x1A58 second move of the blend (fighter_blend_delta_set: move_ptr_get or move;
                                   anim_decode_count57_scaled_pair reads its anim) */
    u8 unk_1A5C;                /* +0x1A5C replay_fighter_state_rec, replay_fighter_state_sync,
                                   fighter_blend_delta_set */
    u8 unk_1A5D;                /* +0x1A5D replay_fighter_state_rec, replay_fighter_state_sync,
                                   fighter_blend_delta_set */
    u8 pad_1A5E[0x2];
} Player;                        /* 0x1A60 */
SIZE_CHECK(Player, 0x1A60);

/* 802A72D8: x and z of players 0 and 1 kept by 800FC3E8. */
typedef struct PosSave {
    s32 x;
    s32 pad_04;
    s32 z;
    s32 pad_0C;
} PosSave;

/* ---------------------------------------------------------------- system */
/* archive_dir_rom 80195E38: 37 archives. */
typedef struct ArchiveEntry {
    u32 addr;
    u32 size;
} ArchiveEntry;
typedef struct Archive {
    ArchiveEntry *files;
    s32 count;
} Archive;

/* coin / credit block 802FE3B0 (system 8012D31C-8012D660). */
typedef struct CreditRec {
    u16 a, b, c, d;
} CreditRec;
typedef struct CreditPair {
    u16 x, y;
} CreditPair;
typedef struct Credits {
    s32 cnt[5];                 /* +0x000 */
    CreditPair w[4];            /* +0x014 */
    CreditRec rec[34];          /* +0x024 (D_802FE3D4) */
    u8 flag[5];                 /* +0x134 (D_802FE4E4) */
} Credits;

/* ---------------------------------------------------------------- AI: AI state (D_80243930), move lists, reactions */

/* AI range of the character: 12 bytes of D_8019A82C[character] copied into AiState (ai_init_players_maybe). */
typedef struct AiRange12 {
    s16 v[6];                   /* +0x0 six thresholds (ai_state_update: compared with the distance between the
                                   fighters); ai_init_players_maybe copies D_8019A82C[character] into it */
} AiRange12;                    /* 0xC */
SIZE_CHECK(AiRange12, 0xC);

typedef struct AiState {
    s32 player;                 /* +0x000 player index (0/1); ai_init_players_maybe writes it (FIELD(cur, s32, 0) =
                                   i)) */
    u16 unk_004;                /* +0x004 ai_pick_candidate_maybe, ai_pick_candidate_delayed_maybe,
                                   ai_opp_angle_input_set */
    s16 input;                  /* +0x006 pad played by the AI this frame (ai_pad_update_maybe reads the u16 at +6:
                                   cur; ai_chain_choose_maybe, ai_continue_string_maybe)) */
    u16 input_prev;             /* +0x008 pad of the previous frame (ai_pad_update_maybe: pressed = cur & (cur ^
                                   input_prev); input_prev = cur)) */
    u16 unk_00A;  /* +0x00A ai_init_players_maybe, ai_next_command_maybe */
    u16 *script;                /* +0x00C scripted pad sequence (words ended by 0), NULL if none (ai_script_start(u16
                                   *script), ai_script_decode_a/b_maybe)) */
    Move **unk_010;             /* +0x010 move table of the played character (ai_init_players_maybe:
                                   char_data_ptr_get(i)); ai_cancel_candidates_collect_maybe,
                                   ai_cancel_to_400000_exists_maybe, ai_collect_candidates_maybe +1** 1 */
    u8 pad_014[0x8];
    s32 unk_01C;  /* +0x01C ai_candidates_update_maybe */
    s32 unk_020;                /* +0x020 range (ai_decide_candidates_maybe, ai_answer_throw_maybe) */
    s32 unk_024;                /* +0x024 range_b (ai_reaction_pick_maybe, ai_hook_vs_1a5_maybe) */
    s32 unk_028;  /* +0x028 ai_init_players_maybe */
    s32 unk_02C;  /* +0x02C ai_init_players_maybe */
    s32 unk_030;                /* +0x030 ai_state_update */
    s32 unk_034;                /* +0x034 ai_decide_candidates_maybe, ai_mark_candidates_by_state_maybe,
                                   ai_opp_angle_input_set */
    s32 unk_038;                /* +0x038 ai_action_class_draw_maybe */
    s32 unk_03C;                /* +0x03C ai_candidates_update_maybe */
    s32 unk_040;  /* +0x040 ai_init_players_maybe */
    s32 unk_044;  /* +0x044 ai_init_players_maybe, ai_update_maybe */
    s32 unk_048;                /* +0x048 ai_move_attr_404_choice_run_maybe */
    s32 unk_04C;                /* +0x04C ai_chain_choose_maybe, ai_continue_string_maybe, ai_decide_candidates_maybe */
    s32 unk_050;                /* +0x050 ai_chain_choose_maybe, ai_continue_string_maybe, ai_decide_candidates_maybe */
    s32 unk_054;                /* +0x054 ai_action_plan_run_maybe */
    s32 unk_058;  /* +0x058 ai_init_players_maybe */
    s32 unk_05C;                /* +0x05C ai_chain_choose_maybe, ai_continue_string_maybe, ai_decide_candidates_maybe */
    s32 unk_060;                /* +0x060 ai_decide_candidates_maybe */
    s32 unk_064;                /* +0x064 ai_decide_candidates_maybe */
    s32 unk_068;                /* +0x068 ai_decide_candidates_maybe, ai_action_plan_run_maybe */
    s32 unk_06C;                /* +0x06C ai_chain_choose_maybe, ai_continue_string_maybe, ai_pick_candidate_maybe */
    s32 unk_070;                /* +0x070 ai_action_plan_run_maybe */
    s32 unk_074;  /* +0x074 ai_init_players_maybe */
    s32 unk_078;                /* +0x078 ai_candidates_update_maybe */
    s32 unk_07C;                /* +0x07C ai_decide_candidates_maybe, ai_reaction_pick_maybe, ai_opp_angle_input_set */
    s32 unk_080;                /* +0x080 ai_mark_candidates_maybe */
    s32 unk_084;                /* +0x084 ai_cancel_list_play_maybe, ai_cancel_full_window_play_maybe */
    Move *unk_088;              /* +0x088 move pointer (ai_state_update: FIELD(ai, u8 *, 0x88) = FIELD(self, u8 *,
                                   0xB0), self->move); ai_cancel_candidates_collect_maybe,
                                   ai_collect_candidates_maybe, ai_collect_chain_moves_maybe */
    Move *unk_08C;              /* +0x08C move being commanded (ai_set_command: unk_08C = move; ai_timers_tick_maybe
                                   reads air_start) */
    Move *unk_090;              /* +0x090 move to avoid (ai_collect_candidates_maybe: m == unk_090) */
    s32 unk_094;                /* +0x094 ai_answer_throw_maybe, ai_decide_candidates_maybe, ai_hook_vs_1449_maybe */
    s32 unk_098;                /* +0x098 ai_decide_candidates_maybe, ai_reaction_pick_maybe,
                                   ai_action_plan_run_maybe */
    s32 unk_09C;                /* +0x09C ai_decide_candidates_maybe, ai_reaction_pick_maybe,
                                   ai_buttons_1800_press_maybe */
    s32 unk_0A0;  /* +0x0A0 ai_init_players_maybe, ai_move_attr_404_choice_run_maybe */
    s32 unk_0A4;  /* +0x0A4 ai_init_players_maybe, ai_buttons_1800_press_maybe */
    Move *unk_0A8;              /* +0x0A8 remembered move (ai_timers_tick_maybe: unk_0A8 != D_80243934->move, reset
                                   to 0; ai_init_players_maybe) */
    s32 unk_0AC;                /* +0x0AC ai_collect_candidates_maybe, ai_decide_candidates_maybe,
                                   ai_entries_activate_maybe */
    s32 unk_0B0;                /* +0x0B0 ai_decide_candidates_maybe, ai_entries_activate_maybe,
                                   ai_entries_clear_if_maybe */
    s32 unk_0B4;                /* +0x0B4 ai_init_players_maybe, ai_routine_b4_run, ai_answer_throw_run_maybe */
    s32 unk_0B8;                /* +0x0B8 ai_routine_b8_run */
    s32 (*unk_0BC)(struct AiCandidate *);   /* +0x0BC current candidate filter (ai_candidate_filter_set:
                                               ai_candidate_move_id_10f_or_flag_test; ai_collect_candidates_maybe
                                               applies it through ai_entries_clear_if_maybe);
                                               ai_decide_candidates_maybe */
    s32 unk_0C0;                /* +0x0C0 ai_decide_candidates_maybe */
    s32 unk_0C4;                /* +0x0C4 ai_decide_candidates_maybe */
    s32 unk_0C8;                /* +0x0C8 ai_decide_candidates_maybe, ai_reaction_pick_maybe */
    s32 unk_0CC;                /* +0x0CC ai_routine_b4_run, ai_routine_b8_run, ai_action_plan_run_maybe */
    s32 unk_0D0;                /* +0x0D0 ai_hook_vs_1a5_maybe, ai_reaction_pick_maybe */
    u8 pad_0D4[0xC];
    s32 unk_0E0;                /* +0x0E0 ai_move_attr_4c02_cancel_pick_maybe */
    s32 unk_0E4;                /* +0x0E4 ai_decide_candidates_maybe, ai_move_attr_4c02_cancel_pick_maybe */
    s32 unk_0E8;  /* +0x0E8 ai_init_players_maybe */
    s32 unk_0EC;                /* +0x0EC ai_decide_candidates_maybe */
    s32 unk_0F0;                /* +0x0F0 ai_reaction_pick_maybe, ai_reaction_window_run_maybe */
    s32 unk_0F4;  /* +0x0F4 ai_init_players_maybe */
    s32 unk_0F8;                /* +0x0F8 ai_reaction_pick_maybe */
    s32 unk_0FC;                /* +0x0FC ai_chain_choose_maybe, ai_continue_string_maybe, ai_pick_candidate_maybe */
    s32 unk_100;                /* +0x100 ai_mark_candidates_chance_maybe */
    u8 pad_104[0x4];
    s32 unk_108;                /* +0x108 ai_continue_string_maybe, ai_pick_string_move_maybe */
    u8 pad_10C[0x18];
    s32 unk_124;                /* +0x124 ai_continue_string_maybe, ai_pick_string_move_maybe */
    u8 *unk_128;                /* +0x128 ai_continue_string_maybe, ai_pick_string_move_maybe */
    s32 unk_12C;                /* +0x12C ai_chain_choose_maybe, ai_candidates_update_maybe */
    s32 unk_130;                /* +0x130 ai_chain_choose_maybe, ai_collect_chain_moves_maybe,
                                   ai_candidates_update_maybe */
    Cancel *unk_134[4];         /* +0x134 candidate chains of ai_chain_choose_maybe (list[n] = e), 4 pointers */
    s32 unk_144;                /* +0x144 ai_decide_candidates_maybe */
    u8 pad_148[0x4];
    s32 unk_14C;                /* +0x14C ai_decide_candidates_maybe, ai_hook_own_key3, ai_candidates_update_maybe */
    s32 unk_150;                /* +0x150 ai_cancel_list_collect_maybe, ai_candidates_update_maybe,
                                   ai_cancel_list_play_maybe */
    Cancel *unk_154[48];        /* +0x154 candidate chains of ai_cancel_list_play_maybe (c = unk_154[i], i <
                                   unk_150), 48 pointers */
    s32 unk_214;  /* +0x214 ai_init_players_maybe */
    u8 pad_218[0x4];
    s32 unk_21C;                /* +0x21C ai_cancel_full_window_collect */
    s32 unk_220;                /* +0x220 ai_candidates_update_maybe, ai_cancel_full_window_play_maybe */
    s32 unk_224;                /* +0x224 ai_cancel_full_window_collect, ai_candidates_update_maybe,
                                   ai_cancel_full_window_play_maybe */
    Cancel *unk_228[10];        /* +0x228 chains kept by ai_cancel_full_window_collect (st->unk_228[n] = e, n < 10);
                                   ai_cancel_full_window_play_maybe replays them */
    s32 unk_250;  /* +0x250 ai_init_players_maybe */
    s32 unk_254;                /* +0x254 ai_cancel_full_window_collect */
    s32 unk_258;                /* +0x258 ai_cancel_list_play_maybe, ai_cancel_full_window_play_maybe */
    s32 unk_25C;                /* +0x25C ai_load_params, ai_cancel_list_play_maybe, ai_cancel_full_window_play_maybe */
    s32 unk_260;                /* +0x260 ai_pick_candidate_delayed_maybe, ai_cancel_pending_step */
    Cancel *unk_264;            /* +0x264 chain kept (ai_pick_candidate_delayed_maybe: unk_264 = cand->cancel;
                                   ai_cancel_pending_step reads type and next) */
    s32 unk_268;                /* +0x268 ai_pick_candidate_delayed_maybe, ai_cancel_pending_step */
    s32 unk_26C;                /* +0x26C ai_countdown_update_maybe */
    s32 unk_270;                /* +0x270 ai_mark_candidates_by_state_maybe */
    s32 unk_274;                /* +0x274 ai_cancel_flags_pick_maybe */
    s32 unk_278;                /* +0x278 ai_cancel_flags_pick_maybe */
    Move *unk_27C;              /* +0x27C move pointer (ai_state_update: FIELD(ai, u8 *, 0x27C) = D_8024392C->move) */
    Move *unk_280;              /* +0x280 move of the opponent (ai_reaction_pick_maybe: D_8024392C->move == unk_280) */
    u8 pad_284[0x8];
    s32 unk_28C;                /* +0x28C ai_mark_candidates_maybe, ai_action_plan_run_maybe */
    s32 unk_290;                /* +0x290 ai_reaction_pick_maybe */
    s32 unk_294;                /* +0x294 ai_state_update */
    s32 unk_298;                /* +0x298 ai_state_update (op->anim_frame < unk_298, with unk_27C = move of the
                                   opponent) */
    s32 unk_29C;                /* +0x29C ai_decide_candidates_maybe, ai_cancel_list_collect_maybe,
                                   ai_opp_angle_input_set */
    s32 unk_2A0;                /* +0x2A0 ai_decide_candidates_maybe, ai_hook_vs_1a5_maybe, ai_mark_candidates_maybe */
    s32 unk_2A4;                /* +0x2A4 ai_decide_candidates_maybe, ai_mark_candidates_by_state_maybe,
                                   ai_reaction_pick_maybe */
    s32 unk_2A8;                /* +0x2A8 ai_decide_candidates_maybe, ai_reaction_pick_maybe */
    s32 unk_2AC;                /* +0x2AC ai_state_update */
    s32 unk_2B0;                /* +0x2B0 ai_timers_tick_maybe (= unk_2A4) */
    s32 unk_2B4;                /* +0x2B4 ai_decide_candidates_maybe, ai_mark_candidates_by_state_maybe */
    s32 unk_2B8;                /* +0x2B8 ai_reaction_pick_maybe */
    s32 unk_2BC;  /* +0x2BC ai_init_players_maybe */
    u8 pad_2C0[0x4];
    s32 unk_2C4;                /* +0x2C4 ai_decide_candidates_maybe */
    Move *unk_2C8;              /* +0x2C8 move of the opponent (ai_state_update: unk_2C8 = D_8024392C->move) */
    u8 pad_2CC[0x4C];
    s32 unk_318;                /* +0x318 ai_move_attr_404_choice_run_maybe */
    s32 unk_31C;                /* +0x31C ai_move_attr_404_choice_run_maybe */
    s32 unk_320;                /* +0x320 ai_move_attr_404_choice_run_maybe */
    s32 unk_324;  /* +0x324 ai_update_maybe */
    s32 unk_328;                /* +0x328 ai_decide_candidates_maybe, ai_hook_vs_1a5_maybe, ai_reaction_pick_maybe */
    s32 unk_32C;                /* +0x32C ai_reaction_pick_maybe */
    s32 unk_330;                /* +0x330 ai_reaction_pick_maybe */
    s32 unk_334;                /* +0x334 read as s32 / u32 / u16 at +0x334 (ai_decide_candidates_maybe,
                                   ai_reaction_pick_maybe, ai_move_id_vs_opp_attrs_test_maybe) */
    s32 unk_338;                /* +0x338 ai_mark_candidates_by_state_maybe, ai_reaction_pick_maybe,
                                   ai_action_class_draw_maybe */
    u8 pad_33C[0x8];
    s16 unk_344;  /* +0x344 ai_chain_choose_maybe, ai_pick_candidate_maybe, ai_pick_candidate_delayed_maybe,
                     ai_cancel_start_update_maybe */
    s16 unk_346;                /* +0x346 ai_init_players_maybe */
    s16 unk_348;  /* +0x348 ai_init_players_maybe */
    s16 unk_34A;  /* +0x34A ai_init_players_maybe */
    s16 unk_34C;  /* +0x34C ai_init_players_maybe */
    s16 unk_34E;                /* +0x34E ai_pick_string_move_maybe */
    s16 unk_350;                /* +0x350 ai_decide_candidates_maybe */
    s16 unk_352;                /* +0x352 ai_continue_string_maybe */
    u8 pad_354[0x2];
    s16 unk_356;                /* +0x356 ai_mark_candidates_chance_maybe, ai_cancel_list_collect_maybe */
    s16 unk_358;                /* +0x358 ai_decide_candidates_maybe */
    s16 unk_35A;                /* +0x35A ai_decide_candidates_maybe */
    s16 unk_35C;                /* +0x35C ai_reaction_pick_maybe */
    s16 unk_35E;                /* +0x35E ai_reaction_pick_maybe */
    s16 unk_360;                /* +0x360 ai_decide_candidates_maybe, ai_reaction_pick_maybe */
    s16 unk_362;                /* +0x362 ai_reaction_pick_maybe */
    s16 unk_364;                /* +0x364 ai_reaction_pick_maybe, ai_action_class_draw_maybe,
                                   ai_reaction_window_run_maybe */
    s16 unk_366;                /* +0x366 ai_reaction_window_run_maybe */
    u8 pad_368[0x2];
    s16 unk_36A;                /* +0x36A ai_reaction_window_run_maybe */
    u8 pad_36C[0x2];
    s16 unk_36E;  /* +0x36E ai_chain_choose_maybe */
    s16 unk_370;                /* +0x370 ai_chain_choose_maybe */
    s16 unk_372;                /* +0x372 ai_load_params, ai_cancel_list_play_maybe */
    s16 unk_374;                /* +0x374 ai_cancel_list_play_maybe */
    s16 unk_376;                /* +0x376 ai_load_params, ai_cancel_full_window_play_maybe */
    s16 unk_378;                /* +0x378 ai_cancel_full_window_play_maybe */
    s16 unk_37A;                /* +0x37A ai_reaction_pick_maybe, ai_routine_b4_run, ai_routine_b8_run */
    s16 unk_37C;                /* +0x37C ai_decide_candidates_maybe */
    u8 pad_37E[0x8];
    s16 unk_386;                /* +0x386 ai_decide_candidates_maybe, ai_cancel_full_window_collect,
                                   ai_cancel_list_play_maybe */
    s16 unk_388;                /* +0x388 ai_decide_candidates_maybe, ai_opp_angle_input_set */
    u8 pad_38A[0x2];
    s16 unk_38C;                /* +0x38C ai_action_class_draw_maybe */
    u8 pad_38E[0xC];
    s16 unk_39A;                /* +0x39A ai_reaction_pick_maybe */
    u8 pad_39C[0x2];
    s16 unk_39E;                /* +0x39E ai_reaction_pick_maybe */
    u8 pad_3A0[0x2];
    s16 unk_3A2;                /* +0x3A2 ai_move_attr_4c02_cancel_pick_maybe */
    s16 unk_3A4;                /* +0x3A4 ai_move_attr_4c02_cancel_pick_maybe */
    u8 pad_3A6[0x4];
    s16 unk_3AA;                /* +0x3AA ai_cancel_flags_pick_maybe */
    s16 unk_3AC;                /* +0x3AC ai_move_attr_4c02_cancel_pick_maybe */
    s16 unk_3AE;                /* +0x3AE ai_buttons_1800_press_maybe */
    s16 unk_3B0;                /* +0x3B0 ai_pick_candidate_delayed_maybe */
    s16 unk_3B2;                /* +0x3B2 ai_reaction_pick_maybe */
    s16 unk_3B4;                /* +0x3B4 ai_reaction_pick_maybe */
    u8 pad_3B6[0x6];
    AiRange12 unk_3BC;          /* +0x3BC ai_init_players_maybe (D_8019A82C[played character]) */
    AiRange12 unk_3C8;          /* +0x3C8 ai_init_players_maybe (D_8019A82C[opposing character]) */
    s32 unk_3D4;                /* +0x3D4 ai_cancel_candidates_collect_maybe, ai_candidate_hit_test_maybe,
                                   ai_cancel_list_play_maybe */
    s32 unk_3D8;                /* +0x3D8 ai_state_update (w[0x3D8 / 4] = hp < ohp), ai_attack_commit_maybe */
} AiState;                       /* 0x3DC */
SIZE_CHECK(AiState, 0x3DC);
/* ---------------------------------------------------------------- stage effects: FxObj, FxMotion, fx_alloc pool */

/* Motion of an effect (0x24 bytes) */
typedef struct FxMotion {
    u16 pitch;                  /* +0x00 angle around x (fx_random_direction) */
    u16 yaw;                    /* +0x02 angle around y (fx_random_direction, fx_ground_slide) */
    u8 pad_04[0x4];
    s16 speed;                  /* +0x08 length of the velocity */
    u8 pad_0A[0x2];
    u16 vx_frac;                /* +0x0C velocity x, 16.16: low half */
    s16 vx;                     /* +0x0E velocity x, integer part */
    u16 vy_frac;                /* +0x10 velocity y, low half */
    s16 vy;                     /* +0x12 velocity y, integer part */
    u16 vz_frac;                /* +0x14 velocity z, low half */
    s16 vz;                     /* +0x16 velocity z, integer part */
    Vec3 pos;                   /* +0x18 world position of the effect (FxObj +0x2C) */
} FxMotion;                     /* 0x24 */
SIZE_CHECK(FxMotion, 0x24);

/* Effect object of the stage (0xA8 bytes, pool chained by fx_pool_init 801564EC, taken by fx_alloc 80156C54, given back
   by fx_free 80156CB8, run by fx_update_draw 80155D34 through a routine per type). */
typedef struct FxObj {
    struct FxObj *prev;         /* +0x00 previous FxObj of its list (fx_free, fx_alloc, fx_pool_init) */
    struct FxObj *next;         /* +0x04 next FxObj of its list (fx_update_draw, fx_free, fx_alloc, fx_pool_init) */
    u8 *quad;                   /* +0x08 4 SVECTOR around pos */
    u16 flags;                  /* +0x0C bit 0x80 in service (fx_alloc sets 0x80, fx_free only frees an object that
                                   has it), 0x40 drawn (fx_update_draw projects and links its prims), 0x02 leaves a
                                   24-byte capsule record (fx_update_draw), with 0x08 = fighter slot 0 (table
                                   D_80345E90) or 0x04 = slot 1 (D_80346AC0) (fx_special_fire_maybe, fx_special_25);
                                   as */
    s16 unk_00E;                /* +0x0E fx_type21_init, fx_type18_init, fx_type4_init */
    u8 type;                    /* +0x10 routine of fx_update_draw's switch */
    u8 state;                   /* +0x11 state of the type's routine, 0 = init (fx_alloc clears it) */
    u8 pad_12[0x2];
    FxMotion motion;            /* +0x14 angles, speed, velocity and position */
    s32 unk_038;                /* +0x38 parent FxObj of type 0x15 (fx_type18_follow_bones_mid) */
    s32 unk_03C;                /* +0x3C fx_update_draw, fx_type6_update_maybe, fx_type10_update */
    s32 unk_040;                /* +0x40 fx_update_draw, fx_type6_update_maybe, fx_type10_update */
    s32 counter;                /* +0x44 frame counter of the state */
    s32 duration;               /* +0x48 limit of counter */
    s32 frame;                  /* +0x4C index of the uv frame */
    s32 link;                   /* +0x50 fade level 0..0x80 (fx_type18_update) */
    s32 unk_054;                /* +0x54 fx_update_draw */
    POLY_FT4 prims[2];          /* +0x58 one textured quad per frame buffer */
} FxObj;                        /* 0xA8 */
SIZE_CHECK(FxObj, 0xA8);

/* ---------------------------------------------------------------- stage: stage packets (D_802439B4, D_80243AAC),
   models, lights */

/* 4-byte group of a stage command: the meaning depends on the command (stage_ft3_build to stage_gt4_texwin_build).
   Textured vertex: a = u, b = v; c, d = bytes of the clut word (groups 0 and 2 of the command) or tpage (group 1).
   Color: a = r, b = g, c = b. The bytes c, d also form a u16 word (clut, tpage) read by STAGE_WORD. */
typedef struct StageGrp {
    u8 a;                       /* +0x0 u (textured vertex) or r (color) */
    u8 b;                       /* +0x1 v or g */
    u8 c;                       /* +0x2 low byte of the clut / tpage word, or b */
    u8 d;                       /* +0x3 high byte of the word */
} StageGrp;                     /* 0x4 */
SIZE_CHECK(StageGrp, 0x4);
/* u16 word of the bytes c, d of a group (+0x2 of the group): clut of group 0 or 2, tpage of group 1 (FT3/GT3/FT4/GT4
   prims). */
#define STAGE_WORD(g) (*(u16 *)&(g).c)

/* Stage command, read at D_802439B4 (pointer that advances by 0x10 to 0x2C bytes according to the command in
   stage_packets_build, the short values -0x100..-0xF9 replace the command word).
   code: command word (kind << 24 | sizes); code < 0: short command (stage_ft4_texwin_build, stage_gt4_texwin_build). */
typedef struct StageCmd {
    s32 code;                   /* +0x00 command word (stage_packets_build: 0x20000304, 0x24000507, ... 0x3C00080C) */
    StageGrp g[10];             /* +0x04 4-byte groups (10: the largest command is 0x2C bytes) */
} StageCmd;                     /* 0x2C */
SIZE_CHECK(StageCmd, 0x2C);

/* Header of the stage block stage_file (0xC bytes, stage_packets_build skips this header, then the entries of 0x1C
   bytes: one per packet). unk_004: read in stage_load (grid step = unk_004 * 10, D_80243A00); the rest is not
   read by these units. */
typedef struct StageBlockHdr {
    s32 unk_000;                /* +0x000 not read in stage/801501C4 */
    s32 unk_004;                /* +0x004 stage_load: D_80243A00 = unk_004 * 10 */
    s32 unk_008;                /* +0x008 not read in stage/801501C4 */
} StageBlockHdr;                /* 0xC */
SIZE_CHECK(StageBlockHdr, 0xC);

/* ---------------------------------------------------------------- menus, attract, endings, texts: screens, cursors,
   sprites */

/* Ranking table D_802FDE58 (bss): time tables (34 rows of 12 bytes) and win tables (10 rows of
   10 bytes), display order and state of the ranking screen (attract/80132030). game_text/80128028 keeps its local
   views of the same block (BestBoard_80128C6C, RankBoard_80128DB8). */
typedef struct RankBoard {
    u8 *best_row;               /* +0x000 row of the best time entered, name at +6 (ranking_screen_update;
                                   BestBoard_80128C6C last) */
    u8 *win_row;                /* +0x004 row of the win entered, name at +4 (ranking_screen_update;
                                   RankBoard_80128DB8 newest) */
    u8 time_rows[0x198];        /* +0x008 34 rows of 12 bytes, score s32 at +0 (ranking_build_order,
                                   rank_entry_draw_full) */
    u8 win_rows[0x64];          /* +0x1A0 10 rows of 10 bytes (ranking_sort_table, rank_wins_entry_draw) */
    u8 pad_204[0x60];           /* +0x204 8 records of best_check (Record12 of game_text) */
    u16 screen_mode;            /* +0x264 ranking displayed: 0 order, 1 wins, 2 total (ranking_screen_update,
                                   rank_list_draw) */
    u8 flags;                   /* +0x266 bit 1: name to enter for best_row, bit 2: for win_row
                                   (ranking_screen_update) */
    u8 who;                     /* +0x267 (name_entry_init rk[0x267]) */
    u8 who_a;                   /* +0x268 (name_entry_init rk[0x268]) */
    u8 pad_269;                 /* +0x269 */
    u16 phase;                  /* +0x26A state of ranking_screen_update (0 to 4, 0xF: return) */
    s16 list_y;                 /* +0x26C y of the list; + i * 0x5E per row (rank_list_draw, ranking_screen_update) */
    s16 list_y_target;          /* +0x26E target y of the list (ranking_screen_update case 6, 12) */
    u16 timer;                  /* +0x270 state counter (case 7, 13) */
    u16 hold_frames;            /* +0x272 wait duration: 150 * D_80243910 (case 1), 130 * D (ranking_build_all) */
    u16 row_alpha;              /* +0x274 fade of the rows, 0x40 at most (case 7, 11) */
    u16 count;                  /* +0x276 number of rows of the ranking (ranking_build_order, rank_list_draw) */
    u16 order[34];              /* +0x278 index into time_rows (or win_rows) per rank (ranking_build_order,
                                   ranking_build_all) */
    s32 scroll_index;           /* +0x2BC row at the top of the screen (case 5, 7, 11) */
    s32 visible_count;          /* +0x2C0 rows already visible (rank_list_draw: i < visible_count) */
    u16 share[34];              /* +0x2C4 share of each character (ranking_build_all, ratio_permille_get) */
    u16 unk_308;                /* +0x308 fourth argument of rank_entry_draw (rank_list_draw mode 2) */
    u16 unk_30A;                /* +0x30A written by ranking_screen_update case 11 */
    u16 cursor_maybe;           /* +0x30C current rank, highlighted (rank_list_draw: == j) */
    u8 pad_30E[0x6];            /* +0x30E */
    s32 pulse;                  /* +0x314 blink phase (rank_entry_draw_full, rank_wins_entry_draw) */
    s32 pulse_dir;              /* +0x318 blink direction, ~ at each turn (rank_entry_draw_full,
                                   rank_wins_entry_draw) */
} RankBoard;                /* 0x31C: minimum size, last field at +0x318 */
SIZE_CHECK(RankBoard, 0x31C);
/* ---------------------------------------------------------------- effects (FxSprite, FxScatter...) and camera
   (CameraWork...) */

/* CameraWork: the work block of the camera, camera_work (0x80305798, declared as s32 []). Its size is not known: the
   largest offset read is 0xB8. */
typedef struct CameraWork {
    s32 unk_000;                /* +0x000 state of the camera (switch (camera_work[0]) of camera_state_update_maybe:
                                   1, 2, 6; ai_work_reset_maybe: = 1; camera_track_shot_start_noaim: = 6 or 2) */
    s32 unk_004;                /* +0x004: camera_move_shot_start_at, camera_track_shot_start_aim (src/ai) */
    s32 unk_008;                /* +0x008: same */
    s32 unk_00C;                /* +0x00C: same (camera_work[3] = 0x1000: scale, camera unit) */
    u8 pad_010[0x20];
    s32 unk_030;                /* +0x030: camera_shot_start_maybe, camera_move_shot_start_at,
                                   camera_track_shot_start_aim */
    s32 unk_034;                /* +0x034: same */
    s32 unk_038;                /* +0x038: same */
    s32 unk_03C;                /* +0x03C: same */
    s32 unk_040;                /* +0x040: same */
    s32 unk_044;                /* +0x044: camera_move_shot_start_at, camera_track_shot_start_aim */
    s32 unk_048;                /* +0x048: same; camera_work[0x48/4] = 0 or r < 2 (indicator) */
    s32 unk_04C;                /* +0x04C: camera_shot_start_maybe */
    s32 unk_050;                /* +0x050: camera_move_shot_start_at, camera_shot_start_maybe,
                                   camera_track_shot_start_aim */
    s32 shot_id;                /* +0x054 */
    s32 unk_058;                /* +0x058: camera_move_shot_start_at, camera_seq_shot_update,
                                   camera_shot_start_maybe; = -1 */
    u8 pad_05C[0x4];
    void *last_move;            /* +0x060: Move * of the player (camera_seq_shot_update: FIELD(p, void *, 0xB0)) */
    s32 pitch;                  /* +0x064 */
    s32 yaw;                    /* +0x068 */
    s32 unk_06C;                /* +0x06C: camera_seq_shot_update */
    u8 pad_070[0x4];
    s32 unk_074;                /* +0x074: camera_shot_start_maybe */
    u8 pad_078[0x4];
    s32 unk_07C;                /* +0x07C: camera_shot_start_maybe */
    s32 unk_080;                /* +0x080: camera_shot_start_maybe */
    s32 unk_084;                /* +0x084: camera_move_shot_start_at, camera_track_shot_start_aim; = 0 */
    u8 pad_088[0x4];
    s32 pivot_x;                /* +0x08C */
    s32 pivot_y;                /* +0x090 */
    s32 pivot_z;                /* +0x094 */
    u8 pad_098[0x8];
    s32 unk_0A0;                /* +0x0A0: camera_track_shot_start_aim; = 0 */
    s32 unk_0A4;                /* +0x0A4 camera_range_preset_set_maybe (= D_800201C0[stage_id].v[0]; re-read to
                                   bound the zoom) */
    s32 unk_0A8;                /* +0x0A8: camera_range_clamp_apply (with +0x0AC); camera_work[0xA8/4] = 0x258 */
    s32 unk_0AC;                /* +0x0AC: camera_range_clamp_apply; camera_work[0xAC/4] = 0x7D0 */
    s32 unk_0B0;                /* +0x0B0: camera unit: camera_work[0xB0/4] = 0; camera_range_preset_set_maybe (=
                                   v[3]) */
    s32 unk_0B4;                /* +0x0B4 camera_range_preset_set_maybe (= D_800201C0[stage_id].v[4]) */
    s32 unk_0B8;                /* +0x0B8: camera_move_shot_start_at, camera_track_shot_start_aim */
} CameraWork;

/* FxSprite: an effect sprite (spark, hit) of hit_fx_spawn_80120420 and hit_fx_sprite_init (src/effects/8011D454.c). */
typedef struct FxSprite {
    s16 tick;                   /* +0x00 */
    s16 life;                   /* +0x02 */
    s16 life_max;               /* +0x04 */
    s16 w;                      /* +0x06 width of the cell (set +0x6) */
    s16 h;                      /* +0x08 height of the cell (set +0x8) */
    s16 du;                     /* +0x0A u step per frame */
    s16 frames;                 /* +0x0C */
    s16 frame;                  /* +0x0E */
    s16 rows;                   /* +0x10 */
    s16 row;                    /* +0x12 */
    u16 vram_x;                 /* +0x14 (copied from the texture slice, slot +0x4) */
    u16 vram_y;                 /* +0x16 */
    s16 u;                      /* +0x18 */
    s16 v;                      /* +0x1A */
    u16 clut_x;                 /* +0x1C (slot +0x0) */
    u16 clut_y;                 /* +0x1E (slot +0x2) */
    s32 x;                      /* +0x20 */
    s32 y;                      /* +0x24 */
    s32 z;                      /* +0x28 */
    s32 vx;                     /* +0x2C */
    s32 vy;                     /* +0x30 */
    s32 vz;                     /* +0x34 */
    s16 flip;                   /* +0x38 */
    s16 mode;                   /* +0x3A: blend rate (abr of the tpage) */
} FxSprite;                 /* 0x3C */
SIZE_CHECK(FxSprite, 0x3C);

/* FxSet: record of a sprite set loaded from the ROM (set of hit_fx_spawn_80120420, hit_fx_sprite_init);
   its size is not known. Fields read at the offset by the code: life_max (u16 +0x4), w (+0x6), h (+0x8), mode (+0xA). */
typedef struct FxSet {
    u8 pad_000[0x4];
    u16 life_max;               /* +0x004: FIELD(set, u16, 4), copied into FxSprite.life_max */
    u16 w;                      /* +0x006: FIELD(set, u16, 6), copied into FxSprite.w (and s16 6: du = w / 4) */
    u16 h;                      /* +0x008: FIELD(set, u16, 8), copied into FxSprite.h (and s16 8: rows = 0x100 / h) */
    u16 mode;                   /* +0x00A: FIELD(set, u16, 0xA), copied into FxSprite.mode */
} FxSet;

/* FxTex: a texture slice (4 u16) of a sprite: slot of hit_fx_spawn_80120420 and hit_fx_sprite_init; copied
   into FxSprite (clut_x, clut_y, vram_x, vram_y). Size not known (4 fields read, 0x8 at the slot stride). */
typedef struct FxTex {
    u16 clut_x;                 /* +0x000: FIELD(slot, u16, 0), copied into FxSprite.clut_x */
    u16 clut_y;                 /* +0x002: FIELD(slot, u16, 2), copied into FxSprite.clut_y */
    u16 vram_x;                 /* +0x004: FIELD(slot, u16, 4), copied into FxSprite.vram_x and u */
    u16 vram_y;                 /* +0x006: FIELD(slot, u16, 6), copied into FxSprite.vram_y and v */
} FxTex;

/* ---------------------------------------------------------------- namco_io, system, sound, loop, rare game */
/* Display mode (16 bytes): display_modes + n * 16, read by display_mode_set (mode chosen, GsInitGraph / GsDefDispBuff)
   and display_buffer_clear (rectangle of the screen). The names of 0x8..0xE are those of the
   arguments of GsInitGraph(w, h, c, ..) and GsDefDispBuff(..., e). */
typedef struct DisplayMode {
    u16 unk_000;                /* +0x000: copied with +0x004 into D_802438B8 (display_mode_set, "p") */
    s16 unk_002;                /* +0x002: display_buffer_clear h = FIELD(r, s16, 0x2); t = h + unk_006 */
    s16 unk_004;                /* +0x004: display_buffer_clear w = FIELD(r, s16, 0x4) */
    s16 unk_006;                /* +0x006: display_buffer_clear t = h + FIELD(r, s16, 0x6) */
    u16 screen_w_maybe;         /* +0x008: GsInitGraph (w), 0x100 tested as s16 (display_mode_set: 0x100 = mode 3 / 8
                                   of D_803A81E8) */
    u16 screen_h_maybe;         /* +0x00A: GsInitGraph (h), func_8019054C */
    u16 gs_mode_maybe;          /* +0x00C: GsInitGraph (3rd argument, 1 as 4th) */
    u16 buf_y_maybe;            /* +0x00E: GsDefDispBuff (y of the buffer, + 0x200 in double buffer; 0 tested) */
} DisplayMode;                  /* 0x10 */
SIZE_CHECK(DisplayMode, 0x10);

/* Table of time cues D_80195D58 (8 bytes per cue, end at time 0xFFFF): timecue_kind2_arg_get and
   timecue_kind2_next_arg_get (system/8012D974) read it with these fields; timecue_run_due and
   timecue_kind4_recent_test read it with their local structures (Rec, Ent8012E1B0: same offset for time, type/kind
   and arg). kind = 2: arg is used (both functions). */
typedef struct TimeCue {
    u16 time;                   /* +0x000: time of the table (0xFFFF = end) */
    u16 kind;                   /* +0x002: kind of the cue (2 = arg read) */
    s32 arg;                    /* +0x004 */
} TimeCue;                      /* 0x8 */
SIZE_CHECK(TimeCue, 0x8);

/* Cabinet settings (block D_803A6688, 0xDC bytes, copied to and from the H8 shared RAM by halfwords_to_bytes /
   eeprom_write): loop_settings_load (800F8E38) copies bytes 0x33..0xD8 into the globals; refresh_io_flags
   (8017C9F8) and set_defaults (8017FE0C, mode at 0xD8) also read them. */
typedef struct LoopSettings {
    u8 pad_000[0x33];
    u8 unk_033;                 /* +0x033: loop_settings_load -> D_8024356E */
    u8 unk_034;                 /* +0x034: -> D_80243588 (s16) */
    u8 unk_035;                 /* +0x035: -> D_8024358A (s16) */
    u8 unk_036;                 /* +0x036: -> D_80243592 (u16) */
    u8 unk_037;                 /* +0x037: -> D_8024351C */
    u8 unk_038;                 /* +0x038: -> D_80243530 (u16) */
    u8 unk_039;                 /* +0x039: -> D_80243590 */
    u8 unk_03A;                 /* +0x03A: -> D_80243526 */
    u8 unk_03B;                 /* +0x03B: -> D_802434BC (s16) */
    u8 unk_03C;                 /* +0x03C: -> D_8024354A (s16) */
    u8 unk_03D;                 /* +0x03D: -> D_80243516 (u16) */
    u8 unk_03E;                 /* +0x03E: -> D_80243520 */
    u8 unk_03F;                 /* +0x03F: -> D_80243576 */
    u8 unk_040;                 /* +0x040: -> D_802434E6 */
    u8 pad_041[0x93];
    u8 unk_0D4;                 /* +0x0D4: -> D_80243570 */
    u8 pad_0D5[0x2];
    u8 unk_0D7;                 /* +0x0D7: -> D_80243554 (s16) */
    u16 unk_0D8;                /* +0x0D8: -> D_802434DA; mode of set_defaults (s16) */
    u8 pad_0DA[0x2];
} LoopSettings;                 /* 0xDC */
SIZE_CHECK(LoopSettings, 0xDC);

/* Screen environments (PsyQ DRAWENV and DISPENV): D_803A6568 (2 DRAWENV) and D_803A6620 (2 DISPENV) are read and
   written by init_screen_envs, screen_frame_flip and the switch routine of 8017BBEC (PutDrawEnv / PutDispEnv). PsyQ
   layout (DRAWENV = 0x1C + DR_ENV of 0x40; DISPENV = 2 RECT + 4 bytes). */
typedef struct DrawEnv {
    RECT clip;                  /* +0x000: clip area (D_803A6568[0..3] written by init_screen_envs) */
    s16 ofs[2];                 /* +0x008 (SDK) */
    RECT tw;                    /* +0x00C (SDK) */
    u16 tpage;                  /* +0x014 (SDK) */
    u8 dtd;                     /* +0x016 (SDK) */
    u8 dfe;                     /* +0x017 (SDK) */
    u8 isbg;                    /* +0x018: colored background (1 at each init, 8017BBEC) */
    u8 r0;                      /* +0x019: background color, 0 */
    u8 g0;                      /* +0x01A: same */
    u8 b0;                      /* +0x01B: same */
    u8 dr_env[0x40];            /* +0x01C: DR_ENV (SDK), not read */
} DrawEnv;                      /* 0x5C */
SIZE_CHECK(DrawEnv, 0x5C);

typedef struct DispEnv {
    RECT disp;                  /* +0x000: buffer area (SDK) */
    RECT screen;                /* +0x008: displayed area; screen.x = D_80243D20, screen.y = D_80243D22
                                   (init_screen_envs) */
    u8 isinter;                 /* +0x010 (SDK) */
    u8 isrgb24;                 /* +0x011 (SDK) */
    u8 pad_012[0x2];
} DispEnv;                      /* 0x14 */
SIZE_CHECK(DispEnv, 0x14);

/* ---------------------------------------------------------------- models of stage_file_b: records */

/* Record of D_803530E0[i] (one per model of the stage, filled by stage_extra_models_build from the header loaded in
   stage_file_b: words +0x0C, +0x10, +0x1C, +0x20, read by FIELD). */
typedef struct StageModelRec {
    s32 cmd_count;              /* +0x00 number of commands (header +0x20; bound of the call loop of
                                   stage_cmd_prim_build, one command each) */
    s32 cmds;                   /* +0x04 address of the first command (StageCmd *, = D_80243AAC after
                                   stage_extra_models_build) */
    s32 unk_008;                /* +0x08 address buf + 0xC + (header +0x0C) (stage_extra_models_build) */
    s32 unk_00C;                /* +0x0C copy of the header +0x10 (stage_extra_models_build) */
} StageModelRec;                /* 0x10 */
SIZE_CHECK(StageModelRec, 0x10);

/* ---------------------------------------------------------------- combat, rules, characters, loop, rare game,
   camera */

/* Directional light of the fighters (0x10 bytes): the direction (x, y, z, 4096 = 1.0) and the colour of a light of
   the PsyQ light matrix; three of them (0x30 bytes) are built by stage_lights_set and stage_lights_apply from the
   StageLight records, then split into light_matrix (directions) and color_matrix (colours). */
typedef struct LightRec {
    s32 v[3];                   /* +0x00 direction (stage_lights_set, stage_lights_apply, stage_light_record_apply) */
    u8 c[3];                    /* +0x0C colour r, g, b (shifted by 4 into color_matrix) */
    u8 pad_0F[0x1];
} LightRec;                 /* 0x10 */
SIZE_CHECK(LightRec, 0x10);

/* ---------------------------------------------------------------- effects, namco_io, system, sound */
/* Table D_8002A47C (0x28 bytes per character, indexed by D_80243530 = LoopSettings.unk_038): two series of 5 words
   (one value per level 0..4). unk_000: char_series0_get, slot_series0_get (value returned); unk_014: char_series1_get,
   slot_series1_get (returned), scale_char_pair and scale_slot_char_pair (x of the product x * k * D_8019FF60[k] >> 12);
   namco_io_pair_hit_check (8017A0BC) reads both series (row[0] and row[5]) against the halfwords +0x48 / +0x4C of the
   Player (bound * sum * dist / 0x1000). What the series mean is not known. */
typedef struct Lane {
    s32 unk_000[5];             /* +0x000: char_series0_get / slot_series0_get; hit_check row[0] against the halfword
                                   +0x48 of the Player */
    s32 unk_014[5];             /* +0x014: char_series1_get / slot_series1_get / scale_char_pair /
                                   scale_slot_char_pair; hit_check row[5] against +0x4C */
} Lane;                         /* 0x28 */
SIZE_CHECK(Lane, 0x28);

/* Scripted view of the fight camera (table D_8002A434, 0x24 bytes per view): cam_pair_keys_build (namco_io/8017A0BC)
   draws four key points from it (the mean of the two fighters + the point rotated by the angles), the angles are used
   by RotMatrixYXZ (SVECTOR s16: read as u16), the points are scaled by D_8030583C[0] / 600 (camera_work[0x29] / 600
   for the last two). Only cam_pair_keys_build reads the table. */
typedef struct CamKeyView {
    u16 rot_a[3];               /* +0x000: matrix angles of points 0 and 1 */
    u16 rot_b[3];               /* +0x006: matrix angles of points 2 and 3 */
    s16 pt0[3];                 /* +0x00C: vector 0, scale D_8030583C[0] / 600, vy * 0x1333 / 4096 if flag */
    s16 pt2[3];                 /* +0x012: vector 2, scale camera_work[0x29] / 600 */
    s16 pt1[3];                 /* +0x018: vector 1, scale D_8030583C[0] / 600, vz * 0x1333 / 4096 if flag */
    s16 pt3[3];                 /* +0x01E: vector 3, scale camera_work[0x29] / 600, vz * 0x1333 / 4096 if flag */
} CamKeyView;                   /* 0x24 */
SIZE_CHECK(CamKeyView, 0x24);

/* Table D_8019FE50 (8 bytes per entry, indexed by Player.table): fighter_move_key_value_get (namco_io/8017A0BC)
   looks in it for the pair whose key equals the requested move number (among count pairs of 4 bytes) and returns its
   value, 1 otherwise. */
typedef struct KeyPair {
    s16 key;                    /* +0x000: compared with arg1 (fighter_move_key_value_get) */
    s16 value;                  /* +0x002: returned by fighter_move_key_value_get */
} KeyPair;                      /* 0x4 */
SIZE_CHECK(KeyPair, 0x4);

typedef struct KeyList {
    s32 count;                  /* +0x000: number of pairs (fighter_move_key_value_get: loop from 0 to count) */
    KeyPair *pairs;             /* +0x004: list of count KeyPair */
} KeyList;                      /* 0x8 */
SIZE_CHECK(KeyList, 0x8);

/* Settings of an effects floor (15 grids of 15 x 15 cells, one block per floor number: D_8001A240[n * 8 + 4]
   returned by ground_cfg_get, global D_8024379C = block of the current floor): ground_build (cells + settings),
   ground_render and fx_quad_column_build (settings), effects_slot_pick (mode at 0xE6 -> D_80243794). The 225 cells
   are indexes (row * 15 + column) into D_80195140 (3 words per cell type). Size: 0xF0; the 15 sheets of data1
   targeted by D_8001A240 are each 0xF0 bytes, followed by the three arrays that D_8001A2B8 targets (largest offset
   read: 0xE8). */
typedef struct GroundCfg {
    u8 cell[225];               /* +0x000: index of the table D_80195140 (ground_build: 15 x 15) */
    u8 cols;                    /* +0x0E1: columns, 1st argument of build_grid_mesh (ground_build, ground_render) */
    u8 rows;                    /* +0x0E2: rows, 2nd argument of build_grid_mesh */
    u8 pad_0E3;
    s16 grid;                   /* +0x0E4: 3rd argument of build_grid_mesh, base of a (fx_quad_column_build): size of
                                   a cell */
    s16 mode;                   /* +0x0E6: D_80243794 (effects_slot_pick: 0, 1, 2 chooses the rendering) */
    s16 height_scale;           /* +0x0E8: ground_tab[i] * height_scale / 128 + 0x80; 0: SetShadeTex(.., 0) */
    u8 pad_0EA[6];              /* +0x0EA: never read */
} GroundCfg;                   /* 0xF0 */
SIZE_CHECK(GroundCfg, 0xF0);

/* Entry of the floor table D_8001A240 (15 entries of 8 bytes): ground_cfg_get returns cfg of entry n. */
typedef struct GroundEntry {
    u32 id;                     /* +0x000: n (0 to 14, equal to the index of the entry) */
    GroundCfg *cfg;             /* +0x004: floor sheet (ground_cfg_get) */
} GroundEntry;                 /* 0x8 */
SIZE_CHECK(GroundEntry, 0x8);

/* Current ordering table (global ot_current = D_80245D80 + buffer * 0x14, PsyQ GsOT, 5 words): length and org (the
   array of tags) are read by the effects units (AddPrim(org + 0xFFC, ..), AddPrims); offset, point and tag are those
   of the SDK (not read by TTT). org is read as a pointer (ending/801600C0), as s32 (effects/8011C204, 8011D454,
   characters/8010D6D8): typed u32 *; the units that add bytes to it convert it to s32. */
typedef struct GsOT {
    u32 length;                 /* +0x000: GsOT.length (SDK, not read) */
    u32 *org;                   /* +0x004: tags of the OT (AddPrim(org + 0xFFC, ..), AddPrims, GsOT_80120B2C.org) */
    u32 offset;                 /* +0x008: (SDK) */
    u32 point;                  /* +0x00C: (SDK) */
    u32 *tag;                   /* +0x010: (SDK) */
} GsOT;                         /* 0x14 */
SIZE_CHECK(GsOT, 0x14);

/* Scene camera record (9 words, 0x24 bytes): stage_camera (u8 [], read as s32 * by the other units) and the buffer D_802F3A30 that camera_point_rotate fills (effects/80123794); copied as a
   block by camera_angle_step and camera_script_step. The pitch indexes sin_table + 0xEF, the yaw + 0x400. */
typedef struct StageCam {
    s32 pitch;                  /* +0x000: rotation around x (4096 = one turn): camera_point_rotate,
                                   camera_script_step (+ 16-bit word of the stream), stage_floor_view_center */
    s32 yaw;                    /* +0x004: rotation around y: camera_point_rotate (atan2 - 0x400),
                                   stage_floor_view_center */
    s32 roll;                   /* +0x008: 0 (camera_point_rotate) */
    u16 unk_00C;                /* +0x00C: stage_floor_view_center (a local of it) */
    u16 unk_00E;                /* +0x00E: same */
    u16 unk_010;                /* +0x010: same */
    u8 pad_012[0x2];
    s32 x;                      /* +0x014: position (camera_point_rotate, stage_floor_view_center) */
    s32 y;                      /* +0x018: height (dx of camera_point_rotate, y of stage_floor_view_center) */
    s32 z;                      /* +0x01C */
    s32 unk_020;                /* +0x020: 9th word, copied with the rest (camera_angle_step: rec.w[8]) */
} StageCam;                     /* 0x24 */
SIZE_CHECK(StageCam, 0x24);

/* "Scatter" effect (D_8030xxxx fx_scatter_slots_maybe: 2 slots of 0x358 bytes): fx_scatter_spawn, fx_scatter_update
   and fx_scatter_clear (effects/80122094). The 6 sprites are FxSprites (same layout: 0x3C), the primitives are
   the 6 POLY_FT4 per buffer (2 x 0xF0). */
typedef struct FxScatterSlot {
    s16 tick;                   /* +0x000: > 0 = alive, counted (fx_scatter_update, fx_scatter_spawn = 1) */
    u16 vram_x;                 /* +0x002: texture x, copied into each sprite started (fx_scatter_update) */
    s32 x;                      /* +0x004: point x << 7 (fx_scatter_spawn) */
    s32 y;                      /* +0x008: fixed at -0x7D00 (fx_scatter_spawn) */
    s32 z;                      /* +0x00C: point z << 7 */
    FxSprite sprites[6];        /* +0x010: fx_scatter_update starts a sprite every other tick; fx_scatter_clear sets
                                   them to 0 */
    POLY_FT4 prims[2][6];       /* +0x178: 6 POLY_FT4 per frame buffer (fx_sprites_update) */
} FxScatterSlot;                /* 0x358 */
SIZE_CHECK(FxScatterSlot, 0x358);

/* Cabinet clock (global D_802FE4F0, 0x10 bytes, system/8012D974): frame_counter_tick advances it every frame
   (0x34BC0 = 216000 frames = one hour at 60 fps, 0x18 hours per turn); frame_clock_draw displays it (frames / 60 /
   60 = minutes, / 60 = hours); frame_clock_init resets it to zero and clears the two halfwords; at hour 6,
   frame_counter_tick samples the register 0x1F083032 (value kept at +0xE, change counter at +0xC). */
typedef struct FrameClock {
    s32 frames;                 /* +0x000: frames since the start of the turn (frame_counter_tick: + 1, - 0x34BC0 *
                                   24 at the turn) */
    s32 hour;                   /* +0x004: hour 0..0x17 (frame_counter_tick: + 1 at each threshold) */
    s32 next_hour_frame;        /* +0x008: next threshold (+ 0x34BC0; 0x34BC0 at the turn) */
    u16 hw_changes_maybe;       /* +0x00C: + 1 when the value of the register 0x1F083032 changes at hour 6; displayed
                                   by frame_clock_draw; 0 by frame_clock_init */
    u16 hw_latch_maybe;         /* +0x00E: last value of the register 0x1F083032 (0 if 0xFFFF); 0 by frame_clock_init */
} FrameClock;                   /* 0x10 */
SIZE_CHECK(FrameClock, 0x10);

/* Block of a TIM file (PlayStation format: 4 bytes of size, VRAM RECT, data at +0xC): tim_vram_load
   (namco_io/8017C9F8) reads the CLUT block (base + 8: h cluts of w colors) then, size bytes further, the image
   block (w, h: rectangle for LoadImage); data at +0xC. */
typedef struct TimBlock {
    u32 size;                   /* +0x000: size of the block in bytes (tim_vram_load: (size >> 2) * 4 skips to the
                                   next block) */
    s16 x;                      /* +0x004: VRAM x (SDK, not read) */
    s16 y;                      /* +0x006: VRAM y (SDK, not read) */
    s16 w;                      /* +0x008: width (image: rect[2] of LoadImage) */
    s16 h;                      /* +0x00A: height (CLUT: number of palettes read as u16; image: rect[3]) */
} TimBlock;                     /* 0xC, data follows */

/* Tables of the coin options (D_802287FC, D_801938BC): coin_options_lines and coin_options_lines_2
   (namco_io/8017C9F8) read there the byte +4 (first setting), +6 (setting compared with D_803A6688[0x2F / 0x2E]) and
   the label (word) of the current setting: values[setting - first]. Size and rest not known. */
typedef struct CoinOpt {
    u8 unk_000[4];
    u8 first;                   /* +0x004: first setting of the table (current setting - first = index into values) */
    u8 unk_005;
    u8 match;                   /* +0x006: compared with the current setting (D_803A6688[0x2E], D_80228802 = this
                                   same byte) */
    u8 pad_007[5];
    s32 values[1];              /* +0x00C: one word per setting (label displayed: coin_options_lines) */
} CoinOpt;

/* VRAM task queue (vram_tasks_maybe, 0x20 records of 0x10 bytes at most; vram_task_tail = end of the queue,
   vram_task_count = count): vram_task_load_add (kind 1: LoadImage), vram_task_add (2: MoveImage),
   vram_task_store_add (3: StoreImage), vram_task_clear_add (4: ClearImage, 0xC bytes), vram_task_load_decode_add (5:
   LoadImage then DecDCToutSync) fill it, vram_task_run (system/8012F5B8, called by the interrupt routine) executes
   it. The kind is the first halfword. */
typedef union VramTask {
    u16 kind;                   /* +0x000: 0 = end, 1..5 (see above) */
    struct {
        u16 kind;               /* +0x000: 1, 3 or 5 */
        u16 pad_002;
        s32 data;               /* +0x004: address of the data (LoadImage / StoreImage) */
        RECT rect;              /* +0x008: rectangle of VRAM */
    } image;                    /* 0x10 */
    struct {
        u16 kind;               /* +0x000: 2 */
        u16 pad_002;
        RECT rect;              /* +0x004: rectangle source */
        u16 x;                  /* +0x00C: MoveImage (x of the destination) */
        u16 y;                  /* +0x00E: MoveImage (destination y) */
    } move;                     /* 0x10 */
    struct {
        u16 kind;               /* +0x000: 4 */
        u16 pad_002;
        RECT rect;              /* +0x004: rectangle to clear (ClearImage, color 0) */
    } clear;                    /* 0xC */
} VramTask;                     /* 0x10 */
SIZE_CHECK(VramTask, 0x10);

/* Position sequencer (D_80304728 and D_80304740, 5 words each: system_sequencer_step, system/8012F5B8): a state
   (0..4), a countdown of 0x3C steps, the position seen (pos_a / pos_b), the mode and the next position (pos + 8, or
   + the switch D_802438D8 / D_802438DC in mode 4). D_8030474C (neighboring symbol) is the mode of the second (+0xC). */
typedef struct SeqState {
    s32 state;                  /* +0x000: 0 = start, 1 -> 2: wait, 3 -> 4: wait, back to 1 (system_sequencer_step) */
    s32 timer;                  /* +0x004: 0x3C then decremented */
    s32 pos;                    /* +0x008: position followed (pos_a / pos_b) */
    s32 mode;                   /* +0x00C: mode (4 = switch D_802438D8 / D_802438DC; arg `mode` for the first, arg6
                                   for the second) */
    s32 next;                   /* +0x010: next position (pos + 8, + switch in mode 4) */
} SeqState;                     /* 0x14 */
SIZE_CHECK(SeqState, 0x14);

/* ---------------------------------------------------------------- menus, attract, endings, texts: selection, H8,
   ending models */

/* Selection table char_select (bss, 0x80 bytes read, all s32): the choices of the two sides (side) and of their
   two fighters (slot of the tag team: 0 or 1), the life of each, the fighter in play (cur) and the resting one
   (other). Many units read it through a local view (Chosen, Sel, Team_*, CharSel, Sel_801682B0); the units
   menus / ending / attract / game_text read it through this type (cast of char_select). */
typedef struct CharSelect {
    s32 chr[2][2];              /* +0x00 character chosen [side][slot] (swap_tag_partner: fighter_character_set arg
                                   1; ending/801600C0 case 52; fighter_condition_update) */
    s32 costume[2][2];          /* +0x10 costume chosen [side][slot] (id_costume = chr + costume * 8:
                                   fighter_condition_update, fighter_character_set) */
    s32 cur[2];                 /* +0x20 slot of the fighter in play, per side (swap_tag_partner: ^= 1;
                                   tag_reload_fighters_step; Sel.slot of fight/800FD268) */
    s32 other[2];               /* +0x28 slot of the resting partner, per side (swap_tag_partner: ^= 1;
                                   Team_80136958.other) */
    s32 life[2][2];             /* +0x30 life of each fighter [side][slot] (swap_tag_partner: <-> Player.life +0x3D0;
                                   tag_partner_regen) */
    s32 life_cap[2][2];         /* +0x40 life cap [side][slot] (swap_tag_partner: <-> Player +0x3D4;
                                   tag_partner_regen: life <= cap) */
    s32 life_max[2][2];         /* +0x50 full life [side][slot] (tag_partner_regen: life += life_max / 6000;
                                   fighter_condition_update: hp_max) */
    s32 tag_value[2][2];        /* +0x60 value of the pair [side][slot]: 0x64 at rest, 0x78 or more: bonus
                                   (swap_tag_partner, apply_pair_rules; fighter_condition_update: x60) */
    s32 flag_70[2];             /* +0x70 flag per side (fighter_condition_update: kind 0x26 and flag70 -> condition
                                   4) */
    s32 rounds[2];              /* +0x78 per side: < 2 while the side is playing (draw_side_select_texts,
                                   notify_side_flags_once, select_screen_view_update) */
} CharSelect;               /* 0x80 */
SIZE_CHECK(CharSelect, 0x80);

/* State record of the selection screen of each player (D_80354018, 4 of 0xE bytes): state machine of
   select_fighter_setup_step (+2), animation of select_screen_step_player_move (frame +0, move +0xC). */
typedef struct SelectSlot {
    s16 frame;                  /* +0x00 frame of the fighter animation (select_screen_step_player_move; reset to 0
                                   by select_slot_move_reset) */
    s16 state;                  /* +0x02 state of select_fighter_setup_step (0 to 5; select_slot_set writes 1) */
    s16 costume;                /* +0x04 costume (select_fighter_setup_step: id_costume = chr + costume * 8;
                                   select_slot_set arg 1) */
    u16 chr;                    /* +0x06 character (select_fighter_setup_step; select_slot_set arg 2) */
    s16 wait;                   /* +0x08 wait counter, 8 at the start (select_anim_wait_tick; select_slot_set) */
    s16 unk_0A;                 /* +0x0A select_slot_set arg 3 */
    s16 move;                   /* +0x0C move of the current pose, 3 = end (select_screen_step_player_move,
                                   select_slot_move_reset) */
} SelectSlot;               /* 0xE */
SIZE_CHECK(SelectSlot, 0xE);

/* Position and frame of a fighter of the selection screen (D_8019E4D4, 0x24 bytes per player): copied into Player by
   select_fighter_setup_step and player_select_cfg_load (x y z +0x0C, rotation +0x18, VRAM rectangle of the face
   +0x1A). */
typedef struct SelectCfg {
    s32 unk_00;                 /* +0x00 -> Player.unk_11F0 (select_fighter_setup_step, player_select_cfg_load) */
    s32 unk_04;                 /* +0x04 -> Player.unk_11F4 */
    s32 unk_08;                 /* +0x08 -> Player.unk_11F8 */
    s32 x;                      /* +0x0C -> Player.x (select_fighter_setup_step) */
    s32 y;                      /* +0x10 -> Player.y */
    s32 z;                      /* +0x14 -> Player.z */
    u16 rot;                    /* +0x18 -> Player.rot, rot2 */
    u16 vram[4];                /* +0x1A -> Player.unk_11E8 .. unk_11EE (VRAM rectangle of the face: x, y, w, h) */
    u16 pad_22;
} SelectCfg;                /* 0x24 */
SIZE_CHECK(SelectCfg, 0x24);

/* H8 record (D_80304700, 2 of 0x14 bytes): the game state sent to the H8 board by the h8_slots_send_* (state, send
   counter, two data bytes, check copy prev); vs_banner_setup, match_banner_setup, h8_slots_pair_state7_set ... write
   there. The first 8 bytes are copied as four words to the address 0x1F083820 + 8 * i. */
typedef struct H8Slot {
    u8 state;                   /* +0x00 state sent (h8_slots_send_*, vs_banner_setup: 6, match_banner_setup: 9) */
    u8 count;                   /* +0x01 number of times sent (H8_SEND: count++) */
    u8 b2;                      /* +0x02 data byte (h8_slots_pair_state7_set: var_a1; h8_slots_round_step) */
    u8 b3;                      /* +0x03 data byte (vs_banner_setup, match_banner_setup, h8_slots_pair_state7_set:
                                   arg0) */
    u8 b4;                      /* +0x04 h8_slots_round_step */
    u8 b5;                      /* +0x05 h8_slots_round_step, h8_slots_send_state16 */
    u16 w3;                     /* +0x06 */
    u8 prev;                    /* +0x08 last state sent (H8_SEND) */
    u8 b9;                      /* +0x09 h8_slot_byte9_set, h8_slots_send_state16 */
    u8 timer;                   /* +0x0A countdown delay (h8_slots_round_step); reset to 0 by vs_banner_setup */
    u8 b_0B;                    /* +0x0B vs_banner_setup (0), h8_slots_round_step (bB) */
    s16 side_id;                /* +0x0C 0 for the first record, 1 for the second (vs_banner_setup,
                                   match_banner_setup, h8_slots_pair_state7_set); read as u8 by h8_slots_round_step
                                   (cC) */
    u8 pad_0E[0x6];
} H8Slot;                   /* 0x14 */
SIZE_CHECK(H8Slot, 0x14);

/* Intro entry of the stage (8 bytes, D_8019E3E4 / D_8019E45C: one per stage, for the characters 0x64 and 0x6B):
   Player.unk_1208 designates it, or NULL when it is empty (a and b negative: set_stage_intro_entry,
   set_accessory_flags). */
typedef struct StageIntro {
    s16 unk_00;                 /* +0x00 negative when the entry is empty (set_stage_intro_entry,
                                   set_accessory_flags) */
    s16 pad_02;
    s32 unk_04;                 /* +0x04 negative when the entry is empty */
} StageIntro;               /* 0x8 */
SIZE_CHECK(StageIntro, 0x8);

/* Entry of the sprite table D_803A5388 (0x14 bytes): source rectangle (u, v, w, h) and plane rectangle
   (pw, ph), three texture page words (one per depth) and the CLUT, filled by tim_load_sprite_entry; read by
   all the drawing routines of the interface (draw_round_win_marks, rank_*_draw, select_portrait_grid_draw ...). */
typedef struct SpriteRec {
    u16 u;                      /* +0x00 (tim_load_sprite_entry: du * 4, 2 or 1 according to the depth) */
    u16 v;                      /* +0x02 */
    u16 w;                      /* +0x04 displayed width */
    u16 h;                      /* +0x06 displayed height */
    u16 pw;                     /* +0x08 width of the plane (ending/801600C0 case 54) */
    u16 ph;                     /* +0x0A height of the plane (tim_load_sprite_entry: h) */
    u16 tpage[3];               /* +0x0C texture page at 4, 8 and 16 bits */
    u16 clut;                   /* +0x12 */
} SpriteRec;                /* 0x14 */
SIZE_CHECK(SpriteRec, 0x14);

/* Sprite packet with its page change (0x18 bytes): a mode word (E1000200 | tpage) followed by a SPRT
   (tag 0x05000000, code 0x64); the interface routines put it in the ordering table ui_ot. */
typedef struct TSprt {
    u32 tag;                    /* +0x00 */
    u32 mode;                   /* +0x04 texture page word (0xE1000200 | tpage) */
    u8 r0;                      /* +0x08 */
    u8 g0;                      /* +0x09 */
    u8 b0;                      /* +0x0A */
    u8 code;                    /* +0x0B 0x64 (free sprite) */
    s16 x0;                     /* +0x0C */
    s16 y0;                     /* +0x0E */
    u8 u0;                      /* +0x10 */
    u8 v0;                      /* +0x11 */
    u16 clut;                   /* +0x12 */
    u16 w;                      /* +0x14 */
    u16 h;                      /* +0x16 */
} TSprt;                    /* 0x18 */
SIZE_CHECK(TSprt, 0x18);

/* Tile rectangle of a scrolling background (0x10 bytes): Player.unk_11FC and unk_1200 each designate one
   (draw_scrolling_tiles: x0 y0 = source corner, x1 y1 = corner in VRAM, w h = size; fighter_scroll_tiles_vram_add). */
typedef struct ExtraTile {
    u16 x0;                     /* +0x00 */
    u16 y0;                     /* +0x02 */
    u16 x1;                     /* +0x04 */
    u16 y1;                     /* +0x06 */
    u8 pad_08[0x4];
    u16 w;                      /* +0x0C */
    u16 h;                      /* +0x0E */
} ExtraTile;                /* 0x10 */
SIZE_CHECK(ExtraTile, 0x10);

/* Header of the model of the current ending scene (D_80243ABC points to D_803530E0, or +0x10 for the second model):
   stage3_model_draw and stage11_ranking_models_draw_maybe send it to vec_project_list (vertices, count) and to
   func_8015E4E0 (arg[0]: first, arg[3]: unk_00). */
typedef struct ModelScene {
    s32 unk_00;                 /* +0x00 arg[3] of func_8015E4E0 (stage3_model_draw,
                                   stage11_ranking_models_draw_maybe) */
    s32 first;                  /* +0x04 arg[0] of func_8015E4E0 */
    s32 verts;                  /* +0x08 vertices projected by vec_project_list (address) */
    s32 vert_count;             /* +0x0C vertex count (4th argument of vec_project_list) */
} ModelScene;               /* 0x10 */
SIZE_CHECK(ModelScene, 0x10);

/* Name entry request (D_802FE330, 0x24 bytes): name_entry_arm fills it (state 1), name_entry_update runs it (state 1
   entry, 2 finished, displayed 60 frames), name_entry_run_pending finishes it at once. entry (+0x0E) is the state
   passed to name_entry: 3 characters and the zero (+0), length entered (+4), button pressed (+6), then copies of
   arg1, arg2 and of the player (+0xA, +0xC, +0xE of the state, name_entry_arm and name_entry_init). */
typedef struct NameEntryCtl {
    u16 state;                  /* +0x00 1 = entry, 2 = finished (name_entry_update), 1 = pending
                                   (name_entry_run_pending) */
    u16 player;                 /* +0x02 player (name_entry_arm arg0; name_entry_update: pad_pressed[player]) */
    u16 arg1;                   /* +0x04 first field of the ranking row (name_entry_arm arg1;
                                   ranking_wins_insert_named arg 2) */
    u16 arg2;                   /* +0x06 second field (name_entry_arm arg2) */
    u16 arg3;                   /* +0x08 score (name_entry_arm arg3; ranking_wins_insert_named arg 1) */
    u16 time;                   /* +0x0A frames since the start (name_entry_update: abandon at 1800) */
    u16 idle;                   /* +0x0C frames without entry (abandon at 600; 60 frames of display at the end) */
    u16 entry[9];               /* +0x0E state of name_entry: [0..1] name, [2] length, [3] button, [5] arg1, [6]
                                   arg2, [7] player */
    s32 arg4;                   /* +0x20 last field of the row (name_entry_arm arg4; ranking_wins_insert_named arg 5) */
} NameEntryCtl;             /* 0x24 */
SIZE_CHECK(NameEntryCtl, 0x24);

/* Block of the game mode D_802FE218 (bss, 0x40 bytes read "game mode"): game_start resets it to zero and prepares it
   (mode 0 played, mode 1 demo), arcade_state_step, fix_costume_clash, match_result_set, player_message_kinds,
   vs_banner_setup, percent_of_base read it. Some units read it as bytes; ContinueBlock / JoinBlock (game_text/80129A24) are local views of it. */
typedef struct GameMode {
    u8 mode;                    /* +0x00 0 = game played, 1 = demo (game_start: st[0] = mode; arcade_state_step,
                                   percent_of_base) */
    u8 unk_01;                  /* +0x01 1 in mode 0, 0 in demo (game_start) */
    u8 unk_02;                  /* +0x02 same; arcade_state_step reads g[2] */
    u8 unk_03;                  /* +0x03 D_8024354A in mode 0 (game_start); vs_banner_setup: H8Slot.b3 = unk_2C + 1;
                                   arcade_state_step */
    u8 unk_04;                  /* +0x04 1 in mode 0 (game_start) */
    u8 unk_05;                  /* +0x05 1 si D_80243520 (game_start) */
    u8 unk_06;                  /* +0x06 game_start */
    u8 unk_07;                  /* +0x07 mode in demo (game_start) */
    u8 unk_08;                  /* +0x08 game_start */
    u8 unk_09;                  /* +0x09 D_802434BC (game_start) */
    u8 unk_0A;                  /* +0x0A game_start: 0; arcade_state_step: g[0xA] = 1 once the sides are set */
    u8 unk_0B;                  /* +0x0B arcade_state_step (continue in progress), player_message_kinds */
    u8 unk_0C;                  /* +0x0C arcade_state_step, player_message_kinds */
    u8 unk_0D;                  /* +0x0D arcade_state_step case 0: 4 */
    u8 unk_0E;                  /* +0x0E arcade_state_step case 0: 1 */
    u8 pad_0F;
    s16 unk_10[2];              /* +0x10 0x110 per side (game_start) */
    s16 unk_14;                 /* +0x14 game_start */
    s16 unk_16;                 /* +0x16 game_start */
    s16 start_flag[2];          /* +0x18 Start pressed per side (player_press_start_flag, arcade_state_step) */
    u8 unk_1C;                  /* +0x1C game_mode_char_set_maybe: 0 */
    u8 unk_1D;                  /* +0x1D game_mode_char_set_maybe: min(arg0, 0x22) */
    u8 pad_1E[0x4];
    u8 players;                 /* +0x22 number of human sides (arcade_state_step: a + b; vs_banner_setup,
                                   percent_of_base) */
    u8 human_mask;              /* +0x23 mask of the human sides (arcade_state_step: a | b << 1; fight_human_mask) */
    u8 human_side;              /* +0x24 side of the only human (arcade_state_step; player_message_kinds: i ==
                                   m[0x24]) */
    u8 unk_25;                  /* +0x25 arcade_state_step */
    u8 unk_26;                  /* +0x26 D_80243588 / D_8024358A according to the mode (fix_costume_clash,
                                   game_start) */
    u8 result;                  /* +0x27 result of the fight: 1, 2 or 3 (tie) (match_result_set; arcade_state_step,
                                   player_message_kinds, human_won_test) */
    u8 winner;                  /* +0x28 winner (match_result_set; arcade_state_step) */
    u8 loser;                   /* +0x29 loser (match_result_set; arcade_state_step: continue_countdown) */
    u8 pad_2A[0x2];
    s32 stage_index;            /* +0x2C row of D_803A61D0 (5 bytes per row: sides and stage), 7 = none
                                   (fix_costume_clash; game_start: 0) */
    s32 unk_30;                 /* +0x30 game_start */
    s32 unk_34;                 /* +0x34 arcade_state_step: = unk_38 */
    s32 unk_38;                 /* +0x38 game_start */
    s32 unk_3C;                 /* +0x3C game_start */
} GameMode;                 /* 0x40: minimum size, last field at +0x3C */
SIZE_CHECK(GameMode, 0x40);

/* A named field of a structure read or written through a raw pointer */
#define AS_RAW(type, lv) (*(type *)(u8 *)&(lv))

/* Primitive of FxObj p for the frame buffer k (what GsGetActiveBuff returned) */
#define FX_PRIM(p, k) (*(&(p)->prims[0] + (k)))

/* Point of a hit given to the effect spawners (fx_spawn_type1_hit, fx_spawn_particles_maybe, fx_spawn_type12_hit,
   fx_spawn_type13_hit: world position, then the direction angles of the hit stored in the pitch and yaw of the
   FxMotion of each effect). */
typedef struct FxHitPoint {
    s32 x;                      /* +0x00 world position of the hit (copied to FxMotion.pos) */
    s32 y;                      /* +0x04 */
    s32 z;                      /* +0x08 */
    u8 pad_0C[0x4];
    s16 dx;                     /* +0x10 direction of the hit: pitch (read as u16 into FxMotion.pitch) */
    s16 dy;                     /* +0x12 direction of the hit: yaw (read as u16 into FxMotion.yaw) */
    s16 dz;                     /* +0x14 power of the hit (passed as the third argument by the caller) */
    u8 pad_16[0x2];
} FxHitPoint;                   /* 0x18 */
SIZE_CHECK(FxHitPoint, 0x18);

/* ---------------------------------------------------------------- AI: candidates, ranges, structures shared by the
   units of src/ai */

/* AI candidate: 0xC bytes, table D_80304F28 of 0xB4 records (ai_collect_candidates_maybe,
   ai_cancel_candidates_collect_maybe fill them; ai_mark_candidates_maybe, ai_pick_candidate_maybe,
   ai_pick_candidate_delayed_maybe, ai_attack_commit_maybe and the tests of
   ai_candidate_move_400000_cancel_clear_test read them). */
typedef struct AiCandidate {
    s16 state;                  /* +0x0 0 free, > 0 kept (ai_collect_candidates_maybe: state = 0;
                                   ai_mark_candidates_maybe: 1; ai_pick_candidate_maybe: state > 0), -1 at init
                                   (ai_init_players_maybe) */
    u8 pad_02[0x2];
    Move *move;                 /* +0x4 targeted move (move_tbl[c->next], ai_collect_candidates_maybe; read by
                                   ai_candidate_hit_test_maybe, ai_candidate_mask_or_attr_test_maybe,
                                   ai_candidate_damage_early_test_maybe...) */
    Cancel *cancel;             /* +0x8 chain that leads to it (ai_collect_candidates_maybe: cand->cancel = c; *(u16
                                   *)cancel = type, 0x8001 tested by ai_candidate_hit_test_maybe) */
} AiCandidate;                  /* 0xC */
SIZE_CHECK(AiCandidate, 0xC);

typedef struct Camera {
    u8 pad_000[0x14];
    s32 x;                      /* +0x014 */
    u8 pad_018[0x4];
    s32 z;                      /* +0x01C */
} Camera;

/* Model record of a part of a fighter (0x38 bytes, indexed by part_model_index_maybe + side; the table is the one
   fighter_part_setup, fighter_part_prims_init and the model loaders read: char_models_load). */
typedef struct ModelPart {
    u8 pad_000[0x10];
    s32 present;                /* +0x010 0 = no model (fighter_part_prims_init returns); fighter_part_setup passes
                                   its address +0x10 on */
    u8 pad_014[0xC];
    u8 *prims;                  /* +0x020 packed primitives of the model (fighter_part_prims_init) */
    s32 ofs_x;                  /* +0x024 fighter_part_setup copies it to bones[joint].local.t[0] */
    s32 ofs_y;                  /* +0x028 bones[joint].local.t[1] */
    s32 ofs_z;                  /* +0x02C bones[joint].local.t[2] */
    s32 parent;                 /* +0x030 index of the part whose joint is the parent bone, < 0 = root (-1: none for
                                   an accessory; fighter_part_setup) */
    u8 pad_034[0x4];
} ModelPart;                /* 0x38 */
SIZE_CHECK(ModelPart, 0x38);

/* Light of the stage (0x18 bytes, tables D_80194164 (entry 0 = back colour of the arena), stage_light_table_1_maybe
   = entry 1, D_801942FC = entry 17 of the debug menu): lights are read by stage_lights_set, stage_lights_apply and
   friends. */
typedef struct StageLight {
    u16 back_color;             /* +0x000 */
    u8 pad_002[0x2];
    s32 unk_004;                /* +0x004 copied to D_802436A8[0] (stage_base_color_set, stage_light_back_color_set,
                                   stage_base_color_get) */
    u8 light_b;                 /* +0x008 */
    u8 light_g;                 /* +0x009 */
    u8 light_r;                 /* +0x00A */
    u8 pad_00B[0x1];
    u16 light_pitch;            /* +0x00C */
    u16 light_yaw;              /* +0x00E */
    s32 unk_010;                /* +0x010 stage_shadow_color_get */
    u16 dir_angle_b;            /* +0x014 */
    u16 dir_angle_a;            /* +0x016 */
} StageLight;               /* 0x18 */
SIZE_CHECK(StageLight, 0x18);

#endif /* TTT_TYPES_H */

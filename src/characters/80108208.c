/* Characters: functions 80108208-8010BC88 of the arcade program. */
#include "common.h"

#ifdef PORT_PS1
typedef struct {
    u8 a[4][PORT_PKT_SLOT_SIZE];
    u8 pad[4 * PORT_SHAD_SLOT_SIZE];
} PkA_80108208;
#else
typedef struct {
    u8 a[4][0xA400];
    u8 pad[0x3880];
} PkA_80108208;
#endif

void char_model_prims_init(s32 n)
{
    s32 i;
    s32 t;

    i = 0;
    if (n != 4) {
        do {
            ((s32 (*)[2])fighter_prim_cursors)[n][i] = (s32)((PkA_80108208 *)char_packets)[i].a[n];
#ifdef PORT_PS1
            t = (s32)((PkA_80108208 *)char_packets)[i].pad;
            ((s32 (*)[2])D_802DDC10)[n][i] = t + n * PORT_SHAD_SLOT_SIZE;
#else
            t = (s32)(D_8026EDA8 + i * 0x2C880); ((s32 (*)[2])D_802DDC10)[n][i] = t + n * 0xE20;
#endif
            i++;
        } while (i < 2);
    } else {
#ifndef PORT_PS1
        do {
            ((s32 (*)[2])fighter_prim_cursors)[n][i] = D_80242E6C + i * 0xA400;
            i++;
        } while (i < 2);
#endif
    }
}

typedef struct {
    u8 pad[0x10];
    u32 w[5];
    u8 pad2[0x14];
} RelocElem;

void fighter_model_relocate(void *a0, s32 a1)
{
    u32 i;
    u32 j;
    u32 v;
    u32 *p;
    u32 *list;
    RelocElem *arr;

    arr = (RelocElem *)a0;
    for (i = 0; i < a1; i++) {
        v = arr[i].w[0];
        p = arr[i].w;
        if (v != 0 && !(v & 0xFF000000))
            arr[i].w[0] = v + (u32)a0;
        v = p[1];
        if (v != 0 && !(v & 0xFF000000))
            p[1] = v + (u32)a0;
        v = p[2];
        if (v != 0 && !(v & 0xFF000000))
            p[2] = v + (u32)a0;
        v = p[3];
        if (v != 0 && !(v & 0xFF000000))
            p[3] = v + (u32)a0;
        v = p[4];
        if (v != 0 && !(v & 0xFF000000))
            p[4] = v + (u32)a0;
        list = (u32 *)p[1];
        if (list != 0) {
            j = 0;
            do {
                v = *list;
                if (v != 0 && !(v & 0xFF000000))
                    *list = v + (u32)a0;
                j++;
                list++;
            } while (j < 0x29);
        }
    }
}

typedef struct PolyFT3W_801083D8 {
    u32 tag;
    u32 rgbc;
    u32 xy0;
    u32 uv0_clut;
    u32 xy1;
    u32 uv1_tpage;
    u32 xy2;
    u32 uv2;
} PolyFT3W_801083D8;

typedef struct PolyFT4W_801083D8 {
    u32 tag;
    u32 rgbc;
    u32 xy0;
    u32 uv0_clut;
    u32 xy1;
    u32 uv1_tpage;
    u32 xy2;
    u32 uv2;
    u32 xy3;
    u32 uv3;
} PolyFT4W_801083D8;

typedef struct PolyGT3W_801083D8 {
    u32 tag;
    u32 rgbc;
    u32 xy0;
    u32 uv0_clut;
    u32 rgb1;
    u32 xy1;
    u32 uv1_tpage;
    u32 rgb2;
    u32 xy2;
    u32 uv2;
} PolyGT3W_801083D8;

typedef struct PolyGT4W_801083D8 {
    u32 tag;
    u32 rgbc;
    u32 xy0;
    u32 uv0_clut;
    u32 rgb1;
    u32 xy1;
    u32 uv1_tpage;
    u32 rgb2;
    u32 xy2;
    u32 uv2;
    u32 rgb3;
    u32 xy3;
    u32 uv3;
} PolyGT4W_801083D8;

extern const u8 part_model_index_maybe_801083D8[] ALIAS("part_model_index_maybe");
extern const u8 D_80010E7C_801083D8[] ALIAS("D_80010E7C");

/* A partner change finds the packets of the fighter ready: only the pointers to its parts are needed. */
#ifdef PORT_PS1
#define PORT_SKIP port_tag_quick
#define PORT_SMALL __attribute__((cold, noinline))      /* not in the fast path any more: for size */
#else
#define PORT_SKIP 0
#define PORT_SMALL
#endif

/* Copies the textured primitives (FT3, FT4, GT3, GT4) of a model part into the player's two primitive buffers;
   colour, texture words (clut/tpage) and uv of each vertex. */
PORT_SMALL void fighter_part_prims_init(u8 *models, FighterPart *slot, s32 part, s32 color, s32 player, s32 side)
{
    Player *pl;
    s32 idx;
    s32 *fld;
    s32 tpage_add;
    s32 clut_add;
    s32 u_add;
    u8 *data;
    s32 *tex;
    u16 *uv;
    s32 n;
    s32 i;
    u32 *cur0;
    u32 *cur1;
    PolyFT3W_801083D8 *ft3a, *ft3b;
    PolyFT4W_801083D8 *ft4a, *ft4b;
    PolyGT3W_801083D8 *gt3a, *gt3b;
    PolyGT4W_801083D8 *gt4a, *gt4b;

    idx = part_model_index_maybe_801083D8[part] + side;
    pl = &players[player];
    tpage_add = pl->unk_11F0;
    clut_add = pl->unk_11F4;
    u_add = pl->unk_11F8;
    if (side == 1) {
        fld = (s32 *)((u8 *)slot + 0xC);
    } else if (side == 2) {
        fld = (s32 *)((u8 *)slot + 0x10);
    } else {
        fld = (s32 *)((u8 *)slot + 0x8);
    }
    *fld = 0;
    if (((ModelPart *)models)[idx].present == 0) {
        return;
    }
    if (side == 0) {
        slot->model[0] = (s32)(models + (idx * 0x38 + 0x10));
    } else {
        if (D_80010E7C_801083D8[part] != 1) {
            *fld = 0;
            return;
        }
        *fld = (s32)(models + (idx * 0x38 + 0x10));
    }
    data = ((ModelPart *)models)[idx].prims;
    cur0 = (u32 *)(fighter_prim_cursors + player * 8);
    cur1 = (u32 *)(fighter_prim_cursors + player * 8 + 4);
    if (side == 0) {
        slot->prims[0] = *cur0;
        slot->prims[1] = *cur1;
    } else if (side == 1) {
        slot->prims[2] = *cur0;
        slot->prims[3] = *cur1;
    } else if (side == 2) {
        slot->prims[4] = *cur0;
        slot->prims[5] = *cur1;
    }
    i = 0;
    tex = (s32 *)(data + 4);
    ft3a = (PolyFT3W_801083D8 *)*cur0;
    ft3b = (PolyFT3W_801083D8 *)*cur1;
    data += *(s32 *)data;
    uv = (u16 *)(data + 2);
    data += *(u16 *)data;
    n = *data++;
    if (PORT_SKIP) {
        data += n * 4;
        ft3a += n;
        ft3b += n;
    } else if (n != 0) {
        do {
            s32 w, j, v, v0, v1;
            w = tex[*data++];
            i++;
            ft3b->rgbc = color | 0x24000000;
            ft3a->rgbc = color | 0x24000000;
            v0 = (w << 16) + uv[*data++] + clut_add;
            ft3b->uv0_clut = v0;
            ft3a->uv0_clut = v0;
            v1 = (w & 0xFFFF0000) + uv[*data++] + tpage_add;
            ft3b->uv1_tpage = v1;
            ft3a->uv1_tpage = v1;
            j = *data++;
            model_prim_total++;
            v = uv[j] + u_add;
            ft3b->uv2 = v;
            ft3a->uv2 = v;
            ft3a++;
            ft3b++;
            model_ft3_count_maybe++;
        } while (i < n);
    }
    ft4a = (PolyFT4W_801083D8 *)ft3a;
    ft4b = (PolyFT4W_801083D8 *)ft3b;
    n = *data++;
    i = 0;
    if (PORT_SKIP) {
        data += n * 5;
        ft4a += n;
        ft4b += n;
    } else if (n != 0) {
        do {
            s32 w, j, v, v0, v1, v2;
            w = tex[*data++];
            i++;
            ft4b->rgbc = color | 0x2C000000;
            ft4a->rgbc = color | 0x2C000000;
            v0 = (w << 16) + uv[*data++] + clut_add;
            ft4b->uv0_clut = v0;
            ft4a->uv0_clut = v0;
            v1 = (w & 0xFFFF0000) + uv[*data++] + tpage_add;
            ft4b->uv1_tpage = v1;
            ft4a->uv1_tpage = v1;
            v2 = uv[*data++] + u_add;
            ft4b->uv2 = v2;
            ft4a->uv2 = v2;
            j = *data++;
            model_prim_total++;
            v = uv[j] + u_add;
            ft4b->uv3 = v;
            ft4a->uv3 = v;
            ft4a++;
            ft4b++;
            model_ft4_count_maybe++;
        } while (i < n);
    }
    gt3a = (PolyGT3W_801083D8 *)ft4a;
    gt3b = (PolyGT3W_801083D8 *)ft4b;
    n = *data++;
    i = 0;
    if (PORT_SKIP) {
        data += n * 4;
        gt3a += n;
        gt3b += n;
    } else if (n != 0) {
        do {
            s32 w, j, v, v0, v1;
            w = tex[*data++];
            i++;
            gt3b->rgbc = color | 0x34000000;
            gt3a->rgbc = color | 0x34000000;
            gt3b->rgb1 = color;
            gt3a->rgb1 = color;
            gt3b->rgb2 = color;
            gt3a->rgb2 = color;
            v0 = (w << 16) + uv[*data++] + clut_add;
            gt3b->uv0_clut = v0;
            gt3a->uv0_clut = v0;
            v1 = (w & 0xFFFF0000) + uv[*data++] + tpage_add;
            gt3b->uv1_tpage = v1;
            gt3a->uv1_tpage = v1;
            j = *data++;
            model_prim_total++;
            v = uv[j] + u_add;
            gt3b->uv2 = v;
            gt3a->uv2 = v;
            gt3a++;
            gt3b++;
            model_gt3_count_maybe++;
        } while (i < n);
    }
    gt4a = (PolyGT4W_801083D8 *)gt3a;
    gt4b = (PolyGT4W_801083D8 *)gt3b;
    n = *data++;
    do {
        i = 0;
    } while (0);
    if (PORT_SKIP) {
        data += n * 5;
        gt4a += n;
        gt4b += n;
    } else if (n != 0) {
        do {
            s32 w, j, v, v0, v1, v2;
            w = tex[*data++];
            i++;
            gt4b->rgbc = color | 0x3C000000;
            gt4a->rgbc = color | 0x3C000000;
            gt4b->rgb1 = color;
            gt4a->rgb1 = color;
            gt4b->rgb2 = color;
            gt4a->rgb2 = color;
            gt4b->rgb3 = color;
            gt4a->rgb3 = color;
            v0 = (w << 16) + uv[*data++] + clut_add;
            gt4b->uv0_clut = v0;
            gt4a->uv0_clut = v0;
            v1 = (w & 0xFFFF0000) + uv[*data++] + tpage_add;
            gt4b->uv1_tpage = v1;
            gt4a->uv1_tpage = v1;
            v2 = uv[*data++] + u_add;
            gt4b->uv2 = v2;
            gt4a->uv2 = v2;
            j = *data++;
            model_prim_total++;
            v = uv[j] + u_add;
            gt4b->uv3 = v;
            gt4a->uv3 = v;
            gt4a++;
            gt4b++;
            (*(u32 *)model_gt4_count_maybe)++;
        } while (i < n);
    }
#ifdef PORT_PS1
    if (!port_vram_combat()) {
        port_srcx((void *)*cur0, gt4a, 0);
        port_srcx((void *)*cur1, gt4b, 0);
    }
#endif
    *cur0 = (u32)gt4a;
    *cur1 = (u32)gt4b;
}

void fighter_prim_cursor_get(s32 n, s32 *a, s32 *b)
{
    u8 *base;
    s32 *e;

    base = fighter_prim_cursors;
    e = (s32 *)(base + n * 8);
    *a = e[0];
    *b = e[1];
}

void fighter_prim_cursor_set(s32 n, s32 a, s32 b)
{
    u8 *base = fighter_prim_cursors;
    s32 *q = (s32 *)(base + n * 8);

    q[0] = a;
    q[1] = b;
}

s32 char_model_ptr_get(s32 a0, s32 a1)
{
    return *(s32 *)((u8 *)D_802DDC10 + a1 * 4 + a0 * 8);
}

void model_prim_counts_clear(void) {
    model_prim_total = 0;
    model_ft3_count_maybe = 0;
    model_ft4_count_maybe = 0;
    model_gt3_count_maybe = 0;
    *model_gt4_count_maybe = 0;
}

s32 model_prim_total_get(void) {
    return model_prim_total;
}

s32 model_prim_counts_get(s32 *arg0, s32 *arg1, s32 *arg2, s32 *arg3) {
    *arg0 = model_ft3_count_maybe;
    *arg1 = model_ft4_count_maybe;
    *arg2 = model_gt3_count_maybe;
    *arg3 = *model_gt4_count_maybe;
    return model_prim_total;
}

extern s32 D_80243678;

void model_count_clear_maybe(void)
{
    D_80243678 = 0;
}

s32 model_count_half_get_maybe(void) {
    return (s32) (D_80243678 + ((u32) D_80243678 >> 0x1F)) >> 1;
}

void offset_table_relocate(s32 a0, u32 a1)
{
    u32 i;
    s32 v;
    s32 *p;

    for (i = 0; i < a1; i++) {
        p = (s32 *)(a0 + (i + 5) * 4);
        v = *p;
        if (v != 0 && !(v & 0xFF000000))
            *p = v + a0;
    }
    v = *(s32 *)(a0 + 8);
    if (v != 0 && !(v & 0xFF000000))
        *(s32 *)(a0 + 8) = v + a0;
}

void SetRotMatrix(void *m);
void mat_rot_zyx(s16, s16, s16, void *);
void func_8010EA9C(void *, void *, s32);

/* Compute a rotation matrix from the 3 angles at ang, load it (SetRotMatrix), then transform in place the point
   blocks of the 0x38-byte entry idx of obj (+0x10 first block, +0x14 list of 17 block pointers when idx >= 0x12,
   +0x18 last block) with func_8010EA9C; a block is { count, count points }. */
void mat_entry_set(u8 *obj, s32 idx, s16 *ang)
{
    s32 rot[8];
    s32 *blk;
    s32 *it;
    s32 *first;
    s32 *p;
    s32 *list;
    s32 k;
    s32 n;

    mat_rot_zyx(ang[0], ang[1], ang[2], rot);
    SetRotMatrix(rot);
    blk = *(s32 **)(((idx * 8 - idx) << 3) + (u32)obj + 0x10);
    first = blk;
    n = *blk;
    blk++;
    func_8010EA9C(blk, blk, n);
    if (idx >= 0x12) {
        k = 0;
        list = *(s32 **)(((idx * 8 - idx) << 3) + (u32)obj + 0x14);
        if (list != 0) {
            it = list;
            for (; k < 0x11; k++) {
                p = (s32 *)it[0];
                if (p != 0 && first != p) {
                    n = *p;
                    p++;
                    func_8010EA9C(p, p, n);
                }
                it++;
            }
        }
    }
    blk = *(s32 **)(((idx * 8 - idx) << 3) + (u32)obj + 0x18);
    n = *blk;
    blk++;
    func_8010EA9C(blk, blk, n);
}

void shadow_prims_init(FighterPart *arg0, u32 arg1, s32 arg2)
{
    s32 i;
    s32 n1;
    s32 n2;
    s32 n;
    u32 prev;
    u32 *v;

    i = 0;
    n1 = arg0->model[1];
    n2 = arg0->model[2];
#ifdef PORT_PS1
    /* Not the other buffer: the GPU may be drawing it (partner change), and the first link written here is null, which
     * sends it astray. port_shadows_due writes it when its turn comes. */
    i = ot_active_buffer;
    port_shadow_due[i ^ 1] |= 1 << arg2;
    if (port_tag_quick) {               /* neither one: port_shadows_due follows in this frame */
        port_shadow_due[i] |= 1 << arg2;
        port_light_due[0] |= 1 << arg2;
        port_light_due[1] |= 1 << arg2;
        return;
    }
    port_shadow_due[i] &= ~(1 << arg2);
#endif
    do {
        v = *(u32 **)(D_802DDC10 + arg2 * 8 + i * 4);
        prev = 0;
        n = n1;
        do {
            *v = prev | 0x04000000;
            v[1] = arg1 | 0x21000000;
            prev = (u32)v & 0xFFFFFF;
            v += 5;
            n--;
        } while (n > 0);
        n = n2;
        do {
            *v = prev | 0x05000000;
            v[1] = arg1 | 0x29000000;
            prev = (u32)v & 0xFFFFFF;
            v += 6;
            n--;
        } while (n > 0);
#ifdef PORT_PS1
        break;
#endif
        i++;
    } while (i < 2);
}

s32 stage_base_color_get(u16);
void fighter_part_prims_init(u8 *, FighterPart *, s32, s32, s32, s32);
s32 fighter_extra_part_flag_test(s16, s32);
void bone_parent_init(s32, void *);
void fighter_extra_part_enable_maybe(s32, Player *, void *);

extern const u8 K94[] ALIAS("part_model_index_maybe");
extern const u8 KAC[] ALIAS("part_joint_index_maybe");
extern const s16 KF4[] ALIAS("D_80010EF4");

void fighter_part_setup(Player *p, s32 arg1, s32 arg2, void *arg3_)
{
    ModelPart *arg3 = arg3_;
    FighterPart *r;
    s32 s0;
    s32 s3;
    s32 s4;
    u8 s7;

    s4 = K94[arg2];
    s7 = D_800294C8[p->charno];
    r = &p->parts[arg2];
    s3 = KAC[arg2];
    r->state = 0;
    if (KF4[arg2] >= 0) {
        fighter_part_prims_init(arg3, r, arg2, stage_base_color_get(stage_id), arg1, 0);
        fighter_part_prims_init(arg3, r, arg2, stage_base_color_get(stage_id), arg1, 1);
        fighter_part_prims_init(arg3, r, arg2, stage_base_color_get(stage_id), arg1, 2);
        r->state = 2;
    }
    if (arg2 >= 0x12) {
        if (!(fighter_extra_part_flag_test(p->charno, arg2) & 0xFF))
            r->state = 0;
    }
    r->joint = &p->bones[s3];
    s0 = arg3[s4].parent;
    if (s0 < 0) {
        if (arg2 >= 0x12 && s0 == -1) {
            r->joint = NULL;
        } else {
            bone_parent_init((s32)((u8 *)p + 0x524), r->joint);
        }
    } else {
        bone_parent_init((s32)p->parts[s0].joint, r->joint);
    }
    p->part_parent_maybe[arg2] = s0;
    p->bones[s3].local.t[0] = arg3[s4].ofs_x;
    p->bones[s3].local.t[1] = arg3[s4].ofs_y;
    p->bones[s3].local.t[2] = arg3[s4].ofs_z;
    if (arg2 >= 0x12) {
        fighter_extra_part_enable_maybe(arg2, p, (u8 *)arg3 + (s4 * 0x38 + 0x10));
    }
    if (*(s16 *)D_8024356A == 5) {
        if (arg2 - 0x12 < 0) {
            if (D_80010EC4[arg2] == 0)
                r->state = 0;
        } else if (!(((s32)s7 >> (arg2 - 0x12)) & 1)) {
            r->joint = NULL;
            r->state = 0;
        }
    }
    if (p->slot == 4 && D_80010EDC[arg2] == 0) {
        r->state = 0;
    }
}

s32 OpenTIM(void *);
void ReadTIM(void *);
void DrawSync(s32);
void LoadImage(void *, void *);
void char_texture_entry_load(s32, void *, s32);
void char_extra_tim_list_load(s32, void *);
void char_face_vram_load(s32, s32, s32);

s32 char_tex_load(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4)
{
    struct {
        u32 mode;
        u16 *crect;
        void *caddr;
        u16 *prect;
        void *paddr;
    } t;
    u32 *p;
    s32 n;
    s32 s2;
    s32 s3;
    s32 s5;
    s32 s6;
    s32 fp;

    fp = 0;
    s5 = -1;
#ifdef PORT_PS1
    p = (u32 *)port_scratch_lo();
#else
    p = ((u32 **)D_802DDC38)[arg0];
#endif
    *p = 0;
    char_texture_entry_load(arg1, p, arg3);
    s6 = arg0 * 0x10;
    switch (arg0) {
    case 0:
        s3 = 0x300;
        s2 = 0x100;
        break;
    case 1:
        s3 = 0x300;
        s2 = 0x180;
        break;
    case 2:
        s3 = 0x200;
        s2 = 0x100;
        break;
    case 3:
        s3 = 0x200;
        s2 = 0x180;
        break;
    case 4:
        /* both branches are the same */
        if (s2) {
            s3 = 0x180;
            s2 = 0x380;
            s6 = 0x80;
            break;
        } else {
            s3 = 0x180;
            s2 = 0x380;
            s6 = 0x80;
            break;
        }
    }
    n = 0;
loop:
    if (*p == 0x10 && OpenTIM(p) != -1) {
        ReadTIM(&t);
        t.crect[0] += 0x200;
        t.crect[1] += s6;
        t.prect[0] += s3;
        t.prect[1] += s2;
        DrawSync(0);
        LoadImage(t.crect, t.caddr);
        p = (u32 *)((u8 *)p + 8);
        LoadImage(t.prect, t.paddr);
        n++;
        p = (u32 *)((u8 *)p + ((*p >> 2) << 2));
        p = (u32 *)((u8 *)p + ((*p >> 2) << 2));
        goto loop;
    }
    if (arg1 == 4)
        s5 = 0;
    else if (arg1 == 5)
        s5 = 1;
    else if (arg1 == 0x4A)
        s5 = 2;
    else if (arg1 == 0x4B)
        s5 = 3;
    if (s5 >= 0 && fp == 0) {
        char_extra_tim_list_load(s5, p);
        fp = 1;
        goto loop;
    }
    char_face_vram_load(arg1, s3, s2);
    return n + arg2;
}

void char_model_prims_init();
s32 char_shadow_model_id_get(Player *);
void char_model_entry_load(s32, s16, void *);
void model_scale_vertices(Player *);
void fighter_model_relocate(void *, s32);
void offset_table_relocate(s32, u32);
void bone_parent_init(s32, void *);
void fighter_part_setup(Player *, s32, s32, void *);
s32 stage_shadow_color_get(u16);
void shadow_prims_init(FighterPart *, u32, s32);
void fighter_face_vram_init(Player *);
void fighter_hands_reset(Player *);
void sword_glow_init_maybe(Player *);
void fighter_quad_strip_f0004_init_maybe(Player *);
void set_character_extra_parts(Player *);
void fighter_scroll_tiles_vram_add(Player *);
void stage11_particles_init(Player *);

void fighter_slot_setup(s32 arg0)
{
    Player *temp_s1;
    void **t;
    void **base;
    s32 i;

#ifdef PORT_PS1
    port_frame_gpu_wait();              /* this writes packets of the fighter */
#endif
    temp_s1 = &players[arg0];
    char_model_prims_init(arg0);
    if (arg0 != 4) {
        base = (void **)D_802DDC50;
        t = base + arg0;
        *t = (u8 *)char_models_b + arg0 * 0x4A0;
        char_model_entry_load(1, char_shadow_model_id_get(temp_s1) & 0xFF, *t);
        if (*(s16 *)D_8024356A == 5) {
            temp_s1->unk_11D4 = NULL;
        } else {
            temp_s1->unk_11D4 = *t;
        }
        model_scale_vertices(temp_s1);
        temp_s1->unk_520 =
            ((((u32 *)((void **)D_802DDC38)[arg0])[1]) << 12) / 100;
    }
    fighter_model_relocate(((void **)D_802DDC38)[arg0], 0x1E);
    if (arg0 != 4 && temp_s1->unk_11D4 != NULL) {
        offset_table_relocate(((s32 *)D_802DDC50)[arg0], 0x12);
    }
    bone_parent_init(0, (u8 *)temp_s1 + 0x524);
    for (i = 0; i < 0x18; i++) {
        fighter_part_setup(temp_s1, arg0, i, ((void **)D_802DDC38)[arg0]);
    }
    if (arg0 != 4 && temp_s1->unk_11D4 != NULL) {
        shadow_prims_init(temp_s1->unk_11D4, stage_shadow_color_get(stage_id), arg0);
    }
    temp_s1->unk_1216 = 0;
    temp_s1->unk_1214 = 0;
    fighter_face_vram_init(temp_s1);
    fighter_hands_reset(temp_s1);
    sword_glow_init_maybe(temp_s1);
    fighter_quad_strip_f0004_init_maybe(temp_s1);
    set_character_extra_parts(temp_s1);
    fighter_scroll_tiles_vram_add(temp_s1);
    stage11_particles_init(temp_s1);
}

void char_model_entry_load(s32 a, s16 b, void *c);
void model_scale(void *, Player *, s16);
s32 char_shadow_model_id_get(Player *p);
void model_scale_vertices(Player *p);
void fighter_model_relocate(void *a, s32 b);
void offset_table_relocate(s32, u32);

void fighter_model_load(s32 arg0, s32 arg1)
{
    void **base;
    void **pa;
    void **pb;
    Player *p;
    s32 k;

    base = (void **)D_802DDC38;
    pa = base + arg0;
    k = arg0 + (arg1 << 1);
#ifdef PORT_PS1
    *pa = (u8 *)char_models + k * PORT_MODEL_SLOT_SIZE;
#else
    *pa = (u8 *)char_models + k * 0x14000;
#endif
    pb = (void **)D_802DDC50 + arg0;
    *pb = (u8 *)char_models_b + k * 0x4A0;
    p = &players[arg0];
    char_model_entry_load(0, p->charno, *pa);
    model_scale(*pa, p, 0x100);
    char_model_entry_load(1, char_shadow_model_id_get(p) & 0xFF, *pb);
    p->unk_11D4 = *pb;
    model_scale_vertices(p);
    p->unk_520 = (FIELD(*pa, u32, 4) << 12) / 100;
    fighter_model_relocate(*pa, 0x1E);
    offset_table_relocate((s32)*pb, 0x12);
}

void char_model_prims_init();
void bone_parent_init(s32, void *);
void fighter_part_setup(Player *, s32, s32, void *);
s32 stage_shadow_color_get(u16);
void shadow_prims_init(FighterPart *, u32, s32);
void stage11_particles_init(Player *);

#ifdef PORT_PS1
/* Partner change. The original copies the packets of the 24 parts again, both buffers, at each change; here it also had
 * to wait for the queued frame (draw_lock_set) and the fight lost a frame each time. During a fight the packet slots 2
 * and 3 are idle: the resting fighter of each side is prepared there, a part per frame, and a change only turns the
 * slots round (port_tag_quick). When the slots have served as scratch, or before the 24 parts are done, the change goes
 * as in the original. */
PORT_SMALL static void packet_slot_set(s32 side, s32 slot)
{
    s32 i;

    for (i = 0; i < 2; i++)
        ((s32 (*)[2])fighter_prim_cursors)[side][i] = (s32)((PkA_80108208 *)char_packets)[i].a[slot];
}

PORT_SMALL static void part_packets(s32 side, s32 model, FighterPart *r, s32 part)
{
    s32 k;

    if (KF4[part] >= 0)
        for (k = 0; k < 3; k++)
            fighter_part_prims_init(char_models + model * PORT_MODEL_SLOT_SIZE, r, part, stage_base_color_get(stage_id),
                                    side, k);
}

/* A part of a resting fighter, called once per frame of a fight. */
PORT_SMALL void port_partner_step(void)
{
    static const s32 tpage[2] = {0x1C0000, 0x180000};   /* as fighter_tex_layout_set in a fight */
    extern s32 partner_cursor[2][2];
    extern s32 D_80354070[];
    s32 side, n, i, keep[5];
    FighterPart part;
    Player *p;

    for (side = 0; side < 2; side++)
        if (port_partner_parts[side] < PORT_PARTS && D_80354070[side] == 0)
            break;
    if (side == 2 || !port_vram_combat())
        return;
    p = &players[side];
    n = side + ((s32 *)char_select)[10 + side] * 2;
    keep[0] = p->unk_11F0;
    keep[1] = p->unk_11F4;
    keep[2] = p->unk_11F8;
    p->unk_11F8 = (n & 1) << 15;
    p->unk_11F0 = tpage[n >> 1] + p->unk_11F8;
    p->unk_11F4 = (n << 26) + 0x200000 + p->unk_11F8;
    for (i = 0; i < 2; i++)
        keep[3 + i] = ((s32 (*)[2])fighter_prim_cursors)[side][i];
    if (port_partner_parts[side] == 0)
        packet_slot_set(side, side + (port_partner_far >> side & 1 ? 0 : 2));
    else
        for (i = 0; i < 2; i++)
            ((s32 (*)[2])fighter_prim_cursors)[side][i] = partner_cursor[side][i];
    part_packets(side, n, &part, port_partner_parts[side]++);
    for (i = 0; i < 2; i++) {
        partner_cursor[side][i] = ((s32 (*)[2])fighter_prim_cursors)[side][i];
        ((s32 (*)[2])fighter_prim_cursors)[side][i] = keep[3 + i];
    }
    p->unk_11F0 = keep[0];
    p->unk_11F4 = keep[1];
    p->unk_11F8 = keep[2];
}

/* The active fighter was in a slot that has served as scratch: back to its own. */
PORT_SMALL static void partner_restore(void)
{
    s32 side, i;

    port_frame_flush();
    DrawSync(0);
    for (side = 0; side < 2; side++)
        if (port_partner_lost >> side & 1) {
            packet_slot_set(side, side);
            for (i = 0; i < PORT_PARTS; i++)
                part_packets(side, side + ((s32 *)char_select)[8 + side] * 2, &players[side].parts[i], i);
            port_partner_parts[side] = 0;
        }
    port_partner_far &= ~port_partner_lost;
    port_partner_lost = 0;
}
#endif

PORT_SMALL void char_models_load(s32 arg0, s32 arg1, s32 arg2)
{
    Player *p;
    s32 t;
    s32 i;

#ifdef PORT_PS1
    if (!port_tag_quick)
        port_frame_gpu_wait();          /* this writes packets of the fighter */
#endif
    p = &players[arg0];
    t = arg0;
    if (arg2 != 0) {
        t = arg0 ^ 1;
    }
#ifdef PORT_PS1
    ((void **)D_802DDC38)[arg0] = char_models + (t + arg1 * 2) * PORT_MODEL_SLOT_SIZE;
#else
    ((void **)D_802DDC38)[arg0] = char_models + (t + arg1 * 2) * 0x14000;
#endif
    p->unk_520 = (((u32 *)((void **)D_802DDC38)[arg0])[1] << 12) / 100;
    ((void **)D_802DDC50)[arg0] = char_models_b + (t + arg1 * 2) * 0x4A0;
    p->unk_11D4 = ((void **)D_802DDC50)[arg0];
    ((void (*)(s32))char_model_prims_init)(arg0);
#ifdef PORT_PS1
    if (port_tag_quick) {
        port_partner_far ^= 1 << arg0;
        packet_slot_set(arg0, arg0 + (port_partner_far >> arg0 & 1) * 2);
    } else if (arg0 < 2) {
        port_partner_far &= ~(1 << arg0);
        port_partner_lost &= ~(1 << arg0);
        port_partner_parts[arg0] = 0;
    }
#endif
    bone_parent_init(0, (u8 *)p + 0x524);
    for (i = 0; i < 0x18; i++) {
        fighter_part_setup(p, arg0, i, ((void **)D_802DDC38)[arg0]);
    }
    shadow_prims_init(p->unk_11D4, stage_shadow_color_get(stage_id), arg0);
    stage11_particles_init(p);
}

void char_texture_entry_load(s32, void *, s32);
s32 OpenTIM(void *);
void ReadTIM(void *);
void DrawSync(s32);
void LoadImage(void *, void *);
void char_extra_tim_list_load(s32, void *);
void char_face_vram_load(s32, s32, s32);

s32 fighter_tex_load(s32 n, s32 charno, s32 base, s32 arg3)
{
    struct {
        u32 mode;
        u16 *crect;
        void *caddr;
        u16 *prect;
        void *paddr;
    } t;
    s32 flag;
    s32 k;
    u8 *p;
    Player *pl;
    s32 cnt;
    s32 px, py, cx, cy;

    k = -1;
#ifdef PORT_PS1
    port_glow_loaded &= ~(1 << n);
    p = port_scratch_lo();
    *(u32 *)p = 0;
#else
    p = char_models + n * 0x14000;
#endif
    flag = 0;
    *(s32 *)((void **)D_802DDC38)[n] = 0;
    pl = &players[n & 1];
    char_texture_entry_load(charno, p, arg3);
    switch (n) {
    case 0:
        px = 0x300;
        py = 0x100;
        cx = 0x200;
        cy = 0;
        break;
    case 1:
        px = 0x300;
        py = 0x180;
        cx = 0x200;
        cy = 0x10;
        break;
    case 2:
        px = 0x200;
#ifdef PORT_PS1
        py = port_vram_combat() ? 0x100 : 0x200;
#else
        py = 0x200;
#endif
        cx = 0x200;
        cy = 0x20;
        break;
    case 3:
        px = 0x200;
#ifdef PORT_PS1
        py = port_vram_combat() ? 0x180 : 0x280;
#else
        py = 0x280;
#endif
        cx = 0x200;
        cy = 0x30;
        break;
    }
    cnt = 0;
    AS(s16, pl->unk_11E8) = px;
    AS(s16, pl->unk_11EA) = py;
    AS(s16, pl->unk_11EC) = cx;
    AS(s16, pl->unk_11EE) = cy;
loop:
    while (*(u32 *)p == 0x10) {
        if (OpenTIM(p) == -1)
            break;
        ReadTIM(&t);
        if (!(t.mode & 8))
            break;
        t.prect[0] += px;
        t.prect[1] += py;
        t.crect[0] += cx;
        t.crect[1] += cy;
        DrawSync(0);
        LoadImage(t.crect, t.caddr);
        p += 8;
        LoadImage(t.prect, t.paddr);
        cnt++;
        p += ((*(u32 *)p) >> 2) << 2;
        p += ((*(u32 *)p) >> 2) << 2;
    }
    if (charno == 4)
        k = 0;
    else if (charno == 5)
        k = 1;
    else if (charno == 0x4A)
        k = 2;
    else if (charno == 0x4B)
        k = 3;
    if (k >= 0 && flag == 0) {
        char_extra_tim_list_load(k, p);
        flag = 1;
        goto loop;
    }
    char_face_vram_load(charno, px, py);
#ifdef PORT_PS1
    if ((u32)(charno - PORT_MODEL_DRB) < 4u && port_vram_combat()) {    /* cloud: palette, then 27 frames */
        s16 r[4];

        p = port_scratch_lo();
        rom_read((u32)p, PORT_GUEST_GAS, 32 + 64 * 128 * 2, 0);
        r[0] = cx + PORT_GAS_CLUT_X;
        r[1] = cy;
        r[2] = 16;
        r[3] = 1;
        LoadImage(r, p);
        r[0] = px + PORT_GAS_X;
        r[1] = py;
        r[2] = 64;
        r[3] = 128;
        LoadImage(r, p + 32);
        DrawSync(0);
        if (charno >= PORT_MODEL_GON)
            gon_face_load(charno - PORT_MODEL_GON, px, py, cx, cy);
    }
#endif
    return cnt + base;
}

void fighter_appearance_setup_maybe(Player *, s32, s32);

void fighter_tex_layout_set(s32 a0, s32 a1, s32 a2)
{
    Player *p;
    Player *q;
    Player *r;
    s32 v;
    s32 w;
    s32 k;

    p = &players[a0];
    if (a2)
        a0 ^= 1;
    switch (a0 + a1 * 2) {
    case 0:
        r = p;
        r->unk_11F0 = 0x1C0000;
        r->unk_11F4 = 0x200000;
        AS(s16, r->unk_11E8) = 0x300;
        AS(s16, r->unk_11EA) = 0x100;
        r->unk_11F8 = 0;
        AS(s16, r->unk_11EC) = 0x200;
        AS(s16, r->unk_11EE) = 0;
        break;
    case 1:
        q = p;
        k = 0x8000;
        q->unk_11F8 = k;
        AS(s16, q->unk_11E8) = 0x300;
        AS(s16, q->unk_11EA) = 0x180;
        AS(s16, q->unk_11EC) = 0x200;
        AS(s16, q->unk_11EE) = 0x10;
        r = q;
        a1 = 0x1C0000;
        a2 = 0x4200000;
        r->unk_11F0 = a1;
        r->unk_11F4 = a2;
        v = r->unk_11F8;
        goto tail;
    case 2:
        r = p;
#ifdef PORT_PS1
        if (port_vram_combat()) {
            r->unk_11F0 = 0x00180000;
            r->unk_11F4 = 0x08200000;
            AS(s16, r->unk_11E8) = 0x200;
            AS(s16, r->unk_11EA) = 0x100;
        } else {
            r->unk_11F0 = 0x08080000;
            r->unk_11F4 = 0x08200000;
            AS(s16, r->unk_11E8) = 0x200;
            AS(s16, r->unk_11EA) = 0x200;
        }
#else
        r->unk_11F0 = 0x08080000;
        r->unk_11F4 = 0x08200000;
        AS(s16, r->unk_11E8) = 0x200;
        AS(s16, r->unk_11EA) = 0x200;
#endif
        AS(s16, r->unk_11EC) = 0x200;
        r->unk_11F8 = 0;
        AS(s16, r->unk_11EE) = 0x20;
        break;
    case 3:
        q = p;
        k = 0x8000;
        q->unk_11F8 = k;
#ifdef PORT_PS1
        AS(s16, q->unk_11EA) = port_vram_combat() ? 0x180 : 0x280;
#else
        AS(s16, q->unk_11EA) = 0x280;
#endif
        AS(s16, q->unk_11EE) = 0x30;
        r = q;
#ifdef PORT_PS1
        a1 = port_vram_combat() ? 0x00180000 : 0x08080000;
#else
        a1 = 0x08080000;
#endif
        a2 = 0x0C200000;
        r->unk_11F0 = a1;
        r->unk_11F4 = a2;
        v = r->unk_11F8;
        w = 0x200;
        AS(s16, r->unk_11E8) = w;
        AS(s16, r->unk_11EC) = w;
        goto tail;
    default:
        return;
    }
    goto call;
tail:
    w = v;
    v += a1;
    w += a2;
    r->unk_11F0 = v;
    r->unk_11F4 = w;
call:
    fighter_appearance_setup_maybe(r, a1, a2);
}

void set_accessory_flags(Player *);
void draw_lock_set(s32);
s32 fighter_tex_load(s32, s32, s32, s32);
void fighter_model_load(s32, s32);
void mokujin_pick_moveset(Player *);
void move_ptrs_fill(Player *);
void fighter_tex_layout_set(s32, s32, s32);
void fighter_scroll_tiles_vram_add(Player *);
void char_models_load(s32, s32, s32);
void fighter_face_vram_init(Player *);

void fighter_load(s32 arg0)
{
    Player *p;

    p = &players[arg0];
    set_accessory_flags(p);
    draw_lock_set(1);
#ifdef PORT_PS1
    if (!port_credits_kept(8 + arg0, p->charno + 1)) {
        cd_pack(CD_PACK_FIGHTERS + p->charno);
        fighter_tex_load(arg0, p->charno, 0, 0x17);
        fighter_model_load(arg0, 0);
    }
#else
    fighter_tex_load(arg0, p->charno, 0, 0x17);
    fighter_model_load(arg0, 0);
#endif
    if (*(s16 *)D_8024356A != 8) {
        mokujin_pick_moveset(p);
        move_ptrs_fill(p);
    }
    fighter_tex_layout_set(arg0, 0, 0);
    if (p->unk_11FC != 0) {
        fighter_scroll_tiles_vram_add(p);
    }
    char_models_load(arg0, 0, 0);
    fighter_face_vram_init(p);
    draw_lock_set(0);
}

void RotMatrix(s16 *rot, void *m);
void ApplyMatrix(void *m, s16 *v, s32 *r);
void stage_dir_angles_get(s32 x, u16 *a, u16 *b);

void shadow_matrix_init(s32 a0)
{
    s16 v[3];
    s32 r[3];
    u8 m[0x20];
    u16 ab[4];
    s32 q1, q2;

    stage_dir_angles_get(a0, &ab[0], &ab[2]);
    v[0] = 0;
    v[1] = -(s16)ab[0];
    v[2] = -(s16)ab[2];
    RotMatrix(v, m);
    v[0] = 0x1000;
    v[1] = 0;
    v[2] = 0;
    ApplyMatrix(m, v, r);
    q1 = (r[0] << 12) / r[1];
    q2 = (r[2] << 12) / r[1];
    shadow_proj_matrix[0] = 0x1000;
    shadow_proj_matrix[2] = 0;
    shadow_proj_matrix[3] = 0;
    shadow_proj_matrix[4] = 0;
    shadow_proj_matrix[5] = 0;
    shadow_proj_matrix[6] = 0;
    shadow_proj_matrix[8] = 0x1000;
    shadow_proj_matrix[1] = -(s16)q1;
    shadow_proj_matrix[7] = -(s16)q2;
}

void MulMatrix0(u8 *, s16 *, u8 *);

void shadow_matrix_update(void)
{
    MATRIX *d;
    MATRIX *s;

    d = (MATRIX *)D_802DDC68;
    s = (MATRIX *)world_matrix;
    *d = *s;
    MulMatrix0(world_matrix, shadow_proj_matrix, D_802DDC88);
    D_802DDC88->t[0] = s->t[0];
    D_802DDC88->t[1] = s->t[1];
    D_802DDC88->t[2] = s->t[2];
}

void draw_lock_set(s32 a);
s32 char_tex_load(s32 a, s32 b, s32 c, s32 d, s32 e);

void select_char_tex_load(s32 arg0)
{
    D_80242EC0 = 0;
    draw_lock_set(1);
    D_80242EC0 = char_tex_load(arg0, players[arg0].charno, 0, 0x17, 0);
    draw_lock_set(0);
}

void func_80109E60(void)
{
}

void char_model_entry_load(s32, s16, void *);
void model_scale(void *, Player *, s16);

void fighter_model_reload(s32 arg0)
{
    Player *p;
    s32 *q;
    u8 *base;

    p = &players[arg0];
    base = D_802DDC38;
    q = (s32 *)(base + arg0 * 4);
    char_model_entry_load(0, p->charno, (void *)*q);
    if (arg0 != 4)
        model_scale((void *)*q, p, -1);
}

void stage_dir_angles_get(s32, u16 *, u16 *);
void RotMatrix(s16 *, void *);
void ApplyMatrix(void *, s16 *, s32 *);

void shadow_proj_matrix_set(s32 a0, s16 n)
{
    s16 v[3];
    s32 t[3];
    u8 mat[0x20];
    s32 ang;
    u16 ang2;

    stage_dir_angles_get(a0, (u16 *)&ang, &ang2);
    ang = n;
    v[0] = 0;
    v[1] = -(s16)(u16)ang;
    v[2] = -(s16)ang2;
    RotMatrix(v, mat);
    v[0] = 0x1000;
    v[1] = 0;
    v[2] = 0;
    ApplyMatrix(mat, v, t);
    shadow_proj_matrix[0] = 0x1000;
    shadow_proj_matrix[2] = 0;
    shadow_proj_matrix[3] = 0;
    shadow_proj_matrix[4] = 0;
    shadow_proj_matrix[5] = 0;
    shadow_proj_matrix[6] = 0;
    shadow_proj_matrix[8] = 0x1000;
    shadow_proj_matrix[1] = -((t[0] << 12) / t[1]);
    shadow_proj_matrix[7] = -((t[2] << 12) / t[1]);
}

void replay_fighter_state_sync();
void anim_decode_count3_scaled_pair(void *, s16 *, s32, Player *);
void anim_decode_count57(s32, u8 *, s32);
void fighter_root_reanchor(Player *);
void fighter_blend_update_select(Player *);
void fighter_blend_update(Player *);
void replay_fighter_state_rec(Player *);
void fighter_root_update(Player *);
void fighter_hand_anim_update(Player *);
void fighter_face_expression_update(Player *);
s32 slot_timer_tick(s16, s32);
void fighter_skeleton_update(Player *);
void fighter_draw(Player *);
s32 tag_entrance_flag_get_maybe(void);
void stage11_particles_draw(Player *);

void fighter_anim_update(Player *p)
{
    replay_fighter_state_sync(p);
    anim_decode_count3_scaled_pair((void *)*(s32 *)((void *)p->pose_move), (s16 *)D_80243694,
                   p->pose_frame - 1, p);
    anim_decode_count57(*(s32 *)((void *)p->move), D_802DDCC8,
                  p->anim_frame - 1);
    p->unk_020 = D_80243694[0];
    p->unk_022 = D_80243694[1];
    p->root_ofs = D_80243694[2];
    fighter_root_reanchor(p);
    if (((s16 *)D_8024356A)[0] == 5) {
        fighter_blend_update_select(p);
    } else if (*(s32 *)replay_step != 0) {
        fighter_blend_update(p);
    }
    replay_fighter_state_rec(p);
    fighter_root_update(p);
    fighter_hand_anim_update(p);
    fighter_face_expression_update(p);
    if (slot_timer_tick(p->slot, 1) == 0) {
        fighter_skeleton_update(p);
        fighter_draw(p);
        if (stage_id == 0xB) {
            if (tag_entrance_flag_get_maybe() == 0) {
                if (D_80243580[0] != 0xA) {
                    stage11_particles_draw(p);
                }
            }
        }
    }
}

void back_color_black_set(void);
void fighter_back_color_set(Player *p, u16 n);
s32 slot_pair_code_get_maybe(s16 n);
void back_color_fade_blue(s16 a, u8 b);
void back_color_fade_magenta(s16 a, u8 b);
void back_color_fade_white(s16 a, u8 b);
void back_color_fade_white_raw(s16 a, u8 b);
void back_color_fade_blue_tab(s16 a, u8 b);
void fighter_anim_update(Player *p);
void hit_light_fade(s32 *p);

void fighter_anim_step(Player *p)
{
    s32 t;

    hit_light_fade(p->cur);
    if ((p->slot == 0 && D_80243A5C != 0) || (p->slot != 0 && D_80243A60 != 0)) {
        back_color_black_set();
    } else {
        fighter_back_color_set(p, stage_id);
    }
    t = slot_pair_code_get_maybe(p->slot);
    if (t != -1) {
        switch (t) {
        case 66:
            back_color_fade_blue(p->anim_frame, p->move->frames);
            break;
        case 67:
            back_color_fade_white(p->anim_frame, p->move->frames);
            break;
        case 110:
            back_color_fade_magenta(p->anim_frame, p->move->frames);
            break;
        case 64:
            back_color_fade_white_raw(p->anim_frame, p->move->frames);
            break;
        case 65:
            back_color_fade_blue_tab(p->anim_frame, p->move->frames);
            break;
        }
    }
    fighter_anim_update(p);
}

void replay_fighter_rot_sync(Player *, s16 *);
void RotMatrix(s16 *rot, void *m);
s16 anim_blend_root_y(Player *p, s32 arg1);
void replay_fighter_pos_sync(Player *, s32, s32, u32);

void fighter_root_update(Player *p)
{
    s16 m[3];
    Bone *s1;
    s32 a1;
    s32 t;
    s32 ang;
    s32 idx;
    s32 r0;
    s32 rv;
    s32 w;
    s16 v;
    s16 v2;

    s1 = (Bone *)((u8 *)p + 0x524);
    m[0] = (s16)((-p->unk_000) >> 4);
    m[1] = (s16)(((s32)(AS(u16, p->rot2) << 16)) >> 20);
    m[2] = (s16)((-(p->unk_004 + 0x8000)) >> 4);

    replay_fighter_rot_sync(p, m);
    if (replay_playing) {
        AS(u16, p->rot2) = (u16)(((u16 *)m)[1] << 4);
    }

    RotMatrix(m, (u8 *)p + 0x528);

    if (p->unk_17A8 != 0 && (t = p->unk_1A44) != 0) {
        p->unk_1A50 = (p->unk_1A4C << 12) / t;
        v2 = anim_blend_root_y(p, D_80243696[0]);
        AS(s16, p->unk_179E) = v2;
        rv = v2;
    } else {
        p->unk_1A50 = 0x1000;
        v = D_80243696[0];
        AS(s16, p->unk_179E) = v;
        rv = v;
    }

    a1 = p->x;
    w = D_80243698[0];
    ang = (p->rot + ((s16 *)D_80243698)[-2]) >> 4;
    s1->local.t[0] = a1;
    s1->local.t[1] = p->y;
    s1->local.t[2] = p->z;

    if (p->root_follow_mode == 0) {
        r0 = w * sin_table[idx = ang & 0xFFF];
        if (r0 < 0)
            r0 += 0xFFF;
        a1 = w * sin_table[idx + 0x400];
        r0 >>= 12;
        s1->local.t[0] -= r0;
        s1->local.t[1] -= rv;
        if (a1 < 0)
            a1 += 0xFFF;
        s1->local.t[2] -= a1 >> 12;
    } else if (p->root_follow_mode == 2) {
        s1->local.t[1] -= rv;
    }

    replay_fighter_pos_sync(p, a1, rv, w);
}

typedef struct Mtx4_8010A504 {
    s32 w[4];
} Mtx4_8010A504;

void func_8010D5B0(void *a, void *b);
void fighter_matrix_scale_ortho(s32 unused, Player *p, void *q, void *r, s32 n);
void fighter_head_aim(Player *pl, Player *ot);
void fighter_joint_sway(Player *p, s32 arg1, void **out);
void CompMatrix(void *a, void *b, void *c);
void CompMatrixLV(void *a, void *b, void *c);
void SetRotMatrix(void *m);
void SetTransMatrix(void *m);
s32 shadow_vertices_project(s32 **parts, s32 work, s32 part);
void accessory_bone_solve(Player *p, s32 joint);
void player5_follow_update_maybe(u8 *src);

extern u8 D_80010F38_8010A504[] ALIAS("D_80010F38");
extern u8 D_80010F44_8010A504[] ALIAS("D_80010F44");

/* Rebuilds the matrices of the character's 24 bones (18 body bones, 6 accessories). */
void fighter_skeleton_update(Player *p)
{
    s16 rot[3];         /* rotation of the bone (x and y negated) */
    s16 *rot_p;
    void *mtx;
    s32 work;
    u16 *rot_src;
    s32 i;
    s32 **parts;
    u8 *local;
    Bone *bone;           /* bone records at p+0xA54, 0x50 bytes: +4 local matrix, +0x24 world matrix, +0x48 parent */
    u8 *saved;
    u8 *world;
    u8 *enabled;        /* bone i is active when *(s32 *)(p + 0x578 + i * 0x34) != 0 */
    u8 *world_acc;
    u8 *enabled_acc;
    u8 *camera;
    u8 *scratch;
    s32 part;
    s32 aux_off;

    i = 0;
    rot_p = rot;
    local = (u8 *)p + 0xA58;
    saved = (u8 *)p;
    /* the second term is always 0 */
    aux_off = 0x17FC + (((u32)local << 8) & 0xFF);
    rot_src = (u16 *)D_802DDCCE;
    *(Mtx4_8010A504 *)&p->root_world = *(Mtx4_8010A504 *)p->root_rot;
    *(Mtx4_8010A504 *)&p->root_world.m[2][2] = *(Mtx4_8010A504 *)&p->root_rot[8];
    do {
        rot[0] = -rot_src[i * 3];
        rot_p[1] = -rot_src[i * 3 + 1];
        rot_p[2] = rot_src[i * 3 + 2];
        if (i != 0 && p->unk_17A8 != 0) {
            func_8010D5B0(rot_p, (void *)0x1F800020);
            fighter_matrix_scale_ortho(i, p, (void *)0x1F800020, (u8 *)p + aux_off, (s32)local);
        } else {
            func_8010D5B0(rot, local);
        }
        *(MATRIX *)(saved + 0x155C) = *(MATRIX *)local;
        saved += 0x20;
        aux_off += 0x20;
        i++;
        local += 0x50;
    } while (i < 18);

    fighter_head_aim(p, &players[1 - p->slot]);
#ifdef PORT_PS1
    if (p->character == PORT_CHAR_GON && port_vram_combat())
        gon_face_update(p, &players[1 - p->slot]);
#endif
    work = 0x1F800200;
    scratch = (u8 *)0x1F800140;
    i = 0;
    parts = (s32 **)((u8 *)p->unk_11D4 + 0x14);
#ifdef PORT_PS1
    (void)rand();
    *(MATRIX *)0x1F800100 = *(MATRIX *)D_802DDC68;
    camera = (u8 *)((0x3C7D0000u & 0xFFFF0000u) + 0xE3030120u);
#else
    *(volatile u16 *)0x1FB80000 = rand();
    *(volatile u32 *)0x1FB00000 = (u32)D_80010F38_8010A504 ^ 0xAAAAAAAA;
    *(volatile u32 *)0x1FB00000 = ((u32)D_80010F44_8010A504 & 0x55005555) | 0x01780000;
    (void)*(volatile u32 *)0x1FB00000;
    *(MATRIX *)0x1F800100 = *(MATRIX *)D_802DDC68;
    camera = (u8 *)((*(volatile u32 *)0x1FB80000 & 0xFFFF0000) + 0xE3030120);
#endif
    *(MATRIX *)camera = *(MATRIX *)D_802DDC88;

    bone = p->bones;
    world = (u8 *)p + 0xA78;
    enabled = (u8 *)p;
    do {
        if (p->unk_1268 & 1) {
            fighter_joint_sway(p, i, &mtx);
        } else {
            mtx = (u8 *)bone + 4;
        }
        if (FIELD(enabled, s32, 0x578) != 0) {
            CompMatrix((u8 *)FIELD(world, void *, 0x24) + 0x24, mtx, scratch);
            *(MATRIX *)world = *(MATRIX *)scratch;
            if (p->unk_11D4 != NULL) {
                part = **parts;
                if (part != 0) {
#ifdef PORT_PS1
                    part_matrices_set(0, camera, scratch);      /* the same product, straight into the GTE */
#else
                    CompMatrixLV(camera, scratch, scratch);
                    SetRotMatrix(scratch);
                    SetTransMatrix(scratch);
#endif
                    work = shadow_vertices_project(parts, work, part);
                }
            }
        }
        enabled += 0x34;
        i++;
        world += 0x50;
        bone++;
        parts++;
    } while (i < 18);

    p->unk_12CD = 0;
    i = 18;
    world_acc = (u8 *)bone + 0x24;
    enabled_acc = (u8 *)p + 0x3A8;
    do {
        if (FIELD(enabled_acc, s32, 0x578) != 0) {
            accessory_bone_solve(p, i);
            if (p->unk_1268 & 1) {
                fighter_joint_sway(p, i, &mtx);
            } else {
                mtx = (u8 *)bone + 4;
            }
            CompMatrix((u8 *)FIELD(world_acc, void *, 0x24) + 0x24, mtx, world_acc);
        }
        enabled_acc += 0x34;
        i++;
        world_acc += 0x50;
        bone++;
    } while (i < 24);
    if (p->unk_3DD != 0) {
        player5_follow_update_maybe((u8 *)p);
    }
}

typedef struct {
    s32 a;
    s32 b;
    s32 c;
    u8 pad[0x44];
} Rec50;

typedef struct {
    u8 pad[0xA8C];
    Rec50 r[24];
} PRec;

void fighter_capsule_update(Player *p)
{
    s32 v;
    s32 k;
    Move *m;
    s32 t;

    k = p->unk_104;
    switch (k) {
    case 0:
        return;
    case 1:
        m = p->move;
        if (m->limbs[1] != 0)
            return;
        t = m->limbs[0];
        if (t == 0x13 && p->character == 0xE)
            t = 6;
        v = t;
        if (v < 0x18) {
            p->capsules[0].p1.x = p->bones[v].world.t[0];
            p->capsules[0].p1.y = p->bones[v].world.t[1];
            p->capsules[0].p1.z = p->bones[v].world.t[2];
        }
        return;
    case 2:
        m = p->move;
        if (m->limbs[1] == 0) {
            t = m->limbs[0];
            if (t == 0x13 && p->character == 0xE)
                t = 6;
            v = t;
            if (v < 0x18) {
                p->capsules[0].p1.x = p->bones[v].world.t[0];
                p->capsules[0].p1.y = p->bones[v].world.t[1];
                p->capsules[0].p1.z = p->bones[v].world.t[2];
            }
            m = p->move;
        }
        if (m->limbs[3] != 0)
            return;
        t = m->limbs[2];
        if (t == 0x13 && p->character == 0xE)
            t = 6;
        v = t;
        if (v < 0x18) {
            p->capsules[1].p1.x = p->bones[v].world.t[0];
            p->capsules[1].p1.y = p->bones[v].world.t[1];
            p->capsules[1].p1.z = p->bones[v].world.t[2];
        }
        return;
    }
}

void ApplyMatrix(void *, s16 *, s32 *);

/* Body points of the fighter q (points_a, points_b) from its bones. */

void fighter_body_points_update(Player *q)
{
    SVECTOR vec[5];
    s32 i;
    s32 k;

    vec[0] = *(SVECTOR *)D_80242EC4;
    vec[1] = *(SVECTOR *)D_80242ECC;
    vec[2] = *(SVECTOR *)D_80242ED4;
    vec[3] = *(SVECTOR *)D_80242EDC;
    vec[4] = *(SVECTOR *)D_80242EE4;

    if (q->table == 4) {
        ApplyMatrix((u8 *)&q->bones[10].world, (s16 *)&vec[0], (s32 *)(u8 *)&q->bones[22].world.t[0]);
        for (i = 0; i < 3; i++)
            q->bones[22].world.t[i] += q->bones[10].world.t[i];
        ApplyMatrix((u8 *)&q->bones[10].world, (s16 *)&vec[1], (s32 *)(u8 *)&q->bones[23].world.t[0]);
        for (i = 0; i < 3; i++)
            q->bones[23].world.t[i] += q->bones[10].world.t[i];
    }
    if (q->table == 0xE) {
        if (q->character == 0x14 || q->character == 0xF) {
            ApplyMatrix((u8 *)&q->bones[2].world, (s16 *)&vec[3], (s32 *)(u8 *)&q->bones[23].world.t[0]);
            for (i = 0; i < 3; i++)
                q->bones[23].world.t[i] += q->bones[2].world.t[i];
        }
    }
    if (q->table == 0x1A) {
        ApplyMatrix((u8 *)&q->bones[6].world, (s16 *)&vec[4], (s32 *)(u8 *)&q->bones[22].world.t[0]);
        for (i = 0; i < 3; i++)
            q->bones[22].world.t[i] += q->bones[6].world.t[i];
    }
    if (q->table == 0x20) {
        ApplyMatrix((u8 *)&q->bones[6].world, (s16 *)&vec[4], (s32 *)(u8 *)&q->bones[22].world.t[0]);
        for (i = 0; i < 3; i++)
            q->bones[22].world.t[i] += q->bones[6].world.t[i];
    }

#ifdef PORT_PS1
    if (q->table == PORT_TABLE_GON) {       /* end of the tail, mouth */
        static const s16 at[2][4] = {{200, 900}, {400, 0, 100}};
        s32 k;

        for (k = 0; k < 2; k++) {
            s32 from = k ? 2 : 11, to = k ? 23 : 21;

            ApplyMatrix((u8 *)&q->bones[from].world, (s16 *)at[k], (s32 *)(u8 *)&q->bones[to].world.t[0]);
            for (i = 0; i < 3; i++)
                q->bones[to].world.t[i] += q->bones[from].world.t[i];
        }
    }
#endif

    for (i = 0; i < 14; i++) {
        q->points_a[i].v.x = q->bones[((s32 *)D_80194BE8)[i]].world.t[0];
        q->points_a[i].v.y = q->bones[((s32 *)D_80194BE8)[i]].world.t[1];
        q->points_a[i].v.z = q->bones[((s32 *)D_80194BE8)[i]].world.t[2];
        if (i == 8)
            q->points_a[i].v.y -= 0x78;
        if (i == 11)
            q->points_a[i].v.y -= 0x3C;
    }
    for (i = 0; i < 8; i++) {
        q->points_b[i].v.x = q->bones[((s32 *)D_80194B40)[i]].world.t[0];
        q->points_b[i].v.y = q->bones[((s32 *)D_80194B40)[i]].world.t[1];
        q->points_b[i].v.z = q->bones[((s32 *)D_80194B40)[i]].world.t[2];
    }

    q->point0.x = q->points_a[0].v.x;
    q->point0.y = q->points_a[0].v.y;
    q->point0.z = q->points_a[0].v.z;

    if (q->unk_104 != 0) {
        if (q->move->limbs[1] == 0) {
            k = q->move->limbs[0];
            if (k == 0x13 && q->character == 0xE)
                k = 6;
            if (k < 0x18) {
                q->capsules[0].p0.x = q->bones[k].world.t[0];
                q->capsules[0].p0.y = q->bones[k].world.t[1];
                q->capsules[0].p0.z = q->bones[k].world.t[2];
            }
        } else {
            k = q->move->limbs[0];
            if (k == 0x13 && q->character == 0xE)
                k = 6;
            if (k < 0x18) {
                q->capsules[0].p0.x = q->bones[k].world.t[0];
                q->capsules[0].p0.y = q->bones[k].world.t[1];
                q->capsules[0].p0.z = q->bones[k].world.t[2];
            }
            k = q->move->limbs[1];
            if (k == 0x13 && q->character == 0xE)
                k = 6;
            if (k < 0x18) {
                q->capsules[0].p1.x = q->bones[k].world.t[0];
                q->capsules[0].p1.y = q->bones[k].world.t[1];
                q->capsules[0].p1.z = q->bones[k].world.t[2];
            }
        }
        if (q->move->limbs[3] == 0) {
            k = q->move->limbs[2];
            if (k == 0x13 && q->character == 0xE)
                k = 6;
            if (k < 0x18) {
                q->capsules[1].p0.x = q->bones[k].world.t[0];
                q->capsules[1].p0.y = q->bones[k].world.t[1];
                q->capsules[1].p0.z = q->bones[k].world.t[2];
            }
        } else {
            k = q->move->limbs[2];
            if (k == 0x13 && q->character == 0xE)
                k = 6;
            if (k < 0x18) {
                q->capsules[1].p0.x = q->bones[k].world.t[0];
                q->capsules[1].p0.y = q->bones[k].world.t[1];
                q->capsules[1].p0.z = q->bones[k].world.t[2];
            }
            k = q->move->limbs[3];
            if (k == 0x13 && q->character == 0xE)
                k = 6;
            if (k < 0x18) {
                q->capsules[1].p1.x = q->bones[k].world.t[0];
                q->capsules[1].p1.y = q->bones[k].world.t[1];
                q->capsules[1].p1.z = q->bones[k].world.t[2];
            }
        }
    }
}

void anim_decode_count3_scaled_pair(void *, s16 *, s32, Player *);

void fighter_root_reanchor(Player *p)
{
    s16 out[3];
    s32 a2;
    s32 ang;
    s32 idx;
    s32 v;

    if (p->reanchor_pending != 0) {
        a2 = (p->pose_frame - p->frame_step) - 1;
        p->reanchor_pending = 0;
        if (a2 < 0)
            a2 = 0;
        anim_decode_count3_scaled_pair((void *)*(s32 *)((s32 *)p->pose_move), out, a2, p);
        ang = (p->rot + out[0]) >> 4;
        v = out[2] * sin_table[idx = ang & 0xFFF];
        if (v < 0)
            v += 0xFFF;
        p->x = p->cur[0] + (v >> 12);
        v = out[2] * sin_table[idx + 0x400];
        if (v < 0)
            v += 0xFFF;
        p->z = p->cur[2] + (v >> 12);
    }
}

void skeleton_rot_entry_get(s32 n, s16 *out)
{
    u16 *p;
    p = (u16 *)(D_802DDCCE + n * 6);
    out[0] = -p[0];
    out[1] = -p[1];
    out[2] = p[2];
}

s32 char_model_ptr_get(s32, s32);
s32 fighter_shadow_fill(s32, s32, s32);
void fighter_part_draw(Player *);
void fighter_quad_strip_f0004_draw_maybe(Player *);
void sword_glow_draw_maybe(Player *);
void draw_facing_icon(Player *);
void draw_scrolling_tiles(Player *);

#ifdef PORT_PS1
/* Shadow chains of the buffer being built that shadow_prims_init left for later. */
static void port_shadows_due(void)
{
    s32 n, other = port_shadow_due[ot_active_buffer ^ 1];

    for (n = 0; n < 4; n++)
        if ((port_shadow_due[ot_active_buffer] >> n & 1) && players[n].unk_11D4 != NULL)
            shadow_prims_init(players[n].unk_11D4, stage_shadow_color_get(stage_id), n);
    port_shadow_due[ot_active_buffer ^ 1] = other;
}
#endif

void fighter_draw(Player *p)
{
    s32 s1;
    s32 m;

#ifdef PORT_PS1
    port_frame_gpu_wait();              /* packets of the fighters: two sets */
    if (port_partner_lost != 0)
        partner_restore();
    if (port_shadow_due[ot_active_buffer] != 0)
        port_shadows_due();
#endif
    m = AS(s32, p->move->flags) & 0x7FFFF;
    if (!(m & 0x10000)) {
        if ((s32)p->unk_11D4 != 0) {
            s1 = FIELD(*(u8 **)((u8 *)ot_current + 4), s32, 0xF84) & 0xFFFFFF;
            s1 = fighter_shadow_fill((s32)p->unk_11D4,
                               char_model_ptr_get(p->slot, ot_active_buffer),
                               s1);
        }
        fighter_part_draw(p);
#ifndef PORT_PS1
        if (p->unk_3DD != 0) {
            fighter_part_draw(&player_5);
        }
#endif
        if ((s32)p->unk_11D4 != 0 && D_802437A4 != 0) {
            FIELD(*(u8 **)((u8 *)ot_current + 4), s32, 0xF84) = s1;
        }
        fighter_quad_strip_f0004_draw_maybe(p);
        sword_glow_draw_maybe(p);
        if (p->unk_1204 != 0) {
            draw_facing_icon(p);
        }
        if (p->unk_11FC != 0) {
            draw_scrolling_tiles(p);
        }
    }
}

void anim_decode_count3_scaled_pair(void *, s16 *, s32, Player *);
void anim_decode_count57(s32, u8 *, s32);
void fighter_root_reanchor(Player *);
void fighter_root_update(Player *);

void fighter_anim_decode(Player *p)
{
    anim_decode_count3_scaled_pair((void *)*(s32 *)((void *)p->pose_move), (s16 *)D_80243694,
                  p->pose_frame - 1, p);
    anim_decode_count57(*(s32 *)((void *)p->move), D_802DDCC8,
                  p->anim_frame - 1);
    p->unk_020 = D_80243694[0];
    p->unk_022 = D_80243694[1];
    p->root_ofs = D_80243694[2];
    fighter_root_reanchor(p);
    fighter_root_update(p);
}

void fighter_pose_decode(void *arg0) {
    anim_decode_count3_scaled_pair(*FIELD(arg0, s32 *, 0xA8), D_80243694, FIELD(arg0, s16, 0xAC) - 1, arg0);
    FIELD(arg0, u16, 0x20) = (u16) FIELD(D_80243694, u16, 0);
    FIELD(arg0, u16, 0x22) = (u16) FIELD(D_80243694, u16, 2);
    FIELD(arg0, u16, 0x24) = (u16) FIELD(D_80243694, u16, 4);
}

void SetRotMatrix(void *m);
void ApplyRotMatrix(void *m, void *v);
void MulMatrix0(u8 *, s16 *, u8 *);
void func_8010D5B0(void *a, void *b);
void mat_rot_compose_apply(void *a, void *b, void *c, void *d);
s32 isqrt_lzcs(s32 v);
s32 angle_to_opponent(s16 a, s16 b);
s32 round_kind_is_4(void);

typedef struct {
    s32 a, b;
} W2;

typedef struct {
    SVECTOR cur;
    SVECTOR tgt;
    u8 on;
    u8 reset;
    u8 cnt;
    u8 pad;
} HeadRec;

void fighter_head_aim(Player *pl, Player *ot)
{
    s32 r[4];
    u8 pad1[0x20];
    s32 c[4];
    SVECTOR d;
    u8 pad2[0x20];
    s32 a78[4];
    SVECTOR ang;
    u8 mat[0x20];
    s32 v[4];
    s32 w[4];
    SVECTOR out;
    HeadRec *s1;
    Move *m;
    s32 s0, s4, t, a, f;
    s16 k;
    s32 lim;
    s32 sn, cs, q;
    s32 n1, n2;
    s32 e;
    s32 bb;
    s16 *tab;
    s32 i2;

    s1 = &((HeadRec *)head_aims_maybe)[pl->slot];
    f = (pl->move->flags >> 22) & 1;
    s0 = 0;
    if (f == 1 && round_kind_is_4() != 0 && pl->unk_1300 != 0) {
        m = pl->move;
        if (m->active_start != 0) {
            t = m->frames - 0x11;
            bb = pl->anim_frame;
            if (t < m->active_end)
                t = m->active_end;
            if (bb < t)
                goto skip;
        }
        s0 = 1;
    }
skip:

    s4 = 0;
    if (s0 != s1->on)
        s4 = s0 != 0;
    s1->on = s0;

    if (s0 == 0)
        return;

    if (head_aim_base_ready_maybe[0] == 0) {
        func_8010D5B0(D_80242EF0, head_aim_base_matrix_maybe);
        head_aim_base_ready_maybe[0] = 1;
    }

    c[0] = ot->bones[1].world.t[0] + (ot->bones[2].world.t[0] - ot->bones[1].world.t[0]) / 2;
    c[1] = ot->bones[1].world.t[1] + (ot->bones[2].world.t[1] - ot->bones[1].world.t[1]) / 2;
    c[2] = ot->bones[1].world.t[2] + (ot->bones[2].world.t[2] - ot->bones[1].world.t[2]) / 2;
    d.vx = c[0] - (s16)pl->bones[2].world.t[0];
    d.vy = c[1] - (s16)pl->bones[2].world.t[1];
    d.vz = c[2] - (s16)pl->bones[2].world.t[2];

    SetRotMatrix((u8 *)pl + 0xAC8);
    mat_rot_compose_apply(D_8001100C, r, &d, a78);

    ang.vx = 0;
    ang.vy = -angle_to_opponent(isqrt_lzcs(a78[1] * a78[1] + a78[2] * a78[2]), (s16)a78[0]);
    ang.vy = (ang.vy < 0x11C8) ? ang.vy : 0x11C7;
    ang.vy = (ang.vy < -0x2AAA) ? -0x2AAA : ang.vy;
    ang.vz = angle_to_opponent((s16)a78[1], (s16)a78[2]);

    k = angle_to_opponent(isqrt_lzcs(r[0] * r[0] + r[2] * r[2]), (s16)r[1]);
    if (k + 0x4000 < 0xAAB)
        lim = 0x38E3;
    else if (k + 0x4000 >= 0x38E3)
        lim = 0x1555;
    else
        lim = 0x38E3 - ((k + 0x3556) * 9102) / 11833;
    ang.vz = (lim >= ang.vz) ? ang.vz : lim;
    ang.vz = (ang.vz < -lim) ? -lim : ang.vz;

    if (s4 != 0)
        goto reset;
    if (a78[1] >= 0) {
        if (a78[1] < 0x190)
            goto n1;
        goto reset;
    }
    if (-a78[1] >= 0x190)
        goto reset;
n1:
    if (a78[2] >= 0) {
        if (a78[2] < 0x12C)
            goto n2;
        goto reset;
    }
    if (-a78[2] >= 0x12C)
        goto reset;
n2:
    if (++s1->cnt >= 0x3C) {
reset:
        s1->cnt = 0;
        *(W2 *)&s1->tgt = *(W2 *)&ang;
    }

    if (s1->reset != 0) {
        *(W2 *)&s1->tgt = *(W2 *)&ang;
        *(W2 *)&s1->cur = *(W2 *)&s1->tgt;
        s1->reset = 0;
    } else if (s4 != 0) {
        SetRotMatrix((u8 *)pl + 0xAF8);
        ApplyRotMatrix(D_80011044, v);
        ApplyRotMatrix(D_80011044 + 8, w);
        out.vx = angle_to_opponent((s16)v[1], (s16)v[2]);
        tab = sin_table;
        q = -out.vx;
        e = (q / 16) & 0xFFF;
        sn = tab[e];
        i2 = e + 0x400;
        cs = tab[i2];
        n1 = (v[1] * cs - v[2] * sn) / 4096;
        n2 = (v[1] * sn + v[2] * cs) / 4096;
        v[1] = n1;
        v[2] = n2;
        n1 = (w[1] * cs - w[2] * sn) / 4096;
        n2 = (w[1] * sn + w[2] * cs) / 4096;
        w[1] = n1;
        w[2] = n2;
        out.vz = angle_to_opponent((s16)v[0], (s16)v[1]) - 0x4000;
        q = -out.vz;
        e = (q / 16) & 0xFFF;
        sn = tab[e];
        i2 = e + 0x400;
        cs = tab[i2];
        n1 = (w[0] * cs - w[1] * sn) / 4096;
        n2 = (w[0] * sn + w[1] * cs) / 4096;
        w[0] = n1;
        w[1] = n2;
        out.vy = angle_to_opponent((s16)w[2], (s16)w[0]) - 0x4000;
        s1->cur.vx = out.vy;
        s1->cur.vy = out.vz;
        s1->cur.vz = out.vx;
        q = 0;
    } else {
        e = s1->tgt.vy - s1->cur.vy;
        e -= e / 2;
        if (e >= 0) {
            if (e >= 0x71D)
                goto c1;
        } else if (-e >= 0x71D) {
c1:
            e = (e == 0) ? 0 : ((e < 0) ? -0x71C : 0x71C);
        }
        s1->cur.vy += e;
        e = s1->tgt.vz - s1->cur.vz;
        e -= e / 2;
        if (e >= 0) {
            if (e >= 0x71D)
                goto c2;
        } else if (-e >= 0x71D) {
c2:
            e = (e == 0) ? 0 : ((e < 0) ? -0x71C : 0x71C);
        }
        s1->cur.vz += e;
        s1->cur.vx = s1->tgt.vx;
    }

    func_8010D5B0(s1, mat);
    MulMatrix0(head_aim_base_matrix_maybe, (s16 *)mat, (u8 *)pl + 0xAF8);
}

#ifdef PORT_PS1
/* The loading scratch (port_scratch_lo/hi, src/port/memory.c) spans the shadow slots of both packet buffers: the
 * texture loads of match_load, the animation preload and the upload of the resident animations overwrite the
 * shadow chains written by char_models_load. Left as they are, the shadows link the ordering table to whatever
 * remains: garbage polygons at the fighters' feet, or a link to address 0 that keeps the GPU looping (the attract
 * demo fight, nothing drawn past the stage). Written again after the last use of the scratch in a match. */
void port_shadows_rebuild(void)
{
    s32 n;

    for (n = 0; n < 2; n++)
        if (players[n].unk_11D4 != NULL)
            shadow_prims_init(players[n].unk_11D4, stage_shadow_color_get(stage_id), n);
}
#endif

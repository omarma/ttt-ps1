/* Arcade program, 80125B74 to 80128000: credit and coin texts, loading of TIM pictures, small utilities, text
   printer. */
#include "common.h"

void snd_play_cue_adjust(s32 slot, s32 cnt, s32 x, s32 pos, s32 a4, s32 a5, s32 adjust);

/* Draws the credit texts at the bottom of the screen: one per player when D_80243832 (a chute per player) is set,
   else a single one with the totals */
void copyright_draw_pair(void)
{
    u32 x;
    u32 y;

    if (D_80243832 != 0) {
        y = D_80243828;
        x = D_80243840;
        snd_play_cue_adjust(0, x, y, 0xA, 0x1C2, 5, 0);
        y = D_8024382A;
        x = D_80243842;
        snd_play_cue_adjust(1, x, y, 0x172, 0x1C2, 5, 0);
    } else {
        y = D_8024382C;
        x = D_80243844[0];
        snd_play_cue_adjust(0, x, y, 0xA, 0x1C2, 5, 0);
    }
}

typedef struct {
    u32 word0;
    u16 half4;
} CueEntry_80125C0C;

extern u16 D_80243828_a_80125C0C[] ALIAS("D_80243828");
extern u16 D_80243840_a_80125C0C[] ALIAS("D_80243840");
extern u16 D_80243528_a_80125C0C[] ALIAS("D_80243528");
u8 *string_copy_end_r_80125C0C(u8 *arg0, u8 *arg1) ALIAS("string_copy_end");
void snd_play_cue_pos(s32 a0, s32 a1, s32 a2, s32 a3);
void text_printf(s32 str, ...);

static inline void cue_play_80125C0C(s32 slot, s32 cnt, s32 x, s32 pos, s32 a4, s32 a5, s32 adjust)
{
    s32 mode;
    s32 idx;
    CueEntry_80125C0C *e;
    u8 *ret;

    if (*(u16 *)((u8 *)D_80243528_a_80125C0C + (slot << 1)) != 0) {
        mode = D_80243830;
    } else {
        mode = D_8024382E;
    }
    idx = 0;
    if (D_80243834[0] == 0) {
        if (cnt != 0) {
            if (cnt >= 10) {
                cnt = 9;
            }
            x = cnt;
            idx = 5;
        } else {
            if (x >= 10) {
                x = 9;
            }
            if (mode < 2) {
                idx = 2;
                if (x < 2) {
                    idx = 1;
                }
            } else {
                idx = 4;
                if (x < 2) {
                    idx = 3;
                }
            }
        }
    }
    e = (CueEntry_80125C0C *)(D_8001E2DC + (idx << 3));
    ret = string_copy_end_r_80125C0C((u8 *)0x1F800000, D_80242FB4);
    string_copy_end_r_80125C0C(ret, (u8 *)e->word0);
    if (adjust != 0) {
        pos -= e->half4;
    }
    text_printf(0x1F800000, pos, a4, a5, x, mode);
}

/* Draws the credit text of a player, blinking, in turn with the "insert coin" / "push start" text of
   snd_play_cue_pos (bit 0x40 of vsync_stamp) */
void snd_play_cue_pos_gated(s32 slot, s32 pos, s32 vol, s32 pan)
{
    s32 pa;
    s32 pb;
    u32 off;

    if (D_802434BE != 0 && D_80243578[0] == 1 && slot == 1) {
        return;
    }
    if ((*(s32 *)vsync_stamp & 0x30) == 0) {
        return;
    }
    if ((*(s32 *)vsync_stamp & 0x40) != 0) {
        off = slot << 1;
        if (D_80243832 != 0) {
            pa = *(u16 *)((u8 *)D_80243828_a_80125C0C + off);
            pb = *(u16 *)((u8 *)D_80243840_a_80125C0C + off);
        } else {
            pa = D_8024382C;
            pb = D_80243844[0];
        }
        cue_play_80125C0C(slot, pb, pa, pos, vol, pan, 1);
    } else {
        snd_play_cue_pos(slot, pos, vol, pan);
    }
}

typedef struct {
    u32 word0;
    u16 half4;
} CueEntry_80125DE4;

u8 *string_copy_end_r_80125DE4(u8 *arg0, u8 *arg1) ALIAS("string_copy_end");
void text_printf_4_80125DE4(s32 a0, s32 a1, s32 a2, s32 a3) ALIAS("text_printf");

/* Draws the blinking title text of the table D_8001E1BC ("insert coin" to "push P1 and/or P2 button"), chosen by the
   coins and credits of both players */
void snd_play_cue_attract(void)
{
    s32 lo;
    s32 hi;
    s32 other;
    s32 range;
    s32 s0;
    CueEntry_80125DE4 *e;
    u8 *ret;

    range = D_8024382E;
    if (D_80243832 != 0) {
        lo = D_80243828 + D_80243840 * range;
        other = D_8024382A + D_80243842 * range;
    } else {
        lo = D_8024382C + D_80243844[0] * range;
        other = lo;
    }
    if ((*(s32 *)vsync_stamp & 0x30) == 0) {
        return;
    }
    if (D_80243834[0] != 0) {
        s0 = 6;
    } else if (D_80243832 != 0) {
        if (lo < other) {
            hi = other;
        } else {
            hi = lo;
            lo = other;
        }
        if (hi < range) {
            s0 = 0;
            if (range >= 2) {
                s0 = 1;
                if (hi > 0) {
                    s0 = 2;
                }
            }
        } else if (lo < range) {
            if (other < range) {
                s0 = 3;
            } else {
                s0 = 4;
            }
        } else {
            s0 = 6;
        }
    } else {
        if (lo < range) {
            s0 = 0;
            if (range >= 2) {
                s0 = 1;
                if (lo > 0) {
                    s0 = 2;
                }
            }
        } else {
            if (lo < range * 2) {
                s0 = 5;
            } else {
                s0 = 6;
            }
        }
    }
    {
        u8 *tbl = D_8001E1BC;
        e = (CueEntry_80125DE4 *)(tbl + s0 * 8);
    }
    ret = string_copy_end_r_80125DE4((u8 *)0x1F800000, D_80242FB4);
    string_copy_end_r_80125DE4(ret, (u8 *)e->word0);
    text_printf_4_80125DE4(0x1F800000, 0x100 - e->half4, 0x14F, 5);
}

s32 credit_port_changed_test(s32 arg0)
{
    s32 var_v1;
    s32 m;

    var_v1 = 3;
    if (D_80243832 != 0) {
        var_v1 = 1 << arg0;
    }
    m = (var_v1 | 0x8000) & 0xFFFF;
    return (D_802434EC & m) != 0;
}

u16 credit_free_play_get(void) {
    return *D_80243834;
}

typedef struct {
    u32 word0;
    u16 half4;
} CueEntry_80125FAC;

extern u16 D_80243528_a_80125FAC[] ALIAS("D_80243528");
u8 *string_copy_end_r_80125FAC(u8 *arg0, u8 *arg1) ALIAS("string_copy_end");
void text_printf(s32 str, ...);

/* Draws the credit text of the table D_8001E2DC (8 bytes per entry: string, half width): free play, credits with or
   without the price, service credits; cnt = service credits, x = coins, pos, a4 = position, a5 = colour; when adjust
   is not 0, pos is the middle of the text */
void snd_play_cue_adjust(s32 slot, s32 cnt, s32 x, s32 pos, s32 a4, s32 a5, s32 adjust)
{
    s32 mode;
    s32 idx;
    CueEntry_80125FAC *e;
    u8 *ret;

    if (*(u16 *)((u8 *)D_80243528_a_80125FAC + (slot << 1)) != 0) {
        mode = D_80243830;
    } else {
        mode = D_8024382E;
    }
    idx = 0;
    if (D_80243834[0] == 0) {
        if (cnt != 0) {
            if (cnt >= 10) {
                cnt = 9;
            }
            x = cnt;
            idx = 5;
        } else {
            if (x >= 10) {
                x = 9;
            }
            if (mode < 2) {
                idx = 2;
                if (x < 2) {
                    idx = 1;
                }
            } else {
                idx = 4;
                if (x < 2) {
                    idx = 3;
                }
            }
        }
    }
    e = (CueEntry_80125FAC *)(D_8001E2DC + (idx << 3));
    ret = string_copy_end_r_80125FAC((u8 *)0x1F800000, D_80242FB4);
    string_copy_end_r_80125FAC(ret, (u8 *)e->word0);
    if (adjust != 0) {
        pos -= e->half4;
    }
    text_printf(0x1F800000, pos, a4, a5, x, mode);
}

typedef struct {
    u32 word0;
    u16 half4;
} CueEntry_801260E0;

extern u16 D_80243828_a_801260E0[] ALIAS("D_80243828");
extern u16 D_80243840_a_801260E0[] ALIAS("D_80243840");
extern u16 D_80243528_a_801260E0[] ALIAS("D_80243528");
u8 *string_copy_end_r_801260E0(u8 *arg0, u8 *arg1) ALIAS("string_copy_end");
void text_printf_4_801260E0(s32 a0, s32 a1, s32 a2, s32 a3) ALIAS("text_printf");

/* Draws the blinking text of a player, table D_8001E288: "insert coin", "insert more coin", "push P1 start" or "push
   P2 start", centred on pos */
void snd_play_cue_pos(s32 slot, s32 pos, s32 vol, s32 pan)
{
    s32 width;
    s32 sum;
    s32 idx;
    u32 off;
    CueEntry_801260E0 *e;
    u8 *ret;

    if ((*(s32 *)vsync_stamp & 0x30) == 0) {
        return;
    }
    off = slot << 1;
    if (*(u16 *)((u8 *)D_80243528_a_801260E0 + off) != 0) {
        width = D_80243830;
    } else {
        width = D_8024382E;
    }
    if (D_80243832 != 0) {
        sum = D_80243828_a_801260E0[slot] + D_80243840_a_801260E0[slot] * width;
    } else {
        sum = D_8024382C + D_80243844[0] * width;
    }
    if (D_80243834[0] != 0 || sum >= width) {
        idx = 3;
        if (slot == 0) {
            idx = 2;
        }
    } else {
        idx = (sum != 0);
    }
    {
        u8 *tbl = D_8001E288;
        e = (CueEntry_801260E0 *)(tbl + idx * 8);
    }
    ret = string_copy_end_r_801260E0((u8 *)0x1F800000, D_80242FB4);
    string_copy_end_r_801260E0(ret, (u8 *)e->word0);
    text_printf_4_801260E0(0x1F800000, pos - e->half4, vol, pan);
}

#ifdef C_EQUIVALENT
/* Does nothing. In the arcade program this routine, written by hand in assembler, starts with `jr $ra`. The code
   after it, which never runs, is a crash dump for debugging: it would install a handler on the exception vector
   80000080 which, for any exception other than an interrupt, a syscall or a break, stores EPC, Cause, SR and the
   registers in D_802F3CD8 (and EPC in D_80243850), then loops in place. */
void func_80126228(void)
{
}
#else
INCLUDE_ASM(func_80126228);
#endif

typedef struct {
    u16 x;
    u16 y;
    s16 w;
    s16 h;
} TimRect_80126488;

typedef struct {
    u32 flags;
    TimRect_80126488 *rect_b;
    u16 *data_b;
    TimRect_80126488 *rect_a;
    u16 *data_a;
} TimUpload_80126488;

s32 LoadImage(void *rect, void *p);
void DrawSync(s32);

/* Sends the two rectangles of an image to VRAM (every other line of the first one is dropped if D_80243858; the
   second gets bit 15 on its non-zero colours, if flags & 8), then waits for the transfers to end */
void tim_upload_rects(void *arg0)
{
    TimUpload_80126488 *img = (TimUpload_80126488 *)arg0;
    TimRect_80126488 *ra;
    u16 *src;
    u16 *dst;
    s32 row;
    s32 col;
    s32 h;
    s32 w;

    ra = img->rect_a;
    if ((ra->x | ra->y) != 0) {
        if (D_80243858 != 0) {
            src = img->data_a;
            dst = img->data_a;
            h = ra->h;
            w = ra->w;
            for (row = 0; row < h; row += 2) {
                for (col = 0; col < w; col++) {
                    *dst++ = *src++;
                }
                src += w;
            }
            h >>= 1;
            img->rect_a->h = h;
        }
        LoadImage(img->rect_a, img->data_a);
    }
    if ((img->flags & 8) != 0) {
        TimRect_80126488 *rb = img->rect_b;
        if ((rb->x | rb->y) != 0) {
            u16 *p = img->data_b;
            for (row = 0; row < img->rect_b->h; row++) {
                for (col = 0; col < img->rect_b->w; col++) {
                    if (*p != 0) {
                        *p |= 0x8000;
                    }
                    p++;
                }
            }
            LoadImage(img->rect_b, img->data_b);
        }
    }
    DrawSync(0);
}

typedef struct {
    u16 x;
    u16 y;
    s16 w;
    s16 h;
} TimRect_801265F8;

typedef struct {
    u32 flags;
    TimRect_801265F8 *rect_b;
    u16 *data_b;
    TimRect_801265F8 *rect_a;
    u16 *data_a;
} TimUpload_801265F8;

/* Same job as tim_upload_rects through vram_task_load_add, without the final wait */
void tim_upload_rects_vram(void *arg0)
{
    TimUpload_801265F8 *img = (TimUpload_801265F8 *)arg0;
    TimRect_801265F8 *ra;
    u16 *src;
    u16 *dst;
    s32 row;
    s32 col;
    s32 h;
    s32 w;

    ra = img->rect_a;
    if ((ra->x | ra->y) != 0) {
        if (D_80243858 != 0) {
            src = img->data_a;
            dst = img->data_a;
            h = ra->h;
            w = ra->w;
            for (row = 0; row < h; row += 2) {
                for (col = 0; col < w; col++) {
                    *dst++ = *src++;
                }
                src += w;
            }
            h >>= 1;
            img->rect_a->h = h;
        }
        vram_task_load_add((u16 *)img->rect_a, (s32)img->data_a);
    }
    if ((img->flags & 8) != 0) {
        TimRect_801265F8 *rb = img->rect_b;
        if ((rb->x | rb->y) != 0) {
            u16 *p = img->data_b;
            for (row = 0; row < img->rect_b->h; row++) {
                for (col = 0; col < img->rect_b->w; col++) {
                    if (*p != 0) {
                        *p |= 0x8000;
                    }
                    p++;
                }
            }
            vram_task_load_add((u16 *)img->rect_b, (s32)img->data_b);
        }
    }
}

s32 ClearOTag(void *, s32);

void ui_ot_buffer_init(s32 arg0)
{
    s32 temp;

#ifdef PORT_PS1
    temp = port_ui_base();
#else
    temp = arg0 * 0x5048 + (u32)D_802F3D78;
#endif
    D_80243550 = temp + 0x48;
    ui_ot = temp;
    D_802434FC = temp + 0x24;
    ClearOTag((void *)temp, 9);
    ClearOTag((void *)D_802434FC, 9);
}

s32 archive_file_count(u32 n);
void draw_lock_set(s32 a0);
void DrawSync(s32);
s32 archive_file_load(u32 dest, u32 archive, s32 idx);
s32 portrait_decode(u8 *src, u8 *dst);
s32 OpenTIM(void *);
void ReadTIM(void *);
void exit(s32);
void tim_upload_rects(void *);
void ui_images_load(void);
void text_glyph_table_init(void);

/* If arg0 is zero, loads each entry of archive 2 (count given by archive_file_count), decodes it, opens the TIM and
   sends it to VRAM, then reloads the menu pictures and the glyph table; all of it inside draw_lock_set */
void tim_load_archive_2_all(s32 arg0)
{
#ifdef PORT_PS1
    u8 *buf = port_scratch_lo();
    u8 tim_local[24];
#else
    u8 buf[0x20498];
#endif
    u8 *dec;
    u8 *tim;
    s32 count;
    s32 i;

    draw_lock_set(1);
    if (arg0 == 0) {
        draw_lock_set(1);
        DrawSync(0);
        D_80243858 = 0U < D_802438AC;
        i = 0;
        count = archive_file_count(2);
        if (count > 0) {
            do {
                archive_file_load((u32)buf, 2, i);
#ifdef PORT_PS1
                dec = port_scratch_hi();
                tim = tim_local;
#else
                dec = buf + 0x10240;
                tim = dec + 0x10240;
#endif
                if (0x10240 < portrait_decode(buf, dec)) {
                    exit(1);
                }
                if (OpenTIM(dec) == -1) {
                    exit(1);
                }
                ReadTIM(tim);
                tim_upload_rects(tim);
                i++;
            } while (i < count);
        }
        draw_lock_set(0);
        ui_images_load();
        text_glyph_table_init();
    }
    draw_lock_set(0);
}

s32 archive_file_load(u32 dest, u32 archive, s32 idx);
s32 portrait_decode(u8 *src, u8 *dst);
s32 OpenTIM(void *);
void ReadTIM(void *);
void tim_upload_rects(void *);
void exit(s32);

/* Loads file arg1 of the archive arg0 into a buffer, decodes it into a second one, opens the TIM and sends it to
   VRAM; D_80243858 = (arg2 != 0) if D_802438AC */
void portrait_load_tim(s32 arg0, s32 arg1, u32 arg2)
{
#ifdef PORT_PS1
    u8 *buf = port_scratch_lo();
    u8 tim_local[24];
#else
    u8 buf[0x20498];
#endif
    u8 *s1;
    u8 *s2;
    s32 flag;
    s32 r;

    flag = 0;
    if (D_802438AC != 0) {
        flag = arg2 != 0;
    }
    D_80243858 = flag;
    if (archive_file_load((u32)buf, arg0, arg1) != 0) {
#ifdef PORT_PS1
        s1 = port_scratch_hi();
        s2 = tim_local;
#else
        s1 = buf + 0x10240;
        s2 = s1 + 0x10240;
#endif
        r = portrait_decode(buf, s1);
        if (0x10240 < r) {
            exit(1);
        }
        if (OpenTIM(s1) == -1) {
            exit(1);
        }
        ReadTIM(s2);
        tim_upload_rects(s2);
    }
}

typedef struct {
    u16 x;
    u16 y;
    s16 w;
    s16 h;
} TimRect_801269F8;

typedef struct {
    u32 flags;
    TimRect_801269F8 *clut_rect;
    u16 *clut_data;
    TimRect_801269F8 *pix_rect;
    u16 *pix_data;
} Tim_801269F8;

s32 portrait_decode(u8 *src, u8 *dst);
s32 OpenTIM(void *);
void ReadTIM(void *);
void exit(s32);
void tim_upload_rects(void *);

/* Loads an archive entry into a buffer, decodes it into a second buffer, opens the TIM, sets the (x, y) positions of
   its two rectangles then sends it to VRAM; D_80243858 = (flag_arg != 0) if D_802438AC */
void tim_load_archive_upload(s32 arg0, s32 arg1, s32 clut_x, s32 clut_y, s32 pix_x, s32 pix_y, u32 flag_arg)
{
#ifdef PORT_PS1
    u8 *buf = port_scratch_lo();
    Tim_801269F8 tim_local;
#else
    u8 buf[0x20498];
#endif
    u8 *dec;
    Tim_801269F8 *tim;
    s32 flag;

    flag = 0;
    if (D_802438AC != 0) {
        flag = flag_arg != 0;
    }
    D_80243858 = flag;
    if (archive_file_load((u32)buf, arg0, arg1) != 0) {
#ifdef PORT_PS1
        dec = port_scratch_hi();
        tim = &tim_local;
#else
        dec = buf + 0x10240;
        tim = (Tim_801269F8 *)(dec + 0x10240);
#endif
        if (0x10240 < portrait_decode(buf, dec)) {
            exit(1);
        }
        if (OpenTIM(dec) == -1) {
            exit(1);
        }
        ReadTIM(tim);
        ((Tim_801269F8 *)(dec + 0x10240))->pix_rect->x = pix_x;
        ((Tim_801269F8 *)(dec + 0x10240))->pix_rect->y = pix_y;
        ((Tim_801269F8 *)(dec + 0x10240))->clut_rect->x = clut_x;
        ((Tim_801269F8 *)(dec + 0x10240))->clut_rect->y = clut_y;
        tim_upload_rects(tim);
    }
}

s32 archive_file_count(u32 n);
void draw_lock_set(s32 a0);
void DrawSync(s32);
s32 archive_file_load(u32 dest, u32 archive, s32 idx);
s32 portrait_decode(u8 *src, u8 *dst);
s32 OpenTIM(void *);
void ReadTIM(void *);
void exit(s32);
void tim_upload_rects(void *);

/* For each entry of an archive (count given by archive_file_count), loads it, decodes it, opens the TIM and sends it
   to VRAM; all of it inside draw_lock_set */
void tim_load_archive_all(s32 arg0, u32 arg1)
{
#ifdef PORT_PS1
    u8 *buf = port_scratch_lo();
    u8 tim_local[24];
#else
    u8 buf[0x20498];
#endif
    u8 *dec;
    u8 *tim;
    s32 count;
    s32 i;
    s32 flag;

    draw_lock_set(1);
    DrawSync(0);
    flag = 0;
    if (D_802438AC != 0) {
        flag = arg1 != 0;
    }
    D_80243858 = flag;
    count = archive_file_count(arg0);
    if (count > 0) {
        i = 0;
        do {
            archive_file_load((u32)buf, arg0, i);
#ifdef PORT_PS1
            dec = port_scratch_hi();
            tim = tim_local;
#else
            dec = buf + 0x10240;
            tim = dec + 0x10240;
#endif
            if (0x10240 < portrait_decode(buf, dec)) {
                exit(1);
            }
            if (OpenTIM(dec) == -1) {
                exit(1);
            }
            ReadTIM(tim);
            tim_upload_rects(tim);
            i++;
        } while (i < count);
    }
    draw_lock_set(0);
}

typedef struct {
    u16 x;
    u16 y;
    s16 w;
    s16 h;
} TimRect_80126C80;

typedef struct {
    u32 flags;
    TimRect_80126C80 *clut_rect;
    u16 *clut_data;
    TimRect_80126C80 *pix_rect;
    u16 *pix_data;
} Tim_80126C80;

s32 archive_file_load_one_80126C80(u8 *dst) ALIAS("archive_file_load");
s32 portrait_decode(u8 *src, u8 *dst);
s32 OpenTIM(void *);
void ReadTIM(void *);
void exit(s32);
void tim_upload_rects_vram(void *);

/* Loads an archive entry (single-argument call) into a local buffer, decodes it to dec, opens the TIM, sets the (x,
   y) positions of its two rectangles then sends it to VRAM through tim_upload_rects_vram; D_80243858 = (flag_arg !=
   0) if D_802438AC */
void tim_load_archive_entry(u8 *dec, s32 arg1, s32 arg2, s32 clut_x, s32 clut_y, s32 pix_x, s32 pix_y, u32 flag_arg)
{
    Tim_80126C80 tim;
#ifdef PORT_PS1
    u8 *buf = port_scratch_lo();
#else
    u8 buf[0x10240];
#endif
    s32 flag;
    Tim_80126C80 *t;

    /* arg1 and arg2 are not used */
    flag = 0;
    if (D_802438AC != 0) {
        flag = flag_arg != 0;
    }
    D_80243858 = flag;
    if (archive_file_load_one_80126C80(buf) != 0) {
        t = &tim;
        if (0x10240 < portrait_decode(buf, dec)) {
            exit(1);
        }
        if (OpenTIM(dec) == -1) {
            exit(1);
        }
        ReadTIM(t);
        tim.pix_rect->x = pix_x;
        tim.pix_rect->y = pix_y;
        tim.clut_rect->x = clut_x;
        tim.clut_rect->y = clut_y;
        tim_upload_rects_vram(t);
    }
}

/* a0 in BCD, 8 digits; 0x99999999 above 100,000,000 */
u32 int_to_bcd(u32 a0)
{
    u32 r;
    u32 *p;
    s32 sh;
    u32 v;
    u32 q;

    if (a0 > 0x5F5E100) {
        r = 0x99999999;
    } else {
        r = 0;
        sh = 0x1C;
        p = (u32 *)pow10_table_maybe;
        if (*p != 0) {
            do {
                v = *p;
                if (a0 >= v) {
                    q = a0 / v;
                    a0 = a0 % v;
                    r |= q << sh;
                }
                p++;
                sh -= 4;
            } while (*p != 0);
        }
        r = r + a0;
    }
    return r;
}

u8 *string_copy_end(u8 *arg0, u8 *arg1)
{
    u8 *dst;
    u8 *src;
    u8 c;

    dst = arg0;
    src = arg1;
    goto test;
body:
    *dst = c;
    dst++;
test:
    c = *src;
    src++;
    if (c != 0) goto body;
    *dst = 0;
    return dst;
}

s32 text_prefix_cmp(u8 *a0, u8 *a1)
{
    u8 c;

    c = *a1;
    if (c != 0) {
        do {
            u8 d = *a0;

            a1++;
            if (d != c) {
                return -1;
            }
            c = *a1;
            a0++;
        } while (c != 0);
    }
    return *a0 != *a1;
}

s32 value_wrap_range(s32 arg0, s32 arg1, s32 arg2)
{
    s32 var_a1;

    var_a1 = arg1;
    if (var_a1 < arg0) {
        var_a1 = arg2;
    } else if (arg2 < var_a1) {
        var_a1 = arg0;
    }
    return var_a1;
}

/* Copies n bytes from src to dst, returns dst + n */
u8 *mem_copy_bytes(u8 *dst, u8 *src, s32 n)
{
    s32 i;

    for (i = 0; i < n; i++) {
        *dst++ = *src++;
    }
    return dst;
}

/* Number of bits set in v */
s32 bit_count(u32 v)
{
    s32 n;

    n = 0;
    while (v != 0) {
        if (v & 1) {
            n++;
        }
        v >>= 1;
    }
    return n;
}

s32 hex_digit_count(u32 n)
{
    s32 c;

    c = 0;
    if (n != 0) {
        do {
            n = n >> 4;
            c++;
        } while (n != 0);
    }
    return c;
}

u32 ratio_permille_get(u32 a0, u32 a1)
{
    u32 v;

    if (a1 < a0) {
        return 0x3E8;
    }
    v = 0x3FFFFF;
top:
    if (v < a1) {
        a1 = a1 >> 1;
        a0 = a0 >> 1;
        goto top;
    }
    if (a1 == 0) {
        return 0;
    }
    return (a0 * 0x3E8) / a1;
}

/* Insertion sort of count records of two words (w0, w1) by w1 (unsigned), descending when mode == 0 and ascending
   otherwise; returns 1 if there are fewer than 2 records, else 0 */
s32 sort_records_w1(s32 *base, s32 count, s32 mode)
{
    s32 *w0_lo;                 /* word 0 of the lower record */
    s32 *w1_lo;                 /* word 1 of the lower record */
    s32 *w0_hi;                 /* word 0 of the next record */
    s32 *w1_hi;                 /* word 1 of the next record */
    s32 *rec;
    s32 n;
    s32 i;
    s32 cond;
    s32 tmp[2];                 /* swap buffer */
    s32 ret;

    ret = count < 2;
    if (ret) {
        return 1;
    }
    rec = base;
    n = count - 1;
    i = 0;
    if (n > 0) {
        do {
            w0_lo = rec;
            w0_hi = rec + 2;
            w1_hi = rec + 3;
            w1_lo = rec + 1;
            for (;;) {
                if (mode == 0) {
                    cond = (u32)*w1_lo < (u32)*w1_hi;
                } else {
                    cond = (u32)*w1_lo > (u32)*w1_hi;
                }
                if (cond == 0) {
                    break;
                }
                tmp[1] = *w1_lo;
                tmp[0] = *w0_lo;
                *w1_lo = *w1_hi;
                w1_lo -= 2;
                *w0_lo = *w0_hi;
                w0_lo -= 2;
                *w1_hi = tmp[1];
                *w0_hi = tmp[0];
                w0_hi -= 2;
                w1_hi -= 2;
                if (w0_hi == base) {
                    break;
                }
            }
            i += 1;
            rec += 2;
            ret = i < n;
        } while (ret);
    }
    return ret;
}

/* Linear congruential step: the seed word rand_seed_maybe is replaced by seed * 5 + 1 */
s32 game_rand(void)
{
    return ((s32 *)&rand_seed_maybe)[0] = ((s32 *)&rand_seed_maybe)[0] * 5 + 1;
}

typedef struct TextSprite_801270A8 {
    u32 tag;                    /* +0x00 link (24 bits) and length 4 */
    u32 rgbc;                   /* +0x04 r, g, b and code (0x65) */
    s32 xy;                     /* +0x08 x0, y0 */
    u32 uvclut;                 /* +0x0C u0, v0, clut */
    s32 wh;                     /* +0x10 w, h */
} TextSprite_801270A8;

typedef struct PrintFont_801270A8 {
    u16 *uv;                    /* +0x00 u0 v0 of each character code */
    s32 pad_4;
    s16 dx;                     /* +0x08 advance */
    s16 dy;                     /* +0x0A line height */
    s16 w;                      /* +0x0C glyph size (SPRT w, h) */
    s16 h;                      /* +0x0E */
    u16 tpage;                  /* +0x10 texture page */
    u8 clut;                    /* +0x12 first palette of the font */
    u8 pad_13;
} PrintFont_801270A8;

typedef struct PrintCursor_801270A8 {
    u16 *uv;                    /* +0x00 PrintFont.uv */
    s16 x;                      /* +0x04 pen position (read as one word: SPRT x0, y0) */
    s16 y;                      /* +0x06 */
    s16 w;                      /* +0x08 glyph size (read as one word: SPRT w, h) */
    s16 h;                      /* +0x0A */
    u32 clut;                   /* +0x0C clut id << 16 (palette + font clut) */
    u16 tpage;                  /* +0x10 */
    u8 palette;                 /* +0x12 "%c" */
    u8 font_clut;               /* +0x13 PrintFont.clut */
    s16 dx;                     /* +0x14 advance */
    s16 dy;                     /* +0x16 line height */
    s16 x0;                     /* +0x18 start of the line */
    s16 y0;                     /* +0x1A */
} PrintCursor_801270A8;

u8 *prim_drawmode_link(u32 *ot, u32 *prim, s32 tp);
void exit(s32);
u32 int_to_bcd(u32 a0);
s32 hex_digit_count(u32 n);

/* Draw a printf-like text string as sprites into the ordering table (%d %D %x %b %s %C %c %f %p %H %V %h %v %0
   widths) */
void text_printf(s32 str, ...)
{
    PrintCursor_801270A8 *tc;
    TextSprite_801270A8 *prim;
    PrintFont_801270A8 *font;
    u32 *ot;
    u8 *ap;
    u8 *sp;
    u8 ch;
    s32 zero;
    s32 state;
    s32 width;
    s32 neg;
    s32 val;
    s32 n;
    s32 pos;
    s32 len;
    s32 i;

    tc = (PrintCursor_801270A8 *)0x1F800380;
    ap = (u8 *)&str + 4;
    prim = (TextSprite_801270A8 *)D_80243550;
    state = 0;
    tc->palette = D_80243868[0];
    ot = (u32 *)ui_ot + 7;
    tc->x0 = print_x0_maybe[0];
    tc->y0 = print_x0_maybe[1];
    tc->x = print_x_maybe[0];
    tc->y = print_x_maybe[1];
    tc->uv = ((PrintFont_801270A8 *)print_fonts)->uv;
    tc->dx = ((PrintFont_801270A8 *)print_fonts)->dx;
    tc->dy = ((PrintFont_801270A8 *)print_fonts)->dy;
    tc->w = ((PrintFont_801270A8 *)print_fonts)->w;
    tc->h = ((PrintFont_801270A8 *)print_fonts)->h;
    tc->tpage = ((PrintFont_801270A8 *)print_fonts)->tpage;
    tc->font_clut = ((PrintFont_801270A8 *)print_fonts)->clut;
    {
        s32 p = tc->palette;
        tc->palette = p;
        tc->clut = (((p + 0xF1) << 6) | 0x30) << 16;
    }
    while ((ch = *(u8 *)str++) != 0) {
        switch (ch) {
        case '\n':
            tc->x = tc->x0;
            tc->y = tc->y0 += tc->dy;
            continue;
        case ' ':
            tc->x += tc->dx;
            continue;
        case '%':
            if (state != 1) {
                width = 0;
                state = 1;
                zero = 0;
                continue;
            }
            state = 0;
        }
        switch (state) {
        case 1:
            state = 0;
            switch (ch) {
            case '0':
                zero = 1;
                state = 1;
                continue;
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
                width = ch - '0';
                state = 1;
                continue;
            case 'D':
                ap += 4;
                n = ((s32 *)ap)[-1];
                neg = 0;
                goto bcd;
            case 'd':
                ap += 4;
                n = ((s32 *)ap)[-1];
                neg = 0;
                if (n < 0) {
                    n = -n;
                    neg = 1;
                }
            bcd:
                val = int_to_bcd(n);
                len = hex_digit_count(val);
                goto number;
            case 'b':
            case 'x':
                ap += 4;
                val = ((s32 *)ap)[-1];
                neg = 0;
                len = hex_digit_count(val);
            number:
                if (len == 0) {
                    len = 1;
                }
                if (width == 0) {
                    width = len;
                } else {
                    if (neg) {
                        width--;
                    }
                    if (width < len || zero) {
                        len = width;
                    }
                }
                if (len < width) {
                    if (ch != 'b') {
                        tc->x += (width - len) * tc->dx;
                    } else {
                        tc->x += ((width - len) << 2) * tc->dx;
                    }
                }
                if (neg) {
                    s32 xy;
                    xy = *(s32 *)&tc->x;
                    prim->rgbc = 0x65000000;
                    prim->xy = xy;
                    tc->x = tc->dx + xy;
                    prim->wh = *(s32 *)&tc->w;
                    prim->uvclut = tc->uv['-'] | tc->clut;
                    prim->tag = (*ot & 0xFFFFFF) | 0x04000000;
                    *ot = ((u32)prim & 0xFFFFFF) | (*ot & 0xFF000000);
                    prim++;
                }
                if (ch != 'b') {
                    for (i = (len - 1) * 4; i >= 0; i -= 4) {
                        s32 xy;
                        s32 c;
                        s32 wh;
                        xy = *(s32 *)&tc->x;
                        wh = *(s32 *)&tc->w;
                        prim->rgbc = 0x65000000;
                        prim->xy = xy;
                        tc->x = tc->dx + xy;
                        c = ((char *)str_hex_digits_maybe)[(val >> i) & 0xF];
                        prim->wh = wh;
                        prim->uvclut = tc->uv[c] | tc->clut;
                        prim->tag = (*ot & 0xFFFFFF) | 0x04000000;
                        *ot = ((u32)prim & 0xFFFFFF) | (*ot & 0xFF000000);
                        prim++;
                    }
                } else {
                    for (i = len * 4 - 1; i >= 0; i--) {
                        s32 xy;
                        s32 c;
                        s32 wh;
                        xy = *(s32 *)&tc->x;
                        wh = *(s32 *)&tc->w;
                        prim->rgbc = 0x65000000;
                        prim->xy = xy;
                        tc->x = tc->dx + xy;
                        c = ((char *)str_hex_digits_maybe)[(val >> i) & 1];
                        prim->wh = wh;
                        prim->uvclut = tc->uv[c] | tc->clut;
                        prim->tag = (*ot & 0xFFFFFF) | 0x04000000;
                        *ot = ((u32)prim & 0xFFFFFF) | (*ot & 0xFF000000);
                        prim++;
                    }
                }
                continue;
            case 's':
                ap += 4;
                sp = ((u8 **)ap)[-1];
                while ((ch = *sp++) != 0) {
                    if (ch == ' ') {
                        tc->x += tc->dx;
                    } else {
                        s32 xy;
                        s32 wh;
                        xy = *(s32 *)&tc->x;
                        prim->rgbc = 0x65000000;
                        prim->xy = xy;
                        tc->x = tc->dx + xy;
                        prim->wh = *(s32 *)&tc->w;
                        prim->uvclut = tc->uv[ch] | tc->clut;
                        prim->tag = (*ot & 0xFFFFFF) | 0x04000000;
                        *ot = ((u32)prim & 0xFFFFFF) | (*ot & 0xFF000000);
                        prim++;
                    }
                }
                continue;
            case 'H':
                ap += 4;
                pos = ((s32 *)ap)[-1];
                tc->x = pos;
                tc->x0 = pos;
                continue;
            case 'V':
                ap += 4;
                pos = ((s32 *)ap)[-1] >> D_802438AC;
                tc->y = pos;
                tc->y0 = pos;
                continue;
            case 'h':
                ap += 4;
                pos = ((s32 *)ap)[-1] * tc->dx;
                tc->x = pos;
                tc->x0 = pos;
                continue;
            case 'v':
                ap += 4;
                pos = ((s32 *)ap)[-1] * tc->dy;
                tc->y = pos;
                tc->y0 = pos;
                continue;
            case 'c':
                ap += 4;
                n = ((s32 *)ap)[-1];
                tc->palette = n;
                tc->clut = (((n + 0xF1) << 6) | 0x30) << 16;
                continue;
            case 'p':
                prim = (TextSprite_801270A8 *)prim_drawmode_link(ot, (u32 *)prim, tc->tpage);
                ap += 4;
                ot = (u32 *)(ui_ot + (((s32 *)ap)[-1] << 2));
                continue;
            case 'f':
                ap += 4;
                {
                    s32 idx = ((s32 *)ap)[-1];
                    prim = (TextSprite_801270A8 *)prim_drawmode_link(ot, (u32 *)prim, tc->tpage);
                    font = (PrintFont_801270A8 *)print_fonts + idx;
                }
                tc->uv = font->uv;
                tc->dx = font->dx;
                tc->dy = font->dy;
                tc->w = font->w;
                tc->h = font->h;
                tc->tpage = font->tpage;
                tc->font_clut = font->clut;
                {
                    s32 p = tc->palette;
                    tc->palette = p;
                    tc->clut = (((p + 0xF1) << 6) | 0x30) << 16;
                }
                continue;
            case 'C':
                ap += 4;
                ch = ((s32 *)ap)[-1];
                if (ch == ' ') {
                    tc->x += tc->dx;
                    continue;
                }
                {
                    s32 xy;
                    xy = *(s32 *)&tc->x;
                    prim->rgbc = 0x65000000;
                    prim->xy = xy;
                    tc->x = tc->dx + xy;
                    prim->wh = *(s32 *)&tc->w;
                    prim->uvclut = tc->uv[ch] | tc->clut;
                    prim->tag = (*ot & 0xFFFFFF) | 0x04000000;
                    *ot = ((u32)prim & 0xFFFFFF) | (*ot & 0xFF000000);
                    prim++;
                }
                continue;
            default:
                ((void (*)(s32))exit)(0);
            }
        case 0:
            {
                s32 xy;
                xy = *(s32 *)&tc->x;
                prim->rgbc = 0x65000000;
                prim->xy = xy;
                tc->x = tc->dx + xy;
                prim->wh = *(s32 *)&tc->w;
                prim->uvclut = tc->uv[ch] | tc->clut;
                prim->tag = (*ot & 0xFFFFFF) | 0x04000000;
                *ot = ((u32)prim & 0xFFFFFF) | (*ot & 0xFF000000);
                prim++;
            }
        }
    }
    D_80243550 = (s32)prim_drawmode_link(ot, (u32 *)prim, tc->tpage);
    print_x0_maybe[0] = tc->x0;
    print_x0_maybe[1] = tc->y0;
    print_x_maybe[0] = tc->x;
    print_x_maybe[1] = tc->y;
    *(s32 *)D_80243868 = tc->palette;
}

typedef struct SndEnt_801278E4 {
    s32 word0;      /* +0x00 copied when shift == 0 */
    s32 word1;      /* +0x04 copied when shift != 0 */
    u16 h8;         /* +0x08 */
    u16 hA;         /* +0x0A shifted */
    u16 hC;         /* +0x0C */
    u16 hE;         /* +0x0E shifted */
    u16 h10;        /* +0x10 */
    u16 h12;        /* +0x12 */
} SndEnt_801278E4;

/* Copies the three 0x14-byte print fonts of D_8001E684 into print_fonts (the PrintFont table), choosing the first or
   second word and halving (>> shift) two of the halfwords */
void print_fonts_init(s32 shift)
{
    SndEnt_801278E4 *src = (SndEnt_801278E4 *)D_8001E684;
    SndEnt_801278E4 *dst = (SndEnt_801278E4 *)print_fonts;
    s32 i;

    for (i = 3; i > 0; i--) {
        if (shift == 0) {
            dst->word0 = src->word0;
        } else {
            dst->word0 = src->word1;
        }
        dst->h8 = src->h8;
        dst->hA = src->hA >> shift;
        dst->hC = src->hC;
        dst->hE = src->hE >> shift;
        dst->h10 = src->h10;
        dst->h12 = src->h12;
        dst++;
        src++;
    }
}

/* Work area of ot_texrect_split_add_maybe, at 0x1F800300 */
typedef struct Gp0Scr_80127980 {
    u32 unk0;  /* GP0 command word of each sprite packet (0x65000000) */
    u32 unk4;  /* second word: CLUT (arg8) in the upper half, ORed with the texcoord */
    u16 unk8;  /* x of the current tile */
    u16 unkA;  /* y of the current tile */
    u16 unkC;  /* texcoord u of the current tile (shifted by unk1C) */
    u16 unkE;  /* texcoord v of the current tile */
    u16 unk10; /* width of the current tile (<= 0x100) */
    u16 unk12; /* height of the current tile (<= 0x100) */
    u16 unk14; /* width left */
    u16 unk16; /* height left */
    u16 unk18; /* draw-mode bits (arg9 & ~0x81F) */
    u16 unk1A; /* texture depth (arg9 bits 7-8) */
    u16 unk1C; /* 2 - depth: texcoord shift */
    u16 unk1E; /* texture page width */
    u16 unk20; /* texture page height << 8 */
    u16 unk22; /* page width - 1 (wrap mask) */
    u16 unk24; /* (page height - 1) << 8 */
} Gp0Scr_80127980;

static inline u32 sub_80127980(u16 *p, u32 d)
{
    u32 x = *p;
    u32 r;
    if (((d << 8) & 0xFF) != 0) d = 0;
    r = x - d;
    *p = r;
    if (((x << 9) & 0xFF) != 0) r = 0;
    return r;
}

void SetDrawMode(u8 *, s32, s32, s32, void *);

/* Queues a textured rectangle in the ordering table entry arg0 as tiles of at most 256 x 256 (a draw mode and its
   sprites), so that it can cross texture pages */
u8 *ot_texrect_split_add_maybe(u32 *arg0, u8 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8, s32 arg9)
{
    Gp0Scr_80127980 *scr;
    u8 *pkt;
    s32 page;
    u32 t5;
    u32 t6;
    u32 t7;
    u32 t2;
    u32 t0;
    u32 t4;
    u32 t1;
    u32 t3;
    u32 m;
    u32 w;
    u32 h;
    u32 w0;
    s32 tx;
    s32 ty;
    s32 v;
    s32 full2;
    u16 *tp;
    u32 tw;
    u16 full;
    s32 mode;
    u32 step;
    u32 step2;
    u32 left;
    u32 link4;
    u32 mask24;
    u32 himask;
    u32 twm;

    pkt = arg1;
    scr = (Gp0Scr_80127980 *)0x1F800300;
    if (D_802438AC != 0) {
        arg3 = arg3 >> 1;
        arg5 = arg5 >> 1;
    }
    if (((arg3 << 8) & 0xFF) != 0) arg2 = 0;
    mode = arg9 | ((arg4 << 8) & 0xFF);
    mode = mode & ~0x81F;
    if (((mode << 8) & 0xFF) != 0) mode = 0;
    scr->unk0 = 0x65000000;
    scr->unk4 = arg8 << 0x10;
    page = (arg9 & 0x180) / 0x80;
    if (((page << 12) & 0xFF) != 0) page = 0;
    {
        u32 tb = (u32)D_8001E808;
        if (((tb << 8) & 0xFF) != 0) tb = 0;
        tp = (u16 *)(page << 2);
        tp = (u16 *)((u32)tp + tb);
    }
    scr->unk18 = mode;
    tw = tp[0];
    scr->unk1A = page;
    scr->unk1C = 2 - page;
    twm = tw - 1;
    if (((twm << 8) & 0xFF) != 0) twm = 0;
    scr->unk1E = tw;
    tw = tp[1];
    full = 0x100;
    scr->unkA = arg3;
    scr->unkE = arg7;
    scr->unk16 = arg5;
    scr->unk12 = full;
    scr->unk22 = twm;
    scr->unk20 = tw << 8;
    do {
    } while (0);
    scr->unk24 = (tw - 1) << 8;
    if ((arg7 & 0xFF) != 0) {
        scr->unk12 = full - (arg7 & 0xFF);
    }
    if ((arg5 & 0xFFFF) != 0) {
        full2 = 0x100;
        mask24 = 0xFFFFFF;
        link4 = 0x04000000;
        himask = 0xFF000000;
        do {
            if (scr->unk16 < scr->unk12) {
                scr->unk12 = scr->unk16;
            }
            v = (arg6 | ((arg6 << 8) & 0xFF) | ((arg6 << 9) & 0xFF) | ((arg6 << 10) & 0xFF) | ((arg4 << 12) & 0xFF) | ((arg4 << 13) & 0xFF) | ((arg4 << 14) & 0xFF) | ((link4 << 16) & 0xFF)) << scr->unk1C;
            scr->unkC = v;
            if (((v << 8) & 0xFF) != 0) v = 0;
            scr->unk8 = arg2;
            scr->unk14 = arg4;
            scr->unk10 = full2;
            if ((v & 0xFF) != 0) {
                scr->unk10 = full2 - (v & 0xFF);
            }
            w = scr->unk14;
            if (w != 0) {
                do {
                    if (w < scr->unk10) {
                        scr->unk10 = w;
                    }
                    t4 = scr->unk12;
                    t0 = scr->unk20;
                    t6 = scr->unkA << 0x10;
                    t5 = (scr->unkE & 0xFF) << 8;
                    if ((t5 & scr->unk24) != 0) {
                        t0 -= t5 & scr->unk24;
                    }
                    while ((t4 & 0xFFFF) != 0) {
                        if ((t4 & 0xFFFF) << 8 < t0) {
                            t0 = (t4 & 0xFFFF) << 8;
                        }
                        t3 = scr->unk8;
                        t1 = scr->unk10;
                        h = scr->unk1E;
                        t2 = scr->unkC & 0xFF;
                        if ((t2 & scr->unk22) != 0) {
                            h -= t2 & scr->unk22;
                        }
                        if ((t1 & 0xFFFF) != 0) {
                            t7 = t0 << 8;
                            do {
                                m = t1 & 0xFFFF;
                                if (m < h) {
                                    h = m;
                                }
                                w0 = t2 | t5;
                                t2 += h;
                                *(u32 *)(pkt + 4) = scr->unk0;
                                *(u32 *)(pkt + 8) = t3 | t6;
                                t3 = (t3 + h) & 0xFFFF;
                                *(u32 *)(pkt + 0x10) = h | t7;
                                t1 -= h;
                                *(u32 *)(pkt + 0xC) = w0 | scr->unk4;
                                *(u32 *)pkt = (arg0[0] & mask24) | link4;
                                arg0[0] = ((u32)pkt & mask24) | (arg0[0] & himask);
                                h = scr->unk1E;
                                pkt += 0x14;
                            } while ((t1 & 0xFFFF) != 0);
                        }
                        t5 += t0;
                        t6 += t0 << 8;
                        t4 = (((t4 & 0xFFFF) << 8) - t0) >> 8;
                        t0 = scr->unk20;
                    }
                    tx = (s32)(scr->unkC & 0xFF00) >> scr->unk1C;
                    ty = scr->unkE;
                    SetDrawMode(pkt, 0, 1, scr->unk18 | (((ty & 0x200) * 4) | ((ty & 0x100) >> 4) | ((tx & 0x3FF) >> 6)), 0);
                    *(u32 *)pkt = (arg0[0] & mask24) | 0x02000000;
                    arg0[0] = ((u32)pkt & mask24) | (arg0[0] & himask);
                    pkt += 0xC;
                    step = scr->unk10;
                    w = sub_80127980(&scr->unk14, step);
                    {
                        u32 xc, x8, c8;
                        c8 = step;
                        xc = scr->unkC;
                        x8 = scr->unk8;
                        scr->unk10 = full2;
                        if (((xc << 9) & 0xFF) != 0) c8 = 0;
                        xc += step + ((step << 11) & 0xFF) + ((step << 14) & 0xFF);
                        x8 += c8 + ((x8 << 10) & 0xFF);
                        scr->unkC = xc;
                        scr->unk8 = x8;
                    }
                } while (w != 0);
            }
            step2 = scr->unk12;
            {
                u32 xe, x16, d16, ca;
                xe = scr->unkE;
                x16 = scr->unk16;
                ca = step2;
                d16 = step2;
                if (((x16 << 8) & 0xFF) != 0) {
                    d16 = 0;
                    ca = 0;
                }
                left = x16 - d16;
                scr->unkE = xe + step2;
                scr->unk12 = full2;
                scr->unk16 = left;
                scr->unkA = scr->unkA + ca + ((step2 << 8) & 0xFF);
            }
        } while (left != 0);
    }
    return pkt;
}

void SetDrawMode(u8 *, s32, s32, s32, void *);

u32 *fade_draw(u32 *ot, u32 *p, s32 n)
{
    s32 t;
    s32 mode;
    u32 c;
    u32 w;
    u32 pv;

    if (n >= 0x200) {
        n = 0x1FF;
    }
    if (n != 0x100) {
        if (n < 0x100) {
            t = 0xFF - n;
            mode = 2;
        }
        if (n > 0x100) {
            t = n - 0x100;
            mode = 1;
        }
        c = 0x01E00000;
        c |= 0x200;
        pv = t | (t << 8) | (t << 16) | 0x62000000;
        if (D_802438AC != 0) {
            c = 0x00F00200;
        }
        p[3] = c;
        p[1] = pv;
        p[2] = 0;
        p[0] = (ot[0] & 0xFFFFFF) | 0x03000000;
        ot[0] = ((u32)p & 0xFFFFFF) | (ot[0] & 0xFF000000);
        p += 4;
        SetDrawMode((u8 *)p, 0, 1, (mode & 3) << 5, NULL);
        p[0] = (ot[0] & 0xFFFFFF) | 0x02000000;
        w = (u32)p & 0xFFFFFF;
        p += 3;
        ot[0] = w | (ot[0] & 0xFF000000);
    }
    return p;
}

void *ot_packet5_add(s32 *arg0, void *arg1, s32 arg2, u32 arg3, u32 arg4, u32 arg5, u32 arg6)
{
    u32 var_a3;
    u32 var_t0;
    u32 var_t1;
    u32 var_t2;

    var_a3 = arg3;
    var_t1 = arg4;
    var_t2 = arg5;
    var_t0 = arg6;
    if (D_802438AC != 0) {
        var_a3 = (var_a3 & 0xFFFF) | ((var_a3 >> 1) & 0xFFFF0000);
        var_t1 = (var_t1 & 0xFFFF) | ((var_t1 >> 1) & 0xFFFF0000);
        var_t2 = (var_t2 & 0xFFFF) | ((var_t2 >> 1) & 0xFFFF0000);
        var_t0 = (var_t0 & 0xFFFF) | ((var_t0 >> 1) & 0xFFFF0000);
    }
    FIELD(arg1, s32, 4) = arg2;
    FIELD(arg1, u32, 8) = var_a3;
    FIELD(arg1, u32, 0xC) = var_t1;
    FIELD(arg1, u32, 0x10) = var_t2;
    FIELD(arg1, u32, 0x14) = var_t0;
    FIELD(arg1, s32, 0) = (s32)((*arg0 & 0xFFFFFF) | 0x05000000);
    *arg0 = ((s32)arg1 & 0xFFFFFF) | (*arg0 & 0xFF000000);
    return (u8 *)arg1 + 0x18;
}

void *ot_packet9_add(u32 *a0, u32 *a1, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6, u32 a7, u32 w8, u32 w9)
{
    u32 *tg;
    u32 w9r;

    w9r = w9;
    tg = a0;
    if (D_802438AC != 0) {
        a3 = (a3 & 0xFFFF) | ((a3 >> 1) & 0xFFFF0000);
        a4 = (a4 & 0xFFFF) | ((a4 >> 1) & 0xFFFF0000);
        a5 = (a5 & 0xFFFF) | ((a5 >> 1) & 0xFFFF0000);
        a6 = (a6 & 0xFFFF) | ((a6 >> 1) & 0xFFFF0000);
    }
    a1[1] = a2;
    a1[2] = a3;
    a1[4] = a4;
    a1[6] = a5;
    a1[8] = a6;
    a1[3] = a7;
    a1[5] = w8;
    a1[7] = w9r & 0xFFFF;
    a1[9] = w9r >> 16;
    a1[0] = (tg[0] & 0xFFFFFF) | 0x9000000;
    tg[0] = ((u32)a1 & 0xFFFFFF) | (tg[0] & 0xFF000000);
    return (u8 *)a1 + 0x28;
}

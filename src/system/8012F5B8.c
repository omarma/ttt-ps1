/* Arcade program, 8012F5B8 to 80130000: end of a frame, queue of VRAM transfers. */
#include "common.h"

void interrupt_state_swap(s32 n, void (*f)(void));
void frame_present_tick(void);

void vsync_line23_set(void)
{
    interrupt_state_swap(0x17, frame_present_tick);
    D_802430FC = 1;
}

void ResetGraph(s32 mode);
void GsSwapDispBuff(void);
void vram_task_run(void);
void GsDrawOt_maybe(s32);
void frame_counter_tick(void);
void credit_count_tick(void);
void interrupt_state_swap(s32 n, void (*f)(void));
void frame_present_tick(void);

void frame_present_tick(void)
{
#ifdef PORT_PS1
    port_frame_vblank();
    if (port_frame_gpu_late()) {
        D_802430FC = 0;
        frame_counter_maybe += 1;
        goto counted;
    }
#endif
    *(volatile s32 *)&D_802430FC = 0; frame_counter_maybe += 1; if (*(volatile s32 *)&D_802438C4 == 0) {
#ifdef PORT_PS1
        port_frame_presented();
#endif
        ResetGraph(1);
        GsSwapDispBuff();
        vram_task_run();
        goto block_5;
    }
    if ((D_802438AC == 0) && (D_80243100 == 0)) {
        ResetGraph(1);
block_5:
        GsDrawOt_maybe(D_802438C8[0]);
    }
    D_802438C4 += 1;
#ifdef PORT_PS1
counted:
#endif
    frame_counter_tick();
    credit_count_tick();
    interrupt_state_swap(0xFF, frame_present_tick);
}

s32 vram_task_load_add(u16 *arg0, s32 arg1)
{
    s32 n = vram_task_count;
    VramTask *p;

#ifdef PORT_PS1
    port_frame_flush();
    n = vram_task_count;
#endif
    if (n >= 0x20)
        return 1;
    p = (VramTask *)vram_task_tail;
    p->image.kind = 1;
    p->image.data = arg1;
    p->image.rect.x = arg0[0];
    p->image.rect.y = arg0[1];
    vram_task_count = n + 1;
    p->image.rect.w = arg0[2];
    vram_task_tail = (s32)(p + 1);
    p->image.rect.h = arg0[3];
    return 0;
}

s32 vram_task_add(u16 *src, s16 a1, s16 a2)
{
    s32 n = vram_task_count;
    VramTask *q;

#ifdef PORT_PS1
    unsigned int sr = port_tasks_open();    /* runs with this frame, not with the queued one */

    n = vram_task_count;
#endif
    if (n >= 0x20) {
#ifdef PORT_PS1
        port_tasks_close(sr);
#endif
        return 1;
    }
    q = (VramTask *)vram_task_tail;
    q->move.kind = 2;
    q->move.rect.x = src[0];
    q->move.rect.y = src[1];
    q->move.rect.w = src[2];
    vram_task_count = n + 1;
    q->move.rect.h = src[3];
    vram_task_tail = (s32)(q + 1);
    q->move.x = a1;
    q->move.y = a2;
#ifdef PORT_PS1
    port_tasks_close(sr);
#endif
    return 0;
}

s32 vram_task_store_add(u16 *arg0, s32 arg1)
{
    s32 n = vram_task_count;
    VramTask *p;

#ifdef PORT_PS1
    port_frame_flush();
    n = vram_task_count;
#endif
    if (n >= 0x20)
        return 1;
    p = (VramTask *)vram_task_tail;
    p->image.kind = 3;
    p->image.data = arg1;
    p->image.rect.x = arg0[0];
    p->image.rect.y = arg0[1];
    vram_task_count = n + 1;
    p->image.rect.w = arg0[2];
    vram_task_tail = (s32)(p + 1);
    p->image.rect.h = arg0[3];
    return 0;
}

s32 vram_task_clear_add(u16 *arg0, s32 arg1)
{
    s32 n = vram_task_count;
    VramTask *p;

#ifdef PORT_PS1
    port_frame_flush();
    n = vram_task_count;
#endif
    if (n >= 0x20)
        return 1;
    p = (VramTask *)vram_task_tail;
    p->clear.kind = 4;
    p->clear.rect.x = arg0[0];
    p->clear.rect.y = arg0[1];
    vram_task_count = n + 1;
    p->clear.rect.w = arg0[2];
    vram_task_tail = (s32)p + 0xc;
    p->clear.rect.h = arg0[3];
    return 0;
}

s32 vram_task_load_decode_add(u16 *arg0, s32 arg1)
{
    s32 n = vram_task_count;
    VramTask *p;

#ifdef PORT_PS1
    port_frame_flush();
    n = vram_task_count;
#endif
    if (n >= 0x20)
        return 1;
    p = (VramTask *)vram_task_tail;
    p->image.kind = 5;
    p->image.data = arg1;
    p->image.rect.x = arg0[0];
    p->image.rect.y = arg0[1];
    vram_task_count = n + 1;
    p->image.rect.w = arg0[2];
    vram_task_tail = (s32)(p + 1);
    p->image.rect.h = arg0[3];
    return 0;
}

void LoadImage(u8 *, s32);
void MoveImage(u8 *, u16, u16);
void StoreImage(u8 *, s32);
void ClearImage(u8 *, s32, s32, s32);
void DecDCToutSync(s32);

void vram_task_run(void)
{
    VramTask *p;

    p = (VramTask *)vram_tasks_maybe;
    *(u16 *)vram_task_tail = 0;
    for (;;) {
#ifdef PORT_PS1
        if ((s32)p == vram_task_limit)
            break;
#endif
        switch (p->kind) {
        case 0:
            goto done;
        case 1:
            LoadImage((u8 *)&p->image.rect, p->image.data);
            p++;
            break;
        case 2:
            MoveImage((u8 *)&p->move.rect, p->move.x, p->move.y);
            p++;
            break;
        case 3:
            StoreImage((u8 *)&p->image.rect, p->image.data);
            p++;
            break;
        case 4:
            ClearImage((u8 *)&p->clear.rect, 0, 0, 0);
            p = (VramTask *)((u8 *)p + 12);
            break;
        case 5:
            LoadImage((u8 *)&p->image.rect, p->image.data);
#ifndef PORT_PS1
            DecDCToutSync(0);
#endif
            p++;
            break;
        }
    }
done:
#ifdef PORT_PS1
    port_tasks_done();
#else
    vram_task_tail = (s32)vram_tasks_maybe;
    vram_task_count = 0;
#endif
}

void vram_task_clear(void)
{
#ifdef PORT_PS1
    vram_task_limit = (s32)vram_tasks_maybe;
#endif
    vram_task_tail = (s32)vram_tasks_maybe;
    vram_task_count = 0;
}

/* the two sequencers, declared as s32 [] in the data header */
#define SEQ_A ((SeqState *)D_80304728)
#define SEQ_B ((SeqState *)D_80304740)

/* Two sequencers (D_80304728, D_80304740: state, counter, position, mode, next) advance one step; their records
   (D_80304700, +0x14) are copied into out_a / out_b and into the buffer 0x1F083820 / 0x1F083828 */
void system_sequencer_step(u8 *out_a, u8 *out_b, s32 pos_a, s32 mode, s32 pos_b, s32 arg6)
{
    s32 nb;

    SEQ_A->mode = mode;
    SEQ_B->mode = arg6;

    switch (SEQ_A->state) {
    case 0:
        SEQ_A->pos = pos_a;
        SEQ_A->next = pos_a + 8;
        SEQ_A->timer = 0;
        SEQ_A->state = 1;
        D_802438D8 = 0;
        break;
    case 1:
        SEQ_A->timer = 0x3C;
        SEQ_A->state = 2;
    case 2:
        if (pos_a != SEQ_A->pos) {
            SEQ_A->next = pos_a + 8;
            SEQ_A->pos = pos_a;
            SEQ_A->timer = 0;
            SEQ_A->state = 1;
        } else {
            SEQ_A->timer--;
            if (SEQ_A->timer == 0) {
                SEQ_A->state = 3;
                SEQ_A->next = SEQ_A->mode;
            }
        }
        break;
    case 3:
        SEQ_A->timer = 0x3C;
        SEQ_A->state = 4;
    case 4:
        if (pos_a != SEQ_A->pos) {
            SEQ_A->next = pos_a + 8;
            SEQ_A->pos = pos_a;
            SEQ_A->timer = 0;
            SEQ_A->state = 1;
        } else {
            SEQ_A->timer--;
            if (SEQ_A->timer == 0) {
                pos_a += 8;
                SEQ_A->next = pos_a;
                SEQ_A->state = 1;
                if (SEQ_A->mode == 4) {
                    D_802438D8 = (D_802438D8 == 0);
                    SEQ_A->next = pos_a + D_802438D8;
                }
            }
        }
        break;
    }

    switch (SEQ_B->state) {
    case 0:
        SEQ_B->pos = pos_b;
        SEQ_B->next = pos_b + 8;
        SEQ_B->timer = 0;
        SEQ_B->state = 1;
        D_802438DC[0] = 0;
        break;
    case 1:
        SEQ_B->timer = 0x3C;
        SEQ_B->state = 2;
    case 2:
        if (pos_b != SEQ_B->pos) {
            SEQ_B->next = pos_b + 8;
            SEQ_B->pos = pos_b;
            SEQ_B->timer = 0;
            SEQ_B->state = 1;
        } else {
            SEQ_B->timer--;
            if (SEQ_B->timer == 0) {
                SEQ_B->state = 3;
                SEQ_B->next = SEQ_B->mode;
            }
        }
        break;
    case 3:
        SEQ_B->timer = 0x3C;
        SEQ_B->state = 4;
    case 4:
        if (pos_b != SEQ_B->pos) {
            SEQ_B->next = pos_b + 8;
            SEQ_B->pos = pos_b;
            SEQ_B->timer = 0;
            SEQ_B->state = 1;
        } else {
            SEQ_B->timer--;
            if (SEQ_B->timer == 0) {
                nb = pos_b + 8;
                SEQ_B->next = nb;
                SEQ_B->state = 1;
                if (SEQ_B->mode == 4) {
                    D_802438DC[0] = (D_802438DC[0] == 0);
                    SEQ_B->next = nb + D_802438DC[0];
                }
            }
        }
        break;
    }

    if (out_a != NULL) {
        u8 *rec;
        s32 m;

        out_a[0] = 0xB;
        out_a[7] = D_80304738[0];
        out_a[6] = D_80304750[0];
        rec = D_80304700;
        m = rec[8];
        if (m < 12)
        if (m >= 10) {
            u16 *scratch;
            u16 h3;
            u16 h2;
            u16 h1;
            u16 h0;

            if (rec[0] != m) {
                rec[8] = rec[0];
                rec[1]++;
            }
            h3 = *(u16 *)(rec + 6);
            h2 = *(u16 *)(rec + 4);
            h1 = *(u16 *)(rec + 2);
            h0 = *(u16 *)(rec + 0);
            scratch = (u16 *)H8_RAM(0x3820);
            scratch[3] = h3;
            scratch[2] = h2;
            scratch[1] = h1;
            scratch[0] = h0;
        }
    }

    if (out_b != NULL) {
        u8 *rec;
        u8 *base;
        s32 m;

        out_b[0] = 0xB;
        out_b[7] = D_80304738[0];
        out_b[6] = D_80304750[0];
        base = D_80304700;
        rec = base + 0x14;
        m = rec[8];
        if (m < 12)
        if (m >= 10) {
            u16 *scratch;
            u16 h3;
            u16 h2;
            u16 h1;
            u16 h0;

            if (rec[0] != m) {
                rec[8] = rec[0];
                rec[1]++;
            }
            h3 = *(u16 *)(rec + 6);
            h2 = *(u16 *)(rec + 4);
            h1 = *(u16 *)(rec + 2);
            h0 = *(u16 *)(rec + 0);
            scratch = (u16 *)H8_RAM(0x3828);
            scratch[3] = h3;
            scratch[2] = h2;
            scratch[1] = h1;
            scratch[0] = h0;
        }
    }
}

void flag_array_copy(u8 *src, void *dst);
s32 flag_byte_get(void *buf, s32 value);

void char_unlock_level_set_maybe(void)
{
    u8 sp10[0x28];
    u8 sp38[0x28];

    flag_array_copy(D_802FE1C8, sp10);
    flag_array_copy(D_802FE178, sp38);
    if (flag_byte_get(sp38, 0x1D)) {
        *(s32 *)D_802438F0 = 0xF;
        return;
    }
    if (flag_byte_get(sp10, 0x1D)) {
        *(s32 *)D_802438F0 = 0xD;
        return;
    }
    if (flag_byte_get(sp10, 0xF)) {
        *(s32 *)D_802438F0 = 0xC;
        return;
    }
    if (flag_byte_get(sp10, 0x16)) {
        *(s32 *)D_802438F0 = 0xB;
        return;
    }
    if (flag_byte_get(sp10, 0x14)) {
        *(s32 *)D_802438F0 = 0xA;
        return;
    }
    if (flag_byte_get(sp10, 0xE)) {
        *(s32 *)D_802438F0 = 0x9;
        return;
    }
    if (flag_byte_get(sp10, 0xB)) {
        *(s32 *)D_802438F0 = 0x8;
        return;
    }
    if (flag_byte_get(sp10, 0x13)) {
        *(s32 *)D_802438F0 = 0x7;
        return;
    }
    if (flag_byte_get(sp10, 0x11)) {
        *(s32 *)D_802438F0 = 0x6;
        return;
    }
    if (flag_byte_get(sp10, 0x18)) {
        *(s32 *)D_802438F0 = 0x5;
        return;
    }
    if (flag_byte_get(sp10, 0x19)) {
        *(s32 *)D_802438F0 = 0x4;
        return;
    }
    if (flag_byte_get(sp10, 0x15)) {
        *(s32 *)D_802438F0 = 0x3;
        return;
    }
    if (flag_byte_get(sp10, 0x1F)) {
        *(s32 *)D_802438F0 = 0x2;
        return;
    }
    if (flag_byte_get(sp10, 0x1C)) {
        *(s32 *)D_802438F0 = 0x1;
        return;
    }
    *(s32 *)D_802438F0 = 0;
}

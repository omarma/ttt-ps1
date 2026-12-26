/* Arcade program, 8017B9E0 to 8017BBEC: I/O registers, program start-up. */
#include "common.h"

void io_reg_1fa3_low_bits_set_maybe(s32 a)
{
    u8 *p;
    u8 c;
    s32 b;
    s32 t;

    p = (u8 *)D_802286E4;
    b = a & 3;
    c = *p;
    t = c & 4;
    *p = t | b;
}

void io_reg_1fa3_low_bits_set_dup_maybe(s32 a)
{
    u8 *p;
    u8 c;
    s32 b;
    s32 t;

    p = (u8 *)D_802286E4;
    b = a & 3;
    c = *p;
    t = c & 4;
    *p = t | b;
}

u8 io_reg_1fa3_get_maybe(void)
{
    return *(u8 *)D_802286E4;
}

u8 io_reg_1fa4_get_maybe(void)
{
    return *(u8 *)D_802286E8;
}

void io_status_low_bits_set(s32 a)
{
    u8 *p;
    u8 c;
    s32 b;
    s32 t;

    p = (u8 *)D_802286EC[0];
    b = a & 3;
    c = *p;
    t = c & 0xFC;
    *p = t | b;
}

/* Low two bits of the byte that D_802286EC[0] points to */
s32 io_status_low_bits(void)
{
    return *(u8 *)D_802286EC[0] & 3;
}

void main_entry_hook_nop(void)
{
}

#ifndef PORT_PS1
#ifdef C_EQUIVALENT
/* Start-up code: C equivalent of a routine written by hand in assembler. Zeroes the BSS (D_802434A0 to D_803A8350,
   one word per iteration), sets the stack at the top of RAM (4 MiB, read from a table of four equal words), gives
   the heap (InitHeap) the RAM between the end of the BSS (+4) and the stack, minus the stack size (D_80242CB8),
   keeps the loader's return address in D_80243CB0, sets $gp and $fp, then starts main, which never returns. The
   symbols read before $gp is set are declared without size (ALIAS): gcc then addresses them with lui/addiu, never
   through $gp. */
extern u32 bss_start[] ALIAS("D_802434A0");
extern u32 bss_end[] ALIAS("D_803A8350");
extern u32 stack_size[] ALIAS("D_80242CB8");
extern u32 loader_ra[] ALIAS("D_80243CB0");
extern u32 loader_ra_again[] ALIAS("D_80243CB0");
extern u8 _gp[];
void InitHeap(void *, u32);
void main();

static const u32 ram_size[4] = { 0x400000, 0x400000, 0x400000, 0x400000 };   /* 4 MiB, whatever the entry */

void __SN_ENTRY_POINT(void)
{
    register u32 sp __asm__("$29");
    register u32 fp __asm__("$30");
    register u8 *gp __asm__("$28");
    register u32 ra __asm__("$31");      /* the loader's return address */
    u32 *p;
    u32 size, heap, k;

    p = bss_start;
    do {
        *p++ = 0;
    } while (p < bss_end);
    k = 4;                              /* entry 1 of the table */
    size = *(u32 *)((u8 *)ram_size + k);
    sp = size | 0x80000000;
    heap = (u32)bss_end << 3 >> 3;
    size = size - stack_size[0] - heap;
    loader_ra[0] = ra;
    gp = _gp;
    __asm__ volatile("" : : "r"(gp));    /* without this, gcc drops the write to $gp */
    fp = sp;
    InitHeap((void *)((heap | 0x80000000) + 4), size);
    ra = loader_ra_again[0];            /* the loader's return address again */
    __asm__ volatile("" : : "r"(ra));
    main();
    __asm__ volatile("break 1");     /* main never returns */
}
#else
INCLUDE_ASM(__SN_ENTRY_POINT);
#endif
#endif /* !PORT_PS1 */

s32 InterruptCallback(s32, void *);

/* Installs arg1 as the callback of interrupt 5. The first time, saves the state word D_802432A0 in D_80243CB8 and
   sets it to 0x112; with arg1 = 0, puts the saved word back. The exact meaning of the words is not known. */
void interrupt_state_swap(s32 arg0, void *arg1)
{
    s32 *p;
    s32 v;
    s32 running;

    if (arg1 != 0) {
        running = 0x112;
        if (*(volatile s32 *)D_802432A0 != running) {
            D_80243CB8[0] = *(volatile s32 *)D_802432A0;
            *(volatile s32 *)D_802432A0 = 0;
            *(volatile s32 *)D_802432A0;
            *(volatile s32 *)D_802432A0 = running;
        }
        p = (s32 *)D_802432A4;
        v = arg0 + *(s32 *)D_8024329C;
    } else {
        p = (s32 *)D_802432A0;
        v = D_80243CB8[0];
    }
    *p = v;
    InterruptCallback(5, arg1);
}

void test_sync_callback_nop(void)
{
}

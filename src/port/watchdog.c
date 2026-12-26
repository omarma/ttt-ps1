/* Watchdog: where a console freezes, shown on its screen.
 *
 * The VSync callback of the game (vsync_line23_set, set by vsync_callback_set) is wrapped: each VBlank, after it,
 * the watchdog counts the VBlanks since the last beat (port_watch_beat: end of every game frame, every disc read).
 * After WATCH_VBLANKS (6 s) without one, the screen becomes black with five lines of eight hex digits, drawn again
 * when EPC or RA change (checked every second):
 *   1. EPC: where the frozen code runs (saved in the current TCB by the kernel exception handler)
 *   2. RA: its return address
 *   3. scene << 16 | sub-state (D_8024356A, D_80243580)
 *   4-5. the first two words of the stack that look like code addresses (callers further up)
 *
 * Nothing shown at all: the freeze runs with interrupts off. The TCB layout: [0x108] -> PCB, [PCB] -> current TCB,
 * register i at +8 + 4i, EPC at +0x88 (psx-spx, Kernel).
 *
 * Exceptions. The general exception vector (0x80000080) is chained to a handler built in RAM (watch_exc_build).
 * Interrupts (code 0) and syscalls (8) go on to the kernel through a copy of its four-word stub; any other exception
 * (address or bus error, reserved instruction, break of a division by zero...) saves RA, SP, EPC, Cause and
 * BadVaddr, then draws them on a RED screen (stack in char_packets, idle once the game has stopped):
 *   1. EPC  2. RA  3. BadVaddr (the address read or written)  4. Cause (code = bits 2-6)  5. SP */
#include "port.h"
#include "ps1_asm.h"

#define WATCH_VBLANKS   360u
#define GP0             (*(volatile u32 *)0x1F801810)
#define GP1             (*(volatile u32 *)0x1F801814)
#define DMA2_CHCR_W     (*(volatile u32 *)0x1F8010A8)

void VSyncCallback(void (*f)(void));
void vsync_line23_set(void);

static volatile u32 watch_idle;
volatile u32 watch_shown;                   /* times the screen was drawn: 0 in a normal game */
volatile u32 watch_epc, watch_ra, watch_stack[2];

void port_watch_beat(void)
{
    watch_idle = 0;
}

/* First word of a command: status bit 26 stays 0 between the words of one, which then go straight to the FIFO. */
static void gp0(u32 w)
{
    u32 k;

    for (k = 0x10000; !(GP1 & 0x04000000u) && --k;)
        ;
    GP0 = w;
}

static void rect(u32 x, u32 y, u32 w, u32 h)
{
    gp0(0x60FFFFFFu);                   /* white monochrome rectangle */
    GP0 = y << 16 | x;
    GP0 = h << 16 | w;
}

/* One hex digit, seven segments a-g (bits 0-6), w x h pixels at (x, y), strokes of t pixels. */
static void digit(u32 x, u32 y, u32 v, u32 w, u32 h, u32 t)
{
    static const u32 seg[4] = { 0x9F6C33F, 0x0FF76E6, 0xF9DF7FF, 0xE3E6F39 };   /* 7 bits a digit, 4 digits a word */
    u32 s = seg[(v & 15u) >> 2] >> (7u * (v & 3u)) & 0x7Fu;

    if (s & 0x01) rect(x, y, w, t);
    if (s & 0x02) rect(x + w - t, y, t, h / 2u);
    if (s & 0x04) rect(x + w - t, y + h / 2u, t, h / 2u);
    if (s & 0x08) rect(x, y + h - t, w, t);
    if (s & 0x10) rect(x, y + h / 2u, t, h / 2u);
    if (s & 0x20) rect(x, y, t, h / 2u);
    if (s & 0x40) rect(x, y + (h - t) / 2u, w, t);
}

static void line(u32 y, u32 v)
{
    s32 i;

    for (i = 0; i < 8; i++)
        digit(32u + 32u * (u32)i, y, v >> (28 - 4 * i), 24, 40, 4);
}

static void watch_screen(u32 bgr)
{
    u32 k;

    for (k = 0x100000; (DMA2_CHCR_W & 0x01000000u) && --k;)
        ;
    DMA2_CHCR_W = 0;
    GP1 = 0x01000000u;                  /* command buffer reset */
    GP1 = 0x04000000u;                  /* no DMA */
    GP1 = 0x08000001u;                  /* 320 x 240, NTSC, 15-bit */
    GP1 = 0x05000000u;                  /* display from (0, 0) */
    GP1 = 0x06C60260u;
    GP1 = 0x07040010u;
    gp0(0xE1000400u);                   /* drawing to the displayed area allowed */
    gp0(0xE3000000u);
    gp0(0xE4000000u | 511u << 10 | 1023u);
    gp0(0xE5000000u);
    gp0(0xE6000000u);
    gp0(0x02000000u | bgr);             /* background, 320 x 240 */
    GP0 = 0;
    GP0 = 240u << 16 | 320u;
}

static void watch_lines(u32 bgr, u32 a, u32 b, u32 c, u32 d, u32 e)
{
    watch_screen(bgr);
    line(4, a);
    line(52, b);
    line(100, c);
    line(148, d);
    line(196, e);
    GP1 = 0x03000000u;                  /* display on */
}

static void watch_show(void)
{
    u32 *tcb = *(u32 **)*(u32 *)0x108;
    u32 *sp = (u32 *)tcb[2 + 29], k, n = 0;

    if (watch_shown > 1 && watch_epc == tcb[0x88 / 4] && watch_ra == tcb[2 + 31])
        return;
    watch_epc = tcb[0x88 / 4];
    watch_ra = tcb[2 + 31];
    watch_stack[0] = watch_stack[1] = 0;
    if ((u32)sp >= 0x80010000u && (u32)sp < 0x80200000u)
        for (k = 0; k < 64 && n < 2 && (u32)(sp + k) < 0x80200000u; k++)
            if (sp[k] >= 0x80010000u && sp[k] < 0x800A8000u && !(sp[k] & 3u))
                watch_stack[n++] = sp[k];
    watch_lines(0, watch_epc, watch_ra, (u32)(u16)D_8024356A << 16 | (u16)D_80243580, watch_stack[0],
                watch_stack[1]);
}

static void watch_vsync(void)
{
    u32 n;

    vsync_line23_set();
    n = ++watch_idle;
    if (n >= WATCH_VBLANKS && (n - WATCH_VBLANKS) % 60u == 0) {
        watch_shown++;
        watch_show();
    }
}

/* Five lines on a background of one colour, then the console stops (spu_store.c: blue, sound RAM self-test). */
void port_watch_report(u32 bgr, u32 a, u32 b, u32 c, u32 d, u32 e)
{
    watch_shown++;
    watch_lines(bgr, a, b, c, d, e);
    for (;;)
        ;
}

/* MIPS I encodings, for the handler built in RAM. */
#define K0              26u
#define K1              27u
#define SP              29u
#define RA              31u
#define HI(a)           (((u32)(a) + 0x8000u) >> 16)
#define LO(a)           ((u32)(a) & 0xFFFFu)
#define MFC0(rt, rd)    (0x40000000u | (rt) << 16 | (rd) << 11)
#define ANDI(rt, rs, i) (0x30000000u | (rs) << 21 | (rt) << 16 | (i))
#define BEQZ(rs, off)   (0x10000000u | (rs) << 21 | ((u32)(off) & 0xFFFFu))
#define ADDIU(rt, rs, i) (0x24000000u | (rs) << 21 | (rt) << 16 | ((u32)(i) & 0xFFFFu))
#define LUI(rt, i)      (0x3C000000u | (rt) << 16 | (i))
#define SW(rt, off, b)  (0xAC000000u | (b) << 21 | (rt) << 16 | (off))
#define JR(rs)          ((rs) << 21 | 8u)
#define NOP             0u

#define EXC_PASS        25u                 /* the kernel's stub, copied */
#define EXC_VECTOR      ((volatile u32 *)0x80000080)

volatile u32 watch_exc[5];                  /* RA, SP, EPC, Cause, BadVaddr of the last exception shown */
static u32 watch_exc_code[EXC_PASS + 4u];
extern u8 char_packets[];                   /* its first 4 KiB: the stack of watch_exc_show (the game is over) */
#define EXC_STACK       ((u32)char_packets + 0x1000u - 16u)

static void watch_exc_show(void)
{
    port_watch_report(0x0000C0u, watch_exc[2], watch_exc[0], watch_exc[4], watch_exc[3], watch_exc[1]);  /* red */
}

/* Exception code 0 (interrupt) or 8 (syscall): on to the kernel; else the registers into watch_exc, a stack of its
 * own, and watch_exc_show. COP0: 8 BadVaddr, 13 Cause, 14 EPC. */
static void watch_exc_build(void)
{
    u32 *c = watch_exc_code, k = 0;
    const volatile u32 *v = EXC_VECTOR;

    c[k++] = MFC0(K0, 13u);
    c[k++] = NOP;
    c[k++] = ANDI(K0, K0, 0x7Cu);
    c[k++] = BEQZ(K0, EXC_PASS - 4u);
    c[k++] = ADDIU(K0, K0, -0x20);
    c[k++] = BEQZ(K0, EXC_PASS - 6u);
    c[k++] = LUI(K0, HI(watch_exc));
    c[k++] = ADDIU(K0, K0, LO(watch_exc));
    c[k++] = SW(RA, 0u, K0);
    c[k++] = SW(SP, 4u, K0);
    c[k++] = MFC0(K1, 14u);
    c[k++] = NOP;
    c[k++] = SW(K1, 8u, K0);
    c[k++] = MFC0(K1, 13u);
    c[k++] = NOP;
    c[k++] = SW(K1, 12u, K0);
    c[k++] = MFC0(K1, 8u);
    c[k++] = NOP;
    c[k++] = SW(K1, 16u, K0);
    c[k++] = LUI(SP, HI(EXC_STACK));
    c[k++] = ADDIU(SP, SP, LO(EXC_STACK));
    c[k++] = LUI(K1, HI(watch_exc_show));
    c[k++] = ADDIU(K1, K1, LO(watch_exc_show));
    c[k++] = JR(K1);
    c[k++] = NOP;
    for (k = 0; k < 4u; k++)
        c[EXC_PASS + k] = v[k];
}

static void watch_exc_install(void)
{
    volatile u32 *v = EXC_VECTOR;
    u32 sr;

    if (v[0] == LUI(K0, HI(watch_exc_code)))
        return;
    sr = irq_off();
    watch_exc_build();
    v[0] = LUI(K0, HI(watch_exc_code));
    v[1] = ADDIU(K0, K0, LO(watch_exc_code));
    v[2] = JR(K0);
    v[3] = NOP;
    flush_cache();
    irq_restore(sr);
}

void port_watch_start(void)
{
    watch_idle = 0;
    watch_exc_install();
    VSyncCallback(watch_vsync);
}

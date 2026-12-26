/* Overlays: code that does not serve during the rounds.
 *
 * The start-up, the attract, the rankings, the menus and the loading of a match (overlays.tsv) are linked for one
 * place in memory, `ovl_slot` at the end of the BSS, and read from the disc between two screens, never in a round.
 * Resident code calls them through a thunk (`j ovl_enter` with the entry index in $t8), which loads the overlay if
 * needed; calls inside an overlay are direct.
 *
 * `ovl_err`, after which the game stops:
 * - 1: call to another overlay from code inside `ovl_slot`;
 * - 2: call to a function left out of the port (`port_removed`);
 * - 3: overlay file (`ovl_file`) not found.
 *
 * `ovl_round_loads` counts the loads during a round (scene 4, sub-state 8): it must stay 0. */
#define OVL_ENTER_DEFINE
#include "port.h"
#include "ps1_asm.h"

extern u8 ovl_slot_START[], ovl_slot_END[];
extern const u32 ovl_n, ovl_n_ent;
extern const char ovl_file[];
extern const u32 ovl_ent[];
extern const u32 ovl_tab[];
s32 VSync(s32);

#define STACK_TOP_ADDR 0x1F800000   /* stack pointer saved by main in scratchpad word 0 */
#define NLOG 64

struct ovl_log_rec {
    u16 ov, flags;                  /* bit 0: loaded during an active round */
    u32 vsync0;                     /* VSync(1) scanlines before transfer */
    u32 lines;                      /* transfer duration in scanlines (63.6 us/line) */
    u32 bytes;
};

u32 ovl_cur = 0xFFFFFFFF;           /* overlay in memory, or none */
volatile u32 ovl_err, ovl_err_info; /* 1: window conflict, 2: removed function, 3: file missing */
u32 ovl_loads, ovl_round_loads, ovl_lines, ovl_bytes;
u32 ovl_nlog, ovl_stack_hits, ovl_stack_info;
struct ovl_log_rec ovl_log[NLOG];

static s32 ovl_fd;                  /* number of the open file + 1 */
static u32 ovl_asked = 0xFFFFFFFF;

static void ovl_fault(u32 code, u32 info)
{
    ovl_err = code;
    ovl_err_info = info;
    for (;;)
        ;
}

/* Functions left out of the port lead here (linker script). */
void port_removed(void)
{
    ovl_fault(2, (u32)__builtin_return_address(0));
}

/* Loads overlay `ov` into `ovl_slot`. */
void ovl_request(u32 ov)
{
    u32 t0 = VSync(1), n = ovl_nlog++ % NLOG;
    u32 off = ovl_tab[ov * 2], size = ovl_tab[ov * 2 + 1];

    cd_movie_stop();                /* its interrupt handler is in the overlay that goes */
    if (ovl_fd == 0) {
        s32 fd = pc_open(ovl_file, 0);
        if (fd < 0)
            ovl_fault(3, 0);
        ovl_fd = fd + 1;
    }
    ovl_cur = 0xFFFFFFFF;
    ovl_asked = ov;
    cd_pack(ov);                    /* what the screen reads, this overlay first */
    pc_lseek(ovl_fd - 1, off, 0);
    pc_read(ovl_fd - 1, (size + 3) & ~3u, ovl_slot_START);
    ovl_log[n].ov = ov;
    ovl_log[n].flags = (D_8024356A == 4 && D_80243580 == 8) ? 1 : 0;
    ovl_log[n].vsync0 = t0;
    ovl_log[n].lines = VSync(1) - t0;
    ovl_log[n].bytes = size;
    ovl_lines += ovl_log[n].lines;
    ovl_bytes += size;
    ovl_loads++;
    if (ovl_log[n].flags)
        ovl_round_loads++;
}

/* Non-zero once the overlay is in memory (always: the reads are synchronous). */
s32 ovl_ready(void)
{
    return 1;
}

void ovl_wait(void)
{
    while (!ovl_ready())
        ;
    if (ovl_asked != 0xFFFFFFFF) {
        flush_cache();
        ovl_cur = ovl_asked;
        ovl_asked = 0xFFFFFFFF;
    }
}

/* A MIPS return address follows a jal (opcode 3) or jalr (SPECIAL, funct 9) and its delay slot. */
static s32 ovl_is_ret(u32 a)
{
    u32 i = *(const u32 *)(a - 8);
    return (i >> 26) == 3 || ((i >> 26) == 0 && (i & 0x3F) == 9);
}

/* Called by ovl_enter: `ra` = caller return address, `sp0` = caller stack pointer. */
void ovl_load(u32 ov, u32 ra, const u32 *sp0)
{
    const u32 *top = *(const u32 **)STACK_TOP_ADDR, *p;
    u32 lo = (u32)ovl_slot_START, hi = (u32)ovl_slot_END;
    if (ra >= lo && ra < hi)
        ovl_fault(1, ra);
    if ((u32)top > (u32)sp0 && (u32)top - (u32)sp0 < 0x80000)
        for (p = sp0; p < top; p++)
            if (*p >= lo && *p < hi && ovl_is_ret(*p)) {
                ovl_stack_hits++;
                ovl_stack_info = *p;
            }
    ovl_request(ov);
    ovl_wait();
}

/* Room to work in while something loads. No RAM is reserved for it: these buffers are idle at that time.
 * - port_scratch_lo(): 81 KiB in char_packets[0].a[2..3] and the four shadow slots after them (idle during the boot,
 *   the attract, the loading of a match and the replays of the ending); on the character select, whose four fighters
 *   use all of these slots, char_work (101.2 KiB, idle outside the fights and the replays).
 * - port_scratch_hi(): 81 KiB in char_packets[1].a[2..3] and its shadow slots, for the unpacking of portraits and
 *   TIM pictures, which needs two buffers (not on the character select).
 * - port_scratch_mdec(): 128 KiB in char_models (idle during the attract). */
#include "port.h"
#include "ps1_asm.h"

#define PKT_SLOT_SIZE        0x9600u     /* PORT_PKT_SLOT_SIZE */
#define SHAD_SLOT_SIZE       0x0600u
#define PKT_BUF_STRIDE       (4u * PKT_SLOT_SIZE + 4u * SHAD_SLOT_SIZE)
#define MDEC_TABLES_OFF      0x2E000u   /* after 256x240x3 (0x2D000) MDEC frame output */
#define MDEC_TABLES_SIZE     0x11000u   /* LIBPRESS/TABLE.o (DCL/DCC/CF/CF2_DVLC) */

extern u8 char_packets[];
extern u8 char_models[];
extern u8 char_work[];

u32 mdec_tables_err;

u8 port_light_due[2], port_partner_parts[2], port_partner_far, port_partner_lost, port_tag_quick, port_glow_loaded;

/* The scratch lies in the packet slots 2 and 3, which hold the resting fighters during a fight, and the active one
 * after a partner change: fighter_draw then builds its packets again. */
static void scratch_open(void)
{
    port_frame_flush();
    port_partner_parts[0] = port_partner_parts[1] = 0;
    port_partner_lost = port_partner_far;
    if (port_partner_far)
        DrawSync(0);
}

u8 *port_scratch_lo(void)
{
    scratch_open();
    if (D_8024356A == 5)
        return char_work;
    return char_packets + 2u * PKT_SLOT_SIZE;
}

u8 *port_scratch_hi(void)
{
    scratch_open();
    return char_packets + PKT_BUF_STRIDE + 2u * PKT_SLOT_SIZE;
}

u8 *port_scratch_mdec(void)
{
    return char_models;
}

u8 port_shadow_due[2];                  /* 80108208.c: shadow chains to write, a bit per fighter, for each buffer */
s32 partner_cursor[2][2];               /* 80108208.c: packets of the resting fighters being prepared */
u8 mokujin_wait;                        /* 800F9828.c: frames of its loading screen */
u8 mokujin_style[4];                    /* 80128028.c: a game unit cannot hold a .bss of its own */

static s32 mdec_fd;

/* The Huffman tables of PsyQ's LIBPRESS (68 KiB), into the idle end of char_packets. */
void port_mdec_tables_load(void)
{
    if (mdec_fd == 0) {
        s32 fd = pc_open("ttt-mdec.bin", 0);
        if (fd < 0) {
            mdec_tables_err = 1;
            return;
        }
        mdec_fd = fd + 1;
    }
    pc_lseek(mdec_fd - 1, 0, 0);
    pc_read(mdec_fd - 1, MDEC_TABLES_SIZE, char_packets + MDEC_TABLES_OFF);
}

/* Room to work in while something loads. No RAM is reserved for it: these buffers are idle at that time.
 * - port_scratch_lo(): 81 KiB in char_packets[0].a[2..3] and the four shadow slots after them (idle during the boot,
 *   the attract, the character select, which draws no fighter, the loading of a match and the replays of the ending).
 *   Never char_work: from the first win to the end credits it holds the replays, and a continue goes through the
 *   character select in between.
 * - port_scratch_hi(): 81 KiB in char_packets[1].a[2..3] and its shadow slots, for the unpacking of portraits and
 *   TIM pictures, which needs two buffers. */
#include "port.h"
#include "ps1_asm.h"

#define PKT_SLOT_SIZE        0x9600u     /* PORT_PKT_SLOT_SIZE */
#define SHAD_SLOT_SIZE       0x0600u
#define PKT_BUF_STRIDE       (4u * PKT_SLOT_SIZE + 4u * SHAD_SLOT_SIZE)

extern u8 char_packets[];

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
    return char_packets + 2u * PKT_SLOT_SIZE;
}

u8 *port_scratch_hi(void)
{
    scratch_open();
    return char_packets + PKT_BUF_STRIDE + 2u * PKT_SLOT_SIZE;
}

u8 port_shadow_due[2];                  /* 80108208.c: shadow chains to write, a bit per fighter, for each buffer */
s32 partner_cursor[2][2];               /* 80108208.c: packets of the resting fighters being prepared */
u8 mokujin_wait;                        /* 800F9828.c: frames of its loading screen */
u8 mokujin_style[4];                    /* 80128028.c: a game unit cannot hold a .bss of its own */
u8 port_handicap[2], port_stage;        /* VS BATTLE (versus.c): life of each side, 1 to 150 %, and stage */
u16 port_wins[3];                       /* matches won by each side, and draws, since the menu of the modes */
u8 port_mode_sides;                     /* players who pressed Start, on the way to the menu of the modes */

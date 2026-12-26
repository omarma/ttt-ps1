/* Replaces the two routines of the cabinet that read the ROM boards by DMA (rom_read_dma and rom_read_dma_mode): the
 * data come from files of the disc, and are there on return (D_802430F0 stays 0). Each file is opened at its first
 * read. */
#include "port.h"
#include "ps1_asm.h"

static s32 rom_fds[2];

/* rom = 0: banked ROMs and the guests (ttt-banked.bin); rom = 1: main program ROM (maincpu.bin, address 0x04000000 +
 * offset). */
u32 rom_read(u32 dest, u32 addr, s32 len, s32 rom)
{
    s32 fd = rom_fds[rom];
    if (fd == 0) {
        fd = pc_open(rom ? "maincpu.bin" : "ttt-banked.bin", 0) + 1;
        rom_fds[rom] = fd;
    }
    addr &= ~3u;
    if (rom)
        addr -= 0x04000000;
    pc_lseek(fd - 1, addr, 0);
    pc_read(fd - 1, (u32)((len + 3) & ~3), (void *)dest);
    return dest;
}

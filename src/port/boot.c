/* Start-up of the port: the entry point (__SN_ENTRY_POINT, ps1_asm.h) and port_init(), called at the start of main
 * before any access to libgpu or to the display mode. */
#define PORT_ENTRY_DEFINE
#include "port.h"
#include "ps1_asm.h"

void port_init(void)
{
    port_beacon(0xFF0000);      /* blue: the EXE runs */
    vram_init();
    /* Replace libgpu driver executors: DMA2 linked lists (+0x18) and LoadImage (+0x20). */
    libgpu_tab[0x18 / 4] = (void (*)())walk;
    libgpu_tab[0x20 / 4] = (void (*)())dws;
    /* Default video mode: 0 = 512x240 progressive, two buffers. */
    D_8019340C[7] = 0;
}

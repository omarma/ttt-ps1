/* The arcade program's data from 801933D4 to 8019340C, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

u16 D_801933D4[4] = FROM_ROM(0x801933D4, 0x8);
char D_801933DC[4] = FROM_ROM(0x801933DC, 0x4);
char D_801933E0[3] = FROM_ROM(0x801933E0, 0x3);
char D_801933E4[5] = FROM_ROM(0x801933E4, 0x5);
u32 D_801933EC[8] = FROM_ROM(0x801933EC, 0x20);

/* The arcade program's data from 800113F8 to 80011440, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

u16 D_800113F8[6] = FROM_ROM(0x800113F8, 0xc);
u16 D_80011404[4] = FROM_ROM(0x80011404, 0x8);
s16 D_8001140C[6] = FROM_ROM(0x8001140C, 0xc);
char D_80011418[7] = FROM_ROM(0x80011418, 0x7);
u16 D_80011420[2] = FROM_ROM(0x80011420, 0x4);
char D_80011424[3] = FROM_ROM(0x80011424, 0x3);
u16 D_80011428[2] = FROM_ROM(0x80011428, 0x4);
char D_8001142C[7] = FROM_ROM(0x8001142C, 0x7);
u16 D_80011434[2] = FROM_ROM(0x80011434, 0x4);
u16 D_80011438[2] = FROM_ROM(0x80011438, 0x4);
u16 D_8001143C[2] = FROM_ROM(0x8001143C, 0x4);

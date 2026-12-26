/* The arcade program's data from 80020364 to 80020B1C, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

s16 D_80020364[4] = FROM_ROM(0x80020364, 0x8);
u32 D_80020AD0[12] = FROM_ROM(0x80020AD0, 0x30);
u32 D_80020B00 = FROM_ROM(0x80020B00, 0x4);
char D_80020B04[9] = FROM_ROM(0x80020B04, 0x9);
char D_80020B10[12] = FROM_ROM(0x80020B10, 0xc);

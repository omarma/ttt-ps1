/* The arcade program's data from 8001F2A8 to 8001F5A8, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

s32 D_8001F2A8[170] = FROM_ROM(0x8001F2A8, 0x2a8);
u32 D_8001F550[17] = FROM_ROM(0x8001F550, 0x44);
u32 D_8001F594[5] = FROM_ROM(0x8001F594, 0x14);

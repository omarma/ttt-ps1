/* The arcade program's data from 80029C08 to 80029C38, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

u8 D_80029C08[36] = FROM_ROM(0x80029C08, 0x24);
u8 D_80029C2C[12] = FROM_ROM(0x80029C2C, 0xc);

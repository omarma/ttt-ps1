/* The arcade program's data from 80010340 to 8001035C, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

char D_80010340[12] = FROM_ROM(0x80010340, 0xc);
s8 D_8001034C[16] = FROM_ROM(0x8001034C, 0x10);

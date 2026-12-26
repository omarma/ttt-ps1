/* The arcade program's data from 8001F1D8 to 8001F240, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

char D_8001F1D8[38] = FROM_ROM(0x8001F1D8, 0x26);
char D_8001F200[41] = FROM_ROM(0x8001F200, 0x29);
u16 D_8001F22C[10] = FROM_ROM(0x8001F22C, 0x14);

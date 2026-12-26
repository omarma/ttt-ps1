/* The arcade program's data from 8001ECD8 to 8001ED02, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

char D_8001ECD8[12] = FROM_ROM(0x8001ECD8, 0xc);
char D_8001ECE4[10] = FROM_ROM(0x8001ECE4, 0xa);
char D_8001ECF0[18] = FROM_ROM(0x8001ECF0, 0x12);

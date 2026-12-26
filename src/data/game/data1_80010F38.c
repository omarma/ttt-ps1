/* The arcade program's data from 80010F38 to 80010F50, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

char D_80010F38[9] = FROM_ROM(0x80010F38, 0x9);
char D_80010F44[12] = FROM_ROM(0x80010F44, 0xc);

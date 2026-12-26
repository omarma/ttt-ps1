/* The arcade program's data from 800112AC to 80011334, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

u16 D_800112AC[8] = FROM_ROM(0x800112AC, 0x10);
u16 D_800112BC[16] = FROM_ROM(0x800112BC, 0x20);
s16 D_800112DC[14] = FROM_ROM(0x800112DC, 0x1c);
s16 D_800112F8[30] = FROM_ROM(0x800112F8, 0x3c);

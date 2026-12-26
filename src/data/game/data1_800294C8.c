/* The arcade program's data from 800294C8 to 80029548, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

u8 D_800294C8[128] = FROM_ROM(0x800294C8, 0x80);
/* Models 0x7A and 0x7B (Gon) */
PATCH8(0x80029542, 3);
PATCH8(0x80029543, 3);

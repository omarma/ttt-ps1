/* The arcade program's data from 80022C30 to 80022C48, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

u16 D_80022C30[4] = FROM_ROM(0x80022C30, 0x8);
s16 D_80022C38[8] = FROM_ROM(0x80022C38, 0x10);

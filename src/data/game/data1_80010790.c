/* The arcade program's data from 80010790 to 80010E3C, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

s16 cmd_codes[322] = FROM_ROM(0x80010790, 0x284);
u32 D_80010A14[3] = FROM_ROM(0x80010A14, 0xc);
u32 D_80010A20[263] = FROM_ROM(0x80010A20, 0x41c);

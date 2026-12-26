/* The arcade program's data from 80029CA8 to 8002A9CC, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

s16 D_80029CA8[420] = FROM_ROM(0x80029CA8, 0x348);
u8 D_80029FF0[1080] = FROM_ROM(0x80029FF0, 0x438);
s32 D_8002A428[3] = FROM_ROM(0x8002A428, 0xc);
CamKeyView D_8002A434[2] = FROM_ROM(0x8002A434, 0x48);
Lane D_8002A47C[34] = FROM_ROM(0x8002A47C, 0x550);

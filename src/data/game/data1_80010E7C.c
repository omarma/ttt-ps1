/* The arcade program's data from 80010E7C to 80010F24, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

u8 D_80010E7C[24] = FROM_ROM(0x80010E7C, 0x18);
u8 part_model_index_maybe[24] = FROM_ROM(0x80010E94, 0x18);
u8 part_joint_index_maybe[24] = FROM_ROM(0x80010EAC, 0x18);
u8 D_80010EC4[24] = FROM_ROM(0x80010EC4, 0x18);
u8 D_80010EDC[24] = FROM_ROM(0x80010EDC, 0x18);
s16 D_80010EF4[24] = FROM_ROM(0x80010EF4, 0x30);

/* The arcade program's data from 8001E808 to 8001E8B0, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

u16 D_8001E808[6] = FROM_ROM(0x8001E808, 0xc);
Rec_archive_dir_rom D_8001E814 = FROM_ROM(0x8001E814, 0x8);
Rec_archive_dir_rom D_8001E81C = FROM_ROM(0x8001E81C, 0x8);
Rec_archive_dir_rom D_8001E824 = FROM_ROM(0x8001E824, 0x8);
Rec_archive_dir_rom D_8001E82C = FROM_ROM(0x8001E82C, 0x8);
char D_8001E834[17] = FROM_ROM(0x8001E834, 0x11);
char D_8001E848[15] = FROM_ROM(0x8001E848, 0xf);
char D_8001E858[13] = FROM_ROM(0x8001E858, 0xd);
char D_8001E868[25] = FROM_ROM(0x8001E868, 0x19);
u16 D_8001E884[2] = FROM_ROM(0x8001E884, 0x4);
s16 D_8001E888[2] = FROM_ROM(0x8001E888, 0x4);
s16 D_8001E88C[2] = FROM_ROM(0x8001E88C, 0x4);
char D_8001E890[18] = FROM_ROM(0x8001E890, 0x12);
char D_8001E8A4[12] = FROM_ROM(0x8001E8A4, 0xc);

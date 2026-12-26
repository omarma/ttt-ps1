/* The arcade program's data from 8001100C to 80011269, in its order. FROM_ROM(address, size): the value is read
   from the arcade program when this one is built. */
#include "data.h"

u32 D_8001100C[14] = FROM_ROM(0x8001100C, 0x38);
u32 D_80011044[4] = FROM_ROM(0x80011044, 0x10);
char D_80011054[27] = FROM_ROM(0x80011054, 0x1b);
char D_80011070[27] = FROM_ROM(0x80011070, 0x1b);
u8 D_8001108C[128] = FROM_ROM(0x8001108C, 0x80);
u8 D_8001110C[272] = FROM_ROM(0x8001110C, 0x110);
/* Model of each costume, continued: costumes 272-303 (the guests: 288-289 Dr. Bosconovitch, 296-297 Gon) */
u8 guest_costume_models[32] = {[0 ... 31] = 0xFF, [16] = 0x78, [17] = 0x79, [24] = 0x7A, [25] = 0x7B};

u16 D_8001121C[10] = FROM_ROM(0x8001121C, 0x14);
char D_80011230[11] = FROM_ROM(0x80011230, 0xb);
char D_8001123C[9] = FROM_ROM(0x8001123C, 0x9);
char D_80011248[12] = FROM_ROM(0x80011248, 0xc);
char D_80011254[9] = FROM_ROM(0x80011254, 0x9);
char D_80011260[9] = FROM_ROM(0x80011260, 0x9);

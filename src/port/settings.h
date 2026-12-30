/* Settings block -> variables of the game. In a header because two overlays do it, the service menu (service.c) and the
 * memory card (card.c): each has its own copy, the resident code none. */
extern u8 D_803A6688[];             /* settings block (0xDC bytes) */
extern u16 D_8024356E, D_80243592, D_8024351C, D_80243590, D_80243526, D_80243530[], D_80243516, D_802434E6, D_80243576,
    D_80243520, D_80243570, D_802434DA;
extern s16 D_80243588, D_8024358A, D_802434BC, D_8024354A, D_80243554[];

/* Bytes 0x33..0xD9 of the settings block D_803A6688 -> variables of the game. */
static void settings_apply(void)
{
    const u8 *c = D_803A6688;
    D_8024356E = c[0x33];
    D_80243588 = c[0x34];
    D_8024358A = c[0x35];
    D_80243592 = c[0x36];
    D_8024351C = c[0x37];
    D_80243590 = c[0x39];
    D_80243526 = c[0x3A];
    D_80243530[0] = c[0x38];
    D_802434BC = c[0x3B];
    D_8024354A = c[0x3C];
    D_80243516 = c[0x3D];
    D_802434E6 = c[0x40];
    D_80243576 = c[0x3F];
    D_80243520 = c[0x3E];
    D_80243570 = c[0xD4];
    D_80243554[0] = c[0xD7];
    D_802434DA = c[0xD8] | (c[0xD9] << 8);
}

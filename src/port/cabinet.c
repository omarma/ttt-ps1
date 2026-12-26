/* In place of the I/O layer of the Namco System 12 cabinet.
 *
 * The five cabinet units of the arcade program (8017B8DC, 8017BBEC, 8017C9F8, 8017FE0C, 80182CAC: JVS, LEDs, Test Mode,
 * watchdog 0x1F018000, EEPROM 0x1F140000) are not in this repository. Here are the functions that the game still
 * calls, without any access to the hardware of the cabinet:
 * - io_board_init: fills D_803A6688, eeprom[] and the save pointers, clears the VRAM;
 * - eeprom_write: writes bytes into the low halves of the halfwords of eeprom[], in RAM;
 * - halfwords_to_bytes: reads them back;
 * - test_printf: empty. */
#include "port.h"

/* Symbols and settings tables of the game. */
extern u8 D_801933DC[];         /* board id prefix string */
extern u16 D_801933D4[];        /* sizes of the 3 EEPROM records: [0] rec0, [1] rec1, [2] rec2 */
extern u8 D_801933EC[];         /* default video settings (2 x 16 bytes) */
extern u32 D_80193880[];        /* game options table (entry pointers) */
extern u32 D_80228894[];        /* coin options table */
extern u32 D_8022B034[];        /* JVS options table */
extern u32 D_801939B8;          /* ADS backup init callback */
extern u32 D_801939BC;          /* rankings backup init callback */
extern u16 D_80242E64[];        /* ADS enable flag */

extern u32 D_80243D34;          /* 64 KiB work buffer passed from main */
extern u32 D_80243D10;          /* work buffer + 0xA000 */
extern u16 D_80243D50;          /* JVS mode (0 on PS1) */
extern u16 D_80243D20;
extern u16 D_80243D22;
extern u16 D_80243D08;
extern u16 D_80243D0A[];
extern u16 D_80243CC0;
extern s16 D_80243CC2;
extern u16 D_80243CDE;
extern u16 D_80243CF0;
extern u16 D_80243CF2;
extern u16 D_80243D30[];
extern u32 D_80243D0C[];
extern u32 D_80243D2C;          /* EEPROM base address (eeprom[]) */
extern u32 D_80243D00;          /* EEPROM record 0 */
extern u32 D_80243CD4;          /* EEPROM record 1 */
extern u32 D_80243D48;          /* EEPROM record 2 */
extern u16 D_80243D44[];        /* record 0 size */
extern u16 D_80243CFC[];        /* record 1 size */
extern u16 D_80243CE8;          /* record 2 size */

extern u8 D_803A6668[];         /* board id + region code string */
extern u8 D_803A6688[];         /* settings block (0xDC bytes) */
extern u8 D_803A66B0[];         /* coin options sub-block (+0x28) */
extern u8 D_803A66BB[];         /* game options sub-block (+0x33) */
extern u8 D_803A675C[];         /* JVS options sub-block (+0xD4) */
extern s16 D_803A6760[];        /* region code (+0xD8) */

s32 ClearImage2(s16 *rect, s32 r, s32 g, s32 b);
s32 DrawSync(s32 mode);
s32 ResetGraph(s32 mode);

typedef struct {
    u8 pad0[6];
    u8 value;     /* +0x06: active default value */
    u8 mode1;     /* +0x07: mode 1 (default) */
    u8 mode2;     /* +0x08: mode 2 */
    u8 mode3;     /* +0x09: mode 3 */
    u8 mode4;     /* +0x0A: mode 4 */
} OptionEntry;

s32 eeprom_write(s32 dst, void *src, s32 len)
{
    u16 *d = (u16 *)dst;
    const u8 *s = (const u8 *)src;
    s32 i;
    for (i = 0; i < len; i++)
        d[i] = s[i];
    card_dirty = 1;
    return 0;
}

void halfwords_to_bytes(u8 *dst, u32 src, s32 len)
{
    const u16 *s = (const u16 *)src;
    s32 i;
    for (i = 0; i < len; i++)
        dst[i] = (u8)s[i];
}

static void apply_defaults_table(u8 *out, u32 *list, s32 mode)
{
    s32 i = 0;
    while (list[i] != 0) {
        OptionEntry *e = (OptionEntry *)list[i];
        u8 v = e->mode1;
        if (mode == 2)
            v = e->mode2;
        else if (mode == 3)
            v = e->mode3;
        else if (mode == 4)
            v = e->mode4;
        e->value = v;
        if (out)
            out[i] = v;
        i++;
    }
}

static void copy_region_code(void)
{
    u8 *dst = D_803A6668;
    const u8 *src = D_801933DC;
    u16 code = *(volatile u16 *)0x1FC201FE;
    s16 region;
    u8 digit;

    while (*src != 0)
        *dst++ = *src++;

    switch (code) {
    case 0xFFFF: digit = '1'; region = 1; break;
    case 0xFE00: digit = '2'; region = 2; break;
    case 0xFD01: digit = '3'; region = 3; break;
    case 0xFC02: digit = '4'; region = 4; break;
    default:     digit = '0'; region = 0; break;
    }
    *dst++ = digit;
    *dst = 0;
    D_803A6760[0] = region;
}

void io_board_init(s32 arg0, s8 *arg1, s32 arg2, s16 arg3)
{
    u32 *p;
    s32 i, mode;
    s16 rect[4];
    (void)arg0;
    (void)arg1;

    /* Work buffer and global status flags */
    D_80243D34 = (u32)arg2;
    D_80243D10 = (u32)arg2 + 0xA000;
    D_80243D50 = 0;
    D_80243D20 = 0;                     /* 8 on the arcade */
    D_80243D22 = 0;
    D_80243D08 = (D_801933D4[0] + D_801933D4[1] > 0x700) ? 1 : 0;
    D_80243D0A[0] = 0;
    D_80243CC0 = 0;
    D_80243D30[0] = 0;
    D_80243CF2 = 0;
    D_80243CF0 = 0;
    D_80243CDE = 1;
    D_80243CC2 = arg3;

    /* Zero the 64 KiB work buffer */
    p = (u32 *)D_80243D34;
    for (i = 0; i < 0x4000; i++)
        p[i] = 0;

    /* Partition RAM-backed EEPROM (eeprom[]) */
    D_80243D2C = (u32)eeprom;
    D_80243D44[0] = D_801933D4[0];
    D_80243CFC[0] = D_801933D4[1];
    D_80243CE8 = D_801933D4[2];
    D_80243D00 = D_80243D2C + 0x200;
    D_80243CD4 = D_80243D00 + D_80243D44[0] * 2;
    D_80243D48 = D_80243CD4 + D_80243CFC[0] * 2;

    /* Region and default settings block */
    copy_region_code();
    mode = D_803A6760[0];

    for (i = 0; i < 8; i++)
        D_803A6688[0x20 + i] = h8_ram[0x3030 + i];

    apply_defaults_table(D_803A66B0, D_80228894, mode);
    apply_defaults_table(D_803A66BB, D_80193880, mode);
    apply_defaults_table(D_803A675C, D_8022B034, mode);

    /* Default video settings and resolution */
    for (i = 0; i < 2; i++) {
        const u8 *src = D_801933EC + i * 16;
        u8 *dst = D_803A6688 + 0xB4 + i * 16;
        s32 k;
        for (k = 0; k < 16; k++)
            dst[k] = src[k];
    }
    D_803A6688[0xD4] = D_8019340C[7];
    if (mode == 2)
        D_803A6688[0xD4] = D_8019340C[8];
    else if (mode == 3)
        D_803A6688[0xD4] = D_8019340C[9];
    else if (mode == 4)
        D_803A6688[0xD4] = D_8019340C[10];

    /* Initialize game ADS and rankings areas */
    if (D_80242E64[0] != 0 && D_801939B8 != 0)
        ((void (*)(void))D_801939B8)();
    if (D_801939BC != 0)
        ((void (*)(void))D_801939BC)();

    D_803A66B0[8] = FREE_PLAY_DEFAULT;  /* read by credit_state_init */

    /* The save of the memory card, or the defaults, and read back */
    if (!port_card_load())
        eeprom_write((s32)D_80243D2C, D_803A6688, 0xDC);
    halfwords_to_bytes(D_803A6688, D_80243D2C, 0xDC);
    copy_region_code();

    D_80243D0C[0] = (D_803A675C[0] & 1) + 1;

    /* Initial VRAM clear (equivalent to gpu_vram_reset_clear) */
    ResetGraph(8);
    rect[0] = 0;
    rect[1] = 0;
    rect[2] = 0x400;
    rect[3] = 0x1E0;
    ClearImage2(rect, 0, 0, 0);
    DrawSync(0);
}

void test_printf(void)
{
    /* Text of the pages of the cabinet, which are not linked. */
}

/* Named by the table of the Test Mode (D_8022B088), which is never used. */
void clear_ads_eep(void) {}
void clear_ranking_eep(void) {}
void loop_settings_defaults_eep_save(void) {}
void clear_all_eep(void) {}

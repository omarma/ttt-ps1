/* Arcade program, 8012E3C8 to 8012F5B8: reads from the program ROM and its archives, display mode, end of a frame. */
#include "common.h"

/* Validates the source and the size, then copies in blocks of 128 KiB through the hardware DMA, returns dest (0 if
   refused). In the port, rom_read() does the read. */

#ifdef PORT_PS1
s32 rom_read_dma(u32 dest, u32 addr, s32 len, s32 mode)
{
    return rom_read(dest, addr, len, mode);
}
#else
s32 rom_read_dma(u32 dest, u32 addr, s32 len, s32 mode)
{
    s32 cat;
    s32 cat2;
    s32 chunk;
    u32 end;
    u32 ret;

    ret = dest;
    if (addr <= 0x37FFFFF) {
        cat = 0;
        goto c1;
    }
    if (addr - 0x04000000 <= 0x3FFFFF) {
        cat = 1;
        goto c1;
    }
    cat = -1;
    if ((s32)addr >= 0) {
        goto c1;
    }
    if (addr > 0x80FFFFFF) {
        goto c1;
    }
    cat = 2;
c1:
    if (cat == 2) {
        goto fail;
    }

    end = addr + len;
    if (end <= 0x37FFFFF) {
        cat2 = 0;
        goto c2;
    }
    if (end - 0x04000000 <= 0x3FFFFF) {
        cat2 = 1;
        goto c2;
    }
    cat2 = -1;
    if ((s32)end >= 0) {
        goto c2;
    }
    if (end > 0x80FFFFFF) {
        goto c2;
    }
    cat2 = 2;
c2:
    if (cat2 != 2) {
        goto go;
    }
fail:
    return 0;
go:

    addr &= 0xFFFFFFFC;
    len = (len + 3) & 0xFFFFFFFC;

    dma_callback_set_5(0);
    while (len != 0) {
        if (len <= 0x1FFFF) {
            chunk = len;
        } else {
            chunk = 0x20000;
        }
        (void)*(volatile u16 *)0x1FB80000;
        *(volatile u32 *)0x1FB00000 = addr;
        (void)*(volatile u32 *)0x1FB00000;
        *(volatile u16 *)0x1F700000 = 0;
        (void)*(volatile u16 *)0x1F700000;
        io_counter_write(1, 0x1F200000);
        io_counter_write(2, 0x211730FF);
        rom_dma_set_mode0(dest, chunk >> 2);
        (void)*(volatile u16 *)0x1FA00000;
        *(volatile u16 *)0x1F008000 = 0;
        while ((*(volatile u16 *)0x1FB00000 & 0x8000) == 0) {
        }
        len -= chunk;
        addr += chunk;
        dest += chunk;
    }
    return ret;
}
#endif

/* Same as rom_read_dma without waiting: the DMA callback clears the flag D_802430F0. mode == 1 (program ROM) sets
   the bit 0x8000 of the address register. */

void rom_read_dma_mode_flag_clear(void);

#ifdef PORT_PS1
s32 rom_read_dma_mode(u32 dest, u32 addr, s32 len, s32 mode)
{
    return rom_read(dest, addr, len, 1);
}
#else
s32 rom_read_dma_mode(u32 dest, u32 addr, s32 len, s32 mode)
{
    s32 cat;
    s32 cat2;
    s32 chunk;
    u32 end;
    u32 ret;
    s32 hi;
    s32 words;
    volatile u16 *reg;

    ret = dest;
    if (addr <= 0x37FFFFF) {
        cat = 0;
        goto c1;
    }
    if (addr - 0x04000000 <= 0x3FFFFF) {
        cat = 1;
        goto c1;
    }
    cat = -1;
    if ((s32)addr >= 0) {
        goto c1;
    }
    if (addr > 0x80FFFFFF) {
        goto c1;
    }
    cat = 2;
c1:
    if (cat == 2) {
        goto fail;
    }

    end = addr + len;
    if (end <= 0x37FFFFF) {
        cat2 = 0;
        goto c2;
    }
    if (end - 0x04000000 <= 0x3FFFFF) {
        cat2 = 1;
        goto c2;
    }
    cat2 = -1;
    if ((s32)end >= 0) {
        goto c2;
    }
    if (end > 0x80FFFFFF) {
        goto c2;
    }
    cat2 = 2;
c2:
    if (cat2 != 2) {
        goto go;
    }
fail:
    return 0;
go:

    addr &= 0xFFFFFFFC;
    len = (len + 3) & 0xFFFFFFFC;

    dma_callback_set_5(rom_read_dma_mode_flag_clear);
    D_802430F0 = 0;
    while (len != 0) {
        if (len <= 0x1FFFF) {
            chunk = len;
        } else {
            chunk = 0x20000;
        }
        reg = (volatile u16 *)0x1F700000;
        reg = (volatile u16 *)((u32)reg + (addr & 0xFFFC));
        hi = (s32)addr >> 16;
        words = chunk >> 2;
        D_802430F0 = 1;
        io_counter_write(1, 0x1F200000);
        io_counter_write(2, 0x261730FF);
        io_counter_write(3, 0x1536FF);
        if (mode == 1) {
            *reg = hi | 0x8000;
        } else {
            *reg = hi;
        }
        rom_dma_set_mode0(dest, words);
        *(volatile u16 *)0x1F008000 = 0;
        len -= chunk;
        addr += chunk;
        dest += chunk;
    }
    return ret;
}
#endif

/* address class: 0 = banked board space (< 0x3800000), 1 = 0x4000000-0x43FFFFF,
   2 = KSEG0 RAM (0x80000000-0x80FFFFFF), -1 = other */
static inline s32 addr_class_8012E7C4(u32 a)
{
    if (a <= 0x037FFFFFU) {
        return 0;
    }
    if ((u32)(a + 0xFC000000) <= 0x3FFFFFU) {
        return 1;
    }
    if ((s32)a >= 0) {
        return -1;
    }
    if (a <= 0x80FFFFFFU) {
        return 2;
    }
    return -1;
}

#ifndef PORT_PS1
/* Copy len bytes (rounded to whole words) as halfwords from a banked board address to dst, one 2 MiB bank at a time
   through the 0x1FA00000 window (bank select at 0x1F000000); returns dst, or 0 when the source start or end is not a
   banked address */
s32 rom_bank_copy(s32 arg0, u32 arg1, s32 arg2)
{
    s32 cls;
    u32 end;
    s32 bank;
    s32 cls2;
    s32 cls3;
    s32 chunk;
    s32 remaining;
    s32 count;
    u32 addr;
    u16 *src;
    s32 ret;
    u16 half;

    ret = arg0;
    if (arg1 <= 0x037FFFFFU) {
        cls = 0;
    } else {
        u32 lim = 0x3FFFFFU;

        cls = 1;
        if ((u32)(arg1 + 0xFC000000) > lim) {
            cls = -1;
            if ((s32)arg1 < 0) {
                if (arg1 <= 0x80FFFFFFU) {
                    cls = 2;
                }
            }
        }
    }
    if (cls != 0) {
        goto fail;
    }
    end = arg1 + arg2;
    if (end <= 0x037FFFFFU) {
        cls2 = 0;
    } else {
        u32 lim = 0x3FFFFFU;

        cls2 = 1;
        if ((u32)(end + 0xFC000000) > lim) {
            cls2 = -1;
            if ((s32)end < 0) {
                if (end <= 0x80FFFFFFU) {
                    cls2 = 2;
                }
            }
        }
    }
    if (cls2 != 0) {
fail:
        return 0;
    }
    addr = arg1 & ~3;
    remaining = (arg2 + (arg1 & 3) + 3) & ~3;
    arg0 &= ~3;
    if (remaining != 0) {
        do {
            /* stop the piece at the end of the 2 MiB bank */
            if ((addr & 0xFFE00000) == ((addr + remaining) & 0xFFE00000)) {
                chunk = remaining;
            } else {
                chunk = 0x200000 - (addr & 0x1FFFFC);
            }
            count = chunk >> 1;
            cls3 = addr_class_8012E7C4(addr);
            src = NULL;
            if (cls3 == 0) {
                bank = (s32)addr >> 21;
                *(volatile s16 *)0x1F000000 = bank;
                src = (u16 *)((addr & 0x1FFFFC) + 0x1FA00000);
            }
            if (count > 0) {
                do {
                    half = *src;
                    src++;
                    count -= 1;
                    *(u16 *)arg0 = half;
                    arg0 += 2;
                } while (count > 0);
            }
            remaining -= chunk;
            addr += chunk;
        } while (remaining != 0);
    }
    return ret;
}
#endif

/* Class of a 32-bit address: 0 = banked board space (up to 0x037FFFFF), 1 = 0x04000000 to 0x043FFFFF, 2 = RAM
   (0x80000000 to 0x80FFFFFF), -1 = other */
s32 coord_band_class(u32 arg0)
{
    if (arg0 <= 0x037FFFFFU) {
        return 0;
    }
    if (arg0 + 0xFC000000U <= 0x3FFFFFU) {
        return 1;
    }
    if ((s32)arg0 < 0) {
        if (arg0 <= 0x80FFFFFFU) {
            return 2;
        }
    }
    return -1;
}

void dma_callback_set_5(s32 a);

void dma_callback_5_clear(void)
{
    dma_callback_set_5(0);
}

/* Waits for the end of a program-ROM read (set by the DMA callback). */
s32 rom_read_wait(void)
{
    while (D_802430F0 != 0)
        ;
    return 0;
}

s32 rom_read_dma(u32 dest, u32 addr, s32 len, s32 mode);
s32 rom_read_dma_mode(u32 dest, u32 addr, s32 len, s32 mode);

s32 rom_read_sync(u32 dest, u32 addr, s32 len)
{
    s32 mode;
    s32 r;
    s32 n;
    u32 *s;
    u32 *d;

    if (addr < 0x03800000) {
        mode = 0;
    } else if (addr - 0x04000000 < 0x400000) {
        mode = 1;
    } else {
        mode = -1;
        if ((s32)addr < 0) {
            if (addr <= 0x80FFFFFF)
                mode = 2;
        }
    }

    switch (mode) {
    case 0:
        return rom_read_dma(dest, addr, len, 0);
    case 1:
        r = rom_read_dma_mode(dest, addr, len, 1);
        while (D_802430F0 != 0)
            ;
        return r;
    case 2:
        s = (u32 *)(addr & ~3);
        d = (u32 *)(dest & ~3);
        n = (len + (s32)(addr & 3) + 3) >> 2;
        while (n > 0) {
            *d++ = *s++;
            n--;
        }
        return (s32)(dest + (dest & 3));
    }
    return 0;
}

/* Clears the program-ROM read flag (end of a read, set by the DMA callback). */
void rom_read_dma_mode_flag_clear(void)
{
    D_802430F0 = 0;
}

void rom_read_dma_mode_flag_clear(void);
void dma_callback_set_5(s32 a);

void rom_read_dma_mode_callback_set(void)
{
    dma_callback_set_5((s32)rom_read_dma_mode_flag_clear);
    D_802430F0 = 0;
}

s32 rom_read_dma(u32 dest, u32 addr, s32 len, s32 mode);
s32 rom_read_dma_mode(u32 dest, u32 addr, s32 len, s32 mode);

s32 rom_read_async(u32 dest, u32 addr, s32 len)
{
    s32 mode;
    s32 n;
    u32 *s;
    u32 *d;

    if (addr < 0x03800000) {
        mode = 0;
    } else if (addr - 0x04000000 < 0x400000) {
        mode = 1;
    } else {
        mode = -1;
        if ((s32)addr < 0) {
            if (addr <= 0x80FFFFFF)
                mode = 2;
        }
    }

    switch (mode) {
    case 0:
        return rom_read_dma(dest, addr, len, 0);
    case 1:
        return rom_read_dma_mode(dest, addr, len, 1);
    case 2:
        s = (u32 *)(addr & ~3);
        d = (u32 *)(dest & ~3);
        n = (len + (s32)(addr & 3) + 3) >> 2;
        while (n > 0) {
            *d++ = *s++;
            n--;
        }
        return (s32)(dest + (dest & 3));
    }
    return 0;
}

s32 rom_read_sync(u32 dest, u32 addr, s32 len);

void archive_dir_init(void)
{
    Archive *a;
    ArchiveEntry *flat;
    s32 k;
    u32 *src;
    s32 cnt;
    s32 total;
    u32 base;
    u32 t;
    ArchiveEntry *e;
    u32 i;
    s32 n;
    s32 j;
    ArchiveEntry *start;

    if (D_802430F4 == 0) {
        a = archive_dir_rom;
        flat = (ArchiveEntry *)archive_dir;
        i = 0;
        do {
            k = 0;
            src = (u32 *)a->files;
            cnt = a->count;
            total = k;
            start = flat;
            for (; k < cnt; k++) {
                t = *src++;
                base = t;
                rom_read_sync((u32)&n, base, 4);
                e = flat;
                if (n != 0) {
                    rom_read_sync((u32)flat, base + 4, n * 8);
                    for (j = 0; j < n; j++) {
                        e->addr += base;
                        e++;
                    }
                }
                total += n;
                flat += n;
            }
            i++;
            D_802430F4 += total;
            a->files = start;
            a->count = total;
                        a++;
        } while (i < 37);
    }
}

s32 archive_file_count(u32 n)
{
    if (n >= 37)
        return 0;
    return archive_dir_rom[n].count;
}

s32 rom_read_sync(u32 dest, u32 addr, s32 len);

/* File idx of an archive (archive_dir_rom) read to dest. */
s32 archive_file_load(u32 dest, u32 archive, s32 idx)
{
    ArchiveEntry *e;
    if (archive < 37) {
        if (idx < archive_dir_rom[archive].count) {
            e = &archive_dir_rom[archive].files[idx];
            return rom_read_sync(dest, e->addr, e->size);
        }
        return 0;
    }
    return 0;
}

u32 archive_file_size_get(s32 idx, u32 archive)
{
    ArchiveEntry *e;
    if (archive >= 37)
        return 0;
    if (idx >= archive_dir_rom[archive].count)
        return 0;
    e = &archive_dir_rom[archive].files[idx];
    return e->size;
}

s32 rom_read_sync(u32 dest, u32 addr, s32 len);

u32 archive_file_load_size(s32 idx, u32 archive, u32 dest)
{
    ArchiveEntry *e;
    if (archive < 37) {
        if (idx < archive_dir_rom[archive].count) {
            e = &archive_dir_rom[archive].files[idx];
            rom_read_sync(dest, e->addr, e->size);
            return e->size;
        }
    }
    return 0;
}

s32 rom_read_sync(u32 dest, u32 addr, s32 len);

/* File idx of archives 3 and 4 taken as one list. */
s32 archive_pair_load(u32 dest, s32 idx)
{
    ArchiveEntry *e;
    s32 k = 3;
    if (idx >= archive_dir_rom[3].count) {
        k = 4;
        if ((idx -= archive_dir_rom[3].count) >= archive_dir_rom[4].count)
            return 0;
    }
    e = &archive_dir_rom[k].files[idx];
    return rom_read_sync(dest, e->addr, e->size);
}

void GsInitGraph(u16, u16, u16, s32, s32);
void GsInitGraph2(u16, u16, u16, s32, s32);
void GsDefDispBuff(s32, s32, s32, u16);
void GsInit3D(void);
void func_8018D2BC(u8 *);
void func_8018D3EC(s32, s32);
void func_8018D40C(s32);
void func_8018D41C(s32);
void func_8018D5BC(s32);
void func_8019054C(s32, s32);
void print_fonts_init(s32);

void display_mode_set(s32 arg0)
{
    struct Pk {
        u32 a;
        u32 b;
    } __attribute__((packed));
    struct Mode {
        struct Pk p;
        u16 w;
        u16 h;
        u16 c;
        u16 e;
    };
    struct Ot {
        s32 length;
        u8 *org;
        s32 offset;
        s32 point;
        void *tag;
    };
    DisplayMode *r;
    s32 t;
    s32 i;
    s32 k;

    if (D_80243570 == 0)
        arg0 &= 3;
#ifdef PORT_PS1
    port_display_reset();
#endif
    D_802438A8 = arg0;
    if (D_80243570 == 0)
        D_802434F2 = 1;
    else
        D_802434F2 = 0;

    r = display_modes + arg0 * 16;
    if (D_802430F8 == 0) {
        GsInitGraph(r->screen_w_maybe, r->screen_h_maybe, r->gs_mode_maybe, 1, 0);
        GsDefDispBuff(0, 0, 0, r->buf_y_maybe);
        GsInit3D();
        func_8018D2BC(r);
        D_802430F8 = 1;
    } else {
        if (AS(s16, r->screen_w_maybe) == 0x100) {
            GsInitGraph2(r->screen_w_maybe, r->screen_h_maybe, r->gs_mode_maybe, 1, 1);
            func_8018D2BC(r);
#ifdef PORT_PS1
            GsDefDispBuff(0, 0, 0, r->buf_y_maybe);     /* the PS1 has 512 lines of VRAM */
#else
            GsDefDispBuff(0, 0x200, 0, r->buf_y_maybe + 0x200);
#endif
        } else {
            GsInitGraph2(r->screen_w_maybe, r->screen_h_maybe, r->gs_mode_maybe, 1, 0);
            func_8018D2BC(r);
            GsDefDispBuff(0, 0, 0, r->buf_y_maybe);
        }
    }
    func_8019054C((s32)(r->screen_w_maybe << 16) >> 17,
                  (s32)(r->screen_h_maybe << 16) >> 17);
    func_8018D3EC(0, 0);

    k = 0x100;
    if (AS(s16, r->screen_w_maybe) == k) {
        D_803A81E8[0] = 3;
        D_803A81E8[2] = k;
        D_803A81E8[3] = 0xF0;
        D_803A81E8[1] = D_80243D22;
    } else {
#ifdef PORT_PS1
        D_803A81E8[0] = 0;      /* 8 puts the picture right of the middle of a television */
#else
        D_803A81E8[0] = 8;
#endif
        D_803A81E8[2] = k;
        D_803A81E8[3] = 0xF0;
        D_803A81E8[1] = D_80243D22;
    }

    if (arg0 < 4)
        arg0 += 4;
    *(struct Pk *)&D_802438B8 = ((struct Mode *)display_modes)[arg0].p;

    t = (AS(s16, r->buf_y_maybe) == 0);
    D_802438B0[0] = t;
    D_802438AC = (t == 0);
    print_fonts_init(t == 0);

    func_8018D5BC(D_802434B8);
    func_8018D40C(1000);
    func_8018D41C(10000);

    for (i = 0; i < 2; i++) {
        ((struct Ot *)D_80245D80)[i].length = 10;
        ((struct Ot *)D_80245D80)[i].org = ot_buffers + i * 0x1000;
    }
}

void ClearImage(s16 *rect, s32 r, s32 g, s32 b);
void ClearImage2(s16 *rect, s32 r, s32 g, s32 b);
void DrawSync(s32);

/* Clears to black the lines of the display buffer(s) that the mode uses, and those below */
void display_buffer_clear(void)
{
    s16 rect[4];
    DisplayMode *r;
    s32 i;
    s32 k;
    s32 y;
    s32 ty;

    s32 w;
    s32 t;
    s32 v;

    r = display_modes + D_802438A8 * 16;
    if (AS(s16, r->buf_y_maybe) == 0) {
        { s32 h; h = r->unk_002;
#ifdef PORT_PS1
        w = port_display_is_368() ? 368 : r->unk_004;
#else
        w = r->unk_004;
#endif
        if (h != 0) {
            rect[0] = 0;
            rect[1] = 0;
            rect[2] = w;
            rect[3] = h;
            ClearImage2(rect, 0, 0, 0);
        }
        }
        t = r->unk_002 + r->unk_006;
        v = 0x1E0 - t;
        if (v != 0) {
            rect[0] = 0;
            rect[1] = t;
            rect[2] = w;
            rect[3] = v;
            ClearImage2(rect, 0, 0, 0);
        }
    } else {
        i = 0;
        k = 0;
        do {
            y = k * 16;
            { s32 h; h = r->unk_002;
#ifdef PORT_PS1
            w = port_display_is_368() ? 368 : r->unk_004;
#else
            w = r->unk_004;
#endif
            if (h != 0) {
                rect[0] = 0;
                rect[1] = y;
                rect[2] = w;
                rect[3] = h;
                ClearImage(rect, 0, 0, 0);
            }
            }
            t = r->unk_002 + r->unk_006;
            v = 0xF0 - t;
            ty = t + y;
            if (v != 0) {
                rect[0] = 0;
                rect[1] = ty;
                rect[2] = w;
                rect[3] = v;
                ClearImage(rect, 0, 0, 0);
            }
            i++;
            k += 15;
        } while (i < 2);
    }
    DrawSync(0);
}

s32 GetRCnt(s32);

#ifndef PORT_PS1
s32 frame_time_up(void)
{
    s32 r;

    if (D_802430FC != 0) {
        r = GetRCnt(0xF2000001) >= 0x16;
    } else {
        r = 0;
    }
    return r;
}
#endif

void func_801867FC(s32);
void vsync_callback_set(void);
void dma_callback_5_clear(void);
s32 frame_stopwatch(s32 a0);
void game_rand(void);
void snd_poll_hw_ports(void);
s32 input_read(void);

void frame_end_wait(void)
{
    s32 v;

    func_801867FC(0);
    D_80243100 = 0;
    vsync_callback_set();
    dma_callback_5_clear();
    frame_stopwatch(1);
#ifdef PORT_PS1
    (void)v;
    port_frame_commit();
    do {
        pads_read_ahead();
        game_rand();
        lcg_seed = (lcg_seed + 1) * 69069;
    } while (!port_frame_free());
#else
    v = ot_current;
    D_802438C4 = 0;
    D_802438C8[0] = v;
    do {
        game_rand();
        lcg_seed = (lcg_seed + 1) * 69069;
    } while (D_802438C4 == 0);
#endif
    while (*(volatile u16 *)H8_RAM(0x3006) != 0) {
    }
#ifdef PORT_PS1
    fake_h8();
#else
    snd_poll_hw_ports();
#endif
#ifdef PORT_PS1
    port_watch_beat();
#endif
    input_read();
    *(volatile u16 *)H8_RAM(0x30F2) = 0;
}

void VSyncCallback(void (*f)(void));
void vsync_line23_set(void);

void vsync_callback_set(void)
{
#ifdef PORT_PS1
    port_watch_start();                 /* vsync_line23_set, then the watchdog (src/port/watchdog.c) */
#else
    VSyncCallback(vsync_line23_set);
#endif
}

void frame_end_clear(void)
{
    D_802438C4 = 0;
    D_80243100 = 0;
}

void draw_lock_set(s32 a0)
{
    if (a0 != 0) {
#ifdef PORT_PS1
        if (port_tag_quick)             /* nothing that a queued frame draws is written */
            return;
        port_frame_flush();
#endif
        D_80243100 += 1;
        return;
    }
    if (D_80243100 != 0)
        *(volatile s32 *)&D_80243100 -= 1;
}

s32 frame_stopwatch(s32 a0)
{
    s32 r;
    s32 t;

    switch (a0) {
    case 0:
        frame_stopwatch_lap = 0;
        *(s32 *)vsync_stamp = frame_counter_maybe;
        r = 0;
        break;
    case 1:
        t = *(s32 *)vsync_stamp;
        *(s32 *)vsync_stamp = frame_counter_maybe;
        frame_stopwatch_lap = frame_counter_maybe - t;
    default:
        r = *(s32 *)vsync_stamp;
        break;
    case 2:
        r = frame_counter_maybe - *(s32 *)vsync_stamp;
        break;
    case 3:
        r = frame_stopwatch_lap;
        break;
    }
    return r;
}

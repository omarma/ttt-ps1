/* Sound RAM as a store: the 512 KiB of the SPU, filled and read back by DMA channel 4 (anims_curves.c keeps there
 * the animations that find no room in main RAM or VRAM, cdrom.c its read-ahead, sounds.c its samples).
 *
 * Transfers are made of 64-byte blocks, as libspu makes them: a length is rounded up, so up to 60 bytes past the end
 * are read from the buffer (write) or written into it (read). Addresses are multiples of 8. The CD interrupt
 * (cdrom.c reads ahead into sound RAM from it) is masked during a transfer.
 *
 * Reads. Bits 24-27 of the SPU bus delay register (1F801014h) must be non-zero, else the first halfword of every
 * block comes back as FFFFh (psx-spx; emulators may not show it). The BIOS leaves 200931E1h there: a read sets
 * 220931E1h, as libspu does, and puts the old value back. This does not make the reads stable on every console:
 * every read is checked again, 256 bytes at a time, until two reads agree (spu_rereads counts the blocks read
 * again). From the fourth on, the end of the transfer to the GPU is awaited, since heavy drawing can disturb them
 * all; after RETRIES, spu_store_read returns 0 (spu_lost, spu_err_info = the address) and the caller takes its data
 * from the disc.
 *
 * Writes. When the DMA reports its end, the last 50-60 bytes are not in sound RAM yet, and leaving the write mode
 * before they are drops them: the old contents stay, the same on every read. Status bit 7 falls once data is in the
 * FIFO and rises 1150-2000 CPU cycles after the end of the DMA, when the last byte has landed; a short block can end
 * before it has fallen, so spu_drain() waits for 0, then 1. Bit 10 does not move during a write (psx-spx, STATX).
 * The waits are bounded, as an emulator may never move the bit (spu_drain_late counts the ends not seen).
 *
 * At boot spu_store_selftest() writes a pattern over 32 KiB of the CD rings, reads it back, then does the same with
 * its complement in 64-byte writes; at the first difference, a BLUE screen (watchdog.c): 1. pass << 24 | sector <<
 * 16 | byte offset, 2. the word written, 3. the word read, 4. words wrong in all, 5. spu_drain_late.
 *
 * The music (cdrom.c) reaches the SPU by the CD input: the SPU is not muted and its main volume is up from the boot
 * on (spu_sound_init).
 *
 * `spu_err`: 1 = the SPU did not take the transfer mode, 2 = the DMA did not end (spu_err_info = the address). */
#include "port.h"

extern u32 frame_vblanks;

#define SPU_ADDR        HW16(0x1F801DA6)
#define SPU_CTRL        HW16(0x1F801DAA)
#define SPU_XFER        HW16(0x1F801DAC)
#define SPU_STAT        HW16(0x1F801DAE)
#define DMA4_MADR       HW32(0x1F8010C0)
#define DMA4_BCR        HW32(0x1F8010C4)
#define DMA4_CHCR       HW32(0x1F8010C8)
#define DMA_DPCR        HW32(0x1F8010F0)
#define I_MASK          HW32(0x1F801074)
#define SPU_DELAY       HW32(0x1F801014)

#define SPU_ON          0xC001u             /* on, not muted, CD input heard, no reverb */
#define MUSIC_VOLUME    0x6000              /* 0x7FFF = as on the disc */

#define TIMEOUT         0x100000

#define CHECK           256u
#define RETRIES         64u
#define DRAIN_LOW       0x100               /* reads of the status: a console needs fewer than 50 */
#define DRAIN_HIGH      0x400

volatile u32 spu_err, spu_err_info, spu_rereads, spu_drain_late, spu_lost;
static u32 spu_check[(CHECK + 64u) / 4u];   /* a DMA writes up to 60 bytes past its length */

static void spu_fault(u32 code, u32 info)
{
    spu_err = code;
    spu_err_info = info;
    port_beacon(0xFFFF00);      /* cyan */
    for (;;)
        ;
}

/* Transfer mode in control bits 4-5 (0 stop, 2 DMA write, 3 DMA read), mirrored by the status once taken. */
static void spu_mode(u32 mode)
{
    s32 t = TIMEOUT;

    SPU_CTRL = (u16)(SPU_ON | mode << 4);
    while ((SPU_STAT & 0x30u) != mode << 4)
        if (--t < 0)
            spu_fault(1, mode);
}

/* After the DMA of a write: the end of the data reaches sound RAM. */
static void spu_drain(void)
{
    s32 t;

    for (t = DRAIN_LOW; t && (SPU_STAT & 0x80u); t--)
        ;
    for (t = DRAIN_HIGH; t && !(SPU_STAT & 0x80u); t--)
        ;
    if (t == 0)
        spu_drain_late++;
}

/* A write of spu_store_write_late() ends when the next transfer begins. 16 scanlines after a VBlank, its data has
 * landed. */
static u8 spu_late;
static u32 spu_late_vblank;

static void spu_late_end(void)
{
    s32 t = TIMEOUT;

    if (!spu_late)
        return;
    while (DMA4_CHCR & 0x01000000u)
        if (--t < 0)
            spu_fault(2, 0);
    if (frame_vblanks == spu_late_vblank || (frame_vblanks == spu_late_vblank + 1u && TIMER_VALUE(1) < 16u))
        spu_drain();
    spu_late = 0;
}

static void spu_dma_go(u32 addr, void *ram, u32 bytes, u32 mode, u32 chcr)
{
    spu_mode(0);
    SPU_XFER = 4;                       /* plain 16-bit writes into sound RAM */
    SPU_ADDR = (u16)(addr >> 3);
    spu_mode(mode);
    DMA_DPCR |= 0x000B0000u;            /* channel 4 on */
    DMA4_MADR = (u32)ram;
    DMA4_BCR = ((bytes + 63u) >> 6) << 16 | 16u;
    DMA4_CHCR = chcr;
}

static void spu_dma(u32 addr, void *ram, u32 bytes, u32 mode, u32 chcr)
{
    s32 t = TIMEOUT;
    u32 mask = I_MASK, delay = SPU_DELAY;

    if (bytes == 0)                     /* the DMA would take 0 blocks for 65,536 and run over the whole RAM */
        return;
    I_MASK = mask & ~4u;
    spu_late_end();
    if (mode == 3)
        SPU_DELAY = (delay & ~0x0F000000u) | 0x02000000u;
    spu_dma_go(addr, ram, bytes, mode, chcr);
    while (DMA4_CHCR & 0x01000000u)
        if (--t < 0)
            spu_fault(2, addr);
    if (mode == 2)
        spu_drain();
    spu_mode(0);
    SPU_DELAY = delay;
    I_MASK = mask;
}

void spu_store_write(u32 addr, const void *src, u32 bytes)
{
    spu_dma(addr, (void *)src, bytes, 2, 0x01000201u);
}

/* For the sounds played during the rounds (sounds.c): the end of the write is not waited for, src must stay as it is
 * until the next transfer; the read is not checked, a wrong word is a click. */
void spu_store_write_late(u32 addr, const void *src, u32 bytes)
{
    u32 mask = I_MASK;

    I_MASK = mask & ~4u;
    spu_late_end();
    spu_late = 1;
    spu_late_vblank = frame_vblanks;
    spu_dma_go(addr, (void *)src, bytes, 2, 0x01000201u);
    I_MASK = mask;
}

void spu_store_read_once(u32 addr, void *dst, u32 bytes)
{
    spu_dma(addr, dst, bytes, 3, 0x01000200u);
}

s32 spu_store_read(u32 addr, void *dst, u32 bytes)
{
    u8 *d = dst;
    u32 o, n, i, tries;
    s32 t;

    spu_dma(addr, dst, bytes, 3, 0x01000200u);
    for (o = 0; o < bytes; o += n) {
        n = bytes - o < CHECK ? bytes - o : CHECK;
        for (tries = 0;; tries++) {
            spu_dma(addr + o, spu_check, n, 3, 0x01000200u);
            if (!((u32)(d + o) & 3u)) {
                const u32 *a = (const u32 *)(d + o);

                for (i = 0; i < n / 4u && a[i] == spu_check[i]; i++)
                    ;
                i *= 4u;
            } else
                i = 0;
            for (; i < n && d[o + i] == ((u8 *)spu_check)[i]; i++)
                ;
            if (i == n)
                break;
            if (tries == RETRIES) {
                spu_lost++;
                spu_err_info = addr + o;
                return 0;
            }
            if (tries >= 3u)
                for (t = TIMEOUT / 16; (DMA2_CHCR & 0x01000000u) && t; t--)
                    ;
            spu_rereads++;
            for (i = 0; i < n; i++)     /* the last read, checked by the next one */
                d[o + i] = ((u8 *)spu_check)[i];
        }
    }
    return 1;
}

void spu_music_volume(s32 on)
{
    HW16(0x1F801DB0) = HW16(0x1F801DB2) = on ? MUSIC_VOLUME * sound_music / SOUND_LEVELS : 0;
}

/* Boot: whatever the BIOS or a loader left playing stops, then the main volume goes up. */
void spu_sound_init(void)
{
    u32 a;

    HW16(0x1F801D80) = HW16(0x1F801D82) = 0;            /* main */
    HW16(0x1F801D84) = HW16(0x1F801D86) = 0;            /* reverb */
    HW16(0x1F801DB4) = HW16(0x1F801DB6) = 0;            /* external input */
    spu_music_volume(0);
    for (a = 0x1F801C00; a < 0x1F801D80; a += 16u)      /* voices */
        HW16(a) = HW16(a + 2u) = 0;
    HW16(0x1F801D8C) = 0xFFFF;                          /* key off */
    HW16(0x1F801D8E) = 0xFF;
    for (a = 0x1F801D90; a < 0x1F801D9C; a += 2u)       /* pitch modulation, noise, reverb per voice */
        HW16(a) = 0;
    spu_mode(0);
    HW16(0x1F801D80) = HW16(0x1F801D82) = 0x3FFF;
}

#define TEST_SECTORS    16u

static u32 test_word(u32 i)
{
    return i * 0x9E3779B1u ^ i >> 7;
}

/* Boot, before the first disc read: the CD rings of sound RAM through spu_store_write and spu_store_read, as the
 * reader uses them; buf holds 2 KiB and 64 bytes. The complement in the second pass: a pattern left in sound RAM by
 * an earlier boot cannot hide a lost write. */
void spu_store_selftest(u32 *buf)
{
    u32 pass, s, i, w, at, flip, size, bad = 0, first = 0, want = 0, got = 0;

    for (pass = 0; pass < 2u; pass++) {
        flip = 0u - pass;
        size = pass ? 64u : 2048u;
        for (s = 0; s < TEST_SECTORS; s++) {
            for (i = 0; i < 512u; i++)
                buf[i] = test_word(s * 512u + i) ^ flip;
            for (at = 0; at < 2048u; at += size)
                spu_store_write(SPU_CD_BASE + s * 2048u + at, (u8 *)buf + at, size);
        }
        for (s = 0; s < TEST_SECTORS; s++) {
            spu_store_read(SPU_CD_BASE + s * 2048u, buf, 2048u);
            for (i = 0; i < 512u; i++) {
                w = test_word(s * 512u + i) ^ flip;
                if (buf[i] != w && bad++ == 0) {
                    first = pass << 24 | s << 16 | i * 4u;
                    want = w;
                    got = buf[i];
                }
            }
        }
    }
    if (bad)
        port_watch_report(0xC00000u, first, want, got, bad, spu_drain_late);
}

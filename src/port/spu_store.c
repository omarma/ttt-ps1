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
 * MiSTer's PSX core (probably the SuperStation One too); read in its source (spu.vhd), not seen on a console. The SPU
 * goes on filling the read FIFO after the end of the DMA, and leaving the read mode empties it only once: a halfword
 * still on its way lands after that and comes out first at the next read, which is then two bytes late from end to end.
 * It happens to a few reads in a hundred, and two such reads in a row can agree. When a block read again is the first
 * one two bytes late, spu_refill is set for good: from then on a read ends when status bit 7 has risen, the FIFO full
 * and nothing on its way. Not done elsewhere, it would add 30-60 us to every read.
 *
 * Writes. When the DMA reports its end, the last 50-60 bytes are not in sound RAM yet, and leaving the write mode
 * before they are drops them: the old contents stay, the same on every read. Status bit 7 falls once data is in the
 * FIFO and rises 1150-2000 CPU cycles after the end of the DMA, when the last byte has landed; a short block can end
 * before it has fallen, so spu_drain() waits for 0, then 1. Bit 10 does not move during a write (psx-spx, STATX).
 * The waits are bounded, as an emulator may never move the bit (spu_drain_late counts the ends not seen).
 *
 * At boot spu_store_selftest() writes a pattern over 32 KiB of the CD rings, reads it back, then does the same with
 * its complement in 64-byte writes. After a difference, all over again with every wait at its longest; if there is
 * still one, a BLUE screen (watchdog.c): 1. pass << 24 | sector << 16 | byte offset, 2. the word written, 3. the word
 * read, 4. words wrong in all, 5. spu_drain_late.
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
u32 spu_rewrites, spu_copy_max;             /* blocks written again; longest wait of spu_store_begun(), unit: 8 CPU cycles */
static u32 spu_check[(CHECK + 64u) / 4u];   /* a DMA writes up to 60 bytes past its length */

static void spu_fault(u32 code, u32 info)
{
    spu_err = code;
    spu_err_info = info;
    port_beacon(0xFFFF00);      /* cyan */
    for (;;)
        ;
}

/* Transfer mode in control bits 4-5 (0 stop, 2 DMA write, 3 DMA read), mirrored by the status once taken. A console
 * does it well within MODE_LATE readings, where libspu gives up. The PS1 emulator of the PSP takes the mode at once but
 * mirrors it up to 4 ms later, 30 times a sector: after such a late answer, MODE_SHORT readings are enough. Settled by
 * the end of spu_store_selftest(): from then on, a console always waits for the answer. */
#define MODE_LATE       3840
#define MODE_SHORT      64

static s32 mode_end;                    /* readings left when the wait ends; 0 = the whole TIMEOUT, -1 = for good */

static void spu_mode(u32 mode)
{
    s32 t = TIMEOUT;

    SPU_CTRL = (u16)(SPU_ON | mode << 4);
    while ((SPU_STAT & 0x30u) != mode << 4)
        if (--t <= mode_end) {
            if (t > 0)
                return;
            spu_fault(1, mode);
        }
    if (t < TIMEOUT - MODE_LATE && mode_end == 0)
        mode_end = TIMEOUT - MODE_SHORT;
}

/* After the DMA of a write: the end of the data reaches sound RAM. After a read (spu_refill): the FIFO is full. */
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

/* A write of spu_store_write_late() ends when the next transfer begins. Its data is known to have landed 2 ms after
 * its start, if the DMA was over by then: frame_vblanks moves at scanline 23, so that it tells nothing of the time
 * gone by. Timer 2 counts 8 CPU cycles and wraps every 15 ms, which at worst makes one wait
 * for nothing. */
#define LANDED          8192u
static u8 spu_late;
static u16 spu_late_start, spu_late_blocks;
static u32 spu_late_vblank;

static void spu_late_end(void)
{
    s32 t = TIMEOUT;
    u32 gone;

    if (!spu_late)
        return;
    while (DMA4_CHCR & 0x01000000u)
        if (--t < 0)
            spu_fault(2, 0);
    gone = (u16)(TIMER_VALUE(2) - spu_late_start);
    if (t != TIMEOUT || (gone < LANDED && frame_vblanks - spu_late_vblank < 2u))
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

static u8 spu_refill;                       /* the end of a read waits too (MiSTer's core) */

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
    if (mode == 2 || spu_refill)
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
 * until the next transfer. */
void spu_store_write_late(u32 addr, const void *src, u32 bytes)
{
    u32 mask = I_MASK;

    I_MASK = mask & ~4u;
    spu_late_end();
    spu_late = 1;
    spu_late_vblank = frame_vblanks;
    spu_late_start = TIMER_VALUE(2);
    spu_late_blocks = (u16)((bytes + 63u) >> 6);
    spu_dma_go(addr, (void *)src, bytes, 2, 0x01000201u);
    I_MASK = mask;
}

/* The first 64 bytes of the last late write (three blocks or more) are in sound RAM: a voice may start on them. The FIFO
 * of the SPU holds one block: when the second has gone in, the first has left. */
void spu_store_begun(void)
{
    u32 all = spu_late_blocks, gone;
    s32 t = TIMEOUT;

    if (!spu_late)
        return;
    while ((DMA4_CHCR & 0x01000000u) && (DMA4_BCR >> 16) + 2u > all)
        if (--t < 0)
            spu_fault(2, 0);
    gone = (u16)(TIMER_VALUE(2) - spu_late_start);
    if (gone > spu_copy_max)
        spu_copy_max = gone;
}

OVL_ATTRACT void OVL_ENTRY(spu_store_read_once)(u32 addr, void *dst, u32 bytes)
{
    spu_dma(addr, dst, bytes, 3, 0x01000200u);
}

/* A write that is read back, 256 bytes at a time, and made again where it differs (whole words). */
void spu_store_write_sure(u32 addr, const void *src, u32 bytes)
{
    const u32 *s = src;
    u32 o, n, i, tries;

    spu_store_write(addr, src, bytes);
    for (o = 0; o < bytes; o += CHECK, s += CHECK / 4u) {
        n = bytes - o < CHECK ? bytes - o : CHECK;
        for (tries = 0; tries < 8u; tries++) {
            spu_dma(addr + o, spu_check, n, 3, 0x01000200u);
            for (i = 0; i < n / 4u && s[i] == spu_check[i]; i++)
                ;
            if (i == n / 4u)
                break;
            if (tries & 1u) {           /* twice wrong: the write, not the read */
                spu_store_write(addr + o, s, n);
                spu_rewrites++;
            }
        }
    }
}

#define WORD_AT(p)      (((const struct { u32 w; } __attribute__((packed)) *)(p))->w)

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
            if (spu_check[1] == WORD_AT(d + o + 2) && spu_check[2] == WORD_AT(d + o + 6)
                && spu_check[1] != spu_check[2])
                spu_refill = 1;         /* two bytes late */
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
    if (bad && mode_end >= 0) {
        mode_end = -1;
        spu_refill = 1;
        spu_store_selftest(buf);
    } else if (bad)
        port_watch_report(0xC00000u, first, want, got, bad, spu_drain_late);
    else if (mode_end == 0)
        mode_end = -1;
}

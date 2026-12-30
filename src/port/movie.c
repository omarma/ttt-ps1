/* Movies of the attract, streamed from MOVIE.XA (installer/convert/movies.py, which describes the format).
 *
 * One continuous read brings the pictures and the title music: the drive sends the music to the SPU by itself, its
 * interrupt (cd_movie_isr, cdrom.c) puts the picture sectors in a ring. While the MDEC decodes picture n, column by
 * column, into RAM and the finished columns go to VRAM, the CPU expands the codes of picture n + 1: both take most
 * of a 1/30 s frame. No interrupt but the CD one: the columns are followed from the expansion loop (movie_pump).
 *
 * The clock is the disc: picture n is due (MOVIE_DELAY + n) x 5 sectors after the first one. A late game skips a
 * picture, an early one waits; the sound is never touched. A lost sector costs the pictures it holds.
 *
 * These sectors have no error correction: a scratched or badly burned disc gives wrong bytes without a word. One
 * wrong bit hardly shows in a rich picture, but turns the plain ones, at the cuts, green or purple. So each picture
 * ends with the averages of its last blocks: when they are not found, the picture before stays on the screen.
 *
 * Memory, idle during this scene: char_models = ring of sectors, moves_dyn = two pictures in MDEC words,
 * char_packets = decoded picture, then the tables of VIDEO.BIN. */
#include "port.h"
#include "ps1_asm.h"

#define MDEC_DATA       HW32(0x1F801820)
#define MDEC_CTRL       HW32(0x1F801824)
#define DMA_MADR(n)     HW32(0x1F801080 + 0x10 * (n))
#define DMA_BCR(n)      HW32(0x1F801084 + 0x10 * (n))
#define DMA_CHCR(n)     HW32(0x1F801088 + 0x10 * (n))
#define DMA_ENABLE      HW32(0x1F8010F0)
#define DMA_BUSY        0x01000000u

#define COLUMNS         16              /* of 16 x 240 pixels, 24 bits */
#define COLUMN_WORDS    2880u
#define PICTURE_BYTES   (COLUMNS * COLUMN_WORDS * 4u)
#define MACROBLOCKS     240
#define WORDS_MAX       0xF000u         /* bytes of a picture in MDEC words */
#define MOVIE_DELAY     12              /* DELAY of installer/convert/movies.py */
#define PER_PICTURE     5               /* sectors in 1/30 s */
#define RESTARTS        8u
#define SILENCE_MAX     3u              /* waits of 1 s in a row without the picture, then the read starts again */

struct movie_head {
    u32 magic;                          /* "VID1" */
    u16 film[2][4];                     /* first group of 8 sectors, last one, pictures, 0 */
    u8 pad[0x2C];
    u32 quant[32], dct[32];
    u16 size[2][848];                   /* words | quantiser << 13 */
    u8 pad2[0x180];
    u32 ac[4096];                       /* MDEC word << 16 | length | 0x20: 16 raw bits follow | 0x40: end of block */
    u8 dc[512];                         /* length << 4 | bits of the difference */
};

extern u8 char_packets[], char_models[];
extern s32 D_80243110;                  /* frames of the movie, for attract_title_update */
extern s32 ot_active_buffer;
void *OVL_ENTRY(moves_ps1_mdec_buf)(void);
s32 VSync(s32 mode);

#define HEAD ((const struct movie_head *)(char_packets + PICTURE_BYTES))

static struct {
    u16 *words[2];                      /* pictures in MDEC words: length in the first two halfwords */
    u32 lba;                            /* sector of the movie where the time is 0 */
    u32 sector, offset;                 /* start of the next picture in the stream */
    const u16 *size;
    s32 next, count;                    /* next picture to expand */
    s32 due;                            /* picture expanded and not shown yet, -1 = none */
    s32 column;                         /* column the MDEC gives, COLUMNS = all given */
    u8 side, restarts;
    u8 silence;                         /* waits in a row that did not bring the picture */
} mv;

u32 movie_shown, movie_skipped, movie_holes, movie_waits, movie_stalls;    /* counters */
u32 movie_late, movie_faults;       /* pictures the MDEC did not give, drive faults */
u32 movie_damaged;                  /* pictures left out because their data were wrong */
u32 movie_xa;                       /* pictures during which the drive plays XA << 16 | sound seen in the SPU */

OVL_ATTRACT static void mdec_send(const u32 *p, u32 command, u32 words)
{
    u32 k;

    /* a command written before the last one is over is lost: it reads the padding after the last column */
    for (k = 100000; (DMA_CHCR(0) & DMA_BUSY || MDEC_CTRL & 0x20000000u) && --k;)
        ;
    MDEC_DATA = command;
    DMA_MADR(0) = (u32)p;
    DMA_BCR(0) = words / 32u << 16 | 32u;
    DMA_CHCR(0) = 0x01000201u;
}

__attribute__((cold)) OVL_ATTRACT static void mdec_start(void)
{
    s32 k;

    DMA_CHCR(0) = 0;
    DMA_CHCR(1) = 0;
    MDEC_CTRL = 0x80000000u;            /* reset; on a console, a write that follows at once is lost (psx-spx) */
    for (k = 0; k < 8; k++)
        (void)MDEC_CTRL;
    MDEC_CTRL = 0x60000000u;            /* both DMA requests */
    for (k = 0; k < 8; k++)
        (void)MDEC_CTRL;
    DMA_ENABLE |= 0x88u;
    mdec_send(HEAD->quant, 0x40000001u, 32);
    mdec_send(HEAD->dct, 0x60000000u, 32);
    mv.column = COLUMNS;
}

/* Column c of the decoded picture to VRAM: lines 10 to 237, as the cabinet. */
OVL_ATTRACT static void column_upload(s32 c)
{
    RECT r;

    r.x = (s16)(c * 24);
    r.y = (s16)((ot_active_buffer & 1) * 240 + 10);
    r.w = 24;
    r.h = 228;
    LoadImage(&r, (u32 *)(char_packets + (u32)c * COLUMN_WORDS * 4u + 0x1E0u));
}

OVL_ATTRACT static void column_ask(void)
{
    if (mv.column < COLUMNS) {
        DMA_MADR(1) = (u32)char_packets + (u32)mv.column * COLUMN_WORDS * 4u;
        DMA_BCR(1) = COLUMN_WORDS / 32u << 16 | 32u;
        DMA_CHCR(1) = 0x01000200u;
    }
}

/* The column under way has come: to VRAM, and the next one is asked for. */
OVL_ATTRACT static void movie_pump(void)
{
    if (mv.column < COLUMNS && !(DMA_CHCR(1) & DMA_BUSY)) {
        column_upload(mv.column++);
        column_ask();
    }
}

/* Codes of a picture to MDEC words; 0 = damaged data. The stream goes on from the end of the ring to its start. */
OVL_ATTRACT static s32 movie_expand(const u16 *p, u32 quant, u16 *start)
{
    const u16 *ring = (const u16 *)char_models, *end = (const u16 *)(char_models + MOVIE_RING * MOVIE_BYTES);
    const u32 *ac = HEAD->ac;
    const u8 *dc = HEAD->dc;
    u16 *out = start + 2, *limit = (u16 *)((u8 *)start + WORDS_MAX);
    s32 last[3] = { 0, 0, 0 }, n = 16, m, b, good = 0;
    u32 w, t, e;

#define REFILL() do { if (n < 0) { w |= (u32)*p++ << (-n & 31); n += 16; if (p == end) p = ring; } } while (0)
    w = (u32)*p++ << 16;
    if (p == end)
        p = ring;
    w |= *p++;
    if (p == end)
        p = ring;
    quant <<= 10;
    for (m = 0; m < MACROBLOCKS; m++) {
        for (b = 0; b < 6; b++) {
            s32 *l = &last[b < 2 ? b : 2];

            t = dc[w >> 23];
            w <<= t >> 4;
            n -= (s32)(t >> 4);
            REFILL();
            t &= 15u;
            if (t) {
                s32 v = (s32)(w >> (32u - t));

                if (!(w >> 31))
                    v -= (1 << t) - 1;
                *l += v;
                w <<= t;
                n -= (s32)t;
                REFILL();
            }
            if (out >= limit)           /* damaged data */
                goto over;
            *out++ = (u16)(quant | (*l & 0x3FF));
            do {
                e = ac[w >> 20];
                w <<= e & 31u;
                n -= (s32)(e & 31u);
                REFILL();
                if (e & 0x20u) {
                    *out++ = (u16)(w >> 16);
                    w <<= 16;
                    n -= 16;
                    REFILL();
                } else
                    *out++ = (u16)(e >> 16);
            } while (!(e & 0x40u));
        }
        if (m % 15 == 14)
            movie_pump();
    }
    t = w >> 16;                        /* 01, then the last average of each kind */
    w <<= 16;
    n -= 16;
    REFILL();
    t = t << 16 | w >> 16;
    good = t == (1u << 30 | (last[0] & 0x3FFu) << 20 | (last[1] & 0x3FFu) << 10 | (last[2] & 0x3FFu));
over:
    while (((u32)(out - start) - 2u) & 63u)
        *out++ = 0xFE00;
    *(u32 *)start = (u32)(out - start - 2) / 2u;
    return good;
}

/* Expands the next picture that can still be shown in time, into the other buffer; mv.due = its number, or -1. */
OVL_ATTRACT static void movie_next(void)
{
    mv.due = -1;
    while (mv.next < mv.count) {
        s32 i = mv.next++, now;
        u32 s = mv.sector, o = mv.offset, last, t0 = (u32)VSync(-1);
        u32 bytes = (mv.size[i] & 0x1FFFu) * 4u;

        last = s;
        for (o += bytes; o > MOVIE_BYTES; o -= MOVIE_BYTES)     /* the sector of its last byte */
            last++;
        mv.sector = last;
        now = (s32)(movie_at - mv.lba);
        if (now > (MOVIE_DELAY + i + 1) * PER_PICTURE) {
            mv.offset = o;
            movie_skipped++;
            continue;
        }
        while (movie_have <= last && !movie_fault && (u32)VSync(-1) - t0 < 60u) {
            movie_stalls++;
            movie_pump();
        }
        if (movie_have <= last) {       /* the drive stopped */
            mv.offset = o;
            movie_holes++;
            return;
        }
        for (now = 0, bytes = s; bytes <= last; bytes++)
            now |= MOVIE_TAGS[bytes % MOVIE_RING] != bytes;
        if (now) {                      /* a sector is missing */
            mv.offset = o;
            movie_holes++;
            continue;
        }
        now = movie_expand((const u16 *)(char_models + s % MOVIE_RING * MOVIE_BYTES + mv.offset), mv.size[i] >> 13,
                           mv.words[mv.side ^ 1]);
        mv.offset = o;
        if (!now) {
            movie_damaged++;
            continue;
        }
        mv.side ^= 1;
        mv.due = i;
        return;
    }
}

/* For the service menu, where the sound of a silent console stops: the drive says that it plays (an emulator may
 * not), the SPU keeps what comes from it, before its volume, at the start of sound RAM. */
OVL_ATTRACT static void movie_listen(void)
{
    static u32 heard[32];               /* the DMA may write 60 bytes too many */
    u32 k, any = 0;

    movie_xa += (HW8(0x1F801800) >> 2 & 1u) << 16;
    if (movie_shown % 16u == 15u) {
        OVL_ENTRY(spu_store_read_once)(0, heard, 64);
        for (k = 0; k < 16; k++)
            any |= heard[k];
        movie_xa += any != 0;
    }
}

/* Starts movie `film`; returns the number of game frames it may last, 0 = not on the disc. movie_frame ends it. */
OVL_ATTRACT s32 OVL_ENTRY(movie_start)(s32 film)
{
    const struct movie_head *h = HEAD;
    u32 lba = cd_movie_file();
    s32 fd;

    if (lba == 0)
        return 0;
    port_frame_flush();
    DrawSync(0);
    fd = pc_open("ttt-video.bin", 0);
    pc_read(fd, sizeof(struct movie_head), char_packets + PICTURE_BYTES);
    if (h->magic != 0x31444956u)
        return 0;
    mv.words[0] = OVL_ENTRY(moves_ps1_mdec_buf)();
    mv.words[1] = mv.words[0] + 0x10000 / 2;
    mv.lba = lba + h->film[film][0] * 8u;
    mv.size = h->size[film];
    mv.count = h->film[film][2];
    mv.next = 0;
    mv.sector = mv.offset = 0;
    mv.due = -1;
    mv.side = mv.restarts = mv.silence = 0;
    movie_shown = movie_skipped = movie_holes = movie_waits = movie_stalls = 0;
    movie_late = movie_faults = movie_xa = movie_damaged = 0;
    mdec_start();
    movie_have = 0;
    for (fd = 0; fd < (s32)MOVIE_RING; fd++)
        MOVIE_TAGS[fd] = 0xFFFF;
    cd_movie_read(mv.lba);
    return 0x7FFFFFFF;
}

/* Once per game frame: the picture expanded last goes through the MDEC to the hidden buffer, the next one is expanded
 * meanwhile. Returns once the picture is in VRAM. */
OVL_ATTRACT s32 OVL_ENTRY(movie_frame)(void)
{
    s32 i, c;
    u32 t0 = (u32)VSync(-1), start = t0;
    u16 *words;

    if (!movie_on) {
        D_80243110 = 0;
        return 0;
    }
    movie_listen();
    if (movie_fault) {
        movie_faults++;
        if (mv.restarts++ >= RESTARTS) {
            cd_movie_stop();
            D_80243110 = 0;
            return 0;
        }
        cd_movie_read(movie_at + 1u);
        mv.silence = 0;
    }
    if (mv.due < 0)
        movie_next();
    i = mv.due;
    if (i < 0 && mv.next >= mv.count) {
        cd_movie_stop();
        D_80243110 = 0;                 /* attract_title_update goes on */
        return 0;
    }
    if (i < 0) {                        /* nothing to show: the last picture again, this buffer holds an older one */
        if (++mv.silence >= SILENCE_MAX) {      /* a lost interrupt: once more; a dead drive: twice, then the title */
            mv.restarts += RESTARTS / 2u;
            movie_fault = 1;
        }
        for (c = 0; c < COLUMNS && movie_shown; c++)    /* before the first one, both buffers are black */
            column_upload(c);
        DrawSync(0);
        return 1;
    }
    while ((s32)(movie_at - mv.lba) < (MOVIE_DELAY + i - 1) * PER_PICTURE && !movie_fault && (u32)VSync(-1) - t0 < 60u)
        movie_waits++;
    words = mv.words[mv.side];
    mdec_send((u32 *)words + 1, 0x30000000u | *(u32 *)words, *(u32 *)words);
    mv.column = 0;
    column_ask();
    movie_next();
    t0 = (u32)VSync(-1);
    while (mv.column < COLUMNS) {
        movie_pump();
        if ((u32)VSync(-1) - t0 > 8u) { /* damaged data: the MDEC wants more */
            movie_late++;
            mdec_start();
        }
    }
    DrawSync(0);
    while ((u32)VSync(-1) == start)     /* two VBlanks a picture: the swap comes with the next one */
        ;
    movie_shown++;
    mv.silence = 0;
    return 1;
}

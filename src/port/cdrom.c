/* CD-ROM reader: data, music and movies.
 *
 * The disc (installer/convert/disc.py) holds the program and its files under short names at the root of an ISO 9660
 * track (cd_name). The root directory is read once, at the first open. Sectors come whole but for the sync bytes
 * (2,340 bytes, mode 0x20): their header tells which one has come; the 2,048 data bytes are taken by DMA (channel 3)
 * into cd_sec.
 *
 * Read-ahead. Every sector read is kept in one of four rings of sound RAM (above SPU_CD_BASE, spu_store.c): one of
 * 40 sectors for the requests of 4 KiB and more (streams of the selection screen), three of 12 for the others, by
 * age. When a request is over, the drive goes on reading into the ring of the last sector taken, from the CD
 * interrupt (cd_isr, InterruptCallback of libetc), while the game runs, until the ring is full. A ring of the last
 * requests that is half empty is filled again (cd_kick). A request is served from the rings by DMA; a sector the
 * drive is about to deliver is awaited; any other is read from the drive at once, with the CD interrupt masked: a
 * request a little further on the disc drops the sectors before it instead of seeking (AHEAD), a sector the drive
 * has passed is sought again.
 *
 * Music (cd_music_step, once per frame): the stage tracks of MUSIC.XA (installer/convert/music.py), CD-XA 37.8 kHz
 * stereo at double speed, one sector in 8, which the drive sends to the SPU by itself: no RAM, no sound RAM, no CPU
 * time. It answers slot 0 of the sound requests as the H8 would (bit 14 = play, taken as bit 15 = playing; neither =
 * stop). A drive does one thing at a time: a request for data stops the music, which goes on from the same place
 * once the reader has been quiet for MUSIC_QUIET VBlanks. The commands go out one per frame, without waiting for
 * their answers. The drive reports data sectors only: those that follow each track mark its end, and the track
 * restarts at its loop sector; MUSIC_LATE VBlanks after the time it should have ended, it does so without them.
 *
 * `cd_err`: 1 = file not found on the disc (cd_err_info = name table index or 0xFF), 2 = drive error after retries
 * (info = LBA), 3 = a flag or a sector that never settles (info = command), 5 = the DMA of a sector did not end. The
 * game then stops with the whole screen in one colour (port_beacon), so that a console shows where: red = no answer,
 * magenta = read errors, white = file missing, orange = DMA. The boot shows blue (the program runs, boot.c), yellow
 * (first drive command), then green (disc directory read), before the game draws.
 *
 * The IRQ flags are read until two reads agree (psx-spx: a flag read while it changes may be wrong), the interrupt
 * line of the controller is always enabled (the CPU side stays masked in I_MASK while polling), every wait has a
 * limit.
 *
 * The time spent in the reader is counted with timer 2 (unused by the game), set to the system clock / 8 at the
 * first open: cd_ticks in total, cd_last_ticks for the last read, 4,233,600 per second. */
#include "port.h"
#include "ps1_asm.h"

extern u8 char_models[];
void sound_feed(void);                  /* sounds.c */

#define CD_STAT     (*(volatile u8 *)0x1F801800)    /* write: index, read: status */
#define CD_REG1     (*(volatile u8 *)0x1F801801)    /* index 0 write: command; read: response FIFO */
#define CD_REG2     (*(volatile u8 *)0x1F801802)    /* index 0 write: parameter FIFO; index 1 write: IRQ enable;
                                                     * read: data */
#define CD_REG3     (*(volatile u8 *)0x1F801803)    /* index 0 write: request; index 1: IRQ flags, written to
                                                     * acknowledge */
#define I_STAT      (*(volatile u32 *)0x1F801070)
#define I_MASK      (*(volatile u32 *)0x1F801074)
#define DMA3_MADR   (*(volatile u32 *)0x1F8010B0)
#define DMA3_BCR    (*(volatile u32 *)0x1F8010B4)
#define DMA3_CHCR   (*(volatile u32 *)0x1F8010B8)
#define DMA_DPCR    (*(volatile u32 *)0x1F8010F0)
#define DMA2_CHCR_  (*(volatile u32 *)0x1F8010A8)
#define GPU_GP0     (*(volatile u32 *)0x1F801810)
#define GPU_GP1     (*(volatile u32 *)0x1F801814)

#define ST_PARAM_EMPTY  0x08
#define ST_RESPONSE     0x20
#define ST_DATA         0x40
#define ST_BUSY         0x80

#define CMD_GETSTAT 0x01
#define CMD_SETLOC  0x02
#define CMD_READN   0x06
#define CMD_PAUSE   0x09
#define CMD_DEMUTE  0x0C
#define CMD_SETFILTER 0x0D
#define CMD_SETMODE 0x0E
#define CMD_GETLOCL 0x10
#define CMD_READS   0x1B

#define MODE_DATA   0xA0            /* double speed, 2,340-byte sectors (header first) */
#define MODE_XA     0xE8            /* the same, XA sectors of the filter to the SPU */

#define STAT_READ   0x20                /* first byte of the answer to a command */
#define STAT_SEEK   0x40

#define INT_DATA    1
#define INT_DONE    2
#define INT_ACK     3
#define INT_END     4
#define INT_ERROR   5

#define SECTOR      2048u
#define AHEAD       24u             /* sectors dropped rather than a seek: 6.7 ms each at double speed */
#define TIMEOUT     0x400000u       /* polls, far beyond the slowest seek */
#define TIMEOUT_IRQ (TIMEOUT / 4u)  /* about 2.4 s */
#define RETRIES     8
#define RINGS       4
#define BIG         40u             /* sectors of ring 0; the others have SMALL */
#define SMALL       12u
#define BIG_REQUEST 4096u

struct cd_file {
    u32 lba, size, pos;
};

/* File j: name given to pc_open (disc = 0) or name on the disc (disc = 1). "ttt-ovl" is a prefix: the end of the
 * name of the overlay file is not looked at. RANGE.BIN, MUSIC.XA and MOVIE.XA are never opened by the game: see
 * cd_pack(), cd_music_step() and cd_movie_read(). */
#define CD_NAMES 15
#define CD_MOVIE 12
#define CD_RANGE 9
#define CD_MUSIC 10
static const char *cd_name(s32 j, s32 disc)
{
    switch (j) {
    case 0: return disc ? "OVL.BIN" : "ttt-ovl";
    case 1: return disc ? "VIDEO.BIN" : "ttt-video.bin";
    case 2: return disc ? "MODELS.BIN" : "ttt-models.bin";
    case 3: return disc ? "MOVESET.BIN" : "ttt-moveset.bin";
    case 4: return disc ? "MOVES.BIN" : "ttt-moves.bin";
    case 5: return disc ? "ANIMC.BIN" : "ttt-animc.bin";
    case 6: return disc ? "ANIMS.BIN" : "ttt-anims.bin";
    case 7: return disc ? "MAINCPU.BIN" : "maincpu.bin";
    case 8: return disc ? "BANKED.BIN" : "ttt-banked.bin";
    case 9: return disc ? "RANGE.BIN" : "";
    case 10: return disc ? "MUSIC.XA" : "";
    case 11: return disc ? "FLOORS.BIN" : "ttt-floors.bin";
    case 12: return disc ? "MOVIE.XA" : "";
    case 13: return disc ? "CAMERA.BIN" : "ttt-camera.bin";
    default: return disc ? "SOUNDS.BIN" : "ttt-sounds.bin";
    }
}

static struct cd_file cd_files[CD_NAMES];
static s32 cd_ready;

/* Current pack of RANGE.BIN (cd_pack(), installer/convert/disc.py): copies of the pieces of files that a screen or a
 * fighter reads, one after the other in the order of reading. A read that falls whole inside a piece is made in the
 * copy, on the same bytes, without the seeks between the pieces; any other is made in its file. */
#define CD_RANGES 200
struct cd_pack {                        /* first sector of the pack, before the data */
    u32 n;
    u32 start[CD_RANGES];               /* file << 28 | offset */
    u16 words[CD_RANGES];
};
static struct cd_pack cd_table;
static u16 cd_packs[CD_PACKS];          /* sector in RANGE.BIN, 0 = none */
static u32 cd_pack_now = 0xFFFFFFFFu, cd_pack_base, cd_pack_at;     /* byte on the disc: first piece; last read */
u32 cd_ranged;                      /* reads made in RANGE.BIN */
static u8 cd_resp[8];
static u8 cd_sub[4];                /* subheader of the last sector: file, channel, submode, coding */

/* Counters and errors: service menu, or debugger. */
volatile u32 cd_err, cd_err_info;
u32 cd_reads, cd_sectors, cd_seeks, cd_retries, cd_ticks, cd_last_ticks;
u32 cd_ahead, cd_waits, cd_kicks, cd_stops;  /* sectors stored from the interrupt; sectors awaited; refills */
static volatile s32 cd_streaming;   /* the drive reads on (ReadN sent, no seek or pause since) */
static volatile s32 cd_fill = -1;   /* ring the interrupt fills, or -1 */
static s32 cd_last = -1;            /* ring of the last sector read at once */
static u32 cd_sec[SECTOR / 4];
static u32 cd_sec_lba;              /* what cd_sec holds */
static u32 cd_held;                 /* sound RAM below this address belongs to others (cd_rings_hold) */
static u32 cd_t0, cd_now, cd_clock_req;

/* sectors [lo, hi) of the disc; sector x in slot x % size; used = request count at the last use */
static volatile struct {
    u32 lo, hi, used;
} cd_rings[RINGS];

void *InterruptCallback(s32 irq, void (*f)(void));
static void cd_isr(void);
void cd_movie_isr(void);

/* Music. Tracks of requests 0x10 to 0x22, from sector 0 of MUSIC.XA: start, end, loop (in eighths: sector = 8 x value
 * + channel) and channel; end 0 = not on the disc; loop = end: played once. */
#define MUSIC_FIRST 0x10u
#define MUSIC_TRACKS 19u
#define MUSIC_QUIET 10u
#define MUSIC_LATE  150u             /* seek included */
#define MUSIC_ANSWER 120u           /* VBlanks before a command without an answer is given up */
#define MUSIC_START 120u            /* VBlanks before cd_music_start() goes on without the music */
enum { MUSIC_OFF, MUSIC_MODE, MUSIC_FILTER, MUSIC_LOC, MUSIC_READ, MUSIC_PLAY };

static struct {
    u16 start, end, loop, channel;
} music_tracks[MUSIC_TRACKS];
u32 music_ask;                      /* request to play, 0 = none */
u32 music_step;                     /* what comes next once music_wait has come; MUSIC_OFF: the drive is the reader's */
static u32 music_wait;              /* interrupt awaited after the last command, 0 = none */
static u32 music_sent, music_since; /* VBlanks of the last command, of the start of the read */
static u32 music_at;                /* sector to read from */
static s32 cd_xa;                   /* the drive is in MODE_XA */
static u32 cd_quiet;                /* VBlank of the last request for data */
u32 music_starts, music_loops, music_cuts, music_errors;

s32 VSync(s32 mode);

static u32 ring_size(s32 i)
{
    return i ? SMALL : BIG;
}

/* First byte of ring i in sound RAM. */
static u32 ring_base(s32 i)
{
    return SPU_CD_BASE + (i ? BIG + SMALL * (u32)(i - 1) : 0u) * SECTOR;
}

static u32 ring_addr(s32 i, u32 lba)
{
    return ring_base(i) + lba % ring_size(i) * SECTOR;
}

/* Called at least every 15 ms (the timer wraps at 65,536 ticks): every wait loop calls it. */
static void cd_clock(void)
{
    u32 t = TIMER_VALUE(2);

    cd_now += (t - cd_t0) & 0xFFFFu;
    cd_t0 = t;
}

/* Whole VRAM in one colour (0xBBGGRR) and the display on: seen on a console without any tool. */
void port_beacon(u32 bgr)
{
    u32 k, x;

    for (k = 0x100000; (DMA2_CHCR_ & 0x01000000u) && --k;)
        ;
    DMA2_CHCR_ = 0;
    GPU_GP1 = 0x01000000u;              /* command buffer reset */
    for (x = 0; x < 1024u; x += 512u) {
        for (k = 0x100000; !(GPU_GP1 & 0x04000000u) && --k;)
            ;
        GPU_GP0 = 0x02000000u | (bgr & 0xFFFFFFu);  /* fill 512 x 511 at (x, 0) */
        GPU_GP0 = x;
        GPU_GP0 = 0x01FFu << 16 | 0x200u;
    }
    GPU_GP1 = 0x03000000u;              /* display on */
}

static void cd_fault(u32 code, u32 info)
{
    static const u32 colour[6] = { 0x0080FF, 0xFFFFFF, 0xFF00FF, 0x0000FF, 0x0080FF, 0x0080FF };

    cd_err = code;
    cd_err_info = info;
    port_beacon(colour[code < 6u ? code : 0]);
    for (;;)
        ;
}

/* IRQ flags of the controller (index 1 selected), read until two reads agree. */
static u32 cd_flags(void)
{
    u32 a, b = CD_REG3 & 7u;

    do {
        a = b;
        b = CD_REG3 & 7u;
    } while (a != b);
    return a;
}

static void cd_ack(u32 flags)
{
    CD_STAT = 1;
    CD_REG3 = (u8)flags;
    I_STAT = ~4u;
}

/* Next controller interrupt (its type), its response bytes in cd_resp. An answer that never comes counts as an
 * error: the reader asks again from Setloc. late: longest wait in ticks of timer 2 (8 CPU cycles), 0 = TIMEOUT_IRQ. */
static u32 cd_irq(u32 late)
{
    u32 t, n = 0, k = TIMEOUT_IRQ, since;

    cd_clock();
    since = cd_now;
    CD_STAT = 1;
    while ((t = cd_flags()) == 0) {
        cd_clock();
        sound_feed();
        if (--k == 0 || (late && cd_now - since > late))
            return INT_ERROR;
    }
    while ((CD_STAT & ST_RESPONSE) && n < sizeof(cd_resp))
        cd_resp[n++] = CD_REG1;
    return t;
}

static void cd_send(u32 cmd, const u8 *param, u32 n)
{
    u32 k = TIMEOUT / 16u;          /* 0.6 s: a command that is never taken is written over */

    while ((CD_STAT & ST_BUSY) && --k)
        cd_clock();
    k = TIMEOUT;
    do {                            /* every pending flag, and the parameter FIFO; the drive takes a command */
        cd_ack(0x5F);               /* only once they read back clear (a sector may come in between) */
        CD_STAT = 1;
        if (--k == 0)
            cd_fault(3, 0x100 | cmd);
    } while (cd_flags());
    CD_STAT = 0;
    while (n--)
        CD_REG2 = *param++;
    CD_REG1 = (u8)cmd;
}

/* Command, then its interrupts up to `last` (INT_ACK or INT_DONE); data sectors in between are dropped. While the drive
 * reads, the acknowledge of a command can get lost (Setloc of a refill, seen in DuckStation: the load stopped for more
 * than 6 s): it comes within milliseconds, so the command is sent again after ACK_LATE. */
#define ACK_LATE    2116800u        /* 0.5 s */
#define ACK_TRIES   8u
u32 cd_resent;

static u32 cd_command(u32 cmd, const u8 *param, u32 n, u32 last)
{
    u32 t, tries, from;

    for (tries = last == INT_ACK ? ACK_TRIES : 1u;; cd_resent++) {
        cd_send(cmd, param, n);
        cd_clock();
        from = cd_now;
        do {
            t = cd_irq(last == INT_ACK ? ACK_LATE : 0);
            cd_ack(7);
            if (last == INT_ACK && t != last && cd_now - from > ACK_LATE)
                t = INT_ERROR;
        } while (t != INT_ERROR && t != last);
        /* an error that the drive reports comes at once */
        if (t == last || --tries == 0 || cd_now - from <= ACK_LATE)
            return t;
    }
}

static u8 bcd(u32 x)
{
    return (u8)(x / 10u * 16u + x % 10u);
}

static u32 unbcd(u32 b)
{
    return (b >> 4) * 10u + (b & 15u);
}

static void cd_msf(u32 lba, u8 *msf)
{
    u32 l = lba + 150u;

    msf[0] = bcd(l / 4500u);
    msf[1] = bcd(l / 75u % 60u);
    msf[2] = bcd(l % 75u);
}

/* Sector of MUSIC.XA -> LBA: field value v of the track asked for. */
static u32 music_lba(u32 v)
{
    return cd_files[CD_MUSIC].lba + v * 8u + music_tracks[music_ask - MUSIC_FIRST].channel;
}

/* The drive back to the reader: notes where the music was, pauses, data mode. CD interrupt masked. */
static void music_cut(void)
{
    static const u8 mode = MODE_DATA;
    u32 x, k, t;

    if (music_step == MUSIC_OFF && !cd_xa)
        return;
    for (k = TIMEOUT / 8u; music_wait && --k;) {        /* the answer to the last command first */
        CD_STAT = 1;
        t = cd_flags();
        if (t) {
            cd_ack(7);
            if (t == music_wait || t == INT_ERROR)
                music_wait = 0;
        }
        cd_clock();
    }
    music_wait = 0;
    if (music_step == MUSIC_PLAY && music_ask) {
        if (cd_command(CMD_GETLOCL, 0, 0, INT_ACK) == INT_ACK) {    /* fails during a seek: music_at stands */
            x = unbcd(cd_resp[0]) * 4500u + unbcd(cd_resp[1]) * 75u + unbcd(cd_resp[2]) - 150u;
            if (x >= music_lba(music_tracks[music_ask - MUSIC_FIRST].end))
                music_at = music_lba(music_tracks[music_ask - MUSIC_FIRST].loop);
            else if (x > music_at)
                music_at = x;
        }
        music_cuts++;
    }
    music_step = MUSIC_OFF;
    for (x = 0; x < 100u && cd_command(CMD_PAUSE, 0, 0, INT_DONE) != INT_DONE; x++)
        for (k = 0; k < 10000u; k++)                    /* refused during a seek: again a little later */
            cd_clock();
    cd_command(CMD_SETMODE, &mode, 1, INT_ACK);
    cd_xa = 0;
    cd_streaming = 0;
}

/* Setloc and ReadN: the drive seeks lba, then reads on until the next seek or pause. CD interrupt masked. */
static void cd_start(u32 lba)
{
    u8 msf[3];

    music_cut();
    cd_msf(lba, msf);
    cd_seeks++;
    cd_streaming = cd_command(CMD_SETLOC, msf, 3, INT_ACK) == INT_ACK
        && cd_command(CMD_READN, 0, 0, INT_ACK) == INT_ACK;
}

/* The sector flagged by INT_DATA: its LBA, from the header. */
static u32 cd_header(void)
{
    u32 x, i, k = TIMEOUT;

    CD_STAT = 0;
    CD_REG3 = 0;
    CD_REG3 = 0x80;                     /* want data: the FIFO now holds this sector */
    while (!(CD_STAT & ST_DATA))
        if (--k == 0)
            cd_fault(3, 0x300);
    x = unbcd(CD_REG2) * 4500u;
    x += unbcd(CD_REG2) * 75u;
    x += unbcd(CD_REG2);
    for (i = 3; i < 12; i++)            /* mode, subheader (twice) */
        cd_sub[i & 3u] = CD_REG2;
    return x - 150u;
}

/* After cd_header: the data into dst (or dropped), then the FIFO emptied and the sector acknowledged (only now:
 * the next sector would refill the FIFO under the reads). */
static void cd_take(void *dst, u32 words)
{
    u32 k = TIMEOUT;

    if (words) {
        DMA_DPCR |= 0x0000B000u;        /* channel 3 on */
        DMA3_MADR = (u32)dst;
        DMA3_BCR = 1u << 16 | words;
        DMA3_CHCR = 0x11000000u;
        while (DMA3_CHCR & 0x01000000u)
            if (--k == 0)
                cd_fault(5, 0);
    }
    CD_REG3 = 0;
    cd_ack(7);
}

static void cd_done(s32 take)
{
    cd_take(cd_sec, take ? SECTOR / 4u : 0u);
}

/* From the interrupt: no more filling. The drive is not paused (a command sent before the end of a pause, 64 ms
 * later, gets no answer): it reads on, unserved, and the CD interrupt is masked; the next ring is filled from a
 * seek. */
static void cd_stop(void)
{
    cd_fill = -1;
    I_MASK &= ~4u;
}

/* CD interrupt, while a ring is filled (cd_kick): the next sector of the ring goes to sound RAM. */
static void cd_isr(void)
{
    u32 t, x, h;
    s32 f = cd_fill;

    if (movie_on) {
        cd_movie_isr();
        return;
    }
    CD_STAT = 1;
    t = cd_flags();
    if (t == 0)
        return;
    if (t != INT_DATA || f < 0) {
        while (CD_STAT & ST_RESPONSE)
            (void)CD_REG1;
        cd_ack(7);
        if (t == INT_ERROR && f >= 0)
            cd_stop();
        return;
    }
    h = cd_rings[f].hi;
    x = cd_header();
    if (x != h) {
        cd_done(0);
        if (x > h || h - x > AHEAD) {   /* passed (a sector lost) or far behind: filled again later, from a seek */
            cd_stops++;
            cd_stop();
        }
        return;
    }
    cd_done(1);
    cd_sec_lba = x;
    spu_store_write(ring_addr(f, h), cd_sec, SECTOR);
    cd_rings[f].hi = h + 1u;
    cd_ahead++;
    cd_sectors++;
    if (h + 1u - cd_rings[f].lo >= ring_size(f))
        cd_stop();
}

/* Ring k filled by the CD interrupt, from the sector that comes from the drive, or from a seek. */
static void ring_fill(s32 k, s32 seek)
{
    if (seek) {                         /* Setloc, then ReadN without waiting: its answer comes after the seek */
        u8 msf[3];

        music_cut();
        cd_msf(cd_rings[k].hi, msf);
        cd_seeks++;
        cd_kicks++;
        if (cd_command(CMD_SETLOC, msf, 3, INT_ACK) != INT_ACK)
            return;
        cd_send(CMD_READN, 0, 0);
        cd_streaming = 1;
    }
    cd_fill = k;
    InterruptCallback(2, cd_isr);       /* again each time: the game may have reset the callbacks */
    CD_STAT = 1;
    CD_REG2 = 0x1F;                     /* the controller raises the CD interrupt */
    I_MASK |= 4u;
}

/* After a request: the drive goes on into the ring of the last sector read at once, or fills again a ring of the
 * last requests that is half empty. */
static void cd_kick(void)
{
    s32 i, k = -1, last = cd_last;

    cd_last = -1;
    if (cd_fill >= 0 || music_step != MUSIC_OFF)
        return;
    if (cd_streaming && last >= 0 && cd_rings[last].hi - cd_rings[last].lo < ring_size(last)) {
        ring_fill(last, 0);
        return;
    }
    for (i = 0; i < RINGS; i++)         /* the ring with the fewest sectors left */
        if (cd_rings[i].hi != 0 && cd_clock_req - cd_rings[i].used < 3u
            && 2u * (cd_rings[i].hi - cd_rings[i].lo) <= ring_size(i)
            && (k < 0 || cd_rings[i].hi - cd_rings[i].lo < cd_rings[k].hi - cd_rings[k].lo))
            k = i;
    if (k >= 0)
        ring_fill(k, 1);
}

/* n bytes of sound RAM at addr into dst, any alignment: whole 64-byte blocks straight, the rest through 64 bytes.
 * 0 if they cannot be read. */
static s32 spu_copy(u32 addr, u8 *dst, u32 n)
{
    u32 b[16], k, o, i;

    while (n) {
        if (!(addr & 7u) && !((u32)dst & 3u) && n >= 64u) {
            k = n & ~63u;
            if (!spu_store_read(addr, dst, k))
                return 0;
        } else {
            o = addr & 63u;             /* within the sector: the interrupt may be writing the next one */
            k = 64u - o < n ? 64u - o : n;
            if (!spu_store_read(addr - o, b, 64))
                return 0;
            for (i = 0; i < k; i++)
                dst[i] = ((u8 *)b)[o + i];
        }
        addr += k;
        dst += k;
        n -= k;
    }
    return 1;
}

static s32 ring_find(u32 lba)
{
    s32 i;

    for (i = 0; i < RINGS; i++)
        if (cd_rings[i].lo <= lba && lba < cd_rings[i].hi)
            return i;
    return -1;
}

/* Sounds take sound RAM up to `top` (sounds.c): the rings that start below are no longer used, 0 gives them back.
 * Without any ring, a sector goes straight from the drive to the request. */
void cd_rings_hold(u32 top)
{
    s32 i;

    if (top > SPU_CD_BASE && top > cd_held) {
        I_MASK &= ~4u;
        cd_fill = -1;                   /* the drive reads on, unserved */
        for (i = 0; i < RINGS; i++)
            if (ring_base(i) < top)
                cd_rings[i].lo = cd_rings[i].hi = cd_rings[i].used = 0;
    }
    cd_held = top;
}

/* Ring for a request that misses at lba: the one that ends there, ring 0 for a big request, else the oldest small;
 * -1 if the sounds hold them all. */
static s32 ring_new(u32 lba, u32 len, s32 *more)
{
    s32 i, k = RINGS - 1;

    if (ring_base(k) < cd_held)
        return -1;

    for (i = 0; i < RINGS; i++)
        if (cd_rings[i].hi == lba && lba != 0) {
            *more = i != 0;             /* a small stream goes on: its ring is filled at once */
            return i;
        }
    if (len >= BIG_REQUEST && ring_base(0) >= cd_held)
        k = 0;
    else
        for (i = 1; i < RINGS; i++)
            if (ring_base(i) >= cd_held && cd_rings[i].used < cd_rings[k].used)
                k = i;
    cd_rings[k].lo = cd_rings[k].hi = lba;
    return k;
}

/* Sector lba from the drive at once, into cd_sec. CD interrupt masked. */
static void cd_sector(u32 lba)
{
    s32 tries = RETRIES;
    u32 t, x;

    if (!cd_streaming)
        cd_start(lba);
    else {                              /* a sector flagged long ago: the next one may refill the FIFO at any */
        CD_STAT = 0;                    /* moment, so it is dropped and a fresh one awaited (6.7 ms to read it) */
        CD_REG3 = 0;
        cd_ack(7);
    }
    for (;;) {
        t = cd_streaming ? cd_irq(0) : INT_ERROR;
        if (t == INT_ACK || t == INT_DONE) {    /* late answers */
            cd_ack(7);
            continue;
        }
        if (t != INT_DATA) {            /* error: the same sector again, from Setloc */
            cd_ack(7);
            cd_retries++;
            if (--tries < 0)
                cd_fault(2, lba);
            cd_start(lba);
            continue;
        }
        x = cd_header();
        if (x == lba)
            break;
        cd_done(0);
        if (x > lba || lba - x > AHEAD) /* dropped; behind by more than AHEAD or passed: seek */
            cd_start(lba);
    }
    cd_done(1);
    cd_sec_lba = lba;
    cd_sectors++;
}

/* len bytes from byte `skip` of sector lba. */
static void cd_read_at(u32 lba, u32 skip, u32 len, u8 *dst)
{
    u32 total = len, n, k;
    s32 i, ring = -1, more = 0;

    cd_movie_stop();
    cd_reads++;
    cd_clock_req++;
    port_watch_beat();
    while (len) {
        n = SECTOR - skip < len ? SECTOR - skip : len;
        i = ring_find(lba);
        if (i < 0 && cd_fill >= 0) {    /* coming from the interrupt soon: awaited */
            s32 f = cd_fill;
            u32 h = cd_rings[f].hi;

            if (lba >= h && lba - h < ring_size(f) - 1u) {
                cd_rings[f].lo = h;     /* the request has gone past the older sectors */
                cd_waits++;
                for (k = TIMEOUT; cd_fill == f && cd_rings[f].hi <= lba && --k;) {
                    cd_clock();
                    sound_feed();
                }
                i = ring_find(lba);
            }
        }
        if (i >= 0 && spu_copy(ring_addr(i, lba) + skip, dst, n)) {
            if (cd_rings[i].lo < lba)
                cd_rings[i].lo = lba;   /* consumed: the slots before it may be filled again */
        } else if (i >= 0 || ring_base(RINGS - 1) < cd_held) {  /* unreadable ring, or no ring left */
            cd_stop();
            if (i >= 0)
                cd_rings[i].lo = cd_rings[i].hi = 0;
            if (cd_sec_lba != lba)
                cd_sector(lba);
            for (k = 0; k < n; k++)
                dst[k] = ((u8 *)cd_sec)[skip + k];
            i = RINGS;
        } else {
            I_MASK &= ~4u;              /* from here the drive is polled */
            cd_fill = -1;
            if (ring < 0 || cd_rings[ring].hi != lba)
                ring = ring_new(lba, total, &more);
            for (k = lba;; k++) {       /* the sector, then the rest of the ring of a small stream */
                cd_sector(k);
                if (cd_rings[ring].hi - cd_rings[ring].lo >= ring_size(ring))
                    cd_rings[ring].lo++;
                spu_store_write(ring_addr(ring, k), cd_sec, SECTOR);
                cd_rings[ring].hi = k + 1u;
                if (k == lba)
                    for (i = 0; i < (s32)n; i++)
                        dst[i] = ((u8 *)cd_sec)[skip + (u32)i];
                if (!more || len > n || cd_rings[ring].hi - cd_rings[ring].lo >= ring_size(ring))
                    break;
            }
            cd_last = i = ring;
        }
        if (i < RINGS)
            cd_rings[i].used = cd_clock_req;
        dst += n;
        len -= n;
        skip = 0;
        lba++;
    }
    cd_kick();
}

/* Attract movies (movie.c). The sectors of MOVIE.XA come in one read: the sound goes to the SPU, the picture sectors
 * (file 2 of the subheader, number in channel and coding) to their slot in the ring, whatever else is dropped. */
volatile s32 movie_on, movie_fault;
volatile u32 movie_at, movie_have;
static u32 movie_slot;                  /* movie_have % MOVIE_RING */

OVL_ATTRACT u32 OVL_ENTRY(cd_movie_file)(void)
{
    return cd_files[CD_MOVIE].lba;
}

/* From sector lba on, until cd_movie_stop: the interrupt counts the sectors. Also after a fault. */
OVL_ATTRACT void OVL_ENTRY(cd_movie_read)(u32 lba)
{
    static const u8 mode = MODE_XA, filter[2] = { 1, 0 };
    u8 msf[3];
    u32 k, x;

    I_MASK &= ~4u;
    movie_on = 0;
    cd_fill = -1;
    cd_last = -1;
    if (music_step != MUSIC_OFF)
        music_cut();
    for (x = 0; x < 100u && cd_command(CMD_PAUSE, 0, 0, INT_DONE) != INT_DONE; x++)
        for (k = 0; k < 10000u; k++)    /* refused during a seek: again a little later */
            cd_clock();
    cd_streaming = 0;
    cd_xa = 1;                          /* the reader sets its own mode again */
    music_ask = 0;
    cd_command(CMD_SETMODE, &mode, 1, INT_ACK);
    cd_command(CMD_SETFILTER, filter, 2, INT_ACK);
    cd_msf(lba, msf);
    cd_command(CMD_SETLOC, msf, 3, INT_ACK);
    movie_fault = cd_command(CMD_READS, 0, 0, INT_ACK) != INT_ACK;
    movie_at = lba;
    movie_slot = movie_have % MOVIE_RING;
    movie_on = 1;
    InterruptCallback(2, cd_isr);
    CD_STAT = 1;
    CD_REG2 = 0x1F;
    I_MASK |= 4u;
}

OVL_ATTRACT void OVL_ENTRY(cd_movie_isr)(void)
{
    u32 t, n, x;

    CD_STAT = 1;
    t = cd_flags();
    if (t == 0)
        return;
    if (t != INT_DATA) {
        while (CD_STAT & ST_RESPONSE)
            (void)CD_REG1;
        cd_ack(7);
        if (t == INT_ERROR || t == INT_END)
            movie_fault = 1;
        return;
    }
    /* the header may be read wrong too: a number too far from the last one is not believed */
    x = cd_header();
    movie_at = x - movie_at + 32u < 128u ? x : movie_at + 1u;
    n = cd_sub[1] | (u32)cd_sub[3] << 8;
    if (cd_sub[0] != 2 || n - movie_have >= 128u) {
        cd_done(0);
        return;
    }
    if (n != movie_have)                /* sectors missing */
        movie_slot = n % MOVIE_RING;
    MOVIE_TAGS[movie_slot] = (u16)n;
    cd_take(char_models + movie_slot * MOVIE_BYTES, MOVIE_BYTES / 4u);
    if (++movie_slot == MOVIE_RING)
        movie_slot = 0;
    movie_have = n + 1u;
}

/* At any moment, resident: every read of data and every change of overlay come through here. */
void cd_movie_stop(void)
{
    volatile u16 *slot = (volatile u16 *)(h8_ram + 0x100);

    if (!movie_on)
        return;
    I_MASK &= ~4u;
    movie_on = 0;
    HW32(0x1F801088) = 0;               /* MDEC in and out: their buffers go back to the game */
    HW32(0x1F801098) = 0;
    HW32(0x1F801824) = 0x80000000u;
    DrawSync(0);
    spu_music_volume(0);
    if (*slot & 0x8000u)                /* the music is over */
        *slot &= 0x0FFFu;
    music_cut();
}

static u32 rd32(const u8 *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24;
}

/* Sound of the drive to the SPU: left to left and right to right, or half of each to both. */
void sound_mono_set(void)
{
    u8 other = sound_mono ? 0x40 : 0, same = 0x80 - other;

    CD_STAT = 2;
    CD_REG2 = same;
    CD_REG3 = other;
    CD_STAT = 3;
    CD_REG1 = same;
    CD_REG2 = other;
    CD_REG3 = 0x20;                     /* taken now, XA not muted */
}

/* Root directory of the ISO 9660 track: lba and size of each name of cd_name(). */
static void cd_init(void)
{
    u8 *sec = port_scratch_lo();        /* idle at the first open (boot) */
    u32 root, size, o, k;
    s32 j;

    spu_sound_init();
    spu_store_selftest((u32 *)sec);     /* blue screen if sound RAM does not give back what was written */
    port_beacon(0x00FFFF);              /* yellow: first drive command */
    TIMER_MODE(2) = 0x200;
    I_MASK &= ~4u;                      /* polled: the CPU takes no CD interrupt */
    CD_STAT = 1;
    CD_REG2 = 0x1F;                     /* the controller's line stays on, as cd_kick leaves it */
    {
        static const u8 mode = MODE_DATA;
        cd_command(CMD_SETMODE, &mode, 1, INT_ACK);
    }
    cd_command(CMD_DEMUTE, 0, 0, INT_ACK);      /* as the library of Sony at each start: nothing else undoes a mute */
    sound_mono_set();
    cd_read_at(16, 156, 34, sec);       /* root directory record of the primary volume descriptor */
    root = rd32(sec + 2);
    size = rd32(sec + 10);
    for (k = 0; k < size; k += SECTOR) {
        cd_read_at(root + k / SECTOR, 0, SECTOR, sec);
        for (o = 0; o < SECTOR && sec[o]; o += sec[o]) {
            const u8 *name = sec + o + 33;
            u32 n = sec[o + 32];

            for (j = 0; j < CD_NAMES; j++) {
                const char *d = cd_name(j, 1);
                u32 i = 0;

                while (i < n && d[i] && name[i] == (u8)d[i])
                    i++;
                if (d[i] == 0 && (i == n || name[i] == ';')) {
                    cd_files[j].lba = rd32(sec + o + 2);
                    cd_files[j].size = rd32(sec + o + 10);
                }
            }
        }
    }
    if (cd_files[CD_RANGE].lba) {
        cd_read_at(cd_files[CD_RANGE].lba, 0, SECTOR, sec);
        if (rd32(sec) == 0x32474E52u && rd32(sec + 4) == CD_PACKS)      /* "RNG2" */
            for (k = 0; k < CD_PACKS; k++)
                cd_packs[k] = (u16)(sec[8 + 2 * k] | sec[9 + 2 * k] << 8);
    }
    if (cd_files[CD_MUSIC].lba) {
        cd_read_at(cd_files[CD_MUSIC].lba, 0, SECTOR, sec);
        if (rd32(sec) == 0x3153554Du)   /* "MUS1" */
            for (k = 0; k < sizeof(music_tracks) / 2u; k++)
                ((u16 *)music_tracks)[k] = (u16)(sec[4 + 2 * k] | sec[5 + 2 * k] << 8);
    }
    cd_ready = 1;
    port_beacon(0x00FF00);              /* green: disc directory read */
    sound_menu_load();
    cd_pack(CD_PACK_BOOT);
}

/* Disc position of bytes [pos, pos + len) of file fd: in the current pack if they fall whole inside a piece (the first
 * one after the last read, since a pack may hold a piece twice). */
static u32 cd_place(s32 fd, u32 pos, u32 len)
{
    u32 k, start, size, at = cd_pack_base, found = 0;

    for (k = 0; k < cd_table.n; k++, at += size) {
        start = cd_table.start[k] & 0x0FFFFFFFu;
        size = cd_table.words[k] * 4u;
        if (cd_table.start[k] >> 28 == (u32)fd && pos >= start && pos - start + len <= size) {
            if (found == 0 || at + pos - start >= cd_pack_at)
                found = at + pos - start;
            if (found >= cd_pack_at)
                break;
        }
    }
    if (found == 0)
        return cd_files[fd].lba * SECTOR + pos;
    cd_ranged++;
    cd_pack_at = found + len;
    return found;
}

/* The reads to come are those of pack n. Its table is read now, just before its data on the disc. */
void cd_pack(u32 n)
{
    if (n == cd_pack_now || n >= CD_PACKS)
        return;
    cd_pack_now = n;
    cd_table.n = 0;
    if (cd_packs[n] == 0)
        return;
    cd_files[CD_RANGE].pos = cd_packs[n] * SECTOR;
    cd_read(CD_RANGE, sizeof(cd_table), &cd_table);
    cd_pack_base = (cd_files[CD_RANGE].lba + cd_packs[n] + 1u) * SECTOR;
    cd_pack_at = 0;
}

s32 cd_open(const char *name)
{
    s32 j;

    if (!cd_ready)
        cd_init();
    for (j = 0; j < CD_NAMES; j++) {
        const char *h = cd_name(j, 0), *p = name;

        while (*h && *h == *p) {
            h++;
            p++;
        }
        if (*h == 0 && (*p == 0 || j == 0)) {
            if (cd_files[j].lba == 0)
                cd_fault(1, (u32)j);
            cd_files[j].pos = 0;
            return j;
        }
    }
    cd_fault(1, 0xFF);
    return -1;
}

void cd_seek(s32 fd, u32 offset)
{
    cd_files[fd].pos = offset;
}

void cd_read(s32 fd, u32 len, void *buf)
{
    struct cd_file *f = &cd_files[fd];
    u32 at = cd_place(fd, f->pos, len);

    cd_t0 = TIMER_VALUE(2);
    cd_now = 0;
    cd_read_at(at / SECTOR, at % SECTOR, len, buf);
    f->pos += len;
    cd_last_ticks = cd_now;
    cd_ticks += cd_now;
    cd_quiet = (u32)VSync(-1);
}

static void music_send(u32 cmd, const u8 *param, u32 n, u32 answer, u32 next)
{
    cd_send(cmd, param, n);
    music_wait = answer;
    music_step = next;
    music_sent = (u32)VSync(-1);
}

/* LBA of the data sector flagged by INT_DATA, 0 if it does not come (a bad sector). */
static u32 music_marker(void)
{
    u32 x = 0, k = 1000;

    CD_STAT = 0;
    CD_REG3 = 0;
    CD_REG3 = 0x80;
    while (!(CD_STAT & ST_DATA) && --k)
        ;
    if (k) {
        x = unbcd(CD_REG2) * 4500u;
        x += unbcd(CD_REG2) * 75u;
        x += unbcd(CD_REG2);
        x -= 150u;
    }
    CD_REG3 = 0;
    return x;
}

/* Once per frame (fake_h8.c). */
void cd_music_step(void)
{
    static const u8 mode = MODE_XA;
    volatile u16 *slot = (volatile u16 *)(h8_ram + 0x100);
    u32 v = *slot, now = (u32)VSync(-1), n = v & 0xFFFu, i = n - MUSIC_FIRST, t, again = 0;
    u8 p[3];

    if (!cd_ready)
        return;
    if (movie_on) {
        if (!(v & 0x4000u) || n == 0x22u) {     /* the title music comes with the movie */
            if (v & 0x4000u) {
                *slot = (u16)(0x8000u | n);
                spu_music_volume(1);
            } else if (!(v & 0x8000u))          /* stopped, or never asked for: no music in the attract */
                spu_music_volume(0);
            return;
        }
        cd_movie_stop();
    }
    if (v & 0x4000u) {
        if (i < MUSIC_TRACKS && music_tracks[i].end) {
            *slot = (u16)(0x8000u | n);
            music_ask = n;
            music_at = music_lba(music_tracks[i].start);
            if (music_step > MUSIC_FILTER)
                music_step = MUSIC_FILTER;
            spu_music_volume(1);
        } else {                        /* not on the disc: a jingle or nothing, over at once */
            *slot = (u16)n;
            music_ask = 0;
            sound_jingle(n);
        }
    } else if (!(v & 0x8000u))
        music_ask = 0;
    if (music_ask == 0)
        spu_music_volume(0);
    if (music_step == MUSIC_OFF && !music_wait) {
        if (music_ask == 0 || cd_fill >= 0 || now - cd_quiet < MUSIC_QUIET)
            return;
        I_MASK &= ~4u;                  /* polled from here */
        cd_streaming = 0;
        music_send(CMD_PAUSE, 0, 0, INT_DONE, MUSIC_MODE);
        return;
    }

    CD_STAT = 1;
    t = cd_flags();
    if (t == INT_DATA) {
        u32 x = music_marker();

        again = music_step == MUSIC_PLAY && !music_wait && music_ask
            && x >= music_lba(music_tracks[music_ask - MUSIC_FIRST].end);
    } else
        while (CD_STAT & ST_RESPONSE)
            (void)CD_REG1;
    if (t)
        cd_ack(7);
    if (t == INT_END)
        again = 1;
    if (t == INT_ERROR || (music_wait && now - music_sent > MUSIC_ANSWER)) {
        music_errors++;                 /* refused during a seek, bad sectors, open lid: from the pause again */
        music_wait = 0;
        music_step = music_ask ? MUSIC_OFF : MUSIC_PLAY;    /* a stop is asked again until it is taken */
        cd_quiet = now;
        cd_xa = 1;                      /* mode unknown: the reader sets its own again */
        return;
    }
    if (t && t == music_wait) {
        music_wait = 0;
        if (music_step == MUSIC_PLAY)
            music_since = now;
    }
    if (music_wait)
        return;
    if (music_ask == 0) {
        if (music_step != MUSIC_OFF)
            music_send(CMD_PAUSE, 0, 0, INT_DONE, MUSIC_OFF);
        return;
    }
    i = music_ask - MUSIC_FIRST;
    if (music_step == MUSIC_PLAY) {     /* 5 sectors every 2 VBlanks */
        if (!again && ((s32)(now - music_since) < (s32)MUSIC_LATE   /* < 0: a new video mode clears the count */
                       || music_at + (now - music_since - MUSIC_LATE) * 5u / 2u < music_lba(music_tracks[i].end)))
            return;
        if (music_tracks[i].loop == music_tracks[i].end) {      /* over: the slot says so, as the H8 does */
            *slot = (u16)music_ask;
            music_ask = 0;
            return;
        }
        music_loops++;
        music_at = music_lba(music_tracks[i].loop);
        music_step = MUSIC_LOC;
    }
    switch (music_step) {
    case MUSIC_MODE:
        cd_xa = 1;
        music_send(CMD_SETMODE, &mode, 1, INT_ACK, MUSIC_FILTER);
        break;
    case MUSIC_FILTER:
        p[0] = 1;
        p[1] = (u8)music_tracks[i].channel;
        music_send(CMD_SETFILTER, p, 2, INT_ACK, MUSIC_LOC);
        break;
    case MUSIC_LOC:
        cd_msf(music_at, p);
        music_send(CMD_SETLOC, p, 3, INT_ACK, MUSIC_READ);
        break;
    case MUSIC_READ:
        music_starts++;
        music_send(CMD_READS, 0, 0, INT_ACK, MUSIC_PLAY);
        break;
    }
}

/* The music comes with the first picture of the fight. As in Tekken 3 on PS1, the track is asked for once everything is
 * read, and what follows waits until the drive says that it reads and no longer seeks. */
void cd_music_start(void)
{
    u32 t, seen, now;

    if (music_step == MUSIC_PLAY || !(*(volatile u16 *)(h8_ram + 0x100) & 0xC000u))
        return;                         /* already there, or none (demo) */
    ovl_match_end();                    /* the last read of the loading */
    t = seen = (u32)VSync(-1);
    cd_stop();                          /* nothing more to read ahead */
    cd_quiet = t - MUSIC_QUIET;
    do {
        cd_music_step();
        now = (u32)VSync(-1);
        if (now != seen && music_step == MUSIC_PLAY && !music_wait) {
            seen = now;
            if (cd_command(CMD_GETSTAT, 0, 0, INT_ACK) == INT_ACK && (cd_resp[0] & (STAT_SEEK | STAT_READ)) == STAT_READ)
                return;
        }
    } while (music_ask && now - t < MUSIC_START);
}

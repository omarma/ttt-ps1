/* Hits, announcer, voices of the fighters and sounds of the menus: the direct sound channels of the arcade H8
 * driver, played by the SPU from sound RAM.
 *
 * The game writes a sample number in register 0x10 + k, a volume in register 1, 4 or 5, then 0x4100 + k in slot 0x14
 * + k. On the arcade board each of these requests plays one sample from end to end on one voice of its own, at a
 * constant volume. Voice k of the SPU does the same here, once per frame (sound_step, from fake_h8.c). The other
 * sequences the game asks for are recorded whole as one sample each, whatever the slot: laser of Devil and Angel
 * (slot 0x1B), thunder of a stage (0x1C, 0x1D: opposite signs left and right, as on the board), choice, cursor and
 * coin (0x15, 0x1E, 0x1F), jingles of a new player (slot 0, sound_jingle). A slot is answered as the H8 does: bit 14
 * taken as bit 15, cleared SLOT_FRAMES later, when a looped sample stops too. Channels 1 and 2 are the voices of the
 * players; with register 0xC set (cry of a knock-out, replay) the board plays the sample again twice, 22 and 45
 * frames later and much lower: SPU voices 8 and 9.
 *
 * Samples: ttt-sounds.bin (installer/convert/sounds.py; SOUNDS.BIN on the disc), in 2-bit codes, half as long as SPU
 * blocks. At the end of the loading of a match, sound_match_load() reads those that the four fighters can ask for
 * and puts them after the animations of the match (animc_spill_end), over the disc read-ahead (cd_rings_hold):
 * nothing is read during the rounds. The file holds the same bank several times, at lower and lower sampling rates:
 * the match takes the first one that fits, whole. sound_release() gives the rings back.
 *
 * Between the two come the camera tracks of the filmed throws of these fighters (camera.c): they too must not be
 * read during a round.
 *
 * Outside the matches, the animations' place holds the sounds of the menus (sound_menu_load: the beginning of the
 * file, read at boot and when a match is left), below the disc read-ahead.
 *
 * The SPU does not play 2-bit codes: each voice has a ring of 2 KiB, where stream_fill() writes 16 to 48 blocks at a
 * time, ahead of the playback, followed by a block that stops the voice if the next ones come too late. The position
 * of the playback is reckoned in VBlanks.
 *
 * On the console some matches had sounds cut short that an emulator plays whole. Nothing here trusts the SPU any more:
 * the samples are read back once written, the codes are read until two reads agree, a voice starts once its first
 * blocks have landed, and the level of its envelope tells every frame whether it still plays. A voice that is silent before
 * its end starts again from where it should be, SOUND_TRIES times at most. SYSTEM INFO shows what was met.
 *
 * Tables and buffers lie in the RAM of the simulated H8, where the game uses nothing between 0x600 and 0x2000. */
#include "port.h"
#include "ps1_asm.h"
#include "no_stage.h"

extern u8 char_select[], char_variants[], camera_scripts[];
extern u32 frame_vblanks;
extern volatile u32 spu_rereads;

#define HEADER          12288u          /* bytes before the samples */
#define UNIT            64u             /* sample positions and lengths in the file */
#define SPU_END         0x80000u
#define ALWAYS          0u              /* lists of the file: every match, by move table, by voice_id */
#define BY_TABLE        1u
#define BY_VOICE        36u
#define VOICES          42u
#define THUNDER_LIST    78u
#define THUNDER_STAGE   4
#define MENUS           0x24000u        /* bytes of the menu sounds, then the banks */
#define MENUS_AT        0x1000u         /* sound RAM */
#define SOUNDS_MAX      224u
#define CHANNELS        12u             /* slots 0x14 to 0x1F */
#define STREAMS         12u
#define ECHO            8u              /* voices of the two echoes */
#define JINGLE          7u
#define FIRST_SLOT      0x14u
#define SEQUENCE        0x3000u         /* sound numbers of the slots that name a sequence */
#define SLOT_FRAMES     255u
#define THUNDER_FRAMES  450u
#define SEQUENCE_VOLUME 304u            /* SEQUENCE_VOLUME of installer/convert/sounds.py */
#define VOLUME          30u             /* SPU volume per C352 volume unit: level of the hits against the music */

#define RING            128u            /* blocks */
#define RINGS_SIZE      (STREAMS * RING * 16u)
#define RINGS_AT        (SPU_END - RINGS_SIZE)          /* in a match */
#define FILL            32u             /* blocks written at once, at most: more than a frame of the fastest sound */

#define VOICE(k, r)     HW16(0x1F801C00u + 16u * (k) + (r))
#define KEY_ON          HW16(0x1F801D88)
#define KEY_OFF         HW16(0x1F801D8C)
#define H8_REG(r)       (*(volatile u16 *)(h8_ram + 0x200 + 2 * (r)))

struct entry {                          /* of the file */
    u16 id, pitch, at, units;           /* units 0: the same data as the earlier entry number `at` */
};
struct sound {                          /* in sound RAM; at: address / 8 */
    u16 id, pitch, at;
};
struct stream {
    u16 from;                           /* next codes in sound RAM (address / 8) */
    u16 first;                          /* its first codes */
    u16 id;
    u16 at;                             /* next block of the ring */
    u16 rate;                           /* 1/256 block played per VBlank */
    u8 state;
    u8 tries;                           /* starts again */
    s32 ahead;                          /* 1/256 block written and not played yet */
};
enum { IDLE, FILLING, WRITTEN };        /* WRITTEN: up to its end */
#define SOUND_TRIES     3u
#define STARTS          2u              /* sounds started in one frame, at most: each costs it 5 to 10 scanlines */
#define END_MARK        0xFFu           /* low half of the word after the last block */

#define sounds          ((struct sound *)(h8_ram + 0x600))      /* SOUNDS_MAX */
#define pairs           ((u16 *)(h8_ram + 0xC00))       /* 4 books x 256: four codes to four SPU samples */
#define codes           ((u32 *)(h8_ram + 0x1400))      /* FILL blocks of codes */
#define blocks          ((u32 *)(h8_ram + 0x1580))      /* FILL + 4 SPU blocks */

static struct stream streams[STREAMS];
static u32 rings_at;
static u16 sound_age[CHANNELS];         /* frames since the start, 0 = silent */
u8 sound_effects = SOUND_LEVELS, sound_music = SOUND_LEVELS, sound_mono;        /* service menu */
static u8 echo_age;
static u16 echo_id;
static u32 sound_vblanks;
u32 sound_count, sound_end, sound_bank, sound_dropped;      /* last match */
u32 sound_plays, sound_missing, sound_missing_id, sound_last_id;
/* SYSTEM INFO, since the boot; the voices, in the matches only. */
u32 sound_late;                         /* the blocks came too late */
u32 sound_mute_start, sound_mute;       /* silent when first looked at, silent before its end */
u32 sound_mute_last;                    /* the last one: id << 16 | blocks still to play */
u32 sound_again, sound_stopped, sound_replaced; /* started again; stopped by the game, or by another sound */
u32 sound_rereads, sound_bad;           /* codes read again (256 bytes); blocks that cannot be right, played as silence */
u32 sound_frame_max;                    /* VBlanks between two steps */
static u8 heard[STREAMS];
static u8 envelopes;                    /* the SPU does show the level of its envelopes */

void sound_release(void)
{
    u32 k;

    KEY_OFF = (1u << STREAMS) - 1u;
    for (k = 0; k < STREAMS; k++)
        streams[k].state = IDLE;
    echo_age = 0;
    sound_count = 0;
    camera_store = 0;
    cd_rings_hold(0);
}

/* C352 volume of channel k: 2 dB less for each 8 of the register (208, 149, 126, 106, 76, 39 for 0, 16, 24, 32, 48,
 * 80). The announcer's sequence is quieter; the voices do not follow their register. */
static u32 sound_volume(u32 k, u32 id)
{
    u32 v = k == 0 ? 135u : 208u, r = k == 0 ? H8_REG(1) : H8_REG(5u - (k & 1u));

    if (id >= SEQUENCE)
        return SEQUENCE_VOLUME;
    if (k == 1 || k == 2)
        return 107;
    for (r = r > 255u ? 32u : r >> 3; r; r--)
        v = v * 865u >> 10;
    return v;
}

static u32 in_match(void)
{
    return sound_count && rings_at == RINGS_AT;
}

/* n blocks of codes. Two reads can agree on the same mistake (a halfword too many at the start): the heads of the blocks,
 * which never reach 60 before the end mark, show it nearly always. */
static void codes_read(u32 from, u32 n)
{
    u32 r = spu_rereads, i, tries;

    for (tries = 0; tries < 6u; tries++) {
        (void)spu_store_read(from * 8u, codes, n * 8u);
        for (i = 0; i < 2u * n && (codes[i] >> 2 & 63u) < 60u; i += 2u)
            ;
        if (i == 2u * n || (codes[i] & 0xFFFFu) == END_MARK)
            break;
        sound_rereads++;
    }
    sound_rereads += spu_rereads - r;
}

/* The next n blocks of stream k (a multiple of 16, FILL at most), which do not run past the end of the ring. */
static void stream_fill(u32 k, u32 n)
{
    struct stream *s = &streams[k];
    u32 to = rings_at + (k * RING + s->at) * 16u, i;
    const u32 *c = codes;
    u32 *o = blocks;

    if (n > RING - s->at)
        n = RING - s->at;
    codes_read(s->from, n);
    for (i = 0; i < n; c += 2, o += 4, i++) {
        u32 a = c[0], b, h = a >> 2 & 63u;
        const u16 *t;

        if ((a & 0xFFFFu) == END_MARK) {        /* after the last block: how many to go back, 0 = the end */
            if (a >> 16 == 0)
                break;
            s->from -= (u16)(a >> 16);
            codes_read(s->from, n - i);
            c = codes;
            a = c[0];
            h = a >> 2 & 63u;
        }
        s->from++;
        if (h >= 60u) {
            sound_bad++;
            o[0] = 12;
            o[1] = o[2] = o[3] = 0;
            continue;
        }
        b = c[1];
        t = pairs + (a & 3u) * 256u;
        o[0] = h % 5u << 4 | h / 5u | (u32)t[a >> 8 & 255u] << 16;
        o[1] = t[a >> 16 & 255u] | (u32)t[a >> 24] << 16;
        o[2] = t[b & 255u] | (u32)t[b >> 8 & 255u] << 16;
        o[3] = t[b >> 16 & 255u] | (u32)t[b >> 24] << 16;
    }
    s->ahead += i * 256u;
    if (i < n)
        s->state = WRITTEN;
    for (; i < n + 4u; i++, o += 4) {   /* end of the sound, or of what is ready */
        o[0] = 0x100;
        o[1] = o[2] = o[3] = 0;
    }
    if (s->at == 0)
        blocks[0] |= 0x400;             /* the loop starts here */
    s->at += n;
    if (s->at < RING)
        spu_store_write_late(to, blocks, (n + 4u) * 16u);
    else {
        s->at = 0;
        if (s->state == FILLING)
            blocks[(n - 1u) * 4u] |= 0x300;     /* back to it */
        spu_store_write_late(to, blocks, n * 16u);
        spu_store_write_late(rings_at + k * RING * 16u, blocks + n * 4u, 64);
    }
}

/* Voice k plays from the start of its ring, which holds its next blocks. Returns its bit for KEY_ON. */
static u32 stream_go(u32 k)
{
    struct stream *s = &streams[k];

    s->at = 0;
    s->ahead = 0;
    s->state = FILLING;
    heard[k] = 0;
    stream_fill(k, FILL);
    return 1u << k;
}

/* Voice k is silent before the end of its sound: from where it should be, unless it keeps failing. */
static u32 stream_cut(u32 k)
{
    struct stream *s = &streams[k];
    u32 left = s->ahead > 0 ? (u32)s->ahead >> 8 : 0;

    if (in_match()) {
        if (s->ahead < 0)
            sound_late++;
        else if (heard[k])
            sound_mute++;
        else
            sound_mute_start++;
        sound_mute_last = (u32)s->id << 16 | left;
    }
    if (s->tries == SOUND_TRIES || s->ahead < -(s32)(6u * s->rate)) {   /* after a long stop its moment is gone */
        s->state = IDLE;
        return 0;
    }
    s->tries++;
    sound_again++;
    s->from = (u32)s->from - s->first > left ? s->from - left : s->first;
    return stream_go(k);
}

/* busy: a sound starts in this frame. Returns the voices to start again. */
static u32 streams_step(u32 busy)
{
    u32 k, n = frame_vblanks - sound_vblanks, on = 0;

    if (n == 0)
        return 0;
    sound_vblanks += n;
    if (in_match() && n > sound_frame_max)
        sound_frame_max = n;
    for (k = 0; k < STREAMS; k++) {
        struct stream *s = &streams[k];

        if (s->state == IDLE)
            continue;
        s->ahead -= (s32)(n * s->rate);
        if (VOICE(k, 12))
            heard[k] = envelopes = 1;
        else if (envelopes) {
            /* The start may be one VBlank older than reckoned, and a PAL console has 1 % fewer VBlanks a second. */
            if (s->state == FILLING || s->ahead > (s32)(s->rate + (heard[k] ? 16u : 2u) * 256u))
                on |= stream_cut(k);
            else
                s->state = IDLE;
            continue;
        }
        if (s->state == WRITTEN) {
            if (!envelopes && s->ahead < 0)
                s->state = IDLE;
        } else if (!envelopes && s->ahead < 0) {        /* the voice has stopped on the last block */
            s->state = IDLE;
            sound_late++;
        } else if (s->ahead <= (busy ? 3 * s->rate : (s32)(72u * 256u))) {      /* one per frame, unless it is urgent */
            stream_fill(k, FILL);
            busy = 1;
        }
    }
    return on;
}

/* From the wait loops of the disc reader (cd_irq, cd_read_at): no frame comes during a load, and the sound that began
 * it would stop at the end of its ring. */
void sound_feed(void)
{
    u32 on;

    on = streams_step(0);
    if (on) {
        spu_store_begun();
        KEY_ON = (u16)on;
    }
}

/* Sound `id` on SPU voice k. Returns 0 if it is not in sound RAM. */
static u32 sound_start(u32 k, u32 id, u32 volume)
{
    struct stream *s = &streams[k];
    u32 i, pitch;

    if (s->state != IDLE && s->ahead > (s32)(s->rate + 512u) && in_match())
        sound_replaced++;
    s->state = IDLE;
    for (i = 0; sounds[i].id != id; i++)
        if (i >= sound_count)
            return 0;
    if (i >= sound_count)
        return 0;
    pitch = sounds[i].pitch;
    VOICE(k, 0) = VOICE(k, 2) = 0;      /* the ring may still be playing */
    s->from = s->first = sounds[i].at;
    s->id = (u16)id;
    s->tries = 0;
    s->rate = (u16)(pitch * 421u >> 8); /* 44,100 / 4096 / 28 / 59.8 */
    (void)stream_go(k);
    VOICE(k, 6) = (u16)((rings_at + k * RING * 16u) >> 3);
    volume = volume * VOLUME * sound_effects / SOUND_LEVELS;
    VOICE(k, 2) = (u16)volume;
    if (id - (SEQUENCE | 0x121u) < 4u && !sound_mono)
        volume = 0u - volume & 0x7FFFu;
    VOICE(k, 0) = (u16)volume;
    VOICE(k, 4) = (u16)pitch;
    VOICE(k, 8) = 0x00FF;               /* full level at once, held (a faster decay halves it), 50 ms of release */
    VOICE(k, 10) = 0x1FCA;
    return 1u << k;
}

void sound_step(void)
{
    const volatile u32 *slots = (const volatile u32 *)(h8_ram + 0x100 + 2u * FIRST_SLOT);
    u32 k, on = 0, off = 0, starts = 0;

    for (k = 0; k < CHANNELS / 2u; k++)
        on |= slots[k];
    on = streams_step((on & 0x40004000u) != 0);
    if (echo_age) {
        echo_age++;
        if (echo_age == 1u + 22u)
            on |= sound_start(ECHO, echo_id, 25);
        else if (echo_age == 1u + 45u) {
            on |= sound_start(ECHO + 1u, echo_id, 9);
            echo_age = 0;
        }
    }
    for (k = 0; k < CHANNELS; k++) {
        volatile u16 *slot = (volatile u16 *)(h8_ram + 0x100) + FIRST_SLOT + k;
        u32 v = *slot, n = v & 0xFFFu, id, bit, to = k < 8u ? k : k < 10u ? k + 2u : k - 5u;     /* SPU voice */

        if (!(v & 0x4000u)) {
            if (sound_age[k] && (!(v & 0x8000u) || ++sound_age[k] == (to < 10u ? SLOT_FRAMES : THUNDER_FRAMES))) {
                off |= 1u << to;
                sound_age[k] = 0;
                if (streams[to].state != IDLE && in_match())
                    sound_stopped++;
                streams[to].state = IDLE;
                on &= ~(1u << to);
                *slot = (u16)n;
            }
            continue;
        }
        if (starts == STARTS)           /* the next frame will answer */
            continue;
        *slot = (u16)(0x8000u | n);
        sound_age[k] = 1;
        if (to - 5u < 2u)               /* two slots for this voice */
            sound_age[k < 8u ? k + 5u : to] = 0;
        id = n == 0x100u + k ? H8_REG(0x10u + k) : SEQUENCE | n;
        bit = sound_start(to, id, sound_volume(k, id));
        if (bit == 0) {
            off |= 1u << to;
            on &= ~(1u << to);
            if (id != 0x105u && sound_count) {  /* 0x105: silence */
                sound_missing++;
                sound_missing_id = id;
            }
            continue;
        }
        on |= bit;
        starts++;
        sound_plays++;
        sound_last_id = id;
        if ((k == 1 || k == 2) && H8_REG(0xC)) {
            echo_id = (u16)id;
            echo_age = 1;
        }
    }
    if (off & ~on)
        KEY_OFF = (u16)(off & ~on);
    if (on) {
        spu_store_begun();
        KEY_ON = (u16)on;
    }
}

/* Slot 0 (cd_music_step): a sequence that is not a track of the disc. */
void sound_jingle(u32 n)
{
    u32 bit = sound_start(JINGLE, SEQUENCE | n, SEQUENCE_VOLUME);

    if (bit) {
        sound_plays++;
        sound_last_id = SEQUENCE | n;
        spu_store_begun();
        KEY_ON = (u16)bit;
    }
}

/* Books of the encoder: -7 -2 2 7, -6 -1 1 6, -5 -2 2 5, -6 0 1 6. */
static void sound_ready(u32 rings, u32 count)
{
    u32 i, j;

    for (i = 0; i < 1024u; i++) {
        u32 book = i >> 9 ? i >> 8 & 1u ? 0x610Au : 0x52EBu : i >> 8 ? 0x61FAu : 0x72E9u, pair = 0;

        for (j = 0; j < 8u; j += 2u)
            pair |= (book >> (i >> j & 3u) * 4u & 15u) << 2u * j;
        pairs[i] = (u16)pair;
    }
    rings_at = rings;
    sound_vblanks = frame_vblanks;
    sound_count = count;
}

/* Boot and end of a match: no animation is in sound RAM, the scratch buffer is free. */
void sound_menu_load(void)
{
    u32 *buf = (u32 *)port_scratch_lo(), n, i, at, end;
    const u16 *e = (const u16 *)(buf + 2);
    s32 fd = pc_open("ttt-sounds.bin", 0);

    sound_release();
    pc_lseek(fd, 0, 0);
    pc_read(fd, 2048, buf);
    n = ((u16 *)buf)[2];
    end = MENUS_AT + ((u16 *)buf)[3] * UNIT;
    for (i = 0; i < n; i++, e += 3) {
        sounds[i].id = e[0];
        sounds[i].pitch = e[1];
        sounds[i].at = (u16)((MENUS_AT + e[2] * UNIT) >> 3);
    }
    for (at = MENUS_AT; at < end; at += 32768u) {
        u32 len = end - at < 32768u ? end - at : 32768u;

        pc_read(fd, len, buf);
        spu_store_write(at, buf, len);
    }
    sound_ready(SPU_CD_BASE - RINGS_SIZE, n);
}

u32 sound_menu_id(u32 i)
{
    return i < sound_count ? sounds[i].id : 0;
}

struct run {                            /* neighbours in the file and in sound RAM are read together */
    s32 fd;
    u32 *data;
    u32 bank, file, units, to;
};

static OVL_MATCH void run_end(struct run *r)
{
    if (r->units) {
        pc_lseek(r->fd, r->bank + HEADER + r->file * UNIT, 0);
        pc_read(r->fd, r->units * UNIT, r->data);
        cd_rings_hold(r->to + r->units * UNIT);
        spu_store_write_sure(r->to, r->data, r->units * UNIT);
    }
    r->units = 0;
}

/* Returns the sound RAM address after the data. */
static OVL_MATCH u32 run_add(struct run *r, u32 file, u32 units, u32 to)
{
    if (r->file + r->units != file || r->to + r->units * UNIT != to || (r->units + units) * UNIT > 65536u)
        run_end(r);
    if (r->units == 0) {
        r->file = file;
        r->to = to;
    }
    r->units += units;
    return to + units * UNIT;
}

#define DIR_UNITS       ((CAM_TRACKS + 1u) * 2u / UNIT + 1u)    /* starts of the tracks, at the head of the file */

struct cam_step {
    u16 flags;
    s16 chance, value[2];
};
struct cam_script {                     /* camera_scripts, by class of the move */
    const struct cam_step *steps;
    s16 count, pad[3];
};

/* Tracks that the moves of the four fighters can ask for, one bit each. Returns their size, directory included.
 * start: filled from the file. */
static OVL_MATCH u32 cameras_select(s32 fd, u16 *start, u32 *want)
{
    u32 kinds[10], n, i, j, units = DIR_UNITS;
    const u8 *m = moves_ps1_set_moves(&n);

    pc_lseek(fd, 0, 0);
    pc_read(fd, DIR_UNITS * UNIT, start);
    for (i = 0; i < 10u; i++)
        kinds[i] = 0;
    for (i = 0; i <= CAM_TRACKS / 32u; i++)
        want[i] = 0;
    for (; n; n--, m += 52) {
        i = *(const u32 *)(m + 0x24) >> 23;     /* class of the move (flags) */
        if (i < 0x128u)                 /* the others are played as class 0: no track */
            kinds[i >> 5] |= 1u << (i & 31u);
    }
    for (i = 0; i < 0x128u; i++) {
        const struct cam_script *s = (const struct cam_script *)camera_scripts + i;

        if (!(kinds[i >> 5] >> (i & 31u) & 1u))
            continue;
        for (j = 0; j < 2u * (u32)s->count; j++) {
            u32 k = (u32)s->steps[j >> 1].value[j & 1u] - 0x1Eu;    /* camera_seq_shot_index_get() */

            if (k < CAM_TRACKS && !(want[k >> 5] >> (k & 31u) & 1u)) {
                want[k >> 5] |= 1u << (k & 31u);
                units += (u32)(start[k + 1u] - start[k]);
            }
        }
    }
    return units;
}

/* Puts them at `at`, in `units` at most; a track without room stays in the file. Returns the address after them. */
static OVL_MATCH u32 cameras_load(s32 fd, u32 *data, u16 *start, const u32 *want, u32 at, u32 units)
{
    u32 k, n, base = at;
    struct run r;

    r.fd = fd;
    r.data = data;
    r.bank = 0u - HEADER;
    r.file = r.units = r.to = 0;
    at += DIR_UNITS * UNIT;
    for (k = 0; k < CAM_TRACKS; k++) {
        n = (u32)(start[k + 1u] - start[k]);
        if ((want[k >> 5] >> (k & 31u) & 1u) && at + n * UNIT <= base + units * UNIT) {
            n = run_add(&r, start[k], n, at);
            start[k] = (u16)((at - base) / UNIT);
            at = n;
        } else
            start[k] |= CAM_FILE;
    }
    run_end(&r);
    spu_store_write(base, start, DIR_UNITS * UNIT);
    camera_store = base;
    return at;
}

/* End of match_load(), and after a change of style of Mokujin: the scratch buffer is free. */
OVL_MATCH void OVL_ENTRY(sound_match_load)(void)
{
    u32 *buf = (u32 *)port_scratch_lo(), need[8], n, i, j, k, at = (animc_spill_end + UNIT - 1u) & ~(UNIT - 1u);
    const struct entry *e = (const struct entry *)(buf + 3), *v;
    const u16 *index;
    const u32 *list;
    u16 *place = (u16 *)(buf + HEADER / 4u);    /* sound RAM address / 8 of each entry, 0 = none */
    u32 who[4], size[4], want[CAM_TRACKS / 32u + 1u], cameras;
    u32 *data = buf + HEADER / 4u + 128u;
    u16 *cam = (u16 *)(data + 65536u / 4u);     /* port_scratch_hi() holds animations (anims_curves.c) */
    s32 left, cam_fd = pc_open("ttt-camera.bin", 0);
    struct run r;

#define NEEDED(i)       (need[(i) >> 5] >> ((i) & 31u) & 1u)
    sound_release();
    cd_rings_hold(at);                  /* no read-ahead over the animations of the match */
    cameras = cameras_select(cam_fd, cam, want);
    r.fd = pc_open("ttt-sounds.bin", 0);
    r.data = data;
    r.bank = MENUS;
    r.file = r.units = r.to = 0;
    for (sound_bank = 0;; sound_bank++, r.bank = buf[1]) {
        pc_lseek(r.fd, r.bank, 0);
        pc_read(r.fd, HEADER, buf);
        n = ((u16 *)buf)[4];
        v = e + n;
        index = (const u16 *)(v + ((u16 *)buf)[5]);
        list = (const u32 *)(((u32)(index + 2u * VOICES) + 3u) & ~3u);

        /* What the four fighters can ask for. */
        for (i = 0; i < 8u; i++)
            need[i] = list[ALWAYS * 8u + i] | (STAGE_SELECTOR() == THUNDER_STAGE ? list[THUNDER_LIST * 8u + i] : 0u);
        for (k = 0; k < match_places; k++)
            for (i = 0; i < 8u; i++)
                need[i] |= list[(BY_TABLE + match_tables[k]) * 8u + i];
        left = (s32)(RINGS_AT - at) / (s32)UNIT - (s32)cameras;
        for (k = 0; k < 4u; k++) {
            const s32 *sel = (const s32 *)char_select;
            u32 id = ((u8 **)char_variants)[sel[k] * 8 + (sel[4 + k] & 7)][8];

            for (i = 0; id < VOICES && i < 8u; i++)
                need[i] |= list[(BY_VOICE + id) * 8u + i];
            who[k] = id;
            size[k] = 0;
            for (j = 0; j < k && who[j] != id; j++)
                ;
            if (id >= VOICES || j < k)
                continue;
            for (i = 0; i < index[2u * id + 1u]; i++)
                size[k] += v[index[2u * id] + i].units;
            left -= (s32)size[k];
        }
        for (i = n; i-- > 0;)
            if (NEEDED(i)) {
                left -= e[i].units;
                if (e[i].units == 0 && !NEEDED(e[i].at))
                    need[e[i].at >> 5] |= 1u << (e[i].at & 31u);        /* earlier: still to come */
            }
        if (left >= 0 || buf[1] == 0)
            break;
    }

    if (left < 0)                       /* the sounds come first */
        cameras = (s32)cameras + left > (s32)DIR_UNITS ? cameras + (u32)left : DIR_UNITS;
    at = cameras_load(cam_fd, data, cam, want, at, cameras);

    sound_dropped = k = 0;
    for (i = 0; i < n; i++) {
        place[i] = 0;
        if (!NEEDED(i))
            continue;
        if (e[i].units == 0)
            place[i] = place[e[i].at];
        else if (at + e[i].units * UNIT <= RINGS_AT) {
            place[i] = (u16)(at >> 3);
            at = run_add(&r, e[i].at, e[i].units, at);
        }
        if (place[i] == 0) {            /* the last bank always fits */
            sound_dropped++;
            continue;
        }
        sounds[k].id = e[i].id;
        sounds[k].pitch = e[i].pitch;
        sounds[k++].at = place[i];
    }
    for (j = 0; j < 4u; j++) {
        const struct entry *w = v + index[2u * who[j]];

        if (size[j] == 0)
            continue;
        for (i = 0; i < index[2u * who[j] + 1u]; i++, w++) {
            if (at + w->units * UNIT > RINGS_AT || k == SOUNDS_MAX) {
                sound_dropped++;
                continue;
            }
            sounds[k].id = w->id;
            sounds[k].pitch = w->pitch;
            sounds[k++].at = (u16)(at >> 3);
            at = run_add(&r, w->at, w->units, at);
        }
    }
    run_end(&r);
    cd_rings_hold(SPU_END);
    sound_end = at;
    sound_ready(RINGS_AT, k);
}

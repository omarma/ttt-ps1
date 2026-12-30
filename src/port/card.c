/* Memory card: records, options of the game and settings of the port (the cabinet keeps them in its EEPROM).
 *
 * The game writes its three records and its settings in the simulated EEPROM (eeprom[], cabinet.c) and reads them
 * back at start-up. This unit copies the low bytes of eeprom[] to a file of one block, and back before the game
 * looks at them.
 *
 * - Start-up: the first card with a save fills eeprom[] (port_card_load, called by io_board_init).
 * - Then each time the title comes back, behind the black picture of logo_sequence: a save if something has changed.
 *   Nothing is read or written during a fight. No card, a full one or one that is not formatted: the game goes on
 *   without a word.
 * - The file holds two copies. The older one is replaced, its header last: a console switched off in the middle
 *   keeps the other one.
 * - Only a free block is taken and only this file is written. A card plugged in later has its save loaded at the
 *   next title if nothing has changed since start-up; otherwise that save is left alone.
 *
 * The bus is the one of the pads, which are read by the same thread: no conflict. Frames of 128 bytes, about 6 ms
 * each. Protocol and format: psx-spx, "Memory Card Read/Write Commands" and "Memory Card Data Format". /ACK is taken
 * from the latched bit of JOY_STAT, because an interrupt can hide the pulse itself (2 us). An original card answers
 * up to 31000 cycles late once in each reading.
 *
 * The whole file is linked in the overlay of the title screen: only its few variables stay in memory during the
 * game. */
#include "port.h"
#include "settings.h"

s32 VSync(s32);
void text_printf(const char *fmt, ...);
void eep_pending_update(void);
s32 eeprom_write(s32 dst, void *src, s32 len);
void sound_feed(void);                  /* sounds.c */

#define FRAME           128
#define SELECT_DELAY    0x40
#define ACK_FIRST       0x400           /* nobody in the slot: given up after about 0.3 ms */
#define ACK_LATE        0x4000
#define TRIES           4

#define SAVE_BYTES      0x560           /* the four areas of eeprom[] (0x200, D_801933D4 x 2), a byte per halfword */
#define SAVE_FRAMES     ((SAVE_BYTES + FRAME - 1) / FRAME)
#define FILE_NAME       "BETTTP-00001TAG"
#define COPY_AT(n)      (4 + 16 * (n))  /* header, then SAVE_FRAMES frames; frames 0 and 1 are the title and the icon */
#define MAGIC           0x43545454u     /* "TTTC" */
#define VERSION         1
#define SETTINGS_BYTES  0xDC

#define card_data       (h8_ram + 0x2400)       /* SAVE_FRAMES frames: unused part of the simulated H8 memory */

struct header {
    u32 magic, version, id, serial, sum;
    u8 opts[CARD_OPTS];
    u8 zero[FRAME - 20 - CARD_OPTS];
};

struct target {
    s8 slot, block, copy;               /* block 0: no place; copy: the one to write */
    u8 create;
    u32 id, serial;                     /* of the newest copy found there */
};

extern u16 D_80243834[];                /* free play */
extern u8 D_802430B2[];                 /* scene before this one */

u8 card_dirty, card_status;
u32 card_writes;                        /* saves since start-up */
static u8 card_opts[CARD_OPTS], card_opts_due, card_started, card_due;
static u32 card_id, card_serial;        /* of the save loaded or written last */
static struct target card_to;

/* One byte each way, then the /ACK of the card if `ack` readings of the status are given to it. */
static s32 swap(u32 ctrl, u32 out, u8 *in, s32 ack)
{
    s32 t = ACK_LATE;

    JOY_DATA = (u8)out;
    JOY_CTRL = (u16)(ctrl | 0x10);      /* forgets the /ACK of the byte before */
    while (!(JOY_STAT & 2))
        if (--t == 0)
            return 0;
    *in = JOY_DATA;
    if (ack) {
        while (!(JOY_STAT & 0x200))
            if (--ack == 0)
                return 0;
    }
    return 1;
}

/* One frame, one try: 1 done, 0 error, -1 nobody in the slot. */
static s32 frame_try(s32 slot, u32 frame, u8 *data, s32 write)
{
    u32 ctrl = (u32)slot << 13 | 0x1003, sum = (frame >> 8) ^ (frame & 0xFF);
    s32 k, r = 0, last = write ? 137 : 139;
    u8 in;

    JOY_CTRL = 0x40;                    /* reset */
    JOY_MODE = 0x000D;                  /* 8 bits, clock x1 */
    JOY_BAUD = 0x0088;                  /* 250 kHz */
    JOY_CTRL = (u16)ctrl;
    for (volatile s32 d = SELECT_DELAY; d >= 0; d--)
        ;
    for (k = 0; k <= last; k++) {
        u32 out = 0, want = 0x100;      /* 0x100: any answer */

        if (k == 0)
            out = 0x81;
        else if (k == 1)
            out = write ? 'W' : 'R';
        else if (k == 2)
            want = 0x5A;
        else if (k == 3)
            want = 0x5D;
        else if (k == 4)
            out = frame >> 8;
        else if (k == 5)
            out = frame & 0xFF;
        else if (write) {
            if (k < 6 + FRAME)
                sum ^= out = data[k - 6];
            else if (k == 6 + FRAME)
                out = sum;
            else
                want = k == 135 ? 0x5C : k == 136 ? 0x5D : 0x47;
        } else if (k < 10)
            want = k == 6 ? 0x5C : k == 7 ? 0x5D : k == 8 ? frame >> 8 : frame & 0xFF;
        else if (k == 10 + FRAME)
            want = sum & 0xFF;
        else if (k == last)
            want = 0x47;

        if (!swap(ctrl, out, &in, k == last ? 0 : k == 0 ? ACK_FIRST : ACK_LATE)) {
            r = k == 0 ? -1 : 0;
            break;
        }
        if (want != 0x100 && in != want)
            break;
        if (!write && k >= 10 && k < 10 + FRAME)
            sum ^= data[k - 10] = in;
        r = k == last;
    }
    JOY_CTRL = 0x10;
    JOY_CTRL = 0;
    HW32(0x1F801070) = ~0x80u;          /* the pads and the cards are polled: nobody waits for this interrupt */
    return r;
}

static s32 frame_read(s32 slot, u32 frame, void *data)
{
    s32 n, r = 0;

    for (n = 0; n < TRIES && r != 1; n++) {
        if (n) {                        /* a card still busy with the frame before */
            s32 v = VSync(-1);
            while (VSync(-1) == v)
                ;
        }
        sound_feed();                   /* the sound of the coin: no frame comes during the reading */
        r = frame_try(slot, frame, data, 0);
    }
    return r;
}

/* Written, then read again. */
static s32 frame_write(s32 slot, u32 frame, const void *data)
{
    u32 back[FRAME / 4];
    s32 n, i;

    for (n = 0; n < TRIES; n++) {
        if (frame_try(slot, frame, (u8 *)data, 1) != 1 || frame_read(slot, frame, back) != 1)
            continue;
        for (i = 0; i < FRAME && ((u8 *)back)[i] == ((const u8 *)data)[i]; i++)
            ;
        if (i == FRAME)
            return 1;
    }
    return 0;
}

static u32 xor_sum(const u8 *f)
{
    u32 s = 0, i;

    for (i = 0; i < FRAME - 1; i++)
        s ^= f[i];
    return s;
}

static void clear(void *p, s32 n)
{
    u8 *b = p;

    while (n--)
        *b++ = 0;
}

static void copy(void *to, const void *from, s32 n)
{
    u8 *b = to;
    const u8 *f = from;

    while (n--)
        *b++ = *f++;
}

static u32 save_sum(const struct header *h)
{
    const u8 *p = (const u8 *)h;
    u32 s = 1, i;

    for (i = 0; i < SAVE_BYTES; i++)
        s = s * 31u + card_data[i];
    for (i = 0; i < 16; i++)
        s = s * 31u + p[i];
    for (i = 0; i < CARD_OPTS_SUMMED; i++)      /* the next ones apart: v1.0.0 and this version read each other's saves */
        s = s * 31u + h->opts[i];
    return s;
}

static s32 name_is(const u8 *f, const char *s)
{
    while (*s && *f == (u8)*s)
        f++, s++;
    return *s == 0 && *f == 0;
}

static void name_put(u8 *f, const char *s)
{
    while (*s)
        *f++ = (u8)*s++;
}

/* Directory of a card: block of the file (0 = none) and a free block (0 = none). Returns the state of the card. */
static s32 card_look(s32 slot, s32 *file, s32 *room)
{
    u8 f[FRAME] __attribute__((aligned(4)));
    s32 b, r = frame_read(slot, 0, f);

    *file = *room = 0;
    if (r != 1)
        return r < 0 ? CARD_NONE : CARD_ERROR;
    if (f[0] != 'M' || f[1] != 'C')
        return CARD_UNFORMATTED;
    for (b = 1; b < 16; b++) {
        if (frame_read(slot, (u32)b, f) != 1)
            return CARD_ERROR;
        if (xor_sum(f) != f[FRAME - 1])
            continue;
        if ((f[0] & 0xF0) == 0xA0) {
            if (!*room || (f[0] == 0xA0 && *room > 15))
                *room = f[0] == 0xA0 ? b : b + 16;      /* + 16: deleted file, taken only without a fresh block */
        } else if (f[0] == 0x51) {
            if (name_is(f + 10, FILE_NAME))
                *file = b;
        }
    }
    *room &= 15;
    return CARD_READY;
}

/* Headers of the two copies; returns the newest one (-1 = none). */
static s32 newest(s32 slot, s32 block, struct header h[2])
{
    s32 n, best = -1;

    for (n = 0; n < 2; n++)
        if (frame_read(slot, (u32)(block * 64 + COPY_AT(n)), &h[n]) == 1 && h[n].magic == MAGIC
                && h[n].version == VERSION
            && (best < 0 || h[n].serial > h[best].serial))
            best = n;
    return best;
}

/* A save into card_data; the older copy if the newest one is damaged. */
static s32 save_read(s32 slot, s32 block, struct header *out)
{
    struct header h[2];
    s32 n = newest(slot, block, h), k, i;

    if (n < 0)
        return 0;
    for (k = 0; k < 2; k++, n ^= 1) {
        if (h[n].magic != MAGIC || h[n].version != VERSION)
            continue;
        for (i = 0; i < SAVE_FRAMES; i++)
            if (frame_read(slot, (u32)(block * 64 + COPY_AT(n) + 1 + i), card_data + i * FRAME) != 1)
                break;
        if (i == SAVE_FRAMES && save_sum(&h[n]) == h[n].sum) {
            *out = h[n];
            return 1;
        }
    }
    return 0;
}

/* Settings of the port, outside the EEPROM of the cabinet. */
static void opts_get(u8 *o)
{
    clear(o, CARD_OPTS);
    o[0] = D_80243834[0] != 0 ? 1 : 2;  /* 0 in a save: no choice made */
    o[1] = pad_vibration;
    o[5] = (u8)(screen_shift + 128);    /* 0 in a save: not set */
    o[2] = sound_music;
    o[3] = sound_effects;
    o[4] = sound_mono;
    copy(o + CARD_OPTS_BUTTONS, pad_buttons, sizeof(pad_buttons));
}

/* Options CARD_OPTS_SUMMED to 11: the buttons as a test version of 29 December 2026 saved them, 0 since. A halfword a player,
 * ^ 0x78F5: the button of each move, on 3 bits, among bits 8 to 15 of the pad. */
static void buttons_set(const u8 *o)
{
    s32 p, k;

    copy(pad_buttons, o + CARD_OPTS_BUTTONS, sizeof(pad_buttons));
    for (p = 0; p < 2; p++) {
        u32 old = o[CARD_OPTS_SUMMED + 2 * p] | o[CARD_OPTS_SUMMED + 2 * p + 1] << 8;

        for (k = 0; k < PAD_MOVES; k++) {
            u32 set = pad_buttons[p][k] ^ PAD_MOVE(k);

            if (old)
                set = 0x100u << ((old ^ 0x78F5) >> 3 * (PAD_MOVES - 1 - k) & 7);
            set &= PAD_FACES | PAD_STICKS;
            /* These options have no checksum: a move without a button gets its original one. */
            pad_buttons[p][k] = set & PAD_FACES ? (u16)(set ^ PAD_MOVE(k)) : 0;
        }
    }
}

static void opts_set(const u8 *o)
{
    D_80243834[0] = o[0] == 0 ? FREE_PLAY_DEFAULT : o[0] == 1;
    pad_vibration = o[1] != 0;
    if (o[5] >= 128 - SCREEN_SHIFT_MAX && o[5] <= 128 + SCREEN_SHIFT_MAX)
        screen_shift = (s8)(o[5] - 128);
    if (o[2] <= SOUND_LEVELS && o[3] <= SOUND_LEVELS) {
        sound_music = o[2];
        sound_effects = o[3];
    }
    sound_mono = o[4] != 0;
    sound_mono_set();
    buttons_set(o);
}

/* First save found -> eeprom[]. 1 when there was one. */
s32 CARD_ENTRY(port_card_load)(void);
s32 CARD_ENTRY(port_card_load)(void)
{
    struct header h;
    s32 slot, i, file, room, best = CARD_NONE;

    for (slot = 0; slot < 2; slot++) {
        s32 st = card_look(slot, &file, &room);

        if (st == CARD_READY)
            st = !file ? CARD_EMPTY : !save_read(slot, file, &h) ? CARD_DAMAGED : CARD_LOADED;
        if (st == CARD_LOADED) {
            for (i = 0; i < SAVE_BYTES; i++)
                eeprom[2 * i] = card_data[i];
            copy(card_opts, h.opts, CARD_OPTS);
            card_id = h.id;
            card_serial = h.serial;
            card_opts_due = 1;
            card_status = CARD_LOADED;
            return 1;
        }
        if (st > best)
            best = st;
    }
    card_status = (u8)best;
    return 0;
}

/* Where to save: the file loaded or written last, otherwise a free block of a card without a save. */
static s32 target_find(void)
{
    struct header h[2];
    struct target *t = &card_to;
    s32 slot, file, room, n, best = CARD_NONE, other = 0;

    t->block = 0;
    for (slot = 0; slot < 2; slot++) {
        s32 st = card_look(slot, &file, &room);

        if (st == CARD_READY && file) {
            n = newest(slot, file, h);
            /* + 1: a save whose last answer was lost */
            if (n >= 0 && h[n].id == card_id && h[n].serial - card_serial <= 1u) {
                t->slot = (s8)slot;
                t->block = (s8)file;
                t->copy = (s8)(h[n].serial == card_serial ? n ^ 1 : n);     /* never the one that was read */
                t->create = 0;
                t->id = card_id;
                t->serial = h[n].serial;
                card_status = CARD_READY;
                return 1;
            }
            other = 1;
        } else if (st == CARD_READY && room) {
            if (t->block == 0) {
                t->slot = (s8)slot;
                t->block = (s8)room;
                t->copy = 0;
                t->create = 1;
                t->id = card_id;
                t->serial = card_serial;
            }
        } else {
            if (st == CARD_READY)
                st = CARD_FULL;
            if (st > best)
                best = st;
        }
    }
    if (other) {
        card_status = CARD_OTHER;
        return 0;
    }
    card_status = (u8)(t->block ? CARD_READY : best);
    return t->block != 0;
}

/* Title in Shift-JIS, two lines of 16 characters. */
static void title_text(u8 *o, const char *s)
{
    s32 i;

    for (i = 0; i < 16; i++, o += 2) {
        u32 c = *s ? (u32)*s++ : ' ', v = c == ' ' ? 0x8140 : 0x8260 + c - 'A';
        o[0] = (u8)(v >> 8);
        o[1] = (u8)v;
    }
}

/* A rectangle of the icon: 16 x 16 pixels, 4 bits each. */
static void icon_rect(u8 *o, s32 x, s32 y, s32 w, s32 h, u32 colour)
{
    s32 i, k;

    for (k = y; k < y + h; k++)
        for (i = x; i < x + w; i++) {
            u8 *p = o + k * 8 + i / 2;
            *p = (u8)(i & 1 ? (*p & 0x0F) | colour << 4 : (*p & 0xF0) | colour);
        }
}

/* Two outlined T, the second one lower: colours 1 and 2, then 3 and 4. */
static void icon_draw(u8 *o)
{
    clear(o, FRAME);
    icon_rect(o, 1, 1, 13, 3, 1);
    icon_rect(o, 4, 4, 4, 9, 1);
    icon_rect(o, 2, 2, 11, 1, 2);
    icon_rect(o, 5, 3, 2, 9, 2);
    icon_rect(o, 8, 4, 8, 3, 3);
    icon_rect(o, 10, 7, 4, 8, 3);
    icon_rect(o, 9, 5, 6, 1, 4);
    icon_rect(o, 11, 6, 2, 8, 4);
}

static s32 target_write(void)
{
    struct target *t = &card_to;
    u32 at = (u32)t->block * 64, frame[FRAME / 4], data_at = at + COPY_AT(t->copy);
    struct header *h = (struct header *)frame;
    u8 *f = (u8 *)frame;
    s32 i, slot = t->slot;

    clear(card_data, SAVE_FRAMES * FRAME);
    for (i = 0; i < SAVE_BYTES; i++)
        card_data[i] = eeprom[2 * i];

    card_status = CARD_ERROR;
    if (t->create) {
        clear(f, FRAME);                /* a file deleted earlier may have left a save here */
        if (!frame_write(slot, at + COPY_AT(1), f))
            return 0;
        f[0] = 'S';
        f[1] = 'C';
        f[2] = 0x11;                    /* icon of one picture */
        f[3] = 1;                       /* block */
        title_text(f + 4, "TEKKEN TAG");
        title_text(f + 36, "TOURNAMENT");
        for (i = 0; i < 16; i++)
            ((u16 *)(f + 0x60))[i] = i == 1 || i == 3 ? 0x8000 : i == 2 ? 0x027F : i == 4 ? 0x7F18 : 0;
        if (!frame_write(slot, at, f))
            return 0;
        icon_draw(f);
        if (!frame_write(slot, at + 1, f))
            return 0;
    }
    clear(f, FRAME);
    if (!frame_write(slot, data_at, f))         /* no header while its data changes */
        return 0;
    for (i = 0; i < SAVE_FRAMES; i++)
        if (!frame_write(slot, data_at + 1 + (u32)i, card_data + i * FRAME))
            return 0;
    h->magic = MAGIC;
    h->version = VERSION;
    h->id = t->id ? t->id : ((u32)VSync(-1) << 12 ^ TIMER_VALUE(1) ^ TIMER_VALUE(2) << 16) | 1;
    h->serial = t->serial + 1;
    copy(h->opts, card_opts, CARD_OPTS);
    h->sum = save_sum(h);
    if (!frame_write(slot, data_at, f))
        return 0;
    card_id = h->id;
    card_serial = h->serial;

    if (t->create) {                    /* the directory last: before it, the block is still free */
        clear(f, FRAME);
        f[0] = 0x51;
        f[5] = 0x20;                    /* 0x2000 bytes */
        f[8] = f[9] = 0xFF;
        name_put(f + 10, FILE_NAME);
        f[FRAME - 1] = (u8)xor_sum(f);
        if (!frame_write(slot, (u32)t->block, f))
            return 0;
    }
    card_status = CARD_SAVED;
    card_dirty = 0;
    card_writes++;
    return 1;
}

/* Last changes of the game and of the service menu -> eeprom[] and card_opts. */
static void collect(void)
{
    u8 o[CARD_OPTS];
    s32 i;

    eep_pending_update();
    for (i = 0; i < SETTINGS_BYTES; i++)
        if (eeprom[2 * i] != D_803A6688[i]) {
            eeprom_write((s32)eeprom, D_803A6688, SETTINGS_BYTES);
            break;
        }
    opts_get(o);
    for (i = 0; i < CARD_OPTS; i++)
        if (o[i] != card_opts[i]) {
            card_opts[i] = o[i];
            card_dirty = 1;
        }
}

/* No save known and nothing to lose: a card may have been plugged in since. */
static void card_plugged(void)
{
    if (!CARD_ENTRY(port_card_load)())
        return;
    halfwords_to_bytes(D_803A6688, (u32)eeprom, SETTINGS_BYTES);
    settings_apply();
    opts_set(card_opts);
    CARD_ENTRY(eep_record0_load)();
    CARD_ENTRY(eep_record1_load)();
    CARD_ENTRY(eep_record2_load)();
}

/* Black pictures of logo_sequence, on the way to the title or back to the menu of the modes: step 0 looks for something
 * to save, step 1 shows it for a second picture. */
void CARD_ENTRY(port_card_logo)(s32 step, s32 scene);
void CARD_ENTRY(port_card_logo)(s32 step, s32 scene)
{
    if (scene != 2 && scene != 3 && (scene != 14 || D_802430B2[0] < 4))    /* 14: but not on Start */
        return;
    if (step == 0) {
        card_due = 0;
        if (!card_started) {            /* what start-up has written is not a change */
            card_started = 1;
            if (card_opts_due)
                opts_set(card_opts);
            opts_get(card_opts);
            eep_pending_update();
            card_dirty = 0;
        }
        collect();
        if (card_dirty)
            card_due = (u8)target_find();
        else if (card_id == 0)
            card_plugged();
    }
    if (card_due)
        text_printf("%c%f%H%V%s", 6, 0, 0x190, 0x1A8, "SAVING");
}

/* Behind them, before the pictures of the title are read. */
void CARD_ENTRY(port_card_write)(void);
void CARD_ENTRY(port_card_write)(void)
{
    if (card_due)
        target_write();
    card_due = 0;
}

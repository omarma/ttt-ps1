/* The pads and the coins, in place of the H8 coprocessor of the System 12, whose shared RAM (0x1F080000-0x1F083FFF)
 * is simulated by h8_ram.
 *
 * fake_h8 runs once per frame inside frame_end_wait instead of snd_poll_hw_ports (which it calls afterwards), right
 * before input_read:
 * - reads both controller ports over SIO (bounded waits, no IRQ), unless pads_read_ahead did it during the VBlank
 *   that has just ended;
 * - puts a DualShock in analog mode and opens its two motors, one packet a frame after it is plugged in;
 * - writes the player word of the System 12 to h8_ram + 0x3140 + 2 * seat;
 * - turns each press of Select into a credit at h8_ram + 0x3900 + 2 * side, and subtracts the credits that the game
 *   has taken (+0x3940).
 *
 * Seats, in the order of their words: 0 and 1 the two sides, 2 and 3 their partners, who only play with the option PAIR
 * PLAY. The cabinet then had one pair of controls more (two players against the machine) or two (two against two), and
 * told so in D_80243578. Here: one with a pad in each port, two with a multitap in port 1, whose pads A to D are the
 * seats 0 to 3. The multitap is only looked for with that option, before the title and in the menus. */
#include "port.h"

s32 VSync(s32);

#define SIO_DELAY   0x40
#define SIO_TIMEOUT 0x2000
#define ACK_TIMEOUT 0x200
#define PADS_START_LINE 23  /* scanline where the next frame starts: a reading ahead has to end before it */
#define PAD_MAX     9       /* bytes of an analog packet */
#define PAD_LOST    10      /* readings without an answer before the pad counts as unplugged */
#define PADS_GAP    60      /* VBlanks without a reading after which a DualShock may have reset itself */
#define STICK_DEAD  0x30    /* distance from the centre where the left stick starts to count */
#define TAP_BYTES   35      /* multitap, long packet: address, identifier, then 8 bytes a pad */
#define TAP_ID      0x80
#define TAP_ASK     32      /* frames between two requests of the long packet, while a multitap is looked for */

u8 h8_ram[0x4000] __attribute__((aligned(4)));
struct h8_state h8_state[2];

struct pad_state pads[PADS];
u8 pad_vibration = 1;
u8 pad_service_hold;
u16 pad_buttons[2][PAD_MOVES];
extern u16 human_players_maybe[2];
extern u16 D_80243576, D_802434BE, D_80243578[];    /* PAIR PLAY: the option, in use, pairs of controls more */
extern s32 D_80243BE0[2], D_80243BE8[2];            /* by side: first of its two seats, bit mask of those that play */
extern s32 char_select[];                           /* + 0x20: which of its two fighters is active, by side */

/* Buttons of the pad (1 = pressed) -> player word of the System 12: Start, Up, Down, Left, Right; Square and
 * Triangle = punches (buttons 1 and 2), R1 = Tag (button 3), Cross and Circle = kicks (buttons 4 and 5). Select =
 * coin (handled apart). From bit 15 of the word to bit 5; bit 14 has none. */
const u16 pad_word[6 + PAD_MOVES] = {
    1 << 3, 0, PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT, 1 << 15, 1 << 12, 1 << 11, 1 << 14, 1 << 13,
};

/* In the scene of the fights, the buttons chosen in the service menu (pad_buttons) replace the last five for a side that
 * plays. The menus, and the continue screen and the name entry of a player who has lost, who does not play any more, keep
 * the original ones: they can always be used, whatever was chosen. The pads C and D of a multitap have the choices of A
 * and B, who are on their side. */
static u32 player_word(u32 b, s32 pad, s32 side)
{
    const u16 *change = D_8024356A == 4 && human_players_maybe[side] ? pad_buttons[pad & 1] : 0;
    u32 w = 0;
    s32 k;

    for (k = 0; k < 6 + PAD_MOVES; k++) {
        u32 set = pad_word[k];

        if (k >= 6 && change)
            set ^= *change++;
        w = w << 1 | ((b & set) != 0);
    }
    return w << 5;
}

#define H8_WORD(off) (*(volatile u16 *)(h8_ram + (off)))

u8 pad_tap;                             /* TAP_... (port.h) */
static u8 pad_reply[PADS][PAD_MAX];
static u8 pads_due = 3;                 /* pads still to be read for this frame, a bit each */
static u8 ack_seen, tap_step, tap_seen, tap_found;
static u8 pads_lines[PADS] = {5, 5, 5, 5};      /* length of the last reading, by the first pad of its packet */
static u32 pads_seen;
static u8 pads_idle, idle_turn;         /* pads that are not read for this frame */

/* Bytes 1 and 3 to 5 of the next packet. A reading (0x42) carries the motors: small one on or off, big one 0-255.
 * Set-up of a DualShock: enter the configuration mode (0x43, still answers the buttons), analog mode with its LED,
 * not locked (0x44, which also forgets the motors), motors on bytes 3 and 4 (0x4D), leave (0x43). A pad without that
 * mode stops answering at 0x43 and stays as it is; the one-motor SCPH-1150 then takes 0x40 and an odd byte.
 * (psx-spx, "Configuration Commands" and "Vibration/Rumble Control".) */
static void pad_packet(const struct pad_state *p, u8 *out)
{
    out[1] = 0x42;
    out[3] = p->small_t != 0;
    out[4] = p->big_t ? p->big : 0;
    out[5] = 0;
    switch (p->step) {
    case PAD_PLAIN:
        out[3] = p->small_t || p->big_t ? 0x40 : 0;
        out[4] = out[3] != 0;
        break;
    case PAD_ENTER:
        out[1] = 0x43;
        out[3] = 1;
        out[4] = 0;
        break;
    case PAD_ANALOG:
        out[1] = 0x44;
        out[3] = p->analog;
        out[4] = 2;
        break;
    case PAD_MOTORS:
        out[1] = 0x4D;
        out[3] = 0;
        out[4] = 1;
        out[5] = 0xFF;
        break;
    case PAD_LEAVE:
        out[1] = 0x43;
        out[3] = 0;
        out[4] = 0;
        break;
    }
}

static void sio_wait(void)
{
    for (volatile s32 d = SIO_DELAY; d >= 0; d--)
        ;
}

/* One packet of a port; the last byte of cmd is sent again to the end.
 *
 * The wait for the /ACK (bit 7 of JOY_STAT) also ends on bit 1, a byte received: PCSX-ReARMed and WiiStation never raise
 * bit 7, but they keep bit 1 up as long as the pad has more to send. On a console, bit 1 is down there: the only byte
 * received has just been read.
 * The PS1 emulator of the PSP raises neither, though the pad answers: as long as no /ACK has ever come, only an
 * identifier of 0xFF means that nobody is there. */
static void pad_talk(s32 port, const u8 *cmd, s32 n, u8 *reply)
{
    s32 last = 4, k;

    reply[1] = 0;
    reply[2] = 0xFF;
    if (n != 6 || pad_tap)
        sio_wait();                             /* multitap: the same port again, let it see the end of the last packet */
    JOY_CTRL = (u16)((port << 13) | 0x0003);    /* TXEN, /JOY, port select */
    sio_wait();

    for (k = 0;; k++) {
        s32 t = SIO_TIMEOUT;
        JOY_DATA = cmd[k < n ? k : n - 1];
        while (!(JOY_STAT & 2) && --t)
            ;
        reply[k] = JOY_DATA;
        if (k == 1) {
            if ((reply[1] & 15) == 3)
                last = PAD_MAX - 1;     /* the low half of the identifier counts the halfwords that follow */
            else if (reply[1] == TAP_ID && n == TAP_BYTES)
                last = TAP_BYTES - 1;
        }
        if (k == last)
            break;
        t = ACK_TIMEOUT;
        while (!(JOY_STAT & 0x82) && --t)
            ;
        if (t)
            ack_seen = 1;
        else if (ack_seen || reply[1] == 0xFF) {
            reply[2] = 0xFF;            /* nobody on this port, or a cut packet */
            break;
        }
    }
    JOY_CTRL = 0;
}

/* The four pads of a multitap in one packet (psx-spx, "Multitap Controller Access, Method 1"): it answers a request made
 * in the packet before, which has to be a reading of the pad A. Each pad has the last 8 bytes of its own packet there.
 * 0: no multitap, or nobody in A. */
static s32 tap_talk(void)
{
    u8 cmd[TAP_BYTES], reply[TAP_BYTES];
    s32 k, j;

    cmd[0] = cmd[2] = 1;                /* the request */
    cmd[1] = 0x42;
    cmd[3] = cmd[4] = 0;
    pad_talk(0, cmd, 5, reply);
    for (k = 0; k < PADS; k++) {
        u8 *c = cmd + 2 + 8 * k;

        for (j = 1; j < PAD_MAX; j++)
            c[j] = j == 1 ? 0x42 : 0;
        if (pad_tap)
            pad_packet(&pads[k], c);    /* plain: bytes 1 and 3 to 5 */
    }
    cmd[2] = 0;
    pad_talk(0, cmd, TAP_BYTES, reply);
    if (reply[1] != TAP_ID || reply[2] != 0x5A)
        return 0;
    for (k = 0; k < PADS; k++)
        for (j = 1; j < PAD_MAX; j++)
            pad_reply[k][j] = reply[2 + 8 * k + j];
    return 1;
}

/* Reads these pads: about 4 lines for a digital pad, 7 for an analog one. The pads of a multitap are read one by one,
 * by their address (psx-spx, "Multitap Controller Access", method 2): what does not fit before the next frame is left for
 * it, and the pads stay in digital mode, whose packets are half as long. The emulators that only know the long packet
 * get that one; it leaves no way to set up a DualShock, whose small motor still runs. */
static void pads_read(u32 set)
{
    u32 t0 = TIMER_VALUE(1), t;
    s32 k, first = -1;
    u8 cmd[6];

    JOY_MODE = 0x000D;  /* 8 bits, clock x1 */
    JOY_BAUD = 0x0088;  /* 250 kHz */

    for (k = 0; k < PADS; k++) {
        if (!(set >> k & 1))
            continue;
        if (first < 0 || pad_tap == TAP_SLOTS)
            first = k;
        if (pad_tap == TAP_LONG) {
            pads[k].step = PAD_PLAIN;
            pad_reply[k][2] = 0xFF;
            if (k == PADS - 1)
                tap_talk();
        } else {
            cmd[0] = pad_tap ? 1 + k : 1;
            cmd[2] = 0;
            pad_packet(&pads[k], cmd);
            pad_talk(pad_tap ? 0 : k, cmd, 6, pad_reply[k]);
        }
        if (pad_tap != TAP_SLOTS && set >> k > 1)
            continue;
        t = (TIMER_VALUE(1) - t0) & 0xFFFF;
        if (t < PADS_START_LINE)    /* the counter starts again at each VBlank; a long packet is never that short */
            pads_lines[first] = (u8)(t + 1);
        t0 += t;
    }
    pads_due &= ~set;
}

/* Called while frame_end_wait waits for scanline 23, where the next frame starts: reads the pads during VBlank, so
 * that the new frame does not have to. A frame that ends too late for that has its pads read by fake_h8. */
void pads_read_ahead(void)
{
    u32 set = pad_tap == TAP_SLOTS ? pads_due & -pads_due : pads_due, k = 0;

    if (!set || D_802430FC == 0)
        return;
    while (!(set >> k & 1))
        k++;
    if (TIMER_VALUE(1) + pads_lines[k] < PADS_START_LINE)
        pads_read(set);
}

/* All the pads are new ones: in digital mode on a multitap, until the ANALOG button is pressed. */
static void tap_set(u32 tap)
{
    s32 k;

    pad_tap = (u8)tap;
    tap_step = tap_seen = 0;
    for (k = 0; k < PADS; k++) {
        pads[k].step = PAD_NEW;
        pads[k].id = pads[k].lost = 0;
        pads[k].buttons = 0;
        pads[k].sx = pads[k].sy = 0x80;
        pad_reply[k][2] = 0xFF;
    }
}

/* Before the title and in the menus, where nobody plays: is there a multitap in port 1? Only a pad in B, C or D counts; with
 * one in A alone, the port 2 is still read. The menu of the modes looks for it without the option too, which may be turned
 * on there just before a game: what is found then (tap_found) waits for it. */
static void tap_look(void)
{
    u8 cmd[5], reply[PAD_MAX];

    if (D_80243576 == 0) {
        if (D_8024356A != 14)
            tap_found = TAP_NONE;
        else if (pad_tap)
            tap_found = pad_tap;
        if (pad_tap)
            tap_set(TAP_NONE);
        if (D_8024356A != 14 || tap_found)
            return;
    } else if (tap_found) {
        tap_set(tap_found);
        tap_found = TAP_NONE;
        return;
    }
    if (pad_tap) {
        if (pads[1].lost >= PAD_LOST && pads[2].lost >= PAD_LOST && pads[3].lost >= PAD_LOST)
            tap_set(TAP_NONE);
        return;
    }
    cmd[0] = 2 + tap_step % 3;
    cmd[1] = 0x42;
    cmd[2] = cmd[3] = cmd[4] = 0;
    pad_talk(0, cmd, 5, reply);
    if (reply[2] == 0x5A) {
        tap_found = TAP_SLOTS;
        return;
    }
    if (++tap_step < TAP_ASK)
        return;
    tap_step = 0;
    /* No answer by the addresses: a pad that the long packet shows twice there is on such an emulator. */
    if (!tap_talk())
        return;
    if (pad_reply[1][2] == 0x5A || pad_reply[2][2] == 0x5A || pad_reply[3][2] == 0x5A)
        tap_seen++;
    if (tap_seen >= 2)
        tap_found = TAP_LONG;
}

/* Seat of a pad, -1 = none. */
static s32 pad_seat(s32 pad)
{
    if (D_802434BE != 0 && !pad_tap)
        return pad * 2;
    return D_802434BE == 0 && pad >= 2 ? -1 : pad;
}

/* Name of a seat on the screen: the number of the port, or the letter written on the multitap. */
char *port_seat_name(s32 side, s32 mate)
{
    static char name[] = "PLAYER 1";

    name[7] = (char)(pad_tap ? 'A' + side + 2 * mate : '1' + mate);
    return name;
}

/* Pads plugged in, a bit each. */
u32 port_pads_there(void)
{
    u32 k, there = 0;

    for (k = 0; k < PADS; k++)
        there |= (u32)(pads[k].id != 0) << k;
    return there;
}

/* The pad that plays the active fighter of a side. */
s32 port_side_pad(s32 side)
{
    s32 mate;

    if (D_802434BE == 0)
        return side;
    mate = D_80243BE0[side];
    if (D_80243BE8[side] == 3)
        mate += char_select[8 + side];
    mate &= 1;
    return pad_tap ? side + 2 * mate : mate;
}

/* Left stick -> directions, eight sectors of 45 degrees. */
static u32 stick_buttons(u32 sx, u32 sy)
{
    s32 x = (s32)sx - 0x80, y = (s32)sy - 0x80, ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
    u32 b = 0;

    if (ax < STICK_DEAD && ay < STICK_DEAD)
        return 0;
    if (ax * 5 > ay * 2)
        b |= x < 0 ? PAD_LEFT : PAD_RIGHT;
    if (ay * 5 > ax * 2)
        b |= y < 0 ? PAD_UP : PAD_DOWN;
    return b;
}

/* Uses the last answer of a port: identifier, buttons, stick, next packet to send. `gap`: the pads have not been read
 * for PADS_GAP VBlanks (disc loading). Once configured, a DualShock goes back by itself to digital without motors when
 * its port is left alone for 2.5 to 3 seconds: it is then set up again, in the mode it had. */
static u32 pad_update(struct pad_state *p, const u8 *r, u32 gap)
{
    if (p->small_t)
        p->small_t--;
    if (p->big_t)
        p->big_t--;

    /* 0xFF: nobody, or a cut packet. Otherwise 0x5A, or 0 on a pad already configured whose ANALOG button is
     * pressed. */
    if (r[2] == 0xFF) {
        if (p->lost < PAD_LOST) {
            p->lost++;
            if (p->step == PAD_ENTER && p->lost > (pad_tap ? 2 : 0))
                p->step = PAD_PLAIN;    /* 0x43 went unanswered: digital pad */
        } else {
            p->step = PAD_NEW;          /* unplugged */
            p->id = 0;
            p->buttons = 0;
            p->sx = p->sy = 0x80;
        }
        return p->buttons;
    }
    p->lost = 0;
    if (r[1] == 0xF3) {                 /* configuration mode: no buttons in the answer, the last ones stand */
        p->step = p->step >= PAD_ANALOG && p->step < PAD_LEAVE ? p->step + 1
            : p->step == PAD_LEAVE ? PAD_FIRST : PAD_LEAVE;
        return p->buttons;
    }

    if (gap)
        p->step = p->step == PAD_READY ? PAD_ENTER : PAD_NEW;
    else switch (p->step) {
    case PAD_NEW:
        p->analog = pad_tap == TAP_NONE;
        p->step = PAD_ENTER;
        break;
    case PAD_ENTER:
        p->step = PAD_ANALOG;
        break;
    case PAD_FIRST:
        p->step = PAD_READY;
        break;
    case PAD_READY:
        if (r[1] != p->id) {     /* ANALOG button: the pad forgets its motors, the chosen mode is kept */
            p->analog = r[1] == 0x73;
            p->step = PAD_ENTER;
        }
        break;
    case PAD_PLAIN:
        if (r[1] != p->id)
            p->step = PAD_NEW;
        break;
    case PAD_ANALOG:
    case PAD_MOTORS:
    case PAD_LEAVE:
        p->step = PAD_PLAIN;            /* the pad did not enter the configuration mode */
        break;
    }
    p->id = r[1];
    p->buttons = (u16)~(r[3] | r[4] << 8);
    p->sx = p->sy = 0x80;
    if (r[1] == 0x73 || r[1] == 0x53) {
        p->sx = r[7];
        p->sy = r[8];
    }
    return p->buttons;
}

/* Vibration of a pad, during that many frames: small motor (no strength), big one with its strength. A weaker or
 * shorter one does not cut the one that runs. */
void pad_rumble(s32 pad, s32 small, s32 big, s32 frames)
{
    struct pad_state *p = &pads[pad];

    if (!pad_vibration)
        return;
    if (small > p->small_t)
        p->small_t = (u8)small;
    if (frames && (big >= p->big || !p->big_t)) {
        p->big = (u8)big;
        if (frames > p->big_t)
            p->big_t = (u8)frames;
    }
}

s32 port_select_coin(s32 port);         /* pause.c */

void fake_h8(void)
{
    s32 k, n = pad_tap ? PADS : 2, scene = D_8024356A;
    u32 both = 0, now = (u32)VSync(-1), gap = now - pads_seen >= PADS_GAP;
    u32 coins[2] = {0, 0}, skip = 0;

    pads_seen = now;

    /* A late frame of a fight, with a multitap: those who wait for their turn are read every other time. */
    if (pads_due == 15 && pad_tap == TAP_SLOTS && scene == 4 && (tap_step ^= 1))
        skip = 15 & ~(1 << port_side_pad(0) | 1 << port_side_pad(1));
    skip |= pads_idle;
    if (pads_due)
        pads_read(pads_due & ~skip);

    /* 1 ON 1 is played without partners; so is VS BATTLE with two pads, one against the other. */
    D_802434BE = D_80243576 != 0 && !((port_one || (port_vs && !pad_tap)) && scene >= 4 && scene < 13);
    D_80243578[0] = D_802434BE != 0 ? 1 + (pad_tap != TAP_NONE) : 0;

    for (k = 0; k < 4; k++)
        H8_WORD(0x3140 + 2 * k) = 0;
    for (k = 0; k < n; k++) {
        struct pad_state *p = &pads[k];
        struct h8_state *h = &h8_state[k >> 1];
        u32 buttons = skip >> k & 1 ? p->buttons : pad_update(p, pad_reply[k], gap), prev;
        s32 seat = pad_seat(k), i = k & 1;

        if (h->forced_stick[i]) {
            p->sx = (u8)h->forced_stick[i];
            p->sy = h->forced_stick[i] >> 8;
        }
        buttons |= h->forced[i];
        if (!(buttons & (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT)))
            buttons |= stick_buttons(p->sx, p->sy);
        both |= (buttons & PAD_L2R2) == PAD_L2R2;

        prev = h->prev[i];
        h->prev[i] = (u16)buttons;
        if (seat < 0)
            continue;
        H8_WORD(0x3140 + 2 * seat) = (u16)player_word(buttons, k, seat & 1);
        if (~prev & buttons & 1)                  /* Select has just been pressed */
            coins[seat & 1] += port_select_coin(seat & 1);
    }
    /* While choosing and fighting, a partner whose pad is unplugged leaves the two fighters to the other, until it is
     * back. Not Start, which tells who joins. */
    for (k = 0; k < 4; k++)
        if (D_802434BE != 0 && (scene == 4 || scene == 5) && D_80243BE8[k & 1] == 3 && pads[pad_tap ? k : k >> 1].id == 0)
            H8_WORD(0x3140 + 2 * k) = H8_WORD(0x3140 + 2 * (k ^ 2)) & 0x7FFF;
    for (k = 0; k < 2; k++) {
        H8_WORD(0x3900 + 2 * k) += coins[k] - H8_WORD(0x3940 + 2 * k);      /* less the coins taken by the game */
        H8_WORD(0x3940 + 2 * k) = 0;
    }
    pad_service_hold = both ? pad_service_hold + (pad_service_hold < 255) : 0;
    if (scene - 1u < 3 || scene >= 13)      /* logo, film, title; menus */
        tap_look();
    pads_due = pad_tap ? 15 : 3;
    /* In a fight, the pad of nobody is read every other time: it can only join (pause.c). */
    pads_idle = 0;
    if (!pad_tap && scene == 4 && D_802434BE == 0 && (idle_turn ^= 1)) {
        for (k = 0; k < 2; k++)
            if (human_players_maybe[k] == 0)
                pads_idle |= 1u << k;
        pads_due &= ~pads_idle;
    }

    sound_step();
    cd_music_step();
    snd_poll_hw_ports();
}

/* L2 + R2 held during the attract (start_press_check): the service menu (service.c). */
s32 port_service_asked(void)
{
    return pad_service_hold >= SERVICE_HOLD;
}

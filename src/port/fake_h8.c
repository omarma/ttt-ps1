/* The pads and the coins, in place of the H8 coprocessor of the System 12, whose shared RAM (0x1F080000-0x1F083FFF)
 * is simulated by h8_ram.
 *
 * fake_h8 runs once per frame inside frame_end_wait instead of snd_poll_hw_ports (which it calls afterwards), right
 * before input_read:
 * - reads both controller ports over SIO (bounded waits, no IRQ), unless pads_read_ahead did it during the VBlank
 *   that has just ended;
 * - puts a DualShock in analog mode and opens its two motors, one packet a frame after it is plugged in;
 * - writes the player word of the System 12 to h8_ram + 0x3140 + 2 * port;
 * - turns each press of Select into a credit at h8_ram + 0x3900 + 2 * port, and subtracts the credits that the game
 *   has taken (+0x3940). */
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

u8 h8_ram[0x4000] __attribute__((aligned(4)));
struct h8_state h8_state;

struct pad_state pads[2];
u8 pad_vibration = 1;
u8 pad_service_hold;

/* Buttons of the pad (1 = pressed) -> player word of the System 12: Start, Up, Down, Left, Right; Square and
 * Triangle = punches (buttons 1 and 2), R1 = Tag (button 3), Cross and Circle = kicks (buttons 4 and 5). Select =
 * coin (handled apart). */
static u32 player_word(u32 b)
{
    u32 w = 0;
    if (b & (1u << 3))  w |= 0x8000;  /* Start */
    if (b & (1u << 4))  w |= 0x2000;  /* Up */
    if (b & (1u << 6))  w |= 0x1000;  /* Down */
    if (b & (1u << 7))  w |= 0x0800;  /* Left */
    if (b & (1u << 5))  w |= 0x0400;  /* Right */
    if (b & (1u << 15)) w |= 0x0200;  /* Square: button 1 (LP) */
    if (b & (1u << 12)) w |= 0x0100;  /* Triangle: button 2 (RP) */
    if (b & (1u << 11)) w |= 0x0080;  /* R1: button 3 (Tag) */
    if (b & (1u << 14)) w |= 0x0040;  /* Cross: button 4 (LK) */
    if (b & (1u << 13)) w |= 0x0020;  /* Circle: button 5 (RK) */
    return w;
}

#define H8_WORD(off) (*(volatile u16 *)(h8_ram + (off)))

static u8 pad_reply[2][PAD_MAX];
static u8 pad_fresh, pads_lines = 5;
static u32 pads_seen;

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

/* Reads both ports (about 4 lines for a digital pad, 7 for an analog one). */
static void pads_read(void)
{
    u32 t0 = TIMER_VALUE(1);
    s32 port, k;

    JOY_MODE = 0x000D;  /* 8 bits, clock x1 */
    JOY_BAUD = 0x0088;  /* 250 kHz */

    for (port = 0; port < 2; port++) {
        u8 *reply = pad_reply[port], cmd[6];
        s32 n = 5;

        cmd[0] = 1;
        cmd[2] = 0;
        pad_packet(&pads[port], cmd);
        reply[1] = reply[2] = 0xFF;
        JOY_CTRL = (u16)((port << 13) | 0x0003);  /* TXEN, /JOY, port select */
        for (volatile s32 d = SIO_DELAY; d >= 0; d--)
            ;

        for (k = 0; k < n; k++) {
            s32 t = SIO_TIMEOUT;
            JOY_DATA = cmd[k < 5 ? k : 5];
            do {
                u16 st = JOY_STAT;
                t--;
                if (st & 2)
                    break;
            } while (t);
            reply[k] = JOY_DATA;
            if (k == 1 && (reply[1] & 15) == 3)
                n = PAD_MAX;            /* the low half of the identifier counts the halfwords that follow */
            if (k < n - 1) {
                t = ACK_TIMEOUT;
                do {
                    u16 st = JOY_STAT;
                    t--;
                    if (st & 0x80)
                        break;
                } while (t);
                if (!t) {
                    reply[2] = 0xFF;    /* nobody on this port, or a cut packet */
                    break;
                }
            }
        }
        JOY_CTRL = 0;
    }
    t0 = (TIMER_VALUE(1) - t0) & 0xFFFF;
    if (t0 < PADS_START_LINE)           /* the counter starts again at each VBlank */
        pads_lines = (u8)(t0 + 1);
}

/* Called while frame_end_wait waits for scanline 23, where the next frame starts: reads the pads during VBlank, so
 * that the new frame does not have to. A frame that ends too late for that has its pads read by fake_h8. */
void pads_read_ahead(void)
{
    if (!pad_fresh && D_802430FC != 0 && TIMER_VALUE(1) + pads_lines < PADS_START_LINE) {
        pads_read();
        pad_fresh = 1;
    }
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
            if (p->step == PAD_ENTER)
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
        p->analog = 1;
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

/* Vibration of a port, during that many frames: small motor (no strength), big one with its strength. A weaker or
 * shorter one does not cut the one that runs. */
void pad_rumble(s32 port, s32 small, s32 big, s32 frames)
{
    struct pad_state *p = &pads[port];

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
    s32 port;
    u32 both = 0, now = (u32)VSync(-1), gap = now - pads_seen >= PADS_GAP;

    pads_seen = now;

    if (!pad_fresh)
        pads_read();
    pad_fresh = 0;

    for (port = 0; port < 2; port++) {
        struct pad_state *p = &pads[port];
        u32 buttons = pad_update(p, pad_reply[port], gap), prev, coins;

        if (h8_state.forced_stick[port]) {
            p->sx = (u8)h8_state.forced_stick[port];
            p->sy = h8_state.forced_stick[port] >> 8;
        }
        buttons |= h8_state.forced[port];
        if (!(buttons & (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT)))
            buttons |= stick_buttons(p->sx, p->sy);
        H8_WORD(0x3140 + 2 * port) = (u16)player_word(buttons);
        both |= (buttons & PAD_L2R2) == PAD_L2R2;

        prev = h8_state.prev[port];
        h8_state.prev[port] = (u16)buttons;

        coins = H8_WORD(0x3900 + 2 * port);
        if (~prev & buttons & 1)                  /* Select has just been pressed */
            coins += port_select_coin(port);
        coins -= H8_WORD(0x3940 + 2 * port);      /* coins taken by the game */
        H8_WORD(0x3940 + 2 * port) = 0;
        H8_WORD(0x3900 + 2 * port) = (u16)coins;
    }
    pad_service_hold = both ? pad_service_hold + (pad_service_hold < 255) : 0;

    sound_step();
    cd_music_step();
    snd_poll_hw_ports();
}

/* L2 + R2 held during the attract (start_press_check): the service menu (service.c). */
s32 port_service_asked(void)
{
    return pad_service_hold >= SERVICE_HOLD;
}

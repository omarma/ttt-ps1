/* Faster ot_compact() for the game (-O2): walks the ordering table from the last entry to the first and makes each
 * run of empty entries, which point to the previous one, lead straight to the next entry in use. Nearly all of the
 * 1,024 entries are empty and a word of main RAM costs more than the test: the run loop reads eight at a time and
 * compares them with the links they would hold (the top byte of an entry is always zero). It yields as scanline 23
 * approaches; the arcade code looks every 8 entries, here one run of eight in eight does. */
#include "port.h"

static inline int deadline_near(void)
{
    return D_802430FC != 0 && TIMER_VALUE(1) >= 22;
}

#define PREV(e) ((u32)((e) - 1) & 0xFFFFFF)

void ot_compact(void)
{
    struct ot_desc *d = ot_current;
    s32 n = (s32)(1u << (d->len & 31));
    u32 *e, *end, *run, a;

    if (n <= 0)
        return;
    e = d->last;
    end = e - n;

    while (e != end) {
        if (*e != PREV(e)) {            /* in use */
            e--;
            continue;
        }
        run = e--;
        for (;;) {
            u32 link = PREV(e);

            if (((u32)e & 0xE0) == 0 && deadline_near())
                return;
            if (e - end < 8)
                break;
#define EMPTY(k) \
            if ((a = e[-(k)]) != link - 4 * (k)) { \
                e -= (k); \
                goto used; \
            }
            EMPTY(0) EMPTY(1) EMPTY(2) EMPTY(3) EMPTY(4) EMPTY(5) EMPTY(6) EMPTY(7)
            e -= 8;
        }
        do {
            if (e == end)
                return;
            a = *e--;
        } while (a == ((u32)e & 0xFFFFFF));
        e++;
used:
        *run = a;
        e--;
    }
}

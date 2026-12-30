/* Pieces of the interface of the rounds that are drawn again only when they change: life bars, marks of the rounds, timer,
 * fixed texts. Nothing in them moves in most frames, and each quad costs 300 cycles to write and scale.
 *
 * A piece is drawn in a corner of the interface buffer of the set of the frame (frame_queue.c), which nothing else
 * writes, with an ordering table of its own; then it is scaled for good, and its empty entries leave. The next frames of
 * that set only link it, once the rest of the interface is scaled (ui_keep_link). The GPU has finished with a set when it
 * comes back: its last packet, whose link changes, is free. */
#include "port.h"

#define SETS    3u
#define KEYS    6u
#define TABLE   9u                      /* entries of the ordering tables of the interface */

static const u16 room[PORT_UI_PIECES] = {400, 400, 400, 400, 804, 180, 600};    /* bytes */

static struct piece {
    u32 key[KEYS];
    u32 *head, *tail;                   /* head 0: nothing kept */
} pieces[SETS][PORT_UI_PIECES];

static u32 *shown[PORT_UI_PIECES]; /* entry of the ordering table where each piece goes in this frame, 0 = absent */
static u8 order[PORT_UI_PIECES], ordered;   /* the pieces of this frame, as they were asked for: a later one is behind */
static struct piece *drawn;             /* the one being drawn */
static u32 saved_ot, saved_at, *own_ot;
extern s32 ui_ot;
extern u8 lists_set;

/* The buffer has been, or will be, used otherwise. */
void port_ui_forget(void)
{
    u32 i, k;

    for (i = 0; i < SETS; i++)
        for (k = 0; k < PORT_UI_PIECES; k++)
            pieces[i][k].head = 0;
    for (k = 0; k < PORT_UI_PIECES; k++)
        shown[k] = 0;
    ordered = 0;
}

/* Piece n, which goes to the entry `slot` of the table of the interface and depends on these words only. Returns 1 if
 * it is there already; else the caller draws it, then calls port_ui_kept(). */
int port_ui_keep(u32 n, u32 slot, const u32 *key)
{
    struct piece *p;
    u32 k, at, same = 0;

    if (!port_ui_round())
        return 0;
    p = &pieces[lists_set][n];
    if (!shown[n])
        order[ordered++] = (u8)n;
    shown[n] = (u32 *)ui_ot + slot;
    for (k = 0; k < KEYS; k++) {
        same |= p->key[k] ^ key[k];
        p->key[k] = key[k];
    }
    if (same == 0 && p->head)
        return 1;
    drawn = p;
    for (at = port_ui_base() + port_ui_size(), k = 0; k <= n; k++)
        at -= room[k];
    saved_ot = (u32)ui_ot;
    saved_at = D_80243550;
    own_ot = (u32 *)at;
    ui_ot = (s32)at;
    for (k = 0; k < TABLE; k++)
        own_ot[k] = (u32)(own_ot + k + 1) & 0xFFFFFF;
    own_ot[TABLE - 1u] = 0xFFFFFF;
    D_80243550 = at + TABLE * 4u;
    return 0;
}

void port_ui_kept(void)
{
    struct piece *p = drawn;
    u32 *q, *last = 0, next;

    if (!p)
        return;
    drawn = 0;
    port_ui_scale(own_ot, (u32)own_ot + room[p - pieces[lists_set]]);
    ui_ot = (s32)saved_ot;
    D_80243550 = saved_at;
    p->head = 0;
    for (q = own_ot;; q = (u32 *)(0x80000000u | next)) {
        next = *q & 0xFFFFFF;
        if (*q >> 24) {                 /* not an empty entry */
            if (last)
                *last = (*last & 0xFF000000) | ((u32)q & 0xFFFFFF);
            else
                p->head = q;
            last = q;
        }
        if (next == 0xFFFFFF)
            break;
    }
    p->tail = last;
}

/* The rest of the interface is scaled: the pieces of this frame join it, in the order of the calls. The bar of the
 * fighter who plays is asked for first, and must stay in front of his partner's. */
void port_ui_link(void)
{
    struct piece *p;
    u32 i, k, *ot, n = ordered;

    ordered = 0;
    for (i = 0; i < n; i++) {
        k = order[i];
        p = &pieces[lists_set][k];
        ot = shown[k];
        shown[k] = 0;
        if (!p->head)
            continue;
        *p->tail = (*p->tail & 0xFF000000) | (*ot & 0xFFFFFF);
        *ot = (*ot & 0xFF000000) | ((u32)p->head & 0xFFFFFF);
    }
}

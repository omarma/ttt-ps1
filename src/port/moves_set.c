/* Move tables of a match, reduced to what its four fighters can use.
 *
 * ttt-moveset.bin (installer/convert/moves_build.py) holds the arcade tables, flat, and for each character the moves
 * it can reach with each partner and under the blows of each opponent. moves_ps1_match_build() streams these tables
 * once, from their packed copy (the section `load`), at the end of the fighters' loading, and keeps in `moves_dyn`,
 * from the start:
 * - moves, cancels, hit lists, property lists, u16 lists, reaction sets, one directory per fighter;
 * - then LATE_SIZE bytes for moves outside the set; the rest is lent to the animation store.
 *
 * Cancels reserved to a character that is not in the match are left out.
 *
 * The guests share the cancels that they repeat: an entry 0x800D whose number is SHARED_COUNT or more calls a group
 * at the end of the cancel table of the file, or of that of the set once loaded (port_cancel_call).
 *
 * A move outside the set (menus, endings, a move that the search has missed) is read from the file with its lists,
 * and counted. Out of the fights, that area grows over the animation store: the pointers into the set stay valid. */
#include "port.h"
#include "port_ps1.h"
#include "ps1_asm.h"

#define SET_MAGIC       0x3445534Du     /* "MSE4" */
#define SET_LOGICAL     5792u           /* the arcade ones, then those that the guests inflict */
#define SET_WORDS       181u            /* bit table of the logical moves */
#define SET_POSES       434u
#define PHYS_WORDS      265u            /* 8472 physical moves */
#define LIST_WORDS      1277u           /* longest table: 40 852 cancels */
#define TABLES_TTT      33u
#define VOICE_SIZE      1024u           /* block of a guest in the file */
#define LATE_SIZE       8192u
#define LATE_WORST      3840u           /* one move with the longest lists */
#define LATE_MAX        128u
#ifdef PORT_CREDITS_TEXT
#define FULL_SIZE       (625u * 1024u)  /* with the room of the replays of the end credits */
#else
#define FULL_SIZE       (516u * 1024u)
#endif
#define POOL_SIZE       FULL_SIZE
#define CHUNK_SIZE      8192u
#define CHUNKS_MAX      200u

#define SIZE_MOVE       52u
#define SIZE_CANCEL     14u
#define SHARED_COUNT    782u            /* entries of cancels_shared */
#define CALL            0x800Du
#define CALL_END        0x800Eu
#define SIZE_REACT      56u

extern u8 D_8002A9E0[];                 /* base of the 71 reaction_sets curves */
extern void **char_data_ptrs[5];
extern u8 cancels_shared[], char_work[];
extern u32 char_voice_table[42][5];

/* The linker script exports `reaction_sets` and `hit_lists` at the start of this pool: their entries are named by
 * index, so both may lie anywhere in it at a multiple of their size. It is also lent to the MDEC (240 KiB). */
u8 moves_dyn[POOL_SIZE] __attribute__((aligned(16)));

enum { L_CANCELS, L_HITS, L_PROPS, L_U16, LISTS };

static struct {
    u32 magic, tables;
    u32 n_moves, n_list[LISTS], n_react;
    u32 index, own, inflicted, moves, list[LISTS], react, poses;
    struct {
        u8 size, field;                 /* entry size; byte offset of the reference in the move */
        u16 end;                        /* first halfword of the last entry */
    } kind[LISTS];
    u32 voices;                         /* lists of cries and sound scripts of the guests, one block each */
    u32 load;                           /* packed copy: loading_section() of installer/convert/moves_build.py */
} g_hdr;

struct dir {
    u32 bits[SET_WORDS];                /* logical moves of the set */
    u16 rank[SET_WORDS + 1u];           /* number of moves before each word */
    u16 move[1];                        /* place among the moves of the set */
};

static struct {
    const struct dir *dir;              /* 0: every move comes from the file */
    u32 table;
} g_slot[4];

static struct {
    u32 key;                            /* table << 13 | logical move, or KEY_PHYS | physical move */
    u16 phys, off;                      /* off: units of 16 bytes (the pool exceeds 256 KiB) */
} g_late[LATE_MAX];
#define KEY_PHYS        0x80000000u

static s32 g_fd;
static u8 g_built;
u8 match_tables[PLACES], match_places;  /* move tables of the two fighters of side 0, of side 1, then one more style of
                                         * the last opponent (unknown.c) */
static struct dir *g_dir[PLACES];
static u32 g_phys[PHYS_WORDS];          /* physical moves of the set */
static u16 g_phys_rank[PHYS_WORDS];
static u32 g_moves_off, g_moves_n;
static u8 *g_cancels;                   /* cancels of the set */
static u32 g_late_n, g_late_base, g_late_at, g_late_end;
static u32 g_poses[SET_POSES];
static const u8 *g_voices[2];          /* blocks of the guests in the match */

/* Counters and errors: service menu, or debugger. */
volatile u32 moves_err, moves_err_info;
u32 moves_loads, moves_round_loads;     /* moves read outside the set, and during the rounds */
u32 moves_set_bytes, moves_set_read, moves_set_peak;
u32 moves_missed[32];

static void moves_fault(u32 code, u32 info)
{
    moves_err = code;
    moves_err_info = info;
    for (;;)
        ;
}

static void file_read(u32 off, u32 len, void *dst)
{
    pc_lseek(g_fd - 1, off, 0);
    pc_read(g_fd - 1, len, dst);
}

static void late_clear(u32 base, u32 end)
{
    g_late_n = 0;
    g_late_base = g_late_at = base;
    g_late_end = end;
}

void moves_ps1_init(void)
{
    s32 fd;

    if (g_fd != 0)
        return;
    fd = pc_open("ttt-moveset.bin", 0);
    if (fd < 0)
        moves_fault(1, 0);
    g_fd = fd + 1;
    file_read(0, sizeof(g_hdr), &g_hdr);
    if (g_hdr.magic != SET_MAGIC || g_hdr.n_moves > PHYS_WORDS * 32u || g_hdr.n_list[L_CANCELS] > LIST_WORDS * 32u)
        moves_fault(2, g_hdr.magic);
    file_read(g_hdr.poses, sizeof(g_poses), g_poses);
    late_clear(0, POOL_SIZE);
}

int port_guests_present(void)
{
    moves_ps1_init();
    return g_hdr.tables > TABLES_TTT;
}

static u32 ones(u32 v)
{
    v -= v >> 1 & 0x55555555u;
    v = (v & 0x33333333u) + (v >> 2 & 0x33333333u);
    v = (v + (v >> 4)) & 0x0F0F0F0Fu;
    v += v >> 8;
    return (v + (v >> 16)) & 63u;
}

static u32 rank_of(const u32 *bits, const u16 *rank, u32 i)
{
    return rank[i >> 5] + ones(bits[i >> 5] & ((1u << (i & 31u)) - 1u));
}

static u32 rank_fill(const u32 *bits, u16 *rank, u32 words)
{
    u32 i, n = 0;

    for (i = 0; i < words; i++) {
        rank[i] = (u16)n;
        n += ones(bits[i]);
    }
    return n;
}

static int has(const u32 *bits, u32 i)
{
    return bits[i >> 5] >> (i & 31u) & 1u;
}

/* --- Construction of the set, loading screen displayed. */

struct marks {
    u32 start[LIST_WORDS], kept[LIST_WORDS];
    u16 rank[LIST_WORDS];
};

struct work {                           /* in port_scratch_lo() */
    struct marks list[LISTS];
    u32 react[LIST_WORDS / 8u];
    u16 react_rank[LIST_WORDS / 8u];
    u32 sel[PLACES][SET_WORDS];
    u8 same[PLACES];                    /* the first place whose set serves for this one */
    u32 chunk[CHUNKS_MAX];              /* places of the packed chunks, one more than there are */
};

static void clear(void *p, u32 size)
{
    u32 *w = p;

    for (size /= 4u; size; size--)
        *w++ = 0;
}

/* Physical numbers of the moves of fighter i, kept in port_scratch_hi() above the buffer of stream(). */
#define INDEX_SIZE      ((SET_LOGICAL * 2u + 3u) & ~3u)
OVL_MATCH static u16 *index_of(u32 i)
{
    return (u16 *)(port_scratch_hi() + CHUNK_SIZE + 256u + i * INDEX_SIZE);
}

/* The index of the moves of each fighter and those it uses: its own, then those that each opponent inflicts. One packed
 * block per table, unpacked at the start of moves_dyn, still empty. Then the places of the chunks. */
OVL_MATCH static void select_moves(struct work *w)
{
    u32 at[128], i, j, k, m, n = g_hdr.tables, prev = 0xFFFFFFFFu, done = 0;
    u32 raw = SET_LOGICAL * 2u + 2u * n * SET_WORDS * 4u;
    const u32 *bits = (const u32 *)(moves_dyn + SET_LOGICAL * 2u);

    if (n + 1u > 128u)
        moves_fault(8, n);
    file_read(g_hdr.load, (n + 1u) * 4u, at);
    file_read(g_hdr.load + (n + 1u) * 4u, sizeof(w->chunk), w->chunk);
    while (done != (1u << match_places) - 1u) { /* in the order of the file: the disc goes forward */
        for (i = PLACES, j = 0; j < match_places; j++)
            if (!(done >> j & 1u) && (i == PLACES || match_tables[j] < match_tables[i]))
                i = j;
        done |= 1u << i;
        k = match_tables[i];
        if (k != prev) {
            u8 *packed = moves_dyn + ((raw + 15u) & ~15u);
            file_read(g_hdr.load + at[k], at[k + 1u] - at[k], packed);
            (void)lz4_unpack(packed, moves_dyn, raw);
            prev = k;
        }
        for (j = 0, k = 0; j < SET_LOGICAL; j++) {      /* written as differences */
            k += ((const u16 *)moves_dyn)[j];
            index_of(i)[j] = (u16)k;
        }
        for (m = 0; m < match_places; m++) {            /* with its partner, then under each opponent */
            const u32 *b = bits + ((place_tie(i, m) == 1u ? n : 0u) + match_tables[m]) * SET_WORDS;

            for (j = 0; place_tie(i, m) && j < SET_WORDS; j++)
                w->sel[i][j] |= b[j];
        }
    }
    /* Against the styles of the last opponent, one set serves for all the places with the same table: bind() does not
     * know which side a slot belongs to. */
    for (i = 0; i < match_places; i++) {
        for (m = 0; m < i && (match_styles == 0 || match_tables[m] != match_tables[i]); m++)
            ;
        w->same[i] = (u8)m;
        for (j = 0; m < i && j < SET_WORDS; j++)
            w->sel[m][j] |= w->sel[i][j];
    }
}

/* key_test 1..0x21: reserved to the fighters of that move table. Three kinds of entries are used without reading it:
 * the calls of a shared list (0x800D), and for the computer the condition 0x34 and the last entry before the end
 * (ai_collect_candidates_maybe() goes on with it after its loop). */
OVL_MATCH static int cancel_kept(const u8 *c)
{
    u32 k = c[2], i;

    if (k == 0 || k > 0x21u || (c[3] & 0x7Fu) == 0x34u || *(const u16 *)c == 0x800Du
        || *(const u16 *)(c + 14) == 0x8000u)
        return 1;
    for (i = 0; i < match_places; i++)
        if (port_key_table(match_tables[i]) == (s32)(k - 1u))
            return 1;
    return 0;
}

/* Copies to `at` the entries of a table that are marked in `start`, and for a list (kept != 0) what follows up to
 * its end. Chunks (*chunk: the next one) without any of them are skipped. The groups that the kept cancels call are
 * marked on the way: they come after every list. Returns the end of the copy. */
OVL_MATCH static u32 stream(const u32 **chunk, u32 count, u32 size, u32 *start, u32 *kept, u32 end, u32 at)
{
    u32 *buf = (u32 *)port_scratch_hi(), *packed = buf + (CHUNK_SIZE + 256u + PLACES * INDEX_SIZE) / 4u;
    u32 step = CHUNK_SIZE / (32u * size) * 32u, i, j, active = 0;

    for (i = 0; i < count; i += step) {
        u32 n = count - i < step ? count - i : step, any = active;
        const u32 *c = (*chunk)++;
        const u8 *e = (const u8 *)buf;

        for (j = i >> 5; j < (i + n + 31u) >> 5; j++)
            any |= start[j];
        if (any == 0)
            continue;
        file_read(g_hdr.load + c[0], c[1] - c[0], packed);
        (void)lz4_unpack((const u8 *)packed, (u8 *)buf, (n + 1u) * size);   /* one more: cancel_kept() looks at it */
        moves_set_read += n * size;
        for (j = i; j < i + n; j++, e += size) {
            u32 first = has(start, j), k;

            if (kept) {
                active |= first;
                if (!active)
                    continue;
                if (*(const u16 *)e == end || (size == SIZE_CANCEL && *(const u16 *)e == CALL_END))
                    active = 0;
                else if (size == SIZE_CANCEL && !first && !cancel_kept(e))
                    continue;
                k = ((const u16 *)e)[3];
                if (size == SIZE_CANCEL && *(const u16 *)e == CALL && k >= SHARED_COUNT)
                    start[k >> 5] |= 1u << (k & 31u);
                kept[j >> 5] |= 1u << (j & 31u);
            } else if (!first)
                continue;
            if (at + size > POOL_SIZE)
                moves_fault(3, at);
            for (k = 0; k < size; k += 2)
                *(u16 *)(moves_dyn + at + k) = *(const u16 *)(e + k);
            at += size;
        }
    }
    return at;
}

static void relocate_reaction(u32 *r)
{
    static const u8 curve[4] = {1, 3, 5, 6};
    u32 i;

    for (i = 0; i < 4; i++)
        r[curve[i]] = r[curve[i]] == 0xFFFFFFFFu ? 0u : (u32)D_8002A9E0 + r[curve[i]];
}

static u32 move_ref(const u8 *m, u32 k)
{
    return k == L_HITS ? *(const u16 *)(m + 0x14) : *(const u32 *)(m + g_hdr.kind[k].field);
}

static void move_ref_set(u8 *m, u32 k, u32 off)
{
    if (k == L_HITS)
        *(u16 *)(m + 0x14) = (u16)(off / 10u);
    else
        *(u32 *)(m + g_hdr.kind[k].field) = (u32)moves_dyn + off;
}

static u32 round_up(u32 v, u32 m)
{
    return (v + m - 1u) / m * m;
}

/* The entries that the entry c, of type 0x800D, calls. */
void *port_cancel_call(const void *c)
{
    u32 n = ((const u16 *)c)[3];

    return n < SHARED_COUNT ? cancels_shared + n * SIZE_CANCEL : g_cancels + (n - SHARED_COUNT) * SIZE_CANCEL;
}

/* Rows 40 and 41 of char_voice_table: the lists of the guests, or those of Yoshimitsu when they are not loaded. */
static void voices_bind(void)
{
    const u8 *b;
    u32 i, k;

    for (i = 0; i < 2; i++)
        for (b = g_voices[i], k = 0; k < 3; k++)
            char_voice_table[40 + i][k] = b ? (u32)(b + ((const u16 *)b)[k]) : char_voice_table[4][k];
}

const void *moves_ps1_guest_script(int id)
{
    const u8 *b = g_voices[(id >> 8) & 1];

    if (b == 0)
        moves_fault(9, (u32)id);
    return b + ((const u16 *)b)[4] + ((const u16 *)(b + ((const u16 *)b)[3]))[id & 0xFF] * 4;
}

/* The last moves looked up: the computer asks for the same ones at each frame. */
#define MEMO    512u
static struct { u16 key, move; } g_memo[MEMO];  /* slot and logical number + 1; place among the moves of the set */

static void bind(u32 slot)
{
    u32 i;

    for (i = 0; i < MEMO; i++)
        g_memo[i].key = 0;
    g_slot[slot].dir = 0;
    for (i = 0; g_built && i < match_places; i++)
        if (match_tables[i] == g_slot[slot].table)
            g_slot[slot].dir = g_dir[i];
}

OVL_MATCH void OVL_ENTRY(moves_ps1_match_build)(void)
{
    struct work *w = (struct work *)port_scratch_lo();
    u32 i, j, k, at, base[LISTS], n;
    const u32 *chunk = w->chunk;
    struct marks *l;

    if (match_places != 4u)
        moves_fault(4, match_places);
    unknown_styles_place();
    clear(w, sizeof(*w));
    clear(g_phys, sizeof(g_phys));
    moves_set_read = 0;

    select_moves(w);
    for (i = 0; i < match_places; i++) {
        const u16 *index = index_of(i);
        for (j = 0; w->same[i] == i && j < SET_LOGICAL; j++)
            if (has(w->sel[i], j))
                g_phys[index[j] >> 5] |= 1u << (index[j] & 31u);
    }
    g_moves_n = rank_fill(g_phys, g_phys_rank, PHYS_WORDS);

    /* Moves first: they give the lists to keep, and the kept hit lists give the reaction sets. */
    g_moves_off = 0;
    at = stream(&chunk, g_hdr.n_moves, SIZE_MOVE, g_phys, 0, 0, 0);
    for (i = 0; i < g_moves_n; i++)
        for (k = 0; k < LISTS; k++) {
            u32 ref = move_ref(moves_dyn + i * SIZE_MOVE, k);
            if (ref != 0xFFFFFFFFu)
                w->list[k].start[ref >> 5] |= 1u << (ref & 31u);
        }
    for (k = 0; k < LISTS; k++) {
        l = &w->list[k];
        at = base[k] = round_up(at, k == L_HITS ? 10u : 4u);
        at = stream(&chunk, g_hdr.n_list[k], g_hdr.kind[k].size, l->start, l->kept, g_hdr.kind[k].end, at);
        (void)rank_fill(l->kept, l->rank, LIST_WORDS);
        if (k == L_HITS)
            n = (at - base[k]) / 10u;
    }
    g_cancels = moves_dyn + base[L_CANCELS];
    for (i = base[L_CANCELS], l = &w->list[L_CANCELS]; i + SIZE_CANCEL <= base[L_CANCELS + 1u]; i += SIZE_CANCEL) {
        u16 *c = (u16 *)(moves_dyn + i);
        if (c[0] != CALL || c[3] < SHARED_COUNT)
            continue;
        j = rank_of(l->kept, l->rank, c[3]);
        c[3] = (u16)(SHARED_COUNT + j);
        for (k = 0; *(u16 *)(g_cancels + (j + k) * SIZE_CANCEL) != CALL_END; k++)
            ;
        ((u8 *)c)[13] = (u8)k;          /* the computer reads this number, not the end mark */
    }
    for (i = 0; i < g_moves_n; i++)
        for (k = 0; k < LISTS; k++) {
            u8 *m = moves_dyn + i * SIZE_MOVE;
            u32 ref = move_ref(m, k);
            if (ref == 0xFFFFFFFFu)
                *(u32 *)(m + g_hdr.kind[k].field) = 0;
            else
                move_ref_set(m, k, base[k] + rank_of(w->list[k].kept, w->list[k].rank, ref) * g_hdr.kind[k].size);
        }

    for (i = 0; i < n; i++) {
        u16 *h = (u16 *)(moves_dyn + base[L_HITS] + i * 10u);
        w->react[h[2] >> 5] |= 1u << (h[2] & 31u);
        w->react[h[3] >> 5] |= 1u << (h[3] & 31u);
    }
    (void)rank_fill(w->react, w->react_rank, LIST_WORDS / 8u);
    at = j = round_up(at, SIZE_REACT);
    at = stream(&chunk, g_hdr.n_react, SIZE_REACT, w->react, 0, 0, at);
    for (i = j; i < at; i += SIZE_REACT)
        relocate_reaction((u32 *)(moves_dyn + i));
    for (i = 0; i < n; i++) {
        u16 *h = (u16 *)(moves_dyn + base[L_HITS] + i * 10u);
        h[2] = (u16)(j / SIZE_REACT + rank_of(w->react, w->react_rank, h[2]));
        h[3] = (u16)(j / SIZE_REACT + rank_of(w->react, w->react_rank, h[3]));
    }

    for (i = 0; i < match_places; i++) {
        const u16 *index = index_of(i);
        struct dir *d;

        if (w->same[i] != i) {
            g_dir[i] = g_dir[w->same[i]];
            continue;
        }
        at = round_up(at, 4u);
        d = g_dir[i] = (struct dir *)(moves_dyn + at);
        if (at + sizeof(*d) + SET_LOGICAL * 2u > POOL_SIZE)
            moves_fault(5, at);
        for (j = 0; j < SET_WORDS; j++)
            d->bits[j] = w->sel[i][j];
        n = rank_fill(d->bits, d->rank, SET_WORDS);
        for (j = 0, k = 0; j < SET_LOGICAL; j++)
            if (has(d->bits, j))
                d->move[k++] = (u16)rank_of(g_phys, g_phys_rank, index[j]);
        at += (u32)((u8 *)&d->move[n] - (u8 *)d);
    }
    at = round_up(at, 4u);
    for (i = 0; i < 4; i++) {
        k = match_tables[i] - TABLES_TTT;
        if (k >= 2u || g_voices[k])
            continue;
        if (at + VOICE_SIZE > POOL_SIZE)
            moves_fault(5, at);
        file_read(g_hdr.voices + k * VOICE_SIZE, VOICE_SIZE, moves_dyn + at);
        g_voices[k] = moves_dyn + at;
        at += VOICE_SIZE;
    }
    voices_bind();
    moves_set_bytes = at;
    if (at > moves_set_peak)
        moves_set_peak = at;
    at = round_up(at, 16u);
    late_clear(at, at + LATE_SIZE);
    if (at + LATE_SIZE > POOL_SIZE)
        moves_fault(6, at);
    g_built = 1;
    for (i = 0; i < 4; i++)
        bind(i);
}

/* The moves of the four fighters, SIZE_MOVE bytes each. */
OVL_MATCH const u8 *moves_ps1_set_moves(u32 *n)
{
    *n = g_moves_n;
    return moves_dyn + g_moves_off;
}

/* What the set leaves free, for the animation store. */
void *moves_ps1_spare(u32 *size)
{
    *size = g_built ? FULL_SIZE - (g_late_base + LATE_SIZE) : 0u;
    return moves_dyn + g_late_base + LATE_SIZE;
}

/* --- Moves outside the set. */

/* A list with calls of groups (guests): the entries of the groups take the place of the calls. */
static u32 late_calls(u32 first, u32 at)
{
    u32 i, n = 0, back = 0, buf[8];
    u16 *b = (u16 *)buf;

    for (i = first;; i++) {
        u32 off = g_hdr.list[L_CANCELS] + i * SIZE_CANCEL, k;

        file_read(off & ~3u, 16, buf);
        for (k = 0; k < 7u; k++)
            ((u16 *)(moves_dyn + at + n * SIZE_CANCEL))[k] = b[k + (off >> 1 & 1u)];
        b = (u16 *)(moves_dyn + at + n * SIZE_CANCEL);
        if (b[0] == CALL && b[3] >= SHARED_COUNT) {
            back = i;
            i = b[3] - 1u;
        } else if (b[0] == CALL_END)
            i = back;
        else
            n++;
        if (b[0] == g_hdr.kind[L_CANCELS].end)
            return at + n * SIZE_CANCEL;
        b = (u16 *)buf;
    }
}

static u32 late_list(u32 k, u32 first, u32 at)
{
    u32 size = g_hdr.kind[k].size, step = k == L_CANCELS ? 8u : 4u, i = 0, j;

    for (;; i += step) {
        u8 *e = moves_dyn + at + i * size;

        file_read(g_hdr.list[k] + (first + i) * size, step * size, e);
        for (j = 0; j < step; j++) {
            const u16 *l = (const u16 *)(e + j * size);

            if (k == L_CANCELS && l[0] == CALL && l[3] >= SHARED_COUNT)
                return late_calls(first, at);
            if (l[0] == g_hdr.kind[k].end)
                return at + (i + j + 1u) * size;
        }
    }
}

static void *late_load(u32 key, u32 phys)
{
    u32 at, off, k, i;
    u8 *m;

    if (g_late_at + LATE_WORST > g_late_end || g_late_n == LATE_MAX) {
        if (D_8024356A != 4 && g_late_end != POOL_SIZE) {   /* no fight: take the place of the animations */
            anims_curves_store_drop();
            g_late_end = POOL_SIZE;
        }
        if (g_late_at + LATE_WORST > g_late_end || g_late_n == LATE_MAX)
            late_clear(g_late_base, g_late_end);
    }
    off = g_late_at;
    m = moves_dyn + off;
    at = off + SIZE_MOVE;
    file_read(g_hdr.moves + phys * SIZE_MOVE, SIZE_MOVE, m);
    for (k = 0; k < LISTS; k++) {
        u32 ref = move_ref(m, k), from;

        if (ref == 0xFFFFFFFFu) {
            *(u32 *)(m + g_hdr.kind[k].field) = 0;
            continue;
        }
        from = round_up(at, k == L_HITS ? 10u : 4u);
        at = late_list(k, ref, from);
        move_ref_set(m, k, from);
        if (k != L_HITS)
            continue;
        i = from;
        for (from = at; i < from; i += 10u) {
            u16 *h = (u16 *)(moves_dyn + i);
            u32 r;
            for (r = 2; r < 4; r++) {
                at = round_up(at, SIZE_REACT);
                file_read(g_hdr.react + h[r] * SIZE_REACT, SIZE_REACT, moves_dyn + at);
                relocate_reaction((u32 *)(moves_dyn + at));
                h[r] = (u16)(at / SIZE_REACT);
                at += SIZE_REACT;
            }
        }
    }
    g_late_at = round_up(at, 16u);
    g_late[g_late_n].key = key;
    g_late[g_late_n].phys = (u16)phys;
    g_late[g_late_n++].off = (u16)(off / 16u);
    if (D_8024356A == 4 && D_80243580 == 8)
        moves_missed[moves_round_loads++ & 31u] = key;
    moves_loads++;
    return m;
}

static void *by_phys(u32 key, u32 phys)
{
    u32 i;

    if (g_built && has(g_phys, phys))
        return moves_dyn + g_moves_off + rank_of(g_phys, g_phys_rank, phys) * SIZE_MOVE;
    for (i = 0; i < g_late_n; i++)
        if (g_late[i].phys == phys)
            return moves_dyn + g_late[i].off * 16u;
    return late_load(key, phys);
}

static void *by_file(u32 table, u32 n)
{
    u32 key = table << 13 | n, i;
    u16 phys[2];

    for (i = 0; i < g_late_n; i++)
        if (g_late[i].key == key)
            return moves_dyn + g_late[i].off * 16u;
    file_read(g_hdr.index + ((table * SET_LOGICAL + n) * 2u & ~3u), 4, phys);
    return by_phys(key, phys[(table * SET_LOGICAL + n) & 1u]);
}

/* --- Called by the game (port_ps1.h). */

static void set_close(void)
{
    u32 i;

    g_built = 0;
    match_places = 0;
    late_clear(0, POOL_SIZE);
    g_voices[0] = g_voices[1] = 0;
    voices_bind();
    for (i = 0; i < 4; i++)
        bind(i);
}

void moves_ps1_match_reset(void)
{
    moves_ps1_init();
    set_close();
}

/* match_load() announces the two fighters of side 0, then those of side 1. */
void moves_ps1_preload_table(s32 table)
{
    if (match_places < 4u)
        match_tables[match_places++] = (u8)table;
}

void moves_ps1_fill_slot(s32 slot, s32 table)
{
    moves_ps1_init();
    if ((u32)slot >= 4u)
        moves_fault(7, (u32)slot);
    g_slot[slot].table = table < 0 ? 0u : (u32)table >= g_hdr.tables ? g_hdr.tables - 1u : (u32)table;
    bind((u32)slot);
    char_data_ptrs[slot] = (void **)&g_slot[slot];
}

void *moves_ps1_dir_get(const void *dir_ptr, s32 n)
{
    u32 s = ((u32)dir_ptr - (u32)g_slot) / sizeof(g_slot[0]), un = (u32)n, key = (s << 13 | un) + 1u;
    u32 k = (un + s * 160u) % MEMO;
    const struct dir *d;

    if (g_memo[k].key == key)
        return moves_dyn + g_moves_off + g_memo[k].move * SIZE_MOVE;
    d = g_slot[s].dir;
    if (un >= SET_LOGICAL)
        moves_fault(8, un);
    if (d && has(d->bits, un)) {
        g_memo[k].key = (u16)key;
        g_memo[k].move = d->move[rank_of(d->bits, d->rank, un)];
        return moves_dyn + g_moves_off + g_memo[k].move * SIZE_MOVE;
    }
    return by_file(g_slot[s].table, un);
}

void *moves_ps1_get(s32 slot, s32 n)
{
    return moves_ps1_dir_get(&g_slot[slot], n);
}

s32 moves_ps1_pose_list_test(s32 anim, s16 n)
{
    const u32 *p;

    for (p = g_poses + n; *p != 0xFFFFFFFFu; p++)
        if (*p == (u32)anim)
            return 1;
    return 0;
}

/* Replay records name a move by its physical number, which outlives the set. */
u32 moves_ps1_pack_ptr(const void *ptr)
{
    u32 off = (u32)ptr - (u32)moves_dyn, i, lo = 0, hi = PHYS_WORDS - 1u;

    if (ptr == 0)
        return 0;
    if (g_built && off < g_moves_n * SIZE_MOVE) {
        u32 n = off / SIZE_MOVE, v;
        while (lo < hi) {
            u32 mid = (lo + hi + 1u) >> 1;
            if (g_phys_rank[mid] <= n)
                lo = mid;
            else
                hi = mid - 1u;
        }
        for (v = g_phys[lo], n -= g_phys_rank[lo]; n; n--)
            v &= v - 1u;
        return KEY_PHYS | (lo * 32u + ones((v & -v) - 1u));
    }
    for (i = 0; i < g_late_n; i++)
        if (g_late[i].off * 16u == off)
            return KEY_PHYS | g_late[i].phys;
    return 0;
}

void *moves_ps1_unpack_ptr(u32 tok)
{
    return tok ? by_phys(tok, tok & 0xFFFFu) : 0;
}

#ifndef PORT_CREDITS_TEXT
/* End credits: what the loading of a replay finds in place. The arcade loads its two fighters and the effects again
 * each time; the pages between the replays leave them alone (they only copy the frame to the back of the stage), and
 * the fighter of the player is often the same. 0 to 7: sheets of the hit effects, in the order of D_801957C4; 8 and
 * 9: fighters; 10: particles. */
static u32 credits_held[11];

/* 1 if `id` is what was loaded last in place i. */
s32 port_credits_kept(u32 i, u32 id)
{
    if (D_8024356A != 8 || credits_held[i] == id)
        return D_8024356A == 8;
    credits_held[i] = id;
    return 0;
}

OVL_RANKS void OVL_ENTRY(credits_open)(void)
{
    u32 i;

    for (i = 0; i < 11u; i++)
        credits_held[i] = 0;
    OVL_ENTRY(credits_anims_load)(0);
}

/* A list without duplicates, in increasing order: the order of the disc. What does not fit is read when needed. */
OVL_RANKS static void credits_list_add(struct credits_list *l, u32 v)
{
    u32 i, j;

    for (i = 0; i < l->n && l->v[i] < v; i++)
        ;
    if (l->n == CREDITS_LIST || (i < l->n && l->v[i] == v))
        return;
    for (j = l->n++; j > i; j--)
        l->v[j] = l->v[j - 1u];
    l->v[i] = v;
}

/* Replay `slot` of the credits is about to start: its moves and their animations are read now, not while it plays. */
OVL_RANKS void OVL_ENTRY(replay_moves_load)(s32 slot)
{
    const u32 *r = (const u32 *)(char_work + slot * 0x2D00);
    struct credits_list moves, anims;
    u32 i, k;

    if (g_late_n > LATE_MAX - CREDITS_LIST)     /* no clearing between two moves of the same replay */
        late_clear(g_late_base, g_late_end);
    moves.n = anims.n = 0;
    for (i = 0; i < 240u; i++, r += 12)
        for (k = 0; k < 3u; k++)
            if (r[k])
                credits_list_add(&moves, r[k]);
    for (i = 0; i < moves.n; i++)
        credits_list_add(&anims, *(u32 *)moves_ps1_unpack_ptr(moves.v[i]));
    OVL_ENTRY(credits_anims_load)(&anims);
}
#endif

/* The pool (over 240 KiB) lent to the attract movies, outside the matches. */
OVL_ATTRACT void *OVL_ENTRY(moves_ps1_mdec_buf)(void)
{
    moves_ps1_init();
    set_close();
    anims_curves_store_drop();
    return moves_dyn;
}

/* Animations of a match: every one that its four fighters can reach stays in memory, in the curve format of
 * anim_curves.h, so that none is read from the disc during the rounds. Data: ttt-animc.bin
 * (installer/convert/anims_build.py).
 *
 * The store spans two memories, filled from the most to the least probable animation:
 * - what the reduced move tables leave free in main RAM (moves_set.c; decoded in place);
 * - the part of the VRAM right of the 368-wide framebuffers that the scenery (decor.c) leaves (copied into a small
 *   RAM cache when they start).
 *
 * What finds no room goes to sound RAM. The quality profile is the finest one whose reachable set would fit, but for
 * SPILL_SPARE bytes, if the scenery took nothing: it costs the animations no quality, only a longer way. An animation
 * outside the store (missed by the search of the reachable ones, oversized quartet, scenes without a match) is read
 * from the file into the same RAM cache and counted. */
#include "port.h"
#include "port_ps1.h"
#include "ps1_asm.h"
#include "anim_curves.h"

#define AC_MAGIC        0x33504341u /* "ACP3" */
#define AC_KEYS         128u
#define AC_STEP_MAX     40u
#ifdef PORT_CREDITS_TEXT
#define RAM_MAX         (392u * 1024u)  /* with VRAM_SIZE, all that a location can name */
#else
#define RAM_MAX         (376u * 1024u)
#endif
#define ROW             128u        /* one row of the 64-word wide VRAM strips */
#define VRAM_SIZE       (960u * ROW)
#define CACHE_SIZE      (20u * 1024u)
#define CACHE_SLOTS     32u
#define STORE_MAX       1728u       /* indexed animations */
#define BUCKETS         224u        /* 256 KiB of ROM addresses each */
#define SCRATCH_SIZE    0x13800u    /* within the 82,944 bytes of port_scratch_lo() and port_scratch_hi() */
#define LOC_NONE        0xFFFFu
#define FIRST_PROFILE   9u          /* the finer ones never fit: COPIES of anims_build.py */
#define PROFILES        5u          /* from that one on */
#define AC_LOAD_TABLES  35u
#define COMMON_MAX      800u        /* longest list of ranks (587) */

/* Store locations, in units of 8 bytes: main RAM, then VRAM. */
#define LOC_VRAM        (RAM_MAX / 8u)
#define SPILL_INDEX     0x1000u     /* sound RAM: index {ROM address, location / 8 | words << 16}, by address */
#define SPILL_MAX       1088u
#define SPILL_BLOCK     32u         /* index entries read at once */
#define SPILL_DATA      (SPILL_INDEX + SPILL_MAX * 8u)
#define SPILL_SPARE     12288u      /* no coarser profile for so little, the poses of two partners included (8.4 KB): the
                                     * sounds yield before the animations */
#define SPILL_UNIT      64u         /* a transfer writes whole blocks: each animation starts on one */
#define SPILL_END       SPU_CD_BASE /* above: the CD read-ahead (cdrom.c) */
#define SPILL_LAST      0x66000u    /* some teams take the place of that read-ahead; the sounds get the rest */

struct file_hdr {
    u32 magic, n, profiles, tables;
    u32 codes, keys, order, prof, prof_step, own, inflicted;
    u32 load;                       /* loading_section() of installer/convert/anims_build.py */
};

struct slot {
    u32 rom;                        /* 0: free */
    u16 off, len;                   /* in the cache, units of 8 bytes */
    u16 head;                       /* start of the record inside the slot, in bytes */
    u32 clock;
};

static struct file_hdr g_hdr;
static s32 g_fd;
static u32 g_keys[AC_KEYS], g_step;
static s16 g_profile;               /* -1: no store */
static u8 g_vram_ready;
static u8 g_vram_held;              /* the VRAM share waits in port_scratch_hi() (anims_ps1_match_preload) */

static u32 *g_ram;
static u32 g_cache[CACHE_SIZE / 4u];
static struct slot g_slots[CACHE_SLOTS];
static u32 g_clock;
static u32 g_ram_lo;                /* first location of the main RAM share that the moves leave free */
static u32 g_spill_n, g_spill_first[SPILL_MAX / SPILL_BLOCK];  /* entries; first address of each block */

static u16 g_bucket[BUCKETS + 1u];  /* first index entry of each bucket, entries by increasing ROM address */
static u16 g_key[STORE_MAX];        /* ROM address / 4, low 16 bits */
static u16 g_loc[STORE_MAX];
static u8 g_len[STORE_MAX];         /* record size, units of 64 bytes */

#define ROOTS           8u
#define BONES           6u
#define LEADS           2u          /* the last decoders run ahead (anims_curves_ahead) */
static struct ac_root g_root[ROOTS + LEADS];
static struct ac_bones g_bones[BONES + LEADS];
static struct { u32 rom, clock; } g_root_of[ROOTS + LEADS], g_bones_of[BONES + LEADS];

/* The animations that play: the last frame asked for, and for how many frames of the game that still counts. */
static struct lead {
    u32 rom;
    s16 t;
    u8 fresh;
} g_lead[LEADS];

/* Counters: service menu, or debugger. */
volatile u32 anims_err, anims_err_info;
u32 anims_hits, anims_misses, anims_round_misses, anims_evictions, anims_bytes_read;
u32 anims_peak_used, anims_preloads;
u32 animc_profile, animc_count, animc_dropped, animc_bytes;     /* last match */
u32 animc_vram_reads;
u32 animc_restarts, animc_steps, animc_steps_max;               /* bone decoder */
u32 animc_negative;
u32 animc_spilled, animc_spill_bytes, animc_spu_reads, animc_disc_left;  /* sound RAM store, last match */
u32 animc_spill_end;                                             /* end of that store */
u32 animc_fresh;                                                 /* read for the last change of style */
u32 animc_missed[64];                                            /* addresses read during rounds */

static void fault(u32 code, u32 info)
{
    anims_err = code;
    anims_err_info = info;
    for (;;)
        ;
}

static void file_read(u32 off, u32 len, void *dst)
{
    pc_lseek(g_fd - 1, off, 0);
    pc_read(g_fd - 1, len, dst);
}

static int in_round(void)
{
    return D_8024356A == 4 && D_80243580 == 8;
}

/* --- VRAM strips. With the scenery, which has (448,0) 64 x 480 and (384,256) 64 x 64: rows 0-159 at (384,320), 160-415
 * at (384,0). Without it: rows 0-479 at (448,0), 480-703 at (384,256), 704-959 at (384,0). The last strip is the page
 * of Ogre's fire when he fights. */

static const u16 zone_part[] = {0, 160, 416}, zone_full[] = {0, 480, 704, 960};
u8 animc_scenery;                           /* room left to decor.c in this match */

#define ZONE_ROW        (animc_scenery ? zone_part : zone_full)

static u32 zones_count(void)
{
    return (animc_scenery ? 2u : 3u) - (fx_fire_page_needed() != 0);
}

/* Rows read before the video output is blanked: all of them with the scenery. */
static u32 zones_first(void)
{
    return animc_scenery ? zone_part[zones_count()] : 480u;
}

static void vram_rect(RECT *r, u32 row, u32 rows)
{
    r->x = 384;
    if (animc_scenery)
        r->y = (s16)(row < 160 ? row + 320u : row - 160u);
    else {
        r->x = row < 480 ? 448 : 384;
        r->y = (s16)(row < 480 ? row : row < 704 ? row - 224u : row - 704u);
    }
    r->w = 64;
    r->h = (s16)rows;
}

/* --- Start-up and match loading. */

static void anims_ps1_init(void)
{
    u8 codes[AC_TABLES * AC_SYMS];
    u32 i;
    s32 fd;

    if (g_fd != 0)
        return;
    fd = pc_open("ttt-animc.bin", 0);
    if (fd < 0)
        fault(1, 0);
    g_fd = fd + 1;
    file_read(0, sizeof(g_hdr), &g_hdr);
    g_step = (g_hdr.n + AC_KEYS - 1u) / AC_KEYS;
    if (g_hdr.magic != AC_MAGIC || g_step > AC_STEP_MAX)
        fault(2, g_hdr.magic);
    file_read(g_hdr.codes, sizeof(codes), codes);
    ac_tables_init(codes);
    for (i = 0; i < AC_KEYS; i++) {
        g_keys[i] = 0xFFFFFFFFu;
        if (i * g_step < g_hdr.n)
            file_read(g_hdr.keys + i * g_step * 4u, 4, &g_keys[i]);
    }
    g_profile = -1;
}

static void decoders_close(void)
{
    u32 i;

    for (i = 0; i < CACHE_SLOTS; i++)
        g_slots[i].rom = 0;
    for (i = 0; i < ROOTS + LEADS; i++)
        g_root_of[i].rom = 0;
    for (i = 0; i < BONES + LEADS; i++)
        g_bones_of[i].rom = 0;
    for (i = 0; i < LEADS; i++)
        g_lead[i].rom = 0;
}

void anims_ps1_match_reset(void)
{
    anims_ps1_init();
    decoders_close();
    g_spill_n = 0;
    g_profile = -1;
    g_vram_ready = g_vram_held = 0;
}

/* The main RAM share is about to be reused (menus, movies): back to the file. */
void anims_curves_store_drop(void)
{
    decoders_close();
    g_profile = -1;
}

void anims_ps1_vram_drop(void)
{
    g_vram_ready = 0;
}

/* Tables of the file, kept in the scratch buffers during the loading. */
struct work {
    u32 *keys;
    u16 *order, *words, *loc;
    u32 *offs;
    u32 *sel;
};

OVL_MATCH static void work_buffers(struct work *w)
{
    u8 *p = port_scratch_lo();
    u32 n = g_hdr.n;

    w->keys = (u32 *)p;
    w->offs = w->keys + n;
    w->order = (u16 *)(w->offs + n);
    w->words = w->order + ((n + 1u) & ~1u);
    w->loc = w->words + ((n + 1u) & ~1u);
    w->sel = (u32 *)(w->loc + ((n + 1u) & ~1u));
    if ((u8 *)(w->sel + 2u * ((n + 31u) / 32u)) > p + SCRATCH_SIZE)
        fault(3, n);
}

/* Head of the section `load`, then what is unpacked from it, in port_scratch_hi(). */
struct load {
    u32 at[AC_LOAD_TABLES + 2u];    /* packed block of each table, one more than there are; number of common ones */
    u32 start[PROFILES * (AC_LOAD_TABLES + 1u)];    /* per profile: common animations, then those of each table */
    u16 common[COMMON_MAX];         /* their ranks, in the order of the disc */
    u16 list[PLACES][COMMON_MAX];   /* the same for the tables of the match, by increasing number */
    u16 lists[PLACES], table[PLACES], tables;
};

/* The tables of the match, in one pass over the disc: w->keys, w->order, the animations that the quartet can reach
 * (w->sel) and, once the profile is known (sizes_read), w->offs. Compiled for size: its window is nearly full. */
__attribute__((optimize("Os"))) OVL_MATCH static struct load *load_open(const struct work *w)
{
    struct load *l = (struct load *)port_scratch_hi();
    u32 n = g_hdr.n, words = (n + 31u) / 32u, tables = g_hdr.tables, i, j, k, m, at;
    u32 rows = 2u * AC_LOAD_TABLES * words;
    u32 *bits = (u32 *)(l + 1), *more = bits + rows, *packed = more + 1u + COMMON_MAX / 2u;

    if (tables != AC_LOAD_TABLES)
        fault(9, tables);
    file_read(g_hdr.load, sizeof(l->at) + sizeof(l->start) + sizeof(l->common), l);
    if (l->at[tables + 1u] > COMMON_MAX)
        fault(9, l->at[tables + 1u]);
    at = g_hdr.load + sizeof(l->at) + sizeof(l->start) + ((l->at[tables + 1u] * 2u + 3u) & ~3u);
    file_read(at, n * 4u, w->keys);
    file_read(at + n * 4u, n * 2u, w->order);

    for (i = 0; i < 2u * words; i++)
        w->sel[i] = 0;
    for (l->tables = 0, k = 0; k < tables; k++) {
        for (j = 0; j < match_places && match_tables[j] != k; j++)
            ;
        if (j == match_places)
            continue;
        file_read(g_hdr.load + l->at[k], l->at[k + 1u] - l->at[k], packed);
        (void)lz4_unpack((const u8 *)packed, (u8 *)bits, rows * 4u + 4u);
        if (*more > COMMON_MAX)
            fault(9, *more);
        (void)lz4_unpack((const u8 *)packed, (u8 *)bits, rows * 4u + 4u + ((*more * 2u + 3u) & ~3u));
        for (j = 0; j < *more; j++)
            l->list[l->tables][j] = ((u16 *)(more + 1))[j];
        l->lists[l->tables] = (u16)*more;
        l->table[l->tables++] = (u16)k;
        for (j = 0; j < match_places; j++)      /* its own with its partner, then those that each opponent inflicts */
            for (m = 0; match_tables[j] == k && m < match_places; m++) {
                u32 tie = place_tie(j, m);
                const u32 *row = bits + ((tie == 1u ? tables : 0u) + match_tables[m]) * words;

                for (i = 0; tie && i < words; i++)
                    w->sel[i] |= row[i];
            }
    }
    return l;
}

OVL_MATCH static void sizes_read(const struct work *w, const struct load *l, u32 k)
{
    file_read(g_hdr.load + l->at[AC_LOAD_TABLES] + (k - FIRST_PROFILE) * ((g_hdr.n * 2u + 3u) & ~3u), g_hdr.n * 2u,
        w->words);
}

/* Places of the selected animations in the copy of profile k: several blocks may hold one, the first is taken. */
OVL_MATCH static void offsets_find(const struct work *w, const struct load *l, u32 k)
{
    const u32 *start = l->start + (k - FIRST_PROFILE) * (AC_LOAD_TABLES + 1u);
    u32 b, i;

    for (i = 0; i < g_hdr.n; i++)
        w->offs[i] = 0;
    for (b = 0; b <= l->tables; b++) {
        const u16 *list = b ? l->list[b - 1u] : l->common;
        u32 m = b ? l->lists[b - 1u] : l->at[AC_LOAD_TABLES + 1u], at = b ? start[1u + l->table[b - 1u]] : start[0];

        for (i = 0; i < m; i++) {
            if (w->offs[list[i]] == 0)
                w->offs[list[i]] = at;
            at += w->words[list[i]] * 4u;
        }
    }
    for (i = 0; i < g_hdr.n; i++)
        if ((w->sel[i >> 5] >> (i & 31u) & 1u) && w->offs[i] == 0)
            fault(10, i);
}

/* Place the selected animations in main RAM, then in the strips of VRAM; returns how many find no room, and in
 * *need the sound RAM they take. */
OVL_MATCH static u32 place(const struct work *w, u32 *need)
{
    const u16 *row = ZONE_ROW;
    u32 next[4], end[4], i, z, left = 0, count = 0, bytes = 0, zones = 1u + zones_count();

    *need = 0;

    next[0] = g_ram_lo;
    end[0] = LOC_VRAM;
    for (z = 0; z + 1u < zones; z++) {
        next[1 + z] = LOC_VRAM + row[z] * (ROW / 8u);
        end[1 + z] = LOC_VRAM + row[z + 1] * (ROW / 8u);
    }
    for (i = 0; i < g_hdr.n; i++)
        w->loc[i] = LOC_NONE;
    for (i = 0; i < g_hdr.n; i++) {
        u32 r = w->order[i], size = (w->words[r] + 1u) >> 1;
        if (!(w->sel[r >> 5] >> (r & 31u) & 1u))
            continue;
        for (z = 0; z < zones; z++)
            if (next[z] + size <= end[z])
                break;
        if (z == zones || count == STORE_MAX) {
            left++;
            *need += (w->words[r] * 4u + SPILL_UNIT - 1u) & ~(SPILL_UNIT - 1u);
            continue;
        }
        w->loc[r] = (u16)next[z];
        next[z] += size;
        bytes += size * 8u;
        count++;
    }
    animc_count = count;
    animc_bytes = bytes;
    return left;
}

/* Heap sort by file offset: moves list[top] down within list[0, end). */
OVL_MATCH static void sift(const struct work *w, u16 *list, u32 top, u32 end)
{
    u32 r = list[top];

    for (;;) {
        u32 c = 2u * top + 1u;
        if (c >= end)
            break;
        if (c + 1u < end && w->offs[list[c + 1u]] > w->offs[list[c]])
            c++;
        if (w->offs[list[c]] <= w->offs[r])
            break;
        list[top] = list[c];
        top = c;
    }
    list[top] = (u16)r;
}

OVL_MATCH static void sort_by_offset(const struct work *w, u16 *list, u32 m)
{
    u32 k;
    u16 t;

    for (k = m / 2u; k-- > 0;)
        sift(w, list, k, m);
    for (k = m; k-- > 1;) {
        t = list[0];
        list[0] = list[k];
        list[k] = t;
        sift(w, list, 0, k);
    }
}

/* Read the records located in [from, to) into buf, which stands for location `base`, in the order of the file, so that
 * the disc goes forward (where each record goes does not depend on it). w->order, which place() has used already, is
 * overwritten with that list. */
OVL_MATCH static void stage(const struct work *w, u32 from, u32 to, u32 base, u32 *buf)
{
    u16 *list = w->order;
    u32 i, m = 0;

    for (i = 0; i < g_hdr.n; i++)
        if (w->loc[i] >= from && w->loc[i] < to)
            list[m++] = (u16)i;
    sort_by_offset(w, list, m);
    for (i = 0; i < m; i++) {
        u32 r = list[i];
        file_read(w->offs[r], w->words[r] * 4u, buf + (w->loc[r] - base) * 2u);
        anims_bytes_read += w->words[r] * 4u;
    }
}

static struct slot *cache_alloc(u32 need);

/* The whole store in one pass over the disc: main RAM, the VRAM share if `held` (kept in port_scratch_hi() until the
 * first round), and what place() left out, which goes to sound RAM so that nothing is read from the disc during a
 * round. The latter passes through the animation cache (free while the match loads); its index follows, in the order
 * of the ROM addresses. Uses w->sel, whose second half marks what sound RAM holds, and w->order. */
OVL_MATCH static void store_read(const struct work *w, u32 held)
{
    u8 *buf = (u8 *)g_cache;
    u16 *list = w->order;
    u32 i, m = 0, at = 0, from = SPILL_DATA, n = 0, *e = g_cache, *hi = (u32 *)port_scratch_hi();
    u32 *spilled = w->sel + (g_hdr.n + 31u) / 32u;

    animc_spilled = animc_spill_bytes = animc_disc_left = 0;
    for (i = 0; i < g_hdr.n; i++)
        if ((w->sel[i >> 5] >> (i & 31u) & 1u) && (held || w->loc[i] < LOC_VRAM || w->loc[i] == LOC_NONE))
            list[m++] = (u16)i;
    sort_by_offset(w, list, m);
    for (i = 0; i < m; i++) {
        u32 r = list[i], bytes = w->words[r] * 4u, size = (bytes + SPILL_UNIT - 1u) & ~(SPILL_UNIT - 1u);
        u32 loc = w->loc[r];

        if (loc != LOC_NONE) {
            file_read(w->offs[r], bytes, loc < LOC_VRAM ? g_ram + loc * 2u : hi + (loc - LOC_VRAM) * 2u);
            anims_bytes_read += bytes;
            continue;
        }
        if (n == SPILL_MAX || size > CACHE_SIZE || from + at + size + 64u > SPILL_LAST) {
            animc_disc_left++;          /* stays on the disc */
            continue;
        }
        if (from + at + size > SPILL_END)
            cd_rings_hold(from + at + size);
        if (at + size > CACHE_SIZE) {
            spu_store_write(from, buf, at);
            from += at;
            at = 0;
        }
        file_read(w->offs[r], bytes, buf + at);
        w->loc[r] = (u16)((from + at) >> 3);
        spilled[r >> 5] |= 1u << (r & 31u);
        at += size;
        n++;
        animc_spill_bytes += size;
    }
    if (at)
        spu_store_write(from, buf, at);
    animc_spill_end = from + at;
    m = 0;
    for (i = 0; i < g_hdr.n; i++) {     /* index, in the order of the ROM addresses (w->keys is sorted) */
        if (!(spilled[i >> 5] >> (i & 31u) & 1u))
            continue;
        if (m % SPILL_BLOCK == 0)
            g_spill_first[m / SPILL_BLOCK] = w->keys[i];
        e[2u * m] = w->keys[i];
        e[2u * m + 1u] = w->loc[i] | (u32)w->words[i] << 16;
        m++;
    }
    if (m)
        spu_store_write(SPILL_INDEX, e, m * 8u);
    g_spill_n = m;
    animc_spilled = m;
    decoders_close();                   /* the cache has been overwritten */
}

/* Animation `rom` from sound RAM into the cache, or 0 if it is not there. */
static struct slot *spill_load(u32 rom)
{
    u32 ent[SPILL_BLOCK * 2u], b, n, i, words;
    struct slot *s;

    if (g_spill_n == 0 || g_profile < 0 || rom < g_spill_first[0])
        return 0;
    for (b = (g_spill_n - 1u) / SPILL_BLOCK; b > 0 && g_spill_first[b] > rom; b--)
        ;
    n = g_spill_n - b * SPILL_BLOCK < SPILL_BLOCK ? g_spill_n - b * SPILL_BLOCK : SPILL_BLOCK;
    if (!spu_store_read(SPILL_INDEX + b * SPILL_BLOCK * 8u, ent, n * 8u))
        return 0;                       /* unreadable: from the disc (record) */
    for (i = 0; i < n && ent[2u * i] != rom; i++)
        ;
    if (i == n)
        return 0;
    words = ent[2u * i + 1u] >> 16;
    s = cache_alloc(((words + 1u) >> 1) + 8u);  /* + 64 bytes: the DMA reads whole blocks */
    if (!spu_store_read((ent[2u * i + 1u] & 0xFFFFu) * 8u, g_cache + s->off * 2u, words * 4u))
        return 0;
    s->head = 0;
    animc_spu_reads++;
    return s;
}

OVL_MATCH static void build_index(const struct work *w)
{
    u32 r, i = 0, b = 0;

    for (r = 0; r < g_hdr.n; r++) {
        if (w->loc[r] == LOC_NONE)
            continue;
        while (b <= w->keys[r] >> 18)
            g_bucket[b++] = (u16)i;
        g_key[i] = (u16)(w->keys[r] >> 2);
        g_loc[i] = w->loc[r];
        g_len[i++] = (u8)((w->words[r] + 15u) >> 4);
    }
    while (b <= BUCKETS)
        g_bucket[b++] = (u16)i;
}

/* The main RAM share ends where the pool of the moves ends, whatever the moves take before it: an animation keeps its
 * place when they change (anims_ps1_round_change). */
OVL_MATCH static void ram_share(void)
{
    u32 size, share;
    u8 *p = moves_ps1_spare(&size);

    share = size < RAM_MAX ? size : RAM_MAX;
    g_ram = (u32 *)(p + size - RAM_MAX);
    g_ram_lo = (RAM_MAX - share) / 8u;
}

/* End of match_load(), loading screen displayed: choose the profile, load the store. With the scenery, the VRAM share
 * waits in port_scratch_hi(): only sound_match_load() comes after, and it uses the other buffer. */
OVL_MATCH void OVL_ENTRY(anims_ps1_match_preload)(void)
{
    struct work w;
    const struct load *l;
    u32 k, need;

    ram_share();
    work_buffers(&w);
    animc_scenery = 0;
    l = load_open(&w);
    for (k = FIRST_PROFILE;; k++) {
        sizes_read(&w, l, k);
        (void)place(&w, &need);
        if (need <= SPILL_SPARE || k == g_hdr.profiles - 1u)
            break;
    }
    /* About one team in 600 needs more sound RAM than there is: it fights without scenery rather than lose anything. */
    animc_scenery = 1;
    animc_dropped = place(&w, &need);
    if (animc_dropped > SPILL_MAX || SPILL_DATA + need + 64u > SPILL_END) {
        animc_scenery = 0;
        animc_dropped = place(&w, &need);
    }
    offsets_find(&w, l, k);
    animc_profile = k;
    g_profile = (s16)k;
    build_index(&w);
    g_vram_held = animc_scenery;
    store_read(&w, g_vram_held);
}

/* Start of the first round: the VRAM share, unless it waits already. What the scratch buffer holds is read before the
 * video output is blanked, the rest after (vram.c). The scratch buffers are free again, hence the second computation of
 * the same placement. */
OVL_MATCH void OVL_ENTRY(anims_ps1_match_residents)(void)
{
    struct work w;
    const struct load *l;
    u32 need;

    if (g_profile < 0 || g_vram_held)
        return;
    work_buffers(&w);
    l = load_open(&w);
    sizes_read(&w, l, (u32)g_profile);
    offsets_find(&w, l, (u32)g_profile);
    (void)place(&w, &need);
    stage(&w, LOC_VRAM, LOC_VRAM + zones_first() * (ROW / 8u), LOC_VRAM, (u32 *)port_scratch_hi());
}

OVL_MATCH void OVL_ENTRY(anims_ps1_residents_upload)(void)
{
    struct work w;
    u32 *buf = (u32 *)port_scratch_hi(), i, rows = zones_first();
    const u16 *row = ZONE_ROW;
    RECT r;

    if (g_profile < 0)
        return;
    work_buffers(&w);
    for (i = 0; i < zones_count(); i++) {
        if (row[i] == rows) {                   /* the first part has gone: the rest is read now */
            u32 base = LOC_VRAM + rows * (ROW / 8u);

            DrawSync(0);
            stage(&w, base, LOC_VRAM + row[zones_count()] * (ROW / 8u), base, buf);
        }
        vram_rect(&r, row[i], (u32)row[i + 1] - row[i]);
        LoadImage(&r, buf + (row[i] < rows ? row[i] : row[i] - rows) * (ROW / 4u));
    }
    DrawSync(0);
    /* These buffers are reused to decode hit-FX sheets, whose reader goes on as long as it finds TIM headers. */
    for (i = 0; i < SCRATCH_SIZE / 4u; i++)
        buf[i] = w.keys[i] = 0;
    g_vram_held = 0;
    g_vram_ready = 1;
}

/* --- Another style for Mokujin / Tetsujin between two rounds. */

static s32 store_find(u32 rom);

#define ROUND_MAPS 0x8000u              /* in port_scratch_hi(), after what passes there: an animation or the index */

struct space {                          /* map: one bit per unit, 1 = taken */
    u32 *map;
    u32 lo, end, cur, fail;             /* last place given; smallest size that found no room */
};

OVL_MATCH static void space_take(struct space *s, u32 at, u32 size)
{
    for (; size; size--, at++)
        s->map[at >> 5] |= 1u << (at & 31u);
}

/* Room for `size` units, from the last place given on, then from the start. A record never crosses the limit between
 * main RAM and VRAM nor between two strips (no such limit in the numbers used for sound RAM). */
OVL_MATCH static u32 space_find(struct space *s, u32 size)
{
    u32 pass, at, run, limit = ZONE_ROW[1], limit2 = ZONE_ROW[2];

    if (size >= s->fail)
        return LOC_NONE;
    for (pass = 0; pass < 2; pass++) {
        for (run = 0, at = pass ? s->lo : s->cur; at < s->end;) {
            if (at == LOC_VRAM || at == LOC_VRAM + limit * (ROW / 8u) || at == LOC_VRAM + limit2 * (ROW / 8u))
                run = 0;
            if ((at & 31u) == 0 && s->map[at >> 5] == 0xFFFFFFFFu) {
                run = 0;
                at += 32u;
                continue;
            }
            run = s->map[at >> 5] >> (at & 31u) & 1u ? 0 : run + 1u;
            at++;
            if (run == size) {
                space_take(s, at - size, size);
                s->cur = at;
                return at - size;
            }
        }
    }
    s->fail = size;
    return LOC_NONE;
}

/* `units` of 8 bytes from src to the VRAM strips: end of a row, whole rows, start of a row. */
OVL_MATCH static void vram_write(u32 loc, u32 *src, u32 units)
{
    u32 at = loc - LOC_VRAM, per = ROW / 8u;

    while (units) {
        u32 x = at % per, rows = x || units < per ? 1u : units / per, n = rows > 1u ? rows * per : per - x;
        RECT r;

        if (n > units)
            n = units;
        vram_rect(&r, at / per, rows);
        r.x += (s16)(x * 4u);
        r.w = (s16)(n / rows * 4u);
        LoadImage(&r, src);
        DrawSync(0);
        src += n * 2u;
        at += n;
        units -= n;
    }
}

/* The moves of the new style are in place: the animations that still serve stay where they are, those that no longer do
 * leave their room to the new ones, the only ones read from the disc (in the order of the file, in one pass).
 * Returns 0 if there is no store to start from. */
OVL_MATCH int OVL_ENTRY(anims_ps1_round_change)(void)
{
    struct work w;
    struct space ram, spu;
    u32 n = g_hdr.n, i, k, m, bits = (n + 31u) / 32u, in_spu, *hi = (u32 *)port_scratch_hi(), *fresh;
    u16 *at_spu, *list;
    const struct load *l;

    if (g_profile < 0 || !g_vram_ready)
        return 0;
    ram_share();
    work_buffers(&w);
    fresh = w.sel + bits;
    at_spu = (u16 *)(hi + ROUND_MAPS / 4u);     /* the tables of the file leave no room for the maps beside them */
    ram.map = (u32 *)(at_spu + ((n + 1u) & ~1u));
    ram.lo = ram.cur = g_ram_lo;
    ram.end = LOC_VRAM + ZONE_ROW[zones_count()] * (ROW / 8u);
    spu.map = ram.map + (LOC_VRAM + VRAM_SIZE / 8u) / 32u;
    spu.lo = spu.cur = 0;
    spu.end = (SPILL_LAST - 64u - SPILL_DATA) / SPILL_UNIT;
    ram.fail = spu.fail = LOC_NONE;
    if ((u8 *)(spu.map + spu.end / 32u + 1u) > (u8 *)hi + SCRATCH_SIZE
        || (u8 *)(fresh + bits) > (u8 *)w.keys + SCRATCH_SIZE)
        fault(6, n);

    l = load_open(&w);
    sizes_read(&w, l, (u32)g_profile);
    offsets_find(&w, l, (u32)g_profile);        /* port_scratch_hi() is free again */
    for (i = 0; ram.map + i <= spu.map + spu.end / 32u; i++)
        ram.map[i] = 0;

    /* What is already there. */
    for (i = 0; i < bits; i++)
        fresh[i] = 0;
    for (i = 0, m = 0; i < n; i++) {
        s32 old;

        w.loc[i] = at_spu[i] = LOC_NONE;
        if (!(w.sel[i >> 5] >> (i & 31u) & 1u) || (old = store_find(w.keys[i])) < 0 || g_loc[old] < g_ram_lo)
            continue;
        w.loc[i] = g_loc[old];
        space_take(&ram, w.loc[i], (w.words[i] + 1u) >> 1);
        m++;
    }
    if (!spu_store_read(SPILL_INDEX, hi, g_spill_n * 8u))
        return 0;                       /* everything is loaded again */
    in_spu = 0;
    for (i = k = 0; k < g_spill_n; k++) {
        while (i < n && w.keys[i] != hi[2u * k])
            i++;
        if (i == n)
            fault(7, k);
        if (!(w.sel[i >> 5] >> (i & 31u) & 1u) || w.loc[i] != LOC_NONE)
            continue;
        at_spu[i] = (u16)hi[2u * k + 1u];
        in_spu++;
        space_take(&spu, (at_spu[i] * 8u - SPILL_DATA) / SPILL_UNIT, (w.words[i] * 4u + SPILL_UNIT - 1u) / SPILL_UNIT);
    }

    /* Room for the others, the most useful first. */
    animc_dropped = animc_disc_left = 0;
    for (k = 0; k < n; k++) {
        i = w.order[k];
        if (!(w.sel[i >> 5] >> (i & 31u) & 1u) || w.loc[i] != LOC_NONE || at_spu[i] != LOC_NONE)
            continue;
        if (m < STORE_MAX)
            w.loc[i] = (u16)space_find(&ram, (w.words[i] + 1u) >> 1);
        if (w.loc[i] != LOC_NONE)
            m++;
        else {
            u32 u = in_spu == SPILL_MAX ? LOC_NONE : space_find(&spu, (w.words[i] * 4u + SPILL_UNIT - 1u) / SPILL_UNIT);
            animc_dropped++;
            if (u == LOC_NONE) {
                animc_disc_left++;      /* stays on the disc */
                continue;
            }
            at_spu[i] = (u16)((SPILL_DATA + u * SPILL_UNIT) / 8u);
            in_spu++;
        }
        fresh[i >> 5] |= 1u << (i & 31u);
    }
    animc_count = m;
    build_index(&w);

    list = w.order;
    for (i = 0, m = 0; i < n; i++)
        if (fresh[i >> 5] >> (i & 31u) & 1u)
            list[m++] = (u16)i;
    sort_by_offset(&w, list, m);
    for (k = 0; k < m; k++) {
        u32 bytes, loc;

        i = list[k];
        loc = w.loc[i];
        bytes = w.words[i] * 4u;
        if (loc == LOC_NONE && at_spu[i] * 8u + bytes + SPILL_UNIT > SPILL_END)
            cd_rings_hold(SPILL_LAST);
        file_read(w.offs[i], bytes, loc < LOC_VRAM ? g_ram + loc * 2u : hi);
        if (loc == LOC_NONE)
            spu_store_write(at_spu[i] * 8u, hi, bytes);
        else if (loc >= LOC_VRAM)
            vram_write(loc, hi, (w.words[i] + 1u) >> 1);
        anims_bytes_read += bytes;
    }
    animc_fresh = m;

    animc_spill_end = SPILL_DATA;
    for (i = 0, m = 0; i < n; i++) {    /* index of the sound RAM, by address */
        if (at_spu[i] == LOC_NONE)
            continue;
        k = at_spu[i] * 8u + ((w.words[i] * 4u + SPILL_UNIT - 1u) & ~(SPILL_UNIT - 1u));
        if (k > animc_spill_end)
            animc_spill_end = k;
        if (m == SPILL_MAX)
            fault(8, m);
        if (m % SPILL_BLOCK == 0)
            g_spill_first[m / SPILL_BLOCK] = w.keys[i];
        hi[2u * m] = w.keys[i];
        hi[2u * m + 1u] = at_spu[i] | (u32)w.words[i] << 16;
        m++;
    }
    if (m)
        spu_store_write(SPILL_INDEX, hi, m * 8u);
    g_spill_n = animc_spilled = m;
    decoders_close();
    return 1;
}

/* --- Access during the game. */

static s32 store_find(u32 rom)
{
    u32 b = rom >> 18;
    s32 lo, hi;

    if (g_profile < 0 || b >= BUCKETS)
        return -1;
    lo = g_bucket[b];
    hi = g_bucket[b + 1u] - 1;
    while (lo <= hi) {
        s32 mid = (lo + hi) >> 1;
        u32 k = g_key[mid];
        if (k == (u16)(rom >> 2))
            return mid;
        if (k < (u16)(rom >> 2))
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return -1;
}

/* First-fit room of `need` units of 8 bytes in the cache; least recently used records leave first. */
static struct slot *cache_alloc(u32 need)
{
    for (;;) {
        struct slot *old = 0, *idle = 0;
        u32 at = 0, i, moved;

        if (need > CACHE_SIZE / 8u)
            fault(5, need);
        for (i = 0; i < CACHE_SLOTS; i++) {
            struct slot *s = &g_slots[i];
            if (s->rom == 0)
                idle = s;
            else if (old == 0 || s->clock < old->clock)
                old = s;
        }
        if (idle) {
            do {
                moved = 0;
                for (i = 0; i < CACHE_SLOTS; i++)
                    if (g_slots[i].rom && g_slots[i].off < at + need && at < (u32)g_slots[i].off + g_slots[i].len) {
                        at = (u32)g_slots[i].off + g_slots[i].len;
                        moved = 1;
                    }
            } while (moved);
            if (at + need <= CACHE_SIZE / 8u) {
                idle->off = (u16)at;
                idle->len = (u16)need;
                return idle;
            }
        }
        old->rom = 0;
        anims_evictions++;
    }
}

static struct slot *disc_load(u32 rom)
{
    u32 keys[AC_STEP_MAX], lo = 0, hi = AC_KEYS - 1u, i, n, off, prof;
    u16 words;
    struct slot *s;

    while (lo < hi) {
        u32 mid = (lo + hi + 1u) >> 1;
        if (g_keys[mid] <= rom)
            lo = mid;
        else
            hi = mid - 1u;
    }
    lo *= g_step;
    n = g_hdr.n - lo < g_step ? g_hdr.n - lo : g_step;
    file_read(g_hdr.keys + lo * 4u, n * 4u, keys);
    for (i = 0; i < n && keys[i] != rom; i++)
        ;
    if (i == n)
        fault(4, rom);
    i += lo;
    prof = g_hdr.prof + (g_profile < 0 ? 0u : (u32)g_profile) * g_hdr.prof_step;
    file_read(prof + i * 2u, 2, &words);
    file_read(prof + ((g_hdr.n * 2u + 3u) & ~3u) + i * 4u, 4, &off);
    s = cache_alloc((words + 1u) >> 1);
    file_read(off, words * 4u, g_cache + s->off * 2u);
    s->head = 0;
    anims_bytes_read += words * 4u;
    if (in_round())
        animc_missed[anims_round_misses++ & 63u] = rom;
    anims_misses++;
    return s;
}

static const u32 *record(u32 rom)
{
    s32 i = store_find(rom);
    u32 loc = i < 0 ? LOC_NONE : g_loc[i], j;
    struct slot *s = 0;

    anims_hits++;
    if (loc < LOC_VRAM)
        return g_ram + loc * 2u;
    for (j = 0; j < CACHE_SLOTS; j++)
        if (g_slots[j].rom == rom) {
            s = &g_slots[j];
            break;
        }
    if (s == 0) {
        if (loc != LOC_NONE && g_vram_ready) {
            u32 at = (loc - LOC_VRAM) * 8u, row = at / ROW, rows = (at % ROW + g_len[i] * 64u + ROW - 1u) / ROW;
            RECT r;
            j = row < ZONE_ROW[1] ? ZONE_ROW[1] : row < ZONE_ROW[2] ? ZONE_ROW[2] : 960;
            if (row + rows > j)
                rows = j - row;
            s = cache_alloc(rows * (ROW / 8u));
            vram_rect(&r, row, rows);
            StoreImage(&r, g_cache + s->off * 2u);
            DrawSync(0);
            s->head = (u16)(at % ROW);
            animc_vram_reads++;
        } else {
            s = spill_load(rom);
            if (s == 0)
                s = disc_load(rom);
        }
        s->rom = rom;
    }
    s->clock = ++g_clock;
    return g_cache + s->off * 2u + s->head / 4u;
}

#ifndef PORT_CREDITS_TEXT
/* End credits: the animations of the next replay go to the cache in the order of the disc. The index of the file, up
 * to the end of the first profile, waits in the model slots of the resting partners: one seek per animation instead
 * of three. Without a list: the credits begin. */
extern u8 char_models[];
#define CREDITS_INDEX   (char_models + 2u * 0x8000u + 16u)      /* fighter_tex_load() clears the first word */
#define CREDITS_MARK    (*(u32 *)(char_models + 4u * 0x8000u - 4u))

OVL_RANKS void OVL_ENTRY(credits_anims_load)(const struct credits_list *l)
{
    u32 sizes = g_hdr.prof - g_hdr.keys, offs = sizes + ((g_hdr.n * 2u + 3u) & ~3u), k, i, j;
    const u32 *keys = (const u32 *)CREDITS_INDEX;

    g_spill_n = 0;                      /* the sounds of the menus took its place */
    if (l == 0 || offs + g_hdr.n * 4u > 2u * 0x8000u - 20u)
        return;
    if (CREDITS_MARK != AC_MAGIC || keys[0] != g_keys[0]) {
        file_read(g_hdr.keys, offs + g_hdr.n * 4u, CREDITS_INDEX);
        CREDITS_MARK = AC_MAGIC;
    }
    for (k = i = 0; k < l->n; k++) {
        u32 rom = l->v[k], words;
        struct slot *s;

        for (j = 0; j < CACHE_SLOTS && g_slots[j].rom != rom; j++)
            ;
        if (store_find(rom) >= 0 && g_loc[store_find(rom)] < LOC_VRAM)
            continue;                   /* still in main RAM since the last match */
        while (i < g_hdr.n && keys[i] < rom)
            i++;
        if (i == g_hdr.n || keys[i] != rom)
            continue;                   /* unknown: record() will say so */
        if (j < CACHE_SLOTS)
            s = &g_slots[j];
        else {
            words = ((const u16 *)(CREDITS_INDEX + sizes))[i];
            s = cache_alloc((words + 1u) >> 1);
            file_read(((const u32 *)(CREDITS_INDEX + offs))[i], words * 4u, g_cache + s->off * 2u);
            s->head = 0;
            s->rom = rom;
        }
        s->clock = ++g_clock;
    }
}
#endif

/* A decoder only goes forward. When an animation gives way to another, the game asks for the pose that it would have LEAD
 * frames later (anim_decode_count3_scaled_pair), then often for its next frames all the same: from AHEAD frames on, a copy
 * of the decoder jumps, not the decoder itself. */
#define AHEAD           2
#define LEAD            16

static void words_copy(u32 *to, const u32 *from, u32 n)
{
    const u32 *end = from + n;

    while (from != end)
        *to++ = *from++;
}

/* The oldest decoder of the shared ones; the furthest one that can still reach frame t, -1 = none. */
#define DECODERS(NAME, STATES, OF, SHARED) \
    static s32 NAME##_oldest(void) \
    { \
        s32 i, old = 0; \
\
        for (i = 1; i < (s32)SHARED; i++) \
            if (OF[i].clock < OF[old].clock) \
                old = i; \
        return old; \
    } \
    static s32 NAME##_best(u32 rom, s32 t) \
    { \
        s32 i, best = -1; \
\
        for (i = 0; i < (s32)(SHARED + LEADS); i++) \
            if (OF[i].rom == rom && STATES[i].cur <= t && (best < 0 || STATES[i].cur > STATES[best].cur)) \
                best = i; \
        return best; \
    } \
    static void NAME##_copy(s32 to, s32 from) \
    { \
        words_copy((u32 *)&STATES[to], (const u32 *)&STATES[from], sizeof(STATES[0]) / 4u); \
        OF[to].rom = OF[from].rom; \
    }
DECODERS(root, g_root, g_root_of, ROOTS)
DECODERS(bones, g_bones, g_bones_of, BONES)

/* A record that needs no reading, 0 = none. */
static const u32 *record_ready(u32 rom)
{
    s32 i = store_find(rom);
    u32 j;

    if (i >= 0 && g_loc[i] < LOC_VRAM)
        return g_ram + g_loc[i] * 2u;
    for (j = 0; j < CACHE_SLOTS; j++)
        if (g_slots[j].rom == rom)
            return g_cache + g_slots[j].off * 2u + g_slots[j].head / 4u;
    return 0;
}

/* The game has asked for frame t of an animation, the one after its last request or a first one. */
static void lead_set(u32 rom, s32 t)
{
    struct lead *l = 0;
    u32 k;

    for (k = 0; k < LEADS; k++) {
        if (g_lead[k].rom == rom && (u32)(t - g_lead[k].t) <= 2u) {
            l = &g_lead[k];
            break;
        }
        if (g_lead[k].fresh == 0)
            l = &g_lead[k];
    }
    if (l) {
        l->rom = rom;
        l->t = (s16)t;
        l->fresh = 2;
    }
}

/* While the game waits: brings the decoders of the leads one frame nearer to the pose that a change of animation would
 * ask for. One call = one step, 3 to 6 scanlines at most. */
void anims_curves_ahead(void)
{
    static u8 turn;
    u32 n, k;

    for (n = 0; n < LEADS; n++) {
        struct lead *l = &g_lead[turn];
        struct ac_bones *b = &g_bones[BONES + turn];
        struct ac_root *r = &g_root[ROOTS + turn];
        const u32 *rec;
        s32 t, from;

        k = turn;
        turn = (u8)((turn + 1u) % LEADS);
        if (l->rom == 0 || (rec = record_ready(l->rom)) == 0)
            continue;
        t = l->t + LEAD;
        if (t > (s32)AC_FRAMES(rec) - 1)
            t = (s32)AC_FRAMES(rec) - 1;
        if (g_bones_of[BONES + k].rom != l->rom || b->cur < l->t || b->cur > t) {
            g_bones_of[BONES + k].rom = 0;
            from = bones_best(l->rom, t);
            if (from < 0)
                continue;
            bones_copy((s32)(BONES + k), from);
            return;
        }
        if (g_root_of[ROOTS + k].rom != l->rom || r->cur > b->cur) {
            g_root_of[ROOTS + k].rom = 0;
            from = root_best(l->rom, b->cur);
            if (from >= 0) {
                root_copy((s32)(ROOTS + k), from);
                return;
            }
        }
        if (b->cur < t) {
            ac_bones_advance(b, rec, b->cur + 1);
            if (g_root_of[ROOTS + k].rom)
                ac_root_advance(r, rec, b->cur);
            return;
        }
    }
}

/* A frame of the game ends. */
void anims_curves_frame(void)
{
    u32 k;

    for (k = 0; k < LEADS; k++)
        if (g_lead[k].fresh)
            g_lead[k].fresh--;
}

/* Replaces anim_decode(): frame n of the animation, 3 root values then, for count > 3, 54 angles. */
void anims_curves_decode(u32 rom, u16 *dst, s32 n, s32 count)
{
    const u32 *rec;
    s32 t = n, i, best;

    if (g_fd == 0)      /* the character select can come before any match */
        anims_ps1_init();
    rec = record(rom);
    if (n < 0) {
        animc_negative++;
        t = 0;
    }
    if (t > (s32)AC_FRAMES(rec) - 1)
        t = (s32)AC_FRAMES(rec) - 1;

    best = root_best(rom, t);
    if (best < 0) {
        best = root_oldest();
        g_root[best].cur = -1;
        g_root_of[best].rom = rom;
    } else if (best < (s32)ROOTS && t - g_root[best].cur >= AHEAD) {
        i = best;
        g_root_of[i].clock = ++g_clock;
        best = root_oldest();
        root_copy(best, i);
    }
    g_root_of[best].clock = ++g_clock;
    ac_root_get(&g_root[best], rec, t, dst);
    if (count <= 3)
        return;

    best = bones_best(rom, t);
    if (best < 0) {
        best = bones_oldest();
        g_bones[best].cur = -1;
        g_bones_of[best].rom = rom;
        animc_restarts++;
        i = t;
        lead_set(rom, t);
    } else {
        i = t - g_bones[best].cur;
        if (best < (s32)BONES) {
            if (i >= AHEAD) {
                s32 from = best;

                g_bones_of[from].clock = ++g_clock;
                best = bones_oldest();
                bones_copy(best, from);
            } else
                lead_set(rom, t);
        }
    }
    animc_steps += (u32)i;
    if ((u32)i > animc_steps_max)
        animc_steps_max = (u32)i;
    g_bones_of[best].clock = ++g_clock;
    ac_bones_get(&g_bones[best], rec, t, dst + 3);
}

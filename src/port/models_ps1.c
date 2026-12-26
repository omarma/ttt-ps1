/* Loader of the lightened character models ("3DMK"), ttt-models.bin: made from the arcade ones by
 * installer/convert/models.py (2 poses of the hands, mitten hands, reduced faces; the offsets, the parents and the
 * welds of the bones are the arcade ones).
 *
 * Every model fits in PORT_MODEL_SLOT_SIZE (32 KiB; 80 on the arcade) and its GPU packets in PORT_PKT_SLOT_SIZE
 * (37.5 KiB; 41 on the arcade). */
#include "port.h"
#include "ps1_asm.h"

#define MODELS_MAGIC        0x4B4D4433u /* "3DMK" */
#define MODELS_VERSION      1u
#define MODELS_MAX_ENTRIES  160u
#define MODELS_SLOT_CAP     0x8000u     /* 32 768 B (32.0 KiB) */

struct models_pack_hdr {
    u32 magic;
    u16 version;
    u16 count_guests;                   /* models 0x78 and up of archive 0x18, after the others */
    u32 count18;
    u32 count1b;
};

struct models_index_entry {
    u32 offset;
    u32 size;
};

static struct models_pack_hdr g_hdr;
static struct models_index_entry g_idx[MODELS_MAX_ENTRIES];
static s32 g_fd;

/* Counters and errors, to be read with a debugger. */
volatile u32 models_err, models_err_info;
u32 models_loads, models_max_size;

static void models_fault(u32 code, u32 info)
{
    models_err = code;
    models_err_info = info;
    for (;;)
        ;
}

static void models_ensure_init(void)
{
    s32 fd;
    u32 total;

    if (g_fd != 0)
        return;

    fd = pc_open("ttt-models.bin", 0);
    if (fd < 0)
        models_fault(1, 0);
    g_fd = fd + 1;

    pc_lseek(fd, 0, 0);
    pc_read(fd, sizeof(g_hdr), &g_hdr);
    total = g_hdr.count18 + g_hdr.count1b + g_hdr.count_guests;
    if (g_hdr.magic != MODELS_MAGIC || g_hdr.version != MODELS_VERSION || total > MODELS_MAX_ENTRIES)
        models_fault(2, g_hdr.magic);

    pc_read(fd, total * sizeof(struct models_index_entry), g_idx);
}

/* Loads a model (archive 0x18 or 0x1B) into `dest`. */
void models_ps1_load(u32 archive, s16 file, void *dest)
{
    u32 idx;
    struct models_index_entry e;

    models_ensure_init();

    if (archive == 0x18u) {
        idx = (u32)(u16)file;
        if (idx - 0x78u < g_hdr.count_guests)
            idx += g_hdr.count18 + g_hdr.count1b - 0x78u;
        else if (idx >= g_hdr.count18)
            return;
    } else if (archive == 0x1Bu) {
        if ((u32)(u16)file >= g_hdr.count1b)
            return;
        idx = g_hdr.count18 + (u32)(u16)file;
    } else {
        models_fault(3, archive);
        return;
    }

    e = g_idx[idx];
    if (e.size < 5u)
        return;
    if (e.size > MODELS_SLOT_CAP)
        models_fault(4, (idx << 16) | (e.size & 0xFFFFu));

    pc_lseek(g_fd - 1, e.offset, 0);
    pc_read(g_fd - 1, (e.size + 3u) & ~3u, dest);

    models_loads++;
    if (e.size > models_max_size)
        models_max_size = e.size;
}

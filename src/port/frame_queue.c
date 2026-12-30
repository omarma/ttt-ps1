/* One frame of advance during the rounds.
 *
 * The game waits for scanline 23 after every frame, so a frame that needs a little more than one VBlank lasts two,
 * even though the average frame needs less than one. Here a finished frame is queued for the next scanline 23
 * (frame_present_tick) and the game builds the following one at once, provided the GPU is done with the frame
 * before: its ordering table and packets are the ones to write next. The time left by the short frames then pays for
 * the long ones. Nothing else changes: one frame of the game per VBlank at most, in the same order.
 *
 * What the game sends to VRAM itself must not overtake the queued frame: port_frame_flush waits for its presentation
 * (list of VRAM tasks, uploads through libgpu, start of a load, loading scratch that lies in the packets). */
#include "port.h"
#include "ps1_asm.h"

extern s32 D_802438AC;                  /* double buffer: a frame that is late is not drawn again */
extern volatile s32 D_802438C4;         /* VBlanks since the last commit (0: not presented yet) */
extern s32 D_802438C8[];                /* ordering table to draw */
extern u16 D_80242E70[];                /* debug pause */

s32 GsGetActiveBuff(void);

static volatile u8 queued;

u32 frame_vblanks;                      /* VBlanks since the start */
u32 frame_flushes;                      /* waits of port_frame_flush */
u32 frame_gpu_late;                     /* presentations put off by port_frame_gpu_late */
static u8 late;
s32 vram_task_limit;                    /* end of the VRAM tasks of the queued frame; the next ones follow */
static s32 tasks_due;

extern s32 vram_task_tail, vram_task_count;
extern u8 vram_tasks_maybe[];

/* Around the writing of a task: the presentation moves the list. */
u32 port_tasks_open(void)
{
    return irq_off();
}

void port_tasks_close(u32 sr)
{
    irq_restore(sr);
}

/* The tasks of the presented frame are done: those of the frame being built take their place. */
void port_tasks_done(void)
{
    u32 *to = (u32 *)vram_tasks_maybe, *from = (u32 *)vram_task_limit;

    while ((s32)from < vram_task_tail)
        *to++ = *from++;
    vram_task_tail = (s32)to;
    vram_task_count -= tasks_due;
    vram_task_limit = (s32)vram_tasks_maybe;
    tasks_due = 0;
}

/* frame_present_tick, interrupts off: the queued frame is swapped in and sent to the GPU. */
void port_frame_presented(void)
{
    queued = 0;
}

void port_frame_vblank(void)
{
    frame_vblanks++;
}

/* frame_present_tick resets the GPU before it sends a frame, which cuts the drawing of the previous one short. The
 * PS1 can need more than one VBlank for it (loading screen: a full-screen picture and four large portraits): the
 * queued frame then waits for the next scanline 23. A GPU that never answers is reset after 10 VBlanks. */
int port_frame_gpu_late(void)
{
    if (queued && D_802438AC != 0 && late < 10 && DrawSync(1) != 0) {
        late++;
        frame_gpu_late++;
        return 1;
    }
    late = 0;
    return 0;
}

void port_frame_flush(void)
{
    if (queued) {
        frame_flushes++;
        while (queued) {
            pads_read_ahead();
        }
    }
}

/* Lines between which the wait for the next frame prepares the animations: after the scanline 23 where a frame starts,
 * and early enough for the pads, read in the VBlank. */
#define AHEAD_FIRST 24u
#define AHEAD_LAST  240u

void port_frame_commit(void)
{
    u32 sr;

    anims_curves_frame();
    while (queued) {
        u32 line = TIMER_VALUE(1);

        pads_read_ahead();
        if (line > AHEAD_FIRST && line < AHEAD_LAST)
            anims_curves_ahead();
    }
    sr = irq_off();
    D_802438C4 = 0;
    D_802438C8[0] = (s32)ot_current;
    vram_task_limit = vram_task_tail;
    tasks_due = vram_task_count;
    queued = 1;
    irq_restore(sr);
}

/* The start of a frame of the rounds writes nothing but its ordering table and its interface (names, life bars, texts):
 * with a third set of both, it needs no GPU to be over. The other packets keep two buffers; the first of them are
 * those of effects_frame_render, which waits for the GPU (port_frame_gpu_wait).
 *
 * The three sets share the interface buffer, sized for the end credits: 8 KB each, 3 788 bytes used at most in a
 * round, then the third ordering table. The other scenes keep two halves of it. */
#define UI_ROUND 0x2000u
#define UI_HALF  0x3800u

extern u8 D_80245D80[];
static s32 third_ot[5] = {10, (s32)(D_802F3D78 + 3 * UI_ROUND)};
static u8 lists_three;
u8 lists_set;                           /* set of the frame being built: also that of the floor (flat_floor.c) */

static int in_round(void)
{
    return D_8024356A == 4 && D_80243580 == 8;
}

/* Head of a frame, buffer b: its ordering table. */
s32 port_lists_open(s32 b)
{
    if (in_round() != lists_three) {
        port_frame_flush();
        DrawSync(0);                    /* the two layouts overlap */
        lists_three ^= 1;
        port_ui_forget();
    }
    if (!lists_three)
        lists_set = (u8)b;
    else if (++lists_set >= 3)
        lists_set = 0;
    return lists_set == 2 ? (s32)third_ot : (s32)(D_80245D80 + lists_set * 0x14);
}

u32 port_ui_size(void)
{
    return lists_three ? UI_ROUND : UI_HALF;
}

/* Three sets: in a round. */
int port_ui_round(void)
{
    return lists_three;
}

/* Interface of the frame being built. */
u32 port_ui_base(void)
{
    return (u32)D_802F3D78 + lists_set * port_ui_size();
}

/* Before the first packet that has only two buffers: the GPU still draws the other frame that uses this one. */
void port_frame_gpu_wait(void)
{
    while (queued && DrawSync(1) != 0) {
        anims_curves_ahead();
    }
}

/* May the next frame be built? */
int port_frame_free(void)
{
    if (!queued)
        return 1;
    if (D_8024356A != 4 || D_80243580 != 8 || D_802438AC == 0 || D_80242E70[0] != 0)
        return 0;
    if (lists_three || DrawSync(1) == 0) {
        return 1;
    }
    return 0;
}

/* Buffer of the frame to build: GsSwapDispBuff has still to turn it when a frame is queued. */
s32 port_frame_buffer(void)
{
    u32 sr = irq_off();
    s32 b = GsGetActiveBuff() ^ queued;
    irq_restore(sr);
    return b;
}

/* Uploads and moves of libgpu, renamed by the linker (--wrap). The presentation itself calls them for the list of
 * VRAM tasks: nothing is queued any more at that point. LoadImage2 only serves the movies. */
#define WRAP3(name, a, b, c) \
    s32 __real_##name(a, b, c); \
    s32 __wrap_##name(a x, b y, c z) \
    { \
        port_frame_flush(); \
        return __real_##name(x, y, z); \
    }
#define WRAP4(name) \
    s32 __real_##name(void *, u32, u32, u32); \
    s32 __wrap_##name(void *r, u32 x, u32 y, u32 z) \
    { \
        port_frame_flush(); \
        return __real_##name(r, x, y, z); \
    }

/* Height of the picture: from line 16, as on the cabinet and in Tekken 3 (US), so that the 228 lines drawn by the
 * game (10 to 237) fill the screen of a television. The service menu moves it, here because PutDispEnv refuses to
 * start above line 16. */
s8 screen_shift;
void __real_PutDispEnv(void *);
void __wrap_PutDispEnv(void *env)
{
    __real_PutDispEnv(env);
    GPU_STAT = 0x07000000u | (u32)(256 + screen_shift) << 10 | (u32)(16 + screen_shift);
}

/* The memcpy of PsyQ goes byte by byte: the game copies whole structures of words with it several times a frame. */
void *__real_memcpy(void *d, const void *s, u32 n);
__attribute__((optimize("O2", "no-tree-loop-distribute-patterns"))) void *__wrap_memcpy(void *d, const void *s, u32 n)
{
    u32 *a = d;
    const u32 *b = s, *end = b + n / 4;

    if (((u32)d | (u32)s | n) & 3 || d == 0)
        return __real_memcpy(d, s, n);
    while (b != end)
        *a++ = *b++;
    return d;
}

WRAP3(LoadImage, void *, void *, u32)
WRAP3(MoveImage, void *, u32, u32)
WRAP4(ClearImage)
WRAP4(ClearImage2)

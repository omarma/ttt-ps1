/* Arcade program, 8017B74C to 8017B794: interrupt callbacks. */
#include "common.h"

s32 DMACallback(s32, void *);

void dma_callback_set_5(void *fn)
{
    DMACallback(5, fn);
}

s32 InterruptCallback(s32, void *);

void interrupt_callback_set_10(void *fn)
{
    InterruptCallback(0xA, fn);
}

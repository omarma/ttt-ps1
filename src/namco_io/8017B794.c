/* Arcade program, 8017B794 to 8017B8DC: access to the I/O counters. */
#include "common.h"

/* Writes value to the word pointed to by one of four pointers (D_802286CC, D_802286C4, D_802286C8, D_802286D0)
   chosen by index 0-3 and returns 0, -1 otherwise */
s32 io_counter_write(s32 index, s32 value)
{
    s32 result;

    if (index == 1)
        goto c1;
    if (index >= 2)
        goto hi;
    if (index == 0)
        goto c0;
    goto def;
hi:
    if (index == 2)
        goto c2;
    if (index == 3)
        goto c3;
    goto def;
c0:
    **(volatile s32 **)&D_802286CC = value;
    goto ok;
c1:
    **(volatile s32 **)&D_802286C4 = value;
    goto ok;
c2:
    **(volatile s32 **)&D_802286C8 = value;
    goto ok;
c3:
    **(volatile s32 **)&D_802286D0 = value;
    goto ok;
def:
    result = -1;
    goto end;
ok:
    result = 0;
end:
    return result;
}

/* Returns the word pointed to by one of four pointers (D_802286CC, D_802286C4, D_802286C8, D_802286D0) chosen by
   index 0-3, -1 otherwise */
s32 io_counter_read(s32 index)
{
    s32 value;

    if (index == 1)
        goto c1;
    if (index >= 2)
        goto hi;
    if (index == 0)
        goto c0;
    goto def;
hi:
    if (index == 2)
        goto c2;
    if (index == 3)
        goto c3;
    goto def;
c0:
    value = **(volatile s32 **)&D_802286CC;
    goto end;
c1:
    value = **(volatile s32 **)&D_802286C4;
    goto end;
c2:
    value = **(volatile s32 **)&D_802286C8;
    goto end;
c3:
    value = **(volatile s32 **)&D_802286D0;
    goto end;
def:
    value = -1;
end:
    return value;
}

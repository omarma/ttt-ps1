/* Same function as the anim_decode() of the game: frame n of the animation whose arcade ROM address is src. */
#include "port.h"

void anim_decode(u32 src, u16 *dst, s32 n, s32 count)
{
    anims_curves_decode(src, dst, n, count);
}

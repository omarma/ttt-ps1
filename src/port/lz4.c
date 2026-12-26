/* LZ4 blocks, written by installer/convert/lz4.py: no header, the reader knows the size once unpacked. */
#include "port.h"

/* size bytes to dst. Returns the end of the packed data. */
__attribute__((optimize("O2"))) OVL_MATCH const u8 *lz4_unpack(const u8 *src, u8 *dst, u32 size)
{
    u8 *end = dst + size;

    for (;;) {
        u32 token = *src++, n = token >> 4, b;
        const u8 *from;

        if (n == 15u)
            do
                n += b = *src++;
            while (b == 255u);
        while (n--)
            *dst++ = *src++;
        if (dst >= end)
            return src;
        from = dst - (src[0] | (u32)src[1] << 8);
        src += 2;
        n = token & 15u;
        if (n == 15u)
            do
                n += b = *src++;
            while (b == 255u);
        for (n += 4u; n; n--)
            *dst++ = *from++;
        if (dst >= end)
            return src;
    }
}

/* Whole sectors (2,352 bytes) of a PlayStation disc, all in mode 2, with their error detection and correction codes.
 *
 * cd_sectors  in:  the content of the sectors, one after the other
 *             numbers: `first`, the place of the first one on the disc; `size` of the content of a sector:
 *                  2,048  data; `mark`: kind of the last one (0x08 like the others, 0x89 at the end of a file)
 *                  2,336  sound or movie sectors, which already hold their subheader
 *                  0      `mark` empty sectors
 *             out: the sectors */
#include "base.h"

#define RAW 2352

static u8 power[512], logarithm[256];           /* of 2 in the field of 256 elements, x^8 + x^4 + x^3 + x^2 + 1 */
static u32 crc[256];

static void tables(void)
{
    u32 x = 1;

    for (u32 i = 0; i < 255; i++) {
        power[i] = power[i + 255] = x;
        logarithm[x] = i;
        x = x << 1 ^ (x & 0x80 ? 0x11D : 0);
    }
    for (u32 i = 0; i < 256; i++) {
        crc[i] = i;
        for (int k = 0; k < 8; k++)
            crc[i] = crc[i] >> 1 ^ (crc[i] & 1 ? 0xD8018001 : 0);       /* x^32 + x^31 + x^16 + x^15 + x^4 + x^3 + x + 1 */
    }
}

static void detection(const u8 *from, u32 length, u8 *to)
{
    u32 c = 0;

    while (length--)
        c = c >> 8 ^ crc[(c ^ *from++) & 0xFF];
    memcpy(to, &c, 4);
}

/* Two bytes for each of `words` words of `length` bytes, so that the sum of the word, and the sum of its bytes times the
 * powers of 2, last byte first, are both zero. The sector counts as two interleaved tables, low and high bytes of its 16-bit
 * words; a word starts at the 16-bit word `start` x its number and goes on every `next` 16-bit words, turning at `size`. */
static void correction(const u8 *from, u32 words, u32 length, u32 start, u32 next, u32 size, u8 *to)
{
    for (u32 w = 0; w < words; w++)
        for (u32 side = 0; side < 2; side++) {
            u32 sum = 0, weighted = 0, first;

            for (u32 k = 0; k < length; k++) {
                u8 x = from[2 * ((w * start + k * next) % size) + side];

                sum ^= x;
                if (x)
                    weighted ^= power[logarithm[x] + length + 1 - k];
            }
            /* first + second = sum, 2 x first + second = weighted: first = (sum + weighted) / 3 */
            first = sum ^ weighted;
            if (first)
                first = power[logarithm[first] + 255 - logarithm[3]];
            to[2 * w + side] = first;
            to[2 * (words + w) + side] = first ^ sum;
        }
}

static u8 bcd(u32 n) { return n / 10 << 4 | n % 10; }

Output *EXPORT(cd_sectors)(const u8 *in, u32 length, u32 first, u32 size, u32 mark)
{
    u32 count = size ? length / size : mark;
    Output *o = output_new(count * RAW);

    tables();
    for (u32 n = 0; n < count; n++, in += size) {
        u8 *s = o->bytes + RAW * n, address[4];
        u32 t = first + n + 150;

        memset(s + 1, 0xFF, 10);
        address[0] = bcd(t / 4500);
        address[1] = bcd(t / 75 % 60);
        address[2] = bcd(t % 75);
        address[3] = 2;
        if (size == 2336)
            memcpy(s + 16, in, 2336);
        else {
            s[18] = s[22] = !size ? 0x20 : n == count - 1 ? mark : 0x08;
            memcpy(s + 24, in, size);
        }
        if (s[18] & 0x20)
            detection(s + 16, 2332, s + 2348);
        else {                          /* the address counts as zero in the correction codes */
            detection(s + 16, 2056, s + 2072);
            correction(s + 12, 43, 24, 1, 43, 1032, s + 2076);
            correction(s + 12, 26, 43, 43, 44, 1118, s + 2248);
        }
        memcpy(s + 12, address, 4);
    }
    return o;
}

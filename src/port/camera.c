/* Camera tracks of the filmed throws, in place of the reads from the program ROM (camera_stream_read,
 * camera/8014C00C.c).
 *
 * The arcade code reads a track from ROM, 64 bytes at a time, while the throw plays. From a disc each of these reads
 * would stop the round. The tracks come from ttt-camera.bin (installer/convert/camera.py; CAMERA.BIN on the disc),
 * packed without loss; the whole track is read when the throw starts, from sound RAM: at the end of the loading of a
 * match, cameras_load() (sounds.c) puts there those that the moves of the four fighters can ask for. A track that
 * found no room there is read from the file.
 *
 * Track: u16 pictures, u8 first byte (which axis the shot refers to), u8 0, then a bit stream from bit 0 up. Each
 * block of 8 pictures starts with the mode of the 8 channels (4 bits each): 0 no change of speed, 15 the change as
 * 16 bits, else Rice code of parameter mode - 1 (15 ones: 16 bits follow). Sign in bit 0. The speed starts at 0
 * again after the first picture. */
#include "port.h"
#include "ps1_asm.h"

#define CAM_BYTES   1280u               /* longest track of the file */

s32 rand(void);

static u32 cam_buf[CAM_BYTES / 4u];
static u32 cam_at;                      /* next bit */
static u16 cam_left, cam_count;         /* pictures to come, pictures read */
static s32 cam_value[8];
static s16 cam_speed[8];
static u8 cam_mode[8];
u32 camera_store;                       /* sound RAM address of the tracks of the match, 0 = none */
u32 camera_tracks, camera_file_tracks;  /* started, and read from the file */

static u32 bits(u32 n)
{
    const u32 *w = cam_buf + (cam_at >> 5);
    u32 s = cam_at & 31u, v = w[0] >> s;

    if (s + n > 32u)
        v |= w[1] << (32u - s);
    cam_at += n;
    return v & ((1u << n) - 1u);
}

static void track_read(u32 k)
{
    static s32 file;                    /* descriptor + 1 */
    u32 from = 0;
    s32 fd;

    if (camera_store) {
        if (spu_store_read(camera_store + (k * 2u & ~63u), cam_buf, 64)) {
            from = ((u16 *)cam_buf)[k & 31u];
            if (from & CAM_FILE)
                from &= ~CAM_FILE;
            else if (spu_store_read(camera_store + from * CAM_UNIT, cam_buf, CAM_BYTES))
                return;
            else
                from = 0;               /* unreadable: its place in the file is asked to the file */
        }
    }
    camera_file_tracks++;
    if (file == 0)
        file = pc_open("ttt-camera.bin", 0) + 1;
    fd = file - 1;
    if (from == 0) {
        pc_lseek(fd, k * 2u & ~3u, 0);
        pc_read(fd, 4, cam_buf);
        from = ((u16 *)cam_buf)[k & 1u];
    }
    pc_lseek(fd, from * CAM_UNIT, 0);
    pc_read(fd, CAM_BYTES, cam_buf);
}

/* a: track to start (1 = the first), or 0: next picture into b. c: the first byte and the focal length are left out. */
s32 camera_stream_read(s32 a, u16 *b, s32 c)
{
    static const u8 to[6] = {1, 5, 0, 2, 4, 6};
    u32 i;

    if (a != 0) {
        (void)rand();                   /* the arcade code draws one here */
        for (i = 0; i < 8u; i++)
            cam_value[i] = cam_speed[i] = 0;
        cam_left = cam_count = 0;
        if ((u32)a > CAM_TRACKS)
            return -1;
        camera_tracks++;
        track_read((u32)a - 1u);
        cam_left = (u16)cam_buf[0];
        cam_at = 32;
        return c == 0 ? (s32)(cam_buf[0] >> 16 & 255u) : -1;
    }
    if (cam_left) {                     /* past the end: the last picture stays */
        if ((cam_count & 7u) == 0)
            for (i = 0; i < 8u; i++)
                cam_mode[i] = (u8)bits(4);
        for (i = 0; i < 8u; i++) {
            u32 mode = cam_mode[i], z = 0;

            if (mode == 15u)
                z = bits(16);
            else if (mode) {
                while (z < 15u && bits(1))
                    z++;
                z = z == 15u ? bits(16) : z << (mode - 1u) | bits(mode - 1u);
            }
            cam_speed[i] = (s16)(cam_speed[i] + (s32)(z >> 1 ^ -(z & 1u)));
            cam_value[i] += cam_speed[i];
            if (cam_count == 0)
                cam_speed[i] = 0;
        }
        cam_count++;
        cam_left--;
    }
    for (i = 0; i < 6u; i++)
        b[to[i]] = (u16)cam_value[i];
    *(s32 *)(b + 10) = cam_value[6];
    *(s32 *)(b + 8) = c == 0 ? cam_value[7] : 0x80;
    return 0;
}

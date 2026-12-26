/* Dr. Bosconovitch and Gon: rows borrowed from the TTT fighters in the tables without a row for them. */
#include "common.h"

s32 DrawSync(s32 mode);
void MoveImage(void *rect, s32 x, s32 y);
s32 vram_task_add(u16 *rect, s32 x, s32 y);
s32 vec_atan2(s32, s32);

int port_char_idx(int c)
{
    return c == PORT_CHAR_DRB ? 4 : c == PORT_CHAR_GON ? 17 : c;
}

int port_table_base(int t)
{
    return t == PORT_TABLE_DRB ? 4 : t == PORT_TABLE_GON ? 31 : t;
}

int port_key_table(int t)
{
    return t >= PORT_TABLE_DRB ? 0x7F : t;
}

/* Face of Gon. The poses of his jaw are parts of the model, chosen by the hand gauge (fighter_hand_anim_update); his
 * eyes follow the opponent: 34 rows of each eye are copied again from a spare copy shifted by up to 17 rows; the head
 * takes another palette in the poses 2 and 3. Same rules as Tekken 3. */
static const u8 gon_eyes[2][2][2] = {{{88, 0}, {56, 64}}, {{112, 0}, {72, 0}}};  /* in his zone: 8 halfwords x 64 */

#define GON_CLUT(model)     (48 + 16 * (model))         /* palette of the head */
#define SPARE_X(eye, half)  (PORT_GAS_X + 24 + 16 * (eye) + 8 * (half))      /* after the last frame of the cloud */
#define SPARE_Y             96

static struct {
    s8 shift, pose;
} gon_now[4];           /* by texture zone */

#define ZONE(px, py) (((px) < 0x300) * 2 + ((py) >> 7 & 1))

/* Once the textures of the costume are in VRAM: spare copies of the eyes and of the palette. */
void gon_face_load(int model, int px, int py, int cx, int cy)
{
    const u8 (*eye)[2] = gon_eyes[model];
    s16 r[4];
    int i;

    DrawSync(0);
    for (i = 0; i < 4; i++) {
        r[0] = px + eye[i >> 1][0];
        r[1] = py + eye[i >> 1][1] + 32 * (i & 1);
        r[2] = 8;
        r[3] = 32;
        MoveImage(r, px + SPARE_X(i >> 1, i & 1), py + SPARE_Y);
    }
    r[0] = cx + GON_CLUT(model);
    r[1] = cy;
    r[2] = 16;
    r[3] = 1;
    MoveImage(r, cx + PORT_GAS_CLUT_X, cy + 2);
    DrawSync(0);
    gon_now[ZONE(px, py)].shift = gon_now[ZONE(px, py)].pose = 0;
}

static void gon_eye(int model, int px, int py, int i, int shift)
{
    const u8 *eye = gon_eyes[model][i];
    int from = shift + (i ? 0x15 : 8), y = py + eye[1] + (i ? 13 : 17), left = 34;
    s16 r[4];

    while (left > 0) {
        r[0] = px + SPARE_X(i, from >> 5);
        r[1] = py + SPARE_Y + (from & 31);
        r[2] = 8;
        r[3] = 32 - (from & 31);
        if (r[3] > left)
            r[3] = left;
        vram_task_add((u16 *)r, px + eye[0], y);
        from += r[3];
        y += r[3];
        left -= r[3];
    }
}

void gon_face_update(Player *p, Player *opp)
{
    const MATRIX *head = &p->bones[2].world;
    const int px = AS(s16, p->unk_11E8), py = AS(s16, p->unk_11EA), n = ZONE(px, py);
    int model = p->charno - PORT_MODEL_GON, d[3], a, i, pose;

    if (model & ~1)
        return;
    for (i = 0; i < 3; i++)
        d[i] = opp->bones[2].world.t[i] - head->t[i];
    a = (s16)vec_atan2((d[0] * head->m[0][0] + d[1] * head->m[1][0] + d[2] * head->m[2][0]) >> 12,
                       (d[0] * head->m[0][1] + d[1] * head->m[1][1] + d[2] * head->m[2][1]) >> 12);
    if (a < 0x800) {
        a /= -60;
        if (a < -17)
            a = -17;
    } else {
        a = (a - 0xF00) / -60;
        if (a > 17)
            a = 17;
    }
    for (i = 0; i < 2; i++) {
        int was = gon_now[n].shift, is = a;

        if ((was < 0) != i)
            was = 0;
        if ((is < 0) != i)
            is = 0;
        if (was != is)
            gon_eye(model, px, py, i, is);
    }
    gon_now[n].shift = a;

    pose = (u32)(p->hand_gauge[1] - 0x101) < 2;
    if (gon_now[n].pose != pose) {
        s16 r[4] = {AS(s16, p->unk_11EC) + (pose ? 240 : PORT_GAS_CLUT_X), AS(s16, p->unk_11EE) + 2, 16, 1};

        gon_now[n].pose = pose;
        vram_task_add((u16 *)r, AS(s16, p->unk_11EC) + GON_CLUT(model), AS(s16, p->unk_11EE));
    }
}

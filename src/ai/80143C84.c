/* AI: functions 80143C84-80144428 of the arcade program. */
#include "common.h"

s32 ai_candidate_move_400000_cancel_clear_test(AiCandidate *arg0)
{
    s32 var_a1;

    var_a1 = 0;
    if (AS(s32, arg0->move->id_flags) & 0x400000) {
        var_a1 = (arg0->cancel->type & 0xBFE0) == 0;
    }
    return var_a1;
}

s32 ai_candidate_move_400000_cancel_8200_test(AiCandidate *arg0)
{
    s32 var_a1;

    var_a1 = 0;
    if (AS(s32, arg0->move->id_flags) & 0x400000) {
        var_a1 = (u32) ((arg0->cancel->type & 0x8200) ^ 0x200) > 0U;
    }
    return var_a1;
}

s32 ai_candidate_move_id_51f_or_flag_test(AiCandidate *arg0)
{
    s32 temp_a0;
    s32 var_a1;

    temp_a0 = AS(s32, arg0->move->id_flags);
    var_a1 = 0;
    if (((temp_a0 & 0x10000) || ((temp_a0 & 0xFFFF) == 0x51F)) && !(temp_a0 & 0x400000)) {
        var_a1 = 1;
    }
    return var_a1;
}

s32 ai_candidate_move_id_10f_51f_or_flag_test(AiCandidate *arg0)
{
    s32 temp_a0;
    s32 temp_v1;
    s32 var_a1;

    temp_v1 = AS(s32, arg0->move->id_flags);
    var_a1 = 0;
    if (((temp_v1 & 0x10000) || (temp_a0 = temp_v1 & 0xFFFF, (temp_a0 == 0x51F)) || (temp_a0 == 0x10F)) && !(temp_v1 & 0x400000)) {
        var_a1 = 1;
    }
    return var_a1;
}

s32 ai_candidate_first_cancel_cond_38_test(AiCandidate *arg0)
{
    s32 var_a0;
    Move *temp_a1;
    s32 t;

    temp_a1 = arg0->move;
    var_a0 = 0;
    if ((((Cancel *)temp_a1->cancels)->cond & 0x7F) == 0x38) {
        t = AS(s32, temp_a1->id_flags) & 0x400000;
        var_a0 = t == 0;
    }
    return var_a0;
}

s32 ai_candidate_table_mask_active_test_maybe(AiCandidate *arg0)
{
    Move *t;
    s32 m;
    s32 k;
    s32 f;
    s32 b;

    t = arg0->move;
    b = t->active_start;
    f = AS(s32, t->attrs);
    if (b == 0 || (f & 0x20001) != 1) {
        goto r0;
    }
    m = AS(s32, t->id_flags) & 0xFFFF0000;
    k = D_80243930->unk_020;
    if (!(m & 0x1C0000)) {
        m |= 0xC0000;
    }
    if (m & ((s32 *)ai_cand_table_maybe)[k]) {
        goto r1;
    }
r0:
    return 0;
r1:
    return 1;
}

s32 ai_candidate_attr_1052_not_cancel_8002_test(AiCandidate *arg0)
{
    s32 w;
    u16 h;

    h = arg0->cancel->type;
    w = AS(s32, arg0->move->attrs);
    if (h == 0x8002) {
        return 0;
    }
    return (w & 0xFFFF) == 0x1052;
}

s32 ai_candidate_move_attr_1_active_zero_test(AiCandidate *arg0)
{
    s32 var_a0;
    Move *temp_a1;
    s32 c;

    temp_a1 = arg0->move;
    var_a0 = 0;
    c = AS(s32, temp_a1->attrs) & 1;
    if (c == 1) {
        var_a0 = (u8) temp_a1->active_start < 1U;
    }
    return var_a0;
}

s32 ai_candidate_move_flag_10000_active_zero_test(AiCandidate *arg0)
{
    s32 var_a1;
    Move *temp_a0;

    temp_a0 = arg0->move;
    var_a1 = 0;
    if ((AS(s32, temp_a0->id_flags) & 0x10000) && (temp_a0->air_start == 0)) {
        var_a1 = temp_a0->active_start == 0;
    }
    return var_a1;
}

s32 ai_candidate_cancel_8001_test(AiCandidate *arg0)
{
    return arg0->cancel->type == 0x8001;
}

s32 ai_candidate_cancel_8002_test(AiCandidate *arg0)
{
    return arg0->cancel->type == 0x8002;
}

s32 ai_candidate_move_attr_20000_test(AiCandidate *arg0)
{
    return AS(s32, arg0->move->attrs) & 0x20000;
}

s32 ai_candidate_cancel_next_in_pair_test(void *a0)
{
    s16 *p;
    u32 i;
    s32 k;

    p = (s16 *)D_8001FA64;
    i = 0;
    k = ((AiCandidate *)a0)->cancel->next;
    for (;;) {
        i++;
        if (k == *p) {
            return 1;
        }
        if (i < 2) {
            p++;
            continue;
        }
        return 0;
    }
}

s32 ai_candidate_cancel_next_in_single_test(void *a0)
{
    s16 *p;
    s32 i;
    s32 k;

    p = (s16 *)D_8001FA6C;
    i = 0;
    k = ((AiCandidate *)a0)->cancel->next;
    for (;;) {
        i++;
        if (k == *p) {
            return 1;
        }
        if (i == 0) {
            p++;
            continue;
        }
        return 0;
    }
}

u32 ai_candidate_no_active_next_not_in_pair_test(AiCandidate *arg0)
{
    Move *p;
    Cancel *q;
    s16 *t;
    u16 key;
    u32 i;
    s32 found;
    u32 r;

    r = 0;
    p = arg0->move;
    if (p->active_start != 0) {
        goto end;
    }
    if (p->air_start != 0) {
        goto end;
    }
    if (AS(s32, p->attrs) & 0x20000) {
        goto end;
    }
    q = arg0->cancel;
    if (q->type & 0x4000) {
        goto end;
    }
    t = (s16 *)D_8001FA64;
    key = q->next;
    i = r;
    found = 1;
    do {
        if (key == *t) {
            goto check;
        }
        i++;
        t++;
    } while (i < 2);
    found = 0;
check:
    if (found == 0) {
        r = 1;
    }
end:
    return r;
}

s32 ai_candidate_air_flags_test_maybe(AiCandidate *arg0)
{
    s32 temp_a0;
    s32 var_a1;
    Move *temp_v1;

    temp_v1 = arg0->move;
    var_a1 = 0;
    if (temp_v1->air_start != 0) {
        temp_a0 = AS(s32, temp_v1->attrs);
        if (!(temp_a0 & 0x20000) && ((temp_a0 & 0x80000) || (AS(s32, temp_v1->id_flags) & 0x200000))) {
            var_a1 = 1;
        }
    }
    return var_a1;
}

s32 ai_candidate_active_flags_test_maybe(AiCandidate *arg0)
{
    s32 temp_a0;
    s32 var_a1;
    Move *temp_v1;

    temp_v1 = arg0->move;
    var_a1 = 0;
    if ((temp_v1->active_start != 0) && ((temp_a0 = AS(s32, temp_v1->attrs), ((temp_a0 & 0x80000) != 0)) || (AS(s32, temp_v1->id_flags) & 0x200000)) && !(temp_a0 & 0x20000)) {
        var_a1 = 1;
    }
    return var_a1;
}

s32 ai_candidate_cancel_kind_1c_1d_test(AiCandidate *arg0)
{
    return (u32) (arg0->cancel->kind - 0x1C) < 2U;
}

s32 ai_candidate_cancel_kind_1e_test(AiCandidate *arg0)
{
    return arg0->cancel->kind == 0x1E;
}

s32 ai_candidate_cancel_flags_test(AiCandidate *arg0)
{
    s32 var_a0;
    Cancel *temp_v1;

    temp_v1 = arg0->cancel;
    var_a0 = 0;
    if ((temp_v1->type & 0x4000) || (temp_v1->kind & 0x2000)) {
        var_a0 = 1;
    }
    return var_a0;
}

s32 ai_candidate_cancel_flags_unless_move_test(AiCandidate *arg0)
{
    s32 var_a1;
    Cancel *temp_v1;

    temp_v1 = arg0->cancel;
    var_a1 = 0;
    if ((temp_v1->type & 0x4000) || ((temp_v1->kind & 0x2000) && !(AS(s32, arg0->move->id_flags) & 0x400000))) {
        var_a1 = 1;
    }
    return var_a1;
}

s32 ai_candidate_cancel_kind_1a_1b_test(AiCandidate *arg0)
{
    return (u32) (arg0->cancel->kind - 0x1A) < 2U;
}

s32 ai_candidate_cancel_kind_2000_and_1f80_test(AiCandidate *arg0)
{
    s32 var_v1;
    u16 temp_a0;

    temp_a0 = arg0->cancel->kind;
    var_v1 = 0;
    if (temp_a0 & 0x1F80) {
        u32 t = temp_a0 & 0x2000;

        var_v1 = 0 < t;
    }
    return var_v1;
}

s32 rand(void);

void ai_cancel_start_update_maybe(Cancel *arg0)
{
    s32 x;
    s32 idx;
    Move *p;
    AiState *q2;
    AiState *q1;
    AiState *q3;
    s32 r;
    s32 v;
    s32 w;
    s32 t0;

#ifdef PORT_PS1
    x = *(s32 *)((D_80243934->slot * 4) + (u32)D_80243920);
    p = (Move *)moves_ps1_dir_get((void *)x, arg0->next);
#else
    x = *(s32 *)((D_80243934->slot * 4) + (u32)D_80243920);
    p = *(Move **)(arg0->next * 4 + x);
#endif
    if (p->id_flags & 0x400000) {
        q1 = D_80243930;
        q1->unk_0FC = q1->unk_0FC + 1;
    }
    if (p->active_start != 0) {
        r = rand();
        r = (r & 3) + 1;
        q2 = (void *)D_80243930;
        r = r * 2;
        t0 = *(s16 *)((u8 *)q2 + r + 0x344);
        v = q2->unk_344;
        w = q2->unk_068;
        q2->unk_064 = -1;
        q2->unk_094 = v + t0;
        if (w > 0) {
            q2->unk_068 = -1;
        }
        q3 = (void *)D_80243930;
        q3->unk_050 = 0;
        q3->unk_04C = 0;
        q3->unk_05C = 0x28;
        q3->unk_06C = -1;
    }
}

s32 ai_update_maybe(Player *);

void ai_pad_update_maybe(Player *p, u16 *held, u16 *pressed)
{
    u16 cur;

    D_80243930 = (s32)(D_80304768 + p->slot * 0x3DC);
    D_80243934 = (s32)&players[p->slot];
    D_8024392C = (s32)&players[1 - p->slot];
    ai_update_maybe(p);
    cur = AS(u16, D_80243930->input);
    *pressed = cur & (cur ^ D_80243930->input_prev);
    D_80243930->input_prev = cur;
    *held = cur;
}

void func_80144404(void)
{
}

void func_8014440C(void)
{
}

/* 1 when the move of the fighter p is number 0x3B. */
s32 fighter_move_id_is_3b(Player *p)
{
    return p->move_no == 0x3B;
}

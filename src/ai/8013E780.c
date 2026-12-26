/* AI: functions 8013E780-80143C84 of the arcade program. */
#include "common.h"

s32 hit_cond_test(Player *a, s32 arg1, s32 arg2);
s32 rand();
s32 cancel_cond_test(u8 *c, Player *a, Player *b);
s32 ai_set_command(u16 id, Move *move);

/* AI planned-move pick: while +0x220 >= 0, collects in cand[] the records of the list at +0x228 (+0x224 of them)
   whose range and per-move condition pass (same check as ai_cancel_pending_step, hit_cond_test, cancel_cond_test).
   With none or D_80243934->0x2C >= 0x2000 clears +0x220/+0x224 and returns 0; without the chance +0x378 gives the
   direction bits of +0x8 as command; otherwise draws one candidate, checks its wait (+0x2C of the move) against
   +0x376, +0x258/+0x25C, +0x2A0 and a few chances, then starts it (ai_set_command), counts it at +0xFC and sets the
   timers as ai_cancel_pending_step does. */
s32 ai_cancel_full_window_play_maybe(void)
{
    Cancel *cand[10];
    s32 n;
    s32 i;
    s32 k;
    Move *m;
    Move *m2;

    n = 0;
    if (D_80243930->unk_220 < 0) {
        return n;
    }
    for (i = 0; i < D_80243930->unk_224; i++) {
        Player *pl;
        Cancel *rec;
        s32 ok;

        pl = (Player *)D_80243934;
        rec = D_80243930->unk_228[i];
        ok = 0;
        if (!(pl->anim_frame < rec->frame_min) && !(rec->frame_max < pl->anim_frame)
            && hit_cond_test(pl, D_8024392C, rec->key_test)) {
            s32 res;

            {
                s32 r;

                r = 1;
                switch (rec->next) {
                case 0xEDC:
                    r = 0;
                    if (D_80243522[0] == 0 || D_80243934->table != 4) {
                        r = 1;
                    }
                    break;
                case 0x1252:
                    if (D_80243934->table == 4) {
                        r = (rand() & 0x70) != 0;
                    }
                    break;
                case 0x1235:
                case 0x1243:
                    {
                        s16 st = D_80243934->table;

                        if (st == 0 || st == 13) {
                            r = (rand() & 0x70) == 0;
                        }
                    }
                    break;
                case 0x3B9:
                    if (D_80243934->table == 0) {
                        r = (rand() & 0x70) == 0;
                    }
                    break;
                case 0x1236:
                case 0x1245:
                    {
                        s16 st = D_80243934->table;

                        if (st == 0 || st == 13) {
                            res = 0;
                            goto done;
                        }
                    }
                    break;
                case 0x4C7:
                    res = 0;
                    goto done;
                }
                res = r;
            }
        done:
            if (res != 0 && cancel_cond_test(rec, pl, (Player *)D_8024392C)) {
                ok = 1;
            }
        }
        if (ok != 0) {
            cand[n++] = D_80243930->unk_228[i];
        }
    }
    if (n <= 0 || D_80243934->opp_angle_diff >= 0x2000) {
        goto fail;
    }
    if ((rand() & 0xFFF) >= D_80243930->unk_378) {
        D_80243930->input = D_80243930->input_prev & 0x3C00;
        return 1;
    }
    {
        s32 t;

        t = n * ((rand() + D_80243928) & 0x7FFF);
        D_80243928 = D_80243928 * 5 + 3;
        k = t >> 15;
    }
#ifdef PORT_PS1
    m = (Move *)moves_ps1_get(D_80243934->slot, cand[k]->next);
#else
    m = ((Move ***)D_80243920)[D_80243934->slot][cand[k]->next];
#endif
    if (m->active_start != 0) {
        s32 f;

        if (D_80243930->unk_220 >= D_80243930->unk_376) {
            goto fail;
        }
        if (D_80243930->unk_258 >= D_80243930->unk_25C) {
            goto fail;
        }
        if (D_80243930->unk_2A0 < m->active_start) {
            goto fail;
        }
        f = 0;
        if ((rand() & 0xFFF) >= D_80243930->unk_386 && (rand() & 0x1F) != 0) {
            s32 v = D_80243930->unk_020;

            if ((v < 2 && D_80243930->unk_084 >= 0) || v >= 4
                || ((D_80243930->unk_334 & 4) && D_8024392C->in_air == 0
                    && !(AS(s32, m->id_flags) & 0x10000) && FIELD(m, u16, 4) != 0x10F && FIELD(m, u16, 4) != 0x51F)
                || D_80243934->opp_angle_diff > 0x3800) {
                f = 1;
            }
        }
        if (f != 0) {
        fail:
            D_80243930->unk_220 = 0;
            D_80243930->unk_224 = 0;
            return 0;
        }
    }
    {
        Cancel **pc = &cand[k];
        u8 ***tbl = (u8 ***)D_80243920;
        Player *pl = D_80243934;
        Cancel *c;

        c = *pc;
#ifdef PORT_PS1
        ai_set_command(c->type, moves_ps1_dir_get(tbl[pl->slot], c->next));
        m2 = moves_ps1_dir_get(tbl[D_80243934->slot], (*pc)->next);
#else
        ai_set_command(c->type, tbl[pl->slot][c->next]);
        m2 = tbl[D_80243934->slot][(*pc)->next];
#endif
    }
    if (AS(s32, m2->id_flags) & 0x400000) {
        D_80243930->unk_0FC++;
    }
    if (m2->active_start != 0) {
        AiState *q;
        s32 off;

        off = ((rand() & 3) + 1) * 2;
        q = (u8 *)D_80243930;
        q->unk_094 = q->unk_344 + FIELD((u8 *)q + off, s16, 0x344);
        q->unk_064 = -1;
        if (q->unk_068 > 0) {
            q->unk_068 = -1;
        }
        D_80243930->unk_050 = 0;
        D_80243930->unk_04C = 0;
        D_80243930->unk_05C = 0x28;
        D_80243930->unk_06C = -1;
    }
    return 1;
}

s32 rand();

/* Picks the AI command when it has no move under way: skipped while D_80243930->0x9C < 0 and the byte +0x2C of
   D_8024392C->0xB0 is set and >= D_8024392C->0xB4 + 30. Then, with +0xA4 set and +0x98 clear, the reset command
   (0x1800, 0x800 when +0x338 is 0x217; none while D_80243934->0x2E); else when D_80243934->0x106 is set the same
   with three moves (0x217, 0x31F, 0x412) giving 0x800, taken with the chance +0x3AE / 4096; else, with +0x98 set,
   the direction bits of +0x8 (& 0x3C00). */
s32 ai_buttons_1800_press_maybe(void)
{
    s32 ret;
    s32 r;
    AiState *p;

    ret = 0;
    if (D_80243930->unk_09C < 0) {
        Player *q = (u8 *)D_8024392C;

        if (q->move->active_start != 0
            && q->move->active_start - 0x1E >= q->anim_frame) {
            return ret;
        }
    }
    p = (u8 *)D_80243930;
    if (p->unk_0A4 != 0 && p->unk_098 == 0) {
        s32 cmd;

        if (D_80243934->unk_02E == 0) {
            s32 c;

            p->unk_05C = 0x28;
            p->unk_050 = 0;
            p->unk_04C = 0;
            p->unk_06C = -1;
            c = 0x1800;
            if (p->unk_338 == 0x217) {
                c = 0x800;
            }
            r = c;
        } else {
            r = 0;
        }
        cmd = (u16)r;
        if (cmd != 0) {
            ret = 1;
            D_80243930->input = cmd;
        }
    } else if (D_80243934->unk_106 != 0) {
        s32 cmd;

        if (D_80243934->unk_02E == 0) {
            p = (u8 *)D_80243930;
            p->unk_05C = 0x28;
            p->unk_050 = 0;
            p->unk_04C = 0;
            p->unk_06C = -1;
            switch (AS(u32, p->unk_338)) {
            case 0x217:
            case 0x31F:
            case 0x412:
                r = 0x800;
                break;
            default:
                r = 0x1800;
                break;
            }
        } else {
            r = 0;
        }
        cmd = (u16)r;
        if (cmd != 0) {
            if ((rand() & 0xFFF) < D_80243930->unk_3AE) {
                D_80243930->input = cmd;
                ret = 1;
            }
        }
    } else {
        p = (u8 *)D_80243930;
        if (p->unk_098 != 0) {
            ret = 1;
            p->input = p->input_prev & 0x3C00;
        }
    }
    return ret;
}

s32 rand();

/* AI reaction to the opponent (D_80243934) and its own state, returning 1 with a command at +0x6: 0x1400 or 0x400 by
   the chance +0x388 when D_8024392C->0xB0->0x19 is set; when D_80243934->0x2C > 0x6000 (and +0x24 < 2) 0,
   0x1040/0x1020 or, by the chance +0x386, the command of the shared check on D_80243934->0x18 == 7 (0x400, 0x800
   when 0x2C >= 0x4000) else 0x400 (no chance: +0x94 = -2 and 0); otherwise, when 0x2C > 0x1000 and rand() < 0x2C,
   and the chance +0x386 fails: timers (+0x4C = 8, +0x50 = 0, +0x5C = 0x30), the same check, the reset command (1 in
   8 with +0x2A4), 0x800 (1 in 2 with +0x24 < 3) or 0x400. */
s32 ai_opp_angle_input_set(void)
{
    if (D_80243930->unk_07C != 0) {
        return 0;
    }
    if (D_8024392C->move->air_start != 0 && D_80243930->unk_024 < 2
        && (rand() & 0xFFF) < D_80243930->unk_388) {
        if (D_80243934->opp_angle_diff < 0x4000 && D_80243930->unk_034 < -10) {
            D_80243930->input = 0x1400;
        ok:
            return 1;
        }
        if (D_8024392C->move->air_end - D_8024392C->anim_frame >= 0x15
            && D_80243934->opp_angle_diff >= 0x4001) {
            D_80243930->input = 0x400;
            return 1;
        }
    }
    if (D_80243934->opp_angle_diff > 0x6000 && D_80243930->unk_024 < 2) {
        if (D_8024392C->in_air != 0) {
            D_80243930->input = 0;
            goto ok;
        }
        if (D_80243930->unk_29C != 0) {
            D_80243930->input = ((D_80243930->unk_004 & 1) == D_80243930->player) ? 0x1040 : 0x1020;
            goto ok;
        }
        if ((rand() & 0xFFF) < D_80243930->unk_386) {
            s32 r;
            Player *o = (u8 *)D_80243934;

            if (o->table == 7) {
                s32 v;

                v = 0x400;
                if (o->opp_angle_diff >= 0x4000) {
                    v = 0x800;
                }
                D_80243930->input = v;
                r = 1;
            } else {
                r = 0;
            }
            if (r != 0) {
                goto ok;
            }
            D_80243930->input = 0x400;
            goto ok;
        } else {
            D_80243930->unk_094 = -2;
        }
    } else if (D_80243934->opp_angle_diff > 0x1000 && rand() < D_80243934->opp_angle_diff
               && (rand() & 0xFFF) >= D_80243930->unk_386) {
        {
            s32 r;
            Player *o = D_80243934;

            D_80243930->unk_04C = 8;
            D_80243930->unk_050 = 0;
            D_80243930->unk_05C = 0x30;

            if (o->table == 7) {
                s32 v;

                v = 0x400;
                if (o->opp_angle_diff >= 0x4000) {
                    v = 0x800;
                }
                D_80243930->input = v;
                r = 1;
            } else {
                r = 0;
            }
            if (r != 0) {
                goto ok;
            }
        }
        if (D_80243930->unk_2A4 != 0 && (rand() & 7) == 0) {
            s32 r;

            if (D_80243934->unk_02E == 0) {
                AiState *q = (u8 *)D_80243930;
                s32 c;

                q->unk_05C = 0x28;
                q->unk_050 = 0;
                q->unk_04C = 0;
                q->unk_06C = -1;
                c = 0x1800;
                if (q->unk_338 == 0x217) {
                    c = 0x800;
                }
                r = c;
            } else {
                r = 0;
            }
            D_80243930->input = r;
            goto ok;
        }
        if (D_80243930->unk_024 < 3 && (rand() & 1)) {
            D_80243930->input = 0x800;
            goto ok;
        }
        {
            s32 c = 0x400;

            D_80243930->input = c;
        }
        goto ok;
    }
    return 0;
}

s32 rand();

/* Draws the AI action class (0-8): x is a draw in 0..4095, r is chosen by thresholds on x from the column +0x20
   (when +0x94 < 0x24) or +0x24 (otherwise) of the AI state; classes 3 and 6 are dropped with the chances 1 - +0x38C
   / 4096 (second table) and +0x386 / 4096 (when bit 0x80000 of +0x334 or +0x338 is set). Nothing while +0x28C is
   set. */
s32 ai_action_class_draw_maybe(void)
{
    s32 x;
    s32 r;
    AiState *p;

    {
        s32 t;

        t = 0x1000 * ((rand() + D_80243928) & 0x7FFF);
        D_80243928 = D_80243928 * 5 + 3;
        x = t >> 15;
    }
    r = 0;
    p = (u8 *)D_80243930;
    if (p->unk_28C != 0) {
        return r;
    }
    switch (p->unk_094 >= 0x24) {
    case 0:
        switch (p->unk_020) {
        case 0:
        case 1:
            if (x < 0x14) {
                r = 3;
            }
            break;
        case 2:
            if (x < 0x7A) {
                r = 5;
            } else if (x < 0x1EB) {
                r = 1;
            } else if (x < 0x214) {
                r = 3;
            } else if (x < (D_80243930->unk_364 << 12) / 1000) {
                r = 8;
            }
            break;
        case 3:
            if (x < 0x666) {
                r = 2;
            } else if (x < 0xB33) {
                r = 1;
            }
            break;
        case 4:
            if (x < 0xCC) {
                r = 2;
            } else if (x < 0x599) {
                r = 4;
            } else {
                r = 1;
            }
            break;
        case 5:
            if (D_80243930->unk_038 >= 0x2D1 || D_80243930->unk_29C != 0 || x < 0x11E) {
                r = 4;
            } else {
                r = 1;
            }
            break;
        }
        break;
    case 1:
        switch (p->unk_024) {
        case 0:
        case 1:
            if (x < 0x199) {
                r = 6;
            } else if (x < 0x333) {
                r = 3;
            }
            break;
        case 2:
            if (x < 0x28) {
                r = 2;
            } else if (x < 0x170) {
                r = 3;
            }
            break;
        case 3:
            if (x < 0x1EB) {
                r = 2;
            } else if (x < 0x214) {
                r = 5;
            } else if (x < 0x218) {
                r = 3;
            } else if (x < 0x22D) {
                r = 1;
            } else if (x < 0x241 && (D_80243930->unk_328 & 2)) {
                r = 8;
            }
            break;
        case 4:
            if (x < 0x80) {
                r = 2;
            } else if (x < 0x90) {
                r = 5;
            } else if (x < 0xC0) {
                r = 8;
            } else if (x < 0x3C0) {
                r = 1;
            }
            break;
        case 5:
            if (D_80243930->unk_038 >= 0x2D1 || D_80243930->unk_29C != 0 || x < 0x51) {
                r = 4;
            } else if (x < 0xCC) {
                r = 2;
            } else if (x < 0x400) {
                r = 1;
            } else if (x < 0x5EB) {
                r = 5;
            }
            break;
        }
        if (r == 3 || r == 6) {
            if ((rand() & 0xFFF) >= D_80243930->unk_38C) {
                r = 0;
            }
        }
        break;
    }
    if (r == 3 || r == 6) {
        if ((D_80243930->unk_334 & 0x80000) || D_80243930->unk_338 != 0) {
            if ((rand() & 0xFFF) < D_80243930->unk_386) {
                r = 0;
            }
        }
    }
    return r;
}

s32 rand();
s32 ai_pick_candidate_maybe(void);
s32 ai_action_class_draw_maybe(void);
void ai_side_script_start(s32 idx);
s32 ai_candidate_cancel_8001_test(AiCandidate *);
s32 ai_candidate_cancel_8002_test(AiCandidate *);
s32 ai_candidate_move_attr_20000_test(AiCandidate *);
s32 ai_candidate_no_active_next_not_in_pair_test(AiCandidate *);

typedef struct {
    u32 pad[6];
    u32 mask;
} MaskAt18_8013F648;

/* AI planning while +0xCC < 0: resets the timers (+0x5C = 40, +0x50, +0x4C, +0x6C = -1) when +0x28C is set and
   fighters_distance < 7001 or when the opponent's move matches the mask table of ai_cand_table_maybe indexed by
   +0x24; otherwise, in mode +0x50 == 2, gives 0x800 (with a reset) or 0x400, or activates the
   ai_candidate_cancel_8001_test records, or keeps the direction bits of +0x8. Once the timers ran out it asks
   ai_action_class_draw_maybe for an action class (0-10) and acts on it: filters of the D_80304F28 table
   (ai_candidate_cancel_8001_test, ai_candidate_cancel_8002_test, ai_candidate_move_attr_20000_test,
   ai_candidate_no_active_next_not_in_pair_test), random timers (draws below 8, 10, 15, 20, 5), commands
   0x400/0x1400/0x800/0x1800, the script D_8001F73A at +0xC, or ai_side_script_start(-1); most paths end in
   ai_pick_candidate_maybe. */
s32 ai_action_plan_run_maybe(void)
{
    if (D_80243930->unk_0CC >= 0) {
        return 0;
    }
    if (D_80243930->unk_04C < 0) {
        goto waiting;
    }
    if (D_80243930->unk_28C != 0 && (u32)fighters_distance < 7001) {
        D_80243930->unk_05C = 0x28;
        D_80243930->unk_050 = 0;
        D_80243930->unk_04C = 0;
        D_80243930->unk_06C = -1;
        goto pick;
    }
    if (D_80243930->unk_020 > 0) {
        s32 f;

        if ((rand() & 0xFFF) < D_80243930->unk_386) {
            goto keep;
        }
        if (D_80243930->unk_2A4 == 0) {
            f = 0;
        } else if ((u32)fighters_distance >= 0xB87) {
            f = 0;
        } else if (D_8024392C->opp_angle_diff >= 0x5000) {
            f = 0;
        } else if (D_80243930->unk_098 != 0) {
            f = 0;
        } else {
            u32 m = D_8024392C->move->id_flags & 0xFFFF0000;
            s32 idx = D_80243930->unk_024;

            if (!(m & 0x1C0000)) {
                m |= 0xC0000;
            }
            f = (m & ((MaskAt18_8013F648 *)((u32 *)ai_cand_table_maybe + idx))->mask) != 0;
        }
        if (f == 0) {
            goto keep;
        }
    }
    D_80243930->unk_05C = 0x28;
    D_80243930->unk_050 = 0;
    D_80243930->unk_04C = 0;
    D_80243930->unk_06C = -1;
    goto pick;
keep:
    if (D_80243930->unk_050 == 2) {
        AiState *p;
        s32 c;

        if (D_80243930->unk_28C != 0 && (u32)fighters_distance < 7001) {
            p = (u8 *)D_80243930;
            p->unk_05C = 0x28;
            p->unk_06C = -1;
            c = 0x800;
            p->unk_050 = 0;
            p->unk_04C = 0;
        } else if (D_80243930->unk_024 < 3 && (rand() & 0xFFF) < 0x20) {
            p = (u8 *)D_80243930;
            p->unk_05C = 0x28;
            p->unk_06C = -1;
            c = 0x800;
            p->unk_050 = 0;
            p->unk_04C = 0;
        } else {
            p = (u8 *)D_80243930;
            c = 0x400;
        }
        p->input = c;
        return 1;
    }
    switch (D_80243930->unk_094 >= 0x24) {
    case 0:
        if (D_80243930->unk_024 != 2 || (rand() & 0xF) != 0) {
            break;
        }
        {
            s32 (*test)(AiCandidate *);
            s32 cnt;
            s32 i;
            AiCandidate *e;

            e = D_80304F28;
            i = 0;
            cnt = i;
            test = ai_candidate_cancel_8001_test;
            for (; i < D_80243930->unk_0AC; i++, e++) {
                if (e->state == 0 && test(e) != 0) {
                    e->state = 1;
                    cnt++;
                }
            }
            D_80243930->unk_0B0 += cnt;
            if (cnt > 0 && ai_pick_candidate_maybe() >= 0) {
                D_80243930->unk_050 = 0;
                D_80243930->unk_04C = 0;
                D_80243930->unk_05C = 0x28;
                return 1;
            }
        }
        break;
    }
    D_80243930->input = D_80243930->input_prev & 0x3C00;
    return 1;

waiting:
    if (D_80243930->unk_07C != 0) {
        goto ret0;
    }
    if (D_80243930->unk_070 >= 0) {
        goto ret0;
    }
    if (D_80243930->unk_06C >= 0) {
        goto ret0;
    }
    if (D_80243930->unk_068 >= 0) {
        goto ret0;
    }
pick:
    if (D_80243930->unk_05C >= 0) {
        goto ret0;
    }
    if (D_80243930->unk_06C >= 0) {
        goto ret0;
    }
    switch (ai_action_class_draw_maybe()) {
    case 1:
        {
            s32 (*test)(AiCandidate *);
            s32 cnt;
            s32 i;
            AiCandidate *e;

            e = D_80304F28;
            i = 0;
            cnt = i;
            test = ai_candidate_cancel_8001_test;
            for (; i < D_80243930->unk_0AC; i++, e++) {
                if (e->state == 0 && test(e) != 0) {
                    e->state = 1;
                    cnt++;
                }
            }
            D_80243930->unk_0B0 += cnt;
            if (cnt > 0) {
                D_80243930->unk_050 = 0;
                D_80243930->unk_04C = 0;
                D_80243930->unk_05C = 0x28;
                goto call;
            }
        }
    case 2:
        switch (D_80243930->unk_020) {
        case 0:
        case 1:
        case 2:
            {
                u32 x = (u32)((rand() + D_80243928) & 0x7FFF) >> 12;

                D_80243928 = D_80243928 * 5 + 3;
                D_80243930->unk_050 = 0;
                D_80243930->unk_04C = x + 4;
                D_80243930->unk_05C = x + 0x2C;
            }
            break;
        case 3:
            {
                s32 k = 10;
                s32 t = k * ((rand() + D_80243928) & 0x7FFF);
                s32 x;

                D_80243928 = D_80243928 * 5 + 3;
                x = t >> 15;
                D_80243930->unk_050 = 0;
                D_80243930->unk_04C = x + 10;
                D_80243930->unk_05C = x + 0x32;
            }
            break;
        default:
            {
                s32 k = 15;
                s32 t = k * ((rand() + D_80243928) & 0x7FFF);
                s32 x;

                D_80243928 = D_80243928 * 5 + 3;
                x = t >> 15;
                D_80243930->unk_050 = 0;
                D_80243930->unk_04C = x + 15;
                D_80243930->unk_05C = x + 0x37;
            }
            break;
        }
        {
            s32 c = 0x400;

            if (D_80243930->unk_054 > 0) {
                c = 0x1400;
            }
            D_80243930->input = c;
        }
        return 1;
    case 4:
        {
            s32 (*test)(AiCandidate *);
            s32 cnt;
            s32 i;
            AiCandidate *e;

            e = D_80304F28;
            i = 0;
            cnt = i;
            test = ai_candidate_cancel_8001_test;
            for (; i < D_80243930->unk_0AC; i++, e++) {
                if (e->state == 0 && test(e) != 0) {
                    e->state = 1;
                    cnt++;
                }
            }
            D_80243930->unk_0B0 += cnt;
            if (cnt > 0) {
                D_80243930->unk_050 = 2;
                D_80243930->unk_04C = 0xFA;
                D_80243930->unk_05C = 0x136;
                goto call;
            }
        }
    case 5:
        {
            s32 k = 20;
            s32 t = k * ((rand() + D_80243928) & 0x7FFF);
            s32 x;
            s32 c;

            D_80243928 = D_80243928 * 5 + 3;
            x = t >> 15;
            c = 0x400;
            D_80243930->unk_050 = 0;
            D_80243930->unk_04C = x + 0x28;
            D_80243930->unk_05C = x + 0x50;
            if (D_80243930->unk_054 > 0) {
                c = 0x1400;
            }
            D_80243930->input = c;
        }
        return 1;
    case 7:
        if (rand() & 0x40) {
            goto ret0;
        }
        D_80243930->script = (u16 *)D_8001F73A;
        D_80243930->unk_05C = 0x50;
        return 1;
    case 6:
        {
            s32 (*test)(AiCandidate *);
            s32 cnt;
            s32 i;
            AiCandidate *e;

            e = D_80304F28;
            i = 0;
            cnt = i;
            test = ai_candidate_cancel_8002_test;
            for (; i < D_80243930->unk_0AC; i++, e++) {
                if (e->state == 0 && test(e) != 0) {
                    e->state = 1;
                    cnt++;
                }
            }
            D_80243930->unk_0B0 += cnt;
            if (cnt > 0) {
                D_80243930->unk_05C = 0x3C;
                goto call;
            }
        }
    case 3:
        {
            s32 k = 5;
            s32 t = k * ((rand() + D_80243928) & 0x7FFF);
            s32 x;
            s32 c;

            D_80243928 = D_80243928 * 5 + 3;
            x = t >> 15;
            c = 0x800;
            D_80243930->unk_050 = 0;
            D_80243930->unk_04C = x + 0x14;
            D_80243930->unk_05C = x + 0x3C;
            if (D_80243930->unk_054 > 0) {
                c = 0x1800;
            }
            D_80243930->input = c;
        }
        return 1;
    case 9:
        {
            s32 (*test)(AiCandidate *);
            s32 cnt;
            s32 i;
            AiCandidate *e;

            e = D_80304F28;
            i = 0;
            cnt = i;
            test = ai_candidate_move_attr_20000_test;
            for (; i < D_80243930->unk_0AC; i++, e++) {
                if (e->state == 0 && test(e) != 0) {
                    e->state = 1;
                    cnt++;
                }
            }
            D_80243930->unk_0B0 += cnt;
            if (cnt <= 0) {
                break;
            }
        }
        {
            s32 k = 5;
            s32 t = k * ((rand() + D_80243928) & 0x7FFF);
            s32 x;

            D_80243928 = D_80243928 * 5 + 3;
            x = t >> 15;
            D_80243930->unk_050 = 0;
            D_80243930->unk_04C = x + 0x14;
            D_80243930->unk_05C = x + 0x3C;
        }
        goto call;
    case 8:
        if (D_80243930->unk_024 >= 3 || D_80243930->unk_2A0 >= 11) {
            ai_side_script_start(-1);
        }
        goto call;
    case 10:
        if (D_80243930->unk_05C >= 0) {
            goto call;
        }
        {
            s32 (*test)(AiCandidate *);
            s32 cnt;
            s32 i;
            AiCandidate *e;

            e = D_80304F28;
            i = 0;
            cnt = i;
            test = ai_candidate_no_active_next_not_in_pair_test;
            for (; i < D_80243930->unk_0AC; i++, e++) {
                if (e->state == 0 && test(e) != 0) {
                    e->state = 1;
                    cnt++;
                }
            }
            D_80243930->unk_0B0 += cnt;
            if (cnt > 0) {
                goto call;
            }
        }
    case 0:
        break;
    }
ret0:
    return 0;
call:
    return ai_pick_candidate_maybe() >= 0;
}

s32 rand();
s32 ai_pick_candidate_maybe();
s32 ai_cancel_candidates_collect_maybe();
s32 ai_candidate_cancel_kind_1c_1d_test(AiCandidate *);
s32 ai_candidate_cancel_kind_1e_test(AiCandidate *);
s32 ai_candidate_cancel_flags_test(AiCandidate *);

/* AI choice when (state +0x328 == 0x4C02, D_80243934->0xB0->0x2C clear): resets the timers, keeps D_80243934->0xB0
   at +0x88, fills the D_80304F28 table (ai_cancel_candidates_collect_maybe gives the count at +0xAC), then tries
   three filters, each with its chance (+0x3A4, +0x3AC, +0x3A2 / 4096). Each block in braces is the loop of
   ai_entries_activate_maybe (records in state 0 that the filter accepts go to state 1, their number is added to
   +0xB0). A hit calls ai_pick_candidate_maybe; no hit clears the command at +0x6. */
s32 ai_move_attr_4c02_cancel_pick_maybe(void)
{
    AiState *p;
    Player *q;
    s32 n;
    s32 cnt;

    p = (u8 *)D_80243930;
    if (FIELD(p, u16, 0x328) != 0x4C02) {
        return 0;
    }
    q = (u8 *)D_80243934;
    if (q->move->active_start != 0) {
        return 0;
    }
    p->unk_05C = 0x28;
    p->unk_050 = 0;
    p->unk_04C = 0;
    p->unk_06C = -1;
    p->unk_088 = q->move;
    p->unk_0B0 = 0;
    n = ai_cancel_candidates_collect_maybe();
    D_80243930->unk_0AC = n;
    if (n > 0) {
        if ((rand() & 0xFFF) < D_80243930->unk_3A4) {
            {
                s32 (*test)(AiCandidate *);
                s32 i;
                AiCandidate *e;

                e = D_80304F28;
                i = 0;
                cnt = i;
                test = ai_candidate_cancel_kind_1e_test;
                for (; i < D_80243930->unk_0AC; i++, e++) {
                    if (e->state == 0 && test(e) != 0) {
                        e->state = 1;
                        cnt++;
                    }
                }
                D_80243930->unk_0B0 += cnt;
            }
            if (cnt > 0) {
                D_80243930->unk_0E0 = 1;
                D_80243930->unk_0E4 = 1;
                D_80243930->unk_094 = -1;
                goto found;
            }
        }
        if ((rand() & 0xFFF) < D_80243930->unk_3AC) {
            {
                s32 (*test)(AiCandidate *);
                s32 i;
                AiCandidate *e;

                e = D_80304F28;
                i = 0;
                cnt = i;
                test = ai_candidate_cancel_flags_test;
                for (; i < D_80243930->unk_0AC; i++, e++) {
                    if (e->state == 0 && test(e) != 0) {
                        e->state = 1;
                        cnt++;
                    }
                }
                D_80243930->unk_0B0 += cnt;
            }
            if (cnt > 0) {
                goto found;
            }
        }
        if ((rand() & 0xFFF) < D_80243930->unk_3A2) {
            {
                s32 (*test)(AiCandidate *);
                s32 i;
                AiCandidate *e;

                e = D_80304F28;
                i = 0;
                cnt = i;
                test = ai_candidate_cancel_kind_1c_1d_test;
                for (; i < D_80243930->unk_0AC; i++, e++) {
                    if (e->state == 0 && test(e) != 0) {
                        e->state = 1;
                        cnt++;
                    }
                }
                D_80243930->unk_0B0 += cnt;
            }
            if (cnt > 0) {
            found:
                ai_pick_candidate_maybe();
                return 1;
            }
        }
    }
    D_80243930->input = 0;
    return 1;
}

s32 rand();
s32 ai_cancel_candidates_collect_maybe();
s32 ai_pick_candidate_maybe();
s32 ai_candidate_hit_test_maybe(AiCandidate *);
s32 ai_candidate_move_id_10f_or_flag_test(AiCandidate *arg0);
s32 ai_candidate_cancel_8001_or_attr_test(AiCandidate *arg0);

/* AI reaction while D_80243934->0x11A is clear and +0x328 has bit
   0x404: if the opponent's current move has a cancel of kind 0x34 (scan of its 14-byte cancel list,
   0x800D entries pointing into cancels_shared), counts +0xA0 down and gives the command 0x100 (+0xA0 from
   the +0x33C table); otherwise fills the D_80304F28 table (ai_cancel_candidates_collect_maybe), picks a set of choices
   from the situation (sel, bit mask of D_8001FA70 entries), draws one with ai_rand_range(6) until it
   is in the set, and acts on it (commands 0x2000, 0x200/0x1200, 0x800, or one of three filters on the
   table then ai_pick_candidate_maybe). Returns 0 only when it does not apply. */
s32 ai_move_attr_404_choice_run_maybe(void)
{
    s32 sel;
    s32 res;
    s32 cmd;
    AiState *p;
    AiState *q;

    if (D_80243934->in_air != 0 || (D_80243930->unk_328 & 0x404) == 0) {
        D_80243930->unk_048 = 0;
        D_80243930->unk_320 = 0;
        return 0;
    }
    if (D_80243930->unk_318 >= 0) {
        D_80243930->unk_31C++;
    } else {
        D_80243930->unk_31C = 0;
    }
    {
        Cancel *c;
        Cancel *e;
        s32 kind;
        s32 done;
        s32 n;
        s32 j;

        kind = 0x34;
        c = (Cancel *)D_80243934->move->cancels;
        done = 0;
        while (c->type != 0x8000 && done == 0) {
            if (c->type == 0x800D) {
                n = c->count;
                e = (Cancel *)port_cancel_call(c);
            } else {
                n = 1;
                e = c;
            }
            for (j = 0; j < n; j++, e++) {
                if ((e->cond & ~0x80) == kind) {
                    res = 1;
                    goto scanned;
                }
            }
            c++;
        }
        res = 0;
    }
scanned:
    if (res != 0) {
        s32 t;

        p = (u8 *)D_80243930;
        p->unk_048 = 1;
        t = p->unk_0A0 - 1;
        p->unk_0A0 = t;
        if (t >= 0) {
            goto idle;
        }
        {
            s32 off = (rand() & 3) * 2;
            AiState *q = D_80243930;
            s32 v = FIELD((u8 *)q + off, s16, 0x33C);

            q->input = 0x100;
            q->unk_0A0 = v;
        }
        goto ret1;
    }
    D_80243930->unk_088 = D_80243934->move;
    D_80243930->unk_0B0 = 0;
    {
        s32 n = ai_cancel_candidates_collect_maybe();

        p = (u8 *)D_80243930;
        p->unk_0AC = n;
        if (n <= 0) {
        idle:
            p->input = 0;
            goto ret1;
        }
    }
    {
        p->unk_048 = 1;
        p->unk_05C = 0x28;
        p->unk_06C = -1;
        p->unk_050 = 0;
        p->unk_04C = 0;
        p->unk_0CC = 0x10;
        if (++p->unk_320 >= 0xB4) {
            sel = 0x3F;
            goto chosen;
        }
        if (!(p->unk_334 & 0x200000) || D_8024392C->move->active_start != 0) {
            if (p->unk_338 != 0x607 || (p->unk_330 & 0x10000)) {
                goto other;
            }
        }
    }
    {
        Player *q = D_8024392C;

        if (q->move->active_end > q->anim_frame && q->table == 0xE
            && q->move_no == 0xBA2 && (u32)fighters_distance < 2000) {
            D_80243930->input = 0;
            return 1;
        }
    }
other:
    {
        Player *q = D_8024392C;
        u8 *mv = ((u8 *)q->move);

        if (mv[0x2C] != 0) {
            p = (u8 *)D_80243930;
            if (p->unk_2A0 >= 0xC || mv[0x2D] < q->anim_frame) {
                if (p->unk_020 >= 2) {
                    sel = 0;
                    goto chosen;
                }
                sel = 0x28;
                if (p->unk_334 & 2) {
                    sel = 0x38;
                }
                p->unk_048 = 0;
                goto chosen;
            }
            if (p->unk_338 == 0x10F || (p->unk_330 & 0x10000)) {
                sel = 0;
                if ((p->unk_004 & 1) != p->player) {
                    goto chosen;
                }
                p->unk_048 = 0;
                if (rand() & 2) {
                    sel = 0x38;
                    goto chosen;
                }
                if (D_8024392C->move->air_start == 0 && D_80243934->opp_angle_diff <= 0x4000) {
                    sel = 4;
                    if (!(D_80243930->unk_334 & 0x200000)) {
                        goto chosen;
                    }
                }
                sel = 2;
                if ((rand() & 0x3F) == 0) {
                    sel = 4;
                }
                goto chosen;
            }
            {
                s32 v = p->unk_024;

                if (v >= 3 || (v >= 2 && p->unk_034 >= 0xB)) {
                    sel = 1;
                } else {
                    sel = 0;
                    if (rand() & 0xF) {
                        sel = 0x3F;
                    }
                }
            }
            D_80243930->unk_048 = 0;
            goto chosen;
        }
        p = (u8 *)D_80243930;
        if (p->unk_020 < 3) {
            sel = 0;
            if ((p->unk_004 & 1) != p->player) {
                goto chosen;
            }
            p->unk_048 = 0;
            if (p->unk_094 < 0) {
                if ((rand() & 0x3F) == 0) {
                    sel = 0x38;
                    D_80243930->unk_048 = 0;
                } else {
                    sel = 7;
                }
            } else {
                sel = 7;
            }
            goto chosen;
        }
        sel = 7;
        if (p->unk_024 < 4) {
            sel = 0x3F;
        }
        p->unk_048 = 0;
    }
chosen:
    if (sel == 0x80) {
        D_80243930->input = 0;
        return 0;
    }
    if (sel == 0) {
        goto none;
    }
    {
        u32 bit;
        u32 *bits = (u32 *)D_8001FA70;
        s32 six = 6;

        do {
            s32 t;

            t = ((rand() + D_80243928) & 0x7FFF) * six;
            D_80243928 = D_80243928 * 5 + 3;
            bit = bits[t >> 15];
        } while (!(sel & bit));
        switch (bit) {
        case 1:
            D_80243930->input = 0x2000;
            return 1;
        case 2:
            q = (u8 *)D_80243930;
            if (AS(u16, q->unk_004) & 7) {
                cmd = 0x200;
                sel = 0;
            } else {
                cmd = 0x1200;
            }
            goto set_cmd;
        case 4:
            D_80243930->input = 0x800;
            return 1;
        case 8:
            {
                s32 (*test)(AiCandidate *);
                s32 i;
                s32 cnt;
                AiCandidate *e;

                e = D_80304F28;
                i = 0;
                cnt = i;
                test = ai_candidate_hit_test_maybe;
                for (; i < D_80243930->unk_0AC; i++, e++) {
                    if (e->state == 0 && test(e) != 0) {
                        e->state = 1;
                        cnt++;
                    }
                }
                D_80243930->unk_0B0 += cnt;
            }
            break;
        case 16:
            {
                s32 (*test)(AiCandidate *);
                s32 i;
                s32 cnt;
                AiCandidate *e;

                e = D_80304F28;
                i = 0;
                cnt = i;
                test = ai_candidate_move_id_10f_or_flag_test;
                for (; i < D_80243930->unk_0AC; i++, e++) {
                    if (e->state == 0 && test(e) != 0) {
                        e->state = 1;
                        cnt++;
                    }
                }
                D_80243930->unk_0B0 += cnt;
            }
            break;
        case 32:
            {
                s32 (*test)(AiCandidate *);
                s32 i;
                s32 cnt;
                AiCandidate *e;

                e = D_80304F28;
                i = 0;
                cnt = i;
                test = ai_candidate_cancel_8001_or_attr_test;
                for (; i < D_80243930->unk_0AC; i++, e++) {
                    if (e->state == 0 && test(e) != 0) {
                        e->state = 1;
                        cnt++;
                    }
                }
                D_80243930->unk_0B0 += cnt;
            }
            break;
        }
    }
    {
        q = (u8 *)D_80243930;
        if (q->unk_0B0 <= 0) {
            if (q->unk_320 >= 0xB4 && ((AS(u16, q->unk_004) >> 1) & 7) == 0) {
                cmd = 0x2000;
            set_cmd:
                q->input = cmd;
            } else {
            none:
                D_80243930->input = 0;
            }
        } else if (ai_pick_candidate_maybe() >= 0) {
            D_80243930->unk_318 = 0x32;
        }
    }
ret1:
    return 1;
}

s32 rand();
s32 ai_opp_move_history_count_maybe(void);

typedef struct {
    s32 a;
    s32 b;
    s32 c;
    s32 d;
} Mode_80140AEC;

/* AI reaction pick (called by ai_reaction_run_maybe): returns 0 or an action class. Needs +0x2B8 < 0 and +0xC8
   clear; 2 when +0x9C and +0x7C are clear. Sets the guard mode +0xF8 (2 when the opponent's move
   is past its window or D_8024392C->0x2E == 2, 1 by the chance +0x37A on stances 0x607/0x706).
   Then, in order: 4 (+0xD0 < 0, +0xF8 == 1); 6, 7, 8, 9 (distance +0x2A0 windows, the move-kind mask
   of ai_cand_table_maybe indexed by +0x24 as in ai_action_plan_run_maybe, chance +0x39A, per-stance table D_8001F824);
   1/2 on the opponent moves 0x1BE/0x1B5/0x1B6/0x1A8/0x186 (bit 0x400000 of +0x330, +0xF0 = 2);
   2 with +0xF0 = 5 (chances +0x35C, +0x3B4 after ai_opp_move_history_count_maybe, +0x35E); 1 or 10 (chances +0x362,
   +0x360, stance 0x412); 5 (stance 0x412, chance +0x364, +0x2A0 in 9..11). */
s32 ai_reaction_pick_maybe(void)
{
    s32 fa;
    s32 fb;
    s32 fc;
    s32 fe;

    if (D_80243930->unk_2B8 >= 0) {
        return 0;
    }
    if (D_80243930->unk_0C8 != 0) {
        return 0;
    }
    if (D_80243930->unk_09C == 0 && D_80243930->unk_07C == 0) {
        return 2;
    }
    if (D_80243930->unk_0F8 == 0) {
        if (D_80243930->unk_2A4 == 0) {
            return 0;
        }
        if (D_80243930->unk_024 >= 4) {
            return 0;
        }
    }
    if ((((u8 *)D_8024392C->move)[0x2C] != 0
         && ((u8 *)D_8024392C->move)[0x2D] < D_8024392C->anim_frame)
        || D_8024392C->unk_02E == 2) {
        D_80243930->unk_0F8 = 2;
    }
    if (D_80243930->unk_0F8 == 0) {
        s32 k = D_80243930->unk_338;

        if ((k == 0x607 || k == 0x706 || (D_80243930->unk_334 & 0x200000))
            && (rand() & 0xFFF) < D_80243930->unk_37A) {
            D_80243930->unk_0F8 = 1;
        }
    }
    if (D_80243930->unk_0D0 < 0) {
        s32 g = D_80243930->unk_0F8;

        if (g != 2 && g != 0) {
            return 4;
        }
    }
    if ((u32)(D_80243930->unk_2A0 - 8) < 2 && D_80243930->unk_32C == 0
        && D_80243934->in_air == 0
        && ((Mode_80140AEC *)D_8001F824)[port_table_base(D_80243934->table)].a != 0) {
        if (!(AS(s32, D_8024392C->move->flags) & 8) && D_8024392C->in_air == 0) {
            if (D_80243930->unk_2A4 == 0) {
                fa = 0;
            } else if ((u32)fighters_distance >= 0xB87) {
                fa = 0;
            } else if (D_8024392C->opp_angle_diff >= 0x5000) {
                fa = 0;
            } else if (D_80243930->unk_098 != 0) {
                fa = 0;
            } else {
                u32 m = D_8024392C->move->id_flags & 0xFFFF0000;
                s32 idx = D_80243930->unk_024;

                if (!(m & 0x1C0000)) {
                    m |= 0xC0000;
                }
                fa = (m & ((u32 *)ai_cand_table_maybe)[idx]) != 0;
            }
            if (fa != 0 && (rand() & 0xFFF) < D_80243930->unk_39A) {
                return 6;
            }
        }
    }
    if (D_80243934->table == 9) {
        s32 v;

        v = D_80243930->unk_2A0;
        if (v < 0x1B) {
        if (v >= 0x16 && D_80243930->unk_32C == 0 && D_80243934->in_air == 0) {
            if (D_80243930->unk_2A4 == 0) {
                fb = 0;
            } else if ((u32)fighters_distance >= 0xB87) {
                fb = 0;
            } else if (D_8024392C->opp_angle_diff >= 0x5000) {
                fb = 0;
            } else if (D_80243930->unk_098 != 0) {
                fb = 0;
            } else {
                u32 m = D_8024392C->move->id_flags & 0xFFFF0000;
                s32 idx = D_80243930->unk_024;

                if (!(m & 0x1C0000)) {
                    m |= 0xC0000;
                }
                fb = (m & ((u32 *)ai_cand_table_maybe)[idx]) != 0;
            }
            if (fb != 0 && (rand() & 0xFFF) < D_80243930->unk_39A) {
                return 7;
            }
        }
    }
    }
    if ((u32)(D_80243930->unk_2A0 - 4) < 7 && D_80243930->unk_32C == 0
        && D_80243934->in_air == 0 && D_8024392C->in_air == 0) {
        if (D_80243930->unk_2A4 == 0) {
            fc = 0;
        } else if ((u32)fighters_distance >= 0xB87) {
            fc = 0;
        } else if (D_8024392C->opp_angle_diff >= 0x5000) {
            fc = 0;
        } else if (D_80243930->unk_098 != 0) {
            fc = 0;
        } else {
            u32 m = D_8024392C->move->id_flags & 0xFFFF0000;
            s32 idx = D_80243930->unk_024;

            if (!(m & 0x1C0000)) {
                m |= 0xC0000;
            }
            fc = (m & ((u32 *)ai_cand_table_maybe)[idx]) != 0;
        }
        if (fc != 0 && (rand() & 0xFFF) < D_80243930->unk_39A) {
            s32 k = D_80243930->unk_338;

            if ((k == 0x412 || k == 0x217 || k == 0x607 || k == 0x706)
                && ((Mode_80140AEC *)D_8001F824)[port_table_base(D_80243934->table)].b != 0) {
                return 8;
            }
            if (D_80243930->unk_338 == 0x10F
                && ((Mode_80140AEC *)D_8001F824)[port_table_base(D_80243934->table)].c != 0) {
                return 9;
            }
        }
    }
    if (D_80243930->unk_330 & 0x400000) {
        s32 mvid = D_8024392C->move_no;
        s32 ch = D_8024392C->table;
        s32 hit = 0;

        if (mvid == 0x1BE || mvid == 0x1B5 || mvid == 0x1B6 || (ch == 0xF && mvid == 0x1A8)
            || (ch == 0 && mvid == 0x1A8) || (ch == 3 && mvid == 0x186)) {
            hit = 1;
        }
        if (hit != 0 && (rand() & 0xFFF) < D_80243930->unk_37A) {
            return 1;
        }
        if ((D_80243930->unk_330 & 0x400000) && D_80243930->unk_2A0 < 0x1E
            && (rand() & 0xFFF) < D_80243930->unk_39E) {
            D_80243930->unk_0F0 = 2;
            return 2;
        }
    }
    {
        u16 w = FIELD(D_80243930, u16, 0x330);

        fe = 0;
        if ((w != 0 && w != 0x607) || D_80243930->unk_2A8 > 0) {
            fe = 1;
        }
    }
    if (fe != 0) {
        if (D_80243930->unk_098 != 0) {
            return 0;
        }
        if (D_80243930->unk_07C != 0) {
            return 0;
        }
        if (D_80243930->unk_0F0 != 0) {
            return 2;
        }
        if ((rand() & 0xFFF) < D_80243930->unk_35C
            || (ai_opp_move_history_count_maybe() >= D_80243930->unk_3B2
                && (rand() & 0xFFF) < D_80243930->unk_3B4)) {
            D_80243930->unk_0F0 = 5;
            return 2;
        }
        if (D_80243930->unk_2A8 >= 0x1F && (rand() & 0xFFF) < D_80243930->unk_35E) {
            D_80243930->unk_0F0 = 5;
            return 2;
        }
    }
    if (D_80243930->unk_09C >= 9 && (rand() & 0x1F) == 0) {
        return 1;
    }
    if (D_80243930->unk_290 != 0 && (rand() & 0xF) == 0) {
        return 1;
    }
    if (((u8 *)D_8024392C->move) == D_80243930->unk_280 && D_80243930->unk_0C8 == 0
        && (rand() & 0xFFF) < D_80243930->unk_362) {
        return 1;
    }
    if (D_80243930->unk_0C8 == 0 && (rand() & 0xFFF) < D_80243930->unk_360) {
        if (D_80243930->unk_338 == 0x412 && (rand() & 0x3F) == 0) {
            return 10;
        }
        return 1;
    }
    if (D_80243930->unk_2A8 >= 0x1F && (rand() & 0xFFF) < D_80243930->unk_362) {
        if (D_80243930->unk_338 == 0x412 && (rand() & 0x3F) == 0) {
            return 10;
        }
        return 1;
    }
    {
        s32 t;

        t = (u32)(D_80243930->unk_2A0 - 9) < 3 && D_80243934->opp_angle_diff < 0x4000
            && !(D_80243930->unk_328 & 0x400000);
        if (t == 0) {
            return 0;
        }
    }
    if (D_80243930->unk_024 != 2) {
        return 0;
    }
    if (D_80243930->unk_328 & 1) {
        return 0;
    }
    if (D_80243934->in_air != 0) {
        return 0;
    }
    if (D_80243930->unk_07C != 0) {
        return 0;
    }
    if (D_80243930->unk_338 == 0x412 && (rand() & 0xFFF) < D_80243930->unk_364) {
        return 5;
    }
    return 0;
}

s32 rand();
s32 ai_pick_candidate_maybe();
s32 ai_mark_candidates_by_state_maybe();
s32 ai_candidate_damage_limit_air_ok_test_maybe(AiCandidate *);
void ai_side_script_start(s32 idx);

/* AI choice with three tries, each returning 1 when it acts: (1) with +0xE4 set or the chance +0x366, and +0x2A0 in
   2..29: activates the D_80304F28 records ai_candidate_damage_limit_air_ok_test_maybe accepts and calls
   ai_pick_candidate_maybe; (2) with +0x7C clear, +0x330 neither 0 nor 0x607 or +0x2A8 > 0, and +0xF0 set or the
   chance +0x36A: ai_mark_candidates_by_state_maybe, then ai_pick_candidate_maybe or the reset command (as in
   ai_countdown_update_maybe); (3) with the chance +0x364, +0x2A0 in 9..11, D_80243934->0x2C < 0x4000, bit 0x400000
   of +0x328 clear and +0x24 >= 2: ai_side_script_start(-1) and +0x94 -= 10. Needs +0x2A4 set, +0x2B8 >= 0 and +0x24
   < 4. */
s32 ai_reaction_window_run_maybe(void)
{
    AiState *p;
    s32 cnt;
    s32 n;
    s32 f;

    p = (u8 *)D_80243930;
    if (p->unk_2A4 == 0) {
        return 0;
    }
    if (p->unk_2B8 < 0) {
        return 0;
    }
    if (p->unk_024 >= 4) {
        return 0;
    }
    if (p->unk_0E4 != 0 || (rand() & 0xFFF) < D_80243930->unk_366) {
        s32 v = D_80243930->unk_2A0;

        if (v < 0x1E) {
            if (v >= 2) {
                {
                    s32 (*test)(AiCandidate *);
                    s32 i;
                    AiCandidate *e;

                    e = D_80304F28;
                    i = 0;
                    cnt = i;
                    test = ai_candidate_damage_limit_air_ok_test_maybe;
                    for (; i < D_80243930->unk_0AC; i++, e++) {
                        if (e->state == 0 && test(e) != 0) {
                            e->state = 1;
                            cnt++;
                        }
                    }
                    D_80243930->unk_0B0 += cnt;
                }
                if (cnt > 0 && ai_pick_candidate_maybe() >= 0) {
                    return 1;
                }
            }
        }
    }
    p = (u8 *)D_80243930;
    if (p->unk_07C == 0) {
        u16 w = FIELD(p, u16, 0x330);

        f = 0;
        if ((w != 0 && w != 0x607) || p->unk_2A8 > 0) {
            f = 1;
        }
        if (f != 0) {
            if (D_80243930->unk_0F0 != 0 || (rand() & 0xFFF) < D_80243930->unk_36A) {
                s32 r;

                n = ai_mark_candidates_by_state_maybe();
                if (n > 0 && ai_pick_candidate_maybe() >= 0) {
                    return 1;
                }
                if (n != 0) {
                    return 1;
                }
                if (D_80243934->unk_02E == 0) {
                    s32 c;

                    p = (u8 *)D_80243930;
                    p->unk_05C = 0x28;
                    p->unk_050 = 0;
                    p->unk_04C = 0;
                    p->unk_06C = -1;
                    c = 0x1800;
                    if (p->unk_338 == 0x217) {
                        c = 0x800;
                    }
                    r = c;
                } else {
                    r = 0;
                }
                D_80243930->input = r;
                return 1;
            }
        }
    }
    if ((rand() & 0xFFF) >= D_80243930->unk_364) {
        return 0;
    }
    {
        s32 t;

        t = (u32)(D_80243930->unk_2A0 - 9) < 3 && D_80243934->opp_angle_diff < 0x4000
            && !(D_80243930->unk_328 & 0x400000);
        if (t == 0) {
            return 0;
        }
    }
    if (D_80243930->unk_024 < 2) {
        return 0;
    }
    ai_side_script_start(-1);
    D_80243930->unk_094 -= 10;
    return 1;
}

s32 ai_reaction_pick_maybe(void);
s32 ai_mark_candidates_by_state_maybe();
s32 rand();
s32 ai_step_parity_cmd400_reset_maybe(void);
void ai_side_script_start(s32 idx);
s32 ai_pick_candidate_maybe(void);
s32 ai_candidate_move_attr_1_active_zero_test(AiCandidate *);
s32 ai_candidate_damage_early_test_maybe(AiCandidate *);
s32 ai_candidate_damage_limit_not_412_test_maybe(AiCandidate *);
s32 ai_candidate_damage_limit_air_ok_test_maybe(AiCandidate *);
s32 ai_candidate_table_mask_active_test_maybe(AiCandidate *);
s32 ai_candidate_mask_or_attr_test_maybe(AiCandidate *);
s32 ai_candidate_cancel_next_in_pair_test(void *);
s32 ai_candidate_cancel_8002_test(AiCandidate *);
s32 ai_candidate_cancel_next_in_single_test(void *);
extern const u16 ai_cmd_table_ro[] ALIAS("D_8001F684");

typedef struct {
    s32 a;
    u16 *b;
    u16 *c;
    s32 d;
} Mode_80141880;

/* Activates (state 1) every free record (state 0) of the D_80304F28 table that fn accepts and counts them in n, a
   variable of the caller. */
#define AI_ACTIVATE_80141880(fn, n) \
{ \
    s32 (*test_)(AiCandidate *); \
    s32 i_; \
    AiCandidate *p_; \
 \
    p_ = D_80304F28; \
    i_ = 0; \
    n = i_; \
    test_ = fn; \
    for (; i_ < D_80243930->unk_0AC; i_++, p_++) { \
        if (p_->state == 0 && test_(p_) != 0) { \
            p_->state = 1; \
            n++; \
        } \
    } \
}

/* Same loop with its own counter, copied to out at the end. */
#define AI_ACTIVATE_CP_80141880(fn, out) \
{ \
    s32 (*test_)(AiCandidate *); \
    s32 i_; \
    s32 n_; \
    AiCandidate *p_; \
 \
    p_ = D_80304F28; \
    i_ = 0; \
    n_ = i_; \
    test_ = fn; \
    for (; i_ < D_80243930->unk_0AC; i_++, p_++) { \
        if (p_->state == 0 && test_(p_) != 0) { \
            p_->state = 1; \
            n_++; \
        } \
    } \
    out = n_; \
}

/* The AI script word decoder, as ai_script_start: next word at +0xC, command at +0x6. */
#define AI_SCRIPT_80141880(script_arg) \
{ \
    u16 *start_ = script_arg; \
    u32 word_; \
    s32 b_; \
    s16 cmd_; \
 \
    { \
        u16 *s_ = start_; \
 \
        word_ = s_[0]; \
        s_++; \
        if (*s_ == 0) { \
            D_80243930->script = NULL; \
        } else { \
            D_80243930->script = s_; \
        } \
    } \
    b_ = ((word_ & 0x100) != 0) << 9; \
    cmd_ = b_; \
    if (word_ & 0x200) { \
        cmd_ = b_ | 0x100; \
    } \
    if (word_ & 0x400) { \
        cmd_ |= 0x40; \
    } \
    if (word_ & 0x800) { \
        cmd_ |= 0x20; \
    } \
    D_80243930->input = cmd_ | ai_cmd_table_ro[word_ & 0xF]; \
}

s32 ai_reaction_run_maybe(void)
{
    s32 acted;
    s32 cnt;
    s32 r;
    s32 lim;

    acted = 0;
    cnt = acted;
    switch (ai_reaction_pick_maybe()) {
    case 0:
        break;
    case 10:
        AI_ACTIVATE_CP_80141880(ai_candidate_move_attr_1_active_zero_test, cnt);
        D_80243930->unk_0B0 += cnt;
        if (cnt > 0) {
            D_80243930->unk_0E0 = 1;
            acted = 1;
            D_80243930->unk_094 = -1;
        }
        break;
    case 1:
        {
            s32 n;

            if (D_80243930->unk_2A4 == 0) {
                AI_ACTIVATE_CP_80141880(ai_candidate_damage_early_test_maybe, cnt);
                D_80243930->unk_0B0 += cnt;
            } else if (D_80243930->unk_338 == 0x607 || D_80243930->unk_338 == 0x706
                       || (D_80243930->unk_334 & 0x200001)) {
                AI_ACTIVATE_CP_80141880(ai_candidate_damage_limit_not_412_test_maybe, cnt);
                D_80243930->unk_0B0 += cnt;
            } else {
                AI_ACTIVATE_CP_80141880(ai_candidate_damage_limit_air_ok_test_maybe, cnt);
                D_80243930->unk_0B0 += cnt;
            }
            if (D_80243930->unk_338 == 0x412) {
                AI_ACTIVATE_80141880(ai_candidate_table_mask_active_test_maybe, n);
                D_80243930->unk_0B0 += n;
                cnt += n;
            }
        }
        if (cnt > 0) {
            acted = 1;
        }
        break;
    case 2:
        D_80243930->unk_278 = 1;
        cnt = ai_mark_candidates_by_state_maybe();
        if (cnt == 0) {
            if (D_80243934->unk_02E == 0) {
                AiState *p;
                s32 c;

                p = D_80243930;
                p->unk_05C = 0x28;
                p->unk_050 = 0;
                p->unk_04C = 0;
                p->unk_06C = -1;
                c = 0x1800;
                if (p->unk_338 == 0x217) {
                    c = 0x800;
                }
                r = c;
            } else {
                r = 0;
            }
            D_80243930->input = r;
            return 1;
        }
        if (cnt == -1) {
            return 1;
        }
        acted = 1;
        break;
    case 3:
    case 4:
        if (D_80243930->unk_2C4 != 0) {
            return 0;
        }
        lim = fighters_distance;
        if (D_80243930->unk_0F8 == 1) {
            if (D_80243930->unk_020 < 3 && (rand() & 0xFFF) >= D_80243930->unk_386) {
                D_80243930->unk_0F8 = 3;
            } else {
                s32 k = 7;
                s32 t;

                t = k * ((rand() + D_80243928) & 0x7FFF);
                D_80243928 = D_80243928 * 5 + 3;
                D_80243930->unk_0F8 = ((s32 *)D_8001FA88)[t >> 15];
            }
        }
        if (D_8024392C->table == 4) {
            lim -= 300;
        }
        if ((u32)(D_80243930->unk_0F8 - 1) >= 2 && lim >= 0xB87) {
            D_80243930->unk_0F8 = 0;
            D_80243930->input = 0;
            r = 1;
        } else {
            switch (D_80243930->unk_0F8) {
            case 3:
                {
                    AiState *p = D_80243930;
                    Player *op = (u8 *)D_8024392C;
                    Move *mv;
                    s32 v;

                    p->unk_05C = 0x28;
                    p->unk_050 = 0;
                    p->unk_04C = 0;
                    p->unk_06C = -1;
                    mv = op->move;
                    if (mv->active_start == 0 || op->anim_frame <= mv->active_end) {
                        v = p->unk_2A0;
                        if (v >= 0x1D) {
                            if (p->unk_020 >= 3) {
                                D_80243930->input = ai_step_parity_cmd400_reset_maybe();
                                D_80243930->unk_094 = rand() & 0xF;
                                r = 1;
                            } else {
                                s32 n;

                                AI_ACTIVATE_80141880(ai_candidate_mask_or_attr_test_maybe, n);
                                D_80243930->unk_0B0 += n;
                                if (n > 0) {
                                    goto none;
                                }
                                r = 1;
                            }
                        } else if (v >= 9) {
                            if (lim >= 0xB87) {
                                p->input = 0;
                                r = 1;
                            } else if (p->unk_020 < 3) {
                                s32 n;

                                AI_ACTIVATE_80141880(ai_candidate_mask_or_attr_test_maybe, n);
                                D_80243930->unk_0B0 += n;
                                if (n <= 0) {
                                    r = 1;
                                } else {
                                    D_80243930->unk_094 = -1;
                                    r = 0;
                                }
                            } else if (op->opp_angle_diff >= 0x4000) {
                                goto none;
                            } else {
                                p->unk_0F8 = 4;
                                p->input = 0x800;
                                r = 1;
                            }
                        } else {
                            if (lim >= 0xB87 || op->opp_angle_diff >= 0x4000) {
                                p->input = 0;
                            } else {
                                p->input = 0x800;
                            }
                            r = 1;
                        }
                    } else {
                        goto none;
                    }
                }
                break;
            case 4:
                D_80243930->unk_05C = 0x28;
                D_80243930->unk_050 = 0;
                D_80243930->unk_04C = 0;
                D_80243930->unk_06C = -1;
                if (D_8024392C->opp_angle_diff > 0x4000 && D_80243930->unk_024 >= 2) {
                    D_80243930->input = 0x400;
                } else if (lim >= 0xB87) {
                    D_80243930->input = 0;
                } else if (D_80243930->unk_2A0 >= 9 && D_80243930->unk_020 < 2) {
                    s32 n;

                    AI_ACTIVATE_80141880(ai_candidate_mask_or_attr_test_maybe, n);
                    D_80243930->unk_0B0 += n;
                    if (n <= 0) {
                        r = 1;
                    } else {
                        D_80243930->unk_094 = -1;
                        r = 0;
                    }
                    break;
                } else {
                    AI_SCRIPT_80141880((u16 *)D_8001F726);
                }
                r = 1;
                break;
            case 5:
                if (!(D_80243930->unk_328 & 0x400000) && (rand() & 7) == 0
                    && D_80243930->unk_2A0 >= 7) {
                    if (D_8024392C->opp_angle_diff >= 0x4000) {
                        D_80243930->unk_0F8 = 3;
                    }
                    ai_side_script_start(-1);
                    r = 1;
                } else {
                    D_80243930->input = 0x400;
                    r = 0;
                }
                break;
            case 6:
                {
                    AiState *p = D_80243930;
                    s32 v;

                    p->unk_05C = 0x28;
                    p->unk_050 = 0;
                    p->unk_04C = 0;
                    p->unk_06C = -1;
                    if (lim >= 0xB87) {
                        p->input = 0;
                    } else {
                        v = p->unk_2A0;
                        if (v >= 0x1D) {
                            if (p->unk_024 <= 0) {
                                p->input = 0;
                            } else {
                                p->input = 0x800;
                            }
                        } else if (p->unk_024 >= 2 || v < 8) {
                            AI_SCRIPT_80141880((u16 *)D_8001F726);
                        } else {
                            p->input = 0x2400;
                            p->unk_06C = 0x14;
                        }
                    }
                    r = 1;
                }
                break;
            case 8:
                if (((Mode_80141880 *)D_8001F824)[port_table_base(D_80243934->table)].a == 0) {
                    D_80243930->unk_0F8 = 1;
                    goto none;
                } else {
                    AiState *p = D_80243930;
                    s32 v;

                    p->unk_05C = 0x28;
                    p->unk_050 = 0;
                    p->unk_04C = 0;
                    p->unk_06C = -1;
                    if (lim >= 0xB87) {
                        goto idle8;
                    } else {
                        v = p->unk_2A0;
                        if (v >= 0x1D) {
                            if (p->unk_024 > 0) {
                                p->input = 0x800;
                            } else {
                            idle8:
                                p->input = 0;
                            }
                        } else {
                            s32 n;

                            if (p->unk_024 < 3 && v < 8) {
                                AI_ACTIVATE_CP_80141880(ai_candidate_cancel_next_in_pair_test, n);
                                D_80243930->unk_0B0 += n;
                            } else {
                                AI_ACTIVATE_CP_80141880(ai_candidate_cancel_8002_test, n);
                                D_80243930->unk_0B0 += n;
                            }
                            ai_pick_candidate_maybe();
                        }
                    }
                    r = 1;
                }
                break;
            case 1:
            case 2:
            default:
            none:
                r = 0;
                break;
            }
        }
        return r;
    case 5:
        ai_side_script_start(-1);
        D_80243930->unk_094 -= 10;
        return 1;
    case 6:
        AI_ACTIVATE_CP_80141880(ai_candidate_cancel_next_in_pair_test, cnt);
        D_80243930->unk_0B0 += cnt;
        if (cnt > 0) {
            acted = 1;
        }
        break;
    case 7:
        AI_ACTIVATE_CP_80141880(ai_candidate_cancel_next_in_single_test, cnt);
        D_80243930->unk_0B0 += cnt;
        if (cnt > 0) {
            acted = 1;
        }
        break;
    case 8:
        AI_SCRIPT_80141880(((Mode_80141880 *)D_8001F824)[port_table_base(D_80243934->table)].b);
        return 1;
    case 9:
        AI_SCRIPT_80141880(((Mode_80141880 *)D_8001F824)[port_table_base(D_80243934->table)].c);
        return 1;
    default:
        return 0;
    }
    if (acted != 0 && cnt > 0 && ai_pick_candidate_maybe() >= 0) {
        D_80243930->unk_05C = 0x28;
        D_80243930->unk_050 = 0;
        D_80243930->unk_04C = 0;
        D_80243930->unk_06C = -1;
    }
    return acted;
}

#undef AI_ACTIVATE_80141880
#undef AI_ACTIVATE_CP_80141880
#undef AI_SCRIPT_80141880
#undef D_80243930

s32 ai_pick_candidate_maybe();
s32 rand();

/* Runs the AI routine at D_80243930->0xB4 when +0xCC < 0, with the chance +0x37A / 4096; its result:
   -1 nothing, -2 done, -3 ai_pick_candidate_maybe when the active count +0xB0 is positive, any other value is
   the command stored at +0x6 (0x400 and 0x800 also reset +0x4C, +0x50, +0x5C). Returns 1 when acted. */
s32 ai_routine_b4_run(void)
{
    s32 r;
    s32 v;

    r = 0;
    if (D_80243930->unk_0CC < 0 && D_80243930->unk_0B4 != 0
        && (rand() & 0xFFF) < D_80243930->unk_37A) {
        v = (*(s32 (**)(void))((u8 *)D_80243930 + 0xB4))();
        switch (v) {
        case -1:
            break;
        case -3:
            if (D_80243930->unk_0B0 > 0 && ai_pick_candidate_maybe() >= 0) {
                r = 1;
            }
            break;
        default:
            if (v == 0x400 || v == 0x800) {
                D_80243930->input = v;
                D_80243930->unk_04C = 0x10;
                D_80243930->unk_050 = 0;
                D_80243930->unk_05C = 0x38;
            } else {
                D_80243930->input = v;
            }
            r = 1;
            break;
        case -2:
            r = 1;
            break;
        }
    }
    return r;
}

s32 ai_pick_candidate_maybe();
s32 rand();

/* Runs the AI routine at D_80243930->0xB8 when +0xCC < 0, with the chance +0x37A / 4096; its result:
   -1 nothing, -2 done, -3 ai_pick_candidate_maybe when the active count +0xB0 is positive, any other value is
   the command stored at +0x6 (0x400 and 0x800 also reset +0x4C, +0x50, +0x5C). Returns 1 when acted. */
s32 ai_routine_b8_run(void)
{
    s32 r;
    s32 v;

    r = 0;
    if (D_80243930->unk_0CC < 0 && D_80243930->unk_0B8 != 0
        && (rand() & 0xFFF) < D_80243930->unk_37A) {
        v = (*(s32 (**)(void))((u8 *)D_80243930 + 0xB8))();
        switch (v) {
        case -1:
            break;
        case -3:
            if (D_80243930->unk_0B0 > 0 && ai_pick_candidate_maybe() >= 0) {
                r = 1;
            }
            break;
        default:
            if (v == 0x400 || v == 0x800) {
                D_80243930->input = v;
                D_80243930->unk_04C = 0x10;
                D_80243930->unk_050 = 0;
                D_80243930->unk_05C = 0x38;
            } else {
                D_80243930->input = v;
            }
            r = 1;
            break;
        case -2:
            r = 1;
            break;
        }
    }
    return r;
}

s32 rand();

extern const u16 ai_cmd_table_ro[] ALIAS("D_8001F684");

/* Chooses one of the AI scripts of D_8001F6DA (records of 12 halfwords): idx, or when idx is -1 0 or 1 from the
   halfword D_8024392C->0x2A, an angle probably (0x101-0x7FFF gives 0, 0x8001-0xFEFE 1, else random), mirrored when
   D_80243934->0x11DC > D_8024392C->0x11DC. Decodes its first word (as ai_script_start) and resets the AI timers
   (+0x5C = 40, +0x50, +0x4C cleared, +0x6C = -1). */
void ai_side_script_start(s32 idx)
{
    s32 swap;
    u16 q;
    u16 *start;
    u32 word;
    s32 b;
    s16 cmd;

    if (idx == -1) {
        swap = D_80243934->head_screen_x > D_8024392C->head_screen_x;
        q = AS(u16, D_8024392C->unk_02A);
        if (q > 0x100 && q < 0x8000) {
            idx = 0;
        } else if (q > 0x8000 && q < 0xFEFF) {
            idx = 1;
        } else {
            idx = (rand() >> 4) & 1;
        }
        if (swap) {
            idx = 1 - idx;
        }
    }
    start = (u16 *)D_8001F6DA + idx * 12;
    {
        u16 *script = start;

        word = script[0];
        script++;
        if (*script == 0) {
            D_80243930->script = NULL;
        } else {
            D_80243930->script = script;
        }
    }
    b = ((word & 0x100) != 0) << 9;
    cmd = b;
    if (word & 0x200) {
        cmd = b | 0x100;
    }
    if (word & 0x400) {
        cmd |= 0x40;
    }
    if (word & 0x800) {
        cmd |= 0x20;
    }
    D_80243930->input = cmd | ai_cmd_table_ro[word & 0xF];
    D_80243930->unk_05C = 0x28;
    D_80243930->unk_050 = 0;
    D_80243930->unk_04C = 0;
    D_80243930->unk_06C = -1;
}

s32 rand();
s32 ai_pick_candidate_maybe();
s32 ai_candidate_cancel_flags_test(AiCandidate *);
s32 ai_candidate_cancel_flags_unless_move_test(AiCandidate *);
s32 ai_candidate_cancel_kind_2000_and_1f80_test(AiCandidate *);

/* AI choice with the move filters of the D_80304F28 table: when +0x3D4 is set, activates the records that
   ai_candidate_cancel_flags_unless_move_test accepts (or ai_candidate_cancel_flags_test when +0x20 < 2 and none of
   +0x334 & 0x605, D_8024392C->0x11A, D_8024392C->0x11E, +0x2A0 < 10 holds) and, with the chance +0x3AA, calls
   ai_pick_candidate_maybe; otherwise, when D_80243934->0x1A is 0x21, +0x274 < 0, +0x278 set and D_80243934->0x113 !=
   1, activates the records of ai_candidate_cancel_kind_2000_and_1f80_test and, 1 in 4, clears +0x278, sets +0x274 to
   20..39 and calls ai_pick_candidate_maybe. Returns 1 when it called it. */
s32 ai_cancel_flags_pick_maybe(void)
{
    AiState *p;
    s32 cnt;

    p = (u8 *)D_80243930;
    if (p->unk_3D4 != 0) {
        if (p->unk_020 < 2) {
            s32 f;

            f = 0;
            if ((p->unk_334 & 0x605) || D_8024392C->in_air || D_8024392C->unk_11E
                || p->unk_2A0 < 10) {
                f = 1;
            }
            if (f == 0) {
                goto other;
            }
        }
        {
            s32 (*test)(AiCandidate *);
            s32 i;
            AiCandidate *e;

            e = D_80304F28;
            i = 0;
            cnt = i;
            test = ai_candidate_cancel_flags_unless_move_test;
            for (; i < D_80243930->unk_0AC; i++, e++) {
                if (e->state == 0 && test(e) != 0) {
                    e->state = 1;
                    cnt++;
                }
            }
            D_80243930->unk_0B0 += cnt;
        }
        if (cnt <= 0 || (rand() & 0xFFF) >= D_80243930->unk_3AA) {
            return 0;
        }
        goto found;
    other:
        {
            s32 (*test)(AiCandidate *);
            s32 i;
            AiCandidate *e;

            e = D_80304F28;
            i = 0;
            cnt = i;
            test = ai_candidate_cancel_flags_test;
            for (; i < D_80243930->unk_0AC; i++, e++) {
                if (e->state == 0 && test(e) != 0) {
                    e->state = 1;
                    cnt++;
                }
            }
            D_80243930->unk_0B0 += cnt;
        }
        if (cnt <= 0 || (rand() & 0xFFF) >= D_80243930->unk_3AA) {
            return 0;
        }
        goto found;
    } else {
        Player *q = (u8 *)D_80243934;

        if (q->character == 0x21 && p->unk_274 < 0 && p->unk_278 != 0
            && q->unk_113 != 1) {
            {
                s32 (*test)(AiCandidate *);
                s32 i;
                AiCandidate *e;

                e = D_80304F28;
                i = 0;
                cnt = i;
                test = ai_candidate_cancel_kind_2000_and_1f80_test;
                for (; i < D_80243930->unk_0AC; i++, e++) {
                    if (e->state == 0 && test(e) != 0) {
                        e->state = 1;
                        cnt++;
                    }
                }
                D_80243930->unk_0B0 += cnt;
            }
            if (cnt > 0 && (rand() & 0xFFF) < 0x400) {
                D_80243930->unk_278 = 0;
                {
                    s32 k;
                    s32 t;

                    /* 20 to 39 frames */
                    k = 20;
                    t = k * ((rand() + D_80243928) & 0x7FFF);
                    D_80243928 = D_80243928 * 5 + 3;
                    D_80243930->unk_274 = (t >> 15) + k;
                }
            found:
                ai_pick_candidate_maybe();
                return 1;
            }
        }
    }
    return 0;
}

s32 hit_cond_test(Player *a, s32 arg1, s32 arg2);
s32 rand();
s32 cancel_cond_test(u8 *c, Player *a, Player *b);
s32 ai_set_command(u16 id, Move *move);

/* Follow-up of a planned AI move (D_80243930->0x264, a move record: id at +0, hit level at +2, range +0xB..+0xC,
   move number at +6) while +0x260 is set: checks the range against D_80243934->0xB4, hit_cond_test, a per-move
   condition (the switch) and cancel_cond_test; on failure or with D_80243934->0x2C >= 0x2000 clears +0x260 and
   returns 0. Otherwise looks the move up in the table of D_80243920 for side D_80243934->0x14, and once
   D_80243934->0xB4 reaches +0x268 starts it (ai_set_command), counts it at +0xFC (flag 0x400000) and, for a move
   with a wait at +0x2C, sets the timers (+0x94 from the +0x344 table). */
s32 ai_cancel_pending_step(void)
{
    u8 ***tables;
    Cancel *rec;
    Player *pl;
    s32 ok;

    tables = (u8 ***)D_80243920;
    if (D_80243930->unk_260 <= 0) {
        return 0;
    }
    pl = (Player *)D_80243934;
    rec = D_80243930->unk_264;
    ok = 0;
    if (!(pl->anim_frame < rec->frame_min) && !(rec->frame_max < pl->anim_frame)
        && hit_cond_test(pl, D_8024392C, rec->key_test)) {
        s32 res;

        {
            s32 r;

            r = 1;
            switch (rec->next) {
            case 0xEDC:
                r = 0;
                if (D_80243522[0] == 0 || D_80243934->table != 4) {
                    r = 1;
                }
                break;
            case 0x1252:
                if (D_80243934->table == 4) {
                    r = (rand() & 0x70) != 0;
                }
                break;
            case 0x1235:
            case 0x1243:
                {
                    s16 st = D_80243934->table;

                    if (st == 0 || st == 13) {
                        r = (rand() & 0x70) == 0;
                    }
                }
                break;
            case 0x3B9:
                if (D_80243934->table == 0) {
                    r = (rand() & 0x70) == 0;
                }
                break;
            case 0x1236:
            case 0x1245:
                {
                    s16 st = D_80243934->table;

                    if (st == 0 || st == 13) {
                        res = 0;
                        goto done;
                    }
                }
                break;
            case 0x4C7:
                res = 0;
                goto done;
            }
            res = r;
        }
    done:
        if (res != 0 && cancel_cond_test(rec, pl, (Player *)D_8024392C)) {
            ok = 1;
        }
    }
    if (ok == 0 || D_80243934->opp_angle_diff >= 0x2000) {
        D_80243930->unk_260 = 0;
        return 0;
    }
    {
#ifdef PORT_PS1
        Move *m = (Move *)moves_ps1_dir_get(tables[D_80243934->slot], D_80243930->unk_264->next);
#else
        Move *m = tables[D_80243934->slot][D_80243930->unk_264->next];
#endif

        if (m->active_start != 0) {
            s32 v = m->active_start;

            if (D_80243930->unk_2A0 < v) {
                D_80243930->unk_260 = 0;
                return 0;
            }
        }
    }
    if (D_80243934->anim_frame >= D_80243930->unk_268) {
        {
            Cancel *r2 = D_80243930->unk_264;

#ifdef PORT_PS1
            ai_set_command(r2->type, moves_ps1_get(D_80243934->slot, r2->next));
#else
            ai_set_command(r2->type, ((Move ***)D_80243920)[D_80243934->slot][r2->next]);
#endif
        }
        {
#ifdef PORT_PS1
            Move *m = (Move *)moves_ps1_get(D_80243934->slot, D_80243930->unk_264->next);
#else
            Move *m = ((Move ***)D_80243920)[D_80243934->slot][D_80243930->unk_264->next];
#endif

            if (AS(s32, m->id_flags) & 0x400000) {
                D_80243930->unk_0FC++;
            }
            if (m->active_start != 0) {
                AiState *q;
                s32 off;

                off = ((rand() & 3) + 1) * 2;
                q = (u8 *)D_80243930;
                q->unk_094 = q->unk_344 + FIELD((u8 *)q + off, s16, 0x344);
                q->unk_064 = -1;
                if (q->unk_068 > 0) {
                    q->unk_068 = -1;
                }
                D_80243930->unk_050 = 0;
                D_80243930->unk_04C = 0;
                D_80243930->unk_05C = 0x28;
                D_80243930->unk_06C = -1;
            }
        }
        D_80243930->unk_260 = 0;
    }
    return 1;
}

void ai_init_players_maybe(void *a, void *b);

void ai_init_players_relay_maybe(void *a, void *b)
{
    ai_init_players_maybe(a, b);
}

void ai_pad_update_maybe(void *a, void *b, void *c);

void ai_pad_update_relay_maybe(void *a, void *b, void *c)
{
    ai_pad_update_maybe(a, b, c);
}

s32 ai_candidate_move_id_10f_or_flag_test(AiCandidate *arg0);

void ai_candidate_filter_set(void)
{
    D_80243930->unk_0BC = ai_candidate_move_id_10f_or_flag_test;
}

/* Table of 16 command words indexed by the low 4 bits of a script word. */
extern const u16 ai_cmd_table_ro[] ALIAS("D_8001F684");

/* Decodes the AI script word D_8001F726, as ai_script_start. */
void ai_script_decode_a_maybe(void)
{
    u16 *start;
    u32 word;
    s32 b;
    s16 cmd;

    start = D_8001F726;
    {
        u16 *script = start;

        word = script[0];
        script++;
        if (*script == 0) {
            D_80243930->script = NULL;
        } else {
            D_80243930->script = script;
        }
    }
    b = ((word & 0x100) != 0) << 9;
    cmd = b;
    if (word & 0x200) {
        cmd = b | 0x100;
    }
    if (word & 0x400) {
        cmd |= 0x40;
    }
    if (word & 0x800) {
        cmd |= 0x20;
    }
    D_80243930->input = cmd | ai_cmd_table_ro[word & 0xF];
}

extern const u16 ai_cmd_table_ro[] ALIAS("D_8001F684");

/* Decodes the AI script word D_8001F712, as ai_script_start. */
void ai_script_decode_b_maybe(void)
{
    u16 *start;
    u32 word;
    s32 b;
    s16 cmd;

    start = D_8001F712;
    {
        u16 *script = start;

        word = script[0];
        script++;
        if (*script == 0) {
            D_80243930->script = NULL;
        } else {
            D_80243930->script = script;
        }
    }
    b = ((word & 0x100) != 0) << 9;
    cmd = b;
    if (word & 0x200) {
        cmd = b | 0x100;
    }
    if (word & 0x400) {
        cmd |= 0x40;
    }
    if (word & 0x800) {
        cmd |= 0x20;
    }
    D_80243930->input = cmd | ai_cmd_table_ro[word & 0xF];
}

/* Walks the D_80304F28 table (D_80243930->0xAC records of 12 bytes, an s16 state first) and clears (state -1) every
   live record (state >= 0) that the test accepts; the cleared records that were active (state > 0) are taken off the
   active count at +0xB0, and their number is returned. */
s32 ai_entries_clear_if_maybe(s32 (*test)(AiCandidate *))
{
    s32 i;
    s32 cnt;
    AiCandidate *p;

    p = D_80304F28;
    i = 0;
    cnt = i;
    if (D_80243930->unk_0AC > 0) {
        do {
            if (p->state >= 0 && test(p) != 0) {
                if (p->state > 0) {
                    cnt++;
                }
                p->state = -1;
            }
            i++;
            p++;
        } while (i < D_80243930->unk_0AC);
    }
    D_80243930->unk_0B0 -= cnt;
    return cnt;
}

s32 ai_pick_candidate_maybe();
s32 ai_answer_throw_maybe();
s32 rand();

s32 ai_answer_throw_run_maybe(void)
{
    s32 r;
    s32 v;

    r = 0;
    if (D_80243930->unk_0CC < 0) {
        if (D_80243930->unk_0B4 != 0) {
            if ((rand() & 0xFFF) < D_80243930->unk_37A) {
                v = ai_answer_throw_maybe();
                if (v == -2) {
                    goto one;
                }
                if (v < -1) {
                    if (v == -3) {
                        goto three;
                    }
                    goto store;
                }
                if (v != -1) {
                    goto store;
                }
                goto out;
            }
        }
    }
    goto out;
three:
    if (D_80243930->unk_0B0 > 0) {
        if (ai_pick_candidate_maybe() < 0) {
            goto out;
        }
        goto one;
    }
    goto out;
store:
    if (v != 0x400 && v != 0x800) {
        goto storeonly;
    }
    D_80243930->input = v;
    D_80243930->unk_04C = 0x10;
    D_80243930->unk_050 = 0;
    D_80243930->unk_05C = 0x38;
    goto one;
storeonly:
    D_80243930->input = v;
one:
    r = 1;
out:
    return r;
}

s32 ai_input_timers_apply(void)
{
    if (D_80243930->unk_070 >= 0) {
        D_80243930->input = 0x1000;
    } else if (D_80243930->unk_06C >= 0) {
        D_80243930->input = (s16) (D_80243930->input_prev & 0x3C00);
    } else {
        D_80243930->input = 0;
    }
    return 1;
}

s32 ai_player_move_rec_test(void)
{
    return D_80243934->move_rec != 0;
}

s32 ai_input_hold_buttons_maybe(void)
{
    if ((*D_80243522 != 0) && ((D_8024358E & 1) == D_80243930->player)) {
        D_80243930->input = (s16) (D_80243930->input_prev & 0x3C00);
        return 1;
    }
    return 0;
}

s32 ai_step_parity_cmd400_reset_maybe(void)
{
    D_80243930->unk_05C = 0x28;
    D_80243930->unk_06C = -1;
    D_80243930->unk_050 = 0;
    D_80243930->unk_04C = 0;
    return ((D_80243930->unk_004 & 1) != D_80243930->player) << 0xA;
}

s32 ai_step_parity_cmd800_cycle_reset_maybe(void)
{
    s32 var_a1;

    var_a1 = 0x800;
    if ((D_80243930->unk_004 & 1) == D_80243930->player) {
        var_a1 = 0;
    } else if (!((D_80243930->unk_004 % 20) & 0xFFFF)) {
        var_a1 = 0x400;
    }
    D_80243930->unk_05C = 0x28;
    D_80243930->unk_050 = 0;
    D_80243930->unk_04C = 0;
    D_80243930->unk_06C = -1;
    return var_a1;
}

s32 ai_pick_candidate_maybe();
s32 ai_candidate_cancel_kind_1a_1b_test(AiCandidate *);

/* Activates (state 1) every free record (state 0) of the D_80304F28 table that ai_candidate_cancel_kind_1a_1b_test
   accepts, adds their number to the active count at +0xB0 and calls ai_pick_candidate_maybe when there was one. */
s32 ai_entries_activate_maybe(void)
{
    s32 (*test)(AiCandidate *);
    s32 i;
    s32 cnt;
    AiCandidate *p;

    if (D_80243934->got_hit_move == 0) {
        return 0;
    }
    if (D_80243930->unk_0AC > 0) {
        p = D_80304F28;
        i = 0;
        cnt = i;
        test = ai_candidate_cancel_kind_1a_1b_test;
        for (; i < D_80243930->unk_0AC; i++, p++) {
            if (p->state == 0 && test(p) != 0) {
                p->state = 1;
                cnt++;
            }
        }
        D_80243930->unk_0B0 += cnt;
        if (cnt > 0) {
            ai_pick_candidate_maybe();
            return 1;
        }
    }
    return 0;
}

/* Countdown of the AI state (D_80243930): while +0x26C is set, +0x270 counts down; when it
   reaches -1 the countdown stops and, unless D_80243934->0x2E is set, the AI is reset (+0x50,
   +0x4C cleared, +0x5C = 40, +0x6C = -1) and gets the command 0x1800 (0x800 when +0x338 is
   0x217) at +0x6. Returns 1 while the countdown runs or when a command was given. */
s32 ai_countdown_update_maybe(void)
{
    AiState *p;
    s32 n;
    s32 r;
    s32 cmd;

    p = (u8 *)D_80243930;
    if (p->unk_26C != 0) {
        n = p->unk_270 - 1;
        p->unk_270 = n;
        if (n == -1) {
            if (D_80243934->unk_02E == 0) {
                s32 c;

                p->unk_050 = 0;
                p->unk_04C = 0;
                p->unk_05C = 0x28;
                p->unk_06C = n;
                c = 0x1800;
                if (p->unk_338 == 0x217) {
                    c = 0x800;
                }
                r = c;
            } else {
                r = 0;
            }
            cmd = (u16)r;
            D_80243930->unk_26C = 0;
            if (cmd != 0) {
                D_80243930->input = cmd;
            } else {
                return 0;
            }
        } else if (n < 0) {
            p->unk_26C = 0;
        }
        return 1;
    }
    return 0;
}

s32 ai_opp_move_history_count_maybe(void)
{
    s32 count;
    s32 i;
    u8 *tmp;
    u8 *t2;
    u8 *q;

    count = 0;
    tmp = *(u8 **)((u8 *)D_8024392C + 0xB0);
    if (tmp[0x2C] != 0) {
        t2 = tmp;
        i = count;
        q = (u8 *)D_80243930;
        do {
            if (*(u8 **)(q + 0x2C8) == t2) {
                count++;
            }
            i++;
            q += 4;
        } while (i < 0x14);
    }
    return count;
}

s32 rand();

s32 ai_rand_range(s32 arg0)
{
    s32 temp_lo;

    temp_lo = arg0 * ((rand() + D_80243928) & 0x7FFF);
    D_80243928 = (D_80243928 * 5) + 3;
    return temp_lo >> 0xF;
}

extern const u16 ai_cmd_table_ro[] ALIAS("D_8001F684");

/* Decodes one AI script word: stores the next word's address (NULL when it is 0) at +0xC of the
   AI state, then builds the command at +0x6 from bits 8-11 of the word and the table entry of
   its low 4 bits. */
s32 ai_script_start(u16 *script)
{
    u32 word;
    s32 b;
    s16 cmd;

    word = script[0];
    script++;
    if (*script == 0) {
        D_80243930->script = NULL;
    } else {
        D_80243930->script = script;
    }
    b = ((word & 0x100) != 0) << 9;
    cmd = b;
    if (word & 0x200) {
        cmd = b | 0x100;
    }
    if (word & 0x400) {
        cmd |= 0x40;
    }
    if (word & 0x800) {
        cmd |= 0x20;
    }
    D_80243930->input = cmd | ai_cmd_table_ro[word & 0xF];
    return 0;
}

s32 ai_candidate_cancel_flag_4000_clear_test(AiCandidate *arg0)
{
    return (((u16) arg0->cancel->type >> 0xE) ^ 1) & 1;
}

s32 ai_candidate_move_flag_200_test(AiCandidate *arg0)
{
    return AS(s32, arg0->move->flags) & 0x200;
}

s32 ai_candidate_move_flag_20_test(AiCandidate *arg0)
{
    return AS(s32, arg0->move->flags) & 0x20;
}

s32 ai_candidate_move_id_10f_or_flag_test(AiCandidate *arg0)
{
    s32 temp_a0;
    s32 var_a1;

    temp_a0 = AS(s32, arg0->move->id_flags);
    var_a1 = 0;
    if (((temp_a0 & 0xFFFF) == 0x10F) || (temp_a0 & 0x10000)) {
        var_a1 = 1;
    }
    return var_a1;
}

s32 ai_candidate_move_attr_80000_ground_test(AiCandidate *arg0)
{
    Move *p;
    s32 a0;
    s32 t;
    s32 r;

    p = arg0->move;
    a0 = AS(s32, p->attrs);
    r = 0;
    if (a0 & 0x80000) {
        if (p->air_start == 0) {
            t = a0 & 0x20000;
            r = t == 0;
        }
    }
    return r;
}

s32 ai_move_id_vs_opp_attrs_test_maybe(Move *, s32);

s32 ai_candidate_table_mask_test_maybe(AiCandidate *arg0)
{
    s32 temp_a1;
    s32 var_a1;
    s32 var_s0;
    s32 idx;
    Move *temp_a0;

    temp_a0 = arg0->move;
    var_s0 = 0;
    if (temp_a0->active_start != 0) {
        if (temp_a0->air_start == 0) {
            temp_a1 = AS(s32, temp_a0->id_flags);
            if (!(temp_a1 & 0x400000)) {
                if (!(AS(s32, temp_a0->attrs) & 0x20000)) {
                    var_a1 = temp_a1 & 0xFFFF0000;
                    idx = D_80243930->unk_020;
                    if (!(var_a1 & 0x1C0000)) {
                        var_a1 |= 0xC0000;
                    }
                    if (var_a1 & *(s32 *)(idx * 4 + (u32)ai_cand_table_maybe)) {
                        if (ai_move_id_vs_opp_attrs_test_maybe(temp_a0, 1) != 0) {
                            var_s0 = 1;
                        }
                    }
                }
            }
        }
    }
    return var_s0;
}

s32 ai_move_id_vs_opp_attrs_test_maybe(Move *, s32);

s32 ai_candidate_table_mask_except_412_test_maybe(AiCandidate *arg0)
{
    s32 temp_a1;
    s32 var_a1;
    s32 var_s0;
    s32 idx;
    Move *temp_a0;

    temp_a0 = arg0->move;
    var_s0 = 0;
    if (temp_a0->active_start != 0) {
        if (temp_a0->air_start == 0) {
            temp_a1 = AS(s32, temp_a0->id_flags);
            if ((temp_a1 & 0xFFFF) != 0x412) {
                if (!(temp_a1 & 0x400000)) {
                    if (!(AS(s32, temp_a0->attrs) & 0x20000)) {
                        var_a1 = temp_a1 & 0xFFFF0000;
                        idx = D_80243930->unk_020;
                        if (!(var_a1 & 0x1C0000)) {
                            var_a1 |= 0xC0000;
                        }
                        if (var_a1 & *(s32 *)(idx * 4 + (u32)ai_cand_table_maybe)) {
                            if (ai_move_id_vs_opp_attrs_test_maybe(temp_a0, 1) != 0) {
                                var_s0 = 1;
                            }
                        }
                    }
                }
            }
        }
    }
    return var_s0;
}

s32 ai_candidate_cancel_8001_or_attr_test(AiCandidate *arg0)
{
    Move *p;
    s32 f;

    if (arg0->cancel->type == 0x8001) {
        return 1;
    }
    p = arg0->move;
    f = AS(s32, p->attrs);
    if ((f & 0x80000) && !(AS(s32, p->id_flags) & 0x600000) && !(f & 0x20000)) {
        return 1;
    }
    return 0;
}

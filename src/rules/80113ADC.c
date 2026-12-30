/* Arcade program, 80113ADC to 80117000: voices and sounds of the fighters, body push, hit tests, throws, start of
   the laser beams. */
#include "common.h"

s32 sound_reg_set(s32, u16);
s32 sound_slot_play_reg_s(s32, s32, s32, s32) ALIAS("sound_slot_play_reg");

typedef struct {
    u8 pad[0xA4];
    s16 busy;
} PlayerA4;

s32 voice_play(s32 slot, s32 chara, s16 voice)
{
    s16 *counts;
    u16 kind;
    u16 k;
    s32 n;
    s32 i;
    s32 first;
    s32 vol;

    if (((PlayerA4 *)&players[slot])->busy != 0) {
        return;
    }
    counts = *(s16 **)(chara * 20 + (u32)char_voice_table);
    kind = (u16)voice >> 12;
    if ((u16)(kind - 2) >= 4) {
        return;
    }
    k = kind - 2;
    n = voice & 0xFFF;
    if (counts[k] - 1 < n) {
        return;
    }
    first = 0;
    for (i = 0; i < k; i++) {
        first += counts[i];
    }
    vol = 0x10;
    if (kind == 4 || replay_playing != 0) {
        sound_reg_set(0xC, 1);
    } else {
        sound_reg_set(0xC, 0);
    }
    if (!(slot & 1)) {
        sound_reg_set(2, vol);
        sound_slot_play_reg_s(0x101, 0x15, 0x11, (counts + (n + first))[4]);
    } else {
        sound_reg_set(3, vol);
        sound_slot_play_reg_s(0x102, 0x16, 0x12, (counts + (n + first))[4]);
    }
}

s32 sound_reg_set(s32, u16);
s32 sound_slot_stop_reg_set(s32, s32, s32, u16);
s32 sound_slot_play_reg(s32, s32, s32, u16);

s32 sfx_play(s16 side, s16 voice)
{
    u16 kind;
    s32 n;
    u16 *rec;

    kind = voice >> 12;
    n = voice & 0xFFF;
    if (n == 0) {
        return;
    }
    if (replay_playing != 0) {
        sound_reg_set(0xC, 1);
    } else {
        sound_reg_set(0xC, 0);
    }
    if (kind == 7) {
        if (!(side & 1)) {
            u8 *tbl = D_80194CA8;
            u16 *e = (u16 *)(n * 4 + (u32)tbl);

            sound_reg_set(4, e[1]);
            sound_slot_play_reg(0x105, 0x19, 0x15, e[0]);
        } else {
            u8 *tbl = D_80194CA8;
            u16 *e = (u16 *)(n * 4 + (u32)tbl);

            sound_reg_set(5, e[1]);
            sound_slot_play_reg(0x106, 0x1A, 0x16, e[0]);
        }
    } else if (!(side & 1)) {
        {
            u8 *tbl = D_80194CA8;

            rec = (u16 *)(n * 4 + (u32)tbl);
        }
        sound_reg_set(4, rec[1]);
        if (kind == 0) {
            sound_slot_stop_reg_set(0x103, 0x17, 0x13, rec[0]);
        } else {
            sound_slot_play_reg(0x103, 0x17, 0x13, rec[0]);
        }
    } else {
        {
            u8 *tbl = D_80194CA8;

            rec = (u16 *)(n * 4 + (u32)tbl);
        }
        sound_reg_set(5, rec[1]);
        if (kind == 0) {
            sound_slot_stop_reg_set(0x104, 0x18, 0x14, rec[0]);
        } else {
            sound_slot_play_reg(0x104, 0x18, 0x14, rec[0]);
        }
    }
}

s32 rand();
void sound_801080D0(s32, s32, s16) ALIAS("replay_sound_record");
s32 voice_play(s32 slot, s32 chara, s16 voice);
s32 sfx_play(s16 side, s16 voice);
void fighter_sound_script_reset(Player *p);
s32 replay_sound_record(s32, s32, s16);

void hit_sfx_metal(Player *p, Player *q);
void hit_sfx_mokujin_c(Player *p, Player *q) ALIAS("hit_sfx_mokujin");
void hit_sfx_impact(Player *p);
void fighter_sound_script_start_c(void *, s32, s32) ALIAS("fighter_sound_script_start");
void move_sound_special(Player *p, Player *q, s16 mode);
void voice_script_step(Player *p, Player *q);
s32 ko_voice_pick_maybe(Player *arg0, Player *arg1);
s32 idle_voice_pick_maybe_c(void *arg0, void *arg1) ALIAS("idle_voice_pick_maybe");
void sfx_pick_play_maybe(u8 *arg0);

/* entry of char_voice_table, one per character (20 bytes) */
typedef struct {
    s16 *ko;
    s16 *list4;
    s16 *list8;
    u16 delay;
    s16 soundE;
    s32 unk10;
} VoiceEntry_80113DE8;

void ko_voice_choose(Player *p, Player *q)
{
    s16 i;
    s32 pl;
    s16 pl2;
    s16 opp_pl;
    u16 chr;
    u16 *snd;
    s16 voiced;
    s16 sfxed;
    u16 c;
    u16 t;
    s16 v;
    s16 *list;
    s32 prod;

    snd = (u16 *)p->move->list_u16;
    pl = p->slot;
    opp_pl = AS(u16, q->slot);
    chr = AS(u16, p->voice_id);
    pl2 = AS(u16, p->slot);
    ((s16 *)move_sfx_mute_by_player)[pl] = 0;
    voiced = 0;
    sfxed = 0;
    if (p->ko != 0) {
        {
            u8 *tbl = char_voice_table;

            list = ((VoiceEntry_80113DE8 *)((s16)chr * 20 + (u32)tbl))->ko;
        }
        voiced = 1;
        prod = (rand() & 0xFF) * list[2];
        v = (prod >> 8) | 0x4000;
        sound_801080D0(2, pl, v);
        voice_play(pl, (s16)chr, v);
        {
            s16 copy = voiced;

            p->unk_0A4 = copy;
        }
    }
    if (q->life == 0 && q->got_hit != 0) {
        if (p->move->limbs[0] < 11) {
            sound_801080D0(3, pl, 0x7044);
            sfx_play(pl, 0x7044);
        } else {
            sound_801080D0(3, pl, 0x7048);
            sfx_play(pl, 0x7048);
        }
        sfxed = 1;
    }
    if (snd != NULL) {
        for (i = 0; i < 3; i++, snd++) {
            c = *snd;
            if (c == 0xFFFF) {
                break;
            }
            t = c & 0xFFF;
            switch (c >> 12) {
            case 0:
            case 6:
                break;
            case 2:
                if (p->anim_frame == 1 && p->life != 0 && *(s16 *)((pl2 << 1) + (u32)voice_cooldown_by_player) == 0
                    && voiced == 0 && p->unk_0A4 == 0) {
                    v = c;
                    sound_801080D0(2, pl2, v);
                    voice_play(pl2, (s16)chr, v);
                    *(s16 *)((pl2 << 1) + (u32)voice_cooldown_by_player) = ((VoiceEntry_80113DE8 *)((s16)chr * 20 + (u32)char_voice_table))->delay;
                }
                break;
            case 3:
                if (p->anim_frame == 1 && p->life != 0 && *(s16 *)((pl2 << 1) + (u32)voice_cooldown_by_player) == 0
                    && voiced == 0 && p->unk_0A4 == 0) {
                    v = c;
                    sound_801080D0(2, pl2, v);
                    voice_play(pl2, (s16)chr, v);
                    voiced = 1;
                }
                break;
            case 1:
            case 7:
                if (p->hit_landed != 0 && sfxed == 0) {
                    if (q->hit_guarded != 0) {
                        if (q->voice_id == 16 && ((s32 *)mokujin_down_flags_maybe)[q->slot] != 0) {
                            if (p->move->limbs[0] >= 12) {
                                sound_801080D0(3, opp_pl, 0x707A);
                                sfx_play(opp_pl, 0x707A);
                            } else {
                                sound_801080D0(3, opp_pl, 0x707B);
                                sfx_play(opp_pl, 0x707B);
                            }
                        } else {
                            sound_801080D0(3, opp_pl, 0x704D);
                            sfx_play(opp_pl, 0x704D);
                        }
                    } else {
                        fighter_sound_script_reset(q);
                        if (q->voice_id == 0x12 || q->voice_id == 0x1E
                            || q->voice_id == 0x23) {
                            hit_sfx_metal(p, q);
                        } else if (q->voice_id == 16 && ((s32 *)mokujin_down_flags_maybe)[q->slot] != 0) {
                            hit_sfx_mokujin_c(p, q);
                        } else if (c == 0x7000 || c == 0x7041 || c == 0x7042 || c == 0x7045) {
                            hit_sfx_impact(p);
                        } else {
                            sound_801080D0(3, pl2, (s16)c);
                            sfx_play(pl2, (s16)c);
                        }
                    }
                }
                break;
            case 4:
                sound_801080D0(3, pl2, (s16)c);
                sfx_play(pl2, (s16)c);
                break;
            case 5:
                sound_801080D0(3, pl2, (s16)c);
                sfx_play(pl2, (s16)c);
                break;
            case 8:
                if (t != 0 && p->sound_script_last != t) {
                    fighter_sound_script_start_c(p, t, p->anim_frame - 1);
                }
                break;
            case 9:
                move_sound_special(p, q, t);
                break;
            }
        }
    }
    if (p->hit_this_frame != 0) {
        fighter_sound_script_reset(p);
    }
    if (p->sound_script != -1) {
        voice_script_step(p, q);
    } else {
        s16 *cool;

        if (voiced == 0 && p->unk_0A4 == 0 && p->got_hit != 0) {
            voiced = ko_voice_pick_maybe(p, q);
        }
        cool = (s16 *)voice_cooldown_by_player + pl2;
        if (*cool == 0 && voiced == 0 && p->attack_damage != 0 && p->held == 0
            && p->anim_new != 0) {
            *cool = idle_voice_pick_maybe_c(p, q);
        }
        if (((s16 *)move_sfx_mute_by_player)[pl2] == 0) {
            if (p->anim_frame == p->move->air_start && p->anim_frame != 1) {
                sound_801080D0(3, pl2, 0x1053);
                sfx_play(pl2, 0x1053);
            }
            if (p->jump_landed != 0 && ((s16 *)move_sfx_mute_by_player)[pl2] == 0) {
                sound_801080D0(3, pl2, 0x1054);
                sfx_play(pl2, 0x1054);
            }
            if (p->landed != 0 && ((s16 *)move_sfx_mute_by_player)[pl2] == 0) {
                sound_801080D0(3, pl2, 0x104F);
                sfx_play(pl2, 0x104F);
            }
        }
        if (p->anim_frame == p->move->active_start - 1) {
            sfx_pick_play_maybe((u8 *)p);
        }
    }
    if (((s16 *)voice_cooldown_by_player)[pl2] > 0) {
        ((s16 *)voice_cooldown_by_player)[pl2]--;
    }
}

void sound_801080D0(s32, s32, s16) ALIAS("replay_sound_record");
s32 sound_entry_play(s16 arg0);
s32 voice_play(s32, s32, s16);
s32 sfx_play(s16, s16);
void move_sound_special(Player *p, Player *q, s16 mode);

typedef struct {
    u8 time;
    u8 op;
    u16 arg;
} VoiceEvent;

void voice_script_step(Player *p, Player *q)
{
    VoiceEvent *script;
    VoiceEvent *e;
    s16 t;
    u16 v;
    s32 sound;

#ifdef PORT_PS1
    if (p->sound_script >= 0x400)
        script = (VoiceEvent *)moves_ps1_guest_script(p->sound_script);
    else
#endif
    script = (VoiceEvent *)(((s16 *)D_8001622C)[p->sound_script] * 4 + (u32)seq_8011454C);
    AS(u16, p->sound_script_frame)++;
    for (;;) {
        e = (VoiceEvent *)(p->sound_script_cmd * 4 + (u32)script);
        if (e->time == 0) {
            p->sound_script = -1;
            p->sound_script_last = 0;
            p->sound_script_cmd = 0;
            p->sound_script_frame = 0;
            return;
        }
        t = p->sound_script_frame;
        if (t < e->time) {
            return;
        }
        if (t <= e->time && t == e->time) {
            switch (e->op) {
            case 0:
                sound = (s16)e->arg;
                sound_801080D0(1, 0, sound);
                sound_entry_play(sound);
                break;
            case 1:
                v = e->arg;
                if ((u32)((v >> 12) - 2) < 4) {
                    s32 id = p->slot;
                    s32 chara = p->voice_id;

                    sound_801080D0(2, id, (s16)v);
                    voice_play(id, chara, (s16)v);
                } else {
                    s32 slot = p->slot;

                    sound_801080D0(3, slot, (s16)v);
                    sfx_play(slot, (s16)v);
                }
                break;
            case 2:
                v = e->arg;
                if ((u32)((v >> 12) - 2) < 4) {
                    s32 id = q->slot;
                    s32 chara = q->voice_id;

                    sound_801080D0(2, id, (s16)v);
                    voice_play(id, chara, (s16)v);
                } else {
                    s32 slot = q->slot;

                    sound_801080D0(3, slot, (s16)v);
                    sfx_play(slot, (s16)v);
                }
                break;
            case 3:
                move_sound_special(p, q, e->arg & 0xFFF);
                break;
            }
        }
        AS(u16, p->sound_script_cmd)++;
    }
}

void sound_801080D0(s32, s32, s16) ALIAS("replay_sound_record");
s32 voice_play(s32, s32, s16);
s32 rand();
s32 sfx_play(s16, s16);

/* entry of char_voice_table, one per character (20 bytes) */
typedef struct {
    s16 *unk0;
    s16 *list4;
    s16 *list8;
    s16 unkC;
    s16 soundE;
    s32 unk10;
} VoiceEntry;

void move_sound_special(Player *p, Player *q, s16 mode)
{
    s16 chara;
    s16 id;
    s16 sound;
    s32 idx;

    switch (mode) {
    case 0:
        ((s16 *)move_sfx_mute_by_player)[p->slot] = 1;
        break;
    case 1:
        if (q->sound_script != -1) {
            chara = p->voice_id;
            id = p->slot;
            sound = ((VoiceEntry *)(chara * 20 + (u32)char_voice_table))->soundE;
            sound_801080D0(2, id, sound);
            voice_play(id, chara, sound);
            q->sound_script = -1;
            q->sound_script_last = 0;
            q->sound_script_cmd = 0;
            q->sound_script_frame = 0;
        }
        break;
    case 2:
        ((s16 *)voice_cooldown_by_player)[p->slot] = 1;
        break;
    case 3:
        {
            u8 *tbl = D_80011E14;

            idx = ((rand() & 0xFF) * 3) >> 8;
            sound = *(s16 *)(idx * 2 + (u32)tbl);
        }
        id = q->slot;
        sound_801080D0(3, id, sound);
        sfx_play(id, sound);
        break;
    }
}

s32 replay_sound_record(s32, s32, s16);

void hit_sfx_metal(Player *p, Player *q)
{
    s16 n;

    if (p->attack_damage < 7) {
        n = q->slot;
        replay_sound_record(3, n, 0x705D);
        sfx_play(n, 0x705D);
    } else if (q->attack_damage < 0x10) {
        n = q->slot;
        replay_sound_record(3, n, 0x705D);
        sfx_play(n, 0x705D);
    } else if (*(s32 *)vsync_stamp & 3) {
        n = q->slot;
        replay_sound_record(3, n, 0x7098);
        sfx_play(n, 0x7098);
    } else {
        n = q->slot;
        replay_sound_record(3, n, 0x7099);
        sfx_play(n, 0x7099);
    }
}

void sound_801080D0(s32, s32, s16) ALIAS("replay_sound_record");
s32 rand();
s32 sfx_play(s16, s16);
extern u8 D_8001143C_any[] ALIAS("D_8001143C");

void hit_sfx_impact(Player *p)
{
    s16 life;
    s16 chara;

    if (p->move->limbs[0] >= 0xC) {
        life = p->attack_damage;
        if (life < 0xD) {
            s16 id = p->slot;

            sound_801080D0(3, id, 0x7045);
            sfx_play(id, 0x7045);
        } else if (life < 0x17) {
            s16 id = p->slot;

            sound_801080D0(3, id, 0x7046);
            sfx_play(id, 0x7046);
        } else if (life < 0x21) {
            s16 id = p->slot;

            sound_801080D0(3, id, 0x7047);
            sfx_play(id, 0x7047);
        } else {
            s16 id = p->slot;

            sound_801080D0(3, id, 0x7048);
            sfx_play(id, 0x7048);
        }
    } else if ((chara = p->character) == 5 || chara == 7 || chara == 0xA || chara == 0x12) {
        life = p->attack_damage;
        if (life < 0xD) {
            u8 *tbl = D_80011418;
            s16 id;
            s16 snd;

            snd = *(s16 *)(((((rand() & 0xFF) * 2) >> 8) * 2) + (u32)tbl);
            id = p->slot;
            sound_801080D0(3, id, snd);
            sfx_play(id, snd);
        } else if (life < 0x17) {
            u8 *tbl = D_80011420;
            s16 id;
            s16 snd;

            snd = *(s16 *)(((((rand() & 0xFF) * 1) >> 8) * 2) + (u32)tbl);
            id = p->slot;
            sound_801080D0(3, id, snd);
            sfx_play(id, snd);
        } else if (life < 0x21) {
            s16 id;
            s16 snd;
            s32 i;

            i = ((rand() & 0xFF) * 1) >> 8;
            snd = D_80011424[i];
            id = p->slot;
            sound_801080D0(3, id, snd);
            sfx_play(id, snd);
        } else {
            u8 *tbl = D_80011428;
            s16 id;
            s16 snd;

            snd = *(s16 *)(((((rand() & 0xFF) * 1) >> 8) * 2) + (u32)tbl);
            id = p->slot;
            sound_801080D0(3, id, snd);
            sfx_play(id, snd);
        }
    } else {
        life = p->attack_damage;
        if (life < 0xD) {
            u8 *tbl = D_8001142C;
            s16 id;
            s16 snd;

            snd = *(s16 *)(((((rand() & 0xFF) * 2) >> 8) * 2) + (u32)tbl);
            id = p->slot;
            sound_801080D0(3, id, snd);
            sfx_play(id, snd);
        } else if (life < 0x17) {
            u8 *tbl = D_80011434;
            s16 id;
            s16 snd;

            snd = *(s16 *)(((((rand() & 0xFF) * 1) >> 8) * 2) + (u32)tbl);
            id = p->slot;
            sound_801080D0(3, id, snd);
            sfx_play(id, snd);
        } else if (life < 0x21) {
            u8 *tbl = D_80011438;
            s16 id;
            s16 snd;

            snd = *(s16 *)(((((rand() & 0xFF) * 1) >> 8) * 2) + (u32)tbl);
            id = p->slot;
            sound_801080D0(3, id, snd);
            sfx_play(id, snd);
        } else {
            u8 *tbl = D_8001143C_any;
            s16 id;
            s16 snd;

            snd = *(s16 *)(((((rand() & 0xFF) * 1) >> 8) * 2) + (u32)tbl);
            id = p->slot;
            sound_801080D0(3, id, snd);
            sfx_play(id, snd);
        }
    }
}

s32 replay_sound_record(s32, s32, s16);
s32 sound_entry_play(s16);

void sound_key_play_rec(s16 arg0) {
    replay_sound_record(1, 0, arg0);
    sound_entry_play(arg0);
}

s32 replay_sound_record(s32, s32, s16);
s32 voice_play(s32, s32, s16);

void sound_event_replay(s32 arg0, s32 arg1, s16 arg2) {
    replay_sound_record(2, arg0, arg2);
    voice_play(arg0, arg1, arg2);
}

s32 sfx_play(s16, s16);

void sfx_play_rec(s16 arg0, s16 arg1) {
    replay_sound_record(3, arg0, arg1);
    sfx_play(arg0, arg1);
}

s32 sound_slot_play_reg(s32, s32, s32, u16);
s32 sound_reg_set(s32, u16);

s32 sound_entry_play(s16 arg0)
{
    s32 temp_a0;
    void *temp_s0;

    temp_a0 = arg0 & 0xFFF;
    if (temp_a0 != 0) {
#ifdef PORT_PS1
        if (temp_a0 >= 0x700 && temp_a0 < 0x780) {      /* name of a guest */
            sound_reg_set(1, 0x10);
            sound_slot_play_reg(0x100, 0x14, 0x10, temp_a0);
            return 0;
        }
#endif
        {
            u32 b = (u32)D_80194CA8;

            temp_s0 = (void *)(temp_a0 * 4 + b);
        }
        sound_reg_set(1, FIELD(temp_s0, u16, 2));
        sound_slot_play_reg(0x100, 0x14, 0x10, FIELD(temp_s0, u16, 0));
    }
}

/* Clears the sound script of the fighter: no script (-1), last script, command and frame at 0 */
void fighter_sound_script_reset(Player *p)
{
    p->sound_script = -1;
    p->sound_script_last = 0;
    p->sound_script_cmd = 0;
    p->sound_script_frame = 0;
}

void fighter_sound_script_reset(Player *);

void players_sound_script_reset(void)
{
    s32 i;
    Player *p;

    i = 0;
    p = players;
    do {
        fighter_sound_script_reset(p);
        i++;
        p++;
#ifdef PORT_PS1
    } while (i < 4);                    /* as in players_blend_reset_all() */
#else
    } while (i < 5);
#endif
}

void fighter_sound_script_start(void *arg0, s16 arg1, s16 arg2) {
    FIELD(arg0, s16, 0xCE) = arg1;
    FIELD(arg0, s16, 0xCC) = arg1;
    FIELD(arg0, s16, 0x146) = 0;
    FIELD(arg0, s16, 0x148) = arg2;
}

s32 call_801080D0(s32, s16, s16, s32) ALIAS("replay_sound_record");
s32 rand();
s32 voice_play(s32, s32, s16);

typedef struct {
    s16 *a;
    s16 *b;
    s16 *list;
    s32 c;
    s32 d;
} VoiceSet;

s32 ko_voice_pick_maybe(Player *arg0, Player *arg1)
{
    s16 *list;
    s32 first;
    s32 count;
    s32 prod;
    s32 chara;
    s32 id;
    s32 sound;
    s32 played;

    played = 0;
    if (D_8024358E & 3) {
        list = ((VoiceSet *)(arg0->voice_id * 20 + (u32)char_voice_table))->list;
        if (arg1->attack_damage < 0x14) {
            first = 2;
            count = list[0];
        } else {
            first = list[0] + 2;
            count = list[1];
        }
        if (count != 0) {
            {
                s32 k = rand() & 0xFF;

                prod = k * count;
            }
            chara = arg0->voice_id;
            sound = *(s16 *)((first + (prod >> 8)) * 2 + (u32)list);
            id = arg0->slot;
            call_801080D0(2, id, sound, prod);
            voice_play(id, chara, sound);
            played = 1;
        }
    }
    return played;
}

s32 call_801080D0(s32, s16, s16, s32) ALIAS("replay_sound_record");
s32 rand();
s32 voice_play(s32, s32, s16);

s32 idle_voice_pick_maybe(Player *arg0)
{
    u32 base;
    s32 w;
    s16 *temp_s0;
    s32 temp_s0_2;
    s32 temp_s1;
    s32 temp_s2;
    s32 var_s0;
    s32 temp_lo;
    s32 k;

    var_s0 = 0;
    if (rand() & 1) {
        base = (u32)char_voice_table;
        temp_s0 = *(s16 **)(arg0->voice_id * 20 + base + 4);
        k = rand() & 0xFF;
        w = *temp_s0;
        temp_lo = w * k;
        temp_s1 = arg0->slot;
        temp_s2 = *(s16 *)((temp_lo >> 8) * 2 + (u32)temp_s0 + 2);
        temp_s0_2 = arg0->voice_id;
        call_801080D0(2, temp_s1, temp_s2, temp_lo);
        voice_play(temp_s1, temp_s0_2, temp_s2);
        var_s0 = *(s16 *)(arg0->voice_id * 20 + base + 0xC);
    }
    return var_s0;
}

void replay_sound_record_c(s32, s32, s16) ALIAS("replay_sound_record");
s32 sfx_play(s16, s16);

void sfx_pick_play_maybe(u8 *arg0)
{
    Player *p;
    u16 v;
    s16 sound;
    s16 id;

    p = arg0;
    if ((p->character == 5 || p->character == 7 || p->character == 0xA
         || p->character == 0x12) && p->anim_frame < 9) {
        u8 *tbl = D_800113F8;

        v = *(u16 *)((((u32)rand() >> 5) & 6) + (u32)tbl);
    } else {
        u8 *tbl = D_80011404;

        v = *(u16 *)(((u32)((rand() & 0xFF) * 3) >> 8) * 2 + (u32)tbl);
    }
    sound = v;
    id = p->slot;
    replay_sound_record_c(3, id, sound);
    sfx_play(id, sound);
}

void f_call(void *, s32, s32) ALIAS("fighter_sound_script_start");

void fighter_move_sound_start(Player *a0)
{
    u16 *s2;
    s32 s0;
    u16 v0;
    u32 v1;
    u16 a1;
    s32 k;

    s2 = (u16 *)a0->move->list_u16;
    s0 = 0;
    if (s2 == 0) {
        return;
    }
    k = 0xFFFF;
loop:
    v0 = *s2;
    v1 = v0 & 0xFFFF;
    if (v1 == k) {
        return;
    }
    a1 = v0 & 0xFFF;
    if ((v1 >> 12) == 8) {
        if (a1 != 0) {
            if (a0->sound_script_last != a1) {
                f_call(a0, a1, a0->anim_frame - 1);
            }
        }
    }
    s0 += 1;
    if (s0 < 3) {
        goto loop;
    }
}

void hit_sfx_mokujin(s32 a0, Player *a1)
{
    Player *p;
    u8 *tbl;
    u8 *e;
    u32 q;
    s16 s0;
    s16 s1;

    p = a1;
    tbl = D_8001140C;
    q = ((u32)((rand() & 0xFF) * 5)) >> 8;
    e = (u8 *)((q * 2) + (u32)tbl);
    s0 = p->slot;
    s1 = *(s16 *)e;
    replay_sound_record(3, s0, s1);
    sfx_play(s0, s1);
}

void fighter_voice_play_if_idle(Player *arg0, Player *arg1)
{
    s32 var_s0;
    s32 temp_s1;
    s32 temp_s2;
    s32 t;

    if (arg1->sound_script == -1) {
        t = *(s32 *)vsync_stamp;
        temp_s1 = arg0->slot;
        temp_s2 = arg0->voice_id;
        var_s0 = 0x3001;
        if (t & 1) {
            var_s0 = 0x3000;
        }
        replay_sound_record(2, temp_s1, var_s0);
        voice_play(temp_s1, temp_s2, var_s0);
    }
}

s32 replay_sound_record(s32, s32, s16);
s32 sfx_play(s16, s16);

void fighter_sfx_play_if_idle(Player *arg0, Player *arg1)
{
    s16 temp_s0;
    s16 temp_s1;

    if (arg1->sound_script == -1) {
        temp_s0 = arg0->slot;
        temp_s1 = *(s16 *)(((*(s32 *)vsync_stamp & 0xF) * 2) + D_80195018);
        replay_sound_record(3, temp_s0, temp_s1);
        sfx_play(temp_s0, temp_s1);
    }
}

s32 isqrt_lzcs(s32 n);
s32 vec_atan2(s32, s32);

/* body sphere of a fighter (8 per fighter at +0x2E4) */
typedef struct {
    s32 x;
    s32 y;
    s32 z;
    s16 radius;
    s16 pad;
} BodyPt_80115258;

/* Body push between the fighters a and b: depth = largest overlap of their body spheres; when both moves have an
   active window (+0x2C of the move) and the bodies are close in height (or already overlap), a point 200 in front of
   each fighter is compared: if they are within 500 and face each other, the push is hard and at least 400. The depth
   is shared in proportion of the distance of each fighter to the reference point of its side (push_ref_points_maybe
   / D_802E0600, x y z at +4); +0x3C4 gets the displacement. */
#define APT_80115258(p) ((BodyPt_80115258 *)((u8 *)(p) + 0x2E4))

void fighter_body_push(Player *a, Player *b)
{
    BodyPt_80115258 pts[8];
    s16 depth;
    s32 hard;
    s32 ay;
    s32 by;
    u16 ra;
    BodyPt_80115258 *pa;
    BodyPt_80115258 *pb;
    BodyPt_80115258 *dst;
    s32 k;
    s16 i;
    s16 j;
    u16 r;
    s16 dx;
    s16 dy;
    s16 dz;
    s16 d;
    s32 ddx;
    s32 ddz;
    s32 tx;
    s32 tz;
    s32 ux;
    s32 uz;
    s32 ex;
    s32 ez;
    s32 jj;
    s16 sn;
    s16 cs;
    s32 ii;
    s32 ax;
    s32 az;
    s32 bx;
    s32 bz;
    u16 rb;
    s32 base_a;
    s32 base_b;
    s16 ang_a;
    s16 ang_b;
    s32 t;
    s32 diff;
    s16 ca;
    s16 sa;
    s16 cb;
    s16 sb;
    s32 sum;
    s32 ka;
    s32 kb;
    s32 *ref_a;
    s32 *ref_b;

    depth = 0;
    hard = 0;
    a->push.x = 0;
    a->push.y = 0;
    a->push.z = 0;
    b->push.x = 0;
    b->push.y = 0;
    b->push.z = 0;
    for (k = 0, dst = pts, pb = APT_80115258(b); k < 8; k++, dst++, pb++) {
        *dst = *pb;
    }

    for (i = 0, pa = APT_80115258(a); i < 8; i++, pa++) {
        if (pa->radius != 0) {
            for (j = 0, pb = pts; j < 8; j++, pb++) {
                if (pb->radius != 0) {
                    dy = pb->y - pa->y;
                    dz = pb->z - pa->z;
                    dx = pb->x - pa->x;
                    r = pa->radius + pb->radius;
                    if ((r > (dx < 0 ? -dx : dx)) && (r > (dy < 0 ? -dy : dy)) && (r > (dz < 0 ? -dz : dz))) {
                        d = r - isqrt_lzcs(dx * dx + dy * dy + dz * dz);
                        if (depth < d) {
                            depth = d;
                        }
                    }
                }
            }
        }
    }

    if (a->move->active_start != 0 && b->move->active_start != 0) {
        if (depth > 0
            || (a->cur[1] - b->cur[1] >= 0 ? a->cur[1] - b->cur[1] < 300
                                                                 : b->cur[1] - a->cur[1] < 300)) {
            ddx = b->x - a->x;
            ddz = b->z - a->z;
            jj = 0x400 - a->rot / 16;
            sn = sin_table[jj & 0xFFF];
            cs = sin_table[(jj & 0xFFF) + 0x400];
            tx = a->cur[0] + cs * 200 / 4096;
            tz = a->cur[2] + sn * 200 / 4096;
            ii = 0x400 - b->rot / 16;
            sn = sin_table[ii & 0xFFF];
            cs = sin_table[(ii & 0xFFF) + 0x400];
            ux = b->cur[0] + cs * 200 / 4096;
            uz = b->cur[2] + sn * 200 / 4096;
            ex = ux - tx;
            ez = uz - tz;
            if ((ex >= 0 ? ex < 500 : -ex < 500) && (ez >= 0 ? ez < 500 : -ez < 500) && ddx * ex + ddz * ez < 0) {
                hard = 1;
                if (depth < 400) {
                    depth = 400;
                }
            }
        }
    }

    if (depth > 0) {
        ref_a = (s32 *)push_ref_points_maybe;
        ax = a->cur[0];
        ay = a->cur[1];
        az = a->cur[2];
        bx = b->cur[0];
        bz = b->cur[2];
        by = b->cur[1];
        ra = isqrt_lzcs((s16)(ax - ref_a[1]) * (s16)(ax - ref_a[1]) + (s16)(ay - ref_a[2]) * (s16)(ay - ref_a[2])
                           + (s16)(az - ref_a[3]) * (s16)(az - ref_a[3]));
        ref_b = (s32 *)D_802E0600;
        rb = isqrt_lzcs((s16)(bx - ref_b[1]) * (s16)(bx - ref_b[1]) + (s16)(by - ref_b[2]) * (s16)(by - ref_b[2])
                           + (s16)(bz - ref_b[3]) * (s16)(bz - ref_b[3]));
        base_a = 0x400 - a->rot / 16;
        ang_a = base_a;
        t = vec_atan2(b->cur[0] - a->cur[0], b->cur[2] - a->cur[2]);
        base_a -= (s16)t;
        diff = base_a & 0xFFF;
        diff = diff < 0x800 ? diff : 0x1000 - diff;
        if (diff > 0x400) {
            ang_a += 0x800;
        }
        base_b = 0x400 - b->rot / 16;
        ang_b = base_b;
        base_b -= (s16)(t + 0x800);
        diff = base_b & 0xFFF;
        diff = diff < 0x800 ? diff : 0x1000 - diff;
        if (diff > 0x400) {
            ang_b += 0x800;
        }
        cb = sin_table[(ang_b & 0xFFF) + 0x400];
        sa = sin_table[ang_a & 0xFFF];
        ca = sin_table[(ang_a & 0xFFF) + 0x400];
        sb = sin_table[ang_b & 0xFFF];
        ax += cb * rb / 4096;
        az += sb * rb / 4096;
        bx += ca * ra / 4096;
        bz += sa * ra / 4096;
        if ((ra | rb) == 0) {
            ra = rb = 1;
        }
        sum = ra + rb;
        if (sum == 0) {
            sum = 1;
        }
        ka = depth * ra / sum;
        kb = depth * rb / sum;
        ax -= ca * ka / 4096;
        az -= sa * ka / 4096;
        bx -= cb * kb / 4096;
        bz -= sb * kb / 4096;
        if (hard) {
            a->push.x = ax - a->cur[0];
            a->push.y = ay - a->cur[1];
            a->push.z = az - a->cur[2];
            b->push.x = bx - b->cur[0];
            b->push.y = by - b->cur[1];
            b->push.z = bz - b->cur[2];
        } else {
            a->push.x = (ax - a->cur[0]) / 2;
            a->push.y = (ay - a->cur[1]) / 2;
            a->push.z = (az - a->cur[2]) / 2;
            b->push.x = (bx - b->cur[0]) / 2;
            b->push.y = (by - b->cur[1]) / 2;
            b->push.z = (bz - b->cur[2]) / 2;
        }
    }
}
#undef APT_80115258

void push_ref_points_init_maybe(void) {
    *push_ref_points_maybe = 0x64;
    *D_802E0600 = 0x64;
}

void push_ref_points_set(Player *arg0, Player *arg1)
{
    s32 *p;

    p =(s32 *)push_ref_points_maybe;
    p[1] = arg0->cur[0];
    p[2] = arg0->cur[1];
    p[3] = arg0->cur[2];
    p = (s32 *)D_802E0600;
    p[1] = arg1->cur[0];
    p[2] = arg1->cur[1];
    p[3] = arg1->cur[2];
}

void fighter_body_push(Player *a, Player *b);

void fighter_body_push_pair(void *a, void *b)
{
    fighter_body_push(a, b);
}

#define ABS(x) ((x) >= 0 ? (x) : -(x))

/* attack capsule c (segment p1 -> p0) against the body sphere s */
s32 capsule_sphere_test(Capsule *c, PointA *s)
{
    Capsule clip;
    s32 ret;
    s32 half;
    s32 mid_x;
    s32 mid_z;
    s32 mid_y;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 lo;
    s32 hi;
    s32 t;
    s32 ex;
    s32 wx;
    s32 wz;
    s32 ez;
    s32 len;
    s32 dot;
    s32 dist;

    ret = 0;
    half = ABS(c->p0.x - c->p1.x) / 2;
    mid_x = (c->p0.x + c->p1.x) / 2;
    if (half + s->radius < ABS(s->v.x - mid_x)) {
        return ret;
    }
    half = ABS(c->p0.z - c->p1.z) / 2;
    mid_z = (c->p0.z + c->p1.z) / 2;
    if (half + s->radius < ABS(s->v.z - mid_z)) {
        return ret;
    }
    half = ABS(c->p0.y - c->p1.y) / 2;
    mid_y = (c->p0.y + c->p1.y) / 2;
    if (half + s->radius < ABS(s->v.y - mid_y)) {
        return ret;
    }

    dx = c->p0.x - c->p1.x;
    dy = c->p0.y - c->p1.y;
    dz = c->p0.z - c->p1.z;
    clip.p1.x = c->p1.x;
    clip.p1.z = c->p1.z;
    clip.p0.x = c->p0.x;
    clip.p0.z = c->p0.z;
    if (c->p1.y != c->p0.y) {
        lo = s->v.y - s->radius;
        hi = s->v.y + s->radius;
        if (c->p0.y < c->p1.y) {
            if (hi < c->p1.y) {
                t = ((hi - c->p1.y) << 12) / dy;
                clip.p1.x = c->p1.x + t * dx / 4096;
                clip.p1.z = c->p1.z + t * dz / 4096;
            }
            if (c->p0.y < lo) {
                t = ((lo - c->p1.y) << 12) / dy;
                clip.p0.x = c->p1.x + t * dx / 4096;
                clip.p0.z = c->p1.z + t * dz / 4096;
            }
        } else {
            if (hi < c->p0.y) {
                t = ((hi - c->p1.y) << 12) / dy;
                clip.p0.x = c->p1.x + t * dx / 4096;
                clip.p0.z = c->p1.z + t * dz / 4096;
            }
            if (c->p1.y < lo) {
                t = ((lo - c->p1.y) << 12) / dy;
                clip.p1.x = c->p1.x + t * dx / 4096;
                clip.p1.z = c->p1.z + t * dz / 4096;
            }
        }
    }

    ex = clip.p0.x - clip.p1.x;
    ez = clip.p0.z - clip.p1.z;
    len = ex * ex + ez * ez;
    wx = clip.p1.x - s->v.x;
    wz = clip.p1.z - s->v.z;
    dot = -(ex * wx + ez * wz);
    if (len != 0 && dot >= 0) {
        if (len < dot) {
            goto far;
        }
        {
            s32 px = wx + (s32)((long long)ex * dot / len);
            s32 pz = wz + (s32)((long long)ez * dot / len);

            dist = px * px + pz * pz;
        }
    } else {
        dist = wx * wx + wz * wz;
    }
    goto test;
far:
    dist = (clip.p0.x - s->v.x) * (clip.p0.x - s->v.x) + (clip.p0.z - s->v.z) * (clip.p0.z - s->v.z);
test:
    if (dist <= s->radius_sq) {
        ret = 1;
    }
    return ret;
}

/* old-style definition: hit_detect_capsules_test calls attack_capsules_test() without arguments */
s16 attack_capsules_test(p, q, out_q, out_p)
    Player *p;
    Player *q;
    u8 *out_q;
    u8 *out_p;
{
    s32 hits;
    s32 side;
    s32 bit;
    Player *atk;
    Player *def;
    u8 *out;
    s32 n;
    u8 *c;
    s32 i;
    s32 j;
    u8 *d;
    u8 kind;

    hits = 0;
    def = q;
    out = out_p;
    bit = 1;
    atk = p;
    for (side = hits; side < 2; side++) {
        kind = FIELD(atk->move, u8, 0x28);
#ifdef PORT_PS1
        if ((kind == 0x18 && (atk->character == 0x14 || atk->character == PORT_CHAR_GON)) || kind == 0x19) {
#else
        if ((kind == 0x18 && atk->character == 0x14) || kind == 0x19) {
#endif
            if (atk->slot == 0) {
                n = fx_frame_counter_maybe;
                c = D_80345E90;
            } else {
                n = p1_fx_capsule_count;
                c = D_80346AC0;
            }
        } else {
            n = FIELD(atk, u8, 0x124);
            c = (u8 *)atk + 0x16C;
            if (n >= 5) {
                n = 4;
            }
        }
        for (i = 0; i < n; i++, c += 0x18) {
            if (FIELD(def, s16, 0x12E) != 0) {
                goto next;
            }
            for (d = (u8 *)def + 0x1CC, j = 0; j < 0xE; j++, d += 0x14) {
                if (capsule_sphere_test(c, d) != 0) {
                    FIELD(out, s16, 0x18) = j;
                    FIELD(out, s32, 0x0) = FIELD(c, s32, 0xC);
                    FIELD(out, s32, 0x4) = FIELD(c, s32, 0x10);
                    FIELD(out, s32, 0x8) = FIELD(c, s32, 0x14);
                    FIELD(out, s16, 0x10) = FIELD(c, u16, 0xC) - FIELD(c, u16, 0x0);
                    FIELD(out, s16, 0x12) = FIELD(c, u16, 0x10) - FIELD(c, u16, 0x4);
                    hits |= bit;
                    FIELD(out, s16, 0x14) = FIELD(c, u16, 0x14) - FIELD(c, u16, 0x8);
                    goto next;
                }
            }
        }
    next:
        bit = 2;
        atk = q;
        def = p;
        out = out_q;
    }
    return hits;
}

s16 attack_capsules_test();

s16 hit_detect_capsules_test(Player *p, Player *q, u8 *out_q, u8 *out_p) {
    return attack_capsules_test(p, q, out_q, out_p);
}

s32 throw_start(Player *p, void *q)
{
    s32 ok;
    s32 d;
    s16 st;
    u16 move;
    u8 b;
    s32 r;

    move = AS(u16, p->move_no);
    ok = 1;
    if (AS(s32, p->move_attr) & 0x200) {
        ok = 0;
    }
    if ((u32)(move - 0x128B) < 3) {
        ok = 0;
    }
    if ((s16)move == 0x128E && p->anim_frame >= 0x13) {
        ok = 0;
    }
    if (p->move_no == 0x128F && p->anim_frame >= 0x13) {
        ok = 0;
    }
    if (ok) {
        q = ((Player *)q)->move;
        b = ((Move *)q)->throw_no;
        if (b != 0) {
            r = b;
        } else {
            if (p->hit_attack_vec[1] >= 0x6E) {
                r = 1;
            } else if (p->move_no == 0x1269) {
                r = 0;
            } else {
                st = p->unk_02E;
                if (st == 3) {
                    r = 2;
                } else if (st == 1) {
                    r = 3;
                } else {
                    r = 0;
                }
            }
        }
    } else {
        r = 7;
        if (p->hit_attack_vec[1] < 0x6E) {
            d = p->cur[1];
            if (d < 0) {
                d = -d;
            }
            r = 5;
            if ((s16)d < 0x2E0) {
                r = 6;
            }
        }
    }
    return r;
}

void anim_decode_count3_scaled_pair(void *a0, s16 *q, s32 a2, Player *pl);
s32 sin_800F9790(u32 a) ALIAS("angle_sin");
s32 cos_800F97D8(u32 a) ALIAS("angle_cos");
u32 isqrt(u32 n);

/* record of throws_generic / throws, one per throw number (28 bytes) */
typedef struct {
    u16 victim;
    u16 height;
    s16 speed;
    u16 frames;
    s16 w8;
    u16 wA;
    u16 wC;
    u8 pad[0xE];
} ThrowRec_80116570;

/* same as throw_rec_get_maybe */
static inline ThrowRec_80116570 *throw_rec_80116570(s32 n)
{
    if (n < 8) {
        return (ThrowRec_80116570 *)(n * 28 + (u32)throws_generic);
    }
    return (ThrowRec_80116570 *)(n * 28 + (u32)throws);
}

void reaction_air_arc_setup(void *a, void *b)
{
    Player *p;
    ThrowRec_80116570 *rec;
    u8 *m2;
    s32 frames;
    s32 base;
    s32 h;
    s32 v;
    s32 sp;
    s32 t;
    s32 n;
    s32 k;
    s32 sq;
    s32 d;
    s32 c;
    s16 out[8];

    p = a;
    rec = throw_rec_80116570(p->air_reaction);
    m2 = ((u8 *)p->move_rec);
    n = 1;
    p->move_frame = n;
    frames = m2[0x1B];
    if (frames <= 0) {
        frames = m2[0x18];
    }
    base = -p->cur[1];
    if (rec->height != 0) {
        h = rec->height;
        p->unk_0EE = h;
        h = (s16)h;
        goto h_done;
frames_case:
        k = rec->frames;
        t += n - k;
        n = k;
        goto n_done;
one_case:
        d = n;
        n = 1;
        d--;
        t += d;
        goto n_done;
    } else {
        t = m2[0x1B] - 1;
        if (t < 0) {
            t = m2[0x18];
        }
        anim_decode_count3_scaled_pair(*(void **)m2, out, t, p);
        h = out[1];
        p->unk_0EE = h;
    }
h_done:
    sq = (p->air_hits + 1) * 7 + 10;
    v = AS(s16, p->hit_damage_abs) + sq;
    if (p->air_reaction == 4) {
        v += 10;
    }
    if (v < 0) {
        v = 0;
    }
    if (v > 100) {
        v = 100;
    }
    p->unk_0F0 = v;
    p->unk_0F2 = p->unk_0F0 * sin_800F9790(p->angle_opp + 0x8000) / 0x8000;
    c = p->unk_0F0 * cos_800F97D8(p->angle_opp + 0x8000) / 0x8000;
    {
        s32 a2;
        s32 k2;
        s32 n7;

        k2 = p->delta[1];
        sq = p->hit_attack_vec[1];
        k2 += sq;
        k2 >>= 3;
        n = p->air_hits;
        p->air_speed = c;
        a2 = AS(s16, p->hit_damage_abs) * 4 - k2;
        n7 = n * 7 - 40;
        sp = a2 - n7;
    }
    if (sp < -100) {
        sp = -100;
    }
    if (sp > 100) {
        sp = 100;
    }
    p->vel_y = -sp;
    {
        s32 q;

        q = sp * sp + (h - base) * 12;
        q = q >= 0 ? q : -q;
        t = (s32)(sp + isqrt(q)) / 6;
    }
    if (t <= 0) {
        t = 1;
    }
    n = frames - t + 1;
    if (n <= 0) {
        n = 1;
    }
    if (rec->frames != 0) {
        goto frames_case;
    } else if (!(AS(s32, p->move_attr) & 4) && n != 1) {
        goto one_case;
    } else if (p->air_hits == 0) {
        t += 10;
        n = frames - t + 1;
        if (n <= 0) {
            n = 1;
        }
    } else if (*((s32 *)p->move) == *((s32 *)p->move_rec)) {
        k = p->anim_frame;
        d = k - n;
        if (d < 0) {
            d = -d;
        }
        if (d < 10) {
            k = k - 10;
            if (k <= 0) {
                k = 1;
            }
            t += n - k;
            n = k;
        }
    }
n_done:
    p->move_frame = n;
    if (rec->speed != 0) {
        AS(u16, p->vel_y) = rec->speed;
    }
    if (rec->frames != 0) {
        AS(u16, p->move_frame) = rec->frames;
    }
    p->push_curve = (u16 *)&rec->w8;
    if (rec->w8 != 0) {
        AS(u16, p->push_duration) = rec->w8;
        p->push_curve = &rec->wA;
        AS(u16, p->push_velocity) = rec->wA;
        p->push_curve = &rec->wC;
    } else {
        AS(u16, p->push_duration) = 0;
        AS(u16, p->push_velocity) = 0;
        p->push_curve += 2;
    }
    AS(u16, p->push_frames) = 8;
    p->push_angle = p->angle_opp - 0x8000;
    if (rec->speed == 0) {
        s32 k2;
        s32 s2;
        s32 k3;
        s32 s3;

        k2 = t + 1;
        s2 = (k2 * 6) * k2 >> 1;
        if (sp * k2 - s2 + base < h) {
            sp = (h - base + s2) / k2;
            p->vel_y = -sp;
        }
        k3 = frames - n + 4;
        if (k3 < t) {
            s3 = (k3 * 6) * k3 >> 1;
            sp = (h - base + s3) / k3;
            p->vel_y = -sp;
        }
    }
}

void *throw_rec_get_maybe(s32 arg0)
{
    if (arg0 < 8) {
        return (void *)(arg0 * 0x1C + (s32)throws_generic);
    }
    return (void *)(arg0 * 0x1C + (s32)throws);
}

void reaction_air_arc_setup(void *a, void *b);

void reaction_air_arc_pair_setup(void *a, void *b)
{
    reaction_air_arc_setup(a, b);
}

s32 move_sound_index(Player *p)
{
    s32 found;
    s32 lo;
    s32 hi;
    s32 mid;
    s32 key;
    s32 v;
    u32 t;

    found = 0;
    lo = found;
    hi = -1;
#ifdef PORT_PS1
    if (D_80243298 == 0)
        return 0;
    key = 0;
#else
    key = move_index_by_char[p->table][p->move_no];
#endif
    while (D_80243298 != 0) {
        t = lo * 2 + (u32)D_800F6F90;
        mid = (hi - lo) / 2;
        t += mid * 2;
        v = *(u16 *)t;
        if (key == v) {
            found = lo + mid + 1;
            break;
        }
        if (key < v) {
            hi = lo + mid - 1;
        } else {
            lo = lo + mid + 1;
        }
        if (hi < lo) {
            found = 0;
            break;
        }
    }
    return found;
}

s32 laser_move_no_1448_get(void);
s32 laser_move_no_1449_get(void);
s32 laser_move_no_1292_get(void);
s32 laser_move_no_1294_get(void);
s32 laser_move_no_1252_get(void);
s32 laser_move_no_1253_get(void);
s32 laser_move_no_1254_get(void);
s32 laser_move_no_144c_get(void);
s32 laser_move_no_144b_get(void);
Move *move_ptr_get(Player *p, s16 n);
void laser_start(Player *p);
void sound_slot_play(s32, s32);
void laser_inferno(Player *p);
void laser_sweep(Player *p);
void laser_air_inferno(Player *p);
void laser_blaster(Player *p);

extern const s16 mode_ro ALIAS("D_8024356A");

void laser_select(Player *p, s32 go)
{
    s32 slot;
    Move *m;
    s32 *kind;
    s16 f8;
    s16 r;

    slot = p->slot;
    if (p->character != 0x1D || p->active == 0) {
        return;
    }
    if (p->move->limbs[0] != 0x18 && p->move->limbs[1] != 0x18
        && p->move->limbs[2] != 0x18 && p->move->limbs[3] != 0x18) {
        *(s16 *)((slot << 1) + (u32)&D_80242F58) = 0;
        return;
    }
    switch (*(s16 *)((slot << 1) + (u32)&D_80242F58)) {
    case 0:
        m = p->move;
        if (p->anim_frame >= m->active_start && m->active_end >= p->anim_frame) {
            kind = (s32 *)((slot << 2) + (u32)&D_80242F5C);
            *kind = 0;
            if (mode_ro != 8) {
                if (p->move_no == (s16)laser_move_no_1448_get()) {
                    *kind = 1;
                } else if (p->move_no == (s16)laser_move_no_1449_get()) {
                    *kind = 2;
                } else if (p->move_no == (s16)laser_move_no_1292_get()) {
                    *kind = 3;
                } else if (r = laser_move_no_1294_get(), (f8 = p->move_no) == r) {
                    *kind = 3;
                } else if (f8 == laser_move_no_1252_get() || (f8 = p->move_no) == laser_move_no_1253_get()
                           || (f8 = p->move_no) == laser_move_no_1254_get()
                           || (f8 = p->move_no) == laser_move_no_144c_get()) {
                    *(s32 *)((slot << 2) + (u32)&D_80242F5C) = 4;
                } else if ((f8 = p->move_no) == laser_move_no_144b_get()) {
                    *kind = 5;
                }
            } else {
                if (m == move_ptr_get(p, laser_move_no_1448_get())) {
                    *kind = 1;
                } else if (m == move_ptr_get(p, laser_move_no_1449_get())) {
                    *kind = 2;
                } else if (m == move_ptr_get(p, laser_move_no_1292_get())) {
                    *kind = 3;
                } else if (m == move_ptr_get(p, laser_move_no_1252_get()) || m == move_ptr_get(p, laser_move_no_1253_get())
                           || m == move_ptr_get(p, laser_move_no_1254_get()) || m == move_ptr_get(p, laser_move_no_144c_get())) {
                    *(s32 *)((slot << 2) + (u32)&D_80242F5C) = 4;
                } else if (m == move_ptr_get(p, laser_move_no_144b_get())) {
                    *kind = 5;
                }
            }
            if (*(s32 *)((slot << 2) + (u32)&D_80242F5C) != 0) {
                laser_start(p);
                (*(s16 *)((slot << 1) + (u32)&D_80242F58))++;
                sound_slot_play(0x112F, 0x1B);
            }
        }
        break;
    case 1:
        if (go) {
            switch (*(s32 *)((slot << 2) + (u32)&D_80242F5C)) {
            case 0:
                break;
            case 1:
                laser_inferno(p);
                break;
            case 3:
                laser_sweep(p);
                break;
            case 4:
                laser_air_inferno(p);
                break;
            case 2:
            case 5:
                laser_blaster(p);
                break;
            }
        }
        break;
    }
    if (p->anim_frame < p->move->active_start || p->move->active_end < p->anim_frame) {
        *(s16 *)((slot << 1) + (u32)&D_80242F58) = 0;
    }
}

void laser_start(Player *p)
{
    Player *b;
    s16 slot;
    s32 *e;
    s32 i;
    s32 k;
    u8 *tbl;

    tbl = D_802E0650;
    b = (u8 *)p + 0xA0;
    slot = AS(u16, p->slot);
    p->capsules[0].p1.x = b->bones[0].world.t[0];
    p->capsules[0].p1.y = b->bones[0].world.t[1];
    p->capsules[0].p1.z = b->bones[0].world.t[2];
    p->capsules[0].p0.x = b->bones[0].world.t[0];
    p->capsules[0].p0.y = b->bones[0].world.t[1];
    p->capsules[0].p0.z = b->bones[0].world.t[2];
    k = slot * 3;
    e = (s32 *)(k * 8 + (u32)tbl);
    e[0] = b->bones[0].world.t[0];
    e[1] = b->bones[0].world.t[1];
    e[2] = b->bones[0].world.t[2];
    e[3] = b->bones[0].world.t[0];
    e[4] = b->bones[0].world.t[1];
    e[5] = b->bones[0].world.t[2];
    for (i = 0; i < 3; i++) {
        ((s32 *)D_80195068 + k)[i] = 0;
    }
    *(s16 *)((slot << 1) + (u32)D_80242F6C) = 0;
    *(s16 *)((slot << 1) + (u32)D_80242F70) = 0;
}

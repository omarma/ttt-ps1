/* The rules of the modes: what a mode changes in the fights (rules.c). Included by port.h and port_ps1.h. */
#ifndef RULES_H
#define RULES_H

enum {
    RULES_TEAM,                         /* ARCADE, with or without PAIR PLAY, and the demonstration */
    RULES_ONE,                          /* 1 ON 1 */
    RULES_VS,                           /* VS BATTLE */
    RULES_ONE_VS                        /* 1 ON 1 VS */
};

struct port_rules {
    const unsigned int *code;           /* its piece of code: place and size in the overlay file */
    unsigned char ai;                   /* the computer can play: its code is loaded too */
    unsigned char alone;                /* one fighter a side: the second place of a team is a copy of the first, never
                                         * loaded, shown nor called in */
    unsigned char vs;                   /* two players, handicaps, choice of the stage (versus.c); after the match, the
                                         * wins of each side and the selection again */
    unsigned char records;              /* the scores, the names and the counters of the fighters are kept */
    unsigned char last_round;           /* the last round has an announcement of its own */
};
extern struct port_rules port_rules;    /* those of the game being played */
extern unsigned char port_mode_next;    /* RULES_*: the choice for the next one */
#define port_one port_rules.alone
#define port_vs port_rules.vs

/* At the start of the piece of a mode: what the common code calls in it. */
struct rules_code {
    int (*entrance)(void);              /* before the first round, once per frame, 1 when it is over; 0 = none */
    void (*frame)(void);                /* each frame of a fight that is not frozen */
    int (*win_load)(void *a, void *b, int mode);    /* before the win pose, as entrance: who takes it */
    void (*tag)(int side);              /* the partner comes in */
};
extern struct rules_code rules_code;

void port_rules_set(unsigned int mode); /* game_start() */
void port_rules_load(void);             /* match_load() */

#endif

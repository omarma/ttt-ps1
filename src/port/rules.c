/* The modes: all that one changes in the fights is said here, in the table below and in its piece of code.
 *
 * The code of the fights is common. What only some modes need is not always in memory: rules_slot holds the piece of the
 * mode being played (rules_TEAM or rules_ONE), then the code of the computer (rules_AI). match_load() reads what is not
 * there yet: nothing from one match to the next, the piece of the mode when it changes.
 *
 * To add a mode:
 * - a number in rules.h and a line in the table;
 * - its piece: a head and functions marked RULES_CODE(NAME) in src/port/, or functions of the game with the place @NAME
 *   in overlays.tsv. Several modes can share one. The common code calls a piece through its head only (rules_code): the
 *   build refuses the rest;
 * - its choice in the menu (modes.c).
 * A mode without the computer (ai = 0) can have a piece as large as the whole of rules_slot: the code of the computer is
 * read again when another mode needs it. The linker script (ttt.ld) must then let the piece cover that code. */
#include "port.h"
#include "ps1_asm.h"

#define RULES_CODE(n)   __attribute__((section(".rules." #n)))
#define RULES_HEAD(n)   __attribute__((used, section(".rules." #n ".head")))

extern const u32 rules_TEAM[], rules_ONE[], rules_AI[];     /* ovl_gen.s: place in the overlay file, size */
extern u8 rules_slot_START[], rules_ai_START[];

s32 round_start_step(void);             /* menus/801650D8.c */
s32 round_end_partner_load_step(void *a, void *b, s32 mode);
s32 round_end_alone_step(void *a, void *b, s32 mode);
void port_partner_step(void);           /* characters/80108208.c */
void swap_tag_partner(s32 side);        /* menus/80167CF8.c */

struct port_rules port_rules;
u8 port_mode_next;
static const u32 *rules_in;             /* the piece in memory */
static u8 rules_ai_in;

static const struct port_rules modes[] = {
    [RULES_TEAM] = {.code = rules_TEAM, .ai = 1, .records = 1, .last_round = 1},
    [RULES_ONE]  = {.code = rules_ONE, .ai = 1, .alone = 1},
    [RULES_VS]   = {.code = rules_TEAM, .vs = 1, .last_round = 1},
    [RULES_ONE_VS] = {.code = rules_ONE, .vs = 1, .alone = 1},
};

static const struct rules_code team RULES_HEAD(TEAM) = {
    round_start_step, port_partner_step, round_end_partner_load_step, swap_tag_partner
};

/* 1 ON 1: nobody to prepare nor to call in. */
RULES_CODE(ONE) static void one_frame(void)
{
}

RULES_CODE(ONE) static void one_tag(s32 side)
{
    (void)side;
}

static const struct rules_code one RULES_HEAD(ONE) = {0, one_frame, round_end_alone_step, one_tag};

OVL_ATTRACT void port_rules_set(u32 mode)
{
    port_rules = modes[mode];
}

OVL_MATCH void port_rules_load(void)
{
    const u32 *code = port_rules.code;

    if (code != rules_in) {
        rules_in = code;
        if (code[1] > (u32)(rules_ai_START - rules_slot_START))
            rules_ai_in = 0;
        ovl_read(code, rules_slot_START);
    }
    if (port_rules.ai && !rules_ai_in) {
        rules_ai_in = 1;
        ovl_read(rules_AI, rules_ai_START);
    }
    flush_cache();
}

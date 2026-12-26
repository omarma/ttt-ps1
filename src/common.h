/* Common header of the source files: types and structures, declarations of the variables and functions of the game
   (ttt_types.h, ttt_syms.h), the GTE (gte.h) and the routines of the PS1 port (port_ps1.h).

   PORT_PS1 is defined in the PS1 build: what it leaves out (#else, #ifndef) is the code of the arcade game.

   The bugs of the original are kept. */
#ifndef COMMON_H
#define COMMON_H

/* Another declaration (another type or prototype) of the symbol s, as the game reads or calls it. */
#define ALIAS(s) __asm__(s)
/* A symbol at a fixed address (n = a), defined at top level. */
#define SYM_ABSOLUTE(n, a) __asm__(".globl " #n "\n.set " #n ", " #a)

#ifdef PORT_PS1
#include "port_ps1.h"
#else
#define port_char_idx(c) (c)
#define port_table_base(t) (t)
#define port_key_table(t) (t)
#define port_cancel_call(c) ((Cancel *)cancels_shared + (c)->next)
#endif

#include "include_asm.h"
#include "ttt_types.h"
#include "ttt_syms.h"
#include "gte.h"
#include "no_stage.h"
#endif

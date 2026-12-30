#ifndef UI_KEEP_H
#define UI_KEEP_H

/* Pieces of the interface kept from one frame to the next (port/ui_keep.c); key: 6 words. */
enum { PORT_UI_BAR, PORT_UI_MARKS = 4, PORT_UI_TIMER, PORT_UI_TEXT, PORT_UI_PIECES };
#define PORT_UI_KEPT    3184            /* bytes they take in the buffer */
int port_ui_keep(unsigned int n, unsigned int slot, const unsigned int *key);
void port_ui_kept(void);
void port_ui_link(void);
void port_ui_forget(void);
int port_ui_round(void);

#endif

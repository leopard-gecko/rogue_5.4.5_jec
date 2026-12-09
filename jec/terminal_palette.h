/*
 * JEC semantic palette -> curses adapter (migration stage 5).
 * Color choices belong to jec/palette.c; this file only manages curses
 * pairs and attributes. No earlier color-rendering implementations character or color-index tables.
 */
#ifndef JEC_TERMINAL_PALETTE_H
#define JEC_TERMINAL_PALETTE_H

#include <curses.h>
#include "jec/render.h"

/* Neutral text pair (also used for old saved-screen compatibility). */
#define JEC_TERMINAL_PAIR_TEXT 7

/* Call after start_color() and the neutral text pair initialization. */
void jec_terminal_palette_init(void);
/* Whether semantic drawing is available (without allocating a color pair). */
int jec_terminal_palette_ready(void);

/* Return 1 and assign a curses attribute when a semantic 256-color pair is
 * available. Return 0 without changing *attrs for monochrome / unsupported
 * terminals. Rendering in monochrome remains available as a fallback. */
int jec_terminal_palette_attr(struct jec_visual visual, int color_enabled,
                              chtype *attrs);

#endif /* JEC_TERMINAL_PALETTE_H */

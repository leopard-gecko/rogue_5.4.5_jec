/*
 * JEC semantic palette interface (curses-independent RGB values).
 * These definitions intentionally do not use earlier color-rendering implementations's character-indexed
 * lookup tables or its foreground/attribute arrays.
 * See LICENSE.TXT for copyright and licensing information.
 */
#ifndef JEC_PALETTE_H
#define JEC_PALETTE_H

#include "jec/render.h"

struct jec_rgb {
    unsigned char red;
    unsigned char green;
    unsigned char blue;
};

struct jec_palette_style {
    struct jec_rgb foreground;
    struct jec_rgb background;
    unsigned int flags; /* JEC_VIS_REVERSE | JEC_VIS_BLINK */
    int use_color;      /* false: preserve flags, don't set fg/bg */
};

/* Deterministic side-effect-free palette resolver. A separate adapter maps
 * these RGB intentions onto curses colors on supported terminals. */
struct jec_palette_style
jec_palette_resolve(struct jec_visual visual, int color_enabled);

#endif /* JEC_PALETTE_H */

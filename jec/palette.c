/*
 * Independently expressed JEC visual-role RGB palette.
 * Visible JEC colors are preserved by defining them as RGB intentions,
 * not by using a earlier color-rendering implementations character-to-pair or indexed-attribute table.
 * See LICENSE.TXT for copyright and licensing information.
 */
#include "jec/palette.h"

#define RGB(r,g,b) { r, g, b }

/* The monster roles carry only the species ALREADY DISPLAYED to the player.
 * A disguise is an item role; a hallucination takes the visible glyph role.
 * These RGB accents express the established JEC appearance, independently
 * of the former terminal pair numbering. */
static const struct jec_rgb jec_species_ink[26] = {
    RGB(0,255,255), RGB(175,175,135), RGB(255,215,175),
    RGB(0,255,0), RGB(175,95,0), RGB(95,175,0),
    RGB(208,208,208), RGB(135,175,135), RGB(255,255,255),
    RGB(135,215,0), RGB(215,95,0), RGB(0,255,175),
    RGB(255,95,255), RGB(135,255,255), RGB(175,215,255),
    RGB(0,0,215), RGB(215,215,255), RGB(255,175,0),
    RGB(0,175,0), RGB(175,95,95), RGB(138,138,138),
    RGB(0,135,255), RGB(95,95,95), RGB(215,0,0),
    RGB(135,215,255), RGB(135,95,255)
};

struct jec_palette_style
jec_palette_resolve(struct jec_visual visual, int color_enabled)
{
    const struct jec_rgb black = RGB(0,0,0);
    const struct jec_rgb navy = RGB(0,0,64);
    const struct jec_rgb ink = RGB(192,192,192);
    const struct jec_rgb parchment = RGB(215,175,135);
    struct jec_palette_style style;

    style.foreground = ink;
    style.background = black;
    style.flags = visual.flags & (JEC_VIS_REVERSE | JEC_VIS_BLINK);
    style.use_color = color_enabled != 0;
    if (!style.use_color)
        return style;

    switch (visual.kind) {
    case JEC_VIS_PLAYER:
        style.foreground = (struct jec_rgb)RGB(228,228,228);
        style.background = navy;
        break;
    case JEC_VIS_MONSTER:
        style.foreground = jec_species_ink[visual.subtype % 26];
        style.background = navy;
        break;
    case JEC_VIS_ITEM:
        style.foreground = parchment;
        style.background = navy;
        break;
    case JEC_VIS_TERRAIN:
        switch (visual.subtype) {
        case JEC_TERRAIN_FLOOR:
            style.foreground = (struct jec_rgb)RGB(168,168,168);
            style.background = navy;
            break;
        case JEC_TERRAIN_WALL:
            style.foreground = (struct jec_rgb)RGB(175,175,175);
            break;
        case JEC_TERRAIN_PASSAGE:
            style.foreground = (struct jec_rgb)RGB(108,108,108);
            break;
        case JEC_TERRAIN_DOOR:
            style.foreground = (struct jec_rgb)RGB(215,135,95);
            break;
        case JEC_TERRAIN_STAIRS:
            style.foreground = (struct jec_rgb)RGB(168,168,168);
            style.background = navy;
            break;
        case JEC_TERRAIN_TRAP:
            style.foreground = (struct jec_rgb)RGB(215,0,95);
            style.background = navy;
            break;
        case JEC_TERRAIN_EMPTY:
        default:
            break;
        }
        break;
    case JEC_VIS_EFFECT:
        style.background = navy;
        switch (visual.subtype) {
        case JEC_EFFECT_RAY_RED:
            style.foreground = (struct jec_rgb)RGB(255,135,135);
            break;
        case JEC_EFFECT_RAY_CYAN:
            style.foreground = (struct jec_rgb)RGB(135,215,255);
            break;
        case JEC_EFFECT_RAY_YELLOW:
            style.foreground = (struct jec_rgb)RGB(255,215,135);
            break;
        default:
            style.foreground = (struct jec_rgb)RGB(135,215,255);
            break;
        }
        break;
    case JEC_VIS_SPECIAL:
        switch (visual.subtype) {
        case JEC_SPECIAL_TOMBSTONE:
            style.foreground = (struct jec_rgb)RGB(95,95,95);
            break;
        case JEC_SPECIAL_VICTORY:
            style.foreground = (struct jec_rgb)RGB(135,215,135);
            break;
        case JEC_SPECIAL_VICTORY_ACCENT:
            style.foreground = (struct jec_rgb)RGB(255,215,95);
            break;
        case JEC_SPECIAL_GRAVE_STAR:
            style.foreground = (struct jec_rgb)RGB(128,128,0);
            break;
        case JEC_SPECIAL_GRAVE_GROUND:
            style.foreground = (struct jec_rgb)RGB(0,128,0);
            break;
        default:
            break;
        }
        break;
    case JEC_VIS_TEXT:
    default:
        break;
    }
    return style;
}

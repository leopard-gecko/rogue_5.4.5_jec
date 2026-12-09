/*
 * JEC semantic dungeon display (stage 1: not connected to curses).
 *
 * This interface describes what the player is shown, not the underlying
 * identity of an undiscovered object or disguised monster.  Only the
 * dungeon map is cached; the message line and status line stay owned by
 * Rogue's existing display code.
 *
 * This is an independent JEC interface; it uses no earlier color-rendering implementations color tables.
 * See LICENSE.TXT for the project's copyright and license conditions.
 */
#ifndef JEC_RENDER_H
#define JEC_RENDER_H

#include <stdint.h>

/* Screen coordinates: message row 0; map rows 1..22; status row 23. */
#define JEC_RENDER_MAP_TOP 1
#define JEC_RENDER_MAP_BOTTOM 22
#define JEC_RENDER_MAP_COLS 80
#define JEC_RENDER_MAP_ROWS (JEC_RENDER_MAP_BOTTOM - JEC_RENDER_MAP_TOP + 1)

/* Logical display category, deliberately independent of glyph/code point. */
enum jec_visual_kind {
    JEC_VIS_TEXT = 0,
    JEC_VIS_PLAYER,
    JEC_VIS_MONSTER,
    JEC_VIS_ITEM,
    JEC_VIS_TERRAIN,
    JEC_VIS_EFFECT,
    JEC_VIS_SPECIAL
};

/* For JEC_VIS_MONSTER, subtype will be a visible monster-kind index 0..25.
 * Do not populate it from a hidden monster's identity while it is disguised
 * or while the player is hallucinating. */
enum jec_item_kind {
    JEC_ITEM_OTHER = 0,
    JEC_ITEM_FOOD,
    JEC_ITEM_POTION,
    JEC_ITEM_SCROLL,
    JEC_ITEM_WEAPON,
    JEC_ITEM_ARMOR,
    JEC_ITEM_RING,
    JEC_ITEM_WAND,
    JEC_ITEM_GOLD,
    JEC_ITEM_AMULET
};

enum jec_terrain_kind {
    JEC_TERRAIN_EMPTY = 0,
    JEC_TERRAIN_FLOOR,
    JEC_TERRAIN_PASSAGE,
    JEC_TERRAIN_WALL,
    JEC_TERRAIN_DOOR,
    JEC_TERRAIN_STAIRS,
    JEC_TERRAIN_TRAP
};

enum jec_effect_kind {
    JEC_EFFECT_OTHER = 0,
    JEC_EFFECT_PROJECTILE,
    JEC_EFFECT_RAY_RED,
    JEC_EFFECT_RAY_CYAN,
    JEC_EFFECT_RAY_YELLOW
};

enum jec_special_kind {
    JEC_SPECIAL_OTHER = 0,
    JEC_SPECIAL_TOMBSTONE,
    JEC_SPECIAL_VICTORY,
    JEC_SPECIAL_VICTORY_ACCENT,
    JEC_SPECIAL_GRAVE_STAR,
    JEC_SPECIAL_GRAVE_GROUND
};

enum jec_visual_flag {
    JEC_VIS_REVERSE = 1u << 0,
    JEC_VIS_BLINK   = 1u << 1,
    /* An already visible hallucination glyph; never a real item identity. */
    JEC_VIS_ILLUSION = 1u << 2
};

struct jec_visual {
    enum jec_visual_kind kind;
    unsigned int subtype;
    unsigned int flags;
};

/* The dungeon itself is ASCII.  A Unicode code point is used instead of
 * curses' platform-dependent chtype; no terminal attributes go in glyph.
 * Reserved rows and wide Unicode message text are never stored here. */
struct jec_render_cell {
    uint32_t glyph;
    struct jec_visual visual;
    unsigned char valid;
};

struct jec_render_map {
    struct jec_render_cell
        cells[JEC_RENDER_MAP_ROWS][JEC_RENDER_MAP_COLS];
};

/* Pure in-memory operations: no curses calls, random numbers, or IO.
 * The map is private to a future rendering layer and is not serialized. */
void jec_render_clear(struct jec_render_map *map);
int jec_render_put(struct jec_render_map *map, int screen_y, int screen_x,
                   uint32_t glyph, struct jec_visual visual);
int jec_render_get(const struct jec_render_map *map, int screen_y,
                   int screen_x, struct jec_render_cell *cell);
int jec_render_remove(struct jec_render_map *map, int screen_y, int screen_x);

#endif /* JEC_RENDER_H */

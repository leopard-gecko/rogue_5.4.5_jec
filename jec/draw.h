/*
 * JEC semantic dungeon drawing bridge (independent render layer).
 *
 * Call sites pass only an already-visible glyph.  This bridge records its
 * displayed meaning, then draws with the new semantic palette on terminals
 * that support it, retaining neutral curses output otherwise.
 * No hidden monster or item identity is examined here.
 *
 * See LICENSE.TXT for copyright and licensing information.
 */
#ifndef JEC_DRAW_H
#define JEC_DRAW_H

#include <curses.h>
#include "jec/render.h"

/* Pure classification of a visible dungeon glyph.  No random numbers, IO,
 * color tables or access to gameplay state.  Temporary compatibility helper:
 * callers can eventually pass a more precise jec_visual directly. */
struct jec_visual jec_draw_visible_kind(chtype glyph);

/* Paint and then record a semantic dungeon cell. Only 1..22 x 0..79
 * receive semantic colors; text/status lines preserve their current path. */
int jec_draw_typed_here(chtype glyph, struct jec_visual visual);
int jec_draw_typed_at(int y, int x, chtype glyph,
                      struct jec_visual visual);
/* Call sites with an unambiguous role should use these typed paths.
 * The actual glyph still comes from Rogue and is forwarded unchanged. */
int jec_draw_player_at(int y, int x, chtype glyph);
int jec_draw_terrain_at(int y, int x, chtype glyph,
                        enum jec_terrain_kind kind);
int jec_draw_terrain_here(chtype glyph, enum jec_terrain_kind kind);

int jec_draw_visible_here(chtype glyph);
int jec_draw_visible_at(int y, int x, chtype glyph);

/* Displayed detection highlight: preserve the legacy standout/standend
 * sequence and cache the visible glyph with a reverse-video marker. */
int jec_draw_detected_here(chtype glyph);
int jec_draw_detected_illusion_here(chtype glyph);

/* An illusion is classified only from the displayed character.  It must
 * never carry the actual monster/item identity into the display cache. */
int jec_draw_illusion_here(chtype glyph);
int jec_draw_illusion_at(int y, int x, chtype glyph);

/* Temporary effects are overlays, not persistent dungeon cells.  Capture the
 * previous CURSES cell as well as the semantic-cache entry, draw an effect,
 * then restore both.  Capture only ONCE per cell for bouncing beams. */
struct jec_draw_overlay {
    int y, x;
    chtype underlying;
    struct jec_render_cell cached;
    unsigned char valid;
    unsigned char cached_valid;
};
int jec_draw_overlay_begin(struct jec_draw_overlay *snapshot, int y, int x);
int jec_draw_effect_at(int y, int x, chtype glyph,
                       enum jec_effect_kind kind);
int jec_draw_overlay_restore(const struct jec_draw_overlay *snapshot);

/* The curses screen is the authoritative source for what is visible.
 * Stage 4 synchronizes semantic metadata with its actual glyphs and standout
 * attributes before repainting.  This avoids revealing unseen terrain and
 * keeps old save files (which do not serialize semantic metadata) working.
 * The cache is never serialized and must not be used to generate game data. */
void jec_draw_reset(void);
int jec_draw_cached(int y, int x, struct jec_render_cell *cell);

/* Snapshot the visible map BEFORE a background/color-mode change, then
 * repaint with the current semantic palette AFTER that change. Only rows 1..22 and columns 0..79 are
 * touched; Unicode messages and the status line remain under Rogue control.
 * Opaque per-cell curses attributes exist only in this temporary snapshot,
 * never in the pure semantic map or the serialized save format. */
struct jec_draw_repaint_snapshot {
    chtype display[JEC_RENDER_MAP_ROWS][JEC_RENDER_MAP_COLS];
    struct jec_render_cell scene[JEC_RENDER_MAP_ROWS][JEC_RENDER_MAP_COLS];
};
void jec_draw_repaint_capture(struct jec_draw_repaint_snapshot *snapshot);
void jec_draw_repaint_apply(const struct jec_draw_repaint_snapshot *snapshot);

/* Build the non-serialized semantic cache from a restored curses screen,
 * including older saves which contain no JEC semantic information. */
void jec_draw_import_visible_screen(void);

#endif /* JEC_DRAW_H */

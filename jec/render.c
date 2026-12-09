/*
 * JEC independent semantic dungeon display, in-memory foundation.
 * No curses interaction is performed here in stage 1.
 * See LICENSE.TXT for copyright and licensing information.
 */
#include "jec/render.h"
#include <string.h>

static int
jec_render_position_ok(int y, int x)
{
    return y >= JEC_RENDER_MAP_TOP && y <= JEC_RENDER_MAP_BOTTOM
        && x >= 0 && x < JEC_RENDER_MAP_COLS;
}

void
jec_render_clear(struct jec_render_map *map)
{
    if (map != NULL)
        memset(map, 0, sizeof *map);
}

int
jec_render_put(struct jec_render_map *map, int screen_y, int screen_x,
               uint32_t glyph, struct jec_visual visual)
{
    struct jec_render_cell *cell;

    if (map == NULL || !jec_render_position_ok(screen_y, screen_x))
        return 0;
    cell = &map->cells[screen_y - JEC_RENDER_MAP_TOP][screen_x];
    cell->glyph = glyph;
    cell->visual = visual;
    cell->valid = 1;
    return 1;
}

int
jec_render_get(const struct jec_render_map *map, int screen_y,
               int screen_x, struct jec_render_cell *cell)
{
    if (map == NULL || cell == NULL ||
        !jec_render_position_ok(screen_y, screen_x))
        return 0;
    *cell = map->cells[screen_y - JEC_RENDER_MAP_TOP][screen_x];
    return cell->valid != 0;
}

int
jec_render_remove(struct jec_render_map *map, int screen_y, int screen_x)
{
    struct jec_render_cell *cell;

    if (map == NULL || !jec_render_position_ok(screen_y, screen_x))
        return 0;
    cell = &map->cells[screen_y - JEC_RENDER_MAP_TOP][screen_x];
    memset(cell, 0, sizeof *cell);
    return 1;
}

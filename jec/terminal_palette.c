/*
 * Terminal-specific adapter for the JEC semantic RGB palette.
 * This owns only the mapping of independent RGB colors to curses pairs;
 * it never examines Rogue's hidden game state, symbols or legacy tables.
 * See LICENSE.TXT for copyright and licensing information.
 */
#include <curses.h>
#include "jec/palette.h"
#include "jec/terminal_palette.h"
#ifdef _WIN32
#include "windows/rogue_windows_console.h"
#endif

/* Semantic pair IDs start at 52 in 256-color mode because old save files
 * may contain those values.  On smaller terminals, use 8+ to leave pair 7
 * for neutral text.  All IDs are initialized in a deterministic order. */
#define JEC_SEMANTIC_PAIR_FIRST_256 52
#define JEC_SEMANTIC_PAIR_FIRST_BASIC 8
#define JEC_SEMANTIC_PAIR_CACHE 64

struct jec_terminal_pair {
    short foreground, background, number;
};
static struct jec_terminal_pair jec_pairs[JEC_SEMANTIC_PAIR_CACHE];
static unsigned int jec_pair_count;
static int jec_palette_available;
static int jec_pair_first;

/* Standard xterm 256-color RGB cube and grayscale, defined mathematically
 * instead of importing color indices from an existing Rogue color table. */
static void
jec_xterm_rgb(int index, int *r, int *g, int *b)
{
    static const int levels[] = { 0, 95, 135, 175, 215, 255 };
    if (index < 232) {
        int cube = index - 16;
        *r = levels[cube / 36];
        *g = levels[(cube / 6) % 6];
        *b = levels[cube % 6];
    } else {
        *r = *g = *b = 8 + (index - 232) * 10;
    }
}

/* Platform-neutral ANSI reference colors (not a Rogue palette). */
static short
jec_nearest_basic(struct jec_rgb rgb)
{
    static const unsigned char basic[16][3] = {
        {0,0,0}, {128,0,0}, {0,128,0}, {128,128,0},
        {0,0,128}, {128,0,128}, {0,128,128}, {192,192,192},
        {128,128,128}, {255,0,0}, {0,255,0}, {255,255,0},
        {0,0,255}, {255,0,255}, {0,255,255}, {255,255,255}
    };
    int i, best = 7, distance = 0x7fffffff;
    int limit = COLORS >= 16 ? 16 : 8;
    for (i = 0; i < limit; ++i) {
        int dr = (int)rgb.red - basic[i][0];
        int dg = (int)rgb.green - basic[i][1];
        int db = (int)rgb.blue - basic[i][2];
        int d = dr * dr + dg * dg + db * db;
        if (d < distance) {
            distance = d;
            best = i;
        }
    }
    return (short)best;
}

/* Keep RGB intent independent of curses indexes. The navy floor background
 * maps to xterm 17 (which JEC already redefines as #000040 if supported). */
static short
jec_nearest_xterm(struct jec_rgb rgb)
{
    int best = 16, best_distance = 0x7fffffff, i;
    for (i = 16; i < 256; ++i) {
        int r, g, b, dr, dg, db, distance;
        jec_xterm_rgb(i, &r, &g, &b);
        dr = (int)rgb.red - r;
        dg = (int)rgb.green - g;
        db = (int)rgb.blue - b;
        distance = dr * dr + dg * dg + db * db;
        if (distance < best_distance) {
            best_distance = distance;
            best = i;
        }
    }
    return (short)best;
}

/* Declared below: used by deterministic initialization. */
int jec_terminal_palette_attr(struct jec_visual visual, int color_enabled,
                              chtype *attrs);

void
jec_terminal_palette_init(void)
{
    struct jec_visual visual;
    chtype ignored;
    unsigned int i;

    jec_pair_count = 0;
    /* The color pair identifiers are serialized as part of curses WINDOW
     * cells in Rogue save files. Allocate ALL known display roles in a fixed
     * order on each game launch, before any save can be restored. Never
     * allocate roles in first-seen gameplay order: it would change pair IDs
     * between processes and break saved-screen colors. */
    jec_pair_first = COLORS >= 256 ? JEC_SEMANTIC_PAIR_FIRST_256 :
                                    JEC_SEMANTIC_PAIR_FIRST_BASIC;
    jec_palette_available = has_colors() && COLORS >= 8 &&
        COLOR_PAIRS > jec_pair_first + 1;
    if (!jec_palette_available)
        return;

    visual.flags = 0;
    visual.subtype = 0;
    visual.kind = JEC_VIS_TEXT;
    if (!jec_terminal_palette_attr(visual, 1, &ignored))
        goto unavailable;
    visual.kind = JEC_VIS_PLAYER;
    if (!jec_terminal_palette_attr(visual, 1, &ignored))
        goto unavailable;
    visual.kind = JEC_VIS_MONSTER;
    for (i = 0; i < 26; ++i) {
        visual.subtype = i;
        if (!jec_terminal_palette_attr(visual, 1, &ignored))
            goto unavailable;
    }
    visual.kind = JEC_VIS_ITEM;
    for (i = JEC_ITEM_OTHER; i <= JEC_ITEM_AMULET; ++i) {
        visual.subtype = i;
        if (!jec_terminal_palette_attr(visual, 1, &ignored))
            goto unavailable;
    }
    visual.kind = JEC_VIS_TERRAIN;
    for (i = JEC_TERRAIN_EMPTY; i <= JEC_TERRAIN_TRAP; ++i) {
        visual.subtype = i;
        if (!jec_terminal_palette_attr(visual, 1, &ignored))
            goto unavailable;
    }
    visual.kind = JEC_VIS_EFFECT;
    for (i = JEC_EFFECT_OTHER; i <= JEC_EFFECT_RAY_YELLOW; ++i) {
        visual.subtype = i;
        if (!jec_terminal_palette_attr(visual, 1, &ignored))
            goto unavailable;
    }
    visual.kind = JEC_VIS_SPECIAL;
    for (i = JEC_SPECIAL_OTHER; i <= JEC_SPECIAL_GRAVE_GROUND; ++i) {
        visual.subtype = i;
        if (!jec_terminal_palette_attr(visual, 1, &ignored))
            goto unavailable;
    }
    return;

unavailable:
    /* Partial or unsupported terminals stay entirely on the legacy path. */
    jec_palette_available = 0;
    jec_pair_count = 0;
}

int
jec_terminal_palette_ready(void)
{
    return jec_palette_available;
}

int
jec_terminal_palette_attr(struct jec_visual visual, int color_enabled,
                          chtype *attrs)
{
    struct jec_palette_style style;
    short foreground, background, pair = 0;
    unsigned int i;
    chtype value;

    if (attrs == NULL || !color_enabled || !jec_palette_available)
        return 0;
    style = jec_palette_resolve(visual, color_enabled);
    if (!style.use_color)
        return 0;
    if (COLORS >= 256) {
        foreground = jec_nearest_xterm(style.foreground);
        background = jec_nearest_xterm(style.background);
    } else {
        foreground = jec_nearest_basic(style.foreground);
        /* Dark navy cannot be represented faithfully in basic 8/16-color
         * mode. Use black rather than an inappropriately bright blue. */
        background = COLOR_BLACK;
    }

    for (i = 0; i < jec_pair_count; ++i)
        if (jec_pairs[i].foreground == foreground &&
            jec_pairs[i].background == background) {
            pair = jec_pairs[i].number;
            break;
        }

    if (pair == 0) {
        if (jec_pair_count >= JEC_SEMANTIC_PAIR_CACHE ||
            jec_pair_first + (int)jec_pair_count >= COLOR_PAIRS)
            return 0;
        pair = (short)(jec_pair_first + jec_pair_count);
#ifdef _WIN32
        /* PDCursesMod uses platform-specific color constants. */
        if (init_pair(pair, jrogue_windows_palette_color(foreground),
                      jrogue_windows_palette_color(background)) == ERR)
            return 0;
#else
        if (init_pair(pair, foreground, background) == ERR)
            return 0;
#endif
        jec_pairs[jec_pair_count].foreground = foreground;
        jec_pairs[jec_pair_count].background = background;
        jec_pairs[jec_pair_count].number = pair;
        ++jec_pair_count;
    }
    value = COLOR_PAIR(pair);
    if (style.flags & JEC_VIS_REVERSE) {
#ifdef _WIN32
        value |= A_REVERSE;
#else
        value |= A_STANDOUT;
#endif
    }
    if (style.flags & JEC_VIS_BLINK)
        value |= A_BLINK;
    *attrs = value;
    return 1;
}

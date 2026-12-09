/*
 * JEC color tables and curses color initialization.
 *
 * JEC color tables, initialization, and drawing wrappers live here.
 * Terminal colors, text attributes, and background switching live here.
 * Display refresh and color-mode transitions live here as well.
 * See LICENSE.TXT for copyright and licensing information.
 */

#include <curses.h>
#include <stdio.h>
#include "rogue.h"
#include "jec/terminal_palette.h"
#include "jec/draw.h"
#ifdef _WIN32
#include "windows/rogue_windows_console.h"
#endif

/* The historical character-to-color and indexed-attribute tables have
 * deliberately been retired.  Render roles and RGB choices belong to
 * jec/palette.c; curses pair allocation belongs to terminal_palette.c.
 * Pair 7 remains reserved as a neutral text style for old saved screens. */
static int
jrogue_can_use_true_black_background(void)
{
    return COLORS > 16;
}

const char *
jrogue_black_background_ansi(void)
{
    return jrogue_can_use_true_black_background() ? "\033[48;5;16m" : "\033[40m";
}

void
start_custom_color(void)
{
    short foreground, background;

    start_color();
    use_default_colors();
#ifdef _WIN32
    /* Windows Terminal needs the JEC RGB color definitions, and the
     * platform-specific ANSI -> PDCurses color-number conversion. */
    jrogue_windows_init_palette();
#else
    if (can_change_color() && COLORS > 16)
        (void)init_color(16, 0, 0, 0);
    if (can_change_color() && COLORS > 17)
        (void)init_color(17, 0, 0, 250);
#endif
    /* Do not reuse the retired indexed-color pair definitions. Preserve only a
     * normal background pair to support text and preexisting save cells. */
    foreground = COLOR_WHITE;
    background = (COLORS > 16) ? 16 : COLOR_BLACK;
#ifdef _WIN32
    foreground = jrogue_windows_palette_color(foreground);
    background = jrogue_windows_palette_color(background);
#endif
    if (has_colors() && COLOR_PAIRS > JEC_TERMINAL_PAIR_TEXT)
        (void)init_pair(JEC_TERMINAL_PAIR_TEXT, foreground, background);
    jec_terminal_palette_init();
    jrogue_apply_color_background();
}

/* Terminal background state, ANSI setup, and curses text attributes.
 * Keep this logic identical on macOS/Linux and Windows. */
static int color_background_changed = FALSE;


static void
write_ansi(const char *seq)
{
#ifdef _WIN32
    /* Do not mix raw terminal escapes with PDCursesMod's own rendering.
     * Sending raw escapes while PDCurses owns the screen may corrupt
     * its cursor position.  Background/color are set via curses. */
    (void) seq;
#else
    fputs(seq, stdout);
    fflush(stdout);
#endif
}


chtype
jrogue_normal_attr(void)
{
    struct jec_visual visual = {JEC_VIS_TEXT, 0, 0};
    chtype attr;
    if (color_mode_applied != FALSE &&
        jec_terminal_palette_attr(visual, 1, &attr))
        return attr;
    if (has_colors() && COLOR_PAIRS > JEC_TERMINAL_PAIR_TEXT)
        return COLOR_PAIR(JEC_TERMINAL_PAIR_TEXT) | A_NORMAL;
    return A_NORMAL;
}

void
jrogue_set_normal_attr(void)
{
    if (color_mode_applied != FALSE)
	attrset(jrogue_normal_attr());
    else
	attrset(A_NORMAL);
}

void
jrogue_wset_normal_attr(WINDOW *wn)
{
    if (color_mode_applied != FALSE)
	wattrset(wn, jrogue_normal_attr());
    else
	wattrset(wn, A_NORMAL);
}

void
jrogue_prepare_input_attr(WINDOW *wn)
{
    if (wn != NULL) {
	jrogue_wset_normal_attr(wn);
	/* Use the common refresh path even before input: on Windows it
	 * restores the terminal cursor shape after curses redraws; on Unix
	 * it remains an ordinary wrefresh(). */
	jrogue_refresh_window(wn);
    }
    if (color_mode_applied != FALSE) {
	write_ansi("\033]10;#c0c0c0\007");
	write_ansi("\033]11;#000000\007");
	write_ansi("\033[0m\033[37m");
	write_ansi(jrogue_black_background_ansi());
    }
}

void
jrogue_apply_color_background(void)
{
    if (color_mode) {
        /*
         * Match the color-mode behavior used by the Rogue Clone III macOS
         * port: only while color is enabled, ask terminal emulators that
         * understand OSC 11 to use a black background, force ANSI black
         * background, and make curses erase/blank cells use the normal
         * black-background color pair.
         */
        write_ansi("\033]10;#c0c0c0\007");
        write_ansi("\033]11;#000000\007");
        color_background_changed = TRUE;
        write_ansi("\033[37m");
        write_ansi(jrogue_black_background_ansi());
        bkgd(' ' | jrogue_normal_attr());
        jrogue_set_normal_attr();
    }
    else {
        bkgd(' ' | A_NORMAL);
        attrset(A_NORMAL);
        if (color_background_changed) {
            write_ansi("\033]110\007");
            write_ansi("\033]111\007");
            color_background_changed = FALSE;
        }
        write_ansi("\033[39;49m");
    }
}


/* When temporarily entering a shell, change only the actual terminal
 * colors.  In particular, do not call bkgd(): it changes the attributes
 * stored in the curses screen and would require redrawing the status line. */
void
jrogue_shell_suspend_colors(void)
{
    if (color_background_changed) {
        write_ansi("\033]110\007");
        write_ansi("\033]111\007");
    }
    write_ansi("\033[39;49m");
    /* Keep color_background_changed intact: the game is only suspended. */
}

void
jrogue_shell_resume_colors(void)
{
    if (!color_background_changed)
        return;

    write_ansi("\033]10;#c0c0c0\007");
    write_ansi("\033]11;#000000\007");
    write_ansi("\033[37m");
    write_ansi(jrogue_black_background_ansi());
}

void
restore_terminal_background(void)
{
    if (!isendwin()) {
        bkgd(' ' | A_NORMAL);
        attrset(A_NORMAL);
    }
    if (color_background_changed) {
        write_ansi("\033]110\007");
        write_ansi("\033]111\007");
        color_background_changed = FALSE;
    }
    write_ansi("\033[39;49m");
}

/* Compatibility entrypoints for original-Rogue drawing call sites.
 * They share the independent semantic palette; no character-to-pair table
 * or indexed display-attribute selection is involved.  The original names
 * remain until all game call sites can be typed explicitly. */
int mystout = FALSE;

#ifdef _WIN32
#define JROGUE_DETECTION_ATTR A_REVERSE
#else
#define JROGUE_DETECTION_ATTR A_STANDOUT
#endif

static chtype
jec_color_cell_attr(chtype glyph)
{
    struct jec_visual visual = jec_draw_visible_kind(glyph);
    chtype attr = A_NORMAL;

    if (mystout || (glyph & (A_REVERSE | A_STANDOUT)) != 0)
        visual.flags |= JEC_VIS_REVERSE;
    if (glyph & A_BLINK)
        visual.flags |= JEC_VIS_BLINK;
    if (color_mode_applied != FALSE &&
        jec_terminal_palette_attr(visual, 1, &attr))
        return attr;
    if (visual.flags & JEC_VIS_REVERSE)
        attr |= JROGUE_DETECTION_ATTR;
    if (visual.flags & JEC_VIS_BLINK)
        attr |= A_BLINK;
    return attr;
}

/* Do not carry stale saved-screen A_COLOR into new renders.  A_ALTCHARSET
 * and the displayed character itself are still forwarded unchanged. */
static chtype
jec_color_character(chtype glyph)
{
    return glyph & ~(A_COLOR | A_REVERSE | A_STANDOUT | A_BLINK);
}

int
jrogue_addch(const chtype glyph)
{
    int rc;
    (void)attrset(jec_color_cell_attr(glyph));
    rc = addch(jec_color_character(glyph));
    jrogue_set_normal_attr();
    return rc;
}

int
jrogue_mvaddch(int y, int x, const chtype glyph)
{
    int rc;
    (void)attrset(jec_color_cell_attr(glyph));
    rc = mvaddch(y, x, jec_color_character(glyph));
    jrogue_set_normal_attr();
    return rc;
}

int
jrogue_waddch(WINDOW *win, const chtype glyph)
{
    int rc;
    (void)wattrset(win, jec_color_cell_attr(glyph));
    rc = waddch(win, jec_color_character(glyph));
    jrogue_wset_normal_attr(win);
    return rc;
}

int
jrogue_mvwaddch(WINDOW *win, int y, int x, const chtype glyph)
{
    int rc;
    (void)wattrset(win, jec_color_cell_attr(glyph));
    rc = mvwaddch(win, y, x, jec_color_character(glyph));
    jrogue_wset_normal_attr(win);
    return rc;
}

int
jrogue_standout(void)
{
    mystout = TRUE;
    return attron(JROGUE_DETECTION_ATTR);
}

int
jrogue_standend(void)
{
    int rc = standend();
    mystout = FALSE;
    jrogue_set_normal_attr();
    return rc;
}

/* Death/win art uses typed styles rather than magic curses-pair indices. */
void
jrogue_set_special_attr(enum jec_special_kind kind)
{
    struct jec_visual visual = {JEC_VIS_SPECIAL, kind, 0};
    chtype attr;
    if (color_mode && jec_terminal_palette_attr(visual, 1, &attr))
        (void)attrset(attr);
    else
        (void)attrset(A_NORMAL);
}

void
jrogue_refresh_display(void)
{
    /* The live curses screen, not Rogue's internal dungeon arrays, is the
     * authoritative display. Capture it before bkgd() changes attributes;
     * the semantic cache may be partial, stale, or imported from an old save. */
    struct jec_draw_repaint_snapshot snapshot;

    jec_draw_repaint_capture(&snapshot);
    color_mode = color_mode ? 1 : 0;
    color_mode_applied = color_mode;

    jrogue_apply_color_background();
    jrogue_set_normal_attr();
    jec_draw_repaint_apply(&snapshot);

    /* Preserve the original Rogue status update. The message row (which can contain
     * Japanese/Unicode text) is never reconstructed by this routine. */
    move(STATLINE, 0);
    jrogue_set_normal_attr();
    clrtoeol();
    status();
}

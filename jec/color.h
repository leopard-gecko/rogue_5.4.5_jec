/*
 * JEC terminal color state and compatibility drawing entrypoints.
 * See LICENSE.TXT for copyright and licensing information.
 */
#ifndef JROGUE_COLOR_H
#define JROGUE_COLOR_H

#include "jec/render.h"

/* Semantic color/standout wrappers for original-Rogue call sites.
 * Include after curses has declared chtype and WINDOW. */
extern int mystout;

int jrogue_addch(const chtype c);
int jrogue_waddch(WINDOW *wn, const chtype c);
int jrogue_mvaddch(int y, int x, const chtype c);
int jrogue_mvwaddch(WINDOW *wn, int y, int x, const chtype c);
int jrogue_standout(void);
int jrogue_standend(void);
void jrogue_set_special_attr(enum jec_special_kind kind);

void jrogue_refresh_display(void);
void start_custom_color(void);
const char *jrogue_black_background_ansi(void);

/* Shared curses attributes and terminal background lifecycle (stage 3).
 * color_mode and color_mode_applied remain game settings defined in extern.c.
 * Include this header only after curses has defined chtype and WINDOW. */
chtype jrogue_normal_attr(void);
void jrogue_set_normal_attr(void);
void jrogue_wset_normal_attr(WINDOW *wn);
void jrogue_prepare_input_attr(WINDOW *wn);
void jrogue_apply_color_background(void);
void restore_terminal_background(void);
void jrogue_shell_suspend_colors(void);
void jrogue_shell_resume_colors(void);

#endif /* JROGUE_COLOR_H */

/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* The in-game part never opens a file: games run in a box, and some have their file calls taken over by an emulator.
 * MADHOUSE sends it the game's folder over the console's own loopback, and it sends changes and log lines back. */
#pragma once
#include <stddef.h>
int   box_open(double wait);                               /* 0 ready, 1 told not to run, <0 couldn't connect (-errno) */
void  box_run(void);                                       /* keeps both sides in step from its own thread */
int   box_pop(const char *s);                               /* a message on the screen, shown by the app; -1 when it can't be reached */
void  box_say(const char *why);                            /* a line for the Picture page */
char *plat_get(const char *rel, size_t *n);                /* a copy, always ends in a zero; free it */
int   plat_put(const char *rel, const void *d, size_t n);
int   plat_remove(const char *rel);
int   plat_rename(const char *a, const char *b);
int   plat_list(const char *rel, void (*cb)(void *, const char *, int), void *u);
long  plat_mtime(const char *rel);                         /* changes whenever the file does; -1 when it isn't there */
void  plat_log(const char *line, size_t n);
void  plat_note(const char *s, size_t n, const char *say);   /* from a crash: hand it to the link and wait until it is out */

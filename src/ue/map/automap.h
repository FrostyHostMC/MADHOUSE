/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* automap: takes the PC version of a game and the console version, both as files, and works out which function in one is which in the
 * other. Knows no game. Both were built from the same source, so they use the same texts, odd numbers, class names and call each
 * other in the same order, whatever the compiler did in between. */
#pragma once
#include <stdint.h>
typedef struct { uint64_t a, b; float sure; int how, sig; } am_pair;   /* sig: what it takes, see ../pe/sig.h; places counted from each program's base; sure: 0 to 1 */
enum { AM_TEXT = 1, AM_CLASS, AM_CALL };
#include "../pe/gmap.h"
typedef struct { am_pair *f; int nf; am_pair *v; int nv; int na, nb; uint32_t size, stamp, entry; uint64_t base, cosize; gm_sec s[24]; int ns; gm_chk c[32]; int nc; } am_map;   /* f: functions, v: data; na, nb: functions each side has */
int am_run(const char *pc, const char *console, am_map *m, char *err, int errn);
int am_save(const am_map *m, const char *pcname, const char *file);
void am_free(am_map *m);

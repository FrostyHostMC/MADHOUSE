/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* uefind: study a game's eboot.bin as a file and work out where Unreal keeps
 * its object list, name table and event dispatcher. No per-game data: every
 * answer is what the game's own code does most, with a runner-up to compare. */
#pragma once
#include <stdint.h>
/* system calls the picture side listens to, found in the game's own import table */
enum { GOT_FLIP, GOT_REG, GOT_ATTR, GOT_RATE, GOT_CPUFLIP, GOT_UNREG, GOT_PADSTATE, GOT_PAD, GOT_N };
extern const char *const got_name[GOT_N];
typedef struct {
  int unreal; uint64_t got[GOT_N];              /* 0 when the game doesn't import it */
  uint64_t text, items, names, fmem_free;      /* offsets from the game's base */
  int stride, nblk, pe_slot, fflags, func;     /* layout facts read off the code */
  int obj_at;                                  /* where an entry of the object list keeps the object: 0, and 8 since Unreal 5.6 */
  int items_v, items_v2, names_v, names_v2, pe_v, free_v, free_v2;
  uint64_t ck_at[8], ck_to[8]; int nck;        /* pointers that must match in memory */
} ue_profile;
/* 0 ok, and then: p->unreal says if scripts can run, p->got[GOT_FLIP] if picture effects can.
 * err explains a missing part in plain words, also when the result is 0 */
int ue_find(const char *eboot, ue_profile *p, char *err, int errn);
/* the same for a program that is running. off is counted from where it was loaded; u begins with that address (8 bytes) */
typedef int (*ue_reader)(void *u, uint64_t off, void *to, uint64_t n);
int ue_find_in(const char *eboot, ue_reader mem, void *u, ue_profile *p, char *err, int errn);
/* The object list and the name table of a running game, told by what is in them. For engines whose code looks different. 0 ok */
int ue_live(ue_reader mem, void *u, uint64_t base, uint64_t lo, uint64_t hi, ue_profile *p);
int ue_profile_write(const char *path, const ue_profile *p);
int ue_profile_parse(const char *text, ue_profile *p);

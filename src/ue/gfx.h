/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#include "uefind.h"
#include "gfx_fx.h"
/* platform services for the picture side */
void *plat_sym(const char *lib, const char *name);
int   plat_poke(void *at, uint64_t v);                    /* write one pointer in the game's import table */
void *plat_gpumem(size_t n, size_t align);                /* memory both CPU and GPU can use */
/* a picture over the game: ask for a page to draw on (w by h, red first, multiplied by its alpha), then show it. 0: not possible here */
uint32_t *gfx_page(int *w, int *h); void gfx_show(int on);
unsigned gfx_passes(void); const char *gfx_why(void);      /* pictures drawn into so far, and what stands in the way */
int   gfx_now(void);                                       /* frames a second */
void  menu_start(void); extern volatile int menu_open;     /* MADHOUSE's own menu */
void  gfx_start(uint8_t *base, const ue_profile *p);
/* exposed for tests */
typedef struct { char name[12][24]; int nname; int nmiss; int nskip; char miss[160]; int np, big; fx_cb p[FX_PASSES]; fx_cb cb; } fx_plan;   /* p: all passes, in order; cb: only what needs no neighbours, for when memory is short */
int  fx_parse(const char *ini, fx_plan *pl, uint16_t *lut);  /* number of effects that will run */
int  fx_pm4(uint32_t *d, uint64_t shader, uint64_t desc, uint64_t label, uint32_t seq, const uint32_t (*wh)[2], int n);
#define FX_PM4_DW (96+FX_PASSES*24)

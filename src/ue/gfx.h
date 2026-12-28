#pragma once
#include <stdint.h>
#include <stddef.h>
#include "uefind.h"
#include "gfx_fx.h"
/* platform services for the picture side */
void *plat_sym(const char *lib, const char *name);
int   plat_poke(void *at, uint64_t v);                    /* write one pointer in the game's import table */
void *plat_gpumem(size_t n, size_t align);                /* memory both CPU and GPU can use */
long  plat_mtime(const char *rel);
int   plat_raised(void);                              /* 1 when every file call costs extra system work */
void  gfx_start(uint8_t *base, const ue_profile *p);
/* exposed for tests */
typedef struct { char name[12][24]; int nname; int nmiss; char miss[160]; fx_cb cb; } fx_plan;
int  fx_parse(const char *ini, fx_plan *pl, uint16_t *lut);  /* number of effects that will run */
int  fx_pm4(uint32_t *d, uint64_t shader, uint64_t desc, uint64_t label, uint32_t seq, uint32_t w, uint32_t h);
#define FX_PM4_DW 96

/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* A game map as it is stored and shared: places and what functions take, nothing of the game itself. */
#pragma once
#include <stdint.h>
#pragma pack(push, 4)
typedef struct { uint32_t va, n, flags; char name[8]; } gm_sec;                   /* the PC program's parts; flags as Windows writes them */
typedef struct { uint32_t a, b; uint8_t sure, how; uint16_t sig; } gm_fun;        /* a: PC, b: console, both from the program's start; sorted by a */
typedef struct { uint32_t a, b; } gm_var;
typedef struct { uint32_t at; uint8_t b[8]; } gm_chk;                             /* so a map is never used on another version */
typedef struct { char m[4]; uint32_t ver, size, stamp, entry, ns, nf, nv, nc; uint64_t base, cosize; char pc[40]; } gm_head;    /* then ns gm_sec, nc gm_chk, nf gm_fun, nv gm_var */
#pragma pack(pop)
#define GM_VER 1

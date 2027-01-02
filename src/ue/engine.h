/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* MADHOUSE script engine for Unreal games: platform-neutral core. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "uefind.h"
#include "box.h"
/* Provided by the platform (PS5 or the test bench) */
typedef struct { uint32_t buttons; int touch, tx, ty; } eng_pad;      /* tx, ty: where the finger is, 1920 by 1080 */
enum { B_UP=1,B_DOWN=2,B_LEFT=4,B_RIGHT=8,B_CROSS=16,B_CIRCLE=32,B_SQUARE=64,B_TRIANGLE=128,B_L1=256,B_R1=512,B_L2=1024,B_R2=2048,B_L3=4096,B_R3=8192,B_OPTIONS=16384,B_PAD=32768 };
int    plat_pad(eng_pad *o);                 /* 0 when a controller state was read */
double plat_now(void);                       /* seconds, steady */
void   plat_notify(const char *msg);
/* Core */
int  eng_boot(uint8_t *base, const ue_profile *p);   /* blocks until hooked; <0 = refused */
/* what is starting with the game, for the bar on the screen: how far (0 to 100) and what. 100: all in */
extern volatile int ld_at; extern char ld_what[64]; void ld_step(int at, const char *what);
extern volatile int eng_lifted;                      /* Unreal's own frame cap follows our limit now */
extern const char *eng_why;                          /* the reason, when it refused */
void eng_openlog(void);
void eng_log(const char *fmt, ...) __attribute__((format(printf,1,2)));
extern const char eng_prelude[]; extern const unsigned eng_prelude_len;

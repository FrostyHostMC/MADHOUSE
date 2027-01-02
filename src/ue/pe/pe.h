/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Runs 64-bit Windows plugins (.asi, .dll) inside a console game. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define MS __attribute__((ms_abi))
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t s32; typedef int64_t s64;
typedef struct { u32 begin, end, info; } pe_row;
typedef struct { char name[96]; u8 *base; u32 size, entry; const pe_row *fn; u32 nfn; const u8 *tlsd; u64 tlsn, tlsz; u32 *tlsi; void *const *tlscb; u32 ex, exn; int slot, up, ord, tried; u64 guard; } pe_img;
#define PE_IMGS 48
#define PE_SLOTS 128
typedef struct pe_thr { u64 seh, hi, lo, sub, fiber, user, self, env, pid, tid, rpc; void *tls; void *peb; u8 rest[0x1a00 - 0x68]; void *mod[PE_IMGS]; void *slot[PE_SLOTS], *fls[PE_SLOTS]; u32 id, err, code; int own, depth, nested, done; void *landing; void *obj, *cmp; int asking; void *back[8]; void **safe; } pe_thr;   /* starts with what Windows keeps at gs: */
extern pe_img pe_imgs[PE_IMGS]; extern int pe_nimg;
const pe_img *pe_at(u64 a); pe_thr *pe_me(void); void pe_leave(void); void pe_forget(void);
void *pe_export(const pe_img *m, const char *name, u32 ord); pe_img *pe_load(const char *path); int pe_attach_from(int n0); const pe_img *pe_named(const char *name);
void *pe_win(const char *dll, const char *name, u32 ord);       /* a Windows function by name; never 0 */
void *pe_win_has(const char *name);
void *pe_missing(const char *dll, const char *name);
void pe_log(const char *f, ...) __attribute__((format(printf, 1, 2)));
/* the PC game's place */
typedef struct { u8 *base; u32 size; u64 pref; int on; } pe_ghost; extern pe_ghost pe_g;
int pe_unlock(u64 a, u64 n, int write), pe_commit(void); void *pe_mem(u64 want, u64 n, int exec); int pe_memfree(u64 a); int pe_memq(u64 a, u64 *b, u64 *n, u64 *ab, u32 *prot);
void *pe_to_mod(u64 fn, unsigned sig);
/* a stand-in for an Unreal game's PC program (unreal.c) */
#define PU_IMP 0x88000u      /* where the stand-in says what it takes from Windows */
int pu_isobj(u64 p), pu_func(void); void pu_ready(void); void pw_exe_see(const u8 *d, size_t n); const char *pw_exe(void); u64 pu_real(u64 v), pu_thru(u64 v); void pu_study(const u8 *d, size_t n); int pu_start(u8 *game, u8 **map, size_t *n), pu_on(void), pu_code(u32 rva, void *to, u32 n); u64 pu_var(u32 a), pu_guess(u64 ip, u32 a, u32 base, int disp, int size, int indexed), pu_call(u32 a, u64 c, u64 d, int *own);
/* start: loads every plugin under dir. 0 when at least one runs */
int pe_start(u8 *game, size_t gamen, const char *dir);
/* runs fn(u): 0 done, 1 the plugin made a mistake in it and was pulled out, 2 pe_bail left it */
int pe_try(void (*fn)(void *), void *u); void pe_bail(void); int pe_pull(int why);
int pe_state(void);      /* 0 not ready yet, 1 plugins can be loaded, -1 they can't here */
void *u4_fn(const char *name); int u4_any(void);      /* MADHOUSE's own UE4SS (ue4ss.inc): a function by its decorated name; how many mods want it */
/* exceptions */
typedef struct { u64 reg[16], rip; struct { u64 lo, hi; } xmm[16]; } pe_regs;
int pe_fault(u32 code, u64 addr, int writing, pe_regs *r); void *pe_except(const char *name);
/* the platform */
int plat_exe(u32 rva, void *to, u32 n);                /* a piece of the PC program as it lies in memory; -1: nobody has it */
void *plat_exec(void *want, size_t n), *plat_reserve(void *want, size_t n); int plat_gs(void *teb); int plat_code_read(const void *at, void *to, size_t n), plat_code_write(void *at, const void *from, size_t n);
#ifdef __cplusplus
}
#endif

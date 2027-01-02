/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Runs 64-bit Windows plugins inside a console game.
 *
 * A plugin was built against the PC game's program: it looks for places in it, calls its functions and stands in front of them. That
 * program isn't here, so there is a ghost of it: a stretch of addresses as big as the PC program, with the PC's bytes readable
 * where the player has them (fetched piece by piece from MADHOUSE), and nothing that can run. Whatever the plugin does there is
 * carried over with the game's map (../map): a call goes to the console's own function, translated from the Windows way of passing
 * things to the console's; a hook written over a function's start is set on the console's function; a variable is read and
 * written where the console keeps it. Nothing here knows a game, a mod or a loader. */
#include "pe.h"
#include "sig.h"
#include "gmap.h"
#include "../box.h"
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/mman.h>
#ifndef MAP_ANON
#define MAP_ANON MAP_ANONYMOUS
#endif
pe_img pe_imgs[PE_IMGS]; int pe_nimg; pe_ghost pe_g; u64 pe_game_at, pe_game_n;
extern char pe_x_out[], pe_x_in[], pe_x_guard[], pe_x_probe_at[]; void pe_x_probe(const pe_regs *, void *, u64 *); void pe_sysv(u64, const u64 *, const u64 *, const u64 *, u64, u64 *); void pe_msc(u64, const u64 *, u64 *);
static volatile int lk; static void lock(void) { while (__sync_lock_test_and_set(&lk, 1)) __builtin_ia32_pause(); } static void unlock(void) { __sync_lock_release(&lk); }
/* ---- loading ---- */
const pe_img *pe_at(u64 a) { for (int i = 0; i < pe_nimg; i++) if (a - (u64)pe_imgs[i].base < pe_imgs[i].size) return pe_imgs + i; return 0; }
const pe_img *pe_named(const char *n) { const char *b = n; for (const char *c = n; *c; c++) if (*c == '/' || *c == '\\') b = c + 1; char w[100]; snprintf(w, sizeof w, "%s%s", b, strchr(b, '.') ? "" : ".dll"); for (int i = 0; i < pe_nimg; i++) { const char *q = strrchr(pe_imgs[i].name, '/'); if (!strcasecmp(q ? q + 1 : pe_imgs[i].name, w)) return pe_imgs + i; } return 0; }
void *pe_export(const pe_img *m, const char *name, u32 ord) {
  if (!m->exn || m->ex + 40 > m->size) return 0; const u32 *e = (u32 *)(m->base + m->ex); u32 nf = e[5], nn = e[6], k = ~0u; if ((u64)e[7] + nf * 4ull > m->size || (u64)e[8] + nn * 4ull > m->size || (u64)e[9] + nn * 2ull > m->size) return 0; const u32 *f = (u32 *)(m->base + e[7]);
  if (name) { for (u32 i = 0; i < nn; i++) { u32 t = ((u32 *)(m->base + e[8]))[i]; if (t < m->size && !strcmp((char *)m->base + t, name)) { k = ((u16 *)(m->base + e[9]))[i]; break; } } } else k = ord - e[4]; if (k >= nf || !f[k] || f[k] >= m->size) return 0;
  if (f[k] >= m->ex && f[k] < m->ex + m->exn) { char d[160]; snprintf(d, sizeof d, "%.150s", (char *)m->base + f[k]); char *p = strrchr(d, '.'); if (!p) return 0; *p = 0; const pe_img *o = pe_named(d); return o ? pe_export(o, p + 1, 0) : pe_win(d, p + 1, 0); } return m->base + f[k];
}
static int trap_calls(pe_img *m);
/* Microsoft's C++ library, which most plugins need beside them. The app puts Wine's in files/lib */
static int pe_lib(const char *n) { return !strncasecmp(n, "msvcp140", 8) || !strncasecmp(n, "concrt140", 9); }
/* a library that comes with another mod of this game */
typedef struct { char d[64][120]; int n; } dlist; static void dadd(void *u, const char *n, int dir) { dlist *l = u; if (dir && l->n < 64 && strlen(n) < 118 && strcmp(n, "lib")) strcpy(l->d[l->n++], n); }
static int beside(const char *dl, char *q, size_t z) { static dlist l; l.n = 0; plat_list("PC/", dadd, &l); for (int i = 0; i < l.n; i++) { snprintf(q, z, "PC/%s/%s", l.d[i], dl); if (plat_mtime(q) >= 0) return 1; for (char *c = q + strlen(q) - strlen(dl); *c; c++) if (*c >= 'A' && *c <= 'Z') *c += 32; if (plat_mtime(q) >= 0) return 1; } return 0; }
pe_img *pe_load(const char *path) {
  size_t n = 0; u8 *d = (u8 *)plat_get(path, &n); if (d && strncmp(path, "files/lib/", 10)) pw_exe_see(d, n), pu_study(d, n); const char *why = 0; pe_img *m = 0; if (!d) return 0; u32 pe = n > 256 ? *(u32 *)(d + 60) : 0; if (n < 512 || memcmp(d, "MZ", 2) || pe > n - 300 || memcmp(d + pe, "PE\0\0", 4)) why = "isn't a Windows program"; else if (*(u16 *)(d + pe + 4) != 0x8664) why = "is a 32-bit plugin"; else if (pe_nimg >= PE_IMGS) why = "is one plugin too many"; if (why) goto out;
  { const u8 *o = d + pe + 24; u32 z = *(u32 *)(o + 56), hz = *(u32 *)(o + 60), nd = *(u32 *)(o + 108); u64 pref = *(u64 *)(o + 24); if (z > 256u << 20 || hz > n || hz > z) { why = "is damaged"; goto out; } u8 *b = plat_exec(0, z + 4096); if (!b) { why = "doesn't fit in this game's memory"; goto out; } memset(b, 0, z); memcpy(b, d, hz);
    int k = *(u16 *)(d + pe + 6); const u8 *s = o + *(u16 *)(d + pe + 20); for (int i = 0; i < k && s + 40 <= d + n; i++, s += 40) { u32 vz = *(u32 *)(s + 8), va = *(u32 *)(s + 12), rz = *(u32 *)(s + 16), ra = *(u32 *)(s + 20); if (vz && vz < rz) rz = vz; if (!rz) continue; if ((u64)va + rz > z || (u64)ra + rz > n) { why = "is damaged"; munmap(b, z + 4096); goto out; } memcpy(b + va, d + ra, rz); }
    u32 dr[16][2] = { { 0 } }; for (u32 i = 0; i < 16 && i < nd; i++) { dr[i][0] = *(u32 *)(o + 112 + 8 * i); dr[i][1] = *(u32 *)(o + 116 + 8 * i); if ((u64)dr[i][0] + dr[i][1] > z) dr[i][0] = dr[i][1] = 0; }
    s64 by = (s64)((u64)b - pref); for (u32 a = 0; by && a + 8 <= dr[5][1];) { u32 pg = *(u32 *)(b + dr[5][0] + a), bz = *(u32 *)(b + dr[5][0] + a + 4); if (bz < 8 || a + bz > dr[5][1]) break; for (u32 j = 8; j + 2 <= bz; j += 2) { u16 v = *(u16 *)(b + dr[5][0] + a + j); u64 w = (u64)pg + (v & 4095); if (v >> 12 == 10 && w + 8 <= z) *(u64 *)(b + w) += by; else if (v >> 12 == 3 && w + 4 <= z) *(u32 *)(b + w) += (u32)by; } a += bz; }
    lock(); m = pe_imgs + pe_nimg; memset(m, 0, sizeof *m); snprintf(m->name, sizeof m->name, "%s", path); m->base = b; m->size = z; m->entry = *(u32 *)(o + 16); if (dr[3][1]) { m->fn = (pe_row *)(b + dr[3][0]); m->nfn = dr[3][1] / 12; } m->ex = dr[0][0]; m->exn = dr[0][1]; m->slot = pe_nimg;
    if (dr[9][1] >= 40) { u64 *t = (u64 *)(b + dr[9][0]); if (t[1] >= t[0] && t[0] - (u64)b < z && t[1] - (u64)b <= z && t[2] - (u64)b < z) { m->tlsd = (u8 *)t[0]; m->tlsn = t[1] - t[0]; m->tlsz = (u32)t[4]; m->tlsi = (u32 *)t[2]; *m->tlsi = (u32)m->slot; if (t[3] - (u64)b < z) m->tlscb = (void *const *)t[3]; } } pe_nimg++; unlock();
    char miss[500] = ""; int gone = 0; for (int del = 0; del < 2; del++) { u32 w = del ? 32 : 20, D = dr[del ? 13 : 1][0], N = dr[del ? 13 : 1][1]; for (u32 a = D; D && a + w <= D + N; a += w) { u32 *r = (u32 *)(b + a), nm = del ? r[1] : r[3], iat = del ? r[3] : r[4], in = del ? r[4] : r[0] ? r[0] : r[4]; if (!nm || nm >= z) break; char *dl = (char *)b + nm; const pe_img *o2 = pe_named(dl); if (o2 == m) o2 = 0;     /* standing in for a library it needs itself */
      if (!o2) { char q[200]; const char *sl = strrchr(path, '/'); snprintf(q, sizeof q, "%.*s%s", sl ? (int)(sl - path + 1) : 0, path, dl); if (plat_mtime(q) >= 0) o2 = pe_load(q); else if (beside(dl, q, sizeof q)) o2 = pe_load(q); else if (pe_lib(dl)) { snprintf(q, sizeof q, "files/lib/%s", dl); for (char *c = q; *c; c++) if (*c >= 'A' && *c <= 'Z') *c += 32; if (plat_mtime(q) >= 0) { o2 = pe_load(q); if (!strncmp(q, "files/lib/msvcp140.", 19) && !pe_named("concrt140.dll")) pe_load("files/lib/concrt140.dll"); } } }
      for (u32 i = 0; (u64)in + i * 8ull + 8 <= z && (u64)iat + i * 8ull + 8 <= z; i++) { u64 v = *(u64 *)(b + in + i * 8); if (!v) break; const char *fn = v >> 63 || v + 2 >= z ? 0 : (char *)b + v + 2; u32 od = v >> 63 ? (u32)(v & 0xFFFF) : 0; void *f = o2 ? pe_export(o2, fn, od) : 0; if (!f) { f = pe_win(dl, fn, od); if (fn && !pe_win_has(fn)) { gone++; size_t k = strlen(miss); snprintf(miss + k, sizeof miss - k, "%s%s", k ? ", " : "", fn); } } *(u64 *)(b + iat + i * 8) = (u64)f; } } }
    if (dr[10][1] >= 0x80) { u64 g = *(u64 *)(b + dr[10][0] + 0x78), c = *(u64 *)(b + dr[10][0] + 0x70); if (*(u32 *)(b + dr[10][0]) >= 0x80) { if (g - (u64)b < z - 8) { *(u64 *)g = (u64)pe_x_guard; m->guard = g; } if (c - (u64)b < z - 8) { extern char pe_x_ret[]; *(u64 *)c = (u64)pe_x_ret; } } }
    static int done_; m->ord = ++done_; int t = strncmp(m->name, "files/lib/", 10) ? trap_calls(m) : 0; pe_log("%s: loaded, %u KB, %d calls watched%s", path, z >> 10, t, gone ? "" : ", everything it asks Windows for is here"); if (gone) pe_log("%s: %d Windows functions it may ask for don't exist here yet: %s", path, gone, miss); }
out: if (why) pe_log("%s %s, so it can't start", path, why); free(d); return why ? 0 : m;
}
typedef MS int (*dllmain)(void *, u32, void *);
void pe_tell(u32 why) { for (int i = 0; i < pe_nimg; i++) { pe_img *m = pe_imgs + i; if (!m->up) continue; for (void *const *f = m->tlscb; f && *f; f++) ((MS void (*)(void *, u32, void *))*f)(m->base, why, 0); if (m->entry) ((dllmain)(m->base + m->entry))(m->base, why, 0); } }
int pe_attach(pe_img *m) { if (m->up) return 1; m->up = 1; pe_me(); for (void *const *f = m->tlscb; f && *f; f++) ((MS void (*)(void *, u32, void *))*f)(m->base, 1, 0); int r = !m->entry || ((dllmain)(m->base + m->entry))(m->base, 1, 0); pe_log("%s: %s", m->name, r ? "started" : "said no when it was started"); if (!r) m->up = 0; return r; }
/* ---- threads: every one that runs plugin code needs what Windows keeps behind gs ---- */
/* Kept by hand, in a table. pthread_setspecific must not be asked for here: nexHEN puts a detour around it, and to build that on a game it
 * holds at its start it reads code that newer firmware locks, which ends nexHEN. A number of its own tells a new thread from an old one that
 * lay at the same address */
extern int pthread_getthreadid_np(void) __attribute__((weak)); typedef struct { volatile u64 th; pe_thr *t; int no; } tk_t; static tk_t tks[2048]; static void gone(void *p); static int tk_ok;
static tk_t *tk_at(int make) { u64 me = (u64)pthread_self(); for (u32 i = (u32)((me >> 4) * 0x9E3779B1u) >> 21, k = 0; k < 2048; k++, i = (i + 1) & 2047) { u64 v = tks[i].th; if (v == me) return tks + i; if (!v) { if (!make) return 0; if (__sync_bool_compare_and_swap(&tks[i].th, 0, me)) return tks + i; if (tks[i].th == me) return tks + i; } } return 0; }
static int tk_no(void) { return pthread_getthreadid_np ? pthread_getthreadid_np() : 0; }
static pe_thr *tk_get(void) { tk_t *e = tk_at(0); return e && e->t && e->no == tk_no() ? e->t : 0; }
static void tk_set(pe_thr *t) { tk_t *e = tk_at(1); if (!e) abort(); pe_thr *was = e->t; e->t = 0; if (was) gone(was); e->no = tk_no(); e->t = t; }
void pe_forget(void) { tk_t *e = tk_at(0); pe_thr *t = e ? e->t : 0; if (t) { e->t = 0; gone(t); } } static volatile u32 tids = 0x1000;
static u8 peb_[0x7d0] __attribute__((aligned(16))), prm_[0x440] __attribute__((aligned(16))), ldr_[0x58] __attribute__((aligned(16)));
static void gone(void *p) { pe_thr *t = p; for (int i = 0; i < PE_IMGS; i++) free(t->mod[i]); if (t->own) { if (t->obj) t->done = 1; } free(t); }
static void tls_for(pe_thr *t) { for (int i = 0; i < pe_nimg; i++) { pe_img *m = pe_imgs + i; if (!m->tlsi || t->mod[i]) continue; u8 *b = aligned_alloc(64, (m->tlsn + m->tlsz + 127) & ~63ull); if (!b) continue; memcpy(b, m->tlsd, m->tlsn); memset(b + m->tlsn, 0, m->tlsz); t->mod[i] = b; } }
pe_thr *pe_me(void) {
  pe_thr *t = tk_get(); if (!t) { t = aligned_alloc(64, (sizeof *t + 63) & ~63ull); if (!t) abort(); memset(t, 0, sizeof *t); t->id = __sync_fetch_and_add(&tids, 4); t->self = (u64)t; t->tid = t->id; t->pid = 0x4D48; t->hi = 0x7FFFFF0000000000ull + (u64)t->id * 16; t->tls = t->mod; t->peb = peb_; tk_set(t); plat_gs(t); t->depth = -1; }
  if (t->depth != pe_nimg) { tls_for(t); t->depth = pe_nimg; } return t;
}
static void peb_fill(void) { static const u16 nm[] = u"C:\\Game\\game.exe"; *(u64 *)(peb_ + 0x10) = (u64)pe_g.base; *(u64 *)(peb_ + 0x18) = (u64)ldr_; *(u64 *)(peb_ + 0x20) = (u64)prm_; *(u32 *)(peb_ + 0x118) = 10; *(u16 *)(peb_ + 0x120) = 19045; *(u32 *)(peb_ + 0x124) = 2; *(u32 *)ldr_ = 0x58; ldr_[4] = 1; for (int i = 0; i < 3; i++) { u64 *q = (u64 *)(ldr_ + 0x10 + i * 16); q[0] = q[1] = (u64)q; } for (int i = 0; i < 2; i++) { u8 *q = prm_ + 0x60 + i * 16; *(u16 *)q = sizeof nm - 2; *(u16 *)(q + 2) = sizeof nm; *(u64 *)(q + 8) = (u64)nm; } *(u32 *)prm_ = *(u32 *)(prm_ + 4) = sizeof prm_; *(u32 *)(prm_ + 8) = 1; }
/* ---- memory plugins ask for ---- */
typedef struct { u64 a, n; int x; } blk; static blk mem_[1024]; static int nmem; static u64 near_a, near_n;      /* near: free room next to the ghost, for the short jumps hooks use */
void *pe_mem(u64 want, u64 n, int x) {
  n = (n + 0xFFFF) & ~0xFFFFull; if (nmem >= 1024 || !n) return 0; u8 *p = 0;
  if (want == ~0ull) { for (want = near_a + near_n - n; want >= near_a; want -= 0x10000) { void *q = pe_mem(want, n, x); if (q) return q; } return 0; }     /* anywhere with room beside it, so short jumps reach */
  if (want) { want &= ~0xFFFFull; if (want < near_a || want + n > near_a + near_n) { if (want - (u64)pe_g.base < pe_g.size) return 0; p = mmap((void *)want, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0); if (p == MAP_FAILED) return 0; if ((u64)p != want) { munmap(p, n); return 0; } if (x) { u8 *q = plat_exec(p, n); if (!q) { munmap(p, n); return 0; } } } else { lock(); for (int i = 0; i < nmem; i++) if (mem_[i].n && want < mem_[i].a + mem_[i].n && want + n > mem_[i].a) { unlock(); return 0; } unlock(); p = (u8 *)want; if (!plat_exec(p, n)) return 0; memset(p, 0, n); } }
  if (!p) p = x ? plat_exec(0, n) : mmap(0, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0); if (!p || p == MAP_FAILED) return 0; lock(); int i = 0; while (i < nmem && mem_[i].n) i++; mem_[i] = (blk){ (u64)p, n, x }; if (i == nmem) nmem++; unlock(); return p;
}
int pe_memfree(u64 a) { lock(); for (int i = 0; i < nmem; i++) if (mem_[i].n && mem_[i].a == a) { u64 n = mem_[i].n; mem_[i].n = 0; unlock(); if (a < near_a || a >= near_a + near_n) munmap((void *)a, n); return 1; } unlock(); return 0; }
int pe_memq(u64 a, u64 *b, u64 *n, u64 *ab, u32 *prot) {   /* 1 in use, 0 free */
  u64 g = (u64)pe_g.base; *b = a & ~4095ull; if (a - g < pe_g.size) { *ab = g; *prot = 0x20; *n = 4096; return 1; } const pe_img *m = pe_at(a); if (m) { *ab = (u64)m->base; *n = 4096; *prot = 0x40; return 1; }
  for (int i = 0; i < nmem; i++) if (mem_[i].n && a - mem_[i].a < mem_[i].n) { *ab = mem_[i].a; *n = mem_[i].a + mem_[i].n - *b; *prot = mem_[i].x ? 0x40 : 4; return 1; }
  if (a - near_a < near_n) { *ab = 0; *prot = 1; u64 e = near_a + near_n; for (int i = 0; i < nmem; i++) if (mem_[i].n && mem_[i].a > a && mem_[i].a < e) e = mem_[i].a; *n = e - *b; return 0; }
  if (g && (a - g < 0x100000000ull || g - a < 0x100000000ull)) { *ab = a > g ? g + 0x100000000ull : 0; if (a < g) *ab = 0x10000; *prot = 1; *n = a > g ? 0x100000000ull : near_a - *b; return 1; }   /* pretend it's taken, so nobody searches it bit by bit */
  static int pf[2] = { -1, -1 }; if (pf[0] < 0 && pipe(pf)) return 0; char c; if (a > 0x10000 && a < 0x7FFFFFFFFFFFull && write(pf[1], (void *)a, 1) == 1) { (void)!read(pf[0], &c, 1); *ab = *b; *n = 4096; *prot = 4; return 1; } *ab = 0; *prot = 1; *n = 4096; return 0;
}
/* ---- the map ---- */
static struct { gm_head *h; const gm_sec *s; const gm_fun *f; const gm_var *v; u32 *byb; } M; static u8 *gst; static const u32 GB = 0x10000;
static const gm_fun *fn_a(u32 a) { if (pu_on()) { static gm_fun k[8]; static int n; for (int i = 0; i < n; i++) if (k[i].a == a) return k + i; int own = 0; u64 t = pu_call(a, 0, 0, &own); if (!t || own || n == 8 || t - pe_game_at >= pe_game_n) return 0; k[n] = (gm_fun){ a, (u32)(t - pe_game_at), 100, 0, 0x15 }; return k + n++; } u32 lo = 0, hi = M.h ? M.h->nf : 0; while (lo < hi) { u32 k = (lo + hi) / 2; if (M.f[k].a < a) lo = k + 1; else hi = k; } return M.h && lo < M.h->nf && M.f[lo].a == a ? M.f + lo : 0; }
static const gm_fun *fn_in(u32 a) { u32 lo = 0, hi = M.h ? M.h->nf : 0; while (lo < hi) { u32 k = (lo + hi) / 2; if (M.f[k].a <= a) lo = k + 1; else hi = k; } return lo ? M.f + lo - 1 : 0; }
static const gm_fun *fn_b(u32 b) { if (!M.byb) return 0; u32 lo = 0, hi = M.h->nf; while (lo < hi) { u32 k = (lo + hi) / 2; if (M.f[M.byb[k]].b < b) lo = k + 1; else hi = k; } return lo < M.h->nf && M.f[M.byb[lo]].b == b ? M.f + M.byb[lo] : 0; }
static int cmpb(const void *x, const void *y) { u32 a = M.f[*(const u32 *)x].b, b = M.f[*(const u32 *)y].b; return a < b ? -1 : a > b; }
static u64 var_(u32 a) { if (pu_on()) return pu_var(a); u32 lo = 0, hi = M.h ? M.h->nv : 0; while (lo < hi) { u32 k = (lo + hi) / 2; if (M.v[k].a <= a) lo = k + 1; else hi = k; } if (!lo) return 0; u32 d = a - M.v[lo - 1].a; if (d > 256) return 0; return pe_game_at + M.v[lo - 1].b + d; }
static const gm_sec *sec(u32 a) { for (u32 i = 0; M.h && i < M.h->ns; i++) if (a - M.s[i].va < M.s[i].n) return M.s + i; return 0; }
static const u8 *rd_code(void *u, u64 va, int n) { struct { u8 b[4][32]; u32 k; } *w = u; u8 *o = w->b[w->k++ & 3]; return plat_code_read((void *)va, o, n) ? 0 : o; }
static const u8 *rd_mem(void *u, u64 va, int n) { const pe_img *m = u; return va - (u64)m->base < m->size - n ? (u8 *)va : 0; }
static unsigned both(unsigned pc, unsigned co) { int a = 0, b = 0; for (int i = 0; i < 8; i++) { a += sig_kind(pc, i) == 2; b += sig_kind(co, i) == 2; } for (int i = 0; i < 4 && a < b; i++) if (!sig_kind(pc, i)) { sig_put(&pc, i, 2); a++; } return pc; }
/* ---- stubs ---- */
typedef struct { u64 to; u32 sig; u32 in; } stub; static struct { u64 k; u8 *at; } sh[16384]; static u8 *sroom, *send_;
static u8 *stub_new(u64 to, unsigned sig, int in) {
  u64 key = (to << 1 | in) ^ (u64)sig << 48; u32 h = (u32)(key * 0x9E3779B97F4A7C15ull >> 50); lock(); while (sh[h].k && sh[h].k != key) h = (h + 1) & 16383; if (sh[h].k) { u8 *r = sh[h].at; unlock(); return r; } if (sroom + 64 > send_) { unlock(); return 0; } u8 *p = sroom; sroom += 48; stub *s = (stub *)(p + 24); s->to = to; s->sig = sig; s->in = in;
  u64 a = (u64)s, j = (u64)(in ? pe_x_in : pe_x_out); static const u8 t[] = { 0x49, 0xBB }; memcpy(p, t, 2); memcpy(p + 2, &a, 8); hk_jump(p + 10, j); sh[h].at = p; __sync_synchronize(); sh[h].k = key; unlock(); return p;
}
static unsigned sig_mod(u64 f) { const pe_img *m = pe_at(f); return m ? sig_of(rd_mem, (void *)m, f, 1, 2) : 0; }
void *pe_to_mod(u64 f, unsigned sig) { return stub_new(f, both(sig ? sig : sig_mod(f), 0), 1); }
typedef struct { u8 b[4][32]; u32 k; } cbuf;
static u64 bridge(u64 co, unsigned by) {              /* a console function, as something a plugin can call. by: what the caller hands over, if that was seen */
  if (co - pe_game_at >= pe_game_n) return co; cbuf w = { { { 0 } }, 0 }; const gm_fun *f = fn_b((u32)(co - pe_game_at)); unsigned g = f ? f->sig : by, c = sig_of(rd_code, &w, co, 0, 1); if (!g) { g = c; if (sig_kind(c, 0) == 2) g = 1 | c << 2; } u8 *s = stub_new(co, both(g, c) & 0xFFFF, 0); return s ? (u64)s : co;     /* nothing seen: most are class functions, whose first is the object */
}
u64 pe_bridge(u64 co) { return bridge(co, 0); }
static u64 is_fn(u64 v) { const pe_img *m = pe_at(v); if (!m || !m->nfn) return 0; u32 a = (u32)(v - (u64)m->base), lo = 0, hi = m->nfn; while (lo < hi) { u32 k = (lo + hi) / 2; if (m->fn[k].begin < a) lo = k + 1; else hi = k; } return lo < m->nfn && m->fn[lo].begin == a; }
void pe_out(const stub *s, u64 *a, const u64 *st) {
  u64 gp[6] = { 0 }, fp[8] = { 0 }, more[10], r[4]; int g = 0, x = 0, n = 0;
  for (int i = 0; i < 12; i++) { if (sig_kind(s->sig, i) == 2 && x < 8) { fp[x++] = i < 4 ? a[4 + i] : st[i - 4]; continue; } u64 v = pu_thru(pu_real(i < 4 ? a[i] : st[i - 4])); if (is_fn(v)) v = (u64)pe_to_mod(v, 0); else if (v - (u64)pe_g.base < pe_g.size) { const gm_fun *f = fn_a((u32)(v - (u64)pe_g.base)); if (f) v = pe_game_at + f->b; else { u64 q = var_((u32)(v - (u64)pe_g.base)); if (q) v = q; } } if (g < 6) gp[g++] = v; else if (n < 10) more[n++] = v; }
  pe_sysv(s->to, gp, fp, more, n, r); a[0] = r[0]; a[1] = r[1]; a[2] = r[2]; a[3] = r[3];
}
void pe_in(const stub *s, u64 *a, const u64 *st) {
  pe_me(); u64 v[12], r[4]; int g = 0, x = 0, n = 0; for (int i = 0; i < 12; i++) v[i] = sig_kind(s->sig, i) == 2 && x < 8 ? a[6 + x++] : g < 6 ? a[g++] : st[n++]; pe_msc(s->to, v, r); a[0] = r[0]; a[1] = r[1]; a[2] = r[2]; a[3] = r[3];
}
/* ---- calls through pointers: the pointer may be the game's own, which expects the console's way ---- */
typedef struct { u64 at; u8 was, len; u16 sig; s32 off; } site;     /* sig: what the caller put in place for it; off: which entry of a class's table, -1 unknown */ static site *sites; static u32 nsite, csite;

#define SWAP -7777      /* it puts a value in the place of another: if both are functions, the game gets one it can call */
static site *site_at(u64 a) { if (!csite) return 0; for (u32 h = (u32)(a * 0x9E3779B97F4A7C15ull >> 40) & (csite - 1);; h = (h + 1) & (csite - 1)) { if (!sites[h].at) return 0; if (sites[h].at == a) return sites + h; } }
static void site_add(site s) { if (nsite * 2 >= csite) { site *o = sites; u32 c = csite; site *n = calloc(c ? c * 2 : 8192, sizeof *n); if (!n) return; csite = c ? c * 2 : 8192; sites = n; nsite = 0; for (u32 i = 0; i < c; i++) if (o[i].at) site_add(o[i]); } u32 h = (u32)(s.at * 0x9E3779B97F4A7C15ull >> 40) & (csite - 1); while (sites[h].at) h = (h + 1) & (csite - 1); sites[h] = s; nsite++; }
/* a pointer of the plugin's own, that it fills itself: what it keeps there may be the game's. Windows' own are filled by the loader and stay as they are */
static int own_ptr(const pe_img *m, u64 a) { if (m->guard && a == m->guard) return 1; if (a - (u64)m->base >= m->size) return 0; const u8 *b = m->base, *h = b + *(u32 *)(b + 60) + 24; u32 r = (u32)(a - (u64)b), io = *(u32 *)(h + 112 + 12 * 8), in = *(u32 *)(h + 116 + 12 * 8); if (in && r - io < in) return 0; const u8 *s = h + *(u16 *)(h - 4); for (int i = 0, n = *(u16 *)(h - 18); i < n; i++, s += 40) if (r - *(u32 *)(s + 12) < *(u32 *)(s + 8)) return *(u32 *)(s + 36) >> 31; return 0; }
static int trap_calls(pe_img *m) {
  int c = 0; for (u32 i = 0; i < m->nfn; i++) { u32 a = m->fn[i].begin, e = m->fn[i].end, end = e; if (e > m->size || a >= e) continue;
    unsigned iw = 0, fw = 0; s32 from[16]; for (int k = 0; k < 16; k++) from[k] = -1; for (int pass = 0; pass < 2; pass++) for (u32 o = a; o < end;) { u8 *p = m->base + o; hk_ins x; if (o + 16 > m->size || hk_dec(p, &x) < 0) break; int q = x.modrm >= 0 ? p[x.modrm] : 0, r = q >> 3 & 7;
      if (!pass) { if (x.modrm >= 0 && q >> 6 == 2 && (q & 7) == 4 && !(x.map == 0 && x.op == 0xFF)) { u32 d = *(u32 *)(p + x.modrm + 2); if (d > a && d < end) end = d; } }      /* a table of jumps inside the function ends its code */
      else if (!x.map && x.op == 0xFF && (r == 2 || r == 4) && (!x.rip || own_ptr(m, (u64)(p + x.len) + (s64)*(s32 *)(p + x.rip)))) { int B = (q & 7) | (x.rex >= 0 && p[x.rex] & 1 ? 8 : 0); s32 v = -1; if (x.rip) v = m->guard && (u64)(p + x.len) + (s64)*(s32 *)(p + x.rip) == m->guard ? from[0] : -1; else if (q >> 6 == 3) v = from[B]; else { sig_use u; sig_uses(p, &x, &u); if (u.mb >= 0 && (q & 7) != 4) v = u.mdisp; } static const u8 A[4] = { 1, 2, 8, 9 }; unsigned g = 0; for (int k = 0; k < 4; k++) if (iw >> A[k] & 1) sig_put(&g, k, 1); else if (fw >> k & 1) sig_put(&g, k, 2); site s = { (u64)p, *p, (u8)x.len, (u16)g, v }; site_add(s); c++; }
      else if (!x.map && (x.op == 0x87 || (x.op == 0x89 && q >> 6 == 2 && (q & 7) != 4 && pu_func() && *(s32 *)(p + x.modrm + 1) == pu_func())) && x.modrm >= 0 && q >> 6 < 3 && x.rex >= 0 && p[x.rex] & 8 && (x.op == 0x89 || !x.rip)) { site s = { (u64)p, *p, (u8)x.len, 0, SWAP }; site_add(s); c++; }
      if (pass) { sig_use u; sig_uses(p, &x, &u); iw |= u.wr; fw |= u.xw; if (!x.map && (x.op == 0xE8 || (x.op == 0xFF && r == 2))) iw = fw = 0; for (int k = 0; k < 16; k++) if (u.wr >> k & 1) from[k] = -1; if (!x.map && x.op == 0x8B && q >> 6 < 3 && x.rex >= 0 && p[x.rex] & 8 && u.mb >= 0 && (q & 7) != 4) from[r | (p[x.rex] & 4 ? 8 : 0)] = u.mdisp; if (!x.map && x.op == 0xE8) for (int k = 0; k < 12; k++) if (k != 3 && k != 5 && k != 6 && k != 7) from[k] = -1; }
      o += x.len; } }
  for (u32 i = 0; i < csite; i++) if (sites[i].at && sites[i].at - (u64)m->base < m->size) *(u8 *)sites[i].at = 0xF4; return c;
}
static u64 ghost_data(u64 a);
static u64 place_of(const u8 *p, const hk_ins *x, const pe_regs *r, u64 nx, int *base) {   /* the address an instruction means */
  int rex = x->rex >= 0 ? p[x->rex] : 0, X = rex & 2 ? 8 : 0, B = rex & 1 ? 8 : 0; if (x->vex >= 0 && p[x->vex] == 0xC4) { X = p[x->vex + 1] & 0x40 ? 0 : 8; B = p[x->vex + 1] & 0x20 ? 0 : 8; } int m = p[x->modrm], md = m >> 6, rm = m & 7, i = x->modrm + 1; u64 a = 0; *base = -1;
  if (rm == 4) { int s = p[i++], b = s & 7, ix = (s >> 3 & 7) | X; if (ix != 4) a = r->reg[ix] << (s >> 6); if (!md && b == 5) a += (s64)*(s32 *)(p + i); else { *base = b | B; a += r->reg[b | B]; } } else if (!md && rm == 5) return nx + (s64)*(s32 *)(p + i); else { *base = rm | B; a = r->reg[rm | B]; }
  if (md == 1) a += (s64)(int8_t)p[i]; else if (md == 2) a += (s64)*(s32 *)(p + i); return a;
}
/* The console's compiler gives a class with a virtual destructor two entries for it, the PC's only one, so everything behind it sits
 * one further. The second of the two calls the first, or does the same and then frees: that is how the pair is known. */
static int calls_of(sig_read rd, void *u, u64 f, u64 *o, int cap) {   /* the functions it calls, in order, up to where it ends; -1: it isn't that simple */
  int n = 0; for (u32 i = 0; i < 700;) { const u8 *b = rd(u, f + i, 16); hk_ins x; if (!b || hk_dec(b, &x) < 0) return -1; if (!x.map && x.op == 0xE8) { if (n == cap) return -1; o[n++] = f + i + x.len + (s64)*(s32 *)(b + x.rel); }
    if (!x.map && x.op == 0xE9) { u64 t = f + i + x.len + (s64)*(s32 *)(b + x.rel); if (t - f >= 700) { if (n == cap) return -1; o[n++] = t; return n; } } if (x.stop && x.op != 0xE9 && x.op != 0xEB) return n; i += x.len; } return -1; }
static int ends_pair(sig_read rd, void *u, u64 f, u64 g) { u64 a[24], b[25]; int m = calls_of(rd, u, g, b, 25); if (m < 1 || f == g) return 0; if (m <= 2 && b[0] == f) return 1; int n = calls_of(rd, u, f, a, 24); return n > 0 && m == n + 1 && !memcmp(a, b, (size_t)n * 8); }
static int two_ends(u64 vt) { static struct { u64 vt; int at; } c[256]; u32 h = (u32)(vt >> 3) & 255; if (c[h].vt == vt) return c[h].at; int at = -1; u64 t[17]; if (!plat_code_read((void *)vt, t, sizeof t)) for (int i = 0; i < 16 && at < 0; i++) { if (t[i] - pe_game_at >= pe_game_n) break; cbuf w = { { { 0 } }, 0 }; if (t[i + 1] - pe_game_at < pe_game_n && ends_pair(rd_code, &w, t[i], t[i + 1])) at = i; } c[h].vt = 0; c[h].at = at; __sync_synchronize(); c[h].vt = vt; return at; }
int pe_pair(u64 vt) { return two_ends(vt); }
static u64 entry(u64 obj, s32 off, u64 to) { u64 vt = 0, v = 0; if (off < 0 || off & 7 || off > 0x4000 || obj < 0x10000 || obj >> 47 || plat_code_read((void *)obj, &vt, 8) || vt - pe_game_at >= pe_game_n || plat_code_read((void *)(vt + (u64)off), &v, 8) || v != to) return to; int k = two_ends(vt); if (k < 0 && pu_isobj(obj)) k = 0; if (k >= 0 && off / 8 > k && !plat_code_read((void *)(vt + (u64)off + 8), &v, 8) && v - pe_game_at < pe_game_n) return v; return to; }
static int swapped(site *s, const u8 *b, const hk_ins *x, pe_regs *r) {
  int bs, rex = b[x->rex], g = (b[x->modrm] >> 3 & 7) | (rex & 4 ? 8 : 0); u64 nx = s->at + s->len, a = place_of(b, x, r, nx, &bs), v = r->reg[g], old = 0; if (a - (u64)pe_g.base < pe_g.size) { a = var_((u32)(a - (u64)pe_g.base)); if (!a) { if (x->op == 0x87) r->reg[g] = 0; r->rip = nx; return 1; } }
  if (!pe_at(a) && pe_at(v) && !plat_code_read((void *)a, &old, 8) && (old = pu_thru(old)) - pe_game_at < pe_game_n) { void *w = pe_to_mod(v, 0); static int told; if (w) { v = (u64)w; if (told++ < 8) pe_log("a plugin put its own function in the place of the game's +%llx, translated", (unsigned long long)(old - pe_game_at)); } }
  if (a - pe_game_at < pe_game_n) { if (!old) plat_code_read((void *)a, &old, 8); if (plat_code_write((void *)a, &v, 8)) pe_log("a plugin wanted to change the game at +%llx, which the console refused", (unsigned long long)(a - pe_game_at)); if (x->op == 0x87) r->reg[g] = old; } /* a table of functions: the console keeps those where plain writing isn't allowed */ else if (x->op == 0x87) r->reg[g] = __atomic_exchange_n((u64 *)a, v, __ATOMIC_SEQ_CST); else *(volatile u64 *)a = v; r->rip = nx; return 1;
}
static int called(site *s, pe_regs *r) {
  u8 b[16]; memcpy(b, (void *)s->at, 16); b[0] = s->was; hk_ins x; if (hk_dec(b, &x) < 0) return 0; if (s->off == SWAP) return swapped(s, b, &x, r); int m = b[x.modrm], rex = x.rex >= 0 ? b[x.rex] : 0, bs; u64 to, nx = s->at + s->len;
  if (m >> 6 == 3) to = r->reg[(m & 7) | (rex & 1 ? 8 : 0)]; else { u64 a = place_of(b, &x, r, nx, &bs); if (a - (u64)pe_g.base < pe_g.size) { a = ghost_data(a); if (!a) return 0; } to = *(volatile u64 *)a; }
  to = pu_thru(to);  if (to - (u64)pe_g.base < pe_g.size) { const gm_fun *f = fn_a((u32)(to - (u64)pe_g.base)); if (f) to = pe_game_at + f->b; } if (to - pe_game_at < pe_game_n) to = entry(r->reg[1], s->off, to); if (to == (u64)pe_x_guard) { to = r->reg[0]; if (to - pe_game_at < pe_game_n) to = entry(r->reg[1], s->off, to); } to = bridge(to, s->sig); if ((m >> 3 & 7) == 2) { r->reg[4] -= 8; *(u64 *)r->reg[4] = nx; } r->rip = to; return 1;
}
/* ---- the ghost ---- */
static u32 fifo[256], fn_, asks; static int have_exe = 1; static u8 **shad; static int lost; static struct { u32 pg; u8 *was; } snap[128]; static int nsnap;
enum { B_NONE, B_READ, B_MINE, B_DATA };                /* a stretch: not here, here to read, written by a plugin, variables (always handled) */
static int fetch(u32 b, u8 *to) { memset(to, 0, GB); u32 a = b * GB; if (pu_on()) return pu_code(a, to, GB); if (!have_exe) return -1; if (plat_exe(a, to, GB)) { have_exe = 0; pe_log("nobody here has the PC program, so plugins that search in it won't find anything. Add the game's .exe in MADHOUSE"); return -1; } asks++; return 0; }
static int show(u32 b) {
  u8 *at = pe_g.base + (u64)b * GB; if (gst[b] == B_READ || gst[b] == B_MINE) return 0; if (mmap(at, GB, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0) != at) return -1; fetch(b, at); mprotect(at, GB, PROT_READ); gst[b] = B_READ;
  for (int i = 0; i < 256; i++) { u32 o = fifo[fn_ & 255]; fifo[fn_++ & 255] = b; if (o && o != b && gst[o] == B_READ) { u8 *q = pe_g.base + (u64)o * GB; gst[o] = B_NONE; mmap(q, GB, PROT_NONE, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0); } break; } return 0;
}
static u64 ghost_data(u64 a) {
  u32 o = (u32)(a - (u64)pe_g.base), b = o / GB; u64 v = gst[b] == B_DATA ? var_(o) : 0; if (v) return v; if (gst[b] != B_DATA) { lock(); int r = show(b); unlock(); return r ? 0 : a; } lock(); if (!shad[b]) { u8 *p = mmap(0, GB + 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0); if (p == MAP_FAILED) { unlock(); return 0; } fetch(b, p); shad[b] = p; } unlock(); return (u64)shad[b] + o % GB;
}
int pe_unlock(u64 a, u64 n, int w) {
  if (!pe_g.on || a - (u64)pe_g.base >= pe_g.size) return -1; u32 o = (u32)(a - (u64)pe_g.base), e = o + (n ? (u32)n : 1); if (e > pe_g.size) e = pe_g.size; if (e - o > 0x100000) return 0;     /* "make everything writable": the first write opens what it needs */
  if (!w) return pe_commit(); lock(); for (u32 p = o & ~4095u; p < e; p += 4096) { u32 b = p / GB; if (gst[b] == B_DATA) continue; if (show(b)) break; gst[b] = B_MINE; int i = 0; while (i < nsnap && snap[i].pg != p) i++; if (i == nsnap) { if (nsnap == 128) { unlock(); pe_log("too many changes to the PC program"); return -1; } u8 *c = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0); if (c == MAP_FAILED) break; memcpy(c, pe_g.base + p, 4096); snap[nsnap].pg = p; snap[nsnap].was = c; __sync_synchronize(); nsnap++; } mprotect(pe_g.base + (u64)b * GB, GB, PROT_READ | PROT_WRITE); } unlock(); return 0;
}
/* ---- hooks ---- */
typedef struct { u32 a; u64 co, det; u8 was[14], jmp[14]; u8 *orig; int on, bad, seen; } hook; static hook hooks[1024]; static int nhook; static u32 odd[256]; static int nodd;
static u64 jump_to(const u8 *p) { if (*p == 0xE9) return (u64)p + 5 + (s64)*(s32 *)(p + 1); if (*p == 0xEB) return (u64)p + 2 + (s64)(int8_t)p[1]; if (p[0] == 0xFF && p[1] == 0x25) return *(u64 *)(p + 6 + (s64)*(s32 *)(p + 2)); if (p[0] == 0x48 && p[1] == 0xFF && p[2] == 0x25) return *(u64 *)(p + 7 + (s64)*(s32 *)(p + 3)); int B = p[0] == 0x49; if ((p[0] == 0x48 || B) && (p[1] & 0xF8) == 0xB8) { const u8 *q = p + 10 + (B && p[10] == 0x41); if (q[0] == 0xFF && (q[1] & 0xF8) == 0xE0) return *(u64 *)(p + 2); if (q[0] == 0x50 + (p[1] & 7) && q[1] == 0xC3) return *(u64 *)(p + 2); } return 0; }
static u64 follow(const u8 *p) { u64 t = 0; for (int i = 0; i < 8; i++) { u64 n = jump_to(p); if (!n) break; t = n; const pe_img *m = pe_at(t); if (m && !jump_to((u8 *)t)) break; if (!m) { int in = t - (u64)pe_g.base < pe_g.size; for (int k = 0; k < nmem && !in; k++) in = mem_[k].n && t - mem_[k].a < mem_[k].n; if (!in) break; } p = (u8 *)t; } return t; }
/* the plugin made itself a way to the original: the first PC instructions, then a jump behind them. Point it at the console's */
static int way_back(hook *h, const u8 *was) {
  cbuf cb_ = { { { 0 } }, 0 }; int c = 0; u64 f = (u64)pe_g.base + h->a; u8 *s = stub_new((u64)h->orig, both(fn_a(h->a)->sig, sig_of(rd_code, &cb_, h->co, 0, 1)), 0); if (!s) return 0; hk_ins fi; int first = hk_dec(was, &fi); if (first < 1) first = 1;
  for (int k = 0; k < nmem; k++) if (mem_[k].n && mem_[k].x) { u8 *a = (u8 *)mem_[k].a, *e = a + mem_[k].n; for (u8 *p = a + 5; p + 14 < e; p++) { u64 t = *p == 0xE9 ? jump_to(p) : p[0] == 0xFF && p[1] == 0x25 && (u64)(p + 6 + (s64)*(s32 *)(p + 2)) - (u64)a < mem_[k].n - 8 ? jump_to(p) : 0; if (t <= f || t > f + 40) continue; int n = (int)(t - f); for (int j = n; j < n + 48 && p - j >= a; j++) { int same = fi.rel || fi.rip ? !memcmp(p - j, was, fi.rel ? 1 : fi.rip) : !memcmp(p - j, was, first); if (same) { hk_jump(p - j, (u64)s); c++; break; } } } } return c;
}
static void hook_set(u32 a, u64 det, const u8 *was) {
  hook *h = 0; for (int i = 0; i < nhook && !h; i++) if (hooks[i].a == a) h = hooks + i; const gm_fun *f = fn_a(a); if (!h) { if (nhook == 1024) return; h = hooks + nhook++; memset(h, 0, sizeof *h); h->a = a; h->co = pe_game_at + f->b; } h->seen = 1; if (h->bad || (h->on && h->det == det)) return;
  if (!h->orig) { u8 b[256], t[160]; int used = 0; u8 *room; if (plat_code_read((void *)h->co, b, sizeof b)) goto no; lock(); room = sroom + 160 < send_ ? sroom : 0; if (room) sroom += 160; unlock(); if (!room || hk_move(b, sizeof b, h->co, t, sizeof t, (u64)room, &used) < 0) goto no; memcpy(room, t, used); memcpy(h->was, b, 14); h->orig = room; }
  { u8 *s = pe_to_mod(det, f->sig); if (!s) goto no; stub *q = (stub *)(s + 24); unsigned d = sig_mod(det); for (int i = 0; i < 8; i++) { unsigned g = q->sig; sig_put(&g, i, sig_kind(d, i)); q->sig = g; } int w = way_back(h, was); hk_jump(h->jmp, (u64)s); if (plat_code_write((void *)h->co, h->jmp, 14)) goto no; h->det = det; h->on = 1; pe_log("PC function +%x is +%x here (%d%% sure): the plugin now stands in front of it%s", a, f->b, f->sure, w ? "" : ", without a way back to the original"); return; }
no: h->bad = 1; pe_log("PC function +%x: found here, but it can't be stood in front of", a);
}
int pe_commit(void) {
  static volatile int busy_; if (__sync_lock_test_and_set(&busy_, 1)) return 0; for (int i = 0; i < nhook; i++) hooks[i].seen = 0;
  for (int i = 0; i < nsnap; i++) { u32 pg = snap[i].pg; const u8 *w = snap[i].was, *n = pe_g.base + pg; for (u32 o = 0; o < 4096;) { if (w[o] == n[o]) { o++; continue; } u32 a = pg + o; const gm_sec *s = sec(a); u32 st = 0; const gm_fun *f = 0; for (u32 k = 0; k < 6 && k <= o && !f; k++) { f = fn_a(a - k); if (f) st = a - k; }
      if (!f && s && s->flags >> 29 & 1) { for (u32 k = 1; k < 6 && !f; k++) if (fn_a(a + k)) { f = fn_a(a + k); st = a + k; } if (f && n[o] == 0xE9 && a + 5 == st) { o += 5; continue; } f = 0; }     /* room in front of a function that a short jump uses */
      if (f) { u64 t = follow(pe_g.base + st); if (pe_at(t)) { hook_set(st, t, w + (st - pg)); o = st - pg + 16; continue; } }
      if (!f && s && !(s->flags >> 29 & 1)) { u64 v = var_(a); if (v) { u8 c = n[o]; plat_code_write((void *)v, &c, 1); o++; continue; } }
      u32 z = o; while (z < 4096 && z < o + 16 && w[z] != n[z]) z++; int k = 0; while (k < nodd && odd[k] != a) k++; if (k == nodd && nodd < 256) { odd[nodd++] = a; const gm_fun *q = fn_in(a); u64 t = follow(n + o); if (pe_at(t) || f) lost++; if (pe_at(t) || f) pe_log("the plugin wants PC function +%x, which has no partner in this game's map", a); else pe_log("the plugin rewrote %u bytes of PC code at +%x%s. Changes inside a function can't be carried over yet", z - o, a, q ? "" : " (unknown)"); } o = z > o ? z : o + 1; } }
  for (int i = 0; i < nhook; i++) if (hooks[i].on && !hooks[i].seen) { plat_code_write((void *)hooks[i].co, hooks[i].was, 14); hooks[i].on = 0; pe_log("PC function +%x: the plugin stepped aside", hooks[i].a); }
  __sync_lock_release(&busy_); return 0;
}
/* ---- when something touches the ghost ---- */
static u8 *scr; static volatile u32 scn; typedef struct { u64 back, by; int regs; } strn; static strn str_[1024];
static u8 nowhere_[1024], zeros_[512]; static int wrote_base(const u8 *p, const hk_ins *x, int base) { int rex = x->rex >= 0 ? p[x->rex] : 0, rg = (p[x->modrm] >> 3 & 7) | (rex & 4 ? 8 : 0), op = x->op, w = 0; if (x->vex >= 0) return 0; if (!x->map) w = op == 0x8B || op == 0x8A || op == 0x63 || op == 0x69 || op == 0x6B || (op < 0x38 && ((op & 7) == 2 || (op & 7) == 3)); else if (x->map == 1) w = (op >= 0x40 && op < 0x50) || op == 0xAF || op == 0xB6 || op == 0xB7 || op == 0xBE || op == 0xBF || op == 0xBC || op == 0xBD || op == 0xB8; return rg != base ? 0 : w ? 1 : -1; }
static int elsewhere(u64 fa, pe_regs *r) {                 /* the same instruction, on the place where the console keeps it */
  u8 c[16]; memcpy(c, (void *)r->rip, 16); hk_ins x; site *s = site_at(r->rip); if (s) c[0] = s->was; if (hk_dec(c, &x) < 0) return 0; u64 nx = r->rip + x.len; u32 k = __sync_fetch_and_add(&scn, 1) & 1023; u8 *o = scr + k * 64; int n = 0;
  if (x.modrm < 0) { int op = x.op; if (x.map || !(op == 0xA4 || op == 0xA5 || op == 0xAA || op == 0xAB || op == 0xAC || op == 0xAD || op == 0xA6 || op == 0xA7 || op == 0xAE || op == 0xAF)) return 0; int g = fa - r->reg[6] < 64 && op != 0xAA && op != 0xAB && op != 0xAE && op != 0xAF ? 6 : 7; u64 t = ghost_data(fa); if (!t) return 0; str_[k] = (strn){ nx, t - fa, g }; r->reg[g] += t - fa; memcpy(o, c, x.len); o[x.len] = 0xF4; r->rip = (u64)o; return 1; }
  int b; u64 a = place_of(c, &x, r, nx, &b); if (a - (u64)pe_g.base >= pe_g.size && fa - a < 64) a = fa; if (a - (u64)pe_g.base >= pe_g.size || b < 0) return 0; u64 t = 0; if (pu_on() && !var_((u32)(a - (u64)pe_g.base)) && r->reg[b] - (u64)pe_g.base < pe_g.size) { int m = c[x.modrm], rm = m & 7, ix = rm == 4 && (c[x.modrm + 1] >> 3 & 7) != 4, W = x.rex >= 0 && c[x.rex] & 8; sig_use u; sig_uses(c, &x, &u); if (x.vex < 0 && !x.map && (x.op == 0x8B || x.op == 0x3B || x.op == 0x39 || x.op == 0x63 || x.op == 0x83)) t = pu_guess(r->rip, (u32)(a - (u64)pe_g.base), (u32)(r->reg[b] - (u64)pe_g.base), u.mdisp, W && x.op != 0x63 ? 8 : 4, ix); } if (!t) t = ghost_data(a); if (!t) return 0; int w = wrote_base(c, &x, b); if (w < 0 || x.rel || x.stop) return 0; u64 old = r->reg[b]; r->reg[b] += t - a;
  if (b == 4) return 0; nowhere_[k] = (u8)(b + 1); memcpy(o, c, x.len); n = x.len; if (!w) { o[n++] = 0x48 | (b > 7); o[n++] = 0xB8 | (b & 7); memcpy(o + n, &old, 8); n += 8; } hk_jump(o + n, nx); r->rip = (u64)o; return 1;
}
/* 1: go on with these registers */
static int handle(int sig, u64 fa, pe_regs *r) {
  if (r->rip - (u64)scr < 65536) { u32 k = (u32)(r->rip - (u64)scr) / 64; if (*(u8 *)r->rip == 0xF4 && str_[k].back) { r->reg[str_[k].regs] -= str_[k].by; r->rip = str_[k].back; str_[k].back = 0; return 1; }
    if (nowhere_[k] && *(u8 *)r->rip != 0xF4 && sig != SIGILL) { static int told; if (!told++) pe_log("a plugin reads past the end of what the game has. It gets zeros there"); r->reg[nowhere_[k] - 1] += (u64)zeros_ + 192 - fa; nowhere_[k] = 0; return 1; } }     /* a search through all of it: nothing to find here */
  site *s = pe_at(r->rip) ? site_at(r->rip) : 0; if (s && *(u8 *)r->rip == 0xF4 && called(s, r)) return 1; u64 g = (u64)pe_g.base;
  if (pe_g.on && r->rip - g < pe_g.size) { u32 a = (u32)(r->rip - g); const gm_fun *f = fn_a(a); if (f) { r->rip = pe_bridge(pe_game_at + f->b); return 1; } if (pu_on()) { int own = 0; u64 t = pu_call(a, r->reg[1], r->reg[2], &own); if (t) { r->rip = own ? t : pe_bridge(t); return 1; } }
    static u32 told[64]; static int nt; int k = 0; while (k < nt && told[k] != a) k++; if (k == nt && nt < 64) { told[nt++] = a; lost++; const gm_fun *q = fn_in(a); if (q && a - q->a < 40) pe_log("the plugin went into the middle of PC function +%x", q->a); else pe_log("the plugin called PC function +%x, which has no partner in this game's map. It gets 0 back", a); } r->rip = *(u64 *)r->reg[4]; r->reg[4] += 8; r->reg[0] = 0; return 1; }
  if (pe_g.on && fa - g < pe_g.size) { u32 b = (u32)(fa - g) / GB; if (gst[b] == B_DATA) { if (elsewhere(fa, r)) return 1; } else if (gst[b] == B_NONE) { lock(); int k = show(b); unlock(); if (!k) return 1; } else if (gst[b] == B_READ) { pe_unlock(fa, 16, 1); return 1; } else return 1; }
  (void)sig; return 0;
}
/* ---- signals: where this system keeps the registers is learned by faulting once on purpose ---- */
static struct { u32 reg[16], rip, xmm[16]; int ok; } SL; static pe_regs pin; static u64 psp; static struct sigaction old_[32]; static int xm;
static u32 find8(const u8 *c, u64 v, u32 to) { for (u32 i = 8; i < to; i += 8) if (*(u64 *)(c + i) == v) return i; return 0; }
static void learn(u8 *c) {
  u32 ip = find8(c, (u64)pe_x_probe_at, 0x400); if (!ip) return; SL.rip = ip; for (int i = 0; i < 16; i++) { SL.reg[i] = i == 4 ? find8(c, psp, 0x400) : find8(c, pin.reg[i], 0x400); if (!SL.reg[i]) return; } SL.ok = 1; xm = 1; for (int i = 0; i < 16 && xm; i++) { SL.xmm[i] = find8(c, pin.xmm[i].lo, 0xA00); if (!SL.xmm[i] || *(u64 *)(c + SL.xmm[i] + 8) != pin.xmm[i].hi) xm = 0; }
}
static void take(const u8 *c, pe_regs *r) { for (int i = 0; i < 16; i++) { r->reg[i] = *(u64 *)(c + SL.reg[i]); if (xm) memcpy(&r->xmm[i], c + SL.xmm[i], 16); } r->rip = *(u64 *)(c + SL.rip); }
static void give(u8 *c, const pe_regs *r) { for (int i = 0; i < 16; i++) { *(u64 *)(c + SL.reg[i]) = r->reg[i]; if (xm) memcpy(c + SL.xmm[i], &r->xmm[i], 16); } *(u64 *)(c + SL.rip) = r->rip; }
int pe_try(void (*fn)(void *), void *u) { pe_thr *t = pe_me(); void *b[5], **was = t->safe; volatile int why = 0; int nest = t->nested; void *land = t->landing; if (!__builtin_setjmp(b)) { t->safe = b; fn(u); } else { t = pe_me(); why = t->asking ? t->asking : 1; t->asking = 0; t->nested = nest; t->landing = land; } t->safe = was; return why; }
int pe_pull(int why) { pe_thr *t = pe_me(); if (!t->safe) return 0; t->asking = why; __builtin_longjmp(t->safe, 1); }
void pe_bail(void) { pe_pull(2); } static __attribute__((noreturn)) void out_here(void) { pe_pull(1); __builtin_trap(); }
static __attribute__((noreturn)) void die_here(void) { pe_thr *t = pe_me(); t->done = 1; pthread_exit(0); }
static void on_sig(int sig, siginfo_t *si, void *uc) {
  u8 *c = uc; if (!SL.ok) { if (find8(c, (u64)pe_x_probe_at, 0x400)) { learn(c); u32 ip = find8(c, (u64)pe_x_probe_at, 0x400); *(u64 *)(c + ip) += 1; return; } goto pass; }
  { pe_regs r; take(c, &r); u64 fa = sig == SIGSEGV || sig == SIGBUS ? (u64)si->si_addr : 0; if (handle(sig, fa, &r)) { give(c, &r); return; }
    const pe_img *m = pe_at(r.rip); int copy = !m && tk_get(); if (m || copy) { u32 code = sig == SIGILL ? 0xC000001Du : sig == SIGFPE ? 0xC0000094u : 0xC0000005u; if (m && pe_fault(code, fa, 0, &r)) { give(c, &r); return; }
      pe_thr *t = tk_get(); if (m) { ((pe_img *)m)->up = -1; pe_log("%s stopped at +%llx (reading or writing %llx)", m->name, (unsigned long long)(r.rip - (u64)m->base), (unsigned long long)fa); box_say("A PC plugin made a mistake and was stopped. The report has the details."); } if (m && t && t->safe) { ((pe_img *)m)->up = -1; r.reg[4] = (r.reg[4] & ~15ull) - 8; r.rip = (u64)out_here; give(c, &r); return; } if (m && t && t->own) { r.reg[4] = (r.reg[4] & ~15ull) - 8; r.rip = (u64)die_here; give(c, &r); return; } } }
pass: { struct sigaction *o = &old_[sig & 31]; if (o->sa_flags & SA_SIGINFO && o->sa_sigaction) o->sa_sigaction(sig, si, uc); else if (o->sa_handler != SIG_DFL && o->sa_handler != SIG_IGN) o->sa_handler(sig); else sigaction(sig, o, 0); }
}
static int signals(void) {
  static const int S[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE }; struct sigaction a; memset(&a, 0, sizeof a); a.sa_sigaction = on_sig; a.sa_flags = SA_SIGINFO | SA_NODEFER | SA_RESTART; sigemptyset(&a.sa_mask); for (int i = 0; i < 4; i++) if (sigaction(S[i], &a, &old_[S[i]])) return -1;
  for (int i = 0; i < 16; i++) { pin.reg[i] = 0x5A17000000000000ull + i * 0x1111; pin.xmm[i].lo = 0x5A18000000000000ull + i * 0x1111; pin.xmm[i].hi = ~pin.xmm[i].lo; } pe_x_probe(&pin, 0, &psp); return SL.ok ? 0 : -1;
}
/* ---- a net under the game ----
 * With a second player some games reach for things only the first one has, and go down on the empty pointer. While split screen is
 * on, such a read or write goes to a blank page instead, and a call to nowhere returns nothing. Anything else is a crash as always */
static u8 *net_pg; static u64 net_g, net_z; static volatile int net_up; static volatile u32 net_n; static u32 net_at[24]; static volatile u32 net_k; static struct sigaction net_was[2];
static int net_base(const u8 *p, const pe_regs *r, u64 *v) {       /* the register an instruction's address starts from */
  int rex = 0, b3 = 0, x3 = 0, op = 0, vex = 0; for (int i = 0; i < 6 && (*p == 0x66 || *p == 0xF2 || *p == 0xF3 || *p == 0xF0); i++) p++; if (*p == 0x64 || *p == 0x65 || *p == 0x67) return -1; if ((*p & 0xF0) == 0x40) { rex = *p++; b3 = (rex & 1) << 3; x3 = (rex & 2) << 2; }
  if (!rex && *p == 0xC5) { p += 2; vex = 1; } else if (!rex && *p == 0xC4) { b3 = p[1] & 0x20 ? 0 : 8; x3 = p[1] & 0x40 ? 0 : 8; p += 3; vex = 1; } else if (!rex && *p == 0x62) { b3 = p[1] & 0x20 ? 0 : 8; x3 = p[1] & 0x40 ? 0 : 8; p += 4; vex = 1; }
  op = *p++; if (!vex && op == 0x0F) { op = *p++; if (op == 0x38 || op == 0x3A) p++; } else if (!vex && ((op & 0xF0) == 0x50 || (op & 0xF0) == 0x70 || (op >= 0xA0 && op < 0xC0) || (op & 0xC4) == 0x04 || op == 0xE8 || op == 0xE9 || op == 0xEB)) { if (op == 0xA4 || op == 0xA5) { *v = r->reg[6] < 0x10000 ? r->reg[6] : r->reg[7]; return r->reg[6] < 0x10000 ? 6 : 7; } if (op == 0xAA || op == 0xAB) { *v = r->reg[7]; return 7; } return -1; }
  int md = *p >> 6, rm = *p & 7; if (md == 3) return -1; if (rm == 4) { int s = p[1], bs = (s & 7) | b3, ix = (s >> 3 & 7) | x3; if ((s & 7) == 5 && !md) bs = -1; if (bs >= 0 && r->reg[bs] < 0x10000) { *v = r->reg[bs]; return bs; } if (ix != 4 && bs < 0) { *v = r->reg[ix]; return ix; } return -1; }
  if (rm == 5 && !md) return -1; *v = r->reg[rm | b3]; return rm | b3;
}
static void net_sig(int sig, siginfo_t *si, void *uc) {
  u8 *c = uc; if (net_up && net_n < 20000) { pe_regs r; take(c, &r); u64 fa = (u64)si->si_addr, ip = r.rip;
    if (ip < 0x10000 && r.reg[4] > 0x10000) { u64 to = *(u64 *)r.reg[4]; if (to - net_g < net_z) { r.rip = to; r.reg[4] += 8; r.reg[0] = 0; net_n++; u32 a = (u32)(to - net_g), q = 0; while (q < net_k && net_at[q] != a) q++; if (q == net_k && net_k < 24) net_at[net_k++] = a; give(c, &r); return; } }
    else if (ip - net_g < net_z && fa < 0x20000) { u8 b[24]; u64 v; if (!plat_code_read((void *)ip, b, sizeof b)) { int k = net_base(b, &r, &v); if (k >= 0 && k != 4 && v < 0x10000) { r.reg[k] = (u64)net_pg + 0x10000 + v; net_n++; u32 a = (u32)(ip - net_g); if (net_k < 24) { u32 q = 0; while (q < net_k && net_at[q] != a) q++; if (q == net_k) net_at[net_k++] = a; } give(c, &r); return; } } } }
  struct sigaction *o = &net_was[sig == SIGBUS]; if (o->sa_flags & SA_SIGINFO && o->sa_sigaction) o->sa_sigaction(sig, si, uc); else if (o->sa_handler != SIG_DFL && o->sa_handler != SIG_IGN) o->sa_handler(sig); else sigaction(sig, o, 0);
}
int pe_net(int on, void *game, u64 n) {
  static int set; if (!on) { net_up = 0; return 0; } if (!SL.ok) { static const int S[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE }; struct sigaction w[4]; for (int i = 0; i < 4; i++) sigaction(S[i], 0, &w[i]); int r = signals(); for (int i = 0; i < 4; i++) sigaction(S[i], &w[i], 0); if (r) return -1; }
  if (!net_pg) { net_pg = mmap(0, 0x50000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0); if (net_pg == MAP_FAILED) { net_pg = 0; return -1; } } net_g = (u64)game; net_z = n;
  if (!set) { struct sigaction a; memset(&a, 0, sizeof a); a.sa_sigaction = net_sig; a.sa_flags = SA_SIGINFO | SA_NODEFER | SA_RESTART; sigemptyset(&a.sa_mask); if (sigaction(SIGSEGV, &a, &net_was[0]) || sigaction(SIGBUS, &a, &net_was[1])) return -1; set = 1; }
  net_up = 1; return 0;
}
u32 pe_net_said(u32 i) { return i < net_k ? net_at[i] : ~0u; }
/* ---- start ---- */
static int map_in(size_t gn) {
  size_t n = 0; u8 *d = (u8 *)plat_get("game.map", &n); if (!d) pu_start((u8 *)pe_game_at, &d, &n); gm_head *h = (gm_head *)d; if (!d) { char *t = (char *)plat_get("profile.txt", 0); int ue = t && strstr(t, "unreal 1"); pe_log(!t ? "MADHOUSE hasn't read this game's program yet, so plugins can start, but not reach the game. Close the game and start it again" : ue ? "plugins can start, but not reach the game itself" : "this game has no map yet. Plugins can start, but they won't reach the game itself. Add the game's PC program in MADHOUSE to make one"); free(t); return -1; }
  if (n < sizeof *h || memcmp(h->m, "MHGM", 4) || h->ver != GM_VER || h->ns > 32 || h->nc > 64 || sizeof *h + h->ns * (u64)sizeof(gm_sec) + h->nc * (u64)sizeof(gm_chk) + h->nf * (u64)sizeof(gm_fun) + h->nv * (u64)sizeof(gm_var) > n || h->size > 0xE0000000u) { pe_log("this game's map is damaged or from another version of MADHOUSE. Make it again"); free(d); return -1; }
  const gm_chk *c = (gm_chk *)((gm_sec *)(h + 1) + h->ns); int same = 0; for (u32 i = 0; i < h->nc; i++) { u8 b[8]; same += c[i].at < gn && !plat_code_read((void *)(pe_game_at + c[i].at), b, 8) && !memcmp(b, c[i].b, 8); } if (!pu_on() && (!h->nc || same * 10 < (int)h->nc * 9)) { pe_log("this game's map is for another version of the game (%d of %u places match)", same, h->nc); free(d); return -1; }
  M.s = (gm_sec *)(h + 1); M.f = (gm_fun *)(c + h->nc); M.v = (gm_var *)(M.f + h->nf); M.byb = malloc((h->nf + 1) * 4ull); if (!M.byb) return -1; for (u32 i = 0; i < h->nf; i++) M.byb[i] = i; qsort(M.byb, h->nf, 4, cmpb); M.h = h;
  u32 z = (h->size + GB - 1) & ~(GB - 1); if (pu_on()) z = 0x20000000;     /* fixed addresses of any PC build fall inside */ u64 nr = 0x100000, all = nr + z + GB; u8 *w = (u8 *)(h->base > nr ? h->base - nr : 0), *p = plat_reserve(w, all); if (!p) p = plat_reserve(0, all); if (!p) { pe_log("no room for the PC program's addresses"); M.h = 0; return -1; } p = (u8 *)(((u64)p + 0xFFFF) & ~0xFFFFull); near_a = (u64)p; near_n = nr; pe_g.base = p + nr; pe_g.size = z; pe_g.pref = h->base;
  gst = calloc(z / GB + 1, 1); shad = calloc(z / GB + 1, 8); if (!gst || !shad) return -1; for (u32 i = 0; i < h->ns; i++) if (M.s[i].flags >> 31 & 1) for (u32 b = M.s[i].va / GB; b <= (M.s[i].va + M.s[i].n - 1) / GB && b < z / GB; b++) gst[b] = B_DATA; if (pu_on()) for (u32 b = h->size / GB; b < z / GB; b++) gst[b] = B_DATA; pe_g.on = 1; pu_ready();
  u8 *q = mmap(pe_g.base, GB, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0); if (q == pe_g.base && (fetch(0, q) || pu_on())) { memcpy(q, "MZ", 2); *(u32 *)(q + 60) = 128; u8 *e = q + 128; memcpy(e, "PE\0\0\x64\x86", 6); *(u16 *)(e + 6) = (u16)h->ns; *(u32 *)(e + 8) = h->stamp; *(u16 *)(e + 20) = 240; u8 *o = e + 24; *(u16 *)o = 0x20B; *(u32 *)(o + 16) = h->entry; *(u64 *)(o + 24) = (u64)pe_g.base; *(u32 *)(o + 56) = h->size; *(u32 *)(o + 60) = 1024; if (pu_on()) { *(u32 *)(o + 32) = 4096; *(u32 *)(o + 36) = 512; *(u16 *)(o + 48) = 6; *(u16 *)(o + 68) = 2; *(u32 *)(o + 108) = 16; *(u32 *)(o + 120) = PU_IMP; *(u32 *)(o + 124) = 40; } for (u32 i = 0; i < h->ns; i++) { u8 *s = o + 240 + i * 40; memcpy(s, M.s[i].name, 8); *(u32 *)(s + 8) = M.s[i].n; *(u32 *)(s + 12) = M.s[i].va; *(u32 *)(s + 36) = M.s[i].flags; } } if (gst[0] != B_DATA) { mprotect(q, GB, PROT_READ); gst[0] = B_MINE; }
  pe_log("map of %s: %u functions, %u variables, %d of %u places match%s", h->pc, h->nf, h->nv, same, h->nc, (u64)pe_g.base == h->base ? "" : ", at another address than on a PC"); return 0;
}
static char found[PE_IMGS][200]; static int nfound; typedef struct { const char *at; int deep; } walk_;
static void see(void *u, const char *n, int dir) { walk_ *w = u; char p[200]; if (snprintf(p, sizeof p, "%s/%s", w->at, n) >= (int)sizeof p) return; if (dir) { if (w->deep < 4) { walk_ d = { p, w->deep + 1 }; plat_list(p, see, &d); } return; } const char *x = strrchr(n, '.'); if (nfound < PE_IMGS && x && (!strcasecmp(x, ".asi") || !strcasecmp(x, ".addon64") || !strcasecmp(x, ".addon"))) strcpy(found[nfound++], p); }
static void see_dll(void *u, const char *n, int dir) { walk_ *w = u; char p[200]; if (snprintf(p, sizeof p, "%s/%s", w->at, n) >= (int)sizeof p) return; if (dir) { int was = nfound; for (int i = 0; i < nfound; i++) if (!strncasecmp(found[i], p, strlen(p)) && found[i][strlen(p)] == '/') was = -1; if (was >= 0 && w->deep < 4) { walk_ d = { p, w->deep + 1 }; plat_list(p, see_dll, &d); } return; } const char *x = strrchr(n, '.'); if (nfound < PE_IMGS && x && !strcasecmp(x, ".dll")) strcpy(found[nfound++], p); }
/* what really happened, for the player and for reports */
void pw_keys(void); void pw_files(void); static void *status(void *u) { (void)u; char was[3000] = ""; for (int t = 0;; t++) { for (int i = t < 6 ? 1 : 5; i--;) { sleep(3); pw_keys(); pw_files(); } char o[3000]; size_t z = 0; int on = 0, no = 0; for (int i = 0; i < nhook; i++) { on += hooks[i].on; no += hooks[i].bad; } for (int i = 0; i < pe_nimg && z < 2500; i++) z += (size_t)snprintf(o + z, sizeof o - z, "%s|%s\n", pe_imgs[i].name, pe_imgs[i].up > 0 ? "running" : pe_imgs[i].up < 0 ? "stopped by a mistake of its own" : "loaded, but it said no"); z += (size_t)snprintf(o + z, sizeof o - z, "*|%d game functions taken over, %d couldn't be, %d places without a partner\n", on, no, lost); if (strcmp(o, was)) { strcpy(was, o); plat_put("files/pc-status.txt", o, z); } } return 0; }
static int cmps(const void *a, const void *b) { return strcasecmp(a, b); }
/* a library starts before what needs it. Answers whether the one asked for runs */
int pe_attach_from(int n0) { int up = 0; for (;;) { pe_img *b = 0; for (int i = n0; i < pe_nimg; i++) if (!pe_imgs[i].tried && (!b || pe_imgs[i].ord < b->ord)) b = pe_imgs + i; if (!b) break; b->tried = 1; int r = pe_attach(b); if (b == pe_imgs + n0) up = r; } return up; }
extern __typeof__(u4_any) u4_any __attribute__((weak)); static volatile int up_; int pe_state(void) { return up_; }
static int start_(u8 *game, size_t gn, const char *dir) {
  if (tk_ok++) return -1; pe_game_at = (u64)game; pe_game_n = gn; walk_ w = { dir, 0 }; plat_list(dir, see, &w); plat_list(dir, see_dll, &w); if (!nfound && !(u4_any && u4_any())) { up_ = -1; return -1; } qsort(found, nfound, sizeof *found, cmps);
  sroom = plat_exec(0, 0x80000); if (!sroom) { pe_log("this game doesn't let new code in"); return -2; } send_ = sroom + 0x70000; scr = send_; if (signals()) { pe_log("this system doesn't let faults be handled, so Windows plugins can't run"); return -3; } map_in(gn); if (!near_n) { u8 *r = plat_reserve(0, 0x210000); if (r) { near_a = ((u64)r + 0xFFFF) & ~0xFFFFull; near_n = 0x200000; } } peb_fill(); if (plat_gs(0)) { pe_log("the gs register can't be set here"); return -4; } pe_me();
  int up = 0; for (int i = 0; i < nfound; i++) { if (pe_named(found[i])) continue; int n0 = pe_nimg; pe_img *m = pe_load(found[i]); if (!m) continue; up += pe_attach_from(n0); } pe_commit(); { pthread_t t; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 1 << 17); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED); pthread_create(&t, &a, status, 0); } return up || !nfound ? 0 : -5;
}
int pe_start(u8 *game, size_t gn, const char *dir) { int r = start_(game, gn, dir); if (!up_) up_ = r && r != -5 ? -1 : 1; return r; }

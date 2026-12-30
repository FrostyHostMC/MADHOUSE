/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
#include "automap.h"
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../pe/sig.h"
#include "../pe/gmap.h"
#include <fcntl.h>
#include <setjmp.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
typedef uint8_t u8; typedef uint32_t u32; typedef uint64_t u64;
static __thread jmp_buf oom; static void *cal(size_t n, size_t z) { void *p = calloc(n ? n : 1, z); if (!p) longjmp(oom, 1); return p; }
static u32 r32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; } static u64 r64(const u8 *p) { u64 v; memcpy(&v, p, 8); return v; } static uint16_t r16(const u8 *p) { uint16_t v; memcpy(&v, p, 2); return v; }
typedef struct { u64 va, n, fn; const u8 *p; int x, w; } seg;
typedef struct { u32 at, n; } span;
typedef struct { u64 k; float w; } tok;                    /* a text or an odd number a function uses */
typedef struct { u32 va, end; span t, c, g; int m; float sure; int how; } fun;   /* m: its partner */
typedef struct { u64 slot, to; } ptr_;
typedef struct { u8 *map; size_t mn; seg s[24]; int ns, pe; u64 base; fun *f; int n; tok *t; size_t nt, ct; u32 *c; size_t nc, cc; u32 *g; size_t ng, cg; ptr_ *p; size_t np; span *by; u32 *byl; } img;
#define GROW(a, n, c) do { if ((n) >= (c)) { (c) = (c) * 2 + 4096; (a) = realloc((a), (c) * sizeof *(a)); if (!(a)) longjmp(oom, 1); } } while (0)
static u64 mix(u64 h) { h ^= h >> 33; h *= 0xff51afd7ed558ccdull; h ^= h >> 33; h *= 0xc4ceb9fe1a85ec53ull; return h ^ h >> 33; }
static const seg *sg(const img *m, u64 va) { for (int i = 0; i < m->ns; i++) if (va - m->s[i].va < m->s[i].n) return m->s + i; return 0; }
static const u8 *at(const img *m, u64 va, u64 n) { const seg *s = sg(m, va); return s && va - s->va + n <= s->fn ? s->p + (va - s->va) : 0; }
/* ---- one instruction: its length, and where its nearby address, jump or number sits */
typedef struct { int len, rip, rel, rsz, op, map, f2, f3, imm, isz, modrm, disp, base; } ins;   /* disp, base: [base + disp], a field of something */
static int dec(const u8 *p, int left, ins *x) {
  if (left < 16) return -1; memset(x, 0, sizeof *x); int i = 0, o16 = 0, w = 0, im = 0, mr = 0, map = 0, vex = 0;
  for (; i < 8; i++) { u8 b = p[i]; if (b == 0x66) o16 = 1; else if (b == 0xF2) x->f2 = 1; else if (b == 0xF3) x->f3 = 1; else if (!(b == 0x2E || b == 0x36 || b == 0x3E || b == 0x26 || b == 0x64 || b == 0x65 || b == 0xF0)) break; }
  if ((p[i] & 0xF0) == 0x40) w = p[i++] >> 3 & 1;
  if (p[i] == 0xC5) { vex = 1; map = 1; x->f3 = (p[i + 1] & 3) == 2; x->f2 = (p[i + 1] & 3) == 3; i += 2; } else if (p[i] == 0xC4) { vex = 1; map = p[i + 1] & 31; x->f3 = (p[i + 2] & 3) == 2; x->f2 = (p[i + 2] & 3) == 3; i += 3; if (map < 1 || map > 3) return -1; } else if (p[i] == 0x62) return -1;
  int op = p[i++]; if (!vex && op == 0x0F) { map = 1; op = p[i++]; if (op == 0x38) { map = 2; op = p[i++]; } else if (op == 0x3A) { map = 3; op = p[i++]; } } int z = o16 ? 2 : 4;
  if (map == 2) mr = 1; else if (map == 3) mr = im = 1;
  else if (map == 1) { if (!vex && op >= 0x80 && op <= 0x8F) { x->rel = i; x->rsz = 4; i += 4; goto done; } mr = !(op == 5 || op == 7 || op == 0x0B || op == 0x31 || op == 0xA2 || op == 0x77 || (op >= 0xC8 && op <= 0xCF) || op == 0xA0 || op == 0xA1 || op == 0xA8 || op == 0xA9 || (op >= 0x30 && op <= 0x37)); if ((op >= 0x70 && op <= 0x73) || op == 0xA4 || op == 0xAC || op == 0xBA || op == 0xC2 || (op >= 0xC4 && op <= 0xC6)) im = 1; }
  else if (op < 0x40) { int k = op & 7; if (k < 4) mr = 1; else if (k == 4) im = 1; else if (k == 5) im = z; else return -1; }
  else if (op < 0x60) { if (op < 0x50) return -1; } else if (op == 0x63) mr = 1; else if (op == 0x68) im = z; else if (op == 0x69) mr = 1, im = z; else if (op == 0x6A) im = 1; else if (op == 0x6B) mr = im = 1; else if (op < 0x70) { if (op < 0x6C) return -1; }
  else if (op < 0x80 || op == 0xEB || (op >= 0xE0 && op <= 0xE3)) { x->rel = i; x->rsz = 1; i++; goto done; }
  else if (op == 0x80 || op == 0x83) mr = im = 1; else if (op == 0x81) mr = 1, im = z; else if (op == 0x82) return -1; else if (op < 0x90) mr = 1; else if (op == 0x9A || op == 0xEA) return -1; else if (op < 0xA0) ;
  else if (op < 0xA4) im = 8; else if (op == 0xA8) im = 1; else if (op == 0xA9) im = z; else if (op < 0xB0) ; else if (op < 0xB8) im = 1; else if (op < 0xC0) im = w ? 8 : z; else if (op < 0xC2) mr = im = 1; else if (op == 0xC2) im = 2; else if (op == 0xC6) mr = im = 1; else if (op == 0xC7) mr = 1, im = z; else if (op == 0xC8) im = 3; else if (op == 0xCD) im = 1;
  else if (op >= 0xD0 && op < 0xD4) mr = 1; else if (op >= 0xD8 && op < 0xE0) mr = 1; else if (op == 0xE8 || op == 0xE9) { x->rel = i; x->rsz = 4; i += 4; goto done; } else if (op == 0xF6 || op == 0xF7) { mr = 1; if ((p[i] >> 3 & 7) < 2) im = op == 0xF6 ? 1 : z; } else if (op >= 0xFE) mr = 1;
  if (mr) { x->modrm = i; u8 q = p[i++]; int md = q >> 6, rm = q & 7; if (md != 3) { x->base = rm; if (rm == 4) { u8 s = p[i++]; x->base = s & 7; if (!md && (s & 7) == 5) i += 4; } else if (!md && rm == 5) { x->rip = i; i += 4; } if (md == 1) x->disp = (int8_t)p[i++]; else if (md == 2) { x->disp = (int32_t)r32(p + i); i += 4; } } }
  x->imm = i; x->isz = im; i += im;
done: x->op = op; x->map = map; x->len = i; return i > 15 ? -1 : i;
}
/* ---- reading the two kinds of program */
static int cmpf(const void *a, const void *b) { u32 x = ((const fun *)a)->va, y = ((const fun *)b)->va; return x < y ? -1 : x > y; } static int cmpp(const void *a, const void *b) { u64 x = ((const ptr_ *)a)->slot, y = ((const ptr_ *)b)->slot; return x < y ? -1 : x > y; }
static int fn_at(const img *m, u64 va) { int lo = 0, hi = m->n; while (lo < hi) { int k = (lo + hi) / 2; if (m->f[k].va <= va) lo = k + 1; else hi = k; } return lo && va < m->f[lo - 1].end ? lo - 1 : -1; }
static int fn_is(const img *m, u64 va) { int k = fn_at(m, va); return k >= 0 && m->f[k].va == va ? k : -1; }
static u64 ptr_at(const img *m, u64 va) { size_t lo = 0, hi = m->np; while (lo < hi) { size_t k = (lo + hi) / 2; if (m->p[k].slot < va) lo = k + 1; else hi = k; } return lo < m->np && m->p[lo].slot == va ? m->p[lo].to : 0; }
static void add_f(img *m, int *cap, u64 a, u64 e) { GROW(m->f, m->n, *cap); fun *f = m->f + m->n++; memset(f, 0, sizeof *f); f->va = (u32)a; f->end = (u32)e; f->m = -1; }
static int load_pe(img *m, char *err, int en) {
  const u8 *d = m->map; size_t n = m->mn; u32 pe = r32(d + 60); if (pe > n - 300 || memcmp(d + pe, "PE\0\0", 4) || r16(d + pe + 24) != 0x20B) { snprintf(err, en, "the PC file isn't a 64-bit Windows program"); return -1; } m->pe = 1; m->base = r64(d + pe + 48);
  int k = r16(d + pe + 6); const u8 *s = d + pe + 24 + r16(d + pe + 20); for (int i = 0; i < k && i < 24; i++, s += 40) { seg *g = m->s + m->ns++; g->va = r32(s + 12); g->n = r32(s + 8); u32 rs = r32(s + 16), ro = r32(s + 20); if (rs > g->n && g->n) rs = (u32)g->n; if (!g->n) g->n = rs; if ((u64)ro + rs > n) rs = 0; g->fn = rs; g->p = d + ro; g->x = r32(s + 36) >> 29 & 1; g->w = r32(s + 36) >> 31; }
  u32 pd = r32(d + pe + 136 + 24), pn = r32(d + pe + 136 + 28), rl = r32(d + pe + 136 + 40), rn = r32(d + pe + 136 + 44); const u8 *q = at(m, pd, pn); int cap = 0; if (!q || pn < 120) { snprintf(err, en, "the PC program has no function list. It may be packed or protected"); return -1; }
  for (u32 i = 0; i + 12 <= pn; i += 12) { u32 a = r32(q + i), e = r32(q + i + 4), u = r32(q + i + 8); if (!a || e <= a) continue; const u8 *ui = at(m, u & ~1u, 4); if (ui && ui[0] >> 3 & 4) { if (m->n) continue; } add_f(m, &cap, a, e); }   /* the rest of a split function isn't one of its own */
  const u8 *r = at(m, rl, rn); size_t cp = 0; for (u32 i = 0; r && i + 8 <= rn;) { u32 pg = r32(r + i), bz = r32(r + i + 4); if (bz < 8 || i + bz > rn) break; for (u32 j = 8; j + 2 <= bz; j += 2) { u32 v = r16(r + i + j); if (v >> 12 != 10) continue; const u8 *w = at(m, pg + (v & 4095), 8); if (!w) continue; GROW(m->p, m->np, cp); m->p[m->np].slot = pg + (v & 4095); m->p[m->np++].to = r64(w) - m->base; } i += bz; } return 0;
}
/* small functions that call nothing aren't in the list: whatever is called or pointed at outside every known one */
static int cmp8(const void *a, const void *b) { u64 x = *(const u64 *)a, y = *(const u64 *)b; return x < y ? -1 : x > y; }
static void leaves(img *m) {
  qsort(m->f, m->n, sizeof *m->f, cmpf); u64 *w = 0; size_t n = 0, c = 0; for (size_t i = 0; i < m->np; i++) { const seg *s = sg(m, m->p[i].to); if (s && s->x && fn_at(m, m->p[i].to) < 0) { GROW(w, n, c); w[n++] = m->p[i].to; } }
  for (int i = 0; i < m->n; i++) { const fun *f = m->f + i; const seg *s = sg(m, f->va); if (!s || f->va - s->va >= s->fn) continue; const u8 *p = s->p + (f->va - s->va); u64 left = s->fn - (f->va - s->va); u32 len = f->end - f->va; if (len > left) len = (u32)left; for (u32 o = 0; o < len;) { ins x; int l = dec(p + o, left - o > 64 ? 64 : (int)(left - o), &x); if (l < 0) { o++; continue; } u64 to = 0, nx = (u64)f->va + o + l; if (x.rel && x.rsz == 4 && x.map != 1) to = nx + (int64_t)(int32_t)r32(p + o + x.rel); else if (x.rip && !x.map && x.op == 0x8D) to = nx + (int64_t)(int32_t)r32(p + o + x.rip); if (to) { const seg *q = to >= s->va && to - s->va < s->fn ? s : sg(m, to); if (q && q->x && fn_at(m, to) < 0) { GROW(w, n, c); w[n++] = to; } } o += l; } }
  if (n) qsort(w, n, 8, cmp8); int have = m->n, cap = m->n; for (size_t i = 0; i < n; i++) { if (i && w[i] == w[i - 1]) continue; const seg *s = sg(m, w[i]); u64 e = s->va + s->fn; if (w[i] >= e) continue; int lo = 0, hi = have; while (lo < hi) { int z = (lo + hi) / 2; if (m->f[z].va <= w[i]) lo = z + 1; else hi = z; } if (lo < have && m->f[lo].va < e) e = m->f[lo].va; for (size_t k = i + 1; k < n; k++) if (w[k] != w[i]) { if (w[k] < e) e = w[k]; break; } if (e - w[i] > 4096) e = w[i] + 4096; const u8 *p = s->p + (w[i] - s->va); while (e > w[i] + 1 && (p[e - w[i] - 1] == 0xCC || p[e - w[i] - 1] == 0x90)) e--; fun *old = m->f; add_f(m, &cap, w[i], e); (void)old; } free(w); qsort(m->f, m->n, sizeof *m->f, cmpf);
}
/* a fake-signed program is the same ELF with its pieces moved: says where a piece of the file went; ~0: it's locked */
static u64 self_at(const u8 *d, size_t n, const u8 *e, u64 o) {
  if (e == d) return o; int k = r16(d + 24), pn = r16(e + 56), pz = r16(e + 54); u64 ph = r64(e + 32); for (int i = 0; i < k && 0x20 + i * 32ull + 32 <= n; i++) { const u8 *q = d + 0x20 + i * 32; u64 f = r64(q); if (!(f & 0x800)) continue; int id = (int)(f >> 20 & 0xFFF); if (id >= pn) continue; const u8 *p = e + ph + (u64)id * pz; u64 po = r64(p + 8), fz = r64(p + 32); if (o < po || o >= po + fz) continue; if (f & 10) return ~0ull; return r64(q + 8) + (o - po); } return ~0ull - 1;
}
static int load_elf(img *m, char *err, int en) {
  const u8 *d = m->map, *e_ = d; size_t n = m->mn; if (n > 0x1000 && r32(d) == 0x1D3D154F) { u64 h = 0x20 + r16(d + 24) * 32ull; if (h + 64 < n) e_ = d + h; } if (n < 0x1000 || memcmp(e_, "\x7f""ELF\2\1", 6)) { snprintf(err, en, "the console's program isn't decrypted"); return -1; } u64 ph = (u64)(e_ - d) + r64(e_ + 32), eh = 0, ehn = 0, dy = 0, dyn = 0, dl = 0, dln = 0; int k = r16(e_ + 56), pz = r16(e_ + 54); if (ph + (u64)k * pz > n) { snprintf(err, en, "the console's program is damaged"); return -1; }
  for (int i = 0; i < k; i++) { const u8 *q = d + ph + i * pz; u32 t = r32(q), f = r32(q + 4); u64 o = r64(q + 8), v = r64(q + 16), fz = r64(q + 32), mz = r64(q + 40); if (fz) { o = self_at(d, n, e_, o); if (o == ~0ull) { snprintf(err, en, "the console's program is still locked"); return -1; } } if (o > n) continue; if (o + fz > n) fz = n - o;
    if ((t == 1 || t == 0x61000010) && mz && m->ns < 24 && v < 0xF0000000u) { seg *g = m->s + m->ns++; g->va = v; g->n = mz; g->fn = fz; g->p = d + o; g->x = f & 1; g->w = f >> 1 & 1; } else if (t == 0x6474e550) { eh = v; ehn = fz; } else if (t == 2) { dy = o; dyn = fz; } else if (t == 0x61000000) { dl = o; dln = fz; } }
  int cap = 0; const u8 *h = eh ? at(m, eh, 12) : 0; if (h && h[0] == 1 && h[2] == 3 && h[3] == 0x3B) { u32 c = r32(h + 8); const u8 *t = at(m, eh + 12, (u64)c * 8); for (u32 i = 0; t && i < c; i++) { u64 a = eh + (int64_t)(int32_t)r32(t + i * 8), fd = eh + (int64_t)(int32_t)r32(t + i * 8 + 4); const u8 *e = at(m, fd, 24); if (!e || !sg(m, a) || !sg(m, a)->x) continue; u32 ln = r32(e + 12); if (ln) add_f(m, &cap, a, a + ln); } }
  (void)ehn; int fromtab = m->n;
  /* functions without an entry: whatever is called and starts after padding or a return */
  if (fromtab) qsort(m->f, m->n, sizeof *m->f, cmpf);
  for (int s = 0; s < m->ns; s++) { seg *g = m->s + s; if (!g->x) continue; u8 *seen = cal(g->fn / 8 + 1, 1); if (!seen) return -1; for (u64 i = 0; i + 16 < g->fn; i++) if (g->p[i] == 0xE8) { u64 to = g->va + i + 5 + (int64_t)(int32_t)r32(g->p + i + 1); if (to - g->va >= g->fn || (to & 15)) continue; const u8 *q = g->p + (to - g->va); if (q > g->p && q[-1] != 0xCC && q[-1] != 0x90 && q[-1] != 0xC3 && q[-1] != 0 && q[-1] != 0x0B) continue; seen[(to - g->va) >> 3] |= 1; }
    for (u64 i = 0; i + 16 < g->fn; i += 16) if (g->p[i] == 0x55 && g->p[i + 1] == 0x48 && g->p[i + 2] == 0x89 && g->p[i + 3] == 0xE5) seen[i >> 3] |= 1;
    int have = m->n; fun *old = m->f; u64 *nw = 0; size_t nn = 0, nc = 0; for (u64 i = 0; i + 16 < g->fn; i += 16) if (seen[i >> 3]) { m->f = old; m->n = have; if (have && fn_at(m, g->va + i) >= 0) continue; GROW(nw, nn, nc); nw[nn++] = g->va + i; }
    m->f = old; m->n = have; for (size_t i = 0; i < nn; i++) { u64 e = i + 1 < nn ? nw[i + 1] : g->va + g->fn; int lo = 0, hi = have; while (lo < hi) { int z = (lo + hi) / 2; if (m->f[z].va <= nw[i]) lo = z + 1; else hi = z; } if (lo < have && m->f[lo].va < e) e = m->f[lo].va; if (e - nw[i] > 60000) e = nw[i] + 60000; add_f(m, &cap, nw[i], e); } free(nw); free(seen); qsort(m->f, m->n, sizeof *m->f, cmpf); }
  /* pointers in data are filled in when the program starts; the list says with what */
  u64 ra = 0, rz = 0; for (u64 i = 0; i + 16 <= dyn && dy + i + 16 <= n; i += 16) { u64 t = r64(d + dy + i), v = r64(d + dy + i + 8); if (!t) break; if (t == 7 || t == 0x6100002F) ra = v; else if (t == 8 || t == 0x61000031) rz = v; } const u8 *r = 0; if (dl && ra + rz <= dln) r = d + dl + ra; else if (ra) r = at(m, ra, rz); size_t cp = 0;
  for (u64 i = 0; r && i + 24 <= rz; i += 24) if (r32(r + i + 8) == 8) { GROW(m->p, m->np, cp); m->p[m->np].slot = r64(r + i); m->p[m->np++].to = r64(r + i + 16); } return 0;
}
/* ---- what each function uses */
static int is_str(const img *m, u64 va, u64 *h) {
  const seg *s = sg(m, va); if (!s || s->x || va - s->va >= s->fn) return 0; const u8 *p = s->p + (va - s->va); u64 left = s->fn - (va - s->va); u64 k = 0, v = 0xcbf29ce484222325ull; while (k < left && k < 4096 && p[k] >= 9 && p[k] < 127) { v = (v ^ p[k]) * 0x100000001b3ull; k++; } if (k >= 4 && k < left && (!p[k] || k == 4096)) { *h = mix(v ^ 0x51); return k > 60 ? 60 : (int)k; }
  for (k = 0, v = 0xcbf29ce484222325ull; 2 * k + 1 < left && k < 2048 && p[2 * k] >= 9 && p[2 * k] < 127 && !p[2 * k + 1]; k++) v = (v ^ p[2 * k]) * 0x100000001b3ull; if (k >= 4 && 2 * k + 1 < left && !p[2 * k] && !p[2 * k + 1]) { *h = mix(v ^ 0x51); return k > 60 ? 60 : (int)k; } return 0;
}
static int cmpt(const void *a, const void *b) { u64 x = ((const tok *)a)->k, y = ((const tok *)b)->k; return x < y ? -1 : x > y; }
/* { "name", function } tables: the text beside a function's address names it */
typedef struct { u32 f; tok t; } named; static int cmpn(const void *a, const void *b) { u32 x = ((const named *)a)->f, y = ((const named *)b)->f; return x < y ? -1 : x > y; }
static void study(img *m) {
  named *nm = 0; size_t nn = 0, cn = 0, in_ = 0; for (size_t i = 0; i < m->np; i++) { int f = fn_is(m, m->p[i].to); if (f < 0) continue; for (int o = -4; o <= 4; o++) { size_t j = i + o; u64 h; if (!o || j >= m->np) continue; int64_t df_ = (int64_t)(m->p[j].slot - m->p[i].slot); if (df_ > 32 || df_ < -32) continue; if (is_str(m, m->p[j].to, &h)) { GROW(nm, nn, cn); nm[nn].f = (u32)f; nm[nn].t.k = mix(h ^ (u64)(df_ + 64) << 50); nm[nn++].t.w = df_ == 8 || df_ == -8 ? 2.f : 1.f; } } } if (nn) qsort(nm, nn, sizeof *nm, cmpn);
  for (int i = 0; i < m->n; i++) { fun *f = m->f + i; f->t.at = (u32)m->nt; f->c.at = (u32)m->nc; f->g.at = (u32)m->ng; const u8 *p = at(m, f->va, 1); const seg *s = sg(m, f->va); if (!p) continue; u64 left = s->fn - (f->va - s->va); u32 len = f->end - f->va; if (len > left) f->end = f->va + (len = (u32)left);
    for (u32 o = 0; o < len;) { ins x; int l = dec(p + o, left - o > 64 ? 64 : (int)(left - o), &x); if (l < 0) { o++; continue; } u64 nx = (u64)f->va + o + l;
      if (x.rel && x.rsz == 4 && !(x.map == 1)) { u64 to = nx + (int64_t)(int32_t)r32(p + o + x.rel); if (x.op == 0xE8 || to < f->va || to >= f->end) { int c = fn_is(m, to); if (c >= 0) { GROW(m->c, m->nc, m->cc); m->c[m->nc++] = (u32)c; } } }
      else if (x.rip) { u64 to = nx + (int64_t)(int32_t)r32(p + o + x.rip), h; int c, k; const seg *q = sg(m, to); if (q && q->x && !x.map && x.op == 0x8D && (c = fn_is(m, to)) >= 0) { GROW(m->c, m->nc, m->cc); m->c[m->nc++] = (u32)c; }
        else if (q && !q->x) { if (!x.map && x.op == 0x8D && (k = is_str(m, to, &h))) { GROW(m->t, m->nt, m->ct); m->t[m->nt].w = 1 + k / 12.f; m->t[m->nt++].k = h; }
          else if (x.map == 1 && !q->w && (x.f2 || x.f3) && at(m, to, 8)) { u64 v = x.f3 ? r32(at(m, to, 8)) : r64(at(m, to, 8)); if (v) { GROW(m->t, m->nt, m->ct); m->t[m->nt].w = .5f; m->t[m->nt++].k = mix(v ^ (x.f3 ? 0xF3ull << 56 : 0xF2ull << 48)); } }
          else { u64 to2 = ptr_at(m, to); c = to2 && !q->w ? fn_is(m, to2) : -1; if (c >= 0 && !x.map && x.op == 0x8B) { GROW(m->c, m->nc, m->cc); m->c[m->nc++] = (u32)c; } GROW(m->g, m->ng, m->cg); m->g[m->ng++] = (u32)to; } } }
      if (x.disp > 0 && x.base != 4 && x.base != 5) { GROW(m->t, m->nt, m->ct); m->t[m->nt].w = x.disp > 127 ? .45f : .3f; m->t[m->nt++].k = mix((u64)x.disp ^ 0x3333000000000000ull); }
      if (x.isz == 1 && !x.map && (x.op == 0x83 || x.op == 0x80 || x.op == 0xF6) && p[o + x.imm] > 8 && !((p[o + x.modrm] & 7) == 4 && x.op == 0x83)) { GROW(m->t, m->nt, m->ct); m->t[m->nt].w = .2f; m->t[m->nt++].k = mix(p[o + x.imm] ^ 0x4444000000000000ull); }
      if (x.isz == 4 || x.isz == 8) { u64 v = x.isz == 8 ? r64(p + o + x.imm) : r32(p + o + x.imm); int64_t sv = x.isz == 8 ? (int64_t)v : (int32_t)v; int stack = x.modrm && !x.map && x.op == 0x81 && (p[o + x.modrm] & 7) == 4; if (!stack && (sv > 8 || sv < -300)) { GROW(m->t, m->nt, m->ct); m->t[m->nt].w = sv < 300 || !(v & (v - 1)) || !((v + 1) & v) ? .2f : sv > 0xFFFF || sv < -0xFFFF ? .7f : .35f; m->t[m->nt++].k = mix((u32)v ^ 0x1111000000000000ull); if (x.isz == 8 && v >> 32 && v >> 32 != 0xFFFFFFFFu) m->t[m->nt - 1].k = mix(v ^ 0x2222); } }
      o += l; }
    while (in_ < nn && nm[in_].f < (u32)i) in_++; while (in_ < nn && nm[in_].f == (u32)i) { GROW(m->t, m->nt, m->ct); m->t[m->nt++] = nm[in_++].t; }
    f->t.n = (u32)m->nt - f->t.at; f->c.n = (u32)m->nc - f->c.at; f->g.n = (u32)m->ng - f->g.at; if (f->t.n > 1) { qsort(m->t + f->t.at, f->t.n, sizeof(tok), cmpt); u32 k = f->t.at + 1; for (u32 j = f->t.at + 1; j < f->t.at + f->t.n; j++) if (m->t[j].k != m->t[k - 1].k) m->t[k++] = m->t[j]; f->t.n = k - f->t.at; m->nt = k; } }
  free(nm);
  /* who calls it */
  m->by = cal(m->n + 1, sizeof *m->by); m->byl = cal(1, (m->nc + 1) * 4); for (size_t i = 0; i < m->nc; i++) m->by[m->c[i]].n++; u32 a = 0; for (int i = 0; i < m->n; i++) { m->by[i].at = a; a += m->by[i].n; m->by[i].n = 0; } for (int i = 0; i < m->n; i++) for (u32 j = 0; j < m->f[i].c.n; j++) { span *b = m->by + m->c[m->f[i].c.at + j]; if (b->n && m->byl[b->at + b->n - 1] == (u32)i) continue; m->byl[b->at + b->n++] = (u32)i; }
}
/* ---- votes: which pair does the evidence speak for */
typedef struct { u64 k; float w; } vt; typedef struct { vt *t; size_t n, cap; } votes;
static void vote(votes *v, u32 a, u32 b, float w) {
  if (v->n * 3 >= v->cap * 2) { votes o = *v; v->cap = o.cap ? o.cap * 2 : 1 << 16; v->t = cal(v->cap, sizeof(vt)); v->n = 0; if (!v->t) abort(); for (size_t i = 0; i < o.cap; i++) if (o.t[i].k) { size_t h = mix(o.t[i].k) & (v->cap - 1); while (v->t[h].k) h = (h + 1) & (v->cap - 1); v->t[h] = o.t[i]; v->n++; } free(o.t); }
  u64 k = ((u64)a << 32 | b) + 1; size_t h = mix(k) & (v->cap - 1); while (v->t[h].k && v->t[h].k != k) h = (h + 1) & (v->cap - 1); if (!v->t[h].k) { v->t[h].k = k; v->n++; } v->t[h].w += w;
}
/* how alike two functions are by what they use: shared weight against all weight, rare things counting more */
typedef struct { u64 k; u32 a, b; u32 fa, fb; } df;                  /* in how many functions of each side; the first of them */
typedef struct { df *t; size_t cap; } dft;
static df *dfind(dft *d, u64 k, int add) { size_t h = mix(k) & (d->cap - 1); while (d->t[h].k && d->t[h].k != k) h = (h + 1) & (d->cap - 1); if (!d->t[h].k) { if (!add) return 0; d->t[h].k = k; } return d->t + h; }
static float rare(const df *d, int n) { return logf(1.f + (float)n / (float)(d->a + d->b)); }
static float alike(const img *A, const img *B, int a, int b, dft *d, float *shared) {
  const tok *x = A->t + A->f[a].t.at, *y = B->t + B->f[b].t.at; u32 i = 0, j = 0, n = A->f[a].t.n, m = B->f[b].t.n; float s = 0, all = 0; int N = A->n + B->n;
  while (i < n || j < m) { int c = i == n ? 1 : j == m ? -1 : x[i].k < y[j].k ? -1 : x[i].k > y[j].k; const tok *t = c > 0 ? y + j : x + i; df *q = dfind(d, t->k, 0); float w = t->w * (q ? rare(q, N) : 1); if (!c) { s += w; i++; j++; } else if (c < 0) i++; else j++; all += w; } if (shared) *shared = s; return all > 0 ? s / all : .3f;
}
static float sized(const fun *a, const fun *b) { float x = a->end - a->va, y = b->end - b->va, r = x < y ? x / y : y / x; return r; }
static int settle(img *A, img *B, votes *v, float least, float lead, int how) {   /* takes pairs that are each other's best by a clear lead */
  typedef struct { float w, w2; u32 o; } best; best *x = cal(A->n, sizeof *x), *y = cal(B->n, sizeof *y); int n = 0; for (size_t i = 0; i < v->cap; i++) if (v->t[i].k) { u64 k = v->t[i].k - 1; u32 a = k >> 32, b = (u32)k; float w = v->t[i].w; if (A->f[a].m >= 0 || B->f[b].m >= 0) continue; best *p = x + a; if (w > p->w) { p->w2 = p->w; p->w = w; p->o = b; } else if (w > p->w2) p->w2 = w; p = y + b; if (w > p->w) { p->w2 = p->w; p->w = w; p->o = a; } else if (w > p->w2) p->w2 = w; }
  for (int a = 0; a < A->n; a++) { best p = x[a]; if (p.w < least || p.w < p.w2 * lead) continue; best q = y[p.o]; if (q.o != (u32)a || q.w < q.w2 * lead) continue; float r = p.w2 > q.w2 ? p.w2 : q.w2, sure = 1 - r / p.w; sure *= 1 - expf(-p.w / (least * 2)); A->f[a].m = (int)p.o; B->f[p.o].m = a; A->f[a].sure = B->f[p.o].sure = sure; A->f[a].how = how; n++; } free(x); free(y); return n;
}
/* ---- class names: both compilers leave them in, each in its own spelling */
static int cls_ms(const char *s, char *o, int n) {                 /* ".?AVBar@foo@@" -> "foo::Bar" */
  if (strncmp(s, ".?A", 3) || (s[3] != 'V' && s[3] != 'U')) return 0; s += 4; const char *w[12], *e[12]; int k = 0; if (strchr(s, '?') || strchr(s, '$')) return 0; while (*s && *s != '@' && k < 12) { w[k] = s; while (*s && *s != '@') s++; e[k++] = s; if (*s) s++; } int z = 0; *o = 0; for (int i = k; i--;) { if (z + (e[i] - w[i]) + 3 > n) return 0; z += snprintf(o + z, n - z, "%s%.*s", z ? "::" : "", (int)(e[i] - w[i]), w[i]); } return z > 0;
}
static int cls_it(const char *s, char *o, int n) {                 /* "N3foo3BarE" -> "foo::Bar" */
  int nest = *s == 'N'; s += nest; int z = 0; *o = 0; while (*s >= '1' && *s <= '9') { int l = 0; while (*s >= '0' && *s <= '9') l = l * 10 + *s++ - '0'; if (l > 200 || (int)strnlen(s, l) < l || z + l + 3 > n) return 0; z += snprintf(o + z, n - z, "%s%.*s", z ? "::" : "", l, s); s += l; if (!nest) break; } return z > 0 && (nest ? *s == 'E' && !s[1] : !*s);
}
typedef struct { u64 h, vt; int n; } vtab; static int cmpv(const void *a, const void *b) { const vtab *x = a, *y = b; return x->h != y->h ? x->h < y->h ? -1 : 1 : x->vt < y->vt ? -1 : x->vt > y->vt; }
static u64 hstr(const char *s) { u64 v = 0xcbf29ce484222325ull; while (*s) v = (v ^ (u8)*s++) * 0x100000001b3ull; return v; }
static int slots(const img *m, u64 va) { int n = 0; while (n < 4000) { u64 t = ptr_at(m, va + n * 8); const seg *s = t ? sg(m, t) : 0; if (!s || !s->x) break; n++; if (m->pe && ptr_at(m, va + n * 8) && !at(m, 0, 0)) break; } return n; }
static vtab *tables(const img *m, int *cnt) {
  vtab *v = 0; size_t n = 0, c = 0; char nm[512]; for (size_t i = 0; i < m->np; i++) { u64 s = m->p[i].slot, t = m->p[i].to; if (m->pe) { const u8 *q = at(m, t, 24); if (!q || r32(q) != 1 || r32(q + 20) != (u32)t || r32(q + 4)) continue; const char *z = (const char *)at(m, r32(q + 12) + 16ull, 8); if (!z || !cls_ms(z, nm, sizeof nm)) continue; }
    else { if (ptr_at(m, s - 8)) continue; const u8 *o = at(m, s - 8, 8); if (!o || r64(o)) continue; u64 z = ptr_at(m, t + 8); const char *q = z ? (const char *)at(m, z, 2) : 0; if (!q || !cls_it(q, nm, sizeof nm)) continue; }
    int k = slots(m, s + 8); if (!k) continue; GROW(v, n, c); v[n].h = hstr(nm); v[n].vt = s + 8; v[n++].n = k; } if (n) qsort(v, n, sizeof *v, cmpv); *cnt = (int)n; return v;
}
static void by_class(img *A, img *B, votes *v) {
  int n, m; vtab *x = tables(A, &n), *y = tables(B, &m); int pairs = 0; for (int i = 0, j = 0; i < n && j < m;) { if (x[i].h < y[j].h) { i++; continue; } if (x[i].h > y[j].h) { j++; continue; } int i2 = i, j2 = j; while (i2 < n && x[i2].h == x[i].h) i2++; while (j2 < m && y[j2].h == x[i].h) j2++; if (i2 - i == 1 && j2 - j == 1) { pairs++; int a = x[i].n, b = y[j].n, d = b - a;
        if (d == 0 || d == 1) for (int k = d; k < a; k++) { int p = fn_is(A, ptr_at(A, x[i].vt + k * 8)), q = fn_is(B, ptr_at(B, y[j].vt + (k + d) * 8)); if (p >= 0 && q >= 0 && A->by[p].n < 200) vote(v, p, q, 3.f); } } i = i2; j = j2; }
  if (getenv("AM_SAY")) fprintf(stderr, "classes: %d and %d tables, %d in common\n", n, m, pairs); free(x); free(y);
}
/* ---- neighbours: two known functions call their helpers in the same order */
static void by_calls(img *A, img *B, votes *v, dft *d) {
  for (int a = 0; a < A->n; a++) { int b = A->f[a].m; if (b < 0) continue; const u32 *x = A->c + A->f[a].c.at, *y = B->c + B->f[b].c.at; int n = A->f[a].c.n, m = B->f[b].c.n; if (n > 400) n = 400; if (m > 400) m = 400; int i = 0, j = 0; float sure = .4f + .6f * A->f[a].sure;
    while (i <= n && j <= m) { int bi = -1, bj = -1, bd = 1 << 30; for (int p = i; p < n && p - i < bd && p - i < 60; p++) { int w = A->f[x[p]].m; if (w < 0) continue; for (int q = j; q < m && q - j < 60 && (p - i) + (q - j) < bd; q++) if ((int)y[q] == w) { bd = p - i + q - j; bi = p; bj = q; break; } } int ei = bi < 0 ? n : bi, ej = bi < 0 ? m : bj, gi = ei - i, gj = ej - j;
      /* the stretch between two known ones */
      if (gi && gj && gi <= 40 && gj <= 40) for (int p = 0; p < gi; p++) { int fa = (int)x[i + p]; if (A->f[fa].m >= 0) continue; for (int q = 0; q < gj; q++) { int fb = (int)y[j + q]; if (B->f[fb].m >= 0) continue; float s, k = alike(A, B, fa, fb, d, &s); int off = gi == gj ? abs(p - q) : abs(p - q) < abs((gi - p) - (gj - q)) ? abs(p - q) : abs((gi - p) - (gj - q)); float w = (gi == gj && !off ? 1.f : .5f / (1 + off)) * (.15f + k) * (.35f + sized(A->f + fa, B->f + fb)) * sure; if (s > 2 && k > .5f) w *= 2; if (k < .08f && A->f[fa].t.n > 2 && B->f[fb].t.n > 2) w = 0; if (w > .02f) vote(v, fa, fb, w); } }
      if (bi < 0) break; i = bi + 1; j = bj + 1; }
    /* and are called by the same few */
    const span *p = A->by + a, *q = B->by + b; if (p->n && q->n && p->n <= 24 && q->n <= 24) for (u32 g = 0; g < p->n; g++) { int fa = (int)A->byl[p->at + g]; if (A->f[fa].m >= 0) continue; for (u32 h = 0; h < q->n; h++) { int fb = (int)B->byl[q->at + h]; if (B->f[fb].m >= 0) continue; float s, k = alike(A, B, fa, fb, d, &s); if (k < .08f && A->f[fa].t.n > 2 && B->f[fb].t.n > 2) continue; vote(v, fa, fb, (.15f + k) * (.35f + sized(A->f + fa, B->f + fb)) * sure * 2 / (float)(p->n + q->n)); } } }
}
/* rows of function addresses, with or without a class name: once a few places in two rows agree, the rest follow */
typedef struct { u32 f, i; } fslot; static int cmpfs(const void *a, const void *b) { const fslot *x = a, *y = b; return x->f != y->f ? x->f < y->f ? -1 : 1 : x->i < y->i ? -1 : x->i > y->i; }
static int fslots(const img *m, fslot **o) { fslot *v = 0; size_t n = 0, c = 0; for (size_t i = 0; i < m->np; i++) { int f = fn_is(m, m->p[i].to); if (f >= 0) { GROW(v, n, c); v[n].f = (u32)f; v[n++].i = (u32)i; } } if (n) qsort(v, n, sizeof *v, cmpfs); *o = v; return (int)n; }
static void by_rows(img *A, img *B, votes *v, dft *d) {
  fslot *y; int ny = fslots(B, &y); int *of = cal(1, (A->np + 1) * sizeof *of); if (!of) return; for (size_t i = 0; i < A->np; i++) of[i] = fn_is(A, A->p[i].to);
  for (size_t k = 0; k < A->np; k++) { int f = of[k]; if (f < 0 || A->f[f].m < 0) continue; u32 g = (u32)A->f[f].m; int lo = 0, hi = ny; while (lo < hi) { int z = (lo + hi) / 2; if (y[z].f < g) lo = z + 1; else hi = z; } if (lo + 12 < ny && y[lo + 12].f == g) continue;
    for (; lo < ny && y[lo].f == g; lo++) { int64_t dl = (int64_t)(B->p[y[lo].i].slot - A->p[k].slot); for (int s = -1; s < 2; s += 2) { int n = 0; float w = .6f; size_t q = k; struct { int f, g; } got[256]; for (;;) { size_t t = q + s; if (t >= A->np || llabs((int64_t)(A->p[t].slot - A->p[q].slot)) > 32) break; q = t; if (of[q] < 0) continue; u64 to = ptr_at(B, A->p[q].slot + dl); int h = to ? fn_is(B, to) : -1; if (h < 0) break; int m = A->f[of[q]].m; if (m >= 0 || B->f[h].m >= 0) { if (m == h) w = 2.5f; else if (B->f[h].end - B->f[h].va > 24) w = .1f; else continue; break; } if (n == 256) break; got[n].f = of[q]; got[n++].g = h; }
        for (int z = 0; z < n; z++) { float al = alike(A, B, got[z].f, got[z].g, d, 0); vote(v, got[z].f, got[z].g, w * (.2f + al) * (.35f + sized(A->f + got[z].f, B->f + got[z].g)) * (.4f + .6f * A->f[f].sure)); } } } } free(of); free(y);
}
/* everyone still alone: who uses the most of the same, however common each thing is */
static void by_looks(img *A, img *B, votes *v, dft *d, u32 *lb, u32 most, float far_) {
  float *sc = cal(B->n, 4); u32 *hit = cal(1, B->n * 4 + 4); int N = A->n + B->n; for (int a = 0; a < A->n; a++) { if (A->f[a].m >= 0 || A->f[a].t.n < 3) continue; int nh = 0; for (u32 j = 0; j < A->f[a].t.n; j++) { const tok *t = A->t + A->f[a].t.at + j; df *q = dfind(d, t->k, 0); if (!q || !q->b || q->b > most) continue; float w = t->w * rare(q, N); for (u32 y = 0; y < q->b; y++) { u32 b = lb[q->fb + y]; if (B->f[b].m >= 0) continue; if (sc[b] == 0) hit[nh++] = b; sc[b] += w; } }
    int top[4] = { -1, -1, -1, -1 }; for (int i = 0; i < nh; i++) { int b = (int)hit[i]; for (int k = 0; k < 4; k++) if (top[k] < 0 || sc[b] > sc[top[k]]) { for (int z = 3; z > k; z--) top[z] = top[z - 1]; top[k] = b; break; } } for (int k = 0; k < 4 && top[k] >= 0; k++) { float s, g = alike(A, B, a, top[k], d, &s); vote(v, a, top[k], s * g * g * (.4f + .6f * sized(A->f + a, B->f + top[k])) * far_); } for (int i = 0; i < nh; i++) sc[hit[i]] = 0; } free(sc); free(hit);
}
/* source files keep their order: what stands right beside a known pair is likely a pair too */
static void by_place(img *A, img *B, votes *v, dft *d) {
  for (int a = 0; a < A->n; a++) { int b = A->f[a].m; if (b < 0) continue; for (int s = -1; s < 2; s += 2) for (int i = 1; i < 5; i++) { int x = a + s * i; if (x < 0 || x >= A->n || A->f[x].m >= 0) break; for (int j = 1; j < 7; j++) { int y = b + s * j; if (y < 0 || y >= B->n || B->f[y].m >= 0) break; float g = alike(A, B, x, y, d, 0); if (g < .12f) continue; vote(v, x, y, .5f * g * (.35f + sized(A->f + x, B->f + y)) / (1 + .3f * abs(i - j)) * (.4f + .6f * A->f[a].sure)); } } }
}
static int open_(const char *f, img *m) { memset(m, 0, sizeof *m); int d = open(f, O_RDONLY); struct stat s; if (d < 0) return -1; if (fstat(d, &s) || s.st_size < 4096) { close(d); return -1; } m->mn = s.st_size; m->map = mmap(0, m->mn, PROT_READ, MAP_PRIVATE, d, 0); close(d); return m->map == MAP_FAILED ? (m->map = 0, -1) : 0; }
static void drop(img *m) { if (m->map) munmap(m->map, m->mn); free(m->f); free(m->t); free(m->c); free(m->g); free(m->p); free(m->by); free(m->byl); }
static const uint8_t *sig_at(void *u, uint64_t va, int n) { return at(u, va, n); }
static int cmpgv(const void *a, const void *b) { u32 x = ((const gm_var *)a)->a, y = ((const gm_var *)b)->a; return x < y ? -1 : x > y; }
int am_run(const char *pc, const char *co, am_map *o, char *err, int en) {
  img A, B; int r = -1; *err = 0; memset(&A, 0, sizeof A); memset(&B, 0, sizeof B); if (setjmp(oom)) { snprintf(err, en, "there isn't enough free memory to compare them. Close the game and try again"); if (A.map) munmap(A.map, A.mn); if (B.map) munmap(B.map, B.mn); return -1; } memset(o, 0, sizeof *o); if (open_(pc, &A) | open_(co, &B)) { snprintf(err, en, "a file couldn't be opened"); goto out; } if (memcmp(A.map, "MZ", 2) ? load_elf(&A, err, en) : load_pe(&A, err, en)) goto out; if (memcmp(B.map, "MZ", 2) ? load_elf(&B, err, en) : load_pe(&B, err, en)) goto out;
  qsort(A.f, A.n, sizeof *A.f, cmpf); qsort(B.f, B.n, sizeof *B.f, cmpf); if (A.np) qsort(A.p, A.np, sizeof *A.p, cmpp); if (B.np) qsort(B.p, B.np, sizeof *B.p, cmpp); leaves(&A); leaves(&B); leaves(&A); leaves(&B); if (getenv("AM_SAY")) fprintf(stderr, "classes: pointers %zu %zu\n", A.np, B.np); study(&A); study(&B); o->na = A.n; o->nb = B.n; int say = getenv("AM_SAY") != 0;
  dft d = { 0, 1 << 16 }; while (d.cap < (A.nt + B.nt) * 2) d.cap *= 2; d.t = cal(d.cap, sizeof(df)); if (!d.t) goto out; for (int s = 0; s < 2; s++) { img *m = s ? &B : &A; for (int i = 0; i < m->n; i++) for (u32 j = 0; j < m->f[i].t.n; j++) { df *q = dfind(&d, m->t[m->f[i].t.at + j].k, 1); if (s) q->b++; else q->a++; } }
  u32 *LB = 0, most = A.n + B.n > 100000 ? 40 : 250;
  /* start with what only a few functions use */
  { u32 *la = cal(1, (A.nt + 1) * 4), *lb = malloc((B.nt + 1) * 4); u32 pa = 0, pb = 0; for (size_t i = 0; i < d.cap; i++) if (d.t[i].k) { d.t[i].fa = pa; d.t[i].fb = pb; pa += d.t[i].a; pb += d.t[i].b; } u32 *ua = cal(d.cap, 4), *ub = cal(d.cap, 4); for (int s = 0; s < 2; s++) { img *m = s ? &B : &A; for (int i = 0; i < m->n; i++) for (u32 j = 0; j < m->f[i].t.n; j++) { df *q = dfind(&d, m->t[m->f[i].t.at + j].k, 0); if (s) lb[q->fb + ub[q - d.t]++] = (u32)i; else la[q->fa + ua[q - d.t]++] = (u32)i; } }
    for (int pass = 0; pass < 3; pass++) { votes v = { 0 }; vote(&v, 0, 0, 0); for (size_t i = 0; i < d.cap; i++) { df *q = d.t + i; if (!q->k || !q->a || !q->b || (u64)q->a * q->b > 100) continue; for (u32 x = 0; x < q->a; x++) for (u32 y = 0; y < q->b; y++) { u32 fa = la[q->fa + x], fb = lb[q->fb + y]; if (A.f[fa].m < 0 && B.f[fb].m < 0) vote(&v, fa, fb, 0.001f); } }
      for (size_t i = 0; i < v.cap; i++) if (v.t[i].k && v.t[i].w > 0) { u64 k = v.t[i].k - 1; float s, g = alike(&A, &B, (int)(k >> 32), (int)(u32)k, &d, &s); v.t[i].w = s * (.25f + g) * (.5f + .5f * sized(A.f + (k >> 32), B.f + (u32)k)); } int n = settle(&A, &B, &v, pass ? 2.5f : 4.f, pass ? 1.4f : 1.7f, AM_TEXT); if (say) fprintf(stderr, "texts and numbers: %d\n", n); free(v.t); if (!n) break; } free(la); LB = lb; free(ua); free(ub); }
  for (int pass = 0; pass < 40; pass++) { votes v = { 0 }; vote(&v, 0, 0, 0); by_class(&A, &B, &v); by_calls(&A, &B, &v, &d); by_place(&A, &B, &v, &d); by_rows(&A, &B, &v, &d); if (pass % 3 == 0) by_looks(&A, &B, &v, &d, LB, most, .25f); float t = pass < 6 ? .55f : pass < 14 ? .35f : .22f; int n = settle(&A, &B, &v, t, pass < 6 ? 1.6f : 1.35f, AM_CALL); if (say) fprintf(stderr, "round %d: %d more\n", pass, n); free(v.t); if (!n && pass >= 14) break; }
  /* data: what two paired functions touch, in the same order */
  { typedef struct { u64 k; int w; } gv; size_t cap = 1 << 16; while (cap < (A.ng + B.ng)) cap *= 2; gv *t = cal(cap, sizeof *t); for (int a = 0; a < A.n; a++) { int b = A.f[a].m; if (b < 0 || A.f[a].g.n != B.f[b].g.n || A.f[a].g.n > 60) continue; for (u32 i = 0; i < A.f[a].g.n; i++) { u64 k = (u64)A.g[A.f[a].g.at + i] << 32 | B.g[B.f[b].g.at + i]; size_t h = mix(k) & (cap - 1); int c = 0; while (t[h].k && t[h].k != k && c++ < 5000) h = (h + 1) & (cap - 1); if (!t[h].k || t[h].k == k) { t[h].k = k; t[h].w++; } } }
    int cv = 0; for (size_t i = 0; i < cap; i++) if (t[i].w > 1) { GROW(o->v, o->nv, cv); o->v[o->nv++] = (am_pair){ t[i].k >> 32, (u32)t[i].k, 1 - 1.f / t[i].w, 0 }; } free(t); }
  int cf = 0; for (int a = 0; a < A.n; a++) if (A.f[a].m >= 0) { GROW(o->f, o->nf, cf); o->f[o->nf++] = (am_pair){ A.f[a].va, B.f[A.f[a].m].va, A.f[a].sure, A.f[a].how, A.pe ? (int)sig_of(sig_at, &A, A.f[a].va, 1, 2) : 0 }; }
  if (A.pe) { u32 pe = r32(A.map + 60); o->size = r32(A.map + pe + 80); o->stamp = r32(A.map + pe + 8); o->entry = r32(A.map + pe + 40); o->base = A.base; for (int i = 0; i < A.ns; i++) { o->s[i].va = (u32)A.s[i].va; o->s[i].n = (u32)A.s[i].n; o->s[i].flags = A.s[i].x ? 0x60000020u : A.s[i].w ? 0xC0000040u : 0x40000040u; } o->ns = A.ns; }
  o->cosize = B.mn; for (int i = 0; i < 32 && o->nf; i++) { const am_pair *q = o->f + (size_t)i * o->nf / 32; const u8 *c = at(&B, q->b, 8); if (c) { o->c[o->nc].at = (u32)q->b; memcpy(o->c[o->nc++].b, c, 8); } } free(d.t); free(LB); r = 0;
out: drop(&A); drop(&B); return r;
}
void am_free(am_map *m) { free(m->f); free(m->v); memset(m, 0, sizeof *m); }
/* the form that is stored and shared */
int am_save(const am_map *m, const char *pcname, const char *file) {
  gm_head h = { { 'M', 'H', 'G', 'M' }, GM_VER, m->size, m->stamp, m->entry, (u32)m->ns, (u32)m->nf, (u32)m->nv, (u32)m->nc, m->base, m->cosize, "" }; snprintf(h.pc, sizeof h.pc, "%s", pcname); FILE *f = fopen(file, "wb"); if (!f) return -1; fwrite(&h, sizeof h, 1, f);
  for (int i = 0; i < m->ns; i++) { gm_sec s = { m->s[i].va, m->s[i].n, m->s[i].flags, "" }; memcpy(s.name, s.flags >> 29 & 1 ? ".text" : s.flags >> 31 ? ".data" : ".rdata", 5 + !(s.flags >> 29 & 1 || s.flags >> 31)); fwrite(&s, sizeof s, 1, f); } fwrite(m->c, sizeof *m->c, m->nc, f);
  for (int i = 0; i < m->nf; i++) { gm_fun x = { (u32)m->f[i].a, (u32)m->f[i].b, (u8)(m->f[i].sure * 100), (u8)m->f[i].how, (uint16_t)m->f[i].sig }; fwrite(&x, sizeof x, 1, f); }
  gm_var *v = cal(1, (m->nv + 1) * sizeof *v); if (!v) { fclose(f); return -1; } for (int i = 0; i < m->nv; i++) { v[i].a = (u32)m->v[i].a; v[i].b = (u32)m->v[i].b; } qsort(v, m->nv, sizeof *v, cmpgv); int n = 0; for (int i = 0; i < m->nv; i++) if (!n || v[n - 1].a != v[i].a) v[n++] = v[i]; h.nv = (u32)n; fwrite(v, sizeof *v, n, f); free(v); fseek(f, 0, SEEK_SET); fwrite(&h, sizeof h, 1, f); int bad = ferror(f); return fclose(f) || bad ? -1 : 0;
}
#ifdef AM_MAIN
int main(int c, char **v) { char e[200]; am_map m; if (c < 3 || am_run(v[1], v[2], &m, e, sizeof e)) { fprintf(stderr, "no: %s\n", c < 3 ? "automap PC_PROGRAM CONSOLE_PROGRAM [MAP]" : e); return 1; } fprintf(stderr, "%d and %d functions, %d paired, %d data\n", m.na, m.nb, m.nf, m.nv); if (c > 3) { const char *b = strrchr(v[1], '/'); return am_save(&m, b ? b + 1 : v[1], v[3]) != 0; }
  for (int i = 0; i < m.nf; i++) printf("f %llx %llx %.2f %d %x\n", (unsigned long long)m.f[i].a, (unsigned long long)m.f[i].b, m.f[i].sure, m.f[i].how, m.f[i].sig); for (int i = 0; i < m.nv; i++) printf("v %llx %llx %.2f\n", (unsigned long long)m.v[i].a, (unsigned long long)m.v[i].b, m.v[i].sure); return 0; }
#endif

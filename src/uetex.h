/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Textures in Unreal mods made for PC. A PC keeps a picture row by row, the PS5 expects it in tiles, and Unreal hands it over as it lies in
 * the file. So a texture from a PC mod shows up as a checkerboard of its own pieces. This puts them in the PS5's order: one rule for every
 * mod, nothing per game.
 * The order is AMD's GFX10 "standard" swizzle with 64 KB blocks (gfx10SwizzlePattern.h in AMD's addrlib, MIT), the one CUE4Parse reads
 * Unreal's PS5 textures with. Small mips sit in their own slot of a shared block, in the same order, so every mip can be done by itself. */
#pragma once
int oodle_decode(const void *s, size_t n, void *d, size_t m);   /* ooz/kraken.cpp */
#include "ozpack.h"
#define UETV "2"
static const int8_t UT_PAT[5][16] = { { 1, 2, 3, 4, -1, -2, -3, -4, -5, 5, -6, 6, -7, 7, -8, 8 }, { 0, 1, 2, 3, -1, -2, -3, 4, -4, 5, -5, 6, -6, 7, -7, 8 }, { 0, 0, 1, 2, -1, -2, -3, 3, -4, 4, -5, 5, -6, 6, -7, 7 }, { 0, 0, 0, 1, -1, -2, 2, 3, -3, 4, -4, 5, -5, 6, -6, 7 }, { 0, 0, 0, 0, -1, -2, 1, 2, -3, 3, -4, 4, -5, 5, -6, 6 } };
/* a mip of w x h elements of 1 << lg bytes. 0 when the tiled picture needs exactly the room the plain one has, which is what the file offers */
static int ut_tile(uint8_t *d, uint32_t w, uint32_t h, int lg) {
  uint64_t n = ((uint64_t)w * h) << lg; uint32_t xo[256], yo[256]; int bx = 0, by = 0; if (lg < 0 || lg > 4 || !w || !h || n > 1 << 28) return -1; if (w == 1 && h == 1) return 0;
  for (int b = lg; b < 16; b++) { int s = UT_PAT[lg][b]; if (s > bx) bx = s; if (-s > by) by = -s; } for (uint32_t i = 0; i < 256; i++) { xo[i] = yo[i] = 0; for (int b = lg; b < 16; b++) { int s = UT_PAT[lg][b]; if (s > 0) xo[i] |= (i >> (s - 1) & 1) << b; else if (s < 0) yo[i] |= (i >> (-s - 1) & 1) << b; } }
  uint32_t mx = (1u << bx) - 1, my = (1u << by) - 1; uint64_t row = (w + mx) >> bx; uint8_t *o = calloc(1, n); if (!o) return -1; uint64_t top = 0; int es = 1 << lg;
  for (uint32_t y = 0; y < h; y++) for (uint32_t x = 0; x < w; x++) { uint64_t a = (((uint64_t)(y >> by) * row + (x >> bx)) << 16) + (xo[x & mx] | yo[y & my]); if (a + es > n) { free(o); return -1; } if (a > top) top = a; memcpy(o + a, d + (((uint64_t)y * w + x) << lg), es); }
  memcpy(d, o, n); free(o); return 0;
}
static const struct { const char *n; int8_t lg, bl; } UT_PF[] = { { "PF_DXT1", 3, 4 }, { "PF_DXT3", 4, 4 }, { "PF_DXT5", 4, 4 }, { "PF_BC4", 3, 4 }, { "PF_BC5", 4, 4 }, { "PF_BC6H", 4, 4 }, { "PF_BC7", 4, 4 }, { "PF_B8G8R8A8", 2, 1 }, { "PF_R8G8B8A8", 2, 1 }, { "PF_A2B10G10R10", 2, 1 }, { "PF_FloatR11G11B10", 2, 1 }, { "PF_G8", 0, 1 }, { "PF_A8", 0, 1 }, { "PF_G16", 1, 1 }, { "PF_R16F", 1, 1 }, { "PF_V8U8", 1, 1 }, { "PF_R8G8", 1, 1 }, { "PF_G16R16", 2, 1 }, { "PF_FloatRGBA", 3, 1 }, { "PF_A16B16G16R16", 3, 1 }, { "PF_A32B32G32R32F", 4, 1 } };
/* the textures in one package: its own small mips (e), and the big ones in the file beside it (k, may be missing). How many were put in order */
static int ut_pkg(uint8_t *e, size_t n, uint8_t *k, size_t kn, int *ke, int *left) {
  int done = 0; if (n < 64) return 0; uint32_t hz = uc4(e + 4); if (hz < 64 || hz > n) return 0;
  for (size_t i = hz; i + 40 < n; i++) { if (e[i] != 'P' || e[i + 1] != 'F' || e[i + 2] != '_' || i < hz + 16) continue; uint32_t sl = uc4(e + i - 4); if (sl < 5 || sl > 24 || i + sl + 24 > n || e[i + sl - 1]) continue; int f = -1; for (size_t q = 0; q < sizeof UT_PF / sizeof *UT_PF; q++) if (!strcmp(UT_PF[q].n, (char *)e + i)) f = (int)q;
    uint32_t W = uc4(e + i - 16), H = uc4(e + i - 12), pk = uc4(e + i - 8); if (!W || !H || W > 16384 || H > 16384) continue; if (pk & 0x40000000u) continue;   /* made for a console already */
    if (f < 0 || (pk & 0x3FFFFFFFu) != 1 || pk & 0x80000000u) { ++*left; continue; } size_t at = i + sl; uint32_t fm = uc4(e + at), nm = uc4(e + at + 4); at += 8; if (fm >= 16 || !nm || nm > 16) { ++*left; continue; } int lg = UT_PF[f].lg, bl = UT_PF[f].bl; struct { uint8_t *p; uint32_t w, h; int big; } m[16]; int ok = 1, big = 0; size_t tab = 0;
    for (uint32_t q = 0; q < nm && ok; q++) { uint32_t w = W >> (fm + q), h = H >> (fm + q); if (!w) w = 1; if (!h) h = 1; m[q].w = (w + bl - 1) / bl; m[q].h = (h + bl - 1) / bl; uint64_t z = ((uint64_t)m[q].w * m[q].h) << lg; if (at + 16 > n) { ok = 0; break; } uint32_t ix = uc4(e + at); at += 4;
      if (!tab) { for (size_t t = 64; t + 32 * (ix + 1ull) <= hz; t += 4) { const uint8_t *b = e + t + 32ull * ix; if (uc8(b + 16) == z && uc8(b + 8) == ~0ull && uc4(b + 24)) { tab = t; break; } } if (!tab) { ok = 0; break; } }
      const uint8_t *b = e + tab + 32ull * ix; if (tab + 32ull * (ix + 1) > hz || uc8(b + 16) != z) { ok = 0; break; } uint32_t fl = uc4(b + 24); m[q].big = 0;
      if (uc4(e + at) == w && uc4(e + at + 4) == h && (fl & 0x100)) { uint64_t o = uc8(b); m[q].big = 1; big = 1; m[q].p = k && !(fl & 0x1800) && o + z <= kn ? k + o : 0; } else { m[q].p = e + at; at += z; if (at + 12 > n) { ok = 0; break; } }
      if (uc4(e + at) != w || uc4(e + at + 4) != h) ok = 0; at += 12; }
    if (!ok) { ++*left; continue; } int any = 0; for (uint32_t q = 0; q < nm; q++) { if (!m[q].p) continue; if (!ut_tile(m[q].p, m[q].w, m[q].h, lg)) { any = 1; if (m[q].big) *ke = 1; } } (void)big; if (any) done++; else ++*left; }
  return done;
}
static uint8_t *ut_get(const uct *t, int h, uint32_t i, size_t *n) {
  uint32_t f, c; if (uc_blocks(t, i, &f, &c)) return 0; uint64_t l = uc5(t->ol + i * 10ull + 5); if (!l || l > 1 << 28) return 0; uint8_t *o = malloc(l + t->bs + 128), *r = malloc(t->bs * 2u + 128); size_t at = 0;
  for (uint32_t k = 0; o && r && k < c; k++) { const uint8_t *b = t->bl + (f + k) * 12ull; uint32_t z = uc_cz(b), u = b[8] | b[9] << 8 | (uint32_t)b[10] << 16, m = b[11]; if (z > t->bs * 2u || u > t->bs || at + u > l + t->bs || pread(h, r, z, (off_t)uc5x(b)) != (ssize_t)z) goto no;
    if (!m) { if (u > z) goto no; memcpy(o + at, r, u); } else { const char *nm = m <= t->ncm ? (const char *)t->me + (m - 1) * t->cml : ""; if (!strncasecmp(nm, "Oodle", 5)) { if (oodle_decode(r, z, o + at, u) != (int)u) goto no; } else if (!strncasecmp(nm, "Zlib", 4)) { uLongf q = u; if (uncompress(o + at, &q, r, z) != Z_OK || q != u) goto no; } else goto no; } at += u; }
  free(r); if (!o || at < l) { free(o); return 0; } *n = l; return o;
no: free(r); free(o); return 0;
}
/* a piece goes back packed, as most of a texture can be even colour: 1200 of them were 0.3 GB packed and 11 GB plain */
static void ut_put(ucw *w, ozw *z, uint32_t e, const uint8_t *id, const uint8_t *d, size_t n) {
  int m = 0; for (uint32_t i = 0; i < w->ncm && !m; i++) if (!strncasecmp((const char *)w->me + i * w->t->cml, "Oodle", 5)) m = (int)i + 1; uint32_t bs = w->t->bs; uint8_t *o = m && bs <= 1 << 17 ? malloc(bs + 64) : 0; if (!o) { uc_raw(w, e, id, d, n); return; }
  uc_slot(w, e, id, n); for (size_t at = 0; at < n && !w->bad; at += bs) { uint32_t u = n - at < bs ? (uint32_t)(n - at) : bs, k = (uint32_t)oz_pack(z, d + at, u, o); uc_pad(w); if (k && k < u) { uc_blk(w, k, u, m); uc_wr(w, o, k); } else { uc_blk(w, u, u, 0); uc_wr(w, d + at, u); } } free(o);
}
/* one container of a mod: what changes is written behind the data that is there, so the old table still fits the file and can come back */
static int ut_file(const char *utoc, const char *keep, int *left) {
  uct t; if (uc_read(utoc, &t)) return -1; if (t.ver < 4 || t.np > 1 || t.fl & 2) { uc_free(&t); return -1; } char u[P]; uc_part(utoc, 0, u); int h = open(u, O_RDWR); if (h < 0) { uc_free(&t); return -1; } ucw w; int n = 0, r = uc_begin(&w, &t, 0, 0) ? -1 : 0; if (r) { uc_end(&w); close(h); uc_free(&t); return -1; } uint32_t ex = 0; ozw *z = malloc(sizeof *z); if (!z) w.bad = 1;
  for (uint32_t i = 0; i < t.ne && !w.bad; i++) { const uint8_t *id = t.ids + i * 12ull; if (id[11] != 1) continue; size_t en = 0, kn = 0; uint8_t *e = ut_get(&t, h, i, &en), *k = 0; if (!e) { ++*left; continue; } if (!d_has((char *)e, en, "PF_")) { free(e); continue; }
    uint32_t bi = ~0u; for (uint32_t q = 0; q < t.ne; q++) { const uint8_t *d = t.ids + q * 12ull; if (d[11] == 2 && !memcmp(d, id, 11)) { bi = q; break; } } if (bi != ~0u) k = ut_get(&t, h, bi, &kn); int ke = 0, c = ut_pkg(e, en, k, kn, &ke, left);
    if (c) { if (w.f < 0) { w.f = h; w.pos = (uint64_t)lseek(h, 0, SEEK_END); } uint32_t need = (uint32_t)((en + t.bs - 1) / t.bs + (ke ? (kn + t.bs - 1) / t.bs : 0)); ex += need; uint8_t *nb = realloc(w.bl, 12ull * (t.nb + ex)); if (!nb) w.bad = 1; else { w.bl = nb; ut_put(&w, z, i, id, e, en); if (ke) ut_put(&w, z, bi, t.ids + bi * 12ull, k, kn); n += c; } }
    free(e); free(k); }
  if (n && !w.bad) { if (!isfile(keep)) { mkparent(keep); if (copyfile(utoc, keep)) w.bad = 1; } char tm[P]; snprintf(tm, sizeof tm, "%s.new", utoc); if (!w.bad && (fsync(h) || uc_write(&w, tm) || rename(tm, utoc))) { unlink(tm); w.bad = 1; } }
  free(z); r = w.bad ? -1 : n; if (w.f < 0) close(h); uc_end(&w); uc_free(&t); return r;
}
typedef struct { char dir[P], keep[P]; int n, left, files; } utm;
static int ut_cb(const char *f, const char *rel, off_t s, void *u) { (void)s; utm *c = u; if (strcasecmp(ext(rel), ".utoc")) return 0; char k[P]; if (snprintf(k, sizeof k, "%s/%s", c->keep, rel) >= (int)sizeof k) return 0; int n = ut_file(f, k, &c->left); if (n > 0) { c->n += n; c->files++; } return 0; }
/* a mod, once. Returns how many textures were put in the PS5's order */
static int ut_mod(const char *tid, const char *mid) { char f[P]; moddir(f, tid, mid, "textures.txt"); char *o = slurp(f, 200, 0); if (o && !strncmp(o, UETV " ", 2)) { free(o); return 0; } free(o); utm *c = calloc(1, sizeof *c); if (!c) return 0; moddir(c->dir, tid, mid, "files"); moddir(c->keep, tid, mid, "pc-tables"); walk(c->dir, "", 0, ut_cb, c); char t[120]; int n = c->n, z = snprintf(t, sizeof t, UETV " %d put in the PS5's order, %d left as they were\n", n, c->left); spit(f, t, z); if (n || c->left) printf("madhouse: %s textures: %s", mid, t); free(c); return n; }

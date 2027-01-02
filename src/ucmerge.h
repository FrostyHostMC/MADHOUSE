/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Unreal mods for installed games. The console lets us swap a file an installed game already has, but a new file may not open, or not
 * show up in its folder, and Unreal finds its containers by looking through the folder. So what a mod holds goes into the containers
 * the game already has: their table of contents (.utoc) is swapped for one that points at the mod's data.
 * Where that data lies depends on what this console allows, which is looked at while a game runs (reach):
 *   1  new files open, but aren't listed: a further part of the same container (name_s1.ucas), which is opened by name
 *   2  only swaps work: behind the data of one container small enough to be copied whole */
#pragma once
#define PROBE "madhouse-probe.txt"
typedef struct { uint8_t *b, *d, *ids, *ol, *bl, *me, *dir, *meta; size_t n; uint32_t hs, ne, nb, ncm, cml, bs, dis, np, mz; uint64_t cid, psz; uint8_t ver, fl; char rel[P]; uint8_t *hd; size_t hn; off_t uz; } uct;
typedef struct { uint64_t id; const uint8_t *im, *sh; uint32_t ni, ns; uint8_t fx[8]; } ucp;
static uint32_t uc4(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint64_t uc8(const uint8_t *p) { uint64_t v; memcpy(&v, p, 8); return v; }
static uint64_t uc5(const uint8_t *p) { return (uint64_t)p[0] << 32 | (uint64_t)p[1] << 24 | p[2] << 16 | p[3] << 8 | p[4]; }
static void uc5w(uint8_t *p, uint64_t v) { for (int i = 4; i >= 0; i--, v >>= 8) p[i] = (uint8_t)v; }
static void uc_free(uct *t) { free(t->b); free(t->hd); memset(t, 0, sizeof *t); }
static int uc_read(const char *f, uct *t) {
  memset(t, 0, sizeof *t); t->b = (uint8_t *)slurp(f, 1 << 30, &t->n); uint8_t *d = t->d = t->b; if (!d || t->n < 144 || memcmp(d, "-==--==--==--==-", 16)) { uc_free(t); return -1; }
  t->ver = d[16]; t->hs = uc4(d + 20); t->ne = uc4(d + 24); t->nb = uc4(d + 28); t->ncm = uc4(d + 36); t->cml = uc4(d + 40); t->bs = uc4(d + 44); t->dis = uc4(d + 48); t->np = uc4(d + 52); t->cid = uc8(d + 56); t->fl = d[80]; uint32_t ph = uc4(d + 84), nph = uc4(d + 96); t->psz = uc8(d + 88);
  uint64_t a = t->hs, z = (uint64_t)t->hs + 22ull * t->ne + 4ull * ph + 4ull * nph + 12ull * t->nb + (uint64_t)t->ncm * t->cml; if (t->ver < 3 || t->hs != 144 || t->cml > 256 || t->ncm > 16 || !t->bs || z > t->n) { uc_free(t); return -1; }
  t->ids = d + a; a += 12ull * t->ne; t->ol = d + a; a += 10ull * t->ne + 4ull * ph + 4ull * nph; t->bl = d + a; a += 12ull * t->nb; t->me = d + a; a += (uint64_t)t->ncm * t->cml;
  if (t->fl & 4) { if (a + 4 > t->n) { uc_free(t); return -1; } a += 4 + 2ull * uc4(d + a) + 20ull * t->nb; } if (a + t->dis > t->n) { uc_free(t); return -1; } t->dir = d + a; a += t->dis; t->meta = d + a; t->mz = t->ver >= 8 ? 24 : 33; if (a + (uint64_t)t->mz * t->ne > t->n) { uc_free(t); return -1; } if (!t->np) t->np = 1; return 0;
}
static void uc_part(const char *utoc, uint32_t k, char *o) { snprintf(o, P, "%.*s", (int)(strlen(utoc) - 5), utoc); char e[24]; if (k) snprintf(e, sizeof e, "_s%u.ucas", k); else strcpy(e, ".ucas"); strncat(o, e, P - strlen(o) - 1); }
static int uc_blocks(const uct *t, uint32_t i, uint32_t *f, uint32_t *c) { uint64_t o = uc5(t->ol + i * 10ull), l = uc5(t->ol + i * 10ull + 5); *f = (uint32_t)(o / t->bs); *c = (uint32_t)((l + t->bs - 1) / t->bs); return o % t->bs || (uint64_t)*f + *c > t->nb ? -1 : 0; }
#define UCB_OFF(b) (uc5x(b))
static uint64_t uc5x(const uint8_t *b) { return uc8(b) & 0xFFFFFFFFFFull; }
static uint32_t uc_cz(const uint8_t *b) { return b[5] | b[6] << 8 | (uint32_t)b[7] << 16; }
/* one entry's bytes as they are stored, when nothing is packed or locked */
static uint8_t *uc_plain(const uct *t, uint32_t i, const char *utoc, size_t *n) {
  uint32_t f, c; if ((t->fl & 2) || uc_blocks(t, i, &f, &c)) return 0; uint64_t l = uc5(t->ol + i * 10ull + 5); if (l > 1 << 28) return 0; uint8_t *o = malloc(l + 16 + t->bs); size_t at = 0; int h = -1; uint32_t hp = ~0u; if (!o) return 0;
  for (uint32_t k = 0; k < c; k++) { const uint8_t *b = t->bl + (f + k) * 12ull; uint64_t p = uc5x(b); uint32_t z = uc_cz(b), pt = t->np > 1 && t->psz ? (uint32_t)(p / t->psz) : 0; if (b[11] || z > t->bs) goto no; if (pt != hp) { char u[P]; if (h >= 0) close(h); uc_part(utoc, pt, u); h = open(u, O_RDONLY); hp = pt; } if (h < 0 || pread(h, o + at, z, (off_t)(t->np > 1 && t->psz ? p % t->psz : p)) != (ssize_t)z) goto no; at += z; }
  if (h >= 0) close(h); if (at < l) { free(o); return 0; } *n = l; return o;
no: if (h >= 0) close(h); free(o); return 0;
}
static uint8_t *uc_head(const uct *t, const char *utoc, size_t *n) { for (uint32_t i = 0; i < t->ne; i++) if (t->ids[i * 12 + 11] == 6 || (t->ver < 4 && t->ids[i * 12 + 11] == 10)) return uc_plain(t, i, utoc, n); return 0; }
/* the packages a container lists, with what each of them needs */
static int uc_pk(const uint8_t *h, size_t n, ucp **o, size_t *rest) {
  *o = 0; if (!h || n < 24 || uc4(h) != 0x496F436E) return -1; uint32_t v = uc4(h + 4), c = uc4(h + 16); if (v > 5 || 20 + 8ull * c + 4 > n) return -1; uint32_t z = uc4(h + 20 + 8ull * c), es = v >= 3 ? 16 : 24; const uint8_t *e = h + 24 + 8ull * c; if (24 + 8ull * c + z > n || (uint64_t)es * c > z) return -1;
  ucp *p = calloc(c + 1, sizeof *p); if (!p) return -1; for (uint32_t i = 0; i < c; i++) { const uint8_t *q = e + (uint64_t)es * i; p[i].id = uc8(h + 20 + 8ull * i); if (es == 24) { memcpy(p[i].fx, q, 8); q += 8; } p[i].ni = uc4(q); p[i].ns = uc4(q + 8); const uint8_t *a = q + uc4(q + 4), *b = q + 8 + uc4(q + 12);
    if ((p[i].ni && (a + 8ull * p[i].ni > e + z)) || (p[i].ns && (b + 20ull * p[i].ns > e + z))) { free(p); return -1; } p[i].im = a; p[i].sh = b; }
  *o = p; *rest = 24 + 8ull * c + z; return (int)c;
}
static int uc_same(const ucp *a, const ucp *b) { return a->ni == b->ni && a->ns == b->ns && (!a->ni || !memcmp(a->im, b->im, 8ull * a->ni)) && (!a->ns || !memcmp(a->sh, b->sh, 20ull * a->ns)); }
static size_t uc_names(const uint8_t *h, size_t n, size_t at) { if (at + 4 > n) return 0; uint32_t c = uc4(h + at); if (!c) return at + 4; if (at + 16 > n) return 0; uint64_t e = at + 16 + 10ull * c + uc4(h + at + 4); return e > n ? 0 : e; }
/* the same list with the mod's packages in it. Soft references are only used by Unreal's own tools, so they go */
static uint8_t *uc_hmerge(const uint8_t *h, size_t n, const ucp *add, int na, size_t *on) {
  ucp *p; size_t rest; int c = uc_pk(h, n, &p, &rest); if (c < 0) return 0; uint32_t v = uc4(h + 4), es = v >= 3 ? 16 : 24; ucp *q = realloc(p, (c + na + 1) * sizeof *q); if (!q) { free(p); return 0; } p = q; int m = c;
  for (int i = 0; i < na; i++) { int k = 0; while (k < m && p[k].id != add[i].id) k++; p[k] = add[i]; if (k == m) m++; }
  uint64_t z = (uint64_t)es * m; for (int i = 0; i < m; i++) z += 8ull * p[i].ni + 20ull * p[i].ns; z = (z + 7) & ~7ull; size_t tail = n - rest, all = 24 + 8ull * m + z + tail + 64; uint8_t *o = calloc(1, all); if (!o) { free(p); return 0; }
  memcpy(o, h, 16); uint32_t w = (uint32_t)m; memcpy(o + 16, &w, 4); for (int i = 0; i < m; i++) memcpy(o + 20 + 8ull * i, &p[i].id, 8); w = (uint32_t)z; memcpy(o + 20 + 8ull * m, &w, 4); uint8_t *e = o + 24 + 8ull * m; uint64_t at = (uint64_t)es * m;
  for (int i = 0; i < m; i++) { uint8_t *t = e + (uint64_t)es * i; if (es == 24) { memcpy(t, p[i].fx, 8); t += 8; } uint32_t f[4] = { p[i].ni, 0, p[i].ns, 0 }; if (p[i].ni) { f[1] = (uint32_t)(e + at - t); memcpy(e + at, p[i].im, 8ull * p[i].ni); at += 8ull * p[i].ni; } if (p[i].ns) { f[3] = (uint32_t)(e + at - (t + 8)); memcpy(e + at, p[i].sh, 20ull * p[i].ns); at += 20ull * p[i].ns; } memcpy(t, f, 16); }
  size_t z2 = 24 + 8ull * m + z; free(p); if (v < 4) { memcpy(o + z2, h + rest, tail); *on = z2 + tail; return o; }
  /* optional packages, names, localized packages, redirects; then where the soft references lie */
  size_t r = rest; int ok = r + 8 <= n; if (ok) { uint32_t k = uc4(h + r); r += 4 + 8ull * k; ok = r + 4 <= n; if (ok) { k = uc4(h + r); r += 4 + (size_t)k; r = uc_names(h, n, r); ok = r && r + 4 <= n; if (ok) { r += 4 + 16ull * uc4(h + r); ok = r + 4 <= n; if (ok) { r += 4 + 24ull * uc4(h + r); ok = r <= n; } } } } if (!ok) { free(o); return 0; }
  memcpy(o + z2, h + rest, r - rest); z2 += r - rest; if (v >= 5) { uint64_t s[2] = { z2 + 16, 4 }; memcpy(o + z2, s, 16); z2 += 16; } z2 += 4; *on = (z2 + 15) & ~(size_t)15; return o;
}
/* ---- a container in the making ---- */
typedef struct { const uct *t; uint8_t *ids, *ol, *bl, *meta, *me; uint32_t ne, nb, ncm, np; uint64_t psz, pos, base; int f, bad, moved; } ucw;
static int uc_begin(ucw *w, const uct *t, uint32_t ae, uint32_t ab) { memset(w, 0, sizeof *w); w->f = -1; w->t = t; w->ne = t->ne; w->nb = t->nb; w->ncm = t->ncm; w->np = t->np; w->psz = t->psz; w->ids = malloc(12ull * (t->ne + ae)); w->ol = malloc(10ull * (t->ne + ae)); w->meta = calloc(t->ne + ae, t->mz); w->bl = malloc(12ull * (t->nb + ab)); w->me = calloc(16, t->cml ? t->cml : 32); if (!w->ids || !w->ol || !w->meta || !w->bl || !w->me) return -1; memcpy(w->ids, t->ids, 12ull * t->ne); memcpy(w->ol, t->ol, 10ull * t->ne); memcpy(w->meta, t->meta, (size_t)t->mz * t->ne); memcpy(w->bl, t->bl, 12ull * t->nb); memcpy(w->me, t->me, (size_t)t->ncm * t->cml); return 0; }
static void uc_end(ucw *w) { free(w->ids); free(w->ol); free(w->meta); free(w->bl); free(w->me); if (w->f >= 0) close(w->f); memset(w, 0, sizeof *w); w->f = -1; }
static void uc_wr(ucw *w, const void *d, size_t n) { const char *q = d; while (n && !w->bad) { ssize_t k = write(w->f, q, n); if (k <= 0) { if (k < 0 && errno == EINTR) continue; w->bad = 1; } else { q += k; n -= k; w->pos += k; } } }
static void uc_pad(ucw *w) { static const uint8_t z[16]; if (w->pos & 15) uc_wr(w, z, 16 - (w->pos & 15)); }
static uint32_t uc_slot(ucw *w, uint32_t e, const uint8_t *id, uint64_t len) { if (e == ~0u) e = w->ne++; memcpy(w->ids + e * 12ull, id, 12); uc5w(w->ol + e * 10ull, (uint64_t)w->nb * w->t->bs); uc5w(w->ol + e * 10ull + 5, len); memset(w->meta + (size_t)e * w->t->mz, 0, w->t->mz); return e; }
static void uc_blk(ucw *w, uint32_t cz, uint32_t uz, uint8_t m) { uint8_t *b = w->bl + w->nb++ * 12ull; uint64_t o = w->base + w->pos; for (int i = 0; i < 5; i++) b[i] = (uint8_t)(o >> i * 8); b[5] = cz; b[6] = cz >> 8; b[7] = cz >> 16; b[8] = uz; b[9] = uz >> 8; b[10] = uz >> 16; b[11] = m; }
static int uc_method(ucw *w, const uct *s, uint8_t m) { if (!m) return 0; if (m > s->ncm) return -1; char n[64]; snprintf(n, sizeof n, "%.*s", (int)(s->cml < 63 ? s->cml : 63), (const char *)s->me + (m - 1) * s->cml); uint32_t cm = w->t->cml ? w->t->cml : 32; for (uint32_t i = 0; i < w->ncm; i++) if (!strncasecmp((char *)w->me + i * cm, n, cm)) return (int)i + 1; if (w->ncm >= 15 || w->t->cml != 32) return -1; snprintf((char *)w->me + w->ncm * cm, cm, "%s", n); return (int)++w->ncm; }
static void uc_take(ucw *w, const uct *s, const char *utoc, int *h, uint32_t i, uint32_t at) {     /* one piece of the mod, as it is */
  uint32_t f, c; if (uc_blocks(s, i, &f, &c) || s->np > 1) { w->bad = 1; return; } if (*h < 0) { char u[P]; uc_part(utoc, 0, u); *h = open(u, O_RDONLY); } uint32_t e = uc_slot(w, at, s->ids + i * 12ull, uc5(s->ol + i * 10ull + 5)); uint8_t *b = malloc(s->bs * 2u); int cp = 0;
  for (uint32_t k = 0; k < c && !w->bad; k++) { const uint8_t *q = s->bl + (f + k) * 12ull; uint32_t z = uc_cz(q); int m = uc_method(w, s, q[11]); if (!b || m < 0 || z > s->bs * 2u || *h < 0 || pread(*h, b, z, (off_t)uc5x(q)) != (ssize_t)z) { w->bad = 1; break; } cp |= m; uc_pad(w); uc_blk(w, z, q[8] | q[9] << 8 | (uint32_t)q[10] << 16, (uint8_t)m); uc_wr(w, b, z); }
  free(b); if (cp) w->meta[(size_t)e * w->t->mz + (w->t->ver >= 8 ? 20 : 32)] |= 1;
}
static void uc_raw(ucw *w, uint32_t e, const uint8_t *id, const uint8_t *d, size_t n) { uc_slot(w, e, id, n); uint32_t bs = w->t->bs; for (size_t at = 0; at < n && !w->bad; at += bs) { uint32_t z = n - at < bs ? (uint32_t)(n - at) : bs; uc_pad(w); uc_blk(w, z, z, 0); uc_wr(w, d + at, z); } }
static int uc_write(ucw *w, const char *f) {
  const uct *t = w->t; uint8_t h[144]; memcpy(h, t->d, 144); uint32_t v; 
#define U4(o, x) do { v = (uint32_t)(x); memcpy(h + (o), &v, 4); } while (0)
  U4(24, w->ne); U4(28, w->nb); U4(36, w->ncm); U4(40, t->cml ? t->cml : 32); U4(52, w->np); U4(84, 0); U4(96, 0); memcpy(h + 88, &w->psz, 8); if (w->ncm) h[80] |= 1;
#undef U4
  sb b = { 0 }; sbn(&b, (char *)h, 144); sbn(&b, (char *)w->ids, 12ull * w->ne); sbn(&b, (char *)w->ol, 10ull * w->ne); sbn(&b, (char *)w->bl, 12ull * w->nb); sbn(&b, (char *)w->me, (size_t)w->ncm * (t->cml ? t->cml : 32)); sbn(&b, (char *)t->dir, t->dis); sbn(&b, (char *)w->meta, (size_t)w->ne * t->mz); size_t used = (size_t)(t->meta - t->d) + (size_t)t->ne * t->mz; if (t->n > used) sbn(&b, (char *)t->d + used, t->n - used);
  int r = mkparent(f) || spit(f, b.s, b.n); free(b.s); return r ? -1 : 0;
}
/* ---- what this console allows, looked at from outside while the game runs ---- */
static void reach_f(const char *id, char *o) { snprintf(o, P, HOME "/index/%s.reach", id); }
static int reach(const char *id, int *opens, int *listed, int *swaps) { char f[P]; reach_f(id, f); char *t = slurp(f, 200, 0); if (!t) t = slurp(HOME "/index/console.reach", 200, 0); *opens = *listed = *swaps = -1; int r = t && sscanf(t, "%d %d %d", opens, listed, swaps) == 3; free(t); return r; }
typedef struct { const char *lay, *app; gmap *m; int no, nl, nn, so, sn, k, ut; } rcx;
static int rc_cb(const char *full, const char *rel, off_t size, void *u) {
  rcx *c = u; if (!strncasecmp(rel, "fakelib", 7) || c->k > 400) return 0; c->k++; char l[P], a[P]; snprintf(l, sizeof l, "%s", rel); lower(l); int has = map_exact(c->m, l) >= 0; if (snprintf(a, sizeof a, "%s/%s", c->app, rel) >= (int)sizeof a) return 0; uint8_t x[64] = { 0 }, y[64] = { 1 }; int f = open(a, O_RDONLY), g = open(full, O_RDONLY), ok = 0; struct stat s; if (f >= 0 && g >= 0 && !fstat(f, &s) && s.st_size == size) { ssize_t n = pread(f, x, 64, size > 64 ? size - 64 : 0), q = pread(g, y, 64, size > 64 ? size - 64 : 0); ok = n == q && n >= 0 && !memcmp(x, y, n); } if (f >= 0) close(f); if (g >= 0) close(g);
  if (has) { c->sn++; c->so += ok; return 0; } c->nn++; c->ut += !strcmp(ext(l), ".utoc"); c->no += ok; char d[P]; snprintf(d, sizeof d, "%s", a); char *b = strrchr(d, '/'); if (!b) return 0; *b++ = 0; DIR *q = opendir(d); struct dirent *e; int in_ = 0; while (q && !in_ && (e = readdir(q))) in_ = !strcasecmp(e->d_name, b); if (q) closedir(q); c->nl += in_; return 0;
}
static int app_now(const char *id, char *o) { for (int i = 0; i < 10; i++) { snprintf(o, P, ROOTFS "/mnt/sandbox/%s_%03d/app0", id, i); if (isdir(o)) return 1; } return 0; }
static int reach_look(gmap *m, const char *id, const char *lay) {
  rcx c = { lay, 0, m, 0, 0, 0, 0, 0, 0, 0 }; char app[P], f[P], t[200]; if (!*lay || !isdir(lay) || !app_now(id, app)) return 0; c.app = app; walk(lay, "", 0, rc_cb, &c); int o, l, s; reach(id, &o, &l, &s); if (c.nn) { o = c.no == c.nn; l = c.nl == c.nn; } if (c.sn) s = c.so == c.sn; if (!c.nn && !c.sn) return 0;
  reach_f(id, f); snprintf(t, sizeof t, "%d %d %d\nnew files: %d, %d open, %d listed; swapped: %d, %d in place\n", o, l, s, c.nn, c.no, c.nl, c.sn, c.so); spit(f, t, strlen(t)); spit(HOME "/index/console.reach", t, strlen(t)); snprintf(f, sizeof f, UEDIR "/%s", id); mkdirs(f); chmod(UEDIR, 0777); chmod(f, 0777); snprintf(f, sizeof f, UEDIR "/%s/reach.txt", id); spit(f, t, strlen(t)); return 1 + (c.ut > 0);
}
/* ---- the game's own containers, kept while it's open ---- */
#define UC_MAX (1500ll << 20)
static int uc_win(const char *rel) { const char *b = base(rel); size_t z = strlen(b); return z > 7 && !strcasecmp(b + z - 7, "_P.utoc"); }   /* Unreal reads these after all others */
static int uc_host_ok(const uct *t, off_t uz) { return !(t->fl & 6) && t->np == 1 && uz > 0 && uz <= UC_MAX && t->hd; }
static int uc_keep(gmap *m, const char *id, const char *root) {
  sb inf = { 0 }; int made = 0, op, li, sw; char hb[P] = ""; off_t hz = 0; reach(id, &op, &li, &sw);
  for (int i = 0; i < m->n; i++) { if (strcmp(ext(m->e[i].low), ".utoc") || strstr(m->e[i].low, "global.utoc")) continue; char a[P], b[P], h[P], u[P]; struct stat s, us; if (snprintf(a, sizeof a, "%s/%s", root, m->e[i].path) >= (int)sizeof a) continue; snprintf(b, sizeof b, HOME "/index/%s.io/%.600s", id, m->e[i].path); snprintf(h, sizeof h, "%.990s.hdr", b); uc_part(a, 0, u); if (stat(a, &s) || stat(u, &us)) continue; struct stat bs;
    if (stat(b, &bs) || bs.st_size != s.st_size) { if (s.st_size != m->e[i].size || mkparent(b) || copyfile(a, b)) { unlink(b); continue; } made = 1; unlink(h); }
    uct t; if (uc_read(b, &t)) continue; if (!isfile(h)) { size_t n = 0; uint8_t *d = uc_head(&t, a, &n); if (d) { sb q = { 0 }; int64_t z = us.st_size; sbn(&q, (char *)&z, 8); sbn(&q, (char *)d, n); spit(h, q.s, q.n); free(q.s); free(d); } else { int64_t z = us.st_size; spit(h, (char *)&z, 8); } }
    struct stat hs; sbf(&inf, "%s version %d flags %d parts %u entries %u data %lld\n", m->e[i].path, t.ver, t.fl, t.np, t.ne, (long long)us.st_size); t.hd = !stat(h, &hs) && hs.st_size > 8 ? malloc(1) : 0;
    if (uc_host_ok(&t, us.st_size)) { int better = !*hb || uc_win(m->e[i].path) > uc_win(hb) || (uc_win(m->e[i].path) == uc_win(hb) && (uc_win(hb) ? strcasecmp(base(m->e[i].path), base(hb)) > 0 : strcasecmp(base(m->e[i].path), base(hb)) < 0)); if (better) { snprintf(hb, sizeof hb, "%s", m->e[i].path); hz = us.st_size; } } uc_free(&t); }
  if (op != 1 && *hb) { char a[P], u[P], b[P], o[P]; struct stat s; snprintf(a, sizeof a, "%.500s/%.500s", root, hb); uc_part(a, 0, u); snprintf(o, sizeof o, HOME "/index/%s.io/%.600s", id, hb); uc_part(o, 0, b); if (stat(b, &s) || s.st_size != hz) { if (!copyfile(u, b)) made = 1; else unlink(b); } }
  if (inf.n) { char f[P]; sbf(&inf, "written to: %s\n", *hb ? hb : "none"); snprintf(f, sizeof f, UEDIR "/%s", id); mkdirs(f); chmod(f, 0777); snprintf(f, sizeof f, UEDIR "/%s/containers.txt", id); spit(f, inf.s, inf.n); } free(inf.s); return made;
}
/* ---- put the mods' containers into the game's own ---- */
typedef struct { char f[P]; uct t; uint8_t *hd; size_t hn; ucp *p; int np, h, out; } ucm;
typedef struct { uct *t; int n; } ucl;
typedef struct { uint32_t m, i, bi, nx; int c; } uce;
static int uc_io_cb(const char *full, const char *rel, off_t size, void *u) { ucl *l = u; (void)size; if (strcasecmp(ext(rel), ".utoc") || l->n >= 400) return 0; uct *t = realloc(l->t, (l->n + 1) * sizeof *t); if (!t) return 0; l->t = t; t += l->n; if (uc_read(full, t)) return 0; snprintf(t->rel, P, "%s", rel); char h[P]; snprintf(h, sizeof h, "%.990s.hdr", full); size_t n = 0; uint8_t *d = (uint8_t *)slurp(h, 1 << 28, &n); if (d && n >= 8) { int64_t z; memcpy(&z, d, 8); t->uz = (off_t)z; if (n > 8) { t->hn = n - 8; memmove(d, d + 8, n - 8); t->hd = d; d = 0; } } free(d); l->n++; return 0; }
static int uc_name(const void *a, const void *b) { return strcasecmp(base(((const ucm *)a)->f), base(((const ucm *)b)->f)); }
static uint32_t uc_h(const uint8_t *id, uint32_t mask) { uint64_t v = (uc8(id) ^ uc4(id + 8)) * 0x9E3779B97F4A7C15ull; return (uint32_t)(v >> 40) & mask; }
typedef struct { const char *build; gmap *m; ucm *v; int n; } ucf;
static int uc_mods_cb(const char *full, const char *rel, off_t size, void *u) { ucf *c = u; (void)size; char l[P]; snprintf(l, sizeof l, "%s", rel); lower(l); if (strcmp(ext(l), ".utoc") || map_exact(c->m, l) >= 0 || c->n >= 300) return 0; ucm *v = realloc(c->v, (c->n + 1) * sizeof *v); if (!v) return 0; c->v = v; v += c->n; memset(v, 0, sizeof *v); v->h = -1; if (uc_read(full, &v->t)) return 0; snprintf(v->f, P, "%s", full); c->n++; return 0; }
/* what an installed game won't get to see, once this console has shown that new files don't open there */
typedef struct { gmap *m; int n; } uce2;
static int uc_new_cb(const char *full, const char *rel, off_t size, void *u) { uce2 *c = u; (void)full; (void)size; char l[P]; snprintf(l, sizeof l, "%s", rel); lower(l); c->n += strcmp(l, PROBE) && strncmp(l, "fakelib", 7) && map_exact(c->m, l) < 0; return 0; }
static void uc_lost(const game *g, gmap *m, const char *build, char *said, size_t sn) { int op, li, sw; uce2 c = { m, 0 }; if (strcmp(g->src, "pkg") || *said || !reach(g->id, &op, &li, &sw) || op != 0) return; walk(build, "", 0, uc_new_cb, &c); if (c.n) snprintf(said, sn, "But %d file%s new to the game, and this console doesn't show new files to an installed game. Files that replace the game's own do work.", c.n, c.n == 1 ? " is" : "s are"); }
/* 0: nothing to do or done, -1: failed. said: what the player should know */
static int uc_fit(const game *g, gmap *m, const char *build, char *said, size_t sn) {
  int op, li, sw; if (strcmp(g->src, "pkg") || strcmp(m->engine, "Unreal")) return 0; reach(g->id, &op, &li, &sw); if (op == 1 && li == 1) return 0; if (op < 0) op = 0;
  ucf F = { build, m, 0, 0 }; walk(build, "", 0, uc_mods_cb, &F); if (!F.n) { free(F.v); return 0; } char io[P]; snprintf(io, sizeof io, HOME "/index/%s.io", g->id); ucl L = { 0, 0 }; if (isdir(io)) walk(io, "", 0, uc_io_cb, &L); int rc = 0, left = 0, left2 = 0, host = -1; ucw *W = 0; int *use = 0; uce *E = 0; uint32_t *H = 0; size_t ne = 0;
  if (!L.n) { snprintf(said, sn, "But one step is missing: open the game once and close it again. MADHOUSE does the rest by itself."); goto end; }
  job(-1, "Putting mods into the game's own containers"); qsort(F.v, F.n, sizeof *F.v, uc_name);
  for (int i = 0; i < F.n; i++) { ucm *v = F.v + i; size_t r; v->hd = uc_head(&v->t, v->f, &v->hn); v->np = uc_pk(v->hd, v->hn, &v->p, &r); if (v->np < 0 || v->t.np > 1 || (v->t.fl & 2)) { v->out = 1; left++; continue; } ne += v->t.ne; }
  /* where may the data go? */
  if (!op) for (int i = 0; i < L.n; i++) { char u[P], f[P]; struct stat s; snprintf(f, sizeof f, "%.400s/%.600s", io, L.t[i].rel); uc_part(f, 0, u); if (uc_host_ok(&L.t[i], L.t[i].uz) && !stat(u, &s) && s.st_size == L.t[i].uz) host = i; }
  if (!op && host < 0) { snprintf(said, sn, "But this game's own containers are %s, so MADHOUSE can't add to them on an installed game. The same mods can work with the game as a folder.", L.t[0].fl & 2 ? "locked" : "too big to copy"); goto end; }
  E = malloc((ne + 1) * sizeof *E); W = calloc(L.n, sizeof *W); use = calloc(L.n, sizeof *use); if (!E || !W || !use) { rc = -1; goto end; } size_t n = 0;
  for (int i = 0; i < L.n; i++) W[i].f = -1;
  /* the last mod in the list wins. Each piece goes to the container that has the original */
  uint32_t mask = 1023; while (mask < ne * 2) mask = mask * 2 + 1; if (!(H = malloc((mask + 1ull) * 4))) { rc = -1; goto end; } memset(H, 0xFF, (mask + 1ull) * 4);
#define UID(e) (F.v[(e).m].t.ids + (e).i * 12ull)
  for (int i = F.n - 1; i >= 0; i--) { ucm *v = F.v + i; if (v->out) continue; for (uint32_t k = 0; k < v->t.ne; k++) { const uint8_t *id = v->t.ids + k * 12ull; if (id[11] == 6) continue; uint32_t h = uc_h(id, mask), x = H[h]; while (x != ~0u && memcmp(UID(E[x]), id, 12)) x = E[x].nx; if (x != ~0u) continue; E[n] = (uce){ (uint32_t)i, k, 0, H[h], -1 }; H[h] = (uint32_t)n++; } }
  for (int j = 0; j < L.n; j++) if (!(L.t[j].fl & 4)) for (uint32_t k = 0; k < L.t[j].ne; k++) { const uint8_t *id = L.t[j].ids + k * 12ull; uint32_t x = H[uc_h(id, mask)]; while (x != ~0u && memcmp(UID(E[x]), id, 12)) x = E[x].nx; if (x == ~0u) continue; if (E[x].c < 0 || uc_win(L.t[j].rel) > uc_win(L.t[E[x].c].rel)) { E[x].c = j; E[x].bi = k; } }
  for (size_t q = 0; q < n; q++) if (E[q].c >= 0) use[E[q].c]++;
  if (op) { for (int j = 0; j < L.n; j++) if (!(L.t[j].fl & 6) && L.t[j].hd && (host < 0 || use[j] > use[host])) host = j; if (host < 0) { snprintf(said, sn, "But this game's own containers are locked, so MADHOUSE can't add to them on an installed game. The same mods can work with the game as a folder."); goto end; } }
  /* With only one container to write to, its list of needs counts only where Unreal reads it last. Elsewhere the two lists must agree */
  if (!op) for (size_t q = 0; q < n; q++) { if (E[q].c < 0 || E[q].c == host) continue; const uct *b = L.t + E[q].c, *h = L.t + host; if (uc_win(h->rel) > uc_win(b->rel) || (uc_win(h->rel) == uc_win(b->rel) && (uc_win(h->rel) ? strcasecmp(base(h->rel), base(b->rel)) > 0 : strcasecmp(base(h->rel), base(b->rel)) < 0))) continue;
    ucm *v = F.v + E[q].m; uint64_t id = uc8(v->t.ids + E[q].i * 12ull); ucp *bp = 0; size_t r; int bn = uc_pk(b->hd, b->hn, &bp, &r), x = -1, y = -1; for (int k = 0; k < bn; k++) if (bp[k].id == id) x = k; for (int k = 0; k < v->np; k++) if (v->p[k].id == id) y = k; if (y >= 0 && (x < 0 || !uc_same(&bp[x], &v->p[y]))) { for (size_t z = 0; z < n; z++) if (E[z].m == E[q].m && uc8(F.v[E[z].m].t.ids + E[z].i * 12ull) == id) E[z].c = -9; left2++; } free(bp); }
  for (int j = 0; j < L.n && !rc; j++) { int got = 0; uint32_t ae = 1, ab = 0; for (size_t q = 0; q < n; q++) { if (E[q].c == -9) continue; int to = op && E[q].c >= 0 && !(L.t[E[q].c].fl & 2) && L.t[E[q].c].hd ? E[q].c : host; uint32_t a, c; if (to != j) continue; got = 1; ae++; if (!uc_blocks(&F.v[E[q].m].t, E[q].i, &a, &c)) ab += c; }
    int drop = 0; if (j != host || op) for (size_t q = 0; q < n; q++) drop |= E[q].c == j && !(op && !(L.t[j].fl & 2) && L.t[j].hd); if (!got && !drop) continue; uct *t = L.t + j; char o[P], d[P], f[P]; snprintf(o, sizeof o, "%.500s/%.500s", build, t->rel); ucw *w = W + j; ab += (uint32_t)((t->hn + 64) / t->bs) + 4; for (int i = 0; i < F.n; i++) ab += (uint32_t)(F.v[i].hn / t->bs) + 1;
    if (uc_begin(w, t, ae, ab)) { rc = -1; break; }
    if (got) { if (op) { uint32_t pt = t->np; uint64_t big = t->hn + 64 + 16ull * ab; for (int i = 0; i < F.n; i++) { char u[P]; struct stat us; uc_part(F.v[i].f, 0, u); if (!stat(u, &us)) big += (uint64_t)us.st_size + F.v[i].hn; } if (pt == 1) { if (big < (uint64_t)t->uz) big = (uint64_t)t->uz; w->psz = (big + 0xFFFF) & ~0xFFFFull; } else if (big > t->psz) { rc = -1; break; } w->base = pt * w->psz; w->np = pt + 1; uc_part(o, pt, d); mkparent(d); w->f = open(d, O_WRONLY | O_CREAT | O_TRUNC, 0666); } else { snprintf(f, sizeof f, "%.400s/%.600s", io, t->rel); char u[P]; uc_part(f, 0, u); uc_part(o, 0, d); if (mkparent(d) || copyfile(u, d)) { rc = -1; break; } w->f = open(d, O_WRONLY); w->pos = (uint64_t)lseek(w->f, 0, SEEK_END); } if (w->f < 0) { rc = -1; break; }
      ucp *add = 0; int na = 0; for (size_t q = 0; q < n && !w->bad; q++) { if (E[q].c == -9) continue; int to = op && E[q].c >= 0 && !(L.t[E[q].c].fl & 2) && L.t[E[q].c].hd ? E[q].c : host; if (to != j) continue; ucm *v = F.v + E[q].m; if (v->t.bs != t->bs) { w->bad = 1; break; } uc_take(w, &v->t, v->f, &v->h, E[q].i, E[q].c == j ? E[q].bi : ~0u); const uint8_t *id = v->t.ids + E[q].i * 12ull; if (id[11] != 1 && id[11] != 2) continue; uint64_t pi = uc8(id); int dup = 0; for (int k = 0; k < na && !dup; k++) dup = add[k].id == pi; for (int k = 0; k < v->np && !dup; k++) if (v->p[k].id == pi) { ucp *a2 = realloc(add, (na + 1) * sizeof *a2); if (!a2) { w->bad = 1; break; } add = a2; add[na++] = v->p[k]; break; } }
      if (na && !w->bad) { size_t hz = 0; uint8_t *h = uc_hmerge(t->hd, t->hn, add, na, &hz); uint32_t hi = ~0u; for (uint32_t k = 0; k < t->ne; k++) if (t->ids[k * 12ull + 11] == 6) hi = k; if (h && hi != ~0u) uc_raw(w, hi, t->ids + hi * 12ull, h, hz); else w->bad = 1; free(h); } free(add); }
    for (size_t q = 0; q < n; q++) if (E[q].c == j && !(got && (op ? !(t->fl & 2) && t->hd != 0 : j == host))) { w->ids[E[q].bi * 12ull + 11] = 0; w->ids[E[q].bi * 12ull + 10] ^= 0x5A; }     /* the original steps aside */
    if (w->bad || uc_write(w, o)) rc = -1; }
  if (!rc) for (int i = 0; i < F.n; i++) { if (F.v[i].out) continue; char u[P]; unlink(F.v[i].f); uc_part(F.v[i].f, 0, u); unlink(u); size_t z = strlen(u); strcpy(u + z - 5, ".sig"); unlink(u); strcpy(u + z - 5, ".pak"); struct stat s; if (!stat(u, &s) && s.st_size < 4096) unlink(u); }
  if (!rc && left && !left2) snprintf(said, sn, "But %d of these mods %s packed in a way that can't go into an installed game.", left, left == 1 ? "is" : "are");
  if (!rc && left2) snprintf(said, sn, "%d part%s of these mods need%s more than this installed game can be given, so %s left out.", left2, left2 == 1 ? "" : "s", left2 == 1 ? "s" : "", left2 == 1 ? "it is" : "they are");
end: for (int i = 0; i < F.n; i++) { if (F.v[i].h >= 0) close(F.v[i].h); uc_free(&F.v[i].t); free(F.v[i].hd); free(F.v[i].p); } free(F.v); if (W) for (int i = 0; i < L.n; i++) uc_end(W + i); for (int i = 0; i < L.n; i++) uc_free(L.t + i); free(L.t); free(W); free(use); free(E); free(H); return rc;
}

/* Does a mod belong to this game although its folder has another name? PS5 versions often keep the title they were made under. The
 * numbers in its table of contents come from the files' names, and are the same on PC and console. 1 yes, 0 no, -1 not known yet */
static void uc_aliasf(const char *tid, char *o) { snprintf(o, P, HOME "/index/%s.alias", tid); }
static int uc_alias(const char *tid, const char *proj) { char f[P], w[80]; uc_aliasf(tid, f); char *t = slurp(f, 4096, 0); snprintf(w, sizeof w, "\n%.64s\n", proj); int r = t && strstr(t, w) != 0; free(t); return r; }
static int uc_fits0(const char *utoc, const char *tid, const char *proj);
/* "LEGOBatmanLotDK" is LEGO Batman: Legacy of the Dark Knight: whole words from the title, and first letters for the rest */
static int titled(const char *proj, const char *title) {
  char q[80], w[24][40]; int n = 0, nw = 0, k = 0; for (const char *c = proj; *c && n < 79; c++) if (isalnum((uint8_t)*c)) q[n++] = tolower((uint8_t)*c); q[n] = 0;
  for (const char *c = title; ; c++) { if (isalnum((uint8_t)*c)) { if (k < 39) w[nw][k++] = tolower((uint8_t)*c); } else if (*c != '\'' || !*c) { if (k) { w[nw][k] = 0; k = 0; if (++nw == 24) break; } if (!*c) break; } }
  int at = 0, full = 0; for (int i = 0; i < nw && at < n; i++) { int z = strlen(w[i]); if (!strncmp(q + at, w[i], z)) { at += z; full += z; } else if (q[at] == w[i][0]) at++; }
  return n >= 4 && at == n && full >= 4;
}
static int uc_fits(const char *utoc, const char *tid, const char *proj) { int r = uc_fits0(utoc, tid, proj); game g; return !r && getgame(tid, &g) && titled(proj, g.name) ? -1 : r; }
static int uc_fits0(const char *utoc, const char *tid, const char *proj) {
  if (!okid(tid) || !*proj) return -1; if (uc_alias(tid, proj)) return 1; char f[P], io[P]; snprintf(f, sizeof f, "%s", utoc); if (!strcasecmp(ext(f), ".pak")) { strcpy(f + strlen(f) - 4, ".utoc"); if (!isfile(f)) return 0; } if (strcasecmp(ext(f), ".utoc")) return -1; snprintf(io, sizeof io, HOME "/index/%s.io", tid); if (!isdir(io)) return -1;
  uct t; if (uc_read(f, &t)) return -1; ucl L = { 0, 0 }; walk(io, "", 0, uc_io_cb, &L); int r = L.n ? 0 : -1; uint32_t mask = 255; while (mask < t.ne * 2) mask = mask * 2 + 1; uint32_t *H = calloc(mask + 1ull, 4); for (uint32_t i = 0; H && i < t.ne; i++) { if (t.ids[i * 12ull + 11] == 6) continue; uint32_t h = uc_h(t.ids + i * 12ull, mask); while (H[h]) h = (h + 1) & mask; H[h] = i + 1; }
  for (int j = 0; H && j < L.n && !r; j++) for (uint32_t k = 0; k < L.t[j].ne && !r; k++) { uint32_t h = uc_h(L.t[j].ids + k * 12ull, mask); while (H[h] && !r) { r = !memcmp(t.ids + (H[h] - 1) * 12ull, L.t[j].ids + k * 12ull, 12); h = (h + 1) & mask; } }
  free(H); for (int j = 0; j < L.n; j++) uc_free(L.t + j); free(L.t); uc_free(&t); if (r == 1) { uc_aliasf(tid, f); char *o = slurp(f, 4096, 0); sb b = { 0 }; sbf(&b, "%s%.64s\n", o && *o ? o : "\n", proj); spit(f, b.s, b.n); free(b.s); free(o); } return r;
}

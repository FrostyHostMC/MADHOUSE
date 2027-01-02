/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Does an Unreal mod fit this build of the game? A packed asset names the classes and functions of the game's program by number, and the
 * other assets it loads. Both lists are in the game, so what a mod asks for and the game doesn't have can be counted before it is played.
 * The usual reason is a mod made for a newer or older version, and the usual result a crash while loading. Nothing here is per game. */
#pragma once
/* one entry of a container, unpacked */
static uint8_t *ue_get(const uct *t, uint32_t i, const char *utoc, size_t *n) {
  uint32_t f, c; if ((t->fl & 2) || uc_blocks(t, i, &f, &c)) return 0; uint64_t l = uc5(t->ol + i * 10ull + 5); if (!l || l > 1u << 28) return 0; uint8_t *o = malloc(l + t->bs + 64), *z = malloc(t->bs * 2u + 64); size_t at = 0; int h = -1, ok = o && z; uint32_t hp = ~0u;
  for (uint32_t k = 0; k < c && ok; k++) { const uint8_t *b = t->bl + (f + k) * 12ull; uint64_t p = uc5x(b); uint32_t cz = uc_cz(b), uz = b[8] | b[9] << 8 | (uint32_t)b[10] << 16, pt = t->np > 1 && t->psz ? (uint32_t)(p / t->psz) : 0; if (uz > t->bs || cz > t->bs * 2u || at + uz > l + t->bs || b[11] > t->ncm) { ok = 0; break; }
    if (pt != hp) { char u[P]; if (h >= 0) close(h); uc_part(utoc, pt, u); h = open(u, O_RDONLY); hp = pt; } if (h < 0 || pread(h, z, cz, (off_t)(t->np > 1 && t->psz ? p % t->psz : p)) != (ssize_t)cz) { ok = 0; break; }
    if (!b[11]) { if (cz != uz) ok = 0; else memcpy(o + at, z, uz); } else { const char *m = (const char *)t->me + (b[11] - 1) * t->cml; if (!strncasecmp(m, "Oodle", 5)) ok = oodle_decode(z, cz, o + at, uz) == (int)uz; else if (!strncasecmp(m, "Zlib", 4)) { uLongf q = uz; ok = uncompress(o + at, &q, z, cz) == Z_OK && q == uz; } else ok = 0; } at += uz; }
  if (h >= 0) close(h); free(z); if (!ok || at < l) { free(o); return 0; } *n = l; return o; }
static int u64cmp(const void *a, const void *b) { uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b; return x < y ? -1 : x > y; }
static int u64has(const uint64_t *v, size_t n, uint64_t k) { return n && bsearch(&k, v, n, 8, u64cmp) != 0; }
typedef struct { uint64_t *v; size_t n, c; } u64l;
static void u64add(u64l *l, uint64_t k) { if (l->n == l->c) { l->c = l->c * 2 + 1024; uint64_t *q = realloc(l->v, l->c * 8); if (!q) { l->c = l->n; return; } l->v = q; } l->v[l->n++] = k; }
/* the game's classes and packages, read once while its files are open. 1: new */
static int ue_lists(gmap *m, const char *id, const char *root) {
  char fs[P], fp[P], ts[40]; snprintf(fs, sizeof fs, HOME "/index/%s.classes", id); snprintf(fp, sizeof fp, HOME "/index/%s.packs", id); struct stat s, g; (void)ts; int gi = -1; for (int i = 0; i < m->n && gi < 0; i++) if (!strcmp(base(m->e[i].low), "global.utoc")) gi = i; if (gi < 0) return 0;
  char a[P]; if (snprintf(a, sizeof a, "%s/%s", root, m->e[gi].path) >= (int)sizeof a || stat(a, &g)) return 0; if (!stat(fs, &s) && s.st_mtime >= g.st_mtime && s.st_size > 0) return 0;
  uct t; if (uc_read(a, &t)) return 0; u64l S = { 0 }, K = { 0 }; for (uint32_t i = 0; i < t.ne; i++) { if (t.ids[i * 12ull + 11] != 5) continue; size_t n = 0; uint8_t *d = ue_get(&t, i, a, &n); size_t at = d ? uc_names(d, n, 0) : 0; if (at && at + 4 <= n) { uint32_t c = uc4(d + at); at += 4; if (at + 32ull * c <= n) for (uint32_t k = 0; k < c; k++) u64add(&S, uc8(d + at + 32ull * k + 8)); } free(d); break; } uc_free(&t);
  if (!S.n) { free(S.v); return 0; } int whole = 1; for (int i = 0; i < m->n && whole; i++) { if (strcmp(ext(m->e[i].low), ".utoc") || i == gi || snprintf(a, sizeof a, "%s/%s", root, m->e[i].path) >= (int)sizeof a) continue; if (uc_read(a, &t)) { whole = 0; break; } int got = 0, any = 0; for (uint32_t k = 0; k < t.ne; k++) { any |= t.ids[k * 12ull + 11] == 1; if (t.ids[k * 12ull + 11] != 6) continue; size_t n = 0, r; uint8_t *d = ue_get(&t, k, a, &n); ucp *p = 0; int c = uc_pk(d, n, &p, &r); for (int q = 0; q < c; q++) u64add(&K, p[q].id); got = c >= 0; free(p); free(d); break; } if (any && !got) whole = 0; uc_free(&t); }
  qsort(S.v, S.n, 8, u64cmp); spit(fs, (char *)S.v, S.n * 8); if (whole && K.n) { qsort(K.v, K.n, 8, u64cmp); spit(fp, (char *)K.v, K.n * 8); } else unlink(fp); free(S.v); free(K.v); return 1; }
typedef struct { uint64_t *s, *p; size_t ns, np; u64l bad, own, need; int k, read; } uneed;
static int un_own(const char *full, const char *rel, off_t size, void *u) { uneed *x = u; (void)size; uct t; if (strcasecmp(ext(rel), ".utoc") || uc_read(full, &t)) return 0; for (uint32_t i = 0; i < t.ne; i++) if (t.ids[i * 12ull + 11] == 1) u64add(&x->own, uc8(t.ids + i * 12ull)); uc_free(&t); return 0; }
static int un_cb(const char *full, const char *rel, off_t size, void *u) {
  uneed *x = u; (void)size; uct t; if (strcasecmp(ext(rel), ".utoc") || uc_read(full, &t)) return 0; for (uint32_t i = 0; i < t.ne; i++) { int ty = t.ids[i * 12ull + 11]; if (ty != 1 && ty != 6) continue; size_t n = 0; uint8_t *d = ue_get(&t, i, full, &n); if (!d) continue;
    if (ty == 6) { ucp *p = 0; size_t r; int c = uc_pk(d, n, &p, &r); for (int q = 0; q < c; q++) for (uint32_t k = 0; k < p[q].ni; k++) u64add(&x->need, uc8(p[q].im + 8ull * k)); free(p); }
    else if (n > 40) { uint32_t a = uc4(d + 28), b = uc4(d + 32); x->k++; if (a && a <= b && b <= n && !((b - a) & 7)) { int miss = 0; x->read++; for (uint32_t at = a; at < b; at += 8) { uint64_t v = uc8(d + at); if (v >> 62 == 1 && !u64has(x->s, x->ns, v)) { miss++; u64add(&x->bad, v); } } (void)miss; } } free(d); } uc_free(&t); return 0; }
static size_t u64uniq(u64l *l) { if (!l->n) return 0; qsort(l->v, l->n, 8, u64cmp); size_t n = 1; for (size_t i = 1; i < l->n; i++) if (l->v[i] != l->v[n - 1]) l->v[n++] = l->v[i]; return l->n = n; }
static void ue_needf(char *o, const char *tid, const char *mid) { moddir(o, tid, mid, "needs.txt"); }
/* what a mod asks for that this game hasn't got; kept beside the mod. 1: something is missing */
static int ue_needs(const char *tid, const char *mid) {
  char f[P], o[P]; ue_needf(o, tid, mid); snprintf(f, sizeof f, HOME "/index/%s.classes", tid); uneed x; memset(&x, 0, sizeof x); size_t n = 0; x.s = (uint64_t *)slurp(f, 64 << 20, &n); x.ns = n / 8; if (!x.ns) { free(x.s); unlink(o); return 0; } snprintf(f, sizeof f, HOME "/index/%s.packs", tid); n = 0; x.p = (uint64_t *)slurp(f, 64 << 20, &n); x.np = n / 8;
  char d[P]; snprintf(d, sizeof d, HOME "/mods/%s", tid); walk(d, "", 0, un_own, &x); moddir(d, tid, mid, "files"); walk(d, "", 0, un_cb, &x); u64uniq(&x.own); size_t bad = u64uniq(&x.bad), np = u64uniq(&x.need), pk = 0; for (size_t i = 0; i < np && x.np; i++) pk += !u64has(x.p, x.np, x.need.v[i]) && !u64has(x.own.v, x.own.n, x.need.v[i]);
  if (x.read && (bad || pk)) { char t[60]; spit(o, t, (size_t)snprintf(t, sizeof t, "%zu %zu %d\n", bad, pk, x.read)); } else unlink(o); free(x.s); free(x.p); free(x.bad.v); free(x.own.v); free(x.need.v); return x.read && (bad || pk); }
static int ue_needy(const char *tid, const char *mid, int *cls, int *pk) { char o[P]; ue_needf(o, tid, mid); char *t = slurp(o, 60, 0); *cls = *pk = 0; int r = t && sscanf(t, "%d %d", cls, pk) == 2; free(t); return r; }
/* Was a mod made before the game's last update? The game's own copy of a file the mod replaces then has names in it the mod's copy has never
 * heard of: new functions, new parts of a screen. Mod tools keep the whole list, so a shorter one means an older file was the start. */
typedef struct { const uint8_t *s; int l; } unm;
static int unmcmp(const void *a, const void *b) { const unm *x = a, *y = b; int l = x->l < y->l ? x->l : y->l, c = memcmp(x->s, y->s, l); return c ? c : x->l - y->l; }
static int ua_names(const uint8_t *d, size_t n, unm **o) {
  *o = 0; for (size_t at = 44; at <= 72 && at + 16 < n; at += 4) { uint32_t c = uc4(d + at); if (!c || c > 1u << 20 || uc8(d + at + 8) != 0xC1640000ull) continue; size_t h = at + 16 + 8ull * c, p = h + 2ull * c; if (p > n) return 0; unm *v = malloc(c * sizeof *v); if (!v) return 0;
    for (uint32_t i = 0; i < c; i++) { uint32_t l = (uint32_t)d[h + 2 * i] << 8 | d[h + 2 * i + 1]; if (l & 0x8000) { l = (l & 0x7fff) * 2; p += p & 1; } if (p + l > n) { free(v); return 0; } v[i].s = d + p; v[i].l = (int)l; p += l; } qsort(v, c, sizeof *v, unmcmp); *o = v; return (int)c; }
  return 0; }
typedef struct { const char *utoc; uct t; int mod; } uag; typedef struct { uag *v; int n, mod; } uagl;
static int ua_cb(const char *full, const char *rel, off_t size, void *u) { uagl *x = u; (void)size; if (strcasecmp(ext(rel), ".utoc")) return 0; uag *q = realloc(x->v, (x->n + 1) * sizeof *q); if (!q) return 0; x->v = q; if (uc_read(full, &q[x->n].t)) return 0; q[x->n].utoc = strdup(full); q[x->n++].mod = x->mod; return 0; }
static void ue_agef(char *o, const char *tid, const char *mid) { moddir(o, tid, mid, "age.txt"); }
static void ue_ages(gmap *m, const char *tid, const char *root, const char *ver) {
  mod *ms; int n = mods_of(tid, &ms), *old = calloc(n + 1, sizeof *old), *all = calloc(n + 1, sizeof *all); char (*wh)[120] = calloc(n + 1, 120); uagl L = { 0 }; double sum = 0;
  for (int i = 0; i < n && old && all && wh; i++) { char o[P], d[P]; ue_agef(o, tid, ms[i].id); char *t = slurp(o, 400, 0); if (t && !strncmp(t, ver, strlen(ver)) && t[strlen(ver)] == '\n') { free(t); continue; } free(t); L.mod = i; moddir(d, tid, ms[i].id, "files"); walk(d, "", 0, ua_cb, &L); all[i] = -1; }
  for (int g = 0; g < m->n && L.n && sum < 300e6; g++) { char a[P]; uct q; if (strcmp(ext(m->e[g].low), ".utoc") || snprintf(a, sizeof a, "%s/%s", root, m->e[g].path) >= (int)sizeof a || uc_read(a, &q)) continue;
    u64l K = { 0 }; for (int j = 0; j < L.n; j++) for (uint32_t i = 0; i < L.v[j].t.ne; i++) if (L.v[j].t.ids[i * 12ull + 11] == 1) u64add(&K, uc8(L.v[j].t.ids + i * 12ull)); u64uniq(&K);
    for (uint32_t k = 0; k < q.ne && sum < 300e6; k++) { const uint8_t *id = q.ids + k * 12ull; if (id[11] != 1 || !u64has(K.v, K.n, uc8(id))) continue; size_t gn = 0; uint8_t *gd = ue_get(&q, k, a, &gn); unm *G = 0; int gc = gd ? ua_names(gd, gn, &G) : 0; sum += gn;
      for (int j = 0; j < L.n && gc; j++) for (uint32_t i = 0; i < L.v[j].t.ne; i++) { if (memcmp(L.v[j].t.ids + i * 12ull, id, 12)) continue; size_t mn = 0; uint8_t *md = ue_get(&L.v[j].t, i, L.v[j].utoc, &mn); unm *M = 0; int mc = md ? ua_names(md, mn, &M) : 0, w = L.v[j].mod, miss = 0; if (mc) { if (all[w] < 0) all[w] = 0; all[w]++;
            for (int z = 0; z < gc; z++) if (!bsearch(&G[z], M, mc, sizeof *M, unmcmp)) { miss++; char *e = wh[w]; size_t el = strlen(e); int fit = G[z].l > 3 && G[z].l < 32 && el + G[z].l + 3 < 110; for (int c = 0; c < G[z].l && fit; c++) fit = isalpha(G[z].s[c]) || G[z].s[c] == '_'; if (fit) { char one[40]; snprintf(one, sizeof one, "%.*s", G[z].l, (const char *)G[z].s); if (!strstr(e, one) && strncmp(one, "K2Node", 6) && strncmp(one, "CallFunc", 8)) snprintf(e + el, 120 - el, "%s%s", el ? ", " : "", one); } }
            old[w] += miss > 0; } free(M); free(md); break; }
      free(G); free(gd); }
    free(K.v); uc_free(&q); }
  for (int i = 0; i < n && old && all && wh; i++) { if (!all[i]) continue; char o[P], t[400]; ue_agef(o, tid, ms[i].id); spit(o, t, (size_t)snprintf(t, sizeof t, "%s\n%d %d\n%s\n", ver, old[i], all[i] < 0 ? 0 : all[i], wh[i])); }
  for (int j = 0; j < L.n; j++) { uc_free(&L.v[j].t); free((void *)L.v[j].utoc); } free(L.v); free(old); free(all); free(wh); free(ms); }
/* 1: the mod starts from older files. k of n, and what this version has that they don't */
static int ue_aged(const char *tid, const char *mid, int *k, int *n, char *what, size_t c) { char o[P]; ue_agef(o, tid, mid); char *t = slurp(o, 400, 0), *l = t ? strchr(t, '\n') : 0; *k = *n = 0; if (c) *what = 0; int r = l && sscanf(l + 1, "%d %d", k, n) == 2 && *k > 0; if (r && (l = strchr(l + 1, '\n'))) { l[1 + strcspn(l + 1, "\n")] = 0; snprintf(what, c, "%s", l + 1); } free(t); return r; }
/* for working out a crash: the game's own copy of each asset a mod replaces, beside the mod's */
typedef struct { void (*put)(void *, const char *, const void *, size_t); void *z; const char *root, *tid; gmap *m; double sum; int n; u64l done; } usmp;
static int us_cb(const char *full, const char *rel, off_t size, void *u) { usmp *x = u; (void)size; uct t; if (strcasecmp(ext(rel), ".utoc") || uc_read(full, &t)) return 0;
  for (int g = 0; g < x->m->n && x->sum < 40e6; g++) { char a[P]; if (strcmp(ext(x->m->e[g].low), ".utoc") || snprintf(a, sizeof a, "%s/%s", x->root, x->m->e[g].path) >= (int)sizeof a) continue; uct q; if (uc_read(a, &q)) continue;
    for (uint32_t i = 0; i < t.ne && x->sum < 40e6 && x->n < 400; i++) { const uint8_t *id = t.ids + i * 12ull; if (id[11] != 1) continue; for (uint32_t k = 0; k < q.ne; k++) { if (memcmp(q.ids + k * 12ull, id, 12)) continue; size_t n; uint8_t *d; char nm[200]; for (int w = 0; w < 2; w++) if ((d = w ? ue_get(&t, i, full, &n) : ue_get(&q, k, a, &n))) { snprintf(nm, sizeof nm, "assets/%016llx.%s", (unsigned long long)uc8(id), w ? "mod" : "game"); x->put(x->z, nm, d, n); x->sum += n; x->n++; free(d); } break; } } uc_free(&q); }
  uc_free(&t); return 0; }

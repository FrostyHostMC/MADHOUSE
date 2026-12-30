/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Games on IO Interactive's Glacier engine (007 First Light, Hitman). The game reads chunkN.rpkg, and over it chunkNpatchM.rpkg up to a
 * number in packagedefinition.txt, which is 0 in the shop version. A PC mod is such a patch file. Every mod gets a free number here, in
 * the order of the list, in its name and in its header, so two mods never fight over one. The game's own list gets the highest number
 * written in and is closed again the way it was. The list's codec was worked out by glacier-modding (RPKG-Tool) and derx05 (MIT). */
#pragma once
static const uint32_t GL_KEYS[][4] = { { 0x71482CF0, 0x5FDC4B9F, 0x86CE569D, 0x0509FC1E }, { 0x30F95282, 0x1F48C419, 0x295F8548, 0x2A78366D } };
static void gl_xtea(uint32_t *v, const uint32_t *k, int enc) {
  uint32_t a = v[0], b = v[1], s = enc ? 0 : 0xC6EF3720u; const uint32_t d = 0x61C88647u;
  for (int i = 0; i < 32; i++) if (enc) { a += ((b << 4 ^ b >> 5) + b) ^ (s + k[s & 3]); s -= d; b += ((a << 4 ^ a >> 5) + a) ^ (s + k[s >> 11 & 3]); } else { b -= ((a << 4 ^ a >> 5) + a) ^ (s + k[s >> 11 & 3]); s += d; a -= ((b << 4 ^ b >> 5) + b) ^ (s + k[s & 3]); }
  v[0] = a; v[1] = b;
}
static uint32_t gl_crc(const char *p, size_t n) { return (uint32_t)crc32(crc32(0, 0, 0), (const Bytef *)p, (uInt)n); }
/* the list in readable form, or 0. key: which one opened it, -1 when it isn't locked */
static char *gl_open(const char *d, size_t n, int *key, size_t *on) {
  size_t z = n > 256 ? 256 : n; int plain = z > 8; for (size_t i = 0; i < z; i++) plain &= (uint8_t)d[i] < 127 && ((uint8_t)d[i] >= 32 || d[i] == '\n' || d[i] == '\r' || d[i] == '\t'); if (plain) { char *o = malloc(n + 1); if (!o) return 0; memcpy(o, d, n); o[n] = 0; *key = -1; *on = n; return o; }
  if (n < 28) return 0; uint32_t crc; memcpy(&crc, d + 16, 4); size_t b = (n - 20) & ~(size_t)7;
  for (int k = 0; k < (int)(sizeof GL_KEYS / sizeof *GL_KEYS); k++) { char *o = malloc(b + 1); if (!o) return 0; memcpy(o, d + 20, b); for (size_t i = 0; i < b; i += 8) { uint32_t v[2]; memcpy(v, o + i, 8); gl_xtea(v, GL_KEYS[k], 0); memcpy(o + i, v, 8); } size_t m = b; while (m && !o[m - 1]) m--; o[m] = 0; if (gl_crc(o, m) == crc) { *key = k; *on = m; return o; } free(o); }
  return 0;
}
static char *gl_close(const char *hdr, const char *t, size_t n, int key, size_t *on) {
  if (key < 0) { char *o = malloc(n + 1); if (o) { memcpy(o, t, n); *on = n; } return o; } size_t b = (n + 7) & ~(size_t)7; char *o = calloc(1, b + 20); if (!o) return 0; memcpy(o, hdr, 16); uint32_t c = gl_crc(t, n); memcpy(o + 16, &c, 4); memcpy(o + 20, t, n);
  for (size_t i = 0; i < b; i += 8) { uint32_t v[2]; memcpy(v, o + 20 + i, 8); gl_xtea(v, GL_KEYS[key], 1); memcpy(o + 20 + i, v, 8); } *on = b + 20; return o;
}
/* every patchlevel in the list becomes at least lv */
static char *gl_level(const char *t, size_t n, int lv, size_t *on, int *seen) { sb b = { 0 }; *seen = 0; for (const char *p = t, *e = t + n; p < e;) { const char *q = strstr(p, "patchlevel="); if (!q || q >= e) { sbn(&b, p, e - p); break; } q += 11; sbn(&b, p, q - p); int v = atoi(q); q += strspn(q, "0123456789"); sbf(&b, "%d", v > lv ? v : lv); ++*seen; p = q; } *on = b.n; return b.s; }
/* a name such as chunk0.rpkg or chunk3patch12.rpkg */
static int gl_name(const char *b, int *chunk, int *patch) { int n = 0; *patch = 0; if (sscanf(b, "chunk%dpatch%d.rpkg%n", chunk, patch, &n) == 2 && n && !b[n]) return 1; n = 0; *patch = 0; return sscanf(b, "chunk%d.rpkg%n", chunk, &n) == 1 && n && !b[n]; }
static int gl_game(const gmap *m, char *dir, size_t dn) { static const gmap *wm; static int wn, wr; static char wd[P]; if (wm != m || wn != m->n) { wm = m; wn = m->n; wr = 0; for (int i = 0; i < m->n && !wr; i++) if (!strcmp(base(m->e[i].low), "packagedefinition.txt")) { size_t k = (size_t)(base(m->e[i].path) - m->e[i].path); for (int j = 0; j < m->n && !wr; j++) { int c, p; if (!strncmp(m->e[j].low, m->e[i].low, k) && gl_name(m->e[j].low + k, &c, &p)) { wr = i + 1; snprintf(wd, sizeof wd, "%.*s", (int)k, m->e[i].path); } } } } if (dir) snprintf(dir, dn, "%s", wd); return wr; }
/* the start of an archive: what kind it is and where its table begins */
typedef struct { int v2, chunk, patch; uint32_t n, tab, meta; uint64_t at; } glh;
static int gl_head(int f, glh *h) { uint8_t b[29]; memset(h, 0, sizeof *h); if (pread(f, b, 29, 0) != 29) return -1; int o = 4; if (!memcmp(b, "2KPR", 4)) { h->v2 = 1; h->chunk = b[8]; h->patch = b[10]; o = 13; } else if (memcmp(b, "GKPR", 4)) return -1; memcpy(&h->n, b + o, 4); memcpy(&h->tab, b + o + 4, 4); memcpy(&h->meta, b + o + 8, 4); h->at = (uint64_t)o + 12; if (h->n > 8000000 || h->tab != h->n * 20) return -1;
  if (!h->v2) { h->at += 4; } else if (h->patch) { uint32_t d = 0; if (pread(f, &d, 4, (off_t)h->at) != 4 || d > 4000000) return -1; h->at += 4 + (uint64_t)d * 8; } return 0; }
static int gl_cmp(const void *a, const void *b) { uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b; return x < y ? -1 : x > y; }
static uint64_t *gl_ids(const char *file, uint32_t *n) { int f = open(file, O_RDONLY); glh h; uint64_t *o = 0; *n = 0; if (f < 0) return 0; if (!gl_head(f, &h) && h.n) { uint8_t *t = malloc(h.tab); o = malloc((size_t)h.n * 8); if (t && o && pread(f, t, h.tab, (off_t)h.at) == (ssize_t)h.tab) { for (uint32_t i = 0; i < h.n; i++) memcpy(&o[i], t + (size_t)i * 20, 8); *n = h.n; } else { free(o); o = 0; } free(t); } close(f); return o; }
/* learning a game: its list, and the numbers of everything in it, so a mod can be checked against this very console's version */
static void gl_learn(gmap *m, const char *root, const char *id) {
  char d[P], a[P], q[P]; int k = gl_game(m, d, sizeof d); if (!k) return; const char *lp = m->e[k - 1].path; snprintf(q, sizeof q, HOME "/index/%s.pkgdef", id); if (snprintf(a, sizeof a, "%s/%s", root, lp) < (int)sizeof a) copyfile(a, q);
  uint64_t *all = 0; size_t n = 0; for (int i = 0; i < m->n; i++) { int c, p; if (!gl_name(base(m->e[i].low), &c, &p) || snprintf(a, sizeof a, "%s/%s", root, m->e[i].path) >= (int)sizeof a) continue; uint32_t z = 0; uint64_t *v = gl_ids(a, &z); if (!v) continue; uint64_t *w = realloc(all, (n + z) * 8 + 8); if (w) { all = w; memcpy(all + n, v, (size_t)z * 8); n += z; } free(v); }
  if (n) { qsort(all, n, 8, gl_cmp); snprintf(q, sizeof q, HOME "/index/%s.rids", id); spit(q, (char *)all, n * 8); } free(all);
}
/* What a mod's patch file holds, against the game on this console. Fills in the reason; 0 good, 1 try, 2 can't */
static int gl_judge(const char *file, const char *id, char *why, size_t wn) {
  int f = open(file, O_RDONLY); glh h; if (f < 0 || gl_head(f, &h)) { if (f >= 0) close(f); snprintf(why, wn, "Not an archive this engine reads"); return 2; } uint8_t *mt = malloc(h.meta + 4); int tex = 0, snd = 0, mdl = 0, old = 0; uint32_t o = 0;
  if (mt && pread(f, mt, h.meta, (off_t)(h.at + h.tab)) == (ssize_t)h.meta) for (uint32_t i = 0; i < h.n && o + 20 <= h.meta; i++) { char t[5] = { (char)mt[o + 3], (char)mt[o + 2], (char)mt[o + 1], (char)mt[o], 0 }; uint32_t r; memcpy(&r, mt + o + 4, 4); tex += !strcmp(t, "TEXT") || !strcmp(t, "TEXD") || !strcmp(t, "GFXI"); mdl += !strcmp(t, "PRIM") || !strcmp(t, "VTXD") || !strcmp(t, "BORG"); snd += !strcmp(t, "WWEM") || !strcmp(t, "WWES") || !strcmp(t, "WWEV"); if (r > h.meta - o - 20) break; o += 20 + r; }
  free(mt); close(f); char q[P]; size_t zn = 0; uint32_t n = 0; snprintf(q, sizeof q, HOME "/index/%s.rids", id); uint64_t *all = (uint64_t *)slurp(q, 256u << 20, &zn), *v = gl_ids(file, &n); int have = all && zn >= 8; for (uint32_t i = 0; have && v && i < n; i++) old += bsearch(&v[i], all, zn / 8, 8, gl_cmp) != 0; free(all); free(v); if (!n) { snprintf(why, wn, "This archive is empty"); return 2; }
  char hd[90] = ""; if (have) snprintf(hd, sizeof hd, "%d of its %u parts replace ones this game has, %u are new", old, n, n - (uint32_t)old); else snprintf(hd, sizeof hd, "%u parts", n);
  if (have && !old && n < 40) { snprintf(why, wn, "%s. It's probably made for another version of the game", hd); return 1; }
  if (tex || mdl || snd) { snprintf(why, wn, "%s. It has PC %s%s%s%s%s, which can look or sound wrong", hd, tex ? "textures" : "", tex && (mdl || snd) ? mdl && snd ? ", " : " and " : "", mdl ? "models" : "", mdl && snd ? " and " : "", snd ? "sounds" : ""); return 1; }
  snprintf(why, wn, "%s. All of it is game data", hd); return 0;
}
typedef struct { int top[256], on; char dir[P]; } glb;
/* puts one mod's archive in the layer under the next free number. 1 done, 0 can't (why), -1 no space */
static int gl_place(glb *G, gmap *m, const char *src, int chunk, const char *build, char *why, size_t wn) {
  if (!G->on) { if (!gl_game(m, G->dir, sizeof G->dir)) return 0; G->on = 1; for (int i = 0; i < m->n; i++) { int c, p; if (gl_name(base(m->e[i].low), &c, &p) && c >= 0 && c < 256 && p > G->top[c]) G->top[c] = p; } }
  if (chunk < 0 || chunk > 255 || G->top[chunk] >= 255) { snprintf(why, wn, "There are too many mods of this kind on"); return 0; } int k = ++G->top[chunk]; char d[P]; if (snprintf(d, sizeof d, "%s/%schunk%dpatch%d.rpkg", build, G->dir, chunk, k) >= (int)sizeof d || mkparent(d)) return -1; unlink(d); if (copyfile(src, d)) return -1;
  int f = open(d, O_RDWR); glh h; int r = f < 0 || gl_head(f, &h); if (!r && h.v2) { uint8_t b[3] = { (uint8_t)chunk, 0, (uint8_t)k }; r = pread(f, b + 1, 1, 9) != 1; if (!r && !h.patch) { snprintf(why, wn, "Replaces a whole archive of the PC game"); close(f); unlink(d); G->top[chunk]--; return 0; } r |= pwrite(f, b, 3, 8) != 3; } if (f >= 0) close(f); return r ? -1 : 1; }
/* the game's own list, with room for what was placed. 0 good */
static int gl_finish(glb *G, gmap *m, const char *id, const char *tree, const char *build, char *why, size_t wn) {
  if (!G->on) return 0; int k = gl_game(m, 0, 0), top = 0; for (int i = 0; i < 256; i++) if (G->top[i] > top) top = G->top[i]; char p[P], d[P]; size_t n = 0, tn = 0, ln = 0, cn = 0; snprintf(p, sizeof p, "%s/%s", tree, m->e[k - 1].path); char *t = *tree ? slurp(p, 64 << 20, &n) : 0; if (!t) { snprintf(p, sizeof p, HOME "/index/%s.pkgdef", id); t = slurp(p, 64 << 20, &n); }
  if (!t) { snprintf(why, wn, "The game's list of archives is missing. Start the game once, close it, and try again"); return -1; } int key = -1, seen = 0; char *o = gl_open(t, n, &key, &tn), *l = o ? gl_level(o, tn, top, &ln, &seen) : 0, *c = l && seen ? gl_close(t, l, ln, key, &cn) : 0; int r = -1;
  if (!o) snprintf(why, wn, "This console version locks its list of archives with a key MADHOUSE doesn't know yet. Send a report"); else if (!c) snprintf(why, wn, "The game's list of archives looks different from what MADHOUSE knows. Send a report"); else if (snprintf(d, sizeof d, "%s/%s", build, m->e[k - 1].path) < (int)sizeof d && !mkparent(d) && (unlink(d), !spit(d, c, cn))) r = 0; else snprintf(why, wn, "Couldn't write the game's list of archives");
  free(t); free(o); free(l); free(c); return r; }

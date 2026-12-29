/* MADHOUSE - a small zip with the game's own versions of what a mod wants to change, to work out a file format with. It is only
 * saved on the console; the player decides whether to share it. StoneByte 2026, GPL-3.0-or-later */
#pragma once
#include <archive.h>
#include <archive_entry.h>
typedef struct { gmap *m; int k[400], n; double sz; } sset;
static int sm_find(gmap *m, const char *path) {      /* a path as a mod writes it, in the game */
  char l[P]; snprintf(l, sizeof l, "%s", path); slashes(l); lower(l); int best = -1, bt = 0; if (!*l) return -1;
  for (int k = m->hb[hashs(base(l)) % HN]; k >= 0; k = m->e[k].nb) if (!strcmp(base(m->e[k].low), base(l))) { int t = tail(l, m->e[k].low); if (t > bt) { bt = t; best = k; } } int d = 1; for (char *s = l; *s; s++) d += *s == '/'; if (best >= 0 && bt >= (d > 1 ? 2 : 1)) return best;
  char h[2][16]; snprintf(h[0], 16, "#%08x", zd_id(l)); snprintf(h[1], 16, "#%08x", dunia_id(l)); for (int q = 0; q < 2; q++) for (int k = m->hb[hashs(h[q]) % HN]; k >= 0; k = m->e[k].nb) if (!strcmp(base(m->e[k].low), h[q])) return k; return -1;
}
static int sm_add(sset *s, int k) { if (k < 0 || !strncmp(s->m->e[k].low, "sce_sys/", 8) || !strchr(s->m->e[k].low, '/') || s->n >= 400 || s->m->e[k].size > (24 << 20) || s->sz + s->m->e[k].size > 70e6) return 0; for (int i = 0; i < s->n; i++) if (s->k[i] == k) return 1; s->k[s->n++] = k; s->sz += s->m->e[k].size; return 1; }
typedef struct { char (*w)[24]; int nw; char (*p)[200]; int np; uint32_t t[32]; int nt; } swords;
static int sm_cb(const char *full, const char *rel, off_t size, void *u) {
  swords *s = u; uint8_t g[16]; sig16(full, size, g); if (rd32(g) && s->nt < 32) { int h = 0; for (int i = 0; i < s->nt; i++) h |= s->t[i] == rd32(g); if (!h) s->t[s->nt++] = rd32(g); } if (s->np < 1500) snprintf(s->p[s->np++], 200, "%.199s", rel);
  if (size > (256 << 10)) return 0; size_t n; char *t = slurp(full, 256 << 10, &n); if (!is_text(t, n)) { free(t); return 0; }
  for (char *q = t; *q;) { while (*q && !isalnum((uint8_t)*q)) q++; char *e = q; int sl = 0, dt = 0; while (*e && (isalnum((uint8_t)*e) || strchr("_-./\\", *e))) { sl |= *e == '/' || *e == '\\'; dt |= *e == '.'; e++; } size_t l = e - q; if (sl && dt && l < 190 && s->np < 1500) snprintf(s->p[s->np++], 200, "%.*s", (int)l, q); else if (!sl && !dt && l > 1 && l < 23 && s->nw < 3000) { int up = 1; for (size_t i = 0; i < l; i++) up &= !islower((uint8_t)q[i]); if (up && isalpha((uint8_t)*q)) { int h = 0; for (int i = 0; i < s->nw && !h; i++) h = !strncmp(s->w[i], q, l) && !s->w[i][l]; if (!h) snprintf(s->w[s->nw++], 24, "%.*s", (int)l, q); } } q = e; } free(t); return 0;
}
static void sm_put(struct archive *z, const char *name, const void *d, size_t n) { struct archive_entry *e = archive_entry_new(); archive_entry_set_pathname(e, name); archive_entry_set_size(e, n); archive_entry_set_filetype(e, AE_IFREG); archive_entry_set_perm(e, 0644); if (archive_write_header(z, e) == ARCHIVE_OK) archive_write_data(z, d, n); archive_entry_free(e); }
static int sample_make(game *g, int *cnt) {
  gmap *m = map_load(g->id); if (!m) return -1; swords w = { calloc(3000, 24), 0, calloc(1500, 200), 0, { 0 }, 0 }; sset s = { .m = m }; if (!w.w || !w.p) { free(w.w); free(w.p); map_done(m); return -1; }
  mod *ms; int nm = mods_of(g->id, &ms); for (int i = 0; i < nm; i++) { char d[P]; moddir(d, g->id, ms[i].id, "files"); walk(d, "", 0, sm_cb, &w); } free(ms);
  for (int i = 0; i < w.np; i++) { if (in(ext(w.p[i]), ".txt|.end|.ini|.md")) continue; for (const char *q = w.p[i]; q; q = strpbrk(q, "/\\") ? strpbrk(q, "/\\") + 1 : 0) { int k = sm_find(m, q); static const char *X[] = { ".lzc", ".bun", ".bin", 0 }; if (k < 0 && in(ext(q), ".lzc|.bun|.bin")) for (int e = 0; X[e] && k < 0; e++) { char t[260]; snprintf(t, sizeof t, "%.*s%s", (int)(strlen(q) - 4), q, X[e]); k = sm_find(m, t); } if (k >= 0) { sm_add(&s, k); break; } } }
  char seen[24][200]; int ns = 0; for (int i = 0; i < w.np && ns < 24; i++) {   /* "cars/mine/x" in the mod: look for "cars/<a name it mentions>/x" */
    char p[200]; snprintf(p, sizeof p, "%s", w.p[i]); slashes(p); char *leaf = strrchr(p, '/'); if (!leaf) continue; *leaf++ = 0; char *dir = strrchr(p, '/'); if (!dir) continue; *dir = 0; char *up = strrchr(p, '/'); up = up ? up + 1 : p; char key[200]; snprintf(key, sizeof key, "%.80s/*/%.80s", up, leaf); int h = 0; for (int k = 0; k < ns; k++) h |= !strcasecmp(seen[k], key); if (h) continue; strcpy(seen[ns++], key);
    int got = 0; for (int q = 0; q < w.nw && got < 3; q++) { char t[P]; snprintf(t, sizeof t, "%.80s/%s/%.80s", up, w.w[q], leaf); int k = sm_find(m, t); if (k >= 0) got += sm_add(&s, k); } }
  for (int t = 0; t < w.nt; t++) { int got = 0; for (int i = 0; i < s.n; i++) got += rd32(m->e[s.k[i]].sig) == w.t[t]; for (int i = 0; i < m->n && got < 2; i++) if (rd32(m->e[i].sig) == w.t[t] && m->e[i].size < (8 << 20)) got += sm_add(&s, i); }
  mkdirs(HOME); struct archive *z = archive_write_new(); archive_write_set_format_zip(z); int bad = archive_write_open_filename(z, HOME "/sample.zip.part") != ARCHIVE_OK; bld b; memset(&b, 0, sizeof b); b.g = g; b.m = m; snprintf(b.dir, P, HOME "/tmp/smp"); mkdirs(b.dir); keys_load(&b.ks, g->id);
  sb r = { 0 }; sbf(&r, "MADHOUSE sample\ngame %s %s\nengine %s, %d files\n\nIn this zip:\n", g->id, g->name, m->engine, m->n); *cnt = 0;
  for (int i = 0; i < s.n && !bad; i++) { char o[P]; job(i * 100 / s.n, "Saving a sample"); if (!bl_orig(&b, m->e[s.k[i]].path, o)) { sbf(&r, "missing %s\n", m->e[s.k[i]].path); continue; } size_t n; char *d = slurp(o, 25 << 20, &n); if (!d) continue; char nme[P]; snprintf(nme, sizeof nme, "files/%s", m->e[s.k[i]].path); sm_put(z, nme, d, n); sbf(&r, "%zu %s\n", n, m->e[s.k[i]].path); free(d); ++*cnt; }
  sbs(&r, "\nAsked for by the mods:\n"); for (int i = 0; i < w.np; i++) { int k = sm_find(m, w.p[i]); sbf(&r, "%s%s%s\n", w.p[i], k >= 0 ? " = " : "", k >= 0 ? m->e[k].path : ""); }
  sbs(&r, "\nThe game's files:\n"); for (int i = 0; i < m->n && r.n < (4 << 20); i++) sbf(&r, "%.0f %02x%02x%02x%02x %s\n", (double)m->e[i].size, m->e[i].sig[3], m->e[i].sig[2], m->e[i].sig[1], m->e[i].sig[0], m->e[i].path);
  if (!bad) { sm_put(z, "report.txt", r.s, r.n); bad = archive_write_close(z) != ARCHIVE_OK; } archive_write_free(z); free(r.s); bl_end(&b); free(w.w); free(w.p); map_done(m); if (bad || rename(HOME "/sample.zip.part", HOME "/sample.zip")) { unlink(HOME "/sample.zip.part"); return -1; } chmod(HOME "/sample.zip", 0666); return 0;
}

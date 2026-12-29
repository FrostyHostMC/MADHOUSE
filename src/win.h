/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Windows games. Some ports run the real PC version, from a folder the player copied to the console. There PC mods work as
 * they are: .asi and .dll plugins, script hooks, loose files. This finds that folder from the port's own program, places a
 * mod's files in it, brings the loaders a mod asks for, and puts every original back when mods go off.
 * Nothing is stored per game. */
#pragma once
#define WKEEP ".madhouse"
static int safe_rel(const char *s);
static int win_moddir(const char *n) { return in(n, "scripts|plugins|update|asi|modloader"); }
/* ---- where the game is: the biggest .exe with .dll files beside it, at most two folders down ---- */
static void win_look(const char *dir, int depth, char *best, off_t *bz) {
  DIR *d = opendir(dir); struct dirent *e; off_t x = 0; int dll = 0; if (!d) return;
  while ((e = readdir(d))) { char p[P], l[256]; if (e->d_name[0] == '.' || snprintf(p, sizeof p, "%s/%s", dir, e->d_name) >= (int)sizeof p) continue; snprintf(l, sizeof l, "%.255s", e->d_name); lower(l); struct stat s; if (stat(p, &s)) continue;
    if (S_ISDIR(s.st_mode)) { if (depth && !in(l, "prefixes|drive_c|windows|logs|profiles|redistributables|manuals")) win_look(p, depth - 1, best, bz); } else if (!strcmp(ext(l), ".exe")) { if (s.st_size > x) x = s.st_size; } else dll |= !strcmp(ext(l), ".dll"); }
  closedir(d); if (dll && x > *bz && x > 65536) { *bz = x; snprintf(best, P, "%s", dir); }
}
static int win_find(const char *roots, char *o) {           /* roots: /data/<name>, one per line */
  char *t = strdup(roots), *sv = 0; off_t z = 0; o[0] = 0; for (char *l = strtok_r(t, "\n", &sv); l; l = strtok_r(0, "\n", &sv)) { char p[P], q[P]; snprintf(p, sizeof p, ROOTFS "%.200s", l); win_look(p, 2, o, &z);
    snprintf(q, sizeof q, "%.900s/game.path", p); char *g = z ? 0 : slurp(q, 1024, 0); if (g) { g[strcspn(g, "\r\n")] = 0; if ((!strncmp(g, "/data/", 6) || !strncmp(g, "/mnt/", 5)) && !strstr(g, "..")) { snprintf(q, sizeof q, ROOTFS "%.900s", g); win_look(q, 0, o, &z); } free(g); } }
  free(t); return z > 0;
}
static int win_note(const char *id, char *cur, char **roots) { char p[P]; snprintf(p, sizeof p, HOME "/index/%s.win", id); char *t = slurp(p, 1 << 14, 0); if (!t) return -1; size_t k = strcspn(t, "\n"); snprintf(cur, P, "%.*s", (int)k, t); if (roots) *roots = strdup(t[k] ? t + k + 1 : ""); free(t); return 0; }
static int win_get(const char *id, char *o) { return !win_note(id, o, 0) && *o && isdir(o); }
static void win_learn(const char *id) {
  sb b = { 0 }; char o[P]; for (int i = 0; i < side_nt; i++) sbf(&b, "%s\n", side_top[i]); sbs(&b, ""); int ok = win_find(b.s ? b.s : "", o); char p[P]; snprintf(p, sizeof p, HOME "/index/%s.win", id); if (!side_nt) { unlink(p); free(b.s); return; } sb f = { 0 }; sbf(&f, "%s\n%s", ok ? o : "", b.s); spit(p, f.s, f.n); free(f.s); free(b.s);
}
static int win_moved(const char *id) { char c[P], o[P], *r = 0; if (win_note(id, c, &r)) return 0; int m = *c ? !isdir(c) : win_find(r, o); free(r); return m; }
/* the original of a file, also while a mod is over it */
static void win_orig(const char *root, const char *rel, char *o) { snprintf(o, P, "%.500s/" WKEEP "/keep/%.500s", root, rel); if (!isfile(o)) snprintf(o, P, "%.500s/%.500s", root, rel); }
static void win_prog(const char *root, char *o) {            /* the program archives take their keys from */
  snprintf(o, P, "%.1000s/eboot.bin", root); if (isfile(o)) return; DIR *d = opendir(root); struct dirent *e; off_t z = 0; char p[P]; while (d && (e = readdir(d))) { struct stat s; if (strcasecmp(ext(e->d_name), ".exe") || snprintf(p, sizeof p, "%.500s/%s", root, e->d_name) >= (int)sizeof p || stat(p, &s) || s.st_size <= z) continue; z = s.st_size; snprintf(o, P, "%s", p); } if (d) closedir(d);
}

/* ---- on and off ---- the list of what we placed is written first, so a cut-off copy can always be taken back */
static int mv(const char *a, const char *b) { if (mkparent(b)) return -1; if (!rename(a, b)) return 0; if (copyfile(a, b)) { unlink(b); return -1; } return unlink(a); }
static void win_updir(const char *root, const char *rel) { char p[P]; snprintf(p, sizeof p, "%.500s/%.500s", root, rel); size_t n = strlen(root); for (char *s; (s = strrchr(p, '/')) && (size_t)(s - p) > n;) { *s = 0; if (rmdir(p)) break; } }
static int win_off(const char *root, const char *old) {      /* old: where our files go for now, or 0 to drop them */
  char j[P], a[P], k[P], o[P]; snprintf(j, sizeof j, "%.900s/" WKEEP "/files", root); char *t = slurp(j, 32 << 20, 0); int bad = 0; if (!t) return 0;
  for (char *l = t, *e; *l; l = *e ? e + 1 : e) { e = l + strcspn(l, "\n"); if (e - l < 3 || l[1] != ' ') continue; char r[P]; snprintf(r, sizeof r, "%.*s", (int)(e - l - 2), l + 2); if (!safe_rel(r)) continue; snprintf(a, sizeof a, "%.500s/%.500s", root, r); snprintf(k, sizeof k, "%.500s/" WKEEP "/keep/%.500s", root, r); int kept = isfile(k);
    if (*l == 'R' && !kept) continue;                       /* already back, or never moved */
    if (isfile(a)) { if (old) { snprintf(o, sizeof o, "%.500s/%.500s", old, r); if (mv(a, o)) bad = 1; } else if (unlink(a)) bad = 1; } if (kept) { if (mv(k, a)) bad = 1; } else win_updir(root, r); }
  free(t); if (!bad) unlink(j); return bad ? -1 : 0;
}
typedef struct { const char *root; sb j; } wput;
static int win_listcb(const char *full, const char *rel, off_t size, void *u) { wput *w = u; char a[P]; (void)full; (void)size; if (strchr(rel, '\n') || !safe_rel(rel)) return 0; snprintf(a, sizeof a, "%.500s/%.500s", w->root, rel); sbf(&w->j, "%c %s\n", isfile(a) ? 'R' : 'A', rel); return 0; }
static int win_on(const char *root, const char *from) {
  char f[P], a[P], k[P], s[P]; snprintf(f, sizeof f, "%.900s/" WKEEP, root); if (mkdirs(f)) return -1; snprintf(f, sizeof f, "%.900s/" WKEEP "/files", root); wput w = { root, { 0 } }; walk(from, "", 0, win_listcb, &w); if (!w.j.n) return 0; int bad = spit(f, w.j.s, w.j.n); int h = open(f, O_RDONLY); if (h >= 0) { fsync(h); close(h); }
  for (char *l = w.j.s, *e; !bad && (e = strchr(l, '\n')); l = e + 1) { *e = 0; const char *r = l + 2; snprintf(a, sizeof a, "%.500s/%.500s", root, r); snprintf(k, sizeof k, "%.500s/" WKEEP "/keep/%.500s", root, r); snprintf(s, sizeof s, "%.500s/%.500s", from, r); struct stat t; if ((*l == 'R' && mv(a, k)) || mkparent(a)) { bad = 1; break; }
    bad = !stat(s, &t) && t.st_nlink > 1 ? copyfile(s, a) : mv(s, a); }   /* a file the game may write to must not be the one in our own store */
  free(w.j.s); return bad ? -1 : 0;
}
static int win_swap(const char *root, const char *build) {   /* build: the new set, or 0 for none. On failure the old set stays */
  char old[P], p[P]; snprintf(p, sizeof p, "%.900s/" WKEEP, root); snprintf(old, sizeof old, "%.1000s/old", p); rmtree(old); if (win_off(root, build ? old : 0)) return -1;
  if (build && win_on(root, build)) { win_off(root, 0); if (isdir(old)) win_on(root, old); rmtree(old); return -1; } rmtree(old); if (!build) rmtree(p); return 0;
}

/* ---- the map of the game leaves our own files out ---- */
typedef struct { int (*f)(const char *, const char *, off_t, void *); void *u; const char *root; } wix;
static char *win_j, win_jr[P];                               /* what we placed, for the walk that is running */
static int win_ix(const char *full, const char *rel, off_t size, void *u) {
  wix *w = u; size_t z = strlen(WKEEP); if (!strncmp(rel, WKEEP "/", z + 1)) { if (!strncmp(rel + z, "/keep/", 6)) return w->f(full, rel + z + 6, size, w->u); return 0; }
  char *j = win_j; char *jr = win_jr; char p[P]; if (strcmp(jr, w->root)) { free(j); snprintf(p, sizeof p, "%.900s/" WKEEP "/files", w->root); char *t = slurp(p, 32 << 20, 0); sb b = { 0 }; sbf(&b, "\n%s", t ? t : ""); free(t); win_j = j = b.s; snprintf(jr, P, "%s", w->root); }
  if (j[1]) { snprintf(p, sizeof p, " %.900s\n", rel); if (strstr(j, p)) return 0; } return w->f(full, rel, size, w->u);
}


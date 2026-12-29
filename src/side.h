/* MADHOUSE - games that keep their files outside the app. Ports that ask you to bring your own disc often unpack it to a
 * folder like /data/<port>/<name>, but look in /app0/<name> first. The program itself says so, so this reads both paths from it.
 * Such a folder is then handled as if it was in the game. When a mod is on, the layer gets links to all of its files, so
 * the original folder is only ever read. Nothing is stored per game. StoneByte 2026, GPL-3.0-or-later */
#pragma once
typedef struct { char name[48], path[200]; } sidep;
static int side_ok(int c) { return isalnum(c) || c == '_' || c == '-'; }
static int side_dots(const char *s, int l) { for (int i = 1; i < l; i++) if (s[i] == '.' && s[i - 1] == '.') return 1; return 0; }
static __thread char side_top[32][64]; static __thread int side_nt;      /* every /data/<name> the program speaks of */
static void side_topadd(const char *s, int l) { int k = 6; while (k < l && s[k] != '/') k++; char t[64]; if (k < 9 || k > 60 || memchr(s, '%', k)) return; snprintf(t, sizeof t, "%.*s", k, s); if (in(t + 6, "homebrew|madhouse|nexhen|etahen|pldmgr|payloads|backports|ps5_autoloader|pkg|user")) return; for (int i = 0; i < side_nt; i++) if (!strcmp(side_top[i], t)) return; if (side_nt < 32) strcpy(side_top[side_nt++], t); }
static int side_scan(const char *root, sidep *out, int cap) {   /* every folder the program knows both ways */
  side_nt = 0; char p[P]; if (snprintf(p, sizeof p, "%s/eboot.bin", root) >= (int)sizeof p) return 0; int f = open(p, O_RDONLY); if (f < 0) return 0;
  enum { N = 4 << 20, L = 256 }; uint8_t *b = malloc(N + L + 1); char (*in_)[48] = calloc(64, 48), (*ot)[200] = calloc(128, 200); int ni = 0, no = 0, n = 0; size_t k = 0; ssize_t r;
  while (b && in_ && ot && (r = read(f, b + k, N + L - k)) > 0) { size_t e = k + r; b[e] = 0; size_t lim = e < N + L ? e : N;
    for (size_t i = 0; i + 8 < lim;) { uint8_t *q = memchr(b + i, '/', lim - i); if (!q) break; i = q - b + 1; const char *s = (char *)q;
      if (!memcmp(s, "/app0/", 6)) { int l = 0; while (l < 47 && side_ok((uint8_t)s[6 + l])) l++; if (l < 2 || s[6 + l] == '.' || l > 46) continue; int h = 0; for (int z = 0; z < ni; z++) h |= !strncmp(in_[z], s + 6, l) && !in_[z][l]; if (!h && ni < 64) snprintf(in_[ni++], 48, "%.*s", l, s + 6); }
      else if (!memcmp(s, "/data/", 6) || !strncmp(s, "/mnt/usb", 8)) { int l = 0; while (l < 198 && (side_ok((uint8_t)s[l]) || s[l] == '/' || s[l] == '%' || (s[l] == '.' && side_ok((uint8_t)s[l + 1])))) l++; while (l && s[l - 1] == '/') l--; if (l < 9 || side_dots(s, l)) continue; if (s[1] == 'd') side_topadd(s, l); int h = 0; for (int z = 0; z < no; z++) h |= !strncmp(ot[z], s, l) && !ot[z][l]; if (!h && no < 128) snprintf(ot[no++], 200, "%.*s", l, s); } }
    if (e < N + L) break; memmove(b, b + N, L); k = L; }
  close(f); free(b);
  for (int i = 0; in_ && ot && i < no; i++) { const char *t = base(ot[i]); if (!strncmp(ot[i], "/data/homebrew", 14) || !strncmp(ot[i], "/data/madhouse", 14) || t - ot[i] < 8) continue;
    for (int z = 0; z < ni; z++) if (!strcmp(in_[z], t)) { snprintf(p, sizeof p, "%.900s/%s", root, t); struct stat st; if (!lstat(p, &st)) continue; char *pc = strstr(ot[i], "%d"); if (strchr(ot[i], '%') && (!pc || strchr(pc + 2, '%') || strchr(ot[i], '%') != pc)) continue;
      for (int u = 0; u < (pc ? 8 : 1) && n < cap; u++) { sidep s; strcpy(s.name, t); if (pc) snprintf(s.path, sizeof s.path, "%.*s%d%s", (int)(pc - ot[i]), ot[i], u, pc + 2); else strcpy(s.path, ot[i]); out[n++] = s; } } }
  free(in_); free(ot); return n;
}
static int side_load(const char *id, sidep *s, int cap, int *was) {   /* -1 when this game was never checked */
  char p[P]; snprintf(p, sizeof p, HOME "/index/%s.side", id); char *t = slurp(p, 1 << 16, 0); if (!t) return -1; int n = 0; char *sv = 0;
  for (char *l = strtok_r(t, "\n", &sv); l && n < cap; l = strtok_r(0, "\n", &sv)) { int h; if (sscanf(l, "%d\t%47[^\t]\t%199[^\n]", &h, s[n].name, s[n].path) == 3) { if (was) was[n] = h; n++; } }
  free(t); return n;
}
static int side_here(const sidep *s) { char p[P]; snprintf(p, sizeof p, ROOTFS "%s", s->path); DIR *d = opendir(p); struct dirent *e; int r = 0; if (!d) return 0; while (!r && (e = readdir(d))) r = e->d_name[0] != '.'; closedir(d); return r; }
static void side_learn(const char *id, const char *root) { sidep s[32]; int n = side_scan(root, s, 32); sb b = { 0 }; sbs(&b, "\n"); for (int i = 0; i < n; i++) sbf(&b, "%d\t%s\t%s\n", side_here(&s[i]), s[i].name, s[i].path); char p[P]; snprintf(p, sizeof p, HOME "/index/%s.side", id); spit(p, b.s, b.n); free(b.s); }
static int side_moved(const char *id) { sidep s[32]; int w[32], n = side_load(id, s, 32, w); if (n < 0) return 1; for (int i = 0; i < n; i++) if (side_here(&s[i]) != w[i]) return 1; return 0; }
/* the app's own folder and the outside ones, seen as one: a folder of links */
static void side_view(const char *id, char *root) {
  sidep s[32]; int n = side_load(id, s, 32, 0), any = 0; if (n <= 0) return; for (int i = 0; i < n; i++) any |= side_here(&s[i]); if (!any) return;
  char v[P], a[P], b[P]; snprintf(v, sizeof v, HOME "/view/%s", id); rmtree(v); if (mkdirs(v)) return; DIR *d = opendir(root); struct dirent *e; if (!d) return;
  while ((e = readdir(d))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..") && snprintf(a, sizeof a, "%s/%s", root, e->d_name) < (int)sizeof a && snprintf(b, sizeof b, "%s/%s", v, e->d_name) < (int)sizeof b && symlink(a, b)) { closedir(d); rmtree(v); return; }
  closedir(d); for (int i = 0; i < n; i++) { snprintf(a, sizeof a, ROOTFS "%s", s[i].path); snprintf(b, sizeof b, "%s/%s", v, s[i].name); if (side_here(&s[i]) && symlink(a, b)) {} }   /* the first one found wins, as in the program */
  snprintf(root, P, "%s", v);
}
typedef struct { const char *build, *name; int err, n, cp; } sidec;
static int side_cb(const char *full, const char *rel, off_t size, void *u) {
  sidec *c = u; char d[P]; struct stat st; (void)size; if (snprintf(d, sizeof d, "%s/%s/%s", c->build, c->name, rel) >= (int)sizeof d || !lstat(d, &st)) return 0;
  if (mkparent(d)) return c->err = 1; c->n++; if (!c->cp && !link(full, d)) return 0; if (!c->cp) { c->cp = 1; } if (freegb(c->build) < 2) return c->err = 2; return c->err = copyfile(full, d) ? 1 : 0;
}
/* last step of a layer: the program takes the whole folder or none of it, so what no mod touched is linked in */
static int side_fill(const char *id, const char *build) {
  sidep s[32]; int n = side_load(id, s, 32, 0); char done[32][48]; int nd = 0;
  for (int i = 0; i < n; i++) { char p[P]; int h = 0; for (int k = 0; k < nd; k++) h |= !strcmp(done[k], s[i].name); if (h || !side_here(&s[i])) continue; strcpy(done[nd++], s[i].name); snprintf(p, sizeof p, "%.900s/%s", build, s[i].name); if (!isdir(p)) continue;
    snprintf(p, sizeof p, ROOTFS "%s", s[i].path); sidec c = { build, s[i].name, 0, 0, 0 }; walk(p, "", 0, side_cb, &c); if (c.err) return c.err; }
  return 0;
}

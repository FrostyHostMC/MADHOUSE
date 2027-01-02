/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* The engine: learn a game's real file layout, fit any mod to it, layer it over the game. */
#pragma once
#define MH_GLACIER 1
#include <archive.h>
#include <archive_entry.h>
#include "util.h"
#ifndef ROOTFS
#define ROOTFS ""                     /* tests point this at a fake console */
#endif
#define HOME ROOTFS "/data/madhouse"
#define HB ROOTFS "/data/homebrew"
/* where a game's changed files go: ShadowMount+ lays this folder over a game on PS5, GoldHEN's own redirector does on PS4 */
#ifdef MH_PS4
#define GH ROOTFS "/data/GoldHEN"
#define LAY GH "/AFR"
#else
#define LAY HB "/backports"
#endif
#define SMP_PORT 10101
#define MAXG 512

typedef struct { char id[16], name[160], ver[24], path[P], tree[P], src[12], engine[32]; int ps5, mounted, files, app; } game;
static game GM[MAXG]; static int NG, smp_up; static char smp_ver[32];
static pthread_mutex_t GL = PTHREAD_MUTEX_INITIALIZER;
static char job_text[256] = "", last_msg[400] = ""; static int job_pct = -1, last_bad, msg_no;
static void job(int pct, const char *f, ...) { va_list a; pthread_mutex_lock(&GL); va_start(a, f); vsnprintf(job_text, sizeof job_text, f, a); va_end(a); job_pct = pct; pthread_mutex_unlock(&GL); }
static char moved[200];   /* said in front of the next message: the mod went to another game than it was sent to */
static void (*done_log)(const char *, const char *);
static void done(int bad, const char *f, ...) { va_list a; pthread_mutex_lock(&GL); size_t mv = strlen(moved); if (mv >= sizeof last_msg) mv = 0; memcpy(last_msg, moved, mv); moved[0] = 0; va_start(a, f); vsnprintf(last_msg + mv, sizeof last_msg - mv, f, a); va_end(a); last_bad = bad; msg_no++; pthread_mutex_unlock(&GL); printf("madhouse: %s\n", last_msg); fflush(stdout); if (done_log) done_log(bad ? "bad" : "ok", last_msg); }
static int okid(const char *t) { if (strlen(t) != 9) return 0; for (int i = 0; i < 9; i++) if (i < 4 ? !isupper((uint8_t)t[i]) : !isdigit((uint8_t)t[i])) return 0; return 1; }
static int okmid(const char *t) { size_t n = strlen(t); if (!n || n > 30) return 0; for (; *t; t++) if (!isalnum((uint8_t)*t)) return 0; return 1; }
static int getgame(const char *id, game *o) { int r = 0; pthread_mutex_lock(&GL); for (int i = 0; i < NG; i++) if (!strcmp(GM[i].id, id)) { *o = GM[i]; r = 1; } pthread_mutex_unlock(&GL); return r; }
static void putgame(const game *g) { pthread_mutex_lock(&GL); for (int i = 0; i < NG; i++) if (!strcmp(GM[i].id, g->id)) GM[i] = *g; pthread_mutex_unlock(&GL); }

/* ---------------- find games ---------------- */
static uint32_t le(const uint8_t *b, int n) { uint32_t v = 0; for (int i = 0; i < n; i++) v |= (uint32_t)b[i] << (8 * i); return v; }
static int read_sfo(const char *b, size_t n, game *g) {
  if (n <= 20 || memcmp(b, "\0PSF", 4)) return 0;
    const uint8_t *u = (uint8_t *)b; uint32_t kt = le(u + 8, 4), dt = le(u + 12, 4), c = le(u + 16, 4);
    for (uint32_t i = 0; i < c && 20 + (size_t)i * 16 + 16 <= n; i++) {
      const uint8_t *e = u + 20 + i * 16; size_t k = (size_t)kt + le(e, 2), v = (size_t)dt + le(e + 12, 4), l = le(e + 4, 4);
      if (k >= n || v > n || l > n - v) continue;
      if (!strcmp(b + k, "TITLE_ID")) snprintf(g->id, 16, "%.*s", (int)l, b + v);
      if (!strcmp(b + k, "TITLE")) snprintf(g->name, sizeof g->name, "%.*s", (int)l, b + v);
      if (!strcmp(b + k, "CATEGORY") && l > 2) g->app = !strncmp(b + v, "gda", 3) || !strncmp(b + v, "gdc", 3) || !strncmp(b + v, "gdd", 3) || !strncmp(b + v, "gde", 3);   /* apps */
      if (!strcmp(b + k, "APP_VER")) snprintf(g->ver, sizeof g->ver, "%.*s", (int)l, b + v);
    }
    g->ps5 = 0; return okid(g->id);
  }
static int read_param(const char *dir, game *g) {
  char p[P]; size_t n; char *b; int ok = 0;
  snprintf(p, sizeof p, "%s/param.json", dir);
  if ((b = slurp(p, 1 << 20, &n))) {
    J *j = jparse(b), *l = jg(j, "localizedParameters"), *t = jg(l, js(l, "defaultLanguage"));
    if (!t && l) for (J *c = l->c; c && !t; c = c->next) if (c->t == 'o') t = c;
    if (okid(js(j, "titleId"))) { snprintf(g->id, 16, "%s", js(j, "titleId")); snprintf(g->name, sizeof g->name, "%s", *js(t, "titleName") ? js(t, "titleName") : g->id); snprintf(g->ver, sizeof g->ver, "%s", js(j, "contentVersion")); g->ps5 = 1; ok = 1; }
    jfree(j); free(b); if (ok) return 1;
  }
  snprintf(p, sizeof p, "%s/param.sfo", dir);
  if ((b = slurp(p, 1 << 20, &n))) ok = read_sfo(b, n, g);
  free(b); return ok;
}
/* the info inside an installed package itself, for when the console keeps no copy where we look */
static int pkg_param(const char *f, game *g) {
  uint8_t h[32], e[32]; int fd = open(f, O_RDONLY), ok = 0; if (fd < 0) return 0; if (pread(fd, h, 32, 0) == 32 && !memcmp(h, "\x7f" "CNT", 4)) { uint32_t c = (uint32_t)h[16] << 24 | h[17] << 16 | h[18] << 8 | h[19], t = (uint32_t)h[24] << 24 | h[25] << 16 | h[26] << 8 | h[27]; for (uint32_t i = 0; i < c && i < 256 && !ok; i++) { if (pread(fd, e, 32, (off_t)t + i * 32) != 32) break; if (e[0] || e[1] || e[2] != 0x10 || e[3]) continue; uint32_t o = (uint32_t)e[16] << 24 | e[17] << 16 | e[18] << 8 | e[19], z = (uint32_t)e[20] << 24 | e[21] << 16 | e[22] << 8 | e[23]; char *b = z && z < 1 << 20 ? malloc(z + 1) : 0; if (b && pread(fd, b, z, o) == (ssize_t)z) { b[z] = 0; ok = read_sfo(b, z, g); } free(b); break; } } close(fd); return ok;
}
static int is_game(const char *id) { return okid(id) && strncmp(id, "NPXS", 4) && strncmp(id, "FAKE", 4) && strncmp(id, "LAPY", 4); }
/* Native PS5 games only. Their IDs start with PPSA; PS4 games and homebrew use others, even when the console gives them
 * a PS5-style info file. The program itself is also stamped: byte 8 of its header is 2 for PS5 and 0 for PS4. */
static int exe_for(const char *dir) {   /* 4, 5, or 0: can't tell */
  char p[P]; uint8_t b[8192]; if (!*dir || snprintf(p, sizeof p, "%s/eboot.bin", dir) >= (int)sizeof p) return 0; int f = open(p, O_RDONLY); if (f < 0) return 0; ssize_t n = read(f, b, sizeof b); close(f);
  for (ssize_t i = 0; i + 16 < n; i += 16) if (!memcmp(b + i, "\x7f" "ELF", 4)) return b[i + 7] != 9 ? 0 : b[i + 8] < 2 ? 4 : 5; return 0;
}
static int ps5_game(const game *g) {
  char p[P]; if (!is_game(g->id) || !g->ps5 || strncmp(g->id, "PPSA", 4)) return 0; const char *d[2] = { g->tree, g->path };
  for (int i = 0; i < 2; i++) { if (!*d[i]) continue; int x = exe_for(d[i]); if (x == 4) return 0; if (x == 5) continue; if (snprintf(p, sizeof p, "%s/sce_sys/param.sfo", d[i]) < (int)sizeof p && isfile(p)) return 0; } return 1;
}
/* PS4 games run on both consoles. Their numbers start with the maker's region; homebrew and system apps use others */
static int ps4_game(const game *g) { static const char *R[] = { "CUSA", "PLAS", "PLJS", "PLJM", "PCJS", "PCAS", "PCCS", /* PS2 and PS1 games made into packages keep their disc's number */ "SLUS", "SCUS", "SLES", "SCES", "SLPS", "SLPM", "SCPS", "SLKA", "SCKA", "SCAJ", "SLAJ", "PAPX", "PBPX", 0 }; for (int i = 0; R[i]; i++) if (!strncmp(g->id, R[i], 4)) return okid(g->id); return 0; }
static void add_game(game *arr, int *n, const game *g0) {
  game g_ = *g0, *g = &g_; if (ps4_game(g)) g->ps5 = 0; else if (!ps5_game(g)) return;
  for (int i = 0; i < *n; i++) if (!strcmp(arr[i].id, g->id)) { if (!arr[i].path[0]) { snprintf(arr[i].path, P, "%s", g->path); strcpy(arr[i].src, g->src); } return; }
  if (*n < MAXG) arr[(*n)++] = *g;
}
static int cmpg(const void *a, const void *b) { int r = strcasecmp(((game *)a)->name, ((game *)b)->name); return r ? r : strcmp(((game *)a)->id, ((game *)b)->id); }
static void idx_head(game *g) {                    /* engine and file count from the saved map */
  char p[P], l[128]; snprintf(p, sizeof p, HOME "/index/%s.idx", g->id); FILE *f = fopen(p, "r"); if (!f) return;
  if (fgets(l, sizeof l, f)) sscanf(l, "MH%*1[23] %d %31[^\n]", &g->files, g->engine); fclose(f);
}
/* one folder of games. deep: a folder that isn't a game itself may hold one, as in "Game Name/PPSA12345-app0" */
static void scan_dir(game *a, int *n, const char *dir, int pkg, int deep) {
  DIR *d = opendir(dir); struct dirent *e; if (!d) return;
  while ((e = readdir(d))) {
    if (e->d_name[0] == '.' || !strcmp(e->d_name, "backports")) continue;
    game g; memset(&g, 0, sizeof g); char p[P]; if (snprintf(p, sizeof p, "%s/%s/sce_sys", dir, e->d_name) >= (int)sizeof p) continue; int ok = read_param(p, &g);
    /* a game on an extended storage drive has its info under external/ */
    if (pkg) { static const char *const AM[] = { "/user/appmeta/", "/user/appmeta/external/", "/system_data/priv/appmeta/", "/system_data/priv/appmeta/external/" }; for (int i = 0; i < 4 && !ok; i++) { snprintf(p, sizeof p, ROOTFS "%s%s", AM[i], e->d_name); ok = read_param(p, &g); } if (!ok && okid(e->d_name) && snprintf(p, sizeof p, "%s/%s/app.pkg", dir, e->d_name) < (int)sizeof p) ok = pkg_param(p, &g); if (!ok && okid(e->d_name)) { snprintf(g.id, 16, "%s", e->d_name); snprintf(g.name, sizeof g.name, "%s", g.id); g.ps5 = !strncmp(g.id, "PPSA", 4); ok = 1; } }
    if (!ok) { if (deep) { snprintf(p, sizeof p, "%s/%s", dir, e->d_name); if (isdir(p)) scan_dir(a, n, p, 0, 0); } continue; }
    snprintf(g.path, P, "%s/%s", dir, e->d_name); strcpy(g.src, pkg ? "pkg" : "folder");
    if (pkg) { snprintf(p, sizeof p, "%s/app.pkg", g.path); if (!isfile(p)) g.path[0] = 0; }
    add_game(a, n, &g);
  }
  closedir(d);
}
#include "kinds.h"
static void disc_scan(game *a, int *n); static void disc_dir(const game *g, char *o); static int disc_learn(game *g);
static void scan_games(void) {
  static game a[MAXG]; int n = 0; memset(a, 0, sizeof a); job(-1, "Looking for games");
  int up = 0; char ver[32] = "";
#ifndef MH_NOSMP
  char *v = local_post(SMP_PORT, "/api/v1/version", "{}"); if (v) { J *j = jparse(v); up = j != 0; snprintf(ver, sizeof ver, "%s", js(j, "shadowmount_version")); jfree(j); free(v); }
  char *s = up ? local_post(SMP_PORT, "/api/v1/games", "{}") : 0; J *j = jparse(s), *l = jg(j, "games");
  for (J *c = l ? l->c : 0; c; c = c->next) {
    game g; memset(&g, 0, sizeof g); snprintf(g.id, 16, "%s", js(c, "title_id")); snprintf(g.name, sizeof g.name, "%s", *js(c, "title_name") ? js(c, "title_name") : g.id);
    snprintf(g.ver, sizeof g.ver, "%s", js(c, "version")); snprintf(g.path, P, "%s", js(c, "path")); snprintf(g.tree, P, "%s", js(c, "runtime_path")); snprintf(g.src, sizeof g.src, "%s", js(c, "source_type"));
    g.ps5 = strcmp(js(c, "platform"), "ps4") != 0; g.mounted = jnum(c, "mounted") != 0;
    { struct stat gs; if (*g.path == '/' && strncmp(g.path, ROOTFS "/mnt/", strlen(ROOTFS "/mnt/")) && stat(g.path, &gs) && errno == ENOENT) continue; }   /* deleted, but still on ShadowMount+'s list */
    add_game(a, &n, &g);
  }
  jfree(j); free(s);
#endif
  /* also look ourselves, so games show even without ShadowMount+ */
  static const char *R[] = { "/data", "/mnt/ext0", "/mnt/ext1", "/mnt/usb0", "/mnt/usb1", "/mnt/usb2", "/mnt/usb3", "/mnt/usb4", "/mnt/usb5", "/mnt/usb6", "/mnt/usb7" }, *W[] = { "homebrew", "etaHEN/games", "games", "" };
  for (size_t i = 0; i < sizeof R / sizeof *R; i++) for (int k = 0; k < 4; k++) { char d[P]; snprintf(d, sizeof d, ROOTFS "%s%s%s", R[i], *W[k] ? "/" : "", W[k]); scan_dir(a, &n, d, 0, k < 3); }
  /* folders the player gave ShadowMount+: games there count too, also PS4 ones it doesn't list */
  { char *t = slurp(ROOTFS "/data/shadowmount/config.ini", 1 << 20, 0), *sv; for (char *l = t ? strtok_r(t, "\r\n", &sv) : 0; l; l = strtok_r(0, "\r\n", &sv)) { char *e = strchr(l, '='); if (!e || *l == '#' || *l == ';' || (!strcasestr(l, "scan") && !strcasestr(l, "path"))) continue; while (*++e == ' ') {} if (strncmp(e, "/mnt/", 5) && strncmp(e, "/data/", 6)) continue; size_t z = strlen(e); while (z && (e[z - 1] == ' ' || e[z - 1] == '/')) e[--z] = 0; char d[P]; snprintf(d, sizeof d, ROOTFS "%.900s", e); if (!strstr(d, "backports") && !strstr(d, "fakelib")) scan_dir(a, &n, d, 0, 1); } free(t); }
  /* a folder for games on a drive, whatever it's called, two deep */
  for (size_t i = 1; i < sizeof R / sizeof *R; i++) { char d[P]; snprintf(d, sizeof d, ROOTFS "%s", R[i]); DIR *o = opendir(d); struct dirent *e; while (o && (e = readdir(o))) { if (e->d_name[0] == '.' || in(e->d_name, "user|system|homebrew|games|etaHEN|madhouse|payloads") || snprintf(d, sizeof d, ROOTFS "%s/%s", R[i], e->d_name) >= (int)sizeof d || !isdir(d)) continue; scan_dir(a, &n, d, 0, 1); } if (o) closedir(o); }
  scan_dir(a, &n, ROOTFS "/user/app", 1, 0); for (int i = 0; i < 8; i++) { char d[P]; snprintf(d, sizeof d, ROOTFS "/mnt/ext%d/user/app", i); scan_dir(a, &n, d, 1, 0); }
  disc_scan(a, &n); n = kinds_split(a, n);
  for (int i = 0; i < n; i++) idx_head(&a[i]);
  qsort(a, n, sizeof *a, cmpg);
  pthread_mutex_lock(&GL); memcpy(GM, a, sizeof a); NG = n; smp_up = up; strcpy(smp_ver, ver); pthread_mutex_unlock(&GL);
}

/* ---------------- a file's signature: enough to tell formats and versions apart ---------------- */
static void sig16(const char *p, off_t size, uint8_t o[16]) {
  memset(o, 0, 16); int f = open(p, O_RDONLY); if (f < 0) return;
  if (pread(f, o, 16, 0) < 0) memset(o, 0, 16);
  const char *e = ext(p);
  if (!strcasecmp(e, ".pak") && size > 300) {      /* Unreal keeps its marker at the end */
    uint8_t t[300];
    if (pread(f, t, 300, size - 300) == 300) for (int i = 292; i >= 17; i--) if (le(t + i, 4) == 0x5A6F12E1u) { memcpy(o, "UPAK", 4); memset(o + 4, 0, 12); o[4] = t[i + 4]; o[5] = t[i - 1] == 1; break; }
  } else if (!memcmp(o, "-==--==-", 8)) { uint8_t v = 0; if (pread(f, &v, 1, 16) == 1) { memcpy(o, "UTOC", 4); memset(o + 4, 0, 12); o[4] = v; } }
  close(f);
}

/* ---------------- the map of a game ---------------- */
typedef struct { char *path, *low; off_t size; uint8_t sig[16]; int nb, nd; } ent;     /* nb: next with same name hash */
typedef struct { char *path, *low; int nb; } dent;
#define HN 65536
typedef struct { ent *e; int n, cap; dent *d; int nd, dcap; int hb[HN], hd[HN]; char engine[32]; } gmap;
static void map_dir(gmap *m, const char *path) {   /* remember this folder and its parents */
  char t[P]; snprintf(t, sizeof t, "%s", path); char *s = strrchr(t, '/'); if (!s) return; *s = 0;
  char l[P]; strcpy(l, t); lower(l); uint32_t h = hashs(base(l)) % HN;
  for (int i = m->hd[h]; i >= 0; i = m->d[i].nb) if (!strcmp(m->d[i].low, l)) return;
  if (m->nd == m->dcap) { m->dcap = m->dcap * 2 + 256; m->d = realloc(m->d, m->dcap * sizeof *m->d); }
  dent *d = &m->d[m->nd]; d->path = strdup(t); d->low = strdup(l); d->nb = m->hd[h]; m->hd[h] = m->nd++;
  map_dir(m, t);
}
static ent *map_add(gmap *m, const char *rel, off_t size) {
  if (m->n == m->cap) { m->cap = m->cap * 2 + 1024; m->e = realloc(m->e, m->cap * sizeof *m->e); }
  ent *e = &m->e[m->n]; memset(e, 0, sizeof *e); e->path = strdup(rel); e->low = strdup(rel); lower(e->low); e->size = size;
  uint32_t h = hashs(base(e->low)) % HN; e->nb = m->hb[h]; m->hb[h] = m->n++; map_dir(m, rel); return e;
}
static gmap *map_new(void) { gmap *m = calloc(1, sizeof *m); if (m) for (int i = 0; i < HN; i++) m->hb[i] = m->hd[i] = -1; return m; }
static void map_free(gmap *m) { if (!m) return; for (int i = 0; i < m->n; i++) { free(m->e[i].path); free(m->e[i].low); } for (int i = 0; i < m->nd; i++) { free(m->d[i].path); free(m->d[i].low); } free(m->e); free(m->d); free(m); }
static int map_exact(gmap *m, const char *low) { for (int i = m->hb[hashs(base(low)) % HN]; i >= 0; i = m->e[i].nb) if (!strcmp(m->e[i].low, low)) return i; return -1; }

static const struct { const char *ex, *name; } ENG[] = {
  { ".utoc", "Unreal" }, { ".rpf", "RAGE" }, { ".ba2", "Creation" }, { ".bsa", "Creation" }, { ".forge", "Anvil" }, { ".psarc", "PSARC" }, { ".vpk", "Source" }, { ".pck", "Godot" }, { ".rpa", "Ren'Py" },
  { ".cas", "Frostbite" }, { ".streamed", "id Tech" }, { ".resources", "id Tech" }, { ".bhd", "FromSoftware" }, { ".dcx", "FromSoftware" }, { ".archive", "REDengine" }, { ".bundle", "Unity or REDengine" }, { ".wad", "WAD-based" }, { ".arc", "MT Framework" }, { ".rda", "Ubisoft" }, { ".rpkg", "Glacier" }, { 0, 0 } };
static void find_engine(gmap *m) {
  int up = 0, un = 0, re = 0, best = -1, bn = 0, c[24] = { 0 };
  for (int i = 0; i < m->n; i++) {
    ent *e = &m->e[i]; const char *x = ext(e->low), *b = base(e->low);
    if (!memcmp(e->sig, "UPAK", 4) || strstr(e->low, "content/paks/")) up++;
    if (!strcmp(b, "globalgamemanagers") || !strcmp(b, "data.unity3d")) un++;
    if (!strncmp(b, "re_chunk_", 9)) re++;
    for (int k = 0; ENG[k].ex; k++) if (!strcmp(x, ENG[k].ex)) c[k]++;
  }
  for (int k = 0; ENG[k].ex; k++) if (c[k] > bn) { bn = c[k]; best = k; }
  strcpy(m->engine, up ? "Unreal" : un ? "Unity" : re ? "RE Engine" : best >= 0 ? ENG[best].name : "Custom");
}
#ifdef MH_GLACIER
static void gl_learn(gmap *m, const char *root, const char *id);
#else
#define gl_learn(m, root, id) (void)0
#endif
/* what isn't a finished file but instructions for a PC tool */
static int ends(const char *s, const char *x) { size_t a = strlen(s), b = strlen(x); return a >= b && !strcmp(s + a - b, x); }
static int recipe(const char *l) { return ends(l, ".entity.patch.json") || ends(l, ".entity.json") || ends(l, ".repository.json") || ends(l, ".unlockables.json") || ends(l, ".jsonpatch.json") || ends(l, ".contract.json") || (ends(l, ".meta.json") && strstr(l, "content/")); }
static int is_system(const char *l) { return !strncmp(l, "sce_sys/", 8) || !strncmp(l, "sce_module/", 11) || !strncmp(l, "fakelib", 7) || in(ext(l), ".prx|.sprx|.self|.elf") || !strncmp(base(l), "eboot", 5) || !strcmp(base(l), "right.sprx"); }

typedef struct { gmap *m; const char *id; time_t t; } ixc;
static int ix_file(const char *full, const char *rel, off_t size, void *u) {
  ixc *c = u; ent *e = map_add(c->m, rel, size); sig16(full, size, e->sig);
  if (time(0) != c->t) { c->t = time(0); job(-1, "Learning %s: %d files", c->id, c->m->n); }
  return c->m->n > 1500000;
}
static int map_save(gmap *m, const char *id) {
  char p[P], t[P]; snprintf(p, sizeof p, HOME "/index/%s.idx", id); snprintf(t, sizeof t, "%s.tmp", p); FILE *f = fopen(t, "w"); if (!f) return -1;
  fprintf(f, "MH3 %d %s\n", m->n, m->engine);
  for (int i = 0; i < m->n; i++) { if (strpbrk(m->e[i].path, "\t\n")) continue; fprintf(f, "%lld\t", (long long)m->e[i].size); for (int k = 0; k < 16; k++) fprintf(f, "%02x", m->e[i].sig[k]); fprintf(f, "\t%s\n", m->e[i].path); }
  if (fclose(f)) { unlink(t); return -1; } return rename(t, p);
}
/* The last game's map stays in memory: turning mods on and off reads it again and again */
static gmap *mc; static char mc_id[16]; static struct timespec mc_t; static off_t mc_z; static int mc_out; static time_t mc_at; static pthread_mutex_t MC = PTHREAD_MUTEX_INITIALIZER;
#ifdef __linux__
#define MT(s) (s).st_mtim
#else
#define MT(s) (s).st_mtimespec
#endif
static void map_done(gmap *m) { if (!m) return; pthread_mutex_lock(&MC); int mine = m == mc; if (mine) { mc_out = 0; mc_at = time(0); } pthread_mutex_unlock(&MC); if (!mine) map_free(m); }
static void map_idle(int now) { pthread_mutex_lock(&MC); if (mc && !mc_out && (now || time(0) - mc_at > 120)) { map_free(mc); mc = 0; } pthread_mutex_unlock(&MC); }
static gmap *map_read(const char *id);
static gmap *map_load(const char *id) {
  char p[P]; struct stat s; snprintf(p, sizeof p, HOME "/index/%s.idx", id); if (stat(p, &s)) return 0; pthread_mutex_lock(&MC); if (mc && !mc_out && !strcmp(mc_id, id) && mc_z == s.st_size && !memcmp(&mc_t, &MT(s), sizeof mc_t)) { mc_out = 1; gmap *r = mc; pthread_mutex_unlock(&MC); return r; } if (mc && !mc_out) { map_free(mc); mc = 0; } int keep = !mc; pthread_mutex_unlock(&MC);
  gmap *m = map_read(id); if (!m || !keep) return m; pthread_mutex_lock(&MC); if (!mc) { mc = m; mc_out = 1; snprintf(mc_id, sizeof mc_id, "%s", id); mc_t = MT(s); mc_z = s.st_size; } pthread_mutex_unlock(&MC); return m;
}
static gmap *map_read(const char *id) {
  char p[P], l[P + 64]; snprintf(p, sizeof p, HOME "/index/%s.idx", id); FILE *f = fopen(p, "r"); if (!f) return 0; setvbuf(f, 0, _IOFBF, 1 << 18); gmap *m = map_new(); int n;
  if (!fgets(l, sizeof l, f) || sscanf(l, "MH%*1[23] %d %31[^\n]", &n, m->engine) != 2) { fclose(f); map_free(m); return 0; }
  while (fgets(l, sizeof l, f)) {
    l[strcspn(l, "\n")] = 0; char *a = strchr(l, '\t'), *b = a ? strchr(a + 1, '\t') : 0; if (!b || b - a != 33) continue;
    ent *e = map_add(m, b + 1, atoll(l)); for (int k = 0; k < 16; k++) { int u = a[1 + k * 2], w = a[2 + k * 2]; e->sig[k] = (u > '9' ? u - 'a' + 10 : u - '0') << 4 | (w > '9' ? w - 'a' + 10 : w - '0'); }
  }
  fclose(f); return m;
}
/* the readable copy of a game's files, or "" while it is packed away */
#include "side.h"
#include "win.h"
static void find_app(const game *g, char *o) {
  char c[8][P]; int n = 0; o[0] = 0; if (!strcmp(g->src, "disc")) { if (isfile(g->path)) disc_dir(g, o); return; }
  if (!strcmp(g->src, "folder")) snprintf(c[n++], P, "%s", g->path);
  if (g->tree[0]) snprintf(c[n++], P, "%s", g->tree);
  snprintf(c[n++], P, ROOTFS "/mnt/sandbox/pfsmnt/%s-app0-patch0-union", g->id); snprintf(c[n++], P, ROOTFS "/mnt/sandbox/pfsmnt/%s-app0", g->id); snprintf(c[n++], P, ROOTFS "/mnt/sandbox/%s_000/app0", g->id); snprintf(c[n++], P, ROOTFS "/system_ex/app/%s", g->id);
  for (int i = 0; i < n; i++) { char t[P + 20]; snprintf(t, sizeof t, "%s/eboot.bin", c[i]); if (isfile(t)) { strcpy(o, c[i]); return; } }
}
static void find_tree(const game *g, char *o) { char w[P]; if (win_get(g->id, w)) { strcpy(o, w); return; } find_app(g, o); if (o[0]) side_view(g->id, o); }
/* A game packed in an image only shows its files while it is open. Ask ShadowMount+ to open it for a moment. 1: we opened it. */
static int tree_open(const game *g, char *root) {
  find_tree(g, root); int mounted = 0;
#ifndef MH_NOSMP
  if (root[0] || !smp_up || !strcmp(g->src, "pkg")) return 0;
  char b[80]; snprintf(b, sizeof b, "{\"title_id\":\"%s\",\"mode\":\"ro\"}", g->id); job(-1, "Opening %s", g->name);
  for (int t = 0; t < 8 && !mounted && !root[0]; t++) { char *r = local_post(SMP_PORT, "/api/v1/games/mount", b); J *j = jparse(r); mounted = jnum(j, "mounted") != 0 || (r && j && jg(j, "status") && !jnum(j, "status")); jfree(j); free(r); if (!mounted) { sleep(1); find_tree(g, root); } }   /* busy scanning: ask again */
  for (int i = 0; i < 20 && !root[0]; i++) { find_tree(g, root); if (root[0]) break; sleep(1);
    if (i % 3 == 1) { char *s = local_post(SMP_PORT, "/api/v1/games", "{}"); J *j = jparse(s), *l = jg(j, "games"); for (J *x = l ? l->c : 0; x; x = x->next) if (!strcmp(js(x, "title_id"), g->id)) { game n = *g; snprintf(n.tree, P, "%s", js(x, "runtime_path")); find_tree(&n, root); } jfree(j); free(s); } }
#endif
  return mounted;
}
static void tree_close(const game *g, int mounted) {
#ifndef MH_NOSMP
  if (mounted) { char b[64]; snprintf(b, sizeof b, "{\"title_id\":\"%s\"}", g->id); free(local_post(SMP_PORT, "/api/v1/games/unmount", b)); }
#else
  (void)g; (void)mounted;
#endif
}
static void arcs_index(gmap *m, const char *root, const char *id); static int ins_toc(gmap *m);
/* The libraries a game brings along (fakelib) can only be read while it's open, and are needed when the other file loader joins them.
 * 1: copies were made now that weren't there. A library from our own layer isn't the game's, and one of another size isn't either */
static void io_keep(gmap *m, const char *id, const char *root, const char *src);
static int lib_keep(const gmap *m, const char *id, const char *root, const char *layer) {
  int made = 0; for (int i = 0; i < m->n; i++) { if (strncmp(m->e[i].low, "fakelib/", 8)) continue; char a[P], b[P]; struct stat s; snprintf(b, sizeof b, HOME "/index/%s.lib/%.500s", id, m->e[i].path + 8); if (isfile(b)) continue;
    if (*layer) { snprintf(a, sizeof a, "%s/%.500s", layer, m->e[i].path); if (isfile(a)) continue; } snprintf(a, sizeof a, "%s/%.500s", root, m->e[i].path); if (stat(a, &s) || (long long)s.st_size != (long long)m->e[i].size || mkparent(b)) continue; if (copyfile(a, b)) unlink(b); else made = 1; }
  return made;
}
static int learn(game *g) {
  if (!strcmp(g->src, "disc")) return disc_learn(g);
  char root[P]; int mounted = tree_open(g, root);
  int rc = -1;
  if (root[0]) { char app[P]; find_app(g, app); int win = 0; if (app[0]) { side_learn(g->id, app); win_learn(g->id); if ((win = win_get(g->id, root))) strcpy(app, root); else { strcpy(root, app); side_view(g->id, root); } } else if (!(win = win_get(g->id, app))) strcpy(app, root);
    ixc c = { map_new(), g->name, 0 }; wix wx = { ix_file, &c, app }; win_jr[0] = 0; walk(app, "", 0, win ? win_ix : ix_file, win ? (void *)&wx : &c); if (strcmp(app, root)) { sidep sd[32]; int ns = side_load(g->id, sd, 32, 0); for (int i = 0; i < ns; i++) { int h = 0; for (int k = 0; k < i; k++) h |= !strcmp(sd[k].name, sd[i].name) && side_here(&sd[k]); if (!h && side_here(&sd[i])) walk(root, sd[i].name, 0, ix_file, &c); } } if (c.m->n) { find_engine(c.m); if (win) strcpy(c.m->engine, "Windows"); arcs_index(c.m, root, g->id); rc = map_save(c.m, g->id); gl_learn(c.m, root, g->id); { int k = ins_toc(c.m); char a[P], q[P]; snprintf(q, sizeof q, HOME "/index/%s.toc", g->id); if (k >= 0) { snprintf(a, sizeof a, "%s/" WKEEP "/keep/%.500s", root, c.m->e[k].path); if (!isfile(a)) snprintf(a, sizeof a, "%s/%.500s", root, c.m->e[k].path); copyfile(a, q); } else unlink(q); snprintf(q, sizeof q, HOME "/index/%s.lib", g->id); rmtree(q); lib_keep(c.m, g->id, root, ""); if (!win) io_keep(c.m, g->id, root, g->src); } { char a[P], b[P]; snprintf(a, sizeof a, "%s/ampr_emu.index", root); snprintf(b, sizeof b, HOME "/index/%s.ampr", g->id); if (isfile(a)) copyfile(a, b); else unlink(b); snprintf(a, sizeof a, "%s/package.manifest", root); snprintf(b, sizeof b, HOME "/index/%s.pman", g->id); if (isfile(a)) copyfile(a, b); else unlink(b); } idx_head(g); putgame(g); } map_free(c.m); }
  tree_close(g, mounted); return rc;
}

#include "arc.h"
#include "merge.h"
/* ---------------- mods on disk ---------------- */
typedef struct { char id[32], name[200], src[400], option[2048]; uint32_t crc; double size; int on, force, order, good, bad, nok, ntry, nno; } mod;
static void moddir(char *o, const char *tid, const char *mid, const char *sub) { snprintf(o, P, HOME "/mods/%s/%s%s%s", tid, mid, *sub ? "/" : "", sub); }
static int mod_load(const char *tid, const char *mid, mod *m) {
  char p[P]; moddir(p, tid, mid, "mod.json"); char *b = slurp(p, 65536, 0); J *j = jparse(b); free(b); if (!j) return 0;
  memset(m, 0, sizeof *m); snprintf(m->id, 32, "%s", mid); snprintf(m->name, sizeof m->name, "%s", js(j, "name")); snprintf(m->src, sizeof m->src, "%s", js(j, "src")); snprintf(m->option, sizeof m->option, "%s", js(j, "option"));
  m->crc = jnum(j, "crc"); m->size = jnum(j, "size"); m->on = jnum(j, "on"); m->force = jnum(j, "force"); m->order = jnum(j, "order"); m->good = jnum(j, "good"); m->bad = jnum(j, "bad"); m->nok = jnum(j, "ok"); m->ntry = jnum(j, "try"); m->nno = jnum(j, "no");
  jfree(j); return 1;
}
static void mod_json(sb *b, const mod *m) {
  sbs(b, "{\"id\":"); sbj(b, m->id); sbs(b, ",\"name\":"); sbj(b, m->name); sbs(b, ",\"src\":"); sbj(b, m->src); sbs(b, ",\"option\":"); sbj(b, m->option);
  sbf(b, ",\"crc\":%u,\"size\":%.0f,\"on\":%d,\"force\":%d,\"order\":%d,\"good\":%d,\"bad\":%d,\"ok\":%d,\"try\":%d,\"no\":%d", m->crc, m->size, m->on, m->force, m->order, m->good, m->bad, m->nok, m->ntry, m->nno);
}
static volatile int mod_gen = 1;                  /* goes up when anything about the mods changes */
static int mod_save(const char *tid, const mod *m) { mod_gen++; char p[P]; sb b = { 0 }; mod_json(&b, m); sbs(&b, "}"); moddir(p, tid, m->id, "mod.json"); int r = spit(p, b.s, b.n); free(b.s); return r; }
static int cmpm(const void *a, const void *b) { const mod *x = a, *y = b; return x->order != y->order ? x->order - y->order : strcmp(x->id, y->id); }
static int mods_of(const char *tid, mod **out) {
  char p[P]; snprintf(p, sizeof p, HOME "/mods/%s", tid); DIR *d = opendir(p); struct dirent *e; int n = 0, cap = 0; *out = 0; if (!d) return 0;
  while ((e = readdir(d))) if (okmid(e->d_name)) { if (n == cap) *out = realloc(*out, (cap = cap * 2 + 16) * sizeof(mod)); if (mod_load(tid, e->d_name, *out + n)) n++; }
  closedir(d); if (n) qsort(*out, n, sizeof(mod), cmpm); return n;
}

/* ---------------- unpack zip, 7z, rar, tar ---------------- */
static int arch_name(const char *n) { return in(ext(n), ".zip|.7z|.rar|.tar|.gz|.xz|.tgz|.fomod|.omod|.oiv"); }
static int unpack(const char *file, const char *dest, char *err, size_t en) {
  struct archive *a = archive_read_new(); struct archive_entry *e; int n = 0, r; struct stat st; time_t last = 0;
  archive_read_support_filter_all(a); archive_read_support_format_zip(a); archive_read_support_format_7zip(a); archive_read_support_format_rar(a); archive_read_support_format_rar5(a); archive_read_support_format_tar(a);
  if (stat(file, &st)) st.st_size = 0;
  if (archive_read_open_filename(a, file, 262144) != ARCHIVE_OK) { snprintf(err, en, "This file isn't an archive I can open"); archive_read_free(a); return -1; }
  double room = freegb(dest) * 1e9 - 1e9, wrote = 0; err[0] = 0;
  while ((r = archive_read_next_header(a, &e)) == ARCHIVE_OK || r == ARCHIVE_WARN) {
    const char *raw = archive_entry_pathname_utf8(e); if (!raw) raw = archive_entry_pathname(e);
    if (!raw || archive_entry_filetype(e) != AE_IFREG) continue;     /* no links, no devices */
    if (archive_entry_is_encrypted(e)) { snprintf(err, en, "This archive has a password. Unpack it first"); break; }
    char rel[P], out[P]; int bad = 0, k = 0;
    for (const char *s = raw; *s && k < P - 1; s++) rel[k++] = *s == '\\' ? '/' : *s; rel[k] = 0;
    char *q = rel; if (*q == '/') bad = 1; if (isalpha((uint8_t)q[0]) && q[1] == ':') bad = 1;
    for (char *s = q; *s;) { size_t l = strcspn(s, "/"); if (l == 2 && !strncmp(s, "..", 2)) bad = 1; if (l > 250) bad = 1; s += l; while (*s == '/') s++; }
    for (char *s = q; *s; s++) if ((uint8_t)*s < 32) bad = 1;
    if (!*q || bad || snprintf(out, sizeof out, "%s/%s", dest, q) >= (int)sizeof out) { printf("madhouse: skipped unsafe name\n"); continue; }
    if (mkparent(out)) continue;
    int f = open(out, O_WRONLY | O_CREAT | O_TRUNC, 0777); if (f < 0) continue;
    const void *b = 0; size_t l = 0; int64_t off = 0; int rr, idle = 0;
    while ((rr = archive_read_data_block(a, &b, &l, &off)) == ARCHIVE_OK) {
      if (!b || !l) { if (++idle > 100000) break; b = 0; l = 0; continue; }      /* the RAR reader can say OK with nothing to hand over */
      if ((wrote += l) > room) { snprintf(err, en, "Not enough free space"); break; }
      if (pwrite(f, b, l, off) != (ssize_t)l) { snprintf(err, en, "Couldn't write the files (%s)", strerror(errno)); break; }
      if (time(0) != last) { last = time(0); job(st.st_size ? (int)(archive_filter_bytes(a, -1) * 100 / st.st_size) : -1, "Unpacking: %d files", n); }
      b = 0; l = 0; idle = 0;
    }
    int64_t want = archive_entry_size_is_set(e) ? archive_entry_size(e) : -1; if (!err[0] && rr == ARCHIVE_EOF && want >= 0) { if (ftruncate(f, want)) {} }
    close(f); if (!err[0] && rr != ARCHIVE_EOF) snprintf(err, en, "The archive is damaged or uses a password");
    if (err[0]) break; n++;
  }
  if (!err[0] && r != ARCHIVE_EOF) snprintf(err, en, "The archive is damaged or in a format I can't read");
  if (!err[0] && !n) snprintf(err, en, "The archive is empty");
  archive_read_free(a); return err[0] ? -1 : n;
}
static int nest_cb(const char *full, const char *rel, off_t size, void *u) { (void)rel; (void)size; sb *b = u; if (in(ext(full), ".zip|.7z|.rar")) { sbs(b, full); sbs(b, "\n"); } return 0; }
static void unpack_nested(const char *dir) {      /* a mod zipped inside a zip */
  sb b = { 0 }; sbs(&b, ""); walk(dir, "", 0, nest_cb, &b);
  for (char *p = b.s, *q; p && (q = strchr(p, '\n')); p = q + 1) { *q = 0; char d[P], err[200]; snprintf(d, sizeof d, "%.*s", (int)(strlen(p) - strlen(ext(p))), p); if (isfile(d)) strncat(d, "_", P - strlen(d) - 1); mkdirs(d); if (unpack(p, d, err, sizeof err) >= 0) unlink(p); else rmtree(d); }
  free(b.s);
}

/* ---------------- texture converter: PC DDS -> the game's own GNF layout ---------------- */
static int dds_info(const uint8_t *d, size_t n, int *w, int *h, int *mips, int *blk, int *off, int *fmt) {
  if (n < 128 || memcmp(d, "DDS ", 4)) return 0; *h = le(d + 12, 4); *w = le(d + 16, 4); *mips = le(d + 28, 4); if (*mips < 1) *mips = 1; *off = 128; uint32_t cc = le(d + 84, 4);
  if (!memcmp(d + 84, "DXT1", 4)) *fmt = 35; else if (!memcmp(d + 84, "DXT3", 4)) *fmt = 36; else if (!memcmp(d + 84, "DXT5", 4)) *fmt = 37;
  else if (!memcmp(d + 84, "ATI1", 4) || !memcmp(d + 84, "BC4U", 4)) *fmt = 38; else if (!memcmp(d + 84, "ATI2", 4) || !memcmp(d + 84, "BC5U", 4)) *fmt = 39;
  else if (!memcmp(d + 84, "DX10", 4) && n >= 148) { uint32_t x = le(d + 128, 4); *off = 148; *fmt = x >= 70 && x <= 72 ? 35 : x >= 73 && x <= 75 ? 36 : x >= 76 && x <= 78 ? 37 : x >= 79 && x <= 81 ? 38 : x >= 82 && x <= 84 ? 39 : x >= 94 && x <= 96 ? 40 : x >= 97 && x <= 99 ? 41 : 0; }
  else { (void)cc; return 0; }
  *blk = *fmt == 35 || *fmt == 38 ? 8 : 16; return *fmt && *w > 0 && *h > 0 && *w <= 16384 && *h <= 16384 && *mips < 16;
}
static int morton(int i) { int x = 0, y = 0; for (int b = 0; b < 3; b++) { x |= (i >> (2 * b) & 1) << b; y |= (i >> (2 * b + 1) & 1) << b; } return y * 8 + x; }
/* returns 0 on success; the original supplies the header, so size, format and mip count must fit it */
static int dds_to_gnf(const char *dds, const char *orig, const char *out, char *why, size_t wn) {
  size_t dn, gn; uint8_t *d = (uint8_t *)slurp(dds, 400u << 20, &dn), *g = (uint8_t *)slurp(orig, 400u << 20, &gn), *o = 0; int w, h, m, blk, off, fmt, rc = -1;
  snprintf(why, wn, "The texture type doesn't match the game's");
  if (!d || !g || gn < 48 || memcmp(g, "GNF ", 4) || !dds_info(d, dn, &w, &h, &m, &blk, &off, &fmt)) goto end;
  { uint32_t t1 = le(g + 16 + 4, 4), t2 = le(g + 16 + 8, 4), t3 = le(g + 16 + 12, 4); int gw = (t2 & 0x3FFF) + 1, gh = (t2 >> 14 & 0x3FFF) + 1, gf = t1 >> 20 & 0x3F, gm = (t3 >> 16 & 15) + 1, tile = t3 >> 20 & 31; size_t hd = le(g + 4, 4) + 8;
    if (gf != fmt || hd >= gn) goto end;
    if (tile != 13 && tile != 8) { snprintf(why, wn, "This game's texture layout (%d) isn't supported yet", tile); goto end; }
    size_t s = off; while ((w > gw || h > gh) && m > 1) { s += (size_t)((w + 3) / 4) * ((h + 3) / 4) * blk; w = w > 1 ? w / 2 : 1; h = h > 1 ? h / 2 : 1; m--; }   /* a 4K mod for a 2K slot: use its 2K level */
    if (w != gw || h != gh || m < gm) { snprintf(why, wn, "Texture is the wrong size (needs %dx%d with %d levels)", gw, gh, gm); goto end; }
    if (!(o = malloc(gn))) goto end; memcpy(o, g, gn); size_t q = hd;
    for (int l = 0; l < gm; l++) {
      int bw = (w + 3) / 4, bh = (h + 3) / 4, pw = tile == 8 ? bw : (bw + 7) & ~7, ph = tile == 8 ? bh : (bh + 7) & ~7;
      if (s + (size_t)bw * bh * blk > dn || q + (size_t)pw * ph * blk > gn) goto end;
      if (tile == 8) memcpy(o + q, d + s, (size_t)bw * bh * blk);
      else for (int y = 0; y < ph; y += 8) for (int x = 0; x < pw; x += 8) for (int i = 0; i < 64; i++) { int k = morton(i), px = x + (k & 7), py = y + (k >> 3); size_t t = q + ((size_t)(y / 8) * (pw / 8) + x / 8) * 64 * blk + (size_t)i * blk; if (px < bw && py < bh) memcpy(o + t, d + s + ((size_t)py * bw + px) * blk, blk); }
      s += (size_t)bw * bh * blk; q += (size_t)pw * ph * blk; w = w > 1 ? w / 2 : 1; h = h > 1 ? h / 2 : 1;
    }
    rc = spit(out, o, gn); if (rc) snprintf(why, wn, "Couldn't write the converted texture");
  }
end: free(d); free(g); free(o); return rc;
}

/* ---------------- fit a mod to a game ---------------- */
enum { OK, TRY, NO, SKIP };
typedef struct { char *src, *dst, *to; int st, conv, repl, scr, rank; off_t size; const char *why; } item;   /* to: where the mod's own installer wants it */
#define PTH(it) ((it)->to ? (it)->to : (it)->src)
typedef struct { item *v; int n, cap; char opts[2048], *steps; int nopts, depth, guided; } plan;
#include "scripts.h"
static void plan_free(plan *p) { for (int i = 0; i < p->n; i++) { free(p->v[i].src); free(p->v[i].dst); free(p->v[i].to); } free(p->v); free(p->steps); memset(p, 0, sizeof *p); }
static int pl_cb(const char *full, const char *rel, off_t size, void *u) { (void)full; plan *p = u; if (p->n == p->cap) p->v = realloc(p->v, (p->cap = p->cap * 2 + 64) * sizeof(item)); item *i = &p->v[p->n++]; memset(i, 0, sizeof *i); i->src = strdup(rel); i->size = size; i->st = NO; return 0; }
static int split(char *s, char **v, int max) { int n = 0; for (char *t = strtok(s, "/"); t && n < max; t = strtok(0, "/")) v[n++] = t; return n; }
/* how many trailing parts of a/b/c agree */
static int tail(const char *a, const char *b) { const char *x = a + strlen(a), *y = b + strlen(b); int n = 0; for (;;) { if (x == a || y == b) return x == a && y == b ? n + 1 : (x == a ? *(y - 1) == '/' : *(x - 1) == '/') ? n + 1 : n; x--; y--; if (*x != *y) return n; if (*x == '/') n++; } }
static void platform_name(const char *in_, char *o, size_t n, int ps5) {   /* pakchunk5-WindowsNoEditor -> pakchunk5-ps5 */
  static const char *T[] = { "-windowsnoeditor", "-windowsclient", "-windows", "-wingdk", "-win64", 0 }; snprintf(o, n, "%s", in_);
  for (int i = 0; T[i]; i++) { char *p = strcasestr(o, T[i]); if (p) { size_t l = strlen(T[i]); char r[P]; snprintf(r, sizeof r, "%s", p + l); snprintf(p, n - (p - o), "%s%s", ps5 ? "-ps5" : "-ps4", r); return; } }
}
#define TEXT ".ini|.txt|.json|.xml|.csv|.cfg|.yaml|.yml|.toml|.lua|.py|.rpy|.js|.html|.css|.srt|.vtt|.loc|.lang|.po|.dat_txt|.psc|.ssc|.tsv"
#define PLAIN ".wav|.ogg|.mp3|.flac|.png|.jpg|.jpeg|.tga|.bmp|.gif|.ttf|.otf|.webm|.mp4|.bk2|.bik|.esp|.esm|.esl|.usf|.pck_txt|.sav|.wem|.bnk|.pex|.nif|.hkx|.strings|.dlstrings|.ilstrings"
#define PCCODE ".dll|.asi|.exe|.bat|.cmd|.ps1|.msi|.reg|.vbs|.sys|.addon|.addon64|.fx|.fxh|.so|.dylib|.jar"
static int junk(const char *l) {
  const char *b = base(l);
  return dotted(l) || strstr(l, "licenses/") || !strncmp(b, "license", 7) || !strncmp(b, "licence", 7) || !strncmp(b, "copying", 7) || strstr(b, "-license.") || in(b, "notice|notice.txt|authors|checksums.json|validation.json|sha256sums|sha256sums.txt|readme|readme.txt|readme.md|read me.txt|license|license.txt|changelog.txt|changelog.md|credits.txt|desktop.ini|thumbs.db|.ds_store|meta.ini|manifest.json|modinfo.ini|fomod") || in(ext(b), ".url|.lnk|.pdf|.docx|.rtf|.md|.nfo|.psd|.bak") || strstr(l, "__macosx/") || strstr(l, "fomod/") || !strncmp(b, "readme", 6) || !strncmp(b, "._", 2);
}
#include "dll.h"
static int put(const char *src, const char *dst);
#include "fit.h"
#include "ins.h"
#include "discs.h"
#include "winmod.h"
#ifdef MH_GLACIER
#include "glacier.h"
#include "glent.h"
#endif
#include "belong.h"
static const char *PATHWORD = "mods|mod|files|file|data files|install|copy|optional|main|new folder|content|main files|~mods";
static int mm(const char *h, size_t n, const char *w) { size_t k = strlen(w); for (const char *p = h, *e = h + n; (size_t)(e - p) >= k && (p = memchr(p, w[0], e - p - k + 1)); p++) if (!memcmp(p, w, k)) return 1; return 0; }
static int pak_has(const char *file, const char *a, const char *b) {   /* look through the pak's own file list */
  int f = open(file, O_RDONLY); off_t n = f < 0 ? 0 : lseek(f, 0, SEEK_END), w = n > (6 << 20) ? (6 << 20) : n; int hit = 0; char *t = w > 0 ? malloc(w) : 0;
  if (t) { ssize_t r = pread(f, t, w, n - w); if (r > 0) hit = mm(t, r, a) ? 1 : mm(t, r, b) ? 2 : 0; free(t); } if (f >= 0) close(f); return hit;
}
static int texty(const uint8_t *b, size_t n) { size_t i = n > 2 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF ? 3 : 0; if (!n) return 0; for (; i < n; i++) if (b[i] < 9 || (b[i] > 13 && b[i] < 32) || b[i] == 127) return 0; return 1; }
static int head_text(const char *f) { char b[4096]; int h = open(f, O_RDONLY); ssize_t n = h < 0 ? 0 : read(h, b, sizeof b); if (h >= 0) close(h); return n > 0 && !memchr(b, 0, n); }
static void judge(item *it, const char *root, gmap *m, int gi, const game *g) {   /* will the console accept these bytes? */
  char full[P]; snprintf(full, sizeof full, "%s/%s", root, it->src); uint8_t s[16]; sig16(full, it->size, s); const char *x = ext(it->src);
  const uint8_t *o = gi >= 0 ? m->e[gi].sig : 0; int dd = !memcmp(s, "DDS ", 4);
  it->st = OK; it->why = gi >= 0 ? "Replaces a game file" : "Adds a new file";
  if (g->ps5 && !strcmp(m->engine, "Creation")) {   /* Skyrim on PS5 reads PC plugins and scripts as they are, but not everything else */
    uint8_t h[80] = { 0 }; int f = open(full, O_RDONLY); ssize_t r = f < 0 ? 0 : read(f, h, sizeof h); if (f >= 0) close(f);
    if (!strcasecmp(x, ".nif") && r > 60 && !memcmp(h, "Gamebryo File Format", 20)) { uint8_t *q = memchr(h, 10, r); if (q && q + 18 <= h + r && le(q + 1, 4) == 0x14020007 && le(q + 14, 4) == 83) { it->st = NO; it->why = "A model made for the 2011 Skyrim. It can crash this version"; return; } }
    if (!strcasecmp(x, ".hkx") && r > 0x20 && le(h, 4) == 0x57e0e057 && !h[0x12]) { it->st = NO; it->why = "A PC animation. The PS5 needs its own kind, and MADHOUSE can't convert it yet"; return; }
    if (gi < 0 && dd) { it->st = TRY; it->why = "A PC texture. The PS5 needs its own kind, so it will probably show black"; return; }
    if (in(x, ".wav|.xwm|.fuz")) { it->st = TRY; it->why = "A PC sound. It will probably be silent"; return; } }
  if (gi < 0 && !memcmp(s, "BTDX", 4)) { for (int i = 0; i < m->n; i++) if (!memcmp(m->e[i].sig, "BTDX", 4)) { if (!memcmp(s + 8, "DX10", 4) && !memcmp(m->e[i].sig + 8, "GNMF", 4)) o = m->e[i].sig; else if (!o) o = m->e[i].sig; } }
  if (gi < 0 && (!memcmp(s, "UPAK", 4) || !memcmp(s, "UTOC", 4))) for (int i = 0; i < m->n && !o; i++) if (!memcmp(m->e[i].sig, s, 4)) o = m->e[i].sig;
  if (!memcmp(s, "UPAK", 4) || !memcmp(s, "UTOC", 4)) {
    it->st = TRY; it->why = "Unreal mod. Nothing in it is known to clash with the PS5";
    if (o && !memcmp(o, s, 4) && o[4] < s[4]) { it->st = NO; it->why = "Built for a newer version of the game's engine"; return; }
    if (s[5]) { it->st = NO; it->why = "This mod's pak is encrypted for PC"; return; }
    { char q[64]; if (ue_foreign(full, m, q)) { int fit = uc_fits(full, pc_tid, q); if (!fit) { char *w = why_buf(); snprintf(w, 220, "Brings only new things, from a project called \"%.60s\". If that is another game, this does nothing here", q); it->st = TRY; it->why = w; } else it->why = fit > 0 ? "Unreal mod. The game's folder has another name on the console, but these are its files" : "Unreal mod. Its folder has another name than this game's, which is normal when the console version has a working title"; } }
    if (!memcmp(s, "UPAK", 4)) { int h = pak_has(full, "ShaderArchive", ".ubulk"); if (h == 1) it->why = "Has PC shaders inside, may show wrong materials"; else if (h == 2) it->why = "Has PC textures or models inside, may look scrambled"; }
    if (gi >= 0 && it->size > (200 << 20)) { it->st = NO; it->why = "Replaces a whole PC game file, that would break the game"; } return;
  }
  if (!strcasecmp(x, ".ucas")) { it->st = TRY; it->why = "Belongs to the Unreal mod beside it"; return; }
  if (o && !memcmp(o, "RSC7", 4) && !memcmp(s, "RSC7", 4)) { it->st = memcmp(o + 4, s + 4, 4) ? NO : TRY; it->why = it->st == NO ? "The console's version of this file is built differently" : "Same kind of file as the console's, but made for PC"; return; }
  { uint8_t s2[16]; memcpy(s2, s, 16); int ak = arc_kind(s2, it->src); if (ak && ak != A_BSA && ak != A_BA2 && !(gi >= 0 && it->size > (200 << 20))) { it->st = TRY; it->why = gi >= 0 ? "Replaces one of the game's archives with one made for PC" : "A new archive, made for PC"; return; } }
  if (!memcmp(s, "MZ", 2)) { it->st = NO; it->why = "Windows program code"; return; }
  if (!memcmp(s, "BTDX", 4) && !memcmp(s + 8, "DX10", 4)) { it->st = o && !memcmp(o + 8, "GNMF", 4) ? NO : TRY; it->why = it->st == NO ? "Texture archive is PC-only for this game" : "PC texture archive, may look scrambled"; return; }
  if (gi < 0) { if (!in(x, TEXT "|" PLAIN) || dd) { it->st = TRY; it->why = "New file, the game may not read it"; } return; }
  if (dd && !memcmp(o, "GNF ", 4)) { it->conv = 1; it->why = "PC texture, will be converted"; return; }
  if (in(x, TEXT) || (texty(o, 16) && texty(s, it->size < 16 ? it->size : 16) && head_text(full))) return;
  { int rev = s[0] != s[3] || s[1] != s[2]; for (int i = 0; i < 4; i++) rev &= o[i] == s[3 - i]; int pack = !memcmp(o, "RSC", 3) && !memcmp(s, "RSC", 3) && !memcmp(o + 12, "\x0f\xf5\x12\xf1", 4) != !memcmp(s + 12, "\x0f\xf5\x12\xf1", 4); if (rev || pack) { it->st = NO; it->why = "Made for PC. This version of the game stores the same file another way, and MADHOUSE can't convert it yet"; return; } }
  static const uint8_t z[16]; if (!memcmp(o, z, 16) || !m->e[gi].size) { it->st = TRY; it->why = "Couldn't compare it with the original"; return; }
  if (memcmp(o, s, 4)) {
    int prn = 0; for (int i = 0; i < 4; i++) prn += isprint(o[i]) != 0;
    if (prn == 4 || (o[0] | o[1] | o[2] | o[3]) < 0x20) { it->st = NO; it->why = g->ps5 ? "PS5 stores this file in a different format" : "PS4 stores this file in a different format"; } else { it->st = TRY; it->why = "Looks different from the original, may not work"; } return;
  }
  if (dd || !in(x, PLAIN)) { it->st = TRY; it->why = "Same file type as the original, but made for PC"; }
}
typedef struct { uint32_t h; int i; } dhash; static int cmpdh(const void *a, const void *b) { const dhash *x = a, *y = b; return x->h != y->h ? x->h < y->h ? -1 : 1 : x->i - y->i; }
static int cmpi(const void *a, const void *b) { return strcmp(((item *)a)->src, ((item *)b)->src); }
static int all_lower(gmap *m, const char *dst) {   /* is everything in this game's top folder lowercase? */
  const char *e = strchr(dst, '/'); size_t n = e ? e - dst + 1 : 0; int k = 0; if (!n || n > 199) return 0; static char was[200]; static gmap *wm; static int wn, wr; if (wm == m && wn == m->n && strlen(was) == n && !strncmp(was, dst, n)) return wr; wm = m; wn = m->n; snprintf(was, sizeof was, "%.*s", (int)n, dst); wr = 0;
  for (int i = 0; i < m->n; i++) if (!strncasecmp(m->e[i].path, dst, n)) { k++; if (strcmp(m->e[i].path, m->e[i].low)) return 0; } return wr = k > 0;
}
#include "plug.h"
#include "cod.h"
/* C# script mods: what each DLL is, and which files travel with one. Gives 1 script, 2 skip, 3 can't run, 0 not ours */
#define CSEXT ".json|.cfg|.ini|.xml|.csv|.txt|.yaml|.yml|.toml|.lang|.png|.jpg|.jpeg"
static int cs_kind(plan *p, const char *root, item *it, const char *l, int unity, char *dst, size_t dn) {
  char f[P]; const char *b = base(l), *x = ext(l); int dll = !strcmp(x, ".dll"); if (in(b, "doorstop_config.ini|.doorstop_version|changelog.txt") || strstr(l, "bepinex/core/") || strstr(l, "bepinex/interop/") || !strncmp(l, "melonloader/", 12) || strstr(l, "/melonloader/") || !strncmp(l, "dotnet/", 7)) { it->why = "Part of the mod loader; MADHOUSE does this job itself"; return 2; } if (!dll && !in(x, CSEXT)) return 0;
  if (dll) { if (snprintf(f, sizeof f, "%s/%s", root, it->src) >= (int)sizeof f) return 0; int k = dll_kind(f); if (k == DLL_NOT) return 0;
    int other = 0; for (int i = 0; i < p->n; i++) { char q[P]; snprintf(q, sizeof q, "%s", p->v[i].src); lower(q); other |= &p->v[i] != it && !strcmp(ext(q), ".dll") && !dll_loader(base(q)); }
    if (k != DLL_GTA && dll_loader(b) && (unity || other || k != DLL_NATIVE)) { it->why = "Part of the mod loader; MADHOUSE does this job itself"; return 2; }
    if (k == DLL_NATIVE) { it->why = pl_why(f); return 3; }
    if (k == DLL_GTA) { it->why = "GTA V script. MADHOUSE can read it, but doesn't know the PS5 version's own functions yet"; return 3; }
    if (k == DLL_GAME) { it->why = "Replaces the PC game's whole code, which the PS5 version doesn't have in this form"; return 3; }
    if (!unity) { it->why = k == DLL_UNITY ? "C# script for a Unity game, and this game isn't one" : "C# program that no script system I know would start"; return 3; } }
  else if (!unity) return 0;
  /* the folder of the nearest script DLL above this file decides the name */
  const char *nm = 0; size_t cut = 0, nl = 0; static __thread char keepn[200];
  for (int i = 0; i < p->n; i++) { char q[P]; snprintf(q, sizeof q, "%s", p->v[i].src); lower(q); if (strcmp(ext(q), ".dll") || dll_loader(base(q))) continue; char *sl = strrchr(q, '/'); size_t k = sl ? (size_t)(sl - q) : 0; if (k && (strncmp(l, q, k) || l[k] != '/')) continue; if (!k && !dll && strchr(l, '/')) continue; if (nm && k < cut) continue;
    if (!dll) { if (snprintf(f, sizeof f, "%s/%s", root, p->v[i].src) >= (int)sizeof f) continue; int kd = dll_kind(f); if (kd != DLL_UNITY && kd != DLL_CS) continue; }
    /* up past folders that only say where a loader looks */
    char d[P]; snprintf(d, sizeof d, "%.*s", (int)k, p->v[i].src); char *w = strrchr(d, '/'); w = w ? w + 1 : d; char lw[P]; snprintf(lw, sizeof lw, "%s", w); lower(lw); cut = k;
    if (!*w || in(lw, "plugins|bepinex|mods|userlibs|patchers|core|net6|net35|net472|netstandard2.0|netstandard2.1|bin|release")) { const char *bn = base(p->v[i].src); snprintf(keepn, sizeof keepn, "%.*s", (int)(strlen(bn) - 4 > 150 ? 150 : strlen(bn) - 4), bn); } else snprintf(keepn, sizeof keepn, "%.150s", w); nm = keepn; }
  if (!nm) return 0; nl = strlen(nm); (void)nl; snprintf(dst, dn, "Mods/%s/%s", nm, it->src + (cut ? cut + 1 : 0)); return 1;
}
/* GTA IV as native PS5 code made from the Xbox 360 version: its script mods run in MADHOUSE's own engine (ue/gta4.inc), and data files are
 * layered like in any other game. Plugins that change the PC program have nothing here to change. */
static int x4_game(const gmap *m) { static const gmap *wm; static int wn = -1, wr; if (wm == m && wn == m->n) return wr; int x = 0, h = 0, b = 0; for (int i = 0; i < m->n && !(x && h && b); i++) { const char *l = m->e[i].low; x |= !strncmp(l, "xbox360/", 8) || strstr(l, "/xbox360/") != 0; h |= strstr(l, "common/data/handling.dat") != 0; b |= strstr(l, "common/data/weaponinfo.xml") != 0; } wm = m; wn = m->n; return wr = x && h && b; }
static int x4_script(const char *file, const char *l) { const char *x = ext(l), *b = base(l); if (!strcmp(x, ".lua")) return 1; if (strcmp(x, ".dll") && strcmp(x, ".net")) return 0; if (!strncmp(b, "scripthook", 10) || !strncmp(b, "slimdx", 6)) return 0; int k = dll_kind(file); return k == DLL_CS || k == DLL_IV || k == DLL_UNITY; }
/* 1 script or its file, 2 skip, 3 can't run, 0 not ours */
#include "port.h"
static int x4_kind(plan *p, const char *root, gmap *m, item *it, const char *l, const char *mod, char *dst, size_t dn) {
  const char *x = ext(l), *b = base(l); char f[P]; if (snprintf(f, sizeof f, "%s/%s", root, it->src) >= (int)sizeof f) return 0; int s = x4_script(f, l);
  if (!s) {
    if (!strncmp(b, "scripthook", 10) || !strncmp(b, "slimdx", 6) || in(b, "dinput8.dll|dsound.dll|xlive.dll|binkw32.dll|xlive.ini|luamodloader.dll|lua5.1.dll|lua51.dll|lua54.dll|luahook.asi|alice.asi")) { it->why = "Part of the PC mod loader; MADHOUSE does this job itself"; return 2; }
    int ak = !strcmp(x, ".asi") || (!strcmp(x, ".dll") && dll_kind(f) == DLL_NATIVE) ? asi_kind(f) : -1;   /* a Windows plugin: its own code runs in MADHOUSE's x86 processor (ue/x86win.inc) */
    if (ak > 0) { s = ak == 2 ? 4 : 5; goto put; }
    if (!strcmp(x, ".asi")) { it->why = ak < 0 ? "Not a plugin MADHOUSE can read" : "This plugin only changes the PC game's own program at fixed places, and this version of the game has another program. It needs the PC version on your PS5"; return 3; }
    if (!strcmp(x, ".img") && it->size > 16) { unsigned char q[4] = {0}; FILE *a = fopen(f, "rb"); size_t n = a ? fread(q, 1, 4, a) : 0; if (a) fclose(a); if (n == 4 && !memcmp(q, "\x52\x2A\x4E\xA9", 4) && strstr(l, "update/")) { it->why = "An archive of PC models and textures. This version of the game stores them another way"; return 3; } }
    if (!strncmp(l, "update/", 7) || strstr(l, "/update/")) { int dead = 0, live = 0; for (int i = 0; i < p->n && !live; i++) { char q[P], g[P]; snprintf(q, sizeof q, "%s", p->v[i].src); lower(q); if (strcmp(ext(q), ".asi") || snprintf(g, sizeof g, "%s/%s", root, p->v[i].src) >= (int)sizeof g) continue; if (asi_kind(g) > 0) live = 1; else dead = 1; } if (dead && !live) { it->why = "Made for this mod's plugin, which can't run in this version of the game"; return 3; } }
    if (!strncmp(b, "frontend_", 9) || strstr(b, "_pc.")) { it->why = "Made for the PC version's menus and graphics"; return 3; }
    if (!*x || in(x, ".ivaud|.dat15|.dat16")) {   /* sound banks and their tables: the PC's are little-endian, the Xbox 360's are not */
      unsigned char q[8] = {0}; FILE *a = fopen(f, "rb"); size_t n = a ? fread(q, 1, 8, a) : 0; if (a) fclose(a); if (n == 8 && it->size > 4096 && q[0] && !q[2] && !q[3]) { it->why = "PC sound file. This version of the game was built from the Xbox 360 one, whose sounds are stored another way"; return 3; } }
    if (in(x, ".cs|.vb")) { int as = 0; for (int i = 0; i < p->n && !as; i++) { char q[P]; snprintf(q, sizeof q, "%s", p->v[i].src); lower(q); const char *qb = base(q), *d1 = strrchr(qb, '.'), *d2 = strrchr(b, '.'); as = !strcmp(ext(q), ".asi") && d1 && d2 && d1 - qb == d2 - b && !strncmp(qb, b, (size_t)(d1 - qb)); } it->why = as ? "Source code of the plugin beside it. The finished plugin is what counts" : "Script source code. MADHOUSE needs the finished .net.dll of this script"; return 3; }
    if (!strcmp(x, ".dll")) { int k = dll_kind(f); if (k == DLL_NOT) return 0; it->why = k == DLL_GTA ? "Script for GTA V, not for this game" : k == DLL_IVSDK ? "Made for IV-SDK .NET, which works inside the PC version's own program" : "Windows machine code, which this version of the game can't run"; return 3; }
    if (!in(x, CSEXT "|.dat|.log")) return 0; if (map_exact(m, l) >= 0) return 0; for (int k = m->hb[hashs(b) % HN]; k >= 0; k = m->e[k].nb) if (!strcmp(base(m->e[k].low), b)) return 0;   /* a game file of that name: it belongs there */
    int any = 0; for (int i = 0; i < p->n && !any; i++) { char q[P], g[P]; snprintf(q, sizeof q, "%s", p->v[i].src); lower(q); if (!in(ext(q), ".lua|.dll|.net") || snprintf(g, sizeof g, "%s/%s", root, p->v[i].src) >= (int)sizeof g) continue; any = x4_script(g, q); } for (int i = 0; i < p->n && !any; i++) { char q[P], g[P]; snprintf(q, sizeof q, "%s", p->v[i].src); lower(q); if (in(ext(q), ".asi|.dll") && snprintf(g, sizeof g, "%s/%s", root, p->v[i].src) < (int)sizeof g) any = asi_kind(g) > 0; } if (!any) return 0; }
  put:;
  char nm[100]; int k = 0; for (const char *c = mod; *c && k < 90; c++) { if (*c == '(' && isdigit((uint8_t)c[1]) && c[1 + strspn(c + 1, "0123456789")] == ')') break; if (isalnum((uint8_t)*c) || *c == '_' || *c == '-' || (*c == ' ' && k)) nm[k++] = *c; } while (k && nm[k - 1] == ' ') k--; nm[k] = 0; if (!k) strcpy(nm, "Script");
  const char *sp = PTH(it); snprintf(dst, dn, "Mods/%s/%s", nm, sp); it->rank = s == 5; it->why = s == 4 ? "Windows plugin, runs in MADHOUSE's translator" : s == 5 ? "Windows plugin, runs in MADHOUSE's translator. It also looks for places in the PC program, so parts of it may stay off" : !s ? "Belongs to a script" : !strcmp(x, ".lua") ? "Lua script, runs in MADHOUSE's own engine" : "C# script, runs in MADHOUSE's own engine"; return 1;
}
static void make_plan(const game *g, gmap *m, const char *root, const mod *md, plan *p) {
  { char gm[P]; snprintf(pc_tid, sizeof pc_tid, "%s", g->id); snprintf(gm, sizeof gm, UEDIR "/%s/game.map", g->id); pc_map_of = isfile(gm) ? "1" : 0; }
  memset(p, 0, sizeof *p); walk(root, "", 0, pl_cb, p); if (p->n) qsort(p->v, p->n, sizeof(item), cmpi); fomod_plan(p, root, md->option); if (g->ps5) ins_plan(p, root, m);
  char paks[P] = ""; int unreal = !strcmp(m->engine, "Unreal"), creation = !strcmp(m->engine, "Creation"), unity = !strcmp(m->engine, "Unity"), bp = 0, win = !strcmp(m->engine, "Windows"), x4 = !win && x4_game(m); char datad[P] = "";
  { char cur[P]; for (int i = 0; i < m->n; i++) { const char *x = ext(m->e[i].low); snprintf(cur, sizeof cur, "%s", m->e[i].path); char *s = strrchr(cur, '/'); if (s) *s = 0; else cur[0] = 0;
      if (unreal && in(x, ".pak|.utoc")) { int sc = 1 + 2 * (strstr(m->e[i].low, "content/paks/") != 0); if (sc > bp) { bp = sc; strcpy(paks, cur); } }
      if (creation && !datad[0] && in(x, ".bsa|.ba2|.esm")) strcpy(datad, cur); } }
  /* pass 1: same name as a game file. Longest matching folder tail wins. */
  const codg *cod = cod_game(g); int ids = 0; for (int i = 0; i < m->n && !ids; i++) ids = base(m->e[i].low)[0] == '#';
  int *hit = malloc((p->n + 1) * sizeof(int)); typedef struct { char from[256], to[256]; int n; } shift; shift sh[64]; int ns = 0;
  for (int i = 0; i < p->n; i++) {
    item *it = &p->v[i]; hit[i] = -1; char l[P], l2[P]; if (it->st == SKIP) continue; snprintf(l, sizeof l, "%s", PTH(it)); lower(l); platform_name(l, l2, sizeof l2, g->ps5);
    if (junk(l)) { it->st = SKIP; it->why = "Not part of the mod"; continue; }
    if (win) { char wd[P] = ""; int wk = win_item(p, root, m, it, l, wd, sizeof wd); it->conv = -1; if (wk < 0) { it->st = SKIP; continue; }
      if (!wk) { int bt = 0, tie = 0, bi = -1; for (int k = m->hb[hashs(base(l)) % HN]; k >= 0; k = m->e[k].nb) if (!strcmp(base(m->e[k].low), base(l))) { int t = tail(l, m->e[k].low); if (t > bt) { bt = t; tie = 0; bi = k; } else if (t == bt) tie++; }
        if (!bt) { char h[16]; snprintf(h, sizeof h, "#%08x", joaat(l)); for (int k = m->hb[hashs(h) % HN]; k >= 0; k = m->e[k].nb) if (!strcmp(base(m->e[k].low), h)) { const char *o = bi >= 0 ? m->e[bi].low : 0, *q = m->e[k].low; if (!o || (!strncmp(q, "update/", 7) && !strcmp(q + 7, o))) { bi = k; bt = 1; } else if (strncmp(o, "update/", 7) || strcmp(o + 7, q)) tie++; } }     /* an archive that knows its files by hash only. The copy under update/ is the one the game takes */
        if (!bt || tie) { it->st = NO; it->why = bt ? "Several game files have this name, can't tell which" : "The game has nothing that matches this file"; continue; } snprintf(wd, sizeof wd, "%s", m->e[bi].path); }
      char wl[P]; snprintf(wl, sizeof wl, "%s", wd); lower(wl); int k = map_exact(m, wl); if (k >= 0) { snprintf(wd, sizeof wd, "%s", m->e[k].path); it->repl = 1; } else { char par[P]; snprintf(par, sizeof par, "%s", wl); for (char *s; (s = strrchr(par, '/'));) { *s = 0; int f = -1; for (int q = m->hd[hashs(base(par)) % HN]; q >= 0; q = m->d[q].nb) if (!strcmp(m->d[q].low, par)) { f = q; break; } if (f >= 0) { memcpy(wd, m->d[f].path, strlen(m->d[f].path)); break; } } }
      if (!safe_rel(wd)) { it->st = NO; it->why = "A name the game can't use"; continue; } win_judge(it); it->conv = 0; it->dst = strdup(wd); continue; }
    if (g->ps5) { int pk = pic_kind(p, root, it, unreal); if (pk == 6 && !x4 && strcmp(ext(l), ".addon32") && !ad_draws(root, it)) pk = 0; if (pk) { it->conv = -1; if (pk == 6) { it->st = NO; it->why = "ReShade add-on that draws through ReShade on the PC's own graphics, which a console doesn't have. Add-ons that only use ReShade to start do work"; continue; } if (pk == 5) { it->st = SKIP; it->why = "Part of ReShade for Windows; MADHOUSE draws the effects itself"; continue; } if (pk < 0) { it->st = NO; continue; } it->scr = pk; it->dst = strdup(pk == 3 ? "files/preset-mod.ini" : "files/cvars.txt"); it->st = TRY; continue; } }
    if (!g->ps5 && !strcmp(ext(l), ".ini") && it->size < 1 << 18) { char f[P]; char *t = snprintf(f, sizeof f, "%s/%s", root, it->src) < (int)sizeof f ? preset_text(f) : 0; if (t) { free(t); it->conv = -1; it->st = NO; it->why = "ReShade preset. MADHOUSE can draw these in PS5 games, not in PS4 games yet"; continue; } }
    if (g->ps5 && unreal && !x4) { char sd[P]; int uk = u4_kind(p, root, it, l, md->name, sd, sizeof sd); if (uk) { it->conv = -1; if (uk == 3) { it->st = NO; continue; } if (it->size > (8 << 20)) { it->st = NO; it->why = "Too big to go into a running game (the limit is 8 MB)"; continue; } it->scr = 1; it->dst = strdup(sd); it->st = !strcmp(ext(l), ".dll") ? TRY : OK; continue; } }
    if (g->ps5 && !x4 && !lo_game(g->name)) { if (unreal && !pc_map_of) pc_map_of = "u"; char sd[P]; int pk = pc_kind(p, root, it, l, md->name, sd, sizeof sd); if (pk) { it->conv = -1; if (pk > 1) { it->st = pk == 2 ? SKIP : NO; continue; } if (it->size > (8 << 20)) { it->st = NO; it->why = "Too big to go into a running game (the limit is 8 MB)"; continue; } it->scr = 6; it->dst = strdup(sd); it->st = TRY; continue; } }
    if (unreal) { char sd[P]; int sk = scr_kind(p, it->src, md->name, sd, sizeof sd);
      if (sk == 2) { it->st = SKIP; it->why = "Part of UE4SS; MADHOUSE has its own script engine"; it->conv = -1; continue; }
      if (sk == 1) { it->conv = -1; if (in(ext(l), PCCODE)) { it->st = NO; char pf[P]; if (in(ext(l), PCMOD) && snprintf(pf, sizeof pf, "%s/%s", root, it->src) < (int)sizeof pf) it->why = pl_why(pf); else it->why = "Windows program code"; continue; } it->scr = 1; it->dst = strdup(sd); it->st = OK; it->why = "Script, runs in MADHOUSE's own engine"; continue; } }
#ifdef MH_GLACIER
    if (gl_game(m, 0, 0)) {                       /* Glacier: archives get their number when they are placed, and the list is written then too */
      const char *b = base(l), *x = ext(l); if (!strcmp(b, "packagedefinition.txt")) { it->conv = -1; it->st = SKIP; it->why = "MADHOUSE writes the game's own list itself"; continue; }
      if (!strcmp(x, ".rpkg")) { char f[P]; it->conv = -1; if (snprintf(f, sizeof f, "%s/%s", root, it->src) >= (int)sizeof f) continue; int c = -1, pa = 0; if (!gl_name(b, &c, &pa)) { glh h; int fd = open(f, O_RDONLY); if (fd >= 0) { if (!gl_head(fd, &h) && h.v2) c = h.chunk; close(fd); } } char *w = why_buf(); int j = gl_judge(f, g->id, w, 220); it->why = w; it->st = j == 0 ? OK : j == 1 ? TRY : NO; if (j < 2 && c < 0) { it->st = NO; it->why = "Its name doesn't say which archive it belongs to"; } if (it->st == NO) continue; char d[80]; snprintf(d, sizeof d, "glacier/%d", c); it->scr = 8; it->dst = strdup(d); continue; }
      if (ends(b, ".entity.patch.json")) { char f[P]; it->conv = -1; if (snprintf(f, sizeof f, "%s/%s", root, it->src) >= (int)sizeof f) continue; char *w = why_buf(); it->st = ge_judge(f, w, 220) ? TRY : NO; it->why = w; if (it->st == TRY) { it->scr = 8; it->dst = strdup("glacier/e"); } continue; }
      if (strstr(b, ".entity.") || strstr(b, ".contract.json") || strstr(b, ".material.json") || strstr(b, ".sfx.wem") || (!strcmp(b, "manifest.json") && it->size > 20)) { it->conv = -1; it->st = strcmp(b, "manifest.json") ? NO : SKIP; it->why = "Made for Simple Mod Framework, which builds the mod on a PC first. Look for a version of this mod with an .rpkg file"; continue; } }
#endif
    if (cod) { char sd[P]; int bk = cod_kind(cod, p, m, root, it, md->name, sd, sizeof sd); if (bk) { it->conv = -1; if (bk == 3) { it->st = NO; continue; } it->scr = 9; it->dst = strdup(sd); it->st = TRY; continue; } }
    if (g->ps5 && !x4) { char sd[P]; int lk = lo_kind(g->name, p, root, it, l, md->name, sd, sizeof sd); if (lk) { it->conv = -1; if (lk == 2) { it->st = SKIP; continue; } if (lk == 3) { it->st = NO; continue; } it->scr = 9; it->dst = strdup(sd); it->st = TRY; continue; } }
    if (g->ps5) { char sd[P]; int ck = x4 ? x4_kind(p, root, m, it, l, md->name, sd, sizeof sd) : cs_kind(p, root, it, l, unity, sd, sizeof sd); if (ck) { it->conv = -1; if (ck == 2) { it->st = SKIP; continue; } if (ck == 3) { it->st = NO; continue; } if (it->size > (8 << 20)) { it->st = NO; it->why = "Too big to go into a running game (the limit is 8 MB)"; continue; }
        it->scr = 6; it->dst = strdup(sd); it->st = it->rank == 1 && x4 ? TRY : OK; if (!x4) it->why = strcmp(ext(l), ".dll") ? "Belongs to a C# script" : "C# script, runs in MADHOUSE's own engine"; continue; } }
    if (strstr(l, "binaries/win64/") || strstr(l, "binaries/wingdk/")) { it->why = "Belongs to the Windows version of the game"; it->conv = -1; continue; }
    if (in(ext(l), PCCODE)) { char pf[P]; if (in(ext(l), PCMOD) && snprintf(pf, sizeof pf, "%s/%s", root, it->src) < (int)sizeof pf) it->why = pl_why(pf); else it->why = "Windows program code"; continue; }
    int best = 0, tie = 0, bi = -1;
    for (int k = m->hb[hashs(base(l2)) % HN]; k >= 0; k = m->e[k].nb) { if (strcmp(base(m->e[k].low), base(l2))) continue; int t = tail(l2, m->e[k].low); if (t > best) { best = t; tie = 0; bi = k; } else if (t == best) tie++; }
    if (best && !tie) hit[i] = bi; else if (best) hit[i] = -2;
    if (hit[i] == -2 && best == 1 && tie >= 2) {   /* "packs/one/x", "packs/two/x" in the game and "mine/x" in the mod: a new neighbour */
      const char *sl = strrchr(l2, '/'); char D[P] = "", mine[256] = ""; int same = sl != 0, any = -1; if (sl) { const char *q = sl; while (q > l2 && q[-1] != '/') q--; snprintf(mine, sizeof mine, "%.*s", (int)(sl - q), q); }
      for (int k = m->hb[hashs(base(l2)) % HN]; k >= 0 && same; k = m->e[k].nb) { if (strcmp(base(m->e[k].low), base(l2))) continue; char t[P]; snprintf(t, sizeof t, "%s", m->e[k].low); char *z = strrchr(t, '/'); if (!z) { same = 0; break; } *z = 0; z = strrchr(t, '/'); if (!z) { same = 0; break; } *z = 0; if (arc_host(m, m->e[k].low)) continue; if (!*D) { strcpy(D, t); any = k; } else if (strcmp(D, t)) same = 0; }
      if (same && *D && *mine && !in(mine, PATHWORD)) { char f[256], t[256]; snprintf(f, sizeof f, "%.*s", (int)(sl - l2 + 1), l2); snprintf(t, sizeof t, "%.*s/%.*s/", (int)strlen(D), m->e[any].path, (int)strlen(mine) > 100 ? 100 : (int)strlen(mine), PTH(it) + (sl - l2) - strlen(mine)); if (ns < 64) { strcpy(sh[ns].from, f); strcpy(sh[ns].to, t); sh[ns++].n = 1000; hit[i] = -1; } } }
    if (!best && ids) for (const char *s = l2; s && !best; s = strchr(s, '/') ? strchr(s, '/') + 1 : 0) { char h[16]; for (int zq = 0; zq < 2 && !best; zq++) { snprintf(h, sizeof h, "#%08x", zq ? zd_id(s) : dunia_id(s)); for (int k = m->hb[hashs(h) % HN]; k >= 0; k = m->e[k].nb) if (!strcmp(base(m->e[k].low), h) && (strstr(m->e[k].low, "zdir.bin/") != 0) == zq) { best = 1; if (bi < 0 || !strncmp(base(m->e[k].low) - 0, h, 0)) bi = k; const char *q = m->e[k].low; size_t z = strlen(q) - 10; while (z && q[z - 1] != '/') z--; if (!strncmp(q + z, "patch.", 6)) { bi = k; break; } } } if (best) { hit[i] = bi; break; } }
    if (hit[i] >= 0) {                          /* learn "mod folder X lives at game folder Y" */
      const char *a = l2, *b = m->e[bi].low; const char *x = a + strlen(a), *y = b + strlen(b); while (x > a && y > b && x[-1] == y[-1]) { x--; y--; }
      while (*x && *y && ((x > a && x[-1] != '/') || (y > b && y[-1] != '/'))) { x++; y++; }
      if (base(m->e[bi].low)[0] == '#') continue;   /* found by its checksum: that teaches nothing about folders */
      char f[256], t[256]; snprintf(f, sizeof f, "%.*s", (int)(x - a), a); snprintf(t, sizeof t, "%.*s", (int)(y - b), m->e[bi].path); int k = 0; for (; k < ns; k++) if (!strcmp(sh[k].from, f) && !strcmp(sh[k].to, t)) break;
      if (k == ns && ns < 64) { strcpy(sh[k].from, f); strcpy(sh[k].to, t); sh[k].n = 0; ns++; } if (k < ns) sh[k].n++;
    }
  }
  for (int i = 0; i < p->n; i++) {
    item *it = &p->v[i]; if (win || it->st == SKIP || it->conv < 0 || in(ext(it->src), PCCODE)) continue;
    char l[P], dst[P] = ""; const char *sp = PTH(it); snprintf(l, sizeof l, "%s", sp); lower(l); const char *x = ext(l);
    if (hit[i] < 0) {                           /* pass 2: use what the mod's other files taught us */
      int bs = -1, bl = -1; for (int k = 0; k < ns; k++) { int fl = strlen(sh[k].from); if (!strncmp(l, sh[k].from, fl) && (fl > bl || (fl == bl && sh[k].n > sh[bs].n))) { bl = fl; bs = k; } }
      if (unreal && in(x, ".pak|.utoc|.ucas|.sig") && bp) {     /* our load order becomes Unreal's patch order */
        char st[300], n[300]; platform_name(base(it->src), n, sizeof n, g->ps5); snprintf(st, sizeof st, "%.*s", (int)(strlen(n) - strlen(ext(n))), n); size_t z = strlen(st); if (z > 2 && !strcasecmp(st + z - 2, "_P")) st[z - 2] = 0;
        snprintf(dst, sizeof dst, "%s%s%s_%d_P%s", paks, *paks ? "/" : "", st, md->order + 10, ext(n));
      } else if (next_patch(m, sp, md->order, dst, sizeof dst)) ;
      else if (bs >= 0) { snprintf(dst, sizeof dst, "%s%s", sh[bs].to, sp + bl); size_t ah = arc_host(m, dst);
        if (ah && dst[ah + 1] != '#' && !strchr(sp + bl, '#')) { int kin = 0; char pl[P]; snprintf(pl, sizeof pl, "%.*s", (int)ah + 1, dst); lower(pl); static __thread char kp[P + 40]; static __thread int kr; char kq[P + 40]; snprintf(kq, sizeof kq, "%p%d%s%.30s", (void *)m, m->n, pl, x); if (!strcmp(kp, kq)) kin = kr; else for (int k = 0; k < m->n && !kin; k++) kin = !strncmp(m->e[k].low, pl, ah + 1) && !strcmp(ext(m->e[k].low), x);   /* that archive holds nothing of this type: beside it, then */ strcpy(kp, kq); kr = kin;
          if (!kin) { char hp[P]; snprintf(hp, sizeof hp, "%.*s", (int)ah, dst); char *z = strrchr(hp, '/'); if (z) z[1] = 0; else hp[0] = 0; snprintf(dst, sizeof dst, "%s%s", hp, sp + bl); } } }
      else {                                    /* pass 3: a folder the game also has */
        char t[P], *v[64]; snprintf(t, sizeof t, "%s", l); int n = split(t, v, 64) - 1, bd = 0, bk = 0, tie = 0, bx = -1;
        for (int k = n - 1; k >= 0 && bd < 2; k--) { char pre[P] = ""; for (int q = 0; q <= k; q++) { if (q) strncat(pre, "/", P - strlen(pre) - 1); strncat(pre, v[q], P - strlen(pre) - 1); }
          for (int q = m->hd[hashs(v[k]) % HN]; q >= 0; q = m->d[q].nb) { if (strcmp(base(m->d[q].low), v[k])) continue; int s = tail(pre, m->d[q].low); if (s > bd) { bd = s; bk = k; bx = q; tie = 0; } else if (s == bd) tie++; } }
        if (bx >= 0 && !tie && (bd > 1 || !in(v[bk], PATHWORD) || !strchr(m->d[bx].path, '/'))) { const char *s = sp; for (int k = 0; k <= bk; k++) s = strchr(s, '/') + 1; snprintf(dst, sizeof dst, "%s/%s", m->d[bx].path, s); }
        else if (creation && datad[0]) {        /* loose Skyrim/Fallout content belongs in Data */
          const char *s = strcasestr(sp, "data/"); static const char *C[] = { "meshes/", "textures/", "scripts/", "sound/", "music/", "interface/", "strings/", "seq/", "video/", 0 };
          s = s && (s == sp || s[-1] == '/') ? s + 5 : 0; for (int k = 0; C[k] && !s; k++) { const char *q = strcasestr(sp, C[k]); if (q && (q == sp || q[-1] == '/')) s = q; }
          if (!s && in(x, ".esp|.esm|.esl|.bsa|.ba2")) s = base(sp); if (!s && it->to) s = sp; if (s) snprintf(dst, sizeof dst, "%s/%s", datad, s);
        }
      }
      char dl[P]; snprintf(dl, sizeof dl, "%s", dst); lower(dl); if (dst[0]) { int k = map_exact(m, dl); if (k >= 0) hit[i] = k; }
      if (dst[0] && hit[i] < 0) {               /* use the game's own upper/lower case for folders */
        char par[P]; snprintf(par, sizeof par, "%s", dl); for (char *s; (s = strrchr(par, '/'));) { *s = 0; int f = -1; for (int k = m->hd[hashs(base(par)) % HN]; k >= 0; k = m->d[k].nb) if (!strcmp(m->d[k].low, par)) { f = k; break; } if (f >= 0) { memcpy(dst, m->d[f].path, strlen(m->d[f].path)); break; } }
      }
    }
    if (hit[i] >= 0) { snprintf(dst, sizeof dst, "%s", m->e[hit[i]].path); it->repl = 1; }
    if (hit[i] == -2) dst[0] = 0;                /* never guess between several candidates */
    if (dst[0] && hit[i] < 0 && all_lower(m, dst)) lower(dst);
    char dl[P]; snprintf(dl, sizeof dl, "%s", dst); lower(dl);
    if (dst[0] && hit[i] < 0) { size_t zh = arc_host(m, dst); if (zh > 8 && !strncasecmp(dst + zh - 8, "zdir.bin", 8)) { it->st = NO; it->why = "New to this game. Its packs only take changes to files it already has"; continue; } }
    if (!dst[0]) { it->st = NO; it->why = hit[i] == -2 ? "Several game files have this name, can't tell which" : recipe(l) ? "A building plan for the PC's Simple Mod Framework, not a finished game file. Install the mod with it on a PC once, then add the chunk...patch...rpkg file it makes" : "The game has nothing that matches this file"; continue; }
    if (is_system(dl)) { it->st = NO; it->why = "Would change protected system files"; continue; }
    judge(it, root, m, hit[i], g); it->dst = strdup(dst); if (it->st == NO && md->force && strcmp(it->why, "Windows program code")) { it->st = TRY; }
  }
  free(hit);
  /* two files aiming at one place means the mod offers options: pick one folder */
  dhash *dh = malloc((p->n + 1) * sizeof *dh); int nd = 0; char *twin = calloc(p->n + 1, 1); for (int i = 0; i < p->n; i++) if (p->v[i].dst) { char l[P]; snprintf(l, sizeof l, "%s", p->v[i].dst); lower(l); dh[nd++] = (dhash){ hashs(l), i }; } qsort(dh, nd, sizeof *dh, cmpdh); for (int i = 1; i < nd; i++) if (dh[i].h == dh[i - 1].h) twin[dh[i].i] = twin[dh[i - 1].i] = 1; free(dh);
  for (int i = 0; i < p->n && !p->nopts && !p->guided; i++) if (twin[i]) for (int k = i + 1; k < p->n; k++) if (twin[k] && !strcasecmp(p->v[i].dst, p->v[k].dst)) {
    char a[P], b[P], *x[64], *y[64]; snprintf(a, P, "%s", p->v[i].src); snprintf(b, P, "%s", p->v[k].src); int n1 = split(a, x, 64), n2 = split(b, y, 64), d = 0; while (d < n1 - 1 && d < n2 - 1 && !strcmp(x[d], y[d])) d++;
    if (d >= n1 - 1 || d >= n2 - 1) continue;
    p->depth = d; sb o = { 0 };                 /* every folder at that depth sharing a target is an option */
    for (int q = 0; q < p->n; q++) if (twin[q]) { char c[P], *z[64]; snprintf(c, P, "%s", p->v[q].src); int n3 = split(c, z, 64), same = n3 > d + 1; for (int r = 0; r < d && same; r++) same = !strcmp(z[r], x[r]); if (!same) continue;
      int dup = 0; for (int r = 0; r < p->n && !dup; r++) if (r != q && twin[r] && !strcasecmp(p->v[r].dst, p->v[q].dst)) dup = 1; char w[P]; snprintf(w, P, "%s\n", z[d]);
      if (dup && !(o.s && (!strncmp(o.s, w, strlen(w)) || ({ char w2[P + 2]; snprintf(w2, sizeof w2, "\n%s", w); strstr(o.s, w2) != 0; })))) { sbs(&o, w); p->nopts++; } }
    if (o.s) snprintf(p->opts, sizeof p->opts, "%s", o.s); free(o.s); break;
  }
  free(twin);
  /* leftovers from the author (work files, checksums, notes) are not a missing part of the mod */
  if (unreal && !win) for (int i = 0; i < p->n; i++) { item *it = &p->v[i]; if (!it->dst || it->scr || it->st == SKIP || !in(ext(it->src), ".txt|.md|.rtf|.pdf|.html|.url|.docx")) continue; char l[P]; snprintf(l, sizeof l, "%s", it->dst); lower(l); if (map_exact(m, l) < 0) { it->st = SKIP; it->why = "An extra from the author, not used by the game"; } }
  { int in_ = 0, pk = 0; for (int i = 0; i < p->n; i++) if (p->v[i].dst && p->v[i].st != NO) { in_++; pk |= in(ext(p->v[i].src), ".pak|.utoc") != 0; }
    for (int i = 0; in_ && i < p->n; i++) { item *it = &p->v[i]; if (it->st != NO || it->dst || !it->why || strcmp(it->why, "The game has nothing that matches this file")) continue; char x[32]; snprintf(x, sizeof x, "%s", ext(it->src)); lower(x);
      if ((unreal && pk && !in(x, ".pak|.utoc|.ucas|.sig")) || in(x, ".txt|.md|.rtf|.doc|.docx|.pdf|.html|.url|.xaml|.psd|.xcf|.kra|.blend|.max|.fbx|.obj|.spp|.sbs|.uasset_source|.sha256|.sha1|.md5|.sfv|.bak|.log|.nfo|.diz")) { it->st = SKIP; it->why = "An extra from the author, not used by the game"; } } }
  if (p->nopts > 1) {
    char pick[2048]; snprintf(pick, sizeof pick, "%s", md->option); char w[2052]; snprintf(w, sizeof w, "%s\n", pick); if (!pick[0] || !strstr(p->opts, w)) {     /* nothing picked yet: the one whose files fit this game best, the first when they're alike */
      int least = 1001; for (const char *s = p->opts; *s; s += strcspn(s, "\n") + 1) { int z = (int)strcspn(s, "\n"), all = 0, no = 0; for (int i = 0; i < p->n; i++) { char c[P], *q[64]; snprintf(c, P, "%s", p->v[i].src); int n = split(c, q, 64); if (n <= p->depth + 1 || p->v[i].st == SKIP || (int)strlen(q[p->depth]) != z || strncmp(q[p->depth], s, z)) continue; all++; no += p->v[i].st == NO; } int r = all ? no * 1000 / all : 1000; if (r < least) { least = r; snprintf(pick, sizeof pick, "%.*s", z, s); } if (!s[z]) break; } }
    for (int i = 0; i < p->n; i++) { char c[P], *z[64]; snprintf(c, P, "%s", p->v[i].src); int n = split(c, z, 64); if (n <= p->depth + 1 || !strcmp(z[p->depth], pick)) continue; snprintf(w, sizeof w, "%.127s\n", z[p->depth]); if (strstr(p->opts, w)) { p->v[i].st = SKIP; p->v[i].why = "Another option of this mod"; free(p->v[i].dst); p->v[i].dst = 0; } }
  }
  /* an Unreal mod is two or three files that only work together: when one can't be used, none of them is ready */
  if (!md->force) for (int i = 0; i < p->n; i++) { if (p->v[i].st != NO || !in(ext(p->v[i].src), ".utoc|.ucas|.pak")) continue; size_t z = strlen(p->v[i].src) - strlen(ext(p->v[i].src)); for (int q = 0; q < p->n; q++) if (q != i && p->v[q].st <= TRY && in(ext(p->v[q].src), ".utoc|.ucas|.pak") && strlen(p->v[q].src) - strlen(ext(p->v[q].src)) == z && !strncasecmp(p->v[q].src, p->v[i].src, z)) { p->v[q].st = NO; p->v[q].why = "Only works together with the file of the same name that can't be used"; } }
  disc_plan(g, m, p);
}
static void plan_save(const char *tid, mod *md, plan *p) {
  sb b = { 0 }; md->nok = md->ntry = md->nno = 0; sbs(&b, "{\"options\":["); int k = 0; for (char *s = p->opts, *q; p->nopts > 1 && (q = strchr(s, '\n')); s = q + 1) { *q = 0; if (k++) sbs(&b, ","); sbj(&b, s); *q = '\n'; }
  sbs(&b, "],\"steps\":["); if (p->steps) sbs(&b, p->steps); sbs(&b, "],\"files\":["); k = 0;
  for (int st = 0; st < 4; st++) for (int i = 0; i < p->n; i++) { item *it = &p->v[i]; if (it->st != st) continue; if (st == OK) md->nok++; if (st == TRY) md->ntry++; if (st == NO) md->nno++; if (st == SKIP || k >= 400) continue;
    sbf(&b, "%s[%d,", k++ ? "," : "", st); sbj(&b, it->src); sbs(&b, ","); sbj(&b, it->dst ? it->dst : ""); sbs(&b, ","); sbj(&b, it->why ? it->why : ""); sbs(&b, "]"); }
  sbs(&b, "]}"); char f[P]; moddir(f, tid, md->id, "plan.json"); spit(f, b.s, b.n); free(b.s);
}

/* ---------------- ampr_emu.index: dumps that use the AMPR emulator list every file here ---------------- */
/* Format AMPRIDX3, from drakmor/ampr_emu tools/build_ampr_index.py. The game's index is read, our files are
 * added or updated, and the new copy goes in the mod layer. The original stays as it is. */
typedef struct { char *p; uint64_t size; int64_t t; } arow; typedef struct { arow *r; size_t n, cap; int bad; } aidx;
static void ax_add(aidx *x, const char *p, size_t l, uint64_t size, int64_t t) {
  if (x->n == x->cap) { size_t c = x->cap * 2 + 256; arow *q = realloc(x->r, c * sizeof *q); if (!q) { x->bad = 1; return; } x->r = q; x->cap = c; }
  char *s = malloc(l + 1); if (!s) { x->bad = 1; return; } memcpy(s, p, l); s[l] = 0; x->r[x->n++] = (arow){ s, size, t };
}
static int ax_fold(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int ax_cmp(const void *a, const void *b) { const uint8_t *x = (uint8_t *)((arow *)a)->p, *y = (uint8_t *)((arow *)b)->p; while (*x && ax_fold(*x) == ax_fold(*y)) { x++; y++; } return ax_fold(*x) - ax_fold(*y); }
static int ax_read(aidx *x, const char *file) {
  size_t n; uint8_t *b = (uint8_t *)slurp(file, 256u << 20, &n); if (!b) return -1; int rc = -1;
  if (n >= 48 && !memcmp(b, "AMPRIDX3", 8) && le(b + 8, 4) == 3 && le(b + 12, 4) == 24) {
    uint64_t c, l; memcpy(&c, b + 16, 8); memcpy(&l, b + 24, 8);
    if (c && c < 4000000 && l <= n && 48 + c * 24 + l <= n) { const uint8_t *blob = b + 48 + c * 24; rc = 0;
      for (uint64_t i = 0; i < c && !rc; i++) { const uint8_t *r = b + 48 + i * 24; uint64_t o = le(r, 4), k = le(r + 4, 4), z; int64_t t; memcpy(&z, r + 8, 8); memcpy(&t, r + 16, 8); if (o + k >= l || blob[o + k]) rc = -1; else ax_add(x, (const char *)blob + o, k, z, t); } } }
  free(b); return x->bad ? -1 : rc;
}
static int ax_cb(const char *full, const char *rel, off_t size, void *u) {
  aidx *x = u; if (!strcasecmp(rel, "ampr_emu.index") || !strncasecmp(rel, "fakelib", 7)) return 0; struct stat st; if (stat(full, &st)) { x->bad = 1; return 1; }
  char p[P + 8]; snprintf(p, sizeof p, "/app0/%s", rel); arow k = { p, 0, 0 };
  for (size_t i = 0; i < x->n; i++) if (!ax_cmp(&x->r[i], &k)) { x->r[i].size = size; x->r[i].t = st.st_mtime; return 0; }
  ax_add(x, p, strlen(p), size, st.st_mtime); return x->bad;
}
static int ax_write(aidx *x, const char *out) {
  qsort(x->r, x->n, sizeof *x->r, ax_cmp); uint64_t l = 0, ns = 2; for (size_t i = 0; i < x->n; i++) l += strlen(x->r[i].p) + 1; while (ns < x->n * 2) ns <<= 1;
  uint64_t ho = (48 + x->n * 24 + l + 15) & ~15ull, tot = ho + ns * 16; uint8_t *b = calloc(1, tot); if (!b) return -1; uint32_t v[2] = { 3, 24 }, w[2] = { 16, (uint32_t)ns }; uint64_t q[3] = { x->n, l, ho };
  memcpy(b, "AMPRIDX3", 8); memcpy(b + 8, v, 8); memcpy(b + 16, q, 24); memcpy(b + 40, w, 8); uint32_t o = 0;
  for (size_t i = 0; i < x->n; i++) {
    uint32_t k = strlen(x->r[i].p), h2[2] = { o, k }; uint8_t *r = b + 48 + i * 24; memcpy(r, h2, 8); memcpy(r + 8, &x->r[i].size, 8); memcpy(r + 16, &x->r[i].t, 8); memcpy(b + 48 + x->n * 24 + o, x->r[i].p, k + 1); o += k + 1;
    uint64_t h = 1469598103934665603ull; for (const uint8_t *s = (uint8_t *)x->r[i].p; *s; s++) { h ^= (uint8_t)ax_fold(*s); h *= 1099511628211ull; } if (!h) h = 1;
    uint64_t pos = h & (ns - 1); uint32_t dup = 0; for (;; pos = (pos + 1) & (ns - 1)) { uint8_t *t = b + ho + pos * 16; if (!le(t + 8, 4)) break; if (!memcmp(t, &h, 8)) { dup = 1; t[12] |= 1; } }
    uint32_t e[2] = { (uint32_t)i + 1, dup }; memcpy(b + ho + pos * 16, &h, 8); memcpy(b + ho + pos * 16 + 8, e, 8); }
  int rc = spit(out, b, tot); free(b); return rc;
}
static int ax_update(const char *id, const char *tree, const char *build) {   /* 0: done or not needed */
  char s[P], c[P], o[P]; aidx x = { 0 }; int rc = -1; snprintf(s, sizeof s, "%s/ampr_emu.index", tree); snprintf(c, sizeof c, HOME "/index/%s.ampr", id); snprintf(o, sizeof o, "%s/ampr_emu.index", build);
  const char *f = tree[0] && isfile(s) ? s : isfile(c) ? c : 0; if (!f) return 0;
  if (!ax_read(&x, f)) { walk(build, "", 0, ax_cb, &x); if (!x.bad) rc = ax_write(&x, o); } for (size_t i = 0; i < x.n; i++) free(x.r[i].p); free(x.r); return rc;
}

/* ---------------- package.manifest: Unreal's list of which chunk each file belongs to ---------------- */
typedef struct { const char *text; sb add; char dir[P]; } pmx;
static int pm_cb(const char *full, const char *rel, off_t size, void *u) {
  (void)full; (void)size; pmx *x = u; if (!in(ext(rel), ".pak|.utoc|.ucas")) return 0; sb q = { 0 }; sbj(&q, rel); size_t d = base(rel) - rel;
  if (q.s && !strcasestr(x->text, q.s)) { char k[P + 2]; snprintf(k, sizeof k, "\"%.*s", (int)d, rel); if (strcasestr(x->text, k)) { if (!x->dir[0]) snprintf(x->dir, P, "%.*s", P - 1, k); if (!strcmp(x->dir, k)) { sbs(&x->add, q.s); sbs(&x->add, ",\n        "); } } } free(q.s); return 0;
}
/* new files join the chunk that already holds the first file of their folder (chunk 0, always loaded) */
static char *pm_edit(const char *text, const char *build) {
  J *j = jparse(text); int ok = jg(j, "chunks") != 0; jfree(j); if (!ok) return 0; pmx x = { text, { 0 }, "" }; walk(build, "", 0, pm_cb, &x); if (!x.add.n) { free(x.add.s); return strdup(text); }
  const char *at = strcasestr(text, x.dir); sb o = { 0 }; sbn(&o, text, at - text); sbn(&o, x.add.s, x.add.n); sbs(&o, at); free(x.add.s); j = jparse(o.s); ok = jg(j, "chunks") != 0; jfree(j); if (!ok) { free(o.s); return 0; } return o.s;
}
static int pm_update(const char *id, const char *tree, const char *build) {
  char s[P], c[P], o[P]; snprintf(s, sizeof s, "%s/package.manifest", tree); snprintf(c, sizeof c, HOME "/index/%s.pman", id); snprintf(o, sizeof o, "%s/package.manifest", build); char *t = tree[0] ? slurp(s, 8 << 20, 0) : 0; if (!t) t = slurp(c, 8 << 20, 0); if (!t) return 0;
  char *e = pm_edit(t, build); int rc = e ? (strcmp(e, t) ? spit(o, e, strlen(e)) : 0) : 0; free(e); free(t); return rc;   /* an unknown layout is left alone */
}

/* ---------------- put the enabled mods over the game ---------------- */
/* ShadowMount+ layers backports/<ID> over a game when it starts. The game's files never change.
 * A backport the user already had is kept as the bottom layer and put back on undo. */
static int own_file(const char *tid, char *o) { return snprintf(o, P, HOME "/active/%s", tid); }
/* A second copy of that note outside our folder. If the player deletes /data/madhouse while mods are on, the next start
 * still knows which layers are ours, instead of taking them for the player's own backports and keeping them for good. */
#define LAYERS ROOTFS "/data/.madhouse-layers"
static int own_save(const char *tid, const char *t, size_t n) { char p[P]; mkdirs(LAYERS); snprintf(p, sizeof p, LAYERS "/%s", tid); spit(p, t, n); own_file(tid, p); return spit(p, t, n); }
static void own_drop(const char *tid) { char p[P]; own_file(tid, p); unlink(p); snprintf(p, sizeof p, LAYERS "/%s", tid); unlink(p); rmdir(LAYERS); }
static int layer_undo(char *t) {                   /* t: "our layer\nthe player's own backport, set aside\n" */
  char *k = strchr(t, '\n'); if (k) { *k++ = 0; k[strcspn(k, "\n")] = 0; } { size_t z = strlen(t), q = strlen("/" WKEEP); if (z > q && !strcmp(t + z - q, "/" WKEEP) && !strstr(t, "..")) { t[z - q] = 0; return isdir(t) ? win_swap(t, 0) : 0; } } if (!strstr(t, "/backports/") || strstr(t, "..")) return -1;
  if (isdir(t)) { char old[P]; char *b = strrchr(t, '/'); snprintf(old, sizeof old, "%.*s/off-old-%s", (int)(b - t), t, b + 1); rmtree(old); if (rename(t, old)) return -1; rmtree(old); }
  if (k && *k && isdir(k)) { char *b = strrchr(k, '/'); char bk[P]; if (b && !strncmp(b + 1, "off-", 4)) { snprintf(bk, sizeof bk, "%.*s/%s", (int)(b - k), k, b + 5); if (rename(k, bk)) return -1; } } return 0;
}
static int ours_cb(const char *full, const char *rel, off_t size, void *u) {   /* names only MADHOUSE gives: something_10_p.pak */
  (void)full; (void)size; int *n = u; char l[P]; snprintf(l, sizeof l, "%s", base(rel)); lower(l); char *x = strrchr(l, '.'); if (!x || !in(x, ".pak|.utoc|.ucas|.sig")) { n[1]++; return 0; } *x = 0; size_t z = strlen(l); if (z < 6 || strcmp(l + z - 2, "_p")) { n[1]++; return 0; }
  char *q = l + z - 3; int d = 0; while (q > l && isdigit((uint8_t)*q)) { q--; d++; } if (d < 2 || *q != '_') n[1]++; else n[0]++; return 0;
}
static void orphans(void) {
  DIR *d = opendir(HOME "/active"); struct dirent *e; char p[P], o[P];
  while (d && (e = readdir(d))) if (okid(e->d_name)) { snprintf(o, sizeof o, LAYERS "/%s", e->d_name); own_file(e->d_name, p); if (!isfile(o)) { size_t n; char *t = slurp(p, 8192, &n); if (t) { mkdirs(LAYERS); spit(o, t, n); free(t); } } } if (d) closedir(d);
  d = opendir(LAYERS); while (d && (e = readdir(d))) if (okid(e->d_name)) { own_file(e->d_name, p); if (isfile(p)) continue; snprintf(o, sizeof o, LAYERS "/%s", e->d_name); char *t = slurp(o, 8192, 0); if (t && !layer_undo(t)) { unlink(o); printf("madhouse: took a leftover layer off %s\n", e->d_name); } free(t); } if (d) { closedir(d); rmdir(LAYERS); }
  d = opendir(LAY ""); while (d && (e = readdir(d))) if (okid(e->d_name)) { own_file(e->d_name, p); if (isfile(p)) continue; int n[2] = { 0, 0 }; snprintf(p, sizeof p, LAY "/%s", e->d_name); if (!isdir(p)) continue; walk(p, "", 0, ours_cb, n);   /* from versions before this one: set aside, never deleted */
      if (n[0] && !n[1]) { snprintf(o, sizeof o, LAY "/off-leftover-%s", e->d_name); if (!isdir(o) && !rename(p, o)) printf("madhouse: set a leftover layer of %s aside\n", e->d_name); } } if (d) closedir(d);
}
static int find_backport(const char *dir, const char *tid, char *o) {   /* "PPSA12345" or "PPSA12345 Game Name" */
  snprintf(o, P, "%s/%s", dir, tid); if (isdir(o)) return 1; DIR *d = opendir(dir); struct dirent *e; int r = 0; if (!d) return 0;
  while (!r && (e = readdir(d))) if (!strncmp(e->d_name, tid, 9) && !isalnum((uint8_t)e->d_name[9])) { snprintf(o, P, "%s/%s", dir, e->d_name); r = isdir(o); } closedir(d); return r;
}
typedef struct { const char *root; const char *out; double total, now; int err; int skip; } cpc;
static int put(const char *src, const char *dst) { if (mkparent(dst)) return -1; unlink(dst); return link(src, dst) && copyfile(src, dst) ? -1 : 0; }
static int base_cb(const char *full, const char *rel, off_t size, void *u) { (void)size; cpc *c = u; char d[P]; if (snprintf(d, sizeof d, "%s/%s", c->out, rel) >= (int)sizeof d || put(full, d)) c->err = 1; return c->err; }
__attribute__((unused)) static int cnt_cb(const char *f, const char *r, off_t s, void *u) { (void)f; (void)r; (void)s; ++*(int *)u; return 0; }
/* The PS5's own fast loader (libSceAmpr) can't read files that lie over a game: the game stops with APR_FATAL_ERROR_ASYNC. An
 * open source stand-in for it can (drakmor/ampr_emu, quer3q/ampr-emu-ng). MADHOUSE fetches it when a game needs it and has none
 * of its own; a copy the player added goes first. Some ShadowMount+ versions take only the layer's fakelib, so the game's own
 * go along. 0: fine, 1: none found, 2: the game's own libraries are needed first */
#define APR_LIB "libSceAmpr.sprx"
static int apr_ok(const char *f) { uint8_t h[4] = { 0 }; struct stat st; int d = open(f, O_RDONLY); if (d < 0) return 0; int ok = read(d, h, 4) == 4 && !fstat(d, &st) && st.st_size > 20000 && (rd32(h) == 0x1D3D154F || rd32(h) == 0xEEF51454); close(d); return ok; }
static int apr_find(char *o) {
  static const char *D[] = { HOME, ROOTFS "/data/shadowmount/emus", ROOTFS "/data/shadowmount/fakelib", ROOTFS "/data/krakenmount/ampr", 0 };
  for (int i = 0; D[i]; i++) { snprintf(o, P, "%s/" APR_LIB, D[i]); if (apr_ok(o)) return 1; } return 0;
}
/* The one MADHOUSE fetches, from the people who make it (GPL-3.0). The checksum is fixed, so nothing else can take its place */
#define APR_URL "https://github.com/quer3q/ampr-emu-ng/releases/download/v0.5.4/" APR_LIB
#define APR_SHA "61ad78cf0bcb8baa5f64d356139b501e696818dcf58dcd64828d0b1b2c753e15"
static char apr_err[160];
static int net_fetch(const char *url, const char *file, char *err, size_t en);
static int apr_get(void) { const char *t = HOME "/tmp/loader.part", *d = HOME "/" APR_LIB; char got[65] = ""; size_t n = 0; uint8_t *b; apr_err[0] = 0; mkdirs(HOME "/tmp"); job(-1, "Getting the file loader this game needs");
  if (net_fetch(APR_URL, t, apr_err, sizeof apr_err)) { unlink(t); return -1; } b = (uint8_t *)slurp(t, 16 << 20, &n); if (b) sha256_hex(b, n, got); free(b); if (strcmp(got, APR_SHA)) { unlink(t); snprintf(apr_err, sizeof apr_err, "the download wasn't what it should be"); return -1; }
  int r = copyfile(t, d); unlink(t); if (r) snprintf(apr_err, sizeof apr_err, "it couldn't be saved"); return r ? -1 : 0; }
/* PS4: GoldHEN's own file redirector (afr.prx) has to be on for the game. Its list is only added to, never rewritten */
#ifdef MH_PS4
#ifndef GH
#define GH ROOTFS "/data/GoldHEN"
#endif
static char afr_err[200];
static int afr_on(const char *id) {
  const char *A[] = { "/data/GoldHEN/plugins/afr.prx", "/data/GoldHEN/afr.prx", "/user/data/GoldHEN/plugins/afr.prx", 0 }, *a = 0; char f[P], h[24]; for (int i = 0; A[i] && !a; i++) { snprintf(f, sizeof f, ROOTFS "%s", A[i]); if (isfile(f)) a = A[i]; }
  if (!a) { snprintf(afr_err, sizeof afr_err, "GoldHEN's afr.prx plugin is missing. It puts mods over PS4 games. Copy it to /data/GoldHEN/plugins and try again"); return -1; }
  char *t = slurp(GH "/plugins.ini", 1 << 20, 0); sb b = { 0 }; int in_ = 0, all = 0, have = 0, sec = 0; snprintf(h, sizeof h, "[%s]", id);
  for (char *l = t; l && *l;) { size_t n = strcspn(l, "\n"); char q[P]; snprintf(q, sizeof q, "%.*s", (int)(n < P - 1 ? n : P - 1), l); char *z = q; while (*z == ' ' || *z == '\t') z++; z[strcspn(z, "\r;#")] = 0; for (size_t k = strlen(z); k && z[k - 1] == ' ';) z[--k] = 0;
    sbn(&b, l, n); sbs(&b, "\n"); if (*z == '[') { all = !strcasecmp(z, "[default]"); in_ = !strcmp(z, h); if (in_ && !sec) { sec = 1; sbf(&b, "%s\n", a); } } else if (in_ && !strcmp(z, a)) have |= 1; else if (all && strstr(z, "/afr.prx")) have |= 1; l += n + (l[n] == '\n'); }
  if (!sec) sbf(&b, "%s%s\n%s\n", b.n ? "\n" : "", h, a); int r = 0; if (!have) { if (t && !isfile(GH "/plugins.ini.before-madhouse")) copyfile(GH "/plugins.ini", GH "/plugins.ini.before-madhouse"); mkdirs(GH); r = spit(GH "/plugins.ini", b.s, b.n); } free(b.s); free(t);
  if (r) snprintf(afr_err, sizeof afr_err, "Couldn't switch on GoldHEN's afr.prx for this game"); return r; }
#endif
static int apr_flag(const char *id) { char p[P]; snprintf(p, sizeof p, HOME "/index/%s.apr", id); char *t = slurp(p, 8, 0); int v = t ? atoi(t) : 0; free(t); return v; }   /* 1: seen to need it, -1: seen to be worse with it, 2 and -2: the player's own choice */
static void apr_mark(const char *id, int v) { char p[P], b[8]; snprintf(p, sizeof p, HOME "/index/%s.apr", id); snprintf(b, sizeof b, "%d", v); mkdirs(HOME "/index"); spit(p, b, strlen(b)); }
static int apr_fill(const char *id, gmap *m, const char *tree, const char *build) {
  char s[P], d[P], e[P]; for (int i = 0; i < m->n; i++) if (!strcmp(m->e[i].low, "fakelib/libsceampr.sprx") || !strcmp(m->e[i].low, "fakelib2/libsceampr.sprx")) return 0;
  snprintf(d, sizeof d, "%s/fakelib2", build); if (isdir(d)) return 0; snprintf(d, sizeof d, "%s/fakelib/" APR_LIB, build); if (isfile(d)) return 0; if (!apr_find(e) && (apr_get() || !apr_find(e))) return 1;
  for (int i = 0; i < m->n; i++) { if (strncmp(m->e[i].low, "fakelib/", 8)) continue; char q[P]; if (snprintf(q, sizeof q, "%s/%s", build, m->e[i].path) >= (int)sizeof q || isfile(q)) continue;
    snprintf(s, sizeof s, "%s/%.600s", tree, m->e[i].path); if (!tree[0] || !isfile(s)) snprintf(s, sizeof s, HOME "/index/%s.lib/%.600s", id, m->e[i].path + 8); if (!isfile(s) || mkparent(q) || copyfile(s, q)) { snprintf(q, sizeof q, "%s/fakelib", build); rmtree(q); return 2; } }
  if (mkparent(d)) return 2; return copyfile(e, d) ? 2 : 0;
}
static char uc_said[300], apr_said[300], win_said[300], made_no[420], made_who[200];                          /* loaders a mod wants that couldn't be had */
static slist lo_list;                                             /* files for a loader outside the game */
/* Blueprint mods ("LogicMods"): a pak holding an actor of its own, /Game/Mods/<name of the pak>/ModActor. On a PC a loader puts it
 * into every level. Ours does the same: it only needs to know the names */
static int mm(const char *h, size_t n, const char *w); static int pak_has(const char *file, const char *a, const char *b);
static void bp_mod(const game *g, item *it, const char *src, slist *scr, char *tree, const char *build) {
  int is = strcasestr(src, "/logicmods/") != 0 || pak_has(src, "ModActor.", "ModActor.uasset") > 0; char t[P]; if (!is) { snprintf(t, sizeof t, "%.*s.utoc", (int)(strlen(src) - 4), src); is = isfile(t) && pak_has(t, "ModActor", "ModActor.uasset") > 0; } if (!is) return;
  char n[80], d[P]; snprintf(n, sizeof n, "%.*s", (int)(strlen(base(src)) - 4), base(src)); if (!*n || strchr(n, '|')) return; mkdirs(HOME "/tmp/bp"); snprintf(t, sizeof t, HOME "/tmp/bp/%s", n); if (spit(t, n, strlen(n))) return; snprintf(d, sizeof d, "Mods/%s/blueprint.txt", n); sl_add(scr, t, d);
  ue_profile pr; char w[200] = "this game's files aren't readable right now"; if (prof_load(g->id, &pr) && tree[0]) scr_study(g->id, tree, build, w, sizeof w);
  if (!prof_load(g->id, &pr) && pr.unreal) it->why = "Blueprint mod. MADHOUSE puts it into every level"; else { char *q = why_buf(); snprintf(q, 220, "Blueprint mod, but it can't start: %s", w); it->why = q; }
}
#include "ucmerge.h"
#include "uetex.h"
static void io_keep(gmap *m, const char *id, const char *root, const char *src) { char d[P]; snprintf(d, sizeof d, HOME "/index/%s.io", id); rmtree(d); if (!strcmp(src, "pkg") && !strcmp(m->engine, "Unreal")) uc_keep(m, id, root); }
static int apply_layer(game *g, char *why, size_t wn, int *files, int *clash, slist *scr, sb *cv) {
  char bp[P], build[P], own[P], old[P], keep[P] = "", nowp[P]; *files = *clash = 0; why[0] = 0; mod *ms; int nm = mods_of(g->id, &ms), on = 0; for (int i = 0; i < nm; i++) on += ms[i].on;
  { char r[P]; snprintf(r, sizeof r, ROOTFS "/mnt/sandbox/%s_000/app0", g->id); if (isdir(r)) { snprintf(why, wn, "Close %s first, then try again", g->name); free(ms); return -1; } }
  char wroot[P] = ""; int win = win_get(g->id, wroot); if (win) { snprintf(bp, sizeof bp, "%.900s/" WKEEP, wroot); if (!on) { int bad = win_swap(wroot, 0); if (bad) snprintf(why, wn, "Couldn't put the originals back. Is the game open?"); else own_drop(g->id); free(ms); return bad; } }
  if (!win) mkdirs(LAY ""); if (!win) snprintf(bp, sizeof bp, strcmp(g->src, "disc") ? LAY "/%s" : HOME "/discs/out/%s", g->id);
  if (!win && (!strcmp(g->src, "folder") || !strcmp(g->src, "image"))) { char par[P]; snprintf(par, sizeof par, "%s", g->path); char *s = strrchr(par, '/'); if (s) { *s = 0; char t[P + 16], f[P]; snprintf(t, sizeof t, "%s/backports", par); if (strcmp(par, HB) && find_backport(t, g->id, f)) snprintf(bp, sizeof bp, "%.1000s/%s", t, g->id); } }
  char bdir[P]; snprintf(bdir, sizeof bdir, "%s", bp); *strrchr(bdir, '/') = 0; own_file(g->id, own);
  if (win) snprintf(bdir, sizeof bdir, HOME "/tmp"); else { char *t = slurp(own, 8192, 0); if (t) { char *nl = strchr(t, '\n'); if (nl) { *nl = 0; snprintf(bp, sizeof bp, "%s", t); snprintf(keep, sizeof keep, "%s", nl + 1); keep[strcspn(keep, "\n")] = 0; } snprintf(bdir, sizeof bdir, "%s", bp); char *q = strrchr(bdir, '/'); if (q) *q = 0; free(t); }
    else if (find_backport(bdir, g->id, old)) {   /* the user's own: step aside, stay underneath */
      snprintf(keep, sizeof keep, "%s/off-%s", bdir, base(old)); if (rename(old, keep)) { snprintf(why, wn, "Couldn't move your existing backport aside"); free(ms); return -1; }
      sb b = { 0 }; sbf(&b, "%s\n%s\n", bp, keep); if (own_save(g->id, b.s, b.n)) { if (rename(keep, old)) {} free(b.s); free(ms); snprintf(why, wn, "Couldn't save my notes"); return -1; } free(b.s); } }
  snprintf(old, sizeof old, "%s/off-old-%s", bdir, g->id);
  if (!on) {                                     /* back to stock */
    if (isfile(own)) { if (isdir(bp)) { rmtree(old); if (rename(bp, old)) { snprintf(why, wn, "Couldn't remove the mod layer. Is the game open?"); free(ms); return -1; } } if (keep[0] && isdir(keep)) { char bk[P]; snprintf(bk, sizeof bk, "%s/%s", bdir, base(keep) + 4); if (rename(keep, bk)) {} } own_drop(g->id); rmtree(old); }
    free(ms); return 0;
  }
  if (g->ps5 && !win && !strcmp(g->engine, "Unreal")) for (int i = 0; i < nm; i++) if (ms[i].on) ut_mod(g->id, ms[i].id);   /* PC textures into the PS5's order, once for each mod */
  gmap *m = map_load(g->id); if (!m) { snprintf(why, wn, "I haven't learned this game's files yet"); free(ms); return -1; }
  snprintf(build, sizeof build, "%s/off-build-%s", bdir, g->id); rmtree(build); if (mkdirs(build)) { snprintf(why, wn, "Couldn't create the mod layer"); map_done(m); free(ms); return -1; }
  cpc c = { 0, build, 0, 0, 0, 0 }; if (keep[0]) walk(keep, "", 0, base_cb, &c);
  
made_no[0] = 0;
#ifdef MH_GLACIER
  static glb GLB; memset(&GLB, 0, sizeof GLB);
#endif
  static ins I; memset(&I, 0, sizeof I); static bld B; memset(&B, 0, sizeof B); B.g = g; B.m = m; snprintf(B.build, P, "%s", build); snprintf(B.dir, P, HOME "/tmp/stage"); rmtree(B.dir); mkdirs(B.dir); keys_load(&B.ks, g->id); char *tree = B.tree; find_tree(g, tree); sb plug = { 0 }, nw = { 0 }; int bad = c.err, k = 0, us = 0, uny = 0; { char u[P]; snprintf(u, sizeof u, UEDIR "/%s/unity", g->id); unlink(u); snprintf(u, sizeof u, UEDIR "/%s/gta4", g->id); unlink(u); } char uw[200] = "Couldn't study this game"; ue_profile pr; memset(&pr, 0, sizeof pr);
  for (int i = 0; i < nm && !bad; i++) {
    if (!ms[i].on) continue; job(k++ * 100 / on, "Adding %s", ms[i].name); char root[P]; moddir(root, g->id, ms[i].id, "files"); plan p; make_plan(g, m, root, &ms[i], &p);
    for (int q = 0; q < p.n && !bad; q++) { item *it = &p.v[q]; char s[P], d[P], o[P], w[200]; if (it->st > TRY || !it->dst) continue;
      if (it->scr == 7) { char iw[200] = ""; int ir = -2; if (snprintf(s, sizeof s, "%s/%s", root, it->src) >= (int)sizeof s) continue; if (ins_open(&I, &B) < 0) { snprintf(iw, sizeof iw, "%s", I.why); ir = 0; } else if (it->rank == 4) ir = ins_suit(&I, s, iw, sizeof iw); else { char *z = strchr(it->dst + 4, '/'); ir = z ? ins_file(&I, s, atoi(it->dst + 4), strtoull(z + 1, 0, 16), it->rank, iw, sizeof iw) : 0; } if (ir < 0) { bad = 1; break; } if (!ir) { it->st = NO; char *q2 = why_buf(); snprintf(q2, 220, "%s", iw); it->why = q2; snprintf(made_who, sizeof made_who, "%s", ms[i].name); snprintf(made_no, sizeof made_no, "%.120s couldn't be built: %.200s", ms[i].name, q2); } else ++*files; continue; }
#ifdef MH_GLACIER
      if (it->scr == 8) { char gw_[200] = ""; if (snprintf(s, sizeof s, "%s/%s", root, it->src) >= (int)sizeof s) continue; int gr; if (it->dst[8] == 'e') { bl_tree(&B); gr = ge_build(&GLB, m, s, tree, build, gw_, sizeof gw_); } else gr = gl_place(&GLB, m, s, atoi(it->dst + 8), build, gw_, sizeof gw_); if (gr < 0) { bad = 1; break; } if (!gr) { it->st = NO; char *q2 = why_buf(); snprintf(q2, 220, "%s", gw_); it->why = q2; snprintf(made_who, sizeof made_who, "%s", ms[i].name); snprintf(made_no, sizeof made_no, "%.120s couldn't be built: %.200s", ms[i].name, q2); } else ++*files; continue; }
#endif
      if (it->scr == 9) { if (snprintf(s, sizeof s, "%s/%s", root, it->src) >= (int)sizeof s) continue; sl_add(&lo_list, s, it->dst); ++*files; continue; }
      if (it->scr == 6) { if (snprintf(s, sizeof s, "%s/%s", root, it->src) >= (int)sizeof s) continue; sl_add(scr, s, it->dst); if (!strncmp(it->dst, "PC/", 3)) { static __thread char tried[16]; if ((prof_load(g->id, &pr) || !pr.unreal) && strcmp(tried, g->id)) { snprintf(tried, sizeof tried, "%s", g->id); char w2[200]; if (!tree[0]) bl_tree(&B); if (tree[0]) scr_study(g->id, tree, build, w2, sizeof w2); } continue; } if (!uny && x4_game(m)) { uny = 1; char u[P]; snprintf(u, sizeof u, UEDIR "/%s", g->id); mkdirs(u); snprintf(u, sizeof u, UEDIR "/%s/gta4", g->id); spit(u, "1", 1); chmod(u, 0666); } if (!uny) { uny = 1; char md_[P] = "Il2CppUserAssemblies.prx"; for (int e = 0; e < m->n; e++) if (strstr(base(m->e[e].low), "il2cpp") && in(ext(m->e[e].low), ".prx|.sprx")) snprintf(md_, sizeof md_, "%s", base(m->e[e].path)); char u[P]; if (tree[0]) { snprintf(u, sizeof u, "%s/Media/Modules", tree); DIR *dd = opendir(u); struct dirent *de; while (dd && (de = readdir(dd))) if (strcasestr(de->d_name, "il2cpp") && in(ext(de->d_name), ".prx|.sprx")) snprintf(md_, sizeof md_, "%s", de->d_name); if (dd) closedir(dd); } snprintf(u, sizeof u, UEDIR "/%s", g->id); mkdirs(u); snprintf(u, sizeof u, UEDIR "/%s/unity", g->id); spit(u, md_, strlen(md_)); chmod(u, 0666); } continue; }
      if (it->scr) { if (!us) { if (!tree[0] && prof_load(g->id, &pr)) bl_tree(&B); us = (scr_study(g->id, tree, build, uw, sizeof uw) && tree[0]) || prof_load(g->id, &pr) ? -1 : 1; } const char *no = us < 0 ? uw : it->scr == 3 ? ((pr.got[GOT_FLIP] || pr.got[GOT_CPUFLIP]) && pr.got[GOT_REG] && pr.got[GOT_ATTR] ? 0 : "This game shows its frames in a way effects can't join yet") : pr.unreal ? 0 : "Unreal's inner workings weren't found in this game";
        if (no) { it->st = NO; char *w = why_buf(); snprintf(w, 220, "%s", no); it->why = w; continue; } if (snprintf(s, sizeof s, "%s/%s", root, it->src) >= (int)sizeof s) continue; if (it->scr == 4) { char *t = slurp(s, 1 << 18, 0); if (t) cvar_lines(t, cv); free(t); } else sl_add(scr, s, it->dst); continue; }
      if (snprintf(s, sizeof s, "%s/%s", root, it->src) >= (int)sizeof s || snprintf(d, sizeof d, "%s/%s", build, it->dst) >= (int)sizeof d) continue; w[0] = 0; int pl = bl_place(&B, s, it, clash, w, sizeof w); if (pl < 0) { bad = 1; break; } if (!pl) { it->st = NO; char *q2 = why_buf(); snprintf(q2, 220, "%s", w); it->why = q2; continue; }
      if (!it->repl) sbf(&nw, "%s\n", it->dst);
      ++*files; if (in(ext(it->dst), ".esp|.esm|.esl") && !it->repl) sbf(&plug, "%s\n", base(it->dst));
      if (!strcasecmp(ext(it->dst), ".pak") && !strcmp(m->engine, "Unreal")) bp_mod(g, it, s, scr, tree, build);
      if (!strcasecmp(ext(it->dst), ".pak") && !it->repl && tree[0]) {   /* a signed game wants a .sig beside every pak */
        char sig[P]; snprintf(sig, sizeof sig, "%.*s.sig", (int)(strlen(d) - 4), d); for (int e = 0; e < m->n && !isfile(sig); e++) if (!strcmp(ext(m->e[e].low), ".sig")) { snprintf(o, sizeof o, "%s/%s", tree, m->e[e].path); copyfile(o, sig); } } }
    plan_save(g->id, &ms[i], &p); mod_save(g->id, &ms[i]); plan_free(&p);
  }
  if (plug.n && !bad) for (int e = 0; e < m->n; e++) if (!strcmp(ext(m->e[e].low), ".ccc")) {   /* Skyrim.ccc / Fallout4.ccc lists plugins to load */
    char o[P], d[P]; snprintf(d, sizeof d, "%s/%s", build, m->e[e].path); snprintf(o, sizeof o, "%s/%s", isfile(d) ? build : tree, m->e[e].path); size_t n = 0; char *t = slurp(o, 1 << 20, &n); if (!t) continue;
    sb b = { 0 }; sbn(&b, t, n); if (n && t[n - 1] != '\n') sbs(&b, "\r\n"); for (char *s = plug.s, *q; (q = strchr(s, '\n')); s = q + 1) sbf(&b, "%.*s\r\n", (int)(q - s), s); mkparent(d); if (spit(d, b.s, b.n)) bad = 1; free(b.s); free(t); break; }
  int inn = I.nv; if (!bad && ins_save(&I)) bad = 1; ins_end(&I);
  char aw_[200] = "";
#ifdef MH_GLACIER
  if (!bad && gl_finish(&GLB, m, g->id, tree, build, aw_, sizeof aw_)) bad = 3;
#endif
  free(plug.s); if (!bad && nw.n) bl_lists(&B, &nw); free(nw.s); if (!bad && bl_archives(&B, aw_, sizeof aw_)) bad = 2; apr_said[0] = 0; if (!bad && !win && apr_flag(g->id) >= 0 && (inn || apr_flag(g->id) > 0)) { int ar = apr_fill(g->id, m, tree, build); if (ar) snprintf(apr_said, sizeof apr_said, "%s", ar == 1 ? "But this game also needs a file loader (libSceAmpr.sprx), and MADHOUSE couldn't download it. Check the internet connection, then switch the mod off and on." : "But one step is missing: open the game once and close it again. MADHOUSE does the rest by itself."); } uc_said[0] = 0; if (!bad && !win && uc_fit(g, m, build, uc_said, sizeof uc_said)) bad = 1; if (!bad && !win) uc_lost(g, m, build, uc_said, sizeof uc_said); if (!bad && !win && !strcmp(g->src, "pkg")) { int o_, l_, s_; if (!reach(g->id, &o_, &l_, &s_) || o_ < 0) { char pf[P]; snprintf(pf, sizeof pf, "%s/" PROBE, build); spit(pf, "MADHOUSE looks here to see whether this console shows a game new files.\n", 72); } } int lists = !bad && (pm_update(g->id, tree, build) || ax_update(g->id, tree, build)); bl_end(&B); map_done(m); free(ms);
  if (lists) { rmtree(build); snprintf(why, wn, "This game's file lists couldn't be updated, so I left the game as it was"); return -1; }
#ifdef MH_PS4
  if (!bad && afr_on(g->id)) { rmtree(build); snprintf(why, wn, "%s", afr_err); return -1; }
#else
  if (!bad && !strcmp(g->src, "pkg")) { int n = 0; walk(build, "", 0, cnt_cb, &n); if (n > 250) { rmtree(build); snprintf(why, wn, "%d files is too many for an installed package (limit 250). A game in folder form has no limit", n); return -1; } }
#endif
  if (!win && !bad && side_fill(g->id, build)) bad = 1;
  win_said[0] = 0; if (win && !bad) win_loaders(wroot, build, win_said, sizeof win_said);
  if (bad) { rmtree(build); snprintf(why, wn, "%s", aw_[0] ? aw_ : freegb(HB) < 1 ? "Ran out of space" : "Couldn't copy the mod files"); return -1; }
  if (!isfile(own)) { snprintf(nowp, sizeof nowp, "%.1000s\n\n", bp); if (own_save(g->id, nowp, strlen(nowp))) { rmtree(build); snprintf(why, wn, "Couldn't save my notes"); return -1; } }
  if (win) { int r = win_swap(wroot, build); rmtree(build); if (r) snprintf(why, wn, "Couldn't place the mod files. Is the game open?"); return r; }
  rmtree(old); if (isdir(bp) && rename(bp, old)) { rmtree(build); snprintf(why, wn, "Couldn't swap the mod layer. Is the game open?"); return -1; }
  if (rename(build, bp)) { if (rename(old, bp)) {} snprintf(why, wn, "Couldn't swap the mod layer"); return -1; }
  rmtree(old); return 0;
}
static void lo_man(const char *tid, char *o) { snprintf(o, P, HOME "/index/%s.lo", tid); }
static int lo_commit(const char *tid, char *why, size_t wn) {
  char man[P]; lo_man(tid, man); if (!lo_list.n && !isfile(man)) return 0; mkdirs(HOME "/index"); if (scr_sync_at(ROOTFS "/data", man, &lo_list, 0)) { snprintf(why, wn, "Couldn't copy the mod's files"); return -1; } return 0;
}
static int apply(game *g, char *why, size_t wn, int *files, int *clash) {
  slist l = { 0 }; sb cv = { 0 }; sl_free(&lo_list); memset(&lo_list, 0, sizeof lo_list); int r = apply_layer(g, why, wn, files, clash, &l, &cv); if (!r && is_disc(g)) { char bd[P]; snprintf(bd, sizeof bd, HOME "/discs/out/%s", g->id); r = disc_commit(g, bd, why, wn); sl_free(&l); free(cv.s); return r; } if (!r) r = scr_commit(g->id, &l, cv.n ? cv.s : 0, why, wn); if (!r) r = lo_commit(g->id, why, wn); if (!r) port_undo(g->id, g->path); sl_free(&l); free(cv.s); return r;
}

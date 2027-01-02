/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Keeps ItsJokerZz's CoD-x current, on PS4 and PS5. GitHub says which release is the latest and what its checksum is, and only a file that
 * matches is used. CoD-x also updates itself once it runs; this does it for the installed file, so a version that can't start is replaced
 * too. The player's choices hold: auto_update 0 stops it, and a version the player put in by hand is never swapped for an older one */
#pragma once
#define CODX_URL "https://github.com/ItsJokerZz/CoD-x/releases/download/"
#define CODX_API "https://api.github.com/repos/ItsJokerZz/CoD-x/releases/latest"
#define CODX_KEPT HOME "/tools/codx.txt"      /* version, checksum and address of the latest release, as GitHub last said */
#define CODX_OLD HOME "/tools/codx-before.sprx"
#define CODX_TRY HOME "/tools/codx-try.txt"   /* version and how often a game closed early since it was put in */
#define CODX_NOT HOME "/tools/codx-not.txt"   /* a version that went back out */
typedef struct { int v; char ver[16], sha[68], url[300]; } codx_t;      /* v: 500 is 5.00 */
static int game_running(const char *tid);
static pthread_mutex_t CXL = PTHREAD_MUTEX_INITIALIZER;
static int codx_num(const char *s) { int a, b; if (*s == 'v' || *s == 'V') s++; return sscanf(s, "%d.%2d", &a, &b) == 2 && a > 0 && a < 1000 && b >= 0 ? a * 100 + b : 0; }
static int codx_in(const char *f) {                /* the version a CoD-x file says it is. 0: no such file, or it doesn't say */
  size_t n = 0; uint8_t *d = (uint8_t *)slurp(f, 64 << 20, &n); int r = 0; static const char M[] = "CoD-x release "; for (uint8_t *p = d, *e = d + n; d && !r && e - p > 40 && (p = memchr(p, 'C', (size_t)(e - p) - 40)); p++) if (!memcmp(p, M, sizeof M - 1)) r = codx_num((char *)p + sizeof M - 1); free(d); return r; }
static const char *codx_str(int v, char *o) { snprintf(o, 16, "%d.%02d", v / 100, v % 100); return o; }
static int codx_hex(const char *s) { return strlen(s) == 64 && strspn(s, "0123456789abcdef") == 64; }
static void codx_latest(codx_t *c, int ask) {
  memset(c, 0, sizeof *c); c->v = codx_num(CODX_V); strcpy(c->ver, CODX_V); strcpy(c->sha, CODX_SHA); snprintf(c->url, sizeof c->url, "%sv" CODX_V "/CoD-x.sprx", CODX_URL); struct stat s; int fresh = !stat(CODX_KEPT, &s) && time(0) - s.st_mtime < 6 * 3600 && time(0) >= s.st_mtime;
  if (ask && !fresh) { sb b = { 0 }; char err[200] = ""; if (!fetch(CODX_API, &b, 0, 0, err, sizeof err)) { sbn(&b, "", 1); J *j = jparse(b.s); int v = codx_num(js(j, "tag_name")); J *l = jg(j, "assets"); for (J *a = l ? l->c : 0; a; a = a->next) { const char *u = js(a, "browser_download_url"), *h = js(a, "digest"); if (strcmp(js(a, "name"), "CoD-x.sprx") || strncmp(u, CODX_URL, sizeof CODX_URL - 1) || strlen(u) > 280 || strpbrk(u, " \n") || strncmp(h, "sha256:", 7) || !codx_hex(h + 7) || !v) continue; char t[500]; mkdirs(HOME "/tools"); spit(CODX_KEPT, t, (size_t)snprintf(t, sizeof t, "%d %s %s\n", v, h + 7, u)); } jfree(j); } free(b.s); }
  char *t = slurp(CODX_KEPT, 600, 0), h[68], u[300]; int v; if (t && sscanf(t, "%d %67s %299s", &v, h, u) == 3 && v > c->v && codx_hex(h) && !strncmp(u, CODX_URL, sizeof CODX_URL - 1)) { c->v = v; codx_str(v, c->ver); strcpy(c->sha, h); strcpy(c->url, u); } free(t);
}
static int codx_put(const codx_t *c, const char *so, char *e, size_t en) {   /* 0 in place, 1 no connection, 2 not what it should be */
  char t[P], got[65] = ""; snprintf(t, sizeof t, "%s.part", so); mkparent(t); if (net_fetch(c->url, t, e, en)) { unlink(t); return 1; } size_t n = 0; uint8_t *d = (uint8_t *)slurp(t, 64 << 20, &n); if (d) sha256_hex(d, n, got); free(d); if (strcmp(got, c->sha)) { unlink(t); return 2; }
  int had = codx_in(so); mkdirs(HOME "/tools"); if (isfile(so) && copyfile(so, CODX_OLD)) had = 0; if (rename(t, so)) { unlink(t); return 2; } chmod(so, 0777); if (had) { char w[32]; spit(CODX_TRY, w, (size_t)snprintf(w, sizeof w, "%d 0\n", c->v)); } else unlink(CODX_TRY); return 0; }
static int codx_wanted(void) {                     /* auto_update 0 in CoD-x's own settings is a no */
  char *t = slurp(ROOTFS "/data/CoD-x/config.cfg", 1 << 16, 0), *sv; int r = 1; for (char *l = t ? strtok_r(t, "\r\n", &sv) : 0; l; l = strtok_r(0, "\r\n", &sv)) { while (*l == ' ' || *l == '\t') l++; if (!strncmp(l, "set ", 4)) l += 4; if (!strncasecmp(l, "auto_update", 11) && (l[11] == ' ' || l[11] == '\t')) { l += 12 + strspn(l + 12, " \t\""); r = *l != '0'; } } free(t); return r; }
static int codx_open(void) { DIR *d = opendir(HOME "/index"); struct dirent *e; int r = 0; while (d && (e = readdir(d))) if (strlen(e->d_name) == 14 && !strcmp(e->d_name + 9, ".codx")) { char id[16]; snprintf(id, sizeof id, "%.9s", e->d_name); r |= game_running(id) ? 2 : 1; } if (d) closedir(d); return r; }   /* 1: a game uses it, 2: one is open */
/* brings the installed file up to the latest release. 1: it did, from *was */
static int codx_update(const char *so, int ask, codx_t *c, int *was) {
  codx_latest(c, ask); *was = codx_in(so); if (!isfile(so) || (codx_open() & 2)) return 0;
  if (!*was || c->v <= *was || !codx_wanted()) return 0; char *t = slurp(CODX_NOT, 20, 0); int no = t && atoi(t) == c->v; free(t); if (no) return 0; char e[160] = ""; return !codx_put(c, so, e, sizeof e); }
static void codx_keep(void) {                      /* now and then, by itself */
  static time_t last; if (last && time(0) - last < 6 * 3600 && time(0) >= last) return; if (!(codx_open() & 1) || (codx_open() & 2)) return; last = time(0); static const char *D[] = { ROOTFS "/data/nexHEN/plugins/CoD-x.sprx", ROOTFS "/data/GoldHEN/plugins/CoD-x.sprx" };
  pthread_mutex_lock(&CXL); for (int i = 0; i < 2; i++) { codx_t c; int was; char a[16]; if (isfile(D[i]) && codx_update(D[i], 1, &c, &was)) NOTE("upd", "CoD-x is now %s, it was %s", c.ver, codx_str(was, a)); } pthread_mutex_unlock(&CXL); }
/* a game that CoD-x starts with was closed: a new version that fails twice goes back out */
static void codx_ran(const char *tid, double ran) {
  char m[P]; snprintf(m, sizeof m, HOME "/index/%s.codx", tid); if (!isfile(m)) return; pthread_mutex_lock(&CXL); char *t = slurp(CODX_TRY, 40, 0); int v = 0, k = 0; if (t && sscanf(t, "%d %d", &v, &k) == 2) { if (ran >= 60) { unlink(CODX_TRY); unlink(CODX_OLD); } else if (++k < 2) { char w[32]; spit(CODX_TRY, w, (size_t)snprintf(w, sizeof w, "%d %d\n", v, k)); } else if (isfile(CODX_OLD)) {
      static const char *D[] = { ROOTFS "/data/nexHEN/plugins/CoD-x.sprx", ROOTFS "/data/GoldHEN/plugins/CoD-x.sprx" }; for (int i = 0; i < 2; i++) if (codx_in(D[i]) == v && !copyfile(CODX_OLD, D[i])) { char a[16], w[20]; chmod(D[i], 0777); spit(CODX_NOT, w, (size_t)snprintf(w, sizeof w, "%d\n", v)); sess("bad", "The game closed early twice with CoD-x %s, so the version before it is back.", codx_str(v, a)); NOTE("upd", "CoD-x %s didn't work here, the version before it is back", codx_str(v, a)); } unlink(CODX_TRY); unlink(CODX_OLD); } } free(t); pthread_mutex_unlock(&CXL); }

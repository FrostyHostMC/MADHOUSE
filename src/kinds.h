/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Is it a game, or an app or homebrew? Only games are scanned, listed for mods and spoken of. It is read off the title itself: what it says
 * it is, whether it came out of Sony's own tools, whose number it carries, and how much there is of it, since a port of a game brings the
 * game's files and a tool doesn't. No list of names. What the player says goes first, and is kept until they change it. */
#pragma once
#define KINDS HOME "/kinds.txt"
static game HA[128]; static int NHA; static char HAS[128];   /* what isn't a game. HAS: 1 the player said so */
static int kind_said(const char *id) {             /* 1 game, 2 homebrew, 0 nothing said */
  char *t = slurp(KINDS, 1 << 16, 0); int r = 0; for (char *l = t; l && *l; l = strchr(l, '\n') ? strchr(l, '\n') + 1 : 0) if (!strncmp(l, id, 9) && l[9] == ' ') r = l[10] == 'g' ? 1 : 2; free(t); return r; }
static int kind_say(const char *id, int k) {       /* written beside and swapped in, so a power cut can't lose the others */
  char *t = slurp(KINDS, 1 << 16, 0); sb b = { 0 }; sbs(&b, ""); for (char *l = t; l && *l;) { char *e = strchr(l, '\n'); size_t n = e ? (size_t)(e - l) : strlen(l); if (n > 10 && strncmp(l, id, 9)) { sbn(&b, l, n); sbs(&b, "\n"); } l = e ? e + 1 : 0; } free(t); if (k) sbf(&b, "%s %s\n", id, k == 1 ? "game" : "homebrew");
  int bad = spit(KINDS ".new", b.s ? b.s : "", b.n) || rename(KINDS ".new", KINDS); free(b.s); return bad; }
#ifdef MOCK
#define KSMALL (isfile(HOME "/test-kinds") ? 20000LL : 0)
#else
#define KSMALL (300LL << 20)
#endif
typedef struct { long long z, most; int n; } ksum;
static int ksum_cb(const char *full, const char *rel, off_t size, void *u) { (void)full; (void)rel; ksum *k = u; k->z += size; return ++k->n > 4000 || k->z > k->most; }
/* how much there is of it, counted only as far as it matters. -1: can't tell */
static long long kind_size(const game *g, long long most) { ksum k = { 0, most, 0 }; struct stat s; char p[P]; const char *d = *g->tree && isdir(g->tree) ? g->tree : g->path; if (!*d || stat(d, &s)) return -1; if (!S_ISDIR(s.st_mode)) return (long long)s.st_size; if (!strcmp(g->src, "pkg") && snprintf(p, sizeof p, "%s/app.pkg", d) < (int)sizeof p && !stat(p, &s)) return (long long)s.st_size; walk(d, "", 0, ksum_cb, &k); return k.n > 4000 ? most + 1 : k.z; }
static int kind_auto(const game *g) {              /* 1: an app or homebrew */
  if (!strcmp(g->src, "disc")) return 0; char d[6][P]; int n = 0; if (*g->tree) snprintf(d[n++], P, "%.1000s/sce_sys", g->tree); if (*g->path) snprintf(d[n++], P, "%.1000s/sce_sys", g->path); snprintf(d[n++], P, ROOTFS "/user/appmeta/%s", g->id); snprintf(d[n++], P, ROOTFS "/user/appmeta/external/%s", g->id); snprintf(d[n++], P, ROOTFS "/system_data/priv/appmeta/%s", g->id);
  char p[P]; J *j = 0; int shop = 0, mine = 0; for (int i = 0; i < n; i++) { static const char *T[] = { "trophy2", "trophy", "uds", 0 }; for (int k = 0; T[k]; k++) { snprintf(p, sizeof p, "%.1010s/%s", d[i], T[k]); shop |= isdir(p); } if (!j) { snprintf(p, sizeof p, "%.1010s/param.json", d[i]); char *b = slurp(p, 1 << 20, 0); if (b) j = jparse(b); free(b); } }
  if (!g->ps5) { jfree(j); return g->app; }        /* PS4: its info file says what it is */
  if (j && jnum(j, "applicationCategoryType") >= 65536) { jfree(j); return 1; }
  const char *c = js(j, "contentId"); if (jg(j, "pubtools")) shop = 1; if (!strncmp(g->id + 4, "99", 2)) mine = 1; if (strlen(c) > 6 && (!strncmp(c, "IV", 2) || !strncmp(c, "HB", 2) || !strncmp(c + 2, "9999", 4) || !strncmp(c + 2, "0000", 4))) mine = 1; if (!mine && (shop || !j)) { jfree(j); return 0; } jfree(j);
  long long z = kind_size(g, KSMALL); return z < 0 ? mine : z < KSMALL; }
static int kind_mods(const char *id) { char p[P]; snprintf(p, sizeof p, HOME "/mods/%s", id); DIR *d = opendir(p); struct dirent *e; int r = 0; while (d && !r && (e = readdir(d))) { if (e->d_name[0] == '.') continue; char q[P]; r = snprintf(q, sizeof q, "%s/%s/files", p, e->d_name) < (int)sizeof q && isdir(q); } if (d) closedir(d); return r; }
/* takes what isn't a game out of the list, and keeps it in its own */
static int kinds_split(game *a, int n) { static game h[128]; static char hs[128]; int m = 0, o = 0; for (int i = 0; i < n; i++) { int s = kind_said(a[i].id), app = s ? s == 2 : !kind_mods(a[i].id) && kind_auto(&a[i]); if (app && m < 128) { h[m] = a[i]; hs[m++] = (char)(s != 0); } else { if (o != i) a[o] = a[i]; o++; } } pthread_mutex_lock(&GL); memcpy(HA, h, sizeof h); memcpy(HAS, hs, sizeof hs); NHA = m; pthread_mutex_unlock(&GL); return o; }
static int is_app(const char *id) { int r = 0; pthread_mutex_lock(&GL); for (int i = 0; i < NHA; i++) r |= !strcmp(HA[i].id, id); pthread_mutex_unlock(&GL); return r; }

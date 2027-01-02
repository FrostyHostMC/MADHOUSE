/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* PS2 games as disc images, played with an emulator (PS5SX2, a port of PCSX2, keeps its things in /data/PCSX2). The player's own .iso is
 * never touched: with mods on, a second image with them in it stands beside it, and goes again when they're off. Cheats and patches
 * (.pnach) and texture packs go where the emulator looks for them. */
#pragma once
#define EMU ROOTFS "/data/PCSX2"
#define EMUID "PPSA99203"
#define DMARK " (MADHOUSE)"
static int is_disc(const game *g) { return !strcmp(g->src, "disc"); }
static void disc_serial(const char *id, char *o) { snprintf(o, 16, "%.4s-%.5s", id, id + 4); }
/* the disc's number, from SYSTEM.CNF: "BOOT2 = cdrom0:\SLUS_206.72;1". Only the top folder is read */
static int disc_id(const char *f, char *id) {
  int fd = open(f, O_RDONLY), ok = 0; uint8_t v[2048]; if (fd < 0) return 0; if (pread(fd, v, 2048, 32768) == 2048 && v[0] == 1 && !memcmp(v + 1, "CD001", 5)) { uint32_t at = rd32(v + 158), z = rd32(v + 166); uint8_t *d = z && z <= 1 << 20 ? malloc(z) : 0;
      if (d && pread(fd, d, z, (off_t)at * 2048) == (ssize_t)z) for (uint32_t p = 0; p + 33 < z && !ok;) { uint32_t l = d[p]; if (!l) { p = (p / 2048 + 1) * 2048; continue; } if (p + l > z) break; if (d[p + 32] >= 10 && !strncasecmp((char *)d + p + 33, "SYSTEM.CNF", 10)) { char t[1025]; uint32_t n = rd32(d + p + 10); if (n > 1024) n = 1024; ssize_t k = pread(fd, t, n, (off_t)rd32(d + p + 2) * 2048); t[k > 0 ? k : 0] = 0; char *b = strcasestr(t, "BOOT"), *e = b ? strchr(b, '=') : 0; if (e) { char *s = e; e[1 + strcspn(e + 1, "\r\n;")] = 0; for (char *q = e; *q; q++) if (*q == '\\' || *q == ':' || *q == '/') s = q; int c = 0; for (s++; *s && c < 9; s++) if (isalnum((uint8_t)*s)) id[c++] = (char)toupper((uint8_t)*s); id[c] = 0; ok = okid(id); } break; } p += l; }
      free(d); } close(fd); return ok;
}
static void disc_add(game *a, int *n, const char *dir, char *known, sb *now, int deep) {
  DIR *d = opendir(dir); struct dirent *e; while (d && (e = readdir(d))) { char f[P], id[16] = ""; struct stat s; if (e->d_name[0] == '.' || snprintf(f, sizeof f, "%s/%s", dir, e->d_name) >= (int)sizeof f || stat(f, &s)) continue; if (S_ISDIR(s.st_mode)) { if (deep) disc_add(a, n, f, known, now, 0); continue; } if (strcasecmp(ext(f), ".iso") || strstr(f, DMARK) || s.st_size < 1 << 20 || strpbrk(f, "\t\n")) continue;
    char key[P + 60]; snprintf(key, sizeof key, "\n%lld\t%lld\t%s\t", (long long)s.st_size, (long long)s.st_mtime, f); char *k = known ? strstr(known, key) : 0; if (k) { snprintf(id, sizeof id, "%.9s", k + strlen(key)); if (!okid(id)) *id = 0; } else disc_id(f, id); sbf(now, "%s%s", key, *id ? id : "-"); if (!*id) continue;
    int have = 0; for (int i = 0; i < *n && !have; i++) have = !strcmp(a[i].id, id); if (have || *n >= MAXG) continue; game *g = &a[*n]; memset(g, 0, sizeof *g); ++*n; strcpy(g->id, id); snprintf(g->name, sizeof g->name, "%.*s", (int)(strlen(e->d_name) - 4), e->d_name); char *c = strpbrk(g->name, "(["); if (c && c > g->name + 2) { *c = 0; for (size_t z = strlen(g->name); z && (g->name[z - 1] == ' ' || g->name[z - 1] == '_'); ) g->name[--z] = 0; } for (c = g->name; *c; c++) if (*c == '_') *c = ' '; snprintf(g->path, P, "%s", f); strcpy(g->src, "disc"); }
  if (d) closedir(d);
}
static void disc_scan(game *a, int *n) {
  if (!isdir(EMU)) return; char *k = slurp(HOME "/index/discs.txt", 1 << 20, 0); sb now = { 0 }; sbs(&now, "\n"); disc_add(a, n, EMU "/games", k, &now, 1); static const char *const W[] = { "PCSX2/games", "PS5SX2/games", "PS5SX2", "PS2" }; for (int i = 0; i < 10; i++) for (int q = 0; q < 4; q++) { char d[P]; snprintf(d, sizeof d, i < 2 ? ROOTFS "/mnt/ext%d/%s" : ROOTFS "/mnt/usb%d/%s", i < 2 ? i : i - 2, W[q]); disc_add(a, n, d, k, &now, 0); } mkdirs(HOME "/index"); spit(HOME "/index/discs.txt", now.s, now.n); free(now.s); free(k);
}
static void disc_dir(const game *g, char *o) {   /* a folder that only shows this one image, as the game's "files" */
  snprintf(o, P, HOME "/discs/%s", g->id); char l[P], w[P]; snprintf(l, sizeof l, "%.900s/%.300s", o, base(g->path)); ssize_t k = readlink(l, w, sizeof w - 1); w[k > 0 ? k : 0] = 0; if (!strcmp(w, g->path)) return; rmtree(o); mkdirs(o); if (symlink(g->path, l)) {}
}
static int disc_learn(game *g) {
  struct stat s; char root[P]; if (stat(g->path, &s)) return -1; disc_dir(g, root); job(-1, "Looking inside %s", g->name); gmap *m = map_new(); ent *e = map_add(m, base(g->path), s.st_size); sig16(g->path, s.st_size, e->sig); strcpy(m->engine, "PS2 disc"); arcs_index(m, root, g->id); int rc = m->n > 1 ? map_save(m, g->id) : -1; if (!rc) { idx_head(g); putgame(g); } map_free(m); return rc;
}
/* where a mod's files go when the game is a disc */
static int disc_tex(const char *b) { int i = 0; while (isxdigit((uint8_t)b[i])) i++; return i >= 15 && b[i] == '-'; }
static void disc_plan(const game *g, gmap *m, plan *p) {
  char se[16]; disc_serial(g->id, se); for (int i = 0; i < p->n; i++) { item *it = &p->v[i]; char d[P] = "", l[P]; snprintf(l, sizeof l, "%s", it->src); lower(l); const char *x = ext(l), *r = strstr(l, "replacements/");
    if (is_disc(g)) { if (!strcmp(x, ".pnach")) { snprintf(d, sizeof d, "PCSX2/%s/%.300s", strstr(l, "patches/") ? "patches" : "cheats", base(it->src)); it->why = "A patch or cheat for the emulator. Switch it on in the game's settings there"; } else if (in(x, ".png|.dds") && (r || disc_tex(base(l)))) { snprintf(d, sizeof d, "PCSX2/textures/%s/replacements/%.900s", se, r ? it->src + (r - l) + 13 : base(it->src)); it->why = "A texture for the emulator. Switch on Texture replacements there"; } }
    if (*d) { free(it->dst); it->dst = strdup(d); it->st = OK; it->conv = 0; it->scr = 0; continue; }
    if (!it->dst || it->st == SKIP) continue; snprintf(l, sizeof l, "%s", it->dst); lower(l); char *h = strstr(l, ".iso/"); if (h && map_exact(m, l) < 0) { it->st = NO; it->why = "This file isn't on the game's disc, and a disc only takes files it already has"; } else if (!h && is_disc(g)) { it->st = SKIP; it->why = "Nothing on the disc has this name"; } else if (h) { it->st = TRY; it->why = "Replaces a file on the game's disc"; it->conv = 0; } }
}
/* ---- put what was built where the emulator finds it, and take away what was there from last time ---- */
typedef struct { const game *g; sb *man; int bad, kept; } dcx;
static int disc_cb(const char *full, const char *rel, off_t size, void *u) {
  dcx *c = u; char to[P]; (void)size; if (!strncmp(rel, "PCSX2/", 6)) snprintf(to, sizeof to, ROOTFS "/data/%.900s", rel); else if (!strcasecmp(ext(rel), ".iso")) snprintf(to, sizeof to, EMU "/games/%.*s" DMARK ".iso", (int)(strlen(base(rel)) - 4), base(rel)); else return 0;
  if (isfile(to)) { c->kept++; return 0; } if (mkparent(to) || (rename(full, to) && copyfile(full, to))) { c->bad = 1; return 1; } chmod(to, 0666); sbf(c->man, "%s\n", to); return 0;
}
static int disc_commit(const game *g, const char *built, char *why, size_t wn) {
  char man[P]; snprintf(man, sizeof man, HOME "/index/%s.disc", g->id); char *t = slurp(man, 16 << 20, 0), *sv; for (char *l = t ? strtok_r(t, "\n", &sv) : 0; l; l = strtok_r(0, "\n", &sv)) { if (strncmp(l, EMU "/", sizeof EMU)) continue; unlink(l); for (char *q; (q = strrchr(l, '/')) && strstr(l, "/textures/") && !strstr(q, "/textures"); ) { *q = 0; if (rmdir(l)) break; } } free(t); unlink(man);
  if (!isdir(built)) return 0; sb m = { 0 }; dcx c = { g, &m, 0, 0 }; walk(built, "", 0, disc_cb, &c); if (m.n) spit(man, m.s, m.n); free(m.s); rmtree(built); mkdirs(built); if (c.bad) { snprintf(why, wn, "The modded disc couldn't be put in the emulator's folder. Is there enough space?"); return -1; } return 0;
}

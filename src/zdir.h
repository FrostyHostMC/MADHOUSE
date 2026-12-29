/* MADHOUSE - packs made of a ZDIR.BIN list and numbered ZZDATA files. Entries have no names, only a checksum of their path,
 * so a mod's file is found by its own path. Layout learned from Ekey's NFS.BIN.Tool. StoneByte 2026, GPL-3.0-or-later */
#pragma once
static uint32_t zd_id(const char *s) { uint32_t h = 0xffffffffu; for (; *s; s++) h = h * 33 + (uint8_t)(*s == '/' ? '\\' : toupper((uint8_t)*s)); return h; }
static uint32_t zd_sum(const uint8_t *d, size_t n) {
  static uint32_t T[256]; if (!T[1]) for (int i = 255; i >= 0; i--) { uint32_t c = (uint32_t)i << 24; for (int k = 0; k < 8; k++) c = c & 0x80000000u ? c << 1 ^ 0x04C11DB7u : c << 1; T[i] = c; }
  uint32_t h = 0xffffffffu, z = n; for (size_t i = 0; i < n; i++) h = T[(d[i] ^ h >> 24) & 255] ^ h << 8; do { h = T[(z ^ h >> 24) & 255] ^ h << 8; z >>= 8; } while (z); return ~h;
}
static int zd_data(const char *zdir, int k, char *o) {    /* the k-th data file beside it, whatever its upper and lower case */
  char w[32], dir[P]; snprintf(w, sizeof w, "zzdata%d.bin", k); snprintf(dir, sizeof dir, "%s", zdir); char *z = strrchr(dir, '/'); if (!z) return -1; *z = 0; DIR *d = opendir(dir); struct dirent *e; int r = -1; while (d && r && (e = readdir(d))) if (!strcasecmp(e->d_name, w) && snprintf(o, P, "%s/%s", dir, e->d_name) < P) r = 0; if (d) closedir(d); return r;
}
static int zdir_open(arc *a, const char *path, char *err, size_t en) {
  size_t n = a->len / 24; if (!path || a->len % 24 || !n || n > 400000 || !(a->toc = malloc(a->len + 1)) || rdat(a->fd, a->toc, a->len, 0)) return -1; int top = -1;
  for (size_t i = 0; i < n; i++) { int k = rd32(a->toc + 24 * i + 4); if (k < 0 || k > 31 || (i && rd32(a->toc + 24 * i) < rd32(a->toc + 24 * i - 24))) return -1; if (k > top) top = k; }
  for (int k = 0; k <= top; k++) { char f[P]; int fd = zd_data(path, k, f) ? -1 : open(f, O_RDONLY); a->zfd[k] = fd; a->zn = k + 1; if (fd < 0) { snprintf(err, en, "ZZDATA%d.BIN is missing", k); return -1; } a->zl[k] = lseek(fd, 0, SEEK_END); } a->fdat = dup(a->zfd[0]);
  for (size_t i = 0; i < n; i++) { const uint8_t *q = a->toc + 24 * i; char nm[16]; snprintf(nm, sizeof nm, "#%08x", rd32(q)); aent *e = a_add(a, nm); if (!e) return -1; e->a = rd32(q + 4); e->b = rd32(q + 12); e->off = (uint64_t)rd32(q + 8) << 11; e->st = e->sz = rd32(q + 16); if (e->off + e->st > a->zl[e->a]) return -1; }
  return 0;
}
/* what changed goes to the end of a copy of the last data file, so nothing else moves */
typedef struct { uint32_t h; uint8_t r[24]; } zrec; static int cmpzr(const void *x, const void *y) { uint32_t a = ((zrec *)x)->h, b = ((zrec *)y)->h; return a < b ? -1 : a > b; }
static int zdir_put(arc *a, achg *c, int nc, anew *nw, const int *who, awr *w, const char *out, char *err, size_t en) {
  int last = a->zn - 1; uint64_t more = 0; for (int i = 0; i < nc; i++) more += nw[i].n + 2048;
  char d[P]; snprintf(d, sizeof d, "%.1000s", out); char *z = strrchr(d, '/'); if (!z) return -1; *z = 0; if (freegb(d) * 1e9 < (double)(a->zl[last] + more) + 5e8) { snprintf(err, en, "Not enough free space: it needs %.1f GB", (a->zl[last] + more) / 1e9 + .5); return -1; } *z = '/'; { char src[P]; if (zd_data(a->path, last, src)) return -1; snprintf(z + 1, sizeof d - (z + 1 - d), "%s", base(src)); }
  unlink(d); awr q = { open(d, O_WRONLY | O_CREAT | O_TRUNC, 0777), 0, 0 }; if (q.fd < 0) return -1; acopy(&q, a->zfd[last], 0, a->zl[last]); apad(&q, (q.at + 2047) & ~2047ull);
  int n = 0; zrec *v = malloc((a->n + nc) * sizeof *v); uint32_t tot = 0; int known = 0; for (int i = 0; i < a->n && !known; i++) if ((int)a->e[i].a == last) { tot = a->e[i].b - (uint32_t)(a->e[i].off >> 11); known = 1; }
  for (int i = 0; i < a->n; i++) { memcpy(v[n].r, a->toc + 24 * (size_t)i, 24); v[n].h = rd32(v[n].r); int k = who[i]; if (k >= 0) { wr32(v[n].r + 4, last); wr32(v[n].r + 8, q.at >> 11); wr32(v[n].r + 12, tot + (q.at >> 11)); wr32(v[n].r + 16, nw[k].n); wr32(v[n].r + 20, zd_sum(nw[k].b, nw[k].n)); aw(&q, nw[k].b, nw[k].n); apad(&q, (q.at + 2047) & ~2047ull); } n++; }
  for (int i = 0; i < nc; i++) if (c[i].hit < 0) { v[n].h = c[i].name[0] == '#' ? (uint32_t)strtoul(c[i].name + 1, 0, 16) : zd_id(c[i].name); wr32(v[n].r, v[n].h); wr32(v[n].r + 4, last); wr32(v[n].r + 8, q.at >> 11); wr32(v[n].r + 12, tot + (q.at >> 11)); wr32(v[n].r + 16, nw[i].n); wr32(v[n].r + 20, zd_sum(nw[i].b, nw[i].n)); aw(&q, nw[i].b, nw[i].n); apad(&q, (q.at + 2047) & ~2047ull); n++; }
  qsort(v, n, sizeof *v, cmpzr); for (int i = 0; i < n; i++) aw(w, v[i].r, 24); free(v); int bad = q.bad; if (close(q.fd)) bad = 1; if (bad) unlink(d); return bad || w->bad ? -1 : 0;
}
/* A PC model or texture pack in a console game: same kind of file, other layout. 1 when it would only crash the game */
static int zd_pc(const uint8_t *d, size_t n) {
  if (n < 64) return 0; uint32_t t = rd32(d); size_t w = n < 4096 ? n : 4096;
  if (t == 0x80134000) { for (size_t i = 0; i + 8 < w; i++) if (!strncasecmp((const char *)d + i, "\\XBOX\\", 6)) return 0; for (size_t i = 0; i + 14 < w; i++) if (!strncasecmp((const char *)d + i, "\\PC\\", 4) || !memcmp(d + i, "NFS-CarToolkit", 14)) return 1; return 0; }
  if (t == 0xB3300000) { uint32_t cnt = 0; for (size_t p = 8, e = n; p + 8 <= e;) { uint32_t id = rd32(d + p), z = rd32(d + p + 4); if (id == 0xB3310000) { p += 8; continue; } if (id == 0x33310002) cnt = z / 8; if (id == 0x33310005) return cnt ? z / cnt == 32 : z % 60 != 0; p += 8 + (size_t)z; } return cnt != 0; } return 0;
}

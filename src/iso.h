/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Disc images (.iso, ISO 9660), as PS2, PSP and PS3 games come in: on their own for an emulator, or inside a package made from a disc.
 * A game can ask for a file by its place on the disc, so everything stays where it is. A changed file goes into its old place when it
 * fits there. A bigger one goes behind everything else, and the folder entry is pointed there. */
#pragma once
static uint32_t iso_u(const uint8_t *p) { return rd32(p); }
static int iso_dir(arc *a, uint32_t lba, uint32_t size, const char *pre, int depth) {
  if (depth > 12 || size > (16u << 20) || (uint64_t)lba * 2048 + size > a->len) return depth ? 0 : -1; uint8_t *d = malloc(size + 1); if (!d || rdat(a->fd, d, size, a->base + lba * 2048ull)) { free(d); return -1; }
  for (uint32_t p = 0; p + 33 < size && a->n < 400000;) { uint32_t l = d[p]; if (!l) { p = (p / 2048 + 1) * 2048; continue; } uint32_t nl = d[p + 32]; if (l < 34 || p + l > size || 33 + nl > l) break; const uint8_t *r = d + p; uint32_t at = iso_u(r + 2), sz = iso_u(r + 10); if (nl == 1 && r[33] < 2) { p += l; continue; }
    char n[P]; int k = snprintf(n, sizeof n, "%s%s%.*s", pre, *pre ? "/" : "", (int)nl, (const char *)r + 33); if (k >= (int)sizeof n) { p += l; continue; } char *v = strrchr(n, ';'); if (v) *v = 0; size_t z = strlen(n); if (z && n[z - 1] == '.') n[z - 1] = 0;
    if (r[25] & 2) { if (at != lba) iso_dir(a, at, sz, n, depth + 1); } else if ((uint64_t)at * 2048 + sz <= a->len) { aent *e = a_add(a, n); if (!e) { free(d); return -1; } e->off = at * 2048ull; e->st = e->sz = sz; uint64_t rec = lba * 2048ull + p; e->a = (uint32_t)(rec / 2); e->b = (uint32_t)(rec & 1); } p += l; }
  free(d); return 0;
}
static int iso_open(arc *a, char *err, size_t en) {
  uint8_t v[2048]; if (a->len < 40960 || rdat(a->fd, v, 2048, a->base + 32768) || v[0] != 1 || memcmp(v + 1, "CD001", 5) || (v[128] | v[129] << 8) != 2048) { snprintf(err, en, "Not a disc image MADHOUSE can read (only plain .iso)"); return -1; } return iso_dir(a, iso_u(v + 158), iso_u(v + 166), "", 0);
}
static void iso_both(uint8_t *p, uint32_t v) { wr32(p, v); p[4] = v >> 24; p[5] = v >> 16; p[6] = v >> 8; p[7] = v; }
static int iso_put(arc *a, achg *c, int nc, anew *nw, const int *who, awr *w, char *err, size_t en) {
  for (int i = 0; i < nc; i++) if (c[i].hit < 0) { snprintf(err, en, "%.100s isn't on this disc, and a disc only takes files it already has", c[i].name); return -1; }
  /* some discs list everything twice, the second time with long names */
  arc j; memset(&j, 0, sizeof j); j.fd = a->fd; j.base = a->base; j.len = a->len; for (int k = 17; k < 32; k++) { uint8_t v[2048]; if (rdat(a->fd, v, 2048, a->base + k * 2048ull) || memcmp(v + 1, "CD001", 5) || v[0] == 255) break; if (v[0] == 2) iso_dir(&j, iso_u(v + 158), iso_u(v + 166), "", 0); }
  acopy(w, a->fd, a->base, a->len); apad(w, (w->at + 2047) / 2048 * 2048); static const uint8_t z[2048]; if (w->bad) goto bad;
  for (int i = 0; i < a->n; i++) { if (who[i] < 0) continue; const aent *e = &a->e[i]; const anew *q = &nw[who[i]]; uint64_t rec = e->a * 2ull + e->b, room = (e->st + 2047) / 2048 * 2048; uint8_t r[8]; if (!q->b) { snprintf(err, en, "%.100s can't be put on a disc", e->n); goto bad; }
    if (q->n <= room) { if (pwrite(w->fd, q->b, q->n, (off_t)e->off) != (ssize_t)q->n) goto bad; for (uint64_t at = q->n; at < room;) { size_t k = room - at > 2048 ? 2048 : room - at; if (pwrite(w->fd, z, k, (off_t)(e->off + at)) != (ssize_t)k) goto bad; at += k; } }
    else { uint32_t lba = (uint32_t)(w->at / 2048); aw(w, q->b, q->n); apad(w, (w->at + 2047) / 2048 * 2048); if (w->bad) goto bad; iso_both(r, lba); if (pwrite(w->fd, r, 8, (off_t)rec + 2) != 8) goto bad; for (int k = 0; k < j.n; k++) if (j.e[k].off == e->off && j.e[k].st == e->st && pwrite(w->fd, r, 8, (off_t)(j.e[k].a * 2ull + j.e[k].b) + 2) != 8) goto bad; }
    iso_both(r, (uint32_t)q->n); if (pwrite(w->fd, r, 8, (off_t)rec + 10) != 8) goto bad; for (int k = 0; k < j.n; k++) if (j.e[k].off == e->off && j.e[k].st == e->st && pwrite(w->fd, r, 8, (off_t)(j.e[k].a * 2ull + j.e[k].b) + 10) != 8) goto bad; }
  { uint8_t r[8]; iso_both(r, (uint32_t)(w->at / 2048)); int ok = pwrite(w->fd, r, 8, 32768 + 80) == 8 && !w->bad; for (int k = 0; k < j.n; k++) free(j.e[k].n); free(j.e); return ok ? 0 : -1; }
bad: for (int k = 0; k < j.n; k++) free(j.e[k].n); free(j.e); return -1;
}

/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* RAGE IMG, version 3: a flat list of names, everything in blocks of 2 KB. The list is plain, or locked with AES that is run
 * sixteen times; the key is looked up in the game's own program. Included by arc.h. */
#pragma once
#define IMG3 0xA94E2A52u
static int im_name(const char *n) { return !strcasecmp(ext(n), ".img"); }
static int im_ok(const uint8_t *key, const uint8_t *b) { uint8_t t[16]; memcpy(t, b, 16); aeskey k; aes_key(&k, key); for (int i = 0; i < 16; i++) aes_dec(&k, t); return rd32(t) == IMG3 && rd32(t + 4) == 3; }
#ifdef __x86_64__
__attribute__((target("aes,sse4.1"))) static size_t im_scan_ni(const uint8_t *m, size_t n, const uint8_t *blk) {
  __m128i c = _mm_loadu_si128((const void *)blk);
  for (size_t o = 0; o + 32 <= n; o += 4) { uint64_t w[4]; memcpy(w, m + o, 32); if (!w[0] || !w[1] || !w[2] || !w[3]) continue; __m128i a = _mm_loadu_si128((const void *)(m + o)), b = _mm_loadu_si128((const void *)(m + o + 16)), r[15]; r[0] = a; r[1] = b; int i = 2;
    E1(1) E2 E1(2) E2 E1(4) E2 E1(8) E2 E1(16) E2 E1(32) E2 E1(64)
    for (int k = 13; k; k--) r[k] = _mm_aesimc_si128(r[k]); __m128i x = c; for (int q = 0; q < 16; q++) { x = _mm_xor_si128(x, r[14]); for (int k = 13; k; k--) x = _mm_aesdec_si128(x, r[k]); x = _mm_aesdeclast_si128(x, r[0]); }
    if ((uint32_t)_mm_extract_epi32(x, 0) == IMG3 && _mm_extract_epi32(x, 1) == 3) return o; }
  return (size_t)-1;
}
#endif
static int im_key(akeys *ks, const uint8_t *blk, uint8_t out[32]) {
  if (!ks) return -1; for (int i = 0; i < ks->nk; i++) if (im_ok(ks->k[i], blk)) { memcpy(out, ks->k[i], 32); return 0; }
  if (!ks->eboot[0] || ks->tried > 3 || ks->nk > 3) return -1; ks->tried++; size_t n; uint8_t *m = (uint8_t *)slurp(ks->eboot, 200u << 20, &n); size_t h = (size_t)-1; if (!m) return -1;
#ifdef __x86_64__
  if (CPU_AES) h = im_scan_ni(m, n, blk); else
#endif
  for (size_t o = 0; o + 32 <= n; o += 4) if (rd64(m + o) && rd64(m + o + 8) && rd64(m + o + 16) && rd64(m + o + 24) && im_ok(m + o, blk)) { h = o; break; }
  if (h != (size_t)-1) { memcpy(ks->k[ks->nk++], m + h, 32); memcpy(out, m + h, 32); } free(m); return h == (size_t)-1 ? -1 : 0;
}
static void im_crypt(const uint8_t *key, uint8_t *d, size_t n, int enc) { for (int i = 0; i < 16; i++) aes_run(key, d, n & ~(size_t)15, enc); }
static int img_open(arc *a, char *err, size_t en) {
  uint8_t h[20]; if (a->len < 32 || rdat(a->fd, h, 20, a->base)) return -1; if (rd32(h) != IMG3) { if ((h[16] | h[17] << 8) != 16 || im_key(a->ks, h, a->key)) { snprintf(err, en, "Not a kind of .img MADHOUSE knows"); return -1; } a->enc = 1; im_crypt(a->key, h, 16, 0); }
  uint32_t n = rd32(h + 8), tn = rd32(h + 12); if (rd32(h) != IMG3 || rd32(h + 4) != 3 || (h[16] | h[17] << 8) != 16 || tn > (64u << 20) || 20ull + tn > a->len || n > tn / 17) return -1; a->h[0] = h[18] | h[19] << 8;
  if (!(a->toc = malloc(tn + 1)) || rdat(a->fd, a->toc, tn, a->base + 20)) return -1; a->tocn = tn; if (a->enc) im_crypt(a->key, a->toc, tn, 0); a->toc[tn] = 0;
  size_t p = n * 16ull; for (uint32_t i = 0; i < n; i++) { const uint8_t *t = a->toc + 16 * i; if (p >= tn || !a->toc[p]) return -1; aent *e = a_add(a, (char *)a->toc + p); if (!e) return -1; p += strlen((char *)a->toc + p) + 1; e->a = rd32(t); e->b = rd32(t + 4); uint32_t bl = t[12] | t[13] << 8, fl = t[14] | t[15] << 8; e->off = rd32(t + 8) * 2048ull; e->st = bl * 2048ull; if ((fl & 2047) > e->st) return -1; e->st -= fl & 2047; e->sz = e->st; if (e->off + e->st > a->len) return -1; }
  return 0;
}
static int img_put(arc *a, achg *c, int nc, anew *nw, const int *who, awr *w, char *err, size_t en) {
  int n = 0, rc = -1; int *old = malloc((a->n + nc + 1) * sizeof(int)), *ch = malloc((a->n + nc + 1) * sizeof(int)); sb nm = { 0 }; if (!old || !ch) goto end;
  for (int i = 0; i < a->n; i++) { old[n] = i; ch[n++] = who[i]; sbn(&nm, a->e[i].n, strlen(a->e[i].n) + 1); } for (int i = 0; i < nc; i++) if (c[i].hit < 0) { if (strchr(c[i].name, '/')) { snprintf(err, en, "This kind of archive has no folders inside"); goto end; } old[n] = -1; ch[n++] = i; char l[256]; snprintf(l, sizeof l, "%.255s", c[i].name); lower(l); sbn(&nm, l, strlen(l) + 1); }
  size_t tn = n * 16ull + nm.n; uint8_t *t = calloc(1, tn + 16); if (!t) goto end; memcpy(t + n * 16ull, nm.s, nm.n); apad(w, (20 + tn + 2047) / 2048 * 2048);
  for (int i = 0; i < n && !w->bad; i++) { uint8_t *r = t + 16 * i; const anew *q = ch[i] >= 0 ? &nw[ch[i]] : 0; uint64_t st = q ? q->n : a->e[old[i]].st, bl = (st + 2047) / 2048; if (!bl) bl = 1; uint32_t f = q ? (uint32_t)st : a->e[old[i]].a, ty = q ? 0 : a->e[old[i]].b, res = 0; if (q && st > 12 && !memcmp(q->b, "RSC\5", 4)) { ty = rd32(q->b + 4); f = rd32(q->b + 8); } res = f & 0xC0000000u ? 0x2000 : 0;
    if (bl > 65535) { snprintf(err, en, "%.100s is too big for this archive", q ? c[ch[i]].name : a->e[old[i]].n); free(t); goto end; } uint32_t pf = (uint32_t)(bl * 2048 - st) | res; if (st == 0) pf = 2048 - 1; wr32(r, f); wr32(r + 4, ty); wr32(r + 8, w->at / 2048); r[12] = bl; r[13] = bl >> 8; r[14] = pf; r[15] = pf >> 8;
    if (q) aw(w, q->b, st); else acopy(w, a->fd, a->base + a->e[old[i]].off, st); apad(w, (uint64_t)(rd32(r + 8) + bl) * 2048); }
  { uint8_t h[20]; wr32(h, IMG3); wr32(h + 4, 3); wr32(h + 8, n); wr32(h + 12, tn); h[16] = 16; h[17] = 0; h[18] = a->h[0]; h[19] = a->h[0] >> 8; if (a->enc) { im_crypt(a->key, h, 16, 1); im_crypt(a->key, t, tn, 1); } if (!w->bad && pwrite(w->fd, h, 20, 0) == 20 && pwrite(w->fd, t, tn, 20) == (ssize_t)tn) rc = 0; } free(t);
end: free(old); free(ch); free(nm.s); return rc;
}

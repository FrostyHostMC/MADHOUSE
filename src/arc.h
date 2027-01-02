/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Game archives: list what is inside, read a file, and write a copy with files changed or added. Recognised by what is
 * in them, never by which game they belong to. Every other file in the copy keeps its exact stored bytes.
 * RAGE RPF7 and RPF3, Bethesda BSA and BA2, Dunia FAT/DAT, PSARC, ZIP, id PACK and RAGE IMG. An archive inside an archive works like a folder. */
#pragma once
#include <zlib.h>
#include <lzma.h>
#ifdef __x86_64__
#include <immintrin.h>
#endif
enum { A_NONE, A_RPF, A_BSA, A_BA2, A_FAT, A_PSARC, A_ZIP, A_PACK, A_ZDIR, A_IMG, A_RPF3, A_ISO };
typedef struct { char *n; uint64_t off, st, sz; uint32_t a, b; int ix; uint8_t cmp, enc, res; } aent;     /* st: bytes on disk, sz: real size */
typedef struct { char eboot[P]; uint8_t k[4][32]; int nk; uint8_t tab[3232]; int ht, tried; } akeys;       /* found in the game's own program */
typedef struct { int kind, fd, fdat, own, n, cap, bad; uint64_t base, len; char name[256]; aent *e; uint8_t key[32]; int enc, keyed; uint32_t h[12]; uint8_t *toc; size_t tocn; akeys *ks; char path[P]; int zfd[32], zn; uint64_t zl[32]; } arc;
static int a_fd(const arc *a, int i) { return a->kind == A_ZDIR ? a->zfd[a->e[i].a] : a->fdat >= 0 ? a->fdat : a->fd; }
typedef struct { const char *name, *file; const uint8_t *mem; size_t n; int hit; } achg;                        /* new contents: a file, or memory */
#define A_MAX (512u << 20)

static uint32_t rd32(const uint8_t *b) { return (uint32_t)b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24; }
static uint64_t rd64(const uint8_t *b) { return rd32(b) | (uint64_t)rd32(b + 4) << 32; }
static uint64_t rdbe(const uint8_t *b, int n) { uint64_t v = 0; while (n--) v = v << 8 | *b++; return v; }
static void wr32(uint8_t *b, uint32_t v) { for (int i = 0; i < 4; i++) b[i] = v >> 8 * i; }
static void wr64(uint8_t *b, uint64_t v) { for (int i = 0; i < 8; i++) b[i] = v >> 8 * i; }
static void wrbe(uint8_t *b, uint64_t v, int n) { while (n--) { b[n] = v; v >>= 8; } }
static int rdat(int fd, void *b, size_t n, uint64_t off) { uint8_t *p = b; while (n) { ssize_t r = pread(fd, p, n > (64u << 20) ? 64u << 20 : n, off); if (r <= 0) return -1; p += r; off += r; n -= r; } return 0; }

/* ---- AES-256, one block at a time (RAGE uses it that way) ---- */
static uint8_t SB[256], IS[256]; static uint32_t TD[4][256]; static int aes_up;
static uint8_t gm(uint8_t a, uint8_t b) { uint8_t r = 0; while (b) { if (b & 1) r ^= a; a = a << 1 ^ (a >> 7) * 0x1b; b >>= 1; } return r; }
static void aes_init(void) {
  if (aes_up) return; uint8_t p = 1, q = 1; do { p = p ^ p << 1 ^ (p & 0x80 ? 0x1b : 0); q ^= q << 1; q ^= q << 2; q ^= q << 4; if (q & 0x80) q ^= 9; uint8_t x = q ^ (q << 1 | q >> 7) ^ (q << 2 | q >> 6) ^ (q << 3 | q >> 5) ^ (q << 4 | q >> 4); SB[p] = x ^ 0x63; } while (p != 1); SB[0] = 0x63;
  for (int i = 0; i < 256; i++) IS[SB[i]] = i; for (int i = 0; i < 256; i++) { uint8_t s = IS[i]; uint32_t v = gm(s, 14) | gm(s, 9) << 8 | gm(s, 13) << 16 | (uint32_t)gm(s, 11) << 24; for (int k = 0; k < 4; k++) TD[k][i] = k ? v << 8 * k | v >> (32 - 8 * k) : v; } aes_up = 1;
}
typedef struct { uint32_t e[60], d[60]; } aeskey;
static void aes_key(aeskey *o, const uint8_t k[32]) {
  aes_init(); uint8_t rc = 1; for (int i = 0; i < 8; i++) o->e[i] = rd32(k + 4 * i);
  for (int i = 8; i < 60; i++) { uint32_t t = o->e[i - 1]; if (i % 8 == 0) { t = t >> 8 | t << 24; t = SB[t & 255] | SB[t >> 8 & 255] << 8 | SB[t >> 16 & 255] << 16 | (uint32_t)SB[t >> 24] << 24; t ^= rc; rc = gm(rc, 2); } else if (i % 8 == 4) t = SB[t & 255] | SB[t >> 8 & 255] << 8 | SB[t >> 16 & 255] << 16 | (uint32_t)SB[t >> 24] << 24; o->e[i] = o->e[i - 8] ^ t; }
  for (int r = 0; r <= 14; r++) for (int c = 0; c < 4; c++) { uint32_t v = o->e[(14 - r) * 4 + c]; o->d[r * 4 + c] = r && r < 14 ? TD[0][SB[v & 255]] ^ TD[1][SB[v >> 8 & 255]] ^ TD[2][SB[v >> 16 & 255]] ^ TD[3][SB[v >> 24]] : v; }
}
static void aes_dec(const aeskey *k, uint8_t *b) {
  uint32_t s[4], t[4]; for (int i = 0; i < 4; i++) s[i] = rd32(b + 4 * i) ^ k->d[i];
  for (int r = 1; r < 14; r++) { for (int i = 0; i < 4; i++) t[i] = TD[0][s[i] & 255] ^ TD[1][s[(i + 3) & 3] >> 8 & 255] ^ TD[2][s[(i + 2) & 3] >> 16 & 255] ^ TD[3][s[(i + 1) & 3] >> 24] ^ k->d[r * 4 + i]; memcpy(s, t, 16); }
  for (int i = 0; i < 4; i++) wr32(b + 4 * i, (IS[s[i] & 255] | IS[s[(i + 3) & 3] >> 8 & 255] << 8 | IS[s[(i + 2) & 3] >> 16 & 255] << 16 | (uint32_t)IS[s[(i + 1) & 3] >> 24] << 24) ^ k->d[56 + i]);
}
static void aes_enc(const aeskey *k, uint8_t *b) {
  uint8_t t[16]; for (int i = 0; i < 4; i++) wr32(b + 4 * i, rd32(b + 4 * i) ^ k->e[i]);
  for (int r = 1; r <= 14; r++) { for (int c = 0; c < 4; c++) for (int i = 0; i < 4; i++) t[4 * c + i] = SB[b[4 * ((c + i) & 3) + i]];
    for (int c = 0; c < 4; c++) { uint8_t *q = t + 4 * c; if (r < 14) { uint8_t x = q[0] ^ q[1] ^ q[2] ^ q[3], f = q[0]; for (int i = 0; i < 4; i++) { uint8_t y = q[i] ^ (i < 3 ? q[i + 1] : f); q[i] ^= x ^ (uint8_t)(y << 1 ^ (y >> 7) * 0x1b); } } wr32(b + 4 * c, rd32(q) ^ k->e[r * 4 + c]); } }
}
static void aes_run(const uint8_t key[32], uint8_t *d, size_t n, int enc) { aeskey k; aes_key(&k, key); for (size_t i = 0; i + 16 <= n; i += 16) (enc ? aes_enc : aes_dec)(&k, d + i); }

/* ---- unpacking ---- */
static int unz(const uint8_t *s, size_t n, uint8_t *o, size_t z, int bits) { z_stream q; memset(&q, 0, sizeof q); if (inflateInit2(&q, bits) != Z_OK) return -1; q.next_in = (Bytef *)s; q.avail_in = n; q.next_out = o; q.avail_out = z; int r = inflate(&q, Z_FINISH); size_t got = q.total_out; inflateEnd(&q); return (r == Z_STREAM_END || r == Z_BUF_ERROR) && got == z ? 0 : -1; }
static uint8_t *defl(const uint8_t *s, size_t n, size_t *on, int bits) { z_stream q; memset(&q, 0, sizeof q); if (deflateInit2(&q, 6, Z_DEFLATED, bits, 8, Z_DEFAULT_STRATEGY) != Z_OK) return 0; size_t c = deflateBound(&q, n); uint8_t *o = malloc(c + 16); if (!o) { deflateEnd(&q); return 0; } q.next_in = (Bytef *)s; q.avail_in = n; q.next_out = o; q.avail_out = c; int r = deflate(&q, Z_FINISH); *on = q.total_out; deflateEnd(&q); if (r != Z_STREAM_END) { free(o); return 0; } return o; }
/* LZ4 block. dunia: Ubisoft's variant, with longer offsets and a plain tail. Returns bytes written or -1 */
static long unlz4(const uint8_t *s, size_t n, uint8_t *o, size_t z, int dunia) {
  size_t i = 0, d = 0; if (dunia) { while (i < n && s[i] & 0x80) i++; i++; }
  while (i < n && d < z) {
    if (dunia && n - i == z - d) { memcpy(o + d, s + i, n - i); return z; }
    uint8_t t = s[i++], x; size_t l = t >> 4; if (l == 15) do { if (i >= n) return -1; x = s[i++]; l += x; } while (x == 255); if (l > n - i || l > z - d) return -1; memcpy(o + d, s + i, l); i += l; d += l; if (i >= n || d >= z) break;
    if (dunia && n - i == z - d) { memcpy(o + d, s + i, n - i); return z; } if (n - i < 2) return -1;
    size_t f = s[i] | s[i + 1] << 8, m = t & 15; i += 2; if (dunia && f >= 0xE000) { if (i >= n) return -1; f += (size_t)s[i++] << 13; } if (m == 15) do { if (i >= n) return -1; x = s[i++]; m += x; } while (x == 255); m += 4;
    if (!f || f > d) { size_t rest = z - d; if (dunia && rest <= n - i) { memcpy(o + d, s + n - rest, rest); return z; } return -1; } if (m > z - d) return -1; for (size_t k = 0; k < m; k++, d++) o[d] = o[d - f];
  } return d;
}
static int unlz4f(const uint8_t *s, size_t n, uint8_t *o, size_t z) {      /* LZ4 frame */
  if (n < 7 || rd32(s) != 0x184D2204) return -1; uint8_t f = s[4]; size_t i = 6 + (f & 8 ? 8 : 0) + (f & 1 ? 4 : 0) + 1, d = 0;
  while (i + 4 <= n) { uint32_t b = rd32(s + i); i += 4; if (!b) break; size_t c = b & 0x7fffffff; if (c > n - i) return -1; if (b >> 31) { if (c > z - d) return -1; memcpy(o + d, s + i, c); d += c; } else {   /* linked blocks may point back */
      size_t e = i + c, q = i; while (q < e) { uint8_t t = s[q++], x; size_t l = t >> 4; if (l == 15) do { if (q >= e) return -1; x = s[q++]; l += x; } while (x == 255); if (l > e - q || l > z - d) return -1; memcpy(o + d, s + q, l); q += l; d += l; if (q >= e) break; if (e - q < 2) return -1; size_t g = s[q] | s[q + 1] << 8, m = t & 15; q += 2; if (m == 15) do { if (q >= e) return -1; x = s[q++]; m += x; } while (x == 255); m += 4; if (!g || g > d || m > z - d) return -1; for (; m; m--, d++) o[d] = o[d - g]; } }
    i += c; if (f & 16) i += 4; } return d == z ? 0 : -1;
}
static int unlzma1(const uint8_t *s, size_t n, const uint8_t props[5], uint8_t *o, size_t z) { uint8_t h[13]; memcpy(h, props, 5); wr64(h + 5, z); lzma_stream q = LZMA_STREAM_INIT; if (lzma_alone_decoder(&q, UINT64_MAX) != LZMA_OK) return -1; q.next_in = h; q.avail_in = 13; q.next_out = o; q.avail_out = z; lzma_ret r = lzma_code(&q, LZMA_RUN); if (r == LZMA_OK) { q.next_in = s; q.avail_in = n; r = lzma_code(&q, LZMA_FINISH); } size_t g = q.total_out; lzma_end(&q); return g == z ? 0 : -1; }

static aent *a_add(arc *a, const char *n) { if (a->n == a->cap) { int c = a->cap * 2 + 256; aent *q = realloc(a->e, c * sizeof *q); if (!q) return 0; a->e = q; a->cap = c; } aent *e = &a->e[a->n]; memset(e, 0, sizeof *e); e->n = strdup(n); for (char *s = e->n; *s; s++) if (*s == '\\') *s = '/'; e->ix = a->n++; return e; }
static void arc_close(arc *a) { for (int i = 0; i < a->n; i++) free(a->e[i].n); free(a->e); free(a->toc); if (a->own) close(a->fd); if (a->fdat >= 0) close(a->fdat); for (int i = 0; i < a->zn; i++) if (a->zfd[i] >= 0) close(a->zfd[i]); memset(a, 0, sizeof *a); a->fd = a->fdat = -1; }

/* ---- RPF7 ---- */
#define RDIR 0x7fffff00u
static uint32_t joaat(const char *s) { const char *b = s; for (const char *c = s; *c; c++) if (*c == '/' || *c == '\\') b = c + 1; uint32_t v = 0; for (; *b; b++) { v += tolower((uint8_t)*b); v += v << 10; v ^= v >> 6; } v += v << 3; v ^= v >> 11; v += v << 15; return v; }
static int rk_ok(const uint8_t *key, const uint8_t *blk, uint32_t cnt) { uint8_t b[16]; memcpy(b, blk, 16); aeskey k; aes_key(&k, key); aes_dec(&k, b); return rd32(b + 4) == RDIR && !(rd32(b) & 0xffff) && rd32(b + 8) < cnt && rd32(b + 12) < cnt; }
#ifdef __linux__
#define CPU_AES __builtin_cpu_supports("aes")
#else
#define CPU_AES 1                                   /* every PS5 has it */
#endif
#ifdef __x86_64__
__attribute__((target("aes,sse4.1"))) static size_t rk_scan_ni(const uint8_t *m, size_t n, const uint8_t *blk, uint32_t cnt) {   /* try every place in the program as the key */
  __m128i c = _mm_loadu_si128((const void *)blk);
  for (size_t o = 0; o + 32 <= n; o += 4) { uint64_t w[4]; memcpy(w, m + o, 32); if (!w[0] || !w[1] || !w[2] || !w[3]) continue; __m128i a = _mm_loadu_si128((const void *)(m + o)), b = _mm_loadu_si128((const void *)(m + o + 16)), r[15]; r[0] = a; r[1] = b; int i = 2;
#define E1(rc) { __m128i t = _mm_shuffle_epi32(_mm_aeskeygenassist_si128(b, rc), 0xff); a = _mm_xor_si128(a, _mm_slli_si128(a, 4)); a = _mm_xor_si128(a, _mm_slli_si128(a, 8)); a = _mm_xor_si128(a, t); r[i++] = a; }
#define E2 { __m128i t = _mm_shuffle_epi32(_mm_aeskeygenassist_si128(a, 0), 0xaa); b = _mm_xor_si128(b, _mm_slli_si128(b, 4)); b = _mm_xor_si128(b, _mm_slli_si128(b, 8)); b = _mm_xor_si128(b, t); r[i++] = b; }
    E1(1) E2 E1(2) E2 E1(4) E2 E1(8) E2 E1(16) E2 E1(32) E2 E1(64)
    __m128i x = _mm_xor_si128(c, r[14]); for (int k = 13; k; k--) x = _mm_aesdec_si128(x, _mm_aesimc_si128(r[k])); x = _mm_aesdeclast_si128(x, r[0]);
    if ((uint32_t)_mm_extract_epi32(x, 1) == RDIR && !(_mm_extract_epi32(x, 0) & 0xffff) && (uint32_t)_mm_extract_epi32(x, 2) < cnt && (uint32_t)_mm_extract_epi32(x, 3) < cnt) return o; }
  return (size_t)-1;
}
#endif
static int rk_find(akeys *ks, const uint8_t *blk, uint32_t cnt, uint32_t slot, int keyed) {
  if (!ks || !ks->eboot[0] || ks->tried > 6) return -1; ks->tried++; int f = open(ks->eboot, O_RDONLY); if (f < 0) return -1; off_t n = lseek(f, 0, SEEK_END), at = 0; size_t w = 16 << 20; uint8_t *m = malloc(w); int r = -1; if (!m) { close(f); return -1; }
  while (at < n && r) { size_t k = n - at > (off_t)w ? w : (size_t)(n - at); if (rdat(f, m, k, at)) break; size_t h = (size_t)-1;
#ifdef __x86_64__
    if (CPU_AES) h = rk_scan_ni(m, k, blk, cnt); else
#endif
    for (size_t o = 0; o + 32 <= k; o += 4) if (rd64(m + o) && rd64(m + o + 8) && rd64(m + o + 16) && rd64(m + o + 24) && rk_ok(m + o, blk, cnt)) { h = o; break; }
    if (h != (size_t)-1) { if (keyed) { if (at + (off_t)h >= slot * 32 && !rdat(f, ks->tab, sizeof ks->tab, at + h - slot * 32)) { ks->ht = 1; r = 0; } } else if (ks->nk < 4) { memcpy(ks->k[ks->nk++], m + h, 32); r = 0; } break; }
    if (at + (off_t)k >= n) break; at += k - 32; }
  free(m); close(f); return r;
}
static uint64_t rpf_pages(uint32_t v) { uint64_t c = (v >> 27 & 1) + (v >> 26 & 1) * 2 + (v >> 25 & 1) * 4 + (v >> 24 & 1) * 8 + (v >> 17 & 127) * 16 + (v >> 11 & 63) * 32 + (v >> 7 & 15) * 64 + (v >> 5 & 3) * 128 + (v >> 4 & 1) * 256; return ((uint64_t)0x200 << (v & 15)) * c; }
static const uint8_t *rpf_key(arc *a, const char *name, uint32_t size) { return a->ks->tab + 32 * ((joaat(name) + size) % 101); }
static int rpf_walk(arc *a, uint32_t i, const char *pre, int depth) {
  uint32_t cnt = a->h[1], f = rd32(a->toc + 16 * i + 8), k = rd32(a->toc + 16 * i + 12); if (depth > 40 || f > cnt || k > cnt - f || (i && f <= i)) return -1;
  for (uint32_t j = f; j < f + k; j++) { const uint8_t *t = a->toc + 16 * j; uint32_t no = t[0] | t[1] << 8; if (16ull * cnt + no >= a->tocn) return -1; const char *nm = (char *)a->toc + 16 * cnt + no; char p[P]; if (snprintf(p, sizeof p, "%s%.200s", pre, nm) >= (int)sizeof p - 2) return -1;
    if (rd32(t + 4) == RDIR) { strcat(p, "/"); if (rpf_walk(a, j, p, depth + 1)) return -1; continue; }
    aent *e = a_add(a, p); if (!e) return -1; uint64_t q = rd64(t); e->ix = j; e->res = q >> 63; e->off = (q >> 40 & 0x7fffff) * 512; uint64_t c = q >> 16 & 0xffffff; e->a = rd32(t + 8); e->b = rd32(t + 12);
    if (e->res) { if (c == 0xffffff) { uint8_t x[16]; if (e->off + 16 > a->len || rdat(a->fd, x, 16, a->base + e->off)) return -1; c = x[7] | x[14] << 8 | x[5] << 16 | (uint32_t)x[2] << 24; } e->st = c; e->sz = rpf_pages(e->a) + rpf_pages(e->b) + 16; e->cmp = 1; } else { e->cmp = c != 0; e->sz = e->a; e->st = c ? c : e->sz; e->enc = e->b != 0; }
    if (e->off + e->st > a->len) return -1; }
  return 0;
}
static int rpf_open(arc *a, char *err, size_t en) {
  uint8_t h[16]; if (rdat(a->fd, h, 16, a->base)) return -1; for (int i = 0; i < 4; i++) a->h[i] = rd32(h + 4 * i); uint32_t cnt = a->h[1], nl = a->h[2]; a->enc = a->h[3];
  a->tocn = 16ull * cnt + nl; snprintf(err, en, "This archive is damaged"); if (cnt < 1 || cnt > 2000000 || nl > (64u << 20) || 16 + a->tocn > a->len || !(a->toc = malloc(a->tocn + 16)) || rdat(a->fd, a->toc, a->tocn, a->base + 16)) return -1; memset(a->toc + a->tocn, 0, 16);
  if (a->h[3] && a->h[3] != 0x4e45504f) {        /* locked: the key is somewhere in the game's own program */
    snprintf(err, en, "This archive is locked, and its key isn't in the game's program"); if (!a->ks) return -1; a->keyed = a->h[3] == 0x0ffeffff; int ok = 0;
    if (a->keyed) { uint32_t slot = (joaat(a->name) + (uint32_t)a->len) % 101; for (int t = 0; t < 2 && !ok; t++) { if (a->ks->ht && rk_ok(a->ks->tab + 32 * slot, a->toc, cnt)) { memcpy(a->key, a->ks->tab + 32 * slot, 32); ok = 1; } else if (t || rk_find(a->ks, a->toc, cnt, slot, 1)) break; } }
    for (int t = 0; t < 2 && !ok; t++) { for (int i = 0; i < a->ks->nk && !ok; i++) if (rk_ok(a->ks->k[i], a->toc, cnt)) { memcpy(a->key, a->ks->k[i], 32); ok = 1; } if (!ok && (t || rk_find(a->ks, a->toc, cnt, 0, 0))) break; }
    if (!ok) return -1; aes_run(a->key, a->toc, a->tocn, 0); }
  if (rd32(a->toc + 4) != RDIR) { snprintf(err, en, "This archive is locked"); return -1; } return rpf_walk(a, 0, "", 0);
}
/* ---- Bethesda ---- */
static uint64_t bsa_hash(const char *s, const char *x) {   /* folder: x = 0 */
  char b[300]; size_t n = 0; for (; *s && n < 299; s++) b[n++] = *s == '/' ? '\\' : tolower((uint8_t)*s); b[n] = 0; const uint8_t *u = (uint8_t *)b; uint32_t h = n ? u[n - 1] | (n > 2 ? u[n - 2] : 0) << 8 | n << 16 | (uint32_t)u[0] << 24 : 0; if (x) { h |= !strcasecmp(x, ".kf") ? 0x80 : !strcasecmp(x, ".nif") ? 0x8000 : !strcasecmp(x, ".dds") ? 0x8080 : !strcasecmp(x, ".wav") ? 0x80000000u : 0; }
  uint32_t g = 0, k = 0; for (size_t i = 1; n > 3 && i < n - 2; i++) g = g * 0x1003F + u[i]; if (x) for (; *x; x++) k = k * 0x1003F + tolower((uint8_t)*x); return (uint64_t)(uint32_t)(g + k) << 32 | h;
}
static int bsa_open(arc *a) {
  uint8_t h[36]; if (a->len < 36 || rdat(a->fd, h, 36, a->base)) return -1; for (int i = 0; i < 9; i++) a->h[i] = rd32(h + 4 * i); uint32_t v = a->h[1], fl = a->h[3], nd = a->h[4], nf = a->h[5]; if (v < 103 || v > 105 || !(fl & 1) || !(fl & 2) || nd > 1000000 || nf > 4000000 || (fl & 0x40)) return -1;
  size_t dr = v == 105 ? 24 : 16, z = nd * dr + (size_t)a->h[6] + nd + nf * 16ull + a->h[7]; if (36 + z > a->len || !(a->toc = malloc(z + 1)) || rdat(a->fd, a->toc, z, a->base + 36)) return -1; a->tocn = z; a->toc[z] = 0; uint8_t *p = a->toc + nd * dr, *end = a->toc + z; const char *nm = (char *)end - a->h[7];
  for (uint32_t d = 0; d < nd; d++) { uint32_t c = rd32(a->toc + d * dr + 8); if (p >= end) return -1; int l = *p++; if (p + l + c * 16ull > end || !l) return -1; char dir[300]; snprintf(dir, sizeof dir, "%.*s", l - 1, p); p += l;
    for (uint32_t i = 0; i < c; i++, p += 16) { if (nm >= (char *)end) return -1; char q[P]; snprintf(q, sizeof q, "%s/%.300s", dir, nm); nm += strlen(nm) + 1; aent *e = a_add(a, q); if (!e) return -1; uint32_t s = rd32(p + 8); e->cmp = !!(fl & 4) ^ !!(s & 0x40000000); e->st = s & 0x3fffffff; e->off = rd32(p + 12); e->a = d; if (e->off + e->st > a->len) return -1; } }
  return 0;
}
static int ba2_open(arc *a, char *err, size_t en) {
  uint8_t h[24]; if (a->len < 24 || rdat(a->fd, h, 24, a->base)) return -1; a->h[1] = rd32(h + 4); if (memcmp(h + 8, "GNRL", 4) || !(a->h[1] == 1 || a->h[1] == 7 || a->h[1] == 8)) { snprintf(err, en, "A texture archive, which MADHOUSE can't change yet"); return -1; }
  uint32_t n = rd32(h + 12); uint64_t nt = rd64(h + 16); if (n > 4000000 || 24 + n * 36ull > a->len || nt > a->len) return -1; size_t z = n * 36ull, w = a->len - nt; if (w > (256u << 20) || !(a->toc = malloc(z + w + 1)) || rdat(a->fd, a->toc, z, a->base + 24) || rdat(a->fd, a->toc + z, w, a->base + nt)) return -1; const uint8_t *q = a->toc + z, *e2 = q + w;
  for (uint32_t i = 0; i < n; i++) { if (q + 2 > e2) return -1; int l = q[0] | q[1] << 8; q += 2; if (q + l > e2 || l > 900) return -1; char nm[P]; snprintf(nm, sizeof nm, "%.*s", l, q); q += l; aent *e = a_add(a, nm); if (!e) return -1; const uint8_t *r = a->toc + 36ull * i; uint32_t pk = rd32(r + 24); e->off = rd64(r + 16); e->sz = rd32(r + 28); e->cmp = pk != 0; e->st = pk ? pk : e->sz; if (e->off + e->st > a->len) return -1; } a->tocn = z; return 0;
}
/* ---- Dunia: names are numbers made from the path ---- */
static uint32_t dunia_id(const char *s) { uint64_t h = 0xCBF29CE484222325ull; for (; *s; s++) h = h * 0x100000001B3ull ^ (uint8_t)(*s == '/' ? '\\' : tolower((uint8_t)*s)); return (uint32_t)h; }
static int fat_open(arc *a, const char *path, char *err, size_t en) {
  uint8_t h[16]; if (rdat(a->fd, h, 16, 0)) return -1; for (int i = 0; i < 4; i++) a->h[i] = rd32(h + 4 * i); uint32_t n = a->h[3]; if (a->h[1] != 8) { snprintf(err, en, "A newer kind of archive (version %u) that MADHOUSE can't open yet", a->h[1]); return -1; }
  char d[P]; snprintf(d, sizeof d, "%s", path); char *x = d + strlen(d) - 3; strcpy(x, isupper((uint8_t)*x) ? "DAT" : "dat"); if ((a->fdat = open(d, O_RDONLY)) < 0) { snprintf(err, en, "Its .dat file is missing"); return -1; } uint64_t dl = lseek(a->fdat, 0, SEEK_END); if (n > 8000000 || 16 + 16ull * n > a->len || !(a->toc = malloc(16ull * n + 1)) || rdat(a->fd, a->toc, 16ull * n, 16)) return -1;
  for (uint32_t i = 0; i < n; i++) { uint64_t lo = rd64(a->toc + 16ull * i), hi = rd64(a->toc + 16ull * i + 8); char nm[16]; snprintf(nm, sizeof nm, "#%08x", (uint32_t)lo); aent *e = a_add(a, nm); if (!e) return -1; uint32_t w = lo >> 32; e->st = hi & 0x1fffffff; e->off = hi >> 29; e->a = w; e->cmp = w >> 3 ? 1 + ((w & 7) == 4) : 0; e->sz = w >> 3 ? w >> 3 : e->st; if (e->off + e->st > dl) return -1; } return 0;
}
/* ---- PSARC ---- */
static void md5mem(const uint8_t *d, size_t n, uint8_t o[16]);
static int psarc_open(arc *a, char *err, size_t en) {
  uint8_t h[32]; if (a->len < 32 || rdat(a->fd, h, 32, a->base)) return -1; uint32_t tl = rdbe(h + 12, 4), es = rdbe(h + 16, 4), n = rdbe(h + 20, 4), bs = rdbe(h + 24, 4), fl = rdbe(h + 28, 4); memcpy(&a->h[2], h + 8, 4); a->h[3] = bs; a->h[4] = fl; if (fl & 4) { snprintf(err, en, "This archive is locked"); return -1; }
  if (es != 30 || !n || n > 4000000 || bs < 4096 || bs > (16u << 20) || tl < 32 + n * 30ull || tl > a->len || tl > (256u << 20) || !(a->toc = malloc(tl)) || rdat(a->fd, a->toc, tl, a->base)) return -1; a->tocn = tl; int w = bs <= 0x10000 ? 2 : bs <= 0x1000000 ? 3 : 4; a->h[5] = w; const uint8_t *zt = a->toc + 32 + n * 30ull; uint32_t nz = (tl - 32 - n * 30ull) / w; a->h[6] = nz;
  for (uint32_t i = 0; i < n; i++) { const uint8_t *r = a->toc + 32 + 30ull * i; char nm[40] = "#"; for (int k = 0; k < 16; k++) sprintf(nm + 1 + 2 * k, "%02x", r[k]); aent *e = a_add(a, nm); if (!e) return -1; e->a = rdbe(r + 16, 4); e->sz = rdbe(r + 20, 5); e->off = rdbe(r + 25, 5); e->cmp = 1; uint64_t left = e->sz; for (uint32_t z = e->a; left; z++) { if (z >= nz) return -1; uint32_t c = rdbe(zt + (size_t)z * w, w); if (!c) c = bs; e->st += c; left -= left > bs ? bs : left; } if (e->off + e->st > a->len) return -1; }
  return 0;
}
/* ---- ZIP, PACK ---- */
static int zip_open(arc *a) {
  size_t w = a->len < 66000 ? a->len : 66000; uint8_t *t = malloc(w); if (!t) return -1; long at = -1; if (!rdat(a->fd, t, w, a->base + a->len - w)) for (long i = (long)w - 22; i >= 0; i--) if (rd32(t + i) == 0x06054b50) { at = i; break; } if (at < 0) { free(t); return -1; }
  uint32_t n = t[at + 10] | t[at + 11] << 8, cs = rd32(t + at + 12), co = rd32(t + at + 16); free(t); if (n == 0xffff || co == 0xffffffff || (uint64_t)co + cs > a->len || !(a->toc = malloc(cs + 1)) || rdat(a->fd, a->toc, cs, a->base + co)) return -1; a->tocn = cs; uint8_t *p = a->toc, *e2 = p + cs;
  for (uint32_t i = 0; i < n; i++) { if (p + 46 > e2 || rd32(p) != 0x02014b50) return -1; int nl = p[28] | p[29] << 8, x = p[30] | p[31] << 8, c = p[32] | p[33] << 8, m = p[10] | p[11] << 8; if (p + 46 + nl + x + c > e2 || nl > 900) return -1; char nm[P]; snprintf(nm, sizeof nm, "%.*s", nl, p + 46); aent *e = a_add(a, nm); if (!e) return -1; e->st = rd32(p + 20); e->sz = rd32(p + 24); e->off = rd32(p + 42); e->a = p - a->toc; e->b = m; e->cmp = m != 0; e->enc = p[8] & 1; uint8_t l[30]; if (e->off + 30 > a->len || rdat(a->fd, l, 30, a->base + e->off) || rd32(l) != 0x04034b50) return -1; e->off += 30 + (l[26] | l[27] << 8) + (l[28] | l[29] << 8); if (e->off + e->st > a->len) return -1; p += 46 + nl + x + c; }
  return 0;
}
static int pack_open(arc *a) { uint8_t h[12]; if (rdat(a->fd, h, 12, a->base)) return -1; uint32_t o = rd32(h + 4), z = rd32(h + 8); if ((uint64_t)o + z > a->len || z % 64 || z > (64u << 20) || !(a->toc = malloc(z + 1)) || rdat(a->fd, a->toc, z, a->base + o)) return -1; for (uint32_t i = 0; i < z / 64; i++) { char nm[57]; snprintf(nm, sizeof nm, "%.56s", a->toc + 64 * i); aent *e = a_add(a, nm); if (!e) return -1; e->off = rd32(a->toc + 64 * i + 56); e->st = e->sz = rd32(a->toc + 64 * i + 60); if (e->off + e->st > a->len) return -1; } return 0; }

typedef struct { int fd, bad; uint64_t at; } awr;
typedef struct { uint8_t *b; size_t n, raw; int fd; uint64_t off; uint32_t a, b2; uint8_t cmp, enc, res; char tmp[P]; } anew;   /* ready to store: memory, or part of a file */
static void aw(awr *w, const void *b, size_t n); static void apad(awr *w, uint64_t to); static void acopy(awr *w, int fd, uint64_t off, uint64_t n);
#include "zdir.h"
#include "imgv3.h"
#include "iso.h"
static int arc_kind(const uint8_t *b, const char *name) {
  if (!strcasecmp(base(name), "zdir.bin")) return A_ZDIR; if (!strcasecmp(ext(name), ".iso")) return A_ISO; if (im_name(name)) return memcmp(b, "VER2", 4) ? A_IMG : A_NONE;
  if (!memcmp(b, "7FPR", 4)) return A_RPF; if (!memcmp(b, "RPF3", 4)) return A_RPF3; if (!memcmp(b, "BSA\0", 4)) return A_BSA; if (!memcmp(b, "BTDX", 4)) return A_BA2; if (!memcmp(b, "3TAF", 4)) return A_FAT; if (!memcmp(b, "PSAR", 4)) return A_PSARC; if (!memcmp(b, "PACK", 4)) return A_PACK;
  if (!memcmp(b, "PK\3\4", 4) && !in(ext(name), ".zip|.7z|.rar|.jar|.apk")) return A_ZIP; return A_NONE;
}
static int arc_start(arc *a, const char *path, char *err, size_t en) {
  uint8_t b[16] = { 0 }; if (a->len < 16 || rdat(a->fd, b, 16, a->base)) return -1; a->kind = arc_kind(b, a->name); err[0] = 0; int r = -1;
  switch (a->kind) { case A_RPF: r = rpf_open(a, err, en); break; case A_RPF3: r = rpf3_open(a, err, en); break; case A_BSA: r = bsa_open(a); break; case A_BA2: r = ba2_open(a, err, en); break; case A_FAT: r = path ? fat_open(a, path, err, en) : -1; break; case A_PSARC: r = psarc_open(a, err, en); break; case A_ZIP: r = zip_open(a); break; case A_PACK: r = pack_open(a); break; case A_ZDIR: r = zdir_open(a, path, err, en); break; case A_IMG: r = img_open(a, err, en); break; case A_ISO: r = iso_open(a, err, en); break; default: snprintf(err, en, "Not an archive"); }
  if (r && !err[0]) snprintf(err, en, "This archive is damaged or of a kind MADHOUSE can't open"); return r;
}
static uint8_t *arc_get(arc *a, int i, size_t *n);
static void psarc_names(arc *a) {                 /* its first file is the list of names; when it can't be read, paths are still found by their checksum */
  if (a->n < 2) return; size_t z; uint8_t *t = arc_get(a, 0, &z); if (!t) return; int i = 1; for (char *p = (char *)t, *e = p + z; p < e && i < a->n; i++) { char *q = memchr(p, '\n', e - p); if (!q) q = e; size_t l = q - p; while (l && (p[l - 1] == '\r' || !p[l - 1])) l--; free(a->e[i].n); a->e[i].n = malloc(l + 1); memcpy(a->e[i].n, p, l); a->e[i].n[l] = 0; char *s = a->e[i].n; while (*s == '/') s++; memmove(s - (s - a->e[i].n), s, strlen(s) + 1); p = q + 1; } a->h[7] = i == a->n; free(t);
}
static int arc_open(arc *a, const char *path, akeys *ks, char *err, size_t en) {
  memset(a, 0, sizeof *a); a->fdat = -1; a->ks = ks; a->own = 1; snprintf(a->name, sizeof a->name, "%.255s", base(path)); snprintf(a->path, P, "%s", path); if ((a->fd = open(path, O_RDONLY)) < 0) { a->own = 0; snprintf(err, en, "Couldn't open it"); return -1; } a->len = lseek(a->fd, 0, SEEK_END);
  if (arc_start(a, path, err, en)) { arc_close(a); return -1; } if (a->kind == A_PSARC) psarc_names(a); return 0;
}
static int arc_sub(arc *a, int i, arc *s, char *err, size_t en) {   /* an archive stored plainly inside this one */
  aent *e = &a->e[i]; if (e->cmp || e->enc || e->st < 32) return -1; memset(s, 0, sizeof *s); s->fd = a->fd; s->fdat = -1; s->ks = a->ks; s->base = a->base + e->off; s->len = e->st; snprintf(s->name, sizeof s->name, "%.255s", base(e->n)); if (arc_start(s, 0, err, en)) { arc_close(s); return -1; } if (s->kind == A_PSARC) psarc_names(s); return 0;
}
static int nested_kind(arc *a, int i) { aent *e = &a->e[i]; uint8_t b[16]; if (a->fdat >= 0 || e->cmp || e->enc || e->res || e->st < 32 || rdat(a->fd, b, 16, a->base + e->off)) return 0; int k = arc_kind(b, e->n); return k == A_FAT || k == A_ZIP || k == A_ZDIR || k == A_IMG || k == A_RPF3 || k == A_ISO ? 0 : k; }
/* the unpacked contents of one file */
static uint8_t *arc_get(arc *a, int i, size_t *n) {
  aent *e = &a->e[i]; uint64_t st = e->st, off = e->off; *n = 0; if (st > A_MAX || e->sz > A_MAX) return 0; uint8_t *s = malloc(st + 16), *o = 0; if (!s) return 0; if (rdat(a_fd(a, i), s, st, (a->fdat >= 0 ? 0 : a->base) + off)) goto bad;
  if (a->kind == A_RPF) {
    if (e->res) { if (st < 16 || !(o = malloc(e->sz + 1))) goto bad; if (unz(s + 16, st - 16, o + 16, e->sz - 16, -15)) goto bad; memcpy(o, "RSC7", 4); wr32(o + 4, (e->a >> 28 & 15) << 4 | (e->b >> 28 & 15)); wr32(o + 8, e->a); wr32(o + 12, e->b); *n = e->sz; free(s); return o; }
    if (e->enc) { const uint8_t *ky[5]; int nk = 0; if (a->keyed && a->ks->ht) ky[nk++] = rpf_key(a, e->n, e->sz); else { ky[nk++] = a->key; for (int k = 0; a->ks && k < a->ks->nk; k++) ky[nk++] = a->ks->k[k]; } uint8_t *c = malloc(st + 16); if (!c || !(o = malloc(e->sz + 1))) { free(c); goto bad; } int ok = 0;
      for (int k = 0; k < nk && !ok; k++) { memcpy(c, s, st); aes_run(ky[k], c, st, 0); if (e->cmp) ok = !unz(c, st, o, e->sz, -15); else { memcpy(o, c, e->sz); ok = 1; } } free(c); if (!ok) goto bad; *n = e->sz; free(s); return o; }
    if (e->cmp) { if (!(o = malloc(e->sz + 1)) || unz(s, st, o, e->sz, -15)) goto bad; *n = e->sz; free(s); return o; } }
  else if (a->kind == A_BSA) { uint8_t *p = s; if (a->h[1] >= 104 && a->h[3] & 0x100) { if (st < 1 || (size_t)*p + 1 > st) goto bad; st -= *p + 1; p += *p + 1; } if (e->cmp) { if (st < 4) goto bad; size_t z = rd32(p); if (z > A_MAX || !(o = malloc(z + 1)) || (a->h[1] == 105 ? unlz4f(p + 4, st - 4, o, z) : unz(p + 4, st - 4, o, z, 15))) goto bad; *n = z; free(s); return o; } memmove(s, p, st); }
  else if (a->kind == A_BA2 && e->cmp) { if (!(o = malloc(e->sz + 1)) || unz(s, st, o, e->sz, 15)) goto bad; *n = e->sz; free(s); return o; }
  else if (a->kind == A_ZIP && e->cmp) { if (e->b != 8 || e->enc || !(o = malloc(e->sz + 1)) || unz(s, st, o, e->sz, -15)) goto bad; *n = e->sz; free(s); return o; }
  else if (a->kind == A_FAT && e->cmp) { if (!(o = malloc(e->sz + 1)) || (e->cmp == 2 ? unlz4(s, st, o, e->sz, 1) != (long)e->sz : st < 7 || unlzma1(s + 6, st - 6, s + 1, o, e->sz))) goto bad; *n = e->sz; free(s); return o; }
  else if (a->kind == A_PSARC) { if (!(o = malloc(e->sz + 1))) goto bad; uint32_t bs = a->h[3], w = a->h[5]; const uint8_t *zt = a->toc + 32 + a->n * 30ull; size_t d = 0, p = 0; for (uint32_t z = e->a; d < e->sz; z++) { uint32_t c = rdbe(zt + (size_t)z * w, w); if (!c) c = bs; size_t left = e->sz - d > bs ? bs : e->sz - d; if (p + c > st) goto bad; if (c == left && !(s[p] == 0x78 && !unz(s + p, c, o + d, left, 15))) memcpy(o + d, s + p, left); else if (s[p] == 0x78 ? unz(s + p, c, o + d, left, 15) : c > 13 && s[p] == 0x5d ? unlzma1(s + p + 13, c - 13, s + p, o + d, left) : -1) goto bad; d += left; p += c; } *n = e->sz; free(s); return o; }
  *n = st; return s;
bad: free(s); free(o); return 0;
}

/* ---- write a copy with changes ---- */
static void aw(awr *w, const void *b, size_t n) { const uint8_t *p = b; while (n && !w->bad) { ssize_t r = write(w->fd, p, n > (64u << 20) ? 64u << 20 : n); if (r <= 0) { w->bad = 1; return; } p += r; n -= r; w->at += r; } }
static void apad(awr *w, uint64_t to) { static const uint8_t z[4096]; while (w->at < to && !w->bad) aw(w, z, to - w->at > 4096 ? 4096 : to - w->at); }
static void acopy(awr *w, int fd, uint64_t off, uint64_t n) { static __thread uint8_t *b; if (!b) b = malloc(4 << 20); if (!b) { w->bad = 1; return; } while (n && !w->bad) { size_t k = n > (4u << 20) ? 4u << 20 : n; if (rdat(fd, b, k, off)) { w->bad = 1; return; } aw(w, b, k); off += k; n -= k; } }
static int achg_load(const achg *c, uint8_t **b, size_t *n) { if (c->mem) { if (!(*b = malloc(c->n + 16))) return -1; memcpy(*b, c->mem, c->n); *n = c->n; return 0; } *b = (uint8_t *)slurp(c->file, A_MAX, n); return *b ? 0 : -1; }
static int cmp_path(const char *a, const char *b) { for (;; a++, b++) { int x = *a == '\\' ? '/' : tolower((uint8_t)*a), y = *b == '\\' ? '/' : tolower((uint8_t)*b); if (x != y || !x) return x - y; } }
static int arc_find(arc *a, const char *n) { for (int i = 0; i < a->n; i++) if (!cmp_path(a->e[i].n, n)) return i; return -1; }
static int arc_put(arc *a, achg *c, int nc, const char *out, char *err, size_t en);

typedef struct { char *name; int dir, old, chg; uint32_t first, cnt; int *kid; int nk, ck; } rnode;
typedef struct { rnode *v; int n, cap; } rtree;
static int rt_new(rtree *t, int par, const char *n, size_t l, int dir) { if (t->n == t->cap) { t->cap = t->cap * 2 + 256; t->v = realloc(t->v, t->cap * sizeof *t->v); } rnode *r = &t->v[t->n]; memset(r, 0, sizeof *r); r->name = strndup(n, l); r->dir = dir; r->old = r->chg = -1; int id = t->n++; if (par >= 0) { rnode *p = &t->v[par]; if (p->nk == p->ck) { p->ck = p->ck * 2 + 8; p->kid = realloc(p->kid, p->ck * sizeof(int)); } int at = p->nk; while (at && strcmp(t->v[p->kid[at - 1]].name, r->name) > 0) at--; memmove(p->kid + at + 1, p->kid + at, (p->nk - at) * sizeof(int)); p->kid[at] = id; p->nk++; } return id; }
static void rt_old(arc *a, rtree *t, int me, uint32_t i, int *of) { uint32_t f = rd32(a->toc + 16 * i + 8), k = rd32(a->toc + 16 * i + 12); for (uint32_t j = f; j < f + k; j++) { const uint8_t *q = a->toc + 16 * j; const char *nm = (char *)a->toc + 16 * a->h[1] + (q[0] | q[1] << 8); int d = rd32(q + 4) == RDIR; int id = rt_new(t, me, nm, strlen(nm), d); if (d) rt_old(a, t, id, j, of); else t->v[id].old = of[j]; } }
static int rpf_put(arc *a, achg *c, int nc, anew *nw, const int *who, awr *w, char *err, size_t en) {
  rtree t = { 0 }; int root = rt_new(&t, -1, "", 0, 1), *of = calloc(a->h[1], sizeof(int)); for (int i = 0; i < a->n; i++) of[a->e[i].ix] = i; rt_old(a, &t, root, 0, of); free(of);
  for (int i = 0; i < nc; i++) if (c[i].hit < 0) { int at = root; const char *s = c[i].name, *e; while ((e = strpbrk(s, "/\\"))) { int f = -1; for (int k = 0; k < t.v[at].nk; k++) { rnode *r = &t.v[t.v[at].kid[k]]; if (r->dir && strlen(r->name) == (size_t)(e - s) && !strncasecmp(r->name, s, e - s)) f = t.v[at].kid[k]; } at = f >= 0 ? f : rt_new(&t, at, s, e - s, 1); s = e + 1; } char l[256]; snprintf(l, sizeof l, "%s", s); lower(l); at = rt_new(&t, at, l, strlen(l), 0); t.v[at].chg = i; }
  /* lay the tree out: each folder's files in one run */
  int *q = malloc(t.n * sizeof(int)), qn = 0, rc = -1; q[qn++] = root; sb nm = { 0 }; sbn(&nm, "", 1); uint32_t *no = calloc(t.n, 4); for (int h = 0; h < qn; h++) { rnode *r = &t.v[q[h]]; if (!r->dir) continue; r->first = qn; r->cnt = r->nk; for (int k = 0; k < r->nk; k++) q[qn++] = r->kid[k]; }
  { uint32_t hb[4096]; memset(hb, 0xff, sizeof hb); uint32_t *nx = malloc(t.n * 4); for (int h = 1; h < qn; h++) { const char *s = t.v[q[h]].name; uint32_t b = hashs(s) & 4095, k = hb[b]; while (k != 0xffffffff && strcmp(t.v[q[k]].name, s)) k = nx[k]; if (k != 0xffffffff) no[h] = no[k]; else { no[h] = nm.n; sbn(&nm, s, strlen(s) + 1); nx[h] = hb[b]; hb[b] = h; } } free(nx); }
  while (nm.n % 16) sbn(&nm, "", 1); size_t tn = 16ull * qn + nm.n; uint8_t *toc = calloc(1, tn + 16); if (nm.n > 65536) { snprintf(err, en, "The archive has too many names"); goto end; }
  { memcpy(toc + 16ull * qn, nm.s, nm.n); uint64_t at = (16 + tn + 511) / 512 * 512; apad(w, at);
    for (int h = 0; h < qn; h++) { rnode *r = &t.v[q[h]]; uint8_t *o = toc + 16ull * h; if (r->dir) { wr32(o, no[h]); wr32(o + 4, RDIR); wr32(o + 8, r->first); wr32(o + 12, r->cnt); } }
    /* stored data keeps the order it had, new files go last */
    int *od = malloc(qn * sizeof(int)), on = 0; for (int h = 0; h < qn; h++) if (!t.v[q[h]].dir) od[on++] = h;
#define OFFS(h) (t.v[q[h]].old >= 0 ? a->e[t.v[q[h]].old].off : ~0ull)
    for (int g = on / 2; g; g /= 2) for (int i = g; i < on; i++) { int x = od[i], j = i; uint64_t v = OFFS(x); while (j >= g && OFFS(od[j - g]) > v) { od[j] = od[j - g]; j -= g; } od[j] = x; }
    for (int i = 0; i < on && !w->bad; i++) { rnode *r = &t.v[q[od[i]]]; uint8_t *o = toc + 16ull * od[i]; int ch = r->chg >= 0 ? r->chg : who[r->old]; const aent *e = r->old >= 0 ? &a->e[r->old] : 0; uint64_t al = e && e->off % 2048 ? 512 : 2048, p = (w->at + al - 1) / al * al; apad(w, p); uint64_t st; uint32_t f1, f2; int res, cmp; if (p / 512 > 0x7fffff) { snprintf(err, en, "The archive would get too big"); free(od); goto end; }
      if (ch >= 0) { anew *n = &nw[ch]; st = n->n; res = n->res; cmp = n->cmp; f1 = n->a; f2 = n->b2; if (n->b) aw(w, n->b, st); else acopy(w, n->fd, n->off, st); } else { st = e->st; res = e->res; cmp = e->cmp; f1 = e->a; f2 = e->b; acopy(w, a->fd, a->base + e->off, st); }
      wr64(o, (uint64_t)no[od[i]] | (uint64_t)(res || cmp ? st > 0xffffff ? 0xffffff : st : 0) << 16 | (p / 512) << 40 | (uint64_t)res << 63); wr32(o + 8, f1); wr32(o + 12, f2); if (!res && cmp && st > 0xffffff) { snprintf(err, en, "A file is too big for this archive"); free(od); goto end; } }
    free(od); apad(w, (w->at + 511) / 512 * 512); }
  if (!w->bad) { uint8_t h[16]; memcpy(h, "7FPR", 4); wr32(h + 4, qn); wr32(h + 8, nm.n); wr32(h + 12, a->h[3]); if (a->enc && a->enc != 0x4e45504f) aes_run(a->keyed && a->ks->ht ? rpf_key(a, a->name, (uint32_t)w->at) : a->key, toc, tn, 1); if (pwrite(w->fd, h, 16, 0) == 16 && pwrite(w->fd, toc, tn, 16) == (ssize_t)tn) rc = 0; }
end: for (int i = 0; i < t.n; i++) { free(t.v[i].name); free(t.v[i].kid); } free(t.v); free(q); free(no); free(nm.s); free(toc); return rc;
}
typedef struct { uint64_t h; char d[300], f[300]; uint64_t dh; int old, chg; uint64_t at; uint32_t sz; } bfile;
static int cmpbf(const void *x, const void *y) { const bfile *a = x, *b = y; return a->dh != b->dh ? a->dh < b->dh ? -1 : 1 : a->h != b->h ? a->h < b->h ? -1 : 1 : 0; }
static int bsa_put(arc *a, achg *c, int nc, anew *nw, const int *who, awr *w) {
  int n = 0; bfile *v = calloc(a->n + nc, sizeof *v); if (!v) return -1; size_t dr = a->h[1] == 105 ? 24 : 16; const uint8_t *p = a->toc + a->h[4] * dr; int k = 0;
  for (uint32_t d = 0; d < a->h[4]; d++) { uint32_t cn = rd32(a->toc + d * dr + 8); p += *p + 1; for (uint32_t i = 0; i < cn; i++, p += 16, k++) { bfile *b = &v[n++]; b->dh = rd64(a->toc + d * dr); b->h = rd64(p); b->old = k; b->chg = who[k]; const char *s = strrchr(a->e[k].n, '/'); snprintf(b->d, 300, "%.*s", (int)(s - a->e[k].n), a->e[k].n); snprintf(b->f, 300, "%s", s + 1); } }
  for (int i = 0; i < nc; i++) if (c[i].hit < 0) { bfile *b = &v[n++]; b->old = -1; b->chg = i; char l[P]; snprintf(l, sizeof l, "%s", c[i].name); lower(l); char *s = strrchr(l, '/'); if (!s) { free(v); return -1; } *s = 0; snprintf(b->d, 300, "%.299s", l); snprintf(b->f, 300, "%.299s", s + 1); char st[300]; snprintf(st, sizeof st, "%s", b->f); const char *x = ext(b->f); st[strlen(st) - strlen(x)] = 0; b->dh = bsa_hash(b->d, 0); b->h = bsa_hash(st, x); }
  qsort(v, n, sizeof *v, cmpbf); int nd = 0; size_t dl = 0, fl = 0; for (int i = 0; i < n; i++) { if (!i || v[i].dh != v[i - 1].dh) { nd++; dl += strlen(v[i].d) + 1; } fl += strlen(v[i].f) + 1; } size_t tn = 36 + nd * dr + dl + nd + n * 16ull + fl; uint8_t *t = calloc(1, tn); if (!t) { free(v); return -1; } apad(w, tn);
  for (int i = 0; i < n && !w->bad; i++) { bfile *b = &v[i]; b->at = w->at; if (b->chg >= 0) { anew *q = &nw[b->chg]; uint32_t ex = 0; if (a->h[1] >= 104 && a->h[3] & 0x100) { char fn[610]; int l = snprintf(fn + 1, 608, "%s\\%s", b->d, b->f); for (char *s = fn + 1; *s; s++) if (*s == '/') *s = '\\'; fn[0] = (char)(uint8_t)(l > 255 ? 255 : l); aw(w, fn, (uint8_t)fn[0] + 1); ex = (uint8_t)fn[0] + 1; } aw(w, q->b, q->n); b->sz = (q->n + ex) | (a->h[3] & 4 ? 0x40000000 : 0); } else { aent *e = &a->e[b->old]; acopy(w, a->fd, a->base + e->off, e->st); b->sz = e->st | (!!e->cmp != !!(a->h[3] & 4) ? 0x40000000 : 0); } }
  memcpy(t, "BSA", 4); for (int i = 1; i < 9; i++) wr32(t + 4 * i, a->h[i]); wr32(t + 16, nd); wr32(t + 20, n); wr32(t + 24, dl); wr32(t + 28, fl); uint8_t *dp = t + 36, *q = dp + nd * dr; for (int i = 0; i < n;) { int j = i; while (j < n && v[j].dh == v[i].dh) j++; wr64(dp, v[i].dh); wr32(dp + 8, j - i); uint64_t o = q - t + fl; if (dr == 24) wr64(dp + 16, o); else wr32(dp + 12, o); dp += dr; int l = strlen(v[i].d) + 1; *q++ = l; for (int s = 0; s < l; s++) *q++ = v[i].d[s] == '/' ? '\\' : v[i].d[s]; for (; i < j; i++, q += 16) { wr64(q, v[i].h); wr32(q + 8, v[i].sz); wr32(q + 12, v[i].at); } } for (int i = 0; i < n; i++) { size_t l = strlen(v[i].f) + 1; memcpy(q, v[i].f, l); q += l; }
  int rc = !w->bad && w->at < 0x7fffffff * 2ull && pwrite(w->fd, t, tn, 0) == (ssize_t)tn ? 0 : -1; free(t); free(v); return rc;
}
static uint32_t ba2_hash(const char *s, size_t n) { uint32_t h = 0; for (size_t i = 0; i < n; i++) { h ^= (uint8_t)(s[i] == '/' ? '\\' : tolower((uint8_t)s[i])); for (int k = 0; k < 8; k++) h = h & 1 ? h >> 1 ^ 0xEDB88320u : h >> 1; } return h; }
static int ba2_put(arc *a, achg *c, int nc, anew *nw, const int *who, awr *w) {
  int add = 0; for (int i = 0; i < nc; i++) add += c[i].hit < 0; int n = a->n + add; uint8_t *t = calloc(1, 24 + 36ull * n); if (!t) return -1; memcpy(t + 24, a->toc, a->n * 36ull); apad(w, 24 + 36ull * n); sb nm = { 0 }; int k = a->n;
  for (int i = 0; i < a->n; i++) { uint8_t *r = t + 24 + 36ull * i; wr64(r + 16, w->at); if (who[i] >= 0) { anew *q = &nw[who[i]]; aw(w, q->b, q->n); wr32(r + 24, 0); wr32(r + 28, q->n); } else acopy(w, a->fd, a->base + a->e[i].off, a->e[i].st); }
  for (int i = 0; i < nc; i++) if (c[i].hit < 0) { uint8_t *r = t + 24 + 36ull * k++; const char *f = c[i].name, *s = strrchr(f, '/'), *x = ext(f); const char *b = s ? s + 1 : f; wr32(r, ba2_hash(b, strlen(b) - strlen(x))); for (int q = 0; q < 4 && x[0] && x[q + 1]; q++) r[4 + q] = tolower((uint8_t)x[q + 1]); wr32(r + 8, s ? ba2_hash(f, s - f) : 0); wr32(r + 12, rd32(a->toc + 12)); wr64(r + 16, w->at); wr32(r + 28, nw[i].n); wr32(r + 32, 0xBAADF00D); aw(w, nw[i].b, nw[i].n); }
  uint64_t nt = w->at; for (int i = 0, ad = -1; i < n; i++) { const char *f; if (i < a->n) f = a->e[i].n; else { ad++; while (c[ad].hit >= 0) ad++; f = c[ad].name; } size_t l = strlen(f); uint8_t z[2] = { l, l >> 8 }; sbn(&nm, (char *)z, 2); for (size_t q = 0; q < l; q++) { char ch = i < a->n && memchr(f, '\\', l) ? f[q] : f[q] == '/' ? '\\' : f[q]; sbn(&nm, &ch, 1); } } aw(w, nm.s, nm.n); free(nm.s);
  memcpy(t, "BTDX", 4); wr32(t + 4, a->h[1]); memcpy(t + 8, "GNRL", 4); wr32(t + 12, n); wr64(t + 16, nt); int rc = !w->bad && pwrite(w->fd, t, 24 + 36ull * n, 0) == (ssize_t)(24 + 36ull * n) ? 0 : -1; free(t); return rc;
}
typedef struct { uint32_t h; int old, chg; } ffile_; static int cmpff(const void *x, const void *y) { uint32_t a = ((ffile_ *)x)->h, b = ((ffile_ *)y)->h; return a < b ? -1 : a > b; }
static int fat_put(arc *a, achg *c, int nc, anew *nw, const int *who, awr *w, const char *out) {
  int n = 0; ffile_ *v = malloc((a->n + nc) * sizeof *v); for (int i = 0; i < a->n; i++) v[n++] = (ffile_){ strtoul(a->e[i].n + 1, 0, 16), i, who[i] }; for (int i = 0; i < nc; i++) if (c[i].hit < 0) v[n++] = (ffile_){ c[i].name[0] == '#' ? (uint32_t)strtoul(c[i].name + 1, 0, 16) : dunia_id(c[i].name), -1, i }; qsort(v, n, sizeof *v, cmpff);
  char d[P]; size_t ol = strlen(out); snprintf(d, sizeof d, "%.*s%s", (int)(ol - 3), out, isupper((uint8_t)out[ol - 3]) ? "DAT" : "dat"); unlink(d); awr q = { open(d, O_WRONLY | O_CREAT | O_TRUNC, 0777), 0, 0 }; if (q.fd < 0) { free(v); return -1; } uint8_t h[16]; memcpy(h, "3TAF", 4); wr32(h + 4, a->h[1]); wr32(h + 8, a->h[2]); wr32(h + 12, n); aw(w, h, 16);
  for (int i = 0; i < n; i++) { uint64_t st = v[i].chg >= 0 ? nw[v[i].chg].n : a->e[v[i].old].st; uint32_t fl = v[i].chg >= 0 ? 0 : a->e[v[i].old].a; if (st > 0x1fffffff) q.bad = 1; wr64(h, v[i].h | (uint64_t)fl << 32); wr64(h + 8, st | q.at << 29); aw(w, h, 16); if (v[i].chg >= 0) aw(&q, nw[v[i].chg].b, st); else acopy(&q, a->fdat, a->e[v[i].old].off, st); } wr32(h, 0); aw(w, h, 4); int bad = q.bad; if (close(q.fd)) bad = 1; free(v); if (bad) unlink(d); return bad || w->bad ? -1 : 0;
}
static int psarc_put(arc *a, achg *c, int nc, anew *nw, const int *who, awr *w, char *err, size_t en) {
  int add = 0, form = -1; for (int i = 0; i < nc; i++) add += c[i].hit < 0; uint32_t bs = a->h[3], wd = a->h[5]; const uint8_t *zt = a->toc + 32 + a->n * 30ull;
  if (add) { if (a->n > 1 && a->h[7]) for (int f = 0; f < 4 && form < 0; f++) { char t[P]; snprintf(t, sizeof t, "%s%s", f & 1 ? "/" : "", a->e[1].n); if (f & 2) for (char *s = t; *s; s++) *s = toupper((uint8_t)*s); uint8_t m[16]; md5mem((uint8_t *)t, strlen(t), m); if (!memcmp(m, a->toc + 32 + 30, 16)) form = f; } if (form < 0) { snprintf(err, en, "New files can't be added to this archive, only changed ones"); return -1; } }
  uint8_t *man = 0; size_t mn = 0; if (add) { uint8_t *o = arc_get(a, 0, &mn); if (!o) return -1; sb s = { 0 }; sbn(&s, (char *)o, mn); free(o); while (s.n && !s.s[s.n - 1]) s.n--; for (int i = 0; i < nc; i++) if (c[i].hit < 0) { if (s.n && s.s[s.n - 1] != '\n') sbs(&s, "\n"); if (form & 1) sbs(&s, "/"); sbs(&s, c[i].name); } man = (uint8_t *)s.s; mn = s.n; }
  int n = a->n + add; uint64_t blk = 0; for (int i = 0; i < a->n; i++) { uint64_t z = !i && man ? mn : who[i] >= 0 ? nw[who[i]].n : a->e[i].sz; blk += (z + bs - 1) / bs; } for (int i = 0; i < nc; i++) if (c[i].hit < 0) blk += (nw[i].n + bs - 1) / bs; size_t tn = 32 + 30ull * n + blk * wd; uint8_t *t = calloc(1, tn); if (!t) { free(man); return -1; } memcpy(t, a->toc, 32); wrbe(t + 12, tn, 4); wrbe(t + 20, n, 4); apad(w, tn); uint64_t zi = 0; uint8_t *zo = t + 32 + 30ull * n; int k = 0;
  for (int i = 0; i < n; i++) { uint8_t *r = t + 32 + 30ull * i; const uint8_t *src = 0; uint64_t z = 0; if (i < a->n) { memcpy(r, a->toc + 32 + 30ull * i, 16); if (!i && man) { src = man; z = mn; } else if (who[i] >= 0) { src = nw[who[i]].b; z = nw[who[i]].n; } else z = a->e[i].sz; } else { while (c[k].hit >= 0) k++; char q[P]; snprintf(q, sizeof q, "%s%s", form & 1 ? "/" : "", c[k].name); if (form & 2) for (char *s = q; *s; s++) *s = toupper((uint8_t)*s); md5mem((uint8_t *)q, strlen(q), r); src = nw[k].b; z = nw[k].n; k++; }
    wrbe(r + 16, zi, 4); wrbe(r + 20, z, 5); wrbe(r + 25, w->at, 5); uint64_t nb = (z + bs - 1) / bs; if (src || !z) { for (uint64_t q = 0; q < nb; q++) { uint64_t l = z - q * bs; wrbe(zo + zi++ * wd, l >= bs ? 0 : l, wd); } if (z) aw(w, src, z); } else { memcpy(zo + zi * wd, zt + (size_t)a->e[i].a * wd, nb * wd); zi += nb; acopy(w, a->fd, a->base + a->e[i].off, a->e[i].st); } }
  int rc = !w->bad && pwrite(w->fd, t, tn, 0) == (ssize_t)tn ? 0 : -1; free(t); free(man); return rc;
}
static int zip_put(arc *a, achg *c, int nc, anew *nw, const int *who, awr *w) {
  sb cd = { 0 }; int n = 0; for (int i = 0; i < a->n + nc; i++) { int ch = i < a->n ? who[i] : i - a->n; if (i >= a->n && c[ch].hit >= 0) continue; const uint8_t *o = i < a->n ? a->toc + a->e[i].a : 0; const char *nm = o ? 0 : c[ch].name; int nl = o ? o[28] | o[29] << 8 : (int)strlen(nm); uint8_t h[46] = { 0 }; if (o) memcpy(h, o, 46); else { wr32(h, 0x02014b50); h[4] = h[6] = 20; h[14] = 0x21; h[28] = nl; h[29] = nl >> 8; }
    if (ch >= 0) { h[8] &= ~9; h[10] = nw[ch].cmp ? 8 : 0; h[11] = 0; wr32(h + 16, nw[ch].a); wr32(h + 20, nw[ch].n); wr32(h + 24, nw[ch].raw); } int xl = o ? h[30] | h[31] << 8 : 0, cl = o ? h[32] | h[33] << 8 : 0; uint32_t at = w->at; if (w->at > 0xfffffff0u) { w->bad = 1; break; } wr32(h + 42, at); uint8_t l[30] = { 0 }; wr32(l, 0x04034b50); memcpy(l + 4, h + 6, 22); l[6] &= ~8; wr32(l + 14, rd32(h + 16)); wr32(l + 18, rd32(h + 20)); wr32(l + 22, rd32(h + 24)); l[26] = nl; l[27] = nl >> 8; l[28] = l[29] = 0; aw(w, l, 30); h[8] &= ~8; aw(w, o ? (const void *)(o + 46) : nm, nl); if (ch >= 0) aw(w, nw[ch].b, nw[ch].n); else acopy(w, a->fd, a->base + a->e[i].off, a->e[i].st); sbn(&cd, (char *)h, 46); sbn(&cd, o ? (const char *)o + 46 : nm, nl + xl + cl); n++; }
  uint32_t at = w->at; uint8_t e[22] = { 0 }; wr32(e, 0x06054b50); e[8] = e[10] = n; e[9] = e[11] = n >> 8; wr32(e + 12, cd.n); wr32(e + 16, at); if (cd.n) aw(w, cd.s, cd.n); aw(w, e, 22); free(cd.s); return w->bad || n > 65534 ? -1 : 0;
}
static int pack_put(arc *a, achg *c, int nc, anew *nw, const int *who, awr *w) { sb d = { 0 }; apad(w, 12); for (int i = 0; i < a->n + nc; i++) { int ch = i < a->n ? who[i] : i - a->n; if (i >= a->n && c[ch].hit >= 0) continue; uint8_t r[64] = { 0 }; const char *nm = i < a->n ? a->e[i].n : c[ch].name; if (strlen(nm) > 55) { w->bad = 1; break; } memcpy(r, nm, strlen(nm)); wr32(r + 56, w->at); wr32(r + 60, ch >= 0 ? nw[ch].n : a->e[i].st); if (ch >= 0) aw(w, nw[ch].b, nw[ch].n); else acopy(w, a->fd, a->base + a->e[i].off, a->e[i].st); sbn(&d, (char *)r, 64); } uint8_t h[12]; memcpy(h, "PACK", 4); wr32(h + 4, w->at); wr32(h + 8, d.n); if (d.n) aw(w, d.s, d.n); free(d.s); return w->bad || pwrite(w->fd, h, 12, 0) != 12 ? -1 : 0; }

/* Write `out`: this archive with the changes in it. "a.rpf/b/c.txt" goes into the archive a.rpf stored inside this one. */
static int arc_put(arc *a, achg *c, int nc, const char *out, char *err, size_t en) {
  int rc = -1, *who = malloc((a->n + 1) * sizeof(int)), m = 0; achg *t = calloc(nc + 1, sizeof *t); anew *nw = calloc(nc + 1, sizeof *nw); char *done = calloc(nc + 1, 1); int tn = 0; err[0] = 0; if (!who || !t || !nw || !done) goto end; for (int i = 0; i < a->n; i++) who[i] = -1;
  if (a->kind == A_RPF || a->kind == A_ZIP || a->kind == A_PSARC || a->kind == A_PACK || a->kind == A_BSA || a->kind == A_BA2) for (int i = 0; i < nc; i++) { if (done[i]) continue;   /* inner archives first */
      int in_ = -1; size_t il = 0; for (const char *s = c[i].name; (s = strchr(s, '/')); s++) { char q[P]; snprintf(q, sizeof q, "%.*s", (int)(s - c[i].name), c[i].name); int f = arc_find(a, q); if (f >= 0 && nested_kind(a, f)) { in_ = f; il = s - c[i].name; break; } } if (in_ < 0) continue;
      achg *sub = calloc(nc, sizeof *sub); int sn = 0; for (int k = i; k < nc; k++) if (!done[k] && !strncasecmp(c[k].name, a->e[in_].n, il) && c[k].name[il] == '/') { sub[sn] = c[k]; sub[sn++].name = c[k].name + il + 1; done[k] = 1; } arc s; char tp[P]; snprintf(tp, sizeof tp, "%.1000s.in%d", out, m); int bad = arc_sub(a, in_, &s, err, en); if (!bad) { bad = arc_put(&s, sub, sn, tp, err, en); arc_close(&s); } free(sub); if (bad) { unlink(tp); goto end; }
      nw[tn].fd = open(tp, O_RDONLY); snprintf(nw[tn].tmp, P, "%s", tp); nw[tn].n = nw[tn].raw = lseek(nw[tn].fd, 0, SEEK_END); nw[tn].a = nw[tn].n; t[tn].name = a->e[in_].n; t[tn].hit = in_; who[in_] = tn; tn++; m++; }
  for (int i = 0; i < nc; i++) { if (done[i]) continue; char id[16]; const char *nm = c[i].name; if ((a->kind == A_FAT || a->kind == A_ZDIR) && nm[0] != '#') { snprintf(id, sizeof id, "#%08x", a->kind == A_ZDIR ? zd_id(nm) : dunia_id(nm)); nm = id; } int h = arc_find(a, nm); if (h >= 0 && who[h] >= 0) continue; anew *q = &nw[tn]; size_t n; uint8_t *b; if (achg_load(&c[i], &b, &n)) { snprintf(err, en, "Couldn't read %.100s", c[i].name); goto end; } q->fd = -1; q->b = b; q->n = q->raw = n; t[tn] = c[i]; t[tn].hit = h; if (h >= 0) who[h] = tn; else for (int k = 0; k < tn; k++) if (t[k].hit < 0 && !cmp_path(t[k].name, c[i].name)) { free(b); q->b = 0; h = -2; break; } if (h == -2) continue; const aent *e = h >= 0 ? &a->e[h] : 0; tn++;
    if (a->kind == A_RPF) { if (n > 16 && !memcmp(b, "RSC7", 4)) { q->res = 1; q->a = rd32(b + 8); q->b2 = rd32(b + 12); size_t z = rpf_pages(q->a) + rpf_pages(q->b2); uint8_t *x = malloc(z + 1); int raw = x && n - 16 == z; if (raw) { size_t cn; uint8_t *cp = defl(b + 16, z, &cn, -15); if (cp) { free(b); q->b = b = malloc(cn + 16); memset(b, 0, 16); memcpy(b + 16, cp, cn); free(cp); n = cn + 16; } } else if (!x || unz(b + 16, n - 16, x, z, -15)) { free(x); snprintf(err, en, "%.100s isn't a file this archive can hold", c[i].name); goto end; } free(x); if (n >= 0xffffff) { b[7] = n; b[14] = n >> 8; b[5] = n >> 16; b[2] = n >> 24; } q->n = n; }
      else { if (e && e->res) { snprintf(err, en, "%.100s isn't in the form this archive needs", c[i].name); goto end; } uint8_t mg[16] = { 0 }; memcpy(mg, b, n < 16 ? n : 16); q->a = n; if ((e ? e->cmp : 1) && n && !arc_kind(mg, c[i].name)) { size_t cn; uint8_t *cp = defl(b, n, &cn, -15); if (cp && cn < 0xffffff) { free(b); q->b = cp; q->n = cn; q->cmp = 1; } else free(cp); } if (e && e->enc && a->enc && a->enc != 0x4e45504f) { aes_run(a->keyed && a->ks->ht ? rpf_key(a, e->n, n) : a->key, q->b, q->n, 1); q->enc = 1; q->b2 = e->b; } } }
    else if (a->kind == A_ZIP) { q->a = crc32(0, b, n); if (e ? e->cmp : 1) { size_t cn; uint8_t *cp = defl(b, n, &cn, -15); if (cp) { free(b); q->b = cp; q->n = cn; q->cmp = 1; } } } }
  { char tp[P]; snprintf(tp, sizeof tp, "%.1010s.part", out); awr w = { open(tp, O_RDWR | O_CREAT | O_TRUNC, 0777), 0, 0 }; if (w.fd < 0) { snprintf(err, en, "Couldn't write the archive"); goto end; }
    switch (a->kind) { case A_RPF: rc = rpf_put(a, t, tn, nw, who, &w, err, en); break; case A_RPF3: rc = rpf3_put(a, t, tn, nw, who, &w, err, en); break; case A_BSA: rc = bsa_put(a, t, tn, nw, who, &w); break; case A_BA2: rc = ba2_put(a, t, tn, nw, who, &w); break; case A_FAT: rc = fat_put(a, t, tn, nw, who, &w, out); break; case A_PSARC: rc = psarc_put(a, t, tn, nw, who, &w, err, en); break; case A_ZIP: rc = zip_put(a, t, tn, nw, who, &w); break; case A_PACK: rc = pack_put(a, t, tn, nw, who, &w); break; case A_ZDIR: rc = zdir_put(a, t, tn, nw, who, &w, out, err, en); break; case A_IMG: rc = img_put(a, t, tn, nw, who, &w, err, en); break; case A_ISO: rc = iso_put(a, t, tn, nw, who, &w, err, en); break; }
    if (close(w.fd) || w.bad) rc = -1; if (!rc && rename(tp, out)) rc = -1; if (rc) { unlink(tp); if (!err[0]) snprintf(err, en, "Couldn't write the archive. Is there enough free space?"); } }
end: for (int i = 0; i < nc; i++) { free(nw ? nw[i].b : 0); if (nw && nw[i].tmp[0]) { close(nw[i].fd); unlink(nw[i].tmp); } } free(nw); free(t); free(who); free(done); return rc;
}
/* every file in it, inner archives included, as folder-like paths */
typedef int (*arc_fn)(arc *a, int i, const char *path, void *u);
static int arc_each(arc *a, const char *pre, arc_fn f, void *u, int depth) {
  for (int i = 0; i < a->n; i++) { char p[P]; if (snprintf(p, sizeof p, "%s/%s", pre, a->e[i].n) >= (int)sizeof p) continue; if (depth < 4 && nested_kind(a, i)) { arc s; char err[120]; if (!arc_sub(a, i, &s, err, sizeof err)) { int r = arc_each(&s, p, f, u, depth + 1); arc_close(&s); if (r) return r; continue; } } int r = f(a, i, p, u); if (r) return r; } return 0;
}

/* put md5 of a file in o; both sites publish it */
static void md5_block(uint32_t h[4], const uint8_t *p) {
  static uint32_t K[64]; static const uint8_t R[16] = { 7,12,17,22, 5,9,14,20, 4,11,16,23, 6,10,15,21 }; if (!K[63]) for (int i = 0; i < 64; i++) K[i] = (uint32_t)(fabs(sin(i + 1)) * 4294967296.0);
  uint32_t a = h[0], b = h[1], c = h[2], d = h[3], w[16]; for (int i = 0; i < 16; i++) w[i] = p[4 * i] | p[4 * i + 1] << 8 | p[4 * i + 2] << 16 | (uint32_t)p[4 * i + 3] << 24;
  for (int i = 0; i < 64; i++) { uint32_t f; int g; if (i < 16) { f = (b & c) | (~b & d); g = i; } else if (i < 32) { f = (d & b) | (~d & c); g = (5 * i + 1) & 15; } else if (i < 48) { f = b ^ c ^ d; g = (3 * i + 5) & 15; } else { f = c ^ (b | ~d); g = 7 * i & 15; } f += a + K[i] + w[g]; a = d; d = c; c = b; int r = R[(i / 16) * 4 + (i & 3)]; b += f << r | f >> (32 - r); }
  h[0] += a; h[1] += b; h[2] += c; h[3] += d;
}
static int md5file(const char *p, char o[33]) {
  o[0] = 0; FILE *f = fopen(p, "rb"); if (!f) return -1; uint32_t h[4] = { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476 }; uint8_t *b = malloc(1 << 18), t[128] = { 0 }; uint64_t all = 0; size_t n = 0, k; if (!b) { fclose(f); return -1; }
  for (;;) { n = 0; while (n < (1 << 18) && (k = fread(b + n, 1, (1 << 18) - n, f))) n += k; all += n; size_t full = n / 64 * 64; for (size_t i = 0; i < full; i += 64) md5_block(h, b + i); if (n < (1 << 18)) { size_t r = n - full, z = r < 56 ? 64 : 128; memcpy(t, b + full, r); t[r] = 0x80; for (int i = 0; i < 8; i++) t[z - 8 + i] = (uint8_t)(all * 8 >> 8 * i); md5_block(h, t); if (z == 128) md5_block(h, t + 64); break; } }
  int bad = ferror(f); fclose(f); free(b); if (bad) return -1; for (int i = 0; i < 16; i++) sprintf(o + 2 * i, "%02x", h[i / 4] >> 8 * (i & 3) & 255); return 0;
}
static void md5mem(const uint8_t *d, size_t n, uint8_t o[16]) { uint32_t h[4] = { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476 }; uint8_t t[128] = { 0 }; size_t full = n / 64 * 64, r = n - full, z = r < 56 ? 64 : 128; for (size_t i = 0; i < full; i += 64) md5_block(h, d + i); memcpy(t, d + full, r); t[r] = 0x80; for (int i = 0; i < 8; i++) t[z - 8 + i] = (uint8_t)((uint64_t)n * 8 >> 8 * i); md5_block(h, t); if (z == 128) md5_block(h, t + 64); for (int i = 0; i < 16; i++) o[i] = h[i / 4] >> 8 * (i & 3); }

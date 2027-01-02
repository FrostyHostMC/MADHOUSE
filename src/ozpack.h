/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Packs one block (up to 128 KB) so that a game's Oodle can open it: Kraken's layout, with a plain match search and its byte lists stored
 * as they are. Textures with large even areas are many times bigger without it. Written against ooz (ooz/kraken.cpp), which reads it back */
#pragma once
typedef struct { uint8_t *o; size_t n, cap; uint64_t a; int k; } ozb;
static void oz_bits(ozb *b, uint32_t v, int n) { while (n > 0) { int t = n > 16 ? 16 : n; b->a = b->a << t | (v >> (n - t) & ((1u << t) - 1)); b->k += t; n -= t; while (b->k >= 8) { if (b->n < b->cap) b->o[b->n] = (uint8_t)(b->a >> (b->k - 8)); b->n++; b->k -= 8; } } }
static void oz_end(ozb *b) { if (b->k) oz_bits(b, 0, 8 - b->k); }
static int oz_top(uint32_t v) { int n = 0; while (v >>= 1) n++; return n; }
static size_t oz_list(uint8_t *o, size_t at, size_t cap, const uint8_t *s, size_t n) { if (at + 3 + n > cap) return 0; o[at] = (uint8_t)(n >> 16); o[at + 1] = (uint8_t)(n >> 8); o[at + 2] = (uint8_t)n; memcpy(o + at + 3, s, n); return at + 3 + n; }
typedef struct { int32_t h[1 << 14]; uint8_t lit[1 << 17], cmd[1 << 16], of[1 << 16], ln[1 << 15], ba[1 << 18], bb[1 << 18]; uint32_t ofx[1 << 16], big[512]; } ozw;
/* packed size, or 0 when packing doesn't help. o needs room for n bytes */
static size_t oz_pack(ozw *w, const uint8_t *s, size_t n, uint8_t *o) {
  if (n < 64 || n > 1 << 17) return 0; size_t i; for (i = 1; i < n && s[i] == s[0]; i++) {} o[0] = 0x8C; o[1] = 6; if (i == n) { o[2] = 7; o[3] = o[4] = 0xFF; o[5] = s[0]; return 6; }
  memset(w->h, -1, sizeof w->h); size_t nl = 0, nc = 0, no = 0, nn = 0, nb = 0, lit = 8, end = n - 16; uint32_t rep[3] = { 8, 8, 8 };
#define OZH(p) ({ uint32_t v_; memcpy(&v_, s + (p), 4); (v_ * 2654435761u) >> 18; })
  for (i = 8; i + 8 < end;) { size_t ml = 0; uint32_t md = 0; int mi = 3; for (int r = 0; r < 3; r++) { if (rep[r] > i) continue; size_t l = 0; const uint8_t *q = s + i - rep[r]; while (i + l < end && q[l] == s[i + l]) l++; if (l >= 3 && l > ml) { ml = l; mi = r; md = rep[r]; } }
    uint32_t h = OZH(i); int32_t c = w->h[h]; w->h[h] = (int32_t)i; if (c >= 0 && i - (size_t)c >= 8) { size_t l = 0; const uint8_t *q = s + c; while (i + l < end && q[l] == s[i + l]) l++; if (l >= 5 && l > ml + 2) { ml = l; mi = 3; md = (uint32_t)(i - (size_t)c); for (int r = 0; r < 3; r++) if (rep[r] == md) mi = r; } }
    if (!ml) { i++; continue; } if (nc == sizeof w->cmd || nn + 2 > (n >> 2) || nn + 2 > sizeof w->ln || nb + 2 > 512) return 0;
    size_t ll = i - lit; memcpy(w->lit + nl, s + lit, ll); nl += ll; uint8_t cm = (uint8_t)(mi << 6); if (ll < 3) cm |= (uint8_t)ll; else { cm |= 3; if (ll - 3 < 255) w->ln[nn++] = (uint8_t)(ll - 3); else { w->ln[nn++] = 255; w->big[nb++] = (uint32_t)(ll - 3 - 255); } }
    if (ml <= 16) cm |= (uint8_t)((ml - 2) << 2); else { cm |= 15 << 2; size_t x = ml - 17; if (x < 255) w->ln[nn++] = (uint8_t)x; else { w->ln[nn++] = 255; w->big[nb++] = (uint32_t)(x - 255); } }
    w->cmd[nc++] = cm; if (mi == 3) { uint32_t d = md + 248, t = d >> 4; int k = oz_top(t); w->of[no] = (uint8_t)((k - 4) << 4 | (d & 15)); w->ofx[no++] = t; rep[2] = rep[1]; rep[1] = rep[0]; rep[0] = md; } else { for (int r = mi; r > 0; r--) rep[r] = rep[r - 1]; rep[0] = md; }
    size_t to = i + ml; for (size_t j = i + 1; j < to && j + 8 < end; j += ml > 64 ? 16 : 1) w->h[OZH(j)] = (int32_t)j; i = lit = to; }
  size_t ll = n - lit; memcpy(w->lit + nl, s + lit, ll); nl += ll; if (!nc) return 0;
  ozb a = { w->ba, 0, sizeof w->ba, 0, 0 }, b = { w->bb, 0, sizeof w->bb, 0, 0 }; { uint32_t c = (uint32_t)nb + 1; int k = oz_top(c); oz_bits(&b, 0, k); oz_bits(&b, c, k + 1); }
  for (size_t j = 0; j < no; j++) { int k = (w->of[j] >> 4) + 4; oz_bits(j & 1 ? &b : &a, w->ofx[j] & ((1u << k) - 1), k); }
  for (size_t j = 0; j < nb; j++) { uint32_t v = w->big[j] + 64; int k = oz_top(v) - 6; oz_bits(j & 1 ? &b : &a, 0, k); oz_bits(j & 1 ? &b : &a, v, k + 7); }
  oz_end(&a); oz_end(&b); size_t at = 8, cap = n - 1; memcpy(o + at, s, 8); at += 8; if (at + 12 + nl + nc + no + nn + a.n + b.n > cap) return 0;
  if (!(at = oz_list(o, at, cap, w->lit, nl)) || !(at = oz_list(o, at, cap, w->cmd, nc)) || !(at = oz_list(o, at, cap, w->of, no)) || !(at = oz_list(o, at, cap, w->ln, nn))) return 0;
  memcpy(o + at, w->ba, a.n); at += a.n; for (size_t j = 0; j < b.n; j++) o[at + j] = w->bb[b.n - 1 - j]; at += b.n;
  uint32_t ch = (uint32_t)(at - 8) | 1u << 19 | 1u << 23, q = (uint32_t)(at - 5 - 1); o[2] = (uint8_t)(q >> 16); o[3] = (uint8_t)(q >> 8); o[4] = (uint8_t)q; o[5] = (uint8_t)(ch >> 16); o[6] = (uint8_t)(ch >> 8); o[7] = (uint8_t)ch; return at;
#undef OZH
}

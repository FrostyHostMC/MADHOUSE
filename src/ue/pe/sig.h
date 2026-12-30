/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* What a function takes, read from its own code: which of its places it reads before writing, and whether as a whole number or as a
 * fraction. Windows and the consoles pass those in different registers, so whoever joins the two has to know. Two bits for each of
 * the first eight: 0 not seen, 1 number or address, 2 fraction. */
#pragma once
#include "../hookcode.h"
typedef const uint8_t *(*sig_read)(void *u, uint64_t va, int n);      /* n bytes of code at va, or 0 */
static int sig_kind(unsigned s, int i) { return i < 8 ? s >> (i * 2) & 3 : 0; }
static void sig_put(unsigned *s, int i, int k) { if (i >= 0 && i < 8 && !sig_kind(*s, i)) *s |= (unsigned)k << (i * 2); }
/* one instruction's register use. rd, wr: whole-number registers (bit n); xr, xw: fraction registers */
typedef struct { unsigned rd, wr, xr, xw; int mb, mdisp, mload, mx; } sig_use;     /* mb: base register of its memory place, -1 none; mload: reads it; mx: as a fraction */
static void sig_uses(const uint8_t *p, const hk_ins *x, sig_use *u) {
  memset(u, 0, sizeof *u); u->mb = -1; int rex = x->rex >= 0 ? p[x->rex] : 0, R = rex & 4 ? 8 : 0, X = rex & 2 ? 8 : 0, B = rex & 1 ? 8 : 0, op = x->op, vv = -1; int p66 = 0, rep = 0; for (int i = 0; i < 4 && i < x->len; i++) { if (p[i] == 0x66) p66 = 1; else if (p[i] == 0xF2 || p[i] == 0xF3) rep = 1; else break; }
  if (x->vex >= 0) { const uint8_t *v = p + x->vex; if (v[0] == 0xC5) { R = v[1] & 0x80 ? 0 : 8; vv = ~(v[1] >> 3) & 15; rep = (v[1] & 3) > 1; p66 = (v[1] & 3) == 1; } else { R = v[1] & 0x80 ? 0 : 8; X = v[1] & 0x40 ? 0 : 8; B = v[1] & 0x20 ? 0 : 8; vv = ~(v[2] >> 3) & 15; rep = (v[2] & 3) > 1; p66 = (v[2] & 3) == 1; } }
  if (!x->map && op >= 0x50 && op < 0x58) { u->wr |= 0; return; }                    /* saving a register isn't using it */
  if (!x->map && op >= 0x58 && op < 0x60) { u->wr |= 1u << ((op & 7) | B); return; }
  if (!x->map && op >= 0xB8 && op < 0xC0) { u->wr |= 1u << ((op & 7) | B); return; }
  if (x->modrm < 0) { if (!x->map && (op == 0xA4 || op == 0xA5)) u->rd |= 1 << 6 | 1 << 7 | (rep ? 2 : 0); else if (!x->map && (op == 0xAA || op == 0xAB)) u->rd |= 1 << 7 | 1 | (rep ? 2 : 0); else if (!x->map && op == 0x99) { u->rd |= 1; u->wr |= 4; } return; }
  int m = p[x->modrm], md = m >> 6, rg = (m >> 3 & 7) | R, rm = (m & 7), mem = md != 3, fx = 0, fxrm = 0;      /* fx: reg is a fraction register; fxrm: so is the other side */
  if (mem) { int i = x->modrm + 1; if (rm == 4) { int s = p[i++], b = s & 7, ix = (s >> 3 & 7) | X; if (ix != 4) u->rd |= 1u << ix; if (!md && b == 5) ; else { u->mb = b | B; u->rd |= 1u << (b | B); } } else if (!md && rm == 5) ; else { u->mb = rm | B; u->rd |= 1u << (rm | B); }
    if (md == 1) u->mdisp = (int8_t)p[i]; else if (md == 2) memcpy(&u->mdisp, p + i, 4); }
  rm |= B; int wr = 0, rd = 1, rmw = 0, rmr = 1;                                     /* does it write/read reg, write/read the other side */
  if (x->map == 1) {
    if (op == 0x10 || op == 0x12 || op == 0x16 || op == 0x28 || op == 0x6F) { fx = fxrm = 1; wr = 1; rd = 0; } else if (op == 0x11 || op == 0x13 || op == 0x17 || op == 0x29 || op == 0x7F || op == 0xD6 || op == 0x2B || op == 0xE7) { fx = fxrm = 1; rmw = 1; rmr = 0; }
    else if (op == 0x2A) { fx = 1; wr = 1; rd = 0; } else if (op == 0x2C || op == 0x2D) { fxrm = 1; wr = 1; rd = 0; } else if (op == 0x2E || op == 0x2F) { fx = fxrm = 1; } else if (op == 0x6E) { fx = 1; wr = 1; rd = 0; } else if (op == 0x7E) { fx = 1; if (rep) { fxrm = 1; wr = 1; rd = 0; } else { rmw = 1; rmr = 0; } }
    else if (op == 0x50 || op == 0xD7) { fxrm = 1; wr = 1; rd = 0; } else if (op == 0x57 || op == 0xEF) { fx = fxrm = 1; wr = 1; if (!mem && rm == rg) { u->xw |= 1u << rg; return; } } else if ((op >= 0x51 && op <= 0x6D) || op == 0x70 || (op >= 0x74 && op <= 0x76) || op == 0xC2 || op == 0xC6 || (op >= 0xD0 && op <= 0xFE)) { fx = fxrm = 1; wr = 1; rd = op != 0x51 && op != 0x5A && op != 0x5B && op != 0x70 && op != 0xE6; }
    else if (op >= 0x40 && op < 0x50) wr = 1; else if (op >= 0x90 && op < 0xA0) { rd = 0; rmr = 0; rmw = 1; } else if (op == 0xAF) wr = 1; else if (op == 0xB6 || op == 0xB7 || op == 0xBE || op == 0xBF || op == 0xBC || op == 0xBD || op == 0xB8) { wr = 1; rd = 0; } else if (op == 0x1F || op == 0x18 || op == 0x0D || op == 0x1E) return; else if (op == 0xBA || op == 0x00 || op == 0x01 || op == 0xAE || op == 0xC7) rd = 0;
  } else if (x->map > 1) { fx = fxrm = 1; wr = 1; if (x->vex < 0 && x->map == 2 && op >= 0xF0) fx = fxrm = 0; }
  else if (op < 0x40) { int k = op & 7, cmp = (op & 0x38) == 0x38; if (k < 2) rmw = !cmp; else wr = !cmp; if ((op & 0x38) == 0x30 && !mem && rm == rg) { u->wr |= 1u << rg; return; } }
  else if (op == 0x63) { wr = 1; rd = 0; } else if (op == 0x69 || op == 0x6B) { wr = 1; rd = 0; } else if (op == 0x80 || op == 0x81 || op == 0x83) { rd = 0; rmw = (m >> 3 & 7) != 7; } else if (op == 0x84 || op == 0x85) ; else if (op == 0x86 || op == 0x87) wr = rmw = 1; else if (op == 0x88 || op == 0x89) { rmr = 0; rmw = 1; } else if (op == 0x8A || op == 0x8B) { wr = 1; rd = 0; } else if (op == 0x8D) { wr = 1; rd = 0; rmr = 0; }
  else if (op == 0xC6 || op == 0xC7) { rd = 0; rmr = 0; rmw = 1; } else if (op == 0xC0 || op == 0xC1 || (op >= 0xD0 && op < 0xD4)) { rd = 0; rmw = 1; } else if (op == 0xF6 || op == 0xF7) { rd = 0; } else if (op == 0xFE || op == 0xFF) rd = 0; else rd = 0;
  if (rd) { if (fx) u->xr |= 1u << rg; else u->rd |= 1u << rg; } if (wr) { if (fx) u->xw |= 1u << rg; else u->wr |= 1u << rg; }
  if (!mem) { if (rmr) { if (fxrm) u->xr |= 1u << rm; else u->rd |= 1u << rm; } if (rmw) { if (fxrm) u->xw |= 1u << rm; else u->wr |= 1u << rm; } } else { u->mload = rmr; u->mx = fxrm || (fx && x->map == 1 && (op == 0x2E || op == 0x2F)); }
  if (vv >= 0 && x->vex >= 0 && (wr || x->map > 1) && !(x->map == 1 && (op == 0x28 || op == 0x6F || op == 0x29 || op == 0x7F || ((op == 0x10 || op == 0x11) && mem)))) u->xr |= 1u << vv; (void)p66;
}
/* win: the Windows way. For the console way the answer says i for the whole numbers first, then the fractions, since their order
 * among each other isn't visible there. deep: how many calls to follow for things only handed on. */
static unsigned sig_of(sig_read rd, void *u, uint64_t va, int win, int deep) {
  static const uint8_t WI[4] = { 1, 2, 8, 9 }, SI[6] = { 7, 6, 2, 1, 8, 9 }; unsigned s = 0, sf = 0, wr = 0, xw = 0; int sp = 0, al[16], n = 0, jumps = 0; for (int i = 0; i < 16; i++) al[i] = 1 << 20; al[4] = 0;   /* al: registers that hold the stack's place on entry, plus this much */
  for (uint64_t at = va; n < 160; n++) { const uint8_t *p = rd(u, at, 16); hk_ins x; if (!p || hk_dec(p, &x) < 0) break; sig_use q; sig_uses(p, &x, &q); int op = x.op, m = x.modrm >= 0 ? p[x.modrm] : 0, rex = x.rex >= 0 ? p[x.rex] : 0;
    unsigned r = q.rd & ~wr, f = q.xr & ~xw; if (win) { for (int i = 0; i < 4; i++) { if (r >> WI[i] & 1) sig_put(&s, i, 1); if (f >> i & 1) sig_put(&s, i, 2); } if (q.mb >= 0 && q.mload && al[q.mb] < 1 << 20) { int o = al[q.mb] + q.mdisp; if (o >= 0x28 && o < 0x48 && !(o & 7)) sig_put(&s, (o - 8) / 8, q.mx ? 2 : 1); } }
    else { for (int i = 0; i < 6; i++) if (r >> SI[i] & 1) for (int k = 0; k <= i; k++) sig_put(&s, k, 1); for (int i = 0; i < 8; i++) if (f >> i & 1) sf |= (2u << i) - 1; }
    /* follow the stack */
    if (!x.map && op >= 0x50 && op < 0x58) { sp -= 8; al[4] = sp; } else if (!x.map && op == 0x83 && m == 0xEC && (rex & 8)) { sp -= (int8_t)p[x.modrm + 1]; al[4] = sp; } else if (!x.map && op == 0x81 && m == 0xEC && (rex & 8)) { int32_t v; memcpy(&v, p + x.modrm + 1, 4); sp -= v; al[4] = sp; }
    else if (!x.map && (op == 0x8B || op == 0x89) && (m >> 6) == 3 && (rex & 8)) { int a = (m >> 3 & 7) | (rex & 4 ? 8 : 0), b = (m & 7) | (rex & 1 ? 8 : 0), to = op == 0x8B ? a : b, from = op == 0x8B ? b : a; al[to] = al[from]; } else if (!x.map && op == 0x8D && q.mb >= 0) { int to = (m >> 3 & 7) | (rex & 4 ? 8 : 0); al[to] = al[q.mb] < 1 << 20 && (m & 7) != 4 ? al[q.mb] + q.mdisp : (m & 7) == 4 && p[x.modrm + 1] == 0x24 && al[4] < 1 << 20 ? al[4] + q.mdisp : 1 << 20; } else for (int i = 0; i < 16; i++) if (q.wr >> i & 1 && i != 4) al[i] = 1 << 20;
    wr |= q.wr; xw |= q.xw; uint64_t nx = at + x.len;
    if (!x.map && (op == 0xE8 || op == 0xE9 || op == 0xEB)) { int64_t d = x.relsz == 1 ? (int8_t)p[x.rel] : 0; if (x.relsz == 4) { int32_t v; memcpy(&v, p + x.rel, 4); d = v; } uint64_t to = nx + d;
      if (op != 0xE8 && jumps++ < 6 && to > va - 64 && to - va < 4096) { at = to; continue; }
      if (deep > 0) { unsigned t = sig_of(rd, u, to, win, deep - 1); for (int i = 0; i < 8; i++) { int k = sig_kind(t, i); if (!k) continue; if (win) { if (i < 4 && (k == 1 ? !(wr >> WI[i] & 1) : !(xw >> i & 1))) sig_put(&s, i, k); } else if (k == 1 && i < 6 && !(wr >> SI[i] & 1)) sig_put(&s, i, 1); } } if (op != 0xE8) break; }
    int call = !x.map && (op == 0xE8 || (op == 0xFF && (m >> 3 & 7) == 2)); if (call) { wr |= 0xF07 | (win ? 0 : 0xC0); xw |= win ? 0x3F : 0xFFFF; if (!win && n > 40) break; at = nx; continue; }   /* what a call leaves behind isn't an argument any more, but those on the stack are */
    if (x.stop || (!x.map && op == 0xFF && (m >> 3 & 7) >= 2 && (m >> 3 & 7) < 6)) break; at = nx; }
  if (!win) { int k = 0; while (k < 8 && sig_kind(s, k)) k++; for (int i = 0; i < 8 && sf >> i & 1; i++) sig_put(&s, k++, 2); } return s;
}

/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Moves the first instructions of a function somewhere else, so a mod can stand in front of it. Understands x86-64 well enough
 * to know where each instruction ends and which ones point at something nearby; anything it isn't sure about, it refuses. */
#pragma once
#include <stdint.h>
#include <string.h>
typedef struct { int len, rip, rel, relsz, modrm, op, map, rex, vex, stop; } hk_ins;   /* offsets inside the instruction; rip: where its nearby address sits */
static int hk_dec(const uint8_t *p, hk_ins *x) {
  memset(x, 0, sizeof *x); x->rex = x->modrm = x->vex = -1; int i = 0, o16 = 0, w = 0, im = 0, mr = 0, map = 0;
  for (; i < 12; i++) { uint8_t b = p[i]; if (b == 0x66) o16 = 1; else if (!(b == 0xF2 || b == 0xF3 || b == 0x2E || b == 0x36 || b == 0x3E || b == 0x26 || b == 0x64 || b == 0x65 || b == 0xF0)) break; }
  if ((p[i] & 0xF0) == 0x40) { x->rex = i; w = p[i] >> 3 & 1; i++; }
  if (p[i] == 0xC5) { x->vex = i; map = 1; i += 2; } else if (p[i] == 0xC4) { x->vex = i; map = p[i + 1] & 31; i += 3; if (map < 1 || map > 3) return -1; }
  int op = p[i++]; if (x->vex < 0 && op == 0x0F) { map = 1; op = p[i++]; if (op == 0x38) { map = 2; op = p[i++]; } else if (op == 0x3A) { map = 3; op = p[i++]; } }
  int z = o16 ? 2 : 4;
  if (map == 2) mr = 1; else if (map == 3) mr = 1, im = 1;
  else if (map == 1) {
    if (op >= 0x80 && op <= 0x8F && x->vex < 0) { x->rel = i; x->relsz = 4; i += 4; goto done; }
    if (op == 0x05 || op == 0x07 || op == 0x34 || op == 0x35 || op == 0x0B || op == 0x24 || op == 0x26 || op == 0x36 || op == 0x39 || op == 0x3B) return -1;
    if (op == 0xA2 || op == 0x31 || op == 0x77 || (op >= 0xC8 && op <= 0xCF) || op == 0xA0 || op == 0xA1 || op == 0xA8 || op == 0xA9) mr = 0; else mr = 1;
    if ((op >= 0x70 && op <= 0x73) || op == 0xA4 || op == 0xAC || op == 0xBA || op == 0xC2 || (op >= 0xC4 && op <= 0xC6)) im = 1;
  } else {
    if (op < 0x40) { int k = op & 7; if (k < 4) mr = 1; else if (k == 4) im = 1; else if (k == 5) im = z; else return -1; }
    else if (op < 0x50) return -1; else if (op < 0x60) ;
    else if (op == 0x63) mr = 1; else if (op == 0x68) im = z; else if (op == 0x69) mr = 1, im = z; else if (op == 0x6A) im = 1; else if (op == 0x6B) mr = 1, im = 1; else if (op < 0x70) return -1;
    else if (op < 0x80) { x->rel = i; x->relsz = 1; i++; goto done; }
    else if (op == 0x80 || op == 0x83) mr = 1, im = 1; else if (op == 0x81) mr = 1, im = z; else if (op == 0x82) return -1; else if (op < 0x90) { mr = 1; if (op == 0x8F && (p[i] >> 3 & 7)) return -1; }
    else if (op < 0xA0) { if (op == 0x9A) return -1; } else if (op < 0xA4) return -1; else if (op == 0xA8) im = 1; else if (op == 0xA9) im = z; else if (op < 0xB0) ;
    else if (op < 0xB8) im = 1; else if (op < 0xC0) im = w ? 8 : z; else if (op < 0xC2) mr = 1, im = 1; else if (op == 0xC2) { im = 2; x->stop = 1; } else if (op == 0xC3) x->stop = 1;
    else if (op == 0xC6) mr = 1, im = 1; else if (op == 0xC7) mr = 1, im = z; else if (op == 0xC9) ; else if (op == 0xCC) x->stop = 1;
    else if (op >= 0xD0 && op < 0xD4) mr = 1; else if (op == 0xE8 || op == 0xE9) { x->rel = i; x->relsz = 4; i += 4; if (op == 0xE9) x->stop = 1; goto done; }
    else if (op == 0xEB) { x->rel = i; x->relsz = 1; i++; x->stop = 1; goto done; }
    else if (op == 0xF6 || op == 0xF7) { mr = 1; if ((p[i] >> 3 & 7) < 2) im = op == 0xF6 ? 1 : z; } else if (op == 0xFE) mr = 1; else if (op == 0xFF) { mr = 1; int r = p[i] >> 3 & 7; if (r == 4 || r == 5) x->stop = 1; } else return -1;
  }
  if (mr) { x->modrm = i; uint8_t m = p[i++]; int md = m >> 6, rm = m & 7; if (md != 3) { if (rm == 4) { uint8_t s = p[i++]; if (!md && (s & 7) == 5) i += 4; } else if (!md && rm == 5) { x->rip = i; i += 4; } if (md == 1) i++; else if (md == 2) i += 4; } }
  i += im;
done: x->op = op; x->map = map; x->len = i; return i > 15 ? -1 : i;
}
/* p: the function's bytes (n of them), at: where it lives, out/oat: the new place. Returns bytes moved (>= 14), or -1. */
static int hk_move(const uint8_t *p, int n, uint64_t at, uint8_t *out, int cap, uint64_t oat, int *used) {
#define PUT(...) do { const uint8_t q_[] = { __VA_ARGS__ }; if (o + (int)sizeof q_ > cap) return -1; memcpy(out + o, q_, sizeof q_); o += sizeof q_; } while (0)
#define P8(v) do { uint64_t v_ = (v); if (o + 8 > cap) return -1; memcpy(out + o, &v_, 8); o += 8; } while (0)
  int i = 0, o = 0, end = 0; hk_ins x; while (end < 14) { if (end + 16 > n || hk_dec(p + end, &x) < 0) return -1; end += x.len; if (x.stop && end < 14) { while (end < 14 && (p[end] == 0xCC || p[end] == 0x90)) end++; if (end < 14) return -1; } }
  /* a loop back into the part that moves can't be served from the new place */
  for (int k = end; k + 16 < n;) { if (hk_dec(p + k, &x) < 0) break; if (x.rel) { int64_t d = x.relsz == 1 ? (int8_t)p[k + x.rel] : (int64_t)*(const int32_t *)(p + k + x.rel); int64_t t = k + x.len + d; if (t > 0 && t < end) return -1; } k += x.len; }
  while (i < end) { if (hk_dec(p + i, &x) < 0) break; const uint8_t *q = p + i; if (i + x.len > end) break;
    if (x.rel) { int64_t d = x.relsz == 1 ? (int8_t)q[x.rel] : (int64_t)*(const int32_t *)(q + x.rel); int64_t t = i + x.len + d; if (t > 0 && t < end) return -1; uint64_t T = at + t;
      if (x.map == 1 || (x.op >= 0x70 && x.op < 0x80)) { PUT(0x70 | ((x.op & 15) ^ 1), 14, 0xFF, 0x25, 0, 0, 0, 0); P8(T); } else if (x.op == 0xE8) { PUT(0xFF, 0x15, 2, 0, 0, 0, 0xEB, 8); P8(T); } else { PUT(0xFF, 0x25, 0, 0, 0, 0); P8(T); } }
    else if (x.rip) { uint64_t T = at + i + x.len + (int64_t)*(const int32_t *)(q + x.rip); int64_t nd = (int64_t)(T - (oat + o + x.len));
      if (o + x.len > cap) return -1; if (nd >= -0x7FFFFFFFll && nd <= 0x7FFFFFFFll) { memcpy(out + o, q, x.len); int32_t v = (int32_t)nd; memcpy(out + o + x.rip, &v, 4); o += x.len; }
      else { int m = q[x.modrm], rg = m >> 3 & 7; if (!x.map && x.op == 0xFF && rg > 1) return -1; if (!x.map && x.op == 0x8F) return -1; int rs = rg == 3 ? 6 : 3; if (x.vex >= 0) { int vv = ~(q[x.vex + (q[x.vex] == 0xC5 ? 1 : 2)] >> 3) & 15; if (vv == rs) rs = rs == 3 ? 6 : rg == 7 ? 1 : 7; }
        PUT(0x48, 0x8D, 0x64, 0x24, 0x80, 0x50 | rs, 0x48, 0xB8 | rs); P8(T); uint8_t c[16]; memcpy(c, q, x.len); c[x.modrm] = (uint8_t)(rg << 3 | rs); memmove(c + x.rip, c + x.rip + 4, x.len - x.rip - 4); if (o + x.len > cap) return -1; memcpy(out + o, c, x.len - 4); o += x.len - 4; PUT(0x58 | rs, 0x48, 0x8D, 0xA4, 0x24, 0x80, 0, 0, 0); } }
    else { if (o + x.len > cap) return -1; memcpy(out + o, q, x.len); o += x.len; }
    i += x.len; }
  PUT(0xFF, 0x25, 0, 0, 0, 0); P8(at + end); *used = o; return end;
#undef PUT
#undef P8
}
static void hk_jump(uint8_t o[14], uint64_t to) { static const uint8_t j[6] = { 0xFF, 0x25 }; memcpy(o, j, 6); memcpy(o + 6, &to, 8); }

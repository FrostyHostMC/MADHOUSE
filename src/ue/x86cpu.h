/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* A 32-bit x86 processor in software, for Windows plugins. It only ever touches the block of memory it was given: an address outside of
 * that stops the plugin, not the game. Integer, x87 and SSE/SSE2; it says it has no more than that, so programs don't use more. */
#include <setjmp.h>
#include <ctype.h>
#include <strings.h>
#include <time.h>
#undef RD
#include <math.h>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wunreachable-code-generic-assoc"
#endif
typedef int8_t i8; typedef int16_t i16; typedef int32_t i32; typedef int64_t i64;
typedef union { u8 b[16]; u16 w[8]; u32 d[4]; i32 i[4]; float f[4]; double q[2]; u64 u[2]; } xmm;
typedef struct cpu { u32 r[8], ip, fl, fs; long double st[8]; int top; u16 fcw, fsw; xmm x[8]; u32 mxcsr; } cpu;
enum { AX, CX, DX, BX, SP, BP, SI, DI };
#define CF 1u
#define PF 4u
#define AF 16u
#define ZF 64u
#define SF 128u
#define DF 1024u
#define OF 2048u
static u8 *GM; static u32 GZ; static jmp_buf *g_jb; static char g_why[160];
static void __attribute__((noreturn)) gfault(const char *f, u32 a) { snprintf(g_why, sizeof g_why, f, a); longjmp(*g_jb, 1); }
static inline u8 *gp(u32 a, u32 n) { if (a < 0x10000 || a >= GZ || n > GZ - a) gfault("it reached for memory of the PC version (%08X)", a); return GM + a; }
static inline u32 g8(u32 a) { return *gp(a, 1); } static inline u32 g16(u32 a) { u16 v; memcpy(&v, gp(a, 2), 2); return v; } static inline u32 g32(u32 a) { u32 v; memcpy(&v, gp(a, 4), 4); return v; }
static inline void p8(u32 a, u32 v) { *gp(a, 1) = (u8)v; } static inline void p16(u32 a, u32 v) { u16 x = (u16)v; memcpy(gp(a, 2), &x, 2); } static inline void p32(u32 a, u32 v) { memcpy(gp(a, 4), &v, 4); }
static inline u32 gN(u32 a, int s) { return s == 1 ? g8(a) : s == 2 ? g16(a) : g32(a); } static inline void pN(u32 a, u32 v, int s) { if (s == 1) p8(a, v); else if (s == 2) p16(a, v); else p32(a, v); }
static inline u32 MSK(int s) { return s == 4 ? ~0u : s == 2 ? 0xFFFF : 0xFF; } static inline u32 TOP(int s) { return s == 4 ? 0x80000000u : s == 2 ? 0x8000 : 0x80; }
static inline u32 rN(cpu *c, int r, int s) { return s == 4 ? c->r[r] : s == 2 ? c->r[r] & 0xFFFF : r < 4 ? c->r[r] & 0xFF : c->r[r - 4] >> 8 & 0xFF; }
static inline void wN(cpu *c, int r, u32 v, int s) { if (s == 4) c->r[r] = v; else if (s == 2) c->r[r] = (c->r[r] & 0xFFFF0000u) | (v & 0xFFFF); else if (r < 4) c->r[r] = (c->r[r] & ~0xFFu) | (v & 0xFF); else c->r[r - 4] = (c->r[r - 4] & ~0xFF00u) | (v & 0xFF) << 8; }
static inline void push(cpu *c, u32 v) { p32(c->r[SP] - 4, v); c->r[SP] -= 4; } static inline u32 pop(cpu *c) { u32 v = g32(c->r[SP]); c->r[SP] += 4; return v; }
static inline void szp(cpu *c, u32 v, int s) { c->fl &= ~(SF | ZF | PF); v &= MSK(s); if (!v) c->fl |= ZF; if (v & TOP(s)) c->fl |= SF; if (!(__builtin_popcount(v & 255) & 1)) c->fl |= PF; }
static inline void fset(cpu *c, u32 f, int on) { if (on) c->fl |= f; else c->fl &= ~f; }
static u32 alu(cpu *c, int op, u32 a, u32 b, int s) {
  u32 m = MSK(s), t = TOP(s), r, k; a &= m; b &= m;
  switch (op) {
    case 0: case 2: k = op == 2 && c->fl & CF; r = (a + b + k) & m; fset(c, CF, (u64)a + b + k > m); fset(c, OF, (a ^ r) & (b ^ r) & t); fset(c, AF, (a ^ b ^ r) & 16); break;
    case 3: case 5: case 7: k = op == 3 && c->fl & CF; r = (a - b - k) & m; fset(c, CF, (u64)a < (u64)b + k); fset(c, OF, (a ^ b) & (a ^ r) & t); fset(c, AF, (a ^ b ^ r) & 16); break;
    default: r = op == 1 ? a | b : op == 4 ? a & b : a ^ b; c->fl &= ~(CF | OF | AF); }
  szp(c, r, s); return r;
}
static u32 shift(cpu *c, int op, u32 v, u32 n, int s) {
  int B = s * 8; u32 m = MSK(s), t = TOP(s); v &= m; n &= 31; if (!n) return v; u32 r = v;
  switch (op) {
    case 0: n %= B; r = n ? (v << n | v >> (B - n)) & m : v; fset(c, CF, r & 1); fset(c, OF, !!(r & t) ^ (r & 1)); return r;
    case 1: n %= B; r = n ? (v >> n | v << (B - n)) & m : v; fset(c, CF, r & t); fset(c, OF, !!(r & t) ^ !!(r & t >> 1)); return r;
    case 2: for (n %= B + 1; n--;) { u32 k = c->fl & CF; fset(c, CF, r & t); r = (r << 1 | k) & m; } fset(c, OF, !!(r & t) ^ (c->fl & CF)); return r;
    case 3: for (n %= B + 1; n--;) { u32 k = c->fl & CF; fset(c, CF, r & 1); r = r >> 1 | (k ? t : 0); } fset(c, OF, !!(r & t) ^ !!(r & t >> 1)); return r;
    case 4: case 6: r = (u32)((u64)v << n) & m; fset(c, CF, (int)n <= B && (u64)v << n >> B & 1); fset(c, OF, !!(r & t) ^ (c->fl & CF)); break;
    case 5: r = v >> n; fset(c, CF, v >> (n - 1) & 1); fset(c, OF, v & t); break;
    default: { i32 x = s == 4 ? (i32)v : s == 2 ? (i16)v : (i8)v; r = (u32)(x >> n) & m; fset(c, CF, x >> (n - 1) & 1); fset(c, OF, 0); } }
  szp(c, r, s); return r;
}
static int cond(cpu *c, int k) { u32 f = c->fl; int r; switch (k >> 1) { case 0: r = !!(f & OF); break; case 1: r = !!(f & CF); break; case 2: r = !!(f & ZF); break; case 3: r = !!(f & (CF | ZF)); break; case 4: r = !!(f & SF); break; case 5: r = !!(f & PF); break; case 6: r = !(f & SF) != !(f & OF); break; default: r = (f & ZF) || !(f & SF) != !(f & OF); } return r ^ (k & 1); }
/* ---- floating point stack ---- */
#define ST(i) c->st[(c->top + (i)) & 7]
static void fpush(cpu *c, long double v) { c->top = (c->top - 1) & 7; ST(0) = v; } static long double fpop(cpu *c) { long double v = ST(0); c->top = (c->top + 1) & 7; return v; }
static long double frnd(cpu *c, long double v) { switch (c->fcw >> 10 & 3) { case 0: return rintl(v); case 1: return floorl(v); case 2: return ceill(v); } return truncl(v); }
static long double fprec(cpu *c, long double v) { int p = c->fcw >> 8 & 3; return p == 0 ? (long double)(float)v : p == 2 ? (long double)(double)v : v; }
static void fcmp(cpu *c, long double a, long double b) { c->fsw &= ~0x4500; c->fsw |= a != a || b != b ? 0x4500 : a < b ? 0x100 : a == b ? 0x4000 : 0; }
static void fcmpi(cpu *c, long double a, long double b) { c->fl &= ~(ZF | PF | CF | OF | SF | AF); c->fl |= a != a || b != b ? ZF | PF | CF : a < b ? CF : a == b ? ZF : 0; }
static long double farith(int op, long double a, long double b) { switch (op) { case 0: return a + b; case 1: return a * b; case 4: return a - b; case 5: return b - a; case 6: return a / b; default: return b / a; } }
static i64 toint(long double v, i64 lo, i64 hi) { return v != v || v < (long double)lo || v > (long double)hi ? lo : (i64)v; }
static void x87(cpu *c, int op, int mod, int reg, int rm, u32 a) {
  op &= 7; long double v;
  if (mod != 3) switch (op) {
      case 0: case 4: { if (op) { double d; memcpy(&d, gp(a, 8), 8); v = d; } else { float f; memcpy(&f, gp(a, 4), 4); v = f; } if (reg == 2 || reg == 3) { fcmp(c, ST(0), v); if (reg == 3) fpop(c); } else ST(0) = fprec(c, farith(reg, ST(0), v)); return; }
      case 2: case 6: v = op == 2 ? (long double)(i32)g32(a) : (long double)(i16)g16(a); if (reg == 2 || reg == 3) { fcmp(c, ST(0), v); if (reg == 3) fpop(c); } else ST(0) = fprec(c, farith(reg, ST(0), v)); return;
      case 1: if (reg == 0) { float f; memcpy(&f, gp(a, 4), 4); fpush(c, f); } else if (reg == 2 || reg == 3) { float f = (float)ST(0); memcpy(gp(a, 4), &f, 4); if (reg == 3) fpop(c); } else if (reg == 5) c->fcw = (u16)g16(a); else if (reg == 7) p16(a, c->fcw);
        else if (reg == 4) { c->fcw = (u16)g16(a); u32 s = g16(a + 4); c->fsw = (u16)(s & ~0x3800); c->top = s >> 11 & 7; } else if (reg == 6) { memset(gp(a, 28), 0, 28); p16(a, c->fcw); p16(a + 4, (c->fsw & ~0x3800) | c->top << 11); p16(a + 8, 0xFFFF); } return;
      case 3: if (reg == 0) fpush(c, (i32)g32(a)); else if (reg == 1) p32(a, (u32)toint(truncl(fpop(c)), INT32_MIN, INT32_MAX)); else if (reg == 2 || reg == 3) { p32(a, (u32)toint(frnd(c, ST(0)), INT32_MIN, INT32_MAX)); if (reg == 3) fpop(c); } else if (reg == 5) { memcpy(&v, gp(a, 10), 10); u8 t[16] = { 0 }; memcpy(t, gp(a, 10), 10); memcpy(&v, t, 16); fpush(c, v); } else if (reg == 7) { v = fpop(c); memcpy(gp(a, 10), &v, 10); } return;
      case 5: if (reg == 0) { double d; memcpy(&d, gp(a, 8), 8); fpush(c, d); } else if (reg == 1) { i64 x = toint(truncl(fpop(c)), INT64_MIN, INT64_MAX); memcpy(gp(a, 8), &x, 8); } else if (reg == 2 || reg == 3) { double d = (double)ST(0); memcpy(gp(a, 8), &d, 8); if (reg == 3) fpop(c); } else if (reg == 7) p16(a, (c->fsw & ~0x3800) | c->top << 11); else if (reg == 6) { memset(gp(a, 108), 0, 28); p16(a, c->fcw); p16(a + 4, (c->fsw & ~0x3800) | c->top << 11); for (int i = 0; i < 8; i++) { v = ST(i); memcpy(gp(a + 28 + i * 10, 10), &v, 10); } c->fcw = 0x37F; c->fsw = 0; c->top = 0; }
        else if (reg == 4) { c->fcw = (u16)g16(a); u32 s = g16(a + 4); c->fsw = (u16)(s & ~0x3800); c->top = s >> 11 & 7; for (int i = 0; i < 8; i++) { u8 t[16] = { 0 }; memcpy(t, gp(a + 28 + i * 10, 10), 10); memcpy(&v, t, 16); ST(i) = v; } } else gfault("an instruction I don't know (DD %X)", reg); return;
      default: if (reg == 0) fpush(c, (i16)g16(a)); else if (reg == 1) p16(a, (u32)toint(truncl(fpop(c)), -32768, 32767)); else if (reg == 2 || reg == 3) { p16(a, (u32)toint(frnd(c, ST(0)), -32768, 32767)); if (reg == 3) fpop(c); } else if (reg == 5) { i64 x; memcpy(&x, gp(a, 8), 8); fpush(c, x); } else if (reg == 7) { i64 x = toint(frnd(c, fpop(c)), INT64_MIN, INT64_MAX); memcpy(gp(a, 8), &x, 8); } else gfault("an instruction I don't know (DF %X)", reg); return; }
  switch (op) {
    case 0: if (reg == 2 || reg == 3) { fcmp(c, ST(0), ST(rm)); if (reg == 3) fpop(c); } else ST(0) = fprec(c, farith(reg, ST(0), ST(rm))); return;
    case 1: if (reg == 0) { v = ST(rm); fpush(c, v); return; } if (reg == 1) { v = ST(0); ST(0) = ST(rm); ST(rm) = v; return; } if (reg == 2) return;
      switch (reg << 3 | rm) {
        case 040: ST(0) = -ST(0); return; case 041: ST(0) = fabsl(ST(0)); return; case 044: fcmp(c, ST(0), 0); return; case 045: v = ST(0); c->fsw &= ~0x4700; c->fsw |= (signbit(v) ? 0x200 : 0) | (v != v ? 0x100 : isinf(v) ? 0x500 : v == 0 ? 0x4000 : 0x400); return;
        case 050: fpush(c, 1); return; case 051: fpush(c, 3.32192809488736234787L); return; case 052: fpush(c, 1.44269504088896340736L); return; case 053: fpush(c, 3.14159265358979323846L); return; case 054: fpush(c, 0.30102999566398119521L); return; case 055: fpush(c, 0.69314718055994530942L); return; case 056: fpush(c, 0); return;
        case 060: ST(0) = expm1l(ST(0) * 0.69314718055994530942L); return; case 061: v = fpop(c); ST(0) *= log2l(v); return; case 062: ST(0) = tanl(ST(0)); fpush(c, 1); c->fsw &= ~0x400; return; case 063: v = fpop(c); ST(0) = atan2l(ST(0), v); return;
        case 064: { int e = 0; v = ST(0); if (v != 0) { v = frexpl(v, &e) * 2; e--; } ST(0) = e; fpush(c, v); return; } case 065: ST(0) = remainderl(ST(0), ST(1)); c->fsw &= ~0x400; return; case 066: c->top = (c->top - 1) & 7; return; case 067: c->top = (c->top + 1) & 7; return;
        case 070: { long double q = truncl(ST(0) / ST(1)); v = fmodl(ST(0), ST(1)); int n = fabsl(q) < 1e18L ? (int)((i64)fabsl(q) & 7) : 0; ST(0) = v; c->fsw &= ~0x4700; c->fsw |= (n & 1 ? 0x200 : 0) | (n & 2 ? 0x4000 : 0) | (n & 4 ? 0x100 : 0); return; }
        case 071: v = fpop(c); ST(0) *= log1pl(v) * 1.44269504088896340736L; return; case 072: ST(0) = fprec(c, sqrtl(ST(0))); return; case 073: v = ST(0); ST(0) = sinl(v); fpush(c, cosl(v)); c->fsw &= ~0x400; return; case 074: ST(0) = frnd(c, ST(0)); return; case 075: ST(0) = scalbnl(ST(0), (int)toint(truncl(ST(1)), -40000, 40000)); return; case 076: ST(0) = sinl(ST(0)); c->fsw &= ~0x400; return; case 077: ST(0) = cosl(ST(0)); c->fsw &= ~0x400; return; }
      break;
    case 2: if (reg < 4) { static const int k[4] = { 2, 4, 6, 10 }; if (cond(c, k[reg])) ST(0) = ST(rm); return; } if (reg == 5 && rm == 1) { fcmp(c, ST(0), ST(1)); fpop(c); fpop(c); return; } break;
    case 3: if (reg < 4) { static const int k[4] = { 3, 5, 7, 11 }; if (cond(c, k[reg])) ST(0) = ST(rm); return; } if (reg == 4) { if (rm == 2) c->fsw &= 0x7F00; else if (rm == 3) { c->fcw = 0x37F; c->fsw = 0; c->top = 0; } return; } if (reg == 5 || reg == 6) { fcmpi(c, ST(0), ST(rm)); return; } break;
    case 4: case 6: if (op == 6 && reg == 3 && rm == 1) { fcmp(c, ST(0), ST(1)); fpop(c); fpop(c); return; } if (reg == 2 || reg == 3) break; { ST(rm) = fprec(c, farith(reg, ST(0), ST(rm))); if (op == 6) fpop(c); return; }
    case 5: if (reg == 0) return; if (reg == 2 || reg == 3) { ST(rm) = ST(0); if (reg == 3) fpop(c); return; } if (reg == 4 || reg == 5) { fcmp(c, ST(0), ST(rm)); if (reg == 5) fpop(c); return; } break;
    default: if (reg == 4 && !rm) { wN(c, AX, (c->fsw & ~0x3800) | c->top << 11, 2); return; } if (reg == 5 || reg == 6) { fcmpi(c, ST(0), ST(rm)); fpop(c); return; } if (reg == 0) { c->top = (c->top + 1) & 7; return; } }
  gfault("an instruction I don't know (x87 %X)", op << 8 | reg << 4 | rm);
}
/* ---- SSE ---- */
static double srnd(cpu *c, double v) { switch (c->mxcsr >> 13 & 3) { case 0: return rint(v); case 1: return floor(v); case 2: return ceil(v); } return trunc(v); }
static u32 s2i(double v) { return v != v || v < -2147483648.0 || v > 2147483647.0 ? 0x80000000u : (u32)(i32)v; }
static int scmp(int k, double a, double b) { int u = a != a || b != b, r; switch (k & 3) { case 0: r = !u && a == b; break; case 1: r = !u && a < b; break; case 2: r = !u && a <= b; break; default: r = u; } return k & 4 ? !r : r; }
static double sop(int o, double a, double b, int f) { if (f) { float x = (float)a, y = (float)b; switch (o) { case 0x58: return x + y; case 0x59: return x * y; case 0x5C: return x - y; case 0x5E: return x / y; } } switch (o) { case 0x58: return a + b; case 0x59: return a * b; case 0x5C: return a - b; case 0x5E: return a / b; case 0x5D: return a < b ? a : b; default: return a > b ? a : b; } }
static int sat(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
#define PFX_NONE 0
/* p: 0 none, 1 66, 2 F3, 3 F2. m: the memory address, or ~0 when it's a register */
static int sse(cpu *c, int o, int p, int mod, int reg, int rm, u32 a, u32 imm) {
  xmm *D = &c->x[reg], *R = &c->x[rm], S; memset(&S, 0, sizeof S); int M = mod != 3;
#define LD(n) do { if (M) memcpy(&S, gp(a, n), n); else S = *R; } while (0)
  switch (o) {
    case 0x10: if (p < 2) { LD(16); *D = S; } else { int n = p == 2 ? 4 : 8; if (M) { memset(D, 0, 16); memcpy(D, gp(a, n), n); } else memcpy(D, R, n); } return 1;
    case 0x11: { int n = p < 2 ? 16 : p == 2 ? 4 : 8; if (M) memcpy(gp(a, n), D, n); else memcpy(R, D, n); return 1; }
    case 0x12: if (M) memcpy(D, gp(a, 8), 8); else D->u[0] = R->u[1]; return p < 2; case 0x13: memcpy(gp(a, 8), D, 8); return 1; case 0x16: if (M) memcpy(&D->u[1], gp(a, 8), 8); else D->u[1] = R->u[0]; return p < 2; case 0x17: memcpy(gp(a, 8), &D->u[1], 8); return 1;
    case 0x14: LD(16); if (p) { D->u[1] = S.u[0]; } else { xmm t = *D; D->d[0] = t.d[0]; D->d[1] = S.d[0]; D->d[2] = t.d[1]; D->d[3] = S.d[1]; } return 1; case 0x15: LD(16); if (p) { D->u[0] = D->u[1]; D->u[1] = S.u[1]; } else { xmm t = *D; D->d[0] = t.d[2]; D->d[1] = S.d[2]; D->d[2] = t.d[3]; D->d[3] = S.d[3]; } return 1;
    case 0x28: case 0x6F: if (o == 0x6F && !p) return 0; LD(16); *D = S; return 1; case 0x29: case 0x2B: case 0xE7: if (M) memcpy(gp(a, 16), D, 16); else *R = *D; return 1; case 0x7F: if (!p) return 0; if (M) memcpy(gp(a, 16), D, 16); else *R = *D; return 1;
    case 0x2A: if (p < 2) return 0; { i32 v = (i32)(M ? g32(a) : c->r[rm]); if (p == 2) D->f[0] = (float)v; else D->q[0] = v; } return 1;
    case 0x2C: case 0x2D: if (p < 2) return 0; { double v; if (p == 2) { LD(4); v = S.f[0]; } else { LD(8); v = S.q[0]; } c->r[reg] = s2i(o == 0x2C ? trunc(v) : srnd(c, v)); } return 1;
    case 0x2E: case 0x2F: { double x, y; if (p) { LD(8); x = D->q[0]; y = S.q[0]; } else { LD(4); x = D->f[0]; y = S.f[0]; } fcmpi(c, x, y); } return 1;
    case 0x50: c->r[reg] = p ? (u32)(R->u[0] >> 63 | R->u[1] >> 63 << 1) : R->d[0] >> 31 | R->d[1] >> 31 << 1 | R->d[2] >> 31 << 2 | R->d[3] >> 31 << 3; return 1;
    case 0x51: if (p == 2) { LD(4); D->f[0] = sqrtf(S.f[0]); } else if (p == 3) { LD(8); D->q[0] = sqrt(S.q[0]); } else { LD(16); if (p) for (int i = 0; i < 2; i++) D->q[i] = sqrt(S.q[i]); else for (int i = 0; i < 4; i++) D->f[i] = sqrtf(S.f[i]); } return 1;
    case 0x52: case 0x53: if (p == 2) { LD(4); D->f[0] = o == 0x52 ? 1 / sqrtf(S.f[0]) : 1 / S.f[0]; } else { LD(16); for (int i = 0; i < 4; i++) D->f[i] = o == 0x52 ? 1 / sqrtf(S.f[i]) : 1 / S.f[i]; } return 1;
    case 0x54: case 0xDB: LD(16); D->u[0] &= S.u[0]; D->u[1] &= S.u[1]; return 1; case 0x55: case 0xDF: LD(16); D->u[0] = ~D->u[0] & S.u[0]; D->u[1] = ~D->u[1] & S.u[1]; return 1; case 0x56: case 0xEB: LD(16); D->u[0] |= S.u[0]; D->u[1] |= S.u[1]; return 1; case 0x57: case 0xEF: LD(16); D->u[0] ^= S.u[0]; D->u[1] ^= S.u[1]; return 1;
    case 0x58: case 0x59: case 0x5C: case 0x5D: case 0x5E: case 0x5F: if (p == 2) { LD(4); if (o == 0x5D || o == 0x5F) D->f[0] = (o == 0x5D ? D->f[0] < S.f[0] : D->f[0] > S.f[0]) ? D->f[0] : S.f[0]; else D->f[0] = (float)sop(o, D->f[0], S.f[0], 1); } else if (p == 3) { LD(8); D->q[0] = sop(o, D->q[0], S.q[0], 0); } else { LD(16); if (p) for (int i = 0; i < 2; i++) D->q[i] = sop(o, D->q[i], S.q[i], 0); else for (int i = 0; i < 4; i++) D->f[i] = (float)sop(o, D->f[i], S.f[i], 1); } return 1;
    case 0x5A: if (p == 2) { LD(4); D->q[0] = S.f[0]; } else if (p == 3) { LD(8); D->f[0] = (float)S.q[0]; } else if (p) { LD(16); float x = (float)S.q[0], y = (float)S.q[1]; D->u[1] = 0; D->f[0] = x; D->f[1] = y; } else { LD(8); float x = S.f[0], y = S.f[1]; D->q[0] = x; D->q[1] = y; } return 1;
    case 0x5B: LD(16); for (int i = 0; i < 4; i++) if (!p) D->f[i] = (float)S.i[i]; else D->d[i] = s2i(p == 2 ? trunc(S.f[i]) : srnd(c, S.f[i])); return p != 3;
    case 0xE6: if (p == 2) { LD(8); i32 x = S.i[0], y = S.i[1]; D->q[0] = x; D->q[1] = y; } else { LD(16); u32 x = s2i(p == 1 ? trunc(S.q[0]) : srnd(c, S.q[0])), y = s2i(p == 1 ? trunc(S.q[1]) : srnd(c, S.q[1])); D->u[1] = 0; D->d[0] = x; D->d[1] = y; } return p != 0;
    case 0xC2: { int k = imm & 7; if (p == 2) { LD(4); D->d[0] = scmp(k, D->f[0], S.f[0]) ? ~0u : 0; } else if (p == 3) { LD(8); D->u[0] = scmp(k, D->q[0], S.q[0]) ? ~0ull : 0; } else { LD(16); if (p) for (int i = 0; i < 2; i++) D->u[i] = scmp(k, D->q[i], S.q[i]) ? ~0ull : 0; else for (int i = 0; i < 4; i++) D->d[i] = scmp(k, D->f[i], S.f[i]) ? ~0u : 0; } return 1; }
    case 0xC6: LD(16); { xmm t = *D; if (p) { D->u[0] = t.u[imm & 1]; D->u[1] = S.u[imm >> 1 & 1]; } else { D->d[0] = t.d[imm & 3]; D->d[1] = t.d[imm >> 2 & 3]; D->d[2] = S.d[imm >> 4 & 3]; D->d[3] = S.d[imm >> 6 & 3]; } return 1; }
    case 0x6E: if (!p) return 0; { u32 v = M ? g32(a) : c->r[rm]; memset(D, 0, 16); D->d[0] = v; } return 1;
    case 0x7E: if (p == 2) { LD(8); D->u[0] = S.u[0]; D->u[1] = 0; return 1; } if (p != 1) return 0; if (M) p32(a, D->d[0]); else c->r[rm] = D->d[0]; return 1; case 0xD6: if (p != 1) return 0; if (M) memcpy(gp(a, 8), D, 8); else { R->u[0] = D->u[0]; R->u[1] = 0; } return 1;
    case 0x70: if (!p) return 0; LD(16); { xmm t = S; if (p == 1) for (int i = 0; i < 4; i++) t.d[i] = S.d[imm >> i * 2 & 3]; else { int h = p == 2 ? 4 : 0; for (int i = 0; i < 4; i++) t.w[h + i] = S.w[h + (imm >> i * 2 & 3)]; } *D = t; } return 1;
    case 0x71: case 0x72: case 0x73: if (!p) return 0; { int k = reg, n = (int)imm; if (o == 0x73 && (k == 3 || k == 7)) { xmm t; memset(&t, 0, sizeof t); for (int i = 0; i < 16; i++) { int j = k == 3 ? i + n : i - n; if (j >= 0 && j < 16) t.b[i] = R->b[j]; } *R = t; return 1; }
        if (o == 0x71) for (int i = 0; i < 8; i++) R->w[i] = k == 2 ? n > 15 ? 0 : R->w[i] >> n : k == 4 ? (u16)((i16)R->w[i] >> (n > 15 ? 15 : n)) : n > 15 ? 0 : (u16)(R->w[i] << n); else if (o == 0x72) for (int i = 0; i < 4; i++) R->d[i] = k == 2 ? n > 31 ? 0 : R->d[i] >> n : k == 4 ? (u32)(R->i[i] >> (n > 31 ? 31 : n)) : n > 31 ? 0 : R->d[i] << n; else for (int i = 0; i < 2; i++) R->u[i] = n > 63 ? 0 : k == 2 ? R->u[i] >> n : R->u[i] << n; return 1; }
    case 0xD1: case 0xD2: case 0xD3: case 0xE1: case 0xE2: case 0xF1: case 0xF2: case 0xF3: if (!p) return 0; LD(16); { u64 n = S.u[0]; int k = o & 15, l = o >> 4; if (k == 1) for (int i = 0; i < 8; i++) D->w[i] = l == 14 ? (u16)((i16)D->w[i] >> (n > 15 ? 15 : n)) : n > 15 ? 0 : l == 13 ? D->w[i] >> n : (u16)(D->w[i] << n); else if (k == 2) for (int i = 0; i < 4; i++) D->d[i] = l == 14 ? (u32)(D->i[i] >> (n > 31 ? 31 : n)) : n > 31 ? 0 : l == 13 ? D->d[i] >> n : D->d[i] << n; else for (int i = 0; i < 2; i++) D->u[i] = n > 63 ? 0 : l == 13 ? D->u[i] >> n : D->u[i] << n; return 1; }
    case 0xC4: if (!p) return 0; D->w[imm & 7] = (u16)(M ? g16(a) : c->r[rm]); return 1; case 0xC5: if (!p) return 0; c->r[reg] = R->w[imm & 7]; return 1; case 0xD7: if (!p) return 0; { u32 v = 0; for (int i = 0; i < 16; i++) v |= (u32)(R->b[i] >> 7) << i; c->r[reg] = v; } return 1;
  }
  if (p != 1) return 0;
  LD(16); xmm t = *D;
#define EACH(n, e) for (int i = 0; i < n; i++) { e; } *D = t; return 1
  switch (o) {
    case 0x60: EACH(8, t.b[i * 2] = D->b[i]; t.b[i * 2 + 1] = S.b[i]); case 0x61: EACH(4, t.w[i * 2] = D->w[i]; t.w[i * 2 + 1] = S.w[i]); case 0x62: EACH(2, t.d[i * 2] = D->d[i]; t.d[i * 2 + 1] = S.d[i]); case 0x6C: t.u[1] = S.u[0]; *D = t; return 1;
    case 0x68: EACH(8, t.b[i * 2] = D->b[8 + i]; t.b[i * 2 + 1] = S.b[8 + i]); case 0x69: EACH(4, t.w[i * 2] = D->w[4 + i]; t.w[i * 2 + 1] = S.w[4 + i]); case 0x6A: EACH(2, t.d[i * 2] = D->d[2 + i]; t.d[i * 2 + 1] = S.d[2 + i]); case 0x6D: t.u[0] = D->u[1]; t.u[1] = S.u[1]; *D = t; return 1;
    case 0x63: EACH(8, t.b[i] = (u8)sat((i16)D->w[i], -128, 127); t.b[8 + i] = (u8)sat((i16)S.w[i], -128, 127)); case 0x67: EACH(8, t.b[i] = (u8)sat((i16)D->w[i], 0, 255); t.b[8 + i] = (u8)sat((i16)S.w[i], 0, 255)); case 0x6B: EACH(4, t.w[i] = (u16)sat(D->i[i], -32768, 32767); t.w[4 + i] = (u16)sat(S.i[i], -32768, 32767));
    case 0x64: EACH(16, t.b[i] = (i8)D->b[i] > (i8)S.b[i] ? 255 : 0); case 0x65: EACH(8, t.w[i] = (i16)D->w[i] > (i16)S.w[i] ? 65535 : 0); case 0x66: EACH(4, t.d[i] = D->i[i] > S.i[i] ? ~0u : 0); case 0x74: EACH(16, t.b[i] = D->b[i] == S.b[i] ? 255 : 0); case 0x75: EACH(8, t.w[i] = D->w[i] == S.w[i] ? 65535 : 0); case 0x76: EACH(4, t.d[i] = D->d[i] == S.d[i] ? ~0u : 0);
    case 0xFC: EACH(16, t.b[i] = D->b[i] + S.b[i]); case 0xFD: EACH(8, t.w[i] = D->w[i] + S.w[i]); case 0xFE: EACH(4, t.d[i] = D->d[i] + S.d[i]); case 0xD4: EACH(2, t.u[i] = D->u[i] + S.u[i]); case 0xF8: EACH(16, t.b[i] = D->b[i] - S.b[i]); case 0xF9: EACH(8, t.w[i] = D->w[i] - S.w[i]); case 0xFA: EACH(4, t.d[i] = D->d[i] - S.d[i]); case 0xFB: EACH(2, t.u[i] = D->u[i] - S.u[i]);
    case 0xD5: EACH(8, t.w[i] = (u16)((i16)D->w[i] * (i16)S.w[i])); case 0xE5: EACH(8, t.w[i] = (u16)((i16)D->w[i] * (i16)S.w[i] >> 16)); case 0xE4: EACH(8, t.w[i] = (u16)((u32)D->w[i] * S.w[i] >> 16)); case 0xF4: EACH(2, t.u[i] = (u64)D->d[i * 2] * S.d[i * 2]); case 0xF5: EACH(4, t.d[i] = (u32)((i16)D->w[i * 2] * (i16)S.w[i * 2]) + (u32)((i16)D->w[i * 2 + 1] * (i16)S.w[i * 2 + 1]));
    case 0xDA: EACH(16, t.b[i] = D->b[i] < S.b[i] ? D->b[i] : S.b[i]); case 0xDE: EACH(16, t.b[i] = D->b[i] > S.b[i] ? D->b[i] : S.b[i]); case 0xEA: EACH(8, t.w[i] = (i16)D->w[i] < (i16)S.w[i] ? D->w[i] : S.w[i]); case 0xEE: EACH(8, t.w[i] = (i16)D->w[i] > (i16)S.w[i] ? D->w[i] : S.w[i]); case 0xE0: EACH(16, t.b[i] = (u8)((D->b[i] + S.b[i] + 1) >> 1)); case 0xE3: EACH(8, t.w[i] = (u16)((D->w[i] + S.w[i] + 1) >> 1));
    case 0xDC: EACH(16, t.b[i] = (u8)sat(D->b[i] + S.b[i], 0, 255)); case 0xDD: EACH(8, t.w[i] = (u16)sat(D->w[i] + S.w[i], 0, 65535)); case 0xD8: EACH(16, t.b[i] = (u8)sat(D->b[i] - S.b[i], 0, 255)); case 0xD9: EACH(8, t.w[i] = (u16)sat(D->w[i] - S.w[i], 0, 65535)); case 0xEC: EACH(16, t.b[i] = (u8)sat((i8)D->b[i] + (i8)S.b[i], -128, 127)); case 0xED: EACH(8, t.w[i] = (u16)sat((i16)D->w[i] + (i16)S.w[i], -32768, 32767)); case 0xE8: EACH(16, t.b[i] = (u8)sat((i8)D->b[i] - (i8)S.b[i], -128, 127)); case 0xE9: EACH(8, t.w[i] = (u16)sat((i16)D->w[i] - (i16)S.w[i], -32768, 32767));
    case 0xF6: t.u[0] = t.u[1] = 0; for (int i = 0; i < 16; i++) t.u[i >> 3] += (u64)abs(D->b[i] - S.b[i]); *D = t; return 1; }
  return 0;
}
/* ---- one instruction ---- */
static u64 g_tsc;
static void step1(cpu *c) {
  u32 ip = c->ip, seg = 0; int os = 4, rep = 0, p66 = 0; u8 o; const u8 *q;
#define F8() (*gp(ip++, 1))
#define F32() (ip += 4, g32(ip - 4))
#define FI(s) ((s) == 1 ? F8() : (s) == 2 ? (ip += 2, g16(ip - 2)) : F32())
  for (;;) { o = F8(); if (o == 0x66) { os = 2; p66 = 1; } else if (o == 0xF2 || o == 0xF3) rep = o; else if (o == 0x64) seg = c->fs; else if (o == 0xF0 || o == 0x2E || o == 0x3E || o == 0x26 || o == 0x36 || o == 0x65) {} else if (o == 0x67) gfault("an instruction I don't know (%02X)", o); else break; }
  int mod = 3, reg = 0, rm = 0; u32 a = 0;
#define MODRM() do { u8 m_ = F8(); mod = m_ >> 6; reg = m_ >> 3 & 7; rm = m_ & 7; if (mod != 3) { u32 b_ = 0; if (rm == 4) { u8 s_ = F8(); int i_ = s_ >> 3 & 7, k_ = s_ & 7; if (k_ == 5 && !mod) b_ = F32(); else b_ = c->r[k_]; if (i_ != 4) b_ += c->r[i_] << (s_ >> 6); } else if (rm == 5 && !mod) b_ = F32(); else b_ = c->r[rm]; if (mod == 1) b_ += (u32)(i32)(i8)F8(); else if (mod == 2) b_ += F32(); a = b_ + seg; } } while (0)
#define RD(s) (mod == 3 ? rN(c, rm, s) : gN(a, s))
#define WR(v, s) do { u32 v_ = (v); if (mod == 3) wN(c, rm, v_, s); else pN(a, v_, s); } while (0)
  int s = o & 1 ? os : 1; (void)q;
  if (o < 0x40 && (o & 7) < 6) { int op = o >> 3; switch (o & 7) { case 0: case 1: { MODRM(); u32 v = alu(c, op, RD(s), rN(c, reg, s), s); if (op != 7) WR(v, s); break; } case 2: case 3: { MODRM(); u32 v = alu(c, op, rN(c, reg, s), RD(s), s); if (op != 7) wN(c, reg, v, s); break; } default: { u32 v = alu(c, op, rN(c, AX, s), FI(s), s); if (op != 7) wN(c, AX, v, s); } } c->ip = ip; return; }
  switch (o) {
    case 0x40 ... 0x47: { u32 k = c->fl & CF; wN(c, o & 7, alu(c, 0, rN(c, o & 7, os), 1, os), os); fset(c, CF, k); break; } case 0x48 ... 0x4F: { u32 k = c->fl & CF; wN(c, o & 7, alu(c, 5, rN(c, o & 7, os), 1, os), os); fset(c, CF, k); break; }
    case 0x50 ... 0x57: if (os == 2) { c->r[SP] -= 2; p16(c->r[SP], c->r[o & 7]); } else push(c, c->r[o & 7]); break; case 0x58 ... 0x5F: if (os == 2) { u32 v = g16(c->r[SP]); c->r[SP] += 2; wN(c, o & 7, v, 2); } else { u32 v = pop(c); c->r[o & 7] = v; } break;
    case 0x60: { u32 z = c->r[SP]; for (int i = 0; i < 8; i++) push(c, i == 4 ? z : c->r[i]); break; } case 0x61: for (int i = 7; i >= 0; i--) { u32 v = pop(c); if (i != 4) c->r[i] = v; } break;
    case 0x68: { u32 v = FI(os); push(c, v); break; } case 0x6A: { u32 v = (u32)(i32)(i8)F8(); push(c, v); break; }
    case 0x69: case 0x6B: { MODRM(); i64 x = os == 4 ? (i32)RD(4) : (i16)RD(2), y = o == 0x6B ? (i8)F8() : os == 4 ? (i32)F32() : (i16)FI(2), z = x * y; wN(c, reg, (u32)z, os); int v = os == 4 ? z != (i32)z : z != (i16)z; fset(c, CF | OF, v); break; }
    case 0x70 ... 0x7F: { i32 d = (i8)F8(); if (cond(c, o & 15)) ip += (u32)d; break; }
    case 0x80: case 0x81: case 0x82: case 0x83: { MODRM(); u32 v = RD(s), b = o == 0x81 ? FI(s) : (u32)(i32)(i8)F8(); v = alu(c, reg, v, b, s); if (reg != 7) WR(v, s); break; }
    case 0x84: case 0x85: MODRM(); alu(c, 4, RD(s), rN(c, reg, s), s); break; case 0x86: case 0x87: { MODRM(); u32 v = RD(s), w = rN(c, reg, s); WR(w, s); wN(c, reg, v, s); break; }
    case 0x88: case 0x89: MODRM(); WR(rN(c, reg, s), s); break; case 0x8A: case 0x8B: MODRM(); wN(c, reg, RD(s), s); break; case 0x8C: MODRM(); WR(0x2B, 2); break; case 0x8D: MODRM(); wN(c, reg, a - seg, os); break; case 0x8E: MODRM(); break; case 0x8F: { MODRM(); u32 v = pop(c); WR(v, 4); break; }
    case 0x90: if (rep) g_tsc += 1000; break; case 0x91 ... 0x97: { u32 v = rN(c, AX, os); wN(c, AX, rN(c, o & 7, os), os); wN(c, o & 7, v, os); break; }
    case 0x98: if (os == 4) c->r[AX] = (u32)(i32)(i16)c->r[AX]; else wN(c, AX, (u32)(i32)(i8)c->r[AX], 2); break; case 0x99: if (os == 4) c->r[DX] = (u32)((i32)c->r[AX] >> 31); else wN(c, DX, c->r[AX] & 0x8000 ? 0xFFFF : 0, 2); break; case 0x9B: break;
    case 0x9C: push(c, c->fl | 0x202); break; case 0x9D: { u32 v = pop(c); c->fl = v & (CF | PF | AF | ZF | SF | DF | OF); break; } case 0x9E: c->fl = (c->fl & ~(CF | PF | AF | ZF | SF)) | (c->r[AX] >> 8 & (CF | PF | AF | ZF | SF)); break; case 0x9F: wN(c, 4, (c->fl & 0xFF) | 2, 1); break;
    case 0xA0: case 0xA1: { u32 m = F32() + seg; wN(c, AX, gN(m, s), s); break; } case 0xA2: case 0xA3: { u32 m = F32() + seg; pN(m, rN(c, AX, s), s); break; }
    case 0xA4: case 0xA5: case 0xAA: case 0xAB: case 0xAC: case 0xAD: case 0xA6: case 0xA7: case 0xAE: case 0xAF: { int k = o & 0xFE; u32 d = c->fl & DF ? (u32)-s : (u32)s; int cmps = k == 0xA6 || k == 0xAE; u32 n = 0;
        while (!rep || c->r[CX]) { if (k == 0xA4) { pN(c->r[DI], gN(c->r[SI] + seg, s), s); c->r[SI] += d; c->r[DI] += d; } else if (k == 0xAA) { pN(c->r[DI], rN(c, AX, s), s); c->r[DI] += d; } else if (k == 0xAC) { wN(c, AX, gN(c->r[SI] + seg, s), s); c->r[SI] += d; } else if (k == 0xA6) { alu(c, 7, gN(c->r[SI] + seg, s), gN(c->r[DI], s), s); c->r[SI] += d; c->r[DI] += d; } else { alu(c, 7, rN(c, AX, s), gN(c->r[DI], s), s); c->r[DI] += d; }
          if (!rep) break; c->r[CX]--; if (cmps && !(c->fl & ZF) == (rep == 0xF3)) break; if (++n > (1u << 26)) gfault("it got stuck copying (%X)", c->ip); } break; }
    case 0xA8: case 0xA9: alu(c, 4, rN(c, AX, s), FI(s), s); break; case 0xB0 ... 0xB7: wN(c, o & 7, F8(), 1); break; case 0xB8 ... 0xBF: wN(c, o & 7, FI(os), os); break;
    case 0xC0: case 0xC1: case 0xD0: case 0xD1: case 0xD2: case 0xD3: { MODRM(); u32 n = o < 0xD0 ? F8() : o < 0xD2 ? 1 : c->r[CX] & 255; if (n & 31) { u32 v = shift(c, reg, RD(s), n, s); WR(v, s); } break; }
    case 0xC2: { u32 n = FI(2); ip = pop(c); c->r[SP] += n; break; } case 0xC3: ip = pop(c); break; case 0xC6: case 0xC7: { MODRM(); u32 v = FI(s); WR(v, s); break; } case 0xC8: { u32 n = FI(2); F8(); push(c, c->r[BP]); c->r[BP] = c->r[SP]; c->r[SP] -= n; break; } case 0xC9: c->r[SP] = c->r[BP]; c->r[BP] = pop(c); break;
    case 0xCC: gfault("it stopped itself (%X)", ip - 1); case 0xCD: gfault("it stopped itself (int %X)", F8()); case 0xD7: wN(c, AX, g8(c->r[BX] + seg + (c->r[AX] & 255)), 1); break;
    case 0xD8 ... 0xDF: MODRM(); x87(c, o, mod, reg, rm, a); break;
    case 0xE0: case 0xE1: case 0xE2: { i32 d = (i8)F8(); if (--c->r[CX] && (o == 0xE2 || !(c->fl & ZF) == (o == 0xE0))) ip += (u32)d; break; } case 0xE3: { i32 d = (i8)F8(); if (!c->r[CX]) ip += (u32)d; break; }
    case 0xE8: { u32 d = F32(); push(c, ip); ip += d; break; } case 0xE9: { u32 d = F32(); ip += d; break; } case 0xEB: { i32 d = (i8)F8(); ip += (u32)d; break; }
    case 0xF5: c->fl ^= CF; break; case 0xF8: c->fl &= ~CF; break; case 0xF9: c->fl |= CF; break; case 0xFC: c->fl &= ~DF; break; case 0xFD: c->fl |= DF; break;
    case 0xF6: case 0xF7: { MODRM(); u32 v = RD(s); switch (reg) { case 0: case 1: alu(c, 4, v, FI(s), s); break; case 2: WR(~v, s); break; case 3: { u32 r = alu(c, 5, 0, v, s); WR(r, s); break; }
          case 4: { u64 z = (u64)rN(c, AX, s) * v; int hi; if (s == 1) { wN(c, AX, (u32)z, 2); hi = z >> 8 != 0; } else { wN(c, AX, (u32)z, s); wN(c, DX, (u32)(z >> s * 8), s); hi = (u32)(z >> s * 8) != 0; } fset(c, CF | OF, hi); break; }
          case 5: { i64 x = s == 4 ? (i32)c->r[AX] : s == 2 ? (i16)c->r[AX] : (i8)c->r[AX], y = s == 4 ? (i32)v : s == 2 ? (i16)v : (i8)v, z = x * y; int hi = s == 4 ? z != (i32)z : s == 2 ? z != (i16)z : z != (i8)z; if (s == 1) wN(c, AX, (u32)z, 2); else { wN(c, AX, (u32)z, s); wN(c, DX, (u32)(z >> s * 8), s); } fset(c, CF | OF, hi); break; }
          case 6: { if (!v) gfault("it divided by zero (%X)", c->ip); if (s == 1) { u32 n = c->r[AX] & 0xFFFF; wN(c, AX, n / v, 1); wN(c, 4, n % v, 1); } else { u64 n = (u64)rN(c, DX, s) << s * 8 | rN(c, AX, s); if (n / v > MSK(s)) gfault("it divided by zero (%X)", c->ip); wN(c, AX, (u32)(n / v), s); wN(c, DX, (u32)(n % v), s); } break; }
          default: { if (!v) gfault("it divided by zero (%X)", c->ip); if (s == 1) { i32 n = (i16)c->r[AX], d = (i8)v; wN(c, AX, (u32)(n / d), 1); wN(c, 4, (u32)(n % d), 1); } else { i64 n = s == 4 ? (i64)((u64)c->r[DX] << 32 | c->r[AX]) : (i32)((c->r[DX] & 0xFFFF) << 16 | (c->r[AX] & 0xFFFF)), d = s == 4 ? (i32)v : (i16)v; if (d == -1 && n == INT64_MIN) gfault("it divided by zero (%X)", c->ip); i64 qt = n / d; if (s == 4 ? qt != (i32)qt : qt != (i16)qt) gfault("it divided by zero (%X)", c->ip); wN(c, AX, (u32)(n / d), s); wN(c, DX, (u32)(n % d), s); } } } break; }
    case 0xFE: case 0xFF: { MODRM(); u32 v = RD(reg > 1 ? 4 : s); switch (reg) { case 0: case 1: { u32 k = c->fl & CF; v = alu(c, reg ? 5 : 0, v, 1, s); fset(c, CF, k); WR(v, s); break; } case 2: push(c, ip); ip = v; break; case 4: ip = v; break; case 6: push(c, v); break; default: gfault("an instruction I don't know (FF %X)", reg); } break; }
    case 0x0F: { o = F8(); int px = rep == 0xF3 ? 2 : rep == 0xF2 ? 3 : p66;
      switch (o) {
        case 0x0B: gfault("it stopped itself (%X)", ip - 2); case 0x0D: case 0x18 ... 0x1F: MODRM(); break; case 0x31: g_tsc += 5000; c->r[AX] = (u32)g_tsc; c->r[DX] = (u32)(g_tsc >> 32); break; case 0x77: break;
        case 0x40 ... 0x4F: { MODRM(); u32 v = RD(os); if (cond(c, o & 15)) wN(c, reg, v, os); break; } case 0x80 ... 0x8F: { u32 d = F32(); if (cond(c, o & 15)) ip += d; break; } case 0x90 ... 0x9F: MODRM(); WR((u32)cond(c, o & 15), 1); break;
        case 0xA2: { u32 l = c->r[AX]; if (!l) { c->r[AX] = 1; c->r[BX] = 0x756E6547; c->r[DX] = 0x49656E69; c->r[CX] = 0x6C65746E; } else if (l == 1) { c->r[AX] = 0x6F6; c->r[BX] = 0x800; c->r[CX] = 0; c->r[DX] = 0x07808111; } else c->r[AX] = c->r[BX] = c->r[CX] = c->r[DX] = 0; break; }
        case 0xA3: case 0xAB: case 0xB3: case 0xBB: case 0xBA: { MODRM(); u32 n = o == 0xBA ? F8() & (os * 8 - 1) : rN(c, reg, os); int k = o == 0xBA ? reg & 3 : o == 0xA3 ? 0 : o == 0xAB ? 1 : o == 0xB3 ? 2 : 3; if (o != 0xBA && mod != 3) a += (u32)((os == 4 ? (i32)n : (i16)n) >> (os == 4 ? 5 : 4)) * (u32)os; n &= os * 8 - 1; u32 v = RD(os), b = 1u << n; fset(c, CF, v & b); if (k) WR(k == 1 ? v | b : k == 2 ? v & ~b : v ^ b, os); break; }
        case 0xA4: case 0xA5: case 0xAC: case 0xAD: { MODRM(); u32 n = (o & 1 ? c->r[CX] : F8()) & 31, v = RD(os), w = rN(c, reg, os); int B = os * 8; if (n) { u64 z; u32 r; if (o < 0xA8) { z = (u64)v << B | w; r = (u32)(z << n >> B) & MSK(os); fset(c, CF, v >> (B - n) & 1); } else { z = (u64)w << B | v; r = (u32)(z >> n) & MSK(os); fset(c, CF, v >> (n - 1) & 1); } fset(c, OF, (r ^ v) & TOP(os)); szp(c, r, os); WR(r, os); } break; }
        case 0xAF: { MODRM(); i64 z = os == 4 ? (i64)(i32)c->r[reg] * (i32)RD(4) : (i64)(i16)c->r[reg] * (i16)RD(2); wN(c, reg, (u32)z, os); fset(c, CF | OF, os == 4 ? z != (i32)z : z != (i16)z); break; }
        case 0xB0: case 0xB1: { int z = o & 1 ? os : 1; MODRM(); u32 v = RD(z), k = rN(c, AX, z); alu(c, 7, k, v, z); if (v == k) WR(rN(c, reg, z), z); else wN(c, AX, v, z); break; } case 0xC0: case 0xC1: { int z = o & 1 ? os : 1; MODRM(); u32 v = RD(z), w = rN(c, reg, z), r = alu(c, 0, v, w, z); wN(c, reg, v, z); WR(r, z); break; }
        case 0xB6: MODRM(); wN(c, reg, RD(1), os); break; case 0xB7: MODRM(); wN(c, reg, RD(2), os); break; case 0xBE: MODRM(); wN(c, reg, (u32)(i32)(i8)RD(1), os); break; case 0xBF: MODRM(); wN(c, reg, (u32)(i32)(i16)RD(2), os); break;
        case 0xBC: case 0xBD: { MODRM(); u32 v = RD(os); fset(c, ZF, !v); if (v) wN(c, reg, (u32)(o == 0xBC ? __builtin_ctz(v) : 31 - __builtin_clz(v)), os); break; } case 0xC3: MODRM(); p32(a, c->r[reg]); break; case 0xC8 ... 0xCF: c->r[o & 7] = __builtin_bswap32(c->r[o & 7]); break;
        case 0xC7: { MODRM(); if (reg != 1 || mod == 3) gfault("an instruction I don't know (0FC7 %X)", reg); u64 v, k = (u64)c->r[DX] << 32 | c->r[AX]; memcpy(&v, gp(a, 8), 8); if (v == k) { v = (u64)c->r[CX] << 32 | c->r[BX]; memcpy(gp(a, 8), &v, 8); c->fl |= ZF; } else { c->r[AX] = (u32)v; c->r[DX] = (u32)(v >> 32); c->fl &= ~ZF; } break; }
        case 0xAE: MODRM(); if (mod != 3) { if (reg == 2) c->mxcsr = g32(a); else if (reg == 3) p32(a, c->mxcsr); else if (reg < 2) gfault("an instruction I don't know (0FAE %X)", reg); } break;
        default: { MODRM(); u32 im = 0; if (o == 0x70 || o == 0x71 || o == 0x72 || o == 0x73 || o == 0xC2 || o == 0xC4 || o == 0xC5 || o == 0xC6) im = F8(); if (!sse(c, o, px, mod, reg, rm, a, im)) gfault("an instruction I don't know (0F %X)", (u32)o << 8 | px); } } break; }
    default: gfault("an instruction I don't know (%02X)", o); }
  c->ip = ip;
}

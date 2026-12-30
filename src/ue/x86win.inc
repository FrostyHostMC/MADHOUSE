/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Windows plugins (.asi, .dll) on a console: the plugin's own x86 code runs in the processor of x86cpu.h, in a block of memory of its own.
 * What it asks Windows, the C library and ScriptHook for is answered here; the game's own functions are called for it by name. Nothing
 * here knows any mod. A plugin that changes the PC game's program at fixed places finds nothing there and is told so.
 * The includer gives: w_native(hash, name, n, args, ret), w_key(p, vk), plat_get/put/list/now, eng_log. */
#include "x86cpu.h"
#define WSIZE (24u << 20)
#define T_IMP 0x20000u
#define T_NAT 0x40000u
#define T_RET 0x1F000u
#define G_TEB 0x60000u
#define G_TXT 0x70000u               /* small answers in text, reused in a ring */
#define G_EXE 0x400000u
#define G_IMG 0x500000u
#define WTHR 12
#define WSTK 0x40000u
typedef struct { cpu c; int on, tick; double until; u32 stk, obj, wait; } wthr;
typedef struct { char *b; size_t n, at, cap; int wr, dirty; char name[300]; char (*ls)[128]; int nl, il; char pat[80]; } wfile;
typedef struct wplug { char mod[128], home[300], rel[300], why[200], need[64]; u8 *mem; u32 img, isz, heap, txt, err, tls, tlsn, ex_ctor; wthr t[WTHR]; int cur, dead, yield, depth, nreg; struct { u32 a[33]; } fr; wfile f[24]; u32 fls[128]; int nfls; u32 imp[1200]; int nimp; u64 ins; double born; u32 once[64]; int nonce; } wplug;
static wplug *W; static struct { u32 h; char n[72]; } wnat[2048]; static int nwnat;
static int w_native(u32 h, const char *name, int n, const u32 *a, u32 *ret); static int w_key(wplug *p, int vk);
#define A(i) g32(c->r[SP] + 4 + (u32)(i) * 4)
#define TH (&W->t[W->cur])
/* ---- memory ---- */
static u32 w_alloc(u32 n, int zero) { if (n > (16u << 20)) return 0; int k = 4; while ((16u << (k - 4)) < n) k++; if (k > 32) return 0; u32 *l = &W->fr.a[k], a = *l; if (a) *l = g32(a); else { u32 z = (16u << (k - 4)) + 16; if (W->heap + z > WSIZE - WTHR * WSTK) return 0; a = W->heap + 16; W->heap += z; } p32(a - 16, n); p32(a - 12, (u32)k); if (zero) memset(gp(a, n ? n : 1), 0, n); return a; }
static void w_free(u32 a) { if (!a || a < G_IMG + 16 || a >= W->heap) return; u32 k = g32(a - 12); if (k < 4 || k > 32) return; p32(a - 12, 0); p32(a, W->fr.a[k]); W->fr.a[k] = a; }
static u32 w_size(u32 a) { return a >= G_IMG + 16 && a < W->heap ? g32(a - 16) : 0; }
static u32 w_re(u32 a, u32 n, int zero) { if (!a) return w_alloc(n, zero); u32 o = w_size(a), b = w_alloc(n, zero); if (b) { memcpy(gp(b, n ? n : 1), gp(a, o ? o : 1), o < n ? o : n); w_free(a); } return b; }
/* ---- text ---- */
static const char *gs(u32 a) { u8 *p = gp(a, 1); if (!memchr(p, 0, GZ - a)) gfault("text without an end (%X)", a); return (char *)p; }
static u32 gw(u32 a, char *o, u32 n) { u32 i = 0, v; while ((v = g16(a + i * 2)) && i + 1 < n) o[i++] = v < 256 ? (char)v : '?'; o[i] = 0; return i; }
static u32 w_text(const char *s) { u32 n = (u32)strlen(s) + 1; if (n > 4000) n = 4000; if (W->txt + n > 0xF000) W->txt = 0; u32 a = G_TXT + W->txt; memcpy(gp(a, n), s, n); p8(a + n - 1, 0); W->txt += (n + 15) & ~15u; return a; }
static u32 puts_a(u32 to, u32 cap, const char *s, int wide) { u32 n = (u32)strlen(s), k = 0; if (!to || !cap) return n; for (; k < n && k + 1 < cap; k++) if (wide) p16(to + k * 2, (u8)s[k]); else p8(to + k, (u8)s[k]); if (wide) p16(to + k * 2, 0); else p8(to + k, 0); return k; }
static int w_fmt(char *o, size_t cap, const char *f, u32 va) {
  size_t n = 0;
#define OUT(ch) do { if (n + 1 < cap) o[n] = (ch); n++; } while (0)
  while (*f) { if (*f != '%') { OUT(*f); f++; continue; } f++; if (*f == '%') { OUT('%'); f++; continue; } char s[40] = "%", b[700]; int k = 1, w64 = 0, wide = 0; while (*f && strchr("-+ #0", *f)) { if (k < 20) s[k++] = *f; f++; }
    for (int q = 0; q < 2; q++) { if (*f == '*') { k += snprintf(s + k, sizeof s - k, "%d", (i32)g32(va)); va += 4; f++; } else while (*f >= '0' && *f <= '9') { if (k < 28) s[k++] = *f; f++; } if (!q) { if (*f != '.') break; s[k++] = '.'; f++; } }
    for (;; f++) { if (*f == 'l') { if (f[1] == 'l') { w64 = 1; f++; } else wide = 1; } else if (*f == 'I' && f[1] == '6') { w64 = 1; f += 2; } else if (*f == 'I' && f[1] == '3') f += 2; else if (*f != 'h' && *f != 'z' && *f != 'L' && *f != 't' && *f != 'j' && *f != 'w') break; } char t = *f; if (!t) break; f++; b[0] = 0;
    if (strchr("diuxXoc", t)) { if (w64) { u64 v = g32(va) | (u64)g32(va + 4) << 32; va += 8; s[k++] = 'l'; s[k++] = 'l'; s[k++] = t; s[k] = 0; snprintf(b, sizeof b, s, v); } else { u32 v = g32(va); va += 4; s[k++] = t; s[k] = 0; snprintf(b, sizeof b, s, v); } }
    else if (strchr("feEgGaA", t)) { double v; memcpy(&v, gp(va, 8), 8); va += 8; s[k++] = t; s[k] = 0; snprintf(b, sizeof b, s, v); }
    else if (t == 's' || t == 'S') { u32 p = g32(va); va += 4; s[k++] = 's'; s[k] = 0; if (!p) snprintf(b, sizeof b, s, "(null)"); else if (wide || t == 'S') { char z[600]; gw(p, z, sizeof z); snprintf(b, sizeof b, s, z); } else { const char *z = gs(p); if (k == 2) { for (; *z; z++) OUT(*z); continue; } snprintf(b, sizeof b, s, z); } }
    else if (t == 'p') { snprintf(b, sizeof b, "%08X", g32(va)); va += 4; } else if (t == 'n') va += 4;
    for (char *z = b; *z; z++) OUT(*z); }
  if (cap) o[n < cap ? n : cap - 1] = 0; return (int)n;
}
/* ---- files: the plugin sees its mod's folder as the game's folder, C:\GTAIV ---- */
typedef struct { const char *want; char got[128]; int dir; } wfind; static void w_findcb(void *u, const char *n, int dir) { wfind *f = u; (void)dir; if (!*f->got && !strcasecmp(n, f->want)) { snprintf(f->got, sizeof f->got, "%s", n); f->dir = dir; } }
static void w_path(const char *p, char *o, size_t n) { char t[300], *q = t; snprintf(t, sizeof t, "%s", p); for (char *z = t; *z; z++) if (*z == '\\') *z = '/'; if (!strncasecmp(q, "//?/", 4)) q += 4; if (q[0] && q[1] == ':') { q += 2; if (*q == '/') q++; if (!strncasecmp(q, "gtaiv", 5) && (q[5] == '/' || !q[5])) q += 5; } while (*q == '/' || (*q == '.' && q[1] == '/')) q++;
  snprintf(o, n, "%s", W->home); for (char *s = q; *s;) { size_t k = strcspn(s, "/"); char part[128]; snprintf(part, sizeof part, "%.*s", (int)k, s); s += k; while (*s == '/') s++; if (!*part || !strcmp(part, ".")) continue; if (!strcmp(part, "..")) { size_t z = strlen(o); if (z > strlen(W->home)) { o[z - 1] = 0; char *e = strrchr(o, '/'); if (e) e[1] = 0; } continue; } wfind f = { part, "", 0 }; plat_list(o, w_findcb, &f); size_t z = strlen(o); snprintf(o + z, n - z, "%s%s", *f.got ? f.got : part, *s ? "/" : ""); } }
static int w_stat(const char *p, u32 *size) { char q[600]; w_path(p, q, sizeof q); size_t z = strlen(q); if (z && q[z - 1] == '/') return 2; char d[600]; snprintf(d, sizeof d, "%s", q); char *e = strrchr(d, '/'); if (!e) return 0; wfind f = { q + (e - d) + 1, "", 0 }; e[1] = 0; plat_list(d, w_findcb, &f); if (!*f.got) return 0; if (f.dir) return 2; if (size) { size_t n = 0; char *b = plat_get(q, &n); *size = (u32)n; free(b); } return 1; }
static u32 w_open(const char *p, int rd, int wr, int how) {   /* how: 0 must exist, 1 make empty, 2 make if missing, 3 only if new */
  int i = 0; while (i < 24 && *W->f[i].name) i++; if (i == 24) return 0; wfile *f = &W->f[i]; memset(f, 0, sizeof *f); char q[600]; w_path(p, q, sizeof q); size_t n = 0; char *b = how == 1 ? 0 : plat_get(q, &n); (void)rd; if (how == 3 && b) { free(b); W->err = 80; return 0; } if (!b && !how) { W->err = 2; return 0; }
  f->b = b ? b : calloc(1, 1); f->n = f->cap = n; f->wr = wr; f->dirty = wr && !b; snprintf(f->name, sizeof f->name, "%s", q); W->err = 0; return 0x100 + (u32)i * 4; }
static wfile *w_fh(u32 h) { u32 i = (h - 0x100) / 4; return h >= 0x100 && i < 24 && *W->f[i].name ? &W->f[i] : 0; }
static void w_flush(wfile *f) { if (f->dirty && f->n < (8u << 20)) plat_put(f->name, f->b, f->n); f->dirty = 0; } static void w_close(wfile *f) { w_flush(f); free(f->b); free(f->ls); memset(f, 0, sizeof *f); }
static size_t w_write(wfile *f, const void *d, size_t n) { if (f->at + n > (8u << 20)) return 0; if (f->at + n > f->cap) { size_t c = (f->at + n) * 2 + 64; char *b = realloc(f->b, c + 1); if (!b) return 0; memset(b + f->cap, 0, c + 1 - f->cap); f->b = b; f->cap = c; } memcpy(f->b + f->at, d, n); f->at += n; if (f->at > f->n) f->n = f->at; f->dirty = 1; return n; }
static size_t w_read(wfile *f, void *d, size_t n) { size_t k = f->at < f->n ? f->n - f->at : 0; if (k > n) k = n; memcpy(d, f->b + f->at, k); f->at += k; return k; }
static int w_ini(const char *file, const char *sec, const char *key, char *o, size_t cap) { char q[600]; w_path(file, q, sizeof q); char *t = plat_get(q, 0), *sv, *a = t; int in_ = 0, r = 0; if (a && !memcmp(a, "\xEF\xBB\xBF", 3)) a += 3; for (char *l = a ? strtok_r(a, "\r\n", &sv) : 0; l && !r; l = strtok_r(0, "\r\n", &sv)) { while (*l == ' ' || *l == '\t') l++; if (*l == '[') { char *e = strchr(l, ']'); if (e) *e = 0; in_ = !strcasecmp(l + 1, sec); } else if (in_ && *l != ';') { char *e = strchr(l, '='); if (!e) continue; char *z = e; while (z > l && (z[-1] == ' ' || z[-1] == '\t')) z--; if ((size_t)(z - l) != strlen(key) || strncasecmp(l, key, z - l)) continue; e++; while (*e == ' ' || *e == '\t') e++; z = e + strlen(e); while (z > e && (z[-1] == ' ' || z[-1] == '\t')) *--z = 0; if ((*e == '"' || *e == '\'') && z - e > 1 && z[-1] == *e) { z[-1] = 0; e++; } snprintf(o, cap, "%s", e); r = 1; } } free(t); return r; }
static int w_iniput(const char *file, const char *sec, const char *key, const char *val) { char q[600]; w_path(file, q, sizeof q); size_t n = 0; char *t = plat_get(q, &n), *o = malloc(n + 1200); if (!o) { free(t); return 0; } size_t k = 0; int in_ = 0, done = 0; for (char *l = t; l && *l;) { size_t z = strcspn(l, "\n"); char *s = l; while (*s == ' ' || *s == '\t') s++; if (*s == '[') { if (in_ && !done) { k += (size_t)sprintf(o + k, "%.200s=%.400s\r\n", key, val); done = 1; } in_ = !strncasecmp(s + 1, sec, strlen(sec)) && s[1 + strlen(sec)] == ']'; } else if (in_ && !done && !strncasecmp(s, key, strlen(key))) { char *e = s + strlen(key); while (*e == ' ' || *e == '\t') e++; if (*e == '=') { k += (size_t)sprintf(o + k, "%.200s=%.400s\r\n", key, val); done = 1; l += z + (l[z] == '\n'); continue; } } memcpy(o + k, l, z); k += z; o[k++] = '\n'; l += z + (l[z] == '\n'); }
  if (!done) k += (size_t)sprintf(o + k, in_ ? "%.200s%.200s=%.400s\r\n" : "[%.200s]\r\n%.200s=%.400s\r\n", in_ ? "" : sec, key, val); int r = !plat_put(q, o, k); free(t); free(o); return r; }
/* ---- running ---- */
static u32 w_import(const char *name); static void w_trap(cpu *c);
static u32 w_callg(cpu *c, u32 fn, u32 ecx, int n, const u32 *a) {   /* the plugin's function, from here */
  if (++W->depth > 12) gfault("it called itself too deep (%X)", fn); u32 sp = c->r[SP], keep = c->ip; for (int i = n - 1; i >= 0; i--) push(c, a[i]); push(c, T_RET); c->ip = fn; c->r[CX] = ecx; u64 lim = 0; while (c->ip != T_RET) { if (c->ip < G_TEB) w_trap(c); else step1(c); if (++lim > 150000000u) gfault("it never came back (%X)", fn); }
  W->ins += lim; c->r[SP] = sp; c->ip = keep; W->depth--; return c->r[AX]; }
static int w_thread(u32 fn, u32 arg, u32 obj, int tick) { int i = 0; while (i < WTHR && W->t[i].on) i++; if (i == WTHR) return -1; wthr *t = &W->t[i]; memset(t, 0, sizeof *t); t->on = 1; t->tick = tick; t->obj = obj; t->stk = WSIZE - (u32)(i + 1) * WSTK; cpu *c = &t->c; c->fcw = 0x27F; c->mxcsr = 0x1F80; c->r[SP] = t->stk + WSTK - 64; u32 teb = G_TEB + (u32)i * 0x1000; memset(gp(teb, 0x1000), 0, 0x1000); c->fs = teb; p32(teb, ~0u); p32(teb + 4, t->stk + WSTK); p32(teb + 8, t->stk); p32(teb + 0x18, teb); p32(teb + 0x20, 1000); p32(teb + 0x24, 2000 + (u32)i); p32(teb + 0x30, G_TEB + 0xF000); p32(teb + 0x2C, teb + 0xE00);
  if (W->tlsn) { u32 b = w_alloc(W->tlsn + 64, 1); memcpy(gp(b, W->tlsn), gp(W->tls, W->tlsn), W->tlsn); p32(teb + 0xE00, b); } if (fn) { push(c, arg); push(c, T_RET); c->ip = fn; c->r[CX] = obj; } return i; }
/* the thunk a compiler makes for an imported function: jmp [slot] */
static int w_isimp(u32 v) { if (v >= T_RET && v < T_NAT) return 1; if (v < G_IMG || v + 6 > G_IMG + W->isz || g16(v) != 0x25FF) return 0; u32 s = g32(v + 2); if (s < G_IMG || s + 4 > G_IMG + W->isz) return 0; s = g32(s); return s >= T_RET && s < T_NAT; }
static void w_register(u32 obj) {   /* a script of the ScriptHook kind: which of its functions is the script's own is seen from its table */
  u32 vt = g32(obj); int k = -1, tick = 0; static const int ord[] = { 1, 5 }; for (int i = 0; i < 2 && k < 0; i++) { u32 v = g32(vt + (u32)ord[i] * 4); if (v >= G_IMG && v < G_IMG + W->isz && !w_isimp(v)) k = ord[i]; } u32 t3 = g32(vt + 12); if (t3 >= G_IMG && t3 < G_IMG + W->isz && !w_isimp(t3) && (k < 0 || W->ex_ctor == 2)) { k = 3; tick = 1; }
  if (k < 0) gfault("its script class isn't one I know (%X)", vt); if (w_thread(tick ? 0 : g32(vt + (u32)k * 4), 0, obj, tick ? 1 : 0) < 0) gfault("it wants too many scripts at once (%X)", obj); W->nreg++; }
static u32 w_natat(u32 h, const char *n) { if (h == ~0u) return 0; for (int i = 0; i < nwnat; i++) if (wnat[i].h == h) return T_NAT + (u32)i * 16; if (nwnat == 2048) return 0; wnat[nwnat].h = h; snprintf(wnat[nwnat].n, 72, "%s", n ? n : ""); return T_NAT + (u32)nwnat++ * 16; }
static u64 w_ft(void) { return (u64)(plat_now() * 1e7) + 134000000000000000ull; }
static void w_wait(double s) { TH->until = plat_now() + s; W->yield = 1; }
#define RET(v) do { r = (u32)(v); goto out; } while (0)
#define FRET(v) do { long double fv_ = (v); fpush(c, fv_); goto out; } while (0)
static double gd(u32 a) { double d; memcpy(&d, gp(a, 8), 8); return d; }
/* ---- helpers of the answers ---- */
static u32 w_module(const char *s) { const char *b = s; for (const char *q = s; *q; q++) if (*q == '\\' || *q == '/') b = q + 1; char t[80]; snprintf(t, sizeof t, "%s", b); for (char *q = t; *q; q++) if (*q >= 'A' && *q <= 'Z') *q += 32; if (!strncmp(t, "gtaiv", 5) || !strncmp(t, "eflc", 4)) return G_EXE; const char *m = strrchr(W->rel, '/'); m = m ? m + 1 : W->rel; if (!strcasecmp(t, m)) return G_IMG;
  static const char *K[] = { "kernel32", "kernelbase", "user32", "ntdll", "scripthook", "winmm", "shell32", "gdi32", 0 }; for (int i = 0; K[i]; i++) if (!strncmp(t, K[i], strlen(K[i]))) return 0x7000u + (u32)i * 0x100; return 0; }   /* api-ms-* isn't there; programs then take the older way */
static void w_modname(u32 h, char *o, size_t n) { if (h == G_IMG) { const char *r = W->rel + strlen(W->home); snprintf(o, n, "C:\\GTAIV\\%s", r); for (char *q = o; *q; q++) if (*q == '/') *q = '\\'; } else snprintf(o, n, "C:\\GTAIV\\GTAIV.exe"); }
static void w_attr(u32 p, int k, u32 z, const char *path) { char q[600]; w_path(path, q, sizeof q); u64 t = 134000000000000000ull + (u64)(u32)plat_mtime(q) * 10000000ull; memset(gp(p, 36), 0, 36); p32(p, k == 2 ? 16 : 128); for (int i = 0; i < 3; i++) memcpy(gp(p + 4 + (u32)i * 8, 8), &t, 8); p32(p + 32, z); }
static int w_like(const char *p, const char *s) { if (!strcmp(p, "*.*")) p = "*"; for (; *p; p++, s++) { if (*p == '*') { while (*p == '*') p++; if (!*p) return 1; for (; *s; s++) if (w_like(p, s)) return 1; return 0; } if (!*s || (*p != '?' && tolower((u8)*p) != tolower((u8)*s))) return 0; } return !*s; }
static void w_lscb(void *u, const char *n, int dir) { wfile *f = u; if (!w_like(f->pat, n)) return; if (f->nl % 64 == 0) { char (*l)[128] = realloc(f->ls, (size_t)(f->nl + 64) * 128); if (!l) return; f->ls = l; } f->ls[f->nl][0] = dir ? 'd' : 'f'; snprintf(f->ls[f->nl] + 1, 127, "%s", n); f->nl++; }
static int w_findn(wfile *f, u32 o, int wide) { if (f->il >= f->nl) { W->err = 18; return 0; } char *n = f->ls[f->il++]; memset(gp(o, wide ? 592 : 320), 0, wide ? 592 : 320); p32(o, *n == 'd' ? 16 : 128); if (*n != 'd') { char q[600]; size_t z = 0; snprintf(q, sizeof q, "%s%s", f->name, n + 1); free(plat_get(q, &z)); p32(o + 32, (u32)z); } puts_a(o + 44, 127, n + 1, wide); return 1; }
static u32 w_find(const char *p, u32 o, int wide) { int i = 0; while (i < 24 && *W->f[i].name) i++; if (i == 24) return ~0u; wfile *f = &W->f[i]; memset(f, 0, sizeof *f); char q[600]; w_path(p, q, sizeof q); char *e = strrchr(q, '/'); if (!e) return ~0u; snprintf(f->pat, sizeof f->pat, "%s", e + 1); e[1] = 0; snprintf(f->name, sizeof f->name, "%s", q); plat_list(q, w_lscb, f); if (!w_findn(f, o, wide)) { w_close(f); W->err = 2; return ~0u; } return 0x100 + (u32)i * 4; }
static u32 w_lcmap(u32 fl, u32 s, u32 n, u32 d, u32 k) { if (n == ~0u) { n = 0; while (g16(s + n * 2)) n++; n++; } if (!k) return n; if (k < n) return 0; for (u32 i = 0; i < n; i++) { u32 v = g16(s + i * 2); if (v < 128) v = (u32)(fl & 0x100 ? tolower((int)v) : fl & 0x200 ? toupper((int)v) : (int)v); p16(d + i * 2, v); } return n; }
static u32 w_hash(const char *s) { u32 h = 0; for (; *s; s++) { u8 c = (u8)*s; if (c >= 'A' && c <= 'Z') c += 32; else if (c == '\\') c = '/'; h += c; h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; h += h << 15; return h < 2 ? h + 2 : h; }
static u32 w_vtable(void) { u32 v = G_TEB + 0xF200; for (u32 i = 0; i < 16; i++) p32(v + i * 4, w_import("?RunTick@ScriptThread@@MAEXXZ")); return v; }
static const struct { const char *n; int a; } WT[] = {
#define I(n, a, ...) { n, a },
#include "x86imp.inc"
#undef I
};
#define NWT (int)(sizeof WT / sizeof *WT)
static u32 w_import(const char *n) { for (int i = 0; i < NWT; i++) if (!strcmp(WT[i].n, n)) return T_IMP + (u32)i * 8; return 0; }
enum { WBASE = __COUNTER__ + 1 };
static void w_trap(cpu *c) {
  u32 ip = c->ip, r = c->r[AX]; int na = -1;
  if (ip >= T_NAT) {   /* one of the game's functions: the plugin hands over a record { result, count, values, ... } */
    int i = (int)(ip - T_NAT) / 16; if (i >= nwnat) gfault("it jumped nowhere (%X)", ip); u32 x = A(0), n = g32(x + 4), v = g32(x + 8), a[24] = { 0 }, ret[3]; if (n > 24) gfault("it passed too much to a function (%u)", n); for (u32 k = 0; k < n; k++) a[k] = g32(v + k * 4); memset(ret, 0, sizeof ret);
    int z = w_native(wnat[i].h, wnat[i].n, (int)n, a, ret); u32 o = g32(x); if (o && z > 0) for (int k = 0; k < z && k < 3; k++) p32(o + (u32)k * 4, ret[k]); goto out; }
  if (ip < T_IMP || (int)(ip - T_IMP) / 8 >= NWT) gfault("it jumped nowhere (%X)", ip);
  na = WT[(ip - T_IMP) / 8].a;
  switch ((ip - T_IMP) / 8) {
#define I(n, a, ...) case __COUNTER__ - WBASE: { __VA_ARGS__; } break;
#include "x86imp.inc"
#undef I
  }
out: c->r[AX] = r; c->ip = pop(c); if (na > 0) c->r[SP] += (u32)na * 4;
}
/* ---- loading ---- */
static u32 le32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; } static u32 le16(const u8 *p) { return (u32)(p[0] | p[1] << 8); }
/* What a plugin is, without running it. 0: can run here. Else why not, in plain words. Used by the app too. */
static int w_judge(const u8 *d, size_t n, char *why, size_t wn) {
  if (n < 0x100 || d[0] != 'M' || d[1] != 'Z') { snprintf(why, wn, "it isn't a Windows plugin"); return -1; } u32 pe = le32(d + 60); if (pe > n - 0x100 || memcmp(d + pe, "PE\0", 4)) { snprintf(why, wn, "it isn't a Windows plugin"); return -1; }
  if (le16(d + pe + 4) != 0x14C) { snprintf(why, wn, "it is made for 64-bit games"); return -1; } const u8 *o = d + pe + 24; u32 isz = le32(o + 56); if (isz > (12u << 20)) { snprintf(why, wn, "it is too big for the translator"); return -1; } if (le32(o + 92) > 14 && le32(o + 96 + 14 * 8)) { snprintf(why, wn, "it is a .NET program"); return -2; }
  if (!le32(o + 96 + 5 * 8)) { snprintf(why, wn, "it can only sit at one address"); return -1; } return 0; }
static int w_load(wplug *p, const u8 *d, size_t n) {
  if (w_judge(d, n, p->why, sizeof p->why)) return -1; const u8 *o = d + le32(d + 60) + 24, *s = d + le32(d + 60) + 24 + le16(d + le32(d + 60) + 20); int ns = (int)le16(d + le32(d + 60) + 6); p->isz = (le32(o + 56) + 0xFFF) & ~0xFFFu; p->img = G_IMG; p->heap = (G_IMG + p->isz + 0xFFFF) & ~0xFFFFu; u32 hs = le32(o + 60);
  if (hs > n || hs > p->isz) return -1; memcpy(p->mem + G_IMG, d, hs); for (int i = 0; i < ns && s + 40 <= d + n; i++, s += 40) { u32 va = le32(s + 12), rz = le32(s + 16), rp = le32(s + 20), vz = le32(s + 8); if (vz && rz > vz) rz = vz; if (rp > n || rz > n - rp || va > p->isz || rz > p->isz - va) return -1; memcpy(p->mem + G_IMG + va, d + rp, rz); }
  u32 dl = G_IMG - le32(o + 28); for (u32 r = G_IMG + le32(o + 96 + 40), e = r + le32(o + 96 + 44); r + 8 <= e;) { u32 pg = g32(r), z = g32(r + 4); if (z < 8) break; for (u32 k = r + 8; k + 2 <= r + z; k += 2) { u32 v = g16(k), a = G_IMG + pg + (v & 0xFFF); if (v >> 12 == 3) p32(a, g32(a) + dl); } r += z; }
  if (le32(o + 96 + 8)) for (u32 i = G_IMG + le32(o + 96 + 8); g32(i + 12); i += 20) { char lib[64]; snprintf(lib, sizeof lib, "%s", gs(G_IMG + g32(i + 12))); u32 l = g32(i) ? g32(i) : g32(i + 16), t = g32(i + 16); for (u32 k = 0;; k += 4) { u32 v = g32(G_IMG + l + k); if (!v) break; char nm[120]; if (v >> 31) snprintf(nm, sizeof nm, "#%u", v & 0xFFFF); else snprintf(nm, sizeof nm, "%s", gs(G_IMG + v + 2)); u32 a = w_import(nm); if (!a) { if (!strncmp(nm, "?m_", 3) || !strncmp(nm, "??_7", 4)) a = w_vtable(); else { static char miss[300][120]; static int nm_; int q = 0; while (q < nm_ && strcmp(miss[q], nm)) q++; if (q == nm_ && nm_ < 300) snprintf(miss[nm_++], 120, "%s", nm); a = T_RET + 0x10 + (u32)q; if (!*p->need) snprintf(p->need, sizeof p->need, "%.40s (%.16s)", nm, lib); } } p32(G_IMG + t + k, a); } }
  if (le32(o + 96 + 72)) { u32 t = G_IMG + le32(o + 96 + 72); p->tls = g32(t); p->tlsn = g32(t + 4) - p->tls; if (p->tlsn > 0x10000) p->tlsn = 0; u32 x = g32(t + 8); if (x) p32(x, 0); }
  /* the game's program, as far as a plugin gets to see it: a header and nothing else */
  u32 g = G_EXE; p16(g, 0x5A4D); p32(g + 60, 0x80); p32(g + 0x80, 0x4550); p16(g + 0x84, 0x14C); p16(g + 0x86, 1); p32(g + 0x88, 0x4D000000); p16(g + 0x94, 224); p16(g + 0x98, 0x10B); p32(g + 0x98 + 16, 0x1000); p32(g + 0x98 + 28, G_EXE); p32(g + 0x98 + 56, 0x20000); memcpy(gp(g + 0x178, 6), ".text", 6); p32(g + 0x180, 0x1000); p32(g + 0x184, 0x1000);
  p->cur = w_thread(0, 0, 0, 0); cpu *c = &p->t[p->cur].c; u32 a[3] = { G_IMG, 1, 0 }; if (le32(o + 16)) { u32 r = w_callg(c, G_IMG + le32(o + 16), 0, 3, a); if (!(r & 0xFF)) { snprintf(p->why, sizeof p->why, "it didn't want to start"); p->t[p->cur].on = 0; return -1; } } p->t[p->cur].on = 0; return 0; }
static void w_end(wplug *p) { p->dead = 1; for (int i = 0; i < 24; i++) if (*p->f[i].name) w_close(&p->f[i]); plat_unmem(p->mem, WSIZE); p->mem = 0; }
static void w_enter(wplug *p) { W = p; GM = p->mem; GZ = WSIZE; p->depth = 0; p->yield = 0; }
/* 0: running or waiting. 1: nothing of it is left to run. -1: it had to stop, see why */
static int w_frame(wplug *p, double budget) {
  if (p->dead) return -1; w_enter(p); jmp_buf j, *old = g_jb; g_jb = &j; if (setjmp(j)) { g_jb = old; snprintf(p->why, sizeof p->why, "%s", g_why); w_end(p); return -1; }
  double t0 = plat_now(); int any = 0; for (int i = 0; i < WTHR; i++) { wthr *t = &p->t[i]; if (!t->on) continue; any = 1; if (t->until > t0) continue; p->cur = i; p->yield = 0; cpu *c = &t->c;
    if (t->tick) { u32 a = (u32)(t0 * 1000); w_callg(c, g32(g32(t->obj) + 12), t->obj, 1, &a); continue; }
    for (u32 k = 1; !p->yield && t->on; k++) { if (c->ip < G_TEB) { if (c->ip == T_RET) { t->on = 0; break; } w_trap(c); } else step1(c); if (!(k & 4095) && plat_now() - t0 > budget) break; } }
  g_jb = old; return any ? 0 : 1; }
static wplug *w_start(const char *mod, const char *home, const char *rel, char *why, size_t wn) {
  size_t n = 0; u8 *d = (u8 *)plat_get(rel, &n); wplug *p = calloc(1, sizeof *p); if (!d || !p || !(p->mem = plat_mem(WSIZE))) { snprintf(why, wn, "there is no memory left for it"); free(d); free(p); return 0; }
  snprintf(p->mod, sizeof p->mod, "%s", mod); snprintf(p->home, sizeof p->home, "%s", home); snprintf(p->rel, sizeof p->rel, "%s", rel); p->born = plat_now(); w_enter(p); jmp_buf j, *old = g_jb; g_jb = &j; int bad = setjmp(j); if (bad) snprintf(p->why, sizeof p->why, "%s", g_why); else { g_why[0] = 0; bad = w_load(p, d, n); } g_jb = old; free(d);
  if (bad) { if (strstr(p->why, "jumped nowhere") && *p->need) snprintf(p->why, sizeof p->why, "it needs %s", p->need); snprintf(why, wn, "%s", *p->why ? p->why : "its file is damaged"); w_end(p); free(p); return 0; } return p; }

/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* A stand-in for the PC program of any Unreal game, for players who don't have it.
 *
 * What a plugin wants from an Unreal game is mostly the engine itself: the list of all objects, the table of names, the world, the
 * engine object, and the one function every event goes through. uefind has already found those in the console's game, and Unreal lays
 * them out the same on both. So the stand-in holds the pieces of code people search for to find them on a PC, each pointing at a
 * place that leads to the console's own. A plugin with fixed addresses instead of a search is watched: the way it uses an
 * unknown place says which of these it is. No game and no plugin is named here.
 * The search patterns are Unreal's own code as PC compilers write it; most are listed in patternsleuth by trumank (MIT OR Apache-2.0,
 * https://github.com/trumank/patternsleuth). */
#include "pe.h"
#include "gmap.h"
#include "../uefind.h"
#include "../engine.h"
#include "../box.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
static inline int an_(int c) { return (c >= 48 && c < 58) || ((c | 32) >= 97 && (c | 32) < 123); }
#include <sys/mman.h>
#include "../hookcode.h"
extern u64 pe_game_at, pe_game_n;
enum { T_ARR, T_ITEMS, T_NAMES, T_ENGINE, T_WORLD, T_MALLOCED, T_ONE, T_PE, T_STR, T_FREE, T_ANY, T_N };
#define DATA 0x100000u
static const u32 DA[] = { [T_ARR] = DATA, [T_ITEMS] = DATA + 0x10, [T_NAMES] = DATA + 0x1000, [T_ENGINE] = DATA + 0x20000, [T_WORLD] = DATA + 0x20100, [T_MALLOCED] = DATA + 0x20200, [T_ONE] = DATA + 0x20300, [T_PE] = 0x80000, [T_STR] = 0x80100, [T_FREE] = 0x80200, [T_ANY] = 0x80300 };
/* | marks four bytes that lead to the place; @ at the start: the place is right here */
static const struct { int t; const char *p; } PT[] = {
  { T_ARR, "8B 05 ?? ?? ?? ?? 3B 05 ?? ?? ?? ?? 75 05 48 8D 15 ?? ?? ?? ?? 48 8D 0D | E8 ?? ?? ?? ?? 48 8D 05 ?? ?? ?? ??" }, { T_ARR, "74 10 48 8D 0D | C6 05 ?? ?? ?? ?? 01 E8 ?? ?? ?? ?? C6 05 ?? ?? ?? ?? 01" }, { T_ARR, "75 10 48 8B D3 48 8D 0D | E8 ?? ?? ?? ?? 45 33 C9 4C 89 74 24 20" }, { T_ARR, "45 84 C0 48 C7 41 10 00 00 00 00 B8 FF FF FF FF 4C 8D 1D | 89 41 08 4C 8B D1 4C 89 19 0F 45 05 ?? ?? ?? ?? FF C0 89 41 08 3B 05 ?? ?? ?? ??" },
  { T_ITEMS, "48 8B 05 | 48 8B 0C C8 48 8D 04 D1 48 85 C0 74 03" }, { T_ITEMS, "48 8B 05 | 48 8B 0C C8 4C 8D 04 D1 EB 03" }, { T_ITEMS, "4C 8B 05 | 45 3B 88 14 00 00 00" }, { T_ITEMS, "48 8D 1D | 39 44 24 68" },
  { T_NAMES, "48 8D 0D | E8 ?? ?? ?? ?? C6 05 ?? ?? ?? ?? 01 0F 10 03" }, { T_NAMES, "48 8D 0D | E8 ?? ?? ?? ?? 4C 8B C0 C6 05 ?? ?? ?? ?? 01" }, { T_NAMES, "74 09 4C 8D 05 | EB 16 48 8D 0D | E8 ?? ?? ?? ?? 4C 8B C0" }, { T_NAMES, "48 8D 05 | EB 13 48 8D 0D | E8 ?? ?? ?? ?? C6 05 ?? ?? ?? ?? 01" }, { T_NAMES, "4C 8D 05 | EB 16 48 8D 0D | E8 ?? ?? ?? ??" },
  { T_WORLD, "48 8B 1D | 48 85 DB 74 33 41 B0 01" }, { T_WORLD, "48 8B 05 | 48 3B C3 48 0F 44 C6 48 89 05 ?? ?? ?? ?? E8 ?? ?? ?? ??" }, { T_WORLD, "48 89 05 | 48 8B 8F 98 00 00 00 48 85 C9" }, { T_WORLD, "48 8B 05 | 48 8B 88 20 02 00 00 48 85 C9 74 06 48 8B 49 70" }, { T_WORLD, "0F 2E 05 ?? ?? ?? ?? 74 10 48 8B 1D | 48 85 DB 74" }, { T_WORLD, "48 8B 1D | 48 85 DB 74 0D 48 8B 03" },
  { T_ENGINE, "48 8B 0D | 41 B8 01 00 00 00 0F 28 F3" }, { T_ENGINE, "48 8B 0D | 48 85 C9 74 1E 48 8B 01 FF 90 ?? ?? ?? ??" }, { T_ENGINE, "48 89 05 | 48 85 C9 74 05 E8 ?? ?? ?? ?? 48 8D 4D ?? E8 ?? ?? ?? ??" }, { T_ENGINE, "48 8B 15 | F2 0F 5A D7 48 8B" }, { T_ENGINE, "48 8B 0D | 66 0F 5A C9 48 8B 01 FF 90 80 02 00 00" },
  { T_STR, "E8 | BD 01 00 00 00 41 39 6E 08 0F 8E ?? ?? ?? ??" }, { T_STR, "E8 | 48 8B 4C 24 20 8B FD 48 85 C9 74 05" }, { T_STR, "E8 | 41 BE 01 00 00 00 44 39 75 08 48 0F 8E" }, { T_STR, "48 8D 54 24 40 48 8D 4C 24 30 E8 | 83 7C 24 48 00" },
  { T_FREE, "E8 | 48 8B 5C 24 30 48 83 C4 20 5F C3 48 85 C9 74 05" }, { T_FREE, "48 85 C9 74 05 E8 | 48 8B 4C 24 20 48 85 C9 74 05 E8 | 4C 8D 9C 24" },
  { T_PE, "@40 55 56 57 41 54 41 55 41 56 41 57 48 81 EC 10 01 00 00 48 8D 6C 24 20 48 89 9D 38 01 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C5 48 89 85 E0 00 00 00 8B 41 0C 45 33 F6" } };
static struct { u8 *b; ue_profile f; int on; u8 *img; u32 n; } U; static struct { u32 a; u64 to; } seen_[64]; static int ns_; static u64 slot_[2];
int pu_on(void) { return U.on; } int pu_code(u32 rva, void *to, u32 n) { if (!U.on) return -1; memset(to, 0, n); if (rva < U.n) memcpy(to, U.img + rva, U.n - rva < n ? U.n - rva : n); return 0; }
static int get(const void *a, void *o, size_t n) { return (u64)a < 0x10000 || (u64)a >> 47 ? -1 : plat_code_read(a, o, n); } static u64 q8(const void *a) { u64 v = 0; return get(a, &v, 8) ? 0 : v; } static u32 q4(const void *a) { u32 v = 0; return get(a, &v, 4) ? 0 : v; }
/* a name's text, from the game's own table */
static int name(u32 id, char *o, int cap) { *o = 0; u8 *e = (u8 *)q8(U.b + U.f.names + U.f.nblk + (id >> 16) * 8ull); u16 h; if (!e || get(e + (id & 0xFFFF) * 2, &h, 2)) return -1; int n = h >> 6; if (n < 1 || n > 1023 || n >= cap) return -1; if (h & 1) { u16 w[1024]; if (get(e + (id & 0xFFFF) * 2 + 2, w, (size_t)n * 2)) return -1; for (int i = 0; i < n; i++) o[i] = w[i] < 128 ? (char)w[i] : '?'; } else if (get(e + (id & 0xFFFF) * 2 + 2, o, (size_t)n)) return -1; o[n] = 0; return n; }
static u64 obj(int i) { u8 *c = (u8 *)q8((void *)(q8(U.b + U.f.items) + (u64)(i >> 16) * 8)); return c ? q8(c + (size_t)(i & 0xFFFF) * U.f.stride + U.f.obj_at) : 0; }
static int count(void) { u32 v[2]; return q8(U.b + U.f.items) && !get(U.b + U.f.items + 0x10, v, 8) && v[1] <= v[0] && v[0] < 1 << 26 ? (int)v[1] : 0; }
static int is_obj(u64 p) { if (p & 7 || p < 0x10000) return 0; u8 h[0x30]; if (get((void *)p, h, sizeof h)) return 0; u32 i = *(u32 *)(h + 12); return (int)i < count() && obj((int)i) == p; }
int pu_isobj(u64 p) { return U.on && is_obj(p); } int pu_func(void) { return U.on ? (int)U.f.func : 0; }
static int kind(u64 p, char *o, int cap) { u64 c = q8((void *)(p + 0x10)); return c ? name(q4((void *)(c + 0x18)), o, cap) : -1; }
/* FName::ToString(FString &): Unreal's own is folded away in many console builds, so this is one. Room it needs comes from here, and pu_free gives it back */
void *pe_big(u64 n); int pe_unbig(void *p);
static MS void *to_string(const u32 *id, struct { u16 *d; s32 n, max; } *o) { char t[1100]; int n = name(id[0], t, 1024); if (n < 0) n = 0; if (id[1]) n += snprintf(t + n, 24, "_%u", id[1] - 1); if (o->max < n + 1) { u16 *d = pe_big((u64)(n + 1) * 2); if (!d) return o; if (o->d) pe_unbig(o->d); o->d = d; o->max = n + 1; } for (int i = 0; i <= n; i++) o->d[i] = i < n ? (u8)t[i] : 0; o->n = n ? n + 1 : 0; return o; }
u64 pe_bridge(u64); static MS void let_go(void *p) { if (!p || pe_unbig(p) || !U.f.fmem_free) return; ((MS void (*)(void *))pe_bridge((u64)U.b + U.f.fmem_free))(p); }
static u64 event_fn(void) { u64 o = obj(1); u64 vt = o ? q8((void *)o) : 0; return vt ? q8((void *)(vt + (u64)U.f.pe_slot * 8)) : 0; }
/* the two variables that point at the world and the engine: whichever of the game's own hold such an object */
static int find_slots(void) {
  u64 lo = U.f.items < U.f.names ? U.f.items : U.f.names, hi = U.f.items > U.f.names ? U.f.items : U.f.names; lo = lo > 32u << 20 ? lo - (32u << 20) : 0; hi += 32u << 20; u64 w[64], en[16]; int nw = 0, ne = 0; char k[128];
  for (int i = 0, n = count(); i < n; i++) { u64 p = obj(i); if (!p || q4((void *)(p + 8)) & 0x30 || kind(p, k, sizeof k) < 5) continue; size_t z = strlen(k); if (!strcmp(k, "World") && nw < 64) w[nw++] = p; else if (z > 9 && !strcmp(k + z - 10, "GameEngine") && ne < 16) en[ne++] = p; }
  u64 *b = malloc(65536); if (!b) return nw; int cw = 0, ce = 0; for (u64 a = lo & ~0xFFFFull; a < hi; a += 65536) { if (get(U.b + a, b, 65536)) { int any = 0; for (int k = 0; k < 16; k++) if (get(U.b + a + (u64)k * 4096, (u8 *)b + k * 4096, 4096)) memset((u8 *)b + k * 4096, 0, 4096); else any = 1; if (!any) continue; } for (int i = 0; i < 8192; i++) { if (!b[i]) continue; for (int j = 0; j < nw; j++) if (b[i] == w[j]) { if (!cw++) slot_[0] = (u64)U.b + a + (u64)i * 8; break; } for (int j = 0; j < ne; j++) if (b[i] == en[j]) { if (!ce++) slot_[1] = (u64)U.b + a + (u64)i * 8; break; } } } free(b);
  pe_log("unreal: %d worlds, %d places hold one; %d engines, %d places hold one", nw, cw, ne, ce); return nw;
}
/* A PC keeps 24 bytes for each object in the list, many console builds pack it to 20. Plugins count in 24, so they get a copy in that
 * shape, brought up to date all the time */
#define PCS 24
static u8 sha[0x40] __attribute__((aligned(16))); static u8 *chs[64]; static int sh_on; static pthread_mutex_t rl_ = PTHREAD_MUTEX_INITIALIZER;
/* Object number 0 (the engine's core package) is shown as a copy whose table of functions is laid out the PC's way and sits in the
 * stand-in: plugins walk the table of the first object they find to learn which entry is the one every event goes through. */
#define VS_AT 0x70000u
#define VS_N 0x160
static u8 px_[0x400] __attribute__((aligned(16))); static u64 pxo_, pvt_[VS_N], rvt_[VS_N]; static int pc_pe_ = -1;
int pe_pair(u64 vt);
static void front(void) { u64 o = obj(0); if (!o || pxo_) return; for (int n = 0x400; n >= 0x30; n -= 8) if (!get((void *)o, px_, (size_t)n)) break; u64 vt = q8((void *)o); if (!vt) return; int k = pe_pair(vt); if (k < 0) k = 0; if ((int)U.f.pe_slot <= k) k = VS_N;
  for (int i = 0; i < VS_N; i++) { int c = i + (i > k); rvt_[i] = q8((void *)(vt + (u64)c * 8)); pvt_[i] = (u64)pe_g.base + (c == (int)U.f.pe_slot ? DA[T_PE] : VS_AT + (u32)i * 16); if (c == (int)U.f.pe_slot) pc_pe_ = i; } *(u64 *)px_ = (u64)pvt_; __sync_synchronize(); pxo_ = o; }
u64 pu_real(u64 v) { return v == (u64)px_ && pxo_ ? pxo_ : v; }
static void refresh(void) { const u8 *it = U.b + U.f.items; u8 *const *from = *(u8 *const *const *)it; int n = count(), same = U.f.stride == PCS; if (!from || !n) return; int m = (int)U.f.stride < PCS ? (int)U.f.stride : PCS, nc = (n + 65535) >> 16; if (nc > 64) nc = 64; if (pe_g.base) front();
  for (int c = 0; c < nc; c++) { const u8 *s = from[c]; if (!s) break; if (same && c) { chs[c] = (u8 *)s; continue; } if (!chs[c]) { u8 *d = calloc(65536, PCS); if (!d) return; chs[c] = d; } int k = n - (c << 16); if (k > 65536) k = 65536; for (int i = !c && pxo_; i < k; i++) { u8 *d = chs[c] + (size_t)i * PCS; const u8 *q = s + (size_t)i * U.f.stride; if (*(u64 *)d != *(const u64 *)q || *(u64 *)(d + 8) != *(const u64 *)(q + 8)) memcpy(d, q, (size_t)m); } if (!c && pxo_) { if (U.f.obj_at) { memcpy(chs[0], s, 8); if (m > 16) memcpy(chs[0] + 16, s + 16, (size_t)m - 16); *(u64 *)(chs[0] + 8) = (u64)px_; } else { memcpy(chs[0] + 8, s + 8, (size_t)m - 8); *(u64 *)chs[0] = (u64)px_; } } }
  memcpy(sha, it - 0x10, 0x10); *(void **)(sha + 0x10) = chs; if (same) { memcpy(sha + 0x18, it + 8, 8); memcpy(sha + 0x20, it + 0x10, 16); return; } *(int *)(sha + 0x20) = 64 << 16; __sync_synchronize(); *(int *)(sha + 0x24) = n < nc << 16 ? n : nc << 16; *(int *)(sha + 0x28) = 64; *(int *)(sha + 0x2C) = nc; }
void pu_ready(void) { if (!U.on || !sh_on) return; pthread_mutex_lock(&rl_); refresh(); pthread_mutex_unlock(&rl_); }
static void *keep_up(void *u) { (void)u; for (;;) { usleep(50000); pthread_mutex_lock(&rl_); refresh(); pthread_mutex_unlock(&rl_); } return 0; }
static u64 place(int t) { if (sh_on && (t == T_ARR || t == T_ITEMS)) return (u64)sha + (t == T_ITEMS ? 0x10 : 0); switch (t) { case T_ARR: return (u64)U.b + U.f.items - 0x10; case T_ITEMS: return (u64)U.b + U.f.items; case T_NAMES: return (u64)U.b + U.f.names; case T_WORLD: return slot_[0]; case T_ENGINE: return slot_[1]; case T_PE: return event_fn(); default: return 0; } }
/* asked by the loader: where a data address of the stand-in is on the console; 0 unknown */
u64 pu_var(u32 a) { if (!U.on) return 0; if (a - DA[T_ARR] < 0x40) return place(T_ARR) + (a - DA[T_ARR]); if (a - DA[T_NAMES] < 0x18000) return place(T_NAMES) + (a - DA[T_NAMES]); if (a - DA[T_WORLD] < 8 && slot_[0]) return slot_[0] + (a - DA[T_WORLD]); if (a - DA[T_ENGINE] < 8 && slot_[1]) return slot_[1] + (a - DA[T_ENGINE]); for (int i = 0; i < ns_; i++) if (a - seen_[i].a < 0x40 || (seen_[i].to == place(T_NAMES) && a - seen_[i].a < 0x18000)) { if (seen_[i].to == slot_[0] && a - seen_[i].a >= 8) continue; return seen_[i].to + (a - seen_[i].a); } return 0; }
static u64 learnt(u32 a, int t, const char *n) { u64 to = place(t); if (!to || ns_ == 64) return 0; seen_[ns_].a = a; seen_[ns_].to = to; __sync_synchronize(); ns_++; pe_log("unreal: from how the plugin uses it, +%x is %s", a, n); return to; }
/* an unknown address read by an instruction: size bytes, at disp from a register, with or without an index */
static struct { u64 ip; u32 a; int at, scan; } rd_[64]; static int nrd_;   /* which piece of code read which unknown place first */
/* one piece of code that reads many different places is searching, not using a variable it knows: what was taken from it is given back */
static int searching(u64 ip, u32 a) { for (int i = 0; i < nrd_; i++) if (rd_[i].ip == ip) { if (rd_[i].scan) return 1; if (rd_[i].a == a) return 0; rd_[i].scan = 1; if (rd_[i].at >= 0) { seen_[rd_[i].at].a = 0xFFFFFF00u; pe_log("unreal: the plugin is searching the game's data itself, +%x wasn't meant", rd_[i].a); } return 1; } if (nrd_ == 64) return 1; rd_[nrd_].ip = ip; rd_[nrd_].a = a; rd_[nrd_].at = -1; rd_[nrd_].scan = 0; nrd_++; return 0; }
u64 pu_guess(u64 ip, u32 a, u32 base, int disp, int size, int indexed) { if (!U.on || searching(ip, base)) return 0; u64 t = 0; int was = ns_; if (size == 4 && disp == 0x14 && !indexed) t = learnt(base, T_ITEMS, "the object list"); else if (size == 4 && disp == 0x24 && !indexed) t = learnt(base, T_ARR, "the object list"); else if (size == 8 && indexed && disp == 0x10) t = learnt(base, T_NAMES, "the name table"); else if (size == 8 && !disp && !indexed) t = learnt(base, T_WORLD, "the world"); if (t && ns_ > was) for (int i = 0; i < nrd_; i++) if (rd_[i].ip == ip) rd_[i].at = was; return t ? pu_var(a) : 0; }
/* a call into the stand-in, or into nowhere: what is it, by what it's given? own: answered here, already in the plugin's way */
u64 pu_call(u32 a, u64 c, u64 d, int *own) {
  *own = 1; if (!U.on) return 0; if (a == DA[T_STR]) return (u64)to_string; if (a == DA[T_FREE]) return (u64)let_go; *own = 0; if (a == DA[T_PE]) return event_fn(); if (a - VS_AT < VS_N * 16) return a & 15 ? 0 : rvt_[(a - VS_AT) / 16]; for (u32 i = 0; i < sizeof PT / sizeof *PT; i++) if (*PT[i].p == '@' && a == 0x1000 + i * 0x100) return PT[i].t == T_PE ? event_fn() : 0;
  char k[64]; if (is_obj(c) && is_obj(d) && kind(d, k, sizeof k) > 7 && strstr(k, "Function")) return event_fn(); *own = 1; struct { u64 p; s32 n, m; } s; u32 id[2]; if (!get((void *)c, id, 8) && !get((void *)d, &s, 16) && id[1] < 0x1000000 && s.n >= 0 && s.m >= s.n && s.m < 1 << 20 && name(id[0], k, sizeof k) > 0) return (u64)to_string; return 0;
}
/* ---- plugins that study the game before they touch it ----
 * Some know no address at all. They look at a class's default object, take the functions in its table that lie in "the program", and tell
 * them apart by the text one of them uses or by the shape of its code. For those, the default objects of the classes a plugin names get a
 * table of their own: the same functions in the same order, each through a small piece of real code inside the stand-in that goes on to
 * the game's. The game itself can go through it too. A piece says what its function uses, for the texts this plugin asks about. */
#define EX_AT 0x10000u
#define EX_N 0x60000u
#define EX_FN 512          /* pieces with an entry in the list of functions, 12 bytes each, at the start */
#define TX_AT 0x89000u     /* the texts, among the stand-in's own */
static struct { int on; u8 *z; u32 at, nf; u32 key[1024], nkey; u64 *vt[512]; u64 from[512]; int nvt; struct { u32 at, n; } tx[32]; int ntx; struct { u64 use; int t; } us[128]; int nus; struct { u64 to; u32 at; } ht[16384]; int done, seen; } X;
static u32 hsh(const char *s) { u32 h = 2166136261u; while (*s) h = (h ^ (u8)*s++) * 16777619u; return h ? h : 1; }
static int wanted(const char *s) { u32 h = hsh(s); for (u32 i = h & 1023; X.key[i]; i = (i + 1) & 1023) if (X.key[i] == h) return 1; return 0; }
u64 pu_thru(u64 v) { u64 a = v - (u64)X.z; return X.z && a < EX_N && a >= EX_FN * 12 && !(a & 15) && *(u16 *)v == 0x25FF && !*(u32 *)(v + 2) ? *(u64 *)(v + 6) : v; }
/* does this function reach that instruction? straight through its code, up to where nothing jumps any further */
static int reaches(u64 f, u64 to) { if (to < f || to - f > 0x6000) return 0; u8 b[4096 + 16]; u64 at = 0, far = f; int have = 0; for (u64 p = f; p <= to;) { if (!have || p + 16 > at + sizeof b) { at = p; if (get((void *)at, b, sizeof b) && get((void *)at, b, 16)) return 0; have = 1; } const u8 *q = b + (p - at); if (p == to) return 1; hk_ins x; if (hk_dec(q, &x) < 0) return 0; u64 nx = p + x.len;
    u64 t = 0; if (x.rel && !(!x.map && x.op == 0xE8)) { t = x.map || x.op == 0xE9 ? nx + (s64)*(s32 *)(q + x.rel) : nx + (s64)(int8_t)q[x.rel]; if (t > far && t - f < 0x6000) far = t; } if (x.stop && nx > far) return 0; p = nx; } return 0; }
static u32 piece(u64 to, int pe) {
  u32 h = (u32)(to * 0x9E3779B97F4A7C15ull >> 50); while (X.ht[h].to && X.ht[h].to != to) h = (h + 1) & 16383; if (X.ht[h].to) return X.ht[h].at; if (X.at + 256 > EX_N || X.nus < 0) return 0; u32 a = X.at; u8 *p = X.z + a, *q = p + 14; p[0] = 0xFF; p[1] = 0x25; memset(p + 2, 0, 4); memcpy(p + 6, &to, 8); int n = 0;
  for (int i = 0; i < X.nus && n < 8; i++) if (reaches(to, X.us[i].use)) { s32 r = (s32)(X.tx[X.us[i].t].at - (EX_AT + (u32)(q - X.z) + 7)); *q++ = 0x48; *q++ = 0x8D; *q++ = 0x0D; memcpy(q, &r, 4); q += 4; n++; }
  if (pe) { u32 fo = U.f.fflags ? (u32)U.f.fflags : 0xB0, bit[] = { 0x400, 0x400000 }; for (int i = 0; i < 2; i++) { *q++ = 0xF7; *q++ = 0x80; memcpy(q, &fo, 4); memcpy(q + 4, bit + i, 4); q += 8; } n++; } *q++ = 0xC3; X.at = ((u32)(q - X.z) + 15) & ~15u;
  if (n && X.nf < EX_FN) { u32 *e = (u32 *)(X.z + X.nf * 12); e[1] = EX_AT + X.at; e[2] = TX_AT - 16; __sync_synchronize(); e[0] = EX_AT + a; X.nf++; } X.ht[h].at = EX_AT + a; __sync_synchronize(); X.ht[h].to = to; return EX_AT + a; }
static u64 *table(u64 vt) { for (int i = 0; i < X.nvt; i++) if (X.from[i] == vt) return X.vt[i]; if (X.nvt == 512) return 0; u64 t[2 + 0x200]; int n = 0; if (get((void *)(vt - 16), t, 16)) return 0; while (n < 0x200 && !get((void *)(vt + (u64)n * 8), t + 2 + n, 8) && t[2 + n] - pe_game_at < pe_game_n) { if (n > 4 && !t[2 + n]) break; n++; } if (n < 4) return 0;
  u64 *c = malloc((size_t)(n + 3) * 8); if (!c) return 0; c[0] = t[0]; c[1] = t[1]; c[n + 2] = 0; for (int i = 0; i < n; i++) { u32 a = piece(t[2 + i], i == (int)U.f.pe_slot); c[2 + i] = a ? (u64)pe_g.base + a : t[2 + i]; } X.from[X.nvt] = vt; X.vt[X.nvt] = c + 2; X.nvt++; return c + 2; }
static void study_pass(void) { char k[256]; int n = count(), c = X.done > 256 ? X.done - 256 : 0; for (int i = c; i < n; i++) { u64 o = obj(i); if (!o || name(q4((void *)(o + 0x18)), k, sizeof k) < 3) continue; if (!strncmp(k, "Default__", 9)) { if (!wanted(k + 9)) continue; u64 v = q8((void *)o); if (v - pe_game_at >= pe_game_n) continue; u64 *t = table(v); if (t) { *(volatile u64 *)o = (u64)t; X.seen++; } }
    else if (U.f.func && wanted(k) && kind(o, k, sizeof k) == 8 && !strcmp(k, "Function")) { u64 *f = (u64 *)(o + U.f.func), v = q8(f); if (v - pe_game_at < pe_game_n) { u32 a = piece(v, 0); if (a) *(volatile u64 *)f = (u64)pe_g.base + a; } } } X.done = n; }
static void *study_on(void *u) { (void)u; for (int i = 0; i < 100; i++) { sleep(i < 20 ? 1 : 5); study_pass(); } return 0; }
/* where the game's code uses one of these texts */
static void find_uses(void) {
  enum { C = 1 << 16 }; u8 *b = malloc(C + 64); if (!b) return; struct { u64 at; int t; } w[64]; int nw = 0; for (u64 a = 0; a < pe_game_n; a += C) { size_t z = pe_game_n - a < C + 64 ? (size_t)(pe_game_n - a) : C + 64; if (get(U.b + a, b, z)) { int any = 0; for (size_t k = 0; k < z; k += 4096) if (get(U.b + a + k, b + k, z - k < 4096 ? z - k : 4096)) memset(b + k, 0, z - k < 4096 ? z - k : 4096); else any = 1; if (!any) continue; }
    for (int t = 0; t < X.ntx; t++) { const u8 *s = U.img + X.tx[t].at; u16 f = *(u16 *)s; for (size_t i = 0; i + X.tx[t].n <= z && i < C; i += 2) if (*(u16 *)(b + i) == f && !memcmp(b + i, s, X.tx[t].n) && nw < 64) { w[nw].at = (u64)U.b + a + i; w[nw++].t = t; } } }
  if (nw) for (u64 a = 0; a < pe_game_n; a += C) { size_t z = pe_game_n - a < C + 64 ? (size_t)(pe_game_n - a) : C + 64; if (get(U.b + a, b, z)) { int any = 0; for (size_t k = 0; k < z; k += 4096) if (get(U.b + a + k, b + k, z - k < 4096 ? z - k : 4096)) memset(b + k, 0, z - k < 4096 ? z - k : 4096); else any = 1; if (!any) continue; }
    for (size_t i = 0; i + 7 <= z && i < C; i++) if ((b[i] & 0xFB) == 0x48 && b[i + 1] == 0x8D && (b[i + 2] & 0xC7) == 5) { u64 t = (u64)U.b + a + i + 7 + (s64)*(s32 *)(b + i + 3); for (int k = 0; k < nw; k++) if (w[k].at == t && X.nus < 128) { X.us[X.nus].use = (u64)U.b + a + i; X.us[X.nus++].t = w[k].t; } } } free(b); }
void pu_study(const u8 *d, size_t n) {
  if (!U.on || !pe_g.on) return; static const char K[] = "\0Default__Object"; int hit = 0; for (size_t i = 0; i + sizeof K <= n && !hit; i++) hit = !d[i] && !memcmp(d + i, K, sizeof K); if (!hit) return; int first = !X.on;
  if (first) { X.z = plat_exec(pe_g.base + EX_AT, EX_N); if (!X.z) { pe_log("unreal: no room to show the plugin the game's tables"); return; } memset(X.z, 0, EX_N); for (u32 i = 0; i < EX_FN; i++) *(u32 *)(X.z + i * 12) = 0xFFFFFFF0u; X.at = (EX_FN * 12 + 15) & ~15u; U.img[TX_AT - 16] = 1; }
  for (size_t i = 0; i + 3 < n; i++) { size_t k = 0; char s[96]; while (i + k < n && k < 95 && (an_(d[i + k]) || d[i + k] == '_')) { s[k] = (char)d[i + k]; k++; } if (k >= 3 && k < 95 && i + k < n && !d[i + k] && X.nkey < 900) { s[k] = 0; if (!wanted(s)) { u32 h = hsh(s), q = h & 1023; while (X.key[q]) q = (q + 1) & 1023; X.key[q] = h; X.nkey++; } } i += k; }
  if (first) { u32 at = TX_AT; for (size_t i = 0; i + 16 < n; i++) { size_t k = 0; while (i + k * 2 + 1 < n && d[i + k * 2] > 31 && d[i + k * 2] < 127 && !d[i + k * 2 + 1]) k++; if (k < 6) continue; size_t z = k * 2 + 2; for (size_t st = 0; st < (d[i + 1] ? 0 : 2) && k - st >= 6; st++) if (X.ntx < 32 && z < 200 && at + z < PU_IMP + 0x8000) { memcpy(U.img + at, d + i + st * 2, z - st * 2); X.tx[X.ntx].at = at; X.tx[X.ntx++].n = (u32)(z - st * 2); at = (at + (u32)z + 15) & ~15u; } i += z - 2; } find_uses(); }
  X.on = 1; study_pass(); pe_log("unreal: the plugin studies the game: %d default objects shown to it, %d of its texts used in the game's code", X.seen, X.nus); if (!first) return; { u8 *q = pe_g.base; mprotect(q, 0x10000, PROT_READ | PROT_WRITE); *(u32 *)(q + 128 + 24 + 112 + 24) = EX_AT; *(u32 *)(q + 128 + 24 + 112 + 28) = EX_FN * 12; mprotect(q, 0x10000, PROT_READ); }
  pthread_t th; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 1 << 17); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED); pthread_create(&th, &at, study_on, 0); }
static void make(void) {
  for (u32 i = 0; i < sizeof PT / sizeof *PT; i++) { u32 at = 0x1000 + i * 0x100; const char *p = PT[i].p; if (*p == '@') p++; while (*p) { if (*p == ' ') { p++; continue; } if (*p == '|') { s32 r = (s32)DA[PT[i].t] - (s32)(at + 4); memcpy(U.img + at, &r, 4); at += 4; p++; continue; }
      if (*p == '?') { int k = 0; const char *q = p; while (k < 4 && q[0] == '?') { k++; q += 2; while (*q == ' ') q++; } if (k == 4) { s32 r = (s32)DA[T_ONE] - (s32)(at + 4); if (U.img[at - 1] == 0xE8) r = (s32)DA[T_ANY] - (s32)(at + 4); memcpy(U.img + at, &r, 4); at += 4; } else at += k; p = q; continue; } U.img[at++] = (u8)strtol(p, 0, 16); p += 2; } }
  for (int t = T_PE; t <= T_ANY; t++) U.img[DA[t]] = 0xC3;
  { u8 *q = U.img + DA[T_PE]; u32 fo = U.f.fflags ? (u32)U.f.fflags : 0xB0, bit[] = { 0x400, 0x400000 }; static const u8 head[] = { 0x40, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC, 0x10, 1, 0, 0, 0x48, 0x8D, 0x6C, 0x24, 0x20 }; memcpy(q, head, sizeof head); q += sizeof head; for (int i = 0; i < 2; i++) { *q++ = 0xF7; *q++ = 0x82; memcpy(q, &fo, 4); memcpy(q + 4, bit + i, 4); q += 8; } *q = 0xC3; memset(U.img + VS_AT, 0xC3, VS_N * 16); }
  { static const char *F[] = { "GetProcAddress", "LoadLibraryW", "VirtualProtect", "QueryPerformanceCounter" }; u32 *d = (u32 *)(U.img + PU_IMP), nm = PU_IMP + 0x100, th = PU_IMP + 0x200, ia = PU_IMP + 0x300, s = PU_IMP + 0x400; d[0] = th; d[3] = nm; d[4] = ia; strcpy((char *)U.img + nm, "KERNEL32.dll"); for (u32 i = 0; i < 4; i++) { u64 v = s; strcpy((char *)U.img + s + 2, F[i]); s += 64; memcpy(U.img + th + i * 8, &v, 8); memcpy(U.img + ia + i * 8, &v, 8); } }     /* every program takes something from Windows, and some plugins read what */
}
/* 0: this is an Unreal game and the stand-in is ready; o gets the head and parts of a map without functions */
int pu_start(u8 *game, u8 **map, size_t *n) {
  char *t = plat_get("profile.txt", 0); if (!t) return -1; int r = ue_profile_parse(t, &U.f); free(t); if (r || !U.f.unreal || !U.f.items || !U.f.names) return -1; U.b = game; int same = 0; for (int i = 0; i < U.f.nck; i++) same += q8(game + U.f.ck_at[i]) == (u64)game + U.f.ck_to[i]; if (!U.f.nck || same * 4 < U.f.nck * 3) { pe_log("unreal: this isn't the version of the game MADHOUSE studied"); return -1; }
  int w = 0; while (count() < 5000 && w++ < 1200) usleep(250000); if (count() < 5000) { pe_log("unreal: the game's objects never appeared"); return -1; } for (w = 0; !find_slots() && w < 40; w++) sleep(3);
  { refresh(); sh_on = *(int *)(sha + 0x24) > 0; pthread_t th; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 1 << 17); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED); if (sh_on) pthread_create(&th, &at, keep_up, 0); if (U.f.stride != PCS) pe_log("unreal: the object list is %d bytes an entry here, the plugin gets it in the PC's %d", U.f.stride, PCS); }
  U.n = 0x90000; U.img = calloc(1, U.n); if (!U.img) return -1; make(); gm_head h = { { 'M', 'H', 'G', 'M' }, GM_VER, 0x200000, 0x65000000, 0, 3, 0, 0, 0, 0x140000000ull, 0, "a stand-in made from Unreal itself" }; gm_sec s[3] = { { 0x1000, PU_IMP - 0x1000, 0x60000020u, ".text" }, { PU_IMP, 0x90000 - PU_IMP, 0x40000040u, ".rdata" }, { DATA, 0x100000, 0xC0000040u, ".data" } }; u8 *m = malloc(sizeof h + sizeof s); if (!m) return -1; memcpy(m, &h, sizeof h); memcpy(m + sizeof h, s, sizeof s); *map = m; *n = sizeof h + sizeof s; U.on = 1;
  pe_log("unreal: %d objects; the plugin gets a stand-in for the PC program", count()); return 0;
}

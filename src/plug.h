/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Windows plugins: what one asks for is written in its own import list, so MADHOUSE can say which loader it was made for and what is
 * missing, without knowing the mod. Some loaders have a console version made by others. MADHOUSE puts the mod where that loader looks,
 * fetches the loader, starts it, and takes it all back when the mod goes off. How such mods are laid out was learned from VIModLoader
 * (flashierpeak, GPL-3.0). Included by core.h before the planner. */
#pragma once
static int pl_windows(const char *d) {              /* a library every Windows has, or that comes with its compilers */
  static const char *S[] = { "api-ms-", "ext-ms-", "d3d", "dxgi", "xinput", "xaudio", "x3daudio", "vcruntime", "msvcp", "msvcr", "concrt", "ucrtbase", "mfplat", "mfreadwrite", "winmm", "bcrypt", "crypt", "gdi", "ole", "vcomp", "mfc", 0 };
  for (int i = 0; S[i]; i++) if (!strncmp(d, S[i], strlen(S[i]))) return 1;
  return in(d, "kernel32.dll|kernelbase.dll|ntdll.dll|user32.dll|advapi32.dll|shell32.dll|shlwapi.dll|shcore.dll|comctl32.dll|comdlg32.dll|combase.dll|ws2_32.dll|wsock32.dll|wininet.dll|winhttp.dll|urlmon.dll|iphlpapi.dll|dnsapi.dll|version.dll|psapi.dll|dbghelp.dll|imagehlp.dll|imm32.dll|dwmapi.dll|dwrite.dll|d2d1.dll|uxtheme.dll|hid.dll|setupapi.dll|cfgmgr32.dll|dinput8.dll|dinput.dll|dsound.dll|opengl32.dll|secur32.dll|rpcrt4.dll|userenv.dll|powrprof.dll|windowscodecs.dll|propsys.dll|avrt.dll|msacm32.dll|msimg32.dll|wintrust.dll|wtsapi32.dll|mscoree.dll|msvcrt.dll|normaliz.dll|wldap32.dll|netapi32.dll|mpr.dll");
}
static uint32_t pl_at(const uint8_t *d, size_t n, uint32_t rva) {   /* where a place in memory sits in the file; 0: nowhere */
  uint32_t pe = rd32(d + 60); int ns = d[pe + 6] | d[pe + 7] << 8; size_t s = pe + 24 + (d[pe + 20] | d[pe + 21] << 8);
  for (; ns-- > 0 && s + 40 <= n; s += 40) { uint32_t va = rd32(d + s + 12), rs = rd32(d + s + 16), ra = rd32(d + s + 20); if (rva >= va && rva - va < rs && (uint64_t)ra + (rva - va) < n) return ra + (rva - va); } return 0;
}
/* the libraries it can't start without that aren't Windows' own. Gives 64 or 32 (its bits), 0: not a Windows program */
static int pl_imports(const char *file, char *o, size_t on) {
  size_t n = 0; uint8_t *d = (uint8_t *)slurp(file, 96 << 20, &n); int bits = 0; *o = 0; if (!d || n < 512 || memcmp(d, "MZ", 2)) goto out; uint32_t pe = rd32(d + 60); if (pe > n - 300 || memcmp(d + pe, "PE\0\0", 4)) goto out;
  int wide = d[pe + 24] == 0x0B && d[pe + 25] == 2; bits = wide ? 64 : 32; uint32_t dir = rd32(d + pe + 24 + (wide ? 112 : 96) + 8), at = dir ? pl_at(d, n, dir) : 0; size_t k = 0;
  for (int i = 0; at && i < 256 && (size_t)at + 20 <= n; i++, at += 20) { uint32_t nm = rd32(d + at + 12), t = nm ? pl_at(d, n, nm) : 0; if (!t || !memchr(d + t, 0, n - t)) break; char l[80]; snprintf(l, sizeof l, "%.79s", (char *)d + t); for (char *c = l; *c; c++) if ((uint8_t)*c < 33 || (uint8_t)*c > 126) *c = '?'; char q[80]; strcpy(q, l); lower(q); if (!*q || pl_windows(q)) continue; if (k + strlen(l) + 3 < on) k += snprintf(o + k, on - k, "%s%s", k ? ", " : "", l); }
out: free(d); return bits;
}
static char *why_buf(void);
/* why a plugin can't run here, in words */
static const char *pl_why(const char *file) {
  char im[160]; int b = pl_imports(file, im, sizeof im); char *w = why_buf(); if (!b) return "Windows program code";
  if (*im) snprintf(w, 220, "This one needs another mod first: %.110s. Add that mod too. If it's the PC mod loader itself, this mod can't run on a console yet", im); else snprintf(w, 220, "Windows plugin that changes the PC game's own program. The console version has another program, so it finds nothing to change"); return w;
}
/* ---- plugins MADHOUSE runs itself ---- */
#define PCPROXY "dinput8.dll|dinput.dll|dsound.dll|winmm.dll|version.dll|xinput1_3.dll|xinput1_4.dll|xinput9_1_0.dll|d3d9.dll|d3d10.dll|d3d11.dll|d3d12.dll|dxgi.dll|dwmapi.dll|winhttp.dll|wininet.dll|bink2w64.dll|ue4ss.dll|scripthookv.dll|asiloader.dll|ultimate-asi-loader.dll"
static __thread const char *pc_map_of;                 /* set by whoever plans: whether this game has its map */
 typedef struct { const char *want; int hit; } sib_t;
static int sib_cb(const char *full, const char *rel, off_t z, void *u) { (void)full; (void)z; sib_t *s = u; s->hit |= !strcasecmp(base(rel), s->want); return s->hit; }
/* the library comes with another mod of the same game */
static int sib_has(const char *lib) { char d[P]; sib_t s = { lib, 0 }; if (!*pc_tid) return 0; snprintf(d, sizeof d, HOME "/mods/%s", pc_tid); walk(d, "", 0, sib_cb, &s); return s.hit; }
static int pc_can(const plan *p, const char *root, const item *it, char *miss, size_t mn) {   /* 64-bit, and everything it can't start without is Windows or in the mod */
  char f[P], im[300], *sv; *miss = 0; if (snprintf(f, sizeof f, "%s/%s", root, it->src) >= (int)sizeof f || dll_kind(f) != DLL_NATIVE || pl_imports(f, im, sizeof im) != 64) return 0;
  for (char *l = strtok_r(im, ", ", &sv); l; l = strtok_r(0, ", ", &sv)) { int have = 0; for (int i = 0; i < p->n && !have; i++) have = !strcasecmp(base(p->v[i].src), l); if (!strcasecmp(l, "UE4SS.dll") || (!have && !sib_has(l))) { snprintf(miss, mn, "%.80s", l); return -1; } } return 1;
}
/* some mods are one file named like a Windows library, so the game picks it up by itself. A loader uses the same trick, but says what it is */
static int pc_has(const char *d, size_t n, const void *w, size_t k) { const char *e = d + n; for (const char *p = d; (size_t)(e - p) >= k && (p = memchr(p, *(const char *)w, (size_t)(e - p) - k + 1)); p++) if (!memcmp(p, w, k)) return 1; return 0; }
static int pc_loader(const char *root, const item *it) {
  char f[P]; if (snprintf(f, sizeof f, "%s/%s", root, it->src) >= (int)sizeof f) return 1; if (!strncasecmp(base(it->src), "ue4ss", 5)) return 1; size_t n = 0; char *d = slurp(f, 16 << 20, &n); if (!d) return 1; int r = 0;
  static const char *L[] = { "ReShade", "Special K", "ASI Loader", "ASI-Loader", "ASILoader", "UE4SS", "MelonLoader", "BepInEx", "doorstop", "ScriptHook" }; static const char V[] = "VS_VERSION_INFO"; uint8_t v[32]; for (int k = 0; k < 15; k++) { v[k * 2] = (uint8_t)V[k]; v[k * 2 + 1] = 0; }
  const char *info = 0; for (const char *q = d; (size_t)(d + n - q) > 30 && (q = memchr(q, 'V', (size_t)(d + n - q) - 30)); q++) if (!memcmp(q, v, 30)) { info = q; break; }
  size_t in_ = info ? (size_t)(d + n - info) : 0; if (in_ > 3000) in_ = 3000;   /* 1: its own name plate */
  int menu = pc_has(d, n, "Dear ImGui", 10) || pc_has(d, n, "ProcessEvent", 12) || pc_has(d, n, "GObjects", 8);   /* 2: a menu or a mod of its own only names the others to get along with them */
  for (size_t i = 0; i < sizeof L / sizeof *L && !r; i++) { uint8_t w[64]; size_t k = strlen(L[i]); for (size_t c = 0; c < k; c++) { w[c * 2] = (uint8_t)L[i][c]; w[c * 2 + 1] = 0; } if (info) r = pc_has(info, in_, w, k * 2); if (!r && !menu && i > 1) r = pc_has(d, n, L[i], k) || pc_has(d, n, w, k * 2); }
  free(d); return r; }
#define PCMOD ".asi|.dll|.addon|.addon64"
/* a ReShade add-on is a Windows library like any other. Those that only let ReShade start them work; those that draw through it need the PC's graphics */
static int ad_draws(const char *root, const item *it) { char f[P]; if (snprintf(f, sizeof f, "%s/%s", root, it->src) >= (int)sizeof f) return 1; size_t n = 0; char *d = slurp(f, 32 << 20, &n); if (!d) return 1; int r = pc_has(d, n, "ReShadeRegisterEvent", 20); free(d); return r; }
/* ---- C++ mods for UE4SS: MADHOUSE has its own UE4SS (ue/ue4ss.inc). u4names.h says what that offers ---- */
static int u4_has(const char *n) {
  static const struct { const char *k, *s; } T[] = {
#define U4(k, s, f) { k, s },
#include "ue/u4names.h"
#undef U4
  }; const char *q = n[1] == '?' ? n : n + 1; for (size_t i = 0; i < sizeof T / sizeof *T; i++) { size_t k = strlen(T[i].k); if (!strncmp(q, T[i].k, k) && q[k] == '@' && (!T[i].s || strstr(q + k, T[i].s))) return 1; } return 0;
}
/* 1: it is one. lost: how many functions it asks for that aren't here, and the first few */
static int u4_mod(const char *file, int *lost, char *o, size_t on) {
  size_t n = 0; uint8_t *d = (uint8_t *)slurp(file, 32 << 20, &n); int hit = 0; *lost = 0; if (on) *o = 0; if (!d || n < 512 || memcmp(d, "MZ", 2)) goto out; uint32_t pe = rd32(d + 60); if (pe > n - 300 || memcmp(d + pe, "PE\0\0", 4) || d[pe + 24] != 0x0B || d[pe + 25] != 2) goto out;
  uint32_t dir = rd32(d + pe + 24 + 112 + 8), at = dir ? pl_at(d, n, dir) : 0; size_t k = 0;
  for (int i = 0; at && i < 256 && (size_t)at + 20 <= n; i++, at += 20) { uint32_t nm = rd32(d + at + 12), t = nm ? pl_at(d, n, nm) : 0; if (!t || n - t < 12) break; if (strncasecmp((char *)d + t, "UE4SS.dll", 10)) continue; hit = 1; uint32_t lt = rd32(d + at), q = lt ? pl_at(d, n, lt) : 0;
    for (int j = 0; q && j < 9000 && (size_t)q + 8 <= n; j++, q += 8) { uint32_t lo = rd32(d + q), hi = rd32(d + q + 4); if (!lo && !hi) break; uint32_t a = hi ? 0 : pl_at(d, n, lo); if (!a || a + 3 > n || !memchr(d + a + 2, 0, n - a - 2)) { ++*lost; continue; } const char *s = (char *)d + a + 2; if (u4_has(s)) continue; if (++*lost < 4) { const char *b = s + (s[1] == '?' ? 3 : 1); char c[60]; snprintf(c, sizeof c, "%.*s", (int)strcspn(b, "@"), b); if (k + strlen(c) + 3 < on) k += (size_t)snprintf(o + k, on - k, "%s%s", k ? ", " : "", c); } } }
out: free(d); return hit;
}
/* 1: belongs to such a mod (dst filled in), 3: it can't run, 0: not ours. A mod is a folder that holds dlls/main.dll, or dlls/<its own name>.dll */
static int u4_kind(const plan *p, const char *root, item *it, const char *l, const char *mod, char *dst, size_t dn) {
  static __thread char was[P], dirs[8][200], own[8][110]; static __thread int wn = -1, nd; if (strcmp(was, root) || wn != p->n) { snprintf(was, sizeof was, "%s", root); wn = p->n; nd = 0;
    for (int i = 0; i < p->n && nd < 8; i++) { char q[P], f[P]; snprintf(q, sizeof q, "%s", p->v[i].src); lower(q); char *e = strstr(q, "dlls/"); if (!e || (e != q && e[-1] != '/') || strchr(e + 5, '/') || strcmp(ext(q), ".dll")) continue; char name[110] = ""; int k = (int)(e - q); if (k) { char t[P]; snprintf(t, sizeof t, "%.*s", k - 1, p->v[i].src); snprintf(name, sizeof name, "%.109s", base(t)); } char want[120], nl[110]; snprintf(nl, sizeof nl, "%s", name); lower(nl); snprintf(want, sizeof want, "%s.dll", nl); if (strcmp(e + 5, "main.dll") && strcmp(e + 5, want)) continue;
      int lost; if (k >= 200 || snprintf(f, sizeof f, "%s/%s", root, p->v[i].src) >= (int)sizeof f || !u4_mod(f, &lost, 0, 0)) continue; snprintf(dirs[nd], 200, "%.*s", k, q); if (!*name || in(nl, PLAINDIR)) scr_name(mod, own[nd]); else strcpy(own[nd], name); nd++; } }
  for (int i = 0; i < nd; i++) { size_t k = strlen(dirs[i]); if (strncmp(l, dirs[i], k) || in(ext(l), ".pak|.utoc|.ucas|.sig|.md|.pdb|.lib")) continue; const char *r = l + k; if (!k && !(!strncmp(r, "dlls/", 5) || !strncmp(r, "scripts/", 8) || !strcmp(r, "enabled.txt") || in(ext(r), ".json|.ini|.cfg|.toml"))) continue; int dll = !strncmp(r, "dlls/", 5) && !strcmp(ext(r), ".dll"); char tail[P]; snprintf(tail, sizeof tail, "%s", it->src + k); if (!strncasecmp(tail, "dlls/", 5)) { lower(tail); } else if (!strncasecmp(tail, "scripts/", 8)) memcpy(tail, "Scripts/", 8);
    char f[P], ms[170]; int lost = 0; if (dll) { char o[120]; snprintf(o, sizeof o, "dlls/%s.dll", own[i]); lower(o); if (!strcmp(tail, o)) snprintf(tail, sizeof tail, "dlls/main.dll"); if (snprintf(f, sizeof f, "%s/%s", root, it->src) < (int)sizeof f && u4_mod(f, &lost, ms, sizeof ms) && lost) { char *w = why_buf(); snprintf(w, 220, "C++ mod for UE4SS. MADHOUSE's own UE4SS doesn't have %d of the things it asks for yet: %.120s", lost, ms); it->why = w; return 3; } }
    if (snprintf(dst, dn, "Mods/%s/%s", own[i], tail) >= (int)dn) return 0; it->why = dll ? "C++ mod, runs in MADHOUSE's own UE4SS inside the game" : "Belongs to a C++ mod"; return 1; } return 0;
}
static int pc_kind(const plan *p, const char *root, item *it, const char *l, const char *mod, char *dst, size_t dn) {   /* as lo_kind: 1 goes in, 2 skip, 0 not ours */
  static __thread char was[P]; static __thread int wn, any, nd; static __thread char dirs[8][200]; const char *b = base(l), *x = ext(l); char ms[90]; if (strstr(l, "bepinex/") || strstr(l, "melonloader/")) return 0;
  if (strcmp(was, root) || wn != p->n) { snprintf(was, sizeof was, "%s", root); wn = p->n; any = nd = 0; for (int alone = 0; alone < 2 && !any; alone++) for (int i = 0; i < p->n; i++) { char q[P]; snprintf(q, sizeof q, "%s", PTH(&p->v[i])); lower(q); if (!in(ext(q), PCMOD) || strstr(q, "ue4ss/") || (!in(base(q), PCPROXY)) == alone || (alone && pc_loader(root, &p->v[i])) || pc_can(p, root, &p->v[i], ms, sizeof ms) != 1) continue; any = 1 + alone; char *s = strrchr(q, '/'); if (s) s[1] = 0; else *q = 0; int k = 0; while (k < nd && strcmp(dirs[k], q)) k++; if (k == nd && nd < 8 && strlen(q) < 200) strcpy(dirs[nd++], q); } }
  if (in(x, PCMOD) && !in(b, PCPROXY) && pc_can(p, root, it, ms, sizeof ms) < 0 && !strcasecmp(ms, "UE4SS.dll")) { it->why = "C++ part for UE4SS. MADHOUSE runs UE4SS's Lua scripts and Blueprint mods, but not this kind yet"; return 3; }
  if (!any) return 0; if (in(x, PCMOD)) { if (in(b, PCPROXY) && (any == 1 || pc_loader(root, it))) { it->why = "Loads mods on a PC; MADHOUSE does this job itself"; return 2; } if (pc_can(p, root, it, ms, sizeof ms) != 1) return 0; }
  else { if (!in(x, ".ini|.json|.cfg|.toml|.xml|.dat|.txt|.yaml|.yml|.bin|.csv") || in(b, "readme.txt|changelog.txt|license.txt|credits.txt|install.txt") || strstr(b, "readme")) return 0; int k = 0; while (k < nd && strncmp(l, dirs[k], strlen(dirs[k]))) k++; if (k == nd || (!*dirs[k] && strchr(l, '/'))) return 0; }
  char nm[70]; int k = 0; for (const char *c = mod; *c && k < 60; c++) if (isalnum((uint8_t)*c) || *c == '_' || *c == '-' || (*c == ' ' && k)) nm[k++] = *c; while (k && nm[k - 1] == ' ') k--; nm[k] = 0; if (!k) strcpy(nm, "Plugin"); const char *cut = nd == 1 ? dirs[0] : ""; const char *sp = PTH(it); if (*cut && !strncmp(l, cut, strlen(cut))) sp += strlen(cut); if (snprintf(dst, dn, "PC/%s/%s", nm, sp) >= (int)dn) return 0;
  it->why = !in(x, PCMOD) ? "Belongs to a Windows plugin" : pc_map_of && *pc_map_of == 'u' ? "Windows plugin, runs in MADHOUSE inside the game. This is an Unreal game, so no PC program is needed" : pc_map_of ? "Windows plugin, runs in MADHOUSE inside the game. This game has a map, so it can reach the game" : "Windows plugin, runs in MADHOUSE inside the game. It needs one more thing: the PC game's .exe, once, so MADHOUSE can find the same places in the PS5 game. See below the mod list"; return 1;
}
/* ---- loaders with a console version ---- */
typedef struct { const char *name, *game, *marks[4], *dir, *tools, *url, *sha; int port; } plo;
static const plo LO[] = { { "VIModLoader", "Grand Theft Auto VI", { "ViceHook.dll", "vise_core.dll", "vise_plugin_init", 0 }, "GTAVI-MODS", "vicehook.dll|vise_core.dll|xinput1_4.dll|xinput1_3.dll|xinput9_1_0.dll|dinput8.dll|winmm.dll|version.dll",
  "https://github.com/flashierpeak/VIModLoader/raw/23623798fdab48d4b7dc3a564473821aab257734/release/VImodloader-beta-0.36.elf", "ddf057bb7f48d49d3444daa68f3492b673565fd86933444975a87b6e5fb100a7", 7441 } };
static const plo *lo_game(const char *name) { for (size_t i = 0; i < sizeof LO / sizeof *LO; i++) { const char *q = strcasestr(name, LO[i].game); if (q && !isalnum((uint8_t)q[strlen(LO[i].game)])) return LO + i; } return 0; }
static void lo_offp(const plo *l, char *o) { snprintf(o, P, HOME "/index/%s.off", l->name); }
static int lo_off(const plo *l) { char p[P]; lo_offp(l, p); return isfile(p); }
#define LOROOT "mods|plugins|scripts|packages|asi"
static const char *lo_root(const char *l) {         /* "Some mod/mods/x.asi": from the folder the loader knows; 0: none */
  for (const char *s = l; s; s = strchr(s, '/') ? strchr(s, '/') + 1 : 0) { const char *e = strchr(s, '/'); char q[16]; if (!e) return 0; if (e - s > 10) continue; snprintf(q, sizeof q, "%.*s", (int)(e - s), s); if (in(q, LOROOT)) return s; } return 0;
}
/* 1: goes to the loader (dst), 2: skip, 3: made for another game, 0: not ours. code: 1 plugin, 2 script the loader runs */
static int lo_code(const plan *p, const char *root, const item *it, const char *l) {
  const char *x = ext(l); char f[P], im[8]; (void)p; if (in(x, ".asi|.dll")) return snprintf(f, sizeof f, "%s/%s", root, it->src) < (int)sizeof f && pl_imports(f, im, sizeof im) == 64;
  const char *r = lo_root(l); if (!r) return 0; if (!strcmp(x, ".luau") && (!strncmp(r, "scripts/", 8) || !strncmp(r, "packages/", 9))) return 2; return !strncmp(r, "scripts/", 8) && !strcmp(base(l), "main.lua") ? 2 : 0;
}
static int lo_kind(const char *game, plan *p, const char *root, item *it, const char *l, const char *mod, char *dst, size_t dn) {
  static __thread char was[P]; static __thread int wn, code, rooted; static __thread char at[P]; const plo *o = lo_game(game); const char *b = base(l), *x = ext(l);
  if (!o) { if (!in(x, ".asi|.dll")) return 0; char f[P]; if (snprintf(f, sizeof f, "%s/%s", root, it->src) >= (int)sizeof f) return 0; size_t n = 0; char *t = slurp(f, 96 << 20, &n); int r = 0; for (size_t i = 0; t && i < sizeof LO / sizeof *LO && !r; i++) for (int k = 0; LO[i].marks[k] && !r; k++) if (d_has(t, n, LO[i].marks[k])) { static __thread char w[90]; snprintf(w, sizeof w, "Made for %s, not for this game", LO[i].game); it->why = w; r = 3; } free(t); return r; }
  if (strcmp(was, root) || wn != p->n) { snprintf(was, sizeof was, "%s", root); wn = p->n; code = rooted = 0; *at = 0; for (int i = 0; i < p->n; i++) { char q[P]; snprintf(q, sizeof q, "%s", PTH(&p->v[i])); lower(q); if (in(base(q), o->tools)) continue; int c = lo_code(p, root, &p->v[i], q); if (!c) continue; if (lo_root(q)) rooted = 1; else if (!code) { snprintf(at, sizeof at, "%s", q); char *s = strrchr(at, '/'); if (s) s[1] = 0; else *at = 0; } code = 1; } }
  if (!code) return 0;
  if (in(b, o->tools)) { it->why = "Part of the PC mod loader; the console one does this job"; return 2; } if (in(x, ".exe|.bat|.cmd|.ps1|.msi|.reg|.pdb|.lib|.vbs")) { it->why = "Only needed on a PC"; return 2; }
  const char *r = lo_root(l), *sp = PTH(it); char rel[P]; if (r) snprintf(rel, sizeof rel, "%s", sp + (r - l)); else if (rooted || strncmp(l, at, strlen(at)) || (!strchr(l + strlen(at), '/') && in(x, ".txt|.md|.url|.html"))) { it->why = "Only needed on a PC"; return 2; } else snprintf(rel, sizeof rel, "mods/%s", sp + strlen(at));
  char nm[70]; int k = 0; for (const char *c = mod; *c && k < 60; c++) if (isalnum((uint8_t)*c) || *c == '_' || *c == '-' || (*c == ' ' && k)) nm[k++] = *c; while (k && nm[k - 1] == ' ') k--; nm[k] = 0; if (!k || in(nm, LOROOT)) strcpy(nm, "Mod");
  if (snprintf(dst, dn, "%s/%s/%s", o->dir, nm, rel) >= (int)dn) return 0; static __thread char w[120]; if (lo_off(o)) { snprintf(w, sizeof w, "Needs %s, which is switched off below the mod list", o->name); it->why = w; return 3; }
  snprintf(w, sizeof w, "Runs in %s. MADHOUSE gets it and starts it before the game", o->name); it->why = w; return 1;
}

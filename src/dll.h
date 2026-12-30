/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Looks inside a DLL: Windows machine code, or a C# script and for which kind of game. Included by core.h before the planner. */
#pragma once
enum { DLL_NOT, DLL_NATIVE, DLL_CS, DLL_UNITY, DLL_GTA, DLL_GAME, DLL_IV, DLL_IVSDK };   /* the last two: GTA IV scripts for ScriptHookDotNet, and for IV-SDK .NET */
/* what mod loaders bring themselves; MADHOUSE answers for all of these */
static int dll_loader(const char *b) {
  static const char *P_[] = { "bepinex", "0harmony", "melonloader", "unityengine", "unity.", "mono.", "monomod", "il2cpp", "harmony", "unitymodmanager", "netstandard", "mscorlib", "system.", "microsoft.", "dobby", "winhttp", "doorstop", "semanticversioning", "asmresolver", "cpp2il", "iced", "tomlet", "bootstrap", "coreclr", "hostfxr", "clr", "version.dll", 0 };
  for (int i = 0; P_[i]; i++) if (!strncmp(b, P_[i], strlen(P_[i]))) return 1; return 0;
}
static int dll_kind(const char *file) {
  int f = open(file, O_RDONLY); if (f < 0) return DLL_NOT; uint8_t h[4096]; ssize_t n = pread(f, h, sizeof h, 0); int r = DLL_NOT; uint8_t *t = 0;
#define U4(p) (*(const uint32_t *)(p))
  if (n < 512 || memcmp(h, "MZ", 2)) goto out; uint32_t pe = U4(h + 0x3C); if (pe < 4 || pe > (uint32_t)n - 300 || memcmp(h + pe, "PE\0\0", 4)) goto out; r = DLL_NATIVE;
  int ns = h[pe + 6] | h[pe + 7] << 8, os = h[pe + 20] | h[pe + 21] << 8, wide = h[pe + 24] == 0x0B && h[pe + 25] == 2; uint32_t d = pe + 24 + (wide ? 112 : 96) + 14 * 8; if (d + 8 > pe + 24 + os || d + 8 > (uint32_t)n) goto out; uint32_t rva = U4(h + d); if (!rva) goto out;
  uint32_t md = 0, ml = 0; for (int pass = 0; pass < 2; pass++) { uint32_t want = pass ? md : rva, at = 0; for (int i = 0; i < ns; i++) { uint32_t s = pe + 24 + os + i * 40; if (s + 40 > (uint32_t)n) break; uint32_t va = U4(h + s + 12), rs = U4(h + s + 16); if (want >= va && want < va + rs) at = want - va + U4(h + s + 20); } if (!at) goto out;
    if (!pass) { uint8_t c[16]; if (pread(f, c, 16, at) != 16) goto out; md = U4(c + 8); ml = U4(c + 12); if (ml < 32 || ml > 64u << 20) goto out; } else { t = malloc(ml + 1); if (!t || pread(f, t, ml, at) != (ssize_t)ml || U4(t) != 0x424A5342) goto out; t[ml] = 0; } }
  r = DLL_CS; if (U4(t + 12) > 255) goto out; uint32_t p = 16 + U4(t + 12), k = p + 4 <= ml ? t[p + 2] | t[p + 3] << 8 : 0; p += 4;
  for (uint32_t i = 0; i < k && p + 12 < ml; i++) { uint32_t so = U4(t + p), sl = U4(t + p + 4); const char *nm = (char *)t + p + 8; size_t z = strnlen(nm, 32); if (!strcmp(nm, "#Strings") && so < ml && sl <= ml - so) { int un = 0, ld = 0, gt = 0, iv = 0, sdk = 0;
        for (uint32_t q = so; q < so + sl;) { const char *s = (char *)t + q; size_t l = strnlen(s, so + sl - q); if (!strncmp(s, "UnityEngine", 11)) un = 1; if (!strncmp(s, "BepInEx", 7) || !strncmp(s, "MelonLoader", 11) || !strncmp(s, "UnityModManager", 15) || !strcmp(s, "0Harmony")) ld = 1; if (!strncmp(s, "ScriptHookVDotNet", 17) || !strcmp(s, "ScriptHookRDRDotNet")) gt = 1; if (!strcmp(s, "ScriptHookDotNet")) iv = 1; if (!strncmp(s, "IVSDKDotNet", 11)) sdk = 1; q += l + 1; }
        r = sdk ? DLL_IVSDK : iv ? DLL_IV : gt ? DLL_GTA : un || ld ? DLL_UNITY : DLL_CS; } p += 8 + ((z + 4) & ~3u); }
  { const char *b = strrchr(file, '/'); if (!strncasecmp(b ? b + 1 : file, "Assembly-CSharp", 15)) r = DLL_GAME; }
out: close(f); free(t); return r;
#undef U4
}
/* A Windows plugin made of machine code, for 32-bit games. 2: a script of the ScriptHook kind, 1: calls the game's functions but starts
 * itself some other way, 0: only changes the program, -1: something else */
static int d_has(const char *t, size_t n, const char *w) { size_t k = strlen(w); for (const char *q = t, *e = t + n; (size_t)(e - q) >= k && (q = memchr(q, w[0], (size_t)(e - q) - k + 1)); q++) if (!memcmp(q, w, k)) return 1; return 0; }
static int asi_kind(const char *file) {
  size_t n = 0; char *t = slurp(file, 24 << 20, &n); int r = -1; if (t && n > 512 && t[0] == 'M' && t[1] == 'Z') { uint32_t pe; memcpy(&pe, t + 60, 4); if (pe < n - 256 && !memcmp(t + pe, "PE\0\0\x4C\x01", 6)) { r = 0; if (d_has(t, n, "?RegisterThread@ScriptHookManager@@")) r = 2; else if (d_has(t, n, "@Game@@SAPAX")) r = 1; } } free(t); return r;
}

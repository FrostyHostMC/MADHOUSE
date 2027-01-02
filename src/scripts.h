/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Script mods: works out which files belong to Unreal script mods, sets up the engine for the game,
 * and tells nexHEN to start it. Included by core.h after the planner's types. */
#pragma once
#include "ue/uefind.h"
#include "ue/gfx.h"
#define UEDIR HOME "/ue"
#define NXH ROOTFS "/data/nexHEN"
#define NXP "/data/nexHEN/plugins/madhouse-ue.elf"     /* where versions before this one put it */
extern const unsigned char a_ue_elf[];
static size_t ue_elf_size(void);
/* parts UE4SS ships with itself: our engine does these jobs */
#define BUNDLED "cheatmanagerenablermod|consolecommandsmod|consoleenablermod|splitscreenmod|linetracemod|bpml_genericfunctions|bpmodloadermod|keybinds|actordumpermod|jsbluaprofilermod|eventviewermod"
typedef struct { char *src, *dst; } sfile; typedef struct { sfile *v; int n, cap; } slist;
static void sl_add(slist *l, const char *s, const char *d) { for (int i = 0; i < l->n; i++) if (!strcmp(l->v[i].dst, d)) { free(l->v[i].src); l->v[i].src = strdup(s); return; } if (l->n == l->cap) { sfile *q = realloc(l->v, (l->cap = l->cap * 2 + 32) * sizeof *q); if (!q) return; l->v = q; } l->v[l->n].src = strdup(s); l->v[l->n++].dst = strdup(d); }
static void sl_free(slist *l) { for (int i = 0; i < l->n; i++) { free(l->v[i].src); free(l->v[i].dst); } free(l->v); memset(l, 0, sizeof *l); }

static int dotted(const char *l) { return (l[0] == '.' && l[1] != '/' && l[1] != '.') || (strstr(l, "/.") && !strstr(l, "/./") && !strstr(l, "/../")); }   /* .github, .gitignore and the like: the maker's own, never a mod's */

/* the mod's own name as a folder name */
static void scr_name(const char *mod, char nm[110]) {
  int k = 0; for (const char *c = mod; *c && k < 90; c++) if (*c == '(' && isdigit((uint8_t)c[1]) && c[1 + strspn(c + 1, "0123456789")] == ')') break;   /* "Name (1)" is a second download */
        else if (isalnum((uint8_t)*c) || *c == '_' || *c == '-' || (*c == ' ' && k)) nm[k++] = *c; while (k && nm[k - 1] == ' ') k--; nm[k] = 0; if (!k) strcpy(nm, "Script"); if (in(nm, BUNDLED)) strcat(nm, "-mod"); }
#define PLAINDIR "src|source|lua|mod|mods|runtime|release|releases|dist|build|files|main|game|package|script|ue4ss"   /* says nothing about whose it is, and two mods may both have one */
/* 1: a script mod's file (dst filled in). 2: part of UE4SS itself. 0: something else.
 * The only rule: a folder that holds Scripts/main.lua is a script mod. */
static int scr_kind(plan *p, const char *src, const char *mod, char *dst, size_t dn) {
  char l[P], q[P]; snprintf(l, sizeof l, "%s", src); lower(l); if (dotted(l)) return 0; if (strstr(l, "ue4ss_signatures/")) return 2; char own[110];
  for (int i = 0; i < p->n; i++) {
    snprintf(q, sizeof q, "%s", p->v[i].src); lower(q); char *e = strstr(q, "/scripts/main.lua"); if (!e || e[17]) continue; *e = 0; size_t k = strlen(q); if (strncmp(l, q, k) || l[k] != '/') continue;
    const char *nm = base(q); if (in(nm, BUNDLED)) return 2; if (in(nm, PLAINDIR)) { scr_name(mod, own); snprintf(dst, dn, "Mods/%s%s", own, src + k); return 1; } snprintf(dst, dn, "Mods/%.*s%s", (int)strlen(nm), src + (nm - q), src + k); return 1;
  }
  /* The zip opens straight on the mod's own files, with no folder around them: then the mod's name is the folder. */
  { int whole = 0, bare = 0, dirs = 0; for (int i = 0; i < p->n; i++) { snprintf(q, sizeof q, "%s", p->v[i].src); lower(q); whole |= !strcmp(q, "scripts/main.lua"); bare |= !strcmp(q, "main.lua"); dirs |= strstr(q, "/scripts/main.lua") != 0; }
    if ((whole || (bare && !dirs)) && (whole ? !dirs || !strncmp(l, "scripts/", 8) || !strcmp(l, "enabled.txt") : 1) && !strstr(l, "ue4ss/") && !in(ext(l), ".pak|.utoc|.ucas|.sig")) {
      char nm[110]; scr_name(mod, nm);
      snprintf(dst, dn, "Mods/%s/%s%s", nm, whole ? "" : "Scripts/", src); return 1; } }
  /* A folder with main.lua right in it, and no Scripts folder anywhere: the same mod with one folder left out. */
  { int any = 0; for (int i = 0; i < p->n && !any; i++) { snprintf(q, sizeof q, "%s", p->v[i].src); lower(q); any = strstr(q, "scripts/main.lua") != 0; }
    for (int i = 0; i < p->n && !any; i++) { snprintf(q, sizeof q, "%s", p->v[i].src); lower(q); char *e = strstr(q, "/main.lua"); if (!e || e[9]) continue; *e = 0; size_t k = strlen(q); if (strncmp(l, q, k) || l[k] != '/' || in(ext(l), ".pak|.utoc|.ucas|.sig")) continue;
      const char *nm = base(q); if (in(nm, BUNDLED)) return 2; if (!strcmp(nm, "shared")) continue; if (in(nm, PLAINDIR)) { scr_name(mod, own); snprintf(dst, dn, "Mods/%s/%s%s", own, strcmp(src + k + 1, "enabled.txt") ? "Scripts/" : "", src + k + 1); return 1; } snprintf(dst, dn, "Mods/%.*s/%s%s", (int)strlen(nm), src + (nm - q), strcmp(src + k + 1, "enabled.txt") ? "Scripts/" : "", src + k + 1); return 1; } }
  const char *s = strstr(l, "mods/shared/"); if (s && (s == l || s[-1] == '/') && (strstr(l, "ue4ss/") || in(ext(l), ".lua"))) { snprintf(dst, dn, "Mods/shared/%s", src + (s - l) + 12); return 1; }
  if (strstr(l, "ue4ss/") || in(base(l), "ue4ss.dll|ue4ss-settings.ini|membervariablelayout.ini|vtablelayout.ini")) return 2;
  if (in(base(l), "dwmapi.dll|xinput1_3.dll")) for (int i = 0; i < p->n; i++) if (strcasestr(p->v[i].src, "ue4ss")) return 2;   /* its starter, only when it came along */
  return 0;
}
/* ReShade presets and Unreal tweak files (Engine.ini) are recognised by what is written in them */
static char *why_buf(void) { static char b[32][220]; static int n; return b[n++ & 31]; }
static int cvar_lines(const char *t, sb *o) {     /* [SystemSettings]/[ConsoleVariables] name=value */
  int n = 0, in_ = 0; for (const char *l = t, *e; l && *l; l = *e ? e + 1 : e) { e = l + strcspn(l, "\n"); while (l < e && isspace((uint8_t)*l)) l++; if (l == e || *l == ';' || *l == '#') continue;
    if (*l == '[') { in_ = !strncasecmp(l, "[SystemSettings]", 16) || !strncasecmp(l, "[ConsoleVariables]", 18) || !strncasecmp(l, "[/Script/Engine.RendererSettings]", 33) || !strncasecmp(l, "[/Script/Engine.RendererOverrideSettings]", 41); continue; } if (!in_) continue; if (*l == '+') l++;
    size_t k = strspn(l, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_."); if (!k || k > 90 || !memchr(l, '.', k)) continue; const char *q = l + k; while (q < e && (*q == ' ' || *q == '\t')) q++; if (*q != '=') continue; q++; while (q < e && (*q == ' ' || *q == '\t')) q++;
    char v[64]; size_t z = strspn(q, "0123456789.-+eE"); if (!strncasecmp(q, "true", 4)) strcpy(v, "1"); else if (!strncasecmp(q, "false", 5)) strcpy(v, "0"); else { if (!z || z > 40) continue; snprintf(v, sizeof v, "%.*s", (int)z, q); }
    if (o) sbf(o, "cvar %.*s=%s\n", (int)k, l, v); n++; } return n;
}
static int pic_kind(plan *p, const char *root, item *it, int unreal) {   /* 3: preset, 4: tweak file, 5: ReShade's own Windows parts */
  char l[P], f[P]; snprintf(l, sizeof l, "%s", it->src); lower(l); const char *x = ext(l);
  if (!strcmp(x, ".ini") && it->size < (1 << 18)) { if (snprintf(f, sizeof f, "%s/%s", root, it->src) >= (int)sizeof f) return 0; char *t = slurp(f, 1 << 18, 0); if (!t) return 0; char *q = !strncmp(t, "\xEF\xBB\xBF", 3) ? t + 3 : t; int r = 0;
    char *h = strcasestr(q, "Techniques="); if (h && (h == q || h[-1] == '\n')) { fx_plan pl; int n = fx_parse(h, &pl, 0); char *w = why_buf(); r = 3; if (n) snprintf(w, 220, "ReShade preset: %d effect%s ready%s%.120s", n, n == 1 ? "" : "s", pl.nmiss ? ", not supported yet: " : "", pl.miss); else { snprintf(w, 220, pl.nmiss ? "ReShade preset, but none of its effects are supported yet: %.120s" : "This preset turns no effects on that I can run%s", pl.miss); r = -3; } it->why = w; }
    else if (unreal && in(base(l), "engine.ini|consolevariables.ini|defaultengine.ini")) { int n = cvar_lines(q, 0); char *w = why_buf(); if (n) { snprintf(w, 220, "Graphics tweaks: %d setting%s, applied while the game runs", n, n == 1 ? "" : "s"); it->why = w; r = 4; } }
    free(t); return r; }
  if (in(x, ".addon|.addon64|.addon32")) return 6;
  if (in(x, ".fx|.fxh") || strstr(l, "reshade-shaders/") || in(base(l), "reshade.ini|reshade64.dll|reshade32.dll")) return 5;
  if (in(base(l), "dxgi.dll|d3d11.dll|d3d12.dll|d3d9.dll|opengl32.dll")) for (int i = 0; i < p->n; i++) if (strcasestr(p->v[i].src, "reshade") || !strcasecmp(ext(p->v[i].src), ".fx")) return 5;
  return 0;
}
/* Take the lines earlier versions added out of nexHEN's list, and leave everyone else's rules as they were */
__attribute__((unused)) static int nx_write(void) {
  char f[P]; snprintf(f, sizeof f, NXH "/plugins.ini"); size_t n = 0; char *t = slurp(f, 1 << 20, &n); sb head = { 0 }, rest = { 0 }, grp = { 0 }, b = { 0 }; int rules = 0, ours = 0, used = 0, started = 0, first = 1, need = 0;
#define FLUSH() do { if (grp.n && !(ours && !rules)) sbn(&rest, grp.s, grp.n); free(grp.s); memset(&grp, 0, sizeof grp); rules = ours = used = 0; } while (0)
  unlink(ROOTFS NXP); unlink(ROOTFS "/data/nexHEN/plugins/madhouse-ue_spoof.elf"); if (!t || !strstr(t, NXP)) { free(t); return 0; }
  if (t && n > 2 && !memcmp(t, "\xEF\xBB\xBF", 3)) memmove(t, t + 3, n - 2);
  for (char *s = t, *e; s && *s; s = e) { e = strchr(s, '\n'); e = e ? e + 1 : s + strlen(s); char *k = s; while (k < e && isspace((uint8_t)*k)) k++; int blank = k == e || *k == ';' || *k == '#';
    if (!started && blank) { sbn(&head, s, e - s); continue; } started = 1;
    if (!blank && *k == '[') { if (used) FLUSH(); if (first) first = 0; }
    else if (!blank) { if (first) { need = 1; first = 0; } used = 1; if ((size_t)(e - k) >= strlen(NXP) && !strncmp(k, NXP, strlen(NXP))) { ours = 1; continue; } rules = 1; }
    sbn(&grp, s, e - s); }
  FLUSH(); free(t); if (head.n) sbn(&b, head.s, head.n); if (b.n && b.s[b.n - 1] != '\n') sbs(&b, "\n");
  (void)need; if (rest.n) sbn(&b, rest.s, rest.n);
  char bk[P]; snprintf(bk, sizeof bk, "%s.before-madhouse", f); if (isfile(f) && !isfile(bk)) copyfile(f, bk);
  int r = spit(f, b.n ? b.s : "", b.n); free(head.s); free(rest.s); free(b.s); return r;
}
/* Keep the game's script folder equal to `want`, but never touch a file a mod or the player has changed */
static int scr_sync_at(const char *dir, const char *man, slist *want, int game) {
  char d[P]; if (!want->n && !isfile(man)) return 0;
  if (mkdirs(dir)) return -1; if (game) { snprintf(d, sizeof d, "%s/files", dir); mkdirs(d); chmod(dir, 0777); chmod(d, 0777); } sb b = { 0 }; int bad = 0; char *t = slurp(man, 4 << 20, 0);
  char *keep = calloc(want->n + 1, 1); if (!keep) { free(t); return -1; }
  for (char *s = t, *e; s && *s; s = e) { e = strchr(s, '\n'); if (!e) break; *e++ = 0; long long mt, sz; int at = 0; if (sscanf(s, "%lld %lld %n", &mt, &sz, &at) != 2 || !at) continue; struct stat st; snprintf(d, sizeof d, "%s/%s", dir, s + at);
    int w = -1; for (int i = 0; i < want->n; i++) if (!strcmp(want->v[i].dst, s + at)) w = i; if (stat(d, &st)) continue; int mine = st.st_mtime == mt && st.st_size == sz;
    if (!mine) { if (w >= 0) keep[w] = 1; sbf(&b, "%lld %lld %s\n", mt, sz, s + at); } else if (w < 0) { unlink(d); if (!game) for (char *q; (q = strrchr(d, '/')) && strlen(dir) < (size_t)(q - d); ) { *q = 0; if (strchr(d + strlen(dir) + 1, '/') == 0 || rmdir(d)) break; } } }
  free(t);
  for (int i = 0; i < want->n && !bad; i++) { if (keep[i]) continue; struct stat st; snprintf(d, sizeof d, "%s/%s", dir, want->v[i].dst); if (mkparent(d) || copyfile(want->v[i].src, d) || stat(d, &st)) { bad = 1; break; } chmod(d, 0666);
    for (char *q = d + strlen(dir) + 1; (q = strchr(q, '/')); q++) { *q = 0; chmod(d, 0777); *q = '/'; } sbf(&b, "%lld %lld %s\n", (long long)st.st_mtime, (long long)st.st_size, want->v[i].dst); }
  free(keep); if (b.n) bad |= spit(man, b.s, b.n) != 0; else unlink(man); free(b.s); return bad ? -1 : 0;
}
static int scr_sync(const char *tid, slist *want) { char dir[P], man[P]; snprintf(dir, sizeof dir, UEDIR "/%s", tid); snprintf(man, sizeof man, "%s/installed.txt", dir); return scr_sync_at(dir, man, want, 1); }
/* While a game runs, its program can be read from memory. Installed games are often locked on the disk, but never there */
static __thread int scr_pid;                      /* the running game, when there is one to read */
static int live_rd(void *u, uint64_t off, void *to, uint64_t n);
/* Study the program the game will really run: a patched one in the mod layer wins over the original */
static int scr_study(const char *tid, const char *tree, const char *layer, char *why, size_t wn) {
  char e[P], f[P], st[P], now[64]; struct stat s; snprintf(e, sizeof e, "%s/eboot.bin", layer); if (!isfile(e)) snprintf(e, sizeof e, "%s/eboot.bin", tree); if (!*tree || stat(e, &s)) { snprintf(why, wn, "I haven't read this game's program yet. Start the game once and close it again, and I'll do the rest"); return -1; }
  snprintf(f, sizeof f, UEDIR "/%s", tid); mkdirs(f); chmod(UEDIR, 0777); chmod(f, 0777); snprintf(f, sizeof f, UEDIR "/%s/profile.txt", tid); snprintf(st, sizeof st, UEDIR "/%s/studied.txt", tid); snprintf(now, sizeof now, "4 %lld %lld", (long long)s.st_mtime, (long long)s.st_size);
  char *old = slurp(st, 100, 0); int same = old && !strcmp(old, now) && isfile(f); free(old); if (same) return 0;
  if (!scr_pid) job(-1, "Studying the game's engine"); ue_profile pr; char err[160]; int no = ue_find(e, &pr, err, sizeof err); if (no && scr_pid) { uint64_t at[2] = { 0, (uint64_t)scr_pid }; if (!live_rd(at, ~0ull, 0, 0)) no = ue_find_in(e, live_rd, at, &pr, err, sizeof err); }
  { char note[900], sp[P]; int got = 0; for (int i = 0; i < GOT_N; i++) got += pr.got[i] != 0; int n = snprintf(note, sizeof note, "%s\nread from: %s\nunreal %d\ncode %llx\nobjects %d/%d size %d\nnames %d/%d\nfree %d/%d\nevents %d slot %d\nsystem calls found %d of %d\n", *err ? err : "fine", scr_pid ? "the running game" : "the file", pr.unreal, (unsigned long long)pr.text, pr.items_v, pr.items_v2, pr.stride, pr.names_v, pr.names_v2, pr.free_v, pr.free_v2, pr.pe_v, pr.pe_slot, got, GOT_N); snprintf(sp, sizeof sp, UEDIR "/%s/engine.txt", tid); spit(sp, note, n); }
  if (no) { snprintf(why, wn, "This game can't be adjusted: %s", err); return -1; }
  if (ue_profile_write(f, &pr)) { snprintf(why, wn, "Couldn't save the script engine's notes"); return -1; } chmod(f, 0666); spit(st, now, strlen(now)); return 0;
}
static int prof_load(const char *tid, ue_profile *p) { char f[P]; snprintf(f, sizeof f, UEDIR "/%s/profile.txt", tid); char *t = slurp(f, 1 << 16, 0); int r = t ? ue_profile_parse(t, p) : -1; free(t); return r; }
/* ---- picture and frame rate ---- */
static const struct { const char *id, *ini; } LOOK[] = {
  { "vivid", "Techniques=Vibrance@Vibrance.fx,Curves@Curves.fx\n[Vibrance.fx]\nVibrance=0.35\n[Curves.fx]\nContrast=0.22\n" },
  { "film", "Techniques=Curves@Curves.fx,LiftGammaGain@LiftGammaGain.fx,FilmGrain@FilmGrain.fx,Vignette@Vignette.fx\n[Curves.fx]\nContrast=0.3\n[LiftGammaGain.fx]\nRGB_Gain=1.03,1.0,0.95\nRGB_Lift=1.01,1.0,1.02\n[FilmGrain.fx]\nIntensity=0.35\nVariance=0.45\n[Vignette.fx]\nAmount=-0.6\nRadius=1.9\n" },
  { "warm", "Techniques=LiftGammaGain@LiftGammaGain.fx,Vibrance@Vibrance.fx\n[LiftGammaGain.fx]\nRGB_Gain=1.06,1.0,0.9\n[Vibrance.fx]\nVibrance=0.12\n" },
  { "cool", "Techniques=LiftGammaGain@LiftGammaGain.fx,Curves@Curves.fx\n[LiftGammaGain.fx]\nRGB_Gain=0.93,1.0,1.07\n[Curves.fx]\nContrast=0.2\n" },
  { "noir", "Techniques=Monochrome@Monochrome.fx,Curves@Curves.fx,FilmGrain@FilmGrain.fx,Vignette@Vignette.fx\n[Monochrome.fx]\nMonochrome_preset=17\n[Curves.fx]\nContrast=0.55\n[FilmGrain.fx]\nIntensity=0.3\n[Vignette.fx]\nRadius=1.7\n" },
  { "bars", "Techniques=Border@Border.fx\n[Border.fx]\nborder_ratio=2.39\n" } };
static const struct { const char *k, *v, *cv; } SETS[] = {   /* what each choice means to Unreal */
  { "shadows", "low", "cvar sg.ShadowQuality=1\n" }, { "light", "low", "cvar sg.GlobalIlluminationQuality=1\ncvar sg.ReflectionQuality=1\n" }, { "effects", "low", "cvar sg.EffectsQuality=1\n" }, { "fog", "off", "cvar r.VolumetricFog=0\n" },
  { "blur", "off", "cvar r.MotionBlurQuality=0\n" }, { "dof", "off", "cvar r.DepthOfFieldQuality=0\n" }, { "fringe", "off", "cvar r.SceneColorFringeQuality=0\n" }, { "grain", "off", "cvar r.FilmGrain=0\n" },
  { "sharpen", "1", "cvar r.Tonemapper.Sharpen=0.5\n" }, { "sharpen", "2", "cvar r.Tonemapper.Sharpen=1.0\n" }, { "sharpen", "3", "cvar r.Tonemapper.Sharpen=1.8\n" } };
static const struct { const char *k, *ok; } DK[] = { { "menu", "1" }, { "fps", "30|40|60|120|-1" }, { "counter", "1" }, { "hz120", "1" }, { "fx", "1|0" }, { "look", "mod|vivid|film|warm|cool|noir|bars" }, { "strength", "25|50|75" }, { "res", "50|60|67|75|85|100" }, { "shadows", "low" }, { "light", "low" }, { "effects", "low" }, { "fog", "off" }, { "blur", "off" }, { "dof", "off" }, { "fringe", "off" }, { "grain", "off" }, { "sharpen", "1|2|3" }, { "split", "side|top" }, { "second", "other" } };
#define NDK (int)(sizeof DK / sizeof *DK)
typedef struct { char v[NDK][16]; } disp;
static int dk(const char *k) { for (int i = 0; i < NDK; i++) if (!strcmp(DK[i].k, k)) return i; return -1; }
static void disp_load(const char *tid, disp *d) { memset(d, 0, sizeof *d); char f[P]; snprintf(f, sizeof f, UEDIR "/%s/display.set", tid); char *t = slurp(f, 4096, 0), *sv; for (char *l = t ? strtok_r(t, "\n", &sv) : 0; l; l = strtok_r(0, "\n", &sv)) { char *e = strchr(l, '='); if (!e) continue; *e = 0; int i = dk(l); if (i >= 0 && in(e + 1, DK[i].ok)) snprintf(d->v[i], 16, "%s", e + 1); } free(t); }
static int disp_save(const char *tid, const disp *d) { char f[P]; sb b = { 0 }; for (int i = 0; i < NDK; i++) if (d->v[i][0]) sbf(&b, "%s=%s\n", DK[i].k, d->v[i]); snprintf(f, sizeof f, UEDIR "/%s", tid); mkdirs(f); snprintf(f, sizeof f, UEDIR "/%s/display.set", tid); int r = b.n ? spit(f, b.s, b.n) : (unlink(f), 0); free(b.s); return r; }
/* the part that runs inside games; rewritten only when it changed, so a new version reaches games that already had it */
static int part_save(void) { const char *f = HOME "/madhouse-ue.elf"; size_t n = 0; char *o = slurp(f, 8 << 20, &n); int same = o && n == ue_elf_size() && !memcmp(o, a_ue_elf, n); free(o); int r = same ? 0 : spit(f, a_ue_elf, ue_elf_size()); chmod(f, 0777); return r; }
/* what .NET scripts for GTA IV call: ScriptHookDotNet's own classes, built for this engine */
extern const unsigned char a_gta4_dll[]; static size_t gta4_dll_size(void); static uint8_t *unxz(const uint8_t *, size_t, size_t *);
static int x4_api(const char *f) { size_t n = 0, m = 0; uint8_t *d = unxz(a_gta4_dll, gta4_dll_size(), &n); if (!d) return -1; char *o = slurp(f, 4 << 20, &m); int same = o && m == n && !memcmp(o, d, n); free(o); int r = same ? 0 : spit(f, (char *)d, n); chmod(f, 0666); free(d); return r; }
/* what MADHOUSE's menu inside the game offers (ue/menu.c draws it) */
static void nice_name(const char *n, char *o, size_t on); static int mods_of(const char *tid, mod **out); static int getgame(const char *id, game *o);
static void menu_write(const char *tid) {
  char dir[P], f[P]; snprintf(dir, sizeof dir, UEDIR "/%s", tid); snprintf(f, sizeof f, "%s/on", dir); if (!isfile(f)) return; disp d; disp_load(tid, &d); ue_profile pr; int known = !prof_load(tid, &pr); game g; sb b = { 0 }; sbf(&b, "T|%.60s\n", getgame(tid, &g) ? g.name : tid); snprintf(f, sizeof f, "%s/files/preset-mod.ini", dir); int modp = isfile(f);
  static const struct { const char *k, *n, *o; int ue; } O[] = { { "counter", "Show frame rate", "-=Off;1=On", 0 }, { "fps", "Frame rate limit", "-=Game's own;30=30;40=40;60=60;120=120;-1=No limit", 0 }, { "look", "Look", "", 0 }, { "strength", "Look strength", "-=Full;75=75%;50=50%;25=25%", 0 }, { "res", "Resolution scale", "-=Game's own;50=50%;60=60%;67=67%;75=75%;85=85%;100=100%", 1 }, { "shadows", "Shadows", "-=Game's own;low=Low", 1 }, { "light", "Lighting", "-=Game's own;low=Low", 1 }, { "effects", "Effects", "-=Game's own;low=Low", 1 }, { "fog", "Fog", "-=Game's own;off=Off", 1 }, { "sharpen", "Sharpening", "-=Game's own;1=Light;2=Medium;3=Strong", 1 }, { "blur", "Motion blur", "-=Game's own;off=Off", 1 }, { "dof", "Depth of field", "-=Game's own;off=Off", 1 } };
  sbs(&b, "H|Changes right away\n"); for (size_t i = 0; i < sizeof O / sizeof *O; i++) { if (O[i].ue && !(known && pr.unreal)) continue; const char *v = d.v[dk(O[i].k)]; if (!strcmp(O[i].k, "look")) { if (!strcmp(d.v[dk("fx")], "0")) v = "-"; else if (!*v && modp) v = "mod"; sbf(&b, "O|look|Look|%s|-=Off;%svivid=Vivid;film=Film;warm=Warm;cool=Cool;noir=Noir;bars=Cinema bars\n", *v ? v : "-", modp ? "mod=Your ReShade mod;" : ""); } else sbf(&b, "O|%s|%s|%s|%s\n", O[i].k, O[i].n, *v ? v : "-", O[i].o); }
  mod *ms; int n = mods_of(tid, &ms); if (n) sbs(&b, "H|Mods: change when you close the game\n"); for (int i = 0; i < n && i < 30; i++) { char q[200]; nice_name(ms[i].name, q, sizeof q); for (char *c = q; *c; c++) if (*c == '|' || *c == ';' || *c == '=') *c = ' '; sbf(&b, "M|%s|%.60s|%d\n", ms[i].id, q, ms[i].on != 0); } free(ms);
  snprintf(f, sizeof f, "%s/files/menu.txt", dir); char *old = slurp(f, 1 << 16, 0); if (!old || strcmp(old, b.s)) { spit(f, b.s, b.n); chmod(f, 0666); } free(old); free(b.s);
}
/* bring everything the engine reads in line with the choices and the mods that are on */
static int scr_refresh(const char *tid, char *why, size_t wn) {
  char dir[P], f[P], g[P]; disp d; disp_load(tid, &d); ue_profile pr; int known = !prof_load(tid, &pr), ue = known && pr.unreal; snprintf(dir, sizeof dir, UEDIR "/%s", tid);
#define FN(n) (snprintf(f, sizeof f, "%s/" n, dir), f)
#define DV(k) d.v[dk(k)]
  int lua = isfile(FN("lua")), cv = isfile(FN("files/cvars.txt")), modp = isfile(FN("files/preset-mod.ini")); const char *look = DV("look"); if (!*look && modp) look = "mod"; if (!strcmp(look, "mod") && !modp) look = "";
  int fx = *look && strcmp(DV("fx"), "0"), fps = atoi(DV("fps")), hz = atoi(DV("hz120")); sb b = { 0 }; if (fps) sbf(&b, "fps %d\n", fps); if (hz) sbs(&b, "hz120 1\n"); if (*DV("counter")) sbs(&b, "counter 1\n"); if (*DV("menu")) sbs(&b, "menu 1\n"); if (fx) sbf(&b, "fx 1\nstrength %s\n", *DV("strength") ? DV("strength") : "100"); size_t plain = b.n;
  if (ue) { if (fps) { int iv = (hz ? 120 : 60) / (fps > 0 ? fps : 120); sbf(&b, "cvar t.MaxFPS=%d\ncvar rhi.SyncInterval=%d\n", fps > 0 ? fps : 0, iv < 1 ? 1 : iv); } if (*DV("res")) sbf(&b, "cvar r.DynamicRes.OperationMode=0\ncvar r.ScreenPercentage=%s\n", DV("res")); for (size_t i = 0; i < sizeof SETS / sizeof *SETS; i++) if (!strcmp(DV(SETS[i].k), SETS[i].v)) sbs(&b, SETS[i].cv); if (*DV("split")) sbf(&b, "split %s %s\n", DV("split"), *DV("second") ? DV("second") : "copy"); }
  int x4 = isfile(FN("gta4")) && lua, uni = (isfile(FN("unity")) || x4) && lua; int cvd = b.n > plain, on = uni || isfile(FN("pc")) || (known && (lua || cv)) || b.n, was = isfile(FN("on")), bad = 0; if (!on && !was) { free(b.s); return 0; }
  mkdirs(FN("files")); chmod(dir, 0777); chmod(f, 0777);
  if (fx) { snprintf(g, sizeof g, "%s/files/preset.ini", dir); const char *t = 0; char *own = 0; if (!strcmp(look, "mod")) t = own = slurp(FN("files/preset-mod.ini"), 1 << 18, 0); else for (size_t i = 0; i < sizeof LOOK / sizeof *LOOK; i++) if (!strcmp(LOOK[i].id, look)) t = LOOK[i].ini;
    if (t) { char *old = slurp(g, 1 << 18, 0); if (!old || strcmp(old, t)) bad |= spit(g, t, strlen(t)); chmod(g, 0666); free(old); } free(own); }
  bad |= spit(FN("files/display.txt"), b.n ? b.s : "\n", b.n ? b.n : 1); chmod(f, 0666); free(b.s);
  if (x4) bad |= x4_api(FN("files/gta4.dll")); else unlink(FN("files/gta4.dll"));
  int eng = uni || (ue && (lua || cv || cvd)); if (eng) bad |= spit(FN("scripts-on"), "1", 1); else unlink(FN("scripts-on"));
  if (on) { bad |= part_save() || spit(FN("on"), "1", 1); } else unlink(FN("on"));
  if (bad) { snprintf(why, wn, "Couldn't save the settings"); return -1; } menu_write(tid); return 0;
}
/* Most Windows plugins need Microsoft's C++ library beside them. Wine's own version of it goes along when one asks for it */
extern const unsigned char a_cpplib[]; static size_t cpplib_size(void);
static int cpp_wants(const char *f) { size_t n = 0; uint8_t *d = (uint8_t *)slurp(f, 128 << 20, &n); int r = 0; for (size_t i = 0; d && i + 8 < n && !r; i++) r = (d[i] | 32) == 'm' && (!strncasecmp((char *)d + i, "msvcp140", 8) || !strncasecmp((char *)d + i, "concrt14", 8)); free(d); return r; }
static int cpp_lib(const char *dir, const slist *l) {
  char f[P]; int want = 0; for (int i = 0; i < l->n && !want; i++) { const char *x = strrchr(l->v[i].dst, '.'); if (!strncmp(l->v[i].dst, "PC/", 3) && x && in(x, ".dll|.asi|.addon|.addon64")) want = cpp_wants(l->v[i].src); }
  snprintf(f, sizeof f, "%s/files/lib", dir); if (!want) { rmtree(f); return 0; } mkdirs(f); chmod(f, 0777); size_t n = 0; uint8_t *d = unxz(a_cpplib, cpplib_size(), &n); int bad = !d;
  for (size_t at = 0; d && at + 36 <= n;) { uint32_t z; memcpy(&z, d + at + 32, 4); if (z > n - at - 36) break; snprintf(f, sizeof f, "%s/files/lib/%.31s", dir, (char *)d + at); struct stat s; if (stat(f, &s) || s.st_size != (off_t)z) bad |= spit(f, (char *)d + at + 36, z); chmod(f, 0666); at += 36 + z; } free(d); return bad;
}
/* after the mod layer: script files, presets and tweaks from every mod that is on */
static int scr_commit(const char *tid, slist *l, const char *cv, char *why, size_t wn) {
  char f[P], dir[P]; snprintf(dir, sizeof dir, UEDIR "/%s", tid); int lua = 0; for (int i = 0; i < l->n; i++) lua |= !strncmp(l->v[i].dst, "Mods/", 5) && strncmp(l->v[i].dst, "Mods/shared/", 12);
  int pc = 0; for (int i = 0; i < l->n; i++) pc |= !strncmp(l->v[i].dst, "PC/", 3);
  if (scr_sync(tid, l)) { snprintf(why, wn, "Couldn't copy the mod's files"); return -1; } if (cpp_lib(dir, l)) { snprintf(why, wn, "Couldn't copy the C++ library plugins need"); return -1; } if (pc) { if (spit(FN("pc"), "1", 1)) return -1; chmod(f, 0666); } else unlink(FN("pc"));
  if (lua) { if (spit(FN("lua"), "1", 1)) return -1; } else { unlink(FN("lua")); unlink(FN("unity")); unlink(FN("gta4")); } if (cv) { mkdirs(FN("files")); if (spit(FN("files/cvars.txt"), cv, strlen(cv))) return -1; chmod(f, 0666); } else unlink(FN("files/cvars.txt"));
  return scr_refresh(tid, why, wn);
}
static int scr_on(const char *tid) { char on[P]; snprintf(on, sizeof on, UEDIR "/%s/on", tid); return isfile(on); }

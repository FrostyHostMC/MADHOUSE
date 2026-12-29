/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Windows games, second part: where a mod's file goes, and the loaders it asks for. Included by core.h before the planner. */
#pragma once
/* ---- where a mod's file goes ---- */
static int mm(const char *h, size_t n, const char *w);
static int win_net(const char *file) { int k = dll_kind(file); return k == DLL_CS || k == DLL_GTA || k == DLL_UNITY || k == DLL_IV || k == DLL_IVSDK; }
static int win_item(plan *p, const char *root, gmap *m, item *it, const char *l, char *dst, size_t dn) {   /* 1: placed, 0: look for a game file of that name, -1: no */
  const char *sp = PTH(it), *b = base(l), *x = ext(l); char f[P]; if (in(x, ".bat|.cmd|.ps1|.msi|.reg|.vbs|.lnk|.sys")) { it->why = "A Windows helper file, not needed"; return -1; }
  if (!strcmp(x, ".exe")) { if (map_exact(m, b) >= 0) { it->why = "Replaces the game's own program. MADHOUSE leaves that alone"; return -1; } it->why = "A Windows tool, not part of the game"; return -1; }
  /* a folder the game has at its top, or one every loader looks in */
  for (const char *s = l; s; s = strchr(s, '/') ? strchr(s, '/') + 1 : 0) { const char *e = strchr(s, '/'); if (!e) break; char c[256]; snprintf(c, sizeof c, "%.*s", (int)(e - s > 255 ? 255 : e - s), s); int top = win_moddir(c); for (int q = m->hd[hashs(c) % HN]; q >= 0 && !top; q = m->d[q].nb) top = !strcmp(m->d[q].low, c); if (top) { snprintf(dst, dn, "%s", sp + (s - l)); return 1; } }
  snprintf(f, sizeof f, "%.500s/%.500s", root, it->src); int net = in(x, ".cs|.vb") || (!strcmp(x, ".net")) || (!strcmp(x, ".dll") && win_net(f)); if (net) { snprintf(dst, dn, "scripts/%s", base(sp)); return 1; }
  /* beside a plugin: keep the folder it came in */
  size_t cut = 0; int have = 0, sc = 0; for (int i = 0; i < p->n; i++) { char q[P]; snprintf(q, sizeof q, "%s", PTH(&p->v[i])); lower(q); const char *xx = ext(q); int pl = in(xx, ".asi|.dll"), cs = in(xx, ".cs|.vb|.net"); if (!pl && !cs) continue; char *z = strrchr(q, '/'); size_t k = z ? (size_t)(z - q) : 0; if (k && (strncmp(l, q, k) || l[k] != '/')) continue;
    if (!strcmp(xx, ".dll")) { snprintf(f, sizeof f, "%.500s/%.500s", root, p->v[i].src); cs = win_net(f); } if (!have || k > cut) { cut = k; sc = cs; have = 1; } else if (k == cut) sc &= cs; }
  if (!have) return 0; const char *r = sp + (cut ? cut + 1 : 0); if (!in(x, ".asi|.dll")) { char lr[P]; snprintf(lr, sizeof lr, "%s", r); lower(lr); if (map_exact(m, lr) < 0 && m->hb[hashs(b) % HN] >= 0) for (int k = m->hb[hashs(b) % HN]; k >= 0; k = m->e[k].nb) if (!strcmp(base(m->e[k].low), b)) return 0; }
  snprintf(dst, dn, "%s%s", sc ? "scripts/" : "", r); return 1;
}
static void win_judge(item *it) { const char *x = ext(it->src); it->st = OK; if (in(x, ".asi")) it->why = "Plugin, runs as it is"; else if (in(x, ".cs|.vb|.net")) { it->st = TRY; it->why = "Script for the .NET script hook"; } else if (in(x, ".dll")) { it->st = TRY; it->why = in(base(it->src), "d3d9.dll|d3d11.dll|dxgi.dll|d3d8.dll|d3d10core.dll") ? "Takes the place of the port's own graphics part. The picture may break" : "Windows library, runs as it is"; } else it->why = it->repl ? "Replaces a game file" : "Adds a new file"; }

/* ---- loaders: known by the file a mod asks for, taken from the people who make them ---- */
static const struct { const char *file, *url, *in_; } WTOOL[] = {
  { "dinput8.dll", "https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/latest/download/Ultimate-ASI-Loader.zip", "dinput8.dll" },
  { "ScriptHook.dll", "https://github.com/Tomasak/gta4_scripthookdotnet/releases/download/release/scripthookdotnet_v1.7.1.8.zip", "ScriptHook.dll" },
  { "ScriptHookDotNet.asi", "https://github.com/Tomasak/gta4_scripthookdotnet/releases/download/release/scripthookdotnet_v1.7.1.8.zip", "ScriptHookDotNet.asi" }, { 0, 0, 0 } };
static int has_text(const char *file, const char *w) { size_t n; char *t = slurp(file, 64 << 20, &n); int r = t && mm(t, n, w); free(t); return r; }
static int win_ours(const char *root, const char *rel) { char p[P]; snprintf(p, sizeof p, "%.900s/" WKEEP "/files", root); char *t = slurp(p, 32 << 20, 0); int r = 0; for (char *l = t; l && *l && !r; l += strcspn(l, "\n"), l += *l != 0) r = !strncasecmp(l, "A ", 2) && !strncasecmp(l + 2, rel, strlen(rel)) && l[2 + strlen(rel)] == '\n'; free(t); return r; }   /* placed by us for the set that is about to go */
static int win_has(const char *root, const char *build, const char *name) { const char *R[] = { build, root }; for (int i = 0; i < 2; i++) { DIR *d = opendir(R[i]); struct dirent *e; int r = 0; while (d && !r && (e = readdir(d))) r = !strcasecmp(e->d_name, name); if (d) closedir(d); if (r && !(i && win_ours(root, name))) return 1; } return 0; }
static int net_fetch(const char *url, const char *file, char *err, size_t en);
static int win_tool(const char *file, const char *build, char *err, size_t en) {
  char c[P], d[P], z[P]; snprintf(c, sizeof c, HOME "/tools/%s", file); snprintf(d, sizeof d, "%.900s/%s", build, file); if (isfile(c)) return copyfile(c, d); int t = -1; for (int i = 0; WTOOL[i].file; i++) if (!strcmp(WTOOL[i].file, file)) t = i; if (t < 0) return -1;
  mkdirs(HOME "/tools"); snprintf(z, sizeof z, HOME "/tools/part.zip"); job(-1, "Getting %s", file); if (net_fetch(WTOOL[t].url, z, err, en)) { unlink(z); return -1; }
  struct archive *a = archive_read_new(); struct archive_entry *e; archive_read_support_format_all(a); archive_read_support_filter_all(a); int r = -1; if (!archive_read_open_filename(a, z, 65536)) while (archive_read_next_header(a, &e) == ARCHIVE_OK) { const char *n = archive_entry_pathname(e); int k = -1; for (int i = 0; n && WTOOL[i].file; i++) if (!strcmp(WTOOL[i].url, WTOOL[t].url) && !strcasecmp(n, WTOOL[i].in_)) k = i; if (k < 0) continue; int64_t sz = archive_entry_size(e); if (sz < 1024 || sz > (64 << 20)) continue; char *b = malloc(sz); if (b && archive_read_data(a, b, sz) == sz && !memcmp(b, "MZ", 2)) { char o[P]; snprintf(o, sizeof o, HOME "/tools/%s", WTOOL[k].file); if (!spit(o, b, sz) && k == t) r = 0; } free(b); }
  archive_read_free(a); unlink(z); if (r) { snprintf(err, en, "the download wasn't what it should be"); return -1; } return copyfile(c, d);
}
typedef struct { int asi, sh, net, upd; } wneed;
static int win_needcb(const char *full, const char *rel, off_t size, void *u) { wneed *w = u; char l[P]; (void)size; snprintf(l, sizeof l, "%s", rel); lower(l); const char *x = ext(l); if (!strncmp(l, "update/", 7)) w->upd = 1; if (!strcmp(x, ".asi")) { w->asi = 1; if (strcmp(l, "scripthookdotnet.asi")) w->sh |= has_text(full, "ScriptHook.dll"); } if (!strncmp(l, "scripts/", 8) && (in(x, ".cs|.vb|.net") || (!strcmp(x, ".dll") && has_text(full, "ScriptHookDotNet")))) w->net = 1; return 0; }
/* what the placed mods ask for and nobody brought. Returns how many couldn't be had; said tells which */
static int win_loaders(const char *root, const char *build, char *said, size_t sn) {
  wneed w = { 0 }; walk(build, "", 0, win_needcb, &w); int miss = 0; char err[200] = ""; said[0] = 0; const char *want[3]; int n = 0; if (w.net) { if (!win_has(root, build, "ScriptHookDotNet.asi")) want[n++] = "ScriptHookDotNet.asi"; w.asi = w.sh = 1; } if (w.sh && !win_has(root, build, "ScriptHook.dll")) want[n++] = "ScriptHook.dll";
  if (w.asi || w.upd) { static const char *L[] = { "dinput8.dll", "dsound.dll", "xlive.dll", "winmm.dll", "version.dll", "d3d9.dll", "wininet.dll", 0 }; int ok = 0; for (int i = 0; L[i] && !ok; i++) { char p[P]; snprintf(p, sizeof p, "%.900s/%s", build, L[i]); ok = isfile(p) && has_text(p, ".asi"); if (!ok) { win_orig(root, L[i], p); ok = !win_ours(root, L[i]) && isfile(p) && has_text(p, ".asi"); } } if (!ok) want[n++] = "dinput8.dll"; }
  for (int i = 0; i < n; i++) if (win_tool(want[i], build, err, sizeof err)) { miss++; size_t k = strlen(said); snprintf(said + k, sn - k, "%s%s", k ? ", " : "", want[i]); }
  if (miss) { size_t k = strlen(said); snprintf(said + k, sn - k, " (%.120s)", *err ? err : "couldn't be copied"); } return miss;
}

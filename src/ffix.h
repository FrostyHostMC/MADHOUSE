/* ---- FusionFix and friends on the PS5 port of the Xbox 360 game ----
 * The plugins are Windows code. This version already has FusionFix's shaders, its camera options and more inside, switched off, so the
 * mod's own settings file decides those switches. Every change is written down with what was there: a switch the player changes later
 * in the game's own menu stays theirs, and when the mod goes, what is still ours goes back. */
static const char *const FF_ASI[][2] = {
  { "fusionfix", "This version has FusionFix's effects and options inside. MADHOUSE switches them on, the way the mod's settings say" },
  { "centeredvehicle", "This version has this option inside. MADHOUSE switches it on" }, { "centered-vehicle", "This version has this option inside. MADHOUSE switches it on" },
  { "skipintro", "This version has this option inside. MADHOUSE switches it on" },
  { "dismember", "MADHOUSE has its own version of this for your game, and runs it" } };
static int ff_asi(const char *b) { if (strcmp(ext(b), ".asi")) return -1; for (int i = 0; i < (int)(sizeof FF_ASI / sizeof *FF_ASI); i++) if (strstr(b, FF_ASI[i][0])) return i; return -1; }   /* b: lower case */
static int ff_val(const char *t, const char *k, int d) { size_t n = strlen(k); while (t && *t) { while (*t == ' ' || *t == '\t') t++; if (!strncasecmp(t, k, n)) { const char *q = t + n; while (*q == ' ' || *q == '\t') q++; if (*q == '=') { q++; while (*q == ' ' || *q == '\t') q++; return !strncasecmp(q, "true", 4) ? 1 : !strncasecmp(q, "false", 5) ? 0 : atoi(q); } } t = strchr(t, '\n'); if (t) t++; } return d; }
static char *ff_line(char *t, const char *k, size_t *n) {   /* where the value of this switch is */
  size_t z = strlen(k); while (t && *t) { char *q = t; while (*q == ' ' || *q == '\t') q++; if (*q == '[') return 0; if (!strncmp(q, k, z)) { q += z; while (*q == ' ' || *q == '\t') q++; if (*q == '=') { q++; while (*q == ' ' || *q == '\t') q++; *n = strcspn(q, "\r\n"); return q; } } t = strchr(t, '\n'); if (t) t++; } return 0; }
static char *ff_with(char *t, const char *k, const char *v) { size_t n; char *q = ff_line(t, k, &n), *o = malloc(strlen(t) + strlen(k) + strlen(v) + 8); if (!o) return t; if (q) sprintf(o, "%.*s%s%s", (int)(q - t), t, v, q + n); else sprintf(o, "%s = %s\n%s", k, v, t); free(t); return o; }
static void ff_without(char *t, const char *k) { size_t n; char *q = ff_line(t, k, &n), *a = q; if (!q) return; while (a > t && a[-1] != '\n') a--; q += n; q += *q == '\r'; q += *q == '\n'; memmove(a, q, strlen(q) + 1); }
/* l: the script files that are now in place. 1: something was changed */
static int ff_port(const char *tid, const char *path, const slist *l) {
  char dir[P], f[P], note[P], want[1400] = ""; if (snprintf(dir, sizeof dir, "%s/UserData/LibertyRecomp", path) >= (int)sizeof dir || !isdir(dir) || snprintf(f, sizeof f, "%s/native.toml", dir) >= (int)sizeof f) return 0; snprintf(note, sizeof note, UEDIR "/%s/port.txt", tid);
  int has[8] = { 0 }; char *ini = 0; for (int i = 0; i < l->n; i++) { char b[300]; snprintf(b, sizeof b, "%s", base(l->v[i].dst)); lower(b); int a = ff_asi(b); if (a >= 0) has[a] = 1; if (strstr(b, "fusionfix.ini")) { free(ini); ini = slurp(l->v[i].src, 1 << 18, 0); } }
  char *was = slurp(note, 1 << 14, 0); if (!has[0] && !has[1] && !has[2] && !has[3] && !was) { free(ini); return 0; }
  int w = 0, v; static const char *const AA[] = { "\"off\"", "\"fxaa\"", "\"smaa\"" };
#define FF_W(...) w += snprintf(want + w, sizeof want - w, __VA_ARGS__)
  if (has[0]) { FF_W("gta4_modern_shaders=true\n"); v = ff_val(ini, "Antialiasing", 2); FF_W("gta4_native_anti_aliasing=%s\n", AA[v < 0 ? 0 : v > 2 ? 2 : v]); FF_W("gta4_motion_blur=%s\n", ff_val(ini, "MotionBlur", 2) ? "true" : "false");
    v = ff_val(ini, "DelayBeforeCenteringCameraPadInCar", 0); FF_W("gta4_vehicle_camera_return_delay=%d\n", v < 0 ? 0 : v > 3 ? 3000 : v * 1000); v = ff_val(ini, "CameraTurnSpeedPadInCar", 0); FF_W("gta4_vehicle_camera_turn_speed=%d\n", v < 0 ? 0 : v > 7 ? 7 : v);
    v = ff_val(ini, "FpsLimitPreset", 0); if (v > 1) FF_W("gta4_frame_limit=%d\n", v == 2 ? 30 : v == 3 ? 40 : 60); if (ff_val(ini, "DisplayFpsCounter", 0)) FF_W("ps5_fps_counter=\"simple\"\n"); }
  if (has[3] || (has[0] && ff_val(ini, "SkipIntro", 1))) FF_W("gta4_skip_intro=true\n"); if (has[1] || has[2] || (has[0] && ff_val(ini, "CenteredVehCam", 0))) FF_W("gta4_centered_vehicle_camera=true\n"); free(ini);
  char *nl = was ? strstr(was, "--\n") : 0; if (nl && (size_t)(nl - was) == strlen(want) && !strncmp(was, want, strlen(want))) { free(was); return 0; }   /* nothing new: what the player changed since stays */
  size_t z = 0; char *t = slurp(f, 1 << 19, &z); if ((!t && isfile(f)) || (t && strlen(t) != z)) { free(t); free(was); return 0; } if (!t) t = calloc(1, 1);
  for (char *q = nl ? nl + 3 : 0, *e; q && (e = strchr(q, '\n')); q = e + 1) { char k[80], nw[80], od[80]; *e = 0; if (sscanf(q, "%79[^=]=%79[^|]|%79[^\n]", k, nw, od) == 3) { size_t n; char *c = ff_line(t, k, &n); if (c && n == strlen(nw) && !strncmp(c, nw, n)) { if (!strcmp(od, "-")) ff_without(t, k); else t = ff_with(t, k, od); } } }
  sb st = { 0 }; sbf(&st, "%s--\n", want); for (char *q = want, *e; (e = strchr(q, '\n')); q = e + 1) { char k[80], x[80]; if (sscanf(q, "%79[^=]=%79[^\n]", k, x) != 2) continue; size_t n = 1; char *c = ff_line(t, k, &n); if (c && n == strlen(x) && !strncmp(c, x, n)) continue; if (c && n > 79) continue; sbf(&st, "%s=%s|%.*s\n", k, x, c ? (int)n : 1, c ? c : "-"); t = ff_with(t, k, x); }
  char p[P]; snprintf(p, sizeof p, UEDIR "/%s", tid); mkdirs(p); struct stat os; int hs = !stat(f, &os); int bad = *want && spit(note, st.s, st.n); if (!bad) { bad = spit(f, t, strlen(t)); chmod(f, hs ? os.st_mode & 0777 : 0666); if (!bad && !*want) unlink(note); } free(st.s); free(t); free(was); return !bad;
}

/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Versions 0.9.13 to 0.9.21 set some of the GTA IV port's own switches for one mod. That is gone. This puts back what is still as they left it. */
static char *ff_line(char *t, const char *k, size_t *n) {   /* where the value of this switch is */
  size_t z = strlen(k); while (t && *t) { char *q = t; while (*q == ' ' || *q == '\t') q++; if (*q == '[') return 0; if (!strncmp(q, k, z)) { q += z; while (*q == ' ' || *q == '\t') q++; if (*q == '=') { q++; while (*q == ' ' || *q == '\t') q++; *n = strcspn(q, "\r\n"); return q; } } t = strchr(t, '\n'); if (t) t++; } return 0; }
static char *ff_with(char *t, const char *k, const char *v) { size_t n; char *q = ff_line(t, k, &n), *o = malloc(strlen(t) + strlen(k) + strlen(v) + 8); if (!o) return t; if (q) sprintf(o, "%.*s%s%s", (int)(q - t), t, v, q + n); else sprintf(o, "%s = %s\n%s", k, v, t); free(t); return o; }
static void ff_without(char *t, const char *k) { size_t n; char *q = ff_line(t, k, &n), *a = q; if (!q) return; while (a > t && a[-1] != '\n') a--; q += n; q += *q == '\r'; q += *q == '\n'; memmove(a, q, strlen(q) + 1); }
static void port_undo(const char *tid, const char *path) {
  char f[P], note[P]; snprintf(note, sizeof note, UEDIR "/%s/port.txt", tid); if (!isfile(note) || snprintf(f, sizeof f, "%s/UserData/LibertyRecomp/native.toml", path) >= (int)sizeof f) return; char *was = slurp(note, 1 << 14, 0); size_t z = 0; char *t = slurp(f, 1 << 19, &z); if (!was || !t || strlen(t) != z) { free(was); free(t); return; }
  char *nl = strstr(was, "--\n"); for (char *q = nl ? nl + 3 : 0, *e; q && (e = strchr(q, '\n')); q = e + 1) { char k[80], nw[80], od[80]; *e = 0; if (sscanf(q, "%79[^=]=%79[^|]|%79[^\n]", k, nw, od) == 3) { size_t n; char *c = ff_line(t, k, &n); if (c && n == strlen(nw) && !strncmp(c, nw, n)) { if (!strcmp(od, "-")) ff_without(t, k); else t = ff_with(t, k, od); } } }
  if (!spit(f, t, strlen(t))) unlink(note); free(t); free(was);
}

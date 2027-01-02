/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Black Ops III maps and mods. The console loads them with ItsJokerZz's BO3-Customs, from its own folder under /data. What goes where comes
 * from its README and source. A map made for PC has to go through its converter first; the file itself says which one it is */
#define BO3DIR "BO3-Customs"
static int ff_kind(const char *f) { uint8_t h[16]; FILE *s = fopen(f, "rb"); if (!s) return -1; size_t n = fread(h, 1, 16, s); fclose(s); return n == 16 && !memcmp(h, "TAff", 4) ? h[14] : -1; }   /* 0 PC, 1 Xbox, 2 PS4 */
static int bo3_game(const game *g) { if (g->ps5) return 0; char b[100]; int k = 0; for (const char *q = g->name; *q && k < 99; q++) if (isalnum((uint8_t)*q)) b[k++] = tolower((uint8_t)*q); b[k] = 0; const char *z = strstr(b, "blackopsiii"); return (z && z[11] != 'i') || strstr(b, "blackops3"); }
/* 1: goes to the loader (dst, under /data), 3: can't be used, 0: an ordinary file */
static int bo3_kind(plan *p, const gmap *m, const char *root, item *it, const char *mod, char *dst, size_t dn) {
  static __thread char was[P], at[8][P], to[8][120]; static __thread int wn, n, pc; char f[P];
  if (strcmp(was, root) || wn != p->n) { snprintf(was, sizeof was, "%s", root); wn = p->n; n = pc = 0;
    for (int i = 0; i < p->n; i++) { char l[P]; snprintf(l, sizeof l, "%s", p->v[i].src); lower(l); if (strcmp(ext(l), ".ff")) continue; if (snprintf(f, sizeof f, "%s/%s", root, p->v[i].src) >= (int)sizeof f) continue; int k = ff_kind(f); if (k < 0) continue; int own = 0; for (int q = m->hb[hashs(base(l)) % HN]; q >= 0; q = m->e[q].nb) own |= !strcmp(base(m->e[q].low), base(l)); if (own) continue; if (k != 2) { pc = 1; continue; }
      char z[80]; snprintf(z, sizeof z, "%.*s", (int)(strlen(base(l)) - 3), base(l)); int ismod = in(z, "core_mod|zm_mod|mp_mod|cp_mod"); if (!ismod && strlen(z) > 3 && z[2] == '_' && strncmp(z, "zm_", 3) && strncmp(z, "mp_", 3) && strncmp(z, "cp_", 3)) continue; if (strspn(z, "abcdefghijklmnopqrstuvwxyz0123456789_") != strlen(z) || n == 8) continue;
      char d[P]; snprintf(d, sizeof d, "%s", p->v[i].src); char *s = strrchr(d, '/'); if (s) *s = 0; else *d = 0; if (!strcasecmp(base(d), "zone")) { s = strrchr(d, '/'); if (s) *s = 0; else *d = 0; } if (*d) strcat(d, "/"); int had = 0; for (int q = 0; q < n; q++) had |= !strcmp(at[q], d); if (had) continue;
      snprintf(at[n], P, "%s", d); if (!ismod) snprintf(to[n], sizeof to[n], BO3DIR "/usermaps/%.70s/", z); else { char nm[60]; int k2 = 0; const char *src = *d ? 0 : mod; char d2[P]; if (!src) { snprintf(d2, sizeof d2, "%.*s", (int)strlen(d) - 1, d); src = base(d2); } for (const char *c = src; *c && k2 < 40; c++) nm[k2++] = isalnum((uint8_t)*c) ? tolower((uint8_t)*c) : '_'; nm[k2] = 0; snprintf(to[n], sizeof to[n], BO3DIR "/mods/%s/", k2 ? nm : "mod"); } n++; } }
  if (!n && !pc) return 0; int best = -1; for (int i = 0; i < n; i++) if (!strncmp(it->src, at[i], strlen(at[i])) && (best < 0 || strlen(at[i]) > strlen(at[best]))) best = i;
  if (best < 0) { if (!pc) return 0; it->why = "Made for the PC version. Convert it on a PC first with PS4 .FF Porter (github.com/ItsJokerZz/PS4-BO3-Customs), then add the result"; return 3; }
  if (snprintf(dst, dn, "%s%s", to[best], it->src + strlen(at[best])) >= (int)dn || !safe_rel(dst)) return 0; it->why = strstr(to[best], "/usermaps/") ? "Custom map. BO3-Customs shows it under CUSTOM in Zombies" : "Mod for BO3-Customs"; return 1;
}

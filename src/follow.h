/* Knowing where a mod came from, and whether there is a newer one. Nothing here is about one game or one mod.
 * Kept next to each mod as from.json. Neither site needs an account to look; Nexus wants one to download. */
#define FF(S, D) S(site) S(page) S(gid) S(dom) S(fid) S(file) S(fname) S(cat) S(md5) S(ver) S(nfid) S(nfile) S(nname) S(nver) S(nmd5) S(skip) S(fail) S(told) S(err) D(date) D(ndate) D(nsize) D(sure) D(seen) D(cur)
typedef struct { char site[8], page[24], gid[16], dom[80], fid[24], file[256], fname[256], cat[24], md5[40], ver[40], nfid[24], nfile[256], nname[256], nver[40], nmd5[40], skip[24], fail[24], told[24], err[160]; double date, ndate, nsize, sure, seen, cur; } from;
static pthread_mutex_t FL = PTHREAD_MUTEX_INITIALIZER;
static int from_load(const char *tid, const char *mid, from *f) {
  memset(f, 0, sizeof *f); char p[P]; moddir(p, tid, mid, "from.json"); char *b = slurp(p, 65536, 0); J *j = jparse(b); free(b); if (!j) return 0;
#define S(k) snprintf(f->k, sizeof f->k, "%s", js(j, #k));
#define D(k) f->k = jnum(j, #k);
  FF(S, D)
#undef S
#undef D
  jfree(j); return 1;
}
static void from_json(sb *b, const from *f) {
  int c = 0;
#define S(k) sbf(b, "%s\"" #k "\":", c++ ? "," : "{"); sbj(b, f->k);
#define D(k) sbf(b, ",\"" #k "\":%.0f", f->k);
  FF(S, D)
#undef S
#undef D
  sbs(b, "}");
}
static int from_save(const char *tid, const char *mid, const from *f) { char p[P]; sb b = { 0 }; from_json(&b, f); moddir(p, tid, mid, "from.json"); int r = spit(p, b.s, b.n); free(b.s); return r; }
/* put md5 of a file in o; both sites publish it */
static void md5_block(uint32_t h[4], const uint8_t *p) {
  static uint32_t K[64]; static const uint8_t R[16] = { 7,12,17,22, 5,9,14,20, 4,11,16,23, 6,10,15,21 }; if (!K[63]) for (int i = 0; i < 64; i++) K[i] = (uint32_t)(fabs(sin(i + 1)) * 4294967296.0);
  uint32_t a = h[0], b = h[1], c = h[2], d = h[3], w[16]; for (int i = 0; i < 16; i++) w[i] = p[4 * i] | p[4 * i + 1] << 8 | p[4 * i + 2] << 16 | (uint32_t)p[4 * i + 3] << 24;
  for (int i = 0; i < 64; i++) { uint32_t f; int g; if (i < 16) { f = (b & c) | (~b & d); g = i; } else if (i < 32) { f = (d & b) | (~d & c); g = (5 * i + 1) & 15; } else if (i < 48) { f = b ^ c ^ d; g = (3 * i + 5) & 15; } else { f = c ^ (b | ~d); g = 7 * i & 15; } f += a + K[i] + w[g]; a = d; d = c; c = b; int r = R[(i / 16) * 4 + (i & 3)]; b += f << r | f >> (32 - r); }
  h[0] += a; h[1] += b; h[2] += c; h[3] += d;
}
static int md5file(const char *p, char o[33]) {
  o[0] = 0; FILE *f = fopen(p, "rb"); if (!f) return -1; uint32_t h[4] = { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476 }; uint8_t *b = malloc(1 << 18), t[128] = { 0 }; uint64_t all = 0; size_t n = 0, k; if (!b) { fclose(f); return -1; }
  for (;;) { n = 0; while (n < (1 << 18) && (k = fread(b + n, 1, (1 << 18) - n, f))) n += k; all += n; size_t full = n / 64 * 64; for (size_t i = 0; i < full; i += 64) md5_block(h, b + i); if (n < (1 << 18)) { size_t r = n - full, z = r < 56 ? 64 : 128; memcpy(t, b + full, r); t[r] = 0x80; for (int i = 0; i < 8; i++) t[z - 8 + i] = (uint8_t)(all * 8 >> 8 * i); md5_block(h, t); if (z == 128) md5_block(h, t + 64); break; } }
  int bad = ferror(f); fclose(f); free(b); if (bad) return -1; for (int i = 0; i < 16; i++) sprintf(o + 2 * i, "%02x", h[i / 4] >> 8 * (i & 3) & 255); return 0;
}
/* Names Nexus gives its downloads:  Name-1234-1-0-1700000000   and   Name 1234 1.0 2026-01-31T18-59Z abc  */
typedef struct { char stem[256], ver[40], cand[4][24]; int nc; double date; int minute; } nxname;
static int digits(const char *s) { return *s && strspn(s, "0123456789") == strlen(s); }
static int nx_parse(const char *file, nxname *o) {
  memset(o, 0, sizeof *o); char b[256]; snprintf(b, sizeof b, "%s", base(file)); if (arch_name(b)) b[strlen(b) - strlen(ext(b))] = 0; { char *x = strrchr(b, '('); if (x && x > b && x[-1] == ' ' && isdigit((uint8_t)x[1]) && strchr(x, ')') && !strchr(x, ')')[1]) x[-1] = 0; }   /* "name (1)" from a browser */
  for (char *s = b; (s = strchr(s, ' ')); s++) { int id = 0, y, mo, d, h, mi; char v[40], w[24]; if (sscanf(s, " %23[0-9]%n", w, &id) < 1 || s[id] != ' ' || sscanf(s + id, " %39s %4d-%2d-%2dT%2d-%2d", v, &y, &mo, &d, &h, &mi) != 6) continue; struct tm t; memset(&t, 0, sizeof t); t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = d; t.tm_hour = h; t.tm_min = mi; o->date = (double)timegm(&t); o->minute = 1; strcpy(o->cand[0], w); o->nc = 1; strcpy(o->ver, v); snprintf(o->stem, sizeof o->stem, "%.*s", (int)(s - b), b); return *o->stem != 0; }
  char *x = strrchr(b, '-'); if (!x || strlen(x + 1) != 10 || !digits(x + 1)) return 0; o->date = atof(x + 1); *x = 0; char *run = 0;
  for (;;) { x = strrchr(b, '-'); if (!x || x == b || !isalnum((uint8_t)x[1]) || strlen(x + 1) > 12 || !strpbrk(x + 1, "0123456789")) break; if (!isdigit((uint8_t)x[1]) && !(run && strlen(x + 1) < 5)) break; *x = 0; run = x; }
  if (!run) return 0; const char *e = b + strlen(b); (void)e; char all[256]; snprintf(all, sizeof all, "%s", base(file)); size_t at = strlen(b); snprintf(o->stem, sizeof o->stem, "%s", b); char *q = all + at + 1, *sv, *ts = strrchr(all, '-'); if (!ts || ts <= q) return 0; *ts = 0; int first = 1;
  while (*q && !isdigit((uint8_t)q[strspn(q, "0123456789")]) && q[strspn(q, "0123456789")] != '-' && q[strspn(q, "0123456789")]) { char *d = strchr(q, '-'); if (!d) return 0; size_t z = strlen(o->stem); snprintf(o->stem + z, sizeof o->stem - z, "-%.*s", (int)(d - q), q); q = d + 1; }   /* "4K" before the number belongs to the name */
  for (char *t = strtok_r(q, "-", &sv); t; t = strtok_r(0, "-", &sv)) { if (digits(t) && o->nc < 4 && strlen(t) < 12) strcpy(o->cand[o->nc++], t); if (!first) { size_t z = strlen(o->ver); snprintf(o->ver + z, sizeof o->ver - z, "%s%s", z ? "." : "", t); } first = 0; } return o->nc > 0 && *o->stem;
}
/* the name without its version, so "Mod v1.2" and "Mod v1.3" are the same thing and "Mod 2K" and "Mod 4K" are not */
static void family(const char *name, const char *ver, char *o, size_t n) {
  char b[256]; snprintf(b, sizeof b, "%s", name); if (arch_name(b)) b[strlen(b) - strlen(ext(b))] = 0; lower(b); { size_t l = strlen(b); if (l > 6 && b[l - 6] == '_' && strspn(b + l - 5, "0123456789abcdef") == 5) b[l - 6] = 0; }   /* GameBanana's own ending */
  char v[40]; snprintf(v, sizeof v, "%s", ver); lower(v); if (strlen(v) > 0) { char *h = strstr(b, v); size_t l = strlen(v); if (h && !(h > b && isdigit((uint8_t)h[-1])) && !isalnum((uint8_t)h[l])) memset(h, ' ', l); }
  size_t k = 0; for (char *s = b; *s && k < n - 1;) { char *t = s; int prev = s > b && isalnum((uint8_t)s[-1]), vv = *t == 'v' && !prev && isdigit((uint8_t)t[1]); if (vv) t++; if (isdigit((uint8_t)*t) && !(s > b && isdigit((uint8_t)s[-1]))) { char *e = t; int dots = 0; for (;;) { while (isdigit((uint8_t)*e)) e++; if ((*e == '.' || *e == '_') && isdigit((uint8_t)e[1])) { e++; dots++; } else break; } if ((vv || dots) && !(isalpha((uint8_t)*e) && isalpha((uint8_t)e[1]))) { s = e; if (isalpha((uint8_t)*s) && !isalnum((uint8_t)s[1])) s++; continue; } while (s < e) { if (k < n - 1) o[k++] = *s; s++; } continue; } if (isalnum((uint8_t)*s) || (uint8_t)*s > 127) o[k++] = *s; s++; }
  if (k && o[k - 1] == 'v') { o[k] = 0; if (k > 1 && strlen(ver)) k--; } o[k] = 0;
}
static double added_at(const char *mid) { size_t l = strlen(mid); char h[24]; if (l < 8 || l > 24) return 0; snprintf(h, sizeof h, "%.*s", (int)(l - 6), mid + 1); return (double)strtoll(h, 0, 16); }
/* called as a mod comes in, while its zip is still there */
static void from_new(const char *tid, const mod *m, const char *file, const char *name, const char *src) {
  from f; memset(&f, 0, sizeof f); snprintf(f.file, sizeof f.file, "%s", *name ? name : base(file)); md5file(file, f.md5); f.cur = 1;
  const char *u = src; if (!strncmp(u, "https://gamebanana.com/dl/", 26)) { snprintf(f.fid, sizeof f.fid, "%.*s", (int)strspn(u + 26, "0123456789"), u + 26); const char *h = strchr(u, '#'); if (h && digits(h + 1) && strlen(h + 1) < 20) { strcpy(f.site, "gb"); snprintf(f.page, sizeof f.page, "%.23s", h + 1); } }
  nxname x; if (!f.site[0] && nx_parse(f.file, &x)) { snprintf(f.ver, sizeof f.ver, "%s", x.ver); f.date = x.date; } from_save(tid, m->id, &f);
}

typedef struct { char fid[24], file[256], name[256], ver[40], md5[40], cat[24]; double date, size; int cur, dirty; } ffile;
typedef struct { ffile *v; int n; char ver[40]; } flist;
static ffile *fl_add(flist *l) { ffile *q = realloc(l->v, (l->n + 1) * sizeof *q); if (!q) return 0; l->v = q; memset(&l->v[l->n], 0, sizeof *q); return &l->v[l->n++]; }
static int list_gb(const char *page, flist *l, char *err, size_t en) {
  char u[200]; sb r = { 0 }; snprintf(u, sizeof u, "https://gamebanana.com/apiv11/Mod/%s/ProfilePage", page); if (fetch(u, &r, 0, 0, err, en)) { free(r.s); return -1; } sbn(&r, "", 1); J *j = jparse(r.s); free(r.s);
  if (!j || j->t != 'o' || !jg(j, "_idRow")) { jfree(j); snprintf(err, en, "GameBanana's answer didn't make sense"); return -1; } snprintf(l->ver, sizeof l->ver, "%s", js(j, "_sVersion"));
  for (int a = 0; a < 2; a++) { J *q = jg(j, a ? "_aArchivedFiles" : "_aFiles"); for (J *x = q ? q->c : 0; x; x = x->next) { ffile *f = fl_add(l); if (!f) break; snprintf(f->fid, sizeof f->fid, "%.0f", jnum(x, "_idRow")); snprintf(f->file, sizeof f->file, "%s", js(x, "_sFile")); strcpy(f->name, f->file); snprintf(f->md5, sizeof f->md5, "%s", js(x, "_sMd5Checksum")); f->date = jnum(x, "_tsDateAdded"); f->size = jnum(x, "_nFilesize"); f->cur = !a && !jnum(x, "_bIsArchived") && arch_name(f->file); const char *av = js(x, "_sAvResult"); f->dirty = *av && strcmp(av, "clean"); } }
  jfree(j); return 0;
}
static int list_nx(const char *gid, const char *page, flist *l, char *err, size_t en) {
  char v[100]; snprintf(v, sizeof v, "{\"modId\":\"%s\",\"gameId\":\"%s\"}", page, gid); J *j = nexus("query($modId: ID!, $gameId: ID!) { modFiles(modId: $modId, gameId: $gameId) { fileId name version category date uri } }", v, err, en); if (!j) return -1;
  J *q = jg(jg(j, "data"), "modFiles"); for (J *x = q ? q->c : 0; x; x = x->next) { ffile *f = fl_add(l); if (!f) break; snprintf(f->fid, sizeof f->fid, "%.0f", jnum(x, "fileId")); snprintf(f->file, sizeof f->file, "%s", js(x, "uri")); snprintf(f->name, sizeof f->name, "%s", js(x, "name")); snprintf(f->ver, sizeof f->ver, "%s", js(x, "version")); snprintf(f->cat, sizeof f->cat, "%s", js(x, "category")); f->date = jnum(x, "date"); f->cur = in(f->cat, "MAIN|UPDATE|OPTIONAL|MISCELLANEOUS"); }
  jfree(j); return 0;
}
/* which game this is on Nexus: its short name in links, and its number */
static int nx_game(const game *g, char *dom, size_t dn, char *gid, size_t gn, char *err, size_t en) {
  char p[P]; snprintf(p, sizeof p, HOME "/index/%s.nxid", g->id); char *c = slurp(p, 100, 0); dom[0] = gid[0] = 0; if (c) { char a[80] = "", b[16] = ""; if (sscanf(c, "%79[a-z0-9] %15[0-9]", a, b) == 2) { snprintf(dom, dn, "%s", a); snprintf(gid, gn, "%s", b); } free(c); if (gid[0]) return 0; }
  char nm[160]; short_name(g, nm, sizeof nm); int best = 0; for (int t = 0; t < 2 && best < 2; t++) { if (t && !cut_name(nm)) break; sb v = { 0 }; sbs(&v, "{\"filter\":{\"name\":{\"value\":"); sbj(&v, nm); sbs(&v, ",\"op\":\"WILDCARD\"}}}");
    J *j = nexus("query($filter: GamesSearchFilter) { games(filter: $filter, count: 80, offset: 0, sort: [{ downloads: { direction: DESC } }]) { nodes { id name domainName } } }", v.s, err, en); free(v.s); if (!j) return -1;
    J *l = jg(jg(jg(j, "data"), "games"), "nodes"); for (J *x = l ? l->c : 0; x; x = x->next) { int k = same_game(g->name, js(x, "name")); if (k > best) { best = k; snprintf(dom, dn, "%s", js(x, "domainName")); snprintf(gid, gn, "%.0f", jnum(x, "id")); } } jfree(j); }
  if (!best || !gid[0] || strspn(dom, "abcdefghijklmnopqrstuvwxyz0123456789") != strlen(dom)) { dom[0] = gid[0] = 0; return 1; } char o[120]; snprintf(o, sizeof o, "%s %s", dom, gid); spit(p, o, strlen(o)); return 0;
}
static int nx_domain(const char *dom, char *gid, size_t gn, char *err, size_t en) { char v[120]; snprintf(v, sizeof v, "{\"d\":\"%s\"}", dom); J *j = nexus("query($d: String) { game(domainName: $d) { id } }", v, err, en); if (!j) return -1; double id = jnum(jg(jg(j, "data"), "game"), "id"); jfree(j); if (id < 1) return 1; snprintf(gid, gn, "%.0f", id); return 0; }

/* find the file we have in the site's list, then a newer version of that same file */
static ffile *have(flist *l, const from *f, const nxname *x) {
  for (int i = 0; i < l->n; i++) if (*f->fid && !strcmp(l->v[i].fid, f->fid)) return &l->v[i];
  for (int i = 0; i < l->n; i++) if (*f->md5 && *l->v[i].md5 && !strcasecmp(l->v[i].md5, f->md5)) return &l->v[i];
  ffile *r = 0; int n = 0; if (x) { for (int i = 0; i < l->n; i++) { double d = l->v[i].date; if (x->minute ? floor(d / 60) == floor(x->date / 60) : d == x->date) { r = &l->v[i]; n++; } } if (n == 1) return r; if (n > 1) { char a[256], b[256]; family(x->stem, x->ver, a, sizeof a); for (int i = 0; i < l->n; i++) { double d = l->v[i].date; family(l->v[i].name, l->v[i].ver, b, sizeof b); if ((x->minute ? floor(d / 60) == floor(x->date / 60) : d == x->date) && !strcmp(a, b)) return &l->v[i]; } } return 0; }
  for (int i = 0; i < l->n; i++) if (!strcasecmp(l->v[i].file, base(f->file))) { r = &l->v[i]; n++; } return n == 1 ? r : 0;
}
static ffile *newest(flist *l, const ffile *c, int nx, int *sure) {
  *sure = 0; ffile *r = 0; int k = 0, same_ = 0; char a[256], b[256]; family(c->name, c->ver, a, sizeof a);
  for (int i = 0; i < l->n; i++) { ffile *f = &l->v[i]; if (!f->cur || f->dirty || f->date <= c->date + 60 || !strcmp(f->fid, c->fid)) continue; if (nx && !strcmp(f->cat, "UPDATE") && strcmp(c->cat, "UPDATE")) continue; family(f->name, f->ver, b, sizeof b); if (strcmp(a, b)) continue; k++; if (!r || f->date > r->date) r = f; same_ = nx && !strcasecmp(f->name, c->name); }
  if (r) { *sure = k == 1 && *a && (!c->cur || (nx && same_ && *c->ver && *r->ver && strcmp(c->ver, r->ver))); return r; } if (c->cur) return 0;
  for (int i = 0; i < l->n; i++) { ffile *f = &l->v[i]; if (!f->cur || (nx && strcmp(f->cat, "MAIN"))) continue; k++; r = f; } return k == 1 && !r->dirty && r->date > c->date + 60 ? r : 0;   /* renamed: the only one left. Shown, never put on by itself */
}
/* one mod. 1 = there is a newer one, 0 = no, -1 = couldn't look, -2 = don't know where it's from */
static int follow(const game *g, const mod *m, char *err, size_t en) {
  from f; if (!from_load(g->id, m->id, &f)) { snprintf(f.file, sizeof f.file, "%s", m->name); f.cur = 1; }
  flist l = { 0 }; nxname x; int named = nx_parse(f.file, &x), r = -2, sure = 0; ffile *c = 0, *n = 0; err[0] = 0;
  if (!f.md5[0]) { DIR *d = opendir(HOME "/inbox"); struct dirent *e; while (d && !f.md5[0] && (e = readdir(d))) { char p[P]; struct stat st; if (e->d_name[0] == '.' || snprintf(p, sizeof p, HOME "/inbox/%s", e->d_name) >= (int)sizeof p || stat(p, &st) || !S_ISREG(st.st_mode) || (double)st.st_size != m->size || crcfile(p) != m->crc) continue; md5file(p, f.md5); if (!named) { snprintf(f.file, sizeof f.file, "%s", e->d_name); named = nx_parse(f.file, &x); } } if (d) closedir(d); }
  if (!f.site[0] && !strncmp(m->src, "https://gamebanana.com/dl/", 26)) { const char *h = strchr(m->src, '#'); snprintf(f.fid, sizeof f.fid, "%.*s", (int)strspn(m->src + 26, "0123456789"), m->src + 26); if (h && digits(h + 1)) { strcpy(f.site, "gb"); snprintf(f.page, sizeof f.page, "%.23s", h + 1); } }
  if (!f.site[0] && f.md5[0]) {                    /* the zip's fingerprint: works whatever the file is called */
    char v[80]; snprintf(v, sizeof v, "{\"md5s\":[\"%s\"]}", f.md5); J *j = nexus("query($md5s: [String!]!) { fileHashes(md5s: $md5s) { gameId modFile { fileId modId game { domainName } } } }", v, err, en); if (!j) { r = -1; if (!named) goto out; } else { char dom[80] = "", gid[16] = "", e2[200]; J *q = jg(jg(j, "data"), "fileHashes"), *best = 0; for (J *y = q ? q->c : 0; y; y = y->next) if (jnum(jg(y, "modFile"), "modId") > 0 && !best) best = y; if (best && best->next) { nx_game(g, dom, sizeof dom, gid, sizeof gid, e2, sizeof e2); for (J *y = q->c; y; y = y->next) if (jnum(y, "gameId") == atof(gid) && jnum(jg(y, "modFile"), "modId") > 0) best = y; }
      if (best) { J *mf = jg(best, "modFile"); strcpy(f.site, "nx"); snprintf(f.page, sizeof f.page, "%.0f", jnum(mf, "modId")); snprintf(f.fid, sizeof f.fid, "%.0f", jnum(mf, "fileId")); snprintf(f.gid, sizeof f.gid, "%.0f", jnum(best, "gameId")); snprintf(f.dom, sizeof f.dom, "%s", js(jg(mf, "game"), "domainName")); if (strspn(f.dom, "abcdefghijklmnopqrstuvwxyz0123456789") != strlen(f.dom)) f.dom[0] = 0; } jfree(j); } }
  if (!f.site[0] && named) {                       /* the name Nexus gave it. Believed only if the site has a file from that very moment */
    int k = nx_game(g, f.dom, sizeof f.dom, f.gid, sizeof f.gid, err, en); if (k < 0) { r = -1; goto out; } if (!k) for (int i = 0; i < x.nc && !c; i++) { free(l.v); memset(&l, 0, sizeof l); if (list_nx(f.gid, x.cand[i], &l, err, en)) { r = -1; continue; } c = have(&l, &f, &x); if (c) { strcpy(f.site, "nx"); strcpy(f.page, x.cand[i]); } } if (!c) { free(l.v); memset(&l, 0, sizeof l); f.dom[0] = f.gid[0] = 0; } }
  if (!f.site[0]) goto out;
  int nx = f.site[0] == 'n'; if (nx && !f.gid[0]) { int k = nx_domain(f.dom, f.gid, sizeof f.gid, err, en); if (k) { r = -1; if (k > 0) snprintf(err, en, "Nexus Mods doesn't know that link"); goto out; } } if (!l.n && (nx ? list_nx(f.gid, f.page, &l, err, en) : list_gb(f.page, &l, err, en))) { r = -1; goto out; }
  if (!c) c = have(&l, &f, named ? &x : 0); ffile t; memset(&t, 0, sizeof t);
  if (c) { t = *c; if (!*t.ver && !nx) { int last = 1; for (int i = 0; i < l.n; i++) last &= l.v[i].date <= c->date + 60; snprintf(t.ver, sizeof t.ver, "%s", last ? l.ver : f.ver); } snprintf(f.fid, sizeof f.fid, "%s", t.fid); snprintf(f.fname, sizeof f.fname, "%s", t.name); snprintf(f.cat, sizeof f.cat, "%s", t.cat); if (*t.ver) snprintf(f.ver, sizeof f.ver, "%s", t.ver); f.date = t.date; if (!nx) t.ver[0] = 0; }
  else { snprintf(t.fid, sizeof t.fid, "%s", f.fid); snprintf(t.name, sizeof t.name, "%s", *f.fname ? f.fname : named ? x.stem : f.file); snprintf(t.ver, sizeof t.ver, "%s", nx ? f.ver : ""); snprintf(t.cat, sizeof t.cat, "%s", f.cat); t.date = f.date ? f.date : added_at(m->id); }   /* the site took it down */
  f.cur = t.cur; n = newest(&l, &t, nx, &sure); r = 0;
out:
  if (n && !strcmp(n->fid, f.skip)) n = 0; if (r == 0 && n) r = 1;
  if (r >= 0) { snprintf(f.nfid, sizeof f.nfid, "%s", n ? n->fid : ""); snprintf(f.nfile, sizeof f.nfile, "%s", n ? n->file : ""); snprintf(f.nname, sizeof f.nname, "%s", n ? n->name : ""); snprintf(f.nver, sizeof f.nver, "%s", n ? f.site[0] == 'g' ? l.ver : n->ver : ""); snprintf(f.nmd5, sizeof f.nmd5, "%s", n ? n->md5 : ""); f.ndate = n ? n->date : 0; f.nsize = n ? n->size : 0; f.sure = sure; }
  snprintf(f.err, sizeof f.err, "%s", r == -1 ? err : ""); if (r != -1) f.seen = (double)time(0); free(l.v);
  pthread_mutex_lock(&FL); { from o; if (from_load(g->id, m->id, &o)) { strcpy(f.skip, o.skip); strcpy(f.fail, o.fail); if (*f.nfid && !strcmp(f.nfid, f.skip)) f.nfid[0] = 0; if (strcmp(o.site, f.site) && *o.site) { pthread_mutex_unlock(&FL); return r; } } from_save(g->id, m->id, &f); } pthread_mutex_unlock(&FL); return r;
}

/* ---- the version before an update is kept as old_<mod>, so there is a way back ---- */
static void prevdir(char *o, const char *tid, const char *mid) { snprintf(o, P, HOME "/mods/%s/old_%s", tid, mid); }
static void newid(char *o, size_t n) { struct timeval tv; gettimeofday(&tv, 0); snprintf(o, n, "m%lx%05lx", (long)tv.tv_sec, (long)tv.tv_usec); }
static void rename_resume(const char *tid, const char *a, const char *b) { char p[P]; char *t = slurp(TF("resume"), 1 << 16, 0), *h = t ? strstr(t, a) : 0; if (h) { sb s = { 0 }; sbn(&s, t, h - t); sbs(&s, b); sbs(&s, h + strlen(a)); spit(TF("resume"), s.s, s.n); free(s.s); } free(t); }
/* put a new version where the old one was: same place in the list, same switch, same choice */
static int take_place(game *g, mod *old, mod *nw, const char *msg) {
  char a[P], b[P]; int was = old->on, ran = old->nok + old->ntry > 0; nw->order = old->order; nw->force = old->force; if (*old->option) { snprintf(nw->option, sizeof nw->option, "%s", old->option); } replan(g, nw);
  if (ran && !(nw->nok + nw->ntry)) { mod_erase(g->id, nw); done(1, "Nothing in the new version of %s can run here, so I kept the old one.", old->name); return -1; }
  nw->on = was && nw->nok + nw->ntry > 0; old->on = 0; mod_save(g->id, old); mod_save(g->id, nw); if (was && reapply(g, 0)) { old->on = 1; mod_save(g->id, old); nw->on = 0; mod_save(g->id, nw); mod_erase(g->id, nw); return -1; }
  char x2[P], lost[120] = ""; if (*old->option) { moddir(x2, g->id, nw->id, "plan.json"); char *t = slurp(x2, 1 << 20, 0); J *j = jparse(t); J *o = jg(j, "options"); int has = 0; for (J *y = o ? o->c : 0; y; y = y->next) has |= y->s && !strcmp(y->s, old->option); if (!has && o && o->c) snprintf(lost, sizeof lost, " Its choices changed, so open it and pick yours again."); jfree(j); free(t); }
  rename_resume(g->id, old->id, nw->id); old->on = was; mod_save(g->id, old); prevdir(b, g->id, old->id); rmtree(b); moddir(a, g->id, old->id, ""); prevdir(b, g->id, nw->id); rmtree(b); if (rename(a, b)) { rmtree(a); } inbox_purge(old); touch_game(g->id); done(0, "%s%s", msg, lost); return 0;
}
static int same_source(const from *a, const from *b) {
  nxname x, y; char p[256], q[256]; int i = nx_parse(a->file, &x), j = nx_parse(b->file, &y); if (i && j) { family(x.stem, x.ver, p, sizeof p); family(y.stem, y.ver, q, sizeof q); return !strcmp(x.cand[0], y.cand[0]) && *p && !strcmp(p, q); }
  if (!*a->site || strcmp(a->site, b->site) || strcmp(a->page, b->page) || !strcmp(a->fid, b->fid)) return 0; family(*a->fname ? a->fname : a->file, a->ver, p, sizeof p); family(*b->fname ? b->fname : b->file, b->ver, q, sizeof q); return *p && !strcmp(p, q);
}
/* a mod just came in: is it a new version of one that's already here? */
static int took_over(game *g, mod *m) {
  from f, o; if (!from_load(g->id, m->id, &f)) return 0; mod *ms; int n = mods_of(g->id, &ms), r = 0;
  for (int i = 0; i < n && !r; i++) if (strcmp(ms[i].id, m->id) && from_load(g->id, ms[i].id, &o)) { nxname x; if (*o.nfid && *f.fid && !strcmp(o.nfid, f.fid) && !strcmp(o.site, f.site) && !strcmp(o.page, f.page)) r = 1; else if (*o.nfid && *o.site == 'n' && nx_parse(f.file, &x) && (x.minute ? floor(o.ndate / 60) == floor(x.date / 60) : o.ndate == x.date)) { for (int c = 0; c < x.nc; c++) r |= !strcmp(x.cand[c], o.page); } if (!r) r = same_source(&f, &o); if (!r) continue;
      char t[400]; snprintf(t, sizeof t, "%.150s is now version %.39s. The one before is kept, in case you want it back.", ms[i].name, *f.ver ? f.ver : *o.nver ? o.nver : "from the new file"); if (!*f.ver && !*o.nver) snprintf(t, sizeof t, "%.150s was replaced by the new file. The one before is kept, in case you want it back.", ms[i].name); take_place(g, &ms[i], m, t); }
  free(ms); return r;
}
static void go_back(game *g, mod *m) {
  char a[P], b[P], id[32]; mod o; prevdir(a, g->id, m->id); if (!isdir(a)) { done(1, "There's no older version kept"); return; } newid(id, sizeof id); moddir(b, g->id, id, ""); if (rename(a, b) || !mod_load(g->id, id, &o)) { done(1, "Couldn't bring the old version back"); return; }
  from f, nf; from_load(g->id, m->id, &nf); int was = m->on; o.on = was; o.order = m->order; replan(g, &o); m->on = 0; mod_save(g->id, &o); mod_save(g->id, m);
  if (was && reapply(g, 0)) { m->on = 1; mod_save(g->id, m); o.on = 1; mod_save(g->id, &o); rename(b, a); return; }
  if (from_load(g->id, id, &f)) { snprintf(f.skip, sizeof f.skip, "%s", *nf.fid ? nf.fid : f.nfid); f.nfid[0] = 0; from_save(g->id, id, &f); } rename_resume(g->id, m->id, id); mod_erase(g->id, m); touch_game(g->id); done(0, "%s is back to the version before. I won't offer that update again.", o.name);
}
static void mod_update(game *g, mod *m, int alone) {
  from f; if (!from_load(g->id, m->id, &f) || !*f.nfid) { done(1, "There's no newer version of %s", m->name); return; } if (*f.site != 'g') { done(1, "Nexus Mods needs you to download this one yourself"); return; } if (!digits(f.nfid)) return;
  if (game_running(g->id)) { done(1, "Close %s first, then update.", g->name); return; }
  char p[P], u[120], err[200] = "", h[33] = ""; struct stat st; const char *x = ext(f.nfile); snprintf(p, sizeof p, HOME "/tmp/update%s", in(x, ".zip|.7z|.rar") ? x : ".zip"); snprintf(u, sizeof u, "https://gamebanana.com/dl/%s", f.nfid); job(-1, "Downloading %s", m->name);
  int bad = fetch(u, 0, p, f.nsize, err, sizeof err); if (!bad && ((f.nsize > 0 && !stat(p, &st) && (double)st.st_size != f.nsize) || (*f.nmd5 && (md5file(p, h) || strcasecmp(h, f.nmd5))))) { bad = 1; snprintf(err, sizeof err, "The download was damaged, so nothing was changed. Try again"); }
  if (bad) { unlink(p); if (alone) { snprintf(f.fail, sizeof f.fail, "%s", f.nfid); pthread_mutex_lock(&FL); from_save(g->id, m->id, &f); pthread_mutex_unlock(&FL); } done(1, "%s: %s.", m->name, err); return; }
  char nm[220], s[160], t[400]; snprintf(nm, sizeof nm, "%.199s%s", m->name, ext(p)); snprintf(s, sizeof s, "https://gamebanana.com/dl/%s#%s", f.nfid, f.page); mod n; int r = add_mod(g, p, nm, s, &n, 1); unlink(p);
  if (!r) { from k; if (from_load(g->id, n.id, &k)) { snprintf(k.ver, sizeof k.ver, "%s", f.nver); snprintf(k.file, sizeof k.file, "%s", f.nfile); snprintf(k.fname, sizeof k.fname, "%s", f.nname); k.date = f.ndate; from_save(g->id, n.id, &k); } if (*f.nver) snprintf(t, sizeof t, "%.150s is now version %s.", m->name, f.nver); else snprintf(t, sizeof t, "%.150s is up to date now.", m->name); r = take_place(g, m, &n, t); if (!r && alone) note("%.150s in %.80s was updated.", m->name, g->name); }
  if (r && alone && from_load(g->id, m->id, &f)) { snprintf(f.fail, sizeof f.fail, "%s", f.nfid); from_save(g->id, m->id, &f); }
}
/* the player says where a mod is from */
static int set_page(const char *tid, const mod *m, const char *u) {
  from f; if (!from_load(tid, m->id, &f)) { snprintf(f.file, sizeof f.file, "%s", m->name); } char d[80] = "", id[24] = ""; const char *h = strstr(u, "gamebanana.com/mods/"), *q = strstr(u, "nexusmods.com/"); if (h) { if (sscanf(h + 20, "%20[0-9]", id) != 1) return -1; strcpy(f.site, "gb"); } else if (q) { q += 14; if (!strncmp(q, "games/", 6)) q += 6; if (sscanf(q, "%70[a-z0-9]/mods/%20[0-9]", d, id) != 2) return -1; strcpy(f.site, "nx"); } else return -1;
  strcpy(f.page, id); strcpy(f.dom, d); f.gid[0] = f.fid[0] = f.nfid[0] = f.fname[0] = f.err[0] = f.skip[0] = 0; f.seen = 0; return from_save(tid, m->id, &f);
}

/* ---- looking by itself: soon after a mod comes in, then twice a day ---- */
#define AUTOUP HOME "/update-mods"
static struct { int run, at, of, want, ready; char err[200]; } MU; static time_t mu_last;
static void upd_count(const char *tid, int *n) { mod *ms; int k = mods_of(tid, &ms); *n = 0; for (int i = 0; i < k; i++) { from f; if (from_load(tid, ms[i].id, &f) && *f.nfid) ++*n; } free(ms); }
static void follow_round(int all) {
  static game a[MAXG]; pthread_mutex_lock(&GL); int n = NG; memcpy(a, GM, sizeof a); pthread_mutex_unlock(&GL); int of = 0, at = 0, news = 0, bad = 0, good = 0; char err[200] = "", one[200] = "";
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n && running; i++) { mod *ms; int k = mods_of(a[i].id, &ms); for (int q = 0; q < k && running; q++) { from f; int h = from_load(a[i].id, ms[q].id, &f); if (!all && h && (f.seen || *f.err)) continue; if (!pass) { of++; continue; }
        MU.run = 1; MU.of = of; MU.at = ++at; char e[200]; int r = follow(&a[i], &ms[q], e, sizeof e); if (r == -1) { bad++; snprintf(err, sizeof err, "%s", e); } else good++; if (r == 1 && from_load(a[i].id, ms[q].id, &f) && strcmp(f.told, f.nfid)) { news++; snprintf(one, sizeof one, "%.199s", ms[q].name); snprintf(f.told, sizeof f.told, "%s", f.nfid); pthread_mutex_lock(&FL); from_save(a[i].id, ms[q].id, &f); pthread_mutex_unlock(&FL); }
        if (bad >= 3 && !good) { free(ms); goto end; } usleep(MU_GAP); } free(ms); if (!pass && i == n - 1 && !of) goto end; }
end: if (all) { snprintf(MU.err, sizeof MU.err, "%s", bad ? err : ""); if (good || !of) { mu_last = time(0); char t[24]; snprintf(t, sizeof t, "%lld", (long long)mu_last); spit(HOME "/followed", t, strlen(t)); } }
  MU.run = 0; if (news && !isfile(AUTOUP)) { if (news == 1) note("There's a newer version of %s. Open MADHOUSE to update it.", one); else note("%d of your mods have updates. Open MADHOUSE to see them.", news); }
}
static void follow_auto(void) {                    /* put on what is certain, one at a time, never while the game is open */
  if (!isfile(AUTOUP)) return; static game a[MAXG]; pthread_mutex_lock(&GL); int n = NG, k = busy || jq; memcpy(a, GM, sizeof a); pthread_mutex_unlock(&GL); if (k) return;
  for (int i = 0; i < n; i++) { mod *ms; int c = mods_of(a[i].id, &ms), hit = 0; for (int q = 0; q < c && !hit; q++) { from f; if (from_load(a[i].id, ms[q].id, &f) && *f.nfid && f.sure && *f.site == 'g' && strcmp(f.fail, f.nfid) && !game_running(a[i].id)) { jobt o; memset(&o, 0, sizeof o); strcpy(o.act, "mod"); strcpy(o.tid, a[i].id); snprintf(o.mid, sizeof o.mid, "%s", ms[q].id); strcpy(o.a, "update"); strcpy(o.name, "auto"); push(o); hit = 1; } } free(ms); if (hit) return; }
}
static void *follow_watch(void *u) {
  (void)u; { char *t = slurp(HOME "/followed", 30, 0); mu_last = t ? (time_t)atoll(t) : 0; free(t); } for (int i = 0; i < MU_FIRST && running; i++) sleep(1); time_t miss = 0;
  while (running) { int all = MU.want || ((time(0) - mu_last > 43200 || mu_last > time(0)) && time(0) - miss > 1800); if (all) { MU.want = 0; miss = time(0); } follow_round(all); follow_auto(); for (int i = 0; i < MU_STEP && running && !MU.want; i++) sleep(1); } return 0;
}

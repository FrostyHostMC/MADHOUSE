/* MADHOUSE - games that find everything through one index file called "toc" (Marvel's Spider-Man 2, Ratchet & Clank).
 * PC mods for them come as .stage, .suit and .modular. The new files go in an archive of their own and the index, a
 * copy of it, points there. Nothing about a game is known ahead of time: the console's own index is measured first,
 * and it is only used when every number in it agrees with the game's files. The formats were learned from
 * Tkachov's Overstrike (GPL-3.0), github.com/Tkachov/Overstrike; this is new code. Included by core.h. */
#define INS_TOC 0x34E89035u
#define DAT_ 0x44415431u
enum { T_ARC = 0x398ABFF0, T_HDR = 0x654BDED9, T_IDS = 0x506D7B8A, T_SIZ = 0x65BCF461, T_TID = 0x36A6C8CC, T_TCN = 0x62297090, T_CTY = 0x4A128222, T_CRF = 0x58B8558A };
#define T_SPN 0xEDE8ADA9u
#define T_TMT 0xC9FB9DDAu
#define T_CBU 0xE501186Fu
#define CFG_ 0x35F7AFA5u
#define SUITS 0x9C9C72A303FCFA30ull          /* configs/system/system_progression.config: the list of suits */

/* ---- names are stored as checksums ---- */
static uint32_t in32(const void *d, size_t n) { const uint8_t *b = d; uint32_t c = 0xEDB88320u; while (n--) { c ^= *b++; for (int k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xEDB88320u : c >> 1; } return c; }
static uint64_t in64(const char *s) {
  char t[P]; size_t n = 0; for (; *s && n < sizeof t - 1; s++) { char c = *s == '\\' ? '/' : (char)tolower((uint8_t)*s); if (c == '/' && (!n || t[n - 1] == '/')) continue; t[n++] = c; } if (n && t[n - 1] == '/') n--;
  if (!n) return 0; uint64_t c = 0xC96C5795D7870F42ull; for (size_t i = 0; i < n; i++) { c ^= (uint8_t)t[i]; for (int k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xC96C5795D7870F42ull : c >> 1; } return c >> 2 | 0x8000000000000000ull;
}

/* ---- the container: a table of sections, a block of text, then the sections ---- */
typedef struct { uint32_t tag, len; uint8_t *b; } isec;
typedef struct { uint32_t kind; int ns, nu; isec s[64]; const uint8_t *un, *str; size_t so, sn; } idat;   /* s: in file order */
static int id_open(idat *d, uint8_t *b, size_t n) {
  memset(d, 0, sizeof *d); if (n < 16 || rd32(b) != DAT_) return -1; d->kind = rd32(b + 4); size_t z = rd32(b + 8); d->ns = le(b + 12, 2); d->nu = le(b + 14, 2);
  if (z > n || d->ns > 64 || 16 + (size_t)d->ns * 12 + (size_t)d->nu * 8 > z) return -1; uint32_t at[64]; size_t lo = z;
  for (int i = 0; i < d->ns; i++) { uint8_t *e = b + 16 + 12 * i; isec s = { rd32(e), rd32(e + 8), 0 }; uint32_t o = rd32(e + 4); if (!s.len && (o > z || o < 16 + (size_t)d->ns * 12 + (size_t)d->nu * 8)) o = z; if (o > z || s.len > z - o || o < 16 + (size_t)d->ns * 12 + (size_t)d->nu * 8) return -1; s.b = b + o; if (o < lo) lo = o; int k = i; while (k && at[k - 1] > o) { at[k] = at[k - 1]; d->s[k] = d->s[k - 1]; k--; } at[k] = o; d->s[k] = s; }
  d->un = b + 16 + 12 * d->ns; d->so = 16 + 12 * d->ns + 8 * d->nu; d->str = b + d->so; d->sn = lo - d->so; return 0;
}
static isec *id_sec(idat *d, uint32_t tag) { for (int i = 0; i < d->ns; i++) if (d->s[i].tag == tag) return &d->s[i]; return 0; }
static uint8_t *id_save(const idat *d, size_t head, size_t *on) {   /* head: free bytes left in front */
  size_t o = 16 + 12 * d->ns + 8 * d->nu + d->sn, at[64]; for (int i = 0; i < d->ns; i++) { o = (o + 15) & ~(size_t)15; at[i] = o; o += d->s[i].len; }
  if (o > 0x7fffffff) return 0; uint8_t *r = calloc(1, head + o + 1), *b = r + head; if (!r) return 0; wr32(b, DAT_); wr32(b + 4, d->kind); wr32(b + 8, o); b[12] = d->ns; b[13] = 0; b[14] = d->nu; b[15] = d->nu >> 8;
  int ix[64]; for (int i = 0; i < d->ns; i++) { int k = i; while (k && d->s[ix[k - 1]].tag > d->s[i].tag) { ix[k] = ix[k - 1]; k--; } ix[k] = i; }
  for (int i = 0; i < d->ns; i++) { uint8_t *e = b + 16 + 12 * i; wr32(e, d->s[ix[i]].tag); wr32(e + 4, at[ix[i]]); wr32(e + 8, d->s[ix[i]].len); }
  memcpy(b + 16 + 12 * d->ns, d->un ? d->un : (const uint8_t *)"", 8 * d->nu); if (d->sn) memcpy(b + 16 + 12 * d->ns + 8 * d->nu, d->str, d->sn); for (int i = 0; i < d->ns; i++) if (d->s[i].len) memcpy(b + at[i], d->s[i].b, d->s[i].len);
  *on = head + o; return r;
}

/* ---- configs: a tree of named values ---- */
typedef struct cfn { char *k, *s; uint8_t t, low, unk, v[12]; struct cfn *c, *next; } cfn;   /* low & 1: a list. v: the value, or a text's two checksums */
enum { C_STR = 10, C_OBJ = 13, C_BOOL = 15, C_NULL = 19 };
static int cf_size(int t) { static const int8_t Z[20] = { 1, 2, 4, -1, 1, 2, 4, -1, 4, -1, -1, -1, -1, -1, -1, 1, -1, 8, -1, 0 }; return t < 20 ? Z[t] : -1; }
static void cf_free(cfn *c) { while (c) { cfn *n = c->next; cf_free(c->c); free(c->k); free(c->s); free(c); c = n; } }
typedef struct { const uint8_t *b; size_t n, at; const idat *d; int deep; } cfr;
static int cf_obj(cfr *r, cfn *o);
static int cf_val(cfr *r, cfn *x) {
  if (x->t == C_OBJ) return cf_obj(r, x);
  if (x->t == C_STR) { if (r->n - r->at < 16) return -1; size_t l = rd32(r->b + r->at), z = (l + 4) & ~(size_t)3; memcpy(x->v, r->b + r->at + 4, 12); r->at += 16; if (l > r->n || z > r->n - r->at) return -1; x->s = calloc(1, l + 1); memcpy(x->s, r->b + r->at, l); r->at += z; return 0; }
  int z = cf_size(x->t); if (z < 0 || (size_t)z > r->n - r->at) return -1; memcpy(x->v, r->b + r->at, z); r->at += z; return 0;
}
static int cf_obj(cfr *r, cfn *o) {
  if (r->n - r->at < 16 || rd32(r->b + r->at) || rd32(r->b + r->at + 4) != 0x03150044 || ++r->deep > 60) return -1; size_t cnt = rd32(r->b + r->at + 8), len = rd32(r->b + r->at + 12), st = r->at += 16; if (len > r->n - st || cnt > len / 12) return -1;
  const uint8_t *h = r->b + st; r->at += 12 * cnt; if (cnt) r->at = (r->at + 3) & ~(size_t)3; if (r->at > r->n) return -1; cfn **t = &o->c;
  for (size_t i = 0; i < cnt; i++) { uint32_t so = rd32(h + 8 * cnt + 4 * i); if (so < r->d->so || so - r->d->so >= r->d->sn) return -1; const char *nm = (const char *)r->d->str + (so - r->d->so); size_t nl = strnlen(nm, r->d->sn - (so - r->d->so));
    cfn *x = *t = calloc(1, sizeof *x); t = &x->next; x->k = strndup(nm, nl); uint32_t f = le(h + 8 * i + 4, 2); x->low = f & 15; x->unk = h[8 * i + 6]; x->t = h[8 * i + 7]; if (rd32(h + 8 * i) != in32(nm, nl)) return -1;
    if (!(f & 1)) { if (cf_val(r, x)) return -1; continue; }
    if (!(f >> 4)) { if (r->at >= r->n) return -1; r->at++; continue; } cfn **u = &x->c; for (uint32_t q = f >> 4; q; q--) { cfn *y = *u = calloc(1, sizeof *y); u = &y->next; y->t = x->t; if (cf_val(r, y)) return -1; } }
  if (r->at - st > len || len - (r->at - st) > 3) return -1; r->at = st + len; r->deep--; return 0;
}
static void sb4(sb *o, uint32_t v) { uint8_t b[4]; wr32(b, v); sbn(o, (char *)b, 4); }
static void cf_wval(sb *o, sb *names, size_t base_, cfn *x);
static void cf_wobj(sb *o, sb *names, size_t base_, cfn *ob) {
  size_t h = o->n; uint32_t cnt = 0; for (cfn *x = ob->c; x; x = x->next) cnt++; sb4(o, 0); sb4(o, 0x03150044); sb4(o, cnt); sb4(o, 0);
  for (cfn *x = ob->c; x; x = x->next) { uint32_t n = 1; if (x->low & 1) { n = 0; for (cfn *y = x->c; y; y = y->next) n++; } sb4(o, in32(x->k, strlen(x->k))); sb4(o, (n << 4 | x->low) | (uint32_t)x->unk << 16 | (uint32_t)x->t << 24); }
  for (cfn *x = ob->c; x; x = x->next) { sb4(o, base_ + names->n); sbn(names, x->k, strlen(x->k) + 1); }
  if (cnt) while (o->n & 3) sbn(o, "", 1);
  for (cfn *x = ob->c; x; x = x->next) if (!(x->low & 1)) cf_wval(o, names, base_, x); else if (!x->c) sbn(o, "", 1); else for (cfn *y = x->c; y; y = y->next) cf_wval(o, names, base_, y);
  while (o->n & 3) sbn(o, "", 1); wr32((uint8_t *)o->s + h + 12, o->n - h - 16);
}
static void cf_wval(sb *o, sb *names, size_t base_, cfn *x) {
  if (x->t == C_OBJ) { cf_wobj(o, names, base_, x); return; }
  if (x->t == C_STR) { size_t l = strlen(x->s); sb4(o, l); sbn(o, (char *)x->v, 12); sbn(o, x->s, l); sbn(o, "\0\0\0", ((l + 4) & ~(size_t)3) - l); return; }
  sbn(o, (char *)x->v, cf_size(x->t));
}
static cfn *cf_get(cfn *o, const char *k) { for (cfn *x = o ? o->c : 0; x; x = x->next) if (x->k && !strcmp(x->k, k)) return x; return 0; }
static cfn *cf_add(cfn *o, const char *k, int t) { cfn *x = calloc(1, sizeof *x), **e = &o->c; while (*e) e = &(*e)->next; *e = x; if (k) x->k = strdup(k); x->t = t; return x; }
static void cf_text(cfn *o, const char *k, const char *s) { cfn *x = cf_add(o, k, C_STR); x->s = strdup(s); wr32(x->v, in32(s, strlen(s))); wr64(x->v + 4, in64(s)); }
static void cf_bool(cfn *o, const char *k, int v) { cf_add(o, k, C_BOOL)->v[0] = v; }

typedef struct { cfn ty, bu; char **rf; uint8_t (*rk)[12]; int nr, has; uint32_t kind; } cfg;
static void cg_free(cfg *c) { cf_free(c->ty.c); cf_free(c->bu.c); for (int i = 0; i < c->nr; i++) free(c->rf[i]); free(c->rf); free(c->rk); memset(c, 0, sizeof *c); }
static void cg_ref(cfg *c, const char *path) {
  c->rf = realloc(c->rf, (c->nr + 1) * sizeof *c->rf); c->rk = realloc(c->rk, (c->nr + 1) * sizeof *c->rk); char *s = c->rf[c->nr] = strdup(path); for (char *q = s; *q; q++) if (*q == '/') *q = '\\';
  char x[40]; const char *e = strrchr(s, '.'); snprintf(x, sizeof x, "%s", e ? e : ""); lower(x); wr64(c->rk[c->nr], in64(s)); wr32(c->rk[c->nr] + 8, in32(x, strlen(x))); c->nr++;
}
static uint8_t *cg_save(cfg *c, size_t *n) {
  idat d; memset(&d, 0, sizeof d); d.kind = CFG_; d.ns = 2 + c->has; sb nm = { 0 }, a = { 0 }, b = { 0 }, r = { 0 }; size_t base_ = 16 + 12 * d.ns; sbn(&nm, "Config Built File", 18);
  cf_wobj(&a, &nm, base_, &c->ty); cf_wobj(&b, &nm, base_, &c->bu); for (int i = 0; i < c->nr; i++) { sbn(&r, (char *)c->rk[i], 8); sb4(&r, base_ + nm.n); sbn(&r, (char *)c->rk[i] + 8, 4); sbn(&nm, c->rf[i], strlen(c->rf[i]) + 1); }
  d.s[0] = (isec){ T_CTY, a.n, (uint8_t *)a.s }; d.s[1] = (isec){ T_CBU, b.n, (uint8_t *)b.s }; d.s[2] = (isec){ T_CRF, r.n, (uint8_t *)r.s }; d.str = (uint8_t *)nm.s; d.sn = nm.n; uint8_t *o = id_save(&d, 0, n); free(nm.s); free(a.s); free(b.s); free(r.s); return o;
}
static int cg_open(cfg *c, uint8_t *b, size_t n) {   /* only taken when writing it again gives the same sizes, so nothing in it was misread */
  idat d; memset(c, 0, sizeof *c); if (id_open(&d, b, n) || d.kind != CFG_ || d.nu) return -1; isec *t = id_sec(&d, T_CTY), *u = id_sec(&d, T_CBU), *r = id_sec(&d, T_CRF); if (!t || !u || d.ns != 2 + !!r) return -1; c->has = !!r;
  cfr x = { t->b, t->len, 0, &d, 0 }, y = { u->b, u->len, 0, &d, 0 }; int bad = cf_obj(&x, &c->ty) || cf_obj(&y, &c->bu);
  for (uint32_t i = 0; r && !bad && i + 16 <= r->len; i += 16) { uint32_t o = rd32(r->b + i + 8); if (o < d.so || o - d.so >= d.sn) { bad = 1; break; } const char *s = (const char *)d.str + (o - d.so); char *q = strndup(s, d.sn - (o - d.so)); cg_ref(c, q); snprintf(c->rf[c->nr - 1], strlen(q) + 1, "%s", q); memcpy(c->rk[c->nr - 1], r->b + i, 8); memcpy(c->rk[c->nr - 1] + 8, r->b + i + 12, 4); free(q); }
  if (!bad) { size_t z; uint8_t *w = cg_save(c, &z); idat e; isec *p, *q; bad = !w || id_open(&e, w, z) || !(p = id_sec(&e, T_CTY)) || !(q = id_sec(&e, T_CBU)) || p->len != t->len || q->len != u->len; free(w); } if (bad) cg_free(c); return bad ? -1 : 0;
}

/* ---- the game's index ---- */
typedef struct { uint64_t id; uint8_t span, *hd, *tm; int arc, hn, ord; uint32_t off, size; } iput;
typedef struct { bld *b; int up, nv, cap, narc, fd, sep; uint32_t na, nsp, nar, like; char toc[P], why[200], adir[P], pre[44]; uint8_t *f; size_t fn; idat d; uint8_t *ids, *siz, *spn, *ar, *hdr; uint32_t hz; char **file; int rc; iput *v; uint64_t at; } ins;
static int ins_find(const ins *x, int span, uint64_t id) { if ((uint32_t)span >= x->nsp) return -1; uint32_t a = rd32(x->spn + 8 * span), b = a + rd32(x->spn + 8 * span + 4); while (a < b) { uint32_t m = (a + b) / 2; uint64_t v = rd64(x->ids + 8ull * m); if (v == id) return m; if (v < id) a = m + 1; else b = m; } return -1; }
static int ins_toc(gmap *m) { for (int i = m->hb[hashs("toc") % HN]; i >= 0; i = m->e[i].nb) if (!strcmp(base(m->e[i].low), "toc") && (rd32(m->e[i].sig) == INS_TOC || rd32(m->e[i].sig) == 0x77AF12AFu)) return i; return -1; }
static int lz4_out(const uint8_t *s, size_t n, uint8_t *o, size_t z) {
  size_t i = 0, k = 0; while (i < n) { uint8_t t = s[i++]; size_t l = t >> 4; if (l == 15) { uint8_t c; do { if (i >= n) return -1; l += c = s[i++]; } while (c == 255); } if (l > n - i || l > z - k) return -1; memcpy(o + k, s + i, l); i += l; k += l; if (i >= n) break;
    if (n - i < 2) return -1; size_t d = s[i] | s[i + 1] << 8; i += 2; if (!d || d > k) return -1; l = t & 15; if (l == 15) { uint8_t c; do { if (i >= n) return -1; l += c = s[i++]; } while (c == 255); } l += 4; if (l > z - k) return -1; while (l--) { o[k] = o[k - d]; k++; } } return k == z ? 0 : -1;
}
/* bytes of one of the game's own files, straight from its archive */
static int ins_read(ins *x, int i, uint32_t from, uint32_t n, uint8_t *out) {
  const uint8_t *e = x->siz + 16ull * i; uint32_t sz = rd32(e), a = rd32(e + 4); uint64_t off = (uint64_t)rd32(e + 8) + from, end = off + n; if ((uint64_t)from + n > sz || a >= x->nar || !x->file[a]) return -1; char p[P]; if (!bl_tree(x->b) || snprintf(p, sizeof p, "%s/%s", x->b->tree, x->file[a]) >= (int)sizeof p) return -1; int f = open(p, O_RDONLY); if (f < 0) return -1; uint8_t h[32]; int rc = -1;
  if (!rdat(f, h, 32, 0) && !memcmp(h, "DSAR", 4)) { uint32_t he = rd32(h + 12); uint8_t *t = he > 32 && he < (64u << 20) ? malloc(he) : 0; if (t && !rdat(f, t, he, 0)) { uint64_t got = 0; rc = 0; for (uint32_t o = 32; o + 32 <= he && !rc; o += 32) { uint64_t ro = rd32(t + o); uint32_t co = rd32(t + o + 8), rz = rd32(t + o + 16), cz = rd32(t + o + 20); if (ro + rz <= off || ro >= end) continue; if (t[o + 24] != 3 || rz > (16u << 20) || cz > (32u << 20)) { rc = -2; break; } uint8_t *c = malloc(cz + 1), *r = malloc(rz + 1); if (!c || !r || rdat(f, c, cz, co) || lz4_out(c, cz, r, rz)) rc = -1; else { uint64_t s = ro > off ? ro : off, q = ro + rz < end ? ro + rz : end; memcpy(out + (s - off), r + (s - ro), q - s); got += q - s; } free(c); free(r); } if (!rc && got != n) rc = -1; } free(t); }
  else rc = rdat(f, out, n, off); close(f); return rc;
}
static void ins_kept(const char *id, char *o) { snprintf(o, P, HOME "/index/%s.toc", id); }   /* a copy from when the game was last open */
static int ins_bad(ins *x, const char *w) { snprintf(x->why, sizeof x->why, "%s", w); return x->up = -1; }
static int ins_open(ins *x, bld *b) {                /* 1: every number in the index agrees with the game's files */
  if (x->up) return x->up; x->b = b; x->fd = -1; gmap *m = b->m; int t = ins_toc(m); if (t < 0) return ins_bad(x, "This game has no index that these mods could go in"); if (rd32(m->e[t].sig) != INS_TOC) return ins_bad(x, "This game's index is an older kind that MADHOUSE can't change yet");
  char o[P], w[200]; snprintf(x->toc, P, "%s", m->e[t].path); if (!bl_orig(b, x->toc, o)) { ins_kept(b->g->id, o); if (!isfile(o)) return ins_bad(x, "MADHOUSE couldn't open this game's files. Start the game once, then turn the mod off and on"); }
  if (!(x->f = (uint8_t *)slurp(o, 512u << 20, &x->fn))) { snprintf(w, sizeof w, "Not enough memory for this game's index (%.0f MB). Restart the PS5, then turn the mod off and on", m->e[t].size / 1048576.); return ins_bad(x, w); }
  if (x->fn < 24 || x->fn != (size_t)m->e[t].size) { snprintf(w, sizeof w, "Only %zu of %.0f bytes of this game's index could be read", x->fn, (double)m->e[t].size); return ins_bad(x, w); }
  if (rd32(x->f) != INS_TOC || id_open(&x->d, x->f + 8, x->fn - 8)) { snprintf(w, sizeof w, "This game's index is built in a way MADHOUSE doesn't know (%08x %08x %08x %08x %08x %08x)", rd32(x->f), rd32(x->f + 4), rd32(x->f + 8), rd32(x->f + 12), rd32(x->f + 16), rd32(x->f + 20)); return ins_bad(x, w); }
  isec *i = id_sec(&x->d, T_IDS), *z = id_sec(&x->d, T_SIZ), *s = id_sec(&x->d, T_SPN), *a = id_sec(&x->d, T_ARC), *h = id_sec(&x->d, T_HDR); static const char NO_[] = "The PS5 version's index is laid out differently from the PC one, so MADHOUSE leaves it alone";
  if (!i || !z || !s || !a || !h || i->len % 8 || z->len % 16 || s->len % 8 || a->len % 66 || i->len / 8 != z->len / 16 || !a->len || !i->len || s->len / 8 > 256) return ins_bad(x, NO_);
  x->ids = i->b; x->siz = z->b; x->spn = s->b; x->ar = a->b; x->hdr = h->b; x->hz = h->len; x->na = i->len / 8; x->nsp = s->len / 8; x->nar = a->len / 66; x->file = calloc(x->nar, sizeof *x->file); off_t *cap = calloc(x->nar, sizeof *cap); uint32_t *use = calloc(x->nar, 4), sum = 0, have = 0; int bad = 0; char dir[P]; snprintf(dir, sizeof dir, "%.*s", (int)(base(x->toc) - x->toc), x->toc);
  for (uint32_t k = 0; k < x->nar && !bad; k++) { const char *n = (char *)x->ar + 66 * k; if (!*n || !memchr(n, 0, 40)) { bad = 1; break; } char l[P]; for (const char *q = n; *q; q++) if ((uint8_t)*q < 33 || (uint8_t)*q > 126) bad = 1; snprintf(l, sizeof l, "%s%s", dir, n); slashes(l); lower(l); int e = map_exact(m, l); if (e < 0) continue; have++; x->file[k] = strdup(m->e[e].path); cap[k] = memcmp(m->e[e].sig, "DSAR", 4) ? m->e[e].size : 0; if (strchr(n, '\\')) x->sep = '\\'; }
  if (have * 2 < x->nar) bad = 1; for (uint32_t k = 0; k < x->nsp && !bad; k++) { uint32_t f0 = rd32(x->spn + 8 * k), c = rd32(x->spn + 8 * k + 4); if (c && f0 != sum) bad = 1; if (c > x->na - sum) { bad = 1; break; } for (uint32_t q = 1; q < c; q++) if (rd64(x->ids + 8ull * (sum + q)) <= rd64(x->ids + 8ull * (sum + q - 1))) { bad = 1; break; } if (!k) for (uint32_t q = 0; q < c; q++) { uint32_t w = rd32(x->siz + 16ull * q + 4); if (w < x->nar) use[w]++; } sum += c; }
  if (sum != x->na) bad = 1; for (uint32_t k = 0; k < x->na && !bad; k++) { const uint8_t *e = x->siz + 16ull * k; uint32_t w = rd32(e + 4), ho = rd32(e + 12); if (w >= x->nar || (ho != ~0u && ho >= x->hz)) bad = 1; else if (cap[w] && (uint64_t)rd32(e + 8) + rd32(e) > (uint64_t)cap[w]) bad = 1; }
  for (uint32_t k = 0; k < x->nar; k++) { if (x->file[k] && (!x->file[x->like] || use[k] > use[x->like])) x->like = k; if (strstr((char *)x->ar + 66 * k, "sargasso")) x->rc = 1; } free(cap); free(use); if (bad) return ins_bad(x, NO_);
  const char *n = (char *)x->ar + 66 * x->like, *e = strrchr(n, '\\'), *e2 = strrchr(n, '/'); if (!e || (e2 && e2 > e)) e = e2; if (e) snprintf(x->pre, sizeof x->pre, "%.*s", (int)(e + 1 - n), n); if (strlen(x->pre) > 28) return ins_bad(x, NO_); snprintf(x->adir, P, "%.*s", (int)(base(x->file[x->like]) - x->file[x->like]), x->file[x->like]); return x->up = 1;
}
static int ins_head(const ins *x, uint32_t o) { if (x->rc) return o + 36 <= x->hz ? 36 : -1; if (x->hz < 8 || o > x->hz - 8) return -1; int n = 8 + x->hdr[o + 5] * 8 + le(x->hdr + o + 6, 2); return o + (uint32_t)n <= x->hz ? n : -1; }
static int ins_out(ins *x, const uint8_t *b, uint32_t n, iput *p) {   /* into our own archive */
  if (x->fd < 0 || x->at + n > 0x70000000u) { char f[P]; if (x->fd >= 0) close(x->fd); int nw = x->narc; for (;; nw++) { snprintf(f, sizeof f, "%smhmods%d", x->adir, nw); lower(f); if (map_exact(x->b->m, f) < 0) break; } if (nw != x->narc) return -1; snprintf(f, sizeof f, "%.500s/%.400smhmods%d", x->b->build, x->adir, x->narc); if (mkparent(f) || (x->fd = open(f, O_RDWR | O_CREAT | O_TRUNC, 0777)) < 0) return -1; x->narc++; x->at = 0; }
  p->arc = x->narc - 1; p->off = x->at; p->size = n; for (uint32_t k = 0; k < n;) { ssize_t w = pwrite(x->fd, b + k, n - k, x->at + k); if (w <= 0) return -1; k += w; } x->at = (x->at + n + 4095) & ~4095ull; return ftruncate(x->fd, x->at);   /* whole blocks, like the game's own archives: its loader stops the game when a read goes past the end */
}
static uint8_t *cpy(const uint8_t *b, int n) { uint8_t *r = malloc(n + 1); if (r) memcpy(r, b, n); return r; }
/* The console reads as many bytes of a file as the parts listed in its head say, and gives them just that much memory. The
 * PC version doesn't mind when a mod leaves the old numbers there; on the console the game would crash. So a file that isn't
 * the same size gets a head that fits it: always the console's own, with new sizes. 0: it can't be made to fit (why) */
static uint32_t hd_sum(const uint8_t *h) { uint32_t s = 0; for (int k = 0; k < h[5]; k++) s += rd32(h + 8 + 8 * k) & 0x3fffffff; return s; }
static uint8_t *ins_fit(ins *x, int i, const uint8_t *b, size_t n, const uint8_t *hd, int hn, int *on, char *why, size_t wn) {
  uint32_t ho = i >= 0 ? rd32(x->siz + 16ull * i + 12) : ~0u; int oh = ho != ~0u ? ins_head(x, ho) : 0; if (n > 0x3fffffff) { snprintf(why, wn, "This file is too big for the game"); return 0; }
  if (oh < 8) {                                        /* new to the game: the mod's own head, or a plain one for settings */
    if (hd) { if (hn < 8 || hn < 8 + 8 * hd[5] || hd_sum(hd) != n) { snprintf(why, wn, "The mod says this file has another size than it has. The game would crash"); return 0; } *on = hn; return cpy(hd, hn); }
    if (n < 16 || rd32(b) != DAT_ || rd32(b + 4) != CFG_) { snprintf(why, wn, "New to the PS5 version, and the mod doesn't say how to load it"); return 0; }
    uint8_t *q = calloc(1, 17); if (q) { wr32(q, CFG_); q[5] = 1; wr32(q + 8, n); *on = 16; } return q; }
  const uint8_t *h = x->hdr + ho; uint32_t was = rd32(x->siz + 16ull * i); uint8_t *q = cpy(h, oh); *on = oh; if (!q) return 0; if (h[5] == 1) { wr32(q + 8, (rd32(h + 8) & 0xC0000000u) | (uint32_t)n); return q; }
  if (n == was && !(hd && hd[5] == h[5] && memcmp(hd + 8, h + 8, 8 * h[5]))) return q;
  if (n != was && le(h + 6, 2)) { snprintf(why, wn, "A PC texture of another size than the PS5 version's own (%zu, not %u bytes). The game would crash", n, was); free(q); return 0; }   /* its head also says how the picture is laid out */
  if (hd && hn >= 8 + 8 * hd[5] && hd[5] == h[5] && hd_sum(hd) == n && hd_sum(h) == was) { for (int k = 0; k < h[5]; k++) wr32(q + 8 + 8 * k, (rd32(h + 8 + 8 * k) & 0xC0000000u) | (rd32(hd + 8 + 8 * k) & 0x3fffffff)); return q; }
  uint8_t o[16]; uint32_t a = rd32(h + 8) & 0x3fffffff; if (h[5] == 2 && hd_sum(h) == was && a >= 16 && n >= 16 && rd32(b) == DAT_ && rd32(b + 8) <= n && !ins_read(x, i, 0, 16, o) && rd32(o) == DAT_ && rd32(o + 8) == a) { wr32(q + 8, (rd32(h + 8) & 0xC0000000u) | rd32(b + 8)); wr32(q + 16, (rd32(h + 16) & 0xC0000000u) | (uint32_t)(n - rd32(b + 8))); return q; }
  snprintf(why, wn, "Another size than the PS5 version's own (%zu, not %u bytes, in %d parts). The game would crash", n, was, h[5]); free(q); return 0;
}
/* put one file in. 1: in, 0: left out (why), -1: failed. hd, tm: what the index keeps about it, when the mod brings it */
static int ins_put(ins *x, int span, uint64_t id, const uint8_t *b, size_t n, const uint8_t *hd, int hn, const uint8_t *tm, char *why, size_t wn) {
  if ((uint32_t)span >= x->nsp) { snprintf(why, wn, "The PS5 version has no place for this file"); return 0; } int i = ins_find(x, span, id); uint8_t h[8];
  if (i >= 0 && n >= 8 && rd32(x->siz + 16ull * i) >= 8 && !ins_read(x, i, 0, 8, h)) { int m1 = rd32(b) == DAT_, m2 = rd32(h) == DAT_; if (m1 != m2 || (m1 && rd32(b + 4) != rd32(h + 4))) { snprintf(why, wn, "PS5 stores this file in a different format"); return 0; } }
  if (hd && i >= 0) { uint32_t o = rd32(x->siz + 16ull * i + 12); if (o != ~0u && o <= x->hz - 4 && hn >= 4 && rd32(hd) != rd32(x->hdr + o)) { snprintf(why, wn, "PS5 keeps this kind of file differently in its index"); return 0; } }
  if (tm && !(id_sec(&x->d, T_TID) && id_sec(&x->d, T_TMT) && id_sec(&x->d, T_TCN))) { snprintf(why, wn, "The PS5 version keeps its textures differently"); return 0; }
  uint8_t *fh = 0; int bare = i >= 0 && rd32(x->siz + 16ull * i + 12) == ~0u && !hd; if (!x->rc && span % 8 == 0 && !bare) { int k = 0; if (!(fh = ins_fit(x, i, b, n, hd, hn, &k, why, wn))) return 0; hn = k; } else if (hd) fh = cpy(hd, hn); else hn = 0;
  if (x->nv == x->cap) { iput *q = realloc(x->v, (x->cap = x->cap * 2 + 64) * sizeof *q); if (!q) { free(fh); return -1; } x->v = q; } iput p = { .id = id, .span = span, .hn = hn, .ord = x->nv, .hd = fh, .tm = tm ? cpy(tm, 72) : 0 }; if (ins_out(x, b, n, &p)) return -1; x->v[x->nv++] = p; return 1;
}
/* mode 1: first kind of .stage, with a 36 byte head to drop; 2: the same without one; 3: second kind, which may carry its index entry */
static int ins_file(ins *x, const char *f, int span, uint64_t id, int mode, char *why, size_t wn) {
  size_t n; uint8_t *b = (uint8_t *)slurp(f, 1u << 30, &n); if (!b) { snprintf(why, wn, "Too big, or it couldn't be read"); return 0; } int r;
  if (mode == 1) r = n < 36 ? (snprintf(why, wn, "This file is damaged"), 0) : ins_put(x, span, id, b + 36, n - 36, 0, 0, 0, why, wn);
  else if (mode == 3 && n >= 16 && rd32(b) == 0x00475453) { uint64_t fl = rd32(b + 4), h = rd32(b + 8), t = rd32(b + 12), a = (16 + h + 15) & ~15ull, d = (a + t + 15) & ~15ull; if (16 + h > n || a + t > n || h > 65535 || (fl & 2 && t != 72)) { snprintf(why, wn, "This file is damaged"); r = 0; } else r = ins_put(x, span, id, b + (d < n ? d : n), d < n ? n - d : 0, fl & 1 ? b + 16 : 0, h, fl & 2 ? b + a : 0, why, wn); }
  else r = ins_put(x, span, id, b, n, 0, 0, 0, why, wn); free(b); return r;
}
/* a config with its place in the index: the head says how long it is */
static int ins_cfg(ins *x, uint64_t id, cfg *c, const uint8_t *hd, int hn, char *why, size_t wn) { size_t n; uint8_t *b = cg_save(c, &n), *h = cpy(hd, hn); if (!b || !h) { free(b); free(h); return -1; } wr32(h + 8, n); int r = ins_put(x, 0, id, b, n, h, hn, 0, why, wn); free(b); free(h); return r; }
static uint8_t *ins_now(ins *x, uint64_t id, size_t *n, uint8_t **hd, int *hn) {   /* a file as it is with the mods so far */
  int i = ins_find(x, 0, id); uint32_t ho = i >= 0 ? rd32(x->siz + 16ull * i + 12) : ~0u; *hd = 0; if (ho != ~0u && (*hn = ins_head(x, ho)) > 0) *hd = x->hdr + ho; iput *p = 0; for (int k = 0; k < x->nv; k++) if (!x->v[k].span && x->v[k].id == id) { p = &x->v[k]; if (p->hd) { *hd = p->hd; *hn = p->hn; } }
  if (p) { uint8_t *b = p->arc == x->narc - 1 ? malloc(p->size + 1) : 0; if (b && rdat(x->fd, b, p->size, p->off)) { free(b); b = 0; } *n = p->size; return b; } if (i < 0) return 0; *n = rd32(x->siz + 16ull * i); uint8_t *b = *n < (256u << 20) ? malloc(*n + 1) : 0; if (b && ins_read(x, i, 0, *n, b)) { free(b); b = 0; } return b;
}
static cfn *cf_icon(cfn *o, const char *p) { cfn *i = cf_add(o, "Icon", C_OBJ); cf_text(i, "AssetPath", p); cf_bool(i, "Autoload", 0); return i; }
/* .suit: a new suit. Its files, and a new line in the game's list of suits */
typedef struct { const uint8_t *b; size_t n, at, st; int bad; } rdr;
static void rd_al(rdr *r) { while ((r->at - r->st) & 15) r->at++; if (r->at > r->n) r->bad = 1; }
static const uint8_t *rd_get(rdr *r, size_t n) { static const uint8_t z[256]; if (r->bad || n > r->n - r->at) { r->bad = 1; return z; } const uint8_t *p = r->b + r->at; r->at += n; return p; }
static void rd_str(rdr *r, char o[256]) { int l = *rd_get(r, 1); memcpy(o, rd_get(r, l), l); o[l] = 0; }
static int suit_kind(const char *f, uint8_t h[16]) { uint8_t a[16]; struct stat s; int d = open(f, O_RDONLY), r = 0; if (d < 0) return 0; if (!fstat(d, &s) && s.st_size > 64 && !rdat(d, a, 16, 0) && !rdat(d, h, 16, s.st_size - 16)) { for (int i = 0; i < 16; i++) h[i] ^= a[i]; r = rd32(h) == 0x54495553 ? 1 : rd32(h) == 0x4C595453 ? 2 : 0; if (rd32(h + 4) > s.st_size - 16) r = 0; } close(d); return r; }
static int ins_suit(ins *x, const char *f, char *why, size_t wn) {
  uint8_t h[16]; size_t n; if (suit_kind(f, h) != 1 || h[8] != 1) { snprintf(why, wn, "A kind of suit file MADHOUSE doesn't know"); return 0; } uint8_t *b = (uint8_t *)slurp(f, 1u << 30, &n), *cb = 0; if (!b) { snprintf(why, wn, "Too big, or it couldn't be read"); return 0; }
  char id[256], t[256], name[256], icon[256], p[5][600], sn[300], vg[300]; rdr r = { b, n - 16, n - 16 - rd32(h + 4), n - 16 - rd32(h + 4), 0 }; int rc = 0, hn = 0; cfg c = { 0 }, g = { 0 }; uint8_t *hd; rd_str(&r, id); rd_str(&r, t); rd_str(&r, t); rd_str(&r, name); rd_str(&r, icon); rd_al(&r); int ns = *rd_get(&r, 1); uint64_t na = 0; uint8_t sp[256]; uint32_t sz[256]; for (int i = 0; i < ns; i++) { sp[i] = *rd_get(&r, 1); sz[i] = rd32(rd_get(&r, 4)); na += sz[i]; } rd_al(&r);
  if (r.bad || na > (n - r.at) / 18 || !*id) { snprintf(why, wn, "This suit file is damaged"); goto out; } const uint8_t *e = b + r.at; r.at += 16 * na; const uint8_t *k = b + r.at; r.at += 2 * na; rd_al(&r); const uint8_t *hs = b + r.at; size_t hz = 0, tz = 0; for (uint64_t i = 0; i < na; i++) { hz += k[2 * i]; tz += k[2 * i + 1]; if (k[2 * i + 1] && k[2 * i + 1] != 72) r.bad = 1; if ((uint64_t)rd32(e + 16 * i + 8) + rd32(e + 16 * i + 12) > n) r.bad = 1; } if (r.bad || hz + tz > n - r.at) { snprintf(why, wn, "This suit file is damaged"); goto out; }
  size_t cn; cb = ins_now(x, SUITS, &cn, &hd, &hn); if (!cb || !hd || hn < 16 || cg_open(&c, cb, cn)) { snprintf(why, wn, "Couldn't read this game's list of suits"); goto out; } cfn *l = cf_get(cf_get(&c.bu, "SuitList"), "Suits"); if (!l || !(l->low & 1) || (l->c && l->t != C_OBJ) || !c.has) { snprintf(why, wn, "This game's list of suits is built differently"); goto out; } hd = cpy(hd, hn);
  const uint8_t *ts = hs + hz; uint64_t q = 0; for (int s = 0; s < ns; s++) for (uint32_t i = 0; i < sz[s]; i++, q++) { int kh = k[2 * q], kt = k[2 * q + 1]; rc = ins_put(x, sp[s], rd64(e + 16 * q), b + rd32(e + 16 * q + 8), rd32(e + 16 * q + 12), kh ? hs : 0, kh, kt ? ts : 0, why, wn); hs += kh; ts += kt; if (rc <= 0) { free(hd); goto out; } }
  static const char *N_[5] = { "inv_reward_loadout_%s", "itemloadout_%s", "", "inv_%s_variant_group", "itemloadout_%s_variant_group" }; for (int i = 0; i < 5; i++) { if (i == 2) { snprintf(p[2], 600, "%s", icon); continue; } char w[400]; snprintf(w, sizeof w, N_[i], id); snprintf(p[i], 600, "suits/%.150s/configs/%s.config", id, w); } snprintf(sn, sizeof sn, "SUIT_%s", id); snprintf(vg, sizeof vg, "suit_%s_var_group", id);
  int cnt = 0, dup = 0; for (cfn *s = l->c; s; s = s->next) { cfn *m = cf_get(s, "Name"); cnt++; dup |= m && m->s && !strcmp(m->s, sn); } rc = 1;
  if (!dup) { if (cnt >= 4095) { snprintf(why, wn, "The game's list of suits is full"); rc = 0; free(hd); goto out; } l->t = C_OBJ; cfn *s = cf_add(l, 0, C_OBJ); cf_text(s, "DisplayName", name); cf_bool(s, "EnableUnlockedHUDMessage", 0); cf_bool(s, "Hidden", 1); cf_icon(s, icon); cf_text(s, "Item", p[0]); cf_text(s, "Name", sn); cf_bool(s, "WhenValidAutoGive", 1); for (int i = 0; i < 5; i++) cg_ref(&c, p[i]); rc = ins_cfg(x, SUITS, &c, hd, hn, why, wn); } free(hd);
  if (rc > 0) { g.has = 1; cf_text(&g.ty, "Type", "ItemLoadoutConfig"); cfn *lo = cf_add(&g.bu, "Loadout", C_OBJ), *li = cf_add(lo, "ItemLoadoutLists", C_OBJ); li->low = 1; cf_add(cf_add(li, 0, C_OBJ), "Items", C_NULL)->low = 1; cf_text(lo, "Name", vg); uint8_t nh[16] = { 0 }; wr32(nh, CFG_); nh[5] = 1; rc = ins_cfg(x, in64(p[4]), &g, nh, 16, why, wn); }
out: cg_free(&c); cg_free(&g); free(cb); free(b); return rc;
}
static int cmp_put(const void *a, const void *b) { const iput *x = a, *y = b; return x->span != y->span ? x->span - y->span : x->id != y->id ? (x->id < y->id ? -1 : 1) : x->ord - y->ord; }
static int cmp_tex(const void *a, const void *b) { const iput *x = *(iput *const *)a, *y = *(iput *const *)b; return x->id != y->id ? (x->id < y->id ? -1 : 1) : x->ord - y->ord; }
/* the new index: the old one with our archive, our files in their sorted places, and what is kept about them */
static int ins_save(ins *x) {
  if (x->up < 1 || !x->nv) return 0; if (x->fd >= 0 && close(x->fd)) return -1; x->fd = -1; iput **tx = malloc(x->nv * sizeof *tx); int nt = 0; if (!tx) return -1;
  qsort(x->v, x->nv, sizeof *x->v, cmp_put); size_t na = x->na + x->nv, extra = 0; for (int i = 0; i < x->nv; i++) { extra += x->v[i].hn; if (i && x->v[i].span == x->v[i - 1].span && x->v[i].id == x->v[i - 1].id) { iput *a = &x->v[i - 1], *b = &x->v[i]; if (!b->hd) { b->hd = a->hd; b->hn = a->hn; a->hd = 0; } if (!b->tm) { b->tm = a->tm; a->tm = 0; } } }
  uint8_t *ids = malloc(na * 8), *siz = malloc(na * 16), *spn = malloc(8 * x->nsp), *hd = malloc(x->hz + extra + 1), *ar = calloc(x->nar + x->narc, 66), *seen = calloc(1, x->hz + 1), *ti = 0, *tm = 0, cn[4]; int rc = -1; uint32_t n = 0, hz = x->hz; int j = 0; if (!ids || !siz || !spn || !hd || !ar || !seen) goto out;
  memcpy(hd, x->hdr, hz); memcpy(ar, x->ar, 66 * x->nar); for (int i = 0; i < x->narc; i++) { uint8_t *e = ar + 66 * (x->nar + i); memcpy(e, x->ar + 66 * x->like, 66); memset(e, 0, 40); e[64] = e[65] = 0;   /* the console opens an archive at the start only when its install part and its language are 0 */ snprintf((char *)e, 40, "%smhmods%d", x->pre, i); }
  for (uint32_t i = 0; i < x->na; i++) { uint32_t o = rd32(x->siz + 16ull * i + 12); if (o < x->hz && seen[o] < 2) seen[o]++; }
  for (uint32_t s = 0; s < x->nsp; s++) { uint32_t a = rd32(x->spn + 8 * s), e = a + rd32(x->spn + 8 * s + 4), n0 = n;
    for (;;) { while (j + 1 < x->nv && x->v[j].span == s && x->v[j + 1].span == s && x->v[j + 1].id == x->v[j].id) j++; iput *p = j < x->nv && x->v[j].span == s ? &x->v[j] : 0; if (a >= e && !p) break; uint64_t v = a < e ? rd64(x->ids + 8ull * a) : 0;
      if (p && (a >= e || p->id <= v)) { int same = a < e && p->id == v; uint32_t ho = same ? rd32(x->siz + 16ull * a + 12) : ~0u; if (p->hd) { if (ho != ~0u && seen[ho] < 2 && ins_head(x, ho) == p->hn) memcpy(hd + ho, p->hd, p->hn); else { memcpy(hd + hz, p->hd, p->hn); ho = hz; hz += p->hn; } } wr64(ids + 8ull * n, p->id); wr32(siz + 16ull * n, p->size); wr32(siz + 16ull * n + 4, x->nar + p->arc); wr32(siz + 16ull * n + 8, p->off); wr32(siz + 16ull * n + 12, ho); if (p->tm) tx[nt++] = p; a += same; j++; }
      else { memcpy(ids + 8ull * n, x->ids + 8ull * a, 8); memcpy(siz + 16ull * n, x->siz + 16ull * a, 16); a++; } n++; }
    wr32(spn + 8 * s, n0); wr32(spn + 8 * s + 4, n - n0); }
  isec *q; q = id_sec(&x->d, T_IDS); q->b = ids; q->len = 8 * n; q = id_sec(&x->d, T_SIZ); q->b = siz; q->len = 16 * n; id_sec(&x->d, T_SPN)->b = spn; q = id_sec(&x->d, T_HDR); q->b = hd; q->len = hz; q = id_sec(&x->d, T_ARC); q->b = ar; q->len = 66 * (x->nar + x->narc);
  if (nt) { isec *a = id_sec(&x->d, T_TID), *b = id_sec(&x->d, T_TMT), *c = id_sec(&x->d, T_TCN); uint32_t o = a->len / 8, i = 0, w = 0; if (b->len != 72ull * o || c->len != 4) goto out; ti = malloc(a->len + 8 * nt); tm = malloc(b->len + 72 * nt); if (!ti || !tm) goto out; qsort(tx, nt, sizeof *tx, cmp_tex);
    for (int k = 0; i < o || k < nt; w++) { while (k + 1 < nt && tx[k + 1]->id == tx[k]->id) k++; uint64_t v = i < o ? rd64(a->b + 8ull * i) : 0; if (k < nt && (i >= o || tx[k]->id <= v)) { i += i < o && tx[k]->id == v; wr64(ti + 8ull * w, tx[k]->id); memcpy(tm + 72ull * w, tx[k]->tm, 72); k++; } else { memcpy(ti + 8ull * w, a->b + 8ull * i, 8); memcpy(tm + 72ull * w, b->b + 72ull * i, 72); i++; } } wr32(cn, w); a->b = ti; a->len = 8 * w; b->b = tm; b->len = 72 * w; c->b = cn; }
  { size_t z; uint8_t *o = id_save(&x->d, 8, &z); char f[P]; if (o) { wr32(o, INS_TOC); wr32(o + 4, z - 8); snprintf(f, sizeof f, "%.500s/%.500s", x->b->build, x->toc); rc = mkparent(f) || spit(f, o, z) ? -1 : 0; free(o); } }
out: free(tx); free(ids); free(siz); free(spn); free(hd); free(ar); free(seen); free(ti); free(tm); return rc;
}
static void ins_end(ins *x) { if (x->fd > 0) close(x->fd); for (int i = 0; i < x->nv; i++) { free(x->v[i].hd); free(x->v[i].tm); } free(x->v); for (uint32_t i = 0; x->file && i < x->nar; i++) free(x->file[i]); free(x->file); free(x->f); memset(x, 0, sizeof *x); }

/* ---- adding a mod: these files are zips under other names ---- */
#define INSEXT ".stage|.suit|.suit_style|.modular|.script|.smpcmod|.mmpcmod"
static int insf_cb(const char *full, const char *rel, off_t size, void *u) { (void)rel; (void)size; if (in(ext(full), INSEXT)) { sbs(u, full); sbs(u, "\n"); } return 0; }
static void xesc(sb *o, const char *s) { for (; *s; s++) if (*s == '&') sbs(o, "&amp;"); else if (*s == '<') sbs(o, "&lt;"); else if (*s == '"') sbs(o, "&quot;"); else sbn(o, s, 1); }
static void ins_choices(const char *dir) {         /* .modular: its choices, written the way other installers write theirs */
  char f[P]; snprintf(f, sizeof f, "%s/info.json", dir); char *t = slurp(f, 4 << 20, 0); J *j = jparse(t ? strncmp(t, "\xEF\xBB\xBF", 3) ? t : t + 3 : 0), *l = jg(j, "layout"); sb rq = { 0 }, o = { 0 }; sbs(&rq, ""); char head[200] = "Choose";
  for (J *e = l ? l->c : 0; e; e = e->next) { J *a = e->c, *b = a ? a->next : 0, *c = b ? b->next : 0; if (!a || !a->s) continue; if (!strcmp(a->s, "header") && b && b->s) snprintf(head, sizeof head, "%s", b->s); if (strcmp(a->s, "module") || !c) continue; int n = 0; for (J *z = c->c; z; z = z->next) n++;
    if (n > 1) { sbs(&o, "<installStep name=\""); xesc(&o, head); sbs(&o, "\"><optionalFileGroups><group type=\"SelectExactlyOne\" name=\""); xesc(&o, b->s && *b->s ? b->s : head); sbs(&o, "\"><plugins>"); }
    for (J *z = c->c; z; z = z->next) { J *nm = z->c ? z->c->next : 0, *pa = nm ? nm->next : 0; char s[P] = ""; if (pa && pa->s) { snprintf(s, sizeof s, "%s", pa->s); slashes(s); } sb *w = n > 1 ? &o : &rq; const char *k = in(ext(s), ".suit|.suit_style") ? "file" : "folder"; if (n > 1) { sbs(w, "<plugin name=\""); xesc(w, nm && nm->s ? nm->s : ""); sbs(w, "\"><files>"); } if (*s) { sbf(w, "<%s source=\"", k); xesc(w, s); sbs(w, "\" destination=\""); xesc(w, s); sbs(w, "\"/>"); } if (n > 1) sbs(w, "</files></plugin>"); }
    if (n > 1) sbs(&o, "</plugins></group></optionalFileGroups></installStep>"); }
  if (l) { sb x = { 0 }; sbf(&x, "<config><requiredInstallFiles>%s</requiredInstallFiles><installSteps>%s</installSteps></config>", rq.s, o.s ? o.s : ""); snprintf(f, sizeof f, "%s/fomod/ModuleConfig.xml", dir); if (!mkparent(f)) spit(f, x.s, x.n); free(x.s); } free(rq.s); free(o.s); jfree(j); free(t);
}
static void ins_unfold(const char *dir) {
  for (int pass = 0; pass < 3; pass++) { sb l = { 0 }; sbs(&l, ""); walk(dir, "", 0, insf_cb, &l); int did = 0;
    for (char *p = l.s, *q; (q = strchr(p, '\n')); p = q + 1) { *q = 0; char t[P + 8], err[200], h[4] = ""; int f = open(p, O_RDONLY); if (f < 0) continue; if (read(f, h, 4) != 4) h[0] = 0; close(f); if (memcmp(h, "PK\3\4", 4) || snprintf(t, sizeof t, "%s.open", p) >= P) continue; mkdirs(t); if (unpack(p, t, err, sizeof err) < 0) { rmtree(t); continue; } unlink(p); if (rename(t, p)) { rmtree(t); continue; } if (!strcasecmp(ext(p), ".modular")) ins_choices(p); did = 1; }
    free(l.s); if (!did) break; }
}
/* ---- planning: which file is what. scr 7: goes in the index; rank says how it is stored ---- */
static void ins_no(item *it, const char *w) { it->st = NO; it->conv = -1; it->why = w; }
static void ins_plan(plan *p, const char *root, gmap *m) {
  if (ins_toc(m) < 0) return; typedef struct { char dir[P], game[32]; int v; J *j; } inf; inf *n = calloc(200, sizeof *n); int nn = 0; if (!n) return;
  for (int i = 0; i < p->n && nn < 200; i++) if (!strcasecmp(base(p->v[i].src), "info.json")) { char f[P]; if (snprintf(f, sizeof f, "%s/%s", root, p->v[i].src) >= (int)sizeof f) continue; char *t = slurp(f, 4 << 20, 0); J *j = jparse(t ? strncmp(t, "\xEF\xBB\xBF", 3) ? t : t + 3 : 0); free(t); if (!j || !*js(j, "game")) { jfree(j); continue; } snprintf(n[nn].dir, P, "%.*s", (int)(base(p->v[i].src) - p->v[i].src), p->v[i].src); snprintf(n[nn].game, 32, "%s", js(j, "game")); n[nn].v = jnum(j, "format_version"); n[nn++].j = j; }
  for (int i = 0; i < p->n; i++) { item *it = &p->v[i]; if (it->st == SKIP) continue; char l[P], f[P]; snprintf(l, sizeof l, "%s", it->src); lower(l); if (snprintf(f, sizeof f, "%s/%s", root, it->src) >= (int)sizeof f) continue; int k = -1; for (int q = 0; q < nn; q++) if (!strncmp(it->src, n[q].dir, strlen(n[q].dir)) && (k < 0 || strlen(n[q].dir) > strlen(n[k].dir))) k = q;
    if (strstr(l, ".smpcmod/") || strstr(l, ".mmpcmod/") || strstr(l, ".suit/")) { ins_no(it, "Made for the older Spider-Man games, which keep their files differently"); continue; }
    if (in(ext(l), ".suit|.suit_style")) { uint8_t h[16]; int s = suit_kind(f, h); if (s != 1) { ins_no(it, s ? "A style for another suit. MADHOUSE can't add these yet" : "A kind of suit file MADHOUSE doesn't know"); continue; } char d[P]; snprintf(d, sizeof d, "toc/suits/%s", base(it->src)); it->dst = strdup(d); it->scr = 7; it->rank = 4; it->conv = -1; it->st = TRY; it->why = "Adds a suit. Its PC textures or models may look wrong"; continue; }
    if (k < 0) continue; const char *r = it->src + strlen(n[k].dir); if (!strcasecmp(r, "info.json")) { it->st = SKIP; it->why = "Not part of the mod"; continue; } if (!strcmp(js(n[k].j, "type"), "script") || !strcmp(js(n[k].j, "type"), "lib")) { if (!strcmp(ext(l), ".dll")) ins_no(it, "Windows machine code that looks for the PC game's own code. The PS5 version doesn't have it"); continue; }
    char *e; long s = strtol(r, &e, 10); if (e == r || *e != '/' || s < 0 || s > 255 || !e[1]) { it->st = SKIP; it->why = "An extra from the author, not used by the game"; continue; } if (!strcmp(n[k].game, "MSMR") || !strcmp(n[k].game, "MM")) { ins_no(it, "Made for the older Spider-Man games, which keep their files differently"); continue; }
    const char *a = e + 1; uint64_t id = strlen(a) == 16 && strspn(a, "0123456789abcdefABCDEF") == 16 ? strtoull(a, 0, 16) : in64(a); int bare = n[k].v == 2 ? 3 : s % 8 ? 2 : 1; J *hl = jg(n[k].j, "headerless"); if (bare == 1) for (J *q = hl ? hl->c : 0; q; q = q->next) { char *z = q->s ? strchr(q->s, '/') : 0; if (z && atoi(q->s) == s && (strlen(z + 1) == 16 && strspn(z + 1, "0123456789abcdefABCDEF") == 16 ? strtoull(z + 1, 0, 16) : in64(z + 1)) == id) bare = 2; }
    char d[64]; snprintf(d, sizeof d, "toc/%ld/%016llX", s, (unsigned long long)id); it->dst = strdup(d); it->scr = 7; it->rank = bare; it->conv = -1; it->st = TRY; uint8_t h[64] = { 0 }; int fd = open(f, O_RDONLY); ssize_t got = fd < 0 ? 0 : pread(fd, h, 64, 0); if (fd >= 0) close(fd); int tex = s % 8 != 0; for (int z = 0; z + 8 <= got; z += 4) if (rd32(h + z) == DAT_ && (rd32(h + z + 4) == 0x3E7886C8 || rd32(h + z + 4) == 0x8F53A199)) tex = 1; if (rd32(h) == 0x00475453 && rd32(h + 4) & 2) tex = 1;
    it->why = tex ? "PC texture, may look scrambled" : "Goes in through the game's index. Made for PC, may not work"; }
  for (int i = 0; i < nn; i++) jfree(n[i].j); free(n);
}

/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Two mods that change the same settings or data file: keep both sets of changes instead of only the last one.
 * orig is the game's own file (may be 0), cur is what is there now, inc is the mod's. Only what the mod really changed
 * goes in. Works on XML, JSON, INI-style lines and plain text; anything else is left to "the last one wins". */
#pragma once
typedef struct { int tag, tl, as, ae, is, ie, os, oe, kid, last, next, nk; } xn;
typedef struct { const char *t; int len; xn *v; int n, cap; } xdoc;
typedef struct { int s, e; char *t; } xed; typedef struct { xed *v; int n, cap, clash, added, partial; } xeds;
static int x_new(xdoc *d) { if (d->n == d->cap) { int c = d->cap * 2 + 256; xn *q = realloc(d->v, c * sizeof *q); if (!q) return -1; d->v = q; d->cap = c; } memset(&d->v[d->n], 0, sizeof(xn)); d->v[d->n].kid = d->v[d->n].last = d->v[d->n].next = -1; return d->n++; }
static int x_name(int c) { return isalnum(c) || c == '_' || c == ':' || c == '.' || c == '-' || c > 127; }
static int x_parse(xdoc *d, const char *t) {      /* node 0 is a holder for the root */
  memset(d, 0, sizeof *d); d->t = t; d->len = strlen(t); int st[128], sp = 0; x_new(d); d->v[0].ie = d->v[0].oe = d->len; st[0] = 0;
  for (const char *p = t; (p = strchr(p, '<'));) { const char *e;
    if (!strncmp(p, "<!--", 4)) { if (!(e = strstr(p + 4, "-->"))) goto bad; p = e + 3; continue; } if (!strncmp(p, "<![CDATA[", 9)) { if (!(e = strstr(p, "]]>"))) goto bad; p = e + 3; continue; } if (p[1] == '?' || p[1] == '!') { if (!(e = strchr(p, '>'))) goto bad; p = e + 1; continue; }
    if (p[1] == '/') { const char *q = p + 2; int l = 0; while (x_name((uint8_t)q[l])) l++; if (!(e = strchr(q, '>')) || !sp) goto bad; xn *x = &d->v[st[sp]]; if (x->tl != l || strncmp(t + x->tag, q, l)) goto bad; x->ie = p - t; x->oe = e + 1 - t; sp--; p = e + 1; continue; }
    const char *q = p + 1; int l = 0; while (x_name((uint8_t)q[l])) l++; if (!l) goto bad; const char *s = q + l; for (char k = 0; *s && (k || *s != '>'); s++) { if (k) { if (*s == k) k = 0; } else if (*s == '"' || *s == '\'') k = *s; else if (*s == '<') goto bad; } if (!*s) goto bad;
    int self = s[-1] == '/', id = x_new(d); if (id < 0) goto bad; xn *x = &d->v[id]; x->tag = q - t; x->tl = l; x->as = q + l - t; x->ae = s - self - t; x->os = p - t; x->is = x->ie = x->oe = s + 1 - t; xn *pa = &d->v[st[sp]]; if (pa->last < 0) pa->kid = id; else d->v[pa->last].next = id; pa->last = id; pa->nk++; if (!self) { if (sp > 125) goto bad; st[++sp] = id; } p = s + 1; }
  if (!sp && d->v[0].nk) return 0;
bad: free(d->v); d->v = 0; return -1;
}
static uint64_t x_hash(const char *s, int n, uint64_t h) {   /* spaces don't count, and 1.0 is 1 */
  for (int i = 0; i < n;) { if (isspace((uint8_t)s[i])) { i++; continue; } int b = !i || !x_name((uint8_t)s[i - 1]); if (b && (isdigit((uint8_t)s[i]) || (s[i] == '-' && i + 1 < n && isdigit((uint8_t)s[i + 1])))) { char k[48]; int l = 0; while (i + l < n && l < 47 && (isdigit((uint8_t)s[i + l]) || (s[i + l] == '-' && !l) || s[i + l] == '.')) { k[l] = s[i + l]; l++; } k[l] = 0; if ((i + l == n || !x_name((uint8_t)s[i + l])) && strchr(k, '.') == strrchr(k, '.')) { char z[48]; if (strchr(k, '.')) snprintf(z, sizeof z, "%.12g", atof(k)); else strcpy(z, k); for (char *q = z; *q; q++) { h ^= (uint8_t)*q; h *= 1099511628211ull; } i += l; h ^= 0x1f; h *= 1099511628211ull; continue; } } h ^= (uint8_t)s[i++]; h *= 1099511628211ull; } return h;
}
#define X0 1469598103934665603ull
static uint64_t x_inner(xdoc *d, int i) { xn *x = &d->v[i]; return x_hash(d->t + x->is, x->ie - x->is, X0); }
static uint64_t x_attr(xdoc *d, int i) { xn *x = &d->v[i]; return x_hash(d->t + x->as, x->ae - x->as, X0); }
static uint64_t x_all(xdoc *d, int i) { return x_inner(d, i) * 3 + x_attr(d, i); }
/* what makes an entry of a list itself: a name-like attribute or child, else all of its text */
static uint64_t x_ident(xdoc *d, int i) {
  static const char *ID = "name|modelname|handlingname|id|hash|key|label|filename|kitname|identifier|uid|guid"; xn *x = &d->v[i]; const char *t = d->t;
  for (int p = x->as; p < x->ae;) { while (p < x->ae && !x_name((uint8_t)t[p])) p++; int k = p; while (p < x->ae && x_name((uint8_t)t[p])) p++; int kl = p - k; while (p < x->ae && t[p] != '"' && t[p] != '\'') p++; if (p >= x->ae) break; char q = t[p++]; int v = p; while (p < x->ae && t[p] != q) p++; char w[40]; snprintf(w, sizeof w, "%.*s", kl > 39 ? 39 : kl, t + k); if (in(w, ID) && p > v) return x_hash(t + v, p - v, X0 + 7); p++; }
  for (int c = x->kid; c >= 0; c = d->v[c].next) { xn *y = &d->v[c]; char w[40]; snprintf(w, sizeof w, "%.*s", y->tl > 39 ? 39 : y->tl, t + y->tag); if (!y->nk && in(w, ID)) { uint64_t h = x_inner(d, c); if (h != X0) return h + 13; if (y->ae > y->as) return x_attr(d, c) + 13; } } return x_all(d, i) + 29;
}
typedef struct { uint64_t k; int i; } xk; static int cmpxk(const void *a, const void *b) { const xk *x = a, *y = b; return x->k != y->k ? x->k < y->k ? -1 : 1 : x->i - y->i; }
static int x_find(xk *v, int n, uint64_t k) { int a = 0, b = n; while (a < b) { int m = (a + b) / 2; if (v[m].k < k) a = m + 1; else b = m; } return a < n && v[a].k == k ? v[a].i : -1; }
static uint64_t x_tag(xdoc *d, int i) { return x_hash(d->t + d->v[i].tag, d->v[i].tl, X0 + 3); }
/* keys for one element's children. A tag used once is its own key, a repeated one needs its identity (n-th of the same) */
static xk *x_keys(xdoc *d, int p, int *n, xk *many, int nm) {
  *n = d->v[p].nk; xk *r = malloc((*n + 1) * sizeof *r); int k = 0; if (!r) return 0; for (int c = d->v[p].kid; c >= 0; c = d->v[c].next) { uint64_t t = x_tag(d, c); r[k].i = c; r[k++].k = x_find(many, nm, t) >= 0 ? t * 5 + x_ident(d, c) : t; }
  qsort(r, k, sizeof *r, cmpxk); uint64_t last = 0; int run = 0; for (int i = 0; i < k; i++) { uint64_t o = r[i].k; run = i && o == last ? run + 1 : 0; last = o; r[i].k = o + (uint64_t)run * 0x9E3779B97F4A7C15ull; } qsort(r, k, sizeof *r, cmpxk); return r;
}
static void x_many(xdoc *d, int p, xk **v, int *n, int *cap) { if (!d) return; int k = d->v[p].nk; xk *r = malloc((k + 1) * sizeof *r); int i = 0; for (int c = d->v[p].kid; c >= 0; c = d->v[c].next) r[i++] = (xk){ x_tag(d, c), c }; qsort(r, k, sizeof *r, cmpxk); for (i = 1; i < k; i++) if (r[i].k == r[i - 1].k && (i < 2 || r[i - 2].k != r[i].k)) { if (*n == *cap) *v = realloc(*v, (*cap = *cap * 2 + 16) * sizeof **v); (*v)[(*n)++] = (xk){ r[i].k, 1 }; } free(r); }
static void x_edit(xeds *e, int s, int f, const char *t, int n) { if (e->n == e->cap) e->v = realloc(e->v, (e->cap = e->cap * 2 + 64) * sizeof *e->v); e->v[e->n++] = (xed){ s, f, strndup(t, n) }; }
/* same children in the same order (values may differ)? Then entries are paired by place; otherwise by key */
static int *x_list(xdoc *d, int p) { int *r = malloc((d->v[p].nk + 1) * sizeof(int)), n = 0; for (int c = d->v[p].kid; c >= 0; c = d->v[c].next) r[n++] = c; return r; }
static int x_named(xdoc *d, int i) { return x_ident(d, i) != x_all(d, i) + 29; }
static int x_same_shape(xdoc *a, int p, xdoc *b, int q) { if (a->v[p].nk != b->v[q].nk) return 0; for (int c = a->v[p].kid, e = b->v[q].kid; c >= 0; c = a->v[c].next, e = b->v[e].next) { if (x_tag(a, c) != x_tag(b, e)) return 0; int n = x_named(a, c); if (n != x_named(b, e) || (n && x_ident(a, c) != x_ident(b, e))) return 0; } return 1; }
typedef struct { int k, v; } pr; static int cmppr(const void *a, const void *b) { return ((pr *)a)->k - ((pr *)b)->k; }
static pr *x_pair(xdoc *a, int p, xdoc *b, int q) { if (!x_same_shape(a, p, b, q)) return 0; int n = a->v[p].nk, *x = x_list(a, p), *y = x_list(b, q); pr *r = malloc((n + 1) * sizeof *r); for (int i = 0; i < n; i++) r[i] = (pr){ x[i], y[i] }; free(x); free(y); qsort(r, n, sizeof *r, cmppr); return r; }
static int pr_get(pr *r, int n, int k) { int a = 0, b = n; while (a < b) { int m = (a + b) / 2; if (r[m].k < k) a = m + 1; else b = m; } return a < n && r[a].k == k ? r[a].v : -1; }
static void x_merge(xdoc *b, int bi, xdoc *c, int ci, xdoc *o, int oi, xeds *e, int depth) {
  xn *x = &b->v[bi], *y = &c->v[ci]; if (x_all(b, bi) == x_all(c, ci)) return; if (oi >= 0 && x_all(o, oi) == x_all(c, ci)) return;   /* the mod left this alone */
  if (!x->nk || !y->nk || depth > 100) { if (oi >= 0 && x_all(o, oi) != x_all(b, bi)) e->clash++; x_edit(e, x->os, x->oe, c->t + y->os, y->oe - y->os); e->added++; return; }
  if (x_attr(b, bi) != x_attr(c, ci) && !(oi >= 0 && x_attr(o, oi) == x_attr(c, ci))) { if (oi >= 0 && x_attr(o, oi) != x_attr(b, bi)) e->clash++; x_edit(e, x->as, x->ae, c->t + y->as, y->ae - y->as); e->added++; }
  xk *many = 0; int nm = 0, cm = 0, nb, ni, no = 0; x_many(b, bi, &many, &nm, &cm); x_many(c, ci, &many, &nm, &cm); if (oi >= 0) x_many(o, oi, &many, &nm, &cm); if (nm) qsort(many, nm, sizeof *many, cmpxk);
  xk *kb = x_keys(b, bi, &nb, many, nm), *ki = x_keys(c, ci, &ni, many, nm), *ko = oi >= 0 ? x_keys(o, oi, &no, many, nm) : 0; sb add = { 0 }; int at = b->v[x->last].oe, ls = b->v[x->last].os; while (ls > 0 && (b->t[ls - 1] == ' ' || b->t[ls - 1] == '\t')) ls--; int il = b->v[x->last].os - ls; const char *nl = strstr(b->t, "\r\n") ? "\r\n" : "\n";
  pr *co = ko ? x_pair(c, ci, o, oi) : 0, *ob = ko ? x_pair(o, oi, b, bi) : 0, *cb = ko ? 0 : x_pair(c, ci, b, bi); char *hit = calloc(b->n + 1, 1), *seen = calloc((ko ? o->n : 0) + 1, 1);
  /* in the mod's own order */
  int *ord = malloc((ni + 1) * sizeof(int)); for (int i = 0; i < ni; i++) ord[i] = i; { xk *w = malloc((ni + 1) * sizeof *w); for (int i = 0; i < ni; i++) w[i] = (xk){ ki[i].i, i }; qsort(w, ni, sizeof *w, cmpxk); for (int i = 0; i < ni; i++) ord[i] = w[i].i; free(w); }
  for (int q = 0; q < ni; q++) { int i = ord[q], me = ki[i].i, g = !ko ? -1 : co ? pr_get(co, ni, me) : x_find(ko, no, ki[i].k), f = -1; if (g >= 0) { seen[g] = 1; if (ob) f = pr_get(ob, no, g); else for (int z = 0; z < no; z++) if (ko[z].i == g) { f = x_find(kb, nb, ko[z].k); break; } } if (f < 0) f = cb ? pr_get(cb, ni, me) : x_find(kb, nb, ki[i].k); if (f >= 0 && hit[f]) f = -1; if (f >= 0) hit[f] = 1; if (f >= 0) x_merge(b, f, c, ki[i].i, o, g, e, depth + 1); else if (g < 0) { if (ls == 0 || b->t[ls - 1] == '\n') { sbs(&add, nl); sbn(&add, b->t + ls, il); } sbn(&add, c->t + c->v[ki[i].i].os, c->v[ki[i].i].oe - c->v[ki[i].i].os); e->added++; } }
  if (ko && !e->partial) for (int i = 0; i < nb; i++) if (!hit[kb[i].i] && ({ int g = -1; if (ob) { for (int z = 0; z < no && g < 0; z++) if (ob[z].v == kb[i].i) g = ob[z].k; } else g = x_find(ko, no, kb[i].k); g >= 0 && !seen[g]; })) { int s = b->v[kb[i].i].os, f = b->v[kb[i].i].oe; while (s > 0 && (b->t[s - 1] == ' ' || b->t[s - 1] == '\t')) s--; if (s > 0 && b->t[s - 1] == '\n') { s--; if (s > 0 && b->t[s - 1] == '\r') s--; } else s = b->v[kb[i].i].os; if (kb[i].i == x->last && add.n) f = b->v[kb[i].i].oe; x_edit(e, s, f, "", 0); e->added++; }
  if (add.n) x_edit(e, at, at, add.s, add.n); free(add.s); free(co); free(ob); free(cb); free(hit); free(seen); free(many); free(kb); free(ki); free(ko); free(ord);
}
static int cmped(const void *a, const void *b) { const xed *x = a, *y = b; return x->s != y->s ? x->s - y->s : x->e - y->e; }
static char *merge_xml(const char *orig, const char *cur, const char *inc, int partial, int *clash) {
  xdoc b, c, o = { 0 }; if (x_parse(&b, cur)) return 0; if (x_parse(&c, inc)) { free(b.v); return 0; } int ho = orig && !x_parse(&o, orig); char *r = 0; xeds e = { 0 }; e.partial = partial || !ho;
  if (b.v[0].nk == 1 && c.v[0].nk == 1 && x_tag(&b, 1) == x_tag(&c, 1)) { x_merge(&b, 1, &c, 1, ho ? &o : 0, ho && x_tag(&o, 1) == x_tag(&c, 1) ? 1 : -1, &e, 0); if (e.n) qsort(e.v, e.n, sizeof *e.v, cmped); sb s = { 0 }; sbs(&s, ""); int at = 0; for (int i = 0; i < e.n; i++) { if (e.v[i].s < at) continue; sbn(&s, cur + at, e.v[i].s - at); sbs(&s, e.v[i].t); at = e.v[i].e; } sbs(&s, cur + at); xdoc t; if (!x_parse(&t, s.s)) { free(t.v); r = s.s; } else free(s.s); }
  for (int i = 0; i < e.n; i++) free(e.v[i].t); free(e.v); free(b.v); free(c.v); free(o.v); *clash += e.clash; return r;
}
static int x_count(const char *t) { xdoc d; if (x_parse(&d, t)) return -1; int n = d.n; free(d.v); return n; }

/* ---- JSON ---- */
static void j_out(sb *b, J *j, int d) { if (j->t == 'o' || j->t == 'a') { sbs(b, j->t == 'o' ? "{" : "["); for (J *c = j->c; c; c = c->next) { sbs(b, "\n"); for (int i = 0; i <= d; i++) sbs(b, "  "); if (j->t == 'o') { sbj(b, c->k ? c->k : ""); sbs(b, ": "); } j_out(b, c, d + 1); if (c->next) sbs(b, ","); } if (j->c) { sbs(b, "\n"); for (int i = 0; i < d; i++) sbs(b, "  "); } sbs(b, j->t == 'o' ? "}" : "]"); } else if (j->t == 's') sbj(b, j->s ? j->s : ""); else if (j->t == 'b') sbs(b, j->n ? "true" : "false"); else if (j->t == 'z') sbs(b, "null"); else { char t[40]; for (int p = 1; p < 18; p++) { snprintf(t, sizeof t, "%.*g", p, j->n); if (atof(t) == j->n) break; } if (fabs(j->n) < 1e15 && floor(j->n) == j->n) snprintf(t, sizeof t, "%.0f", j->n); sbs(b, t); } }
static uint64_t j_hash(J *j) { uint64_t h = X0 + (uint8_t)j->t; if (j->t == 's') h = hashs(j->s ? j->s : "") * 31ull + 5; else if (j->t == 'n' || j->t == 'b') { memcpy(&h, &j->n, 8); h = h * 1099511628211ull + 9; } else if (j->t == 'a') for (J *c = j->c; c; c = c->next) h = h * 1099511628211ull ^ j_hash(c); else for (J *c = j->c; c; c = c->next) h += (hashs(c->k ? c->k : "") + 1ull) * 0x9E3779B97F4A7C15ull ^ j_hash(c); return h; }
static J *j_copy(J *j) { J *r = calloc(1, sizeof *r); r->t = j->t; r->n = j->n; if (j->k) r->k = strdup(j->k); if (j->s) r->s = strdup(j->s); J **t = &r->c; for (J *c = j->c; c; c = c->next) { *t = j_copy(c); t = &(*t)->next; } return r; }
static J *j_like(J *l, J *x) { static const char *ID[] = { "id", "Id", "ID", "name", "Name", "key", "modelName", "hash", "uid", "guid", 0 }; for (int i = 0; ID[i] && x->t == 'o'; i++) { J *a = jg(x, ID[i]); if (!a || a->t == 'o' || a->t == 'a') continue; for (J *c = l ? l->c : 0; c; c = c->next) { J *b = jg(c, ID[i]); if (b && j_hash(b) == j_hash(a)) return c; } return 0; } uint64_t h = j_hash(x); for (J *c = l ? l->c : 0; c; c = c->next) if (j_hash(c) == h) return c; return 0; }
static void j_swap(J *a, J *b) { J t = *a; char *k = a->k; J *n = a->next; *a = *b; a->k = k; a->next = n; free(b->k); b->t = t.t; b->s = t.s; b->c = t.c; b->k = 0; b->next = 0; }
static void j_merge(J *b, J *i, J *o, int partial, int *clash) {
  if (j_hash(b) == j_hash(i) || (o && j_hash(o) == j_hash(i))) return; if (b->t != i->t || (b->t != 'o' && b->t != 'a')) { if (o && j_hash(o) != j_hash(b)) ++*clash; J *c = j_copy(i); j_swap(b, c); jfree(c); return; }
  if (b->t == 'a') { int plain = 1; for (J *c = i->c; c; c = c->next) plain &= c->t == 'n'; if (plain) { if (o && j_hash(o) != j_hash(b)) ++*clash; J *c = j_copy(i); j_swap(b, c); jfree(c); return; } }   /* a row of numbers is one value */
  for (J *c = i->c; c; c = c->next) { J *h = b->t == 'o' ? jg(b, c->k ? c->k : "") : j_like(b, c), *q = !o ? 0 : b->t == 'o' ? jg(o, c->k ? c->k : "") : j_like(o, c); if (h) j_merge(h, c, q, partial, clash); else if (!q) { J **t = &b->c; while (*t) t = &(*t)->next; *t = j_copy(c); } }
  if (o && !partial) for (J **t = &b->c; *t;) { J *c = *t, *q = b->t == 'o' ? jg(o, c->k ? c->k : "") : j_like(o, c), *z = b->t == 'o' ? jg(i, c->k ? c->k : "") : j_like(i, c); if (q && !z) { *t = c->next; c->next = 0; jfree(c); } else t = &c->next; }
}
static int j_count(J *j) { int n = 1; for (J *c = j ? j->c : 0; c; c = c->next) n += j_count(c); return n; }
static J *j_whole(const char *t) { if (!t) return 0; if (!strncmp(t, "\xEF\xBB\xBF", 3)) t += 3; const char *p = t; J *j = jval(&p, 0); if (j && *jws(p)) { jfree(j); return 0; } return j; }

/* ---- "key value" lines, with [sections] or without ---- */
typedef struct { const char *s; int n, vs; uint64_t k, v; int sec; } kl; typedef struct { kl *v; int n, dup, bad, keys; } kls;
static kls k_read(const char *t) {
  kls r = { 0 }; int cap = 0; uint64_t sec = 0; int sn = 0; for (const char *p = t, *e; *p; p = e) { e = strchr(p, '\n'); e = e ? e + 1 : p + strlen(p); if (r.n == cap) r.v = realloc(r.v, (cap = cap * 2 + 64) * sizeof *r.v); kl *l = &r.v[r.n++]; memset(l, 0, sizeof *l); l->s = p; l->n = e - p; const char *q = p, *z = e; while (q < z && isspace((uint8_t)*q)) q++; while (z > q && isspace((uint8_t)z[-1])) z--; l->sec = sn; if (q == z || *q == '#' || *q == ';' || !strncmp(q, "//", 2)) continue; if (*q == '[') { sec = x_hash(q, z - q, X0); sn = r.n; l->sec = sn; continue; }
    const char *k = q; while (k < z && !isspace((uint8_t)*k) && *k != '=' && *k != ',' && *k != ':') k++; if (k == z && *q != '+' && *q != '-') { l->k = 0; r.bad++; continue; } char lo[200]; snprintf(lo, sizeof lo, "%.*s", (int)(k - q > 199 ? 199 : k - q), q); lower(lo); l->k = x_hash(lo, strlen(lo), sec * 7 + X0) | 1; l->v = x_hash(q, z - q, X0); r.keys++; }
  xk *w = malloc((r.n + 1) * sizeof *w); int n = 0; for (int i = 0; i < r.n; i++) if (r.v[i].k) w[n++] = (xk){ r.v[i].k, i }; qsort(w, n, sizeof *w, cmpxk); for (int i = 1; i < n; i++) r.dup += w[i].k == w[i - 1].k; free(w); return r;
}
static int k_find(kls *a, uint64_t k) { for (int i = 0; i < a->n; i++) if (a->v[i].k == k) return i; return -1; }
static char *merge_lines(const char *orig, const char *cur, const char *inc, int partial, int *clash) {
  kls b = k_read(cur), c = k_read(inc), o = { 0 }; if (orig) o = k_read(orig); char *r = 0; if (b.dup || c.dup || o.dup || b.bad > b.keys / 10 || c.bad > c.keys / 10 || !b.keys || !c.keys || b.n > 20000 || c.n > 20000) goto end;
  { int *rep = malloc((b.n + 1) * sizeof(int)); char *del = calloc(b.n + 1, 1); sb *app = calloc(b.n + 1, sizeof *app); for (int i = 0; i < b.n; i++) rep[i] = -1; const char *nl = strstr(cur, "\r\n") ? "\r\n" : "\n"; sb tail_ = { 0 };
    for (int i = 0; i < c.n; i++) { if (!c.v[i].k) continue; int f = k_find(&b, c.v[i].k), g = orig ? k_find(&o, c.v[i].k) : -1; if (f >= 0) { if (b.v[f].v == c.v[i].v || (g >= 0 && o.v[g].v == c.v[i].v)) continue; if (g >= 0 && o.v[g].v != b.v[f].v) ++*clash; rep[f] = i; continue; } if (g >= 0) continue;
      int at = -1, sh = -1; if (c.v[i].sec) { const kl *h = &c.v[c.v[i].sec - 1]; for (int q = 0; q < b.n && sh < 0; q++) if (b.v[q].sec == q + 1 && x_hash(b.v[q].s, b.v[q].n, X0) == x_hash(h->s, h->n, X0)) sh = q + 1; for (int q = 0; sh > 0 && q < b.n; q++) if (b.v[q].sec == sh && (b.v[q].k || q == sh - 1)) at = q; } else for (int q = 0; q < b.n; q++) if (!b.v[q].sec && b.v[q].k) at = q;
      sb *w = at >= 0 ? &app[at] : &tail_; if (at < 0 && c.v[i].sec) { const kl *h = &c.v[c.v[i].sec - 1]; char hh[300]; int hn = h->n; while (hn && isspace((uint8_t)h->s[hn - 1])) hn--; snprintf(hh, sizeof hh, "%.*s", hn > 299 ? 299 : hn, h->s); if (!tail_.s || !strstr(tail_.s, hh)) { sbs(w, nl); sbs(w, hh); sbs(w, nl); } } int n = c.v[i].n; while (n && isspace((uint8_t)c.v[i].s[n - 1])) n--; sbn(w, c.v[i].s, n); sbs(w, nl); }
    if (orig && !partial) for (int i = 0; i < b.n; i++) if (b.v[i].k && k_find(&o, b.v[i].k) >= 0 && k_find(&c, b.v[i].k) < 0) del[i] = 1;
    sb s = { 0 }; sbs(&s, ""); for (int i = 0; i < b.n; i++) { if (!del[i]) { const kl *l = rep[i] >= 0 ? &c.v[rep[i]] : &b.v[i]; int n = l->n; if (rep[i] >= 0) { while (n && (l->s[n - 1] == '\n' || l->s[n - 1] == '\r')) n--; sbn(&s, l->s, n); sbs(&s, nl); } else { sbn(&s, l->s, n); if (n && l->s[n - 1] != '\n' && (app[i].n || tail_.n)) sbs(&s, nl); } } if (app[i].n) sbn(&s, app[i].s, app[i].n); free(app[i].s); } if (tail_.n) sbn(&s, tail_.s, tail_.n); free(tail_.s); free(rep); free(del); free(app); r = s.s; }
end: free(b.v); free(c.v); free(o.v); return r;
}
/* ---- any other text: each side's changed stretch, if they don't touch ---- */
static char *merge_plain(const char *o, const char *b, const char *c, int *clash) {
  size_t no = strlen(o), nb = strlen(b), nc = strlen(c), p = 0, q = 0, x = 0, y = 0;
  while (p < no && p < nb && o[p] == b[p]) p++; while (p && o[p - 1] != '\n') p--; while (x < no - p && x < nb - p && o[no - 1 - x] == b[nb - 1 - x]) x++; while (x && o[no - x - 1] != '\n') x--;
  while (q < no && q < nc && o[q] == c[q]) q++; while (q && o[q - 1] != '\n') q--; while (y < no - q && y < nc - q && o[no - 1 - y] == c[nc - 1 - y]) y++; while (y && o[no - y - 1] != '\n') y--; size_t e1 = no - x, e2 = no - y; if (!(e1 <= q || e2 <= p)) { ++*clash; return 0; }
  sb s = { 0 }; sbs(&s, ""); if (p <= q) { sbn(&s, b, nb - x); sbn(&s, o + e1, q - e1); sbn(&s, c + q, nc - y - q); sbn(&s, o + e2, no - e2); } else { sbn(&s, c, nc - y); sbn(&s, o + e2, p - e2); sbn(&s, b + p, nb - x - p); sbn(&s, o + e1, no - e1); } return s.s;
}
static int is_text(const char *t, size_t n) { if (!t || !n || n > (32u << 20)) return 0; size_t w = n < 65536 ? n : 65536; return !memchr(t, 0, w) && strlen(t) == n; }
static int first_ch(const char *t) { if (!strncmp(t, "\xEF\xBB\xBF", 3)) t += 3; while (isspace((uint8_t)*t)) t++; return (uint8_t)*t; }
/* is the mod's file only a piece of the game's: far fewer entries, and most of them are new or changed ones */
static int is_piece(const char *name, const char *orig, const char *inc) {
  if (!strncmp(inc, "<!--piece-->", 12)) return 1;
  int a = 0, b = 0; if (first_ch(orig) == '<') { a = x_count(orig); b = x_count(inc); } else if (in(ext(name), ".json")) { J *x = j_whole(orig), *y = j_whole(inc); if (x && y && x->t == y->t) { a = j_count(x); b = j_count(y); } jfree(x); jfree(y); } else { kls x = k_read(orig), y = k_read(inc); if (!x.dup && !y.dup && !x.bad && !y.bad) { a = x.keys; b = y.keys; } free(x.v); free(y.v); }
  return a > 8 && b > 0 && b < a * 0.6;
}
/* 0: the file at `out` now holds both; 1: can't be merged */
static int merge_file(const char *orig, const char *cur, const char *inc, const char *name, const char *out, int *clash) {
  size_t no = 0, nb = 0, nc = 0; char *o = orig ? slurp(orig, 32 << 20, &no) : 0, *b = slurp(cur, 32 << 20, &nb), *c = slurp(inc, 32 << 20, &nc), *r = 0; if (o && !is_text(o, no)) { free(o); o = 0; }
  if (is_text(b, nb) && is_text(c, nc)) { int piece = o && is_piece(name, o, c), k = 0; int f = first_ch(b);
    if (f == '<' && first_ch(c) == '<') r = merge_xml(o, b, c, piece, &k); else if ((f == '{' || f == '[') && in(ext(name), ".json")) { J *x = j_whole(o), *y = j_whole(b), *z = j_whole(c); if (y && z) { j_merge(y, z, x, piece || !x, &k); sb s = { 0 }; j_out(&s, y, 0); sbs(&s, "\n"); r = s.s; } jfree(x); jfree(y); jfree(z); } else if (!in(ext(name), ".lua|.js|.py|.csv|.html|.css|.srt|.vtt|.psc")) r = merge_lines(o, b, c, piece || !o, &k); if (!r && o && !piece) { k = 0; r = merge_plain(o, b, c, &k); } *clash += k; }
  int bad = 1; if (r) { mkparent(out); bad = spit(out, r, strlen(r)); } free(o); free(b); free(c); free(r); return bad;
}

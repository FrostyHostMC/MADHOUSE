/* Windows exceptions for plugins: finding who handles one by the tables in the plugin, unwinding to it, C++ and C kinds.
 * Taken over from VIModLoader, Copyright (C) 2026 flashierpeak, GPL-3.0 (https://github.com/flashierpeak/VIModLoader, port/pe/except.cpp
 * and vectored.cpp). Rewritten in C for MADHOUSE, with its state kept for each thread and the newer C++ tables added.
 * MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
#include "pe.h"
#include <stdio.h>
#include <string.h>
#include <pthread.h>
typedef struct { u64 home[6]; u32 flags, mxcsr; u16 seg[6]; u32 efl; u64 dbg[6]; u64 reg[16]; u64 rip; u8 fx[160]; struct { u64 lo, hi; } xmm[16]; u8 rest[1232 - 0x2a0]; } __attribute__((aligned(16))) ctx;
_Static_assert(offsetof(ctx, reg) == 0x78 && offsetof(ctx, xmm) == 0x1a0 && sizeof(ctx) == 1232, "CONTEXT");
typedef struct rec { u32 code, flags; struct rec *next; u64 at; u32 n, pad; u64 info[15]; } rec;
typedef struct { u64 pc, image; const pe_row *fn; u64 frame, target; ctx *c; void *handler; const void *data; void *hist; u32 scope, fill; } disp;
typedef MS int (*hnd)(rec *, u64, ctx *, disp *);
typedef struct { ctx at; int exact, state; rec r; } bridge;
typedef struct land_ { int found, here; u64 frame, ip, catch_at, est; int state; void *back[5]; int theirs; u64 val; ctx *c; int exact; const bridge *via; struct land_ *out; const ctx *cur; int curx; int ncont; u64 cont[2]; } land_;
void pe_x_capture(void), pe_x_throw(void), pe_x_raise(void); extern const u8 pe_x_catch_back[]; void pe_x_resume(const ctx *) __attribute__((noreturn)); u64 pe_x_catch(u64 fn, u64 a, u64 b, const void *br);
#define LD ((land_ *)pe_me()->landing)
enum { UNW = 2, TGT = 0x20 }; static const u32 CPP = 0xE06D7363u;
static u64 w64_(u64 p) { return *(const u64 *)p; }
static void land(u64 frame, u64 ip, u64 c, u64 est, int st) { land_ *l = LD; l->found = 1; l->frame = frame; l->ip = ip; l->catch_at = c; l->est = est; l->state = st; }
static const pe_row *row(const pe_img *m, u64 pc) { u32 a = (u32)(pc - (u64)m->base), lo = 0, hi = m->nfn; while (lo < hi) { u32 k = (lo + hi) / 2; if (m->fn[k].end <= a) lo = k + 1; else hi = k; } return lo < m->nfn && m->fn[lo].begin <= a ? m->fn + lo : 0; }
typedef struct { u64 frame; void *handler; const void *data; } unw;
static unw unwind(const pe_img *m, u64 pc, const pe_row *f, ctx *c) {
  unw o = { 0, 0, 0 }; const u8 *b = m->base; u32 off = (u32)(pc - (u64)b) - f->begin; int first = 1;
  for (;;) { const u8 *in = b + f->info; u8 fl = in[0] >> 3, n = in[2], fr = in[3] & 15, fa = in[3] >> 4; const u16 *cd = (const u16 *)(in + 4);
    if (first) { int rdy = off >= in[1]; for (int i = 0; i < n && !rdy; i++) rdy = (cd[i] >> 8 & 15) == 3 && off >= (cd[i] & 0xFFu); o.frame = fr && rdy ? c->reg[fr] - 16ull * fa : c->reg[4]; }
    for (int i = 0; i < n;) { u8 at = cd[i] & 0xFF, op = cd[i] >> 8 & 15, a = cd[i] >> 12; int d = at <= off; const u16 *q = cd + i + 1; u32 far_ = op == 5 || op == 9 || (op == 1 && a) ? q[0] | (u32)q[1] << 16 : 0; u64 *sp = &c->reg[4]; i++;
      switch (op) { case 0: if (d) { c->reg[a] = w64_(*sp); *sp += 8; } break; case 1: if (d) *sp += a ? far_ : 8u * q[0]; i += a ? 2 : 1; break; case 2: if (d) *sp += 8u * a + 8; break; case 3: if (d) *sp = c->reg[fr] - 16ull * fa; break;
        case 4: if (d) c->reg[a] = w64_(o.frame + 8u * q[0]); i++; break; case 5: if (d) c->reg[a] = w64_(o.frame + far_); i += 2; break; case 8: if (d) memcpy(&c->xmm[a], (void *)(o.frame + 16u * q[0]), 16); i++; break; case 9: if (d) memcpy(&c->xmm[a], (void *)(o.frame + far_), 16); i += 2; break; case 10: if (d) *sp = w64_(*sp + (a ? 8 : 0) + 24); break; default: break; } }
    const u8 *tail = in + 4 + 2 * ((n + 1) & ~1); if (fl & 4) { f = (const pe_row *)tail; off = ~0u; first = 0; continue; } if (fl & 3 && (u32)(pc - (u64)b) - f->begin >= in[1]) { o.handler = m->base + *(u32 *)tail; o.data = tail + 4; } break; }
  c->rip = w64_(c->reg[4]); c->reg[4] += 8; return o;
}
static int step(ctx *c, u64 pc, unw *u, const pe_img **m, const pe_row **f) { *m = pe_at(pc); if (!*m) return 0; *f = row(*m, pc); if (*f) { *u = unwind(*m, pc, *f, c); return 1; } *u = (unw){ c->reg[4], 0, 0 }; c->rip = w64_(c->reg[4]); c->reg[4] += 8; return 1; }
static const bridge *cross(ctx *now, int *exact) { if (now->rip != (u64)pe_x_catch_back) return 0; const bridge *b = (const bridge *)w64_(now->reg[4] + 32); *now = b->at; *exact = b->exact; return b; }
static int walk(rec *r, const ctx *from, int exact, land_ *stop, bridge *done) {
  ctx now = *from; const bridge *via = 0; for (int i = 0; i < 256; i++) { int here = exact; u64 pc = exact ? now.rip : now.rip - 1; exact = 0; ctx up = now; unw u; const pe_img *m; const pe_row *f; if (!step(&up, pc, &u, &m, &f)) return 0; int last = stop && u.frame == stop->frame;
    if (u.handler) { disp d = { pc, (u64)m->base, f, u.frame, stop ? stop->ip : 0, &now, u.handler, u.data, 0, 0, 0 }; r->flags = stop ? (UNW | (last ? TGT : 0)) : 0; LD->via = via; LD->cur = &now; LD->curx = here; ((hnd)u.handler)(r, u.frame, &now, &d); if (!stop && LD->found) return 1; }
    if (last) { done->at = now; done->exact = here; return 1; } now = up; via = cross(&now, &exact); } return 0;
}
static int finish(land_ *l, rec *r) {
  bridge b; memset(&b, 0, sizeof b); if (!walk(r, l->c, l->exact, l, &b)) return 0; b.state = l->state; b.r = *r; pe_me()->landing = l->out; pe_me()->nested--; u64 ip = l->ip;
  if (l->theirs && r->code == 0x80000029u) ip = pe_x_catch(r->info[0], (u64)r, 0, &b); else if (l->catch_at) { ip = pe_x_catch(l->catch_at, l->est, l->est, &b); if (l->ncont) ip = l->cont[l->ncont > 1 && ip ? 1 : 0]; }     /* the newer tables may keep where to go on, and the catch block answers which */ *l->c = b.at; l->c->rip = ip; l->c->reg[0] = l->theirs ? l->val : r->code; return 1;
}
static int dispatch(rec *r, ctx *c) {
  pe_thr *t = pe_me(); if (t->nested >= 3) return 0; land_ l; memset(&l, 0, sizeof l); l.c = c; l.exact = r->code != CPP; l.out = t->landing; t->nested++; t->landing = &l; if (__builtin_setjmp(l.back)) return 1;
  if (walk(r, c, l.exact, 0, 0)) { if (!l.here) { if (finish(&l, r)) return 1; } else { pe_me()->landing = l.out; pe_me()->nested--; return 1; } } t = pe_me(); t->landing = l.out; t->nested--; return 0;
}
typedef struct { u32 b, e, h, to; } scope;
static MS int c_handler(rec *r, u64 frame, ctx *c, disp *d) {
  u32 n = *(const u32 *)d->data, pc = (u32)(d->pc - d->image); const scope *s = (const scope *)((const u32 *)d->data + 1);
  for (; d->scope < n; d->scope++) { const scope *q = s + d->scope; if (pc < q->b || pc >= q->e) continue; if (r->flags & UNW) { if (r->flags & TGT && q->to && d->image + q->to == d->target) break; if (!q->to) ((MS void (*)(int, u64))(d->image + q->h))(1, frame); continue; }
    if (!q->to) continue; struct { rec *r; ctx *c; } two = { r, c }; int a = q->h == 1 ? 1 : ((MS int (*)(void *, u64))(d->image + q->h))(&two, frame); if (a < 0) { LD->found = LD->here = 1; return 0; } if (a > 0) { land(frame, d->image + q->to, 0, 0, 0); return 1; } } return 1;
}
static MS int gs_handler(rec *r, u64 f, ctx *c, disp *d) { (void)r; (void)f; (void)c; (void)d; return 1; }
/* C++: one reader for both forms of the tables. The newer one packs its numbers */
typedef struct { u32 magic, ns, um, nt, tm, nip, ip, help, types, fl; } finfo; typedef struct { s32 low, high, chigh; u32 n, map; } trow; typedef struct { u32 adj, type, obj, h, frame; } crow;
#define RV(T, a) ((const T *)(d->image + (a)))
static int thrown_is(const rec *r, const disp *d, u32 type, u32 *size) {
  u64 b = r->info[3]; const u32 *th = (const u32 *)r->info[2], *ls = (const u32 *)(b + th[3]); if (!type) return 1; const char *want = RV(char, type + 16); for (u32 i = 0; i < ls[0]; i++) { const u32 *t = (const u32 *)(b + ls[1 + i]); if (!strcmp(want, (const char *)(b + t[1] + 16))) { *size = t[5]; return 1; } } return 0;
}
static void hand(const rec *r, u32 adj, u32 type, s32 obj, u32 size, u64 frame) { if (!obj) return; void *to = (void *)(frame + (s64)obj); if (adj & 8 || !type) memcpy(to, &r->info[1], 8); else memcpy(to, (void *)r->info[1], size); }
static MS int cxx3(rec *r, u64 frame, ctx *c, disp *d) {
  (void)c; const finfo *f = RV(finfo, *(const u32 *)d->data); if (r->code != CPP) return 1; const trow *t = RV(trow, f->tm), *in = 0; u64 fr = frame;
  for (u32 i = 0; i < f->nt && !in; i++) { const crow *q = RV(crow, t[i].map); for (u32 k = 0; k < t[i].n; k++) if (q[k].h == d->fn->begin) { in = t + i; fr = w64_(frame + q[k].frame); break; } }
  int floor = in ? in->high : -1, st = -1; if (LD->via) st = LD->via->state; else { u32 pc = (u32)(d->pc - d->image); const struct { u32 ip; s32 st; } *w = (const void *)(d->image + f->ip); for (u32 i = 0; i < f->nip && w[i].ip <= pc; i++) st = w[i].st; }
  if (r->flags & UNW) { int to = r->flags & TGT ? LD->state : floor; const struct { s32 to; u32 act; } *w = (const void *)(d->image + f->um); for (int s = st; s > to && s >= 0 && s < (int)f->ns;) { int nx = w[s].to; if (w[s].act) ((MS void (*)(u64, u64))(d->image + w[s].act))(fr, fr); s = nx; } return 1; }
  for (u32 i = 0; i < f->nt; i++) { if (t[i].low <= floor || st < t[i].low || st > t[i].high) continue; const crow *q = RV(crow, t[i].map); for (u32 k = 0; k < t[i].n; k++) { u32 z = 0; if (!thrown_is(r, d, q[k].type, &z)) continue; hand(r, q[k].adj, q[k].type, (s32)q[k].obj, z, fr); land(frame, 0, d->image + q[k].h, fr, t[i].low - 1); return 1; } } return 1;
}
static u32 num(const u8 **p) { static const u8 L[16] = { 1, 2, 1, 3, 1, 2, 1, 4, 1, 2, 1, 3, 1, 2, 1, 5 }; const u8 *q = *p; int n = L[*q & 15]; u32 v = 0; if (n == 5) memcpy(&v, q + 1, 4); else { for (int i = 0; i < n; i++) v |= (u32)q[i] << (i * 8); v >>= n; } *p = q + n; return v; }
static s32 rel(const u8 **p) { s32 v; memcpy(&v, *p, 4); *p += 4; return v; }
typedef struct { u8 h; u32 um, tm, ip, frame; } f4_;
static f4_ head4(const u8 *p) { f4_ f = { *p++, 0, 0, 0, 0 }; if (f.h & 4) num(&p); if (f.h & 8) f.um = (u32)rel(&p); if (f.h & 16) f.tm = (u32)rel(&p); f.ip = (u32)rel(&p); if (f.h & 1) f.frame = num(&p); return f; }
typedef struct { u32 adj, type, h; s32 obj; int nc; u32 c[2]; } c4;
static int catches4(const disp *d, u32 map, c4 *o, int cap) { const u8 *p = RV(u8, map); int n = (int)num(&p), k = 0; for (int i = 0; i < n; i++) { u8 h = *p++; c4 q = { 0, 0, 0, 0, 0, { 0 } }; if (h & 1) q.adj = num(&p); if (h & 2) q.type = (u32)rel(&p); if (h & 4) q.obj = (s32)num(&p); q.h = (u32)rel(&p); int cs = h >> 4 & 3; for (int j = 0; j < cs; j++) { u32 v = h & 8 ? (u32)rel(&p) : d->fn->begin + num(&p); if (j < 2) q.c[q.nc++] = v; } if (k < cap) o[k++] = q; } return k; }
static MS int cxx4(rec *r, u64 frame, ctx *c, disp *d) {
  (void)c; if (r->code != CPP) return 1; f4_ f = head4(RV(u8, *(const u32 *)d->data)); int st = -1, floor = -1; u64 fr = frame; c4 cs[32]; struct { int lo, hi, ch; u32 map; } T[64]; int nt = 0; if (f.tm) { const u8 *p = RV(u8, f.tm); int n = (int)num(&p); for (int i = 0; i < n; i++) { int lo = (int)num(&p), hi = (int)num(&p), ch = (int)num(&p); u32 m = (u32)rel(&p); if (nt < 64) { T[nt].lo = lo; T[nt].hi = hi; T[nt].ch = ch; T[nt++].map = m; } } }
  if (f.h & 1) { fr = w64_(frame + f.frame); }                                /* a catch block: its own frame holds where the function's is */
  for (int i = 0; i < nt; i++) { int n = catches4(d, T[i].map, cs, 32); for (int k = 0; k < n; k++) if (cs[k].h == d->fn->begin) floor = T[i].hi; }
  if (LD->via) st = LD->via->state; else { u32 ipm = f.ip; if (f.h & 2) { const u8 *p = RV(u8, f.ip); u32 n = num(&p); ipm = 0; for (u32 i = 0; i < n; i++, p += 8) if (*(u32 *)p == d->fn->begin) ipm = *(u32 *)(p + 4); } if (ipm) { const u8 *p = RV(u8, ipm); u32 n = num(&p), at = d->fn->begin, pc = (u32)(d->pc - d->image); for (u32 i = 0; i < n; i++) { at += num(&p); int s = (int)num(&p) - 1; if (at > pc) break; st = s; } } }
  if (r->flags & UNW) { int to = r->flags & TGT ? LD->state : floor; if (f.um) { const u8 *p0 = RV(u8, f.um), *p = p0; int n = (int)num(&p); const u8 *at[256]; for (int i = 0; i < n && i < 256; i++) { at[i] = p; u32 v = num(&p), k = v & 3; if (k == 1 || k == 2) { rel(&p); num(&p); } else if (k == 3) rel(&p); }
      for (int s = st, g = 0; s > to && s >= 0 && s < n && s < 256 && g++ < 256;) { const u8 *q = at[s], *b = q; u32 v = num(&q), k = v & 3, nx = v >> 2; if (k == 3) { u32 h = (u32)rel(&q); ((MS void (*)(u64, u64))(d->image + h))(fr, fr); } else if (k) { u32 h = (u32)rel(&q), o = num(&q); u64 ob = fr + o; if (k == 2) ob = w64_(ob); ((MS void (*)(u64))(d->image + h))(ob); } int up = -1; const u8 *w = b - nx; for (int i = 0; i < s; i++) if (at[i] == w) up = i; s = up; } } return 1; }
  for (int i = 0; i < nt; i++) { if (T[i].lo <= floor || st < T[i].lo || st > T[i].hi) continue; int n = catches4(d, T[i].map, cs, 32); for (int k = 0; k < n; k++) { u32 z = 0; if (!thrown_is(r, d, cs[k].type, &z)) continue; hand(r, cs[k].adj, cs[k].type, cs[k].obj, z, fr); land(frame, 0, d->image + cs[k].h, fr, T[i].lo - 1); LD->ncont = cs[k].nc; for (int j = 0; j < 2; j++) LD->cont[j] = d->image + cs[k].c[j]; return 1; } } return 1;
}
/* what a plugin asked to be told first */
static void *vec[16]; static int nvec; static MS void *add_vec(u32 first, void *f) { if (nvec == 16 || !f) return 0; int at = first ? 0 : nvec; for (int i = nvec; i > at; i--) vec[i] = vec[i - 1]; vec[at] = f; nvec++; return f; }
static MS u32 del_vec(void *h) { for (int i = 0; i < nvec; i++) if (vec[i] == h) { for (nvec--; i < nvec; i++) vec[i] = vec[i + 1]; return 1; } return 0; } static MS void *add_cont(u32 a, void *f) { (void)a; return f; } static MS u32 del_cont(void *f) { return f != 0; }
static int ask(rec *r, ctx *c) { if (pe_me()->asking) return 0; pe_me()->asking = 1; struct { rec *r; ctx *c; } two = { r, c }; int ok = 0; for (int i = 0; i < nvec && !ok; i++) ok = ((MS s32 (*)(void *))vec[i])(&two) == -1; pe_me()->asking = 0; return ok; }
static __attribute__((noreturn)) void give_up(const rec *r) { const pe_img *m = pe_at(r->at); pe_log("an exception (%x) nobody in %s handles, at +%llx", r->code, m ? m->name : "?", (unsigned long long)(m ? r->at - (u64)m->base : r->at)); pe_pull(1); pe_me()->done = 1; if (pe_me()->own) pthread_exit(0); __builtin_trap(); }
static MS const pe_row *lookup(u64 pc, u64 *base, void *h) { (void)h; const pe_img *m = pe_at(pc); if (!m) return 0; *base = (u64)m->base; return row(m, pc); }
static MS void *virt(u32 k, u64 b, u64 pc, const pe_row *f, ctx *c, const void **data, u64 *frame, void *p) { (void)k; (void)b; (void)p; const pe_img *m = pe_at(pc); if (!m || !f) { c->rip = 0; return 0; } unw u = unwind(m, pc, f, c); *data = u.data; *frame = u.frame; return u.handler; }
/* called from inside a handler, or by code that cleaned up on the way and goes on (RtlUnwindEx on its own) */
void pe_on_unwind(u64 frame, u64 ip, rec *r, u64 v, ctx *c) {
  land_ *l = LD, own; ctx at; rec none = { 0xC0000027u, 0, 0, c->rip, 0, 0, { 0 } }; if (!r) r = &none; int in = l && !l->found;
  if (!in) { memset(&own, 0, sizeof own); own.c = &at; pe_thr *t = pe_me(); if (l) { at = *l->cur; own.exact = l->curx; own.out = l->out; } else { at = *c; own.out = 0; t->nested++; } l = &own; t->landing = l; }     /* while one is under way: go on from the frame it had reached */
  l->found = l->theirs = 1; l->frame = frame; l->ip = ip; l->val = v; if (!finish(l, r)) give_up(r); if (in) __builtin_longjmp(l->back, 1); pe_x_resume(l->c);
}
void pe_x_unwind(void); static MS void restore_(ctx *c, rec *r) { (void)r; pe_x_resume(c); }
static MS int unhandled(rec **two) { give_up(*two); } static MS void *set_unh(void *f) { (void)f; return 0; }
static void again(rec *r, const ctx *from) { ctx now = *from; int exact = 0; for (int i = 0; i < 256; i++) { unw u; const pe_img *m; const pe_row *f; if (!step(&now, now.rip - !exact, &u, &m, &f)) return; exact = 0; const bridge *b = cross(&now, &exact); if (b) { memcpy(r->info, b->r.info, sizeof r->info); return; } } }
void pe_on_throw(u64 obj, u64 info, u64 a, u64 b, ctx *c) { (void)a; (void)b; const pe_img *m = pe_at(info); rec r = { CPP, 1, 0, c->rip, 4, 0, { 0x19930520, obj, info, m ? (u64)m->base : 0 } }; if (!info) again(&r, c); if (!r.info[2]) give_up(&r); if (!ask(&r, c) && !dispatch(&r, c)) give_up(&r); pe_x_resume(c); }
void pe_on_raise(u64 code, u64 fl, u64 n, const u64 *in, ctx *c) { rec r = { (u32)code, (u32)fl, 0, c->rip, (u32)n, 0, { 0 } }; for (u64 i = 0; in && i < n && i < 15; i++) r.info[i] = in[i]; if (code == 0x406D1388u) pe_x_resume(c); if (!ask(&r, c) && !dispatch(&r, c)) give_up(&r); pe_x_resume(c); }
int pe_fault(u32 code, u64 addr, int wr, pe_regs *q) { ctx c; memset(&c, 0, sizeof c); memcpy(c.reg, q->reg, sizeof c.reg); memcpy(c.xmm, q->xmm, sizeof c.xmm); c.rip = q->rip; c.mxcsr = 0x1F80; c.flags = 0x10000B; rec r = { code, 0, 0, c.rip, code == 0xC0000005u ? 2 : 0, 0, { (u64)wr, addr } }; if (!ask(&r, &c) && !dispatch(&r, &c)) return 0; memcpy(q->reg, c.reg, sizeof c.reg); memcpy(q->xmm, c.xmm, sizeof c.xmm); q->rip = c.rip; return 1; }
static MS u32 zero4(void) { return 0; }
void *pe_except(const char *n) {
  static const struct { const char *n; void *f; } R[] = { { "RtlCaptureContext", pe_x_capture }, { "RtlLookupFunctionEntry", lookup }, { "RtlVirtualUnwind", virt }, { "RtlUnwindEx", pe_x_unwind }, { "RtlUnwind", pe_x_unwind }, { "RtlRestoreContext", restore_ }, { "UnhandledExceptionFilter", unhandled }, { "SetUnhandledExceptionFilter", set_unh }, { "__C_specific_handler", c_handler }, { "__C_specific_handler_noexcept", c_handler }, { "__CxxFrameHandler", cxx3 }, { "__CxxFrameHandler2", cxx3 }, { "__CxxFrameHandler3", cxx3 }, { "__CxxFrameHandler4", cxx4 }, { "__GSHandlerCheck", gs_handler }, { "_CxxThrowException", pe_x_throw }, { "RaiseException", pe_x_raise },
    { "AddVectoredExceptionHandler", add_vec }, { "RemoveVectoredExceptionHandler", del_vec }, { "AddVectoredContinueHandler", add_cont }, { "RemoveVectoredContinueHandler", del_cont }, { "__uncaught_exception", zero4 }, { "__uncaught_exceptions", zero4 } }; for (size_t i = 0; i < sizeof R / sizeof *R; i++) if (!strcmp(R[i].n, n)) return R[i].f; return 0;
}

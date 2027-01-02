/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* MADHOUSE's menu over the running game: hold L3 and R3, or the buttons the player chose. What it offers comes from the app (files/menu.txt), and what the player picks
 * goes back to it (files/ask.txt), so there is one place that decides. While it's open the game gets no buttons. */
#include "engine.h"
#include "gfx.h"
#include "menu_font.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
typedef struct { char kind, tab, key[24], name[64]; int cur, n; struct { char v[16], l[40]; } o[56]; } mrow;
#define ROWS 128
static mrow R[ROWS]; static struct { char n[20]; int at, n_, sl, tp; } T[6]; static int nr, nt, tab, W, H; static uint32_t *B; static char title[64]; volatile int menu_open; static pthread_t me; static int running;
#define sel T[tab].sl
#define top T[tab].tp
int menu_mine(void) { return running && pthread_equal(pthread_self(), me); }   /* mods get no buttons while the menu is open, the menu itself does */
static uint32_t over(uint32_t d, uint32_t c, int a) { /* c is 0xBBGGRR, a 0..255; the page is multiplied by its alpha */
  uint32_t k = 255 - a, r = 0; for (int i = 0; i < 24; i += 8) r |= ((((c >> i) & 255) * a + ((d >> i) & 255) * k + 127) / 255) << i; return r | (((uint32_t)a * 255 + (d >> 24) * k + 127) / 255) << 24; }
static void box(int x, int y, int w, int h, uint32_t c, int a) { for (int j = y < 0 ? 0 : y; j < y + h && j < H; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < W; i++) B[j * W + i] = over(B[j * W + i], c, a); }
static int text(const mfont *f, int x, int y, int max, const char *s, uint32_t c, int a) { int x0 = x; for (; *s; s++) { int g = (uint8_t)*s - 32; if (g < 0 || g > 94) g = '?' - 32; int w = f->w[g]; if (x + w > x0 + max) break; const uint8_t *p = f->px + f->at[g]; for (int j = 0; j < f->h; j++) for (int i = 0; i < w; i++) { int v = p[j * w + i]; if (v && y + j >= 0 && y + j < H && x + i < W) B[(y + j) * W + x + i] = over(B[(y + j) * W + x + i], c, v * a / 255); } x += w; } return x - x0; }
static int width(const mfont *f, const char *s) { int w = 0; for (; *s; s++) { int g = (uint8_t)*s - 32; w += f->w[g < 0 || g > 94 ? '?' - 32 : g]; } return w; }
static char *cut(char **p, char c) { char *s = *p; if (!s) return 0; char *e = strchr(s, c); if (e) { *e = 0; *p = e + 1; } else *p = 0; return s; }
static int pick(const mrow *r) { return r->kind == 'O' || r->kind == 'M' || r->kind == 'X'; }
static void load(void) {
  char *t = plat_get("files/menu.txt", 0), *p = t; int n = 0, k0 = -1; if (!t) return; for (char *l; n < ROWS && (l = cut(&p, '\n'));) { char *k = cut(&l, '|'); if (!k || !l) continue; if (*k == 'T') { snprintf(title, sizeof title, "%s", l); continue; } if (*k == 'B') { if (k0 == 5) break; if (k0 >= 0) T[k0].n_ = n - T[k0].at; k0++; snprintf(T[k0].n, sizeof T[k0].n, "%s", l); T[k0].at = n; continue; } if (k0 < 0) continue;
    mrow *r = &R[n]; memset(r, 0, sizeof *r); r->kind = *k; if (*k == 'H' || *k == 'I') { snprintf(r->name, sizeof r->name, "%s", l); n++; continue; }
    char *a = cut(&l, '|'), *b = cut(&l, '|'), *c = cut(&l, '|'); if (!a || !b || !c) continue; snprintf(r->key, sizeof r->key, "%s", a); snprintf(r->name, sizeof r->name, "%s", b); if (*k == 'M' || *k == 'X') { r->cur = *c == '1'; n++; continue; } if (*k != 'O' || !l) continue;
    for (char *o; r->n < 56 && (o = cut(&l, ';'));) { char *v = cut(&o, '='); if (!v || !o) continue; snprintf(r->o[r->n].v, 16, "%s", v); snprintf(r->o[r->n].l, 40, "%s", o); if (!strcmp(v, c)) r->cur = r->n; r->n++; } if (r->n) n++; }
  free(t); if (k0 >= 0) T[k0].n_ = n - T[k0].at; nr = n; nt = k0 + 1; if (tab >= nt) tab = 0;
  for (int i = 0; i < nt; i++) { if (T[i].sl >= T[i].n_) T[i].sl = T[i].n_ - 1; if (T[i].sl < 0) T[i].sl = 0; int q = T[i].sl; while (q < T[i].n_ && !pick(&R[T[i].at + q])) q++; if (q >= T[i].n_) for (q = T[i].n_ - 1; q > 0 && !pick(&R[T[i].at + q]); q--) {} T[i].sl = q < 0 ? 0 : q; }
}
/* the buttons that open it: the player's choice, in display.txt with the rest */
static int noload; static uint32_t want = B_L3 | B_R3; static int wtouch, off;
static void chord(void) {
  static const struct { const char *n; uint32_t b; } K[] = { { "Up", B_UP }, { "Down", B_DOWN }, { "Left", B_LEFT }, { "Right", B_RIGHT }, { "Cross", B_CROSS }, { "Circle", B_CIRCLE }, { "Square", B_SQUARE }, { "Triangle", B_TRIANGLE }, { "L1", B_L1 }, { "R1", B_R1 }, { "L2", B_L2 }, { "R2", B_R2 }, { "L3", B_L3 }, { "R3", B_R3 }, { "Options", B_OPTIONS } };
  char *t = plat_get("files/display.txt", 0), *p = t; uint32_t w = 0; int to = 0, no = 0, nl = 0; for (char *l; (l = cut(&p, '\n'));) { l[strcspn(l, "\r")] = 0; if (!strncmp(l, "menuoff 1", 9)) no = 1; if (strncmp(l, "menukey ", 8)) continue; char *q = l + 8; for (char *k; (k = cut(&q, '+'));) { if (!strcmp(k, "Touch")) to = 1; for (size_t i = 0; i < sizeof K / sizeof *K; i++) if (!strcmp(K[i].n, k)) w |= K[i].b; } }
  free(t); if (!w) { w = B_L3 | B_R3; to = 0; } want = w; wtouch = to; off = no; noload = nl || plat_mtime("files/nobar") >= 0; }
#define INK 0xFFF4F7
#define DIM 0xD9AEBB
#define PUR 0xFF3474
static int draw(void) {
  int w, h; uint32_t *pg = gfx_page(&w, &h); if (!pg) return -1; if (!B || w != W || h != H) { free(B); B = malloc((size_t)w * h * 4); W = w; H = h; if (!B) return -1; } memset(B, 0, (size_t)W * H * 4);
  int pw = W < 760 ? W - 40 : 700, x = W < 760 ? 20 : 44, rh = body.h + 9, y0 = 26, tb = rh + 6, hh = head.h + body.h + 20 + tb, n = T[tab].n_, at = T[tab].at, most = (H - y0 * 2 - hh - rh - 12) / rh, rows, ph; if (most < 1) most = 1; if (most > 13) most = 13; rows = most; ph = hh + rows * rh + rh + 14;   /* the same height on every tab */
  box(x, y0, pw, ph, 0x2B0A14, 236); box(x, y0, 5, ph, PUR, 255); text(&head, x + 22, y0 + 8, pw - 130, "MADHOUSE", INK, 255); { char f[24]; int v = gfx_now(); if (v > 0) { snprintf(f, sizeof f, "%d FPS", v); text(&body, x + pw - 18 - width(&body, f), y0 + 20, 120, f, INK, 255); } } text(&body, x + 22, y0 + 8 + head.h, pw - 44, title, DIM, 255);
  { int tx = x + 12, ty = y0 + hh - tb - 4; for (int i = 0; i < nt; i++) { int tw = width(&body, T[i].n) + 28; if (i == tab) box(tx, ty, tw, rh + 2, PUR, 255); text(&body, tx + 14, ty + 5, tw, T[i].n, i == tab ? INK : DIM, 255); tx += tw + 4; } box(x + 12, ty + rh + 2, pw - 24, 2, PUR, 255); }
  if (rows > n) rows = n; if (sel < top) top = sel; if (sel >= top + rows) top = sel - rows + 1; if (top > 0 && top == sel && R[at + top - 1].kind == 'H') top--; if (top > n - rows) top = n - rows; if (top < 0) top = 0;
  for (int i = 0; i < rows; i++) { const mrow *r = &R[at + top + i]; int y = y0 + hh + 4 + i * rh, on = top + i == sel && pick(r); if (r->kind == 'H') { text(&body, x + 22, y + 4, pw - 44, r->name, 0xFF8FB0, 255); continue; } if (on) box(x + 12, y, pw - 24, rh, PUR, 190);
    if (r->kind == 'X') { int s = body.h - 6, by = y + (rh - s) / 2; box(x + 24, by, s, s, on ? INK : DIM, 255); box(x + 26, by + 2, s - 4, s - 4, 0x2B0A14, 255); if (r->cur) box(x + 29, by + 5, s - 10, s - 10, on ? INK : 0xFF8FB0, 255); text(&body, x + 34 + s, y + 4, pw - 70 - s, r->name, r->cur ? INK : DIM, 255); continue; }
    const char *v = r->kind == 'M' ? r->cur ? "On" : "Off" : r->kind == 'O' ? r->o[r->cur].l : ""; int vw = width(&body, v), nw; if (vw > pw * 6 / 10) vw = pw * 6 / 10; nw = pw - 66 - vw - (on ? 30 : 0); text(&body, x + 24, y + 4, nw, r->name, r->kind == 'I' ? DIM : INK, 255);
    if (*v) { int vx = x + pw - 26 - vw; if (on && r->kind == 'O') { vx -= 14; text(&body, vx - 20, y + 4, 20, "<", INK, 255); text(&body, x + pw - 36, y + 4, 20, ">", INK, 255); } text(&body, vx, y + 4, vw + 4, v, on || r->cur ? INK : DIM, 255); } }
  if (rows < n) { int bh = rows * rh, k = bh * rows / n; box(x + pw - 6, y0 + hh + 4 + (bh - k) * top / (n - rows), 3, k, INK, 120); } text(&body, x + 22, y0 + ph - rh, pw - 44, W < 760 ? "L1/R1: pages   Circle: close" : "L1 / R1: pages    D-pad: move and change    Circle: back to the game", DIM, 255);
  memcpy(pg, B, (size_t)W * H * 4); gfx_show(1); return 0;
}
/* While the mods come in, a small bar at the top right says how far they are. It goes away by itself */
static int loading; 
static void bar(int at, const char *what) {
  int w, h; uint32_t *pg = gfx_page(&w, &h); if (!pg) return; if (!B || w != W || h != H) { free(B); B = malloc((size_t)w * h * 4); W = w; H = h; if (!B) return; } memset(B, 0, (size_t)W * H * 4);
  int pw = W < 760 ? 260 : 380, x = W - pw - W / 40, y = H / 24, ph = body.h * 2 + 34; char t[80]; snprintf(t, sizeof t, "%s", at >= 100 ? *what ? what : "Your mods are in" : "Loading your mods");
  box(x, y, pw, ph, 0x2B0A14, 226); box(x, y, 5, ph, PUR, 255); text(&body, x + 20, y + 8, pw - 90, t, INK, 255); if (at < 100) { char p[8]; snprintf(p, sizeof p, "%d%%", at); text(&body, x + pw - 16 - width(&body, p), y + 8, 60, p, INK, 255); } text(&body, x + 20, y + 10 + body.h, pw - 36, at < 100 ? what : "MADHOUSE", DIM, 255);
  box(x + 20, y + ph - 14, pw - 36, 5, 0x5A2038, 255); box(x + 20, y + ph - 14, (pw - 36) * (at > 100 ? 100 : at) / 100, 5, PUR, 255); memcpy(pg, B, (size_t)W * H * 4); gfx_show(1); }
/* 1: still at it */
static int load_bar(double t) { static double t0, done, next; static int shown, last = -1, cur; if (loading < 0) return 0; if (!t0) { t0 = t; loading = 1; } int at = ld_at; if (noload || menu_open || t - t0 > 90 || (at < 0 && t - t0 > 6)) { if (shown) gfx_show(0); loading = -1; return 0; }
  if (at >= 100 && !done) done = t; if (done && t - done > (at > 100 ? 7 : 3.5)) { if (shown) gfx_show(0); loading = -1; return 0; } if (at < 0) return 1; if (cur < at) cur += at - cur > 12 ? 4 : 1; if (cur > at) cur = at; if (cur != last || t > next) { last = cur; next = t + .5; bar(cur, ld_what); shown = 1; } return 1; }
static void ask(const char *a, const char *b, const char *c) { char t[120]; int n = snprintf(t, sizeof t, "%s %s %s\n", a, b, *c ? c : "-"); plat_put("files/ask.txt", t, (size_t)n); }
static mrow *late; static double lt;             /* leafing through a list tells the app only where it stops */
static void tell(void) { if (late) ask("set", late->key, late->o[late->cur].v); late = 0; }
static void change(int d) { if (sel >= T[tab].n_) return; mrow *r = &R[T[tab].at + sel]; if (r->kind == 'M' || r->kind == 'X') { r->cur = !r->cur; ask(r->kind == 'M' ? "mod" : "tech", r->key, r->cur ? "on" : "off"); } else if (r->kind == 'O') { if (late && late != r) tell(); r->cur = (r->cur + d + r->n) % r->n; late = r; lt = plat_now() + .35; } }
static void move(int d) { tell(); for (int i = sel + d; i >= 0 && i < T[tab].n_; i += d) if (pick(&R[T[tab].at + i])) { sel = i; return; } if (d < 0) top = 0; }
static void *run(void *u) {
  (void)u; me = pthread_self(); running = 1; uint32_t was = 0; double held = 0, rep = 0, drawn = 0; long mt = -2, ct = -2; int arm = 1, waits = 0; for (;;) { usleep(menu_open ? 16000 : loading > 0 ? 33000 : 60000); double t = plat_now(); { static double ck; if (t > ck) { ck = t + .5; long c = plat_mtime("files/display.txt"); if (c != ct) { ct = c; chord(); arm = 0; if (off && menu_open) { tell(); menu_open = 0; gfx_show(0); } } } } if (loading >= 0) load_bar(t); if (off) { if (loading < 0) usleep(300000); continue; }
    /* a menu nobody can see must never keep the controller */
    { static double op; static unsigned p0; if (!menu_open) op = 0; else if (!op) { op = t; p0 = gfx_passes(); } else if (t - op > 1.6 && gfx_passes() == p0) { op = 0; menu_open = 0; gfx_show(0); eng_log("menu: it can't be seen (%s), so the game has its controller back", gfx_why()); plat_notify("MADHOUSE's menu can't be drawn this time. Close the game and start it again. Until then, change settings in MADHOUSE itself."); continue; } }
    eng_pad p; if (plat_pad(&p)) { usleep(400000); continue; } uint32_t b = p.buttons, hit = b & ~was; was = b; int both = (b & want) == want && (!wtouch || p.touch || b & B_PAD); if (!both) { held = 0; arm = 1; } else if (!held) held = t;
    if (both && arm && t - held > .45) { arm = 0; if (menu_open) { tell(); menu_open = 0; gfx_show(0); continue; } if (plat_mtime("files/menu.txt") < 0) continue; load(); if (!nt) continue; menu_open = 1; mt = plat_mtime("files/menu.txt"); drawn = 0; waits = 0; }
    if (!menu_open) continue; if (held) continue;    /* the buttons that opened it aren't a choice yet */
    if (b & (B_UP | B_DOWN | B_LEFT | B_RIGHT)) { if (hit & (B_UP | B_DOWN | B_LEFT | B_RIGHT)) rep = t + .38; else if (t > rep) { rep = t + .11; hit |= b & (B_UP | B_DOWN | B_LEFT | B_RIGHT); } }
    if (hit & B_CIRCLE) { tell(); while (!plat_pad(&p) && p.buttons & B_CIRCLE) usleep(16000); menu_open = 0; gfx_show(0); continue; } int d = 0; if (hit & B_UP) { move(-1); d = 1; } if (hit & B_DOWN) { move(1); d = 1; } if (hit & (B_RIGHT | B_CROSS)) { change(1); d = 1; } if (hit & B_LEFT) { change(-1); d = 1; } if (hit & B_R1 && nt) { tell(); tab = (tab + 1) % nt; d = 1; } if (hit & B_L1 && nt) { tell(); tab = (tab + nt - 1) % nt; d = 1; }
    if (late && t > lt) tell(); long m = plat_mtime("files/menu.txt"); if (m != mt && !late) { mt = m; load(); d = 1; } if (d || t - drawn > 1) { if (draw()) { if (++waits > 400) { menu_open = 0; eng_log("menu: this game's picture can't be drawn on"); plat_notify("MADHOUSE's menu can't be drawn in this game. Use MADHOUSE on your phone instead."); } } else { drawn = t; waits = -1; } } }
  return 0;
}
void menu_start(void) { static int up; if (up++) return; pthread_t t; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 1 << 18); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED); pthread_create(&t, &a, run, 0); }

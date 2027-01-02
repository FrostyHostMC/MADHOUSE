/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* MADHOUSE's menu over the running game: hold L3 and R3. What it offers comes from the app (files/menu.txt), and what the player picks
 * goes back to it (files/ask.txt), so there is one place that decides. While it's open the game gets no buttons. */
#include "engine.h"
#include "gfx.h"
#include "menu_font.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
typedef struct { char kind, key[24], name[64]; int cur, n; struct { char v[16], l[28]; } o[12]; } mrow;
static mrow R[48]; static int nr, sel, top, W, H; static uint32_t *B; static char title[64]; volatile int menu_open;
static uint32_t over(uint32_t d, uint32_t c, int a) { /* c is 0xBBGGRR, a 0..255; the page is multiplied by its alpha */
  uint32_t k = 255 - a, r = 0; for (int i = 0; i < 24; i += 8) r |= ((((c >> i) & 255) * a + ((d >> i) & 255) * k + 127) / 255) << i; return r | (((uint32_t)a * 255 + (d >> 24) * k + 127) / 255) << 24; }
static void box(int x, int y, int w, int h, uint32_t c, int a) { for (int j = y < 0 ? 0 : y; j < y + h && j < H; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < W; i++) B[j * W + i] = over(B[j * W + i], c, a); }
static int text(const mfont *f, int x, int y, int max, const char *s, uint32_t c, int a) { int x0 = x; for (; *s; s++) { int g = (uint8_t)*s - 32; if (g < 0 || g > 94) g = '?' - 32; int w = f->w[g]; if (x + w > x0 + max) break; const uint8_t *p = f->px + f->at[g]; for (int j = 0; j < f->h; j++) for (int i = 0; i < w; i++) { int v = p[j * w + i]; if (v && y + j >= 0 && y + j < H && x + i < W) B[(y + j) * W + x + i] = over(B[(y + j) * W + x + i], c, v * a / 255); } x += w; } return x - x0; }
static int width(const mfont *f, const char *s) { int w = 0; for (; *s; s++) { int g = (uint8_t)*s - 32; w += f->w[g < 0 || g > 94 ? '?' - 32 : g]; } return w; }
static char *cut(char **p, char c) { char *s = *p; if (!s) return 0; char *e = strchr(s, c); if (e) { *e = 0; *p = e + 1; } else *p = 0; return s; }
static void load(void) {
  char *t = plat_get("files/menu.txt", 0), *p = t; int n = 0; if (!t) return; for (char *l; n < 48 && (l = cut(&p, '\n'));) { char *k = cut(&l, '|'); if (!k || !l) continue; mrow *r = &R[n]; memset(r, 0, sizeof *r); r->kind = *k; if (*k == 'T') { snprintf(title, sizeof title, "%s", l); continue; } if (*k == 'H' || *k == 'I') { snprintf(r->name, sizeof r->name, "%s", l); n++; continue; }
    char *a = cut(&l, '|'), *b = cut(&l, '|'), *c = cut(&l, '|'); if (!a || !b || !c) continue; snprintf(r->key, sizeof r->key, "%s", a); snprintf(r->name, sizeof r->name, "%s", b); if (*k == 'M') { r->cur = *c == '1'; n++; continue; } if (*k != 'O' || !l) continue;
    for (char *o; r->n < 12 && (o = cut(&l, ';'));) { char *v = cut(&o, '='); if (!v || !o) continue; snprintf(r->o[r->n].v, 16, "%s", v); snprintf(r->o[r->n].l, 28, "%s", o); if (!strcmp(v, c)) r->cur = r->n; r->n++; } if (r->n) n++; }
  free(t); nr = n; if (sel >= nr) sel = nr - 1; if (sel < 0) sel = 0; while (sel < nr && R[sel].kind != 'O' && R[sel].kind != 'M') sel++; if (sel >= nr) sel = 0;
}
#define INK 0xFFF4F7
#define DIM 0xD9AEBB
#define PUR 0xFF3474
static int draw(void) {
  int w, h; uint32_t *pg = gfx_page(&w, &h); if (!pg) return -1; if (!B || w != W || h != H) { free(B); B = malloc((size_t)w * h * 4); W = w; H = h; if (!B) return -1; } memset(B, 0, (size_t)W * H * 4);
  int pw = W < 620 ? W - 40 : 560, x = W < 620 ? 20 : 44, rh = body.h + 9, y0 = 30, hh = head.h + body.h + 22, rows = (H - y0 * 2 - hh - rh - 10) / rh, ph; if (rows > nr) rows = nr; if (rows < 1) rows = 1; ph = hh + rows * rh + rh + 14;
  box(x, y0, pw, ph, 0x2B0A14, 236); box(x, y0, 5, ph, PUR, 255); text(&head, x + 22, y0 + 8, pw - 130, "MADHOUSE", INK, 255); { char f[24]; int v = gfx_now(); if (v > 0) { snprintf(f, sizeof f, "%d FPS", v); text(&body, x + pw - 18 - width(&body, f), y0 + 20, 120, f, INK, 255); } } text(&body, x + 22, y0 + 8 + head.h, pw - 44, title, DIM, 255);
  if (sel < top) top = sel; if (sel >= top + rows) top = sel - rows + 1; if (top > 0 && top == sel && R[top - 1].kind == 'H') top--; if (top > nr - rows) top = nr - rows; if (top < 0) top = 0;
  for (int i = 0; i < rows; i++) { const mrow *r = &R[top + i]; int y = y0 + hh + i * rh, on = top + i == sel; if (r->kind == 'H') { text(&body, x + 22, y + 4, pw - 44, r->name, 0xFF8FB0, 255); continue; } if (on) box(x + 12, y, pw - 24, rh, PUR, 190); const char *v = r->kind == 'M' ? r->cur ? "On" : "Off" : r->kind == 'O' ? r->o[r->cur].l : ""; int vw = width(&body, v); text(&body, x + 24, y + 4, pw - 66 - vw - (on ? 30 : 0), r->name, r->kind == 'I' ? DIM : INK, 255);
    if (*v) { int vx = x + pw - 26 - vw; if (on && r->kind == 'O') { vx -= 14; text(&body, vx - 20, y + 4, 20, "<", INK, 255); text(&body, x + pw - 36, y + 4, 20, ">", INK, 255); } text(&body, vx, y + 4, vw + 4, v, on || r->cur ? INK : DIM, 255); } }
  if (rows < nr) { int bh = rows * rh, k = bh * rows / nr; box(x + pw - 6, y0 + hh + (bh - k) * top / (nr - rows), 3, k, INK, 120); } text(&body, x + 22, y0 + ph - rh, pw - 44, "D-pad: move and change    Circle: back to the game", DIM, 255);
  memcpy(pg, B, (size_t)W * H * 4); gfx_show(1); return 0;
}
static void ask(const char *a, const char *b, const char *c) { char t[120]; int n = snprintf(t, sizeof t, "%s %s %s\n", a, b, *c ? c : "-"); plat_put("files/ask.txt", t, (size_t)n); }
static void change(int d) { if (sel >= nr) return; mrow *r = &R[sel]; if (r->kind == 'M') { r->cur = !r->cur; ask("mod", r->key, r->cur ? "on" : "off"); } else if (r->kind == 'O') { r->cur = (r->cur + d + r->n) % r->n; ask("set", r->key, r->o[r->cur].v); } }
static void move(int d) { for (int i = sel + d; i >= 0 && i < nr; i += d) if (R[i].kind == 'O' || R[i].kind == 'M') { sel = i; return; } }
static void *run(void *u) {
  (void)u; uint32_t was = 0; double held = 0, rep = 0, drawn = 0; long mt = -2; int arm = 1, waits = 0; for (;;) { usleep(menu_open ? 16000 : 60000); eng_pad p; if (plat_pad(&p)) { usleep(400000); continue; } double t = plat_now(); uint32_t b = p.buttons, hit = b & ~was; was = b; int both = (b & (B_L3 | B_R3)) == (B_L3 | B_R3); if (!both) { held = 0; arm = 1; } else if (!held) held = t;
    if (both && arm && t - held > .45) { arm = 0; if (menu_open) { menu_open = 0; gfx_show(0); continue; } if (plat_mtime("files/menu.txt") < 0) continue; load(); if (!nr) continue; menu_open = 1; mt = plat_mtime("files/menu.txt"); drawn = 0; waits = 0; }
    if (!menu_open) continue; if (b & (B_UP | B_DOWN | B_LEFT | B_RIGHT)) { if (hit & (B_UP | B_DOWN | B_LEFT | B_RIGHT)) rep = t + .38; else if (t > rep) { rep = t + .11; hit |= b & (B_UP | B_DOWN | B_LEFT | B_RIGHT); } }
    if (hit & B_CIRCLE) { while (!plat_pad(&p) && p.buttons & B_CIRCLE) usleep(16000); menu_open = 0; gfx_show(0); continue; } int d = 0; if (hit & B_UP) { move(-1); d = 1; } if (hit & B_DOWN) { move(1); d = 1; } if (hit & (B_RIGHT | B_CROSS)) { change(1); d = 1; } if (hit & B_LEFT) { change(-1); d = 1; }
    long m = plat_mtime("files/menu.txt"); if (m != mt) { mt = m; load(); d = 1; } if (d || t - drawn > 1) { if (draw()) { if (++waits > 400) { menu_open = 0; eng_log("menu: this game's picture can't be drawn on"); plat_notify("MADHOUSE's menu can't be drawn in this game. Use it on your phone instead."); } } else { drawn = t; if (waits >= 0) { waits = -1; } } } }
  return 0;
}
void menu_start(void) { static int up; if (up++) return; pthread_t t; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 1 << 18); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED); pthread_create(&t, &a, run, 0); }

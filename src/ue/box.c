/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
#include "box.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdint.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif
typedef struct node { struct node *next; char *name, *d; size_t n; long gen; } node;
typedef struct frame { struct frame *next; size_t n, at; char type; char b[]; } frame;
static pthread_mutex_t L = PTHREAD_MUTEX_INITIALIZER;
static node *files; static long gen_ = 1; static frame *q, **qt = &q; static size_t queued; static int fd_ = -1, again, go_, no_;
static char *in_; static size_t in_n, in_cap;
#define MAXF (8u << 20)
static void norm(const char *in, char *o, size_t cap) { size_t n = 0; while (*in && n + 1 < cap) { if (*in == '/' && (!n || o[n - 1] == '/')) { in++; continue; } if (*in == '.' && in[1] == '/' && (!n || o[n - 1] == '/')) { in += 2; continue; } o[n++] = *in++; } while (n && o[n - 1] == '/') n--; o[n] = 0; if (!strcmp(o, ".")) *o = 0; }
static node *look(const char *name) { for (node *f = files; f; f = f->next) if (!strcasecmp(f->name, name)) return f; return 0; }   /* PC mods don't care about upper and lower case */
static int keep(const char *name, const void *d, size_t n) {     /* L held; 1 changed, 0 same, -1 no memory */
  node *f = look(name); if (f && f->n == n && !memcmp(f->d, d, n)) return 0; char *c = malloc(n + 1); if (!c) return -1; memcpy(c, d, n); c[n] = 0;
  if (!f) { f = calloc(1, sizeof *f); if (!f || !(f->name = strdup(name))) { free(f); free(c); return -1; } f->next = files; files = f; } free(f->d); f->d = c; f->n = n; f->gen = ++gen_; return 1;
}
static void lose(const char *name) { for (node **p = &files; *p; p = &(*p)->next) if (!strcasecmp((*p)->name, name)) { node *f = *p; *p = f->next; free(f->name); free(f->d); free(f); return; } }
static void post(char type, const char *name, const void *d, size_t n) {   /* L held */
  size_t l = strlen(name); if (queued > 16u << 20 || (type == 'L' && queued > 1u << 20)) return; frame *f = malloc(sizeof *f + 12 + l + n); if (!f) return;
  uint32_t h[3] = { (uint32_t)(uint8_t)type, (uint32_t)l, (uint32_t)n }; memcpy(f->b, h, 12); memcpy(f->b + 12, name, l); memcpy(f->b + 12 + l, d, n); f->n = 12 + l + n; f->at = 0; f->type = type; f->next = 0; *qt = f; qt = &f->next; queued += f->n;
}
char *plat_get(const char *rel, size_t *n) { char p[1100]; norm(rel, p, sizeof p); pthread_mutex_lock(&L); node *f = look(p); char *c = f ? malloc(f->n + 1) : 0; if (c) { memcpy(c, f->d, f->n + 1); if (n) *n = f->n; } pthread_mutex_unlock(&L); return c; }
int plat_put(const char *rel, const void *d, size_t n) { char p[1100]; norm(rel, p, sizeof p); if (!*p || n > MAXF) return -1; pthread_mutex_lock(&L); node *f = look(p); if (f) snprintf(p, sizeof p, "%s", f->name); int r = keep(p, d, n); if (r > 0) post('W', p, d, n); pthread_mutex_unlock(&L); return r < 0 ? -1 : 0; }
int plat_remove(const char *rel) { char p[1100]; norm(rel, p, sizeof p); pthread_mutex_lock(&L); node *f = look(p); if (f) { snprintf(p, sizeof p, "%s", f->name); post('X', p, "", 0); lose(p); } pthread_mutex_unlock(&L); if (!f) errno = ENOENT; return f ? 0 : -1; }
int plat_rename(const char *a, const char *b) { size_t n; char *d = plat_get(a, &n), p[1100], o[1100]; if (!d) { errno = ENOENT; return -1; } norm(a, p, sizeof p); norm(b, o, sizeof o); int r = 0; if (strcasecmp(p, o)) { r = plat_put(o, d, n); if (!r) r = plat_remove(p); } free(d); return r; }
int plat_list(const char *rel, void (*cb)(void *, const char *, int), void *u) {   /* the callback may do anything, so collect first */
  char p[1100]; norm(rel, p, sizeof p); size_t l = strlen(p); char *b = 0; size_t n = 0, cap = 0; int hit = !l; pthread_mutex_lock(&L);
  for (node *f = files; f; f = f->next) { const char *s = f->name; if (l) { if (strncasecmp(s, p, l) || s[l] != '/') continue; s += l + 1; } hit = 1; size_t k = strcspn(s, "/"); int dir = s[k] == '/', dup = 0;
    for (size_t i = 0; i < n; i += strlen(b + i + 1) + 2) dup |= strlen(b + i + 1) == k && !strncasecmp(b + i + 1, s, k); if (dup) continue;
    if (n + k + 2 > cap) { char *c = realloc(b, cap = (n + k + 2) * 2); if (!c) break; b = c; } b[n] = dir; memcpy(b + n + 1, s, k); b[n + 1 + k] = 0; n += k + 2; }
  pthread_mutex_unlock(&L); for (size_t i = 0; i < n; i += strlen(b + i + 1) + 2) cb(u, b + i + 1, b[i]); free(b); return hit ? 0 : -1;
}
long plat_mtime(const char *rel) { char p[1100]; norm(rel, p, sizeof p); pthread_mutex_lock(&L); node *f = look(p); long g = f ? f->gen : -1; pthread_mutex_unlock(&L); return g; }
void plat_log(const char *s, size_t n) { pthread_mutex_lock(&L); post('L', "", s, n); pthread_mutex_unlock(&L); }
void box_say(const char *s) { pthread_mutex_lock(&L); post('M', "", s, strlen(s)); pthread_mutex_unlock(&L); }

int box_pop(const char *s) { if (fd_ < 0 || !go_) return -1; pthread_mutex_lock(&L); post('P', "", s, strlen(s)); pthread_mutex_unlock(&L); return 0; }
static int all(int s, const char *b, size_t n) { while (n) { ssize_t k = send(s, b, n, MSG_NOSIGNAL); if (k < 0 && errno == EINTR) continue; if (k <= 0) return -1; b += k; n -= k; } return 0; }
static int dial(void) {
  struct sockaddr_in a; memset(&a, 0, sizeof a);
#ifdef __FreeBSD__
  a.sin_len = sizeof a;
#endif
  a.sin_family = AF_INET; a.sin_port = __builtin_bswap16(6660); a.sin_addr.s_addr = __builtin_bswap32(0x7F000001u);
  int s = socket(AF_INET, SOCK_STREAM, 0), one = 1; if (s < 0) return -errno; struct timeval in = { 0, 200000 }, out = { 10, 0 }; setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &out, sizeof out);
#ifdef SO_NOSIGPIPE
  setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);          /* a lost link must not end the game */
#endif
  (void)one; if (connect(s, (void *)&a, sizeof a)) { int e = errno; close(s); return -e; }
  char h[12] = ""; struct timeval w = { 5, 0 }; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &w, sizeof w); static const char hi[] = "PART /ue HTTP/1.0\r\n\r\n";
  size_t g = 0; if (all(s, hi, sizeof hi - 1)) { close(s); return -EPIPE; } while (g < 2) { ssize_t k = recv(s, h + g, 2 - g, 0); if (k <= 0) { close(s); return -EPROTO; } g += k; } if (memcmp(h, "OK", 2)) { close(s); return -EPROTO; }
  char m[40]; int n = snprintf(m, sizeof m, "%d %d", (int)getpid(), again); uint32_t f[3] = { 'H', 0, (uint32_t)n }; char b[60]; memcpy(b, f, 12); memcpy(b + 12, m, n); if (all(s, b, 12 + n)) { close(s); return -EPIPE; }
  setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &in, sizeof in); in_n = 0; return s;
}
static void hang(void) { if (fd_ >= 0) close(fd_); fd_ = -1; in_n = 0; pthread_mutex_lock(&L); if (q) q->at = 0; pthread_mutex_unlock(&L); }
/* a piece of the PC program, asked for on a line of its own: whoever touched it stands still until it's here */
static int door(const char *hi) {
  struct sockaddr_in a; memset(&a, 0, sizeof a);
#ifdef __FreeBSD__
  a.sin_len = sizeof a;
#endif
  a.sin_family = AF_INET; a.sin_port = __builtin_bswap16(6660); a.sin_addr.s_addr = __builtin_bswap32(0x7F000001u); int s = socket(AF_INET, SOCK_STREAM, 0), one = 1; if (s < 0) return -1; struct timeval w = { 5, 0 }; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &w, sizeof w); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &w, sizeof w);
#ifdef SO_NOSIGPIPE
  setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
  (void)one; char h[2]; size_t g = 0; if (connect(s, (void *)&a, sizeof a) || all(s, hi, strlen(hi))) { close(s); return -1; } while (g < 2) { ssize_t k = recv(s, h + g, 2 - g, 0); if (k <= 0) { close(s); return -1; } g += k; } if (memcmp(h, "OK", 2)) { close(s); return -1; } return s;
}
int plat_exe(uint32_t rva, void *to, uint32_t n) {
  static volatile int busy; static int s = -1, never; while (__sync_lock_test_and_set(&busy, 1)) usleep(100); int r = -1;
  for (int go = 0; go < 2 && r && !never; go++) { if (s < 0) s = door("PART /pc HTTP/1.0\r\n\r\n"); if (s < 0) { never = go; continue; } uint32_t q[2] = { rva, n }; size_t g = 0; if (!all(s, (char *)q, 8)) while (g < n) { ssize_t k = recv(s, (char *)to + g, n - g, 0); if (k <= 0) break; g += k; } if (g == n) r = 0; else { close(s); s = -1; } }
  __sync_lock_release(&busy); return r;
}
/* a crash may have stopped the game anywhere, even while it held our lock or asked for memory: use neither */
static const char *volatile nt_; static volatile size_t ntn; static const char *volatile nts;
void plat_note(const char *s, size_t n, const char *say) { nts = say; ntn = n; __sync_synchronize(); nt_ = s; for (int i = 0; i < 40 && nt_; i++) usleep(50000); }
static int note_out(void) { const char *s = nt_, *m = nts; if (!s) return 0; uint32_t h[3] = { 'L', 0, (uint32_t)ntn }; int r = all(fd_, (char *)h, 12) || all(fd_, s, ntn); if (!r && m && *m) { h[0] = 'M'; h[2] = (uint32_t)strlen(m); r = all(fd_, (char *)h, 12) || all(fd_, m, h[2]); } nt_ = 0; return r ? -1 : 0; }
static int turn(void) {                                    /* one step of the link: read what's there, send what's waiting */
  for (;;) { if (nt_ && note_out()) return -1; pthread_mutex_lock(&L); frame *f = q; pthread_mutex_unlock(&L); if (!f) break; if (all(fd_, f->b, f->n)) return -1; pthread_mutex_lock(&L); q = f->next; if (!q) qt = &q; queued -= f->n; pthread_mutex_unlock(&L); free(f); }
  if (in_cap - in_n < 65536) { char *c = realloc(in_, in_cap + (1 << 18)); if (!c) return -1; in_ = c; in_cap += 1 << 18; }
  ssize_t k = recv(fd_, in_ + in_n, in_cap - in_n, 0); if (!k) return -1; if (k < 0) return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR ? 0 : -1; in_n += k; size_t at = 0;
  while (in_n - at >= 12) { uint32_t h[3]; memcpy(h, in_ + at, 12); if (h[1] > 1000 || h[2] > MAXF) return -1; if (in_n - at - 12 < (size_t)h[1] + h[2]) break; char nm[1100]; memcpy(nm, in_ + at + 12, h[1]); nm[h[1]] = 0; const char *d = in_ + at + 12 + h[1];
    pthread_mutex_lock(&L); if (h[0] == 'F') keep(nm, d, h[2]); else if (h[0] == 'X') lose(nm); else if (h[0] == 'G') go_ = 1; else if (h[0] == 'N') no_ = 1; pthread_mutex_unlock(&L); at += 12 + h[1] + h[2]; }
  memmove(in_, in_ + at, in_n - at); in_n -= at; return 0;
}
int box_open(double wait) {
  int e = 0; for (double t = 0; t < wait; t += 0.5) { fd_ = dial(); if (fd_ >= 0) { for (int i = 0; i < 150 && !go_ && !no_; i++) if (turn()) break; if (no_) { hang(); return 1; } if (go_) { again = 1; return 0; } e = -EPROTO; hang(); } else { e = fd_; fd_ = -1; } usleep(500000); }
  return e ? e : -ETIMEDOUT;
}
static void *run(void *u) { (void)u; for (;;) { if (fd_ < 0) { sleep(3); fd_ = dial(); if (fd_ < 0) fd_ = -1; continue; } if (turn()) hang(); } return 0; }
void box_run(void) { pthread_t t; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 1 << 18); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED); pthread_create(&t, &a, run, 0); }

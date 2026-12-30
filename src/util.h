/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* MADHOUSE helpers: strings, files, JSON, HTTP. GPL-3.0-or-later */
#pragma once
#include <arpa/inet.h>
#include <ctype.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/param.h>
#include <sys/mount.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#ifndef __linux__
#include <sys/sysctl.h>
#endif
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#ifdef __linux__
#include <sys/vfs.h>
#endif
#define P 1024
/* The console's own memory pool is small: one big file doesn't fit in it. Anything from 4 MB up gets pages of its own. */
#ifndef BIG_
#define BIG_ (4u << 20)
#endif
#include <sys/mman.h>
#ifdef __linux__
#include <malloc.h>
#else
#include <malloc_np.h>
#endif
static struct { void *p; size_t n; } big_[256]; static pthread_mutex_t big_l = PTHREAD_MUTEX_INITIALIZER;
static size_t big_size(void *p, int take) { size_t n = 0; if (!p || ((uintptr_t)p & 4095)) return 0; pthread_mutex_lock(&big_l); for (int i = 0; i < 256; i++) if (big_[i].p == p) { n = big_[i].n; if (take) big_[i].p = 0; break; } pthread_mutex_unlock(&big_l); return n; }
static void *big_new(size_t n) {
  n = (n + 16383) & ~(size_t)16383; void *p = mmap(0, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0); if (p == MAP_FAILED || !p) return 0; int k = -1; pthread_mutex_lock(&big_l); for (int i = 0; i < 256; i++) if (!big_[i].p) { big_[k = i].p = p; big_[i].n = n; break; } pthread_mutex_unlock(&big_l); if (k < 0) { munmap(p, n); return 0; } return p;
}
static void big_free(void *p) { size_t n = big_size(p, 1); if (n) munmap(p, n); else free(p); }
static void *big_malloc(size_t n) { void *p = n >= BIG_ && n < (size_t)1 << 40 ? big_new(n) : 0; return p ? p : malloc(n); }
static void *big_calloc(size_t a, size_t b) { if (b && a > (size_t)-1 / b) return 0; void *p = a * b >= BIG_ && a * b < (size_t)1 << 40 ? big_new(a * b) : 0; return p ? p : calloc(a, b); }
static void *big_realloc(void *p, size_t n) { size_t o = big_size(p, 0); if (!o && n < BIG_) return realloc(p, n); if (o && n && n <= o && n > o / 4) return p; if (!o && p) o = malloc_usable_size(p); void *q = big_malloc(n); if (!q) return 0; if (p) { memcpy(q, p, o < n ? o : n); big_free(p); } return q; }
#define malloc big_malloc
#define calloc big_calloc
#define realloc big_realloc
#define free big_free
typedef struct { char *s; size_t n, cap; } sb;
static void sbn(sb *b, const char *s, size_t n) {
  if (b->n + n + 1 > b->cap) { size_t c = (b->n + n + 1) * 2 + 256; char *q = realloc(b->s, c); if (!q) return; b->s = q; b->cap = c; }
  memcpy(b->s + b->n, s, n); b->n += n; b->s[b->n] = 0;
}
static void sbs(sb *b, const char *s) { sbn(b, s, strlen(s)); }
__attribute__((format(printf, 2, 3))) static void sbf(sb *b, const char *f, ...) {
  char t[2048]; va_list a; va_start(a, f); int n = vsnprintf(t, sizeof t, f, a); va_end(a);
  if (n > 0) sbn(b, t, (size_t)n < sizeof t ? (size_t)n : sizeof t - 1);
}
static void sbj(sb *b, const char *s) {           /* a JSON string, quotes included */
  sbn(b, "\"", 1);
  for (; *s; s++) { uint8_t c = *s; if (c == '"' || c == '\\') { char e[2] = { '\\', (char)c }; sbn(b, e, 2); } else if (c < 32) sbf(b, "\\u%04x", c); else sbn(b, s, 1); }
  sbn(b, "\"", 1);
}
static void lower(char *s) { for (; *s; s++) *s = tolower((uint8_t)*s); }
static const char *base(const char *p) { const char *s = strrchr(p, '/'); return s ? s + 1 : p; }
static const char *ext(const char *p) { const char *b = base(p), *d = strrchr(b, '.'); return d ? d : ""; }
static uint32_t hashs(const char *s) { uint32_t h = 2166136261u; for (; *s; s++) { h ^= (uint8_t)*s; h *= 16777619u; } return h; }
/* is `e` one of the |-separated words in `set`? */
static int in(const char *e, const char *set) {
  size_t n = strlen(e); if (!n) return 0;
  for (const char *p = set; (p = strcasestr(p, e)); p++) if ((p == set || p[-1] == '|') && (p[n] == '|' || !p[n])) return 1;
  return 0;
}
static int isdir(const char *p) { struct stat s; return !stat(p, &s) && S_ISDIR(s.st_mode); }
static int isfile(const char *p) { struct stat s; return !stat(p, &s) && S_ISREG(s.st_mode); }
static int mkdirs(const char *path) {
  char t[P]; if (snprintf(t, sizeof t, "%s", path) >= (int)sizeof t) return -1;
  for (char *s = t + 1; *s; s++) if (*s == '/') { *s = 0; mkdir(t, 0777); *s = '/'; }
  if (mkdir(t, 0777) && errno != EEXIST) return -1;
  return 0;
}
static int mkparent(const char *f) { char t[P]; snprintf(t, sizeof t, "%s", f); char *s = strrchr(t, '/'); if (!s || s == t) return 0; *s = 0; return mkdirs(t); }
static void rmtree(const char *path) {            /* never follows links */
  struct stat s; if (lstat(path, &s)) return;
  if (S_ISDIR(s.st_mode)) {
    DIR *d = opendir(path); struct dirent *e; char t[P];
    if (d) { while ((e = readdir(d))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..") && snprintf(t, sizeof t, "%s/%s", path, e->d_name) < (int)sizeof t) rmtree(t); closedir(d); }
    rmdir(path);
  } else unlink(path);
}
typedef int (*walk_fn)(const char *full, const char *rel, off_t size, void *u);
static int walk(const char *root, const char *rel, int depth, walk_fn f, void *u) {
  char full[P], r2[P]; struct dirent *e; int rc = 0;
  if (depth > 40 || snprintf(full, sizeof full, "%s%s%s", root, *rel ? "/" : "", rel) >= (int)sizeof full) return 0;
  DIR *d = opendir(full); if (!d) return 0;
  while (!rc && (e = readdir(d))) {
    if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
    struct stat s;
    if (snprintf(r2, sizeof r2, "%s%s%s", rel, *rel ? "/" : "", e->d_name) >= (int)sizeof r2 || snprintf(full, sizeof full, "%s/%s", root, r2) >= (int)sizeof full || lstat(full, &s)) continue;
    if (S_ISDIR(s.st_mode)) rc = walk(root, r2, depth + 1, f, u);
    else if (S_ISREG(s.st_mode)) rc = f(full, r2, s.st_size, u);
  }
  closedir(d); return rc;
}
static int copyfile(const char *a, const char *b) {
  static __thread char *buf; if (!buf) buf = malloc(1 << 20);
  int i = open(a, O_RDONLY), o; ssize_t r = -1; if (i < 0 || !buf) { if (i >= 0) close(i); return -1; }
  if ((o = open(b, O_WRONLY | O_CREAT | O_TRUNC, 0777)) < 0) { close(i); return -1; }
  while ((r = read(i, buf, 1 << 20)) > 0) { for (ssize_t k = 0; k < r;) { ssize_t w = write(o, buf + k, r - k); if (w <= 0) { r = -1; goto out; } k += w; } }
out: close(i); if (close(o)) r = -1; if (r < 0) unlink(b); return r < 0 ? -1 : 0;
}
static char *slurp(const char *p, size_t max, size_t *len) {
  FILE *f = fopen(p, "rb"); if (!f) return 0;
  fseeko(f, 0, SEEK_END); off_t n = ftello(f); rewind(f);
  if (n < 0 || (size_t)n > max) { fclose(f); return 0; }
  char *b = malloc(n + 1); size_t r = b ? fread(b, 1, n, f) : 0; fclose(f);
  if (b) b[r] = 0; if (len) *len = r; return b;
}
static int spit(const char *p, const void *d, size_t n) {   /* whole file or nothing */
  char t[P]; snprintf(t, sizeof t, "%s.tmp", p); FILE *f = fopen(t, "wb"); if (!f) return -1;
  int bad = fwrite(d, 1, n, f) != n; bad |= fclose(f) != 0;
  if (bad || rename(t, p)) { unlink(t); return -1; } return 0;
}
static double sizegb(const char *p) { struct statfs s; return statfs(p, &s) ? -1 : (double)s.f_blocks * (double)s.f_bsize / 1e9; }
static double freegb(const char *p) { struct statfs s; return statfs(p, &s) ? -1 : (double)s.f_bavail * (double)s.f_bsize / 1e9; }

/* ---- tiny JSON tree ---- */
typedef struct J { char t; char *k, *s; double n; struct J *c, *next; } J;   /* t: o a s n b z */
static void jfree(J *j) { while (j) { J *x = j->next; jfree(j->c); free(j->k); free(j->s); free(j); j = x; } }
static const char *jws(const char *p) { while (*p == ' ' || *p == '\n' || *p == '\t' || *p == '\r') p++; return p; }
static char *jstr(const char **pp) {
  const char *p = *pp + 1; sb b = { 0 }; sbn(&b, "", 0);
  while (*p && *p != '"') {
    if (*p == '\\' && p[1]) {
      p++; unsigned u, lo;
      if (*p == 'u') {
        if (strnlen(p, 5) < 5 || sscanf(p + 1, "%4x", &u) != 1) break;
        p += 5; if (u >= 0xD800 && u < 0xDC00 && p[0] == '\\' && p[1] == 'u' && strnlen(p, 6) == 6 && sscanf(p + 2, "%4x", &lo) == 1) { u = 0x10000 + ((u - 0xD800) << 10) + (lo & 0x3FF); p += 6; }
        char o[4]; int n;
        if (u < 0x80) { o[0] = u ? u : ' '; n = 1; } else if (u < 0x800) { o[0] = 0xC0 | u >> 6; o[1] = 0x80 | (u & 63); n = 2; }
        else if (u < 0x10000) { o[0] = 0xE0 | u >> 12; o[1] = 0x80 | (u >> 6 & 63); o[2] = 0x80 | (u & 63); n = 3; }
        else { o[0] = 0xF0 | u >> 18; o[1] = 0x80 | (u >> 12 & 63); o[2] = 0x80 | (u >> 6 & 63); o[3] = 0x80 | (u & 63); n = 4; }
        sbn(&b, o, n); continue;
      }
      char c = *p == 'n' ? '\n' : *p == 't' ? '\t' : *p == 'r' || *p == 'b' || *p == 'f' ? ' ' : *p; sbn(&b, &c, 1); p++;
    } else { const char *q = p; while (*q && *q != '"' && *q != '\\') q++; sbn(&b, p, q - p); p = q; }
  }
  if (*p == '"') p++; *pp = p; return b.s;
}
static J *jval(const char **pp, int d) {
  const char *p = jws(*pp); J *j = calloc(1, sizeof *j); if (!j) return 0;
  if (d > 60) { jfree(j); return 0; }
  if (*p == '{' || *p == '[') {
    char end = *p == '{' ? '}' : ']'; j->t = *p == '{' ? 'o' : 'a'; J **tail = &j->c; p = jws(p + 1);
    while (*p && *p != end) {
      char *k = 0; if (j->t == 'o') { if (*p != '"') goto bad; k = jstr(&p); p = jws(p); if (*p != ':') { free(k); goto bad; } p++; }
      J *v = jval(&p, d + 1); if (!v) { free(k); goto bad; } v->k = k; *tail = v; tail = &v->next; p = jws(p); if (*p == ',') p = jws(p + 1); else if (*p != end) goto bad;
    }
    if (!*p) goto bad; p++;
  } else if (*p == '"') { j->t = 's'; j->s = jstr(&p); }
  else if (*p == '-' || isdigit((uint8_t)*p)) { char *e; j->t = 'n'; j->n = strtod(p, &e); p = e; }
  else if (!strncmp(p, "true", 4)) { j->t = 'b'; j->n = 1; p += 4; } else if (!strncmp(p, "false", 5)) { j->t = 'b'; p += 5; }
  else if (!strncmp(p, "null", 4)) { j->t = 'z'; p += 4; } else goto bad;
  *pp = p; return j;
bad: jfree(j); return 0;
}
static J *jparse(const char *s) { return s ? jval(&s, 0) : 0; }
static J *jg(J *j, const char *k) { if (j) for (J *c = j->c; c; c = c->next) if (c->k && !strcmp(c->k, k)) return c; return 0; }
static const char *js(J *j, const char *k) { J *v = jg(j, k); return v && v->t == 's' && v->s ? v->s : ""; }
static double jnum(J *j, const char *k) { J *v = jg(j, k); return v ? (v->t == 's' ? atof(v->s) : v->n) : 0; }

/* ---- plain HTTP to a service on this console ---- */
static char *local_post(int port, const char *path, const char *body) {
  struct sockaddr_in a; memset(&a, 0, sizeof a); struct timeval tv = { 8, 0 }; sb r = { 0 }; char h[512], b[8192]; ssize_t k;
  int s = socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return 0;
  setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
  a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (connect(s, (void *)&a, sizeof a)) { close(s); return 0; }
  int n = snprintf(h, sizeof h, "POST %s HTTP/1.1\r\nHost: 127.0.0.1:%d\r\nContent-Type: application/json\r\nX-Madhouse: 1\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n", path, port, strlen(body));
  if (write(s, h, n) != n || write(s, body, strlen(body)) < 0) { close(s); return 0; }
  while (r.n < (16u << 20)) {
    if ((k = read(s, b, sizeof b)) <= 0) break;
    sbn(&r, b, k);
    char *e = strstr(r.s, "\r\n\r\n"), *c = e ? strcasestr(r.s, "\r\nContent-Length:") : 0;
    if (c && c < e && r.n >= (size_t)(e + 4 - r.s) + strtoul(c + 17, 0, 10)) break;
  }
  close(s); char *e = r.s ? strstr(r.s, "\r\n\r\n") : 0; if (!e) { free(r.s); return 0; }
  char *te = strcasestr(r.s, "\r\nTransfer-Encoding: chunked"); sb o = { 0 }; sbn(&o, "", 0);
  if (te && te < e) { char *p = e + 4; for (;;) { char *q; size_t z = strtoul(p, &q, 16); if (!z || !(q = strstr(q, "\r\n")) || (size_t)(r.s + r.n - q - 2) < z) break; sbn(&o, q + 2, z); p = q + 2 + z + 2; if (p >= r.s + r.n) break; } }
  else sbs(&o, e + 4);
  free(r.s); return o.s;
}
/* SHA-256, to check a downloaded update */
static void sha256_hex(const uint8_t *d, size_t n, char out[65]) {
  static const uint32_t K[64] = { 0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
  uint32_t h[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 }, w[64]; uint8_t t[128] = { 0 }; size_t full = n / 64 * 64, r = n - full, tn = r < 56 ? 64 : 128; memcpy(t, d + full, r); t[r] = 0x80; for (int i = 0; i < 8; i++) t[tn - 1 - i] = (uint8_t)((uint64_t)n * 8 >> 8 * i);
#define RR(x, k) ((x) >> (k) | (x) << (32 - (k)))
  for (size_t at = 0; at < full + tn; at += 64) { const uint8_t *p = at < full ? d + at : t + (at - full); for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4 * i] << 24 | p[4 * i + 1] << 16 | p[4 * i + 2] << 8 | p[4 * i + 3]; for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (RR(w[i - 15], 7) ^ RR(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (RR(w[i - 2], 17) ^ RR(w[i - 2], 19) ^ w[i - 2] >> 10);
    uint32_t s[8]; memcpy(s, h, 32); for (int i = 0; i < 64; i++) { uint32_t a = s[7] + (RR(s[4], 6) ^ RR(s[4], 11) ^ RR(s[4], 25)) + ((s[4] & s[5]) ^ (~s[4] & s[6])) + K[i] + w[i], b = (RR(s[0], 2) ^ RR(s[0], 13) ^ RR(s[0], 22)) + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2])); memmove(s + 1, s, 28); s[4] += a; s[0] = a + b; } for (int i = 0; i < 8; i++) h[i] += s[i]; }
#undef RR
  for (int i = 0; i < 8; i++) sprintf(out + 8 * i, "%08x", h[i]);
}

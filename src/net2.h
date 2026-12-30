/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* A second way to the internet, for when the console's own can't find a site: many people run a DNS that blocks more than they
 * know. The address is asked from public name servers over HTTPS (then plainly), and the site's certificate is checked as usual.
 * Only used after the console's own way failed, and only for the site that was wanted. */
#pragma once
#include <netdb.h>
#include <poll.h>
#include <arpa/inet.h>
#pragma push_macro("P")
#undef P
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>
#pragma pop_macro("P")
typedef struct { int fd; mbedtls_ssl_context s; mbedtls_ssl_config c; mbedtls_x509_crt ca; char b[16384]; int n, at; } n2;
static int n2_port = 443, n2_dnsport = 53; static const char *n2_doh[2][2] = { { "1.1.1.1", "one.one.one.one" }, { "8.8.8.8", "dns.google" } };
#ifdef MOCK
#include <sys/random.h>
static void mbedtls_x509_crt_parse_file_(mbedtls_x509_crt *c, const char *f) { size_t n; char *t = slurp(f, 65536, &n); if (t) mbedtls_x509_crt_parse(c, (const unsigned char *)t, n + 1); free(t); }
static int n2_rng(void *u, unsigned char *o, size_t n) { (void)u; return getrandom(o, n, 0) == (ssize_t)n ? 0 : -1; }
#else
static int n2_rng(void *u, unsigned char *o, size_t n) { (void)u; arc4random_buf(o, n); return 0; }
#endif
static int n2_wait(int fd, int w, int ms) { struct pollfd p = { fd, w ? POLLOUT : POLLIN, 0 }; int r; do r = poll(&p, 1, ms); while (r < 0 && errno == EINTR); return r > 0 ? 0 : -1; }
static int n2_quiet = -1;   /* the one connection that may stay silent for long */
static int n2_tx(void *u, const unsigned char *b, size_t n) { int fd = *(int *)u; for (;;) { ssize_t k = send(fd, b, n, 0); if (k >= 0) return (int)k; if (errno == EINTR) continue; if ((errno != EAGAIN && errno != EWOULDBLOCK) || n2_wait(fd, 1, 20000)) return -1; } }
static int n2_rx(void *u, unsigned char *b, size_t n) { int fd = *(int *)u; for (;;) { ssize_t k = recv(fd, b, n, 0); if (k >= 0) return (int)k; if (errno == EINTR) continue; if ((errno != EAGAIN && errno != EWOULDBLOCK) || n2_wait(fd, 0, n2_quiet == fd ? 90000 : 30000)) return -1; } }
static void n2_close(n2 *t) { if (!t) return; if (t->fd >= 0) { mbedtls_ssl_close_notify(&t->s); close(t->fd); } mbedtls_ssl_free(&t->s); mbedtls_ssl_config_free(&t->c); mbedtls_x509_crt_free(&t->ca); free(t); }
static n2 *n2_open(const char *ip4, const char *host, char *err, size_t en) {
  n2 *t = calloc(1, sizeof *t); if (!t) return 0; t->fd = -1; mbedtls_ssl_init(&t->s); mbedtls_ssl_config_init(&t->c); mbedtls_x509_crt_init(&t->ca);
  for (size_t i = 0; i < sizeof ROOTS / sizeof *ROOTS; i++) mbedtls_x509_crt_parse(&t->ca, (const unsigned char *)ROOTS[i], strlen(ROOTS[i]) + 1);
#ifdef MOCK
  if (getenv("NET2CA")) mbedtls_x509_crt_parse_file_(&t->ca, getenv("NET2CA"));
#endif
  struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(n2_port); if (inet_pton(AF_INET, ip4, &a.sin_addr) != 1 || (t->fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) goto bad;
#ifdef SO_NOSIGPIPE
  { int one = 1; setsockopt(t->fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one); }
#endif
  fcntl(t->fd, F_SETFL, fcntl(t->fd, F_GETFL, 0) | O_NONBLOCK); if (connect(t->fd, (void *)&a, sizeof a) && errno != EINPROGRESS) { snprintf(err, en, "no way to the site"); goto bad; } { int e = 0; socklen_t l = sizeof e; if (n2_wait(t->fd, 1, 8000) || getsockopt(t->fd, SOL_SOCKET, SO_ERROR, &e, &l) || e) { snprintf(err, en, "the site doesn't answer"); goto bad; } }
  if (mbedtls_ssl_config_defaults(&t->c, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT)) goto bad; mbedtls_ssl_conf_rng(&t->c, n2_rng, 0); mbedtls_ssl_conf_ca_chain(&t->c, &t->ca, 0); mbedtls_ssl_conf_authmode(&t->c, MBEDTLS_SSL_VERIFY_REQUIRED);
  if (mbedtls_ssl_setup(&t->s, &t->c) || mbedtls_ssl_set_hostname(&t->s, host)) goto bad; mbedtls_ssl_set_bio(&t->s, &t->fd, n2_tx, n2_rx, 0); int r = mbedtls_ssl_handshake(&t->s);
  if (r) { uint32_t v = mbedtls_ssl_get_verify_result(&t->s); if (v && v != 0xFFFFFFFFu && v & (MBEDTLS_X509_BADCERT_EXPIRED | MBEDTLS_X509_BADCERT_FUTURE)) snprintf(err, en, "the site's certificate doesn't fit the PS5's date. Check the date"); else if (v && v != 0xFFFFFFFFu) snprintf(err, en, "something answered in the site's place (certificate)"); else snprintf(err, en, "the secure connection failed (-0x%x)", -r); goto bad; }
  return t;
bad: if (!*err) snprintf(err, en, "the connection didn't start"); n2_close(t); return 0;
}
static int n2_write(n2 *t, const char *b, size_t n) { while (n) { int k = mbedtls_ssl_write(&t->s, (const unsigned char *)b, n); if (k == MBEDTLS_ERR_SSL_WANT_WRITE || k == MBEDTLS_ERR_SSL_WANT_READ) continue; if (k <= 0) return -1; b += k; n -= k; } return 0; }
static int n2_more(n2 *t) { t->at = 0; int k; do k = mbedtls_ssl_read(&t->s, (unsigned char *)t->b, sizeof t->b); while (k == MBEDTLS_ERR_SSL_WANT_READ || k == MBEDTLS_ERR_SSL_WANT_WRITE); if (k == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY) k = 0; t->n = k > 0 ? k : 0; return k; }
static int n2_read(n2 *t, char *o, int cap) { if (t->at >= t->n) { int k = n2_more(t); if (k <= 0) return k; } int k = t->n - t->at; if (k > cap) k = cap; memcpy(o, t->b + t->at, k); t->at += k; return k; }
static int n2_line(n2 *t, char *o, int cap) { int n = 0; for (;;) { char c; if (n2_read(t, &c, 1) <= 0) return -1; if (c == '\n') break; if (c != '\r' && n < cap - 1) o[n++] = c; } o[n] = 0; return n; }
/* one request; body goes to sink. Gives the status, or -1. to: where it was sent on to */
typedef int (*n2_sink)(void *u, const char *d, int n, double all);
static int n2_ask(const char *ip4, const char *host, const char *path, const char *post, const char *more, char *to, size_t tn, n2_sink sink, void *u, char *err, size_t en) {
  *err = 0; n2 *t = n2_open(ip4, host, err, en); if (!t) return -1; if (strstr(path, "-c/json")) n2_quiet = t->fd; else if (n2_quiet == t->fd) n2_quiet = -1; sb q = { 0 }; int st = -1, ch = 0; double len = -1; char l[4096]; if (to) *to = 0;
  sbf(&q, "%s %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: MADHOUSE/" MH_VERSION "\r\nAccept: */*\r\nConnection: close\r\n%s", post ? "POST" : "GET", path, host, more ? more : ""); if (post) sbf(&q, "Content-Type: application/json\r\nContent-Length: %zu\r\n", strlen(post)); sbs(&q, "\r\n"); if (post) sbs(&q, post);
  int bad = n2_write(t, q.s, q.n); free(q.s); if (bad || n2_line(t, l, sizeof l) < 0 || sscanf(l, "HTTP/%*s %d", &st) != 1) { snprintf(err, en, "the site didn't answer"); n2_close(t); return -1; }
  while (n2_line(t, l, sizeof l) > 0) { if (!strncasecmp(l, "Content-Length:", 15)) len = atof(l + 15); else if (!strncasecmp(l, "Transfer-Encoding:", 18) && strcasestr(l, "chunked")) ch = 1; else if (!strncasecmp(l, "Location:", 9) && to) { char *v = l + 9; while (*v == ' ') v++; snprintf(to, tn, "%s", v); } }
  if (st == 200) { char *b = malloc(16384); double left = len; int k = b ? 0 : -1; if (ch) { while (!k) { if (n2_line(t, l, sizeof l) < 0) { k = -1; break; } long z = strtol(l, 0, 16); if (z < 0) k = -1; if (z <= 0) break; while (z > 0) { int g = n2_read(t, b, z > 16384 ? 16384 : (int)z); if (g <= 0 || sink(u, b, g, len)) { k = -1; break; } z -= g; } if (!k && n2_line(t, l, sizeof l) < 0) k = -1; } }
    else for (;;) { if (len >= 0 && left <= 0) break; int g = n2_read(t, b, len >= 0 && left < 16384 ? (int)left : 16384); if (g < 0 || (g == 0 && len >= 0)) { k = -1; break; } if (!g) break; if (sink(u, b, g, len)) { k = -1; break; } left -= g; }
    free(b); if (k) { snprintf(err, en, "the download stopped early"); st = -1; } }
  n2_close(t); return st;
}
static int n2_memsink(void *u, const char *d, int n, double all) { (void)all; sb *b = u; if (b->n > (1u << 20)) return -1; sbn(b, d, n); return 0; }
static int n2_ipok(const char *s) { struct in_addr a; if (inet_pton(AF_INET, s, &a) != 1) return 0; uint32_t v = ntohl(a.s_addr); if (n2_port != 443) return 1; return v >> 24 != 0 && v >> 24 != 127 && v >> 24 != 10 && v >> 16 != 0xC0A8 && v >> 20 != 0xAC1 && v >> 28 < 14; }   /* a blocker's "nowhere" isn't an answer */
static int n2_udp(const char *server, const char *host, char *o) {
  uint8_t q[512], r[1500]; int n = 12, s = socket(AF_INET, SOCK_DGRAM, 0), ok = -1; if (s < 0) return -1; memset(q, 0, 12); n2_rng(0, q, 2); q[2] = 1; q[5] = 1; for (const char *p = host; *p;) { size_t l = strcspn(p, "."); if (!l || l > 63 || n + l > 300) goto end; q[n++] = l; memcpy(q + n, p, l); n += l; p += l; if (*p) p++; } q[n++] = 0; q[n++] = 0; q[n++] = 1; q[n++] = 0; q[n++] = 1;
  struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(n2_dnsport); inet_pton(AF_INET, server, &a.sin_addr); if (connect(s, (void *)&a, sizeof a)) goto end;
  for (int i = 0; i < 2 && ok; i++) { if (send(s, q, n, 0) != n || n2_wait(s, 0, 2500)) continue; int k = (int)recv(s, r, sizeof r, 0); if (k < 12 || r[0] != q[0] || r[1] != q[1] || (r[3] & 15)) continue; int c = r[6] << 8 | r[7], p = 12; while (p < k && r[p]) p += r[p] + 1; p += 5;
    for (; c-- && p + 12 <= k;) { while (p < k && r[p] && r[p] < 192) p += r[p] + 1; if (p < k && r[p] >= 192) p += 2; else p++; if (p + 10 > k) break; int ty = r[p] << 8 | r[p + 1], l = r[p + 8] << 8 | r[p + 9]; p += 10; if (ty == 1 && l == 4 && p + 4 <= k) { snprintf(o, 16, "%u.%u.%u.%u", r[p], r[p + 1], r[p + 2], r[p + 3]); if (n2_ipok(o)) { ok = 0; break; } } p += l; } }
end: close(s); return ok;
}
static int n2_find(const char *host, char *o) {   /* a site's address; kept for ten minutes */
  static struct { char h[100], a[16]; time_t t; } K_[16]; static int at; static pthread_mutex_t kl = PTHREAD_MUTEX_INITIALIZER; int hit = 0; pthread_mutex_lock(&kl); for (int i = 0; i < 16; i++) if (!strcmp(K_[i].h, host) && time(0) - K_[i].t < 600) { strcpy(o, K_[i].a); hit = 1; } pthread_mutex_unlock(&kl); if (hit) return 0;
  if (strspn(host, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-") != strlen(host) || strlen(host) > 99) return -1; int ok = -1; char e[200], p[200];
  for (int i = 0; i < 2 && ok; i++) { sb b = { 0 }; snprintf(p, sizeof p, i ? "/resolve?name=%s&type=A" : "/dns-query?name=%s&type=A", host); int st = n2_ask(n2_doh[i][0], n2_doh[i][1], p, 0, "Accept: application/dns-json\r\n", 0, 0, n2_memsink, &b, e, sizeof e); if (st == 200 && b.n) { sbn(&b, "", 1); J *j = jparse(b.s), *l = jg(j, "Answer"); for (J *x = l ? l->c : 0; x && ok; x = x->next) if (jnum(x, "type") == 1 && n2_ipok(js(x, "data"))) { snprintf(o, 16, "%s", js(x, "data")); ok = 0; } jfree(j); } free(b.s); }
  static const char *U[] = { "1.1.1.1", "9.9.9.9", "8.8.8.8" }; for (int i = 0; i < 3 && ok; i++) ok = n2_udp(n2_port == 443 ? U[i] : "127.0.0.1", host, o);
  if (!ok) { pthread_mutex_lock(&kl); strcpy(K_[at].h, host); strcpy(K_[at].a, o); K_[at].t = time(0); at = (at + 1) & 15; pthread_mutex_unlock(&kl); } return ok;
}
typedef struct { sb *mem; FILE *f; double got, want; time_t last; } n2_out;
static int n2_outsink(void *u, const char *d, int n, double all) { n2_out *o = u; o->got += n; if (o->f && fwrite(d, 1, n, o->f) != (size_t)n) return -1; if (o->mem) { if (o->mem->n > (16u << 20)) return -1; sbn(o->mem, d, n); } if (o->f && time(0) != o->last) { double w = o->want > 0 ? o->want : all; o->last = time(0); job(w > 0 ? (int)(o->got * 100 / w) : -1, "Downloading: %.0f MB", o->got / 1e6); } return 0; }
static int n2_fetch(const char *url, const char *post, sb *mem, const char *file, double want, char *err, size_t en) {
  char u[2100], to[2100], a[16], host[100]; snprintf(u, sizeof u, "%s", url);
  for (int hop = 0; hop < 6; hop++) { if (strncmp(u, "https://", 8)) { snprintf(err, en, "that link isn't a secure one"); return -1; } char *h = u + 8, *p = h + strcspn(h, "/?#"); if ((size_t)(p - h) >= sizeof host) return -1; snprintf(host, sizeof host, "%.*s", (int)(p - h), h); char path[2100]; snprintf(path, sizeof path, "%s%s", *p == '/' ? "" : "/", p); path[strcspn(path, "#")] = 0;
    if (n2_find(host, a)) { snprintf(err, en, "no internet, or the network blocks every way to look up %s", host); return -1; } n2_out o = { mem, 0, 0, want, 0 }; size_t mn = mem ? mem->n : 0; if (file && !(o.f = fopen(file, "wb"))) { snprintf(err, en, "couldn't save the download"); return -1; }
    int st = n2_ask(a, host, path, post, post ? "Application-Name: MADHOUSE\r\nApplication-Version: " MH_VERSION "\r\n" : 0, to, sizeof to, n2_outsink, &o, err, en); int w = o.f ? fclose(o.f) : 0; if (st == 200 && !w) return 0; if (mem) mem->n = mn;
    if (st >= 300 && st < 400 && *to) { if (*to == '/') { char z[2100]; snprintf(z, sizeof z, "https://%s%.1900s", host, to); snprintf(u, sizeof u, "%s", z); } else snprintf(u, sizeof u, "%s", to); post = 0; continue; }
    if (st > 0) snprintf(err, en, "the site answered with error %d", st); return -1; }
  snprintf(err, en, "the site keeps sending us around"); return -1;
}

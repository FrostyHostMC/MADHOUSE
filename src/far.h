/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Playing and modding from a phone or PC, at home and away, without an account.
 * MADHOUSE Link (link/) runs beside MADHOUSE as its own program and holds the direct, encrypted connections. At home the page asks
 * for one itself. Away from home, the player's link carries a secret key; the phone and the PS5 use it to pass each other two
 * encrypted notes (how to reach each other) through free public message services that can't read them. Several are used at once, since
 * networks and ad blockers block one or another: any that works on both sides is enough. After that nothing
 * goes through anyone else. Without the key nobody can ask this console for anything. */
#pragma once
#include <mbedtls/gcm.h>
#include <mbedtls/base64.h>
#define LK_PORT 6659
#define LK_VER "1"
#define FAR_ON HOME "/far.on"
#define FAR_KEY HOME "/far.key"
#define FAR_PAGE "https://frostyhostmc.github.io/MADHOUSE/go/#"
static const char *const FAR_RELAY[] = { "ntfy.sh", "ntfy.envs.net", "ntfy.adminforge.de", "ntfy.hostux.net" };
#define FAR_NR 4
static volatile int far_on_[FAR_NR]; static int far_any(void) { for (int i = 0; i < FAR_NR; i++) if (far_on_[i]) return 1; return 0; }
static pthread_mutex_t FAL = PTHREAD_MUTEX_INITIALIZER, FAS = PTHREAD_MUTEX_INITIALIZER; static char far_err[200]; static volatile int far_ok, far_busy, far_gen; static volatile time_t far_seen;
static void far_say(const char *f, ...) { va_list a; va_start(a, f); pthread_mutex_lock(&FAL); vsnprintf(far_err, sizeof far_err, f, a); pthread_mutex_unlock(&FAL); va_end(a); }
/* a request to the helper on this console; the answer's body, or 0 */
static char *lk_ask(const char *how, const char *path, const char *body, size_t bl, int *code) {
  struct sockaddr_in a; memset(&a, 0, sizeof a); struct timeval tv = { 25, 0 }; *code = 0; a.sin_family = AF_INET; a.sin_port = htons(LK_PORT); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); int s = socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return 0; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
  char h[900], b[8192]; sb r = { 0 }; ssize_t k; int n = snprintf(h, sizeof h, "%s %s HTTP/1.0\r\nX-Madhouse: 1\r\nContent-Length: %zu\r\n\r\n", how, path, bl); if (connect(s, (void *)&a, sizeof a) || write(s, h, n) != n || (bl && write(s, body, bl) != (ssize_t)bl)) { close(s); return 0; }
  while (r.n < (1u << 20) && (k = read(s, b, sizeof b)) > 0) sbn(&r, b, k); close(s); if (!r.s) return 0; sbn(&r, "", 1); r.n--; sscanf(r.s, "HTTP/%*s %d", code); char *e = strstr(r.s, "\r\n\r\n"); if (!e) { free(r.s); return 0; } memmove(r.s, e + 4, strlen(e + 4) + 1); return r.s;
}
static int lk_ver(char *v, size_t n) { int c; char *t = lk_ask("GET", "/info", 0, 0, &c); J *j = t ? jparse(t) : 0; snprintf(v, n, "%s", js(j, "v")); jfree(j); free(t); return *v != 0; }
static void lk_set(void) {
  char q[300], a[16], b[16]; int c; snprintf(q, sizeof q, "/set?far=%d", isfile(FAR_ON)); int one = !n2_find("stun.cloudflare.com", a), two = !n2_find("stun.l.google.com", b); if (one || two) { strcat(q, "&stun="); if (one) { strcat(q, a); strcat(q, ":3478"); } if (two) { if (one) strcat(q, ","); strcat(q, b); strcat(q, ":19302"); } } free(lk_ask("POST", q, 0, 0, &c));
}
/* the helper runs, in this version. 0 when it does */
static int lk_need(void) {
  char v[32]; int c, r = -1; pthread_mutex_lock(&FAS); if (lk_ver(v, sizeof v)) { if (!strcmp(v, LK_VER)) { r = 0; goto out; } free(lk_ask("POST", "/quit", 0, 0, &c)); for (int i = 0; i < 30 && lk_ver(v, sizeof v); i++) usleep(300000); }
#ifdef MOCK
  if (getenv("MHLINK") && system(getenv("MHLINK"))) goto out;
#else
  size_t n = 0; uint8_t *d = unxz(a_link_elf, link_elf_len, &n); int bad = !d || up_start(d, n); free(d); if (bad) { far_say("The part that connects your phone didn't start: no ELF loader answers on this console."); goto out; }
#endif
  for (int i = 0; i < 60 && running; i++) { usleep(300000); if (lk_ver(v, sizeof v)) { lk_set(); far_say(""); r = 0; goto out; } } far_say("The part that connects your phone was started but doesn't answer. Restart the PS5 and try again.");
out: pthread_mutex_unlock(&FAS); return r;
}
/* ---- away from home */
static int far_key(char *o) { char *t = slurp(FAR_KEY, 100, 0); int ok = 0; if (t) { t[strcspn(t, "\r\n")] = 0; ok = strlen(t) == 22 && strspn(t, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_") == 22; if (ok) strcpy(o, t); } free(t); return ok; }
static int far_newkey(void) { uint8_t r[16]; char b[40]; size_t n; if (n2_rng(0, r, 16) || mbedtls_base64_encode((unsigned char *)b, sizeof b, &n, r, 16)) return -1; b[22] = 0; for (char *c = b; *c; c++) *c = *c == '+' ? '-' : *c == '/' ? '_' : *c; far_gen++; int bad = spit(FAR_KEY, b, 22); chmod(FAR_KEY, 0600); return bad; }
static void far_names(const char *key, char room[33], uint8_t aes[32]) { char t[80], h[65]; int n = snprintf(t, sizeof t, "madhouse-room:%s", key); sha256_hex((uint8_t *)t, n, h); snprintf(room, 33, "%.32s", h); n = snprintf(t, sizeof t, "madhouse-key:%s", key); sha256_hex((uint8_t *)t, n, h); for (int i = 0; i < 32; i++) { unsigned v; sscanf(h + 2 * i, "%2x", &v); aes[i] = v; } }
static char *far_open(const uint8_t *k, const char *b64) {
  size_t n = strlen(b64), m = 0; uint8_t *d = malloc(n + 1); char *o = 0; if (!d || mbedtls_base64_decode(d, n, &m, (const uint8_t *)b64, n) || m < 29) { free(d); return 0; } mbedtls_gcm_context g; mbedtls_gcm_init(&g); o = calloc(1, m);
  if (!o || mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, k, 256) || mbedtls_gcm_auth_decrypt(&g, m - 28, d, 12, (const uint8_t *)"mh1c", 4, d + m - 16, 16, d + 12, (uint8_t *)o)) { free(o); o = 0; } mbedtls_gcm_free(&g); free(d); return o;
}
static char *far_seal(const uint8_t *k, const char *t) {
  size_t n = strlen(t), z = 0; uint8_t *d = malloc(n + 28); char *o = malloc((n + 28) * 4 / 3 + 8); mbedtls_gcm_context g; mbedtls_gcm_init(&g); int bad = !d || !o || n2_rng(0, d, 12) || mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, k, 256) || mbedtls_gcm_crypt_and_tag(&g, MBEDTLS_GCM_ENCRYPT, n, d, 12, (const uint8_t *)"mh1p", 4, (const uint8_t *)t, d + 12, 16, d + 12 + n) || mbedtls_base64_encode((uint8_t *)o, (n + 28) * 4 / 3 + 8, &z, d, n + 28); mbedtls_gcm_free(&g); free(d); if (bad) { free(o); return 0; } o[z] = 0; return o;
}
typedef struct { char room[33]; uint8_t k[32]; char *msg; int via; } far_note;
/* the same note comes through several services: the first one counts */
static int far_twice(const char *id) { static char was[16][40]; static int at; int r = 0; pthread_mutex_lock(&FAL); for (int i = 0; i < 16; i++) r |= !strcmp(was[i], id); if (!r) snprintf(was[at++ & 15], 40, "%s", id); pthread_mutex_unlock(&FAL); return r; }
static int far_drop(void *u, const char *d, int n, double all) { (void)u; (void)d; (void)n; (void)all; return 0; }
static void *far_reply(void *u) {   /* a phone with the key asks for a connection */
  far_note *f = u; char *t = far_open(f->k, f->msg), a[16], err[200], p[80]; J *j = t ? jparse(t) : 0; const char *sdp = js(j, "s"), *id = js(j, "i"); int c = 0;
  if (*sdp && *id && strlen(id) < 40 && !far_twice(id) && !lk_need()) { far_seen = time(0); char *an = lk_ask("POST", "/offer", sdp, strlen(sdp), &c); if (an && c == 200) { sb b = { 0 }; sbs(&b, "{\"i\":"); sbj(&b, id); sbs(&b, ",\"s\":"); sbj(&b, an); sbs(&b, "}"); sbn(&b, "", 1); char *w = far_seal(f->k, b.s); snprintf(p, sizeof p, "/%s-p?cache=no&firebase=no", f->room); for (int i = 0, st = 0, n = 0; w && i < FAR_NR * 2 && n < 2; i++) { int v = (f->via + i) % FAR_NR; if (n2_find(FAR_RELAY[v], a)) continue; st = n2_ask(a, FAR_RELAY[v], p, w, 0, 0, 0, far_drop, 0, err, sizeof err); n += st == 200; } free(w); free(b.s); } free(an); }
  jfree(j); free(t); free(f->msg); free(f); return 0;
}
typedef struct { sb line; char room[33]; uint8_t k[32]; int gen, via; time_t from; int n; } far_in;
static int far_sink(void *u, const char *d, int n, double all) {
  (void)all; far_in *f = u; far_on_[f->via] = 1; far_ok = 1; if (!running || f->gen != far_gen || !isfile(FAR_ON)) return -1;
  for (int i = 0; i < n; i++) { if (d[i] != '\n') { if (f->line.n < 9000) sbn(&f->line, d + i, 1); continue; } sbn(&f->line, "", 1); J *j = jparse(f->line.s); const char *m = js(j, "message"); f->line.n = 0;
    if (!strcmp(js(j, "event"), "message") && *m) { if (time(0) - f->from > 60) { f->from = time(0); f->n = 0; } if (f->n++ < 20) { char *o = far_open(f->k, m); if (o) { free(o); far_note *w = calloc(1, sizeof *w); strcpy(w->room, f->room); memcpy(w->k, f->k, 32); w->msg = strdup(m); w->via = f->via; pthread_t t; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 1 << 20); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED); if (pthread_create(&t, &a, far_reply, w)) { free(w->msg); free(w); } } } } jfree(j); }
  return 0;
}
static void *far_loop(void *u) {
  int v = (int)(intptr_t)u, wait = 5; while (running) { char key[24], a[16], err[200] = "", p[80]; if (!isfile(FAR_ON) || !far_key(key)) { far_on_[v] = 0; far_ok = far_any(); wait = 5; sleep(1); continue; } if (lk_need()) { sleep(20); continue; }
    far_in f; memset(&f, 0, sizeof f); f.gen = far_gen; f.via = v; far_names(key, f.room, f.k); snprintf(p, sizeof p, "/%s-c/json", f.room); time_t t0 = time(0); int st = -1, no = n2_find(FAR_RELAY[v], a); if (!no) st = n2_ask(a, FAR_RELAY[v], p, 0, 0, 0, 0, far_sink, &f, err, sizeof err);
    free(f.line.s); int was = far_on_[v]; far_on_[v] = 0; far_ok = far_any(); if (!far_ok && isfile(FAR_ON) && !was) { if (no) far_say("No internet, or this network blocks the services the two devices find each other through."); else far_say("Can't reach %s (%s).", FAR_RELAY[v], *err ? err : st == 429 ? "too many tries, it will work again later" : "it refused"); } else if (far_ok) far_say("");
    if (was && time(0) - t0 > 30) wait = 2; for (int i = 0; i < wait && running && f.gen == far_gen; i++) sleep(1); wait = wait * 2 > 120 ? 120 : wait * 2; }
  return 0;
}
static void far_go(void) {
#ifdef MOCK
  if (getenv("NET2")) { sscanf(getenv("NET2"), "%d %d", &n2_port, &n2_dnsport); n2_doh[0][0] = n2_doh[1][0] = "127.0.0.1"; }
#endif
  pthread_t t; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 1 << 20); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED); for (int i = 0; i < FAR_NR; i++) pthread_create(&t, &a, far_loop, (void *)(intptr_t)i); }
static void *far_later(void *u) { (void)u; lk_need(); lk_set(); far_busy = 0; return 0; }
static int far_set(const char *v) { char k[24]; if (!strcmp(v, "new")) return far_newkey(); if (*v == '1') { if (!far_key(k) && far_newkey()) return -1; if (spit(FAR_ON, "1", 1)) return -1; } else { unlink(FAR_ON); far_gen++; } far_busy = 1; pthread_t t; if (pthread_create(&t, 0, far_later, 0)) far_busy = 0; else pthread_detach(t); return 0; }
static void far_json(sb *b) {
  char k[24]; int on = isfile(FAR_ON), c; char *t = lk_ask("GET", "/info", 0, 0, &c); J *j = t ? jparse(t) : 0; pthread_mutex_lock(&FAL); sbf(b, "{\"on\":%d,\"busy\":%d,\"up\":%d,\"relay\":%d,\"router\":%d,\"links\":%d,\"show\":%d,\"err\":", on, far_busy, j != 0, far_ok, (int)jnum(j, "router"), (int)jnum(j, "links"), (int)jnum(j, "show")); sbj(b, far_err); pthread_mutex_unlock(&FAL); sbs(b, ",\"serr\":"); sbj(b, js(j, "err")); sbs(b, ",\"url\":"); if (on && far_key(k)) { char l[120]; snprintf(l, sizeof l, FAR_PAGE "%s", k); sbj(b, l); } else sbs(b, "\"\""); sbs(b, "}"); jfree(j); free(t);
}
/* versions 0.9.23 and older could fetch ps5-tailscale. Its copy goes, and stops if MADHOUSE had switched it on */
static void ts_gone(void) {
  if (isfile(HOME "/tailscale.on")) { struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(8090); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); int s = socket(AF_INET, SOCK_STREAM, 0); static const char q[] = "POST /api/quit HTTP/1.0\r\nHost: 127.0.0.1:8090\r\nX-PS5-Tailscale: 1\r\nContent-Length: 0\r\n\r\n"; struct timeval tv = { 3, 0 }; if (s >= 0) { setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); char b[200]; if (!connect(s, (void *)&a, sizeof a) && write(s, q, sizeof q - 1) > 0) while (read(s, b, sizeof b) > 0) ; close(s); } }
  unlink(HOME "/tailscale.on"); unlink(HOME "/tools/tailscale.elf"); unlink(HOME "/tools/tailscale.part");
}

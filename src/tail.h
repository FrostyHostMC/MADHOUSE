/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Tailscale, so the console can be reached from anywhere. The work is done by ps5-tailscale (holdmysocks, GPL-3.0), which runs beside
 * MADHOUSE as its own program. MADHOUSE fetches it, starts and stops it, shows its login and state in Settings, and offers files sent
 * with Taildrop as mods. */
#pragma once
#define TS_PORT 8090
#define TS_VER "0.7.6"
#define TS_URL "https://github.com/holdmysocks/ps5-tailscale/releases/download/v" TS_VER "/tailscale-" TS_VER ".elf"
#define TS_SHA "00bfee616f4969ed8dbbb456c43111a3ceac4929148da42130498dbe3de1f66a"
#define TS_ELF HOME "/tools/tailscale.elf"
#define TS_ON HOME "/tailscale.on"
#define TS_DIR ROOTFS "/data/tailscale"
static pthread_mutex_t TSL = PTHREAD_MUTEX_INITIALIZER; static int ts_busy; static char ts_err[300];
/* a request to it on this console; the answer's body, or 0 */
static char *ts_ask(const char *how, const char *path, size_t *bn) {
  struct sockaddr_in a; memset(&a, 0, sizeof a); struct timeval tv = { 5, 0 }; a.sin_family = AF_INET; a.sin_port = htons(TS_PORT); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); int s = socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return 0; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
  char h[400], b[8192]; sb r = { 0 }; ssize_t k; int n = snprintf(h, sizeof h, "%s %s HTTP/1.0\r\nHost: 127.0.0.1:%d\r\nX-PS5-Tailscale: 1\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", how, path, TS_PORT); if (connect(s, (void *)&a, sizeof a) || write(s, h, n) != n) { close(s); return 0; }
  while (r.n < (4u << 20) && (k = read(s, b, sizeof b)) > 0) sbn(&r, b, k); close(s); if (!r.s) return 0; sbn(&r, "", 1); r.n--; int code = 0; sscanf(r.s, "HTTP/%*s %d", &code); char *e = r.n > 4 ? strstr(r.s, "\r\n\r\n") : 0; if (!e || code < 200 || code > 299) { free(r.s); return 0; } size_t m = r.n - (size_t)(e + 4 - r.s); memmove(r.s, e + 4, m + 1); if (bn) *bn = m; return r.s;
}
static int ts_up(void) { char *t = ts_ask("GET", "/api/ping", 0); int r = t && !strncmp(t, "ps5-tailscale", 13); free(t); return r; }
static void ts_say(const char *f, ...) { va_list a; va_start(a, f); pthread_mutex_lock(&TSL); vsnprintf(ts_err, sizeof ts_err, f, a); pthread_mutex_unlock(&TSL); va_end(a); }
static int ts_good(void) { size_t n = 0; char got[65] = ""; uint8_t *d = (uint8_t *)slurp(TS_ELF, 64 << 20, &n); if (d) sha256_hex(d, n, got); free(d); return !strcmp(got, TS_SHA); }
static void *ts_start(void *u) {
  int said = u != 0; if (ts_up()) goto out; ts_say(""); mkdirs(HOME "/tools");
  if (!ts_good()) { char err[200] = ""; const char *t = HOME "/tools/tailscale.part"; if (net_fetch(TS_URL, t, err, sizeof err) || rename(t, TS_ELF) || !ts_good()) { unlink(t); unlink(TS_ELF); ts_say("Tailscale couldn't be downloaded%s%s.", *err ? ": " : "", err); goto out; } }
  if (!isfile(TS_DIR "/config.json")) { mkdirs(TS_DIR); static const char C[] = "{\n  \"hostname\": \"ps5\",\n  \"allowFrom\": \"own\"\n}\n"; spit(TS_DIR "/config.json", C, sizeof C - 1); }   /* the first time: only the player's own devices get in */
  { size_t n = 0; uint8_t *d = (uint8_t *)slurp(TS_ELF, 64 << 20, &n); int r = d ? up_start(d, n) : -1; free(d); if (r) { ts_say("Tailscale didn't start: no ELF loader answers on this console."); goto out; } }
  for (int i = 0; i < 60 && running; i++) { sleep(1); if (ts_up()) { if (said) note("Tailscale is on. Open Settings in MADHOUSE to log in or see its address."); goto out; } } ts_say("Tailscale was started but doesn't answer. Try again after restarting the PS5.");
out: pthread_mutex_lock(&TSL); ts_busy = 0; pthread_mutex_unlock(&TSL); return 0;
}
static void ts_go(int said) { pthread_mutex_lock(&TSL); int b = ts_busy; ts_busy = 1; pthread_mutex_unlock(&TSL); if (b) return; pthread_t t; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 1 << 20); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED); if (pthread_create(&t, &a, ts_start, (void *)(intptr_t)said)) ts_busy = 0; }
static void ts_set(int on) { if (on) { spit(TS_ON, "1", 1); ts_go(1); } else { unlink(TS_ON); free(ts_ask("POST", "/api/quit", 0)); ts_say(""); } }
/* what Settings shows */
static void ts_json(sb *b) {
  int on = isfile(TS_ON); char *t = ts_ask("GET", "/api/status", 0); J *j = jparse(t); pthread_mutex_lock(&TSL); sbf(b, "{\"on\":%d,\"busy\":%d,\"up\":%d,\"err\":", on, ts_busy, j != 0); sbj(b, ts_err); pthread_mutex_unlock(&TSL);
  if (j) { J *ip = jg(j, "ips"), *pe = jg(j, "peers"); int c = 0, o = 0; for (J *x = pe ? pe->c : 0; x; x = x->next) { c++; J *q = jg(x, "online"); o += q && q->n != 0; } sbs(b, ",\"state\":"); sbj(b, js(j, "state")); sbs(b, ",\"login\":"); sbj(b, js(j, "authURL")); sbs(b, ",\"name\":"); sbj(b, js(j, "dnsName")); sbs(b, ",\"ip\":"); sbj(b, ip && ip->c && ip->c->s ? ip->c->s : ""); sbf(b, ",\"peers\":%d,\"online\":%d", c, o); }
  sbs(b, "}"); jfree(j); free(t);
}

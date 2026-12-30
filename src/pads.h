/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* MADDS4 (pads/): PS4 and other controllers in PS5 games. It runs beside MADHOUSE as its own program, holds the console's Bluetooth chip
 * together with the system, and shows each controller to the console as a DualSense. Nothing is put into a game. This part starts and
 * stops it and passes on what its page asks. */
#pragma once
#define PD_PORT 6658
#define PD_AUTO HOME "/madds4.on"
static char pd_err[200]; static volatile int pd_busy, pd_off; static pthread_mutex_t PDL = PTHREAD_MUTEX_INITIALIZER;
static char *pd_ask(const char *how, const char *path, int *code) {
  struct sockaddr_in a; memset(&a, 0, sizeof a); struct timeval tv = { 4, 0 }; *code = 0; a.sin_family = AF_INET; a.sin_port = htons(PD_PORT); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); int s = socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return 0; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
  char h[400], b[4096]; sb r = { 0 }; ssize_t k; int n = snprintf(h, sizeof h, "%s %s HTTP/1.1\r\nHost: 127.0.0.1\r\nX-AnyPad: 1\r\nContent-Length: 0\r\n\r\n", how, path); if (connect(s, (void *)&a, sizeof a) || write(s, h, n) != n) { close(s); return 0; }
  while (r.n < (1u << 18) && (k = read(s, b, sizeof b)) > 0) sbn(&r, b, k); close(s); if (!r.s) return 0; sbn(&r, "", 1); r.n--; sscanf(r.s, "HTTP/%*s %d", code); char *e = strstr(r.s, "\r\n\r\n"); if (!e) { free(r.s); return 0; } memmove(r.s, e + 4, strlen(e + 4) + 1); return r.s;
}
static int pd_up(void) { int c; char *t = pd_ask("GET", "/api/state", &c); int r = t && c == 200; free(t); return r; }
/* 0 when it runs */
static int pd_start(void) {
  pthread_mutex_lock(&PDL); int r = 0; pd_err[0] = 0; if (pd_up()) goto out; r = -1;
#ifdef MOCK
  if (!getenv("MHPADS") || system(getenv("MHPADS"))) { snprintf(pd_err, sizeof pd_err, "No test controllers here."); goto out; }
#elif defined MH_PS4
  snprintf(pd_err, sizeof pd_err, "A PS4 takes its own controllers already."); goto out;
#else
  size_t n = 0; uint8_t *d = unxz(a_pads_elf, pads_elf_len, &n); int bad = !d || up_start(d, n); free(d); if (bad) { snprintf(pd_err, sizeof pd_err, "It didn't start: no ELF loader answers on this console."); goto out; }
#endif
  for (int i = 0; i < 50 && running; i++) { usleep(300000); if (pd_up()) { r = 0; goto out; } } snprintf(pd_err, sizeof pd_err, "It was started but doesn't answer. If AnyPad or another controller app is running, stop that one first.");
out: pthread_mutex_unlock(&PDL); return r;
}
static void *pd_later(void *u) { (void)u; pd_start(); pd_busy = 0; return 0; }
/* back up after rest mode and with MADHOUSE, when the player chose that. Three misses in a row and it waits to be asked */
static void *pd_loop(void *u) { (void)u; int miss = 0; sleep(6); while (running) { if (!isfile(PD_AUTO) || pd_off) miss = 0; else if (!pd_busy && miss < 3) { if (pd_up()) miss = 0; else miss = pd_start() ? miss + 1 : 0; } for (int i = 0; i < 20 && running; i++) sleep(1); } return 0; }
/* what the page asks. 0 or a message */
static const char *pd_do(const char *act, const char *v) {
  int c = 0; char p[200]; const char *how = "POST"; if (!strcmp(act, "start") || (!strcmp(act, "auto") && *v == '1')) { if (*act == 'a') spit(PD_AUTO, "1", 1); pd_off = 0; if (!pd_busy) { pd_busy = 1; pthread_t t; if (pthread_create(&t, 0, pd_later, 0)) pd_busy = 0; else pthread_detach(t); } return 0; } if (!strcmp(act, "auto")) { unlink(PD_AUTO); return 0; }
  if (!strcmp(act, "stop")) { pd_off = 1; strcpy(p, "/api/stop"); } else if (!strcmp(act, "pair")) strcpy(p, "/api/pair"); else if (!strcmp(act, "retry")) strcpy(p, "/api/retry"); else if (!strcmp(act, "forget") && strlen(v) == 17 && strspn(v, "0123456789ABCDEF:") == 17) snprintf(p, sizeof p, "/api/forget?addr=%s", v); else if (!strcmp(act, "ps") && *v >= '1' && *v <= '8' && !v[1]) snprintf(p, sizeof p, "/api/ps?slot=%s", v); else return "That can't be done";
  char *t = pd_ask(how, p, &c); free(t); return c == 200 ? 0 : c ? "It said no. Try again in a moment" : "It isn't running";
}
static void pd_json(sb *b) { int c; char *t = pd_ask("GET", "/api/state", &c); sbf(b, "{\"auto\":%d,\"busy\":%d,\"up\":%d,\"err\":", isfile(PD_AUTO), pd_busy, t && c == 200); sbj(b, pd_err); sbf(b, ",\"st\":%s}", t && c == 200 && *t == '{' ? t : "null"); free(t); }

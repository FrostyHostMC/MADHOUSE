/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* The app's sounds, played by MADHOUSE itself on the PS5's main output. The console's browser often stays silent, so the page only asks for a
 * sound by name. click.wav and intro.wav in the sounds folder take the place of the built-in ones. */
#pragma once
#define SDIR HOME "/sounds"
typedef struct { const char *n; int16_t *p; int len; long mt; int own; } wavs; static wavs SW[] = { { "tick" }, { "spin" }, { "shot" }, { "open" } };
static pthread_mutex_t SL = PTHREAD_MUTEX_INITIALIZER, SF = PTHREAD_MUTEX_INITIALIZER;   /* SL: what is playing, held for a moment only. SF: reading files */
typedef struct { const int16_t *p; int len, at, out; float v; } voice; static voice SV[8]; static int s_port = -1, s_run, s_code; static time_t s_last;
#define SBLK 512
#define SRING 8          /* the console queues a few blocks and reads them later, so each one keeps its own memory until long after it was heard */
#define SFADE 240        /* 5 ms: a sound that starts again takes over from itself without a crack */
static int16_t *wav_read(const uint8_t *d, size_t n, int *len) {   /* 16-bit, 48 kHz, one or two channels */
  if (n < 44 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) return 0; size_t p = 12; int ch = 0, ok = 0; while (p + 8 <= n) { uint32_t z; memcpy(&z, d + p + 4, 4); const uint8_t *q = d + p + 8; if (z > n - p - 8) z = n - p - 8;
    if (!memcmp(d + p, "fmt ", 4) && z >= 16) { uint32_t hz; memcpy(&hz, q + 4, 4); ch = q[2]; ok = (q[0] == 1 || q[0] == 0xFE) && (ch == 1 || ch == 2) && hz == 48000 && q[14] == 16; }
    else if (!memcmp(d + p, "data", 4)) { if (!ok) return 0; int k = z / (2 * ch); if (k > 48000 * 12) k = 48000 * 12; int16_t *o = malloc(((size_t)k * 2 + 2) * 2); if (!o) return 0; for (int i = 0; i < k; i++) { int16_t a, b; memcpy(&a, q + i * 2 * ch, 2); memcpy(&b, q + i * 2 * ch + 2 * (ch - 1), 2); o[i * 2] = a; o[i * 2 + 1] = b; } 
      int top = 0, on = 0; for (int i = 0; i < k * 2; i++) { int x = o[i] < 0 ? -o[i] : o[i]; if (x > top) top = x; } while (on < k && abs(o[on * 2]) <= top / 50 && abs(o[on * 2 + 1]) <= top / 50) on++; on = on > 48 && on < k ? on - 48 : 0;   /* silence in front makes a click feel late */
      if (on) memmove(o, o + on * 2, (size_t)(k - on) * 4); *len = k - on; return o; }
    p += 8 + z + (z & 1); } return 0;
}
static const char *snd_own(const char *n) { return !strcmp(n, "open") ? SDIR "/intro.wav" : !strcmp(n, "shot") || !strcmp(n, "spin") ? SDIR "/click.wav" : 0; }
static uint8_t *snd_file(const char *n, size_t *z) { const char *f = snd_own(n); uint8_t *d = f ? (uint8_t *)slurp(f, 4 << 20, z) : 0; int k = 0; int16_t *t = d ? wav_read(d, *z, &k) : 0; if (t) { free(t); return d; } free(d); return 0; }
static wavs *snd_get(const char *n) {
  for (size_t i = 0; i < sizeof SW / sizeof *SW; i++) if (!strcmp(SW[i].n, n)) { wavs *w = &SW[i]; const char *f = snd_own(n); struct stat st; long mt = f && !stat(f, &st) ? (long)st.st_mtime : 0; if (w->p && w->mt == mt) return w;
    size_t z = 0; uint8_t *d = mt ? snd_file(n, &z) : 0; int k = 0; int16_t *p = d ? wav_read(d, z, &k) : 0; w->own = p != 0; free(d); if (!p) p = i == 0 ? wav_read(a_tick, tick_len, &k) : i == 1 ? wav_read(a_spin, spin_len, &k) : i == 2 ? wav_read(a_shot, shot_len, &k) : wav_read(a_open, open_len, &k);
    if (!p) return 0; w->p = p; w->len = k; w->mt = mt; return w; } return 0;   /* the old one may still be playing, so it is left alone */
}
static int s_way; static int s_ways(void) { char *t = slurp(SDIR "/way.txt", 8, 0); int w = t ? atoi(t) : 0; free(t); return w < 0 || w > 6 ? 0 : w; }
static char s_said[8][90]; static int s_nsaid; static void s_say(const char *f, ...) { char b[90]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); if (s_nsaid && !strcmp(s_said[(s_nsaid - 1) % 8], b)) return; snprintf(s_said[s_nsaid++ % 8], 90, "%s", b); printf("madhouse: sound: %s\n", b); fflush(stdout); struct stat st; if (stat(HOME "/page.txt", &st) || st.st_size < 12000) { FILE *f_ = fopen(HOME "/page.txt", "a"); if (f_) { fprintf(f_, "%s sound: %s\n", MH_VERSION, b); fclose(f_); } } }   /* for the report */
#ifdef MOCK
static int s_open(int t) { static int n; const char *e = getenv("SNDFAIL"); if (getenv("NOSOUND") || (e && n++ < atoi(e))) return -7; (void)t; return 1; } static void s_close(void) {} static void s_first(void) {}
static int s_put(const int16_t *b) { static const int16_t *q[3]; static int n; if (n >= 3) { int f = open(ROOTFS "/sound.raw", O_WRONLY | O_CREAT | O_APPEND, 0666); if (write(f, q[n % 3], SBLK * 4)) {} close(f); usleep(SBLK * 1000 / 48); } q[n++ % 3] = b; return 0; }   /* like the console: heard three blocks later, from the same memory */
#elif defined(MH_PS4)
static int s_open(int t) { (void)t; return -1; } static void s_close(void) {} static void s_first(void) {} static int s_put(const int16_t *b) { (void)b; return -1; }
#else
int sceAudioOutInit(void); int sceAudioOutOpen(int, int, int, unsigned, unsigned, unsigned); int sceAudioOutOutput(int, const void *); int sceAudioOutClose(int); int sceAudioOutSetVolume(int, int, const int *); int scePthreadSetprio(pthread_t, int);
static int s_mono;
/* The PS5 only lets the app on the screen be heard. MADHOUSE runs beside it, so it asks to be joined to that app (the browser its page is
 * open in). s_way: 0 joined, then the main output; 1 main as the player, 2 and 3 the same on the music output, 4 the controller's
 * speaker, 5 joined the other way round, 6 not joined */
static int memmem_(const uint8_t *h, size_t n, const char *w, size_t k) { for (size_t i = 0; i + k <= n; i++) if (!memcmp(h + i, w, k)) return 1; return 0; }
static int s_apppid(void) {
  int id = sceSystemServiceGetAppIdOfRunningBigApp(), me = 0, r = 0; if (id <= 0) return 0; int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0 }; size_t z = 0; if (sysctl(mib, 4, 0, &z, 0, 0)) return 0; z += 1 << 16; uint8_t *b = malloc(z); if (!b) return 0; if (sysctl(mib, 4, b, &z, 0, 0)) z = 0; me = getpid();
  for (uint8_t *q = b; q + 76 <= b + z;) { int k; memcpy(&k, q, 4); if (k < 76 || q + k > b + z) break; pid_t p; memcpy(&p, q + 72, 4); union { char c[256]; uint32_t id; } a; memset(&a, 0, sizeof a); if (p != me && !sceKernelGetAppInfo(p, &a) && a.id == (uint32_t)id && (!r || p < r)) r = p; q += k; } free(b); return r;
}
/* Looked up in the sound library itself. Asking for the name alone finds nothing, which is why joining never happened before 0.9.45 */
static void *s_sym(const char *n) { uint32_t h = 0; pthread_mutex_lock(&KL); void *p = !kernel_dynlib_handle(getpid(), "libSceAudioOut.sprx", &h) ? (void *)kernel_dynlib_dlsym(getpid(), h, n) : 0; pthread_mutex_unlock(&KL); return p ? p : sym(n); }
/* the home screen's process: what is heard when no game or app fills the screen */
static int s_shell(void) { int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0 }, r = 0; size_t z = 0; if (sysctl(mib, 4, 0, &z, 0, 0)) return 0; z += 1 << 16; uint8_t *b = malloc(z); if (!b) return 0; if (sysctl(mib, 4, b, &z, 0, 0)) z = 0; for (uint8_t *q = b; q + 480 <= b + z && !r;) { int k; memcpy(&k, q, 4); if (k < 76 || q + k > b + z) break; if (memmem_(q, (size_t)k, "SceShellUI", 10)) memcpy(&r, q + 72, 4); q += k; } free(b); return r; }
static void s_join(int turn) {
  static int (*at)(long, long, long, long), (*un)(long, long, long, long), (*fo)(int *), look, joined; if (!look) { look = 1; at = s_sym("sceAudioOutAttachToApplicationByPid"); un = s_sym("sceAudioOutDetachFromApplicationByPid"); fo = s_sym("sceAudioOutGetFocusEnablePid"); if (!at) s_say("this firmware can't join apps"); }
  int app = s_apppid(), me = getpid(), fp = 0, fr = fo ? fo(&fp) : 0; if (!app) { app = fp > 0 && fp != me ? fp : s_shell(); if (at && app && joined != app * 2 + turn) s_say("no app on screen; focus says %x, %d, so %d", fr, fp, app); } if (!at || !app || joined == app * 2 + turn) return; pthread_mutex_lock(&KL); uint64_t was = kernel_get_ucred_authid(me);
  int r = turn ? at(me, app, 0, 0) : at(app, me, 0, 0), r2 = 0; if (r) { if (was) { kernel_set_ucred_authid(me, 0x3800000000000010ULL); r2 = turn ? at(me, app, 0, 0) : at(app, me, 0, 0); if (r2) r2 = turn ? at(app, me, 0, 0) : at(me, app, 0, 0); for (int i = 0; i < 3; i++) { kernel_set_ucred_authid(me, was); if (kernel_get_ucred_authid(me) == was) break; } } }
  pthread_mutex_unlock(&KL); (void)un; joined = app * 2 + turn; s_say("joined the app on screen: %x, %x, way %d", r, r2, s_way);
}
static int s_open(int t) {
  static int in; if (!in) { sceAudioOutInit(); in = 1; } int w = s_way, who = 0xFF; if (w == 0 || w == 5) s_join(w == 5); if (w > 4) w = 0; if (w == 4) w = 1; if ((w & 1) || (t & 1)) { uint32_t u = 0; if (!sceUserServiceGetForegroundUser(&u) && u && u != 0xFFFFFFFFu) who = (int)u; }
  int r = sceAudioOutOpen(who, s_way == 4 ? 4 : w >> 1, 0, SBLK, 48000, s_way == 4 ? 0 : 1); s_mono = s_way == 4; if (r > 0) { int v[8]; for (int i = 0; i < 8; i++) v[i] = 32768; sceAudioOutSetVolume(r, 255, v); } return r; }
static void s_close(void) { sceAudioOutOutput(s_port, 0); sceAudioOutClose(s_port); } static int s_put(const int16_t *b) { if (!s_mono) return sceAudioOutOutput(s_port, b); static _Alignas(256) int16_t mo[SRING][SBLK]; static int n; int16_t *o = mo[n++ % SRING]; for (int i = 0; i < SBLK; i++) o[i] = (int16_t)((b[i * 2] + b[i * 2 + 1]) / 2); return sceAudioOutOutput(s_port, o); }
static void s_first(void) { scePthreadSetprio(pthread_self(), 400); }   /* ahead of MADHOUSE's own scans and copies (700); lower is sooner */
#endif
static void mix(int16_t *b, voice *V) {                     /* everything that plays, with a soft ceiling instead of a crack when it gets loud */
  float m[SBLK * 2]; memset(m, 0, sizeof m);
  for (int v = 0; v < 8; v++) if (V[v].p) { voice *x = &V[v]; int k = x->len - x->at; if (k > SBLK) k = SBLK; if (x->out && k > x->out) k = x->out;
    for (int i = 0; i < k; i++) { float g = x->v; if (x->out) g *= (float)(x->out - i) / SFADE; m[i * 2] += x->p[(x->at + i) * 2] * g; m[i * 2 + 1] += x->p[(x->at + i) * 2 + 1] * g; }
    x->at += k; if (x->out && !(x->out -= k)) x->p = 0; if (x->at >= x->len) x->p = 0; }
  for (int i = 0; i < SBLK * 2; i++) { float x = m[i] / 32768.f, a = x < 0 ? -x : x; if (a > .7f) { a = .7f + .29f * (a - .7f) / (a - .7f + .29f); x = x < 0 ? -a : a; } b[i] = (int16_t)(x * 32767.f); }
}
/* An output opened while the page is still coming up on the screen can stay silent for good, although it says it plays. So the sound
 * moves to a freshly opened one every second at first, then now and then in quiet moments. The new one is open before the old one goes. */
static int s_new, s_off, s_said_open;
static double s_now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static void *snd_run(void *u) {
  static _Alignas(256) int16_t ring[SRING][SBLK * 2]; int n = 0, r = 0, tries = 0; double born = s_now(), moved = 0; (void)u; s_first(); s_way = s_ways();
  for (;;) {
    pthread_mutex_lock(&SL); double t = s_now();
    if (s_off || time(0) - s_last >= 15) { if (s_port >= 0) s_close(); s_port = -1; s_run = s_off = 0; memset(SV, 0, sizeof SV); pthread_mutex_unlock(&SL); return 0; }   /* never next to a game */
    if (s_new) { s_new = 0; born = t; moved = 0; }
    int busy_ = 0; for (int i = 0; i < 8; i++) busy_ |= SV[i].p != 0; int young = t - born < 12;
    if (s_port < 0 || r < 0 || t - moved > (young ? 1.0 : busy_ ? 1e9 : 4.0)) {
      if (r < 0 && s_port >= 0) { s_say("output stopped: %x", r); s_close(); s_port = -1; } r = 0; int old = s_port, q = s_open(tries); moved = t;
      if (q >= 0) { if (old >= 0) { s_close(); } s_port = q; s_code = 0; if (tries || s_said_open != s_way + 1) s_say("output open, way %d, try %d", s_way, tries + 1); s_said_open = s_way + 1; tries = 0; }
      else if (old >= 0) { s_close(); s_port = -1; pthread_mutex_unlock(&SL); continue; }          /* only one at a time: let go of the old one first */
      else { s_code = q; s_say("output doesn't open: %x, way %d, try %d", q, s_way, ++tries); if (tries > 40) for (int i = 0; i < 8; i++) SV[i].p = 0; pthread_mutex_unlock(&SL); usleep(tries < 20 ? 100000 : 1000000); continue; } }
    int16_t *b = ring[n++ % SRING]; mix(b, SV); pthread_mutex_unlock(&SL); if ((r = s_put(b)) < 0) s_code = r; }
}
static void snd_way(int w) { if (w < 0 || w > 6) return; char b[8]; snprintf(b, sizeof b, "%d", w); mkdirs(SDIR); spit(SDIR "/way.txt", b, strlen(b)); pthread_mutex_lock(&SL); s_way = w; s_new = 1; pthread_mutex_unlock(&SL); }
static int snd_up(void) { if (s_run) return 0; pthread_t t; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED); s_run = 1; if (pthread_create(&t, &a, snd_run, 0)) { s_run = 0; return -1; } return 0; }   /* SL held */
static void snd_on(int fresh) { pthread_mutex_lock(&SL); s_last = time(0); s_off = 0; if (fresh && s_run) s_new = 1; snd_up(); pthread_mutex_unlock(&SL); }
static void snd_stop(void) { pthread_mutex_lock(&SL); if (s_run) s_off = 1; pthread_mutex_unlock(&SL); }
/* 0 playing, 1 playing one of the player's own, else it can't */
static int snd_play(const char *n, float vol) {
  pthread_mutex_lock(&SF); wavs *w = snd_get(n); const int16_t *p = w ? w->p : 0; int len = w ? w->len : 0, r = w ? w->own : -1; pthread_mutex_unlock(&SF); if (!p) { s_say("no sound called %s", n); return -1; }
  pthread_mutex_lock(&SL); s_last = time(0); s_off = 0; if (snd_up()) r = -2; else { int v = -1, far = 0; for (int i = 0; i < 8; i++) { if (SV[i].p == p && !SV[i].out) { if (SV[i].at) SV[i].out = SFADE; else SV[i].p = 0; } if (!SV[i].p) v = v < 0 ? i : v; if (SV[i].at > SV[far].at) far = i; } if (v < 0) v = far; SV[v] = (voice){ p, len, 0, 0, vol }; }
  pthread_mutex_unlock(&SL); return r;
}
/* only for a page open on the PS5 itself: a phone plays its own */
static int same_box(int s) {
#ifdef MH_PS4
  return s < -1;                                   /* the PS4's browser plays the page's own sounds */
#endif
  struct sockaddr_in a, b; socklen_t n = sizeof a, m = sizeof b; return !getpeername(s, (void *)&a, &n) && !getsockname(s, (void *)&b, &m) && a.sin_addr.s_addr == b.sin_addr.s_addr; }

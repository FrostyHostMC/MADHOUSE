/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* The app's sounds, played by MADHOUSE itself on the PS5's main output. The console's browser often stays silent, so the page only asks for a
 * sound by name. click.wav and intro.wav in the sounds folder take the place of the built-in ones. */
#pragma once
#define SDIR HOME "/sounds"
typedef struct { const char *n; int16_t *p; int len; long mt; int own; } wavs; static wavs SW[] = { { "tick" }, { "spin" }, { "shot" }, { "open" } };
static pthread_mutex_t SL = PTHREAD_MUTEX_INITIALIZER;
static struct { const int16_t *p; int len, at; float v; } SV[8]; static int s_port = -1, s_run, s_code; static time_t s_last;
#define SBLK 256
static int16_t *wav_read(const uint8_t *d, size_t n, int *len) {   /* 16-bit, 48 kHz, one or two channels */
  if (n < 44 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) return 0; size_t p = 12; int ch = 0, ok = 0; while (p + 8 <= n) { uint32_t z; memcpy(&z, d + p + 4, 4); const uint8_t *q = d + p + 8; if (z > n - p - 8) z = n - p - 8;
    if (!memcmp(d + p, "fmt ", 4) && z >= 16) { uint32_t hz; memcpy(&hz, q + 4, 4); ch = q[2]; ok = (q[0] == 1 || q[0] == 0xFE) && (ch == 1 || ch == 2) && hz == 48000 && q[14] == 16; }
    else if (!memcmp(d + p, "data", 4)) { if (!ok) return 0; int k = z / (2 * ch); if (k > 48000 * 12) k = 48000 * 12; int16_t *o = malloc(((size_t)k * 2 + 2) * 2); if (!o) return 0; for (int i = 0; i < k; i++) { int16_t a, b; memcpy(&a, q + i * 2 * ch, 2); memcpy(&b, q + i * 2 * ch + 2 * (ch - 1), 2); o[i * 2] = a; o[i * 2 + 1] = b; } *len = k; return o; }
    p += 8 + z + (z & 1); } return 0;
}
static const char *snd_own(const char *n) { return !strcmp(n, "open") ? SDIR "/intro.wav" : !strcmp(n, "shot") || !strcmp(n, "spin") ? SDIR "/click.wav" : 0; }
static uint8_t *snd_file(const char *n, size_t *z) { const char *f = snd_own(n); uint8_t *d = f ? (uint8_t *)slurp(f, 4 << 20, z) : 0; int k = 0; int16_t *t = d ? wav_read(d, *z, &k) : 0; if (t) { free(t); return d; } free(d); return 0; }
static wavs *snd_get(const char *n) {
  for (size_t i = 0; i < sizeof SW / sizeof *SW; i++) if (!strcmp(SW[i].n, n)) { wavs *w = &SW[i]; const char *f = snd_own(n); struct stat st; long mt = f && !stat(f, &st) ? (long)st.st_mtime : 0; if (w->p && w->mt == mt) return w;
    size_t z = 0; uint8_t *d = mt ? snd_file(n, &z) : 0; int k = 0; int16_t *p = d ? wav_read(d, z, &k) : 0; w->own = p != 0; free(d); if (!p) p = i == 0 ? wav_read(a_tick, tick_len, &k) : i == 1 ? wav_read(a_spin, spin_len, &k) : i == 2 ? wav_read(a_shot, shot_len, &k) : wav_read(a_open, open_len, &k);
    if (!p) return 0; w->p = p; w->len = k; w->mt = mt; return w; } return 0;   /* the old one may still be playing, so it is left alone */
}
#ifdef MOCK
static int s_open(void) { return getenv("NOSOUND") ? -7 : 1; } static void s_close(void) {} static int s_put(const int16_t *b) { int f = open(ROOTFS "/sound.raw", O_WRONLY | O_CREAT | O_APPEND, 0666); if (write(f, b, SBLK * 4)) {} close(f); usleep(5333); return 0; }
#else
int sceAudioOutInit(void); int sceAudioOutOpen(int, int, int, unsigned, unsigned, unsigned); int sceAudioOutOutput(int, const void *); int sceAudioOutClose(int);
static int s_open(void) { static int in; if (!in) { sceAudioOutInit(); in = 1; } return sceAudioOutOpen(0xFF, 0, 0, SBLK, 48000, 1); }
static void s_close(void) { sceAudioOutOutput(s_port, 0); sceAudioOutClose(s_port); } static int s_put(const int16_t *b) { return sceAudioOutOutput(s_port, b); }
#endif
static void *snd_run(void *u) {                             /* the output is let go after a while without sounds, so it never sits next to a game */
  static _Alignas(64) int16_t b[SBLK * 2]; (void)u; pthread_mutex_lock(&SL);
  while (time(0) - s_last < 20) { float m[SBLK * 2]; memset(m, 0, sizeof m); for (int v = 0; v < 8; v++) if (SV[v].p) { int k = SV[v].len - SV[v].at; if (k > SBLK) k = SBLK; for (int i = 0; i < k * 2; i++) m[i] += SV[v].p[SV[v].at * 2 + i] * SV[v].v; if ((SV[v].at += k) >= SV[v].len) SV[v].p = 0; }
    pthread_mutex_unlock(&SL); for (int i = 0; i < SBLK * 2; i++) b[i] = m[i] > 32767 ? 32767 : m[i] < -32768 ? -32768 : (int16_t)m[i]; int r = s_put(b); pthread_mutex_lock(&SL); if (r < 0) { s_code = r; break; } }
  s_close(); s_port = -1; s_run = 0; memset(SV, 0, sizeof SV); pthread_mutex_unlock(&SL); return 0;
}
/* 0 playing, 1 playing one of the player's own, else what the system said */
static int snd_play(const char *n, float vol) {
  pthread_mutex_lock(&SL); wavs *w = snd_get(n); int r = -1; if (!w) goto out; s_last = time(0);
  if (!s_run) { s_port = s_open(); if (s_port < 0) { r = s_code = s_port; s_port = -1; goto out; } s_code = 0; pthread_t t; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED); s_run = 1; if (pthread_create(&t, &a, snd_run, 0)) { s_close(); s_port = -1; s_run = 0; goto out; } }
  { int v = 0; for (int i = 0; i < 8; i++) { if (!SV[i].p) { v = i; break; } if (SV[i].at > SV[v].at) v = i; } SV[v].at = 0; SV[v].len = w->len; SV[v].v = vol; SV[v].p = w->p; } r = w->own;
out: pthread_mutex_unlock(&SL); return r;
}
/* only for a page open on the PS5 itself: a phone plays its own */
static int same_box(int s) { struct sockaddr_in a, b; socklen_t n = sizeof a, m = sizeof b; return !getpeername(s, (void *)&a, &n) && !getsockname(s, (void *)&b, &m) && a.sin_addr.s_addr == b.sin_addr.s_addr; }

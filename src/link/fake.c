/* stand-ins for the console, so the rest can be tried on a PC: plays test.h264 (Annex B, one access unit per AUD) and a tone */
#include "platform/ps5/capture.h"
#include "platform/ps5/pad.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
struct ps_capture { uint8_t *d; size_t n, at; double next, anext, ph; int aud; };
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
int ps_capture_set_video_mode(uint32_t r, uint32_t t) { fprintf(stderr, "mode %u %u\n", r, t); return 0; } int ps_capture_set_codec(uint32_t c) { return 0; } void ps_capture_set_ten_bit(uint32_t t) {} void ps_capture_set_opening_bitrate(uint32_t a, uint32_t p) {} void ps_capture_set_reopening(int on) {} int ps_capture_stuck(void) { return 0; }
int ps_capture_last_failure(const char **s) { *s = "test"; return 1; } int ps_capture_headers(ps_capture *s, void *d, size_t c) { return 0; } int ps_capture_request_keyframe(ps_capture *s) { s->at = 0; return 0; } int ps_capture_set_bitrate(ps_capture *s, uint32_t a, uint32_t p) { fprintf(stderr, "rate %u\n", a); return 0; }
int ps_capture_open(ps_capture **o) { ps_capture *s = calloc(1, sizeof *s); FILE *f = fopen(getenv("LK_VIDEO"), "rb"); if (!f) return -1; fseek(f, 0, 2); s->n = ftell(f); rewind(f); s->d = malloc(s->n); fread(s->d, 1, s->n, f); fclose(f); s->next = s->anext = now(); *o = s; return 0; } int ps_capture_open_or_fall_back(ps_capture **o) { return ps_capture_open(o); }
int ps_capture_read(ps_capture *s, void *d, size_t c, uint8_t x[0x70]) { if (now() < s->next) return 0; s->next += 1 / 60.; size_t e = s->at + 5; while (e + 5 < s->n && !(s->d[e] == 0 && s->d[e + 1] == 0 && s->d[e + 2] == 0 && s->d[e + 3] == 1 && s->d[e + 4] == 9)) e++; if (e + 5 >= s->n) e = s->n; size_t n = e - s->at; memcpy(d, s->d + s->at, n); s->at = e >= s->n ? 0 : e; return (int)n; }
int ps_capture_audio_open_ex(ps_capture *s, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint8_t f) { return 0; } int ps_capture_audio_close(ps_capture *s) { return 0; } int ps_capture_close(ps_capture *s) { free(s->d); free(s); return 0; }
int ps_capture_audio_read(ps_capture *s, void *d, size_t c, uint8_t h[0x10]) { if (now() < s->anext) return 0; s->anext += 1024 / 48000.; float *f = d; for (int i = 0; i < 1024; i++) { f[2 * i] = f[2 * i + 1] = .3f * sin(s->ph); s->ph += 2 * M_PI * 440 / 48000; } return 8192; }
struct ps_pad { int x; }; uint32_t ps_pad_default_user(void) { return 1; } int ps_pad_open(uint32_t u, ps_pad **o) { *o = calloc(1, 4); return 0; } int ps_pad_send(ps_pad *p, const ps_pad_state *s) { fprintf(stderr, "pad %x %d %d %d %d %d %d\n", s->buttons, s->lx, s->ly, s->rx, s->ry, s->l2, s->r2); p->x = !!(s->buttons & PS_PAD_CROSS); return 0; } int ps_pad_set_touch(ps_pad *p, uint8_t n, const ps_pad_touch t[2]) { if (n) fprintf(stderr, "touch %d %d\n", t[0].x, t[0].y); return 0; } int ps_pad_read_output(ps_pad *p, ps_pad_output *o) { o->motors[0] = p->x * 200; return 0; } int ps_pad_close(ps_pad *p) { free(p); return 0; }
int ps_user_service_ready(void) { return 0; } int sceUserServiceGetForegroundUser(int *u) { *u = 1; return 0; }

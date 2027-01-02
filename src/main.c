#include <math.h>
/* MADHOUSE - PC mods for PlayStation 5, on the PlayStation 5.
 * Finds your games, learns their files, fits PC mods to them and layers the result over the
 * game through ShadowMount+. Game files are never changed.
 * Copyright (C) 2026 StoneByte. SPDX-License-Identifier: GPL-3.0-or-later. See NOTICE. */
#include "core.h"
#include "assets.h"
static void note(const char *f, ...); static void join_set(const char *tid, int v); static int join_wait(const char *tid);
#define PORT 6660
#define TILE "FAKE66600"
#define TILEV HOME "/tile4"                      /* changes when the home screen has something new to pick up */
#ifndef MH_VERSION
#define MH_VERSION "0.9.55"
#endif
static char ip[64]; static volatile int running = 1; static int lfd = -1;

/* ---------------- console access, looked up at run time ---------------- */
#ifdef MOCK
#define UPSITE_ "https://raw.githubusercontent.com/FrostyHostMC/MADHOUSE/main/"
static void note_out(const char *f, ...) { va_list a; va_start(a, f); printf("[TOAST] "); vprintf(f, a); puts(""); fflush(stdout); va_end(a); }
static int fetchp(const char *url, const char *post, sb *mem, const char *file, double want, char *err, size_t en);
static int fetchm(const char *url, const char *post, sb *mem, const char *file, double want, char *err, size_t en) {
  char pf[] = "/tmp/mhpXXXXXX", px[80] = ""; if (post) { int k = mkstemp(pf); if (write(k, post, strlen(post)) < 0) {} close(k); snprintf(px, sizeof px, "--data-binary @%s", pf); }
  char c[2600], t[] = "/tmp/mhfXXXXXX", u[1024]; const char *b = getenv("GB_BASE"); snprintf(u, sizeof u, "%s", url); if (b && !strncmp(url, "https://gamebanana.com", 22)) snprintf(u, sizeof u, "%s%s", b, url + 22); if (b && !strncmp(url, "https://raw.githubusercontent.com/FrostyHostMC/MADHOUSE/", 56)) snprintf(u, sizeof u, "%s/upsha/%s", b, url + 56); if (b && !strncmp(url, UPSITE_, sizeof UPSITE_ - 1)) snprintf(u, sizeof u, "%s/up/%s", b, url + sizeof UPSITE_ - 1); if (b && !strncmp(url, "https://api.github.com", 22)) snprintf(u, sizeof u, "%s%s", b, url + 22); if (b && !strncmp(url, "https://github.com/ItsJokerZz/", 30)) snprintf(u, sizeof u, "%s/gh/%s", b, url + 30); if (b && !strncmp(url, "https://api.nexusmods.com", 25)) snprintf(u, sizeof u, "%s%s", b, url + 25); (void)want;
  int fd = mkstemp(t); close(fd); if (strchr(u, '\'')) return -1; snprintf(c, sizeof c, "curl -gsSfL --noproxy '*' %s -o '%s' '%s'", px, file ? file : t, u);
  int bad = system(c); if (post) unlink(pf); if (bad) { snprintf(err, en, "Couldn't download that"); unlink(t); return -1; }
  if (mem) { size_t n; char *s = slurp(t, 16 << 20, &n); if (s) sbn(mem, s, n); free(s); } unlink(t); return 0;
}
static int fetch(const char *url, sb *mem, const char *file, double want, char *err, size_t en) { return fetchp(url, 0, mem, file, want, err, en); }
static void tile_register(void) { printf("[TILE] registered\n"); }
static int big_app(char *tid) { char *t = slurp(ROOTFS "/bigapp", 40, 0); *tid = 0; if (t) sscanf(t, "%15s", tid); int r = t && *tid ? 77 : 0; free(t); return r; }
static int close_app(int id) { printf("[KILL] %d\n", id); unlink(ROOTFS "/bigapp"); return 0; }
static int launch(const char *id) { printf("[LAUNCH] %s\n", id); fflush(stdout); spit(ROOTFS "/bigapp", id, strlen(id)); return 0; }
static void console_init(void) {}
#include "roots.h"
#include "net2.h"
static int fetchp(const char *url, const char *post, sb *mem, const char *file, double want, char *err, size_t en) {   /* NET2 "port dnsport": test the second way against local servers */
  const char *e = getenv("NET2"); if (!e) return fetchm(url, post, mem, file, want, err, en); sscanf(e, "%d %d", &n2_port, &n2_dnsport); n2_doh[0][0] = n2_doh[1][0] = "127.0.0.1"; char e2[200] = ""; if (!n2_fetch(url, post, mem, file, want, e2, sizeof e2)) return 0; snprintf(err, en, "Couldn't reach the site: %s", e2); return -1;
}
#else
#include "ps4.h"
typedef struct { char pad[45]; char msg[3075]; } notify_t;
int sceUserServiceInitialize(void *);
/* the SDK's way into system memory isn't safe from two threads at once; everything here that uses it takes KL */
static pthread_mutex_t KL;                       /* recursive, set up first thing in console_init */
static void *sym(const char *n) { pthread_mutex_lock(&KL); void *p = dlsym(RTLD_DEFAULT, n); if (!p) p = (void *)kernel_dynlib_dlsym(getpid(), 0x2001, n); pthread_mutex_unlock(&KL); if (!p) printf("madhouse: %s missing\n", n); return p; }
#ifndef MH_PS4
/* The messages downloads use: top right, with a picture. The console's own notification service takes them as JSON. Anything wrong here
 * and the plain message at the top left is used instead. Template from John Tornblom's SDK sample by LightningMods */
#define ICONF HOME "/notify.png"
static int note_card(const char *t) {
  static int (*send_)(int, _Bool, const char *); static int tried, no; static pthread_mutex_t nl = PTHREAD_MUTEX_INITIALIZER; if (isfile(HOME "/plain-messages")) return -1; pthread_mutex_lock(&nl);
  if (!tried) { tried = 1; size_t z = 0; char *o = slurp(ICONF, 1 << 20, &z); if (!o || z != notify_png_len || memcmp(o, a_notify_png, z)) { mkdirs(HOME); spit(ICONF, a_notify_png, notify_png_len); } free(o); chmod(ICONF, 0644); pthread_mutex_lock(&KL); void *h = dlopen("libSceNotification.sprx", RTLD_LAZY); if (h) send_ = dlsym(h, "sceNotificationSend"); pthread_mutex_unlock(&KL); if (!send_) printf("madhouse: no message cards on this console\n"); }
  int r = -1; if (send_ && no < 3) { char line[600]; size_t k = 0; for (const char *q = t; *q && k < sizeof line - 3; q++) { if (*q == '\n') { if (k && !strchr(".:,!?", line[k - 1])) line[k++] = ','; line[k++] = ' '; } else line[k++] = *q; } line[k] = 0; time_t now = time(0); struct tm tm; gmtime_r(&now, &tm); char when[40]; strftime(when, sizeof when, "%Y-%m-%dT%H:%M:%S.000Z", &tm); static unsigned seq; sb b = { 0 };
#define ICO "\"icon\":{\"type\":\"Url\",\"parameters\":{\"url\":\"/user" ICONF "\"}}"
    sbs(&b, "{\"rawData\":{\"viewTemplateType\":\"InteractiveToastTemplateB\",\"channelType\":\"Downloads\",\"useCaseId\":\"IDC\",\"toastOverwriteType\":\"No\",\"isImmediate\":true,\"priority\":100,\"viewData\":{" ICO ",\"message\":{\"body\":"); sbj(&b, line); sbs(&b, "},\"subMessage\":{\"body\":\"MADHOUSE\"},\"actions\":[]},\"platformViews\":{\"previewDisabled\":{\"viewData\":{" ICO ",\"message\":{\"body\":"); sbj(&b, line); sbf(&b, "}}}}},\"createdDateTime\":\"%s\",\"localNotificationId\":\"%u\"}", when, 0x4D480000u + ((unsigned)now * 64u + seq++ % 64u) % 0x7FFFFFu);
    if (b.s) r = send_(0xFE, 1, b.s); free(b.s); if (r) { no++; printf("madhouse: message card refused: %x\n", (unsigned)r); } else no = 0; }
  pthread_mutex_unlock(&nl); return r;
}
#else
static int note_card(const char *t) { (void)t; return -1; }
#endif
static void note_out(const char *f, ...) {
  static int (*fn)(int, notify_t *, size_t, int); static int tried; notify_t n; va_list a; memset(&n, 0, sizeof n); va_start(a, f); vsnprintf(n.msg, sizeof n.msg, f, a); va_end(a); if (!note_card(n.msg)) return;
  if (!tried) { tried = 1; fn = sym("sceKernelSendNotificationRequest"); } if (fn) fn(0, &n, sizeof n, 0);
}
/* Plain blocking HTTP/1.1. libSceHttp2 ties itself to the thread that set it up, and requests here come from many threads. */
#include "roots.h"
typedef struct { const char *ptr; size_t size; } ssl_data;
int sceNetInit(void); int sceNetPoolCreate(const char *, int, int); int sceSslInit(size_t); int sceSslLoadCert(int, int, const ssl_data **, const ssl_data *, const ssl_data *);
int sceHttpInit(int, int, size_t); int sceHttpCreateTemplate(int, const char *, int, int); int sceHttpSetAutoRedirect(int, int); int sceHttpSetResponseHeaderMaxSize(int, size_t);
int sceHttpSetResolveTimeOut(int, uint32_t); int sceHttpSetConnectTimeOut(int, uint32_t); int sceHttpSetSendTimeOut(int, uint32_t); int sceHttpSetRecvTimeOut(int, uint32_t);
int sceHttpCreateConnectionWithURL(int, const char *, int); int sceHttpDeleteConnection(int); int sceHttpCreateRequestWithURL2(int, const char *, const char *, uint64_t); int sceHttpDeleteRequest(int);
int sceHttpAddRequestHeader(int, const char *, const char *, int); int sceHttpSendRequest(int, const void *, size_t); int sceHttpGetStatusCode(int, int *); int sceHttpReadData(int, void *, size_t);
static int h_tmpl = -1, h_err; static char h_step[24] = "start";
static void net_init(void) {
#define NS(x, n) if (h_err >= 0) { snprintf(h_step, sizeof h_step, n); int r_ = (x); if (r_ < 0) h_err = r_; }
  int pool = -1, ssl = -1, http = -1; h_err = 0; sceNetInit(); NS(pool = sceNetPoolCreate("madhouse", 64 * 1024, 0), "net"); NS(ssl = sceSslInit(1024 * 1024), "ssl");
  if (h_err >= 0) { static ssl_data d[sizeof ROOTS / sizeof *ROOTS]; static const ssl_data *l[sizeof ROOTS / sizeof *ROOTS]; int n = sizeof ROOTS / sizeof *ROOTS; for (int i = 0; i < n; i++) { d[i].ptr = ROOTS[i]; d[i].size = strlen(ROOTS[i]); l[i] = &d[i]; } int r = sceSslLoadCert(ssl, n, l, 0, 0); if (r) printf("madhouse: certificates 0x%x\n", r); }
  NS(http = sceHttpInit(pool, ssl, 512 * 1024), "http"); NS(h_tmpl = sceHttpCreateTemplate(http, "MADHOUSE/" MH_VERSION, 2, 1), "template"); if (h_err < 0) { h_tmpl = -1; return; }
  sceHttpSetAutoRedirect(h_tmpl, 1); sceHttpSetResponseHeaderMaxSize(h_tmpl, 32 * 1024); sceHttpSetResolveTimeOut(h_tmpl, 15000000); sceHttpSetConnectTimeOut(h_tmpl, 15000000); sceHttpSetSendTimeOut(h_tmpl, 20000000); sceHttpSetRecvTimeOut(h_tmpl, 30000000);
}
static int fetch1(const char *url, const char *post, sb *mem, const char *file, double want, char *err, size_t en) {
  static __thread char *b; int code = 0, n = -1, rc = -1, c = -1, r = -1; FILE *f = 0; double got = 0; time_t last = 0; if (!b) b = malloc(262144); size_t pn = post ? strlen(post) : 0;
  if (h_tmpl < 0 || !b) { snprintf(err, en, "The PS5's download service didn't start (%s 0x%x)", h_step, h_err); return 1; }
  if ((c = sceHttpCreateConnectionWithURL(h_tmpl, url, 0)) < 0) { snprintf(err, en, "That link doesn't work (0x%x)", c); return -1; }
  if ((r = sceHttpCreateRequestWithURL2(c, post ? "POST" : "GET", url, pn)) < 0) { snprintf(err, en, "That link doesn't work (0x%x)", r); sceHttpDeleteConnection(c); return -1; }
  if (post) { sceHttpAddRequestHeader(r, "Content-Type", "application/json", 0); sceHttpAddRequestHeader(r, "Application-Name", "MADHOUSE", 0); sceHttpAddRequestHeader(r, "Application-Version", MH_VERSION, 0); }
  if ((n = sceHttpSendRequest(r, post, pn)) || (n = sceHttpGetStatusCode(r, &code))) { uint32_t e = n; snprintf(err, en, "%s (0x%x)", (e >> 8 & 0xff) == 0x1 && e >> 16 == 0x8041 ? "No internet, or the PS5's DNS is blocking the site" : "Couldn't reach the site. Check the PS5's internet and DNS", e); rc = 1; }
  else if (code != 200) snprintf(err, en, "The site answered with error %d", code);
  else if (file && !(f = fopen(file, "wb"))) snprintf(err, en, "Couldn't save the download");
  else {
    while ((n = sceHttpReadData(r, b, 262144)) > 0) { got += n; if (f && fwrite(b, 1, n, f) != (size_t)n) { n = -1; break; } if (mem) { if (mem->n > (16u << 20)) break; sbn(mem, b, n); } if (f && time(0) != last) { last = time(0); job(want > 0 ? (int)(got * 100 / want) : -1, "Downloading: %.0f MB", got / 1e6); } }
    if (n < 0) snprintf(err, en, "The download stopped early"); else rc = 0;
  }
  if (f && fclose(f)) rc = -1; sceHttpDeleteRequest(r); sceHttpDeleteConnection(c); return rc;
}
#include "net2.h"
static int fetchp(const char *url, const char *post, sb *mem, const char *file, double want, char *err, size_t en) {
  static time_t skip; int r = time(0) < skip ? 1 : fetch1(url, post, mem, file, want, err, en); if (r <= 0) return r; char e2[200] = ""; printf("madhouse: %s; trying the other way\n", err);
  if (!n2_fetch(url, post, mem, file, want, e2, sizeof e2)) { skip = time(0) + 600; return 0; } snprintf(err, en, "Couldn't reach the site: %s", *e2 ? e2 : "no connection"); return -1;
}
static int fetch(const char *url, sb *mem, const char *file, double want, char *err, size_t en) { return fetchp(url, 0, mem, file, want, err, en); }
static void tile_register(void) {                 /* 14.xx may only offer InstallAll, which wants ShellCore's identity */
  int (*init)(void) = sym("sceAppInstUtilInitialize"), (*dir)(const char *, const char *, void *) = sym("sceAppInstUtilAppInstallTitleDir"), (*all)(void *) = sym("sceAppInstUtilAppInstallAll"); int rc = -1; pid_t me = getpid();
  pthread_mutex_lock(&KL); uint64_t was = kernel_get_ucred_authid(me); if (init) init();
  if (dir) rc = dir(TILE, "/user/app/", 0);
  if (rc && (uint32_t)rc != 0x80990002u && (dir || all) && was) {
    kernel_set_ucred_authid(me, 0x3800000000000010ULL); if (dir) rc = dir(TILE, "/user/app/", 0); if (rc && (uint32_t)rc != 0x80990002u && all) rc = all(0);
    for (int i = 0; i < 3; i++) { kernel_set_ucred_authid(me, was); if (kernel_get_ucred_authid(me) == was) break; }
  }
  pthread_mutex_unlock(&KL); printf("madhouse: tile 0x%x\n", rc); if (rc && (uint32_t)rc != 0x80990002u) note("MADHOUSE is running, but its icon couldn't be added (0x%x)", rc);
}
typedef struct { uint32_t size, user, opt; uint64_t crash; uint32_t check; } launch_t;
int sceUserServiceGetForegroundUser(uint32_t *); int sceKernelGetAppInfo(pid_t, void *);
#ifndef MH_PS4
int sceSystemServiceGetAppIdOfRunningBigApp(void); int sceSystemServiceKillApp(int, int, int, int); int sceSystemServiceLaunchApp(const char *, const char **, launch_t *);
#endif
/* what has the screen: a game, or the browser this page is open in. 0 when nothing has */
static int big_app(char *tid) {
  *tid = 0; int id = sceSystemServiceGetAppIdOfRunningBigApp(); if (id <= 0) return 0; int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0 }; size_t z = 0; if (sysctl(mib, 4, 0, &z, 0, 0)) return id; z += 1 << 16; uint8_t *b = malloc(z); if (!b) return id; if (sysctl(mib, 4, b, &z, 0, 0)) { free(b); return id; }
  for (uint8_t *q = b; q + 76 <= b + z && !*tid;) { int k; memcpy(&k, q, 4); if (k < 76 || q + k > b + z) break; pid_t p; memcpy(&p, q + 72, 4); union { char c[256]; uint32_t id; } a; memset(&a, 0, sizeof a); if (!sceKernelGetAppInfo(p, &a) && a.id == (uint32_t)id) snprintf(tid, 16, "%.9s", a.c + 16); q += k; }
  free(b); return id;
}
static int close_app(int id) { return sceSystemServiceKillApp(id, -1, 0, 0); }
static int launch(const char *id) {                /* the new app's number, or a negative error */
  launch_t c; memset(&c, 0, sizeof c); c.size = sizeof c; const char *av[1] = { 0 }; uint32_t u = 0; int have = !sceUserServiceGetForegroundUser(&u) && u && u != 0xFFFFFFFFu; c.user = u; return sceSystemServiceLaunchApp(id, av, have ? &c : 0);
}
static void console_init(void) { pthread_mutexattr_t a; pthread_mutexattr_init(&a); pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE); pthread_mutex_init(&KL, &a); sceUserServiceInitialize(0); net_init(); }
#endif
static int net_fetch(const char *url, const char *file, char *err, size_t en) { return fetch(url, 0, file, 0, err, en); }
#include <lzma.h>
static void reply(int s, int code, const char *type, const void *b, size_t n); static void text(int s, int code, const char *t);
static int nx_here(void), nx_ver(void);
#include "uecheck.h"
static double s_now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
#include "logs.h"
static int nx_count(const game *g);
static void tile(void) {
  static const char J[] = "{\"applicationCategoryType\":66048,\"titleId\":\"" TILE "\",\"deeplinkUri\":\"http://127.0.0.1:6660/\",\"localizedParameters\":{\"defaultLanguage\":\"en-US\",\"en-US\":{\"titleName\":\"MADHOUSE\"}}}";
  const char *d = ROOTFS "/user/app/" TILE "/sce_sys", *m = ROOTFS "/user/appmeta/" TILE; char p[P]; int have = isfile(ROOTFS "/user/appmeta/" TILE "/icon0.png") && isfile(TILEV);
  uint8_t *pic = 0; size_t pn = 3840 * 2160 + 148, in = 0, out = 0; uint64_t lim = 256u << 20; struct stat st;
  const char *D[] = { d, m }; for (int i = 0; i < 2; i++) { mkdirs(D[i]); snprintf(p, sizeof p, "%s/icon0.png", D[i]); spit(p, a_icon_png, icon_png_len); snprintf(p, sizeof p, "%s/param.json", D[i]); spit(p, J, sizeof J - 1);
    for (int k = 0; k < 2; k++) {                  /* pic0: behind the icon on the home screen. pic1: while it opens */
      snprintf(p, sizeof p, "%s/pic%d.dds", D[i], k); if (have && !stat(p, &st) && (size_t)st.st_size == pn) continue;
      if (!pic && !(pic = malloc(pn))) break; in = out = 0; lim = 256u << 20;
      if (lzma_stream_buffer_decode(&lim, 0, 0, k ? a_pic1 : a_pic0, &in, k ? pic1_len : pic0_len, pic, &out, pn) != LZMA_OK || out != pn) { printf("madhouse: no background\n"); break; }
      spit(p, pic, pn); } }
  free(pic); if (!have) { tile_register(); unlink(HOME "/tile3"); spit(TILEV, "1", 1); }
}

/* ---------------- one worker, one job at a time ---------------- */
typedef struct jobt { char act[16], tid[16], mid[32], a[1100], name[2100]; double size; struct jobt *next; } jobt;
static jobt *jq; static pthread_cond_t jc = PTHREAD_COND_INITIALIZER; static int busy;
static void push(jobt j) { jobt *n = malloc(sizeof j); if (!n) return; *n = j; n->next = 0; pthread_mutex_lock(&GL); jobt **t = &jq; while (*t) t = &(*t)->next; *t = n; pthread_cond_signal(&jc); pthread_mutex_unlock(&GL); }
static uint32_t crcfile(const char *p) { FILE *f = fopen(p, "rb"); uint32_t h = 2166136261u; static uint8_t b[262144]; size_t n; if (!f) return 0; while ((n = fread(b, 1, sizeof b, f))) for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 16777619u; } fclose(f); return h; }
static int part_running(void);
static int replan(const game *g, mod *md) { gmap *m = map_load(g->id); if (!m) return -1; char r[P]; moddir(r, g->id, md->id, "files"); plan p; make_plan(g, m, r, md, &p); plan_save(g->id, md, &p); plan_free(&p); map_done(m); return 0; }
#define PLANV MH_VERSION
static void replan_all(void) {                    /* a new version judges the mods that are already here again; what is on stays on */
  char *t = slurp(HOME "/planned", 20, 0); int same = t && !strcmp(t, PLANV); free(t); if (same) return;
  for (int i = 0; i < NG; i++) { game g; char id[16]; snprintf(id, sizeof id, "%s", GM[i].id); if (!getgame(id, &g)) continue; mod *ms; int n = mods_of(id, &ms); for (int k = 0; k < n; k++) if (!replan(&g, &ms[k])) mod_save(id, &ms[k]); free(ms); } spit(HOME "/planned", PLANV, strlen(PLANV));
}
static size_t ue_elf_size(void) { return ue_elf_len; }
static size_t gta4_dll_size(void) { return gta4_dll_len; } static size_t cpplib_size(void) { return cpplib_len; }
static uint8_t *unxz(const uint8_t *d, size_t n, size_t *on) { uint64_t lim = 64 << 20; size_t in = 0, out = 0, cap = 2 << 20; uint8_t *o = malloc(cap); if (!o || lzma_stream_buffer_decode(&lim, 0, 0, d, &in, n, o, &out, cap) != LZMA_OK) { free(o); return 0; } *on = out; return o; }
/* ---------------- mods switch themselves off after a restart, or when MADHOUSE or the game is deleted ---------------- */
#define BOOTF UEDIR "/boot"
static long long boot_time(void) {                /* when the console was last started; 0 = unknown */
#ifdef MOCK
  char *t = slurp(ROOTFS "/boottime", 40, 0); long long v = t ? atoll(t) : 0; free(t); return v;
#else
  struct timeval tv = { 0, 0 }; size_t n = sizeof tv; return sysctlbyname("kern.boottime", &tv, &n, 0, 0) ? 0 : (long long)tv.tv_sec;
#endif
}
static void boot_stamp(void) { long long b = boot_time(); char t[40]; if (!b) return; static long long last; if (b == last && isfile(BOOTF)) return; mkdirs(UEDIR); chmod(UEDIR, 0777); if (!spit(BOOTF, t, snprintf(t, sizeof t, "%lld\n", b))) { chmod(BOOTF, 0666); last = b; } }
#define TF(n) (snprintf(p, sizeof p, HOME "/mods/%s/" n, tid), p)
/* Mods stay on over a restart, unless the player wants them off, or the console went down while that game ran with them */
static int is_auto(const char *tid) { char p[P]; snprintf(p, sizeof p, HOME "/index/%s.restart-off", tid); return !isfile(p); }
static int went_down(const char *tid) { char p[P]; return isfile(TF("in-game")) || isfile((snprintf(p, sizeof p, UEDIR "/%s/locked", tid), p)); }
static int off_game(game *g, const char *reason) {   /* everything off, but remember what was on */
  const char *tid = g->id; char p[P], ds[P], dr[P], why[220] = ""; mod *ms; int n = mods_of(tid, &ms), on = 0, f, c; sb b = { 0 }; sbf(&b, "%s\n", reason); for (int i = 0; i < n; i++) if (ms[i].on) { on++; sbf(&b, "%s\n", ms[i].id); }
  snprintf(ds, sizeof ds, UEDIR "/%s/display.set", tid); snprintf(dr, sizeof dr, HOME "/mods/%s/resume.set", tid); int pic = isfile(ds); if (!on && !pic) { free(b.s); free(ms); return 0; }
  mkdirs(TF("")); spit(TF("resume"), b.s, b.n); free(b.s); if (pic) copyfile(ds, dr); else unlink(dr); for (int i = 0; i < n; i++) if (ms[i].on) { ms[i].on = 0; mod_save(tid, &ms[i]); ms[i].on = 2; } unlink(ds);
  int r = apply(g, why, sizeof why, &f, &c); if (r) { for (int i = 0; i < n; i++) if (ms[i].on == 2) { ms[i].on = 1; mod_save(tid, &ms[i]); } if (pic) copyfile(dr, ds); unlink(dr); unlink(TF("resume")); } free(ms); return r ? -1 : 1;
}
static int locked(const char *tid);
static void forget_resume(const char *tid) { char p[P]; unlink(TF("resume")); unlink(TF("in-game")); unlink(TF("resume.set")); }
static int due(int push_back) {                    /* games still waiting to be switched off */
  DIR *d = opendir(HOME "/mods"); struct dirent *e; int k = 0; while (d && (e = readdir(d))) { const char *tid = e->d_name; char p[P]; if (!okid(tid) || !isfile(TF("switch-off"))) continue; if (push_back) { game g; char *w = slurp(p, 40, 0); if (!getgame(tid, &g)) unlink(p); else if (off_game(&g, w && *w ? w : "restart") >= 0) unlink(TF("switch-off")); else k++; free(w); } else k++; } if (d) closedir(d); return k;
}
static int mark_off(const char *reason, int even_auto) {
  int k = 0; const char *R[] = { HOME "/mods", UEDIR }; for (int q = 0; q < 2; q++) { DIR *d = opendir(R[q]); struct dirent *e; while (d && (e = readdir(d))) { const char *tid = e->d_name; char p[P]; if (!okid(tid) || (!even_auto && is_auto(tid) && !went_down(tid))) continue; mod *ms; int n = mods_of(tid, &ms), on = 0; for (int i = 0; i < n; i++) on += ms[i].on; free(ms); snprintf(p, sizeof p, UEDIR "/%s/display.set", tid); if (!on && !isfile(p)) continue; mkdirs(TF("")); if (!isfile(TF("switch-off"))) k++; spit(p, reason, strlen(reason)); } if (d) closedir(d); } return k;
}
/* a game that was deleted from the console leaves nothing behind that could load */
static int missing_soon;
#ifdef MOCK
#define MISS_WAIT 1
#else
#define MISS_WAIT 300                              /* drives and ShadowMount+ can be slow to come back after a restart */
#endif
static void gone_games(void) {
  missing_soon = 0;
  const char *R[] = { HOME "/active", UEDIR }; for (int q = 0; q < 2; q++) { DIR *d = opendir(R[q]); struct dirent *e; while (d && (e = readdir(d))) { const char *tid = e->d_name; game g; char p[P], w[P]; if (!okid(tid)) continue; if (getgame(tid, &g)) { snprintf(p, sizeof p, UEDIR "/%s/missing", tid); unlink(p); continue; } snprintf(p, sizeof p, UEDIR "/%s/where", tid); char *t = slurp(p, P - 1, 0); int old4 = strncmp(tid, "PPSA", 4) != 0; if (!t && !old4) continue; snprintf(w, sizeof w, "%s", t ? t : ""); free(t);   /* PS4 games from an earlier version are let go */
      if (old4) ; else if (!NG || !*w || !strncmp(w, ROOTFS "/mnt/", strlen(ROOTFS "/mnt/")) || isdir(w) || isfile(w)) continue;   /* on a drive that may come back, or only hidden */
      if (!old4) { struct stat ms_; snprintf(p, sizeof p, UEDIR "/%s/missing", tid); if (stat(p, &ms_)) { spit(p, "1", 1); missing_soon = 1; continue; } if (time(0) - ms_.st_mtime < MISS_WAIT) { missing_soon = 1; continue; } }
      own_file(tid, p); t = slurp(p, 8192, 0); if (t) { layer_undo(t); own_drop(tid); free(t); }
      mod *ms; int n = mods_of(tid, &ms); for (int i = 0; i < n; i++) if (ms[i].on) { ms[i].on = 0; mod_save(tid, &ms[i]); } free(ms); snprintf(p, sizeof p, UEDIR "/%s", tid); rmtree(p); forget_resume(tid); printf("madhouse: %s was deleted, its mods are off\n", tid); }
    if (d) closedir(d); }
}
static void where_is(const game *g) { char p[P]; snprintf(p, sizeof p, UEDIR "/%s", g->id); mkdirs(p); chmod(p, 0777); snprintf(p, sizeof p, UEDIR "/%s/where", g->id); spit(p, g->path, strlen(g->path)); }
static void made(const game *g);
static int apr_used(const game *g);
static int up_start(const uint8_t *d, size_t n);
/* Scripts for VISE need one file of it inside the loader. It comes from VISE's own release, and goes again when nothing needs it */
#define VISE_V "1.3.0"
static int lo_script(const char *man, char *why, size_t wn) {
#define VROOT ROOTFS "/data/GTAVI-MODS"
  char *t = slurp(man, 8 << 20, 0); int need = t && strstr(t, ".luau"); int own = t && strcasestr(t, "vise-luau.asi"); free(t); static const char O[] = VROOT "/VISE/plugins/vise-luau.asi", K[] = HOME "/tools/vise-luau.asi", M[] = HOME "/index/vise.ours"; *why = 0;
  if (!need || own) { if (isfile(M)) { unlink(O); rmdir(VROOT "/VISE/plugins"); rmdir(VROOT "/VISE"); unlink(M); } return 0; } if (isfile(O)) return 0; sib_t s = { "vise-luau.asi", 0 }; walk(VROOT, "", 0, sib_cb, &s); if (s.hit) return 0;
  if (!isfile(K)) { char z[] = HOME "/tools/vise.zip", d[] = HOME "/tmp/vise", e[200] = "", got[65] = ""; size_t n = 0; job(-1, "Getting VISE for these scripts"); mkdirs(HOME "/tools"); if (net_fetch("https://github.com/letilav0/VISE/releases/download/v" VISE_V "/VISE-Runner-Bundle-" VISE_V "-windows-x64.zip", z, e, sizeof e)) { unlink(z); snprintf(why, wn, "But its scripts need VISE, and MADHOUSE couldn't download it (%s). Switch the mod off and on to try again.", *e ? e : "no connection"); return -1; }
    rmtree(d); mkdirs(d); int bad = unpack(z, d, e, sizeof e) < 0; unlink(z); uint8_t *b = bad ? 0 : (uint8_t *)slurp(HOME "/tmp/vise/VISE-Runner-Bundle-" VISE_V "-windows-x64/plugins/vise-luau.asi", 32 << 20, &n); if (b) sha256_hex(b, n, got); if (!b || strcmp(got, "1e3912e8090abcdc71e42529e6539ca9b6fde45050a1eae55e233efd5a63be13") || spit(K, b, n)) bad = 1; free(b); rmtree(d); if (bad) { unlink(K); snprintf(why, wn, "But its scripts need VISE, and the download wasn't what it should be."); return -1; } }
  if (mkparent(O) || copyfile(K, O)) { snprintf(why, wn, "But VISE, which its scripts need, couldn't be put in place."); return -1; } chmod(O, 0666); spit(M, "1", 1); return 0;
}
#include "codx.h"
/* CoD-x starts with a game once the plugin list of nexHEN or GoldHEN names it there. Only our own line comes and goes */
static int plug_rule(const char *ini, const char *id, const char *plug, const char *bare, int on) {
  char h[24]; snprintf(h, sizeof h, "[%s]", id); char *t = slurp(ini, 1 << 20, 0); sb b = { 0 }; int in_ = 0, all = 0, have = 0, put = 0;
  for (char *l = t; l && *l;) { size_t n = strcspn(l, "\n"); char q[P]; snprintf(q, sizeof q, "%.*s", (int)(n < P - 1 ? n : P - 1), l); char *z = q; while (isspace((uint8_t)*z)) z++; z[strcspn(z, "\r;#")] = 0; for (size_t k = strlen(z); k && isspace((uint8_t)z[k - 1]);) z[--k] = 0; const char *at = strcasestr(z, bare); int is = at && (at == z || at[-1] == '/');
    if (*z == '[') { in_ = !strcasecmp(z, h); all = !strcasecmp(z, "[default]"); } else if (is && (in_ || all)) { if (!on && in_ && !strcmp(z, plug)) { l += n + (l[n] == '\n'); continue; } have |= !strcmp(z, plug) || (strchr(plug, '?') ? strstr(z, "?autoload") != 0 : 1); if (!have && in_ && on) { sbf(&b, "%s\n", plug); have = put = 1; l += n + (l[n] == '\n'); continue; } }
    sbn(&b, l, n); sbs(&b, "\n"); if (*z == '[' && in_ && on && !put && !strstr(t, bare)) { sbf(&b, "%s\n", plug); have = put = 1; } l += n + (l[n] == '\n'); }
  if (on && !have) sbf(&b, "%s%s\n%s\n", b.n ? "\n" : "", h, plug); char bk[P]; snprintf(bk, sizeof bk, "%s.before-madhouse", ini); if (t && !isfile(bk)) copyfile(ini, bk); int r = (!t || strlen(t) != b.n || memcmp(t, b.s, b.n)) && (t || on) ? spit(ini, b.s ? b.s : "", b.n) : 0; free(b.s); free(t); return r;
}
static int cod_busy(const char *ini, const char *id) { char *t = slurp(ini, 1 << 20, 0), *sv, h[24]; snprintf(h, sizeof h, "[%s]", id); int in_ = 0, r = 0; for (char *l = t ? strtok_r(t, "\r\n", &sv) : 0; l; l = strtok_r(0, "\r\n", &sv)) { if (*l == '[') in_ = !strcasecmp(l, h) || !strcasecmp(l, "[default]"); else if (in_ && *l != ';' && *l != '#' && strcasestr(l, "BO3-Customs.")) r |= !strstr(ini, "nexHEN") || strstr(l, "?autoload") != 0; } free(t); return r; }
/* 0 or an error; why: what the player should know */
static int cod_ready(const game *g, char *why, size_t wn) {
  const codg *c = cod_game(g); char man[P], mk[P]; *why = 0; if (!c) return 0; lo_man(g->id, man); snprintf(mk, sizeof mk, HOME "/index/%s.codx", g->id); int want = isfile(man), nx = isdir(NXH); if (!want && !isfile(mk)) return 0;
  const char *root = nx ? NXH : ROOTFS "/data/GoldHEN", *dir = nx ? "/data/nexHEN/plugins" : "/data/GoldHEN/plugins"; char ini[P], so[P], rule[200], e[160] = ""; snprintf(ini, sizeof ini, "%s/plugins.ini", root); snprintf(so, sizeof so, ROOTFS "%s/CoD-x.sprx", dir); snprintf(rule, sizeof rule, "%s/CoD-x.sprx%s", dir, nx ? "?autoload" : "");
  if (!want) { plug_rule(ini, g->id, rule, "CoD-x.sprx", 0); unlink(mk); return 0; } if (!nx && !isdir(ROOTFS "/data/GoldHEN")) { snprintf(why, wn, "But it needs nexHEN or GoldHEN to load CoD-x with the game, and neither is on this console."); return -1; }
  codx_t cx; pthread_mutex_lock(&CXL); if (!isfile(so)) { job(-1, "Getting CoD-x"); codx_latest(&cx, 1); int r = codx_put(&cx, so, e, sizeof e); if (r && strcmp(cx.sha, CODX_SHA)) { codx_latest(&cx, 0); cx.v = codx_num(CODX_V); strcpy(cx.sha, CODX_SHA); snprintf(cx.url, sizeof cx.url, "%sv" CODX_V "/CoD-x.sprx", CODX_URL); r = codx_put(&cx, so, e, sizeof e); } if (r) { pthread_mutex_unlock(&CXL); if (r == 1) snprintf(why, wn, "But it needs CoD-x, and MADHOUSE couldn't download it (%s). Switch the mod off and on to try again.", *e ? e : "no connection"); else snprintf(why, wn, "But it needs CoD-x, and the download wasn't what it should be."); return -1; } }
  else { int was; job(-1, "Looking for a newer CoD-x"); codx_update(so, 1, &cx, &was); } char cvs[20] = ""; { int iv = codx_in(so); char a[16]; if (iv) snprintf(cvs, sizeof cvs, " %s", codx_str(iv, a)); } pthread_mutex_unlock(&CXL);
  if (cod_busy(ini, g->id)) { snprintf(why, wn, "But BO3-Customs.sprx starts with this game too, and CoD-x takes its place. Turn BO3-Customs off in %s's plugin list.", nx ? "nexHEN" : "GoldHEN"); return -1; }
  if (plug_rule(ini, g->id, rule, "CoD-x.sprx", 1)) { snprintf(why, wn, "But %s's plugin list couldn't be saved.", nx ? "nexHEN" : "GoldHEN"); return -1; } spit(mk, "1", 1);
  const char *v = g->ver; while (*v == '0') v++; if (*v && strcmp(v, c->ver)) { snprintf(why, wn, "CoD-x%s starts with the game. It needs version %s of it, and this looks like %s: press Options on the game's tile and pick Information to be sure.", cvs, c->ver, v); return 1; }
  if (!strcmp(c->dir, "T7")) { char *ml = slurp(man, 4 << 20, 0); int zm = ml && strstr(ml, CODROOT "/T7/usermaps/zm_"), um = zm || (ml && strstr(ml, CODROOT "/T7/usermaps/")); for (const char *q = ml; q && !um && (q = strstr(q, CODROOT "/T7/mods/")); ) { q += sizeof CODROOT "/T7/mods/" - 1; um = strncmp(q, "raw/", 4) && strncmp(q, "compiled/", 9); } int hv, bw = um ? bo3_borrows(ml) : 0; free(ml);
    const char *miss = zm ? bo3_lacks(1, &hv) : 0; if (miss) { if (hv) snprintf(why, wn, "CoD-x%s starts with the game. Zombies maps still need %s from the PC game: %d of its 8 shared Zombies files are here.", cvs, miss, hv); else snprintf(why, wn, "CoD-x%s starts with the game. Zombies maps need 8 more files from your own PC copy of Black Ops III before they start: everything called zm_levelcommon in its zone folder (335 MB). Zip them and add that here like a mod, once. Multiplayer maps don't need them.", cvs); return 1; }
    if (um && bw > 0 && (miss = bo3_lacks(0, &hv))) { snprintf(why, wn, "CoD-x%s starts with the game and loads it. Maps are in the map list, mods under MODS. Without %s from the PC game, some parts can be missing or look wrong.", cvs, miss); return 1; } }
  snprintf(why, wn, "CoD-x%s starts with the game and loads it.%s", cvs, !strcmp(c->dir, "T7") ? " Maps are in the map list, mods under MODS." : ""); return 0;
}
/* the loader a game's mods need is there and running. 0: yes or not needed */
static int lo_need(const game *g, char *why, size_t wn) {
  const plo *l = lo_game(g->name); char man[P], f[P], t[P], got[65] = "", err[160] = ""; *why = 0; lo_man(g->id, man); if (!l) return 0; if (lo_script(man, why, wn)) return -1; if (lo_off(l) || !isfile(man)) return 0; static pthread_mutex_t one = PTHREAD_MUTEX_INITIALIZER; pthread_mutex_lock(&one); int r = -1;
  struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(l->port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); int s = socket(AF_INET, SOCK_STREAM, 0), up = s >= 0 && !connect(s, (void *)&a, sizeof a); if (s >= 0) close(s); if (up) { pthread_mutex_unlock(&one); return 0; }
  mkdirs(HOME "/tools"); snprintf(f, sizeof f, HOME "/tools/%s.elf", l->name); snprintf(t, sizeof t, "%s.part", f); size_t n = 0; uint8_t *d = (uint8_t *)slurp(f, 64 << 20, &n); if (d) sha256_hex(d, n, got);
  if (strcmp(got, l->sha)) { free(d); d = 0; job(-1, "Getting %s", l->name); if (net_fetch(l->url, t, err, sizeof err)) { unlink(t); snprintf(why, wn, "But these mods need %s, and MADHOUSE couldn't download it (%s). Switch a mod off and on to try again.", l->name, *err ? err : "no connection"); goto out; }
    d = (uint8_t *)slurp(t, 64 << 20, &n); if (d) sha256_hex(d, n, got); if (!d || strcmp(got, l->sha) || rename(t, f)) { unlink(t); snprintf(why, wn, "But these mods need %s, and the download wasn't what it should be.", l->name); goto out; } }
  if (up_start(d, n)) { snprintf(why, wn, "But %s didn't start: no ELF loader answers on this console.", l->name); goto out; } r = 0; snprintf(why, wn, "They run in %s, which is starting now. Wait for its message before you open the game.", l->name);
out: free(d); pthread_mutex_unlock(&one); return r;
}
static int pc_plugins(const char *tid); static int pc_fetch(const game *g); static void pc_serve(int s); static void pc_json(sb *b, const char *tid);
static int game_running(const char *tid); static void redo_mark(const char *id, char *o);
static int reapply(game *g, const char *okmsg) {
  { char wr0[P]; if (!win_get(g->id, wr0) && game_running(g->id)) { char p[P]; redo_mark(g->id, p); mkdirs(HOME "/index"); spit(p, "2", 1); { char w3[220]; scr_refresh(g->id, w3, sizeof w3); menu_write(g->id); } done(0, "Saved. %s is open, so this goes on by itself when you close it.", g->name); return 0; } }
  char why[200]; int f, c; if (apply(g, why, sizeof why, &f, &c)) { done(1, "%s", why); return -1; }
  forget_resume(g->id); where_is(g); made(g); { char mp[P]; snprintf(mp, sizeof mp, HOME "/mods/%s", g->id); utimes(mp, 0); }
  if (cod_game(g)) { char lw[420]; int lr = cod_ready(g, lw, sizeof lw); if (*lw && !(okmsg && !strcmp(okmsg, "Mod off.") && lr >= 0)) { done(lr != 0, "%s %s", okmsg ? okmsg : "Done.", lw); return 0; } }
  if (f && lo_list.n) { char lw[400]; int lr = lo_need(g, lw, sizeof lw); if (*lw) { done(lr != 0, "%s %s", okmsg ? okmsg : "Done.", lw); return 0; } done(0, "%s Open the game as usual, its mod loader is running.", okmsg ? okmsg : "Done."); return 0; }
  if (*made_no && (!okmsg || strstr(okmsg, made_who))) { done(1, "%s", made_no); return 0; }     /* another mod's trouble stays with that mod */
  if (f && *uc_said) { done(1, "%s %s", okmsg ? okmsg : "Done.", uc_said); return 0; }
  if (f && *apr_said) { done(1, "%s %s", okmsg ? okmsg : "Done.", apr_said); return 0; }
  if (g->ps5 && pc_plugins(g->id)) pc_fetch(g);
  char wr[P]; int win = win_get(g->id, wr); if (win && f && *win_said) { done(1, "%s The files are in, but these can't start yet. Missing: %s. Switch the mod off and on to try again.", okmsg ? okmsg : "Done.", win_said); return 0; }
  if (okmsg) { char a[80] = "", b[120] = ""; if (f) snprintf(a, sizeof a, win ? " %d file%s in the game's folder." : " %d file%s over the game.", f, win ? (f == 1 ? " is" : "s are") : f == 1 ? " is layered" : "s are layered"); if (c) snprintf(b, sizeof b, " %d of them %s in two mods, so the lower mod in the list won.", c, c == 1 ? "was" : "were"); char d[150] = ""; int nh = nx_here(); if (scr_on(g->id)) { char lf[P]; snprintf(lf, sizeof lf, UEDIR "/%s/lua", g->id); snprintf(d, sizeof d, "%s", !nh ? " It needs nexHEN: load it before you start the game." : isfile(lf) ? " Scripts start with the game. Play once, then look under Buttons." : " It starts with the game. See the Picture tab."); } else if (!f && strstr(okmsg, " is on.")) snprintf(d, sizeof d, " Nothing in it could be used, though."); int none = !f && strstr(d, "Nothing in it"); char okm[400]; snprintf(okm, sizeof okm, "%s", okmsg); if (none) { char *sp = strstr(okm, " Some parts"); if (sp) *sp = 0; } done(none, "%s%s%s%s", okm, a, b, none ? " But nothing in it can run in this game. Open it to see why." : d); } return 0;
}
/* What a game's mods were last put together for: MADHOUSE's version, the game's version and its program file */
static void made_for(const game *g, char *o, size_t n) { char tree[P], f[P]; struct stat s; memset(&s, 0, sizeof s); find_tree(g, tree); snprintf(f, sizeof f, "%s/eboot.bin", tree); if (!*tree || stat(f, &s)) s.st_size = 0; snprintf(o, n, MH_VERSION " %s %lld %lld", g->ver, (long long)s.st_size, s.st_size ? (long long)s.st_mtime : 0); }
static void made(const game *g) { char o[200], p[P]; made_for(g, o, sizeof o); snprintf(p, sizeof p, HOME "/index/%s.made", g->id); spit(p, o, strlen(o)); }
static int game_running(const char *tid);
static int add_mod(game *g, const char *file, const char *name, const char *src, mod *out, int quiet);
static void newmsg(const mod *m, game *g); static int took_over(game *g, mod *m); static void from_new(const char *tid, const mod *m, const char *file, const char *name, const char *src);
/* Home: when the player last did something to a game. Stays when mods come off, and counts picture settings too. */
static void modded(const char *tid) { char p[P]; mkdirs(HOME "/recent"); snprintf(p, sizeof p, HOME "/recent/%s", tid); if (utimes(p, 0)) spit(p, "", 0); }
static long modded_at(const char *tid, int mods) {
  static const char *F[] = { HOME "/recent/%s", UEDIR "/%s/display.set", HOME "/mods/%s/waiting", HOME "/mods/%s" }; char p[P]; struct stat st;
  for (int i = 0; i < 3 + (mods > 0); i++) { snprintf(p, sizeof p, F[i], tid); if (!stat(p, &st)) return (long)st.st_mtime; } return 0;   /* the last three: games modded before this was kept */
}
/* A game's files are read by themselves: when a mod needs them, when the game is open, and again after a game update. */
static int stale(const game *g) { if (!g->files || (!strcmp(g->src, "folder") && side_moved(g->id)) || win_moved(g->id)) return 1; char p[P]; snprintf(p, sizeof p, HOME "/index/%s.ver", g->id); char *t = slurp(p, 80, 0); int r = t && *g->ver && strcmp(t, g->ver); if (!t && *g->ver) spit(p, g->ver, strlen(g->ver)); free(t); return r; }
static int learn_now(game *g) {                    /* 0 when the files are known and fresh */
  if (!stale(g)) return 0; int had = g->files > 0;
  if (had && strcmp(g->src, "folder")) { mod *ms; int n = mods_of(g->id, &ms), on = 0; for (int i = 0; i < n; i++) on += ms[i].on; free(ms); if (on) return 0; }   /* with mods on, an open game shows our files as its own */
  if (learn(g)) return had ? 0 : -1; getgame(g->id, g); char p[P]; snprintf(p, sizeof p, HOME "/index/%s.ver", g->id); spit(p, g->ver, strlen(g->ver));
  if (had) { mod *ms; int n = mods_of(g->id, &ms); for (int i = 0; i < n; i++) if (!replan(g, &ms[i])) mod_save(g->id, &ms[i]); free(ms); } return 0;
}
/* look at the game's program again, if the in-game part has notes about it */
static void restudy(game *g) {
  ue_profile pr; if (prof_load(g->id, &pr)) return; char tree[P], lay[P] = "", o[P], why[300]; snprintf(o, sizeof o, UEDIR "/%s/studied.txt", g->id); unlink(o);
  own_file(g->id, o); char *t = slurp(o, 8192, 0); if (t) { t[strcspn(t, "\n")] = 0; snprintf(lay, sizeof lay, "%s", t); free(t); } else if (!find_backport(LAY, g->id, lay)) lay[0] = 0;
  int opened = 0; find_tree(g, tree); if (!tree[0]) opened = tree_open(g, tree); scr_study(g->id, tree, lay, why, sizeof why); tree_close(g, opened);
}
/* A game's program, read from where it runs. off ~0: find out where that is */
#ifdef MOCK
static int live_rd(void *u, uint64_t off, void *to, uint64_t n) { uint64_t *w = u; static int f = -1; if ((int)w[1] <= 0) return -1; if (off == ~0ull) { if (f >= 0) close(f); f = open(ROOTFS "/memory", O_RDONLY); w[0] = 0x900000000ull; return f < 0 ? -1 : 0; } return pread(f, to, n, (off_t)off) == (ssize_t)n ? 0 : -1; }
#elif defined MH_PS4
static int live_rd(void *u, uint64_t off, void *to, uint64_t n) { (void)u; (void)off; (void)to; (void)n; return -1; }
#else
#include <ps5/mdbg.h>
static int live_rd(void *u, uint64_t off, void *to, uint64_t n) {
  uint64_t *w = u; int pid = (int)w[1]; if (pid <= 0) return -1; if (off == ~0ull) { pthread_mutex_lock(&KL); uint32_t h; w[0] = !kernel_dynlib_handle(pid, "libkernel.sprx", &h) ? (uint64_t)kernel_dynlib_mapbase_addr(pid, 0) : 0; pthread_mutex_unlock(&KL); return w[0] ? 0 : -1; }
  for (uint64_t at = 0; at < n;) { uint64_t z = n - at < 1 << 20 ? n - at : 1 << 20; pthread_mutex_lock(&KL); int r = mdbg_copyout(pid, (intptr_t)(w[0] + off + at), (char *)to + at, z); pthread_mutex_unlock(&KL); if (r) return -1; at += z; } return 0;
}
#endif
/* Installed games can only be read while they're open, and mods can only change while they're closed. So everything that needs the
 * open game is done as soon as it runs: its own libraries are kept, its program is studied. What waited for that is done at closing. */
static int game_running(const char *tid); static int part_running(void); static int wants(const char *tid); static int nx_here(void), nx_ver(void);
static void redo_mark(const char *id, char *o) { snprintf(o, P, HOME "/index/%s.redo", id); }
/* mods that stay outside the game's containers are only tried again when something new was learned */
static int uc_tried(const char *tid, int fresh) { char p[P]; snprintf(p, sizeof p, HOME "/index/%s.io/tried", tid); if (fresh) unlink(p); int r = isfile(p); if (!r) spit(p, "1", 1); return r; }
static void live_look2(int pid, const char *tid, int any) {
  static pthread_mutex_t l = PTHREAD_MUTEX_INITIALIZER; game g; char tree[P], lay[P] = "", o[P], why[300] = ""; if (!getgame(tid, &g) || win_get(tid, tree)) return; mod *ms; int n = mods_of(tid, &ms), on = 0; for (int i = 0; i < n; i++) on += ms[i].on; free(ms); if (!n && !any && !wants(tid)) return;
  pthread_mutex_lock(&l); find_tree(&g, tree); if (!tree[0]) { pthread_mutex_unlock(&l); return; }
  own_file(tid, o); char *t = slurp(o, 8192, 0); if (t) { t[strcspn(t, "\n")] = 0; snprintf(lay, sizeof lay, "%s", t); free(t); } else if (!find_backport(LAY, tid, lay)) lay[0] = 0;
  int again = 0; if (n && !strcmp(g.engine, "Unreal")) { gmap *m = map_load(tid); if (m) { ue_lists(m, tid, tree); ue_ages(m, tid, tree, g.ver[0] ? g.ver : "?"); map_done(m); } } if (strcmp(g.src, "folder")) { gmap *m = map_load(tid); if (m) { again = lib_keep(m, tid, tree, lay) && apr_flag(tid) > 0; if (!strcmp(g.src, "pkg") && on) { int r = pid > 0 ? reach_look(m, tid, lay) : 0, k = !strcmp(m->engine, "Unreal") && uc_keep(m, tid, tree), a_, b_, c_; reach(tid, &a_, &b_, &c_); again |= (r == 2 || (!r && k)) && !(a_ == 1 && b_ == 1) && (k || r == 2) && !uc_tried(tid, k); } map_done(m); } }
  ue_profile pr; int had = !prof_load(tid, &pr), eng = had && (pr.unreal || strcmp(g.engine, "Unreal")); if (g.ps5 && (!eng || wants(tid))) { scr_pid = pid > 0 ? pid : -1; int bad = scr_study(tid, tree, lay, why, sizeof why); scr_pid = 0; if (!bad && !eng && !prof_load(tid, &pr) && (!had || pr.unreal)) { char w2[200]; again |= on > 0; if (wants(tid)) scr_refresh(tid, w2, sizeof w2); } snprintf(o, sizeof o, UEDIR "/%s/study.txt", tid); if (bad) { mkdirs((snprintf(tree, sizeof tree, UEDIR "/%s", tid), tree)); spit(o, why, strlen(why)); } else unlink(o); }
  if (again && on) { redo_mark(tid, o); spit(o, "1", 1); } pthread_mutex_unlock(&l);
}
static void live_look(int pid, const char *tid) { live_look2(pid, tid, 0); }
static int proc_all(int *, int), proc_tid(int, char *), proc_ready(int);
#define proc_all_ proc_all
#define proc_tid_ proc_tid
#define proc_ready_ proc_ready
/* A mod's name without what download sites add: "Clean HUD 184 1.0 2026-06-24T20-27Z UHiHyFI1G", "Vito Corleone-43-0-1-1757309713" */
static void nice_name(const char *n, char *o, size_t on) {
  snprintf(o, on, "%s", n); for (char *c = o; *c; c++) if (*c == '_') *c = ' '; char *d = o; while ((d = strstr(d, " 20"))) { if (strlen(d) > 11 && d[5] == '-' && d[8] == '-' && d[11] == 'T') { *d = 0; break; } d++; } int cut = d != 0; size_t z = strlen(o), k = z; while (k && isdigit((uint8_t)o[k - 1])) k--; if (!cut && z - k >= 9 && k && o[k - 1] == '-') { cut = 1; while (z && (isdigit((uint8_t)o[z - 1]) || o[z - 1] == '-')) z--; if (z) o[z] = 0; return; }
  if (cut) for (int i = 0; i < 2; i++) { char *s = strrchr(o, ' '); if (!s || s == o || strspn(s + 1, "0123456789.vV") != strlen(s + 1)) break; *s = 0; } }
static void names_add(sb *b, int *k, const char *n) { char q[200]; nice_name(n, q, sizeof q); if (*k < 3) sbf(b, "%s%.40s", *k ? ", " : "", q); ++*k; }
static void names_end(sb *b, int k) { if (k > 3) sbf(b, " and %d more", k - 3); }
#define NOPOP HOME "/no-popups"
/* what the player should know the moment a game opens */
static void pop_open(const char *tid) {
  game g; if (isfile(NOPOP) || !getgame(tid, &g)) return; mod *ms; int n = mods_of(tid, &ms), on = 0; sb b = { 0 }; for (int i = 0; i < n; i++) if (ms[i].on) names_add(&b, &on, ms[i].name); names_end(&b, on); free(ms); char p[P]; snprintf(p, sizeof p, HOME "/mods/%s/resume", tid);
  if (on) NOTE("open", "%d mod%s on in %.44s", on, on == 1 ? "" : "s", g.name); else if (n && isfile(p)) NOTE("open", "Mods are off in %.30s. Press Play in MADHOUSE to use them.", g.name); else if (n) NOTE("open", "No mods on in %.44s", g.name); (void)b; free(b.s);
}
/* and what really runs, once it had time to start. was: what was said before, so nothing is said twice */
static void pop_state(const char *tid, char *was, size_t wn) {
  char p[P]; if (isfile(NOPOP) || !wants(tid)) return; sb up = { 0 }, no = { 0 }, o = { 0 }; int nu = 0, nn = 0; snprintf(p, sizeof p, UEDIR "/%s/files/pc-status.txt", tid); char *t = slurp(p, 8192, 0), *sv;
  for (char *l = t ? strtok_r(t, "\n", &sv) : 0; l; l = strtok_r(0, "\n", &sv)) { char *q = strchr(l, '|'); if (!q || *l == '*') continue; *q++ = 0; const char *e = ext(l); if (!in(e, ".asi|.dll|.addon64|.addon")) continue; if (mm(q, strlen(q), "running")) names_add(&up, &nu, l); else names_add(&no, &nn, l); } free(t); names_end(&up, nu); names_end(&no, nn);
  if (nu) sbf(&o, "Running: %s\n", up.s); if (nn) sbf(&o, "Didn't start: %s\n", no.s);
  snprintf(p, sizeof p, UEDIR "/%s/files/stats.txt", tid); struct stat st; disp d; disp_load(tid, &d); int wantp = 0, late = 0; for (int i = 0; i < NDK; i++) wantp |= d.v[i][0] != 0; t = !stat(p, &st) && time(0) - st.st_mtime < 60 ? slurp(p, 1000, 0) : 0; if (t) { float fps = 0; char w[200] = ""; sscanf(t, "%f %199[^\n]", &fps, w); late = strstr(w, "already set up") != 0; if (fps > 1 && !late) sbf(&o, "Picture: %.0f frames a second%s%.120s\n", fps, strcmp(w, "Off") ? ", effects: " : "", strcmp(w, "Off") ? w : ""); } else if (wantp) sbs(&o, "The picture settings couldn't join this game\n"); free(t);
  snprintf(p, sizeof p, UEDIR "/%s/start.txt", tid); t = slurp(p, 300, 0); if (t && *t && !o.n) sbf(&o, "%s\n", t); free(t);
  if (o.n) { o.s[--o.n] = 0; char key[300]; snprintf(key, sizeof key, "%s|%s|%d", up.s ? up.s : "", no.s ? no.s : "", wantp); if (strcmp(key, was)) { snprintf(was, wn, "%s", key); for (char *l = o.s, *z; l && *l; l = z ? z + 1 : 0) { z = strchr(l, '\n'); sess(strstr(l, "couldn't") || !strncmp(l, "Didn't", 6) ? "bad" : "ran", "%.*s", (int)((z ? z - l : (long)strlen(l)) - (strncmp(l, "Running: ", 9) ? 0 : 9)), strncmp(l, "Running: ", 9) ? l : l + 9); } if (late) { join_set(tid, join_wait(tid) / 2); sess("bad", "The game set up its picture before MADHOUSE could join, so effects, the frame rate counter and the menu are missing this time. MADHOUSE joins sooner from now on."); } const char *why = late ? "" : strstr(o.s, "couldn't join"); if (nn || why) NOTE("run", "%s%s", nn ? "Some plugins didn't start" : "Picture settings didn't start", why && !nn ? ". Close the game and open it again." : ". See Logs."); else if (nu) NOTE("run", "%d plugin%s running", nu, nu == 1 ? "" : "s"); else log_add("say", o.s); } } free(up.s); free(no.s); free(o.s);
}
/* Open a game for a moment, only to look inside, and close it again. Installed games can't be read any other way */
static void live_look2(int pid, const char *tid, int any);
static void readit(game *g) {
  char run[16], tree[P]; int mine = 0; int id = big_app(run); if (is_disc(g)) { if (learn_now(g)) done(1, "This disc image couldn't be read."); else { getgame(g->id, g); done(0, "I've read %s: %d files. You can add mods now.", g->name, g->files); } return; }
  if (!game_running(g->id)) { if (id > 0 && (!strncmp(run, "PPSA", 4) || !strncmp(run, "CUSA", 4)) && strcmp(run, "PPSA99000")) { done(1, "Another game is open. Close it first, then try again."); return; } job(-1, "Opening %.100s for a moment to read it. It closes by itself", g->name); note("Opening %.80s for a moment to read it. It closes by itself.", g->name); usleep(700000); if (id > 0) { close_app(id); for (int i = 0; i < 40 && big_app(run) == id; i++) usleep(200000); usleep(800000); } mine = 1; int r = -1; for (int i = 0; i < 2 && r < 0; i++) { r = launch(g->id); if (r < 0) sleep(2); } if (r < 0) { done(1, "%s didn't start (0x%x), so I couldn't read it.", g->name, r); return; } }
  int ok = 0, last = -1, same = 0; for (int i = 0; i < 90 && !ok; i++) { usleep(mine ? 1000000 : 300000); find_tree(g, tree); if (!tree[0]) continue; DIR *d = opendir(tree); int n = 0; while (d && readdir(d)) n++; if (d) closedir(d); same = n == last ? same + 1 : 0; last = n; ok = n > 3 && same >= 2; }
  int bad = !ok || (stale(g) && learn_now(g)); if (!bad) { getgame(g->id, g); static int ps[2048]; int n = g->ps5 ? proc_all_(ps, 2048) : 0; for (int i = n - 1; i >= 0; i--) { char t[16] = ""; if (proc_tid_(ps[i], t) && !strcmp(t, g->id)) { for (int k = 0; k < 20 && !proc_ready_(ps[i]); k++) sleep(1); live_look2(ps[i], g->id, 1); break; } } }
  if (mine) { for (int i = 0; i < 3; i++) { id = big_app(run); if (id <= 0 || strcmp(run, g->id)) break; close_app(id); sleep(2); } for (int i = 0; i < 30 && game_running(g->id); i++) sleep(1); }
  if (bad) done(1, "%s opened, but its files couldn't be read. Some games keep them locked.", g->name); else { done(0, "I've read %s: %d files. You can add mods now.", g->name, g->files); note("MADHOUSE has read %.80s. You can add mods now.", g->name); }
}
static void redo(game *g) {                       /* act "redo" */
  char p[P]; redo_mark(g->id, p); if (!isfile(p) || game_running(g->id)) return; char *wy = slurp(p, 8, 0); int asked = wy && *wy == '2'; free(wy); unlink(p); mod *ms; int n = mods_of(g->id, &ms), on = 0; for (int i = 0; i < n; i++) { on += ms[i].on; if (!replan(g, &ms[i])) mod_save(g->id, &ms[i]); } free(ms);
  char m[300]; snprintf(m, sizeof m, asked ? "Your changes to %.120s are in. Start it again." : "I've read %.120s's own program now, and set its mods up again with it. Start it again.", g->name); if (!reapply(g, m)) note(asked ? "Your changes are in. Start %s again." : "MADHOUSE has read %s. Start it again and everything joins in.", g->name); if (!on) done(0, "%s is back to the original.", g->name);
}
/* The game can't be read yet: keep the mod in the inbox and finish the job once the game has been opened */
static void park(const game *g, const char *file, const char *name, const char *src) {
  char f[P], p[P]; snprintf(f, sizeof f, "%s", file); if (!strncmp(f, HOME "/tmp/", strlen(HOME "/tmp/"))) { mkdirs(HOME "/inbox"); snprintf(p, sizeof p, HOME "/inbox/%.200s", base(f)); for (int i = 2; isfile(p) && i < 99; i++) snprintf(p, sizeof p, HOME "/inbox/%d %.200s", i, base(f)); if (rename(f, p)) { if (copyfile(f, p)) return; unlink(f); } snprintf(f, sizeof f, "%s", p); }
  snprintf(p, sizeof p, HOME "/mods/%s", g->id); mkdirs(p); snprintf(p, sizeof p, HOME "/mods/%s/waiting", g->id); size_t n = 0; char *t = slurp(p, 1 << 16, &n); sb b = { 0 }; if (t) sbn(&b, t, n); char l[P]; snprintf(l, sizeof l, "%.1000s\t", f); if (!t || !strstr(t, l)) sbf(&b, "%.1000s\t%.199s\t%.399s\n", f, name, src); spit(p, b.s, b.n); free(b.s); free(t);
  char s[200]; snprintf(s, sizeof s, "%.199s", *name ? name : base(f)); if (arch_name(s)) s[strlen(s) - strlen(ext(s))] = 0; done(0, "%s is saved. Start %s once, then close it, and the mod goes on by itself.", s, g->name);
}
static void unpark(game *g) {                      /* act "waiting" */
  char p[P]; snprintf(p, sizeof p, HOME "/mods/%s/waiting", g->id); if (!isfile(p) || learn_now(g)) return; getgame(g->id, g);
  if (game_running(g->id)) { char q[P]; snprintf(q, sizeof q, HOME "/mods/%s/told", g->id); if (!isfile(q)) { spit(q, "1", 1); note("MADHOUSE has read %s. Close the game and your mod goes on.", g->name); done(0, "I've read %s. Close it and your mod goes on by itself.", g->name); } return; }
  char *t = slurp(p, 1 << 16, 0), *sv; unlink(p); snprintf(p, sizeof p, HOME "/mods/%s/told", g->id); unlink(p); int k = 0; mod last; memset(&last, 0, sizeof last);
  for (char *l = t ? strtok_r(t, "\n", &sv) : 0; l; l = strtok_r(0, "\n", &sv)) { char *a = strchr(l, '\t'), *c = a ? strchr(a + 1, '\t') : 0; if (!c) continue; *a = *c = 0; if (!isfile(l)) continue; mod x; if (!add_mod(g, l, a + 1, c + 1, &x, 0) && !took_over(g, &x)) { last = x; k++; } }
  free(t); if (k) { newmsg(&last, g); note(k == 1 ? "%s is ready in %s." : "%s and more are ready in %s.", last.name, g->name); }
}
static void waiting_look(void) {                   /* every few seconds */
  pthread_mutex_lock(&GL); int k = busy || jq; pthread_mutex_unlock(&GL); if (k) return; static game a[MAXG]; pthread_mutex_lock(&GL); int n = NG; memcpy(a, GM, sizeof a); pthread_mutex_unlock(&GL);
  for (int i = 0; i < n; i++) { char p[P], r[P]; redo_mark(a[i].id, p); if (isfile(p)) { snprintf(r, sizeof r, ROOTFS "/mnt/sandbox/%s_000/app0", a[i].id); if (!isdir(r) && !game_running(a[i].id)) { jobt o; memset(&o, 0, sizeof o); strcpy(o.act, "redo"); strcpy(o.tid, a[i].id); push(o); return; } }
    snprintf(p, sizeof p, HOME "/mods/%s/waiting", a[i].id); int w = isfile(p); if (!w && !strcmp(a[i].src, "folder")) continue; int st = stale(&a[i]); if (st) { find_tree(&a[i], r); if (!r[0]) continue; } else if (!w) continue;
    if (w && !st && game_running(a[i].id)) { snprintf(p, sizeof p, HOME "/mods/%s/told", a[i].id); if (isfile(p)) continue; }
    static char tried[MAXG][16]; static int nt; if (st && !w) { int seen = 0; for (int q = 0; q < nt; q++) seen |= !strcmp(tried[q], a[i].id); if (seen) continue; if (nt < MAXG) strcpy(tried[nt++], a[i].id); }
    jobt o; memset(&o, 0, sizeof o); strcpy(o.act, w ? "waiting" : "learnq"); strcpy(o.tid, a[i].id); push(o); return; }
}
static int add_mod(game *g, const char *file, const char *name, const char *src, mod *out, int quiet) {
  mod m; memset(&m, 0, sizeof m); struct timeval tv; gettimeofday(&tv, 0); snprintf(m.id, sizeof m.id, "m%lx%05lx", (long)tv.tv_sec, (long)tv.tv_usec); snprintf(m.name, sizeof m.name, "%s", *name ? name : base(file));
  if (arch_name(m.name)) m.name[strlen(m.name) - strlen(ext(m.name))] = 0; snprintf(m.src, sizeof m.src, "%s", src); struct stat st; m.size = stat(file, &st) ? 0 : st.st_size;
  char d[P], err[200], t[P]; if (learn_now(g)) { done(1, "I can't see inside %s yet. Start the game once, close it, then try again.", g->name); return -1; }
  job(-1, "Checking %s", m.name); m.crc = crcfile(file); mod *ms; int n = mods_of(g->id, &ms); for (int i = 0; i < n; i++) { if (ms[i].order >= m.order) m.order = ms[i].order + 1; if (ms[i].crc == m.crc && ms[i].size == m.size && !quiet) { done(1, "You already added this mod: %s", ms[i].name); free(ms); return -1; } } free(ms);
  moddir(d, g->id, m.id, "files"); mkdirs(d);
  if (arch_name(file)) { if (unpack(file, d, err, sizeof err) < 0) { moddir(t, g->id, m.id, ""); rmtree(t); done(1, "%s: %s", m.name, err); return -1; } unpack_nested(d); mod_unfold(d, g->id); }
  else { snprintf(t, sizeof t, "%s/%s", d, base(file)); if (copyfile(file, t)) { moddir(t, g->id, m.id, ""); rmtree(t); done(1, "Couldn't copy that file"); return -1; } }
  { gmap *im = map_load(g->id); int it = im && ins_toc(im) >= 0; map_done(im); if (it) ins_unfold(d); }
  job(-1, "Fitting %s to %s", m.name, g->name); replan(g, &m); m.on = m.nok + m.ntry > 0; mod_save(g->id, &m); if (!strcmp(g->engine, "Unreal")) ue_needs(g->id, m.id); from_new(g->id, &m, file, name, src); *out = m; return 0;
}
/* the zip a mod came from, still waiting in the inbox (under any name) */
static int inbox_purge(const mod *m) { int k = 0; DIR *d = opendir(HOME "/inbox"); struct dirent *e; while (d && (e = readdir(d))) { char f[P]; struct stat st; if (e->d_name[0] == '.' || snprintf(f, sizeof f, HOME "/inbox/%s", e->d_name) >= (int)sizeof f || stat(f, &st) || !S_ISREG(st.st_mode) || (double)st.st_size != m->size || crcfile(f) != m->crc) continue; k += !unlink(f); } if (d) closedir(d); return k; }
/* everything one mod left behind: its folder here, its zip, and its script folder with settings and saves */
static void mod_erase(const char *tid, const mod *m) {
  char p[P]; job(-1, "Removing %s", m->name); moddir(p, tid, m->id, "plan.json"); char *t = slurp(p, 8 << 20, 0); J *j = jparse(t); free(t); mod *ms; int n = mods_of(tid, &ms); J *l = jg(j, "files");
  for (J *x = l ? l->c : 0; x; x = x->next) { const char *to = 0; int i = 0; for (J *y = x->c; y; y = y->next, i++) if (i == 2 && y->s) to = y->s; if (!to || strncmp(to, "Mods/", 5) || strstr(to, "..")) continue; const char *e = strchr(to + 5, '/'); if (!e || e == to + 5 || !strncmp(to + 5, "shared/", 7)) continue; char nm[200]; snprintf(nm, sizeof nm, "%.*s", (int)(e - to - 5), to + 5);
    int used = 0; char need[220]; snprintf(need, sizeof need, "\"Mods/%s/", nm); for (int k = 0; k < n && !used; k++) if (strcmp(ms[k].id, m->id)) { moddir(p, tid, ms[k].id, "plan.json"); char *o = slurp(p, 8 << 20, 0); used = o && strstr(o, need); free(o); } if (used) continue;
    snprintf(p, sizeof p, UEDIR "/%s/Mods/%s", tid, nm); rmtree(p); snprintf(p, sizeof p, UEDIR "/%s/files/keys.txt", tid); char *ks = slurp(p, 1 << 18, 0), *q; if (ks) { sb b = { 0 }; size_t z = strlen(nm); for (char *a = ks; (q = strchr(a, '\n')); a = q + 1) if (strncmp(a, nm, z) || a[z] != '|') sbn(&b, a, q + 1 - a); if (b.n) { spit(p, b.s, b.n); chmod(p, 0666); } else unlink(p); free(b.s); free(ks); } }
  free(ms); jfree(j); inbox_purge(m); moddir(p, tid, m->id, ""); rmtree(p); mod_gen++;
  { char o[P]; mod q; snprintf(o, sizeof o, HOME "/mods/%s/old_%s", tid, m->id); if (isdir(o)) { moddir(p, tid, "mprev", ""); rmtree(p); if (!rename(o, p) && mod_load(tid, "mprev", &q)) mod_erase(tid, &q); else rmtree(o); } }   /* and the version before it */
}
/* what a script mod saved for itself goes, so it starts as it came. Buttons and the mod stay. Gives how many folders it had */
static int mod_fresh(const char *tid, const mod *m) {
  char p[P], last[200] = ""; int k = 0; moddir(p, tid, m->id, "plan.json"); char *t = slurp(p, 8 << 20, 0); J *j = jparse(t); free(t); J *l = jg(j, "files");
  for (J *x = l ? l->c : 0; x; x = x->next) { const char *to = 0; int i = 0; for (J *y = x->c; y; y = y->next, i++) if (i == 2 && y->s) to = y->s; if (!to || strncmp(to, "Mods/", 5) || strstr(to, "..")) continue; const char *e = strchr(to + 5, '/'); if (!e || e == to + 5 || !strncmp(to + 5, "shared/", 7)) continue; char nm[200]; snprintf(nm, sizeof nm, "%.*s", (int)(e - to - 5), to + 5); if (!strcmp(nm, last)) continue; strcpy(last, nm); snprintf(p, sizeof p, UEDIR "/%s/Mods/%s", tid, nm); if (isdir(p)) rmtree(p); k++; }
  jfree(j); return k;
}
static void hard_copy(const char *p, const char *t) { spit(p, t, strlen(t)); }
static void touch_game(const char *tid) { char p[P]; snprintf(p, sizeof p, HOME "/mods/%s", tid); utimes(p, 0); }
static unsigned rnd(void) { static unsigned s; if (!s) { int f = open("/dev/urandom", O_RDONLY); if (f < 0 || read(f, &s, 4) != 4) s = time(0); if (f >= 0) close(f); s |= 1; } s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
/* nothing in the mod fits this game: if its files are another installed game's, it goes there */
static int other_game(game *g, mod *m, const char *file, const char *name, const char *src) {
  if (m->nok + m->ntry) return 0; static game a[MAXG]; pthread_mutex_lock(&GL); int n = NG, best = -1, bn = 0, tie = 0; memcpy(a, GM, sizeof a); pthread_mutex_unlock(&GL); char r[P]; moddir(r, g->id, m->id, "files");
  for (int i = 0; i < n; i++) { if (!strcmp(a[i].id, g->id)) continue; gmap *k = map_load(a[i].id); if (!k) continue; plan p; int c = 0; make_plan(&a[i], k, r, m, &p); for (int q = 0; q < p.n; q++) c += p.v[q].repl && (p.v[q].st == OK || p.v[q].st == TRY); plan_free(&p); map_done(k); if (c > bn) { bn = c; best = i; tie = 0; } else if (c && c == bn) tie = 1; }
  if (best < 0 || tie) return 0; mod o; game to = a[best]; if (add_mod(&to, file, name, src, &o, 1)) return 0; if (!(o.nok + o.ntry)) { mod_erase(to.id, &o); return 0; } mod_erase(g->id, m); touch_game(g->id); touch_game(to.id); done(0, "%s is for %s, not for %s, so I put it there.", o.name, to.name, g->name); return 1;
}
/* the mod says itself which game it's for: it goes there, wherever it was sent */
static int its_game(game *g, const char *file, const char *name) { whose_t w; who_get(file, &w); if (w.st != 3 || !strcmp(w.tid, g->id)) return 0; game t; if (!getgame(w.tid, &t)) return 0; snprintf(moved, sizeof moved, "%.90s is for %.60s, so I put it there instead. ", name, t.name); *g = t; modded(g->id); return 1; }
/* a mod that is only ReShade presets has no files to lay over the game, so it can change while the game runs */
static int look_live(game *g, const mod *m) { ue_profile lp; if (!only_looks(g->id, m->id) || !game_running(g->id) || prof_load(g->id, &lp)) return 0; char w3[220] = ""; if (scr_refresh(g->id, w3, sizeof w3)) done(1, "%s", w3); else done(0, m->on ? "%s shows now." : "%s is off now.", m->name); return 1; }
static void newmsg(const mod *m, game *g) {
  if (!m->on) { char pf[P], wy[240] = ""; moddir(pf, g->id, m->id, "plan.json"); char *t = slurp(pf, 4 << 20, 0); J *j = t ? jparse(t) : 0, *l = j ? jg(j, "files") : 0; for (J *x = l ? l->c : 0; x && !*wy; x = x->next) { J *a = x->c, *c = a && a->next && a->next->next ? a->next->next->next : 0; if (a && a->n == NO && c && c->s && strncmp(c->s, "Only works together", 19)) snprintf(wy, sizeof wy, "%s", c->s); } jfree(j); free(t); if (*wy) done(1, "%s was added, but it can't be used here: %s.", m->name, wy); else done(1, "%s was added, but nothing in it fits this game. Check that it was made for this game.", m->name); return; }
  /* mods that waited for something this one brings */
  char woke[160] = ""; mod *ms; int n = mods_of(g->id, &ms); for (int i = 0; i < n; i++) if (!ms[i].on && !(ms[i].nok + ms[i].ntry) && ms[i].nno && strcmp(ms[i].id, m->id) && !replan(g, &ms[i])) { if (ms[i].nok + ms[i].ntry) { ms[i].on = 1; snprintf(woke, sizeof woke, " %.100s was waiting for it and is on too.", ms[i].name); } mod_save(g->id, &ms[i]); } free(ms);
  char t[600]; snprintf(t, sizeof t, "%s is on.%s%s", m->name, woke, m->nno ? " Some parts don't fit this game, open it to see which." : ""); look_mod(g->id, m->id, 1); if (!look_live(g, m)) reapply(g, t);
}
/* Neither site needs an account to look. Only the game's name is sent. */
static void plain_name(const char *s, char *o, size_t n) {   /* letters and digits only; roman numerals and digits count as the same */
  size_t k = 0; char w[40]; o[0] = 0; for (;;) { while (*s && !isalnum((uint8_t)*s)) { if (!strncmp(s, "\xE2\x84\xA2", 3)) s += 3; else if (!strncmp(s, "\xC2\xAE", 2) || !strncmp(s, "\xC2\xA9", 2)) s += 2; else if (*s == '\'') s++; else if ((uint8_t)*s >= 0x80 && k < n - 2) o[k++] = *s++; else s++; } if (!*s) break;
    size_t z = 0; while (*s && (isalnum((uint8_t)*s) || *s == '\'')) { if (*s != '\'' && z < sizeof w - 1) w[z++] = tolower((uint8_t)*s); s++; } w[z] = 0;
    static const char *RN[] = { "ii", "2", "iii", "3", "iv", "4", "v", "5", "vi", "6", "vii", "7", "viii", "8", "ix", "9", 0 }; for (int i = 0; RN[i]; i += 2) if (!strcmp(w, RN[i])) strcpy(w, RN[i + 1]);
    if (!strcmp(w, "the") || !strcmp(w, "ps5") || !strcmp(w, "ps4")) continue; for (char *q = w; *q && k < n - 2; q++) o[k++] = *q; o[k] = 0; }
  o[k] = 0;
}
/* The same game, or nothing: a close name is usually another game in the series */
static int same_game(const char *ours, const char *theirs) {
  char a[200], b[200]; plain_name(ours, a, sizeof a); plain_name(theirs, b, sizeof b); if (!*a || !*b) return 0; if (!strcmp(a, b)) return 2; size_t n = strlen(b); if (strncmp(a, b, n)) return 0;
  static const char *E[] = { "digitaldeluxeedition", "deluxeedition", "goldedition", "ultimateedition", "completeedition", "gameofyearedition", "standardedition", "premiumedition", "directorscut", "crossgenbundle", "edition", "bundle", 0 }; for (int i = 0; E[i]; i++) if (!strcmp(a + n, E[i])) return 1; return 0;
}
static void short_name(const game *g, char *o, size_t n) { size_t k = 0; for (const char *t = g->name; *t && k < n - 1; t++) { if (!strncmp(t, "\xE2\x84\xA2", 3)) { t += 2; continue; } if (!strncmp(t, "\xC2\xAE", 2)) { t++; continue; } o[k++] = *t; } o[k] = 0; }
static int cut_name(char *nm) { char *c = strpbrk(nm, ":-("); if (!c || c < nm + 3) return 0; *c = 0; while (c > nm && c[-1] == ' ') *--c = 0; return 1; }
#define NEXUS "https://api.nexusmods.com/v2/graphql"
static J *nexus(const char *query, const char *vars, char *err, size_t en) {
  sb q = { 0 }, r = { 0 }; sbs(&q, "{\"query\":"); sbj(&q, query); sbf(&q, ",\"variables\":%s}", vars); int bad = fetchp(NEXUS, q.s, &r, 0, 0, err, en); free(q.s); if (bad) { free(r.s); return 0; }
  J *j = jparse(r.s), *d = jg(j, "data"); free(r.s); if (!d || d->t != 'o') { J *e = jg(j, "errors"); snprintf(err, en, "Nexus Mods said: %.120s", e && e->c && *js(e->c, "message") ? js(e->c, "message") : "nothing I can read"); jfree(j); return 0; } return j;
}
#ifdef MOCK
#define MU_FIRST 2
#define MU_STEP 3
#define MU_GAP 1000
#else
#define MU_FIRST 25
#define MU_STEP 30
#define MU_GAP 400000
#endif
#include "follow.h"
#include "sample.h"
/* Play was pressed: get this one game ready, and only if something changed since last time. Nothing else is looked at. */
static volatile int prep_no;
static void prep(game *g) {
  mod *ms; int n = mods_of(g->id, &ms), on = 0; for (int i = 0; i < n; i++) on += ms[i].on; free(ms); char p[P], now[200]; snprintf(p, sizeof p, UEDIR "/%s/display.set", g->id); int pic = isfile(p); if ((!on && !pic) || game_running(g->id)) return;
  made_for(g, now, sizeof now); snprintf(p, sizeof p, HOME "/index/%s.made", g->id); char *was = slurp(p, 200, 0); int same = was && !strcmp(was, now); free(was); if (same && !stale(g)) return;
  job(-1, "Getting %s ready", g->name); learn_now(g); if (on) reapply(g, 0); restudy(g); { char why[220]; scr_refresh(g->id, why, sizeof why); } made(g);
}
/* MADHOUSE itself is newer than what it set up for a game: judge the mods again and put them in place again, on or off. Nobody should have to do that by hand */
static int renew_due(char *tid) { DIR *d = opendir(HOME "/mods"); struct dirent *e; int r = 0; while (d && !r && (e = readdir(d))) { game g; char p[P]; if (!okid(e->d_name) || !getgame(e->d_name, &g)) continue; snprintf(p, sizeof p, HOME "/index/%s.renewed", g.id); char *w = slurp(p, 40, 0); int same = w && !strcmp(w, MH_VERSION); free(w); if (same || game_running(g.id)) continue; mod *ms; int n = mods_of(g.id, &ms); free(ms); if (!n) { spit(p, MH_VERSION, strlen(MH_VERSION)); continue; } strcpy(tid, g.id); r = 1; } if (d) closedir(d); return r; }
static void renew(game *g) {
  char p[P]; snprintf(p, sizeof p, HOME "/index/%s.renewed", g->id); if (game_running(g->id)) return; spit(p, MH_VERSION, strlen(MH_VERSION)); job(-1, "Updating the mods in %s", g->name); mod *ms; int n = mods_of(g->id, &ms), on = 0; if (g->files) for (int i = 0; i < n; i++) if (!replan(g, &ms[i])) mod_save(g->id, &ms[i]); for (int i = 0; i < n; i++) on += ms[i].on; free(ms);
  snprintf(p, sizeof p, UEDIR "/%s/display.set", g->id); char why[220]; if (on) reapply(g, 0); else if (isfile(p)) { restudy(g); scr_refresh(g->id, why, sizeof why); made(g); } done(0, "The mods in %s are up to date with this version.", g->name); }
/* Everything needed to see what went wrong, in one small zip: logs, choices and versions. No game files, and addresses on the home network are taken out. */
static void no_ips(char *t, size_t n) { for (size_t i = 0; t && i < n; i++) { if (!isdigit((uint8_t)t[i]) || (i && (isalnum((uint8_t)t[i - 1]) || t[i - 1] == '.'))) continue; size_t k = i; int d = 0; while (k < n && d < 4) { size_t z = k; int v = 0; while (k < n && isdigit((uint8_t)t[k]) && k - z < 4) v = v * 10 + t[k++] - '0'; if (k == z || k - z > 3 || v > 255) break; d++; if (d < 4) { if (k < n && t[k] == '.') k++; else break; } } if (d == 4 && !(k < n && isalnum((uint8_t)t[k])) && strncmp(t + i, "127.0.0.1", 9)) for (size_t z = i; z < k; z++) if (isdigit((uint8_t)t[z])) t[z] = 'x'; } }
static int rep_cb(const char *full, const char *rel, off_t size, void *u) { (void)full; sb *b = u; if (b->n < 60000) sbf(b, "%.0f %s\n", (double)size, rel); return 0; }
static int report_make(game *g) {
  char p[P], d[P]; mkdirs(HOME); struct archive *z = archive_write_new(); archive_write_set_format_zip(z); if (archive_write_open_filename(z, HOME "/report.zip.part") != ARCHIVE_OK) { archive_write_free(z); return -1; }
  sb b = { 0 }; sbf(&b, "MADHOUSE " MH_VERSION "\ngame %s %s\ngame version %s\nengine %s, %d files\n\nmods, first loaded first:\n", g->id, g->name, g->ver, g->engine, g->files); mod *ms; int n = mods_of(g->id, &ms); for (int i = 0; i < n; i++) sbf(&b, "%s %s (%d fit, %d try, %d can't) %s\n", ms[i].on ? "on " : "off", ms[i].name, ms[i].nok, ms[i].ntry, ms[i].nno, ms[i].option); free(ms);
  { char lay[P] = ""; own_file(g->id, p); char *t = slurp(p, 8192, 0); if (t) { t[strcspn(t, "\n")] = 0; snprintf(lay, sizeof lay, "%s", t); free(t); } else if (!find_backport(LAY, g->id, lay)) lay[0] = 0;   /* what lies over the game right now, and the file loader */
    sbf(&b, "\nfile loader: %s (setting %d)\n", apr_used(g) ? "in place" : "not used", apr_flag(g->id)); if (lay[0]) { sbf(&b, "laid over the game (%s):\n", t ? "by MADHOUSE" : "not by MADHOUSE"); walk(lay, "", 0, rep_cb, &b); } else sbs(&b, "nothing is laid over the game\n"); }
  sm_put(z, "about.txt", b.s, b.n); free(b.s);   /* versions look like addresses, so this one stays as it is */
  static const char *F[] = { "log.txt", "log-before.txt", "files/keys.txt", "files/stats.txt", "files/display.txt", "studied.txt", "study.txt", "engine.txt", "reach.txt", "containers.txt", "start.txt" }; int nf = sizeof F / sizeof *F; snprintf(d, sizeof d, UEDIR "/%s", g->id); for (int i = 0; i <= nf + 1; i++) { size_t k = 0; if (i > nf) snprintf(p, sizeof p, HOME "/page.txt"); else if (i < nf) snprintf(p, sizeof p, "%.1000s/%s", d, F[i]); else snprintf(p, sizeof p, UEDIR "/start.log"); char *t = slurp(p, 4 << 20, &k); if (t && k) { no_ips(t, k); sm_put(z, base(p), t, k); } free(t); }
  int bad = archive_write_close(z) != ARCHIVE_OK; archive_write_free(z); if (bad || rename(HOME "/report.zip.part", HOME "/report.zip")) return -1; chmod(HOME "/report.zip", 0666); return 0;
}
static int pc_prog(const char *file); static int pc_make(const game *g, char *why, size_t wn); static int pc_fetch(const game *g); static int pc_plugins(const char *tid);
static void run_job(jobt *j) {
  game g; if (!strcmp(j->act, "off")) { job(-1, "Turning mods off"); int had = due(0), left = due(1); if (had > left) done(0, "Mods in %d game%s were turned off. %s", had - left, had - left == 1 ? "" : "s", j->a); return; }
  if (!strcmp(j->act, "scan")) { int before = NG; scan_games(); gone_games(); if (j->a[0] == 'q' && before == NG) return; if (due(0)) { jobt o; memset(&o, 0, sizeof o); strcpy(o.act, "off"); snprintf(o.a, sizeof o.a, "Open a game to turn them back on."); push(o); } replan_all(); if (j->a[0] == 'k') { done(0, "Saved. It stays this way."); return; } done(0, "Found %d game%s%s.", NG, NG == 1 ? "" : "s", NHA ? ", and apps or homebrew that are kept apart" : ""); return; }
  if (!getgame(j->tid, &g)) { if (!strcmp(j->act, "prep") || !strcmp(j->a, "play")) prep_no++; else done(1, "That game isn't here any more"); return; } mod m; char p[P], err[200] = "";
  if (!strcmp(j->act, "report")) { if (report_make(&g)) done(1, "Couldn't save the report."); else done(0, "Report saved. It's /data/madhouse/report.zip."); return; }
  if (!strcmp(j->act, "prep")) { prep(&g); prep_no++; return; }
  if (strcmp(j->act, "learn") && strcmp(j->act, "learnq") && strcmp(j->act, "sample")) modded(g.id);
  if (!strcmp(j->act, "sample")) { int k = 0; char st[P]; find_tree(&g, st); if (!strcmp(g.engine, "Unreal") && !st[0]) { done(1, "Open %s first and leave it running. Then press this again: its files can only be read while it's open.", g.name); return; } if (sample_make(&g, &k)) done(1, "Couldn't save a sample. Read the game's files first."); else done(0, "Sample saved: %d files. It's /data/madhouse/sample.zip.", k); return; }
  if (!strcmp(j->act, "learn")) {
    mod *ms; int n = mods_of(g.id, &ms), on = 0; for (int i = 0; i < n; i++) on += ms[i].on;
    if (on && strcmp(g.src, "folder")) { free(ms); done(1, "Turn the mods off first, so I read the original files."); return; }
    if (learn(&g)) done(1, "I can't see inside %s right now. Start the game and I'll read it by myself.", g.name); else { getgame(g.id, &g); snprintf(p, sizeof p, HOME "/index/%s.ver", g.id); spit(p, g.ver, strlen(g.ver)); for (int i = 0; i < n; i++) { replan(&g, &ms[i]); mod_save(g.id, &ms[i]); } restudy(&g); done(0, "Read %s: %d files, %s engine.", g.name, g.files, g.engine); } free(ms);
  } else if (!strcmp(j->act, "file") && !strcasecmp(base(j->name), APR_LIB)) {   /* the loader stand-in: not a mod */
    char d[P]; snprintf(d, sizeof d, HOME "/" APR_LIB); int ok = apr_ok(j->a) && !copyfile(j->a, d); if (j->mid[0] == 't') unlink(j->a); done(!ok, ok ? "Loader added. Switch your mods off and on once, and games that need it will use it." : "That isn't a libSceAmpr.sprx a PS5 can use.");
  } else if (!strcmp(j->act, "file") && g.ps5 && !strcasecmp(ext(j->name), ".exe") && pc_prog(j->a)) {   /* the PC version's program: the plugin runner's map is made from it */
    char d[P], why[300] = ""; snprintf(d, sizeof d, UEDIR "/%s", g.id); mkdirs(d); chmod(d, 0777); snprintf(d, sizeof d, UEDIR "/%s/pc.exe", g.id); int bad = j->mid[0] == 't' ? rename(j->a, d) && copyfile(j->a, d) : copyfile(j->a, d); if (j->mid[0] == 't') unlink(j->a); if (bad) { done(1, "Couldn't keep that file."); return; } snprintf(d, sizeof d, UEDIR "/%s/pc.name", g.id); spit(d, j->name, strlen(j->name));
    if (pc_make(&g, why, sizeof why)) { done(1, "%s.", why); return; } mod *ms; int n = mods_of(g.id, &ms), on = 0; for (int i = 0; i < n; i++) { on += ms[i].on; if (!replan(&g, &ms[i])) mod_save(g.id, &ms[i]); } free(ms); if (on) reapply(&g, 0); done(0, "%s now has its map: %s. Windows plugins can reach the game.", g.name, why);
  } else if (!strcmp(j->act, "pcmap")) { char d[P], why[300] = ""; if (*j->a == '0') { static const char *X[] = { "pc.exe", "pc.name", "game.map" }; for (int i = 0; i < 3; i++) { snprintf(d, sizeof d, UEDIR "/%s/%s", g.id, X[i]); unlink(d); } done(0, "The map and the PC program are gone."); return; } if (pc_make(&g, why, sizeof why)) done(1, "%s.", why); else done(0, "New map: %s.", why);
  } else if (!strcmp(j->act, "file")) {            /* a = path, mid[0] = 't' when it's a temporary upload */
    its_game(&g, j->a, j->name); if (learn_now(&g)) { park(&g, j->a, j->name, ""); return; } if (!add_mod(&g, j->a, j->name, "", &m, 0) && !took_over(&g, &m) && !other_game(&g, &m, j->a, j->name, "")) newmsg(&m, &g); if (j->mid[0] == 't') unlink(j->a);
  } else if (!strcmp(j->act, "loader")) { int on = atoi(j->a) > 0; apr_mark(g.id, on ? 2 : -2); if (reapply(&g, on ? "The file loader is on for this game." : "The file loader is off for this game.") == 0 && on && !apr_used(&g)) done(1, "The file loader will be used once a mod that swaps files is on.");
  } else if (!strcmp(j->act, "lo")) { const plo *l = lo_game(g.name); if (!l) return; char op[P]; lo_offp(l, op); mkdirs(HOME "/index"); if (atoi(j->a)) unlink(op); else spit(op, "1", 1); mod *ms; int n = mods_of(g.id, &ms); for (int i = 0; i < n; i++) if (!replan(&g, &ms[i])) mod_save(g.id, &ms[i]); free(ms); char t2[90]; snprintf(t2, sizeof t2, "%s is %s for this game.", l->name, atoi(j->a) ? "on" : "off"); reapply(&g, t2);
  } else if (!strcmp(j->act, "aprfix")) { apr_mark(g.id, atoi(j->a)); reapply(&g, atoi(j->a) > 0 ? "The game stopped twice right after it started, and it uses the PS5's fast file loader. I gave it one that can read mods. Start it again." : "The other file loader didn't help this game, so I took it out again. Try it with fewer mods on.");
  } else if (!strcmp(j->act, "redo")) { redo(&g);
  } else if (!strcmp(j->act, "readit")) { readit(&g);
  } else if (!strcmp(j->act, "seen")) {            /* a game was opened: read it now, and see what there is for it */
    char q[P]; int fresh = 0, told = 0; if (stale(&g)) { told = 1; job(-1, "Reading %s while it's open", g.name); char tr[P]; int ok = 0, last = -1, same = 0; for (int i = 0; i < 40 && !ok && game_running(g.id); i++) { usleep(500000); find_tree(&g, tr); if (!tr[0]) continue; DIR *d = opendir(tr); int k = 0; while (d && readdir(d)) k++; if (d) closedir(d); same = k == last ? same + 1 : 0; last = k; ok = k > 3 && same >= 2; } int had = g.files > 0; if (ok && !learn_now(&g)) { getgame(g.id, &g); fresh = !had; } }
    snprintf(q, sizeof q, HOME "/index/%s.count", g.id); long long at = 0; int was = -1; { char *t = slurp(q, 60, 0); if (t) sscanf(t, "%lld %d", &at, &was); free(t); } int c = -1; if (fresh || was < 0 || time(0) - at > 7 * 86400) { c = nx_count(&g); if (c >= 0) { char t[60]; spit(q, t, (size_t)snprintf(t, sizeof t, "%lld %d", (long long)time(0), c)); } }
    if (fresh && c > 0) NOTE("scan", "%.34s is ready for mods. Nexus has %d.", g.name, c); else if (fresh) NOTE("scan", "%.44s is ready for mods%s", g.name, c == 0 ? ". None on Nexus yet." : "."); else if (was < 0 && c > 0) NOTE("scan", "Nexus has %d mod%s for %.34s", c, c == 1 ? "" : "s", g.name); else if (was >= 0 && c > was) NOTE("scan", "%d new mod%s on Nexus for %.34s", c - was, c - was == 1 ? "" : "s", g.name);
    if (fresh) done(0, "I've read %s: %d files.%s", g.name, g.files, c > 0 ? " Find mods shows what Nexus Mods has for it." : ""); else if (told) done(0, "%s is open.", g.name); unpark(&g); if (!strcmp(g.engine, "Unreal")) { mod *ms; int n2 = mods_of(g.id, &ms), a2, b2; for (int i = 0; i < n2; i++) if (ue_needs(g.id, ms[i].id) && ms[i].on && ue_needy(g.id, ms[i].id, &a2, &b2) && a2) sess("bad", "%s asks for things this version of %s doesn't have: %d class%s and %d file%s. It was most likely made for a newer or older version, and that can crash the game while it loads.", ms[i].name, g.name, a2, a2 == 1 ? "" : "es", b2, b2 == 1 ? "" : "s"); for (int i = 0; i < n2; i++) { char wa[120]; if (ms[i].on && ue_aged(g.id, ms[i].id, &a2, &b2, wa, sizeof wa)) sess("bad", "%s was made before %s was updated: %d of the %d files it replaces lack parts this version has%s%s. That can crash the game while it loads.", ms[i].name, g.name, a2, b2, *wa ? ", like " : "", wa); } free(ms); }
  } else if (!strcmp(j->act, "renew")) renew(&g); else if (!strcmp(j->act, "waiting")) { unpark(&g);
  } else if (!strcmp(j->act, "learnq")) { learn_now(&g);
  } else if (!strcmp(j->act, "url")) {
    char nm[200]; snprintf(nm, sizeof nm, "%s", j->name); for (char *c = nm; *c; c++) if (*c == '/' || (uint8_t)*c < 32) *c = '_'; snprintf(p, sizeof p, HOME "/tmp/%.180s", *nm ? nm : "download.zip"); job(-1, "Downloading %s", j->name);
    char lk[1100]; snprintf(lk, sizeof lk, "%s", j->a); lk[strcspn(lk, "#")] = 0; if (fetch(lk, 0, p, j->size, err, sizeof err)) { unlink(p); done(1, "%s", err); return; } struct stat st; if (j->size > 0 && !stat(p, &st) && (double)st.st_size != j->size) { unlink(p); done(1, "The download came out the wrong size, so I threw it away. Try again."); return; }
    if (!arch_name(p)) { int f = open(p, O_RDONLY); char h[6] = ""; if (f >= 0) { if (read(f, h, 6) < 0) h[0] = 0; close(f); } const char *x = !memcmp(h, "PK", 2) ? ".zip" : !memcmp(h, "7z", 2) ? ".7z" : !memcmp(h, "Rar", 3) ? ".rar" : ""; char q[P + 8]; snprintf(q, sizeof q, "%s%s", p, x); if (*x && !rename(p, q)) snprintf(p, sizeof p, "%.*s", P - 1, q); }
    its_game(&g, p, j->name); if (learn_now(&g)) { park(&g, p, j->name, j->a); return; } if (!add_mod(&g, p, j->name, j->a, &m, 0) && !took_over(&g, &m) && !other_game(&g, &m, p, j->name, j->a)) newmsg(&m, &g); unlink(p);
  } else if (!strcmp(j->act, "mod")) {
    if (!mod_load(g.id, j->mid, &m)) return; int was = m.on;
    if (!strcmp(j->a, "on") || !strcmp(j->a, "off")) { m.on = j->a[1] == 'n'; mod_save(g.id, &m); look_mod(g.id, m.id, m.on); if (look_live(&g, &m)) return; if (reapply(&g, m.on ? "Mod on." : "Mod off.")) { m.on = was; mod_save(g.id, &m); } }
    else if (!strcmp(j->a, "del")) { m.on = 0; mod_save(g.id, &m); if (was && reapply(&g, 0)) { m.on = 1; mod_save(g.id, &m); return; } mod_erase(g.id, &m); touch_game(g.id); done(0, "%s is gone: off the game, out of MADHOUSE and out of the inbox.", m.name); }
    else if (!strcmp(j->a, "update")) mod_update(&g, &m, !strcmp(j->name, "auto"));
    else if (!strcmp(j->a, "back")) go_back(&g, &m);
    else if (!strcmp(j->a, "skip")) { from f; pthread_mutex_lock(&FL); if (from_load(g.id, m.id, &f) && *f.nfid) { snprintf(f.skip, sizeof f.skip, "%s", f.nfid); f.nfid[0] = 0; from_save(g.id, m.id, &f); } pthread_mutex_unlock(&FL); done(0, "Skipped. I'll tell you when the next one is out."); }
    else if (!strcmp(j->a, "reset")) { if (!mod_fresh(g.id, &m)) done(1, "%s keeps no settings on this console.", m.name); else if (m.on) reapply(&g, "The mod is back to how it came."); else done(0, "%s is back to how it came.", m.name); }
    else if (!strcmp(j->a, "page")) { pthread_mutex_lock(&FL); int bad = set_page(g.id, &m, j->name); pthread_mutex_unlock(&FL); if (bad) done(1, "That isn't a mod's page on Nexus Mods or GameBanana."); else done(0, "Saved. I'll look for updates there."); }
    else if (!strcmp(j->a, "force")) { m.force = !m.force; replan(&g, &m); mod_save(g.id, &m); if (m.on) reapply(&g, "Updated."); else done(0, "Updated."); }
    else if (!strcmp(j->a, "option")) { snprintf(m.option, sizeof m.option, "%.2047s", j->name); replan(&g, &m); mod_save(g.id, &m); if (m.on) reapply(&g, "Option changed."); else done(0, "Option changed."); }
    else if (!strcmp(j->a, "up") || !strcmp(j->a, "down")) { mod *ms; int n = mods_of(g.id, &ms); for (int i = 0; i < n; i++) if (!strcmp(ms[i].id, m.id)) { int k = j->a[0] == 'u' ? i - 1 : i + 1; if (k >= 0 && k < n) { mod t = ms[i]; ms[i] = ms[k]; ms[k] = t; } break; } for (int i = 0; i < n; i++) if (ms[i].order != i) { ms[i].order = i; mod_save(g.id, &ms[i]); } free(ms); reapply(&g, "Order changed."); }
  } else if (!strcmp(j->act, "display")) {         /* a choice in the Picture tab; takes effect in a running game too */
    disp d, was; disp_load(g.id, &d); was = d; if (!j->a[0]) memset(&d, 0, sizeof d); else snprintf(d.v[dk(j->a)], 16, "%.15s", j->name); if (!strcmp(j->a, "look")) { *d.v[dk("fx")] = 0; look_only(g.id, j->name); looks *l = *j->name ? 0 : malloc(sizeof *l); if (l) { char c2[16]; looks_get(g.id, l); look_now(g.id, &d, l, c2); if (*c2) strcpy(d.v[dk("fx")], "0"); free(l); } } char why[220] = "", tree[P], lay[P] = "", o[P]; int any = 0; for (int i = 0; i < NDK; i++) any |= d.v[i][0]; ue_profile pr;
    own_file(g.id, o); char *t = slurp(o, 8192, 0); if (t) { t[strcspn(t, "\n")] = 0; snprintf(lay, sizeof lay, "%s", t); free(t); } else if (!find_backport(LAY, g.id, lay)) lay[0] = 0; int opened = 0; find_tree(&g, tree); if (any && !tree[0] && prof_load(g.id, &pr)) opened = tree_open(&g, tree);
    int sr = any ? scr_study(g.id, tree, lay, why, sizeof why) : 0; tree_close(&g, opened); int later = sr && !tree[0] && g.ps5; if (sr && !later && prof_load(g.id, &pr)) { done(1, "%s", why); return; }
    if (any && !later && prof_load(g.id, &pr)) { done(1, "Couldn't study this game"); return; }
    where_is(&g); forget_resume(g.id); if (disp_save(g.id, &d) || scr_refresh(g.id, why, sizeof why)) { disp_save(g.id, &was); done(1, "%s", *why ? why : "Couldn't save the setting"); return; } done(0, any ? part_running() ? "Saved. You'll see it in the game in a moment." : "Saved. It starts the next time you open the game." : "Picture settings are back to the game's own.");
  } else if (!strcmp(j->act, "tech")) {            /* one effect inside the look that shows now */
    looks *l = malloc(sizeof *l); disp d; char cur[16] = "", why[220] = ""; if (!l) return; looks_get(g.id, l); disp_load(g.id, &d); look_now(g.id, &d, l, cur); free(l); if (!*cur || tech_set(g.id, cur, j->a, *j->name == '1') || scr_refresh(g.id, why, sizeof why)) done(1, "%s", *why ? why : "That effect couldn't be changed."); else done(0, part_running() ? "Saved. You'll see it in the game in a moment." : "Saved.");
  } else if (!strcmp(j->act, "resume")) {          /* back to how it was before the restart */
    const char *tid = g.id; char p[P], q2[P]; char *t = slurp(TF("resume"), 1 << 16, 0); if (!t) { if (!strcmp(j->a, "play")) prep_no++; done(1, "There's nothing to turn back on"); return; } mod *ms; int n = mods_of(tid, &ms); for (int i = 0; i < n; i++) if (strstr(t, ms[i].id)) { ms[i].on = 1; mod_save(tid, &ms[i]); } free(t);
    if (isfile(TF("resume.set"))) { snprintf(q2, sizeof q2, UEDIR "/%s", tid); mkdirs(q2); snprintf(q2, sizeof q2, UEDIR "/%s/display.set", tid); copyfile(p, q2); }
    if (reapply(&g, "Everything is back on.")) for (int i = 0; i < n; i++) if (ms[i].on) { ms[i].on = 0; mod_save(tid, &ms[i]); } free(ms); if (!strcmp(j->a, "play")) prep_no++;
  } else if (!strcmp(j->act, "clean")) {           /* back to the game alone, also for what an older version or another tool left behind */
    const char *tid = g.id; char d[P], o[P], par[P]; int put_ = 0, bad = 0; if (game_running(tid)) { done(1, "Close %s first, then try again.", g.name); return; } forget_resume(tid); snprintf(d, sizeof d, UEDIR "/%s/display.set", tid); unlink(d); mod *ms; int n = mods_of(tid, &ms); for (int i = 0; i < n; i++) if (ms[i].on) { ms[i].on = 0; mod_save(tid, &ms[i]); } free(ms); if (reapply(&g, 0)) return;
    snprintf(d, sizeof d, UEDIR "/%s", tid); { char lk[P]; snprintf(lk, sizeof lk, "%s/locked", d); char *l = slurp(lk, 400, 0); rmtree(d); if (l) { mkdirs(d); chmod(d, 0777); hard_copy(lk, l); } free(l); }
    { DIR *x = opendir(HOME "/index"); struct dirent *e; while (x && (e = readdir(x))) if (!strncmp(e->d_name, tid, 9) && e->d_name[9] == '.' && in(ext(e->d_name), ".io|.reach|.lib|.apr|.redo")) { snprintf(d, sizeof d, HOME "/index/%s", e->d_name); if (isdir(d)) rmtree(d); else unlink(d); } if (x) closedir(x); }
    snprintf(par, sizeof par, "%s", g.path); { char *s = strrchr(par, '/'); if (s) *s = 0; } char alt[P + 16]; snprintf(alt, sizeof alt, "%s/backports", par); const char *R[] = { LAY, ROOTFS "/data/homebrew/backports", ROOTFS "/data/GoldHEN/AFR", ROOTFS "/mnt/usb0/homebrew/backports", ROOTFS "/mnt/ext0/homebrew/backports", ROOTFS "/mnt/ext1/homebrew/backports", alt };
    for (size_t i = 0; i < sizeof R / sizeof *R; i++) for (int k = 0; k < 8 && find_backport(R[i], tid, d); k++) { mkdirs(HOME "/put-aside"); char *b = strrchr(d, '/'); int q = 1; do snprintf(o, sizeof o, HOME "/put-aside/%.60s-%d", b + 1, q++); while (isdir(o) && q < 99); if (rename(d, o)) { snprintf(o, sizeof o, "%.*s/off-%.60s", (int)(b - d), d, b + 1); if (rename(d, o)) { bad = 1; break; } } put_++; }
    nx_write(); mod_gen++; scan_games(); if (bad) done(1, "%s is clean, but a patch folder for it couldn't be moved: %.200s", g.name, d); else done(0, "%s is clean.%s If it still acts up, the save may hold what a mod changed: try a save from before, or a new one.", g.name, put_ ? " Other patches for it are in /data/madhouse/put-aside." : "");
  } else if (!strcmp(j->act, "stock") || !strcmp(j->act, "wipe")) {   /* off, or off and gone */
    int wipe = j->act[0] == 'w'; forget_resume(g.id); char ds[P]; snprintf(ds, sizeof ds, UEDIR "/%s/display.set", g.id); unlink(ds); scr_refresh(g.id, ds, sizeof ds);
    mod *ms; int n = mods_of(g.id, &ms); for (int i = 0; i < n; i++) if (ms[i].on) { ms[i].on = 0; mod_save(g.id, &ms[i]); }
    if (reapply(&g, wipe ? 0 : n ? "Everything is off. Your mods are still in the list." : "The game is original.") || !wipe) { free(ms); return; }
    for (int i = 0; i < n; i++) mod_erase(g.id, &ms[i]); free(ms); snprintf(p, sizeof p, HOME "/mods/%s/waiting", g.id); { char *t = slurp(p, 1 << 16, 0), *sv; for (char *l2 = t ? strtok_r(t, "\n", &sv) : 0; l2; l2 = strtok_r(0, "\n", &sv)) { l2[strcspn(l2, "\t")] = 0; if (!strncmp(l2, HOME "/inbox/", strlen(HOME "/inbox/")) && !strstr(l2, "..")) unlink(l2); } free(t); } snprintf(p, sizeof p, HOME "/mods/%s", g.id); rmtree(p);
    char lk[P], rp[P]; snprintf(p, sizeof p, UEDIR "/%s", g.id); snprintf(lk, sizeof lk, "%s/locked", p); snprintf(rp, sizeof rp, "%s/report.txt", p); char *l = slurp(lk, 400, 0), *r = slurp(rp, 1 << 20, 0); rmtree(p); if (l) { mkdirs(p); chmod(p, 0777); hard_copy(lk, l); if (r) hard_copy(rp, r); } free(l); free(r);   /* the safety lock stays */
    done(0, "%d mod%s deleted. %s is original again.", n, n == 1 ? "" : "s", g.name);
  } else if (!strcmp(j->act, "roll")) {            /* the staff: mods that crashed before come up less */
    mod *ms; int n = mods_of(g.id, &ms), k = 0; for (int i = 0; i < n; i++) if (ms[i].nok + ms[i].ntry) k++;
    if (!k) { done(1, "Add some mods first, then I can roll them."); free(ms); return; }
    int *was = malloc(n * sizeof(int)), on = 0; for (int i = 0; i < n; i++) was[i] = ms[i].on;
    for (int t = 0; t < 20 && !on; t++) { int same = 1; on = 0; for (int i = 0; i < n; i++) { double w = 0.6 * (ms[i].good + 1.0) / (ms[i].good + 1.0 + ms[i].bad * 2.0); ms[i].on = ms[i].nok + ms[i].ntry && (rnd() % 1000) < w * 1000; on += ms[i].on; if (ms[i].on != was[i]) same = 0; } if (same && t < 15) on = 0; }
    if (!on) for (int i = 0; i < n; i++) if (ms[i].nok + ms[i].ntry && !ms[i].bad) { ms[i].on = 1; on = 1; break; }
    for (int i = 0; i < n; i++) mod_save(g.id, &ms[i]); char t[120]; snprintf(t, sizeof t, "Rolled %d of %d mods. Good luck.", on, k); if (reapply(&g, t)) for (int i = 0; i < n; i++) { ms[i].on = was[i]; mod_save(g.id, &ms[i]); } free(was); free(ms);
  } else if (!strcmp(j->act, "good") || !strcmp(j->act, "bad")) {
    mod *ms; int n = mods_of(g.id, &ms), b = j->act[0] == 'b'; for (int i = 0; i < n; i++) if (ms[i].on) { if (b) ms[i].bad++; else ms[i].good++; mod_save(g.id, &ms[i]); } free(ms); done(0, b ? "Noted. Those mods will come up less often." : "Nice. I'll remember that mix.");
  } else if (!strcmp(j->act, "import")) {
    char *b = slurp(j->a, 1 << 20, 0); unlink(j->a); J *r = jparse(b), *l = jg(r, "mods"); free(b); if (!l || !jnum(r, "madhouse")) { done(1, "That isn't a MADHOUSE list."); jfree(r); return; }
    if (*js(r, "game") && strcmp(js(r, "gameName"), g.name) && strcmp(js(r, "game"), g.id)) { done(1, "That list is for %s.", js(r, "gameName")); jfree(r); return; }
    mod *ms; int n = mods_of(g.id, &ms), got = 0, miss = 0, ord = 0; char lost[200] = ""; for (int i = 0; i < n; i++) ms[i].on = 0;
    for (int i = 0; i < n; i++) mod_save(g.id, &ms[i]);
    for (J *c = l->c; c; c = c->next, ord++) {
      uint32_t crc = jnum(c, "crc"); double sz = jnum(c, "size"); int f = 0; for (int i = 0; i < n && !f; i++) if (ms[i].crc == crc && ms[i].size == sz) { m = ms[i]; f = 1; }
      const char *u = js(c, "src"); if (!f && !strncmp(u, "https://gamebanana.com/dl/", 26) && strspn(u + 26, "0123456789") && !u[26 + strspn(u + 26, "0123456789") + strspn(u + 26 + strspn(u + 26, "0123456789"), "#0123456789")]) { char lk[420]; snprintf(lk, sizeof lk, "%s", u); lk[strcspn(lk, "#")] = 0; snprintf(p, sizeof p, HOME "/tmp/list.dl"); job(-1, "Downloading %s", js(c, "name")); if (!fetch(lk, 0, p, sz, err, sizeof err) && crcfile(p) == crc) { int h = open(p, O_RDONLY); char q[4] = ""; if (h >= 0) { if (read(h, q, 4) < 0) q[0] = 0; close(h); } char p2[P]; snprintf(p2, sizeof p2, HOME "/tmp/list.dl%s", q[0] == '7' ? ".7z" : q[0] == 'R' ? ".rar" : ".zip"); if (!rename(p, p2)) { f = !add_mod(&g, p2, js(c, "name"), u, &m, 1); unlink(p2); } } unlink(p); }
      if (f) { m.on = jnum(c, "on") && m.nok + m.ntry; m.order = ord; snprintf(m.option, sizeof m.option, "%s", js(c, "option")); m.force = jnum(c, "force"); replan(&g, &m); mod_save(g.id, &m); got++; } else { if (miss++ < 3) { strncat(lost, lost[0] ? ", " : "", sizeof lost - strlen(lost) - 1); strncat(lost, js(c, "name"), sizeof lost - strlen(lost) - 1); } }
    }
    for (int i = 0; i < n; i++) if (mod_load(g.id, ms[i].id, &m) && !m.on && m.order < ord) { int used = 0; for (J *c = l->c; c; c = c->next) if ((uint32_t)jnum(c, "crc") == m.crc) used = 1; if (!used) { m.order = ord + i; mod_save(g.id, &m); } }
    free(ms); jfree(r); if (!reapply(&g, 0)) { if (miss) done(1, "Set up %d mods. %d must be added by hand: %s", got, miss, lost); else done(0, "Modlist ready: %d mod%s.", got, got == 1 ? "" : "s"); }
  }
}
static void *worker(void *u) {
  (void)u; for (;;) {
    pthread_mutex_lock(&GL); while (!jq) pthread_cond_wait(&jc, &GL); jobt *j = jq; jq = j->next; busy = 1; pthread_mutex_unlock(&GL);
    run_job(j); free(j); pthread_mutex_lock(&GL); busy = 0; job_text[0] = 0; job_pct = -1; pthread_mutex_unlock(&GL);
  } return 0;
}

/* ---------------- web ---------------- */
static int sendall(int s, const void *b, size_t n) { const char *p = b; while (n) { ssize_t w = send(s, p, n, 0); if (w <= 0) return -1; p += w; n -= w; } return 0; }
static void reply_c(int s, int code, const char *type, const void *b, size_t n, const char *keep) { char h[320]; int k = snprintf(h, sizeof h, "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nCache-Control: %s\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n", code, code == 200 ? "OK" : "Error", type, n, keep); if (!sendall(s, h, k)) sendall(s, b, n); }
static void reply(int s, int code, const char *type, const void *b, size_t n) { reply_c(s, code, type, b, n, !strncmp(type, "image", 5) ? "max-age=3600" : "no-store"); }
static void text(int s, int code, const char *t) { reply(s, code, "text/plain; charset=utf-8", t, strlen(t)); }
static int qarg(const char *q, const char *k, char *o, size_t n) {
  o[0] = 0; size_t kl = strlen(k); for (const char *p = q; p && *p; p = strchr(p, '&'), p = p ? p + 1 : 0) if (!strncmp(p, k, kl) && p[kl] == '=') { size_t i = 0; for (p += kl + 1; *p && *p != '&' && i < n - 1; p++) { unsigned c = (uint8_t)*p; if (c == '%' && isxdigit((uint8_t)p[1]) && isxdigit((uint8_t)p[2])) { char h[3] = { p[1], p[2], 0 }; c = strtoul(h, 0, 16); p += 2; } else if (c == '+') c = ' '; o[i++] = c < 32 ? ' ' : c; } o[i] = 0; return 1; } return 0;
}
static void enc(char *o, size_t n, const char *s) { size_t i = 0; for (; *s && i < n - 4; s++) if (isalnum((uint8_t)*s)) o[i++] = *s; else i += sprintf(o + i, "%%%02X", (uint8_t)*s); o[i] = 0; }
static int drop_list(sb *b, int k, const char *dir, const char *tid) { DIR *d = opendir(dir); struct dirent *e; if (!d) return k; while ((e = readdir(d)) && k < 200) if (e->d_name[0] != '.' && (arch_name(e->d_name) || in(ext(e->d_name), ".pak|.esp|.esm|.bsa|.ba2|" INSEXT))) { char p[P]; struct stat s; if (snprintf(p, sizeof p, "%s/%s", dir, e->d_name) >= (int)sizeof p || stat(p, &s)) continue; sbs(b, k++ ? "," : ""); sbs(b, "["); sbj(b, p); sbs(b, ","); sbj(b, e->d_name); whose_t w; int kn = who_known(p, &w); if (!kn) who_go = 1; sbf(b, ",%lld,%d,", (long long)s.st_size, !kn ? -1 : w.st == 2 ? 2 : !w.st ? 0 : !strcmp(w.tid, tid) ? 1 : w.st == 1 ? 4 : 2); sbj(b, kn ? w.name : ""); sbs(b, "]"); } closedir(d); return k; }
static const char *DROP[] = { HOME "/inbox", ROOTFS "/mnt/usb0/madhouse", ROOTFS "/mnt/usb1/madhouse", ROOTFS "/mnt/usb2/madhouse", ROOTFS "/mnt/usb3/madhouse", 0 };
/* looks into the files that wait to be added, one after another, off to the side */
static void *who_loop(void *u) { (void)u; for (;;) { sleep(1); if (!who_go || busy) continue; who_go = 0; for (int i = 0; DROP[i]; i++) { DIR *d = opendir(DROP[i]); struct dirent *e; while (d && (e = readdir(d))) { char p[P]; whose_t w; if (e->d_name[0] == '.' || !(arch_name(e->d_name) || in(ext(e->d_name), ".pak|.esp|.esm|.bsa|.ba2|" INSEXT)) || snprintf(p, sizeof p, "%s/%s", DROP[i], e->d_name) >= (int)sizeof p) continue; if (!who_known(p, &w)) who_get(p, &w); } if (d) closedir(d); } } return 0; }
/* ---- updates: look on GitHub now and then, and put a new version in place when the player says so ---- */
#ifdef MH_PS4
#define ELFN "madhouse-ps4.elf"
#define VERF "version-ps4.json"
#else
#define ELFN "madhouse.elf"
#define VERF "version.json"
#endif
#define UPSITE "https://raw.githubusercontent.com/FrostyHostMC/MADHOUSE/main/"
#define UPROOT "https://raw.githubusercontent.com/FrostyHostMC/MADHOUSE/"
/* nexHEN's own list of what starts with the console: one name a line, ?autoload behind the ones that do. -1 no nexHEN here, 0 off, 1 on */
#define NXPL NXH "/payloads.ini"
static int nx_auto(int set) {
  if (!isdir(NXH)) return -1; char *t = slurp(NXPL, 1 << 18, 0); sb b = { 0 }; int on = 0, seen = 0; size_t z = strlen(ELFN);
  for (char *p = t; p && *p;) { size_t l = strcspn(p, "\n"), c = l; while (c && (p[c - 1] == '\r' || p[c - 1] == ' ')) c--; int me = !strncasecmp(p, ELFN, z) && (c == z || p[z] == '?'); if (me) { on |= c > z && mm(p + z, c - z, "autoload"); if (set >= 0 && !seen++) sbf(&b, set ? ELFN "?autoload\n" : ELFN "\n"); } else if (set >= 0) { sbn(&b, p, l); sbs(&b, "\n"); } p += l + (p[l] == '\n'); }
  if (set >= 0) { if (!seen && set) sbs(&b, ELFN "?autoload\n"); char tmp[P]; snprintf(tmp, sizeof tmp, NXPL ".mh"); int bad = spit(tmp, b.s ? b.s : "", b.n) || rename(tmp, NXPL); chmod(NXPL, 0666); on = bad ? -2 : set; } free(t); free(b.s); return on;
}
static int nx_boot(int on, char *why, size_t wn);
static const char *const ELFS[] = { ROOTFS "/data/nexHEN/payloads/" ELFN, ROOTFS "/data/pldmgr/payloads/" ELFN, ROOTFS "/data/etaHEN/payloads/" ELFN, ROOTFS "/data/payloads/" ELFN,   /* the first four are watched by lookout() */
  ROOTFS "/data/ps5_autoloader/" ELFN, ROOTFS "/data/" ELFN, ROOTFS "/mnt/usb0/" ELFN, ROOTFS "/mnt/usb0/ps5_autoloader/" ELFN, ROOTFS "/mnt/usb0/payloads/" ELFN, ROOTFS "/mnt/usb1/" ELFN, ROOTFS "/mnt/usb1/ps5_autoloader/" ELFN, ROOTFS "/mnt/usb1/payloads/" ELFN, 0 };
/* switch it. The file has to be where nexHEN looks: if it's somewhere else on the console, a copy goes there */
static int nx_boot(int on, char *why, size_t wn) {
  if (!isdir(NXH)) { snprintf(why, wn, "nexHEN isn't on this console. Use the autoload list of the app you start payloads with."); return -1; } if (on) { int have = 0; for (int i = 0; i < 4; i++) have |= isfile(ELFS[i]); for (int i = 4; ELFS[i] && !have; i++) if (isfile(ELFS[i])) { mkdirs(NXH "/payloads"); have = !copyfile(ELFS[i], ELFS[0]); } if (!have) { snprintf(why, wn, "Put " ELFN " in /data/nexHEN/payloads first, so nexHEN can find it."); return -1; } }
  if (nx_auto(on) == -2) { snprintf(why, wn, "Couldn't save nexHEN's list."); return -1; } snprintf(why, wn, on ? "MADHOUSE starts with nexHEN from now on. Don't switch it on in another autoloader too." : "MADHOUSE doesn't start by itself any more."); return 0;
}
enum { UP_IDLE, UP_LOAD, UP_CHECK, UP_WRITE, UP_START, UP_FAIL, UP_MANUAL };
static struct { char v[24], sha[72], notes[2000], err[300]; double size; int stage, looked; } UPD; static pthread_mutex_t UL = PTHREAD_MUTEX_INITIALIZER;
static int newer(const char *a, const char *b) { int x[4] = { 0 }, y[4] = { 0 }; sscanf(a, "%d.%d.%d.%d", x, x + 1, x + 2, x + 3); sscanf(b, "%d.%d.%d.%d", y, y + 1, y + 2, y + 3); for (int i = 0; i < 4; i++) if (x[i] != y[i]) return x[i] > y[i]; return 0; }
/* The plain address can be five minutes behind a release. An address with the newest commit in it never is, and GitHub tells which that is */
static char up_at[120] = UPSITE;
static void up_where(char *o, size_t n) { sb b = { 0 }; char e[200]; int got = 0; if (!fetch("https://api.github.com/repos/FrostyHostMC/MADHOUSE/git/ref/heads/main", &b, 0, 0, e, sizeof e)) { sbn(&b, "", 1); J *j = jparse(b.s); const char *h = js(jg(j, "object"), "sha"); if (strlen(h) == 40 && strspn(h, "0123456789abcdef") == 40) { snprintf(o, n, UPROOT "%s/", h); got = 1; } jfree(j); } free(b.s); if (!got) snprintf(o, n, UPSITE); pthread_mutex_lock(&UL); snprintf(up_at, sizeof up_at, "%s", o); pthread_mutex_unlock(&UL); }
static int up_look(char *err, size_t en) {          /* 1 there is a newer one, 0 up to date, -1 couldn't look */
  char u[200]; sb b = { 0 }; char at[120]; up_where(at, sizeof at); snprintf(u, sizeof u, "%s" VERF "?t=%lld", at, (long long)time(0) / 60); if (fetch(u, &b, 0, 0, err, en)) { free(b.s); memset(&b, 0, sizeof b); snprintf(u, sizeof u, UPSITE VERF); if (!strcmp(at, UPSITE) || fetch(u, &b, 0, 0, err, en)) { free(b.s); return -1; } } sbn(&b, "", 1);
  J *j = jparse(b.s); const char *v = js(j, "version"), *s = js(j, "sha256"); double z = jnum(j, "size"); int ok = *v && strlen(v) < 24 && strspn(v, "0123456789.") == strlen(v) && strlen(s) == 64 && strspn(s, "0123456789abcdef") == 64 && z > 100000 && z < 256e6, r = -1;
  if (ok) { pthread_mutex_lock(&UL); UPD.looked = 1; r = newer(v, MH_VERSION); if (r) { snprintf(UPD.v, sizeof UPD.v, "%s", v); snprintf(UPD.sha, sizeof UPD.sha, "%s", s); UPD.size = z; sb n = { 0 }; int c = 0; J *l = jg(j, "notes"); for (J *x = l ? l->c : 0; x && c < 8; x = x->next) if (x->s) { if (c++) sbs(&n, "\n"); sbs(&n, x->s); } snprintf(UPD.notes, sizeof UPD.notes, "%s", n.s ? n.s : ""); free(n.s); } else UPD.v[0] = 0; pthread_mutex_unlock(&UL); }
  else snprintf(err, en, "GitHub's answer didn't make sense"); jfree(j); free(b.s); return r;
}
#define UPHAND HOME "/update-by-hand"
static void *up_go(void *u); static int part_running(void);
/* A new version goes in by itself when nothing is open or being done. 1: not now, ask again soon */
static int up_auto(void) {
  if (isfile(UPHAND) || !*UPD.v) return 0; pthread_mutex_lock(&GL); int k = busy || jq; pthread_mutex_unlock(&GL); char run[16]; big_app(run); if (k || part_running() || !strncmp(run, "PPSA", 4) || !strncmp(run, "CUSA", 4)) return 1;
  pthread_mutex_lock(&UL); int go = UPD.stage == UP_IDLE; if (go) { UPD.stage = UP_LOAD; UPD.err[0] = 0; } pthread_mutex_unlock(&UL); if (go) { NOTE("upd", "MADHOUSE %s is out. Getting it now.", UPD.v); up_go(0); } return 0;
}
static void trail(const char *w);
static void *up_watch(void *u) { (void)u; char e[300]; sleep(30); trail("is ready"); { char *v = slurp(HOME "/updated", 24, 0); if (v && !strcmp(v, MH_VERSION)) { char p[P]; snprintf(p, sizeof p, HOME "/told-%.20s", v); if (!isfile(p)) { spit(p, "1", 1); note("MADHOUSE is now version %s.", v); } } free(v); } for (int wait = 0; running;) { if (!wait--) { if (UPD.stage == UP_IDLE || UPD.stage >= UP_FAIL) { int r = up_look(e, sizeof e); wait = r < 0 ? 180 : 360; if (r > 0 && up_auto()) wait = 6; } else wait = 6; } for (int i = 0; i < 10 && running; i++) sleep(1); } return 0; }   /* every hour, or half an hour after a miss */
static void up_stage(int s, const char *f, ...) { va_list a; va_start(a, f); pthread_mutex_lock(&UL); vsnprintf(UPD.err, sizeof UPD.err, f, a); UPD.stage = s; pthread_mutex_unlock(&UL); va_end(a); printf("madhouse: update step %d %s\n", s, UPD.err); fflush(stdout); }
/* give a program to the ELF loader the console already runs */
static int up_start(const uint8_t *d, size_t n) {
  struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(9021); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); int s = socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return -1; struct timeval tv = { 20, 0 }; setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
  if (connect(s, (void *)&a, sizeof a)) { close(s); return -1; } for (size_t at = 0; at < n;) { ssize_t k = send(s, d + at, n - at, 0); if (k < 0 && errno == EINTR) continue; if (k <= 0) { close(s); return -1; } at += k; } shutdown(s, SHUT_WR); close(s); return 0;
}
static void *up_go(void *u) {
  /* look again first: what was seen hours ago may not be the newest any more, and then its checksum fits no file on the site */
  (void)u; { char e[300] = ""; up_stage(UP_LOAD, ""); int k = up_look(e, sizeof e); if (!k) { up_stage(UP_IDLE, ""); return 0; } } char v[24], sha[72], got[72] = "", err[300] = "", url[260]; double z; pthread_mutex_lock(&UL); strcpy(v, UPD.v); strcpy(sha, UPD.sha); z = UPD.size; pthread_mutex_unlock(&UL);
  static const char T[] = HOME "/update.elf"; uint8_t *d = 0; size_t n = 0; unlink(T);
  if (freegb(HOME) >= 0 && freegb(HOME) * 1e9 < z * 3) { up_stage(UP_FAIL, "There isn't enough free space on the console."); return 0; }
  for (int i = 0; i < 4 && strcmp(got, sha); i++) {   /* every version has its own address that never changes; the plain one can be a few minutes behind */
    if (i) { sleep(4); char e[300]; if (up_look(e, sizeof e) > 0) { pthread_mutex_lock(&UL); strcpy(v, UPD.v); strcpy(sha, UPD.sha); z = UPD.size; pthread_mutex_unlock(&UL); } }
    up_stage(UP_LOAD, ""); if (i & 1) snprintf(url, sizeof url, UPSITE ELFN "?v=%s", v); else { pthread_mutex_lock(&UL); snprintf(url, sizeof url, "%sbuilds/%s/" ELFN, up_at, v); pthread_mutex_unlock(&UL); }; if (fetch(url, 0, T, z, err, sizeof err)) { unlink(T); if (!(i & 1)) continue; up_stage(UP_FAIL, "%s.", err); return 0; }
    up_stage(UP_CHECK, ""); free(d); d = (uint8_t *)slurp(T, 256 << 20, &n); if (d && n == (size_t)z && n > 64 && !memcmp(d, "\177ELF", 4)) sha256_hex(d, n, got); }
  if (strcmp(got, sha)) { free(d); unlink(T); up_stage(UP_FAIL, "The download didn't match the one on GitHub, so nothing was changed. GitHub can need a few minutes after a release. Try again soon."); return 0; }
  up_stage(UP_WRITE, ""); int put_ = 0, bad = 0; for (int i = 0; ELFS[i]; i++) if (isfile(ELFS[i])) { if (spit(ELFS[i], d, n)) bad++; else { chmod(ELFS[i], 0777); put_++; } }
  if (bad && !put_) { free(d); unlink(T); up_stage(UP_FAIL, "The new file couldn't be saved, so nothing was changed."); return 0; }
  if (!put_) { char p[P]; snprintf(p, sizeof p, HOME "/" ELFN); if (rename(T, p)) spit(p, d, n); chmod(p, 0777); } else unlink(T);
  spit(HOME "/updated", v, strlen(v));
  /* It used to start the new one right here and close itself. A console went down during that, so now nothing is swapped while it runs */
  free(d); if (running) { up_stage(UP_MANUAL, put_ ? "MADHOUSE %s is saved. It starts the next time you load MADHOUSE, for example after you turn the PS5 on. Until then this version keeps working." : "MADHOUSE %s is saved as /data/madhouse/madhouse.elf. Copy it over your old one. It starts the next time you load it.", v); note("MADHOUSE %s is saved. It starts the next time you load MADHOUSE.", v); } return 0;
}
static double up_pct(void) { struct stat st; return UPD.stage == UP_LOAD ? (!stat(HOME "/update.elf", &st) && UPD.size > 0 ? st.st_size * 100.0 / UPD.size : 0) : 100; }
static void w_state(int s) {
  sb b = { 0 }; pthread_mutex_lock(&GL); sbf(&b, "{\"v\":\"" MH_VERSION "\",\"smp\":%d,\"smpver\":", smp_up); sbj(&b, smp_ver); sbf(&b, ",\"busy\":%d,\"pct\":%d,\"job\":", busy || jq, job_pct); sbj(&b, job_text); sbs(&b, ",\"msg\":"); sbj(&b, last_msg); sbf(&b, ",\"bad\":%d,\"n\":%d,\"ip\":", last_bad, msg_no); sbj(&b, ip); sbf(&b, ",\"free\":%.1f,\"size\":%.1f,\"scr\":%d", freegb(HOME), sizegb(HOME),
#ifdef MH_PS4
    0
#else
    1
#endif
    ); pthread_mutex_lock(&UL); sbf(&b, ",\"up\":{\"looked\":%d,\"stage\":%d,\"pct\":%.0f,\"size\":%.0f,\"v\":", UPD.looked, UPD.stage, up_pct(), UPD.size); sbj(&b, UPD.v); sbs(&b, ",\"notes\":"); sbj(&b, UPD.notes); sbs(&b, ",\"err\":"); sbj(&b, UPD.err); sbs(&b, "}"); pthread_mutex_unlock(&UL); { sbf(&b, ",\"nxa\":%d", nx_auto(-1));
#ifdef MH_PS4
  sbs(&b, ",\"ps4\":1");
#endif
  sbf(&b, ",\"mu\":{\"run\":%d,\"at\":%d,\"of\":%d,\"last\":%.0f,\"auto\":%d,\"err\":", MU.run || MU.want, MU.at, MU.of, mu_last ? difftime(time(0), mu_last) : -1, isfile(AUTOUP)); sbj(&b, MU.err); sbf(&b, "},\"selfup\":%d,\"popups\":%d", !isfile(HOME "/update-by-hand"), !isfile(HOME "/no-popups")); sbf(&b, ",\"cards\":%d,\"mt\":{\"open\":%d,\"run\":%d,\"scan\":%d,\"upd\":%d,\"bar\":%d}", !isfile(HOME "/plain-messages"), !muted("open"), !muted("run"), !muted("scan"), !muted("upd"), !muted("bar")); } sbs(&b, ",\"apps\":["); for (int i = 0; i < NHA; i++) { sbf(&b, "%s[\"%s\",", i ? "," : "", HA[i].id); sbj(&b, HA[i].name); sbf(&b, ",%d]", HAS[i]); } sbs(&b, "],\"games\":[");
  static game a[MAXG]; int n = NG; memcpy(a, GM, sizeof a);
  for (int i = 0; i < n; i++) { static struct { char id[16]; int gen, c, on, up; } sc[MAXG]; int c, on, nu; if (sc[i].gen == mod_gen && !strcmp(sc[i].id, a[i].id)) { c = sc[i].c; on = sc[i].on; nu = sc[i].up; } else { int gn = mod_gen; mod *ms; c = mods_of(a[i].id, &ms); on = nu = 0; for (int k = 0; k < c; k++) on += ms[k].on; free(ms); if (c) upd_count(a[i].id, &nu); strcpy(sc[i].id, a[i].id); sc[i].gen = gn; sc[i].c = c; sc[i].on = on; sc[i].up = nu; } sbs(&b, i ? ",{\"id\":" : "{\"id\":"); sbj(&b, a[i].id); sbs(&b, ",\"name\":"); sbj(&b, a[i].name); sbs(&b, ",\"engine\":"); sbj(&b, a[i].engine); sbs(&b, ",\"src\":"); sbj(&b, a[i].src); sbs(&b, ",\"ver\":"); sbj(&b, a[i].ver); sbf(&b, ",\"up\":%d,\"ps5\":%d,\"files\":%d,\"mods\":%d,\"on\":%d,\"t\":%ld}", nu, a[i].ps5, a[i].files, c, on, modded_at(a[i].id, c)); }
  pthread_mutex_unlock(&GL); sbs(&b, "]}"); reply(s, 200, "application/json", b.s, b.n); free(b.s);
}
static void report(const char *tid, sb *o);
/* the script mods of a game, and the keys their Lua files name, so buttons can be picked before the game ever ran */
static void key_scan(sb *b, const char *mod, const char *dir, int depth, int *n) {
  DIR *d = opendir(dir); struct dirent *e; while (d && (e = readdir(d))) { char f[P]; if (e->d_name[0] == '.' || snprintf(f, sizeof f, "%s/%s", dir, e->d_name) >= (int)sizeof f) continue; if (isdir(f)) { if (depth < 4) key_scan(b, mod, f, depth + 1, n); continue; } if (strcasecmp(ext(e->d_name), ".lua")) continue; char *t = slurp(f, 1 << 20, 0);
    for (char *q = t; q && (q = strstr(q, "RegisterKeyBind")); ) { q += 15; char key[40] = "", md[3][12]; int k = 0; const char *z = strstr(q, "function"); const char *nl = strchr(q, '\n'); if (!z || (nl && nl < z)) z = nl ? nl : q + strlen(q); for (const char *w = q; w < z; w++) { if (w[-1] != '.' ) continue; const char *a = w - 1; char o[40]; size_t l = strspn(w, "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_"); if (!l || l > 30) continue; snprintf(o, sizeof o, "%.*s", (int)l, w); if (a - q >= 11 && (!strncmp(a - 11, "ModifierKey", 11) || !strncmp(a - 12, "ModifierKeys", 12))) { if (k < 3 && l < 12) strcpy(md[k++], o); } else if (a - q >= 3 && !strncmp(a - 3, "Key", 3) && !*key) strcpy(key, o); }
      if (!*key || *n > 200) continue; for (int i = 0; i < k; i++) for (int j = i + 1; j < k; j++) if (strcmp(md[i], md[j]) > 0) { char x[12]; memcpy(x, md[i], 12); memcpy(md[i], md[j], 12); memcpy(md[j], x, 12); } char id[100] = ""; for (int i = 0; i < k; i++) { strcat(id, md[i]); strcat(id, "+"); } strcat(id, key); sbs(b, (*n)++ ? ",[" : "["); sbj(b, mod); sbs(b, ","); sbj(b, id); sbs(b, "]"); } free(t); } if (d) closedir(d);
}
static void key_mods(sb *b, const char *tid) {
  char p[P]; snprintf(p, sizeof p, UEDIR "/%s/Mods", tid); DIR *d = opendir(p); struct dirent *e; char nm[64][160]; int n = 0, k = 0; while (d && (e = readdir(d)) && n < 64) { char f[P]; if (e->d_name[0] == '.' || !strcasecmp(e->d_name, "shared") || snprintf(f, sizeof f, "%s/%s", p, e->d_name) >= (int)sizeof f || !isdir(f)) continue; snprintf(nm[n++], 160, "%s", e->d_name); } if (d) closedir(d);
  sbs(b, "\"kmods\":["); for (int i = 0; i < n; i++) { if (i) sbs(b, ","); sbj(b, nm[i]); } sbs(b, "],\"kfound\":["); for (int i = 0; i < n; i++) { char f[P]; snprintf(f, sizeof f, "%.1200s/%s", p, nm[i]); key_scan(b, nm[i], f, 0, &k); } sbs(b, "],");
}
/* What the keys of a mod do is written in its own files. The page works it out; this hands it the lines that can matter. */
static int key_line(const char *l, size_t n) { for (size_t i = 0; i + 3 <= n; i++) if (!strncasecmp(l + i, "key", 3) || !strncasecmp(l + i, "hot", 3) || (i + 4 <= n && !strncasecmp(l + i, "bind", 4))) return 1; return 0; }
static void key_text(sb *b, const char *nm, char *t, int lua, int *c) {
  size_t z = strlen(t); sbs(b, (*c)++ ? ",[" : "["); sbj(b, nm); sbs(b, ","); if (!lua || z < 40000) { if (z > 200000) t[200000] = 0; sbj(b, t); sbs(b, "]"); return; }
  int nl = 1; for (char *p = t; *p; p++) nl += *p == '\n'; char **L = malloc(nl * sizeof *L), *keep = calloc(nl, 1); if (!L || !keep) { free(L); free(keep); sbs(b, "\"\"]"); return; } int n = 0; for (char *p = t; p && n < nl; ) { L[n++] = p; p = strchr(p, '\n'); if (p) *p++ = 0; }
  for (int i = 0; i < n; i++) if (key_line(L[i], strlen(L[i]))) for (int k = i - 4; k < i + 14; k++) if (k >= 0 && k < n) keep[k] = 1;
  sb o = { 0 }; for (int i = 0; i < n && o.n < 600000; i++) if (keep[i]) { sbs(&o, L[i]); sbs(&o, "\n"); } else if (i && keep[i - 1]) sbs(&o, "\n"); sbj(b, o.s ? o.s : ""); sbs(b, "]"); free(o.s); free(L); free(keep);
}
static void key_src(sb *b, const char *dir, const char *rel, int depth, int docs, int *c, size_t *left) {
  DIR *d = opendir(dir); struct dirent *e; while (d && (e = readdir(d))) { char f[P], r[400]; if (e->d_name[0] == '.' || snprintf(f, sizeof f, "%s/%s", dir, e->d_name) >= (int)sizeof f || snprintf(r, sizeof r, "%s%s%s", rel, *rel ? "/" : "", e->d_name) >= (int)sizeof r) continue; if (isdir(f)) { if (depth < 5) key_src(b, f, r, depth + 1, docs, c, left); continue; }
    if (*c > 150 || !in(ext(e->d_name), docs ? ".txt|.md|.ini|.cfg|.toml|.html" : ".lua|.txt|.md|.ini|.cfg|.json|.toml")) continue; if (docs && in(ext(e->d_name), ".txt|.md|.html") && in(e->d_name, "license.txt|licence.txt|license.md|enabled.txt|mods.txt")) continue; char *t = slurp(f, 1 << 20, 0); if (!t) continue; size_t z = strlen(t); if (z && z < *left) { *left -= z; key_text(b, r, t, !strcasecmp(ext(e->d_name), ".lua"), c); } free(t); } if (d) closedir(d);
}
/* the description on the mod's own page, kept next to the mod so it is asked for once */
static void about_get(const char *tid, const char *mid, const from *f) {
  char p[P], u[200], err[200] = ""; moddir(p, tid, mid, "about.txt"); sb o = { 0 }; int bad = 1;
  if (!strcmp(f->site, "gb") && digits(f->page)) { sb r = { 0 }; snprintf(u, sizeof u, "https://gamebanana.com/apiv11/Mod/%s/ProfilePage", f->page); if (!fetch(u, &r, 0, 0, err, sizeof err)) { sbn(&r, "", 1); J *j = jparse(r.s); if (j) { bad = 0; sbs(&o, js(j, "_sText")); } jfree(j); } free(r.s); }
  else if (!strcmp(f->site, "nx") && digits(f->page) && digits(f->gid)) { char v[100]; snprintf(v, sizeof v, "{\"modId\":\"%s\",\"gameId\":\"%s\"}", f->page, f->gid); J *j = nexus("query($modId: ID!, $gameId: ID!) { mod(modId: $modId, gameId: $gameId) { summary description } }", v, err, sizeof err); if (j) { J *m = jg(jg(j, "data"), "mod"); bad = 0; if (m) sbf(&o, "%s\n%s", js(m, "summary"), js(m, "description")); jfree(j); } else if (strstr(err, "said")) bad = 0; }
  if (!bad) spit(p, o.s ? o.s : "", o.n); free(o.s);
}
static void w_keysrc(int s, const char *tid, int web) {
  sb b = { 0 }; char p[P]; snprintf(p, sizeof p, UEDIR "/%s/Mods", tid); DIR *d = opendir(p); struct dirent *e; char nm[64][160]; int n = 0, more = 0, asked = 0; while (d && (e = readdir(d)) && n < 64) { char f[P]; if (e->d_name[0] == '.' || !strcasecmp(e->d_name, "shared") || snprintf(f, sizeof f, "%s/%s", p, e->d_name) >= (int)sizeof f || !isdir(f)) continue; snprintf(nm[n++], 160, "%s", e->d_name); } if (d) closedir(d);
  pthread_mutex_lock(&GL); mod *ms; int k = mods_of(tid, &ms); pthread_mutex_unlock(&GL); size_t left = 6 << 20; sbs(&b, "{\"mods\":{");
  for (int i = 0; i < n; i++) { char f[P], need[220]; int c = 0; if (i) sbs(&b, ","); sbj(&b, nm[i]); sbs(&b, ":["); snprintf(f, sizeof f, "%.1200s/%s", p, nm[i]); key_src(&b, f, "", 0, 0, &c, &left); snprintf(need, sizeof need, "\"Mods/%s/", nm[i]);
    for (int m = 0; m < k; m++) { char q[P]; moddir(q, tid, ms[m].id, "plan.json"); char *pl = slurp(q, 8 << 20, 0); int mine = pl && strstr(pl, need); free(pl); if (!mine) continue; moddir(q, tid, ms[m].id, "files"); key_src(&b, q, "", 0, 1, &c, &left);
      from fr; moddir(q, tid, ms[m].id, "about.txt"); if (!isfile(q) && from_load(tid, ms[m].id, &fr) && digits(fr.page) && *fr.site) { if (web && asked++ < 12) about_get(tid, ms[m].id, &fr); else more = 1; } char *t = slurp(q, 1 << 19, 0); if (t && *t) key_text(&b, "page", t, 0, &c); free(t); }
    sbs(&b, "]"); }
  free(ms); sbf(&b, "},\"more\":%d}", more); reply(s, 200, "application/json", b.s, b.n); free(b.s);
}
/* the file loader in a game's layer */
static int apr_used(const game *g) { char p[P]; own_file(g->id, p); if (!isfile(p)) return 0; snprintf(p, sizeof p, LAY "/%s/fakelib/" APR_LIB, g->id); return isfile(p); }
static void w_game(int s, const char *tid) {
  sb b = { 0 }; sbs(&b, "{\"mods\":["); mod *ms; int n = mods_of(tid, &ms);
  for (int i = 0; i < n; i++) { char p[P]; if (i) sbs(&b, ","); mod_json(&b, &ms[i]); moddir(p, tid, ms[i].id, "plan.json"); char *t = slurp(p, 8 << 20, 0); sbs(&b, ",\"plan\":"); sbs(&b, t ? t : "null"); { from f; if (from_load(tid, ms[i].id, &f)) { sbs(&b, ",\"from\":"); from_json(&b, &f); } prevdir(p, tid, ms[i].id); if (isdir(p)) { char q2[P]; snprintf(q2, sizeof q2, "%.1000s/from.json", p); char *o = slurp(q2, 65536, 0); J *oj = jparse(o); sbs(&b, ",\"prev\":"); sbj(&b, *js(oj, "ver") ? js(oj, "ver") : "?"); jfree(oj); free(o); } } { int a2, b2; if (ue_needy(tid, ms[i].id, &a2, &b2)) sbf(&b, ",\"needs\":[%d,%d]", a2, b2); char wa[120]; if (ue_aged(tid, ms[i].id, &a2, &b2, wa, sizeof wa)) { sbf(&b, ",\"age\":[%d,%d,", a2, b2); sbj(&b, wa); sbs(&b, "]"); } } sbs(&b, "}"); free(t); } free(ms);
  { game lg; int lf = apr_flag(tid); sbf(&b, "],\"loader\":%d", lf < 0 ? 2 : getgame(tid, &lg) && apr_used(&lg) ? 1 : 0); } { game lg; const plo *l = getgame(tid, &lg) ? lo_game(lg.name) : 0; if (l) { sbs(&b, ",\"lo\":["); sbj(&b, l->name); sbf(&b, ",%d]", !lo_off(l)); } } pc_json(&b, tid); sbf(&b, ",\"rep\":%d,\"sample\":%d,\"drop\":[", isfile(HOME "/report.zip"), isfile(HOME "/sample.zip")); int k = 0; for (int i = 0; DROP[i]; i++) k = drop_list(&b, k, DROP[i], tid); { char lf[P]; snprintf(lf, sizeof lf, UEDIR "/%s/lua", tid); sbf(&b, "],\"scripts\":%d,\"nexhen\":%d,\"nxv\":%d,\"keys\":[", isfile(lf), nx_here(), nx_ver()); }
  { char p[P]; snprintf(p, sizeof p, UEDIR "/%s/files/keys.txt", tid); char *t = slurp(p, 1 << 18, 0), *e; int c = 0; for (char *s2 = t; s2 && (e = strchr(s2, '\n')); s2 = e + 1) { *e = 0; char *x = strchr(s2, '|'), *y = x ? strchr(x + 1, '|') : 0; if (!y) continue; *x = *y = 0; sbs(&b, c++ ? ",[" : "["); sbj(&b, s2); sbs(&b, ","); sbj(&b, x + 1); sbs(&b, ","); sbj(&b, y + 1); sbs(&b, "]"); } free(t);
    snprintf(p, sizeof p, UEDIR "/%s/log.txt", tid); size_t z = 0; t = slurp(p, 8 << 20, &z); sbs(&b, "],"); key_mods(&b, tid); sbs(&b, "\"log\":"); sbj(&b, t ? t + (z > 6000 ? z - 6000 : 0) : ""); free(t); }
  { disp d; disp_load(tid, &d); ue_profile pr; int k2 = !prof_load(tid, &pr); looks *ls = malloc(sizeof *ls); char cur[16] = ""; sbs(&b, ",\"looks\":["); if (ls) { looks_get(tid, ls); look_now(tid, &d, ls, cur); for (int i = 0; i < ls->n; i++) { sbs(&b, i ? ",[" : "["); sbj(&b, ls->v[i].id); sbs(&b, ","); sbj(&b, ls->v[i].name); sbs(&b, "]"); } } sbf(&b, "],\"look\":\"%s\",\"techs\":[", cur); if (ls && *cur) { char *tx = look_text(ls, cur); techt *tk = calloc(64, sizeof *tk); int tn = tk ? techs_of(tid, cur, tx, tk, 64) : 0; for (int i = 0; i < tn; i++) { sbf(&b, "%s[\"%s\",", i ? "," : "", tk[i].key); sbj(&b, tk[i].name); sbf(&b, ",%d,%d]", tk[i].on, tk[i].can); } free(tk); free(tx); } free(ls); sbs(&b, "]"); sbs(&b, ",\"display\":{"); for (int i = 0, c = 0; i < NDK; i++) if (d.v[i][0]) sbf(&b, "%s\"%s\":\"%s\"", c++ ? "," : "", DK[i].k, d.v[i]); char p[P]; snprintf(p, sizeof p, UEDIR "/%s/files/preset-mod.ini", tid);
    sbf(&b, "},\"studied\":%d,\"unreal\":%d,\"fxok\":%d,\"rateok\":%d,\"stats\":[", k2, k2 && pr.unreal, k2 && (pr.got[GOT_FLIP] || pr.got[GOT_CPUFLIP]) && pr.got[GOT_REG] && pr.got[GOT_ATTR], k2 && pr.got[GOT_RATE]);
    snprintf(p, sizeof p, UEDIR "/%s/files/stats.txt", tid); struct stat ss; char *t = stat(p, &ss) ? 0 : slurp(p, 1000, 0), *sv; int c = 0; for (char *l = t ? strtok_r(t, "\n", &sv) : 0; l; l = strtok_r(0, "\n", &sv)) { if (c++) sbs(&b, ","); sbj(&b, l); } { char p2[P], wy[16] = ""; int nr = 0; snprintf(p2, sizeof p2, HOME "/mods/%s/resume", tid); char *r = slurp(p2, 1 << 16, 0); if (r) { snprintf(wy, sizeof wy, "%.*s", (int)strcspn(r, "\n"), r); for (char *x = r; *x; x++) nr += *x == '\n'; } free(r); sbf(&b, "],\"auto\":%d,\"resume\":%d,\"why\":", is_auto(tid), nr); sbj(&b, wy); } sbf(&b, ",\"live\":%d", t && time(0) - ss.st_mtime < 8); free(t); }
  { char p[P]; snprintf(p, sizeof p, HOME "/mods/%s/waiting", tid); char *t = slurp(p, 1 << 16, 0), *sv; int k3 = 0; sbs(&b, ",\"waiting\":["); for (char *l = t ? strtok_r(t, "\n", &sv) : 0; l; l = strtok_r(0, "\n", &sv)) { char *q = strchr(l, '\t'), *z = q ? strchr(q + 1, '\t') : 0; if (!z) continue; *z = 0; if (k3++) sbs(&b, ","); sbj(&b, q[1] ? q + 1 : base(l)); } free(t); sbf(&b, "],\"readnow\":%d", isfile((snprintf(p, sizeof p, HOME "/mods/%s/told", tid), p))); }
  { char p[P]; snprintf(p, sizeof p, UEDIR "/%s/start.txt", tid); char *t = scr_on(tid) ? slurp(p, 500, 0) : 0; { char *w = 0, *r = 0; snprintf(p, sizeof p, UEDIR "/%s/locked", tid); w = slurp(p, 300, 0); if (!w) {} else { snprintf(p, sizeof p, UEDIR "/%s/report.txt", tid); r = slurp(p, 1 << 20, 0); } if (!w && t && *t) { sb rb; report(tid, &rb); r = rb.s; } sbs(&b, ",\"lock\":"); sbj(&b, w ? w : ""); sbs(&b, ",\"report\":"); sbj(&b, r ? r : ""); free(w); free(r); snprintf(p, sizeof p, UEDIR "/%s/start.txt", tid); }
    sbs(&b, ",\"startmsg\":"); sbj(&b, t ? t : ""); free(t); }
  sbs(&b, "}"); reply(s, 200, "application/json", b.s, b.n); free(b.s);
}
static void w_list(int s, const game *g) {
  sb b = { 0 }; sbs(&b, "{\"madhouse\":1,\"game\":"); sbj(&b, g->id); sbs(&b, ",\"gameName\":"); sbj(&b, g->name); sbs(&b, ",\"mods\":["); mod *ms; int n = mods_of(g->id, &ms);
  for (int i = 0; i < n; i++) { sbs(&b, i ? ",\n{\"name\":" : "\n{\"name\":"); sbj(&b, ms[i].name); sbs(&b, ",\"src\":"); sbj(&b, ms[i].src); sbs(&b, ",\"option\":"); sbj(&b, ms[i].option); sbf(&b, ",\"crc\":%u,\"size\":%.0f,\"on\":%d,\"force\":%d}", ms[i].crc, ms[i].size, ms[i].on, ms[i].force); }
  free(ms); sbs(&b, "\n]}\n"); reply(s, 200, "application/json", b.s, b.n); free(b.s);
}
/* the game's name in Nexus Mods' addresses. 1 found, 0 not there, -1 no answer */
static int nx_dom(const game *g, char *dom, size_t dn, char *err, size_t en) {
  char p[P]; *dom = 0; snprintf(p, sizeof p, HOME "/index/%s.nexus", g->id); char *c = slurp(p, 70, 0); if (c) snprintf(dom, dn, "%s", c); free(c); if (strspn(dom, "abcdefghijklmnopqrstuvwxyz0123456789") != strlen(dom)) dom[0] = 0;
  if (!dom[0]) {
    char nm[160]; short_name(g, nm, sizeof nm); int best = 0; for (int tries = 0; tries < 2 && best < 2; tries++) { if (tries && !cut_name(nm)) break; sb v = { 0 }; sbs(&v, "{\"filter\":{\"name\":{\"value\":"); sbj(&v, nm); sbs(&v, ",\"op\":\"WILDCARD\"}}}");
      J *j = nexus("query($filter: GamesSearchFilter) { games(filter: $filter, count: 80, offset: 0, sort: [{ downloads: { direction: DESC } }]) { nodes { name domainName } } }", v.s, err, en); free(v.s); if (!j) return -1;
      J *l = jg(jg(jg(j, "data"), "games"), "nodes"); for (J *x = l ? l->c : 0; x; x = x->next) { int k = same_game(g->name, js(x, "name")); if (k > best) { best = k; snprintf(dom, dn, "%.70s", js(x, "domainName")); } } jfree(j); }
    if (!dom[0] || strspn(dom, "abcdefghijklmnopqrstuvwxyz0123456789") != strlen(dom)) return 0; spit(p, dom, strlen(dom)); } return 1;
}
/* how many mods Nexus Mods has for it. -1 no answer, 0 none */
static int nx_count(const game *g) { char dom[80], err[200] = ""; int r = nx_dom(g, dom, sizeof dom, err, sizeof err); if (r < 1) return r; sb v = { 0 }; sbs(&v, "{\"filter\":{\"gameDomainName\":{\"value\":"); sbj(&v, dom); sbs(&v, ",\"op\":\"EQUALS\"}}}"); J *j = nexus("query($filter: ModsFilter) { mods(filter: $filter, count: 1, offset: 0) { totalCount } }", v.s, err, sizeof err); free(v.s); if (!j) return -1; J *m = jg(jg(j, "data"), "mods"); int n = m ? (int)jnum(m, "totalCount") : -1; jfree(j); return n; }
static void w_nexus(int s, const game *g, const char *q, int page) {
  char dom[80] = "", err[200] = "Couldn't reach Nexus Mods"; { int r = nx_dom(g, dom, sizeof dom, err, sizeof err); if (r < 0) { text(s, 502, err); return; } if (!r) { text(s, 200, "{\"none\":1,\"mods\":[]}"); return; } }
  sb v = { 0 }; sbs(&v, "{\"filter\":{\"gameDomainName\":{\"value\":"); sbj(&v, dom); sbs(&v, ",\"op\":\"EQUALS\"}"); if (*q) { sbs(&v, ",\"name\":{\"value\":"); sbj(&v, q); sbs(&v, ",\"op\":\"WILDCARD\"}"); } sbf(&v, "},\"offset\":%d}", (page < 1 ? 0 : page - 1) * 20);
  J *j = nexus("query($filter: ModsFilter, $offset: Int!) { mods(filter: $filter, sort: [{ downloads: { direction: DESC } }], count: 20, offset: $offset) { totalCount nodes { modId name summary thumbnailUrl pictureUrl author downloads endorsements adultContent } } }", v.s, err, sizeof err); free(v.s); if (!j) { text(s, 502, err); return; }
  J *ms = jg(jg(j, "data"), "mods"), *l = jg(ms, "nodes"); sb b = { 0 }; int k = 0, raw = 0; sbs(&b, "{\"mods\":[");
  for (J *x = l ? l->c : 0; x; x = x->next) { raw++; if (jnum(x, "adultContent")) continue; const char *pic = *js(x, "thumbnailUrl") ? js(x, "thumbnailUrl") : js(x, "pictureUrl"); if (strncmp(pic, "https://staticdelivery.nexusmods.com/", 37) || strpbrk(pic, "()'\"\\ ")) pic = "";
    sbf(&b, "%s{\"id\":%.0f,\"likes\":%.0f,\"name\":", k++ ? "," : "", jnum(x, "modId"), jnum(x, "endorsements")); sbj(&b, js(x, "name")); sbs(&b, ",\"by\":"); sbj(&b, js(x, "author")); sbs(&b, ",\"cat\":\"\",\"about\":"); sbj(&b, js(x, "summary")); sbs(&b, ",\"pic\":"); sbj(&b, pic); sbf(&b, ",\"url\":\"https://www.nexusmods.com/%s/mods/%.0f\"}", dom, jnum(x, "modId")); }
  sbf(&b, "],\"more\":%d}", raw >= 20); jfree(j); reply(s, 200, "application/json", b.s, b.n); free(b.s);
}
static void w_find(int s, const game *g, const char *q, int page) {
  char u[1600], e[700], id[24] = "", p[P], err[200] = "Couldn't reach GameBanana"; sb r = { 0 }; snprintf(p, sizeof p, HOME "/index/%s.gb", g->id); unlink(p); snprintf(p, sizeof p, HOME "/index/%s.gbid", g->id); char *c = slurp(p, 20, 0); if (c) snprintf(id, sizeof id, "%s", c); free(c);
  if (!id[0] || strspn(id, "0123456789") != strlen(id)) {
    char nm[160]; int best = 0; id[0] = 0; short_name(g, nm, sizeof nm);
    for (int tries = 0; tries < 2 && best < 2; tries++) { if (tries && !cut_name(nm)) break; enc(e, sizeof e, nm); snprintf(u, sizeof u, "https://gamebanana.com/apiv11/Util/Game/NameMatch?_sName=%s", e); r.n = 0; if (fetch(u, &r, 0, 0, err, sizeof err)) { text(s, 502, err); free(r.s); return; }
      J *j = jparse(r.s), *l = jg(j, "_aRecords"); for (J *x = l ? l->c : 0; x; x = x->next) { int k = same_game(g->name, js(x, "_sName")); if (k > best) { best = k; snprintf(id, sizeof id, "%.0f", jnum(x, "_idRow")); } } jfree(j); }
    if (!id[0]) { text(s, 200, "{\"none\":1,\"mods\":[]}"); free(r.s); return; } spit(p, id, strlen(id));
  }
  snprintf(u, sizeof u, "https://gamebanana.com/apiv11/Mod/Index?_nPerpage=20&_nPage=%d&_aFilters%%5BGeneric_Game%%5D=%s", page < 1 ? 1 : page, id); if (*q) { enc(e, sizeof e, q); strcat(u, "&_aFilters%5BGeneric_Name%5D="); strncat(u, e, 600); } else strcat(u, "&_sSort=popular");
  r.n = 0; if (fetch(u, &r, 0, 0, err, sizeof err)) { text(s, 502, err); free(r.s); return; } J *j = jparse(r.s), *l = jg(j, "_aRecords"); sb b = { 0 }; sbs(&b, "{\"mods\":["); int k = 0, raw = 0;
  for (J *x = l ? l->c : 0; x; x = x->next) { raw++; J *gm = jg(x, "_aGame"); if (gm) { char t[24]; snprintf(t, sizeof t, "%.0f", jnum(gm, "_idRow")); if (strcmp(t, id)) continue; } if (jnum(x, "_bHasContentRatings") || jnum(x, "_bIsObsolete") || (jg(x, "_bHasFiles") && !jnum(x, "_bHasFiles"))) continue;
    J *im = jg(jg(x, "_aPreviewMedia"), "_aImages"); im = im ? im->c : 0; char pic[400] = ""; if (im) snprintf(pic, sizeof pic, "%.180s/%.180s", js(im, "_sBaseUrl"), *js(im, "_sFile530") ? js(im, "_sFile530") : *js(im, "_sFile220") ? js(im, "_sFile220") : js(im, "_sFile")); if (strncmp(pic, "https://images.gamebanana.com/", 30)) pic[0] = 0;
    sbf(&b, "%s{\"id\":%.0f,\"likes\":%.0f,\"name\":", k++ ? "," : "", jnum(x, "_idRow"), jnum(x, "_nLikeCount")); sbj(&b, js(x, "_sName")); sbs(&b, ",\"by\":"); sbj(&b, js(jg(x, "_aSubmitter"), "_sName")); sbs(&b, ",\"cat\":"); sbj(&b, js(jg(x, "_aRootCategory"), "_sName")); sbs(&b, ",\"pic\":"); sbj(&b, pic); sbs(&b, "}"); }
  sbf(&b, "],\"more\":%d}", raw >= 20); jfree(j); reply(s, 200, "application/json", b.s, b.n); free(b.s); free(r.s);
}
static void w_files(int s, const char *id) {
  char u[200], err[200] = ""; sb r = { 0 }; if (!*id || strspn(id, "0123456789") != strlen(id)) { text(s, 400, "no"); return; } snprintf(u, sizeof u, "https://gamebanana.com/apiv11/Mod/%s/ProfilePage", id); if (fetch(u, &r, 0, 0, err, sizeof err)) { text(s, 502, err); free(r.s); return; }
  J *j = jparse(r.s), *l = jg(j, "_aFiles"); sb b = { 0 }; int k = 0; sbs(&b, "{\"files\":["); for (J *x = l ? l->c : 0; x; x = x->next) { sbf(&b, "%s{\"id\":%.0f,\"size\":%.0f,\"file\":", k++ ? "," : "", jnum(x, "_idRow"), jnum(x, "_nFilesize")); sbj(&b, js(x, "_sFile")); sbs(&b, ",\"about\":"); sbj(&b, js(x, "_sDescription")); sbs(&b, "}"); } sbs(&b, "]}"); jfree(j); reply(s, 200, "application/json", b.s, b.n); free(b.s); free(r.s);
}
static void w_pic(int s, const char *tid, int art) {     /* the game's own icon, or its wide background */
  static const char *F[2][4] = { { "icon0.png", 0 }, { "pic1.png", "pic0.png", "pic2.png", 0 } }; game g; char d[6][P], p[P + 16]; size_t n;
  if (!okid(tid) || !getgame(tid, &g)) { text(s, 404, "no"); return; } snprintf(d[0], P, ROOTFS "/user/appmeta/%s", tid); snprintf(d[1], P, "%.1000s/sce_sys", g.path); snprintf(d[2], P, ROOTFS "/system_data/priv/appmeta/%s", tid); snprintf(d[3], P, "%.1000s/sce_sys", g.tree); snprintf(d[4], P, ROOTFS "/user/appmeta/external/%s", tid); snprintf(d[5], P, ROOTFS "/system_data/priv/appmeta/external/%s", tid);
  for (int f = 0; F[art][f]; f++) for (int i = 0; i < 6; i++) { snprintf(p, sizeof p, "%s/%s", d[i], F[art][f]); char *b = slurp(p, 24 << 20, &n); if (b && n > 8 && !memcmp(b, "\x89PNG", 4)) { reply(s, 200, "image/png", b, n); free(b); return; } free(b); } text(s, 404, "no");
}
static void w_map(int s, const char *tid) { char p[P], h[300]; snprintf(p, sizeof p, UEDIR "/%s/game.map", tid); size_t n = 0; char *d = okid(tid) ? slurp(p, 16 << 20, &n) : 0; if (!d) { text(s, 404, "no"); return; } int k = snprintf(h, sizeof h, "HTTP/1.0 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: %zu\r\nContent-Disposition: attachment; filename=\"%s.map\"\r\nCache-Control: no-store\r\n\r\n", n, tid); for (size_t at = 0; at < (size_t)k;) { ssize_t r = send(s, h + at, k - at, 0); if (r <= 0) break; at += r; } for (size_t at = 0; at < n;) { ssize_t r = send(s, d + at, n - at, 0); if (r <= 0) break; at += r; } free(d); }
static void w_zip(int s, const char *zn) {
  char zp[200]; snprintf(zp, sizeof zp, HOME "/%s", zn); int f = open(zp, O_RDONLY); if (f < 0) { text(s, 404, "no"); return; } char h[300], *b = malloc(1 << 18); long long z = lseek(f, 0, SEEK_END); lseek(f, 0, SEEK_SET); int k = snprintf(h, sizeof h, "HTTP/1.1 200 OK\r\nContent-Type: application/zip\r\nContent-Length: %lld\r\nContent-Disposition: attachment; filename=\"madhouse-sample.zip\"\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n", z); ssize_t r; if (b && !sendall(s, h, k)) while ((r = read(f, b, 1 << 18)) > 0) if (sendall(s, b, r)) break; free(b); close(f);
}
static void w_cover(int s, const char *tid) {            /* the player's own cover: /data/madhouse/covers/PPSA12345.jpg */
  static const char *X[] = { "jpg", "png", "jpeg", "webp" }; char p[P]; size_t n; if (okid(tid)) for (int i = 0; i < 4; i++) { snprintf(p, sizeof p, HOME "/covers/%s.%s", tid, X[i]); char *b = slurp(p, 24 << 20, &n); if (!b) continue;
    const char *t = n > 12 && !memcmp(b, "\x89PNG", 4) ? "image/png" : n > 12 && !memcmp(b, "\xFF\xD8\xFF", 3) ? "image/jpeg" : n > 12 && !memcmp(b, "RIFF", 4) && !memcmp(b + 8, "WEBP", 4) ? "image/webp" : 0; if (t) { reply(s, 200, t, b, n); free(b); return; } free(b); }
  text(s, 404, "no");
}
/* Start a game. This page runs in the console's browser, which can hold the screen, so whatever has it is closed first;
 * asking for a second one while it's still there only gets the PS5's "can't start" message. */
typedef struct { char tid[16], name[200]; } play_t;
static void *play_go(void *u) {
  static pthread_mutex_t one = PTHREAD_MUTEX_INITIALIZER; play_t a = *(play_t *)u; free(u); if (pthread_mutex_trylock(&one)) return 0; usleep(700000);   /* let the page show its answer */
  char run[16]; int id = big_app(run), r = -1; if (id > 0 && strcmp(run, a.tid)) { int k = close_app(id); printf("madhouse: closed %s (0x%x)\n", *run ? run : "?", k); for (int i = 0; i < 40 && big_app(run) == id; i++) usleep(200000); usleep(800000); }
  /* mods that are only off because the PS5 restarted come back with Play. Not when the console went down right after the game opened with them, or when something else turned them off */
  { const char *tid = a.tid; char p[P]; char *w = slurp(TF("resume"), 1 << 16, 0); if (w && !strncmp(w, "restart\n", 8)) { if (locked(tid) || isfile(TF("in-game"))) note("The PS5 went down soon after %.60s opened with mods, so they stay off. Turn on one at a time to find the one that did it.", a.name); else { jobt pj; memset(&pj, 0, sizeof pj); strcpy(pj.act, "resume"); strcpy(pj.a, "play"); snprintf(pj.tid, sizeof pj.tid, "%s", a.tid); int no = prep_no; push(pj); for (int i = 0; i < 3000 && prep_no == no; i++) usleep(100000); } } free(w); }
  { jobt pj; memset(&pj, 0, sizeof pj); strcpy(pj.act, "prep"); snprintf(pj.tid, sizeof pj.tid, "%s", a.tid); int no = prep_no; push(pj); for (int i = 0; i < 3000 && prep_no == no; i++) usleep(100000); }   /* after the other game closed, so its memory is free */
  { game lg; char lw[400]; if (getgame(a.tid, &lg)) { int lr = lo_need(&lg, lw, sizeof lw); if (lr) note(lw + (strncmp(lw, "But ", 4) ? 0 : 4)); else if (*lw) sleep(5); } }   /* the loader comes before the game */
  { game dg; if (getgame(a.tid, &dg) && is_disc(&dg)) { note("Opening PS5SX2. Choose %.100s there. With mods on, take the one that says MADHOUSE.", dg.name); snprintf(a.tid, sizeof a.tid, EMUID); } }   /* a disc is played in the emulator */
  for (int i = 0; i < 2; i++) { r = launch(a.tid); printf("madhouse: start %s: 0x%x\n", a.tid, r); if (r >= 0) break; sleep(2); if (big_app(run) > 0 && !strcmp(run, a.tid)) { r = 0; break; } }
  if (r == (int)0x80020060) note("The PS5 can't open %s. Its package can't be unlocked by the jailbreak that's running (0x80020060). Mods have nothing to do with it.", a.name); else if (r < 0) note("MADHOUSE couldn't start %s (0x%x). Start it from the home screen.", a.name, r); pthread_mutex_unlock(&one); return 0;
}
static void part_link(int s);
#ifndef MH_PS4
#include "far.h"
#include "pads.h"
#endif
#ifdef MH_PS4
/* the same page, talking about the console it runs on */
static const unsigned char *page_here(void) { static unsigned char *p; if (p) return p; unsigned char *q = malloc(page_html_len); if (!q) return a_page_html; memcpy(q, a_page_html, page_html_len); for (size_t i = 0; i + 3 < page_html_len; i++) if (!memcmp(q + i, "PS5", 3) && !(i && q[i - 1] == '\'')) q[i + 2] = '4'; return p = q; }
#else
#define page_here() a_page_html
#endif
static void *client(void *u) {
  int s = (int)(intptr_t)u; struct timeval tv = { 30, 0 }; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
  char *b = malloc(262145), m[8] = "", t[8192] = "", *h = 0; size_t n = 0; if (!b) { close(s); return 0; }
  while (n < 16384 && !h) { ssize_t r = recv(s, b + n, 16384 - n, 0); if (r <= 0) break; n += r; b[n] = 0; h = strstr(b, "\r\n\r\n"); }
  if (!h || sscanf(b, "%7s %8191s", m, t) != 2) goto out; if (!strcmp(m, "PART")) { if (!strcmp(t, "/pc")) pc_serve(s); else part_link(s); goto out; }
  { *h = 0; h += 4; char *cl = strcasestr(b, "\r\nContent-Length:"); double want = cl ? atof(cl + 17) : 0; int ours = strcasestr(b, "\r\nX-Madhouse: 1") != 0, far = strcasestr(b, "\r\nX-Far: 1") != 0; (void)far; size_t have = n - (h - b); char *q = strchr(t, '?'), tid[16], nm[256], v[1100]; if (q) *q++ = 0; else q = ""; qarg(q, "tid", tid, sizeof tid); game g; int known = okid(tid) && getgame(tid, &g);
    if (!strcmp(m, "GET")) {
      if (!strcmp(t, "/")) { reply(s, 200, "text/html; charset=utf-8", page_here(), page_html_len); } else if (!strcmp(t, "/icon.png")) reply(s, 200, "image/png", a_icon_png, icon_png_len); else if (!strncmp(t, "/a/", 3)) {
        #define AS(n, x, ty) { #n x, ty, a_##n, n##_len }
        static const struct { const char *n, *ty; const unsigned char *d; size_t l; } A[] = { AS(font, ".woff2", "font/woff2"), AS(head, ".woff2", "font/woff2"), AS(hero, ".png", "image/png"), AS(home_b, ".png", "image/png"), AS(home_f, ".png", "image/png"), AS(cover_b, ".png", "image/png"), AS(cover_f, ".png", "image/png"), AS(cyl, ".png", "image/png"), AS(cut, ".png", "image/png"), };
        size_t k = 0; while (k < sizeof A / sizeof *A && strcmp(t + 3, A[k].n)) k++; if (k < sizeof A / sizeof *A) reply_c(s, 200, A[k].ty, A[k].d, A[k].l, "max-age=31536000, immutable"); else reply(s, 404, "text/plain", "no", 2); }
      else if (!strcmp(t, "/log.txt")) { char id2[40]; qarg(q, "id", id2, sizeof id2); w_log(s, id2, 1); }
      else if (ours && !strcmp(t, "/logs")) w_logs(s); else if (ours && !strcmp(t, "/log")) { char id2[40]; qarg(q, "id", id2, sizeof id2); w_log(s, id2, 0); }
      else if (!strcmp(t, "/icon")) w_pic(s, tid, 0); else if (!strcmp(t, "/art")) w_pic(s, tid, 1); else if (!strcmp(t, "/cover")) w_cover(s, tid); else if (!strcmp(t, "/sample.zip") || !strcmp(t, "/report.zip")) w_zip(s, t + 1); else if (!strcmp(t, "/game.map")) w_map(s, tid); else if (!ours && strcmp(t, "/list")) text(s, 403, "no"); else if (!strcmp(t, "/state")) w_state(s);
#ifndef MH_PS4
      else if (!strcmp(t, "/pads")) { sb b2 = { 0 }; pd_json(&b2); reply(s, 200, "application/json", b2.s, b2.n); free(b2.s); }
      else if (!strcmp(t, "/far")) { sb b2 = { 0 }; far_json(&b2); reply(s, 200, "application/json", b2.s, b2.n); free(b2.s); }
#endif
      else if (!known) text(s, 404, "no");
      else if (!strcmp(t, "/game")) w_game(s, tid); else if (!strcmp(t, "/list")) w_list(s, &g); else if (!strcmp(t, "/keysrc")) { char w[4]; qarg(q, "web", w, sizeof w); w_keysrc(s, tid, *w == '1'); } else if (!strcmp(t, "/find")) { char pg[8]; qarg(q, "q", nm, sizeof nm); qarg(q, "page", pg, sizeof pg); { char si[12]; qarg(q, "site", si, sizeof si); if (!strcmp(si, "nexus")) w_nexus(s, &g, nm, atoi(pg)); else w_find(s, &g, nm, atoi(pg)); } } else if (!strcmp(t, "/files")) { qarg(q, "id", nm, sizeof nm); w_files(s, nm); } else text(s, 404, "no");
      goto out; }
    if (strcmp(m, "POST") || !ours) { text(s, 403, "no"); goto out; }   /* other websites can't add that header */
    if (!strcmp(t, "/quit")) { text(s, 200, "ok"); running = 0;
#ifndef MH_PS4
      { int c; free(lk_ask("POST", "/quit", 0, 0, &c)); }
#endif
      shutdown(lfd, SHUT_RDWR); goto out; }
    if (!strcmp(t, "/look")) { char e2[300] = ""; int r = up_look(e2, sizeof e2); text(s, r < 0 ? 500 : 200, r < 0 ? e2 : r ? "new" : "same"); goto out; }
    if (!strcmp(t, "/update")) { const char *no = 0; pthread_mutex_lock(&GL); int k = busy || jq; pthread_mutex_unlock(&GL); int part = part_running(); char run2[16]; big_app(run2); int open2 = !strncmp(run2, "PPSA", 4) || !strncmp(run2, "CUSA", 4); pthread_mutex_lock(&UL);
      if (!*UPD.v) no = "There's nothing to update"; else if (UPD.stage > UP_IDLE && UPD.stage < UP_FAIL) no = ""; else if (k) no = "MADHOUSE is still working. Try again when it's done"; else if (part || open2) no = "A game is open. Close it first, then update"; else { UPD.stage = UP_LOAD; UPD.err[0] = 0; } pthread_mutex_unlock(&UL);
      if (no && *no) { text(s, 409, no); goto out; } if (!no) { pthread_t th; if (pthread_create(&th, 0, up_go, 0)) up_stage(UP_FAIL, "The update didn't start."); else pthread_detach(th); } text(s, 200, "ok"); goto out; }
    if (!strcmp(t, "/checkmods")) { MU.want = 1; text(s, 200, "ok"); goto out; }
    if (!strcmp(t, "/cards")) { char v2[4]; qarg(q, "v", v2, sizeof v2); int off = *v2 == '0', bad = off ? spit(HOME "/plain-messages", "1", 1) : (unlink(HOME "/plain-messages"), 0); if (!bad) note(off ? "Messages show here now." : "Messages look like this now."); text(s, bad ? 500 : 200, bad ? "Couldn't save that" : "ok"); goto out; }
    if (!strcmp(t, "/mute")) { char k2[8], v2[4], p2[P]; qarg(q, "k", k2, sizeof k2); qarg(q, "v", v2, sizeof v2); if (!in(k2, "open|run|scan|upd|bar")) { text(s, 400, "no"); goto out; } snprintf(p2, sizeof p2, HOME "/mute-%s", k2); int bad = *v2 == '1' ? spit(p2, "1", 1) : (unlink(p2), isfile(p2)); text(s, bad ? 500 : 200, bad ? "Couldn't save that" : "ok"); goto out; }
    if (!strcmp(t, "/clearlogs")) { DIR *d2 = opendir(LOGS); struct dirent *e2; char p2[P]; pthread_mutex_lock(&LGL); while (d2 && (e2 = readdir(d2))) { snprintf(p2, sizeof p2, LOGS "/%s", e2->d_name); if (*e2->d_name != '.' && (!*sess_f || strcmp(p2, sess_f))) unlink(p2); } if (d2) closedir(d2); pthread_mutex_unlock(&LGL); text(s, 200, "ok"); goto out; }
    if (!strcmp(t, "/popups")) { char v2[4]; qarg(q, "v", v2, sizeof v2); int bad = *v2 == '0' ? spit(NOPOP, "1", 1) : (unlink(NOPOP), 0); text(s, bad ? 500 : 200, bad ? "Couldn't save that" : "ok"); goto out; }
    if (!strcmp(t, "/selfup")) { char v2[4]; qarg(q, "v", v2, sizeof v2); int bad = *v2 == '0' ? spit(UPHAND, "1", 1) : (unlink(UPHAND), 0); text(s, bad ? 500 : 200, bad ? "Couldn't save that" : "ok"); goto out; }
    if (!strcmp(t, "/autoup")) { char v2[4]; qarg(q, "v", v2, sizeof v2); int bad = *v2 == '1' ? spit(AUTOUP, "1", 1) : (unlink(AUTOUP), 0); text(s, bad ? 500 : 200, bad ? "Couldn't save that" : "ok"); goto out; }
#ifndef MH_PS4
    if (!strcmp(t, "/withps5")) { char v2[8], w2[200] = ""; qarg(q, "v", v2, sizeof v2); int bad = nx_boot(atoi(v2) > 0, w2, sizeof w2); done(bad, "%s", w2); text(s, 200, "ok"); goto out; }
    if (!strcmp(t, "/pads")) { char a2[12], v2[24]; qarg(q, "do", a2, sizeof a2); qarg(q, "v", v2, sizeof v2); const char *no = pd_do(a2, v2); text(s, no ? 409 : 200, no ? no : "ok"); goto out; }
    if (!strcmp(t, "/far")) { char v2[8]; qarg(q, "v", v2, sizeof v2); int bad = far_set(v2); text(s, bad ? 500 : 200, bad ? "Couldn't save that" : "ok"); goto out; }
    if (!strcmp(t, "/screen") || !strcmp(t, "/screenanswer") || !strcmp(t, "/screenend")) {   /* the console's picture on this device; the helper does it */
      char q2[400], id[40], a1[12], a2[12], a3[12]; qarg(q, "id", id, sizeof id); qarg(q, "h", a1, sizeof a1); qarg(q, "k", a2, sizeof a2); qarg(q, "p", a3, sizeof a3); if (strspn(id, "0123456789-") != strlen(id) || strspn(a3, "0123456789abcdefABCDEF") != strlen(a3) || want > 60000) { text(s, 400, "no"); goto out; }
      while (have < want) { ssize_t r = recv(s, h + have, (size_t)want - have, 0); if (r <= 0) { text(s, 400, "no"); goto out; } have += r; } if (!t[7] && lk_need()) { pthread_mutex_lock(&FAL); snprintf(v, sizeof v, "%s", far_err); pthread_mutex_unlock(&FAL); text(s, 500, v); goto out; }
      if (!t[7]) snprintf(q2, sizeof q2, "/show?h=%d&k=%d&p=%s&away=%d", atoi(a1), atoi(a2), a3, far); else snprintf(q2, sizeof q2, "/show%s?id=%s", t + 7, id); int c = 0; char *o = lk_ask("POST", q2, h, have, &c); if (!o || c != 200) text(s, c ? c : 500, o && *o ? o : "The PS5 didn't open its screen"); else reply(s, 200, "application/json", o, strlen(o)); free(o); goto out; }
#endif
    if (!strcmp(t, "/note")) {                    /* a few words from the page, such as why a sound didn't play; they go in the report */
      char w[160]; qarg(q, "t", w, sizeof w); for (char *c = w; *c; c++) if ((uint8_t)*c < 32 || (uint8_t)*c > 126) *c = ' '; size_t n = 0; char *o = slurp(HOME "/page.txt", 16384, &n); sb b = { 0 }; if (o && n < 8000) sbn(&b, o, n); free(o); sbf(&b, "%s %s\n", MH_VERSION, w); if (*w) spit(HOME "/page.txt", b.s, b.n); free(b.s); text(s, 200, "ok"); goto out; }
    if (!strcmp(t, "/tile")) { unlink(TILEV); tile(); text(s, 200, "ok"); goto out; }
    if (!strcmp(t, "/kind")) {                    /* the player says what it is: 1 a game, 2 homebrew, 0 let MADHOUSE tell */
      char k2[4]; qarg(q, "k", k2, sizeof k2); int k3 = atoi(k2); game kg; if (!okid(tid) || k3 < 0 || k3 > 2 || (!getgame(tid, &kg) && !is_app(tid))) { text(s, 400, "no"); goto out; } if (k3 == 2) { mod *ms; int n2 = mods_of(tid, &ms), on = 0; for (int i = 0; i < n2; i++) on += ms[i].on; free(ms); if (on) { text(s, 409, "It has mods that are on. Turn them off first."); goto out; } }
      if (kind_say(tid, k3)) { text(s, 500, "Couldn't save that"); goto out; } jobt o; memset(&o, 0, sizeof o); strcpy(o.act, "scan"); strcpy(o.a, "k"); push(o); text(s, 200, "ok"); goto out; }
    jobt j; memset(&j, 0, sizeof j); if (!strcmp(t, "/scan")) { strcpy(j.act, "scan"); push(j); text(s, 200, "ok"); goto out; } if (!known) { text(s, 404, "no"); goto out; } strcpy(j.tid, tid); if (!strcmp(t, "/sample")) { strcpy(j.act, "sample"); push(j); text(s, 200, "ok"); goto out; }
    if (!strcmp(t, "/upload") || !strcmp(t, "/import")) {
      int im = t[1] == 'i'; qarg(q, "name", nm, sizeof nm); char *c = strrchr(nm, '/'); if (c) memmove(nm, c + 1, strlen(c)); if (im) strcpy(nm, "list.json"); if (!nm[0] || nm[0] == '.' || want <= 0 || (im && want > 1e6)) { text(s, 400, "Nothing to upload"); goto out; } if (want / 1e9 + 1 > freegb(HOME)) { text(s, 507, "Not enough free space on the PS5"); goto out; }
      static unsigned seq; char dir[P]; snprintf(dir, sizeof dir, HOME "/tmp/%lx-%u", (long)time(0), __sync_add_and_fetch(&seq, 1)); mkdirs(dir); snprintf(j.a, sizeof j.a, "%s/%s", dir, nm); snprintf(j.name, sizeof j.name, "%s", nm); int f = open(j.a, O_WRONLY | O_CREAT | O_TRUNC, 0666); double got = 0; int bad = f < 0; if (have > want) have = want; if (!bad && have && write(f, h, have) != (ssize_t)have) bad = 1; got = have;
      while (!bad && got < want) { size_t k = want - got > 262144 ? 262144 : (size_t)(want - got); ssize_t r = recv(s, b, k, 0); if (r <= 0 || write(f, b, r) != r) { bad = 1; break; } got += r; } if (f >= 0) close(f); if (bad) { rmtree(dir); text(s, 500, "Upload failed"); goto out; } strcpy(j.act, im ? "import" : "file"); strcpy(j.mid, "t"); push(j); text(s, 200, "ok"); goto out; }
    if (!strcmp(t, "/drop")) { qarg(q, "p", v, sizeof v); int ok = !strstr(v, "..") && isfile(v); if (ok) { ok = 0; for (int i = 0; DROP[i]; i++) if (!strncmp(v, DROP[i], strlen(DROP[i])) && v[strlen(DROP[i])] == '/') ok = 1; } if (!ok) { text(s, 404, "no"); goto out; } strcpy(j.act, "file"); snprintf(j.a, sizeof j.a, "%s", v); snprintf(j.name, sizeof j.name, "%.199s", base(v)); }
    else if (!strcmp(t, "/get")) { char id[24], sz[24]; qarg(q, "id", id, sizeof id); qarg(q, "size", sz, sizeof sz); qarg(q, "name", nm, sizeof nm); if (!*id || strspn(id, "0123456789") != strlen(id)) { text(s, 400, "no"); goto out; } strcpy(j.act, "url"); { char pg[24]; qarg(q, "page", pg, sizeof pg); snprintf(j.a, sizeof j.a, digits(pg) ? "https://gamebanana.com/dl/%s#%s" : "https://gamebanana.com/dl/%s", id, pg); } snprintf(j.name, sizeof j.name, "%.199s", nm); j.size = atof(sz); }
    else if (!strcmp(t, "/link")) { qarg(q, "u", v, sizeof v); if (strncmp(v, "https://", 8)) { text(s, 400, "The link must start with https://"); goto out; } strcpy(j.act, "url"); snprintf(j.a, sizeof j.a, "%s", v); char c[1100]; snprintf(c, sizeof c, "%s", v); c[strcspn(c, "?#")] = 0; snprintf(j.name, sizeof j.name, "%.199s", base(c)); }
    else if (!strcmp(t, "/mod")) { qarg(q, "mid", j.mid, sizeof j.mid); qarg(q, "act", j.a, 12); qarg(q, "v", j.name, sizeof j.name); if (!okmid(j.mid)) { text(s, 400, "no"); goto out; } strcpy(j.act, "mod"); }
    else if (!strcmp(t, "/key")) {               /* the player picks another button for a mod's key */
      char mo[160], ke[80], co[48]; qarg(q, "mod", mo, sizeof mo); qarg(q, "key", ke, sizeof ke); qarg(q, "to", co, sizeof co); static const char *B = "Up|Down|Left|Right|Cross|Circle|Square|Triangle|L1|R1|L2|R2|L3|R3|Options"; char cc[48], *sv; snprintf(cc, sizeof cc, "%s", co); int real = 0, good = 1, aut = !strcmp(co, "auto"), off = !strcmp(co, "off"); if (!aut && !off) for (char *w = strtok_r(cc, "+", &sv); w; w = strtok_r(0, "+", &sv)) { if (!strcmp(w, "Touch")) continue; if (in(w, B) && !strchr(w, '|')) real++; else good = 0; }
      if (!*mo || strpbrk(mo, "|\r\n") || !*ke || strspn(ke, "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_+") != strlen(ke)) good = 0; if (aut || off) real = 1;
      char f[P], id[260]; snprintf(f, sizeof f, UEDIR "/%s", tid); mkdirs(f); chmod(f, 0777); snprintf(f, sizeof f, UEDIR "/%s/files", tid); mkdirs(f); chmod(f, 0777); snprintf(f, sizeof f, UEDIR "/%s/files/keys.txt", tid); snprintf(id, sizeof id, "%s|%s|", mo, ke); char *x = slurp(f, 1 << 18, 0), *e; sb b = { 0 }; int hit = aut; for (char *s2 = x; s2 && *s2; s2 = e) { e = strchr(s2, '\n'); e = e ? e + 1 : s2 + strlen(s2); if (!strncmp(s2, id, strlen(id))) { if (!hit) sbf(&b, "%s%s\n", id, co); hit = 1; } else { sbn(&b, s2, e - s2); if (e[-1] != '\n') sbs(&b, "\n"); } } if (!hit) sbf(&b, "%s%s\n", id, co);
      int ok = real && good && (b.n ? !spit(f, b.s, b.n) : (unlink(f), 1)); if (ok && b.n) chmod(f, 0666); free(x); free(b.s); text(s, ok ? 200 : 400, ok ? "ok" : "That button can't be used"); goto out; }
    else if (!strcmp(t, "/display")) { char k2[16], v2[16]; qarg(q, "k", k2, sizeof k2); qarg(q, "v", v2, sizeof v2); int i = dk(k2); if (!g.ps5 || (*k2 && i < 0) || (*v2 && (i < 0 || !dk_ok(i, v2) || strchr(v2, '|')))) { text(s, 400, "That can't be set"); goto out; } strcpy(j.act, "display"); snprintf(j.a, sizeof j.a, "%s", k2); snprintf(j.name, sizeof j.name, "%s", v2); }
    else if (!strcmp(t, "/tech")) { char k2[12], v2[4]; qarg(q, "k", k2, sizeof k2); qarg(q, "v", v2, sizeof v2); if (strlen(k2) != 8 || strspn(k2, "0123456789abcdef") != 8) { text(s, 400, "no"); goto out; } strcpy(j.act, "tech"); strcpy(j.a, k2); strcpy(j.name, *v2 == '1' ? "1" : "0"); }
    else if (!strcmp(t, "/loader")) { char v2[4]; qarg(q, "v", v2, sizeof v2); jobt o; memset(&o, 0, sizeof o); strcpy(o.act, "loader"); snprintf(o.tid, sizeof o.tid, "%s", tid); strcpy(o.a, *v2 == '1' ? "1" : "0"); push(o); text(s, 200, "ok"); }
    else if (!strcmp(t, "/auto")) { char v2[4], p2[P]; qarg(q, "v", v2, sizeof v2); snprintf(p2, sizeof p2, HOME "/index/%s.restart-off", tid); int bad = *v2 != '1' ? spit(p2, "1", 1) : (unlink(p2), isfile(p2)); text(s, bad ? 500 : 200, "ok"); goto out; }
    else if (!strcmp(t, "/unlock")) { char p2[P]; snprintf(p2, sizeof p2, UEDIR "/%s", tid); mkdirs(p2); chmod(p2, 0777); snprintf(p2, sizeof p2, UEDIR "/%s/unlocked", tid); spit(p2, "1", 1); snprintf(p2, sizeof p2, UEDIR "/%s/locked", tid); unlink(p2); text(s, 200, "ok"); goto out; }
    else if (!strcmp(t, "/pcmap")) { char v2[4]; qarg(q, "v", v2, sizeof v2); strcpy(j.act, "pcmap"); strcpy(j.a, *v2 == '0' ? "0" : "1"); }
    else if (!strcmp(t, "/lo")) { char v2[4]; qarg(q, "v", v2, sizeof v2); jobt o; memset(&o, 0, sizeof o); strcpy(o.act, "lo"); snprintf(o.tid, sizeof o.tid, "%s", tid); strcpy(o.a, *v2 == '1' ? "1" : "0"); push(o); text(s, 200, "ok"); }
    else if (!strcmp(t, "/play")) {
      char run[16], fo[4], m2[300]; qarg(q, "force", fo, sizeof fo); big_app(run); game o; if ((!strncmp(run, "PPSA", 4) || !strncmp(run, "CUSA", 4)) && strcmp(run, tid) && !*fo) { snprintf(m2, sizeof m2, "open:%.250s", getgame(run, &o) ? o.name : "Another game"); text(s, 409, m2); goto out; }
      text(s, 200, "ok"); play_t *a = malloc(sizeof *a); if (a) { snprintf(a->tid, sizeof a->tid, "%s", tid); snprintf(a->name, sizeof a->name, "%s", g.name); pthread_t th; if (pthread_create(&th, 0, play_go, a)) free(a); else pthread_detach(th); } goto out; }
    else if (in(t + 1, "readit|report|learn|stock|wipe|clean|roll|good|bad|resume")) snprintf(j.act, sizeof j.act, "%s", t + 1); else { text(s, 404, "no"); goto out; }
    push(j); text(s, 200, "ok"); }
out: free(b); shutdown(s, SHUT_WR); { char x[512]; struct timeval z = { 1, 0 }; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &z, sizeof z); for (int i = 0; i < 64 && recv(s, x, sizeof x, 0) > 0; i++); } close(s); return 0;
}
static int listen_on(void) { struct sockaddr_in a; int one = 1; memset(&a, 0, sizeof a); lfd = socket(AF_INET, SOCK_STREAM, 0); setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one); a.sin_family = AF_INET; a.sin_port = htons(PORT); a.sin_addr.s_addr = htonl(INADDR_ANY); if (bind(lfd, (void *)&a, sizeof a) || listen(lfd, 32)) { close(lfd); return lfd = -1; } return 0; }
static void find_ip(void) { struct ifaddrs *l = 0, *i; strcpy(ip, "your-PS5-IP"); if (getifaddrs(&l)) return; for (i = l; i; i = i->ifa_next) if (i->ifa_addr && i->ifa_addr->sa_family == AF_INET && !(i->ifa_flags & IFF_LOOPBACK) && ((struct sockaddr_in *)i->ifa_addr)->sin_addr.s_addr) { inet_ntop(AF_INET, &((struct sockaddr_in *)i->ifa_addr)->sin_addr, ip, sizeof ip); break; } freeifaddrs(l); }
#include "start.h"
#include "pcmod.h"
#define APPDIR ROOTFS "/user/app/" TILE
static void *lookout(void *u) {                    /* restarts, and MADHOUSE itself being deleted */
  (void)u; int miss = 0, elf = 0, lost = 0, t = 0, had = isdir(APPDIR), calm = 0; long long seen = -1, sum = 0;
#ifdef MOCK
  const int step = 200000, wait = 5;
#else
  const int step = 5000000, wait = 36;             /* three minutes: long enough to swap in a new version */
#endif
  while (running) { usleep(step); boot_stamp(); t++; const char *why = 0;
    if (isdir(APPDIR)) { had = 1; miss = 0; } else if (had && ++miss == 3) { had = miss = 0; unlink(HOME "/tile3"); unlink(TILEV); why = "MADHOUSE's icon was deleted"; }
    int here = 0; for (int i = 0; i < 4; i++) here |= isfile(ELFS[i]); if (here) { elf = 1; lost = 0; } else if (elf && ++lost == wait) { elf = lost = 0; why = "madhouse.elf was deleted"; }
    { static const char *W[] = { HB, ROOTFS "/user/app", ROOTFS "/data/etaHEN/games", ROOTFS "/mnt/ext0/user/app", ROOTFS "/mnt/ext1/user/app" }; struct stat ws; sum = 0; for (int i = 0; i < 5; i++) if (!stat(W[i], &ws)) sum = sum * 31 + (long long)ws.st_mtime + (long long)ws.st_nlink;   /* a game came or went: look again once it's quiet */
      if (seen == -1) seen = sum; else if (sum != seen) { seen = sum; calm = 3; } else if (calm && !--calm) { jobt o; memset(&o, 0, sizeof o); strcpy(o.act, "scan"); strcpy(o.a, "q"); push(o); } }
    if (why && mark_off("gone", 1)) { note("%s, so all mods are being turned off.", why); t = 12; }
    waiting_look(); map_idle(0); if (t % 12 == 0) mod_gen++;
    if (missing_soon && t % 12 == 0) { jobt o; memset(&o, 0, sizeof o); strcpy(o.act, "scan"); strcpy(o.a, "q"); push(o); }
    if (t > 0) { pthread_mutex_lock(&GL); int k = busy || jq; pthread_mutex_unlock(&GL); jobt o; memset(&o, 0, sizeof o); static int did; if (!k && renew_due(o.tid)) { did = 1; strcpy(o.act, "renew"); push(o); } else if (!k && did) { did = 0; NOTE("upd", "Your mods are updated for MADHOUSE " MH_VERSION); } }
    if (t % 12 == 0 && due(0)) { pthread_mutex_lock(&GL); int k = busy || jq; pthread_mutex_unlock(&GL); if (!k) { jobt o; memset(&o, 0, sizeof o); strcpy(o.act, "off"); push(o); } } }
  return 0;
}
/* Which games need the other file loader can't be told from their files, as their program is locked. It shows while they run: the
 * PS5's fast loader is in the program, and the game stops soon after its start with mods on. Twice in a row, and it gets the
 * stand-in; if that doesn't help twice either, it goes again and isn't tried a second time. */
static void sess_begin(const char *tid) { game g; if (!getgame(tid, &g)) return; sess_open(tid, g.name, g.ver); mod *ms; int n = mods_of(tid, &ms); for (int i = 0; i < n; i++) if (ms[i].on) { char q[200]; nice_name(ms[i].name, q, sizeof q); sess("mod", "%s%s", q, ms[i].nno ? " (some parts of it can't be used here)" : ""); } free(ms); char p[P]; snprintf(p, sizeof p, UEDIR "/%s/locked", tid); if (isfile(p)) sess("bad", "Scripts and picture settings are locked off for this game, because the console went down with them. Unlock them on the game's Picture page."); }
static void sess_end(const char *tid) { char p[P]; snprintf(p, sizeof p, UEDIR "/%s/start.txt", tid); struct stat s; long long t0; char *n = 0; pthread_mutex_lock(&LGL); t0 = *sess_f ? atoll(base(sess_f)) : 0; pthread_mutex_unlock(&LGL); if (!stat(p, &s) && s.st_mtime >= t0) n = slurp(p, 400, 0); if (n && *n) { char rf[P]; pthread_mutex_lock(&LGL); strcpy(rf, sess_f); pthread_mutex_unlock(&LGL); char *r = *rf ? slurp(rf, 1 << 20, 0) : 0; if (!r || !strstr(r, n)) sess("bad", "%s", n); free(r); } free(n); sess_close(); }
/* notes that a game with mods just opened, until it closed or ran for five minutes */
static void ingame(const char *tid, int in) { char p[P]; if (!in) { unlink(TF("in-game")); return; } mod *ms; int n = mods_of(tid, &ms), on = 0; for (int i = 0; i < n; i++) on += ms[i].on; free(ms); if (on) hard(TF("in-game"), "1", 0); }
static void *apr_watch(void *u) {
  (void)u; static int ps[2048]; int pid = 0, uses = 0, n, looked = 0, said = 0; char saidw[300] = ""; char tid[16] = ""; double t0 = 0; static struct { char id[16]; int k; } sh[16]; static int at;
  for (;;) { sleep(2);
    if (pid) { if (alive(pid)) { if (!uses) uses = proc_has(pid, "libSceAmpr.sprx"); double up = s_now() - t0; if (up > 300) ingame(tid, 0); if (looked == 2 && up > 90) { looked = 3; scr_late = 1; live_look(pid, tid); scr_late = 0; } if (said < 3 && up > (said == 0 ? 25 : said == 1 ? 75 : 240)) { said++; pop_state(tid, saidw, sizeof saidw); } if (!looked) { looked = 1; live_look2(0, tid, 1); } else if (looked < 2 && proc_ready(pid)) { looked = 2; live_look2(pid, tid, 1); jobt o; memset(&o, 0, sizeof o); strcpy(o.act, "seen"); strcpy(o.tid, tid); push(o); } continue; }      /* first what the files give, as a game can stop early */
      ingame(tid, 0); double ran = s_now() - t0; codx_ran(tid, ran); { static char qt[16]; static int qn; if (ran > 60 || !wants(tid)) qn = 0; else { if (strcmp(qt, tid)) { strcpy(qt, tid); qn = 0; } if (++qn == 2 && join_wait(tid) < 2500) { qn = 0; join_set(tid, 2500); sess("bad", "The game closed within a minute, twice in a row. MADHOUSE joins it later from now on, in case that was too early."); } } } if (ran < 60) { game qg; mod *ms; int n2 = mods_of(tid, &ms), c = 0; char one[160] = ""; for (int q = 0; q < n2; q++) if (ms[q].on) { if (!c++) nice_name(ms[q].name, one, sizeof one); } free(ms); if (c && getgame(tid, &qg)) { char w[90]; if (c > 1) snprintf(w, sizeof w, "%d mods", c); else snprintf(w, sizeof w, "%.80s", one); sess("bad", "%s closed after %d seconds with %s on. %s", qg.name, (int)ran, w, c == 1 ? "If it crashed, this mod doesn't fit this version of the game: mods that replace screens or characters often need a new version after each game update." : "If it crashed, switch half of them off and try again. The one that crashes it often was made for an older version of the game."); NOTE("run", "%.40s closed after %d seconds. See Logs if it crashed", qg.name, (int)ran); } }
      sess_end(tid); int i = 0; while (i < 16 && strcmp(sh[i].id, tid)) i++; if (i == 16) { i = at++ & 15; strcpy(sh[i].id, tid); sh[i].k = 0; }
      if (!uses || ran > 90) sh[i].k = 0; else if (++sh[i].k >= 2) { char fl[P]; snprintf(fl, sizeof fl, HOME "/active/%s", tid); int f = apr_flag(tid); sh[i].k = 0; if ((isfile(fl) || isdir(fl)) && (f == 0 || f == 1)) { jobt o; memset(&o, 0, sizeof o); strcpy(o.act, "aprfix"); strcpy(o.tid, tid); strcpy(o.a, f ? "-1" : "1"); push(o); } }
      pid = 0; continue; }
    n = proc_all(ps, 2048); for (int i = n - 1; i >= 0 && !pid; i--) { char t[16] = "", fl[P]; if (!proc_tid(ps[i], t) || strlen(t) != 9) continue; game ag; (void)fl; if (!getgame(t, &ag)) { if (is_app(t)) continue; static char asked[16]; if ((!strncmp(t, "PPSA", 4) || !strncmp(t, "CUSA", 4)) && strcmp(asked, t)) { strcpy(asked, t); jobt o; memset(&o, 0, sizeof o); strcpy(o.act, "scan"); strcpy(o.a, "q"); push(o); } continue; } pid = ps[i]; strcpy(tid, t); uses = looked = said = 0; saidw[0] = 0; t0 = s_now(); sess_begin(tid); pop_open(tid); ingame(tid, 1); } }
  return 0;
}
/* nexHEN and other launchers know a program by its process name: without one they show MADHOUSE as stopped after it has restarted itself */
#ifndef MOCK
#include <sys/syscall.h>
#endif
#if !defined MOCK && !defined MH_PS4
#include "hold.h"
#endif
/* What MADHOUSE was doing, on the disk before it does it. If the whole console goes down, the next start can tell where that was */
#define TRAIL HOME "/trail.txt"
static void trail(const char *w) { char b[120]; time_t t = time(0); struct tm m; localtime_r(&t, &m); size_t n = strftime(b, sizeof b, "%m-%d %H:%M:%S ", &m); snprintf(b + n, sizeof b - n, MH_VERSION " %s\n", w); hard(TRAIL, b, 1); }
static void trail_open(int down) {
  size_t n = 0; char *t = slurp(TRAIL, 1 << 16, &n); char last[100] = ""; if (t) { char *e = t + n; while (e > t && (e[-1] == '\n' || !e[-1])) *--e = 0; char *q = strrchr(t, '\n'); q = q ? q + 1 : t; if (strlen(q) > 15) snprintf(last, sizeof last, "%s", q + 15); }
  if (down && *last && !strstr(last, " ready") && !strstr(last, " closed")) { char p[P]; snprintf(p, sizeof p, HOME "/trail-crash.txt"); rename(TRAIL, p); char lt[200]; snprintf(lt, sizeof lt, "The console went down while MADHOUSE was at this step: %s", last); log_add("bad", lt); } else if (n > 6000) unlink(TRAIL); free(t); trail("start"); }
/* other copies of MADHOUSE that are still running. hold: make it safe for them to close (hold.h) */
static int others(int hold) {
#if !defined MOCK
  int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0 }, k = 0; (void)hold; size_t z = 0; if (sysctl(mib, 4, 0, &z, 0, 0)) return 0; z += 1 << 16; uint8_t *b = malloc(z); if (!b) return 0; if (sysctl(mib, 4, b, &z, 0, 0)) { free(b); return 0; }
  for (uint8_t *q = b; q + 480 <= b + z;) { int s; memcpy(&s, q, 4); if (s < 480 || q + s > b + z) break; pid_t p; memcpy(&p, q + 72, 4); if (p != getpid() && !strncmp((char *)q + 447, ELFN, 15)) { k++;
#ifndef MH_PS4
      if (hold) { pthread_mutex_lock(&KL); int h = hold_other(p); pthread_mutex_unlock(&KL); printf("madhouse: the copy before this one: %d\n", h); }
#endif
    } q += s; } free(b); return k;
#else
  (void)hold; return 0;
#endif
}
int main(void) {
  signal(SIGPIPE, SIG_IGN);
#if !defined MOCK && defined SYS_thr_set_name
  syscall(SYS_thr_set_name, -1, ELFN);
#endif
#if !defined MOCK && !defined MH_PS4
  int held = hold_self();                          /* before there are other threads */
#endif
  console_init(); done_log = log_add;
#if !defined MOCK && !defined MH_PS4
  printf("madhouse: memory channel %d\n", held);
#endif
  int took = 0; if (listen_on()) { took = 1; others(1); free(local_post(PORT, "/quit", "")); for (int i = 0; i < 60 && listen_on(); i++) sleep(1); } if (lfd < 0) { note("MADHOUSE couldn't start: port %d is busy", PORT); return 1; }
  if (took) for (int i = 0; i < 30 && others(0); i++) sleep(1);      /* the copy before this one finishes first: two at once must not work on the console */
  rmtree(HOME "/tmp"); static const char *D[] = { HOME "/tmp", HOME "/inbox", HOME "/index", HOME "/mods", HOME "/active", HOME "/covers", 0 }; for (int i = 0; D[i]; i++) mkdirs(D[i]); find_ip();
  { char *b = slurp(BOOTF, 40, 0); long long was = b ? atoll(b) : 0, now = boot_time(); free(b); if (was && now && llabs(was - now) > 600) mark_off("restart", 0); if ((isfile(HOME "/tile3") || isfile(TILEV)) && !isdir(APPDIR)) mark_off("gone", 1); mkdirs(HOME); trail_open(was && now && llabs(was - now) > 600); boot_stamp(); }
  pthread_attr_t at; pthread_t th; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 4 << 20); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED); pthread_create(&th, &at, worker, 0); jobt j; memset(&j, 0, sizeof j); strcpy(j.act, "scan"); push(j);
  orphans(); lock_check(); { DIR *d = opendir(HOME "/mods"); struct dirent *e; while (d && (e = readdir(d))) { const char *tid = e->d_name; char p[P]; if (!okid(tid) || !is_auto(tid) || went_down(tid)) continue; char *w = slurp(TF("resume"), 1 << 16, 0); if (w && !strncmp(w, "restart\n", 8)) { jobt o; memset(&o, 0, sizeof o); strcpy(o.act, "resume"); snprintf(o.tid, sizeof o.tid, "%s", tid); push(o); } free(w); } if (d) closedir(d); }
#ifndef MH_PS4
  trail("writing its parts"); nx_write(); if (any_wants()) part_save(); trail("adding the icon"); tile(); 
#ifndef MH_PS4
  trail("starting the connection"); ts_gone(); far_go();
#ifndef MH_PS4
  pthread_create(&th, &at, pd_loop, 0);
#endif
#endif

#endif
  trail("watching for games"); pthread_create(&th, &at, lookout, 0); pthread_create(&th, &at, who_loop, 0); pthread_create(&th, &at, starter, 0); pthread_create(&th, &at, apr_watch, 0); pthread_create(&th, &at, up_watch, 0); pthread_create(&th, &at, follow_watch, 0); 
#ifdef MH_PS4
  note("MADHOUSE is open.\nOn your phone or in the PS4's browser: http://%s:%d", ip, PORT);
#else
  note("MADHOUSE is open. On your phone: http://%s:%d", ip, PORT);
#endif
  pthread_attr_setstacksize(&at, 1 << 20);
  while (running) { int s = accept(lfd, 0, 0); if (s < 0) { if (!running) break; if (errno == EINTR || errno == ECONNABORTED) continue; close(lfd); while (running && listen_on()) sleep(1); find_ip(); continue; } if (pthread_create(&th, &at, client, (void *)(intptr_t)s)) close(s); }
  for (int i = 0; i < 100; i++) { pthread_mutex_lock(&GL); int k = busy; pthread_mutex_unlock(&GL); if (!k) break; usleep(100000); }
#ifndef MOCK
  for (int i = 0; i < 50 && pthread_mutex_trylock(&KL); i++) usleep(100000);      /* never go in the middle of something that touches the system */
#endif
  trail("closed"); _exit(0);
}

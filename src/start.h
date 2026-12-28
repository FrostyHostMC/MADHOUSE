/* Starts the in-game part. nexHEN's own autoload treats every file as a signed module on many versions
 * ("self_load_shared_object ... error 46"), so MADHOUSE watches for the game and asks nexHEN, over its local
 * command port, to start the ELF the way its toolbox does by hand. That works the same on every version. */
#pragma once
#define UEF HOME "/madhouse-ue.elf"
#define NX_PORT 9030
#define NX_SET_PLUGIN 5
/* 1: started. 0: nexHEN said no (why). -1: nexHEN isn't there. */
static int nx_start(int pid, char *why, size_t wn) {
  struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(NX_PORT); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); *why = 0;
  int s = socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return -1; struct timeval tv = { 25, 0 }; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
  if (connect(s, (void *)&a, sizeof a)) { close(s); return -1; }
  static const char path[] = "/data/madhouse/madhouse-ue.elf"; uint8_t m[128]; size_t n = 0; uint32_t v;
#define U32(x) do { v = htonl((uint32_t)(x)); memcpy(m + n, &v, 4); n += 4; } while (0)
  U32(NX_SET_PLUGIN); m[n++] = 0; U32(pid); m[n++] = 3; U32(sizeof path - 1); memcpy(m + n, path, sizeof path - 1); n += sizeof path - 1; m[n++] = 2; m[n++] = 1;
  for (size_t at = 0; at < n;) { ssize_t k = send(s, m + at, n - at, 0); if (k <= 0) { if (k < 0 && errno == EINTR) continue; close(s); return -1; } at += k; }
  shutdown(s, SHUT_WR); char r[512]; size_t got = 0; while (got < sizeof r - 1) { ssize_t k = recv(s, r + got, sizeof r - 1 - got, 0); if (k < 0 && errno == EINTR) continue; if (k <= 0) break; got += k; } close(s); r[got] = 0;
  if (got < 4) { snprintf(why, wn, "nexHEN didn't answer"); return 0; } memcpy(&v, r, 4); if (!v) return 1; snprintf(why, wn, "%.150s", got > 4 ? r + 4 : "nexHEN refused"); return 0;
}
#ifdef MOCK
static int proc_tid(int pid, char *tid) { char *t = slurp(ROOTFS "/procs", 4096, 0), *sv; int r = 0; for (char *l = t ? strtok_r(t, "\n", &sv) : 0; l; l = strtok_r(0, "\n", &sv)) { int p; char d[16]; if (sscanf(l, "%d %15s", &p, d) == 2 && p == pid) { strcpy(tid, d); r = 1; } } free(t); return r; }
static int proc_all(int *o, int max) { char *t = slurp(ROOTFS "/procs", 4096, 0), *sv; int n = 0; for (char *l = t ? strtok_r(t, "\n", &sv) : 0; l && n < max; l = strtok_r(0, "\n", &sv)) if (atoi(l) > 0) o[n++] = atoi(l); free(t); return n; }
static int proc_ready(int pid) { (void)pid; return 1; }
static long long proc_start(int pid) { char *t = slurp(ROOTFS "/procs", 4096, 0), *sv; long long r = 0; for (char *l = t ? strtok_r(t, "\n", &sv) : 0; l; l = strtok_r(0, "\n", &sv)) { int p; char d[16]; long long v; if (sscanf(l, "%d %15s %lld", &p, d, &v) == 3 && p == pid) r = v; } free(t); return r; }
#else
#include <ps5/kernel.h>
#include <sys/user.h>
int sceKernelGetAppInfo(pid_t, void *);
static int proc_tid(int pid, char *tid) { char b[256] = { 0 }; if (sceKernelGetAppInfo(pid, b)) return 0; snprintf(tid, 16, "%.9s", b + 16); return okid(tid); }
static int proc_all(int *o, int max) {
  int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0 }, n = 0; size_t z = 0; if (sysctl(mib, 4, 0, &z, 0, 0)) return 0; z += 1 << 16; uint8_t *b = malloc(z); if (!b) return 0; if (sysctl(mib, 4, b, &z, 0, 0)) { free(b); return 0; }
  for (uint8_t *q = b; q + 76 <= b + z && n < max;) { int k = *(int *)q; if (k < 76 || q + k > b + z) break; o[n++] = *(int *)(q + 72); q += k; } free(b); return n;
}
static long long proc_start(int pid) { int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, pid }; union { struct kinfo_proc k; char pad[4096]; } u; size_t z = sizeof u; memset(&u, 0, sizeof u); return sysctl(mib, 4, &u, &z, 0, 0) || u.k.ki_pid != pid ? 0 : (long long)u.k.ki_start.tv_sec; }
/* its picture library is in, so its own start-up links are too */
static int proc_ready(int pid) { uint32_t h; pthread_mutex_lock(&KL); int r = !kernel_dynlib_handle(pid, "libSceVideoOut.sprx", &h) && !kernel_dynlib_handle(pid, "libkernel.sprx", &h) && kernel_dynlib_mapbase_addr(pid, 0) != 0; pthread_mutex_unlock(&KL); return r; }
#endif
static int alive(int pid) { return
#ifdef MOCK
  proc_tid(pid, (char[16]){ 0 });
#else
  !kill(pid, 0) || errno == EPERM;
#endif
}
/* the in-game part signs in with its process number and this console start */
static int signed_in(int pid) { char *t = slurp(UEDIR "/started", 80, 0); int p = 0; long long b = 0, now = boot_time(); int ok = t && sscanf(t, "%d %lld", &p, &b) == 2 && p == pid && (!now || !b || llabs(b - now) < 600); free(t); return ok; }
static int part_running(void) { char *t = slurp(UEDIR "/started", 80, 0); int p = t ? atoi(t) : 0; free(t); return p > 0 && signed_in(p) && alive(p); }
static void start_note(const char *tid, const char *m) { char p[P]; snprintf(p, sizeof p, UEDIR "/%s/start.txt", tid); if (m && *m) spit(p, m, strlen(m)); else unlink(p); }
/* ---- safety lock: if the console went down while our part was in a game, it stays out until the player says so ---- */
#define TRYF UEDIR "/trying"
static void hard(const char *p, const char *t, int app) { int f = open(p, O_WRONLY | O_CREAT | (app ? O_APPEND : O_TRUNC), 0666); if (f < 0) return; if (write(f, t, strlen(t)) < 0) {} fsync(f); close(f); }   /* on the disk before we go on */
static void step(const char *fmt, ...) { char b[400]; va_list a; time_t t = time(0); struct tm m; localtime_r(&t, &m); size_t n = strftime(b, sizeof b, "%H:%M:%S ", &m); va_start(a, fmt); vsnprintf(b + n, sizeof b - n - 1, fmt, a); va_end(a); strcat(b, "\n"); hard(UEDIR "/start.log", b, 1); }
/* off for everyone until the player unlocks it for that game: this part has turned a console off in testing */
static int locked(const char *tid) { char p[P]; snprintf(p, sizeof p, UEDIR "/%s/locked", tid); if (isfile(p)) return 1; snprintf(p, sizeof p, UEDIR "/%s/unlocked", tid); return !isfile(p); }
static void tail_of(sb *b, const char *head, const char *f, int lines, const char *only) {
  size_t n = 0; char *t = slurp(f, 32 << 20, &n); if (!t) { sbf(b, "== %s: no file\n", head); return; } sbf(b, "== %s\n", head); char **l = calloc(lines, sizeof *l), *sv; int k = 0;
  for (char *q = l ? strtok_r(t, "\r\n", &sv) : 0; q; q = strtok_r(0, "\r\n", &sv)) if (!only || strcasestr(q, only)) l[k++ % lines] = q;
  for (int i = k > lines ? k - lines : 0; i < k; i++) { char o[240]; size_t z = 0; for (char *q = l[i % lines]; *q && z < sizeof o - 8; ) { int a[4], e = 0; if (isdigit((uint8_t)*q) && (q == l[i % lines] || !isalnum((uint8_t)q[-1])) && sscanf(q, "%3d.%3d.%3d.%3d%n", a, a + 1, a + 2, a + 3, &e) == 4 && e) { memcpy(o + z, "x.x.x.x", 7); z += 7; q += e; } else o[z++] = *q++; } o[z] = 0; sbs(b, o); sbs(b, "\n"); }
  free(l); free(t);
}
static void report(const char *tid, sb *o) {
  char p[P]; sb b = { 0 }; char *t = slurp(UEDIR "/started", 80, 0); sbf(&b, "signed in: %s", t ? t : "never\n"); free(t);
  tail_of(&b, "MADHOUSE", UEDIR "/start.log", 12, 0); snprintf(p, sizeof p, UEDIR "/%s/log.txt", tid); tail_of(&b, "in the game", p, 25, 0); snprintf(p, sizeof p, UEDIR "/%s/files/stats.txt", tid); tail_of(&b, "frames", p, 4, 0);
  tail_of(&b, "nexHEN before", NXH "/logs/previous/daemon.txt", 40, 0); tail_of(&b, "nexHEN about MADHOUSE", NXH "/logs/previous/daemon.txt", 12, "madhouse"); tail_of(&b, "nexHEN now", NXH "/logs/daemon.txt", 12, "madhouse");
  *o = b;
}
static void lock_game(const char *tid, const char *why) {
  char p[P]; sb b; snprintf(p, sizeof p, UEDIR "/%s", tid); mkdirs(p); report(tid, &b);
  snprintf(p, sizeof p, UEDIR "/%s/report.txt", tid); if (b.n) spit(p, b.s, b.n); free(b.s); snprintf(p, sizeof p, UEDIR "/%s/unlocked", tid); unlink(p); snprintf(p, sizeof p, UEDIR "/%s/locked", tid); hard(p, why, 0);
}
static int try_pid;
static void lock_check(void) {                    /* at start: did the last try end with the console going down? */
  char *t = slurp(TRYF, 120, 0); int p = 0; long long b = 0, now = boot_time(); char tid[16] = "";
  if (t && sscanf(t, "%d %lld %15s", &p, &b, tid) == 3 && okid(tid)) { if (now && b && llabs(now - b) > 60) { lock_game(tid, "The PS5 turned off while MADHOUSE was running inside this game"); unlink(TRYF); } else try_pid = p; } free(t);
  if (!isfile(UEDIR "/guard")) {                  /* the version before the lock could take the console down */
    if (isfile(UEDIR "/started") || isfile(HOME "/madhouse-ue.elf")) { DIR *d = opendir(UEDIR); struct dirent *e; while (d && (e = readdir(d))) { char f[P]; snprintf(f, sizeof f, UEDIR "/%s/profile.txt", e->d_name); if (okid(e->d_name) && isfile(f)) lock_game(e->d_name, "The last version of MADHOUSE could turn the PS5 off"); } if (d) closedir(d); }
    mkdirs(UEDIR); chmod(UEDIR, 0777); hard(UEDIR "/guard", "1", 0); }
}
static int game_running(const char *tid) { static int ps[2048]; static pthread_mutex_t ml = PTHREAD_MUTEX_INITIALIZER; pthread_mutex_lock(&ml); int n = proc_all(ps, 2048), r = 0; for (int i = 0; i < n && !r; i++) { char t[16] = ""; r = proc_tid(ps[i], t) && !strcmp(t, tid); } pthread_mutex_unlock(&ml); return r; }
static int wants(const char *tid) { if (locked(tid)) return 0; char p[P]; snprintf(p, sizeof p, UEDIR "/%s/on", tid); return isfile(p); }
static int any_wants(void) { DIR *d = opendir(UEDIR); struct dirent *e; int r = 0; while (d && !r && (e = readdir(d))) r = okid(e->d_name) && wants(e->d_name); if (d) closedir(d); return r; }
static void start_in(int pid, const char *tid) {
  char why[200] = "", m[400]; int r = 0; 
#ifndef MOCK
  usleep(2500000);                               /* let the program finish loading before anything looks at it */
#endif
  for (int i = 0; i < 20 && alive(pid) && !proc_ready(pid); i++) sleep(1);
  if (signed_in(pid) || !alive(pid) || !proc_ready(pid)) return;
  { char m2[80]; snprintf(m2, sizeof m2, "%d %lld %s\n", pid, boot_time(), tid); hard(TRYF, m2, 0); try_pid = pid; hard(UEDIR "/started", "", 0); chmod(UEDIR "/started", 0666); unlink(UEDIR "/start.log"); step("%s is running as %d, asking nexHEN", tid, pid); }
  for (int i = 0; i < 6 && alive(pid); i++) { r = nx_start(pid, why, sizeof why); step("nexHEN answered: %s", r > 0 ? "started" : r ? "no connection" : why); if (r > 0) break; sleep(2); }
  if (!alive(pid)) return; if (r > 0) for (int i = 0; i < 100; i++) { if (signed_in(pid)) { step("it signed in"); start_note(tid, 0); return; } if (!alive(pid)) { start_note(tid, "The game closed while its mods were starting."); note("The game closed while MADHOUSE was starting its mods."); return; } usleep(100000); }
  if (r < 0) snprintf(m, sizeof m, "nexHEN isn't running, so script mods and picture settings didn't start. Load nexHEN, then start the game again."); else if (!r) snprintf(m, sizeof m, "nexHEN couldn't start script mods and picture settings in this game: %s.", why); else snprintf(m, sizeof m, "nexHEN put MADHOUSE in the game, but it never answered.");
  start_note(tid, m); note("%s", m);
}
static void *starter(void *u) {
  (void)u; static int seen[2048], now[2048]; int ns = 0; static struct { int pid, n; } wait_[64];
  for (;;) { usleep(300000); if (try_pid && !alive(try_pid)) { try_pid = 0; unlink(TRYF); } if (!any_wants()) { ns = 0; continue; }
    int n = proc_all(now, 2048), k = 0; for (int i = 0; i < n; i++) { int p = now[i], old = 0; for (int j = 0; j < ns && !old; j++) old = seen[j] == p; if (old) { now[k++] = p; continue; }
      char tid[16] = ""; if (!proc_tid(p, tid)) { int w = p & 63; if (wait_[w].pid != p) { wait_[w].pid = p; wait_[w].n = 0; } if (++wait_[w].n > 20) now[k++] = p; continue; }   /* a new program gets its title a moment after it starts */
      if (!wants(tid)) continue;             /* switched on later: look again */
      now[k++] = p; if (signed_in(p)) continue;
      { char on[P]; struct stat os; long long b = proc_start(p); snprintf(on, sizeof on, UEDIR "/%s/on", tid); if (b && !stat(on, &os) && os.st_mtime > b + 10) { start_note(tid, "The game was already open. Close it and start it again, and this starts with it."); continue; } }   /* never step into a game that's already being played */
      start_in(p, tid); }
    memcpy(seen, now, k * sizeof *now); ns = k; }
  return 0;
}

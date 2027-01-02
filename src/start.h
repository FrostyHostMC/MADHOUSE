/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Starts the in-game part. nexHEN's own autoload treats every file as a signed module on many versions
 * ("self_load_shared_object ... error 46"), so MADHOUSE watches for the game and asks nexHEN, over its local
 * command port, to start the ELF the way its toolbox does by hand. That works the same on every version. */
#pragma once
#define UEF HOME "/madhouse-ue.elf"
#define EARLYOFF HOME "/index/early-off"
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
/* nexHEN's version as 200 for 2.00, 0 when it can't be told. Its background program writes it down each time it starts */
static int nx_ver(void) { static int was; static time_t mt; struct stat s; const char *f = NXH "/logs/daemon.txt"; if (stat(f, &s)) return was; if (s.st_mtime == mt) return was; static time_t at; if (was && time(0) - at < 20) return was; at = time(0); mt = s.st_mtime; char *t = slurp(f, 8 << 20, 0); for (const char *q = t; q && (q = strstr(q, "[Daemon] v")); q += 10) { int a, b; if (sscanf(q + 10, "%d.%d", &a, &b) == 2 && strstr(q, "starting")) was = a * 100 + b; } free(t); return was; }
static int nx_up(void) { struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(NX_PORT); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); int s = socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return 0; int r = !connect(s, (void *)&a, sizeof a); close(s); return r; }
static int nx_here(void) { return isdir(NXH) || nx_up(); }
#ifdef MOCK
static int proc_tid(int pid, char *tid) { char *t = slurp(ROOTFS "/procs", 4096, 0), *sv; int r = 0; for (char *l = t ? strtok_r(t, "\n", &sv) : 0; l; l = strtok_r(0, "\n", &sv)) { int p; char d[16]; if (sscanf(l, "%d %15s", &p, d) == 2 && p == pid) { strcpy(tid, d); r = 1; } } free(t); return r; }
static int proc_all(int *o, int max) { char *t = slurp(ROOTFS "/procs", 4096, 0), *sv; int n = 0; for (char *l = t ? strtok_r(t, "\n", &sv) : 0; l && n < max; l = strtok_r(0, "\n", &sv)) if (atoi(l) > 0) o[n++] = atoi(l); free(t); return n; }
static int proc_ready(int pid) { (void)pid; return 1; }
static int proc_has(int pid, const char *lib) { (void)pid; (void)lib; return isfile(ROOTFS "/usesampr"); }
static long long proc_start(int pid) { char *t = slurp(ROOTFS "/procs", 4096, 0), *sv; long long r = 0; for (char *l = t ? strtok_r(t, "\n", &sv) : 0; l; l = strtok_r(0, "\n", &sv)) { int p; char d[16]; long long v; if (sscanf(l, "%d %15s %lld", &p, d, &v) == 3 && p == pid) r = v; } free(t); return r; }
#else
#include <sys/user.h>
int sceKernelGetAppInfo(pid_t, void *);
static int proc_tid(int pid, char *tid) { char b[256] = { 0 }; if (sceKernelGetAppInfo(pid, b)) return 0; snprintf(tid, 16, "%.9s", b + 16); return okid(tid); }
static int proc_all(int *o, int max) {
  int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0 }, n = 0; size_t z = 0; if (sysctl(mib, 4, 0, &z, 0, 0)) return 0; z += 1 << 16; uint8_t *b = malloc(z); if (!b) return 0; if (sysctl(mib, 4, b, &z, 0, 0)) { free(b); return 0; }
  for (uint8_t *q = b; q + 76 <= b + z && n < max;) { int k = *(int *)q; if (k < 76 || q + k > b + z) break; o[n++] = *(int *)(q + 72); q += k; } free(b); return n;
}
static long long proc_start(int pid) { int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, pid }; union { struct kinfo_proc k; char pad[4096]; } u; size_t z = sizeof u; memset(&u, 0, sizeof u); return sysctl(mib, 4, &u, &z, 0, 0) || u.k.ki_pid != pid ? 0 : (long long)u.k.ki_start.tv_sec; }
static int proc_has(int pid, const char *lib) { uint32_t h; pthread_mutex_lock(&KL); int r = !kernel_dynlib_handle(pid, lib, &h); pthread_mutex_unlock(&KL); return r; }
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
/* when the in-game part calls in, its process number and this console start are noted here */
static int signed_in(int pid) { char *t = slurp(UEDIR "/started", 80, 0); int p = 0; long long b = 0, now = boot_time(); int ok = t && sscanf(t, "%d %lld", &p, &b) == 2 && p == pid && (!now || !b || llabs(b - now) < 600); free(t); return ok; }
static int part_running(void) { char *t = slurp(UEDIR "/started", 80, 0); int p = t ? atoi(t) : 0; free(t); return p > 0 && signed_in(p) && alive(p); }
static void start_note(const char *tid, const char *m) { char p[P]; snprintf(p, sizeof p, UEDIR "/%s/start.txt", tid); if (m && *m) spit(p, m, strlen(m)); else unlink(p); }
/* ---- safety lock: if the console went down while our part was in a game, it stays out until the player says so ---- */
#define TRYF UEDIR "/trying"
static void hard(const char *p, const char *t, int app) { int f = open(p, O_WRONLY | O_CREAT | (app ? O_APPEND : O_TRUNC), 0666); if (f < 0) return; if (write(f, t, strlen(t)) < 0) {} fsync(f); close(f); }   /* on the disk before we go on */
static void step(const char *fmt, ...) { char b[400]; va_list a; time_t t = time(0); struct tm m; localtime_r(&t, &m); size_t n = strftime(b, sizeof b, "%H:%M:%S ", &m); va_start(a, fmt); vsnprintf(b + n, sizeof b - n - 1, fmt, a); va_end(a); strcat(b, "\n"); hard(UEDIR "/start.log", b, 1); }
/* only after the console went down with our part in that game. It used to start locked for everyone, from the days when that happened in testing */
static int locked(const char *tid) { char p[P]; snprintf(p, sizeof p, UEDIR "/%s/locked", tid); return isfile(p); }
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
static int try_pid; static char try_tid[16];
static void lock_check(void) {                    /* at start: did the last try end with the console going down? */
  char *t = slurp(TRYF, 120, 0); int p = 0; long long b = 0, now = boot_time(); char tid[16] = "";
  if (t && sscanf(t, "%d %lld %15s", &p, &b, tid) == 3 && okid(tid)) { if (now && b && llabs(now - b) > 60) { lock_game(tid, "The PS5 turned off while MADHOUSE was running inside this game"); if (strstr(t, " early")) spit(EARLYOFF, "1", 1); unlink(TRYF); } else { try_pid = p; strcpy(try_tid, tid); } } free(t);
  if (!isfile(UEDIR "/guard")) {                  /* the version before the lock could take the console down */
    if (isfile(UEDIR "/started") || isfile(HOME "/madhouse-ue.elf")) { DIR *d = opendir(UEDIR); struct dirent *e; while (d && (e = readdir(d))) { char f[P]; snprintf(f, sizeof f, UEDIR "/%s/profile.txt", e->d_name); if (okid(e->d_name) && isfile(f)) lock_game(e->d_name, "The last version of MADHOUSE could turn the PS5 off"); } if (d) closedir(d); }
    mkdirs(UEDIR); chmod(UEDIR, 0777); hard(UEDIR "/guard", "1", 0); }
}
static int wants(const char *tid);
/* ---- the link with the part inside a game: it can't open files there, so it gets its folder and hands back changes here ---- */
typedef struct { char *n; long long mt, sz, no; int seen; } sent;
typedef struct { sent *v; int n, cap; size_t total; } sentl;
static int part_frame(int s, char type, const char *name, const void *d, size_t n) { uint32_t h[3] = { (uint8_t)type, (uint32_t)strlen(name), (uint32_t)n }; const void *p[3] = { h, name, d }; size_t z[3] = { 12, h[1], n };
  for (int i = 0; i < 3; i++) for (size_t at = 0; at < z[i];) { ssize_t k = send(s, (const char *)p[i] + at, z[i] - at, 0); if (k < 0 && errno == EINTR) continue; if (k <= 0) return -1; at += k; } return 0; }
static sent *part_seen(sentl *l, const char *rel) { for (int i = 0; i < l->n; i++) if (!strcmp(l->v[i].n, rel)) return &l->v[i]; if (l->n == l->cap) { sent *v = realloc(l->v, (l->cap = l->cap * 2 + 64) * sizeof *v); if (!v) return 0; l->v = v; } sent *e = &l->v[l->n]; memset(e, 0, sizeof *e); if (!(e->n = strdup(rel))) return 0; l->n++; e->mt = -1; return e; }
static int part_walk(int s, sentl *l, const char *root, const char *rel, int depth) {
  char p[P], r[P]; snprintf(p, sizeof p, "%s/%s", root, rel); struct stat st; if (depth > 24 || lstat(p, &st)) return 0;
  if (S_ISDIR(st.st_mode)) { DIR *d = opendir(p); struct dirent *e; int bad = 0; while (d && !bad && (e = readdir(d))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..") && snprintf(r, sizeof r, "%s/%s", rel, e->d_name) < 1000) bad = part_walk(s, l, root, r, depth + 1); if (d) closedir(d); return bad; }
  if (!S_ISREG(st.st_mode) || st.st_size > 8 << 20 || !strcmp(rel, "files/stats.txt") || strstr(rel, ".tmp")) return 0; sent *e = part_seen(l, rel); if (!e) return 0; e->seen = 1; if (e->mt == st.st_mtime && e->sz == st.st_size && e->no == (long long)st.st_ino) return 0;
  if (e->mt == -1 && l->total + st.st_size > 64 << 20) return 0; if (e->mt == -1) l->total += st.st_size;
  size_t n = 0; char *t = slurp(p, 8 << 20, &n); if (!t) return 0; e->mt = st.st_mtime; e->sz = st.st_size; e->no = st.st_ino; int bad = part_frame(s, 'F', rel, t, n); free(t); return bad;
}
static int part_sync(int s, sentl *l, const char *root) {
  static const char *W[] = { "profile.txt", "unity", "gta4", "scripts-on", "game.map", "PC", "pc", "files", "Mods" }; for (int i = 0; i < l->n; i++) l->v[i].seen = 0; for (int i = 0; i < 9; i++) if (part_walk(s, l, root, W[i], 0)) return -1;
  for (int i = 0; i < l->n; i++) if (!l->v[i].seen) { if (part_frame(s, 'X', l->v[i].n, "", 0)) return -1; free(l->v[i].n); l->v[i--] = l->v[--l->n]; } return 0;
}
static int part_name(const char *n) { if (strncmp(n, "files/", 6) && strncmp(n, "Mods/", 5) && strncmp(n, "PC/", 3)) return 0; for (const char *q = n; *q;) { size_t k = strcspn(q, "/"); if (!k || (k == 1 && *q == '.') || (k == 2 && !strncmp(q, "..", 2))) return 0; q += k; if (*q == '/' && !*++q) return 0; } return 1; }
static int part_no; static pthread_mutex_t part_l = PTHREAD_MUTEX_INITIALIZER;
static void part_link(int s) {
  struct sockaddr_in a; socklen_t al = sizeof a; memset(&a, 0, sizeof a); if (getpeername(s, (void *)&a, &al) || a.sin_family != AF_INET || ntohl(a.sin_addr.s_addr) != INADDR_LOOPBACK) return;   /* only from this console */
  if (send(s, "OK", 2, 0) != 2) return; pthread_mutex_lock(&part_l); int me = ++part_no; pthread_mutex_unlock(&part_l); struct timeval tv = { 0, 500000 }; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
  char *b = 0, tid[16] = "", root[P], p[P]; size_t n = 0, cap = 0; int pid = 0, early = 0, quiet = 0; sentl l = { 0 }; time_t next = 0; FILE *lg = 0;
  while (me == part_no) {
    if (cap - n < 65536) { char *c = realloc(b, cap += 1 << 18); if (!c) break; b = c; }
    ssize_t k = recv(s, b + n, cap - n, 0); if (!k) break; if (k < 0) { if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) break; k = 0; if (!pid && ++quiet > 20) break; } n += k; size_t at = 0; int bad = 0;
    while (!bad && n - at >= 12) { uint32_t h[3]; memcpy(h, b + at, 12); if (h[1] > 1000 || h[2] > 8 << 20) { bad = 1; break; } if (n - at - 12 < (size_t)h[1] + h[2]) break; char nm[1001]; memcpy(nm, b + at + 12, h[1]); nm[h[1]] = 0; const char *d = b + at + 12 + h[1]; size_t dn = h[2]; at += 12 + h[1] + h[2];
      if (h[0] == 'H' && !pid) { char t[40]; snprintf(t, sizeof t, "%.*s", (int)(dn < 39 ? dn : 39), d); int who = 0, again = 0; sscanf(t, "%d %d", &who, &again); snprintf(tid, sizeof tid, "%s", try_tid);
        for (int w8 = 0; w8 < 25 && (!try_pid || !alive(try_pid)); w8++) usleep(100000); snprintf(tid, sizeof tid, "%s", try_tid);   /* it can be faster than my own look at what runs */
        if (!try_pid || !okid(tid) || !alive(try_pid) || !wants(tid)) { part_frame(s, 'N', "", "", 0); bad = 1; break; } pid = try_pid; if (who != pid) step("it calls itself %d", who);
        snprintf(root, sizeof root, UEDIR "/%s", tid); snprintf(p, sizeof p, "%s/log.txt", root); if (!again) { char o1[P]; snprintf(o1, sizeof o1, "%s/log-before.txt", root); struct stat ls; if (!stat(p, &ls) && ls.st_size) rename(p, o1); } lg = fopen(p, "a"); snprintf(t, sizeof t, "%d %lld\n", pid, boot_time()); hard(UEDIR "/started", t, 0); step(again ? "it called in again" : "it called in");
        if (part_sync(s, &l, root) || part_frame(s, 'G', "", "", 0)) bad = 1; step("it has its files (%d)", l.n); next = time(0) + 1; }
      else if (!pid) bad = 1;
      else if (h[0] == 'L') { if (lg) { fwrite(d, 1, dn, lg); fflush(lg); if (early++ < 200) fsync(fileno(lg)); } }   /* early lines must survive the console going down */
      else if (h[0] == 'M') { char t[300]; snprintf(t, sizeof t, "%.*s", (int)(dn < 299 ? dn : 299), d); step("it says: %s", t); start_note(tid, t); }
      else if (h[0] == 'P') { char t[300]; snprintf(t, sizeof t, "%.*s", (int)(dn < 299 ? dn : 299), d); if (*t) note("%s", t); }   /* a message for the screen: the app shows it in its own way */
      else if (h[0] == 'W' && !strcmp(nm, "files/ask.txt")) {   /* the player picked something in the menu inside the game */
        char t[130], w[8], k[32], v[32]; snprintf(t, sizeof t, "%.*s", (int)(dn < 120 ? dn : 120), d); if (sscanf(t, "%7s %31s %31s", w, k, v) != 3) continue; if (!strcmp(v, "-")) *v = 0; jobt o; memset(&o, 0, sizeof o); snprintf(o.tid, sizeof o.tid, "%s", tid);
        if (!strcmp(w, "set") && dk(k) >= 0 && (!*v || dk_ok(dk(k), v)) && strlen(k) < 16 && strlen(v) < 16) { strcpy(o.act, "display"); strcpy(o.a, k); strcpy(o.name, v); push(o); } else if (!strcmp(w, "tech") && strlen(k) == 8 && strspn(k, "0123456789abcdef") == 8) { strcpy(o.act, "tech"); strcpy(o.a, k); strcpy(o.name, !strcmp(v, "on") ? "1" : "0"); push(o); } else if (!strcmp(w, "mod") && okmid(k)) { strcpy(o.act, "mod"); snprintf(o.mid, sizeof o.mid, "%s", k); strcpy(o.a, *v == 'o' && v[1] == 'n' ? "on" : "off"); push(o); } }
      else if ((h[0] == 'W' || h[0] == 'X') && part_name(nm)) { snprintf(p, sizeof p, "%s/%s", root, nm); if (h[0] == 'X') unlink(p); else if (!mkparent(p) && !spit(p, d, dn)) { chmod(p, 0666); struct stat st; sent *e; if (strcmp(nm, "files/stats.txt") && !stat(p, &st) && (e = part_seen(&l, nm))) { e->mt = st.st_mtime; e->sz = st.st_size; e->no = st.st_ino; } } } }
    memmove(b, b + at, n - at); n -= at; if (bad) break;
    if (pid && time(0) >= next) { next = time(0) + 1; if (!alive(pid) || part_sync(s, &l, root)) break; } }
  if (lg) fclose(lg); for (int i = 0; i < l.n; i++) free(l.v[i].n); free(l.v); free(b);
}
static int game_running(const char *tid) { static int ps[2048]; static pthread_mutex_t ml = PTHREAD_MUTEX_INITIALIZER; pthread_mutex_lock(&ml); int n = proc_all(ps, 2048), r = 0; for (int i = 0; i < n && !r; i++) { char t[16] = ""; r = proc_tid(ps[i], t) && !strcmp(t, tid); } pthread_mutex_unlock(&ml); return r; }
static int wants(const char *tid) { if (locked(tid)) return 0; char p[P]; snprintf(p, sizeof p, UEDIR "/%s/on", tid); return isfile(p); }
static int any_wants(void) { DIR *d = opendir(UEDIR); struct dirent *e; int r = 0; while (d && !r && (e = readdir(d))) r = okid(e->d_name) && wants(e->d_name); if (d) closedir(d); return r; }
/* How long to wait before joining, in ms. Picture effects and the menu need to be there before the game sets up its screen. Too late last time:
 * sooner now. The game closed while starting: back to the careful pace */
static int join_wait(const char *tid) { char p[P]; snprintf(p, sizeof p, HOME "/index/%s.join", tid); char *t = slurp(p, 12, 0); int v = t ? atoi(t) : 600; free(t); return v < 0 || v > 4000 ? 600 : v; }
static void join_set(const char *tid, int v) { char p[P], t[12]; snprintf(p, sizeof p, HOME "/index/%s.join", tid); spit(p, t, (size_t)snprintf(t, sizeof t, "%d", v)); }
/* From 2.00 on nexHEN can hold a game at its very start until what belongs to it is inside. Then everything is there before the first picture.
 * That needs one line in its list of plugins, which also makes MADHOUSE show up there. Only for games that were studied already */
/* If nexHEN doesn't get MADHOUSE in that way, this version doesn't try it again: nexHEN can hang on it, and then nothing loads in any game */
#define EARLYBAD HOME "/index/early-bad"
static int early_bad(void) { char *t = slurp(EARLYBAD, 24, 0); int r = t && !strcmp(t, MH_VERSION); free(t); return r; }
#define EARLYLINE "/data/madhouse/madhouse-ue.elf?autoload"
static int plug_rule(const char *ini, const char *id, const char *plug, const char *bare, int on);
static int early_has(const char *tid) { char p[P]; snprintf(p, sizeof p, UEDIR "/%s/early", tid); return isfile(p); }
static void early_sync(void) {
  int ok = nx_ver() >= 200 && !isfile(EARLYOFF) && !early_bad() && isfile(ROOTFS "/data/madhouse/madhouse-ue.elf"); DIR *d = opendir(UEDIR); struct dirent *e;
  while (d && (e = readdir(d))) { char p[P]; if (!okid(e->d_name)) continue; snprintf(p, sizeof p, UEDIR "/%s/profile.txt", e->d_name); int want = ok && wants(e->d_name) && isfile(p), have = early_has(e->d_name); if (wants(e->d_name)) { snprintf(p, sizeof p, UEDIR "/%s/files/nobar", e->d_name); int nb = muted("bar"); if (nb != isfile(p)) { if (!nb) unlink(p); else if (!mkparent(p)) { spit(p, "1", 1); chmod(p, 0666); } } } if (want == have) continue;
    if (plug_rule(NXH "/plugins.ini", e->d_name, EARLYLINE, "madhouse-ue.elf", want)) continue; snprintf(p, sizeof p, UEDIR "/%s/early", e->d_name); if (want) spit(p, "1", 1); else unlink(p); } if (d) closedir(d); }
static void start_in(int pid, const char *tid, int open_) {
  char why[200] = "", m[400]; int r = 0, early = !open_ && early_has(tid) && nx_up();
  if (early) { char m2[80]; snprintf(m2, sizeof m2, "%d %lld %s early\n", pid, boot_time(), tid); hard(TRYF, m2, 0); unlink(UEDIR "/start.log"); snprintf(try_tid, sizeof try_tid, "%s", tid); try_pid = pid; step("%s is running as %d, nexHEN %d brings MADHOUSE in", tid, pid, nx_ver());
    for (int i = 0; i < 120 && alive(pid); i++) { if (signed_in(pid)) { step("joined before the game began"); start_note(tid, 0); return; } usleep(100000); } if (!alive(pid)) { start_note(tid, "The game closed while its mods were starting."); sess("bad", "The game closed while its mods were starting."); return; } spit(EARLYBAD, MH_VERSION, strlen(MH_VERSION)); early_sync(); step("it didn't come in by itself, so I ask, and from now on always do"); }
#ifndef MOCK
  if (!early) usleep((useconds_t)join_wait(tid) * 1000);        /* let the program settle, but be there before it sets up its picture */
#endif
  for (int i = 0; i < 400 && alive(pid) && !proc_ready(pid); i++) usleep(50000);
  if (signed_in(pid) || !alive(pid) || !proc_ready(pid)) return;
  live_look(pid, tid); if (!alive(pid) || signed_in(pid)) return;     /* the part inside needs the notes about the game's program */
  { char m2[80]; snprintf(m2, sizeof m2, "%d %lld %s\n", pid, boot_time(), tid); hard(TRYF, m2, 0); snprintf(try_tid, sizeof try_tid, "%s", tid); try_pid = pid; unlink(UEDIR "/started"); if (!early) unlink(UEDIR "/start.log"); step("%s is running as %d, asking nexHEN", tid, pid); }
  start_note(tid, 0); { int no = 0, told = 0; time_t t0 = time(0); while (alive(pid) && time(0) - t0 < 300) { if (signed_in(pid)) return; r = nx_start(pid, why, sizeof why); if (r > 0 || no < 4 || !(no % 20)) step("nexHEN answered: %s", r > 0 ? "started" : r ? "no connection" : why); if (r > 0) break; no++; if (!r && (no >= 5 || (no >= 2 && strstr(why, "didn't answer")))) break;
      if (r < 0 && !told && time(0) - t0 >= 8) { told = 1; snprintf(m, sizeof m, nx_here() ? "nexHEN doesn't answer yet. Your scripts and picture settings join as soon as it does." : "Scripts and picture settings need nexHEN, and it isn't on this console."); start_note(tid, m); sess("bad", "%s", m); note("%s", m); if (!nx_here()) return; } usleep(r < 0 ? 700000 : 2000000); } if (told && r > 0) sess("say", "nexHEN answered after %d seconds", (int)(time(0) - t0)); }
  if (r <= 0 && !nx_up() && nx_here()) { snprintf(m, sizeof m, "nexHEN stopped running, so scripts, ReShade and the menu can't start in any game. Load nexHEN again from your payload menu, then open the game again."); start_note(tid, m); sess("bad", "%s", m); note("%s", m); return; }
  if (!alive(pid)) { if (r <= 0) { snprintf(m, sizeof m, "The game closed before nexHEN let its mods in%s%s.", *why ? ": " : "", why); start_note(tid, m); sess("bad", "%s", m); } return; } if (r > 0) for (int i = 0; i < 100; i++) { if (signed_in(pid)) return; if (!alive(pid)) { join_set(tid, 2500); start_note(tid, "The game closed while its mods were starting."); sess("bad", "The game closed while its mods were starting. Next time MADHOUSE waits longer before it joins."); note("The game closed while MADHOUSE was starting its mods."); return; } usleep(100000); }
  if (r < 0) snprintf(m, sizeof m, "nexHEN never answered, so scripts and picture settings didn't start. Load nexHEN again from your payload menu."); else if (!r) snprintf(m, sizeof m, "nexHEN couldn't start script mods and picture settings in this game: %s.%s", why, nx_ver() && nx_ver() < 200 ? " nexHEN 2.00 or newer fixes this on many consoles" : ""); else snprintf(m, sizeof m, "nexHEN put MADHOUSE in the game, but it never answered.");
  start_note(tid, m); sess("bad", "%s", m); note("%s", m);
}
static void *starter(void *u) {
  (void)u; static int seen[2048], now[2048]; int ns = 0; static struct { int pid, n; } wait_[64];
  for (;;) { usleep(100000); if (try_pid && !alive(try_pid)) { try_pid = 0; unlink(TRYF); } { static int es; if (!(es++ % 20)) early_sync(); } if (!any_wants()) { ns = 0; continue; }
    int n = proc_all(now, 2048), k = 0; for (int i = 0; i < n; i++) { int p = now[i], old = 0; for (int j = 0; j < ns && !old; j++) old = seen[j] == p; if (old) { now[k++] = p; continue; }
      char tid[16] = ""; static unsigned rnd; if (!i) rnd++; { int w = p & 63; if (wait_[w].pid == p && wait_[w].n > 60 && rnd % 20) continue; if (!proc_tid(p, tid)) { if (wait_[w].pid != p) { wait_[w].pid = p; wait_[w].n = 0; } wait_[w].n++; continue; } }   /* a new program gets its title a moment after it starts */
      if (!wants(tid)) continue;             /* switched on later: look again */
      now[k++] = p; if (signed_in(p)) continue;
      { char on[P]; struct stat os; long long b = proc_start(p); snprintf(on, sizeof on, UEDIR "/%s/on", tid); if (b && !stat(on, &os) && os.st_mtime > b + 10) { sess("say", "Joining a game that's already open"); start_in(p, tid, 1); continue; } }
      start_in(p, tid, 0); }
    memcpy(seen, now, k * sizeof *now); ns = k; }
  return 0;
}

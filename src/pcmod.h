/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Windows plugins for PS5 games, the app's half: keeps the game's PC program (only the player's own, only on this console), makes the
 * map from it, fetches a map somebody else shared, and hands the running plugin pieces of the PC program. ue/pe is the other half. */
#pragma once
#include "ue/map/automap.h"
static int pc_plugins(const char *tid) { char p[P]; snprintf(p, sizeof p, UEDIR "/%s/pc", tid); return isfile(p); }
static int pc_head(const char *tid, gm_head *h) { char p[P]; snprintf(p, sizeof p, UEDIR "/%s/game.map", tid); int f = open(p, O_RDONLY); if (f < 0) return 0; int ok = read(f, h, sizeof *h) == (ssize_t)sizeof *h && !memcmp(h->m, "MHGM", 4) && h->ver == GM_VER; close(f); h->pc[39] = 0; return ok; }
/* is this file a 64-bit Windows program (not a library)? */
static int pc_prog(const char *file) { uint8_t b[4096]; int f = open(file, O_RDONLY); if (f < 0) return 0; ssize_t n = read(f, b, sizeof b); close(f); if (n < 512 || memcmp(b, "MZ", 2)) return 0; uint32_t pe = rd32(b + 60); return pe + 30 < (uint32_t)n && !memcmp(b + pe, "PE\0\0\x64\x86", 6) && !(b[pe + 23] & 0x20); }
static int pc_boot(const game *g, char *o) { char tree[P]; find_tree(g, tree); if (!*tree) return -1; snprintf(o, P, "%s/eboot.bin", tree); return isfile(o) ? 0 : -1; }
/* one map at a time: it needs a lot of memory */
static pthread_mutex_t pc_l = PTHREAD_MUTEX_INITIALIZER; static char pc_now[16];
static int pc_make(const game *g, char *why, size_t wn) {
  char x[P], e[P], t[P], o[P]; snprintf(x, sizeof x, UEDIR "/%s/pc.exe", g->id); if (pc_boot(g, e)) { snprintf(why, wn, "I can't open this game's own program yet. Start the game, press the PS button, close the game again and send the .exe once more"); return -1; }
  pthread_mutex_lock(&pc_l); snprintf(pc_now, sizeof pc_now, "%s", g->id); job(-1, "Matching the PC program with this one. This takes a minute or two"); snprintf(t, sizeof t, UEDIR "/%s/game.map.part", g->id); snprintf(o, sizeof o, UEDIR "/%s/game.map", g->id); char err[200] = "", nm[80] = ""; { char f[P]; snprintf(f, sizeof f, UEDIR "/%s/pc.name", g->id); char *n = slurp(f, 79, 0); snprintf(nm, sizeof nm, "%s", n ? n : "game.exe"); free(n); }
  am_map m; int r = am_run(x, e, &m, err, sizeof err); if (r) snprintf(why, wn, "The two programs couldn't be compared: %s", err); else if (m.nf < 200 || m.nf * 20 < m.nb) { snprintf(why, wn, "Only %d of %d functions match, so this is probably another game or a very different version", m.nf, m.nb); r = -1; } else if (am_save(&m, nm, t) || rename(t, o)) { snprintf(why, wn, "Couldn't save the map"); r = -1; } else { chmod(o, 0666); snprintf(why, wn, "%d of this game's %d functions were found in the PC program", m.nf, m.nb); }
  if (r) unlink(t); am_free(&m); *pc_now = 0; pthread_mutex_unlock(&pc_l); return r;
}
/* a map holds places and nothing of the game, so one player's map serves everyone with the same version */
static int pc_fetch(const game *g) {
  gm_head h; char e[P], u[300], t[P], o[P], er[160] = ""; struct stat s; if (pc_head(g->id, &h) || pc_boot(g, e) || stat(e, &s)) return -1; snprintf(u, sizeof u, "https://raw.githubusercontent.com/FrostyHostMC/MADHOUSE/main/maps/%s-%lld.map", g->id, (long long)s.st_size); snprintf(t, sizeof t, UEDIR "/%s/game.map.part", g->id); snprintf(o, sizeof o, UEDIR "/%s/game.map", g->id); job(-1, "Looking for a map of this game");
  if (net_fetch(u, t, er, sizeof er) || rename(t, o)) { unlink(t); return -1; } chmod(o, 0666); if (!pc_head(g->id, &h) || h.cosize != (uint64_t)s.st_size) { unlink(o); return -1; } return 0;
}
/* the running game asks for pieces of the PC program */
static void pc_serve(int s) {
  struct sockaddr_in a; socklen_t al = sizeof a; memset(&a, 0, sizeof a); if (getpeername(s, (void *)&a, &al) || a.sin_family != AF_INET || ntohl(a.sin_addr.s_addr) != INADDR_LOOPBACK || !okid(try_tid)) return;
  char p[P]; snprintf(p, sizeof p, UEDIR "/%s/pc.exe", try_tid); int f = open(p, O_RDONLY); if (f < 0) { (void)!send(s, "NO", 2, 0); return; } uint8_t h[4096]; ssize_t n = pread(f, h, sizeof h, 0); uint32_t pe = n > 512 ? rd32(h + 60) : 0; uint8_t *b = malloc(1 << 20); if (!b || !pe || pe + 300 > (uint32_t)n) { free(b); close(f); (void)!send(s, "NO", 2, 0); return; }
  int k = h[pe + 6] | h[pe + 7] << 8; const uint8_t *sc = h + pe + 24 + (h[pe + 20] | h[pe + 21] << 8); if (sc + k * 40 > h + n) k = (int)((h + n - sc) / 40); uint32_t hz = rd32(h + pe + 84); if (send(s, "OK", 2, 0) != 2) k = -1; struct timeval tv = { 0, 0 }; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
  while (k >= 0) { uint32_t q[2]; size_t g = 0; while (g < 8) { ssize_t r = recv(s, (char *)q + g, 8 - g, 0); if (r <= 0) break; g += r; } if (g < 8 || q[1] > 1 << 20) break; memset(b, 0, q[1]);
    for (int i = -1; i < k; i++) { uint32_t va = i < 0 ? 0 : rd32(sc + i * 40 + 12), vz = i < 0 ? hz : rd32(sc + i * 40 + 8), rz = i < 0 ? hz : rd32(sc + i * 40 + 16), ra = i < 0 ? 0 : rd32(sc + i * 40 + 20); if (vz && vz < rz) rz = vz; uint64_t lo = va > q[0] ? va : q[0], hi = (uint64_t)va + rz < (uint64_t)q[0] + q[1] ? (uint64_t)va + rz : (uint64_t)q[0] + q[1]; if (lo < hi) (void)!pread(f, b + (lo - q[0]), hi - lo, ra + (lo - va)); }
    size_t at = 0; while (at < q[1]) { ssize_t r = send(s, b + at, q[1] - at, 0); if (r <= 0) break; at += r; } if (at < q[1]) break; }
  free(b); close(f);
}
/* what the page shows */
static void pc_json(sb *b, const char *tid) {
  gm_head h; char p[P]; ue_profile pr; game eg; int k0 = !prof_load(tid, &pr), ue = k0 ? pr.unreal : getgame(tid, &eg) && !strcmp(eg.engine, "Unreal"); snprintf(p, sizeof p, UEDIR "/%s/pc.exe", tid); int ex = isfile(p), m = pc_head(tid, &h); sbf(b, ",\"pc\":{\"on\":%d,\"exe\":%d,\"ue\":%d,\"busy\":%d,\"map\":%u,\"vars\":%u,\"name\":", pc_plugins(tid), ex, ue, !strcmp(pc_now, tid), m ? h.nf : 0, m ? h.nv : 0); sbj(b, m ? h.pc : "");
  static const char *F[1][2] = { { "ran", "pc-status.txt" } }; for (int i = 0; i < 1; i++) { snprintf(p, sizeof p, UEDIR "/%s/files/%s", tid, F[i][1]); char *t = slurp(p, 8192, 0); sbf(b, ",\"%s\":", F[i][0]); sbj(b, t ? t : ""); free(t); } sbs(b, "}");
}

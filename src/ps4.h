/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* What differs between the two consoles. */
#pragma once
#ifndef MH_PS4
#include <ps5/kernel.h>
#else
#include <ps4/kernel.h>
static pthread_mutex_t KL; static void *sym(const char *n);
static int lnc(const char *n, long a, long b, long c, long d) { int (*f)(long, long, long, long) = sym(n); return f ? f(a, b, c, d) : -1; }
#define sceSystemServiceGetAppIdOfRunningBigApp() lnc("sceLncUtilGetAppIdOfBigApp", 0, 0, 0, 0)
#define sceSystemServiceKillApp(id, how, why, dump) lnc("sceLncUtilKillApp", id, 0, 0, 0)
#define sceSystemServiceLaunchApp(id, av, c) lnc("sceLncUtilLaunchApp", (long)(id), (long)(av), (long)(c), 0)
int __xuname(int n, void *b) { memset(b, 0, 5 * (size_t)n); return 0; }   /* two the console's C library lacks */
char *strcasestr(const char *h, const char *n) { size_t k = strlen(n); if (!k) return (char *)h; for (; *h; h++) if (!strncasecmp(h, n, k)) return (char *)h; return 0; }
int mh_fchdir(int fd) { (void)fd; errno = ENOSYS; return -1; }   /* libarchive's disk part, which isn't used */
#endif

/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* The SDK reaches system memory through a pipe whose buffer is pointed at the place to read or write. It still points there when the
 * program ends, and the console then frees 1 GB from that address on: now and then that's memory something else uses, and the whole
 * console goes down. One extra reference keeps the pipe open for good, so that never runs. Newer ELF loaders (nexHEN's) do this
 * themselves; then the count isn't 1 any more and nothing is changed here. Call it first, before there are other threads. */
#pragma once
#include <unistd.h>
#include <ps5/kernel.h>
#include <ps5/payload.h>
#ifdef __cplusplus
extern "C" payload_args_t *payload_get_args(void);
#endif
#define HOLD_RD(a, o) kernel_copyout((a), &(o), sizeof(o))
/* file: a system file entry. 1 held now, 0 was held already, -1 not what was expected, so left alone */
static inline int hold_file(unsigned long file) {
  unsigned short type = 0; unsigned flag = 0, count = 0, two = 2; if (!file || HOLD_RD(file + 0x20, type) || HOLD_RD(file + 0x24, flag) || HOLD_RD(file + 0x28, count) || type != 3 || flag != 3 || !count || count > 64) return -1; if (count != 1) return 0;
  return kernel_copyin(&two, file + 0x28, sizeof two) || HOLD_RD(file + 0x28, count) || count < 2 ? -1 : 1;
}
static inline int hold_self(void) {
  payload_args_t *a = payload_get_args(); if (!a || !a->rwpipe || a->rwpipe[0] < 0) return -1; unsigned long fdp = (unsigned long)kernel_get_proc_filedesc(getpid()), tab = 0, file = 0;
  return !fdp || HOLD_RD(fdp, tab) || !tab || HOLD_RD(tab + 8 + 0x30 * (unsigned long)a->rwpipe[0], file) ? -1 : hold_file(file);
}
/* the copy that is being replaced, for versions that don't do it themselves: the pipe that is pointed somewhere has a size no real one has */
static inline int hold_other(pid_t pid) {
  unsigned long fdp = (unsigned long)kernel_get_proc_filedesc(pid), tab = 0; int n = 0, r = -1; if (!fdp || HOLD_RD(fdp, tab) || !tab || HOLD_RD(tab, n) || n < 1) return -1; if (n > 256) n = 256;
  for (int i = 0; i < n; i++) { unsigned long file = 0, pipe = 0; unsigned short type = 0; unsigned size = 0; if (HOLD_RD(tab + 8 + 0x30 * (unsigned long)i, file) || !(file >> 48) || HOLD_RD(file + 0x20, type) || type != 3 || HOLD_RD(file, pipe) || !(pipe >> 48) || HOLD_RD(pipe + 12, size) || size != 0x40000000u) continue; int k = hold_file(file); if (k > r) r = k; } return r;
}

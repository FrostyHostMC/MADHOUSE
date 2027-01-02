// just enough of Visual C++ for ooz to build with clang and gcc
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <assert.h>
#include <emmintrin.h>
#include <tmmintrin.h>
#include <smmintrin.h>
#undef assert
#define assert(x) ((void)0)
typedef unsigned char byte; typedef unsigned char uint8; typedef unsigned int uint32; typedef uint64_t uint64; typedef int64_t int64; typedef int int32; typedef unsigned short uint16; typedef short int16; typedef unsigned int uint;
#define __int64 long long
#define __forceinline inline __attribute__((always_inline))
typedef unsigned int DWORD_;
static inline unsigned char bsr_(unsigned *i, uint32 v) { if (!v) return 0; *i = 31 - __builtin_clz(v); return 1; }
static inline unsigned char bsf_(unsigned *i, uint32 v) { if (!v) return 0; *i = __builtin_ctz(v); return 1; }
template <class T> static inline unsigned char _BitScanReverse(T *i, uint32 v) { unsigned x; if (!bsr_(&x, v)) return 0; *i = x; return 1; }
template <class T> static inline unsigned char _BitScanForward(T *i, uint32 v) { unsigned x; if (!bsf_(&x, v)) return 0; *i = x; return 1; }
#undef _rotl
#define _rotl(v, n) (((uint32)(v) << ((n) & 31)) | ((uint32)(v) >> ((32 - (n)) & 31)))
#define _byteswap_ushort __builtin_bswap16
#define _byteswap_ulong __builtin_bswap32
#define _byteswap_uint64 __builtin_bswap64
#define __debugbreak() abort()

#ifndef PROCESS_BOUNDARY_COMMON_H
#define PROCESS_BOUNDARY_COMMON_H
#include "unistd.h"
#include "stdio.h"
#include "stdlib.h"
/* RV64 raw ABI returns negative Linux errno directly, unlike libc errno. */
static inline long raw5(long n, long x, long y, long z, long w, long v) {
    register long a7 __asm__("a7") = n;
    register long a0 __asm__("a0") = x;
    register long a1 __asm__("a1") = y;
    register long a2 __asm__("a2") = z;
    register long a3 __asm__("a3") = w;
    register long a4 __asm__("a4") = v;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a7), "r"(a1), "r"(a2), "r"(a3), "r"(a4) : "memory");
    return a0;
}
#define SYS_CLONE_RV 220
#define SYS_WAIT4_RV 260
#define EXPECT(c) do { if (!(c)) { printf("FAIL line %d\n", __LINE__); return 1; } } while (0)
#endif

/* RISC-V64 user-mode regression for syscall dispatch. */
#include "unistd.h"
#include "stdio.h"

static long raw_syscall(unsigned long nr)
{
    register unsigned long a7 __asm__("a7") = nr;
    register long a0 __asm__("a0") = 0;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a7) : "memory");
    return a0;
}

static int check(unsigned long nr)
{
    long result = raw_syscall(nr);
    if (result != -38) {
        printf("FAIL nr=%p result=%d\n", nr, (int)result);
        return 1;
    }
    if (getpid() <= 0) {
        puts("FAIL getpid after ENOSYS\n");
        return 1;
    }
    puts("ENOSYS and continuation OK\n");
    return 0;
}

int main(void)
{
#if TEST_CASE == 1
    puts("CASE defined-unimplemented\n");
    if (check(174)) return 1; /* getuid: defined but not dispatched */
#elif TEST_CASE == 2
    puts("CASE undefined\n");
    if (check(9999)) return 1;
#elif TEST_CASE == 3
    puts("CASE boundaries\n");
    if (check(0xffffffffUL) || check(0x1000000acUL) || check(~0UL)) return 1;
#else
#error Select TEST_CASE
#endif
    puts("TEST PASS\n");
    return 0;
}

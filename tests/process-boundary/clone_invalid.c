#include "common.h"
int main(void) {
    int st = -1;
#ifdef UNKNOWN_FLAGS
    /* CLONE_NEWCGROUP exists on Linux but is absent from this kernel's CloneFlags. */
    unsigned long flags = 0x02000000UL | SIGCHLD;
    puts("CLONE_KERNEL_UNKNOWN BEFORE\n");
#else
    /* CLONE_THREAD without CLONE_SIGHAND/CLONE_VM is an invalid Linux combination. */
    unsigned long flags = 0x00010000UL | SIGCHLD;
    puts("CLONE_INVALID_COMBINATION BEFORE\n");
#endif
    long ret = raw5(SYS_CLONE_RV, flags, 0, 0, 0, 0);
    if (ret == 0) exit(77);
    printf("CLONE_INVALID return=%d\n", (int)ret);
    if (ret > 0) {
        int got = waitpid((int)ret, &st, 0);
        printf("UNEXPECTED_CHILD pid=%d wait=%d status=%d\n", (int)ret, got, st);
    }
    int child = fork();
    if (child == 0) exit(0);
    int got = child > 0 ? waitpid(child, &st, 0) : -1;
    printf("NORMAL_FORK pid=%d wait=%d status=%d\n", child, got, st);
#ifdef UNKNOWN_FLAGS
    /* CLONE_NEWCGROUP is a known Linux feature, unsupported by this kernel. */
    EXPECT(ret == -95 && child > 0 && got == child && st == 0);
#else
    EXPECT(ret == -22 && child > 0 && got == child && st == 0);
#endif
    puts("CLONE_INVALID PASS\n");
    return 0;
}

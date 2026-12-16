#include "common.h"

static int check(const char *name, unsigned long flags, int expected) {
    int status = -1234;
    long ret = raw5(SYS_CLONE_RV, flags, 0, 0, 0, 0);
    if (ret == 0)
        exit(91);
    long no_child = raw5(SYS_WAIT4_RV, -1, (long)&status, 1, 0, 0);
    printf("CLONE_REJECT %s ret=%d expected=%d no_child=%d status=%d\n",
           name, (int)ret, expected, (int)no_child, status);
    return ret == expected && no_child == -10 && status == -1234;
}

int main(void) {
    EXPECT(check("thread", 0x10000UL | SIGCHLD, -22));
    EXPECT(check("sighand", 0x800UL | SIGCHLD, -22));
    EXPECT(check("fs-newns", 0x20200UL | SIGCHLD, -22));
    EXPECT(check("vm", 0x100UL | SIGCHLD, -95));
    EXPECT(check("files", 0x400UL | SIGCHLD, -95));
    EXPECT(check("newcgroup", 0x02000000UL | SIGCHLD, -95));
    EXPECT(check("high-bit", (1UL << 40) | SIGCHLD, -22));
    int status = -1, child = fork();
    EXPECT(child >= 0);
    if (child == 0)
        exit(0);
    int got = waitpid(child, &status, 0);
    printf("CLONE_NORMAL child=%d wait=%d status=%d\n", child, got, status);
    EXPECT(got == child && status == 0);
    puts("CLONE_REJECT_CHILD PASS\n");
    return 0;
}

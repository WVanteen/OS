#include "common.h"
int main(void) {
    int st = -1, parent = getpid();
    EXPECT(raw5(SYS_WAIT4_RV, -1, (long)&st, 2, 0, 0) == -95);
    EXPECT(raw5(SYS_WAIT4_RV, -1, (long)&st, 0x10, 0, 0) == -22);
    EXPECT(raw5(SYS_CLONE_RV, (1UL << 40) | SIGCHLD, 0, 0, 0, 0) == -22);
    EXPECT(raw5(SYS_CLONE_RV, 0x800 | SIGCHLD, 0, 0, 0, 0) == -22);
    EXPECT(raw5(SYS_CLONE_RV, 0x100 | SIGCHLD, 0, 0, 0, 0) == -95);
    EXPECT(raw5(SYS_WAIT4_RV, -1, (long)&st, 1, 0, 0) == -10);
    int child = fork(); EXPECT(child >= 0);
    if (child == 0) {
        int self = getpid(); if (getppid() != parent) exit(11);
        int grand = fork(); if (grand < 0) exit(12);
        if (grand == 0) exit(getppid() == self && getpid() != self ? 0 : 13);
        int gs = -1; if (waitpid(grand, &gs, 0) != grand || gs != 0) exit(14);
        exit(0);
    }
    EXPECT(waitpid(child, &st, 0) == child && st == 0);
    EXPECT(raw5(SYS_WAIT4_RV, child, (long)&st, 1, 0, 0) == -10);
    puts("EXTRA_SEMANTICS PASS\n"); return 0;
}

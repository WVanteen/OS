#include "common.h"
int main(void) {
    int parent = getpid(), st = -1;
    int child = fork();
    EXPECT(child >= 0);
    if (child == 0) {
        int self = getpid(), observed = getppid();
        printf("CHILD pid=%d ppid=%d expected=%d\n", self, observed, parent);
        exit(self != parent && observed == parent ? 0 : 7);
    }
    int got = waitpid(child, &st, 0);
    printf("PARENT pid=%d child=%d wait=%d status=%d\n", parent, child, got, st);
    EXPECT(got == child && st == 0);
    puts("PARENT_PID PASS\n");
    return 0;
}

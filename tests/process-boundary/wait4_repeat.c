#include "common.h"
int main(void) {
    for (int i = 0; i < 16; ++i) {
        int status = -1, child = fork();
        EXPECT(child >= 0);
        if (child == 0) exit(3);
        int got = waitpid(child, &status, 0);
        long again = raw5(SYS_WAIT4_RV, child, (long)&status, 0, 0, 0);
        printf("ROUND %d child=%d wait=%d status=%d again=%d\n", i, child, got, status, (int)again);
        EXPECT(got == child && status == (3 << 8) && again == -10);
    }
    puts("WAIT4_REPEAT PASS\n");
    return 0;
}

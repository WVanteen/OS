#include "common.h"
int main(void) {
    int status = -1;
    puts("WAIT4_INVALID BEFORE\n");
    long ret = raw5(SYS_WAIT4_RV, -1, (long)&status, 0x10, 0, 0);
    int pid = getpid();
    printf("WAIT4_INVALID ret=%d getpid=%d\n", (int)ret, pid);
    EXPECT(ret == -22 && pid > 0);
    puts("WAIT4_INVALID PASS\n");
    return 0;
}

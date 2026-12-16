#include "common.h"

int main(void) {
    int ready[2], release[2], status = -1234;
    char byte = 'R';
    EXPECT(pipe(ready) == 0 && pipe(release) == 0);
    int child = fork();
    EXPECT(child >= 0);
    if (child == 0) {
        close(ready[0]);
        close(release[1]);
        if (write(ready[1], &byte, 1) != 1 || read(release[0], &byte, 1) != 1 || byte != 'X')
            exit(90);
        exit(37);
    }
    close(ready[1]);
    close(release[0]);
    EXPECT(read(ready[0], &byte, 1) == 1 && byte == 'R');

    long invalid = raw5(SYS_WAIT4_RV, child, (long)&status, 0x10, 0, 0);
    long unsupported = raw5(SYS_WAIT4_RV, child, (long)&status, 2, 0, 0);
    long still_running = raw5(SYS_WAIT4_RV, child, (long)&status, 1, 0, 0);
    printf("WAIT_REJECT invalid=%d unsupported=%d running=%d status=%d\n",
           (int)invalid, (int)unsupported, (int)still_running, status);
    EXPECT(invalid == -22 && unsupported == -95 && still_running == 0 && status == -1234);

    byte = 'X';
    EXPECT(write(release[1], &byte, 1) == 1);
    int got = waitpid(child, &status, 0);
    long again = raw5(SYS_WAIT4_RV, child, (long)&status, 0, 0, 0);
    printf("WAIT_REAP child=%d wait=%d status=%d again=%d\n", child, got, status, (int)again);
    EXPECT(got == child && status == (37 << 8) && again == -10);
    close(ready[0]);
    close(release[1]);
    puts("WAIT4_REJECT_CHILD PASS\n");
    return 0;
}

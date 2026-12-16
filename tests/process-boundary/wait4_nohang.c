#include "common.h"
int main(void) {
    int ready[2], release[2], watchdog_ready[2], st = -1;
    char byte = 'R';
    EXPECT(pipe(ready) == 0 && pipe(release) == 0 && pipe(watchdog_ready) == 0);
    int child = fork(); EXPECT(child >= 0);
    if (child == 0) {
        close(ready[0]); close(release[1]); close(watchdog_ready[0]); close(watchdog_ready[1]);
        if (write(ready[1], &byte, 1) != 1 || read(release[0], &byte, 1) != 1) exit(9);
        exit(3);
    }
    close(ready[1]); close(release[0]);
    EXPECT(read(ready[0], &byte, 1) == 1 && byte == 'R');
    int watchdog = fork(); EXPECT(watchdog >= 0);
    if (watchdog == 0) {
        byte = 'S';
        if (write(watchdog_ready[1], &byte, 1) != 1) exit(8);
        sleep(1);
        puts("WATCHDOG RELEASE\n");
        byte = 'W';
        write(release[1], &byte, 1);
        exit(0);
    }
    EXPECT(read(watchdog_ready[0], &byte, 1) == 1 && byte == 'S');
    printf("READY child=%d watchdog=%d watchdog_started=1\n", child, watchdog);
    int t0 = (int)get_time();
#ifdef ANY_CONTROL
    long ret = raw5(SYS_WAIT4_RV, -1, (long)&st, 1, 0, 0);
#else
    long ret = raw5(SYS_WAIT4_RV, child, (long)&st, 1, 0, 0);
#endif
    int elapsed = (int)get_time() - t0;
    printf("NOHANG return=%d status=%d elapsed_ms=%d\n", (int)ret, st, elapsed);
    if (ret == 0) {
        byte = 'P'; EXPECT(write(release[1], &byte, 1) == 1);
        EXPECT(waitpid(child, &st, 0) == child && st == (3 << 8));
    }
    int watchdog_st = -1;
    EXPECT(waitpid(watchdog, &watchdog_st, 0) == watchdog && watchdog_st == 0);
    close(ready[0]); close(release[1]); close(watchdog_ready[0]); close(watchdog_ready[1]);
    EXPECT(ret == 0 && elapsed >= 0 && elapsed < 500);
    puts("WAIT4_NOHANG PASS\n");
    return 0;
}

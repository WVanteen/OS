#include "unistd.h"
#include "stdio.h"

int main(void) {
    char *base = brk(0);
    const unsigned long len = 4 * 1024 * 1024;
    if (!base || brk(base + len) != base + len) { puts("PARENT GROW FAIL\n"); return 1; }
    for (unsigned long i = 0; i < len; i++) ((volatile unsigned char *)base)[i] = 0xa5;
    printf("OLD BASE %p END %p\n", base, base + len);
#ifdef TEST_FAIL
    puts("EXEC MISSING START\n");
    int ret = execve("no_such", 0, 0);
    if (ret >= 0 || brk(0) != base + len || ((volatile unsigned char *)base)[0] != 0xa5 || ((volatile unsigned char *)base)[len - 1] != 0xa5) {
        puts("EXEC FAILURE PRESERVATION FAIL\n"); return 2;
    }
    if (brk(base + len + 1) != base + len + 1 || brk(base + len) != base + len || ((volatile unsigned char *)base)[0] != 0xa5) {
        puts("EXEC FAILURE BRK FAIL\n"); return 4;
    }
    puts("EXEC FAILURE PRESERVATION PASS\n");
#else
    puts("EXEC SUCCESS START\n");
    execve("exnew", 0, 0);
    puts("EXEC UNEXPECTED RETURN\n");
    return 3;
#endif
    return 0;
}

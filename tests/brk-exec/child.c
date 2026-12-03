#include "unistd.h"
#include "stdio.h"

extern char expected_heap[];
int main(void) {
    char *base = brk(0);
    printf("NEW BASE %p EXPECT %p\n", base, expected_heap);
    if (base != expected_heap) { puts("HEAP RESET FAIL\n"); return 1; }
    if (brk(base + 4097) != base + 4097) { puts("NEW GROW FAIL\n"); return 2; }
    volatile unsigned char *p = (volatile unsigned char *)base;
    for (int i = 0; i < 4097; i++) if (p[i] != 0) { puts("HEAP ZERO FAIL\n"); return 3; }
    p[0] = 42; p[4096] = 99;
    if (brk(base + 17) != base + 17 || p[0] != 42) { puts("NEW SHRINK FAIL\n"); return 4; }
    if (brk(base + 4097) != base + 4097 || p[4096] != 0) { puts("NEW REGROW FAIL\n"); return 5; }
    puts("EXEC HEAP PASS\n");
    return 0;
}

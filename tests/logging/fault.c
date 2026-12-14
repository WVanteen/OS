#include "stdio.h"

int main(void) {
    puts("USER FAULT TEST START\n");
    volatile unsigned char *p = (volatile unsigned char *)0x12345000UL;
    return *p;
}

#ifdef HOST_LINUX
#define _GNU_SOURCE
#include <unistd.h>
#include <stdio.h>
#else
#include "unistd.h"
#include "stdio.h"
#endif
int main(void) { int p[2]; char b[8]; if(pipe(p)!=0 || write(p[1],"abc",3)!=3) return 1; int n=read(p[0],b,8); if(n!=3 || b[0]!='a' || b[2]!='c') return 2; puts("PIPE SHORT PASS\n"); close(p[0]); close(p[1]); return 0; }

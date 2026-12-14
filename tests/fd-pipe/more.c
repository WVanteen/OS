#ifdef HOST_LINUX
#define _GNU_SOURCE
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <signal.h>
#include <sys/syscall.h>
#include <sys/wait.h>
static long call3(long nr,long a,long b,long c) { long r=syscall(nr,a,b,c); return r == -1 ? -errno : r; }
#define PIPE2 SYS_pipe2
#define DUP3 SYS_dup3
#define READ SYS_read
#define WRITE SYS_write
#else
#include "unistd.h"
#include "stdio.h"
static long call3(long n,long x,long y,long z) { register long a7 __asm__("a7")=n;register long a0 __asm__("a0")=x;register long a1 __asm__("a1")=y;register long a2 __asm__("a2")=z; __asm__ volatile("ecall":"+r"(a0):"r"(a7),"r"(a1),"r"(a2):"memory");return a0; }
#define PIPE2 59
#define DUP3 24
#define READ 63
#define WRITE 64
#endif
#define CHECK(x) do { if (!(x)) { printf("EXTRA FAIL line %d\n",__LINE__); return 1; } } while (0)
int main(void) {
    int p[2]; char b[256];
#ifdef HOST_LINUX
    signal(SIGPIPE, SIG_IGN);
#endif
    CHECK(call3(PIPE2,0,0,0)==-14);
    CHECK(call3(PIPE2,(long)p,0,0)==0);
    CHECK(call3(READ,p[1],(long)b,1)==-9 && call3(WRITE,p[0],(long)b,1)==-9);
    CHECK(read(p[0],b,0)==0 && write(p[1],b,0)==0);
    for(int i=0;i<256;i++) b[i]=(char)i;
    CHECK(write(p[1],b,256)==256 && read(p[0],b,256)==256);
    CHECK(call3(DUP3,p[1],100,0)==100 && close(p[1])==0);
    int pid=fork(); CHECK(pid>=0);
    if(pid==0) { close(p[0]); if(write(100,"Z",1)!=1) exit(3); close(100); exit(0); }
    close(100); CHECK(read(p[0],b,1)==1 && b[0]=='Z');
    CHECK(read(p[0],b,1)==0); close(p[0]);
    int st=0; CHECK(waitpid(pid,&st,0)==pid && st==0);
    long flagged=call3(PIPE2,(long)p,0x800,0);
#ifdef HOST_LINUX
    CHECK(flagged==0); close(p[0]); close(p[1]);
#else
    CHECK(flagged==-95);
#endif
    flagged=call3(DUP3,1,99,0x80000);
#ifdef HOST_LINUX
    CHECK(flagged==99); close(99);
#else
    CHECK(flagged==-95);
#endif
    CHECK(call3(PIPE2,(long)p,0,0)==0 && close(p[0])==0);
    CHECK(call3(WRITE,p[1],(long)"x",1)==-32 && close(p[1])==0);
    puts("FD PIPE EXTRA PASS\n"); return 0;
}
